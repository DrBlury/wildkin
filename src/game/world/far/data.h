/*
 * world/far/data.h -- map rows, stamps, decor, objects and wild slots of
 * the FAR region (owner: W-FAR): CINDER ROAD, CINDERMOOR (+ hearth, shop,
 * forge, ANVIL HALL), EMBER TUNNEL, CALDERA HEART, MOONVEIL PATH,
 * DREAMSPIRE (+ hearth, shop, MIRROR HALL) and the DUST LIBRARY.
 *
 * Exits (docs/EXPANSION.md 9):
 *   CINDER ROAD west  y 20-21 <-> LUMEN CITY east
 *   CINDER ROAD east  y 20-21 <-> CINDERMOOR west
 *   MOONVEIL PATH south x 24-25 <-> LUMEN CITY north
 *   MOONVEIL PATH north x 24-25 <-> DREAMSPIRE south
 *   Cindermoor's cave mouth (23,4) -> EMBER TUNNEL; the tunnel's arch (21,3) -> CALDERA HEART
 *   Dreamspire's library door (39,8) -> the DUST LIBRARY
 *
 * Legend, volcanic (tools/tilesets/ts_volcanic.py):
 *   . ash   , ember brush (wild kin)   : basalt   # setts   y sulfur
 *   = cinder path   ~ hot spring   C cliff   c cliff face   L [ ] ledge
 *   T/t crag spire (top/bottom)   D/d charred tree   r j rails
 *   _ cave floor   ; ember moss (wild kin)   M cave rock   m cave face
 *   x cave exit   + iron deck   v vent   H/h hall wall   X hall mat
 *   lava as a numpad: 7 8 9 / 4 5 6 / 1 2 3, q p b n inner corners,
 *   - | one-cell streams, o a single pool
 * Legend, dream (tools/tilesets/ts_dream.py):
 *   . moon grass   , moonpetals (wild kin)   f moonflowers   # moonstone
 *   = moonstone path   ~ moon pond   C c cliff   L [ ] ledge
 *   T/t blossom tree   + mirror floor   * star inlay (pads)
 *   M/m mirror wall   X hall mat   _ plum boards   ; paper dust (wild kin)
 *   B/b bookshelves   x library mat
 */

/* ================================================================ */
/*  CINDER ROAD                                                     */
/* ================================================================ */

static const char *const CINDER_ROAD_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTttttttttttttttttttTTTTttttttttttttttttttTT", /*  1 */
    "TT..,,,....D....D...TTTT...D..........,...TT", /*  2 */
    "TT.,,,,....d....d...TTTTTT.d...D......,,..TT", /*  3 */
    "TT,,,,,.............TTTTTT.....d.....,....TT", /*  4 */
    "TT,,,,............=.tttttt.............,,,TT", /*  5 */
    "TT,,,,,...========================...,,,,,TT", /*  6 */
    "TT,,,,...=========================.....,,,TT", /*  7 */
    "TT,,,,...===....................==.....,,,TT", /*  8 */
    "TT..,,...==yy.....::::::::::::..==.....,,,TT", /*  9 */
    "TT.......==yy7888889::::::::::::==...,,,.,TT", /* 10 */
    "TT.......==::4555556::7888889:::===..,,...TT", /* 11 */
    "TT.......==::4555556::4555556:::===.......TT", /* 12 */
    "TT.......==::4555556::4555556::..==.......TT", /* 13 */
    "TT..D....==.:1222223::4555556...===..D....TT", /* 14 */
    "TT..d....==...::::::::1222223....==..dTT..TT", /* 15 */
    "TT.......==....:::::::::::::yy...==...TtttTT", /* 16 */
    "TT.......==....:::::::::::::yy...===.TT...TT", /* 17 */
    "TT......===.......::::::::::.....===.tT...TT", /* 18 */
    "tt......===.......................==..t...tt", /* 19 */
    "==========.......,,...............==========", /* 20 */
    "==========.....,,,,,..............==========", /* 21 */
    "TT...D..==....,,,,,,,,,,,........===......TT", /* 22 */
    "TT...d..==.....,,,,,,,,,.........===......TT", /* 23 */
    "TT......==....,,,,,,,,,.......D..==,,,,,,.TT", /* 24 */
    "TT..~~~.==....,,,,,.,.........d.===,,,,,,,TT", /* 25 */
    "Tt~~~~~.==.....,...............====,,,,,,,TT", /* 26 */
    "T~~~~~~.==================....====..,,,,,,TT", /* 27 */
    "T~~~~~~.=========================rr.,,,,,,TT", /* 28 */
    "T~~~~~~.................========....,,,,..TT", /* 29 */
    "TT~~~~..........D......TTTT====.....,,,,..TT", /* 30 */
    "TT..~~..........d......tTTTTTT.......,,,..TT", /* 31 */
    "TT......................TTTTtt............TT", /* 32 */
    "TT......................TTTT..............TT", /* 33 */
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /* 34 */
    "tttttttttttttttttttttttttttttttttttttttttttt", /* 35 */
};

static const char *const CINDER_ROAD_ELEV[] = {
    "00000000000000000000000000000000000000000000", /*  0 */
    "00000000000000000000000000000000000000000000", /*  1 */
    "00000011111111111111111111111111111111100000", /*  2 */
    "00000011111111111111111111111111111111100000", /*  3 */
    "00000011111111111111111111111111111111100000", /*  4 */
    "00000011111111111111111111111111111111100000", /*  5 */
    "00000011111111111111111111111111111111100000", /*  6 */
    "00000011111111111111111111111111111111100000", /*  7 */
    "000000000^^000___00000000___0000^^0000000000", /*  8 */
    "00000000000000000000000000000000000000000000", /*  9 */
    "00000000000000000000000000000000000000000000", /* 10 */
    "00000000000000000000000000000000000000000000", /* 11 */
    "00000000000000000000000000000000000000000000", /* 12 */
    "00000000000000000000000000000000000000000000", /* 13 */
    "00000000000000000000000000000000000000000000", /* 14 */
    "00000000000000000000000000000000000000000000", /* 15 */
    "00000000000000000000000000000000000000000000", /* 16 */
    "00000000000000000000000000000000000000000000", /* 17 */
    "00000000000000000000000000000000000000000000", /* 18 */
    "00000000000000000000000000000000000000000000", /* 19 */
    "00000000000000000000000000000000000000000000", /* 20 */
    "00000000000000000000000000000000000000000000", /* 21 */
    "00000000000000000000000000000000000000000000", /* 22 */
    "00000000000000000000000000000000000000000000", /* 23 */
    "00000000000000000000000000000000000000000000", /* 24 */
    "00000000000000000000000000000000000000000000", /* 25 */
    "00000000000000000000000000000000000000000000", /* 26 */
    "00000000000000000000000000000000000000000000", /* 27 */
    "00000000000000000000000000000000000000000000", /* 28 */
    "00000000000000000000000000000000000000000000", /* 29 */
    "00000000000000000000000000000000000000000000", /* 30 */
    "00000000000000000000000000000000000000000000", /* 31 */
    "00000000000000000000000000000000000000000000", /* 32 */
    "00000000000000000000000000000000000000000000", /* 33 */
    "00000000000000000000000000000000000000000000", /* 34 */
    "00000000000000000000000000000000000000000000", /* 35 */
};
static const DecorPlace CINDER_ROAD_DECOR[] = {
    DP(SIGNPOST, 3, 18), DP(SIGNPOST, 40, 18), DP(BRAZIER, 8, 7), DP(BRAZIER, 11, 7),
    DP(BRAZIER, 31, 7), DP(BRAZIER, 34, 7), DP(STEAM_VENT, 11, 9), DP(STEAM_VENT, 29, 15),
    DP(STEAM_VENT, 12, 16), DP(STEAM_VENT, 7, 25), DP(SMOKE, 15, 9), DP(SMOKE, 25, 10),
    DP(OBSIDIAN, 20, 12), DP(OBSIDIAN, 21, 13), DP(OBSIDIAN, 36, 13), DP(OBSIDIAN, 13, 25),
    DP(EMBER_ROCK, 29, 11), DP(EMBER_ROCK, 11, 12), DP(EMBER_ROCK, 23, 31), DP(EMBER_ROCK, 22, 4),
    DP(LAVA_ORE_CART, 30, 28), DP(COAL_PILE, 34, 27), DP(COAL_PILE, 21, 29), DP(CAMPFIRE, 14, 32),
    DP(WOODPILE, 16, 32), DP(BENCH, 14, 5), DP(BENCH, 12, 26), DP(LANTERN_POST, 7, 19),
    DP(LANTERN_POST, 35, 19), DP(CRATE, 26, 30), DP(BARREL, 27, 30), DP(SALAMANDER_STATUE, 11, 18),
    DP(WATER_TROUGH, 8, 25),
};

/* ================================================================ */
/*  CINDERMOOR                                                    */
/* ================================================================ */

/*
 * CINDERMOOR climbs the flank of the volcano in three steps, split by the
 * rail cut and hemmed in by the lava river:
 *   - the LOWER WARD (height 0): the west gate (edge y 20-21), the Hearth,
 *     the public hot springs spilling off the west edge;
 *   - the WEST TERRACE (1): the Bell Plaza and the shop, reached by the
 *     road's side stairs (12,20-21); the OLD QUARTER bluff (2) above it
 *     (side stairs 12,7; a 2-high face with stairs 9,12-13 down to the ward);
 *   - the RAIL CUT (0): the mine rails run from the EMBER TUNNEL mouth
 *     (23,4) south to the slag yard, UNDER the Iron Bridge (22-25,17-18)
 *     that carries the plaza road OVER the cut to the forge ward;
 *   - the FORGE WARD (1) east of the cut and the ANVIL CRAG (2) above it
 *     (stairs 38,11) with the ANVIL HALL; ledges drop from both terraces
 *     into the SLAG YARD (0), where the rails tip ore into the lava pool.
 * A hidden gap in the crags above the Old Quarter (8,3-4, hint: the path
 * stub) leads to the smiths' secret soak (satchel + an old smith).
 */
