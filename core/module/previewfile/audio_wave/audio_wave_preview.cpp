#include "audio_wave_preview.h"

#include "core/libraryload/multimedia_loader.h"

#include <QtEndian>
#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>
#include <QPolygonF>
#include <math.h>

#include <QtConcurrent/QtConcurrent>

namespace
{
const int BAR_HEIGHT = 20;
const int MARKER_HIT_PX = 10;
const qint64 SEEK_STEP_MS = 5000;
}

Audio_Wave_Preview::Audio_Wave_Preview()
{
    decoder = Multimedia_Loader::instance()->createAudioDecoder(nullptr);

    Multimedia_Loader::instance()->setAudioDecoderBufferReadyCallback(decoder, [this](const QByteArray &data, int m_sampleRate, int channels, int sampleSize, int sampleType)
    {
        m_hasReceivedData = true;

        if (m_sampleRate > 0)
        {
            sampleRate = m_sampleRate;
        }
        else if (sampleRate <= 0)
        {
            sampleRate = 44100;
        }

        const int bytesPerSample = sampleSize / 8;
        const int totalFrames = data.size() / (channels * bytesPerSample);
        if (totalFrames <= 0)
        {
            return;
        }

        // 新的解码器契约:Float32 interleaved (3)
        if (sampleType != 3 || bytesPerSample != 4)
        {
            return;
        }

        const float *ptr = reinterpret_cast<const float *>(data.constData());

        // 按声道拆分
        if (channels == 1)
        {
            const int oldSize = m_samples.channel0.size();
            m_samples.channel0.resize(oldSize + totalFrames);
            std::copy(ptr, ptr + totalFrames, m_samples.channel0.begin() + oldSize);
        }
        else
        {
            const int old0 = m_samples.channel0.size();
            const int old1 = m_samples.channel1.size();
            m_samples.channel0.resize(old0 + totalFrames);
            m_samples.channel1.resize(old1 + totalFrames);
            for (int i = 0; i < totalFrames; ++i)
            {
                m_samples.channel0[old0 + i] = ptr[i * channels];
                m_samples.channel1[old1 + i] = ptr[i * channels + 1];
            }
        }
    });
    Multimedia_Loader::instance()->setAudioDecoderFinishedCallback(decoder, [this]()
    {
        m_samples.channel0.shrink_to_fit();
        m_samples.channel1.shrink_to_fit();

        if (!m_hasReceivedData)
        {
            handleDecodeError();
            return;
        }

        handleDecodeFinished();
    });
}
Audio_Wave_Preview::~Audio_Wave_Preview()
{
    if (decoder)
    {
        Multimedia_Loader::instance()->destroyAudioDecoder(decoder);
    }
    m_samples.channel0.clear();
    m_samples.channel1.clear();
    m_samples.channel0.shrink_to_fit();
    m_samples.channel1.shrink_to_fit();
}
void Audio_Wave_Preview::setSource(const QString &fileName)
{
    Multimedia_Loader::instance()->decoderStop(decoder);
    sampleRate = 0;
    m_samples.channel0.clear();
    m_samples.channel1.clear();
    m_samples.channel0.shrink_to_fit();
    m_samples.channel1.shrink_to_fit();
    m_hasReceivedData = false;
    Multimedia_Loader::instance()->decoderSetSourceFilename(decoder, fileName);
    Multimedia_Loader::instance()->decoderStart(decoder);
}
void Audio_Wave_Preview::handleDecodeFinished()
{
    //交给后生去做
}
void Audio_Wave_Preview::handleDecodeError()
{}

