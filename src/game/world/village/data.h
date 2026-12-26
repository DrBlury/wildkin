/*
 * world/village/data.h -- map rows, stamps, decor, objects and wild slots.
 * Owner: core (the original Maple Village area).
 */

/* ================================================================ */
/*  MAPLE VILLAGE                                                   */
/* ================================================================ */

/*
 * Maple Village lies in a fold of wooded hills on four levels. The Maple Run
 * creek and the lane beside it (the north-south road, edges x 19-20 to
 * WHISPER MEADOW and WILLOW ACRE) run down a ravine (height 0) and pass
 * UNDER the Maple Run bridge (19-22, rows 17-18), which carries the
 * east-west road (edges y 17-18 to MIRROR LAKE and BRAMBLEWOOD) OVER it;
 * side stairs climb from the lane to the lane square (19,10).
 *   North-west (1): home and bakery under the NORTH RIDGE (3, a two-row
 *   face that steps in and out), the market, the raised HEARTH MOUND (2,
 *   stairs 11,11 and 12,16) with the Old Hearth; the west bluff (3) runs
 *   down the edge.
 *   North-east: the ALMANAC KNOLL (3, two-row face, staircase 30,7-8) with
 *   a yard behind the house (a satchel); the sunken BOUT RING (0, steps
 *   29,11) in the east terrace (1).
 *   South-west: HIGH STREET (2) with the Hearth Hall and the shop (stairs
 *   up from the road at 9,19), a two-row face with a jutting edge over the
 *   dell (0): the lily pond runs off the west and south edges, stairs
 *   14,26-27 lead down to it and on to the lane.
 *   South-east (1): the Land Office and the garden house; stairs 26,27 and
 *   the ledge yard 34-36,27 drop into the field by the mill pond, where the
 *   Maple Run leaves by the south edge. A hidden gap in the thicket
 *   (33-34,33, hint: pebbles) leads to a clearing with a satchel.
 * docs/ELEVATION.md explains the height layer below the rows.
 */
static const char *const TOWN_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTT==~~TTTTTTTTTTTTTTTTT", /*  0 */
    "ttttttttttttttttttt==~~ttttttttttttttttt", /*  1 */
    "TTTTT.......TTTTTTT==~~TTTT.........TTTT", /*  2 */
    "ttttt.......ttttttt==~~tttt.........tttt", /*  3 */
    "TTTT..y............==~~...............TT", /*  4 */
    "tttt...............==~~.............r.tt", /*  5 */
    "TTyy...............==~~....========...TT", /*  6 */
    "tt.y...............==~~.......=.....TTtt", /*  7 */
    "TT...##=...........==~~.......=.....ttTT", /*  8 */
    "tt...##=...........==~~.......=....y..tt", /*  9 */
    "TT...========###=====~~.============..TT", /* 10 */
    "tt...=.....=.......==~~.=....=.....=.ytt", /* 11 */
    "TT...=..#######yy..==~~.=.vccccccv.=..TT", /* 12 */
    "ttrr.=..#######....==~~.=.vccccccv.=..tt", /* 13 */
    "..rr.=..#######....==~~.=.vccccccv.=....", /* 14 */
    ".....=..#######....==~~.=.vccccccv.=....", /* 15 */
    "....y=......=......==~~.=..........=....", /* 16 */
    "========================================", /* 17 */
    "========================================", /* 18 */
    "TT.......=.........==~~...=..r......TTTT", /* 19 */
    "tt.......=.........==~~...========..tttt", /* 20 */
    "TT.......=......yy.==~~...=......=....TT", /* 21 */
    "tt.......=.......yy==~~...............tt", /* 22 */
    "TT.......=.........==~~...............TT", /* 23 */
    "tt==###====###===..==~~.............r.tt", /* 24 */
    "..............=....==~~...=.....###y..TT", /* 25 */
    "..............=....==~~...=...........tt", /* 26 */
    "..............=....==~~...=..........y..", /* 27 */
    "~~~~~...ry....=======~~~..==..r....yr.TT", /* 28 */
    "~~~~~~~..yr........==~~~~~....,,,,....tt", /* 29 */
    "~~~~~~~~..yy.......==~~~~~~..,,,,TTTTTTT", /* 30 */
    "~~~~~~~~...rr......==~~~~~~y.,,,,ttttttt", /* 31 */
    "~~~~~~~.TT.TT......==~~~~~~~.,,,,TT...TT", /* 32 */
    "~~~~~~~.tt.tt......==~~~~~~...,,,tt...tt", /* 33 */
    "~~~~~~~TTTTTTTTTTTT==~~~~~TTTTTTTTTTTTTT", /* 34 */
    "~~~~~~~tttttttttttt==~~~~~tttttttttttttt", /* 35 */
};

/* heights (0-3), stairs (^ v < >) and ledges (_): docs/ELEVATION.md */
static const char *const TOWN_ELEV[] = {
    "3333333333333333333000033333333333333333", /*  0 */
    "3333333333333333333000033333333333333333", /*  1 */
    "3333311111333333333000033333333333333333", /*  2 */
    "3333311111113333333000033333333333333333", /*  3 */
    "3333111111111111111000033333333333333333", /*  4 */
    "3333111111111111111000011133333333333333", /*  5 */
    "3333111111111111111000011133333333333333", /*  6 */
    "333311111111111111100001111111^111113333", /*  7 */
    "331111111111111111100001111111^111113333", /*  8 */
    "3311111111111111111000011111111111111333", /*  9 */
    "3311111111111111111<00011111111111111333", /* 10 */
    "33111111111v11111110000110000^0000011333", /* 11 */
    "3311111122222221111000011000000000011333", /* 12 */
    "3311111122222221111000011000000000011333", /* 13 */
    "1111111122222221111000011000000000011111", /* 14 */
    "1111111122222221111000011000000000011111", /* 15 */
    "111111111111^111111000011111111111111111", /* 16 */
    "1111111111111111111000011111111111111111", /* 17 */
    "1111111111111111111000011111111111111111", /* 18 */
    "331111111v111111111000011111111111111111", /* 19 */
    "3322222222222222222000011111111111111111", /* 20 */
    "3322222222222222222000011111111111111111", /* 21 */
    "3322222222222222222000011111111111111111", /* 22 */
    "3322222222222222222000011111111111111111", /* 23 */
    "3322222222222222222000011111111111111111", /* 24 */
    "2222222222222222000000011111111111111111", /* 25 */
    "00000002222200^0000000011111111000111111", /* 26 */
    "00000000000000^00000000000^0000000___000", /* 27 */
    "0000000000000000000000000000000000000000", /* 28 */
    "0000000000000000000000000000000000000000", /* 29 */
    "0000000000000000000000000000000000000000", /* 30 */
    "0000000000000000000000000000000000000000", /* 31 */
    "0000000000000000000000000000000000000000", /* 32 */
    "0000000000000000000000000000000000000000", /* 33 */
    "0000000000000000000000000000000000000000", /* 34 */
    "0000000000000000000000000000000000000000", /* 35 */
};

