/*
 * Overworld engine: maps, the streaming metatile renderer, decor, grid
 * movement, people, wardens' sight lines, kin that follow you, visible wild
 * kin, ledges, map links and weather.
 *
 * Maps (maps.h) are ASCII grids of 16x16 metatiles plus building stamps
 * and decor placements. Three hardware layers show a map:
 *   BG0 (prio 3)  ground: terrain and stamps (opaque)
 *   BG2 (prio 2)  decor: transparent objects over any ground
 *   BG3 (prio 1)  top: tall-grass blades and decor cells drawn over people
 * Each uses a 32x32-tile screenblock as a 16x16 metatile ring buffer, so a
 * map can be any size: cells entering the view are written as the camera
 * moves. Paths and ponds are autotiled per 8x8 quadrant. Decor tiles are
 * copied into VRAM after the tileset when a map loads, one block per kind
 * the map uses.
 */

enum { DIR_DOWN, DIR_UP, DIR_LEFT, DIR_RIGHT };
static const s8 DIR_DX[4] = { 0, 0, -1, 1 };
static const s8 DIR_DY[4] = { 1, -1, 0, 0 };
static const u8 DIR_BACK[4] = { DIR_UP, DIR_DOWN, DIR_RIGHT, DIR_LEFT };

/* ---------------- map data types ---------------- */

/* Special cell values beyond metatile ids (A_* attributes and the tileset
 * table TILESETS[] come from gfx_field.h). */
#define CELL_PATH  0xFFF0
#define CELL_WATER 0xFFF1

typedef struct { u16 base; u8 w, h, x, y; } Stamp;
#define STAMP(TS, NAME, X, Y) { MT_##TS##_##NAME, MT_##TS##_##NAME##_W, MT_##TS##_##NAME##_H, X, Y }

typedef struct { u16 kind; u8 x, y, flags; } DecorPlace;   /* kind: DK_* (more than 255) */
enum { DF_HFLIP = 1 };

enum { LINK_N, LINK_S, LINK_W, LINK_E };
#define MAP_NONE 0xFF
#define ZONE_NONE 0     /* WILD_ZONES[0] is the empty zone */

/* Map flags (docs/EXPANSION.md 10.2). */
enum {
    MF_OUTDOOR = 1, MF_HEAL = 2, MF_DARK = 4, MF_NOFLY = 8, MF_TOWN = 16, MF_ASH = 32,
    MF_SNOW = 64, MF_RAIN = 128, MF_NIGHTLESS = 256, MF_DEBUG = 512,
};

/* Elevation features over a map's height layer (elev.c, docs/ELEVATION.md). */
typedef struct { u8 kind, x, y, w, h; } ElevFeat;
enum { EF_BRIDGE_H = 1, EF_BRIDGE_V, EF_TUNNEL, EF_HIDDEN };

/* Map objects: puzzle pieces, berry patches, ferries, legends, chests...
 * Their behaviour lives in travel.c / farm.c; kind values are OBJ_*. */
typedef struct { u8 kind, x, y, arg; } MapObj;
enum {
    OBJ_NONE, OBJ_BOULDER, OBJ_PLATE, OBJ_GATE, OBJ_SWITCH, OBJ_BARRIER, OBJ_PAD,
    OBJ_BERRY, OBJ_FERRY, OBJ_LEGEND, OBJ_CHEST, OBJ_LADDER, OBJ_KIND_COUNT
};

typedef struct {
    u16 flag;                   /* zero = no flag condition */
    u8 invert, x, y, w, h;
    const char *const *rows;
    const char *const *elev;
    u8 event;                   /* zero = no event condition */
} MapPatch;

typedef struct {
    u8 w, h, tileset, scene;       /* scene: battle backdrop (SC_*) */
    const char *const *rows;
    const Stamp *stamps;
    u8 stamp_count;
    const DecorPlace *decor;
    u8 decor_count;
    const char *name;
    u8 zone;                       /* WILD_ZONES index (ZONE_NONE = 0: no wild kin) */
    u16 flags;                     /* MF_* */
    u8 link[4];                    /* neighbour map per edge (LINK_*), MAP_NONE */
    s8 link_off[4];                /* coordinate shift into the neighbour */
    /* optional (trailing, zero by default) */
    const MapObj *objs;
    u8 obj_count;
    u8 water_zone;                 /* WILD_ZONES index for kin on water (surf), 0 = none */
    const u16 *cells, *ground;     /* pre-decoded cells (generated viewer maps) or 0 */
    u8 song;                       /* SONG_* for this map, 0 = automatic (music.c) */
    const char *const *elev;       /* height layer, one char per cell, or 0 (elev.c) */
    const ElevFeat *feats;         /* bridges, tunnels, hidden passages */
    u8 feat_count;
    const MapPatch *patches;
    u8 patch_count;
    u8 depth, surface_map;         /* 0 = surface/interior; cave depth and explicit surface anchor */
} MapDef;

/* Called at the end of every map load (music.c defines it; see script.c). */
static void music_map_changed(int map);

typedef struct {
    u8 map, x, y, dest, dx, dy;
    u16 required_flag;            /* 0 = open; checked before entering either end of a passage */
} Warp;

enum { BEH_STILL, BEH_LOOK, BEH_WANDER, BEH_PACE_H, BEH_PACE_V };
#define NO_TRAINER 0xFFFF
#define NO_KIN 0xFF
#define NO_LORE 0xFF

typedef struct {
    u8 map, x, y, chr, facing, behavior;
    u8 script;          /* SCR_* */
    u8 lore;            /* LSRC_* the person reveals, or NO_LORE */
    u16 trainer;        /* TRAINERS index or NO_TRAINER */
    u8 sight;           /* cells a warden can see */
    u8 kin;             /* species walking beside them, or NO_KIN */
    const char *name;
    const char *text;   /* what they say (after the bout, for wardens) */
    u16 show_flag, hide_flag;
    u8 when, event;
    u8 fixture;          /* scripted interaction anchor; its appearance is authored map decor */
} NpcDef;

#define TRAINER_TEAM_MAX 6
typedef struct {
    const char *name;   /* "WARDEN ROSA" */
    u8 count;
    u8 species[TRAINER_TEAM_MAX], level[TRAINER_TEAM_MAX];
    u16 prize;
    const char *intro;  /* said when they spot you */
    const char *lose;   /* said when you beat them */
} TrainerDef;

typedef struct { u8 map, x, y; const char *text; } Sign;
typedef struct { u8 map, x, y, item, qty; } ItemBall;

enum { WHEN_ANY, WHEN_DAY, WHEN_NIGHT };
typedef struct { u8 species, weight, min_level, max_level, when; } WildSlot;
typedef struct { const WildSlot *slots; u8 count, max_active; const char *name; } WildZone;

#define NSTAMP(a) ((u8)(sizeof(a) / sizeof(a[0])))
#define NROWS(a) ((u8)(sizeof(a) / sizeof(a[0])))

#include "world/world.h"

#define WARP_COUNT ((int)(sizeof(WARPS) / sizeof(WARPS[0])))
#define NPC_COUNT ((int)(sizeof(NPCS) / sizeof(NPCS[0])))
#define SIGN_COUNT ((int)(sizeof(SIGNS) / sizeof(SIGNS[0])))
#define ITEM_BALL_COUNT ((int)(sizeof(ITEM_BALLS) / sizeof(ITEM_BALLS[0])))
#define TRAINER_COUNT ((int)(sizeof(TRAINERS) / sizeof(TRAINERS[0])))
#define WILD_ZONE_COUNT ((int)(sizeof(WILD_ZONES) / sizeof(WILD_ZONES[0])))

/* ---------------- actors & world state ---------------- */

typedef struct {
    s16 x, y;       /* metatile */
    s8 ox, oy;      /* pixel offset while walking */
    u8 facing, moving, anim, hop;
    u16 timer;
    u8 level;       /* elevation the actor stands on (elev.c) */
} Actor;

typedef struct { Actor a; u8 species, lustrous, shown; } KinActor;

EWRAM_BSS static Actor npc_state[NPC_COUNT];      /* EWRAM: IWRAM is kept for the stack */
EWRAM_BSS static KinActor npc_kin[NPC_COUNT];
static u8 npc_visible[NPC_COUNT];
static int (*npc_event_active)(int event);
static void (*events_wild_override)(int zone, WildSlot *slot);
static u8 npc_warped[NPC_COUNT];
static KinActor follower;

#define WILD_MAX 5
static struct {
    KinActor k;
    Monster mon;
    u8 active, brimming, noticed, water;   /* water: swims (surf zone) */
    u16 life, think;
} wild[WILD_MAX] EWRAM_BSS;
static int wild_spawn_timer;
static int wild_battle_slot = -1;

static int cur_map;
static u8 map_w, map_h, map_tileset;
static Actor player;

#define MAX_MAP_NPCS     96
#define MAX_MAP_SATCHELS 32
#define MAX_MAP_SIGNS    32
#define MAX_MAP_WARPS    64
EWRAM_BSS static u16 cur_map_npcs[MAX_MAP_NPCS];
EWRAM_BSS static u16 cur_map_satchels[MAX_MAP_SATCHELS];
EWRAM_BSS static u16 cur_map_signs[MAX_MAP_SIGNS];
EWRAM_BSS static u16 cur_map_warps[MAX_MAP_WARPS];
static u16 cur_map_npc_count, cur_map_satchel_count, cur_map_sign_count, cur_map_warp_count;
static int cur_map_indexed = -1;

static void map_indices_build(int id)
{
    cur_map_indexed = id;
    cur_map_npc_count = cur_map_satchel_count = cur_map_sign_count = cur_map_warp_count = 0;
    for (int i = 0; i < NPC_COUNT; i++)
        if (NPCS[i].map == id && cur_map_npc_count < MAX_MAP_NPCS)
            cur_map_npcs[cur_map_npc_count++] = (u16)i;
    for (int i = 0; i < ITEM_BALL_COUNT; i++)
        if (ITEM_BALLS[i].map == id && cur_map_satchel_count < MAX_MAP_SATCHELS)
            cur_map_satchels[cur_map_satchel_count++] = (u16)i;
    for (int i = 0; i < SIGN_COUNT; i++)
        if (SIGNS[i].map == id && cur_map_sign_count < MAX_MAP_SIGNS)
            cur_map_signs[cur_map_sign_count++] = (u16)i;
    for (int i = 0; i < WARP_COUNT; i++)
        if (WARPS[i].map == id && cur_map_warp_count < MAX_MAP_WARPS)
            cur_map_warps[cur_map_warp_count++] = (u16)i;
}

static void map_indices_ensure(void)
{
    if (cur_map_indexed != cur_map) map_indices_build(cur_map);
}
/* Story flags, picked-up satchels and beaten wardens: bit arrays (the ids
 * come from each region's flag_ids.inc / satchels.inc / trainer_ids.inc). */
#define FLAG_BYTES 64
#define ITEM_FLAG_BYTES 64
#define TRAINER_FLAG_BYTES 64
static u8 story_bits[FLAG_BYTES];
static u8 item_bits[ITEM_FLAG_BYTES];
static u8 trainer_bits[TRAINER_FLAG_BYTES];
typedef char FlagsFit[FLAG_COUNT <= FLAG_BYTES * 8 ? 1 : -1];

static int bit_get(const u8 *bits, int i) { return i >= 0 && ((bits[i >> 3] >> (i & 7)) & 1); }
static void bit_set(u8 *bits, int i) { if (i >= 0) bits[i >> 3] |= (u8)(1u << (i & 7)); }
static void bit_clear(u8 *bits, int i) { if (i >= 0) bits[i >> 3] &= (u8)~(1u << (i & 7)); }

static int flag(int f) { return bit_get(story_bits, f); }
static int warp_is_open(const Warp *w)
{
    return !w->required_flag || (w->required_flag < FLAG_COUNT && flag(w->required_flag));
}
static const char *warp_gate_name(const Warp *w)
{
    switch (w->required_flag) {
    case FLAG_STORM_CALMED: return "CALM THE STORM";
    case FLAG_VOLT_CREST: return "VOLT CREST";
    case FLAG_TIDE_CREST: return "TIDE CREST";
    case FLAG_CREST_ANVIL: return "ANVIL CREST";
    case FLAG_RIME_CREST: return "RIME CREST";
    case FLAG_LANTERN_CREST: return "LANTERN CREST";
    case FLAG_CREST_DREAM: return "DREAM CREST";
    default: return "SOLVE THE LOCAL PUZZLE";
    }
}
static void npcs_refresh(void);
static void map_patches_reapply(void);
static void flag_set(int f)
{
    if (f < 0 || f >= FLAG_COUNT || flag(f)) return;
    bit_set(story_bits, f);
    npcs_refresh();
    if (map_w && cur_map >= 0 && cur_map < MAP_COUNT)
        for (int i = 0; i < MAPS[cur_map].patch_count; i++)
            if (MAPS[cur_map].patches[i].flag == f) {
                map_patches_reapply();
                break;
            }
}
__attribute__((unused)) static void flag_clear(int f) { bit_clear(story_bits, f); }
__attribute__((unused)) static void flags_story_clear(void)
{
    for (int i = 0; i < FLAG_BYTES; i++) story_bits[i] = 0;
}
static void flags_reset(void)
{
    for (int i = 0; i < FLAG_BYTES; i++) story_bits[i] = 0;
    for (int i = 0; i < ITEM_FLAG_BYTES; i++) item_bits[i] = 0;
    for (int i = 0; i < TRAINER_FLAG_BYTES; i++) trainer_bits[i] = 0;
}

static int item_taken(int i) { return bit_get(item_bits, i); }
static void item_take(int i) { bit_set(item_bits, i); }
static int trainer_beaten(int t) { return bit_get(trainer_bits, t); }
static void trainer_mark_beaten(int t) { bit_set(trainer_bits, t); }

#define MAP_MAX_W 64
#define MAP_MAX_H 64
EWRAM_BSS static u16 map_cells_store[MAP_MAX_W * MAP_MAX_H];
EWRAM_BSS static u16 map_ground_store[MAP_MAX_W * MAP_MAX_H];
EWRAM_BSS static u8 map_decor_store[MAP_MAX_W * MAP_MAX_H];
EWRAM_BSS static u16 seam_cells_store[MAP_MAX_W * MAP_MAX_H];
EWRAM_BSS static u16 seam_ground_store[MAP_MAX_W * MAP_MAX_H];
EWRAM_BSS static u8 seam_decor_store[MAP_MAX_W * MAP_MAX_H];
static u16 *map_cells = map_cells_store;
static u16 *map_ground = map_ground_store;  /* ground under overlay cells */
static u8 *map_decor = map_decor_store;    /* decor instance + 1, 0 = none */
static int seam_bank; /* 0 = primary data live; 1 = neighbour data live */
static u16 decor_base[DK_COUNT];                        /* VRAM tile of each loaded kind */
static int decor_tiles_used;                            /* first free scene tile */
static int decor_tiles_wanted;                          /* ...had every decor kind fitted (tests) */

/* ---------------- map decoding ---------------- */

static unsigned cell_hash(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}

static const TilesetDef *tset(void) { return &TILESETS[map_tileset]; }

static const LegendEntry *legend_for(const TilesetDef *t, char c)
{
    const LegendEntry *e = (c >= 32 && c < 127) ? &t->legend[c - 32] : 0;
    if (!e || !e->kind) e = &t->legend[t->legend_default - 32];
    return e;
}

/* Metatile for a legend entry at (x, y): variants by cell hash % 16. */
static u16 legend_pick(const LegendEntry *e, int x, int y)
{
    switch (e->kind) {
    case LG_PATH: return CELL_PATH;
    case LG_WATER: return CELL_WATER;
    case LG_VARIANT: {
        unsigned h = cell_hash(x, y) % 16u, acc = 0;
        for (int i = 0; i < e->n; i++) {
            acc += e->w[i];
            if (h < acc) return e->id[i];
        }
        return e->id[e->n - 1];
    }
    default: return e->id[0];
    }
}

static int legend_is_ground(const TilesetDef *t, const LegendEntry *e)
{
    if (e->kind != LG_SIMPLE && e->kind != LG_VARIANT) return 0;
    for (int i = 0; i < e->n; i++)
        if (!(t->mflags[e->id[i]] & MTF_GROUND)) return 0;
    return 1;
}

static int is_overlay(u16 v)
{
    return v < CELL_PATH && (tset()->mflags[v] & MTF_OVERLAY);
}

/* Ground drawn under an overlay cell (a tree): the nearest ground character
 * below, above, left or right (up to 8 cells), picked at the tree's own
 * position so textures stay aligned. tools/fieldmap.py does the same. */
