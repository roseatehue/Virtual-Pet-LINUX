/* pet.h - the pet's data, shared by everyone. Owner: Person C */
#ifndef PET_H
#define PET_H

/* All three stats are 0-100 */
typedef struct {
    int hunger;     /* 100 = full, 0 = starving */
    int happiness;
    int health;
} Pet;

#define PET_SAVE_FILE "pet.save"
#define SERIAL_PORT   "/dev/ttyUSB0"   /* change if your board shows up elsewhere */

#endif
