/* What the rest of the program calls. */
#include <arch/zxn.h>
#include "view.h"

void *view_do(uint8_t what)
{
    switch (what) {
    case SEE_START:
        view_start();
        break;
    case SEE_SUBMAP:
        map_all(0, 1);
        things_new();
        /* fall through */
    case SEE_PASS:
        map_pass();
        things_show();
        show_map();
        break;
    case SEE_SCROLL:
        map_scroll();
        break;
    case SEE_DARK:
    case SEE_STORY:
        map_all(1, what == SEE_STORY);
        things_new();
        things_none();
        show_map();
        break;
    case SEE_OVER:
        map_over();
        break;
    }
    return 0;
}
