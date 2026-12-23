/*
 * ElfCacheLimit - limits the memory that ended programs keep on AmigaOS 4.1
 *
 * Copyright (c) 2026 Richard Gibbs
 * SPDX-License-Identifier: MIT
 */

#include <proto/dos.h>
#include <proto/exec.h>
#include <dos/dos.h>
#include <dos/rdargs.h>

#include "elfcache.h"

#define DEFAULT_LIMIT_MB 32
#define MAX_LIMIT_MB     1024

static const char version[] __attribute__((used)) = "$VER: ElfCacheLimit 0.1 (23.12.2026)";

/* Bytes that the loaded sections of an entry take. */
static uint32 entry_size(const struct ElfCacheEntry *entry)
{
    const uint8 *header = ELFCACHE_HEADER(entry);
    const uint8 *section = ELFCACHE_SECTIONS(entry);
    uint32 total = 0;
    uint32 count, i;

    if (header == NULL || section == NULL)
        return 0;

    count = *(const uint16 *)(header + 48);                 /* e_shnum */
    for (i = 0; i < count; i++, section += 40) {
        if (*(const uint32 *)(section + 8) & 2)             /* sh_flags: SHF_ALLOC */
            total += *(const uint32 *)(section + 20);       /* sh_size */
    }

    return total;
}

/*
 * Keeps the programs loaded last, up to 'limit' bytes, and expires the other
 * ended ones. The list starts with the program loaded last.
 */
static void limit_cache(struct ElfCache *cache, uint32 limit, BOOL verbose)
{
    uint32 kept = 0, expired = 0, expired_bytes = 0;
    struct Node *node;

    IExec->MutexObtain(cache->mutex);

    for (node = IExec->GetHead(&cache->entries); node != NULL; node = IExec->GetSucc(node)) {
        struct ElfCacheEntry *entry = (struct ElfCacheEntry *)node;
        uint32 size;

        if (!ELFCACHE_IS_IDLE(entry) || elfcache_is_expired(entry))
            continue;

        size = entry_size(entry);
        if (size <= limit - kept) {
            kept += size;
        } else {
            elfcache_expire(entry);
            expired++;
            expired_bytes += size;
        }
    }

    IExec->MutexRelease(cache->mutex);

    if (verbose && expired > 0) {
        IDOS->Printf("ElfCacheLimit: expired %lu (%lu KB), kept %lu KB\n",
                     expired, expired_bytes / 1024, kept / 1024);
    }
}

int main(int argc, char **argv)
{
    int32 args[2] = { 0, 0 };
    int32 limit = DEFAULT_LIMIT_MB;
    BOOL verbose;
    struct RDArgs *rdargs;
    struct Library *elf_base;
    struct ElfCache *cache;

    (void)argv;
    if (argc == 0)                                          /* started from Workbench */
        return RETURN_FAIL;

    rdargs = IDOS->ReadArgs("LIMIT/N,VERBOSE/S", args, NULL);
    if (rdargs == NULL) {
        IDOS->PrintFault(IDOS->IoErr(), "ElfCacheLimit");
        return RETURN_ERROR;
    }
    if (args[0] != 0)
        limit = *(int32 *)args[0];
    verbose = (args[1] != 0);
    IDOS->FreeArgs(rdargs);

    if (limit < 0 || limit > MAX_LIMIT_MB) {
        IDOS->Printf("ElfCacheLimit: LIMIT must be from 0 to %ld (MB)\n", (int32)MAX_LIMIT_MB);
        return RETURN_ERROR;
    }

    elf_base = IExec->OpenLibrary("elf.library", 0);        /* stays open while we run */
    cache = elfcache_find(elf_base);
    if (cache == NULL) {
        IDOS->Printf("ElfCacheLimit: this works with elf.library %ld.%ld only; nothing was changed\n",
                     (int32)ELFCACHE_VERSION, (int32)ELFCACHE_REVISION);
        if (elf_base != NULL)
            IExec->CloseLibrary(elf_base);
        return RETURN_WARN;
    }

    while ((IExec->SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) == 0) {
        limit_cache(cache, (uint32)limit * 1024 * 1024, verbose);
        IDOS->Delay(TICKS_PER_SECOND);
    }

    IExec->CloseLibrary(elf_base);
    return RETURN_OK;
}
