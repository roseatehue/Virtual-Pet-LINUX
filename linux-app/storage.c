/* storage.c - save and load the pet. Owner: Person A */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "storage.h"

#define TMP_FILE PET_SAVE_FILE ".tmp"
#define BAD_FILE PET_SAVE_FILE ".bad"

/* Writes the file safely: tmp file, fsync, then rename.
   Returns 0 = saved, -1 = failed. */
static int save_atomic(const Pet *p) {
    int fd = open(TMP_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return -1;
    char buf[64];
    int n = snprintf(buf, sizeof buf, "PETSAVE 1\n%d %d %d\nEND\n",
                     p->hunger, p->happiness, p->health);
    if (write(fd, buf, n) != n || fsync(fd) != 0) { close(fd); return -1; }
    if (close(fd) != 0) return -1;
    return rename(TMP_FILE, PET_SAVE_FILE) == 0 ? 0 : -1;
}

int storage_save(const Pet *p) {
    int r = save_atomic(p);
    if (r != 0) perror("storage_save");
    return r;
}

static void set_defaults(Pet *p) {
    p->hunger = p->happiness = p->health = 70;
}

static int clamp(int v) {
    return v < 0 ? 0 : (v > 100 ? 100 : v);
}

int storage_load(Pet *p) {
    set_defaults(p);

    FILE *f = fopen(PET_SAVE_FILE, "r");
    if (f == NULL) return -1;               /* no save yet: normal, no .bad file */

    int version = 0, h = 0, hp = 0, he = 0;
    char end[8] = "";
    int ok = fscanf(f, "PETSAVE %d %d %d %d %7s", &version, &h, &hp, &he, end) == 5
             && version == 1 && strcmp(end, "END") == 0;
    fclose(f);

    if (!ok) {
        rename(PET_SAVE_FILE, BAD_FILE);    /* keep the damaged file to look at */
        return -1;                          /* defaults were already set above */
    }

    p->hunger = clamp(h);
    p->happiness = clamp(hp);
    p->health = clamp(he);
    return 0;
}
