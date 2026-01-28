#include <__stddef_unreachable.h>
#include <assert.h>
#include <string.h>

#include "array.h"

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
    for (size_t i = 0; i < array->size; ++i)
    {
        if (array->numbers[i] != value)
        {
            continue;
        }
        Array_removeByIndex(array, i);
        return;
    }
    assert(false && "Removing non-existing value");
    unreachable();
}
