/* Fuzz decodeNative: treat the libFuzzer bytes as the Java byte[] argument. */
#include <jni.h>
#include <stddef.h>
#include <stdint.h>

#include "mock_jni.h"
#include "bmp_decoder.h"

extern jintArray
Java_com_example_myapplication_data_BmpDecoder_decodeNative(
    JNIEnv *env, jobject decoder, jbyteArray bytes, jintArray metadata);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size > INT32_MAX)
        return 0;

    JNIEnv env = mock_jni_get_env();
    jbyteArray bytes = mock_jni_new_byte_array(data, (jsize)size);
    jintArray metadata = mock_jni_new_zero_int_array(13);

    jintArray result = Java_com_example_myapplication_data_BmpDecoder_decodeNative(
        &env, NULL, bytes, metadata);

    if (result != NULL) {
        if (mock_jni_array_length(result) < 2)
            __builtin_trap();
        mock_jni_free_array(result);
    }

    mock_jni_free_array(bytes);
    mock_jni_free_array(metadata);
    mock_jni_assert_no_live_views();
    return 0;
}
