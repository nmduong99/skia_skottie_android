package com.dw.skottie.gl

import android.opengl.GLES30

internal class GlFbo(
    val width: Int,
    val height: Int,
    withDepthStencil: Boolean
) {
    val fboId: Int
    val colorTex: Int
    private val dsRbo: Int

    init {
        // Color texture
        val texIds = IntArray(1)
        GLES30.glGenTextures(1, texIds, 0)
        colorTex = texIds[0]
        GLES30.glBindTexture(GLES30.GL_TEXTURE_2D, colorTex)
        GLES30.glTexParameteri(GLES30.GL_TEXTURE_2D, GLES30.GL_TEXTURE_MIN_FILTER, GLES30.GL_LINEAR)
        GLES30.glTexParameteri(GLES30.GL_TEXTURE_2D, GLES30.GL_TEXTURE_MAG_FILTER, GLES30.GL_LINEAR)
        GLES30.glTexParameteri(GLES30.GL_TEXTURE_2D, GLES30.GL_TEXTURE_WRAP_S, GLES30.GL_CLAMP_TO_EDGE)
        GLES30.glTexParameteri(GLES30.GL_TEXTURE_2D, GLES30.GL_TEXTURE_WRAP_T, GLES30.GL_CLAMP_TO_EDGE)
        GLES30.glTexImage2D(
            GLES30.GL_TEXTURE_2D, 0, GLES30.GL_RGBA8,
            width, height, 0,
            GLES30.GL_RGBA, GLES30.GL_UNSIGNED_BYTE, null
        )
        GLES30.glBindTexture(GLES30.GL_TEXTURE_2D, 0)

        // FBO
        val fboIds = IntArray(1)
        GLES30.glGenFramebuffers(1, fboIds, 0)
        fboId = fboIds[0]
        GLES30.glBindFramebuffer(GLES30.GL_FRAMEBUFFER, fboId)
        GLES30.glFramebufferTexture2D(
            GLES30.GL_FRAMEBUFFER,
            GLES30.GL_COLOR_ATTACHMENT0,
            GLES30.GL_TEXTURE_2D,
            colorTex,
            0
        )

        if (withDepthStencil) {
            val rboIds = IntArray(1)
            GLES30.glGenRenderbuffers(1, rboIds, 0)
            dsRbo = rboIds[0]
            GLES30.glBindRenderbuffer(GLES30.GL_RENDERBUFFER, dsRbo)
            GLES30.glRenderbufferStorage(GLES30.GL_RENDERBUFFER, GLES30.GL_DEPTH24_STENCIL8, width, height)
            GLES30.glFramebufferRenderbuffer(
                GLES30.GL_FRAMEBUFFER,
                GLES30.GL_DEPTH_STENCIL_ATTACHMENT,
                GLES30.GL_RENDERBUFFER,
                dsRbo
            )
            GLES30.glBindRenderbuffer(GLES30.GL_RENDERBUFFER, 0)
        } else {
            dsRbo = 0
        }

        GLES30.glBindFramebuffer(GLES30.GL_FRAMEBUFFER, 0)
    }

    fun bind() {
        GLES30.glBindFramebuffer(GLES30.GL_FRAMEBUFFER, fboId)
    }

    fun unbind() {
        GLES30.glBindFramebuffer(GLES30.GL_FRAMEBUFFER, 0)
    }

    fun release() {
        if (dsRbo != 0) GLES30.glDeleteRenderbuffers(1, intArrayOf(dsRbo), 0)
        GLES30.glDeleteFramebuffers(1, intArrayOf(fboId), 0)
        GLES30.glDeleteTextures(1, intArrayOf(colorTex), 0)
    }
}