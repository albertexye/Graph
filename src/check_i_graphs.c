#include "check_i_graphs.h"
#include "config.h"
#include "copwin.h"
#include "generator.h"
#include "graph.h"

#include <stdio.h>
#include <stdlib.h>
#include <threads.h>

/**
 * @struct ITracker
 * @brief Tracks the progress of i-graph testing.
 */
typedef struct ITracker
{
    gsize_t n_max, n, k, l;
    mtx_t task_mutex, print_mutex;
} ITracker;

/**
 * @brief Calculates the greatest common divisor of two numbers.
 *
 * @param a The first number.
 * @param b The second number.
 * @return The GCD of a and b.
 */
static int gcd(gsize_t a, gsize_t b)
{
    while (b)
    {
        const gsize_t tmp = b;
        b = a % b;
        a = tmp;
    }
    return a;
}

/**
 * @brief Creates a new ITracker.
 *
 * @param n_min The minimum n.
 * @param n_max The maximum n.
 * @return The created ITracker.
 */
static ITracker ITracker_new(const gsize_t n_min, const gsize_t n_max)
{
    ITracker tracker = {
        .n_max = n_max,
        .n = n_min,
        .k = 1,
        .l = 1,
    };
    if (mtx_init(&tracker.task_mutex, mtx_plain) != thrd_success ||
        mtx_init(&tracker.print_mutex, mtx_plain) != thrd_success)
    {
        fprintf(stderr, "Failed to create mutex.\n");
        exit(EXIT_FAILURE);
    }
    return tracker;
}

/**
 * @brief Frees the ITracker.
 *
 * @param tracker The ITracker to free.
 */
static void ITracker_free(ITracker* const tracker)
{
    mtx_destroy(&tracker->task_mutex);
    mtx_destroy(&tracker->print_mutex);
}

/**
 * @brief Checks if a triplet (n, k, l) is isomorphic to a smaller triplet.
 *
 * Two i-graphs I(n, k, l) and I(n, k', l') are isomorphic if there exists
 * an a coprime to n such that k' = a*k % n and l' = a*l % n.
 *
 * @param n The n value.
 * @param k The k value.
 * @param l The l value.
 * @return Whether an isomorphic smaller triplet exists.
 */
