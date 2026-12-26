/*
 * Black-box R2 pixel-perfect scaling & UI alignment test suite (SPEC.md §4.1 & §8).
 * Verifies:
 *  - Solo idle battle sprites render at exact 1:1 scale (256, 256) without soft_sin distortion.
 *  - Double battle (battle.pair) eliminates continuous soft_sin idle pixel wobble while
 *    preserving test_double_render.c HUD geometry.
 *  - Title screen has zero bounding-box overlap between "The Brimming Storm" and DRAKORA / FLARIX.
 *  - START menu scroll arrows and cursor stay clear of WIN_STD frame borders and item labels.
 *  - Integer nearest-neighbor scaling produces uniform NxN pixel blocks (render_maps & shot).
 */
#include "harness.h"
#include <stdlib.h>

static int find_oam_tile(int tile)
{
    for (int i = 0; i < oam_count; i++)
        if ((oam_shadow[i * 4 + 2] & 1023) == tile) return i;
    return -1;
}

static void get_oam_affine(int idx, int *is_aff, s16 mat[4])
{
    u16 a0 = oam_shadow[idx * 4 + 0];
    u16 a1 = oam_shadow[idx * 4 + 1];
    *is_aff = (a0 & ATTR0_AFFINE) != 0;
    if (!*is_aff) {
        mat[0] = 256; mat[1] = 0; mat[2] = 0; mat[3] = 256;
        return;
    }
    int aff = (a1 >> 9) & 31;
    mat[0] = (s16)oam_shadow[(aff * 4 + 0) * 4 + 3];
    mat[1] = (s16)oam_shadow[(aff * 4 + 1) * 4 + 3];
    mat[2] = (s16)oam_shadow[(aff * 4 + 2) * 4 + 3];
    mat[3] = (s16)oam_shadow[(aff * 4 + 3) * 4 + 3];
}

static int canvas_px(int x, int y)
{
    int cx = x >> 3, cy = y >> 3;
    if ((unsigned)cx >= CANVAS_COLS || (unsigned)cy >= CANVAS_ROWS) return 0;
    u32 row = canvas[(cy * CANVAS_COLS + cx) * 8 + (y & 7)];
    return (int)((row >> ((x & 7) * 4)) & 0xF);
}

static void test_solo_battle_1to1(void)
{
    fresh_game();
    give_starter();
    battle_start_wild(monster_make(SP_NIBBIT, 6));
    battle.state = BST_ACTION;
    battle.timer = 60;
    battle_load_scene();
    battle_load_mon_gfx(SIDE_ENEMY);
    battle_load_mon_gfx(SIDE_ALLY);
    disp_sync(SIDE_ENEMY);
    disp_sync(SIDE_ALLY);
    battle.disp[SIDE_ENEMY].visible = 1;
    battle.disp[SIDE_ALLY].visible = 1;
    battle.disp[SIDE_ENEMY].inlantern = 0;
    battle.disp[SIDE_ALLY].inlantern = 0;
    battle.disp[SIDE_ENEMY].pop = 0;
    battle.disp[SIDE_ALLY].pop = 0;
    battle.disp[SIDE_ENEMY].fade = 0;
    battle.disp[SIDE_ALLY].fade = 0;
    battle.disp[SIDE_ENEMY].shrink = 0;
    battle.disp[SIDE_ALLY].shrink = 0;
    feel.sx[SIDE_ENEMY] = feel.sy[SIDE_ENEMY] = 256;
    feel.sx[SIDE_ALLY] = feel.sy[SIDE_ALLY] = 256;
    anim_clear();

    int non_1to1 = 0;
    for (int f = 0; f < 64; f++) {
        frame_count++;
        oam_begin();
        battle_draw();
        oam_end();
        const int tiles[2] = { OT_MON_A, OT_MON_B };
        for (int s = 0; s < 2; s++) {
            int idx = find_oam_tile(tiles[s]);
            if (idx < 0) { non_1to1++; continue; }
            int aff = 0;
            s16 mat[4];
            get_oam_affine(idx, &aff, mat);
            if (mat[0] != 256 || mat[1] != 0 || mat[2] != 0 || mat[3] != 256)
                non_1to1++;
        }
    }
    CHECK(non_1to1 == 0, "idle solo battle battlers render at exact 1:1 (256, 256) without soft_sin distortion");
}

