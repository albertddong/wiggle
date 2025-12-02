#include "canvas2d.h"
#include <QPainter>
#include <QMessageBox>
#include <QFileDialog>
#include <iostream>
#include "settings.h"
#include <cmath>

/**
 * @brief Initializes new 500x500 canvas
 */
void Canvas2D::init() {
    setMouseTracking(true);
    m_width = 500;
    m_height = 500;
    m_document = Document(m_width, m_height);
    connect(&m_playTimer, &QTimer::timeout, this, &Canvas2D::onPlayTick);
    connect(&m_wiggleTimer, &QTimer::timeout, this, &Canvas2D::onWiggleTick);
    rebuildPermutation(m_wiggleSeed);
    m_clock.start();
    clearCanvas();
}

/**
 * @brief Canvas2D::clearCanvas sets all canvas pixels to blank white
 */
void Canvas2D::clearCanvas() {
    m_document.clearActiveLayer(RGBA{255, 255, 255, 0});
    m_width = m_document.width();
    m_height = m_document.height();
    settings.imagePath = "";
    displayImage();
}

/**
 * @brief Stores the image specified from the input file in this class's
 * `std::vector<RGBA> m_image`.
 * Also saves the image width and height to canvas width and height respectively.
 * @param file: file path to an image
 * @return True if successfully loads image, False otherwise.
 */
bool Canvas2D::loadImageFromFile(const QString &file) {
    QImage myImage;
    if (!myImage.load(file)) {
        std::cout<<"Failed to load in image"<<std::endl;
        return false;
    }
    myImage = myImage.convertToFormat(QImage::Format_RGBX8888);
    m_width = myImage.width();
    m_height = myImage.height();
    QByteArray arr = QByteArray::fromRawData((const char*) myImage.bits(), myImage.sizeInBytes());

    m_document.resizeCanvas(m_width, m_height);
    std::vector<RGBA> &buffer = m_document.currentLayerPixels();
    buffer.clear();
    buffer.reserve(m_width * m_height);
    for (int i = 0; i < arr.size() / 4; i++){
        buffer.push_back(RGBA{(std::uint8_t) arr[4*i], (std::uint8_t) arr[4*i+1], (std::uint8_t) arr[4*i+2], (std::uint8_t) arr[4*i+3]});
    }
    displayImage();
    return true;
}

/**
 * @brief Saves the current canvas image to the specified file path.
 * @param file: file path to save image to
 * @return True if successfully saves image, False otherwise.
 */
bool Canvas2D::saveImageToFile(const QString &file) {
    std::vector<RGBA> composed = m_document.compositeCurrentFrame();
    QImage myImage = QImage(m_width, m_height, QImage::Format_RGBX8888);
    for (int i = 0; i < composed.size(); i++){
        myImage.setPixelColor(i % m_width, i / m_width, QColor(composed[i].r, composed[i].g, composed[i].b, composed[i].a));
    }
    if (!myImage.save(file)) {
        std::cout<<"Failed to save image"<<std::endl;
        return false;
    }
    return true;
}


/**
 * @brief Get Canvas2D's image data and display this to the GUI
 */
