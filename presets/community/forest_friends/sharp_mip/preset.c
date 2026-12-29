// Animation: balanced
/* Forest Friends, Sharp MiP 68x160. Original art and code, MIT License (see LICENSE).
 *
 * Left:  home, an old tree with a hollow for each Bluetooth profile. The hero looks out of the selected one.
 *        and plays along with the keys. Battery, output, layer, modifiers and Caps Lock.
 * Right: the trail, where the same hero runs. Battery, link, acorns, last key and typing speed.
 * Each profile has its own forest friend: fox, hedgehog, squirrel, bear cub and rabbit.
 * Typing makes the hero run, Space jump for acorns, Shift curl up and roll. Ctrl digs, Alt
 * swaps the sun and the moon, and GUI brings hearts. Now and then something is in the way:
 * roll under a low log with Shift, jump over a stone with Space, or lose three acorns. When the keys rest, so does the hero.
 * Nothing is remembered about the typing except the latest key label, to notice when it changes.
 */
#include "mip_canvas.h"

#define W ((int)KSM_WIDTH)
#define SKY 25     /* first row of the scene */
#define FAR 101    /* foot of the hills and trees */
#define GROUND 121 /* the row the heroes run on */
#define PANEL 131  /* first row below the scene */

#define RUN_MS 1100u   /* keeps running this long after a key */
#define ACT_MS 500u    /* a tap on a modifier shows its act at least this long */
#define ACT_ON_MS 5000u /* and holding it, at most this long after a key */
#define JUMP_MS 700u
#define JUMP_PX 34
#define NAP_MS 6000u
#define HERO_X 11
#define ACORN_GAP 58u  /* pixels between acorns */
#define ACORN_Y 63
#define TRAP_GAP 700u   /* pixels between things in the way, and up to 255 more or less */
#define TRAP_WARN 110u  /* the warning comes this many pixels ahead */
#define HERO_MID 30u   /* the middle of the hero on the screen */
#define OUCH_MS 1200u

/* '#' ink, '.' paper, 'o' half tone, ' ' see-through */
static const char *const FOX[] = {
    "                   #   #",
    "                  ### ###",
    "                  #######",
    "                  #########",
    "                 ##########",
    "                 ##########",
    "                 ###........#",
    "         #########.......###",
    "      ############...#####",
    "      ############....#",
    "      ############...#",
    "      ############..##",
    "      #####.....#####", 0};
static const char *const TAIL_UP[] = {
    "  ##", " #..#", " #...#", " #...##", " ##.###", "  #####", "   #####", "    ####", "     ###", 0};
static const char *const TAIL_MID[] = {" ###", "#...##", "#....###", " ##.#####", "   ######", "     ####", 0};
static const char *const TAIL_LOW[] = {"     ###", "   ######", " ##.####", "#...###", "#..##", " ##", 0};
static const char *const FOX_NAP[] = {
    "                    #   #",
    "          ########  ## ##",
    "       ##############.####",
    "     ######################",
    "  ######################..##",
    " #...###############..##...##",
    "#......##############.......##",
    "#.......#############......#",
    " ##########################", 0};

/* Curled up. These are square, to be turned by quarters. */
static const char *const FOX_BALL[] = {
    "  #    #", "  ##  ####", "  ##########", " ############", " ############", "#############", "#....#########",
    "##..##########", "####....######", "###......#####", " ##.......###", " ####...#####", "  ##########", "    ######", 0};

static const char *const HOG[] = {
    "      # # # #",
    "    # ####### #",
    "   ####o#o#o###",
    "  ##o#o#o#o#o###",
    " ###o#o#o#o#o##.##",
    " ##o#o#o#o#o##....#",
    "###o#o#o#o#o#......#",
    " ##o#o#o#o#o#.......##",
    "###o#o#o#o#o#......###",
    " ###o#o#o###......##",
    "  ###########....#",
    "    #..########", 0};
static const char *const HOG_NAP[] = {
    "      # # # #",
    "    # ####### #",
    "   ####o#o#o###",
    "  ##o#o#o#o#o###",
    " ###o#o#o#o#o##.##",
    " ##o#o#o#o#o##....#",
    "###o#o#o#o#o#......#",
    " ##o#o#o#o#o#.###..##",
    "###o#o#o#o#o#......###",
    " #################", 0};
static const char *const HOG_BALL[] = {
    "       #", "     # # #", "   # ##### #", "    #######", " # ##o#o#o## #", "  ##o#o#o#o##", "# #o#o#o#o#o# #",
    " ##o#o#o#o#o###", "# #o#o#o#o#o# #", "  ##o#...#o##", " # ##.....## #", "    #######", "   # ##### #", "     # # #",
    "       #", 0};

static const char *const FOX_FACE[] = {
    " #         #", "###       ###", "#############", "#############", "###.#####.###", "###.#####.###",
    "#....###....#", " #.........#", "  #...#...#", "   #.....#", "    #####", 0};
static const char *const HOG_FACE[] = {
    "  # # # # #", " ###########", "#############", "##.........##", "#..#.....#..#", "#..#.....#..#",
    "#....###....#", " #....#....#", "  #.......#", "   #######", 0};
static const char *const RABBIT[] = {
    "              ##  ##",
    "             #..##..#",
    "             #..##..#",
    "              #..#..#",
    "              #..#..#",
    "              ########",
    "             #........#",
    "   ######    #.........#",
    " ###......####.........##",
    "#..#...........#......#",
    "#..#............######",
    " ###............#",
    "   #............#",
    "   #...........#",
    "    ###########", 0};
static const char *const RABBIT_NAP[] = {
    "              ####",
    "             #...##",
    "     ####### ##...#",
    "   ##.......####..###",
    "  #.............#....#",
    " #...................##",
    "###.............###...#",
    "#.#..................##",
    "#.#.................#",
    " ###################", 0};
static const char *const RABBIT_BALL[] = {
    "    ######",
    "  ##......##",
    " #..........#",
    " #..........#",
    "#............#",
    "#............#",
    "#.##......#..#",
    "#......###...#",
    "#....##......#",
    "#...#...######",
    " #..####....#",
    " #..........#",
    "  ##......##",
    "    ######", 0};
static const char *const BEAR[] = {
    "                ##   ##",
    "                ########",
    "     ######    ##########",
    "   ##########  ##########",
    "  ########################",
    " ###################....####",
    " ##################.....####",
    "###################......##",
    "#####################...#",
    "########################",
    "#####################",
    "####################",
    " ##################",
    " #################", 0};
static const char *const BEAR_NAP[] = {
    "      ##########",
    "    ##############  ## ##",
    "   #######################",
    "  #########################",
    " #################...##...##",
    "######################...####",
    "#####################....####",
    "#####################.....##",
    " ##########################", 0};
static const char *const BEAR_BALL[] = {
    "  ##    ##",
    " ############",
    " ############",
    "#############",
    "##############",
    "##############",
    "###....#######",
    "##..##..######",
    "##......######",
    "###....#######",
    " ############",
    " ############",
    "  ##########",
    "    ######", 0};
static const char *const SQUIRREL[] = {
    "    ####",
    "  ##ooo##",
    " #oooooo##          #  #",
    " #ooo##ooo#         ## ##",
    "#ooo#  #oo#        ########",
    "#ooo#   ##         #########",
    "#oooo#            ##########",
    "#ooooo#    ##################",
    " #ooooo#  #############...#",
    " #ooooo############......#",
    "  #ooooo##########....##",
    "   #oooo##########..##",
    "    #####.########.#",
    "      ####......####", 0};
static const char *const SQUIRREL_NAP[] = {
    "       ########",
    "     ##oooooooo##",
    "   ##oooooooooooo##  # #",
    "  #oooo#######oooo#####",
    " #oooo##########oo#######",
    " #ooo############o##..####",
    " #oooo#############....##",
    "  #ooooo##########....##",
    "   ####################", 0};
static const char *const SQUIRREL_BALL[] = {
    "  #    #",
    "  ##  #####",
    "  ####ooooo##",
    " #####oooooo#",
    " ######ooooo#",
    "########oooo#",
    "#...#####oooo#",
    "##..#####oooo#",
    "#########oooo#",
    "###.....#oooo#",
    " ##....##ooo#",
    " ###..##oooo#",
    "  ####ooooo#",
    "    ######", 0};
static const char *const RABBIT_FACE[] = {
    "   ##   ##",
    "  #..# #..#",
    "  #..# #..#",
    "  #..###..#",
    "  #.......#",
    " #.##...##.#",
    " #.##...##.#",
    " #.........#",
    " #....#....#",
    "  #..#.#..#",
    "   #######", 0};
