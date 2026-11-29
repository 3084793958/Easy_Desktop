#include "visual_net_chart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/two_color_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include <QContextMenuEvent>
#include <math.h>
#include "core/tools/my_linux_libs.h"
Visual_NET_Chart::Visual_NET_Chart(QWidget *parent, bool old_style)
    :Visual_Basic_Chart(parent, old_style)
{
    chart->addSeries(sec_series);
    this->background_color = QColor(255,255,255,50);
    Update_Background();
    series->setColor(line1_color);
    sec_series->setColor(line2_color);
    sec_series->attachAxis(axisX);
    sec_series->attachAxis(axisY);//STAR
    menu->addAction(start_monitor);
    menu->addAction(stop_monitor);
    menu->addSeparator();
    menu->addAction(set_update_time);
    menu->addAction(set_vector_long);
    set_axis->addAction(same_axis);
    set_axis->addAction(unsame_axis);
    same_axis->setCheckable(true);
    same_axis->setChecked(true);
    unsame_axis->setCheckable(true);
    unsame_axis->setChecked(false);
    menu->addMenu(set_axis);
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
    connect(updateTimer, &QTimer::timeout, this, &Visual_NET_Chart::timeout_slot);
    show();
    timeout_slot();
    updateTimer->start();
}
void Visual_NET_Chart::timeout_slot()
    {
        updateTimer->setInterval(update_time);
        My_Linux_Libs::get_net_data(last_Tra, last_Rec, new_Tra, new_Rec);
        if (last_Tra == 0)
        {
            return;
        }
        if (Tra_data_vec.size() > vector_long)
        {
            Tra_data_vec.erase(Tra_data_vec.begin(), Tra_data_vec.begin() + Tra_data_vec.size() - vector_long);
        }
        else if (Tra_data_vec.size() < vector_long)
        {
            Tra_data_vec.insert(Tra_data_vec.begin(), vector_long - Tra_data_vec.size(), 0.0);
        }
        if (Rec_data_vec.size() > vector_long)
        {
            Rec_data_vec.erase(Rec_data_vec.begin(), Rec_data_vec.begin() + Rec_data_vec.size() - vector_long);
        }
        else if (Rec_data_vec.size() < vector_long)
        {
            Rec_data_vec.insert(Rec_data_vec.begin(), vector_long - Rec_data_vec.size(), 0.0);
        }
        Tra_data_vec.erase(Tra_data_vec.begin());
        Rec_data_vec.erase(Rec_data_vec.begin());
        Tra_data_vec.push_back(static_cast<double>(new_Tra - last_Tra) / update_time * 1000);//B/s
        Rec_data_vec.push_back(static_cast<double>(new_Rec - last_Rec) / update_time * 1000);//B/s
        if (Tra_data_vec.size() == 0 || Rec_data_vec.size() == 0)
        {
            return;
        }
        series->clear();
        sec_series->clear();
        axisX->setRange(0, Tra_data_vec.size());
        double d_Y_Tra = 0.0;
        double d_Y_Rec = 0.0;
        for (int i = 0; i < Tra_data_vec.size(); i++)
        {
            if (d_Y_Tra < Tra_data_vec.at(i))
            {
                d_Y_Tra = Tra_data_vec.at(i);
            }
        }
        for (int i = 0; i < Rec_data_vec.size(); i++)
        {
            if (d_Y_Rec < Rec_data_vec.at(i))
            {
                d_Y_Rec = Rec_data_vec.at(i);
            }
        }
        int Tra_count_time = 0, Rec_count_time = 0;
        if (d_Y_Tra > 2048.0)
        {
            d_Y_Tra /= 1024;//KiB
            Tra_count_time++;
        }
        if (d_Y_Tra > 2048.0)
        {
            d_Y_Tra /= 1024;//MiB
            Tra_count_time++;
        }
        if (d_Y_Rec > 2048.0)
        {
            d_Y_Rec /= 1024;//KiB
            Rec_count_time++;
        }
        if (d_Y_Rec > 2048.0)
        {
            d_Y_Rec /= 1024;//MiB
            Rec_count_time++;
        }
        if (axis_type == 0)
        {
            if (Tra_count_time > Rec_count_time)
            {
                d_Y_Rec /= ::pow(1024, Tra_count_time - Rec_count_time);
                Rec_count_time = Tra_count_time;
            }
            else
            {
                d_Y_Tra /= ::pow(1024, Rec_count_time - Tra_count_time);
                Tra_count_time = Rec_count_time;
            }
        }
        //
        for (int i = 0; i < Tra_data_vec.size(); i++)
        {
            sec_series->append(i, -Tra_data_vec.at(i) / ::pow(1024, Tra_count_time));
        }
        for (int i = 0; i < Rec_data_vec.size(); i++)
        {
            series->append(i, Rec_data_vec.at(i) / ::pow(1024, Rec_count_time));
        }
        if (Tra_count_time == 0)
        {
            Tra_str = QString("%1B/s").arg(::round(Tra_data_vec.last() / ::pow(1024, Tra_count_time) * 100) / 100);
        }
        else if (Tra_count_time == 1)
        {
            Tra_str = QString("%1KiB/s").arg(::round(Tra_data_vec.last() / ::pow(1024, Tra_count_time) * 100) / 100);
        }
        else
        {
            Tra_str = QString("%1MiB/s").arg(::round(Tra_data_vec.last() / ::pow(1024, Tra_count_time) * 100) / 100);
        }
        if (Rec_count_time == 0)
        {
            Rec_str = QString("%1B/s").arg(::round(Rec_data_vec.last() / ::pow(1024, Rec_count_time) * 100) / 100);
        }
        else if (Rec_count_time == 1)
        {
            Rec_str = QString("%1KiB/s").arg(::round(Rec_data_vec.last() / ::pow(1024, Rec_count_time) * 100) / 100);
        }
        else
        {
            Rec_str = QString("%1MiB/s").arg(::round(Rec_data_vec.last() / ::pow(1024, Rec_count_time) * 100) / 100);
        }
        sec_series->setName(QString("上行:%1").arg(Tra_str));
        series->setName(QString("下行:%1").arg(Rec_str));
        axisY->setRange(-::round(d_Y_Tra * 100) / 100, ::round(d_Y_Rec * 100) / 100);
        //
        chartView->update();
    }
