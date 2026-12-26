/*
 * world/north/data.h -- map rows, stamps, decor, objects and wild slots of
 * the NORTH region (owner: W-NORTH): Frostpine Pass, Frosthollow and its
 * interiors, the Rime Hall, the hot spring, Whitecrown Peak, the Sky Isle,
 * Glimmer Caverns (two floors) and the Starfall Grotto.
 *
 * Edge contracts (docs/EXPANSION.md 9):
 *   FROSTPINE PASS south  x 11-12  <-> STORMSTONE RISE north (x 11-12)
 *   FROSTPINE PASS north  x 19-20  <-> FROSTHOLLOW south
 *   FROSTHOLLOW north     x 19-20  <-> WHITECROWN PEAK south
 * Doors: Frosthollow's cave mouth -> GLIMMER CAVERNS (exit mat back);
 * Glimmer stairs down <-> Glimmer Depths stairs up; the Depths' violet
 * crack -> STARFALL GROTTO (exit mat back). The SKY ISLE is reached only by
 * FLY (fly point in flypoints.inc).
 *
 * 'snow' legend (tools/tilesets/ts_snow.py):
 *   .  snow   ,  drift (wild kin)   =  trodden path   ~  icy water
 *   P p  snowy pine (top / bottom)   L [ ]  icy ledge   C c  cliff / face
 *   R  crag   #  slate cobbles   i  ice (slide)   7 8 9 4 6 1 2 3  ice rim
 *   o  rock in the ice   K  sea of clouds   F  hall floor   W w  hall wall
 *   D  exit mat   ' '  void
 * 'cave' legend (tools/tilesets/ts_cave.py):
 *   .  floor   ,  glowmoss (wild kin)   =  gravel path   ~  underground lake
 *   X  rock mass   c  wall face   Q  crystal vein   *  crystal outcrop
 *   L [ ]  ledge   D  exit mat   7 8 9 4 5 6 1 2 3  the starlit pool
 */

/* FROSTPINE PASS (40 x 44) */
static const char *const FROSTPINE_ROWS[] = {
    "PPPPPPPPPPPPPPPPPPP==PPPPPPPPPPPPPPPPPPP", /*  0 */
    "PPPPPPPPppppppppppp==pppppppppppPPPPppPP", /*  1 */
    "PPPPPPPP.....RRR...==...........ppPP..PP", /*  2 */
    "PPPPPPPPPP,..RRR...==..........RRRPPPPPP", /*  3 */
    "PPPPPPPPPP,,.RRR...==.........,RRRPPPPPP", /*  4 */
    "PPpPPPpppp,........==....,,,,,,,pPPPPPPP", /*  5 */
    "PP.ppp,,,,.........==....,,,,,,,,PPPppPP", /*  6 */
    "PP...,,,,,,........==.....,,,,,,,PPp..PP", /*  7 */
    "PP.................==.........,,,pp...PP", /*  8 */
    "PP.................==.................PP", /*  9 */
    "PP.................==.................PP", /* 10 */
    "PP.................==.................PP", /* 11 */
    "PP.==================.................PP", /* 12 */
    "PP............PPPp.==.........P.,.....PP", /* 13 */
    "PP.788888889..ppp..==......PPPP,,,....PP", /* 14 */
    "PP.4iiiiiii6.......==......PPPPP,,....PP", /* 15 */
    "PP.4iioiiii6.......==......pPPPp,,....PP", /* 16 */
    "PP.4iiiiiii6.......==....,,,pPP,,,,...PP", /* 17 */
    "PP.4iiiiioi6.......==...,,,,,pp,,,,,..PP", /* 18 */
    "PP.4iiiiiii6.......==...,,,,,,,,,,,,,.PP", /* 19 */
    "PP.122222223.......==.........,,,.....PP", /* 20 */
    "PP.,,,,,,..........==.................PP", /* 21 */
    "PP..,,,,,,.........==.................PP", /* 22 */
    "PP..,,,,~~~~~~~~~..==.............~...PP", /* 23 */
    "PP...~~~~~~~~~~~~~~~~~~........~~~~...PP", /* 24 */
    "PP~~~~~~.........~~~~~~~~~~~~~~~~~....PP", /* 25 */
    "PP~~~..............===.~~~~~~~~.......PP", /* 26 */
    "PP.................PP==========.......PP", /* 27 */
    "PP.................pp===========......PP", /* 28 */
    "PP.=======.........====......====.....PP", /* 29 */
    "PP.......====..=========......===.....PP", /* 30 */
    "PP..........==============...====.....PP", /* 31 */
    "PP...,,.....=====.....=====.====......PP", /* 32 */
    "PP..,,,,...===..........=======.......PP", /* 33 */
    "PP..,,,,,..===...........=====.....PPPPP", /* 34 */
    "PP..,,,,,,.==...P..........,,,,....PPPPP", /* 35 */
    "PP.,,,,,,..==..PPP.......,,,,,,....PPPPP", /* 36 */
    "PP,,,,,,,,,==.pPPP.......,,,,,,,,PPPPPPP", /* 37 */
    "PP.,PPPPPP,==..PPPPP......,,,,,,PPPPPPPP", /* 38 */
    "PPPPPPPPPp.==..PPPPp......,,,,,,PPPPPPPP", /* 39 */
    "PPPPPPPPP..==..PpPp......,,,,,,,pPPPPPPP", /* 40 */
    "PPPPPPPPPP.==PPP.P.......,,,,....PPPPPPP", /* 41 */
    "PPPPPPPPPPP==PPPPPPPPPPPPPPPPPPPPPPPPPPP", /* 42 */
    "ppppppppppp==ppppppppppppppppppppppppppp", /* 43 */
};

static const char *const FROSTPINE_ELEV[] = {
    "1111111111111111111111111111111111111111", /*  0 */
    "1111111111111111111111111111111111111111", /*  1 */
    "1111111111111111111111111111111111111111", /*  2 */
    "1111111111111111111111111111111111111111", /*  3 */
    "1111111111111111111111111111111111111111", /*  4 */
    "1111111111111111111111111111111111111111", /*  5 */
    "1111111111111111111111111111111111111111", /*  6 */
    "1111111111111111111111111111111111111111", /*  7 */
    "1111111111111111111111111111111111111111", /*  8 */
    "1111111111111111111111111111111111111111", /*  9 */
    "000000000____000000^^000______0000000000", /* 10 */
    "0000000000000000000000000000000000000000", /* 11 */
    "0000000000000000000000000000000000000000", /* 12 */
    "0000000000000000000000000000000000000000", /* 13 */
    "0000000000000000000000000000000000000000", /* 14 */
    "0000000000000000000000000000000000000000", /* 15 */
    "0000000000000000000000000000000000000000", /* 16 */
    "0000000000000000000000000000000000000000", /* 17 */
    "0000000000000000000000000000000000000000", /* 18 */
    "0000000000000000000000000000000000000000", /* 19 */
    "0000000000000000000000000000000000000000", /* 20 */
    "0000000000000000000000000000000000000000", /* 21 */
    "0000000000000000000000000000000000000000", /* 22 */
    "0000000000000000000000000000000000000000", /* 23 */
    "0000000000000000000000000000000000000000", /* 24 */
    "0000000000000000000000000000000000000000", /* 25 */
    "0000000000000000000000000000000000000000", /* 26 */
    "0000000000000000000000000000000000000000", /* 27 */
    "0000000000000000000000000000000000000000", /* 28 */
    "0000000000000000000000000000000000000000", /* 29 */
    "0000000000000000000000000000000000000000", /* 30 */
    "0000000000000000000000000000000000000000", /* 31 */
    "0000000000000000000000000000000000000000", /* 32 */
    "0000000000000000000000000000000000000000", /* 33 */
    "0000000000000000000000000000000000000000", /* 34 */
    "0000000000000000000000000000000000000000", /* 35 */
    "0000000000000000000000000000000000000000", /* 36 */
    "0000000000000000000000000000000000000000", /* 37 */
    "0000000000000000000000000000000000000000", /* 38 */
    "0000000000000000000000000000000000000000", /* 39 */
    "0000000000000000000000000000000000000000", /* 40 */
    "0000000000000000000000000000000000000000", /* 41 */
    "0000000000000000000000000000000000000000", /* 42 */
    "0000000000000000000000000000000000000000", /* 43 */
};
static const DecorPlace FROSTPINE_DECOR[] = {
    DP(BRIDGE_V, 19, 24), DP(BRIDGE_V, 20, 24), DP(BRIDGE_V, 19, 25), DP(BRIDGE_V, 20, 25),
    DP(SIGNPOST, 13, 39), DP(SIGNPOST, 21, 3), DP(FROZEN_TREE, 23, 27), DP(FROZEN_TREE, 26, 27),
    DP(FROZEN_TREE, 2, 11), DP(FROZEN_TREE, 36, 12), DP(FROZEN_TREE, 22, 14), DP(FROZEN_TREE, 8, 28),
    DP(FROZEN_TREE, 33, 35), DP(STONE_LANTERN, 18, 9), DP(STONE_LANTERN, 21, 9), DP(STONE_LANTERN, 18, 23),
    DP(STONE_LANTERN, 21, 23), DP(LANTERN_POST, 10, 38), DP(LANTERN_POST, 21, 29), DP(LANTERN_POST, 18, 4),
    DP(SKI_RACK, 18, 28), DP(SLED, 17, 28), DP(SNOWMAN, 15, 28), DP(CAMPFIRE, 30, 29),
    DP(BENCH, 28, 29), DP(WOODPILE, 32, 28), DP(LOG, 5, 30), DP(STUMP, 26, 29),
    DP(ICE_CRYSTAL, 13, 20), DP(ICE_CRYSTAL, 2, 21), DP(ICE_CRYSTAL, 26, 5), DP(ICE_CRYSTAL, 34, 21),
    DP(AURORA_STONE, 16, 4), DP(AURORA_STONE, 24, 4), DP(ROCK, 9, 27), DP(ROCK, 33, 27),
    DP(BOULDER, 24, 15), DP(PEBBLES, 18, 17), DP(PEBBLES, 13, 32),
};
static const MapObj FROSTPINE_OBJS[] = {
    OBJ(BERRY, 3, 28, 20), OBJ(BERRY, 36, 23, 21),
};

