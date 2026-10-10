#ifndef MY_PROGRAM_CONTAINER_H
#define MY_PROGRAM_CONTAINER_H

#include "basic_widget.h"

struct _XRectangle;
typedef struct _XRectangle XRectangle;

class GlobalMenu_Manager;

class My_Program_Container : public Basic_Widget
{
    Q_OBJECT
public:
    explicit My_Program_Container(QWidget *parent);
    ~My_Program_Container() override;
    void break_out_con();
    QWidget *Container_Widget = new QWidget(this->get_self());
    unsigned long targetWindow = 0;
    QWidget *targetWidget = nullptr;
    QList<My_Program_Container *> *my_program_container_list;
    int distance_width = 20;
    int distance_height = 30;
    int delta_x = 0;
    int delta_y = 0;
    int target_radius = 20;
    QVector<XRectangle> maskRects;
    GlobalMenu_Manager *globalMenuManager = nullptr;
    virtual void save(QSettings *settings) override;
    virtual void load(QSettings *settings) override;
private:
    QMenu *menu = new QMenu(this);
    QAction *set_program = new Trans_Action(tr("设置程序"), "设置程序", this->metaObject()->className(), this);
    QAction *break_program = new Trans_Action(tr("脱离"), "脱离", this->metaObject()->className(), this);
    QAction *focus_action = new Trans_Action(tr("聚焦"), "聚焦", this->metaObject()->className(), this);
    QAction *set_distance_action = new Trans_Action(tr("设置间距"), "设置间距", this->metaObject()->className(), this);
    QAction *set_delta_action = new Trans_Action(tr("设置偏移"), "设置偏移", this->metaObject()->className(), this);
    QAction *set_target_radius_action = new Trans_Action(tr("设置嵌入窗口圆角"), "设置嵌入窗口圆角", this->metaObject()->className(), this);
    QAction *set_mask_action = new Trans_Action(tr("设置遮罩(显示区域)"), "设置遮罩(显示区域)", this->metaObject()->className(), this);
    QAction *set_mask_numeric_action = new Trans_Action(tr("数值设置遮罩"), "数值设置遮罩", this->metaObject()->className(), this);
    QAction *clear_mask_action = new Trans_Action(tr("清除遮罩"), "清除遮罩", this->metaObject()->className(), this);
    QAction *set_menu_appearance_action = new Trans_Action(tr("菜单栏外观"), "菜单栏外观", this->metaObject()->className(), this);
    QAction *set_menu_edge_action = new Trans_Action(tr("切换菜单栏停靠位置"), "切换菜单栏停靠位置", this->metaObject()->className(), this);
    QAction *toggle_menu_action = new Trans_Action(tr("显示/隐藏菜单栏"), "显示/隐藏菜单栏", this->metaObject()->className(), this);
    void update_container();
private:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void apply_shape();
};

#endif // MY_PROGRAM_CONTAINER_H
