package com.dw.skottie.gl

import android.graphics.Bitmap
import java.nio.ByteBuffer

object SkottieRuntimeNative {
    init { System.loadLibrary("skottie_android") }

    /** Contract version implemented by the loaded library. This document is version 1. */
    external fun nGetRuntimeVersion(): Int

    // ---- Engine: one Ganesh context bound to the GL context current on the calling thread ----
    external fun nCreateEngine(): Long
    /** Releases GPU resources. The owning GL context must be current. */
    external fun nDeleteEngine(engine: Long)
    /** For a lost or destroyed GL context: frees native memory without issuing any GL call. */
    external fun nAbandonEngine(engine: Long)
    external fun nSetResourceCacheLimit(engine: Long, bytes: Long)

    // ---- Resources: fonts and images shared by any number of animations ----
    external fun nCreateResources(): Long
    external fun nDeleteResources(resources: Long)
    /** Registers a font under a Lottie `fName`. [data] is a direct buffer holding a TTF/OTF file. */
    external fun nSetFont(resources: Long, fontName: String, data: ByteBuffer): Boolean
    /** Registers or replaces an image asset by Lottie asset id; pixels are copied. */
    external fun nSetImageBitmap(resources: Long, assetId: String, bitmap: Bitmap): Boolean
    /**
     * Registers or replaces an image asset backed by a caller-owned GL_TEXTURE_2D (RGBA8).
     * The texture is borrowed, never deleted by native code. Call again whenever its contents or
     * identity change. GL thread only.
     */
    external fun nSetImageTexture(
        resources: Long, engine: Long, assetId: String,
        textureId: Int, width: Int, height: Int,
        originTopLeft: Boolean, premultiplied: Boolean,
    ): Boolean
    external fun nRemoveImage(resources: Long, assetId: String)

    // ---- Animation ----
    /** [resources] may be 0. Returns 0 on failure; details through [nTakeLog] with handle 0. */
    external fun nCreateAnimation(engine: Long, resources: Long, json: ByteArray): Long
    external fun nDeleteAnimation(animation: Long)
    /** Fills [out] with: width, height, frame rate, in-point seconds, duration seconds. */
    external fun nGetInfo(animation: Long, out: FloatArray): Boolean
    /**
     * Seeks to [timeSeconds] from the in-point and renders, scaled to fill the target, into
     * [targetFbo]. [stencilBits] is the stencil depth actually attached to that FBO (0 if none).
     * Returns false when nothing was drawn.
     */
    external fun nDraw(
        animation: Long, targetFbo: Int, targetWidth: Int, targetHeight: Int,
        stencilBits: Int, timeSeconds: Double, clearColorArgb: Int,
    ): Boolean

    // ---- In-place edits, addressed by Lottie layer name ("nm") ----
    /** [values]: anchorX, anchorY, positionX, positionY, scaleX, scaleY (1 = 100%), rotationDeg. */
    external fun nSetLayerTransform(animation: Long, layerName: String, values: FloatArray): Boolean
    /** [opacity] in 0..1. */
    external fun nSetLayerOpacity(animation: Long, layerName: String, opacity: Float): Boolean
    /** Fill color of the first fill inside a shape layer. */
    external fun nSetLayerFillColor(animation: Long, layerName: String, argb: Int): Boolean
    /** Pass null [text] or NaN [fontSize] to keep the current value; [fillArgb] 0 keeps the fill. */
    external fun nSetLayerText(
        animation: Long, layerName: String, text: String?, fontSize: Float, fillArgb: Int,
    ): Boolean
    /** Names of layers that accept edits, one per line, each prefixed `T:` transform, `O:` opacity,
     *  `C:` fill color or `X:` text, followed by the layer name. */
    external fun nListEditableLayers(animation: Long): String

    // ---- Text measurement with the same shaper the renderer uses ----
    /**
     * Shapes [text] as a paragraph in a [boxWidth] x [boxHeight] box. [align]: 0 start, 1 end,
     * 2 center. [resize]: 0 none, 2 downscale to fit (Skottie values). Fills [out] with:
     * left, top, right, bottom of the visual bounds relative to the box's top-left, applied scale,
     * line count, missing glyph count.
     */
    external fun nMeasureText(
        resources: Long, fontName: String, text: String,
        fontSize: Float, lineHeight: Float, boxWidth: Float, boxHeight: Float,
        align: Int, resize: Int, out: FloatArray,
    ): Boolean

    /** Returns and clears accumulated messages for [handle] (animation, or 0 for global). */
    external fun nTakeLog(handle: Long): String
}
