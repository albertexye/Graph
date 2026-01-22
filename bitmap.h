#pragma once

#include "arena.h"
#include <stddef.h>
#include <stdint.h>

typedef struct BitMap
{
    uint8_t* data;
#ifdef DEBUG
    size_t size;
#endif
} BitMap;

BitMap BitMap_new(Arena* arena, size_t size);

bool BitMap_get(const BitMap* bitmap, size_t index);

void BitMap_set(BitMap* bitmap, size_t index);

void BitMap_unset(BitMap* bitmap, size_t index);
