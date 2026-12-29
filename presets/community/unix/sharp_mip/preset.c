// Animation: balanced
/* UNIX: a tiny workstation. Sharp MiP 68x160, integer only.
 * Left: a shell that types while you do. tty = BT profile, directory =
 * layer. Ctrl: ^C. GUI: sudo. Right: htop. Bars = WPM history, PWR =
 * battery (+ charging), modifiers and locks show up as processes.
 * Link lost: kernel panic.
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

static void shell(uint8_t *fb, const ksm_state_t *s) {
    static const char *const CMD[4] = {"ls", "uname -sr", "whoami", "make"};
    static const char *const OUT[4][3] = {
        {"bin  etc", "dev  usr", "tmp  var"}, {"Linux", "6.12.0", ""},
        {"root... jk", "you", ""},           {"cc -O2", "ld a.out", "done."}};
    uint32_t t = s->now_ms;
    int k = (int)(t / 3000u % 4u);
    int step = s->wpm ? (int)(t % 3000u / 150u) : 0;

    char tty[5] = {'t', 't', 'y', '1', 0};             /* header */
    if (s->transport == KSM_TRANSPORT_BLE) tty[3] = (char)('1' + s->active_profile % 5);
    BOX(0, 0, 68, 11, 1);
    text(fb, 2, 2, s->transport == KSM_TRANSPORT_USB ? "ttyUSB0" : tty, 7, 0);

    /* Scrollback: the previous command and its output */
    int prev = (k + 3) % 4;
    text(fb, 0, 15, "$ ", 2, 1);
    text(fb, 12, 15, CMD[prev], 9, 1);
    for (int i = 0; i < 3; i++) text(fb, 0, 26 + i * 10, OUT[prev][i], 11, 1);

    char dir[12] = "~/";                               /* prompt: ~/layer */
    int n = slen(s->layer_name, 8);
    for (int i = 0; i < n; i++) dir[2 + i] = s->layer_name[i];
    dir[2 + n] = 0;
    text(fb, 0, 60, dir, 11, 1);

    int y = 71;
    text(fb, 0, y, (s->mods & KSM_MOD_GUI) ? "#" : "$", 1, 1);
    int x = 12, len = slen(CMD[k], 9);
    if (s->mods & KSM_MOD_GUI) {
        text(fb, x, y, "sudo !!", 7, 1);
        x += 42;
        len = 0;
    } else if (s->mods & KSM_MOD_CTRL) {
        text(fb, x, y, "^C", 2, 1);
        x += 12;
        len = 0;
    } else {
        int typed = step < len ? step : len;
        text(fb, x, y, CMD[k], typed, 1);
        x += typed * 6;
        if (step > len + 2)
            for (int i = 0; i < 3 && i < step - len - 2; i++)
                text(fb, 0, 82 + i * 10, OUT[k][i], 11, 1);
    }
    if (t / 500u % 2u == 0u) BOX(x, y - 1, 5, 9, 1);

    char bat[6] = "--";                                /* battery */
    if (s->central_battery <= 100u) ksm_format_u8(bat, s->central_battery, "%");
    text(fb, 0, 112, s->central_charging ? "BAT+" : "BAT", 4, 1);
    text(fb, 68 - slen(bat, 4) * 6, 112, bat, 4, 1);

    /* A little CRT with a face */
    ksm_rect(fb, 17, 123, 34, 26, 1);
    ksm_rect(fb, 20, 126, 28, 20, 1);
    int blink = t % 3700u < 150u;
    BOX(27, blink ? 133 : 131, 3, blink ? 1 : 4, 1);
    BOX(38, blink ? 133 : 131, 3, blink ? 1 : 4, 1);
    BOX(29, 140, 10, (s->wpm && t / 150u % 2u) ? 3 : 1, 1); /* chatters */
    BOX(30, 149, 8, 3, 1);
    BOX(22, 152, 24, 3, 1);
}

static void htop(uint8_t *fb, const ksm_state_t *s) {
    BOX(0, 0, 68, 11, 1);
    text(fb, 2, 2, "htop", 4, 0);
    char n[6];
    ksm_format_u8(n, s->wpm, "");
    text(fb, 48, 2, n, 3, 0);

    for (int i = 0; i < (int)KSM_WPM_SAMPLES; i++) {   /* "cores" */
        int y = 14 + i * 6;
        int w = s->wpm_history[i] > 150 ? 150 : s->wpm_history[i];
        text(fb, 0, y - 1, "[", 1, 1);
        text(fb, 63, y - 1, "]", 1, 1);
        for (int x = 0; x < w * 56 / 150; x += 3) BOX(6 + x, y, 2, 5, 1);
    }

    uint8_t b = s->peripheral_battery;
    char pct[6] = "--";
    if (b <= 100u) ksm_format_u8(pct, b, "%");
    text(fb, 0, 77, s->peripheral_charging ? "PWR+" : "PWR", 4, 1);
    text(fb, 68 - slen(pct, 4) * 6, 77, pct, 4, 1);
    ksm_rect(fb, 0, 86, 68, 7, 1);
    if (b <= 100u) BOX(2, 88, b * 64 / 100, 3, 1);

    BOX(0, 97, 68, 11, 1);                             /* process list */
    text(fb, 2, 99, "PID CMD", 7, 0);
    const struct { uint8_t on; const char *pid; const char *cmd; } P[] = {
        {1, "1", "init"},
        {(s->mods & KSM_MOD_SHIFT) != 0, "10", "shiftd"},
        {(s->mods & KSM_MOD_CTRL) != 0, "11", "ctrld"},
        {(s->mods & KSM_MOD_ALT) != 0, "12", "altd"},
        {(s->mods & KSM_MOD_GUI) != 0, "13", "guid"},
        {(s->locks & KSM_LOCK_CAPS) != 0, "20", "capsd"},
        {(s->locks & KSM_LOCK_CAPS_WORD) != 0, "21", "cwordd"},
        {(s->locks & KSM_LOCK_NUM) != 0, "22", "numd"},
        {(s->locks & KSM_LOCK_SCROLL) != 0, "23", "scrld"},
    };
    int y = 111;
    for (unsigned i = 0; i < sizeof P / sizeof P[0] && y < 150; i++) {
        if (!P[i].on) continue;
        text(fb, 0, y, P[i].pid, 2, 1);
        text(fb, 18, y, P[i].cmd, 8, 1);
        y += 9;
    }
    text(fb, 0, 152, "load", 4, 1);
    char load[5] = {(char)('0' + s->wpm / 100), '.', (char)('0' + s->wpm / 10 % 10),
                    (char)('0' + s->wpm % 10), 0};
    text(fb, 44, 152, load, 4, 1);
}

static void panic(uint8_t *fb, uint32_t t) {
    static const char *const L[] = {"KERNEL", "PANIC", "", "not syncing", "split link",
                                    "lost", "", "---[ end"};
    for (int i = 0; i < 8; i++) text(fb, 0, 20 + i * 12, L[i], 11, 1);
    if (t / 500u % 2u) BOX(0, 118, 6, 9, 1);
}

static void invert(uint8_t *fb) {
    for (unsigned i = 0; i < KSM_FB_BYTES; i++) fb[i] = (uint8_t)~fb[i];
}

void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    shell(fb, s);
    invert(fb);
}

void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    if (s->peripheral_connected) htop(fb, s);
    else panic(fb, s->now_ms);
    invert(fb);
}