/* FROSTHOLLOW (44 x 40): a valley town on four levels (docs/ELEVATION.md).
 * CROWNSIDE (height 3) under Whitecrown: the road north (x 19-20) and its
 * staircase (19-20, 10-11), the RIME HALL, the Watch (a clearing behind the
 * pines; hidden gap 9-10,5). Its two-row cliff drops to the MARKET TERRACE
 * (1): Hearth, Shop, the octagonal ice-statue plaza, the Glimmer cave under
 * the east ridge, ledges into the Hollow (25-27,23) and the Steam Hollow
 * (35-36,22). THE HOLLOW (0), a gorge across the town: its lane runs UNDER
 * the Hollow Bridge (19-20, rows 23-25) that carries the road OVER it onto a
 * spur of the south terrace (18-21, rows 26-29), past
 * the skating rink to the bathhouse in the Steam Hollow under the three-row
 * east cliff; a hidden mouth in its north wall (11,24) leads through the
 * old ice cut to the sunken store in the market (10-12, 18-20). The SOUTH
 * TERRACE (1) with ledges (23-26,34) and side stairs (33,33) onto the
 * STARGAZER'S KNOLL (2); the low town (0) by the frozen lake: the Alder
 * house, the pond and the south road (x 19-20, stairs 19-20,35). */
static const char *const FROSTHOLLOW_ROWS[] = {
    "PPPPPPPPPPRRPPPPPPP==PPPPPPPPRRRRRPPPPPPPPPP", /*  0 */
    "ppppppppppRRppppppp==ppppppppRRRRRpppppppppp", /*  1 */
    "PPPPPPPPPP..PP.....==.PP........PPRRRRRRRRRR", /*  2 */
    "pppppppppp..pp.PP..==.pp........ppRRRRRRRRRR", /*  3 */
    "PPP.....PP.....pp..==.PP...........RRRRRRRRR", /*  4 */
    "ppp.,,,.pp==.......==.pp........,,.RRRRRRRRR", /*  5 */
    "PPP.,,,.PP....,,,,.==...........,,....RRRRRR", /*  6 */
    "ppp.....pp....,,,,.==========.........RRRRRR", /*  7 */
    "PPP................==.............RRPPPPPPPP", /*  8 */
    "ppp...............................RRpppppppp", /*  9 */
    "PPP.................................PPPPPPPP", /* 10 */
    "ppp................==.....,,,,PPP...pppppppp", /* 11 */
    "...................==.........ppp.....PPPPPP", /* 12 */
    "...................==######...........pppppp", /* 13 */
    "PPP...=============##########.........PPPPPP", /* 14 */
    "ppp..........,,,,.############........pppppp", /* 15 */
    "PPP..........,,,,.############........PPPPPP", /* 16 */
    "pppPPP.......,,,,.############=======.pppppp", /* 17 */
    "PPPppp.......,,,,..##########...............", /* 18 */
    "ppp..........,,,,..==######.......,,,,......", /* 19 */
    "PPPPPPPPP..........==........RRRRR,,,,......", /* 20 */
    "ppppppppp........PP==PPPP....PPPPP..........", /* 21 */
    ".................pp==pppp....ppppp..........", /* 22 */
    "...........................................p", /* 23 */
    "~~~~.....,,,,==========================..~~P", /* 24 */
    "~~~~~==================================..~~p", /* 25 */
    "~~~~~========,,,,..==.................=..~~P", /* 26 */
    "~~~~~........,,,,..==..78888889.......=..~~p", /* 27 */
    "~~~~~~~............==..12222223.......=..~~P", /* 28 */
    "~~~~~~~............==....................~~p", /* 29 */
    "~~~~~~~............==.....===..............R", /* 30 */
    "~~~~~~~........PP..==......===............PP", /* 31 */
    "~~~~~~~...=====pp..=============..,,,.....pp", /* 32 */
    "~~~~~~~.......=....==..,,,,...===.,,,.....PP", /* 33 */
    "~~~~~~~~788889=....==.........==..,,,.....pp", /* 34 */
    "~~~~~~~~4iiii6=....==.............,,,.....PP", /* 35 */
    "~~~~~~~~4iiii6=....==.............,=====..pp", /* 36 */
    "~~~~~~~~122223=======................RRRRRRR", /* 37 */
    "~~~~~~~~~PPPPPPPPPP==PPPPPPPPPPPPP..........", /* 38 */
    "~~~~~~~~~pppppppppp==ppppppppppppp..........", /* 39 */
};

/* heights (0-3), stairs (^ v < >) and ledges (_): docs/ELEVATION.md */
static const char *const FROSTHOLLOW_ICE_WALL[] = { "P", "p" };
static const MapPatch FROSTHOLLOW_LINK_PATCHES[] = {
    { .flag = FLAG_RIME_CREST, .invert = 1, .x = 42, .y = 18, .w = 1, .h = 2, .rows = FROSTHOLLOW_ICE_WALL },
};

static const char *const FROSTHOLLOW_ELEV[] = {
    "33333333333333333333333333333333333333333333", /*  0 */
    "33333333333333333333333333333333333333333333", /*  1 */
    "33333333333333333333333333333333333333333333", /*  2 */
    "33333333333333333333333333333333333333333333", /*  3 */
    "33333333333333333333333333333333333333333333", /*  4 */
    "33333333333333333333333333333333333333333333", /*  5 */
    "33333333333333333333333333333333333333333333", /*  6 */
    "33333333333333333333333333333333333333333333", /*  7 */
    "33311111111111133333333333333333333333333333", /*  8 */
    "3331111111111111111^^11111111111113333333333", /*  9 */
    "3331111111111111111^^11111111111113333333333", /* 10 */
    "33311111111111111111111111111111113333333333", /* 11 */
    "11111111111111111111111111111111111333333333", /* 12 */
    "11111111111111111111111111111111111111333333", /* 13 */
    "11111111111111111111111111111111111111333333", /* 14 */
    "11111111111111111111111111111111111111333333", /* 15 */
    "11111111111111111111111111111111111111333333", /* 16 */
    "11111111111111111111111111111111111111333333", /* 17 */
    "11111111110001111111111111111111111111333333", /* 18 */
    "11111111110001111111111111111111111111333333", /* 19 */
    "22222222210001111111111111111222221111000000", /* 20 */
    "22222222211011111221122221111222221111000000", /* 21 */
    "00000000011011111221122221111222220__0000000", /* 22 */
    "0000000000000000000000000___0000000000000000", /* 23 */
    "00000000000000000000000000000000000000000000", /* 24 */
    "00000000000000000000000000000000000000000000", /* 25 */
    "00000000000000000011110000000000000000000000", /* 26 */
    "00000000000000000011110000000000000000000000", /* 27 */
    "00000000000000000011110000000000000000000000", /* 28 */
    "00000000000000000011110000000000000000000000", /* 29 */
    "00000000000000011111111111v00000000000000000", /* 30 */
    "00000000000000011111111111111111113333333333", /* 31 */
    "00000000000000011111111111111111113333333333", /* 32 */
    "00000000000000011111111111111111>>3333333333", /* 33 */
    "00000000000000011111111111111111113333333333", /* 34 */
    "00000000000000000001100____11111113333333333", /* 35 */
    "0000000000000000000^^00000000011113333333333", /* 36 */
    "00000000000000000000000000000000003333333333", /* 37 */
    "00000000000000000000000000000000000000000000", /* 38 */
    "00000000000000000000000000000000000000000000", /* 39 */
};

static const ElevFeat FROSTHOLLOW_FEATS[] = {
    EF(BRIDGE_V, 19, 23, 2, 3),  /* the Hollow Bridge: the road over, the Hollow lane under */
    EF(TUNNEL, 11, 21, 1, 2),  /* the ice-cutters' old cut under the market, to the sunken store */
    EF(HIDDEN, 11, 23, 1, 1),  /* its mouth hides in the gorge wall */
    EF(HIDDEN, 8, 5, 2, 1),  /* a gap in the pines to the Watch */
};
static const Stamp FROSTHOLLOW_STAMPS[] = {
    STAMP(SN, HEARTH, 4, 10), STAMP(SN, SHOP, 10, 10), STAMP(SN, HALL, 25, 2), STAMP(SN, HOUSE, 8, 28),
    STAMP(SN, HOUSE, 37, 32), STAMP(SN, BATHS, 36, 24), STAMP(SN, CAVE, 35, 15),
};
static const DecorPlace FROSTHOLLOW_DECOR[] = {
    DP(SIGNPOST, 22, 37), DP(SIGNPOST, 32, 7), DP(SIGNPOST, 33, 16), DP(NOTICE_BOARD, 8, 15),
    DP(LANTERN_POST, 17, 13), DP(LANTERN_POST, 30, 13), DP(LANTERN_POST, 17, 18), DP(LANTERN_POST, 30, 18),
    DP(ICE_STATUE, 21, 14), DP(ICE_STATUE, 27, 14), DP(BENCH, 23, 17), DP(SNOWMAN, 7, 30),
    DP(STEAM, 41, 25), DP(STEAM, 42, 28), DP(STEAM, 39, 23), DP(SLED, 15, 36),
    DP(FROZEN_TREE, 17, 32), DP(FROZEN_TREE, 29, 33), DP(TELESCOPE, 35, 32), DP(BENCH, 4, 7),
    DP(ICE_CRYSTAL, 12, 24), DP(ICE_CRYSTAL, 32, 6), DP(ICE_CRYSTAL, 40, 30),
};
static const MapObj FROSTHOLLOW_OBJS[] = {
    OBJ(BERRY, 31, 35, 24),
};

