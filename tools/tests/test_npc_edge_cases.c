/*
 * Regression tests for R1 NPC/collision/elevation/dense-OAM edge cases:
 *  1. npcs_refresh() pass-1/pass-2 visibility ordering for adjacent NPCs.
 *  2. npcs_refresh() mid-map spawn avoids overlapping player or follower.
 *  3. spot_update() follower sidestep checks both perpendicular directions.
 *  4. field_try_interact() respects follower elevation on bridges.
 *  5. 16-NPC dense viewport stress populates all 16 slots within OAM/VRAM bounds.
 */
#include "harness.h"

static void test_npcs_refresh_ordering_and_player_avoidance(void)
{
    /* Pass-1 vs pass-2: two adjacent NPCs activating in one npcs_refresh() call. */
    fresh_game();
    field_enter_map(MAP_COPPERLINE, 10, 15, DIR_DOWN);
    int slot0 = -1, slot1 = -1;
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (NPCS[i].kin != NO_KIN && slot0 < 0) slot0 = i;
        else if (slot0 >= 0 && i > slot0 && slot1 < 0) slot1 = i;
    }
    if (slot0 >= 0 && slot1 >= 0) {
        npc_visible[slot0] = 0;
        npc_visible[slot1] = 0;
        npc_kin[slot0].shown = 0;
        npc_state[slot0].x = 25;
        npc_state[slot0].y = 15;
        npc_state[slot0].facing = DIR_DOWN;
        npc_state[slot0].level = 0;
        npc_state[slot1].x = 25;
        npc_state[slot1].y = 14;
        npc_state[slot1].facing = DIR_DOWN;
        npc_state[slot1].level = 0;
        npcs_refresh();
        CHECK(!npc_kin[slot0].shown ||
                  !(npc_kin[slot0].a.x == npc_state[slot1].x &&
                    npc_kin[slot0].a.y == npc_state[slot1].y),
              "npcs_refresh companion kin does not overlap simultaneously spawning adjacent NPC");
    }

    /* Mid-map refresh when player or follower stands on companion target tile. */
    fresh_game();
    give_starter();
    field_enter_map(MAP_BROOKMILL_TRAIL, 54, 18, DIR_DOWN);
    int tam = -1;
    for (int i = 0; i < NPC_COUNT; i++)
        if (NPCS[i].map == MAP_BROOKMILL_TRAIL && NPCS[i].trainer == TR_TAM) tam = i;
    if (tam >= 0) {
        npc_visible[tam] = 0;
        npc_kin[tam].shown = 0;
        npcs_refresh();
        CHECK(!npc_kin[tam].shown ||
                  !(npc_kin[tam].a.x == player.x && npc_kin[tam].a.y == player.y),
              "mid-map npcs_refresh does not spawn companion kin onto player tile");

        player.x = 53;
        player.y = 18;
        follower.a.x = 54;
        follower.a.y = 18;
        follower.a.level = player.level;
        follower.shown = 1;
        npc_visible[tam] = 0;
        npc_kin[tam].shown = 0;
        npcs_refresh();
        CHECK(!npc_kin[tam].shown ||
                  !(npc_kin[tam].a.x == follower.a.x && npc_kin[tam].a.y == follower.a.y),
              "mid-map npcs_refresh does not spawn companion kin onto follower tile");
    }
}

