/*
 * Bout checks for the expansion: the new moves match docs/EXPANSION.md 5
 * and resolve with the right effects, the 18x18 type chart equals the doc,
 * every animation kind finishes and draws, every battle scene loads, and
 * opt.battle_speed plays bouts faster without skipping a beat.
 */
#include "harness.h"

#include <stdlib.h>

/* ---------------- helpers ---------------- */

static int find_move(const char *name)
{
    for (int m = 0; m < MOVE_COUNT; m++)
        if (strcmp(MOVES[m].name, name) == 0) return m;
    return -1;
}

static int find_type(const char *name)
{
    for (int t = 0; t < TYPE_COUNT; t++)
        if (strcmp(TYPE_NAMES[t], name) == 0) return t;
    return -1;
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) n = 0;
    buf[n] = 0;
    fclose(f);
    return buf;
}

/* Trim spaces in place. */
static char *trim(char *s)
{
    while (*s == ' ') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\r')) *--e = 0;
    return s;
}

/* A fresh bout: ally (Lv la) against a wild foe (Lv lb), no intro, both
 * with a trait that never changes a bout (QUICK STUDY). */
static void bout(int a, int la, int b, int lb)
{
    new_game();
    dialog_clear();
    game_mode = MODE_FIELD;
    Monster m = monster_make(a, la);
    give_monster(&m);
    battle_start_wild(monster_make(b, lb));
    battle.state = BST_ACTION;
    battle.turn = 0;
    party[0].trait = TR_QUICK_STUDY;
    battle.team[0].trait = TR_QUICK_STUDY;
}

/* Reset both kin for another use of a move. */
static void rearm(void)
{
    Monster *a = &party[battle.ally], *d = &battle.team[battle.team_idx];
    a->hp = a->max_hp;
    d->hp = d->max_hp;
    a->status = d->status = STATUS_NONE;
    for (int s = 0; s < 2; s++) {
        battle.flinch[s] = 0;
        battle.guard[s] = 0;
        battle.guard_streak[s] = 0;
        battle.hit_this_turn[s] = 0;
        for (int i = 0; i < STAT_COUNT; i++) battle.stages[s][i] = 0;
    }
    battle.ev_count = 0;
}

/* Use `move` from the ally `n` times; count how often `pred` held after. */
typedef int (*Pred)(void);
static int trials(int move, int n, Pred pred)
{
    int hits = 0;
    for (int i = 0; i < n; i++) {
        rearm();
        use_move(SIDE_ALLY, move);
        hits += pred();
    }
    return hits;
}

static int p_foe_spe_down(void) { return battle.stages[SIDE_ENEMY][STAT_SPE] < 0; }
static int p_foe_def_down(void) { return battle.stages[SIDE_ENEMY][STAT_DEF] < 0; }
static int p_foe_spd_down(void) { return battle.stages[SIDE_ENEMY][STAT_SPD] < 0; }
static int p_foe_acc_down(void) { return battle.stages[SIDE_ENEMY][STAT_ACC] < 0; }
static int p_foe_asleep(void) { return battle.team[battle.team_idx].status == STATUS_SLP; }
static int p_foe_burned(void) { return battle.team[battle.team_idx].status == STATUS_BRN; }
static int p_foe_numb(void) { return battle.team[battle.team_idx].status == STATUS_NUMB; }
static int p_foe_frozen(void) { return battle.team[battle.team_idx].status == STATUS_FRZ; }
static int p_foe_flinch(void) { return battle.flinch[SIDE_ENEMY]; }

static int in_pct(int hits, int n, int lo, int hi)
{
    int pct = hits * 100 / n;
    return pct >= lo && pct <= hi;
}

/* ---------------- the move table against the doc ---------------- */

