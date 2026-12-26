/* Four independent OBJ banks, HUDs, target selection, and actor reactions. */
#include "harness.h"

static const TrainerTeam first = {
    .name = "OAK", .count = 1, .species = { SP_PYREFOX }, .level = { 12 },
    .prize = 70, .scene = BSCENE_RING,
};
static const TrainerTeam second = {
    .name = "ASH", .count = 1, .species = { SP_AXOLURK }, .level = { 12 },
    .prize = 70, .scene = BSCENE_RING,
};

static int has_tile(int tile, int bank)
{
    for (int i = 0; i < oam_count; i++)
        if ((oam_shadow[i * 4 + 2] & 1023) == tile &&
            ((oam_shadow[i * 4 + 2] >> 12) & 15) == bank) return 1;
    return 0;
}

int main(void)
{
    fresh_game();
    Monster a = monster_make(SP_FLARIX, 15);
    Monster b = monster_make(SP_PUFFLEECE, 14);
    give_monster(&a);
    give_monster(&b);
    oam_shadow[0] = 32;
    oam_shadow[4] = 48;
    oam_shadow[8] = ATTR0_HIDE;
    battle_start_trainer_pair(&first, &second);
    CHECK(intro_field_oam_count == 2, "battle snapshots the two completed field sprites");
    oam_begin();
    battle_update();
    battle_draw();
    CHECK(battle.timer == 1 && oam_count == 2 && oam_shadow[0] == 32 &&
          oam_shadow[4] == 48, "first intro frame reuses field OAM without redrawing field sprites");
    oam_end();
    oam_begin();
    battle_update();
    battle_draw();
    CHECK(battle.timer == 2 && oam_count == 2,
          "dark wipe retains the field sprites on later frames");
    CHECK(battle.pair && battle.ally != battle.ally2, "pair has independent healthy ally slots");
    battle_queue_intro();
    int sent[4], sent_count = 0;
    for (int i = 0; i < battle.ev_count; i++)
        if (battle.ev[i].type == EV_SEND_OUT && sent_count < 4) sent[sent_count++] = battle.ev[i].side;
    CHECK(sent_count == 4 && sent[0] == SIDE_ENEMY && sent[1] == SIDE_ENEMY_2 &&
          sent[2] == SIDE_ALLY && sent[3] == SIDE_ALLY_2,
          "pair intro independently sends both foes and both allies");
    battle.ev_count = 0;
    battle_load_scene();
    for (int actor = 0; actor < BATTLE_ACTORS; actor++) {
        battle_load_mon_gfx(actor);
        disp_sync(actor);
        battle.disp[actor].visible = 1;
    }
    CHECK(memcmp(VRAM_OBJ_TILES + OT_MON_A * 8, mon_front_gfx[SP_PYREFOX], 64 * 32) == 0,
          "first foe has its own front tiles");
    CHECK(memcmp(VRAM_OBJ_TILES + OT_PAIR_FOE * 8, mon_front_gfx[SP_AXOLURK], 64 * 32) == 0,
          "second foe has its own front tiles");
    CHECK(memcmp(VRAM_OBJ_TILES + OT_MON_B * 8, mon_back_gfx[SP_FLARIX], 64 * 32) == 0,
          "first ally has its own back tiles");
    CHECK(memcmp(VRAM_OBJ_TILES + OT_PAIR_ALLY * 8, mon_back_gfx[SP_PUFFLEECE], 64 * 32) == 0,
          "second ally has its own back tiles");
    battle.state = BST_ACTION;
    battle.ui_dirty = battle.hud_dirty = 15;
    oam_begin();
    battle_draw();
    CHECK(has_tile(OT_MON_A, OBANK_MON_A) && has_tile(OT_MON_B, OBANK_MON_B) &&
          has_tile(OT_PAIR_FOE, OBANK_PAIR_FOE) && has_tile(OT_PAIR_ALLY, OBANK_PAIR_ALLY),
          "four different sprites occupy OAM simultaneously");
    for (int actor = 0; actor < BATTLE_ACTORS; actor++) {
        CHECK(battle.disp[actor].hp == side_mon(actor)->hp && battle.disp[actor].max_hp > 0,
              "actor HUD tracks its own kin HP");
    }
    u32 lower_hud_tile[8];
    memcpy(lower_hud_tile, &canvas[(13 * CANVAS_COLS + 26) * 8], sizeof(lower_hud_tile));
    battle.state = BST_MOVES;
    draw_move_box();
    /* G1-06: column-0 move glow stays clear of left window border (pixels x=0..5) */
    int glow_bleed = 0;
    for (int r = 0; r < 8; r++) {
        u32 w = canvas[(15 * CANVAS_COLS + 0) * 8 + r];
        for (int px = 0; px < 6; px++)
            if (((w >> (px * 4)) & 0xF) == 7) glow_bleed = 1;
    }
    CHECK(!glow_bleed, "draw_move_box glow does not bleed onto left window border");

    /* G1-03: 2v2 HUD bar banks and independent green/amber/crimson color thresholds */
    battle.disp[SIDE_ALLY].hp = battle.disp[SIDE_ALLY].max_hp;
    battle.disp[SIDE_ALLY_2].hp = battle.disp[SIDE_ALLY_2].max_hp * 2 / 5;
    battle.disp[SIDE_ENEMY].hp = battle.disp[SIDE_ENEMY].max_hp / 10;
    battle.disp[SIDE_ENEMY_2].hp = battle.disp[SIDE_ENEMY_2].max_hp;
    battle.disp[SIDE_ENEMY_2].status = STATUS_BRN;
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
    CHECK(banks_ok, "pair HUD assigns BANK_UI_HUD to bar cells while keeping WIN_BATTLE border banks");
    int bar_color_ally = (canvas[(12 * CANVAS_COLS + 4) * 8 + 4] >> 8) & 0xF;
    int bar_color_ally2 = (canvas[(12 * CANVAS_COLS + 19) * 8 + 4] >> 8) & 0xF;
    int bar_color_foe = (canvas[(2 * CANVAS_COLS + 4) * 8 + 4] >> 8) & 0xF;
    CHECK(bar_color_ally == 8 && bar_color_ally2 == 10 && bar_color_foe == 12,
          "2v2 HP bars independently show green (8), amber (10), and crimson (12)");

    battle.state = BST_TARGET;
    battle_redraw_ui();
    CHECK(memcmp(lower_hud_tile, &canvas[(13 * CANVAS_COLS + 26) * 8], sizeof(lower_hud_tile)) == 0,
          "switching menus preserves the second ally's HP plaque");
    pair_target = SIDE_ENEMY_2;
    pair_choice = 0;
    battle.state = BST_TARGET;
    keys_prev = keys_now = 0;
    keys_now = KEY_A;
    battle_update();
    CHECK(pair_choices[0].target == SIDE_ENEMY_2 && pair_choice == 1,
          "first ally can explicitly select the second foe");
    anim_start_target(M_BONK, SIDE_ENEMY_2, SIDE_ALLY_2, 0);
    CHECK(anim.side == SIDE_ENEMY_2 && anim.target == SIDE_ALLY_2,
          "animation carries source and target actor IDs");
    anim_impact_at(SIDE_ALLY_2, 0, side_cx(SIDE_ALLY_2), side_cy(SIDE_ALLY_2));
    CHECK(feel.flash[SIDE_ALLY_2] && !feel.flash[SIDE_ALLY] &&
          !feel.flash[SIDE_ENEMY] && !feel.flash[SIDE_ENEMY_2],
          "hit reaction flashes only the targeted secondary ally");
    anim_impact_at(SIDE_ENEMY_2, 1, side_cx(SIDE_ENEMY_2), side_cy(SIDE_ENEMY_2));
    CHECK(feel.kb[SIDE_ENEMY_2] > 0, "secondary enemy knocks back rightward");
    anim_clear();

    /* Verify static & dynamic FX + RUNE animations leave 2v2 OBJ VRAM intact and stay inside OAM/affine caps */
    CHECK(OT_FX_END <= OT_PAIR_FOE, "static FX + big FX + lantern mini stay below OT_PAIR_FOE");
    opt.battle_anims = 1;
    opt.sound = 1;
    static const int SAMPLE_AKS[] = {
        AK_CONTACT, AK_SLASH, AK_BEAM, AK_QUAKE, AK_FANGS, AK_CHARGE, AK_NOVA,
        AK_CLAW_REND, AK_SWORD_CLEAVE, AK_CRYSTAL_SPIRE, AK_MAGMA_ERUPT, AK_TSUNAMI,
        AK_THUNDERSTORM, AK_SOLAR_FLARE, AK_ECLIPSE, AK_PHANTOM_REAP, AK_VENOM_DELUGE,
        AK_PETAL_STORM, AK_DRAGON_SURGE, AK_GRAVITY_CRUSH, AK_CHAIN_BIND,
        AK_SHOCKWAVE_SLAM, AK_SONIC_NOVA, AK_AEGIS_DOME, AK_COUNTER_FLASH,
        AK_CLEANSE_BLOOM, AK_PIVOT_STRIKE, AK_SWARM_VORTEX, AK_TENDRIL_LASH,
        AK_STAR_BARRAGE, AK_CATACLYSM, AK_RUNE_BOLT, AK_RUNE_ORBIT, AK_THURS_SPIKE,
    };
    int oam_ok = 1, aff_ok = 1, vram_ok = 1, impacted_ok = 1, scanline_ok = 1;
    static const int OBJ_W[3][4] = { { 8, 16, 32, 64 }, { 16, 32, 32, 64 }, { 8, 8, 16, 32 } };
    static const int OBJ_H[3][4] = { { 8, 16, 32, 64 }, { 8, 8, 16, 32 }, { 16, 32, 32, 64 } };
    for (unsigned k = 0; k < sizeof(SAMPLE_AKS) / sizeof(SAMPLE_AKS[0]); k++) {
        int ak = SAMPLE_AKS[k];
        anim_start_target(M_BONK, SIDE_ALLY_2, SIDE_ENEMY_2, 0);
        anim.kind = ak;
        anim.dur = anim_duration(ak, 2, 0);
        anim.fx = FX_CRYSTAL;
        anim.fx2 = FX_HALO;
        int steps = 0;
        while (anim_busy() && steps < 200) {
            oam_begin();
            battle_draw();
            if (oam_count > 128) oam_ok = 0;
            if (oam_affine_count > 32) aff_ok = 0;
            /* GBA 1210-cycle/scanline OBJ budget check across visible battler rows */
            int cyc[160] = { 0 };
            for (int oi = 0; oi < oam_count; oi++) {
                u16 a0 = oam_shadow[oi * 4], a1 = oam_shadow[oi * 4 + 1], a2 = oam_shadow[oi * 4 + 2];
                int mode = (a0 >> 8) & 3, sh = (a0 >> 14) & 3, sz = (a1 >> 14) & 3;
                if (mode == 2 || sh >= 3) continue;
                int aff = (mode == 1 || mode == 3), dbl = (mode == 3);
                int bw = OBJ_W[sh][sz] << dbl, bh = OBJ_H[sh][sz] << dbl;
                int ox = a1 & 511;
                if (ox >= 240) ox -= 512;
                if (ox + bw <= 0 || ox >= 240) continue;
                int cost = aff ? (10 + 2 * bw) : bw, tile = a2 & 1023, oy = a0 & 255;
                int is_mon = (sh == 0 && sz == 3) &&
                             (tile == OT_MON_A || tile == OT_MON_B || tile == OT_PAIR_FOE || tile == OT_PAIR_ALLY);
                int y0v = is_mon && dbl ? 32 : 0, y1v = is_mon && dbl ? 96 : bh;
                for (int dy = 0; dy < bh; dy++) {
                    int ly = (oy + dy) & 255;
                    if (ly >= 160) continue;
                    if (is_mon && dy >= y0v && dy < y1v && cyc[ly] + cost > 1210) scanline_ok = 0;
                    cyc[ly] += cost;
                }
            }
            oam_end();
            sfx_update();
            steps++;
        }
        if (!anim.impacted) impacted_ok = 0;
        if (memcmp(VRAM_OBJ_TILES + OT_PAIR_FOE * 8, mon_front_gfx[SP_AXOLURK], 64 * 32) != 0 ||
            memcmp(VRAM_OBJ_TILES + OT_PAIR_ALLY * 8, mon_back_gfx[SP_PUFFLEECE], 64 * 32) != 0)
            vram_ok = 0;
        anim_clear();
    }
    CHECK(oam_ok && aff_ok, "2v2 animations stay strictly within 128 OAM and 32 affine slots");
    CHECK(scanline_ok, "2v2 animations stay strictly within GBA 1210-cycle/scanline OBJ budget");
    CHECK(vram_ok, "dynamic FXDB and RUNE uploads never corrupt 2v2 monster OBJ tiles");
    CHECK(impacted_ok, "every tested classic, expansion, 260-move and RUNE animation triggers impact/pulse");
    CHECK(a3_cam_x == 0 && a3_cam_y == 0 && a3_cam_zoom == 256, "camera registers reset cleanly after anim_clear");

    bag[ITEM_TONIC] = 2;
    party[battle.ally2].hp -= 8;
    battle_item_result(ITEM_TONIC, battle.ally2);
    CHECK(pair_choices[1].kind == ACT_ITEM && pair_choices[1].item_target == battle.ally2,
          "second ally can queue an item for its own party slot");
    CHECK(bag[ITEM_TONIC] == 1 && party[battle.ally2].hp > battle.disp[SIDE_ALLY_2].hp - 8,
          "queued pair item resolves without spending the other ally's item");

    fresh_game();
    give_monster(&a);
    oam_shadow[0] = 72;
    oam_shadow[4] = ATTR0_HIDE;
    battle_start_trainer_team(&first);
    oam_begin();
    battle_update();
    battle_draw();
    CHECK(!battle.pair && battle.timer == 1 && oam_count == 1 && oam_shadow[0] == 72,
          "solo warden also enters via the stack-safe dark wipe");
    return failures ? 1 : 0;
}
