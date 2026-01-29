package com.dw.skottie.gl

import android.content.Context
import android.opengl.GLES30
import android.os.SystemClock
import android.util.Log
import java.nio.ByteBuffer
import javax.microedition.khronos.egl.EGLConfig
import kotlin.math.max
import kotlin.math.min

internal class SkottieGLRenderer(
    private val appContext: Context,
) : GlFrameBufferObjectRenderer() {
    private var engine: Long = 0L
    private var anim: Long = 0L

    private var viewW = 0
    private var viewH = 0

    private var playing = false
    private var startMs = 0L
    private var durationMs = 1L
    private var manualProgress: Float? = null
    private var pausedProgress: Float? = null

    private val skottieFbo = GlFramebufferObject()
    private val blit: BaseDrawer = BaseDrawer()

    override fun onSurfaceCreated(config: EGLConfig?) {
        engine = SkottieNative.nCreateEngine()
        blit.setup()
        startMs = SystemClock.uptimeMillis()
    }


    override fun onSurfaceChanged(width: Int, height: Int) {
        viewW = width
        viewH = height
        GLES30.glViewport(0, 0, width, height)
        blit.setFrameSize(width, height)
        skottieFbo.setup(width, height);

    }


    private var drawState = false
    override fun onDrawFrame(fbo1: GlFramebufferObject?) {
        // 1) compute progress
        val progress = manualProgress ?: run {
            if (!playing || durationMs <= 0) {
                // Return last paused progress if available
                pausedProgress ?: 0f
            } else {
                val t = (SystemClock.uptimeMillis() - startMs) % durationMs
                t.toFloat() / durationMs.toFloat()
            }
        }

        // 2) render skottie to offscreen fbo
        val fbo = fbo1 ?: return
        fbo.enable()

        GLES30.glViewport(0, 0, fbo.width, fbo.height)
        GLES30.glClear(GLES30.GL_COLOR_BUFFER_BIT or GLES30.GL_DEPTH_BUFFER_BIT)
        // Native will clear using backgroundColor we pass (opaque default)
        if (anim != 0L) {
            SkottieNative.nDrawFrameToCurrentFbo(
                anim,
                fbo.width,
                fbo.height,
//                0,
                fbo.fboName,
                /*wideColor*/ false,
                progress,
                /*backgroundColor*/ 0x00000000.toInt(),
                /*forceDraw*/ true
            ).also {
                if (it != drawState) {
                    drawState = it
                    Log.d("www", "nDrawFrameToCurrentFbo $it - $progress")
                }
            }
//            val bmp = BitmapUtils.openglContextConvertToBitmap(fbo.width, fbo.height)
//            bmp?.recycle()
        } else {
//            GLES30.glClearColor(0f, 0f, 0f, 1f)
//            GLES30.glClear(GLES30.GL_COLOR_BUFFER_BIT)
        }
//        fbo.unbind()

        // 3) (filters later) -> for now just blit to screen
//        GLES30.glBindFramebuffer(GLES30.GL_FRAMEBUFFER, 0)
//        GLES30.glViewport(0, 0, viewW, viewH)
//        GLES30.glDisable(GLES30.GL_BLEND)
//        GLES30.glClearColor(0f, 0f, 0f, 1f)
//        GLES30.glClear(GLES30.GL_COLOR_BUFFER_BIT)

//        blit.draw(fbo.texName, null)
    }


    fun setAnimation(jsonBytes: ByteBuffer, imgPathsJson: String?) {
        // destroy previous
        if (anim != 0L) {
            SkottieNative.nDeleteAnimation(anim)
            anim = 0L
        }

        if (engine == 0L) return

        val imgPaths = imgPathsJson ?: ""
//        anim = if (imgPathsJson.isNullOrEmpty()) {
//            SkottieNative.nCreateAnimation(engine, jsonBytes)
//        } else {
        anim = SkottieNative.nCreateAnimation2(engine, jsonBytes, imgPaths)
        Log.d("www", "nCreateAnimation2 $anim")
//        }
        durationMs = max(1L, SkottieNative.nGetDuration(anim))
        startMs = SystemClock.uptimeMillis()
        manualProgress = null
    }

    fun seek(progress: Float) {
        manualProgress = min(1f, max(0f, progress))
        // Clear paused progress when manually seeking
        pausedProgress = null
    }

    fun clearManualSeek() {
        if (playing && manualProgress != null) {
            // Convert manual progress to time-based tracking
            val currentProgress = manualProgress ?: 0f
            val elapsedMs = (currentProgress * durationMs).toLong()
            startMs = SystemClock.uptimeMillis() - elapsedMs
            manualProgress = null
        }
    }

    fun getDuration(): Long {
        return durationMs
    }

    fun getCurrentProgress(): Float {
        return manualProgress ?: run {
            if (!playing || durationMs <= 0) {
                pausedProgress ?: 0f
            } else {
                val t = (SystemClock.uptimeMillis() - startMs) % durationMs
                t.toFloat() / durationMs.toFloat()
            }
        }
    }

    fun setPlaying(value: Boolean) {
        if (playing == value) return

        if (!value && playing) {
            // Pausing: save current progress
            if (manualProgress == null && durationMs > 0) {
                val t = (SystemClock.uptimeMillis() - startMs) % durationMs
                pausedProgress = t.toFloat() / durationMs.toFloat()
            }
        } else if (value && !playing) {
            // Resuming: calculate new startMs to continue from paused position
            val resumeProgress = manualProgress ?: pausedProgress ?: 0f
            val elapsedMs = (resumeProgress * durationMs).toLong()
            startMs = SystemClock.uptimeMillis() - elapsedMs
            pausedProgress = null
        }

        playing = value
    }

    fun isPlaying(): Boolean {
        return playing
    }

    fun release() {
        skottieFbo.release()
        blit.release()

        if (anim != 0L) {
            SkottieNative.nDeleteAnimation(anim)
            anim = 0L
        }
        if (engine != 0L) {
            SkottieNative.nDeleteEngine(engine)
            engine = 0L
        }
    }
}