#include "visual_cpu_chart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include <QContextMenuEvent>
#include <QColorDialog>
#include <math.h>
#include "core/tools/my_linux_libs.h"
Visual_CPU_Chart::Visual_CPU_Chart(QWidget *parent, bool old_style)
    :Visual_Basic_Chart(parent, old_style)//不要相信QT的预编译
{
    this->background_color = QColor(255,255,255,50);
    Update_Background();
    series->setColor(line_color);
    menu->addAction(start_monitor);
    menu->addAction(stop_monitor);
    menu->addSeparator();
    menu->addAction(set_update_time);
    menu->addAction(set_vector_long);
    menu->addAction(set_channel);
    menu->addSeparator();
    menu->addAction(set_text_font);
    menu->addAction(set_line_color);
    menu->addSeparator();
    menu->addAction(visual_chart_set);
    menu->addSeparator();
    basic_context(menu);

    axisX->setLabelsFont(font);
    axisY->setLabelsFont(font);

    updateTimer->setInterval(update_time);
    connect(updateTimer, &QTimer::timeout, this, &Visual_CPU_Chart::timeout_slot);
    show();
    timeout_slot();
    updateTimer->start();
}
void Visual_CPU_Chart::timeout_slot()
{
    updateTimer->setInterval(update_time);
    My_Linux_Libs::get_cpu_data(each_cpu_data, last_data, new_data);
    int delta_num = send_cpu_data_list.count() - static_cast<int>(each_cpu_data.size());
    if (delta_num < 0)
    {
        for (int i = 0; i < -delta_num; i++)
        {
            send_cpu_data_list << new QVector<double>;
        }
    }
    else if (delta_num > 0)
    {
        for (int i = 0; i < delta_num; i++)
        {
            auto data_ptr = send_cpu_data_list.back();
            delete data_ptr;
            send_cpu_data_list.removeLast();
        }
    }
    for (int i = 0; i < send_cpu_data_list.count(); i++)
    {
        auto data_ptr = send_cpu_data_list[i];
        if (data_ptr->size() > vector_long)
        {
            data_ptr->erase(data_ptr->begin(), data_ptr->begin() + data_ptr->size() - vector_long);
        }
        else if (data_ptr->size() < vector_long)
        {
            data_ptr->insert(data_ptr->begin(), vector_long - data_ptr->size(), 0.0);
        }
        data_ptr->erase(data_ptr->begin());
        data_ptr->push_back(each_cpu_data.at(i));
    }

    if (channel == -1)
    {
        if (send_cpu_data_list.count() - 2 < series_list.count())
        {
            while (send_cpu_data_list.count() - 2 < series_list.count())
            {
                auto *ptr = series_list.last();
                series_list.removeLast();
                chart->removeSeries(ptr);
                ptr->deleteLater();
            }
        }

        else if (send_cpu_data_list.count() - 2 > series_list.count())
        {
            while (send_cpu_data_list.count() - 2 > series_list.count())
            {
                Visual_QLineSeries *new_series = new Visual_QLineSeries(this);
                chart->addSeries(new_series);
                new_series->attachAxis(axisX);
                new_series->attachAxis(axisY);

                new_series->setColor(line_color);

                series_list << new_series;
            }
        }
    }
    else
    {
        while (series_list.count() != 0)
        {
            auto *ptr = series_list.last();
            series_list.removeLast();
            chart->removeSeries(ptr);
            ptr->deleteLater();
        }
    }

    if (channel < send_cpu_data_list.count() && channel >= 0)
    {
        m_data = *(send_cpu_data_list[channel]);
        double res = ::round(m_data.back() * 100) / 100;
        if (channel != 0)
        {
            series->setName(tr("CPU") + QString("%1:%2%").arg(channel - 1).arg(res));
        }
        else
        {
            series->setName(tr("CPU") + QString(":%1%").arg(res));
        }
    }
    else if (channel == -1)
    {
        if (send_cpu_data_list.count() == 0)
        {
            return;
        }
        m_data = *(send_cpu_data_list[1]);
        double res = ::round(m_data.back() * 100) / 100;
        series->setName(tr("CPU") + QString("%1:%2%").arg(1).arg(res));

        for (int i = 2; i < send_cpu_data_list.count(); ++i)
        {
            double res = ::round(send_cpu_data_list[i]->back() * 100) / 100;
            series_list[i - 2]->setName(tr("CPU") + QString("%1:%2%").arg(i).arg(res));
            series_list[i - 2]->clear();
            for (int j = 0; j < send_cpu_data_list[i]->size(); ++j)
            {
                series_list[i - 2]->append(j, send_cpu_data_list[i]->at(j));
            }
        }
    }
    update_data();
}
Visual_CPU_Chart::~Visual_CPU_Chart()
{
    if (updateTimer)
    {
        disconnect(updateTimer, &QTimer::timeout, this, nullptr);
        updateTimer->stop();
    }
    if (visual_cpu_chart_list)
    {
        visual_cpu_chart_list->removeOne(this);
    }
}
void Visual_CPU_Chart::save(QSettings *settings)
{
    Visual_Basic_Chart::save(settings);
    if (update_time != 1000) settings->setValue("update_time", update_time);
    if (channel != 0) settings->setValue("channel", channel);
    if (vector_long != 60) settings->setValue("vector_long", vector_long);
    if (line_color.rgba() != QColor(32, 159, 223, 255).rgba()) settings->setValue("line_color", line_color.rgba());
    settings->setValue("font", font);

    QVariantList rgbaList;
    for (int i = 0; i < series_list.count(); ++i)
    {
        rgbaList.append(static_cast<uint>(series_list[i]->color().rgba()));
    }
    settings->setValue("series_Colors", rgbaList);
}
void Visual_CPU_Chart::load(QSettings *settings)
{
    Visual_Basic_Chart::load(settings);
    update_time = settings->value("update_time", 1000).toInt();
    channel = settings->value("channel", 0).toInt();
    vector_long = settings->value("vector_long", 60).toInt();
    line_color = QColor::fromRgba(settings->value("line_color", QColor(32, 159, 223, 255).rgba()).toUInt());
    font = settings->value("text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    series->setColor(line_color);
    axisX->setLabelsFont(font);
    axisY->setLabelsFont(font);

    QVariantList rgbaList = settings->value("series_Colors", {}).toList();
    for (const QVariant &v : rgbaList)
    {
        uint rgba = v.toUInt();
        Visual_QLineSeries *new_series = new Visual_QLineSeries(this);
        chart->addSeries(new_series);
        new_series->attachAxis(axisX);
        new_series->attachAxis(axisY);

        new_series->setColor(QColor::fromRgba(rgba));

        series_list << new_series;
    }

    timeout_slot();
}
void Visual_CPU_Chart::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == start_monitor)
    {
        updateTimer->start();
    }
    else if (know_what == stop_monitor)
    {
        updateTimer->stop();
    }
    else if (know_what == set_update_time)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取侦测间隔", "侦测间隔(ms)", staticMetaObject.className()}, {tr("获取数值"), tr("获取侦测间隔"), tr("侦测间隔(ms)")},
        {1, update_time, 100, 2147483647}, [this](int time)
        {
            update_time = time;
            timeout_slot();
        }, nullptr);
    }
    else if (know_what == set_vector_long)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取数据点数量", "数据点数量", staticMetaObject.className()}, {tr("获取数值"), tr("获取数据点数量"), tr("数据点数量")},
        {1, vector_long, 10, 2147483647}, [this](int time)
        {
            vector_long = time;
            timeout_slot();
        }, nullptr);
    }
    else if (know_what == set_channel)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取侦测频道(-1为全频道,0为平均值)", "侦测频道", staticMetaObject.className()}, {tr("获取数值"), tr("获取侦测频道(-1为全频道,0为平均值)"), tr("侦测频道")},
        {-1, channel, 1, 2147483647}, [this](int time)
        {
            channel = time;
            timeout_slot();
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
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(line_color);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle(tr("获取颜色0号线"));
        if (colorDialog.exec() != QDialog::Accepted)
        {
            return;
        }
        line_color = colorDialog.currentColor();
        series->setColor(line_color);
        for (int i = 0; i < series_list.count(); ++i)
        {
            QColorDialog colorDialog;
            colorDialog.setOption(QColorDialog::ShowAlphaChannel);
            colorDialog.setCurrentColor(line_color);
            colorDialog.setParent(nullptr);
            colorDialog.setWindowTitle(QString(tr("获取颜色%1号线")).arg(i + 1));
            if (colorDialog.exec() != QDialog::Accepted)
            {
                return;
            }
            series_list[i]->setColor(colorDialog.currentColor());
        }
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
