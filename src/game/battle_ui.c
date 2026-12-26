/*
 * Battle presentation: plays the event queue built by battle.c, draws the
 * HUD from display values (eased HP bars that change colour, a lighter
 * "lost HP" chunk that catches up, a jolt when the kin is hit), runs the
 * action/move menus, the lantern throw and send-out, dozing off, and the
 * lantern-light intro (a circle of light opening on a dark scene).
 *
 * Kin sprites are affine (double-size 64x64) so they can squash, stretch,
 * breathe and pop in. Per-scanline tables (HBlank DMA, re-armed in vblank
 * by oam_commit) wobble the scene, jolt the HUD bands and shape the intro
 * iris window.
 */

enum { PCTX_FIELD, PCTX_BATTLE_SWITCH, PCTX_BATTLE_FORCED, PCTX_ITEM_FIELD, PCTX_ITEM_BATTLE };
enum { BAGCTX_FIELD, BAGCTX_BATTLE };
#define BST_TARGET (BST_END + 1)

static void party_screen_open(int ctx, int item);
static void bag_screen_open(int ctx);
static void field_return(void);
static void evolve_start_next(void);
static void catch_name_begin(BEvent *e);        /* naming.c */
static int catch_name_update(BEvent *e);

enum {
    MODE_FIELD, MODE_START_MENU, MODE_PARTY, MODE_SUMMARY, MODE_BAG, MODE_DEX,
    MODE_SHOP, MODE_PC, MODE_BATTLE, MODE_EVOLVE, MODE_TITLE
};
static int game_mode;
static int dialog_on_field(void) { return game_mode == MODE_FIELD; }
static unsigned frame_count;
static int intro_field_oam_count;

#define HUD_ENEMY_CX 1
#define HUD_ENEMY_CY 1
#define HUD_ALLY_CX 16
#define HUD_ALLY_CY 8

/* BG palette banks used during a bout (the field reloads 0..7 afterwards). */
#define BANK_SCENE      0   /* 0..3 */
#define BANK_HUD_ENEMY  4
#define BANK_HUD_ALLY   5
#define BANK_LABELS     6

/* HUD palette entries: 8/9 HP fill (light, shade), 10/11 the lost-HP
 * chunk, 14 XP, 15 bar trough. */
#define HUDC_FILL   8
#define HUDC_FILL_S 9
#define HUDC_TRAIL  10
#define HUDC_TRAIL_S 11

#define INTRO_DARK  18   /* frames the field dissolves */
#define INTRO_OPEN  30   /* frames the lantern light takes to open */

static u8 battle_leveled;   /* party slots that gained a level this battle */

/* the current scene's palettes (tints are blended from these) */
static u16 scene_pal[4][16];
static int scene_tint_applied = -1;
static u16 scene_tint_color;

/*
 * Scanline tables, double-buffered. Each holds the 160 lines three times
 * over: the HBlank DMA runs on through the table until it is re-armed in
 * vblank, so if a slow frame misses a vblank the next frame still reads
 * the same values instead of whatever follows the table.
 */
#define LINE_COPIES 3
EWRAM_BSS static u32 line_bg0[2][SCREEN_HEIGHT * LINE_COPIES + 1];
EWRAM_BSS static u32 line_bg1[2][SCREEN_HEIGHT * LINE_COPIES + 1];
EWRAM_BSS static u16 line_win[2][SCREEN_HEIGHT * LINE_COPIES + 1];
static int line_buf;

/* OBJ bank 15 belongs to the field's emotes; borrowed for lantern light
 * during a bout and put back afterwards. */
static u16 saved_light_bank[16];

/* afterimage history of each battler (screen positions) */
static s16 trail_x[BATTLE_ACTORS][8], trail_y[BATTLE_ACTORS][8];
/* OBJ 858..1023 is outside the rune, portrait, monster and FX uploads. */
#define OT_PAIR_FOE 864
#define OT_PAIR_ALLY 928
#define OBANK_PAIR_FOE 0
#define OBANK_PAIR_ALLY 1
static BattlePairAction pair_choices[2];
static int pair_choice;
static int pair_target;
static int pair_actor(void) { return pair_choice * 2; }

static void pair_next_choice(void)
{
    if (!pair_choice) {
        pair_choice = 1;
        battle.cursor = 0;
        battle.state = BST_ACTION;
        battle.ui_dirty = 1;
    } else if (battle_take_double_turn(pair_choices)) {
        pair_choice = 0;
        battle.cursor = 0;
    } else {
        sfx_play(SFX_ERROR);
        battle.state = BST_ACTION;
        battle.ui_dirty = 1;
    }
}
static int trail_head;

/* ---------------- HUD ---------------- */

static int hud_cx(int side) { return side == SIDE_ENEMY ? HUD_ENEMY_CX : HUD_ALLY_CX; }
static int hud_cy(int side) { return side == SIDE_ENEMY ? HUD_ENEMY_CY : HUD_ALLY_CY; }
static int hud_bank(int side) { return side & 1 ? BANK_HUD_ENEMY : BANK_HUD_ALLY; }

static void hud_load_palettes(void)
{
    for (int s = 0; s < 2; s++) {
        u16 *p = bg_palette + hud_bank(s) * 16;
        copy16(p, ui_pal_hud, 16);
        p[HUDC_TRAIL] = RGB15(31, 27, 20);
        p[HUDC_TRAIL_S] = RGB15(29, 17, 12);
    }
    load_pal(bg_palette + BANK_LABELS * 16, bl_pal);
    bg_palette[BANK_LABELS * 16 + 1] = ui_pal_std[1]; /* labels sit on the page */
}

/* Vitality colour: lantern teal, easing through amber into crimson as HP
 * drops (the leaf glyph on the plaque shares it). */
static void hud_bar_colors(int side)
{
    static const u16 G[2] = { RGB15(9, 27, 23), RGB15(3, 17, 16) };
    static const u16 Y[2] = { RGB15(31, 22, 6), RGB15(23, 13, 2) };
    static const u16 R[2] = { RGB15(30, 7, 9), RGB15(18, 2, 6) };
    int max = battle.disp[side].max_hp;
    int f = max > 0 ? battle.disp[side].hp * 256 / max : 0;
    u16 *p = bg_palette + hud_bank(side) * 16;
    for (int k = 0; k < 2; k++) {
        u16 c;
        if (f >= 140) c = G[k];
        else if (f >= 64) c = mix15(Y[k], G[k], f - 64, 76);
        else c = mix15(R[k], Y[k], f, 64);
        p[HUDC_FILL + k] = c;
    }
}

static void hud_draw_bar(int side)
{
    if (battle.pair) {
        int cx = side >= 2 ? 15 : 0;
        int cy = (side & 1) ? 0 : 10;
        int max = battle.disp[side].max_hp, hp = battle.disp[side].hp;
        draw_hp_bar(cx * 8 + 34, cy * 8 + 19, 38, hp, max);
        canvas_set_banks(cx + 4, cy + 2, 5, 1, BANK_UI_HUD);
        char buf[20];
        buf[0] = 0;
        str_put_int(buf, hp);
        str_put(buf, "/");
        str_put_int(buf, max);
        canvas_fill(cx * 8 + 74, cy * 8 + 17, 39, FONT_SMALL_HEIGHT, 1);
        small_text_draw(cx * 8 + 113 - small_text_width(buf), cy * 8 + 17, buf);
        return;
    }
    int px = hud_cx(side) * 8, py = hud_cy(side) * 8;
    int x = px + (side == SIDE_ENEMY ? HUD_ENEMY_BAR_X : HUD_ALLY_BAR_X);
    int y = py + (side == SIDE_ENEMY ? HUD_ENEMY_BAR_Y : HUD_ALLY_BAR_Y);
    int w = 48, max = battle.disp[side].max_hp;
    int hp = battle.disp[side].hp, tr = battle.disp[side].trail;
    int fill = max > 0 ? (hp * w + max - 1) / max : 0;
    int tfill = max > 0 ? (tr * w + max - 1) / max : 0;
    if (hp <= 0) fill = 0;
    fill = clampi(fill, 0, w);
    tfill = clampi(tfill, fill, w);
    canvas_fill(x, y, w, 3, 15);
    if (tfill > fill) {
        canvas_fill(x + fill, y, tfill - fill, 1, HUDC_TRAIL_S);
        canvas_fill(x + fill, y + 1, tfill - fill, 2, HUDC_TRAIL);
    }
    if (fill) {
        canvas_fill(x, y, fill, 1, HUDC_FILL_S);
        canvas_fill(x, y + 1, fill, 2, HUDC_FILL);
    }
    bar_segments(x, y, w, 3);
    if (side == SIDE_ALLY) {
        char buf[16];
        canvas_fill(px + HUD_ALLY_HPNUM_X - 40, py + HUD_ALLY_HPNUM_Y, 40, FONT_SMALL_HEIGHT, 1);
        buf[0] = 0;
        str_put_int(buf, hp);
        str_put(buf, "/");
        str_put_int(buf, max);
        small_text_draw(px + HUD_ALLY_HPNUM_X - small_text_width(buf), py + HUD_ALLY_HPNUM_Y, buf);
    }
    hud_bar_colors(side);
}

static int hud_shown(int side)
{
    return battle.disp[side].visible && !battle.disp[side].inlantern && !battle.disp[side].fade &&
           !battle.disp[side].shrink;
}

static void hud_draw(int side)
{
    if (battle.pair) {
        int cx = side >= 2 ? 15 : 0;
        int cy = (side & 1) ? 0 : 10;
        int rows = 4;
        canvas_clear_cells(cx, cy, 15, rows);
        if (!battle.disp[side].visible) return;
        canvas_window(cx, cy, 15, rows, WIN_BATTLE);
        char level[12];
        str_copy(level, "Lv");
        str_put_int(level, battle.disp[side].level);
        text_draw_fit(cx * 8 + 7, cy * 8 + 5, battle.disp[side].name, 76);
        small_text_draw(cx * 8 + 113 - small_text_width(level), cy * 8 + 8, level);
        if (battle.disp[side].status) draw_status_badge(cx + 1, cy + 2, battle.disp[side].status);
        hud_draw_bar(side);
        return;
    }
    int cx = hud_cx(side), cy = hud_cy(side);
    int th = side == SIDE_ENEMY ? 4 : 5;
    canvas_clear_cells(cx, cy, 13, th);
    canvas_set_banks(cx, cy, 13, th, hud_bank(side));
    if (!hud_shown(side)) return;
    const u32 *art = side == SIDE_ENEMY ? hud_enemy_gfx : hud_ally_gfx;
    canvas_image(cx, cy, 13, th, art, 0, hud_bank(side));
    int px = cx * 8, py = cy * 8;
    char buf[24];
    int nx = side == SIDE_ENEMY ? HUD_ENEMY_NAME_X : HUD_ALLY_NAME_X;
    int ny = side == SIDE_ENEMY ? HUD_ENEMY_NAME_Y : HUD_ALLY_NAME_Y;
    text_draw(px + nx, py + ny, battle.disp[side].name);
    str_copy(buf, "Lv");
    str_put_int(buf, battle.disp[side].level);
    small_text_draw(px + (side == SIDE_ENEMY ? HUD_ENEMY_LV_X : HUD_ALLY_LV_X),
                    py + (side == SIDE_ENEMY ? HUD_ENEMY_LV_Y : HUD_ALLY_LV_Y), buf);
    hud_draw_bar(side);
    int st = battle.disp[side].status;
    if (st != STATUS_NONE)
        draw_status_badge(cx + (side == SIDE_ENEMY ? HUD_ENEMY_STATUS_X : HUD_ALLY_STATUS_X) / 8,
                          cy + (side == SIDE_ENEMY ? HUD_ENEMY_STATUS_Y : HUD_ALLY_STATUS_Y) / 8, st);
    if (side == SIDE_ALLY) {
        int lv = battle.disp[side].level;
        u32 lo = xp_for_level(lv), hi = xp_for_level(lv + 1);
        u32 cur = battle.disp_xp < lo ? lo : battle.disp_xp;
        draw_xp_bar(px + HUD_ALLY_EXP_X, py + HUD_ALLY_EXP_Y, 64,
                    lv >= MAX_LEVEL ? 0 : (int)(cur - lo), (int)(hi - lo));
    }
}

