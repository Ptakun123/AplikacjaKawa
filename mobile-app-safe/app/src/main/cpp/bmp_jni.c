#include <jni.h>

#include "bmp_decoder.h"

JNIEXPORT jintArray JNICALL
Java_com_example_myapplication_data_BmpDecoder_decodeNative(
    JNIEnv *env, jobject decoder, jbyteArray bytes)
{
    (void)decoder;
    jsize size = (*env)->GetArrayLength(env, bytes);
    jbyte *data = (*env)->GetByteArrayElements(env, bytes, NULL);
    if (data == NULL)
        return NULL;

    BmpImage image = {0};
    BmpStatus status = bmp_decode((const uint8_t *)data, (size_t)size, &image);
    (*env)->ReleaseByteArrayElements(env, bytes, data, JNI_ABORT);
    if (status != BMP_OK)
        return NULL;

    jsize pixel_count = (jsize)(image.width * image.height);
    jint dimensions[] = {(jint)image.width, (jint)image.height};
    jintArray result = (*env)->NewIntArray(env, pixel_count + 2);
    if (result != NULL) {
        (*env)->SetIntArrayRegion(env, result, 0, 2, dimensions);
        (*env)->SetIntArrayRegion(env, result, 2, pixel_count, (const jint *)image.pixels);
    }

    bmp_image_free(&image);
    return result;
}
