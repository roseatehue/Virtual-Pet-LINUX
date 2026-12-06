/* storage.h - save and load the pet. Owner: Person A (implements in storage.c) */
#ifndef STORAGE_H
#define STORAGE_H

#include "pet.h"

/* Fill *p from the save file. Returns 0 if loaded, -1 if defaults (70,70,70) were used. */
int storage_load(Pet *p);

/* Write *p to the save file safely (tmp file, fsync, rename). */
void storage_save(const Pet *p);

#endif
