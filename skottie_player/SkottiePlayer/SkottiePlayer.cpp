// SkottiePlayer.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>

#include <SDL.h>
#include <SDL_thread.h>

#include "SDL_syswm.h"
#include <iostream>


#include "EglConfig.h"
#include "src/utils/SkOSPath.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "modules/skresources/include/SkResources.h"

#include "include/gpu/GrBackendSurface.h"
#include "include/gpu/GrContextOptions.h"
#include "include/gpu/GrDirectContext.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"
#include "include/gpu/ganesh/gl/GrGLDirectContext.h"
#include "include/gpu/gl/GrGLInterface.h"
#include "include/gpu/gl/GrGLTypes.h"

#include "modules/skottie/include/Skottie.h"
#include "modules/sksg/include/SkSGInvalidationController.h"
#include "DwImageResourcesProvider.h"


#define PREVIEW_WIN_WIDTH 1000
#define PREVIEW_WIN_HEIGHT 1000
#define STENCIL_BUFFER_SIZE 8 
// static SDL_SysWMinfo wmInfo;
// static thd_thread _threadId;
// static thd_mutex _mutex;
// static bool isFrameAvail_global = false;
SDL_Window* window;
static SDL_SysWMinfo wmInfo;

sk_sp<GrDirectContext> dContext;
sk_sp <skottie::Animation> anim;
void createSDLWindow() {
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		std::cout << "SDL could not initialize! SDL_Error: %s\n" << SDL_GetError();
		exit(-1);
	}
	window = SDL_CreateWindow("Skottie Demo",
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		PREVIEW_WIN_WIDTH,
		PREVIEW_WIN_HEIGHT,
		SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
	if (window == NULL) {
		// In the case that the window could not be made...
		std::cout << "Could not create window: %s\n" << SDL_GetError();
		exit(-1);
	}

	SDL_VERSION(&wmInfo.version);
	SDL_GetWindowWMInfo(window, &wmInfo);
}

void destroySDLWindow() {
	if (window) {
		SDL_DestroyWindow(window);
		SDL_Quit();
	}
}

static std::string animPath = "C:/Users/DoubleW/Downloads/storymaker2/4.json";
static std::string animPath2 = "C:/Users/DoubleW/Downloads/storymaker2/4-noimage.json";
static std::string animPath3 = "C:/Users/DoubleW/Downloads/storymaker2/winter-03.json";
/*

D:/Dev/Assets_test/Image/5120x2880.jpg"
,"D:/Dev/Assets_test/Image/sample4.png"
,"D:/Dev/Assets_test/Image/test.png"
*/
const std::string imgInputs1 = R"([

"D:/Dev/Assets_test/Image/5120x2880.jpg"
,"D:/Dev/Assets_test/Image/sample4.png"
,"D:/Dev/Assets_test/Image/test.png"
,"D:/Dev/Assets_test/Image/sample.png"
])";

double curTime = 0.0;
EglConfig eglAttrib;

void testDraw() {

	auto start = std::chrono::steady_clock::now();

	SkColorType colorType;
	// setup surface for fbo0
	GrGLFramebufferInfo fboInfo;
	fboInfo.fFBOID = 0;
	if (false) {
		fboInfo.fFormat = 0x881A;
		colorType = kRGBA_F16_SkColorType;
	}
	else {
		fboInfo.fFormat = 0x8058;
		colorType = kN32_SkColorType;
	}
	fboInfo.fProtected = skgpu::Protected::kNo;
	auto backendRT = GrBackendRenderTargets::MakeGL(PREVIEW_WIN_WIDTH, PREVIEW_WIN_HEIGHT, 0, STENCIL_BUFFER_SIZE, fboInfo);
    GrDirectContexts::MakeGL(nullptr);
	SkSurfaceProps props(0, kUnknown_SkPixelGeometry);

	
	sk_sp<SkSurface> renderTarget(SkSurfaces::WrapBackendRenderTarget(
		dContext.get(), backendRT, kBottomLeft_GrSurfaceOrigin, colorType, nullptr, &props));

	auto canvas = renderTarget->getCanvas();
	canvas->clear(0);

	SkAutoCanvasRestore acr(canvas, true);
	SkRect bounds = SkRect::MakeWH(PREVIEW_WIN_WIDTH, PREVIEW_WIN_HEIGHT);
	sksg::InvalidationController ic;
	double dur = anim->duration();
	if (anim) {
		anim->seek(curTime / (1000.0 * dur), &ic);
		anim->render(canvas, &bounds);
	}
	dContext->flushAndSubmit();
	EGLBoolean status = eglSwapBuffers(eglAttrib.eglDpy, eglAttrib.eglSurf);
	auto end = std::chrono::steady_clock::now();

	auto time_spent = std::chrono::duration_cast<std::chrono::duration<double>>(end - start).count();
	printf("drawing: %.2f, fps = %.2f\n", curTime / 1000.0, 1.0 / time_spent);
}
void testSkia() {
	eglAttrib = EglConfig();
	eglAttrib.init_egl(wmInfo.info.win.window, wmInfo.info.win.hdc, false, PREVIEW_WIN_WIDTH, PREVIEW_WIN_HEIGHT);
	sk_sp<const GrGLInterface> glInterface = GrGLMakeNativeInterface();

	GrContextOptions options;
	options.fDisableDistanceFieldPaths = true;
	dContext = GrDirectContexts::MakeGL(std::move(glInterface), options);
	

	sk_sp<SkData> data(SkData::MakeFromFileName(animPath3.c_str()));
	std::unique_ptr<SkStream> stream = SkMemoryStream::Make(data);

	DwSkottieSingleton::getInstance().initImgList(imgInputs1);

	auto fRs2 = skresources::DwImageResourcesProvider::Make(skresources::ImageDecodeStrategy::kPreDecode);
	auto animBuilder = skottie::Animation::Builder()
		.setResourceProvider(fRs2);
	SkDEBUGF("fTotalLoadTimeMS %ld \n", animBuilder.getStats().fTotalLoadTimeMS);
	anim = animBuilder
		.make(stream.get());

	SkDEBUGF("fTotalLoadTimeMS 222 %.2f \n", animBuilder.getStats().fTotalLoadTimeMS / 1000.0);
}

int main(int argc, char* argv[]) {
	std::cout << "Hello World 111!\n";

	createSDLWindow();
	testSkia();
	bool loop = true;
	while (loop) {
		testDraw();
		curTime += 16;
		if (curTime > anim->duration() * 1000)
			curTime = 0;
        Sleep(16);
	}
	destroySDLWindow();

	return 0;
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
