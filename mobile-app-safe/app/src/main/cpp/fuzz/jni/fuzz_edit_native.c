/* Fuzz editNative: build a valid [width, height, pixels...] Java int[]
   from the input bytes, then call one of the four edit operations. */
#include <jni.h>
#include <stdint.h>
#include <stdlib.h>

#include "mock_jni.h"

extern jintArray
Java_com_example_myapplication_data_BmpDecoder_editNative(
    JNIEnv *env, jobject decoder, jintArray frame, jint operation,
    jint a, jint b, jint c, jint d);

static uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 16)
        return 0;

    uint32_t width = 1 + (data[0] % 16);
    uint32_t height = 1 + (data[1] % 16);
    uint32_t pixel_count = width * height;
    jsize frame_length = (jsize)(2 + pixel_count);

    jint *frame_data = malloc((size_t)frame_length * sizeof(*frame_data));
    if (frame_data == NULL)
        return 0;
    frame_data[0] = (jint)width;
    frame_data[1] = (jint)height;

    uint32_t state = read_u32(data + 11);
    if (state == 0)
        state = UINT32_C(0x9e3779b9);
    for (uint32_t i = 0; i < pixel_count; ++i)
        frame_data[2 + i] = (jint)next_random(&state);

    unsigned operation = 1 + (data[2] % 4);
    uint32_t u0 = read_u16(data + 3);
    uint32_t u1 = read_u16(data + 5);
    uint32_t u2 = read_u16(data + 7);
    uint32_t u3 = read_u16(data + 9);
    jint a = 0, b = 0, c = 0, d = 0;

    switch (operation) {
    case 1: /* crop */
        a = (jint)(u0 % (width + 1));
        b = (jint)(u1 % (height + 1));
        c = (jint)(1 + u2 % width);
        d = (jint)(1 + u3 % height);
        break;
    case 2: /* resize */
        a = (jint)(1 + u0 % 64);
        b = (jint)(1 + u1 % 64);
        c = (data[7] & 2) ? 7 : (jint)(data[7] & 1);
        break;
    case 3: /* rotate */
        a = (data[3] & 0x80) ? (jint)(int8_t)data[3]
                             : (jint)(data[3] & 3) * 90;
        break;
    case 4: /* flip */
        a = (data[3] & 0x80) ? 2 : (jint)(data[3] & 1);
        break;
    }

    JNIEnv env = mock_jni_get_env();
    jintArray frame = mock_jni_new_int_array(frame_data, frame_length);
    free(frame_data);

    jintArray result = Java_com_example_myapplication_data_BmpDecoder_editNative(
        &env, NULL, frame, (jint)operation, a, b, c, d);

    if (result != NULL) {
        if (mock_jni_array_length(result) < 2)
            __builtin_trap();
        mock_jni_free_array(result);
    }

    mock_jni_free_array(frame);
    mock_jni_assert_no_live_views();
    return 0;
}
