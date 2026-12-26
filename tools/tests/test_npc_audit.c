/*
 * Black-box R1 NPC audit & simulation test suite (SPEC.md §3.2).
 * Verifies static spawn validity, counter-tending orientation, simultaneous-visibility
 * overlap freedom, companion kin placement, warden sightlines, moving NPC valid
 * steps, runtime npcs_update/spot_update safety, and full viewport OAM visibility.
 */
#include "harness.h"

static void prepare_npc_context(int i)
{
    const NpcDef *n = &NPCS[i];
    fresh_game();
    gtime.minute = (n->when == WHEN_NIGHT) ? 22 * 60 : 12 * 60;
    if (n->show_flag && n->show_flag < FLAG_COUNT) flag_set(n->show_flag);
    /* Ensure event-gated NPCs can be tested when their event provider is checked. */
    map_load(n->map);
}

static int npc_on_top(const NpcDef *n, int lv)
{
    if (!map_elevated) return 0;
    u16 ev = elev_at(n->x, n->y);
    return ec_walkable(EV_COVER(ev)) && lv == EV_HI(ev) && lv != EV_LO(ev);
}

static int flags_mutually_exclusive(int i, int j)
{
    const NpcDef *a = &NPCS[i], *b = &NPCS[j];
    if (a->when != WHEN_ANY && b->when != WHEN_ANY && a->when != b->when) return 1;
    if (a->show_flag && a->show_flag == b->hide_flag) return 1;
    if (b->show_flag && b->show_flag == a->hide_flag) return 1;
    if (a->event && b->event && a->event != b->event) return 1;
    return 0;
}

static void test_static_spawns_and_counters(void)
{
    int bad_bounds = 0, bad_cell = 0, bad_counter = 0;
    for (int i = 0; i < NPC_COUNT; i++) {
        const NpcDef *n = &NPCS[i];
        if (n->map >= MAP_COUNT || n->x >= MAPS[n->map].w || n->y >= MAPS[n->map].h) {
            printf("  NPC[%d] (%s) out of bounds on map %d at (%d,%d)\n",
                   i, n->name ? n->name : "?", n->map, n->x, n->y);
            bad_bounds++;
            continue;
        }
        if (n->fixture) continue;

        prepare_npc_context(i);
        int lv = elev_level_at(n->x, n->y, -1, n->facing);
        int on_top = npc_on_top(n, lv);
        int attr = cell_attr(n->x, n->y);
        int bad = 0;

        if (!on_top) {
            int forbid = A_SOLID | A_WATER | A_LEDGE | A_DOOR | A_EXIT | A_COUNTER | A_ICE | A_CURRENT;
            if (attr & forbid) bad = 1;
            int sub = 0;
            const DecorDef *dd = 0;
            if (decor_at(n->x, n->y, &sub, &dd) && (dd->solid & (1u << sub))) bad = 1;
        } else {
            if (travel_top_solid(n->x, n->y, lv)) bad = 1;
        }
        if (sign_at(n->x, n->y) >= 0 || warp_at(n->map, n->x, n->y) >= 0 ||
            item_ball_at(n->x, n->y) >= 0 || elev_is_stairs(n->x, n->y))
            bad = 1;

        if (bad) {
            printf("  NPC[%d] (%s) on %s (%d,%d) invalid cell attr=0x%x on_top=%d\n",
                   i, n->name ? n->name : "?", MAPS[n->map].name, n->x, n->y, attr, on_top);
            bad_cell++;
        }

        if (n->behavior == BEH_STILL) {
            int fx = n->x + DIR_DX[n->facing], fy = n->y + DIR_DY[n->facing];
            int facing_counter = (fx >= 0 && fy >= 0 && fx < map_w && fy < map_h &&
                                  (cell_attr(fx, fy) & A_COUNTER));
            if (facing_counter) {
                int cx = fx + DIR_DX[n->facing], cy = fy + DIR_DY[n->facing];
                if (cx < 0 || cy < 0 || cx >= map_w || cy >= map_h ||
                    (cell_attr(cx, cy) & (A_SOLID | A_WATER | A_LEDGE))) {
                    printf("  NPC[%d] (%s) on %s (%d,%d) faces counter toward blocked customer cell (%d,%d)\n",
                           i, n->name ? n->name : "?", MAPS[n->map].name, n->x, n->y, cx, cy);
                    bad_counter++;
                }
            } else {
                /* Check if adjacent to a counter while facing a solid wall/decor instead. */
                int adj_counter = 0;
                for (int d = 0; d < 4; d++) {
                    int ax = n->x + DIR_DX[d], ay = n->y + DIR_DY[d];
                    if (ax >= 0 && ay >= 0 && ax < map_w && ay < map_h &&
                        (cell_attr(ax, ay) & A_COUNTER))
                        adj_counter = 1;
                }
                if (adj_counter && fx >= 0 && fy >= 0 && fx < map_w && fy < map_h &&
                    (cell_attr(fx, fy) & A_SOLID)) {
                    printf("  NPC[%d] (%s) on %s (%d,%d) beside counter faces solid cell (%d,%d)\n",
                           i, n->name ? n->name : "?", MAPS[n->map].name, n->x, n->y, fx, fy);
                    bad_counter++;
                }
            }
        }
    }
    CHECK(bad_bounds == 0, "all NPCs spawn within map bounds");
    CHECK(bad_cell == 0, "all non-fixture NPCs spawn on walkable, hazard-free cells");
    CHECK(bad_counter == 0, "all counter-tending BEH_STILL NPCs face the walkable customer side");
}

