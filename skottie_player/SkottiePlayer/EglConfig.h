#ifndef EGL_ATTRIB_H
#define EGL_ATTRIB_H

#include <EGL/egl.h>
#include <EGL/eglext.h>



#include <iostream>
class EglConfig 
{
public:
    EglConfig() {
        eglDpy = EGL_NO_DISPLAY;
        eglSurf = EGL_NO_SURFACE;
        eglCtx = EGL_NO_CONTEXT;
        eglCfg = { 0x0 };
    };
    ~EglConfig() {
        eglCtx = EGL_NO_CONTEXT;
        eglSurf = EGL_NO_SURFACE;
        eglDpy = EGL_NO_DISPLAY;
        eglCfg = { 0x0 };
    }

    EGLDisplay eglDpy;
    EGLConfig eglCfg;
    EGLSurface eglSurf;
    EGLContext eglCtx;

    EGLint init_egl(void* nativeWindow, void* deviceContext, bool isExport, int mwin_Width, int mwin_Height);
    
    EGLint release_egl();
private:
    EGLint checkEglError(const char* msg);
};

#endif // EGL_ATTRIB



