# Mock JNI fuzzing

This directory fuzzes the two exported functions in `cpp/bmp_jni.c` without a
JVM. `mock_jni.c` supplies a small fake `JNIEnv`; the targets build fake Java
arrays in memory and call the JNI functions directly.

Files:

- `mock_jni.h/.c` — fake JNI environment implementing the seven functions used
  by `bmp_jni.c`: `GetArrayLength`, `GetByteArrayElements`,
  `ReleaseByteArrayElements`, `GetIntArrayElements`,
  `ReleaseIntArrayElements`, `NewIntArray`, and `SetIntArrayRegion`.
- `fuzz_decode_native.c` — treats the fuzz bytes as the Java `byte[]` for
  `decodeNative`, with a 13-element metadata `int[]`.
- `fuzz_edit_native.c` — uses the first input bytes to build a valid
  `[width, height, pixels...]` `int[]`, picks one of the four edit operations,
  and calls `editNative`.
- `jni_include/` — `jni.h` and `jni_md.h` from OpenJDK 17, used for the exact
  JNI types and function-table layout.
- `build_jni_fuzz.sh` — compiles both harnesses with Clang, libFuzzer, ASan,
  and UBSan.

Build:

```sh
cpp/fuzz/jni/build_jni_fuzz.sh
```

Run decode fuzzing with the curated BMP seeds (copy them to a working corpus
first so the pristine seeds stay untouched):

```sh
cp -r cpp/fuzz/seeds_curated /tmp/jni_decode_work
mkdir -p /tmp/jni_decode_artifacts
cpp/fuzz/jni/jni_decode_harness /tmp/jni_decode_work \
  -max_total_time=600 -max_len=4096 -timeout=2 \
  -artifact_prefix=/tmp/jni_decode_artifacts/
```

Run edit fuzzing with any small seed corpus (the target interprets seed bytes
as operation parameters):

```sh
cp -r cpp/fuzz/seeds_curated /tmp/jni_edit_work
mkdir -p /tmp/jni_edit_artifacts
cpp/fuzz/jni/jni_edit_harness /tmp/jni_edit_work \
  -max_total_time=600 -max_len=4096 -timeout=2 \
  -artifact_prefix=/tmp/jni_edit_artifacts/
```

What the mock checks:

- Array accesses and `SetIntArrayRegion` bounds.
- Missing element releases via `mock_jni_assert_no_live_views()`.
- Use-after-release because array element copies are heap allocated and freed.
- ASan/UBSan catches native memory errors in `bmp_jni.c` and the BMP core.

It does not model a real JVM/ART (GC movement, Java exception propagation, or
VM-specific copy/direct behavior). For real-JVM semantics, use Jazzer or an
Android test later.
