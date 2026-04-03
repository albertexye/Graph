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
    Queue queue = {
        .data = ARENA_ALLOC(arena, ssize_t, cap),
        .size = 0,
        .cap = cap,
    };
    if (mtx_init(&queue.mutex, mtx_plain) != thrd_success)
    {
        fprintf(stderr, "Failed to initialize queue mutex\n");
        exit(EXIT_FAILURE);
    }
    return queue;
}

void Queue_free(Queue* const queue)
{
    mtx_destroy(&queue->mutex);
}

void Queue_push(Queue* const queue, const ssize_t data)
{
    mtx_lock(&queue->mutex);
    // Most of the time, there's enough memory.
    if (__builtin_expect(queue->size == queue->cap, false))
    {
        fprintf(stderr, "Queue Out of Memory\n");
        exit(EXIT_FAILURE);
    }
    queue->data[queue->size++] = data;
    mtx_unlock(&queue->mutex);
}

ssize_t Queue_pop(Queue* const queue)
{
    mtx_lock(&queue->mutex);
    assert(queue->size > 0);
    const ssize_t data = queue->data[--queue->size];
    mtx_unlock(&queue->mutex);
    return data;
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
    if (mtx_init(&queue.mutex, mtx_plain) != thrd_success)
    {
        fprintf(stderr, "Failed to initialize queue mutex\n");
        exit(EXIT_FAILURE);
    }
    FREAD(file, queue.size, error);
    FREAD_N(file, queue.data, queue.size, error);
    return (QueueLoadResult)RESULT_OK(queue);
error:
    return (QueueLoadResult)RESULT_ERROR("failed to load queue from file");
}