#define GROUND_SEARCH 8
static u16 map_infer_ground(const MapDef *m, int x, int y)
{
    const TilesetDef *t = &TILESETS[m->tileset];
    static const s8 nx[4] = { 0, 0, -1, 1 }, ny[4] = { 1, -1, 0, 0 };
    /* Fast path: check immediate 4-neighbors before expanding radius-8 spiral. */
    for (int k = 0; k < 4; k++) {
        int cx = x + nx[k], cy = y + ny[k];
        if ((unsigned)cx < (unsigned)m->w && (unsigned)cy < (unsigned)m->h) {
            const LegendEntry *e = legend_for(t, m->rows[cy][cx]);
            if (legend_is_ground(t, e)) return legend_pick(e, x, y);
        }
    }
    for (int d = 2; d <= GROUND_SEARCH; d++) {
        for (int k = 0; k < 4; k++) {
            int cx = x + nx[k] * d, cy = y + ny[k] * d;
            if ((unsigned)cx >= (unsigned)m->w || (unsigned)cy >= (unsigned)m->h) continue;
            const LegendEntry *e = legend_for(t, m->rows[cy][cx]);
            if (legend_is_ground(t, e)) return legend_pick(e, x, y);
        }
    }
    return t->ground;
}

static int map_patch_active(const MapPatch *p)
{
    if (p->event && (!npc_event_active || !npc_event_active(p->event))) return 0;
    if (!p->flag) return !p->invert;
    return flag(p->flag) != !!p->invert;
}

static char map_patch_elev(const MapDef *m, int x, int y, char original)
{
    for (int i = 0; i < m->patch_count; i++) {
        const MapPatch *p = &m->patches[i];
        if (p->elev && p->x + p->w <= m->w && p->y + p->h <= m->h &&
            map_patch_active(p) && x >= p->x && y >= p->y &&
            x < p->x + p->w && y < p->y + p->h)
            original = p->elev[y - p->y][x - p->x];
    }
    return original;
}

#include "elev.c"

static void map_apply_patches(const MapDef *m, const TilesetDef *t)
{
    for (int i = 0; i < m->patch_count; i++) {
        const MapPatch *p = &m->patches[i];
        if (!map_patch_active(p) || !p->rows || p->x + p->w > m->w ||
            p->y + p->h > m->h) continue;
        for (int dy = 0; dy < p->h; dy++)
            for (int dx = 0; dx < p->w; dx++) {
                int x = p->x + dx, y = p->y + dy, index = y * m->w + x;
                u16 value = legend_pick(legend_for(t, p->rows[dy][dx]), x, y);
                map_cells[index] = value;
                map_ground[index] = value < CELL_PATH && (t->mflags[value] & MTF_OVERLAY)
                    ? (m->ground ? m->ground[index] : map_infer_ground(m, x, y)) : 0;
            }
    }
}

static void map_decode(int id)
{
    const MapDef *m = &MAPS[id];
    const TilesetDef *t = &TILESETS[m->tileset];
    for (int y = 0; y < m->h; y++)
        for (int x = 0; x < m->w; x++) {
            int i = y * m->w + x;
            u16 v = m->cells ? m->cells[i] : legend_pick(legend_for(t, m->rows[y][x]), x, y);
            map_cells[i] = v;
            map_decor[i] = 0;
            map_ground[i] = 0;
            if (v < CELL_PATH && (t->mflags[v] & MTF_OVERLAY))
                map_ground[i] = m->ground ? m->ground[i] : map_infer_ground(m, x, y);
        }
    for (int i = 0; i < m->stamp_count; i++) {
        const Stamp *s = &m->stamps[i];
        for (int dy = 0; dy < s->h; dy++)
            for (int dx = 0; dx < s->w; dx++) {
                int x = s->x + dx, y = s->y + dy, i = y * m->w + x;
                u16 v = (u16)(s->base + dy * s->w + dx), under = map_cells[i];
                /* an overlay stamp (a building over the map's own ground)
                 * keeps the ground that was there */
                if (t->mflags[v] & MTF_OVERLAY) {
                    if (under < CELL_PATH && (t->mflags[under] & MTF_GROUND)) map_ground[i] = under;
                    else if (!(under < CELL_PATH && (t->mflags[under] & MTF_OVERLAY)))
                        map_ground[i] = m->ground ? m->ground[i] : map_infer_ground(m, x, y);
                }
                map_cells[i] = v;
            }
    }
    map_apply_patches(m, t);
    for (int i = 0; i < m->decor_count; i++) {
        const DecorPlace *p = &m->decor[i];
        const DecorDef *d = &DECOR_DEFS[m->tileset][p->kind];
        for (int dy = 0; dy < d->h; dy++)
            for (int dx = 0; dx < d->w; dx++) {
                int x = p->x + dx, y = p->y + dy;
                if (x < m->w && y < m->h) map_decor[y * m->w + x] = (u8)(i + 1);
            }
    }
    elev_decode(m);
}

static u16 map_cell(int x, int y)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return tset()->oob;
    return map_cells[y * map_w + x];
}

/* Ground under an overlay cell (the tileset's default outside the map). */
static u16 map_ground_at(int x, int y)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return tset()->ground;
    return map_ground[y * map_w + x];
}

/* Decor instance covering a cell (or 0), its sub-cell index in the kind's
 * own row-major layout (hflip resolved) and the kind's definition. */
static const DecorPlace *decor_at(int x, int y, int *sub, const DecorDef **def)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 0;
    int i = map_decor[y * map_w + x];
    if (!i) return 0;
    const DecorPlace *p = &MAPS[cur_map].decor[i - 1];
    const DecorDef *d = &DECOR_DEFS[map_tileset][p->kind];
    int dx = x - p->x, dy = y - p->y;
    if (p->flags & DF_HFLIP) dx = d->w - 1 - dx;
    if (sub) *sub = dy * d->w + dx;
    if (def) *def = d;
    return p;
}

static int terrain_attr(int tileset, int v)
{
    if (v == CELL_PATH) return 0;
    if (v == CELL_WATER) return A_SOLID | A_WATER;
    if (v >= TILESETS[tileset].meta_count) return A_SOLID;
    return TILESETS[tileset].attr[v];
}

static int is_door_cell(int v)
{
    return v < CELL_PATH && (terrain_attr(map_tileset, v) & A_DOOR);
}

static int travel_attr(int x, int y, int a);
static int farm_cell_attr(int x, int y, int a);      /* farm.c: trees, sprinklers, workers, berry bushes */

/* Terrain and decor only (no map objects). */
static int cell_attr_raw(int x, int y)
{
    int a = terrain_attr(map_tileset, map_cell(x, y));
    int sub;
    const DecorDef *d;
    if (decor_at(x, y, &sub, &d)) {
        if (d->floor & (1u << sub)) a &= ~(A_SOLID | A_WATER | A_LEDGE);
        if (d->solid & (1u << sub)) a |= A_SOLID;
    }
    return elev_attr(x, y, a);
}

static int cell_attr(int x, int y)
{
    return farm_cell_attr(x, y, travel_attr(x, y, cell_attr_raw(x, y)));
}

/* ---------------- rendering ---------------- */

static s16 ring_x[16][16], ring_y[16][16]; /* map cell cached in each ring slot */
static int cam_x, cam_y;
static int cam_scripted;
static int field_anim_frame;
#include "field_tiles.c"
/* World-space origin keeps both maps on the same ring slots during an edge. */
static int seam_origin_x;
static int seam_pending = MAP_NONE;
static int seam_entering;
static struct {
    int map, origin, ready, preview, preparing, progress, y0, rejected;
    s16 x[16][16], y[16][16];
    u16 bottom[16][16][4], mid[16][16][4], top[16][16][4];
} seam EWRAM_BSS;

/* Predecoded neighbour terrain stays in a second EWRAM bank. Switching
 * pointers is bounded work; the GBA's single elevation grid is untouched
 * while flat edge previews render (full elevation decodes on arrival). */
static void seam_use_neighbour(void)
{
    map_cells = seam_bank ? map_cells_store : seam_cells_store;
    map_ground = seam_bank ? map_ground_store : seam_ground_store;
    map_decor = seam_bank ? map_decor_store : seam_decor_store;
}

static void seam_use_current(void)
{
    map_cells = seam_bank ? seam_cells_store : map_cells_store;
    map_ground = seam_bank ? seam_ground_store : map_ground_store;
    map_decor = seam_bank ? seam_decor_store : map_decor_store;
}

#define STAGED_CELL_MAX 176
typedef struct {
    s16 wx, wy;
    u16 bottom[4], mid[4], top[4];
} StagedCell;
EWRAM_BSS static StagedCell staged_cells[STAGED_CELL_MAX];
static int staged_cell_count;
static int staged_cam_x, staged_cam_y;
static u8 field_cells_staged;

static void ring_invalidate(void)
{
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            ring_x[y][x] = ring_y[y][x] = -32768;
    field_cells_staged = 0;
}

static int same_kind(int v, int x, int y)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 1;
    int n = map_cells[y * map_w + x];
    /* paths run right up to doorsteps, and into found hidden passages (elev.c) */
    return n == v || (v == CELL_PATH && (is_door_cell(n) || elev_found(x, y)));
}

/* Whether the ground at (x, y) takes the tileset's second path drawing
 * (a path through sand or cobbles). A tree counts as its ground. */
static int path_alt_at(int x, int y)
{
    const TilesetDef *t = tset();
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 0;
    unsigned n = map_cells[y * map_w + x];
    if (n >= t->meta_count) return 0;
    if (t->mflags[n] & MTF_OVERLAY) n = map_ground[y * map_w + x];
    return t->path_alt_of[n];
}

/* 8x8 autotile quadrants for a path/water cell. */
static void autotile_quads(int v, int x, int y, u16 out[4])
{
    const TilesetDef *t = tset();
    const u16 (*q)[5] = v == CELL_PATH ? t->path_q : t->water_q;
    static const s8 qdx[4] = { -1, 1, -1, 1 }, qdy[4] = { -1, -1, 1, 1 };
    for (int c = 0; c < 4; c++) {
        if (!q) {
            out[c] = 0;
            continue;
        }
        int vs = same_kind(v, x, y + qdy[c]);
        int hs = same_kind(v, x + qdx[c], y);
        int ds = same_kind(v, x + qdx[c], y + qdy[c]);
        int variant = vs && hs ? (ds ? 0 : 1) : (vs ? 2 : (hs ? 3 : 4));
        out[c] = q[c][variant];
        if (v == CELL_PATH && variant && t->path_alt_q) {
            /* the neighbour this quadrant's edge shows */
            int nx = x + (variant == 3 ? 0 : qdx[c]), ny = y + (variant == 2 || variant == 4 ? 0 : qdy[c]);
            if (path_alt_at(nx, ny)) out[c] = t->path_alt_q[c][variant];
        }
    }
}

/* Whether cell (x, y) is the ground blend group b fades into: an edge is
 * drawn only against those (grass around sand, ash around mud...), never
 * against water, paths, buildings or other grounds. A tree counts as the
 * ground it stands on; beyond the map there is no edge. */
static int blend_outer_at(int b, int x, int y)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 0;
    int n = map_cells[y * map_w + x];
    if (n >= CELL_PATH) return 0;
    const TilesetDef *t = tset();
    if (t->mflags[n] & MTF_OVERLAY) n = map_ground[y * map_w + x];
    return (t->blend_outer[n] >> b) & 1;
}

/* Ground blends (sand on grass, mud on ash...): the 8x8 quadrants of a
 * blended ground cell that border its surrounding ground fade into it (see
 * tools/gen_field_gfx.py blend_quads; two edge sets, picked per quadrant by
 * the cell hash, keep the edge from repeating). Quadrants inside keep the
 * cell's own tiles. */
static void blend_quads(int v, int x, int y, u16 q[4])
{
    const TilesetDef *t = tset();
    if (!t->blend_of || v >= CELL_PATH) return;
    int b = t->blend_of[v];
    if (!b) return;
    b--;
    static const s8 qdx[4] = { -1, 1, -1, 1 }, qdy[4] = { -1, -1, 1, 1 };
    unsigned h = cell_hash(x, y);
    for (int c = 0; c < 4; c++) {
        int vs = !blend_outer_at(b, x, y + qdy[c]);
        int hs = !blend_outer_at(b, x + qdx[c], y);
        int variant = vs && hs ? (blend_outer_at(b, x + qdx[c], y + qdy[c]) ? 1 : 0) : (vs ? 2 : (hs ? 3 : 4));
        if (variant) q[c] = t->blend_q[b][(h >> (c * 2 + 3)) & 1][c][variant];
    }
}

/* Masses: overlay cells of one group (a forest of TREE_TOP / TREE_BOTTOM)
 * are drawn as one canopy. Each cell takes the piece its eight neighbours
 * select (gfx_field.h mass_pick; tools/tiles2/engine/assemble.py renders
 * every neighbourhood). Beyond the map the out-of-bounds cell counts. */
static int mass_same(int g, int x, int y)
{
    const TilesetDef *t = tset();
    unsigned n = (x < 0 || y < 0 || x >= map_w || y >= map_h) ? t->oob : map_cells[y * map_w + x];
    return n < t->meta_count && t->mass_of[n] == g;
}

static const u16 *mass_piece(int v, int x, int y)
{
    const TilesetDef *t = tset();
    if (!t->mass_of || v >= t->meta_count || !t->mass_of[v]) return 0;
    int g = t->mass_of[v];
    static const s8 ndx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }, ndy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    int m = 0;
    for (int i = 0; i < 8; i++)
        if (mass_same(g, x + ndx[i], y + ndy[i])) m |= 1 << i;
    return t->mass_meta[t->mass_pick[g - 1][m]];
}

/* Resolve a decor entry (local tile + 1) against the kind's VRAM block. */
static u16 decor_entry(u16 e, int kind)
{
    if (!e || !decor_base[kind]) return 0;
    int local = e & 1023;
    if (!local || local > DECOR_DEFS[map_tileset][kind].tile_count) {
        field_tiles_failed = 1;
        return 0;
    }
    return (u16)(FIELD_DECOR_ENTRY | (e & 0xFC00) | (decor_base[kind] + local - 1));
}

/* Hook for cells whose look changes at run time (farm soil and crops,
 * berry patches, puzzle pieces drawn into the map). Return 1 after filling
 * the three layers yourself. See farm.c / travel.c. */
static int dyn_cell(int mx, int my, u16 bottom[4], u16 mid[4], u16 top[4]);

static void render_cell_compute(int mx, int my, u16 bottom[4], u16 mid[4], u16 top[4])
{
    const TilesetDef *t = tset();
    int v = map_cell(mx, my);
    mid[0] = mid[1] = mid[2] = mid[3] = 0;
    if (v == CELL_PATH || v == CELL_WATER) {
        autotile_quads(v, mx, my, bottom);
        for (int i = 0; i < 4; i++) top[i] = 0;
    } else if (t->mflags[v] & MTF_OVERLAY) {
        /* a tree: ground beneath on BG0, trunk on BG2, crown on BG3 */
        int g = map_ground_at(mx, my);
        const u16 *mp = mass_piece(v, mx, my);
        int above = (t->meta_top[v][0] | t->meta_top[v][1] | t->meta_top[v][2] | t->meta_top[v][3]) != 0;
        for (int i = 0; i < 4; i++) {
            bottom[i] = t->meta_bottom[g][i];
            mid[i] = mp ? (above ? 0 : mp[i]) : t->meta_bottom[v][i];
            top[i] = mp ? (above ? mp[i] : 0) : t->meta_top[v][i];
        }
        blend_quads(g, mx, my, bottom);
    } else {
        for (int i = 0; i < 4; i++) {
            bottom[i] = t->meta_bottom[v][i];
            top[i] = t->meta_top[v][i];
        }
        blend_quads(v, mx, my, bottom);
    }
    elev_render_base(mx, my, mid);
    int sub;
    const DecorDef *d;
    const DecorPlace *p = decor_at(mx, my, &sub, &d);
    if (p) {
        const u16 *e = decor_meta[d->meta_first + sub];
        u16 q[4];
        if (p->flags & DF_HFLIP) {
            static const u8 SWAP[4] = { 1, 0, 3, 2 };
            for (int i = 0; i < 4; i++) {
                u16 x = decor_entry(e[SWAP[i]], p->kind);
                q[i] = x ? (u16)(x ^ 0x0400) : 0;
            }
        } else {
            for (int i = 0; i < 4; i++) q[i] = decor_entry(e[i], p->kind);
        }
        u16 *dst = (d->top & (1u << sub)) ? top : mid;
        for (int i = 0; i < 4; i++) dst[i] = q[i];
    }
    if (map_elevated) elev_render_cover(mx, my, bottom, mid, top);
    if (!seam.preview) dyn_cell(mx, my, bottom, mid, top);
    for (int i = 0; i < 4; i++) {
        bottom[i] = field_tile_entry(bottom[i]);
        mid[i] = field_tile_entry(mid[i]);
        top[i] = field_tile_entry(top[i]);
    }
}

