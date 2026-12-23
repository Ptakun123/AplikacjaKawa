#include <jni.h>
#include "bmp_decoder.h"

/* Each frame is [width, height, ...ARGB]. No native allocations survive a call. */
static jintArray take_frame(JNIEnv *env, BmpImage *image)
{
    jsize count = (jsize)(image->width * image->height);
    jint dimensions[] = {(jint)image->width, (jint)image->height};
    jintArray result = (*env)->NewIntArray(env, count + 2);
    if (result) {
        (*env)->SetIntArrayRegion(env, result, 0, 2, dimensions);
        (*env)->SetIntArrayRegion(env, result, 2, count, (const jint *)image->pixels);
    }
    bmp_image_free(image);
    return result;
}

JNIEXPORT jintArray
Java_com_example_myapplication_data_BmpDecoder_decodeNative(
    JNIEnv *env, jobject decoder, jbyteArray bytes, jintArray metadata)
{
    (void)decoder;
    if (!bytes || !metadata || (*env)->GetArrayLength(env, metadata) != 13)
        return NULL;
    jsize size = (*env)->GetArrayLength(env, bytes);
    jbyte *data = (*env)->GetByteArrayElements(env, bytes, NULL);
    if (!data)
        return NULL;

    BmpImage image = {0};
    BmpMetadata m;
    BmpStatus status = bmp_read_metadata((const uint8_t *)data, size, &m);
    if (status == BMP_OK)
        status = bmp_decode((const uint8_t *)data, size, &image);
    (*env)->ReleaseByteArrayElements(env, bytes, data, JNI_ABORT);
    if (status != BMP_OK)
        return NULL;

    jint fields[] = {m.width, m.height, m.bits_per_pixel, m.compression, m.top_down,
                     m.file_size, m.dib_size, m.pixel_offset, m.image_size,
                     m.x_pixels_per_meter, m.y_pixels_per_meter, m.palette_entries,
                     m.important_colors};
    (*env)->SetIntArrayRegion(env, metadata, 0, 13, fields);
    return take_frame(env, &image);
}

JNIEXPORT jintArray
Java_com_example_myapplication_data_BmpDecoder_editNative(
    JNIEnv *env, jobject decoder, jintArray frame, jint operation,
    jint a, jint b, jint c, jint d)
{
    (void)decoder;
    if (!frame)
        return NULL;
    jsize length = (*env)->GetArrayLength(env, frame);
    if (length < 3)
        return NULL;
    jint *data = (*env)->GetIntArrayElements(env, frame, NULL);
    if (!data)
        return NULL;
    BmpImage output = {0};
    BmpStatus status = BMP_INVALID_ARGUMENT;
    if (data[0] > 0 && data[1] > 0 && (int64_t)data[0] * data[1] == length - 2) {
        BmpImage source = {(uint32_t)data[0], (uint32_t)data[1], (uint32_t *)(data + 2)};
        switch (operation) {
        case 1: status = bmp_crop(&source, a, b, c, d, &output); break;
        case 2: status = bmp_resize(&source, a, b, (BmpResizeMode)c, &output); break;
        case 3: status = bmp_rotate(&source, a, &output); break;
        case 4: status = bmp_flip(&source, (BmpFlipDirection)a, &output); break;
        }
    }
    (*env)->ReleaseIntArrayElements(env, frame, data, JNI_ABORT);
    return status == BMP_OK ? take_frame(env, &output) : NULL;
}
