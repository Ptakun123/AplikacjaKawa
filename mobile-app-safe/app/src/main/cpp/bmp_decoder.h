#ifndef BMP_DECODER_H
#define BMP_DECODER_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t *pixels;
} BmpImage;

typedef enum {
    BMP_OK,
    BMP_INVALID_ARGUMENT,
    BMP_INVALID_FILE,
    BMP_TRUNCATED,
    BMP_UNSUPPORTED,
    BMP_TOO_LARGE,
    BMP_NO_MEMORY
} BmpStatus;

void bmp_image_free(BmpImage *image);

/* Initialize *out to {0} before first use. Success replaces its contents;
   failure leaves it unchanged. The caller owns the returned pixels. */
BmpStatus bmp_decode(const uint8_t *data, size_t size, BmpImage *out);

#endif
