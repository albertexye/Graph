#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "check_i_graphs.h"
#include "cli.h"
#include "config.h"
#include "copwin.h"
#include "generator.h"
#include "graph.h"
#include "image.h"
#include "matrix.h"
#include "result.h"

/**
 * @brief Command to compile an adjacency list from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status compile_adj(Arena* const perm_arena, Arena* const temp_arena,
                          const CommandArgument* const args)
{
    (void)args;
    const auto result = Graph_compile(perm_arena, temp_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Graph graph = result.value.data;
    const Status status = Graph_dump(&graph, stdout);
    return status;
}

/**
 * @brief Command to compile an image to an adjacency list.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (n).
 * @return The status of the command.
 */
static Status compile_img(Arena* const perm_arena, Arena* const temp_arena,
                          const CommandArgument* const args)
{
    const gsize_t n = args[0].integer;
    const auto result = Image_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Image image = result.value.data;
    const Matrix matrix = Image_toMatrix(perm_arena, &image, n);
    const Graph graph = Matrix_toGraph(&matrix, perm_arena, temp_arena);
    const Status status = Graph_dump(&graph, stdout);
    return status;
}

/**
 * @brief Command to compile a matrix from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status compile_mat(Arena* const perm_arena, Arena* const temp_arena,
                          const CommandArgument* const args)
{
    (void)args;
    const auto result = Matrix_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Matrix matrix = result.value.data;
    const Graph graph = Matrix_toGraph(&matrix, perm_arena, temp_arena);
    const Status status = Graph_dump(&graph, stdout);
    return status;
}

/**
 * @brief Command to decompile a binary graph to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status decompile(Arena* const perm_arena, Arena* const temp_arena,
                        const CommandArgument* const args)
{
    (void)temp_arena;
    (void)args;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Graph graph = result.value.data;
    const auto status = Graph_decompile(&graph, stdout);
    return status;
}

/**
 * @brief Command to invert a graph from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status invert(Arena* const perm_arena, Arena* const temp_arena,
                     const CommandArgument* const args)
{
    (void)args;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Graph graph = result.value.data;
    const Graph inverted = Graph_invert(&graph, perm_arena, temp_arena);
    const auto status = Graph_dump(&inverted, stdout);
    return status;
}

/**
 * @brief Command to print information about a graph from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status info(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    (void)temp_arena;
    (void)args;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Graph graph = result.value.data;
    const GraphInfo info = Graph_getInfo(&graph);
    printf("Vertex Count: %" PRIuMAX "\nArc Count: %" PRIuMAX
           "\nDensity: %f\nAverage Degree: %f\nReflexive: %d\nRAM Usage: %zu "
           "bytes\nDisk "
           "Usage: %zu bytes\n",
           (uintmax_t)info.vertex_count, (uintmax_t)info.arc_count,
           info.density, info.average_degree, info.reflexive, info.ram_usage,
           info.disk_usage);
    return STATUS_OK;
}

/**
 * @brief Command to check if a graph from stdin is k-cop-win against l robbers.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (k, l).
 * @return The status of the command.
 */
static Status copwin(Arena* const perm_arena, Arena* const temp_arena,
                     const CommandArgument* const args)
{
    const gsize_t k = args[0].integer;
    const gsize_t l = args[1].integer;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    Graph graph = result.value.data;
    CopwinContext context = CopwinContext_new(temp_arena, k, l, &graph);
    const bool is_copwin = Graph_isCopwin(&context);
    printf("The graph is %d-cop-win against %d robbers: %d\n", k, l, is_copwin);
    return STATUS_OK;
}

/**
 * @brief Command to resume a cop-win check from a context on stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status copwin_resume(Arena* const perm_arena, Arena* const temp_arena,
                            const CommandArgument* const args)
{
    (void)temp_arena;
    (void)args;
    const auto result = CopwinContext_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    CopwinContext context = result.value.data;
    const bool is_copwin = Graph_isCopwin(&context);
    printf("The graph is %d-cop-win against %d robbers: %d\n", context.k,
           context.l, is_copwin);
    return STATUS_OK;
}

/**
 * @brief Command to generate an i-graph and print it to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (n, k, l).
 * @return The status of the command.
 */
