/* NetHack 5.0	nhwebfx.h */
/* Copyright (c) Kevin Tam, 2026.                                 */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * Events for the web front end: what happens in the game, as it happens,
 * for it to show as it likes.  Raising one only appends it to a buffer, so
 * events can't change the game; a hook's arguments mustn't either, as other
 * builds don't evaluate them.
 *
 * Each field is an int of one of these kinds, which are all the front end's
 * decoder knows:
 *   int      a number
 *   bool     0 or 1
 *   mon      a monster's m_id, 0 for the hero, or -1 for none or not known
 *   species  a mons[] index
 *   coord    a map x or y
 *
 * Add, change or drop events freely: the front end reads the list below from
 * the core, and decodes events by their names.
 *
 * attack: a to-hit roll against the creature at x, y; it hits when
 *   roll < tohit, or regardless when engulfed, so hit is the outcome;
 *   seen if the hero attacked or could spot the defender; ax, ay is the
 *   attacker's square, 0 if not known, and ranged a missile's.
 * damage: the creature at x, y lost amount hit points; seen if the hero
 *   could spot it.
 * death: a monster died, after any life-saving; seen if the hero could spot
 *   it.
 * sound_effect, sound_achievement, sound_notes: the core's sounds, as
 *   nhwebsound.c passes them on; nhweb_sound_names() names the effect and
 *   achievement kind numbers.  notes holds up to ten notes, three bits each
 *   from the lowest, A as 1; instrument is a General MIDI program number.
 */

#ifndef NHWEBFX_H
#define NHWEBFX_H

#define NHWEB_FX_EVENTS(E, F) \
    E(attack, F(attacker, mon) F(defender, mon) F(x, coord) F(y, coord) \
              F(roll, int) F(sides, int) F(tohit, int) F(hit, bool) \
              F(seen, bool) F(ax, coord) F(ay, coord) F(ranged, bool)) \
    E(damage, F(target, mon) F(x, coord) F(y, coord) F(amount, int) \
              F(seen, bool)) \
    E(death, F(mon, mon) F(species, species) F(x, coord) F(y, coord) \
             F(seen, bool)) \
    E(sound_effect, F(effect, int) F(volume, int)) \
    E(sound_achievement, F(achievement, int) F(kind, int) F(value, int)) \
    E(sound_notes, F(instrument, int) F(notes, int) F(volume, int))

#ifdef __EMSCRIPTEN__

#define NHWEB_FX_ENUM(name, fields) NHWEB_FX_##name,
enum nhweb_fx_type {
    NHWEB_FX_NONE = 0,
    NHWEB_FX_EVENTS(NHWEB_FX_ENUM, NHWEB_FX_IGNORE)
    NHWEB_FX_COUNT
};
#undef NHWEB_FX_ENUM

#define NHWEB_FX_FIELD(name, kind) int name;
#define NHWEB_FX_STRUCT(name, fields) struct nhweb_fx_##name { fields };
NHWEB_FX_EVENTS(NHWEB_FX_STRUCT, NHWEB_FX_FIELD)
#undef NHWEB_FX_STRUCT
#undef NHWEB_FX_FIELD

extern void nhweb_fx_raise(int, const int *, int);
extern void nhweb_fx_flush(void);

/* NHWEB_FX(attack, .attacker = mtmp->m_id, .roll = j, ...); fields left
   out are 0 */
#define NHWEB_FX(name, ...) \
    nhweb_fx_raise(NHWEB_FX_##name,                                       \
                   (const int *) &(const struct nhweb_fx_##name) {        \
                       __VA_ARGS__ },                                     \
                   (int) (sizeof (struct nhweb_fx_##name) / sizeof (int)))

#else /* !__EMSCRIPTEN__ */

#define NHWEB_FX(name, ...) ((void) 0)
#define nhweb_fx_flush() ((void) 0)

#endif /* __EMSCRIPTEN__ */

#endif /* NHWEBFX_H */
