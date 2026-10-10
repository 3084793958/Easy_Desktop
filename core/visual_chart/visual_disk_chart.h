#ifndef VISUAL_DISK_CHART_H
#define VISUAL_DISK_CHART_H
#include "visual_basic_chart.h"
#include <QTimer>
#include <QFontDatabase>
class Visual_DISK_Chart : public Visual_Basic_Chart
{
    Q_OBJECT
public:
    explicit Visual_DISK_Chart(QWidget *parent = nullptr, bool old_style = false);
    ~Visual_DISK_Chart();
    QList<Visual_DISK_Chart *> *visual_disk_chart_list;
    virtual void save(QSettings *settings);
    virtual void load(QSettings *settings);
private:
    Visual_QLineSeries *sec_series = new Visual_QLineSeries(this);
    unsigned long long last_Tra = 0, last_Rec = 0;
    unsigned long long new_Tra = 0, new_Rec = 0;
    QVector<double> Tra_data_vec;
    QVector<double> Rec_data_vec;
    QString Tra_str = "";
    QString Rec_str = "";
    QTimer *updateTimer = new QTimer(this);
    int update_time = 1000;
    int vector_long = 60;
    QColor line1_color = QColor(106, 215, 135, 255);
    QColor line2_color = QColor(143, 136, 225, 255);
    int axis_type = 0;
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    QAction *start_monitor = new Trans_Action(tr("开始侦测"), "开始侦测", this->metaObject()->className(), this);
    QAction *stop_monitor = new Trans_Action(tr("停止侦测"), "停止侦测", this->metaObject()->className(), this);
    QAction *set_update_time = new Trans_Action(tr("设置侦测间隔"), "设置侦测间隔", this->metaObject()->className(), this);
    QAction *set_vector_long = new Trans_Action(tr("设置数据点数量"), "设置数据点数量", this->metaObject()->className(), this);
    QMenu *set_axis = new Trans_Menu(tr("设置轴"), "设置轴", this->metaObject()->className(), this);
    QAction *same_axis = new Trans_Action(tr("等差轴"), "等差轴", this->metaObject()->className(), this);
    QAction *unsame_axis = new Trans_Action(tr("非等差轴"), "非等差轴", this->metaObject()->className(), this);
    QAction *set_text_font = new Trans_Action(tr("设置字体"), "设置字体", this->metaObject()->className(), this);
    QAction *set_line_color = new Trans_Action(tr("设置折线颜色"), "设置折线颜色", this->metaObject()->className(), this);

    QAction *visual_chart_set = new Trans_Action(tr("图表设置"), "图表设置", this->metaObject()->className(), this);

    QMenu *menu = new QMenu(this);
    void contextMenuEvent(QContextMenuEvent *event);
    void timeout_slot();
};
#endif // VISUAL_DISK_CHART_H
