#pragma once

#include <stdint.h>
#include <time.h>

#define BENCH(time_var, result_var, func, ...)                                 \
    uint64_t time_var;                                                         \
    typeof(func(__VA_ARGS__)) result_var;                                      \
    {                                                                          \
        struct timespec start, end;                                            \
        timespec_get(&start, TIME_UTC);                                        \
        result_var = (func)(__VA_ARGS__);                                      \
        timespec_get(&end, TIME_UTC);                                          \
        time_var = (end.tv_sec - start.tv_sec) * 1000000000ULL +               \
                   (end.tv_nsec - start.tv_nsec);                              \
    }
