// Animation: balanced
/* UNIX (OLED 64x128). Left: a shell that types while you do, directory =
 * layer, Ctrl: ^C, GUI: sudo. Right: htop with WPM history, modifiers and
 * locks as processes. Blank after 60 s idle.
 */
#include "oled_canvas.h"

static int slen(const char *s, int max) {
    int n = 0;
    while (n < max && s[n]) n++;
    return n;
}

static void clip(kso_canvas_t *c, int x, int y, const char *s, int max) {
    for (int i = 0; i < max && s[i]; i++) kso_draw_char(c, x + i * 6, y, s[i], true);
}

static void shell(kso_canvas_t *c, const kso_state_t *s) {
    static const char *const CMD[4] = {"ls", "uname", "whoami", "make"};
    static const char *const OUT[4][3] = {
        {"bin  etc", "dev  usr", "tmp  var"}, {"Linux", "", ""},
        {"root..jk", "you", ""},             {"cc -O2", "ld a.out", "done."}};
    uint32_t t = s->now_ms;
    int k = (int)(t / 3000u % 4u), prev = (k + 3) % 4;
    int step = s->wpm ? (int)(t % 3000u / 150u) : 0;

    kso_draw_text(c, 2, 0, "tty1", true);
    kso_hline(c, 0, 9, 64, true);
    kso_draw_text(c, 0, 13, "$", true);
    clip(c, 12, 13, CMD[prev], 8);
    for (int i = 0; i < 3; i++) clip(c, 0, 23 + i * 9, OUT[prev][i], 10);

    kso_draw_text(c, 0, 53, "~/", true);                 /* prompt: ~/layer */
    clip(c, 12, 53, s->layer_name, 8);
    kso_draw_char(c, 0, 63, (s->mods & KSO_MOD_GUI) ? '#' : '$', true);
    int x = 12, len = slen(CMD[k], 8);
    if (s->mods & KSO_MOD_GUI) {
        kso_draw_text(c, x, 63, "sudo !!", true);
        x += 42;
    } else if (s->mods & KSO_MOD_CTRL) {
        kso_draw_text(c, x, 63, "^C", true);
        x += 12;
    } else {
        int typed = step < len ? step : len;
        clip(c, x, 63, CMD[k], typed);
        x += typed * 6;
        for (int i = 0; i < 3 && i < step - len - 2; i++) clip(c, 0, 73 + i * 9, OUT[k][i], 10);
    }
    if (t / 500u % 2u == 0u) kso_fill_rect(c, x, 62, 5, 9, true);

    kso_rect(c, 15, 101, 34, 22, true);                  /* CRT with a face */
    int blink = t % 3700u < 150u;
    kso_fill_rect(c, 24, blink ? 110 : 108, 3, blink ? 1 : 4, true);
    kso_fill_rect(c, 37, blink ? 110 : 108, 3, blink ? 1 : 4, true);
    kso_fill_rect(c, 27, 116, 10, (s->wpm && t / 150u % 2u) ? 3 : 1, true);
    kso_fill_rect(c, 28, 123, 8, 2, true);
    kso_fill_rect(c, 20, 125, 24, 2, true);
}

static void htop(kso_canvas_t *c, const kso_state_t *s) {
    static uint8_t history[8];
    static uint32_t sampled;
    if (s->now_ms - sampled >= 1000u) {
        sampled = s->now_ms;
        for (int i = 0; i < 7; i++) history[i] = history[i + 1];
        history[7] = s->wpm;
    }
    char n[4] = {(char)('0' + s->wpm / 100), (char)('0' + s->wpm / 10 % 10), (char)('0' + s->wpm % 10), 0};
    kso_draw_text(c, 2, 0, "htop", true);
    kso_draw_text(c, 44, 0, n, true);
    kso_hline(c, 0, 9, 64, true);
    for (int i = 0; i < 8; i++) {
        int y = 13 + i * 7;
        int w = history[i] > 150 ? 150 : history[i];
        kso_vline(c, 0, y, 5, true);
        kso_vline(c, 63, y, 5, true);
        for (int x = 0; x < w * 58 / 150; x += 3) kso_fill_rect(c, 3 + x, y, 2, 5, true);
    }
    kso_draw_text(c, 0, 72, "PID CMD", true);
    kso_hline(c, 0, 80, 64, true);
    const struct { uint8_t on; const char *pid; const char *cmd; } P[] = {
        {1, "1", "init"},
        {(s->mods & KSO_MOD_SHIFT) != 0, "10", "shiftd"},
        {(s->mods & KSO_MOD_CTRL) != 0, "11", "ctrld"},
        {(s->mods & KSO_MOD_ALT) != 0, "12", "altd"},
        {(s->mods & KSO_MOD_GUI) != 0, "13", "guid"},
        {(s->locks & KSO_LOCK_CAPS) != 0, "20", "capsd"},
        {(s->locks & KSO_LOCK_CAPS_WORD) != 0, "21", "cwordd"},
        {(s->locks & KSO_LOCK_NUM) != 0, "22", "numd"},
        {(s->locks & KSO_LOCK_SCROLL) != 0, "23", "scrld"},
    };
    int y = 83;
    for (unsigned i = 0; i < sizeof P / sizeof P[0] && y < 111; i++) {
        if (!P[i].on) continue;
        kso_draw_text(c, 0, y, P[i].pid, true);
        kso_draw_text(c, 18, y, P[i].cmd, true);
        y += 9;
    }
    kso_draw_text(c, 0, 120, "load", true);
    char load[5] = {n[0], '.', n[1], n[2], 0};
    kso_draw_text(c, 40, 120, load, true);
}

void kso_preset_render(kso_canvas_t *c, const kso_state_t *s) {
    kso_clear(c);
    if (s->now_ms - s->last_press_ms > 60000u) return;  /* burn-in guard */
    if (s->is_left) shell(c, s);
    else htop(c, s);
}
