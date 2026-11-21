#include "skottie_player/wmotion_core/AnimationBuilder.h"

#include "modules/skresources/include/SkResources.h"
#include "modules/skshaper/utils/FactoryHelpers.h"

#include <utility>

namespace wmotion {

sk_sp<skottie::Animation> BuildAnimation(const char json[], size_t size,
                                         sk_sp<Resources> resources,
                                         sk_sp<LogSink> log,
                                         sk_sp<LayerObserver> observer,
                                         ResourceLookupListener* listener,
                                         sk_sp<RuntimeHooks> hooks) {
    RegisterCodecsOnce();

    sk_sp<skresources::ResourceProvider> provider;
    if (resources) {
        provider = sk_make_sp<RuntimeResourceProvider>(std::move(resources), log, listener);
    } else {
        provider = skresources::DataURIResourceProviderProxy::Make(
                nullptr, skresources::ImageDecodeStrategy::kPreDecode, FontManager());
    }

    skottie::Animation::Builder builder;
    auto animation = builder.setMarkerObserver(hooks)
            .setResourceProvider(std::move(provider))
            .setTextShapingFactory(sk_make_sp<SkShapers::HarfbuzzFactory>())
            .setPropertyObserver(std::move(observer))
            .setLogger(sk_make_sp<SkottieLogger>(std::move(log)))
            .make(json, size);
    if (animation && hooks) hooks->attach(*animation, builder.getSlotManager());
    return animation;
}

}  // namespace wmotion