static void test_overlaps_and_companion_kin(void)
{
    int overlap_count = 0, bad_kin = 0;

    /* Pairwise simultaneous visibility overlap check per map. */
    for (int m = 0; m < MAP_COUNT; m++) {
        fresh_game();
        map_load(m);
        for (int i = 0; i < NPC_COUNT; i++) {
            if (NPCS[i].map != m || NPCS[i].fixture) continue;
            for (int j = i + 1; j < NPC_COUNT; j++) {
                if (NPCS[j].map != m || NPCS[j].fixture) continue;
                if (NPCS[i].x != NPCS[j].x || NPCS[i].y != NPCS[j].y) continue;
                if (flags_mutually_exclusive(i, j)) continue;
                int li = elev_level_at(NPCS[i].x, NPCS[i].y, -1, NPCS[i].facing);
                int lj = elev_level_at(NPCS[j].x, NPCS[j].y, -1, NPCS[j].facing);
                if (li == lj) {
                    printf("  Overlap on %s (%d,%d): NPC[%d] (%s) and NPC[%d] (%s)\n",
                           MAPS[m].name, NPCS[i].x, NPCS[i].y,
                           i, NPCS[i].name ? NPCS[i].name : "?",
                           j, NPCS[j].name ? NPCS[j].name : "?");
                    overlap_count++;
                }
            }
        }
    }

    /* Companion kin placement check across visible states. */
    for (int i = 0; i < NPC_COUNT; i++) {
        if (NPCS[i].kin == NO_KIN) continue;
        prepare_npc_context(i);
        if (!npc_visible[i]) continue;
        if (!npc_kin[i].shown) {
            printf("  NPC[%d] (%s) companion kin not shown on %s\n",
                   i, NPCS[i].name ? NPCS[i].name : "?", MAPS[NPCS[i].map].name);
            bad_kin++;
            continue;
        }
        int kx = npc_kin[i].a.x, ky = npc_kin[i].a.y, klv = npc_kin[i].a.level;
        int dist = absi(kx - npc_state[i].x) + absi(ky - npc_state[i].y);
        int top = map_elevated && ec_walkable(EV_COVER(elev_at(kx, ky))) &&
                  klv == EV_HI(elev_at(kx, ky)) && klv != EV_LO(elev_at(kx, ky));
        int attr = cell_attr(kx, ky);
        int bad = (kx < 0 || ky < 0 || kx >= map_w || ky >= map_h || dist != 1 ||
                   klv != npc_state[i].level);
        if (!bad && !top && (attr & (A_SOLID | A_WATER | A_LEDGE | A_DOOR | A_EXIT | A_COUNTER | A_ICE | A_CURRENT)))
            bad = 1;
        if (!bad && top && travel_top_solid(kx, ky, klv))
            bad = 1;
        if (!bad && npc_at_lv(kx, ky, klv) >= 0)
            bad = 1;
        if (bad) {
            printf("  NPC[%d] (%s) companion kin invalid at (%d,%d) lv=%d on %s (attr=0x%x)\n",
                   i, NPCS[i].name ? NPCS[i].name : "?", kx, ky, klv, MAPS[NPCS[i].map].name, attr);
            bad_kin++;
        }
    }

    CHECK(overlap_count == 0, "no two simultaneously visible NPCs overlap on the same elevation");
    CHECK(bad_kin == 0, "every companion kin spawns on a valid adjacent walkable cell on the same elevation");
}

