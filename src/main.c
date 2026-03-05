#include <inttypes.h>
#include <stdio.h>

#include "arena.h"
#include "bench.h"
#include "cli.h"
#include "copwin.h"
#include "graph.h"
#include "random.h"
#include "result.h"

static bool compile(Arena* const perm_arena, Arena* const temp_arena,
                    const CommandArgument* const args)
{
    const char* const src_path = args[0].string;
    const char* const dst_path = args[1].string;
    const auto compile_result = Graph_compile(perm_arena, temp_arena, src_path);
    if (!compile_result.success)
    {
        RESULT_PRINT(compile_result);
        return false;
    }
    const Graph graph = compile_result.value.data;
    const auto save_status = Graph_save(&graph, dst_path);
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
    const char* const src_path = args[0].string;
    const char* const dst_path = args[1].string;
    const auto load_result = Graph_load(perm_arena, src_path);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const auto decompile_status = Graph_decompile(&graph, dst_path);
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
    const char* const src_path = args[0].string;
    const char* const dst_path = args[1].string;
    const auto load_result = Graph_load(perm_arena, src_path);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const Graph inverted = Graph_invert(&graph, perm_arena, temp_arena);
    const auto save_status = Graph_save(&inverted, dst_path);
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
    const char* const path = args[0].string;
    const auto load_result = Graph_load(perm_arena, path);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    const Graph graph = load_result.value.data;
    const GraphInfo info = Graph_getInfo(&graph);
    printf("File Name: %s\nVertex Count: %" PRIuMAX "\nArc Count: %" PRIuMAX
           "\nDensity: %f\nAverage Degree: %f\nRAM Usage: %zu bytes\nDisk "
           "Usage: %zu bytes\n",
           path, (uintmax_t)info.vertex_count, (uintmax_t)info.arc_count,
           info.density, info.average_degree, info.ram_usage, info.disk_usage);
    return true;
}

static bool random(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    const char* const path = args[0].string;
    const size_t n = args[1].size;
    const double degree = args[2].float_;
    const auto random_result =
        Graph_randomWithDegree(perm_arena, temp_arena, n, degree);
    if (!random_result.success)
    {
        RESULT_PRINT(random_result);
        return false;
    }
    const Graph graph = random_result.value.data;
    const auto save_status = Graph_save(&graph, path);
    if (!save_status.success)
    {
        STATUS_PRINT(save_status);
        return false;
    }
    printf("Successfully generated random graph.\n");
    return true;
}

static bool copwin(Arena* const perm_arena, Arena* const temp_arena,
                   const CommandArgument* const args)
{
    const char* const path = args[0].string;
    const gsize_t k = args[1].size;
    const gsize_t l = args[2].size;
    const auto load_result = Graph_load(perm_arena, path);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return false;
    }
    Graph graph = load_result.value.data;
    printf("Graph opened\n");
    BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, perm_arena, temp_arena, k,
          l);
    printf("The graph is cop-win: %d\nTime spent: %lu ns\n", is_copwin,
           time_ns);
    return true;
}

static bool bench(Arena* const perm_arena, Arena* const temp_arena,
                  const CommandArgument* const args)
{
    (void)args;
    constexpr gsize_t sizes[] = {256,  384,  512,  768,  1024, 1536,
                                 2048, 3072, 4096, 6144, 8192};
    constexpr double degree = 16.0;
    constexpr gsize_t k = 1;
    constexpr gsize_t l = 1;
    constexpr size_t trials = 8;
    // Warm up the RAM and CPU (I know it sounds crazy).
    // The OS will likely switch the process to a performance core and boost the
    // CPU frequency. The physical memory will also be assigned in the warm up
    // round.
    for (size_t j = 0; j < trials; ++j)
    {
        Graph graph;
        while (true)
        {
            const auto random_result = Graph_randomWithDegree(
                perm_arena, temp_arena, sizes[0], degree);
            if (random_result.success)
            {
                graph = random_result.value.data;
                break;
            }
        }
        BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, perm_arena,
              temp_arena, k, l);
        (void)time_ns;
        (void)is_copwin;
        Arena_clear(perm_arena);
        Arena_clear(temp_arena);
    }
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i)
    {
        const size_t n = sizes[i];
        uint64_t time_average = 0;
        for (size_t j = 0; j < trials; ++j)
        {
            Graph graph;
            while (true)
            {
                const auto random_result =
                    Graph_randomWithDegree(perm_arena, temp_arena, n, degree);
                if (random_result.success)
                {
                    graph = random_result.value.data;
                    break;
                }
            }
            BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, perm_arena,
                  temp_arena, k, l);
            (void)is_copwin;
            time_average += time_ns / 8;
            Arena_clear(perm_arena);
            Arena_clear(temp_arena);
        }
        const uint64_t time_us = time_average / 1000;
        printf("n = %zu, t = %.3f ms\n", n, (double)time_us / 1000);
    }
    return true;
}

static constexpr Command COMMANDS[] = {
    COMMAND(compile, "Compiles a text graph.", COMMAND_ARG(STRING, "src_path"),
            COMMAND_ARG(STRING, "dst_path")),
    COMMAND(decompile, "Decompiles a binary graph.",
            COMMAND_ARG(STRING, "src_path"), COMMAND_ARG(STRING, "dst_path")),
    COMMAND(invert, "Inverts a graph.", COMMAND_ARG(STRING, "src_path"),
            COMMAND_ARG(STRING, "dst_path")),
    COMMAND(copwin, "Determines if a graph is copwin.",
            COMMAND_ARG(STRING, "graph_path"), COMMAND_ARG(SIZE, "k"),
            COMMAND_ARG(SIZE, "l")),
    COMMAND(info, "Prints information of a graph.",
            COMMAND_ARG(STRING, "graph_path")),
    COMMAND(random, "Generates a random graph with a specific degree.",
            COMMAND_ARG(STRING, "dst_path"), COMMAND_ARG(SIZE, "vertex_count"),
            COMMAND_ARG(FLOAT, "degree")),
    COMMAND(bench, "Benchmarks the copwin algorithm."),
};

int main(const int argc, const char* const argv[])
{
    Arena perm_arena = Arena_new((size_t)512 * 1024 * 1024);
    Arena temp_arena = Arena_new((size_t)8 * 1024 * 1024 * 1024);
    printf("RNG Seed: %u\n", Random_seedWithTime());

    constexpr size_t COMMAND_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);
    const int exit_code =
        Cli_main(&perm_arena, &temp_arena, argc, argv, COMMANDS, COMMAND_COUNT);

    printf("\nMemory Usage:\n");
    printf("\tPermanent: %zu/%zu bytes\n", perm_arena.used, perm_arena.size);
    printf("\tTemporary: %zu/%zu bytes\n", temp_arena.used, temp_arena.size);
    printf("\tTotal: %zu/%zu bytes\n", perm_arena.used + temp_arena.used,
           perm_arena.size + temp_arena.size);

    Arena_free(&perm_arena);
    Arena_free(&temp_arena);

    return exit_code;
}
