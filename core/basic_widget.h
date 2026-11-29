#ifndef BASIC_WIDGET_H
#define BASIC_WIDGET_H

#include "core/tools/trans/trans_action.h"
#include "core/select/select_signal.h"

#include <QSettings>
#include <QVariant>
#include <QWidget>
#include <QMouseEvent>
#include <QList>

enum class Towards
{
    No,
    Top,
    Bottom,
    Left,
    Right,
    Top_Left,
    Top_Right,
    Bottom_Left,
    Bottom_Right
};

enum class Button_Pos
{
    Top_Left,
    Top_Right,
    Bottom_Left,
    Bottom_Right
};

class Container;
class Carrier_Geometry_Host;

class Basic_Widget : public QWidget
{
    Q_OBJECT
public:
    explicit Basic_Widget(QWidget *parent);
    ~Basic_Widget() override;

    // --------------------------------------------------------
    // 信号分发
    // --------------------------------------------------------
    virtual void dispatch_signal(Signal signal, QVariant data);
    virtual void sig_mousePressEvent(QMouseEvent *event);
    virtual void sig_mouseReleaseEvent(QMouseEvent *event);
    virtual void sig_mouseMoveEvent(QMouseEvent *event);
    virtual void sig_closeEvent();
    virtual void sig_moveToPage(int &page);
    virtual void sig_setRadius(int &radius);
    virtual void sig_setBackgroundColor(QList<QColor> colors);
    virtual void sig_setShowCloseButton(bool &show);
    virtual void sig_setCloseButtonPos(Button_Pos &pos);
    virtual void sig_setAllowSelectButton();
    virtual void sig_setSelectButtonPos(Button_Pos &pos);
    virtual void sig_setPos(QPoint &delta_pos);
    virtual void sig_setSize(QRect &old_geometry, QRect &new_geometry);
    virtual void sig_run();
    virtual void sig_openWay();
    virtual void sig_openPath();
    virtual void sig_showInfo();
    virtual void sig_openInTerminal();

    // --------------------------------------------------------
    // attachment 拥有者: 某些 attachment (如 Preview_File_Widget)
    // 由其他控件 (如 File_Tree) 创建并管理, 生命周期与拥有者绑定.
    // 容器在 detach attachment 时, 若 attachment 的拥有者仍与本页
    // 同页 (说明拥有者会随页一起销毁), 则跳过该 attachment, 避免
    // 出现 attachment 被单独弹出到别处又立刻被拥有者删除的闪现.
    // 默认返回 nullptr (无拥有者).
    // --------------------------------------------------------
    virtual Basic_Widget *attachment_owner() const;

    // --------------------------------------------------------
    // 几何与尺寸
    // --------------------------------------------------------
    QWidget *get_self();
    void resize(int w, int h);
    void resize(QSize size);
    void setParent(QWidget *parent);
    void setGeometry(QRect rect);

    // --------------------------------------------------------
    // 背景与选中
    // --------------------------------------------------------
    void Update_Background();
    bool set_select(bool select);
    bool is_select();
    bool is_pressed() const;
    void clear_pressed_state();

    // --------------------------------------------------------
    // 页与配置
    // --------------------------------------------------------
    void set_now_page(int *m_now_page);
    void set_desktop_number(int *m_desktop_number);
    void set_basic_list(QList<QWidget *> *m_basic_list);

    // --------------------------------------------------------
    // 载体几何宿主
    // --------------------------------------------------------
    void set_auto_close(bool autoClose) { auto_close = autoClose; }
    virtual void set_geometry_host(Carrier_Geometry_Host *host);
    Carrier_Geometry_Host *geometry_host() const;
    int get_z_index() const;
    void set_z_index(int z);
    void update_z_order();

    // --------------------------------------------------------
    // 关闭前钩子
    // --------------------------------------------------------
    virtual void before_delete();

    // --------------------------------------------------------
    // 序列化
    // --------------------------------------------------------
    virtual void save(QSettings *settings);
    virtual void load(QSettings *settings);
    virtual void save(QSettings *settings, QString Token);
    virtual void load(QSettings *settings, QString Token);

signals:
    void close_signals();
    void size_changed(QSize size);
    void z_index_changed(int old_z, int new_z);
    void pressed_changed(bool pressed);

public:
    // --------------------------------------------------------
    // 基础菜单
    // --------------------------------------------------------
    QMenu *basic_control = new Trans_Menu(tr("基础操作"), "基础操作", this->metaObject()->className(), this);
    QAction *appearance_action = new Trans_Action(tr("设置外观"), "设置外观", this->metaObject()->className(), this);
    QAction *move_to_page_action = new Trans_Action(tr("移动到页"), "移动到页", this->metaObject()->className(), this);
    QAction *set_background_radius = new Trans_Action(tr("设置圆角大小"), "设置圆角大小", this->metaObject()->className(), this);
    QAction *set_background_color = new Trans_Action(tr("设置背景颜色"), "设置背景颜色", this->metaObject()->className(), this);
    QAction *set_pos_action = new Trans_Action(tr("设置位置"), "设置位置", this->metaObject()->className(), this);
    QAction *set_size_action = new Trans_Action(tr("设置大小"), "设置大小", this->metaObject()->className(), this);
    QAction *close_action = new Trans_Action(tr("关闭窗口"), "关闭窗口", this->metaObject()->className(), this);

