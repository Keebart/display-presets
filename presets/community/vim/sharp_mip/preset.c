// Animation: balanced
/* VIM: a modal editor on your keyboard. Sharp MiP 68x160, integer only.
 * Mode: idle NORMAL, typing INSERT, Shift VISUAL, Ctrl V-BLOCK,
 * Alt REPLACE, GUI COMMAND. Left: tabline = BT profiles, buffer, status
 * line with layer and battery, last key. Right: big mode letter, WPM and
 * history, lock flags, charging, swap-file error when the link is lost.
 */
#include "mip_canvas.h"

#define BOX(x, y, w, h, on) ksm_fill_rect(fb, (x), (y), (w), (h), (on))

static void text(uint8_t *fb, int x, int y, int sc, const char *str, int max, uint8_t on) {
    for (int i = 0; i < max && str[i]; i++) {
        const uint8_t *g = ksm_font5x7(str[i]);
        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 7; row++)
                if (g[col] & (1u << row)) BOX(x + i * 6 * sc + col * sc, y + row * sc, sc, sc, on);
    }
}

typedef struct { char letter; const char *name; } mode_info_t;

static mode_info_t mode_of(const ksm_state_t *s) {
    if (s->mods & KSM_MOD_GUI) return (mode_info_t){'C', "COMMAND"};
    if (s->mods & KSM_MOD_ALT) return (mode_info_t){'R', "REPLACE"};
    if (s->mods & KSM_MOD_CTRL) return (mode_info_t){'V', "V-BLOCK"};
    if (s->mods & KSM_MOD_SHIFT) return (mode_info_t){'V', "VISUAL"};
    if (s->wpm) return (mode_info_t){'I', "INSERT"};
    return (mode_info_t){'N', "NORMAL"};
}

static void editor(uint8_t *fb, const ksm_state_t *s) {
    static const char *const CODE[] = {"#include", "", "int main()", "{", "  for(;;)",
                                       "    type();", "  return 0;", "}"};
    uint32_t t = s->now_ms;
    mode_info_t m = mode_of(s);

    for (int i = 0; i < (int)KSM_PROFILE_COUNT; i++) { /* tabline */
        char d[2] = {(char)('1' + i), 0};
        int x = i * 13 + 2;
        int on = s->transport == KSM_TRANSPORT_BLE && i == s->active_profile;
        if (on) BOX(x, 0, 11, 11, 1);
        text(fb, x + 3, 2, 1, d, 1, on ? 0 : 1);
        if (s->profiles_bonded & (1u << i)) BOX(x + 2, 11, 7, 1, 1);
    }
    BOX(0, 13, 68, 1, 1);

    /* Buffer: code types itself while you type */
    int total = 0;
    for (int i = 0; i < 8; i++) {
        int k = 0;
        while (CODE[i][k]) k++;
        total += k + 1;
    }
    int typed = s->wpm ? (int)(t / 120u % (uint32_t)(total + 8)) : total;
    int cur = 0, cur_col = 0, left = typed;
    for (int i = 0; i < 8; i++) {
        int k = 0;
        while (CODE[i][k]) k++;
        if (left > k) { left -= k + 1; continue; }
        cur = i;
        cur_col = left;
        break;
    }
    if (typed >= total) { cur = 7; cur_col = 1; }
    for (int i = 0; i < 11; i++) {
        int y = 16 + i * 11;
        if (i > cur) {
            text(fb, 0, y, 1, "~", 1, 1);
            continue;
        }
        int rel = cur - i;                             /* relativenumber */
        char n[2] = {(char)('0' + (rel ? rel : (i + 1))), 0};
        text(fb, 0, y, 1, n, 1, 1);
        BOX(6, y - 1, 1, 10, 1);
        text(fb, 8, y, 1, CODE[i], i == cur ? cur_col : 10, 1);
    }
    int cx = 8 + (cur_col > 9 ? 9 : cur_col) * 6, cy = 16 + cur * 11;
    if ((t / 500u) % 2u == 0u) {
        if (m.letter == 'I') BOX(cx, cy - 1, 1, 9, 1);
        else BOX(cx, cy - 1, 6, 9, 1);
    }
    if (s->mods & (KSM_MOD_SHIFT | KSM_MOD_CTRL)) {    /* selection */
        int w = (s->mods & KSM_MOD_CTRL) ? 18 : 60;
        for (int y = 37; y < 70; y++)
            for (int x = 8; x < 8 + w; x++) ksm_px(fb, x, y, !ksm_get_px(fb, x, y));
    }

    BOX(0, 137, 68, 11, 1);                            /* status line */
    char name[7] = {0};
    for (int i = 0; i < 6 && s->layer_name[i]; i++) name[i] = s->layer_name[i];
    text(fb, 1, 139, 1, name, 6, 0);
    char pct[6] = "--";
    if (s->central_battery <= 100u) ksm_format_u8(pct, s->central_battery, "%");
    text(fb, s->central_battery == 100u ? 44 : 50, 139, 1, pct, 4, 0);

    if (m.letter == 'C') {
        text(fb, 1, 151, 1, ":wq", 3, 1);
    } else if (m.letter != 'N') {
        text(fb, 1, 151, 1, m.name, 8, 1);
    } else {
        text(fb, 1, 151, 1, s->last_key, 11, 1);       /* showcmd */
    }
}

