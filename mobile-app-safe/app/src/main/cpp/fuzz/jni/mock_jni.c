#include "mock_jni.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FAKE_ARRAY_MAGIC UINT32_C(0x4a4e4941)

enum { ARRAY_BYTE = 1, ARRAY_INT = 2 };

typedef struct {
    uint32_t magic;
    int kind;
    jsize length;
    void *data;
} FakeArray;

static struct JNINativeInterface_ jni_table;
static int initialized;
static int live_views;

static FakeArray *fake_array(jarray array)
{
    if (array == NULL) {
        fprintf(stderr, "mock JNI: NULL array\n");
        abort();
    }
    FakeArray *fake = (FakeArray *)(void *)array;
    if (fake->magic != FAKE_ARRAY_MAGIC) {
        fprintf(stderr, "mock JNI: invalid array\n");
        abort();
    }
    return fake;
}

static FakeArray *new_array(int kind, jsize length, size_t element_size)
{
    if (length < 0) {
        fprintf(stderr, "mock JNI: negative array length\n");
        abort();
    }
    FakeArray *fake = malloc(sizeof(*fake));
    if (fake == NULL)
        abort();
    fake->magic = FAKE_ARRAY_MAGIC;
    fake->kind = kind;
    fake->length = length;
    size_t count = (size_t)(length > 0 ? length : 1);
    fake->data = calloc(count, element_size);
    if (fake->data == NULL)
        abort();
    return fake;
}

static jsize JNICALL mock_GetArrayLength(JNIEnv *env, jarray array);
static jbyte *JNICALL mock_GetByteArrayElements(JNIEnv *env, jbyteArray array,
                                                jboolean *is_copy);
static void JNICALL mock_ReleaseByteArrayElements(JNIEnv *env,
                                                   jbyteArray array,
                                                   jbyte *elements,
                                                   jint mode);
static jint *JNICALL mock_GetIntArrayElements(JNIEnv *env, jintArray array,
                                              jboolean *is_copy);
static void JNICALL mock_ReleaseIntArrayElements(JNIEnv *env,
                                                 jintArray array,
                                                 jint *elements,
                                                 jint mode);
static jintArray JNICALL mock_NewIntArray(JNIEnv *env, jsize length);
static void JNICALL mock_SetIntArrayRegion(JNIEnv *env, jintArray array,
                                          jsize start, jsize length,
                                          const jint *buffer);

JNIEnv mock_jni_get_env(void)
{
    if (!initialized) {
        memset(&jni_table, 0, sizeof(jni_table));
        jni_table.GetArrayLength = mock_GetArrayLength;
        jni_table.GetByteArrayElements = mock_GetByteArrayElements;
        jni_table.ReleaseByteArrayElements = mock_ReleaseByteArrayElements;
        jni_table.GetIntArrayElements = mock_GetIntArrayElements;
        jni_table.ReleaseIntArrayElements = mock_ReleaseIntArrayElements;
        jni_table.NewIntArray = mock_NewIntArray;
        jni_table.SetIntArrayRegion = mock_SetIntArrayRegion;
        initialized = 1;
    }
    return &jni_table;
}

jbyteArray mock_jni_new_byte_array(const uint8_t *data, jsize length)
{
    FakeArray *fake = new_array(ARRAY_BYTE, length, sizeof(jbyte));
    if (data != NULL && length > 0)
        memcpy(fake->data, data, (size_t)length);
    return (jbyteArray)(void *)fake;
}

jintArray mock_jni_new_int_array(const jint *data, jsize length)
{
    FakeArray *fake = new_array(ARRAY_INT, length, sizeof(jint));
    if (data != NULL && length > 0)
        memcpy(fake->data, data, (size_t)length * sizeof(jint));
    return (jintArray)(void *)fake;
}

jintArray mock_jni_new_zero_int_array(jsize length)
{
    return (jintArray)(void *)new_array(ARRAY_INT, length, sizeof(jint));
}

