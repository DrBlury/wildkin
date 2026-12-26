/*
 * Sound effects & procedural monster cries on the four DMG-style PSG channels.
 *
 *   ch1  square with hardware sweep   ch2  square
 *   ch3  4-bit wave (soft pads/body)  ch4  noise
 *
 * Every effect is one to three short tracks, each a list of notes on one
 * channel. sfx_update() (called once per frame) steps the notes: it
 * starts each note (restart bit) and slides its pitch. An effect only
 * takes a channel that is idle or playing something of equal or lower
 * priority, so a text blip never cuts a level-up jingle or monster cry short.
 *
 * Procedural monster cries (sfx_play_cry) synthesize a distinct multi-channel
 * retro Game Boy cry for every species from its type(s), weight, speed,
 * rarity, and species ID hash, with expressive modes (normal, faint, happy,
 * fierce).
 *
 * The effects are silent while opt.sound is 0. Music plays on Direct Sound
 * (music.c) and ducks strongly during fanfares (priority 5) and gently during
 * monster cries so every voice stays crisp and balanced.
 *
 * Host builds map the I/O registers to plain memory, so the tests run the
 * sequencer too.
 */

/* ---------------- registers ---------------- */

#define SREG_SND1_SWEEP  REG16(0x060)
#define SREG_SND1_ENV    REG16(0x062)
#define SREG_SND1_FREQ   REG16(0x064)
#define SREG_SND2_ENV    REG16(0x068)
#define SREG_SND2_FREQ   REG16(0x06C)
#define SREG_SND3_SEL    REG16(0x070)
#define SREG_SND3_VOL    REG16(0x072)
#define SREG_SND3_FREQ   REG16(0x074)
#define SREG_SND4_ENV    REG16(0x078)
#define SREG_SND4_FREQ   REG16(0x07C)
#define SREG_SNDCNT_L    REG16(0x080)
#define SREG_SNDCNT_H    REG16(0x082)
#define SREG_SNDCNT_X    REG16(0x084)
#define SREG_WAVE(i)     REG32(0x090 + (i) * 4)

/* ---------------- ids ---------------- */

enum {
    SFX_NONE,
    /* menus and field (original IDs preserved intact) */
    SFX_CURSOR, SFX_CONFIRM, SFX_CANCEL, SFX_ERROR, SFX_BUMP, SFX_DOOR, SFX_TEXT,
    SFX_SAVE, SFX_ITEM, SFX_HEAL, SFX_LEVEL_UP, SFX_EXCLAIM, SFX_LEDGE, SFX_GROW,
    SFX_LORE, SFX_BUY, SFX_RUSTLE,
    /* battle: hits */
    SFX_HIT_LIGHT, SFX_HIT, SFX_HIT_STRONG, SFX_WEAK_SPOT, SFX_PERFECT, SFX_SHRUGGED,
    SFX_MISS,
    /* battle: move flavour by type */
    SFX_SWING, SFX_FIRE, SFX_SPLASH, SFX_LEAF, SFX_ZAP, SFX_ICE, SFX_ROCK, SFX_WIND,
    SFX_DREAM, SFX_BUZZ, SFX_DUSK, SFX_VENOM, SFX_WYRM,
    /* battle: other */
    SFX_CHARGE, SFX_THUNDER, SFX_ROAR, SFX_DRAIN, SFX_SPARKLE, SFX_STAT_UP,
    SFX_STAT_DOWN, SFX_STATUS, SFX_DOZE, SFX_THROW, SFX_WOBBLE, SFX_BEFRIEND,
    SFX_RUN, SFX_SEND_OUT, SFX_TRAIT, SFX_WIPE, SFX_BREAK_FREE,
    /* battle: the four newer types, halls and legends */
    SFX_HOLLOW, SFX_RELIC, SFX_METAL, SFX_ASTRAL, SFX_KNELL, SFX_BANNER, SFX_VICTORY,

    /* ---- expanded UI & menu cues ---- */
    SFX_MENU_OPEN, SFX_MENU_CLOSE, SFX_TAB, SFX_PAGE, SFX_SORT, SFX_EQUIP,
    SFX_TYPE_KEY, SFX_ERASE,

    /* ---- expanded overworld, terrain & travel ---- */
    SFX_STEP_GRASS, SFX_STEP_STONE, SFX_STEP_WATER, SFX_STEP_SNOW,
    SFX_STAIRS, SFX_WARP, SFX_SECRET, SFX_BIKE_BELL, SFX_SURF_WAVE,
    SFX_ICE_SLIDE, SFX_FLY_WHOOSH, SFX_SWITCH, SFX_BOULDER,

    /* ---- farm, craft, fusion, quests & world events ---- */
    SFX_TILL, SFX_PLANT, SFX_WATER_POUR, SFX_HARVEST,
    SFX_SIZZLE, SFX_BUBBLE, SFX_ANVIL, SFX_TUNE_LOCK, SFX_LOOM_SPIN,
    SFX_QUEST_NEW, SFX_QUEST_DONE, SFX_CHIME_DAWN, SFX_THUNDER_DIST,

    /* ---- evolution & battle UI ---- */
    SFX_EVO_PULSE, SFX_EVO_FLASH, SFX_EVO_CANCEL,
    SFX_HP_LOW, SFX_XP_TICK, SFX_CATCH_BOUNCE, SFX_CATCH_CLICK,
    SFX_DEFEAT, SFX_KEEPER_POSE,

    /* ---- battle move animation beats (anim.c / anim3d.c / anim_rune.c) ---- */
    SFX_WINDUP, SFX_LAUNCH, SFX_SLASH, SFX_BITE, SFX_BEAM, SFX_SHIELD,
    SFX_EXPLODE, SFX_VORTEX, SFX_LASER, SFX_CHIME_RUNE, SFX_QUAKE_RUMBLE,
    SFX_HEAL_CHIME, SFX_MULTI_TICK, SFX_DEBUFF_HEX, SFX_BUFF_SURGE,
    SFX_CRACKLE, SFX_TELEPORT_ZIP,
    SFX_ERUPT, SFX_SHATTER, SFX_CHAIN, SFX_GRAVITY, SFX_SONIC,
    SFX_COUNTER_GLINT, SFX_STING,

    SFX_COUNT
};

/* Monster cry expression modes for sfx_play_cry(species, mode). */
enum {
    CRY_NORMAL,   /* standard send-out / Almanac cry */
    CRY_FAINT,    /* slowed, descending cry when a kin dozes/faints */
    CRY_HAPPY,    /* brighter upbeat cry on evolve, befriend, fusion, naming */
    CRY_FIERCE,   /* bolder wild encounter / Hall Master / Legend roar-cry */
};

/* ---------------- note data ---------------- */

enum {
    SN_C2 = 36, SN_Cs2 = 37, SN_D2 = 38, SN_Eb2 = 39, SN_E2 = 40, SN_F2 = 41, SN_Fs2 = 42,
    SN_G2 = 43, SN_Ab2 = 44, SN_A2 = 45, SN_Bb2 = 46, SN_B2 = 47,
    SN_C3 = 48, SN_Cs3 = 49, SN_D3 = 50, SN_Eb3 = 51, SN_E3 = 52, SN_F3 = 53, SN_Fs3 = 54,
    SN_G3 = 55, SN_Ab3 = 56, SN_A3 = 57, SN_Bb3 = 58, SN_B3 = 59,
    SN_C4 = 60, SN_Cs4 = 61, SN_D4 = 62, SN_Eb4 = 63, SN_E4 = 64, SN_F4 = 65, SN_Fs4 = 66,
    SN_G4 = 67, SN_Ab4 = 68, SN_A4 = 69, SN_Bb4 = 70, SN_B4 = 71,
    SN_C5 = 72, SN_Cs5 = 73, SN_D5 = 74, SN_Eb5 = 75, SN_E5 = 76, SN_F5 = 77, SN_Fs5 = 78,
    SN_G5 = 79, SN_Ab5 = 80, SN_A5 = 81, SN_Bb5 = 82, SN_B5 = 83,
    SN_C6 = 84, SN_Cs6 = 85, SN_D6 = 86, SN_Eb6 = 87, SN_E6 = 88, SN_F6 = 89, SN_Fs6 = 90,
    SN_G6 = 91, SN_Ab6 = 92, SN_A6 = 93, SN_Bb6 = 94, SN_B6 = 95,
    SN_C7 = 96, SN_Cs7 = 97, SN_D7 = 98, SN_Eb7 = 99, SN_E7 = 100, SN_F7 = 101, SN_Fs7 = 102,
    SN_G7 = 103, SN_Ab7 = 104, SN_A7 = 105, SN_Bb7 = 106, SN_B7 = 107,
};

/* 11-bit square frequency for MIDI notes 36..107 (131072 / (2048 - n) Hz). */
static const u16 SFX_NOTE_FREQ[72] = {
    44, 157, 263, 363, 457, 547, 631, 711, 786, 856, 923, 986, 1046, 1102, 1155, 1205,
    1253, 1297, 1339, 1379, 1417, 1452, 1486, 1517, 1547, 1575, 1602, 1627, 1650, 1673,
    1694, 1714, 1732, 1750, 1767, 1783, 1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881,
    1890, 1899, 1907, 1915, 1923, 1930, 1936, 1943, 1949, 1954, 1959, 1964, 1969, 1974,
    1978, 1982, 1985, 1989, 1992, 1995, 1998, 2001, 2004, 2006, 2009, 2011, 2013, 2015,
};

/*
 * One note. Squares: note = MIDI number (0 = rest), env = NRx2 (volume << 4
 * | increase << 3 | step), arg = duty 0..3, slide = frequency units per
 * frame, sweep = NR10 (ch1 only). Wave: env = volume code (1 full, 2 half,
 * 3 quarter), arg = waveform. Noise: note = NR43 (clock shift << 4 |
 * 7-bit << 3 | ratio), env = NR42. len 0 ends the track.
 */
typedef struct { u8 len, note, env, arg; s8 slide; u8 sweep; } SfxNote;

#define SQ(l, n, e, d)          { l, n, e, d, 0, 0 }
#define SQS(l, n, e, d, s)      { l, n, e, d, s, 0 }
#define SW(l, n, e, d, sw)      { l, n, e, d, 0, sw }
#define NZ(l, n, e)             { l, n, e, 0, 0, 0 }
#define WV(l, n, v, w, s)       { l, n, v, w, s, 0 }
#define REST(l)                 { l, 0, 0, 0, 0, 0 }
#define SEND                    { 0, 0, 0, 0, 0, 0 }

enum { SWAVE_SINE, SWAVE_TRI, SWAVE_BUZZ, SWAVE_HOLLOW, SWAVE_COUNT };

typedef struct { u8 ch, prio; const SfxNote *notes; } SfxTrack;
typedef struct { SfxTrack t[3]; } SfxDef;

/* ---- menus / field ---- */
static const SfxNote sfxn_cursor[] = { SQ(3, SN_E6, 0x71, 2), SEND };
static const SfxNote sfxn_confirm[] = { SQ(3, SN_C6, 0xA1, 2), SQ(7, SN_G6, 0xA2, 2), SEND };
static const SfxNote sfxn_cancel[] = { SQ(3, SN_G5, 0x91, 2), SQ(7, SN_C5, 0x92, 2), SEND };
static const SfxNote sfxn_error[] = { SQ(5, SN_A3, 0xB1, 3), REST(2), SQ(9, SN_A3, 0xB2, 3), SEND };
static const SfxNote sfxn_bump_n[] = { NZ(6, 0x74, 0xA1), SEND };
static const SfxNote sfxn_bump_s[] = { SW(6, SN_A3, 0x81, 2, 0x1B), SEND };
static const SfxNote sfxn_door_n[] = { NZ(3, 0x61, 0x60), NZ(3, 0x51, 0x70), NZ(3, 0x41, 0x80), NZ(9, 0x31, 0x93), SEND };
static const SfxNote sfxn_door_s[] = { SQ(4, SN_E4, 0x62, 1), SQ(9, SN_B4, 0x63, 1), SEND };
static const SfxNote sfxn_text[] = { SQ(2, SN_D6, 0x31, 2), SEND };
static const SfxNote sfxn_save_a[] = {
    SQ(4, SN_C5, 0xB1, 2), SQ(4, SN_E5, 0xB1, 2), SQ(4, SN_G5, 0xB1, 2), SQ(14, SN_C6, 0xB3, 2), SEND };
