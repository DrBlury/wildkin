/* Synthetic four-active battle-core checks. Route initiation and battle
 * presentation are tested separately when they are wired to this API. */
#include "harness.h"

static void test_order(void)
{
    BattleTurnChoice choices[4] = {
        { 0, 0, 70, 0 }, { 1, 1, 10, 0 },
        { 2, 0, 100, 0 }, { 3, 0, 70, 1 },
    };
    battle_order_choices(choices, 4);
    CHECK(choices[0].actor == 1 && choices[1].actor == 2 &&
          choices[2].actor == 3 && choices[3].actor == 0,
          "four distinct actors resolve by priority, speed and tie key");

    BattleTurnChoice even[4] = {
        { 0, 0, 50, 0 }, { 1, 0, 50, 0 },
        { 2, 0, 50, 0 }, { 3, 0, 50, 0 },
    };
    battle_order_choices(even, 4);
    CHECK(even[0].actor == 0 && even[1].actor == 1 &&
          even[2].actor == 2 && even[3].actor == 3,
          "exact ties retain deterministic input order");

    BattleTurnChoice singles[2] = { { 0, 0, 60, -1 }, { 1, 0, 60, 0 } };
    battle_order_choices(singles, 2);
    CHECK(singles[0].actor == 1, "single-bout losing tie acts second");
    singles[0] = (BattleTurnChoice){ 0, 0, 60, 1 };
    singles[1] = (BattleTurnChoice){ 1, 0, 60, 0 };
    battle_order_choices(singles, 2);
    CHECK(singles[0].actor == 0, "single-bout winning tie acts first");
}

static void test_targets(void)
{
    CHECK(battle_live_target(0, 3, 0xF) == 3 &&
          battle_live_target(2, 1, 0xF) == 1 &&
          battle_live_target(1, 2, 0xF) == 2 &&
          battle_live_target(3, 0, 0xF) == 0,
          "each actor can select either live opposing position");
    CHECK(battle_live_target(0, 1, 0xD) == 3 &&
          battle_live_target(1, 0, 0xE) == 2,
          "fainted chosen target redirects to the other opposing position");
    CHECK(battle_live_target(2, 0, 0x5) == -1 &&
          battle_live_target(3, 1, 0xA) == -1,
          "no living opponents skips safely rather than hitting an ally");
    CHECK(battle_live_target(4, 1, 0xF) == -1 &&
          battle_live_target(0, 2, 0xF) == 1,
          "invalid actor and teammate target cannot become hit targets");
}

static void pair_fixture(void)
{
    new_game();
    dialog_clear();
    game_mode = MODE_FIELD;
    for (int i = 0; i < 3; i++) {
        Monster m = monster_make(i == 0 ? SP_FLARIX : i == 1 ? SP_BUBBLIN : SP_THORNIP, 18);
        give_monster(&m);
    }
    battle_reset(BK_TRAINER);
    static const TrainerTeam first = { .name = "OAK", .count = 2,
        .species = { SP_GOLEMIT, SP_PUFFOWL }, .level = { 14, 14 }, .prize = 90 };
    static const TrainerTeam second = { .name = "ASH", .count = 2,
        .species = { SP_ZAPPET, SP_NIBBIT }, .level = { 14, 14 }, .prize = 110 };
    CHECK(battle_pair_setup(&first, &second), "two healthy allies allow independent paired teams");
    battle.state = BST_ACTION;
    battle.ev_count = 0;
}

