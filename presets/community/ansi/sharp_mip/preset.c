// Animation: balanced
/* ANSI: a BBS door screen. Sharp MiP 68x160, integer only.
 * The eight ANSI colours become dither patterns. Left: layer in shaded
 * block letters, BT profiles, battery. Right: WPM history, the escape
 * code for the held modifier, lock flags, last key. Charging: ATDT.
 * GUI: reverse video (ESC[7m). Link lost: NO CARRIER.
 */
#include "mip_canvas.h"

#define BOX(x, y, w, h, on) ksm_fill_rect(fb, (x), (y), (w), (h), (on))

/* shade 1..4 = light, medium, dark, solid */
static int dot(int x, int y, int shade) {
    if (shade >= 4) return 1;
    if (shade == 3) return !((x & 1) && (y & 1));
    if (shade == 2) return (x + y) & 1;
    return !(x & 1) && !(y & 1);
}

static void shade(uint8_t *fb, int x0, int y0, int w, int h, int level) {
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++)
            if (dot(x, y, level)) ksm_px(fb, x, y, 1);
}

static void text(uint8_t *fb, int x, int y, const char *str, int max, uint8_t on) {
    for (int i = 0; i < max && str[i]; i++) {
        const uint8_t *g = ksm_font5x7(str[i]);
        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 7; row++)
                if (g[col] & (1u << row)) ksm_px(fb, x + i * 6 + col, y + row, on);
    }
}

static int slen(const char *s, int max) {
    int n = 0;
    while (n < max && s[n]) n++;
    return n;
}

/* Double-line frame with a title in the top edge */
static void frame(uint8_t *fb, const char *title) {
    ksm_rect(fb, 0, 3, 68, 157, 1);
    ksm_rect(fb, 2, 5, 64, 153, 1);
    int n = slen(title, 9);
    BOX(34 - n * 3 - 2, 0, n * 6 + 3, 9, 1);
    text(fb, 34 - n * 3, 1, title, n, 0);
}

/* 20x28 block letter with a gradient fill: solid, then dark, then medium */
static void big(uint8_t *fb, int x, int y, char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    const uint8_t *g = ksm_font5x7(c);
    for (int col = 0; col < 5; col++)
        for (int row = 0; row < 7; row++)
            if (g[col] & (1u << row))
                shade(fb, x + col * 4, y + row * 4, 4, 4, row < 4 ? 4 : row < 6 ? 3 : 2);
}

static void left(uint8_t *fb, const ksm_state_t *s) {
    frame(fb, "ANSI BBS");
    int n = slen(s->layer_name, 3);
    for (int i = 0; i < n; i++)
        big(fb, 23, 14 + i * 32 + (3 - n) * 16, s->layer_name[i]);

    text(fb, 6, 113, "NODE", 4, 1);
    for (int i = 0; i < (int)KSM_PROFILE_COUNT; i++) {
        int x = 6 + i * 12;
        char d[2] = {(char)('1' + i), 0};
        int on = s->transport == KSM_TRANSPORT_BLE && i == s->active_profile;
        if (on) BOX(x, 122, 9, 11, 1);
        else if (s->profiles_bonded & (1u << i)) shade(fb, x, 122, 9, 11, 1);
        BOX(x + 2, 124, 5, 7, on);
        text(fb, x + 2, 124, d, 1, on ? 0 : 1);
    }
    if (s->transport == KSM_TRANSPORT_USB) text(fb, 44, 113, "COM1", 4, 1);

    uint8_t b = s->central_battery;
    char pct[6] = "--";
    if (b <= 100u) ksm_format_u8(pct, b, "%");
    text(fb, 6, 137, s->central_charging ? "ATDT" : "BATT", 4, 1);
    text(fb, 62 - slen(pct, 4) * 6, 137, pct, 4, 1);
    shade(fb, 6, 147, 56, 8, 1);
    if (b <= 100u) BOX(6, 147, b * 56 / 100, 8, 1);
}

