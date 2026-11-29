#include "carrier_geometry_host.h"
#include "carrier_transform_effect.h"
#include "interfaces/carrier-geometry/carrier_geometry_plugin_interface.h"
#include "core/basic_widget.h"
#include "core/select/select_container.h"

#include <QElapsedTimer>
#include <QEvent>
#include <QMouseEvent>

#include "core/tools/trans/trans_sender.h"

Carrier_Geometry_Host::Carrier_Geometry_Host(Container *container, QObject *parent)
    : QObject(parent)
    , m_container(container)
{
    m_capabilities = Cap_Move
                   | Cap_Resize
                   | Cap_Rotate
                   | Cap_Scale
                   | Cap_Opacity
                   | Cap_Perspective
                   | Cap_ZIndex
                   | Cap_PageControl
                   | Cap_MouseSuppress
                   | Cap_TakeInOut
                   | Cap_SendSignal
                   | Cap_PressState;
    m_tick_timer = new QTimer(this);
    m_tick_timer->setSingleShot(false);
    connect(m_tick_timer, &QTimer::timeout,
            this, &Carrier_Geometry_Host::slot_tick_timeout);

    m_tick_elapsed.start();

    m_mouse_idle_timer = new QTimer(this);
    m_mouse_idle_timer->setSingleShot(true);
    m_mouse_idle_timer->setInterval(800);
    connect(m_mouse_idle_timer, &QTimer::timeout,
            this, &Carrier_Geometry_Host::slot_mouse_idle_timeout);
    if (m_container != nullptr)
    {
        QWidget *cw = m_container->container_widget();
        if (cw != nullptr)
        {
            m_last_container_size = cw->size();
            cw->installEventFilter(this);
            m_filtered_container_widget = cw;
        }
        m_last_page = m_container->current_page();
    }
}
Carrier_Geometry_Host::~Carrier_Geometry_Host()
{
    if (m_tick_timer != nullptr)
    {
        m_tick_timer->stop();
    }
    if (m_mouse_idle_timer != nullptr)
    {
        m_mouse_idle_timer->stop();
    }
    if (m_plugin != nullptr)
    {
        m_plugin->RemovePlugin();
        m_plugin = nullptr;
    }
    QList<Basic_Widget *> keys = m_tracked.keys();
    for (Basic_Widget *key : keys)
    {
        // m_tracked 的 key 是裸指针, 可能指向已被 delete 的对象; 用
        // Carrier_Widget_Tracking::widget (QPointer) 检查对象是否存活,
        // 避免访问悬空 Basic_Widget 引发崩溃.
        Basic_Widget *widget = m_tracked.value(key).widget;
        if (widget != nullptr)
        {
            widget->set_geometry_host(nullptr);
            widget->removeEventFilter(this);
        }
    }
    if (m_filtered_container_widget != nullptr)
    {
        m_filtered_container_widget->removeEventFilter(this);
        m_filtered_container_widget = nullptr;
    }
    m_tracked.clear();
    m_effects.clear();
    m_suppressed.clear();
    m_pressed_widgets.clear();
}
void Carrier_Geometry_Host::set_plugin(Ext_Carrier_Geometry_PluginInterface *plugin)
{
    if (m_plugin == plugin)
    {
        return;
    }
    if (m_plugin != nullptr)
    {
        m_plugin->RemovePlugin();
    }
    // 无论新旧插件是否存在, 都清空所有已安装的 transform
    QList<Basic_Widget *> keys = m_tracked.keys();
    for (Basic_Widget *w : keys)
    {
        clear_transform(w);
    }
    m_suppressed.clear();
    m_plugin = plugin;
    if (m_plugin != nullptr)
    {
        m_plugin->init(this);
        int interval = m_plugin->tick_interval_ms();
        if (interval > 0)
        {
            m_tick_timer->setInterval(interval);
            m_tick_timer->start();
        }
        else
        {
            m_tick_timer->stop();
        }
        // 遍历已有控件, 通知新插件
        keys = m_tracked.keys();
        for (Basic_Widget *w : keys)
        {
            Carrier_Widget_Tracking *tracking = find_tracking(w);
            if (tracking != nullptr)
            {
                m_plugin->on_widget_added(w, tracking->page);
            }
        }
    }
    else
    {
        m_tick_timer->stop();
    }
}
Ext_Carrier_Geometry_PluginInterface *Carrier_Geometry_Host::plugin() const
{
    return m_plugin;
}
void Carrier_Geometry_Host::register_widget(Basic_Widget *widget, int page)
{
    if (widget == nullptr)
    {
        return;
    }
    if (m_tracked.contains(widget))
    {
        return;
    }
    Carrier_Widget_Tracking info;
    info.widget = widget;
    info.page = page;
    info.transform = Carrier_Transform();
    info.z_index = widget->get_z_index();
    info.selected = widget->is_select();
    m_tracked.insert(widget, info);
    widget->set_geometry_host(this);
    widget->installEventFilter(this);
    connect(widget, &Basic_Widget::close_signals,
            this, &Carrier_Geometry_Host::slot_widget_close_signals,
            Qt::UniqueConnection);
    connect(widget, &Basic_Widget::z_index_changed,
            this, &Carrier_Geometry_Host::slot_widget_z_changed,
            Qt::UniqueConnection);
    connect(widget, &Basic_Widget::pressed_changed,
            this, &Carrier_Geometry_Host::slot_widget_pressed_changed,
            Qt::UniqueConnection);
    if (m_plugin != nullptr)
    {
        m_plugin->on_widget_added(widget, page);
    }
}
void Carrier_Geometry_Host::unregister_widget(Basic_Widget *widget)
{
    if (widget == nullptr)
    {
        return;
    }
    auto it = m_tracked.find(widget);
    if (it == m_tracked.end())
    {
        return;
    }
    int page = it->page;
    m_tracked.erase(it);
    widget->removeEventFilter(this);
    clear_transform(widget);
    m_suppressed.remove(widget);
    if (m_pressed_widgets.remove(widget))
    {
        if (m_plugin != nullptr)
        {
            m_plugin->on_widget_released(widget);
        }
    }
    if (m_plugin != nullptr)
    {
        m_plugin->on_widget_removed(widget, page);
    }
}
void Carrier_Geometry_Host::notify_save()
{
    if (m_plugin != nullptr)
    {
        if (Trans_Sender::save_from_button) m_plugin->on_host_save();
    }
}
void Carrier_Geometry_Host::notify_style(QColor theme_color,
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
                                         QColor highlight_color)
{
    if (m_plugin != nullptr)
    {
        m_plugin->update_style(theme_color,
                                theme_background_color,
                                theme_text_color,
                                select_text_color,
                                disabled_text_color,
                                checked_icon_path,
                                checked_and_selected_icon_path,
                                radius,
                                icon_size,
                                separator_color,
                                min_width,
                                on_blurring_type,
                                text_font,
                                menu_outline_color,
                                menu_outline_width,
                                blur_radius,
                                highlight_color);
    }
}
void Carrier_Geometry_Host::notify_trans_update()
{
    if (m_plugin != nullptr)
    {
        m_plugin->Trans_Update();
    }
}
int Carrier_Geometry_Host::carrier_id() const
{
    if (m_container == nullptr)
    {
        return -1;
    }
    return m_container->container_id();
}
QWidget *Carrier_Geometry_Host::container_widget() const
{
    if (m_container == nullptr)
    {
        return nullptr;
    }
    return m_container->container_widget();
}
QRect Carrier_Geometry_Host::container_rect() const
{
    QWidget *w = container_widget();
    if (w == nullptr)
    {
        return QRect();
    }
    return QRect(QPoint(0, 0), w->size());
}
int Carrier_Geometry_Host::page_count() const
{
    if (m_container == nullptr)
    {
        return 0;
    }
    return m_container->page_count();
}
int Carrier_Geometry_Host::current_page() const
{
    if (m_container == nullptr)
    {
        return 0;
    }
    return m_container->current_page();
}
bool Carrier_Geometry_Host::set_current_page(int page)
{
    if (m_container == nullptr)
    {
        return false;
    }
    int old_page = m_container->current_page();
    if (old_page == page)
    {
        return true;
    }
    if (!m_container->set_current_page(page))
    {
        return false;
    }
    on_page_changed_internal(old_page, page);
    return true;
}
QList<Basic_Widget *> Carrier_Geometry_Host::list_widgets(int page)
{
    if (m_container == nullptr)
    {
        return QList<Basic_Widget *>();
    }
    return m_container->direct_basic_widgets(page);
}
QList<Basic_Widget *> Carrier_Geometry_Host::list_all_widgets()
{
    QList<Basic_Widget *> result;
    if (m_container == nullptr)
    {
        return result;
    }
    int count = m_container->page_count();
    for (int i = 0; i < count; ++i)
    {
        result.append(m_container->direct_basic_widgets(i));
    }
    return result;
}
int Carrier_Geometry_Host::widget_page(Basic_Widget *widget)
{
    if (widget == nullptr || m_container == nullptr)
    {
        return -1;
    }
    return m_container->widget_page(widget);
}
bool Carrier_Geometry_Host::get_widget_info(Basic_Widget *widget,
                                             Carrier_Widget_Info *out_info)
{
    if (widget == nullptr || out_info == nullptr)
    {
        return false;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return false;
    }
    out_info->class_name = QString::fromUtf8(widget->metaObject()->className());
    out_info->page = tracking->page;
    out_info->owner_carrier_id = carrier_id();
    out_info->is_carrier = (dynamic_cast<Container *>(widget) != nullptr);
    out_info->in_carrier = widget->in_carrier;
    out_info->selected = tracking->selected;
    out_info->visible = widget->isVisible();
    out_info->pressed = m_pressed_widgets.contains(widget);
    out_info->geometry = widget->geometry();
    out_info->content_size = widget->get_self()->size();
    return true;
}
bool Carrier_Geometry_Host::is_widget_pressed(Basic_Widget *widget)
{
    if (widget == nullptr)
    {
        return false;
    }
    if (find_tracking(widget) == nullptr)
    {
        return false;
    }
    return m_pressed_widgets.contains(widget);
}
bool Carrier_Geometry_Host::any_widget_pressed() const
{
    return !m_pressed_widgets.isEmpty();
}
QList<Basic_Widget *> Carrier_Geometry_Host::pressed_widgets()
{
    return m_pressed_widgets.values();
}
bool Carrier_Geometry_Host::get_geometry(Basic_Widget *widget,
                                          QRect *out_rect)
{
    if (widget == nullptr || out_rect == nullptr)
    {
        return false;
    }
    if (find_tracking(widget) == nullptr)
    {
        return false;
    }
    *out_rect = widget->geometry();
    return true;
}
bool Carrier_Geometry_Host::set_geometry(Basic_Widget *widget,
                                          const QRect &rect)
{
    if (widget == nullptr)
    {
        return false;
    }
    if (find_tracking(widget) == nullptr)
    {
        return false;
    }
    QRect old_rect = widget->geometry();
    if (old_rect == rect)
    {
        return true;
    }
    widget->setGeometry(rect);
    on_geometry_changed(widget, old_rect, rect);
    return true;
}
bool Carrier_Geometry_Host::move_by(Basic_Widget *widget,
                                     const QPoint &delta)
{
    if (widget == nullptr)
    {
        return false;
    }
    return set_geometry(widget, widget->geometry().translated(delta));
}
bool Carrier_Geometry_Host::set_transform(Basic_Widget *widget,
                                           const Carrier_Transform &transform)
{
    if (widget == nullptr)
    {
        return false;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return false;
    }
    tracking->transform = transform;
    if (m_suppressed.contains(widget))
    {
        return true;
    }
    apply_transform(widget, transform);
    return true;
}
bool Carrier_Geometry_Host::get_transform(Basic_Widget *widget,
                                           Carrier_Transform *out_transform)
{
    if (widget == nullptr || out_transform == nullptr)
    {
        return false;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return false;
    }
    *out_transform = tracking->transform;
    return true;
}
bool Carrier_Geometry_Host::set_visible(Basic_Widget *widget, bool visible)
{
    if (widget == nullptr)
    {
        return false;
    }
    if (find_tracking(widget) == nullptr)
    {
        return false;
    }
    widget->setVisible(visible);
    return true;
}
bool Carrier_Geometry_Host::set_selected(Basic_Widget *widget, bool selected)
{
    if (widget == nullptr)
    {
        return false;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return false;
    }
    if (tracking->selected == selected)
    {
        return true;
    }
    bool ok = widget->set_select(selected);
    if (!ok)
    {
        // 控件拒绝了本次状态变更（通常是 show_select_button 未勾选）。
        // 此时 Basic_Widget 的实际选中状态一定为 false，宿主内部 tracking 必须同步。
        tracking->selected = false;
        return !selected;
    }
    tracking->selected = selected;
    if (m_plugin != nullptr)
    {
        m_plugin->on_widget_selected_changed(widget, selected);
    }
    return true;
}
bool Carrier_Geometry_Host::is_selected(Basic_Widget *widget)
{
    if (widget == nullptr)
    {
        return false;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return false;
    }
    return tracking->selected;
}
bool Carrier_Geometry_Host::set_z_index(Basic_Widget *widget, int z)
{
    if (widget == nullptr)
    {
        return false;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return false;
    }
    if (tracking->z_index == z)
    {
        return true;
    }
    int old_z = tracking->z_index;
    tracking->z_index = z;
    widget->set_z_index(z);
    if (m_plugin != nullptr)
    {
        m_plugin->on_widget_z_changed(widget, old_z, z);
    }
    return true;
}
int Carrier_Geometry_Host::get_z_index(Basic_Widget *widget)
{
    if (widget == nullptr)
    {
        return 0;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr)
    {
        return 0;
    }
    return tracking->z_index;
}
bool Carrier_Geometry_Host::send_signal(Basic_Widget *widget,
                                         int signal,
                                         const QVariant &data)
{
    if (widget == nullptr)
    {
        return false;
    }
    if (find_tracking(widget) == nullptr)
    {
        return false;
    }
    widget->dispatch_signal(static_cast<Signal>(signal), data);
    return true;
}
bool Carrier_Geometry_Host::take_in(Basic_Widget *widget,
                                     const QPoint &global_pos)
{
    if (widget == nullptr || m_container == nullptr)
    {
        return false;
    }
    if (find_tracking(widget) == nullptr)
    {
        return false;
    }
    bool ok = m_container->take_in(widget, global_pos);
    if (ok)
    {
        int new_page = m_container->widget_page(widget);
        Carrier_Widget_Tracking *tracking = find_tracking(widget);
        if (tracking != nullptr)
        {
            tracking->page = new_page;
        }
    }
    return ok;
}
bool Carrier_Geometry_Host::take_out(Basic_Widget *widget)
{
    if (widget == nullptr || m_container == nullptr)
    {
        return false;
    }
    return m_container->take_out(widget);
}
QPoint Carrier_Geometry_Host::mouse_global_pos() const
{
    return m_last_mouse_global_pos;
}
bool Carrier_Geometry_Host::mouse_in_container() const
{
    return m_mouse_in_container;
}
quint64 Carrier_Geometry_Host::capabilities() const
{
    return m_capabilities;
}
Carrier_Widget_Tracking *Carrier_Geometry_Host::find_tracking(Basic_Widget *widget)
{
    auto it = m_tracked.find(widget);
    if (it == m_tracked.end())
    {
        return nullptr;
    }
    if (it->widget.isNull())
    {
        return nullptr;
    }
    return &(*it);
}
void Carrier_Geometry_Host::apply_transform(Basic_Widget *widget,
                                             const Carrier_Transform &transform)
{
    if (widget == nullptr)
    {
        return;
    }
    if (!transform.enabled)
    {
        clear_transform(widget);
        return;
    }
    Carrier_Transform_Effect *effect = m_effects.value(widget, nullptr);
    if (effect == nullptr)
    {
        effect = new Carrier_Transform_Effect(widget);
        m_effects.insert(widget, effect);
        widget->setGraphicsEffect(effect);
    }
    effect->set_transform(transform);
    effect->update();
}
void Carrier_Geometry_Host::clear_transform(Basic_Widget *widget)
{
    if (widget == nullptr)
    {
        return;
    }
    Carrier_Transform_Effect *effect = m_effects.value(widget, nullptr);
    if (effect == nullptr)
    {
        return;
    }
    widget->setGraphicsEffect(nullptr);
    m_effects.remove(widget);
}
void Carrier_Geometry_Host::on_widget_parent_changed(Basic_Widget *widget)
{
    if (widget == nullptr || m_container == nullptr)
    {
        return;
    }
    QWidget *new_parent = widget->parentWidget();
    int new_page = -1;
    int count = m_container->page_count();
    for (int i = 0; i < count; ++i)
    {
        if (m_container->page_widget(i) == new_parent)
        {
            new_page = i;
            break;
        }
    }
    if (new_page >= 0)
    {
        Carrier_Widget_Tracking *tracking = find_tracking(widget);
        if (tracking == nullptr)
        {
            register_widget(widget, new_page);
        }
        else if (tracking->page != new_page)
        {
            int old_page = tracking->page;
            tracking->page = new_page;
            if (m_plugin != nullptr)
            {
                m_plugin->on_widget_page_changed(widget, old_page, new_page);
            }
        }
    }
    else
    {
        unregister_widget(widget);
    }
}
void Carrier_Geometry_Host::on_geometry_changed(Basic_Widget *widget,
                                                 const QRect &old_rect,
                                                 const QRect &new_rect)
{
    if (widget == nullptr || old_rect == new_rect)
    {
        return;
    }
    if (m_plugin != nullptr)
    {
        m_plugin->on_widget_geometry_changed(widget, old_rect, new_rect);
    }
}

