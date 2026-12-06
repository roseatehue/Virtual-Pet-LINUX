/* storage_stub.c - temporary fake until Person A's storage.c is on main */
#include "storage.h"

int storage_load(Pet *p) {
    p->hunger = p->happiness = p->health = 70;
    return -1;
}

int storage_save(const Pet *p) {
    (void)p; 
    return 0;  /* does nothing yet */
}
