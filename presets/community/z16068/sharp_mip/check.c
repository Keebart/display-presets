/* Host check: gcc -std=c11 -Wall -Wextra -Werror -I ../../../../sdk check.c && ./a.out (run from this folder) */
#include "preset.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int lit_count(const uint8_t fb[KSM_FB_BYTES], int x0, int y0, int x1, int y1) {
    int n = 0;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            n += ksm_get_px(fb, x, y);
    return n;
}

int main(void) {
    static uint8_t a[KSM_FB_BYTES];
    ksm_state_t s;
    memset(&s, 0, sizeof s);
    s.central_battery = 100; s.transport = KSM_TRANSPORT_BLE; s.active_profile = 2;
    s.peripheral_battery = 40; s.mods = KSM_MOD_SHIFT | KSM_MOD_GUI;
    strcpy(s.layer_name, "NAVIGATION");
    strcpy(s.last_key, "ABCDEFGHIJKL");

    ksm_preset_render_left(a, &s);
    /* Layer text stays in the left 45 px column below y 47 (profile column x 45-67 excluded) */
    assert(lit_count(a, 0, 47, 68, 160) - lit_count(a, 45, 47, 68, 145) == lit_count(a, 0, 47, 45, 160));
    /* Five-char truncation: NAVIGATION equals NAVIG */
    strcpy(s.layer_name, "NAVIG");
    static uint8_t c[KSM_FB_BYTES];
    ksm_preset_render_left(c, &s);
    assert(memcmp(a, c, KSM_FB_BYTES) == 0);

    strcpy(s.layer_name, "ABCDEFGHIJKL");
    ksm_preset_render_right(a, &s);
    /* Long name truncates the same way, so both renders match */
    strcpy(s.layer_name, "ABCDEFGH...");
    ksm_preset_render_right(c, &s);
    assert(memcmp(a, c, KSM_FB_BYTES) == 0);
    /* Layer 15: the list pages to 8-15 and boxes the last row (y 147-157) */
    strcpy(s.layer_name, "FUNCTIONS");
    s.layer = 15;
    ksm_preset_render_right(a, &s);
    assert(lit_count(a, 0, 147, 68, 148) == 68);
    assert(lit_count(a, 0, 157, 68, 158) == 68);
    assert(lit_count(a, 14, 149, 67, 156) > 0);
    /* Only the active row is boxed */
    for (int i = 0; i < 7; i++)
        assert(lit_count(a, 0, 70 + i * 11, 68, 71 + i * 11) < 68);
    /* A visited layer keeps its name after switching away */
    s.layer = 14;
    strcpy(s.layer_name, "MEDIA");
    ksm_preset_render_right(a, &s);
    assert(lit_count(a, 14, 149, 67, 156) > 0);
    /* Layer names are drawn in uppercase on both halves */
    strcpy(s.layer_name, "Media");
    ksm_preset_render_left(a, &s);
    ksm_preset_render_right(c, &s);
    static uint8_t d[KSM_FB_BYTES];
    strcpy(s.layer_name, "MEDIA");
    ksm_preset_render_left(d, &s);
    assert(memcmp(a, d, KSM_FB_BYTES) == 0);
    ksm_preset_render_right(d, &s);
    assert(memcmp(c, d, KSM_FB_BYTES) == 0);
    /* Disconnected: SYNCING must not replace the saved name of layer 0 */
    s.layer = 0; s.transport = KSM_TRANSPORT_BLE; strcpy(s.layer_name, "BASE");
    ksm_preset_render_right(a, &s);
    s.layer = 1; s.transport = KSM_TRANSPORT_NONE; strcpy(s.layer_name, "SYNCING");
    ksm_preset_render_right(a, &s);
    assert(strcmp(layer_names[0], "BASE") == 0);
    assert(strcmp(layer_names[1], "SYNCING") != 0);
    puts("z16068 checks ok");
    return 0;
}