static void render_cell(int mx, int my)
{
    int wx = mx + (seam.preview ? seam.origin : seam_origin_x);
    int rx = wx & 15, ry = my & 15;
    if (!seam.preview) {
        if (ring_x[ry][rx] == wx && ring_y[ry][rx] == my) return;
        ring_x[ry][rx] = (s16)wx;
        ring_y[ry][rx] = (s16)my;
    }
    u16 bottom[4], mid[4], top[4];
    render_cell_compute(mx, my, bottom, mid, top);
    if (seam.preview) {
        /* A newly prepared neighbour replaces any cached boundary filler. */
        if (ring_x[ry][rx] == wx && ring_y[ry][rx] == my) ring_x[ry][rx] = -32768;
        seam.x[ry][rx] = (s16)wx;
        seam.y[ry][rx] = (s16)my;
        for (int i = 0; i < 4; i++) {
            seam.bottom[ry][rx][i] = bottom[i];
            seam.mid[ry][rx][i] = mid[i];
            seam.top[ry][rx][i] = top[i];
        }
        return;
    }
    u16 *b = VRAM_MAP(SB_FIELD_BOTTOM), *tp = VRAM_MAP(SB_FIELD_TOP), *m = VRAM_MAP(SB_PANEL);
    int idx = ry * 2 * 32 + rx * 2;
    static const u8 OFF[4] = { 0, 1, 32, 33 };
    for (int i = 0; i < 4; i++) {
        b[idx + OFF[i]] = bottom[i];
        m[idx + OFF[i]] = mid[i];
        tp[idx + OFF[i]] = top[i];
    }
}

/* Force a cell to be redrawn (after its look changed at run time). */
__attribute__((unused)) static void field_redraw_cell(int mx, int my)
{
    ring_x[my & 15][(mx + seam_origin_x) & 15] = -32768;
    field_cells_staged = 0;
}

static int floor_div16(int v)
{
    return v >= 0 ? v >> 4 : -((15 - v) >> 4);
}

/* Stage newly dirty viewport cells during VDraw so present() flushes fast in VBlank. */
static void field_stage_view(void)
{
    int x0 = floor_div16(cam_x), y0 = floor_div16(cam_y);
    staged_cell_count = 0;
    field_staging_active = 1;
    for (int my = y0; my <= y0 + 10; my++)
        for (int wx = x0; wx <= x0 + 15; wx++) {
            int rx = wx & 15, ry = my & 15;
            if (ring_x[ry][rx] == wx && ring_y[ry][rx] == my) continue;
            if (staged_cell_count >= STAGED_CELL_MAX) {
                field_staging_active = 0;
                staged_cell_count = 0;
                field_cells_staged = 0;
                return;
            }
            StagedCell *c = &staged_cells[staged_cell_count++];
            c->wx = (s16)wx;
            c->wy = (s16)my;
            if (wx >= seam_origin_x && wx < seam_origin_x + map_w) {
                render_cell_compute(wx - seam_origin_x, my, c->bottom, c->mid, c->top);
            } else if (seam.ready && seam.x[ry][rx] == wx && seam.y[ry][rx] == my) {
                for (int i = 0; i < 4; i++) {
                    c->bottom[i] = seam.bottom[ry][rx][i];
                    c->mid[i] = seam.mid[ry][rx][i];
                    c->top[i] = seam.top[ry][rx][i];
                }
            } else {
                render_cell_compute(wx - seam_origin_x, my, c->bottom, c->mid, c->top);
            }
        }
    field_staging_active = 0;
    staged_cam_x = cam_x;
    staged_cam_y = cam_y;
    field_cells_staged = 1;
}

/* Write any newly visible cells; called in vblank (or directly by unit tests). */
static void travel_dark_present(void);

static void field_render_view(void)
{
    /* The scroll first, right after OAM (main.c present): writing a row or
     * column of new cells can run tens of lines past vblank, and with the
     * scroll written after it the top of the screen showed last frame's
     * scroll under this frame's sprites (a 1-2 px slip against the deck
     * edge while the camera moved). The new cells are at the edges and are
     * written top to bottom, ahead of the beam. */
    REG_BG0HOFS = (u16)cam_x;
    REG_BG0VOFS = (u16)cam_y;
    REG_BG3HOFS = (u16)cam_x;
    REG_BG3VOFS = (u16)cam_y;
    REG_BG2HOFS = (u16)cam_x;
    REG_BG2VOFS = (u16)cam_y;
    travel_dark_present();
    if (seam_pending != MAP_NONE) {
        const MapDef *dest = &MAPS[seam_pending];
        for (int i = 0; i < dest->decor_count; i++) {
            int k = dest->decor[i].kind;
            if (decor_base[k]) continue;
            if (!field_tiles_load_decor(k)) {
                seam.rejected = seam_pending;
                seam_pending = MAP_NONE;
                seam.ready = seam.preparing = 0;
            }
            break; /* stage a single decor block per vblank */
        }
    }
    field_tiles_flush();
    if (field_cells_staged && staged_cam_x == cam_x && staged_cam_y == cam_y) {
        u16 *b = VRAM_MAP(SB_FIELD_BOTTOM), *m = VRAM_MAP(SB_PANEL), *tp = VRAM_MAP(SB_FIELD_TOP);
        static const u8 off[4] = { 0, 1, 32, 33 };
        for (int i = 0; i < staged_cell_count; i++) {
            const StagedCell *c = &staged_cells[i];
            int rx = c->wx & 15, ry = c->wy & 15;
            int idx = ry * 64 + rx * 2;
            for (int q = 0; q < 4; q++) {
                b[idx + off[q]] = c->bottom[q];
                m[idx + off[q]] = c->mid[q];
                tp[idx + off[q]] = c->top[q];
            }
            ring_x[ry][rx] = c->wx;
            ring_y[ry][rx] = c->wy;
        }
        field_cells_staged = 0;
        staged_cell_count = 0;
        return;
    }
    field_cells_staged = 0;
    staged_cell_count = 0;
    int x0 = floor_div16(cam_x), y0 = floor_div16(cam_y);
    for (int my = y0; my <= y0 + 10; my++)
        for (int wx = x0; wx <= x0 + 15; wx++) {
            int rx = wx & 15, ry = my & 15;
            if (wx >= seam_origin_x && wx < seam_origin_x + map_w) {
                render_cell(wx - seam_origin_x, my);
            } else if (seam.ready && seam.x[ry][rx] == wx && seam.y[ry][rx] == my) {
                if (ring_x[ry][rx] == wx && ring_y[ry][rx] == my) continue;
                u16 *b = VRAM_MAP(SB_FIELD_BOTTOM), *m = VRAM_MAP(SB_PANEL), *t = VRAM_MAP(SB_FIELD_TOP);
                int idx = ry * 64 + rx * 2;
                static const u8 off[4] = { 0, 1, 32, 33 };
                for (int i = 0; i < 4; i++) {
                    b[idx + off[i]] = seam.bottom[ry][rx][i];
                    m[idx + off[i]] = seam.mid[ry][rx][i];
                    t[idx + off[i]] = seam.top[ry][rx][i];
                }
                ring_x[ry][rx] = (s16)wx;
                ring_y[ry][rx] = (s16)my;
            } else {
                /* Small rooms and edges without a neighbour still own every
                 * visible ring slot: use this area's out-of-bounds terrain. */
                render_cell(wx - seam_origin_x, my);
            }
        }
}

/* ---------------- tileset, decor & weather palettes ---------------- */

static int storm_active(void)
{
    return !(flag(FLAG_STORM_CALMED)) && (flag(FLAG_STARTER)) &&
           (MAPS[cur_map].flags & MF_OUTDOOR) && !(MAPS[cur_map].flags & MF_DEBUG);
}

/* Storm light: the palette mixed toward a cold grey-blue. */
static u16 storm_tint(u16 c)
{
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    r = r * 72 / 100 + 3;
    g = g * 76 / 100 + 3;
    b = b * 80 / 100 + 5;
    return RGB15(clampi(r, 0, 31), clampi(g, 0, 31), clampi(b, 0, 31));
}

/* Extra tint for the field palettes (time of day, the Ashen March...);
 * time.c owns it. Returns the colour unchanged when there is no tint. */
static u16 field_tint(u16 c);

/* The Ashen March haze and ash-fall (MF_ASH) until OSSUREX is answered:
 * world/grim/scripts.c. */
static int grim_ash_active(int map);
/* Matching tilesets can still have different map-dependent palette tints. */
static int time_raining_here(void);
static int edge_palette_compatible(int source, int dest)
{
    if (MAPS[source].tileset != MAPS[dest].tileset) return 0;
    int storm_source = flag(FLAG_STARTER) && !flag(FLAG_STORM_CALMED) &&
        (MAPS[source].flags & MF_OUTDOOR) && !(MAPS[source].flags & MF_DEBUG);
    int storm_dest = flag(FLAG_STARTER) && !flag(FLAG_STORM_CALMED) &&
        (MAPS[dest].flags & MF_OUTDOOR) && !(MAPS[dest].flags & MF_DEBUG);
    const MapDef *a = &MAPS[source], *b = &MAPS[dest];
    int tint_source = !!(a->flags & MF_OUTDOOR) && !(a->flags & (MF_NIGHTLESS | MF_DEBUG));
    int tint_dest = !!(b->flags & MF_OUTDOOR) && !(b->flags & (MF_NIGHTLESS | MF_DEBUG));
    int saved_map = cur_map;
    cur_map = source;
    int rain_source = time_raining_here();
    cur_map = dest;
    int rain_dest = time_raining_here();
    cur_map = saved_map;
    return !!storm_source == !!storm_dest &&
           !!grim_ash_active(source) == !!grim_ash_active(dest) &&
           tint_source == tint_dest && rain_source == rain_dest;
}
static u16 grim_ash_tint(u16 c);
static void grim_draw_ash(void);
static void field_sprite_cache_invalidate(void);

/* Verified water-exclusive and hearth/lantern-exclusive palette FX slots. */
EWRAM_BSS static u16 base_bg_palette[128];
EWRAM_BSS static u16 pal_seen_t[FIELD_TILE_IDS];
static u8 water_pal_bank, water_pal_count, water_pal_idx[4];
static u8 hearth_pal_count, hearth_pal_bank[4], hearth_pal_idx[4];
static int pal_fx_map = -1, pal_fx_tileset = -1;

static void pal_mark_entry_cached(const u32 *tiles_base, int tile_limit, u16 e, u16 mask[8], int cache_shift)
{
    if (!e) return;
    int tid = e & 1023, bank = (e >> 12) & 7;
    if (tid >= tile_limit) return;
    if (cache_shift >= 0) {
        u16 bit = (u16)(1u << (bank + cache_shift));
        if (pal_seen_t[tid] & bit) return;
        pal_seen_t[tid] |= bit;
    }
    const u32 *tp = tiles_base + tid * 8;
    u16 m = 0;
    for (int r = 0; r < 8; r++) {
        u32 w = tp[r];
        while (w) {
            int c = (int)(w & 15u);
            if (c) m |= (u16)(1u << c);
            w >>= 4;
        }
    }
    mask[bank] |= m;
}

static int dk_is_water_fx(int k)
{
    return k == DK_FOUNTAIN || k == DK_WATER_TROUGH ||
           k == DK_WILD_WATERFALL || k == DK_WILD_RIVER_FOAM;
}

static int dk_is_primary_fire(int k)
{
    return k == DK_FIREPLACE || k == DK_HEAL_MACHINE || k == DK_BRICK_OVEN ||
           k == DK_OLD_HEARTH || k == DK_CAMPFIRE || k == DK_BRAZIER ||
           k == DK_FURNACE || k == DK_LANTERN_POST || k == DK_LANTERN_RACK ||
           k == DK_STONE_LANTERN || k == DK_GR_LANTERN || k == DK_MOON_LANTERN;
}

static int dk_is_warm_shared(int k)
{
    return k == DK_STOVE || k == DK_FLOOR_LAMP || k == DK_COOKTOP ||
           k == DK_CAULDRON || k == DK_RESONANCE_COIL || k == DK_DYNAMO;
}

static void field_detect_pal_fx(void)
{
    const TilesetDef *t = tset();
    const MapDef *m = &MAPS[cur_map];
    u16 used_water[8] = { 0 }, used_other[8] = { 0 };
    u16 used_fire[8] = { 0 }, used_nonfire[8] = { 0 };
    pal_fx_map = cur_map;
    pal_fx_tileset = map_tileset;
    water_pal_bank = water_pal_count = 0;
    hearth_pal_count = 0;
    fill32(pal_seen_t, 0, FIELD_TILE_IDS / 2);

    if (t->water_q) {
        for (int q = 0; q < 4; q++)
            pal_mark_entry_cached(t->tiles, t->tile_count, t->water_q[q][0], used_water, -1);
    }
    for (int mi = 0; mi < t->meta_count; mi++) {
        int is_w = (t->attr[mi] & A_WATER) != 0;
        for (int q = 0; q < 4; q++) {
            u16 eb = t->meta_bottom[mi][q], et = t->meta_top[mi][q];
            if (is_w) {
                pal_mark_entry_cached(t->tiles, t->tile_count, eb, used_water, -1);
                pal_mark_entry_cached(t->tiles, t->tile_count, et, used_water, -1);
            } else {
                pal_mark_entry_cached(t->tiles, t->tile_count, eb, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, et, used_other, 0);
            }
            pal_mark_entry_cached(t->tiles, t->tile_count, eb, used_nonfire, 8);
            pal_mark_entry_cached(t->tiles, t->tile_count, et, used_nonfire, 8);
        }
    }
    if (t->path_q) {
        for (int q = 0; q < 4; q++)
            for (int v = 0; v < 5; v++) {
                u16 e = t->path_q[q][v];
                pal_mark_entry_cached(t->tiles, t->tile_count, e, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, e, used_nonfire, 8);
            }
    }
    if (t->blend_of && t->blend_q) {
        int max_b = 0;
        for (int mi = 0; mi < t->meta_count; mi++)
            if (t->blend_of[mi] > max_b) max_b = t->blend_of[mi];
        for (int b = 0; b < max_b; b++)
            for (int e = 0; e < 2; e++)
                for (int q = 0; q < 4; q++)
                    for (int v = 1; v < 5; v++) {
                        u16 qe = t->blend_q[b][e][q][v];
                        pal_mark_entry_cached(t->tiles, t->tile_count, qe, used_other, 0);
                        pal_mark_entry_cached(t->tiles, t->tile_count, qe, used_nonfire, 8);
                    }
    }
    if (t->mass_of && t->mass_pick && t->mass_meta) {
        int max_g = 0, max_p = -1;
        for (int mi = 0; mi < t->meta_count; mi++)
            if (t->mass_of[mi] > max_g) max_g = t->mass_of[mi];
        for (int g = 0; g < max_g; g++)
            for (int mask = 0; mask < 256; mask++) {
                int p = t->mass_pick[g][mask];
                if (p > max_p) max_p = p;
            }
        for (int p = 0; p <= max_p; p++)
            for (int q = 0; q < 4; q++) {
                u16 qe = t->mass_meta[p][q];
                pal_mark_entry_cached(t->tiles, t->tile_count, qe, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, qe, used_nonfire, 8);
            }
    }
    if (t->elev) {
        const ElevArt *ea = t->elev;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                u16 a = ea->face[i][j], b = ea->stairs[i][j], c = ea->deck_h[i][j], d = ea->deck_v[i][j];
                pal_mark_entry_cached(t->tiles, t->tile_count, a, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, b, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, c, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, d, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, a, used_nonfire, 8);
                pal_mark_entry_cached(t->tiles, t->tile_count, b, used_nonfire, 8);
                pal_mark_entry_cached(t->tiles, t->tile_count, c, used_nonfire, 8);
                pal_mark_entry_cached(t->tiles, t->tile_count, d, used_nonfire, 8);
            }
            for (int j = 0; j < 5; j++) {
                u16 a = ea->rim[i][j];
                pal_mark_entry_cached(t->tiles, t->tile_count, a, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, a, used_nonfire, 8);
            }
            for (int j = 0; j < 2; j++) {
                u16 a = ea->ledge[i][j];
                pal_mark_entry_cached(t->tiles, t->tile_count, a, used_other, 0);
                pal_mark_entry_cached(t->tiles, t->tile_count, a, used_nonfire, 8);
            }
            pal_mark_entry_cached(t->tiles, t->tile_count, ea->shadow[i], used_other, 0);
            pal_mark_entry_cached(t->tiles, t->tile_count, ea->mouth[i], used_other, 0);
            pal_mark_entry_cached(t->tiles, t->tile_count, ea->shadow[i], used_nonfire, 8);
            pal_mark_entry_cached(t->tiles, t->tile_count, ea->mouth[i], used_nonfire, 8);
        }
    }
    u32 seen_dk[10] = { 0 };
    int has_primary_fire = 0;
    for (int i = 0; i < m->decor_count; i++) {
        int k = m->decor[i].kind;
        if (k < 0 || k >= DK_COUNT) continue;
        if ((seen_dk[k >> 5] >> (k & 31)) & 1u) continue;
        seen_dk[k >> 5] |= 1u << (k & 31);
        const DecorDef *d = &DECOR_DEFS[map_tileset][k];
        if (!d->w || !d->tile_count) continue;
        int wskip = dk_is_water_fx(k);
        int pf = dk_is_primary_fire(k);
        int ws = dk_is_warm_shared(k);
        if (pf) has_primary_fire = 1;
        for (int f = 0; f < d->frames; f++) {
            const u32 *dt = decor_tiles + (d->tile_first + f * d->tile_count) * 8;
            for (int sub = 0; sub < d->w * d->h; sub++) {
                for (int q = 0; q < 4; q++) {
                    u16 e = decor_meta[d->meta_first + sub][q];
                    if (!e) continue;
                    int local = (e & 1023) - 1;
                    if ((unsigned)local >= d->tile_count) continue;
                    u16 de = (u16)((e & 0xF000) | local);
                    if (!wskip) pal_mark_entry_cached(dt, d->tile_count, de, used_other, -1);
                    if (pf) pal_mark_entry_cached(dt, d->tile_count, de, used_fire, -1);
                    else if (!ws) pal_mark_entry_cached(dt, d->tile_count, de, used_nonfire, -1);
                }
            }
        }
    }

    int best_b = -1, best_cnt = 1;
    for (int b = 0; b < 8; b++) {
        u16 ex = (u16)(used_water[b] & ~used_other[b] & ~1u);
        int cnt = 0;
        for (int c = 1; c < 16; c++)
            if ((ex >> c) & 1) cnt++;
        if (cnt > best_cnt) {
            best_cnt = cnt;
            best_b = b;
        }
    }
    if (best_b >= 0) {
        u16 ex = (u16)(used_water[best_b] & ~used_other[best_b] & ~1u);
        u8 idxs[15];
        int lums[15], n = 0;
        for (int c = 1; c < 16; c++) {
            if (!((ex >> c) & 1)) continue;
            u16 rgb = t->palettes[best_b][c];
            int r = rgb & 31, g = (rgb >> 5) & 31, bl = (rgb >> 10) & 31;
            idxs[n] = (u8)c;
            lums[n] = r * 3 + g * 6 + bl;
            n++;
        }
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && lums[j] < lums[j - 1]; j--) {
                int tl = lums[j]; lums[j] = lums[j - 1]; lums[j - 1] = tl;
                u8 ti = idxs[j]; idxs[j] = idxs[j - 1]; idxs[j - 1] = ti;
            }
        water_pal_bank = (u8)best_b;
        int start = n > 4 ? n - 4 : 0;
        for (int i = start; i < n && water_pal_count < 4; i++)
            water_pal_idx[water_pal_count++] = idxs[i];
    }

    if (has_primary_fire) {
        for (int b = 0; b < 8 && hearth_pal_count < 4; b++) {
            u16 ex = (u16)(used_fire[b] & ~used_nonfire[b] & ~1u);
            for (int c = 1; c < 16 && hearth_pal_count < 4; c++) {
                if (!((ex >> c) & 1)) continue;
                u16 rgb = t->palettes[b][c];
                int r = rgb & 31, g = (rgb >> 5) & 31, bl = (rgb >> 10) & 31;
                if (r >= 20 && r >= g && g > bl && r - bl >= 8) {
                    hearth_pal_bank[hearth_pal_count] = (u8)b;
                    hearth_pal_idx[hearth_pal_count] = (u8)c;
                    hearth_pal_count++;
                }
            }
        }
    }
}

