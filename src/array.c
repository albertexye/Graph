#include "array.h"
#include "arena.h"
#include "file.h"
#include "result.h"

Array Array_new(Arena* const arena, const gsize_t size)
{
    return (Array){
        .data = ARENA_ALLOC(arena, gsize_t, size),
        .size = size,
    };
}

Status Array_dump(const Array* const array, FILE* const file)
{
    FWRITE(file, array->size, error);
    FWRITE_N(file, array->data, array->size, error);
    return STATUS_OK;
error:
    return STATUS_ERROR("failed to write array to file");
}

ArrayLoadResult Array_load(Arena* const arena, FILE* const file)
{
    Array array;
    FREAD(file, array.size, error);
    array.data = ARENA_ALLOC(arena, gsize_t, array.size);
    FREAD_N(file, array.data, array.size, error);
    return (ArrayLoadResult)RESULT_OK(array);
error:
    return (ArrayLoadResult)RESULT_ERROR("failed to read array from file");
}
