/*
 * ROM-side GBA cycle & VBlank scanline benchmark across the 5 representative
 * scenes (SPEC.md §6.3) using libmgba and ELF symbols from game.elf.
 *
 * Build & run:
 *   cc -std=c11 -O2 -Wall -Wextra -I$HOME/.local/mgba/include \
 *      -o build/bench_rom tools/bench_rom.c -L$HOME/.local/mgba/lib -lmgba -lz
 *   build/bench_rom [game.gba game.elf]
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/vfs.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define GBA_FRAME_CYCLES 280896.0
#define GBA_HZ           16777216.0
#define MAX_SAMPLES      600

static color_t fb[256 * 256];

static void log_quiet(struct mLogger *logger, int cat, enum mLogLevel lv,
                      const char *fmt, va_list args)
{
    (void)logger; (void)cat; (void)lv; (void)fmt; (void)args;
}
static struct mLogger quiet_logger = { log_quiet, NULL };

typedef struct {
    uint32_t cur_map, player, game_mode, battle, frame_count, hush_steps, main_fn, bench_prof;
    uint32_t battle_state_off;
    uint32_t vsync_pc, present_start_pc, present_end_pc, frame_start_pc;
} SymInfo;

static int find_main_lines(int *l_vsync, int *l_pres, int *l_keys, int *l_gframe)
{
    FILE *f = fopen("src/main.c", "r");
    if (!f) return 0;
    char line[512];
    int ln = 0, in_main = 0;
    *l_vsync = *l_pres = *l_keys = *l_gframe = 0;
    while (fgets(line, sizeof(line), f)) {
        ln++;
        if (strstr(line, "int main(void)")) in_main = 1;
        if (!in_main) continue;
        if (!*l_vsync && strstr(line, "vsync();")) *l_vsync = ln;
        if (!*l_pres && strstr(line, "present();")) *l_pres = ln;
        if (!*l_keys && strstr(line, "read_keys();")) *l_keys = ln;
        if (!*l_gframe && strstr(line, "game_frame();")) *l_gframe = ln;
    }
    fclose(f);
    return *l_vsync && *l_pres && *l_keys && *l_gframe;
}

static int resolve_symbols(const char *elf, SymInfo *s)
{
    memset(s, 0, sizeof(*s));
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "arm-none-eabi-nm \"%s\"", elf);
    FILE *p = popen(cmd, "r");
    if (!p) return 0;
    char line[512];
    while (fgets(line, sizeof(line), p)) {
        unsigned addr = 0;
        char tp = 0, name[128] = {0};
        if (sscanf(line, "%x %c %127s", &addr, &tp, name) != 3) continue;
        if (!strcmp(name, "cur_map")) s->cur_map = addr;
        else if (!strcmp(name, "player")) s->player = addr;
        else if (!strcmp(name, "game_mode")) s->game_mode = addr;
        else if (!strcmp(name, "battle")) s->battle = addr;
        else if (!strcmp(name, "frame_count")) s->frame_count = addr;
        else if (!strcmp(name, "hush_steps")) s->hush_steps = addr;
        else if (!strcmp(name, "main")) s->main_fn = addr;
        else if (!strcmp(name, "bench_prof")) s->bench_prof = addr;
    }
    pclose(p);
    if (!s->cur_map || !s->game_mode || !s->battle || !s->main_fn) return 0;

    /* Resolve battle.state offset from DWARF info. */
    snprintf(cmd, sizeof(cmd), "arm-none-eabi-readelf --debug-dump=info \"%s\"", elf);
    p = popen(cmd, "r");
    if (!p) return 0;
    int in_struct = 0, has_kind = 0, has_team = 0, has_pair = 0, has_cursor = 0;
    int cur_state_off = -1;
    char last_member[64] = {0};
    while (fgets(line, sizeof(line), p)) {
        if (strstr(line, "DW_TAG_structure_type")) {
            if (in_struct && has_kind && has_team && has_pair && has_cursor && cur_state_off >= 0) {
                s->battle_state_off = (uint32_t)cur_state_off;
                break;
            }
            in_struct = 1;
            has_kind = has_team = has_pair = has_cursor = 0;
            cur_state_off = -1;
            last_member[0] = 0;
        } else if (in_struct && strstr(line, "DW_TAG_member")) {
            last_member[0] = 0;
        } else if (in_struct && strstr(line, "DW_AT_name")) {
            char *col = strrchr(line, ':');
            if (col) {
                char nm[64] = {0};
                if (sscanf(col + 1, " %63s", nm) == 1) {
                    snprintf(last_member, sizeof(last_member), "%s", nm);
                    if (!strcmp(nm, "kind")) has_kind = 1;
                    if (!strcmp(nm, "team")) has_team = 1;
                    if (!strcmp(nm, "pair")) has_pair = 1;
                    if (!strcmp(nm, "move_cursor")) has_cursor = 1;
                }
            }
        } else if (in_struct && !strcmp(last_member, "state") && strstr(line, "DW_AT_data_member_location")) {
            char *col = strrchr(line, ':');
            if (col) cur_state_off = atoi(col + 1);
        }
    }
    if (in_struct && has_kind && has_team && has_pair && has_cursor && cur_state_off >= 0)
        s->battle_state_off = (uint32_t)cur_state_off;
    pclose(p);

    int l_vsync = 0, l_pres = 0, l_keys = 0, l_gframe = 0;
    if (!find_main_lines(&l_vsync, &l_pres, &l_keys, &l_gframe)) return 0;

    /* Resolve main() loop phase PCs from DWARF decodedline. */
    snprintf(cmd, sizeof(cmd), "arm-none-eabi-readelf --debug-dump=decodedline \"%s\"", elf);
    p = popen(cmd, "r");
    if (!p) return 0;
    uint32_t main_lo = s->main_fn, main_hi = s->main_fn + 0x500;
    int seen_pres = 0;
    while (fgets(line, sizeof(line), p)) {
        char fname[128] = {0};
        int ln = 0;
        unsigned addr = 0;
        if (sscanf(line, "%127s %d 0x%x", fname, &ln, &addr) != 3) continue;
        if (addr < main_lo || addr >= main_hi) continue;
        if (!strcmp(fname, "gba.h") && ln == 200 && !s->present_start_pc)
            s->vsync_pc = addr;
        if (!strcmp(fname, "main.c")) {
            if (ln == l_vsync && !s->present_start_pc) s->vsync_pc = addr;
            if (ln == l_pres && !s->present_start_pc) { s->present_start_pc = addr; seen_pres = 1; }
            if (ln == l_keys && seen_pres && !s->present_end_pc) s->present_end_pc = addr;
            if (ln == l_gframe && seen_pres && !s->frame_start_pc) s->frame_start_pc = addr;
        }
    }
    pclose(p);
    fprintf(stderr, "ELF main loop PCs: vsync=0x%08x pres_start=0x%08x pres_end=0x%08x frame_start=0x%08x\n",
            s->vsync_pc, s->present_start_pc, s->present_end_pc, s->frame_start_pc);
    return s->vsync_pc && s->present_start_pc && s->present_end_pc && s->frame_start_pc;
}

