#ifndef VISUAL_PULSEAUDIO_CHART_H
#define VISUAL_PULSEAUDIO_CHART_H
#include "visual_basic_chart.h"
#include "core/tools/pulse/pulse_audio_backend.h"
#include <QTimer>
#include <QFontDatabase>
#include <QMutex>
class Visual_PulseAudio_Chart : public Visual_Basic_Chart
{
    Q_OBJECT
public:
    explicit Visual_PulseAudio_Chart(QWidget *parent = nullptr, bool old_style = false);
    ~Visual_PulseAudio_Chart();
    QList<Visual_PulseAudio_Chart *> *visual_pulseaudio_chart_list;
    virtual void save(QSettings *settings);
    virtual void load(QSettings *settings);
private:
    QTimer *pa_timer = new QTimer(this);
    Visual_QLineSeries *sec_series = new Visual_QLineSeries(this);
    Visual_QLineSeries *left_min_series = new Visual_QLineSeries(this);
    Visual_QLineSeries *right_min_series = new Visual_QLineSeries(this);
    int update_time = 100;
    bool use_rms = true;
    bool use_peaks = false;
    int vector_long = 120;
    QVector<float> left_data;
    QVector<float> right_data;
    QVector<float> left_min_data;
    QVector<float> right_min_data;
    QColor line1_color = QColor(255, 0, 0, 255);
    QColor line2_color = QColor(0, 0, 255, 255);
    QColor line3_color = QColor(255, 176, 176, 255);
    QColor line4_color = QColor(72, 226, 237, 255);
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    void update_data_size();
    void contextMenuEvent(QContextMenuEvent *event);
    QAction *start_monitor = new Trans_Action(tr("开始侦测"), "开始侦测", this->metaObject()->className(), this);
    QAction *stop_monitor = new Trans_Action(tr("停止侦测"), "停止侦测", this->metaObject()->className(), this);
    QAction *set_update_time = new Trans_Action(tr("设置侦测间隔"), "设置侦测间隔", this->metaObject()->className(), this);
    QAction *set_vector_long = new Trans_Action(tr("设置数据点数量"), "设置数据点数量", this->metaObject()->className(), this);
    QMenu *set_use_rms = new Trans_Menu(tr("设置侦测格式"), "设置侦测格式", this->metaObject()->className(), this);
    QAction *use_rms_action = new Trans_Action(tr("RMS"), "RMS", this->metaObject()->className(), this);
    QAction *use_dB_action = new Trans_Action(tr("dB"), "dB", this->metaObject()->className(), this);
    QAction *use_peaks_action = new Trans_Action(tr("峰值"), "峰值", this->metaObject()->className(), this);
    QMenu *set_monitor_type = new Trans_Menu(tr("设置侦测模式"), "设置侦测模式", this->metaObject()->className(), this);
    QAction *output_action = new Trans_Action(tr("扬声器"), "扬声器", this->metaObject()->className(), this);
    QAction *input_action = new Trans_Action(tr("麦克风"), "麦克风", this->metaObject()->className(), this);

    QMenu *set_backend_type = new Trans_Menu(tr("设置后端类型"), "设置后端类型", this->metaObject()->className(), this);
    QAction *pulseaudio_action = new Trans_Action(tr("PulseAudio"), "PulseAudio", this->metaObject()->className(), this);
    QAction *alsa_action = new Trans_Action(tr("ALSA"), "ALSA", this->metaObject()->className(), this);

    QAction *set_max_can_process = new Trans_Action(tr("单次数据点数"), "单次数据点数", this->metaObject()->className(), this);
    QAction *set_text_font = new Trans_Action(tr("设置字体"), "设置字体", this->metaObject()->className(), this);
    QAction *set_line_color = new Trans_Action(tr("设置折线颜色"), "设置折线颜色", this->metaObject()->className(), this);

    QAction *visual_chart_set = new Trans_Action(tr("图表设置"), "图表设置", this->metaObject()->className(), this);

    QMenu *menu = new QMenu(this);
private:
    bool get_input = false;
    void pa_init();
    void pa_delete();
    void pa_update();
    void pa_start_monitor();

    void set_backend(bool use_pulseaudio);
private slots:
    void onAudioData(const float *left_channel, const float *right_channel, size_t sample_count, int channel);
private:
    QMutex dataMutex;

    AudioBackend *backend = nullptr;
};

#endif // VISUAL_PULSEAUDIO_CHART_H
