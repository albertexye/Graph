#include <assert.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <time.h>

#include "arena.h"
#include "bitmap.h"
#include "config.h"
#include "copwin.h"
#include "file.h"
#include "graph.h"
#include "queue.h"
#include "result.h"

constexpr gsize_t DIMENSION = K + L;

static bool Graph_isCaptured(const gsize_t* const config)
{
    for (size_t i = K; i < DIMENSION; ++i)
    {
        bool captured = false;
        const gsize_t robber_pos = config[i];
        for (size_t j = 0; j < K; ++j)
        {
            const gsize_t cop_pos = config[j];
            if (robber_pos == cop_pos)
            {
                captured = true;
                break;
            }
        }
        if (!captured)
        {
            return false;
        }
    }
    return true;
}

static ssize_t* Graph_generateIndexVector(Arena* const arena, const gsize_t n)
{
    // O(k + l)
    ssize_t* const index_vector = ARENA_ALLOC(arena, ssize_t, DIMENSION);
    ssize_t power = 1;
    for (size_t i = 0; i < DIMENSION; ++i)
    {
        index_vector[i] = power;
        power *= (ssize_t)n;
    }
    return index_vector;
}

static void Graph_decodeIndex(const gsize_t n, ssize_t flat_index,
                              gsize_t* const config)
{
    // O(k + l)
    for (size_t i = 0; i < DIMENSION; ++i)
    {
        config[i] = (gsize_t)(flat_index % n);
        flat_index /= n;
    }
}

static ssize_t Graph_power(const gsize_t n, gsize_t p)
{
    // O(log p)
    ssize_t nn = n;
    ssize_t ret = 1;
    while (p > 0)
    {
        if (p & 1)
        {
            ret *= nn;
        }
        nn *= nn;
        p >>= 1;
    }
    return ret;
}

static void Graph_incConfig(const gsize_t base, gsize_t* const config)
{
    for (size_t i = 0; i < DIMENSION; ++i)
    {
        ++config[i];
        // Carrying is very uncommon in general.
        if (__builtin_expect(config[i] < base, true))
        {
            break;
        }
        config[i] = 0;
    }
}

static void Graph_initNeighborConfig(
    const Graph* const inverted, const gsize_t len, const gsize_t* const config,
    gsize_t* const neighbor, gsize_t* const counter,
    const ssize_t* const index_vector, ssize_t* const curr_flat_index)
{
    // O(len)
    memset(counter, 0, len * sizeof(counter[0]));
    *curr_flat_index = 0;
    for (size_t i = 0; i < len; ++i)
    {
        const gsize_t neighbor_index = config[i];
        const gsize_t new_neighbor = inverted->vertices[neighbor_index].data[0];
        *curr_flat_index += new_neighbor * index_vector[i];
        neighbor[i] = inverted->vertices[neighbor_index].data[0];
    }
}

static bool Graph_incNeighborConfig(
    const Graph* const inverted, const gsize_t len, const gsize_t* const config,
    gsize_t* const neighbor, gsize_t* const counter,
    const ssize_t* const index_vector, ssize_t* const curr_flat_index)
{
    intmax_t flat_index = *curr_flat_index;
    for (size_t i = 0; i < len; ++i)
    {
        const gsize_t neighbor_index = config[i];
        const gsize_t base = inverted->vertices[neighbor_index].size;
        ++counter[i];
        const intmax_t old_neighbor = neighbor[i];
        // Carrying is very uncommon in general.
        if (__builtin_expect(counter[i] < base, true))
        {
            const intmax_t new_neighbor =
                inverted->vertices[neighbor_index].data[counter[i]];
            neighbor[i] = new_neighbor;
            flat_index += (new_neighbor - old_neighbor) * index_vector[i];
            *curr_flat_index = (ssize_t)flat_index;
            return false;
        }
        counter[i] = 0;
        const intmax_t new_neighbor =
            inverted->vertices[neighbor_index].data[0];
        neighbor[i] = new_neighbor;
        flat_index += (new_neighbor - old_neighbor) * index_vector[i];
    }
    return true;
}

typedef struct GraphInitRobberStateData
{
    const Graph* graph;
    ssize_t start_flat;
    ssize_t end_flat;
    BitMap* cop_state;
    esize_t* robber_state;
    Queue* queue;
} GraphInitRobberStateData;