static void test_pair_core(void)
{
    pair_fixture();
    CHECK(side_mon(0) == &party[0] && side_mon(2) == &party[1] &&
          side_mon(1) == &battle.team[0] && side_mon(3) == &battle.team2[0],
          "all four positions map to distinct active kin");
    int pp0 = side_mon(0)->pp[0], pp2 = side_mon(2)->pp[0];
    BattlePairAction invalid[2] = { { ACT_MOVE, 0, 1 }, { ACT_MOVE, MAX_MOVES, 3 } };
    CHECK(!battle_take_double_turn(invalid) && side_mon(0)->pp[0] == pp0 && battle.turn == 0,
          "invalid second choice does not consume first actor's turn or PP");
    BattlePairAction actions[2] = { { ACT_MOVE, 0, 3 }, { ACT_MOVE, 0, 1 } };
    CHECK(battle_take_double_turn(actions) && battle.turn == 1 &&
          side_mon(0)->pp[0] == pp0 - 1 && side_mon(2)->pp[0] == pp2 - 1,
          "both player kin consume their own PP on one shared turn");
    int actors = 0, valid = 1;
    for (int e = 0; e < battle.ev_count; e++) {
        BEvent *ev = &battle.ev[e];
        if (ev->type != EV_ANIM) continue;
        actors |= 1 << ev->side;
        if ((ev->side & 1) == (ev->target & 1) || ev->target > SIDE_ENEMY_2) valid = 0;
    }
    CHECK(actors == 15 && valid, "four actors each animate toward an opposing target");

    /* Drain the two independent opposing teams without playing the queued UI.
     * Both payouts are queued once only after the last kin on both teams. */
    battle.ev_count = 0;
    battle.team[0].hp = battle.team2[0].hp = 0;
    battle_pair_finish_turn();
    CHECK(battle.result == BR_NONE && battle.team_idx == 1 && battle.team_idx2 == 1,
          "both trainers independently replenish their fainted positions");
    battle.ev_count = 0;
    battle.team[1].hp = battle.team2[1].hp = 0;
    battle_pair_finish_turn();
    int prize_count = 0, amount = 0, xp_count = 0;
    for (int e = 0; e < battle.ev_count; e++) {
        if (battle.ev[e].type == EV_MONEY) { prize_count++; amount += battle.ev[e].a; }
        if (battle.ev[e].type == EV_XP) xp_count++;
    }
    CHECK(battle.result == BR_WIN && prize_count == 2 && amount == 200 && xp_count > 0,
          "winning both teams awards both prizes and kin XP in one bout");
    int event_count = battle.ev_count;
    battle_pair_finish_turn();
    CHECK(battle.result == BR_WIN && battle.ev_count == event_count,
          "completed bout does not repeat its result or rewards");
}

static void test_switch_status_and_loss(void)
{
    pair_fixture();
    battle.team[0].status = STATUS_SLP;
    battle.team[0].sleep_turns = 3;
    int sleeping_pp = side_mon(1)->pp[0];
    int other_pp = 0;
    for (int i = 0; i < MAX_MOVES; i++) other_pp += side_mon(3)->pp[i];
    BattlePairAction actions[2] = { { ACT_MOVE, 0, 1 }, { ACT_SWITCH, 2, 1 } };
    int accepted = battle_take_double_turn(actions);
    int remaining_pp = 0;
    for (int i = 0; i < MAX_MOVES; i++) remaining_pp += side_mon(3)->pp[i];
    CHECK(accepted && battle.ally2 == 2 &&
          side_mon(1)->pp[0] == sleeping_pp && remaining_pp == other_pp - 1,
          "switch spends one ally action; sleeping foe skips only its own action");
    int switched = 0, sent = 0;
    for (int e = 0; e < battle.ev_count; e++) {
        if (battle.ev[e].type == EV_WITHDRAW && battle.ev[e].side == SIDE_ALLY_2) switched++;
        if (battle.ev[e].type == EV_SEND_OUT && battle.ev[e].side == SIDE_ALLY_2 &&
            battle.ev[e].a == 2) sent++;
    }
    CHECK(switched == 1 && sent == 1, "secondary ally withdrawal and replacement retain actor identity");

    pair_fixture();
    for (int i = 0; i < party_count; i++) party[i].hp = 0;
    battle_pair_finish_turn();
    int prizes = 0;
    for (int e = 0; e < battle.ev_count; e++)
        if (battle.ev[e].type == EV_MONEY) prizes++;
    CHECK(battle.result == BR_LOSE && prizes == 0,
          "both allies dozing without reserves loses with neither warden prize");
}

