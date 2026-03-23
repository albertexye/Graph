#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "arena.h"
#include "config.h"
#include "file.h"
#include "queue.h"
#include "result.h"

Queue Queue_new(Arena* const arena, const ssize_t cap)
{
    return (Queue){
        .data = ARENA_ALLOC(arena, ssize_t, cap),
        .size = 0,
        .cap = cap,
    };
}

void Queue_push(Queue* const queue, const ssize_t data)
{
    // Most of the time, there's enough memory.
    if (__builtin_expect(queue->size == queue->cap, false))
    {
        fprintf(stderr, "Queue Out of Memory\n");
        exit(EXIT_FAILURE);
    }
    queue->data[queue->size++] = data;
}

ssize_t Queue_pop(Queue* const queue)
{
    assert(queue->size > 0);
    return queue->data[--queue->size];
}

Status Queue_dump(const Queue* const queue, FILE* const file)
{
    FWRITE(file, queue->size, error);
    FWRITE_N(file, queue->data, queue->size, error);
    return STATUS_OK;
error:
    return STATUS_ERROR("failed to write queue to file");
}

QueueLoadResult Queue_load(Arena* const arena, const ssize_t cap,
                           FILE* const file)
{
    Queue queue = {
        .data = ARENA_ALLOC(arena, ssize_t, cap),
        .size = 0,
        .cap = cap,
    };
    FREAD(file, queue.size, error);
    FREAD_N(file, queue.data, queue.size, error);
    return (QueueLoadResult)RESULT_OK(queue);
error:
    return (QueueLoadResult)RESULT_ERROR("failed to load queue from file");
}