static void test_warden_sightlines(void)
{
    int bad_sight = 0;
    for (int i = 0; i < NPC_COUNT; i++) {
        const NpcDef *n = &NPCS[i];
        if (n->trainer == NO_TRAINER) continue;
        prepare_npc_context(i);
        if (!npc_visible[i]) continue;
        if (n->sight < 1) {
            printf("  Warden NPC[%d] (%s) on %s has sight=%d\n",
                   i, n->name ? n->name : "?", MAPS[n->map].name, n->sight);
            bad_sight++;
            continue;
        }
        int x = npc_state[i].x, y = npc_state[i].y, lv = npc_state[i].level;
        int reachable = 0;
        for (int k = 1; k <= n->sight; k++) {
            int nl, ek = elev_enter(x, y, lv, n->facing, &nl);
            if (ek == ELEV_BLOCK) break;
            int nx = x + DIR_DX[n->facing], ny = y + DIR_DY[n->facing];
            if (nx < 0 || ny < 0 || nx >= map_w || ny >= map_h) break;
            if (ek != ELEV_TOP && (cell_attr(nx, ny) & (A_SOLID | A_LEDGE | A_WATER))) break;
            if (ek == ELEV_TOP && travel_top_solid(nx, ny, nl)) break;
            if (npc_at_lv(nx, ny, nl) >= 0) break;
            int ki = npc_kin_at(nx, ny);
            if (ki >= 0 && npc_kin[ki].a.level == nl) break;
            reachable++;
            x = nx;
            y = ny;
            lv = nl;
        }
        if (reachable < 1) {
            printf("  Warden NPC[%d] (%s) on %s (%d,%d) dir=%d sight=%d sees 0 cells\n",
                   i, n->name ? n->name : "?", MAPS[n->map].name, n->x, n->y, n->facing, n->sight);
            bad_sight++;
        }
    }
    CHECK(bad_sight == 0, "every warden has sight >= 1 and >= 1 clear reachable sightline cell");
}