static void field_apply_pal_fx(void)
{
    if (water_pal_count >= 2) {
        static const s8 W_HI[4] = { 0, 1, 2, 1 };
        static const s8 W_MID[4] = { 0, 0, 1, 0 };
        int ph = (field_anim_frame >> 4) & 3;
        int base_off = water_pal_bank * 16;
        int i_hi = base_off + water_pal_idx[water_pal_count - 1];
        int i_mid = base_off + water_pal_idx[water_pal_count - 2];
        u16 ch = base_bg_palette[i_hi];
        int rh = ch & 31, gh = (ch >> 5) & 31, bh = (ch >> 10) & 31;
        int dh = W_HI[ph];
        bg_palette[i_hi] = RGB15(clampi(rh + dh, 0, 31), clampi(gh + dh, 0, 31), clampi(bh + dh, 0, 31));
        u16 cm = base_bg_palette[i_mid];
        int rm = cm & 31, gm = (cm >> 5) & 31, bm = (cm >> 10) & 31;
        int dm = W_MID[ph];
        bg_palette[i_mid] = RGB15(clampi(rm + dm, 0, 31), clampi(gm + dm, 0, 31), clampi(bm + dm, 0, 31));
    }
    if (hearth_pal_count > 0) {
        static const s8 H_PULSE[8] = { 0, 1, 2, 2, 1, 0, -1, -1 };
        int ph = (field_anim_frame >> 3) & 7;
        int d = H_PULSE[ph];
        for (int k = 0; k < hearth_pal_count; k++) {
            int idx = hearth_pal_bank[k] * 16 + hearth_pal_idx[k];
            u16 c = base_bg_palette[idx];
            int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
            bg_palette[idx] = RGB15(clampi(r + d, 0, 31), clampi(g + d / 2, 0, 31), b);
        }
    }
}

static void field_load_palettes(void)
{
    if (pal_fx_map != cur_map || pal_fx_tileset != map_tileset) field_detect_pal_fx();
    const u16 (*pal)[16] = tset()->palettes;
    int storm = storm_active(), ash = grim_ash_active(cur_map);
    for (int b = 0; b < 8; b++)
        for (int i = 0; i < 16; i++) {
            u16 c = storm ? storm_tint(pal[b][i]) : pal[b][i];
            if (ash) c = grim_ash_tint(c);
            c = field_tint(c);
            base_bg_palette[b * 16 + i] = c;
            bg_palette[b * 16 + i] = c;
        }
    u16 bd = tset()->backdrop;
    if (ash) bd = grim_ash_tint(bd);
    bd = field_tint(storm ? storm_tint(bd) : bd);
    base_bg_palette[0] = bd;
    bg_palette[0] = bd;
    field_apply_pal_fx();
}

static void travel_load_gfx(void);
static void field_load_objects(void);
static void farm_load_gfx(void);

/* ---- tall grass (grass.c): front blades over actors, rustles, wind ---- */
static void grass_tileset_loaded(void);
static void grass_present(void);
static void grass_step_into(int x, int y);
static int grass_npc_slots(void);

static void field_load_tileset(void)
{
    field_tiles_reset();
    field_sprite_cache_invalidate();
    field_detect_pal_fx();
    const MapDef *m = &MAPS[cur_map];
    for (int i = 0; i < m->decor_count; i++)
        field_tiles_load_decor(m->decor[i].kind);
    field_load_palettes();
    seam_origin_x = 0;
    seam.ready = seam.preparing = 0;
    seam.rejected = seam_pending = MAP_NONE;
    ring_invalidate();
    /* Portraits and menus reuse the field OBJ tiles and palettes. */
    field_load_objects();
    travel_load_gfx();
    farm_load_gfx();
    grass_tileset_loaded();
}

/* Decode the adjacent map once, then render four offscreen border cells per
 * field frame. Both decoded maps are backed up in EWRAM while rendering; the
 * active game arrays, actors, objects and save bits remain authoritative. The
 * eight-column strip covers every neighbour cell visible before crossing. */
static int seam_can_preview(int dest, int side)
{
    const MapDef *d = &MAPS[dest];
    if (!edge_palette_compatible(cur_map, dest) || cur_map == MAP_WILLOW_ACRE ||
        dest == MAP_WILLOW_ACRE || seam.rejected == dest ||
        (MAPS[cur_map].elev && d->elev) ||
        d->w < 16 || d->h != map_h || d->h > 40 || map_h > 40 ||
        MAPS[cur_map].link_off[side] ||
        d->link_off[side == LINK_E ? LINK_W : LINK_E] ||
        d->link[side == LINK_E ? LINK_W : LINK_E] != cur_map ||
        field_tiles_failed) return 0;
    /* Reserve enough for any terrain revealed after crossing, not merely
     * the tiles seen so far. Incompatible/oversized pairs use a normal fade. */
    int wanted = tset()->tile_count + field_decor_tiles;
    u8 seen[DK_COUNT] = { 0 };
    for (int i = 0; i < d->decor_count; i++) {
        int k = d->decor[i].kind;
        if (!decor_base[k] && !seen[k]) {
            wanted += DECOR_DEFS[map_tileset][k].tile_count;
            seen[k] = 1;
        }
    }
    if (wanted > SCENE_TILE_MAX) return 0;
    /* Berry plots depend on live farm state in the other map. */
    for (int i = 0; i < d->obj_count; i++)
        if (d->objs[i].kind == OBJ_BERRY &&
            (side == LINK_E ? d->objs[i].x < 8 : d->objs[i].x >= d->w - 8)) return 0;
    return 1;
}

static void seam_prepare(int dest, int origin, int side)
{
    if (!seam_can_preview(dest, side)) return;
    if (seam.ready && seam.map == dest && seam.origin == origin) {
        int probe = side == LINK_E ? 0 : MAPS[dest].w - 8;
        int wx = origin + probe;
        int y0 = floor_div16(cam_y);
        for (int y = y0 - 1; y <= y0 + 12; y++) {
            int rx = wx & 15, ry = y & 15;
            if (seam.x[ry][rx] == wx && seam.y[ry][rx] == y) continue;
            int source = cur_map, source_w = map_w, source_h = map_h;
            int elevated = map_elevated;
            seam_use_neighbour();
            cur_map = dest;
            map_w = MAPS[dest].w;
            map_h = MAPS[dest].h;
            map_elevated = 0; /* same flat border approved at preparation */
            seam.preview = 1;
            for (int x = probe; x < probe + 8; x++) render_cell(x, y);
            seam.preview = 0;
            seam_use_current();
            cur_map = source;
            map_w = (u8)source_w;
            map_h = (u8)source_h;
            map_elevated = (u8)elevated;
            break; /* one predictive row per frame */
        }
        return;
    }
    seam_pending = dest;
    for (int i = 0; i < MAPS[dest].decor_count; i++)
        if (!decor_base[MAPS[dest].decor[i].kind]) return;
    seam_pending = MAP_NONE;
    int source = cur_map, source_w = map_w, source_h = map_h;
    int dest_w = MAPS[dest].w, dest_h = MAPS[dest].h;
    int source_elevated = map_elevated;
    if (!seam.preparing || seam.map != dest || seam.origin != origin) {
        seam.map = dest;
        seam.origin = origin;
        seam.ready = 0;
        seam.preparing = 1;
        seam.progress = 0;
        seam.y0 = floor_div16(cam_y) - 2;
        seam_use_neighbour();
        cur_map = dest;
        map_w = (u8)dest_w;
        map_h = (u8)dest_h;
        map_decode(dest);
        /* Elevation data can share the single array only if the preview
         * border is flat; otherwise use the ordinary palette-safe fade. */
        int probe = side == LINK_E ? 0 : dest_w - 8;
        for (int y = 0; y < dest_h; y++)
            for (int x = probe; x < probe + 8; x++)
                if (map_elevated && map_elev[y * dest_w + x]) {
                    seam.preparing = 0;
                    seam.rejected = dest;
                }
        seam_use_current();
        cur_map = source;
        map_w = (u8)source_w;
        map_h = (u8)source_h;
        map_elevated = (u8)source_elevated;
        return;
    }
    seam_use_neighbour();
    cur_map = dest;
    map_w = (u8)dest_w;
    map_h = (u8)dest_h;
    map_elevated = 0; /* the preview border was checked to be flat */
    seam.preview = 1;
    int probe = side == LINK_E ? 0 : dest_w - 8;
    int row = seam.progress / 8, col = seam.progress & 7;
    for (int x = col; x < col + 4; x++) render_cell(probe + x, seam.y0 + row);
    seam.preview = 0;
    seam_use_current();
    cur_map = source;
    map_w = (u8)source_w;
    map_h = (u8)source_h;
    map_elevated = (u8)source_elevated;
    seam.progress += 4;
    if (seam.progress == 128) {
        seam.preparing = 0;
        seam.ready = 1;
        ring_invalidate();
    }
}

/* Tile-data swaps for rippling water, swaying flowers and animated decor. */
static void field_animate_tiles(void)
{
    field_anim_frame++;
    const TilesetDef *t = tset();
    for (int i = 0; i < t->anim_count; i++) {
        const TileAnim *a = &t->anims[i];
        if (!a->period || field_anim_frame % a->period) continue;
        int f = field_anim_frame / a->period % a->frames;
        field_tiles_animate(a, f);
    }
    for (int k = 0; k < DK_COUNT; k++) {
        const DecorDef *d = &DECOR_DEFS[map_tileset][k];
        if (!decor_base[k] || d->frames < 2 || !d->period) continue;
        if (field_anim_frame % d->period) continue;
        int f = field_anim_frame / d->period % d->frames;
        copy32(VRAM_SCENE_TILES + decor_base[k] * 8, decor_tiles + (d->tile_first + f * d->tile_count) * 8,
               (unsigned)d->tile_count * 8);
    }
    grass_present();
    if ((field_anim_frame & 7) == 0) field_apply_pal_fx();
}

static void travel_dark_off(void);

static void field_setup_bg(void)
{
    travel_dark_off();
    REG_BG0CNT = BGCNT_CHARBLOCK(0) | BGCNT_SCREENBLOCK(SB_FIELD_BOTTOM) | BGCNT_PRIO(3);
    REG_BG3CNT = BGCNT_CHARBLOCK(0) | BGCNT_SCREENBLOCK(SB_FIELD_TOP) | BGCNT_PRIO(1);
    /* BG2 = decor layer (below people) while in the field */
    REG_BG2CNT = BGCNT_CHARBLOCK(0) | BGCNT_SCREENBLOCK(SB_PANEL) | BGCNT_PRIO(2);
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_BG3 | DCNT_OBJ | DCNT_OBJ_1D;
    ring_invalidate();
}

/* ---------------- map loading & queries ---------------- */

static void kin_place(KinActor *k, int species, int lustrous, int x, int y, int facing)
{
    k->a.x = (s16)x;
    k->a.y = (s16)y;
    k->a.ox = k->a.oy = 0;
    k->a.facing = (u8)facing;
    k->a.moving = 0;
    k->a.anim = 0;
    k->a.hop = 0;
    k->species = (u8)species;
    k->lustrous = (u8)lustrous;
    k->shown = 1;
}

static int time_is_night(void);

static int npc_condition(const NpcDef *n)
{
    if (n->map != cur_map || (n->show_flag && !flag(n->show_flag)) ||
        (n->hide_flag && flag(n->hide_flag))) return 0;
    if (n->when == WHEN_DAY && time_is_night()) return 0;
    if (n->when == WHEN_NIGHT && !time_is_night()) return 0;
    if (n->event && (!npc_event_active || !npc_event_active(n->event))) return 0;
    return 1;
}

static int npc_should_show(int i)
{
    return !npc_warped[i] && npc_condition(&NPCS[i]);
}

static int npc_at_lv(int x, int y, int level);
static int npc_kin_at_lv(int x, int y, int level);
static int cell_walkable_lv(int x, int y, int level, int top);
static int sign_at(int x, int y);
static int warp_at(int map, int x, int y);
static int follower_active(void);