static const char *const CINDERMOOR_ROWS[] = {
    "TTTTTttttttTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.456TTT", /*  0 */
    "ttttt....~~tttttttttttttttttttttttttttttt.456ttt", /*  1 */
    "TTTTT....~~T..........CCCC:TTTT::::::::TT.456TTT", /*  2 */
    "tttttTTTTTTt.......TTTcccc:tttt::::::::tt.456ttt", /*  3 */
    "TT...tttttt........tttcccc:::::::::::::::.456TTT", /*  4 */
    "tt......=:::........TT:j==:::::::::::::::.456ttt", /*  5 */
    "T.......=:::=.......tt:j==:::::::::::::::.456TTT", /*  6 */
    "t:..........=======...:j==:::::::::::::::.456ttt", /*  7 */
    "T:..........=.....=...:j==:::::#######:::7q56TTT", /*  8 */
    "t:................=...:j==:::::####======4556ttt", /*  9 */
    "T..=======........=...:j==.===...........4556TTT", /* 10 */
    "t........=........=...:j==...===.........4556ttt", /* 11 */
    "..................=...:j==.....===....=..4556TTT", /* 12 */
    "...............######.:j==............=D.1b56ttt", /* 13 */
    "TT.......=....########:j==............=d..45p9TT", /* 14 */
    "tt.......=...D########:j==............=...4556tt", /* 15 */
    "TT.......=...d########:j==............=...4556TT", /* 16 */
    "tt.......=....########:j==###############.4556tt", /* 17 */
    "T........=....########:j==###############.4556TT", /* 18 */
    "t....=...=....########:j==....=.....=.....4556tt", /* 19 */
    "============.#########:j==.D..=.....=yyyy.4556TT", /* 20 */
    "============.#.######.:j==.d........=yyyy.45n3tt", /* 21 */
    "T..D.....=......=.....:j==..........=....7q56TTT", /* 22 */
    "t..d.....=......=..D..:j==.......yy.=...D4556ttt", /* 23 */
    "~~~......=......=yyd..:j==.......yy.=...d4556TTT", /* 24 */
    "~~~~~....==.....=yy...:j==.......yy.=....4556ttt", /* 25 */
    "~~~~~~~...=.....=yy...:j==.......D.===...4556TTT", /* 26 */
    "~~~~~~~...=.....=.....:j==.......d......7q556ttt", /* 27 */
    "~~~~~.....=...........:j==..............4555p9TT", /* 28 */
    "~~......D.==..........:j==.............7q5555p9t", /* 29 */
    "TT......d..=....yyyyyy:j==::::::......7q555555p8", /* 30 */
    "tt.........=D...yyyyyy:j==::::::....78q555555555", /* 31 */
    "TT.........=d.........:j==::::::..78q55555555555", /* 32 */
    "tt.........=..........:jrrrrrrrrr7q5555555555555", /* 33 */
    "TTT..=================....::::::.455555555555555", /* 34 */
    "ttt.........,,,,,,,,,,..........-q55555555555555", /* 35 */
    "TTTT.....TTT,,,,,,,,,,.....TTTT..1b5555555555555", /* 36 */
    "tttt.....ttt,,,,,,,,,,.....tttt...1b555555555555", /* 37 */
    "TTTTTTTTTTTTTTTTTTTT==TTTTTTTTTTTTTTb55555555555", /* 38 */
    "tttttttttttttttttttt==ttttttttttttTT455555555555", /* 39 */
};

static const char *const CINDERMOOR_HEAT_WALL[] = { "TT" };
static const MapPatch CINDERMOOR_LINK_PATCHES[] = {
    { .flag = FLAG_LANTERN_CREST, .invert = 1, .x = 20, .y = 37, .w = 2, .h = 1, .rows = CINDERMOOR_HEAT_WALL },
};

/* heights (0-3), stairs (^ v < >) and ledges (_): docs/ELEVATION.md */
static const char *const CINDERMOOR_ELEV[] = {
    "222222222222222222222200003333333333333333000000", /*  0 */
    "222222222222222222222200003333333333333333000000", /*  1 */
    "222222222222111111111100003333333333333333000000", /*  2 */
    "222222222222111111111100003333333333333333000000", /*  3 */
    "222222222222111111111100003333333333333333000000", /*  4 */
    "222222222222111111111100003333333333333333000000", /*  5 */
    "222222222222111111111100003333333333333333000000", /*  6 */
    "222222222222<11111111100003333333333333333000000", /*  7 */
    "222222222222111111111100003333333333333330000000", /*  8 */
    "222222222222111111111100003333333333333330000000", /*  9 */
    "22222222222211111111110000111111111111^110000000", /* 10 */
    "22222222220011111111110000111111111111^110000000", /* 11 */
    "000000000^00111111111100001111111111111110000000", /* 12 */
    "000000000^00111111111100001111111111111110000000", /* 13 */
    "000000000000111111111100001111111111111111000000", /* 14 */
    "000000000000111111111100001111111111111111000000", /* 15 */
    "000000000000111111111100001111111111111111000000", /* 16 */
    "000000000000111111111100001111111111111111000000", /* 17 */
    "000000000000111111111100001111111111111111000000", /* 18 */
    "000000000000111111111100001111111111111111000000", /* 19 */
    "000000000000>11111111100001111111111111111000000", /* 20 */
    "000000000000>11111111100001111111111111111000000", /* 21 */
    "000000000000001111111100001111111111111110000000", /* 22 */
    "000000000000001111111100001111111111111110000000", /* 23 */
    "000000000000001111111100001111111111111110000000", /* 24 */
    "000000000000000011111100001111111111111110000000", /* 25 */
    "000000000000000011111100001111111110^00000000000", /* 26 */
    "000000000000000011100000001111111110000000000000", /* 27 */
    "0000000000000000^__00000001111111100000000000000", /* 28 */
    "0000000000000000000000000000___00000000000000000", /* 29 */
    "000000000000000000000000000000000000000000000000", /* 30 */
    "000000000000000000000000000000000000000000000000", /* 31 */
    "000000000000000000000000000000000000000000000000", /* 32 */
    "000000000000000000000000000000000000000000000000", /* 33 */
    "000000000000000000000000000000000000000000000000", /* 34 */
    "000000000000000000000000000000000000000000000000", /* 35 */
    "000000000000000000000000000000000000000000000000", /* 36 */
    "000000000000000000000000000000000000000000000000", /* 37 */
    "000000000000000000000000000000000000000000000000", /* 38 */
    "000000000000000000000000000000000000000000000000", /* 39 */
};

static const ElevFeat CINDERMOOR_FEATS[] = {
    EF(BRIDGE_H, 22, 17, 4, 2),  /* the Iron Bridge: the plaza road over, the rails under */
    EF(HIDDEN, 8, 3, 1, 2),      /* through the crags to the smiths' soak */
};
static const Stamp CINDERMOOR_STAMPS[] = {
    STAMP(VO, HEARTH, 3, 15),       /* CINDER HEARTH HALL, door 5,18 */
    STAMP(VO, SHOP, 13, 9),         /* CINDER SHOP, door 15,12 */
    STAMP(VO, FORGE, 27, 13),       /* THE FORGE, door 29,16 */
    STAMP(VO, HOUSE, 33, 13),
    STAMP(VO, ANVIL_HALL, 31, 3),   /* ANVIL HALL, door 34,7 */
    STAMP(VO, HOUSE_RUST, 2, 6),
    STAMP(VO, HOUSE_RUST, 28, 21),
    STAMP(VO, HOUSE, 3, 30),
    STAMP(VO, CAVE_MOUTH, 22, 3),   /* the EMBER TUNNEL, door 23,4 */
};
static const DecorPlace CINDERMOOR_DECOR[] = {
    DP(BIG_BELL, 16, 16), DP(SIGNPOST, 2, 19), DP(SIGNPOST, 30, 8), DP(SIGNPOST, 25, 6),
    DP(LANTERN_POST, 14, 13), DP(LANTERN_POST, 20, 13), DP(LANTERN_POST, 14, 18), DP(LANTERN_POST, 20, 21),
    DP(BRAZIER, 33, 8), DP(BRAZIER, 35, 8), DP(BRAZIER, 21, 16), DP(BRAZIER, 21, 19), DP(BRAZIER, 26, 16),
    DP(BRAZIER, 26, 19), DP(BRAZIER, 8, 11),
    DP(SMOKE, 28, 12), DP(SMOKE, 30, 12), DP(SMOKE, 36, 12), DP(SMOKE, 30, 20), DP(SMOKE, 4, 5), DP(SMOKE, 6, 29),
    DP(BARREL, 32, 14), DP(CRATE, 32, 15), DP(COAL_PILE, 26, 14), DP(LAVA_ORE_CART, 30, 32), DP(COAL_PILE, 29, 31),
    DP(BENCH, 18, 20), DP(WATER_TROUGH, 9, 17), DP(SACKS, 19, 11), DP(WOODPILE, 10, 15),
    DP(STEAM_VENT, 7, 24), DP(STEAM_VENT, 26, 30), DP(SALAMANDER_STATUE, 15, 15),
    DP(EMBER_ROCK, 13, 31), DP(OBSIDIAN, 19, 33), DP(OBSIDIAN, 9, 7), DP(EMBER_ROCK, 39, 21),
};

/* ================================================================ */
/*  THE FORGE                                                       */
/* ================================================================ */

static const char *const FORGE_ROWS[] = {
    "HHHHHHHHHHHHHHH", /*  0 */
    "HhhhhhhhhhhhhhH", /*  1 */
    "H+++++++++++++H", /*  2 */
    "H+++++++++++++H", /*  3 */
    "H+++++++++++++H", /*  4 */
    "H+++++++++++++H", /*  5 */
    "H++++++v++++++H", /*  6 */
    "H+++++++++++++H", /*  7 */
    "H+++++++++++++H", /*  8 */
    "H++++++X++++++H", /*  9 */
};
static const DecorPlace FORGE_DECOR[] = {
    DP(FURNACE, 2, 1), DP(TOOL_RACK, 5, 1), DP(FORGE_ANVIL, 5, 4), DP(COAL_PILE, 1, 4),
    DP(LAVA_ORE_CART, 12, 2), DP(COAL_PILE, 13, 3), DP(TOOL_RACK, 9, 1), DP(BARREL, 13, 7),
    DP(CRATE, 1, 8), DP(BRAZIER, 11, 1),
};

/* ================================================================ */
/*  ANVIL HALL                                                      */
/* ================================================================ */

static const char *const ANVIL_HALL_ROWS[] = {
    "HHHHHHHHHHHHHHHHH", /*  0 */
    "HhhhhhhhhhhhhhhhH", /*  1 */
    "H+++++++++++++++H", /*  2 */
    "H++v+++++++++v++H", /*  3 */
    "H+++++++++++++++H", /*  4 */
    "H+++++++++++++++H", /*  5 */
    "HHHHHHHH+HHHHHHHH", /*  6 */
    "Hhhhhhhh+hhhhhhhH", /*  7 */
    "HH++++H+++H++++HH", /*  8 */
    "HH+++++++++++++HH", /*  9 */
    "HH++++H+v+H++++HH", /* 10 */
    "HH++++H+++H++++HH", /* 11 */
    "HHHHHHH+++HHHHHHH", /* 12 */
    "HHHHHHHH+HHHHHHHH", /* 13 */
    "Hhhhhhhh+hhhhhhhH", /* 14 */
    "HHHHHHH+++HHHHHHH", /* 15 */
    "HH++++H+++H++++HH", /* 16 */
    "HH++++H+++H++++HH", /* 17 */
    "HH+++++++++++++HH", /* 18 */
    "HH++++H+v+H++++HH", /* 19 */
    "HHHHHHH+++HHHHHHH", /* 20 */
    "H+++++++X+++++++H", /* 21 */
};
static const DecorPlace ANVIL_HALL_DECOR[] = {
    DP(HALL_BANNER, 4, 0), DP(HALL_BANNER, 12, 0), DP(BRAZIER, 1, 2), DP(BRAZIER, 15, 2),
    DP(FORGE_ANVIL, 8, 9), DP(COAL_PILE, 15, 21), DP(BRAZIER, 1, 21),
    /* a brazier in each pen, two cells in from its door: a boulder can never
     * be pushed out through the door (you would have to stand in the fire) */
    DP(BRAZIER, 4, 9), DP(BRAZIER, 12, 9), DP(BRAZIER, 4, 18), DP(BRAZIER, 12, 18),
};
/* Pumice boulders (arg 1: light enough to push before you hold the ANVIL
 * CREST) onto plates; a gate opens once every plate of its group is
 * covered. Each chamber has two walled pens, one boulder and one plate
 * each, off a central aisle (x 7-9) that boulders can never reach, so a
 * jammed boulder only ever costs a trip outside (which resets them), never
 * a way out (tools/tests/test_puzzles.c proves it).
 * Chamber 1: plates 4,16 / 12,16, boulders 3,18 / 13,18 (up twice, then in).
 * Chamber 2: plates 2,8 / 14,8, boulders 3,10 / 13,10 (up twice, then out). */