typedef struct {
    uint64_t active_cycles, present_cycles, game_cycles;
    int vcount_end, vblank_overrun;
} FrameSample;

static int cmp_u64(const void *a, const void *b)
{
    uint64_t va = *(const uint64_t *)a, vb = *(const uint64_t *)b;
    return (va > vb) - (va < vb);
}

static int wrap_vcount(int vc)
{
    return vc < 160 ? vc + 228 : vc;
}

static void report_rom_scene(const char *name, const FrameSample *samp, int n)
{
    uint64_t act[MAX_SAMPLES], pres[MAX_SAMPLES];
    uint64_t sum_act = 0, sum_pres = 0, max_act = 0, max_pres = 0;
    int sum_vc = 0, max_vc_raw = 0, max_vc_wrap = 0, overruns = 0;
    for (int i = 0; i < n; i++) {
        act[i] = samp[i].active_cycles;
        pres[i] = samp[i].present_cycles;
        sum_act += act[i];
        sum_pres += pres[i];
        if (act[i] > max_act) max_act = act[i];
        if (pres[i] > max_pres) max_pres = pres[i];
        int wvc = wrap_vcount(samp[i].vcount_end);
        sum_vc += wvc;
        if (wvc > max_vc_wrap) {
            max_vc_wrap = wvc;
            max_vc_raw = samp[i].vcount_end;
        }
        overruns += samp[i].vblank_overrun;
    }
    qsort(act, (size_t)n, sizeof(uint64_t), cmp_u64);
    qsort(pres, (size_t)n, sizeof(uint64_t), cmp_u64);
    double avg_act = (double)sum_act / n;
    double p95_act = (double)act[(int)(n * 0.95)];
    double avg_pres = (double)sum_pres / n;
    double avg_vc = (double)sum_vc / n;
    double budget_pct = avg_act * 100.0 / GBA_FRAME_CYCLES;
    double eff_fps = avg_act <= GBA_FRAME_CYCLES ? (GBA_HZ / GBA_FRAME_CYCLES) : (GBA_HZ / avg_act);

    printf("%-16s n=%3d  act_avg=%8.0f  act_p95=%8.0f  act_max=%8llu  pres_avg=%7.0f  pres_max=%7llu  vcount_avg=%5.1f  vcount_max=%3d(raw=%3d)  vb_ovr=%3d  budget=%5.1f%%  eff_fps=%5.2f\n",
           name, n, avg_act, p95_act, (unsigned long long)max_act,
           avg_pres, (unsigned long long)max_pres,
           avg_vc, max_vc_wrap, max_vc_raw, overruns, budget_pct, eff_fps);
}

