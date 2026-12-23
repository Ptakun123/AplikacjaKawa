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

typedef struct {
    uint32_t file_size, pixel_offset, dib_size;
    uint32_t width, height; /* Absolute dimensions in pixels. */
    int top_down;
    uint16_t bits_per_pixel;
    uint32_t compression, image_size; /* Raw header values. */
    int32_t x_pixels_per_meter, y_pixels_per_meter;
    uint32_t palette_entries, important_colors;
} BmpMetadata;

/* Reads the Windows BMP header without requiring pixel data or allocating.
   Success does not imply that the pixel format is supported by bmp_decode. */
BmpStatus bmp_read_metadata(const uint8_t *data, size_t size, BmpMetadata *out);

void bmp_image_free(BmpImage *image);

/* Initialize *out to {0} before first use. Success replaces its contents;
   failure leaves it unchanged. The caller owns the returned pixels. */
BmpStatus bmp_decode(const uint8_t *data, size_t size, BmpImage *out);

/* Copy a nonempty rectangle from a decoded image, measured from the top left.
   The entire rectangle must fit. Initialize out as for bmp_decode, or pass
   source as out to replace it. Failure leaves out unchanged. */
BmpStatus bmp_crop(const BmpImage *source, uint32_t x, uint32_t y,
                   uint32_t width, uint32_t height, BmpImage *out);

typedef enum {
    BMP_RESIZE_NEAREST,
    BMP_RESIZE_BILINEAR
} BmpResizeMode;

typedef enum {
    BMP_FLIP_HORIZONTAL, /* Swap left and right. */
    BMP_FLIP_VERTICAL    /* Swap top and bottom. */
} BmpFlipDirection;

/* All transforms follow bmp_crop ownership rules, including in-place use.
   Resize samples pixel centers. Bilinear filtering accounts for alpha. */
BmpStatus bmp_resize(const BmpImage *source, uint32_t width, uint32_t height,
                     BmpResizeMode mode, BmpImage *out);

/* Clockwise degrees must be 0, 90, 180 or 270. */
BmpStatus bmp_rotate(const BmpImage *source, int degrees, BmpImage *out);
BmpStatus bmp_flip(const BmpImage *source, BmpFlipDirection direction, BmpImage *out);

#endif
