#ifndef PG_WIDE_LAYOUT_H
#define PG_WIDE_LAYOUT_H

#include <windows.h>

enum {
    wide_width = 1920,
    wide_height = 1080,
    wide_ui_width = 1440,
    wide_ui_left = (wide_width - wide_ui_width) / 2
};

static inline RECT wide_client_ui(RECT client) {
    const LONG width = client.right - client.left;
    RECT ui = client;
    ui.left += MulDiv(wide_ui_left, width, wide_width);
    ui.right = ui.left + MulDiv(wide_ui_width, width, wide_width);
    return ui;
}

#endif
