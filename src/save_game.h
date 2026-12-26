/*
 * Two checked SRAM slots of up to 16 KB (primary at 0, backup at 16384),
 * each verified by reading it back. Version 8 widens move IDs to u16 (for
 * the 260-move roster, MOVE_NONE = 0xFFFF) while trimming MOD_FARM_MAX from
 * 3072 to 2048 (FarmState is ~1104 bytes) so each slot still leaves >1000B
 * of headroom inside the 16 KB slot budget.
 *
 * Older saves migrate seamlessly:
 *   - v7: named kin with u8 moves (0..129 preserved, 0xFF -> MOVE_NONE)
 *   - v6: v7 prefix without event module
 *   - v5: v7 prefix without layout/event module
 *   - v4: unnamed kin with u8 moves
 *   - v3 / v2 / v1: earlier 4 KB formats
 */
#define SAVE_VERSION 8u
#define SAVE_MAGIC 0x4D515354u
#define SAVE_SLOT_SIZE 16384u
#define SAVE_BACKUP_OFFSET SAVE_SLOT_SIZE
#define SAVE_V3_BACKUP_OFFSET 4096u
__attribute__((used)) static const char gba_save_type[] = "SRAM_V113";

#define BAG_SAVE_MAX 200
typedef struct { u16 code, count; } BagEntry;

#define MOD_TIME_MAX 32
#define MOD_FARM_MAX 2048
#define MOD_FARM_MAX_V7 3072
#define MOD_CRAFT_MAX 256
#define MOD_FUSION_MAX 256
#define MOD_TRAVEL_MAX 256
#define MOD_QUEST_MAX 128
#define MOD_EVENTS_MAX 64

#include "game/world/save_layout.inc"
#define SAVE_LAYOUT_REGIONS 24
#define SAVE_LAYOUT_MAPS 256
#define SAVE_KINDS 6
enum { SAVE_MAP, SAVE_FLAG, SAVE_SATCHEL, SAVE_WARDEN, SAVE_QUEST, SAVE_LORE };
typedef struct {
    u32 key;
    u16 base[SAVE_KINDS], count[SAVE_KINDS];
} SaveRegion;
typedef struct {
    u16 regions, maps;
    SaveRegion region[SAVE_LAYOUT_REGIONS];
    u8 map_bits[SAVE_LAYOUT_MAPS][2]; /* puzzle, hidden passage counts per map */
} SaveLayout;
typedef char SaveRegionsFit[SAVE_REGION_COUNT <= SAVE_LAYOUT_REGIONS ? 1 : -1];
typedef char SaveMapsFit[MAP_COUNT < SAVE_LAYOUT_MAPS ? 1 : -1];

/* Version 8 SaveData: u16 move IDs in Monster (60B) and BoxMon (40B). */
typedef struct {
    u32 magic, version;
    u32 size;                        /* sizeof(SaveData) when written */
    u8 party_count, map, player_x, player_y;
    u16 storage_count, bag_count;
    u8 facing, level, pad0[2];       /* level: player's elevation + 1 (0 = derive it) */
    Monster party[PARTY_MAX];
    BoxMon storage[STORAGE_MAX];
    BagEntry bag[BAG_SAVE_MAX];
    u32 money;
    u8 seen[32], caught[32];         /* bit per species (up to 256) */
    u8 flags[FLAG_BYTES], satchels[ITEM_FLAG_BYTES], wardens[TRAINER_FLAG_BYTES];
    u8 lore_known[32], lore_unread[32];
    u16 hush_steps, step_counter;
    u8 options[16];
    u16 mod_size[8];                 /* time farm craft fusion travel quest events */
    u8 time[MOD_TIME_MAX];
    u8 farm[MOD_FARM_MAX];
    u8 craft[MOD_CRAFT_MAX];
    u8 fusion[MOD_FUSION_MAX];
    u8 travel[MOD_TRAVEL_MAX];
    u8 quest[MOD_QUEST_MAX];
    u8 events[MOD_EVENTS_MAX];
    SaveLayout layout;
    u32 checksum;
} SaveData;

typedef char SaveFitsSlot[sizeof(SaveData) <= SAVE_SLOT_SIZE ? 1 : -1];
typedef char LoreFits[LORE_BYTES <= 32 ? 1 : -1];
typedef char DexFits[SP_COUNT <= 256 ? 1 : -1];
typedef char ModTimeFits[sizeof(TimeState) <= MOD_TIME_MAX ? 1 : -1];
typedef char ModFarmFits[sizeof(FarmState) <= MOD_FARM_MAX ? 1 : -1];
typedef char ModCraftFits[sizeof(CraftState) <= MOD_CRAFT_MAX ? 1 : -1];
typedef char ModFusionFits[sizeof(FusionState) <= MOD_FUSION_MAX ? 1 : -1];
typedef char ModTravelFits[sizeof(TravelState) <= MOD_TRAVEL_MAX ? 1 : -1];
typedef char ModQuestFits[sizeof(QuestState) <= MOD_QUEST_MAX ? 1 : -1];
typedef char ModEventsFit[sizeof(EventState) <= MOD_EVENTS_MAX ? 1 : -1];

/* Convert u8 move IDs from v1..v7 saves to u16 move IDs (0xFF -> MOVE_NONE). */
static u16 move_from_u8(u8 mv)
{
    return mv == 0xFF ? (u16)MOVE_NONE : (u16)mv;
}

MAYBE_UNUSED static u8 move_to_u8(u16 mv)
{
    return mv == MOVE_NONE ? 0xFFu : (u8)(mv < 255u ? mv : 0u);
}

/* ---- version 5 / 6 / 7 layout (read-only, for migration): u8 moves ---- */
typedef struct {
    u8 species, level, status, sleep_turns;
    u8 moves[MAX_MOVES];
    u8 pp[MAX_MOVES];
    u16 hp, max_hp;
    u16 stat[5];
    u32 xp;
    u8 pot[6];
    u8 temper, trait;
    u8 size;
    u8 flags;
    u8 bond;
    u8 met_map, met_level;
    char name[KIN_NAME_LEN + 1];
} MonsterV7;
typedef char MonsterV7Is56[sizeof(MonsterV7) == 56 ? 1 : -1];

typedef struct {
    u8 species, level, flags, bond;
    u8 moves[MAX_MOVES];
    u32 xp;
    u32 pot;
    u8 temper, trait, size, met_map;
    u8 met_level;
    u8 box;
    u16 order;
    char name[KIN_NAME_LEN];
    u8 pad[2];
} BoxMonV7;
typedef char BoxMonV7Is36[sizeof(BoxMonV7) == 36 ? 1 : -1];

typedef struct {
    u32 magic, version;
    u32 size;
    u8 party_count, map, player_x, player_y;
    u16 storage_count, bag_count;
    u8 facing, level, pad0[2];
    MonsterV7 party[PARTY_MAX];
    BoxMonV7 storage[STORAGE_MAX];
    BagEntry bag[BAG_SAVE_MAX];
    u32 money;
    u8 seen[32], caught[32];
    u8 flags[FLAG_BYTES], satchels[ITEM_FLAG_BYTES], wardens[TRAINER_FLAG_BYTES];
    u8 lore_known[32], lore_unread[32];
    u16 hush_steps, step_counter;
    u8 options[16];
    u16 mod_size[8];
    u8 time[MOD_TIME_MAX];
    u8 farm[MOD_FARM_MAX_V7];
    u8 craft[MOD_CRAFT_MAX];
    u8 fusion[MOD_FUSION_MAX];
    u8 travel[MOD_TRAVEL_MAX];
    u8 quest[MOD_QUEST_MAX];
    u32 checksum;                    /* v5 checksum at its original offset */
    SaveLayout layout;
    u32 checksum_v6;
    u8 events[MOD_EVENTS_MAX];
    u32 checksum_v7;
} SaveDataV7;
typedef char SaveDataV7Is15424[sizeof(SaveDataV7) == 15424 ? 1 : -1];