static const char *const BEAR_FACE[] = {
    " ###     ###",
    "#############",
    "#############",
    " ###########",
    " ##.#####.##",
    "###.#####.###",
    "####.....####",
    "###..###..###",
    "###...#...###",
    " ###.....###",
    "  #########", 0};
static const char *const SQUIRREL_FACE[] = {
    "  #       #",
    " ###     ###",
    " ###########",
    "#############",
    "##.#######.##",
    "##.#######.##",
    "#...#####...#",
    "#....###....#",
    " #...#.#...#",
    "  #..#.#..#",
    "   #######", 0};

static const char *const ACORN[] = {"   #", "  ###", " #####", "#######", " #...#", " #..##", "  ###", 0};
static const char *const FERN[] = {" #   #", "# # # #", " ## ##", "#  #  #", " # # #", "  ###", "   #", 0};
static const char *const MUSHROOM[] = {"  ###", " #####", "####.##", "#######", "  #.#", "  #.#", "  ###", 0};
static const char *const SPRIG[] = {" ##", "#.#  ##", "### #.#", "  # ###", "   ##", "   #", "   #", 0};
static const char *const REEDS[] = {"#   #", "#   # #", "# # # #", "  # # #", "# # #", "# # # #", " ## ##", 0};
static const char *const FLOWER[] = {"  # #", " #.#.#", "  ###", "   #", " # # #", "  ###", "   #", 0};
static const char *const FISH[] = {" ###  #", "#.#####", " ###  #", 0};
static const char *const WINGS_OPEN[] = {"## ##", "#.#.#", " ###", "## ##", 0};
static const char *const WINGS_SHUT[] = {"  #", " ##", " ##", "  #", 0};
/* What grows where each friend lives, in the order of the profiles */
static const char *const *const PLANTS[] = {FERN, MUSHROOM, SPRIG, REEDS, FLOWER};
static const char *const STONE[] = {
    "      #####", "    #########", "   ##...######", "  ##..#########", " ###.##########", " ###############",
    "########o#o#######", "#######o#o#o######", "##################", "##################", 0};
static const char *const HEART[] = {" ## ##", "#######", "#######", " #####", "  ###", "   #", 0};
static const char *const BIG_ACORN[] = {
    "    ##", "    #", "  #####", " #######", "#########", "#########", " #.....#", " #.#...#", " #.#..##", "  #...#", "   ###", 0};
static const char *const BIRD[] = {"  ###", " ##.##", "#######", "  ######", "   ### #", "   # #", 0};
static const char *const BIRD_UP[] = {"#     #", "##   ##", " #####", "  ###", "   #", 0};
static const char *const BIRD_DOWN[] = {"   #", "  ###", " #####", "##   ##", "#     #", 0};
static const char *const CLOUD[] = {"    ####", "  ##....##", " #........###", "#............#", " ############", 0};

/* Draws a sprite. The halo keeps it clear of what is behind it. */
static void sprite_top(uint8_t *fb, int x, int y, const char *const *rows, int count, int halo, uint8_t around) {
    for (int pass = halo ? 0 : 1; pass < 2; pass++) {
        for (int j = 0; rows[j] && j < count; j++) {
            for (int i = 0; rows[j][i]; i++) {
                char c = rows[j][i];
                if (c == ' ') continue;
                if (pass) {
                    ksm_px(fb, x + i, y + j, c == '#' || (c == 'o' && ((i + j) & 1)));
                } else {
                    ksm_hline(fb, x + i - 1, y + j, 3, around);
                    ksm_vline(fb, x + i, y + j - 1, 3, around);
                }
            }
        }
    }
}

static void sprite(uint8_t *fb, int x, int y, const char *const *rows, int halo, uint8_t around) {
    sprite_top(fb, x, y, rows, 99, halo, around);
}

/* The heroes are drawn small and shown at one and a half times the size: doubled with
 * the steps of slanted edges smoothed, then every fourth row and column is left out. */
#define BIG_W 32
#define BIG_H 20
static char big[BIG_H][BIG_W];

static void big_clear(void) {
    for (int j = 0; j < BIG_H; j++) {
        for (int i = 0; i < BIG_W; i++) big[j][i] = ' ';
    }
}

/* Leaves a margin of one, so that every pixel has neighbours. */
static void big_add(int y, const char *const *rows) {
    for (int j = 0; rows[j] && y + j + 2 < BIG_H; j++) {
        for (int i = 0; rows[j][i] && i + 2 < BIG_W; i++) {
            if (rows[j][i] != ' ') big[y + j + 1][i + 1] = rows[j][i];
        }
    }
}

/* A square sprite of n by n, turned to the right by quarters. */
static void big_turned(const char *const *rows, int n, int quarters) {
    for (int j = 0; j < n; j++) {
        for (int i = 0; rows[j][i]; i++) {
            int x = i, y = j;
            for (int q = 0; q < (quarters & 3); q++) {
                int old = x;
                x = n - 1 - y;
                y = old;
            }
            if (rows[j][i] != ' ') big[y + 1][x + 1] = rows[j][i];
        }
    }
}

static void big_draw(uint8_t *fb, int x, int y) {
    for (int pass = 0; pass < 2; pass++) {
        for (int py = 0; py < (BIG_H - 2) * 3 / 2; py++) {
            for (int px = 0; px < (BIG_W - 2) * 3 / 2; px++) {
                int u = px * 4 / 3, w = py * 4 / 3, i = u / 2 + 1, j = w / 2 + 1;
                char up = big[j - 1][i], down = big[j + 1][i], left = big[j][i - 1], right = big[j][i + 1];
                char c = big[j][i], v = w & 1 ? down : up, h = u & 1 ? right : left;
                if (up != down && left != right && v == h) c = v;
                if (c == ' ') continue;
                if (pass) {
                    ksm_px(fb, x + px, y + py, c == '#' || (c == 'o' && ((px + py) & 1)));
                } else {
                    ksm_hline(fb, x + px - 1, y + py, 3, 0);
                    ksm_vline(fb, x + px, y + py - 1, 3, 0);
                }
            }
        }
    }
}

/* Where the knee and the foot are, from the hip, in each quarter of a trot: support, push off, fold, reach. */
static const int8_t FORELEG[4][4] = {{0, 5, 0, 9}, {-2, 5, -6, 8}, {4, 4, 1, 6}, {3, 5, 6, 8}};
static const int8_t HINDLEG[4][4] = {{-2, 5, 0, 9}, {-4, 5, -7, 8}, {-1, 5, 2, 6}, {2, 4, 5, 8}};

static const int8_t SHORTLEG[4][4] = {{0, 2, 0, 4}, {-1, 2, -3, 3}, {1, 1, 1, 2}, {1, 2, 3, 3}};

static void limb(uint8_t *fb, int x0, int y0, int x1, int y1, int wide, uint8_t on, int from) {
    for (int y = y0; y <= y1; y++) {
        int x = x0 + (x1 - x0) * (y - y0) / (y1 > y0 ? y1 - y0 : 1);
        if (y >= from) ksm_hline(fb, x, y, wide, on);
    }
}

/* The near leg gets a clear edge below the belly, to stand out from the far one. */
static void leg(uint8_t *fb, int x, int y, const int8_t *at, int wide, int near) {
    int kx = x + at[0], ky = y + at[1], fx = x + at[2], fy = y + at[3];
    if (near) {
        limb(fb, x - 1, y, kx - 1, ky, wide + 2, 0, y + 5);
        limb(fb, kx - 1, ky, fx - 1, fy, wide + 2, 0, y + 5);
    }
    limb(fb, x, y, kx, ky, wide, 1, y);
    limb(fb, kx, ky, fx, fy, wide, 1, y);
    ksm_hline(fb, fx, fy + 1, wide + 1, 1);
}

typedef struct {
    uint32_t last_ms, frame_ms, key_ms, jump_ms, wpm_ms, grab_ms, roll_ms, dig_ms, alt_ms, love_ms, ouch_ms;
    uint32_t camera; /* 1/256 pixel */
    uint32_t speed;  /* pixels per second */
    uint32_t name, taken; /* taken: bit per acorn, by its number modulo 32 */
    uint16_t acorns;
    uint8_t ready, typed, jumping, rolling, digging, swapped, loving, hurt, wpm, mods, layer;
} game_t;

static int is_space(const char *key) {
    static const char NAME[] = "space";
    for (int i = 0; i < 5; i++) {
        if ((key[i] | 32) != NAME[i]) return 0;
    }
    return 1;
}

/* There is no key counter. A new label or a modifier going down is a press. The same key again shows only as a
 * redraw between two frames, when neither the layer nor the once-a-second typing speed explains it. */