static const ElevFeat TOWN_FEATS[] = {
    EF(BRIDGE_H, 19, 17, 4, 2),  /* the Maple Run bridge: the road over, the lane under */
    EF(HIDDEN, 33, 33, 2, 1),  /* a gap in the thicket to the SUNSEED */
};

static const char *const MEADOW_ROWS[] = {
    "TtPtttTTTTT==ttTTTTTTtPPtTTTTTTTttpttPPt", /*  0 */
    "TPPPPPttttt==..ttttttPPPPttttttt...PPPPP", /*  1 */
    "TPPPPPPP...==.......PPPPPPPPPP.....PPPPP", /*  2 */
    "tPPPPPPPPP.==.y..wwwPPPPPPPPPp.....PPPPP", /*  3 */
    "PPPPPPPPPP.==.wwwwwwpPPPPPPPPmmmm.gpPPPP", /*  4 */
    "pPPPPppppp,==.wwwwwwwPPPPppppmmmm...pppp", /*  5 */
    "Tpppp,,,,,,===wwwwwwwPPPp.....mmm.mmmmTT", /*  6 */
    "TT.,,,,,,,,====mmwww.ppp.....ymmm.mm..TT", /*  7 */
    "TT..,,,,,,.m===mmmmmm.........ym=mmr..TT", /*  8 */
    "TT...,,,,,..m===mmmmm..........==m....TT", /*  9 */
    "TT....,,,,,.m====mmm...........==.....TT", /* 10 */
    "TT.......,.mmm===m....mmm.....==......TT", /* 11 */
    "TT...TT.....mm.===ry.......====,......TT", /* 12 */
    "TTTTTTT........====r..m==ddd.,,w,.....TT", /* 13 */
    "TTTTTTT.........====.===mdddmwwwwwww,,TT", /* 14 */
    "TTTTTTtwwww......=====mmmdddm.wwwww,TTTT", /* 15 */
    "TTTTTT,wwww......======mmdddPm,wwww,TTTT", /* 16 */
    "TTtTTT,wwwwwww.===.=====mPPPP,,ww,TTTTTT", /* 17 */
    "TT.tTtwwwwwww.==TTT..====ppPP.,,,TTTTTTT", /* 18 */
    "TT.,t,,w,,,,.==TTTt...====.pp..,,TTTTTTT", /* 19 */
    "TT.,,,,,,,,,==tTTT.....====....,,tttTTTT", /* 20 */
    "TT.,,,,,,,,,=..ttt....yr===.........tTTT", /* 21 */
    "TT.,,,,,,,,,=............==..yr......tTT", /* 22 */
    "TT.,,,...,,.=............==...........TT", /* 23 */
    "TT..........==...........==...........TT", /* 24 */
    "TT....yr....=............==...........TT", /* 25 */
    "TT..........=...y.....r..==.sssss.....TT", /* 26 */
    "TT..........==...r...y...==sR~~~~~Rss.TT", /* 27 */
    "TT...........===mm......===.R~~~~~sR..TT", /* 28 */
    "TT..........mmm==m.....====.ss~~~sR...TT", /* 29 */
    "TT....,,,,.mmmmm===....====.ssRsss....TT", /* 30 */
    "TT...,,,,,mmmmmmmm==..===.==..........tT", /* 31 */
    "TT..,,,,,,,,,,,,mmm======..=......ggg..T", /* 32 */
    "TT..,,,,,,,,,,,,mmm..===...==.ggggggg..T", /* 33 */
    "TTTT.,,,,,,,,,,m.....==.....===gggggg..T", /* 34 */
    "TTTTTwwwwww,,,......===.......gggggg..TT", /* 35 */
    "TTTTTTwwwwww,.......===..,,,,.........TT", /* 36 */
    "TTTTTTTwwwww........==..,,,,,..=......TT", /* 37 */
    "TTTTTTTwww....ry...===,,,,,,,........TTT", /* 38 */
    "TTTTTTTwww.....r...===,,,,,,,,,...TTTTTT", /* 39 */
    "TTTTTTTTwwTT.......==....T,,,,,...TTTTTT", /* 40 */
    "TTTTTTTT..TTTTTT...==...TTTTTTTT.TTTTTTT", /* 41 */
    "TTTTTTTTTTTTTTTTTTT==TTTTTTTTTTTTTTTTTTT", /* 42 */
    "ttttttttttttttttttt==ttttttttttttttttttt", /* 43 */
};

