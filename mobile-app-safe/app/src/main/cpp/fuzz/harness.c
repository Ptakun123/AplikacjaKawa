#include <stddef.h>
#include <stdint.h>
#include "bmp_decoder.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    BmpImage image = {0};
    if (bmp_decode(data, size, &image) == BMP_OK)
        bmp_image_free(&image);
    return 0;
}
