#include "visual_basic_chart.h"

Visual_Basic_Chart::Visual_Basic_Chart(QWidget *parent, bool old_style)
    : Basic_Widget(parent)
{
    if (old_style)
    {
        chart = new Visual_Chart(nullptr, 4, 4, QColor(220, 220, 216), QColor(64, 64, 68), QColor(72, 226, 237), 0, 0);
        dialog_settings = Visual_Chart_Settings_Dialog::Settings{4, 4, QColor(220, 220, 216), QColor(64, 64, 68), QColor(72, 226, 237), 0, 0};
    }
    else
    {
        chart = new Visual_Chart();
    }
    chartView->setChart(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chart->addSeries(series);
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
    chartView->setMouseTracking(true);
    chartView->installEventFilter(this);
    chartView->setStyleSheet("background:rgba(0,0,0,0)");

    connect(this, &Visual_Basic_Chart::size_changed, this, [=](QSize size)
    {
        chartView->move(0, 0);
        chartView->resize(size);
    });

    if (old_style)
    {
        resize(300, 300);
    }
    else
    {
        resize(450, 300);
    }
    show();
}
Visual_Basic_Chart::~Visual_Basic_Chart()
{
    if (chart)
    {
        chart->deleteLater();
    }
    disconnect();
}
void Visual_Basic_Chart::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    if (dialog_settings.x_num != 4) settings->setValue("visual_chart_x_num", dialog_settings.x_num);
    if (dialog_settings.y_num != 4) settings->setValue("visual_chart_y_num", dialog_settings.y_num);
    if (dialog_settings.grid_color.rgba() != QColor(220, 220, 216).rgba()) settings->setValue("visual_chart_grid_color", dialog_settings.grid_color.rgba());
    if (dialog_settings.text_color.rgba() != QColor(64, 64, 68).rgba()) settings->setValue("visual_chart_text_color", dialog_settings.text_color.rgba());
    if (dialog_settings.focus_color.rgba() != QColor(72, 226, 237).rgba()) settings->setValue("visual_chart_focus_color", dialog_settings.focus_color.rgba());
    if (dialog_settings.legend_pos != 0) settings->setValue("visual_chart_legend_pos", dialog_settings.legend_pos);
    if (dialog_settings.legend_style != 0) settings->setValue("visual_chart_legend_style", dialog_settings.legend_style);
}
void Visual_Basic_Chart::load(QSettings *settings)
{
    Basic_Widget::load(settings);
    if (settings->group().contains("visual"))
    {
        dialog_settings.x_num = settings->value("visual_chart_x_num", 6).toInt();
        dialog_settings.y_num = settings->value("visual_chart_y_num", 5).toInt();
        dialog_settings.grid_color = QColor::fromRgba(settings->value("visual_chart_grid_color", QColor(Qt::black).rgba()).toUInt());
        dialog_settings.text_color = QColor::fromRgba(settings->value("visual_chart_text_color", QColor(Qt::black).rgba()).toUInt());
        dialog_settings.focus_color = QColor::fromRgba(settings->value("visual_chart_focus_color", QColor(72, 226, 237, 255).rgba()).toUInt());
        dialog_settings.legend_pos = static_cast<short>(settings->value("visual_chart_legend_pos", 3).toInt());
        dialog_settings.legend_style = settings->value("visual_chart_legend_style", 1).toInt();
    }
    else
    {
        dialog_settings.x_num = settings->value("visual_chart_x_num", 4).toInt();
        dialog_settings.y_num = settings->value("visual_chart_y_num", 4).toInt();
        dialog_settings.grid_color = QColor::fromRgba(settings->value("visual_chart_grid_color", QColor(220, 220, 216).rgba()).toUInt());
        dialog_settings.text_color = QColor::fromRgba(settings->value("visual_chart_text_color", QColor(64, 64, 68).rgba()).toUInt());
        dialog_settings.focus_color = QColor::fromRgba(settings->value("visual_chart_focus_color", QColor(72, 226, 237).rgba()).toUInt());
        dialog_settings.legend_pos = static_cast<short>(settings->value("visual_chart_legend_pos", 0).toInt());
        dialog_settings.legend_style = settings->value("visual_chart_legend_style", 0).toInt();
    }
    update_chart_style();
}
void Visual_Basic_Chart::update_data()
{
    if (m_data.size() == 0)
    {
        return;
    }
    series->clear();

    if (!qFuzzyCompare(axisY->max(), Y_max) || !qFuzzyCompare(axisY->min(), Y_min))
    {
        axisY->setRange(Y_min, Y_max);
    }

    if (!qFuzzyCompare(axisX->max(), static_cast<double>(m_data.size())) || !qFuzzyCompare(axisX->min(), 0.0))
    {
        axisX->setRange(0, m_data.size());
    }

    for (int i = 0; i < m_data.size(); ++i)
    {
        series->append(i, m_data.at(i));
    }

    chartView->update();
}
void Visual_Basic_Chart::update_chart_style()
{
    chart->x_num        = dialog_settings.x_num       ;
    chart->y_num        = dialog_settings.y_num       ;
    chart->gird_color   = dialog_settings.grid_color  ;
    chart->text_color   = dialog_settings.text_color  ;
    chart->focus_color  = dialog_settings.focus_color ;
    chart->legend_pos   = dialog_settings.legend_pos  ;
    chart->legend_style = dialog_settings.legend_style;
    chartView->update();
}
