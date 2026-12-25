// Animation: balanced
/* VIM (OLED 64x128). Mode: idle NORMAL, typing INSERT, Shift VISUAL,
 * Ctrl V-BLOCK, Alt REPLACE, GUI COMMAND. Left: buffer, layer, last key.
 * Right: mode letter, WPM history, lock flags. Blank after 60 s idle.
 */
#include "oled_canvas.h"

typedef struct { char letter; const char *name; } mode_info_t;

static mode_info_t mode_of(const kso_state_t *s) {
    if (s->mods & KSO_MOD_GUI) return (mode_info_t){'C', "COMMAND"};
    if (s->mods & KSO_MOD_ALT) return (mode_info_t){'R', "REPLACE"};
    if (s->mods & KSO_MOD_CTRL) return (mode_info_t){'V', "V-BLOCK"};
    if (s->mods & KSO_MOD_SHIFT) return (mode_info_t){'V', "VISUAL"};
    if (s->wpm) return (mode_info_t){'I', "INSERT"};
    return (mode_info_t){'N', "NORMAL"};
}

static void clip(kso_canvas_t *c, int x, int y, const char *s, int max) {
    for (int i = 0; i < max && s[i]; i++) kso_draw_char(c, x + i * 6, y, s[i], true);
}

static void editor(kso_canvas_t *c, const kso_state_t *s) {
    static const char *const CODE[] = {"#include", "", "main()", "{", " for(;;)",
                                       "  type();", " exit(0);", "}"};
    mode_info_t m = mode_of(s);
    int total = 0;
    for (int i = 0; i < 8; i++) {
        int k = 0;
        while (CODE[i][k]) k++;
        total += k + 1;
    }
    int typed = s->wpm ? (int)(s->now_ms / 120u % (uint32_t)(total + 8)) : total;
    int cur = 7, col = 1;
    for (int i = 0, left = typed; i < 8; i++) {
        int k = 0;
        while (CODE[i][k]) k++;
        if (left > k) { left -= k + 1; continue; }
        cur = i;
        col = left;
        break;
    }
    for (int i = 0; i < 10; i++) {
        int y = i * 10;
        if (i > cur) { kso_draw_char(c, 0, y, '~', true); continue; }
        int rel = cur - i;
        kso_draw_char(c, 0, y, (char)('0' + (rel ? rel : i + 1)), true);
        clip(c, 7, y, CODE[i], i == cur ? col : 9);
    }
    int cx = 7 + (col > 8 ? 8 : col) * 6, cy = cur * 10;
    if (s->now_ms / 500u % 2u == 0u) kso_fill_rect(c, cx, cy, m.letter == 'I' ? 1 : 5, 8, true);
    if (s->mods & (KSO_MOD_SHIFT | KSO_MOD_CTRL)) {     /* selection outline */
        kso_rect(c, 6, 19, (s->mods & KSO_MOD_CTRL) ? 20 : 57, 31, true);
    }
    kso_hline(c, 0, 103, 64, true);                     /* status line */
    clip(c, 0, 107, s->layer_name, 10);
    if (m.letter == 'C') clip(c, 0, 119, ":wq", 3);
    else clip(c, 0, 119, m.letter == 'N' ? s->last_key : m.name, 10);
}

static void side(kso_canvas_t *c, const kso_state_t *s) {
    static uint8_t history[10];
    static uint32_t sampled;
    if (s->now_ms - sampled >= 1000u) {
        sampled = s->now_ms;
        for (int i = 0; i < 9; i++) history[i] = history[i + 1];
        history[9] = s->wpm;
    }
    mode_info_t m = mode_of(s);
    kso_rect(c, 10, 0, 44, 48, true);                   /* big mode letter */
    const uint8_t *g = KSO_FONT_5X7[m.letter - 32];
    for (int x = 0; x < 5; x++)
        for (int y = 0; y < 7; y++)
            if (g[x] & (1u << y)) kso_fill_rect(c, 17 + x * 6, 3 + y * 6, 6, 6, true);
    kso_draw_text_centered(c, 32, 52, m.name, true);

    kso_draw_text(c, 0, 66, "WPM", true);
    char n[4] = {(char)('0' + s->wpm / 100), (char)('0' + s->wpm / 10 % 10), (char)('0' + s->wpm % 10), 0};
    kso_draw_text(c, 46, 66, n, true);
    for (int i = 0; i < 10; i++) {
        int h = 1 + (history[i] > 150 ? 150 : history[i]) / 6;
        kso_fill_rect(c, 2 + i * 6, 103 - h, 4, h, true);
    }
    if (s->locks & KSO_LOCK_CAPS) kso_draw_text(c, 0, 108, "[CAPS]", true);
    if (s->locks & KSO_LOCK_CAPS_WORD) kso_draw_text(c, 40, 108, "[CW]", true);
    if (s->locks & KSO_LOCK_NUM) kso_draw_text(c, 0, 119, "[NUM]", true);
    if (s->locks & KSO_LOCK_SCROLL) kso_draw_text(c, 34, 119, "[SCR]", true);
}

void kso_preset_render(kso_canvas_t *c, const kso_state_t *s) {
    kso_clear(c);
    if (s->now_ms - s->last_press_ms > 60000u) return;  /* burn-in guard */
    if (s->is_left) editor(c, s);
    else side(c, s);
}
