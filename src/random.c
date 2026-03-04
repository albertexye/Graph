#include <stdlib.h>
#include <time.h>

#include "random.h"

int Random_seedWithTime(void)
{
    struct timespec time;
    timespec_get(&time, TIME_UTC);
    // The return type of __time_t.
    // It doesn't feel right to use that, so we just use auto instead.
    const auto seed = time.tv_sec;
    srand((int)seed);
    return seed;
}