static void test_move_table(void)
{
    char *doc = read_file("docs/EXPANSION.md");
    CHECK(doc != NULL, "docs/EXPANSION.md can be read");
    if (!doc) return;
    char *sec = strstr(doc, "## 5. Moves");
    char *end = sec ? strstr(sec, "## 6.") : NULL;
    int rows = 0, ok = 1;
    for (char *line = sec; line && line < end; ) {
        char *nl = strchr(line, '\n');
        if (!nl) break;
        *nl = 0;
        if (line[0] == '|' && strncmp(line, "| move", 6) != 0 && strncmp(line, "| ---", 5) != 0) {
            char *col[8];
            int nc = 0;
            for (char *p = line + 1; nc < 8 && *p; ) {
                char *bar = strchr(p, '|');
                if (!bar) break;
                *bar = 0;
                col[nc++] = trim(p);
                p = bar + 1;
            }
            if (nc >= 7) {
                rows++;
                int m = find_move(col[0]);
                int type = find_type(col[1]);
                int cat = strcmp(col[2], "phys") == 0 ? CAT_PHYS : strcmp(col[2], "spec") == 0 ? CAT_SPEC : CAT_STATUS;
                int pow = col[3][0] == '-' ? 0 : atoi(col[3]);
                int acc = col[4][0] == '-' ? 0 : atoi(col[4]);
                int uses = atoi(col[5]);
                if (m < 0) {
                    ok = 0;
                    printf("     %s is not in the move table\n", col[0]);
                } else if (MOVES[m].type != type || MOVES[m].cat != cat || MOVES[m].power != pow ||
                           MOVES[m].acc != acc || MOVES[m].pp != uses || m < M_BONE_RATTLE) {
                    ok = 0;
                    printf("     %s differs from the doc\n", col[0]);
                }
            }
        }
        line = nl + 1;
    }
    CHECK(rows == M_FERAL_CLAW - M_BONE_RATTLE, "the doc lists all original expansion moves");
    CHECK(MOVE_COUNT == 260 && MOVE_COUNT - M_FERAL_CLAW == 130,
          "130 brand-new moves added on top of 130 existing -> 260 learnable moves");
    CHECK(ok, "every original expansion move's type, class, power, accuracy and uses match the doc");

    /* the 18x18 chart equals the doc's block */
    char *chart = strstr(doc, "          Be Bl Ti");
    int chart_ok = chart != NULL;
    if (chart) {
        char *line = strchr(chart, '\n') + 1;
        for (int atk = 0; atk < TYPE_COUNT && chart_ok; atk++) {
            char name[16];
            int k = 0;
            while (line[k] != ' ' && k < 15) name[k] = line[k], k++;
            name[k] = 0;
            if (find_type(name) != atk) {
                chart_ok = 0;
                printf("     chart row %d is %s\n", atk, name);
                break;
            }
            for (int def = 0; def < TYPE_COUNT; def++) {
                char c = line[10 + def * 3];
                char want = TYPE_CHART[atk][def];
                if (c != want) {
                    chart_ok = 0;
                    printf("     %s vs %s: doc '%c', game '%c'\n", TYPE_NAMES[atk], TYPE_NAMES[def], c, want);
                }
            }
            line = strchr(line, '\n') + 1;
        }
    }
    CHECK(chart_ok, "the 18x18 type chart equals the block in docs/EXPANSION.md");

    /* every new move has its own look: kind + particles unique among them */
    int unique = 1;
    for (int a = M_BONE_RATTLE; a < MOVE_COUNT; a++)
        for (int b = a + 1; b < MOVE_COUNT; b++)
            if (MOVES[a].anim == MOVES[b].anim && MOVES[a].fx == MOVES[b].fx && MOVES[a].fx2 == MOVES[b].fx2) {
                unique = 0;
                printf("     %s and %s look the same\n", MOVES[a].name, MOVES[b].name);
            }
    CHECK(unique, "every new move has its own animation recipe");
    free(doc);
}

/* ---------------- effects ---------------- */