static struct mCore *open_rom(const char *rom, const char *save_path)
{
    struct mCore *core = mCoreFind(rom);
    if (!core || !core->init(core)) { fprintf(stderr, "libmgba init failed\n"); exit(1); }
    mCoreInitConfig(core, NULL);
    core->setVideoBuffer(core, fb, 256);
    if (!mCoreLoadFile(core, rom)) { fprintf(stderr, "cannot load %s\n", rom); exit(1); }
    static unsigned char sram[32768];
    memset(sram, 0xFF, sizeof(sram));
    if (save_path) {
        FILE *sf = fopen(save_path, "rb");
        if (!sf || fread(sram, 1, sizeof(sram), sf) != sizeof(sram)) {
            fprintf(stderr, "cannot read save %s\n", save_path);
            exit(1);
        }
        fclose(sf);
    }
    core->loadSave(core, VFileMemChunk(sram, sizeof(sram)));
    core->reset(core);
    return core;
}

static void boot_save(struct mCore *core, const SymInfo *s)
{
    for (int i = 0; i < 60; i++) core->runFrame(core);
    core->setKeys(core, 1u << 3); /* START */
    core->runFrame(core); core->runFrame(core);
    core->setKeys(core, 0);
    for (int i = 0; i < 12; i++) core->runFrame(core);
    core->setKeys(core, 1u << 0); /* A -> CONTINUE */
    core->runFrame(core); core->runFrame(core);
    core->setKeys(core, 0);
    for (int i = 0; i < 120 && core->busRead32(core, s->game_mode) != 0; i++) core->runFrame(core);
    for (int i = 0; i < 20; i++) core->runFrame(core);
}