static const SfxNote sfxn_save_b[] = {
    REST(2), SQ(4, SN_C5, 0x51, 2), SQ(4, SN_E5, 0x51, 2), SQ(4, SN_G5, 0x51, 2), SQ(12, SN_C6, 0x53, 2), SEND };
static const SfxNote sfxn_item_a[] = {
    SQ(5, SN_G5, 0xB2, 2), SQ(5, SN_C6, 0xB2, 2), SQ(5, SN_E6, 0xB2, 2), SQ(5, SN_G6, 0xB2, 2),
    REST(2), SQ(4, SN_E6, 0xA1, 2), SQ(20, SN_G6, 0xB4, 2), SEND };
static const SfxNote sfxn_item_b[] = {
    SQ(5, SN_E5, 0x82, 1), SQ(5, SN_G5, 0x82, 1), SQ(5, SN_C6, 0x82, 1), SQ(5, SN_E6, 0x82, 1),
    REST(2), SQ(4, SN_C6, 0x71, 1), SQ(20, SN_E6, 0x84, 1), SEND };
static const SfxNote sfxn_heal_a[] = {
    SQ(6, SN_C5, 0xA2, 1), SQ(6, SN_E5, 0xA2, 1), SQ(6, SN_G5, 0xA2, 1), SQ(6, SN_C6, 0xA2, 1),
    SQ(6, SN_E5, 0xA2, 1), SQ(6, SN_G5, 0xA2, 1), SQ(6, SN_C6, 0xA2, 1), SQ(24, SN_E6, 0xA5, 1), SEND };
static const SfxNote sfxn_heal_w[] = {
    WV(24, SN_C4, 2, SWAVE_SINE, 0), WV(24, SN_G3, 2, SWAVE_SINE, 0), WV(24, SN_C4, 3, SWAVE_SINE, 0), SEND };
static const SfxNote sfxn_lvl_a[] = {
    SQ(4, SN_C5, 0xC1, 2), SQ(4, SN_E5, 0xC1, 2), SQ(4, SN_G5, 0xC1, 2), SQ(4, SN_C6, 0xC1, 2),
    REST(2), SQ(4, SN_G5, 0xB1, 2), SQ(18, SN_C6, 0xB4, 2), SEND };
static const SfxNote sfxn_lvl_b[] = {
    SQ(4, SN_E4, 0x81, 1), SQ(4, SN_G4, 0x81, 1), SQ(4, SN_C5, 0x81, 1), SQ(4, SN_E5, 0x81, 1),
    REST(2), SQ(4, SN_E5, 0x71, 1), SQ(18, SN_G5, 0x74, 1), SEND };
static const SfxNote sfxn_excl_a[] = { SQ(4, SN_B5, 0xD1, 2), SQ(12, SN_E6, 0xD2, 2), SEND };
static const SfxNote sfxn_excl_b[] = { SQ(4, SN_B6, 0x71, 1), SQ(12, SN_E7, 0x72, 1), SEND };
static const SfxNote sfxn_ledge_s[] = { SW(10, SN_G4, 0xB2, 2, 0x14), SEND };
static const SfxNote sfxn_ledge_n[] = { REST(12), NZ(5, 0x64, 0x81), SEND };
static const SfxNote sfxn_grow_a[] = {
    SQ(4, SN_C5, 0xB1, 2), SQ(4, SN_E5, 0xB1, 2), SQ(4, SN_G5, 0xB1, 2), SQ(4, SN_C6, 0xB1, 2),
    SQ(4, SN_E6, 0xB1, 2), SQ(4, SN_G6, 0xB1, 2), SQ(22, SN_C7, 0xB5, 2), SEND };
static const SfxNote sfxn_grow_b[] = {
    REST(2), SQ(4, SN_G4, 0x71, 1), SQ(4, SN_C5, 0x71, 1), SQ(4, SN_E5, 0x71, 1), SQ(4, SN_G5, 0x71, 1),
    SQ(4, SN_C6, 0x71, 1), SQ(20, SN_E6, 0x75, 1), SEND };
static const SfxNote sfxn_grow_w[] = {
    WV(12, SN_C3, 2, SWAVE_TRI, 0), WV(12, SN_G3, 2, SWAVE_TRI, 0), WV(24, SN_C4, 1, SWAVE_SINE, 0), SEND };
static const SfxNote sfxn_lore_a[] = { SQ(6, SN_E6, 0xA3, 2), SQ(28, SN_B6, 0xA6, 2), SEND };
static const SfxNote sfxn_lore_b[] = { REST(4), SQ(6, SN_B5, 0x63, 2), SQ(26, SN_E6, 0x66, 2), SEND };
static const SfxNote sfxn_buy[] = { SQ(3, SN_B5, 0xB1, 2), SQ(14, SN_E6, 0xB3, 2), SEND };
static const SfxNote sfxn_rustle[] = { NZ(3, 0x23, 0x51), NZ(3, 0x33, 0x41), NZ(4, 0x23, 0x31), SEND };

/* ---- battle: hits ---- */
static const SfxNote sfxn_hitl_n[] = { NZ(2, 0x22, 0xA1), NZ(6, 0x44, 0x91), SEND };
static const SfxNote sfxn_hitl_s[] = { SW(5, SN_E4, 0x81, 2, 0x1A), SEND };
static const SfxNote sfxn_hit_n[] = { NZ(2, 0x12, 0xE1), NZ(9, 0x44, 0xC1), SEND };
static const SfxNote sfxn_hit_s[] = { SW(7, SN_C4, 0xC1, 2, 0x19), SEND };
static const SfxNote sfxn_hits_n[] = { NZ(3, 0x02, 0xF1), NZ(16, 0x55, 0xF2), SEND };
static const SfxNote sfxn_hits_s[] = { SW(12, SN_G3, 0xF2, 2, 0x29), SEND };
static const SfxNote sfxn_weak_p[] = { SQ(3, SN_C7, 0xC1, 2), SQ(10, SN_G6, 0xA2, 2), SEND };
static const SfxNote sfxn_perf_n[] = { NZ(2, 0x00, 0xF1), NZ(4, 0x21, 0xE1), NZ(14, 0x52, 0xC2), SEND };
static const SfxNote sfxn_perf_p[] = { SQ(2, SN_E7, 0xE1, 3), SQ(4, SN_B6, 0xD1, 2), SQ(12, SN_E7, 0xA3, 2), SEND };
static const SfxNote sfxn_shrug_n[] = { NZ(7, 0x66, 0x91), SEND };
static const SfxNote sfxn_shrug_s[] = { SQS(8, SN_E3, 0x81, 1, -6), SEND };
static const SfxNote sfxn_miss[] = { NZ(3, 0x53, 0x40), NZ(3, 0x43, 0x60), NZ(3, 0x33, 0x70), NZ(7, 0x23, 0x72), SEND };

/* ---- battle: move flavour ---- */
static const SfxNote sfxn_swing[] = { NZ(3, 0x42, 0x60), NZ(5, 0x32, 0x82), SEND };
static const SfxNote sfxn_fire_n[] = { NZ(8, 0x51, 0x5D), NZ(22, 0x41, 0xC3), SEND };
static const SfxNote sfxn_fire_s[] = { SQS(14, SN_C3, 0x62, 3, 4), SEND };
static const SfxNote sfxn_splash_n[] = { NZ(3, 0x21, 0xC1), NZ(14, 0x33, 0xA2), SEND };
static const SfxNote sfxn_splash_s[] = {
    SQS(4, SN_C5, 0x71, 2, 20), SQS(4, SN_E5, 0x61, 2, 20), SQS(5, SN_D5, 0x51, 2, 20), SEND };
static const SfxNote sfxn_leaf_n[] = { NZ(3, 0x31, 0x50), NZ(8, 0x21, 0x72), SEND };
static const SfxNote sfxn_leaf_s[] = { SQ(3, SN_E6, 0x41, 1), SQ(7, SN_A6, 0x42, 1), SEND };
static const SfxNote sfxn_zap_s[] = {
    SQ(2, SN_C6, 0xD1, 0), SQ(2, SN_C7, 0xD1, 0), SQ(2, SN_G5, 0xD1, 0), SQ(2, SN_G6, 0xD1, 0),
    SQ(2, SN_D6, 0xC1, 0), SQ(7, SN_D7, 0xB2, 0), SEND };
static const SfxNote sfxn_zap_n[] = { NZ(14, 0x08, 0xA2), SEND };
static const SfxNote sfxn_ice_s[] = {
    SQ(3, SN_E7, 0x91, 1), SQ(3, SN_C7, 0x81, 1), SQ(3, SN_G7, 0x71, 1), SQ(9, SN_D7, 0x62, 1), SEND };
static const SfxNote sfxn_ice_n[] = { NZ(9, 0x10, 0x52), SEND };
static const SfxNote sfxn_rock_n[] = { NZ(22, 0x77, 0xC3), SEND };
static const SfxNote sfxn_rock_s[] = { SQS(14, SN_E2, 0x92, 3, -1), SEND };
static const SfxNote sfxn_wind[] = { NZ(8, 0x33, 0x2D), NZ(18, 0x33, 0xA3), SEND };
static const SfxNote sfxn_dream[] = {
    WV(6, SN_E5, 1, SWAVE_SINE, 6), WV(6, SN_G5, 1, SWAVE_SINE, -6), WV(6, SN_E5, 1, SWAVE_SINE, 6),
    WV(12, SN_B5, 2, SWAVE_SINE, -4), SEND };
static const SfxNote sfxn_buzz[] = {
    SQ(2, SN_A4, 0x92, 0), SQ(2, SN_B4, 0x92, 0), SQ(2, SN_A4, 0x92, 0), SQ(2, SN_B4, 0x92, 0),
    SQ(2, SN_A4, 0x82, 0), SQ(2, SN_B4, 0x82, 0), SQ(2, SN_A4, 0x72, 0), SQ(4, SN_B4, 0x72, 0), SEND };
static const SfxNote sfxn_dusk_s[] = { SQS(22, SN_G3, 0xA3, 1, -3), SEND };
static const SfxNote sfxn_dusk_n[] = { NZ(18, 0x74, 0x63), SEND };
static const SfxNote sfxn_venom[] = {
    SQS(3, SN_C4, 0x81, 1, 30), SQS(3, SN_E4, 0x71, 1, 30), SQS(3, SN_B3, 0x81, 1, 30),
    SQS(5, SN_D4, 0x61, 1, 30), SEND };
static const SfxNote sfxn_wyrm_n[] = { NZ(26, 0x75, 0xF3), SEND };
static const SfxNote sfxn_wyrm_s[] = { SQS(26, SN_G2, 0xD3, 3, -1), SEND };

/* ---- battle: other ---- */
static const SfxNote sfxn_charge[] = { SQS(30, SN_C4, 0x4B, 2, 8), SQ(4, SN_C6, 0x91, 2), SEND };
static const SfxNote sfxn_thunder_n[] = { NZ(3, 0x01, 0xF1), NZ(32, 0x65, 0xF4), SEND };
static const SfxNote sfxn_thunder_s[] = { SQ(3, SN_C7, 0xF1, 0), SQS(10, SN_C5, 0xB2, 0, -20), SEND };
static const SfxNote sfxn_roar_n[] = { NZ(32, 0x86, 0xF4), SEND };
static const SfxNote sfxn_roar_a[] = { SQS(30, SN_E2, 0xF4, 3, -1), SEND };
static const SfxNote sfxn_roar_b[] = { SQS(30, SN_B2, 0xC4, 2, -1), SEND };
static const SfxNote sfxn_drain[] = { SQS(18, SN_C6, 0x93, 1, -8), SEND };
static const SfxNote sfxn_sparkle_a[] = {
    SQ(4, SN_G6, 0x81, 1), SQ(4, SN_C7, 0x81, 1), SQ(4, SN_E7, 0x71, 1), SQ(4, SN_G6, 0x71, 1),
    SQ(4, SN_C7, 0x61, 1), SQ(10, SN_E7, 0x53, 1), SEND };