static const MapObj ANVIL_HALL_OBJS[] = {
    OBJ(BOULDER, 3, 18, 1), OBJ(BOULDER, 13, 18, 1), OBJ(PLATE, 4, 16, 1), OBJ(PLATE, 12, 16, 1),
    OBJ(GATE, 8, 14, 1),
    OBJ(BOULDER, 3, 10, 1), OBJ(BOULDER, 13, 10, 1), OBJ(PLATE, 2, 8, 2), OBJ(PLATE, 14, 8, 2),
    OBJ(GATE, 8, 7, 2),
};

/* ================================================================ */
/*  EMBER TUNNEL                                                    */
/* ================================================================ */

static const char *const EMBER_TUNNEL_ROWS[] = {
    "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMM", /*  0 */
    "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMM", /*  1 */
    "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMM", /*  2 */
    "MMMMMMMMMMMMMMMMMmmmmmmmmmmMMM", /*  3 */
    "MMMMmmmmmmmmmmmMM__________MMM", /*  4 */
    "MMMM_____;;;;;_mm__________MMM", /*  5 */
    "MMMM_____;;;;;_____________MMM", /*  6 */
    "MMMM___________MM__________MMM", /*  7 */
    "MMMM___________MMMMMMmmmmmMMMM", /*  8 */
    "MMMM__j_____mmmmmmmmm_____MMMM", /*  9 */
    "MMMM__j___________________MMMM", /* 10 */
    "MMMM__j__M__7888889_______MMMM", /* 11 */
    "MMMM__j__M__1222223__M;;;;MMMM", /* 12 */
    "MMMM__j__M___________M;;;;MMMM", /* 13 */
    "MMMM__j__mmmmmmmmmmmmm;;;;MMMM", /* 14 */
    "MMMM_____:::______________MMMM", /* 15 */
    "MMMM_;;;;;_________;;;;;;_MMMM", /* 16 */
    "MMMM_;;;;;_________;;;;;;_MMMM", /* 17 */
    "MMMM_;;;;;_________;;;;;;_MMMM", /* 18 */
    "MMMMrrrrrrrrrrrrrrrrrrrrrrMMMM", /* 19 */
    "MMMMMMMMMMMMM___MMMMMMMMMMMMMM", /* 20 */
    "MMMMMMMMMMMMM___MMMMMMMMMMMMMM", /* 21 */
    "MMMMMMMMMMMMM___MMMMMMMMMMMMMM", /* 22 */
    "MMMMMMMMMMMMM___MMMMMMMMMMMMMM", /* 23 */
    "MMMMMMMMMMMMM_x_MMMMMMMMMMMMMM", /* 24 */
    "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMM", /* 25 */
};
static const Stamp EMBER_TUNNEL_STAMPS[] = {
    STAMP(VO, TUNNEL_ARCH, 20, 2),  /* to CALDERA HEART, door 21,3 */
};
static const DecorPlace EMBER_TUNNEL_DECOR[] = {
    DP(LAVA_ORE_CART, 7, 19), DP(EMBER_ROCK, 20, 10), DP(STEAM_VENT, 25, 8), DP(OBSIDIAN, 4, 8),
    DP(COAL_PILE, 25, 17), DP(BRAZIER, 12, 19), DP(BRAZIER, 16, 19), DP(OBSIDIAN, 26, 5),
    DP(EMBER_ROCK, 17, 7),
};
/* STRENGTH boulders (arg 0): the one in the gap guards the Caldera arch */
static const MapObj EMBER_TUNNEL_OBJS[] = {
    OBJ(BOULDER, 15, 6, 0), OBJ(BOULDER, 24, 10, 0), OBJ(LADDER, 5, 9, 0),
};

/* ================================================================ */
/*  CALDERA HEART                                                   */
/* ================================================================ */

static const char *const CALDERA_ROWS[] = {
    "MMMMMMMMMMMMMMMMMMMM", /*  0 */
    "MMMMMMMMMMMMMMMMMMMM", /*  1 */
    "MMmmmmmmmmmmmmmmmmMM", /*  2 */
    "MMyyyyy:yyy:::::::MM", /*  3 */
    "MMyy788888888889::MM", /*  4 */
    "MM::455555555556::MM", /*  5 */
    "MM::455n2222b556::MM", /*  6 */
    "MM::4556____4556::MM", /*  7 */
    "MM::4556____4556::MM", /*  8 */
    "MM::4556____4556::MM", /*  9 */
    "MM::455p9::7q556::MM", /* 10 */
    "MM::45556::45556yyMM", /* 11 */
    "MM::12223::12223yyMM", /* 12 */
    "MM:::::::__:::::yyMM", /* 13 */
    "MMMMMMMMM__MMMMMMMMM", /* 14 */
    "MMMMMMMMM__MMMMMMMMM", /* 15 */
    "MMMMMMMMMxMMMMMMMMMM", /* 16 */
};
static const DecorPlace CALDERA_DECOR[] = {
    DP(SALAMANDER_STATUE, 6, 12), DP(SALAMANDER_STATUE, 13, 12), DP(STEAM_VENT, 2, 5),
    DP(STEAM_VENT, 17, 4), DP(EMBER_ROCK, 3, 11), DP(OBSIDIAN, 16, 8), DP(OBSIDIAN, 2, 8),
};
static const MapObj CALDERA_OBJS[] = {
    OBJ(LEGEND, 9, 7, SP_CALDERON),
};

/* ================================================================ */
/*  MOONVEIL PATH                                                   */
/* ================================================================ */

static const char *const MOONVEIL_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTT==TTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTTTTTTtttttttttttTTtttt==ttttttttttttttTTTTttTT", /*  1 */
    "TTTTTTT...........TT....==..............TTTT..TT", /*  2 */
    "TTTTTTTT..........TTT...===.............TTTTTTTT", /*  3 */
    "TTTTTTTTTT.......TTTT...===.............TTTTTTTT", /*  4 */
    "TTTTTTTTTTT......tttt....=====.=........tTTTTTTT", /*  5 */
    "TTtTTTttttt....~.........=====.======....TTTttTT", /*  6 */
    "TT.ttt,,,,,.~~~~~~~~.........f.=======.,,TTt..TT", /*  7 */
    "TT.,,,,,,,~~~~~~~~~~......ffffff...===,,,tt,,,TT", /*  8 */
    "TT.,,,,,,,,~~~~~~~~......fffffff....===,,,,,,,TT", /*  9 */
    "TT..,,,.....~~~~~~.....ffffffffff...===,,,,,,,TT", /* 10 */
    "TT...,.......~~~~~~...ffffffffffff...==,,,,,,.TT", /* 11 */
    "TT......ff....~~~~.........ffffff....==,,,,,..TT", /* 12 */
    "TT.....ffff.........................===,,,....TT", /* 13 */
    "TT.fff...ff.........................===.......TT", /* 14 */
    "TT.fffff.......=======================......=.TT", /* 15 */
    "TT.fffffff..==.==============================.TT", /* 16 */
    "TT.....ffff===.=f.......=...........=.........TT", /* 17 */
    "TT......ff.==..ffff.....=...........=.........TT", /* 18 */
    "TT.........==..fffff...==.......,..==.......TTTT", /* 19 */
    "TT.........==.fffffff.==TT,,,,,,,,,=....TTTTTTTT", /* 20 */
    "TT.........==fffffffff==tt,,,,,,,,,=,...TTTTTTTT", /* 21 */
    "TT.........==fffffffff===...,,,,,,,=,...TTTTTTTT", /* 22 */
    "TTTTTTTT...==.ffffffff===...,,,,,,.=....tttTTtTT", /* 23 */
    "TTTTTTTTTT.==.fff......==...,,,,,,.........tt.TT", /* 24 */
    "TTtTTTTTTt.===..........=..........=..........TT", /* 25 */
    "TT.TTTTtt..===..........=.........==..........TT", /* 26 */
    "TT.TTTT.....==..........=.........==..........TT", /* 27 */
    "TT.ttTT.....======......=.........=...........TT", /* 28 */
    "TT...tt,,,..==========..=.........=ffffffff...TT", /* 29 */
    "TT..,,,,,,......========...........ffffffffff.TT", /* 30 */
    "TT.,,,,,,....fffff..=====...........fffffffff.TT", /* 31 */
    "TT,,,,,,,...ffffffffff====..........ffffffff..TT", /* 32 */
    "TT.,,,,,,,...fffffffff.===..........ffffff....TT", /* 33 */
    "TT...,TTTT...ffffffff...==............fff.....TT", /* 34 */
    "TT..TTTTTT..fffffff.....==...............TTTTTTT", /* 35 */
    "TTTTTTTTTT..............==...........TTTTTTTTTTT", /* 36 */
    "TTTTTTTTTTT.............==...........TTTTTTTTTTT", /* 37 */
    "TTTTTTTTTTTTTTTTTTTTTTTT==TTTTTTTTTTTTTTTTTTTTTT", /* 38 */
    "tttttttttttttttttttttttt==tttttttttttttttttttttt", /* 39 */
};

static const char *const MOONVEIL_ELEV[] = {
    "000000000000000000000001111111111111111111100000", /*  0 */
    "000000000000000000000001111111111111111111100000", /*  1 */
    "000000000000000000000001111111111111111111100000", /*  2 */
    "000000000000000000000001111111111111111111100000", /*  3 */
    "000000000000000000000001111111111111111111100000", /*  4 */
    "000000000000000000000001111111111111111111100000", /*  5 */
    "000000000000000000000001111111111111111111100000", /*  6 */
    "000000000000000000000001111111111111111111100000", /*  7 */
    "000000000000000000000001111111111111111111100000", /*  8 */
    "000000000000000000000001111111111111111111100000", /*  9 */
    "000000000000000000000001111111111111111111100000", /* 10 */
    "000000000000000000000001111111111111111111100000", /* 11 */
    "000000000000000000000001111111111111111111100000", /* 12 */
    "000000000000000000000001111111111111111111100000", /* 13 */
    "000000000000000000000001111111111111111111100000", /* 14 */
    "0000000000000000000000000^^00____000^^00__000000", /* 15 */
    "000000000000000000000000000000000000000000000000", /* 16 */
    "000000000000000000000000000000000000000000000000", /* 17 */
    "000000000000000000000000000000000000000000000000", /* 18 */
    "000000000000000000000000000000000000000000000000", /* 19 */
    "000000000000000000000000000000000000000000000000", /* 20 */
    "000000000000000000000000000000000000000000000000", /* 21 */
    "000000000000000000000000000000000000000000000000", /* 22 */
    "000000000000000000000000000000000000000000000000", /* 23 */
    "000000000000000000000000000000000000000000000000", /* 24 */
    "000000000000000000000000000000000000000000000000", /* 25 */
    "0000000000000000000000000000111111vv111111111000", /* 26 */
    "000000000000000000000000000011111111111111111000", /* 27 */
    "000000000000000000000000000011111111111111111000", /* 28 */
    "000000000000000000000000000011111111111111111000", /* 29 */
    "000000000000000000000000000011111111111111111000", /* 30 */
    "000000000000000000000000000011111111111111111000", /* 31 */
    "000000000000000000000000000011111111111111111000", /* 32 */
    "000000000000000000000000000000_________000000000", /* 33 */
    "000000000000000000000000000000000000000000000000", /* 34 */
    "000000000000000000000000000000000000000000000000", /* 35 */
    "000000000000000000000000000000000000000000000000", /* 36 */
    "000000000000000000000000000000000000000000000000", /* 37 */
    "000000000000000000000000000000000000000000000000", /* 38 */
    "000000000000000000000000000000000000000000000000", /* 39 */
};
static const DecorPlace MOONVEIL_DECOR[] = {
    DP(SIGNPOST, 22, 36), DP(SIGNPOST, 22, 3), DP(MOON_LANTERN, 21, 20), DP(MOON_LANTERN, 27, 25),
    DP(MOON_LANTERN, 23, 28), DP(MOON_LANTERN, 12, 17), DP(MOON_LANTERN, 35, 13), DP(MOON_LANTERN, 26, 3),
    DP(MOON_LANTERN, 24, 14), DP(MOON_LANTERN, 27, 14), DP(MOON_LANTERN, 35, 14), DP(MOON_LANTERN, 38, 14),
    DP(DREAM_STATUE, 17, 13), DP(DREAM_STATUE, 33, 30), DP(STANDING_MIRROR, 27, 4), DP(STANDING_MIRROR, 40, 29),
    DP(MOONSTONE, 21, 9), DP(MOONSTONE, 45, 20), DP(MOONSTONE, 3, 28), DP(MOONSTONE, 19, 27),
    DP(FLOAT_PAGES, 29, 11), DP(FLOAT_PAGES, 14, 24), DP(BENCH, 27, 17), DP(BENCH, 32, 28),
    DP(BENCH, 21, 35), DP(LANTERN_POST, 10, 27), DP(LANTERN_POST, 26, 36), DP(PETALS, 19, 5),
    DP(PETALS, 41, 26), DP(PETALS, 7, 27), DP(PETALS, 34, 37), DP(PETALS, 15, 21),
    DP(PETALS, 32, 8), DP(PETALS, 38, 30),
};

