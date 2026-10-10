#ifndef CARRIER_GEOMETRY_HOST_H
#define CARRIER_GEOMETRY_HOST_H

#include "interfaces/carrier-geometry/carrier_geometry_interface.h"
#include "interfaces/carrier-geometry/carrier_geometry_types.h"

#include <QColor>
#include <QFont>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QSize>
#include <QString>
#include <QTimer>

#include <QElapsedTimer>

class Basic_Widget;
class Container;
class Carrier_Transform_Effect;
class Ext_Carrier_Geometry_PluginInterface;

/// 单个被跟踪控件的状态
struct Carrier_Widget_Tracking
{
    /// 弱引用, 用于二次验证
    QPointer<Basic_Widget> widget;
    /// 所在页
    int page = -1;
    /// 视觉变换
    Carrier_Transform transform;
    /// z-index
    int z_index = 0;
    /// 选中状态
    bool selected = false;
};

/// 宿主实现
/// 每个可载体实例持有一个 Carrier_Geometry_Host
/// 它实现 Carrier_Geometry_Interface, 负责:
///   1. 维护被跟踪控件表
///   2. 验证插件传入的指针
///   3. 执行几何 / 变换 / z / 选中 / 页 操作
///   4. 事件过滤, 转发通知
///   5. 3D 鼠标抑制
///   6. 鼠标按下状态维护
///   7. tick 调度
class Carrier_Geometry_Host : public QObject, public Carrier_Geometry_Interface
{
    Q_OBJECT
public:
    explicit Carrier_Geometry_Host(Container *container, QObject *parent = nullptr);
    ~Carrier_Geometry_Host() override;

    /// 绑定插件
    /// 会先调用旧插件的 RemovePlugin
    void set_plugin(Ext_Carrier_Geometry_PluginInterface *plugin);

    /// 获取当前插件
    Ext_Carrier_Geometry_PluginInterface *plugin() const;

    /// 注册控件
    /// 宿主在创建 Basic_Widget 后主动调用
    void register_widget(Basic_Widget *widget, int page);

    /// 反注册控件
    /// 由 Basic_Widget 析构函数调用, 插件不应直接调用
    void unregister_widget(Basic_Widget *widget);

    /// 宿主主动通知保存
    void notify_save();

    /// 宿主主动通知样式
    void notify_style(QColor theme_color,
                      QColor theme_background_color,
                      QColor theme_text_color,
                      QColor select_text_color,
                      QColor disabled_text_color,
                      const QString &checked_icon_path,
                      const QString &checked_and_selected_icon_path,
                      int radius,
                      int icon_size,
                      QColor separator_color,
                      int min_width,
                      int on_blurring_type,
                      QFont text_font,
                      QColor menu_outline_color,
                      int menu_outline_width,
                      int blur_radius,
                      QColor highlight_color);

    /// 宿主主动通知翻译更新
    void notify_trans_update();

    // ============================================================
    // Carrier_Geometry_Interface 实现
    // ============================================================

    int carrier_id() const override;
    QWidget *container_widget() const override;
    QRect container_rect() const override;
    int page_count() const override;
    int current_page() const override;
    bool set_current_page(int page) override;
    QList<Basic_Widget *> list_widgets(int page) override;
    QList<Basic_Widget *> list_all_widgets() override;
    int widget_page(Basic_Widget *widget) override;
    bool get_widget_info(Basic_Widget *widget,
                         Carrier_Widget_Info *out_info) override;
    bool is_widget_pressed(Basic_Widget *widget) override;
    bool any_widget_pressed() const override;
    QList<Basic_Widget *> pressed_widgets() override;
    bool get_geometry(Basic_Widget *widget,
                      QRect *out_rect) override;
    bool set_geometry(Basic_Widget *widget,
                      const QRect &rect) override;
    bool move_by(Basic_Widget *widget,
                 const QPoint &delta) override;
    bool set_transform(Basic_Widget *widget,
                       const Carrier_Transform &transform) override;
    bool get_transform(Basic_Widget *widget,
                       Carrier_Transform *out_transform) override;
    bool set_visible(Basic_Widget *widget, bool visible) override;
    bool set_selected(Basic_Widget *widget, bool selected) override;
    bool is_selected(Basic_Widget *widget) override;
    bool set_z_index(Basic_Widget *widget, int z) override;
    int get_z_index(Basic_Widget *widget) override;
    bool send_signal(Basic_Widget *widget,
                     int signal,
                     const QVariant &data) override;
    bool take_in(Basic_Widget *widget,
                 const QPoint &global_pos) override;
    bool take_out(Basic_Widget *widget) override;
    QPoint mouse_global_pos() const override;
    bool mouse_in_container() const override;
    quint64 capabilities() const override;

protected:
    /// 事件过滤器
    /// 监听 ParentChange / MouseMove / Enter / Leave / WindowDeactivate
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    // --------------------------------------------------------
    // 内部辅助
    // --------------------------------------------------------
    Carrier_Widget_Tracking *find_tracking(Basic_Widget *widget);
    void apply_transform(Basic_Widget *widget,
                         const Carrier_Transform &transform);
    void clear_transform(Basic_Widget *widget);
    void on_widget_parent_changed(Basic_Widget *widget);
    void on_geometry_changed(Basic_Widget *widget,
                             const QRect &old_rect,
                             const QRect &new_rect);
    void on_selected_changed(Basic_Widget *widget, bool selected);
    void on_z_changed(Basic_Widget *widget, int old_z, int new_z);
    void on_page_changed_internal(int old_page, int new_page);
    void update_mouse_suppress();
    void restore_all_transforms();

private slots:
    void slot_widget_close_signals();
    void slot_widget_z_changed(int old_z, int new_z);
    void slot_widget_pressed_changed(bool pressed);
    void slot_tick_timeout();
    void slot_mouse_idle_timeout();

private:
    /// 所属可载体
    Container *m_container = nullptr;
    /// 当前插件
    Ext_Carrier_Geometry_PluginInterface *m_plugin = nullptr;
    /// 被跟踪控件表
    QHash<Basic_Widget *, Carrier_Widget_Tracking> m_tracked;
    /// 控件到 transform effect 的映射
    QHash<Basic_Widget *, Carrier_Transform_Effect *> m_effects;
    /// 被鼠标抑制的控件 (用于 3D 效果回正)
    QSet<Basic_Widget *> m_suppressed;
    /// 被鼠标按下的控件
    QSet<Basic_Widget *> m_pressed_widgets;
    /// 防止宿主自己的 setGeometry 递归通知
    bool m_applying = false;
    /// 当前页缓存
    int m_last_page = 0;
    /// 容器尺寸缓存
    QSize m_last_container_size;
    /// tick 定时器
    QTimer *m_tick_timer = nullptr;
    /// 鼠标空闲定时器
    QTimer *m_mouse_idle_timer = nullptr;
    /// 最后一次鼠标全局位置
    QPoint m_last_mouse_global_pos;
    /// 鼠标是否在可载体内
    bool m_mouse_in_container = false;
    /// 能力位
    quint64 m_capabilities = 0;

private:
    QElapsedTimer m_tick_elapsed;
};

#endif // CARRIER_GEOMETRY_HOST_H