void mock_jni_free_array(jarray array)
{
    if (array == NULL)
        return;
    FakeArray *fake = fake_array(array);
    free(fake->data);
    fake->magic = 0;
    free(fake);
}

jsize mock_jni_array_length(jarray array)
{
    return fake_array(array)->length;
}

void mock_jni_assert_no_live_views(void)
{
    if (live_views != 0) {
        fprintf(stderr, "mock JNI: elements were not released\n");
        abort();
    }
}

/* ---- JNI functions called by bmp_jni.c ---- */

static jsize JNICALL mock_GetArrayLength(JNIEnv *env, jarray array)
{
    (void)env;
    return fake_array(array)->length;
}

static jbyte *JNICALL mock_GetByteArrayElements(JNIEnv *env, jbyteArray array,
                                                jboolean *is_copy)
{
    (void)env;
    FakeArray *fake = fake_array(array);
    if (fake->kind != ARRAY_BYTE) {
        fprintf(stderr, "mock JNI: GetByteArrayElements on non-byte array\n");
        abort();
    }
    jbyte *copy = malloc((size_t)(fake->length > 0 ? fake->length : 1));
    if (copy == NULL)
        return NULL;
    if (fake->length > 0)
        memcpy(copy, fake->data, (size_t)fake->length);
    if (is_copy != NULL)
        *is_copy = JNI_TRUE;
    live_views++;
    return copy;
}

static void JNICALL mock_ReleaseByteArrayElements(JNIEnv *env,
                                                   jbyteArray array,
                                                   jbyte *elements,
                                                   jint mode)
{
    (void)env;
    FakeArray *fake = fake_array(array);
    if (mode != JNI_ABORT && fake->length > 0)
        memcpy(fake->data, elements, (size_t)fake->length);
    if (mode != JNI_COMMIT) {
        free(elements);
        live_views--;
    }
}

static jint *JNICALL mock_GetIntArrayElements(JNIEnv *env, jintArray array,
                                              jboolean *is_copy)
{
    (void)env;
    FakeArray *fake = fake_array(array);
    if (fake->kind != ARRAY_INT) {
        fprintf(stderr, "mock JNI: GetIntArrayElements on non-int array\n");
        abort();
    }
    size_t bytes = (size_t)(fake->length > 0 ? fake->length : 1) * sizeof(jint);
    jint *copy = malloc(bytes);
    if (copy == NULL)
        return NULL;
    if (fake->length > 0)
        memcpy(copy, fake->data, (size_t)fake->length * sizeof(jint));
    if (is_copy != NULL)
        *is_copy = JNI_TRUE;
    live_views++;
    return copy;
}

static void JNICALL mock_ReleaseIntArrayElements(JNIEnv *env,
                                                 jintArray array,
                                                 jint *elements,
                                                 jint mode)
{
    (void)env;
    FakeArray *fake = fake_array(array);
    if (mode != JNI_ABORT && fake->length > 0)
        memcpy(fake->data, elements, (size_t)fake->length * sizeof(jint));
    if (mode != JNI_COMMIT) {
        free(elements);
        live_views--;
    }
}

static jintArray JNICALL mock_NewIntArray(JNIEnv *env, jsize length)
{
    (void)env;
    return (jintArray)(void *)new_array(ARRAY_INT, length, sizeof(jint));
}

static void JNICALL mock_SetIntArrayRegion(JNIEnv *env, jintArray array,
                                          jsize start, jsize length,
                                          const jint *buffer)
{
    (void)env;
    FakeArray *fake = fake_array(array);
    if (fake->kind != ARRAY_INT) {
        fprintf(stderr, "mock JNI: SetIntArrayRegion on non-int array\n");
        abort();
    }
    if (start < 0 || length < 0 || start > fake->length ||
        length > fake->length - start) {
        fprintf(stderr,
                "mock JNI: SetIntArrayRegion out of bounds "
                "(start=%d length=%d array_length=%d)\n",
                (int)start, (int)length, (int)fake->length);
        abort();
    }
    if (length > 0)
        memcpy((jint *)fake->data + start, buffer,
               (size_t)length * sizeof(jint));
}