    // --------------------------------------------------------
    // 关闭按钮
    // --------------------------------------------------------
    QAction *show_close_button = new Trans_Action(tr("显示关闭窗口按钮"), "显示关闭窗口按钮", this->metaObject()->className(), this);
    QMenu *close_button_pos_menu = new Trans_Menu(tr("关闭窗口按钮位置"), "关闭窗口按钮位置", this->metaObject()->className(), this);
    QAction *close_button_pos_top_left = new Trans_Action(tr("左上"), "左上", this->metaObject()->className(), this);
    QAction *close_button_pos_top_right = new Trans_Action(tr("右上"), "右上", this->metaObject()->className(), this);
    QAction *close_button_pos_bottom_left = new Trans_Action(tr("左下"), "左下", this->metaObject()->className(), this);
    QAction *close_button_pos_bottom_right = new Trans_Action(tr("右下"), "右下", this->metaObject()->className(), this);
    Button_Pos close_button_pos = Button_Pos::Top_Right;
    QPushButton *close_button = new Trans_PushButton(tr("×"), "×", this->metaObject()->className(), this);

    // --------------------------------------------------------
    // 选择按钮
    // --------------------------------------------------------
    QAction *show_select_button = new Trans_Action(tr("允许选择"), "允许选择", this->metaObject()->className(), this);
    QMenu *select_button_pos_menu = new Trans_Menu(tr("选择按钮位置"), "选择按钮位置", this->metaObject()->className(), this);
    QAction *select_button_pos_top_left = new Trans_Action(tr("左上"), "左上", this->metaObject()->className(), this);
    QAction *select_button_pos_top_right = new Trans_Action(tr("右上"), "右上", this->metaObject()->className(), this);
    QAction *select_button_pos_bottom_left = new Trans_Action(tr("左下"), "左下", this->metaObject()->className(), this);
    QAction *select_button_pos_bottom_right = new Trans_Action(tr("右下"), "右下", this->metaObject()->className(), this);
    Button_Pos select_button_pos = Button_Pos::Top_Left;
    QPushButton *select_button = new QPushButton(this);
    void update_close_button_pos();

    // --------------------------------------------------------
    // 载体状态
    // --------------------------------------------------------
    bool in_carrier = false;
    int  current_carrier = -1;
    int  saved_carrier_page = -1;
    bool is_attachment = false;

    // --------------------------------------------------------
    // 通用移入/脱离判定
    // 默认实现:目标容器与当前容器不同即可移入;在容器内即可脱离。
    // 派生类可覆盖以添加额外限制(如防止收纳容器套娃)。
    // --------------------------------------------------------
    virtual bool can_take_in_here(Container *target) const;
    virtual bool can_take_out_here() const;

    void reattach_to_container();

protected:
    // --------------------------------------------------------
    // 页与配置
    // --------------------------------------------------------
    void moveToDesktop(int index);
    int *now_page = nullptr;
    int *desktop_number = nullptr;
    QList<QWidget *> *basic_list = nullptr;

    // --------------------------------------------------------
    // 菜单与操作
    // --------------------------------------------------------
    void basic_context(QMenu *menu);
    void basic_action_func(QAction *action);
    virtual void open_appearance_dialog();

    // --------------------------------------------------------
    // 关闭与选中
    // --------------------------------------------------------
    bool auto_close = true;
    bool select_tags = false;

    // --------------------------------------------------------
    // 背景外观
    // --------------------------------------------------------
    int background_radius = 10;
    QColor background_color = QColor(0, 0, 0, 50);
    virtual void background_changed();

    // --------------------------------------------------------
    // 载体交互
    // --------------------------------------------------------
    bool shift_dragging = false;
    void resolve_shift_drop(QPoint global_pos);
    Container *find_target_carrier(Basic_Widget *exclude, QPoint global_pos);
    bool ask_batch_apply(const QString &operation_name);

    // --------------------------------------------------------
    // 鼠标事件
    // --------------------------------------------------------
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    // --------------------------------------------------------
    // 鼠标内部状态
    // --------------------------------------------------------
    QWidget *background = new QWidget(this);
    QPoint press_point;
    bool on_press = false;
    Towards press_towards = Towards::No;
    QPoint resize_point;
    bool press_resize = false;
    Towards get_towards(QPoint point, QRect rect);

    void set_on_press(bool pressed);
    bool m_dragging_by_proxy = false;

    // --------------------------------------------------------
    // 拖动提示 (ToolTip)
    // --------------------------------------------------------
    void update_drag_tip(const QPoint &global_pos);
    void clear_drag_tip();
    bool m_drag_tip_visible = false;

    // --------------------------------------------------------
    // 载体几何宿主
    // --------------------------------------------------------
    Carrier_Geometry_Host *m_geometry_host = nullptr;
    int m_z_index = 0;

    QMetaObject::Connection m_parent_destroyed_conn;
protected:
    bool event(QEvent *event) override;
};

#endif // BASIC_WIDGET_H
