/*
 * The program cache of elf.library 54.5 (AmigaOS 4.1 Final Edition Update 3).
 *
 * Copyright (c) 2026 Richard Gibbs
 * SPDX-License-Identifier: MIT
 *
 * These are private structures, not a published interface. They hold for this
 * one version of the library, and elfcache_find() refuses any other.
 *
 * When a program ends, its entry is marked idle and its memory is kept, so
 * that the program starts faster next time. A task of the library, "ELF
 * Collector", looks once a second and frees an idle entry when it was loaded
 * more than 300 seconds ago, or when about 20 idle entries come before it.
 * How much memory is left makes no difference.
 *
 * An entry whose load time is 0 is old enough at once, so the task frees it
 * the next time it looks. That is all this program changes. The library sets a
 * new time when the program is loaded again. Hold the mutex to read or change
 * anything here.
 */
#ifndef ELFCACHE_H
#define ELFCACHE_H

#include <exec/libraries.h>
#include <exec/lists.h>
#include <exec/tasks.h>
#include <proto/exec.h>
#include <string.h>

#define ELFCACHE_VERSION  54
#define ELFCACHE_REVISION 5

struct ElfCache {
    struct List entries;                /*  0 */
    uint16 pad;
    APTR mutex;                         /* 16 */
    struct Task *collector;             /* 20 */
};

struct ElfCacheEntry {
    struct Node node;                   /*  0 */
    uint16 pad;
    uint32 num_copies;                  /* 16 */
    APTR copies;                        /* 20 */
    uint8 *handle;                      /* 24: the ELF handle */
    uint32 loaded_seconds;              /* 28: system up time at the load */
    uint32 loaded_micros;               /* 32 */
};

#define ELFCACHE_HEADER(entry)   (*(const uint8 **)((entry)->handle + 72))
#define ELFCACHE_SECTIONS(entry) (*(const uint8 **)((entry)->handle + 76))
#define ELFCACHE_NAME(entry)     (*(const char **)((entry)->handle + 104))
#define ELFCACHE_IS_IDLE(entry)  (*(int16 *)((entry)->handle + 294) != 0)

_Static_assert(__builtin_offsetof(struct ElfCache, mutex) == 16, "ElfCache layout");
_Static_assert(__builtin_offsetof(struct ElfCacheEntry, num_copies) == 16, "ElfCacheEntry layout");
_Static_assert(__builtin_offsetof(struct ElfCacheEntry, loaded_seconds) == 28, "ElfCacheEntry layout");

/* The cache, or NULL if this is not the library whose layout is known. */
static inline struct ElfCache *elfcache_find(struct Library *base)
{
    struct ElfCache *cache;
    const char *name;

    if (base == NULL || base->lib_Version != ELFCACHE_VERSION || base->lib_Revision != ELFCACHE_REVISION)
        return NULL;
    if (*(APTR *)((uint8 *)base + 36) != (APTR)IExec)
        return NULL;

    cache = *(struct ElfCache **)((uint8 *)base + 68);
    if (cache == NULL || cache->mutex == NULL || cache->collector == NULL)
        return NULL;

    name = cache->collector->tc_Node.ln_Name;
    if (name == NULL || strcmp(name, "ELF Collector") != 0 || cache->collector->tc_UserData != (APTR)base)
        return NULL;

    return cache;
}

static inline BOOL elfcache_is_expired(const struct ElfCacheEntry *entry)
{
    return entry->loaded_seconds == 0 && entry->loaded_micros == 0;
}

static inline void elfcache_expire(struct ElfCacheEntry *entry)
{
    entry->loaded_seconds = 0;
    entry->loaded_micros = 0;
}

#endif /* ELFCACHE_H */
