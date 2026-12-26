/*
 * world/grim/data.h -- the Ashen March (W-GRIM): ASHEN FIELDS, GRAVEWOOD,
 * DUSKMERE and its interiors, the LANTERN CRYPT (the LANTERN Hall), THE
 * OSSUARY (two floors) and the BONE THRONE.
 *
 * Edges (docs/EXPANSION.md 9): ASHEN FIELDS north opens at x 20-21 into
 * COPPERLINE ROAD; ASHEN FIELDS east <-> GRAVEWOOD west and GRAVEWOOD
 * east <-> DUSKMERE west open at y 20-21. The OSSUARY has no door: the gate
 * warden in DUSKMERE lets crest-holders in (scripts.c).
 *
 * 'grim' legend (tools/tilesets/ts_grim.py):
 *   . ash   , dead grass (wild)   : scorch   e embers   # cobbles   = ash road
 *   ~ black water   g grave soil   b dead bracken (wild)   m peat mud
 *   M moss   r reeds (wild)   d boardwalk   T/t dead oak   P/p charred pine
 *   Y/y swamp cypress   L [ ] ash ledges   C/c crag
 * 'crypt' legend (tools/tilesets/ts_crypt.py):
 *   (space) void   W wall top   w wall   n niche   o bone wall   v wisp crack
 *   . flagstones   : dusty flags   , bone dust (wild)   # maze block
 *   % FAKE block (walkable)   _ GHOST floor (solid)   D exit mat   | carpet
 *   U stairs up   S stairs down   A archway (doors)   I/i pillar
 */

static const char *const ASHEN_FIELDS_ROWS[] = {
    "PPpppPPPPPPPPPPPPPPP==PPPPPPPPPPPPPPPPPPPPPP", /*  0 */
    "PP...ppppppppppppppp==ppppppppppppppppppppPP", /*  1 */
    "PP..................==....................PP", /*  2 */
    "PP..................==....................PP", /*  3 */
    "PP..........,,......==....................PP", /*  4 */
    "PP......,,,,,,,.....==.T..................PP", /*  5 */
    "PP.....,,,,,,,......==.t..................PP", /*  6 */
    "PP.....,,,,,,,......==....................PP", /*  7 */
    "PP..,,,,,,,,,,,...=.==..........==........PP", /*  8 */
    "PP.,,,,,,,,,,,,,,...==....................PP", /*  9 */
    "PP..,,,,,,,,,,,,,...=............,,,,,,...PP", /* 10 */
    "PP........,,,,......=====.......,,,,,,,,..PP", /* 11 */
    "PP.................========...,,,,,,,,,,..PP", /* 12 */
    "PP................==...=====..,,,,,,,,,,,.PP", /* 13 */
    "PP..............===......====..,,,,,T,,,,,PP", /* 14 */
    "PP.....:::::...==.......T.===..,,TTTT.,,,.PP", /* 15 */
    "PP.....:::::..==........t..==....TTTTT....PP", /* 16 */
    "PP........::.==............==....tTTTt....PP", /* 17 */
    "PP...:::::::==:::..........==.....tTT.....PP", /* 18 */
    "PP.::::ee::::::::..........==......tt.....pp", /* 19 */
    "PP..::::::::::::...........=================", /* 20 */
    "PP....:::::::::...........,=======.=========", /* 21 */
    "PP.....:::::ee:...........,=,,,,,,.,,.....PP", /* 22 */
    "PP......:::::::............=,,,,,,.,,,,,..PP", /* 23 */
    "PP........................==,,,,,,,,,,,,..PP", /* 24 */
    "PP.......,................=.,,,,,,,,,,....PP", /* 25 */
    "PP.....,,,.,..............=.,,,,,,,.......PP", /* 26 */
    "PP....,,,,.,..............=...,,,,,.......PP", /* 27 */
    "PP...,,,,,.,,TTTTT........=...:::.......,,PP", /* 28 */
    "PP...,,,,,,,,tTTTT,.......=::ee:::,T,,,,,,PP", /* 29 */
    "PP....,,,,,,,,TTTt........=::ee:::,t,,,,,,PP", /* 30 */
    "PP....,,,,,,,,ttt.........==::::::,,,,,,,.PP", /* 31 */
    "PP...,,,,,,,,,,............=..::::,,,,,,,.PP", /* 32 */
    "PP...,,,,,,,,,.............=........,,,,..PP", /* 33 */
    "PP.TTT,,,..................=........,PPp..PP", /* 34 */
    "PP.tttTT............................,pp...PP", /* 35 */
    "PP....ttt.................................PP", /* 36 */
    "PPt..................................PP...PP", /* 37 */
    "PPP...PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP", /* 38 */
    "pppppppppppppppppppppppppppppppppppppppppppp", /* 39 */
};

static const char *const ASHEN_FIELDS_ELEV[] = {
    "00000000000000000000000000000000000000000000", /*  0 */
    "00000000000000000000000000000000000000000000", /*  1 */
    "00000000000000000000000000000000000000000000", /*  2 */
    "00111111111111111100000000001111111111111100", /*  3 */
    "00111111111111111100000000001111111111111100", /*  4 */
    "00111111111111111100000000001111111111111100", /*  5 */
    "00111111111111111100000000001111111111111100", /*  6 */
    "00111111111111111100000000001111111111111100", /*  7 */
    "001111111111111111<0000000000000^^00___00000", /*  8 */
    "00111111111111111100000000000000000000000000", /*  9 */
    "00111111111111111100000000000000000000000000", /* 10 */
    "00111111111111111100000000000000000000000000", /* 11 */
    "00111111111111111100000000000000000000000000", /* 12 */
    "0000____________0000000000000000000000000000", /* 13 */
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
    "00000000000000000000000000000000000000000000", /* 36 */
    "00000000000000000000000000000000000000000000", /* 37 */
    "00000000000000000000000000000000000000000000", /* 38 */
    "00000000000000000000000000000000000000000000", /* 39 */
};

