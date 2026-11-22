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

    auto fallback = resources ? resources->fallback : nullptr;
    sk_sp<skresources::ResourceProvider> provider;
    if (resources) {
        auto runtimeProvider =
                sk_make_sp<RuntimeResourceProvider>(std::move(resources), log, listener);
        if (hooks)
            hooks->setProvider(runtimeProvider);
        provider = std::move(runtimeProvider);
    } else {
        provider = skresources::DataURIResourceProviderProxy::Make(
                nullptr, skresources::ImageDecodeStrategy::kPreDecode, FontManager());
    }

    skottie::Animation::Builder builder;
    auto animation = builder.setMarkerObserver(hooks)
                             .setFontManager(std::move(fallback))
                             .setResourceProvider(std::move(provider))
                             .setTextShapingFactory(sk_make_sp<SkShapers::HarfbuzzFactory>())
                             .setPropertyObserver(observer)
                             .setLogger(sk_make_sp<SkottieLogger>(log))
                             .make(json, size);
    if (animation && hooks) {
        auto slots = builder.getSlotManager();
        if (!slots->getSlotInfo().fTextSlotIDs.empty()) {
            hooks->configureHighlight(json, size, std::move(observer), std::move(log));
        }
        hooks->attach(*animation, std::move(slots));
    }
    return animation;
}

}  // namespace wmotion
