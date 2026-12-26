/*
 * Title screen: the WILDKIN logo, DRAKORA circling in a storm-dark sky and
 * a blinking PRESS START; then CONTINUE (when a save exists) or NEW GAME.
 * A new game opens with a storybook: the Kinship told in a few pages,
 * each with one of the kin it mentions, before you wake up at home.
 */

static void debug_open(void);

static struct { int state, timer, has_save, page_species; } title;
static const char *const TITLE_CONTINUE[] = { "CONTINUE", "NEW GAME" };
static const char *const TITLE_NEW[] = { "NEW GAME" };

static void title_set_sky_pal(int flash)
{
    static const u16 SKY_PAL[16] = {
        RGB15(2, 3, 8),   RGB15(2, 3, 8),   RGB15(3, 5, 11),  RGB15(5, 8, 15),
        RGB15(4, 6, 12),  RGB15(7, 10, 17), RGB15(10, 14, 21),RGB15(16, 20, 27),
        RGB15(12, 16, 24),RGB15(8, 12, 19), RGB15(21, 25, 30),RGB15(2, 4, 9),
        0, 0, 0, 0,
    };
    static const u16 RIDGE_PAL[16] = {
        RGB15(2, 3, 8),   RGB15(6, 10, 17), RGB15(4, 6, 12),  RGB15(2, 3, 7),
        RGB15(9, 13, 21), RGB15(31, 25, 11),RGB15(22, 14, 5), RGB15(1, 2, 5),
        RGB15(3, 6, 10),  RGB15(3, 6, 13),  RGB15(8, 12, 20), RGB15(24, 18, 8),
        RGB15(5, 8, 14),  0, 0, 0,
    };
    if (!flash) {
        copy16(bg_palette, SKY_PAL, 16);
        copy16(bg_palette + 16, RIDGE_PAL, 16);
        bg_palette[0] = SKY_PAL[1];
        return;
    }
    const u16 bolt = RGB15(26, 29, 31);
    for (int i = 0; i < 16; i++) {
        bg_palette[i] = mix15_sh(SKY_PAL[i], bolt, flash, 4);
        bg_palette[16 + i] = mix15_sh(RIDGE_PAL[i], bolt, flash >> 1, 4);
    }
    bg_palette[0] = bg_palette[1];
}