static const char *const MEADOW_ELEV[] = {
    "1111111111111111111111111111111111111111", /*  0 */
    "1111111111111111111111111111111111111111", /*  1 */
    "1111111111111111111111111111122222222211", /*  2 */
    "1111111111111111111111111111222222222211", /*  3 */
    "1111111111111111111111111111222222222211", /*  4 */
    "1111111111111111111111111111222222222211", /*  5 */
    "1111111111111111111111111111222222222211", /*  6 */
    "1111111111111111111111111111222222222211", /*  7 */
    "1111111111111111111111111111222222222211", /*  8 */
    "1111111111111111111111111111122222222211", /*  9 */
    "11111111111111111111111111111__^^1__1111", /* 10 */
    "1111111111111111111111111111111111111111", /* 11 */
    "1111111111111111111111111111111111111111", /* 12 */
    "1111111111111111111111111111111111111111", /* 13 */
    "1111111111111111111111111111111111111111", /* 14 */
    "1111111111111111111111111111111111111111", /* 15 */
    "1111111111111111111111111111111111111111", /* 16 */
    "1111111111111111111111111111111111111111", /* 17 */
    "1111111111111111111111111111111111111111", /* 18 */
    "1111111111111111111111111111111111111111", /* 19 */
    "1111111111111111111111111111111111111111", /* 20 */
    "1111111111111111111111111111111111111111", /* 21 */
    "1111111111111111111111111111111111111111", /* 22 */
    "1111111111111111111111111111111111111111", /* 23 */
    "000000000000^^00_____0000^^00_____000000", /* 24 */
    "0000000000000000000000000000000000000000", /* 25 */
    "0000000000000000000000000000000000000000", /* 26 */
    "0000000000000000000000000000000000000000", /* 27 */
    "0000000000000000000000000000000000000000", /* 28 */
    "0000000000000000000000000000000000000000", /* 29 */
    "0000000000000000000000000000000000000000", /* 30 */
    "0000000000000000000000000000001111110000", /* 31 */
    "0000000000000000000000000000011111111100", /* 32 */
    "0000000000000000000000000000011111111100", /* 33 */
    "0000000000000000000000000000>11111111100", /* 34 */
    "0000000000000000000000000000011111111100", /* 35 */
    "0000000000000000000000000000011111111100", /* 36 */
    "0000000000000000000000000000000^0___0000", /* 37 */
    "0000000000000000000000000000000000000000", /* 38 */
    "0000000000000000000000000000000000000000", /* 39 */
    "0000000000000000000000000000000000000000", /* 40 */
    "0000000000000000000000000000000000000000", /* 41 */
    "0000000000000000000000000000000000000000", /* 42 */
    "0000000000000000000000000000000000000000", /* 43 */
};

/* The fallen ridge seals the Rise entrance until the Anvil crest grants STRENGTH. */
static const char *const RISE_ROCKSLIDE_ROWS[] = { "PP", "pp" };
static const MapPatch RISE_GATE_PATCHES[] = {
    { .flag = FLAG_CREST_ANVIL, .invert = 1, .x = 11, .y = 0, .w = 2, .h = 2,
      .rows = RISE_ROCKSLIDE_ROWS },
};
static const char *const RISE_ROWS[] = {
    "PPPPPPPPPPP==PPPPPPPPPPP", /*  0 */
    "PPppppppppp==pppppppppPP", /*  1 */
    "PP..ww.....==.....ww..PP", /*  2 */
    "PP.www.....==.....www.PP", /*  3 */
    "PPwwww..###==###.wwwwwPP", /*  4 */
    "PPwwwww##########wwwwwPP", /*  5 */
    "PPP....##.####.##.w...PP", /*  6 */
    "PPPPP..##.####.##..PPPPP", /*  7 */
    "PPPPP..##########..PPPPP", /*  8 */
    "PPPpp...###==###...ppPPP", /*  9 */
    "PPP........==........PPP", /* 10 */
    "PPp........==........PPP", /* 11 */
    "PP.........===.......pPP", /* 12 */
    "PP,,,,,,,..===.gggggg.PP", /* 13 */
    "PP,,,,,,...===.gggggg.PP", /* 14 */
    "PP.,,,,,...===.gggggg.PP", /* 15 */
    "PPP.,,,,...==.....PPg.PP", /* 16 */
    "PPPPP......==.....PPPPPP", /* 17 */
    "PPPPPPPPPPP==PPPPPPPPPPP", /* 18 */
    "ppppppppppp==ppppppppppp", /* 19 */
};

static const char *const RISE_ELEV[] = {
    "111111111111111111111111", /*  0 */
    "111111111111111111111111", /*  1 */
    "111111111111111111111111", /*  2 */
    "111111111111111111111111", /*  3 */
    "111111111111111111111111", /*  4 */
    "222111111111111111111222", /*  5 */
    "222111111111111111111222", /*  6 */
    "222111111111111111111222", /*  7 */
    "222111111111111111111222", /*  8 */
    "222111111111111111111222", /*  9 */
    "111111111111111111111111", /* 10 */
    "000000___00^^00___000000", /* 11 */
    "000000000000000000000000", /* 12 */
    "000000000000000000000000", /* 13 */
    "000000000000000000000000", /* 14 */
    "000000000000000000000000", /* 15 */
    "000000000000000000000000", /* 16 */
    "000000000000000000000000", /* 17 */
    "000000000000000000000000", /* 18 */
    "000000000000000000000000", /* 19 */
};

