#pragma once

#include <stddef.h>

#include "arena.h"
#include "config.h"

#define ARRAY_DEFINE(T, Name)                                                  \
    typedef struct Name                                                        \
    {                                                                          \
        T* data;                                                               \
        size_t size;                                                           \
    } Name;                                                                    \
                                                                               \
    static inline Name Name##_new(Arena* const arena, const size_t size)       \
    {                                                                          \
        return (Name){                                                         \
            .data = ARENA_ALLOC(arena, T, size),                               \
            .size = size,                                                      \
        };                                                                     \
    }

ARRAY_DEFINE(gsize_t, GsizeArray);

ARRAY_DEFINE(esize_t, EsizeArray);