Audio_Wave_Widget::Audio_Wave_Widget(QWidget *parent)
    : QWidget(parent)
    , Audio_Wave_Preview()
{
    hide();
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    connect(this, &Audio_Wave_Widget::compressionFinished, this, &Audio_Wave_Widget::onCompressionFinished, Qt::QueuedConnection);
}
void Audio_Wave_Widget::resetZoom()
{
    scale = 1.0;
    offset_x = 0;
    m_cacheDirty = true;
    update();
}
void Audio_Wave_Widget::clear()
{
    m_samples.channel0.clear();
    m_samples.channel1.clear();
    totalFrames = 0;
    m_hasData = false;
    offset_x = 0;
    scale = 1.0;
    currentPosFrame = -1;
    m_lastPositionMs = 0;
    m_mediaDurationMs = 0;
    m_compressFactor = 1;
    m_dragging = false;
    m_draggingMarker = false;
    m_hoverLeftArrow = false;
    m_hoverRightArrow = false;
    update();
}
void Audio_Wave_Widget::setType(int type, const QFileInfo &fileinfo)
{
    if (static_cast<show_data_type>(type) == m_show_data_type)
    {
        return;
    }
    if (m_show_data_type == show_data_type::Unknown)
    {
        m_show_data_type = static_cast<show_data_type>(type);
        setFileInfo(fileinfo);
        return;
    }
    m_show_data_type = static_cast<show_data_type>(type);
    scale = 1.0;
    offset_x = 0;
    m_cacheDirty = true;
    if (type == 0)
    {
        clear();
    }
    else
    {
        update();
    }
}
void Audio_Wave_Widget::save(QSettings *settings, QString Token)
{
    if (left_color.rgba() != QColor(255, 176, 176, 255).rgba()) settings->setValue(Token + "left_color", left_color.rgba());
    if (right_color.rgba() != QColor(72, 226, 237, 255).rgba()) settings->setValue(Token + "right_color", right_color.rgba());
    if (!qFuzzyCompare(max_samples_size_factor, 2)) settings->setValue(Token + "max_samples_size_factor", max_samples_size_factor);
    if (currentPos_color.rgba() != QColor(255, 0, 0, 255).rgba()) settings->setValue(Token + "currentPos_color", currentPos_color.rgba());
    if (bar_color.rgba() != QColor(255, 255, 255, 50).rgba()) settings->setValue(Token + "bar_color", bar_color.rgba());
    if (arrow_color.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue(Token + "arrow_color", arrow_color.rgba());
    if (arrow_hover_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue(Token + "arrow_hover_color", arrow_hover_color.rgba());
}
void Audio_Wave_Widget::load(QSettings *settings, QString Token)
{
    left_color = QColor::fromRgba(settings->value(Token + "left_color", QColor(255, 176, 176, 255).rgba()).toUInt());
    right_color = QColor::fromRgba(settings->value(Token + "right_color", QColor(72, 226, 237, 255).rgba()).toUInt());
    max_samples_size_factor = settings->value(Token + "max_samples_size_factor", 2).toDouble();
    currentPos_color = QColor::fromRgba(settings->value(Token + "currentPos_color", QColor(255, 0, 0, 255).rgba()).toUInt());
    bar_color = QColor::fromRgba(settings->value(Token + "bar_color", QColor(255, 255, 255, 50).rgba()).toUInt());
    arrow_color = QColor::fromRgba(settings->value(Token + "arrow_color", QColor(0, 0, 0, 255).rgba()).toUInt());
    arrow_hover_color = QColor::fromRgba(settings->value(Token + "arrow_hover_color", QColor(0, 170, 255, 255).rgba()).toUInt());
}
void Audio_Wave_Widget::setSource(const QString &fileName)
{
    ++m_compressVersion;

    m_lastPositionMs = 0;
    currentPosFrame = -1;

    Multimedia_Loader::instance()->decoderStop(decoder);
    {
        QMutexLocker locker(&m_sampleMutex);
        m_samples.channel0.clear();
        m_samples.channel1.clear();
        m_samples.channel0.shrink_to_fit();
        m_samples.channel1.shrink_to_fit();
    }

    Audio_Wave_Preview::setSource(fileName);
}
void Audio_Wave_Widget::force_update()
{
    if (m_show_data_type == show_data_type::Unknown)
    {
        return;
    }
    m_cacheDirty = true;
    update();
}
QColor Audio_Wave_Widget::get_left_color()
{
    return left_color;
}
QColor Audio_Wave_Widget::get_right_color()
{
    return right_color;
}
double Audio_Wave_Widget::get_max_samples_size_factor()
{
    return max_samples_size_factor;
}
QColor Audio_Wave_Widget::get_currentPos_color()
{
    return currentPos_color;
}
QColor Audio_Wave_Widget::get_bar_color()
{
    return bar_color;
}
QColor Audio_Wave_Widget::get_arrow_color()
{
    return arrow_color;
}
QColor Audio_Wave_Widget::get_arrow_hover_color()
{
    return arrow_hover_color;
}
void Audio_Wave_Widget::setMediaDurationMs(qint64 ms)
{
    if (m_mediaDurationMs == ms)
    {
        return;
    }
    m_mediaDurationMs = ms;
    m_cacheDirty = true;
    update();
}
void Audio_Wave_Widget::setFileInfo(const QFileInfo &fileinfo)
{
    if (m_show_data_type == show_data_type::Unknown)
    {
        return;
    }

    if (!fileinfo.isReadable())
    {
        m_decodeFailed = true;
        m_hasData = false;
        totalFrames = 0;
        update();
        emit setTextToPreviewFileWidgetSignal(tr("音频解析失败"));
        return;
    }
    m_decodeFailed = false;

    emit setTextToPreviewFileWidgetSignal(tr("等待接受数据"));

    setSource(fileinfo.filePath());
}
void Audio_Wave_Widget::setPosition(qint64 position)
{
    // 用户正在拖动标线时，忽略外部的播放位置通知，避免标线被拽回
    if (m_draggingMarker)
    {
        return;
    }

    m_lastPositionMs = position;

    if (sampleRate <= 0 || totalFrames == 0)
    {
        return;
    }

    qint64 totalMs = m_mediaDurationMs;
    if (totalMs <= 0)
    {
        totalMs = static_cast<qint64>(totalFrames) * m_compressFactor * 1000 / sampleRate;
    }
    if (totalMs <= 0)
    {
        return;
    }

    double ratio = static_cast<double>(position) / static_cast<double>(totalMs);
    if (ratio < 0.0)
    {
        ratio = 0.0;
    }
    if (ratio > 1.0)
    {
        ratio = 1.0;
    }

    qint64 posFrame = static_cast<qint64>(ratio * static_cast<double>(totalFrames));
    if (posFrame < 0)
    {
        posFrame = 0;
    }

    if (posFrame >= totalFrames)
    {
        posFrame = totalFrames - 1;
    }

    if (posFrame == currentPosFrame)
    {
        return;
    }

    currentPosFrame = posFrame;
    update();
}
double Audio_Wave_Widget::computeSamplesPerPixel() const
{
    if (totalFrames == 0 || width() <= 0)
    {
        return 1.0;
    }
    double samplesPerPixel = static_cast<double>(totalFrames) / (width() * scale);
    if (samplesPerPixel < 1.0)
    {
        samplesPerPixel = 1.0;
    }
    return samplesPerPixel;
}
double Audio_Wave_Widget::computeMarkerX() const
{
    if (currentPosFrame < 0 || totalFrames == 0 || width() <= 0)
    {
        return -1.0;
    }
    double samplesPerPixel = computeSamplesPerPixel();
    return (static_cast<double>(currentPosFrame) - static_cast<double>(offset_x)) / samplesPerPixel;
}
qint64 Audio_Wave_Widget::frameToMs(qint64 frame) const
{
    if (totalFrames <= 0)
    {
        return 0;
    }
    qint64 totalMs = m_mediaDurationMs;
    if (totalMs <= 0)
    {
        if (sampleRate <= 0)
        {
            return 0;
        }
        totalMs = static_cast<qint64>(totalFrames) * m_compressFactor * 1000 / sampleRate;
    }
    double ratio = static_cast<double>(frame) / static_cast<double>(totalFrames);
    if (ratio < 0.0)
    {
        ratio = 0.0;
    }
    if (ratio > 1.0)
    {
        ratio = 1.0;
    }
    return static_cast<qint64>(ratio * static_cast<double>(totalMs));
}
qint64 Audio_Wave_Widget::msToFrame(qint64 ms) const
{
    if (totalFrames <= 0)
    {
        return 0;
    }
    qint64 totalMs = m_mediaDurationMs;
    if (totalMs <= 0)
    {
        if (sampleRate <= 0)
        {
            return 0;
        }
        totalMs = static_cast<qint64>(totalFrames) * m_compressFactor * 1000 / sampleRate;
    }
    if (totalMs <= 0)
    {
        return 0;
    }
    double ratio = static_cast<double>(ms) / static_cast<double>(totalMs);
    if (ratio < 0.0)
    {
        ratio = 0.0;
    }
    if (ratio > 1.0)
    {
        ratio = 1.0;
    }
    return static_cast<qint64>(ratio * static_cast<double>(totalFrames));
}
qint64 Audio_Wave_Widget::xToFrame(int x) const
{
    if (totalFrames <= 0)
    {
        return 0;
    }
    double samplesPerPixel = computeSamplesPerPixel();
    double sample = static_cast<double>(offset_x) + static_cast<double>(x) * samplesPerPixel;
    if (sample < 0.0)
    {
        sample = 0.0;
    }
    if (sample > static_cast<double>(totalFrames - 1))
    {
        sample = static_cast<double>(totalFrames - 1);
    }
    return static_cast<qint64>(sample);
}
bool Audio_Wave_Widget::hitArrow(const QPoint &p, bool left) const
{
    int w = width();
    int h = height();
    if (w <= 0 || h <= 0)
    {
        return false;
    }
    int size = BAR_HEIGHT - 8;
    if (size < 6)
    {
        size = 6;
    }
    double cx;
    if (left)
    {
        cx = 4 + size / 2.0;
    }
    else
    {
        cx = w - 4 - size / 2.0;
    }
    QRectF r(cx - size / 2.0 - 3.0, 0.0, size + 6.0, BAR_HEIGHT);
    if (r.contains(p.x(), p.y()))
    {
        return true;
    }
    r.moveTop(h - BAR_HEIGHT);
    return r.contains(p.x(), p.y());
}
void Audio_Wave_Widget::paintEvent(QPaintEvent *event)
{
    (void) event;
    if (m_show_data_type == show_data_type::Unknown)
    {
        return;
    }
    if (m_decodeFailed)
    {
        return;
    }
    if (!m_hasData || totalFrames == 0)
    {
        return;
    }
    int w = width();
    int h = height();
    if (w <= 0 || h <= 0)
    {
        return;
    }

    //检查缓存是否需要更新
    if (m_cacheDirty || w != m_lastWidth || h != m_lastHeight || !qFuzzyCompare(scale, m_lastScale) || offset_x != m_lastOffset || totalFrames != m_lastTotalFrames)
    {
        updateCache();
        m_lastWidth = w;
        m_lastHeight = h;
        m_lastScale = scale;
        m_lastOffset = offset_x;
        m_lastTotalFrames = totalFrames;
        m_cacheDirty = false;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 绘制缓存图像（波形）
    if (!m_cachedPixmap.isNull() && m_cachedPixmap.size() == size())
    {
        painter.drawPixmap(0, 0, m_cachedPixmap);
    }

    // 绘制上下栏与箭头
    drawBars(painter);

    // 绘制播放位置线 + 三角形
    if (currentPosFrame >= 0 && currentPosFrame < totalFrames)
    {
        double x = computeMarkerX();
        if (x >= 0.0 && x < static_cast<double>(w))
        {
            double drawX = x;
            if (drawX < 0.5)
            {
                drawX = 0.5;
            }
            if (drawX > w - 0.5)
            {
                drawX = w - 0.5;
            }
         double triHeight = BAR_HEIGHT - 2.0;
         double topCenterY = 1.0 + triHeight * 2.0 / 3.0;
         double bottomCenterY = h - 1.0 - triHeight / 3.0;
         painter.setPen(currentPos_color);
         painter.drawLine(QPointF(drawX, topCenterY), QPointF(drawX, bottomCenterY));
         // 上下等边三角形（垂线对齐标线）
         drawMarkerTriangle(painter, drawX, true);
         drawMarkerTriangle(painter, drawX, false);
        }
    }
}
void Audio_Wave_Widget::drawBars(QPainter &painter)
{
    int w = width();
    int h = height();
    if (w <= 0 || h <= 0)
    {
        return;
    }

    // 上下背景栏
    painter.fillRect(0, 0, w, BAR_HEIGHT, bar_color);
    painter.fillRect(0, h - BAR_HEIGHT, w, BAR_HEIGHT, bar_color);

    // 上下左右箭头
    drawArrow(painter, true, 0, m_hoverLeftArrow);
    drawArrow(painter, false, 0, m_hoverRightArrow);
    drawArrow(painter, true, h - BAR_HEIGHT, m_hoverLeftArrow);
    drawArrow(painter, false, h - BAR_HEIGHT, m_hoverRightArrow);
}
void Audio_Wave_Widget::drawArrow(QPainter &painter, bool left, int barY, bool hovered)
{
    int w = width();
    int size = BAR_HEIGHT - 8;
    if (size < 6)
    {
        size = 6;
    }
    double cx;
    if (left)
    {
        cx = 4 + size / 2.0;
    }
    else
    {
        cx = w - 4 - size / 2.0;
    }
    double cy = barY + BAR_HEIGHT / 2.0;
    double half = size / 2.0;

    QPen pen(hovered ? arrow_hover_color : arrow_color, 2);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    QPolygonF poly;
    if (left)
    {
        poly << QPointF(cx + half * 0.6, cy - half)
             << QPointF(cx - half * 0.6, cy)
             << QPointF(cx + half * 0.6, cy + half);
    }
    else
    {
        poly << QPointF(cx - half * 0.6, cy - half)
             << QPointF(cx + half * 0.6, cy)
             << QPointF(cx - half * 0.6, cy + half);
    }
    painter.drawPolyline(poly);
}
void Audio_Wave_Widget::drawMarkerTriangle(QPainter &painter, double x, bool top)
{
    int h = height();
    if (h <= BAR_HEIGHT * 2)
    {
        return;
    }
    double triHeight = BAR_HEIGHT - 2.0;
    double side = triHeight * 2.0 / sqrt(3.0);
    double halfSide = side / 2.0;

    QPolygonF tri;
    if (top)
    {
        tri << QPointF(x - halfSide, 1.0)
            << QPointF(x + halfSide, 1.0)
            << QPointF(x, 1.0 + triHeight);
    }
    else
    {
        double baseY = h - 1.0;
        tri << QPointF(x - halfSide, baseY)
            << QPointF(x + halfSide, baseY)
            << QPointF(x, h - 1.0 - triHeight);
    }

    painter.setBrush(currentPos_color);
    painter.setPen(Qt::NoPen);
    painter.drawPolygon(tri);
}
void Audio_Wave_Widget::updateCache()
{
    if (!m_hasData || totalFrames == 0)
    {
        return;
    }
    int w = width();
    int h = height();
    if (w <= 0 || h <= 0)
    {
        return;
    }
    QPixmap pixmap(w, h);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);

    double samplesPerPixel = computeSamplesPerPixel();
    double visibleSamples = w * samplesPerPixel;
    if (visibleSamples > totalFrames)
    {
        visibleSamples = totalFrames;
    }
    int start = offset_x;
    if (start < 0)
    {
        start = 0;
    }
    if (start + visibleSamples > totalFrames)
    {
        start = static_cast<int>(totalFrames - static_cast<long long>(visibleSamples));
    }
    if (start < 0)
    {
        start = 0;
    }

    int top = BAR_HEIGHT;
    int bottom = h - BAR_HEIGHT;
    if (bottom - top < 4)
    {
        m_cachedPixmap = pixmap;
        return;
    }
    int usableHeight = bottom - top;
    int halfHeight = usableHeight / 2;

    if (!m_samples.channel0.isEmpty())
    {
        drawChannel(painter, m_samples.channel0, start, samplesPerPixel, w, halfHeight, top, true, left_color, m_show_data_type);
    }
    if (!m_samples.channel1.isEmpty())
    {
        drawChannel(painter, m_samples.channel1, start, samplesPerPixel, w, halfHeight, top + halfHeight, false, right_color, m_show_data_type);
    }
    m_cachedPixmap = pixmap;
}
void Audio_Wave_Widget::drawChannel(QPainter &painter, const QVector<float> &data, int start, double samplesPerPixel, int width, int height, int yOffset, bool up, const QColor &color, show_data_type type)
{
    if (data.isEmpty() || height <= 0)
    {
        return;
    }
    QPen pen(color, 1);
    painter.setPen(pen);

    double centerY = yOffset + height / 2.0;
    double amplitude = height / 2.0 - 2.0;//留边距

    QVector<QLineF> lines;
    lines.reserve(width);
    for (int x = 0; x < width; ++x)
    {
        int iStart = static_cast<int>(start + x * samplesPerPixel);
        int iEnd = static_cast<int>(start + (x + 1) * samplesPerPixel);
        if (iStart >= data.size())
        {
            break;
        }

        if (iEnd > data.size())
        {
            iEnd = data.size();
        }
        if (iStart == iEnd)
        {
            continue;
        }
        switch (type)
        {
        case show_data_type::RMS:
        {
            float left_rms = 0.0f;
            for (int i = iStart; i < iEnd; ++i)
            {
                left_rms += data[i] * data[i];
            }
            left_rms = sqrtf(left_rms / (iEnd - iStart));
            const float silence_threshold = 1e-6f; // -120 dB
            if (left_rms < silence_threshold)
            {
                left_rms = silence_threshold;
            }

            double yMax = 0, yMin = 0;
            if (up)
            {
                yMax = centerY - static_cast<double>(left_rms) * amplitude;
                yMin = yOffset + height;
            }
            else
            {
                yMax = centerY + static_cast<double>(left_rms) * amplitude;
                yMin = yOffset;
            }
            lines.append(QLineF(QPointF(x, yMin), QPointF(x, yMax)));
            break;
        }
        case show_data_type::dB:
        {
            float left_rms = 0.0f;
            for (int i = iStart; i < iEnd; ++i)
            {
                left_rms += data[i] * data[i];
            }
            left_rms = sqrtf(left_rms / (iEnd - iStart));
            const float silence_threshold = 1e-6f; // -120 dB
            if (left_rms < silence_threshold)
            {
                left_rms = silence_threshold;
            }

            float left_db = (20 * log10f(left_rms) + 120) / 120.0f;

            double yMax = 0, yMin = 0;
            if (up)
            {
                yMax = centerY - static_cast<double>(left_db) * amplitude;
                yMin = yOffset + height;
            }
            else
            {
                yMax = centerY + static_cast<double>(left_db) * amplitude;
                yMin = yOffset;
            }
            lines.append(QLineF(QPointF(x, yMin), QPointF(x, yMax)));
            break;
        }
        default:
        {
            float minVal = 1.0f, maxVal = -1.0f;
            for (int i = iStart; i < iEnd; ++i)
            {
                float val = data[i];
                if (val < minVal)
                {
                    minVal = val;
                }
                if (val > maxVal)
                {
                    maxVal = val;
                }
            }

            double yMax = 0, yMin = 0;

            if (up)
            {
                yMin = centerY - static_cast<double>(maxVal) * amplitude;
                yMax = centerY - static_cast<double>(minVal) * amplitude;
            }
            else
            {
                yMin = centerY + static_cast<double>(maxVal) * amplitude;
                yMax = centerY + static_cast<double>(minVal) * amplitude;
            }
            lines.append(QLineF(QPointF(x, yMin), QPointF(x, yMax)));
            break;
        }
        }
    }
    painter.drawLines(lines);
}
void Audio_Wave_Widget::wheelEvent(QWheelEvent *event)
{
    if (!m_hasData || totalFrames == 0)
    {
        event->ignore();
        return;
    }

    int numDegrees = event->angleDelta().y() / 8;
    int numSteps = numDegrees / 15;
    double zoomFactor = (numSteps > 0) ? scaleFactor : (1.0 / scaleFactor);

    double mouseX = event->position().x();
    double samplesPerPixel = computeSamplesPerPixel();
    double mouseSample = offset_x + mouseX * samplesPerPixel;
    scale *= zoomFactor;
    if (scale < 1.0)
    {
        scale = 1.0;
    }
    double newSamplesPerPixel = static_cast<double>(totalFrames) / (width() * scale);
    if (newSamplesPerPixel < 1.0)
    {
        newSamplesPerPixel = 1.0;
    }
    int newOffset = static_cast<int>(mouseSample - mouseX * newSamplesPerPixel);
    double visibleSamples = width() * newSamplesPerPixel;
    if (visibleSamples > totalFrames)
    {
        visibleSamples = totalFrames;
    }
    newOffset = qBound(0, newOffset, static_cast<int>(totalFrames - visibleSamples));
    offset_x = newOffset;
    m_cacheDirty = true;
    update();
    event->accept();
}
void Audio_Wave_Widget::mousePressEvent(QMouseEvent *event)
{
    if (!m_hasData || totalFrames == 0)
    {
        event->accept();
        return;
    }

    QPoint pos = event->pos();

    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    // 1) 标线判定优先：左键在标线 10px 内，直接进入拖动标线
    if (event->button() == Qt::LeftButton && currentPosFrame >= 0 && currentPosFrame < totalFrames)
    {
        double mx = computeMarkerX();
        if (mx >= 0.0 && qAbs(static_cast<double>(pos.x()) - mx) <= static_cast<double>(MARKER_HIT_PX))
        {
            m_draggingMarker = true;
            event->accept();
            return;
        }
    }

    // 2) 左键点击箭头：-5s / +5s
    if (event->button() == Qt::LeftButton)
    {
        if (hitArrow(pos, true))
        {
            qint64 newMs = m_lastPositionMs - SEEK_STEP_MS;
            if (newMs < 0)
            {
                newMs = 0;
            }
            emit seekRequested(newMs);
            event->accept();
            return;
        }
        if (hitArrow(pos, false))
        {
            qint64 newMs = m_lastPositionMs + SEEK_STEP_MS;
            emit seekRequested(newMs);
            event->accept();
            return;
        }
    }

    // 3) 其余情况（左键10px外，或非左键）：拖动波形图
    m_dragging = true;
    m_dragStartX = pos.x();
    m_dragStartOffset = offset_x;
    event->accept();
}
void Audio_Wave_Widget::mouseMoveEvent(QMouseEvent *event)
{
    QPoint pos = event->pos();

    if (m_draggingMarker)
    {
        currentPosFrame = xToFrame(pos.x());
        update();
        event->accept();
        return;
    }

    if (m_dragging)
    {
        int deltaX = pos.x() - m_dragStartX;
        double samplesPerPixel = computeSamplesPerPixel();
        int deltaSamples = static_cast<int>(deltaX * samplesPerPixel);
        int newOffset = m_dragStartOffset - deltaSamples;
        double visibleSamples = width() * samplesPerPixel;
        if (visibleSamples > totalFrames)
        {
            visibleSamples = totalFrames;
        }
        newOffset = qBound(0, newOffset, static_cast<int>(totalFrames - visibleSamples));
        offset_x = newOffset;
        m_cacheDirty = true;
        update();
        event->accept();
        return;
    }

    // 箭头悬停状态
    bool hl = hitArrow(pos, true);
    bool hr = hitArrow(pos, false);
    if (hl != m_hoverLeftArrow || hr != m_hoverRightArrow)
    {
        m_hoverLeftArrow = hl;
        m_hoverRightArrow = hr;
        update();
    }
    event->accept();
}
void Audio_Wave_Widget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        if (m_draggingMarker)
        {
            m_draggingMarker = false;
            // 拖动结束：本地位置同步为拖动结果，避免后续点箭头时基准偏移
            qint64 newMs = frameToMs(currentPosFrame);
            m_lastPositionMs = newMs;
            emit seekRequested(newMs);
        }
    }
    // 任何按键释放都停止波形拖动
    m_dragging = false;
    event->accept();
}
void Audio_Wave_Widget::leaveEvent(QEvent *event)
{
    (void) event;
    if (m_hoverLeftArrow || m_hoverRightArrow)
    {
        m_hoverLeftArrow = false;
        m_hoverRightArrow = false;
        update();
    }
}