static void test_spot_update_follower_sidestep_both_perpendiculars(void)
{
    int all_ok = 1;
    int wx = -1, wy = -1;
    fresh_game();
    give_starter();
    field_enter_map(MAP_COPPERLINE, 2, 17, DIR_DOWN);
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        npc_visible[i] = 0;
        npc_kin[i].shown = 0;
    }
    follower.shown = 0;
    /* Verify an open 5x5 box (preferring (24,18)) via cell_walkable_lv. */
    for (int cy = 17; cy <= 19 && wx < 0; cy++) {
        for (int cx = 24; cx <= 26 && wx < 0; cx++) {
            int ok5 = 1;
            for (int dy = -2; dy <= 2 && ok5; dy++)
                for (int dx = -2; dx <= 2 && ok5; dx++)
                    if (!cell_walkable_lv(cx + dx, cy + dy, 0, 0)) ok5 = 0;
            if (ok5) { wx = cx; wy = cy; }
        }
    }
    CHECK(wx >= 0 && wy >= 0, "found verified open 5x5 arena on MAP_COPPERLINE");
    if (wx < 0 || wy < 0) return;

    for (int face = 0; face < 4; face++) {
        int perp_a = (face == DIR_DOWN || face == DIR_UP) ? DIR_RIGHT : DIR_DOWN;
        int perp_b = DIR_BACK[perp_a];
        for (int p = 0; p < 2; p++) {
            int blk_dir = p == 0 ? perp_a : perp_b;
            fresh_game();
            give_starter();
            field_enter_map(MAP_COPPERLINE, 2, 17, DIR_DOWN);
            int w = -1, b0 = -1;
            for (int idx = 0; idx < cur_map_npc_count; idx++) {
                int i = cur_map_npcs[idx];
                if (NPCS[i].trainer != NO_TRAINER && w < 0) w = i;
                else if (NPCS[i].trainer == NO_TRAINER && b0 < 0) b0 = i;
                else npc_visible[i] = 0;
                npc_kin[i].shown = 0;
            }
            npc_visible[w] = 1;
            npc_state[w].x = (s16)wx;
            npc_state[w].y = (s16)wy;
            npc_state[w].facing = (u8)face;
            npc_state[w].level = 0;
            npc_state[w].moving = 0;
            npc_kin[w].shown = 0;

            int fx = wx + DIR_DX[face], fy = wy + DIR_DY[face];
            int px = wx + DIR_DX[face] * 2, py = wy + DIR_DY[face] * 2;
            player.x = (s16)px;
            player.y = (s16)py;
            player.level = 0;
            player.moving = 0;
            follower.a.x = (s16)fx;
            follower.a.y = (s16)fy;
            follower.a.level = 0;
            follower.a.moving = 0;

            npc_visible[b0] = 1;
            npc_state[b0].x = (s16)(fx + DIR_DX[blk_dir]);
            npc_state[b0].y = (s16)(fy + DIR_DY[blk_dir]);
            npc_state[b0].level = 0;
            npc_state[b0].moving = 0;
            npc_kin[b0].shown = 0;

            spot.active = 1;
            spot.npc = w;
            spot.phase = 0;
            spot.timer = 0;
            int steps = 0;
            while (spot.active && steps < 200 && !dialog_active()) {
                field_update();
                steps++;
            }
            int dist = absi(npc_state[w].x - player.x) + absi(npc_state[w].y - player.y);
            if (dist != 1) {
                printf("  spot sidestep fail: center=(%d,%d) face=%d blk_dir=%d w=(%d,%d) p=(%d,%d) f=(%d,%d) dist=%d\n",
                       wx, wy, face, blk_dir, npc_state[w].x, npc_state[w].y,
                       player.x, player.y, follower.a.x, follower.a.y, dist);
                all_ok = 0;
            }
        }
    }
    CHECK(all_ok, "spot_update follower sidestep succeeds regardless of which perpendicular side is open");
}

static void test_bridge_elevation_follower_interact(void)
{
    fresh_game();
    give_starter();
    field_enter_map(MAP_BROOKMILL_TRAIL, 27, 17, DIR_RIGHT);
    player.x = 27;
    player.y = 17;
    player.level = 1;
    player.facing = DIR_RIGHT;
    follower.a.x = 28;
    follower.a.y = 17;
    follower.a.level = 0;
    follower.shown = 1;
    int interacted = field_try_interact();
    CHECK(!interacted && !dialog_active(),
          "field_try_interact does not trigger follower_talk across bridge elevations");
}

