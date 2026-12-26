// Animation: balanced
/* ROLLING (OLED 64x128, no logos). Left: pacman -Syu that upgrades while
 * you type, layer as hostname. Right: a rolling boulder, held modifiers as
 * [OK], lock flags, last key, WPM. Blank after 60 s idle.
 */
#include "oled_canvas.h"

static void clip(kso_canvas_t *c, int x, int y, const char *s, int max) {
    for (int i = 0; i < max && s[i]; i++) kso_draw_char(c, x + i * 6, y, s[i], true);
}

static void number(kso_canvas_t *c, int x, int y, int v) {
    char n[4] = {(char)('0' + v / 100), (char)('0' + v / 10 % 10), (char)('0' + v % 10), 0};
    kso_draw_text(c, x, y, n + (v < 10 ? 2 : v < 100 ? 1 : 0), true);
}

static void upgrade(kso_canvas_t *c, const kso_state_t *s) {
    static const char *const PKG[8] = {"linux", "glibc", "mesa", "systemd",
                                       "neovim", "gcc", "openssl", "pacman"};
    uint32_t t = s->wpm ? s->now_ms / 100u : 0u;
    int now = (int)(t / 20u % 8u), pct = (int)(t % 20u) * 5 + 5;

    clip(c, 2, 0, s->layer_name, 10);
    kso_hline(c, 0, 9, 64, true);
    kso_draw_text(c, 0, 13, "$ pacman", true);
    kso_draw_text(c, 12, 22, "-Syu", true);
    kso_draw_text(c, 0, 34, ":: Sync", true);
    for (int i = 0; i < 4; i++) {
        kso_draw_text(c, 0, 45 + i * 10, PKG[(now + 4 + i) % 8], true);
        kso_draw_text(c, 52, 45 + i * 10, "ok", true);
    }
    kso_draw_text(c, 0, 88, PKG[now], true);
    kso_rect(c, 0, 98, 64, 8, true);
    for (int x = 0; x < pct * 60 / 100; x += 4) kso_fill_rect(c, 2 + x, 100, 3, 4, true);
    number(c, pct == 100 ? 40 : pct < 10 ? 52 : 46, 109, pct);
    kso_draw_char(c, 58, 109, '%', true);
    kso_draw_text(c, 0, 120, "btw.", true);
    if (s->now_ms / 500u % 2u == 0u) kso_fill_rect(c, 28, 120, 5, 7, true);
}

static void boulder(kso_canvas_t *c, const kso_state_t *s) {
    static const int8_t D[8][2] = {{12,0},{8,8},{0,12},{-8,8},{-12,0},{-8,-8},{0,-12},{8,-8}};
    int wpm = s->wpm > 150 ? 150 : s->wpm;
    uint32_t t = s->wpm ? s->now_ms * (uint32_t)(20 + wpm) / 8000u : 0u;
    int cx = 32, cy = 15, spin = (int)(t % 8u);

    for (int y = -15; y <= 15; y++)
        for (int x = -15; x <= 15; x++) {
            int d = x * x + y * y;
            if (d <= 240 && d >= 182) kso_px(c, cx + x, cy + y, true);
        }
    for (int i = 0; i < 3; i++) {
        int k = (spin + i * 3) % 8;
        kso_fill_rect(c, cx + D[k][0] * (5 + i) / 9 - 2, cy + D[k][1] * (5 + i) / 9 - 1, 3, 3, true);
    }
    kso_hline(c, 0, 32, 64, true);
    for (int i = 0; i < 6; i++)
        kso_hline(c, (int)((uint32_t)(i * 12 + 72) - t * 3u % 72u) % 72 - 5, 35 + i % 2 * 2, 3, true);
    if (wpm > 60)
        for (int i = 0; i < 3; i++) kso_hline(c, 2, 7 + i * 7, 10 - i * 2, true);

    static const uint8_t M[4] = {KSO_MOD_SHIFT, KSO_MOD_CTRL, KSO_MOD_ALT, KSO_MOD_GUI};
    static const char *const U[4] = {"shift", "ctrl", "alt", "gui"};
    for (int i = 0; i < 4; i++) {
        int y = 44 + i * 10;
        kso_draw_text(c, 0, y, (s->mods & M[i]) ? "[OK]" : " -- ", true);
        kso_draw_text(c, 28, y, U[i], true);
    }
    if (s->locks & KSO_LOCK_CAPS) kso_draw_text(c, 0, 86, "CAPS", true);
    if (s->locks & KSO_LOCK_CAPS_WORD) kso_draw_text(c, 40, 86, "WORD", true);
    if (s->locks & KSO_LOCK_NUM) kso_draw_text(c, 0, 96, "NUM", true);
    if (s->locks & KSO_LOCK_SCROLL) kso_draw_text(c, 40, 96, "SCR", true);
    kso_draw_char(c, 0, 108, '>', true);
    clip(c, 7, 108, s->last_key, 9);
    kso_draw_text(c, 0, 120, "wpm", true);
    number(c, 46, 120, s->wpm);
}

void kso_preset_render(kso_canvas_t *c, const kso_state_t *s) {
    kso_clear(c);
    if (s->now_ms - s->last_press_ms > 60000u) return;  /* burn-in guard */
    if (s->is_left) upgrade(c, s);
    else boulder(c, s);
}
