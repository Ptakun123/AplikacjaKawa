#include "bmp_internal.h"

#include <stdlib.h>

BmpStatus bmp_prepare_transform(const BmpImage *source, uint32_t width, uint32_t height,
                                BmpImage *result)
{
    if (!source || !source->pixels || !source->width || !source->height || !width || !height)
        return BMP_INVALID_ARGUMENT;

    uint64_t count = (uint64_t)width * height;
    if (count > BMP_MAX_PIXELS || count > SIZE_MAX / sizeof(uint32_t) ||
        (uint64_t)source->width * source->height > SIZE_MAX / sizeof(uint32_t))
        return BMP_TOO_LARGE;

    uint32_t *pixels = malloc((size_t)count * sizeof(*pixels));
    if (!pixels)
        return BMP_NO_MEMORY;
    *result = (BmpImage){width, height, pixels};
    return BMP_OK;
}

/* Transpose first, then mirror the output axes as needed. */
static BmpStatus transform(const BmpImage *source, int transpose, int mirror_x,
                           int mirror_y, BmpImage *out)
{
    if (!source || !out)
        return BMP_INVALID_ARGUMENT;
    uint32_t width = transpose ? source->height : source->width;
    uint32_t height = transpose ? source->width : source->height;
    BmpImage result;
    BmpStatus status = bmp_prepare_transform(source, width, height, &result);
    if (status != BMP_OK)
        return status;

    for (uint32_t y = 0; y < height; ++y) {
        uint32_t v = mirror_y ? height - 1 - y : y;
        for (uint32_t x = 0; x < width; ++x) {
            uint32_t u = mirror_x ? width - 1 - x : x;
            size_t index = transpose ? u * source->width + v : v * source->width + u;
            result.pixels[y * width + x] = source->pixels[index];
        }
    }
    bmp_image_free(out);
    *out = result;
    return BMP_OK;
}

BmpStatus bmp_rotate(const BmpImage *source, int degrees, BmpImage *out)
{
    switch (degrees) {
    case 0:   return transform(source, 0, 0, 0, out);
    case 90:  return transform(source, 1, 1, 0, out);
    case 180: return transform(source, 0, 1, 1, out);
    case 270: return transform(source, 1, 0, 1, out);
    default:  return BMP_INVALID_ARGUMENT;
    }
}

BmpStatus bmp_flip(const BmpImage *source, BmpFlipDirection direction, BmpImage *out)
{
    if (direction != BMP_FLIP_HORIZONTAL && direction != BMP_FLIP_VERTICAL)
        return BMP_INVALID_ARGUMENT;
    return transform(source, 0, direction == BMP_FLIP_HORIZONTAL,
                     direction == BMP_FLIP_VERTICAL, out);
}
