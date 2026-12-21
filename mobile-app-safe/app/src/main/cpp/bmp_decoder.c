/* C11. Decode a bottom-up, uncompressed 24-bit BMP into 0xFFRRGGBB pixels. */
#include "bmp_decoder.h"

#include <stdlib.h>

#define BMP_MAX_PIXELS UINT32_C(16777216)

static uint16_t read_u16le(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_u32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void bmp_image_free(BmpImage *image)
{
    if (image != NULL) {
        free(image->pixels);
        *image = (BmpImage){0};
    }
}

BmpStatus bmp_decode(const uint8_t *data, size_t size, BmpImage *out)
{
    if (data == NULL || out == NULL)
        return BMP_INVALID_ARGUMENT;
    if (size < 18)
        return BMP_TRUNCATED;
    if (data[0] != 'B' || data[1] != 'M')
        return BMP_INVALID_FILE;
    if (read_u32le(data + 14) != 40)
        return BMP_UNSUPPORTED;
    if (size < 54)
        return BMP_TRUNCATED;

    uint32_t file_size = read_u32le(data + 2);
    uint32_t offset = read_u32le(data + 10);
    uint32_t width = read_u32le(data + 18);
    uint32_t height = read_u32le(data + 22);

    if (offset < 54 || file_size < offset || read_u16le(data + 26) != 1)
        return BMP_INVALID_FILE;
    if (file_size > size)
        return BMP_TRUNCATED;
    if (width == 0 || width > INT32_MAX || height == 0)
        return BMP_INVALID_FILE;
    /* A negative signed height denotes a top-down BMP. */
    if (height > INT32_MAX || read_u16le(data + 28) != 24 ||
        read_u32le(data + 30) != 0)
        return BMP_UNSUPPORTED;

    uint64_t count = (uint64_t)width * height;
    if (count > BMP_MAX_PIXELS || count > SIZE_MAX / sizeof(uint32_t))
        return BMP_TOO_LARGE;

    /* Each BGR row starts on a multiple of four bytes relative to pixel data. */
    uint64_t stride = ((uint64_t)width * 3 + 3) & ~UINT64_C(3);
    if (stride * height > file_size - offset)
        return BMP_TRUNCATED;

    uint32_t *pixels = malloc((size_t)count * sizeof(*pixels));
    if (pixels == NULL)
        return BMP_NO_MEMORY;

    for (uint32_t y = 0; y < height; ++y) {
        const uint8_t *src = data + offset + (size_t)(height - 1 - y) * (size_t)stride;
        uint32_t *dst = pixels + (size_t)y * width;
        for (uint32_t x = 0; x < width; ++x, src += 3) {
            dst[x] = UINT32_C(0xff000000) | ((uint32_t)src[2] << 16)
                   | ((uint32_t)src[1] << 8) | src[0];
        }
    }

    bmp_image_free(out);
    *out = (BmpImage){width, height, pixels};
    return BMP_OK;
}