/* WHITECROWN PEAK (32 x 40) */
static const char *const WHITECROWN_ROWS[] = {
    "PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP", /*  0 */
    "pppppppppppppppppppppppppppppppp", /*  1 */
    "PPRRRRRRRRRRRRRRRRRRRRRRRRRRRRPP", /*  2 */
    "ppRRRRRR..................RRRRpp", /*  3 */
    "PPRRRRRR..,,,.............RRRRPP", /*  4 */
    "ppRRRRRR..,,,.............RRRRpp", /*  5 */
    "PPRRRRRR..................RRRRPP", /*  6 */
    "ppCCCCCC.CCCCCCCCCCCCCCCCCCCCCpp", /*  7 */
    "PPcccccc.cccccccccccccccccccccPP", /*  8 */
    "ppRRRR...................RRRRRpp", /*  9 */
    "PPRRRRRRRRRRRRRRRRRRRRR==RRRRRPP", /* 10 */
    "ppCCCCCCCCCCCCCCCCCCCCC..CCCCCpp", /* 11 */
    "PPccccccccccccccccccccc..cccccPP", /* 12 */
    "PP.....................=......PP", /* 13 */
    "PP.....................==...,,PP", /* 14 */
    "PP...,,,,,,.....,......==..,,,PP", /* 15 */
    "PP,,,,,,,,,....,,,.....==..,,,PP", /* 16 */
    "PP,,,,,,,,..,,,,,,.....==.,,,,PP", /* 17 */
    "PP..,,,,,...,,,,,,,....==.,,,,PP", /* 18 */
    "PP..,,,,,...,,,,,,....===..,,PPP", /* 19 */
    "PP...,,,,......,,,..==.==.PPPPPP", /* 20 */
    "PP........==============..PPPPPP", /* 21 */
    "PP......==============....ppppPP", /* 22 */
    "PPCCCCCC==CCCCCCCCCCCCCCCCCCCCPP", /* 23 */
    "PPcccccc==ccccccccccccccccccccPP", /* 24 */
    "PP......==.........,,....PPP..PP", /* 25 */
    "PP......==.........,,,,,.PPPPPPP", /* 26 */
    "PP......==..........,,,,.PPPPPPP", /* 27 */
    "PPPPPPP.===.........,,,..PPPPPPP", /* 28 */
    "PPpPPPP.====........,,...PPPppPP", /* 29 */
    "PP.PPPp..=====.====......ppp..PP", /* 30 */
    "PP.PPP....====.=====....,,....PP", /* 31 */
    "PP.ppp....PPP....====..,,,,...pP", /* 32 */
    "PP..,,,...PPP.....===.,,,,,,,,.P", /* 33 */
    "PP..,,,,..PPPPPP...==..,,,,,,,.P", /* 34 */
    "PP,,,,,,,PPPPPPPP..==..,,,,,,..P", /* 35 */
    "PP,,,,,,,ppPPpppp..==.,,,,,,..PP", /* 36 */
    "PP.,,..,,..PP......==..,......PP", /* 37 */
    "PPPPPPPPPPPPPPPPPPP==..PPPPPPPPP", /* 38 */
    "ppppppppppppppppppp==ppppppppppp", /* 39 */
};
static const DecorPlace WHITECROWN_DECOR[] = {
    DP(WOLF_STATUE, 14, 3), DP(WOLF_STATUE, 20, 3), DP(AURORA_STONE, 11, 3), DP(AURORA_STONE, 23, 3),
    DP(SHRINE, 24, 3), DP(SIGNPOST, 21, 37), DP(SIGNPOST, 10, 29), DP(FROZEN_TREE, 5, 29),
    DP(FROZEN_TREE, 17, 15), DP(FROZEN_TREE, 27, 36), DP(STONE_LANTERN, 7, 22), DP(STONE_LANTERN, 10, 22),
    DP(STONE_LANTERN, 18, 37), DP(STONE_LANTERN, 21, 36), DP(ICE_CRYSTAL, 27, 18), DP(ICE_CRYSTAL, 16, 14),
    DP(ICE_CRYSTAL, 5, 22), DP(ICE_CRYSTAL, 12, 26), DP(AURORA_STONE, 7, 14), DP(AURORA_STONE, 17, 27),
    DP(CAMPFIRE, 12, 28), DP(LOG, 13, 28), DP(BENCH, 16, 31), DP(ROCK, 14, 26),
    DP(ROCK, 25, 20), DP(BOULDER, 4, 32), DP(PEBBLES, 10, 21), DP(PEBBLES, 22, 16),
};
static const MapObj WHITECROWN_OBJS[] = {
    OBJ(BOULDER, 18, 9, 0), OBJ(LEGEND, 17, 4, SP_HOARFANG), OBJ(BERRY, 28, 33, 22), OBJ(BERRY, 3, 17, 23),
};

/* SKY ISLE (36 x 30) */
/*
 * SKY ISLE (36 x 30) -- islands of rock and snow over the sea of clouds,
 * reached only by FLY (landing 17,21). Every island's cliff hangs over the
 * clouds (height 0): the LANDING (1) in the south, the WIND WALK (1) north
 * to the NORTH TERRACE (1), the SUMMIT (3) with the SKY ARCH and SKYLORN
 * (stairs 17-18,7-8). The West and East SPIRES (2) (stairs 10,12 and 25,12)
 * are joined by the STONE SPAN (16-19,14-15): walked east-west OVER the
 * Wind Walk, which runs north-south UNDER it. Ledges drop from the spires
 * onto the landing. A hidden gap in the crags at the West Spire's tip
 * (5,14) opens the EYRIE (satchel).
 */
static const char *const SKY_ISLE_ROWS[] = {
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /*  0 */
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /*  1 */
    "KKKKKKKKKKKKKKK......KKKKKKKKKKKKKKK", /*  2 */
    "KKKKKKKKKKKKKK,######,KKKKKKKKKKKKKK", /*  3 */
    "KKKKKKKKKKKKKR.######.RKKKKKKKKKKKKK", /*  4 */
    "KKKKKKKKKKKKK..######..KKKKKKKKKKKKK", /*  5 */
    "KKKKKKKKK......######......KKKKKKKKK", /*  6 */
    "KKKKKKKK.R.P.....==.....P...KKKKKKKK", /*  7 */
    "KKKKKKKK...p.....==.....p.R..KKKKKKK", /*  8 */
    "KKKKKKK.R.......####.........KKKKKKK", /*  9 */
    "KKKKKKKK........####........KKKKKKKK", /* 10 */
    "KKKKKKKKK.=.....####.....=.KKKKKKKKK", /* 11 */
    "KKKKKRR...=.....====.....=....KKKKKK", /* 12 */
    "KKKKRR..============.=..........KKKK", /* 13 */
    "K.,..R==========####===========..KKK", /* 14 */
    "K....R..........####===========..KKK", /* 15 */
    "KK.,.R..........====...........KKKKK", /* 16 */
    "KKKKKR..........====.........KKKKKKK", /* 17 */
    "KKKKKKKKKKKKKKKK====KKKKKKKKKKKKKKKK", /* 18 */
    "KKKKKKKKKKK......==......KKKKKKKKKKK", /* 19 */
    "KKKKKKKKKK..P..######..P..KKKKKKKKKK", /* 20 */
    "KKKKKKKKKK,,p..######..p,,.KKKKKKKKK", /* 21 */
    "KKKKKKKKKKK....######.....KKKKKKKKKK", /* 22 */
    "KKKKKKKKKKKK.............KKKKKKKKKKK", /* 23 */
    "KKKKKKKKKKKKKK........KKKKKKKKKKKKKK", /* 24 */
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /* 25 */
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /* 26 */
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /* 27 */
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /* 28 */
    "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK", /* 29 */
};

/* heights (0-3), stairs (^ v < >) and ledges (_): docs/ELEVATION.md */
static const char *const SKY_ISLE_ELEV[] = {
    "000000000000000000000000000000000000", /*  0 */
    "000000000000000000000000000000000000", /*  1 */
    "000000000000000333333000000000000000", /*  2 */
    "000000000000003333333300000000000000", /*  3 */
    "000000000000033333333330000000000000", /*  4 */
    "000000000000033333333330000000000000", /*  5 */
    "000000000111133333333331111000000000", /*  6 */
    "00000000111111111^^11111111100000000", /*  7 */
    "00000000111111111^^11111111110000000", /*  8 */
    "000000011111111111111111111110000000", /*  9 */
    "000000001111111111111111111100000000", /* 10 */
    "000000000111111111111111111000000000", /* 11 */
    "0000022222v22222111122222v2222000000", /* 12 */
    "000022222222222211112222222222220000", /* 13 */
    "022222222222222211112222222222222000", /* 14 */
    "022222222222222211112222222222222000", /* 15 */
    "002222222222222211112222222222200000", /* 16 */
    "000002222222222211112222222220000000", /* 17 */
    "000000000000__00111100__000000000000", /* 18 */
    "000000000001111111111111100000000000", /* 19 */
    "000000000011111111111111110000000000", /* 20 */
    "000000000011111111111111111000000000", /* 21 */
    "000000000001111111111111110000000000", /* 22 */
    "000000000000111111111111100000000000", /* 23 */
    "000000000000001111111100000000000000", /* 24 */
    "000000000000000000000000000000000000", /* 25 */
    "000000000000000000000000000000000000", /* 26 */
    "000000000000000000000000000000000000", /* 27 */
    "000000000000000000000000000000000000", /* 28 */
    "000000000000000000000000000000000000", /* 29 */
};