static const TrainerTeam pair_a = {
    .name = "OAK", .count = 1, .species = { SP_PYREFOX }, .level = { 12 }, .prize = 70, .scene = BSCENE_RING,
};
static const TrainerTeam pair_b = {
    .name = "ASH", .count = 1, .species = { SP_AXOLURK }, .level = { 12 }, .prize = 70, .scene = BSCENE_RING,
};

static void sprite_opaque_bbox(const u32 *gfx64, int sx, int sy, int *x0, int *y0, int *x1, int *y1)
{
    int min_x = 64, min_y = 64, max_x = -1, max_y = -1;
    for (int ty = 0; ty < 8; ty++)
        for (int tx = 0; tx < 8; tx++) {
            const u32 *tile = gfx64 + (ty * 8 + tx) * 8;
            for (int r = 0; r < 8; r++) {
                u32 w = tile[r];
                if (!w) continue;
                for (int px = 0; px < 8; px++)
                    if ((w >> (px * 4)) & 0xF) {
                        int gx = tx * 8 + px, gy = ty * 8 + r;
                        if (gx < min_x) min_x = gx;
                        if (gx > max_x) max_x = gx;
                        if (gy < min_y) min_y = gy;
                        if (gy > max_y) max_y = gy;
                    }
            }
        }
    *x0 = sx + min_x;
    *y0 = sy + min_y;
    *x1 = sx + max_x;
    *y1 = sy + max_y;
}

