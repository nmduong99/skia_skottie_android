#include "SkottieRenderer.h"

void SkottieRenderer::initAnimFromFile(const std::string& filePath)
{

	sk_sp<SkData> data(SkData::MakeFromFileName(filePath.c_str()));
	std::unique_ptr<SkStream> stream = SkMemoryStream::Make(data);

	auto fRs = 
	anim = skottie::Animation::Builder()
		//.setResourceProvider(skresources::DataURIResourceProviderProxy::Make(nullptr))

		.setResourceProvider(skresources::DataURIResourceProviderProxy::Make(skresources::FileResourceProvider::Make(
#ifdef _WIN32
			SkOSPath::Dirname("\\")
#else
			""
#endif
		)))
		.make(stream.get());
	
}

void SkottieRenderer::onDraw()
{
	sk_sp<const GrGLInterface> glInterface = GrGLMakeNativeInterface();

	GrContextOptions options;
	options.fDisableDistanceFieldPaths = true;
	sk_sp<GrDirectContext> dContext = GrDirectContexts::MakeGL(std::move(glInterface), options);
	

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
	auto backendRT = GrBackendRenderTargets::MakeGL(mWidth, mHeight, 0, STENCIL_BUFFER_SIZE, fboInfo);


	SkSurfaceProps props(0, kUnknown_SkPixelGeometry);

	sk_sp<SkSurface> renderTarget(SkSurfaces::WrapBackendRenderTarget(
		dContext.get(), backendRT, kBottomLeft_GrSurfaceOrigin, colorType, nullptr, &props));

	auto canvas = renderTarget->getCanvas();
	canvas->clear(0);

	SkAutoCanvasRestore acr(canvas, true);
	SkRect bounds = SkRect::MakeWH(mWidth, mHeight);
	sksg::InvalidationController ic;
	double dur = anim->duration();
	double curTime = 500;
	if (anim) {
		anim->seek(dur / (1000.0 * dur), &ic);
		anim->render(canvas, &bounds);
	}
	dContext->flushAndSubmit();

}
