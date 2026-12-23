/* From cpp: cc -std=c11 bmp_decoder.c bmp_crop.c bmp_transform.c bmp_resize.c bmp_metadata.c bmp_rows.c bmp_rle.c tests/bmp_decoder_test.c -o /tmp/bmp_test */
#include "../bmp_decoder.h"
#include <assert.h>

static void test_rle(void)
{
    /* Rows in file order: alternating run, then five literal pixels. */
    uint8_t rle4[] = {
        'B', 'M', [2] = 78, [10] = 66, [14] = 40, [18] = 5, [22] = 2,
        [26] = 1, [28] = 4, [30] = 2, [34] = 12, [46] = 3,
        [54] = 7, [58] = 8, [62] = 9,
        [66] = 5, 0x12, 0, 0, 0, 5, 0x20, 0x12, 0x1f, 0, 0, 1
    };
    BmpImage image = {0};
    assert(bmp_decode(rle4, sizeof rle4, &image) == BMP_OK);
    BmpImage crop = {0};
    assert(bmp_crop(&image, 2, 0, 3, 2, &crop) == BMP_OK);
    assert(crop.width == 3 && crop.height == 2 && crop.pixels != image.pixels);
    for (size_t i = 0; i < 6; ++i)
        assert(crop.pixels[i] == image.pixels[(i / 3) * 5 + 2 + i % 3]);
    uint32_t *saved = crop.pixels;
    assert(bmp_crop(&image, 0, 0, 0, 1, &crop) == BMP_INVALID_ARGUMENT);
    assert(bmp_crop(&image, 4, 1, 2, 1, &crop) == BMP_INVALID_ARGUMENT);
    assert(bmp_crop(&image, 0, 1, 1, UINT32_MAX, &crop) == BMP_INVALID_ARGUMENT);
    assert(bmp_crop(&image, UINT32_MAX, 0, 1, 1, &crop) == BMP_INVALID_ARGUMENT);
    assert(crop.pixels == saved && crop.width == 3 && crop.height == 2);
    assert(bmp_crop(&crop, 2, 1, 1, 1, &crop) == BMP_OK);
    assert(crop.width == 1 && crop.height == 1 && crop.pixels[0] == image.pixels[9]);
    bmp_image_free(&crop);
    const uint8_t expected4[] = {9, 7, 8, 9, 8, 8, 9, 8, 9, 8};
    for (size_t i = 0; i < sizeof expected4; ++i)
        assert(image.pixels[i] == (0xff000000u | expected4[i]));
    for (uint8_t n = 1; n < 12; ++n) {
        rle4[34] = n;
        assert(bmp_decode(rle4, sizeof rle4, &image) == BMP_TRUNCATED);
    }
    rle4[34] = 12;
    rle4[67] = 0x13;
    assert(bmp_decode(rle4, sizeof rle4, &image) == BMP_INVALID_FILE);

    /* A delta skips pixels on both rows. End with EOL followed by EOB. */
    uint8_t rle8[] = {
        'B', 'M', [2] = 78, [10] = 62, [14] = 40, [18] = 6, [22] = 2,
        [26] = 1, [28] = 8, [30] = 1, [34] = 16, [46] = 2,
        [54] = 7, [58] = 8,
        [62] = 2, 1, 0, 2, 1, 1, 0, 3, 1, 0, 1, 0, 0, 0, 0, 1
    };
    assert(bmp_decode(rle8, sizeof rle8, &image) == BMP_OK);
    const uint8_t expected8[] = {7, 7, 7, 8, 7, 8, 8, 8, 7, 7, 7, 7};
    for (size_t i = 0; i < sizeof expected8; ++i)
        assert(image.pixels[i] == (0xff000000u | expected8[i]));
    rle8[67] = 2;
    assert(bmp_decode(rle8, sizeof rle8, &image) == BMP_INVALID_FILE);
    rle8[62] = 7;
    assert(bmp_decode(rle8, sizeof rle8, &image) == BMP_INVALID_FILE);
    assert(image.pixels[3] == 0xff000008);
    bmp_image_free(&image);
}

