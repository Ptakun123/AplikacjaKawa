#include "bmp_internal.h"

/* RLE starts at the bottom left. Skipped pixels use palette entry zero. */
BmpStatus bmp_decode_rle(const uint8_t *src, size_t size, const BmpMetadata *info,
                         const uint32_t *palette, uint32_t *pixels)
{
    uint32_t w = info->width, h = info->height;
    int packed = info->bits_per_pixel == 4;
    for (size_t i = 0; i < (size_t)w * h; ++i)
        pixels[i] = palette[0];

    size_t pos = 0;
    uint32_t x = 0, y = 0;
    while (size - pos >= 2) {
        uint8_t count = src[pos++];
        uint8_t value = src[pos++];
        if (!count && value == 1) /* End of bitmap, possibly after final EOL. */
            return BMP_OK;
        if (y >= h)
            return BMP_INVALID_FILE;
        if (!count && value == 0) {
            x = 0;
            ++y;
            continue;
        }
        if (!count && value == 2) { /* Delta */
            if (size - pos < 2)
                return BMP_TRUNCATED;
            uint8_t dx = src[pos++];
            uint8_t dy = src[pos++];
            if (dx >= w - x || dy >= h - y)
                return BMP_INVALID_FILE;
            x += dx;
            y += dy;
            continue;
        }

        uint32_t length = count ? count : value;
        if (length > w - x)
            return BMP_INVALID_FILE;
        const uint8_t *literal = src + pos;
        if (!count) {
            /* Absolute runs are padded to an even number of bytes. */
            size_t bytes = packed ? (length + 1) / 2 : length;
            bytes += bytes & 1;
            if (bytes > size - pos)
                return BMP_TRUNCATED;
            pos += bytes;
        }

        uint32_t *dst = pixels + (h - 1 - y) * w + x;
        for (uint32_t i = 0; i < length; ++i) {
            uint8_t index = count ? value : literal[packed ? i / 2 : i];
            if (packed)
                index = (i & 1) ? index & 15 : index >> 4;
            if (index >= info->palette_entries)
                return BMP_INVALID_FILE;
            dst[i] = palette[index];
        }
        x += length;
    }
    return BMP_TRUNCATED; /* Missing end-of-bitmap marker. */
}