static Status i_graph(Arena* const perm_arena, Arena* const temp_arena,
                      const CommandArgument* const args)
{
    const gsize_t n = args[0].integer;
    const gsize_t k = args[1].integer;
    const gsize_t l = args[2].integer;
    const Graph graph = generate_i_graph(perm_arena, temp_arena, n, k, l);
    const Status status = Graph_dump(&graph, stdout);
    return status;
}

/**
 * @brief Command to run i-graph tests.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (n_min, n_max).
 * @return The status of the command.
 */
static Status i_test(Arena* const perm_arena, Arena* const temp_arena,
                     const CommandArgument* const args)
{
    check_i_graphs_run(perm_arena, temp_arena, args[0].integer,
                       args[1].integer);
    return STATUS_OK;
}

/**
 * @brief Command to print arcs of a graph from stdin to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status print_arcs(Arena* const perm_arena, Arena* const temp_arena,
                         const CommandArgument* const args)
{
    (void)args;
    (void)temp_arena;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    Graph graph = result.value.data;
    for (gsize_t i = 0; i < graph.vertex_count; ++i)
    {
        for (gsize_t j = 0; j < graph.vertices[i].size; ++j)
        {
            const gsize_t neighbor = graph.vertices[i].data[j];
            if (neighbor != i)
            {
                printf("%u %u\n", i, neighbor);
            }
        }
    }
    return STATUS_OK;
}

/**
 * @brief Command to find the girth of a graph from stdin and prints the result
 * to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return The status of the command.
 */
static Status girth(Arena* const perm_arena, Arena* const temp_arena,
                    const CommandArgument* const args)
{
    (void)args;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        return RESULT_TO_STATUS(result);
    }
    const Graph graph = result.value.data;
    const gsize_t girth = Graph_girth(&graph, temp_arena);
    printf("Girth: %u\n", girth);
    return STATUS_OK;
}

static constexpr Command COMMANDS[] = {
    COMMAND(compile_adj, "Compiles a text adjacency list."),
    COMMAND(compile_img, "Compiles an image adjacency list.",
            COMMAND_ARG(INTEGER, "n", "The number of vertices.")),
    COMMAND(compile_mat, "Compiles a text matrix."),
    COMMAND(decompile, "Decompiles a binary graph to a text adjacency list."),
    COMMAND(invert, "Inverts a graph."),
    COMMAND(info, "Prints information of a graph."),
    COMMAND(girth, "Finds the girth of a graph."),
    COMMAND(copwin, "Determines if a graph is copwin.",
            COMMAND_ARG(INTEGER, "k", "The cop number."),
            COMMAND_ARG(INTEGER, "l", "The robber number.")),
    COMMAND(copwin_resume, "Resumes a copwin calculation."),
    COMMAND(i_graph, "Generates an I-graph.",
            COMMAND_ARG(INTEGER, "n", "The number of vertices."),
            COMMAND_ARG(INTEGER, "k", "The twist number of the outer cycle."),
            COMMAND_ARG(INTEGER, "l", "The twist number of the inner cycle.")),
    COMMAND(i_test, "Tests the cop number of unique proper I-graphs.",
            COMMAND_ARG(INTEGER, "n_min", "The n to start from."),
            COMMAND_ARG(INTEGER, "n_max", "The n to end at. Inclusive.")),
    COMMAND(print_arcs, "Prints the arcs of a graph."),
};

int main(const int argc, const char* const argv[])
{
    Arena perm_arena = Arena_new(PERM_ARENA_SIZE);
    Arena temp_arena = Arena_new(TEMP_ARENA_SIZE);

    constexpr size_t COMMAND_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);
    const int exit_code =
        Cli_main(&perm_arena, &temp_arena, argc, argv, COMMANDS, COMMAND_COUNT);

    Arena_free(&perm_arena);
    Arena_free(&temp_arena);

    return exit_code;
}
