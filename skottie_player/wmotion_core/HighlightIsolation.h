#pragma once
#include "skottie_player/wmotion_core/LayerObserver.h"

namespace wmotion {
// Per animation. Decorators retain a weak reference, since a layer handle retains its text value.
class HighlightIsolation {
public:
    HighlightIsolation(const char*, size_t, sk_sp<LayerObserver>, sk_sp<LogSink>);
    bool isolated(const std::string& slot, const skottie::GlyphDecorator*) const;
    void skipped(const std::string& slot) const;

private:
    std::unordered_map<std::string, std::string> fLayers;
    sk_sp<LayerObserver> fObserver;
    sk_sp<LogSink> fLog;
};
}  // namespace wmotion