void Canvas2D::displayImage() {
    m_displayBuffer = m_document.compositeCurrentFrame();
    if (m_wiggleEnabled && m_wiggleAmplitude > 0.0f) {
        double t = m_clock.isValid() ? m_clock.elapsed() / 1000.0 : 0.0;
        m_displayBuffer = applyWiggle(m_displayBuffer, t);
    }
    // Blend onion skin frames
    if (m_onionPrev > 0 || m_onionNext > 0) {
        std::vector<RGBA> temp(m_displayBuffer.size(), RGBA{0, 0, 0, 0});
        for (int offset = -m_onionPrev; offset <= m_onionNext; offset++) {
            if (offset == 0) { continue; }
            int frameIndex = m_document.currentFrameIndex() + offset;
            std::vector<RGBA> neighbor = m_document.compositeFrame(frameIndex);
            if (neighbor.empty()) { continue; }
            for (size_t i = 0; i < m_displayBuffer.size(); i++) {
                RGBA src = neighbor[i];
                float a = (src.a / 255.0f) * m_onionAlpha;
                float dstA = temp[i].a / 255.0f;
                float outA = a + dstA * (1.0f - a);
                RGBA blended{};
                if (outA > 0.0f) {
                    blended.r = static_cast<std::uint8_t>((src.r * a + temp[i].r * dstA * (1.0f - a)) / outA + 0.5f);
                    blended.g = static_cast<std::uint8_t>((src.g * a + temp[i].g * dstA * (1.0f - a)) / outA + 0.5f);
                    blended.b = static_cast<std::uint8_t>((src.b * a + temp[i].b * dstA * (1.0f - a)) / outA + 0.5f);
                } else {
                    blended = {0, 0, 0, 0};
                }
                blended.a = static_cast<std::uint8_t>(outA * 255.0f + 0.5f);
                temp[i] = blended;
            }
        }
        // Apply tint to onion contribution
        for (size_t i = 0; i < temp.size(); i++) {
            RGBA src = temp[i];
            float a = src.a / 255.0f;
            temp[i].r = static_cast<std::uint8_t>(src.r * (1.0f - m_onionTintMix) + m_onionTint.r * m_onionTintMix * a);
            temp[i].g = static_cast<std::uint8_t>(src.g * (1.0f - m_onionTintMix) + m_onionTint.g * m_onionTintMix * a);
            temp[i].b = static_cast<std::uint8_t>(src.b * (1.0f - m_onionTintMix) + m_onionTint.b * m_onionTintMix * a);
        }
        // Keep onion layer beneath the current frame; do not mix brush strokes into onion
        for (size_t i = 0; i < m_displayBuffer.size(); i++) {
            RGBA onion = temp[i];
            RGBA cur = m_displayBuffer[i];
            // Place current frame over onion
            float curA = cur.a / 255.0f;
            float onionA = onion.a / 255.0f;
            float outA = curA + onionA * (1.0f - curA);
            RGBA out{};
            if (outA > 0.0f) {
                out.r = static_cast<std::uint8_t>((cur.r * curA + onion.r * onionA * (1.0f - curA)) / outA + 0.5f);
                out.g = static_cast<std::uint8_t>((cur.g * curA + onion.g * onionA * (1.0f - curA)) / outA + 0.5f);
                out.b = static_cast<std::uint8_t>((cur.b * curA + onion.b * onionA * (1.0f - curA)) / outA + 0.5f);
            } else {
                out = {0, 0, 0, 0};
            }
            out.a = static_cast<std::uint8_t>(outA * 255.0f + 0.5f);
            m_displayBuffer[i] = out;
        }
    }
    // Flatten over white for display so transparent backgrounds show as white without contributing to onion
    std::vector<RGBA> flattened(m_displayBuffer.size());
    for (size_t i = 0; i < m_displayBuffer.size(); i++) {
        const RGBA &src = m_displayBuffer[i];
        float a = src.a / 255.0f;
        flattened[i].r = static_cast<std::uint8_t>(src.r * a + 255.0f * (1.0f - a) + 0.5f);
        flattened[i].g = static_cast<std::uint8_t>(src.g * a + 255.0f * (1.0f - a) + 0.5f);
        flattened[i].b = static_cast<std::uint8_t>(src.b * a + 255.0f * (1.0f - a) + 0.5f);
        flattened[i].a = 255;
    }
    QByteArray img(reinterpret_cast<const char *>(flattened.data()), 4 * flattened.size());
    QImage now = QImage((const uchar*)img.data(), m_width, m_height, QImage::Format_RGBX8888);
    setPixmap(QPixmap::fromImage(now));
    setFixedSize(m_width, m_height);
    update();
}

/**
 * @brief Canvas2D::resize resizes canvas to new width and height
 * @param w
 * @param h
 */
void Canvas2D::resize(int w, int h) {
    if (m_document.resizeCanvas(w, h)) {
        m_width = w;
        m_height = h;
    }
    displayImage();
}

int Canvas2D::frameCount() const {
    return m_document.frameCount();
}

int Canvas2D::currentFrameIndex() const {
    return m_document.currentFrameIndex();
}

bool Canvas2D::setFrameIndex(int index) {
    bool ok = m_document.setCurrentFrame(index);
    if (ok) {
        displayImage();
        notifyFrameChanged();
    }
    return ok;
}