void Audio_Wave_Widget::handleDecodeFinished()
{
    uint64_t currentVersion = ++m_compressVersion;

    QVector<float> ch0, ch1;
    {
        QMutexLocker locker(&m_sampleMutex);
        ch0 = std::move(m_samples.channel0);
        ch1 = std::move(m_samples.channel1);
    }

    const double maxFactor = max_samples_size_factor;

    QFuture<void> future = QtConcurrent::run([this, maxFactor, currentVersion](QVector<float> ch0, QVector<float> ch1)
    {
        const int MAX_SAMPLES_PER_CHANNEL = static_cast<int>(maxFactor * 1024 * 1024) / 4;
        int size0 = ch0.size();
        int size1 = ch1.size();
        int maxSize = qMax(size0, size1);
        int compress = 1;

        QVector<float> out0, out1;

        if (maxSize > MAX_SAMPLES_PER_CHANNEL)
        {
            compress = (maxSize + MAX_SAMPLES_PER_CHANNEL - 1) / MAX_SAMPLES_PER_CHANNEL;

            if (size0 > 0)
            {
                out0.reserve((size0 + compress - 1) / compress);
                for (int i = 0; i < size0; i += compress)
                {
                    int end = qMin(i + compress, size0);
                    float sum = 0.0f;
                    float sumsq = 0.0f;
                    for (int j = i; j < end; ++j)
                    {
                        float v = ch0[j];
                        sum += v * v;
                        sumsq += v;
                    }
                    float rms = sqrtf(sum / (end - i));
                    float sign = (sumsq > 0 ? 1.0f : -1.0f);
                    out0.append(sign * rms);
                }
            }

            if (size1 > 0)
            {
                out1.reserve((size1 + compress - 1) / compress);
                for (int i = 0; i < size1; i += compress)
                {
                    int end = qMin(i + compress, size1);
                    float sum = 0.0f;
                    float sumsq = 0.0f;
                    for (int j = i; j < end; ++j)
                    {
                        float v = ch1[j];
                        sum += v * v;
                        sumsq += v;
                    }
                    float rms = sqrtf(sum / (end - i));
                    float sign = (sumsq > 0 ? 1.0f : -1.0f);
                    out1.append(sign * rms);
                }
            }
        }
        else
        {
            out0 = std::move(ch0);
            out1 = std::move(ch1);
        }

        emit compressionFinished(std::move(out0), std::move(out1), compress, currentVersion);
    }
    , std::move(ch0)
    , std::move(ch1));

    m_compressWatcher.setFuture(future);
}
void Audio_Wave_Widget::handleDecodeError()
{
    m_decodeFailed = true;
    m_hasData = false;
    totalFrames = 0;
    update();
}
void Audio_Wave_Widget::onCompressionFinished(QVector<float> ch0, QVector<float> ch1, int compressFactor, uint64_t version)
{
    if (version != m_compressVersion.loadRelaxed())
    {
        return;
    }

    {
        QMutexLocker locker(&m_sampleMutex);
        m_samples.channel0 = std::move(ch0);
        m_samples.channel1 = std::move(ch1);
    }

    m_compressFactor = compressFactor;
    totalFrames = qMax(m_samples.channel0.size(), m_samples.channel1.size());
    m_hasData = (totalFrames > 0);

    if (m_hasData)
    {
        m_decodeFailed = false;
        offset_x = 0;
        scale = 1.0;
        m_cacheDirty = true;
        emit buildChartFinished();
        update();

        setPosition(m_lastPositionMs);
    }
}