static void side(uint8_t *fb, const ksm_state_t *s) {
    mode_info_t m = mode_of(s);
    char letter[2] = {m.letter, 0};
    BOX(8, 2, 52, 60, 1);                              /* big mode letter */
    text(fb, 14, 4, 8, letter, 1, 0);
    int len = 0;
    while (m.name[len]) len++;
    text(fb, (68 - (len * 6 - 1)) / 2, 66, 1, m.name, len, 1);

    char n[6];
    ksm_format_u8(n, s->wpm, "");
    text(fb, 1, 79, 1, "WPM", 3, 1);
    text(fb, 31, 77, 2, n, 3, 1);
    for (int i = 0; i < (int)KSM_WPM_SAMPLES; i++) {
        int h = 1 + (s->wpm_history[i] > 150 ? 150 : s->wpm_history[i]) / 6;
        BOX(4 + i * 6, 118 - h, 5, h, 1);
    }

    if (!s->peripheral_connected) {
        BOX(0, 120, 68, 15, 1);
        text(fb, 4, 124, 1, "E325:SWAP!", 10, 0);
    } else {
        if (s->locks & KSM_LOCK_CAPS) text(fb, 1, 120, 1, "[CAPS]", 6, 1);
        if (s->locks & KSM_LOCK_CAPS_WORD) text(fb, 43, 120, 1, "[CW]", 4, 1);
        if (s->locks & KSM_LOCK_NUM) text(fb, 1, 129, 1, "[NUM]", 5, 1);
        if (s->locks & KSM_LOCK_SCROLL) text(fb, 37, 129, 1, "[SCR]", 5, 1);
    }

    BOX(0, 137, 68, 11, 1);
    char pct[6] = "--";
    if (s->peripheral_battery <= 100u) ksm_format_u8(pct, s->peripheral_battery, "%");
    text(fb, 1, 139, 1, pct, 4, 0);
    if (s->peripheral_charging) text(fb, 31, 139, 1, "[+]", 3, 0);
    text(fb, s->transport == KSM_TRANSPORT_USB ? 50 : 56, 139, 1,
         s->transport == KSM_TRANSPORT_USB ? "USB" : s->transport == KSM_TRANSPORT_BLE ? "BT" : "", 3, 0);
    text(fb, 1, 151, 1, ":set nu", 7, 1);
}

void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    editor(fb, s);
    for (unsigned i = 0; i < KSM_FB_BYTES; i++) fb[i] = (uint8_t)~fb[i]; /* dark theme */
}

void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    side(fb, s);
    for (unsigned i = 0; i < KSM_FB_BYTES; i++) fb[i] = (uint8_t)~fb[i];
}