static void disp_sync(int side)
{
    Monster *m = side_mon(side);
    battle.disp[side].species = m->species;
    str_copy(battle.disp[side].name, kin_name(m));
    battle.disp[side].level = m->level;
    battle.disp[side].hp = m->hp;
    battle.disp[side].trail = m->hp;
    battle.disp[side].trail_hold = 0;
    battle.disp[side].max_hp = m->max_hp;
    battle.disp[side].status = m->status;
    battle.disp[side].lustrous = (m->flags & MF_LUSTROUS) != 0;
    mon_palette_get(battle.disp[side].pal, m->species, battle.disp[side].lustrous);
    if (side == SIDE_ALLY || (battle.pair && side == SIDE_ALLY_2 && party[battle.ally].hp == 0))
        battle.disp_xp = m->xp;
    if (side == SIDE_ENEMY) battle.disp[side].caught = battle.kind == BK_WILD && dex_caught[m->species];
    battle.hud_dirty |= 1 << side;
}

static void battle_load_mon_gfx(int side)
{
    Monster *m = side_mon(side);
    if (side >= 2) {
        int tile = side == SIDE_ENEMY_2 ? OT_PAIR_FOE : OT_PAIR_ALLY;
        int bank = side == SIDE_ENEMY_2 ? OBANK_PAIR_FOE : OBANK_PAIR_ALLY;
        copy32(VRAM_OBJ_TILES + tile * 8,
               side == SIDE_ENEMY_2 ? mon_front_gfx[m->species] : mon_back_gfx[m->species], 64 * 8);
        load_mon_pal(bank, m->species, (m->flags & MF_LUSTROUS) != 0);
        return;
    }
    if (side == SIDE_ALLY) load_monster_gfx_ex(1, m->species, 1, (m->flags & MF_LUSTROUS) != 0);
    else load_monster_gfx_ex(0, m->species, 0, (m->flags & MF_LUSTROUS) != 0);
}

/* ---------------- bottom boxes ---------------- */

/* The command page: a narrow parchment card on the right, one command per
 * row (cursor index 0 fight, 1 bag, 2 team, 3 run). */
static const char *const ACTION_LABELS[4] = { "MOVES", "PACK", "KIN", "FLEE" };
#define CMD_CX     21
#define CMD_CY     13
#define CMD_Y0     107   /* first row's glyph top */
#define CMD_PITCH  12

/* Row 13 on the right: the move-effect tab, or the top of the command page. */
static void clear_tab(void)
{
    if (battle.pair) return; /* row 13 belongs to the second ally HUD */
    canvas_clear_cells(CMD_CX, 13, CANVAS_COLS - CMD_CX, 1);
}

static void draw_action_box(void)
{
    char buf[48];
    clear_tab();
    canvas_window(0, 14, CMD_CX, 6, WIN_BATTLE);
    str_copy(buf, kin_name(side_mon(battle.pair ? pair_choice * 2 : SIDE_ALLY)));
    str_put(buf, battle.pair ? " chooses\na move." : " awaits\nyour call.");
    text_draw_col(16, 120, buf, INK_DARK, INK_SHADOW);
    int command_row = battle.pair ? 14 : CMD_CY;
    canvas_window(CMD_CX, command_row, CANVAS_COLS - CMD_CX, 20 - command_row, WIN_MENU);
    for (int i = 0; i < 4; i++) {
        int x = CMD_CX * 8 + 16, y = battle.pair ? 115 + i * 10 : CMD_Y0 + i * CMD_PITCH;
        if (i == battle.cursor) {
            if (battle.pair) canvas_glow(CMD_CX * 8 + 4, y + 1, (CANVAS_COLS - CMD_CX) * 8 - 8, 10);
            else canvas_glow(CMD_CX * 8 + 3, y, (CANVAS_COLS - CMD_CX) * 8 - 6, CMD_PITCH);
            text_draw(x - 9, y, "{");
        }
        if (i == 3 && battle_run_chance() == 0 && (battle.kind == BK_TRAINER || battle.no_run))
            text_draw_col(x, y, ACTION_LABELS[i], INK_SHADOW, INK_SHADOW);   /* no fleeing here */
        else
            text_draw(x, y, ACTION_LABELS[i]);
    }
    /* on FLEE in a wild bout: the escape odds when they are not certain */
    int pct = battle.kind == BK_WILD && battle.cursor == 3 ? battle_run_chance() : 100;
    if (pct > 0 && pct < 100) {
        char odds[16];
        str_copy(odds, "Escape ");
        str_put_int(odds, pct);
        str_put(odds, "%");
        text_draw_col(CMD_CX * 8 - 12 - text_width(odds), 120 + LINE_H, odds, INK_BLUE, INK_BLUE_SH);
    }
}

/* Which effectiveness tab a move shows against the current foe (-1 none). */
static int move_tab(int move)
{
    if (battle.pair) return -1; /* the chosen foe is selected on the following screen */
    const Move *mv = &MOVES[move];
    int eff = type_effectiveness(mv->type, side_mon(SIDE_ENEMY)->species);
    if (mv->cat == CAT_STATUS) {
        if ((mv->effect == EF_STATUS || mv->effect == EF_FOE_STAT || mv->effect == EF_FOE_STATS ||
             mv->effect == EF_SIPHON_STAT || (mv->effect == EF_DISPEL && mv->param == 0)) && eff == 0)
            return BL_NONE;
        return -1;
    }
    if (eff == 0) return BL_NONE;
    if (eff > 100) return BL_WEAK;
    if (eff < 100) return BL_RESIST;
    return -1;
}

static void draw_move_box(void)
{
    Monster *m = side_mon(battle.pair ? pair_choice * 2 : SIDE_ALLY);
    canvas_window(0, 14, 22, 6, WIN_STD);
    canvas_window(22, 14, 8, 6, WIN_STD);
    for (int i = 0; i < MAX_MOVES; i++) {
        int x = 18 + (i & 1) * 78, y = 120 + (i >> 1) * LINE_H;
        if (i == battle.move_cursor) {
            canvas_glow(x - 11, y - 1, 78, 14);
            text_draw(x - 10, y, "{");
        }
        text_draw_fit(x, y, m->moves[i] == MOVE_NONE ? "-" : MOVES[m->moves[i]].name, 70);
    }
    clear_tab();
    int mv = m->moves[battle.move_cursor];
    if (mv == MOVE_NONE) return;
    char buf[16];
    canvas_image(23, 15, 2, 1, bl_uses_gfx, 1, BANK_LABELS);
    buf[0] = 0;
    str_put_int(buf, m->pp[battle.move_cursor]);
    str_put(buf, "/");
    str_put_int(buf, MOVES[mv].pp);
    small_text_draw(230 - small_text_width(buf), 121, buf);
    draw_type_badge(24, 17, MOVES[mv].type);
    int tab = move_tab(mv);
    if (tab >= 0) canvas_image(22, 13, 8, 1, bl_tab_gfx[tab], 0, BANK_LABELS);
}

static void battle_redraw_ui(void)
{
    if (battle.state == BST_ACTION) draw_action_box();
    else if (battle.state == BST_MOVES) draw_move_box();
    else if (battle.pair && battle.state == BST_TARGET) {
        canvas_window(0, 14, CANVAS_COLS, 6, WIN_BATTLE);
        text_draw(12, 120, "Choose a foe: LEFT / RIGHT");
        text_draw(12, 136, pair_target == SIDE_ENEMY ? "{ First warden" : "{ Second warden");
    }
}

/* ---------------- lantern throw ---------------- */

#define LANTERN_ARC   22
#define LANTERN_OPEN  18
#define LANTERN_DROP  12
#define LANTERN_WOBBLE 32

static void lantern_update(BEvent *e)
{
    int t = battle.ev_timer, shakes = e->a;
    int ex = ENEMY_X + 32, ey = ENEMY_Y + 52;
    int top = ey - 36;
    battle.lantern_visible = 1;
    battle.lantern_frame = 0;
    battle.lantern_glow = 0;
    if (t == 1) sfx_play(SFX_THROW);
    if (t < LANTERN_ARC) {                               /* arc from the player's side */
        int k = t * 256 / LANTERN_ARC;
        battle.lantern_x = 24 + (ex - 24) * k / 256;
        battle.lantern_y = 104 + (top - 104) * k / 256 - soft_sin(k / 2) * 48 / 64;
        battle.lantern_frame = (t >> 2) & 1 ? 1 : 2;
        return;
    }
    t -= LANTERN_ARC;
    if (t < LANTERN_OPEN) {                              /* opens; the kin mode-matches in */
        battle.lantern_x = ex;
        battle.lantern_y = top;
        battle.lantern_frame = 3;
        battle.lantern_glow = 16 - t;
        if (t == 0) {
            sfx_play(SFX_SEND_OUT);
            part_add(PK_BIG_GROW, ex, top, 0, 0, FXB_GLOW, OBANK_LIGHT, 14, 0);
            part_add(PK_RING_GROW, ex, top, 0, 0, FX_RING, OBANK_LIGHT, 10, 0);
        }
        feel.flash[SIDE_ENEMY] = 6;
        battle.disp[SIDE_ENEMY].shrink = (t + 1) * 256 / LANTERN_OPEN;
        if (t == 0) battle.hud_dirty |= 1 << SIDE_ENEMY;
        if (t == LANTERN_OPEN - 1) {
            battle.disp[SIDE_ENEMY].visible = 0;
            battle.disp[SIDE_ENEMY].shrink = 0;
        }
        return;
    }
    t -= LANTERN_OPEN;
    if (t < LANTERN_DROP) {                              /* closes and drops to the ground */
        battle.lantern_x = ex;
        battle.lantern_y = top + (ey - top) * ease_in(t, LANTERN_DROP) / 256;
        if (t == LANTERN_DROP - 1) sfx_play(SFX_CATCH_BOUNCE);
        return;
    }
    t -= LANTERN_DROP;
    battle.lantern_x = ex;
    battle.lantern_y = ey;
    int shown = shakes >= 4 ? 3 : shakes;
    int shake_i = t / LANTERN_WOBBLE, phase = t % LANTERN_WOBBLE;
    if (shake_i < shown) {
        if (phase == 8) sfx_play(SFX_WOBBLE);
        battle.lantern_frame = phase < 8 ? 0 : phase < 14 ? 1 : phase < 20 ? 2 : 0;
        battle.lantern_glow = phase >= 8 && phase < 20 ? 4 : 0;
        return;
    }
    int after = t - shown * LANTERN_WOBBLE;
    if (shakes >= 4) {                                   /* it settles: sparkles */
        battle.lantern_frame = 0;
        battle.lantern_glow = after < 30 ? 6 - after / 5 : 0;
        if (after == 0) {
            sfx_play(SFX_CATCH_CLICK);
            build_fx_palette(OBANK_FX_HIT, RGB15(31, 30, 18), RGB15(31, 22, 6));
            spark_burst(ex, ey - 6, 6, 26, FX_STAR, OBANK_FX_HIT);
        }
        if (after == 10) sfx_play(SFX_BEFRIEND);
    } else {                                             /* it breaks free */
        battle.lantern_frame = 3;
        if (after == 0) {
            sfx_play(SFX_BREAK_FREE);
            sfx_play_cry(battle.disp[SIDE_ENEMY].species, CRY_FIERCE);
            part_add(PK_BIG_GROW, ex, ey - 8, 0, 0, FXB_GLOW, OBANK_LIGHT, 12, 0);
            part_add(PK_RING_GROW, ex, ey - 8, 0, 0, FX_RING, OBANK_LIGHT, 10, 0);
            battle.disp[SIDE_ENEMY].visible = 1;
            battle.disp[SIDE_ENEMY].pop = 1;
            battle.hud_dirty |= 1 << SIDE_ENEMY;
        }
        if (after > 8) battle.lantern_visible = 0;
    }
}