/* ================================================================ */
/*  DREAMSPIRE                                                    */
/* ================================================================ */

/*
 * DREAMSPIRE rises in rings toward the MIRROR HALL on the Crown:
 *   - the GARDENS (height 0): the south gate (edge x 24-25), the moon pond
 *     spilling off the south-east edges, the moonpetal meadow (wild kin);
 *   - the GRAND STAIR (24-25,25-26) climbs the 2-high wall from the plaza
 *     straight onto the LANTERN TERRACE (2): the SLUMBAKU statue, benches;
 *   - the lower RINGS (1): Hearth and shop west, houses and a tower east;
 *     between the terrace and the north blocks runs the SLEEPERS' LANE (1),
 *     walked east-west UNDER the Dream Bridge (23-24,13-16) that carries
 *     the Grand Stair north OVER it; a TUNNEL (16,17-24, mouth 16,25)
 *     runs under the terrace from the lantern walk up to the lane;
 *   - the NORTH BLOCKS (2): towers west, the DUST LIBRARY east, and the
 *     CROWN (3) with the MIRROR HALL (stairs 23-24,10).
 * Ledges drop off the rings into the gardens. A hidden gap in the trees
 * (45,10-11, hint: the path stub) opens the secret moon garden (satchel +
 * the night gardener).
 */
static const char *const DREAMSPIRE_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "tttttttttttttttttttttttttttttttttttttttttttttttt", /*  1 */
    "TT,,,...........TTT..#######..TTT,,,.......TfffT", /*  2 */
    "tt,,,.........ffttt###########ttt,,,.......tffft", /*  3 */
    "TT,,,.........ff.T#############T.,,,.......Tf=fT", /*  4 */
    "tt,,,.........ff.t#############t.,,,.......tf=ft", /*  5 */
    "T.,,,.........ff..#############..,,,.......Tf=fT", /*  6 */
    "t.,,,.........ff..#############..,,,.......tf=ft", /*  7 */
    "TTT.........=.ff..#############..,,,.......Tf=fT", /*  8 */
    "ttt...===...=.....#############........=...tf=ft", /*  9 */
    "TTT.....=...=..........................=...TTTTT", /* 10 */
    "ttt.....================================...ttttt", /* 11 */
    "TT......=..............==.............=......=.T", /* 12 */
    "................................................", /* 13 */
    "TTT....................##.....................TT", /* 14 */
    "ttt====================##=====================tt", /* 15 */
    "TTT.........=..........##..........,,,,,......TT", /* 16 */
    "ttt.........=..........##..........,,,,,......tt", /* 17 */
    "T...........=......######..........,,,,,.....TTT", /* 18 */
    "t...........=.....########.........,,,,,.....ttt", /* 19 */
    "T...........=.#############..................TTT", /* 20 */
    "t...........=....##########...............=..ttt", /* 21 */
    "TT...=......=.....########...=====........=..TTT", /* 22 */
    "tt...========......######..........==========ttt", /* 23 */
    "TT.....................##fff.............=....TT", /* 24 */
    "tt........................fff............=....tt", /* 25 */
    "T.ffff..........=........fff..ffff...=...=.....T", /* 26 */
    "t.ffff..........=...##########ffff...=...=......", /* 27 */
    "T.ffff...=......=...##########ffff.......=....TT", /* 28 */
    ".......=======..=....########............=....tt", /* 29 */
    "T.....................######..................TT", /* 30 */
    "t......=................==...............=..~~~~", /* 31 */
    "TTTT...=................==..............~~~~~~~~", /* 32 */
    "tttt...=................==............~~~~~~~~~~", /* 33 */
    "T......===================================~~~~~~", /* 34 */
    "t.,,,,,,,,,,,,,.........==.......~~~~~~~~~~~~~~~", /* 35 */
    "TTTT,,,,,,,,,,,ffffff...==......~~~~~~~~~~~~~~~~", /* 36 */
    "tttt,,,,,,,,,,,ffffff...==......~~~~~~~~~~~~~~~~", /* 37 */
    "TTTT,,,,,,,,,,,ffffff...==.......~~~~~~~~~~~~~~~", /* 38 */
    "tttt,,,,,,,,,,,ffffff...==........~~~~~~~~~~~~~~", /* 39 */
    "T.TTTTTT,,,TTT,..TT.TT..==..TTTTT..~~~~~~~~~~~~~", /* 40 */
    "t.tttttt,,,ttt,..tt.tt..==..ttttt...~~~~~~~~~~~~", /* 41 */
    "TTTTTTTTTTTTTTTTTTTTTTTT==TTTTTTTTTTT~~~~~~~~~~~", /* 42 */
    "tttttttttttttttttttttttt==ttttttttttt~~~~~~~~~~~", /* 43 */
};

/* heights (0-3), stairs (^ v < >) and ledges (_): docs/ELEVATION.md */
static const char *const DREAMSPIRE_ELEV[] = {
    "222222222222222223333333333333332222222222222222", /*  0 */
    "222222222222222223333333333333332222222222222222", /*  1 */
    "222222222222222223333333333333332222222222222222", /*  2 */
    "222222222222222223333333333333332222222222222222", /*  3 */
    "222222222222222223333333333333332222222222222222", /*  4 */
    "222222222222222223333333333333332222222222222222", /*  5 */
    "222222222222222223333333333333332222222222222222", /*  6 */
    "222222222222222223333333333333332222222222222222", /*  7 */
    "222222222222222223333333333333332222222222222222", /*  8 */
    "222222222222222223333333333333332222222222222222", /*  9 */
    "22222222222222222222222^^22222222222222222222222", /* 10 */
    "222222222222222222222222222222222222222222222222", /* 11 */
    "222222222222222222222222222222222222222222222222", /* 12 */
    "11111111^11111111111111111111111111111^111111111", /* 13 */
    "111111111111111111111111111111111111111111111111", /* 14 */
    "111111111111111111111111111111111111111111111111", /* 15 */
    "111111111111111111111111111111111111111111111111", /* 16 */
    "111111111111112212222222222222222211111111111111", /* 17 */
    "111111111111112212222222222222222211111111111111", /* 18 */
    "111111111111112212222222222222222211111111111111", /* 19 */
    "1111111111111>2212222222222222222211111111111111", /* 20 */
    "1111111111111122122222222222222222<1111111111111", /* 21 */
    "111111111111112212222222222222222211111111111111", /* 22 */
    "111111111111112212222222222222222211111111111111", /* 23 */
    "111111111111112212222222222222222211111111111111", /* 24 */
    "111111111111111111110000^^0000111111111111111111", /* 25 */
    "111111111111111111110000^^0000111111111111111111", /* 26 */
    "111111111111111111110000000000111111111111110000", /* 27 */
    "111111111111111111110000000000111111111111110000", /* 28 */
    "00001111111111111111000000000000000__0000^000000", /* 29 */
    "000011111111111111110000000000000000000000000000", /* 30 */
    "0000000^000000000___0000000000000000000000000000", /* 31 */
    "000000000000000000000000000000000000000000000000", /* 32 */
    "000000000000000000000000000000000000000000000000", /* 33 */
    "000000000000000000000000000000000000000000000000", /* 34 */
    "000000000000000000000000000000000000000000000000", /* 35 */
    "000000000000000000000000000000000000000000000000", /* 36 */
    "000000000000000000000000000000000000000000000000", /* 37 */
    "000000000000000000000000000000000000000000000000", /* 38 */
    "000000000000000000000000000000000000000000000000", /* 39 */
    "000000000000000000000000000000000000000000000000", /* 40 */
    "000000000000000000000000000000000000000000000000", /* 41 */
    "000000000000000000000000000000000000000000000000", /* 42 */
    "000000000000000000000000000000000000000000000000", /* 43 */
};

static const ElevFeat DREAMSPIRE_FEATS[] = {
    EF(BRIDGE_V, 23, 13, 2, 4),  /* the Dream Bridge: the Grand Stair over, the lane under */
    EF(TUNNEL, 16, 17, 1, 8),    /* under the Lantern Terrace: lantern walk -> lane */
    EF(HIDDEN, 45, 10, 1, 2),    /* through the trees to the secret moon garden */
};
static const Stamp DREAMSPIRE_STAMPS[] = {
    STAMP(DR, MIRROR_HALL, 21, 3),  /* MIRROR HALL, door 24,7 */
    STAMP(DR, HEARTH, 3, 18),       /* SPIRE HEARTH HALL, door 5,21 */
    STAMP(DR, SHOP, 7, 24),         /* SPIRE SHOP, door 9,27 */
    STAMP(DR, LIBRARY, 36, 4),      /* the DUST LIBRARY, door 39,8 */
    STAMP(DR, TOWER, 5, 4),
    STAMP(DR, TOWER_ROSE, 11, 3),
    STAMP(DR, TOWER, 41, 16),
    STAMP(DR, HOUSE_ROSE, 28, 18),
    STAMP(DR, HOUSE, 35, 22),
};
static const DecorPlace DREAMSPIRE_DECOR[] = {
    DP(DREAM_STATUE, 20, 19), DP(SIGNPOST, 22, 39), DP(SIGNPOST, 35, 9), DP(SIGNPOST, 20, 8),
    DP(MOON_LANTERN, 22, 8), DP(MOON_LANTERN, 26, 8), DP(MOON_LANTERN, 22, 11), DP(MOON_LANTERN, 25, 11),
    DP(MOON_LANTERN, 22, 17), DP(MOON_LANTERN, 25, 17), DP(MOON_LANTERN, 18, 23), DP(MOON_LANTERN, 26, 23),
    DP(MOON_LANTERN, 23, 29), DP(MOON_LANTERN, 26, 29), DP(MOON_LANTERN, 12, 14), DP(MOON_LANTERN, 34, 14),
    DP(MOON_LANTERN, 40, 22), DP(MOON_LANTERN, 6, 22),
    DP(BENCH, 18, 20), DP(BENCH, 25, 21), DP(BENCH, 21, 28), DP(MOONSTONE, 44, 8),
    DP(PETALS, 11, 2), DP(PETALS, 30, 4), DP(PETALS, 30, 38), DP(PETALS, 9, 19), DP(PETALS, 18, 37),
    DP(PETALS, 45, 5), DP(MOONSTONE, 33, 30), DP(MOONSTONE, 46, 4), DP(MOONSTONE, 15, 33),
    DP(FLOAT_PAGES, 38, 3), DP(STANDING_MIRROR, 19, 5),
};

