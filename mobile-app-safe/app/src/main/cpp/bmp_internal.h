#ifndef BMP_INTERNAL_H
#define BMP_INTERNAL_H

#include "bmp_decoder.h"

#define BMP_MAX_PIXELS UINT32_C(16777216)

static inline uint16_t read_u16le(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t read_u32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Internal decoders receive the pixel data, validated dimensions and a
   caller-owned destination. Only indexed images use the palette. */
BmpStatus bmp_decode_rle(const uint8_t *src, size_t size, const BmpMetadata *info,
                         const uint32_t *palette, uint32_t *pixels);
BmpStatus bmp_decode_rows(const uint8_t *data, size_t stride, const BmpMetadata *info,
                          const uint32_t *palette, uint32_t opaque, uint32_t *pixels);

/* Validate geometry and allocate a fresh destination before writing pixels. */
BmpStatus bmp_prepare_transform(const BmpImage *source, uint32_t width, uint32_t height,
                                BmpImage *result);

#endif
