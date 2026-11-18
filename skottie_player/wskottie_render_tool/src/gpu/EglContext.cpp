#include "skottie_player/wskottie_render_tool/src/gpu/EglContext.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <vector>

namespace wmr {

bool EglContext::load(std::string* error) {
    fLibrary = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!fLibrary) {
        *error = std::string("cannot load libEGL.so.1: ") + dlerror();
        return false;
    }
#define LOAD(name) \
    f##name = reinterpret_cast<decltype(f##name)>(dlsym(fLibrary, "egl" #name)); \
    if (!f##name) { *error = "missing EGL entry egl" #name; return false; }
    LOAD(GetProcAddress)
    LOAD(Initialize)
    LOAD(ChooseConfig)
    LOAD(BindAPI)
    LOAD(CreatePbufferSurface)
    LOAD(CreateContext)
    LOAD(MakeCurrent)
    LOAD(DestroyContext)
    LOAD(DestroySurface)
    LOAD(Terminate)
#undef LOAD
    fQueryDevices = reinterpret_cast<PFNEGLQUERYDEVICESEXTPROC>(proc("eglQueryDevicesEXT"));
    fGetPlatformDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(
            proc("eglGetPlatformDisplayEXT"));
    fQueryDeviceString = reinterpret_cast<PFNEGLQUERYDEVICESTRINGEXTPROC>(
            proc("eglQueryDeviceStringEXT"));
    if (!fQueryDevices || !fGetPlatformDisplay || !fQueryDeviceString) {
        *error = "EGLDevice enumeration/platform extensions are unavailable";
        return false;
    }
    return true;
}

EglContext::Proc EglContext::proc(const char* name) const {
    return reinterpret_cast<Proc>(fGetProcAddress(name));
}

bool EglContext::open(EGLDeviceEXT device, std::string* error) {
    const char* extensions = fQueryDeviceString(device, EGL_EXTENSIONS);
    if (extensions && strstr(extensions, "EGL_MESA_device_software")) {
        *error = "software EGL device rejected";
        return false;
    }
    fDisplay = fGetPlatformDisplay(EGL_PLATFORM_DEVICE_EXT, device, nullptr);
    EGLint major = 0, minor = 0;
    if (fDisplay == EGL_NO_DISPLAY || !fInitialize(fDisplay, &major, &minor)) {
        *error = "EGL device cannot initialize (check device access and graphics driver)";
        return false;
    }
    const EGLint attributes[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
                                 EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
                                 EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
                                 EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config = nullptr;
    EGLint count = 0;
    if (!fChooseConfig(fDisplay, attributes, &config, 1, &count) || !count ||
        !fBindAPI(EGL_OPENGL_API)) {
        *error = "no EGL OpenGL RGBA8 pbuffer configuration";
        return false;
    }
    const EGLint size[] = {EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE};
    fSurface = fCreatePbufferSurface(fDisplay, config, size);
    const EGLint contextAttributes[] = {EGL_NONE};
    fContext = fCreateContext(fDisplay, config, EGL_NO_CONTEXT, contextAttributes);
    if (fSurface == EGL_NO_SURFACE || fContext == EGL_NO_CONTEXT ||
        !fMakeCurrent(fDisplay, fSurface, fSurface, fContext)) {
        *error = "cannot create or make current an EGL OpenGL context";
        return false;
    }
    using GetString = const unsigned char* (*)(unsigned);
    auto getString = reinterpret_cast<GetString>(proc("glGetString"));
    const auto* renderer = getString ? getString(0x1F01 /* GL_RENDERER */) : nullptr;
    if (!renderer) { *error = "OpenGL renderer identity is unavailable"; return false; }
    fRenderer = reinterpret_cast<const char*>(renderer);
    auto lower = fRenderer;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    for (const char* software : {"llvmpipe", "softpipe", "swrast", "software"}) {
        if (lower.find(software) != std::string::npos) {
            *error = "software OpenGL renderer rejected: " + fRenderer;
            return false;
        }
    }
    const char* wanted = std::getenv("WMOTION_GPU_RENDERER");
    if (wanted && *wanted && fRenderer.find(wanted) == std::string::npos) {
        *error = "renderer does not match WMOTION_GPU_RENDERER";
        return false;
    }
    return true;
}

std::unique_ptr<EglContext> EglContext::Make(std::string* error) {
    auto context = std::unique_ptr<EglContext>(new EglContext());
    if (!context->load(error)) return nullptr;
    EGLint count = 0;
    if (!context->fQueryDevices(0, nullptr, &count) || count <= 0) {
        *error = "no EGL devices available; GPU access is required";
        return nullptr;
    }
    std::vector<EGLDeviceEXT> devices(count);
    if (!context->fQueryDevices(count, devices.data(), &count)) {
        *error = "EGL device enumeration failed";
        return nullptr;
    }
    std::string failures;
    for (int i = 0; i < count; ++i) {
        if (context->open(devices[i], error)) return context;
        failures += "device " + std::to_string(i) + ": " + *error + "; ";
        context->closeDevice();
    }
    *error = "no matching hardware EGL renderer: " + failures;
    return nullptr;
}

void EglContext::closeDevice() {
    if (fDisplay != EGL_NO_DISPLAY) {
        if (fContext != EGL_NO_CONTEXT) {
            fMakeCurrent(fDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            fDestroyContext(fDisplay, fContext);
        }
        if (fSurface != EGL_NO_SURFACE) fDestroySurface(fDisplay, fSurface);
        fTerminate(fDisplay);
    }
    fDisplay = EGL_NO_DISPLAY;
    fSurface = EGL_NO_SURFACE;
    fContext = EGL_NO_CONTEXT;
}

EglContext::~EglContext() {
    closeDevice();
    if (fLibrary) dlclose(fLibrary);
}
}  // namespace wmr