static const SfxNote sfxn_sparkle_w[] = { WV(40, SN_C5, 3, SWAVE_SINE, 0), SEND };
static const SfxNote sfxn_statup[] = {
    SQ(3, SN_C5, 0xA1, 2), SQ(3, SN_E5, 0xA1, 2), SQ(3, SN_G5, 0xA1, 2), SQ(3, SN_C6, 0xA1, 2),
    SQ(9, SN_E6, 0xA2, 2), SEND };
static const SfxNote sfxn_statdown[] = {
    SQ(3, SN_C6, 0xA1, 2), SQ(3, SN_G5, 0xA1, 2), SQ(3, SN_E5, 0xA1, 2), SQ(3, SN_C5, 0xA1, 2),
    SQ(9, SN_G4, 0xA2, 2), SEND };
static const SfxNote sfxn_status[] = {
    SQ(4, SN_E5, 0xA1, 1), SQ(4, SN_G5, 0xA1, 1), SQ(4, SN_E5, 0x91, 1), SQ(4, SN_G5, 0x91, 1),
    SQ(4, SN_E5, 0x81, 1), SQ(8, SN_G5, 0x72, 1), SEND };
static const SfxNote sfxn_doze_s[] = { SQS(34, SN_C5, 0xC4, 2, -6), SEND };
static const SfxNote sfxn_doze_n[] = { REST(6), NZ(22, 0x76, 0x83), SEND };
static const SfxNote sfxn_throw_n[] = { NZ(3, 0x63, 0x60), NZ(3, 0x53, 0x70), NZ(3, 0x43, 0x80), NZ(7, 0x33, 0x72), SEND };
static const SfxNote sfxn_throw_s[] = { SQS(14, SN_G4, 0x62, 1, 10), SEND };
static const SfxNote sfxn_wobble_n[] = { NZ(3, 0x12, 0x91), SEND };
static const SfxNote sfxn_wobble_s[] = { SQ(3, SN_G5, 0x71, 1), SQ(3, SN_D5, 0x51, 1), SEND };
static const SfxNote sfxn_befr_a[] = {
    SQ(6, SN_C5, 0xB1, 2), SQ(6, SN_E5, 0xB1, 2), SQ(6, SN_G5, 0xB1, 2), SQ(10, SN_C6, 0xB2, 2),
    REST(2), SQ(6, SN_G5, 0xA1, 2), SQ(6, SN_A5, 0xA1, 2), SQ(6, SN_B5, 0xA1, 2), SQ(28, SN_C6, 0xB5, 2), SEND };
static const SfxNote sfxn_befr_b[] = {
    SQ(6, SN_E4, 0x81, 1), SQ(6, SN_G4, 0x81, 1), SQ(6, SN_C5, 0x81, 1), SQ(10, SN_E5, 0x82, 1),
    REST(2), SQ(6, SN_E5, 0x71, 1), SQ(6, SN_F5, 0x71, 1), SQ(6, SN_G5, 0x71, 1), SQ(28, SN_E5, 0x85, 1), SEND };
static const SfxNote sfxn_befr_w[] = {
    WV(28, SN_C3, 1, SWAVE_TRI, 0), REST(2), WV(18, SN_G3, 1, SWAVE_TRI, 0), WV(28, SN_C3, 2, SWAVE_TRI, 0), SEND };
static const SfxNote sfxn_run[] = {
    NZ(2, 0x33, 0x81), REST(3), NZ(2, 0x33, 0x71), REST(3), NZ(2, 0x33, 0x61), REST(3), NZ(2, 0x33, 0x51), SEND };
static const SfxNote sfxn_sendout_n[] = { NZ(2, 0x11, 0xB1), NZ(7, 0x31, 0x92), SEND };
static const SfxNote sfxn_sendout_s[] = {
    SQ(3, SN_C6, 0x91, 2), SQ(3, SN_E6, 0x91, 2), SQ(3, SN_G6, 0x91, 2), SQ(9, SN_C7, 0x82, 2), SEND };
static const SfxNote sfxn_trait[] = { SQ(3, SN_G6, 0x91, 2), SQ(3, SN_D6, 0x81, 2), SQ(9, SN_G6, 0x83, 2), SEND };
static const SfxNote sfxn_wipe_w[] = { WV(34, SN_C4, 2, SWAVE_SINE, 3), SEND };
static const SfxNote sfxn_wipe_s[] = {
    REST(6), SQ(4, SN_G5, 0x51, 1), SQ(4, SN_C6, 0x61, 1), SQ(4, SN_E6, 0x71, 1), SQ(4, SN_G6, 0x81, 1),
    SQ(12, SN_C7, 0x83, 1), SEND };
static const SfxNote sfxn_break_n[] = { NZ(2, 0x10, 0xC1), NZ(10, 0x42, 0xA2), SEND };
static const SfxNote sfxn_break_s[] = { SQS(10, SN_G5, 0xA2, 2, -24), SEND };

static const SfxNote sfxn_hollow_w[] = { WV(10, SN_E4, 2, SWAVE_SINE, -4), WV(16, SN_B3, 1, SWAVE_SINE, -3), SEND };
static const SfxNote sfxn_hollow_n[] = { REST(4), NZ(18, 0x76, 0x52), SEND };
static const SfxNote sfxn_relic_s[] = { SQ(3, SN_A5, 0x91, 2), SQ(3, SN_E5, 0x81, 2), SQ(12, SN_A4, 0x83, 2), SEND };
static const SfxNote sfxn_relic_n[] = { NZ(10, 0x55, 0x62), SEND };
static const SfxNote sfxn_metal_s[] = { SQ(2, SN_E7, 0xE1, 0), SQ(16, SN_B6, 0xB4, 0), SEND };
static const SfxNote sfxn_metal_n[] = { NZ(2, 0x01, 0xD1), NZ(8, 0x22, 0x82), SEND };
static const SfxNote sfxn_astral[] = {
    SQ(3, SN_E6, 0x91, 2), SQ(3, SN_B6, 0x91, 2), SQ(3, SN_G6, 0x81, 2), SQ(3, SN_D7, 0x81, 2),
    SQ(12, SN_B6, 0x73, 2), SEND };
static const SfxNote sfxn_knell_w[] = { WV(40, SN_C3, 1, SWAVE_TRI, 0), SEND };
static const SfxNote sfxn_knell_s[] = { SQ(3, SN_C5, 0xB1, 2), SQ(34, SN_G4, 0x96, 2), SEND };
static const SfxNote sfxn_banner_a[] = {
    SQ(4, SN_G4, 0xC1, 2), SQ(4, SN_C5, 0xC1, 2), SQ(20, SN_G5, 0xC4, 2), SEND };
static const SfxNote sfxn_banner_n[] = { NZ(2, 0x01, 0xF1), NZ(12, 0x33, 0xB2), SEND };
static const SfxNote sfxn_vict_a[] = {
    SQ(6, SN_G5, 0xC1, 2), SQ(6, SN_G5, 0xC1, 2), SQ(6, SN_G5, 0xC1, 2), SQ(14, SN_E5, 0xC2, 2),
    SQ(6, SN_F5, 0xC1, 2), SQ(6, SN_A5, 0xC1, 2), SQ(32, SN_C6, 0xC6, 2), SEND };
static const SfxNote sfxn_vict_b[] = {
    SQ(6, SN_E5, 0x81, 1), SQ(6, SN_E5, 0x81, 1), SQ(6, SN_E5, 0x81, 1), SQ(14, SN_C5, 0x82, 1),
    SQ(6, SN_D5, 0x81, 1), SQ(6, SN_F5, 0x81, 1), SQ(32, SN_G5, 0x86, 1), SEND };
static const SfxNote sfxn_vict_w[] = {
    WV(18, SN_C3, 1, SWAVE_TRI, 0), WV(14, SN_C3, 1, SWAVE_TRI, 0), WV(12, SN_F3, 1, SWAVE_TRI, 0),
    WV(32, SN_C3, 2, SWAVE_TRI, 0), SEND };

/* ---- expanded UI & menu cues ---- */
static const SfxNote sfxn_menu_open_a[] = { SQ(2, SN_D5, 0x71, 2), SQ(2, SN_A5, 0x81, 2), SQ(6, SN_D6, 0x82, 2), SEND };
static const SfxNote sfxn_menu_open_n[] = { NZ(4, 0x22, 0x31), SEND };
static const SfxNote sfxn_menu_close[] = { SQ(2, SN_A5, 0x71, 2), SQ(5, SN_D5, 0x72, 2), SEND };
static const SfxNote sfxn_tab_s[] = { SQ(2, SN_A5, 0x71, 1), SQ(5, SN_E6, 0x82, 1), SEND };
static const SfxNote sfxn_tab_n[] = { NZ(3, 0x12, 0x41), SEND };
static const SfxNote sfxn_page_s[] = { SQ(2, SN_E6, 0x61, 1), SQ(4, SN_A6, 0x51, 1), SEND };
static const SfxNote sfxn_page_n[] = { NZ(3, 0x21, 0x31), SEND };
static const SfxNote sfxn_sort[] = {
    SQ(2, SN_C6, 0x71, 1), SQ(2, SN_E6, 0x71, 1), SQ(2, SN_G6, 0x81, 1), SQ(6, SN_C7, 0x72, 1), SEND };
static const SfxNote sfxn_equip_s[] = { SQ(2, SN_E5, 0x91, 2), SQ(2, SN_B5, 0xA1, 2), SQ(7, SN_E6, 0x82, 1), SEND };
static const SfxNote sfxn_equip_n[] = { NZ(2, 0x11, 0x61), SEND };
static const SfxNote sfxn_type_key_s[] = { SQ(2, SN_G5, 0x81, 1), SQ(3, SN_C6, 0x61, 1), SEND };
static const SfxNote sfxn_type_key_n[] = { NZ(2, 0x21, 0x51), SEND };
static const SfxNote sfxn_erase[] = { SQS(5, SN_F5, 0x81, 1, -18), SEND };

/* ---- expanded overworld, terrain & travel ---- */
static const SfxNote sfxn_step_grass[] = { NZ(3, 0x33, 0x31), SEND };
static const SfxNote sfxn_step_stone[] = { NZ(2, 0x52, 0x41), SEND };
static const SfxNote sfxn_step_water_n[] = { NZ(4, 0x23, 0x41), SEND };
static const SfxNote sfxn_step_water_s[] = { SQS(4, SN_A5, 0x31, 1, 12), SEND };
static const SfxNote sfxn_step_snow[] = { NZ(3, 0x13, 0x41), NZ(2, 0x24, 0x21), SEND };
static const SfxNote sfxn_stairs_n[] = {
    NZ(2, 0x52, 0x61), REST(3), NZ(2, 0x52, 0x61), REST(3), NZ(3, 0x42, 0x51), SEND };
static const SfxNote sfxn_stairs_s[] = {
    SQ(3, SN_C4, 0x51, 2), REST(2), SQ(3, SN_D4, 0x51, 2), REST(2), SQ(4, SN_E4, 0x51, 2), SEND };
static const SfxNote sfxn_warp_w[] = {
    WV(8, SN_C5, 2, SWAVE_SINE, 6), WV(8, SN_G5, 2, SWAVE_SINE, 8), WV(10, SN_C6, 3, SWAVE_SINE, 6), SEND };