static void test_moving_npcs_and_runtime(void)
{
    int stuck_movers = 0;
    for (int i = 0; i < NPC_COUNT; i++) {
        const NpcDef *n = &NPCS[i];
        if (n->fixture) continue;
        if (n->behavior != BEH_WANDER && n->behavior != BEH_PACE_H && n->behavior != BEH_PACE_V)
            continue;
        prepare_npc_context(i);
        if (!npc_visible[i]) continue;
        int lv = npc_state[i].level;
        int valid = 0;
        for (int d = 0; d < 4; d++) {
            if (n->behavior == BEH_PACE_H && (d == DIR_UP || d == DIR_DOWN)) continue;
            if (n->behavior == BEH_PACE_V && (d == DIR_LEFT || d == DIR_RIGHT)) continue;
            int nx = n->x + DIR_DX[d], ny = n->y + DIR_DY[d], nl;
            if (absi(nx - n->x) > 2 || absi(ny - n->y) > 2) continue;
            int ek = elev_enter(n->x, n->y, lv, d, &nl);
            if (ek == ELEV_BLOCK || !cell_walkable_lv(nx, ny, nl, ek == ELEV_TOP)) continue;
            if (cell_attr(nx, ny) & (A_GRASS | A_EXIT | A_ICE | A_CURRENT)) continue;
            if (elev_hidden(nx, ny) || elev_is_stairs(nx, ny) || elev_is_stair_mouth(nx, ny) ||
                sign_at(nx, ny) >= 0 || warp_at(n->map, nx, ny) >= 0) continue;
            if (ny > 0 && (cell_attr(nx, ny - 1) & A_DOOR) && warp_at(n->map, nx, ny - 1) >= 0) continue;
            valid++;
        }
        if (valid < 1) {
            printf("  Mover NPC[%d] (%s) on %s (%d,%d) beh=%d has 0 valid steps\n",
                   i, n->name ? n->name : "?", MAPS[n->map].name, n->x, n->y, n->behavior);
            stuck_movers++;
        }
    }
    CHECK(stuck_movers == 0, "every wandering/pacing NPC has >= 1 valid movement tile");

    /* Runtime simulation: npcs_update never steps onto moving player, follower, signs, doors, or hazards. */
    fresh_game();
    give_starter();
    field_enter_map(MAP_TOWN, 20, 20, DIR_DOWN);
    settle();
    int bad_step = 0;
    for (int f = 0; f < 600; f++) {
        for (int i = 0; i < NPC_COUNT; i++) {
            if (NPCS[i].map == cur_map && npc_visible[i]) npc_state[i].timer = 0;
        }
        step((f % 32 < 16) ? KEY_RIGHT : KEY_LEFT);
        for (int i = 0; i < NPC_COUNT; i++) {
            if (NPCS[i].map != cur_map || !npc_visible[i] || NPCS[i].fixture) continue;
            const Actor *a = &npc_state[i];
            if (absi(a->x - NPCS[i].x) > 2 || absi(a->y - NPCS[i].y) > 2) bad_step++;
            if (a->x == player.x && a->y == player.y) bad_step++;
            if (follower_active() && a->x == follower.a.x && a->y == follower.a.y) bad_step++;
            if (sign_at(a->x, a->y) >= 0 || warp_at(cur_map, a->x, a->y) >= 0) bad_step++;
            if (cell_attr(a->x, a->y) & (A_SOLID | A_GRASS | A_EXIT | A_ICE | A_CURRENT)) bad_step++;
        }
    }
    CHECK(bad_step == 0, "npcs_update runtime avoids moving player, follower, signs, doors, and hazards");

    /* spot_update phase-1 safety when follower stands on the sightline after spot.active triggers. */
    int spot_tested = 0, spot_ok = 0;
    for (int i = 0; i < NPC_COUNT; i++) {
        if (NPCS[i].map != MAP_MEADOW || NPCS[i].trainer == NO_TRAINER || NPCS[i].sight < 2) continue;
        const NpcDef *w = &NPCS[i];
        int px = w->x + DIR_DX[w->facing] * 2;
        int py = w->y + DIR_DY[w->facing] * 2;
        int fx = w->x + DIR_DX[w->facing];
        int fy = w->y + DIR_DY[w->facing];
        fresh_game();
        give_starter();
        field_enter_map(w->map, px, py, DIR_BACK[w->facing]);
        if (!npc_visible[i]) continue;
        /* Place follower behind player first so check_spotting() triggers spot.active = 1. */
        follower.a.x = (s16)(px + DIR_DX[w->facing]);
        follower.a.y = (s16)(py + DIR_DY[w->facing]);
        follower.a.ox = follower.a.oy = 0;
        follower.a.moving = 0;
        follower.a.level = player.level;
        check_spotting();
        if (!spot.active || spot.npc != i) continue;
        /* Move follower directly onto the path between warden and player before phase 1 advances. */
        follower.a.x = (s16)fx;
        follower.a.y = (s16)fy;
        follower.a.ox = follower.a.oy = 0;
        follower.a.moving = 0;
        follower.a.level = player.level;
        int guard = 0;
        while (spot.active && guard < 240) {
            step(0);
            guard++;
        }
        int overlap = (follower.a.x == npc_state[i].x && follower.a.y == npc_state[i].y &&
                       follower.a.level == npc_state[i].level);
        spot_tested = 1;
        if (!spot.active && guard < 240 && !overlap &&
            !(follower.a.x == fx && follower.a.y == fy && npc_state[i].x == fx && npc_state[i].y == fy))
            spot_ok = 1;
        break;
    }
    CHECK(spot_tested && spot_ok,
          "spot_update phase-1 sidesteps follower on path without softlock or overlap");
}

