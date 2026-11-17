#include "skottie_player/wmotion_core/LayerObserver.h"

namespace wmotion {

void LayerObserver::onEnterNode(const char node_name[], NodeType node_type) {
    fStack.push_back({node_type, node_name ? node_name : ""});
}

void LayerObserver::onLeavingNode(const char /*node_name*/[], NodeType /*node_type*/) {
    if (!fStack.empty()) fStack.pop_back();
}

void LayerObserver::onTransformProperty(const char /*node_name*/[],
                                        const LazyHandle<skottie::TransformPropertyHandle>& lazy) {
    if (auto* layer = this->ownLayer()) {
        if (layer->fTransform) {
            this->reportDuplicate(layer);
        } else {
            layer->fTransform = lazy();
        }
    }
}

void LayerObserver::onOpacityProperty(const char /*node_name*/[],
                                      const LazyHandle<skottie::OpacityPropertyHandle>& lazy) {
    if (auto* layer = this->ownLayer()) {
        if (!layer->fOpacity) layer->fOpacity = lazy();
    }
}

void LayerObserver::onColorProperty(const char /*node_name*/[],
                                    const LazyHandle<skottie::ColorPropertyHandle>& lazy) {
    if (auto* layer = this->enclosingLayer()) {
        if (!layer->fColor) layer->fColor = lazy();
    }
}

void LayerObserver::onTextProperty(const char /*node_name*/[],
                                   const LazyHandle<skottie::TextPropertyHandle>& lazy) {
    if (auto* layer = this->enclosingLayer()) {
        if (!layer->fText) layer->fText = lazy();
    }
}

LayerHandles* LayerObserver::find(const std::string& name) {
    auto it = fLayers.find(name);
    return it == fLayers.end() ? nullptr : &it->second;
}

std::string LayerObserver::kinds(const std::string& name) const {
    std::string out;
    const auto it = fLayers.find(name);
    if (it == fLayers.end()) return out;
    const auto& layer = it->second;
    if (layer.fTransform) out.push_back('T');
    if (layer.fOpacity) out.push_back('O');
    if (layer.fColor) out.push_back('C');
    if (layer.fText) out.push_back('X');
    return out;
}

std::string LayerObserver::describe() const {
    std::string out;
    for (const auto& name : fOrder) {
        const auto it = fLayers.find(name);
        if (it == fLayers.end()) continue;
        const auto& layer = it->second;
        auto line = [&](const char* prefix) {
            out.append(prefix).append(name).push_back('\n');
        };
        if (layer.fTransform) line("T:");
        if (layer.fOpacity) line("O:");
        if (layer.fColor) line("C:");
        if (layer.fText) line("X:");
    }
    return out;
}

LayerHandles* LayerObserver::layerNamed(const std::string& name) {
    if (name.empty()) return nullptr;
    auto it = fLayers.find(name);
    if (it == fLayers.end()) {
        fOrder.push_back(name);
        it = fLayers.emplace(name, LayerHandles()).first;
    }
    return &it->second;
}

LayerHandles* LayerObserver::ownLayer() {
    if (fStack.empty() || fStack.back().fType != NodeType::LAYER) return nullptr;
    return this->layerNamed(fStack.back().fName);
}

LayerHandles* LayerObserver::enclosingLayer() {
    for (auto it = fStack.rbegin(); it != fStack.rend(); ++it) {
        if (it->fType == NodeType::EFFECT) return nullptr;
        if (it->fType == NodeType::LAYER) return this->layerNamed(it->fName);
    }
    return nullptr;
}

void LayerObserver::reportDuplicate(LayerHandles* layer) {
    if (layer->fDuplicateReported) return;
    layer->fDuplicateReported = true;
    fLog->runtimef("duplicate layer name '%s': edits act on the first occurrence",
                   fStack.back().fName.c_str());
}

}  // namespace wmotion