static const char *const WOOD_ROWS[] = {
    "PPPPPPPPPPPpppPPPPPPPPPPPPPPPPPPPPPPPPpppPPP", /*  0 */
    "PPPPPPPPpppfffpppppppppppppPPPPpppppppfffPPP", /*  1 */
    "PPPPPPPPfffffwwwfffffffff~~PPPPffffffff.fPPP", /*  2 */
    "PPPPPPPPfffffwwwwwwwffff~~~PPPPffffffpf.fPPP", /*  3 */
    "PPPPPPPPPPffffwwwfwfffff~~~PPPPPff......ppPP", /*  4 */
    "PPPPPPPPPPP..fwwff..ffff~~ppPPppf.......ffPP", /*  5 */
    "PPPPPPppppp..fww==...ff~~~ffppfff.......ffPP", /*  6 */
    "PPppPpffffff...=======~~==ffff...........fPP", /*  7 */
    "PPffp,,,fffff=========~~=====.............PP", /*  8 */
    "PPfff,,,,fff======fff~~~=======,,...=.....PP", /*  9 */
    "PPffff,,,,,,===fffTff~~~fff==========...ffPP", /* 10 */
    "PPffff,,,,,===fffTTT~~~fff,,,===,fffTTTfffPP", /* 11 */
    "PPfff,,,,,,===TTTTTt~~~fff,,,,===fffTTTTTfPP", /* 12 */
    "PPff,,,,,,===TTTTTT~~~~ff,,,,,===TTTTTTTTfPP", /* 13 */
    "Ppfff,,,,,===TTTTTT~~~~ff,,,,,,==tTTTTTTttpP", /* 14 */
    "Pffff,,,,===ftttTTTR~~~fff,,,,,===TTTttTfffP", /* 15 */
    "pfffff,=====ffddTTTRR~~fffff,,,===ttt,,tfffp", /* 16 */
    "===========dddddtttRR~~~fffff,,f============", /* 17 */
    "=====ff====ddddddddff~~~fffff,,,============", /* 18 */
    "PPfffffff===dddddddfff~~fffff,,===,,,,ffffPP", /* 19 */
    "PPfffffff===ddddddRfff~~~fffff,===,,,,,,.fPP", /* 20 */
    "PPffPPffff===dddddffff~~~fffff===,,,,,,,..PP", /* 21 */
    "PPfPPPPfff====ddddfffff~~~fff====....,,,..PP", /* 22 */
    "PPfPPPPfPPP====dddfffff~~~f=====.,,,......PP", /* 23 */
    "PPPPPPPPPPPP=====ff====~~======f,f,,,....fPP", /* 24 */
    "PPPPPPPPPPPpf==========~~====ff.,f,,,...ffPP", /* 25 */
    "PPpPPPPPPPPgggg======ff~~~ffff,,,,,,,,,PPfPP", /* 26 */
    "PPfPPPPPPPpgggggf===fff~~~fff,,,,,,,,,,PPPPP", /* 27 */
    "PPfPPPPpppggggggg===ff~~~~fff,,,,,,,,,,PPPPP", /* 28 */
    "PPfPPPpffgggggggff===~~========,,,,,,,,pPPPP", /* 29 */
    "PPfPPPffPPggggffPP===~~=========ffffff,wPPPP", /* 30 */
    "PPfPPPPPPPPPPPffPPPPP~~~fffff====ffwwffwppPP", /* 31 */
    "PPfpPPPPPPPPPpffPPPPP~~~Pffffff==fffwwffffPP", /* 32 */
    "PPffPPPPPPPPPfffPPPPP~~PPffffff=fffwwwwffwPP", /* 33 */
    "PPPPPPPPPPPPPPPPPPPPP~~PPPPPPP==PPPPPPPfffPP", /* 34 */
    "pppppppppppppppppppppppppppppp==pppppppppppp", /* 35 */
};

static const char *const LAKE_ROWS[] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT", /*  0 */
    "TTttttttttttttttTTTTTTTtttttttttttttttTT", /*  1 */
    "TT..............TTTTTTT...............TT", /*  2 */
    "TT..............TTTTTTTTT.............TT", /*  3 */
    "TT.............TTTTTTTTTT........ryr..TT", /*  4 */
    "TT...==........tTTTTttttt.........ry..TT", /*  5 */
    "TT....=.........tttt..................TT", /*  6 */
    "TT....=====...sssss..........==.......TT", /*  7 */
    "TT........===========........==.......TT", /*  8 */
    "TT.......~~~~~ssssss====....===.......TT", /*  9 */
    "TT..~~~..~~~~~ssssss...==.=====.......TT", /* 10 */
    "TT..~~~~~~~~~~~sssss.....=====wwwwww..TT", /* 11 */
    "TT..~~~~~~~~~~~sssss....====,,,wwwww,,TT", /* 12 */
    "TTs.~~~~~~~~~~~~ssss....===mm,,,www,,,TT", /* 13 */
    "TTs~~~~~~~~~~~~~~~~s...m==mmm,,,,ww,..TT", /* 14 */
    "TTss~~~~~~~~~~~~~~~~~~s.==.m.,,,,,,...TT", /* 15 */
    "TT.R~~~~~~~~~~~~~~~~~~s.==...,,.,.....tt", /* 16 */
    "TTsRR~~~~~sss~~~~~~~~~s.================", /* 17 */
    "TTsRs~~~~sy.ss~~~~~~~~s.================", /* 18 */
    "TTsss~~~~~sss~~~~~~~~s.===tTTTTTT.....TT", /* 19 */
    "TTsss~~~~~~~~~~~~~~~~s.===.tTTTtt.....TT", /* 20 */
    "TTsss~~~~~~~~~~~~~~~~~.==...ttt....,,.TT", /* 21 */
    "TTsRs~~~~~~~~~~~~~~~~~.==.....,,,,,,,,TT", /* 22 */
    "TTsRs~~~~~~~~~~~~~~~~~s===..,,,,,,,T,.TT", /* 23 */
    "TT.RRs~~~~~~~~~~~~~~sss===.,,,,,,,TTT.TT", /* 24 */
    "TT...s~~~~~~~~~~~~~sssss==,,,ggg,,TTTTTT", /* 25 */
    "TT.....~~~~~~~~~~~sssss.==,,,gggg,TTTTTT", /* 26 */
    "TT.......~~~~~~~sssssss.==.gggggg,tTTTTT", /* 27 */
    "Tt.....R...ssssssssss..===..ggggg,,TTtTT", /* 28 */
    "T.......RRR..sRRR......===.....gg,.TT.TT", /* 29 */
    "t..............R.....====.......mm.tt.TT", /* 30 */
    "=========================.......mmmmm.TT", /* 31 */
    "=======================........yymmmmmTT", /* 32 */
    "TT.............................mmyrmmmTT", /* 33 */
    "TT...TTTTTT...TTTTTTTTTTT...TTTTTTT...TT", /* 34 */
    "tttttttttttttttttttttttttttttttttttttttt", /* 35 */
};

static const char *const LAKE_ELEV[] = {
    "1111111111111110000000000111111111111111", /*  0 */
    "1111111111111110000000000111111111111111", /*  1 */
    "1111111111111110000000000111111111111111", /*  2 */
    "1111111111111110000000000111111111111111", /*  3 */
    "1111111111111110000000000111111111111111", /*  4 */
    "1111111111111110000000000111111111111111", /*  5 */
    "000000^^00__0000000000000111111111111111", /*  6 */
    "0000000000000000000000000111111111111111", /*  7 */
    "00000000000000000000000000000^^00___0000", /*  8 */
    "0000000000000000000000000000000000000000", /*  9 */
    "0000000000000000000000000000000000000000", /* 10 */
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
};

