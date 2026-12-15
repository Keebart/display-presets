/*
 * Keebart Studio — Starter 64x128 OLED Display Preset ("Minimal Pulse")
 *
 * Customize this file to design your own left and right OLED screens.
 * - Pure C11, integer-only, zero heap allocation, no QMK internals.
 * - Startup splash (2.5s) and idle sleep are handled automatically by firmware.
 * - Preview locally or push to GitHub to build ready-to-flash .uf2 files.
 */
#include "oled_canvas.h"

/* === HELPER WIDGETS ======================================================= */

static void draw_mod_pill(kso_canvas_t *c, int x, int y, const char *label, bool active) {
    const int w = 26;
    const int h = 15;
    if (active) {
        kso_fill_round_rect(c, x, y, w, h, 3, true);
        kso_draw_text_centered(c, x + w / 2, y + 4, label, false);
    } else {
        kso_round_rect(c, x, y, w, h, 3, true);
        kso_draw_text_centered(c, x + w / 2, y + 4, label, true);
    }
}

static void draw_lock_badge(
    kso_canvas_t *c,
    int cx,
    int cy,
    const char *glyph,
    bool active,
    bool pulsing,
    uint32_t now_ms
) {
    if (active) {
        kso_fill_round_rect(c, cx - 8, cy - 6, 17, 13, 3, true);
        kso_draw_text_centered(c, cx + 1, cy - 3, glyph, false);
    } else if (pulsing) {
        if (((now_ms / 400u) & 1u) == 0u) {
            kso_round_rect(c, cx - 8, cy - 6, 17, 13, 3, true);
        }
        kso_draw_text_centered(c, cx + 1, cy - 3, glyph, true);
    } else {
        kso_fill_rect(c, cx - 1, cy - 1, 2, 2, true);
    }
}

/* === LEFT DISPLAY: STATUS & TELEMETRY ===================================== */

static void render_left(kso_canvas_t *c, const kso_state_t *s) {
    /* 1. Active layer badge with automatic horizontal marquee for long names */
    const char *layer_label = s->layer_name[0] ? s->layer_name : "BASE";
    kso_fill_round_rect(c, 3, 4, 58, 17, 4, true);
    kso_draw_marquee_centered(c, 7, 50, 9, layer_label, s->now_ms, false);

    /* 2. Layer indicator strip (shows 8-layer window around active layer) */
    uint8_t base = s->layer >= 8u ? (uint8_t)(s->layer - 7u) : 0u;
    int px = 7;
    for (uint8_t i = 0; i < 8u; i++) {
        if ((uint8_t)(base + i) == s->layer) {
            kso_fill_round_rect(c, px, 26, 9, 3, 1, true);
            px += 12;
        } else {
            kso_fill_rect(c, px, 27, 2, 2, true);
            px += 6;
        }
    }

    /* Subtle dotted divider */
    for (int x = 8; x <= 55; x += 3) {
        kso_px(c, x, 35, true);
    }

    /* 3. 2x2 Modifier pills */
    draw_mod_pill(c, 4, 42, "SHF", (s->mods & KSO_MOD_SHIFT) != 0u);
    draw_mod_pill(c, 34, 42, "CTL", (s->mods & KSO_MOD_CTRL) != 0u);
    draw_mod_pill(c, 4, 61, "ALT", (s->mods & KSO_MOD_ALT) != 0u);
    draw_mod_pill(c, 34, 61, "GUI", (s->mods & KSO_MOD_GUI) != 0u);

    /* 4. Host locks + Caps Word */
    bool caps = (s->locks & KSO_LOCK_CAPS) != 0u;
    bool caps_word = (s->locks & KSO_LOCK_CAPS_WORD) != 0u;
    bool num = (s->locks & KSO_LOCK_NUM) != 0u;
    bool scrl = (s->locks & KSO_LOCK_SCROLL) != 0u;
    draw_lock_badge(c, 14, 90, "C", caps, !caps && caps_word, s->now_ms);
    draw_lock_badge(c, 32, 90, "N", num, false, s->now_ms);
    draw_lock_badge(c, 50, 90, "S", scrl, false, s->now_ms);

    /* 5. Last pressed key chip with brief press flash */
    uint32_t since_press = (uint32_t)(s->now_ms - s->last_press_ms);
    bool recent = (s->left_presses + s->right_presses) > 0u && since_press < 180u;
    if (s->last_key[0] && recent) {
        kso_fill_round_rect(c, 4, 106, 56, 17, 3, true);
        kso_draw_marquee_centered(c, 8, 48, 111, s->last_key, s->now_ms, false);
    } else if (s->last_key[0]) {
        kso_round_rect(c, 4, 106, 56, 17, 3, true);
        kso_draw_marquee_centered(c, 8, 48, 111, s->last_key, s->now_ms, true);
    } else {
        kso_round_rect(c, 4, 106, 56, 17, 3, true);
        kso_fill_rect(c, 25, 114, 2, 2, true);
        kso_fill_rect(c, 31, 114, 2, 2, true);
        kso_fill_rect(c, 37, 114, 2, 2, true);
    }
}

