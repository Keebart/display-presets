// Animation: balanced
/* Keebart z16068 — Sharp MiP preset (68x160 portrait, 1-bit, black on white).
 * Left:  battery, transport, split link (row 2), layer name (x 0-44, 2/3),
 *        Bluetooth profiles 1-5 stacked (x 45-67, 1/3, profile 1 on top).
 * Right: battery, transport, split link, lock badges, one row of modifiers, layer list.
 * Icons are Nerd Font glyphs rasterized offline to 1-bit. No runtime font.
 *   Bolt: Font Awesome (U+F0E7). USB and Bluetooth: text "U" and "B".
 *   Link: text symbol, "L" linked and "X" disconnected (5x7 font at 2x).
 *   Modifiers: Material Design set (U+F0636, U+F0634, U+F0635, U+F0633), 11x11.
 * Icon credits and licenses: ../CREDITS.md
 */
#include "mip_canvas.h"

static const uint8_t ICON_SHIFT[22] = {
    0x00, 0x00, /* ........... */
    0x04, 0x00, /* .....#..... */
    0x0e, 0x00, /* ....###.... */
    0x1b, 0x00, /* ...##.##... */
    0x31, 0x80, /* ..##...##.. */
    0x71, 0xc0, /* .###...###. */
    0xf1, 0xe0, /* ####...#### */
    0x11, 0x00, /* ...#...#... */
    0x11, 0x00, /* ...#...#... */
    0x1f, 0x00, /* ...#####... */
    0x00, 0x00, /* ........... */
};

static const uint8_t ICON_CTRL[22] = {
    0x00, 0x00, /* ........... */
    0x00, 0x00, /* ........... */
    0x04, 0x00, /* .....#..... */
    0x0e, 0x00, /* ....###.... */
    0x1f, 0x00, /* ...#####... */
    0x31, 0x80, /* ..##...##.. */
    0x60, 0xc0, /* .##.....##. */
    0xe0, 0xe0, /* ###.....### */
    0xc0, 0x60, /* ##.......## */
    0x00, 0x00, /* ........... */
    0x00, 0x00, /* ........... */
};

static const uint8_t ICON_ALT[22] = {
    0xf1, 0xe0, /* ####...#### */
    0x18, 0x00, /* ...##...... */
    0x18, 0x00, /* ...##...... */
    0x0c, 0x00, /* ....##..... */
    0x0c, 0x00, /* ....##..... */
    0x06, 0x00, /* .....##.... */
    0x06, 0x00, /* .....##.... */
    0x03, 0x00, /* ......##... */
    0x03, 0x00, /* ......##... */
    0x01, 0xe0, /* .......#### */
    0x00, 0x00, /* ........... */
};

static const uint8_t ICON_GUI[22] = {
    0x71, 0xc0, /* .###...###. */
    0xd1, 0x60, /* ##.#...#.## */
    0x9b, 0x20, /* #..##.##..# */
    0xff, 0xe0, /* ########### */
    0x3f, 0x80, /* ..#######.. */
    0x1b, 0x00, /* ...##.##... */
    0x3f, 0x80, /* ..#######.. */
    0xff, 0xe0, /* ########### */
    0x9b, 0x20, /* #..##.##..# */
    0xd1, 0x60, /* ##.#...#.## */
    0x71, 0xc0, /* .###...###. */
};

/* ---- 1-bit icon bitmaps (MSB first, stride = (w + 7) / 8) ---- */
static const uint8_t ICON_BOLT[28] = {
    0x00, 0xc0, /* ........##.... */
    0x01, 0xc0, /* .......###.... */
    0x03, 0xc0, /* ......####.... */
    0x07, 0x80, /* .....####..... */
    0x1f, 0x80, /* ...######..... */
    0x3f, 0x00, /* ..######...... */
    0x7f, 0xf0, /* .###########.. */
    0x7f, 0xf0, /* .###########.. */
    0x07, 0xe0, /* .....######... */
    0x0f, 0xc0, /* ....######.... */
    0x0f, 0x00, /* ....####...... */
    0x1e, 0x00, /* ...####....... */
    0x1c, 0x00, /* ...###........ */
    0x18, 0x00, /* ...##......... */
};

static void draw_mask(uint8_t fb[KSM_FB_BYTES], int x, int y, int w, int h,
                      const uint8_t *mask, uint8_t on) {
    int stride = (w + 7) / 8;
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            if (mask[row * stride + (col >> 3)] & (0x80u >> (col & 7))) {
                ksm_px(fb, x + col, y + row, on);
            }
        }
    }
}

/* 5x7 text, 1 px wide per column, sy px per row (sy = 2 for tall text). */
static void draw_text(uint8_t fb[KSM_FB_BYTES], int x, int y, int sy, const char *s, uint8_t on) {
    for (int i = 0; s[i]; i++) {
        const uint8_t *g = ksm_font5x7(s[i]);
        for (int col = 0; col < 5; col++) {
            for (int row = 0; row < 7; row++) {
                if (g[col] & (1u << row)) {
                    for (int k = 0; k < sy; k++) {
                        ksm_px(fb, x + i * 6 + col, y + row * sy + k, on);
                    }
                }
            }
        }
    }
}

