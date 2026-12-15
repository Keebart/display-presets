/* Starter Keebart Sharp MiP preset (68x160 monochrome reflective display).
 *
 * Edit this file and preview live in your browser:
 *   python3 preview.py --display sharp_mip
 *
 * Build rules (strict C11 freestanding):
 *   - Only include "mip_canvas.h" (or "mip_preset.h") + <stdint.h> / <stdbool.h> / <stddef.h>.
 *   - No dynamic memory, no libc stdio, no continuous polling timers.
 *   - Left (central) and Right (peripheral) render independently from ksm_state_t.
 */
#include "mip_canvas.h"

/* Left half (Central): wireless status, 5 BT profiles, WPM sparkline, layer, mods, last key. */
void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    if (!s) {
        return;
    }

    /* 1. Top wireless bar: battery + charging bolt + % + connectivity icon */
    ksm_icon_battery(fb, 2, 3, s->central_battery, s->central_charging);
    char pct[6];
    if (s->central_battery <= 100u) {
        ksm_format_u8(pct, s->central_battery, "%");
    } else {
        pct[0] = '-';
        pct[1] = '-';
        pct[2] = '%';
        pct[3] = '\0';
    }
    ksm_text3x5(fb, 23, 5, pct, 1);

    if (s->transport == KSM_TRANSPORT_USB) {
        ksm_icon_usb(fb, 55, 3);
    } else {
        uint8_t bit = (uint8_t)(1u << (s->active_profile < KSM_PROFILE_COUNT ? s->active_profile : 0u));
        if (s->profiles_connected & bit) {
            ksm_icon_wireless_ok(fb, 55, 3);
        } else if (s->profiles_bonded & bit) {
            ksm_icon_wireless_off(fb, 55, 3);
        } else {
            ksm_icon_wireless_open(fb, 55, 3);
        }
    }

    /* Secondary half battery readout */
    char rbuf[10] = "R OFF";
    if (s->peripheral_connected && s->peripheral_battery <= 100u) {
        char rp[6];
        ksm_format_u8(rp, s->peripheral_battery, "%");
        rbuf[0] = 'R';
        rbuf[1] = ' ';
        int i = 0;
        while (rp[i] && i < 5) {
            rbuf[2 + i] = rp[i];
            i++;
        }
        rbuf[2 + i] = '\0';
    }
    ksm_text3x5(fb, 2, 16, rbuf, 1);
    ksm_text3x5_right(fb, 65, 16, s->transport == KSM_TRANSPORT_USB ? "USB" : "BLE", 1);
    ksm_dotted_hline(fb, 2, 24, 64, 2, 1);

    /* 2. Bluetooth profile row (1..5) */
    for (uint8_t i = 0; i < KSM_PROFILE_COUNT; i++) {
        int x = 2 + (int)i * 13;
        uint8_t bit = (uint8_t)(1u << i);
        char d[2] = {(char)('1' + i), '\0'};
        if (s->active_profile == i) {
            ksm_fill_round_rect(fb, x, 28, 12, 13, 1);
            ksm_text5x7(fb, x + 4, 31, d, 0);
        } else if (s->profiles_connected & bit) {
            ksm_round_rect(fb, x, 28, 12, 13, 1);
            ksm_text5x7(fb, x + 4, 31, d, 1);
        } else {
            ksm_text5x7(fb, x + 4, 31, d, 1);
        }
        if (s->profiles_connected & bit) {
            ksm_fill_rect(fb, x + 2, 43, 8, 2, 1);
        } else if (s->profiles_bonded & bit) {
            ksm_fill_rect(fb, x + 4, 43, 4, 2, 1);
        }
    }
    ksm_dotted_hline(fb, 2, 49, 64, 2, 1);

    /* 3. WPM graph */
    ksm_round_rect(fb, 2, 53, 64, 30, 1);
    ksm_text3x5(fb, 6, 57, "WPM", 1);
    char wbuf[6];
    ksm_format_u8(wbuf, s->wpm, "");
    ksm_text5x7(fb, 62 - ksm_text5x7_width(wbuf), 56, wbuf, 1);

    int max_v = 40;
    for (uint8_t i = 0; i < KSM_WPM_SAMPLES; i++) {
        if ((int)s->wpm_history[i] > max_v) {
            max_v = (int)s->wpm_history[i];
        }
    }
    int prev_x = 6;
    int prev_y = 79 - ((int)s->wpm_history[0] * 13) / max_v;
    for (uint8_t i = 0; i < KSM_WPM_SAMPLES; i++) {
        int px = 6 + (int)i * 6;
        int py = 79 - ((int)s->wpm_history[i] * 13) / max_v;
        if (i > 0) {
            ksm_line(fb, prev_x, prev_y, px, py, 1);
        }
        ksm_fill_rect(fb, px, py - 1, 2, 2, 1);
        prev_x = px;
        prev_y = py;
    }

    /* 4. Layer banner */
    ksm_fill_round_rect(fb, 2, 89, 64, 15, 1);
    const char *label = s->layer_name[0] ? s->layer_name : "BASE";
    if (ksm_text5x7_width(label) <= 58) {
        ksm_text5x7_centered(fb, 93, label, 0);
    } else {
        ksm_text3x5_centered_in(fb, 2, 64, 94, label, 0);
    }

    /* 5. Modifiers & Locks */
    static const char *const ml[4] = {"SHF", "CTL", "ALT", "GUI"};
    static const uint8_t mm[4] = {KSM_MOD_SHIFT, KSM_MOD_CTRL, KSM_MOD_ALT, KSM_MOD_GUI};
    for (int i = 0; i < 4; i++) {
        int x = 2 + i * 16;
        if (s->mods & mm[i]) {
            ksm_fill_round_rect(fb, x, 110, 15, 9, 1);
            ksm_text3x5_centered_in(fb, x, 15, 112, ml[i], 0);
        } else {
            ksm_round_rect(fb, x, 110, 15, 9, 1);
            ksm_text3x5_centered_in(fb, x, 15, 112, ml[i], 1);
        }
    }

    /* 6. Last key pill */
    ksm_round_rect(fb, 2, 138, 64, 18, 1);
    if (s->last_key[0]) {
        ksm_text5x7_centered(fb, 144, s->last_key, 1);
    } else {
        ksm_text3x5_centered_in(fb, 2, 64, 145, "READY", 1);
    }
}

