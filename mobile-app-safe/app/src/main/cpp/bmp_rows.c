#include "bmp_internal.h"

BmpStatus bmp_decode_rows(const uint8_t *data, size_t stride, const BmpMetadata *info,
                          const uint32_t *palette, uint32_t opaque, uint32_t *pixels)
{
    uint32_t width = info->width, height = info->height;
    uint16_t bits = info->bits_per_pixel;
    for (uint32_t y = 0; y < height; ++y) {
        uint32_t row = info->top_down ? y : height - 1 - y;
        const uint8_t *src = data + row * stride;
        uint32_t *dst = pixels + y * width;
        if (bits == 8) {
            for (uint32_t x = 0; x < width; ++x) {
                if (src[x] >= info->palette_entries)
                    return BMP_INVALID_FILE;
                dst[x] = palette[src[x]];
            }
        } else if (bits == 32) {
            for (uint32_t x = 0; x < width; ++x, src += 4)
                dst[x] = opaque | read_u32le(src);
        } else {
            for (uint32_t x = 0; x < width; ++x, src += 3) {
                dst[x] = opaque | ((uint32_t)src[2] << 16)
                       | ((uint32_t)src[1] << 8) | src[0];
            }
        }
    }
    return BMP_OK;
}