static void
Graph_initRobberState(const Graph* const graph, const ssize_t start_flat,
                      const ssize_t end_flat, BitMap* const cop_state,
                      esize_t* const robber_state, Queue* const queue)
{
    // O(n^(k + l) * (k + l))
    const gsize_t n = graph->vertex_count;
    gsize_t i[DIMENSION];
    Graph_decodeIndex(n, start_flat, i);
    for (ssize_t flat_index = start_flat; flat_index < end_flat; ++flat_index)
    {
        // The vast majority of configs are not captured.
        if (__builtin_expect(Graph_isCaptured(i), false))
        {
            BitMap_set(cop_state, flat_index);
            robber_state[flat_index] = 0;
            Queue_push(queue, flat_index);
        }
        else
        {
            esize_t robber_possible_moves = 1;
            for (size_t j = K; j < DIMENSION; ++j)
            {
                robber_possible_moves *= (esize_t)graph->vertices[i[j]].size;
            }
            robber_state[flat_index] = robber_possible_moves;
        }
        Graph_incConfig(n, i);
    }
}

static int Graph_initRobberStateThread(void* const data)
{
    const GraphInitRobberStateData* const init_data = data;
    Graph_initRobberState(init_data->graph, init_data->start_flat,
                          init_data->end_flat, init_data->cop_state,
                          init_data->robber_state, init_data->queue);
    return EXIT_SUCCESS;
}

static void Graph_initRobberStateRun(const Graph* const graph,
                                     const ssize_t state_size,
                                     BitMap* const cop_state,
                                     esize_t* const robber_state,
                                     Queue* const queue)
{
    thrd_t threads[THREAD_COUNT - 1];
    GraphInitRobberStateData thread_data[THREAD_COUNT - 1];
    const ssize_t step = state_size / THREAD_COUNT;
    ssize_t start_flat = 0;
    for (size_t i = 0; i < THREAD_COUNT - 1; ++i, start_flat += step)
    {
        thread_data[i] = (GraphInitRobberStateData){
            .graph = graph,
            .start_flat = start_flat,
            .end_flat = start_flat + step,
            .cop_state = cop_state,
            .robber_state = robber_state,
            .queue = queue,
        };
        if (thrd_create(threads + i, Graph_initRobberStateThread,
                        (void*)(thread_data + i)) != thrd_success)
        {
            fprintf(stderr, "Failed to create thread.\n");
            exit(EXIT_FAILURE);
        }
    }
    Graph_initRobberState(graph, start_flat, state_size, cop_state,
                          robber_state, queue);
    for (size_t i = 0; i < THREAD_COUNT - 1; ++i)
    {
        thrd_join(threads[i], nullptr);
    }
}

static void Graph_initCopState(const Graph* const inverted,
                               const ssize_t* const index_vector,
                               esize_t* const robber_state, Queue* const queue)
{
    // O(n^k * k^l * (k + l + max_degree^l * l))
    const gsize_t n = inverted->vertex_count;
    // The queue contains all capture configs at this point,
    // so we don't need to check again.
    const size_t old_queue_size = queue->size;

    gsize_t i[DIMENSION];
    gsize_t j[DIMENSION];
    gsize_t robber_counter[L];
    for (size_t a = 0; a < old_queue_size; ++a)
    {
        Graph_decodeIndex(n, queue->data[a], i);
        const ssize_t c_curr_flat = queue->data[a] % index_vector[K];
        ssize_t r_prev_flat;
        Graph_initNeighborConfig(inverted, L, i + K, j, robber_counter,
                                 index_vector + K, &r_prev_flat);
        do
        {
            // j is the robber component of the neighbor of the robber
            // config.
            const ssize_t r_state_index = c_curr_flat + r_prev_flat;
            if (robber_state[r_state_index] == 0)
            {
                continue;
            }
            --robber_state[r_state_index];
            // The vast majority of the time, the counter is not 0.
            if (__builtin_expect(robber_state[r_state_index] == 0, false))
            {
                Queue_push(queue, r_state_index);
            }
        } while (!Graph_incNeighborConfig(inverted, L, i + K, j, robber_counter,
                                          index_vector + K, &r_prev_flat));
    }
}

