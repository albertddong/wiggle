#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QColorDialog>
#include <QLabel>
#include <QGroupBox>
#include <QTabWidget>
#include <QScrollArea>
#include <QCheckBox>
#include <QSlider>
#include <iostream>

MainWindow::MainWindow()
{
    setWindowTitle("2D Projects: Brush and Filter");

    // loads in settings from last run or uses default values
    settings.loadSettingsOrDefaults();

    QVBoxLayout *rootLayout = new QVBoxLayout();
    setLayout(rootLayout);

    QHBoxLayout *hLayout = new QHBoxLayout(); // horizontal layout for canvas and controls panel
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical layout for control panel

    vLayout->setAlignment(Qt::AlignTop);

    hLayout->addLayout(vLayout);
    rootLayout->addLayout(hLayout);

    setupCanvas2D();
    resize(800, 600);

    // makes the canvas into a scroll area
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidget(m_canvas);
    scrollArea->setWidgetResizable(true);
    hLayout->addWidget(scrollArea, 1);
    addTimelineBar(rootLayout);

    // groupings by project
    QWidget *brushGroup = new QWidget();
    QVBoxLayout *brushLayout = new QVBoxLayout();
    brushLayout->setAlignment(Qt::AlignTop);
    brushGroup->setLayout(brushLayout);

    QWidget *filterGroup = new QWidget();
    QVBoxLayout *filterLayout = new QVBoxLayout();
    filterLayout->setAlignment(Qt::AlignTop);
    filterGroup->setLayout(filterLayout);

    QScrollArea *controlsScroll = new QScrollArea();
    QTabWidget *tabs = new QTabWidget();
    controlsScroll->setWidget(tabs);
    controlsScroll->setWidgetResizable(true);

    tabs->addTab(brushGroup, "Brush");
    tabs->addTab(filterGroup, "Filter");

    vLayout->addWidget(controlsScroll);

    // brush selection
    addHeading(brushLayout, "Brush");
    addRadioButton(brushLayout, "Constant", settings.brushType == BRUSH_CONSTANT, [this]{ setBrushType(BRUSH_CONSTANT); });
    addRadioButton(brushLayout, "Linear", settings.brushType == BRUSH_LINEAR, [this]{ setBrushType(BRUSH_LINEAR); });
    addRadioButton(brushLayout, "Quadratic", settings.brushType == BRUSH_QUADRATIC, [this]{ setBrushType(BRUSH_QUADRATIC); });
    addRadioButton(brushLayout, "Smudge", settings.brushType == BRUSH_SMUDGE, [this]{ setBrushType(BRUSH_SMUDGE); });

    // brush parameters
    addColorPicker(brushLayout);
    addSpinBox(brushLayout, "radius", 0, 100, 1, settings.brushRadius, [this](int value){ setIntVal(settings.brushRadius, value); });

    // extra credit brushes
    addHeading(brushLayout, "Extra Credit Brushes");
    addRadioButton(brushLayout, "Spray", settings.brushType == BRUSH_SPRAY, [this]{ setBrushType(BRUSH_SPRAY); });
    addSpinBox(brushLayout, "density", 0, 100, 1, settings.brushDensity, [this](int value){ setIntVal(settings.brushDensity, value); });
    addRadioButton(brushLayout, "Speed", settings.brushType == BRUSH_SPEED, [this]{ setBrushType(BRUSH_SPEED); });
    addRadioButton(brushLayout, "Fill", settings.brushType == BRUSH_FILL, [this]{ setBrushType(BRUSH_FILL); });
    addRadioButton(brushLayout, "Custom", settings.brushType == BRUSH_CUSTOM, [this]{ setBrushType(BRUSH_CUSTOM); });
    addCheckBox(brushLayout, "Fix alpha blending", settings.fixAlphaBlending, [this](bool value){ setBoolVal(settings.fixAlphaBlending, value); });

    // clearing canvas
    addPushButton(brushLayout, "Clear canvas", &MainWindow::onClearButtonClick);

    // save canvas as image
    addPushButton(brushLayout, "Save Image", &MainWindow::onSaveButtonClick);

    addHeading(brushLayout, "Layers");
    addLayerControls(brushLayout);

    addHeading(brushLayout, "Onion Skin");
    addOnionControls(brushLayout);

    addHeading(brushLayout, "Wiggle");
    addWiggleControls(brushLayout);

    addHeading(brushLayout, "Playback");
    addPlaybackControls(brushLayout);

    // filters
    addHeading(filterLayout, "Filter");
    addRadioButton(filterLayout, "Edge detect", settings.filterType == FILTER_EDGE_DETECT,  [this]{ setFilterType(FILTER_EDGE_DETECT); });
    addDoubleSpinBox(filterLayout, "sensitivity", 0.01, 1, 0.01, settings.edgeDetectSensitivity, 2, [this](float value){ setFloatVal(settings.edgeDetectSensitivity, value); });

    addRadioButton(filterLayout, "Blur", settings.filterType == FILTER_BLUR, [this]{ setFilterType(FILTER_BLUR); });
    addSpinBox(filterLayout, "radius", 0, 100, 1, settings.blurRadius, [this](int value){ setIntVal(settings.blurRadius, value); });

    addRadioButton(filterLayout, "Scale", settings.filterType == FILTER_SCALE, [this]{ setFilterType(FILTER_SCALE); });
    addDoubleSpinBox(filterLayout, "x", 0.1, 10, 0.1, settings.scaleX, 2, [this](float value){ setFloatVal(settings.scaleX, value); });
    addDoubleSpinBox(filterLayout, "y", 0.1, 10, 0.1, settings.scaleY, 2, [this](float value){ setFloatVal(settings.scaleY, value); });

    // extra credit filters
    addHeading(filterLayout, "Extra Credit Filters");
    addRadioButton(filterLayout, "Median", settings.filterType == FILTER_MEDIAN,  [this]{ setFilterType(FILTER_MEDIAN); });
    addSpinBox(filterLayout, "radius", 1, 100, 1, settings.medianRadius, [this](int value){ setIntVal(settings.medianRadius, value); });

    addRadioButton(filterLayout, "Chromatic aberration", settings.filterType == FILTER_CHROMATIC,  [this]{ setFilterType(FILTER_CHROMATIC); });
    addSpinBox(filterLayout, "red shift", -100, 100, 0, settings.rShift, [this](int value){ setIntVal(settings.rShift, value); });
    addSpinBox(filterLayout, "green shift", -100, 100, 0, settings.gShift, [this](int value){ setIntVal(settings.gShift, value); });
    addSpinBox(filterLayout, "blue shift", -100, 100, 0, settings.bShift, [this](int value){ setIntVal(settings.bShift, value); });

    addRadioButton(filterLayout, "Tone mapping", settings.filterType == FILTER_MAPPING,  [this]{ setFilterType(FILTER_MAPPING); });
    addCheckBox(filterLayout, "Non linear function", settings.nonLinearMap, [this](bool value){ setBoolVal(settings.nonLinearMap, value); });
    addDoubleSpinBox(filterLayout, "gamma", 0.1, 2, 0.1, settings.gamma, 2, [this](float value){ setFloatVal(settings.gamma, value); });

    addRadioButton(filterLayout, "Rotation", settings.filterType == FILTER_ROTATION,  [this]{ setFilterType(FILTER_ROTATION); });
    addDoubleSpinBox(filterLayout, "angle", -360, 360, 0.1, settings.rotationAngle, 2, [this](float value){ setFloatVal(settings.rotationAngle, value); });

    addRadioButton(filterLayout, "Bilteral smooth", settings.filterType == FILTER_BILATERAL,  [this]{ setFilterType(FILTER_BILATERAL); });
    addSpinBox(filterLayout, "radius", 1, 100, 1, settings.bilateralRadius, [this](int value){ setIntVal(settings.bilateralRadius, value); });

    // filter push buttons
    addPushButton(filterLayout, "Load Image", &MainWindow::onUploadButtonClick);
    addPushButton(filterLayout, "Apply Filter", &MainWindow::onFilterButtonClick);
    addPushButton(filterLayout, "Revert Image", &MainWindow::onRevertButtonClick);
    addPushButton(filterLayout, "Save Image", &MainWindow::onSaveButtonClick);
}

