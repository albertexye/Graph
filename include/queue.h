#pragma once

#include <stdio.h>
#include <threads.h>

#include "arena.h"
#include "config.h"
#include "result.h"

/**
 * @struct Queue
 * @brief A thread-safe queue of ssize_t.
 */
typedef struct Queue
{
    ssize_t* data;
    ssize_t size;
    ssize_t cap;
    mtx_t mutex;
} Queue;

/**
 * @brief Creates a new Queue.
 *
 * @param arena The arena allocator.
 * @param cap The initial capacity.
 * @return The created Queue.
 */
[[nodiscard]] Queue Queue_new(Arena* arena, ssize_t cap);

/**
 * @brief Pushes an element into the queue.
 *
 * @param queue The queue object.
 * @param data The element to push.
 */
void Queue_push(Queue* queue, ssize_t data);

/**
 * @brief Pops an element from the queue.
 *
 * @param queue The queue object.
 * @return The popped element.
 */
ssize_t Queue_pop(Queue* queue);

/**
 * @brief Frees the mutex of the queue.
 *
 * @param queue The queue object.
 */
void Queue_free(Queue* queue);

/**
 * @brief Saves a Queue to a file.
 *
 * @param queue The queue to save.
 * @param file The file to write to.
 * @return Whether the operation is successful.
 */
[[nodiscard]] Status Queue_dump(const Queue* queue, FILE* file);

RESULT_DEFINE(Queue) QueueLoadResult;

/**
 * @brief Loads a Queue from a file.
 *
 * @param arena The arena allocator.
 * @param cap The capacity.
 * @param file The file to read from.
 * @return The loaded Queue or an error.
 */
[[nodiscard]] QueueLoadResult Queue_load(Arena* arena, ssize_t cap, FILE* file);
