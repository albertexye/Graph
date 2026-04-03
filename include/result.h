#pragma once

/**
 * @struct ErrorInfo
 * @brief Stores information about an error.
 */
typedef struct ErrorInfo
{
    const char* message;
#ifdef DEBUG
    const char* filename;
    const char* function;
    int line;
#endif
} ErrorInfo;

/**
 * @brief Prints the error information.
 *
 * @param error_info The error info to print.
 */
void ErrorInfo_print(ErrorInfo error_info);

#ifdef DEBUG

#define ERROR_INFO_NEW(msg)                                                    \
    (ErrorInfo)                                                                \
    {                                                                          \
        .message = (msg), .filename = __FILE__, .function = __func__,          \
        .line = __LINE__,                                                      \
    }

#define ERROR_INFO_CONVERT(error_info)                                         \
    (ErrorInfo)                                                                \
    {                                                                          \
        .message = (error_info).message, .filename = (error_info).filename,    \
        .function = (error_info).function, .line = (error_info).line,          \
    }

#else

#define ERROR_INFO_NEW(msg)                                                    \
    (ErrorInfo) { .message = (msg), }

#define ERROR_INFO_CONVERT(error_info)                                         \
    (ErrorInfo) { .message = (error_info).message, }

#endif

#define RESULT_DEFINE(T)                                                       \
    typedef struct                                                             \
    {                                                                          \
        bool success;                                                          \
        union                                                                  \
        {                                                                      \
            T data;                                                            \
            ErrorInfo error;                                                   \
        } value;                                                               \
    }

typedef struct Status
{
    bool success;
    ErrorInfo error;
} Status;

#define RESULT_OK(val) {.success = true, .value.data = (val)}

constexpr Status STATUS_OK = {.success = true};

#define RESULT_ERROR(msg) {.success = false, .value.error = ERROR_INFO_NEW(msg)}

#define STATUS_ERROR(msg)                                                      \
    (Status) { .success = false, .error = ERROR_INFO_NEW(msg) }

#define RESULT_CONVERT(result)                                                 \
    {.success = false, .value.error = ERROR_INFO_CONVERT((result).value.error)}

#define RESULT_TO_STATUS(result)                                               \
    (Status)                                                                   \
    {                                                                          \
        .success = false, .error = ERROR_INFO_CONVERT((result).value.error)    \
    }

#define STATUS_TO_RESULT(status)                                               \
    {.success = false, .value.error = ERROR_INFO_CONVERT((status).error)}

#define RESULT_PRINT(result) ErrorInfo_print((result).value.error)

#define STATUS_PRINT(status) ErrorInfo_print((status).error)