static int key_pressed(game_t *g, const ksm_state_t *s) {
    uint32_t now = s->now_ms, name = 5381u;
    for (const char *p = s->last_key; *p; p++) name = name * 33u + (uint8_t)*p;
    uint32_t since = now - g->frame_ms;
    int early = since < 85u || (now - g->key_ms > 10500u && since > 115u && since < 470u);
    int explained = s->layer != g->layer || (g->mods & ~s->mods);
    if (s->wpm != g->wpm) {
        uint32_t phase = (now - g->wpm_ms) % 1000u;
        if (phase < 60u || phase > 940u) explained = 1;
        g->wpm_ms = now;
    }
    int pressed = (name != g->name && s->last_key[0]) || (s->mods & ~g->mods) ||
                  (early && !explained && s->last_key[0] && now - g->key_ms > 45u);
    if (!early) g->frame_ms = now;
    g->name = name;
    g->wpm = s->wpm;
    g->mods = s->mods;
    g->layer = s->layer;
    return pressed;
}

static int jump_height(const game_t *g, uint32_t now) {
    uint32_t t = now - g->jump_ms;
    if (!g->jumping || t >= JUMP_MS) return 0;
    return (int)(4u * JUMP_PX * t * (JUMP_MS - t) / (JUMP_MS * JUMP_MS));
}

/* Where in the world the middle of thing n in the way is. The first one leaves some time to warm up. */
static uint32_t trap_at(uint32_t n) {
    return (n + 1u) * TRAP_GAP + (n * 2654435761u >> 24);
}

static int is_stone(uint32_t n) {
    return 0x9A >> (n & 7u) & 1; /* half of them, the second one already, and never more than two in a row */
}

enum { NO_ACORN, HIGH_ACORN, LOW_ACORN };

/* Acorns hang high or lie on the ground, and now and then there is none. Near something in the way there are only
 * high ones, over a stone. */
static int acorn_kind(uint32_t n) {
    static const uint8_t KINDS[16] = {1, 1, 2, 0, 1, 2, 2, 0, 0, 1, 2, 1, 0, 1, 1, 2};
    if (!n) return NO_ACORN;
    int kind = KINDS[(n + n / 16u * 5u) & 15u];
    uint32_t at = n * ACORN_GAP + 4u, m = at / TRAP_GAP;
    for (m = m > 1u ? m - 2u : 0u; trap_at(m) < at + 32u; m++) {
        if (trap_at(m) + 32u > at && !(is_stone(m) && kind == HIGH_ACORN)) return NO_ACORN;
    }
    return kind;
}

static void act(uint8_t *on, uint32_t *since, int held, uint32_t now) {
    if (held && !*on) {
        *on = 1;
        *since = now;
    } else if (!held && now - *since >= ACT_MS) {
        *on = 0;
    }
}

static void play(game_t *g, const ksm_state_t *s) {
    uint32_t now = s->now_ms;
    if (!g->ready || now < g->last_ms) {
        *g = (game_t){.ready = 1, .last_ms = now, .frame_ms = now, .key_ms = now, .wpm_ms = now, .acorns = g->acorns};
        key_pressed(g, s);
        return;
    }
    uint32_t dt = now - g->last_ms;
    g->last_ms = now;
    if (dt > 200u) dt = 100u; /* go on from here after a pause */

    if (key_pressed(g, s)) {
        g->key_ms = now;
        g->typed = 1;
        if (is_space(s->last_key) && (!g->jumping || now - g->jump_ms > JUMP_MS * 3u / 4u)) {
            g->jumping = 1;
            g->jump_ms = now;
        }
    }
    if (g->jumping && now - g->jump_ms >= JUMP_MS) g->jumping = 0;

    int held = (s->mods & KSM_MOD_SHIFT) != 0;
    act(&g->rolling, &g->roll_ms, held, now);
    act(&g->digging, &g->dig_ms, s->mods & KSM_MOD_CTRL, now);
    act(&g->swapped, &g->alt_ms, s->mods & KSM_MOD_ALT, now);
    act(&g->loving, &g->love_ms, s->mods & KSM_MOD_GUI, now);
    int running = g->typed && now - g->key_ms < (held ? ACT_ON_MS : RUN_MS);
    uint32_t goal = running || g->jumping ? 34u + (s->wpm > 120u ? 120u : s->wpm) / 3u : 0u;
    if (goal && g->rolling) goal += 20u;
    if (g->digging && !g->rolling && !g->jumping) goal = g->speed = 0u; /* stands still for it */
    if (g->speed < goal) {
        g->speed += dt / 4u + 1u;
        if (g->speed > goal) g->speed = goal;
    } else {
        uint32_t by = dt / 6u + 1u;
        g->speed = g->speed > goal + by ? g->speed - by : goal;
    }
    uint32_t before = g->camera >> 8;
    g->camera += g->speed * dt * 256u / 1000u;

    /* Something in the way reaches the hero */
    uint32_t mid = (g->camera >> 8) + HERO_MID, first = before / TRAP_GAP;
    for (uint32_t n = first > 1u ? first - 2u : 0u; trap_at(n) <= mid; n++) {
        if (trap_at(n) > before + HERO_MID && (is_stone(n) ? jump_height(g, now) < 9 : !g->rolling)) {
            g->hurt = 1;
            g->ouch_ms = now;
            g->speed = 8u;
            g->acorns = (uint16_t)(g->acorns > 3u ? g->acorns - 3u : 0u);
        }
    }
    if (g->hurt && now - g->ouch_ms >= OUCH_MS) g->hurt = 0;

    /* Acorn n sits at n * ACORN_GAP. One that scrolled in is new again. */
    uint32_t cam = g->camera >> 8;
    uint32_t in = (cam + KSM_WIDTH + 8u) / ACORN_GAP;
    if (in != (before + KSM_WIDTH + 8u) / ACORN_GAP) g->taken &= ~(1u << (in & 31u));
    int up = jump_height(g, now);
    if (up > 15 || up < 10) {
        uint32_t n = (cam + HERO_X + 36u) / ACORN_GAP;
        if (n * ACORN_GAP > cam + HERO_X + 8u && acorn_kind(n) == (up > 15 ? HIGH_ACORN : LOW_ACORN) && !(g->taken >> (n & 31u) & 1u)) {
            g->taken |= 1u << (n & 31u);
            g->acorns = (uint16_t)((g->acorns + 1u) % 1000u);
            g->grab_ms = now;
        }
    }
}

enum { FOX_ID, HOG_ID, SQUIRREL_ID, BEAR_ID, RABBIT_ID };

static int ramp(uint32_t x, uint32_t period, int height) {
    int at = (int)(x % period), half = (int)period / 2;
    return height * (at < half ? at : (int)period - at) / half;
}

/* Shaded on the right like the oaks: a checker at the edge, then a few dots. */
static void pine(uint8_t *fb, int x, int foot, int h) {
    for (int i = 0; i < h; i++) {
        int w = (i % 6) / 2 + 1 + i * 4 / h;
        for (int d = -w; d <= w; d++) {
            int edge = d == -w || d == w || i % 6 == 5;
            int checker = d > 0 && d > w - 3 && ((d + i) & 1);
            int dots = d > 0 && !(d & 1) && !((d / 2 + i) & 1);
            ksm_px(fb, x + d, foot - h - 3 + i, edge || checker || dots);
        }
    }
    for (int row = foot - 3; row < foot; row++) {
        ksm_px(fb, x - 1, row, 1);
        ksm_px(fb, x, row, 0);
        ksm_px(fb, x + 1, row, 1);
    }
}

/* Leaves in clumps, down from row y0. */
static void foliage(uint8_t *fb, int y0, int depth, uint32_t shift, uint32_t dense) {
    for (int x = 0; x < W; x++) {
        uint32_t u = shift + (uint32_t)x;
        int low = y0 + depth + ramp(u + 5u, 17u, 5) + ramp(u + 2u, 7u, 2);
        for (int y = y0; y <= low; y++) {
            uint32_t dice = (u / 2u * 2654435761u ^ (uint32_t)(y / 2) * 2246822519u) >> 23;
            ksm_px(fb, x, y, y > low - 2 || dice % 5u < dense || (dense > 2u && ((u + (uint32_t)y) & 3u) == 0u));
        }
        ksm_px(fb, x, low + 1, 0);
        if (u % 9u == 4u) ksm_vline(fb, x, low + 1, 2, 1);
    }
}

