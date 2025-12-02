#include "document.h"

#include <algorithm>
#include <string>

namespace {
RGBA blankWhite() {
    return RGBA{255, 255, 255, 255};
}

RGBA blankTransparent() {
    return RGBA{255, 255, 255, 0};
}
} // namespace

Document::Document(int width, int height)
    : m_width(width), m_height(height) {
    ensureFrameExists();
}

Frame &Document::currentFrame() {
    ensureFrameExists();
    return m_frames[m_currentFrame];
}

const Frame &Document::currentFrame() const {
    return m_frames[m_currentFrame];
}

Layer &Document::currentLayer() {
    ensureFrameExists();
    Frame &frame = m_frames[m_currentFrame];
    if (m_currentLayer >= static_cast<int>(frame.layers.size())) {
        m_currentLayer = static_cast<int>(frame.layers.size()) - 1;
    }
    return frame.layers[m_currentLayer];
}

const Layer &Document::currentLayer() const {
    const Frame &frame = m_frames[m_currentFrame];
    return frame.layers[m_currentLayer];
}

std::vector<RGBA> &Document::currentLayerPixels() {
    return currentLayer().pixels;
}

const std::vector<RGBA> &Document::currentLayerPixels() const {
    return currentLayer().pixels;
}

int Document::layerCount() const {
    return static_cast<int>(currentFrame().layers.size());
}

int Document::addFrame(bool duplicateCurrent) {
    Frame newFrame = duplicateCurrent ? currentFrame() : makeBlankFrame();
    int insertPos = m_currentFrame + 1;
    m_frames.insert(m_frames.begin() + insertPos, newFrame);
    m_currentFrame = insertPos;
    m_currentLayer = std::min(m_currentLayer, static_cast<int>(newFrame.layers.size()) - 1);
    return m_currentFrame;
}

bool Document::deleteFrame(int index) {
    if (m_frames.size() <= 1 || index < 0 || index >= static_cast<int>(m_frames.size())) {
        return false;
    }
    m_frames.erase(m_frames.begin() + index);
    m_currentFrame = std::clamp(m_currentFrame, 0, static_cast<int>(m_frames.size()) - 1);
    m_currentLayer = std::clamp(m_currentLayer, 0, static_cast<int>(currentFrame().layers.size()) - 1);
    return true;
}

bool Document::setCurrentFrame(int index) {
    if (index < 0 || index >= static_cast<int>(m_frames.size())) {
        return false;
    }
    m_currentFrame = index;
    m_currentLayer = std::clamp(m_currentLayer, 0, static_cast<int>(currentFrame().layers.size()) - 1);
    return true;
}

bool Document::setCurrentLayer(int index) {
    Frame &frame = currentFrame();
    if (index < 0 || index >= static_cast<int>(frame.layers.size())) {
        return false;
    }
    m_currentLayer = index;
    return true;
}

int Document::addLayer(bool duplicateCurrent) {
    Frame &frame = currentFrame();
    Layer newLayer = duplicateCurrent ? frame.layers[m_currentLayer]
                                      : makeBlankLayer("Layer " + std::to_string(frame.layers.size() + 1),
                                                      RGBA{0, 0, 0, 0});
    int insertPos = m_currentLayer + 1;
    frame.layers.insert(frame.layers.begin() + insertPos, std::move(newLayer));
    m_currentLayer = insertPos;
    return m_currentLayer;
}

bool Document::deleteLayer(int index) {
    Frame &frame = currentFrame();
    if (frame.layers.size() <= 1 || index < 0 || index >= static_cast<int>(frame.layers.size())) {
        return false;
    }
    frame.layers.erase(frame.layers.begin() + index);
    m_currentLayer = std::clamp(m_currentLayer, 0, static_cast<int>(frame.layers.size()) - 1);
    return true;
}

bool Document::setLayerVisibility(int index, bool visible) {
    Frame &frame = currentFrame();
    if (index < 0 || index >= static_cast<int>(frame.layers.size())) {
        return false;
    }
    frame.layers[index].visible = visible;
    return true;
}

bool Document::currentLayerVisible() const {
    return currentLayer().visible;
}

void Document::clearActiveLayer(const RGBA &fillColor) {
    std::vector<RGBA> &buffer = currentLayerPixels();
    buffer.assign(m_width * m_height, fillColor);
}

bool Document::resizeCanvas(int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    if (width == m_width && height == m_height) {
        return true;
    }
    for (Frame &frame : m_frames) {
        for (size_t i = 0; i < frame.layers.size(); i++) {
            Layer &layer = frame.layers[i];
            RGBA fill = blankTransparent();
            std::vector<RGBA> resized(width * height, fill);
            int copyWidth = std::min(m_width, width);
            int copyHeight = std::min(m_height, height);
            for (int y = 0; y < copyHeight; y++) {
                for (int x = 0; x < copyWidth; x++) {
                    resized[y * width + x] = layer.pixels[y * m_width + x];
                }
            }
            layer.pixels = std::move(resized);
        }
    }
    m_width = width;
    m_height = height;
    return true;
}

std::vector<RGBA> Document::compositeCurrentFrame() const {
    return compositeFrame(m_currentFrame);
}

std::vector<RGBA> Document::compositeFrame(int frameIndex) const {
    if (frameIndex < 0 || frameIndex >= static_cast<int>(m_frames.size())) {
        return {};
    }
    std::vector<RGBA> output(m_width * m_height, RGBA{0, 0, 0, 0});
    const Frame &frame = m_frames[frameIndex];
    for (const Layer &layer : frame.layers) {
        if (!layer.visible || layer.pixels.size() != output.size()) {
            continue;
        }
        for (int i = 0; i < static_cast<int>(output.size()); i++) {
            output[i] = blendOver(layer.pixels[i], output[i]);
        }
    }
    return output;
}

void Document::ensureFrameExists() {
    if (m_frames.empty()) {
        m_frames.push_back(makeBlankFrame());
        m_currentFrame = 0;
        m_currentLayer = 0;
    }
}

Layer Document::makeBlankLayer(const std::string &name, const RGBA &fillColor) const {
    Layer layer;
    layer.visible = true;
    layer.name = name;
    layer.pixels.assign(m_width * m_height, fillColor);
    return layer;
}

Frame Document::makeBlankFrame() const {
    Frame frame;
    frame.layers.push_back(makeBlankLayer("Layer 1", blankTransparent()));
    return frame;
}

RGBA Document::blendOver(const RGBA &src, const RGBA &dst) {
    float srcA = src.a / 255.0f;
    float dstA = dst.a / 255.0f;
    float outA = srcA + dstA * (1.0f - srcA);
    RGBA out{};
    if (outA > 0.0f) {
        out.r = static_cast<std::uint8_t>((src.r * srcA + dst.r * dstA * (1.0f - srcA)) / outA + 0.5f);
        out.g = static_cast<std::uint8_t>((src.g * srcA + dst.g * dstA * (1.0f - srcA)) / outA + 0.5f);
        out.b = static_cast<std::uint8_t>((src.b * srcA + dst.b * dstA * (1.0f - srcA)) / outA + 0.5f);
    } else {
        out.r = out.g = out.b = 0;
    }
    out.a = static_cast<std::uint8_t>(outA * 255.0f + 0.5f);
    return out;
}
