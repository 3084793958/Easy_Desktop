#include "visual_ram_chart.h"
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
#include <QColorDialog>
#include "core/tools/my_linux_libs.h"
Visual_RAM_Chart::Visual_RAM_Chart(QWidget *parent, bool old_style)
    :Visual_Basic_Chart(parent, old_style)
{
    this->background_color = QColor(255,255,255,50);
    Update_Background();
    series->setColor(line_color);
    menu->addAction(start_monitor);
    menu->addAction(stop_monitor);
    menu->addSeparator();
    menu->addAction(set_update_time);
    menu->addAction(set_vector_long);
    set_channel->addAction(ram_channel);
    set_channel->addAction(swap_channel);
    set_channel->addAction(all_channel);
    menu->addMenu(set_channel);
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
    connect(updateTimer, &QTimer::timeout, this, &Visual_RAM_Chart::timeout_slot);

    sec_series->setColor(sec_line_color);
    chart->addSeries(sec_series);
    sec_series->attachAxis(axisX);
    sec_series->attachAxis(axisY);
    sec_series->hide();

    show();
    timeout_slot();
    updateTimer->start();
}
void Visual_RAM_Chart::timeout_slot()
{
    updateTimer->setInterval(update_time);
    My_Linux_Libs::get_ram_data(ram_data, swap_data, ram_data_str, swap_data_str);
    if (ram_data_vec.size() > vector_long)
    {
        ram_data_vec.erase(ram_data_vec.begin(), ram_data_vec.begin() + ram_data_vec.size() - vector_long);
    }
    else if (ram_data_vec.size() < vector_long)
    {
        ram_data_vec.insert(ram_data_vec.begin(), vector_long - ram_data_vec.size(), 0.0);
    }
    ram_data_vec.erase(ram_data_vec.begin());
    ram_data_vec.push_back(ram_data);
    if (swap_data_vec.size() > vector_long)
    {
        swap_data_vec.erase(swap_data_vec.begin(), swap_data_vec.begin() + swap_data_vec.size() - vector_long);
    }
    else if (swap_data_vec.size() < vector_long)
    {
        swap_data_vec.insert(swap_data_vec.begin(), vector_long - swap_data_vec.size(), 0.0);
    }
    swap_data_vec.erase(swap_data_vec.begin());
    swap_data_vec.push_back(swap_data);
    if (channel == 0)
    {
        Y_min = 0;
        sec_series->hide();
        m_data = ram_data_vec;
        series->setName(tr("RAM") + QString(":%1").arg(ram_data_str));
    }
    else if (channel == 1)
    {
        Y_min = 0;
        sec_series->hide();
        m_data = swap_data_vec;
        series->setName(tr("SWap") + QString(":%1").arg(swap_data_str));
    }
    else if (channel == -1)
    {
        m_data = ram_data_vec;
        series->setName(tr("RAM") + QString(":%1").arg(ram_data_str));

        sec_series->show();
        sec_series->setName(tr("SWap") + QString(":%1").arg(swap_data_str));
        sec_series->clear();
        for (int i = 0; i < swap_data_vec.size(); ++i)
        {
            sec_series->append(i, swap_data_vec.at(i));
        }
    }
    update_data();
}
Visual_RAM_Chart::~Visual_RAM_Chart()
{
    if (updateTimer)
    {
        disconnect(updateTimer, &QTimer::timeout, this, nullptr);
        updateTimer->stop();
    }
    if (visual_ram_chart_list)
    {
        visual_ram_chart_list->removeOne(this);
    }
}
void Visual_RAM_Chart::save(QSettings *settings)
{
    Visual_Basic_Chart::save(settings);
    if (update_time != 1000) settings->setValue("update_time", update_time);
    if (channel != 0) settings->setValue("channel", channel);
    if (vector_long != 60) settings->setValue("vector_long", vector_long);
    if (line_color.rgba() != QColor(0, 166, 255, 255).rgba()) settings->setValue("line_color", line_color.rgba());
    if (sec_line_color.rgba() != QColor(198, 255, 230, 255).rgba()) settings->setValue("sec_line_color", sec_line_color.rgba());
    settings->setValue("font", font);
}
void Visual_RAM_Chart::load(QSettings *settings)
{
    Visual_Basic_Chart::load(settings);
    update_time = settings->value("update_time", 1000).toInt();
    channel = settings->value("channel", 0).toInt();
    vector_long = settings->value("vector_long", 60).toInt();
    line_color = QColor::fromRgba(settings->value("line_color", QColor(0, 166, 255, 255).rgba()).toUInt());
    sec_line_color = QColor::fromRgba(settings->value("sec_line_color", QColor(198, 255, 230, 255).rgba()).toUInt());
    font = settings->value("text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    series->setColor(line_color);
    sec_series->setColor(sec_line_color);
    axisX->setLabelsFont(font);
    axisY->setLabelsFont(font);
    timeout_slot();
}
void Visual_RAM_Chart::contextMenuEvent(QContextMenuEvent *event)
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
    else if (know_what == ram_channel)
    {
        channel = 0;
        timeout_slot();
    }
    else if (know_what == swap_channel)
    {
        channel = 1;
        timeout_slot();
    }
    else if (know_what == all_channel)
    {
        channel = -1;
        timeout_slot();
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
        if (channel == -1)
        {
            Two_Color_Dialog::showDialog(nullptr, {"设置颜色", "设置折线颜色", "RAM", "SWAP", staticMetaObject.className()}, {tr("设置颜色"), tr("设置折线颜色"), tr("RAM"), tr("SWAP")},
                                         line_color, sec_line_color, [this](QColor m_line_color, QColor m_sec_line_color)
            {
                line_color = m_line_color;
                sec_line_color = m_sec_line_color;

                series->setColor(line_color);
                sec_series->setColor(sec_line_color);
            }, nullptr);
        }
        else
        {
            QColorDialog colorDialog;
            colorDialog.setOption(QColorDialog::ShowAlphaChannel);
            colorDialog.setCurrentColor(line_color);
            colorDialog.setParent(nullptr);
            colorDialog.setWindowTitle(tr("获取颜色"));
            if (colorDialog.exec() != QDialog::Accepted)
            {
                return;
            }
            line_color = colorDialog.currentColor();
            series->setColor(line_color);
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
