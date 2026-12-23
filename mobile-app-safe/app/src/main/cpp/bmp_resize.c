#include "bmp_internal.h"

typedef struct {
    uint32_t low, high;
    double fraction;
} Sample;

static Sample sample_axis(uint32_t index, uint32_t input, uint32_t output)
{
    double pos = ((double)index + 0.5) * input / output - 0.5;
    if (pos <= 0)
        return (Sample){0, 0, 0};
    if (pos >= input - 1)
        return (Sample){input - 1, input - 1, 0};
    uint32_t low = (uint32_t)pos;
    return (Sample){low, low + 1, pos - low};
}

static uint32_t bilinear(const BmpImage *source, Sample x, Sample y)
{
    const uint32_t *top = source->pixels + (size_t)y.low * source->width;
    const uint32_t *bottom = source->pixels + (size_t)y.high * source->width;
    if (x.fraction == 0 && y.fraction == 0)
        return top[x.low];

    uint32_t colors[] = {top[x.low], top[x.high], bottom[x.low], bottom[x.high]};
    double u = x.fraction, v = y.fraction;
    double weights[] = {(1-u)*(1-v), u*(1-v), (1-u)*v, u*v};

    /* Interpolate premultiplied channels to avoid color fringes at transparent edges. */
    double alpha = 0, red = 0, green = 0, blue = 0;
    for (int i = 0; i < 4; ++i) {
        uint32_t pixel = colors[i];
        double weight = weights[i] * (pixel >> 24);
        alpha += weight;
        red += weight * ((pixel >> 16) & 255);
        green += weight * ((pixel >> 8) & 255);
        blue += weight * (pixel & 255);
    }
    if (alpha < 0.5)
        return 0;
    return ((uint32_t)(alpha + 0.5) << 24) |
           ((uint32_t)(red / alpha + 0.5) << 16) |
           ((uint32_t)(green / alpha + 0.5) << 8) |
           (uint32_t)(blue / alpha + 0.5);
}

static uint32_t nearest(uint32_t index, uint32_t input, uint32_t output)
{
    return (uint32_t)(((uint64_t)index * 2 + 1) * input / (2 * output));
}

BmpStatus bmp_resize(const BmpImage *source, uint32_t width, uint32_t height,
                     BmpResizeMode mode, BmpImage *out)
{
    if (!out || (mode != BMP_RESIZE_NEAREST && mode != BMP_RESIZE_BILINEAR))
        return BMP_INVALID_ARGUMENT;
    BmpImage result;
    BmpStatus status = bmp_prepare_transform(source, width, height, &result);
    if (status != BMP_OK)
        return status;

    for (uint32_t y = 0; y < height; ++y) {
        uint32_t *dst = result.pixels + y * width;
        if (mode == BMP_RESIZE_NEAREST) {
            size_t row = nearest(y, source->height, height);
            const uint32_t *src = source->pixels + row * source->width;
            for (uint32_t x = 0; x < width; ++x)
                dst[x] = src[nearest(x, source->width, width)];
        } else {
            Sample sy = sample_axis(y, source->height, height);
            for (uint32_t x = 0; x < width; ++x)
                dst[x] = bilinear(source, sample_axis(x, source->width, width), sy);
        }
    }
    bmp_image_free(out);
    *out = result;
    return BMP_OK;
}
