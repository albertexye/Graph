#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "bench.h"
#include "cli.h"
#include "graph.h"
#include "result.h"

static int compile(Arena* const perm_arena, Arena* const temp_arena,
                   const int argc, const char* const* argv)
{
    (void)perm_arena;
    if (argc != 4)
    {
        fprintf(
            stderr,
            "Incorrect number of arguments.\ncompile [src_path] [dst_path]\n");
        return EXIT_FAILURE;
    }
    const auto compile_status = Graph_compile(temp_arena, argv[3], argv[2]);
    if (!compile_status.success)
    {
        STATUS_PRINT(compile_status);
        return EXIT_FAILURE;
    }
    printf("Successfully compiled graph.\n");
    return EXIT_SUCCESS;
}

static int decompile(Arena* const perm_arena, Arena* const temp_arena,
                     const int argc, const char* const* argv)
{
    (void)perm_arena;
    if (argc != 4)
    {
        fprintf(stderr, "Incorrect number of arguments.\ndecompile [src_path] "
                        "[dst_path]\n");
        return EXIT_FAILURE;
    }
    const auto load_result = Graph_load(temp_arena, argv[2]);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return EXIT_FAILURE;
    }
    const Graph graph = load_result.value.data;
    const auto decompile_status = Graph_decompile(&graph, argv[3]);
    if (!decompile_status.success)
    {
        STATUS_PRINT(decompile_status);
        return EXIT_FAILURE;
    }
    printf("Successfully decompiled graph.\n");
    return EXIT_SUCCESS;
}

static int invert(Arena* const perm_arena, Arena* const temp_arena,
                  const int argc, const char* const* argv)
{
    (void)perm_arena;
    if (argc != 4)
    {
        fprintf(stderr, "Incorrect number of arguments.\ninvert [src_path] "
                        "[dst_path]\n");
        return EXIT_FAILURE;
    }
    const auto load_result = Graph_load(temp_arena, argv[2]);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return EXIT_FAILURE;
    }
    const Graph graph = load_result.value.data;
    const Graph inverted = Graph_invert(&graph, temp_arena, temp_arena);
    const auto save_status = Graph_save(&inverted, argv[3]);
    if (!save_status.success)
    {
        STATUS_PRINT(save_status);
        return EXIT_FAILURE;
    }
    printf("Successfully inverted graph.\n");
    return EXIT_SUCCESS;
}

static int info(Arena* const perm_arena, Arena* const temp_arena,
                const int argc, const char* const* argv)
{
    (void)perm_arena;
    if (argc != 3)
    {
        fprintf(stderr, "Incorrect number of arguments.\ninfo [graph_path]\n");
        return EXIT_FAILURE;
    }
    const auto load_result = Graph_load(temp_arena, argv[2]);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return EXIT_FAILURE;
    }
    const Graph graph = load_result.value.data;
    const GraphInfo info = Graph_getInfo(&graph);
    printf("File Name: %s\nVertex Count: %" GSIZE_PRINT
           "\nArc Count: %" GSIZE_PRINT
           "\nDensity: %f\nAverage Degree: %f\nRAM Usage: %zu bytes\nDisk "
           "Usage: %zu bytes\n",
           argv[2], info.vertex_count, info.arc_count, info.density,
           info.average_degree, info.ram_usage, info.disk_usage);
    return EXIT_SUCCESS;
}

static int random(Arena* const perm_arena, Arena* const temp_arena,
                  const int argc, const char* const* argv)
{
    (void)perm_arena;
    if (argc != 5)
    {
        fprintf(stderr, "Incorrect number of arguments.\nrandom [output_path] "
                        "[vertex_count] [target_density]\n");
        return EXIT_FAILURE;
    }
    const auto vertex_count_result = str_to_gsize(argv[3]);
    if (!vertex_count_result.success)
    {
        RESULT_PRINT(vertex_count_result);
        return EXIT_FAILURE;
    }
    const gsize_t vertex_count = vertex_count_result.value.data;
    const auto p_result = str_to_double(argv[4]);
    if (!p_result.success)
    {
        RESULT_PRINT(p_result);
        return EXIT_FAILURE;
    }
    const double p = p_result.value.data;
    const Graph graph =
        Graph_randomWithDensity(temp_arena, temp_arena, vertex_count, p);
    const auto save_status = Graph_save(&graph, argv[2]);
    if (!save_status.success)
    {
        STATUS_PRINT(save_status);
        return EXIT_FAILURE;
    }
    printf("Successfully generated random graph.\n");
    return EXIT_SUCCESS;
}