static int lantern_done(const BEvent *e)
{
    int shown = e->a >= 4 ? 3 : e->a;
    return battle.ev_timer >= LANTERN_ARC + LANTERN_OPEN + LANTERN_DROP + shown * LANTERN_WOBBLE + 34;
}

/* ---------------- the Hall Master's banner ---------------- */

/*
 * A band across the middle of the screen with the master's title, wiped in
 * from the left by WIN0 (per-scanline, like the intro iris), held, then
 * wiped out to the right. Sparkles ride the wipe's edge.
 */
#define BANNER_ROW   6
#define BANNER_ROWS  3
#define BANNER_Y0    (BANNER_ROW * 8)
#define BANNER_Y1    ((BANNER_ROW + BANNER_ROWS) * 8)
#define BANNER_IN    14
#define BANNER_HOLD  74
#define BANNER_OUT   14

static int banner_on, banner_l, banner_r;

static void banner_begin(const char *title)
{
    canvas_window(0, BANNER_ROW, CANVAS_COLS, BANNER_ROWS, WIN_BATTLE);
    text_draw_col(120 - text_width(title) / 2, BANNER_Y0 + 6, title, INK_RED, INK_RED_SH);
    banner_on = 1;
    banner_l = banner_r = 0;
    REG_WIN0V = SCREEN_HEIGHT;
    REG_WININ = 0x003F;           /* inside: everything */
    REG_WINOUT = 0x003D;          /* outside: all but the canvas (BG1) */
    REG_DISPCNT = (u16)(REG_DISPCNT | DCNT_WIN0);
    sfx_play(SFX_BANNER);
    feel.bright = 3;
}

static void banner_end(void)
{
    banner_on = 0;
    oam_line_win0h = 0;
    REG_DISPCNT = (u16)(REG_DISPCNT & ~DCNT_WIN0);
    canvas_clear_cells(0, BANNER_ROW, CANVAS_COLS, BANNER_ROWS);
}

/* Returns 1 when the banner is gone. */
static int banner_update(int t)
{
    if (t < BANNER_IN) {
        banner_l = 0;
        banner_r = 240 * ease_out(t + 1, BANNER_IN) / 256;
    } else if (t < BANNER_IN + BANNER_HOLD) {
        banner_l = 0;
        banner_r = 240;
    } else if (t < BANNER_IN + BANNER_HOLD + BANNER_OUT) {
        banner_l = 240 * ease_in(t - BANNER_IN - BANNER_HOLD + 1, BANNER_OUT) / 256;
        banner_r = 240;
    } else {
        banner_end();
        return 1;
    }
    return 0;
}

/* Sparkles along the wipe's moving edge (drawn with the other sprites). */
static void banner_draw(void)
{
    if (!banner_on) return;
    int edge = banner_r < 240 ? banner_r : banner_l > 0 ? banner_l : -1;
    for (int k = 0; k < 4; k++) {
        int y = BANNER_Y0 - 4 + ((k * 11 + (int)frame_count * 3) % (BANNER_Y1 - BANNER_Y0 + 8));
        if (edge >= 0) fx_spr_aff(edge + ((k & 1) ? 3 : -3), y, FX_SPARKLE, OBANK_LIGHT, 192 + k * 24, k * 40);
    }
    if (edge < 0 && (frame_count & 7) < 4)          /* held: two twinkles at the ends */
        for (int k = 0; k < 2; k++)
            fx_spr_aff(k ? 228 : 12, BANNER_Y0 + 12, FX_SPARKLE, OBANK_LIGHT, 256, (int)frame_count * 6);
}

/* ---------------- the warden's team row ---------------- */

/* A lantern per warden kin under the foe's HUD: lit = ready, dark = dozing. */
static int disp_foe_idx;   /* the warden kin the screen shows (set as it is sent out) */

static void team_row_draw(void)
{
    if (battle.pair || battle.kind != BK_TRAINER || battle.team_count < 1) return;
    if (!battle.disp[SIDE_ENEMY].visible && battle.state != BST_EVENTS) return;
    int j = battle.disp[SIDE_ENEMY].jolt;
    int jx = j ? ((j & 2) ? 1 : -1) * (j + 2) / 4 : 0;
    int jy = j > 5 ? ((j & 1) ? 1 : 0) : 0;
    int x0 = HUD_ENEMY_CX * 8 + 100 - battle.team_count * 8 + jx;
    int y = HUD_ENEMY_CY * 8 + 22 + jy;
    for (int i = 0; i < battle.team_count; i++) {
        int awake = battle.team[i].hp > 0;
        /* the one on screen goes dark when its bar empties, not before */
        if (i == disp_foe_idx && battle.disp[SIDE_ENEMY].visible) awake = battle.disp[SIDE_ENEMY].hp > 0;
        spr_push(x0 + i * 8, y, OT_LANTERN_MINI + (awake ? 0 : 1), SQ8, OBANK_CAPSULE, 0, 0);
    }
}

/* ---------------- event playback ---------------- */

static void bev_pop(void)
{
    for (int i = 1; i < battle.ev_count; i++) battle.ev[i - 1] = battle.ev[i];
    battle.ev_count--;
    battle.ev_started = 0;
    battle.ev_timer = 0;
}

static void xp_level_up(int slot, int remaining)
{
    Monster *m = &party[slot];
    char msg[BEV_TEXT];
    monster_level_up(m);
    battle_leveled |= (u8)(1u << slot);
    int off = 0;
    str_copy(msg, kin_name(m));
    str_put(msg, " reached Lv. ");
    str_put_int(msg, m->level);
    str_put(msg, "!");
    if (slot == battle.ally || (battle.pair && slot == battle.ally2))
        bev_insert_next(EV_SYNC, slot == battle.ally ? SIDE_ALLY : SIDE_ALLY_2, 0, 0, off++);
    bev_insert_next(EV_SFX, 0, SFX_LEVEL_UP, 0, off++);
    BEvent *t = bev_insert_next(EV_TEXT, 0, MSGM_WAIT, 0, off++);
    str_copy(t->text, msg);
    int xp_side = battle.pair && slot == battle.ally2 ? SIDE_ALLY_2 : SIDE_ALLY;
    u16 moves[4];
    int n = learnset_at(m->species, m->level, moves);
    for (int i = 0; i < n; i++) bev_insert_next(EV_LEARN, xp_side, slot, moves[i], off++);
    if (remaining > 0) bev_insert_next(EV_XP, xp_side, slot, remaining, off++);
}

/* Pop-in scale of a kin being sent out (8.8): 0 -> 1.12 -> 1.0. */
static int pop_scale(int t)
{
    if (t < 10) return 270 * ease_out(t + 1, 11) / 256 + 16;
    if (t < 18) return 286 - (t - 10) * 30 / 8;
    return 256;
}
#define POP_LEN 18

#define SEND_OUT_LEN 32
#define SEND_OUT_OPEN 12

