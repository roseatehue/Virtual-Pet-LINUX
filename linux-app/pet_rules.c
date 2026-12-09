/* pet_rules.c - what feeding, playing and time do to the pet. Owner: Person C */
#include "pet_rules.h"

#define BUTTON_GAIN 15

/* Keep a stat between 0 and 100. */
static int clamp(int v) {
    return v < 0 ? 0 : (v > 100 ? 100 : v);
}

void pet_feed(Pet *p) {
    p->hunger = clamp(p->hunger + BUTTON_GAIN);
}

void pet_play(Pet *p) {
    p->happiness = clamp(p->happiness + BUTTON_GAIN);
}

void pet_tick(Pet *p) {
    p->hunger = clamp(p->hunger - 1);
    p->happiness = clamp(p->happiness - 1);

    if (p->hunger == 0 || p->happiness == 0)
        p->health = clamp(p->health - 3);      /* starving or miserable: fast loss */
    else if (p->hunger < 20 || p->happiness < 20)
        p->health = clamp(p->health - 1);      /* low: slow loss */
    else if (p->hunger >= 80 && p->happiness >= 80)
        p->health = clamp(p->health + 1);      /* well cared for: recovers */
}