/* === RIGHT DISPLAY: REACTIVE PULSE RIBBON ================================= */

static void draw_corner_reticles(kso_canvas_t *c) {
    /* Top-left & top-right */
    kso_hline(c, 3, 4, 7, true);
    kso_vline(c, 3, 4, 7, true);
    kso_hline(c, 54, 4, 7, true);
    kso_vline(c, 60, 4, 7, true);
    /* Bottom-left & bottom-right */
    kso_hline(c, 3, 123, 7, true);
    kso_vline(c, 3, 117, 7, true);
    kso_hline(c, 54, 123, 7, true);
    kso_vline(c, 60, 117, 7, true);
}

static void render_right(kso_canvas_t *c, const kso_state_t *s) {
    draw_corner_reticles(c);

    /* Compute smooth typing energy (0..16) from recent keypresses and WPM */
    uint32_t total = s->left_presses + s->right_presses;
    uint32_t since_press = (uint32_t)(s->now_ms - s->last_press_ms);
    int burst = 0;
    if (total > 0u && since_press < 1400u) {
        burst = (int)((1400u - since_press) * 12u / 1400u);
    }
    int wpm_boost = (int)(s->wpm > 100u ? 100u : s->wpm) / 14;
    int amp = 6 + burst + wpm_boost;
    if (amp > 22) amp = 22;

    /* Subtle center horizon axis */
    const int mid_y = 54;
    for (int x = 6; x <= 57; x += 4) {
        kso_px(c, x, mid_y, true);
    }

    /* Dual oscillating ribbons */
    uint32_t t1 = s->now_ms / (burst > 2 ? 55u : 130u);
    uint32_t t2 = s->now_ms / (burst > 2 ? 85u : 190u);
    int prev_y = mid_y;
    for (int x = 5; x <= 58; x++) {
        /* Taper amplitude smoothly at the left and right edges */
        int dist_edge = x - 5;
        if (58 - x < dist_edge) dist_edge = 58 - x;
        int env = dist_edge < 12 ? (amp * dist_edge) / 12 : amp;

        int wave1 = (kso_sin32((uint32_t)x / 2u + t1) * env) / 127;
        int y1 = mid_y + wave1;
        if (x > 5) {
            kso_line(c, x - 1, prev_y, x, y1, true);
        } else {
            kso_px(c, x, y1, true);
        }
        prev_y = y1;

        /* Dotted secondary harmonic wave */
        if ((x & 1) == 0) {
            int wave2 = (kso_sin32((uint32_t)x + t2 + 9u) * (env * 2 / 3)) / 127;
            kso_px(c, x, mid_y - wave2, true);
        }
    }

    /* Rising sparks during active typing */
    if (burst > 1) {
        for (uint32_t i = 0; i < 5u; i++) {
            uint32_t age = (s->now_ms + i * 260u + total * 53u) % 1200u;
            int sx = 10 + (int)(((i * 19u + total * 7u) % 44u));
            int sy = 44 - (int)(age * 28u / 1200u);
            kso_px(c, sx, sy, true);
            if (age < 450u) {
                kso_px(c, sx, sy + 1, true);
            }
        }
    }

    /* Minimal equalizer bars along the lower section */
    for (int i = 0; i < 10; i++) {
        int bx = 8 + i * 5;
        int phase = kso_sin32(s->now_ms / 110u + (uint32_t)i * 4u + total);
        int base_h = 3 + ((phase + 127) * (4 + burst / 2)) / 254;
        if (base_h > 18) base_h = 18;
        kso_fill_rect(c, bx, 114 - base_h, 3, base_h, true);
    }
}

/* === ENTRY POINT ========================================================== */

void kso_preset_render(kso_canvas_t *canvas, const kso_state_t *state) {
    kso_clear(canvas);
    if (state->is_left) {
        render_left(canvas, state);
    } else {
        render_right(canvas, state);
    }
}
