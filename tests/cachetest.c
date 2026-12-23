/*
 * Runs a 20 MB program under many different names, with ElfCacheLimit and
 * then without it, and shows how much executable memory is left.
 *
 * Usage: cachetest <ElfCacheLimit> <bigprog>
 * Run it soon after a restart, in a directory with 25 MB free, with no other
 * ElfCacheLimit running.
 *
 * Copyright (c) 2026 Richard Gibbs
 * SPDX-License-Identifier: MIT
 */

#include <proto/dos.h>
#include <proto/exec.h>
#include <dos/dostags.h>
#include <stdio.h>
#include <string.h>

#include "../src/elfcache.h"

#define MB          (1024UL * 1024UL)
#define TASK_NAME   "ElfCacheLimit under test"
#define LOG_NAME    "cachetest.log"

static struct ElfCache *cache;

/* How many 1 MB blocks of executable memory can be had at once. */
static int free_mb(void)
{
    static APTR block[1024];
    int n = 0, i;

    while (n < 1024 && (block[n] = IExec->AllocVecTags(MB, AVT_Type, MEMF_EXECUTABLE, TAG_DONE)) != NULL)
        n++;
    for (i = 0; i < n; i++)
        IExec->FreeVec(block[i]);
    return n;
}

static BOOL is_cached(const char *name)
{
    BOOL found = FALSE;
    struct Node *node;

    IExec->MutexObtain(cache->mutex);
    for (node = IExec->GetHead(&cache->entries); node != NULL && !found; node = IExec->GetSucc(node)) {
        struct ElfCacheEntry *entry = (struct ElfCacheEntry *)node;
        const char *entry_name = ELFCACHE_NAME(entry);

        found = ELFCACHE_IS_IDLE(entry) && entry_name != NULL && strstr(entry_name, name) != NULL;
    }
    IExec->MutexRelease(cache->mutex);
    return found;
}

/* Runs the big program under 'count' names; returns how many runs worked. */
static int run_many(char tag, int count)
{
    char name[32] = "big_test", next[32], command[48];
    int ran = 0, i;

    for (i = 0; i < count; i++) {
        snprintf(next, sizeof(next), "big_%c%d", tag, i);
        if (!IDOS->Rename(name, next))
            break;
        strcpy(name, next);
        snprintf(command, sizeof(command), "%s >NIL:", name);
        if (IDOS->SystemTags(command, TAG_DONE) == 0)
            ran++;
        if (i % 5 == 4)
            printf("  %d of %d ran, %d MB free\n", ran, i + 1, free_mb());
        fflush(stdout);
    }
    IDOS->Rename(name, "big_test");
    return ran;
}

int main(int argc, char **argv)
{
    struct Library *elf_base;
    struct Task *tool;
    char command[512];
    int with, without, failed = 0;

    if (argc != 3) {
        printf("usage: cachetest <ElfCacheLimit> <bigprog>\n");
        return 20;
    }

    elf_base = IExec->OpenLibrary("elf.library", 0);
    cache = elfcache_find(elf_base);
    if (cache == NULL) {
        printf("not elf.library %d.%d\n", ELFCACHE_VERSION, ELFCACHE_REVISION);
        if (elf_base != NULL)
            IExec->CloseLibrary(elf_base);
        return 5;
    }

    snprintf(command, sizeof(command), "C:Copy \"%s\" big_test QUIET", argv[2]);
    IDOS->SystemTags(command, TAG_DONE);

    printf("Start: %d MB free\n", free_mb());
    snprintf(command, sizeof(command), "\"%s\" VERBOSE", argv[1]);
    IDOS->SystemTags(command, SYS_Asynch, TRUE, SYS_Input, IDOS->Open("NIL:", MODE_OLDFILE),
                     SYS_Output, IDOS->Open(LOG_NAME, MODE_NEWFILE), NP_Name, TASK_NAME, TAG_DONE);
    IDOS->Delay(100);

    IDOS->SystemTags("C:List >NIL: C:", TAG_DONE);
    IDOS->SystemTags("C:Date >NIL:", TAG_DONE);
    IDOS->Delay(200);
    if (is_cached("C/List") && is_cached("C/Date")) {
        printf("PASS small programs stay cached\n");
    } else {
        printf("FAIL small programs stay cached\n");
        failed++;
    }

    printf("With ElfCacheLimit:\n");
    with = run_many('w', 40);
    printf("%s all 40 ran\n", with == 40 ? "PASS" : "FAIL");
    failed += (with != 40);

    tool = IExec->FindTask(TASK_NAME);
    if (tool != NULL)
        IExec->Signal(tool, SIGBREAKF_CTRL_C);
    IDOS->Delay(150);
    if (tool != NULL && IExec->FindTask(TASK_NAME) == NULL) {
        printf("PASS CTRL-C ends it\n");
    } else {
        printf("FAIL CTRL-C ends it\n");
        failed++;
    }

    printf("Without it (error messages are expected):\n");
    without = run_many('o', 20);
    printf("INFO %d of 20 ran\n", without);

    IDOS->Delete("big_test");
    IExec->CloseLibrary(elf_base);
    printf("%s\n", failed == 0 ? "PASS" : "FAIL");
    return failed == 0 ? 0 : 10;
}
