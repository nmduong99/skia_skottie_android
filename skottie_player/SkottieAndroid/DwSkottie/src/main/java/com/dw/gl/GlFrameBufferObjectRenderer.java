package com.dw.gl;

import static android.opengl.GLES20.GL_COLOR_BUFFER_BIT;
import static android.opengl.GLES20.GL_DEPTH_BUFFER_BIT;
import static android.opengl.GLES20.GL_FRAMEBUFFER;

import android.opengl.GLES20;
import android.opengl.GLSurfaceView;
import android.util.Log;


import java.util.LinkedList;
import java.util.Queue;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;


public abstract class GlFrameBufferObjectRenderer implements GLSurfaceView.Renderer {

    private GlFramebufferObject framebufferObject;
    private StoryBaseFilter normalShader;

    protected final Queue<Runnable> runOnDraw;


    protected GlFrameBufferObjectRenderer() {
        runOnDraw = new LinkedList<Runnable>();
    }


    @Override
    public final void onSurfaceCreated(final GL10 gl, final EGLConfig config) {
        framebufferObject = new GlFramebufferObject();
        normalShader = new StoryBaseFilter();
        normalShader.setup();
        onSurfaceCreated(config);
    }

    @Override
    public final void onSurfaceChanged(final GL10 gl, final int width, final int height) {
        synchronized (runOnDraw) {
            while (!runOnDraw.isEmpty()) {
                runOnDraw.poll().run();
            }
        }
        framebufferObject.setup(width, height);
        normalShader.setFrameSize(width, height);
        onSurfaceChanged(width, height);
        GLES20.glViewport(0, 0, framebufferObject.getWidth(), framebufferObject.getHeight());
//        if (BuildConfig.DEBUG) Log.d("dwww", "onSurfaceChanged 2222 " + framebufferObject.getWidth() + " x " + framebufferObject.getHeight());

    }

    @Override
    public final void onDrawFrame(final GL10 gl) {
        long startTime = System.currentTimeMillis();
        framebufferObject.enable();

        onDrawFrame(framebufferObject);

        GLES20.glBindFramebuffer(GL_FRAMEBUFFER, 0);

        GLES20.glViewport(0, 0, framebufferObject.getWidth(), framebufferObject.getHeight());
        GLES20.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        normalShader.draw(framebufferObject.getTexName(), null);

        if (false) {
//        if (BuildConfig.DEBUG) {
            long diff = (System.currentTimeMillis() - startTime);
            if (diff > 0L) {
                int fps = (int) (1000 / diff);
                if (fps < 45)
                    Log.d("wwwww", "fps = " + fps);
            }
        }
    }

    @Override
    protected void finalize() throws Throwable {

    }

    public abstract void onSurfaceCreated(EGLConfig config);

    public abstract void onSurfaceChanged(int width, int height);

    public abstract void onDrawFrame(GlFramebufferObject fbo);

}