/**
 * @brief Sets up Canvas2D
 */
void MainWindow::setupCanvas2D() {
    m_canvas = new Canvas2D();
    connect(m_canvas, &Canvas2D::frameChanged, this, [this](int, int){
        updateFrameLabel();
    });
    m_canvas->init();

    if (!settings.imagePath.isEmpty()) {
        m_canvas->loadImageFromFile(settings.imagePath);
    }
}


// ------ FUNCTIONS FOR ADDING UI COMPONENTS ------

void MainWindow::addHeading(QBoxLayout *layout, QString text) {
    QFont font;
    font.setPointSize(16);
    font.setBold(true);

    QLabel *label = new QLabel(text);
    label->setFont(font);
    layout->addWidget(label);
}

void MainWindow::addLabel(QBoxLayout *layout, QString text) {
    layout->addWidget(new QLabel(text));
}

void MainWindow::addRadioButton(QBoxLayout *layout, QString text, bool value, auto function) {
    QRadioButton *button = new QRadioButton(text);
    button->setChecked(value);
    layout->addWidget(button);
    connect(button, &QRadioButton::clicked, this, function);
}

void MainWindow::addSpinBox(QBoxLayout *layout, QString text, int min, int max, int step, int val, auto function) {
    QSpinBox *box = new QSpinBox();
    box->setMinimum(min);
    box->setMaximum(max);
    box->setSingleStep(step);
    box->setValue(val);
    QHBoxLayout *subLayout = new QHBoxLayout();
    addLabel(subLayout, text);
    subLayout->addWidget(box);
    layout->addLayout(subLayout);
    connect(box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, function);
}

