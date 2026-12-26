/*
 * WILDKIN -- The Brimming Storm: a creature-collecting adventure for the GBA.
 *
 * Unity build: this file includes every module so the whole game is one
 * translation unit (the host unit tests include it the same way).
 *
 *   game/gba.h        hardware registers, host shims, input, RNG, strings
 *   gfx_*.h           generated art (tools/gen_*.py): UI, monsters,
 *                     overworld tilesets/characters, battle effects
 *   game/data.h       types, 60 moves, 32 species, learnsets, items
 *   game/monster.c    stats, XP, learning, evolution, damage, catching
 *   game/gfx.c        UI canvas, variable-width text, windows, sprites
 *   game/msg.c        typewriter message box, choices, dialog queue
 *   game/party.c      team, PC storage, bag, money, catalogue flags
 *   game/field.c      metatile maps, streaming renderer, movement, NPCs
 *   game/grass.c      tall grass: front blades over actors, rustles, wind
 *   game/battle.c     turn rules that queue presentation events
 *   game/anim.c       move animations
 *   game/keeper.c     bout portraits: keepers and the player, the intro sequence
 *   game/battle_ui.c  event playback, HUD, battle menus, transitions
 *   game/menu.c       START menu, team, summary, bag, shop, PC
 *   game/dex.c        monster catalogue with scrolling detail pages
 *   game/naming.c     the name slate (kin nicknames)
 *   game/evolve.c     evolution scene
 *   game/admin.c      ADMIN menu: coins, any item, any kin with any moves
 *   game/script.c     people, signs, items and field glue
 *   game/sfx.c        sound effects on the PSG channels
 *   game/music.c      background music: synth + sequencer on Direct Sound A
 *   game/music_map.c  which song plays on each map, in bouts, on the title
 *   save_game.h       checked SRAM save slots (+ v1 migration)
 *
 * Build with `make`, run with `make run`, test with `make test`.
 */

#include "game/gba.h"
#include "game/options.h"
#include "game/sfx.c"
#include "game/music.c"
#include "gfx_ui.h"
#include "gfx_monsters.h"
#include "gfx_field.h"
#include "gfx_battle.h"
#include "gfx_travel.h"
#include "gfx_craft.h"
#include "gfx_fusion.h"
#include "gfx_rune.h"
#include "gfx_keepers.h"
#include "game/data.h"
#include "game/lore.h"
#include "game/monster.c"
#include "game/gfx.c"
#include "game/msg.c"
#include "game/party.c"
#include "game/field.c"
#include "game/grass.c"
#include "game/time.c"
#include "game/events.c"
#include "game/travel.c"
#include "game/battle.c"
#include "game/anim3d.c"
#include "game/anim.c"
#include "game/anim_rune.c"
#include "game/keeper.c"
#include "game/battle_ui.c"
#include "game/menu.c"
#include "game/dex.c"
#include "game/lorebook.c"
#include "game/naming.c"
#include "game/evolve.c"
#include "game/craft.c"
#include "game/fusion.c"
#include "game/quest.c"
#include "game/farm.c"
#include "game/modules.c"
#include "game/script.c"
#include "game/music_map.c"
#include "game/title.c"
#include "game/debug.c"
#include "game/admin.c"
#include "save_game.h"

typedef char FieldObjBudgetCheck[
    (OT_TO(TO_COUNT - 1) + 4 <= OT_FIELD_FX &&
     OT_GRIM_ASH == 640 &&
     689 <= OT_TX(0) &&
     OT_WEATHER + WFX_COUNT <= 640) ? 1 : -1
];

#ifdef BENCH_PROFILE
typedef struct {
    u32 magic;
    u32 frame_seq;
    u32 present_cycles;
    u32 update_cycles;
    u32 draw_cycles;
    u32 frame_cycles;
    u16 vblank_end_vcount;
    u16 vblank_overruns;
} BenchProf;

EWRAM_BSS volatile BenchProf bench_prof;

#define BENCH_TM2CNT_L REG16(0x108)
#define BENCH_TM2CNT_H REG16(0x10A)
#define BENCH_TM3CNT_L REG16(0x10C)
#define BENCH_TM3CNT_H REG16(0x10E)

static inline void bench_timer_reset(void)
{
    BENCH_TM2CNT_H = 0;
    BENCH_TM3CNT_H = 0;
    BENCH_TM2CNT_L = 0;
    BENCH_TM3CNT_L = 0;
    BENCH_TM3CNT_H = 0x0084;
    BENCH_TM2CNT_H = 0x0080;
}

static inline u32 bench_timer_cycles(void)
{
    u16 hi1 = BENCH_TM3CNT_L;
    u16 lo = BENCH_TM2CNT_L;
    u16 hi2 = BENCH_TM3CNT_L;
    if (hi1 != hi2 && lo < 0x8000u) hi1 = hi2;
    return ((u32)hi1 << 16) | lo;
}
#endif

