#include "bmp_internal.h"

BmpStatus bmp_read_metadata(const uint8_t *data, size_t size, BmpMetadata *out)
{
    if (data == NULL || out == NULL)
        return BMP_INVALID_ARGUMENT;
    if (size < 18)
        return BMP_TRUNCATED;
    if (data[0] != 'B' || data[1] != 'M')
        return BMP_INVALID_FILE;
    uint32_t dib_size = read_u32le(data + 14);
    if (dib_size != 40 && dib_size != 52 && dib_size != 56 &&
        dib_size != 108 && dib_size != 124)
        return BMP_UNSUPPORTED;
    if (size < 14 + dib_size)
        return BMP_TRUNCATED;

    uint32_t file_size = read_u32le(data + 2);
    uint32_t offset = read_u32le(data + 10);
    uint32_t width = read_u32le(data + 18);
    uint32_t raw_height = read_u32le(data + 22);
    if (offset < 14 + dib_size || file_size < offset || read_u16le(data + 26) != 1)
        return BMP_INVALID_FILE;
    if (!width || width > INT32_MAX || !raw_height || raw_height == 0x80000000u)
        return BMP_INVALID_FILE;

    int top_down = raw_height > INT32_MAX;
    uint16_t bits = read_u16le(data + 28);
    uint32_t colors = read_u32le(data + 46);
    if (bits > 0 && bits <= 8 && colors == 0)
        colors = 1u << bits;

    *out = (BmpMetadata){
        .file_size = file_size, .pixel_offset = offset, .dib_size = dib_size,
        .width = width, .height = top_down ? 0u - raw_height : raw_height,
        .top_down = top_down, .bits_per_pixel = bits,
        .compression = read_u32le(data + 30), .image_size = read_u32le(data + 34),
        .x_pixels_per_meter = (int32_t)read_u32le(data + 38),
        .y_pixels_per_meter = (int32_t)read_u32le(data + 42),
        .palette_entries = colors, .important_colors = read_u32le(data + 50)
    };
    return BMP_OK;
}
