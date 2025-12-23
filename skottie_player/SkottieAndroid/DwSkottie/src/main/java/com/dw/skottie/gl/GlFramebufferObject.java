package com.dw.skottie.gl;

import static android.opengl.GLES30.GL_CLAMP_TO_EDGE;
import static android.opengl.GLES30.GL_COLOR_ATTACHMENT0;
import static android.opengl.GLES30.GL_DEPTH_ATTACHMENT;
import static android.opengl.GLES30.GL_DEPTH_COMPONENT16;
import static android.opengl.GLES30.GL_FRAMEBUFFER;
import static android.opengl.GLES30.GL_FRAMEBUFFER_BINDING;
import static android.opengl.GLES30.GL_FRAMEBUFFER_COMPLETE;
import static android.opengl.GLES30.GL_LINEAR;
import static android.opengl.GLES30.GL_MAX_RENDERBUFFER_SIZE;
import static android.opengl.GLES30.GL_MAX_TEXTURE_SIZE;
import static android.opengl.GLES30.GL_NEAREST;
import static android.opengl.GLES30.GL_RENDERBUFFER;
import static android.opengl.GLES30.GL_RENDERBUFFER_BINDING;
import static android.opengl.GLES30.GL_RGBA;
import static android.opengl.GLES30.GL_RGBA8;
import static android.opengl.GLES30.GL_TEXTURE_2D;
import static android.opengl.GLES30.GL_TEXTURE_BINDING_2D;
import static android.opengl.GLES30.GL_TEXTURE_MAG_FILTER;
import static android.opengl.GLES30.GL_TEXTURE_MIN_FILTER;
import static android.opengl.GLES30.GL_TEXTURE_WRAP_S;
import static android.opengl.GLES30.GL_TEXTURE_WRAP_T;
import static android.opengl.GLES30.GL_UNSIGNED_BYTE;

import android.opengl.GLES30;


public class GlFramebufferObject {
    private int width;
    private int height;
    private int framebufferName;
    private int renderBufferName;
    private int texName;

    public int getWidth() {
        return width;
    }

    public int getHeight() {
        return height;
    }

    public int getTexName() {
        return texName;
    }
    public int getFboName() {
        return framebufferName;
    }
    // For GL_OES_packed_depth_stencil
    private static final int GL_DEPTH24_STENCIL8_OES = 0x88F0;
    private static final int GL_DEPTH_STENCIL_OES = 0x84F9;
    private static final int GL_STENCIL_ATTACHMENT = 0x8D20;
    public void setup(final int width, final int height) {
        final int[] args = new int[1];

        GLES30.glGetIntegerv(GL_MAX_TEXTURE_SIZE, args, 0);
        if (width > args[0] || height > args[0]) {
            throw new IllegalArgumentException("GL_MAX_TEXTURE_SIZE " + args[0]);
        }

        GLES30.glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, args, 0);
        if (width > args[0] || height > args[0]) {
            throw new IllegalArgumentException("GL_MAX_RENDERBUFFER_SIZE " + args[0]);
        }

        GLES30.glGetIntegerv(GL_FRAMEBUFFER_BINDING, args, 0);
        final int saveFramebuffer = args[0];
        GLES30.glGetIntegerv(GL_RENDERBUFFER_BINDING, args, 0);
        final int saveRenderbuffer = args[0];
        GLES30.glGetIntegerv(GL_TEXTURE_BINDING_2D, args, 0);
        final int saveTexName = args[0];

        release();

        try {
            this.width = width;
            this.height = height;

            GLES30.glGenFramebuffers(args.length, args, 0);
            framebufferName = args[0];
            GLES30.glBindFramebuffer(GL_FRAMEBUFFER, framebufferName);

            GLES30.glGenRenderbuffers(args.length, args, 0);
            renderBufferName = args[0];
            GLES30.glBindRenderbuffer(GL_RENDERBUFFER, renderBufferName);
            GLES30.glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
            GLES30.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, renderBufferName);

//            GLES30.glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8_OES, width, height);
//
//// Attach to BOTH depth and stencil
//            GLES30.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, renderBufferName);
//            GLES30.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, renderBufferName);


            GLES30.glGenTextures(args.length, args, 0);
            texName = args[0];
            GLES30.glBindTexture(GL_TEXTURE_2D, texName);

            setupSampler(GL_TEXTURE_2D, GL_LINEAR, GL_NEAREST);

            GLES30.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, null);
            GLES30.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texName, 0);

            final int status = GLES30.glCheckFramebufferStatus(GL_FRAMEBUFFER);
            if (status != GL_FRAMEBUFFER_COMPLETE) {
                throw new RuntimeException("Failed to initialize framebuffer object " + status);
            }
        } catch (final RuntimeException e) {
            release();
            throw e;
        }

        GLES30.glBindFramebuffer(GL_FRAMEBUFFER, saveFramebuffer);
        GLES30.glBindRenderbuffer(GL_RENDERBUFFER, saveRenderbuffer);
        GLES30.glBindTexture(GL_TEXTURE_2D, saveTexName);
    }

    public void release() {
        final int[] args = new int[1];
        args[0] = texName;
        GLES30.glDeleteTextures(args.length, args, 0);
        texName = 0;
        args[0] = renderBufferName;
        GLES30.glDeleteRenderbuffers(args.length, args, 0);
        renderBufferName = 0;
        args[0] = framebufferName;
        GLES30.glDeleteFramebuffers(args.length, args, 0);
        framebufferName = 0;
    }

    public void enable() {
        GLES30.glBindFramebuffer(GL_FRAMEBUFFER, framebufferName);
    }


    private static void setupSampler(final int target, final int mag, final int min) {
        GLES30.glTexParameterf(target, GL_TEXTURE_MAG_FILTER, mag);
        GLES30.glTexParameterf(target, GL_TEXTURE_MIN_FILTER, min);
        GLES30.glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        GLES30.glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

}