void MainWindow::addDoubleSpinBox(QBoxLayout *layout, QString text, double min, double max, double step, double val, int decimal, auto function) {
    QDoubleSpinBox *box = new QDoubleSpinBox();
    box->setMinimum(min);
    box->setMaximum(max);
    box->setSingleStep(step);
    box->setValue(val);
    box->setDecimals(decimal);
    QHBoxLayout *subLayout = new QHBoxLayout();
    addLabel(subLayout, text);
    subLayout->addWidget(box);
    layout->addLayout(subLayout);
    connect(box, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, function);
}

void MainWindow::addPushButton(QBoxLayout *layout, QString text, auto function) {
    QPushButton *button = new QPushButton(text);
    layout->addWidget(button);
    connect(button, &QPushButton::clicked, this, function);
}

void MainWindow::addCheckBox(QBoxLayout *layout, QString text, bool val, auto function) {
    QCheckBox *box = new QCheckBox(text);
    box->setChecked(val);
    layout->addWidget(box);
    connect(box, &QCheckBox::clicked, this, function);
}

void MainWindow::addTimelineControls(QBoxLayout *layout) {
    m_frameLabel = new QLabel();
    layout->addWidget(m_frameLabel);
    addPushButton(layout, "Previous frame", &MainWindow::onPrevFrameClick);
    addPushButton(layout, "Next frame", &MainWindow::onNextFrameClick);
    addPushButton(layout, "Add frame", &MainWindow::onAddFrameClick);
    addPushButton(layout, "Duplicate frame", &MainWindow::onDuplicateFrameClick);
    addPushButton(layout, "Delete frame", &MainWindow::onDeleteFrameClick);
    updateFrameLabel();
}

void MainWindow::updateFrameLabel() {
    if (!m_frameLabel) { return; }
    int idx = m_canvas->currentFrameIndex() + 1;
    int total = m_canvas->frameCount();
    m_frameLabel->setText(QString("Frame %1 / %2").arg(idx).arg(total));
    updateLayerLabel();
    updateTimelineSlider();
}

void MainWindow::addLayerControls(QBoxLayout *layout) {
    m_layerLabel = new QLabel();
    layout->addWidget(m_layerLabel);

    m_layerVisibleBox = new QCheckBox("Visible");
    m_layerVisibleBox->setChecked(true);
    layout->addWidget(m_layerVisibleBox);
    connect(m_layerVisibleBox, &QCheckBox::toggled, this, &MainWindow::onLayerVisibilityToggled);

    addPushButton(layout, "Previous layer", &MainWindow::onPrevLayerClick);
    addPushButton(layout, "Next layer", &MainWindow::onNextLayerClick);
    addPushButton(layout, "Add layer", &MainWindow::onAddLayerClick);
    addPushButton(layout, "Duplicate layer", &MainWindow::onDuplicateLayerClick);
    addPushButton(layout, "Delete layer", &MainWindow::onDeleteLayerClick);
    updateLayerLabel();
}

