#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "bench.h"
#include "cli.h"
#include "copwin.h"
#include "graph.h"
#include "image.h"
#include "matrix.h"
#include "result.h"

static bool compile(Arena* const perm_arena, Arena* const temp_arena,
                    const CommandArgument* const args)
{
    FILE* const src_file = args[0].file;
    FILE* const dst_file = args[1].file;
    const char* const mode = args[2].string;
    Graph graph;
    if (strcmp(mode, "adj") == 0)
    {
        const auto compile_result =
            Graph_compile(perm_arena, temp_arena, src_file);
        if (!compile_result.success)
        {
            RESULT_PRINT(compile_result);
            return false;
        }
        graph = compile_result.value.data;
    }
    else if (strcmp(mode, "img") == 0)
    {
        gsize_t n;
        printf("Vertex Count: ");
        scanf("%" GSIZE_SCN "\n", &n);
        const auto open_result = Image_load(perm_arena, src_file);
        if (!open_result.success)
        {
            RESULT_PRINT(open_result);
            return false;
        }
        const Image image = open_result.value.data;
        const auto matrix = Image_toMatrix(perm_arena, &image, n);
        graph = Matrix_toGraph(&matrix, perm_arena, temp_arena);
    }
    else if (strcmp(mode, "mat") == 0)
    {
        const auto open_result = Matrix_load(perm_arena, src_file);
        if (!open_result.success)
        {
            RESULT_PRINT(open_result);
            return false;
        }
        const Matrix matrix = open_result.value.data;
        graph = Matrix_toGraph(&matrix, perm_arena, temp_arena);
    }
    const auto save_status = Graph_dump(&graph, dst_file);
    if (!save_status.success)
    {
        STATUS_PRINT(save_status);
        return false;
    }
    printf("Successfully compiled graph.\n");
    return true;
}

static bool decompile(Arena* const perm_arena, Arena* const temp_arena,
                      const CommandArgument* const args)
{
    (void)temp_arena;
    FILE* const src_file = args[0].file;
    FILE* const dst_file = args[1].file;
    const auto load_result = Graph_load(perm_arena, src_file);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const auto decompile_status = Graph_decompile(&graph, dst_file);
    if (!decompile_status.success)
    {
        STATUS_PRINT(decompile_status);
        return false;
    }
    printf("Successfully decompiled graph.\n");
    return true;
}

static bool invert(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    FILE* const src_file = args[0].file;
    FILE* const dst_file = args[1].file;
    const auto load_result = Graph_load(perm_arena, src_file);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const Graph inverted = Graph_invert(&graph, perm_arena, temp_arena);
    const auto save_status = Graph_dump(&inverted, dst_file);
    if (!save_status.success)
    {
        STATUS_PRINT(save_status);
        return false;
    }
    printf("Successfully inverted graph.\n");
    return true;
}

static bool info(Arena* const perm_arena, Arena* const temp_arena,
                 const CommandArgument* const args)
{
    (void)temp_arena;
    FILE* const file = args[0].file;
    const auto load_result = Graph_load(perm_arena, file);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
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

static bool copwin(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    FILE* const file = args[0].file;
    const auto load_result = Graph_load(perm_arena, file);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    Graph graph = load_result.value.data;
    printf("Graph opened\n");
    CopwinContext context = CopwinContext_new(perm_arena, temp_arena, &graph);
    BENCH(time_ns, is_copwin, Graph_isCopwin, &context);
    printf(
        "The graph is %d-cop-win against %d robbers: %d\nTime spent: %lu ns\n",
        K, L, is_copwin, time_ns);
    return true;
}

static bool copwin_resume(Arena* const perm_arena, Arena* const temp_arena,
                          const CommandArgument* const args)
{
    (void)temp_arena;
    FILE* const file = args[0].file;
    const auto load_result = CopwinContext_load(perm_arena, file);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    CopwinContext context = load_result.value.data;
    BENCH(time_ns, is_copwin, Graph_isCopwin, &context);
    printf(
        "The graph is %d-cop-win against %d robbers: %d\nTime spent: %lu ns\n",
        K, L, is_copwin, time_ns);
    return true;
}

static constexpr Command COMMANDS[] = {
    COMMAND(compile, "Compiles a text graph.",
            COMMAND_ARG(FILE_READ, "src_path"),
            COMMAND_ARG(FILE_WRITE, "dst_path"),
            COMMAND_ARG(STRING, "mode 'adj'/'img'/'mat'")),
    COMMAND(decompile, "Decompiles a binary graph.",
            COMMAND_ARG(FILE_READ, "src_path"),
            COMMAND_ARG(FILE_WRITE, "dst_path")),
    COMMAND(invert, "Inverts a graph.", COMMAND_ARG(FILE_READ, "src_path"),
            COMMAND_ARG(FILE_WRITE, "dst_path")),
    COMMAND(copwin, "Determines if a graph is copwin.",
            COMMAND_ARG(FILE_READ, "graph_path")),
    COMMAND(copwin_resume, "Resumes a copwin calculation.",
            COMMAND_ARG(FILE_READ, "context_path")),
    COMMAND(info, "Prints information of a graph.",
            COMMAND_ARG(FILE_READ, "graph_path")),
};

int main(const int argc, const char* const argv[])
{
    Arena perm_arena = Arena_new((size_t)12 * 1024 * 1024 * 1024);
    Arena temp_arena = Arena_new((size_t)512 * 1024 * 1024);

    constexpr size_t COMMAND_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);
    const int exit_code =
        Cli_main(&perm_arena, &temp_arena, argc, argv, COMMANDS, COMMAND_COUNT);

    Arena_free(&perm_arena);
    Arena_free(&temp_arena);

    return exit_code;
}