static void test_effects(void)
{
    /* a sturdy neutral foe (BEAST takes every new type normally) */
    bout(SP_FLARIX, 40, SP_PRICKLET, 70);
    rng_seed(4242);

    rearm();
    use_move(SIDE_ALLY, M_SHROUD);
    CHECK(battle.stages[SIDE_ALLY][STAT_DEF] == 1 && battle.stages[SIDE_ALLY][STAT_SPD] == 1,
          "SHROUD raises DEFENSE and WILL");
    rearm();
    use_move(SIDE_ALLY, M_STEEL_SHELL);
    CHECK(battle.stages[SIDE_ALLY][STAT_DEF] == 2, "STEEL SHELL sharply raises DEFENSE");
    rearm();
    use_move(SIDE_ALLY, M_NEBULA_VEIL);
    CHECK(battle.stages[SIDE_ALLY][STAT_SPA] == 1 && battle.stages[SIDE_ALLY][STAT_SPD] == 1,
          "NEBULA VEIL raises FOCUS and WILL");
    rearm();
    use_move(SIDE_ALLY, M_WYRM_DANCE);
    CHECK(battle.stages[SIDE_ALLY][STAT_ATK] == 1 && battle.stages[SIDE_ALLY][STAT_SPE] == 1,
          "WYRM DANCE raises ATTACK and SPEED");
    rearm();
    use_move(SIDE_ALLY, M_THORN_WALL);
    CHECK(battle.stages[SIDE_ALLY][STAT_DEF] == 1 && battle.stages[SIDE_ALLY][STAT_SPD] == 1,
          "THORN WALL raises DEFENSE and WILL");

    /* foe stat moves (retry past a rare miss) */
    int ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_MAGNET_PULL);
        ok = battle.stages[SIDE_ENEMY][STAT_SPE] == -2;
    }
    CHECK(ok, "MAGNET PULL sharply lowers the foe's SPEED");
    ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_SNOWDRIFT);
        ok = battle.stages[SIDE_ENEMY][STAT_SPE] == -1 && battle.stages[SIDE_ENEMY][STAT_ACC] == -1;
    }
    CHECK(ok, "SNOWDRIFT lowers the foe's SPEED and ACCURACY");
    ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_TARNISH);
        ok = battle.stages[SIDE_ENEMY][STAT_ATK] == -1;
    }
    CHECK(ok, "TARNISH lowers the foe's ATTACK");
    ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_STARDUST);
        ok = battle.stages[SIDE_ENEMY][STAT_ACC] == -1;
    }
    CHECK(ok, "STARDUST lowers the foe's ACCURACY");
    ok = 0;
    for (int i = 0; i < 20 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_LULLABY);
        ok = p_foe_asleep();
    }
    CHECK(ok, "LULLABY puts the foe to sleep");
    ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_SNARL);
        ok = battle.stages[SIDE_ENEMY][STAT_SPA] == -1;
    }
    CHECK(ok, "SNARL lowers the foe's FOCUS");

    /* self drops after the hit */
    rearm();
    use_move(SIDE_ALLY, M_HEIRLOOM);
    CHECK(battle.stages[SIDE_ALLY][STAT_DEF] == -1 && battle.stages[SIDE_ALLY][STAT_SPD] == -1,
          "HEIRLOOM lowers the user's DEFENSE and WILL");
    ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_SUPERNOVA);
        ok = battle.stages[SIDE_ALLY][STAT_SPA] == -2;
    }
    CHECK(ok, "SUPERNOVA harshly lowers the user's FOCUS");

    /* healing, draining, recoil */
    rearm();
    party[0].hp = party[0].max_hp / 4;
    int before = party[0].hp;
    use_move(SIDE_ALLY, M_LAST_RITES);
    CHECK(party[0].hp == before + party[0].max_hp / 2, "LAST RITES restores half the user's HP");
    int drained = 1;
    for (int k = 0; k < 2; k++) {
        int mv = k ? M_MOONBEAM : M_MARROW_SIP;
        rearm();
        party[0].hp = party[0].max_hp / 4;
        before = party[0].hp;
        use_move(SIDE_ALLY, mv);
        int dealt = battle.team[0].max_hp - battle.team[0].hp;
        if (dealt > 0 && party[0].hp != before + (dealt / 2 > 0 ? dealt / 2 : 1)) drained = 0;
    }
    CHECK(drained, "MARROW SIP and MOONBEAM heal by half the damage dealt");
    rearm();
    use_move(SIDE_ALLY, M_COMET_DASH);
    int dealt = battle.team[0].max_hp - battle.team[0].hp;
    CHECK(dealt > 0 && party[0].max_hp - party[0].hp == (dealt / 3 > 0 ? dealt / 3 : 1),
          "COMET DASH hurts the user by a third of the damage");

    /* multi-hit */
    int lo = 9, hi = 0;
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 40; i++) {
            rearm();
            use_move(SIDE_ALLY, k ? M_RIVET_SHOT : M_TRINKET_TOSS);
            int n = 0;
            for (int e = 0; e < battle.ev_count; e++)
                if (battle.ev[e].type == EV_HIT && battle.ev[e].side == SIDE_ENEMY) n++;
            if (n == 0) continue;   /* missed */
            if (n < lo) lo = n;
            if (n > hi) hi = n;
        }
    CHECK(lo == 2 && hi >= 4 && hi <= 5, "TRINKET TOSS and RIVET SHOT hit 2 to 5 times");

    /* CURSED CURIO doubles on a troubled foe */
    Monster *d = &battle.team[0];
    d->status = STATUS_NONE;
    int plain = calc_damage(&party[0], battle.stages[0], d, battle.stages[1], M_CURSED_CURIO, 0, 100).damage;
    d->status = STATUS_BRN;
    int punished = calc_damage(&party[0], battle.stages[0], d, battle.stages[1], M_CURSED_CURIO, 0, 100).damage;
    d->status = STATUS_NONE;
    CHECK(punished >= plain * 2 - 2 && punished <= plain * 2 + 2, "CURSED CURIO is twice as strong on a troubled foe");

    /* perfect-strike moves are marked */
    CHECK(MOVES[M_GILDED_GLEAM].effect == EF_HIGHCRIT && MOVES[M_GEAR_GRIND].effect == EF_HIGHCRIT &&
          MOVES[M_CROSSWIND].effect == EF_HIGHCRIT && MOVES[M_SHADE_CUT].effect == EF_HIGHCRIT,
          "GILDED GLEAM, GEAR GRIND, CROSSWIND and SHADE CUT often strike perfectly");

    /* chance effects land about as often as the doc says */
    int n = 400;
    CHECK(in_pct(trials(M_GRAVE_CHILL, n, p_foe_spe_down), n, 12, 30), "GRAVE CHILL lowers SPEED about 20% of the time");
    CHECK(in_pct(trials(M_OSSIFY, n, p_foe_def_down), n, 20, 40), "OSSIFY lowers DEFENSE about 30% of the time");
    CHECK(in_pct(trials(M_DEATH_KNELL, n, p_foe_asleep), n, 10, 28), "DEATH KNELL puts the foe to sleep about 20% of the time");
    CHECK(in_pct(trials(M_BONE_RATTLE, n, p_foe_flinch), n, 4, 17), "BONE RATTLE makes the foe flinch about 10% of the time");
    CHECK(in_pct(trials(M_CHEST_CHOMP, n, p_foe_flinch), n, 11, 28), "CHEST CHOMP makes the foe flinch about 20% of the time");
    CHECK(in_pct(trials(M_METEOR_FALL, n, p_foe_flinch), n, 10, 28), "METEOR FALL makes the foe flinch about 20% of the time");
    CHECK(in_pct(trials(M_POLTERGUST, n, p_foe_numb), n, 4, 17), "POLTERGUST numbs about 10% of the time");
    CHECK(in_pct(trials(M_ARC_FLASH, n, p_foe_numb), n, 12, 30), "ARC FLASH numbs about 20% of the time");
    CHECK(in_pct(trials(M_FORGE_FLASH, n, p_foe_burned), n, 4, 17), "FORGE FLASH burns about 10% of the time");
    CHECK(in_pct(trials(M_EMBER_STORM, n, p_foe_burned), n, 11, 30), "EMBER STORM burns about 20% of the time");
    CHECK(in_pct(trials(M_LODE_BEAM, n, p_foe_spd_down), n, 4, 17), "LODE BEAM lowers WILL about 10% of the time");
    CHECK(in_pct(trials(M_ACID_SPIT, n, p_foe_spd_down), n, 20, 40), "ACID SPIT lowers WILL about 30% of the time");
    CHECK(in_pct(trials(M_MUON_RAIN, n, p_foe_def_down), n, 4, 17), "MUON RAIN lowers DEFENSE about 10% of the time");
    CHECK(in_pct(trials(M_SANDBLAST, n, p_foe_acc_down), n, 11, 30), "SANDBLAST lowers ACCURACY about 20% of the time");

    /* priority: IRON TAP and COUNTERJAB go before a faster foe */
    int first = 1;
    for (int k = 0; k < 2; k++) {
        bout(SP_GOLEMIT, 30, SP_PUFFOWL, 30);
        party[0].moves[0] = k ? M_COUNTERJAB : M_IRON_TAP;
        party[0].pp[0] = 10;
        battle.ev_count = 0;
        battle_player_move(0);
        int ally = -1, foe = -1;
        for (int e = 0; e < battle.ev_count; e++) {
            if (battle.ev[e].type != EV_ANIM) continue;
            if (battle.ev[e].side == SIDE_ALLY && ally < 0) ally = e;
            if (battle.ev[e].side == SIDE_ENEMY && foe < 0) foe = e;
        }
        if (ally < 0 || (foe >= 0 && foe < ally)) first = 0;
    }
    CHECK(first, "IRON TAP and COUNTERJAB strike first");

    /* poison can't touch the dead or iron */
    int immune = 1;
    for (int s = 0; s < SP_COUNT; s++) {
        if (!species_has_type(s, T_HOLLOW) && !species_has_type(s, T_METAL)) continue;
        Monster m = monster_make(s, 10);
        if (!status_immune(&m, STATUS_PSN)) immune = 0;
    }
    CHECK(immune, "HOLLOW and METAL kin can't be poisoned");
    battle.ev_count = 0;

    /* ---- new tactical effects (130-move expansion) ---- */
    /* EF_GUARD (plain, thorny, mirror) + EF_PIERCE breaking guard & DEF boosts */
    bout(SP_FLARIX, 40, SP_PRICKLET, 70);
    rearm();
    battle.guard_streak[SIDE_ENEMY] = 0;
    use_move(SIDE_ENEMY, M_HUNKER_DOWN);
    CHECK(battle.guard[SIDE_ENEMY] == 1, "HUNKER DOWN sets plain guard");
    int hp_before = battle.team[0].hp;
    use_move(SIDE_ALLY, M_BONK);
    CHECK(battle.team[0].hp == hp_before, "plain guard blocks normal attacks");
    use_move(SIDE_ALLY, M_GUARD_BREAK);
    CHECK(battle.team[0].hp < hp_before, "EF_PIERCE breaks straight through EF_GUARD");

    rearm();
    battle.guard_streak[SIDE_ENEMY] = 0;
    use_move(SIDE_ENEMY, M_BRIAR_GUARD);
    int ally_hp0 = party[0].hp;
    use_move(SIDE_ALLY, M_BONK);
    CHECK(battle.team[0].hp == battle.team[0].max_hp && party[0].hp < ally_hp0,
          "thorny guard blocks the blow and damages physical attackers");

    rearm();
    battle.guard_streak[SIDE_ENEMY] = 0;
    use_move(SIDE_ENEMY, M_MIRROR_WARD);
    use_move(SIDE_ALLY, M_BONK);
    CHECK(battle.team[0].hp == battle.team[0].max_hp && battle.stages[SIDE_ENEMY][STAT_SPD] == 1,
          "mirror guard blocks the blow and raises the defender's WILL");

    /* EF_PIERCE ignores positive DEF stages + always-crit variant (ION LANCE / STAR LANCE) */
    rearm();
    battle.stages[SIDE_ENEMY][STAT_DEF] = 4;
    int pierce_hi = calc_damage(&party[0], battle.stages[0], &battle.team[0], battle.stages[1], M_GUARD_BREAK, 0, 100).damage;
    battle.stages[SIDE_ENEMY][STAT_DEF] = 0;
    int pierce_zero = calc_damage(&party[0], battle.stages[0], &battle.team[0], battle.stages[1], M_GUARD_BREAK, 0, 100).damage;
    CHECK(pierce_hi == pierce_zero && pierce_hi > 0, "EF_PIERCE ignores foe's positive DEF stages");
    rearm();
    use_move(SIDE_ALLY, M_STAR_LANCE);
    int saw_crit = 0;
    for (int e = 0; e < battle.ev_count; e++)
        if (battle.ev[e].type == EV_ANIM && (battle.ev[e].b & HITF_CRIT)) saw_crit = 1;
    CHECK(saw_crit, "STAR LANCE (EF_PIERCE param 1) always lands a perfect strike");

    /* EF_CLEANSE cures status, resets negative stages, and heals */
    rearm();
    party[0].status = STATUS_PSN;
    battle.stages[SIDE_ALLY][STAT_ATK] = -2;
    battle.stages[SIDE_ALLY][STAT_DEF] = 2;
    party[0].hp = party[0].max_hp / 2;
    int hp_pre = party[0].hp;
    use_move(SIDE_ALLY, M_SHAKE_OFF);
    CHECK(party[0].status == STATUS_NONE && battle.stages[SIDE_ALLY][STAT_ATK] == 0 &&
          battle.stages[SIDE_ALLY][STAT_DEF] == 2 && party[0].hp > hp_pre,
          "EF_CLEANSE cures status, clears negative stages, keeps boosts, and heals");

    /* EF_REVENGE doubles damage if user was hit earlier this turn */
    rearm();
    battle.hit_this_turn[SIDE_ALLY] = 0;
    use_move(SIDE_ALLY, M_HEAVY_STOMP);
    int normal_dmg = battle.team[0].max_hp - battle.team[0].hp;
    rearm();
    battle.hit_this_turn[SIDE_ALLY] = 1;
    use_move(SIDE_ALLY, M_HEAVY_STOMP);
    int revenge_dmg = battle.team[0].max_hp - battle.team[0].hp;
    CHECK(revenge_dmg >= normal_dmg * 3 / 2, "EF_REVENGE deals doubled damage after taking a hit");

    /* EF_EXECUTION doubles power at <= 50% foe HP */
    rearm();
    battle.team[0].hp = battle.team[0].max_hp;
    int exec_full = calc_damage(&party[0], 0, &battle.team[0], 0, M_APEX_FANG, 0, 100).damage;
    battle.team[0].hp = battle.team[0].max_hp / 2;
    int exec_half = calc_damage(&party[0], 0, &battle.team[0], 0, M_APEX_FANG, 0, 100).damage;
    CHECK(exec_half >= exec_full * 2 - 2, "EF_EXECUTION doubles power at half HP or less");

    /* EF_STAT_SCALE: DEF-scaling, user boosts, foe boosts */
    rearm();
    party[0].stat[STAT_ATK] = 50;
    party[0].stat[STAT_DEF] = 120;
    int def_dmg = calc_damage(&party[0], 0, &battle.team[0], 0, M_BODY_PRESS, 0, 100).damage;
    party[0].stat[STAT_DEF] = 50;
    int low_def_dmg = calc_damage(&party[0], 0, &battle.team[0], 0, M_BODY_PRESS, 0, 100).damage;
    CHECK(def_dmg > low_def_dmg * 2 - 2, "EF_STAT_SCALE(0) uses DEFENSE instead of ATTACK");
    int res0 = calc_damage(&party[0], battle.stages[0], &battle.team[0], battle.stages[1], M_RESONANCE, 0, 100).damage;
    battle.stages[SIDE_ALLY][STAT_DEF] = 2;
    battle.stages[SIDE_ALLY][STAT_SPE] = 2;
    int res4 = calc_damage(&party[0], battle.stages[0], &battle.team[0], battle.stages[1], M_RESONANCE, 0, 100).damage;
    CHECK(res4 > res0 * 2, "EF_STAT_SCALE(1) scales with user's positive stat boosts");
    battle.stages[SIDE_ALLY][STAT_DEF] = battle.stages[SIDE_ALLY][STAT_SPE] = 0;
    Monster rock_foe = monster_make(SP_GOLEMIT, 70);
    int hub0 = calc_damage(&party[0], battle.stages[0], &rock_foe, battle.stages[1], M_FOUL_SNARE, 0, 100).damage;
    battle.stages[SIDE_ENEMY][STAT_ATK] = 3;
    int hub3 = calc_damage(&party[0], battle.stages[0], &rock_foe, battle.stages[1], M_FOUL_SNARE, 0, 100).damage;
    CHECK(hub3 > hub0 * 3 / 2, "EF_STAT_SCALE(2) punishes foe's positive stat boosts");

    /* EF_SIPHON_STAT, EF_RISK_BOOST, EF_DISPEL */
    rearm();
    use_move(SIDE_ALLY, M_STATIC_SIPHON);
    CHECK(battle.stages[SIDE_ENEMY][STAT_SPE] == -1 && battle.stages[SIDE_ALLY][STAT_SPE] == 1,
          "EF_SIPHON_STAT steals a stat stage from the foe");
    rearm();
    use_move(SIDE_ALLY, M_STOKE_FIRE);
    CHECK(battle.stages[SIDE_ALLY][STAT_ATK] == 2 && battle.stages[SIDE_ALLY][STAT_SPA] == 2 &&
          battle.stages[SIDE_ALLY][STAT_DEF] == -1 && battle.stages[SIDE_ALLY][STAT_SPD] == -1,
          "EF_RISK_BOOST sharply boosts offense while dropping defenses");
    battle.stages[SIDE_ENEMY][STAT_ATK] = 3;
    use_move(SIDE_ALLY, M_CLEAR_RIME);
    CHECK(battle.stages[SIDE_ALLY][STAT_ATK] == 0 && battle.stages[SIDE_ENEMY][STAT_ATK] == 0,
          "EF_DISPEL(1) resets every active battler's stat stages");
    battle.stages[SIDE_ENEMY][STAT_DEF] = 4;
    battle.stages[SIDE_ALLY][STAT_ATK] = 2;
    use_move(SIDE_ALLY, M_PULSE_BARK);
    CHECK(battle.stages[SIDE_ENEMY][STAT_DEF] == 0 && battle.stages[SIDE_ALLY][STAT_ATK] == 2,
          "EF_DISPEL(0) wipes only the target's stat stages");
    battle.ev_count = 0;
}

