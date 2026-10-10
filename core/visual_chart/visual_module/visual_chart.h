#ifndef VISUAL_CHART_H
#define VISUAL_CHART_H

#include <QObject>
#include <QList>
#include <QRect>
#include <QColor>
#include <QPainter>
#include "visual_qlineseries.h"
#include "visual_valueaxis.h"

class Visual_Chart : public QObject
{
    Q_OBJECT
public:
    explicit Visual_Chart(QObject *parent = nullptr, int m_x_num = 6, int m_y_num = 5,
                          QColor m_gird_color = Qt::black, QColor m_text_color = Qt::black, QColor m_focus_color = QColor(72, 226, 237, 255),
                          short m_legend_pos = 3, int m_legend_style = 1);
    ~Visual_Chart();

    void addSeries(Visual_QLineSeries *series);
    void removeSeries(Visual_QLineSeries *series);
    void clearSeries();

    void addAxis(Visual_ValueAxis *axis, Qt::Alignment alignment);
    void removeAxis(Visual_ValueAxis *axis);

    void paint(QPainter *painter, const QRect &rect);

    bool hitTest(const QPoint &pos, int &seriesIndex) const;
    void setFocusSeries(Visual_QLineSeries *series);
    Visual_QLineSeries *focusSeries() const;
    Visual_QLineSeries *seriesAt(int index) const;

    Visual_Chart *chart() const;

    int x_num = 6;
    int y_num = 5;
    QColor gird_color = Qt::black;
    QColor text_color = Qt::black;
    QColor focus_color = QColor(72, 226, 237, 255);
    short legend_pos = 3;
    int legend_style = 1;
private:
    QList<Visual_QLineSeries *> m_series;
    Visual_ValueAxis *m_axisX = nullptr;
    Visual_ValueAxis *m_axisY = nullptr;

    Visual_QLineSeries *m_focusSeries = nullptr;
    mutable QList<QRect> m_legendRects;

    void drawAxesAndGrid(QPainter *painter, const QRect &chartRect);
    void drawSeries(QPainter *painter, const QRect &chartRect);
    void drawLegend(QPainter *painter, const QRect &chartRect);

    int m_legendWidth = 0;
    int m_legendHeight = 0;
};

#endif // VISUAL_CHART_H
