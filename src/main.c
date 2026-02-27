#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "bench.h"
#include "graph.h"
#include "main.h"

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

static constexpr Command COMMANDS[] = {
    COMMAND(compile),
    COMMAND(copwin),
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