static const Stamp TOWN_STAMPS[] = {
    STAMP(T, HOUSE_RED, 5, 4),  /* home */
    STAMP(T, HOUSE_BLUE, 12, 6),  /* bakery */
    STAMP(T, LAB, 27, 1),  /* almanac house, up on the knoll */
    STAMP(T, HEAL, 3, 20),  /* hearth hall, on High Street */
    STAMP(T, SHOP, 10, 20),  /* shop */
    STAMP(T, HOUSE_BLUE, 31, 21),  /* garden house */
    STAMP(T, COURT_CIRCLE, 29, 13),
    STAMP(T, HOUSE_RED, 24, 22),  /* LAND OFFICE (W-EAST: world/east/warps.inc) */
    STAMP(T, SHOP, 13, 29),       /* MAPLE MARKET HALL (revealed once FLAG_PROJECT_MARKET is set) */
};

/* Reserved plaza pad in the south-west dell until Maple Market Hall is built. */
static const char *const TOWN_MARKET_PAD[] = {
    "#####",
    "#...#",
    "#...#",
    "##.##",
};
static const MapPatch TOWN_PATCHES[] = {
    { .flag = FLAG_PROJECT_MARKET, .invert = 1, .x = 13, .y = 29, .w = 5, .h = 4,
      .rows = TOWN_MARKET_PAD },
};

static const DecorPlace TOWN_DECOR[] = {
    DP(OLD_HEARTH, 9, 12), DP(BENCH, 13, 15), DP(STONE_LANTERN, 8, 14), DP(STONE_LANTERN, 14, 12),
    DP(MARKET_STALL, 2, 11), DP(SACKS, 2, 13), DP(CRATE, 4, 13), DP(BARREL, 4, 14),
    DP(MAILBOX, 9, 8), DP(FLOWER_POT, 5, 8), DP(FLOWER_POT, 11, 9), DP(PLANTER, 34, 5),
    DP(LAMP, 6, 11), DP(LAMP, 16, 11), DP(BUSH, 0, 16), DP(BUSH, 39, 16),
    DP(SUNFLOWERS, 4, 5), DP(SUNFLOWERS, 17, 6), DP(WHEELBARROW, 10, 6), DP(BENCH, 24, 6),
    DP(WELL, 16, 20), DP(FLOWER_POT, 8, 21), DP(FLOWER_POT, 15, 23), DP(LAMP, 17, 23),
    DP(BENCH, 3, 25), DP(FLOWER_POT, 10, 25), DP(PLANTER, 8, 25), DP(SIGNPOST, 17, 9),
    DP(SIGNPOST, 26, 6), DP(SIGNPOST, 17, 16), DP(SIGNPOST, 18, 7), DP(SIGNPOST, 2, 16),
    DP(SIGNPOST, 37, 16), DP(SIGNPOST, 8, 22), DP(SIGNPOST, 15, 22), DP(SIGNPOST, 23, 16),
    DP(SIGNPOST, 18, 32), DP(LANTERN_POST, 23, 11), DP(LANTERN_POST, 36, 11), DP(FLAG, 36, 13),
    DP(LAMP, 29, 21), DP(FENCE, 25, 16), DP(FENCE, 26, 16), DP(FENCE, 27, 16),
    DP(FENCE, 28, 16), DP(FENCE, 29, 16), DP(FENCE, 30, 16), DP(FENCE, 31, 16),
    DP(FENCE, 32, 16), DP(FENCE, 33, 16), DP(FENCE_END, 34, 16), DP(BEEHIVE, 36, 22),
    DP(BEEHIVE, 37, 23), DP(SUNFLOWERS, 36, 24), DP(FLOWER_POT, 31, 24), DP(PUMPKINS, 28, 22),
    DP(WOODPILE, 29, 24), DP(HAY_BALE, 27, 31), DP(HAY_BALE, 27, 33), DP(WATER_TROUGH, 29, 28),
    DP(BIG_TREE, 15, 13), DP(BUSH, 37, 21), DP(BUSH, 12, 31), DP(BUSH, 6, 13),
    DP(BENCH, 10, 29), DP(LILY_PADS, 2, 30), DP(LILY_PADS, 4, 32), DP(LILY_PADS, 24, 30),
    DP(LILY_PADS, 23, 32), DP(LILY_PADS, 21, 9), DP(LILY_PADS, 21, 24), DP(ROCK, 10, 33),
    DP(SMALL_FLOWERS, 25, 4), DP(SMALL_FLOWERS, 35, 4), DP(SMALL_FLOWERS, 3, 15), DP(PEBBLES, 30, 25),
    DP(SMALL_FLOWERS, 30, 19), DP(PEBBLES, 31, 33), DP(FALLEN_LEAVES, 35, 9), DP(FALLEN_LEAVES, 3, 8),
};

/* ================================================================ */
/*  Routes                                                          */
/* ================================================================ */

