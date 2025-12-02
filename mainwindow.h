#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSlider>
#include <QSpinBox>
#include <QRadioButton>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QBoxLayout>
#include <QColor>

#include "canvas2d.h"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    MainWindow();

private:
    void setupCanvas2D();
    Canvas2D *m_canvas;

    void addHeading(QBoxLayout *layout, QString text);
    void addLabel(QBoxLayout *layout, QString text);
    void addRadioButton(QBoxLayout *layout, QString text, bool value, auto function);
    void addSpinBox(QBoxLayout *layout, QString text, int min, int max, int step, int val, auto function);
    void addDoubleSpinBox(QBoxLayout *layout, QString text, double min, double max, double step, double val, int decimal, auto function);
    void addPushButton(QBoxLayout *layout, QString text, auto function);
    void addCheckBox(QBoxLayout *layout, QString text, bool value, auto function);
    void addTimelineControls(QBoxLayout *layout);
    void updateFrameLabel();
    void addLayerControls(QBoxLayout *layout);
    void updateLayerLabel();
    void addOnionControls(QBoxLayout *layout);
    void addPlaybackControls(QBoxLayout *layout);
    void addColorPicker(QBoxLayout *layout);
    void updateColorButton(const QColor &color);
    void addTimelineBar(QVBoxLayout *rootLayout);
    void updateTimelineSlider();
    void addWiggleControls(QBoxLayout *layout);

private slots:
    void setBrushType(int type);
    void setFilterType(int type);

    void setUIntVal(std::uint8_t &setValue, int newValue);
    void setIntVal(int &setValue, int newValue);
    void setFloatVal(float &setValue, float newValue);
    void setBoolVal(bool &setValue, bool newValue);

    void onClearButtonClick();
    void onFilterButtonClick();
    void onRevertButtonClick();
    void onUploadButtonClick();
    void onSaveButtonClick();
    void onPrevFrameClick();
    void onNextFrameClick();
    void onAddFrameClick();
    void onDuplicateFrameClick();
    void onDeleteFrameClick();
    void onPrevLayerClick();
    void onNextLayerClick();
    void onAddLayerClick();
    void onDuplicateLayerClick();
    void onDeleteLayerClick();
    void onLayerVisibilityToggled(bool checked);
    void onOnionPrevChanged(int value);
    void onOnionNextChanged(int value);
    void onOnionAlphaChanged(double value);
    void onPlayPauseClick();
    void onFpsChanged(double value);
    void onColorPick();
    void onAlphaChanged(int value);
    void onTimelineSliderChanged(int value);
    void onWiggleToggled(bool checked);
    void onWiggleAmpChanged(double value);
    void onWiggleSpatialChanged(double value);
    void onWiggleTemporalChanged(double value);

private:
    QLabel *m_frameLabel = nullptr;
    QLabel *m_layerLabel = nullptr;
    QCheckBox *m_layerVisibleBox = nullptr;
    QPushButton *m_playButton = nullptr;
    QPushButton *m_colorButton = nullptr;
    QSlider *m_alphaSlider = nullptr;
    QSlider *m_timelineSlider = nullptr;
};
#endif // MAINWINDOW_H
