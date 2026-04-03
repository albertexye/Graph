#pragma once

#include <stdio.h>

/**
 * @brief Writes data to a file.
 *
 * @param file The file to write to.
 * @param data The data to write.
 * @param error The label to jump to if the operation fails.
 */
#define FWRITE(file, data, error)                                              \
    if (fwrite(&(data), sizeof(data), 1, (file)) != 1)                         \
    {                                                                          \
        goto error;                                                            \
    }

/**
 * @brief Writes an array of data to a file.
 *
 * @param file The file to write to.
 * @param data The data array to write.
 * @param n The number of elements to write.
 * @param error The label to jump to if the operation fails.
 */
#define FWRITE_N(file, data, n, error)                                         \
    if (fwrite((data), sizeof(*(data)), (n), (file)) != (n))                   \
    {                                                                          \
        goto error;                                                            \
    }

/**
 * @brief Writes a character to a file.
 *
 * @param file The file to write to.
 * @param c The character to write.
 * @param error The label to jump to if the operation fails.
 */
#define FPUTC(file, c, error)                                                  \
    if (fputc((c), (file)) == EOF)                                             \
    {                                                                          \
        goto error;                                                            \
    }

/**
 * @brief Reads data from a file.
 *
 * @param file The file to read from.
 * @param data The data to read into.
 * @param error The label to jump to if the operation fails.
 */
#define FREAD(file, data, error)                                               \
    if (fread(&(data), sizeof(data), 1, (file)) != 1)                          \
    {                                                                          \
        goto error;                                                            \
    }

/**
 * @brief Reads an array of data from a file.
 *
 * @param file The file to read from.
 * @param data The data array to read into.
 * @param n The number of elements to read.
 * @param error The label to jump to if the operation fails.
 */
#define FREAD_N(file, data, n, error)                                          \
    if (fread((data), sizeof(*(data)), (n), (file)) != (n))                    \
    {                                                                          \
        goto error;                                                            \
    }

/**
 * @brief Reads a character from a file.
 *
 * @param file The file to read from.
 * @param c The variable to store the character in.
 * @param error The label to jump to if the operation fails.
 */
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

/**
 * @brief Seeks to a position in a file.
 *
 * @param file The file to seek in.
 * @param off The offset to seek to.
 * @param whence The seek mode.
 * @param error The label to jump to if the operation fails.
 */
#define FSEEK(file, off, whence, error)                                        \
    if (fseek((file), (off), (whence)) != 0)                                   \
    {                                                                          \
        goto error;                                                            \
    }
