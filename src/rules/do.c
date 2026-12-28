#include "rules.h"

void *rules_do(uint8_t what)
{
    switch (what) {
    case DO_NEW:
        rules_new();
        break;
    case DO_LEVEL:
        rules_level();
        break;
    case DO_BEGIN:
        rules_begin();
        break;
    case DO_PASS:
        rules_event = rules_pass(rules_keys);
        break;
    case DO_SCROLL:
        rules_scroll(rules_event);
        break;
    case DO_SCROLLED:
        rules_scrolled(rules_event);
        break;
    }
    return 0;
}
