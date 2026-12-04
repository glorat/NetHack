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
 *   attacker's square, 0 if not known, and ranged a missile's.  weapon is
 *   the weapon or missile's otyp, 0 for none; skill its objects[] oc_skill
 *   (negative for ammunition and missiles) and wclass its class's symbol
 *   character; bare if the hero, unpolymorphed, struck with no weapon.
 * damage: the creature at x, y lost amount hit points, of damage type
 *   adtyp (AD_PHYS if plain or not known); seen if the hero could spot it.
 * death: a monster died, after any life-saving; mclass is its class's
 *   symbol character and size its msize; seen if the hero could spot it.
 * weapon_effect: a weapon's special effect of damage type adtyp landed on
 *   the creature at x, y, unresisted, such as Fire Brand burning.
 * launch: the creature at x, y threw or fired weapon (as for attack);
 *   launcher is the oc_skill of the launcher it was fired from, 0 if thrown
 *   by hand, and weight its weight.
 * move: the hero (mon 0) or a monster went from fx, fy to x, y on the
 *   level, by a step or any other way, such as a teleport; seen if the hero
 *   could spot the monster.  Each step of a run or travel is its own event,
 *   though the screen is redrawn only now and then.
 * sound_effect, sound_achievement, sound_notes: the core's sounds, as
 *   nhwebsound.c passes them on; nhweb_sound_names() names the effect and
 *   sa2 numbers.  notes holds up to ten notes, three bits each
 *   from the lowest, A as 1; instrument is a General MIDI program number.
 */

#ifndef NHWEBFX_H
#define NHWEBFX_H

#define NHWEB_FX_EVENTS(E, F) \
    E(attack, F(attacker, mon) F(defender, mon) F(x, coord) F(y, coord) \
              F(roll, int) F(sides, int) F(tohit, int) F(hit, bool) \
              F(seen, bool) F(ax, coord) F(ay, coord) F(ranged, bool) \
              F(weapon, int) F(skill, int) F(wclass, int) F(bare, bool)) \
    E(damage, F(target, mon) F(x, coord) F(y, coord) F(amount, int) \
              F(seen, bool) F(adtyp, int)) \
    E(death, F(mon, mon) F(species, species) F(x, coord) F(y, coord) \
             F(seen, bool) F(mclass, int) F(size, int)) \
    E(weapon_effect, F(target, mon) F(x, coord) F(y, coord) F(adtyp, int) \
                     F(seen, bool)) \
    E(launch, F(thrower, mon) F(x, coord) F(y, coord) F(weapon, int) \
              F(skill, int) F(wclass, int) F(launcher, int) \
              F(weight, int) F(seen, bool)) \
    E(move, F(mon, mon) F(fx, coord) F(fy, coord) F(x, coord) F(y, coord) \
            F(seen, bool)) \
    E(sound_effect, F(effect, int) F(volume, int)) \
    E(sound_achievement, F(achievement, int) F(sa2, int) F(value, int)) \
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
/* the damage type of the hero's next damage event, if it comes on the turn
   it was noted on */
extern int nhweb_hero_adtyp;
extern long nhweb_hero_adtyp_turn;
#define NHWEB_FX_HERO_ADTYP(t) \
    ((void) (nhweb_hero_adtyp = (t), nhweb_hero_adtyp_turn = svm.moves))
#define NHWEB_FX_HERO_ADTYP_NOW() \
    (nhweb_hero_adtyp_turn == svm.moves ? nhweb_hero_adtyp : AD_PHYS)

/* NHWEB_FX(attack, .attacker = mtmp->m_id, .roll = j, ...); fields left
   out are 0 */
/* the weapon, skill and wclass fields for a weapon or missile, or none */
#define NHWEB_FX_WEAPON(o)                                                \
    .weapon = (o) ? (int) (o)->otyp : 0,                                  \
    .skill = (o) ? (int) objects[(o)->otyp].oc_skill : 0,                 \
    .wclass = (o) ? (int) def_oc_syms[(int) (o)->oclass].sym : 0
#define NHWEB_FX(name, ...) \
    nhweb_fx_raise(NHWEB_FX_##name,                                       \
                   (const int *) &(const struct nhweb_fx_##name) {        \
                       __VA_ARGS__ },                                     \
                   (int) (sizeof (struct nhweb_fx_##name) / sizeof (int)))

#else /* !__EMSCRIPTEN__ */

#define NHWEB_FX(name, ...) ((void) 0)
#define NHWEB_FX_HERO_ADTYP(t) ((void) 0)
#define nhweb_fx_flush() ((void) 0)

#endif /* __EMSCRIPTEN__ */

#endif /* NHWEBFX_H */