void MainWindow::updateLayerLabel() {
    if (!m_layerLabel) { return; }
    int idx = m_canvas->currentLayerIndex() + 1;
    int total = m_canvas->layerCount();
    QString visibility = m_canvas->currentLayerVisible() ? "visible" : "hidden";
    m_layerLabel->setText(QString("Layer %1 / %2 (%3)").arg(idx).arg(total).arg(visibility));
    if (m_layerVisibleBox) {
        m_layerVisibleBox->blockSignals(true);
        m_layerVisibleBox->setChecked(m_canvas->currentLayerVisible());
        m_layerVisibleBox->blockSignals(false);
    }
}

void MainWindow::addOnionControls(QBoxLayout *layout) {
    addSpinBox(layout, "Prev frames", 0, 5, 1, m_canvas->onionSkinPrev(), [this](int value){ onOnionPrevChanged(value); });
    addSpinBox(layout, "Next frames", 0, 5, 1, m_canvas->onionSkinNext(), [this](int value){ onOnionNextChanged(value); });
    addDoubleSpinBox(layout, "Onion alpha", 0.0, 1.0, 0.05, m_canvas->onionSkinAlpha(), 2, [this](double value){ onOnionAlphaChanged(value); });
}

void MainWindow::addPlaybackControls(QBoxLayout *layout) {
    QHBoxLayout *row = new QHBoxLayout();
    m_playButton = new QPushButton("Play");
    row->addWidget(m_playButton);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::onPlayPauseClick);
    QDoubleSpinBox *fpsBox = new QDoubleSpinBox();
    fpsBox->setMinimum(0.1);
    fpsBox->setMaximum(120.0);
    fpsBox->setSingleStep(1.0);
    fpsBox->setDecimals(1);
    fpsBox->setValue(m_canvas->playbackFps());
    connect(fpsBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onFpsChanged);
    row->addWidget(new QLabel("FPS"));
    row->addWidget(fpsBox);
    layout->addLayout(row);
}

void MainWindow::addColorPicker(QBoxLayout *layout) {
    QHBoxLayout *row = new QHBoxLayout();
    m_colorButton = new QPushButton("Pick color");
    updateColorButton(QColor(settings.brushColor.r, settings.brushColor.g, settings.brushColor.b, settings.brushColor.a));
    connect(m_colorButton, &QPushButton::clicked, this, &MainWindow::onColorPick);
    row->addWidget(m_colorButton);

    m_alphaSlider = new QSlider(Qt::Horizontal);
    m_alphaSlider->setRange(0, 255);
    m_alphaSlider->setValue(settings.brushColor.a);
    connect(m_alphaSlider, &QSlider::valueChanged, this, &MainWindow::onAlphaChanged);
    QHBoxLayout *alphaRow = new QHBoxLayout();
    alphaRow->addWidget(new QLabel("Alpha"));
    alphaRow->addWidget(m_alphaSlider);

    layout->addLayout(row);
    layout->addLayout(alphaRow);
}

void MainWindow::updateColorButton(const QColor &color) {
    if (!m_colorButton) { return; }
    QString style = QString("background-color: rgba(%1,%2,%3,1);").arg(color.red()).arg(color.green()).arg(color.blue());
    m_colorButton->setStyleSheet(style);
}

void MainWindow::addWiggleControls(QBoxLayout *layout) {
    QCheckBox *toggle = new QCheckBox("Enable wiggle");
    toggle->setChecked(m_canvas->wiggleEnabled());
    connect(toggle, &QCheckBox::toggled, this, &MainWindow::onWiggleToggled);
    layout->addWidget(toggle);

    addDoubleSpinBox(layout, "Amplitude (px)", 0.0, 20.0, 0.1, m_canvas->wiggleAmplitude(), 1, [this](double v){ onWiggleAmpChanged(v); });
    addDoubleSpinBox(layout, "Spatial freq", 0.0, 10.0, 0.1, m_canvas->wiggleSpatialFreq(), 2, [this](double v){ onWiggleSpatialChanged(v); });
    addDoubleSpinBox(layout, "Temporal freq", 0.0, 10.0, 0.1, m_canvas->wiggleTemporalFreq(), 2, [this](double v){ onWiggleTemporalChanged(v); });
}