static const ElevFeat SKY_ISLE_FEATS[] = {
    EF(BRIDGE_H, 16, 14, 4, 2),  /* the Stone Span: over between the spires, the Wind Walk under */
    EF(HIDDEN, 5, 14, 1, 1),     /* through the crags to the Eyrie */
};
static const DecorPlace SKY_ISLE_DECOR[] = {
    DP(SKY_ARCH, 16, 2), DP(AURORA_STONE, 14, 4), DP(AURORA_STONE, 21, 4), DP(ICE_CRYSTAL, 9, 8),
    DP(ICE_CRYSTAL, 27, 16), DP(ICE_CRYSTAL, 13, 22), DP(ICE_CRYSTAL, 2, 16), DP(AURORA_STONE, 1, 14),
    DP(WOLF_STATUE, 14, 6), DP(WOLF_STATUE, 21, 6), DP(RIME_PILLAR, 15, 9), DP(RIME_PILLAR, 20, 9),
    DP(RIME_PILLAR, 14, 19), DP(RIME_PILLAR, 21, 19), DP(STONE_LANTERN, 16, 12), DP(STONE_LANTERN, 19, 12),
    DP(STONE_LANTERN, 15, 22), DP(STONE_LANTERN, 20, 22), DP(ICE_STATUE, 12, 10), DP(ICE_STATUE, 23, 10),
    DP(ICE_CRYSTAL, 25, 8), DP(ICE_CRYSTAL, 22, 22), DP(AURORA_STONE, 31, 13), DP(PEBBLES, 16, 16),
    DP(PEBBLES, 19, 16),
};
static const MapObj SKY_ISLE_OBJS[] = {
    OBJ(LEGEND, 17, 4, SP_SKYLORN),
};


/* RIME HALL (19 x 27): two rinks of ice. The lower one is a plain slide
 * maze; the upper one needs its pumice boulder pushed into place as a
 * stopper (test_puzzles prints the solution length). */
static const char *const RIME_HALL_ROWS[] = {
    "WWWWWWWWWWWWWWWWWWW", /*  0 */
    "wwwwwwwwwwwwwwwwwww", /*  1 */
    "FFFFFFFFFFFFFFFFFFF", /*  2 */
    "FFFFFFFFFFFFFFFFFFF", /*  3: the dais */
    "oooooooooFooooooooo", /*  4: the one way up */
    "ooiiiiiiiiiiiiiiioo", /*  5: the upper rink: the pumice sits at 16,7 */
    "oiiiiiiiiiiooiiiiio", /*  6 */
    "oiiiiiiiiiiiiiiiiio", /*  7 */
    "oiiiiiioiiiiioioiio", /*  8 */
    "oiiiiiiiiiiiioiiiio", /*  9 */
    "oiiiiiioiiioiiiiiio", /* 10 */
    "oiiiiiiiiiiiiioiiio", /* 11 */
    "ooFoooooooooooooFoo", /* 12: two ways down */
    "FFFFFFFFFFFFFFFFFFF", /* 13: the landing */
    "FFFFFFFFFFFFFFFFFFF", /* 14 */
    "oooooooooooooooFooo", /* 15: the one way on */
    "oioiiiiiiioioiiiioo", /* 16: the lower rink */
    "oiiiooiiiiiiiiiiiio", /* 17 */
    "oiiiiioiiiiiiiiiiio", /* 18 */
    "oiiiiiiiiiiiiiiioio", /* 19 */
    "oiiiiiiiiiioiiiiiio", /* 20 */
    "oiiiiiiiiiiiiiiiiio", /* 21 */
    "oiiiioiiiioiioiiiio", /* 22 */
    "oooooooooFooooooooo", /* 23: the way in */
    "FFFFFFFFFFFFFFFFFFF", /* 24: the entrance floor */
    "FFFFFFFFFFFFFFFFFFF", /* 25 */
    "FFFFFFFFFDFFFFFFFFF", /* 26 */
};
static const DecorPlace RIME_HALL_DECOR[] = {
    DP(FROST_BANNER, 4, 0), DP(FROST_BANNER, 14, 0), DP(RIME_PILLAR, 1, 2), DP(RIME_PILLAR, 6, 2),
    DP(RIME_PILLAR, 12, 2), DP(RIME_PILLAR, 17, 2), DP(ICE_STATUE, 0, 24), DP(ICE_STATUE, 18, 24),
    DP(RIME_PILLAR, 4, 25), DP(RIME_PILLAR, 14, 25),
};
static const MapObj RIME_HALL_OBJS[] = {
    OBJ(BOULDER, 16, 7, 1),   /* pumice */
};

/* HOT SPRING (13 x 10) */
static const char *const HOT_SPRING_ROWS[] = {
    "WWWWWWWWWWWWW", /*  0 */
    "wwwwwwwwwwwww", /*  1 */
    "#############", /*  2 */
    "#############", /*  3 */
    "#############", /*  4 */
    "#############", /*  5 */
    "#############", /*  6 */
    "#############", /*  7 */
    "#############", /*  8 */
    "######D######", /*  9 */
};
static const DecorPlace HOT_SPRING_DECOR[] = {
    DP(HOT_SPRING, 4, 2), DP(STEAM, 5, 2), DP(STEAM, 7, 3), DP(WASH_BUCKET, 1, 6),
    DP(WASH_BUCKET, 2, 6), DP(BENCH, 9, 7), DP(BARREL, 11, 2), DP(SKI_RACK, 0, 2),
};

/* GLIMMER CAVERNS (40 x 30) */
static const char *const GLIMMER_1_ROWS[] = {
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  0 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  1 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  2 */
    "XXXXXccQccccQccXXXXXXXXXcccQcccccQccXXXX", /*  3 */
    "XXXXX.........*XXXXXXXXX............XXXX", /*  4 */
    "XXXXX.,,,,,,,..XXXXXXXXX..,,,,,,,,..XXXX", /*  5 */
    "XXXXX.,,,,,,,..XXXXXXXXX..,,,,,,,,..XXXX", /*  6 */
    "XXXXX.,,,,,,,..XXXXXXXXX............XXXX", /*  7 */
    "XXXXX..........XXXXXXXXX............XXXX", /*  8 */
    "XXXXX[LLLLLLL].XXXXXXXXX*...........XXXX", /*  9 */
    "XXXXX..........XXXXXXXXXXXXX~~~XXXXXXXXX", /* 10 */
    "XXXXX..........XXXXXXXXXXXXX~~~XXXXXXXXX", /* 11 */
    "XXXXXXXX...XXXXXXXXXXXXXXXXX~~~XXXXXXXXX", /* 12 */
    "XXXccQcc...cccccccccccQccccc~~~cccQccXXX", /* 13 */
    "XXX.................................*XXX", /* 14 */
    "XXX.,,,,,,.....,,,,,......~~~~~~~~~..XXX", /* 15 */
    "XXX.,,,,,,.....,,,,,......~~~~~~~~~..XXX", /* 16 */
    "XXX.,,,,,,.==========.....~~~~~~~~~..XXX", /* 17 */
    "XXX.,,,,,,.==========.....~~~~~~~~~..XXX", /* 18 */
    "XXX.,,,,,,................~~~~~~~~~..XXX", /* 19 */
    "XXX*.................................XXX", /* 20 */
    "XXXXXXXXXXXXXXXX...==..*XXXXXXXXXXXXXXXX", /* 21 */
    "XXXXXXXXXXXXXXXX...==...XXXXXXXXXXXXXXXX", /* 22 */
    "XXXXXXXXXXXXXXXX...==...XXXXXXXXXXXXXXXX", /* 23 */
    "XXXXXXXXXXXXXXXX...==...XXXXXXXXXXXXXXXX", /* 24 */
    "XXXXXXXXXXXXXXXX...==...XXXXXXXXXXXXXXXX", /* 25 */
    "XXXXXXXXXXXXXXXX...==...XXXXXXXXXXXXXXXX", /* 26 */
    "XXXXXXXXXXXXXXXX...==...XXXXXXXXXXXXXXXX", /* 27 */
    "XXXXXXXXXXXXXXXX*..==...XXXXXXXXXXXXXXXX", /* 28 */
    "XXXXXXXXXXXXXXXXXXXDDXXXXXXXXXXXXXXXXXXX", /* 29 */
};
static const Stamp GLIMMER_1_STAMPS[] = {
    STAMP(CV, STAIRS_DOWN, 9, 4),
};
static const DecorPlace GLIMMER_1_DECOR[] = {
    DP(CAVE_CRYSTAL, 17, 22), DP(AMETHYST, 22, 25), DP(STALAGMITE, 16, 24), DP(STALAGMITE, 11, 19),
    DP(GLOWCAP, 23, 27), DP(GLOWCAP, 3, 14), DP(MINE_CART, 35, 5), DP(ORE_ROCKS, 24, 4),
    DP(CRYSTAL_PILLAR, 13, 10), DP(BRIDGE_V, 29, 10), DP(BRIDGE_V, 29, 11), DP(BRIDGE_V, 29, 12),
    DP(BRIDGE_V, 29, 13), DP(SIGNPOST, 21, 21), DP(CRATE, 34, 8),
};