static void trunk(uint8_t *fb, int x, int w, int birch) {
    for (int y = SKY; y < FAR; y++) {
        int flare = y > FAR - 7 ? (y - FAR + 8) / 3 : 0, left = x - flare, wide = w + flare * 2;
        ksm_hline(fb, left, y, wide, 0);
        ksm_px(fb, left, y, 1);
        ksm_px(fb, left + wide - 1, y, 1);
        if (birch) { /* dark scars across the pale bark */
            int band = (y * 7 + x / 64 * 5) % 53;
            if (band < 7) ksm_hline(fb, left + (y & 8 ? 1 : wide / 2), y, wide / 2, 1);
        } else {
            for (int i = 2; i < w - 1; i += 3) {
                if ((y + i * 9) % 17 < 11) ksm_px(fb, x + i + ((y + i) / 6 & 1), y, 1);
            }
            if (y & 1) ksm_px(fb, left + wide - 2, y, 1);
        }
    }
}

/* Pale, with a little shade, so that the acorns stand out. */
static void toadstool(uint8_t *fb, int x, int h, int r) {
    int top = FAR - h, cap = r * 3 / 4;
    ksm_fill_rect(fb, x - 3, top + cap, 7, h - cap, 0);
    ksm_vline(fb, x - 2, top + cap, h - cap, 1);
    ksm_vline(fb, x + 2, top + cap, h - cap, 1);
    for (int pass = 0; pass < 2; pass++) {
        for (int j = 0; j <= cap; j++) {
            for (int i = -r; i <= r; i++) {
                int up = cap - j;
                if (i * i * 16 + up * up * 28 > r * r * 16) continue;
                if (!pass) {
                    ksm_hline(fb, x + i - 1, top + j, 3, 0);
                    ksm_vline(fb, x + i, top + j - 1, 4, 0);
                } else {
                    int edge = !up || (i * i + 2 * (i < 0 ? -i : i) + 1) * 16 + up * up * 28 > r * r * 16 ||
                               i * i * 16 + (up + 1) * (up + 1) * 28 > r * r * 16;
                    ksm_px(fb, x + i, top + j, edge || (i > r / 3 && !((i + j) & 1) && !(j & 1)));
                }
            }
        }
    }
    for (int i = 2 - r; i < r - 1; i += 2) ksm_px(fb, x + i, top + cap + 1, 1);
}

static int crown(int i, int j, int r) {
    int side = r * 2 / 3, a = i + r / 2, b = i - r / 2, top = j + r / 3, low = j - 1;
    return a * a + low * low <= side * side || b * b + low * low <= side * side || i * i + top * top <= side * side;
}

/* Shaded like the bark of the big tree, only softer: a checker at the lower right that thins out into a few dots. */
static void oak(uint8_t *fb, int x, int h, int r) {
    int y = FAR - h;
    for (int row = y + r / 2; row < FAR; row++) {
        int flare = row > FAR - 4 ? row - FAR + 4 : 0;
        ksm_hline(fb, x - 2 - flare, row, 6 + flare * 2, 0);
        ksm_px(fb, x - 2 - flare, row, 1);
        ksm_px(fb, x + 3 + flare, row, 1);
        ksm_px(fb, x + 2, row, row & 1);
        ksm_px(fb, x + 1, row, !(row & 3));
    }
    for (int j = -r - 2; j <= r; j++) {
        for (int i = -r * 5 / 4; i <= r * 5 / 4; i++) {
            if (!crown(i, j, r)) continue;
            int edge = !crown(i - 1, j, r) || !crown(i + 1, j, r) || !crown(i, j - 1, r) || !crown(i, j + 1, r);
            int checker = !crown(i + 3, j + 3, r) && ((i + j) & 1);
            int dots = !crown(i + 6, j + 5, r) && !(i & 1) && !(((i + 32) / 2 + j) & 1);
            ksm_px(fb, x + i, y + j, edge || checker || dots);
        }
    }
}

/* Everyone lives in another part of the forest. */
static void scenery(uint8_t *fb, uint32_t cam, int who) {
    uint32_t far = cam / 8u, mid = cam / 3u;
    int peaks = who == BEAR_ID;
    if (who == BEAR_ID || who == RABBIT_ID || who == SQUIRREL_ID) {
        for (int x = 0; x < W; x++) { /* hills or snowy mountains */
            uint32_t u = far + (uint32_t)x;
            int h = peaks ? 10 + ramp(u + 20u, 74u, 34) : 6 + ramp(u, 58u, 9) + ramp(u + 9u, 23u, 3);
            int snow = peaks ? h - 26 + ramp(u, 7u, 5) : 0;
            ksm_px(fb, x, FAR - h, 1);
            if (snow > 1) ksm_vline(fb, x, FAR - h + snow, 2, 1);
        }
    }
    if (who == FOX_ID) { /* deep woods */
        for (int k = 0; k < 5; k++) {
            int x = k * 17 - (int)(far % 17u);
            ksm_vline(fb, x, SKY, FAR - SKY, 1);
            ksm_vline(fb, x + 2, SKY, FAR - SKY, 1);
        }
        for (int k = 0; k < 3; k++) trunk(fb, k * 43 - (int)(mid % 43u) - 9, 10, 0);
        foliage(fb, SKY, 4, mid, 3u);
    } else if (who == HOG_ID) { /* a glade of mushrooms */
        for (int k = 0; k < 4; k++) {
            uint32_t n = far / 29u + (uint32_t)k;
            pine(fb, k * 29 - (int)(far % 29u), FAR, 26 + (int)(n * 7u % 9u));
        }
        for (int k = 0; k < 5; k++) { /* tall and small in turn */
            uint32_t n = mid / 21u + (uint32_t)k;
            toadstool(fb, k * 21 - (int)(mid % 21u) - 4, n & 1u ? 9 : 15 + (int)(n % 3u), n & 1u ? 6 : 9);
        }
        for (uint32_t i = 0; i < 6u; i++) { /* fireflies */
            int x = (int)((i * 23u + 72u - mid % 72u) % 72u), y = 58 + (int)(i * 19u % 31u) + ramp(cam / 6u + i * 5u, 10u, 3);
            ksm_px(fb, x, y, 1);
            if ((cam / 16u + i) % 3u) {
                ksm_hline(fb, x - 1, y, 3, 1);
                ksm_vline(fb, x, y - 1, 3, 1);
            }
        }
    } else if (who == SQUIRREL_ID) { /* old oaks */
        for (int k = 0; k < 4; k++) {
            uint32_t n = mid / 33u + (uint32_t)k;
            oak(fb, k * 33 - (int)(mid % 33u), 21 + (int)(n * 5u % 8u), 12 + (int)(n * 3u % 4u));
        }
    } else if (who == BEAR_ID) { /* pines, close together */
        for (int k = 0; k < 6; k++) {
            uint32_t n = mid / 15u + (uint32_t)k;
            pine(fb, k * 15 - (int)(mid % 15u), FAR, 12 + (int)(n * 7u % 15u));
        }
    } else { /* birches around a meadow */
        for (int k = 0; k < 3; k++) trunk(fb, k * 37 - (int)(mid % 37u) - 6, 6, 1);
        foliage(fb, SKY, 1, mid, 1u);
        for (uint32_t i = 0; i < 2u; i++) {
            int x = (int)((i * 41u + 80u - cam / 2u % 80u) % 80u) - 5, y = 72 + (int)i * 11 + ramp(cam / 4u + i * 9u, 18u, 6);
            sprite(fb, x, y, (cam / 10u + i) & 1u ? WINGS_OPEN : WINGS_SHUT, 1, 0);
        }
    }
    ksm_hline(fb, 0, FAR, W, 1);

    /* The ground, and what grows on it */
    uint32_t apart = who == RABBIT_ID ? 13u : 31u;
    for (int k = 0; k < 7; k++) {
        uint32_t n = cam / apart + (uint32_t)k, dice = n * 2654435761u >> 24;
        if (dice % 4u) sprite(fb, k * (int)apart - (int)(cam % apart) - 6, GROUND - 7, PLANTS[who], 0, 0);
    }
    ksm_hline(fb, 0, GROUND, W, 1);
    ksm_fill_rect(fb, 0, PANEL - 2, W, 2, 1);
    for (int x = -1; x < W; x++) {
        uint32_t u = cam + (uint32_t)x, dice = u * 2654435761u >> 20;
        if (who == SQUIRREL_ID) { /* the bark of a fallen log */
            for (int y = GROUND + 2; y < PANEL - 2; y += 2) {
                if ((u + (uint32_t)y * 13u) % 31u < 22u) ksm_px(fb, x, y, 1);
            }
        } else if (who == BEAR_ID) { /* a stream */
            for (int y = GROUND + 2; y < PANEL - 2; y += 2) {
                uint32_t wave = (u + (uint32_t)y * 9u) % 19u;
                if (wave < 7u) ksm_px(fb, x, y + (wave > 1u && wave < 5u), 1);
            }
        } else {
            if (dice % 13u == 0u) ksm_vline(fb, x, GROUND - 2, 2, 1);
            if (dice % 7u == 0u) ksm_hline(fb, x, GROUND + 2 + (int)(dice / 7u % 5u), 2, 1);
        }
    }
    if (who == SQUIRREL_ID) { /* a knot */
        int x = 70 - (int)(cam % 90u);
        ksm_fill_rect(fb, x, GROUND + 2, 9, 5, 0);
        ksm_round_rect(fb, x, GROUND + 2, 9, 5, 1);
        ksm_hline(fb, x + 3, GROUND + 4, 3, 1);
    } else if (who == BEAR_ID) {
        sprite(fb, 70 - (int)(cam * 5u / 4u % 97u), GROUND + 3, FISH, 1, 0);
    }
}