static const DecorPlace MEADOW_DECOR[] = {
    DP(SIGNPOST, 21, 40), DP(SIGNPOST, 13, 2), DP(FENCE, 4, 27), DP(FENCE, 5, 27),
    DP(FENCE, 6, 27), DP(FENCE_END, 7, 27), DP(WATER_TROUGH, 9, 28), DP(HAY_BALE, 10, 27),
    DP(HAY_BALE, 11, 28), DP(SUNFLOWERS, 4, 25), DP(SUNFLOWERS, 11, 25), DP(TENT, 25, 13),
    DP(CAMPFIRE, 26, 15), DP(LOG, 25, 16), DP(WOODPILE, 28, 14), DP(STANDING_STONE, 29, 5),
    DP(STANDING_STONE, 36, 6), DP(STANDING_STONE, 31, 3), DP(STONE_LANTERN, 30, 9), DP(STONE_LANTERN, 33, 9),
    DP(BENCH, 28, 26), DP(LILY_PADS, 30, 28), DP(LILY_PADS, 32, 28), DP(BIG_TREE, 15, 29),
    DP(BIG_TREE, 21, 20), DP(BIG_TREE, 5, 12), DP(LANTERN_POST, 18, 41), DP(LANTERN_POST, 24, 25),
    DP(LANTERN_POST, 14, 7), DP(STUMP, 22, 32), DP(LOG, 27, 36), DP(PICNIC_TABLE, 15, 26),
    DP(ROCK, 13, 22), DP(ROCK, 24, 29), DP(ROCK, 5, 18), DP(ROCK, 34, 22),
    DP(BOULDER, 26, 7), DP(BUSH, 10, 15), DP(BUSH, 23, 36), DP(BUSH, 35, 39),
    DP(BERRY_BUSH, 36, 29), DP(BERRY_BUSH, 3, 31), DP(BERRY_BUSH, 19, 8), DP(FERN, 14, 15),
    DP(FERN, 29, 19), DP(MUSHROOMS, 6, 15), DP(MUSHROOMS, 25, 40), DP(SMALL_FLOWERS, 17, 26),
    DP(SMALL_FLOWERS, 24, 20), DP(SMALL_FLOWERS, 6, 40), DP(SMALL_FLOWERS, 34, 12), DP(PEBBLES, 21, 33),
    DP(PEBBLES, 13, 9), DP(FALLEN_LEAVES, 10, 4), DP(FALLEN_LEAVES, 28, 39),
};

static const DecorPlace RISE_DECOR[] = {
    DP(STORMSTONE, 11, 5), DP(STANDING_STONE, 7, 4), DP(STANDING_STONE, 16, 4), DP(STANDING_STONE, 7, 8),
    DP(STANDING_STONE, 16, 8), DP(CRYSTAL_CLUSTER, 9, 9), DP(CRYSTAL_CLUSTER, 14, 4), DP(CRYSTAL_CLUSTER, 4, 2),
    DP(CRYSTAL_CLUSTER, 19, 2), DP(STONE_LANTERN, 10, 10), DP(STONE_LANTERN, 13, 10), DP(ROCK, 4, 12),
    DP(ROCK, 19, 12), DP(BOULDER, 17, 2), DP(PEBBLES, 9, 6), DP(PEBBLES, 14, 7),
    DP(FERN, 6, 16), DP(FERN, 17, 16), DP(SIGNPOST, 13, 17), DP(FLAG, 4, 16),
    DP(FLAG, 19, 16),
};
#define STORMSTONE_X 11   /* a base cell of the Stormstone decor */
#define STORMSTONE_Y 7

static const Stamp WOOD_STAMPS[] = { STAMP(W, CABIN, 34, 5) };
static const DecorPlace WOOD_DECOR[] = {
    DP(SIGNPOST, 2, 16), DP(SIGNPOST, 33, 10), DP(STUMP, 17, 4), DP(SIGNPOST, 16, 5),
    DP(BRIDGE_H, 22, 7), DP(BRIDGE_H, 23, 7), DP(BRIDGE_H, 22, 8), DP(BRIDGE_H, 23, 8),
    DP(BRIDGE_H, 23, 24), DP(BRIDGE_H, 24, 24), DP(BRIDGE_H, 23, 25), DP(BRIDGE_H, 24, 25),
    DP(BRIDGE_H, 21, 29), DP(BRIDGE_H, 22, 29), DP(BRIDGE_H, 21, 30), DP(BRIDGE_H, 22, 30),
    DP(TENT, 13, 18), DP(CAMPFIRE, 16, 19), DP(WOODPILE, 5, 19), DP(STUMP, 7, 20),
    DP(WOODPILE, 39, 9), DP(BARREL, 33, 6), DP(LANTERN_POST, 38, 9), DP(BENCH, 39, 7),
    DP(STUMP, 30, 34), DP(LILY_PADS, 20, 13), DP(LILY_PADS, 23, 27), DP(WILD_RIVER_FOAM, 21, 16),
    DP(BIG_TREE, 27, 18), DP(BIG_TREE, 8, 21), DP(LANTERN_POST, 10, 15), DP(LANTERN_POST, 26, 9),
    DP(LANTERN_POST, 29, 31), DP(LOG, 19, 9), DP(LOG, 35, 24), DP(STUMP, 26, 21),
    DP(STUMP, 9, 7), DP(MUSHROOMS, 11, 16), DP(MUSHROOMS, 20, 26), DP(MUSHROOMS, 38, 28),
    DP(MUSHROOMS, 4, 28), DP(MUSHROOMS, 27, 9), DP(GLOWCAPS, 15, 22), DP(GLOWCAPS, 28, 15),
    DP(GLOWCAPS, 34, 32), DP(FERN, 12, 11), DP(FERN, 29, 26), DP(FERN, 37, 16),
    DP(FERN, 14, 29), DP(BERRY_BUSH, 13, 22), DP(BERRY_BUSH, 40, 15), DP(BERRY_BUSH, 4, 22),
    DP(FALLEN_LEAVES, 12, 7), DP(FALLEN_LEAVES, 26, 23), DP(FALLEN_LEAVES, 34, 30), DP(FALLEN_LEAVES, 18, 16),
    DP(ROCK, 38, 24), DP(BOULDER, 36, 20),
};