static const SfxNote sfxn_warp_s[] = {
    REST(2), SQ(4, SN_G5, 0x61, 1), SQ(4, SN_C6, 0x71, 1), SQ(4, SN_E6, 0x71, 1), SQ(10, SN_G6, 0x63, 1), SEND };
static const SfxNote sfxn_secret_a[] = {
    SQ(4, SN_G5, 0xA1, 2), SQ(4, SN_Fs5, 0xA1, 2), SQ(4, SN_Eb5, 0xA1, 2), SQ(4, SN_A4, 0xA1, 2),
    SQ(4, SN_Ab4, 0xA1, 2), SQ(4, SN_E5, 0xB1, 2), SQ(4, SN_Ab5, 0xB1, 2), SQ(18, SN_C6, 0xB4, 2), SEND };
static const SfxNote sfxn_secret_b[] = {
    REST(4), SQ(4, SN_D5, 0x61, 1), SQ(4, SN_C5, 0x61, 1), SQ(4, SN_A4, 0x61, 1),
    SQ(4, SN_E4, 0x61, 1), SQ(4, SN_C5, 0x71, 1), SQ(4, SN_E5, 0x71, 1), SQ(16, SN_G5, 0x74, 1), SEND };
static const SfxNote sfxn_bike_bell_a[] = {
    SQ(3, SN_E7, 0xA1, 0), SQ(4, SN_B6, 0x72, 1), REST(2), SQ(3, SN_E7, 0xB1, 0), SQ(12, SN_B6, 0x83, 1), SEND };
static const SfxNote sfxn_bike_bell_b[] = {
    SQ(3, SN_B6, 0x61, 1), REST(6), SQ(14, SN_E7, 0x63, 1), SEND };
static const SfxNote sfxn_surf_n[] = { NZ(6, 0x33, 0x4D), NZ(14, 0x32, 0x83), SEND };
static const SfxNote sfxn_surf_w[] = { WV(18, SN_G4, 2, SWAVE_SINE, 4), SEND };
static const SfxNote sfxn_ice_slide_s[] = {
    SQS(6, SN_E6, 0x61, 1, 6), SQS(8, SN_B6, 0x52, 1, 4), SEND };
static const SfxNote sfxn_ice_slide_n[] = { NZ(12, 0x11, 0x42), SEND };
static const SfxNote sfxn_fly_n[] = {
    NZ(5, 0x53, 0x5D), NZ(8, 0x33, 0x9D), NZ(16, 0x22, 0xA3), SEND };
static const SfxNote sfxn_fly_s[] = { SW(14, SN_C4, 0x82, 2, 0x15), SQS(12, SN_G5, 0x62, 1, 8), SEND };
static const SfxNote sfxn_switch_n[] = { NZ(3, 0x62, 0xA1), REST(2), NZ(3, 0x31, 0x81), SEND };
static const SfxNote sfxn_switch_s[] = { SQ(3, SN_E4, 0x91, 2), REST(1), SQ(8, SN_B5, 0x92, 1), SEND };
static const SfxNote sfxn_boulder_n[] = { NZ(14, 0x76, 0xA2), NZ(8, 0x77, 0x72), SEND };
static const SfxNote sfxn_boulder_s[] = { SQS(16, SN_D2, 0x82, 3, -1), SEND };

/* ---- farm, craft, fusion, quests & events ---- */
static const SfxNote sfxn_till_n[] = { NZ(3, 0x64, 0xA1), NZ(6, 0x75, 0x81), SEND };
static const SfxNote sfxn_till_s[] = { SW(5, SN_G3, 0x91, 2, 0x1B), SEND };
static const SfxNote sfxn_plant_s[] = { SQ(3, SN_G5, 0x81, 2), SQ(3, SN_B5, 0x81, 2), SQ(6, SN_D6, 0x72, 2), SEND };
static const SfxNote sfxn_plant_n[] = { NZ(4, 0x33, 0x41), SEND };
static const SfxNote sfxn_water_pour_n[] = { NZ(16, 0x23, 0x62), SEND };
static const SfxNote sfxn_water_pour_s[] = {
    SQS(4, SN_G5, 0x61, 1, 14), SQS(4, SN_B5, 0x61, 1, 14), SQS(4, SN_A5, 0x51, 1, 14),
    SQS(5, SN_D6, 0x51, 1, 14), SEND };
static const SfxNote sfxn_harvest_a[] = {
    SQ(3, SN_C6, 0x91, 2), SQ(3, SN_E6, 0xA1, 2), SQ(9, SN_A6, 0x92, 2), SEND };
static const SfxNote sfxn_harvest_n[] = { NZ(4, 0x22, 0x51), SEND };
static const SfxNote sfxn_sizzle[] = { NZ(5, 0x02, 0x61), NZ(9, 0x12, 0x72), SEND };
static const SfxNote sfxn_bubble[] = {
    SQS(4, SN_G4, 0x71, 2, 26), REST(2), SQS(5, SN_C5, 0x81, 2, 24), SEND };
static const SfxNote sfxn_anvil_s[] = { SQ(2, SN_Fs7, 0xD1, 0), SQ(18, SN_Cs7, 0xA4, 0), SEND };
static const SfxNote sfxn_anvil_b[] = { SQ(2, SN_B5, 0xA1, 1), SQ(14, SN_Fs6, 0x83, 1), SEND };
static const SfxNote sfxn_anvil_n[] = { NZ(2, 0x01, 0xD1), NZ(6, 0x21, 0x71), SEND };
static const SfxNote sfxn_tune_lock_a[] = {
    SQ(4, SN_C6, 0xA1, 2), SQ(4, SN_G6, 0xA1, 2), SQ(16, SN_C7, 0xA4, 2), SEND };
static const SfxNote sfxn_tune_lock_w[] = { WV(24, SN_C5, 1, SWAVE_SINE, 0), SEND };
static const SfxNote sfxn_loom_spin_a[] = {
    SQ(3, SN_C5, 0x81, 1), SQ(3, SN_E5, 0x81, 1), SQ(3, SN_G5, 0x91, 1), SQ(3, SN_B5, 0x91, 1),
    SQ(3, SN_D6, 0xA1, 1), SQ(3, SN_G6, 0xA1, 1), SQ(10, SN_C7, 0x93, 1), SEND };
static const SfxNote sfxn_loom_spin_w[] = { WV(26, SN_C4, 2, SWAVE_HOLLOW, 5), SEND };
static const SfxNote sfxn_quest_new_a[] = {
    SQ(5, SN_D5, 0xA1, 2), SQ(5, SN_Fs5, 0xA1, 2), SQ(5, SN_A5, 0xA1, 2), SQ(16, SN_D6, 0xB3, 2), SEND };
static const SfxNote sfxn_quest_new_b[] = {
    SQ(5, SN_A4, 0x71, 1), SQ(5, SN_D5, 0x71, 1), SQ(5, SN_Fs5, 0x71, 1), SQ(16, SN_A5, 0x73, 1), SEND };
static const SfxNote sfxn_quest_done_a[] = {
    SQ(5, SN_D5, 0xC1, 2), SQ(5, SN_Fs5, 0xC1, 2), SQ(5, SN_A5, 0xC1, 2), SQ(8, SN_D6, 0xC2, 2),
    REST(2), SQ(5, SN_A5, 0xB1, 2), SQ(5, SN_B5, 0xB1, 2), SQ(26, SN_D6, 0xC5, 2), SEND };
static const SfxNote sfxn_quest_done_b[] = {
    SQ(5, SN_Fs4, 0x81, 1), SQ(5, SN_A4, 0x81, 1), SQ(5, SN_D5, 0x81, 1), SQ(8, SN_Fs5, 0x82, 1),
    REST(2), SQ(5, SN_Fs5, 0x71, 1), SQ(5, SN_G5, 0x71, 1), SQ(26, SN_A5, 0x85, 1), SEND };
static const SfxNote sfxn_quest_done_w[] = {
    WV(23, SN_D3, 1, SWAVE_TRI, 0), REST(2), WV(10, SN_A3, 1, SWAVE_TRI, 0), WV(26, SN_D3, 2, SWAVE_TRI, 0), SEND };
static const SfxNote sfxn_dawn_a[] = {
    SQ(6, SN_G5, 0x82, 1), SQ(6, SN_B5, 0x82, 1), SQ(6, SN_D6, 0x92, 1), SQ(18, SN_G6, 0x84, 1), SEND };
static const SfxNote sfxn_dawn_w[] = {
    WV(18, SN_G4, 2, SWAVE_SINE, 0), WV(18, SN_D5, 3, SWAVE_SINE, 0), SEND };
static const SfxNote sfxn_thunder_dist_n[] = { NZ(6, 0x64, 0x4D), NZ(28, 0x76, 0x84), SEND };
static const SfxNote sfxn_thunder_dist_s[] = { SQS(20, SN_D2, 0x53, 3, -1), SEND };

/* ---- evolution & battle UI ---- */
static const SfxNote sfxn_evo_pulse_a[] = { SQ(3, SN_C5, 0x81, 2), SQ(4, SN_G5, 0x81, 2), SEND };
static const SfxNote sfxn_evo_pulse_w[] = { WV(7, SN_C4, 2, SWAVE_SINE, 5), SEND };
static const SfxNote sfxn_evo_flash_a[] = {
    SQ(3, SN_C5, 0x91, 2), SQ(3, SN_E5, 0x91, 2), SQ(3, SN_G5, 0xA1, 2), SQ(3, SN_B5, 0xA1, 2),
    SQ(3, SN_D6, 0xB1, 2), SQ(3, SN_G6, 0xB1, 2), SQ(14, SN_C7, 0xB3, 2), SEND };
static const SfxNote sfxn_evo_flash_n[] = { NZ(12, 0x22, 0x4D), NZ(16, 0x11, 0x93), SEND };
static const SfxNote sfxn_evo_cancel[] = {
    SQ(4, SN_G5, 0x81, 2), SQ(4, SN_E5, 0x71, 2), SQ(10, SN_C5, 0x62, 2), SEND };
static const SfxNote sfxn_hp_low[] = { SQ(4, SN_A5, 0x71, 1), REST(2), SQ(5, SN_E5, 0x61, 1), SEND };
static const SfxNote sfxn_xp_tick[] = { SQ(2, SN_A6, 0x51, 1), SEND };
static const SfxNote sfxn_catch_bounce_n[] = { NZ(2, 0x42, 0x81), REST(4), NZ(2, 0x52, 0x51), SEND };
static const SfxNote sfxn_catch_bounce_s[] = { SQ(3, SN_E4, 0x71, 2), REST(3), SQ(2, SN_G4, 0x51, 2), SEND };
static const SfxNote sfxn_catch_click_s[] = { SQ(2, SN_E6, 0xA1, 1), SQ(8, SN_B6, 0x92, 1), SEND };
static const SfxNote sfxn_catch_click_n[] = { NZ(2, 0x11, 0x81), SEND };
static const SfxNote sfxn_defeat_a[] = {
    SQ(8, SN_E5, 0xA2, 2), SQ(8, SN_Eb5, 0x92, 2), SQ(8, SN_D5, 0x92, 2), SQ(26, SN_C5, 0x85, 2), SEND };
static const SfxNote sfxn_defeat_b[] = {
    SQ(8, SN_C5, 0x72, 1), SQ(8, SN_B4, 0x62, 1), SQ(8, SN_Bb4, 0x62, 1), SQ(26, SN_A4, 0x55, 1), SEND };
static const SfxNote sfxn_keeper_pose_a[] = {
    SQ(3, SN_G4, 0x91, 2), SQ(3, SN_C5, 0xA1, 2), SQ(9, SN_E5, 0x92, 2), SEND };
static const SfxNote sfxn_keeper_pose_n[] = { NZ(4, 0x32, 0x51), SEND };

