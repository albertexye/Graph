#include <__stddef_unreachable.h>
#include <assert.h>
#include <string.h>

#include "array.h"
#include "config.h"

Array Array_new(Arena* const arena, const size_t size)
{
    return (Array){.numbers = Arena_alloc(arena, sizeof(gsize_t) * size),
                   .size = size};
}

void Array_removeByIndex(Array* const array, const size_t index)
{
    assert(array->size > 0 && "Removing from an empty array");
    assert(index < array->size && "Index out of range");
    --array->size;
    memmove(array->numbers + index, array->numbers + index + 1,
            sizeof(array->numbers[0]) * (array->size - index));
}

void Array_removeByValue(Array* const array, const gsize_t value)
{
#ifndef EDGE_BINARY_SEARCH
    for (size_t i = 0; i < array->size; ++i)
    {
        if (array->numbers[i] != value)
        {
            continue;
        }
        Array_removeByIndex(array, i);
        return;
    }
#else
    size_t low = 0, high = array->size - 1;
    while (low <= high)
    {
        const size_t mid = low + (high - low) / 2;
        if (array->numbers[mid] == value)
        {
            Array_removeByIndex(array, mid);
            return;
        }

        if (array->numbers[mid] < value)
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }
#endif
    assert(false && "Removing non-existing value");
    unreachable();
}