static FrameSample measure_one_frame(struct mCore *core, const SymInfo *s, uint32_t keys)
{
    struct GBA *gba = (struct GBA *)core->board;
    struct ARMCore *arm = (struct ARMCore *)core->cpu;
    enum GBAIdleLoopOptimization prev_idle = gba->idleOptimization;
    gba->idleOptimization = IDLE_LOOP_IGNORE;
    core->setKeys(core, keys);

    FrameSample fs = {0};
    int phase = 0; /* 0: wait present_start, 1: in present, 2: wait frame_start, 3: in game_frame */
    uint64_t t_pres_start = 0, t_pres_end = 0, t_frame_start = 0, t_frame_end = 0;

    for (unsigned guard = 0; guard < 1500000u; guard++) {
        uint32_t pc = (uint32_t)arm->gprs[ARM_PC] - (arm->executionMode == MODE_THUMB ? 4u : 8u);
        if (phase == 0 && pc == s->present_start_pc) {
            t_pres_start = mTimingGlobalTime(core->timing);
            phase = 1;
        } else if (phase == 1 && pc == s->present_end_pc) {
            t_pres_end = mTimingGlobalTime(core->timing);
            fs.vcount_end = (int)core->busRead16(core, 0x04000006u);
            fs.vblank_overrun = (fs.vcount_end < 160 || fs.vcount_end > 227) ? 1 : 0;
            phase = 2;
        } else if (phase == 2 && pc == s->frame_start_pc) {
            t_frame_start = mTimingGlobalTime(core->timing);
            phase = 3;
        } else if (phase == 3 && pc == s->vsync_pc) {
            t_frame_end = mTimingGlobalTime(core->timing);
            break;
        }
        core->step(core);
    }
    gba->idleOptimization = prev_idle;
    fs.present_cycles = t_pres_end > t_pres_start ? (t_pres_end - t_pres_start) : 0;
    fs.game_cycles = t_frame_end > t_frame_start ? (t_frame_end - t_frame_start) : 0;
    fs.active_cycles = t_frame_end > t_pres_start ? (t_frame_end - t_pres_start) : 0;
    return fs;
}

static int lookup_map_id(const char *exe, const char *title)
{
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "\"%s\" --list-maps", exe);
    FILE *p = popen(cmd, "r");
    if (!p) return -1;
    char line[256];
    int found = -1;
    while (fgets(line, sizeof(line), p)) {
        int id = -1;
        char name[128] = {0};
        if (sscanf(line, "%d\t%127[^\n]", &id, name) == 2 && !strcmp(name, title)) {
            found = id;
            break;
        }
    }
    pclose(p);
    return found;
}

static void gen_save(const char *exe, const char *out, int map_id, int x, int y, const char *extra)
{
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "\"%s\" \"%s\" %d %d %d %s >/dev/null",
             exe, out, map_id, x, y, extra ? extra : "");
    if (system(cmd) != 0) {
        fprintf(stderr, "failed to generate save via %s\n", cmd);
        exit(1);
    }
}

