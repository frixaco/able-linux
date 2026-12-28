/* A managed dialog can start tiny and request its real size after it has been mapped. */
#include "plat_backend.h"

int aw_debug;
void aw_log(const char *fmt, ...) { (void)fmt; }

int main(void)
{
    if (!x11plat_init()) return 1;
    uint32_t win = x11plat_window_create(10, 10, 1, 1, PLAT_WIN_DIALOG, 0);
    x11plat_window_show(win, 1);
    x11plat_sync();
    x11plat_window_move(win, 83, 57, 317, 193);
    x11plat_flush();

    aw_plat_event ev;
    for (int i = 0; i < 50; i++) {
        if (x11plat_poll(&ev, 20) && ev.win == win && ev.type == PEV_CONFIGURE && ev.w == 317 && ev.h == 193)
            return 0;
    }
    fprintf(stderr, "Mapped dialog never received its requested size\n");
    return 1;
}