static void test_viewport_oam_visibility(void)
{
    const int dense_maps[] = {
        MAP_TOWN, MAP_LUMEN, MAP_FOOTHILLS, MAP_BROOKMILL_TRAIL,
        MAP_HERON_FEN, MAP_CINDER_CROSSING, MAP_PORT_BRINE, MAP_REEDWICK
    };
    int missing_total = 0;
    for (unsigned m_idx = 0; m_idx < sizeof(dense_maps) / sizeof(dense_maps[0]); m_idx++) {
        int m = dense_maps[m_idx];
        fresh_game();
        gtime.minute = 12 * 60;
        flag_set(FLAG_STARTER);
        map_load(m);
        field_load_tileset();
        /* Sweep viewport anchors across dense NPC clusters on this map. */
        for (int i = 0; i < NPC_COUNT; i++) {
            if (NPCS[i].map != m || !npc_visible[i] || NPCS[i].fixture) continue;
            cam_x = clampi(npc_state[i].x * 16 + 8 - SCREEN_WIDTH / 2, 0,
                           map_w * 16 > SCREEN_WIDTH ? map_w * 16 - SCREEN_WIDTH : 0);
            cam_y = clampi(npc_state[i].y * 16 + 8 - SCREEN_HEIGHT / 2, 0,
                           map_h * 16 > SCREEN_HEIGHT ? map_h * 16 - SCREEN_HEIGHT : 0);
            player.x = -10;
            player.y = -10;
            oam_begin();
            field_draw_sprites();
            oam_end();

            int in_view = 0, rendered_npcs = 0, bad_shape = 0;
            for (int j = 0; j < NPC_COUNT; j++) {
                if (NPCS[j].map != m || !npc_visible[j] || NPCS[j].fixture) continue;
                int wx = npc_state[j].x * 16 + npc_state[j].ox;
                int wy = npc_state[j].y * 16 + npc_state[j].oy;
                int sx = wx - cam_x, sy = wy - cam_y;
                /* Same visibility envelope as spr_push for SQ16 drawn at (sx, sy - PERSON_Y_OFF). */
                if (sx > -16 && sx < SCREEN_WIDTH && sy - PERSON_Y_OFF > -16 && sy - PERSON_Y_OFF < SCREEN_HEIGHT)
                    in_view++;
            }
            for (int o = 0; o < oam_count; o++) {
                int tile = oam_shadow[o * 4 + 2] & 1023;
                if (field_is_npc_tile(tile)) {
                    u16 a0 = oam_shadow[o * 4 + 0], a1 = oam_shadow[o * 4 + 1];
                    if ((a0 >> 14) != 0 || (a1 >> 14) != 1) bad_shape++;
                    rendered_npcs++;
                }
            }
            if (rendered_npcs < in_view || bad_shape) {
                printf("  Map %s cam=(%d,%d): %d visible NPCs in view, %d rendered in OAM (bad_shape=%d)\n",
                       MAPS[m].name, cam_x, cam_y, in_view, rendered_npcs, bad_shape);
                missing_total++;
                break;
            }
        }
    }
    CHECK(missing_total == 0, "all visible non-fixture NPCs render in OAM (0 invisible solid NPCs)");
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    game_init();
    test_static_spawns_and_counters();
    test_overlaps_and_companion_kin();
    test_warden_sightlines();
    test_moving_npcs_and_runtime();
    test_viewport_oam_visibility();
    printf("npc audit: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