/* ---------------- the RUNE set ---------------- */

static void test_rune_moves(void)
{
    bout(SP_FLARIX, 40, SP_PRICKLET, 70);
    rng_seed(1717);
    int ok = 0;
    for (int i = 0; i < 10 && !ok; i++) {
        rearm();
        use_move(SIDE_ALLY, M_SIGIL_SNARE);
        ok = battle.stages[SIDE_ENEMY][STAT_SPE] == -2;
    }
    CHECK(ok, "SIGIL SNARE sharply lowers the foe's SPEED");
    rearm();
    use_move(SIDE_ALLY, M_ALGIZ_WARD);
    CHECK(battle.stages[SIDE_ALLY][STAT_DEF] == 1 && battle.stages[SIDE_ALLY][STAT_SPD] == 1,
          "ALGIZ WARD raises DEFENSE and WILL");
    rearm();
    use_move(SIDE_ALLY, M_RAIDO_RUSH);
    int dealt = battle.team[0].max_hp - battle.team[0].hp;
    CHECK(dealt > 0 && battle.stages[SIDE_ALLY][STAT_SPE] == 1, "RAIDO RUSH hits and raises the user's SPEED");
    rearm();
    party[0].hp = party[0].max_hp / 4;
    int before = party[0].hp;
    use_move(SIDE_ALLY, M_RUNE_SIPHON);
    dealt = battle.team[0].max_hp - battle.team[0].hp;
    CHECK(dealt > 0 && party[0].hp == before + (dealt / 2 > 0 ? dealt / 2 : 1), "RUNE SIPHON heals by half the damage");
    CHECK(MOVES[M_THURS_SPIKE].effect == EF_HIGHCRIT, "THURS SPIKE often strikes perfectly");
    int n = 400;
    CHECK(in_pct(trials(M_KENAZ_FLARE, n, p_foe_burned), n, 4, 17), "KENAZ FLARE burns about 10% of the time");
    CHECK(in_pct(trials(M_SOWILO_BEAM, n, p_foe_burned), n, 4, 17), "SOWILO BEAM burns about 10% of the time");
    CHECK(in_pct(trials(M_ISA_SEAL, n, p_foe_frozen), n, 4, 17), "ISA SEAL freezes about 10% of the time");
    battle.ev_count = 0;

    /* every RUNE animation, from both sides, stays inside the frame's budget */
    opt.battle_anims = 1;
    int spr_ok = 1, aff_ok = 1;
    for (int kind = AK_RUNE_BOLT; kind < AK_COUNT; kind++) {
        int mv = -1;
        for (int m = 0; m < MOVE_COUNT && mv < 0; m++)
            if (MOVES[m].anim == kind) mv = m;
        for (int side = 0; side < 2 && mv >= 0; side++) {
            anim_clear();
            anim_start(mv, side, HITF_LAST);
            for (int f = 0; f < 400 && anim_busy(); f++) {
                oam_begin();
                anim_update();
                if (oam_count > 96) spr_ok = 0;
                if (oam_affine_count > 28) aff_ok = 0;
                oam_end();
            }
        }
    }
    CHECK(spr_ok, "RUNE animations leave room in OAM for the kin and the panels");
    CHECK(aff_ok, "RUNE animations leave affine matrices for the kin");
    anim_clear();
}