static void title_build_storm_bg(void)
{
    title_set_sky_pal(0);
    u16 *map = VRAM_MAP(SB_FIELD_BOTTOM);
    for (int i = 0; i < 32 * 32; i++) map[i] = 0;

    /* Precompute 16 solid-color tiles (0..15) so flat tiles take O(1) with zero VRAM reads. */
    for (int c = 0; c < 16; c++)
        fill32(&VRAM_SCENE_TILES[c * 8], (u32)c * 0x11111111u, 8);
    int tile_count = 16;

    /* Precompute per-column curves once instead of per-pixel across 39,808 pixels. */
    u8 c1[256], c2[256], c3[256];
    for (int x = 0; x < 256; x++) {
        c1[x] = (u8)(20 + (tri_sin(x * 2) >> 3) + (tri_sin(x * 5 + 40) >> 4));
        c2[x] = (u8)(44 + (tri_sin(x * 3 + 90) >> 3) + (tri_sin(x * 6 + 15) >> 4));
        c3[x] = (u8)(64 + (tri_sin(x * 4 + 170) >> 4));
    }

    /* Rows 0..10 (256x88): seamless horizontal looping thunderclouds */
    for (int tr = 0; tr < 11; tr++) {
        int y0 = tr * 8;
        for (int tc = 0; tc < 32; tc++) {
            int x0 = tc * 8;
            u32 tbuf[8];
            u32 first = 0;
            int all_same = 1;
            for (int py = 0; py < 8; py++) {
                int y = y0 + py;
                int base_col = y < 26 ? 1 : y < 52 ? 2 : y < 72 ? 3 : 9;
                u32 row = 0;
                for (int px = 0; px < 8; px++) {
                    int x = x0 + px;
                    int col = base_col;
                    if (y < 22 && (((x * 37 + y * 53) & 127) == 5)) col = 8;
                    int k1 = c1[x], k2 = c2[x], k3 = c3[x];
                    if (y >= k1 && y <= k1 + 20) {
                        int d = y - k1;
                        col = d < 2 ? 7 : d < 6 ? 6 : d < 13 ? 5 : 4;
                    }
                    if (y >= k2 && y <= k2 + 22) {
                        int d = y - k2;
                        col = d < 2 ? 7 : d < 7 ? 6 : d < 15 ? 5 : 4;
                    }
                    if (y >= k3 && y <= k3 + 16) {
                        int d = y - k3;
                        col = d < 2 ? 10 : d < 6 ? 6 : 5;
                    }
                    row |= (u32)col << (px * 4);
                }
                tbuf[py] = row;
                if (py == 0) first = row;
                else if (row != first) all_same = 0;
            }
            if (all_same && first == (first & 0xFu) * 0x11111111u) {
                map[tr * 32 + tc] = (u16)(first & 0xFu);
            } else {
                int ti = tile_count < SCENE_TILE_MAX ? tile_count++ : 0;
                for (int py = 0; py < 8; py++) VRAM_SCENE_TILES[ti * 8 + py] = tbuf[py];
                map[tr * 32 + tc] = (u16)ti;
            }
        }
    }

    /* Precompute Stormstone Rise ridge & moorland heights once per column */
    u8 far_h[240], peak_h[240], moor_h[240];
    for (int x = 0; x < 240; x++) {
        int d1 = absi(x - 60), d2 = absi(x - 196);
        far_h[x] = (u8)(104 - (d1 < 42 ? (42 - d1) / 4 : 0) - (d2 < 48 ? (48 - d2) / 4 : 0));
        int p1 = absi(x - 178), p2 = absi(x - 36), p3 = absi(x - 102);
        peak_h[x] = (u8)(112 - (p1 < 52 ? (52 - p1) * 2 / 5 : 0)
                             - (p2 < 40 ? (40 - p2) / 3 : 0)
                             - (p3 < 30 ? (30 - p3) / 3 : 0));
        moor_h[x] = (u8)(138 + ((tri_sin(x * 3) + 64) >> 5));
    }

    /* Rows 11..19 (240x72): distant ridge, Stormstone Rise silhouette + beacon, mirror lake & moor */
    for (int tr = 11; tr < 20; tr++) {
        int y0 = tr * 8;
        for (int tc = 0; tc < 30; tc++) {
            int x0 = tc * 8;
            u32 tbuf[8];
            u32 first = 0;
            int all_same = 1;
            for (int py = 0; py < 8; py++) {
                int y = y0 + py;
                u32 row = 0;
                for (int px = 0; px < 8; px++) {
                    int x = x0 + px;
                    int col = 1; /* horizon twilight glow */
                    if (y >= far_h[x]) col = 2;
                    int pm = peak_h[x];
                    if (y >= pm) col = (y - pm < 2) ? 4 : 3;
                    /* Distant storm-watch beacon on center saddle crest (102, 101) clear of sprites */
                    int bx = x - 102, by = y - 101;
                    if ((unsigned)(bx + 3) <= 6u && (unsigned)(by + 3) <= 6u) {
                        int bd = bx * bx + by * by;
                        if (bd <= 2) col = 5;
                        else if (bd <= 9 && col != 1) col = 6;
                    }
                    if (y >= 118 && y < 138) {
                        col = ((y & 3) == 1 && (((x + y * 3) & 15) < 4)) ? 10 : 9;
                        int bdx = absi(x - 102);
                        if (y < 131 && bdx <= 2 && (((x * 5 + y * 7) & 7) == 0 || (bdx == 0 && (y == 120 || y == 123))))
                            col = (bdx == 0 && y <= 123) ? 11 : 12;
                    }
                    int my = moor_h[x];
                    if (y >= my) col = (y - my < 2 && ((x & 3) != 0)) ? 8 : 7;
                    row |= (u32)col << (px * 4);
                }
                tbuf[py] = row;
                if (py == 0) first = row;
                else if (row != first) all_same = 0;
            }
            if (all_same && first == (first & 0xFu) * 0x11111111u) {
                map[tr * 32 + tc] = (u16)((first & 0xFu) | (1 << 12));
            } else {
                int ti = tile_count < SCENE_TILE_MAX ? tile_count++ : 0;
                for (int py = 0; py < 8; py++) VRAM_SCENE_TILES[ti * 8 + py] = tbuf[py];
                map[tr * 32 + tc] = (u16)(ti | (1 << 12));
            }
        }
    }
}
static void title_update_lines(void)
{
    u32 *b0 = line_bg0[0];
    int c_hi = (title.timer >> 2) & 255;
    int c_lo = (title.timer >> 3) & 255;
    for (int y = 0; y < 64; y++) b0[y] = (u32)(c_hi & 0x1FF);
    for (int y = 64; y < 88; y++) b0[y] = (u32)(c_lo & 0x1FF);
    for (int y = 88; y < SCREEN_HEIGHT; y++) b0[y] = 0;
    for (int k = 1; k < LINE_COPIES; k++)
        for (int y = 0; y < SCREEN_HEIGHT; y++) b0[k * SCREEN_HEIGHT + y] = b0[y];
    b0[SCREEN_HEIGHT * LINE_COPIES] = b0[0];
    oam_line_bg0 = b0;
    oam_line_bg1 = 0;
    oam_line_win0h = 0;
}