/* ================================================================ */
/*  MIRROR HALL                                                     */
/* ================================================================ */

static const char *const MIRROR_HALL_ROWS[] = {
    "MMMMMMMMMMMMMMMMMMMMM", /*  0 */
    "MmmmmMmmmmMmmmmMmmmmM", /*  1 */
    "M++++M+++*M++++M++++M", /*  2: the moon rooms: L1 | R1 (MASTER VESPER) */
    "M++++M++++M++++M++++M", /*  3 */
    "M*++++++++M+++++++++M", /*  4 */
    "M++++M++++M++++M++++M", /*  5 */
    "M++++M+++*M*+++M++++M", /*  6 */
    "MMMMMMMMMMMMMMMMMMMMM", /*  7 */
    "MmmmmMmmmmMmmmmMmmmmM", /*  8 */
    "M++++M+++*M*+++M++++M", /*  9: L2 | R2 */
    "M++++M++++M++++M++++M", /* 10 */
    "M+++++++++M+++++++++M", /* 11 */
    "M++++M++++M++++M++++M", /* 12 */
    "M*+++M++++M++++M+++*M", /* 13 */
    "MMMMMMMMMMMMMMMMMMMMM", /* 14 */
    "MmmmmMmmmmMmmmmMmmmmM", /* 15 */
    "M*++*M+++*M*+++M++++M", /* 16: L3 (the door) | R3 */
    "M++++M++++M++++M++++M", /* 17 */
    "M+++++++++M+++++++++M", /* 18 */
    "M++++M++++M++++M++++M", /* 19 */
    "M++++M+++*M*+++M++++M", /* 20 */
    "MMXMMMMMMMMMMMMMMMMMM", /* 21: the hall mat */
};
static const DecorPlace MIRROR_HALL_DECOR[] = {
    DP(STANDING_MIRROR, 3, 0), DP(STANDING_MIRROR, 7, 0), DP(STANDING_MIRROR, 13, 0),
    DP(STANDING_MIRROR, 17, 0), DP(STANDING_MIRROR, 4, 7), DP(STANDING_MIRROR, 16, 7),
    DP(MOONSTONE, 1, 9), DP(MOONSTONE, 19, 20), DP(MOONSTONE, 4, 2), DP(MOONSTONE, 19, 2),
    DP(MOON_LANTERN, 10, 7), DP(PETALS, 7, 4),
};
/* Six moon rooms in mirrored pairs, each split in two by a mirror wall with
 * one doorway. Switch k works the doorways of row k+1 as a mirror: it opens
 * the west room's doorway and closes the east room's (barrier 0x80 = starts
 * lowered). Star pads pair by arg across the rooms (test_puzzles prints the
 * solution; docs/handoff/puzzles.md). */
static const MapObj MIRROR_HALL_OBJS[] = {
    OBJ(BARRIER, 5, 4, 0), OBJ(BARRIER, 15, 4, 0x80),
    OBJ(BARRIER, 5, 11, 1), OBJ(BARRIER, 15, 11, 0x81),
    OBJ(BARRIER, 5, 18, 2), OBJ(BARRIER, 15, 18, 0x82),
    OBJ(SWITCH, 8, 17, 0), OBJ(SWITCH, 17, 9, 0), OBJ(SWITCH, 18, 19, 1), OBJ(SWITCH, 2, 6, 2),
    OBJ(PAD, 11, 6, 1), OBJ(PAD, 9, 2, 1),
    OBJ(PAD, 9, 20, 2), OBJ(PAD, 19, 13, 2),
    OBJ(PAD, 9, 16, 3), OBJ(PAD, 11, 9, 3),
    OBJ(PAD, 11, 16, 4), OBJ(PAD, 9, 6, 4),
    OBJ(PAD, 11, 20, 5), OBJ(PAD, 1, 13, 5),
    OBJ(PAD, 1, 16, 6), OBJ(PAD, 9, 9, 6),
    OBJ(PAD, 4, 16, 7), OBJ(PAD, 1, 4, 7),
};

/* ================================================================ */
/*  DUST LIBRARY                                                    */
/* ================================================================ */

static const char *const DUST_LIBRARY_ROWS[] = {
    "BBBBBBBBBBBBBBBBBBBBBBBB", /*  0 */
    "BbbbbbbbbbbbbbbbbbbbbbbB", /*  1 */
    "B______________________B", /*  2 */
    "B______________________B", /*  3 */
    "B______________________B", /*  4 */
    "B__BBBBBB______BBBBBB__B", /*  5 */
    "B__bbbbbb______bbbbbb__B", /*  6 */
    "B;;;;;;;;_;;;;_______;;B", /*  7 */
    "B;;;;;;;;_;;;;_______;;B", /*  8 */
    "B;;BBBBBB______BBBBBB;;B", /*  9 */
    "B;;bbbbbb______bbbbbb;;B", /* 10 */
    "B;;____________;;;;;;;;B", /* 11 */
    "B;;____________;;;;;;;;B", /* 12 */
    "B;;BBBBBB______BBBBBB;;B", /* 13 */
    "B;;bbbbbb______bbbbbb;;B", /* 14 */
    "B;;__________________;;B", /* 15 */
    "B;;__________________;;B", /* 16 */
    "B;;__________________;;B", /* 17 */
    "B______________________B", /* 18 */
    "B__________x___________B", /* 19 */
};
static const DecorPlace DUST_LIBRARY_DECOR[] = {
    DP(SCRIPT_PEDESTAL, 9, 2), DP(SCRIPT_PEDESTAL, 14, 2), DP(FLOAT_PAGES, 11, 5), DP(FLOAT_PAGES, 5, 11),
    DP(FLOAT_PAGES, 18, 15), DP(FLOAT_PAGES, 2, 4), DP(READING_DESK, 16, 17), DP(BOOK_PILE, 1, 18),
    DP(BOOK_PILE, 22, 2), DP(MOON_LANTERN, 9, 15), DP(MOON_LANTERN, 14, 15), DP(BOOKCASE, 1, 2),
    DP(BOOKCASE, 21, 4), DP(BOOK_PILE, 20, 8),
};
static const MapObj DUST_LIBRARY_OBJS[] = {
    OBJ(LEGEND, 11, 2, SP_SCRIPTORA),
};


/* ================================================================ */
/*  Hearth halls and shops (interior tileset)                       */
/* ================================================================ */

