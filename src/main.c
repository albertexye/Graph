#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "bench.h"
#include "config.h"
#include "graph.h"
#include "main.h"
#include "result.h"

RESULT_DEFINE(gsize_t) StrToGsizeResult;

static StrToGsizeResult str_to_gsize(const char* const str)
{
    char* end_ptr;
    errno = 0;
    const auto value = strtoull(str, &end_ptr, 10);
    if (end_ptr == str)
    {
        return (StrToGsizeResult)RESULT_ERROR("invalid integer");
    }
    if (errno == ERANGE || value > GSIZE_MAX)
    {
        return (StrToGsizeResult)RESULT_ERROR("integer out of range");
    }
    if (*end_ptr != 0)
    {
        return (StrToGsizeResult)RESULT_ERROR("invalid integer");
    }
    return (StrToGsizeResult)RESULT_OK((gsize_t)value);
}

RESULT_DEFINE(double) StrToDoubleResult;

static StrToDoubleResult str_to_double(const char* const str)
{
    char* end_ptr;
    errno = 0;
    const auto value = strtod(str, &end_ptr);
    if (errno == ERANGE)
    {
        return (StrToDoubleResult)RESULT_ERROR("float out of range");
    }
    if (end_ptr == str || *end_ptr != 0)
    {
        return (StrToDoubleResult)RESULT_ERROR("invalid number");
    }
    return (StrToDoubleResult)RESULT_OK(value);
}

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
    const gsize_t vertex_count = graph.vertex_count;
    const uint64_t arc_count = Graph_countArcs(&graph);
    const double density = Graph_calcDensity(&graph);
    const size_t ram = Graph_getRamSize(&graph);
    printf("File Name: %s\nVertex Count: %" GSIZE_PRINT "\nArc Count: %" PRIu64
           "\nDensity: %f\nRAM Usage: %zu bytes\n",
           argv[2], vertex_count, arc_count, density, ram);
    return EXIT_SUCCESS;
}

static int random(Arena* const perm_arena, Arena* const temp_arena,
                  const int argc, const char* const* argv)
{
    (void)perm_arena;
    if (argc != 5)
    {
        fprintf(stderr, "Incorrect number of arguments.\nrandom [output_path] "
                        "[vertex_count] [p]\n");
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
    const Graph graph = Graph_random(temp_arena, temp_arena, vertex_count, p);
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
    BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, temp_arena);
    printf("The graph is cop-win: %d\nTime spent: %lu ns\n", is_copwin,
           time_ns);
    return EXIT_SUCCESS;
}

static void seed_rng(void)
{
    struct timespec time;
    timespec_get(&time, TIME_UTC);
    srand(time.tv_sec);
}

static constexpr Command COMMANDS[] = {
    COMMAND(compile),
    COMMAND(copwin),
    COMMAND(info),
    COMMAND(random),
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
    seed_rng();
    bool command_found = false;
    int return_code = 0;
    for (size_t i = 0; i < sizeof(COMMANDS) / sizeof(COMMANDS[0]); ++i)
    {
        if (strcmp(COMMANDS[i].name, argv[1]))
        {
            continue;
        }
        return_code = COMMANDS[i].func(&perm_arena, &temp_arena, argc, argv);
        command_found = true;
        break;
    }

    Arena_free(&perm_arena);
    Arena_free(&temp_arena);

    if (!command_found)
    {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    return return_code;
}