static void test_pair_battle_stability_and_hud(void)
{
    fresh_game();
    Monster a = monster_make(SP_FLARIX, 15);
    Monster b = monster_make(SP_PUFFLEECE, 14);
    give_monster(&a);
    give_monster(&b);
    battle_start_trainer_pair(&pair_a, &pair_b);
    battle_load_scene();
    for (int actor = 0; actor < BATTLE_ACTORS; actor++) {
        battle_load_mon_gfx(actor);
        disp_sync(actor);
        battle.disp[actor].visible = 1;
        battle.disp[actor].inlantern = 0;
        battle.disp[actor].pop = 0;
        battle.disp[actor].fade = 0;
        battle.disp[actor].shrink = 0;
        feel.sx[actor] = feel.sy[actor] = 256;
    }
    anim_clear();
    battle.state = BST_ACTION;
    battle.ui_dirty = battle.hud_dirty = 15;

    /* Preserve test_double_render.c HUD geometry checks. */
    battle.disp[SIDE_ALLY].hp = battle.disp[SIDE_ALLY].max_hp;
    battle.disp[SIDE_ALLY_2].hp = battle.disp[SIDE_ALLY_2].max_hp * 2 / 5;
    battle.disp[SIDE_ENEMY].hp = battle.disp[SIDE_ENEMY].max_hp / 10;
    battle.disp[SIDE_ENEMY_2].hp = battle.disp[SIDE_ENEMY_2].max_hp;
    for (int actor = 0; actor < BATTLE_ACTORS; actor++) hud_draw(actor);
    int banks_ok = 1;
    for (int actor = 0; actor < BATTLE_ACTORS; actor++) {
        int cx = actor >= 2 ? 15 : 0;
        int cy = (actor & 1) ? 0 : 10;
        for (int c = cx + 4; c <= cx + 8; c++)
            if (canvas_banks[(cy + 2) * CANVAS_COLS + c] != BANK_UI_HUD) banks_ok = 0;
        if (canvas_banks[cy * CANVAS_COLS + cx] != BANK_UI_BATTLE ||
            canvas_banks[(cy + 3) * CANVAS_COLS + cx + 14] != BANK_UI_BATTLE) banks_ok = 0;
    }
    int bar_ally = (canvas[(12 * CANVAS_COLS + 4) * 8 + 4] >> 8) & 0xF;
    int bar_ally2 = (canvas[(12 * CANVAS_COLS + 19) * 8 + 4] >> 8) & 0xF;
    int bar_foe = (canvas[(2 * CANVAS_COLS + 4) * 8 + 4] >> 8) & 0xF;
    CHECK(banks_ok && bar_ally == 8 && bar_ally2 == 10 && bar_foe == 12,
          "battle.pair preserves test_double_render.c HUD geometry and bar colors");

    /* Verify zero per-frame soft_sin affine shimmer across 64 idle frames. */
    const int tiles[4] = { OT_MON_A, OT_MON_B, OT_PAIR_FOE, OT_PAIR_ALLY };
    s16 ref_mat[4][4];
    int wobbles = 0;
    for (int f = 0; f < 64; f++) {
        frame_count++;
        oam_begin();
        battle_draw();
        oam_end();
        for (int s = 0; s < 4; s++) {
            int idx = find_oam_tile(tiles[s]);
            if (idx < 0) { wobbles++; continue; }
            int aff = 0;
            s16 mat[4];
            get_oam_affine(idx, &aff, mat);
            if (f == 0) {
                memcpy(ref_mat[s], mat, sizeof(mat));
            } else if (memcmp(ref_mat[s], mat, sizeof(mat)) != 0) {
                wobbles++;
            }
        }
    }
    CHECK(wobbles == 0, "battle.pair has zero continuous soft_sin idle scale wobble");

    /* Check enemy vertical bounds at rest in double battle fall inside y = 32..80. */
    int enemy_oob = 0;
    const int e_tiles[2] = { OT_MON_A, OT_PAIR_FOE };
    const int e_sp[2] = { SP_PYREFOX, SP_AXOLURK };
    for (int e = 0; e < 2; e++) {
        int idx = find_oam_tile(e_tiles[e]);
        if (idx < 0) { enemy_oob++; continue; }
        int oam_y = oam_shadow[idx * 4 + 0] & 255;
        if (oam_y >= 160) oam_y -= 256;
        int aff = 0;
        s16 mat[4];
        get_oam_affine(idx, &aff, mat);
        int gx0, gy0, gx1, gy1;
        sprite_opaque_bbox(mon_front_gfx[e_sp[e]], 0, 0, &gx0, &gy0, &gx1, &gy1);
        int center_y = oam_y + (aff ? 64 : 32);
        int sy_min = SCREEN_HEIGHT, sy_max = -1;
        for (int sy = oam_y; sy < oam_y + (aff ? 128 : 64); sy++) {
            int ty = 32 + ((mat[3] * (sy - center_y)) >> 8);
            if (ty >= gy0 && ty <= gy1) {
                if (sy < sy_min) sy_min = sy;
                if (sy > sy_max) sy_max = sy;
            }
        }
        if (sy_max < sy_min || sy_min < 32 || sy_max > 80) enemy_oob++;
    }
    CHECK(enemy_oob == 0, "battle.pair enemy vertical bounds stay inside y=32..80");

    /* Drive a real pair battle intro to BST_ACTION and verify keeper portraits dismissed. */
    fresh_game();
    give_monster(&a);
    give_monster(&b);
    battle_start_trainer_pair(&pair_a, &pair_b);
    for (int f = 0; f < 600 && battle.state != BST_ACTION; f++)
        step((f & 3) == 0 ? KEY_A : 0);
    CHECK(battle.state == BST_ACTION && portrait[0].on == 0 && portrait[1].on == 0,
          "battle.pair dismisses both keeper portraits cleanly by BST_ACTION");
}

