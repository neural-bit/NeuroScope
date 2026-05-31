#include "Scope.h"

#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <cmath>

const QColor Scope::CHANNEL_COLORS[] = {
    QColor(0, 229, 200),
    QColor(255, 180,  60),
    QColor(120, 160, 255),
    QColor(255,  90, 130),
    QColor(150, 230,  80),
    QColor(200, 110, 255),
};

Scope::Scope(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(400, 250);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    QWidget* toolbarWidget = new QWidget(this);
    toolbarWidget->setStyleSheet(
        "QWidget { background-color: #12121E; color: #CCCCDD; font-family: 'Consolas'; font-size: 11px; }"
        "QSpinBox { background-color: #1A1A2E; color: #00E5C8; border: 1px solid #2A2A4A; padding: 2px; border-radius: 3px; }"
        "QSpinBox::up-button, QSpinBox::down-button { width: 14px; }"
    );

    QHBoxLayout* toolbarLayout = new QHBoxLayout(toolbarWidget);
    toolbarLayout->setContentsMargins(8, 4, 8, 4);
    toolbarLayout->setSpacing(15);

    // Scale Control
    QLabel* scaleLabel = new QLabel("Scale (uV):", toolbarWidget);
    _scaleSpin = new QSpinBox(toolbarWidget);
    _scaleSpin->setFocusPolicy(Qt::NoFocus);
    _scaleSpin->setRange(10, 1000);
    _scaleSpin->setValue(_scaleUV);
    _scaleSpin->setSingleStep(10);
    toolbarLayout->addWidget(scaleLabel);
    toolbarLayout->addWidget(_scaleSpin);

    // Window Size Control
    QLabel* windowLabel = new QLabel("Window (sec):", toolbarWidget);
    _windowSpin = new QSpinBox(toolbarWidget);
    _windowSpin->setFocusPolicy(Qt::NoFocus);
    _windowSpin->setRange(1, 60);
    _windowSpin->setValue(_windowSeconds);
    toolbarLayout->addWidget(windowLabel);
    toolbarLayout->addWidget(_windowSpin);

    // Channels Control
    QLabel* channelsLabel = new QLabel("Channels:", toolbarWidget);
    _channelsSpin = new QSpinBox(toolbarWidget);
    _channelsSpin->setFocusPolicy(Qt::NoFocus);
    _channelsSpin->setRange(1, 64);
    _channelsSpin->setValue(_visChannels);
    toolbarLayout->addWidget(channelsLabel);
    toolbarLayout->addWidget(_channelsSpin);

    toolbarLayout->addStretch();
    mainLayout->addWidget(toolbarWidget);
    mainLayout->addStretch(1);

    connect(_scaleSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &Scope::setScale);
    connect(_windowSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &Scope::setWindowSeconds);
    connect(_channelsSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &Scope::setVisibleChannels);
}

void Scope::appendSamples(const QVector<double>& data, int channels, int frames)
{
    if (channels <= 0 || frames <= 0) return;

    const int maxSamples = windowSamples();

    if (channels != _channelCount || (int)_ring.empty() ||
        (!_ring.empty() && (int)_ring[0].size() != maxSamples))
    {
        _channelCount = channels;
        _ring.assign(channels, std::vector<double>(maxSamples, 0.0));
        _ringFull.assign(channels, false);
        _rulerPos = 0;
        _pageCount = 0;
    }

    for (int f = 0; f < frames; ++f)
    {
        for (int ch = 0; ch < channels; ++ch)
        {
            _ring[ch][_rulerPos] = data[f * channels + ch];
        }
        ++_rulerPos;
        if (_rulerPos >= maxSamples)
        {
            _rulerPos = 0;
            _pageCount++;
            std::fill(_ringFull.begin(), _ringFull.end(), true);
        }
    }

    update();
}

void Scope::setScale(int scaleUV)
{
    if (_scaleUV != scaleUV) 
    {
        _scaleUV = scaleUV;
        if (_scaleSpin && _scaleSpin->value() != scaleUV) _scaleSpin->setValue(scaleUV);
        update();
    }
}

