package com.example.myapplication.data

import android.graphics.Bitmap
import java.io.ByteArrayOutputStream
import java.io.InputStream

internal object BmpDecoder {
    private const val MAX_FILE_BYTES = 64 * 1024 * 1024

    init {
        System.loadLibrary("bmp_decoder")
    }

    fun decode(input: InputStream): Bitmap? {
        val bytes = ByteArrayOutputStream()
        val buffer = ByteArray(DEFAULT_BUFFER_SIZE)
        while (true) {
            val count = input.read(buffer)
            if (count < 0) break
            if (count > MAX_FILE_BYTES - bytes.size()) return null
            bytes.write(buffer, 0, count)
        }

        // JNI returns width and height followed by the ARGB pixels.
        val decoded = decodeNative(bytes.toByteArray()) ?: return null
        val width = decoded[0]
        val height = decoded[1]
        return Bitmap.createBitmap(decoded, 2, width, width, height, Bitmap.Config.ARGB_8888)
    }

    private external fun decodeNative(bytes: ByteArray): IntArray?
}
