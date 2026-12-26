/*
 * world/village/scripts.c -- NPC scripts: static void scr_x(int npc) { ... }
 * (register each in script_ids.inc and script_table.inc). Owner: core (the original Maple Village area).
 */

static int story_hearth_talk(void); /* story/scripts.c, included after village */

static void scr_keeper(int npc) { (void)npc; script_keeper(); }
static void scr_aide(int npc) { (void)npc; script_aide(); }
static void scr_gran(int npc) { (void)npc; script_gran(); }
static void scr_baker(int npc) { (void)npc; script_baker(); }
static void scr_gardener(int npc) { (void)npc; script_gardener(); }
static void scr_marlo(int npc) { (void)npc; script_marlo(); }
static void scr_hermit(int npc) { (void)npc; script_hermit(); }
static void scr_vass(int npc) { (void)npc; script_vass(); }
static void scr_woodward(int npc) { (void)npc; script_woodward(); }
static void scr_kid(int npc) { (void)npc; script_kid(); }

static void scr_shop(int npc)
{
    (void)npc;
    dlg_ask("Welcome to MAPLE SHOP! What can I do for you?", SHOP_MENU, 3, shop_answer);
}

static void village_heal_answer(int choice)
{
    if (choice == 0) story_hearth_talk();
    heal_answer(choice);
}

static void scr_tender(int npc)
{
    (void)npc;
    dlg_ask("Welcome to the HEARTH HALL. Would your kin like to rest by the hearth?", HEARTH_MENU, 3,
            village_heal_answer);
}

static int market_act_tier(void)
{
    int tier = 1;
    if (flag(FLAG_STORM_CALMED)) tier = 2;
    if (flag(FLAG_VOLT_CREST)) tier = 3;
    if (flag(FLAG_TIDE_CREST)) tier = 4;
    if (flag(FLAG_CREST_ANVIL)) tier = 5;
    if (flag(FLAG_RIME_CREST)) tier = 6;
    if (flag(FLAG_LANTERN_CREST)) tier = 7;
    if (flag(FLAG_CREST_DREAM)) tier = 8;
    return tier;
}

static int maple_market_build_stock(u8 *out, int cap)
{
    static const u8 seed_pool[] = {
        ITEM_SEED_EMBERBERRY, ITEM_SEED_TIDEBERRY, ITEM_SEED_PUMPKIN,
        ITEM_SEED_MELON, ITEM_SEED_STRAWBERRY, ITEM_SEED_SNOWPEA, ITEM_SEED_MOTEBLOOM,
    };
    static const u8 sapling_pool[] = { ITEM_SAPLING_APPLE, ITEM_SAPLING_PEACH, ITEM_SPRINKLER };
    static const u8 extra_mat_pool[] = {
        ITEM_GLOWCAP, ITEM_GLOW_HONEY, ITEM_BONE_MEAL, ITEM_SILK_THREAD,
    };
    static const u8 base_shard_pool[] = { ITEM_BLOOM_SHARD, ITEM_SPARK_SHARD, ITEM_FROST_SHARD };
    static const u8 rare_shard_pool[] = { ITEM_HOLLOW_SHARD, ITEM_RELIC_SHARD, ITEM_METAL_SHARD };
    int day = gtime.day, tier = market_act_tier(), n = 0;

    for (int i = 0; i < 3 && n < cap; i++)
        out[n++] = seed_pool[(day + i * 2) % NDEC(seed_pool)];
    if (tier >= 4 && n < cap)
        out[n++] = sapling_pool[day % NDEC(sapling_pool)];
    if (tier >= 6 && n < cap)
        out[n++] = (day & 1) ? ITEM_RICH_COMPOST : ITEM_GROW_MULCH;

    static const u8 core_mats[] = {
        ITEM_IRON_ORE, ITEM_COAL, ITEM_MINT_LEAF, ITEM_HEARTGLASS_SAND, ITEM_SALT,
    };
    for (int i = 0; i < (int)NDEC(core_mats) && n < cap; i++)
        out[n++] = core_mats[i];
    if (n < cap) out[n++] = extra_mat_pool[day % NDEC(extra_mat_pool)];
    if (tier >= 5 && n < cap) out[n++] = ITEM_STARDUST_CHIP;

    if (n < cap) out[n++] = ITEM_LURE_INCENSE;
    if (n < cap) out[n++] = tier >= 5 ? ITEM_STAR_LANTERN : ITEM_GLOW_LANTERN;

    if (n < cap) out[n++] = ITEM_GRAND_TONIC;
    if (n < cap) out[n++] = ITEM_WAKE_BELL;
    if (tier >= 4 && n < cap) out[n++] = ITEM_MINT_TEA;

    if (n < cap) out[n++] = base_shard_pool[day % NDEC(base_shard_pool)];
    if (tier >= 4 && n < cap) out[n++] = rare_shard_pool[(day + 1) % NDEC(rare_shard_pool)];
    if (tier >= 6 && n < cap) out[n++] = ITEM_ASTRAL_SHARD;
    return n;
}

static void market_merchant_answer(int c)
{
    static u8 market_stock[24];
    if (c == 0) {
        int n = maple_market_build_stock(market_stock, (int)sizeof(market_stock));
        shop_open_stock(market_stock, n);
    } else if (c == 1) {
        dlg_say("Caravans bring fresh regional seeds and shards every morning, scaled to the crests you carry.");
    } else {
        dlg_say("Thank you for supporting the Maple Market Hall!");
    }
}

static void scr_market_merchant(int npc)
{
    (void)npc;
    dlg_ask("Welcome to MAPLE MARKET HALL! Regional goods, seeds, ores, lures and shards:", SHOP_MENU, 3,
            market_merchant_answer);
}