/* Text scaled up by `s`, filled with `ink` and a drop shadow `sh`. */
static void title_big_text(int x, int y, const char *str, int s, int ink, int sh)
{
    for (int pass = 0; pass < 2; pass++) {
        int cx = x;
        for (const char *p = str; *p; p++) {
            int g = glyph_index(*p);
            for (int r = 0; r < FONT_HEIGHT; r++)
                for (int b = 0; b < 8; b++)
                    if (font_bits[g][r] & (0x80 >> b)) {
                        int off = pass ? 0 : s;
                        canvas_fill(cx + b * s + off, y + r * s + off, s, s, pass ? ink : sh);
                    }
            cx += font_width[g] * s;
        }
    }
}

static int title_text_width(const char *s, int scale)
{
    return text_width(s) * scale;
}

#define TITLE_OT_RAIN    (OT_FX + 26 * 4)
#define TITLE_OT_SPARKLE (OT_FX + 27 * 4)

static void title_draw(void)
{
    static const u32 RAIN_TILE[8] = {
        0x06000000u, 0x00600000u, 0x00050000u, 0x00005000u,
        0x00000400u, 0x00000040u, 0x00000003u, 0x00000000u,
    };
    dialog_clear();
    canvas_clear();
    canvas_set_banks(0, 0, CANVAS_COLS, CANVAS_ROWS, BANK_UI_BATTLE);
    title_build_storm_bg();
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG0CNT = BGCNT_CHARBLOCK(0) | BGCNT_SCREENBLOCK(SB_FIELD_BOTTOM) | BGCNT_PRIO(3);
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_OBJ | DCNT_OBJ_1D;
    const char *logo = "WILDKIN";
    title_big_text((SCREEN_WIDTH - title_text_width(logo, 3)) / 2, 6, logo, 3, 12, 9);
    const char *sub = "The Brimming Storm";
    text_draw_col((SCREEN_WIDTH - text_width(sub)) / 2, 46, sub, INK_DARK, INK_SHADOW);
    load_monster_gfx(0, SP_DRAKORA, 0);
    load_monster_gfx(1, SP_FLARIX, 0);
    copy32(VRAM_OBJ_TILES + TITLE_OT_RAIN * 8, RAIN_TILE, 8);
    copy32(VRAM_OBJ_TILES + TITLE_OT_SPARKLE * 8, fx_gfx[FX_SPARKLE], 4 * 8);
    build_fx_palette(OBANK_FX_A, RGB15(17, 23, 31), RGB15(28, 30, 31));
    build_fx_palette(OBANK_FX_B, RGB15(31, 24, 10), RGB15(31, 30, 22));
    title_update_lines();
}

static void title_open(int has_save)
{
    title.has_save = has_save;
    title.state = 0;
    title.timer = 0;
    set_brightness(0);
    game_mode = MODE_TITLE;
    title_draw();
    music_play(SONG_TITLE);
}

static void title_enter_field(void)
{
    choice.active = 0;
    oam_line_bg0 = 0;
    oam_line_bg1 = 0;
    oam_line_win0h = 0;
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    canvas_clear();
    set_brightness(0);
    game_mode = MODE_FIELD;
    field_setup_bg();
    field_load_tileset();
    field_update_camera();
    music_map_changed(cur_map);
}

/* ---------------- storybook ---------------- */

static const u8 STORY_KIN[] = {
    SP_DRAKORA, SP_MAGMAUL, SP_ZAPPET, SP_DANDELAMB, SP_WISPIRE, SP_AQUAPO, SP_FLARIX,
    SP_DRAKORA, SP_STORMHAWK, SP_DRAKORA,
};

static void story_page(int i)
{
    int sp = STORY_KIN[i % (int)sizeof(STORY_KIN)];
    title.page_species = sp;
    load_monster_gfx(0, sp, 0);
    sfx_play(SFX_PAGE);
    sfx_play_cry(sp, CRY_NORMAL);
}

static void story_done(int unused)
{
    (void)unused;
    title.state = 3;
    title.timer = 0;
}

static void story_begin(void)
{
    oam_line_bg0 = 0;
    oam_line_bg1 = 0;
    oam_line_win0h = 0;
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    set_brightness(0);
    dialog_clear();
    canvas_clear();
    canvas_fill(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 1);
    canvas_set_banks(0, 0, CANVAS_COLS, CANVAS_ROWS, BANK_UI_BATTLE);
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG1 | DCNT_OBJ | DCNT_OBJ_1D;
    bg_palette[0] = ui_pal_battle[1];
    dialog_style = WIN_BATTLE;
    title.state = 2;
    title.timer = 0;
    for (int i = 0; INTRO_PAGES[i]; i++) {
        dlg_call(story_page, i);
        dlg_say(INTRO_PAGES[i]);
    }
    dlg_call(story_done, 0);
}