/* Returns 1 when the event is finished. */
static int bev_run(BEvent *e)
{
    int side = e->side;
    if (!battle.ev_started) {
        battle.ev_started = 1;
        battle.ev_timer = 0;
        switch (e->type) {
        case EV_TEXT:
            battle.impacted = 0;
            msg_start(e->text, WIN_BATTLE, e->a);
            if (battle.ev_count > 1 && battle.ev[1].type == EV_ANIM) msg.hold = opt.battle_speed ? 4 : 8;
            else msg.hold = opt.battle_speed ? 15 : 30;
            break;
        case EV_BANNER:
            banner_begin(e->text);
            break;
        case EV_LEGEND:
            anim_start_legend(side);
            break;
        case EV_CUE:
            battle_cue(e->a);
            return 1;
        case EV_PORTRAIT:
            portrait_act(side, e->a, e->b);
            break;
        case EV_NAME:
            catch_name_begin(e);
            break;
        case EV_ANIM:
            anim_start_target(e->a, side, e->target, e->b);
            break;
        case EV_HIT:
            if (battle.impacted == side + 1) {   /* the animation already landed it */
                battle.impacted = 0;
                return 1;
            }
            anim_start_react(side, e->a);
            break;
        case EV_STAT:
            anim_start_stat(side, e->a > 0);
            break;
        case EV_STATUS:
            battle.disp[side].status = e->a;
            battle.hud_dirty |= 1 << side;
            anim_start_status(side, e->a, e->b);
            break;
        case EV_TRAIT:
            anim_start_trait(side);
            break;
        case EV_HP: {
            int from = battle.disp[side].hp, to = e->a;
            int max = battle.disp[side].max_hp > 0 ? battle.disp[side].max_hp : 1;
            battle.disp[side].hp_from = from;
            battle.disp[side].hp_t = 0;
            battle.disp[side].hp_dur = 10 + absi(to - from) * 34 / max;
            if (to < from) {
                battle.disp[side].jolt = 10;
                if (battle.disp[side].trail < from) battle.disp[side].trail = from;
                battle.disp[side].trail_hold = battle.disp[side].hp_dur + 12;
            } else {
                sfx_play(SFX_SPARKLE);
            }
            break;
        }
        case EV_SEND_OUT:
            if (side == SIDE_ALLY) battle.ally = e->a;
            else if (side == SIDE_ALLY_2) battle.ally2 = e->a;
            else if (side == SIDE_ENEMY_2) battle.team_idx2 = e->a;
            else battle.team_idx = disp_foe_idx = e->a;
            battle_load_mon_gfx(side);
            if (side & 1) dex_seen[side_mon(side)->species] = 1;
            disp_sync(side);
            battle.disp[side].visible = 1;
            battle.disp[side].fade = 0;
            battle.disp[side].drop = 0;
            battle.disp[side].slide = 0;
            battle.disp[side].pop = 0;
            battle.disp[side].shrink = 0;
            battle.disp[side].inlantern = !e->b;   /* b: already in view (wild intro) */
            battle.hud_dirty |= 1 << side;
            if (e->b) {
                anim_begin(ANIM_TRAIT, side);        /* a brimming shimmer */
                anim.dur = 24;
                anim.tint_color = TYPE_TINT[SPECIES[battle.disp[side].species].type1];
                build_fx_palette(OBANK_FX_A, anim.tint_color, RGB15(31, 31, 31));
                sfx_play_cry(battle.disp[side].species, CRY_FIERCE);
                if (battle.disp[side].lustrous) {    /* a rare hue: it sparkles */
                    build_fx_palette(OBANK_FX_HIT, RGB15(31, 31, 20), RGB15(20, 31, 31));
                    spark_burst(side_cx(side), side_cy(side), 8, 28, FX_SPARKLE, OBANK_FX_HIT);
                    sfx_play(SFX_SPARKLE);
                }
            }
            break;
        case EV_LANTERN:
            battle.lantern_kind = clampi(e->b, 0, LK_COUNT - 1);
            break;
        case EV_FAINT:
            sfx_play(SFX_DOZE);
            sfx_play_cry(battle.disp[side].species, CRY_FAINT);
            feel.flash[side] = 8;
            squash(side, 236, 280);
            break;
        case EV_FLEE:
            sfx_play(SFX_RUN);
            break;
        case EV_WITHDRAW:
            sfx_play(SFX_THROW);
            break;
        case EV_SFX:
            sfx_play(e->a);
            return 1;
        case EV_SYNC:
            disp_sync(side);
            return 1;
        case EV_MONEY:
            money = clampi(money + e->a, 0, 9999999);
            sfx_play(SFX_BUY);
            return 1;
        case EV_END:
            battle.result = e->a;
            battle.state = BST_END;
            battle.timer = 0;
            return 1;
        case EV_LEARN: {
            Monster *m = &party[e->a];
            if (monster_knows(m, e->b)) return 1;
            if (monster_add_move(m, e->b)) {
                sfx_play(SFX_SPARKLE);
                BEvent *t = bev_insert_next(EV_TEXT, 0, MSGM_WAIT, 0, 0);
                str_copy(t->text, kin_name(m));
                str_put(t->text, " learned ");
                str_put(t->text, MOVES[e->b].name);
                str_put(t->text, "!");
                return 1;
            }
            learn_begin(e->a, e->b);
            break;
        }
        case EV_XP:
            if (e->a != battle.ally && (!battle.pair || e->a != battle.ally2)) {
                /* the rest of the team levels instantly */
                Monster *m = &party[e->a];
                u32 target = m->xp + (u32)e->b;
                if (m->level < MAX_LEVEL && target >= xp_for_level(m->level + 1)) {
                    int rem = (int)(target - xp_for_level(m->level + 1));
                    m->xp = xp_for_level(m->level + 1);
                    xp_level_up(e->a, rem);
                } else {
                    m->xp = target;
                }
                return 1;
            }
            break;
        default:
            break;
        }
    }
    battle.ev_timer++;
    int t = battle.ev_timer;
    switch (e->type) {
    case EV_TEXT:
        msg_update();
        return msg.state == MSG_DONE;
    case EV_ANIM:
    case EV_STAT:
    case EV_STATUS:
    case EV_TRAIT:
    case EV_HIT:
    case EV_LEGEND:
        return !anim_busy();
    case EV_BANNER:
        return banner_update(t);
    case EV_PORTRAIT:
        return portrait_ready(side, e->a);
    case EV_HP: {
        int *hp = &battle.disp[side].hp;
        battle.disp[side].hp_t++;
        int k = ease_out(battle.disp[side].hp_t, battle.disp[side].hp_dur);
        int v = battle.disp[side].hp_from + (e->a - battle.disp[side].hp_from) * k / 256;
        if (v != *hp) {
            *hp = v;
            battle.hud_dirty |= 16 << side;
        }
        if (battle.disp[side].hp_t >= battle.disp[side].hp_dur) {
            *hp = e->a;
            if (e->a > battle.disp[side].trail) battle.disp[side].trail = e->a;
            battle.hud_dirty |= 16 << side;
            return 1;
        }
        return 0;
    }
    case EV_FAINT:
        if (t < 8) return 0;
        battle.disp[side].fade = clampi((t - 8) * 16 / 22, 1, 16);
        battle.disp[side].drop = (t - 8) * (t - 8) / 20;
        if (t == 8) battle.hud_dirty |= 1 << side;
        if (t >= 30) {
            battle.disp[side].visible = 0;
            battle.disp[side].drop = 0;
            battle.disp[side].fade = 0;
            battle.hud_dirty |= 1 << side;
            return 1;
        }
        return 0;
    case EV_SEND_OUT: {
        if (e->b) return t >= 24;                       /* wild: already there */
        /* the lantern arcs in, opens with a burst of light, the kin pops out */
        int from_x = !(side & 1) ? -8 : 248, from_y = !(side & 1) ? 120 : 20;
        /* thrown by a keeper/the player on screen: from the raised hand */
        static int hand_x, hand_y, from_hand;
        if (t == 1) from_hand = side < 2 && portrait_hand(side, &hand_x, &hand_y);
        if (from_hand) {
            from_x = hand_x;
            from_y = hand_y;
        }
        int cx = side_cx(side), cy = side_cy(side) - 12;
        if (t < SEND_OUT_OPEN) {
            int k = t * 256 / SEND_OUT_OPEN;
            battle.lantern_visible = 1;
            battle.lantern_kind = 0;
            battle.lantern_x = from_x + (cx - from_x) * k / 256;
            battle.lantern_y = from_y + (cy - from_y) * k / 256 - soft_sin(k / 2) * 30 / 64;
            battle.lantern_frame = (t >> 2) & 1 ? 1 : 2;
            battle.lantern_glow = 0;
            if (t == 1) sfx_play(SFX_THROW);
            return 0;
        }
        int it = t - SEND_OUT_OPEN;
        battle.lantern_x = cx;
        battle.lantern_y = cy;
        battle.lantern_frame = 3;
        battle.lantern_glow = 16 - it;
        battle.lantern_visible = it < 8;
        if (it == 0) {
            sfx_play(SFX_SEND_OUT);
            part_add(PK_BIG_GROW, cx, cy + 8, 0, 0, FXB_GLOW, OBANK_LIGHT, 14, 0);
            part_add(PK_RING_GROW, cx, cy + 8, 0, 0, FX_RING, OBANK_LIGHT, 10, 0);
            feel.bright = 3;
            if (battle.disp[side].lustrous) {
                build_fx_palette(OBANK_FX_HIT, RGB15(31, 31, 20), RGB15(20, 31, 31));
                spark_burst(cx, cy + 10, 8, 28, FX_SPARKLE, OBANK_FX_HIT);
                sfx_play(SFX_SPARKLE);
            }
        }
        if (it == 6) {
            int cry_m = battle.disp[side].lustrous ? CRY_HAPPY : ((side & 1) && battle.master ? CRY_FIERCE : CRY_NORMAL);
            sfx_play_cry(battle.disp[side].species, cry_m);
        }
        if (it == 0) {
            battle.disp[side].inlantern = 0;
            battle.disp[side].pop = 1;
        }
        feel.flash[side] = it < 6 ? 6 - it : 0;
        if (it >= SEND_OUT_LEN - SEND_OUT_OPEN) {
            battle.lantern_visible = 0;
            battle.hud_dirty |= 1 << side;
            return 1;
        }
        return 0;
    }
    case EV_WITHDRAW:
        feel.flash[side] = 8;
        battle.disp[side].shrink = t * 256 / 14;
        if (t == 1) battle.hud_dirty |= 1 << side;
        if (t >= 14) {
            battle.disp[side].visible = 0;
            battle.disp[side].shrink = 0;
            battle.hud_dirty |= 1 << side;
            return 1;
        }
        return 0;
    case EV_FLEE:
        battle.disp[SIDE_ALLY].slide = -ease_in(t, 14) * 90 / 256;
        return t >= 16;
    case EV_LANTERN:
        lantern_update(e);
        if (lantern_done(e)) {
            battle.lantern_visible = e->a >= 4;
            return 1;
        }
        return 0;
    case EV_LEARN:
        return !dialog_update();
    case EV_NAME:
        return catch_name_update(e);
    case EV_XP: {
        Monster *m = &party[e->a];
        if (m->level >= MAX_LEVEL || e->b <= 0) return 1;
        u32 next = xp_for_level(m->level + 1);
        u32 span = next - xp_for_level(m->level);
        int step = (int)(span / 48) + 1;
        int give = step < e->b ? step : e->b;
        int xp_side = battle.pair && e->a == battle.ally2 ? SIDE_ALLY_2 : SIDE_ALLY;
        if (m->xp + (u32)give >= next) {
            int used = (int)(next - m->xp);
            m->xp = next;
            if (xp_side == SIDE_ALLY || party[battle.ally].hp == 0) battle.disp_xp = m->xp;
            battle.hud_dirty |= 1 << xp_side;
            xp_level_up(e->a, e->b - used);
            return 1;
        }
        m->xp += (u32)give;
        e->b = (s16)(e->b - give);
        if ((t % 3) == 0) {
            u32 base = xp_for_level(m->level);
            int frac = span ? (int)((m->xp - base) * 24 / span) : 0;
            sfx_play_tone(64 + clampi(frac, 0, 24), 2, 5, 1, 0);
        }
        if (xp_side == SIDE_ALLY || party[battle.ally].hp == 0) battle.disp_xp = m->xp;
        battle.hud_dirty |= 1 << xp_side;
        return e->b <= 0;
    }
    default:
        return 1;
    }
}

static void battle_events_update(void)
{
    while (battle.state == BST_EVENTS) {
        if (battle.ev_count == 0) {
            int next = battle.return_state;
            battle.return_state = BST_ACTION;
            battle.state = next;
            if (next == BST_FORCED) {
                party_screen_open(PCTX_BATTLE_FORCED, 0);
                return;
            }
            battle.ui_dirty = 1;
            return;
        }
        BEvent *e = &battle.ev[0];
        int was_started = battle.ev_started;
        if (!bev_run(e)) {
            /* fast bouts: a timed event (not text, not a question) runs a
             * second step this frame */
            if (!opt.battle_speed || !battle.ev_started || e->type == EV_TEXT || e->type == EV_LEARN ||
                e->type == EV_NAME) return;
            if (!bev_run(e)) return;
        }
        if (battle.state != BST_EVENTS) {
            bev_pop();
            return;
        }
        bev_pop();
        /* instant events chain within one frame; timed ones wait a frame */
        if (was_started) return;
    }
}

static void battle_play(void)
{
    clear_tab(); /* the command page reaches up into row 13 */
    battle.state = BST_EVENTS;
    battle.ev_started = 0;
}

/* ---------------- setup ---------------- */

static void battle_apply_scene_tint(int amount16, u16 color)
{
    amount16 = clampi(amount16, 0, 256);
    for (int b = 0; b < 4; b++)
        for (int i = 1; i < 16; i++)
            bg_palette[(BANK_SCENE + b) * 16 + i] =
                amount16 ? mix15_sh(scene_pal[b][i], color, amount16, 8) : scene_pal[b][i];
    bg_palette[0] = amount16 ? mix15_sh(scene_pal[0][1], color, amount16, 8) : scene_pal[0][1];
    scene_tint_applied = amount16;
    scene_tint_color = color;
}

