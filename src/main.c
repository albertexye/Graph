#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "bench.h"
#include "graph.h"
#include "main.h"

static int compile(Arena* const arena, const int argc, const char* const* argv)
{
    if (argc != 4)
    {
        fprintf(
            stderr,
            "Incorrect number of arguments.\ncompile [src_path] [dst_path]\n");
        return EXIT_FAILURE;
    }
    const auto compile_status = Graph_compile(arena, argv[3], argv[2]);
    if (!compile_status.success)
    {
        STATUS_PRINT(compile_status);
        return EXIT_FAILURE;
    }
    printf("Successfully compiled graph.\n");
    return EXIT_SUCCESS;
}

static int copwin(Arena* const arena, const int argc, const char* const* argv)
{
    if (argc != 3)
    {
        fprintf(stderr,
                "Incorrect number of arguments.\ncopwin [graph_path]\n");
        return EXIT_FAILURE;
    }
    const auto load_result = Graph_load(arena, argv[2]);
    if (!load_result.success)
    {
        RESULT_PRINT(load_result);
        return EXIT_FAILURE;
    }
    Graph graph = load_result.value.data;
    printf("Graph opened\n");
    BENCH(time_ns, is_copwin, Graph_isCopwin, &graph, arena);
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
    Arena arena = Arena_new();
    bool command_found = false;
    int return_code = 0;
    for (size_t i = 0; i < sizeof(COMMANDS) / sizeof(COMMANDS[0]); ++i)
    {
        if (strcmp(COMMANDS[i].name, argv[1]))
        {
            continue;
        }
        return_code = COMMANDS[i].func(&arena, argc, argv);
        command_found = true;
        break;
    }
    if (!command_found)
    {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        Arena_free(&arena);
        return EXIT_FAILURE;
    }

    Arena_free(&arena); // This is optional, but it doesn't really impact the
                        // performance.
    return return_code;
}