/* GLIMMER DEPTHS (36 x 28) */
static const char *const GLIMMER_2_ROWS[] = {
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  0 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  1 */
    "XXXccQccccQccXXXXXXXXXXXXXXXXXXXXXXX", /*  2 */
    "XXX.........*XXXXXXXXXXXXXccQccccXXX", /*  3 */
    "XXX..........ccQccccQccXXX.......XXX", /*  4 */
    "XXX....................XXX.......XXX", /*  5 */
    "XXX...........,,,,,,,,.XXX.......XXX", /*  6 */
    "XXX...........,,,,,,,,...........XXX", /*  7 */
    "XXX...........,,,,,,,,...........XXX", /*  8 */
    "XXX....................XXX.......XXX", /*  9 */
    "XXXX....*XXXX..........XXX.,,,,,.XXX", /* 10 */
    "XXXX.....XXXX..........XXX.,,,,,.XXX", /* 11 */
    "XXXX.....XXXX*.........XXX.,,,,,.XXX", /* 12 */
    "XXXX.....XXXXXXXXXXXXXXXXX.,,,,,.XXX", /* 13 */
    "XXXX.....XXXXXXXXXXXXXXXXX[LLLLL]XXX", /* 14 */
    "XXXX.....XXXXXXXXXXXXXXXXX.......XXX", /* 15 */
    "XXXX.....XXXXXXXXXXXXXXXXX.......XXX", /* 16 */
    "XXXX.....XXXXXXXXXXXXXXXXX.......XXX", /* 17 */
    "XXXX...........................XXXXX", /* 18 */
    "XXXX...............~~~~~~......XXXXX", /* 19 */
    "XXXX......,,,,,,,,.~~~~~~......XXXXX", /* 20 */
    "XXXX......,,,,,,,,.~~~~~~......XXXXX", /* 21 */
    "XXXX......,,,,,,,,.............XXXXX", /* 22 */
    "XXXXXXXXX.....................*XXXXX", /* 23 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /* 24 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /* 25 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /* 26 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", /* 27 */
};
static const Stamp GLIMMER_2_STAMPS[] = {
    STAMP(CV, STAIRS_UP, 7, 2), STAMP(CV, CRACK, 30, 3),
};
static const DecorPlace GLIMMER_2_DECOR[] = {
    DP(CAVE_CRYSTAL, 22, 5), DP(AMETHYST, 26, 5), DP(AMETHYST, 9, 23), DP(STALAGMITE, 4, 14),
    DP(STALAGMITE, 25, 22), DP(GLOWCAP, 7, 21), DP(GLOWCAP, 32, 7), DP(ORE_ROCKS, 13, 9),
    DP(CRYSTAL_PILLAR, 3, 7), DP(CRYSTAL_PILLAR, 32, 15),
};

/* STARFALL GROTTO (24 x 20) */
static const char *const STARFALL_ROWS[] = {
    "XXXXXXXXXXXXXXXXXXXXXXXX", /*  0 */
    "XXXXXXXXXXXXXXXXXXXXXXXX", /*  1 */
    "XXXccQcccccQccccccQccXXX", /*  2 */
    "XXX*................*XXX", /*  3 */
    "XXX..................XXX", /*  4 */
    "XXX..................XXX", /*  5 */
    "XX....................XX", /*  6 */
    "XX....................XX", /*  7 */
    "XX....................XX", /*  8 */
    "XX....788888888889....XX", /*  9 */
    "XX....455555555556....XX", /* 10 */
    "XX....455555555556....XX", /* 11 */
    "XX....455555555556....XX", /* 12 */
    "XX....455555555556....XX", /* 13 */
    "XX....122222222223....XX", /* 14 */
    "XXX..................XXX", /* 15 */
    "XXX..................XXX", /* 16 */
    "XXX*................*XXX", /* 17 */
    "XXXXXXXXXXX..XXXXXXXXXXX", /* 18 */
    "XXXXXXXXXXXDDXXXXXXXXXXX", /* 19 */
};
static const DecorPlace STARFALL_DECOR[] = {
    DP(MOTH_DAIS, 11, 4), DP(MOONBEAM, 9, 3), DP(MOONBEAM, 14, 3), DP(MOONBEAM, 11, 12),
    DP(CRYSTAL_PILLAR, 5, 5), DP(CRYSTAL_PILLAR, 18, 5), DP(CAVE_CRYSTAL, 4, 15),
    DP(CAVE_CRYSTAL, 19, 15), DP(GLOWCAP, 8, 16), DP(GLOWCAP, 16, 7),
};
static const MapObj STARFALL_OBJS[] = {
    OBJ(LEGEND, 11, 6, SP_SELENOTH),
};

/* FROST HEARTH HALL (11 x 9) */
static const char *const FROST_HEARTH_ROWS[] = {
    "WWnWWkWWnWW", /*  0 */
    "wwwwwwwwwww", /*  1 */
    ":::::::::::", /*  2 */
    ":::<===>:::", /*  3 */
    ":::::::::::", /*  4 */
    ":::::::::::", /*  5 */
    ":::::::::::", /*  6 */
    ":::::::::::", /*  7 */
    ":::::D:::::", /*  8 */
};
static const Stamp FROST_HEARTH_STAMPS[] = {
    STAMP(I, RUG, 4, 6),
};
static const DecorPlace FROST_HEARTH_DECOR[] = {
    DP(LANTERN_RACK, 3, 1), DP(HEAL_MACHINE, 6, 1), DP(PC, 10, 1), DP(PENNANT, 1, 0),
    DP(CALENDAR, 9, 0), DP(FIREPLACE, 0, 1), DP(TABLE_ROUND, 8, 5), DP(CHAIR, 8, 4),
    DP(KIN_BASKET, 0, 6), DP(SMALL_PLANT, 10, 7), DP(COAT_RACK, 10, 5),
};

/* FROST SHOP (11 x 9) */
static const char *const FROST_SHOP_ROWS[] = {
    "WWnWWkWWnWW", /*  0 */
    "wwwwwwwwwww", /*  1 */
    ":::::::::::", /*  2 */
    "<==>:::::::", /*  3 */
    ":::::::::::", /*  4 */
    ":::::::::::", /*  5 */
    ":::::::::::", /*  6 */
    ":::::::::::", /*  7 */
    ":::::D:::::", /*  8 */
};
static const DecorPlace FROST_SHOP_DECOR[] = {
    DP(BARREL_IN, 0, 2), DP(SACKS_IN, 3, 2), DP(PENNANT, 1, 0), DP(SHOP_SHELF, 5, 1),
    DP(SHOP_SHELF, 7, 1), DP(LANTERN_RACK, 9, 1), DP(ICEBOX, 10, 5), DP(BARREL_IN, 9, 6),
    DP(SMALL_RUG, 5, 7), DP(SMALL_PLANT, 0, 7),
};

/* THE ALDER HOUSE (11 x 9) */
static const char *const FROST_HOUSE_ROWS[] = {
    "WWnWWkWWnWW", /*  0 */
    "wwwwwwwwwww", /*  1 */
    "...........", /*  2 */
    "...........", /*  3 */
    "...........", /*  4 */
    "...........", /*  5 */
    "...........", /*  6 */
    "...........", /*  7 */
    ".....D.....", /*  8 */
};
static const Stamp FROST_HOUSE_STAMPS[] = {
    STAMP(I, RUG, 4, 5),
};
static const DecorPlace FROST_HOUSE_DECOR[] = {
    DP(FIREPLACE, 3, 1), DP(BOOKSHELF_SMALL, 0, 1), DP(DOUBLE_BED, 9, 2), DP(WARDROBE, 7, 1),
    DP(TABLE, 1, 4), DP(CHAIR_SIDE, 0, 4), DP(CHAIR_UP, 1, 6), DP(KIN_BASKET, 10, 5),
    DP(TOY_BOX, 9, 7), DP(TEA_SET, 3, 5), DP(CALENDAR, 6, 0),
};

/* STARGAZER'S HOUSE (11 x 9) */
static const char *const STARGAZER_ROWS[] = {
    "WWnWWpWWnWW", /*  0 */
    "wwwwwwwwwww", /*  1 */
    "...........", /*  2 */
    "...........", /*  3 */
    "...........", /*  4 */
    "...........", /*  5 */
    "...........", /*  6 */
    "...........", /*  7 */
    ".....D.....", /*  8 */
};
static const DecorPlace STARGAZER_DECOR[] = {
    DP(BOOKSHELF, 0, 1), DP(TELESCOPE_IN, 4, 1), DP(GLOBE, 5, 2), DP(MAP_POSTER, 7, 0),
    DP(DESK, 7, 2), DP(CHAIR_UP, 7, 3), DP(BED, 10, 2), DP(CHALKBOARD, 2, 0),
    DP(BOOKSHELF_SMALL, 10, 5), DP(STOOL, 3, 5), DP(FLOOR_LAMP, 0, 5), DP(SMALL_PLANT, 0, 7),
};

/* ---------------- wild kin (docs/EXPANSION.md 4: SNOW, PEAK, CAVE) ---------------- */