static void sky(uint8_t *fb, int night, int clouds) {
    if (night) {
        static const uint8_t STARS[][2] = {{34, 30}, {60, 39}, {40, 53}, {62, 52}, {6, 60}, {27, 62}, {52, 45}};
        for (int y = -8; y <= 8; y++) {
            for (int x = -8; x <= 8; x++) {
                if (x * x + y * y <= 64 && (x - 4) * (x - 4) + (y + 3) * (y + 3) > 42) ksm_px(fb, 17 + x, 45 + y, 1);
            }
        }
        for (unsigned i = 0; i < sizeof STARS / sizeof STARS[0]; i++) ksm_px(fb, STARS[i][0], STARS[i][1], 1);
        ksm_hline(fb, 48, 35, 5, 1);
        ksm_vline(fb, 50, 33, 5, 1);
    } else {
        ksm_circle(fb, 54, 44, 7, 1);
        for (int y = 2; y < 6; y++) {
            for (int x = -4; x <= 4; x++) ksm_px(fb, 54 + x, 44 + y, (x + y) & 1);
        }
        if (clouds) {
            sprite(fb, 28, 36, CLOUD, 0, 0);
            sprite(fb, 6, 48, CLOUD, 0, 0);
        }
    }
}

static void leaves(uint8_t *fb, uint32_t cam) {
    for (uint32_t i = 0; i < 6u; i++) {
        int x = (int)((i * 29u + 4096u * 72u - cam / 2u % (4096u * 72u)) % 72u) - 2, y = 54 + (int)((i * 17u + cam / 5u) % 44u);
        ksm_hline(fb, x, y, 3, 1);
        ksm_px(fb, x + 1 + (int)(i & 1u), y - 1, 1);
        ksm_px(fb, x + (int)(i & 1u), y + 1, 1);
    }
}

static void acorns(uint8_t *fb, const game_t *g, uint8_t around) {
    uint32_t cam = g->camera >> 8;
    for (uint32_t n = cam / ACORN_GAP; n * ACORN_GAP < cam + KSM_WIDTH; n++) {
        int kind = acorn_kind(n);
        if (kind != NO_ACORN && !(g->taken >> (n & 31u) & 1u)) {
int x = (int)(n * ACORN_GAP - cam), y = kind == LOW_ACORN ? GROUND - 11 : ACORN_Y + (int)(n * 5u % 9u) - (int)(cam / 12u & 1u);
            sprite(fb, x, y, BIG_ACORN, 1, around); /* with a thin clear edge, to stand out */
        }
    }
}

/* The controls are shapes from each hero's world: 1 inside, 0 outside. */
static int quill_key(int i, int j, int w) {
    if (j == 0) return i % 3 == 1 && i < w - 1;
    return (i > 0 && i < w - 1) || (j > 1 && j < 9);
}

static int fox_head(int i, int j, int w) {
    if (j < 2) return i <= j || i >= w - 1 - j;
    return j < 8 || (i >= j - 7 && i < w - (j - 7));
}

static int fox_tail(int i, int j, int w) {
    static const uint8_t HALF[] = {1, 2, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 2, 1, 0};
    int d = j - 4;
    (void)w;
    return (d < 0 ? -d : d) <= HALF[i];
}

static int hog_back(int i, int j, int w) {
    static const uint8_t TALL[] = {2, 5, 6, 8, 7, 9, 8, 9, 8, 9, 8, 9, 7, 8, 6, 5, 4, 3, 2, 1};
    (void)w;
    return j >= 9 - TALL[i];
}

static int within(const uint8_t *half, int i, int j) {
    int d = j - 4;
    return (d < 0 ? -d : d) < half[i];
}

static int carrot(int i, int j, int w) {
    static const uint8_t HALF[] = {4, 5, 5, 5, 5, 5, 4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 1, 1, 1};
    (void)w;
    return within(HALF, i, j);
}

static int fish(int i, int j, int w) {
    static const uint8_t HALF[] = {1, 2, 3, 4, 4, 5, 5, 5, 5, 5, 4, 4, 3, 3, 2, 2, 3, 4, 5, 5};
    (void)w;
    return within(HALF, i, j);
}

static int long_acorn(int i, int j, int w) {
    static const uint8_t HALF[] = {1, 3, 4, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 2, 1, 1};
    (void)w;
    return within(HALF, i, j);
}

static int soft_key(int i, int j, int w) {
    return j > 1 && ((i > 0 && i < w - 1) || (j > 2 && j < 10));
}

static int rabbit_key(int i, int j, int w) {
    return soft_key(i, j, w) || (j < 2 && ((i > 1 && i < 5) || (i > w - 6 && i < w - 2)) && (j || i == 3 || i == w - 4));
}

static int bear_key(int i, int j, int w) {
    return soft_key(i, j, w) || (j < 2 && ((i > 0 - j && i < 4) || (i > w - 5 && i < w - 1 + j)));
}

static int squirrel_key(int i, int j, int w) {
    return soft_key(i, j, w) || (j < 2 && (i == 1 || i == w - 2 || (j && (i == 2 || i == w - 3))));
}

typedef struct {
    const char *const *body, *const *nap, *const *ball, *const *face;
    const int8_t (*hind)[4], (*fore)[4];
    int (*battery)(int, int, int), (*key)(int, int, int);
    uint8_t x, top, hip;    /* where the body starts, and its top and hips above the ground */
    uint8_t legs[4], wide;  /* far hind, far fore, near hind, near fore, from x */
    uint8_t eyes[2][2], dark_eyes;
    uint8_t ball_size, tucks, hops, night;
} friend_t;

static const friend_t FRIENDS[KSM_PROFILE_COUNT] = {
    {FOX, FOX_NAP, FOX_BALL, FOX_FACE, HINDLEG, FORELEG, fox_tail, fox_head,
     HERO_X, 26, 11, {14, 31, 10, 27}, 3, {{31, 6}, {36, 6}}, 0, 14, 0, 0, 0},
    {HOG, HOG_NAP, HOG_BALL, HOG_FACE, SHORTLEG, SHORTLEG, hog_back, quill_key,
     16, 21, 6, {9, 21, 6, 17}, 3, {{22, 9}, {22, 9}}, 1, 15, 1, 0, 1},
    {SQUIRREL, SQUIRREL_NAP, SQUIRREL_BALL, SQUIRREL_FACE, SHORTLEG, SHORTLEG, long_acorn, squirrel_key,
     12, 25, 6, {17, 27, 14, 23}, 3, {{34, 8}, {34, 8}}, 0, 14, 1, 0, 0},
    {BEAR, BEAR_NAP, BEAR_BALL, BEAR_FACE, SHORTLEG, SHORTLEG, fish, bear_key,
     12, 25, 6, {8, 25, 2, 20}, 5, {{29, 4}, {34, 4}}, 0, 14, 0, 0, 1},
    {RABBIT, RABBIT_NAP, RABBIT_BALL, RABBIT_FACE, SHORTLEG, SHORTLEG, carrot, rabbit_key,
     15, 26, 6, {10, 20, 6, 17}, 3, {{28, 11}, {28, 11}}, 1, 14, 0, 1, 0},
};