/* VRAM uploads prepared during the previous frame; runs in vblank. */
static void present(void)
{
#ifdef BENCH_PROFILE
    bench_timer_reset();
    u32 t0 = bench_timer_cycles();
#endif
    canvas_present();
    oam_commit();
    if (game_mode == MODE_FIELD || game_mode == MODE_START_MENU) {
        field_render_view();
        field_animate_tiles();
    }
    if ((game_mode == MODE_DEX && dex.state == 1) || (game_mode == MODE_LORE && lb.state == 2))
        panel_present();
    if (game_mode == MODE_EXT && ext.present) ext.present();
#ifdef BENCH_PROFILE
    u32 t1 = bench_timer_cycles();
    u16 vc = REG_VCOUNT;
    bench_prof.present_cycles = t1 - t0;
    bench_prof.vblank_end_vcount = vc;
    if (vc < SCREEN_HEIGHT || vc > 227) bench_prof.vblank_overruns++;
#endif
}

static void game_update(void)
{
    switch (game_mode) {
    case MODE_FIELD: field_update(); break;
    case MODE_START_MENU: start_menu_update(); break;
    case MODE_PARTY: party_screen_update(); break;
    case MODE_SUMMARY: summary_update(); break;
    case MODE_BAG: bag_screen_update(); break;
    case MODE_DEX: dex_update(); break;
    case MODE_SHOP: shop_update(); break;
    case MODE_PC: pc_update(); break;
    case MODE_BATTLE: battle_update(); break;
    case MODE_EVOLVE: evolve_update(); break;
    case MODE_TITLE: title_update(); break;
    case MODE_LORE: lorebook_update(); break;
    case MODE_OPTIONS: options_update(); break;
    case MODE_EXT: if (ext.update) ext.update(); break;
    }
}

static void game_draw(void)
{
    switch (game_mode) {
    case MODE_FIELD:
    case MODE_START_MENU:
        field_draw();
        field_stage_view();
        break;
    case MODE_PARTY: party_screen_draw(); break;
    case MODE_SUMMARY: summary_draw(); break;
    case MODE_DEX: dex_draw(); break;
    case MODE_PC: pc_draw(); break;
    case MODE_BATTLE: battle_draw(); break;
    case MODE_EVOLVE: evolve_draw(); break;
    case MODE_TITLE: title_draw_sprites(); break;
    case MODE_EXT: if (ext.draw) ext.draw(); break;
    default: break;
    }
}

static void game_init(void)
{
#ifdef BENCH_PROFILE
    bench_prof.magic = 0x42454E43u;
    bench_prof.frame_seq = 0;
    bench_prof.vblank_overruns = 0;
#endif
    events_new_day = events_new_day_impl;
    events_weather_here = events_weather_here_impl;
    events_wild_override = events_wild_override_impl;
    events_map_entered = events_map_entered_impl;
    npc_event_active = events_active;
    music_init();
    music_map_init();
    gfx_init_tables();
    load_ui_palettes();
    copy32(VRAM_OBJ_TILES + OT_FX * 8, fx_gfx, FX_COUNT * 4 * 8);
    copy32(VRAM_OBJ_TILES + OT_CAPSULE * 8, capsule_gfx, 4 * 4 * 8);
    field_load_objects();
    canvas_clear();
    for (int i = 0; i < 128; i++) oam_shadow[i * 4] = ATTR0_HIDE;
    REG_BG1CNT = BGCNT_CHARBLOCK(1) | BGCNT_SCREENBLOCK(SB_UI) | BGCNT_PRIO(0);
    int has_save = save_load() != 0;
    if (!has_save) {
        options_reset();
        new_game();
    }
    title_open(has_save);
}

static void read_keys(void)
{
    keys_prev = keys_now;
    keys_now = (u16)(~REG_KEYINPUT & 0x03FF);
}

/* One frame of game logic and drawing (the host tests drive this too). */
static void game_frame(void)
{
#ifdef BENCH_PROFILE
    u32 tf0 = bench_timer_cycles();
#endif
    frame_count++;
    if ((keys_now & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)) && keys_now == keys_prev)
        key_repeat_timer++;
    else
        key_repeat_timer = 0;
    oam_begin();
#ifdef BENCH_PROFILE
    u32 tu0 = bench_timer_cycles();
#endif
    game_update();
#ifdef BENCH_PROFILE
    u32 td0 = bench_timer_cycles();
    bench_prof.update_cycles = td0 - tu0;
#endif
    game_draw();
#ifdef BENCH_PROFILE
    u32 td1 = bench_timer_cycles();
    bench_prof.draw_cycles = td1 - td0;
#endif
    oam_end();
    sfx_update();
#ifndef GBA
    music_host_frame();      /* the GBA runs the music in its interrupt */
#endif
#ifdef BENCH_PROFILE
    bench_prof.frame_cycles = bench_timer_cycles() - tf0;
    bench_prof.frame_seq++;
#endif
}

int main(void)
{
    REG_DISPCNT = DCNT_BLANK;
    REG_WAITCNT = 0x4317; /* faster ROM access with prefetch */
    rng_seed(0x1234567u);
    game_init();
    rng_seed(REG_VCOUNT * 33u + 7u + frame_count);
    while (1) {
        vsync();
        present();
        read_keys();
        game_frame();
    }
}