void MainWindow::addTimelineBar(QVBoxLayout *rootLayout) {
    QWidget *bar = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout();
    layout->setContentsMargins(8, 4, 8, 4);
    layout->setSpacing(8);
    bar->setLayout(layout);

    QPushButton *prev = new QPushButton("◀");
    QPushButton *next = new QPushButton("▶");
    connect(prev, &QPushButton::clicked, this, &MainWindow::onPrevFrameClick);
    connect(next, &QPushButton::clicked, this, &MainWindow::onNextFrameClick);

    m_frameLabel = new QLabel();

    m_timelineSlider = new QSlider(Qt::Horizontal);
    m_timelineSlider->setMinimum(1);
    m_timelineSlider->setMaximum(std::max(1, m_canvas->frameCount()));
    m_timelineSlider->setValue(m_canvas->currentFrameIndex() + 1);
    connect(m_timelineSlider, &QSlider::valueChanged, this, &MainWindow::onTimelineSliderChanged);

    QPushButton *add = new QPushButton("+");
    QPushButton *dup = new QPushButton("Copy");
    QPushButton *del = new QPushButton("Del");
    connect(add, &QPushButton::clicked, this, &MainWindow::onAddFrameClick);
    connect(dup, &QPushButton::clicked, this, &MainWindow::onDuplicateFrameClick);
    connect(del, &QPushButton::clicked, this, &MainWindow::onDeleteFrameClick);

    layout->addWidget(prev);
    layout->addWidget(next);
    layout->addWidget(m_frameLabel);
    layout->addWidget(m_timelineSlider, 1);
    layout->addWidget(add);
    layout->addWidget(dup);
    layout->addWidget(del);

    rootLayout->addWidget(bar);
    updateFrameLabel();
}

void MainWindow::updateTimelineSlider() {
    if (!m_timelineSlider) { return; }
    m_timelineSlider->blockSignals(true);
    m_timelineSlider->setMaximum(std::max(1, m_canvas->frameCount()));
    m_timelineSlider->setValue(m_canvas->currentFrameIndex() + 1);
    m_timelineSlider->blockSignals(false);
}



// ------ FUNCTIONS FOR UPDATING SETTINGS ------

void MainWindow::setBrushType(int type) {
    settings.brushType = type;
    m_canvas->settingsChanged();
}

void MainWindow::setFilterType(int type) {
    settings.filterType = type;
    m_canvas->settingsChanged();
}

void MainWindow::setUIntVal(std::uint8_t &setValue, int newValue) {
    setValue = newValue;
    m_canvas->settingsChanged();
}

void MainWindow::setIntVal(int &setValue, int newValue) {
    setValue = newValue;
    m_canvas->settingsChanged();
}

void MainWindow::setFloatVal(float &setValue, float newValue) {
    setValue = newValue;
    m_canvas->settingsChanged();
}

void MainWindow::setBoolVal(bool &setValue, bool newValue) {
    setValue = newValue;
    m_canvas->settingsChanged();
}


// ------ PUSH BUTTON FUNCTIONS ------

void MainWindow::onClearButtonClick() {
    m_canvas->resize(m_canvas->parentWidget()->size().width(), m_canvas->parentWidget()->size().height());
    m_canvas->clearCanvas();
}

void MainWindow::onFilterButtonClick() {
    m_canvas->filterImage();
}

void MainWindow::onRevertButtonClick() {
    m_canvas->loadImageFromFile(settings.imagePath);
}

void MainWindow::onUploadButtonClick() {
    // Get new image path selected by user
    QString file = QFileDialog::getOpenFileName(this, tr("Open Image"), QDir::homePath(), tr("Image Files (*.png *.jpg *.jpeg)"));
    if (file.isEmpty()) { return; }
    settings.imagePath = file;

    // Display new image
    m_canvas->loadImageFromFile(settings.imagePath);

    m_canvas->settingsChanged();
}