static const char *const GRAVEWOOD_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTtttttttTtttttttttttttTttttttttttttttttttTT", /*  1 */
    "TTgggggggTgggggggggggggTggggggggggggggggggTT", /*  2 */
    "TTgggggggTTTggggggggggTTTgggggggggggggggggTT", /*  3 */
    "TTggggggTTTTTgggggggggTTTgggggggggTgggggggTT", /*  4 */
    "TTggggggTTTTTTggggggggtTTTTggggTTTTggggmmmTT", /*  5 */
    "TTgggggbtTTtttbggggggggTTttbbggTTtttmmmrrrTT", /*  6 */
    "TTggggbbbttbbbbbggggggbttbbbbbgtTmmmrrr~~~TT", /*  7 */
    "TTgggbbbbbbbbbbggbbbbbbbbbbbbbggtmmrrr~~~~TT", /*  8 */
    "TTggTTTTgggbbbbggbbbbbbbbbbbgggggmmrr~~~~~TT", /*  9 */
    "TTggtTTTgggbbbbggggbbbbbbbbbbggggggrr~~~~~TT", /* 10 */
    "TTgggtTTggbbbbgggggggbbbbbbbbgggggggrrrr~~TT", /* 11 */
    "TTggggtttbbbbgggggggggbbbbbbbgggggggmmmrrrTT", /* 12 */
    "TTgggggggbbbgggggggggggggggggggggggggmmmmmTT", /* 13 */
    "TTgggggggggggggggggggggggggggmmgggggggggggTT", /* 14 */
    "TTggggggggggg===g=======gggggmmmmmmmggggggTT", /* 15 */
    "TTggggggg=====================mmmmmmmgggggTT", /* 16 */
    "TTggggggg======gggg==g========mmmmggggggggTT", /* 17 */
    "TTgggggg===gggggggg==bbbbbbb===mmmggggggggTT", /* 18 */
    "ttgggggg===ggTggggg==gggggbb====ggggggggggtt", /* 19 */
    "==========ggTTggggg==gggggggg===============", /* 20 */
    "==========ggTTTTggg==ggggggggg==============", /* 21 */
    "TTgggggggggTTTTtggg==gggggggggggggggggggggTT", /* 22 */
    "TTgggggggggttttgggg==gggggggggggggggggggggTT", /* 23 */
    "TTggggggggggggggggg==ggggggggggggggYYYggggTT", /* 24 */
    "TTgggggbbbggggggggg==gggggggggggggYYYYggggTT", /* 25 */
    "TTggggbbbbggggggggg==gggggggggggggYYyyygggTT", /* 26 */
    "TTggggbbbbggggggggggggggggggggggggyymmmgggTT", /* 27 */
    "TTggbbbbbbgggggggggggggggggggggggggmmmmmggTT", /* 28 */
    "TTgbbbbbbbbggggggggggggggggggggggggmmmmmmmTT", /* 29 */
    "TTgbbbbbbbbggggggggggggggggggggggggmm~~~~mTT", /* 30 */
    "TTgbbbbbbbbgggggggggggggggggggggggmm~~~~~~TT", /* 31 */
    "TTgbbbbbbbbggggggggggggggggggggggmmmm~~~~~TT", /* 32 */
    "TTgbbbgbbbbggggggggggggggggggggggmmmm~~~~~TT", /* 33 */
    "TTggggggbbbggggggggggggggggggggggmmmm~~~~mTT", /* 34 */
    "TTgggggggbgggggggggggggggggggggYYYmmmmmmmmTT", /* 35 */
    "TTgggggggggggggggggggggggggggggYYYYmmmggggTT", /* 36 */
    "TTgggggggggggggggggggggggggggggyyyyyggggggTT", /* 37 */
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /* 38 */
    "tttttttttttttttttttttttttttttttttttttttttttt", /* 39 */
};

/* DUSKMERE (44 x 40): a stilt town on peat isles in the black mere
 * (docs/ELEVATION.md). The SQUARE ISLE (height 1) at the end of the
 * causeway (edge y 20-21): Hearth, Shop, the mire bell on the round square,
 * the bog fisher's pier, and the lamp jetty north to the islet where the
 * lantern for the lost burns. Side stairs (28,10) climb LANTERN HILL (2):
 * the graveyard and the LANTERN CRYPT; ledges (39-41,13) drop from the
 * graves to the EAST ISLE (1) and the MIRE HOUSE. THE LONG WALK (28-38,
 * rows 20-21) carries the square's road OVER the sunken GATE YARD (0),
 * where the sealed OSSUARY gate is cut into the hill's two-row cliff; the
 * only way to the gate is the lane UNDER the walk from the reed flats
 * (stairs 18-19,27 and ledges 22-23,27 lead down from the square).
 * RESERVED LINKS CAVE: east hill (42,9), approached from (41,9).
 * The Scorchwaste id and cave tile do not exist in this branch; leave this
 * site sealed until Links supplies the reciprocal warp and rockfall.
 * HENBANE'S WALK (11-12, rows 27-30) crosses the flats to the APOTHECARY
 * ISLE; under it, a reed nook. A gap in the cypress screen (36-37,33) hides
 * the drowned chapel. */
static const char *const DUSKMERE_ROWS[] = {
    "YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY", /*  0 */
    "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy", /*  1 */
    "~~~~~~~~~~~~~~~MMMMMM~~~~~~~YYYYYYYYYYYYYYYY", /*  2 */
    "~~~~~~~~~~~~~~~MMddMM~YY~~~~yyyyyyyyyyyyyyyy", /*  3 */
    "~~~~~~~~~~~~~~~..dd..~yy~~~~YYYgggggggYYYYYY", /*  4 */
    "~~~YY~~~~~~~~~~~~dd~~~~~~~~~yyygggggggyyyyyy", /*  5 */
    "~~~yy~~~~~~~~~~~~dd~~~~~~~~~YYYgggggggbbbbbY", /*  6 */
    "~~~~~~~~~~~~~MMMMMMMM~~~~~~~yyygggggggbbbbby", /*  7 */
    "~~~~~~~~~~~MMMMMMMMMMMMMM~~~ggggg###gggggggY", /*  8 */
    "~~~~~~~~~~MMMMMMMMMMMmmmmmm~ggggg###gggggggy", /*  9 */
    "~~~~~~~~~MMMMMMMMMMMMmmmmmmMg######ggggggggY", /* 10 */
    "~~~~~~~~~MMMMMMMMMMMMmmmmmmMgggggggggggggggy", /* 11 */
    "~~~~~~dddMMMMMMMMMMMMMMMMMMM..mmmmmmmmmmmmmY", /* 12 */
    "~~~~~~...MMM=MMMM=MMMMMMMMMM...........MMM..", /* 13 */
    "~~~~~~~~~MMM======MMMMMMMMMMmm.........MMMMY", /* 14 */
    "~~~~~~~~~MMMMMM########MMMMMmmmmmmmmmmmMMMMy", /* 15 */
    "~~~~~~~~~MMMMM##########MMMMmmmmmmmmmmmMMMMY", /* 16 */
    "~~~~~~~~~MMMM############MMMmmmmmmmmmmmMMMMy", /* 17 */
    "~~~~~~~~~MMMM############MMMmmmmmmmmmmmMMMMY", /* 18 */
    "~~~~~~~~MMMMM############MMMmmmmmmmmmmmMMMMy", /* 19 */
    "==============##############mmmmmmmmmmmddMMY", /* 20 */
    "==============##############mmmmmmmmmmmddMMy", /* 21 */
    "........MMMddMMMMM==MMMMMMMMmmmmmmmmmmMMMMMY", /* 22 */
    "~~~~~~~~.MMddMMMMM==MMMmmmm.mrrrrmmmmmMMMMMy", /* 23 */
    "~~~~~~~~~MMddMMMMM==MMMmmmm~mrrrrm~~~~MMMMMY", /* 24 */
    "~~~~~~~~~.MddMMMMM==MMMmmm.~mrrrrm~~~~MMMMMy", /* 25 */
    "~~~~~~~~~~.ddMMMMM==MMMMM.~~mrrrrm~~~~MMMMMY", /* 26 */
    "~~~~~~~~~mm.......mm..mm.mmmmrrrrm~~~~MMMMMy", /* 27 */
    "~~~~~~~~~rmmmmmmmmdddmmmmmmmmrrrrm~~~~MMMMMY", /* 28 */
    "~~~~~~~~~rmmmmrrrrmdddrrrrrmmmmmmm~~~~MMMMMy", /* 29 */
    "~~~~~~~~~rmmmmrrrrmmdddrrrrmmmmmmmmmYY......", /* 30 */
    "~~~~MMMMMMMddMrrrrmmmrrrrrr~~mmmmmmmyyMMMMMy", /* 31 */
    "~~~MMMMMMMMddMMrrrmmmrrrrrr~~mmmmmmmYYMMMMMY", /* 32 */
    "~~~MMMMMMMMddMMrrrmmmmmmmmm~~mmmmmmmyyMMMMMy", /* 33 */
    "~~~MMMMMMMMMMMM~~~~~~~~~~~~~~~~~~~~~YYMMMMMY", /* 34 */
    "~~~.MMMMMMMMMM.~~~~~~~~~~~~~~~~~~~~~yyMMMMMy", /* 35 */
    "~~~~..........m~~~~~~~~~~~~~~~~~~~~~YY~~~~~Y", /* 36 */
    "~~~~~~~~~~~~~~m~~~~~~~~~~~~~~~~~~~~~yy~~~~~y", /* 37 */
    "YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY", /* 38 */
    "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy", /* 39 */
};

