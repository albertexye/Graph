#include <assert.h>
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

#if SAVE_PROGRESS
#include <signal.h>
#endif

/**
 * @brief Checks if the current configuration is a capture.
 *
 * A configuration is a capture if all robbers are at the same position as one
 * of the cops.
 *
 * @param k The number of cops.
 * @param l The number of robbers.
 * @param config The current configuration.
 * @return Whether the configuration is a capture.
 */
static bool Graph_isCaptured(const gsize_t k, const gsize_t l,
                             const gsize_t* const config)
{
    const gsize_t dimension = k + l;
    for (size_t i = k; i < dimension; ++i)
    {
        bool captured = false;
        const gsize_t robber_pos = config[i];
        for (size_t j = 0; j < k; ++j)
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

/**
 * @brief Generates the index vector for converting a configuration to a flat
 * index.
 *
 * @param arena The arena allocator.
 * @param n The number of vertices.
 * @param dimension The dimension of the configuration.
 * @return The index vector.
 */
static ssize_t* Graph_generateIndexVector(Arena* const arena, const gsize_t n,
                                          const gsize_t dimension)
{
    ssize_t* const index_vector = ARENA_ALLOC(arena, ssize_t, dimension);
    ssize_t power = 1;
    for (size_t i = 0; i < dimension; ++i)
    {
        index_vector[i] = power;
        power *= (ssize_t)n;
    }
    return index_vector;
}

/**
 * @brief Decodes a flat index to a configuration.
 *
 * @param n The number of vertices.
 * @param dimension The dimension of the configuration.
 * @param flat_index The flat index.
 * @param config The output configuration.
 */
static void Graph_decodeIndex(const gsize_t n, const gsize_t dimension,
                              ssize_t flat_index, gsize_t* const config)
{
    for (size_t i = 0; i < dimension; ++i)
    {
        config[i] = (gsize_t)(flat_index % (ssize_t)n);
        flat_index /= n;
    }
}

/**
 * @brief Calculates n^p.
 *
 * @param n The base.
 * @param p The exponent.
 * @return n^p.
 */
static ssize_t Graph_power(const gsize_t n, gsize_t p)
{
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

/**
 * @brief Increments a configuration.
 *
 * @param base The base of the configuration.
 * @param dimension The dimension of the configuration.
 * @param config The configuration to increment.
 */
static void Graph_incConfig(const gsize_t base, const gsize_t dimension,
                            gsize_t* const config)
{
    for (size_t i = 0; i < dimension; ++i)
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

/**
 * @brief Initializes the neighbor configuration iterator.
 *
 * @param inverted The inverted graph.
 * @param len The number of vertices in the configuration to iterate.
 * @param config The current configuration.
 * @param neighbor The output neighbor configuration.
 * @param counter The internal counter for iteration.
 * @param index_vector The index vector.
 * @param curr_flat_index The output flat index of the neighbor configuration.
 */
static void Graph_initNeighborConfig(
    const Graph* const inverted, const gsize_t len, const gsize_t* const config,
    gsize_t* const neighbor, gsize_t* const counter,
    const ssize_t* const index_vector, ssize_t* const curr_flat_index)
{
    memset(counter, 0, len * sizeof(counter[0]));
    *curr_flat_index = 0;
    for (size_t i = 0; i < len; ++i)
    {
        const gsize_t neighbor_index = config[i];
        const gsize_t new_neighbor = inverted->vertices[neighbor_index].data[0];
        *curr_flat_index += new_neighbor * index_vector[i];
        neighbor[i] = new_neighbor;
    }
}

/**
 * @brief Increments the neighbor configuration iterator.
 *
 * @param inverted The inverted graph.
 * @param len The number of vertices in the configuration to iterate.
 * @param config The current configuration.
 * @param neighbor The output neighbor configuration.
 * @param counter The internal counter for iteration.
 * @param index_vector The index vector.
 * @param curr_flat_index The output flat index of the neighbor configuration.
 * @return Whether the iteration has finished.
 */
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

/**
 * @brief Initializes the robber state for a range of configurations.
 *
 * @param k The number of cops.
 * @param l The number of robbers.
 * @param graph The graph object.
 * @param start_flat The start flat index.
 * @param end_flat The end flat index.
 * @param cop_state The cop state bitmap.
 * @param robber_state The robber state array.
 * @param queue The queue object.
 */
static void Graph_initRobberState(const gsize_t k, const gsize_t l,
                                  const Graph* const graph,
                                  const ssize_t start_flat,
                                  const ssize_t end_flat,
                                  BitMap* const cop_state,
                                  esize_t* const robber_state,
                                  Queue* const queue)
{
    const gsize_t n = graph->vertex_count;
    const gsize_t dimension = k + l;
    gsize_t i[dimension];
    Graph_decodeIndex(n, dimension, start_flat, i);
    for (ssize_t flat_index = start_flat; flat_index < end_flat; ++flat_index)
    {
        // The vast majority of configs are not captured.
        if (__builtin_expect(Graph_isCaptured(k, l, i), false))
        {
            BitMap_set(cop_state, flat_index);
            robber_state[flat_index] = 0;
            Queue_push(queue, flat_index);
        }
        else
        {
            esize_t robber_possible_moves = 1;
            for (size_t j = k; j < dimension; ++j)
            {
                robber_possible_moves *= (esize_t)graph->vertices[i[j]].size;
            }
            robber_state[flat_index] = robber_possible_moves;
        }
        Graph_incConfig(n, dimension, i);
    }
}

/**
 * @struct GraphInitRobberStateData
 * @brief Data for robber state initialization thread.
 */
typedef struct GraphInitRobberStateData
{
    const Graph* graph;
    gsize_t k;
    gsize_t l;
    ssize_t start_flat;
    ssize_t end_flat;
    BitMap* cop_state;
    esize_t* robber_state;
    Queue* queue;
} GraphInitRobberStateData;

/**
 * @brief Thread entry point for robber state initialization.
 *
 * @param data The GraphInitRobberStateData object.
 * @return EXIT_SUCCESS.
 */
static int Graph_initRobberStateThread(void* const data)
{
    const GraphInitRobberStateData* const init_data = data;
    Graph_initRobberState(init_data->k, init_data->l, init_data->graph,
                          init_data->start_flat, init_data->end_flat,
                          init_data->cop_state, init_data->robber_state,
                          init_data->queue);
    return EXIT_SUCCESS;
}

/**
 * @brief Runs the robber state initialization in parallel.
 *
 * @param k The number of cops.
 * @param l The number of robbers.
 * @param graph The graph object.
 * @param state_size The total state size.
 * @param cop_state The cop state bitmap.
 * @param robber_state The robber state array.
 * @param queue The queue object.
 */
static void Graph_initRobberStateRun(const gsize_t k, const gsize_t l,
                                     const Graph* const graph,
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
            .k = k,
            .l = l,
            .start_flat = start_flat & (~(ssize_t)(7)),
            .end_flat = (start_flat + step) & (~(ssize_t)(7)),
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
    Graph_initRobberState(k, l, graph, start_flat & (~(ssize_t)(7)), state_size,
                          cop_state, robber_state, queue);
    for (size_t i = 0; i < THREAD_COUNT - 1; ++i)
    {
        thrd_join(threads[i], nullptr);
    }
}

/**
 * @brief Initializes the cop state.
 *
 * @param k The number of cops.
 * @param l The number of robbers.
 * @param inverted The inverted graph.
 * @param index_vector The index vector.
 * @param robber_state The robber state array.
 * @param queue The queue object.
 */
static void Graph_initCopState(const gsize_t k, const gsize_t l,
                               const Graph* const inverted,
                               const ssize_t* const index_vector,
                               esize_t* const robber_state, Queue* const queue)
{
    // O(n^k * k^l * (k + l + max_degree^l * l))
    const gsize_t n = inverted->vertex_count;
    const gsize_t dimension = k + l;
    // The queue contains all capture configs at this point,
    // so we don't need to check again.
    const size_t old_queue_size = queue->size;

    gsize_t i[dimension];
    gsize_t j[dimension];
    gsize_t robber_counter[l];
    for (size_t a = 0; a < old_queue_size; ++a)
    {
        Graph_decodeIndex(n, dimension, queue->data[a], i);
        const ssize_t c_curr_flat = queue->data[a] % index_vector[k];
        ssize_t r_prev_flat;
        Graph_initNeighborConfig(inverted, l, i + k, j, robber_counter,
                                 index_vector + k, &r_prev_flat);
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
        } while (!Graph_incNeighborConfig(inverted, l, i + k, j, robber_counter,
                                          index_vector + k, &r_prev_flat));
    }
}

/**
 * @brief Performs one step of the cop-win algorithm.
 *
 * @param k The number of cops.
 * @param l The number of robbers.
 * @param inverted The inverted graph.
 * @param c_states The number of cop states.
 * @param index_vector The index vector.
 * @param cop_state The cop state bitmap.
 * @param robber_state The robber state array.
 * @param queue The queue object.
 */
static void Graph_step(const gsize_t k, const gsize_t l,
                       const Graph* const inverted, const ssize_t c_states,
                       const ssize_t* const index_vector,
                       BitMap* const cop_state, esize_t* const robber_state,
                       Queue* const queue)
{
    const gsize_t n = inverted->vertex_count;
    const gsize_t dimension = k + l;
    const ssize_t curr_flat = Queue_pop(queue);

    gsize_t i[dimension];
    gsize_t j[dimension];

    Graph_decodeIndex(n, dimension, curr_flat, i);

    const ssize_t c_curr_flat = curr_flat % c_states;
    const ssize_t r_curr_flat = curr_flat - c_curr_flat;

    gsize_t cop_counter[k];
    gsize_t robber_counter[l];

    // i is r_{xy} that is newly captured.
    // Iterate through adjacent cop moves.
    ssize_t c_prev_flat;
    Graph_initNeighborConfig(inverted, k, i, j, cop_counter, index_vector,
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
        Graph_initNeighborConfig(inverted, l, i + k, j + k, robber_counter,
                                 index_vector + k, &r_prev_flat);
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
        } while (!Graph_incNeighborConfig(inverted, l, i + k, j + k,
                                          robber_counter, index_vector + k,
                                          &r_prev_flat));
    } while (!Graph_incNeighborConfig(inverted, k, i, j, cop_counter,
                                      index_vector, &c_prev_flat));
}

/**
 * @brief Scans the states to determine if the cops win.
 *
 * @param c_states The number of cop states.
 * @param r_states The number of robber states.
 * @param cop_state The cop state bitmap.
 * @return Whether the cops win.
 */
static bool Graph_scanStates(const ssize_t c_states, const ssize_t r_states,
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

#if SAVE_PROGRESS
static volatile sig_atomic_t interrupted = 0;

/**
 * @brief Signal handler for SIGINT.
 *
 * @param signum The signal number.
 */
static void sigint_handler(const int signum)
{
    (void)signum;
    interrupted = 1;
}

/**
 * @brief Saves the progress to a file.
 *
 * @param context The copwin context.
 */
static void Graph_saveProgress(const CopwinContext* const context)
{
    FILE* const file = fopen(PROGRESS_FILE, "wb");
    if (file == nullptr)
    {
        printf("Failed to open progress file.\n");
        return;
    }
    const Status status = CopwinContext_dump(context, file);
    fclose(file);
    if (!status.success)
    {
        printf("Failed to write to progress file.\n");
    }
}
#endif

bool Graph_isCopwin(CopwinContext* const context)
{
#if SHOW_PROGRESS
    const time_t start_time = time(nullptr);
#endif
#if SAVE_PROGRESS
    signal(SIGINT, sigint_handler);
#endif
    while (__builtin_expect(context->queue.size > 0
#if SAVE_PROGRESS
                                && !interrupted
#endif
                            ,
                            true))
    {
        Graph_step(context->k, context->l, &context->inverted,
                   context->c_states, context->index_vector,
                   &context->cop_state, context->robber_state, &context->queue);
        ++context->capture_counter;
#if SHOW_PROGRESS
        if ((context->capture_counter & 0b111111111111111111) == 0)
        {
            const double progress = (double)context->capture_counter /
                                    ((double)context->state_size / 100.0);
            const time_t now = time(nullptr);
            const time_t time_diff = now - start_time;
            const uint64_t time_remaining =
                (uint64_t)(context->state_size - context->capture_counter) *
                (uint64_t)time_diff / (uint64_t)context->capture_counter;
            printf("\e[2K\r%u/%u - %.2f%% - %ld seconds passed - %lu seconds "
                   "remaining",
                   context->capture_counter, context->state_size, progress,
                   time_diff, time_remaining);
            fflush(stdout);
        }
#endif
    }
#if SHOW_PROGRESS
    const double progress = (double)context->capture_counter /
                            ((double)context->state_size / 100.0);
    const time_t now = time(nullptr);
    const time_t time_diff = now - start_time;
    printf("\e[2K\r%u/%u - %.2f%% - %ld seconds passed - completed\n",
           context->capture_counter, context->state_size, progress, time_diff);
#endif
#if SAVE_PROGRESS
    signal(SIGINT, SIG_DFL);
    if (interrupted)
    {
        Graph_saveProgress(context);
        exit(0);
    }
#endif

    // Check if the cops have a winning strategy from ANY starting config.
    const bool result = Graph_scanStates(context->c_states, context->r_states,
                                         &context->cop_state);
    return result;
}

CopwinContext CopwinContext_new(Arena* const arena, const gsize_t k,
                                const gsize_t l, const Graph* const graph)
{
    const gsize_t n = graph->vertex_count;
    const gsize_t dimension = k + l;
    const Graph inverted = Graph_invert(graph, arena, arena);
    const ssize_t c_states = Graph_power(n, k);
    const ssize_t r_states = Graph_power(n, l);
    const ssize_t state_size = c_states * r_states;
    BitMap cop_state = BitMap_new(arena, state_size);
    esize_t* const robber_state = ARENA_ALLOC(arena, esize_t, state_size);
    const ssize_t* const index_vector =
        Graph_generateIndexVector(arena, n, dimension);
    const ssize_t available_space =
        (arena->size - arena->used) / sizeof(ssize_t);
    Queue queue = Queue_new(
        arena, available_space < state_size ? available_space : state_size);
    Graph_initRobberStateRun(k, l, graph, state_size, &cop_state, robber_state,
                             &queue);
    Graph_initCopState(k, l, &inverted, index_vector, robber_state, &queue);
    const CopwinContext context = {
        .k = k,
        .l = l,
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
    FWRITE(file, context->k, error);
    FWRITE(file, context->l, error);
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
    FREAD(file, c_states, error);
    FREAD(file, r_states, error);
    FREAD(file, state_size, error);
    FREAD(file, capture_counter, error);

    const gsize_t dimension = k + l;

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
        Graph_generateIndexVector(arena, inverted.vertex_count, dimension);

    const ssize_t available_space =
        (arena->size - arena->used) / sizeof(ssize_t);
    const auto queue_load_result = Queue_load(
        arena, available_space < state_size ? available_space : state_size,
        file);
    if (!queue_load_result.success)
    {
        return (CopwinContextLoadResult)RESULT_CONVERT(queue_load_result);
    }
    const Queue queue = queue_load_result.value.data;

    const CopwinContext context = {
        .k = k,
        .l = l,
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
