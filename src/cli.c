#include <errno.h>
#include <stdlib.h>

#include "cli.h"

StrToGsizeResult str_to_gsize(const char* const str)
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

StrToDoubleResult str_to_double(const char* const str)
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