int main(int argc, char **argv)
{
    const char *rom = argc > 1 ? argv[1] : "game.gba";
    const char *elf = argc > 2 ? argv[2] : "game.elf";
    SymInfo sym;
    if (!resolve_symbols(elf, &sym)) {
        fprintf(stderr, "failed to resolve required symbols/lines from %s\n", elf);
        return 1;
    }
    mLogSetDefaultLogger(&quiet_logger);

    /* Ensure build/make_demo_save is built. */
    if (access("build/make_demo_save", X_OK) != 0 &&
        system("mkdir -p build && cc -std=c11 -O2 -Wno-unused-function -o build/make_demo_save tools/make_demo_save.c") != 0) {
        fprintf(stderr, "failed to compile tools/make_demo_save.c\n");
        return 1;
    }

    int id_town = lookup_map_id("build/make_demo_save", "MAPLE VILLAGE");
    int id_meadow = lookup_map_id("build/make_demo_save", "WHISPER MEADOW");
    int id_lumen = lookup_map_id("build/make_demo_save", "LUMEN CITY");
    if (id_town < 0 || id_meadow < 0 || id_lumen < 0) {
        fprintf(stderr, "failed to resolve map IDs\n");
        return 1;
    }

    static FrameSample samp[MAX_SAMPLES];

    /* 1. Title Screen (240 frames) */
    {
        struct mCore *c = open_rom(rom, NULL);
        for (int i = 0; i < 120; i++) c->runFrame(c);
        for (int f = 0; f < 240; f++) samp[f] = measure_one_frame(c, &sym, 0);
        report_rom_scene("Title", samp, 240);
        c->deinit(c);
    }

    /* 2. Maple Village (300 frames: storm + follower + 14 NPCs + scrolling) */
    {
        gen_save("build/make_demo_save", "build/bench_town.sav", id_town, 14, 17, "");
        struct mCore *c = open_rom(rom, "build/bench_town.sav");
        boot_save(c, &sym);
        for (int f = 0; f < 300; f++) {
            int ph = f % 256;
            uint32_t k = ph < 96 ? (1u << 4) : ph < 112 ? (1u << 7) : ph < 208 ? (1u << 5) : (1u << 6);
            samp[f] = measure_one_frame(c, &sym, k);
        }
        report_rom_scene("Maple Village", samp, 300);
        c->deinit(c);
    }

    /* 3. Whisper Meadow (300 frames: tall grass + wild kin + rain + scrolling) */
    {
        gen_save("build/make_demo_save", "build/bench_meadow.sav", id_meadow, 24, 34, "rain");
        struct mCore *c = open_rom(rom, "build/bench_meadow.sav");
        boot_save(c, &sym);
        if (sym.hush_steps) c->busWrite32(c, sym.hush_steps, 5000);
        for (int i = 0; i < 60; i++) c->runFrame(c); /* allow wild kin spawn */
        for (int f = 0; f < 300; f++) {
            int ph = f % 192;
            uint32_t k = ph < 64 ? (1u << 4) : ph < 96 ? (1u << 7) : ph < 160 ? (1u << 5) : (1u << 6);
            samp[f] = measure_one_frame(c, &sym, k);
        }
        report_rom_scene("Whisper Meadow", samp, 300);
        c->deinit(c);
    }

    /* 4. Lumen City (300 frames: dense NPCs + elevation + canal scrolling) */
    {
        gen_save("build/make_demo_save", "build/bench_lumen.sav", id_lumen, 26, 35, "");
        struct mCore *c = open_rom(rom, "build/bench_lumen.sav");
        boot_save(c, &sym);
        for (int f = 0; f < 300; f++) {
            uint32_t k = f < 160 ? (1u << 4) : (1u << 5);
            samp[f] = measure_one_frame(c, &sym, k);
        }
        report_rom_scene("Lumen City", samp, 300);
        c->deinit(c);
    }

    /* 5. Battle (300 frames: idle HUD/menu + move animation + hit-stop/particles) */
    {
        gen_save("build/make_demo_save", "build/bench_battle.sav", id_meadow, 21, 38, "low");
        struct mCore *c = open_rom(rom, "build/bench_battle.sav");
        boot_save(c, &sym);
        c->setKeys(c, 1u << 6); /* UP into warden sightline */
        for (int i = 0; i < 52; i++) c->runFrame(c);
        c->setKeys(c, 0);
        for (int i = 0; i < 400 && c->busRead32(c, sym.game_mode) != 8; i++) {
            c->setKeys(c, (i & 3) == 0 ? 1u : 0);
            c->runFrame(c);
        }
        for (int i = 0; i < 300 && c->busRead32(c, sym.battle + sym.battle_state_off) != 2; i++) {
            c->setKeys(c, (i & 3) == 0 ? 1u : 0);
            c->runFrame(c);
        }
        for (int f = 0; f < 300; f++) {
            uint32_t bst = c->busRead32(c, sym.battle + sym.battle_state_off);
            uint32_t k = 0;
            if (f >= 90 && (bst == 2 || bst == 3 || bst == 1))
                k = (f & 3) == 0 ? 1u : 0;
            samp[f] = measure_one_frame(c, &sym, k);
        }
        report_rom_scene("Battle", samp, 300);
        c->deinit(c);
    }
    return 0;
}