bool Canvas2D::nextFrame() {
    bool ok = m_document.setCurrentFrame(m_document.currentFrameIndex() + 1);
    if (ok) {
        displayImage();
        notifyFrameChanged();
    }
    return ok;
}

bool Canvas2D::previousFrame() {
    bool ok = m_document.setCurrentFrame(m_document.currentFrameIndex() - 1);
    if (ok) {
        displayImage();
        notifyFrameChanged();
    }
    return ok;
}

void Canvas2D::addFrame(bool duplicateCurrent) {
    m_document.addFrame(duplicateCurrent);
    displayImage();
    notifyFrameChanged();
}

bool Canvas2D::deleteCurrentFrame() {
    bool ok = m_document.deleteFrame(m_document.currentFrameIndex());
    if (ok) {
        m_width = m_document.width();
        m_height = m_document.height();
        displayImage();
        notifyFrameChanged();
    }
    return ok;
}

int Canvas2D::layerCount() const {
    return m_document.layerCount();
}

int Canvas2D::currentLayerIndex() const {
    return m_document.currentLayerIndex();
}

bool Canvas2D::nextLayer() {
    bool ok = m_document.setCurrentLayer(m_document.currentLayerIndex() + 1);
    if (ok) {
        displayImage();
    }
    return ok;
}

bool Canvas2D::previousLayer() {
    bool ok = m_document.setCurrentLayer(m_document.currentLayerIndex() - 1);
    if (ok) {
        displayImage();
    }
    return ok;
}

void Canvas2D::addLayer(bool duplicateCurrent) {
    m_document.addLayer(duplicateCurrent);
    displayImage();
}

bool Canvas2D::deleteCurrentLayer() {
    bool ok = m_document.deleteLayer(m_document.currentLayerIndex());
    if (ok) {
        displayImage();
    }
    return ok;
}

bool Canvas2D::setCurrentLayerVisibility(bool visible) {
    bool ok = m_document.setLayerVisibility(m_document.currentLayerIndex(), visible);
    if (ok) {
        displayImage();
    }
    return ok;
}

bool Canvas2D::currentLayerVisible() const {
    return m_document.currentLayerVisible();
}

void Canvas2D::setOnionSkinPrev(int count) {
    m_onionPrev = std::max(0, count);
    displayImage();
}

void Canvas2D::setOnionSkinNext(int count) {
    m_onionNext = std::max(0, count);
    displayImage();
}

void Canvas2D::setOnionSkinAlpha(float alpha) {
    m_onionAlpha = std::clamp(alpha, 0.0f, 1.0f);
    displayImage();
}

void Canvas2D::setOnionSkinTint(const RGBA &tint) {
    m_onionTint = tint;
    displayImage();
}

void Canvas2D::setPlaybackFps(double fps) {
    m_playbackFps = std::max(0.1, fps);
    if (m_isPlaying) {
        m_playTimer.start(static_cast<int>(1000.0 / m_playbackFps));
    }
}

void Canvas2D::startPlayback() {
    if (m_isPlaying) { return; }
    m_isPlaying = true;
    m_playTimer.start(static_cast<int>(1000.0 / m_playbackFps));
}

void Canvas2D::stopPlayback() {
    if (!m_isPlaying) { return; }
    m_isPlaying = false;
    m_playTimer.stop();
}

void Canvas2D::onPlayTick() {
    int total = m_document.frameCount();
    if (total == 0) { return; }
    int nextIndex = (m_document.currentFrameIndex() + 1) % total;
    m_document.setCurrentFrame(nextIndex);
    displayImage();
    notifyFrameChanged();
}

void Canvas2D::onWiggleTick() {
    if (m_wiggleEnabled) {
        displayImage();
    }
}

void Canvas2D::notifyFrameChanged() {
    emit frameChanged(m_document.currentFrameIndex(), m_document.frameCount());
}

void Canvas2D::setWiggleEnabled(bool enabled) {
    m_wiggleEnabled = enabled;
    if (m_wiggleEnabled) {
        if (!m_wiggleTimer.isActive()) {
            m_wiggleTimer.start(33); // ~30 fps
        }
    } else {
        m_wiggleTimer.stop();
    }
    displayImage();
}

void Canvas2D::setWiggleAmplitude(float amp) {
    m_wiggleAmplitude = std::max(0.0f, amp);
    displayImage();
}

