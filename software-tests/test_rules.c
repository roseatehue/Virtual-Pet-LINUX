/* test_rules.c - automatic test for linux-app/pet_rules.c. Owner: Person C
   Build: gcc -Wall -Wextra -o test_rules test_rules.c ../linux-app/pet_rules.c -I../linux-app
   No hardware and no files needed. */
#include <stdio.h>
#include "pet_rules.h"

static int failures = 0;

static void check(int ok, const char *name) {
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

static int is(const Pet *p, int h, int hp, int he) {
    return p->hunger == h && p->happiness == hp && p->health == he;
}

int main(void) {
    Pet p;

    p = (Pet){50, 50, 50};
    pet_feed(&p);
    check(is(&p, 65, 50, 50), "feed adds 15 to hunger");

    p = (Pet){95, 50, 50};
    pet_feed(&p);
    check(p.hunger == 100, "feed stops at 100");

    p = (Pet){50, 50, 50};
    pet_play(&p);
    check(is(&p, 50, 65, 50), "play adds 15 to happiness");

    p = (Pet){50, 90, 50};
    pet_play(&p);
    check(p.happiness == 100, "play stops at 100");

    p = (Pet){70, 70, 70};
    pet_tick(&p);
    check(is(&p, 69, 69, 70), "normal tick: hunger and happiness -1, health same");

    p = (Pet){0, 50, 50};
    pet_tick(&p);
    check(p.hunger == 0, "hunger never goes below 0");

    p = (Pet){20, 50, 50};
    pet_tick(&p);
    check(is(&p, 19, 49, 49), "hunger under 20: health -1");

    p = (Pet){50, 19, 50};
    pet_tick(&p);
    check(p.health == 49, "happiness under 20: health -1");

    p = (Pet){1, 50, 50};
    pet_tick(&p);
    check(is(&p, 0, 49, 47), "hunger reaches 0: health -3");

    p = (Pet){90, 90, 50};
    pet_tick(&p);
    check(is(&p, 89, 89, 51), "both stats 80 or more: health +1");

    p = (Pet){90, 90, 100};
    pet_tick(&p);
    check(p.health == 100, "health stops at 100");

    p = (Pet){0, 0, 2};
    pet_tick(&p);
    check(p.health == 0, "health never goes below 0");

    printf(failures ? "SOME TESTS FAILED\n" : "ALL RULE TESTS PASSED\n");
    return failures ? 1 : 0;
}