static void npcs_refresh(void)
{
    map_indices_ensure();
    u8 newly_vis[MAX_MAP_NPCS];
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        int visible = npc_should_show(i);
        newly_vis[idx] = (u8)(visible && !npc_visible[i]);
        npc_visible[i] = (u8)visible;
        if (!visible) npc_kin[i].shown = 0;
    }
    int px0 = player.x, py0 = player.y;
    int px1 = player.moving ? player.x - DIR_DX[player.facing] : px0;
    int py1 = player.moving ? player.y - DIR_DY[player.facing] : py0;
    int has_fol = follower_active();
    int fx0 = has_fol ? follower.a.x : -1, fy0 = has_fol ? follower.a.y : -1;
    int fx1 = (has_fol && follower.a.moving) ? follower.a.x - DIR_DX[follower.a.facing] : fx0;
    int fy1 = (has_fol && follower.a.moving) ? follower.a.y - DIR_DY[follower.a.facing] : fy0;
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!newly_vis[idx] || NPCS[i].kin == NO_KIN) continue;
        const Actor *a = &npc_state[i];
        int dirs[4];
        if (a->facing == DIR_DOWN || a->facing == DIR_UP) {
            dirs[0] = DIR_RIGHT;
            dirs[1] = DIR_BACK[a->facing];
            dirs[2] = DIR_LEFT;
        } else {
            dirs[0] = DIR_BACK[a->facing];
            dirs[1] = DIR_DOWN;
            dirs[2] = DIR_UP;
        }
        dirs[3] = a->facing;
        int placed = 0;
        for (int d = 0; d < 4; d++) {
            int dir = dirs[d];
            int dup = 0;
            for (int p = 0; p < d; p++)
                if (dirs[p] == dir) { dup = 1; break; }
            if (dup) continue;
            int bx = a->x + DIR_DX[dir], by = a->y + DIR_DY[dir];
            int nl, ek = elev_enter(a->x, a->y, a->level, dir, &nl);
            if (ek == ELEV_BLOCK || nl != a->level) continue;
            if (!cell_walkable_lv(bx, by, nl, ek == ELEV_TOP)) continue;
            if (ek != ELEV_TOP && (cell_attr(bx, by) & (A_WATER | A_DOOR | A_EXIT | A_COUNTER | A_ICE | A_CURRENT)))
                continue;
            if (elev_is_stairs(bx, by)) continue;
            if (sign_at(bx, by) >= 0 || warp_at(cur_map, bx, by) >= 0) continue;
            if (npc_at_lv(bx, by, nl) >= 0 || npc_kin_at_lv(bx, by, nl) >= 0) continue;
            if (nl == player.level && ((bx == px0 && by == py0) || (bx == px1 && by == py1)))
                continue;
            if (has_fol && nl == follower.a.level &&
                ((bx == fx0 && by == fy0) || (bx == fx1 && by == fy1)))
                continue;
            kin_place(&npc_kin[i], NPCS[i].kin, 0, bx, by, a->facing);
            npc_kin[i].a.level = (u8)nl;
            placed = 1;
            break;
        }
        if (!placed) npc_kin[i].shown = 0;
    }
}

static void npcs_reset(void)
{
    for (int i = 0; i < NPC_COUNT; i++) {
        npc_visible[i] = 0;
        npc_warped[i] = 0;
        npc_kin[i].shown = 0;
        Actor *a = &npc_state[i];
        a->x = NPCS[i].x;
        a->y = NPCS[i].y;
        a->ox = a->oy = 0;
        a->facing = NPCS[i].facing;
        a->moving = 0;
        a->anim = 0;
        a->hop = 0;
        a->timer = (u16)(60 + rng_range(90));
        a->level = (NPCS[i].map == cur_map) ? (u8)elev_level_at(a->x, a->y, -1, a->facing) : 0;
    }
    npcs_refresh();
}

static void wild_clear(void)
{
    for (int i = 0; i < WILD_MAX; i++) wild[i].active = wild[i].water = 0;
    wild_spawn_timer = 30;
}

static void travel_map_loaded(int map);
static void farm_map_loaded(void);

static void ring_invalidate(void);
static void travel_patch_elevation_refresh(void);
static void field_puff_clear(void);

static void map_load(int id)
{
    cur_map = id;
    map_w = MAPS[id].w;
    map_h = MAPS[id].h;
    map_tileset = MAPS[id].tileset;
    pal_fx_map = -1;
    field_puff_clear();
    field_sprite_cache_invalidate();
    map_indices_build(id);
    map_decode(id);
    npcs_reset();
    wild_clear();
    travel_map_loaded(id);
    farm_map_loaded();
}

static void map_patches_reapply(void)
{
    if (cur_map < 0 || cur_map >= MAP_COUNT || !MAPS[cur_map].patch_count) return;
    map_decode(cur_map);
    travel_patch_elevation_refresh();
    if (!seam_entering) ring_invalidate();
}

/* Re-evaluate event-controlled people and terrain after provider changes. */
static void field_events_refresh(void)
{
    npcs_refresh();
    map_patches_reapply();
}

static int npc_at(int x, int y)
{
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!npc_visible[i]) continue;
        const Actor *a = &npc_state[i];
        if (a->x == x && a->y == y) return i;
        /* a walking NPC also occupies the cell it is leaving */
        if (a->moving && a->x - DIR_DX[a->facing] == x && a->y - DIR_DY[a->facing] == y)
            return i;
    }
    return -1;
}

static int npc_kin_at_lv(int x, int y, int level)
{
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!npc_kin[i].shown) continue;
        const Actor *a = &npc_kin[i].a;
        if (!elev_same_level(x, y, a->level, level)) continue;
        if (a->x == x && a->y == y) return i;
        if (a->moving && a->x - DIR_DX[a->facing] == x && a->y - DIR_DY[a->facing] == y)
            return i;
    }
    return -1;
}

static int npc_kin_at(int x, int y)
{
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!npc_kin[i].shown) continue;
        const Actor *a = &npc_kin[i].a;
        if (a->x == x && a->y == y) return i;
        if (a->moving && a->x - DIR_DX[a->facing] == x && a->y - DIR_DY[a->facing] == y)
            return i;
    }
    return -1;
}

static int wild_at(int x, int y)
{
    for (int i = 0; i < WILD_MAX; i++)
        if (wild[i].active && wild[i].k.a.x == x && wild[i].k.a.y == y) return i;
    return -1;
}

static int item_ball_at(int x, int y)
{
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_satchel_count; idx++) {
        int i = cur_map_satchels[idx];
        if (ITEM_BALLS[i].x == x && ITEM_BALLS[i].y == y && !item_taken(i))
            return i;
    }
    return -1;
}

static int sign_at(int x, int y)
{
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_sign_count; idx++) {
        int i = cur_map_signs[idx];
        if (SIGNS[i].x == x && SIGNS[i].y == y) return i;
    }
    return -1;
}

static int warp_at(int map, int x, int y)
{
    if (map == cur_map) {
        map_indices_ensure();
        for (int idx = 0; idx < cur_map_warp_count; idx++) {
            int i = cur_map_warps[idx];
            if (WARPS[i].x == x && WARPS[i].y == y) return i;
        }
        return -1;
    }
    for (int i = 0; i < WARP_COUNT; i++)
        if (WARPS[i].map == map && WARPS[i].x == x && WARPS[i].y == y) return i;
    return -1;
}

static int follower_active(void);

/* Walkable for people: no walls, people, their kin, wild kin or satchels. */
static int cell_walkable(int x, int y)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 0;
    if (cell_attr(x, y) & (A_SOLID | A_LEDGE)) return 0;
    if (npc_at(x, y) >= 0) return 0;
    if (npc_kin_at(x, y) >= 0) return 0;
    if (wild_at(x, y) >= 0) return 0;
    if (item_ball_at(x, y) >= 0) return 0;
    return 1;
}

/* The same, for an actor on `level` stepping onto the ground (top = 0) or
 * onto a deck / tunnel top (top = 1, the terrain below does not matter).
 * Only people and kin on the same level are in the way. */
static int npc_at_lv(int x, int y, int level)
{
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!npc_visible[i]) continue;
        const Actor *a = &npc_state[i];
        if (!elev_same_level(x, y, a->level, level)) continue;
        if (a->x == x && a->y == y) return i;
        if (a->moving && a->x - DIR_DX[a->facing] == x && a->y - DIR_DY[a->facing] == y) return i;
    }
    return -1;
}

static int wild_at_lv(int x, int y, int level)
{
    int w = wild_at(x, y);
    return w >= 0 && elev_same_level(x, y, wild[w].k.a.level, level) ? w : -1;
}

static int travel_top_solid(int x, int y, int level);

static int cell_walkable_lv(int x, int y, int level, int top)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 0;
    if (!top && (cell_attr(x, y) & (A_SOLID | A_LEDGE))) return 0;
    if (top && travel_top_solid(x, y, level)) return 0;   /* a boulder up on the deck */
    if (npc_at_lv(x, y, level) >= 0) return 0;
    if (npc_kin_at_lv(x, y, level) >= 0) return 0;
    if (wild_at_lv(x, y, level) >= 0) return 0;
    if (!top && item_ball_at(x, y) >= 0) return 0;
    return 1;
}

/* ---------------- camera ---------------- */

static void field_update_camera(void)
{
    if (cam_scripted) return;
    int px = player.x * 16 + player.ox, py = player.y * 16 + player.oy;
    int mw = map_w * 16, mh = map_h * 16;
    int left = seam.ready && seam.origin < seam_origin_x ? -128 : 0;
    int right = seam.ready && seam.origin > seam_origin_x ? mw - 112 : mw - SCREEN_WIDTH;
    cam_x = seam_origin_x * 16 + (mw <= SCREEN_WIDTH ? (mw - SCREEN_WIDTH) / 2
                                                       : clampi(px + 8 - SCREEN_WIDTH / 2, left, right));
    cam_y = mh <= SCREEN_HEIGHT ? (mh - SCREEN_HEIGHT) / 2
                                : clampi(py + 8 - SCREEN_HEIGHT / 2, 0, mh - SCREEN_HEIGHT);
}

/* ---------------- sprites ---------------- */

/* Walk cycle: stand, step A, stand, step B. */
static int actor_frame(const Actor *a)
{
    static const u8 base[4] = { 0, 3, 6, 6 };
    int f = 0;
    if (a->moving) {
        int phase = (a->anim >> 3) & 3;
        f = phase == 1 ? 1 : phase == 3 ? 2 : 0;
    }
    return base[a->facing] + f;
}

/* Hop arc (ledges): pixels above the ground. */
static int actor_lift(const Actor *a)
{
    if (!a->hop) return 0;
    int t = a->hop; /* 16 .. 1 */
    return (t * (16 - t)) / 8;
}

#define OT_EMOTE    64                  /* EMOTE_COUNT x 4 tiles */
#define OT_FIELD_FX 604                 /* 8 field FX tiles (604..611) */
#define OT_OWKIN(i) (768 + (i) * 16)    /* 16 overworld kin slots */
#define OBANK_EMOTE 15
#define KIN_BANK_FIRST 9
#define KIN_BANK_COUNT 6
#define FIELD_NPC_MAX 16
#define PERSON_Y_OFF 2                  /* 16x16 person lift over ground shadow */

enum {
    FFX_SPLASH0, FFX_SPLASH1, FFX_DUST0, FFX_DUST1,
    FFX_LEAF, FFX_SNOW_PUFF, FFX_FIREFLY0, FFX_FIREFLY1, FFX_COUNT
};

typedef char FieldNpcTilesFit[
    (OT_PLAYER + 4 <= 4 && 4 + 15 * 4 <= OT_EMOTE &&
     OT_FIELD_FX >= 604 && OT_FIELD_FX + FFX_COUNT <= 612 &&
     612 + 4 <= 640) ? 1 : -1
];

static int field_npc_tile(int slot)
{
    if (slot < 15) return 4 + slot * 4;
    return 612;
}

MAYBE_UNUSED static int field_is_npc_tile(int tile)
{
    return (tile >= 4 && tile < OT_EMOTE && ((tile - 4) & 3) == 0) || tile == 612;
}

/* 8x8 pixel-art field FX tiles using OBANK_EMOTE colours 1..6:
 * 1 dark, 2 white, 3 warm red, 4 amber/gold, 5 slate, 6 icy pale blue. */
static const char *const FIELD_FX_ART[FFX_COUNT][8] = {
    /* FFX_SPLASH0 */
    { "........", "........", "........", "...2....", "..6.6...", ".6.2.6..", "..656...", "........" },
    /* FFX_SPLASH1 */
    { "........", "........", "........", "........", "..6..6..", ".6....6.", "..5665..", "........" },
    /* FFX_DUST0 */
    { "........", "........", "..22....", ".2225...", ".2555...", "..55....", "........", "........" },
    /* FFX_DUST1 */
    { "........", "........", "........", "...52...", "..5..5..", "........", "........", "........" },
    /* FFX_LEAF */
    { "........", "....43..", "...443..", "..433...", ".33.....", ".3......", "........", "........" },
    /* FFX_SNOW_PUFF */
    { "........", "...6....", "..626...", ".62226..", "..626...", "...6....", "........", "........" },
    /* FFX_FIREFLY0 */
    { "........", "........", "...4....", "..434...", "...4....", "........", "........", "........" },
    /* FFX_FIREFLY1 */
    { "........", "...4....", "..424...", ".42224..", "..424...", "...4....", "........", "........" },
};

static void field_fx_load_tiles(void)
{
    for (int t = 0; t < FFX_COUNT; t++) {
        u32 rows[8];
        for (int y = 0; y < 8; y++) {
            u32 r = 0;
            for (int x = 0; x < 8; x++) {
                char ch = FIELD_FX_ART[t][y][x];
                if (ch >= '1' && ch <= '6') r |= (u32)(ch - '0') << (x * 4);
            }
            rows[y] = r;
        }
        copy32(VRAM_OBJ_TILES + (OT_FIELD_FX + t) * 8, rows, 8);
    }
}

#define FIELD_PUFF_MAX 6
typedef struct { s16 x, y; s8 vx, vy; u8 life, kind, prio; } FieldPuff;
static FieldPuff field_puffs[FIELD_PUFF_MAX];

static void field_puff_clear(void)
{
    for (int i = 0; i < FIELD_PUFF_MAX; i++) field_puffs[i].life = 0;
}

static int time_snowing_here(void);
static int time_ash_or_snow_here(void);
static int travel_biking_now(void);

static void field_puff_emit(const Actor *a, int landing)
{
    int count = landing ? 2 : 1;
    int kind = FFX_DUST0;
    if (time_snowing_here()) kind = FFX_SNOW_PUFF;
    else if (time_raining_here() || storm_active()) kind = FFX_SPLASH0;
    else if (cell_attr(a->x, a->y) & A_GRASS) kind = FFX_LEAF;

    for (int c = 0; c < count; c++) {
        int slot = -1;
        for (int i = 0; i < FIELD_PUFF_MAX; i++)
            if (!field_puffs[i].life) { slot = i; break; }
        if (slot < 0) return;
        FieldPuff *p = &field_puffs[slot];
        p->x = (s16)(a->x * 16 + a->ox + 4 + (c ? 4 : 0) - DIR_DX[a->facing] * 3);
        p->y = (s16)(a->y * 16 + a->oy + 10);
        p->vx = (s8)(landing ? (c ? 1 : -1) : -DIR_DX[a->facing]);
        p->vy = (s8)(landing ? -1 : (kind == FFX_LEAF ? -1 : 0));
        p->life = (u8)(landing ? 14 : 12);
        p->kind = (u8)kind;
        p->prio = (u8)elev_obj_prio(a);
    }
}

static void field_puff_update(void)
{
    for (int i = 0; i < FIELD_PUFF_MAX; i++) {
        FieldPuff *p = &field_puffs[i];
        if (!p->life) continue;
        p->life--;
        if (p->life & 1) {
            p->x = (s16)(p->x + p->vx);
            p->y = (s16)(p->y + p->vy);
        }
    }
}

/* OBJ VRAM & palette dirty cache for field_draw_sprites(). */
static unsigned frame_count;
static int sprite_cache_player_frame = -1;
static u32 sprite_cache_npc_tile[FIELD_NPC_MAX];
static u32 sprite_cache_npc_pal[8];
static u32 sprite_cache_kin_tile[16];
static u16 sprite_cache_kin_pal[KIN_BANK_COUNT];
static unsigned sprite_cache_frame = 0xFFFFFFFFu;
static u8 sprite_cache_dirty = 1;

static void field_sprite_cache_invalidate(void)
{
    sprite_cache_dirty = 1;
    sprite_cache_player_frame = -1;
    for (int i = 0; i < FIELD_NPC_MAX; i++) sprite_cache_npc_tile[i] = 0xFFFFFFFFu;
    for (int i = 0; i < 8; i++) sprite_cache_npc_pal[i] = 0xFFFFFFFFu;
    for (int i = 0; i < 16; i++) sprite_cache_kin_tile[i] = 0xFFFFFFFFu;
    for (int i = 0; i < KIN_BANK_COUNT; i++) sprite_cache_kin_pal[i] = 0xFFFFu;
}

static const u32 *kin_frame_gfx(int species, int frame)
{
#ifdef MON_OW_FRAMES
    return mon_ow_gfx[species][frame];
#else
    (void)frame;
    return mon_icon_gfx[species];
#endif
}