static void test_title_no_overlap(void)
{
    fresh_game();
    title_open(0);
    /* Locate non-background canvas pixels of "The Brimming Storm" (y in 40..84).
     * "WILDKIN" logo at top has scale 3 -> ends by y ~48; subtitle lies below it. */
    int sub_x0 = SCREEN_WIDTH, sub_y0 = SCREEN_HEIGHT, sub_x1 = -1, sub_y1 = -1;
    /* Find bottom of logo by scanning rows 0..64 for wide gap or start at y=48?
     * Even safer: scan text_draw bounds directly AND canvas pixels in subtitle band! */
    int sub_w = text_width("The Brimming Storm");
    int expected_sub_x0 = (SCREEN_WIDTH - sub_w) / 2;
    for (int y = 44; y < 88; y++) {
        int row_has_ink = 0;
        for (int x = expected_sub_x0 - 8; x < expected_sub_x0 + sub_w + 8; x++) {
            int c = canvas_px(x, y);
            if (c == INK_DARK || c == INK_SHADOW || c == INK_BLUE || c == INK_BLUE_SH || c == 12 || c == 14) {
                row_has_ink = 1;
                if (x < sub_x0) sub_x0 = x;
                if (x > sub_x1) sub_x1 = x;
                if (y < sub_y0) sub_y0 = y;
                if (y > sub_y1) sub_y1 = y;
            }
        }
        (void)row_has_ink;
    }

    int overlap = 0;
    for (int t = 0; t < 256; t++) {
        title.timer = t;
        oam_begin();
        title_draw_sprites();
        oam_end();
        int idx_a = find_oam_tile(OT_MON_A);
        int idx_b = find_oam_tile(OT_MON_B);
        if (idx_a >= 0) {
            int sx = oam_shadow[idx_a * 4 + 1] & 511;
            int sy = oam_shadow[idx_a * 4 + 0] & 255;
            if (sx >= 256) sx -= 512;
            if (sy >= 160) sy -= 256;
            int bx0, by0, bx1, by1;
            sprite_opaque_bbox(mon_front_gfx[SP_DRAKORA], sx, sy, &bx0, &by0, &bx1, &by1);
            if (bx0 <= sub_x1 && bx1 >= sub_x0 && by0 <= sub_y1 && by1 >= sub_y0) overlap++;
        }
        if (idx_b >= 0) {
            int sx = oam_shadow[idx_b * 4 + 1] & 511;
            int sy = oam_shadow[idx_b * 4 + 0] & 255;
            if (sx >= 256) sx -= 512;
            if (sy >= 160) sy -= 256;
            int bx0, by0, bx1, by1;
            sprite_opaque_bbox(mon_front_gfx[SP_FLARIX], sx, sy, &bx0, &by0, &bx1, &by1);
            if (bx0 <= sub_x1 && bx1 >= sub_x0 && by0 <= sub_y1 && by1 >= sub_y0) overlap++;
        }
    }
    CHECK(sub_x1 >= sub_x0 && overlap == 0,
          "title screen has zero bounding-box overlap between 'The Brimming Storm' and DRAKORA/FLARIX");
}

static void test_start_menu_border_clearance(void)
{
    fresh_game();
    give_starter();
    flag_set(FLAG_TWIN_CRYSTAL);
    bag[ITEM_TOWN_MAP] = 1;
    bag[ITEM_BIKE] = 1;
    field_enter_map(MAP_TOWN, 16, 16, DIR_DOWN);
    settle();

    start_cursor = 0;
    start_scroll = 0;
    start_menu_open();
    start_menu_build();
    int rows = start_count < START_ROWS ? start_count : START_ROWS;

    /* Check top/bottom WIN_STD border rows (y=0..4 and y=rows*16+10..rows*16+15) for arrow ink (10/11). */
    int border_hit = 0, cursor_hit = 0, arrow_visible_down = 0, arrow_visible_up = 0;
    for (int y = 0; y <= 4; y++)
        for (int x = 160; x < 240; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) border_hit++;
        }
    for (int y = rows * 16 + 10; y <= rows * 16 + 15; y++)
        for (int x = 160; x < 240; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) border_hit++;
        }
    for (int y = 0; y < (rows * 2 + 2) * 8; y++)
        for (int x = 160; x < 240; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) arrow_visible_down = 1;
        }
    /* Left WIN_STD frame border spans x=160..164; cursor '{' (INK_RED=8) needs >=2px padding (>=166). */
    for (int y = 6; y < 24; y++)
        for (int x = 160; x <= 165; x++) {
            int c = canvas_px(x, y);
            if (c == INK_RED || c == INK_RED_SH) cursor_hit++;
        }

    /* Scroll down so up arrow appears too. */
    start_cursor = start_count - 1;
    canvas_clear();
    start_menu_draw();
    for (int y = 0; y <= 4; y++)
        for (int x = 160; x < 240; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) border_hit++;
        }
    for (int y = 0; y < 32; y++)
        for (int x = 160; x < 240; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) arrow_visible_up = 1;
        }

    CHECK(arrow_visible_down && arrow_visible_up && border_hit == 0,
          "START menu scroll arrows stay clear of WIN_STD border pixels");
    CHECK(cursor_hit == 0,
          "START menu cursor '{' has >= 2px clearance from WIN_STD inner left border");
}

