package com.dw.skottie.gl

import android.content.Context
import android.opengl.GLSurfaceView
import android.util.AttributeSet
import java.io.ByteArrayOutputStream
import java.io.FileInputStream
import java.io.IOException
import java.io.InputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.nio.channels.FileChannel

class SkottieGLSurfaceView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : GLSurfaceView(context, attrs) {

    private val renderer: SkottieGLRenderer

    init {
        setEGLContextClientVersion(3)
        // Opaque default; no setZOrderOnTop, no alpha config needed.
        renderer = SkottieGLRenderer(context.applicationContext)
        setRenderer(renderer)
        renderMode = RENDERMODE_CONTINUOUSLY // you can switch to WHEN_DIRTY later
    }

    fun setSource(inputStream: InputStream, imgPathsJson: String? = null) {
        val bytes = convertToByteBuffer(inputStream) ?: return
        queueEvent {
            renderer.setAnimation(bytes, imgPathsJson)
        }
        requestRender()
    }


    @Throws(IOException::class)
    private fun convertToByteBuffer(inputStream: InputStream): ByteBuffer? {
        if (inputStream is FileInputStream) {
            val fileChannel = inputStream.getChannel()
            return fileChannel.map(
                FileChannel.MapMode.READ_ONLY,
                fileChannel.position(), fileChannel.size()
            )
        }

        val byteStream = ByteArrayOutputStream()
        var tmpStorage = ByteArray(4096)
        var bytesRead: Int
        while ((inputStream.read(tmpStorage, 0, tmpStorage.size).also { bytesRead = it }) != -1) {
            byteStream.write(tmpStorage, 0, bytesRead)
        }

        byteStream.flush()
        tmpStorage = byteStream.toByteArray()

        val buffer = ByteBuffer.allocateDirect(tmpStorage.size)
        buffer.order(ByteOrder.nativeOrder())
        buffer.put(tmpStorage, 0, tmpStorage.size)
        return buffer.asReadOnlyBuffer()
    }

    fun seek(progress: Float) {
        queueEvent { renderer.seek(progress) }
        requestRender()
    }

    fun clearManualSeek() {
        queueEvent { renderer.clearManualSeek() }
    }

    fun getDuration(): Long {
        return renderer.getDuration()
    }

    fun getCurrentProgress(): Float {
        return renderer.getCurrentProgress()
    }

    fun isPlaying(): Boolean {
        return renderer.isPlaying()
    }

    fun play() {
        queueEvent { renderer.setPlaying(true) }
    }

    fun pause() {
        queueEvent { renderer.setPlaying(false) }
    }

    override fun onPause() {
        super.onPause()
        queueEvent { renderer.setPlaying(false) }
    }

    fun release() {
        queueEvent { renderer.release() }
    }
}