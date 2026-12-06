/* test_storage.c - automatic test for linux-app/storage.c. Owner: Person A
   Build: gcc -Wall -Wextra -o ~/test_storage software-tests/test_storage.c linux-app/storage.c -Ilinux-app
   It works in a temporary folder, so it never touches a real pet.save. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "storage.h"

#define SAVE PET_SAVE_FILE
#define TMP  PET_SAVE_FILE ".tmp"
#define BAD  PET_SAVE_FILE ".bad"

static int failures = 0;

static void check(int ok, const char *name) {
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

static void write_file(const char *name, const char *text) {
    FILE *f = fopen(name, "w");
    if (f) { fputs(text, f); fclose(f); }
}

static int exists(const char *name) { return access(name, F_OK) == 0; }

static int is(const Pet *p, int h, int hp, int he) {
    return p->hunger == h && p->happiness == hp && p->health == he;
}

int main(void) {
    char dir[] = "/tmp/storage_test_XXXXXX";
    if (mkdtemp(dir) == NULL || chdir(dir) != 0) { perror("setup"); return 1; }

    Pet p;

    /* 1. save then load gives the same numbers */
    Pet a = {85, 60, 40};
    int saved = storage_save(&a);
    int loaded = storage_load(&p);
    check(saved == 0 && loaded == 0 && is(&p, 85, 60, 40),
          "save then load gives the same numbers");
    check(!exists(TMP), "no .tmp file is left after a save");

    /* 2. missing file gives defaults */
    unlink(SAVE); unlink(BAD);
    loaded = storage_load(&p);
    check(loaded == -1 && is(&p, 70, 70, 70) && !exists(BAD),
          "missing file gives defaults (and no .bad file)");

    /* 3. garbage file gives defaults and creates pet.save.bad */
    unlink(SAVE); unlink(BAD);
    write_file(SAVE, "hello this is not a save file\n");
    loaded = storage_load(&p);
    check(loaded == -1 && is(&p, 70, 70, 70) && exists(BAD) && !exists(SAVE),
          "garbage file gives defaults and creates pet.save.bad");

    /* 4. truncated files give defaults */
    unlink(SAVE); unlink(BAD);
    write_file(SAVE, "PETSAVE 1\n85 70 7");
    loaded = storage_load(&p);
    check(loaded == -1 && is(&p, 70, 70, 70), "file cut off in a number gives defaults");

    unlink(SAVE); unlink(BAD);
    write_file(SAVE, "PETSAVE 1\n85 70 70\n");
    loaded = storage_load(&p);
    check(loaded == -1 && is(&p, 70, 70, 70), "file without END gives defaults");

    /* 5. numbers outside 0..100 are corrected */
    unlink(SAVE); unlink(BAD);
    write_file(SAVE, "PETSAVE 1\n150 -5 70\nEND\n");
    loaded = storage_load(&p);
    check(loaded == 0 && is(&p, 100, 0, 70), "numbers outside 0 to 100 are corrected");

    /* clean up the temporary folder */
    unlink(SAVE); unlink(TMP); unlink(BAD);
    chdir("/");
    rmdir(dir);

    if (failures == 0) printf("ALL TESTS PASSED\n");
    else printf("%d TEST(S) FAILED\n", failures);
    return failures ? 1 : 0;
}
