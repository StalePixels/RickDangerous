; A run of row_count tiles: each of 64 bytes, 8 lines of 8 pixels, to Layer 2.
; C: for (n = row_count; n; --n) { copy 8 x 8 bytes from page row_page + (t >> 7), offset
;    (t & 127) * 64, to row_to, a line is 256 bytes; row_to += 8; }
; Changes MMU0. Keeps IX and IY.
    SECTION BANK_13
    PUBLIC _row_draw
    PUBLIC _row_from
    PUBLIC _row_to
    PUBLIC _row_page
    PUBLIC _row_count

_row_from: defw 0
_row_to:   defw 0
_row_page: defb 0
_row_count: defb 0

_row_draw:
    ld a,(_row_count)
    ld b,a
    ld hl,(_row_from)
    ld de,(_row_to)
cell:
    push bc
    push hl
    push de
    ld a,(hl)
    ld h,a
    rlca
    and 1
    ld c,a
    ld a,(_row_page)
    add a,c
    nextreg 0x50,a
    ld a,h
    and 0x7f
    ld h,a
    ld l,0
    srl h
    rr l
    srl h
    rr l
    ld a,e
    REPT 7
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    dec de                  ; the last cell of a row carries into d
    ld e,a
    inc d
    ENDR
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop de
    ld a,e
    add a,8
    ld e,a
    pop hl
    inc hl
    pop bc
    dec b
    jp nz,cell
    ret