static void battle_load_scene(void)
{
    int sc = clampi(battle.scene, 0, BBG_SCENE_COUNT - 1);
    const BattleSceneArt *a = &bbg_scenes[sc];
    copy32(VRAM_SCENE_TILES, a->tiles, (unsigned)a->tile_count * 8);
    u16 *dst = VRAM_MAP(SB_FIELD_BOTTOM);
    for (int i = 0; i < 20 * 32; i++) dst[i] = a->map[i];
    for (int i = 20 * 32; i < 32 * 32; i++) dst[i] = a->map[19 * 32];
    for (int b = 0; b < 4; b++) copy16(scene_pal[b], a->pal[b], 16);
    battle_apply_scene_tint(0, 0);
    hud_load_palettes();
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG0CNT = BGCNT_CHARBLOCK(0) | BGCNT_SCREENBLOCK(SB_FIELD_BOTTOM) | BGCNT_PRIO(3) | 0x0040;
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_OBJ | DCNT_OBJ_1D;
    copy32(VRAM_OBJ_TILES + OT_FX * 8, fx_gfx, FX_COUNT * 4 * 8);
    copy32(VRAM_OBJ_TILES + OT_FX_BIG * 8, fx_big_gfx, FXB_COUNT * 16 * 8);
    copy32(VRAM_OBJ_TILES + OT_LANTERN_MINI * 8, lantern_mini_gfx, 16);
    copy32(VRAM_OBJ_TILES + OT_CAPSULE * 8, capsule_gfx, 4 * 4 * 8);
    build_fx_palette(OBANK_LIGHT, RGB15(31, 22, 8), RGB15(31, 31, 24));
}

static void battle_reset(int kind)
{
    /* Preserve the last completed field OAM during the dark wipe: rebuilding
     * field sprites inside battle_draw overflows the GBA's IWRAM stack. */
    if (game_mode != MODE_BATTLE) {
        intro_field_oam_count = 0;
        while (intro_field_oam_count < 128 &&
               oam_shadow[intro_field_oam_count * 4] != ATTR0_HIDE)
            intro_field_oam_count++;
    }

    battle.kind = kind;
    battle.pair = 0;
    pair_choice = 0;
    pair_choices[0] = pair_choices[1] = (BattlePairAction){ ACT_MOVE, -1, SIDE_ENEMY, 0 };
    battle.ally2 = 0;
    battle.team_count2 = battle.team_idx2 = 0;
    battle.prize2 = 0;
    battle.foe_title2[0] = 0;
    battle.lose_line2 = 0;
    battle.ev_count = 0;
    battle.ev_started = 0;
    battle.result = BR_NONE;
    battle.return_state = BST_ACTION;
    battle.cursor = 0;
    battle.move_cursor = 0;
    battle.escape_tries = 0;
    battle.team_idx = 0;
    battle.turn = 0;
    battle.lantern_visible = 0;
    battle.hud_dirty = 15;
    battle.ui_dirty = 0;
    battle.impacted = 0;
    battle.scene = clampi(battle_next_scene, 0, BSCENE_COUNT - 1);
    battle.foe_title[0] = 0;
    battle.lose_line = 0;
    battle.master = 0;
    battle.legend = 0;
    battle.foe_entered = 0;
    battle.foe_switches = 0;
    disp_foe_idx = 0;
    battle_leveled = 0;
    for (int i = 0; i < 6; i++) battle.move_cursor_of[i] = 0;
    for (int s = 0; s < BATTLE_ACTORS; s++) {
        battle.flinch[s] = 0;
        battle.guard[s] = 0;
        battle.guard_streak[s] = 0;
        battle.hit_this_turn[s] = 0;
        for (int i = 0; i < STAT_COUNT; i++) battle.stages[s][i] = 0;
        battle.disp[s].visible = 0;
        battle.disp[s].drop = 0;
        battle.disp[s].slide = 0;
        battle.disp[s].blink = 0;
        battle.disp[s].pop = 0;
        battle.disp[s].fade = 0;
        battle.disp[s].jolt = 0;
        battle.disp[s].caught = 0;
    }
    battle.ally = party_first_healthy();
    if (battle.ally < 0) battle.ally = 0;
    battle.participants = (u8)(1u << battle.ally);
    battle.fought = battle.participants;
    battle.state = BST_INTRO;
    battle.timer = 0;
    portrait_reset();
    anim_clear();
    if (game_mode != MODE_BATTLE) copy16(saved_light_bank, obj_palette + OBANK_LIGHT * 16, 16);
    game_mode = MODE_BATTLE;
}

static void battle_queue_intro(void)
{
    char msg[BEV_TEXT];
    if (battle.pair) {
        bsay_wait("Two wardens challenge your pair!");
        bev_push(EV_PORTRAIT, SIDE_ENEMY, PA_THROW, 0);
        for (int i = 0; i < 2; i++) {
            int actor = SIDE_ENEMY + 2 * i;
            bev_push(EV_SEND_OUT, actor, 0, 0);
            str_copy(msg, i ? battle.foe_title2 : battle.foe_title);
            str_put(msg, " sent out ");
            str_put(msg, kin_name(side_mon(actor)));
            str_put(msg, "!");
            bsay(msg);
        }
        bev_push(EV_PORTRAIT, SIDE_ALLY, PA_THROW, 0);
        for (int i = 0; i < 2; i++) {
            int actor = SIDE_ALLY + 2 * i;
            bev_push(EV_SEND_OUT, actor, i ? battle.ally2 : battle.ally, 0);
            str_copy(msg, "Out you come, ");
            str_put(msg, kin_name(side_mon(actor)));
            str_put(msg, "!");
            bsay(msg);
        }
        apply_meal_stages();
        for (int actor = 0; actor < BATTLE_ACTORS; actor++) {
            battle.target = actor & 1 ? SIDE_ALLY : SIDE_ENEMY;
            entry_traits(actor);
        }
        return;
    }
    if (battle.kind == BK_WILD && battle.legend) {
        bev_push(EV_SEND_OUT, SIDE_ENEMY, 0, 1);
        bev_push(EV_LEGEND, SIDE_ENEMY, 0, 0);
        str_copy(msg, "The legendary ");
        str_put(msg, SPECIES[battle.team[0].species].name);
        str_put(msg, " rises before you!");
        bsay_wait(msg);
    } else if (battle.kind == BK_WILD) {
        bev_push(EV_SEND_OUT, SIDE_ENEMY, 0, 1);
        str_copy(msg, "A brimming ");
        str_put(msg, SPECIES[battle.team[0].species].name);
        str_put(msg, " wants a bout!");
        bsay_wait(msg);
    } else {
        if (battle.master) str_copy(bev_push(EV_BANNER, SIDE_ENEMY, 0, 0)->text, battle.foe_title);
        bev_push(EV_PORTRAIT, SIDE_ENEMY, PA_FLAIR, 0);
        str_copy(msg, battle.foe_title);
        str_put(msg, " wants a bout!");
        bsay_wait(msg);
        str_copy(msg, battle.foe_title);
        str_put(msg, " sent out ");
        str_put(msg, SPECIES[battle.team[0].species].name);
        str_put(msg, "!");
        bsay(msg);
        bev_push(EV_PORTRAIT, SIDE_ENEMY, PA_THROW, 0);
        bev_push(EV_SEND_OUT, SIDE_ENEMY, 0, 0);
    }
    str_copy(msg, "Out you come, ");
    str_put(msg, kin_name(&party[battle.ally]));
    str_put(msg, "!");
    bsay(msg);
    bev_push(EV_PORTRAIT, SIDE_ALLY, PA_THROW, 0);
    bev_push(EV_SEND_OUT, SIDE_ALLY, battle.ally, 0);
    apply_meal_stages();
    entry_traits(SIDE_ENEMY);
    entry_traits(SIDE_ALLY);
}

static void battle_start_wild(Monster wild)
{
    battle_reset(BK_WILD);
    battle.team[0] = wild;
    battle.team_count = 1;
    battle.prize = 0;
    dex_seen[wild.species] = 1;
    if (SPECIES[wild.species].rarity == R_LEGEND) {
        battle.legend = 1;
        battle.no_run = 1;
        battle_cue(BCUE_START_LEGEND);
    } else {
        battle_cue(BCUE_START_WILD);
    }
}

/* A legend in its lair: the wild bout with the lair's scene. */
MAYBE_UNUSED static void battle_start_legend(Monster m, int scene)
{
    battle_start_wild(m);
    battle.scene = clampi(scene, 0, BSCENE_COUNT - 1);
}

static void battle_set_title(const char *name, int master)
{
    battle_format_title(battle.foe_title, sizeof(battle.foe_title), name, master);
}

static void battle_start_trainer_team(const TrainerTeam *t)
{
    battle_reset(BK_TRAINER);
    int n = clampi(t->count, 1, TEAM_MAX);
    for (int i = 0; i < n; i++) battle.team[i] = monster_make(t->species[i], t->level[i]);
    battle.team_count = n;
    battle.prize = t->prize;
    battle.master = (t->flags & TT_MASTER) != 0;
    battle_set_title(t->name ? t->name : "WARDEN", battle.master);
    battle.lose_line = t->lose_line;
    battle.scene = t->scene == BSCENE_AREA ? clampi(battle_next_scene, 0, BSCENE_COUNT - 1) :
                   clampi(t->scene, 0, BSCENE_COUNT - 1);
    keeper_choose(t, battle.master);
    battle_cue(battle.master ? BCUE_START_MASTER : BCUE_START_WARDEN);
}

/* A pair starts only with two healthy allied kin; the solo path remains intact. */
MAYBE_UNUSED static void battle_start_trainer_pair(const TrainerTeam *first, const TrainerTeam *second)
{
    battle_reset(BK_TRAINER);
    if (!battle_pair_setup(first, second)) {
        battle_start_trainer_team(first);
        return;
    }
    battle.scene = first->scene == BSCENE_AREA ? clampi(battle_next_scene, 0, BSCENE_COUNT - 1) :
                   clampi(first->scene, 0, BSCENE_COUNT - 1);
    keeper_choose(first, 0);
    battle_cue(BCUE_START_WARDEN);
}

/* A Hall Master: the warden bout with TT_MASTER set. */
MAYBE_UNUSED static void battle_start_master(const TrainerTeam *t)
{
    TrainerTeam m = *t;
    m.flags |= TT_MASTER;
    battle_start_trainer_team(&m);
}

static const u8 TRAINER_POOL[] = {
    SP_PYREFOX, SP_AXOLURK, SP_PUFFLEECE, SP_CINDERUB, SP_BUBBLIN, SP_THORNIP,
    SP_MOSSHELL, SP_ZAPPET, SP_VOLTUX, SP_GOLEMIT, SP_PUFFOWL, SP_SKYWISP,
    SP_NIBBIT, SP_FROSTOAT, SP_WISPIRE,
};

/* The stage a species has reached by `level` (level growths only). */
static int battle_grown_species(int sp, int level)
{
    for (int guard = 0; guard < 3; guard++) {
        const Species *s = &SPECIES[sp];
        if (s->evo_kind != EVO_LEVEL || level < s->evo_param + 3) break;
        sp = s->evo_into;
    }
    return sp;
}