static void test_live_retarget_and_replacement(void)
{
    pair_fixture();
    battle.team[0].hp = 0;
    BattlePairAction actions[2] = { { ACT_MOVE, 0, SIDE_ENEMY },
                                    { ACT_MOVE, 0, SIDE_ENEMY } };
    CHECK(battle_take_double_turn(actions), "one live opposing slot permits a shared four-position turn");
    int redirects = 0, reserved = 0;
    for (int e = 0; e < battle.ev_count; e++) {
        BEvent *ev = &battle.ev[e];
        if (ev->type == EV_ANIM && !(ev->side & 1) && ev->target == SIDE_ENEMY_2) redirects++;
        if (ev->type == EV_SEND_OUT && ev->side == SIDE_ENEMY && ev->a == 1) reserved++;
    }
    CHECK(redirects >= 2, "both ally moves retarget away from a dozing foe");
    CHECK(reserved == 1, "a fainted primary foe receives only its own replacement event");
}

static void test_auto_substitution(void)
{
    pair_fixture();
    party[1].hp = 0;
    battle_pair_finish_turn();
    int sent = 0;
    for (int e = 0; e < battle.ev_count; e++)
        if (battle.ev[e].type == EV_SEND_OUT && battle.ev[e].side == SIDE_ALLY_2 &&
            battle.ev[e].a == 2) sent++;
    CHECK(battle.ally2 == 2 && sent == 1 && battle.result == BR_NONE,
          "fainted second ally automatically draws an unoccupied reserve before next turn");
    pair_fixture();
    party[1].hp = party[2].hp = 0;
    battle_pair_finish_turn();
    CHECK(battle.result == BR_NONE && party[0].hp && !party[battle.ally2].hp,
          "without a reserve the first ally continues a two-versus-one bout");
}

static void test_item_actions(void)
{
    pair_fixture();
    party[0].hp = party[0].max_hp / 2;
    party[1].hp = party[1].max_hp / 2;
    bag[ITEM_TONIC] = 1;
    BattlePairAction actions[2] = {
        { ACT_ITEM, ITEM_TONIC, 1, 0 }, { ACT_ITEM, ITEM_TONIC, 3, 1 }
    };
    int hp0 = party[0].hp, hp1 = party[1].hp;
    CHECK(!battle_take_double_turn(actions) && battle.turn == 0 && bag[ITEM_TONIC] == 1 &&
          party[0].hp == hp0 && party[1].hp == hp1,
          "two ally items reject one shared bag charge atomically");
    bag[ITEM_TONIC] = 2;
    CHECK(battle_take_double_turn(actions) && bag[ITEM_TONIC] == 0,
          "both ally item charges resolve once on independent targets");
    int hp_events = 0, healed0 = 0, healed2 = 0;
    for (int e = 0; e < battle.ev_count; e++)
        if (battle.ev[e].type == EV_HP) {
            if (battle.ev[e].side == SIDE_ALLY) {
                hp_events++;
                if (battle.ev[e].a > hp0) healed0 = 1;
            }
            if (battle.ev[e].side == SIDE_ALLY_2) {
                hp_events++;
                if (battle.ev[e].a > hp1) healed2 = 1;
            }
        }
    CHECK(hp_events >= 2 && healed0 && healed2,
          "both ally item HP updates precede later enemy damage on correct actors");
}

static void test_pair_requirements(void)
{
    pair_fixture();
    battle.pair = 0;
    party[1].hp = party[2].hp = 0;
    static const TrainerTeam solo = { .name = "OAK", .count = 1,
        .species = { SP_GOLEMIT }, .level = { 14 } };
    CHECK(!battle_pair_setup(&solo, &solo) && !battle.pair,
          "one healthy ally refuses the pair instead of disguising a 1v2 bout");
}

