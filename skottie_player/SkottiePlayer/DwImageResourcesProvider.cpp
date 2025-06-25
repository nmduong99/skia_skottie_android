#include "DwImageResourcesProvider.h"
namespace skresources {


	static const char* decode_datauri(const char prefix[], const char uri[]) {
		if (true)
			return uri;
		// We only handle B64 encoded image dataURIs: data:image/<type>;base64,<data>
		// (https://en.wikipedia.org/wiki/Data_URI_scheme)
		static constexpr char kDataURIEncodingStr[] = ";base64,";

		const size_t prefixLen = strlen(prefix);
		if (strncmp(uri, prefix, prefixLen) != 0) {
			return nullptr;
		}

		const char* encoding = strstr(uri + prefixLen, kDataURIEncodingStr);
		if (!encoding) {
			return nullptr;
		}

		const char* b64Data = encoding + std::size(kDataURIEncodingStr) - 1;
		size_t b64DataLen = strlen(b64Data);
		size_t dataLen;
		return b64Data;
	}

	sk_sp<DwImageResourcesProvider> DwImageResourcesProvider::Make(ImageDecodeStrategy strat) {
#ifdef _WIN32
		auto base_dir = SkOSPath::Dirname("\\");
#else
		auto base_dir = SkOSPath::Dirname("/");
#endif
		return sk_isdir(base_dir.c_str()) ? sk_sp<DwImageResourcesProvider>(new DwImageResourcesProvider(
			std::move(base_dir), strat))
			: nullptr;
	}

	DwImageResourcesProvider::DwImageResourcesProvider(SkString base_dir, ImageDecodeStrategy strat)
		: fDir(std::move(base_dir)), fStrategy(strat) {}

	sk_sp<SkData> DwImageResourcesProvider::load(const char resource_path[],
		const char resource_name[]) const {
		//const auto full_dir  = SkOSPath::Join(fDir.c_str()    , resource_path),
		//const auto full_dir = SkOSPath::Join(fDir.c_str(), resource_path),
			//full_path = SkOSPath::Join(full_dir.c_str(), resource_name);
		SkDEBUGF("www resource %s full path: %s\n", resource_name, resource_path);
		return SkData::MakeFromFileName(resource_path);
	}

	sk_sp<ImageAsset> DwImageResourcesProvider::loadImageAsset(const char resource_path[],
		const char resource_name[],
		const char[]) const {

		//implement later
		auto resourceRefDecoded = decode_datauri("data:image/", resource_name);

		auto imgPaths = DwSkottieSingleton::getInstance().getImgPaths();
        SkDEBUGF("www scale loadImageAsset 1111\n");
		//
		auto data = this->load(imgPaths[resourceRefDecoded].c_str(), resource_name);
		//auto codec = SkAndroidCodec::MakeFromStream(SkFILEStream::MakeFromFile(imgPaths[resourceRefDecoded].c_str()));
  //      SkDEBUGF("www scale loadImageAsset 222\n");
  //      if (!codec) {
		//	return nullptr;  // Handle errors
		//}
  //      SkDEBUGF("www scale loadImageAsset 3333\n");
  //      auto data2 = downsample_image(codec.get(), 512, 512);
        SkDEBUGF("www scale loadImageAsset 4444\n");

		if (auto image = MultiFrameImageAsset::Make(data, fStrategy)) {
            SkDEBUGF("www scale loadImageAsset 5555\n");
			return std::move(image);
		}

#if defined(HAVE_VIDEO_DECODER)
		if (auto video = VideoAsset::Make(data)) {
			return std::move(video);
		}
#endif

		return nullptr;
	}


}