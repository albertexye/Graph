#include <assert.h>
#include <string.h>

#include "arena.h"
#include "bitmap.h"
#include "copwin.h"

typedef struct Queue
{
    gsize_t* data;
    size_t size;
} Queue;

static Queue Queue_new(Arena* const arena, const size_t size)
{
    return (Queue){
        .data = ARENA_ALLOC(arena, gsize_t, size),
        .size = 0,
    };
}

static void Queue_push(Queue* const queue, const gsize_t dimension,
                       const gsize_t* const config)
{
    memcpy(queue->data + dimension * queue->size, config,
           sizeof(config[0]) * dimension);
    ++queue->size;
}

static void Queue_pop(Queue* const queue, const gsize_t dimension,
                      gsize_t* const config)
{
    --queue->size;
    memcpy(config, queue->data + dimension * queue->size,
           sizeof(config[0]) * dimension);
}

static bool Graph_isCaptured(const gsize_t k, const gsize_t l,
                             const gsize_t* const config)
{
    // Time complexity for a single call: O(kl)
    // Time complexity overall: ???
    // Space complexity: O(1)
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

static size_t* Graph_generateIndexVector(Arena* const arena,
                                         const gsize_t dimension,
                                         const gsize_t n)
{
    // Time complexity: O(dimension)
    // Space complexity: O(dimension)
    size_t* const index_vector = ARENA_ALLOC(arena, size_t, dimension);
    size_t power = 1;
    for (size_t i = 0; i < dimension; ++i)
    {
        index_vector[i] = power;
        power *= (size_t)n;
    }
    return index_vector;
}

static size_t Graph_index(const gsize_t dimension,
                          const size_t* const index_vector,
                          const gsize_t* const index)
{
    // Time complexity: O(dimension)
    // Space complexity: O(1)
    size_t flat_index = 0;
    for (size_t i = 0; i < dimension; ++i)
    {
        flat_index += index_vector[i] * index[i];
    }
    return flat_index;
}

static size_t Graph_power(size_t n, size_t p)
{
    // Time complexity: O(log p)
    // Space complexity: O(1)
    size_t ret = 1;
    while (p > 0)
    {
        if (p & 1)
        {
            ret *= n;
        }
        n *= n;
        p >>= 1;
    }
    return ret;
}

static bool Graph_incConfig(const gsize_t dimension, const size_t base,
                            gsize_t* const config)
{
    // Time complexity for a single call: O(dimension)
    // Time complexity overall: O(1)
    // We should count this as O(1) in our case because we generate all
    // combinations.
    // Space complexity: O(1)
    for (size_t i = 0; i < dimension; ++i)
    {
        ++config[i];
        if (config[i] < base)
        {
            return false;
        }
        config[i] = 0;
    }
    return true;
}

static void Graph_initNeighborConfig(const Graph* const inverted,
                                     const gsize_t len,
                                     const gsize_t* const config,
                                     gsize_t* const neighbor,
                                     gsize_t* const counter)
{
    // Time complexity: O(len)
    // Space complexity: O(1)
    memset(counter, 0, len * sizeof(counter[0]));
    for (size_t i = 0; i < len; ++i)
    {
        const gsize_t neighbor_index = config[i];
        neighbor[i] = inverted->vertices[neighbor_index].data[0];
    }
}

static bool Graph_incNeighborConfig(const Graph* const inverted,
                                    const gsize_t len,
                                    const gsize_t* const config,
                                    gsize_t* const neighbor,
                                    gsize_t* const counter)
{
    // Time complexity for a single call: O(len)
    // Time complexity overall: O(1)
    // Space complexity: O(1)
    for (size_t i = 0; i < len; ++i)
    {
        const gsize_t neighbor_index = config[i];
        const gsize_t base = inverted->vertices[neighbor_index].size;
        ++counter[i];
        if (counter[i] < base)
        {
            neighbor[i] = inverted->vertices[neighbor_index].data[counter[i]];
            return false;
        }
        counter[i] = 0;
        neighbor[i] = inverted->vertices[neighbor_index].data[0];
    }
    return true;
}

static void Graph_initRobberState(const Graph* const graph, const gsize_t k,
                                  const gsize_t l, gsize_t* const i,
                                  BitMap* const cop_state,
                                  size_t* const robber_state,
                                  Queue* const queue)
{
    // Time complexity: O(n^{k + l} * k * l)
    // Space complexity: O(1)
    const gsize_t dimension = k + l;
    const gsize_t n = graph->vertex_count;
    size_t flat_index = 0;
    do
    {
        // Loop time complexity: O(n^{k + l})
        // Config increment time complexity: O(1)
        // Capture check time complexity: O(kl)
        if (Graph_isCaptured(k, l, i))
        {
            BitMap_set(cop_state,
                       flat_index); // This is here to improve performance. It
            // really should be in the cop_state
            // initialization code.
            robber_state[flat_index] = 0;
            Queue_push(queue, dimension, i);
        }
        else
        {
            size_t robber_possible_moves = 1;
            for (size_t j = k; j < dimension; ++j)
            {
                // Inner loop time complexity: O(l)
                robber_possible_moves *= graph->vertices[i[j]].size;
            }
            robber_state[flat_index] = robber_possible_moves;
        }
        ++flat_index;
    } while (!Graph_incConfig(dimension, n, i));
}

static size_t Graph_initCopState(const Graph* const inverted, const gsize_t k,
                                 const gsize_t l,
                                 const size_t* const index_vector,
                                 size_t* const robber_state, Queue* const queue,
                                 size_t capture_counter,
                                 gsize_t* const robber_counter,
                                 gsize_t* const i, gsize_t* const j)
{
    const gsize_t dimension = k + l;
    const size_t old_queue_size = queue->size;
    for (size_t a = 0; a < old_queue_size; ++a)
    {
        memcpy(i, queue->data + dimension * a, dimension * sizeof(i[0]));
        const size_t cop_flat_index = Graph_index(k, index_vector, i);
        Graph_initNeighborConfig(inverted, l, i + k, j, robber_counter);
        do
        {
            // j is the robber component of the neighbor of the robber
            // config.
            const size_t flat_index =
                cop_flat_index + Graph_index(l, index_vector + k, j);
            if (robber_state[flat_index] == 0)
            {
                continue;
            }
            --robber_state[flat_index];
            if (robber_state[flat_index] == 0)
            {
                ++capture_counter;
                memcpy(queue->data + queue->size * dimension, i,
                       k * sizeof(i[0]));
                memcpy(queue->data + queue->size * dimension + k, j,
                       l * sizeof(j[0]));
                ++queue->size;
            }
        } while (
            !Graph_incNeighborConfig(inverted, l, i + k, j, robber_counter));
    }
    return capture_counter;
}

static size_t Graph_step(const Graph* const inverted, const gsize_t k,
                         const gsize_t l, const size_t* const index_vector,
                         BitMap* const cop_state, size_t* const robber_state,
                         Queue* const queue, gsize_t* const i, gsize_t* const j,
                         gsize_t* const cop_counter,
                         gsize_t* const robber_counter, size_t capture_counter)
{
    const gsize_t dimension = k + l;
    Queue_pop(queue, dimension, i);
    // i is r_{xy} that is newly captured.
    // Iterate through adjacent cop moves.
    Graph_initNeighborConfig(inverted, k, i, j, cop_counter);
    do
    {
        // j contains the adjacent cop config.
        // Calculate the flat index of c_prev with r_curr.
        const size_t flat_index = Graph_index(k, index_vector, j) +
                                  Graph_index(l, index_vector + k, i + k);
        // Skip copwin cop configs.
        if (BitMap_get(cop_state, flat_index))
        {
            continue;
        }
        ++capture_counter;
        BitMap_set(cop_state, flat_index);
        Graph_initNeighborConfig(inverted, l, i + k, j + k, robber_counter);
        do
        {
            // j is the adjacent robber config.
            // Calculate the flat index of c_prev with r_prev.
            const size_t flat_index = Graph_index(dimension, index_vector, j);
            // Skip copwin robber configs.
            if (robber_state[flat_index] == 0)
            {
                continue;
            }
            --robber_state[flat_index];
            if (robber_state[flat_index] == 0)
            {
                ++capture_counter;
                Queue_push(queue, dimension, j);
            }
        } while (!Graph_incNeighborConfig(inverted, l, i + k, j + k,
                                          robber_counter));
    } while (!Graph_incNeighborConfig(inverted, k, i, j, cop_counter));
    return capture_counter;
}

bool Graph_isCopwin(const Graph* const graph, Arena* const perm_arena,
                    Arena* const temp_arena, const gsize_t k, const gsize_t l)
{
    assert(k > 0 && l > 0 && k >= l);

    // Graph inversion time complexity: O(n + m)
    // Space complexity: O(n + m)
    const Graph inverted = Graph_invert(graph, perm_arena, temp_arena);
    // Save a tiny bit memory used during graph inversion.
    Arena_clear(temp_arena);

    const gsize_t n = graph->vertex_count;
    const gsize_t dimension = k + l;
    const size_t state_size = Graph_power(n, dimension);

    // Index vector generation.
    // Time complexity: O(k + l)
    // Space complexity: O(k + l)
    const size_t* const index_vector =
        Graph_generateIndexVector(temp_arena, dimension, n);
    // Whether each cop config is copwin.
    // Space complexity: O(n^{k + l})
    BitMap cop_state = BitMap_new(temp_arena, state_size);
    // The number of additional neighboring copwin cop configs needed for each
    // robber config to be copwin.
    // Space complexity: O(n^{k + l})
    size_t* const robber_state = ARENA_ALLOC(temp_arena, size_t, state_size);
    // Newly discovered copwin robber configs to process later.
    Queue queue = Queue_new(temp_arena, state_size * dimension);

    gsize_t* const i = ARENA_ALLOC(temp_arena, gsize_t, dimension);
    gsize_t* const j = ARENA_ALLOC(temp_arena, gsize_t, dimension);
    gsize_t* const cop_counter = ARENA_ALLOC(temp_arena, gsize_t, k);
    gsize_t* const robber_counter = ARENA_ALLOC(temp_arena, gsize_t, l);

    Graph_initRobberState(graph, k, l, i, &cop_state, robber_state, &queue);
    size_t capture_counter = queue.size * 2;
    // i is 0 at this point due to overflow.
    capture_counter =
        Graph_initCopState(&inverted, k, l, index_vector, robber_state, &queue,
                           capture_counter, robber_counter, i, j);

    while (queue.size > 0)
    {
        capture_counter = Graph_step(&inverted, k, l, index_vector, &cop_state,
                                     robber_state, &queue, i, j, cop_counter,
                                     robber_counter, capture_counter);
    }

    const size_t c_states = Graph_power(n, k);
    const size_t r_states = Graph_power(n, l);

    for (size_t c_flat = 0; c_flat < c_states; ++c_flat)
    {
        bool cop_wins_all = true;
        for (size_t r_flat = 0; r_flat < r_states; ++r_flat)
        {
            // Because C's index_vector starts at 1 and R's starts at n^k,
            // the flat index is simply C_flat + R_flat * (n^k).
            const size_t flat_index = c_flat + r_flat * c_states;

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
