#pragma once
#ifndef SKOTTIE_RENDERER_H
#define SKOTTIE_RENDERER_H
#include "EglConfig.h"


#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "modules/skresources/include/SkResources.h"

#include "src/utils/SkOSPath.h"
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

#define STENCIL_BUFFER_SIZE 8

class SkottieRenderer {
public:
	SkottieRenderer() {
	}
	~SkottieRenderer() {
	}
	void initAnimFromFile(const std::string& filePath);

	void onDraw();

	void setRenderEnv();

private:
	sk_sp<skottie::Animation> anim;
	
	int mWidth, mHeight;

};


#endif SKOTTIE_RENDERER_H