/* Plays the original's tunes and effects.
 *
 * A voice has a shape: attack, decay and release steps for its volume, a level to hold, and
 * a slope that bends its pitch up and down. A tune has three tracks. Each has a list of
 * patterns, with repeats and a shift in pitch, and a pattern has notes and lengths. */
#include "play.h"
#include "bank.h"

#define AT(a) (sound_data + ((a) - 0xC000))     /* the original has it at 0xC000 */
#define NOTES AT(0xC000)
#define ORDERS AT(0xCA8F)
#define PATTERNS_LOW AT(0xCC4A)
#define PATTERNS_HIGH AT(0xCC81)
#define CHORDS AT(0xCCB0)
#define SHAPES AT(0xCCB8)
#define EFFECTS AT(0xCD08)

#define SILENT 0x3F

enum { P_ATTACK, P_DECAY, P_HOLD, P_RELEASE };
enum { S_ATTACK, S_DECAY, S_LEVEL, S_RELEASE, S_PEAK, S_WAIT, S_COUNT, S_SLOPE, S_SLOPE_HIGH, S_KIND, S_PERIOD, S_PERIOD_HIGH, S_GATE };

typedef struct {
    const uint8_t *list, *start, *at;
    const uint8_t *shape;
    uint8_t shapes[8];              /* offsets of the shapes that the track can choose */
    uint8_t repeat, shift, ended, left, plays, note;
    uint8_t chord, chord_on, chord_new, chord_wait, chord_left;
    const uint8_t *chord_at;
} track_t;

/* In arrays that a pointer leads to: see bank.h. */
uint8_t sound_room[SOUND_SIZE];
uint8_t *sound_data = sound_room;
static chip_t chip_room[2];
chip_t *chip = chip_room;
static uint8_t ay_room[11];
uint8_t *ay = ay_room;
BANK_ARRAY(track_t, tracks, 3);
static uint8_t turn, tuned;

static void chip_off(chip_t *c)
{
    uint8_t i;

    c->mixer = 0xFF;
    c->noise = 0;
    for (i = 0; i != 3; ++i) {
        c->v[i].volume = 0;
        c->v[i].shape = 0;
        c->v[i].tone = ~(1 << i);
        c->v[i].noise = ~(8 << i);
        c->v[i].off = 9 << i;
    }
}

static void voice_start(chip_t *c, voice_t *v, const uint8_t *s, uint16_t period, uint8_t gate)
{
    uint8_t m;

    v->shape = s;
    v->period = period;
    v->gate = gate;
    v->wait = s[S_WAIT];
    v->count = (s[S_COUNT] & 0x7F) >> 1;
    if (!v->count)
        v->count = 1;
    v->slope = s[S_SLOPE] | (uint16_t)s[S_SLOPE_HIGH] << 8;
    v->bend = 0;
    v->phase = P_ATTACK;
    m = c->mixer | v->off;
    if (s[S_KIND] & 1)
        m &= v->tone;
    if (s[S_KIND] & 2)
        m &= v->noise;
    c->mixer = m;
}

static void voice_bend(voice_t *v)
{
    const uint8_t *s = v->shape;

    if (v->wait == 0xFF || (v->wait && --v->wait))
        return;
    v->bend += v->slope;
    if (--v->count || !s[S_COUNT])
        return;
    if (s[S_COUNT] & 0x80) {
        v->wait = 0xFF;
    } else {
        v->count = s[S_COUNT];
        v->slope = -v->slope;
    }
}

static void voice_frame(chip_t *c, voice_t *v)
{
    const uint8_t *s = v->shape;
    uint8_t to;

    if ((c->mixer & v->off) == v->off)
        return;
    if (v->gate && v->gate != 0xFF)
        --v->gate;
    voice_bend(v);
    switch (v->phase) {
    case P_ATTACK:
        to = v->volume + s[S_ATTACK];
        if (to >= s[S_PEAK]) {
            to = s[S_PEAK];
            v->phase = P_DECAY;
        }
        v->volume = to;
        break;
    case P_DECAY:
        to = v->volume + s[S_DECAY];
        if (to & 0x80 || to < s[S_LEVEL]) {
            to = s[S_LEVEL];
            v->phase = P_HOLD;
        }
        v->volume = to;
        break;
    case P_HOLD:
        if (!v->gate)
            v->phase = P_RELEASE;
        break;
    default:
        to = v->volume + s[S_RELEASE];
        if (to & 0x80) {
            to = 0;
            c->mixer |= v->off;
        }
        v->volume = to;
    }
}

static void chip_frame(uint8_t which)
{
    chip_t *c = &chip[which];
    voice_t *v = c->v;
    uint8_t i, *r = ay;
    uint16_t p;

    if ((c->mixer & SILENT) == SILENT)
        return;
    for (i = 0; i != 3; ++i)
        voice_frame(c, &c->v[i]);
    for (i = 0; i != 3; ++i, ++v) {
        p = v->period + v->bend;
        *r++ = (uint8_t)p;
        *r++ = p >> 8;
        ay[8 + i] = v->volume >> 3;
        if (v->shape && v->shape[S_KIND] & 2)
            c->noise = (uint8_t)p >> 3;
    }
    ay[6] = c->noise;
    ay[7] = c->mixer;
    ay_write(which);
}