/* heights (0-3), stairs (^ v < >) and ledges (_): docs/ELEVATION.md */
static const char *const DUSKMERE_ELEV[] = {
    "00000000000000000000000000002222222222222222", /*  0 */
    "00000000000000000000000000002222222222222222", /*  1 */
    "00000000000000011111100000002222222222222222", /*  2 */
    "00000000000000011111100000002222222222222222", /*  3 */
    "00000000000000000110000000002222222222222222", /*  4 */
    "00000000000000000110000000002222222222222222", /*  5 */
    "00000000000000000110000000002222222222222222", /*  6 */
    "00000000000001111111100000002222222222222222", /*  7 */
    "00000000000111111111111110002222222222222222", /*  8 */
    "00000000001111111111111111102222222222222222", /*  9 */
    "0000000001111111111111111111>222222222222222", /* 10 */
    "00000000011111111111111111112222222222222222", /* 11 */
    "00000011111111111111111111110022222222222222", /* 12 */
    "000000000111111111111111111100000000000___11", /* 13 */
    "00000000011111111111111111110000000000011111", /* 14 */
    "00000000011111111111111111110000000000011111", /* 15 */
    "00000000011111111111111111110000000000011111", /* 16 */
    "00000000011111111111111111110000000000011111", /* 17 */
    "00000000011111111111111111110000000000011111", /* 18 */
    "00000000111111111111111111110000000000011111", /* 19 */
    "11111111111111111111111111110000000000011111", /* 20 */
    "11111111111111111111111111110000000000011111", /* 21 */
    "00000000111111111111111111110000000000111111", /* 22 */
    "00000000011111111111111111100000000000111111", /* 23 */
    "00000000011111111111111111100000000000111111", /* 24 */
    "00000000001111111111111111000000000000111111", /* 25 */
    "00000000000111111111111110000000000000111111", /* 26 */
    "000000000000000000^^00__00000000000000111111", /* 27 */
    "00000000000000000000000000000000000000111111", /* 28 */
    "00000000000000000000000000000000000000111111", /* 29 */
    "00000000000000000000000000000000000000000000", /* 30 */
    "00001111111111000000000000000000000000000000", /* 31 */
    "00011111111111100000000000000000000000000000", /* 32 */
    "00011111111111100000000000000000000000000000", /* 33 */
    "00011111111111100000000000000000000000000000", /* 34 */
    "00001111111111000000000000000000000000000000", /* 35 */
    "00000000000000000000000000000000000000000000", /* 36 */
    "00000000000000000000000000000000000000000000", /* 37 */
    "00000000000000000000000000000000000000000000", /* 38 */
    "00000000000000000000000000000000000000000000", /* 39 */
};

static const ElevFeat DUSKMERE_FEATS[] = {
    EF(BRIDGE_H, 28, 20, 11, 2),  /* THE LONG WALK: the square to the east isle over the gate yard, the lane under it */
    EF(BRIDGE_V, 11, 27, 2, 4),  /* HENBANE'S WALK: the square to the apothecary isle, the flats under it */
    EF(HIDDEN, 36, 33, 2, 1),  /* a gap in the cypress screen to the drowned chapel */
};

static const char *const LANTERN_CRYPT_ROWS[] = {
    "WWWWWWWWWWWWWWWWWWWWWWW", /*  0 */
    "wwnwwvwwnwwwwwnwwvwwnww", /*  1 */
    "#.....................#", /*  2: the sanctum */
    "#...I......|......I...#", /*  3 */
    "#...i......|......i...#", /*  4 */
    "#..........|..........#", /*  5 */
    "#..........|..........#", /*  6 */
    "#######_###%#######_###", /*  7: the way in is a wall that lies */
    "###...#...#.#...#.....#", /*  8: the west wing / the spine / the east wing */
    "###.#####.#.#.#.#.#.#.#", /*  9 */
    "#...#...#...#.#...#...#", /* 10 */
    "#.###.#.#.#.#.#######.#", /* 11 */
    "#.#...#.#.#.#...#...#.#", /* 12 */
    "#.#.###.#.#.###.#.#.#.#", /* 13 */
    "#.#.#.....#.#...#.#...#", /* 14 */
    "#.#.#.###.#..####.#####", /* 15 */
    "#.....#...#.#####.##_.#", /* 16 */
    "#######.#.#.#.........#", /* 17: the gallery foot, the east walk */
    "###########.#######.###", /* 18: the spine and the east walk open here */
    "#.....................#", /* 19: the vestibule */
    "#.....................#", /* 20 */
    "#.....................#", /* 21 */
    "###########D###########", /* 22 */
};
/* The LANTERN CRYPT puzzle (docs/handoff/puzzles.md): the spine (x 11) ends
 * in two sealed gates under the sanctum. Each gate has its candle switch
 * deep in a wing, and each wing's switch also seals the way you came in:
 *   switch 3 (west gallery)  opens the east wing's inner door (barrier 3)
 *   switch 2 (east inner)    opens the west wing's inner door (barrier 2)
 *   switch 1 (east inner)    lowers gate B, raises the east walk (barrier 1')
 *   switch 0 (west inner)    lowers gate A, raises the west door (barrier 0')
 * Star pads lead out of each sealed wing: east walk <-> a niche on the
 * spine, west gallery foot <-> the vestibule. */
static const MapObj LANTERN_CRYPT_OBJS[] = {
    OBJ(BARRIER, 11, 9, 0), OBJ(BARRIER, 10, 10, 0x80),    /* gate A, the west door */
    OBJ(BARRIER, 11, 8, 1), OBJ(BARRIER, 19, 18, 0x81),    /* gate B, the east walk */
    OBJ(BARRIER, 8, 14, 2), OBJ(BARRIER, 17, 16, 3),       /* the wings' inner doors */
    OBJ(SWITCH, 5, 8, 0), OBJ(SWITCH, 21, 8, 1), OBJ(SWITCH, 19, 14, 2), OBJ(SWITCH, 7, 8, 3),
    OBJ(PAD, 12, 15, 1), OBJ(PAD, 13, 17, 1), OBJ(PAD, 9, 17, 2), OBJ(PAD, 3, 20, 2),
};

