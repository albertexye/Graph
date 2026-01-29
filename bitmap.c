#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "arena.h"
#include "bitmap.h"

BitMap BitMap_new(Arena* const arena, const size_t size)
{
    const size_t actual_size = (size + 7) / 8;
    uint8_t* const memory = Arena_alloc(arena, actual_size);
    return (BitMap){.data = memory,
#if BITMAP_BOUNDS_CHECKING
                    .size = size
#endif
    };
}

bool BitMap_get(const BitMap* const bitmap, const size_t index)
{
#if BITMAP_BOUNDS_CHECKING
    if (index >= bitmap->size)
    {
        perror("Bitmap index out of range");
        exit(1);
    }
#endif
    return (bitmap->data[index / 8]) & (1 << (index & 7));
}

void BitMap_set(BitMap* const bitmap, const size_t index)
{
#if BITMAP_BOUNDS_CHECKING
    if (index >= bitmap->size)
    {
        perror("Bitmap index out of range");
        exit(1);
    }
#endif
    bitmap->data[index / 8] |= 1 << (index & 7);
}

void BitMap_unset(BitMap* const bitmap, const size_t index)
{
#if BITMAP_BOUNDS_CHECKING
    if (index >= bitmap->size)
    {
        perror("Bitmap index out of range");
        exit(1);
    }
#endif
    bitmap->data[index / 8] &= ~(1 << (index & 7));
}
