#ifndef SELF_CARRIER_H
#define SELF_CARRIER_H

#include "basic_widget.h"
#include "core/select/select_container.h"
#include "core/select/select_signal.h"
#include "core/carrier_geometry/carrier_geometry_host.h"
#include "core/carrier_geometry/carrier_geometry_plugin_root.h"
#include <QRubberBand>
#include <QMenu>
#include <QList>
#include <QTimer>
#include <QWheelEvent>
#include "core/my_process_carrier.h"

#include <QPointer>

class Storage_Container;

class Self_Carrier : public Basic_Widget, public Container
{
    Q_OBJECT
public:
    using Create_Widget_Func = std::function<bool(
        QAction *action,
        QWidget *parent_widget,
        QPoint pos,
        int *config_page,
        int *config_number,
        QList<QWidget *> *config_list,
        Basic_Widget **out_widget)>;

    using Drop_Files_Func = std::function<void(
            QWidget *parent_widget,
            const QStringList &filenames,
            QPoint pos_in_parent,
            int *config_page,
            int *config_number,
            QList<QWidget *> *config_list,
            int self_carrier_id)>;

    void set_external_menu(QMenu *menu);
    void set_create_widget_func(Create_Widget_Func func);

    void set_drop_files_func(Drop_Files_Func func);

    explicit Self_Carrier(QWidget *parent);
    ~Self_Carrier() override;

    // Container 接口
    bool is_selected(Basic_Widget *widget) const override;
    void add_selected(Basic_Widget *widget) override;
    void remove_selected(Basic_Widget *widget) override;
    void clear_selected() override;
    int container_id() const override;

    QWidget *container_widget() const override;
    bool take_in(Basic_Widget *widget, QPoint global_pos) override;
    bool take_out(Basic_Widget *widget) override;

    // 页接口
    int page_count() const override;
    int current_page() const override;
    bool set_current_page(int page) override;
    QWidget *page_widget(int page) const override;
    QList<Basic_Widget *> direct_basic_widgets(int page) const override;
    int widget_page(Basic_Widget *widget) const override;
    bool owns_widget(Basic_Widget *widget) const override;

    // 页管理
    void create_page();
    void delete_page(int index);
    void Update_Carrier_Page();

    // 把所有 attachment 控件从本载体各页弹出到 fallback_parent,
    // 并重新绑定到 fallback_parent 的祖先载体.
    // 用于:
    //   1. Self_Carrier::before_delete() —— auto_close == true 的真正删除
    //   2. Storage_Container::~Storage_Container() —— 内部 Self_Carrier
    //      即将随宿主销毁(关闭仅隐藏的内层 Self_Carrier 不应该走这里)
    void detach_attachments(QWidget *fallback_parent);

    void save(QSettings *settings) override;
    void load(QSettings *settings) override;
    void before_delete() override;
    void Update_Basic_Desktop();

    Carrier_Geometry_Host *container_geometry_host() const override;
    void rebind_widget_context(Basic_Widget *widget) override;

public:
    QList<QWidget *> carrier_widget_list;
    int carrier_now_page = 0;
    int carrier_page_number = 1;
    int self_carrier_id = -1;
    QList<Self_Carrier *> *my_self_carrier_list = nullptr;

    Carrier_Geometry_Host *geometry_host = nullptr;
    Carrier_Geometry_Plugin_Root *geometry_plugin_root = nullptr;

    bool *m_allow_drop = nullptr;
    // 所属收纳容器, 为空表示普通顶层 Self_Carrier
    QPointer<Storage_Container> m_owner_storage;
    bool show_in_storage = false;

private:
    Control_Dock_Pos control_dock_pos = Control_Dock_Pos::Bottom;

protected:
    QList<Basic_Widget *> selected_list;

    QWidget *Carrier_Area = new QWidget(this);

    // 菜单
    QMenu *menu = new QMenu(this);
    QAction *create_page_action = new Trans_Action(tr("新建页"), "新建页", this->metaObject()->className(), this);
    QAction *delete_page_action = new Trans_Action(tr("删除页"), "删除页", this->metaObject()->className(), this);
    QMenu *set_control_dock_pos_menu = new Trans_Menu(tr("设置控制窗口方位"), "设置控制窗口方位", this->metaObject()->className(), this);
    QAction *set_to_top_action = new Trans_Action(tr("顶部"), "顶部", this->metaObject()->className(), this);
    QAction *set_to_bottom_action = new Trans_Action(tr("底部"), "底部", this->metaObject()->className(), this);
    QAction *set_to_left_action = new Trans_Action(tr("左侧"), "左侧", this->metaObject()->className(), this);
    QAction *set_to_right_action = new Trans_Action(tr("右侧"), "右侧", this->metaObject()->className(), this);
    QAction *set_control_style_action = new Trans_Action(tr("设置控制窗口外观"), "设置控制窗口外观", this->metaObject()->className(), this);
    QAction *inner_mouse_move_action = new Trans_Action(tr("内视口鼠标移动"), "内视口鼠标移动", this->metaObject()->className(), this);
    bool inner_mouse_move = true;

    QAction *load_geometry_plugin_action = new Trans_Action(tr("载入几何插件"), "载入几何插件", this->metaObject()->className(), this);
    QAction *unload_geometry_plugin_action = new Trans_Action(tr("移除几何插件"), "移除几何插件", this->metaObject()->className(), this);
    QAction *set_geometry_plugin_action = new Trans_Action(tr("设置几何插件"), "设置几何插件", this->metaObject()->className(), this);

    // 页控制 Dock
    Page_Control_Dock *control_Dock = nullptr;
    int desktop_move_x = 0;
    QTimer *move_Timer = new QTimer(this);
    int run_time = 0;
    int timer_move_x = 0;

    // 框选
    QRubberBand *m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    QPoint origin_pos = QPoint();
    bool setup_rubber = false;

    void contextMenuEvent(QContextMenuEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void setVisible(bool visible) override;

    void box_select(QRect rect);
    bool is_box_mode() const;
    void Call_Timer_Move();
    void Timer_End();
    void desktop_Move_Update(int delta_move);

protected:
    QMenu *external_menu = nullptr;
    bool external_menu_added = false;
    Create_Widget_Func create_widget_func = nullptr;
    Drop_Files_Func drop_files_func = nullptr;

    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
};

#endif // SELF_CARRIER_H