static const char *const OSSUARY_1_ROWS[] = {
    "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    "ooooUoooooovooooooooovooooSooo",
    "W...........,,,,,,...........W",
    "W..........,,,,,,,,,,........W",
    "W..I.....I.,,,,I,,,,,I.....I.W",
    "W..i.....i.,,,,i,,,,,i.....i.W",
    "W..........,,,,,,,...........W",
    "WWWWWWWW.WWWWWWWWWWWWW.WWWWWWW",
    "Woooooo.oooooooooooooo.ooooooW",
    "W............................W",
    "W....,.,,...........,,,,,,...W",
    "W...,,,,,,,.......,,,,,,,,,..W",
    "W..,,,,,,,,,.I..I,,,,,,,,,,,.W",
    "W.,,,,,,,,,,,i..i,,,,,,,,,,,,W",
    "W.,,,,,,,,,,,.....,,,,,,,,,,,W",
    "W..,,,,,,,,,......,,,,,,,,,,,W",
    "W.,,,,,,,,,,.I..I.,,,,,,,,,,,W",
    "W..,,,,,,,,,.i..i.,,,,,,,,.,.W",
    "W....,,.,.,........,,,,,.,...W",
    "W............................W",
    "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
};

static const char *const OSSUARY_2_ROWS[] = {
    "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    "ovooooooooooooAoooooooooooUooW",
    "W.............|...,,,,,,.....W",
    "W.............|...,,,,,,,....W",
    "W..I..........|..,,,,,,,,I...W",
    "W..i..........|...,,,,,,,i...W",
    "W.............|..,,,,,,,.....W",
    "W.............|...,,,,,......W",
    "W.......WWWWW.|.WWWW.........W",
    "W.......oooon.|.noooo........W",
    "W.............|.....,.,,,....W",
    "W....,,,,.........,.,,,,,,,..W",
    "W...,,,,,,,......,,,,,,,,,,,.W",
    "W.,,,,,,,,,......,,,,,,,,,,,,W",
    "W.,,,,,,,,,,.....,,,,,,,,,,,.W",
    "W..,,,,,,,,,.....,,,,,,,,,,,.W",
    "W.,,,,,,,,,,......,,,,,,,,,,,W",
    "W..,,,,,,,,,......,,,,,,,,,,,W",
    "W..,,,,,,,,........,,,,,,,,..W",
    "W...,.,,.,..........,.,,,....W",
    "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
};

static const char *const BONE_THRONE_ROWS[] = {
    "WWWWWWWWWWWWWWWWW",
    "oooovooooooovoooo",
    "W...............W",
    "W...............W",
    "W...............W",
    "W.......|.......W",
    "W..I....|....I..W",
    "W..i....|....i..W",
    "W.......|.......W",
    "W.......|.......W",
    "W..I....|....I..W",
    "W..i....|....i..W",
    "W.......|.......W",
    "WWWWWWWWDWWWWWWWW",
};