static const Stamp LAKE_STAMPS[] = { STAMP(W, STATION, 27, 3) };
static const DecorPlace LAKE_DECOR[] = {
    DP(SIGNPOST, 36, 16), DP(SIGNPOST, 28, 7), DP(DOCK, 21, 16), DP(DOCK, 20, 16),
    DP(DOCK, 19, 16), DP(DOCK_EDGE, 18, 16), DP(DOCK, 21, 17), DP(DOCK, 20, 17),
    DP(DOCK, 19, 17), DP(DOCK_EDGE, 18, 17), DP(DOCK_POST, 17, 15), DP(DOCK_POST, 17, 18),
    DP(ROWBOAT, 15, 20), DP(CRATE, 23, 15), DP(BARREL, 23, 18), DP(LANTERN_POST, 23, 14),
    DP(BENCH, 33, 4), DP(CRATE_STACK, 26, 5), DP(BARREL, 32, 5), DP(WEATHER_VANE, 36, 3),
    DP(TELESCOPE, 34, 6), DP(STONE_LANTERN, 26, 6), DP(PICNIC_TABLE, 9, 3), DP(CAMPFIRE, 4, 4),
    DP(BENCH, 12, 4), DP(LILY_PADS, 9, 13), DP(LILY_PADS, 12, 23), DP(LILY_PADS, 12, 11),
    DP(LILY_PADS, 7, 24), DP(LILY_PADS, 13, 16), DP(BUOY, 14, 13), DP(BIG_TREE, 36, 20),
    DP(BIG_TREE, 27, 29), DP(ROCK, 3, 5), DP(ROCK, 37, 21), DP(ROCK, 5, 32),
    DP(BOULDER, 35, 32), DP(BUSH, 22, 7), DP(BUSH, 37, 10), DP(BUSH, 26, 16),
    DP(STUMP, 29, 33), DP(SMALL_FLOWERS, 26, 20), DP(SMALL_FLOWERS, 11, 18), DP(PEBBLES, 22, 30),
    DP(PEBBLES, 19, 9), DP(CAMPFIRE, 5, 30), DP(LANTERN_POST, 21, 30), DP(FERN, 36, 14),
    DP(FALLEN_LEAVES, 16, 7),
};

/* ================================================================ */
/*  Interiors                                                       */
/* ================================================================ */

static const char *const HOME_ROWS[] = {
    "GGMGGCGGMGG",
    "ggggggggggg",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    ".....D.....",
};
static const Stamp HOME_STAMPS[] = { STAMP(I, RUG, 4, 6) };
static const DecorPlace HOME_DECOR[] = {
    /* living corner: books, the fire, a table for three */
    DP(BOOKSHELF, 0, 1), DP(FIREPLACE, 3, 1), DP(TV, 5, 2), DP(KIN_PLUSH, 6, 2), DP(CALENDAR, 6, 0),
    DP(TABLE, 1, 4), DP(CHAIR_SIDE, 0, 4), DPF(CHAIR_SIDE, 3, 4), DP(CHAIR_UP, 1, 6), DP(CHAIR_UP, 2, 6),
    DP(CUSHION, 5, 4), DP(PLANT, 0, 6), DP(COAT_RACK, 3, 6),
    /* your corner: shelf terminal, wardrobe, bed and a basket for your kin */
    DP(PC, 7, 1), DP(WARDROBE, 8, 1), DP(PENNANT, 9, 0), DP(DRESSER, 9, 2), DP(BED, 10, 2),
    DP(KIN_BASKET, 10, 4), DP(FLOOR_LAMP, 9, 5), DP(TOY_BOX, 8, 7), DP(SMALL_PLANT, 10, 7),
};

static const char *const BAKERY_ROWS[] = {
    "BBNBBPBBNBB",
    "bbbbbbbbbbb",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    ".....D.....",
};
static const DecorPlace BAKERY_DECOR[] = {
    /* the kitchen wall */
    DP(BRICK_OVEN, 0, 1), DP(STOVE, 2, 1), DP(ICEBOX, 3, 1), DP(SACKS_IN, 4, 2), DP(CALENDAR, 4, 0),
    DP(BREAD_DISPLAY, 7, 1), DP(BARREL_IN, 9, 2), DP(SACKS_IN, 10, 2),
    /* tables for customers */
    DP(TABLE_ROUND, 1, 4), DP(STOOL, 0, 5), DP(STOOL, 3, 5),
    DP(LONG_TABLE, 8, 4), DP(STOOL, 8, 6), DP(STOOL, 10, 6),
    DP(PLANT, 0, 6), DP(SMALL_PLANT, 10, 7), DP(SMALL_RUG, 5, 7),
};

static const char *const LAB_ROWS[] = {
    "RRORRQRRRORRR",
    "rrrrrrrrrrrrr",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    "::::::D::::::",
};
static const DecorPlace LAB_DECOR[] = {
    /* research wall */
    DP(LAB_MACHINE, 0, 1), DP(SPECIMEN_SHELF, 2, 1), DP(BOOKSHELF_SMALL, 3, 1), DP(CHALKBOARD, 3, 0),
    DP(GLOBE, 5, 2), DP(PC, 6, 1), DP(BOOKSHELF, 7, 1), DP(TELESCOPE_IN, 9, 1),
    DP(BOOKSHELF, 10, 1), DP(MAP_POSTER, 10, 0), DP(GRANDFATHER_CLOCK, 12, 1),
    /* the floor */
    DP(AQUARIUM, 0, 4), DP(DESK, 9, 5), DP(CHAIR_UP, 9, 6), DP(MICROSCOPE, 11, 5),
    DP(DISPLAY_CASE, 2, 7), DP(PLANT, 0, 7), DP(PLANT, 12, 7), DP(SMALL_RUG, 5, 8),
};

static const char *const SHOP_ROWS[] = {
    "BBNBBKBBNBB",
    "bbbbbbbbbbb",
    ":::::::::::",
    "<==>:::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::::::::",
    ":::::D:::::",
};
static const DecorPlace SHOP_DECOR[] = {
    DP(BARREL_IN, 0, 2), DP(SACKS_IN, 3, 2), DP(PENNANT, 1, 0), DP(CALENDAR, 3, 0),
    DP(SHOP_SHELF, 5, 1), DP(SHOP_SHELF, 7, 1), DP(LANTERN_RACK, 9, 1),
    DP(DISPLAY_CASE, 6, 5), DP(BARREL_IN, 9, 5), DP(SACKS_IN, 10, 5),
    DP(PLANT, 10, 6), DP(SMALL_PLANT, 0, 7), DP(SMALL_RUG, 5, 7),
};