#define SAVE_V5_SIZE 14164u
typedef char SaveV5PrefixMatches[__builtin_offsetof(SaveDataV7, layout) == SAVE_V5_SIZE ? 1 : -1];

static Monster monster_from_v7(const MonsterV7 *o)
{
    Monster m;
    u8 *raw = (u8 *)&m;
    for (unsigned i = 0; i < sizeof(m); i++) raw[i] = 0;
    m.species = o->species;
    m.level = o->level;
    m.status = o->status;
    m.sleep_turns = o->sleep_turns;
    for (int i = 0; i < MAX_MOVES; i++) {
        m.moves[i] = move_from_u8(o->moves[i]);
        m.pp[i] = o->pp[i];
    }
    m.hp = o->hp;
    m.max_hp = o->max_hp;
    for (int i = 0; i < 5; i++) m.stat[i] = o->stat[i];
    m.xp = o->xp;
    for (int i = 0; i < 6; i++) m.pot[i] = o->pot[i];
    m.temper = o->temper;
    m.trait = o->trait;
    m.size = o->size;
    m.flags = o->flags;
    m.bond = o->bond;
    m.met_map = o->met_map;
    m.met_level = o->met_level;
    for (int i = 0; i <= KIN_NAME_LEN; i++) m.name[i] = o->name[i];
    return m;
}

MAYBE_UNUSED static MonsterV7 monster_to_v7(const Monster *m)
{
    MonsterV7 o;
    u8 *raw = (u8 *)&o;
    for (unsigned i = 0; i < sizeof(o); i++) raw[i] = 0;
    o.species = m->species;
    o.level = m->level;
    o.status = m->status;
    o.sleep_turns = m->sleep_turns;
    for (int i = 0; i < MAX_MOVES; i++) {
        o.moves[i] = move_to_u8(m->moves[i]);
        o.pp[i] = m->pp[i];
    }
    o.hp = m->hp;
    o.max_hp = m->max_hp;
    for (int i = 0; i < 5; i++) o.stat[i] = m->stat[i];
    o.xp = m->xp;
    for (int i = 0; i < 6; i++) o.pot[i] = m->pot[i];
    o.temper = m->temper;
    o.trait = m->trait;
    o.size = m->size;
    o.flags = m->flags;
    o.bond = m->bond;
    o.met_map = m->met_map;
    o.met_level = m->met_level;
    for (int i = 0; i <= KIN_NAME_LEN; i++) o.name[i] = m->name[i];
    return o;
}

static BoxMon boxmon_from_v7(const BoxMonV7 *o)
{
    BoxMon b;
    u8 *raw = (u8 *)&b;
    for (unsigned i = 0; i < sizeof(b); i++) raw[i] = 0;
    b.species = o->species;
    b.level = o->level;
    b.flags = o->flags;
    b.bond = o->bond;
    for (int i = 0; i < MAX_MOVES; i++) b.moves[i] = move_from_u8(o->moves[i]);
    b.xp = o->xp;
    b.pot = o->pot;
    b.temper = o->temper;
    b.trait = o->trait;
    b.size = o->size;
    b.met_map = o->met_map;
    b.met_level = o->met_level;
    b.box = o->box;
    b.order = o->order;
    for (int i = 0; i < KIN_NAME_LEN; i++) b.name[i] = o->name[i];
    return b;
}

MAYBE_UNUSED static BoxMonV7 boxmon_to_v7(const BoxMon *b)
{
    BoxMonV7 o;
    u8 *raw = (u8 *)&o;
    for (unsigned i = 0; i < sizeof(o); i++) raw[i] = 0;
    o.species = b->species;
    o.level = b->level;
    o.flags = b->flags;
    o.bond = b->bond;
    for (int i = 0; i < MAX_MOVES; i++) o.moves[i] = move_to_u8(b->moves[i]);
    o.xp = b->xp;
    o.pot = b->pot;
    o.temper = b->temper;
    o.trait = b->trait;
    o.size = b->size;
    o.met_map = b->met_map;
    o.met_level = b->met_level;
    o.box = b->box;
    o.order = b->order;
    for (int i = 0; i < KIN_NAME_LEN; i++) o.name[i] = b->name[i];
    return o;
}

/* ---- version 4 layout (read-only, for migration): kin without names ---- */
typedef struct {
    u8 species, level, status, sleep_turns;
    u8 moves[MAX_MOVES];
    u8 pp[MAX_MOVES];
    u16 hp, max_hp;
    u16 stat[5];
    u32 xp;
    u8 pot[6];
    u8 temper, trait;
    u8 size;
    u8 flags;
    u8 bond;
    u8 met_map, met_level;
    u8 pad;
} MonsterV4;
typedef char MonsterV4Is48[sizeof(MonsterV4) == 48 ? 1 : -1];

typedef struct {
    u8 species, level, flags, bond;
    u8 moves[MAX_MOVES];
    u32 xp;
    u32 pot;
    u8 temper, trait, size, met_map;
    u8 met_level;
    u8 box;
    u16 order;
} BoxMonV4;
typedef char BoxMonV4Is24[sizeof(BoxMonV4) == 24 ? 1 : -1];

/* SaveData as version 4 wrote it: the same fields, unnamed kin. Its sizes
 * are frozen (64 flag bytes each, the module blobs as they were). */
typedef struct {
    u32 magic, version;
    u32 size;
    u8 party_count, map, player_x, player_y;
    u16 storage_count, bag_count;
    u8 facing, pad0[3];
    MonsterV4 party[PARTY_MAX];
    BoxMonV4 storage[240];
    BagEntry bag[200];
    u32 money;
    u8 seen[32], caught[32];
    u8 flags[64], satchels[64], wardens[64];
    u8 lore_known[32], lore_unread[32];
    u16 hush_steps, step_counter;
    u8 options[16];
    u16 mod_size[8];
    u8 time[32];
    u8 farm[3072];
    u8 craft[256];
    u8 fusion[256];
    u8 travel[256];
    u8 quest[128];
    u32 checksum;
} SaveDataV4;
typedef char SaveDataV4Is11236[sizeof(SaveDataV4) == 11236 ? 1 : -1];

/* A version-4 kin as a current one (no nickname), and back (tests). */
static Monster monster_from_v4(const MonsterV4 *o)
{
    Monster m;
    u8 *raw = (u8 *)&m;
    for (unsigned i = 0; i < sizeof(m); i++) raw[i] = 0;
    m.species = o->species;
    m.level = o->level;
    m.status = o->status;
    m.sleep_turns = o->sleep_turns;
    for (int i = 0; i < MAX_MOVES; i++) {
        m.moves[i] = move_from_u8(o->moves[i]);
        m.pp[i] = o->pp[i];
    }
    m.hp = o->hp;
    m.max_hp = o->max_hp;
    for (int i = 0; i < 5; i++) m.stat[i] = o->stat[i];
    m.xp = o->xp;
    for (int i = 0; i < 6; i++) m.pot[i] = o->pot[i];
    m.temper = o->temper;
    m.trait = o->trait;
    m.size = o->size;
    m.flags = o->flags;
    m.bond = o->bond;
    m.met_map = o->met_map;
    m.met_level = o->met_level;
    return m;
}

MAYBE_UNUSED static MonsterV4 monster_to_v4(const Monster *m)
{
    MonsterV4 o;
    u8 *raw = (u8 *)&o;
    for (unsigned i = 0; i < sizeof(o); i++) raw[i] = 0;
    o.species = m->species;
    o.level = m->level;
    o.status = m->status;
    o.sleep_turns = m->sleep_turns;
    for (int i = 0; i < MAX_MOVES; i++) {
        o.moves[i] = move_to_u8(m->moves[i]);
        o.pp[i] = m->pp[i];
    }
    o.hp = m->hp;
    o.max_hp = m->max_hp;
    for (int i = 0; i < 5; i++) o.stat[i] = m->stat[i];
    o.xp = m->xp;
    for (int i = 0; i < 6; i++) o.pot[i] = m->pot[i];
    o.temper = m->temper;
    o.trait = m->trait;
    o.size = m->size;
    o.flags = m->flags;
    o.bond = m->bond;
    o.met_map = m->met_map;
    o.met_level = m->met_level;
    return o;
}