void Scope::setWindowSeconds(int secs)
{
    int validSecs = qMax(1, secs);
    if (_windowSeconds != validSecs) 
    {
        _windowSeconds = validSecs;
        if (_windowSpin && _windowSpin->value() != validSecs) 
            _windowSpin->setValue(validSecs);

        const int maxSamples = windowSamples();
        _ring.assign(_channelCount, std::vector<double>(maxSamples, 0.0));
        _ringFull.assign(_channelCount, false);
        _rulerPos = 0;
        _pageCount = 0;
        update();
    }
}

void Scope::setVisibleChannels(int count)
{
    int validCount = qMax(1, count);
    if (_visChannels != validCount) 
    {
        _visChannels = validCount;
        if (_channelsSpin && _channelsSpin->value() != validCount) 
            _channelsSpin->setValue(validCount);
        update();
    }
}

void Scope::setSampleRate(int hz)
{
    _sampleRate = qMax(1, hz);
    update();
}

void Scope::clearData()
{
    for (auto& ch : _ring) 
        std::fill(ch.begin(), ch.end(), 0.0);
    std::fill(_ringFull.begin(), _ringFull.end(), false);
    _rulerPos = 0;
    _pageCount = 0;
    update();
}

void Scope::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);

    int topOffset = 0;
    QLayout* ly = layout();
    if (ly && ly->count() > 0) 
    {
        QWidget* toolbar = ly->itemAt(0)->widget();
        if (toolbar) 
        {
            topOffset = toolbar->geometry().bottom() + 1;
        }
    }

    _canvasRect = QRect(0, topOffset, width(), height() - topOffset);
    p.fillRect(_canvasRect, QColor(COL_BG));

    const QRect plotRect(
        _canvasRect.left() + CH_LABEL_W,
        _canvasRect.top(),
        _canvasRect.width() - CH_LABEL_W,
        _canvasRect.height() - TIME_BAR_H);

    drawBackground(p, plotRect);
    drawGrid(p, plotRect);
    drawSignals(p, plotRect);
    drawRuler(p, plotRect);
    drawChannelLabels(p, plotRect);
    drawTimeAxis(p, plotRect);
}

void Scope::resizeEvent(QResizeEvent* e)
{
    QWidget::resizeEvent(e);
    update();
}

void Scope::drawBackground(QPainter& p, const QRect& plotRect)
{
    p.fillRect(plotRect, QColor(0xFF1E1E34));
}

void Scope::drawGrid(QPainter& p, const QRect& plotRect)
{
    if (_channelCount <= 0) return;
    const int vis = qMin(_visChannels, _channelCount);
    if (vis <= 0) return;

    p.setPen(QPen(QColor(COL_GRID), 1, Qt::SolidLine));
    const double rowH = static_cast<double>(plotRect.height()) / vis;

    p.setPen(QPen(QColor(COL_ZERO_LINE), 1, Qt::DotLine));
    for (int i = 0; i < vis; ++i)
    {
        int y = plotRect.top() + static_cast<int>((i + 0.5) * rowH);
        p.drawLine(plotRect.left(), y, plotRect.right(), y);
    }

    p.setPen(QPen(QColor(COL_GRID), 1, Qt::SolidLine));
    for (int i = 1; i < vis; ++i)
    {
        int y = plotRect.top() + static_cast<int>(i * rowH);
        p.drawLine(plotRect.left(), y, plotRect.right(), y);
    }

    const int totalSamples = windowSamples();
    if (totalSamples <= 0) return;

    p.setPen(QPen(QColor(COL_GRID), 1, Qt::DotLine));
    for (int s = 1; s < _windowSeconds; ++s)
    {
        int x = plotRect.left() + (int)((double)s / _windowSeconds * plotRect.width());
        p.drawLine(x, plotRect.top(), x, plotRect.bottom());
    }
}