static void right_side(uint8_t *fb, const ksm_state_t *s) {
    char v[6];
    frame(fb, "STATS");
    ksm_format_u8(v, s->wpm, "");
    text(fb, 6, 12, "WPM", 3, 1);
    text(fb, 62 - slen(v, 3) * 6, 12, v, 3, 1);
    for (int i = 0; i < 9; i++) {                      /* last nine samples */
        int w = s->wpm_history[i + 1] > 150 ? 150 : s->wpm_history[i + 1];
        int h = 2 + w * 40 / 150;
        shade(fb, 6 + i * 6, 65 - h, 5, h, 1 + w / 40);
    }
    BOX(5, 66, 58, 1, 1);

    /* Palette: colours 30..37. Each held modifier lights its own colour; with none held, white (37) does. The ESC code
     * follows the first held one in the order below. */
    static const uint8_t COLOUR_MOD[8] = {0, KSM_MOD_SHIFT, KSM_MOD_CTRL, KSM_MOD_ALT, KSM_MOD_GUI, 0, 0, 0};
    const uint8_t held = s->mods & (KSM_MOD_SHIFT | KSM_MOD_CTRL | KSM_MOD_ALT | KSM_MOD_GUI);
    int code = 37;
    if (s->mods & KSM_MOD_SHIFT) code = 31;
    else if (s->mods & KSM_MOD_CTRL) code = 32;
    else if (s->mods & KSM_MOD_ALT) code = 33;
    else if (s->mods & KSM_MOD_GUI) code = 34;
    for (int i = 0; i < 8; i++) {
        int x = 6 + i * 7;
        ksm_rect(fb, x, 72, 7, 11, 1);
        shade(fb, x, 72, 7, 11, i / 2 + 1);
        int lit = COLOUR_MOD[i] ? (held & COLOUR_MOD[i]) != 0 : (i == 7 && !held);
        if (lit) BOX(x, 85, 7, 3, 1);
    }
    char esc[8] = {'E', 'S', 'C', '[', '3', (char)('0' + code % 10), 'm', 0};
    text(fb, 13, 92, esc, 7, 1);

    if (s->locks & KSM_LOCK_CAPS) text(fb, 6, 106, "CAPS", 4, 1);
    if (s->locks & KSM_LOCK_CAPS_WORD) text(fb, 38, 106, "WORD", 4, 1);
    if (s->locks & KSM_LOCK_NUM) text(fb, 6, 116, "NUM", 3, 1);
    if (s->locks & KSM_LOCK_SCROLL) text(fb, 44, 116, "SCR", 3, 1);

    int len = slen(s->last_key, 7);
    text(fb, 6, 130, "C:\\>", 4, 1);
    text(fb, 6, 140, s->last_key, len, 1);
    if (s->now_ms / 500u % 2u == 0u) BOX(6 + len * 6, 146, 5, 2, 1);

    uint8_t b = s->peripheral_battery;
    if (b <= 100u) {
        ksm_format_u8(v, b, "%");
        text(fb, 62 - slen(v, 4) * 6, 130, v, 4, 1);
    }
    if (s->peripheral_charging) text(fb, 50, 149, "+", 1, 1);

    if (!s->peripheral_connected) {
        BOX(0, 66, 68, 29, 1);
        text(fb, 22, 71, "NO", 2, 0);
        text(fb, 13, 83, "CARRIER", 7, 0);
    }
}

static void reverse(uint8_t *fb, const ksm_state_t *s) {
    if (s->mods & KSM_MOD_GUI) return;                 /* default: white on black */
    for (unsigned i = 0; i < KSM_FB_BYTES; i++) fb[i] = (uint8_t)~fb[i];
}

void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    left(fb, s);
    reverse(fb, s);
}

void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    right_side(fb, s);
    reverse(fb, s);
}
