package com.example.myapplication.data

import android.graphics.Bitmap
import java.io.ByteArrayOutputStream
import java.io.InputStream

internal class BmpMetadata(fields: IntArray) {
    val width = fields[0]
    val height = fields[1]
    val bits = fields[2]
    val compression = when (fields[3]) {
        1 -> "RLE8"
        2 -> "RLE4"
        3 -> "BI_BITFIELDS"
        else -> "BI_RGB"
    }
    val topDown = fields[4] != 0
    val fileBytes = fields[5]
    val dibBytes = fields[6]
    val offset = fields[7]
    val imageBytes = fields[8].toUInt()
    val xPpm = fields[9]
    val yPpm = fields[10]
    val palette = fields[11]
    val importantColors = fields[12].toUInt()
}

internal class BmpFrame(val pixels: IntArray, val preview: Bitmap, val original: BmpMetadata) {
    val width = pixels[0]
    val height = pixels[1]
}

internal sealed interface BmpEdit {
    data class Crop(val x: Int, val y: Int, val width: Int, val height: Int) : BmpEdit
    data class Resize(val width: Int, val height: Int, val bilinear: Boolean) : BmpEdit
    data class Rotate(val degrees: Int) : BmpEdit
    data class Flip(val vertical: Boolean) : BmpEdit
}

internal object BmpDecoder {
    private const val MAX_FILE_BYTES = 64 * 1024 * 1024
    const val MAX_PIXELS = 16_777_216L
    private const val PREVIEW_EDGE = 1280
    private const val CROP = 1
    private const val RESIZE = 2
    private const val ROTATE = 3
    private const val FLIP = 4

    init {
        System.loadLibrary("bmp_decoder")
    }

    private fun readBytes(input: InputStream): ByteArray? {
        val bytes = ByteArrayOutputStream()
        val buffer = ByteArray(DEFAULT_BUFFER_SIZE)
        while (true) {
            val count = input.read(buffer)
            if (count < 0) break
            if (count > MAX_FILE_BYTES - bytes.size()) return null
            bytes.write(buffer, 0, count)
        }
        return bytes.toByteArray()
    }

    fun decode(input: InputStream): BmpFrame? {
        val fields = IntArray(13)
        val pixels = decodeNative(readBytes(input) ?: return null, fields) ?: return null
        return frame(pixels, BmpMetadata(fields))
    }

    fun edit(source: BmpFrame, edit: BmpEdit): BmpFrame? {
        val pixels = source.pixels
        val result = when (edit) {
            is BmpEdit.Crop -> editNative(pixels, CROP, edit.x, edit.y, edit.width, edit.height)
            is BmpEdit.Resize -> editNative(pixels, RESIZE, edit.width, edit.height, if (edit.bilinear) 1 else 0, 0)
            is BmpEdit.Rotate -> editNative(pixels, ROTATE, edit.degrees, 0, 0, 0)
            is BmpEdit.Flip -> editNative(pixels, FLIP, if (edit.vertical) 1 else 0, 0, 0, 0)
        } ?: return null
        return frame(result, source.original)
    }

    // Only downsample the display bitmap. Each edit uses the full-resolution frame.
    private fun frame(pixels: IntArray, metadata: BmpMetadata): BmpFrame? {
        val edge = maxOf(pixels[0], pixels[1])
        val display = if (edge > PREVIEW_EDGE) {
            fun scaled(n: Int) = (n.toLong() * PREVIEW_EDGE / edge).toInt().coerceAtLeast(1)
            editNative(pixels, RESIZE, scaled(pixels[0]), scaled(pixels[1]), 1, 0) ?: return null
        } else pixels
        val bitmap = Bitmap.createBitmap(display, 2, display[0], display[0], display[1], Bitmap.Config.ARGB_8888)
        return BmpFrame(pixels, bitmap, metadata)
    }

    private external fun decodeNative(bytes: ByteArray, metadata: IntArray): IntArray?
    private external fun editNative(frame: IntArray, operation: Int, a: Int, b: Int, c: Int, d: Int): IntArray?
}
