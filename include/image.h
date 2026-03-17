#pragma once

#include <stddef.h>
#include <stdint.h>

#include "arena.h"
#include "config.h"
#include "graph.h"
#include "result.h"

typedef struct Pixel
{
    uint8_t b, g, r, a;
} Pixel;

typedef struct Image
{
    size_t width, height;
    Pixel* pixels;
} Image;

Image Image_new(Arena* arena, size_t width, size_t height);

RESULT_DEFINE(Image) ImageReadResult;

[[nodiscard]] ImageReadResult Image_read(Arena* arena, const char* file_path);

[[nodiscard]] Status Image_save(const Image* image, const char* file_path);

void Image_set(Image* image, size_t x, size_t y, Pixel pixel);

Pixel Image_get(const Image* image, size_t x, size_t y);

RESULT_DEFINE(Graph) ImageToGraphResult;

[[nodiscard]] ImageToGraphResult Image_toGraph(Arena* perm_arena,
                                               Arena* temp_arena,
                                               const Image* image, gsize_t n);
