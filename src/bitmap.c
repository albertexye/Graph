#include <assert.h>
#include <stdint.h>

#include "arena.h"
#include "bitmap.h"

BitMap BitMap_new(Arena* const arena, const size_t size)
{
    const size_t actual_size = (size + 7) / 8;
    uint8_t* const memory = ARENA_ALLOC(arena, uint8_t, actual_size);
    return (BitMap){.data = memory,
#ifdef DEBUG
                    .size = size
#endif
    };
}

bool BitMap_get(const BitMap* const bitmap, const size_t index)
{
    assert(index < bitmap->size);
    const uint8_t mask = 1 << (index & 7);
    const size_t byte_index = index / 8;
    const uint8_t byte = bitmap->data[byte_index];
    return byte & mask;
}

void BitMap_set(BitMap* const bitmap, const size_t index)
{
    assert(index < bitmap->size);
    const uint8_t mask = 1 << (index & 7);
    const size_t byte_index = index / 8;
    bitmap->data[byte_index] |= mask;
}

void BitMap_unset(BitMap* const bitmap, const size_t index)
{
    assert(index < bitmap->size);
    const uint8_t mask = ~(1 << (index & 7));
    const size_t byte_index = index / 8;
    bitmap->data[byte_index] &= mask;
}