/* ---------------- animations ---------------- */

static int run_anim(int max, int *sprites)
{
    int f = 0;
    *sprites = 0;
    while (anim_busy() && f < max) {
        oam_begin();
        anim_update();
        *sprites += oam_count;
        oam_end();
        f++;
    }
    return f;
}

static void test_animations(void)
{
    bout(SP_FLARIX, 30, SP_GOLEMIT, 30);
    opt.battle_anims = 1;
    /* every kind: finishes, draws something and lands its impact */
    int finish = 1, draws = 1, lands = 1, covered = 1;
    for (int kind = AK_RATTLE; kind < AK_COUNT; kind++) {
        int mv = -1;
        for (int m = 0; m < MOVE_COUNT && mv < 0; m++)
            if (MOVES[m].anim == kind) mv = m;
        if (mv < 0) {
            covered = 0;
            printf("     kind %d has no move\n", kind);
            continue;
        }
        for (int m = 0; m < MOVE_COUNT; m++) {
            if (MOVES[m].anim != kind) continue;
            for (int side = 0; side < 2; side++) {
                anim_clear();
                battle.impacted = 0;
                anim_start(m, side, HITF_LAST);
                int spr, f = run_anim(400, &spr);
                if (f >= 400 || f < 20) {
                    finish = 0;
                    printf("     %s: %d frames\n", MOVES[m].name, f);
                }
                if (spr < f) {
                    draws = 0;
                    printf("     %s draws only %d sprites in %d frames\n", MOVES[m].name, spr, f);
                }
                if (MOVES[m].cat != CAT_STATUS && !battle.impacted) {
                    lands = 0;
                    printf("     %s never lands its blow\n", MOVES[m].name);
                }
            }
        }
    }
    CHECK(covered, "every new animation kind is used by a move");
    CHECK(finish, "every new animation kind finishes");
    CHECK(draws, "every new animation kind draws its particles");
    CHECK(lands, "every new attack animation lands an impact");

    /* the legend's arrival finishes */
    anim_clear();
    anim_start_legend(SIDE_ENEMY);
    int spr, f = run_anim(400, &spr);
    CHECK(f < 400 && spr > 0, "the legend intro animation finishes");

    /* a step that is not shown pushes no sprites but still advances */
    anim_clear();
    anim_start(M_SHROUD, SIDE_ALLY, HITF_NODMG | HITF_LAST);
    for (int i = 0; i < 20; i++) {
        oam_begin();
        anim_update();
        oam_end();
    }
    int t0 = anim.t;
    oam_begin();
    anim_nodraw = 1;
    anim_update();
    anim_nodraw = 0;
    int hidden = oam_count;
    oam_end();
    CHECK(hidden == 0 && anim.t == t0 + 1, "a hidden animation step draws nothing and advances one frame");
    anim_clear();
}