/* ---- battle move animation beats ---- */
static const SfxNote sfxn_windup_s[] = { SQS(10, SN_A3, 0x5B, 2, 12), SEND };
static const SfxNote sfxn_windup_n[] = { NZ(8, 0x52, 0x3D), SEND };
static const SfxNote sfxn_launch_n[] = { NZ(3, 0x31, 0x91), NZ(6, 0x22, 0x71), SEND };
static const SfxNote sfxn_launch_s[] = { SW(8, SN_D5, 0x91, 1, 0x14), SEND };
static const SfxNote sfxn_slash_n[] = { NZ(2, 0x01, 0xD1), NZ(6, 0x21, 0xA1), SEND };
static const SfxNote sfxn_slash_s[] = { SQS(7, SN_E6, 0xA1, 0, -28), SEND };
static const SfxNote sfxn_bite_n[] = { NZ(3, 0x23, 0xE1), REST(2), NZ(5, 0x44, 0xD1), SEND };
static const SfxNote sfxn_bite_s[] = { SW(4, SN_G3, 0xC1, 2, 0x1B), REST(1), SW(6, SN_D3, 0xC1, 3, 0x1A), SEND };
static const SfxNote sfxn_beam_a[] = {
    SQ(3, SN_G5, 0xB0, 0), SQ(3, SN_C6, 0xC0, 0), SQS(16, SN_E6, 0xC3, 1, 3), SEND };
static const SfxNote sfxn_beam_w[] = { WV(22, SN_C5, 1, SWAVE_BUZZ, 2), SEND };
static const SfxNote sfxn_beam_n[] = { NZ(18, 0x18, 0x62), SEND };
static const SfxNote sfxn_shield_a[] = {
    SQ(3, SN_E5, 0x91, 1), SQ(3, SN_B5, 0xA1, 1), SQ(3, SN_E6, 0xA1, 1), SQ(12, SN_B6, 0x93, 1), SEND };
static const SfxNote sfxn_shield_w[] = { WV(20, SN_E4, 2, SWAVE_HOLLOW, 0), SEND };
static const SfxNote sfxn_explode_n[] = { NZ(3, 0x02, 0xF1), NZ(10, 0x44, 0xF2), NZ(22, 0x76, 0xD4), SEND };
static const SfxNote sfxn_explode_a[] = { SW(14, SN_G3, 0xE2, 3, 0x2A), SEND };
static const SfxNote sfxn_explode_w[] = { WV(24, SN_C2, 1, SWAVE_BUZZ, -3), SEND };
static const SfxNote sfxn_vortex_n[] = { NZ(10, 0x43, 0x5D), NZ(18, 0x32, 0xA3), SEND };
static const SfxNote sfxn_vortex_w[] = {
    WV(8, SN_C4, 2, SWAVE_SINE, 12), WV(8, SN_G4, 1, SWAVE_SINE, -10), WV(12, SN_D4, 2, SWAVE_SINE, 8), SEND };
static const SfxNote sfxn_laser_s[] = {
    SQS(6, SN_C7, 0xB1, 0, -24), SQS(8, SN_G6, 0xA2, 0, -18), SEND };
static const SfxNote sfxn_laser_b[] = { SQ(3, SN_E7, 0x71, 1), SQ(9, SN_B6, 0x62, 1), SEND };
static const SfxNote sfxn_rune_a[] = {
    SQ(3, SN_A5, 0x91, 1), SQ(3, SN_E6, 0x91, 1), SQ(12, SN_B6, 0x83, 1), SEND };
static const SfxNote sfxn_rune_w[] = { WV(18, SN_A4, 2, SWAVE_HOLLOW, 2), SEND };
static const SfxNote sfxn_quake_n[] = { NZ(10, 0x77, 0x9D), NZ(22, 0x87, 0xD3), SEND };
static const SfxNote sfxn_quake_a[] = { SQS(12, SN_D2, 0xB2, 3, -1), SQS(14, SN_C2, 0xA3, 3, -1), SEND };
static const SfxNote sfxn_heal_chime_a[] = {
    SQ(4, SN_E5, 0x81, 1), SQ(4, SN_G5, 0x81, 1), SQ(4, SN_B5, 0x91, 1), SQ(12, SN_E6, 0x83, 1), SEND };
static const SfxNote sfxn_heal_chime_w[] = { WV(22, SN_E4, 2, SWAVE_SINE, 0), SEND };
static const SfxNote sfxn_multi_tick_n[] = { NZ(2, 0x12, 0xB1), SEND };
static const SfxNote sfxn_multi_tick_s[] = { SQ(3, SN_G5, 0x91, 2), SEND };
static const SfxNote sfxn_debuff_hex_a[] = {
    SQS(6, SN_Bb5, 0x91, 1, -10), SQS(6, SN_A5, 0x81, 1, -10), SQS(10, SN_Eb5, 0x82, 1, -8), SEND };
static const SfxNote sfxn_debuff_hex_w[] = { WV(20, SN_Eb4, 2, SWAVE_HOLLOW, -4), SEND };
static const SfxNote sfxn_buff_surge_a[] = {
    SQ(3, SN_D5, 0x91, 2), SQ(3, SN_A5, 0xA1, 2), SQ(3, SN_D6, 0xA1, 2), SQ(10, SN_Fs6, 0xA2, 2), SEND };
static const SfxNote sfxn_buff_surge_w[] = { WV(18, SN_D4, 2, SWAVE_TRI, 4), SEND };
static const SfxNote sfxn_crackle_n[] = { NZ(2, 0x08, 0xA1), REST(1), NZ(2, 0x18, 0x91), REST(1), NZ(4, 0x09, 0x81), SEND };
static const SfxNote sfxn_crackle_s[] = { SQ(2, SN_G6, 0x91, 0), SQ(2, SN_D7, 0x81, 0), SQ(4, SN_A6, 0x71, 0), SEND };
static const SfxNote sfxn_teleport_s[] = {
    SQS(5, SN_C6, 0x91, 1, 22), SQS(5, SN_G6, 0x81, 1, -24), SQS(6, SN_C7, 0x72, 1, 18), SEND };
static const SfxNote sfxn_teleport_w[] = { WV(14, SN_G5, 2, SWAVE_SINE, 14), SEND };
static const SfxNote sfxn_erupt_n[] = { NZ(6, 0x76, 0x7D), NZ(8, 0x43, 0xF1), NZ(18, 0x65, 0xC3), SEND };
static const SfxNote sfxn_erupt_a[] = { SQS(6, SN_C3, 0x91, 3, 18), SW(16, SN_G4, 0xD3, 2, 0x2B), SEND };
static const SfxNote sfxn_erupt_w[] = { WV(22, SN_D3, 1, SWAVE_BUZZ, 5), SEND };
static const SfxNote sfxn_shatter_a[] = {
    SQ(2, SN_G7, 0xC1, 0), SQ(2, SN_D7, 0xB1, 1), SQ(2, SN_A7, 0xA1, 0),
    SQ(2, SN_E7, 0x91, 1), SQ(4, SN_B6, 0x81, 1), SQ(7, SN_Fs7, 0x72, 1), SEND };
static const SfxNote sfxn_shatter_n[] = { NZ(2, 0x00, 0xD1), NZ(4, 0x10, 0xA1), NZ(8, 0x18, 0x72), SEND };
static const SfxNote sfxn_chain_a[] = {
    SQ(2, SN_E6, 0xB1, 0), REST(1), SQ(2, SN_B6, 0xA1, 0), REST(1),
    SQ(2, SN_Fs6, 0xB1, 0), SQ(9, SN_E5, 0x92, 0), SEND };
static const SfxNote sfxn_chain_n[] = {
    NZ(2, 0x09, 0xA1), REST(1), NZ(2, 0x19, 0x91), REST(1), NZ(6, 0x29, 0x82), SEND };
static const SfxNote sfxn_gravity_w[] = {
    WV(10, SN_G4, 1, SWAVE_SINE, -12), WV(14, SN_C4, 1, SWAVE_BUZZ, -8), SEND };
static const SfxNote sfxn_gravity_a[] = { SQS(10, SN_C4, 0x82, 2, -14), SQS(12, SN_F3, 0xA3, 3, -6), SEND };
static const SfxNote sfxn_gravity_n[] = { REST(4), NZ(16, 0x86, 0x73), SEND };
static const SfxNote sfxn_sonic_a[] = {
    SQ(3, SN_E6, 0xA1, 2), SQ(3, SN_B5, 0x91, 2), SQ(3, SN_E6, 0xA1, 2),
    SQ(3, SN_G6, 0xA1, 2), SQ(9, SN_E6, 0x93, 2), SEND };
static const SfxNote sfxn_sonic_w[] = {
    WV(6, SN_E5, 1, SWAVE_SINE, 10), WV(6, SN_E5, 1, SWAVE_SINE, -10), WV(9, SN_B5, 2, SWAVE_SINE, 6), SEND };
static const SfxNote sfxn_counter_a[] = {
    SQ(2, SN_B6, 0xD1, 0), SQ(2, SN_Fs7, 0xE1, 0), SQ(12, SN_B7, 0xB3, 1), SEND };
static const SfxNote sfxn_counter_b[] = {
    REST(1), SQ(2, SN_E6, 0x91, 1), SQ(10, SN_B6, 0x83, 1), SEND };
static const SfxNote sfxn_counter_n[] = { NZ(2, 0x01, 0xC1), NZ(5, 0x10, 0x62), SEND };
static const SfxNote sfxn_sting_a[] = { SW(6, SN_A6, 0xB1, 0, 0x1B), SQS(4, SN_E6, 0x91, 0, -24), SEND };
static const SfxNote sfxn_sting_n[] = { NZ(3, 0x08, 0xB1), NZ(4, 0x18, 0x81), SEND };

#define T1(c, p, n)                { { { c, p, n }, { 0, 0, 0 }, { 0, 0, 0 } } }
#define T2(c1, p1, n1, c2, p2, n2) { { { c1, p1, n1 }, { c2, p2, n2 }, { 0, 0, 0 } } }
#define T3(c1, p1, n1, c2, p2, n2, c3, p3, n3) { { { c1, p1, n1 }, { c2, p2, n2 }, { c3, p3, n3 } } }