void Canvas2D::setWiggleSpatialFreq(float freq) {
    m_wiggleSpatialFreq = std::max(0.0f, freq);
    displayImage();
}

void Canvas2D::setWiggleTemporalFreq(float freq) {
    m_wiggleTemporalFreq = std::max(0.0f, freq);
    displayImage();
}

float Canvas2D::fade(float t) const {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

float Canvas2D::grad(int hash, float x, float y, float z) const {
    int h = hash & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : (h == 12 || h == 14 ? x : z);
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

void Canvas2D::rebuildPermutation(int seed) {
    std::vector<int> p(256);
    for (int i = 0; i < 256; i++) p[i] = i;
    // simple LCG shuffle
    uint32_t state = static_cast<uint32_t>(seed);
    for (int i = 255; i >= 0; i--) {
        state = state * 1664525u + 1013904223u;
        int j = state % (i + 1);
        std::swap(p[i], p[j]);
    }
    for (int i = 0; i < 256; i++) {
        m_perm[i] = p[i];
        m_perm[256 + i] = p[i];
    }
}

float Canvas2D::perlinNoise3(float x, float y, float z) const {
    int X = static_cast<int>(std::floor(x)) & 255;
    int Y = static_cast<int>(std::floor(y)) & 255;
    int Z = static_cast<int>(std::floor(z)) & 255;

    x -= std::floor(x);
    y -= std::floor(y);
    z -= std::floor(z);

    float u = fade(x);
    float v = fade(y);
    float w = fade(z);

    int A = m_perm[X] + Y;
    int AA = m_perm[A] + Z;
    int AB = m_perm[A + 1] + Z;
    int B = m_perm[X + 1] + Y;
    int BA = m_perm[B] + Z;
    int BB = m_perm[B + 1] + Z;

    float res = std::lerp(
            std::lerp(
                std::lerp(grad(m_perm[AA], x, y, z),
                          grad(m_perm[BA], x - 1, y, z), u),
                std::lerp(grad(m_perm[AB], x, y - 1, z),
                          grad(m_perm[BB], x - 1, y - 1, z), u),
                v),
            std::lerp(
                std::lerp(grad(m_perm[AA + 1], x, y, z - 1),
                          grad(m_perm[BA + 1], x - 1, y, z - 1), u),
                std::lerp(grad(m_perm[AB + 1], x, y - 1, z - 1),
                          grad(m_perm[BB + 1], x - 1, y - 1, z - 1), u),
                v),
            w);
    return res; // in [-1,1]
}

RGBA Canvas2D::bilinearSample(const std::vector<RGBA> &src, float fx, float fy) const {
    int w = m_width;
    int h = m_height;
    if (w == 0 || h == 0) { return {0,0,0,0}; }
    fx = std::clamp(fx, 0.0f, static_cast<float>(w - 1));
    fy = std::clamp(fy, 0.0f, static_cast<float>(h - 1));
    int x0 = static_cast<int>(std::floor(fx));
    int y0 = static_cast<int>(std::floor(fy));
    int x1 = std::min(x0 + 1, w - 1);
    int y1 = std::min(y0 + 1, h - 1);
    float tx = fx - x0;
    float ty = fy - y0;

    auto sample = [&](int x, int y) -> const RGBA& {
        return src[y * w + x];
    };

    RGBA c00 = sample(x0, y0);
    RGBA c10 = sample(x1, y0);
    RGBA c01 = sample(x0, y1);
    RGBA c11 = sample(x1, y1);

    auto lerpChan = [&](float a, float b, float t) {
        return a + (b - a) * t;
    };

    RGBA out;
    out.r = static_cast<std::uint8_t>(std::clamp(lerpChan(lerpChan(c00.r, c10.r, tx), lerpChan(c01.r, c11.r, tx), ty), 0.0f, 255.0f));
    out.g = static_cast<std::uint8_t>(std::clamp(lerpChan(lerpChan(c00.g, c10.g, tx), lerpChan(c01.g, c11.g, tx), ty), 0.0f, 255.0f));
    out.b = static_cast<std::uint8_t>(std::clamp(lerpChan(lerpChan(c00.b, c10.b, tx), lerpChan(c01.b, c11.b, tx), ty), 0.0f, 255.0f));
    out.a = static_cast<std::uint8_t>(std::clamp(lerpChan(lerpChan(c00.a, c10.a, tx), lerpChan(c01.a, c11.a, tx), ty), 0.0f, 255.0f));
    return out;
}

std::vector<RGBA> Canvas2D::applyWiggle(const std::vector<RGBA> &src, double timeSeconds) {
    std::vector<RGBA> out(src.size());
    if (!m_wiggleEnabled || m_wiggleAmplitude <= 0.0f) {
        return src;
    }
    float invW = m_width > 1 ? 1.0f / static_cast<float>(m_width - 1) : 0.0f;
    float invH = m_height > 1 ? 1.0f / static_cast<float>(m_height - 1) : 0.0f;
    float t = static_cast<float>(timeSeconds);
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            float u = x * invW;
            float v = y * invH;
            float nX = perlinNoise3(u * m_wiggleSpatialFreq, v * m_wiggleSpatialFreq, t * m_wiggleTemporalFreq);
            float nY = perlinNoise3(u * m_wiggleSpatialFreq + 17.17f, v * m_wiggleSpatialFreq + 3.37f, t * m_wiggleTemporalFreq * 1.1f);
            float dx = m_wiggleAmplitude * nX;
            float dy = m_wiggleAmplitude * nY;
            float sx = x + dx;
            float sy = y + dy;
            out[y * m_width + x] = bilinearSample(src, sx, sy);
        }
    }
    return out;
}

