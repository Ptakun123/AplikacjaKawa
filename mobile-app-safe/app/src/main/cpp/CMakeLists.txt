cmake_minimum_required(VERSION 3.22.1)
project(bmp_decoder LANGUAGES C)

add_library(bmp_decoder SHARED
    bmp_decoder.c
    bmp_crop.c
    bmp_transform.c
    bmp_resize.c
    bmp_metadata.c
    bmp_rows.c
    bmp_rle.c
    bmp_jni.c
)
target_compile_features(bmp_decoder PRIVATE c_std_11)