static void test_meal_stages_and_undo(void)
{
    /* AUD-10: meal stages apply to both starting allies in 2v2 */
    pair_fixture();
    craft.meal = MEAL_CHILI + 1;
    craft.meal_bouts = 1;
    craft.meal_tier = RATE_PERFECT;
    battle_queue_intro();
    CHECK(battle.stages[SIDE_ALLY][STAT_ATK] == 2 && battle.stages[SIDE_ALLY][STAT_SPA] == 2 &&
          battle.stages[SIDE_ALLY_2][STAT_ATK] == 2 && battle.stages[SIDE_ALLY_2][STAT_SPA] == 2,
          "2v2 intro applies active meal stage buffs to both starting allied slots");
    craft.meal = 0;
    craft.meal_bouts = 0;
    craft.meal_tier = 0;

    /* AUD-11: KEY_B on pair_choice == 1 main action menu steps back cleanly to pair_choice == 0 */
    pair_fixture();
    pair_choice = 0;
    pair_choices[0] = (BattlePairAction){ ACT_SWITCH, 2, SIDE_ENEMY, 0 };
    pair_next_choice();
    CHECK(pair_choice == 1 && battle.cursor == 0 && battle.state == BST_ACTION,
          "advancing to second partner resets cursor cleanly");
    keys_prev = 0;
    keys_now = KEY_B;
    battle_action_input();
    keys_now = 0;
    CHECK(pair_choice == 0 && battle.cursor == 2 && battle.state == BST_ACTION &&
          pair_choices[0].kind == ACT_MOVE && pair_choices[0].slot == -1,
          "KEY_B at pair_choice == 1 steps back to pair_choice == 0 and restores cursor");

    /* If slot 0 fainted, KEY_B at pair_choice == 1 does not bounce into auto-skip loop */
    party[battle.ally].hp = 0;
    pair_choice = 1;
    keys_prev = 0;
    keys_now = KEY_B;
    battle_action_input();
    keys_now = 0;
    CHECK(pair_choice == 1, "KEY_B does not step back to a fainted slot 0");
}

static void test_pair_vfx_xp_and_menu_guards(void)
{
    /* AUD-12: fade checks disp[0..3] */
    pair_fixture();
    battle.disp[SIDE_ENEMY_2].fade = 12;
    oam_begin();
    battle_draw();
    oam_end();
    CHECK((REG_BLDALPHA >> 8) == 12 && (REG_BLDALPHA & 0xFF) == 4,
          "battle_draw computes max fade across all four pair actors");

    /* AUD-12: battle_draw_lines pair HUD bands + combined jolt */
    pair_fixture();
    battle.disp[SIDE_ENEMY].jolt = 0;
    battle.disp[SIDE_ENEMY_2].jolt = 9;
    battle.disp[SIDE_ALLY].jolt = 0;
    battle.disp[SIDE_ALLY_2].jolt = 7;
    battle_draw_lines();
    CHECK(oam_line_bg1[0] != 0 && oam_line_bg1[33] != 0 && oam_line_bg1[34] == 0 &&
          oam_line_bg1[80] != 0 && oam_line_bg1[114] != 0 && oam_line_bg1[115] == 0,
          "pair HUD scanline jolt targets foe (0..33) and ally (80..114) bands for secondary actors");

    /* AUD-12: award_xp names live ally2 when slot 0 fainted & dirties SIDE_ALLY_2 HUD */
    pair_fixture();
    party[battle.ally].hp = 0;
    battle.ev_count = 0;
    award_xp(side_mon(SIDE_ENEMY));
    int named_ally2 = 0, ev_xp_ally2 = 0;
    for (int i = 0; i < battle.ev_count; i++) {
        if (battle.ev[i].type == EV_TEXT &&
            strstr(battle.ev[i].text, kin_name(&party[battle.ally2]))) named_ally2 = 1;
        if (battle.ev[i].type == EV_XP && battle.ev[i].side == SIDE_ALLY_2 &&
            battle.ev[i].a == battle.ally2) ev_xp_ally2 = 1;
    }
    CHECK(named_ally2 && ev_xp_ally2,
          "award_xp names live ally2 and targets SIDE_ALLY_2 when slot 0 fainted");
    battle.hud_dirty = 0;
    for (int i = 0; i < battle.ev_count; i++) {
        if (battle.ev[i].type == EV_XP && battle.ev[i].a == battle.ally2) {
            BEvent ev = battle.ev[i];
            battle.ev_started = 0;
            bev_run(&ev);
            break;
        }
    }
    CHECK((battle.hud_dirty & (1 << SIDE_ALLY_2)) != 0,
          "EV_XP refreshes SIDE_ALLY_2 HUD bar");

    /* AUD-12: menu.c guards for PCTX_BATTLE_SWITCH, PCTX_BATTLE_FORCED, BAGCTX_BATTLE */
    pair_fixture();
    party_screen_open(PCTX_BATTLE_SWITCH, 0);
    pscr.cursor = battle.ally2;
    pscr.submenu[0] = "SHIFT";
    pscr.submenu_count = 1;
    party_submenu_choose(0);
    CHECK(game_mode == MODE_PARTY && pscr.state == PS_DIALOG,
          "PCTX_BATTLE_SWITCH refuses shifting to active ally2");
    dialog_clear();

    pair_choice = 1;
    pair_choices[0] = (BattlePairAction){ ACT_SWITCH, 2, SIDE_ENEMY, 0 };
    party_screen_open(PCTX_BATTLE_SWITCH, 0);
    pscr.cursor = 2;
    pscr.submenu[0] = "SHIFT";
    pscr.submenu_count = 1;
    party_submenu_choose(0);
    CHECK(game_mode == MODE_PARTY && pscr.state == PS_DIALOG,
          "PCTX_BATTLE_SWITCH refuses duplicate switch target already chosen by partner 1");
    dialog_clear();

    party[battle.ally].hp = 0;
    party_screen_open(PCTX_BATTLE_FORCED, 0);
    pscr.cursor = battle.ally2;
    keys_prev = 0;
    keys_now = KEY_A;
    party_screen_update();
    keys_now = 0;
    CHECK(game_mode == MODE_PARTY && pscr.state == PS_DIALOG,
          "PCTX_BATTLE_FORCED refuses already-active healthy partner");
    dialog_clear();

    bag[ITEM_LANTERN] = 2;
    bag_screen_open(BAGCTX_BATTLE);
    bag_use(ITEM_LANTERN);
    CHECK(game_mode == MODE_BAG && bscr.state == BS_DIALOG && bag[ITEM_LANTERN] == 2,
          "BAGCTX_BATTLE rejects IK_LANTERN cleanly in 2v2 bouts");
    dialog_clear();
    game_mode = MODE_FIELD;
}

