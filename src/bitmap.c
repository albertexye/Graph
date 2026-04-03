#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "arena.h"
#include "bitmap.h"
#include "file.h"
#include "result.h"

BitMap BitMap_new(Arena* const arena, const ssize_t size)
{
    const ssize_t actual_size = (size + 7) / 8;
    uint8_t* const memory = ARENA_ALLOC(arena, uint8_t, actual_size);
    return (BitMap){
        .data = memory,
        .size = size,
    };
}

bool BitMap_get(const BitMap* const bitmap, const ssize_t index)
{
    assert(index < bitmap->size);
    const uint8_t mask = 1 << (index & 7);
    const size_t byte_index = index / 8;
    const uint8_t byte = bitmap->data[byte_index];
    return byte & mask;
}

void BitMap_set(BitMap* const bitmap, const ssize_t index)
{
    assert(index < bitmap->size);
    const uint8_t mask = 1 << (index & 7);
    const size_t byte_index = index / 8;
    bitmap->data[byte_index] |= mask;
}

void BitMap_unset(BitMap* const bitmap, const ssize_t index)
{
    assert(index < bitmap->size);
    const uint8_t mask = ~(1 << (index & 7));
    const size_t byte_index = index / 8;
    bitmap->data[byte_index] &= mask;
}

Status BitMap_dump(const BitMap* const bitmap, FILE* const file)
{
    const ssize_t actual_size = (bitmap->size + 7) / 8;
    FWRITE(file, bitmap->size, error);
    FWRITE_N(file, bitmap->data, actual_size, error);
    return STATUS_OK;
error:
    return STATUS_ERROR("failed to write bitmap to file");
}

BitMapLoadResult BitMap_load(Arena* const arena, FILE* const file)
{
    ssize_t size;
    FREAD(file, size, error);
    const ssize_t actual_size = (size + 7) / 8;
    uint8_t* const data = ARENA_ALLOC(arena, uint8_t, actual_size);
    FREAD_N(file, data, actual_size, error);
    const BitMap bitmap = {
        .data = data,
        .size = size,
    };
    return (BitMapLoadResult)RESULT_OK(bitmap);
error:
    return (BitMapLoadResult)RESULT_ERROR("failed to load bitmap from file");
}

void BitMap_clear(BitMap* const bitmap)
{
    const ssize_t actual_size = (bitmap->size + 7) / 8;
    memset(bitmap->data, 0, actual_size);
}
