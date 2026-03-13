#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "bitmap.h"
#include "copwin.h"

typedef struct Queue
{
    ssize_t* data;
    size_t size;
    size_t cap;
} Queue;

static Queue Queue_new(Arena* const arena)
{
    const size_t cap = (arena->size - arena->used) / sizeof(ssize_t);
    // Allocate as much as we can.
    return (Queue){
        .data = ARENA_ALLOC_ALL(arena, ssize_t),
        .size = 0,
        .cap = cap,
    };
}

static void Queue_push(Queue* const queue, const ssize_t flat_index)
{
    // Most of the time, there's enough memory.
    if (__builtin_expect(queue->size == queue->cap, false))
    {
        fprintf(stderr, "Queue Out of Memory\n");
        exit(EXIT_FAILURE);
    }
    queue->data[queue->size++] = flat_index;
}

static ssize_t Queue_pop(Queue* const queue)
{
    assert(queue->size > 0);
    return queue->data[--queue->size];
}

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

static ssize_t* Graph_generateIndexVector(Arena* const arena,
                                          const gsize_t dimension,
                                          const gsize_t n)
{
    // O(k + l)
    ssize_t* const index_vector = ARENA_ALLOC(arena, ssize_t, dimension);
    ssize_t power = 1;
    for (size_t i = 0; i < dimension; ++i)
    {
        index_vector[i] = power;
        power *= (ssize_t)n;
    }
    return index_vector;
}

static void Graph_decodeIndex(const gsize_t dimension, const gsize_t n,
                              ssize_t flat_index, gsize_t* const config)
{
    // O(k + l)
    for (size_t i = 0; i < dimension; ++i)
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

static bool Graph_incConfig(const gsize_t dimension, const gsize_t base,
                            gsize_t* const config)
{
    for (size_t i = 0; i < dimension; ++i)
    {
        ++config[i];
        // Carrying is very uncommon in general.
        if (__builtin_expect(config[i] < base, true))
        {
            return false;
        }
        config[i] = 0;
    }
    return true;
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

static void Graph_initRobberState(const Graph* const graph, const gsize_t k,
                                  const gsize_t l, gsize_t* const i,
                                  BitMap* const cop_state,
                                  esize_t* const robber_state,
                                  Queue* const queue)
{
    // O(n^(k + l) * (k + l))
    const gsize_t dimension = k + l;
    const gsize_t n = graph->vertex_count;
    ssize_t flat_index = 0;
    do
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
        ++flat_index;
    } while (!Graph_incConfig(dimension, n, i));
}

static void Graph_initCopState(const Graph* const inverted, const gsize_t k,
                               const gsize_t l,
                               const ssize_t* const index_vector,
                               esize_t* const robber_state, Queue* const queue,
                               gsize_t* const robber_counter, gsize_t* const i,
                               gsize_t* const j)
{
    // O(n^k * k^l * (k + l + max_degree^l * l))
    const gsize_t n = inverted->vertex_count;
    const gsize_t dimension = k + l;
    // The queue contains all capture configs at this point,
    // so we don't need to check again.
    const size_t old_queue_size = queue->size;
    for (size_t a = 0; a < old_queue_size; ++a)
    {
        Graph_decodeIndex(dimension, n, queue->data[a], i);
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

static void Graph_step(const Graph* const inverted, const gsize_t k,
                       const gsize_t l, const ssize_t c_states,
                       const ssize_t* const index_vector,
                       BitMap* const cop_state, esize_t* const robber_state,
                       Queue* const queue, gsize_t* const i, gsize_t* const j,
                       gsize_t* const cop_counter,
                       gsize_t* const robber_counter)
{
    const gsize_t n = inverted->vertex_count;
    const gsize_t dimension = k + l;
    const ssize_t curr_flat = Queue_pop(queue);
    Graph_decodeIndex(dimension, n, curr_flat, i);

    const ssize_t c_curr_flat = curr_flat % c_states;
    const ssize_t r_curr_flat = curr_flat - c_curr_flat;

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
            // Skip copwin robber configs.
            if (robber_state[r_state_index] == 0)
            {
                continue;
            }
            --robber_state[r_state_index];
            // robber_state is rarely 0.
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

bool Graph_isCopwin(const Graph* const graph, Arena* const perm_arena,
                    Arena* const temp_arena, const gsize_t k, const gsize_t l)
{
    // Space complexity: O(n^(k + l))

    // We assume that 0 < l <= k.
    assert(l > 0 && k >= l);

    // Invert the original graph to trace configs backwards.
    // Memory: (n + m) * sizeof(gsize_t)
    const Graph inverted = Graph_invert(graph, perm_arena, temp_arena);
    // Save a tiny bit memory used during graph inversion.
    Arena_clear(temp_arena);

    const gsize_t n = graph->vertex_count;
    const gsize_t dimension = k + l;
    const ssize_t c_states = Graph_power(n, k);
    const ssize_t r_states = Graph_power(n, l);
    const ssize_t state_size = c_states * r_states;

    // Index vector generation.
    // Memory: (k + l) * sizeof(size_t)
    const ssize_t* const index_vector =
        Graph_generateIndexVector(temp_arena, dimension, n);
    // Whether each cop config is copwin.
    // Memory: n^(k + l) / 8
    BitMap cop_state = BitMap_new(temp_arena, state_size);
    // The number of additional neighboring copwin cop configs needed for each
    // robber config to be copwin.
    // Memory: n^(k + l) * sizeof(esize_t)
    esize_t* const robber_state = ARENA_ALLOC(temp_arena, esize_t, state_size);

    // Memory: (k + l) * sizeof(gsize_t)
    gsize_t* const i = ARENA_ALLOC(temp_arena, gsize_t, dimension);
    // Memory: (k + l) * sizeof(gsize_t)
    gsize_t* const j = ARENA_ALLOC(temp_arena, gsize_t, dimension);
    // Memory: k * sizeof(gsize_t)
    gsize_t* const cop_counter = ARENA_ALLOC(temp_arena, gsize_t, k);
    // Memory: l * sizeof(gsize_t)
    gsize_t* const robber_counter = ARENA_ALLOC(temp_arena, gsize_t, l);

    // Newly discovered copwin robber configs to process later.
    // Worst case memory: n^(k + l) * sizeof(ssize_t)
    // The queue is at the top of the arena allocator and uses all the remaining
    // space. This avoids dynamic growth while making sure we can go as far as
    // the memory allows us to.
    // No space will be left on the arena allocator after this.
    Queue queue = Queue_new(temp_arena);

    // Initialize the state space.
    Graph_initRobberState(graph, k, l, i, &cop_state, robber_state, &queue);
    // i is 0 at this point due to overflow.
    Graph_initCopState(&inverted, k, l, index_vector, robber_state, &queue,
                       robber_counter, i, j);

    // Mark vertices backwards.
    // Most of the time, the queue is not empty.
    while (__builtin_expect(queue.size > 0, true))
    {
        Graph_step(&inverted, k, l, c_states, index_vector, &cop_state,
                   robber_state, &queue, i, j, cop_counter, robber_counter);
    }

    // Check if the cops have a winning strategy from ANY starting config.
    for (size_t c_flat = 0; c_flat < c_states; ++c_flat)
    {
        bool cop_wins_all = true;
        for (size_t r_flat = 0; r_flat < r_states; ++r_flat)
        {
            // Because C's index_vector starts at 1 and R's starts at n^k,
            // the flat index is simply C_flat + R_flat * (n^k).
            const ssize_t flat_index = c_flat + r_flat * c_states;

            if (!BitMap_get(&cop_state, flat_index))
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