/* Channels are 1..4; priorities 0 (text/steps) .. 5 (fanfares). */
static const SfxDef SFX_DEFS[SFX_COUNT] = {
    [SFX_NONE]       = T1(0, 0, 0),
    [SFX_CURSOR]     = T1(2, 1, sfxn_cursor),
    [SFX_CONFIRM]    = T1(2, 2, sfxn_confirm),
    [SFX_CANCEL]     = T1(2, 2, sfxn_cancel),
    [SFX_ERROR]      = T1(1, 2, sfxn_error),
    [SFX_BUMP]       = T2(4, 1, sfxn_bump_n, 1, 1, sfxn_bump_s),
    [SFX_DOOR]       = T2(4, 2, sfxn_door_n, 2, 2, sfxn_door_s),
    [SFX_TEXT]       = T1(2, 0, sfxn_text),
    [SFX_SAVE]       = T2(1, 4, sfxn_save_a, 2, 4, sfxn_save_b),
    [SFX_ITEM]       = T2(1, 5, sfxn_item_a, 2, 5, sfxn_item_b),
    [SFX_HEAL]       = T2(1, 5, sfxn_heal_a, 3, 5, sfxn_heal_w),
    [SFX_LEVEL_UP]   = T2(1, 5, sfxn_lvl_a, 2, 5, sfxn_lvl_b),
    [SFX_EXCLAIM]    = T2(1, 4, sfxn_excl_a, 2, 4, sfxn_excl_b),
    [SFX_LEDGE]      = T2(1, 2, sfxn_ledge_s, 4, 2, sfxn_ledge_n),
    [SFX_GROW]       = T3(1, 5, sfxn_grow_a, 2, 5, sfxn_grow_b, 3, 5, sfxn_grow_w),
    [SFX_LORE]       = T2(1, 4, sfxn_lore_a, 2, 4, sfxn_lore_b),
    [SFX_BUY]        = T1(2, 3, sfxn_buy),
    [SFX_RUSTLE]     = T1(4, 1, sfxn_rustle),
    [SFX_HIT_LIGHT]  = T2(4, 3, sfxn_hitl_n, 1, 3, sfxn_hitl_s),
    [SFX_HIT]        = T2(4, 3, sfxn_hit_n, 1, 3, sfxn_hit_s),
    [SFX_HIT_STRONG] = T2(4, 3, sfxn_hits_n, 1, 3, sfxn_hits_s),
    [SFX_WEAK_SPOT]  = T3(4, 3, sfxn_hits_n, 1, 3, sfxn_hits_s, 2, 3, sfxn_weak_p),
    [SFX_PERFECT]    = T3(4, 3, sfxn_perf_n, 1, 3, sfxn_hits_s, 2, 3, sfxn_perf_p),
    [SFX_SHRUGGED]   = T2(4, 3, sfxn_shrug_n, 1, 3, sfxn_shrug_s),
    [SFX_MISS]       = T1(4, 3, sfxn_miss),
    [SFX_SWING]      = T1(4, 2, sfxn_swing),
    [SFX_FIRE]       = T2(4, 2, sfxn_fire_n, 1, 2, sfxn_fire_s),
    [SFX_SPLASH]     = T2(4, 2, sfxn_splash_n, 2, 2, sfxn_splash_s),
    [SFX_LEAF]       = T2(4, 2, sfxn_leaf_n, 2, 2, sfxn_leaf_s),
    [SFX_ZAP]        = T2(1, 2, sfxn_zap_s, 4, 2, sfxn_zap_n),
    [SFX_ICE]        = T2(2, 2, sfxn_ice_s, 4, 2, sfxn_ice_n),
    [SFX_ROCK]       = T2(4, 2, sfxn_rock_n, 1, 2, sfxn_rock_s),
    [SFX_WIND]       = T1(4, 2, sfxn_wind),
    [SFX_DREAM]      = T1(3, 2, sfxn_dream),
    [SFX_BUZZ]       = T1(2, 2, sfxn_buzz),
    [SFX_DUSK]       = T2(1, 2, sfxn_dusk_s, 4, 2, sfxn_dusk_n),
    [SFX_VENOM]      = T1(2, 2, sfxn_venom),
    [SFX_WYRM]       = T2(4, 2, sfxn_wyrm_n, 1, 2, sfxn_wyrm_s),
    [SFX_CHARGE]     = T1(2, 2, sfxn_charge),
    [SFX_THUNDER]    = T2(4, 3, sfxn_thunder_n, 1, 3, sfxn_thunder_s),
    [SFX_ROAR]       = T3(4, 3, sfxn_roar_n, 1, 3, sfxn_roar_a, 2, 3, sfxn_roar_b),
    [SFX_DRAIN]      = T1(2, 2, sfxn_drain),
    [SFX_SPARKLE]    = T2(2, 2, sfxn_sparkle_a, 3, 2, sfxn_sparkle_w),
    [SFX_STAT_UP]    = T1(2, 2, sfxn_statup),
    [SFX_STAT_DOWN]  = T1(2, 2, sfxn_statdown),
    [SFX_STATUS]     = T1(2, 2, sfxn_status),
    [SFX_DOZE]       = T2(1, 3, sfxn_doze_s, 4, 3, sfxn_doze_n),
    [SFX_THROW]      = T2(4, 2, sfxn_throw_n, 2, 2, sfxn_throw_s),
    [SFX_WOBBLE]     = T2(4, 2, sfxn_wobble_n, 2, 2, sfxn_wobble_s),
    [SFX_BEFRIEND]   = T3(1, 5, sfxn_befr_a, 2, 5, sfxn_befr_b, 3, 5, sfxn_befr_w),
    [SFX_HOLLOW]     = T2(3, 2, sfxn_hollow_w, 4, 2, sfxn_hollow_n),
    [SFX_RELIC]      = T2(1, 2, sfxn_relic_s, 4, 2, sfxn_relic_n),
    [SFX_METAL]      = T2(1, 2, sfxn_metal_s, 4, 2, sfxn_metal_n),
    [SFX_ASTRAL]     = T1(2, 2, sfxn_astral),
    [SFX_KNELL]      = T2(3, 3, sfxn_knell_w, 1, 3, sfxn_knell_s),
    [SFX_BANNER]     = T2(1, 4, sfxn_banner_a, 4, 4, sfxn_banner_n),
    [SFX_VICTORY]    = T3(1, 5, sfxn_vict_a, 2, 5, sfxn_vict_b, 3, 5, sfxn_vict_w),
    [SFX_RUN]        = T1(4, 2, sfxn_run),
    [SFX_SEND_OUT]   = T2(4, 2, sfxn_sendout_n, 2, 2, sfxn_sendout_s),
    [SFX_TRAIT]      = T1(2, 3, sfxn_trait),
    [SFX_WIPE]       = T2(3, 3, sfxn_wipe_w, 2, 3, sfxn_wipe_s),
    [SFX_BREAK_FREE] = T2(4, 3, sfxn_break_n, 1, 3, sfxn_break_s),

    /* expanded UI & menus */
    [SFX_MENU_OPEN]  = T2(2, 2, sfxn_menu_open_a, 4, 1, sfxn_menu_open_n),
    [SFX_MENU_CLOSE] = T1(2, 2, sfxn_menu_close),
    [SFX_TAB]        = T2(2, 2, sfxn_tab_s, 4, 1, sfxn_tab_n),
    [SFX_PAGE]       = T2(2, 1, sfxn_page_s, 4, 0, sfxn_page_n),
    [SFX_SORT]       = T1(2, 2, sfxn_sort),
    [SFX_EQUIP]      = T2(2, 2, sfxn_equip_s, 4, 2, sfxn_equip_n),
    [SFX_TYPE_KEY]   = T2(2, 1, sfxn_type_key_s, 4, 1, sfxn_type_key_n),
    [SFX_ERASE]      = T1(2, 1, sfxn_erase),

    /* expanded overworld, terrain & travel */
    [SFX_STEP_GRASS] = T1(4, 0, sfxn_step_grass),
    [SFX_STEP_STONE] = T1(4, 0, sfxn_step_stone),
    [SFX_STEP_WATER] = T2(4, 0, sfxn_step_water_n, 2, 0, sfxn_step_water_s),
    [SFX_STEP_SNOW]  = T1(4, 0, sfxn_step_snow),
    [SFX_STAIRS]     = T2(4, 2, sfxn_stairs_n, 2, 2, sfxn_stairs_s),
    [SFX_WARP]       = T2(3, 3, sfxn_warp_w, 2, 3, sfxn_warp_s),
    [SFX_SECRET]     = T2(1, 5, sfxn_secret_a, 2, 5, sfxn_secret_b),
    [SFX_BIKE_BELL]  = T2(1, 3, sfxn_bike_bell_a, 2, 3, sfxn_bike_bell_b),
    [SFX_SURF_WAVE]  = T2(4, 2, sfxn_surf_n, 3, 2, sfxn_surf_w),
    [SFX_ICE_SLIDE]  = T2(2, 2, sfxn_ice_slide_s, 4, 1, sfxn_ice_slide_n),
    [SFX_FLY_WHOOSH] = T2(4, 3, sfxn_fly_n, 1, 3, sfxn_fly_s),
    [SFX_SWITCH]     = T2(4, 3, sfxn_switch_n, 2, 3, sfxn_switch_s),
    [SFX_BOULDER]    = T2(4, 2, sfxn_boulder_n, 1, 2, sfxn_boulder_s),

    /* farm, craft, fusion, quests & events */
    [SFX_TILL]       = T2(4, 2, sfxn_till_n, 1, 2, sfxn_till_s),
    [SFX_PLANT]      = T2(2, 2, sfxn_plant_s, 4, 1, sfxn_plant_n),
    [SFX_WATER_POUR] = T2(4, 2, sfxn_water_pour_n, 2, 2, sfxn_water_pour_s),
    [SFX_HARVEST]    = T2(2, 3, sfxn_harvest_a, 4, 2, sfxn_harvest_n),
    [SFX_SIZZLE]     = T1(4, 2, sfxn_sizzle),
    [SFX_BUBBLE]     = T1(2, 2, sfxn_bubble),
    [SFX_ANVIL]      = T3(1, 3, sfxn_anvil_s, 2, 3, sfxn_anvil_b, 4, 3, sfxn_anvil_n),
    [SFX_TUNE_LOCK]  = T2(1, 4, sfxn_tune_lock_a, 3, 4, sfxn_tune_lock_w),
    [SFX_LOOM_SPIN]  = T2(2, 3, sfxn_loom_spin_a, 3, 3, sfxn_loom_spin_w),
    [SFX_QUEST_NEW]  = T2(1, 4, sfxn_quest_new_a, 2, 4, sfxn_quest_new_b),
    [SFX_QUEST_DONE] = T3(1, 5, sfxn_quest_done_a, 2, 5, sfxn_quest_done_b, 3, 5, sfxn_quest_done_w),
    [SFX_CHIME_DAWN] = T2(2, 3, sfxn_dawn_a, 3, 3, sfxn_dawn_w),
    [SFX_THUNDER_DIST] = T2(4, 2, sfxn_thunder_dist_n, 1, 2, sfxn_thunder_dist_s),

    /* evolution & battle UI */
    [SFX_EVO_PULSE]    = T2(2, 3, sfxn_evo_pulse_a, 3, 3, sfxn_evo_pulse_w),
    [SFX_EVO_FLASH]    = T2(1, 4, sfxn_evo_flash_a, 4, 4, sfxn_evo_flash_n),
    [SFX_EVO_CANCEL]   = T1(2, 3, sfxn_evo_cancel),
    [SFX_HP_LOW]       = T1(2, 1, sfxn_hp_low),
    [SFX_XP_TICK]      = T1(2, 1, sfxn_xp_tick),
    [SFX_CATCH_BOUNCE] = T2(4, 2, sfxn_catch_bounce_n, 2, 2, sfxn_catch_bounce_s),
    [SFX_CATCH_CLICK]  = T2(2, 4, sfxn_catch_click_s, 4, 4, sfxn_catch_click_n),
    [SFX_DEFEAT]       = T2(1, 4, sfxn_defeat_a, 2, 4, sfxn_defeat_b),
    [SFX_KEEPER_POSE]  = T2(1, 3, sfxn_keeper_pose_a, 4, 2, sfxn_keeper_pose_n),

    /* battle move animation beats */
    [SFX_WINDUP]       = T2(2, 2, sfxn_windup_s, 4, 2, sfxn_windup_n),
    [SFX_LAUNCH]       = T2(4, 2, sfxn_launch_n, 1, 2, sfxn_launch_s),
    [SFX_SLASH]        = T2(4, 3, sfxn_slash_n, 2, 3, sfxn_slash_s),
    [SFX_BITE]         = T2(4, 3, sfxn_bite_n, 1, 3, sfxn_bite_s),
    [SFX_BEAM]         = T3(1, 3, sfxn_beam_a, 3, 3, sfxn_beam_w, 4, 2, sfxn_beam_n),
    [SFX_SHIELD]       = T2(2, 3, sfxn_shield_a, 3, 3, sfxn_shield_w),
    [SFX_EXPLODE]      = T3(4, 3, sfxn_explode_n, 1, 3, sfxn_explode_a, 3, 3, sfxn_explode_w),
    [SFX_VORTEX]       = T2(4, 2, sfxn_vortex_n, 3, 2, sfxn_vortex_w),
    [SFX_LASER]        = T2(1, 3, sfxn_laser_s, 2, 2, sfxn_laser_b),
    [SFX_CHIME_RUNE]   = T2(2, 3, sfxn_rune_a, 3, 3, sfxn_rune_w),
    [SFX_QUAKE_RUMBLE] = T2(4, 3, sfxn_quake_n, 1, 3, sfxn_quake_a),
    [SFX_HEAL_CHIME]   = T2(2, 3, sfxn_heal_chime_a, 3, 3, sfxn_heal_chime_w),
    [SFX_MULTI_TICK]   = T2(4, 2, sfxn_multi_tick_n, 2, 2, sfxn_multi_tick_s),
    [SFX_DEBUFF_HEX]   = T2(1, 2, sfxn_debuff_hex_a, 3, 2, sfxn_debuff_hex_w),
    [SFX_BUFF_SURGE]   = T2(2, 2, sfxn_buff_surge_a, 3, 2, sfxn_buff_surge_w),
    [SFX_CRACKLE]      = T2(4, 2, sfxn_crackle_n, 2, 2, sfxn_crackle_s),
    [SFX_TELEPORT_ZIP] = T2(1, 2, sfxn_teleport_s, 3, 2, sfxn_teleport_w),
    [SFX_ERUPT]        = T3(4, 3, sfxn_erupt_n, 1, 3, sfxn_erupt_a, 3, 3, sfxn_erupt_w),
    [SFX_SHATTER]      = T2(2, 3, sfxn_shatter_a, 4, 3, sfxn_shatter_n),
    [SFX_CHAIN]        = T2(1, 3, sfxn_chain_a, 4, 3, sfxn_chain_n),
    [SFX_GRAVITY]      = T3(3, 3, sfxn_gravity_w, 1, 3, sfxn_gravity_a, 4, 2, sfxn_gravity_n),
    [SFX_SONIC]        = T2(2, 3, sfxn_sonic_a, 3, 3, sfxn_sonic_w),
    [SFX_COUNTER_GLINT] = T3(1, 3, sfxn_counter_a, 2, 3, sfxn_counter_b, 4, 3, sfxn_counter_n),
    [SFX_STING]        = T2(1, 2, sfxn_sting_a, 4, 2, sfxn_sting_n),
};