static bool ITracker_isIsomorphic(const gsize_t n, const gsize_t k,
                                  const gsize_t l)
{
    for (gsize_t a = 2; a < n; ++a)
    {
        if (gcd(n, a) != 1)
        {
            continue;
        }
        gsize_t kp = (gsize_t)((a * k) % n);
        gsize_t lp = (gsize_t)((a * l) % n);

        // Standardize the triplet (kp, lp) so that kp >= lp
        if (kp < lp)
        {
            const gsize_t tmp = kp;
            kp = lp;
            lp = tmp;
        }

    cmp:
        // Standardize so that kp <= n/2
        if (kp > n / 2)
        {
            kp = (gsize_t)(n - kp);
        }

        // Standardize again after potentially changing kp
        if (kp < lp)
        {
            const gsize_t tmp = kp;
            kp = lp;
            lp = tmp;
            goto cmp;
        }

        if (kp < k || (kp == k && lp < l))
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Gets the next i-graph to test.
 *
 * @param tracker The tracker object.
 * @param n The output n.
 * @param k The output k.
 * @param l The output l.
 * @return Whether there is a next graph.
 */
bool ITracker_next(ITracker* const tracker, gsize_t* const n, gsize_t* const k,
                   gsize_t* const l)
{
    if (mtx_lock(&tracker->task_mutex) != thrd_success)
    {
        fprintf(stderr, "Failed to obtain mutex.\n");
        return false;
    }
    bool result = true;
start:
    if (tracker->l < tracker->k)
    {
        ++tracker->l;
        goto end;
    }
    tracker->l = 1;
    if (tracker->k < (tracker->n - 1) / 2)
    {
        ++tracker->k;
        goto end;
    }
    tracker->k = 1;
    if (tracker->n < tracker->n_max)
    {
        ++tracker->n;
        goto end;
    }
    tracker->n = 1;
    tracker->n_max = 1;
    result = false;
end:
    if (result)
    {
        if (gcd(tracker->n, tracker->k) == 1 ||
            gcd(tracker->n, tracker->l) == 1 ||
            gcd(gcd(tracker->n, tracker->k), tracker->l) != 1)
        {
            goto start;
        }
        if (ITracker_isIsomorphic(tracker->n, tracker->k, tracker->l))
        {
            goto start;
        }
    }
    *n = tracker->n;
    *k = tracker->k;
    *l = tracker->l;
    if (mtx_unlock(&tracker->task_mutex) != thrd_success)
    {
        fprintf(stderr, "Failed to release mutex.\n");
        return false;
    }
    return result;
}

/**
 * @brief Prints the result of an i-graph test.
 *
 * @param tracker The tracker object.
 * @param n The n value.
 * @param k The k value.
 * @param l The l value.
 * @param c The cop-number.
 */
void ITracker_print(ITracker* const tracker, const gsize_t n, const gsize_t k,
                    const gsize_t l, const gsize_t c)
{
    if (mtx_lock(&tracker->task_mutex) != thrd_success)
    {
        fprintf(stderr, "Failed to obtain mutex.\n");
        exit(EXIT_FAILURE);
    }
    if (c <= 4)
    {
        printf("%u \t%u \t%u \t%u\n", n, k, l, c);
    }
    else
    {
        printf("%u \t%u \t%u \t?\n", n, k, l);
    }
    if (mtx_unlock(&tracker->task_mutex) != thrd_success)
    {
        fprintf(stderr, "Failed to release mutex.\n");
        exit(EXIT_FAILURE);
    }
    fflush(stdout);
}

/**
 * @struct IContext
 * @brief Context for i-graph testing thread.
 */
typedef struct IContext
{
    ITracker* tracker;
    Arena perm_arena;
    Arena temp_arena;
} IContext;

/**
 * @brief The worker function for checking l-graphs.
 *
 * @param tracker The tracker object.
 * @param perm_arena The permanent arena for the thread.
 * @param temp_arena The temporary arena for the thread.
 */
void check_l_graphs(ITracker* const tracker, Arena* const perm_arena,
                    Arena* const temp_arena)
{
    gsize_t n, k, l;
    while (ITracker_next(tracker, &n, &k, &l))
    {
        Arena_clear(perm_arena);
        Arena_clear(temp_arena);
        const Graph graph = generate_i_graph(perm_arena, temp_arena, n, k, l);
        Arena_clear(temp_arena);
        gsize_t c = 2;
        for (; c <= 4; ++c)
        {
            CopwinContext c_context =
                CopwinContext_new(temp_arena, c, 1, &graph);
            const bool result = Graph_isCopwin(&c_context);
            Arena_clear(temp_arena);
            if (result)
            {
                break;
            }
        }
        Arena_clear(perm_arena);
        ITracker_print(tracker, n, k, l, c);
    }
}

/**
 * @brief The entry point for i-graph testing thread.
 *
 * @param data The IContext object.
 * @return EXIT_SUCCESS.
 */
int check_l_graphs_thread(void* const data)
{
    IContext* const context = data;
    check_l_graphs(context->tracker, &context->perm_arena,
                   &context->temp_arena);
    return EXIT_SUCCESS;
}

void check_i_graphs_run(Arena* const perm_arena, Arena* const temp_arena,
                        const gsize_t n_min, const gsize_t n_max)
{
    constexpr size_t THREADS = 1;
    printf("n \tk \tl \tc\n");
    ITracker tracker = ITracker_new(n_min, n_max);
    thrd_t threads[THREADS - 1];
    IContext contexts[3];
    for (size_t i = 0; i < THREADS - 1; ++i)
    {
        contexts[i] = (IContext){
            .tracker = &tracker,
            .perm_arena = Arena_new(PERM_ARENA_SIZE),
            .temp_arena = Arena_new(TEMP_ARENA_SIZE),
        };
        if (thrd_create(threads + i, check_l_graphs_thread, contexts + i) !=
            thrd_success)
        {
            fprintf(stderr, "Failed to create thread.\n");
            exit(EXIT_FAILURE);
        }
    }
    check_l_graphs(&tracker, perm_arena, temp_arena);
    for (size_t i = 0; i < THREADS - 1; ++i)
    {
        thrd_join(threads[i], nullptr);
        Arena_free(&contexts[i].perm_arena);
        Arena_free(&contexts[i].temp_arena);
    }
    ITracker_free(&tracker);
}