/* WARDEN MARLO at the Bout Ring: a random team around your level. */
static void battle_start_trainer(void)
{
    static TrainerTeam marlo;
    int top = party_max_level();
    marlo.name = "WARDEN MARLO";
    marlo.count = (u8)(top < 8 ? 2 : 3);
    int best = 1;
    for (int i = 0; i < marlo.count; i++) {
        int sp = TRAINER_POOL[rng_range(sizeof(TRAINER_POOL))];
        int level = clampi(top - 1 + (int)rng_range(3), 4, 70);
        marlo.species[i] = (u8)battle_grown_species(sp, level);
        marlo.level[i] = (u8)level;
        if (level > best) best = level;
    }
    marlo.prize = (u16)(best * 60);
    marlo.scene = BSCENE_RING;
    marlo.lose_line = "MARLO: Ha! Now that's a bout. Come back any time!";
    keeper_trainer_look(TR_MARLO, &marlo.look, &marlo.vary);   /* the Marlo you see in town */
    marlo.look++;
    battle_start_trainer_team(&marlo);
}

/* ---------------- exit ---------------- */

static void battle_lines_off(void)
{
    oam_line_win0h = 0;
    oam_line_bg0 = 0;
    oam_line_bg1 = 0;
}

static void battle_exit(void)
{
    dialog_style = WIN_STD;
    set_brightness(0);
    REG_MOSAIC = 0;
    REG_DISPCNT = (u16)(REG_DISPCNT & ~DCNT_WIN0);
    anim_clear();
    battle_lines_off();
    copy16(obj_palette + OBANK_LIGHT * 16, saved_light_bank, 16);
    battle.lantern_visible = 0;
    battle.on_water = 0;
    meal_bout_finished();
    battle_cue(BCUE_END);
    if (battle.result == BR_LOSE) {
        /* back to the Hearth Hall where the party last rested */
        int hx = 5, hy = 4, hmap = MAP_REST;
        if (hearth_spot(&hx, &hy)) hmap = travel.last_hearth;
        travel.surfing = 0;
        travel.biking = 0;
        party_heal_all();
        field_enter_map(hmap, hx, hy, DIR_UP);
        dlg_say("Everything went dark... You woke by the hearth where you last rested, your kin tended and whole again.");
    }
    for (int i = 0; i < party_count; i++) {
        if (!(battle_leveled & (1u << i))) continue;
        int into = monster_level_evolution(&party[i]);
        if (into >= 0) evo_request(i, into);
    }
    void (*hook)(int) = battle_end_hook;
    battle_end_hook = 0;
    battle.no_run = 0;
    if (hook) hook(battle.result);
    field_return();
}

/* ---------------- input ---------------- */

static void battle_action_input(void)
{
    if (battle.pair) {
        int actor = pair_actor();
        if (!side_mon(actor)->hp) {
            pair_choices[pair_choice] = (BattlePairAction){ ACT_MOVE, -1, SIDE_ENEMY };
            pair_next_choice();
            return;
        }
        int any_pp = 0;
        for (int k = 0; k < MAX_MOVES; k++)
            if (side_mon(actor)->moves[k] != MOVE_NONE && side_mon(actor)->pp[k]) any_pp = 1;
        if (!any_pp && battle.cursor == 0 && key_hit(KEY_A)) {
            pair_choices[pair_choice] = (BattlePairAction){ ACT_MOVE, -1, SIDE_ENEMY };
            pair_next_choice();
            return;
        }
    }
    int old = battle.cursor;
    /* one command per row: UP/DOWN walk the list and wrap around */
    if (key_hit(KEY_UP)) battle.cursor = (battle.cursor + 3) & 3;
    if (key_hit(KEY_DOWN)) battle.cursor = (battle.cursor + 1) & 3;
    if (old != battle.cursor) {
        battle.ui_dirty = 1;
        sfx_play(SFX_CURSOR);
    }
    if (key_hit(KEY_L) && battle.pair) {
        sfx_play(SFX_ERROR);
        return;
    }
    if (key_hit(KEY_L)) {                     /* quick-throw the best lantern */
        int item = battle_best_lantern();
        if (battle.kind == BK_TRAINER) {
            sfx_play(SFX_ERROR);
            battle_throw_lantern(item >= 0 ? item : ITEM_LANTERN);
        } else if (item < 0) {
            sfx_play(SFX_ERROR);
            bsay_wait("You don't have any lanterns!");
            battle.return_state = BST_ACTION;
            battle_play();
        } else {
            sfx_play(SFX_CONFIRM);
            battle_throw_lantern(item);
        }
        return;
    }
    if (key_hit(KEY_B)) {
        if (battle.pair && pair_choice == 1 && side_mon(SIDE_ALLY)->hp > 0) {
            int prev_kind = pair_choices[0].kind;
            pair_choice = 0;
            pair_choices[0] = (BattlePairAction){ ACT_MOVE, -1, SIDE_ENEMY, 0 };
            pair_choices[1] = (BattlePairAction){ ACT_MOVE, -1, SIDE_ENEMY, 0 };
            battle.cursor = prev_kind == ACT_ITEM ? 1 : prev_kind == ACT_SWITCH ? 2 : 0;
            battle.ui_dirty = 1;
            sfx_play(SFX_CANCEL);
        }
        return;
    }
    if (!key_hit(KEY_A)) return;
    sfx_play(SFX_CONFIRM);
    switch (battle.cursor) {
    case 0: {
        int actor = battle.pair ? pair_choice * 2 : SIDE_ALLY;
        Monster *m = side_mon(actor);
        int c = battle.move_cursor_of[battle.pair && pair_choice ? battle.ally2 : battle.ally] & 3;
        battle.move_cursor = m->moves[c] != MOVE_NONE ? c : 0;
        battle.state = BST_MOVES;
        battle.ui_dirty = 1;
        break;
    }
    case 1:
        battle_lines_off();
        bag_screen_open(BAGCTX_BATTLE);
        break;
    case 2:
        battle_lines_off();
        party_screen_open(PCTX_BATTLE_SWITCH, 0);
        break;
    case 3:
        if (battle.pair) {
            sfx_play(SFX_ERROR);
            bsay_wait("You cannot flee a warden pair.");
            battle.return_state = BST_ACTION;
            battle_play();
        } else battle_try_run();
        break;
    }
}

static void battle_moves_input(void)
{
    Monster *m = side_mon(battle.pair ? pair_choice * 2 : SIDE_ALLY);
    int old = battle.move_cursor, c = battle.move_cursor;
    if (key_hit(KEY_LEFT) && (c & 1)) c--;
    if (key_hit(KEY_RIGHT) && !(c & 1)) c++;
    if (key_hit(KEY_UP) && (c & 2)) c -= 2;
    if (key_hit(KEY_DOWN) && !(c & 2)) c += 2;
    if (m->moves[c] != MOVE_NONE) battle.move_cursor = c;
    if (old != battle.move_cursor) {
        battle.ui_dirty = 1;
        sfx_play(SFX_CURSOR);
    }
    if (key_hit(KEY_B)) {
        sfx_play(SFX_CANCEL);
        battle.state = BST_ACTION;
        battle.ui_dirty = 1;
        return;
    }
    if (key_hit(KEY_A)) {
        if (battle.pair && !m->pp[battle.move_cursor]) { sfx_play(SFX_ERROR); return; }
        sfx_play(SFX_CONFIRM);
        clear_tab();
        if (battle.pair) {
            battle.move_cursor_of[pair_choice ? battle.ally2 : battle.ally] = (u8)battle.move_cursor;
            pair_choices[pair_choice] = (BattlePairAction){ ACT_MOVE, battle.move_cursor, SIDE_ENEMY };
            pair_target = (battle_pair_live() & (1u << SIDE_ENEMY)) ? SIDE_ENEMY : SIDE_ENEMY_2;
            battle.state = BST_TARGET;
            battle.ui_dirty = 1;
        } else battle_player_move(battle.move_cursor);
    }
}

/* Menus may have borrowed the kin sprite slots (e.g. a summary). */
static void battle_reload_gfx(void)
{
    if (battle.pair) {
        battle_load_mon_gfx(SIDE_ENEMY_2);
        battle_load_mon_gfx(SIDE_ALLY_2);
    }
    battle_load_mon_gfx(SIDE_ENEMY);
    battle_load_mon_gfx(SIDE_ALLY);
    copy32(VRAM_OBJ_TILES + OT_FX_BIG * 8, fx_big_gfx, FXB_COUNT * 16 * 8);
    copy32(VRAM_OBJ_TILES + OT_LANTERN_MINI * 8, lantern_mini_gfx, 16);
    hud_load_palettes();
    battle_apply_scene_tint(0, 0);
    build_fx_palette(OBANK_LIGHT, RGB15(31, 22, 8), RGB15(31, 31, 24));
    portrait_load_palettes();
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_OBJ | DCNT_OBJ_1D;
}

/* Called by the party screen. slot < 0 = cancelled. */
static void battle_party_result(int slot, int forced)
{
    game_mode = MODE_BATTLE;
    canvas_clear();
    battle_reload_gfx();
    battle.hud_dirty = battle.pair ? 15 : 3;
    if (battle.pair) {
        if (forced) {
            int actor = !side_mon(SIDE_ALLY)->hp ? SIDE_ALLY :
                        !side_mon(SIDE_ALLY_2)->hp ? SIDE_ALLY_2 : -1;
            if (actor < 0) {
                battle.state = BST_ACTION;
                battle.ui_dirty = 1;
                return;
            }
            if (slot < 0 || slot == battle.ally || slot == battle.ally2 || party[slot].hp == 0) {
                battle.state = BST_FORCED;
                battle.ui_dirty = 1;
                party_screen_open(PCTX_BATTLE_FORCED, 0);
                return;
            }
            battle_pair_send_out(actor, slot);
            if (!side_mon(SIDE_ALLY_2)->hp) {
                if (battle_pair_reserve_count() >= 2) {
                    battle.return_state = BST_FORCED;
                } else {
                    int next = battle_pair_reserve(SIDE_ALLY_2);
                    if (next >= 0) battle_pair_send_out(SIDE_ALLY_2, next);
                    battle.return_state = BST_ACTION;
                }
            } else {
                battle.return_state = BST_ACTION;
            }
            pair_choice = 0;
            battle.cursor = 0;
            battle_play();
            return;
        }
        if (slot < 0) { battle.state = BST_ACTION; battle.ui_dirty = 1; return; }
        if (slot == battle.ally || slot == battle.ally2 || party[slot].hp == 0 ||
            (pair_choice && pair_choices[0].kind == ACT_SWITCH && pair_choices[0].slot == slot)) {
            sfx_play(SFX_ERROR);
            battle.state = BST_ACTION;
            battle.ui_dirty = 1;
            return;
        }
        pair_choices[pair_choice] = (BattlePairAction){ ACT_SWITCH, slot, SIDE_ENEMY };
        pair_next_choice();
        return;
    }
    if (slot < 0 || slot == battle.ally || party[slot].hp == 0) {
        battle.state = forced ? BST_FORCED : BST_ACTION;
        battle.ui_dirty = 1;
        if (forced) party_screen_open(PCTX_BATTLE_FORCED, 0);
        return;
    }
    battle.state = BST_ACTION;
    battle_switch_to(slot, forced);
}