static uint16_t note_period(uint8_t note)
{
    const uint8_t *p = NOTES + ((uint16_t)note << 1);

    return p[0] | (uint16_t)p[1] << 8;
}

/* A chord: notes above the one that plays, one after the other. Bits 0 to 2 are the length
 * of the next one, bits 3 to 7 how far it is above. */
static void chord_frame(track_t *t, voice_t *v)
{
    const uint8_t *p;

    if (!t->chord_on)
        return;
    if (!t->chord) {
        t->chord_on = 0;
        return;
    }
    if (!t->chord_new) {
        if (--t->chord_wait)
            return;
        if (--t->chord_left) {
            p = ++t->chord_at;
            t->chord_wait = *p & 7;
            v->period = note_period((*p >> 3) + t->note);
            return;
        }
    }
    p = CHORDS + (uint8_t)(t->chord << 3);
    if (!(*p & 0x80) && !t->chord_new) {
        t->chord_left = 1;
        return;
    }
    t->chord_new = 0;
    t->chord_wait = *p >> 3 & 7;
    t->chord_left = (*p & 7) + 1;
    t->chord_at = p;
    v->period = note_period(t->note);
}

/* The next pattern of the list. Returns 0 at the end of the track. */
static uint8_t pattern_next(track_t *t)
{
    const uint8_t *p = t->list;
    uint8_t c;

    if (--t->repeat) {
        t->at = t->start;
        t->ended = 0;
        return 1;
    }
    t->repeat = 1;
    while ((c = *p) & 0x80) {
        if (c == 0xFF) {
            t->plays = 0;
            return 0;
        }
        if (c == 0xFE) {
            t->shift = p[1];
            p += 2;
        } else if (c >= 0xC0) {
            t->shapes[c & 7] = p[1];
            p += 2;
        } else {
            t->repeat = c & 0x1F;
            ++p;
        }
    }
    t->ended = 0;
    t->list = p + 1;
    t->at = t->start = AT(PATTERNS_LOW[c] | (uint16_t)PATTERNS_HIGH[c] << 8);
    return 1;
}

static void command(track_t *t)
{
    uint8_t c = *t->at;

    if (c < 0x88) {
        t->shape = SHAPES + t->shapes[c & 7];
        ++t->at;
    } else if (c == 0xFF) {
        t->ended = 0xFF;
    } else if (c < 0xC0) {
        t->chord = c & 15;
        ++t->at;
    } else {
        t->at += c == 0xC2 ? 1 : 4;
    }
}

static void track_frame(track_t *t, voice_t *v)
{
    uint16_t period;
    uint8_t c;

    chord_frame(t, v);
    if (t->ended && !pattern_next(t))
        return;
    if (--t->left) {
        if (*t->at & 0x80)
            command(t);
        return;
    }
    while ((c = *t->at) & 0x80) {
        command(t);
        if (t->ended) {
            /* The next pattern starts in this frame. */
            t->left = 1;
            if (!pattern_next(t))
                return;
        }
    }
    if (c == 0x7F) {
        t->left = t->at[1];
        t->at += 2;
        return;
    }
    if (c == 0x7E) {
        period = t->at[1] | (uint16_t)t->at[2] << 8;
        t->at += 2;
    } else {
        t->note = c + t->shift + 12;
        period = note_period(t->note);
    }
    t->chord_on = t->chord_new = 1;
    t->left = t->at[1];
    t->at += 2;
    voice_start(&chip[0], v, t->shape, period, t->left);
}

void play_tune(uint8_t n)
{
    const uint8_t *p = ORDERS + (uint8_t)(n * 6);
    track_t *t;
    uint8_t i, k;

    chip_off(&chip[0]);
    for (i = 0, t = tracks; i != 3; ++i, ++t) {
        t->list = AT(p[0] | (uint16_t)p[1] << 8);
        p += 2;
        t->shift = t->chord = t->chord_on = 0;
        t->ended = t->plays = 0xFF;
        t->repeat = t->left = 1;
        t->shape = SHAPES;
        for (k = 0; k != 8; ++k)
            t->shapes[k] = k * 10;
    }
    tuned = 1;
}

/* Effect 4, his steps, has a voice of its own. The others take turns. */
void play_effect(uint8_t n)
{
    const uint8_t *s = EFFECTS + (uint8_t)(n * 13);
    uint8_t i = 1;

    if (n != 4) {
        if (++turn == 3)
            turn = 0;
        i = turn;
    }
    voice_start(&chip[1], &chip[1].v[i], s, s[S_PERIOD] | (uint16_t)s[S_PERIOD_HIGH] << 8, s[S_GATE]);
}

void play_frame(void)
{
    uint8_t i;

    chip_frame(0);
    chip_frame(1);
    if (!tuned)
        return;
    if (!(tracks[0].plays | tracks[1].plays | tracks[2].plays)) {
        tuned = 0;
        return;
    }
    for (i = 0; i != 3; ++i)
        track_frame(&tracks[i], &chip[0].v[i]);
}

static void silence(uint8_t which)
{
    uint8_t i;

    chip_off(&chip[which]);
    for (i = 0; i != 11; ++i)
        ay[i] = 0;
    ay[7] = 0xFF;
    ay_write(which);
}

void play_off(void)
{
    tuned = 0;
    silence(0);
    silence(1);
}

void play_start(void)
{
    turn = 0;
    play_off();
}
