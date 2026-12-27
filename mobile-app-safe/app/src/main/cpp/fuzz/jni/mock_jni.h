#ifndef MOCK_JNI_H
#define MOCK_JNI_H

#include <jni.h>
#include <stdint.h>

/* Return a JNIEnv whose table implements the small JNI subset used by
   bmp_jni.c. The returned value is passed to native methods as &env. */
JNIEnv mock_jni_get_env(void);

/* Create heap-owned fake Java arrays. */
jbyteArray mock_jni_new_byte_array(const uint8_t *data, jsize length);
jintArray mock_jni_new_int_array(const jint *data, jsize length);
jintArray mock_jni_new_zero_int_array(jsize length);

/* Free a fake Java array returned by NewIntArray or created above. */
void mock_jni_free_array(jarray array);

jsize mock_jni_array_length(jarray array);

/* Abort if Get*ArrayElements was called without a matching Release. */
void mock_jni_assert_no_live_views(void);

#endif
