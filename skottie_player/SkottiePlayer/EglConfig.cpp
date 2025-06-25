#include "EglConfig.h"
#include "logger.h"


static EGLint configAttribs[] = {
	EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
	EGL_RED_SIZE, 8,

	EGL_GREEN_SIZE, 8,
	EGL_BLUE_SIZE, 8,
	EGL_ALPHA_SIZE, 8,

	EGL_DEPTH_SIZE, 16,
	//  EGL_STENCIL_SIZE, 0,
    EGL_SAMPLE_BUFFERS, 1,
    EGL_SAMPLES, 4,
	EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
	EGL_NONE 
};

int EglConfig::checkEglError(const char* msg) {
    int error;
	
    if ((error = eglGetError()) != EGL_SUCCESS) {
        std::cout << "error " << std::endl;
        
    }
	return 0;
}

EGLint EglConfig::release_egl()
{
	LOG_INFO("release_egl \n");
    if (eglDpy != EGL_NO_DISPLAY) {
        eglMakeCurrent(eglDpy, EGL_NO_SURFACE, EGL_NO_SURFACE,
            EGL_NO_CONTEXT);

        if (eglCtx) {
            eglDestroyContext(eglDpy, eglCtx);
        }
        if (eglSurf) {
            eglDestroySurface(eglDpy, eglSurf);
        }
		//eglReleaseThread();
        //                EGL14.eglReleaseThread(); // fix me, crash on android 4.3

        if (eglDpy) {
            eglTerminate(eglDpy);
        }


        eglCtx = EGL_NO_CONTEXT;
        eglSurf = EGL_NO_SURFACE;
        eglDpy = EGL_NO_DISPLAY;
    }
    return 1;
}

int EglConfig::init_egl(void* nativeWindow, void* deviceContext, bool isExport, int mwin_Width, int mwin_Height)
{
	LOG_INFO("init_egl \n");

	//init EGL
	// 1. Initialize EGL
    if (deviceContext) {
        eglDpy = eglGetDisplay((!isExport) ? (EGLNativeDisplayType)deviceContext : EGL_DEFAULT_DISPLAY);
    }
    else {
        eglDpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    }
	
	if (eglDpy == EGL_NO_DISPLAY) { eglDpy = eglGetDisplay((EGLNativeDisplayType)EGL_DEFAULT_DISPLAY); }

	if (eglDpy == EGL_NO_DISPLAY)
		exit(-1);

	EGLint major, minor;

	EGLBoolean ret = eglInitialize(eglDpy, &major, &minor);
	//av_log(ctx, AV_LOG_DEBUG, "%d%d", major, minor);

	// 2. Select an appropriate configuration
	EGLint numConfigs;
	EGLint pbufferAttribs[] = {
		EGL_WIDTH,
		mwin_Width,
		EGL_HEIGHT,
		mwin_Height,
		EGL_NONE
	};
    if (isExport) configAttribs[1] = EGL_PBUFFER_BIT;
	eglChooseConfig(eglDpy, configAttribs, &eglCfg, 1, &numConfigs);
	checkEglError("eglCreateContext RGB888+recordable ES2");

	// 3. Create a surface
    if(isExport) eglSurf = eglCreatePbufferSurface(eglDpy, eglCfg, pbufferAttribs);
    else eglSurf = eglCreateWindowSurface(eglDpy, eglCfg, (EGLNativeWindowType)nativeWindow, NULL);

	checkEglError("eglCreateWindowSurface");

    // 4. Bind the API
    eglBindAPI(EGL_OPENGL_ES_API);
    // 5. Create a context and make it current
    EGLint attrib_list[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
                    EGL_NONE
    };
    eglCtx = eglCreateContext(eglDpy, eglCfg, EGL_NO_CONTEXT, attrib_list);

    checkEglError("eglCreateContext");
    eglMakeCurrent(eglDpy, (EGLSurface) eglSurf, (EGLSurface) eglSurf, eglCtx);

    return 0;
}