void MainWindow::onSaveButtonClick() {
    // Get new image path selected by user
    QString file = QFileDialog::getSaveFileName(this, tr("Save Image"), QDir::currentPath(), tr("Image Files (*.png *.jpg *.jpeg)"));
    if (file.isEmpty()) { return; }

    // Save image
    m_canvas->saveImageToFile(file);
}

void MainWindow::onPrevFrameClick() {
    if (m_canvas->previousFrame()) {
        updateFrameLabel();
    }
}

void MainWindow::onNextFrameClick() {
    if (m_canvas->nextFrame()) {
        updateFrameLabel();
    }
}

void MainWindow::onAddFrameClick() {
    m_canvas->addFrame(false);
    updateFrameLabel();
}

void MainWindow::onDuplicateFrameClick() {
    m_canvas->addFrame(true);
    updateFrameLabel();
}

void MainWindow::onDeleteFrameClick() {
    if (m_canvas->deleteCurrentFrame()) {
        updateFrameLabel();
    }
}

void MainWindow::onPrevLayerClick() {
    if (m_canvas->previousLayer()) {
        updateLayerLabel();
    }
}

void MainWindow::onNextLayerClick() {
    if (m_canvas->nextLayer()) {
        updateLayerLabel();
    }
}

void MainWindow::onAddLayerClick() {
    m_canvas->addLayer(false);
    updateLayerLabel();
}

void MainWindow::onDuplicateLayerClick() {
    m_canvas->addLayer(true);
    updateLayerLabel();
}

void MainWindow::onDeleteLayerClick() {
    if (m_canvas->deleteCurrentLayer()) {
        updateLayerLabel();
    }
}

void MainWindow::onLayerVisibilityToggled(bool checked) {
    if (m_canvas->setCurrentLayerVisibility(checked)) {
        updateLayerLabel();
    }
}

void MainWindow::onOnionPrevChanged(int value) {
    m_canvas->setOnionSkinPrev(value);
}

void MainWindow::onOnionNextChanged(int value) {
    m_canvas->setOnionSkinNext(value);
}

void MainWindow::onOnionAlphaChanged(double value) {
    m_canvas->setOnionSkinAlpha(static_cast<float>(value));
}

void MainWindow::onPlayPauseClick() {
    if (m_canvas->isPlaying()) {
        m_canvas->stopPlayback();
        if (m_playButton) { m_playButton->setText("Play"); }
    } else {
        m_canvas->startPlayback();
        if (m_playButton) { m_playButton->setText("Stop"); }
    }
}

void MainWindow::onFpsChanged(double value) {
    m_canvas->setPlaybackFps(value);
}

void MainWindow::onColorPick() {
    QColor initial(settings.brushColor.r, settings.brushColor.g, settings.brushColor.b, settings.brushColor.a);
    QColor chosen = QColorDialog::getColor(initial, this, "Select Brush Color", QColorDialog::DontUseNativeDialog);
    if (!chosen.isValid()) { return; }
    settings.brushColor.r = static_cast<std::uint8_t>(chosen.red());
    settings.brushColor.g = static_cast<std::uint8_t>(chosen.green());
    settings.brushColor.b = static_cast<std::uint8_t>(chosen.blue());
    updateColorButton(chosen);
    m_canvas->settingsChanged();
}

void MainWindow::onAlphaChanged(int value) {
    settings.brushColor.a = static_cast<std::uint8_t>(value);
    m_canvas->settingsChanged();
}

void MainWindow::onTimelineSliderChanged(int value) {
    m_canvas->setFrameIndex(value - 1);
}

void MainWindow::onWiggleToggled(bool checked) {
    m_canvas->setWiggleEnabled(checked);
}

void MainWindow::onWiggleAmpChanged(double value) {
    m_canvas->setWiggleAmplitude(static_cast<float>(value));
}

void MainWindow::onWiggleSpatialChanged(double value) {
    m_canvas->setWiggleSpatialFreq(static_cast<float>(value));
}

void MainWindow::onWiggleTemporalChanged(double value) {
    m_canvas->setWiggleTemporalFreq(static_cast<float>(value));
}