/* Frame of a kin: down 0/1, up 2/3, side 4/5 (right = flipped left). */
static int kin_frame(const KinActor *k)
{
    int step = k->a.moving ? (k->a.anim >> 3) & 1 : (field_anim_frame >> 5) & 1;
    switch (k->a.facing) {
    case DIR_UP: return 2 + step;
    case DIR_LEFT: case DIR_RIGHT: return 4 + step;
    default: return step;
    }
}

/* kind: 0 person, 1 kin, 2 satchel, 3 emote, 4 map object (tile a, bank b,
 * drawn `dy` below the sort line y, shape `shape`) */
typedef struct { int y, x, kind, a, b, flip, dy, shape, prio; } FieldSprite;   /* prio 0 = 2 */

/* traversal (travel.c) */
static int travel_player_entry(FieldSprite *e, int lift);
static int travel_player_lift(void);
static int travel_surfing(void);
static int travel_kin_actors(const KinActor **out, int max);
static int travel_push_sprites(FieldSprite *list, int n, int max);
static void travel_draw_floor(void);
static int grass_push_sprites(FieldSprite *list, int n, int max);  /* grass.c */
static int farm_field_kin(const KinActor **out);  /* farm.c: workers on WILLOW ACRE (at most 4) */

static struct { int npc, kind, timer; } emote = { -1, 0, 0 };
static int starter_preview = -1; /* script.c: species shown while choosing a starter */

static void field_emote(int npc, int kind, int frames)
{
    emote.npc = npc;
    emote.kind = kind;
    emote.timer = frames;
}

/* Rain streaks while the storm brims (outdoors), plus ground splashes,
 * footstep puffs, hearth embers, and night fireflies in OT_FIELD_FX. */
static void draw_weather(void)
{
    grim_draw_ash();
    int storm = storm_active();
    if (storm) {
        for (int i = 0; i < 10; i++) {
            int speed = 5 + (i % 3);
            int x = (int)((cell_hash(i, 7) + (unsigned)field_anim_frame * 2u) % 272u) - cam_x / 2 % 272;
            int y = (int)((cell_hash(i, 3) + (unsigned)field_anim_frame * (unsigned)speed) % 192u);
            x = (x % 272 + 272) % 272 - 16;
            y -= 16;
            spr_push(x, y, OT_EMOTE + EMOTE_RAIN * 4, SQ16, OBANK_EMOTE, 1, 0);
        }
    }
    const MapDef *m = &MAPS[cur_map];
    int outdoor = (m->flags & MF_OUTDOOR) && !(m->flags & (MF_NIGHTLESS | MF_DEBUG));
    int raining = storm || (outdoor && time_raining_here());
    if (raining) {
        for (int i = 0; i < 5 && oam_count < 114; i++) {
            unsigned tick = (unsigned)field_anim_frame + (unsigned)i * 3u;
            int ph = (int)(tick & 15u);
            if (ph >= 10) continue;
            unsigned cyc = tick >> 4;
            unsigned h = cell_hash(i + 1, (int)(cyc & 255u));
            int cx = floor_div16(cam_x) + (int)(h % 15u);
            int cy = floor_div16(cam_y) + (int)((h >> 8) % 10u);
            if ((unsigned)cx >= (unsigned)map_w || (unsigned)cy >= (unsigned)map_h) continue;
            if (cell_attr(cx, cy) & A_SOLID) continue;
            int px = cx * 16 + (int)((h >> 16) & 7u) - cam_x;
            int py = cy * 16 + 6 + (int)((h >> 20) & 3u) - cam_y;
            spr_push(px, py, OT_FIELD_FX + (ph < 5 ? FFX_SPLASH0 : FFX_SPLASH1), SQ8, OBANK_EMOTE, 3, 0);
        }
    }
    for (int i = 0; i < FIELD_PUFF_MAX && oam_count < 118; i++) {
        const FieldPuff *p = &field_puffs[i];
        if (!p->life) continue;
        int tile = p->kind;
        if (tile == FFX_DUST0 && p->life < 7) tile = FFX_DUST1;
        else if (tile == FFX_SPLASH0 && p->life < 7) tile = FFX_SPLASH1;
        spr_push(p->x - cam_x, p->y - cam_y, OT_FIELD_FX + tile, SQ8, OBANK_EMOTE, p->prio ? p->prio : 2, 0);
    }
    if (!(m->flags & MF_DEBUG)) {
        int night = time_is_night();
        int embers = 0;
        for (int i = 0; i < m->decor_count && embers < 4 && oam_count < 116; i++) {
            int k = m->decor[i].kind;
            int active_fire = (k == DK_CAMPFIRE || k == DK_OLD_HEARTH || k == DK_BRAZIER || k == DK_FURNACE);
            int active_lamp = night && (k == DK_LANTERN_POST || k == DK_GR_LANTERN || k == DK_MOON_LANTERN);
            if (!active_fire && !active_lamp) continue;
            int sx = m->decor[i].x * 16 - cam_x, sy = m->decor[i].y * 16 - cam_y;
            if (sx < -16 || sx > SCREEN_WIDTH || sy < -16 || sy > SCREEN_HEIGHT) continue;
            int ph = (field_anim_frame + i * 11) & 31;
            int ex = sx + 4 + ((ph >> 2) & 3) - 1;
            int ey = sy + (active_fire ? 4 : 2) - (ph >> 2);
            int glow = ((field_anim_frame >> 3) + i) & 1;
            spr_push(ex, ey, OT_FIELD_FX + (glow ? FFX_FIREFLY1 : FFX_FIREFLY0), SQ8, OBANK_EMOTE, 1, 0);
            embers++;
        }
        if (outdoor && night && !raining && !time_ash_or_snow_here()) {
            for (int i = 0; i < 4 && oam_count < 116; i++) {
                unsigned t = (unsigned)field_anim_frame;
                unsigned h = cell_hash(i, 91);
                int x = (int)((h + t / 4 + 512u - (unsigned)(cam_x & 255)) % 256u) - 8;
                int y = (int)(((h >> 8) + (t / 6) + (unsigned)i * 19u + 704u - (unsigned)(cam_y % 176)) % 176u) - 8;
                int drift = ((t >> 4) + (unsigned)i) & 3u;
                x += drift == 1 ? 2 : drift == 3 ? -2 : 0;
                int bright = ((t >> 4) + (unsigned)i) & 1u;
                spr_push(x, y, OT_FIELD_FX + (bright ? FFX_FIREFLY1 : FFX_FIREFLY0), SQ8, OBANK_EMOTE, 1, 0);
            }
        }
    }
}

static int npc_keeper_look(int i, u8 *kind, u8 *vary);     /* keeper.c */
static void keeper_palette(u16 *dst, int kind, int vary);

static void field_draw_sprites(void)
{
    map_indices_ensure();
    if (sprite_cache_dirty || (unsigned)(frame_count - sprite_cache_frame) > 1u) {
        field_sprite_cache_invalidate();
        sprite_cache_dirty = 0;
    }
    sprite_cache_frame = frame_count;
    if (starter_preview >= 0) sprite_cache_kin_pal[OBANK_MON_A - KIN_BANK_FIRST] = 0xFFFFu;

    int world_cam_x = cam_x;
    cam_x -= seam_origin_x * 16; /* sprite and travel positions remain map-local */
    /* The sprite and kin scratch together exceed the field frame's IWRAM stack margin. */
    EWRAM_BSS static FieldSprite list[128];
    EWRAM_BSS static u32 sort_keys[128];
    int n = 0;
    int lift = actor_lift(&player) + travel_player_lift();
    if (travel_player_entry(&list[n], lift)) {
        list[n++].prio = elev_obj_prio_w(&player, 1);   /* the bike: 32 wide */
    } else {
        int pf = actor_frame(&player);
        if (sprite_cache_player_frame != pf) {
            copy32(VRAM_OBJ_TILES + OT_PLAYER * 8, char_gfx[CHR_PLAYER][pf], 32);
            sprite_cache_player_frame = pf;
        }
        list[n++] = (FieldSprite){ player.y * 16 + player.oy, player.x * 16 + player.ox, 0,
                                   OT_PLAYER | (lift << 16), OBANK_PLAYER, player.facing == DIR_RIGHT,
                                   0, 0, elev_obj_prio_w(&player, travel_surfing()) };   /* as its mount */
    }
    int slot = 0;
    int max_banks = grass_npc_slots();
    if (max_banks < 1) max_banks = 1;
    if (max_banks > 8) max_banks = 8;
    u32 npc_bank_keys[8];
    int nbanks = 0;
    for (int idx = 0; idx < cur_map_npc_count && slot < FIELD_NPC_MAX && n < 60; idx++) {
        int i = cur_map_npcs[idx];
        if (!npc_visible[i] || NPCS[i].fixture) continue;
        const Actor *a = &npc_state[i];
        int wx = a->x * 16 + a->ox, wy = a->y * 16 + a->oy;
        if (wx - cam_x > -16 && wx - cam_x < SCREEN_WIDTH && wy - cam_y - PERSON_Y_OFF > -16 &&
            wy - cam_y - PERSON_Y_OFF < SCREEN_HEIGHT) {
            u8 lk = 0, lv = 0;
            int is_keeper = npc_keeper_look(i, &lk, &lv);
            u32 pkey = is_keeper ? (0x10000000u | ((u32)lk << 8) | lv) : (u32)NPCS[i].chr;
            int bank = -1;
            for (int b = 0; b < nbanks; b++)
                if (npc_bank_keys[b] == pkey) { bank = b; break; }
            int obank;
            if (bank >= 0) {
                obank = OBANK_NPC + bank;
            } else if (nbanks < max_banks) {
                bank = nbanks++;
                npc_bank_keys[bank] = pkey;
                obank = OBANK_NPC + bank;
                if (sprite_cache_npc_pal[bank] != pkey) {
                    if (is_keeper) keeper_palette(obj_palette + obank * 16, lk, lv);
                    else load_pal(obj_palette + obank * 16, char_palettes[NPCS[i].chr]);
                    sprite_cache_npc_pal[bank] = pkey;
                }
            } else {
                /* All max_banks banks are claimed by distinct keys on screen this frame:
                 * fall back to an already-loaded bank without overwriting its palette. */
                int fb = slot % nbanks;
                for (int b = 0; b < nbanks; b++) {
                    if ((npc_bank_keys[b] & 0x10000000u) == (pkey & 0x10000000u)) {
                        fb = b;
                        break;
                    }
                }
                obank = OBANK_NPC + fb;
            }
            int nf = actor_frame(a);
            u32 tkey = is_keeper ? (0x10000000u | ((u32)lk << 8) | (u32)nf)
                                 : (((u32)NPCS[i].chr << 8) | (u32)nf);
            int tile = field_npc_tile(slot);
            if (sprite_cache_npc_tile[slot] != tkey) {
                copy32(VRAM_OBJ_TILES + tile * 8,
                       is_keeper ? keeper_ow_gfx[lk][nf] : char_gfx[NPCS[i].chr][nf], 32);
                sprite_cache_npc_tile[slot] = tkey;
            }
            list[n++] = (FieldSprite){ wy, wx, 0, tile, obank, a->facing == DIR_RIGHT,
                                       0, 0, elev_obj_prio(a) };
            if (emote.npc == i && emote.timer > 0)
                list[n++] = (FieldSprite){ wy + 1, wx, 3, emote.kind, 0, 0, -18, 0, 0 };
            slot++;
        }
    }
    /* kin: follower, people's companions, wild kin, farm workers */
    EWRAM_BSS static const KinActor *kins[1 + NPC_COUNT + WILD_MAX + 8 + 4];
    int nk = 0;
    if (follower_active() && starter_preview < 0) kins[nk++] = &follower;
    nk += travel_kin_actors(kins + nk, 8);
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (npc_kin[i].shown) kins[nk++] = &npc_kin[i];
    }
    for (int i = 0; i < WILD_MAX; i++)
        if (wild[i].active) kins[nk++] = &wild[i].k;
    nk += farm_field_kin(kins + nk);
    u16 bank_key[KIN_BANK_COUNT];
    int banks = 0, kslot = 0;
    for (int i = 0; i < nk && kslot < 16 && n < 80; i++) {
        const KinActor *k = kins[i];
        int wx = k->a.x * 16 + k->a.ox, wy = k->a.y * 16 + k->a.oy;
        if (wx - cam_x < -24 || wx - cam_x > SCREEN_WIDTH + 8 || wy - cam_y < -8 ||
            wy - cam_y > SCREEN_HEIGHT + 24)
            continue;
        u16 key = (u16)(k->species | (k->lustrous << 8));
        int bank = -1;
        for (int b = 0; b < banks; b++)
            if (bank_key[b] == key) bank = b;
        if (bank < 0) {
            if (banks >= KIN_BANK_COUNT) continue;
            bank = banks;
            bank_key[banks++] = key;
            if (sprite_cache_kin_pal[bank] != key) {
                load_mon_pal(KIN_BANK_FIRST + bank, k->species, k->lustrous);
                sprite_cache_kin_pal[bank] = key;
            }
        }
        int kf = kin_frame(k);
        u32 ktkey = ((u32)k->species << 8) | (u32)kf;
        if (sprite_cache_kin_tile[kslot] != ktkey) {
            copy32(VRAM_OBJ_TILES + OT_OWKIN(kslot) * 8, kin_frame_gfx(k->species, kf), 16 * 8);
            sprite_cache_kin_tile[kslot] = ktkey;
        }
        list[n++] = (FieldSprite){ wy, wx, 1, OT_OWKIN(kslot) | (actor_lift(&k->a) << 16),
                                   KIN_BANK_FIRST + bank, k->a.facing == DIR_RIGHT, 0, 0,
                                   elev_obj_prio_w(&k->a, 1) };
        if (emote.timer > 0 && emote.npc <= -2 && k == &wild[-2 - emote.npc].k)
            list[n++] = (FieldSprite){ wy + 1, wx, 3, emote.kind, 0, 0, -28, 0, 0 };
        kslot++;
    }
    for (int idx = 0; idx < cur_map_satchel_count && n < 84; idx++) {
        int i = cur_map_satchels[idx];
        if (!item_taken(i))
            list[n++] = (FieldSprite){ ITEM_BALLS[i].y * 16 - 1, ITEM_BALLS[i].x * 16, 2, 0, 0, 0 };
    }
    n = travel_push_sprites(list, n, 100);
    n = grass_push_sprites(list, n, 128);
    /* Keyed front-to-back sort: larger y is closer to the camera, tie-breaking on push order. */
    for (int i = 0; i < n; i++)
        sort_keys[i] = ((u32)(list[i].y + 1024) << 8) | (u32)(255 - i);
    for (int i = 1; i < n; i++) {
        u32 key = sort_keys[i];
        int j = i;
        while (j > 0 && sort_keys[j - 1] < key) {
            sort_keys[j] = sort_keys[j - 1];
            j--;
        }
        sort_keys[j] = key;
    }
    for (int i = 0; i < n; i++) {
        const FieldSprite *s = &list[255 - (int)(sort_keys[i] & 255u)];
        int sx = s->x - cam_x, sy = s->y - cam_y, pr = s->prio ? s->prio : 2;
        switch (s->kind) {
        case 0:
            spr_push(sx, sy - PERSON_Y_OFF - (s->a >> 16), s->a & 0xFFFF, SQ16, s->b, pr,
                     s->flip ? ATTR1_HFLIP : 0);
            break;
        case 1:
            spr_push(sx - 8, sy - 16 - (s->a >> 16), s->a & 0xFFFF, SQ32, s->b, pr,
                     s->flip ? ATTR1_HFLIP : 0);
            break;
        case 2:
            spr_push(sx, sy + 1, OT_ITEM_BALL, SQ16, OBANK_ITEM_BALL, 2, 0);
            break;
        case 3:
            spr_push(sx, sy + (s->dy ? s->dy : -18), OT_EMOTE + s->a * 4, SQ16, OBANK_EMOTE, 1, 0);
            break;
        case 4:
            spr_push(sx, sy + s->dy, s->a, s->shape, s->b, pr, s->flip ? ATTR1_HFLIP : 0);
            break;
        }
    }
    if (emote.timer > 0 && emote.npc == -1)
        spr_push(player.x * 16 + player.ox - cam_x,
                 player.y * 16 + player.oy - cam_y - (travel_biking_now() ? 22 : 18) - lift,
                 OT_EMOTE + emote.kind * 4, SQ16, OBANK_EMOTE, 1, 0);
    travel_draw_floor();
    draw_weather();
    cam_x = world_cam_x;
}

