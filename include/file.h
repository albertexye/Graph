#pragma once

#include <stdio.h>

#define FWRITE(file, data, error)                                              \
    if (fwrite(&(data), sizeof(data), 1, (file)) != 1)                         \
    {                                                                          \
        goto error;                                                            \
    }

#define FWRITE_N(file, data, n, error)                                         \
    if (fwrite((data), sizeof(*(data)), (n), (file)) != (n))                   \
    {                                                                          \
        goto error;                                                            \
    }

#define FPUTC(file, c, error)                                                  \
    if (fputc((c), (file)) == EOF)                                             \
    {                                                                          \
        goto error;                                                            \
    }

#define FREAD(file, data, error)                                               \
    if (fread(&(data), sizeof(data), 1, (file)) != 1)                          \
    {                                                                          \
        goto error;                                                            \
    }

#define FREAD_N(file, data, n, error)                                          \
    if (fread((data), sizeof(*(data)), (n), (file)) != (n))                    \
    {                                                                          \
        goto error;                                                            \
    }

#define FGETC(file, c, error)                                                  \
    char c;                                                                    \
    {                                                                          \
        const int ch = fgetc(file);                                            \
        if (ch == EOF)                                                         \
        {                                                                      \
            goto error;                                                        \
        }                                                                      \
        c = ch;                                                                \
    }

#define FSEEK(file, off, whence, error)                                        \
    if (fseek((file), (off), (whence)) != 0)                                   \
    {                                                                          \
        goto error;                                                            \
    }