/* A version-4 Shelf kin with no nickname. */
static BoxMon boxmon_from_v4(const BoxMonV4 *o)
{
    BoxMon b;
    u8 *raw = (u8 *)&b;
    for (unsigned i = 0; i < sizeof(b); i++) raw[i] = 0;
    b.species = o->species;
    b.level = o->level;
    b.flags = o->flags;
    b.bond = o->bond;
    for (int i = 0; i < MAX_MOVES; i++) b.moves[i] = move_from_u8(o->moves[i]);
    b.xp = o->xp;
    b.pot = o->pot;
    b.temper = o->temper;
    b.trait = o->trait;
    b.size = o->size;
    b.met_map = o->met_map;
    b.met_level = o->met_level;
    b.box = o->box;
    b.order = o->order;
    return b;
}

/* ---- version 3 layout (read-only, for migration) ---- */
typedef struct {
    u32 magic, version;
    int party_count, storage_count;
    MonsterV4 party[6];
    MonsterV4 storage[30];
    u16 bag[17];
    int money;
    u8 seen[32], caught[32];
    u32 story_flags, item_flags[2], trainer_flags;
    u8 lore_known[10], lore_unread[10];
    u16 hush_steps, step_counter;
    u8 options[8];
    int map, player_x, player_y, facing;
    u32 checksum;
} SaveDataV3;

/* ---- version 2 layout (read-only, for migration) ---- */
typedef struct {
    u8 species, level, status, sleep_turns;
    u8 moves[MAX_MOVES];
    u8 pp[MAX_MOVES];
    u16 hp, max_hp;
    u16 stat[5];
    u32 xp;
} MonsterV2;

typedef struct {
    u32 magic, version;
    int party_count, storage_count;
    MonsterV2 party[6];
    MonsterV2 storage[30];
    u16 bag[16];
    int money;
    u8 seen[32], caught[32];
    u32 story_flags, item_flags;
    int map, player_x, player_y, facing;
    u32 checksum;
} SaveDataV2;


/* ---- version 1 layout (read-only, for migration) ---- */
typedef struct {
    u8 species, level, moves[3], last_learned;
    s16 cur_hp, max_hp, atk, def, spd;
    u16 xp;
} MonsterV1;

typedef struct {
    u32 magic, version;
    MonsterV1 party[6];
    int party_count;
    int bag[3];
    u8 seen[12], caught[12];
    int starter_given, player_x, player_y, inside_house;
    u32 checksum;
} SaveDataV1;

/* Old species order -> new catalogue numbers. */
static const u8 V1_SPECIES[12] = {
    SP_FLARIX, SP_CINDERUB, SP_AQUAPO, SP_BUBBLIN, SP_DANDELAMB, SP_THORNIP,
    SP_ZAPPET, SP_VOLTUX, SP_GOLEMIT, SP_PUFFOWL, SP_MOSSHELL, SP_SKYWISP,
};

