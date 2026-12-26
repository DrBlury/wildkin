/*
 * Host-side frame timing benchmark across the 5 representative scenes (SPEC.md §6.3).
 * Build & run:
 *   cc -std=c11 -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-function \
 *      -o build/bench_host tools/bench_host.c && build/bench_host
 */
#define _POSIX_C_SOURCE 199309L
#define main gba_main
#include "../src/main.c"
#undef main

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BENCH_FRAMES 600

static int cmp_double(const void *a, const void *b)
{
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

static double elapsed_us(struct timespec t0, struct timespec t1)
{
    return (double)(t1.tv_sec - t0.tv_sec) * 1e6 + (double)(t1.tv_nsec - t0.tv_nsec) * 1e-3;
}

static void report_scene(const char *name, const double *samples, int n)
{
    double sorted[BENCH_FRAMES];
    double sum = 0.0, max_v = 0.0;
    for (int i = 0; i < n; i++) {
        sorted[i] = samples[i];
        sum += samples[i];
        if (samples[i] > max_v) max_v = samples[i];
    }
    qsort(sorted, (size_t)n, sizeof(double), cmp_double);
    double avg = sum / n;
    double p95 = sorted[(int)(n * 0.95)];
    double fps = avg > 0.0 ? 1e6 / avg : 0.0;
    printf("%-18s frames=%3d  avg=%8.2f us  p95=%8.2f us  max=%8.2f us  sim_fps=%10.1f\n",
           name, n, avg, p95, max_v, fps);
}

static u16 bench_step_frame(u16 keys, double *us_out)
{
    struct timespec t0, t1;
    keys_prev = keys_now;
    keys_now = keys;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    game_frame();
    present();
    clock_gettime(CLOCK_MONOTONIC, &t1);
    *us_out = elapsed_us(t0, t1);
    return keys;
}

static void fresh_game(void)
{
    new_game();
    dialog_clear();
    canvas_clear();
    game_mode = MODE_FIELD;
    opt.follower = 1;
}

static void setup_town(void)
{
    fresh_game();
    Monster m = monster_make(SP_FLARIX, 10);
    give_monster(&m);
    flag_set(FLAG_STARTER);
    flag_set(FLAG_INTRO);
    follower_reset();
    field_enter_map(MAP_TOWN, 14, 17, DIR_RIGHT);
    for (int i = 0; i < 16; i++) {
        keys_prev = keys_now = 0;
        game_frame();
        present();
    }
}

static void setup_meadow(void)
{
    fresh_game();
    Monster m = monster_make(SP_FLARIX, 10);
    give_monster(&m);
    flag_set(FLAG_STARTER);
    flag_set(FLAG_INTRO);
    gtime.weather = WEATHER_RAIN;
    follower_reset();
    field_enter_map(MAP_MEADOW, 24, 34, DIR_RIGHT);
    hush_steps = 5000;
    for (int i = 0; i < 60; i++) {
        keys_prev = keys_now = 0;
        game_frame();
        present();
    }
}

static void setup_lumen(void)
{
    fresh_game();
    Monster m = monster_make(SP_FLARIX, 16);
    give_monster(&m);
    flag_set(FLAG_STARTER);
    flag_set(FLAG_INTRO);
    follower_reset();
    field_enter_map(MAP_LUMEN, 26, 35, DIR_RIGHT);
    for (int i = 0; i < 16; i++) {
        keys_prev = keys_now = 0;
        game_frame();
        present();
    }
}

static void setup_battle(void)
{
    fresh_game();
    Monster ally = monster_make(SP_FLARIX, 10);
    give_monster(&ally);
    flag_set(FLAG_STARTER);
    Monster foe = monster_make(SP_GOLEMIT, 25);
    battle_start_wild(foe);
    for (int i = 0; i < 300 && (battle.state != BST_ACTION || dialog_active()); i++) {
        keys_prev = keys_now;
        keys_now = (i & 3) == 0 ? KEY_A : 0;
        game_frame();
        present();
    }
}

int main(void)
{
    double samples[BENCH_FRAMES];
    game_init();
    rng_seed(20260926u);

    /* 1. Title Screen */
    title_open(0);
    for (int f = 0; f < BENCH_FRAMES; f++) bench_step_frame(0, &samples[f]);
    report_scene("Title", samples, BENCH_FRAMES);

    /* 2. Maple Village (dense NPCs + follower + storm + scrolling) */
    setup_town();
    for (int f = 0; f < BENCH_FRAMES; f++) {
        int ph = f % 256;
        u16 k = ph < 96 ? KEY_RIGHT : ph < 112 ? KEY_DOWN : ph < 208 ? KEY_LEFT : KEY_UP;
        bench_step_frame(k, &samples[f]);
    }
    report_scene("Maple Village", samples, BENCH_FRAMES);

    /* 3. Whisper Meadow (tall grass + wild kin + rain + scrolling) */
    setup_meadow();
    for (int f = 0; f < BENCH_FRAMES; f++) {
        int ph = f % 192;
        u16 k = ph < 64 ? KEY_RIGHT : ph < 96 ? KEY_DOWN : ph < 160 ? KEY_LEFT : KEY_UP;
        bench_step_frame(k, &samples[f]);
    }
    report_scene("Whisper Meadow", samples, BENCH_FRAMES);

    /* 4. Lumen City (dense urban NPCs + elevation + canal scrolling) */
    setup_lumen();
    for (int f = 0; f < BENCH_FRAMES; f++) {
        int ph = f % 320;
        u16 k = ph < 160 ? KEY_RIGHT : KEY_LEFT;
        bench_step_frame(k, &samples[f]);
    }
    report_scene("Lumen City", samples, BENCH_FRAMES);

    /* 5. Battle (idle HUD/menu + move animation + hit-stop/particles) */
    setup_battle();
    for (int f = 0; f < BENCH_FRAMES; f++) {
        if (game_mode != MODE_BATTLE || battle.state == BST_END) setup_battle();
        u16 k = 0;
        int ph = f % 200;
        if (battle.state == BST_ACTION && ph >= 80) k = (ph & 3) == 0 ? KEY_A : 0;
        else if (battle.state == BST_MOVES) k = (ph & 3) == 0 ? KEY_A : 0;
        else if (battle.state == BST_EVENTS) k = (ph & 7) == 0 ? KEY_A : 0;
        bench_step_frame(k, &samples[f]);
    }
    report_scene("Battle", samples, BENCH_FRAMES);
    return 0;
}
