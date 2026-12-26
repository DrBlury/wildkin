/* Disposable Act II clear fixture: normal evolved Lv21 Act II party. */
#define main gba_main
#include "../../src/main.c"
#undef main
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: make_act2_clear_save output.sav\n"); return 1; }
    static u8 sram[32768];
    memset(sram, 0xff, sizeof(sram));
    new_game();
    rng_seed(0xAC72C3u);
    const int species[] = { SP_BRAMBLOR, SP_PYREFOX, SP_VOLTLOPE, SP_GOLEMIT };
    const int levels[] = { 21, 21, 21, 21 };
    for (int i = 0; i < 4; i++) {
        Monster m = monster_make(species[i], levels[i]);
        if (give_monster(&m) != 0) { fprintf(stderr, "party insertion failed at %d\n", i); return 1; }
        printf("KIN index=%d species=%d level=%d hp=%u/%u pp=%u,%u,%u,%u\n",
               i, m.species, m.level, m.hp, m.max_hp, m.pp[0], m.pp[1], m.pp[2], m.pp[3]);
    }
    craft.meal = (u8)(MEAL_CHILI + 1);
    craft.meal_tier = RATE_PERFECT;
    craft.meal_bouts = 6;
    flag_set(FLAG_STARTER);
    flag_set(FLAG_STORM_CALMED);
    cur_map = MAP_BROOKMILL_TRAIL;
    player.x = 34; player.y = 18; player.facing = DIR_DOWN; player.level = 0;
    if (!save_write_to(sram)) { fprintf(stderr, "game save writer rejected fixture\n"); return 1; }
    FILE *out = fopen(argv[1], "wb");
    if (!out) { perror(argv[1]); return 1; }
    int ok = fwrite(sram, 1, sizeof(sram), out) == sizeof(sram);
    if (fclose(out) != 0) ok = 0;
    if (!ok) { fprintf(stderr, "fixture write failed\n"); return 1; }
    printf("SAVE version=%u party=%d map=%d x=%d y=%d flags=STARTER,STORM_CALMED bytes=%zu\n",
           SAVE_VERSION, party_count, cur_map, player.x, player.y, sizeof(sram));
    return 0;
}