/* A stone on the ground, or a log that hangs from vines, just high enough for a ball. */
static void traps(uint8_t *fb, const game_t *g, uint32_t now, int who) {
    uint32_t cam = g->camera >> 8, n = cam / TRAP_GAP;
    for (n = n > 1u ? n - 2u : 0u; trap_at(n) < cam + KSM_WIDTH + TRAP_WARN; n++) {
        int x = (int)(trap_at(n) - cam) - 12, y = GROUND - 34;
        if (x < -30) continue;
        if (x > W + 6) {
            if (g->speed && cam / 10u % 3u) { /* ahead */
                ksm_fill_rect(fb, 40, 62, 28, 11, 0);
                ksm_fill_round_rect(fb, 41, 63, 26, 9, 1);
                ksm_text3x5(fb, 43, 65, is_stone(n) ? "SPACE" : "SHIFT", 0);
                ksm_vline(fb, 64, 65, 3, 0);
                ksm_px(fb, 64, 69, 0);
            }
            continue;
        }
        if (is_stone(n)) {
            sprite(fb, x + 3, GROUND - 9, STONE, 1, 0);
            continue;
        }
        if (g->hurt) x += (now / 100u & 1u) ? 2 : -2; /* it swings */
        for (int v = 0; v < 2; v++) {
            for (int row = SKY; row < y; row++) {
                int vine = x + 4 + v * 15 + (row / 4 & 1);
                ksm_hline(fb, vine - 1, row, 3, 0);
                ksm_px(fb, vine, row, 1);
                if (row % 9 == 4) ksm_hline(fb, vine + 1, row, 2, 1);
            }
        }
        ksm_fill_rect(fb, x - 1, y - 1, 26, 12, 0);
        ksm_fill_round_rect(fb, x, y, 24, 10, 1);
        for (int row = 2; row < 9; row += 2) { /* bark */
            for (int i = 1; i < 16; i++) {
                if ((i + row * 5) % 9 < 5) ksm_px(fb, x + i, y + row, 0);
            }
        }
        ksm_fill_round_rect(fb, x + 17, y + 1, 6, 8, 0); /* the sawn end, with a ring */
        ksm_round_rect(fb, x + 18, y + 3, 4, 4, 1);
        sprite(fb, x + 8, y - 7, PLANTS[who], 1, 0);
    }
}

static void eyes(uint8_t *fb, int x, int y, const friend_t *f) {
    /* At full resolution, so that both are the same. */
    for (int i = 0; i < 2; i++) ksm_fill_rect(fb, x + f->eyes[i][0], y + f->eyes[i][1], 2, 2, f->dark_eyes);
}

/* Night is light on dark. The animals and the lit hollows are flipped twice, so they keep their own colors. */
static void flip(uint8_t *fb) {
    for (int i = 0; i < (int)KSM_FB_BYTES; i++) fb[i] ^= 0xFFu;
}

static void scene(uint8_t *fb, const game_t *g, const ksm_state_t *s, int who, int away) {
    const friend_t *f = &FRIENDS[who];
    uint32_t now = s->now_ms, cam = g->camera >> 8;
    sky(fb, f->night ^ g->swapped, who != FOX_ID);
    scenery(fb, cam, who);
    if (who == SQUIRREL_ID) leaves(fb, cam);
    acorns(fb, g, 0);
    int up = jump_height(g, now), step = (int)(cam / 9u & 1u), feet = GROUND - up;
    int ball = !away && (g->rolling || (f->tucks && up));
    int nap = away || (!ball && !g->speed && now - g->key_ms > NAP_MS);
    int fresh = now - g->key_ms < ACT_ON_MS;
    int dig = g->digging && fresh && !ball && !up && !nap, love = g->loving && fresh && !nap;
    int blink = love || g->hurt || (!g->speed && now / 200u % 14u == 0u);
    int dark = f->night ^ g->swapped;
    if (dark) flip(fb);
    big_clear();
    if (nap) {
        int rows = 0;
        while (f->nap[rows]) rows++;
        big_add(0, f->nap);
        big_draw(fb, f->x, GROUND - rows * 3 / 2);
    } else if (ball) {
        int turn = (int)(up ? (now - g->jump_ms) / 90u : cam / 11u), size = f->ball_size * 3 / 2;
        big_turned(f->ball, f->ball_size, turn);
        big_draw(fb, 22, feet - size);
        for (int i = 0; who != HOG_ID && i < 2; i++) { /* the eyes turn along */
            int x = 4 + i * 5, y = 6;
            for (int q = 0; q < (turn & 3); q++) {
                int old = x;
                x = size - 2 - y;
                y = old;
            }
            ksm_fill_rect(fb, 22 + x, feet - size + y, 2, 2, f->dark_eyes);
        }
    } else {
        /* A trot: legs move in diagonal pairs, half a stride apart, and the body rises on each support. The rabbit
         * hops: hind legs together, then front legs, and it leaves the ground in between. */
        int still = !g->speed || up, trot = still ? 0 : (int)(cam / 7u & 3u), other = still ? 0 : (trot + 2) & 3;
        int bob = still ? 0 : f->hops ? (trot == 2 ? 4 : trot & 1 ? 2 : 0) : !(trot & 1);
        if (f->hops) feet -= bob;
        int hind = up ? 1 : trot, fore = up ? 3 : other, hip = feet - f->hip;
        int paw = (int)(now / 100u & 3u); /* the front paws dig in turn */
        if (dig) {
            fore = paw;
            bob = -(paw & 1);
        }
        int y = feet - f->top - (f->hops ? 0 : bob);
        const int8_t *legs[4] = {f->hind[f->hops || up ? hind : other], f->fore[dig ? (paw + 2) & 3 : f->hops || up ? fore : trot],
                                 f->hind[hind], f->fore[fore]};
        for (int i = 0; dark && i < 4; i++) { /* at night the legs need an outline as well */
            const int8_t *at = legs[i];
            int x = f->x + f->legs[i] - 1, wide = f->wide - (i < 2), foot = hip + at[3];
            limb(fb, x, hip, x + at[0], hip + at[1], wide + 2, 0, hip);
            limb(fb, x + at[0], hip + at[1], x + at[2], foot, wide + 2, 0, hip);
            ksm_hline(fb, x + at[2], foot + 1, wide + 3, 0);
            if (foot + 2 < GROUND) ksm_hline(fb, x + at[2] + 1, foot + 2, wide + 1, 0);
        }
        for (int i = 0; i < 2; i++) leg(fb, f->x + f->legs[i], hip, legs[i], f->wide - 1, 0);
        big_add(0, f->body);
        if (who == FOX_ID) {
            int wag = up ? 3 : g->speed ? trot : (int)(now / 400u & 3u);
            if (wag == 1) big_add(1, TAIL_UP);
            else if (wag == 3) big_add(7, TAIL_LOW);
            else big_add(4, TAIL_MID);
        } else if (who == HOG_ID && (trot & 1)) { /* the quills shake */
            for (int i = 1; i < 20; i++) big[1][i] = big[1][i + 1];
        } else if (who == SQUIRREL_ID && (g->speed ? trot > 1 : (int)(now / 400u & 1u))) { /* the tail swings */
            for (int j = 1; j < 8; j++) {
                for (int i = 11; i > 0; i--) big[j][i] = big[j][i - 1];
            }
        }
        big_draw(fb, f->x, y);
        if (!blink) eyes(fb, f->x, y, f);
        for (int i = 2; i < 4; i++) leg(fb, f->x + f->legs[i], hip, legs[i], f->wide, 1);
    }
    if (dark) flip(fb);
    if (nap) {
        /* One z after another drifts up, then they start again. */
        int z = (int)(now / 500u % 4u);
        if (z > 0) ksm_fill_rect(fb, 48 + (z & 1), GROUND - 25 - z, 5, 7, 0);
        if (z > 1) ksm_fill_rect(fb, 53 - (z & 1), GROUND - 35 - z, 7, 9, 0);
        if (z > 2) ksm_fill_rect(fb, 59, GROUND - 49, 7, 9, 0);
        if (z > 0) ksm_text3x5(fb, 49 + (z & 1), GROUND - 24 - z, "Z", 1);
        if (z > 1) ksm_text5x7(fb, 54 - (z & 1), GROUND - 34 - z, "z", 1);
        if (z > 2) ksm_text5x7(fb, 60, GROUND - 48, "Z", 1);
    }
    if (dig) { /* dirt flies, and piles up behind */
        int heap = (int)((now - g->dig_ms) / 250u), hole = f->x + f->legs[3];
        if (heap > 5) heap = 5;
        for (int i = 0; i < heap; i++) ksm_hline(fb, f->x - 8 + i, GROUND - 1 - i, 11 - i * 2, 1);
        ksm_fill_rect(fb, hole, GROUND, 9, 1, 0);
        ksm_hline(fb, hole + 1, GROUND + 2, 7, 1);
        ksm_px(fb, hole, GROUND + 1, 1);
        ksm_px(fb, hole + 8, GROUND + 1, 1);
        for (int i = 0; i < 5; i++) {
            int t = (int)((now / 50u + (uint32_t)i * 13u) & 15u), x = f->x + 5 - t * (2 + (i & 1)) / 2;
            ksm_fill_rect(fb, x, GROUND - 4 - t * (16 - t) * (10 + i * 2) / 64, 2, 2, 1);
        }
    }
    traps(fb, g, now, who);
    if (g->hurt) { /* seeing stars */
        static const int8_t ORBIT[8][2] = {{10, 0}, {7, 2}, {0, 3}, {-7, 2}, {-10, 0}, {-7, -2}, {0, -3}, {7, -2}};
        for (uint32_t i = 0; i < 3u; i++) {
            const int8_t *at = ORBIT[(now / 100u + i * 3u) & 7u];
            int x = f->x + 31 + at[0], y = feet - 29 + at[1];
            ksm_fill_rect(fb, x - 2, y - 2, 5, 5, 0);
            ksm_hline(fb, x - 1, y, 3, 1);
            ksm_vline(fb, x, y - 1, 3, 1);
        }
        int y = GROUND - 62 - (int)((now - g->ouch_ms) / 150u);
        ksm_fill_rect(fb, 23, y - 1, 13, 9, 0);
        ksm_text5x7(fb, 24, y, "-3", 1);
    }
    if (love) {
        uint32_t t = (now - g->love_ms) / 50u;
        for (uint32_t i = 0; i < 3u; i++) {
            if (t < i * 9u) continue; /* one after another */
            int rise = (int)((t - i * 9u) % 27u), sway = (rise / 4 & 1) + (int)i * 9;
            sprite(fb, 26 + sway, feet - 34 - rise, HEART, 1, 0);
        }
    }
    if (g->speed > 20u && !up) { /* dust */
        ksm_hline(fb, 7 - step * 3, GROUND - 3, 3, 1);
        ksm_hline(fb, 3 + step * 3, GROUND - 6, 2, 1);
    }
    if (g->grab_ms && now - g->grab_ms < 600u && !g->hurt) { /* not over the "-3" */
        int y = GROUND - 66 - (int)((now - g->grab_ms) / 100u);
        ksm_fill_rect(fb, 29, y - 1, 9, 7, 0);
        ksm_text3x5(fb, 30, y, "+1", 1);
    }
}

