/*
 * wmotion core: property observer that collects the editable handles of each named layer.
 */

#ifndef WMOTION_CORE_LAYER_OBSERVER_H
#define WMOTION_CORE_LAYER_OBSERVER_H

#include "modules/skottie/include/SkottieProperty.h"
#include "skottie_player/wmotion_core/Log.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace wmotion {

struct LayerHandles {
    std::unique_ptr<skottie::TransformPropertyHandle> fTransform;
    std::unique_ptr<skottie::OpacityPropertyHandle>   fOpacity;
    std::unique_ptr<skottie::ColorPropertyHandle>     fColor;
    std::unique_ptr<skottie::TextPropertyHandle>      fText;
    bool                                              fDuplicateReported = false;
};

class LayerObserver final : public skottie::PropertyObserver {
public:
    explicit LayerObserver(sk_sp<LogSink> log) : fLog(std::move(log)) {}

    void onEnterNode(const char node_name[], NodeType node_type) override;
    void onLeavingNode(const char node_name[], NodeType node_type) override;

    // Transform and opacity count only when they belong to the layer itself, i.e. the innermost
    // open node is the layer (shape groups open their own OTHER node).
    void onTransformProperty(const char node_name[],
                             const LazyHandle<skottie::TransformPropertyHandle>& lazy) override;
    void onOpacityProperty(const char node_name[],
                           const LazyHandle<skottie::OpacityPropertyHandle>& lazy) override;

    // First color found anywhere inside the layer's content, effects excluded.
    void onColorProperty(const char node_name[],
                         const LazyHandle<skottie::ColorPropertyHandle>& lazy) override;
    void onTextProperty(const char node_name[],
                        const LazyHandle<skottie::TextPropertyHandle>& lazy) override;

    LayerHandles* find(const std::string& name);

    // Layer names in the order their first property was seen.
    const std::vector<std::string>& order() const { return fOrder; }

    // The kind letters a layer exposes, a subset of "TOCX" in that order; empty when unknown.
    std::string kinds(const std::string& name) const;

    // One "<letter>:<name>\n" line per handle, as nListEditableLayers returns.
    std::string describe() const;

private:
    struct Frame {
        NodeType    fType;
        std::string fName;
    };

    LayerHandles* layerNamed(const std::string& name);
    LayerHandles* ownLayer();
    LayerHandles* enclosingLayer();
    void reportDuplicate(LayerHandles* layer);

    const sk_sp<LogSink>                          fLog;
    std::vector<Frame>                            fStack;
    std::unordered_map<std::string, LayerHandles> fLayers;
    std::vector<std::string>                      fOrder;
};

}  // namespace wmotion

#endif  // WMOTION_CORE_LAYER_OBSERVER_H