/* ---------------- scenes ---------------- */

static void test_scenes(void)
{
    CHECK(BBG_SCENE_COUNT == BSCENE_COUNT, "every BSCENE_* has a painted background");
    int ok = 1;
    for (int sc = 0; sc < BSCENE_COUNT; sc++) {
        battle.scene = sc;
        memset((void *)VRAM_SCENE_TILES, 0, 32 * 16);
        battle_load_scene();
        const BattleSceneArt *a = &bbg_scenes[sc < BBG_SCENE_COUNT ? sc : BBG_SCENE_COUNT - 1];
        int tiles_ok = a->tile_count > 1 && a->tile_count <= 500;
        int colours = 0;
        for (int b = 0; b < 4; b++)
            for (int i = 1; i < 16; i++) colours += scene_pal[b][i] != 0;
        u32 sum = 0;
        for (int i = 0; i < 8 * 16; i++) sum |= VRAM_SCENE_TILES[8 + i];
        if (!tiles_ok || colours < 6 || !sum) {
            ok = 0;
            printf("     scene %d: %d tiles, %d colours\n", sc, a->tile_count, colours);
        }
    }
    CHECK(ok, "every battle scene loads its tiles, map and colours");
}

/* ---------------- speed ---------------- */

/* Frames from choosing the first move until the menu comes back. */
static int timed_turn(int speed)
{
    rng_seed(99);
    bout(SP_FLARIX, 30, SP_GOLEMIT, 30);
    opt.battle_speed = (u8)speed;
    for (int side = 0; side < 2; side++) {
        disp_sync(side);
        battle.disp[side].visible = 1;
    }
    battle.ev_count = 0;
    battle.state = BST_ACTION;
    rng_seed(99);   /* the same turn at both speeds, whatever bout() drew */
    battle_player_move(0);
    battle_play();
    int f = 0;
    while (f < 4000 && game_mode == MODE_BATTLE && battle.state != BST_ACTION && battle.state != BST_MOVES) {
        step((f & 7) == 0 ? KEY_A : 0);
        f++;
    }
    return f;
}

