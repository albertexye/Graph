#include <stdio.h>
#include <stdlib.h>

#include "arena.h"
#include "array.h"
#include "image.h"
#include "result.h"

#define FWRITE(file, data, error)                                              \
    if (fwrite(&(data), sizeof(data), 1, (file)) != 1)                         \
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

Image Image_new(Arena* const arena, const size_t width, const size_t height)
{
    Pixel* const pixels = ARENA_ALLOC(arena, Pixel, width * height);
    Image image = {
        .width = width,
        .height = height,
        .pixels = pixels,
    };
    return image;
}

static Status Image_readHeader(FILE* const file, size_t* const width,
                               size_t* const height)
{
    FGETC(file, magic_b, file_error);
    if (magic_b != 'B')
    {
        return STATUS_ERROR("invalid file format (incorrect BMP marker)");
    }
    FGETC(file, magic_m, file_error);
    if (magic_m != 'M')
    {
        return STATUS_ERROR("invalid file format (incorrect BMP marker)");
    }
    FSEEK(file, 14, SEEK_SET, file_error);

    uint64_t color_palette;
    uint32_t header_size, compression, w, h;
    uint16_t planes, bits_per_pixel;
    FREAD(file, header_size, file_error);
    FREAD(file, w, file_error);
    FREAD(file, h, file_error);
    FREAD(file, planes, file_error);
    if (planes != 1)
    {
        return STATUS_ERROR("invalid file format (planes != 1)");
    }
    FREAD(file, bits_per_pixel, file_error);
    if (bits_per_pixel != 32)
    {
        return STATUS_ERROR("unsupported color mode");
    }
    FREAD(file, compression, file_error);
    if (compression != 0 && compression != 3)
    {
        return STATUS_ERROR("only uncompressed files are supported");
    }
    FSEEK(file, 12, SEEK_CUR, file_error);
    FREAD(file, color_palette, file_error);
    if (color_palette != 0)
    {
        return STATUS_ERROR("color palette is not supported");
    }
    FSEEK(file, header_size + 14, SEEK_SET, file_error);
    *width = (size_t)w;
    *height = (size_t)h;
    return STATUS_OK;

file_error:
    return STATUS_ERROR("failed to read image file");
}

ImageReadResult Image_read(Arena* const arena, const char* const file_path)
{
    FILE* const file = fopen(file_path, "rb");
    if (file == nullptr)
    {
        return (ImageReadResult)RESULT_ERROR("failed to open image file");
    }
    size_t width, height;
    const auto header_status = Image_readHeader(file, &width, &height);
    if (!header_status.success)
    {
        fclose(file);
        return (ImageReadResult)STATUS_TO_RESULT(header_status);
    }
    Image image = Image_new(arena, width, height);

    for (uint32_t i = 0; i < height; ++i)
    {
        const uint32_t row = height - i - 1;
        for (uint32_t j = 0; j < width; ++j)
        {
            const size_t index = row * width + j;
            FGETC(file, b, file_error);
            FGETC(file, g, file_error);
            FGETC(file, r, file_error);
            FGETC(file, a, file_error);
            image.pixels[index].b = b;
            image.pixels[index].g = g;
            image.pixels[index].r = r;
            image.pixels[index].a = a;
        }
    }

    fclose(file);
    return (ImageReadResult)RESULT_OK(image);
file_error:
    fclose(file);
    return (ImageReadResult)RESULT_ERROR("failed to read image file");
}

Status Image_save(const Image* const image, const char* const file_path)
{
    FILE* const file = fopen(file_path, "wb");
    if (file == nullptr)
    {
        return STATUS_ERROR("failed to open image file");
    }

    constexpr uint16_t file_signature = 0x4D42;
    const uint32_t width = image->width;
    const uint32_t height = image->height;
    const uint32_t row_size = (3 * width + 3) & ~3;
    constexpr uint32_t data_offset = 54;
    const uint32_t file_size = row_size * height + data_offset;

    constexpr uint32_t header_size = 40;
    constexpr uint16_t planes = 1;
    constexpr uint16_t bits_per_pixel = 32;
    constexpr uint32_t compression = 0;
    constexpr uint32_t image_size = 0;
    constexpr uint64_t resolution = 2835;
    constexpr uint64_t color_palette = 0;

    FWRITE(file, file_signature, error);
    FWRITE(file, file_size, error);
    for (int i = 0; i < 4; ++i)
    {
        FPUTC(file, 0, error);
    }
    FWRITE(file, data_offset, error);

    FWRITE(file, header_size, error);
    FWRITE(file, width, error);
    FWRITE(file, height, error);
    FWRITE(file, planes, error);
    FWRITE(file, bits_per_pixel, error);
    FWRITE(file, compression, error);
    FWRITE(file, image_size, error);
    FWRITE(file, resolution, error);
    FWRITE(file, color_palette, error);

    for (uint32_t i = 0; i < height; ++i)
    {
        const uint32_t row = height - i - 1;
        for (uint32_t j = 0; j < width; ++j)
        {
            const Pixel pixel = image->pixels[row * width + j];
            FPUTC(file, pixel.b, error);
            FPUTC(file, pixel.g, error);
            FPUTC(file, pixel.r, error);
            FPUTC(file, pixel.a, error);
        }
    }
    fclose(file);
    return STATUS_OK;

error:
    fclose(file);
    return STATUS_ERROR("failed to write to image file");
}

void Image_set(Image* const image, const size_t x, const size_t y,
               const Pixel pixel)
{
    image->pixels[y * image->width + x] = pixel;
}

Pixel Image_get(const Image* const image, const size_t x, const size_t y)
{
    return image->pixels[y * image->width + x];
}

ImageToGraphResult Image_toGraph(Arena* const perm_arena,
                                 Arena* const temp_arena,
                                 const Image* const image, const gsize_t n)
{
    const double square_width =
        (double)(image->width < image->height ? image->width : image->height) /
        (double)n;
    gsize_t* const vertex_sizes = ARENA_ALLOC(temp_arena, gsize_t, n);
    for (size_t i = 0; i < n; ++i)
    {
        const size_t y = (size_t)(square_width * ((double)i + 0.5));
        for (size_t j = 0; j < n; ++j)
        {
            const size_t x = (size_t)(square_width * ((double)j + 0.5));
            const Pixel pixel = Image_get(image, x, y);
            const bool value = pixel.a != 0;
            if (!value)
            {
                continue;
            }
            // An arc from i to j
            ++vertex_sizes[i];
        }
    }
    GsizeArray* const vertices = ARENA_ALLOC(perm_arena, GsizeArray, n);
    for (size_t i = 0; i < n; ++i)
    {
        vertices[i] = GsizeArray_new(perm_arena, vertex_sizes[i]);
    }
    for (size_t i = 0; i < n; ++i)
    {
        const size_t y = (size_t)(square_width * ((double)i + 0.5));
        for (size_t j = 0; j < n; ++j)
        {
            const size_t x = (size_t)(square_width * ((double)j + 0.5));
            const Pixel pixel = Image_get(image, x, y);
            const bool value = pixel.a != 0;
            if (!value)
            {
                continue;
            }
            // An arc from i to j
            --vertex_sizes[i];
            vertices[i].data[vertex_sizes[i]] = (gsize_t)j;
        }
    }
    const Graph graph = {
        .vertices = vertices,
        .vertex_count = n,
    };
    return (ImageToGraphResult)RESULT_OK(graph);
}
