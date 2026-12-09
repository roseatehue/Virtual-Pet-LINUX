/* pet_rules.h - the pet's rules, no hardware and no threads. Owner: Person C */
#ifndef PET_RULES_H
#define PET_RULES_H

#include "pet.h"

/* Feed button: hunger +15 (max 100). */
void pet_feed(Pet *p);

/* Play button: happiness +15 (max 100). */
void pet_play(Pet *p);

/* One time step: hunger and happiness drop by 1, health follows them. */
void pet_tick(Pet *p);

#endif