/* Called by the bag/party screens after choosing an item (and target). */
static void battle_item_result(int item, int target)
{
    game_mode = MODE_BATTLE;
    canvas_clear();
    battle_reload_gfx();
    battle.hud_dirty = battle.pair ? 15 : 3;
    battle.state = BST_ACTION;
    battle.ui_dirty = 1;
    if (item < 0) return;
    if (battle.pair) {
        if (ITEMS[item].kind == IK_XSTAT) target = pair_choice ? battle.ally2 : battle.ally;
        if (!battle_pair_item_usable(item, target) ||
            (pair_choice && pair_choices[0].kind == ACT_ITEM && pair_choices[0].slot == item && bag[item] < 2)) {
            sfx_play(SFX_ERROR);
            bsay_wait("That item cannot be used for this choice.");
            battle.return_state = BST_ACTION;
            battle_play();
            return;
        }
        pair_choices[pair_choice] = (BattlePairAction){ ACT_ITEM, item, SIDE_ENEMY, target };
        pair_next_choice();
        return;
    }
    if (!battle_use_item(item, target)) {
        bsay_wait("It won't have any effect.");
        battle.return_state = BST_ACTION;
        battle_play();
    }
}

/* ---------------- intro: the lantern-light wipe ---------------- */

static void intro_update(void)
{
    int t = ++battle.timer;
    if (t == 1) {
        sfx_play(SFX_WIPE);
        REG_BG0CNT = (u16)(REG_BG0CNT | 0x0040);
        REG_BG2CNT = (u16)(REG_BG2CNT | 0x0040);
        REG_BG3CNT = (u16)(REG_BG3CNT | 0x0040);
    }
    if (t <= INTRO_DARK) {
        /* the field dissolves into night */
        int m = t * 9 / INTRO_DARK;
        REG_MOSAIC = (u16)(m | (m << 4));
        set_brightness(-(ease_in(t, INTRO_DARK) * 16 / 256));
        return;
    }
    if (t == INTRO_DARK + 1) {
        REG_MOSAIC = 0;
        canvas_clear();
        battle_load_scene();
        dialog_style = WIN_BATTLE;
        canvas_window(0, 14, CANVAS_COLS, 6, WIN_BATTLE);
        portrait_load_palettes();
        portrait_act(SIDE_ALLY, PA_ENTER, 0);
        if (battle.kind == BK_TRAINER) portrait_act(SIDE_ENEMY, PA_ENTER, 0);
        if (battle.kind == BK_WILD) {
            battle_load_mon_gfx(SIDE_ENEMY);
            disp_sync(SIDE_ENEMY);
            battle.disp[SIDE_ENEMY].visible = 1;
            battle.disp[SIDE_ENEMY].pop = 0;
            battle.disp[SIDE_ENEMY].inlantern = 0;
            battle.hud_dirty &= ~(1 << SIDE_ENEMY);
        }
        REG_WIN0V = SCREEN_HEIGHT;
        REG_WININ = 0x001F;          /* inside the light: everything, no darkening */
        REG_WINOUT = 0x003F;         /* outside: everything, darkened */
        REG_DISPCNT = (u16)(REG_DISPCNT | DCNT_WIN0);
        return;
    }
    if (t > INTRO_DARK + 1 + INTRO_OPEN) {
        REG_DISPCNT = (u16)(REG_DISPCNT & ~DCNT_WIN0);
        oam_line_win0h = 0;
        battle_apply_scene_tint(0, 0);
        battle_queue_intro();
        battle_play();
    }
}

/* Radius of the intro light at this frame, or -1 when not in the iris. */
static int intro_radius(void)
{
    if (battle.state != BST_INTRO || battle.timer <= INTRO_DARK) return -1;
    int t = battle.timer - INTRO_DARK - 1;
    return 4 + ease_out(t, INTRO_OPEN) * 150 / 256;
}

static void battle_update(void)
{
    if (battle.state != BST_INTRO || battle.timer > INTRO_DARK) portrait_update();
    switch (battle.state) {
    case BST_INTRO:
        intro_update();
        if (opt.battle_speed && battle.state == BST_INTRO) intro_update();
        break;
    case BST_EVENTS:
        battle_events_update();
        break;
    case BST_ACTION: {
        /* gentle low-HP warning chime while picking an action */
        const Monster *am = side_mon(battle.pair && pair_choice ? SIDE_ALLY_2 : SIDE_ALLY);
        if (am->hp > 0 && am->hp * 4 <= am->max_hp && (frame_count % 72) == 0 && !sfx_busy())
            sfx_play(SFX_HP_LOW);
        battle_action_input();
        break;
    }
    case BST_MOVES:
        battle_moves_input();
        break;
    case BST_TARGET:
        if (key_hit(KEY_LEFT) && (battle_pair_live() & (1u << SIDE_ENEMY)) && pair_target != SIDE_ENEMY) {
            pair_target = SIDE_ENEMY;
            sfx_play(SFX_CURSOR);
            battle.ui_dirty = 1;
        }
        if (key_hit(KEY_RIGHT) && (battle_pair_live() & (1u << SIDE_ENEMY_2)) && pair_target != SIDE_ENEMY_2) {
            pair_target = SIDE_ENEMY_2;
            sfx_play(SFX_CURSOR);
            battle.ui_dirty = 1;
        }
        if (key_hit(KEY_B)) {
            sfx_play(SFX_CANCEL);
            battle.state = BST_MOVES;
            battle.ui_dirty = 1;
        }
        if (key_hit(KEY_A)) {
            sfx_play(SFX_CONFIRM);
            pair_choices[pair_choice].target = pair_target;
            pair_next_choice();
        }
        break;
    case BST_END:
        battle.timer++;
        if (battle.timer >= 16) battle_exit();
        break;
    default:
        break;
    }
}

/* ---------------- drawing ---------------- */

static int isqrt_small(int v)
{
    int r = 0, bit = 1 << 16;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/* Repeat the first 160 entries so a missed re-arm reads the same lines. */
static void lines_repeat32(u32 *t)
{
    for (int k = 1; k < LINE_COPIES; k++) {
        t[k * SCREEN_HEIGHT] = t[0];
        for (int y = 1; y < SCREEN_HEIGHT; y++) t[k * SCREEN_HEIGHT + y] = t[y];
    }
    t[LINE_COPIES * SCREEN_HEIGHT] = t[0];
}

static void lines_repeat16(u16 *t)
{
    for (int k = 1; k < LINE_COPIES; k++)
        for (int y = 0; y < SCREEN_HEIGHT; y++) t[k * SCREEN_HEIGHT + y] = t[y];
    t[LINE_COPIES * SCREEN_HEIGHT] = t[0];
}

static int battle_scene_shimmer(void)
{
    if (battle.state == BST_INTRO && battle.timer <= INTRO_DARK) return 0;
    switch (battle.scene) {
    case BSCENE_VOLCANO:
    case BSCENE_LAKE:
    case BSCENE_SEA:
    case BSCENE_COAST:
    case BSCENE_DREAM:
    case BSCENE_STORM:
        return 1;
    default:
        return 0;
    }
}

static void battle_draw_lines(void)
{
    int w = anim.wobble;
    int sw = battle_scene_shimmer();
    int jolt_any = 0;
    for (int s = 0; s < (battle.pair ? BATTLE_ACTORS : 2); s++)
        if (battle.disp[s].jolt) { jolt_any = 1; break; }
    int r = intro_radius();
    int need_bg0 = w || sw || a3_cam_moved() || shake_x || shake_y;

    if (!need_bg0 && !jolt_any && !banner_on && r < 0) {
        oam_line_bg0 = 0;
        oam_line_bg1 = 0;
        oam_line_win0h = 0;
        return;
    }

    if (need_bg0) {
        u32 *b0 = line_bg0[line_buf];
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            int hx = -shake_x, vy = -shake_y;
            a3_cam_line(y, &hx, &vy);
            if (w) {
                hx += soft_sin(y * 6 + (int)frame_count * 10) * w / 64;
            } else if (sw) {
                int band = 0, v = 0;
                if (battle.scene == BSCENE_VOLCANO && y >= 24 && y < 108) {
                    v = soft_sin(y * 8 + (int)frame_count * 4);
                    band = 1;
                } else if ((battle.scene == BSCENE_LAKE || battle.scene == BSCENE_SEA ||
                            battle.scene == BSCENE_COAST) && y >= 60 && y < 112) {
                    v = soft_sin(y * 10 - (int)frame_count * 3);
                    band = 1;
                } else if (battle.scene == BSCENE_DREAM && y >= 16 && y < 112) {
                    v = soft_sin(y * 5 + (int)frame_count * 2);
                    band = 1;
                } else if (battle.scene == BSCENE_STORM && y < 56) {
                    v = soft_sin(y * 4 - (int)frame_count * 3);
                    band = 1;
                }
                if (band) hx += v >= 46 ? 1 : (v <= -46 ? -1 : 0);
            }
            b0[y] = (u32)(hx & 0x1FF) | ((u32)(vy & 0x1FF) << 16);
        }
        lines_repeat32(b0);
        oam_line_bg0 = b0;
    } else {
        oam_line_bg0 = 0;
    }

    if (jolt_any) {
        u32 *b1 = line_bg1[line_buf];
        for (int y = 0; y < SCREEN_HEIGHT; y++) b1[y] = 0;
        for (int s = 0; s < 2; s++) {
            int j = battle.disp[s].jolt;
            if (battle.pair && battle.disp[s + 2].jolt > j) j = battle.disp[s + 2].jolt;
            int jx = j ? ((j & 2) ? 1 : -1) * (j + 2) / 4 : 0;
            int jy = j > 5 ? ((j & 1) ? 1 : 0) : 0;
            int y0 = battle.pair ? (s == SIDE_ENEMY ? 0 : 80) : (s == SIDE_ENEMY ? 4 : 60);
            int y1 = battle.pair ? (s == SIDE_ENEMY ? 34 : 115) : (s == SIDE_ENEMY ? 46 : 110);
            u32 val = (u32)(-jx & 0x1FF) | ((u32)(-jy & 0x1FF) << 16);
            for (int y = y0; y < y1; y++) b1[y] = val;
        }
        lines_repeat32(b1);
        oam_line_bg1 = b1;
    } else {
        oam_line_bg1 = 0;
    }

    if (r >= 0) {
        u16 *wl = line_win[line_buf];
        int cx = 120, cy = 58;
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            int d = y - cy, h2 = r * r - d * d;
            if (h2 <= 0) {
                wl[y] = 0;
                continue;
            }
            int h = isqrt_small(h2);
            int l = clampi(cx - h, 0, 240), rr = clampi(cx + h, 0, 240);
            wl[y] = (u16)((l << 8) | rr);
        }
        lines_repeat16(wl);
        oam_line_win0h = wl;
    } else if (banner_on) {
        /* the Hall Master banner: WIN0 spans the band's wipe, full width elsewhere */
        u16 *wl = line_win[line_buf];
        for (int y = 0; y < SCREEN_HEIGHT; y++)
            wl[y] = (y >= BANNER_Y0 && y < BANNER_Y1) ? (u16)((banner_l << 8) | banner_r) : (u16)240;
        lines_repeat16(wl);
        oam_line_win0h = wl;
    } else {
        oam_line_win0h = 0;
    }
    line_buf ^= 1;
}

