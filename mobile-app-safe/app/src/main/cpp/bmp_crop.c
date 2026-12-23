#include "bmp_internal.h"

#include <stdlib.h>
#include <string.h>

BmpStatus bmp_crop(const BmpImage *source, uint32_t x, uint32_t y,
                   uint32_t width, uint32_t height, BmpImage *out)
{
    if (!source || !source->pixels || !out || !width || !height)
        return BMP_INVALID_ARGUMENT;
    if (x >= source->width || y >= source->height ||
        width > source->width - x || height > source->height - y)
        return BMP_INVALID_ARGUMENT;

    uint64_t count = (uint64_t)width * height;
    if (count > BMP_MAX_PIXELS ||
        (uint64_t)source->width * source->height > SIZE_MAX / sizeof(uint32_t))
        return BMP_TOO_LARGE;

    uint32_t *pixels = malloc((size_t)count * sizeof(*pixels));
    if (!pixels)
        return BMP_NO_MEMORY;

    for (uint32_t row = 0; row < height; ++row) {
        size_t start = (size_t)(y + row) * source->width + x;
        memcpy(pixels + (size_t)row * width, source->pixels + start,
               width * sizeof(*pixels));
    }

    /* Finish reading before replacing the output, including in-place crops. */
    bmp_image_free(out);
    *out = (BmpImage){width, height, pixels};
    return BMP_OK;
}