static u32 fnv_bytes(const void *p, unsigned n)
{
    const u8 *bytes = p;
    u32 hash = 2166136261u;
    for (unsigned i = 0; i < n; i++) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

static u32 save_checksum(const SaveData *data)
{
    return fnv_bytes(data, sizeof(*data) - sizeof(data->checksum));
}

/* Stable code for an item: a hash of its name (ids may move between builds). */
static u16 item_code(int item)
{
    u32 h = fnv_bytes(ITEMS[item].name, str_len(ITEMS[item].name));
    return (u16)((h ^ (h >> 16)) | 1);
}

static int item_from_code(u16 code)
{
    for (int i = 0; i < ITEM_COUNT; i++)
        if (item_code(i) == code) return i;
    return -1;
}

static int monster_valid(const Monster *m)
{
    if (m->species >= SP_COUNT || m->level < 1 || m->level > MAX_LEVEL ||
        m->max_hp < 1 || m->hp > m->max_hp || m->status >= STATUS_COUNT ||
        m->temper >= TEMPERAMENT_COUNT || m->trait >= TRAIT_COUNT)
        return 0;
    for (int i = 0; i < 6; i++)
        if (m->pot[i] > POT_MAX) return 0;
    if (m->name[KIN_NAME_LEN]) return 0;
    for (int i = 0; i < KIN_NAME_LEN && m->name[i]; i++)
        if (!kin_name_char_ok(m->name[i])) return 0;
    int known = 0;
    for (int j = 0; j < MAX_MOVES; j++) {
        if (m->moves[j] == MOVE_NONE) continue;
        if (m->moves[j] >= MOVE_COUNT || m->pp[j] > MOVES[m->moves[j]].pp) return 0;
        known++;
    }
    return known > 0;
}

static int boxmon_valid(const BoxMon *b)
{
    if (b->species >= SP_COUNT || b->level < 1 || b->level > MAX_LEVEL ||
        b->temper >= TEMPERAMENT_COUNT || b->trait >= TRAIT_COUNT)
        return 0;
    for (int i = 0; i < KIN_NAME_LEN && b->name[i]; i++)
        if (!kin_name_char_ok(b->name[i])) return 0;
    int known = 0;
    for (int j = 0; j < MAX_MOVES; j++) {
        if (b->moves[j] == MOVE_NONE) continue;
        if (b->moves[j] >= MOVE_COUNT) return 0;
        known++;
    }
    return known > 0;
}

static void mod_store(u8 *dst, u16 *size, const void *src, unsigned n)
{
    const u8 *p = src;
    for (unsigned i = 0; i < n; i++) dst[i] = p[i];
    *size = (u16)n;
}

/* 1 = copied; 0 = the stored blob has another size (reset the module). */
/* A module saved by an older build may be shorter (fields are only ever
 * added at the end): what it has is loaded, the rest keeps its reset
 * values. */
static int mod_load(void *dst, const u8 *src, u16 size, unsigned n)
{
    if (!size || size > n) return 0;
    u8 *p = dst;
    for (unsigned i = 0; i < size; i++) p[i] = src[i];
    return 1;
}

static void save_layout_fill(SaveLayout *layout, int regions, const u32 *keys,
                             const u16 counts[][SAVE_KINDS], int maps, const u8 map_bits[][2])
{
    u8 *bytes = (u8 *)layout;
    for (unsigned i = 0; i < sizeof(*layout); i++) bytes[i] = 0;
    layout->regions = (u16)regions;
    layout->maps = (u16)maps;
    u16 base[SAVE_KINDS] = { 0 };
    for (int r = 0; r < regions; r++) {
        SaveRegion *region = &layout->region[r];
        region->key = keys[r];
        for (int k = 0; k < SAVE_KINDS; k++) {
            region->base[k] = base[k];
            region->count[k] = counts[r][k];
            base[k] += counts[r][k];
        }
    }
    if (map_bits)
        for (int m = 0; m < maps; m++)
            for (int k = 0; k < 2; k++) layout->map_bits[m][k] = map_bits[m][k];
    else for (int m = 0; m < maps; m++) {
        const MapDef *map = &MAPS[m];
        for (int i = 0; i < map->obj_count; i++)
            layout->map_bits[m][0] += (u8)obj_persists(map->objs[i].kind);
        for (int i = 0; i < map->feat_count; i++)
            layout->map_bits[m][1] += (u8)(map->feats[i].kind == EF_HIDDEN);
    }
}

static void save_layout_current(SaveLayout *layout)
{
    save_layout_fill(layout, SAVE_REGION_COUNT, SAVE_REGION_KEYS, SAVE_CURRENT_COUNTS,
                     MAP_COUNT, 0);
}

static void save_layout_v5(SaveLayout *layout)
{
    save_layout_fill(layout, SAVE_V5_REGION_COUNT, SAVE_V5_KEYS, SAVE_V5_COUNTS,
                     SAVE_V5_MAP_COUNT, SAVE_V5_MAP_BITS);
}

static int save_layout_valid(const SaveLayout *layout)
{
    if (!layout->regions || layout->regions > SAVE_LAYOUT_REGIONS ||
        !layout->maps || layout->maps >= SAVE_LAYOUT_MAPS) return 0;
    u16 base[SAVE_KINDS] = { 0 };
    for (int r = 0; r < layout->regions; r++) {
        const SaveRegion *region = &layout->region[r];
        if (!region->key) return 0;
        for (int k = 0; k < SAVE_KINDS; k++) {
            if (region->base[k] != base[k]) return 0;
            base[k] += region->count[k];
            if (base[k] > 512) return 0;
        }
    }
    return base[SAVE_MAP] == layout->maps;
}

static int save_id_map(const SaveLayout *old, const SaveLayout *now, int kind, int id)
{
    for (int r = 0; r < old->regions; r++) {
        const SaveRegion *from = &old->region[r];
        int offset = id - from->base[kind];
        if (offset < 0 || offset >= from->count[kind]) continue;
        for (int n = 0; n < now->regions; n++)
            if (now->region[n].key == from->key && offset < now->region[n].count[kind])
                return now->region[n].base[kind] + offset;
        return -1;
    }
    return -1;
}

static void save_bits_map(u8 *dst, int dst_bytes, const u8 *src, int src_bytes,
                          const SaveLayout *old, const SaveLayout *now, int kind)
{
    u8 tmp[64] = { 0 };
    for (int i = 0; i < src_bytes * 8; i++)
        if (src[i >> 3] & (1u << (i & 7))) {
            int mapped = save_id_map(old, now, kind, i);
            if (mapped >= 0 && mapped < dst_bytes * 8)
                tmp[mapped >> 3] |= (u8)(1u << (mapped & 7));
        }
    for (int i = 0; i < dst_bytes; i++) dst[i] = tmp[i];
}

static void save_map_puzzle_bits(u8 *dst, const u8 *src, int bytes, int bit_kind,
                                 const SaveLayout *old, const SaveLayout *now)
{
    u8 tmp[32] = { 0 };
    int old_base = 0;
    for (int m = 0; m < old->maps; m++) {
        int next = save_id_map(old, now, SAVE_MAP, m);
        if (next >= 0) {
            int new_base = 0;
            for (int j = 0; j < next; j++) new_base += now->map_bits[j][bit_kind];
            int n = old->map_bits[m][bit_kind];
            if (n > now->map_bits[next][bit_kind]) n = now->map_bits[next][bit_kind];
            for (int j = 0; j < n; j++)
                if (old_base + j < bytes * 8 && new_base + j < bytes * 8 &&
                    (src[(old_base + j) >> 3] & (1u << ((old_base + j) & 7))))
                    tmp[(new_base + j) >> 3] |= (u8)(1u << ((new_base + j) & 7));
        }
        old_base += old->map_bits[m][bit_kind];
    }
    for (int i = 0; i < bytes; i++) dst[i] = tmp[i];
}

static int save_rebase(SaveData *data)
{
    EWRAM_BSS static SaveLayout current;
    save_layout_current(&current);
    const SaveLayout *old = &data->layout;
    if (!save_layout_valid(old)) return 0;
    int map = save_id_map(old, &current, SAVE_MAP, data->map);
    if (map < 0 || map >= MAP_COUNT) return 0;
    for (int i = 0; i < data->party_count; i++) {
        int m = save_id_map(old, &current, SAVE_MAP, data->party[i].met_map);
        data->party[i].met_map = (u8)(data->party[i].met_map == MAP_NONE ? MAP_NONE : (m < 0 ? MAP_REST : m));
    }
    for (int i = 0; i < data->storage_count; i++) {
        int m = save_id_map(old, &current, SAVE_MAP, data->storage[i].met_map);
        data->storage[i].met_map = (u8)(data->storage[i].met_map == MAP_NONE ? MAP_NONE : (m < 0 ? MAP_REST : m));
    }
    save_bits_map(data->flags, FLAG_BYTES, data->flags, FLAG_BYTES, old, &current, SAVE_FLAG);
    save_bits_map(data->satchels, ITEM_FLAG_BYTES, data->satchels, ITEM_FLAG_BYTES, old, &current, SAVE_SATCHEL);
    save_bits_map(data->wardens, TRAINER_FLAG_BYTES, data->wardens, TRAINER_FLAG_BYTES, old, &current, SAVE_WARDEN);
    save_bits_map(data->lore_known, 32, data->lore_known, 32, old, &current, SAVE_LORE);
    save_bits_map(data->lore_unread, 32, data->lore_unread, 32, old, &current, SAVE_LORE);
    TravelState old_travel = { 0 };
    unsigned saved = data->mod_size[4];
    if (saved > sizeof(old_travel)) saved = sizeof(old_travel);
    for (unsigned i = 0; i < saved; i++) ((u8 *)&old_travel)[i] = data->travel[i];
    TravelState new_travel = old_travel;
    for (int i = 0; i < 16; i++) new_travel.visited[i] = new_travel.visited_hi[i] = 0;
    for (int i = 0; i < old->maps; i++) {
        int marked = i < 128 ? bit_get(old_travel.visited, i) : bit_get(old_travel.visited_hi, i - 128);
        int next = save_id_map(old, &current, SAVE_MAP, i);
        if (marked && next >= 0 && next < MAP_COUNT) {
            if (next < 128) bit_set(new_travel.visited, next);
            else bit_set(new_travel.visited_hi, next - 128);
        }
    }
    int hearth = save_id_map(old, &current, SAVE_MAP, old_travel.last_hearth);
    new_travel.last_hearth = (u8)(hearth < 0 ? MAP_REST : hearth);
    save_map_puzzle_bits(new_travel.puzzle, old_travel.puzzle, 16, 0, old, &current);
    save_map_puzzle_bits(new_travel.secrets, old_travel.secrets, 8, 1, old, &current);
    for (unsigned i = 0; i < sizeof(new_travel); i++) data->travel[i] = ((u8 *)&new_travel)[i];
    if (data->mod_size[4]) data->mod_size[4] = sizeof(new_travel);
    u8 stages[QUEST_MAX] = { 0 };
    for (int i = 0; i < QUEST_MAX && i < data->mod_size[5]; i++) {
        int next = save_id_map(old, &current, SAVE_QUEST, i);
        if (next >= 0 && next < QUEST_MAX) stages[next] = data->quest[i];
    }
    if (data->mod_size[5])
        for (int i = 0; i < QUEST_MAX; i++) data->quest[i] = stages[i];
    data->map = (u8)map;
    data->layout = current;
    return 1;
}

static void save_capture(SaveData *data)
{
    u8 *raw = (u8 *)data;
    for (unsigned i = 0; i < sizeof(*data); i++) raw[i] = 0;
    data->magic = SAVE_MAGIC;
    data->version = SAVE_VERSION;
    data->size = sizeof(*data);
    data->party_count = (u8)party_count;
    data->storage_count = (u16)storage_count;
    for (int i = 0; i < PARTY_MAX; i++) data->party[i] = party[i];
    for (int i = 0; i < STORAGE_MAX; i++) data->storage[i] = storage[i];
    int n = 0;
    for (int i = 0; i < ITEM_COUNT && n < BAG_SAVE_MAX; i++)
        if (bag[i] > 0) {
            data->bag[n].code = item_code(i);
            data->bag[n].count = (u16)bag[i];
            n++;
        }
    data->bag_count = (u16)n;
    data->money = (u32)money;
    for (int i = 0; i < SP_COUNT; i++) {
        if (dex_seen[i]) data->seen[i >> 3] |= (u8)(1u << (i & 7));
        if (dex_caught[i]) data->caught[i >> 3] |= (u8)(1u << (i & 7));
    }
    for (int i = 0; i < FLAG_BYTES; i++) data->flags[i] = story_bits[i];
    for (int i = 0; i < ITEM_FLAG_BYTES; i++) data->satchels[i] = item_bits[i];
    for (int i = 0; i < TRAINER_FLAG_BYTES; i++) data->wardens[i] = trainer_bits[i];
    for (int i = 0; i < LORE_BYTES; i++) {
        data->lore_known[i] = lore_known[i];
        data->lore_unread[i] = lore_unread[i];
    }
    data->hush_steps = hush_steps;
    data->step_counter = step_counter;
    const u8 *o = (const u8 *)&opt;
    for (int i = 0; i < 16; i++) data->options[i] = o[i];
    data->map = (u8)cur_map;
    data->player_x = (u8)player.x;
    data->player_y = (u8)player.y;
    data->facing = player.facing;
    data->level = (u8)(player.level + 1);
    mod_store(data->time, &data->mod_size[0], &gtime, sizeof(gtime));
    mod_store(data->farm, &data->mod_size[1], &farm, sizeof(farm));
    mod_store(data->craft, &data->mod_size[2], &craft, sizeof(craft));
    mod_store(data->fusion, &data->mod_size[3], &fusion, sizeof(fusion));
    mod_store(data->travel, &data->mod_size[4], &travel, sizeof(travel));
    mod_store(data->quest, &data->mod_size[5], &quest, sizeof(quest));
    mod_store(data->events, &data->mod_size[6], &events, sizeof(events));
    save_layout_current(&data->layout);
    data->checksum = save_checksum(data);
}

/* Capture the current game state in v7 (u8-move) format for migration tests. */
MAYBE_UNUSED static void save_capture_v7(SaveDataV7 *data)
{
    u8 *raw = (u8 *)data;
    for (unsigned i = 0; i < sizeof(*data); i++) raw[i] = 0;
    data->magic = SAVE_MAGIC;
    data->version = 7u;
    data->size = sizeof(*data);
    data->party_count = (u8)party_count;
    data->storage_count = (u16)storage_count;
    for (int i = 0; i < PARTY_MAX; i++) data->party[i] = monster_to_v7(&party[i]);
    for (int i = 0; i < STORAGE_MAX; i++) data->storage[i] = boxmon_to_v7(&storage[i]);
    int n = 0;
    for (int i = 0; i < ITEM_COUNT && n < BAG_SAVE_MAX; i++)
        if (bag[i] > 0) {
            data->bag[n].code = item_code(i);
            data->bag[n].count = (u16)bag[i];
            n++;
        }
    data->bag_count = (u16)n;
    data->money = (u32)money;
    for (int i = 0; i < SP_COUNT; i++) {
        if (dex_seen[i]) data->seen[i >> 3] |= (u8)(1u << (i & 7));
        if (dex_caught[i]) data->caught[i >> 3] |= (u8)(1u << (i & 7));
    }
    for (int i = 0; i < FLAG_BYTES; i++) data->flags[i] = story_bits[i];
    for (int i = 0; i < ITEM_FLAG_BYTES; i++) data->satchels[i] = item_bits[i];
    for (int i = 0; i < TRAINER_FLAG_BYTES; i++) data->wardens[i] = trainer_bits[i];
    for (int i = 0; i < LORE_BYTES; i++) {
        data->lore_known[i] = lore_known[i];
        data->lore_unread[i] = lore_unread[i];
    }
    data->hush_steps = hush_steps;
    data->step_counter = step_counter;
    const u8 *o = (const u8 *)&opt;
    for (int i = 0; i < 16; i++) data->options[i] = o[i];
    data->map = (u8)cur_map;
    data->player_x = (u8)player.x;
    data->player_y = (u8)player.y;
    data->facing = player.facing;
    data->level = (u8)(player.level + 1);
    mod_store(data->time, &data->mod_size[0], &gtime, sizeof(gtime));
    mod_store(data->farm, &data->mod_size[1], &farm, sizeof(farm));
    mod_store(data->craft, &data->mod_size[2], &craft, sizeof(craft));
    mod_store(data->fusion, &data->mod_size[3], &fusion, sizeof(fusion));
    mod_store(data->travel, &data->mod_size[4], &travel, sizeof(travel));
    mod_store(data->quest, &data->mod_size[5], &quest, sizeof(quest));
    mod_store(data->events, &data->mod_size[6], &events, sizeof(events));
    save_layout_current(&data->layout);
    data->checksum = fnv_bytes(data, SAVE_V5_SIZE - sizeof(data->checksum));
    data->checksum_v6 = fnv_bytes(data, (u8 *)&data->checksum_v6 - (u8 *)data);
    data->checksum_v7 = fnv_bytes(data, sizeof(*data) - sizeof(data->checksum_v7));
}

static int save_valid(const SaveData *data)
{
    if (data->magic != SAVE_MAGIC || data->version != SAVE_VERSION || data->size != sizeof(*data) ||
        data->checksum != save_checksum(data) ||
        !save_layout_valid(&data->layout) ||
        data->party_count > PARTY_MAX || data->storage_count > STORAGE_MAX ||
        data->bag_count > BAG_SAVE_MAX || data->money > 9999999u ||
        data->map >= data->layout.maps || data->facing > 3 ||
        ((data->flags[FLAG_STARTER >> 3] >> (FLAG_STARTER & 7) & 1) && !data->party_count))
        return 0;
    for (int i = 0; i < data->bag_count; i++)
        if (data->bag[i].count > 999) return 0;
    for (int i = 0; i < data->party_count; i++)
        if (!monster_valid(&data->party[i])) return 0;
    for (int i = 0; i < data->storage_count; i++)
        if (!boxmon_valid(&data->storage[i])) return 0;
    return 1;
}

/* Check the decoded, flag-patched map after restoring modules. A deck is
 * walkable independently of the wall/water underneath it. */
static int save_position_safe(int x, int y, int level)
{
    if (x < 0 || y < 0 || x >= map_w || y >= map_h || level < 0 || level > 3) return 0;
    u16 e = elev_at(x, y);
    int top = map_elevated && ec_walkable(EV_COVER(e)) &&
              level == EV_HI(e) && level != EV_LO(e);
    if (elev_level_at(x, y, level, -1) != level) return 0;
    int a = cell_attr(x, y);
    if (!top && (a & A_WATER))
        return travel.surfing && !(a & A_DEEP) && travel_surf_cell(x, y);
    /* People and kin return to their home cells during reload. Their
     * transient occupancy must not relocate an otherwise valid saved tile. */
    return top ? !travel_top_solid(x, y, level) : !(a & (A_SOLID | A_LEDGE));
}

static int save_authored_landing(int map, int *x, int *y, int *level)
{
    map_load(map);
    for (int i = 0; i < WARP_COUNT; i++) {
        const Warp *w = &WARPS[i];
        if (w->dest != map || !warp_is_open(w)) continue;
        int lv = elev_level_at(w->dx, w->dy, -1, DIR_UP);
        if (!save_position_safe(w->dx, w->dy, lv)) continue;
        *x = w->dx;
        *y = w->dy;
        *level = lv;
        return 1;
    }
    return 0;
}

static void save_recover_position(int *x, int *y, int *level)
{
    /* A single authored entry is unambiguous. Multiple portals might lie on
     * opposite sides of a story gate, so fall back to the last Hearth. */
    int count = 0, ax = 0, ay = 0, al = 0;
    for (int i = 0; i < WARP_COUNT; i++) {
        const Warp *w = &WARPS[i];
        if (w->dest != cur_map || !warp_is_open(w)) continue;
        int lv = elev_level_at(w->dx, w->dy, -1, DIR_UP);
        if (!save_position_safe(w->dx, w->dy, lv)) continue;
        if (!count) { ax = w->dx; ay = w->dy; al = lv; count = 1; }
        else if (ax != w->dx || ay != w->dy) count = 2;
    }
    if (count == 1) { *x = ax; *y = ay; *level = al; return; }
    int hearth = travel.last_hearth;
    if (hearth >= MAP_COUNT || !(MAPS[hearth].flags & MF_HEAL)) hearth = MAP_REST;
    travel.surfing = 0;
    travel.biking = 0;
    if (save_authored_landing(hearth, x, y, level) ||
        save_authored_landing(MAP_REST, x, y, level)) return;
    /* Even the Hearth door was reshaped: use a safe cell inside the
     * starting Hearth, never an arbitrary cell across the old route. */
    for (int yy = 0; yy < map_h; yy++) for (int xx = 0; xx < map_w; xx++) {
        int lv = elev_level_at(xx, yy, -1, -1);
        if (!save_position_safe(xx, yy, lv)) continue;
        *x = xx; *y = yy; *level = lv;
        return;
    }
}

static void save_apply(const SaveData *data)
{
    party_count = data->party_count;
    storage_count = data->storage_count;
    for (int i = 0; i < PARTY_MAX; i++) party[i] = data->party[i];
    for (int i = 0; i < STORAGE_MAX; i++) storage[i] = data->storage[i];
    for (int i = 0; i < ITEM_COUNT; i++) bag[i] = 0;
    for (int i = 0; i < data->bag_count; i++) {
        int it = item_from_code(data->bag[i].code);
        if (it >= 0) bag[it] = data->bag[i].count;
    }
    money = (int)data->money;
    for (int i = 0; i < SP_COUNT; i++) {
        dex_seen[i] = (data->seen[i >> 3] >> (i & 7)) & 1;
        dex_caught[i] = (data->caught[i >> 3] >> (i & 7)) & 1;
    }
    for (int i = 0; i < FLAG_BYTES; i++) story_bits[i] = data->flags[i];
    for (int i = 0; i < ITEM_FLAG_BYTES; i++) item_bits[i] = data->satchels[i];
    for (int i = 0; i < TRAINER_FLAG_BYTES; i++) trainer_bits[i] = data->wardens[i];
    for (int i = 0; i < LORE_BYTES; i++) {
        lore_known[i] = data->lore_known[i];
        lore_unread[i] = data->lore_unread[i];
    }
    hush_steps = data->hush_steps;
    step_counter = data->step_counter;
    u8 *o = (u8 *)&opt;
    for (int i = 0; i < 16; i++) o[i] = data->options[i];
    opt.text_speed = (u8)(opt.text_speed % TEXT_SPEED_COUNT);
    opt.battle_anims &= 1;
    opt.sound &= 1;
    opt.follower &= 1;
    opt.autosave &= 1;
    opt.music &= 1;
    opt.music_vol = (u8)(opt.music_vol % 3);
    opt.hud_clock &= 1;
    opt.battle_speed &= 1;
    opt.bike_auto &= 1;
    opt.admin &= 1;
    modules_reset();
    mod_load(&gtime, data->time, data->mod_size[0], sizeof(gtime));
    mod_load(&farm, data->farm, data->mod_size[1], sizeof(farm));
    mod_load(&craft, data->craft, data->mod_size[2], sizeof(craft));
    mod_load(&fusion, data->fusion, data->mod_size[3], sizeof(fusion));
    mod_load(&travel, data->travel, data->mod_size[4], sizeof(travel));
    mod_load(&quest, data->quest, data->mod_size[5], sizeof(quest));
    mod_load(&events, data->events, data->mod_size[6], sizeof(events));
    events_validate();
    modules_validate();
    map_load(data->map);
    int x = data->player_x, y = data->player_y;
    int level = (x < map_w && y < map_h)
        ? elev_level_at(x, y, data->level ? data->level - 1 : -1, data->facing) : -1;
    if (!save_position_safe(x, y, level)) save_recover_position(&x, &y, &level);
    player.x = (s16)x;
    player.y = (s16)y;
    player.facing = data->facing;
    player.ox = player.oy = 0;
    player.moving = 0;
    player.level = (u8)level;
}

/* ---- v5 / v6 / v7 migration ---- */

/* Convert a verified v5/v6/v7 SaveDataV7 buffer (layout already filled)
 * into a current v8 SaveData, widening u8 move IDs to u16. */
static int save_convert_v7(const SaveDataV7 *d, int has_events, SaveData *out)
{
    if (d->party_count > PARTY_MAX || d->storage_count > STORAGE_MAX ||
        d->bag_count > BAG_SAVE_MAX)
        return 0;
    u8 *raw = (u8 *)out;
    for (unsigned i = 0; i < sizeof(*out); i++) raw[i] = 0;
    out->magic = SAVE_MAGIC;
    out->version = SAVE_VERSION;
    out->size = sizeof(*out);
    out->party_count = d->party_count;
    out->map = d->map;
    out->player_x = d->player_x;
    out->player_y = d->player_y;
    out->storage_count = d->storage_count;
    out->bag_count = d->bag_count;
    out->facing = d->facing;
    out->level = d->level;
    for (int i = 0; i < PARTY_MAX; i++) out->party[i] = monster_from_v7(&d->party[i]);
    for (int i = 0; i < STORAGE_MAX; i++) out->storage[i] = boxmon_from_v7(&d->storage[i]);
    for (int i = 0; i < BAG_SAVE_MAX; i++) out->bag[i] = d->bag[i];
    out->money = d->money;
    for (int i = 0; i < 32; i++) {
        out->seen[i] = d->seen[i];
        out->caught[i] = d->caught[i];
        out->lore_known[i] = d->lore_known[i];
        out->lore_unread[i] = d->lore_unread[i];
    }
    for (int i = 0; i < FLAG_BYTES; i++) out->flags[i] = d->flags[i];
    for (int i = 0; i < ITEM_FLAG_BYTES; i++) out->satchels[i] = d->satchels[i];
    for (int i = 0; i < TRAINER_FLAG_BYTES; i++) out->wardens[i] = d->wardens[i];
    out->hush_steps = d->hush_steps;
    out->step_counter = d->step_counter;
    for (int i = 0; i < 16; i++) out->options[i] = d->options[i];
    for (int i = 0; i < 8; i++) out->mod_size[i] = d->mod_size[i];
    if (out->mod_size[1] > MOD_FARM_MAX) out->mod_size[1] = 0;
    for (int i = 0; i < MOD_TIME_MAX; i++) out->time[i] = d->time[i];
    for (int i = 0; i < MOD_FARM_MAX; i++) out->farm[i] = d->farm[i];
    for (int i = 0; i < MOD_CRAFT_MAX; i++) out->craft[i] = d->craft[i];
    for (int i = 0; i < MOD_FUSION_MAX; i++) out->fusion[i] = d->fusion[i];
    for (int i = 0; i < MOD_TRAVEL_MAX; i++) out->travel[i] = d->travel[i];
    for (int i = 0; i < MOD_QUEST_MAX; i++) out->quest[i] = d->quest[i];
    if (has_events) {
        for (int i = 0; i < MOD_EVENTS_MAX; i++) out->events[i] = d->events[i];
    } else {
        out->mod_size[6] = 0;
    }
    out->layout = d->layout;
    if (!save_rebase(out)) return 0;
    out->checksum = save_checksum(out);
    return save_valid(out);
}

/* ---- v4 migration ---- */

static int save_from_v4(const SaveDataV4 *d, SaveData *out)
{
    if (d->magic != SAVE_MAGIC || d->version != 4u || d->size != sizeof(*d) ||
        d->checksum != fnv_bytes(d, sizeof(*d) - sizeof(d->checksum)) ||
        d->party_count > PARTY_MAX || d->storage_count > STORAGE_MAX)
        return 0;
    u8 *raw = (u8 *)out;
    for (unsigned i = 0; i < sizeof(*out); i++) raw[i] = 0;
    out->magic = SAVE_MAGIC;
    out->version = SAVE_VERSION;
    out->size = sizeof(*out);
    out->party_count = d->party_count;
    out->map = d->map;
    out->player_x = d->player_x;
    out->player_y = d->player_y;
    out->storage_count = d->storage_count;
    out->bag_count = d->bag_count;
    out->facing = d->facing;
    for (int i = 0; i < PARTY_MAX; i++) out->party[i] = monster_from_v4(&d->party[i]);
    for (int i = 0; i < 240 && i < STORAGE_MAX; i++) out->storage[i] = boxmon_from_v4(&d->storage[i]);
    for (int i = 0; i < 200 && i < BAG_SAVE_MAX; i++) out->bag[i] = d->bag[i];
    out->money = d->money;
    for (int i = 0; i < 32; i++) {
        out->seen[i] = d->seen[i];
        out->caught[i] = d->caught[i];
        out->lore_known[i] = d->lore_known[i];
        out->lore_unread[i] = d->lore_unread[i];
    }
    for (int i = 0; i < 64 && i < FLAG_BYTES; i++) out->flags[i] = d->flags[i];
    for (int i = 0; i < 64 && i < ITEM_FLAG_BYTES; i++) out->satchels[i] = d->satchels[i];
    for (int i = 0; i < 64 && i < TRAINER_FLAG_BYTES; i++) out->wardens[i] = d->wardens[i];
    out->hush_steps = d->hush_steps;
    out->step_counter = d->step_counter;
    for (int i = 0; i < 16; i++) out->options[i] = d->options[i];
    for (int i = 0; i < 8; i++) out->mod_size[i] = d->mod_size[i];
    if (out->mod_size[1] > MOD_FARM_MAX) out->mod_size[1] = 0;
    for (int i = 0; i < 32 && i < MOD_TIME_MAX; i++) out->time[i] = d->time[i];
    for (int i = 0; i < 3072 && i < MOD_FARM_MAX; i++) out->farm[i] = d->farm[i];
    for (int i = 0; i < 256 && i < MOD_CRAFT_MAX; i++) out->craft[i] = d->craft[i];
    for (int i = 0; i < 256 && i < MOD_FUSION_MAX; i++) out->fusion[i] = d->fusion[i];
    for (int i = 0; i < 256 && i < MOD_TRAVEL_MAX; i++) out->travel[i] = d->travel[i];
    for (int i = 0; i < 128 && i < MOD_QUEST_MAX; i++) out->quest[i] = d->quest[i];
    save_layout_v5(&out->layout);
    if (!save_rebase(out)) return 0;
    out->checksum = save_checksum(out);
    return save_valid(out);
}

/* ---- v3 migration ---- */

static int save_v3_valid(const SaveDataV3 *d)
{
    if (d->magic != SAVE_MAGIC || d->version != 3u ||
        d->checksum != fnv_bytes(d, sizeof(*d) - sizeof(d->checksum)) ||
        d->party_count < 0 || d->party_count > 6 || d->storage_count < 0 || d->storage_count > 30 ||
        d->money < 0 || d->map < 0 || d->map > MAP_STATION)
        return 0;
    for (int i = 0; i < d->party_count + d->storage_count; i++) {
        Monster m = monster_from_v4(i < d->party_count ? &d->party[i] : &d->storage[i - d->party_count]);
        if (!monster_valid(&m)) return 0;
    }
    return 1;
}

static void save_apply_v3(const SaveDataV3 *d)
{
    new_game();
    party_count = d->party_count;
    for (int i = 0; i < party_count; i++) party[i] = monster_from_v4(&d->party[i]);
    storage_count = 0;
    for (int i = 0; i < d->storage_count; i++) {
        Monster m = monster_from_v4(&d->storage[i]);
        storage_add(&m);
    }
    for (int i = 0; i < 17; i++) bag[i] = clampi(d->bag[i], 0, 999);
    money = clampi(d->money, 0, 9999999);
    for (int i = 0; i < 32; i++) {
        dex_seen[i] = d->seen[i] ? 1 : 0;
        dex_caught[i] = d->caught[i] ? 1 : 0;
    }
    for (int f = 0; f < 32; f++)
        if (d->story_flags >> f & 1) flag_set(f);
    for (int i = 0; i < 64; i++)
        if (d->item_flags[i >> 5] >> (i & 31) & 1) item_take(i);
    for (int t = 0; t < 32; t++)
        if (d->trainer_flags >> t & 1) trainer_mark_beaten(t);
    for (int i = 0; i < 10; i++) {
        lore_known[i] = d->lore_known[i];
        lore_unread[i] = d->lore_unread[i];
    }
    hush_steps = d->hush_steps;
    step_counter = d->step_counter;
    opt.text_speed = (u8)(d->options[0] % TEXT_SPEED_COUNT);
    opt.battle_anims = d->options[1] & 1;
    opt.sound = d->options[2] & 1;
    opt.follower = d->options[3] & 1;
    opt.autosave = d->options[4] & 1;
    map_load(d->map);
    player.x = (s16)clampi(d->player_x, 0, MAPS[d->map].w - 1);
    player.y = (s16)clampi(d->player_y, 0, MAPS[d->map].h - 1);
    player.facing = (u8)(d->facing & 3);
    player.ox = player.oy = 0;
    player.moving = 0;
}

/* ---- v2 migration ---- */

static int save_v2_valid(const SaveDataV2 *d)
{
    if (d->magic != SAVE_MAGIC || d->version != 2u ||
        d->checksum != fnv_bytes(d, sizeof(*d) - sizeof(d->checksum)) ||
        d->party_count < 0 || d->party_count > PARTY_MAX ||
        d->storage_count < 0 || d->storage_count > 30)
        return 0;
    for (int i = 0; i < d->party_count + d->storage_count; i++) {
        const MonsterV2 *m = i < d->party_count ? &d->party[i] : &d->storage[i - d->party_count];
        if (m->species >= SP_COUNT || m->level < 1 || m->level > MAX_LEVEL) return 0;
    }
    return 1;
}

/* An old kin keeps species, level, XP, moves and health; the rest is rolled. */
static Monster migrate_v2_monster(const MonsterV2 *o)
{
    Monster m = monster_make(o->species, o->level);
    int known = 0;
    for (int i = 0; i < MAX_MOVES; i++) {
        u16 mv = move_from_u8(o->moves[i]);
        if (mv < MOVE_COUNT) {
            m.moves[known] = mv;
            m.pp[known] = (u8)clampi(o->pp[i], 0, MOVES[mv].pp);
            known++;
        }
    }
    if (known)
        for (int i = known; i < MAX_MOVES; i++) m.moves[i] = MOVE_NONE;
    m.xp = o->xp < xp_for_level(m.level) ? xp_for_level(m.level) : o->xp;
    m.status = o->status < STATUS_COUNT ? o->status : STATUS_NONE;
    m.sleep_turns = o->sleep_turns;
    m.met_map = MET_NOWHERE;
    m.bond = 140;
    if (o->max_hp) m.hp = (u16)clampi(m.max_hp * o->hp / o->max_hp, o->hp ? 1 : 0, m.max_hp);
    return m;
}

static void save_apply_v2(const SaveDataV2 *d)
{
    new_game();
    party_count = d->party_count;
    for (int i = 0; i < party_count; i++) party[i] = migrate_v2_monster(&d->party[i]);
    storage_count = 0;
    for (int i = 0; i < d->storage_count; i++) {
        Monster m = migrate_v2_monster(&d->storage[i]);
        storage_add(&m);
    }
    for (int i = 0; i < 16 && i < ITEM_COUNT; i++) bag[i] = clampi(d->bag[i], 0, 999);
    money = clampi(d->money, 0, 999999);
    for (int i = 0; i < 32; i++) {
        dex_seen[i] = d->seen[i] ? 1 : 0;
        dex_caught[i] = d->caught[i] ? 1 : 0;
    }
    for (int f = 0; f < 4; f++)
        if (d->story_flags >> f & 1) flag_set(f);
    flag_set(FLAG_INTRO);
    if (party_count) {
        flag_set(FLAG_STARTER);
        flag_set(FLAG_TWIN_CRYSTAL);
        flag_set(FLAG_PIP_GIFT);
    }
    map_load(MAP_HOME);
    player.x = 9;
    player.y = 3;
    player.facing = DIR_DOWN;
}

/* ---- v1 migration ---- */

static int save_v1_valid(const SaveDataV1 *d)
{
    if (d->magic != SAVE_MAGIC || d->version != 1u ||
        d->checksum != fnv_bytes(d, sizeof(*d) - sizeof(d->checksum)) ||
        d->party_count < 0 || d->party_count > 6)
        return 0;
    for (int i = 0; i < d->party_count; i++)
        if (d->party[i].species >= 12 || d->party[i].level < 1 || d->party[i].level > 100)
            return 0;
    return 1;
}

static void save_apply_v1(const SaveDataV1 *d)
{
    new_game();
    party_count = 0;
    for (int i = 0; i < d->party_count; i++) {
        const MonsterV1 *o = &d->party[i];
        Monster m = monster_make(V1_SPECIES[o->species], o->level);
        if (o->max_hp > 0) m.hp = (u16)(m.max_hp * (o->cur_hp > 0 ? o->cur_hp : 0) / o->max_hp);
        party[party_count++] = m;
    }
    bag[ITEM_TONIC] = clampi(d->bag[0], 0, 999);
    bag[ITEM_BIG_TONIC] = clampi(d->bag[1], 0, 999);
    bag[ITEM_LANTERN] = clampi(d->bag[2], 0, 999);
    for (int i = 0; i < 12; i++) {
        dex_seen[V1_SPECIES[i]] = d->seen[i] ? 1 : 0;
        dex_caught[V1_SPECIES[i]] = d->caught[i] ? 1 : 0;
    }
    if (d->starter_given && party_count) flag_set(FLAG_STARTER);
}

/* ---- SRAM access ---- */

static void sram_read(void *dst, volatile u8 *sram, unsigned n)
{
    u8 *bytes = dst;
    for (unsigned i = 0; i < n; i++) bytes[i] = sram[i];
}

static void sram_write(const void *src, volatile u8 *sram, unsigned n)
{
    const u8 *bytes = src;
    for (unsigned i = 0; i < n; i++) sram[i] = bytes[i];
}

static int save_write_slot(const SaveData *data, volatile u8 *slot)
{
    EWRAM_BSS static SaveData check;
    sram_write(data, slot, sizeof(*data));
    sram_read(&check, slot, sizeof(check));
    const u8 *a = (const u8 *)data, *b = (const u8 *)&check;
    for (unsigned i = 0; i < sizeof(*data); i++)
        if (a[i] != b[i]) return 0;
    return save_valid(&check);
}

static int save_write_to(volatile u8 *sram)
{
    EWRAM_BSS static SaveData data;
    save_capture(&data);
    if (!save_valid(&data)) return 0;
    if (!save_write_slot(&data, sram + SAVE_BACKUP_OFFSET)) return 0;
    return save_write_slot(&data, sram);
}

/* SAVE_VERSION (8) = loaded, 7/6/5/4/3/2/1 = migrated from that version,
 * 0 = nothing usable. */
static int save_load_from(volatile u8 *sram)
{
    EWRAM_BSS static SaveData data;
    /* one buffer for whichever old layout is being tried */
    EWRAM_BSS static union { SaveDataV7 v7; SaveDataV4 v4; SaveDataV3 v3; SaveDataV2 v2; SaveDataV1 v1; } prev;
    SaveDataV7 *v7 = &prev.v7;
    SaveDataV3 *v3 = &prev.v3;
    SaveDataV2 *v2 = &prev.v2;
    SaveDataV1 *v1 = &prev.v1;
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_BACKUP_OFFSET : 0);
        sram_read(&data, base, sizeof(data));
        if (save_valid(&data) && save_rebase(&data)) {
            save_apply(&data);
            return SAVE_VERSION;
        }
    }
    /* v7: full 15424-byte layout with u8 move IDs */
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_BACKUP_OFFSET : 0);
        sram_read(v7, base, sizeof(*v7));
        if (v7->magic != SAVE_MAGIC || v7->version != 7u || v7->size != sizeof(*v7) ||
            v7->checksum_v7 != fnv_bytes(v7, sizeof(*v7) - sizeof(v7->checksum_v7)) ||
            !save_layout_valid(&v7->layout)) continue;
        if (save_convert_v7(v7, 1, &data)) {
            save_apply(&data);
            return 7;
        }
    }
    /* v6 ends after checksum_v6 (before events). */
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_BACKUP_OFFSET : 0);
        u8 *raw = (u8 *)v7;
        for (unsigned i = 0; i < sizeof(*v7); i++) raw[i] = 0;
        unsigned old_size = (u8 *)&v7->events - (u8 *)v7;
        sram_read(v7, base, old_size);
        if (v7->magic != SAVE_MAGIC || v7->version != 6u || v7->size != old_size ||
            v7->checksum_v6 != fnv_bytes(v7, (u8 *)&v7->checksum_v6 - (u8 *)v7) ||
            !save_layout_valid(&v7->layout)) continue;
        if (save_convert_v7(v7, 0, &data)) {
            save_apply(&data);
            return 6;
        }
    }
    /* v5 has the same prefix through checksum, before the appended v6 layout. */
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_BACKUP_OFFSET : 0);
        u8 *raw = (u8 *)v7;
        for (unsigned i = 0; i < sizeof(*v7); i++) raw[i] = 0;
        sram_read(v7, base, SAVE_V5_SIZE);
        if (v7->magic != SAVE_MAGIC || v7->version != 5u ||
            v7->size != SAVE_V5_SIZE ||
            v7->checksum != fnv_bytes(v7, SAVE_V5_SIZE - sizeof(v7->checksum)) ||
            v7->party_count > PARTY_MAX || v7->storage_count > STORAGE_MAX ||
            v7->bag_count > BAG_SAVE_MAX || v7->map >= SAVE_V5_MAP_COUNT) continue;
        save_layout_v5(&v7->layout);
        if (save_convert_v7(v7, 0, &data)) {
            save_apply(&data);
            return 5;
        }
    }
    /* version 4: the same slots, kin without nicknames */
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_BACKUP_OFFSET : 0);
        sram_read(&prev.v4, base, sizeof(prev.v4));
        if (save_from_v4(&prev.v4, &data)) {
            save_apply(&data);
            return 4;
        }
    }
    /* older versions used 4 KB slots at 0 and 4096 */
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_V3_BACKUP_OFFSET : 0);
        sram_read(v3, base, sizeof(*v3));
        if (save_v3_valid(v3)) {
            save_apply_v3(v3);
            return 3;
        }
    }
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_V3_BACKUP_OFFSET : 0);
        sram_read(v2, base, sizeof(*v2));
        if (save_v2_valid(v2)) {
            save_apply_v2(v2);
            return 2;
        }
    }
    for (int slot = 0; slot < 2; slot++) {
        volatile u8 *base = sram + (slot ? SAVE_V3_BACKUP_OFFSET : 0);
        sram_read(v1, base, sizeof(*v1));
        if (save_v1_valid(v1)) {
            save_apply_v1(v1);
            return 1;
        }
    }
    return 0;
}

static int save_write(void)
{
    return save_write_to((volatile u8 *)MEM_SRAM);
}

static int save_load(void)
{
    return save_load_from((volatile u8 *)MEM_SRAM);
}