static void Graph_step(const Graph* const inverted, const ssize_t c_states,
                       const ssize_t* const index_vector,
                       BitMap* const cop_state, esize_t* const robber_state,
                       Queue* const queue)
{
    const gsize_t n = inverted->vertex_count;
    const ssize_t curr_flat = Queue_pop(queue);

    gsize_t i[DIMENSION];
    gsize_t j[DIMENSION];

    Graph_decodeIndex(n, curr_flat, i);

    const ssize_t c_curr_flat = curr_flat % c_states;
    const ssize_t r_curr_flat = curr_flat - c_curr_flat;

    gsize_t cop_counter[K];
    gsize_t robber_counter[L];

    // i is r_{xy} that is newly captured.
    // Iterate through adjacent cop moves.
    ssize_t c_prev_flat;
    Graph_initNeighborConfig(inverted, K, i, j, cop_counter, index_vector,
                             &c_prev_flat);
    do
    {
        // j contains the adjacent cop config.
        // Calculate the flat index of c_prev with r_curr.
        const ssize_t c_state_index = c_prev_flat + r_curr_flat;
        // Skip copwin cop configs.
        if (BitMap_get(cop_state, c_state_index))
        {
            continue;
        }
        BitMap_set(cop_state, c_state_index);

        ssize_t r_prev_flat;
        Graph_initNeighborConfig(inverted, L, i + K, j + K, robber_counter,
                                 index_vector + K, &r_prev_flat);
        do
        {
            // j is the adjacent robber config.
            // Calculate the flat index of c_prev with r_prev.
            const ssize_t r_state_index = c_prev_flat + r_prev_flat;
            if (robber_state[r_state_index] == 0)
            {
                continue;
            }
            --robber_state[r_state_index];
            if (__builtin_expect(robber_state[r_state_index] == 0, false))
            {
                Queue_push(queue, r_state_index);
            }
        } while (!Graph_incNeighborConfig(inverted, L, i + K, j + K,
                                          robber_counter, index_vector + K,
                                          &r_prev_flat));
    } while (!Graph_incNeighborConfig(inverted, K, i, j, cop_counter,
                                      index_vector, &c_prev_flat));
}

bool Graph_scanStates(const ssize_t c_states, const ssize_t r_states,
                      const BitMap* const cop_state)
{
    for (size_t c_flat = 0; c_flat < c_states; ++c_flat)
    {
        bool cop_wins_all = true;
        ssize_t flat_index = c_flat;
        for (size_t r_flat = 0; r_flat < r_states;
             ++r_flat, flat_index += c_states)
        {
            if (!BitMap_get(cop_state, flat_index))
            {
                // The Robber found an escape for this Cop setup
                cop_wins_all = false;
                break;
            }
        }
        // If we found a Cop setup that covers all Robber spawns, the Cops win
        // the graph.
        if (cop_wins_all)
        {
            return true;
        }
    }
    return false;
}

static volatile sig_atomic_t interrupted = 0;

static void sigint_handler(const int signum)
{
    (void)signum;
    interrupted = 1;
}

static void Graph_saveProgress(const CopwinContext* const context)
{
    char answer = 0;
    while (answer != 'y' && answer != 'n')
    {
        printf("\nSave Progress? [y/n] ");
        scanf("%c", &answer);
    }
    if (answer == 'n')
    {
        return;
    }
    char path[128];
    while (true)
    {
        printf("Path: ");
        scanf("%127s", path);
        FILE* const file = fopen(path, "wb");
        if (file == nullptr)
        {
            printf("Failed to open file.\n");
            continue;
        }
        const Status status = CopwinContext_dump(context, file);
        fclose(file);
        if (!status.success)
        {
            printf("Failed to write to file.\n");
            continue;
        }
        break;
    }
}

bool Graph_isCopwin(CopwinContext* const context)
{
    const time_t start_time = time(nullptr);
    signal(SIGINT, sigint_handler);
    while (__builtin_expect(context->queue.size > 0, true))
    {
        if (interrupted)
        {
            break;
        }
        Graph_step(&context->inverted, context->c_states, context->index_vector,
                   &context->cop_state, context->robber_state, &context->queue);
        ++context->capture_counter;
        if ((context->capture_counter & 0b11111111111111111111) == 0)
        {
            const ssize_t progress =
                context->capture_counter / (context->state_size / 100);
            const time_t now = time(nullptr);
            const time_t time_diff = now - start_time;
            const uint64_t time_remaining =
                (uint64_t)(context->state_size - context->capture_counter) *
                (uint64_t)time_diff / (uint64_t)context->capture_counter;
            printf("\e[2K\r%u/%u - %u%% - %ld seconds passed - %lu seconds "
                   "remaining",
                   context->capture_counter, context->state_size, progress,
                   time_diff, time_remaining);
            fflush(stdout);
        }
    }
    printf("\n");
    signal(SIGINT, SIG_DFL);
    if (interrupted)
    {
        Graph_saveProgress(context);
        exit(0);
    }

    // Check if the cops have a winning strategy from ANY starting config.
    const bool result = Graph_scanStates(context->c_states, context->r_states,
                                         &context->cop_state);
    return result;
}

