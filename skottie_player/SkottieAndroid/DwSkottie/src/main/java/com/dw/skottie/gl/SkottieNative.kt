package com.dw.skottie.gl

import android.util.Log
import java.nio.ByteBuffer

@Suppress("KotlinJniMissingFunction")
internal object SkottieNative {
    init {
        System.loadLibrary("skottie_android")
        Log.i("www", "www Success to load libraries skottie_android")

    }

    external fun nCreateEngine(): Long
    external fun nDeleteEngine(enginePtr: Long)

    external fun nCreateAnimation(enginePtr: Long, jsonBytes: ByteArray): Long
    external fun nCreateAnimation2(enginePtr: Long, jsonBytes: ByteBuffer, imgPathsJson: String): Long
    external fun nDeleteAnimation(animPtr: Long)

    external fun nGetDuration(animPtr: Long): Long

    // Renders into the *currently bound GL framebuffer*.
    external fun nDrawFrameToCurrentFbo(
        animPtr: Long,
        width: Int,
        height: Int,
        fboId: Int,
        wideColorGamut: Boolean,
        progress: Float,
        backgroundColor: Int,
        forceDraw: Boolean
    ): Boolean
}