static void test_options_and_dex_arrows(void)
{
    fresh_game();
    give_starter();
    field_enter_map(MAP_TOWN, 16, 16, DIR_DOWN);
    settle();

    /* OPTIONS scrolled down shows '^' at x > 122 clear of "BOUT ANIMATIONS" / "KIN FOLLOWS YOU". */
    options_open();
    opt_cursor = OPT_ROWS - 1;
    opt_scroll = OPT_ROWS - OPT_VISIBLE;
    options_redraw();
    int opt_up_seen = 0, opt_up_bad = 0;
    for (int y = 26; y <= 38; y++)
        for (int x = 24; x < 150; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) {
                if (x <= 122) opt_up_bad++;
                else opt_up_seen++;
            }
        }
    opt_cursor = 0;
    opt_scroll = 0;
    options_redraw();
    int opt_dn_seen = 0, opt_dn_bad = 0;
    for (int y = 102; y <= 116; y++)
        for (int x = 24; x < 150; x++) {
            int c = canvas_px(x, y);
            if (c == INK_BLUE || c == INK_BLUE_SH) {
                if (x <= 122) opt_dn_bad++;
                else opt_dn_seen++;
            }
        }
    int w_bout = text_width("BOUT ANIMATIONS");
    int w_follow = text_width("KIN FOLLOWS YOU");
    CHECK(opt_up_seen > 0 && opt_dn_seen > 0 && opt_up_bad == 0 && opt_dn_bad == 0 &&
          24 + w_bout <= 122 && 24 + w_follow <= 122,
          "OPTIONS scroll arrows stay clear (x > 122) of row labels");

    /* Almanac (dex) scrolled list '^' stays at x > 224 clear of species names. */
    dex_open();
    if (dex_list_n > DEX_ROWS) {
        dex.scroll = 1;
        dex_list_redraw();
    }
    int dex_up_seen = 0, dex_up_bad = 0;
    for (int y = 26; y <= 42; y++)
        for (int x = 166; x < 240; x++) {
            int c = canvas_px(x, y);
            if (c == INK_RED || c == INK_RED_SH) {
                if (x <= 224) dex_up_bad++;
                else dex_up_seen++;
            }
        }
    CHECK(dex_up_seen > 0 && dex_up_bad == 0,
          "Almanac list scroll arrow '^' stays at x > 224 clear of species names");
}

static void test_integer_nearest_neighbor_scaling(void)
{
    /* Verify render_maps produces exact NxN nearest-neighbor pixel blocks at --scale 2. */
    int rc = system("mkdir -p build/scale_check && "
                    "python3 tools/render_maps.py build/scale_check --scale 2 00_maple_village >/dev/null 2>&1 && "
                    "python3 -c \""
                    "import struct, zlib, sys; "
                    "d = open('build/scale_check/00_maple_village.png','rb').read(); "
                    "assert d[:8] == b'\\x89PNG\\r\\n\\x1a\\n'; "
                    "pos = 8; idat = bytearray(); w = h = 0\n"
                    "while pos < len(d):\n"
                    "  ln = struct.unpack('>I', d[pos:pos+4])[0]; tp = d[pos+4:pos+8]; chunk = d[pos+8:pos+8+ln]; pos += 12 + ln\n"
                    "  if tp == b'IHDR': w, h = struct.unpack('>II', chunk[:8])\n"
                    "  elif tp == b'IDAT': idat.extend(chunk)\n"
                    "raw = zlib.decompress(bytes(idat)); stride = 1 + w * 3\n"
                    "assert w % 2 == 0 and h % 2 == 0 and w > 0\n"
                    "for y in range(0, h, 2):\n"
                    "  r0 = raw[y*stride+1 : y*stride+1+w*3]; r1 = raw[(y+1)*stride+1 : (y+1)*stride+1+w*3]\n"
                    "  assert r0 == r1, f'row mismatch at {y}'\n"
                    "  for x in range(0, w*3, 6):\n"
                    "    assert r0[x:x+3] == r0[x+3:x+6], f'col mismatch at {x},{y}'\n"
                    "\"");
    CHECK(rc == 0, "render_maps --scale 2 emits exact 2x2 nearest-neighbor integer blocks");
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    game_init();
    test_solo_battle_1to1();
    test_pair_battle_stability_and_hud();
    test_title_no_overlap();
    test_start_menu_border_clearance();
    test_options_and_dex_arrows();
    test_integer_nearest_neighbor_scaling();
    printf("pixel scaling: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