/* Palettes of both kin: base (lustre) -> move tint -> white flash. */
static void battle_draw_palettes(void)
{
    for (int side = 0; side < (battle.pair ? BATTLE_ACTORS : 2); side++) {
        int bank = side == SIDE_ENEMY ? OBANK_MON_A : side == SIDE_ALLY ? OBANK_MON_B :
                   side == SIDE_ENEMY_2 ? OBANK_PAIR_FOE : OBANK_PAIR_ALLY;
        u16 *dst = obj_palette + bank * 16;
        int tint = anim.active && anim.tint_side == side ? anim.tint_amount : 0;
        int flash = clampi(feel.flash[side] * 3, 0, 16);
        const u16 *src = battle.disp[side].pal;
        if (!tint && !flash) {
            copy16(dst + 1, src + 1, 15);
            continue;
        }
        for (int i = 1; i < 16; i++) {
            u16 c = src[i];
            if (tint) c = mix15_sh(c, anim.tint_color, clampi(tint, 0, 16), 4);
            if (flash) c = mix15_sh(c, RGB15(31, 31, 31), flash, 4);
            dst[i] = c;
        }
    }
}

static void battle_draw_battlers(void)
{
    trail_head = (trail_head + 1) & 7;
    for (int side = 0; side < (battle.pair ? BATTLE_ACTORS : 2); side++) {
        if (battle.disp[side].pop > 0 && ++battle.disp[side].pop > POP_LEN) battle.disp[side].pop = 0;
        if (!battle.disp[side].visible || battle.disp[side].inlantern || anim.hide[side]) continue;
        int base_x = side_cx(side) - 32;
        int base_y = side_cy(side) - (side & 1 ? 34 : 30);
        if (battle.pair && !(side & 1)) base_y -= 29;
        int x = base_x + battle.disp[side].slide + anim.mon_dx[side] + feel.kb[side] / 16 + shake_x;
        int y = base_y + battle.disp[side].drop + anim.mon_dy[side] + shake_y;
        int sx = feel.sx[side] * anim.scale_x[side] / 256;
        int sy = feel.sy[side] * anim.scale_y[side] / 256;
        int resting = battle.disp[side].fade == 0 && battle.disp[side].pop == 0 &&
                      battle.disp[side].shrink == 0 && sx == 256 && sy == 256 && !a3_cam_moved();
        if (battle.pair) sx = sx * 192 / 256, sy = sy * 192 / 256;
        /* Crisp 1px integer vertical breathing bob at rest (no fractional affine shimmer) */
        if (resting && (((int)frame_count + side * 24) & 32)) y -= 1;
        if (battle.disp[side].pop > 0) {
            int ps = pop_scale(battle.disp[side].pop - 1);
            sx = sx * ps / 256;
            sy = sy * ps / 256;
        }
        if (battle.disp[side].shrink) {
            int k = 256 - battle.disp[side].shrink;   /* shrinking into a lantern */
            sx = sx * k / 256;
            sy = sy * k / 256;
            if (battle.ev_count && battle.ev[0].type == EV_LANTERN) {
                x += (battle.lantern_x - 32 - x) * (256 - k) / 256;
                y += (battle.lantern_y - 32 - y) * (256 - k) / 256;
            }
        }
        if (battle.disp[side].fade) {
            int f = battle.disp[side].fade;
            sx = sx * (256 - f * 5) / 256;
            sy = sy * (256 - f * 7) / 256;
        }
        a3_cam_battler(side & 1, &x, &y, &sx, &sy);
        if (absi(sx) < 4 || sy < 4) continue;   /* (a negative x scale: turned round) */
        /* keep the feet planted: scale about the bottom of the sprite */
        int anchor = (side & 1) ? 26 : 32;
        y += anchor * (256 - sy) / 256;
        int flags = battle.disp[side].fade ? ATTR0_BLEND : 0;
        if (anim.mosaic) flags |= SPR_MOSAIC;
        int tile = side == SIDE_ENEMY ? OT_MON_A : side == SIDE_ALLY ? OT_MON_B :
                   side == SIDE_ENEMY_2 ? OT_PAIR_FOE : OT_PAIR_ALLY;
        int bank = side == SIDE_ENEMY ? OBANK_MON_A : side == SIDE_ALLY ? OBANK_MON_B :
                   side == SIDE_ENEMY_2 ? OBANK_PAIR_FOE : OBANK_PAIR_ALLY;
        trail_x[side][trail_head] = (s16)x;
        trail_y[side][trail_head] = (s16)y;
        if (sx == 256 && sy == 256) {
            spr_push(x, y, tile, SQ64, bank, 1, flags);
            if (anim.afterimage && anim.side == side)
                for (int k = 3; k <= 6; k += 3) {
                    int i = (trail_head - k) & 7;
                    spr_push(trail_x[side][i], trail_y[side][i], tile, SQ64, bank, 1, ATTR0_BLEND);
                }
        } else {
            int aff = oam_affine_scale_rot(sx, sy, 0);
            spr_push_affine(x, y, tile, SQ64, bank, 1, flags, aff, 1);
            if (anim.afterimage && anim.side == side)
                for (int k = 3; k <= 6; k += 3) {
                    int i = (trail_head - k) & 7;
                    spr_push_affine(trail_x[side][i], trail_y[side][i], tile, SQ64, bank, 1, ATTR0_BLEND, aff, 1);
                }
        }
    }
}

static void battle_draw(void)
{
    if (battle.state == BST_INTRO && battle.timer <= INTRO_DARK) {
        oam_count = intro_field_oam_count;
        return;
    }
    if (battle.ui_dirty) {
        battle_redraw_ui();
        battle.ui_dirty = 0;
    }
    /* HUD: full redraws when needed, bar-only while HP moves */
    for (int side = 0; side < (battle.pair ? BATTLE_ACTORS : 2); side++) {
        int *tr = &battle.disp[side].trail, hp = battle.disp[side].hp;
        if (*tr > hp) {
            if (battle.disp[side].trail_hold > 0) {
                battle.disp[side].trail_hold--;
            } else {
                *tr -= (*tr - hp) / 5 + 1;
                if (*tr < hp) *tr = hp;
                battle.hud_dirty |= 16 << side;
            }
        } else if (*tr < hp) {
            *tr = hp;
        }
        if (battle.disp[side].jolt > 0) battle.disp[side].jolt--;
    }
    for (int side = 0; side < (battle.pair ? BATTLE_ACTORS : 2); side++) {
        if (battle.hud_dirty & (1 << side)) hud_draw(side);
        else if ((battle.hud_dirty & (16 << side)) && hud_shown(side)) hud_draw_bar(side);
    }
    battle.hud_dirty = 0;

    /* befriended mark anchored cleanly onto the wild foe's HUD plaque bottom bar */
    if (battle.disp[SIDE_ENEMY].caught && hud_shown(SIDE_ENEMY)) {
        int j = battle.disp[SIDE_ENEMY].jolt;
        int jx = j ? ((j & 2) ? 1 : -1) * (j + 2) / 4 : 0;
        int jy = j > 5 ? ((j & 1) ? 1 : 0) : 0;
        spr_push(HUD_ENEMY_CX * 8 + 92 + jx, HUD_ENEMY_CY * 8 + 22 + jy, OT_LANTERN_MINI, SQ8, OBANK_CAPSULE, 0, 0);
    }

    if (battle.state == BST_ACTION || battle.state == BST_MOVES || battle.state == BST_TARGET) {
        for (int s = 0; s < 2; s++)
            if (portrait[s].on && portrait[s].act != PA_RETURN) portrait[s].on = 0;
    }

    team_row_draw();
    if (battle.pair && battle.state == BST_TARGET)
        spr_push(side_cx(pair_target) - 4, side_cy(pair_target) - 27, OT_LANTERN_MINI, SQ8, OBANK_CAPSULE, 0, 0);
    banner_draw();
    a3_defer_back = 1;              /* particles behind the battlers go out after them */
    if (opt.battle_speed) {         /* fast bouts: a hidden step, then the shown one */
        anim_nodraw = 1;
        anim_update();
        anim_nodraw = 0;
    }
    anim_update();

    /* the rim of the intro's lantern light glitters */
    int ir = intro_radius();
    if (ir > 0 && ir < 150)
        for (int k = 0; k < 10; k++) {
            int a = k * 26 + battle.timer * 3;
            int x = 120 + soft_sin(a + 64) * ir / 64, y = 58 + soft_sin(a) * ir / 64;
            if (x > -8 && x < 248 && y > -8 && y < 168 && ((k + battle.timer / 2) & 1))
                fx_spr_aff(x, y, FX_SPARKLE, OBANK_LIGHT, 192 + ((k * 37 + battle.timer * 5) & 63), k * 25);
        }

    if (battle.lantern_visible) {
        if (battle.lantern_glow > 0)
            big_spr(battle.lantern_x, battle.lantern_y + 2, FXB_GLOW, OBANK_LIGHT,
                    64 + battle.lantern_glow * 8, 64 + battle.lantern_glow * 8);
        spr_push(battle.lantern_x - 8 + shake_x, battle.lantern_y - 8 + shake_y,
                 OT_CAPSULE + battle.lantern_frame * 4, SQ16, OBANK_CAPSULE, 1, 0);
    }
    load_pal(obj_palette + OBANK_CAPSULE * 16, capsule_pal[battle.lantern_kind]);

    battle_draw_battlers();
    a3_flush_back();
    a3_defer_back = 0;
    portrait_draw();
    battle_draw_palettes();

    /* background tint eases toward what the animation wants */
    int want = anim.active ? anim.bg_amount * 16 : 0;
    if (want && anim.bg_color != feel.bg_color) feel.bg_color = anim.bg_color;
    if (feel.bg_amount < want) feel.bg_amount = feel.bg_amount + 24 > want ? want : feel.bg_amount + 24;
    else if (feel.bg_amount > want) feel.bg_amount = feel.bg_amount - 16 < want ? want : feel.bg_amount - 16;
    int intro_warm = 0;
    if (battle.state == BST_INTRO && battle.timer > INTRO_DARK)
        intro_warm = 120 - (battle.timer - INTRO_DARK) * 4;
    if (intro_warm > 0) {
        if (scene_tint_applied != intro_warm) battle_apply_scene_tint(intro_warm, RGB15(31, 22, 10));
    } else if (feel.bg_amount != scene_tint_applied || (feel.bg_amount && feel.bg_color != scene_tint_color)) {
        battle_apply_scene_tint(feel.bg_amount, feel.bg_color);
    }

    /* blending: screen flashes, the exit fade, semi-transparent sprites */
    int bright = anim.bright + feel.bright * 2;
    if (battle.state == BST_END) bright = -battle.timer;
    u16 bld = 0x2100;   /* 2nd targets for semi-transparent OBJ: BG0, backdrop */
    if (battle.state == BST_INTRO) {
        REG_BLDCNT = 0x3F | 0xC0;
        REG_BLDY = 11;
    } else {
        if (bright) bld |= (u16)(0x3F | (bright > 0 ? 0x80 : 0xC0));
        REG_BLDCNT = bld;
        REG_BLDY = (u16)clampi(absi(bright), 0, 16);
    }
    int fade = 0;
    for (int s = 0; s < (battle.pair ? BATTLE_ACTORS : 2); s++)
        if (battle.disp[s].fade > fade) fade = battle.disp[s].fade;
    if (fade) REG_BLDALPHA = (u16)((16 - fade) | (fade << 8));
    else REG_BLDALPHA = (u16)(7 | (9 << 8));
    REG_MOSAIC = (u16)(anim.mosaic | (anim.mosaic << 4) | (anim.mosaic << 8) | (anim.mosaic << 12));
    battle_draw_lines();
}