static const WildSlot WILD_FROSTPINE[] = {
    { SP_FLURRABBIT, 22, 30, 34 }, { SP_TUXFLAKE, 18, 30, 34 }, { SP_YAKLING, 16, 30, 34 },
    { SP_RAMBLET, 14, 30, 34 }, { SP_FROSTOAT, 10, 30, 34 }, { SP_GLACIBLOB, 6, 30, 34 },
    { SP_MOONHARE, 8, 30, 34, WHEN_NIGHT }, { SP_PUFFOWL, 8, 30, 34, WHEN_DAY },
};
static const WildSlot WILD_WHITECROWN[] = {
    { SP_CRAGHORN, 18, 44, 50 }, { SP_GLACIYAK, 14, 44, 50 }, { SP_EMPERICE, 12, 44, 50 },
    { SP_RAMBLET, 14, 44, 50 }, { SP_FLURRABBIT, 14, 44, 50 },
    { SP_MOONHARE, 12, 44, 50, WHEN_NIGHT }, { SP_TENGALE, 3, 44, 50, WHEN_DAY },
    { SP_WENDIGAUNT, 2, 44, 50, WHEN_NIGHT },
};
static const WildSlot WILD_GLIMMER[] = {
    { SP_DIGGET, 22, 30, 34 }, { SP_SQUEAKLE, 22, 30, 34 }, { SP_QUARTZLING, 18, 30, 34 },
    { SP_BLINKET, 14, 30, 34 }, { SP_GOLEMIT, 10, 30, 34 }, { SP_LURELING, 6, 30, 34 },
};
static const WildSlot WILD_GLIMMER_DEEP[] = {
    { SP_QUARTZLING, 20, 32, 36 }, { SP_SQUEAKLE, 18, 32, 36 }, { SP_NOCTAVE, 12, 32, 36 },
    { SP_DIGGET, 14, 32, 36 }, { SP_QUARTZPEDE, 8, 32, 36 }, { SP_BLINKET, 10, 32, 36 },
    { SP_METEORB, 3, 32, 36, WHEN_NIGHT },
};
static const WildSlot WILD_GLIMMER_LAKE[] = {
    { SP_LURELING, 40, 24, 28 }, { SP_BUBBLIN, 30, 23, 27 }, { SP_TUXFLAKE, 20, 24, 27 },
    { SP_ABYSSLURE, 5, 28, 31, WHEN_NIGHT },
};

/* Act V: the rockfall, switchback trail, logging hamlet and lost-axe cave. */
static const char *const FOOTHILLS_ROWS[] = {
    "PPPPPPPPPPPPPPPPPPP==PPPPPPPPPPPPPPPPPPP", /*  0 */
    "PPPPPPPPppppppppppp==ppppppppppPPPPppPPP", /*  1 */
    "PPPPPPPP...........==..........PPPP..PPP", /*  2 */
    "PPPPPPPPP..........==.....,,,.PPPPPPPPPP", /*  3 */
    "PPPPPPPPPPP........==..yr,,,,,PPPPPPPPPP", /*  4 */
    "PPPPPPPPPPPgggg....==....,,,,,pPPPPPPPPP", /*  5 */
    "PPPPPPpppppgggg....==....,,,,,,PPPPPppPP", /*  6 */
    "PPppPp..gggggg.....==mm,,,,,,,,PPPPp..PP", /*  7 */
    "PP..p.gggggggggg.m===m==,,,,,,,pppp...PP", /*  8 */
    "PP...ggggggggggggm===mm====,,,,,,,,...PP", /*  9 */
    "PP....gggggggggggm==mmmmm.==..........PP", /* 10 */
    "PP.........gg..myr==mmmmmm.=..........PP", /* 11 */
    "PP.............mmm==mmmm...=..........PP", /* 12 */
    "PP................==.......=..........PP", /* 13 */
    "PP................==.......==.........PP", /* 14 */
    "PP................==.......=..........PP", /* 15 */
    "PP................==.......=..........PP", /* 16 */
    "PPPPPPPPP,,.......==.....ww=wwww......PP", /* 17 */
    "PPPPPPPPPP,,......==.....ww=wwww.ww...PP", /* 18 */
    "PPPPPPPPPp,,.....===......==wwwwwww...pP", /* 19 */
    "PPpPPPPPp,,,,,,,.===.ry..==wwwwww....TTP", /* 20 */
    "PP.PPPPP,,,,,,,,===ttt..==wwwwww.TT.TTTP", /* 21 */
    "PP.PPPPp,,,,,,,.=========...www..TTTTTTP", /* 22 */
    "PP.pppp,,,,,,,.==========.~~~~~~~TTTTTTP", /* 23 */
    "PP....,,,,,,..====TTtt===.~~~~~~.tTTTTTP", /* 24 */
    "PP.....,,....====.tt...===.~~~~~..ttTTtP", /* 25 */
    "PP...........===y........=...~~.....TTPP", /* 26 */
    "PP......................==..........tTPP", /* 27 */
    "PP...........==.........==...........tPP", /* 28 */
    "PP...........==.........==............PP", /* 29 */
    "PP...........==.........==............PP", /* 30 */
    "PP...........==.........===...........PP", /* 31 */
    "PP..TTTTT....==.........===...........PP", /* 32 */
    "Pp.TTTTTt....==..........==...........PP", /* 33 */
    "PTTTTTTT.....==..........===..........PP", /* 34 */
    "PTTTTTTTT....==..........======..==...PP", /* 35 */
    "PtttTTTTt..,,===..........=========...PP", /* 36 */
    "PP..tttt.,,,,===........ggggg======...PP", /* 37 */
    "PP..,,,,,.....==....yr..ggggggggg.....PP", /* 38 */
    "PP.,,,,,,,,,,.==..........ggggggg.....PP", /* 39 */
    "PP.,,,,,,,,,,..==......TTTTggggggg....PP", /* 40 */
    "PP..,,,,,,,,,.===.mmm..tTTTTT.ggg.....PP", /* 41 */
    "PP....,,,,,,..===mmmm...TTTTTTT.......PP", /* 42 */
    "PP....,,,,,...==mmmmmm.TTTTTTTt..PPP..PP", /* 43 */
    "PP.....,,,...===mmmmmm.ttttttt..PPPP..PP", /* 44 */
    "PP.PP..,,,..====mmmmmm..~~~....PPPPPP.PP", /* 45 */
    "PP.PPP......===myrmmm~~~~~~~..PPPPPPP.PP", /* 46 */
    "PP.PPPP.....===.....~~~~~~~~..pPPPPPPPPP", /* 47 */
    "PPPPPPP.....==.......~~~~~~....PPPPPPPPP", /* 48 */
    "PPPPPPP.....==..........~~~...PPPPPPPPPP", /* 49 */
    "PPPPPPPP....==...............PPPPPPPPPPP", /* 50 */
    "PPPPPPPP...CC===.............PPPPPPPPPPP", /* 51 */
    "PPppppPP...==C==.............PPPppppppPP", /* 52 */
    "pp....pp...C====.............ppp......pp", /* 53 */
    "CCCCCCCCCCC===CCCCCCCCCCCCCCCCCCCCCCCCCC", /* 54 */
    "CCCCCCCCCCC==CCCCCCCCCCCCCCCCCCCCCCCCCCC", /* 55 */
    "CCCCCCCCCCC==C..CCCCCCCCCCCCCCCCCCCCCCCC", /* 56 */
    "CCCCCCCCCCCC=...CCCCCCCCCCCCCCCCCCCCCCCC", /* 57 */
    "CCCCCCCCCCCC=...CCCCCCCCCCCCCCCCCCCCCCCC", /* 58 */
    "CCCCCCCCCCC==CCCCCCCCCCCCCCCCCCCCCCCCCCC", /* 59 */
};