void Scope::drawSignals(QPainter& p, const QRect& plotRect)
{
    if (_channelCount <= 0 || _ring.empty()) return;
    const int vis = qMin(_visChannels, _channelCount);
    if (vis <= 0) return;
    const int totalSamples = windowSamples();
    if (totalSamples <= 0) return;

    const double rowH = static_cast<double>(plotRect.height()) / vis;
    const double xScale = static_cast<double>(plotRect.width()) / totalSamples;
    const double yScale = (rowH * 0.45) / static_cast<double>(qMax(1, _scaleUV));
    const int GAP_SAMPLES = qMax(4, (int)(0.015 * totalSamples));

    p.setRenderHint(QPainter::Antialiasing, true);

    for (int i = 0; i < vis; ++i)
    {
        if (i >= (int)_ring.size()) break;
        const auto& buf = _ring[i];
        if (buf.empty()) continue;

        const bool   full = (i < (int)_ringFull.size()) && _ringFull[i];
        const int    cap = (int)buf.size();
        const double yCentre = plotRect.top() + (i + 0.5) * rowH;

        int rowTop = plotRect.top() + (int)(i * rowH);
        int rowBot = plotRect.top() + (int)((i + 1) * rowH);
        p.fillRect(plotRect.left(), rowTop, plotRect.width(), rowBot - rowTop, QColor(0xFF1E1E34));

        p.setPen(QPen(QColor(COL_ZERO_LINE), 1, Qt::DotLine));
        int zy = (int)yCentre;
        p.drawLine(plotRect.left(), zy, plotRect.right(), zy);

        if (i < vis - 1)
        {
            p.setPen(QPen(QColor(COL_GRID), 1, Qt::SolidLine));
            p.drawLine(plotRect.left(), rowBot, plotRect.right(), rowBot);
        }
        p.setPen(QPen(QColor(COL_GRID), 1, Qt::DotLine));
        for (int s = 1; s < _windowSeconds; ++s)
        {
            int vx = plotRect.left() + (int)((double)s / _windowSeconds * plotRect.width());
            p.drawLine(vx, rowTop, vx, rowBot);
        }

        p.setPen(QPen(QColor(CHANNEL_COLORS[i % NUM_CHANNEL_COLORS]), 1.2f));

        if (!full)
        {
            if (_rulerPos < 2) continue;
            QPainterPath path;
            for (int s = 0; s < _rulerPos; ++s)
            {
                double x = plotRect.left() + s * xScale;
                double y = yCentre - buf[s] * yScale;
                if (s == 0) path.moveTo(x, y);
                else        path.lineTo(x, y);
            }
            p.drawPath(path);
        }
        else
        {
            if (_rulerPos > 0)
            {
                QPainterPath path;
                for (int s = 0; s < _rulerPos; ++s)
                {
                    double x = plotRect.left() + s * xScale;
                    double y = yCentre - buf[s] * yScale;
                    if (s == 0) path.moveTo(x, y);
                    else        path.lineTo(x, y);
                }
                p.drawPath(path);
            }

            const int gapEnd = _rulerPos + GAP_SAMPLES;
            if (gapEnd < cap)
            {
                QPainterPath path;
                bool started = false;
                for (int idx = gapEnd; idx < cap; ++idx)
                {
                    double x = plotRect.left() + idx * xScale;
                    double y = yCentre - buf[idx] * yScale;
                    if (!started) { path.moveTo(x, y); started = true; }
                    else { path.lineTo(x, y); }
                }
                p.drawPath(path);
            }
        }
    }
    p.setRenderHint(QPainter::Antialiasing, false);
}