CopwinContext CopwinContext_new(Arena* const perm_arena,
                                Arena* const temp_arena,
                                const Graph* const graph)
{
    const gsize_t n = graph->vertex_count;
    const Graph inverted = Graph_invert(graph, perm_arena, temp_arena);
    Arena_clear(temp_arena);
    const ssize_t c_states = Graph_power(n, K);
    const ssize_t r_states = Graph_power(n, L);
    const ssize_t state_size = c_states * r_states;
    BitMap cop_state = BitMap_new(perm_arena, state_size);
    esize_t* const robber_state = ARENA_ALLOC(perm_arena, esize_t, state_size);
    const ssize_t* const index_vector =
        Graph_generateIndexVector(perm_arena, n);
    Queue queue = Queue_new(perm_arena, (perm_arena->size - perm_arena->used) /
                                            sizeof(ssize_t));
    Graph_initRobberStateRun(graph, state_size, &cop_state, robber_state,
                             &queue);
    Graph_initCopState(&inverted, index_vector, robber_state, &queue);
    const CopwinContext context = {
        .inverted = inverted,
        .cop_state = cop_state,
        .robber_state = robber_state,
        .queue = queue,
        .c_states = c_states,
        .r_states = r_states,
        .index_vector = index_vector,
        .state_size = state_size,
        .capture_counter = 0,
    };
    return context;
}

Status CopwinContext_dump(const CopwinContext* const context, FILE* const file)
{
    FWRITE(file, K, error);
    FWRITE(file, L, error);
    FWRITE(file, context->c_states, error);
    FWRITE(file, context->r_states, error);
    FWRITE(file, context->state_size, error);
    FWRITE(file, context->capture_counter, error);

    const Status graph_dump_status = Graph_dump(&context->inverted, file);
    if (!graph_dump_status.success)
    {
        return graph_dump_status;
    }
    const Status cop_state_dump_status = BitMap_dump(&context->cop_state, file);
    if (!cop_state_dump_status.success)
    {
        return cop_state_dump_status;
    }
    FWRITE_N(file, context->robber_state, context->state_size, error);
    const Status queue_dump_status = Queue_dump(&context->queue, file);
    if (!queue_dump_status.success)
    {
        return queue_dump_status;
    }
    return STATUS_OK;
error:
    return STATUS_ERROR("failed to write to context file");
}

CopwinContextLoadResult CopwinContext_load(Arena* const arena, FILE* const file)
{
    gsize_t k, l;
    ssize_t c_states, r_states, state_size, capture_counter;

    FREAD(file, k, error);
    FREAD(file, l, error);
    if (k != K || l != L)
    {
        return (CopwinContextLoadResult)RESULT_ERROR(
            "incompatiable cop/robber number");
    }
    FREAD(file, c_states, error);
    FREAD(file, r_states, error);
    FREAD(file, state_size, error);
    FREAD(file, capture_counter, error);

    const auto graph_load_result = Graph_load(arena, file);
    if (!graph_load_result.success)
    {
        return (CopwinContextLoadResult)RESULT_CONVERT(graph_load_result);
    }
    const Graph inverted = graph_load_result.value.data;

    const auto cop_state_load_result = BitMap_load(arena, file);
    if (!cop_state_load_result.success)
    {
        return (CopwinContextLoadResult)RESULT_CONVERT(cop_state_load_result);
    }
    const BitMap cop_state = cop_state_load_result.value.data;

    esize_t* const robber_state = ARENA_ALLOC(arena, esize_t, state_size);
    FREAD_N(file, robber_state, state_size, error);

    const ssize_t* const index_vector =
        Graph_generateIndexVector(arena, inverted.vertex_count);

    const auto queue_load_result =
        Queue_load(arena, (arena->size - arena->used) / sizeof(ssize_t), file);
    if (!queue_load_result.success)
    {
        return (CopwinContextLoadResult)RESULT_CONVERT(queue_load_result);
    }
    const Queue queue = queue_load_result.value.data;

    const CopwinContext context = {
        .inverted = inverted,
        .cop_state = cop_state,
        .robber_state = robber_state,
        .queue = queue,
        .c_states = c_states,
        .r_states = r_states,
        .state_size = state_size,
        .index_vector = index_vector,
        .capture_counter = capture_counter,
    };
    return (CopwinContextLoadResult)RESULT_OK(context);
error:
    return (CopwinContextLoadResult)RESULT_ERROR(
        "failed to read from context file");
}