#undef SQ
#undef SQS
#undef SW
#undef NZ
#undef WV
#undef REST
#undef SEND
#undef T1
#undef T2
#undef T3

/* ---------------- sequencer ---------------- */

static struct {
    const SfxNote *n;  /* current note, 0 = idle */
    u8 left;           /* frames left of this note */
    u8 prio;
    s16 freq;          /* current frequency register value (slides) */
} sfx_ch[4];

static u8 snd_on;      /* master enable and mixer routing written */
static u8 sfx_on;      /* PSG channels routed to the speakers */
static s8 sfx_wave_loaded = -1;
static volatile u8 sfx_fanfare;     /* a priority-5 jingle is playing (music ducks strongly) */
static volatile u8 sfx_cry_active;  /* a monster cry is playing (music ducks gently) */

/* Dynamic note buffers for procedural monster cries and pitched tones. */
static SfxNote sfx_cry_buf[4][10];
static SfxNote sfx_tone_buf[2];

/* Species info hook (wired by music_map.c once data.h / SPECIES[] is loaded). */
static void (*sfx_species_info)(int species, int *type1, int *type2, int *weight_hg, int *speed, int *rarity);

/* PSG at 100%, Direct Sound A (music) at 50% on both sides, timer 0: a
 * full-scale music mix fills half the DAC and leaves the rest to the PSG. */
#define SNDCNT_H_MIX 0x0302

static void snd_power_on(void)
{
    if (snd_on) return;
    SREG_SNDCNT_X = 0x0080;      /* master enable (other registers need it first) */
    SREG_SNDCNT_L = 0x0077;      /* PSG volume 7 both sides; channels off until needed */
    SREG_SNDCNT_H = SNDCNT_H_MIX;
    snd_on = 1;
}

static void sfx_load_wave(int w)
{
    static const u8 SHAPES[SWAVE_COUNT][32] = {
        /* SWAVE_SINE */
        { 8, 9, 10, 12, 13, 14, 14, 15, 15, 15, 14, 14, 13, 12, 10, 9,
          8, 6, 5, 3, 2, 1, 1, 0, 0, 0, 1, 1, 2, 3, 5, 6 },
        /* SWAVE_TRI */
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14,
          15, 14, 13, 12, 11, 10, 9, 8, 8, 7, 6, 5, 4, 3, 2, 1 },
        /* SWAVE_BUZZ: warm vocal saw/formant for resonant cries & beams */
        { 15, 14, 13, 12, 10, 11, 12, 10, 8, 7, 6, 5, 7, 8, 6, 4,
          3, 2, 1, 2, 4, 3, 2, 1, 0, 1, 2, 4, 7, 10, 13, 14 },
        /* SWAVE_HOLLOW: odd-harmonic reed/woodwind for hollow, rune & mystic tones */
        { 8, 12, 14, 15, 14, 12, 11, 11, 11, 12, 14, 15, 14, 12, 10, 8,
          7, 3, 1, 0, 1, 3, 4, 4, 4, 3, 1, 0, 1, 3, 5, 7 },
    };
    if (sfx_wave_loaded == w) return;
    SREG_SND3_SEL = 0;                   /* stop; CPU writes the other bank */
    for (int i = 0; i < 4; i++) {
        u32 word = 0;
        for (int b = 0; b < 4; b++) {
            int k = (i * 4 + b) * 2;
            u32 byte = (u32)((SHAPES[w][k] << 4) | SHAPES[w][k + 1]);
            word |= byte << (b * 8);
        }
        SREG_WAVE(i) = word;
    }
    sfx_wave_loaded = (s8)w;
}

static int sfx_note_freq(int ch, int note)
{
    int i = clampi(note, 36, 107) - 36;
    int f = SFX_NOTE_FREQ[i];
    if (ch == 2) f = 2048 - (2048 - f) / 2;   /* 32-sample wave: one octave lower */
    return f;
}

static void sfx_silence(int ch)
{
    switch (ch) {
    case 0: SREG_SND1_ENV = 0; SREG_SND1_SWEEP = 0x08; SREG_SND1_FREQ = 0x8000; break;
    case 1: SREG_SND2_ENV = 0; SREG_SND2_FREQ = 0x8000; break;
    case 2: SREG_SND3_SEL = 0; break;
    case 3: SREG_SND4_ENV = 0; SREG_SND4_FREQ = 0x8000; break;
    }
}

static void sfx_start_note(int c)
{
    const SfxNote *n = sfx_ch[c].n;
    sfx_ch[c].left = n->len;
    if (!n->note) {
        sfx_silence(c);
        return;
    }
    switch (c) {
    case 0:
        sfx_ch[c].freq = (s16)sfx_note_freq(0, n->note);
        SREG_SND1_SWEEP = (u16)(n->sweep ? n->sweep : 0x08);
        SREG_SND1_ENV = (u16)((n->arg & 3) << 6 | n->env << 8);
        SREG_SND1_FREQ = (u16)(sfx_ch[c].freq | 0x8000);
        break;
    case 1:
        sfx_ch[c].freq = (s16)sfx_note_freq(1, n->note);
        SREG_SND2_ENV = (u16)((n->arg & 3) << 6 | n->env << 8);
        SREG_SND2_FREQ = (u16)(sfx_ch[c].freq | 0x8000);
        break;
    case 2:
        sfx_load_wave(n->arg % SWAVE_COUNT);
        sfx_ch[c].freq = (s16)sfx_note_freq(2, n->note);
        SREG_SND3_SEL = 0x0040 | 0x0080;     /* play the bank just written */
        SREG_SND3_VOL = (u16)((n->env & 3) << 13);
        SREG_SND3_FREQ = (u16)(sfx_ch[c].freq | 0x8000);
        break;
    case 3:
        SREG_SND4_ENV = (u16)(n->env << 8);
        SREG_SND4_FREQ = (u16)(n->note | 0x8000);
        break;
    }
}

static void sfx_slide(int c)
{
    const SfxNote *n = sfx_ch[c].n;
    if (!n->slide || !n->note || c == 3) return;
    int f = clampi(sfx_ch[c].freq + n->slide, 0, 2040);
    sfx_ch[c].freq = (s16)f;
    if (c == 0) SREG_SND1_FREQ = (u16)f;
    else if (c == 1) SREG_SND2_FREQ = (u16)f;
    else SREG_SND3_FREQ = (u16)f;
}

/* Silence every effect and take the PSG off the speakers (music keeps playing). */
static void sfx_stop_all(void)
{
    for (int c = 0; c < 4; c++) {
        sfx_ch[c].n = 0;
        sfx_ch[c].prio = 0;
        if (snd_on) sfx_silence(c);
    }
    if (snd_on) SREG_SNDCNT_L = 0x0077;
    sfx_on = 0;
    sfx_fanfare = 0;
    sfx_cry_active = 0;
    sfx_wave_loaded = -1;
}

static void sfx_power_on(void)
{
    if (sfx_on) return;
    snd_power_on();
    SREG_SNDCNT_L = 0xFF77;      /* all PSG channels, full volume, both sides */
    sfx_on = 1;
    sfx_wave_loaded = -1;
    for (int c = 0; c < 4; c++) sfx_silence(c);
}

/* Start an effect (SFX_*). Ignored while sound is off. */
static void sfx_play(int id)
{
    if (!opt.sound || id <= SFX_NONE || id >= SFX_COUNT) return;
    sfx_power_on();
    const SfxDef *d = &SFX_DEFS[id];
    for (int k = 0; k < 3; k++) {
        const SfxTrack *t = &d->t[k];
        if (!t->ch || !t->notes) continue;
        int c = t->ch - 1;
        if (sfx_ch[c].n && sfx_ch[c].prio > t->prio) continue;
        sfx_ch[c].n = t->notes;
        sfx_ch[c].prio = t->prio;
        sfx_start_note(c);
    }
}

/* Play a short pitched chime on ch2 (great for rising XP ticks, tuner dial,
 * or escalating evolution flickers). Ignored if a higher-prio sound owns ch2. */
MAYBE_UNUSED static void sfx_play_tone(int midi_note, int len, int vol, int duty, int slide)
{
    if (!opt.sound || len <= 0) return;
    if (sfx_ch[1].n && sfx_ch[1].prio > 2) return;
    sfx_power_on();
    int v = clampi(vol, 1, 15);
    sfx_tone_buf[0] = (SfxNote){
        (u8)clampi(len, 1, 30),
        (u8)clampi(midi_note, 36, 107),
        (u8)((v << 4) | 1),
        (u8)(duty & 3),
        (s8)clampi(slide, -64, 64),
        0,
    };
    sfx_tone_buf[1] = (SfxNote){ 0, 0, 0, 0, 0, 0 };
    sfx_ch[1].n = sfx_tone_buf;
    sfx_ch[1].prio = 2;
    sfx_start_note(1);
}

/* ---------------- procedural species monster cries ---------------- */

/* Per-type cry timbre table (indexed by T_BEAST..T_ASTRAL, 0..17):
 *   base_ofs  pitch register offset in semitones
 *   duty      ch1 square duty (0=12.5%, 1=25%, 2=50%, 3=75%)
 *   wave      ch3 wave shape (SWAVE_*)
 *   interval  ch2 harmony offset in semitones (0 = unison/detuned)
 *   noise     ch4 NR43 texture byte (0 = none)
 *   nvol      ch4 envelope byte (0 = none)
 *   sweep     ch1 hardware sweep accent (0 = software slide only) */
typedef struct { s8 base_ofs; u8 duty, wave; s8 interval; u8 noise, nvol, sweep; } CryTimbre;