/* 5x7 glyph at 2x in both directions (10x14). */
static void draw_glyph2(uint8_t fb[KSM_FB_BYTES], int x, int y, char c, uint8_t on) {
    const uint8_t *g = ksm_font5x7(c);
    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
            if (g[col] & (1u << row)) {
                ksm_fill_rect(fb, x + col * 2, y + row * 2, 2, 2, on);
            }
        }
    }
}

/* Row 1 (y 2-15): 2 px top and side margins. Percentage at x 2, bolt at x 42,
 * transport at x 56 as "U" (USB) or "B" (Bluetooth).
 */
static void draw_status_row(uint8_t fb[KSM_FB_BYTES], uint8_t level, uint8_t charging,
                            const ksm_state_t *s) {
    char pct[6];
    if (level <= 100u) {
        ksm_format_u8(pct, level, "%");
    } else {
        pct[0] = '-';
        pct[1] = '-';
        pct[2] = '\0';
    }
    draw_text(fb, 2, 2, 2, pct, 1);
    if (charging) {
        draw_mask(fb, 42, 2, 14, 14, ICON_BOLT, 1);
    }
    if (s->transport == KSM_TRANSPORT_USB) {
        draw_glyph2(fb, 56, 2, 'U', 1);
    } else if (s->transport == KSM_TRANSPORT_BLE) {
        draw_glyph2(fb, 56, 2, 'B', 1);
    }
}


/* Split link symbol, centred (x 29-38, y 16-29): "L" linked, "X" disconnected. */
static void draw_link(uint8_t fb[KSM_FB_BYTES], int y, uint8_t connected) {
    draw_glyph2(fb, 29, y, connected ? 'L' : 'X', 1);
}


/* Left column x 45-67: five 18x18 profile squares stacked, 2 px gaps (y 47-144).
 * Digit is 5x7 at 2x. Active: black fill, white digit. Others: black outline.
 */
static void draw_profiles(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    for (int i = 0; i < (int)KSM_PROFILE_COUNT; i++) {
        int x = 47;
        int y = 47 + i * 20;
        uint8_t active = (s->transport == KSM_TRANSPORT_BLE && i == s->active_profile) ? 1u : 0u;
        if (active) {
            ksm_fill_rect(fb, x, y, 18, 18, 1);
        } else {
            ksm_rect(fb, x, y, 18, 18, 1);
        }
        draw_glyph2(fb, x + 4, y + 2, (char)('1' + i), active ? 0 : 1);
    }
}


static char upper(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

/* Left column x 0-44: a 32x32 black square with the first layer letter in white (y 47-78).
 * Below it (y 80-159) the layer name, max 5 chars, rotated 90 deg counter-clockwise.
 * Name chars: 15x28 before rotation (5x7 font, 3x wide, 4x tall), 1 px gaps.
 */
static void draw_layer_rotated(uint8_t fb[KSM_FB_BYTES], const char *name) {
    char txt[6];
    int n = 0;
    while (n < 5 && name[n]) {
        txt[n] = upper(name[n]);
        n++;
    }
    txt[n] = '\0';
    if (n == 0) {
        return;
    }

    /* Square with the first letter: white letter on black, 20x28 letter centred */
    ksm_fill_rect(fb, 6, 47, 32, 32, 1);
    const uint8_t *g0 = ksm_font5x7(txt[0]);
    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
            if (g0[col] & (1u << row)) {
                ksm_fill_rect(fb, 12 + col * 4, 49 + row * 4, 4, 4, 0);
            }
        }
    }

    int len = n * 15 + (n - 1); /* width before rotation */
    int x0 = (45 - 28) / 2;
    int y0 = 80 + (80 - len) / 2;
    for (int i = 0; i < n; i++) {
        const uint8_t *g = ksm_font5x7(txt[i]);
        for (int u = 0; u < 15; u++) {
            int col = u / 3;
            for (int v = 0; v < 28; v++) {
                int row = v / 4;
                if (g[col] & (1u << row)) {
                    ksm_px(fb, x0 + v, y0 + (len - 1 - (i * 16 + u)), 1);
                }
            }
        }
    }
}

/* Modifier tile: 15x15, 11x11 icon at +2. Default = black outline, white tile, black icon.
 * Pressed = black tile, white icon.
 */
static void draw_mod(uint8_t fb[KSM_FB_BYTES], int x, int y, uint8_t active, const uint8_t *icon) {
    if (active) {
        ksm_fill_rect(fb, x, y, 15, 15, 1);
        draw_mask(fb, x + 2, y + 2, 11, 11, icon, 0);
    } else {
        ksm_rect(fb, x, y, 15, 15, 1);
        draw_mask(fb, x + 2, y + 2, 11, 11, icon, 1);
    }
}