static const char *const FOOTHILLS_ELEV[] = {
    "2222222222222222222222222222222222222222", /*  0 */
    "2222222222222222222222222222222222222222", /*  1 */
    "2222222222222222222222222222222222222222", /*  2 */
    "2222222222222222222222222222222222222222", /*  3 */
    "2222222222222222222222222222222222222222", /*  4 */
    "2222222222222222222222222222222222222222", /*  5 */
    "2222222222222222222222222222222222222222", /*  6 */
    "2222222222222222222222222222222222222222", /*  7 */
    "2222222222222222222222222222222222222222", /*  8 */
    "2222222222222222222222222222222222222222", /*  9 */
    "2222222222222222222222222222222222222222", /* 10 */
    "2222222222222222222222222222222222222222", /* 11 */
    "2222222222222222222222222222222222222222", /* 12 */
    "2222222222222222222222222222222222222222", /* 13 */
    "11111111____111111^^11___11^^11___111111", /* 14 */
    "1111111111111111111111111111111111111111", /* 15 */
    "1111111111111111111111111111111111111111", /* 16 */
    "1111111111111111111111111111111111111111", /* 17 */
    "1111111111111111111111111111111111111111", /* 18 */
    "1111111111111111111111111111111111111111", /* 19 */
    "1111111111111111111111111111111111111111", /* 20 */
    "1111111111111111111111111111111111111111", /* 21 */
    "1111111111111111111111111111111111111111", /* 22 */
    "1111111111111111111111111111111111111111", /* 23 */
    "1111111111111111111111111111111111111111", /* 24 */
    "1111111111111111111111111111111111111111", /* 25 */
    "1111111111111111111111111111111111111111", /* 26 */
    "1111111111111111111111111111111111111111", /* 27 */
    "1111111111111111111111111111111111111111", /* 28 */
    "1111111111111111111111111111111111111111", /* 29 */
    "000000____000^^000___000^^000___00000000", /* 30 */
    "0000000000000000000000000000000000000000", /* 31 */
    "0000000000000000000000000000000000000000", /* 32 */
    "0000000000000000000000000000000000000000", /* 33 */
    "0000000000000000000000000000000000000000", /* 34 */
    "0000000000000000000000000000000000000000", /* 35 */
    "0000000000000000000000000000000000000000", /* 36 */
    "0000000000000000000000000000000000000000", /* 37 */
    "0000000000000000000000000000000000000000", /* 38 */
    "0000000000000000000000000000000000000000", /* 39 */
    "0000000000000000000000000000000000000000", /* 40 */
    "0000000000000000000000000000000000000000", /* 41 */
    "0000000000000000000000000000000000000000", /* 42 */
    "0000000000000000000000000000000000000000", /* 43 */
    "0000000000000000000000000000000000000000", /* 44 */
    "0000000000000000000000000000000000000000", /* 45 */
    "0000000000000000000000000000000000000000", /* 46 */
    "0000000000000000000000000000000000000000", /* 47 */
    "0000000000000000000000000000000000000000", /* 48 */
    "0000000000000000000000000000000000000000", /* 49 */
    "0000000000000000000000000000000000000000", /* 50 */
    "0000000000000000000000000000000000000000", /* 51 */
    "0000000000000000000000000000000000000000", /* 52 */
    "0000000000000000000000000000000000000000", /* 53 */
    "0000000000000000000000000000000000000000", /* 54 */
    "0000000000000000000000000000000000000000", /* 55 */
    "0000000000000000000000000000000000000000", /* 56 */
    "0000000000000000000000000000000000000000", /* 57 */
    "0000000000000000000000000000000000000000", /* 58 */
    "0000000000000000000000000000000000000000", /* 59 */
};
static const char *const TIMBERLINE_ROWS[] = {
    "PPPPPPPPPPP==PPPPPPPPPPPPPPPPPPPPPPPPPPP", /*  0 */
    "PPPPPPppppp==pppppppPPPPppppppppPppPPpPP", /*  1 */
    "PPPPPP.....==.......PPPP........P..PP.PP", /*  2 */
    "PPPPPPP....==......PPPPPPPPPP.PPPPPPPPPP", /*  3 */
    "PPPPPPPPP..===.....pPPPPPPPPP.ppPPPPPPPP", /*  4 */
    "PPPPPPPPPP.===~~~~~~PPPPPPPPp...pPPPPPPP", /*  5 */
    "PPPPPppppp..==~~~~~.PPPPPppp.....PPPPPPP", /*  6 */
    "PPppp.......===~~~~.PPPpp........pppppPP", /*  7 */
    "PP..........====~~..ppp...............PP", /*  8 */
    "PP...........=====....................PP", /*  9 */
    "PP............=====...................PP", /* 10 */
    "PP..............====..................PP", /* 11 */
    "PP...............===..................PP", /* 12 */
    "PP................===.................PP", /* 13 */
    "PP.....#========================......PP", /* 14 */
    "PP.....#========================......PP", /* 15 */
    "PP.......==........==........==.......PP", /* 16 */
    "PP.......==......##==##......==.......PP", /* 17 */
    "PP.,,,,..===.....##==##......==....PPPPP", /* 18 */
    "PP.,,,,,.===.....##==##.....===...PPPPPP", /* 19 */
    "PP.,,PP...==.....##==##....====.,,PPPPPP", /* 20 */
    "PPP.PPP...==.......===========..,,PPPPPP", /* 21 */
    "PPPPPPP...===......==========.,,,,PPpPPP", /* 22 */
    "PPPPPPPP..===......==.........,,,,pp,pPP", /* 23 */
    "PPPPPPPp...==......==............,,...PP", /* 24 */
    "PPppPPp....==......==.................PP", /* 25 */
    "PP..PP.....==......==============.....PP", /* 26 */
    "PP..pP.....==......==.................PP", /* 27 */
    "PP...p.............==...7888889.......PP", /* 28 */
    "PP..............=====...4iiiii6..PPP..PP", /* 29 */
    "PP...........========...4iioii6.PPPPP.PP", /* 30 */
    "PP...PPPPP.=======.==...4iiiii6.PPPPPPPP", /* 31 */
    "PP..PPPPPPp........==...1222223PPPPPPPPP", /* 32 */
    "PPPPPPPPPP.........==........PPPPPPPPPPP", /* 33 */
    "PPPPPPPPPPPPPPPPPPP==PPPPPPPPPPPPPPPPPPP", /* 34 */
    "ppppppppppppppppppp==ppppppppppppppppppp", /* 35 */
};

static const char *const TIMBERLINE_ELEV[] = {
    "1111111111111111111111111111111111111111", /*  0 */
    "1111111111111111111111111111111111111111", /*  1 */
    "1111111111111111111111111111111111111111", /*  2 */
    "1111111111111111111111111111111111111111", /*  3 */
    "1111111111111111111111111111111111111111", /*  4 */
    "1111111111111111111111111111111111111111", /*  5 */
    "1111111111111111111111111111111111111111", /*  6 */
    "1111111111111111111111111111111111111111", /*  7 */
    "1111111111111111111111111111111111111111", /*  8 */
    "1111111111111111111111111111111111111111", /*  9 */
    "1111111111111111111111111111111111111111", /* 10 */
    "1111111111111111111111111111111111111111", /* 11 */
    "1111111111111111111111111111111111111111", /* 12 */
    "1111111111111111111111111111111111111111", /* 13 */
    "1111111111111111111111111111111111111111", /* 14 */
    "1111111111111111111111111111111111111111", /* 15 */
    "00000__00^^000__000^^000__000^^00__00000", /* 16 */
    "0000000000000000000000000000000000000000", /* 17 */
    "0000000000000000000000000000000000000000", /* 18 */
    "0000000000000000000000000000000000000000", /* 19 */
    "0000000000000000000000000000000000000000", /* 20 */
    "0000000000000000000000000000000000000000", /* 21 */
    "0000000000000000000000000000000000000000", /* 22 */
    "0000000000000000000000000000000000000000", /* 23 */
    "0000000000000000000000000000000000000000", /* 24 */
    "0000000000000000000000000000000000000000", /* 25 */
    "0000000000000000000000000000000000000000", /* 26 */
    "0000000000000000000000000000000000000000", /* 27 */
    "0000000000000000000000000000000000000000", /* 28 */
    "0000000000000000000000000000000000000000", /* 29 */
    "0000000000000000000000000000000000000000", /* 30 */
    "0000000000000000000000000000000000000000", /* 31 */
    "0000000000000000000000000000000000000000", /* 32 */
    "0000000000000000000000000000000000000000", /* 33 */
    "0000000000000000000000000000000000000000", /* 34 */
    "0000000000000000000000000000000000000000", /* 35 */
};
static const char *const TIMBER_LODGE_ROWS[] = {
    "WWnWWkWWnWWWW", "wwwwwwwwwwwww", ":::::::::::::", ":::<=====>:::",
    ":::::::::::::", ":::::::::::::", ":::::::::::::", ":::::::::::::", "::::::D::::::",
};
static const char *const TIMBER_SAWMILL_ROWS[] = {
    "WWnWWkWWnWWWW", "wwwwwwwwwwwww", ":::::::::::::", ":::<=====>:::",
    ":::::::::::::", ":::::::::::::", ":::::::::::::", ":::::::::::::", "::::::D::::::",
};
static const char *const STORM_CAVE_ROWS[] = {
    "XxXxXxXxXxXxXxXxXxXx", /*  0 */
    "x..................x", /*  1 */
    "X..,....,....,.....X", /*  2 */
    "x.,....,....,....,.x", /*  3 */
    "X.....,....,....,..X", /*  4 */
    "x....,....,....,...x", /*  5 */
    "X...,....,....,....X", /*  6 */
    "x..,....,....,.....x", /*  7 */
    "X.,....,....,....,.X", /*  8 */
    "x.....,....,....,..x", /*  9 */
    "X....,....,....,...X", /* 10 */
    "x...,....,....,....x", /* 11 */
    "X..,....,....,.....X", /* 12 */
    "x..................x", /* 13 */
    "XXXXXXXXXXDXXXXXXXXX", /* 14 */
};
static const Stamp FOOTHILLS_STAMPS[] = { STAMP(W, CABIN, 31, 32) };
static const DecorPlace FOOTHILLS_DECOR[] = {
    DP(SIGNPOST, 13, 57), DP(SIGNPOST, 15, 42), DP(TENT, 26, 20), DP(CAMPFIRE, 28, 20),
    DP(LOG, 27, 21), DP(WOODPILE, 29, 21), DP(TENT, 17, 48), DP(CAMPFIRE, 18, 50),
    DP(LOG, 16, 50), DP(STANDING_STONE, 15, 46), DP(STANDING_STONE, 17, 44), DP(STANDING_STONE, 23, 6),
    DP(CRYSTAL_CLUSTER, 29, 34), DP(CRYSTAL_CLUSTER, 35, 36), DP(CRYSTAL_CLUSTER, 16, 6), DP(STONE_LANTERN, 12, 29),
    DP(STONE_LANTERN, 15, 29), DP(STONE_LANTERN, 17, 13), DP(STONE_LANTERN, 20, 13), DP(LANTERN_POST, 7, 49),
    DP(LANTERN_POST, 23, 29), DP(LANTERN_POST, 18, 4), DP(BENCH, 20, 45), DP(BENCH, 22, 11),
    DP(PICNIC_TABLE, 15, 10), DP(LILY_PADS, 29, 24), DP(LILY_PADS, 24, 47), DP(BIG_TREE, 21, 35),
    DP(BIG_TREE, 9, 27), DP(BIG_TREE, 30, 11), DP(ROCK, 33, 35), DP(ROCK, 27, 8),
    DP(ROCK, 7, 51), DP(ROCK, 20, 27), DP(BOULDER, 26, 49), DP(BOULDER, 6, 13),
    DP(STUMP, 11, 35), DP(STUMP, 34, 21), DP(BERRY_BUSH, 7, 44), DP(BERRY_BUSH, 34, 15),
    DP(BUSH, 17, 36), DP(BUSH, 22, 16), DP(FERN, 26, 33), DP(FERN, 12, 17),
    DP(MUSHROOMS, 8, 33), DP(MUSHROOMS, 31, 41), DP(PEBBLES, 13, 44), DP(PEBBLES, 19, 17),
    DP(SMALL_FLOWERS, 15, 25), DP(FALLEN_LEAVES, 25, 39),
};
static const MapObj FOOTHILLS_OBJS[] = {
    OBJ(BOULDER, 11, 56, 0), OBJ(BOULDER, 12, 56, 0), OBJ(BOULDER, 11, 54, 0),
    OBJ(BERRY, 7, 44, 25),
};
/* Short approach aprons for the existing two-way guide warp, not a new pass
 * through the G4 rockslide below (y54-56). */