static const CryTimbre CRY_TIMBRES[18] = {
    /*  0 BEAST  */ {   0, 2, SWAVE_BUZZ,    7, 0x54, 0x61, 0x1C },
    /*  1 BLAZE  */ {   2, 1, SWAVE_BUZZ,    7, 0x31, 0x72, 0x15 },
    /*  2 TIDE   */ {   3, 2, SWAVE_SINE,    5, 0x23, 0x51, 0x00 },
    /*  3 BLOOM  */ {   5, 1, SWAVE_TRI,     4, 0x22, 0x41, 0x00 },
    /*  4 SPARK  */ {   7, 0, SWAVE_BUZZ,   12, 0x08, 0x71, 0x00 },
    /*  5 FROST  */ {   8, 1, SWAVE_SINE,    7, 0x10, 0x42, 0x00 },
    /*  6 BRAWL  */ {  -3, 2, SWAVE_BUZZ,   -5, 0x64, 0x82, 0x1B },
    /*  7 VENOM  */ {  -1, 1, SWAVE_HOLLOW,  6, 0x33, 0x61, 0x00 },
    /*  8 STONE  */ {  -8, 3, SWAVE_BUZZ,   -7, 0x76, 0x92, 0x2B },
    /*  9 GALE   */ {   8, 1, SWAVE_HOLLOW,  7, 0x21, 0x52, 0x15 },
    /* 10 DREAM  */ {   6, 2, SWAVE_SINE,    4, 0x00, 0x00, 0x00 },
    /* 11 SWARM  */ {   6, 0, SWAVE_BUZZ,    2, 0x18, 0x51, 0x00 },
    /* 12 DUSK   */ {  -4, 1, SWAVE_HOLLOW,  3, 0x65, 0x62, 0x2C },
    /* 13 WYRM   */ {  -6, 3, SWAVE_BUZZ,    7, 0x75, 0xA3, 0x2B },
    /* 14 HOLLOW */ {  -2, 1, SWAVE_HOLLOW, -3, 0x76, 0x52, 0x00 },
    /* 15 RELIC  */ {   1, 2, SWAVE_HOLLOW,  5, 0x55, 0x51, 0x00 },
    /* 16 METAL  */ {   4, 0, SWAVE_BUZZ,    7, 0x09, 0x82, 0x00 },
    /* 17 ASTRAL */ {   9, 2, SWAVE_SINE,   12, 0x10, 0x41, 0x00 },
};

/*
 * Synthesize and play a distinct procedural cry for a species.
 * Works standalone (using species hash) or enriched by SPECIES[] via the
 * sfx_species_info hook installed by music_map_init().
 */
static void sfx_play_cry_raw(int species, int type1, int type2, int weight_hg, int speed, int rarity, int mode)
{
    if (!opt.sound || species < 0) return;
    /* Never clobber a priority-5 victory/level-up/befriend fanfare. */
    if ((sfx_ch[0].n && sfx_ch[0].prio >= 5) || (sfx_ch[1].n && sfx_ch[1].prio >= 5)) return;
    sfx_power_on();

    int t1 = clampi(type1, 0, 17);
    const CryTimbre *tb = &CRY_TIMBRES[t1];

    /* Deterministic hash per species so even cousins sound uniquely themselves. */
    u32 h = ((u32)(species + 1) * 2654435761u);
    h ^= h >> 13;
    h *= 2246822519u;
    h ^= h >> 16;

    /* Base MIDI pitch from weight (heavier -> deeper) + type register + hash. */
    int size_pitch = weight_hg < 80 ? 12 : weight_hg < 220 ? 7 : weight_hg < 550 ? 2 :
                     weight_hg < 1200 ? -3 : weight_hg < 2500 ? -7 : -11;
    int hash_pitch = (int)(h & 7) - 3;
    int root = 62 + size_pitch + tb->base_ofs + hash_pitch;

    /* Tempo (frames per syllable) from speed stat. */
    int step = speed >= 110 ? 3 : speed >= 85 ? 4 : speed >= 60 ? 5 : 6;
    if (rarity >= 3) step++;   /* legends & fusions have grander cadence */

    /* Mode modifiers. */
    int vol1 = 0xB0, vol2 = 0x70;
    int slide_bias = 0;
    if (mode == CRY_FAINT) {
        root -= 5;
        step = step + 2;
        vol1 = 0x90;
        vol2 = 0x50;
        slide_bias = -10;
    } else if (mode == CRY_HAPPY) {
        root += 3;
        if (step > 3) step--;
        vol1 = 0xB0;
        vol2 = 0x80;
        slide_bias = 5;
    } else if (mode == CRY_FIERCE) {
        root -= 1;
        vol1 = 0xC0;
        vol2 = 0x80;
    }
    root = clampi(root, 40, 92);

    /* 8 melodic/expressive contour archetypes chosen by species hash & type. */
    static const s8 CONTOUR[8][4] = {
        {  0,  4,  7,  2 },  /* bright chirp-call */
        {  3,  7,  4,  0 },  /* arching howl */
        {  0,  2,  0,  5 },  /* nimble trill-up */
        {  5,  2, -2, -4 },  /* commanding downward roar */
        {  0,  5,  3,  7 },  /* dual-syllable melodic cry */
        {  2,  0,  3, -2 },  /* playful warble */
        {  0,  7, 12,  7 },  /* crystalline/astral chime */
        { -2,  0, -3, -5 },  /* deep tectonic growl */
    };
    int shape = (int)((h >> 3) & 7);
    if (t1 == 11) shape = 2;             /* SWARM favors rapid trill */
    else if (t1 == 8 || t1 == 13) shape = (h & 1) ? 3 : 7; /* STONE/WYRM favor roar/growl */
    else if (t1 == 17 || t1 == 5) shape = (h & 1) ? 6 : 0; /* ASTRAL/FROST favor chime */

    int n_syl = (rarity >= 3 || ((h >> 6) & 1)) ? 4 : 3;
    int duty1 = tb->duty;
    int duty2 = (duty1 + 1) & 3;
    int iv = tb->interval;
    if (type2 >= 0 && type2 < 18 && type2 != t1) {
        /* Secondary type colors ch2 harmony interval & ch3 wave. */
        iv = (iv + CRY_TIMBRES[type2].interval) / 2;
        if (!iv) iv = 5;
    }

    int i1 = 0, i2 = 0, i3 = 0, i4 = 0;
    int total_len = 0;
    for (int s = 0; s < n_syl; s++) {
        int last = (s == n_syl - 1);
        int ln = last ? step * 2 + 3 : step;
        int d = CONTOUR[shape][s];
        if (mode == CRY_FAINT) d = -s * 2;
        int n1 = clampi(root + d, 36, 104);
        int sl = 0;
        if (mode == CRY_FAINT) sl = -8 - s * 2;
        else if (s == 0 && (h & 16)) sl = 6 + slide_bias;
        else if (last) sl = (mode == CRY_HAPPY ? 8 : (d < 0 ? -7 : -3)) + slide_bias;
        else sl = (CONTOUR[shape][s + 1] > d ? 5 : -5) + slide_bias;

        u8 env1 = (u8)(vol1 | (last ? 3 : 1));
        u8 sw = (s == 0 && mode != CRY_FAINT && tb->sweep) ? tb->sweep : 0;
        sfx_cry_buf[0][i1++] = (SfxNote){ (u8)ln, (u8)n1, env1, (u8)duty1, (s8)clampi(sl, -36, 36), sw };

        /* ch2: harmonic overtone / echo syllable (offset by 1-2 frames on first syllable) */
        if (s == 0 && ((h >> 7) & 1)) {
            sfx_cry_buf[1][i2++] = (SfxNote){ 2, 0, 0, 0, 0, 0 };
            ln = ln > 2 ? ln - 2 : 2;
        }
        int n2 = clampi(n1 + iv, 36, 106);
        u8 env2 = (u8)(vol2 | (last ? 4 : 2));
        sfx_cry_buf[1][i2++] = (SfxNote){ (u8)ln, (u8)n2, env2, (u8)duty2, (s8)clampi(sl / 2, -24, 24), 0 };
        total_len += (last ? step * 2 + 3 : step);
    }
    sfx_cry_buf[0][i1] = (SfxNote){ 0, 0, 0, 0, 0, 0 };
    sfx_cry_buf[1][i2] = (SfxNote){ 0, 0, 0, 0, 0, 0 };

    /* ch3: warm wave body / vocal resonance underneath */
    int wshape = (type2 >= 0 && type2 < 18 && (h & 32)) ? CRY_TIMBRES[type2].wave : tb->wave;
    int wnote = clampi(root - (root >= 60 ? 12 : 0), 36, 92);
    int wvol = (mode == CRY_FAINT) ? 2 : (rarity >= 3 || weight_hg >= 600) ? 1 : 2;
    int wsl = mode == CRY_FAINT ? -6 : (mode == CRY_HAPPY ? 4 : -2);
    sfx_cry_buf[2][i3++] = (SfxNote){ (u8)clampi(total_len, 8, 44), (u8)wnote, (u8)wvol, (u8)wshape, (s8)wsl, 0 };
    sfx_cry_buf[2][i3] = (SfxNote){ 0, 0, 0, 0, 0, 0 };

    /* ch4: subtle texture (crackle / hiss / roar / flutter) if the type uses it */
    u8 nz = tb->noise, nv = tb->nvol;
    if (!nz && type2 >= 0 && type2 < 18) {
        nz = CRY_TIMBRES[type2].noise;
        nv = (u8)((CRY_TIMBRES[type2].nvol & 0xF0) ? ((CRY_TIMBRES[type2].nvol - 0x20) | 1) : 0);
    }
    if (mode == CRY_FIERCE && !nz) { nz = 0x65; nv = 0x72; }
    if (nz && nv && mode != CRY_FAINT) {
        int nlen = clampi(total_len * 2 / 3, 6, 26);
        if (mode == CRY_FIERCE && (nv & 0xF0) < 0xC0) nv = (u8)(nv + 0x20);
        sfx_cry_buf[3][i4++] = (SfxNote){ (u8)nlen, nz, nv, 0, 0, 0 };
    }
    sfx_cry_buf[3][i4] = (SfxNote){ 0, 0, 0, 0, 0, 0 };

    /* Commit to channels with priority 4 (above UI/move beats, below prio-5 fanfares). */
    for (int c = 0; c < 4; c++) {
        if (!sfx_cry_buf[c][0].len) continue;
        if (sfx_ch[c].n && sfx_ch[c].prio > 4) continue;
        sfx_ch[c].n = sfx_cry_buf[c];
        sfx_ch[c].prio = 4;
        sfx_start_note(c);
    }
    sfx_cry_active = 1;
}

/* Main entry point used across the game: plays a species' procedural cry. */
MAYBE_UNUSED static void sfx_play_cry(int species, int mode)
{
    int t1 = species >= 0 ? (species % 18) : 0;
    int t2 = 0xFF, weight = 250, speed = 70, rarity = 0;
    if (sfx_species_info) sfx_species_info(species, &t1, &t2, &weight, &speed, &rarity);
    sfx_play_cry_raw(species, t1, t2, weight, speed, rarity, mode);
}

/* Is anything still sounding? (tests and fades) */
static int sfx_busy(void) __attribute__((unused));
static int sfx_busy(void)
{
    for (int c = 0; c < 4; c++)
        if (sfx_ch[c].n) return 1;
    return 0;
}

/* Once per frame. */
static void sfx_update(void)
{
    if (!opt.sound) {
        if (sfx_on) sfx_stop_all();
        return;
    }
    int fanfare = 0, crying = 0;
    for (int c = 0; c < 4; c++) {
        if (!sfx_ch[c].n) continue;
        if (sfx_ch[c].prio >= 5) fanfare = 1;
        if (sfx_ch[c].n >= sfx_cry_buf[c] && sfx_ch[c].n < sfx_cry_buf[c] + 10) crying = 1;
    }
    sfx_fanfare = (u8)fanfare;
    sfx_cry_active = (u8)crying;
    for (int c = 0; c < 4; c++) {
        if (!sfx_ch[c].n) continue;
        if (sfx_ch[c].left > 1) {
            sfx_ch[c].left--;
            sfx_slide(c);
            continue;
        }
        sfx_ch[c].n++;
        if (!sfx_ch[c].n->len) {
            sfx_ch[c].n = 0;
            sfx_ch[c].prio = 0;
            sfx_silence(c);
            continue;
        }
        sfx_start_note(c);
    }
}