static int copwin(Arena* const perm_arena, Arena* const temp_arena,
                  const int argc, const char* const* argv)
{
    if (argc != 3)
    {
        fprintf(stderr,
                "Incorrect number of arguments.\ncopwin [graph_path]\n");
        return EXIT_FAILURE;
    }
    const auto load_result = Graph_load(perm_arena, argv[2]);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return EXIT_FAILURE;
    }
    Graph graph = load_result.value.data;
    printf("Graph opened\n");
    BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, perm_arena, temp_arena);
    printf("The graph is cop-win: %d\nTime spent: %lu ns\n", is_copwin,
           time_ns);
    return EXIT_SUCCESS;
}

static int bench(Arena* const perm_arena, Arena* const temp_arena,
                 const int argc, const char* const* argv)
{
    (void)argc;
    (void)argv;
    for (size_t i = 8; i < 16; ++i)
    {
        const size_t n = 1 << i;
        uint64_t time_sum = 0;
        for (size_t j = 0; j < 8; ++j)
        {
            const Graph graph =
                Graph_randomWithDegree(temp_arena, temp_arena, n, 3.0);
            BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, perm_arena,
                  temp_arena);
            (void)is_copwin;
            time_sum += time_ns;
            Arena_clear(perm_arena);
            Arena_clear(temp_arena);
        }
        const uint64_t time_average = time_sum / 8;
        printf("n = %zu, t = %f ms\n", n, (double)time_average / 1000000);
    }
    return EXIT_SUCCESS;
}

static unsigned seed_rng(void)
{
    struct timespec time;
    timespec_get(&time, TIME_UTC);
    const unsigned seed = time.tv_sec;
    srand(seed);
    return seed;
}

static constexpr Command COMMANDS[] = {
    COMMAND(compile), COMMAND(decompile), COMMAND(invert), COMMAND(copwin),
    COMMAND(info),    COMMAND(random),    COMMAND(bench),
};

int main(const int argc, const char* const argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Expected command\n");
        return EXIT_FAILURE;
    }
    Arena perm_arena = Arena_new();
    Arena temp_arena = Arena_new();
    {
        const unsigned seed = seed_rng();
        printf("RNG Seed: %u\n", seed);
    }
    bool command_found = false;
    int exit_code = 0;
    for (size_t i = 0; i < sizeof(COMMANDS) / sizeof(COMMANDS[0]); ++i)
    {
        if (strcmp(COMMANDS[i].name, argv[1]))
        {
            continue;
        }
        exit_code = COMMANDS[i].func(&perm_arena, &temp_arena, argc, argv);
        command_found = true;
        break;
    }

    if (!command_found)
    {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        exit_code = EXIT_FAILURE;
    }

    {
        const ArenaInfo perm_info = Arena_getInfo(&perm_arena);
        const ArenaInfo temp_info = Arena_getInfo(&temp_arena);

        printf("Memory Usage:\n\tPermanent: %zu/%zu bytes, %zu blocks\n",
               perm_info.used, perm_info.size, perm_info.block_count);
        printf("\tTemporary: %zu/%zu bytes, %zu blocks\n", temp_info.used,
               temp_info.size, temp_info.block_count);
        printf("\tTotal: %zu/%zu bytes\n", perm_info.used + temp_info.used,
               perm_info.size + temp_info.size);
    }

    Arena_free(&perm_arena);
    Arena_free(&temp_arena);

    return exit_code;
}