/* Frames of a wild bout's intro, from the wipe to the menu. */
static int timed_intro(int speed)
{
    new_game();
    dialog_clear();
    game_mode = MODE_FIELD;
    Monster m = monster_make(SP_FLARIX, 20);
    give_monster(&m);
    opt.battle_speed = (u8)speed;
    rng_seed(77);
    battle_start_wild(monster_make(SP_GOLEMIT, 12));
    int f = 0;
    while (f < 4000 && game_mode == MODE_BATTLE && battle.state != BST_ACTION) {
        step((f & 7) == 0 ? KEY_A : 0);
        f++;
    }
    return f;
}

static void test_speed(void)
{
    int slow = timed_turn(0), fast = timed_turn(1);
    printf("     one turn: %d frames normal, %d fast\n", slow, fast);
    CHECK(slow < 4000 && fast < 4000, "a turn plays through at both speeds");
    CHECK(fast * 100 < slow * 75, "battle speed plays a turn in well under 3/4 of the frames");
    int is = timed_intro(0), ifast = timed_intro(1);
    printf("     intro: %d frames normal, %d fast\n", is, ifast);
    CHECK(ifast < is, "battle speed shortens the intro");

    /* the fast mode lands every impact of a multi-hit animation */
    opt.battle_speed = 1;
    bout(SP_FLARIX, 30, SP_GOLEMIT, 30);
    anim_clear();
    anim_start(M_DEATH_KNELL, SIDE_ALLY, HITF_LAST);
    int impacts = 0, f = 0;
    while (anim_busy() && f < 400) {
        oam_begin();
        int before = anim.last_impact;
        anim_nodraw = 1;
        anim_update();
        anim_nodraw = 0;
        if (anim.last_impact != before) impacts++;
        before = anim.last_impact;
        anim_update();
        if (anim.last_impact != before) impacts++;
        oam_end();
        f++;
    }
    CHECK(impacts == MOVES[M_DEATH_KNELL].count, "fast mode still fires every toll of DEATH KNELL");
    opt.battle_speed = 0;
    anim_clear();
}

