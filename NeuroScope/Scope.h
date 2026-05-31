#pragma once

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QPen>
#include <vector>

class QSpinBox;
class QHBoxLayout;
class QVBoxLayout;

class Scope : public QWidget
{
    Q_OBJECT

public:
    explicit Scope(QWidget* parent = nullptr);

    void appendSamples(const QVector<double>& data, int channels, int frames);

    void setScale(int scaleUV);
    void setWindowSeconds(int secs);
    void setVisibleChannels(int count);
    void setSampleRate(int hz);

    void clearData();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:

    static constexpr int CH_LABEL_W = 52;
    static constexpr int TIME_BAR_H = 22;
    static constexpr int RULER_W = 2;

    // Colors
    static constexpr QRgb COL_BG = 0xFF1A1A2E;
    static constexpr QRgb COL_GRID = 0xFF2A2A4A;
    static constexpr QRgb COL_LABEL_BG = 0xFF12121E;
    static constexpr QRgb COL_RULER = 0xFFFFD700;
    static constexpr QRgb COL_TIME_TEXT = 0xFF9090B0;
    static constexpr QRgb COL_LABEL_TEXT = 0xFFCCCCDD;
    static constexpr QRgb COL_ZERO_LINE = 0xFF303055;

    static const QColor CHANNEL_COLORS[];
    static constexpr int NUM_CHANNEL_COLORS = 6;

    void drawBackground(QPainter& p, const QRect& plotRect);
    void drawGrid(QPainter& p, const QRect& plotRect);
    void drawSignals(QPainter& p, const QRect& plotRect);
    void drawRuler(QPainter& p, const QRect& plotRect);
    void drawTimeAxis(QPainter& p, const QRect& plotRect);
    void drawChannelLabels(QPainter& p, const QRect& plotRect);

    QString formatTime(double seconds) const;

    std::vector<std::vector<double>> _ring;
    std::vector<bool> _ringFull;

    int _channelCount = 0;
    int _sampleRate = 1000;
    int _scaleUV = 100;
    int _windowSeconds = 10;
    int _visChannels = 8;

    int windowSamples() const { return _windowSeconds * _sampleRate; }
    int _rulerPos = 0;
    int _pageCount = 0;

    // UI 
    QSpinBox* _scaleSpin = nullptr;
    QSpinBox* _windowSpin = nullptr;
    QSpinBox* _channelsSpin = nullptr;
    QRect _canvasRect;

};
