/* C11. Decode RLE4, RLE8, 8-, 24- and 32-bit Windows BMPs into 0xAARRGGBB pixels. */
#include "bmp_internal.h"

#include <stdlib.h>

void bmp_image_free(BmpImage *image)
{
    if (image != NULL) {
        free(image->pixels);
        *image = (BmpImage){0};
    }
}

BmpStatus bmp_decode(const uint8_t *data, size_t size, BmpImage *out)
{
    if (out == NULL)
        return BMP_INVALID_ARGUMENT;
    BmpMetadata info;
    BmpStatus status = bmp_read_metadata(data, size, &info);
    if (status != BMP_OK)
        return status;
    if (info.file_size > size)
        return BMP_TRUNCATED;

    uint32_t width = info.width, height = info.height;
    uint32_t offset = info.pixel_offset;
    uint16_t bits = info.bits_per_pixel;
    int rle = (info.compression == 1 && bits == 8) ||
              (info.compression == 2 && bits == 4);
    if (rle && info.top_down)
        return BMP_INVALID_FILE;
    if (!rle && bits != 8 && bits != 24 && bits != 32)
        return BMP_UNSUPPORTED;

    /* BI_RGB reserves byte four. Only an explicit alpha mask enables it. */
    uint32_t opaque = UINT32_C(0xff000000);
    if (info.compression == 3 && bits == 32) { /* BI_BITFIELDS */
        if (offset < 66)
            return BMP_INVALID_FILE;
        if (read_u32le(data + 54) != 0xff0000 || read_u32le(data + 58) != 0xff00 ||
            read_u32le(data + 62) != 0xff)
            return BMP_UNSUPPORTED;
        uint32_t alpha = info.dib_size >= 56 ? read_u32le(data + 66) : 0;
        if (alpha != 0 && alpha != opaque)
            return BMP_UNSUPPORTED;
        if (alpha)
            opaque = 0;
    } else if (!rle && info.compression != 0) {
        return BMP_UNSUPPORTED;
    }

    uint32_t palette[256];
    if (bits <= 8) {
        uint32_t start = 14 + info.dib_size;
        if (info.palette_entries > (1u << bits) || info.palette_entries > (offset - start) / 4)
            return BMP_INVALID_FILE;
        for (uint32_t i = 0; i < info.palette_entries; ++i)
            palette[i] = opaque | read_u32le(data + start + 4 * i);
    }

    uint64_t count = (uint64_t)width * height;
    if (count > BMP_MAX_PIXELS || count > SIZE_MAX / sizeof(uint32_t))
        return BMP_TOO_LARGE;

    /* Each row starts on a multiple of four bytes relative to pixel data. */
    uint64_t stride = ((uint64_t)width * (bits / 8) + 3) & ~UINT64_C(3);
    size_t available = info.file_size - offset;
    if (rle && info.image_size) {
        if (info.image_size > available)
            return BMP_TRUNCATED;
        available = info.image_size;
    }
    if (!rle && stride * height > available)
        return BMP_TRUNCATED;

    uint32_t *pixels = malloc((size_t)count * sizeof(*pixels));
    if (pixels == NULL)
        return BMP_NO_MEMORY;

    if (rle)
        status = bmp_decode_rle(data + offset, available, &info, palette, pixels);
    else
        status = bmp_decode_rows(data + offset, (size_t)stride, &info, palette, opaque, pixels);

    if (status != BMP_OK) {
        free(pixels);
        return status;
    }

    bmp_image_free(out);
    *out = (BmpImage){width, height, pixels};
    return BMP_OK;
}
