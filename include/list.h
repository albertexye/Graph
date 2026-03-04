#pragma once

#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "arena.h"
#include "config.h"

#define LIST_DEFINE(T, Name)                                                   \
    typedef struct Name                                                        \
    {                                                                          \
        T* data;                                                               \
        size_t size;                                                           \
        size_t cap;                                                            \
    } Name;                                                                    \
                                                                               \
    static inline Name Name##_new(Arena* const arena, const size_t cap)        \
    {                                                                          \
        assert(cap != 0);                                                      \
        return (Name){                                                         \
            .data = ARENA_ALLOC(arena, T, cap),                                \
            .size = 0,                                                         \
            .cap = cap,                                                        \
        };                                                                     \
    }                                                                          \
                                                                               \
    static inline void Name##_add(Name* const list, Arena* const arena,        \
                                  const T data)                                \
    {                                                                          \
        if (list->size < list->cap)                                            \
        {                                                                      \
            goto assign;                                                       \
        }                                                                      \
        list->cap = list->cap + (list->cap + 1) / 2; /* growth factor: 1.5 */  \
        T* const memory = ARENA_ALLOC(arena, T, list->cap);                    \
        memcpy(memory, list->data, sizeof(T) * list->size);                    \
        list->data = memory;                                                   \
    assign:                                                                    \
        list->data[list->size++] = data;                                       \
    }                                                                          \
                                                                               \
    static inline T Name##_pop(Name* const list)                               \
    {                                                                          \
        assert(list->size != 0);                                               \
        return list->data[--list->size];                                       \
    }

LIST_DEFINE(gsize_t, GsizeList);

LIST_DEFINE(esize_t, EsizeList);