static const char *const CINDER_HEARTH_ROWS[] = {
    "WWnWWkWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    ":::<===>:::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const Stamp CINDER_HEARTH_STAMPS[] = { STAMP(I, RUG, 4, 6) };
static const DecorPlace CINDER_HEARTH_DECOR[] = {
    DP(PLANT, 0, 1), DP(LANTERN_RACK, 3, 1), DP(HEAL_MACHINE, 7, 1), DP(FIREPLACE, 9, 1), DP(PC, 1, 4),
    DP(PENNANT, 1, 0), DP(CALENDAR, 9, 0),
    DP(TABLE_ROUND, 8, 5), DP(CHAIR, 8, 4), DP(CHAIR, 9, 4), DP(TEA_SET, 10, 6),
    DP(KIN_BASKET, 0, 7), DP(SMALL_PLANT, 10, 7),
};

static const char *const CINDER_SHOP_ROWS[] = {
    "WWnWWkWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    "<==>:::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const DecorPlace CINDER_SHOP_DECOR[] = {
    DP(BARREL_IN, 0, 2), DP(SACKS_IN, 3, 2), DP(PENNANT, 1, 0),
    DP(SHOP_SHELF, 5, 1), DP(SHOP_SHELF, 7, 1), DP(LANTERN_RACK, 9, 1),
    DP(DISPLAY_CASE, 6, 5), DP(BARREL_IN, 9, 5), DP(SACKS_IN, 10, 5),
    DP(SMALL_PLANT, 0, 7), DP(SMALL_RUG, 5, 7),
};

static const char *const DREAM_HEARTH_ROWS[] = {
    "WWnWWpWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    ":::<===>:::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const Stamp DREAM_HEARTH_STAMPS[] = { STAMP(I, RUG, 4, 6) };
static const DecorPlace DREAM_HEARTH_DECOR[] = {
    DP(FLOWER_VASE, 0, 2), DP(LANTERN_RACK, 3, 1), DP(HEAL_MACHINE, 7, 1), DP(FLOOR_LAMP, 9, 1), DP(PC, 10, 1),
    DP(CALENDAR, 9, 0),
    DP(CUSHION, 1, 5), DP(CUSHION, 2, 6), DP(AQUARIUM, 9, 4), DP(KIN_BASKET, 8, 6), DP(KIN_BASKET, 10, 6),
    DP(PLANT, 0, 7),
};

static const char *const DREAM_SHOP_ROWS[] = {
    "WWnWWkWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    "<==>:::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const DecorPlace DREAM_SHOP_DECOR[] = {
    DP(BOOKSHELF_SMALL, 0, 1), DP(FLOWER_VASE, 3, 2), DP(PENNANT, 1, 0),
    DP(SHOP_SHELF, 5, 1), DP(SHOP_SHELF, 7, 1), DP(LANTERN_RACK, 9, 1),
    DP(DISPLAY_CASE, 6, 5), DP(GLOBE, 9, 5), DP(PLANT, 10, 6),
    DP(SMALL_PLANT, 0, 7), DP(SMALL_RUG, 5, 7),
};


/* ================================================================ */
/*  Wild kin                                                        */
/* ================================================================ */

static const WildSlot WILD_CINDER_ROAD[] = {
    { SP_SALAMBER, 20, 26, 30 }, { SP_STINGLET, 18, 26, 29 }, { SP_MAGNITICK, 16, 26, 30 },
    { SP_RIVETILLO, 14, 27, 30 }, { SP_CINDERUB, 10, 26, 29 }, { SP_FULGECKO, 10, 28, 30 },
    { SP_SCORCHION, 6, 30, 30, WHEN_NIGHT }, { SP_LODEHORN, 4, 30, 30 }, { SP_FOUNDRAKE, 2, 30, 30 },
};
static const WildSlot WILD_EMBER_TUNNEL[] = {
    { SP_SALAMBER, 18, 27, 31 }, { SP_RIVETILLO, 16, 27, 31 }, { SP_GOLEMIT, 14, 27, 30 },
    { SP_SQUEAKLE, 12, 27, 30 }, { SP_DIGGET, 12, 27, 30 }, { SP_LODEHORN, 8, 29, 32 },
    { SP_FORTADILLO, 6, 30, 32 }, { SP_MAGMAUL, 4, 30, 32 }, { SP_FOUNDRAKE, 4, 30, 32 },
};
static const WildSlot WILD_MOONVEIL[] = {
    { SP_DOZLOTH, 20, 38, 41 }, { SP_PUFFOWL, 14, 38, 40 }, { SP_MANDRAGOR, 12, 39, 42 },
    { SP_RADISHOO, 10, 38, 40, WHEN_DAY }, { SP_LUMOTH, 10, 39, 42, WHEN_NIGHT },
    { SP_SKYWISP, 8, 38, 41, WHEN_NIGHT }, { SP_TANUKETTLE, 6, 40, 42 },
    { SP_SOMNISLOTH, 4, 41, 42 }, { SP_QILUMEN, 1, 42, 42, WHEN_NIGHT },
};
static const WildSlot WILD_DREAMSPIRE[] = {
    { SP_DOZLOTH, 20, 39, 42, WHEN_DAY }, { SP_MANDRAGOR, 14, 40, 42 }, { SP_TANUKETTLE, 10, 40, 43 },
    { SP_LUMOTH, 16, 40, 43, WHEN_NIGHT }, { SP_SOMNISLOTH, 6, 41, 43 },
    { SP_HOOTLORD, 4, 42, 43, WHEN_NIGHT }, { SP_SLUMBAKU, 3, 41, 43, WHEN_NIGHT },
    { SP_QILUMEN, 1, 43, 43, WHEN_NIGHT },
};
static const WildSlot WILD_DUST_LIBRARY[] = {
    { SP_KETTLEKIN, 18, 39, 42 }, { SP_PARASOLE, 16, 39, 42 }, { SP_LUMOTH, 14, 39, 42 },
    { SP_WEBBIT, 12, 39, 41 }, { SP_SQUEAKLE, 10, 39, 41 }, { SP_WICKLET, 4, 40, 43 },
    { SP_LAMPJINN, 3, 41, 43 },
};

/* Long-route additions: append-only map IDs; gate overlays arrive with E5. */
static const char *const CINDER_CROSSING_ROWS[] = {
    "TTTTTT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTTttt~~~~tttttttttttttttttttttttttttTTttttttttttttttTttTTTT", /*  1 */
    "TTT...~~~~...........................TT..............T..TTTT", /*  2 */
    "TTTTT~~~~~~.......................TTTTT.............TTTTTTTT", /*  3 */
    "TTTTT.~~~~~......,,,............TTTTTTT.............tTTTTTTT", /*  4 */
    "TTTTTT~~~~~......,,,,...........tttttttt,,...........tTTTTTT", /*  5 */
    "TTTTTT~~~~~......,,,,,,,,..====================,,....,TTTTTT", /*  6 */
    "TTTTtt~~~~.......,,,,,=========================,,,.,,,ttttTT", /*  7 */
    "TTTT..~~~~.......,,,,,=======...d.....,,,,,,,==..,.,,,,,,.TT", /*  8 */
    "TTtt..~~~~.......,,,,.==.............,,,,,,..==....,,,,...TT", /*  9 */
    "TT....~~~~............==.....................==...........TT", /* 10 */
    "TT....~~~~............==.....................==...........TT", /* 11 */
    "TT....~~~~........======.....................==...........TT", /* 12 */
    "TT...~~~~~....==========:...:....::::........==......D....TT", /* 13 */
    "TT...~~~~~....======~~~~:::::...:::::........==......d....TT", /* 14 */
    "TT...~~~~~~...==..:~~~~~::::...::::::.......===...........TT", /* 15 */
    "TT...~~~~~~...==...~~~~~::yy...:::::::......===.D.........TT", /* 16 */
    "TT....~~~~....==....::~::::.......::........==..d.........TT", /* 17 */
    "TT....~~~~....==......:::::.................==............TT", /* 18 */
    "tt....~~~~....==.......====================.==.....,,,....tt", /* 19 */
    "======~~~~==================================================", /* 20 */
    "======~~~~===============...==..........====================", /* 21 */
    "TT....~~~~..................==..................,,,,,===,.TT", /* 22 */
    "TT....~~~~..................==................D.,,,,,,===.TT", /* 23 */
    "TT....~~~~..................==................dy.,,..,===.TT", /* 24 */
    "TT....~~~~..................==..................78889..==.TT", /* 25 */
    "TT...~~~~~........,,,,,,,,,,====....,...........45556y===.TT", /* 26 */
    "TT...~~~~~.......,,,,,,,,,,:=======,,,,.,.......45556y===.TT", /* 27 */
    "TTT..~~~~~......,,,,,,,,,,,:::===============...12223.==TTTT", /* 28 */
    "TTTT.~~~~~......,,,,D,,,,,,:::,,,=============.......===TTTT", /* 29 */
    "TTTTT~~~~~..........d,,,,,:::::,,,,,,,,,,..====......===TTTT", /* 30 */
    "TTTTTT~~~~...........,,,,:::::::::,,,,,,,,..===========.TTTT", /* 31 */
    "TTTTTT~~~~~..............::::..:.............==========.TTTT", /* 32 */
    "TTTTTT~~~~..............................................TTTT", /* 33 */
    "TTTTTT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /* 34 */
    "tttttt~~~~tttttttttttttttttttttttttttttttttttttttttttttttttt", /* 35 */
};

static const char *const CINDER_CROSSING_ELEV[] = {
    "000000000000000000000000000000000000000000000000000000000000", /*  0 */
    "000000000000000000000000000000000000000000000000000000000000", /*  1 */
    "000000000000001111111111111111111111111111111111111111111000", /*  2 */
    "000000000000001111111111111111111111111111111111111111111000", /*  3 */
    "000000000000001111111111111111111111111111111111111111111000", /*  4 */
    "000000000000001111111111111111111111111111111111111111111000", /*  5 */
    "000000000000001111111111111111111111111111111111111111111000", /*  6 */
    "000000000000001111111111111111111111111111111111111111111000", /*  7 */
    "000000000000001111111111111111111111111111111111111111111000", /*  8 */
    "000000000000001111111111111111111111111111111111111111111000", /*  9 */
    "000000000000001111111111111111111111111111111111111111111000", /* 10 */
    "00000000000000000___00^^00000000____000000000^^000___0000000", /* 11 */
    "000000000000000000000000000000000000000000000000000000000000", /* 12 */
    "000000000000000000000000000000000000000000000000000000000000", /* 13 */
    "000000000000000000000000000000000000000000000000000000000000", /* 14 */
    "000000000000000000000000000000000000000000000000000000000000", /* 15 */
    "000000000000000000000000000000000000000000000000000000000000", /* 16 */
    "000000000000000000000000000000000000000000000000000000000000", /* 17 */
    "000000000000000000000000000000000000000000000000000000000000", /* 18 */
    "000000000000000000000000000000000000000000000000000000000000", /* 19 */
    "000000000000000000000000000000000000000000000000000000000000", /* 20 */
    "000000000000000000000000000000000000000000000000000000000000", /* 21 */
    "000000000000000000000000000000000000000000000000000000000000", /* 22 */
    "000000000000000000000000000000000000000000000000000000000000", /* 23 */
    "000000000000000000000000000000000000000000000000000000000000", /* 24 */
    "0000000000000001111111111111vv111111111111100000000000000000", /* 25 */
    "000000000000000111111111111111111111111111100000000000000000", /* 26 */
    "000000000000000111111111111111111111111111100000000000000000", /* 27 */
    "0000000000000001111111111111111111111111111<0000000000000000", /* 28 */
    "000000000000000111111111111111111111111111100000000000000000", /* 29 */
    "000000000000000111111111111111111111111111100000000000000000", /* 30 */
    "000000000000000111111111111111111111111111100000000000000000", /* 31 */
    "000000000000000111111111111111111111111111100000000000000000", /* 32 */
    "000000000000000111111111111111111111111111100000000000000000", /* 33 */
    "000000000000000000000000000000000000000000000000000000000000", /* 34 */
    "000000000000000000000000000000000000000000000000000000000000", /* 35 */
};

static const char *const RAILHEAD_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTTTTtttttttttttttttttttttttttttttTTTtTT", /*  1 */
    "TTTTT.............................TTT.TT", /*  2 */
    "TTTTT.............................TTTTTT", /*  3 */
    "TTTTTT............................TTTTTT", /*  4 */
    "TTTTTTrrrrrrrrrrrrrrrrrrrrrrrrrrr.TTTTTT", /*  5 */
    "TTTTttrrrrrrrrrrrrrrrrrrrrrrrrrrr.tTTtTT", /*  6 */
    "TTtt..rrrrrrrrrrrrrrrrrrrrrrr.CCCCCtt.TT", /*  7 */
    "TT............................CCxCC...TT", /*  8 */
    "TT............................C...C...TT", /*  9 */
    "TT....#####...########..#####.C..CC...TT", /* 10 */
    "TT....#####...########..#####.C..CC...TT", /* 11 */
    "TT....####==..########..#==##.........TT", /* 12 */
    "TT....####==..########..#==##.........TT", /* 13 */
    "TT....####==..########..===##.........TT", /* 14 */
    "TT........==............===...........TT", /* 15 */
    "TT........=========================...TT", /* 16 */
    "TT........==............==.........D..TT", /* 17 */
    "TT........==.......................d..TT", /* 18 */
    "tt........==..........................tt", /* 19 */
    "========================================", /* 20 */
    "========================================", /* 21 */
    "TT.........=====....::::.........===..TT", /* 22 */
    "TT..........======..::::.~~~~...====..TT", /* 23 */
    "TT............======::::~~~~....===..TTT", /* 24 */
    "TTTTTTTTT.D.....=======..~~===...=TTTTTT", /* 25 */
    "TTTTTTTTt.d.......================TTTTTT", /* 26 */
    "TTTTTTTT.............========....TTTTTTT", /* 27 */
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /* 28 */
    "tttttttttttttttttttttttttttttttttttttttt", /* 29 */
};

static const char *const RAILHEAD_ELEV[] = {
    "0000000000000000000000000000000000000000", /*  0 */
    "0000000000000000000000000000000000000000", /*  1 */
    "0000111111111111111111111111111111111000", /*  2 */
    "0000111111111111111111111111111111111000", /*  3 */
    "0000111111111111111111111111111111111000", /*  4 */
    "0000111111111111111111111111111111111000", /*  5 */
    "0000111111111111111111111111111111111000", /*  6 */
    "0000111111111111111111111111111111111000", /*  7 */
    "0000111111111111111111111111111111111000", /*  8 */
    "0000111111111111111111111111111111111000", /*  9 */
    "0000111111111111111111111111111111111000", /* 10 */
    "0000111111111111111111111111111111111000", /* 11 */
    "0000111111111111111111111111111111111000", /* 12 */
    "0000111111111111111111111111111111111000", /* 13 */
    "0000111111111111111111111111111111111000", /* 14 */
    "000000__00^^000___000000^^000___00000000", /* 15 */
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
};

static const char *const MISTFEN_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTT==TTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTTTTTTttttttttttttttttt==tttttttttttttTTTttttTT", /*  1 */
    "TTTTTTT.................==.............TTT....TT", /*  2 */
    "TTTTTTTT................==........~~...TTTT..TTT", /*  3 */
    "TTTTTTTTTT..............==.....~~~~~..TTTTTTTTTT", /*  4 */
    "TTTTTTTTTTT.............==.....~~~~~..TTTTTTTTTT", /*  5 */
    "TTtTTTtttttff.ffff......==...~~~~~~~~.tTTTTTTTTT", /*  6 */
    "TT.ttt...fffffffff......==...~~~~~~~~~.TTTTTttTT", /*  7 */
    "TT......fffffffff.......===.....~~~~~..TTTTt..TT", /*  8 */
    "TT........ffff...======.===.......TT...tttt...TT", /*  9 */
    "TT.........fffff......==.==......TTTT.........TT", /* 10 */
    "TT..........fff........====......TTTTTT.......TT", /* 11 */
    "TT....,...............fff==......TTTTTt.......TT", /* 12 */
    "TT...,,......====...fffff==......Ttttt........TT", /* 13 */
    "TT....,.........======fff===fff..t,,,..,,,,...TT", /* 14 */
    "TT....,,,,,,........f===f===fff..,,,,,,,,,,,,.TT", /* 15 */
    "TT...,,,,,,,,.......fffff===ff....,,,,,,,,,,,,TT", /* 16 */
    "TT..,,,,,,,,,,~.....fffff========..,,,,,,,,,,.TT", /* 17 */
    "TT...,,,,.,,,~~~~~..fff..===....=======,,,,...TT", /* 18 */
    "TT...,,,,.~~~~~~~~~......==.........,,,,,,....TT", /* 19 */
    "TTTTTTTTT.~~~~~~~~......===.........,,,,,,....TT", /* 20 */
    "TTTTTTTTTT~~~~~~~~......===...........,,,,....TT", /* 21 */
    "TTtTTTTTTt.~~~~~~.......==..............,...TTTT", /* 22 */
    "TT.TTTTtt...~~~~~.......................TTTTTTTT", /* 23 */
    "TT.TTTT.....~~~~~...####==####..........TTTTTTTT", /* 24 */
    "TT.tTTT......~~~~...####==####..........TTTTTTTT", /* 25 */
    "TT..ttt,,...........####==####..........TTTTTTTT", /* 26 */
    "TT...,,,,,..........####==####..........ttTTTTTT", /* 27 */
    "TT..,,,,,,,,,,,,........==.........~~.....tTTTTT", /* 28 */
    "TT..,,,,,,,,,,,,........==........~~~......tTtTT", /* 29 */
    "TT...,,,,===,,,.........==.......~~~~~......t.TT", /* 30 */
    "TT....,,,,,=====........==....~~~~~~~~.....,,.TT", /* 31 */
    "TT....,,,,,,,..============...~~~~~~~~...,,,,.TT", /* 32 */
    "TT...,,,,,,,............===....~~~~~~~,,,,,,,.TT", /* 33 */
    "TT...,,,,,..TT...........==....~~~~~~~,,,,,,,.TT", /* 34 */
    "TT..........TTTTT........===...~~~~~~~,,,,,,..TT", /* 35 */
    "TT..........TTTTTT.......===...~~~~~~~,,,,,,..TT", /* 36 */
    "TT..........TTTTTt........===.....~~~~,,,,,,,.TT", /* 37 */
    "TT..........tTTtt........f===......~~,,,,,,,..TT", /* 38 */
    "TT.........~.tt..........ff===fff......,,,,,..TT", /* 39 */
    "TT........~~~~...........ff==============,,...TT", /* 40 */
    "TT........~~~~~...........ff===ffff,,...,,,...TT", /* 41 */
    "TT.......~~~~~~~,,,,......ff===fff,,,.........TT", /* 42 */
    "TT.......~~~~~~~,,,,,,....f====f.,,,,,....TT..TT", /* 43 */
    "TT....TTTT~~~,,.,,,,,.....====f,,,,,,,,,..TTT.TT", /* 44 */
    "TT..TTTTTT.,,,,=====.========..,,,,,,,,,..TTTTTT", /* 45 */
    "TT.TTTTTTT..,,,,,,,,.,.ff===f..,,,,,,,,,TTTTTTTT", /* 46 */
    "TTTTTTTTTT.....,,,,f.ffff===ff.,,,,.,,,TTTTTTTTT", /* 47 */
    "TTTTTTTTTTT.......fffffff==f..........,TTTTTTTTT", /* 48 */
    "TTtttTTTTTT..........fff===ff..........tTTTTTTTT", /* 49 */
    "TT...tTTTtt...........ff===ff...........ttttttTT", /* 50 */
    "tt....ttt...............==....................tt", /* 51 */
    "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", /* 52 */
    "cccccccccccccccccccccccccccccccccccccccccccccccc", /* 53 */
    "cccccccccccccccccccccccccccccccccccccccccccccccc", /* 54 */
    "TT......................==....................TT", /* 55 */
    "TT......................==....................TT", /* 56 */
    "TT......................==....................TT", /* 57 */
    "TTTTTTTTTTTTTTTTTTTT...T==TTTTTTTTTTTTTTTTTTTTTT", /* 58 */
    "tttttttttttttttttttttttt==tttttttttttttttttttttt", /* 59 */
};

static const char *const MISTFEN_ELEV[] = {
    "000000000000000000000000000000000000000000000000", /*  0 */
    "000000000000000000000000000000000000000000000000", /*  1 */
    "000000000000000000000000000000000000000000000000", /*  2 */
    "000000000000000000000000000000000000000000000000", /*  3 */
    "000000011111111111111000000000000000000000000000", /*  4 */
    "000000011111111111111000000000000000000000000000", /*  5 */
    "000000011111111111111000000000000000000000000000", /*  6 */
    "000000011111111111111000000000000000000000000000", /*  7 */
    "000000011111111111111000000000000000000000000000", /*  8 */
    "000000011111111111111<00000000000000000000000000", /*  9 */
    "000000011111111111111000000000000000000000000000", /* 10 */
    "000000011111111111111000000000000000000000000000", /* 11 */
    "000000011111111111111000000000000000000000000000", /* 12 */
    "000000000__00^^00__00000000000000000000000000000", /* 13 */
    "000000000000000000000000000000000000000000000000", /* 14 */
    "000000000000000000000000000000000000000000000000", /* 15 */
    "000000000000000000000000000000000000000000000000", /* 16 */
    "000000000000000000000000000000000000000000000000", /* 17 */
    "000000000000000000000000000000000000000000000000", /* 18 */
    "000000000000000000000000000000000000000000000000", /* 19 */
    "000000000000000000000000000000000000000000000000", /* 20 */
    "000000000000000000111111vv1111110000000000000000", /* 21 */
    "000000000000000000111111111111110000000000000000", /* 22 */
    "000000000000000000111111111111110000000000000000", /* 23 */
    "000000000000000000111111111111110000000000000000", /* 24 */
    "000000000000000000111111111111110000000000000000", /* 25 */
    "000000000000000000111111111111110000000000000000", /* 26 */
    "000000000000000000111111111111110000000000000000", /* 27 */
    "00000000000000000000__00^^00__000000000000000000", /* 28 */
    "000000000000000000000000000000000000000000000000", /* 29 */
    "000000000000000000000000000000000000000000000000", /* 30 */
    "000000000000000000000000000000000000000000000000", /* 31 */
    "000000000000000000000000000000000000000000000000", /* 32 */
    "000000000000000000000000000000000000000000000000", /* 33 */
    "000000000000000000000000000000000000000000000000", /* 34 */
    "000000000000000000000000000000000000000000000000", /* 35 */
    "000000000000000000000000000000000000000000000000", /* 36 */
    "000000000000000000000000000000000000000000000000", /* 37 */
    "000000000000000000000000000000000000000000000000", /* 38 */
    "000000000000000000000000000000000000000000000000", /* 39 */
    "000000000000000000000000000000000000000000000000", /* 40 */
    "000000000000000000000000000000000000000000000000", /* 41 */
    "000000000000000000000000000000000000000000000000", /* 42 */
    "000000000000000000000000000000000000000000000000", /* 43 */
    "000000000000000000000000000000000000000000000000", /* 44 */
    "000000000000000000000000000000000000000000000000", /* 45 */
    "000000000000000000000000000000000000000000000000", /* 46 */
    "000000000000000000000000000000000000000000000000", /* 47 */
    "000000000000000000000000000000000000000000000000", /* 48 */
    "000000000000000000000000000000000000000000000000", /* 49 */
    "000000000000000000000000000000000000000000000000", /* 50 */
    "000000000000000000000000000000000000000000000000", /* 51 */
    "000000000000000000000000000000000000000000000000", /* 52 */
    "000000000000000000000000000000000000000000000000", /* 53 */
    "000000000000000000000000000000000000000000000000", /* 54 */
    "000000000000000000000000000000000000000000000000", /* 55 */
    "000000000000000000000000000000000000000000000000", /* 56 */
    "000000000000000000000000000000000000000000000000", /* 57 */
    "000000000000000000000000000000000000000000000000", /* 58 */
    "000000000000000000000000000000000000000000000000", /* 59 */
};

static const char *const RAILHEAD_SHAFT_ROWS[] = {
    "MMMMMMMMMMMMMMMMMMMM", /*  0 */
    "M__________________M", /*  1 */
    "M__________________M", /*  2 */
    "M_;____;____;____;_M", /*  3 */
    "M_____;____;____;__M", /*  4 */
    "M____;____;____;___M", /*  5 */
    "M___;____;____;____M", /*  6 */
    "M__;____;____;_____M", /*  7 */
    "M_;____;____;____;_M", /*  8 */
    "M_____;____;____;__M", /*  9 */
    "M____;____;____;___M", /* 10 */
    "M___;____;____;____M", /* 11 */
    "M__;____;____;_____M", /* 12 */
    "M__________________M", /* 13 */
    "MMMMMMMMMxxMMMMMMMMM", /* 14 */
};

static const char *const RAILHEAD_BUNK_ROWS[] = {
    "WWnWWkWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const char *const RAILHEAD_OFFICE_ROWS[] = {
    "WWnWWkWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const char *const PILGRIM_REST_ROWS[] = {
    "WWnWWkWWnWWWW",
    "wwwwwwwwwwwww",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    "::::::D::::::",
};

static const DecorPlace CINDER_CROSSING_DECOR[] = {
    DP(SIGNPOST, 3, 18), DP(BRAZIER, 5, 19), DP(BRAZIER, 10, 19), DP(BRAZIER, 21, 10),
    DP(BRAZIER, 24, 10), DP(BRAZIER, 44, 10), DP(BRAZIER, 47, 10), DP(STEAM_VENT, 19, 13),
    DP(STEAM_VENT, 25, 15), DP(STEAM_VENT, 34, 17), DP(STEAM_VENT, 47, 26), DP(STEAM_VENT, 53, 25),
    DP(SMOKE, 49, 24), DP(SMOKE, 51, 24), DP(OBSIDIAN, 38, 10), DP(OBSIDIAN, 15, 22),
    DP(OBSIDIAN, 33, 26), DP(OBSIDIAN, 54, 14), DP(EMBER_ROCK, 48, 13), DP(EMBER_ROCK, 28, 8),
    DP(EMBER_ROCK, 19, 27), DP(EMBER_ROCK, 46, 30), DP(LANTERN_POST, 13, 18), DP(LANTERN_POST, 37, 18),
    DP(LANTERN_POST, 55, 19), DP(LANTERN_POST, 27, 24), DP(CAMPFIRE, 53, 32), DP(WOODPILE, 55, 32),
    DP(BENCH, 28, 12), DP(BENCH, 17, 19), DP(COAL_PILE, 41, 16), DP(CRATE, 13, 14),
    DP(BARREL, 12, 15), DP(WATER_TROUGH, 25, 12), DP(SALAMANDER_STATUE, 33, 6),
};
static const DecorPlace RAILHEAD_DECOR[] = {
    DP(SIGNPOST, 3, 18), DP(LAVA_ORE_CART, 25, 7), DP(LAVA_ORE_CART, 12, 6), DP(LAVA_ORE_CART, 18, 5),
    DP(COAL_PILE, 29, 10), DP(COAL_PILE, 7, 8), DP(COAL_PILE, 21, 8), DP(TOOL_RACK, 15, 10),
    DP(FORGE_ANVIL, 18, 12), DP(BRAZIER, 9, 14), DP(BRAZIER, 12, 14), DP(BRAZIER, 23, 14),
    DP(BRAZIER, 26, 14), DP(BRAZIER, 14, 19), DP(BRAZIER, 22, 19), DP(CAMPFIRE, 14, 12),
    DP(WOODPILE, 7, 13), DP(WOODPILE, 30, 17), DP(LANTERN_POST, 6, 19), DP(LANTERN_POST, 33, 19),
    DP(LANTERN_POST, 16, 22), DP(LANTERN_POST, 29, 22), DP(CRATE_STACK, 5, 11), DP(BARREL, 6, 13),
    DP(SACKS, 28, 13), DP(CRATE, 22, 13), DP(BENCH, 15, 17), DP(BENCH, 28, 17),
    DP(WATER_TROUGH, 22, 23), DP(STEAM_VENT, 25, 24), DP(SMOKE, 26, 23), DP(OBSIDIAN, 34, 12),
    DP(EMBER_ROCK, 33, 27), DP(FENCE, 14, 26), DP(FENCE, 15, 26), DP(FENCE_END, 16, 26),
};
static const DecorPlace MISTFEN_DECOR[] = {
    DP(SIGNPOST, 21, 57), DP(MOON_LANTERN, 22, 55), DP(MOON_LANTERN, 26, 50), DP(MOON_LANTERN, 23, 34),
    DP(MOON_LANTERN, 23, 27), DP(MOON_LANTERN, 26, 27), DP(MOON_LANTERN, 23, 20), DP(MOON_LANTERN, 26, 20),
    DP(MOON_LANTERN, 12, 12), DP(MOON_LANTERN, 15, 12), DP(MOON_LANTERN, 28, 41), DP(MOON_LANTERN, 23, 4),
    DP(DREAM_STATUE, 24, 24), DP(DREAM_STATUE, 12, 6), DP(STANDING_MIRROR, 20, 25), DP(STANDING_MIRROR, 29, 25),
    DP(MOONSTONE, 25, 27), DP(MOONSTONE, 18, 17), DP(MOONSTONE, 32, 26), DP(MOONSTONE, 17, 7),
    DP(MOONSTONE, 33, 42), DP(MOONSTONE, 21, 49), DP(MOONSTONE, 38, 13), DP(FLOAT_PAGES, 28, 36),
    DP(FLOAT_PAGES, 18, 22), DP(FLOAT_PAGES, 16, 11), DP(BENCH, 21, 26), DP(BENCH, 27, 42),
    DP(BENCH, 10, 8), DP(BENCH, 27, 13), DP(LANTERN_POST, 26, 56), DP(LANTERN_POST, 22, 40),
    DP(LANTERN_POST, 27, 15), DP(PETALS, 29, 18), DP(PETALS, 19, 34), DP(PETALS, 26, 48),
    DP(PETALS, 15, 10), DP(PETALS, 34, 21), DP(PETALS, 22, 12), DP(PETALS, 27, 30),
    DP(FENCE, 31, 38), DP(FENCE, 32, 38), DP(FENCE_END, 33, 38), DP(BARREL, 32, 41),
    DP(CRATE, 32, 42),
};
static const MapObj CINDER_CROSSING_OBJS[] = { OBJ(BERRY, 45, 29, 0) };
static const MapObj RAILHEAD_OBJS[] = { OBJ(BOULDER, 32, 9, 0), OBJ(LADDER, 32, 8, 0),
    OBJ(LADDER, 8, 12, 0), OBJ(LADDER, 26, 12, 0), OBJ(BERRY, 7, 23, 1) };
static const MapObj MISTFEN_OBJS[] = { OBJ(BERRY, 40, 29, 2), OBJ(LADDER, 30, 40, 0) };
static const DecorPlace RAILHEAD_SHAFT_DECOR[] = {
    DP(SIGNPOST, 8, 2), DP(SIGNPOST, 2, 9), DP(BRAZIER, 8, 12), DP(BRAZIER, 11, 12),
    DP(BRAZIER, 7, 5), DP(BRAZIER, 13, 5), DP(OBSIDIAN, 3, 2), DP(OBSIDIAN, 16, 2),
    DP(OBSIDIAN, 16, 11), DP(EMBER_ROCK, 4, 12), DP(EMBER_ROCK, 15, 7), DP(LAVA_ORE_CART, 17, 4),
    DP(COAL_PILE, 17, 12), DP(COAL_PILE, 2, 4), DP(CRATE, 3, 6), DP(BARREL, 17, 9),
    DP(STEAM_VENT, 14, 2),
};
static const MapObj RAILHEAD_SHAFT_OBJS[] = { OBJ(LEGEND, 10, 5, SP_FOUNDRAKE),
    OBJ(LADDER, 11, 3, 0), OBJ(LADDER, 4, 9, 0) };

/* The bridge project restores a walkable deck across the river. */
static const char *const CINDER_BRIDGE_REPAIRED[] = { "====", "====" };
static const MapPatch CINDER_CROSSING_PATCHES[] = {
    { .flag = FLAG_PROJECT_CINDER_BRIDGE, .x = 6, .y = 20, .w = 4, .h = 2,
      .rows = CINDER_BRIDGE_REPAIRED },
};
/* Foreman's finished road apron is setts, north of the through road. */
static const char *const RAILHEAD_BRIDGE_APRON[] = { "##=##", "##=##" };
static const MapPatch RAILHEAD_PROJECT_PATCHES[] = {
    { .flag = FLAG_PROJECT_CINDER_BRIDGE, .x = 24, .y = 18, .w = 5, .h = 2,
      .rows = RAILHEAD_BRIDGE_APRON },
};
static const char *const MISTFEN_FOG_PASSAGE[] = { "==", "==", "==" };
static const MapPatch MISTFEN_PATCHES[] = {
    { .flag = FLAG_LANTERN_CREST, .x = 24, .y = 52, .w = 2, .h = 3,
      .rows = MISTFEN_FOG_PASSAGE },
};


static const WildSlot WILD_CROSSING[] = {
    { SP_SALAMBER, 20, 24, 28 }, { SP_STINGLET, 15, 24, 28 },
    { SP_FULGECKO, 10, 24, 28 }, { SP_MAGNITICK, 15, 24, 28 },
    { SP_RAMBLET, 15, 24, 28 }, { SP_CINDERUB, 10, 24, 28, WHEN_DAY },
    { SP_SCORCHION, 5, 24, 28, WHEN_NIGHT },
};
static const WildSlot WILD_CROSSING_WATER[] = {
    { SP_PEBBOTTER, 52, 25, 29 }, { SP_TORRENTTER, 45, 25, 29 },
    { SP_KOIRIN, 3, 27, 29 },
};
static const WildSlot WILD_MISTFEN[] = {
    { SP_MANDRAGOR, 15, 37, 41 }, { SP_DOZLOTH, 15, 37, 41, WHEN_DAY },
    { SP_LUMOTH, 15, 37, 41, WHEN_NIGHT }, { SP_WISPIRE, 10, 37, 41, WHEN_NIGHT },
    { SP_BOGSHAMBLE, 10, 37, 41 }, { SP_MUDDLE, 15, 37, 41 },
    { SP_WICKLET, 5, 37, 41, WHEN_NIGHT }, { SP_SOMNISLOTH, 5, 37, 41 },
};

static const MapObj CINDER_ROAD_ROUTE_OBJS[] = { OBJ(BERRY, 33, 27, 3) };

/* The elevated iron span rides one level above real impassable lava. */
static const char *const EMBER_SPAN_ROWS[] = {
    "MMMMMMMMMMMMMMMMMMMMMMMM", /*  0 */
    "MMMMMMMMM______MMMMMMMMM", /*  1 */
    "MMMMMMM__________MMMMMMM", /*  2 */
    "MMMMM_;__________;_MMMMM", /*  3 */
    "MMMM__;__________;__MMMM", /*  4 */
    "MMMMM______________MMMMM", /*  5 */
    "MMMMMMMM________MMMMMMMM", /*  6 */
    "M5555555555555555555555M", /*  7 */
    "M5555555555555555555555M", /*  8 */
    "M5555555555555555555555M", /*  9 */
    "MMMMMMMM________MMMMMMMM", /* 10 */
    "MMMMM______________MMMMM", /* 11 */
    "MMMM__;__________;__MMMM", /* 12 */
    "MMMMM_;__________;_MMMMM", /* 13 */
    "MMMMMMM__________MMMMMMM", /* 14 */
    "MMMMMMMMM______MMMMMMMMM", /* 15 */
    "MMMMMMMMMM____MMMMMMMMMM", /* 16 */
    "MMMMMMMMMMMMMMMMMMMMMMMM", /* 17 */
};
static const char *const EMBER_SPAN_ELEV[] = {
    "111111111111111111111111", /*  0 */
    "111111111111111111111111", /*  1 */
    "111111111111111111111111", /*  2 */
    "111111111111111111111111", /*  3 */
    "111111111111111111111111", /*  4 */
    "111111111111111111111111", /*  5 */
    "111111111111111111111111", /*  6 */
    "000000000000000000000000", /*  7 */
    "000000000000000000000000", /*  8 */
    "000000000000000000000000", /*  9 */
    "111111111111111111111111", /* 10 */
    "111111111111111111111111", /* 11 */
    "111111111111111111111111", /* 12 */
    "111111111111111111111111", /* 13 */
    "111111111111111111111111", /* 14 */
    "111111111111111111111111", /* 15 */
    "111111111111111111111111", /* 16 */
    "111111111111111111111111", /* 17 */
};
static const ElevFeat EMBER_SPAN_FEATS[] = { EF(BRIDGE_V, 11, 7, 2, 3) };

static const char *const COOLING_CHAMBER_ROWS[] = {
    "MMMMMMMMMMMMMMMMMMMM", /*  0 */
    "MMMMMMMM____MMMMMMMM", /*  1 */
    "MMMMMM________MMMMMM", /*  2 */
    "MMMMM__________MMMMM", /*  3 */
    "MMMM;___________MMMM", /*  4 */
    "MMM____________;_MMM", /*  5 */
    "MMM______________MMM", /*  6 */
    "M555555555555555555M", /*  7 */
    "MMM______________MMM", /*  8 */
    "MMM______________MMM", /*  9 */
    "MMM______________MMM", /* 10 */
    "MMMM_;________;_MMMM", /* 11 */
    "MMMMMM________MMMMMM", /* 12 */
    "MMMMMMMM____MMMMMMMM", /* 13 */
    "MMMMMMMMMMMMMMMMMMMM", /* 14 */
};
/* The only crossing is basalt after both sluices are set; molten tiles stay solid. */
static const DecorPlace COOLING_CHAMBER_DECOR[] = {
    DP(FORGE_ANVIL, 5, 10), DP(TOOL_RACK, 14, 10), DP(OBSIDIAN, 4, 4),
    DP(SIGNPOST, 7, 11), DP(SIGNPOST, 16, 5),
};
static const char *const COOLING_CROSSING[] = { "##" };
static const MapPatch COOLING_CHAMBER_PATCHES[] = {
    { .flag = FLAG_EMBER_COOLED, .x = 9, .y = 7, .w = 2, .h = 1, .rows = COOLING_CROSSING },
};

static const DecorPlace EMBER_SPAN_DECOR[] = {
    DP(SIGNPOST, 8, 12), DP(BRAZIER, 9, 6), DP(BRAZIER, 14, 6), DP(BRAZIER, 9, 10),
    DP(BRAZIER, 14, 10), DP(OBSIDIAN, 6, 4), DP(OBSIDIAN, 17, 4), DP(OBSIDIAN, 6, 12),
    DP(OBSIDIAN, 17, 12), DP(EMBER_ROCK, 8, 3), DP(EMBER_ROCK, 15, 3), DP(EMBER_ROCK, 15, 13),
    DP(COAL_PILE, 7, 5), DP(COAL_PILE, 16, 11), DP(STEAM_VENT, 17, 5), DP(STEAM_VENT, 6, 11),
};
static const MapObj EMBER_SPAN_OBJS[] = {
    OBJ(LADDER, 11, 1, 0), OBJ(LADDER, 11, 16, 0),
};
static const MapObj COOLING_CHAMBER_OBJS[] = {
    OBJ(LADDER, 9, 1, 0), OBJ(LADDER, 9, 13, 0), OBJ(LADDER, 15, 3, 0),
};