static void field_load_objects(void)
{
    field_sprite_cache_invalidate();
    copy32(VRAM_OBJ_TILES + OT_ITEM_BALL * 8, item_ball_gfx, 4 * 8);
    load_pal(obj_palette + OBANK_ITEM_BALL * 16, item_ball_palette);
    load_pal(obj_palette + OBANK_PLAYER * 16, char_palettes[CHR_PLAYER]);
    copy32(VRAM_OBJ_TILES + OT_EMOTE * 8, emote_gfx, EMOTE_COUNT * 4 * 8);
    load_pal(obj_palette + OBANK_EMOTE * 16, emote_palette);
    field_fx_load_tiles();
}

/* ---------------- movement ---------------- */

static int player_turn_timer;
static int steps_since_battle;
static void on_player_step(void);
static int field_try_interact(void);

/* Advance an actor's walk; returns 1 on the frame it reaches its cell. */
static int actor_step(Actor *a, int speed)
{
    if (!a->moving) return 0;
    a->anim++;
    if (a->hop) a->hop--;
    int dx = DIR_DX[a->facing], dy = DIR_DY[a->facing];
    /* offsets count from -16 (just left the previous cell) up to 0 */
    a->ox = (s8)(a->ox + dx * speed);
    a->oy = (s8)(a->oy + dy * speed);
    if ((dx && a->ox * dx >= 0) || (dy && a->oy * dy >= 0)) {
        a->ox = a->oy = 0;
        a->moving = 0;
        a->hop = 0;
        return 1;
    }
    return 0;
}

static void actor_start_move(Actor *a, int dir)
{
    a->facing = (u8)dir;
    a->x = (s16)(a->x + DIR_DX[dir]);
    a->y = (s16)(a->y + DIR_DY[dir]);
    a->ox = (s8)(-DIR_DX[dir] * 16);
    a->oy = (s8)(-DIR_DY[dir] * 16);
    a->moving = 1;
    grass_step_into(a->x, a->y);
}

/* Two cells at once (ledge hop). */
static void actor_start_hop(Actor *a, int dir)
{
    a->facing = (u8)dir;
    a->x = (s16)(a->x + DIR_DX[dir] * 2);
    a->y = (s16)(a->y + DIR_DY[dir] * 2);
    a->ox = (s8)(-DIR_DX[dir] * 32);
    a->oy = (s8)(-DIR_DY[dir] * 32);
    a->moving = 1;
    a->hop = 16;
    grass_step_into(a->x, a->y);
}

/* Direction from one cell to an adjacent one (or -1). */
static int dir_to(int x0, int y0, int x1, int y1)
{
    for (int d = 0; d < 4; d++)
        if (x0 + DIR_DX[d] == x1 && y0 + DIR_DY[d] == y1) return d;
    return -1;
}

/* A kin that walks to where its person just was. */
static void kin_follow_move(KinActor *k, int tx, int ty, int hop);

static void kin_follow(KinActor *k, int tx, int ty, int hop)
{
    if (!k->shown) return;
    kin_follow_move(k, tx, ty, hop);
    if (map_elevated) k->a.level = (u8)elev_level_at(k->a.x, k->a.y, k->a.level, k->a.facing);
}

static void kin_follow_move(KinActor *k, int tx, int ty, int hop)
{
    if (hop) {
        int d = dir_to(k->a.x, k->a.y, tx, ty);
        if (d >= 0) {
            actor_start_move(&k->a, d);
            k->a.hop = 16;
            return;
        }
    }
    if (k->a.x == tx && k->a.y == ty) return;
    int d = dir_to(k->a.x, k->a.y, tx, ty);
    if (d < 0) {
        /* two cells straight ahead: its person hopped a ledge, so hop too */
        for (int dd = 0; dd < 4; dd++)
            if (k->a.x + DIR_DX[dd] * 2 == tx && k->a.y + DIR_DY[dd] * 2 == ty) {
                actor_start_hop(&k->a, dd);
                return;
            }
    }
    if (d < 0) { /* too far behind (after a warp): pop into place */
        k->a.x = (s16)tx;
        k->a.y = (s16)ty;
        k->a.ox = k->a.oy = 0;
        k->a.moving = 0;
        return;
    }
    actor_start_move(&k->a, d);
}

static int travel_hides_follower(void);

static int follower_active(void)
{
    return opt.follower && follower.shown && party_count > 0 && !travel_hides_follower();
}

/* The lead kin (first one still awake) walks behind the player. */
static void follower_sync(void)
{
    int lead = party_first_healthy();
    if (lead < 0 || !party_count) {
        follower.shown = 0;
        return;
    }
    follower.species = party[lead].species;
    follower.lustrous = (party[lead].flags & MF_LUSTROUS) != 0;
    follower.shown = 1;
}

/* Put the follower behind the player (after warps). */
static void follower_reset(void)
{
    follower_sync();
    int bx = player.x + DIR_DX[DIR_BACK[player.facing]], by = player.y + DIR_DY[DIR_BACK[player.facing]];
    if (bx < 0 || by < 0 || bx >= map_w || by >= map_h || (cell_attr(bx, by) & A_SOLID) ||
        (map_elevated && elev_level_at(bx, by, player.level, -1) != player.level)) {
        bx = player.x;
        by = player.y;
    }
    kin_place(&follower, follower.species, follower.lustrous, bx, by, player.facing);
    follower.a.level = (u8)elev_level_at(bx, by, player.level, player.facing);
    follower_sync();
}

static int script_walking_npc(void);
static int npc_cell_ok(int i, int dir, int nx, int ny, int *nl_out)
{
    const Actor *a = &npc_state[i];
    if (absi(nx - NPCS[i].x) > 2 || absi(ny - NPCS[i].y) > 2) return 0;
    int px0 = player.x, py0 = player.y;
    int px1 = player.moving ? player.x - DIR_DX[player.facing] : px0;
    int py1 = player.moving ? player.y - DIR_DY[player.facing] : py0;
    if ((nx == px0 && ny == py0) || (nx == px1 && ny == py1)) return 0;
    if (follower_active()) {
        int fx0 = follower.a.x, fy0 = follower.a.y;
        int fx1 = follower.a.moving ? follower.a.x - DIR_DX[follower.a.facing] : fx0;
        int fy1 = follower.a.moving ? follower.a.y - DIR_DY[follower.a.facing] : fy0;
        if ((nx == fx0 && ny == fy0) || (nx == fx1 && ny == fy1)) return 0;
    }
    if (sign_at(nx, ny) >= 0 || warp_at(cur_map, nx, ny) >= 0) return 0;
    if (ny > 0 && (cell_attr(nx, ny - 1) & A_DOOR) && warp_at(cur_map, nx, ny - 1) >= 0) return 0;
    if (elev_is_stairs(nx, ny) || elev_is_stair_mouth(nx, ny)) return 0;
    int nl, ek = elev_enter(a->x, a->y, a->level, dir, &nl);
    if (ek == ELEV_BLOCK || !cell_walkable_lv(nx, ny, nl, ek == ELEV_TOP)) return 0;
    if (ek != ELEV_TOP && (cell_attr(nx, ny) & (A_GRASS | A_EXIT | A_ICE | A_CURRENT | A_DOOR | A_COUNTER)))
        return 0;
    if (elev_hidden(nx, ny)) return 0;
    *nl_out = nl;
    return 1;
}

static void npcs_update(void)
{
    static int last_night = -1;
    int night = time_is_night();
    if (night != last_night) { last_night = night; npcs_refresh(); }
    field_puff_update();
    map_indices_ensure();
    for (int idx = 0; idx < cur_map_npc_count; idx++) {
        int i = cur_map_npcs[idx];
        if (!npc_visible[i] || script_walking_npc() == i) continue;
        Actor *a = &npc_state[i];
        KinActor *k = &npc_kin[i];
        if (k->shown && k->a.moving) actor_step(&k->a, 1);
        if (a->moving) {
            actor_step(a, 1);
            continue;
        }
        int beh = NPCS[i].behavior;
        if (beh == BEH_STILL || a->timer-- > 0) continue;
        if (beh == BEH_PACE_H || beh == BEH_PACE_V) {
            a->timer = (u16)(32 + rng_range(20));
            int dir;
            if (beh == BEH_PACE_H) {
                dir = (a->facing == DIR_LEFT || a->facing == DIR_RIGHT) ? a->facing : DIR_RIGHT;
                if ((dir == DIR_RIGHT && a->x >= NPCS[i].x + 2) ||
                    (dir == DIR_LEFT && a->x <= NPCS[i].x - 2))
                    dir = DIR_BACK[dir];
            } else {
                dir = (a->facing == DIR_UP || a->facing == DIR_DOWN) ? a->facing : DIR_DOWN;
                if ((dir == DIR_DOWN && a->y >= NPCS[i].y + 2) ||
                    (dir == DIR_UP && a->y <= NPCS[i].y - 2))
                    dir = DIR_BACK[dir];
            }
            for (int attempt = 0; attempt < 2; attempt++) {
                int nx = a->x + DIR_DX[dir], ny = a->y + DIR_DY[dir], nl = a->level;
                if (k->shown && nx == k->a.x && ny == k->a.y &&
                    absi(nx - NPCS[i].x) <= 2 && absi(ny - NPCS[i].y) <= 2 &&
                    !elev_is_stairs(nx, ny) && !elev_is_stair_mouth(nx, ny)) {
                    int ox = a->x, oy = a->y;
                    actor_start_move(a, dir);
                    kin_follow(k, ox, oy, 0);
                    break;
                }
                if (npc_cell_ok(i, dir, nx, ny, &nl)) {
                    int ox = a->x, oy = a->y;
                    actor_start_move(a, dir);
                    a->level = (u8)nl;
                    if (k->shown) kin_follow(k, ox, oy, 0);
                    break;
                }
                dir = DIR_BACK[dir];
                a->facing = (u8)dir;
            }
            continue;
        }
        a->timer = (u16)(beh == BEH_WANDER ? 48 + rng_range(76) : 70 + rng_range(120));
        int start = (int)rng_range(4);
        if (beh == BEH_LOOK) {
            a->facing = (u8)start;
            continue;
        }
        int px0 = player.x, py0 = player.y;
        int px1 = player.moving ? player.x - DIR_DX[player.facing] : px0;
        int py1 = player.moving ? player.y - DIR_DY[player.facing] : py0;
        int moved = 0;
        for (int attempt = 0; attempt < 4; attempt++) {
            int dir = (start + attempt) & 3;
            int nx = a->x + DIR_DX[dir], ny = a->y + DIR_DY[dir], nl = a->level;
            if (absi(nx - NPCS[i].x) > 2 || absi(ny - NPCS[i].y) > 2) continue;
            if (k->shown && nx == k->a.x && ny == k->a.y) {
                /* swap places with their own kin */
                if ((nx == px0 && ny == py0) || (nx == px1 && ny == py1)) continue;
                if (elev_is_stairs(nx, ny) || elev_is_stair_mouth(nx, ny)) continue;
                int ox = a->x, oy = a->y;
                a->facing = (u8)dir;
                actor_start_move(a, dir);
                kin_follow(k, ox, oy, 0);
                moved = 1;
                break;
            }
            if (!npc_cell_ok(i, dir, nx, ny, &nl)) continue;
            int ox = a->x, oy = a->y;
            a->facing = (u8)dir;
            actor_start_move(a, dir);
            a->level = (u8)nl;
            if (k->shown) kin_follow(k, ox, oy, 0);
            moved = 1;
            break;
        }
        if (!moved) {
            a->facing = (u8)start;
            a->timer = 20;
        }
    }
}

static int held_dir(void)
{
    if (key_down(KEY_UP)) return DIR_UP;
    if (key_down(KEY_DOWN)) return DIR_DOWN;
    if (key_down(KEY_LEFT)) return DIR_LEFT;
    if (key_down(KEY_RIGHT)) return DIR_RIGHT;
    return -1;
}

static void field_begin_warp(int dest, int x, int y, int facing);
static void field_warp_short(void);
static int travel_speed(int base);
static void travel_map_entered(int map);
static void field_on_enter(void);
static void wild_touch(int slot);
static void edge_blocked(void);

/* Copy the still-visible old side of the ring before changing map state.
 * Entries already streamed for the destination will be drawn live after the
 * map swap; the source entries survive in this EWRAM strip as they scroll out. */
static void seam_capture_source(int source, int origin)
{
    u16 *b = VRAM_MAP(SB_FIELD_BOTTOM), *m = VRAM_MAP(SB_PANEL), *t = VRAM_MAP(SB_FIELD_TOP);
    for (int ry = 0; ry < 16; ry++)
        for (int rx = 0; rx < 16; rx++) {
            int wx = ring_x[ry][rx], y = ring_y[ry][rx];
            seam.x[ry][rx] = seam.y[ry][rx] = -32768;
            if (wx < origin || wx >= origin + MAPS[source].w || y < 0 || y >= MAPS[source].h)
                continue;
            seam.x[ry][rx] = (s16)wx;
            seam.y[ry][rx] = (s16)y;
            int idx = ry * 64 + rx * 2;
            static const u8 off[4] = { 0, 1, 32, 33 };
            for (int i = 0; i < 4; i++) {
                seam.bottom[ry][rx][i] = b[idx + off[i]];
                seam.mid[ry][rx][i] = m[idx + off[i]];
                seam.top[ry][rx][i] = t[idx + off[i]];
            }
        }
    seam.map = source;
    seam.origin = origin;
    seam.preparing = 0;
    seam.ready = 1;
}

static void seam_cross(int dest, int x, int y, int dir)
{
    int source = cur_map, old_origin = seam_origin_x;
    seam_capture_source(source, old_origin);
    seam_bank ^= 1; /* the predecoded neighbour becomes the live map bank */
    seam_use_current();
    seam_origin_x = dir == DIR_RIGHT ? old_origin + map_w : old_origin - MAPS[dest].w;
    map_load(dest);
    player.x = (s16)x;
    player.y = (s16)y;
    player.ox = (s8)(-DIR_DX[dir] * 16);
    player.oy = 0;
    player.moving = 1;
    player.hop = 0;
    player.facing = (u8)dir;
    player.level = (u8)elev_level_at(x, y, -1, dir);
    travel_map_entered(dest);
    follower_reset();
    seam_entering = 1;
    field_on_enter();
    seam_entering = 0;
    music_map_changed(dest);
    actor_step(&player, travel_speed(key_down(KEY_B) ? 2 : 1));
}

/* Walking off the edge of a map into a linked neighbour. */
static int try_edge_link(int dir, int nx, int ny)
{
    static const u8 LINK_FOR_DIR[4] = { LINK_S, LINK_N, LINK_W, LINK_E };
    const MapDef *m = &MAPS[cur_map];
    int l = LINK_FOR_DIR[dir];
    if (m->link[l] == MAP_NONE) return 0;
    if (!(flag(FLAG_STARTER))) {
        edge_blocked();
        return 1;
    }
    const MapDef *d = &MAPS[m->link[l]];
    int x = nx, y = ny;
    switch (l) {
    case LINK_N: y = d->h - 1; x = nx + m->link_off[l]; break;
    case LINK_S: y = 0; x = nx + m->link_off[l]; break;
    case LINK_W: x = d->w - 1; y = ny + m->link_off[l]; break;
    default: x = 0; y = ny + m->link_off[l]; break;
    }
    if ((l == LINK_E || l == LINK_W) && seam.ready && seam.map == m->link[l] &&
        seam_can_preview(m->link[l], l) &&
        seam.origin == seam_origin_x + (l == LINK_E ? map_w : -d->w) &&
        x >= 0 && x < d->w && y >= 0 && y < d->h &&
        !travel_surfing() && cell_walkable(player.x, player.y)) {
        seam_cross(m->link[l], x, y, dir);
        return 1;
    }
    field_begin_warp(m->link[l], clampi(x, 0, d->w - 1), clampi(y, 0, d->h - 1), dir);
    if (edge_palette_compatible(cur_map, m->link[l])) field_warp_short();
    return 1;
}

static int travel_player_move(int dir, int nx, int ny, int nl, int top);
static int travel_player_arrived(void);
static int travel_speed(int base);
static int travel_update(void);