static void test_interactive_pair_forced_reserve(void)
{
    /* AUD-13: 2+ healthy bench kin prompt interactive picker on pair faint */
    pair_fixture();
    Monster extra = monster_make(SP_ZAPPET, 18);
    give_monster(&extra);
    CHECK(party_count == 4, "four-kin party fixture ready");
    party[battle.ally2].hp = 0;
    battle.ev_count = 0;
    battle_pair_finish_turn();
    CHECK(battle.return_state == BST_FORCED && battle.ally2 == 1,
          "fainted ally with 2+ healthy reserves queues interactive forced picker");
    battle_play();
    battle_events_update();
    CHECK(game_mode == MODE_PARTY && pscr.ctx == PCTX_BATTLE_FORCED,
          "draining events opens PCTX_BATTLE_FORCED");
    pscr.cursor = 3;
    keys_prev = 0;
    keys_now = KEY_A;
    party_screen_update();
    keys_now = 0;
    CHECK(game_mode == MODE_BATTLE && battle.ally2 == 3 && side_mon(SIDE_ALLY_2)->hp > 0,
          "picking slot 3 sends out chosen reserve for fainted ally2");

    /* Double-faint with 2 healthy bench kin: picker for slot 0, auto-send last reserve for slot 2 */
    pair_fixture();
    give_monster(&extra);
    party[0].hp = party[1].hp = 0;
    battle.ev_count = 0;
    battle_pair_finish_turn();
    CHECK(battle.return_state == BST_FORCED, "double-faint with 2 reserves prompts picker");
    battle_play();
    battle_events_update();
    CHECK(game_mode == MODE_PARTY && pscr.ctx == PCTX_BATTLE_FORCED,
          "double-faint opens forced picker for first fainted ally");
    pscr.cursor = 3;
    keys_prev = 0;
    keys_now = KEY_A;
    party_screen_update();
    keys_now = 0;
    CHECK(game_mode == MODE_BATTLE && battle.ally == 3 && battle.ally2 == 2 &&
          side_mon(SIDE_ALLY)->hp > 0 && side_mon(SIDE_ALLY_2)->hp > 0,
          "picking first replacement auto-sends final remaining reserve to second fainted slot");

    /* G1-11: battle_pair_setup does not double-prefix titled foe_title2 */
    new_game();
    dialog_clear();
    game_mode = MODE_FIELD;
    Monster m0 = monster_make(SP_FLARIX, 18), m1 = monster_make(SP_BUBBLIN, 18);
    give_monster(&m0);
    give_monster(&m1);
    battle_reset(BK_TRAINER);
    static const TrainerTeam titled_first = { .name = "WARDEN OAK", .count = 1,
        .species = { SP_GOLEMIT }, .level = { 14 }, .prize = 90 };
    static const TrainerTeam titled_second = { .name = "WARDEN ASH", .count = 1,
        .species = { SP_ZAPPET }, .level = { 14 }, .prize = 110 };
    CHECK(battle_pair_setup(&titled_first, &titled_second) &&
          strcmp(battle.foe_title, "WARDEN OAK") == 0 &&
          strcmp(battle.foe_title2, "WARDEN ASH") == 0,
          "battle_pair_setup preserves already-titled foe_title and foe_title2");
}