void Scope::drawRuler(QPainter& p, const QRect& plotRect)
{
    const int totalSamples = windowSamples();
    if (totalSamples <= 0) return;

    int rulerSample = _rulerPos;
    if (rulerSample <= 0) return;

    double frac = static_cast<double>(rulerSample) / totalSamples;
    int x = plotRect.left() + static_cast<int>(frac * plotRect.width());

    p.setRenderHint(QPainter::Antialiasing, false);

    QColor glow(COL_RULER);
    glow.setAlpha(40);
    p.setPen(QPen(glow, 7));
    p.drawLine(x, plotRect.top(), x, plotRect.bottom());

    glow.setAlpha(80);
    p.setPen(QPen(glow, 4));
    p.drawLine(x, plotRect.top(), x, plotRect.bottom());

    p.setPen(QPen(QColor(COL_RULER), RULER_W));
    p.drawLine(x, plotRect.top(), x, plotRect.bottom());

    QPolygon tri;
    tri << QPoint(x - 5, plotRect.top())
        << QPoint(x + 5, plotRect.top())
        << QPoint(x, plotRect.top() + 8);
    p.setBrush(QColor(COL_RULER));
    p.setPen(Qt::NoPen);
    p.drawPolygon(tri);
    p.setBrush(Qt::NoBrush);
}

void Scope::drawChannelLabels(QPainter& p, const QRect& plotRect)
{
    if (_channelCount <= 0) return;
    const int vis = qMin(_visChannels, _channelCount);
    if (vis <= 0) return;

    const double rowH = static_cast<double>(plotRect.height()) / vis;

    QFont font("Consolas", 8);
    font.setBold(true);
    p.setFont(font);

    for (int i = 0; i < vis; ++i)
    {
        const QColor& accent = CHANNEL_COLORS[i % NUM_CHANNEL_COLORS];
        int yTop = plotRect.top() + static_cast<int>(i * rowH);
        int yBot = plotRect.top() + static_cast<int>((i + 1) * rowH);

        p.fillRect(_canvasRect.left(), yTop, CH_LABEL_W, yBot - yTop, QColor(COL_LABEL_BG));
        p.fillRect(_canvasRect.left(), yTop + 2, 3, yBot - yTop - 4, accent);

        QString label = QString("CH%1").arg(i+1);
        p.setPen(accent.lighter(130));
        p.drawText(QRect(_canvasRect.left() + 5, yTop, CH_LABEL_W - 5, (int)rowH),
            Qt::AlignVCenter | Qt::AlignLeft, label);
    }
}

void Scope::drawTimeAxis(QPainter& p, const QRect& plotRect)
{
    const QRect barRect(_canvasRect.left(), _canvasRect.bottom() - TIME_BAR_H + 1, _canvasRect.width(), TIME_BAR_H);
    p.fillRect(barRect, QColor(COL_LABEL_BG));

    p.setPen(QPen(QColor(COL_GRID), 1));
    p.drawLine(barRect.left(), barRect.top(), barRect.right(), barRect.top());

    QFont font("Consolas", 8);
    p.setFont(font);
    p.setPen(QColor(COL_TIME_TEXT));

    const int totalSamples = windowSamples();
    if (totalSamples <= 0) return;

    // Determine the base time offset for the current page segment
    double baseTimeOffset = _pageCount * _windowSeconds;

    int numLabels = qMin(_windowSeconds, 10) + 1;
    for (int i = 0; i <= numLabels; ++i)
    {
        double frac = static_cast<double>(i) / numLabels;
        int x = plotRect.left() + static_cast<int>(frac * plotRect.width());

        p.drawLine(x, barRect.top(), x, barRect.top() + 4);

        double tSec = baseTimeOffset + (frac * _windowSeconds);

        int roundedSeconds = static_cast<int>(std::round(tSec));
        QString label = formatTime(roundedSeconds);

        QFontMetrics fm(font);
        int lw = fm.horizontalAdvance(label);
        int lx = x - lw / 2;
        lx = qBound(plotRect.left(), lx, plotRect.right() - lw);
        p.drawText(lx, barRect.top() + 5 + fm.ascent(), label);
    }
}

QString Scope::formatTime(double seconds) const
{
    int s = static_cast<int>(std::round(seconds));
    int m = s / 60;
    s %= 60;
    if (m > 0)
        return QString("%1:%2").arg(m).arg(s, 2, 10, QLatin1Char('0'));
    else
        return QString("%1s").arg(s);
}
