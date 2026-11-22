// Standalone JNI smoke test, run under app_process with its own EGL pbuffer.
package com.dw.skottie.gl;

import android.opengl.*;
import static android.opengl.EGL14.*;
import java.io.*;
import java.nio.ByteBuffer;
import org.json.JSONObject;

class SkottieRuntimeNative {
    native long nCreateEngine();
    native long nCreateResources();
    native boolean nSetFont(long resources, String name, ByteBuffer bytes);
    native long nCreateAnimation(long engine, long resources, byte[] json);
    native boolean nDraw(long animation, int fbo, int w, int h, int stencil, double t, int background);
    native boolean nSetLayerOpacity(long animation, String layer, float opacity);
    native boolean nSetLayerSkew(long animation, String layer, float skew, float axis);
    native boolean nSetSlotTextValue(long animation, String id, String json);
    native String nGetSlotValue(long animation, String type, String id);
    native boolean nSetSystemFontFallback(long resources, boolean enabled);
    native boolean nMeasureTextWithAscent(long resources, String name, String text, float size,
            float height, float width, float boxHeight, int align, int resize, float ascent, float[] out);
    native void nDeleteAnimation(long animation);
    native void nDeleteResources(long resources);
    native void nDeleteEngine(long engine);
}

public class H40DeviceProbe {
    static void check(boolean value, String label) {
        if (!value) throw new AssertionError(label);
    }

    static byte[] read(String file) throws IOException {
        try (DataInputStream in = new DataInputStream(new FileInputStream(file))) {
            byte[] bytes = new byte[(int)new File(file).length()];
            in.readFully(bytes);
            return bytes;
        }
    }

    static byte[] frame(SkottieRuntimeNative api, long animation) {
        check(api.nDraw(animation, 0, 128, 96, 0, 0.5, 0xff000000), "draw");
        ByteBuffer pixels = ByteBuffer.allocateDirect(128 * 96 * 4);
        GLES20.glReadPixels(0, 0, 128, 96, GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, pixels);
        byte[] data = new byte[pixels.capacity()];
        pixels.get(data);
        return data;
    }

    public static void main(String[] args) throws Exception {
        String dir = args[0] + "/";
        System.load(dir + "libskottie_android.so");
        EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        int[] result = new int[1];
        check(eglInitialize(display, result, 0, result, 0), "EGL display");
        EGLConfig[] configs = new EGLConfig[1];
        check(eglChooseConfig(display, new int[]{EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,
                EGL_ALPHA_SIZE,8,EGL_NONE}, 0, configs, 0, 1, result, 0) && result[0] == 1, "config");
        EGLContext context = eglCreateContext(display, configs[0], EGL_NO_CONTEXT,
                new int[]{EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE}, 0);
        EGLSurface surface = eglCreatePbufferSurface(display, configs[0],
                new int[]{EGL_WIDTH,128,EGL_HEIGHT,96,EGL_NONE}, 0);
        check(eglMakeCurrent(display, surface, surface, context), "pbuffer");
        SkottieRuntimeNative api = new SkottieRuntimeNative();
        long engine = api.nCreateEngine(), resources = api.nCreateResources();
        check(engine != 0 && resources != 0, "create");
        byte[] font = read(dir + "NotoSerif-Regular.ttf");
        ByteBuffer bytes = ByteBuffer.allocateDirect(font.length);
        bytes.put(font).rewind();
        check(api.nSetFont(resources, "serif", bytes), "register");
        float[] metrics = new float[7];
        for (boolean enabled : new boolean[]{true, false}) {
            if (!enabled) check(api.nSetSystemFontFallback(resources, false), "opt out");
            check(api.nMeasureTextWithAscent(resources, "serif", "A🎬", 24, 30, 118, 50,
                    0, 0, -18, metrics), "measure");
            check(metrics[6] == (enabled ? 0 : 1), "system emoji fallback " + metrics[6]);
        }
        byte[] json = read(dir + "runtime-hooks.json");
        long animation = api.nCreateAnimation(engine, resources, json);
        check(animation != 0, "animation");
        JSONObject text = new JSONObject(api.nGetSlotValue(animation, "text", "caption"));
        check(text.getDouble("ascent") == -12 && text.getString("fontName").equals("serif"), "read");
        check(api.nSetSlotTextValue(animation, "caption", "{\"fontSize\":24,\"text\":\"H40\"}"), "set");
        text = new JSONObject(api.nGetSlotValue(animation, "text", "caption"));
        check(text.getDouble("ascent") == -18 && text.getDouble("lineHeight") == 30, "scaled");
        byte[] original = frame(api, animation);
        check(api.nSetLayerSkew(animation, "Badge", 25, 0), "skew");
        byte[] skewed = frame(api, animation);
        check(!java.util.Arrays.equals(original, skewed), "skew pixels");
        check(api.nSetLayerSkew(animation, "Badge", 25, 90), "axis");
        check(!java.util.Arrays.equals(skewed, frame(api, animation)), "axis pixels");
        check(api.nSetLayerSkew(animation, "Badge", 0, 0), "restore transform");
        check(java.util.Arrays.equals(original, frame(api, animation)), "restored pixels");
        check(api.nSetSlotTextValue(animation, "caption",
                "{\"decorator\":{\"name\":\"lineHighlight\",\"color\":\"#FF00FF00\",\"padding\":2}}"), "highlight");
        check(java.util.Arrays.equals(original, frame(api, animation)), "skip unisolated");
        check(api.nSetLayerOpacity(animation, "Title", 0.8f), "isolate");
        byte[] isolated = frame(api, animation);
        check(api.nSetSlotTextValue(animation, "caption", "{\"decorator\":null}"), "remove decorator");
        check(!java.util.Arrays.equals(isolated, frame(api, animation)), "draw isolated");
        check(api.nSetSystemFontFallback(resources, true), "enable");
        api.nDeleteAnimation(animation);
        animation = api.nCreateAnimation(engine, resources, json);
        check(api.nSetSlotTextValue(animation, "caption", "{\"text\":\"😀\",\"fontSize\":30}"), "emoji");
        byte[] emoji = frame(api, animation);
        boolean hasColorGlyph = false;
        // Other fixture content is black or pure red. Look for yellow from the emoji font.
        for (int i = 0; i < emoji.length; i += 4) {
            int r = emoji[i] & 255, g = emoji[i+1] & 255, b = emoji[i+2] & 255;
            if (r > 100 && g > 60 && r > b + 50) hasColorGlyph = true;
        }
        check(hasColorGlyph, "color emoji pixels");
        api.nDeleteAnimation(animation);
        api.nDeleteResources(resources);
        api.nDeleteEngine(engine);
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(display, surface);
        eglDestroyContext(display, context);
        eglTerminate(display);
        System.out.println("PASS H40 JNI text/getter/ascent, Android emoji fallback and opt-out, skew/axis pixel readback");
    }
}