static const char *const REST_ROWS[] = {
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
static const Stamp REST_STAMPS[] = { STAMP(I, RUG, 4, 6) };
static const DecorPlace REST_DECOR[] = {
    /* behind the counter: lanterns resting and the hearth resonator */
    DP(PLANT, 0, 1), DP(LANTERN_RACK, 3, 1), DP(HEAL_MACHINE, 7, 1), DP(FLOOR_LAMP, 9, 1), DP(PC, 10, 1),
    DP(PENNANT, 1, 0), DP(CALENDAR, 9, 0),
    /* the waiting room */
    DP(TABLE_ROUND, 1, 5), DP(CHAIR, 1, 4), DP(CHAIR, 2, 4), DP(TEA_SET, 0, 6),
    DP(AQUARIUM, 9, 4), DP(KIN_BASKET, 8, 6), DP(KIN_BASKET, 10, 6), DP(SMALL_PLANT, 10, 7),
};

static const char *const GARDEN_ROWS[] = {
    "GGMGGYGGMGG",
    "ggggggggggg",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    ".....D.....",
};
static const DecorPlace GARDEN_DECOR[] = {
    DP(BOOKSHELF, 0, 1), DP(PLANT, 2, 1), DP(SMALL_PLANT, 3, 2), DP(CACTUS, 4, 2), DP(FLOWER_VASE, 6, 2),
    DP(CALENDAR, 7, 0), DP(DRESSER, 9, 2), DP(BED, 10, 2),
    DP(TABLE, 4, 4), DP(CHAIR, 4, 3), DP(CHAIR, 5, 3), DP(CHAIR_UP, 4, 6),
    DP(PLANT, 0, 6), DP(PLANT, 10, 6), DP(SMALL_PLANT, 1, 7), DP(CACTUS, 9, 7), DP(SMALL_RUG, 5, 7),
};

static const char *const CABIN_ROWS[] = {
    "GGMGGCGGMGG",
    "ggggggggggg",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    "...........",
    ".....D.....",
};
static const DecorPlace CABIN_DECOR[] = {
    DP(BOOKSHELF, 0, 1), DP(FIREPLACE, 3, 1), DP(BOOKSHELF_SMALL, 6, 1), DP(MAP_POSTER, 6, 0),
    DP(TELESCOPE_IN, 8, 1), DP(BED, 10, 2),
    DP(TABLE, 5, 4), DP(CHAIR, 5, 3), DP(CHAIR, 6, 3),
    DP(PLANT, 0, 6), DP(SACKS_IN, 1, 7), DP(KIN_BASKET, 9, 6), DP(COAT_RACK, 10, 6),
};

static const char *const STATION_ROWS[] = {
    "BBNBBKBBBNBBB",
    "bbbbbbbbbbbbb",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    "::::::D::::::",
};
static const DecorPlace STATION_DECOR[] = {
    /* instruments along the wall */
    DP(LAB_MACHINE, 0, 1), DP(SPECIMEN_SHELF, 2, 1), DP(AQUARIUM, 3, 2), DP(CHALKBOARD, 3, 0),
    DP(TELEGRAPH, 6, 2), DP(MAP_POSTER, 7, 0), DP(TELESCOPE_IN, 9, 1), DP(BOOKSHELF, 10, 1),
    DP(PC, 12, 1),
    /* a cot and a workbench */
    DP(BED, 0, 3), DP(DESK, 1, 5), DP(CHAIR_UP, 1, 6), DP(MICROSCOPE, 3, 5),
    DP(DISPLAY_CASE, 9, 5), DP(GLOBE, 11, 5),
    DP(PLANT, 12, 6), DP(SMALL_PLANT, 0, 7), DP(SMALL_RUG, 6, 7),
};

static const char *const MARKET_ROWS[] = {
    "WWnWWpWWkWWnW",
    "wwwwwwwwwwwww",
    ":::::::::::::",
    "::::<===>::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    ":::::::::::::",
    "::::::D::::::",
};
static const Stamp MARKET_STAMPS[] = { STAMP(I, RUG, 5, 6) };
static const DecorPlace MARKET_DECOR[] = {
    DP(LANTERN_RACK, 0, 1), DP(SHOP_SHELF, 2, 1), DP(MAP_POSTER, 5, 0),
    DP(SHOP_SHELF, 9, 1), DP(LANTERN_RACK, 11, 1),
    DP(BREAD_DISPLAY, 0, 4), DP(DISPLAY_CASE, 10, 4),
    DP(BARREL_IN, 0, 6), DP(SACKS_IN, 1, 6),
    DP(PLANT, 12, 6), DP(SMALL_PLANT, 11, 7),
};


/* Wild kin (visible in tall grass and reeds) */
static const WildSlot WILD_MEADOW[] = {
    { SP_NIBBIT, 24, 2, 5 }, { SP_PUFFOWL, 20, 3, 6 }, { SP_ZAPPET, 14, 3, 7 },
    { SP_SKYWISP, 12, 4, 7 }, { SP_THORNIP, 10, 3, 6 }, { SP_DANDELAMB, 6, 3, 5 },
    { SP_VOLTUX, 8, 5, 9 },
};
static const WildSlot WILD_WOOD[] = {
    { SP_THORNIP, 18, 4, 8 }, { SP_MOSSHELL, 16, 5, 9 }, { SP_NIBBIT, 12, 4, 7 },
    { SP_SKYWISP, 12, 5, 9 }, { SP_CINDERUB, 10, 6, 10 }, { SP_GOLEMIT, 8, 6, 9 },
    { SP_WISPIRE, 6, 7, 11 }, { SP_FLARIX, 5, 5, 8 },
};
static const WildSlot WILD_LAKE[] = {
    { SP_BUBBLIN, 20, 5, 9 }, { SP_AQUAPO, 12, 5, 8 }, { SP_GOLEMIT, 12, 6, 10 },
    { SP_ZAPPET, 10, 6, 9 }, { SP_PUFFOWL, 10, 6, 9 }, { SP_FROSTOAT, 8, 7, 11 },
    { SP_SKYWISP, 8, 6, 9 },
};
static const WildSlot WILD_RISE[] = {
    { SP_VOLTUX, 25, 9, 13 }, { SP_ZAPPET, 25, 9, 12 }, { SP_GOLEMIT, 20, 9, 12 },
    { SP_PUFFOWL, 15, 9, 12 }, { SP_FROSTOAT, 10, 10, 13 }, { SP_STORMHAWK, 5, 14, 15 },
};