/* Right half (Peripheral): battery %, split link status, and your custom artwork! */
void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    ksm_clear(fb);
    if (!s) {
        return;
    }

    /* Top wireless status bar */
    ksm_icon_battery(fb, 2, 3, s->peripheral_battery, s->peripheral_charging);
    char pct[6];
    if (s->peripheral_battery <= 100u) {
        ksm_format_u8(pct, s->peripheral_battery, "%");
    } else {
        pct[0] = '-';
        pct[1] = '-';
        pct[2] = '%';
        pct[3] = '\0';
    }
    ksm_text3x5(fb, 23, 5, pct, 1);
    if (s->peripheral_connected) {
        ksm_icon_wireless_ok(fb, 55, 3);
    } else {
        ksm_icon_wireless_off(fb, 55, 3);
    }
    ksm_text3x5(fb, 2, 16, "RIGHT", 1);
    ksm_text3x5_right(fb, 65, 16, s->peripheral_connected ? "LINKED" : "SYNC", 1);
    ksm_dotted_hline(fb, 2, 24, 64, 2, 1);

    /* Replace this geometric wireless compass artwork with your own creation! */
    ksm_round_rect(fb, 3, 30, 62, 124, 1);
    int cx = 34;
    int cy = 84;
    ksm_circle(fb, cx, cy, 22, 1);
    ksm_circle(fb, cx, cy, 14, 1);
    if (s->peripheral_connected) {
        ksm_fill_circle(fb, cx, cy, 6, 1);
        ksm_line(fb, cx, cy - 26, cx, cy - 16, 1);
        ksm_line(fb, cx, cy + 16, cx, cy + 26, 1);
        ksm_line(fb, cx - 26, cy, cx - 16, cy, 1);
        ksm_line(fb, cx + 16, cy, cx + 26, cy, 1);
    } else {
        ksm_circle(fb, cx, cy, 6, 1);
    }
    ksm_text5x7_centered(fb, 126, "KEEBART", 1);
    ksm_text3x5_centered_in(fb, 3, 62, 140, s->peripheral_connected ? "WIRELESS" : "PAIRING", 1);
}