void Carrier_Geometry_Host::on_z_changed(Basic_Widget *widget,
                                          int old_z,
                                          int new_z)
{
    if (widget == nullptr)
    {
        return;
    }
    Carrier_Widget_Tracking *tracking = find_tracking(widget);
    if (tracking == nullptr || tracking->z_index == new_z)
    {
        return;
    }
    tracking->z_index = new_z;
    if (m_plugin != nullptr)
    {
        m_plugin->on_widget_z_changed(widget, old_z, new_z);
    }
}
void Carrier_Geometry_Host::on_page_changed_internal(int old_page, int new_page)
{
    if (old_page == new_page)
    {
        return;
    }
    m_last_page = new_page;
    QWidget *cw = (m_container != nullptr) ? m_container->container_widget() : nullptr;
    if (cw != m_filtered_container_widget)
    {
        if (m_filtered_container_widget != nullptr)
        {
            m_filtered_container_widget->removeEventFilter(this);
            m_filtered_container_widget = nullptr;
        }
        if (cw != nullptr)
        {
            cw->installEventFilter(this);
            m_filtered_container_widget = cw;
        }
    }
    if (m_plugin != nullptr)
    {
        m_plugin->on_page_changed(old_page, new_page);
    }
}
void Carrier_Geometry_Host::update_mouse_suppress()
{
    if (m_plugin == nullptr)
    {
        return;
    }
    QList<Basic_Widget *> to_suppress;
    QList<Basic_Widget *> to_restore;
    QList<Basic_Widget *> keys = m_tracked.keys();
    for (Basic_Widget *widget : keys)
    {
        if (widget == nullptr)
        {
            continue;
        }
        Carrier_Widget_Tracking *tracking = find_tracking(widget);
        if (tracking == nullptr || !tracking->transform.enabled)
        {
            continue;
        }
        // 插件明确要求不抑制, 跳过
        if (!tracking->transform.allow_suppress)
        {
            if (m_suppressed.contains(widget))
            {
                to_restore.append(widget);
            }
            continue;
        }
        // 用可视区域判定: background 的 geometry
        // 而不是 widget->rect(), 后者比可视区大一圈
        QWidget *self = widget->get_self();
        if (self == nullptr)
        {
            continue;
        }
        QPoint local = self->mapFromGlobal(m_last_mouse_global_pos);
        bool hit = self->rect().contains(local);
        if (hit)
        {
            if (!m_suppressed.contains(widget))
            {
                to_suppress.append(widget);
            }
        }
        else if (m_suppressed.contains(widget))
        {
            to_restore.append(widget);
        }
    }
    for (Basic_Widget *widget : to_suppress)
    {
        m_suppressed.insert(widget);
        Carrier_Transform_Effect *effect = m_effects.value(widget, nullptr);
        if (effect != nullptr)
        {
            Carrier_Transform identity;
            identity.enabled = true;
            identity.rotation = 0.0;
            identity.tilt_x = 0.0;
            identity.tilt_y = 0.0;
            identity.scale_x = 1.0;
            identity.scale_y = 1.0;
            identity.opacity = 1.0;
            identity.perspective = 0.0;
            identity.allow_suppress = true;
            effect->set_transform(identity);
            effect->update();
        }
    }
    for (Basic_Widget *widget : to_restore)
    {
        m_suppressed.remove(widget);
        Carrier_Widget_Tracking *tracking = find_tracking(widget);
        if (tracking != nullptr)
        {
            apply_transform(widget, tracking->transform);
        }
    }
}
void Carrier_Geometry_Host::restore_all_transforms()
{
    QList<Basic_Widget *> keys = m_suppressed.values();
    m_suppressed.clear();
    for (Basic_Widget *widget : keys)
    {
        Carrier_Widget_Tracking *tracking = find_tracking(widget);
        if (tracking != nullptr)
        {
            apply_transform(widget, tracking->transform);
        }
    }
}
void Carrier_Geometry_Host::slot_widget_close_signals()
{
    Basic_Widget *widget = qobject_cast<Basic_Widget *>(sender());
    if (widget == nullptr)
    {
        return;
    }
    unregister_widget(widget);
}
void Carrier_Geometry_Host::slot_widget_z_changed(int old_z, int new_z)
{
    Basic_Widget *widget = qobject_cast<Basic_Widget *>(sender());
    if (widget == nullptr)
    {
        return;
    }
    on_z_changed(widget, old_z, new_z);
}
void Carrier_Geometry_Host::slot_widget_pressed_changed(bool pressed)
{
    Basic_Widget *widget = qobject_cast<Basic_Widget *>(sender());
    if (widget == nullptr)
    {
        return;
    }
    if (pressed)
    {
        if (!m_pressed_widgets.contains(widget))
        {
            m_pressed_widgets.insert(widget);
            if (m_plugin != nullptr)
            {
                m_plugin->on_widget_pressed(widget);
            }
        }
    }
    else
    {
        if (m_pressed_widgets.remove(widget))
        {
            if (m_plugin != nullptr)
            {
                m_plugin->on_widget_released(widget);
            }
        }
    }
}
void Carrier_Geometry_Host::slot_tick_timeout()
{
    if (m_plugin == nullptr)
    {
        return;
    }
    qint64 elapsed = m_tick_elapsed.restart();
    if (elapsed <= 0)
    {
        elapsed = 1;
    }
    m_plugin->on_tick(elapsed);
}
void Carrier_Geometry_Host::slot_mouse_idle_timeout()
{
    restore_all_transforms();
}
bool Carrier_Geometry_Host::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == nullptr || event == nullptr)
    {
        return QObject::eventFilter(obj, event);
    }
    QEvent::Type type = event->type();
    if (m_filtered_container_widget != nullptr && obj == m_filtered_container_widget)
    {
        if (type == QEvent::Enter)
        {
            m_mouse_in_container = true;
        }
        else if (type == QEvent::Leave)
        {
            m_mouse_in_container = false;
            restore_all_transforms();
        }
        else if (type == QEvent::MouseMove)
        {
            QMouseEvent *me = static_cast<QMouseEvent *>(event);
            m_last_mouse_global_pos = me->globalPos();
            m_mouse_in_container = true;
            update_mouse_suppress();
            if (m_mouse_idle_timer != nullptr)
            {
                m_mouse_idle_timer->start();
            }
        }
        return QObject::eventFilter(obj, event);
    }
    if (type == QEvent::ParentChange)
    {
        Basic_Widget *widget = qobject_cast<Basic_Widget *>(obj);
        if (widget != nullptr)
        {
            on_widget_parent_changed(widget);
        }
    }
    else if (type == QEvent::MouseMove)
    {
        QMouseEvent *me = static_cast<QMouseEvent *>(event);
        m_last_mouse_global_pos = me->globalPos();
        m_mouse_in_container = true;
        update_mouse_suppress();
        if (m_mouse_idle_timer != nullptr)
        {
            m_mouse_idle_timer->start();
        }
    }
    else if (type == QEvent::Enter)
    {
        m_mouse_in_container = true;
    }
    else if (type == QEvent::Leave)
    {
        m_mouse_in_container = false;
        restore_all_transforms();
    }
    else if (type == QEvent::WindowDeactivate)
    {
        QList<Basic_Widget *> pressed = m_pressed_widgets.values();
        for (Basic_Widget *w : pressed)
        {
            if (w != nullptr)
            {
                w->clear_pressed_state();
            }
        }
    }
    return QObject::eventFilter(obj, event);
}
