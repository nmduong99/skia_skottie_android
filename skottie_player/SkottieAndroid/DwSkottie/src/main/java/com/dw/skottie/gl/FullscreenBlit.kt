package com.dw.skottie.gl

import android.opengl.GLES30
import java.nio.ByteBuffer
import java.nio.ByteOrder

internal class FullscreenBlit {
    private val program: Int
    private val vao: IntArray = IntArray(1)

    init {
        val vs = """
            #version 300 es
            layout(location=0) in vec2 aPos;
            layout(location=1) in vec2 aUv;
            out vec2 vUv;
            void main() {
              vUv = aUv;
              gl_Position = vec4(aPos, 0.0, 1.0);
            }
        """.trimIndent()

        val fs = """
            #version 300 es
            precision mediump float;
            in vec2 vUv;
            layout(location=0) out vec4 outColor;
            uniform sampler2D uTex;
            void main() {
              outColor = texture(uTex, vUv);
            }
        """.trimIndent()

        val vsh = GLES30.glCreateShader(GLES30.GL_VERTEX_SHADER)
        GLES30.glShaderSource(vsh, vs)
        GLES30.glCompileShader(vsh)

        val fsh = GLES30.glCreateShader(GLES30.GL_FRAGMENT_SHADER)
        GLES30.glShaderSource(fsh, fs)
        GLES30.glCompileShader(fsh)

        program = GLES30.glCreateProgram()
        GLES30.glAttachShader(program, vsh)
        GLES30.glAttachShader(program, fsh)
        GLES30.glLinkProgram(program)
        GLES30.glDeleteShader(vsh)
        GLES30.glDeleteShader(fsh)

        // fullscreen quad (pos.xy, uv.xy) * 4 verts as triangle strip
        val data = floatArrayOf(
            -1f, -1f,  0f, 0f,
             1f, -1f,  1f, 0f,
            -1f,  1f,  0f, 1f,
             1f,  1f,  1f, 1f
        )
        val vbo = IntArray(1)
        GLES30.glGenBuffers(1, vbo, 0)

        GLES30.glGenVertexArrays(1, vao, 0)
        GLES30.glBindVertexArray(vao[0])
        GLES30.glBindBuffer(GLES30.GL_ARRAY_BUFFER, vbo[0])

        val bb = ByteBuffer.allocateDirect(data.size * 4).order(ByteOrder.nativeOrder())
        bb.asFloatBuffer().put(data).position(0)
        GLES30.glBufferData(GLES30.GL_ARRAY_BUFFER, data.size * 4, bb, GLES30.GL_STATIC_DRAW)

        GLES30.glEnableVertexAttribArray(0)
        GLES30.glVertexAttribPointer(0, 2, GLES30.GL_FLOAT, false, 16, 0)
        GLES30.glEnableVertexAttribArray(1)
        GLES30.glVertexAttribPointer(1, 2, GLES30.GL_FLOAT, false, 16, 8)

        GLES30.glBindBuffer(GLES30.GL_ARRAY_BUFFER, 0)
        GLES30.glBindVertexArray(0)
        GLES30.glDeleteBuffers(1, vbo, 0)
    }

    fun draw(texId: Int) {
        GLES30.glUseProgram(program)
        GLES30.glActiveTexture(GLES30.GL_TEXTURE0)
        GLES30.glBindTexture(GLES30.GL_TEXTURE_2D, texId)
        GLES30.glUniform1i(GLES30.glGetUniformLocation(program, "uTex"), 0)

        GLES30.glBindVertexArray(vao[0])
        GLES30.glDrawArrays(GLES30.GL_TRIANGLE_STRIP, 0, 4)
        GLES30.glBindVertexArray(0)

        GLES30.glBindTexture(GLES30.GL_TEXTURE_2D, 0)
        GLES30.glUseProgram(0)
    }

    fun release() {
        GLES30.glDeleteProgram(program)
        GLES30.glDeleteVertexArrays(1, vao, 0)
    }
}