static void test_transforms(void)
{
    uint32_t pixels[] = {1, 2, 3, 4, 5, 6};
    BmpImage src = {3, 2, pixels}, dst = {0};
    const uint32_t expected[][6] = {
        {1, 2, 3, 4, 5, 6}, {4, 1, 5, 2, 6, 3},
        {6, 5, 4, 3, 2, 1}, {3, 6, 2, 5, 1, 4}
    };
    for (int i = 0; i < 4; ++i) {
        assert(bmp_rotate(&src, i * 90, &dst) == BMP_OK);
        assert(dst.width == (i % 2 ? 2u : 3u) && dst.height == (i % 2 ? 3u : 2u));
        for (int j = 0; j < 6; ++j)
            assert(dst.pixels[j] == expected[i][j]);
    }
    assert(bmp_rotate(&dst, 90, &dst) == BMP_OK);
    assert(bmp_flip(&dst, BMP_FLIP_HORIZONTAL, &dst) == BMP_OK);
    for (int i = 0; i < 6; ++i)
        assert(dst.pixels[i] == pixels[i / 3 * 3 + 2 - i % 3]);
    assert(bmp_flip(&src, BMP_FLIP_VERTICAL, &dst) == BMP_OK);
    for (int i = 0; i < 6; ++i)
        assert(dst.pixels[i] == pixels[(i + 3) % 6]);

    assert(bmp_resize(&src, 6, 4, BMP_RESIZE_NEAREST, &dst) == BMP_OK);
    for (int i = 0; i < 24; ++i)
        assert(dst.pixels[i] == pixels[i / 12 * 3 + (i % 6) / 2]);
    assert(bmp_resize(&dst, 3, 2, BMP_RESIZE_NEAREST, &dst) == BMP_OK);
    for (int i = 0; i < 6; ++i)
        assert(dst.pixels[i] == pixels[i]);

    uint32_t colors[] = {0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffffff};
    BmpImage square = {2, 2, colors};
    assert(bmp_resize(&square, 1, 1, BMP_RESIZE_BILINEAR, &dst) == BMP_OK);
    assert(dst.pixels[0] == 0xff808080);
    uint32_t edge[] = {0x00ff0000, 0xff0000ff};
    BmpImage line = {2, 1, edge};
    assert(bmp_resize(&line, 3, 1, BMP_RESIZE_BILINEAR, &dst) == BMP_OK);
    assert(dst.pixels[0] == edge[0] && dst.pixels[1] == 0x800000ff && dst.pixels[2] == edge[1]);

    uint32_t *saved = dst.pixels;
    assert(bmp_rotate(&dst, 45, &dst) == BMP_INVALID_ARGUMENT);
    assert(bmp_flip(&dst, (BmpFlipDirection)99, &dst) == BMP_INVALID_ARGUMENT);
    assert(bmp_resize(&dst, 0, 1, BMP_RESIZE_NEAREST, &dst) == BMP_INVALID_ARGUMENT);
    assert(bmp_resize(&dst, UINT32_MAX, 2, BMP_RESIZE_BILINEAR, &dst) == BMP_TOO_LARGE);
    assert(dst.pixels == saved && dst.width == 3 && dst.height == 1);
    bmp_image_free(&dst);
}

int main(void)
{
    test_transforms();
    test_rle();
    /* Two one-pixel rows, each padded to four bytes. */
    uint8_t bmp[70] = {
        'B', 'M', [2] = 70, [10] = 62, [14] = 40, [18] = 1, [22] = 2,
        [26] = 1, [28] = 8, [34] = 8, [38] = 0xc4, 0x0e, [46] = 2,
        [54] = 0x11, 0x22, 0x33, 0, 0x44, 0x55, 0x66, 0,
        [62] = 1, 99, 99, 99, 0, 99, 99, 99
    };
    BmpMetadata m;
    assert(bmp_read_metadata(bmp, 53, &m) == BMP_TRUNCATED);
    assert(bmp_read_metadata(bmp, 54, &m) == BMP_OK);
    assert(m.width == 1 && m.height == 2 && !m.top_down && m.bits_per_pixel == 8);
    assert(m.x_pixels_per_meter == 3780 && m.palette_entries == 2 && m.image_size == 8);

    BmpImage image = {0};
    assert(bmp_decode(bmp, sizeof bmp, &image) == BMP_OK);
    assert(image.pixels[0] == 0xff332211 && image.pixels[1] == 0xff665544);
    bmp[66] = 2;
    assert(bmp_decode(bmp, sizeof bmp, &image) == BMP_INVALID_FILE);
    assert(image.pixels[0] == 0xff332211);
    bmp[46] = 0; /* Default 256-entry palette cannot fit. */
    assert(bmp_decode(bmp, sizeof bmp, &image) == BMP_INVALID_FILE);

    bmp[22] = 0xfe;
    bmp[23] = bmp[24] = bmp[25] = 0xff;
    bmp[28] = 24;
    assert(bmp_read_metadata(bmp, 54, &m) == BMP_OK && m.top_down && m.height == 2);
    assert(bmp_decode(bmp, sizeof bmp, &image) == BMP_OK);
    assert(image.pixels[0] == 0xff636301 && image.pixels[1] == 0xff636302);
    bmp[28] = 32;
    assert(bmp_decode(bmp, sizeof bmp, &image) == BMP_OK);
    assert(image.pixels[0] == 0xff636301 && image.pixels[1] == 0xff636302);

    uint8_t rgba[74] = {
        'B', 'M', [2] = 74, [10] = 70, [14] = 56, [18] = 1, [22] = 1,
        [26] = 1, [28] = 32, [30] = 3,
        [56] = 255, [59] = 255, [62] = 255, [69] = 255,
        [70] = 1, 2, 3, 128
    };
    assert(bmp_decode(rgba, sizeof rgba, &image) == BMP_OK);
    assert(bmp_crop(&image, 0, 0, 1, 1, &image) == BMP_OK);
    assert(image.pixels[0] == 0x80030201);
    for (size_t n = 0; n < sizeof rgba; ++n)
        assert(bmp_decode(rgba, n, &image) == BMP_TRUNCATED);
    rgba[56] = 0;
    assert(bmp_decode(rgba, sizeof rgba, &image) == BMP_UNSUPPORTED);
    bmp_image_free(&image);
    return 0;
}
