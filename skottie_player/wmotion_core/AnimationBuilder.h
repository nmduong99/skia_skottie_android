/*
 * wmotion core: the one place that configures skottie::Animation::Builder, so the device and the
 * host tool build a document identically.
 */

#ifndef WMOTION_CORE_ANIMATION_BUILDER_H
#define WMOTION_CORE_ANIMATION_BUILDER_H

#include "include/core/SkRefCnt.h"
#include "modules/skottie/include/Skottie.h"
#include "skottie_player/wmotion_core/LayerObserver.h"
#include "skottie_player/wmotion_core/Log.h"
#include "skottie_player/wmotion_core/Resources.h"
#include "skottie_player/wmotion_core/RuntimeHooks.h"

#include <cstddef>

namespace wmotion {

// |resources| may be null: only data: URIs in the document are then resolved.
// |listener| may be null and is used only together with |resources|.
// Pass a fresh |hooks| per animation. Use it only after a successful build and while the
// animation is alive. CPU jobs retain it for slot edits and markers.
// Returns null when Skottie builds no animation; the reasons are in |log|.
sk_sp<skottie::Animation> BuildAnimation(const char json[], size_t size,
                                         sk_sp<Resources> resources,
                                         sk_sp<LogSink> log,
                                         sk_sp<LayerObserver> observer,
                                         ResourceLookupListener* listener = nullptr,
                                         sk_sp<RuntimeHooks> hooks = nullptr);

}  // namespace wmotion

#endif  // WMOTION_CORE_ANIMATION_BUILDER_H