static void test_aud06_aud09_aud12_single(void)
{
    /* AUD-06: money cap unified to 9999999 */
    bout(SP_FLARIX, 20, SP_NIBBIT, 5);
    money = 1500000;
    battle.ev_count = 0;
    bev_push(EV_MONEY, 0, 5000, 0);
    battle_play();
    battle_events_update();
    CHECK(money == 1505000, "winning a bout above 1,000,000c never truncates money to 999,999c");
    money = 9999900;
    battle.ev_count = 0;
    bev_push(EV_MONEY, 0, 500, 0);
    battle_play();
    battle_events_update();
    CHECK(money == 9999999, "battle prize money clamps cleanly at 9999999c");

    /* AUD-09: single blackout dialog on BR_LOSE */
    bout(SP_FLARIX, 20, SP_NIBBIT, 5);
    field_enter_map(MAP_LUMEN_HEARTH, 5, 5, DIR_UP);
    hearth_rest();
    field_enter_map(MAP_TOWN, 6, 8, DIR_DOWN);
    dialog_clear();
    party[0].hp = 1;
    battle.result = BR_LOSE;
    battle_exit();
    CHECK(dialog_count == 1 && cur_map == MAP_LUMEN_HEARTH &&
          party[0].hp == party[0].max_hp && game_mode == MODE_FIELD,
          "blackout loss warps to Hearth, heals party, and emits exactly one dialog");
    dialog_clear();

    /* AUD-12: EV_LANTERN supports all LK_* palettes + BAGCTX_BATTLE lantern guard */
    bout(SP_FLARIX, 20, SP_NIBBIT, 5);
    CHECK(can_use_lantern(), "wild solo bout allows offering lanterns");
    battle.ev_count = 0;
    bev_push(EV_LANTERN, SIDE_ENEMY, 0, battle_lantern_kind(ITEM_BONE_LANTERN));
    bev_run(&battle.ev[0]);
    CHECK(battle.lantern_kind == LK_BONE, "EV_LANTERN preserves full LK_COUNT palette range");
    battle.ev_count = 0;

    static const TrainerTeam t = {
        .name = "TEST", .count = 1, .species = { SP_NIBBIT }, .level = { 5 }, .prize = 50,
    };
    battle_start_trainer_team(&t);
    CHECK(!can_use_lantern(), "warden bout forbids offering lanterns");
    bag[ITEM_LANTERN] = 3;
    bag_screen_open(BAGCTX_BATTLE);
    bag_use(ITEM_LANTERN);
    CHECK(game_mode == MODE_BAG && bscr.state == BS_DIALOG && bag[ITEM_LANTERN] == 3,
          "BAGCTX_BATTLE rejects IK_LANTERN cleanly in bag_use during warden bouts");
    dialog_clear();
    game_mode = MODE_FIELD;
}

static void test_shop_dialog_cb(int c)
{
    if (c == 0) shop_open();
}

static void test_g1_02_dialog_shop_bottom_preserved(void)
{
    fresh_game();
    dlg_ask("Browse goods?", YES_NO, 2, test_shop_dialog_cb);
    for (int f = 0; f < 120 && dialog_phase != 2; f++) step((f & 1) ? KEY_A : 0);
    CHECK(dialog_phase == 2, "dlg_ask reaches choice phase");
    tap(KEY_A);
    CHECK(game_mode == MODE_SHOP, "choosing YES opens shop");
    u32 bottom_nonzero = 0;
    for (int row = 14; row < 20; row++)
        for (int col = 0; col < CANVAS_COLS; col++)
            for (int r = 0; r < 8; r++)
                bottom_nonzero |= canvas[(row * CANVAS_COLS + col) * 8 + r];
    CHECK(bottom_nonzero != 0,
          "dialog_update does not wipe shop bottom description panel after opening shop");
    game_mode = MODE_FIELD;
    dialog_clear();
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    game_init();
    opt.sound = 0;
    test_move_table();
    test_effects();
    test_rune_moves();
    test_animations();
    test_scenes();
    test_speed();
    test_aud06_aud09_aud12_single();
    test_g1_02_dialog_shop_bottom_preserved();
    if (failures == 0) {
        printf("all battle checks passed\n");
        return 0;
    }
    printf("%d battle check(s) FAILED\n", failures);
    return 1;
}
