/* NetHack 5.0	nhwebsound.c */
/* Copyright (c) Kevin Tam, 2026.                                 */
/* NetHack may be freely redistributed.  See license for details. */

/* a sound library that plays nothing itself: it passes each sound to the
   web front end as an event, see nhwebfx.h */

#include "hack.h"
#include <emscripten.h>

staticfn void nhweb_achievement(schar, schar, int32_t);
staticfn void nhweb_soundeffect(char *, int32_t, int32_t);
staticfn void nhweb_hero_playnotes(int32_t, const char *, int32_t);

struct sound_procs nhweb_sound_procs = {
    SOUNDID(nhweb),
    SOUND_TRIGGER_ACHIEVEMENTS | SOUND_TRIGGER_SOUNDEFFECTS
        | SOUND_TRIGGER_HEROMUSIC,
    (void (*)(void)) 0,                                       /* init */
    (void (*)(const char *)) 0,                               /* exit */
    nhweb_achievement,
    nhweb_soundeffect,
    nhweb_hero_playnotes,
    (void (*)(char *, int32_t, int32_t)) 0,                   /* usersound */
    (void (*)(int32_t, int32_t, int32_t)) 0,                  /* ambience */
    (void (*)(char *, int32_t, int32_t, int32_t, int32_t)) 0, /* verbal */
};

staticfn void
nhweb_achievement(schar achievement, schar sa2, int32_t value)
{
    NHWEB_FX(sound_achievement, .achievement = achievement, .sa2 = sa2,
             .value = value);
}

staticfn void
nhweb_soundeffect(char *desc UNUSED, int32_t effect, int32_t volume)
{
    NHWEB_FX(sound_effect, .effect = effect, .volume = volume);
}

/* up to the first ten notes A to G, three bits each from the lowest, A as 1;
   anything else in the tune is skipped */
staticfn void
nhweb_hero_playnotes(int32_t instrument, const char *str, int32_t volume)
{
    int notes = 0, shift = 0;

    for (; str && *str && shift < 30; str++)
        if (*str >= 'A' && *str <= 'G') {
            notes |= (*str - 'A' + 1) << shift;
            shift += 3;
        }
    NHWEB_FX(sound_notes, .instrument = instrument, .notes = notes,
             .volume = volume);
}

struct nhweb_se_name {
    enum sound_effect_entries seid;
    const char *name;
};
#define SEFFECTS_AUTOMAP
static const struct nhweb_se_name se_names[] = {
#include "seffects.h"
};
#undef SEFFECTS_AUTOMAP

static const char *const sa2_names[number_of_sa2_entries] = {
    "", "splashscreen", "newgame_nosplash", "restoregame", "xplevelup",
    "xpleveldown"
};

EMSCRIPTEN_KEEPALIVE const char *nhweb_sound_names(void);

/* the names the events' numbers stand for, a line each: sound effects by
   number from 1, then sound_achievement's sa2 numbers from 1 */
const char *
nhweb_sound_names(void)
{
    static char *names;
    const char *byid[number_of_se_entries] = { 0 };
    size_t len = 2;
    int i;
    char *p;

    if (names)
        return names;
    for (i = 0; i < SIZE(se_names); i++) {
        byid[se_names[i].seid] = se_names[i].name;
        len += strlen(se_names[i].name) + 1;
    }
    for (i = 1; i < number_of_sa2_entries; i++)
        len += strlen(sa2_names[i]) + 1;
    names = p = (char *) alloc(len);
    *p = '\0';
    for (i = 1; i < number_of_se_entries; i++) {
        Strcpy(p, i > 1 ? " " : "");
        Strcat(p, byid[i] ? byid[i] : "");
        p = eos(p);
    }
    Strcpy(p, "\n");
    for (i = 1; i < number_of_sa2_entries; i++) {
        Strcat(p, i > 1 ? " " : "");
        Strcat(p, sa2_names[i]);
    }
    return names;
}

EMSCRIPTEN_KEEPALIVE const char *nhweb_place(void);

/* Gehennom's mazes by their terrain: mostly ice, mostly water, walled with
   iron bars, or fire; worked out once per level */
staticfn const char *
nhweb_gehennom_place(void)
{
    static d_level seen;
    static const char *place;
    int x, y, ice = 0, water = 0, bars = 0;

    if (place && on_level(&seen, &u.uz))
        return place;
    for (x = 1; x < COLNO; x++)
        for (y = 0; y < ROWNO; y++) {
            int typ = levl[x][y].typ;

            if (typ == ICE)
                ice++;
            else if (IS_POOL(typ) || typ == WATER)
                water++;
            else if (typ == IRONBARS)
                bars++;
        }
    place = (ice >= 80 && ice >= water) ? "gehennom_ice"
            : (water >= 80)             ? "gehennom_water"
            : (bars >= 30)              ? "gehennom_bars"
                                        : "gehennom";
    seen = u.uz;
    return place;
}

/* the kind of place the hero is in, for sounds that belong to it; empty
   before the game has a level */
const char *
nhweb_place(void)
{
    d_level *z = &u.uz;

    if (!z->dlevel)
        return "";
    if (Is_astralevel(z))
        return "astral";
    if (Is_earthlevel(z))
        return "earth";
    if (Is_airlevel(z))
        return "air";
    if (Is_firelevel(z))
        return "fire";
    if (Is_waterlevel(z))
        return "water";
    if (isok(u.ux, u.uy) && In_W_tower(u.ux, u.uy, z))
        return "wizard_tower";
    if (In_V_tower(z))
        return "vlad_tower";
    if (Is_valley(z))
        return "valley";
    if (Is_sanctum(z))
        return "sanctum";
    if (In_hell(z))
        return nhweb_gehennom_place();
    if (Is_stronghold(z))
        return "castle";
    if (Is_medusa_level(z))
        return "medusa";
    if (Is_knox(z))
        return "ludios";
    if (In_quest(z))
        return Is_qstart(z) ? "quest_home" : "quest";
    if (In_sokoban(z))
        return "sokoban";
    if (In_mines(z))
        return Is_mineend_level(z) ? "mines_end"
               : svl.level.flags.has_town ? "minetown"
                                          : "mines";
    if (Is_oracle_level(z))
        return "oracle";
    return "dungeon";
}
