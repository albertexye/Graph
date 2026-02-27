#include <stdio.h>

#include "result.h"

void ErrorInfo_print(const ErrorInfo error_info)
{
#ifdef DEBUG
    fprintf(stderr, "Error at %s>%s:%d: %s\n", error_info.filename,
            error_info.function, error_info.line, error_info.message);
#else
    fprintf(stderr, "Error: %s\n", error_info.message);
#endif
}
