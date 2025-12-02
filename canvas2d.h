#ifndef CANVAS2D_H
#define CANVAS2D_H

#include <QLabel>
#include <QMouseEvent>
#include <QTimer>
#include <QElapsedTimer>
#include <array>
#include "rgba.h"
#include "document.h"

class Canvas2D : public QLabel {
    Q_OBJECT
public:
    int m_width = 0;
    int m_height = 0;

    void init();
    void clearCanvas();
    bool loadImageFromFile(const QString &file);
    bool saveImageToFile(const QString &file);
    void displayImage();
    void resize(int w, int h);
    int frameCount() const;
    int currentFrameIndex() const;
    bool setFrameIndex(int index);
    bool nextFrame();
    bool previousFrame();
    void addFrame(bool duplicateCurrent);
    bool deleteCurrentFrame();
    int layerCount() const;
    int currentLayerIndex() const;
    bool nextLayer();
    bool previousLayer();
    void addLayer(bool duplicateCurrent);
    bool deleteCurrentLayer();
    bool setCurrentLayerVisibility(bool visible);
    bool currentLayerVisible() const;

    void setOnionSkinPrev(int count);
    void setOnionSkinNext(int count);
    void setOnionSkinAlpha(float alpha);
    void setOnionSkinTint(const RGBA &tint);
    int onionSkinPrev() const { return m_onionPrev; }
    int onionSkinNext() const { return m_onionNext; }
    float onionSkinAlpha() const { return m_onionAlpha; }

    // Playback
    void setPlaybackFps(double fps);
    double playbackFps() const { return m_playbackFps; }
    void startPlayback();
    void stopPlayback();
    bool isPlaying() const { return m_isPlaying; }

    // Wiggle
    void setWiggleEnabled(bool enabled);
    void setWiggleAmplitude(float amp);
    void setWiggleSpatialFreq(float freq);
    void setWiggleTemporalFreq(float freq);
    bool wiggleEnabled() const { return m_wiggleEnabled; }
    float wiggleAmplitude() const { return m_wiggleAmplitude; }
    float wiggleSpatialFreq() const { return m_wiggleSpatialFreq; }
    float wiggleTemporalFreq() const { return m_wiggleTemporalFreq; }

    // This will be called when the settings have changed
    void settingsChanged();

    // Filter TODO: implement
    void filterImage();

private:
    Document m_document;
    std::vector<RGBA> m_displayBuffer;

    void mouseDown(int x, int y);
    void mouseDragged(int x, int y);
    void mouseUp(int x, int y);

    // These are functions overriden from QWidget that we've provided
    // to prevent you from having to interact with Qt's mouse events.
    // These will pass the mouse coordinates to the above mouse functions
    // that you will have to fill in.
    virtual void mousePressEvent(QMouseEvent* event) override {
        auto [x, y] = std::array{ event->position().x(), event->position().y() };
        mouseDown(static_cast<int>(x), static_cast<int>(y));
    }
    virtual void mouseMoveEvent(QMouseEvent* event) override {
        auto [x, y] = std::array{ event->position().x(), event->position().y() };
        mouseDragged(static_cast<int>(x), static_cast<int>(y));
    }
    virtual void mouseReleaseEvent(QMouseEvent* event) override {
        auto [x, y] = std::array{ event->position().x(), event->position().y() };
        mouseUp(static_cast<int>(x), static_cast<int>(y));
    }

    // TODO: add any member variables or functions you need
    int coordToInd(int x, int y);
    void generateConstantBrushMask();
    void generateLinearBrushMask();
    void generateQuadraticBrushMask();
    void initializeSmudge(int x, int y);
    void applyBrushAt(int x, int y);
    void applySmudgeBrushAt(int x, int y);
    void updateSmudgeBuffer(int x, int y);
    void chooseBrush();
    void applyInterpolatedStroke(int fromX, int fromY, int toX, int toY, bool smudge);
    std::vector<RGBA> applyWiggle(const std::vector<RGBA> &src, double timeSeconds);
    float perlinNoise3(float x, float y, float z) const;
    float fade(float t) const;
    float grad(int hash, float x, float y, float z) const;
    void rebuildPermutation(int seed);
    RGBA bilinearSample(const std::vector<RGBA> &src, float fx, float fy) const;

    std::vector<RGBA> m_smudgeBuffer;
    bool m_smudgeInit = false;
    std::vector<float> m_brushMask;
    int m_brushSize = 0;
    bool m_isPainting = false;
    int m_lastX = 0;
    int m_lastY = 0;

    int m_onionPrev = 0;
    int m_onionNext = 0;
    float m_onionAlpha = 0.25f;
    RGBA m_onionTint{255, 0, 0, 255};
    float m_onionTintMix = 0.5f;

    QTimer m_playTimer;
    QTimer m_wiggleTimer;
    bool m_isPlaying = false;
    double m_playbackFps = 12.0;
    QElapsedTimer m_clock;

    bool m_wiggleEnabled = false;
    float m_wiggleAmplitude = 2.0f; // pixels
    float m_wiggleSpatialFreq = 2.0f;
    float m_wiggleTemporalFreq = 1.0f;
    int m_wiggleSeed = 1337;
    int m_perm[512];

    void onPlayTick();
    void onWiggleTick();
    void notifyFrameChanged();

signals:
    void frameChanged(int currentIndex, int totalFrames);
};

#endif // CANVAS2D_H