static void title_update(void)
{
    title.timer++;
    if (title.state == 0 || title.state == 1) {
        title_update_lines();
        int lp = title.timer % 220;
        int flash = (lp >= 120 && lp <= 122) ? (lp == 120 ? 12 : 6) :
                    (lp >= 126 && lp <= 128) ? (lp == 126 ? 9 : 4) : 0;
        if (title.timer % 440 == 120) sfx_play(SFX_THUNDER_DIST);
        title_set_sky_pal(flash);
        set_brightness(flash >= 10 ? 2 : flash >= 6 ? 1 : 0);
    }
    if (title.state == 0) {
        int on = (title.timer >> 5) & 1;
        canvas_fill(56, 132, 128, 16, 0);
        if (on) {
            const char *ps = "PRESS START";
            text_draw_col((SCREEN_WIDTH - text_width(ps)) / 2, 135, ps, INK_DARK, INK_SHADOW);
        }
        if (key_hit(KEY_START) && key_down(KEY_SELECT)) {   /* developer tools */
            sfx_play(SFX_MENU_OPEN);
            oam_line_bg0 = 0;
            oam_line_bg1 = 0;
            oam_line_win0h = 0;
            set_brightness(0);
            debug_open();
            return;
        }
        if (key_hit(KEY_START) || key_hit(KEY_A)) {
            sfx_play(SFX_MENU_OPEN);
            canvas_fill(56, 132, 128, 16, 0);
            title.state = 1;
            if (title.has_save) choice_open(TITLE_CONTINUE, 2, 21, 19);
            else choice_open(TITLE_NEW, 1, 21, 19);
        }
        return;
    }
    if (title.state == 1) {
        int c = choice_update();
        if (c == -2) {
            choice_close();
            title.state = 0;
            return;
        }
        if (c < 0) return;
        choice_close();
        if (title.has_save && c == 0) {
            sfx_play(SFX_WARP);
            title_enter_field();
            follower_reset();
            return;
        }
        sfx_play(SFX_CHIME_DAWN);
        new_game();
        story_begin();
        return;
    }
    if (title.state == 2) {
        dialog_update();
        return;
    }
    /* storybook over: fade into the morning at home */
    if (title.timer <= 16) {
        set_brightness(-title.timer);
        return;
    }
    dialog_style = WIN_STD;
    flag_set(FLAG_INTRO);
    sfx_play(SFX_CHIME_DAWN);
    title_enter_field();
    set_brightness(0);
    dlg_say("...It's morning. Sunlight on the floorboards, and Gran humming downstairs. Today is your KINDLING!");
}

static void title_draw_sprites(void)
{
    if (title.state == 2) {
        int bob = tri_sin(title.timer * 2) / 24;
        spr_push(88, 24 + bob, OT_MON_A, SQ64, OBANK_MON_A, 0, 0);
        return;
    }
    if (title.state != 0) return; /* keep the menu box readable */
    int bob = tri_sin(title.timer * 2) / 24;
    spr_push(148, 64 + bob, OT_MON_A, SQ64, OBANK_MON_A, 1, 0);
    spr_push(24, 68 - bob / 2, OT_MON_B, SQ64, OBANK_MON_B, 1, 0);

    /* Storm rain streaks & drifting lantern/ember motes behind the title kin */
    int lp = title.timer % 220;
    if (lp >= 120 && lp <= 127 && (lp & 1)) {
        spr_push(210, 44, OT_FX + FX_BOLT * 4, SQ16, OBANK_FX_A, 2, 0);
        spr_push(206, 60, OT_FX + FX_BOLT * 4, SQ16, OBANK_FX_A, 2, 0);
    }
    for (int i = 0; i < 10; i++) {
        int rx = (i * 29 + 240 - ((title.timer * 2) % 240)) % 240;
        int ry = (i * 19 + title.timer * 3) % 152;
        spr_push(rx, ry, TITLE_OT_RAIN, SQ8, OBANK_FX_A, 2, 0);
    }
    for (int i = 0; i < 3; i++) {
        int mx = 16 + ((i * 73 + title.timer / 2) % 208);
        int my = 96 + (tri_sin(title.timer * 2 + i * 64) >> 3) - (i & 1) * 10;
        if (((title.timer >> 3) + i) & 1)
            spr_push(mx, my, TITLE_OT_SPARKLE, SQ16, OBANK_FX_B, 2, 0);
    }
}