/**
 * @brief Called when the filter button is pressed in the UI
 */
void Canvas2D::filterImage() {
    // Filter TODO: apply the currently selected filter to the loaded image
}

/**
 * @brief Called when any of the parameters in the UI are modified.
 */
void Canvas2D::settingsChanged() {
    // this saves your UI settings locally to load next time you run the program
    settings.saveSettings();

    // TODO: fill in what you need to do when brush or filter parameters change
}

/**
 * @brief These functions are called when the mouse is clicked and dragged on the canvas
 */
void Canvas2D::mouseDown(int x, int y) {
    m_isPainting = true;
    m_lastX = x;
    m_lastY = y;

    if(settings.brushType == BRUSH_SMUDGE) {
        initializeSmudge(x, y);
        m_smudgeInit = true;
    } else{
        chooseBrush();
        applyBrushAt(x, y);
    }

}

void Canvas2D::mouseDragged(int x, int y) {
    if (m_isPainting) {
        bool smudge = settings.brushType == BRUSH_SMUDGE;
        applyInterpolatedStroke(m_lastX, m_lastY, x, y, smudge);
        m_lastX = x;
        m_lastY = y;
        if (settings.brushType == BRUSH_SMUDGE) {
            applySmudgeBrushAt(x,y);
            updateSmudgeBuffer(x, y);

        } else{
            applyBrushAt(x,y);
        }

    }

}

void Canvas2D::mouseUp(int x, int y) {
    m_isPainting = false;
    m_smudgeInit = false;
}

// return -1 for invalid index
int Canvas2D::coordToInd(int x, int y) {
    if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
        return y * m_width + x;
    } else {
        return -1;
    }
}

void Canvas2D::generateConstantBrushMask() {
    int radius = settings.brushRadius;

    m_brushSize = 2 * radius + 1;
    m_brushMask.resize(m_brushSize * m_brushSize);

    for (int row = 0; row < m_brushSize; row++) {
        for (int col = 0; col < m_brushSize; col++) {
            int centerX = radius;
            int centerY = radius;

            int dx = abs(col - centerX);
            int dy = abs(row - centerY);

            float distance = sqrt(std::pow(dx, 2) + std::pow(dy, 2));

            if (distance <= radius) {
                m_brushMask[row * m_brushSize + col] = 1.0f;
            } else{
                m_brushMask[row * m_brushSize + col] = 0.0f;
            }
        }
    }
}

