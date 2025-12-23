package com.dw.skottie.gl;

import static android.opengl.GLES30.GL_FLOAT;

import android.content.res.Resources;
import android.graphics.PointF;
import android.opengl.GLES30;


import java.nio.FloatBuffer;
import java.util.HashMap;


public class BaseDrawer {
    public static final String DEFAULT_UNIFORM_SAMPLER = "sTexture";

    protected static final String DEFAULT_VERTEX_SHADER =
            "attribute highp vec4 aPosition;\n" +
                    "attribute highp vec4 aTextureCoord;\n" +
                    "varying highp vec2 vTextureCoord;\n" +
                    "void main() {\n" +
                    "gl_Position = aPosition;\n" +
                    "vTextureCoord = aTextureCoord.xy;\n" +
                    "}\n";

    protected static final String DEFAULT_FRAGMENT_SHADER =
            "precision mediump float;\n" +
                    "varying highp vec2 vTextureCoord;\n" +
                    "uniform lowp sampler2D sTexture;\n" +
                    "void main() {\n" +
                    "vec4 temp = texture2D(sTexture, vTextureCoord);\n" +
                    "gl_FragColor = temp;" +
//                    "gl_FragColor = vec4(1.0, 0.0, 0.0, 1.0);" +
                    "}\n";

    private static final float[] VERTICES_DATA = new float[]{

            -1.0f, 1.0f, 0.0f, 0.0f, 1.0f,
            1.0f, 1.0f, 0.0f, 1.0f, 1.0f,
            -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
            1.0f, -1.0f, 0.0f, 1.0f, 0.0f
    };

    public String filterName = "Default";

    private static final int FLOAT_SIZE_BYTES = 4;
    protected static final int VERTICES_DATA_POS_SIZE = 3;
    protected static final int VERTICES_DATA_UV_SIZE = 2;
    protected static final int VERTICES_DATA_STRIDE_BYTES = (VERTICES_DATA_POS_SIZE + VERTICES_DATA_UV_SIZE) * FLOAT_SIZE_BYTES;
    protected static final int VERTICES_DATA_POS_OFFSET = 0 * FLOAT_SIZE_BYTES;
    protected static final int VERTICES_DATA_UV_OFFSET = VERTICES_DATA_POS_OFFSET + VERTICES_DATA_POS_SIZE * FLOAT_SIZE_BYTES;

    private final String vertexShaderSource;
    private String fragmentShaderSource;

    private int program;

    private int vertexShader;
    private int fragmentShader;

    private int vertexBufferName;

    private final HashMap<String, Integer> handleMap = new HashMap<String, Integer>();


    public BaseDrawer() {
        this(DEFAULT_VERTEX_SHADER, DEFAULT_FRAGMENT_SHADER);
    }

    public BaseDrawer(final Resources res, final int vertexShaderSourceResId, final int fragmentShaderSourceResId) {
        this(res.getString(vertexShaderSourceResId), res.getString(fragmentShaderSourceResId));
    }

    public BaseDrawer(final String vertexShaderSource, final String fragmentShaderSource) {
        this.vertexShaderSource = vertexShaderSource;
        this.fragmentShaderSource = fragmentShaderSource;
    }


    public void setup() {
        release();
        vertexShader = EglUtils.loadShader(vertexShaderSource, GLES30.GL_VERTEX_SHADER);
        fragmentShader = EglUtils.loadShader(fragmentShaderSource, GLES30.GL_FRAGMENT_SHADER);
        program = EglUtils.createProgram(vertexShader, fragmentShader);
        vertexBufferName = EglUtils.createBuffer(VERTICES_DATA);

        getHandle("aPosition");
        getHandle("aTextureCoord");
        getHandle("sTexture");
    }

    public void setFragmentShaderSource(String fragmentShaderSource) {
        this.fragmentShaderSource = fragmentShaderSource;
    }


    public void setFrameSize(final int width, final int height) {

    }

    public void release() {
        GLES30.glDeleteProgram(program);
        program = 0;
        GLES30.glDeleteShader(vertexShader);
        vertexShader = 0;
        GLES30.glDeleteShader(fragmentShader);
        fragmentShader = 0;
        GLES30.glDeleteBuffers(1, new int[]{vertexBufferName}, 0);
        vertexBufferName = 0;

        handleMap.clear();
    }


    public void draw(final int texName, final GlFramebufferObject fbo) {
        useProgram();

        GLES30.glBindBuffer(GLES30.GL_ARRAY_BUFFER, vertexBufferName);
        GLES30.glEnableVertexAttribArray(getHandle("aPosition"));
        GLES30.glVertexAttribPointer(getHandle("aPosition"), VERTICES_DATA_POS_SIZE, GL_FLOAT, false, VERTICES_DATA_STRIDE_BYTES, VERTICES_DATA_POS_OFFSET);
        GLES30.glEnableVertexAttribArray(getHandle("aTextureCoord"));
        GLES30.glVertexAttribPointer(getHandle("aTextureCoord"), VERTICES_DATA_UV_SIZE, GL_FLOAT, false, VERTICES_DATA_STRIDE_BYTES, VERTICES_DATA_UV_OFFSET);

        GLES30.glActiveTexture(GLES30.GL_TEXTURE0);
        GLES30.glBindTexture(GLES30.GL_TEXTURE_2D, texName);
        GLES30.glUniform1i(getHandle("sTexture"), 0);

        onDraw();

        GLES30.glDrawArrays(GLES30.GL_TRIANGLE_STRIP, 0, 4);

        GLES30.glDisableVertexAttribArray(getHandle("aPosition"));
        GLES30.glDisableVertexAttribArray(getHandle("aTextureCoord"));
        GLES30.glBindTexture(GLES30.GL_TEXTURE_2D, 0);
        GLES30.glBindBuffer(GLES30.GL_ARRAY_BUFFER, 0);
    }

    protected void onDraw() {
    }

    protected final void useProgram() {
        GLES30.glUseProgram(program);
    }

    protected final int getVertexBufferName() {
        return vertexBufferName;
    }

    protected final int getHandle(final String name) {
        final Integer value = handleMap.get(name);
        if (value != null) {
            return value;
        }

        int location = GLES30.glGetAttribLocation(program, name);
        if (location == -1) {
            location = GLES30.glGetUniformLocation(program, name);
        }
        if (location == -1) {
            throw new IllegalStateException("Could not get attrib or uniform location for " + name);
        }
        handleMap.put(name, location);
        return location;
    }

    protected void setPoint(final int location, final PointF point) {
        GLES30.glUniform2fv(location, 1, new float[]{point.x, point.y}, 0);
    }

    protected void setFloatVec3(final int location, final float[] arrayValue) {
        GLES30.glUniform3fv(location, 1, FloatBuffer.wrap(arrayValue));
    }

    protected void setFloat(final int location, final float floatValue) {
        GLES30.glUniform1f(location, floatValue);
    }
}
