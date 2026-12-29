// Animation: balanced
/* ROLLING: an Arch user's day. Sharp MiP 68x160, integer only, no logos.
 * Left: pacman -Syu that upgrades while you type; layer as the hostname,
 * BT profile as the tty, battery. Right: a boulder "rolling release",
 * modifier units as [OK], lock flags, last key, battery.
 * GUI: light theme. Link lost: failed to sync.
 */
#include "mip_canvas.h"

#define BOX(x, y, w, h, on) ksm_fill_rect(fb, (x), (y), (w), (h), (on))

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

static void power(uint8_t *fb, uint8_t b, int charging) {
    char n[6] = "--";
    if (b <= 100u) ksm_format_u8(n, b, "%");
    BOX(0, 148, 68, 12, 1);
    text(fb, 2, 151, charging ? "AC" : "BAT", 3, 0);
    text(fb, 66 - slen(n, 4) * 6, 151, n, 4, 0);
}

static void upgrade(uint8_t *fb, const ksm_state_t *s) {
    static const char *const PKG[8] = {"linux", "glibc", "mesa", "systemd",
                                       "neovim", "gcc", "openssl", "pacman"};
    uint32_t t = s->wpm ? s->now_ms / 100u : 0u;       /* pauses when idle */
    int now = (int)(t / 20u % 8u), pct = (int)(t % 20u) * 5 + 5;

    char host[9] = {0};
    for (int i = 0; i < 6 && s->layer_name[i]; i++) host[i] = s->layer_name[i];
    int n = slen(host, 6);
    host[n] = ' ';
    BOX(0, 0, 68, 11, 1);
    text(fb, 2, 2, host, 7, 0);
    char tty[2] = {(char)('1' + (s->transport == KSM_TRANSPORT_BLE ? s->active_profile % 5 : 0)), 0};
    text(fb, 56, 2, s->transport == KSM_TRANSPORT_USB ? "U" : tty, 1, 0);

    text(fb, 0, 15, "$ pacman", 8, 1);
    text(fb, 12, 24, "-Syu", 4, 1);
    text(fb, 0, 36, ":: Sync", 7, 1);
    for (int i = 0; i < 4; i++) {                      /* finished packages */
        int k = (now + 4 + i) % 8;
        text(fb, 0, 48 + i * 10, PKG[k], 7, 1);
        text(fb, 56, 48 + i * 10, "ok", 2, 1);
    }
    text(fb, 0, 92, PKG[now], 11, 1);
    ksm_rect(fb, 0, 102, 68, 9, 1);
    for (int x = 2; x < 2 + pct * 64 / 100; x += 4) BOX(x, 104, 3, 5, 1);
    char p[6];
    ksm_format_u8(p, (uint8_t)pct, "%");
    text(fb, 68 - slen(p, 4) * 6, 114, p, 4, 1);
    text(fb, 0, 130, "btw.", 4, 1);
    if (s->now_ms / 500u % 2u == 0u) BOX(28, 130, 5, 7, 1);
    power(fb, s->central_battery, s->central_charging);
}

static void boulder(uint8_t *fb, const ksm_state_t *s) {
    /* Eight directions, radius 13 */
    static const int8_t D[8][2] = {{13,0},{9,9},{0,13},{-9,9},{-13,0},{-9,-9},{0,-13},{9,-9}};
    int wpm = s->wpm > 150 ? 150 : s->wpm;
    uint32_t t = s->wpm ? s->now_ms * (uint32_t)(20 + wpm) / 8000u : 0u;
    int cx = 34, cy = 29, spin = (int)(t % 8u);

    BOX(0, 0, 68, 11, 1);
    text(fb, 4, 2, "ROLLING", 7, 0);
    for (int y = -16; y <= 16; y++)
        for (int x = -16; x <= 16; x++) {
            int d = x * x + y * y;
            if (d <= 272 && d >= 210) ksm_px(fb, cx + x, cy + y, 1);
        }
    for (int i = 0; i < 3; i++) {                      /* pebble marks */
        int k = (spin + i * 3) % 8;
        BOX(cx + D[k][0] * (5 + i) / 9 - 2, cy + D[k][1] * (5 + i) / 9 - 2, 4, 3 + i % 2, 1);
    }
    BOX(0, 47, 68, 1, 1);                              /* ground */
    for (int i = 0; i < 6; i++)
        BOX((int)((uint32_t)(i * 13 + 78) - t * 3u % 78u) % 78 - 5, 50 + i % 2 * 3, 3, 1, 1);
    if (wpm > 60)
        for (int i = 0; i < 3; i++) BOX(2, 20 + i * 8, 10 - i * 2, 1, 1);

    static const uint8_t M[4] = {KSM_MOD_SHIFT, KSM_MOD_CTRL, KSM_MOD_ALT, KSM_MOD_GUI};
    static const char *const U[4] = {"shift", "ctrl", "alt", "gui"};
    for (int i = 0; i < 4; i++) {                      /* unit status */
        int held = (s->mods & M[i]) != 0, y = 62 + i * 11;
        if (held) BOX(0, y - 2, 25, 11, 1);
        text(fb, 1, y, held ? " OK " : " -- ", 4, held ? 0 : 1);
        text(fb, 30, y, U[i], 5, 1);
    }
    if (s->locks & KSM_LOCK_CAPS) text(fb, 0, 108, "CAPS", 4, 1);
    if (s->locks & KSM_LOCK_CAPS_WORD) text(fb, 44, 108, "WORD", 4, 1);
    if (s->locks & KSM_LOCK_NUM) text(fb, 0, 118, "NUM", 3, 1);
    if (s->locks & KSM_LOCK_SCROLL) text(fb, 44, 118, "SCR", 3, 1);
    text(fb, 0, 130, ">", 1, 1);
    text(fb, 8, 130, s->last_key, 9, 1);
    char n[6];
    ksm_format_u8(n, s->wpm, "");
    text(fb, 0, 140, "wpm", 3, 1);
    text(fb, 68 - slen(n, 3) * 6, 140, n, 3, 1);
    power(fb, s->peripheral_battery, s->peripheral_charging);
}

static void theme(uint8_t *fb, const ksm_state_t *s) {
    if (s->mods & KSM_MOD_GUI) return;                 /* default: dark */
    for (unsigned i = 0; i < KSM_FB_BYTES; i++) fb[i] = (uint8_t)~fb[i];
}

void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    upgrade(fb, s);
    theme(fb, s);
}

void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    if (s->peripheral_connected) {
        boulder(fb, s);
    } else {
        static const char *const E[5] = {"error:", "failed to", "sync all", "databases", "(split)"};
        for (int i = 0; i < 5; i++) text(fb, 0, 40 + i * 12, E[i], 11, 1);
        power(fb, s->peripheral_battery, s->peripheral_charging);
    }
    theme(fb, s);
}