void Canvas2D::generateLinearBrushMask() {
    int radius = settings.brushRadius;

    m_brushSize = 2*radius + 1;
    m_brushMask.resize(m_brushSize * m_brushSize);

    for (int row = 0; row < m_brushSize; row++) {
        for (int col = 0; col < m_brushSize; col++) {
            int centerX = radius;
            int centerY = radius;

            int dx = col - abs(centerX);
            int dy = row - abs(centerY);

            float distance = sqrt(std::pow(dx, 2) + std::pow(dy, 2));

            if (distance <= radius) {
                float opacity = 1.0f - (distance / radius);
                m_brushMask[row * m_brushSize + col] = opacity;
            } else {
                m_brushMask[row * m_brushSize + col] = 0.0f;
            }
        }
    }
}
void Canvas2D::applyBrushAt(int x, int y) {
    RGBA brushColor = settings.brushColor;
    std::vector<RGBA> &buffer = m_document.currentLayerPixels();

    int radius = settings.brushRadius;
    int xEdge = x - radius;
    int yEdge = y - radius;

    for (int rowMask = 0; rowMask < m_brushSize; rowMask++) {
        for (int colMask = 0; colMask < m_brushSize; colMask++) {
            int realPosX = xEdge + colMask;
            int realPosY = yEdge + rowMask;

            float opacity = m_brushMask[rowMask * m_brushSize + colMask];

            if (opacity > 0.0f) {
                int canvasIndex = coordToInd(realPosX, realPosY);
                if (canvasIndex != -1 && opacity > 0.0f) {
                    RGBA dst = buffer[canvasIndex];

                    float srcA = (brushColor.a / 255.0f) * opacity;
                    float dstA = dst.a / 255.0f;
                    float outA = srcA + dstA * (1.0f - srcA);

                    RGBA blended{};
                    if (outA > 0.0f) {
                        blended.r = static_cast<std::uint8_t>((brushColor.r * srcA + dst.r * dstA * (1.0f - srcA)) / outA + 0.5f);
                        blended.g = static_cast<std::uint8_t>((brushColor.g * srcA + dst.g * dstA * (1.0f - srcA)) / outA + 0.5f);
                        blended.b = static_cast<std::uint8_t>((brushColor.b * srcA + dst.b * dstA * (1.0f - srcA)) / outA + 0.5f);
                    } else {
                        blended = {0, 0, 0, 0};
                    }
                    blended.a = static_cast<std::uint8_t>(outA * 255.0f + 0.5f);

                    buffer[canvasIndex]= blended;
                }
            }
        }
    }

    displayImage();
}

void Canvas2D::initializeSmudge(int x, int y) {
    generateLinearBrushMask();

    m_smudgeBuffer.resize(m_brushSize * m_brushSize);

    int radius = settings.brushRadius;
    int startX = x - radius;
    int startY = y - radius;

    for (int row = 0; row < m_brushSize; row++) {
        for (int col = 0; col < m_brushSize; col++) {
            int canvasX = startX + col;
            int canvasY = startY + row;

            int canvasIndex = coordToInd(canvasX, canvasY);
            if (canvasIndex != - 1) {
                m_smudgeBuffer[row * m_brushSize + col] = m_document.currentLayerPixels()[canvasIndex];
            } else {
                m_smudgeBuffer[row * m_brushSize + col] = RGBA{0, 0, 0, 0};
            }
        }
    }
    m_smudgeInit = true;
}



void Canvas2D::applySmudgeBrushAt(int x, int y) {
    if (m_smudgeInit != true) {
        return;
    }

    int radius = settings.brushRadius;
    int startX = x - radius;
    int startY = y - radius;

    for (int row = 0; row < m_brushSize; row++) {
        for (int col = 0; col < m_brushSize; col++) {
            int canvasX = startX + col;
            int canvasY = startY + row;

            float opacity = m_brushMask[row * m_brushSize + col];

            if (opacity > 0.0f) {
                int canvasIndex = coordToInd(canvasX, canvasY);
                RGBA smudgeColor = m_smudgeBuffer[row * m_brushSize + col];
                if (canvasIndex != -1 && smudgeColor.a != 0) {
                    // RGBA smudgeColor = m_smudgeBuffer[row * m_brushSize + col];
                    RGBA canvasColor = m_document.currentLayerPixels()[canvasIndex];

                    float srcA = (smudgeColor.a / 255.0f) * opacity;
                    float dstA = canvasColor.a / 255.0f;
                    float outA = srcA + dstA * (1.0f - srcA);

                    RGBA blended{};
                    if (outA > 0.0f) {
                        blended.r = static_cast<std::uint8_t>((smudgeColor.r * srcA + canvasColor.r * dstA * (1.0f - srcA)) / outA + 0.5f);
                        blended.g = static_cast<std::uint8_t>((smudgeColor.g * srcA + canvasColor.g * dstA * (1.0f - srcA)) / outA + 0.5f);
                        blended.b = static_cast<std::uint8_t>((smudgeColor.b * srcA + canvasColor.b * dstA * (1.0f - srcA)) / outA + 0.5f);
                    } else {
                        blended = {0, 0, 0, 0};
                    }
                    blended.a = static_cast<std::uint8_t>(outA * 255.0f + 0.5f);

                    m_document.currentLayerPixels()[canvasIndex] = blended;
                }
            }
        }
    }
    displayImage();
}