/* Layer list (y 70-157): 8 rows of 11 px showing slots 0-7, or 8-15 when one of
 * those is active. Active slot: black fill, white text. The state only carries the
 * active layer's name, so names are kept in RAM as layers are visited (lost on
 * reboot). Names are not saved while the transport is KSM_TRANSPORT_NONE, because the firmware then reports SYNCING or OFFLINE. Name longer than 9 chars shows first 6 chars plus "...".
 */
static char layer_names[16][10];

static void remember_name(char shown[10], const char *name) {
    int n = 0;
    while (n < 9 && name[n]) {
        n++;
    }
    int keep = name[n] ? 6 : n;
    for (int i = 0; i < keep; i++) {
        shown[i] = upper(name[i]);
    }
    if (name[n]) {
        shown[keep++] = '.';
        shown[keep++] = '.';
        shown[keep++] = '.';
    }
    shown[keep] = '\0';
}

static void draw_layer_list(uint8_t fb[KSM_FB_BYTES], uint8_t active, const char *name, uint8_t remember) {
    if (active < 16 && remember) {
        remember_name(layer_names[active], name);
    }
    int first = (active >= 8 && active < 16) ? 8 : 0;
    /* The 8-15 page moves the name 2 px right so two digits don't touch a 9-char name */
    int num_x = first ? 6 : 4; /* units digit */
    int name_x = first ? 14 : 12;
    for (int i = 0; i < 8; i++) {
        int y = 70 + i * 11;
        int layer = first + i;
        char slot[2] = {(char)('0' + layer % 10), '\0'};
        uint8_t on = 1;
        if (layer == active) {
            ksm_fill_rect(fb, 0, y, (int)KSM_WIDTH, 11, 1);
            on = 0;
        }
        draw_text(fb, name_x, y + 2, 1, layer_names[layer], on);
        draw_text(fb, num_x, y + 2, 1, slot, on);
        if (layer >= 10) {
            draw_text(fb, 1, y + 2, 1, "1", on);
        }
    }
}



void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    draw_status_row(fb, s->central_battery, s->central_charging, s);
    draw_profiles(fb, s);
    draw_link(fb, 16, s->peripheral_connected);
    draw_layer_rotated(fb, s->layer_name);
}

/* Lock badges in the gap between link row and modifier grid (y 29-48).
 * Row 1 (y 29): CAPS, or W-CAPS when caps word is on. CAPS wins.
 * Row 2 (y 40): NUM and SCROLL side by side.
 * Badge: black box, white 5x7 text at 1x, 2 px side padding, 1 px top/bottom.
 */
static int badge_w(const char *label) {
    return ksm_text5x7_width(label) + 4;
}

static void draw_badge(uint8_t fb[KSM_FB_BYTES], int x, int y, const char *label) {
    ksm_fill_rect(fb, x, y, badge_w(label), 9, 1);
    draw_text(fb, x + 2, y + 1, 1, label, 0);
}

/* Centres one row of badges, 3 px apart. */
static void draw_badge_row(uint8_t fb[KSM_FB_BYTES], int y, const char **labels, int n) {
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += badge_w(labels[i]) + (i ? 3 : 0);
    }
    int x = ((int)KSM_WIDTH - total) / 2;
    for (int i = 0; i < n; i++) {
        draw_badge(fb, x, y, labels[i]);
        x += badge_w(labels[i]) + 3;
    }
}

static void draw_lock_badges(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    const char *top[1];
    const char *bot[2];
    int nt = 0;
    int nb = 0;
    if (s->locks & KSM_LOCK_CAPS) {
        top[nt++] = "CAPS";
    } else if (s->locks & KSM_LOCK_CAPS_WORD) {
        top[nt++] = "W-CAPS";
    }
    if (s->locks & KSM_LOCK_NUM) {
        bot[nb++] = "NUM";
    }
    if (s->locks & KSM_LOCK_SCROLL) {
        bot[nb++] = "SCROLL";
    }
    if (nt) {
        draw_badge_row(fb, 31, top, nt);
    }
    if (nb) {
        draw_badge_row(fb, 41, bot, nb);
    }
}

void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    draw_status_row(fb, s->peripheral_battery, s->peripheral_charging, s);
    draw_link(fb, 16, s->peripheral_connected);
    draw_lock_badges(fb, s);
    draw_mod(fb, 1, 50, (s->mods & KSM_MOD_SHIFT) != 0, ICON_SHIFT);
    draw_mod(fb, 18, 50, (s->mods & KSM_MOD_CTRL) != 0, ICON_CTRL);
    draw_mod(fb, 35, 50, (s->mods & KSM_MOD_ALT) != 0, ICON_ALT);
    draw_mod(fb, 52, 50, (s->mods & KSM_MOD_GUI) != 0, ICON_GUI);
    draw_layer_list(fb, s->layer, s->layer_name, s->transport != KSM_TRANSPORT_NONE);
}
