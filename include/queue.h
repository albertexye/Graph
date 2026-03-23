#pragma once

#include <stdio.h>

#include "arena.h"
#include "config.h"
#include "result.h"

typedef struct Queue
{
    ssize_t* data;
    ssize_t size;
    ssize_t cap;
} Queue;

[[nodiscard]] Queue Queue_new(Arena* arena, ssize_t cap);

void Queue_push(Queue* queue, ssize_t data);

ssize_t Queue_pop(Queue* queue);

[[nodiscard]] Status Queue_dump(const Queue* queue, FILE* file);

RESULT_DEFINE(Queue) QueueLoadResult;

[[nodiscard]] QueueLoadResult Queue_load(Arena* arena, ssize_t cap, FILE* file);
