#ifndef AUDIO_WAVE_PREVIEW_H
#define AUDIO_WAVE_PREVIEW_H

#include <QVector>

struct wave_channel
{
    QVector<float> channel0;
    QVector<float> channel1;
};
class Audio_Wave_Preview
{
public:
    explicit Audio_Wave_Preview();
    virtual ~Audio_Wave_Preview();
    void setSource(const QString &fileName);
    int sampleRate = 0;
protected:
    void *decoder = nullptr;
    wave_channel m_samples;
    bool m_hasReceivedData = false;
    virtual void handleDecodeFinished();
    virtual void handleDecodeError();
};

#include <QWidget>
#include <QFileInfo>
#include <QSettings>
#include <QFutureWatcher>
#include <QMutex>
#include <QRectF>
#include <QAtomicInteger>
#include <atomic>
#include "interfaces/file-preview/preview_file_interface.h"

class Audio_Wave_Widget : public QWidget, private Audio_Wave_Preview, public Audio_Wave_Widget_Interface, public Audio_Wave_Widget_Interface_V_0_0_2
{
    Q_OBJECT
public:
    explicit Audio_Wave_Widget(QWidget *parent);
    void resetZoom() override;
    void setFileInfo(const QFileInfo &fileinfo) override;
    void setPosition(qint64 position) override;
    void clear() override;
    void setType(int type, const QFileInfo &fileinfo) override;
    void save(QSettings *settings, QString Token);
    void load(QSettings *settings, QString Token);
    void setSource(const QString &fileName);
    void force_update() override;
    void setMediaDurationMs(qint64 ms) override;

    QColor left_color = QColor(255, 176, 176, 255);
    QColor right_color = QColor(72, 226, 237, 255);
    double max_samples_size_factor = 2;
    QColor currentPos_color = QColor(255, 0, 0, 255);
    QColor bar_color = QColor(255, 255, 255, 50);
    QColor arrow_color = QColor(0, 0, 0, 255);
    QColor arrow_hover_color = QColor(0, 170, 255, 255);

    QColor get_left_color() override;
    QColor get_right_color() override;
    double get_max_samples_size_factor() override;
    QColor get_currentPos_color() override;
    QColor get_bar_color() override;
    QColor get_arrow_color() override;
    QColor get_arrow_hover_color() override;
protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
private:
    void handleDecodeFinished() override;
    void handleDecodeError() override;
    enum class show_data_type
    {
        Unknown,
        RMS,
        dB,
        peaks
    };
private:
    qreal scale = 1.0;
    qreal scaleFactor = 1.1;
    int offset_x = 0;
    qint64 totalFrames = 0;
    qint64 currentPosFrame = -1;
    qint64 m_lastPositionMs = 0;
    qint64 m_mediaDurationMs = 0;

    show_data_type m_show_data_type = show_data_type::RMS;
    bool m_hasData = false;

    // 波形图拖动
    bool m_dragging = false;
    int m_dragStartX = 0;
    int m_dragStartOffset = 0;

    // 标线拖动（仅左键在标线 10px 内）
    bool m_draggingMarker = false;

    // 箭头悬停
    bool m_hoverLeftArrow = false;
    bool m_hoverRightArrow = false;

    static void drawChannel(QPainter &painter, const QVector<float> &data, int start, double samplesPerPixel, int width, int height, int yOffset, bool up, const QColor &color, show_data_type type);
private:
    QPixmap m_cachedPixmap;
    bool m_cacheDirty = true;
    int m_lastWidth = 0;
    int m_lastHeight = 0;
    double m_lastScale = 1.0;
    int m_lastOffset = 0;
    qint64 m_lastTotalFrames = 0;

    void updateCache();
    void drawBars(QPainter &painter);
    void drawArrow(QPainter &painter, bool left, int barY, bool hovered);
    void drawMarkerTriangle(QPainter &painter, double x, bool top);

    double computeSamplesPerPixel() const;
    double computeMarkerX() const;
    qint64 frameToMs(qint64 frame) const;
    qint64 msToFrame(qint64 ms) const;
    qint64 xToFrame(int x) const;
    bool hitArrow(const QPoint &p, bool left) const;
private:
    int m_compressFactor = 1;
    bool m_decodeFailed = false;

signals:
    void compressionFinished(QVector<float> ch0, QVector<float> ch1, int compressFactor, uint64_t version);
    void setTextToPreviewFileWidgetSignal(QString text);
    void buildChartFinished();
    void seekRequested(qint64 positionMs);
private slots:
    void onCompressionFinished(QVector<float> ch0, QVector<float> ch1, int compressFactor, uint64_t version);
private:
    QFutureWatcher<void> m_compressWatcher;
    QAtomicInteger<quint64> m_compressVersion{0};
    QMutex m_sampleMutex;
};

#endif // AUDIO_WAVE_PREVIEW_H