static const char *const FOOTHILLS_LIFT_APRON[] = { "#=#", "#=#" };
static const char *const TIMBERLINE_LIFT_APRON[] = { "#=#", "#=#" };
static const MapPatch FOOTHILLS_PROJECT_PATCHES[] = {
    { .flag = FLAG_PROJECT_LIFT, .x = 8, .y = 49, .w = 3, .h = 2,
      .rows = FOOTHILLS_LIFT_APRON },
};
static const MapPatch TIMBERLINE_PROJECT_PATCHES[] = {
    { .flag = FLAG_PROJECT_LIFT, .x = 8, .y = 28, .w = 3, .h = 2,
      .rows = TIMBERLINE_LIFT_APRON },
};
static const Stamp TIMBERLINE_STAMPS[] = { STAMP(SN, HOUSE, 6, 11), STAMP(SN, HOUSE, 28, 11) };
static const DecorPlace TIMBERLINE_DECOR[] = {
    DP(SIGNPOST, 15, 30), DP(CAMPFIRE, 18, 19), DP(BENCH, 17, 17), DP(BENCH, 21, 17),
    DP(STONE_LANTERN, 18, 15), DP(STONE_LANTERN, 21, 15), DP(STONE_LANTERN, 8, 15), DP(STONE_LANTERN, 31, 15),
    DP(LANTERN_POST, 18, 32), DP(LANTERN_POST, 21, 32), DP(LANTERN_POST, 12, 17), DP(LANTERN_POST, 27, 17),
    DP(LOG, 7, 21), DP(LOG, 8, 22), DP(WOODPILE, 33, 14), DP(WOODPILE, 26, 22),
    DP(WOODPILE, 5, 14), DP(STUMP, 27, 21), DP(STUMP, 6, 25), DP(CART, 31, 20),
    DP(BARREL, 11, 13), DP(CRATE, 27, 13), DP(CRATE_STACK, 33, 12), DP(SACKS, 12, 12),
    DP(SKI_RACK, 24, 17), DP(SKI_RACK, 12, 14), DP(SLED, 16, 27), DP(SLED, 23, 24),
    DP(SNOWMAN, 15, 24), DP(SNOWMAN, 22, 11), DP(WELL, 14, 12), DP(NOTICE_BOARD, 17, 13),
    DP(FROZEN_TREE, 4, 11), DP(FROZEN_TREE, 35, 11), DP(FROZEN_TREE, 16, 32), DP(FROZEN_TREE, 32, 29),
    DP(ICE_CRYSTAL, 23, 32), DP(ICE_CRYSTAL, 31, 31), DP(ICE_CRYSTAL, 14, 3), DP(FENCE, 22, 27),
    DP(FENCE, 23, 27), DP(FENCE_END, 24, 27), DP(ROCK, 17, 8), DP(ROCK, 31, 24),
    DP(PEBBLES, 19, 24), DP(PEBBLES, 12, 9),
};
static const MapObj TIMBERLINE_OBJS[] = { OBJ(BERRY, 35, 26, 26) };
static const DecorPlace STORM_CAVE_DECOR[] = {
    DP(SIGNPOST, 15, 3), DP(CAVE_CRYSTAL, 3, 2), DP(CAVE_CRYSTAL, 16, 12), DP(CAVE_CRYSTAL, 5, 11),
    DP(AMETHYST, 8, 2), DP(AMETHYST, 17, 7), DP(AMETHYST, 2, 8), DP(GLOWCAP, 4, 3),
    DP(GLOWCAP, 15, 11), DP(GLOWCAP, 7, 12), DP(STALAGMITE, 2, 2), DP(STALAGMITE, 17, 12),
    DP(STALAGMITE, 3, 12), DP(ORE_ROCKS, 6, 6), DP(ORE_ROCKS, 14, 9), DP(CAMPFIRE, 12, 3),
    DP(LANTERN_POST, 9, 12), DP(PEBBLES, 11, 8),
};
static const MapObj STORM_CAVE_OBJS[] = { OBJ(BOULDER, 10, 10, 0), OBJ(LADDER, 18, 3, 0) };
static const MapObj TIMBER_SAWMILL_OBJS[] = { OBJ(LADDER, 10, 6, 0) };
static const MapObj GLIMMER_KARST_OBJS[] = { OBJ(LADDER, 34, 14, 0),
    OBJ(LADDER, 11, 17, 0),
};
static const WildSlot WILD_FOOTHILLS_LOW[] = {
    { SP_RAMBLET, 20, 28, 32 }, { SP_CRAGHORN, 5, 30, 32 },
    { SP_PUFFOWL, 10, 28, 31, WHEN_DAY }, { SP_HOOTLORD, 5, 30, 32, WHEN_NIGHT },
    { SP_VOLTUX, 15, 28, 32 }, { SP_STORMHAWK, 10, 29, 32 },
    { SP_TRUFFLOAR, 10, 28, 31, WHEN_DAY }, { SP_FLYSQUIRL, 15, 28, 32 },
};
static const WildSlot WILD_FOOTHILLS_SNOW[] = {
    { SP_FLURRABBIT, 28, 29, 32 }, { SP_YAKLING, 25, 29, 32 },
    { SP_FROSTOAT, 22, 30, 32 }, { SP_TUXFLAKE, 20, 29, 32 },
    { SP_MOONHARE, 5, 30, 32, WHEN_NIGHT },
};

/* Narrow karst connector; the loose stone can be moved with STRENGTH. */
static const char *const KARST_CHAMBER_ROWS[] = {
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  0 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXX", /*  1 */
    "XXXXXXXXXXXXXX..........XXXX", /*  2 */
    "XXXXXXXXXXXXX,......*...XXXX", /*  3 */
    "XXXXXXXXXXX...............XX", /*  4 */
    "XXXXXXXXXXX...............XX", /*  5 */
    "XXXXXXXXXXX.......,.......XX", /*  6 */
    "XXX....................*.XXX", /*  7 */
    "XXX......................XXX", /*  8 */
    "XXX..,................,..XXX", /*  9 */
    "XXX......................XXX", /* 10 */
    "XX......*.................XX", /* 11 */
    "XX........................XX", /* 12 */
    "XX........................XX", /* 13 */
    "XX.......,..........XXXXXXXX", /* 14 */
    "XX..................XXXXXXXX", /* 15 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXX", /* 16 */
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXX", /* 17 */
};
static const DecorPlace KARST_CHAMBER_DECOR[] = { DP(CAVE_CRYSTAL, 20, 3), DP(AMETHYST, 17, 5),
    DP(SIGNPOST, 7, 14) };
static const MapObj KARST_CHAMBER_OBJS[] = {
    OBJ(LADDER, 3, 14, 0), OBJ(LADDER, 24, 5, 0), OBJ(LADDER, 24, 12, 0),
    OBJ(BOULDER, 12, 9, 0),
};

/* The ANVIL-gated frost spur: push the stone north twice to stop the slide. */
static const char *const KARST_FROST_ROWS[] = {
    "RRRRRRRRRRRRRRRRRRRRRR", /*  0 */
    "RRRRRRRRRRRRRRRRRRRRRR", /*  1 */
    "RRRRRRRRRRRRRRRRRRRRRR", /*  2 */
    "RRRRRRRRRRRR.....RRRRR", /*  3 */
    "RRRRRRRRRRRR.....RRRRR", /*  4 */
    "RRRRRRRRRRRR.....RRRRR", /*  5 */
    "RRRRRRRRRRRR.....RRRRR", /*  6 */
    "RRRRRRRRRRRRRR.RRRRRRR", /*  7 */
    "RRRR.iiiiiiiiiiiiii.RR", /*  8 */
    "RRRR.RRRRRRRRRR.RRR.RR", /*  9 */
    "RRRR.RRRRRRRRRR.RRR.RR", /* 10 */
    "RRR.................RR", /* 11 */
    "RRR.................RR", /* 12 */
    "RRR.......RRRR......RR", /* 13 */
    "RRRRRRRRRRRRRRRRRRRRRR", /* 14 */
    "RRRRRRRRRRRRRRRRRRRRRR", /* 15 */
};
static const MapObj KARST_FROST_OBJS[] = {
    OBJ(LADDER, 3, 12, 0), OBJ(LADDER, 14, 5, 0), OBJ(BOULDER, 15, 10, 0),
};
static const DecorPlace KARST_FROST_DECOR[] = { DP(ICE_CRYSTAL, 12, 3), DP(ROCK, 6, 13),
    DP(SIGNPOST, 6, 12) };

#include "biomes/data.h"
