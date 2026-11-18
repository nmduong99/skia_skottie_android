#ifndef WMOTION_EGL_CONTEXT_H
#define WMOTION_EGL_CONTEXT_H

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include <memory>
#include <string>

namespace wmr {

// EGLDevice + a tiny pbuffer, with no display-server connection. Creation and destruction
// must happen on the same thread. A hardware device is mandatory; never fall back to raster.
class EglContext {
public:
    using Proc = void (*)();
    static std::unique_ptr<EglContext> Make(std::string* error);
    ~EglContext();
    EglContext(const EglContext&) = delete;
    EglContext& operator=(const EglContext&) = delete;
    Proc proc(const char* name) const;
    const std::string& renderer() const { return fRenderer; }

private:
    EglContext() = default;
    bool load(std::string* error);
    bool open(EGLDeviceEXT device, std::string* error);
    void closeDevice();
    void* fLibrary = nullptr;
    EGLDisplay fDisplay = EGL_NO_DISPLAY;
    EGLSurface fSurface = EGL_NO_SURFACE;
    EGLContext fContext = EGL_NO_CONTEXT;
    std::string fRenderer;

    PFNEGLGETPROCADDRESSPROC fGetProcAddress = nullptr;
    PFNEGLINITIALIZEPROC fInitialize = nullptr;
    PFNEGLCHOOSECONFIGPROC fChooseConfig = nullptr;
    PFNEGLBINDAPIPROC fBindAPI = nullptr;
    PFNEGLCREATEPBUFFERSURFACEPROC fCreatePbufferSurface = nullptr;
    PFNEGLCREATECONTEXTPROC fCreateContext = nullptr;
    PFNEGLMAKECURRENTPROC fMakeCurrent = nullptr;
    PFNEGLDESTROYCONTEXTPROC fDestroyContext = nullptr;
    PFNEGLDESTROYSURFACEPROC fDestroySurface = nullptr;
    PFNEGLTERMINATEPROC fTerminate = nullptr;
    PFNEGLQUERYDEVICESEXTPROC fQueryDevices = nullptr;
    PFNEGLGETPLATFORMDISPLAYEXTPROC fGetPlatformDisplay = nullptr;
    PFNEGLQUERYDEVICESTRINGEXTPROC fQueryDeviceString = nullptr;
};

}  // namespace wmr
#endif