void Canvas2D::generateQuadraticBrushMask() {
    int radius = settings.brushRadius;

    m_brushSize = 2*radius + 1;
    m_brushMask.resize(m_brushSize * m_brushSize);

    for (int row = 0; row < m_brushSize; row++) {
        for (int col = 0; col < m_brushSize; col++) {
            int centerX = radius;
            int centerY = radius;

            int dx = col - abs(centerX);
            int dy = row - abs(centerY);

            float distance = sqrt(std::pow(dx, 2) + std::pow(dy, 2));

            if (distance <= radius) {
                float normDistance = distance / radius;
                float opacity = (1.0f - normDistance) * (1.0f - normDistance);
                m_brushMask[row*m_brushSize + col] = opacity;
            }else{
                m_brushMask[row * m_brushSize + col] = 0.0f;
            }
        }
    }

}

void Canvas2D::updateSmudgeBuffer(int x, int y) {
    int radius = settings.brushRadius;
    int startX = x - radius;
    int startY = y - radius;


    for (int row = 0; row < m_brushSize; row++) {
        for (int col = 0; col < m_brushSize; col++) {
            int canvasX = startX + col;
            int canvasY = startY + row;

            float maskOpacity = m_brushMask[row * m_brushSize + col];

            if (maskOpacity > 0.0f) {
                int canvasIndex = coordToInd(canvasX, canvasY);
                if (canvasIndex != -1) {
                    RGBA canvasColor = m_document.currentLayerPixels()[canvasIndex];
                    RGBA oldSmudgeColor = m_smudgeBuffer[row * m_brushSize + col];

                    if (oldSmudgeColor.a != 0) {

                        RGBA newSmudgeColor;
                        newSmudgeColor.r = (std::uint8_t)(canvasColor.r);
                        newSmudgeColor.g = (std::uint8_t)(canvasColor.g);
                        newSmudgeColor.b = (std::uint8_t)(canvasColor.b);
                        newSmudgeColor.a = (std::uint8_t)(canvasColor.a);

                        m_smudgeBuffer[row * m_brushSize + col] = newSmudgeColor;
                    }
                }
            }
        }
    }
}

void Canvas2D::applyInterpolatedStroke(int fromX, int fromY, int toX, int toY, bool smudge) {
    int dx = toX - fromX;
    int dy = toY - fromY;
    float distance = std::sqrt(static_cast<float>(dx * dx + dy * dy));
    float spacing = std::max(1.0f, settings.brushRadius * 0.5f);
    int steps = std::max(1, static_cast<int>(distance / spacing));

    for (int i = 1; i <= steps; i++) {
        float t = static_cast<float>(i) / static_cast<float>(steps);
        int px = static_cast<int>(std::lround(fromX + dx * t));
        int py = static_cast<int>(std::lround(fromY + dy * t));
        if (smudge) {
            applySmudgeBrushAt(px, py);
            updateSmudgeBuffer(px, py);
        } else {
            applyBrushAt(px, py);
        }
    }
}
void Canvas2D::chooseBrush() {
    switch(settings.brushType) {
        case BRUSH_CONSTANT:
            generateConstantBrushMask();
            break;
        case BRUSH_LINEAR:
            generateLinearBrushMask();
            break;
        case BRUSH_QUADRATIC:
            generateQuadraticBrushMask();
            break;
        case BRUSH_SMUDGE:
            generateLinearBrushMask();
            break;
        default:
            generateConstantBrushMask();
            break;
    }
}