static void test_new_pair_effects(void)
{
    /* EF_SPREAD hits both live opposing slots in 2v2 */
    pair_fixture();
    int hp1 = side_mon(SIDE_ENEMY)->hp, hp3 = side_mon(SIDE_ENEMY_2)->hp;
    battle.ev_count = 0;
    use_move(SIDE_ALLY, M_HYPER_VOICE);
    CHECK(side_mon(SIDE_ENEMY)->hp < hp1 && side_mon(SIDE_ENEMY_2)->hp < hp3,
          "EF_SPREAD damages both opposing slots in a 2v2 bout");

    /* EF_TEAM_BUFF boosts both allied slots in 2v2 */
    pair_fixture();
    battle.ev_count = 0;
    use_move(SIDE_ALLY, M_RALLY_HOWL);
    CHECK(battle.stages[SIDE_ALLY][STAT_ATK] == 1 && battle.stages[SIDE_ALLY_2][STAT_ATK] == 1 &&
          battle.stages[SIDE_ALLY][STAT_SPA] == 1 && battle.stages[SIDE_ALLY_2][STAT_SPA] == 1,
          "EF_TEAM_BUFF boosts both active allies in 2v2");

    /* EF_CLEANSE with stages > 0 cleanses and heals both active allies */
    pair_fixture();
    side_mon(SIDE_ALLY)->status = STATUS_PSN;
    side_mon(SIDE_ALLY_2)->status = STATUS_BRN;
    side_mon(SIDE_ALLY)->hp = side_mon(SIDE_ALLY)->max_hp / 2;
    side_mon(SIDE_ALLY_2)->hp = side_mon(SIDE_ALLY_2)->max_hp / 2;
    int a0 = side_mon(SIDE_ALLY)->hp, a2 = side_mon(SIDE_ALLY_2)->hp;
    battle.ev_count = 0;
    use_move(SIDE_ALLY, M_SPRING_BATH);
    CHECK(side_mon(SIDE_ALLY)->status == STATUS_NONE && side_mon(SIDE_ALLY_2)->status == STATUS_NONE &&
          side_mon(SIDE_ALLY)->hp > a0 && side_mon(SIDE_ALLY_2)->hp > a2,
          "team EF_CLEANSE cures and heals both active allies in 2v2");

    /* EF_GUARD blocks spread move on guarded foe while hitting unguarded foe */
    pair_fixture();
    use_move(SIDE_ENEMY, M_HUNKER_DOWN);
    hp1 = side_mon(SIDE_ENEMY)->hp;
    hp3 = side_mon(SIDE_ENEMY_2)->hp;
    use_move(SIDE_ALLY, M_HYPER_VOICE);
    CHECK(side_mon(SIDE_ENEMY)->hp == hp1 && side_mon(SIDE_ENEMY_2)->hp < hp3,
          "EF_GUARD protects its user from EF_SPREAD while the unguarded partner still takes damage");
}

int main(void)
{
    test_order();
    test_targets();
    test_pair_core();
    test_switch_status_and_loss();
    test_item_actions();
    test_auto_substitution();
    test_live_retarget_and_replacement();
    test_pair_requirements();
    test_meal_stages_and_undo();
    test_pair_vfx_xp_and_menu_guards();
    test_interactive_pair_forced_reserve();
    test_new_pair_effects();
    printf("%d failures\n", failures);
    return failures ? 1 : 0;
}