Visual_NET_Chart::~Visual_NET_Chart()
{
    if (updateTimer)
    {
        disconnect(updateTimer, &QTimer::timeout, this, nullptr);
        updateTimer->stop();
    }
    if (visual_net_chart_list)
    {
        visual_net_chart_list->removeOne(this);
    }
}
void Visual_NET_Chart::save(QSettings *settings)
{
    Visual_Basic_Chart::save(settings);
    if (update_time != 1000) settings->setValue("update_time", update_time);
    if (vector_long != 60) settings->setValue("vector_long", vector_long);
    if (axis_type != 1) settings->setValue("axis_type", axis_type);
    if (line1_color.rgba() != QColor(254, 170, 142, 255).rgba()) settings->setValue("line1_color", line1_color.rgba());
    if (line2_color.rgba() != QColor(198, 255, 230, 255).rgba()) settings->setValue("line2_color", line2_color.rgba());
    settings->setValue("font", font);
}
void Visual_NET_Chart::load(QSettings *settings)
{
    Visual_Basic_Chart::load(settings);
    update_time = settings->value("update_time", 1000).toInt();
    vector_long = settings->value("vector_long", 60).toInt();
    axis_type = settings->value("axis_type", 1).toInt();
    line1_color = QColor::fromRgba(settings->value("line1_color", QColor(254, 170, 142, 255).rgba()).toUInt());
    line2_color = QColor::fromRgba(settings->value("line2_color", QColor(198, 255, 230, 255).rgba()).toUInt());
    font = settings->value("text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    series->setColor(line1_color);
    sec_series->setColor(line2_color);
    axisX->setLabelsFont(font);
    axisY->setLabelsFont(font);
    if (axis_type == 0)
    {
        same_axis->setChecked(true);
        unsame_axis->setChecked(false);
    }
    else
    {
        same_axis->setChecked(false);
        unsame_axis->setChecked(true);
    }
    timeout_slot();
}
void Visual_NET_Chart::contextMenuEvent(QContextMenuEvent *event)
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
        Two_Color_Dialog::showDialog(nullptr, {"设置颜色", "设置折线颜色", "上行颜色", "下行颜色", staticMetaObject.className()}, {tr("设置颜色"), tr("设置折线颜色"), tr("上行颜色"), tr("下行颜色")},
                                     line1_color, line2_color, [this](QColor m_line_color, QColor m_sec_line_color)
        {
            line1_color = m_line_color;
            line2_color = m_sec_line_color;

            series->setColor(line1_color);
            sec_series->setColor(line2_color);
        }, nullptr);
    }
    else if (know_what == same_axis)
    {
        axis_type = 0;
        same_axis->setChecked(true);
        unsame_axis->setChecked(false);
        timeout_slot();
    }
    else if (know_what == unsame_axis)
    {
        axis_type = 1;
        same_axis->setChecked(false);
        unsame_axis->setChecked(true);
        timeout_slot();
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
