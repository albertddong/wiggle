#pragma once

#include <string>
#include <vector>
#include "rgba.h"

struct Layer {
    std::vector<RGBA> pixels;
    bool visible = true;
    std::string name;
};

struct Frame {
    std::vector<Layer> layers;
};

class Document {
public:
    Document(int width = 0, int height = 0);

    int width() const { return m_width; }
    int height() const { return m_height; }

    Frame &currentFrame();
    const Frame &currentFrame() const;

    Layer &currentLayer();
    const Layer &currentLayer() const;

    std::vector<RGBA> &currentLayerPixels();
    const std::vector<RGBA> &currentLayerPixels() const;

    int currentFrameIndex() const { return m_currentFrame; }
    int frameCount() const { return static_cast<int>(m_frames.size()); }
    int currentLayerIndex() const { return m_currentLayer; }
    int layerCount() const;

    int addFrame(bool duplicateCurrent);
    bool deleteFrame(int index);
    bool setCurrentFrame(int index);
    bool setCurrentLayer(int index);

    int addLayer(bool duplicateCurrent);
    bool deleteLayer(int index);
    bool setLayerVisibility(int index, bool visible);
    bool currentLayerVisible() const;

    void clearActiveLayer(const RGBA &fillColor);
    bool resizeCanvas(int width, int height);

    std::vector<RGBA> compositeFrame(int frameIndex) const;
    std::vector<RGBA> compositeCurrentFrame() const;

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<Frame> m_frames;
    int m_currentFrame = 0;
    int m_currentLayer = 0;

    void ensureFrameExists();
    Layer makeBlankLayer(const std::string &name, const RGBA &fillColor) const;
    Frame makeBlankFrame() const;
    static RGBA blendOver(const RGBA &src, const RGBA &dst);
};