static int sign(int i, int j, int w) { /* points to the right */
    int d = j - 6;
    return i < w - (d < 0 ? -d : d);
}

/* Solid up to column `fill`, an outline after that. */
static void shape(uint8_t *fb, int x, int y, int w, int h, int (*in)(int, int, int), int fill, int dotted) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            if (!in(i, j, w)) continue;
            int edge = !i || !j || i == w - 1 || j == h - 1 || !in(i - 1, j, w) || !in(i + 1, j, w) ||
                       !in(i, j - 1, w) || !in(i, j + 1, w);
            if (i < fill || (edge && !(dotted && ((i + j) & 1)))) ksm_px(fb, x + i, y + j, 1);
        }
    }
}

static void battery(uint8_t *fb, int (*in)(int, int, int), uint8_t level, uint8_t charging) {
    int known = level <= 100u;
    shape(fb, 1, 1, 20, 9, in, known ? (level * 20 + 99) / 100 : 0, !known);
    char percent[6] = "?";
    if (known) ksm_format_u8(percent, level, "%");
    int w = ksm_text3x5_width(percent), low = known && level <= 15u && !charging;
    if (low) ksm_fill_rect(fb, 22, 2, w + 2, 7, 1);
    ksm_text3x5(fb, 23, 3, percent, !low);
    if (charging) ksm_text3x5(fb, 24 + w, 3, "+", 1);
}

static void bars(uint8_t *fb, int x, int linked) {
    if (linked) {
        for (int i = 0; i < 3; i++) ksm_fill_rect(fb, x + i * 3, 7 - i * 2, 2, 2 + i * 2, 1);
    } else {
        ksm_line(fb, x + 1, 2, x + 7, 8, 1);
        ksm_line(fb, x + 7, 2, x + 1, 8, 1);
    }
}

static void label(uint8_t *fb, int y, const char *text, uint8_t on) {
    int w = ksm_text5x7_width(text);
    if (w <= 58) {
        ksm_text5x7_centered(fb, y, text, on);
    } else {
        char cut[16];
        int n = 0;
        for (; text[n] && n < 15; n++) cut[n] = text[n];
        cut[n] = '\0';
        ksm_text3x5_centered_in(fb, 1, 64, y + 1, cut, on);
    }
}

static void mod_key(uint8_t *fb, int x, int w, const char *text, int on, const friend_t *f) {
    shape(fb, x, 148, w, 11, f->key, on ? w : 0, 0);
    ksm_text3x5_centered_in(fb, x, w, 151, text, !on);
}

static int hollow(int i, int j, int w) {
    int x = i * 2 - (w - 1), y = (j * 2 - 16) * 3 / 2;
    return x * x + y * y <= (w - 1) * (w - 1);
}

#define HOLLOW_X(i) ((i) & 1 ? 28 : 9)
#define HOLLOW_Y(i) (24 + (i) * 18)

/* What is left of a branch that was sawn off, with its rings, and a leaf that did not give up. */
static void stub(uint8_t *fb) {
    for (int x = 53; x < 63; x++) {
        int top = 65 - (x - 53) / 2, thick = 10 - (x - 53) / 5;
        ksm_vline(fb, x, top, thick, 0);
        ksm_px(fb, x, top, 1);
        ksm_vline(fb, x, top + thick - 1, 2, 1);
        if (x < 60 && x % 4) ksm_px(fb, x, top + 4, 1);
        if (x & 1) ksm_px(fb, x, top + thick - 3, 1);
    }
    for (int y = -5; y <= 5; y++) {
        for (int x = -3; x <= 3; x++) {
            int d = x * x * 25 + y * y * 9;
            if (d <= 240) ksm_px(fb, 63 + x, 65 + y, d > 130 || d < 10);
        }
    }
    ksm_line(fb, 58, 73, 59, 76, 1);
    ksm_hline(fb, 59, 76, 3, 1);
    ksm_fill_rect(fb, 60, 77, 3, 2, 1);
}

static void bird(uint8_t *fb, const game_t *g, uint32_t now) {
    uint32_t t = now - g->jump_ms;
    if (g->jump_ms && t < 1500u) { /* startled by a jump */
        int up = (int)(4u * 30u * t * (1500u - t) / (1500u * 1500u));
        sprite(fb, 60, 53 - up, now / 100u & 1u ? BIRD_UP : BIRD_DOWN, 1, 0);
    } else {
        int nod = g->typed && now - g->key_ms < 150u;
        sprite(fb, 59, 53 + nod, BIRD, 1, 0);
        if (!g->speed && now - g->key_ms > NAP_MS) ksm_px(fb, 62, 54 + nod, 1); /* asleep */
    }
}

static void shut_eyes(uint8_t *fb, int x, int y, int who) {
    static const uint8_t EYES[KSM_PROFILE_COUNT][3] = {{3, 9, 4}, {3, 9, 4}, {2, 10, 4}, {3, 9, 4}, {3, 8, 5}};
    int top = y + EYES[who][2];
    for (int i = 0; i < 2; i++) {
        int at = x + EYES[who][i];
        if (who == HOG_ID) {
            ksm_px(fb, at, top, 0);
            ksm_hline(fb, at - 1, top + 1, 3, 1);
        } else if (who == RABBIT_ID) {
            ksm_hline(fb, at, top, 2, 0);
        } else {
            ksm_vline(fb, at, top, 2, 1);
        }
    }
}

