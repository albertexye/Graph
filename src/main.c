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
 * @return Whether the command was successful.
 */
static bool compile_adj(Arena* const perm_arena, Arena* const temp_arena,
                        const CommandArgument* const args)
{
    (void)args;
    const auto result = Graph_compile(perm_arena, temp_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
    }
    const Graph graph = result.value.data;
    const Status status = Graph_dump(&graph, stdout);
    if (!status.success)
    {
        STATUS_PRINT(status);
        return false;
    }
    return true;
}

/**
 * @brief Command to compile an image to an adjacency list.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (n).
 * @return Whether the command was successful.
 */
static bool compile_img(Arena* const perm_arena, Arena* const temp_arena,
                        const CommandArgument* const args)
{
    const gsize_t n = args[0].size;
    const auto result = Image_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
    }
    const Image image = result.value.data;
    const Matrix matrix = Image_toMatrix(perm_arena, &image, n);
    const Graph graph = Matrix_toGraph(&matrix, perm_arena, temp_arena);
    const Status status = Graph_dump(&graph, stdout);
    if (!status.success)
    {
        STATUS_PRINT(status);
        return false;
    }
    return true;
}

/**
 * @brief Command to compile a matrix from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return Whether the command was successful.
 */
static bool compile_mat(Arena* const perm_arena, Arena* const temp_arena,
                        const CommandArgument* const args)
{
    (void)args;
    const auto result = Matrix_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
    }
    const Matrix matrix = result.value.data;
    const Graph graph = Matrix_toGraph(&matrix, perm_arena, temp_arena);
    const Status status = Graph_dump(&graph, stdout);
    if (!status.success)
    {
        STATUS_PRINT(status);
        return false;
    }
    return true;
}

/**
 * @brief Command to decompile a binary graph to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return Whether the command was successful.
 */
static bool decompile(Arena* const perm_arena, Arena* const temp_arena,
                      const CommandArgument* const args)
{
    (void)temp_arena;
    (void)args;
    const auto load_result = Graph_load(perm_arena, stdin);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const auto decompile_status = Graph_decompile(&graph, stdout);
    if (!decompile_status.success)
    {
        STATUS_PRINT(decompile_status);
        return false;
    }
    return true;
}

/**
 * @brief Command to invert a graph from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return Whether the command was successful.
 */
static bool invert(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    (void)args;
    const auto load_result = Graph_load(perm_arena, stdin);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const Graph inverted = Graph_invert(&graph, perm_arena, temp_arena);
    const auto save_status = Graph_dump(&inverted, stdout);
    if (!save_status.success)
    {
        STATUS_PRINT(save_status);
        return false;
    }
    return true;
}

/**
 * @brief Command to print information about a graph from stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return Whether the command was successful.
 */
static bool info(Arena* const perm_arena, Arena* const temp_arena,
                 const CommandArgument* const args)
{
    (void)temp_arena;
    (void)args;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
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
    return true;
}

/**
 * @brief Command to check if a graph from stdin is k-cop-win against l robbers.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (k, l).
 * @return Whether the command was successful.
 */
static bool copwin(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    const gsize_t k = args[0].size;
    const gsize_t l = args[1].size;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
    }
    Graph graph = result.value.data;
    CopwinContext context = CopwinContext_new(temp_arena, k, l, &graph);
    const bool is_copwin = Graph_isCopwin(&context);
    printf("The graph is %d-cop-win against %d robbers: %d\n", k, l, is_copwin);
    return true;
}

/**
 * @brief Command to resume a cop-win check from a context on stdin.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return Whether the command was successful.
 */
static bool copwin_resume(Arena* const perm_arena, Arena* const temp_arena,
                          const CommandArgument* const args)
{
    (void)temp_arena;
    (void)args;
    const auto result = CopwinContext_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
    }
    CopwinContext context = result.value.data;
    const bool is_copwin = Graph_isCopwin(&context);
    printf("The graph is %d-cop-win against %d robbers: %d\n", context.k,
           context.l, is_copwin);
    return true;
}

/**
 * @brief Command to generate an i-graph and print it to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (n, k, l).
 * @return Whether the command was successful.
 */
static bool i_graph(Arena* const perm_arena, Arena* const temp_arena,
                    const CommandArgument* const args)
{
    const gsize_t n = args[0].size;
    const gsize_t k = args[1].size;
    const gsize_t l = args[2].size;
    const Graph graph = generate_i_graph(perm_arena, temp_arena, n, k, l);
    const Status status = Graph_dump(&graph, stdout);
    if (!status.success)
    {
        STATUS_PRINT(status);
        return false;
    }
    printf("Successfully generated l-graph.\n");
    return true;
}

/**
 * @brief Command to run i-graph tests.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments (n_min, n_max).
 * @return Whether the command was successful.
 */
static bool i_test(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    check_i_graphs_run(perm_arena, temp_arena, args[0].size, args[1].size);
    return true;
}

/**
 * @brief Command to print arcs of a graph from stdin to stdout.
 *
 * @param perm_arena The permanent arena.
 * @param temp_arena The temporary arena.
 * @param args The command arguments.
 * @return Whether the command was successful.
 */
static bool print_arcs(Arena* const perm_arena, Arena* const temp_arena,
                       const CommandArgument* const args)
{
    (void)args;
    (void)temp_arena;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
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
    return true;
}

static bool girth(Arena* const perm_arena, Arena* const temp_arena,
                  const CommandArgument* const args)
{
    (void)args;
    const auto result = Graph_load(perm_arena, stdin);
    if (!result.success)
    {
        RESULT_PRINT(result);
        return false;
    }
    const Graph graph = result.value.data;
    const gsize_t girth = Graph_girth(&graph, temp_arena);
    printf("Girth: %u\n", girth);
    return true;
}

static constexpr Command COMMANDS[] = {
    COMMAND(compile_adj, "Compiles a text adjacency list."),
    COMMAND(compile_img, "Compiles an image adjacency list.",
            COMMAND_ARG(SIZE, "n")),
    COMMAND(compile_mat, "Compiles a text matrix."),
    COMMAND(decompile, "Decompiles a binary graph to a text adjacency list."),
    COMMAND(invert, "Inverts a graph."),
    COMMAND(info, "Prints information of a graph."),
    COMMAND(girth, "Finds the girth of a graph."),
    COMMAND(copwin, "Determines if a graph is copwin.", COMMAND_ARG(SIZE, "k"),
            COMMAND_ARG(SIZE, "l")),
    COMMAND(copwin_resume, "Resumes a copwin calculation."),
    COMMAND(i_graph, "Generates an I-graph.", COMMAND_ARG(SIZE, "n"),
            COMMAND_ARG(SIZE, "k"), COMMAND_ARG(SIZE, "l")),
    COMMAND(i_test, "Tests", COMMAND_ARG(SIZE, "n_min"),
            COMMAND_ARG(SIZE, "n_max")),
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