/* Returns 1 when the player started a step or triggered something. */
static int player_try_move(int dir)
{
    int nx = player.x + DIR_DX[dir], ny = player.y + DIR_DY[dir];
    player.facing = (u8)dir;
    /* doors, cave mouths, ladders: a warp on the cell you step into */
    if (nx >= 0 && ny >= 0 && nx < map_w && ny < map_h && (cell_attr(nx, ny) & A_DOOR)) {
        int w = warp_at(cur_map, nx, ny);
        if (w >= 0) {
            if (!warp_is_open(&WARPS[w])) {
                sfx_play(SFX_BUMP);
                return 0;
            }
            sfx_play(SFX_DOOR);
            field_begin_warp(WARPS[w].dest, WARPS[w].dx, WARPS[w].dy, dir);
            return 1;
        }
    }
    /* exit mats: back out of the door that leads to this mat */
    if (dir == DIR_DOWN && (cell_attr(player.x, player.y) & A_EXIT)) {
        int best = -1, best_d = 1 << 30;
        for (int i = 0; i < WARP_COUNT; i++)
            if (WARPS[i].dest == cur_map) {
                int d = absi(WARPS[i].dx - player.x) + absi(WARPS[i].dy - player.y);
                if (d < best_d) {
                    best_d = d;
                    best = i;
                }
            }
        if (best >= 0) {
            if (!warp_is_open(&WARPS[best])) {
                sfx_play(SFX_BUMP);
                return 0;
            }
            sfx_play(SFX_DOOR);
            field_begin_warp(WARPS[best].map, WARPS[best].x, WARPS[best].y + 1, DIR_DOWN);
            return 1;
        }
    }
    if ((nx < 0 || ny < 0 || nx >= map_w || ny >= map_h) && try_edge_link(dir, nx, ny)) return 1;
    /* elevation: cliffs, stairs, decks (elev.c); nl = the level stepped onto */
    int nl, ek = elev_enter(player.x, player.y, player.level, dir, &nl);
    int w = ek != ELEV_BLOCK ? wild_at_lv(nx, ny, nl) : -1;
    if (w >= 0) {
        wild_touch(w);
        return 1;
    }
    /* surfing, boulders (travel.c): on the ground, or up on a deck */
    if (ek != ELEV_BLOCK) {
        int t = travel_player_move(dir, nx, ny, nl, ek == ELEV_TOP);
        if (t > 0) player.level = (u8)nl;
        if (t >= 0) return t;
    }
    /* ledges: hop down over them (off a rise onto the ground below) */
    if (dir == DIR_DOWN && nx >= 0 && ny >= 0 && nx < map_w && ny < map_h &&
        (cell_attr(nx, ny) & A_LEDGE) && cell_walkable(nx, ny + 1) &&
        (!map_elevated || player.level > elev_floor(nx, ny))) {
        int ox = player.x, oy = player.y, ol = player.level;
        actor_start_hop(&player, dir);
        player.level = (u8)elev_level_at(player.x, player.y, -1, dir);
        sfx_play(SFX_LEDGE);
        if (follower_active()) {
            kin_follow(&follower, ox, oy, 0);
            follower.a.level = (u8)ol;
        }
        actor_step(&player, 2);
        return 1;
    }
    int swap = follower_active() && follower.a.x == nx && follower.a.y == ny && !follower.a.moving &&
               follower.a.level == nl && ek != ELEV_BLOCK &&
               (ek == ELEV_TOP || !(cell_attr(nx, ny) & (A_SOLID | A_LEDGE)));
    if (!swap && (ek == ELEV_BLOCK || !cell_walkable_lv(nx, ny, nl, ek == ELEV_TOP))) {
        if (!player.anim) sfx_play(SFX_BUMP);
        player.anim++; /* walk in place against obstacles */
        return 0;
    }
    int ox = player.x, oy = player.y, ol = player.level;
    actor_start_move(&player, dir);
    player.level = (u8)nl;
    if (follower_active()) {
        kin_follow(&follower, ox, oy, 0);
        if (follower.a.x == ox && follower.a.y == oy) follower.a.level = (u8)ol;
    }
    /* advance on the same frame so consecutive steps flow without a stall */
    int speed = travel_speed(key_down(KEY_B) ? 2 : 1);
    actor_step(&player, speed);
    if (follower_active()) actor_step(&follower.a, speed);
    /* subtle terrain & stair footstep cues (low-priority, rhythmic) */
    if (map_elevated && EK_IS_STAIRS(EV_KIND(elev_at(nx, ny)))) {
        sfx_play(SFX_STAIRS);
    } else if (((nx + ny) & 1) == 0) {
        if (cell_attr(nx, ny) & A_GRASS) {
            sfx_play(SFX_RUSTLE);
        } else if (map_tileset == TS_SNOW || (MAPS[cur_map].flags & (MF_SNOW | MF_ASH))) {
            sfx_play(SFX_STEP_SNOW);
        } else if (ek == ELEV_TOP || !(MAPS[cur_map].flags & MF_OUTDOOR) || map_tileset == TS_CITY ||
                   map_tileset == TS_CAVE || map_tileset == TS_CRYPT) {
            sfx_play(SFX_STEP_STONE);
        } else if (map_tileset == TS_WILD || map_tileset == TS_JUNGLE || map_tileset == TS_FARM) {
            sfx_play(SFX_STEP_GRASS);
        }
    }
    return 1;
}

/* The player walked into a hidden passage for the first time: a rustle
 * and a "!", and the passage is found for good (saved; it shows a worn gap
 * from now on, elev.c). */
static void elev_player_arrived(void)
{
    if (!map_elevated) return;
    if (player.level != elev_level_at(player.x, player.y, player.level, player.facing))
        player.level = (u8)elev_level_at(player.x, player.y, -1, player.facing);
    const ElevFeat *f = elev_secret_find(player.x, player.y);
    if (!f) return;
    for (int y = f->y - 1; y <= f->y + f->h; y++)   /* its look, and the paths beside it */
        for (int x = f->x - 1; x <= f->x + f->w; x++) field_redraw_cell(x, y);
    sfx_play(SFX_RUSTLE);
    field_emote(-1, EMOTE_EXCLAIM, 30);
}

/* One frame of overworld control. */
static int field_player_update(void)
{
    if (flag(FLAG_STARTER)) {
        const MapDef *m = &MAPS[cur_map];
        if (player.x >= map_w - 12 && m->link[LINK_E] != MAP_NONE)
            seam_prepare(m->link[LINK_E], seam_origin_x + map_w, LINK_E);
        else if (player.x < 12 && m->link[LINK_W] != MAP_NONE)
            seam_prepare(m->link[LINK_W], seam_origin_x - MAPS[m->link[LINK_W]].w, LINK_W);
    }
    if (travel_update()) return 0;
    if (player.moving) {
        int speed = travel_speed(player.hop ? 2 : key_down(KEY_B) ? 2 : 1);
        int was_hop = player.hop;
        if (follower_active() && follower.a.moving) actor_step(&follower.a, speed);
        if (actor_step(&player, speed)) {
            if (was_hop) field_puff_emit(&player, 1);
            elev_player_arrived();
            travel_player_arrived();
            on_player_step();
            return 1;
        }
        if (!player.hop && (key_down(KEY_B) || travel_biking_now()) && (player.anim & 7) == 1)
            field_puff_emit(&player, 0);
        return 0;
    }
    if (follower_active() && follower.a.moving) actor_step(&follower.a, 2);
    if (key_hit(KEY_A) && field_try_interact()) return 1;
    int dir = held_dir();
    if (dir < 0) {
        player_turn_timer = 0;
        player.anim = 0;
        return 0;
    }
    if (dir != player.facing && player_turn_timer == 0 && !key_down(KEY_B)) {
        /* a tap turns in place; holding the direction starts walking */
        player.facing = (u8)dir;
        player_turn_timer = 6;
        return 0;
    }
    if (player_turn_timer > 1) {
        player_turn_timer--;
        return 0;
    }
    return player_try_move(dir);
}

/* ---------------- wild kin ---------------- */

/* Level-grow a species as far as the level allows (wild/warden teams). */
static int species_for_level(int sp, int level)
{
    for (int guard = 0; guard < 3; guard++) {
        const Species *s = &SPECIES[sp];
        if (s->evo_kind != EVO_LEVEL || level < s->evo_param + 3) break;
        sp = s->evo_into;
    }
    return sp;
}

static int party_max_level(void);
static int time_is_night(void);

/* A wild slot can show up now (WildSlot.when: day-only / night-only). */
static int wild_slot_now(const WildSlot *s)
{
    return s->when == WHEN_ANY || (s->when == WHEN_NIGHT) == time_is_night();
}

static int travel_lure_active(void);
static int travel_surfing(void);
static int travel_surf_cell(int x, int y);

static int wild_weight(const WildSlot *s, int lure)
{
    return lure && s->weight <= 5 ? s->weight * 3 : s->weight;
}

static Monster roll_wild(int zone)
{
    const WildZone *z = &WILD_ZONES[zone];
    if (zone <= ZONE_NONE || zone >= ZONE_COUNT || !z->count) return monster_make(SP_NIBBIT, 3);
    /* LURE INCENSE (travel.c): the rarer slots come three times as often;
     * day-only / night-only slots (time.c) count only at their time */
    int lure = travel_lure_active();
    int total = 0, timed = 0;
    for (int i = 0; i < z->count; i++) timed += wild_slot_now(&z->slots[i]) ? z->slots[i].weight : 0;
    for (int i = 0; i < z->count; i++) total += !timed || wild_slot_now(&z->slots[i]) ? wild_weight(&z->slots[i], lure) : 0;
    int r = (int)rng_range((unsigned)total);
    const WildSlot *s = &z->slots[0];
    for (int i = 0; i < z->count; i++) {
        int w = !timed || wild_slot_now(&z->slots[i]) ? wild_weight(&z->slots[i], lure) : 0;
        if (r < w) {
            s = &z->slots[i];
            break;
        }
        r -= w;
    }
    WildSlot chosen = *s;
    if (events_wild_override) events_wild_override(zone, &chosen);
    if (chosen.species >= SP_COUNT || chosen.min_level < 1 ||
        chosen.max_level < chosen.min_level) chosen = *s;
    s = &chosen;
    int level = s->min_level + (int)rng_range((unsigned)(s->max_level - s->min_level + 1));
    /* kin keep up a little with strong teams, so routes stay worth a bout */
    int over = party_max_level() - (s->max_level + 6);
    if (over > 0) level += over / 2;
    level = clampi(level, 2, 70);
    Monster m = monster_make(species_for_level(s->species, level), level);
    m.met_map = (u8)cur_map;
    return m;
}

/* Where a wild kin may wander: tall grass, or open water for swimmers. */
static int wild_cell_ok(int x, int y, int water)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h) return 0;
    if (x == player.x && y == player.y) return 0;
    if (follower_active() && x == follower.a.x && y == follower.a.y) return 0;
    if (water) return travel_surf_cell(x, y);
    return (cell_attr(x, y) & A_GRASS) && cell_walkable(x, y);
}

static void debug_parade_spawn(void);

static void wild_spawn(void)
{
    const MapDef *m = &MAPS[cur_map];
    if (m->flags & MF_DEBUG) {   /* asset viewer: a pen of wandering kin (debug.c) */
        debug_parade_spawn();
        return;
    }
    /* surfing: the map's water kin come out instead */
    int water = travel_surfing() && m->water_zone;
    int zone = water ? m->water_zone : m->zone;
    if (zone == ZONE_NONE || zone >= ZONE_COUNT || !(flag(FLAG_STARTER))) return;
    const WildZone *z = &WILD_ZONES[zone];
    int active = 0, slot = -1;
    for (int i = 0; i < WILD_MAX; i++) {
        if (wild[i].active) active++;
        else if (slot < 0) slot = i;
    }
    if (active >= z->max_active || slot < 0) return;
    for (int tries = 0; tries < 12; tries++) {
        int x = player.x - 9 + (int)rng_range(19), y = player.y - 7 + (int)rng_range(15);
        if (absi(x - player.x) + absi(y - player.y) < 4) continue;
        if (!wild_cell_ok(x, y, water)) continue;
        wild[slot].mon = roll_wild(zone);
        wild[slot].active = 1;
        wild[slot].water = (u8)water;
        wild[slot].brimming = rng_range(100) < 45;
        wild[slot].noticed = 0;
        wild[slot].life = (u16)(1200 + rng_range(900));
        wild[slot].think = (u16)(20 + rng_range(60));
        kin_place(&wild[slot].k, wild[slot].mon.species, (wild[slot].mon.flags & MF_LUSTROUS) != 0,
                  x, y, (int)rng_range(4));
        wild[slot].k.a.level = (u8)elev_level_at(x, y, -1, -1);
        return;
    }
}

static int field_busy(void);

/* A wild kin next to the player can reach them (not across a cliff). */
static int wild_reaches_player(const KinActor *k)
{
    int d = dir_to(k->a.x, k->a.y, player.x, player.y), nl;
    return d >= 0 && elev_enter(k->a.x, k->a.y, k->a.level, d, &nl) != ELEV_BLOCK && nl == player.level;
}

static void wild_update(void)
{
    if (field_busy()) return;
    if (--wild_spawn_timer <= 0) {
        wild_spawn_timer = 45 + (int)rng_range(60);
        wild_spawn();
    }
    for (int i = 0; i < WILD_MAX; i++) {
        if (!wild[i].active) continue;
        KinActor *k = &wild[i].k;
        if (k->a.moving) {
            if (actor_step(&k->a, 1) && !player.moving &&
                absi(k->a.x - player.x) + absi(k->a.y - player.y) == 1 && wild[i].brimming &&
                !hush_steps && wild_reaches_player(k)) {
                k->a.facing = (u8)dir_to(k->a.x, k->a.y, player.x, player.y);
                wild_touch(i);
                return;
            }
            continue;
        }
        int dist = absi(k->a.x - player.x) + absi(k->a.y - player.y);
        if (wild[i].life) wild[i].life--;
        if ((!wild[i].life && dist > 6) || dist > 16) {
            wild[i].active = 0;
            continue;
        }
        if (wild[i].think) {
            wild[i].think--;
            continue;
        }
        int chase = wild[i].brimming && !hush_steps && dist <= 4;
        if (chase && !wild[i].noticed) {
            /* it spots you: a "!" and a moment's pause before it charges */
            wild[i].noticed = 1;
            field_emote(-2 - i, EMOTE_EXCLAIM, 30);
            sfx_play(SFX_RUSTLE);
            sfx_play_cry(wild[i].mon.species, CRY_FIERCE);
            wild[i].think = 24;
            continue;
        }
        wild[i].think = (u16)(chase ? 14 : 30 + rng_range(70));
        int dir;
        if (chase) {
            int dx = player.x - k->a.x, dy = player.y - k->a.y;
            if (dist == 1 && wild_reaches_player(k)) {
                k->a.facing = (u8)dir_to(k->a.x, k->a.y, player.x, player.y);
                if (!player.moving) {
                    wild_touch(i);
                    return;
                }
                continue;
            }
            dir = absi(dx) >= absi(dy) ? (dx < 0 ? DIR_LEFT : DIR_RIGHT) : (dy < 0 ? DIR_UP : DIR_DOWN);
        } else {
            dir = (int)rng_range(4);
        }
        int nx = k->a.x + DIR_DX[dir], ny = k->a.y + DIR_DY[dir];
        k->a.facing = (u8)dir;
        int nl, ek = elev_enter(k->a.x, k->a.y, k->a.level, dir, &nl);
        int ok = ek == ELEV_FLOOR &&
                 (chase ? ((wild[i].water ? travel_surf_cell(nx, ny) : cell_walkable_lv(nx, ny, nl, 0)) &&
                           !(nx == player.x && ny == player.y) &&
                           !(follower_active() && nx == follower.a.x && ny == follower.a.y))
                        : wild_cell_ok(nx, ny, wild[i].water));
        if (ok) {
            actor_start_move(&k->a, dir);
            k->a.level = (u8)nl;
        }
    }
}

/* ---------------- warps & transitions ---------------- */

static struct {
    int active, timer, dest, x, y, facing, duration;
} warp;

static void field_begin_warp(int dest, int x, int y, int facing)
{
    warp.active = 1;
    warp.timer = 0;
    warp.dest = dest;
    warp.x = x;
    warp.y = y;
    warp.facing = facing;
    warp.duration = 9;
}

static void field_warp_short(void) { warp.duration = 6; }

static void field_on_enter(void);
static void travel_map_entered(int map);

static void field_enter_map(int map, int x, int y, int facing)
{
    map_load(map);
    player.x = (s16)x;
    player.y = (s16)y;
    player.ox = player.oy = 0;
    player.moving = 0;
    player.hop = 0;
    player.facing = (u8)facing;
    player.level = (u8)elev_level_at(x, y, -1, facing);
    travel_map_entered(map);
    field_load_tileset();
    follower_reset();
    field_update_camera();
    field_on_enter();
    music_map_changed(map);
}

/* Returns 1 while a fade is running (input is frozen). */
static int field_warp_update(void)
{
    if (!warp.active) return 0;
    warp.timer++;
    int half = warp.duration;
    if (warp.timer < half) {
        set_brightness(-warp.timer * 16 / half);
    } else if (warp.timer == half) {
        field_enter_map(warp.dest, warp.x, warp.y, warp.facing);
    } else if (warp.timer < half * 2) {
        set_brightness(-(half * 2 - warp.timer) * 16 / half);
    } else {
        set_brightness(0);
        warp.active = 0;
    }
    return 1;
}