static void test_dense_16_npc_oam_and_vram(void)
{
    fresh_game();
    give_starter();
    field_enter_map(MAP_MEADOW, 20, 20, DIR_DOWN);
    for (int k = 0; k < FIELD_NPC_MAX; k++) {
        cur_map_npcs[k] = (u16)k;
        npc_visible[k] = 1;
        npc_state[k].x = (s16)(16 + (k % 6) * 2);
        npc_state[k].y = (s16)(16 + (k / 6) * 2);
        npc_state[k].ox = npc_state[k].oy = 0;
        npc_state[k].level = 0;
    }
    cur_map_npc_count = FIELD_NPC_MAX;
    cam_x = 15 * 16;
    cam_y = 14 * 16;
    oam_begin();
    field_draw_sprites();
    oam_end();

    int npc_oam = 0, overlap_err = 0, bad_shape = 0;
    for (int o = 0; o < oam_count; o++) {
        int tile = oam_shadow[o * 4 + 2] & 1023;
        if (field_is_npc_tile(tile)) {
            u16 a0 = oam_shadow[o * 4 + 0], a1 = oam_shadow[o * 4 + 1];
            if ((a0 >> 14) != 0 || (a1 >> 14) != 1) bad_shape++;
            npc_oam++;
            int end = tile + 3;
            if ((tile <= OT_PLAYER + 3 && end >= OT_PLAYER) ||
                (tile <= OT_EMOTE + EMOTE_COUNT * 4 - 1 && end >= OT_EMOTE) ||
                (tile <= OT_FIELD_FX + FFX_COUNT - 1 && end >= OT_FIELD_FX) ||
                (tile <= OT_WEATHER + WFX_COUNT - 1 && end >= OT_WEATHER) ||
                (tile <= OT_GRIM_ASH && end >= OT_GRIM_ASH) ||
                (tile <= OT_TX(0) + 59 && end >= OT_TX(0)) ||
                (tile <= OT_TF(0) + 13 && end >= OT_TF(0)) ||
                end >= OT_OWKIN(0))
                overlap_err++;
        }
    }
    CHECK(npc_oam == FIELD_NPC_MAX && oam_count <= 128 && overlap_err == 0 && bad_shape == 0,
          "16-NPC dense viewport renders all 16 SQ16 slots without OAM overflow or VRAM tile collision");
}

static void test_stair_collision_and_wander_avoidance(void)
{
    /* Even if an actor is forced onto a stair cell, collision blocks BOTH
     * approaching from the low side and descending from the high side. */
    fresh_game();
    give_starter();
    field_enter_map(MAP_TOWN, 9, 20, DIR_UP);
    int npc = -1;
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!NPCS[i].fixture && npc_visible[i]) { npc = i; break; }
    }
    CHECK(npc >= 0 && elev_is_stairs(9, 19), "Maple Village High Street stair cell (9,19) exists");
    if (npc >= 0) {
        npc_state[npc].x = 9;
        npc_state[npc].y = 19;
        npc_state[npc].ox = npc_state[npc].oy = 0;
        npc_state[npc].moving = 0;
        npc_state[npc].level = (u8)elev_level_at(9, 19, -1, DIR_DOWN);

        /* Approach from High Street (level 2, walking UP onto stair cell 9,19 -> down stairs) */
        player.x = 9; player.y = 20; player.level = 2; player.moving = 0;
        int high_moved = player_try_move(DIR_UP);
        CHECK(!high_moved && player.x == 9 && player.y == 20,
              "NPC on stairs blocks stepping onto stairs from the high side");

        /* Approach from road (level 1, walking DOWN onto stair cell 9,19 -> up stairs) */
        player.x = 9; player.y = 18; player.level = 1; player.moving = 0;
        int low_moved = player_try_move(DIR_DOWN);
        CHECK(!low_moved && player.x == 9 && player.y == 18,
              "NPC on stairs blocks stepping onto stairs from the low side");

        /* Wandering NPC adjacent to stairs never steps onto stairs or stair mouths. */
        int nl = 0;
        npc_state[npc].x = 9; npc_state[npc].y = 18; npc_state[npc].level = 1;
        CHECK(!npc_cell_ok(npc, DIR_DOWN, 9, 19, &nl),
              "npc_cell_ok forbids stepping onto stair cells");
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    game_init();
    test_npcs_refresh_ordering_and_player_avoidance();
    test_spot_update_follower_sidestep_both_perpendiculars();
    test_bridge_elevation_follower_interact();
    test_dense_16_npc_oam_and_vram();
    test_stair_collision_and_wander_avoidance();
    printf("npc edge cases: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