static const char *const DUSK_HEARTH_ROWS[] = {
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

static const char *const DUSK_SHOP_ROWS[] = {
    "WWnWWpWWnWW",
    "wwwwwwwwwww",
    ":::::::::::",
    "<==>:::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};

static const char *const APOTHECARY_ROWS[] = {
    "WWnWWWWWnWW",
    "wwwwwwwwwww",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    ".....D.....",
};

static const char *const DUSK_HOUSE_ROWS[] = {
    "WWnWWkWWnWW",
    "wwwwwwwwwww",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    ".....D.....",
};

/* ---------------- ASHEN FIELDS ---------------- */

static const DecorPlace ASHEN_FIELDS_DECOR[] = {
    DP(GR_SIGN, 19, 3), DP(GR_SIGN, 40, 18), DP(GR_MEMORIAL, 22, 8), DP(GR_CART, 9, 17),
    DP(GR_STUMP, 5, 16), DP(GR_STUMP, 14, 15), DP(GR_STUMP, 36, 26), DP(GR_LANTERN, 19, 7),
    DP(GR_LANTERN, 22, 13), DP(GR_LANTERN, 31, 7), DP(GR_LANTERN, 34, 7), DP(GR_LANTERN, 39, 19),
    DP(GR_LANTERN, 25, 34), DP(GR_BONES, 12, 20), DP(GR_BONES, 30, 9), DP(GR_BONES, 8, 33),
    DP(GR_BONES, 38, 24), DP(GR_BONES, 14, 6), DP(GR_SHRUB, 16, 9), DP(GR_SHRUB, 26, 7),
    DP(GR_SHRUB, 5, 21), DP(GR_SHRUB, 31, 34), DP(GR_SHRUB, 18, 27), DP(GR_FENCE, 24, 33),
    DP(GR_FENCE, 25, 33), DP(GR_FENCE, 29, 33), DP(GR_FENCE, 30, 33), DP(GR_PUMPKIN, 26, 34),
    DP(GR_PUMPKIN, 27, 34), DP(GR_PUMPKIN, 28, 34), DP(GR_PUMPKIN, 26, 36), DP(GR_PUMPKIN, 28, 36),
    DP(GR_GRAVE, 34, 5), DP(GR_CROSS, 36, 5), DP(GR_WISP, 10, 30), DP(GR_WISP, 36, 12),
    DP(GR_WISP, 29, 29),
};
static const MapObj ASHEN_FIELDS_OBJS[] = { OBJ(BERRY, 16, 20, 30), OBJ(BERRY, 31, 14, 31) };

static const WildSlot WILD_ASHEN[] = {
    { SP_DREGCROW, 20, 34, 38, WHEN_ANY }, { SP_CALCIPUP, 18, 34, 38, WHEN_ANY },
    { SP_PUMPKLING, 16, 34, 37, WHEN_ANY }, { SP_SCYTHLING, 14, 35, 38, WHEN_DAY },
    { SP_DIGGET, 12, 34, 37, WHEN_ANY }, { SP_STRAWSPECT, 8, 35, 38, WHEN_DAY },
    { SP_JACKOGRIM, 6, 37, 38, WHEN_NIGHT }, { SP_REAPMANTIS, 4, 38, 38, WHEN_ANY },
    { SP_CAWDAVER, 2, 38, 38, WHEN_NIGHT },
};

/* ---------------- GRAVEWOOD ---------------- */

static const DecorPlace GRAVEWOOD_DECOR[] = {
    DP(GR_SIGN, 3, 19), DP(GR_SIGN, 41, 18), DP(GR_SIGN, 9, 10), DP(GR_FENCE, 13, 25),
    DP(GR_FENCE, 14, 25), DP(GR_FENCE, 15, 25), DP(GR_FENCE, 16, 25), DP(GR_FENCE, 17, 25),
    DP(GR_FENCE, 18, 25), DP(GR_FENCE, 21, 25), DP(GR_FENCE, 22, 25), DP(GR_FENCE, 23, 25),
    DP(GR_FENCE, 24, 25), DP(GR_FENCE, 25, 25), DP(GR_FENCE, 26, 25), DP(GR_FENCE, 27, 25),
    DP(GR_LANTERN, 18, 24), DP(GR_LANTERN, 21, 24), DP(GR_LANTERN, 9, 18), DP(GR_LANTERN, 31, 18),
    DP(GR_LANTERN, 11, 11), DP(GR_LANTERN, 39, 19), DP(GR_GRAVE, 14, 27), DP(GR_CROSS, 16, 27),
    DP(GR_GRAVE, 18, 27), DP(GR_CROSS, 22, 27), DP(GR_GRAVE, 24, 27), DP(GR_GRAVE, 26, 27),
    DP(GR_CROSS, 14, 29), DP(GR_GRAVE, 16, 29), DP(GR_GRAVE, 18, 29), DP(GR_GRAVE, 22, 29),
    DP(GR_CROSS, 24, 29), DP(GR_GRAVE, 26, 29), DP(GR_GRAVE, 14, 31), DP(GR_GRAVE, 16, 31),
    DP(GR_CROSS, 18, 31), DP(GR_GRAVE, 22, 31), DP(GR_GRAVE, 24, 31), DP(GR_CROSS, 26, 31),
    DP(GR_CROSS, 14, 33), DP(GR_GRAVE, 16, 33), DP(GR_GRAVE, 18, 33), DP(GR_CROSS, 22, 33),
    DP(GR_GRAVE, 24, 33), DP(GR_GRAVE, 26, 33), DP(GR_MEMORIAL, 20, 35), DP(GR_SHRUB, 12, 30),
    DP(GR_SHRUB, 28, 31), DP(GR_SHRUB, 12, 34), DP(GR_BONES, 33, 4), DP(GR_STUMP, 17, 5),
    DP(GR_STUMP, 28, 12), DP(GR_STUMP, 6, 17), DP(GR_WISP, 24, 30), DP(GR_WISP, 15, 12),
    DP(GR_WISP, 37, 15), DP(GR_WISP, 35, 31),
};
static const MapObj GRAVEWOOD_OBJS[] = { OBJ(BERRY, 5, 23, 32), OBJ(BERRY, 28, 8, 33),
    OBJ(LADDER, 10, 12, 0) };

static const WildSlot WILD_GRAVEWOOD[] = {
    { SP_SHROOMLET, 18, 35, 39, WHEN_ANY }, { SP_WEBBIT, 16, 35, 39, WHEN_ANY },
    { SP_OSSIHOUND, 10, 37, 39, WHEN_ANY }, { SP_SEXTONE, 10, 37, 39, WHEN_ANY },
    { SP_REAPMANTIS, 8, 37, 39, WHEN_ANY }, { SP_MYCOLOSSUS, 6, 38, 39, WHEN_DAY },
    { SP_CAWDAVER, 8, 37, 39, WHEN_ANY }, { SP_LACEWIDOW, 8, 38, 39, WHEN_NIGHT },
    { SP_NOCTAVE, 6, 38, 39, WHEN_NIGHT }, { SP_HOPSHI, 2, 39, 39, WHEN_NIGHT },
};

/* ---------------- DUSKMERE ---------------- */

static const Stamp DUSKMERE_STAMPS[] = {
    STAMP(GR, HEARTH, 10, 9), STAMP(GR, SHOP, 16, 9), STAMP(GR, APOTHECARY, 5, 31),
    STAMP(GR, HOUSE, 39, 23), STAMP(GR, CRYPT_HALL, 32, 4), STAMP(GR, BONE_GATE, 32, 15),
};
static const DecorPlace DUSKMERE_DECOR[] = {
    DP(GR_SIGN, 8, 19), DP(GR_SIGN, 31, 8), DP(GR_SIGN, 31, 18), DP(GR_SIGN, 23, 29),
    DP(GR_BELL, 18, 17),
    DP(GR_LANTERN, 10, 17), DP(GR_LANTERN, 25, 17), DP(GR_LANTERN, 21, 13), DP(GR_LANTERN, 14, 24),
    DP(GR_LANTERN, 24, 23), DP(GR_LANTERN, 35, 10), DP(GR_LANTERN, 41, 18), DP(GR_LANTERN, 3, 32), DP(GR_LANTERN, 16, 2),
    DP(GR_PUMPKIN, 20, 12), DP(GR_PUMPKIN, 13, 13), DP(GR_PUMPKIN, 42, 27), DP(GR_PUMPKIN, 9, 33),
    DP(GR_MOORING, 27, 19), DP(GR_MOORING, 27, 22), DP(GR_MOORING, 13, 26), DP(GR_MOORING, 8, 13), DP(GR_MOORING, 19, 3),
    DP(GR_WISP, 35, 33), DP(GR_WISP, 30, 16), DP(GR_WISP, 40, 31), DP(GR_WISP, 9, 30),
    DP(GR_GRAVE, 31, 6), DP(GR_GRAVE, 37, 5), DP(GR_CROSS, 37, 8), DP(GR_GRAVE, 39, 8),
    DP(GR_CROSS, 41, 8), DP(GR_GRAVE, 37, 10), DP(GR_CROSS, 39, 10), DP(GR_GRAVE, 41, 10), DP(GR_CROSS, 30, 9),
    DP(GR_FENCE, 30, 12), DP(GR_FENCE, 31, 12), DP(GR_FENCE, 32, 12), DP(GR_FENCE, 33, 12), DP(GR_FENCE, 34, 12),
    DP(GR_FENCE, 35, 12), DP(GR_FENCE, 36, 12), DP(GR_FENCE, 37, 12), DP(GR_FENCE, 38, 12),
    DP(GR_MEMORIAL, 40, 32), DP(GR_BONES, 29, 17), DP(GR_BONES, 37, 17),
    DP(GR_SHRUB, 24, 10), DP(GR_SHRUB, 41, 15), DP(GR_STUMP, 27, 29), DP(GR_STUMP, 4, 34),
};

static const WildSlot WILD_MIRE[] = {
    { SP_MUDDLE, 20, 36, 40, WHEN_ANY }, { SP_NOXKIT, 18, 36, 39, WHEN_ANY },
    { SP_CRANICRAB, 16, 36, 39, WHEN_ANY }, { SP_BOGSHAMBLE, 10, 38, 40, WHEN_ANY },
    { SP_SHROOMLET, 10, 36, 39, WHEN_DAY }, { SP_UMBRAKAT, 8, 38, 40, WHEN_NIGHT },
    { SP_WICKLET, 3, 39, 40, WHEN_NIGHT },
};

static const DecorPlace DUSK_HEARTH_DECOR[] = {
    DP(PLANT, 0, 1), DP(LANTERN_RACK, 3, 1), DP(HEAL_MACHINE, 7, 1), DP(FLOOR_LAMP, 9, 1), DP(PC, 10, 1),
    DP(PENNANT, 1, 0), DP(CALENDAR, 9, 0),
    DP(TABLE_ROUND, 1, 5), DP(CHAIR, 1, 4), DP(CHAIR, 2, 4), DP(TEA_SET, 0, 6),
    DP(KIN_BASKET, 8, 6), DP(KIN_BASKET, 10, 6), DP(SMALL_PLANT, 10, 7),
};
static const Stamp DUSK_HEARTH_STAMPS[] = { STAMP(I, RUG, 4, 6) };
static const DecorPlace DUSK_SHOP_DECOR[] = {
    DP(BARREL_IN, 0, 2), DP(SACKS_IN, 3, 2), DP(PENNANT, 1, 0),
    DP(SHOP_SHELF, 5, 1), DP(SHOP_SHELF, 7, 1), DP(LANTERN_RACK, 9, 1),
    DP(DISPLAY_CASE, 6, 5), DP(BARREL_IN, 9, 5), DP(SMALL_PLANT, 0, 7), DP(SMALL_RUG, 5, 7),
};
static const DecorPlace APOTHECARY_DECOR[] = {
    DP(SPECIMEN_SHELF, 0, 1), DP(BOOKSHELF_SMALL, 2, 1), DP(SPECIMEN_SHELF, 8, 1),
    DP(FIREPLACE, 4, 1), DP(CAULDRON, 6, 2), DP(SACKS_IN, 10, 2), DP(PLANT, 0, 6), DP(SMALL_PLANT, 10, 7),
    DP(TABLE, 7, 5), DP(CHAIR, 7, 4),
};
static const DecorPlace DUSK_HOUSE_DECOR[] = {
    DP(BOOKSHELF, 0, 1), DP(FIREPLACE, 3, 1), DP(BED, 9, 2), DP(MAP_POSTER, 6, 0),
    DP(TABLE, 5, 4), DP(CHAIR, 5, 3), DP(CHAIR, 6, 3), DP(KIN_BASKET, 1, 6), DP(COAT_RACK, 10, 6),
};

/* ---------------- LANTERN CRYPT (the LANTERN Hall, MF_DARK) ---------------- */

static const DecorPlace LANTERN_CRYPT_DECOR[] = {
    DP(CR_PEDESTAL, 11, 2), DP(CR_BRAZIER, 8, 2), DP(CR_BRAZIER, 14, 2),
    DP(CR_STATUE, 2, 2), DP(CR_STATUE, 20, 2), DP(CR_BANNER, 6, 0), DP(CR_BANNER, 16, 0),
    DP(CR_CANDLES, 1, 6), DP(CR_CANDLES, 21, 6),
    DP(CR_PLAQUE, 10, 18), DP(CR_SKULLS, 21, 2), DP(CR_SKULLS, 1, 2),
};

/* ---------------- THE OSSUARY ---------------- */

static const DecorPlace OSSUARY_1_DECOR[] = {
    DP(CR_BRAZIER, 7, 2), DP(CR_BRAZIER, 24, 2),
    DP(CR_SARCOPHAGUS, 12, 9), DP(CR_SARCOPHAGUS, 17, 9), DP(CR_COFFIN, 5, 17), DP(CR_COFFIN, 24, 17),
    DP(CR_SKULLS, 1, 9), DP(CR_SKULLS, 28, 9), DP(CR_SKULLS, 14, 19), DP(CR_URN, 15, 19),
    DP(CR_CANDLES, 1, 2), DP(CR_CANDLES, 28, 2), DP(CR_CHAINS, 11, 1), DP(CR_CHAINS, 21, 1),
};
static const MapObj OSSUARY_1_OBJS[] = { OBJ(CHEST, 28, 4, 255) };
static const DecorPlace OSSUARY_2_DECOR[] = {
    DP(CR_BRAZIER, 12, 2), DP(CR_BRAZIER, 16, 2), DP(CR_STATUE, 9, 2), DP(CR_STATUE, 19, 2),
    DP(CR_SARCOPHAGUS, 22, 9), DP(CR_SARCOPHAGUS, 25, 9), DP(CR_COFFIN, 4, 8),
    DP(CR_SKULLS, 1, 19), DP(CR_SKULLS, 28, 19), DP(CR_URN, 13, 19), DP(CR_URN, 16, 19),
    DP(CR_CANDLES, 1, 2), DP(CR_CANDLES, 28, 2), DP(CR_BANNER, 11, 0), DP(CR_BANNER, 17, 0),
};

static const WildSlot WILD_OSSUARY[] = {
    { SP_CRYPTCLAW, 18, 44, 48, WHEN_ANY }, { SP_OSSIHOUND, 16, 44, 48, WHEN_ANY },
    { SP_SEXTONE, 14, 44, 47, WHEN_ANY }, { SP_SQUEAKLE, 12, 44, 46, WHEN_ANY },
    { SP_NOCTAVE, 12, 45, 48, WHEN_ANY }, { SP_CAWDAVER, 10, 45, 48, WHEN_ANY },
    { SP_RATTLEBONE, 4, 44, 47, WHEN_ANY }, { SP_TRINKIT, 3, 44, 47, WHEN_ANY },
};
static const WildSlot WILD_OSSUARY_DEEP[] = {
    { SP_CRYPTCLAW, 16, 46, 50, WHEN_ANY }, { SP_OSSIHOUND, 14, 46, 50, WHEN_ANY },
    { SP_NOCTAVE, 14, 46, 50, WHEN_ANY }, { SP_BOGSHAMBLE, 12, 46, 50, WHEN_ANY },
    { SP_REAPMANTIS, 12, 47, 50, WHEN_ANY }, { SP_CAWDAVER, 12, 47, 50, WHEN_ANY },
    { SP_RATTLEBONE, 5, 46, 49, WHEN_ANY }, { SP_HOPSHI, 4, 48, 50, WHEN_ANY },
    { SP_TRINKIT, 3, 46, 49, WHEN_ANY },
};

/* ---------------- BONE THRONE ---------------- */

#define BONE_THRONE_X 7   /* the 3x3 throne decor; OSSUREX waits on its middle */
#define BONE_THRONE_Y 2
static const DecorPlace BONE_THRONE_DECOR[] = {
    DP(CR_THRONE, BONE_THRONE_X, BONE_THRONE_Y), DP(CR_BRAZIER, 5, 3), DP(CR_BRAZIER, 11, 3),
    DP(CR_STATUE, 2, 2), DP(CR_STATUE, 14, 2), DP(CR_SKULLS, 1, 12), DP(CR_SKULLS, 15, 12),
    DP(CR_CANDLES, 4, 8), DP(CR_CANDLES, 12, 8), DP(CR_BANNER, 4, 0), DP(CR_BANNER, 12, 0),
};
static const MapObj BONE_THRONE_OBJS[] = { OBJ(LEGEND, 8, 3, SP_OSSUREX) };

/* Accord gate and the chalk downs. The two southern edge cells match Ashen x20-21. */
static const char *const ACCORD_GATE_ROWS[] = {
    "WWWWWWWWWWWWW",
    "wwwwwwDwwwwww",
    "####......###",
    "####......###",
    "######.######",
    "######.######",
    "######.######",
    "####......###",
    "######D######",
};
static const MapObj ACCORD_GATE_OBJS[] = { OBJ(LADDER, 6, 1, 0), OBJ(LADDER, 6, 8, 0) };
static const char *const HOLLOW_DOWNS_ROWS[] = {
    "CCCCCCCCCCCCCCCCCCCCddCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", /*  0 */
    "ccccccccccccccccccc...cccccccccccccccccccccccccccccccccccccc", /*  1 */
    "C..TTT..............==.....................................C", /*  2 */
    "C.TtttT.............==...............................TTT...C", /*  3 */
    "C.T...TT,,..........==..............................TTTTTTTT", /*  4 */
    "C.t...tt,,,.........==..............................TTTTTTTt", /*  5 */
    "C......,,,,,,,,.....==..............................tTTTTTTC", /*  6 */
    "C.....,,,,,,,,,,....==........................mmmmm..TTTtttC", /*  7 */
    "C.....,,=,,,,,,,....==......====.............mmmmmmm.ttt...C", /*  8 */
    "C......,=,,.........============gg.........dddmmm~~~~~mm...C", /*  9 */
    "C.......==..........==========ggggg.........ddmmm~~~~~mm...C", /* 10 */
    "C.......g==.gggg....==.gggggggggg...........ddmmm~~~~mm....C", /* 11 */
    "C......gg==ggggg....==....gggggggg..........ddmmmmm~m......C", /* 12 */
    "C.....gggg============.....ggggggg..........ddmmmm.........C", /* 13 */
    "C.......g,gggggg...===......................dd.............C", /* 14 */
    "C.....,,,,,,gg.....==......mm...............dd.............C", /* 15 */
    "C....,,,,,,,,,,,,..==..............bbbb..bbbdd.............C", /* 16 */
    "C.....,,,,,...,,...==......mm.....bbbbbbbbbbddbb.....T.....C", /* 17 */
    "C......,,,,,,,.....==......mm......bbbbbbdddddbbb...TTT....C", /* 18 */
    "C......,,,,,,......==......mm.......ddddddddddbb....TTTT...C", /* 19 */
    "C......,,,.........=dddddddmmddddddddddddd........TTTTTT...C", /* 20 */
    "C..................=dddddddmmdddddddddbbbbbbb.....TTTTTTT..C", /* 21 */
    "C..................===mmmmmmmgm.......bbbbbbb==...tTTtTTT..C", /* 22 */
    "C...................==..mm~mmgg.........bbbbb==....tt.ttt..C", /* 23 */
    "C................TT.==..g~~mm~gg............===............C", /* 24 */
    "C..............TTTT.==.ggg~mmgggg...........===b...........C", /* 25 */
    "C............TTTTTT.==.ggggmmgggg......b...b==bb...........C", /* 26 */
    "C............tttttt.==.....mmgggg....bbbbbb===bb...........C", /* 27 */
    "C...........===========....mm.......bbbbbbb===b............C", /* 28 */
    "C.......mmm==m..t...===....mm......b.b.b=====bb............C", /* 29 */
    "C......mmmmmmm.......=================.======bbb...........C", /* 30 */
    "C......~mmmmmm.......=================.===bbbbb............C", /* 31 */
    "C....m.~~mmmmmm......==...,,,,,,,,.......bbbbb...YYYYYYYYYYC", /* 32 */
    "C...m..~~~mmmmmm.....==,,,,,,,,,,........bbbbb...YYYYYYYYYYY", /* 33 */
    "C....~~~~~mmmmmm.....==.,,,,,,,,,,.........b.....yYYYYYYYYYy", /* 34 */
    "C..YYYYYYYmmm.......===.....,,,,,,................yYYYYYYyyC", /* 35 */
    "C..YYYYYYYY.........===............................YYYYYY..C", /* 36 */
    "C..yyyyyyyy.........==.............................yyyyyy..C", /* 37 */
    "CCCCCCCCCCCCCCCCCCCC==CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", /* 38 */
    "cccccccccccccccccccc==cccccccccccccccccccccccccccccccccccccc", /* 39 */
};

static const char *const HOLLOW_DOWNS_ELEV[] = {
    "000000000000000000000000000000000000000000000000000000000000", /*  0 */
    "000000000000000000000000000000000000000000000000000000000000", /*  1 */
    "000000000000000000000000000000000000000000000000000000000000", /*  2 */
    "000000000000000000000000000000000000000000000000000000000000", /*  3 */
    "000111111111111110000000000000000001111111111111111111111000", /*  4 */
    "000111111111111110000000000000000001111111111111111111111000", /*  5 */
    "000111111111111110000000000000000001111111111111111111111000", /*  6 */
    "000111111111111110000000000000000001111111111111111111111000", /*  7 */
    "000111111111111110000000000000000001111111111111111111111000", /*  8 */
    "000111111111111110000000000000000001111111111111111111111000", /*  9 */
    "000111111111111110000000000000000001111111111111111111111000", /* 10 */
    "00000__00^^00__000000000000000000001111111111111111111111000", /* 11 */
    "000000000000000000000000000000000001111111111111111111111000", /* 12 */
    "000000000000000000000000000000000001111111111111111111111000", /* 13 */
    "00000000000000000000000000000000000000___000^^000___00000000", /* 14 */
    "000000000000000000000000000000000000000000000000000000000000", /* 15 */
    "000000000000000000000000000000000000000000000000000000000000", /* 16 */
    "000000000000000000000000000000000000000000000000000000000000", /* 17 */
    "000000000000000000000000000000000000000000000000000000000000", /* 18 */
    "000000000000000000000000000000000000000000000000000000000000", /* 19 */
    "0000000000000000000000>100000001<000000000000000000000000000", /* 20 */
    "0000000000000000000000>100000001<000000000000000000000000000", /* 21 */
    "000000000000000000000000000000000000000000000000000000000000", /* 22 */
    "000000000000000000000000000000000000000000000000000000000000", /* 23 */
    "000000000000000000000000000000000000000000000000000000000000", /* 24 */
    "000000000000000000000000000000000000000000000000000000000000", /* 25 */
    "000000000000000000000000000000000000000000000000000000000000", /* 26 */
    "000000000000000000000000000000000000000000000000000000000000", /* 27 */
    "000000000000000000000000000000000000000000000000000000000000", /* 28 */
    "000000000000000000000000000000000000000000000000000000000000", /* 29 */
    "000000000000000000000000000000000000000000000000000000000000", /* 30 */
    "000000000000000000000000000000000000000000000000000000000000", /* 31 */
    "000000000000000000000000000000000000000000000000000000000000", /* 32 */
    "000000000000000000000000000000000000000000000000000000000000", /* 33 */
    "000000000000000000000000000000000000000000000000000000000000", /* 34 */
    "000000000000000000000000000000000000000000000000000000000000", /* 35 */
    "000000000000000000000000000000000000000000000000000000000000", /* 36 */
    "000000000000000000000000000000000000000000000000000000000000", /* 37 */
    "000000000000000000000000000000000000000000000000000000000000", /* 38 */
    "000000000000000000000000000000000000000000000000000000000000", /* 39 */
};
static const char *const WAYCHAPEL_ROWS[] = {
    "WWWWWWWWWWWWW",
    "wwwwwwwwwwwww",
    ".............",
    ".............",
    ".............",
    ".............",
    ".............",
    ".............",
    ".............",
    "......D......",
};
static const char *const BARROW_A_ROWS[] = {
    "WWWWWWWWWWWWW",
    "wwwwwwwwwwwww",
    ".............",
    ".............",
    ".............",
    ".............",
    ".............",
    "......D......",
};
static const char *const BARROW_B_ROWS[] = {
    "WWWWWWWWWWWWW",
    "wwwwwwwwwwwww",
    ".............",
    ".............",
    ".............",
    "........S....",
    ".............",
    "......D......",};
static const DecorPlace HOLLOW_DOWNS_DECOR[] = {
    DP(GR_LANTERN, 12, 29), DP(GR_SIGN, 19, 4), DP(GR_SIGN, 26, 19), DP(GR_GRAVE, 11, 13),
    DP(GR_GRAVE, 29, 10), DP(GR_GRAVE, 13, 28), DP(GR_FENCE, 25, 10), DP(GR_FENCE, 26, 10),
    DP(GR_FENCE, 27, 10), DP(GR_FENCE, 32, 10), DP(GR_FENCE, 33, 10), DP(GR_FENCE, 34, 10),
    DP(GR_FENCE, 25, 25), DP(GR_FENCE, 26, 25), DP(GR_FENCE, 27, 25), DP(GR_FENCE, 32, 25),
    DP(GR_FENCE, 33, 25), DP(GR_FENCE, 34, 25), DP(GR_LANTERN, 30, 9), DP(GR_LANTERN, 22, 19),
    DP(GR_LANTERN, 32, 19), DP(GR_LANTERN, 43, 13), DP(GR_LANTERN, 46, 13), DP(GR_LANTERN, 8, 10),
    DP(GR_LANTERN, 11, 10), DP(GR_LANTERN, 19, 36), DP(GR_LANTERN, 22, 36), DP(GR_LANTERN, 42, 9),
    DP(GR_CROSS, 9, 7), DP(GR_CROSS, 10, 7), DP(GR_CROSS, 11, 7), DP(GR_CROSS, 8, 8),
    DP(GR_CROSS, 12, 8), DP(GR_CROSS, 7, 9), DP(GR_MEMORIAL, 40, 7), DP(GR_MEMORIAL, 14, 25),
    DP(GR_BELL, 31, 7), DP(GR_BONES, 14, 14), DP(GR_BONES, 40, 30), DP(GR_BONES, 47, 12),
    DP(GR_BONES, 16, 33), DP(GR_CART, 24, 34), DP(GR_PUMPKIN, 33, 28), DP(GR_PUMPKIN, 34, 28),
    DP(GR_SHRUB, 38, 18), DP(GR_SHRUB, 16, 22), DP(GR_SHRUB, 48, 25), DP(GR_SHRUB, 24, 14),
    DP(GR_STUMP, 50, 20), DP(GR_STUMP, 6, 22), DP(GR_STUMP, 33, 35), DP(GR_WISP, 5, 32),
    DP(GR_WISP, 27, 24), DP(GR_WISP, 50, 10), DP(GR_WISP, 8, 33),
};
static const ElevFeat HOLLOW_DOWNS_FEATS[] = {
    EF(HIDDEN, 10, 13, 1, 1), EF(HIDDEN, 28, 10, 1, 1),
    EF(HIDDEN, 4, 32, 1, 1), EF(BRIDGE_H, 24, 20, 7, 2),
};
static const MapObj HOLLOW_DOWNS_OBJS[] = {
    OBJ(BERRY, 46, 29, 34), OBJ(LADDER, 20, 1, 0), OBJ(LADDER, 30, 8, 0),
    OBJ(LADDER, 11, 13, 0), OBJ(LADDER, 29, 10, 0),
};
static const MapObj BARROW_B_OBJS[] = { OBJ(CHEST, 9, 4, 255) };
static const DecorPlace BARROW_DECOR[] = { DP(CR_CANDLES, 4, 3), DP(CR_PLAQUE, 2, 3), DP(CR_PLAQUE, 2, 5) };
static const WildSlot WILD_DOWNS[] = {
    { SP_CALCIPUP, 20, 33, 36, WHEN_ANY }, { SP_DREGCROW, 20, 33, 36, WHEN_ANY },
    { SP_DIGGET, 10, 33, 35, WHEN_ANY }, { SP_SCYTHLING, 10, 34, 37, WHEN_DAY },
    { SP_STRAWSPECT, 10, 34, 37, WHEN_DAY }, { SP_JACKOGRIM, 10, 34, 37, WHEN_NIGHT },
    { SP_OSSIHOUND, 5, 35, 37, WHEN_ANY }, { SP_NOXKIT, 10, 34, 37, WHEN_NIGHT },
    { SP_RATTLEBONE, 2, 36, 37, WHEN_NIGHT },
};

static const char *const ROOT_GALLERY_ROWS[] = {
    "WWWWWWWWWWWWWWWWWWWWWWWW", /*  0 */
    "WWW..................WWW", /*  1 */
    "WW..U..............U..WW", /*  2 */
    "WW...,.........A......WW", /*  3 */
    "WWW...............,..WWW", /*  4 */
    "WWWWW...............WWWW", /*  5 */
    "WWWWW..............WWWWW", /*  6 */
    "WWWWWW............WWWWWW", /*  7 */
    "WWWWWWW..........WWWWWWW", /*  8 */
    "WWWWW...............WWWW", /*  9 */
    "WWWW............,....WWW", /* 10 */
    "WWWW...,.............WWW", /* 11 */
    "WWWWW...............WWWW", /* 12 */
    "WWWWWWW...........WWWWWW", /* 13 */
    "WWWWWWWW........WWWWWWWW", /* 14 */
    "WWWWWWWWW......WWWWWWWWW", /* 15 */
    "WWWWWWWWWW.S..WWWWWWWWWW", /* 16 */
    "WWWWWWWWWWWWWWWWWWWWWWWW", /* 17 */};
static const DecorPlace ROOT_GALLERY_DECOR[] = {
    DP(CR_PLAQUE, 14, 5), DP(CR_BRAZIER, 7, 2), DP(CR_BRAZIER, 16, 2), DP(CR_BRAZIER, 8, 12),
    DP(CR_BRAZIER, 15, 12), DP(CR_STATUE, 6, 4), DP(CR_STATUE, 17, 4), DP(CR_URN, 5, 3),
    DP(CR_URN, 18, 3), DP(CR_URN, 6, 10), DP(CR_URN, 17, 10), DP(CR_CANDLES, 9, 14),
    DP(CR_CANDLES, 14, 14), DP(CR_CANDLES, 11, 2), DP(CR_SKULLS, 7, 7), DP(CR_SKULLS, 16, 7),
    DP(CR_CHAINS, 8, 8), DP(CR_CHAINS, 15, 8),
};
static const char *const DUSK_VAULT_ROWS[] = {
    "WWWWWWWWWWWWWWWWWWWWWWWW", /*  0 */
    "WWWWWWWW...S....WWWWWWWW", /*  1 */
    "WWWWW..............WWWWW", /*  2 */
    "WWW................W.WWW", /*  3 */
    "WW..,..............#A.WW", /*  4 */
    "WW..............,..W..WW", /*  5 */
    "WW.................W..WW", /*  6 */
    "WWW................W.WWW", /*  7 */
    "WWWW................WWWW", /*  8 */
    "WWWW.,..............WWWW", /*  9 */
    "WWWWW............,.WWWWW", /* 10 */
    "WWWWW..............WWWWW", /* 11 */
    "WWWWWW............WWWWWW", /* 12 */
    "WWWWWWW..........WWWWWWW", /* 13 */
    "WWWWWWWW........WWWWWWWW", /* 14 */
    "WWWWWWWWW..U...WWWWWWWWW", /* 15 */
    "WWWWWWWWWWWWWWWWWWWWWWWW", /* 16 */};
static const DecorPlace DUSK_VAULT_DECOR[] = {
    DP(CR_COFFIN, 6, 5), DP(CR_BRAZIER, 12, 7), DP(CR_PEDESTAL, 17, 6),
    DP(CR_CANDLES, 17, 5),
    DP(CR_PLAQUE, 9, 10),
};
static const char *const DUSK_SHORTCUT_OPEN[] = { ".", "." };
static const MapPatch DUSK_VAULT_PATCHES[] = {
    { .flag = FLAG_DUSK_SHORTCUT, .x = 19, .y = 4, .w = 1, .h = 2, .rows = DUSK_SHORTCUT_OPEN },
};

static const MapObj DUSKMERE_WELL_OBJS[] = {
    OBJ(LADDER, 25, 27, 0), OBJ(LADDER, 26, 27, 0),
};
