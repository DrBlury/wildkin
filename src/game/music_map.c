/*
 * Which song plays where: the field song for each map, the bout themes,
 * the title screen, evolution ceremony, and the procedural species cry hook.
 * The engine is music.c; this file only picks songs and wires species audio.
 *
 * A map plays MapDef.song when it sets one; otherwise its song follows from
 * the map itself:
 *   HEARTH HALL (MF_HEAL)                          SONG_HEARTH
 *   Resonance Works / Forge / Bike Shop / Spire    SONG_WORKSHOP
 *   Willow Acre / Farmhouse (TS_FARM)              SONG_FARM
 *   Saffron Dunes / Sunwell (TS_DESERT)            SONG_DESERT
 *   Rootcoil Jungle / Canopy Hearth (TS_JUNGLE)    SONG_JUNGLE
 *   dark caves, crypts & stone lairs               SONG_CAVE
 *   Lumen City                                     SONG_CITY
 *   Coast / Harbor / Sea (TS_COAST, TS_TIDE)       SONG_COAST
 *   North / Snow (TS_SNOW, MF_SNOW)                SONG_SNOW
 *   Ashen / Grim / Volcanic                        SONG_GRIM
 *   Dream / Moonveil / Mirror Hall                 SONG_DREAM
 *   outdoors in other towns (MF_TOWN)              SONG_VILLAGE
 *   other outdoor maps (routes, woods)             SONG_ROUTE
 *   houses, shops and every other interior         SONG_VILLAGE
 *
 * Bouts (battle.c's battle_music_hook): wild bouts play SONG_BATTLE, warden
 * bouts play SONG_WARDEN, Hall Masters SONG_MASTER, legends SONG_LEGEND;
 * a win or a catch plays SONG_VICTORY (a Hall Master's PSG fanfare ducks it
 * at first), a loss plays SFX_DEFEAT and fades out, an escape fades out, and
 * when the bout closes the field song comes back.
 */

static u8 mus_field_song = SONG_NONE;  /* the song of the map the player is on */

static int music_song_for_map(int map)
{
    if (map < 0 || map >= MAP_COUNT) return SONG_VILLAGE;
    const MapDef *m = &MAPS[map];
    if (m->song > SONG_NONE && m->song < SONG_COUNT) return m->song;
    if (m->flags & MF_HEAL) return SONG_HEARTH;
    /* Dedicated landmark interiors and workshops */
    if (map == MAP_RESONANCE_WORKS || map == MAP_BIKE_SHOP || map == MAP_CLOCKWORK_SPIRE || map == MAP_FORGE)
        return SONG_WORKSHOP;
    if (map == MAP_FARMHOUSE) return SONG_FARM;
    if (map == MAP_SUNWELL_CISTERN) return SONG_DESERT;
    if (map == MAP_CANOPY_LODGE) return SONG_JUNGLE;
    if (!(m->flags & MF_OUTDOOR)) {
        if ((m->flags & MF_DARK) || m->tileset == TS_CAVE || m->tileset == TS_CRYPT ||
            m->scene == SC_CAVE || m->scene == SC_CRYPT)
            return SONG_CAVE;
        if (m->tileset == TS_DREAM) return SONG_DREAM;
        if (m->tileset == TS_VOLCANIC) return SONG_GRIM;
        if (m->tileset == TS_TIDE) return SONG_COAST;
        if (m->tileset == TS_SNOW) return SONG_SNOW;
        if (m->tileset == TS_DESERT) return SONG_DESERT;
        if (m->tileset == TS_JUNGLE) return SONG_JUNGLE;
        if (m->tileset == TS_FARM) return SONG_FARM;
        if (m->scene == SC_LAIR) return SONG_CAVE;
        return SONG_VILLAGE;
    }
    if (m->tileset == TS_FARM || m->scene == SC_FARM) return SONG_FARM;
    if (m->tileset == TS_DESERT) return SONG_DESERT;
    if (m->tileset == TS_JUNGLE) return SONG_JUNGLE;
    if (m->tileset == TS_CITY) return SONG_CITY;
    if (m->tileset == TS_DREAM || m->scene == SC_DREAM) return SONG_DREAM;
    if (m->tileset == TS_SNOW || (m->flags & MF_SNOW)) return SONG_SNOW;
    if (m->tileset == TS_GRIM || m->tileset == TS_DUSK || m->tileset == TS_VOLCANIC ||
        (m->flags & MF_ASH) || m->scene == SC_GRIM || m->scene == SC_VOLCANO)
        return SONG_GRIM;
    if (m->tileset == TS_COAST || m->tileset == TS_TIDE || m->scene == SC_COAST || m->scene == SC_SEA)
        return SONG_COAST;
    if (m->flags & MF_TOWN) return SONG_VILLAGE;
    return SONG_ROUTE;
}

/* field.c: the end of every map load. */
static void music_map_changed(int map)
{
    music_set_duck(0);
    mus_field_song = (u8)music_song_for_map(map);
    music_play(mus_field_song);
}

/* Restore the current field map's song (used after evolution/fusion/etc.). */
MAYBE_UNUSED static void music_resume_field(void)
{
    music_set_duck(0);
    music_play(mus_field_song != SONG_NONE ? mus_field_song : SONG_VILLAGE);
}

/* battle.c: bout cues (BCUE_*). */
static void music_battle_cue(int cue)
{
    music_set_duck(0);
    switch (cue) {
    case BCUE_START_WILD: music_play_now(SONG_BATTLE); break;
    case BCUE_START_WARDEN: music_play_now(SONG_WARDEN); break;
    case BCUE_START_MASTER: music_play_now(SONG_MASTER); break;
    case BCUE_START_LEGEND: music_play_now(SONG_LEGEND); break;
    case BCUE_WIN:
    case BCUE_MASTER_WIN:
    case BCUE_CAUGHT: music_play_now(SONG_VICTORY); break;
    case BCUE_LOSE:
        sfx_play(SFX_DEFEAT);
        music_stop();
        break;
    case BCUE_RUN: music_stop(); break;
    case BCUE_END: music_play(mus_field_song != SONG_NONE ? mus_field_song : SONG_VILLAGE); break;
    default: break;
    }
}

/* Provides species traits to sfx.c's procedural monster cry synthesizer. */
static void sfx_species_info_impl(int sp, int *type1, int *type2, int *weight_hg, int *speed, int *rarity)
{
    if (sp < 0 || sp >= SP_COUNT) return;
    const Species *s = &SPECIES[sp];
    *type1 = s->type1;
    *type2 = s->type2;
    *weight_hg = s->weight_hg;
    *speed = s->base[BS_SPE];
    *rarity = s->rarity;
}

/* Once at boot, after music_init(). */
static void music_map_init(void)
{
    battle_music_hook = music_battle_cue;
    sfx_species_info = sfx_species_info_impl;
}
