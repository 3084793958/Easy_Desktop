#include "visual_pulseaudio_chart.h"
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/audio_wave_color_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include <math.h>
#include <QContextMenuEvent>

#ifdef USE_PLATFORM_WIN32
#include "core/tools/pulse/wasapi_backend.h"
#else
#include "core/tools/pulse/pulseaudio_backend.h"
#include "core/tools/pulse/alsa_backend.h"
#endif

Visual_PulseAudio_Chart::Visual_PulseAudio_Chart(QWidget *parent, bool old_style)
    :Visual_Basic_Chart(parent, old_style)
{
#ifdef USE_PLATFORM_WIN32
    backend = new Wasapi_Backend();
#else
    backend = new PulseAudioBackend();
#endif

    Y_max = 120.0;
    Y_min = 120.0;
    pa_init();
    this->background_color = QColor(255,255,255,50);
    Update_Background();
    chart->addSeries(left_min_series);
    left_min_series->hide();
    chart->addSeries(sec_series);
    sec_series->attachAxis(axisX);
    sec_series->attachAxis(axisY);//STAR
    series->setColor(line1_color);
    sec_series->setColor(line2_color);

    left_min_series->setColor(line3_color);
    right_min_series->setColor(line4_color);


    chart->addSeries(right_min_series);
    right_min_series->hide();
    left_min_series->attachAxis(axisX);
    left_min_series->attachAxis(axisY);
    right_min_series->attachAxis(axisX);
    right_min_series->attachAxis(axisY);

    update_data_size();
    menu->addAction(start_monitor);
    menu->addAction(stop_monitor);
    menu->addSeparator();
    menu->addAction(set_update_time);
    menu->addAction(set_vector_long);
    menu->addSeparator();
    use_rms_action->setCheckable(true);
    use_rms_action->setChecked(true);
    set_use_rms->addAction(use_rms_action);
    use_dB_action->setCheckable(true);
    use_dB_action->setChecked(false);
    set_use_rms->addAction(use_dB_action);
    use_peaks_action->setCheckable(true);
    use_peaks_action->setChecked(false);
    set_use_rms->addAction(use_peaks_action);
    menu->addMenu(set_use_rms);

    menu->addSeparator();

    output_action->setCheckable(true);
    output_action->setChecked(true);
    set_monitor_type->addAction(output_action);
    input_action->setCheckable(true);
    input_action->setChecked(false);
    set_monitor_type->addAction(input_action);
    menu->addMenu(set_monitor_type);

    pulseaudio_action->setCheckable(true);
    pulseaudio_action->setChecked(true);
    set_backend_type->addAction(pulseaudio_action);
    alsa_action->setCheckable(true);
    alsa_action->setChecked(false);
    set_backend_type->addAction(alsa_action);
    menu->addMenu(set_backend_type);

    menu->addAction(set_max_can_process);
    menu->addSeparator();
    menu->addAction(set_text_font);
    menu->addAction(set_line_color);
    menu->addSeparator();
    menu->addAction(visual_chart_set);
    menu->addSeparator();
    basic_context(menu);

    axisX->setLabelsFont(font);
    axisY->setLabelsFont(font);

    pa_timer->setInterval(10);
    connect(pa_timer, &QTimer::timeout, this, &Visual_PulseAudio_Chart::pa_update);
    pa_timer->start();
    show();
}
Visual_PulseAudio_Chart::~Visual_PulseAudio_Chart()
{
    if (pa_timer)
    {
        disconnect(pa_timer, &QTimer::timeout, this, nullptr);
        pa_timer->stop();
    }
    if (visual_pulseaudio_chart_list)
    {
        visual_pulseaudio_chart_list->removeOne(this);
    }
    pa_delete();
}
void Visual_PulseAudio_Chart::pa_init()
{
    qRegisterMetaType<const float *>("const float *");
    qRegisterMetaType<size_t>("size_t");
    backend->setDataCallback([this](const float *left_channel, const float *right_channel,
                                    size_t sample_count, int channels)
    {
        onAudioData(left_channel, right_channel, sample_count, channels);
    });

    backend->initialize();

    backend->startCapture(get_input);
}
void Visual_PulseAudio_Chart::pa_delete()
{
    if (backend)
    {
        backend->shutdown();
        delete backend;
        backend = nullptr;
    }
}
void Visual_PulseAudio_Chart::pa_start_monitor()
{
    if (backend)
    {
        backend->startCapture(get_input);
    }
}
void Visual_PulseAudio_Chart::set_backend(bool use_pulseaudio)
{
#ifdef USE_PLATFORM_WIN32
    (void) use_pulseaudio;
    pulseaudio_action->setChecked(false);
    alsa_action->setChecked(false);
    return;
#else
    pulseaudio_action->setChecked(use_pulseaudio);
    alsa_action->setChecked(!use_pulseaudio);

    if (backend)
    {
        if (use_pulseaudio + 1 == backend->backend_id)
        {
            return;
        }
    }

    pa_delete();

    if (use_pulseaudio)
    {
        backend = new PulseAudioBackend();
    }
    else
    {
        backend = new Alsa_Backend();
    }

    pa_init();

#endif
}
void Visual_PulseAudio_Chart::onAudioData(const float *left_channel, const float *right_channel, size_t sample_count, int channels)
{
    QMutexLocker locker(&dataMutex);
    bool can_use_peaks = use_peaks && left_min_series->chart() == chart;
    if (can_use_peaks)
    {
        float left_peaks_min = 1.0f, right_peaks_min = 1.0f, left_peaks_max = -1.0f, right_peaks_max = -1.0f;
        for (size_t i = 0; i < sample_count; ++i)
        {
            left_peaks_max = std::max(left_channel[i], left_peaks_max);
            left_peaks_min = std::min(left_channel[i], left_peaks_min);
            if (channels >= 2)
            {
                right_peaks_max = std::max(right_channel[i], right_peaks_max);
                right_peaks_min = std::min(right_channel[i], right_peaks_min);
            }
        }
        if (qIsInf(left_peaks_max) || qIsNaN(left_peaks_max) || qIsInf(right_peaks_max) || qIsNaN(right_peaks_max) ||
                qIsInf(left_peaks_min) || qIsNaN(left_peaks_min) || qIsInf(right_peaks_min) || qIsNaN(right_peaks_min))
        {
            return;
        }
        if (left_peaks_min >= 1.0f || right_peaks_min >= 1.0f || left_peaks_max <= -1.0f || right_peaks_max <= -1.0f ||
                left_peaks_max >= 1.0f || right_peaks_max >= 1.0f || left_peaks_min <= -1.0f || right_peaks_min <= -1.0f)
        {
            return;
        }
        left_data.push_back(left_peaks_max);
        right_data.push_back(right_peaks_max);
        left_min_data.push_back(left_peaks_min);
        right_min_data.push_back(right_peaks_min);
    }
    else
    {
        float left_rms = 0.0f, right_rms = 0.0f;
        for (size_t i = 0; i < sample_count; i++)
        {
            left_rms += left_channel[i] * left_channel[i];
            if (channels >= 2)
            {
                right_rms += right_channel[i] * right_channel[i];
            }
        }
        left_rms = sqrtf(left_rms / sample_count);
        if (channels >= 2)
        {
            right_rms = sqrtf(right_rms / sample_count);
        }
        const float silence_threshold = 1e-6f; // -120 dB
        if (left_rms < silence_threshold) left_rms = silence_threshold;
        if (right_rms < silence_threshold) right_rms = silence_threshold;
        if (use_rms)
        {
            if (qIsInf(left_rms) || qIsNaN(left_rms) || qIsInf(right_rms) || qIsNaN(right_rms))
            {
                return;
            }
            left_data.push_back(left_rms);
            right_data.push_back(right_rms);
        }
        else
        {
            float left_db = 20 * log10f(left_rms);
            float right_db = 20 * log10f(right_rms);
            if (qIsInf(left_db) || qIsNaN(left_db) || qIsInf(right_db) || qIsNaN(right_db))
            {
                return;
            }
            left_data.push_back(left_db);
            right_data.push_back(right_db);
        }
    }
    if(backend) backend->pa_now_process++;
    left_data.removeFirst();
    right_data.removeFirst();
    if (can_use_peaks)
    {
        left_min_data.removeFirst();
        right_min_data.removeFirst();
    }
}
void Visual_PulseAudio_Chart::pa_update()
{
    if(!backend)
    {
        return;
    }
    if (backend->connecting)
    {
        pa_timer->setInterval(10);
    }
    else
    {
        pa_timer->setInterval(update_time);
    }
    backend->pa_now_process = 0;
    backend->timer_update();

    if (left_data.size() == 0)
    {
        return;
    }
    series->clear();
    sec_series->clear();
    if (use_peaks)
    {
        axisY->setRange(-2, 2);
        series->setName(tr("左声道 峰值"));
        sec_series->setName(tr("右声道 峰值"));
        left_min_series->setName(tr("左声道 谷值"));
        right_min_series->setName(tr("右声道 谷值"));
        left_min_series->clear();
        right_min_series->clear();
    }
    else
    {
        if (use_rms)
        {
            axisY->setRange(-1, 1);
            series->setName(tr("左声道RMS"));
            sec_series->setName(tr("右声道RMS"));
        }
        else
        {
            axisY->setRange(-120, 120);
            series->setName(tr("左声道dB"));
            sec_series->setName(tr("右声道dB"));
        }
    }

    axisX->setRange(0, left_data.size());
    update_data_size();
    if (use_peaks)
    {
        for (int i = 0; i < left_data.size(); i++)
        {
            series->append(i, static_cast<double>(left_data.at(i)) + 1);
        }
        for (int i = 0; i < right_data.size(); i++)
        {
            sec_series->append(i, - static_cast<double>(right_data.at(i)) - 1);
        }
        for (int i = 0; i < left_min_data.size(); i++)
        {
            left_min_series->append(i, static_cast<double>(left_min_data.at(i)) + 1);
        }
        for (int i = 0; i < right_min_data.size(); i++)
        {
            right_min_series->append(i, - static_cast<double>(right_min_data.at(i)) - 1);
        }
    }
    else
    {
        if (use_rms)
        {
            for (int i = 0; i < left_data.size(); i++)
            {
                series->append(i, static_cast<double>(left_data.at(i)));
            }
            for (int i = 0; i < right_data.size(); i++)
            {
                sec_series->append(i, - static_cast<double>(right_data.at(i)));
            }
        }
        else
        {
            for (int i = 0; i < left_data.size(); i++)
            {
                series->append(i, 120.0 + static_cast<double>(left_data.at(i)));
            }
            for (int i = 0; i < right_data.size(); i++)
            {
                sec_series->append(i, -120 - static_cast<double>(right_data.at(i)));
            }
        }
    }
    chartView->update();
}
void Visual_PulseAudio_Chart::update_data_size()
{
    if (left_data.size() > vector_long)
    {
        left_data.erase(left_data.begin(), left_data.begin() + left_data.size() - vector_long);
    }
    else if (left_data.size() < vector_long)
    {
        left_data.insert(left_data.begin(), vector_long - left_data.size(), -120.0f);
    }
    if (right_data.size() > vector_long)
    {
        right_data.erase(right_data.begin(), right_data.begin() + right_data.size() - vector_long);
    }
    else if (right_data.size() < vector_long)
    {
        right_data.insert(right_data.begin(), vector_long - right_data.size(), -120.0f);
    }
    if (use_peaks)
    {
        if (left_min_data.size() > vector_long)
        {
            left_min_data.erase(left_min_data.begin(), left_min_data.begin() + left_min_data.size() - vector_long);
        }
        else if (left_min_data.size() < vector_long)
        {
            left_min_data.insert(left_min_data.begin(), vector_long - left_min_data.size(), 0.0f);
        }
        if (right_min_data.size() > vector_long)
        {
            right_min_data.erase(right_min_data.begin(), right_min_data.begin() + right_min_data.size() - vector_long);
        }
        else if (right_min_data.size() < vector_long)
        {
            right_min_data.insert(right_min_data.begin(), vector_long - right_min_data.size(), 0.0f);
        }
    }
}
void Visual_PulseAudio_Chart::save(QSettings *settings)
{
    Visual_Basic_Chart::save(settings);
    if (update_time != 100) settings->setValue("update_time", update_time);
    if (use_rms != true) settings->setValue("use_rms", use_rms);
    if (use_peaks != false) settings->setValue("use_peaks", use_peaks);
    if (get_input != false) settings->setValue("get_input", get_input);
    if (backend ? backend->pa_can_process : 2 != 2) settings->setValue("pa_can_process", backend ? backend->pa_can_process : 2);
    if (vector_long != 120) settings->setValue("vector_long", vector_long);
    if (line1_color.rgba() != QColor(255, 0, 0, 255).rgba()) settings->setValue("line1_color", line1_color.rgba());
    if (line2_color.rgba() != QColor(0, 0, 255, 255).rgba()) settings->setValue("line2_color", line2_color.rgba());
    if (line3_color.rgba() != QColor(255, 176, 176, 255).rgba()) settings->setValue("line3_color", line3_color.rgba());
    if (line4_color.rgba() != QColor(72, 226, 237, 255).rgba()) settings->setValue("line4_color", line4_color.rgba());
    settings->setValue("font", font);
    if (pulseaudio_action->isChecked() != true) settings->setValue("pulseaudio_backend", pulseaudio_action->isChecked());
}
void Visual_PulseAudio_Chart::load(QSettings *settings)
{
    Visual_Basic_Chart::load(settings);
    update_time = settings->value("update_time", 100).toInt();
    vector_long = settings->value("vector_long", 120).toInt();
    use_rms = settings->value("use_rms", true).toBool();
    use_peaks = settings->value("use_peaks", false).toBool();
    get_input = settings->value("get_input", false).toBool();
    if (backend) backend->pa_can_process = settings->value("pa_can_process", 2).toInt();
    line1_color = QColor::fromRgba(settings->value("line1_color", QColor(255, 0, 0, 255).rgba()).toUInt());
    line2_color = QColor::fromRgba(settings->value("line2_color", QColor(0, 0, 255, 255).rgba()).toUInt());
    line3_color = QColor::fromRgba(settings->value("line3_color", QColor(255, 176, 176, 255).rgba()).toUInt());
    line4_color = QColor::fromRgba(settings->value("line4_color", QColor(72, 226, 237, 255).rgba()).toUInt());
    font = settings->value("text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();

    set_backend(settings->value("pulseaudio_backend", true).toBool());

    series->setColor(line1_color);
    sec_series->setColor(line2_color);
    axisX->setLabelsFont(font);
    axisY->setLabelsFont(font);
    update_data_size();
    pa_start_monitor();
    if (use_peaks)
    {
        use_rms_action->setChecked(false);
        use_dB_action->setChecked(false);
        use_peaks_action->setChecked(true);
        left_min_series->show();
        right_min_series->show();
    }
    else
    {
        left_min_series->hide();
        right_min_series->hide();
        left_min_data.clear();
        right_min_data.clear();
        if (use_rms)
        {
            use_rms_action->setChecked(true);
            use_dB_action->setChecked(false);
            use_peaks_action->setChecked(false);
        }
        else
        {
            use_rms_action->setChecked(false);
            use_dB_action->setChecked(true);
            use_peaks_action->setChecked(false);
        }
    }

    if (get_input)
    {
        input_action->setChecked(true);
        output_action->setChecked(false);
    }
    else
    {
        input_action->setChecked(false);
        output_action->setChecked(true);
    }
}
void Visual_PulseAudio_Chart::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == start_monitor)
    {
        pa_timer->start();
    }
    else if (know_what == stop_monitor)
    {
        pa_timer->stop();
    }
    else if (know_what == set_update_time)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取侦测间隔", "侦测间隔(ms)", staticMetaObject.className()}, {tr("获取数值"), tr("获取侦测间隔"), tr("侦测间隔(ms)")},
        {1, update_time, 100, 2147483647}, [this](int time)
        {
            update_time = time;
            pa_timer->setInterval(update_time);
        }, nullptr);
    }
    else if (know_what == set_vector_long)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取数据点数量", "数据点数量", staticMetaObject.className()}, {tr("获取数值"), tr("获取数据点数量"), tr("数据点数量")},
        {1, vector_long, 10, 2147483647}, [this](int time)
        {
            vector_long = time;
        }, nullptr);
    }
    else if (know_what == use_rms_action)
    {
        use_rms = true;
        use_peaks = false;
        use_rms_action->setChecked(true);
        use_dB_action->setChecked(false);
        use_peaks_action->setChecked(false);
        left_min_data.clear();
        right_min_data.clear();
        left_min_series->hide();
        right_min_series->hide();
    }
    else if (know_what == use_dB_action)
    {
        use_rms = false;
        use_peaks = false;
        use_rms_action->setChecked(false);
        use_dB_action->setChecked(true);
        use_peaks_action->setChecked(false);
        left_min_data.clear();
        right_min_data.clear();
        left_min_series->hide();
        right_min_series->hide();
    }
    else if (know_what == use_peaks_action)
    {
        use_peaks = true;
        use_rms_action->setChecked(false);
        use_dB_action->setChecked(false);
        use_peaks_action->setChecked(true);
        left_min_series->show();
        right_min_series->show();
    }
    else if (know_what == output_action)
    {
        get_input = false;
        pa_start_monitor();
        input_action->setChecked(false);
        output_action->setChecked(true);
    }
    else if (know_what == input_action)
    {
        get_input = true;
        pa_start_monitor();
        input_action->setChecked(true);
        output_action->setChecked(false);
    }
    else if (know_what == pulseaudio_action)
    {
        set_backend(true);
    }
    else if (know_what == alsa_action)
    {
        set_backend(false);
    }
    else if (know_what == set_max_can_process)
    {
        if (!backend) return;
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取单次数据点数", "数据点数量", staticMetaObject.className()}, {tr("获取数值"), tr("获取单次数据点数"), tr("数据点数量")},
        {1, backend->pa_can_process, 1, 1024}, [this](int time)
        {
            backend->pa_can_process = time;
        }, nullptr);
    }
    else if (know_what == set_text_font)
    {
        Double_Font_Dialog::showDialog(nullptr, font, [this](QFont g_font)
        {
            font = g_font;
            axisX->setLabelsFont(font);
            axisY->setLabelsFont(font);
        }, nullptr);
    }
    else if (know_what == set_line_color)
    {
        Audio_Wave_Color_Dialog::showDialog(nullptr, line1_color, line2_color, line3_color, line4_color, use_peaks,
        [this](QColor m_line1_color, QColor m_line2_color, QColor m_line3_color, QColor m_line4_color)
        {
            line1_color = m_line1_color;
            line2_color = m_line2_color;
            line3_color = m_line3_color;
            line4_color = m_line4_color;

            series->setColor(line1_color);
            sec_series->setColor(line2_color);
            left_min_series->setColor(line3_color);
            right_min_series->setColor(line4_color);
        }, nullptr);
    }
    else if (know_what == visual_chart_set)
    {
        Visual_Chart_Settings_Dialog::showDialog(nullptr, dialog_settings, [this](const Visual_Chart_Settings_Dialog::Settings &s)
        {
            dialog_settings = s;
            update_chart_style();
        }, nullptr);
    }
    else
    {
        Basic_Widget::basic_action_func(know_what);
    }
}