static void tree(uint8_t *fb, const ksm_state_t *s, const game_t *g, uint8_t selected, int linked) {
    uint32_t now = s->now_ms, cam = g->camera >> 8;
    int dark = FRIENDS[selected].night ^ g->swapped;
    for (int y = 18; y < GROUND; y++) {
        uint32_t v = (uint32_t)y;
        int foot = y > 104 ? (y - 104) * (y - 104) / 32 : 0, limb = y < 30 ? (30 - y) * (30 - y) / 22 : 0;
        int left = 5 + ramp(v + 6u, 37u, 3) + ramp(v, 11u, 1) - foot - limb;
        int right = 56 - ramp(v + 21u, 43u, 3) + ramp(v + 4u, 13u, 1) + foot + limb;
        ksm_px(fb, left, y, 1);
        ksm_hline(fb, right - 1, y, 2, 1);
        for (int x = right - 8; x < right - 1; x++) { /* the side away from the sun */
            if (x > right - 5 ? (x + y) & 1 : !(x & 1) && !((x / 2 + y) & 1)) ksm_px(fb, x, y, 1);
        }
        for (int i = 0; i < 10; i++) { /* furrows in the bark */
            uint32_t at = v + (uint32_t)i * 17u;
            int x = left + 4 + i * 5 + ramp(at, 31u, 3);
            if (x < right - 7 && at % 29u < 19u) ksm_px(fb, x, y, 1);
            if (x < right - 8 && at % 29u > 5u && at % 29u < 9u) ksm_px(fb, x + 1, y, 1);
        }
    }
    static const uint8_t ROOTS[][4] = {{12, 113, 7, 121}, {21, 115, 23, 121}, {33, 114, 31, 121}, {45, 113, 51, 121}};
    for (unsigned i = 0; i < sizeof ROOTS / sizeof ROOTS[0]; i++) {
        ksm_line(fb, ROOTS[i][0], ROOTS[i][1], ROOTS[i][2], ROOTS[i][3], 1);
        ksm_line(fb, ROOTS[i][0] + 1, ROOTS[i][1], ROOTS[i][2] + 1, ROOTS[i][3], 1);
    }
    stub(fb);
    bird(fb, g, now);
    for (uint32_t i = 0; i < 4u; i++) { /* leaves come down while typing */
        int y = 22 + (int)((cam / 2u + i * 27u) % 96u), x = (int)(i * 21u % 64u) + ramp((uint32_t)y + i * 5u, 22u, 5) - 2;
        ksm_fill_rect(fb, x - 1, y - 2, 6, 5, 0);
        ksm_hline(fb, x, y, 4, 1);
        ksm_hline(fb, x + 1, y - 1, 2, 1);
        ksm_px(fb, x + (y / 4 & 1 ? 0 : 3), y + 1, 1);
    }
    foliage(fb, 11, 5, cam / 24u & 1u, selected == RABBIT_ID ? 1u : selected == HOG_ID ? 2u : 3u);
    if (selected == SQUIRREL_ID) {
        sprite(fb, 0, 26, ACORN, 1, 0);
        sprite(fb, 60, 25, ACORN, 1, 0);
    }
    sprite(fb, 0, GROUND - 7, PLANTS[selected], 1, 0);
    sprite(fb, 60, GROUND - 7, PLANTS[selected], 1, 0);
    ksm_hline(fb, 0, GROUND, W, 1);
    ksm_fill_rect(fb, 0, PANEL - 2, W, 2, 1);
    for (int x = 2; x < W; x += 9) ksm_hline(fb, x, GROUND + 2 + x * 5 % 6, 2, 1);

    /* Everyone has a hollow. Awake: connected. Peeking out: paired. Nobody there: free. The selected one has a solid
     * number and a thick edge. */
    for (int i = 0; i < (int)KSM_PROFILE_COUNT; i++) {
        int x = HOLLOW_X(i), y = HOLLOW_Y(i), cx = i & 1 ? 17 : 43;
        for (int j = 0; j < 17; j++) {
            for (int k = 0; k < 25; k++) {
                if (hollow(k, j, 25)) ksm_px(fb, x + k, y + j, 0);
            }
        }
        char digit[2] = {(char)('1' + i), '\0'};
        int awake = i == selected ? linked : s->profiles_connected >> i & 1;
        int home = awake || i == selected || (s->profiles_bonded >> i & 1);
        if (i == selected) shape(fb, x + 1, y, 23, 17, hollow, 0, 0);
        shape(fb, x, y, 25, 17, hollow, 0, !home);
        ksm_fill_circle(fb, cx, y + 8, 7, 0);
        if (i == selected) ksm_fill_circle(fb, cx, y + 8, 6, 1);
        else ksm_circle(fb, cx, y + 8, 6, 1);
        ksm_text5x7(fb, cx - 2, y + 5, digit, i != selected);
        if (!home) continue;
        int mine = i == selected, asleep = mine && !g->speed && now - g->key_ms > NAP_MS;
        int out = awake && !(mine && g->rolling), at = out ? y + 3 : y + 8;
        if (mine && out) at -= g->jumping ? 2 : g->typed && now - g->key_ms < 150u;
        sprite_top(fb, x + 6, at, FRIENDS[i].face, out ? 99 : 6, 0, 0);
        if (out && (asleep || (mine && g->loving) || (now / 200u + (uint32_t)i * 5u) % 23u == 0u)) {
            shut_eyes(fb, x + 6, at, i);
        }
        for (int j = 0; dark && j < 17; j++) { /* the light is on. The selected one is a bit brighter. */
            for (int k = 0; k < 25; k++) {
                int edge = !hollow(k - 1, j, 25) || !hollow(k + 1, j, 25) || !hollow(k, j - 1, 25) || !hollow(k, j + 1, 25);
                if (hollow(k, j, 25) && !(mine && edge)) ksm_px(fb, x + k, y + j, !ksm_get_px(fb, x + k, y + j));
            }
        }
        if (asleep && awake && now / 500u % 3u) {
            int z = (int)(now / 500u % 3u);
            ksm_fill_rect(fb, x + 18 + z, y + 3 - z * 2, 5, 7, 0);
            ksm_text3x5(fb, x + 19 + z, y + 4 - z * 2, "Z", 1);
        }
    }
}

void ksm_preset_render_left(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    uint8_t selected = s->active_profile % KSM_PROFILE_COUNT;
    const friend_t *f = &FRIENDS[selected];
    int usb = s->transport == KSM_TRANSPORT_USB;
    int linked = usb || (s->transport == KSM_TRANSPORT_BLE && (s->profiles_connected >> selected & 1u));
    static game_t game;
    ksm_clear(fb);
    play(&game, s);
    tree(fb, s, &game, selected, linked);
    ksm_fill_rect(fb, 0, 0, W, 11, 0);
    battery(fb, f->battery, s->central_battery, s->central_charging);
    ksm_text3x5_right(fb, 55, 3, usb ? "USB" : "BT", 1);
    bars(fb, 58, linked);

    char number[8] = "LAYER 0";
    number[6] = (char)('0' + s->layer % 10u);
    shape(fb, 1, 133, 66, 13, sign, 66, 0);
    label(fb, 136, s->layer_name[0] ? s->layer_name : number, 0);
    mod_key(fb, 1, 11, "C", s->mods & KSM_MOD_CTRL, f);
    mod_key(fb, 13, 11, "S", s->mods & KSM_MOD_SHIFT, f);
    mod_key(fb, 25, 11, "A", s->mods & KSM_MOD_ALT, f);
    mod_key(fb, 37, 11, "G", s->mods & KSM_MOD_GUI, f);
    mod_key(fb, 50, 17, "CAP", s->locks & (KSM_LOCK_CAPS | KSM_LOCK_CAPS_WORD), f);
    if (f->night ^ game.swapped) flip(fb);
}

void ksm_preset_render_right(uint8_t fb[KSM_FB_BYTES], const ksm_state_t *s) {
    static game_t game;
    int linked = s->peripheral_connected, who = s->active_profile % KSM_PROFILE_COUNT;
    ksm_clear(fb);
    play(&game, s);
    scene(fb, &game, s, who, !linked);
    battery(fb, FRIENDS[who].battery, s->peripheral_battery, s->peripheral_charging);
    bars(fb, 58, linked);
    char count[5] = {'x', (char)('0' + game.acorns / 100u % 10u), (char)('0' + game.acorns / 10u % 10u),
                     (char)('0' + game.acorns % 10u), '\0'};
    sprite(fb, 17, 14, ACORN, 0, 0);
    ksm_text5x7(fb, 27, 14, count, 1);
    ksm_hline(fb, 0, SKY - 1, W, 1);

    ksm_rect(fb, 1, 135, 66, 12, 1);
    if (who == HOG_ID) {
        for (int x = 4; x < 66; x += 5) { /* quills */
            ksm_px(fb, x, 133, 1);
            ksm_hline(fb, x - 1, 134, 3, 1);
        }
    } else {
        for (int i = 0; i < 3; i++) { /* ears: long, round or pointed */
            int half = who == RABBIT_ID ? i > 0 : who == BEAR_ID ? 1 + (i > 0) : i;
            ksm_hline(fb, 5 - half, 132 + i, 1 + half * 2, 1);
            ksm_hline(fb, 62 - half, 132 + i, 1 + half * 2, 1);
        }
    }
    label(fb, 137, linked ? s->last_key : "No link", 1);
    if (linked) {
        char wpm[10];
        ksm_format_u8(wpm, s->wpm, 0);
        int n = 0;
        while (wpm[n]) n++;
        for (const char *p = " WPM"; *p; p++) wpm[n++] = *p;
        wpm[n] = '\0';
        ksm_text5x7_centered(fb, 150, wpm, 1);
    }
    if (FRIENDS[who].night ^ game.swapped) flip(fb);
}
