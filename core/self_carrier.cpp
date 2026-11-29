#include "self_carrier.h"
#include "storage_container.h"
#include "core/select/select_sender.h"
#include "core/select/select_carrier_registry.h"
#include "my_process_carrier.h"
#include <QApplication>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMessageBox>
#include <QDropEvent>
#include <QMimeData>
#include <QFileDialog>
#include "core/dialog/page_control_dock_style_dialog.h"
#include "core/tools/my_x11_libs.h"
#include "core/carrier_geometry/carrier_geometry_host.h"
#include "core/carrier_geometry/carrier_geometry_plugin_root.h"

Self_Carrier::Self_Carrier(QWidget *parent)
    :Basic_Widget(parent)
{
    setMouseTracking(true);
    setAcceptDrops(true);
    Carrier_Area->setMouseTracking(true);

    self_carrier_id = Carrier_Registry::instance()->Register(this);

    menu->addAction(create_page_action);
    menu->addAction(delete_page_action);
    set_control_dock_pos_menu->addAction(set_to_top_action);
    set_control_dock_pos_menu->addAction(set_to_bottom_action);
    set_control_dock_pos_menu->addAction(set_to_left_action);
    set_control_dock_pos_menu->addAction(set_to_right_action);
    menu->addMenu(set_control_dock_pos_menu);
    menu->addAction(set_control_style_action);

    menu->addSeparator();
    menu->addAction(load_geometry_plugin_action);
    menu->addAction(unload_geometry_plugin_action);
    menu->addAction(set_geometry_plugin_action);
    inner_mouse_move_action->setCheckable(true);
    inner_mouse_move_action->setChecked(true);
    menu->addAction(inner_mouse_move_action);
    menu->addSeparator();

    basic_context(menu);

    control_Dock = new Page_Control_Dock(Carrier_Area);

    control_Dock->Set_Now_page(&carrier_now_page);
    control_Dock->Set_Desktop_Number(&carrier_page_number);
    control_Dock->Set_Dock_Pos(&control_dock_pos);
    control_Dock->show();
    connect(control_Dock, &Page_Control_Dock::pageChanged, this, &Self_Carrier::desktop_Move_Update);

    QWidget *page = new QWidget(Carrier_Area);
    page->setMouseTracking(true);
    page->show();
    carrier_widget_list << page;
    carrier_page_number = carrier_widget_list.size();

    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        (void)size;
        Carrier_Area->setGeometry(this->get_self()->geometry());
        Update_Carrier_Page();
        control_Dock->Update_Widget();
    });

    move_Timer->setInterval(30);
    connect(move_Timer, &QTimer::timeout, this, &Self_Carrier::Timer_End);

    m_rubberBand->hide();
    Carrier_Area->setGeometry(this->get_self()->geometry());
    Update_Carrier_Page();
    resize(245, 265);
    show();
    close_button->raise();

    geometry_host = new Carrier_Geometry_Host(this, this);
    geometry_plugin_root = new Carrier_Geometry_Plugin_Root(geometry_host, this);
}
Self_Carrier::~Self_Carrier()
{
    // 先把自己从 self_carrier_list 移除, 再做后续可能失败的操作.
    // 若后面 delete geometry_host / geometry_plugin_root 因某种原因崩了,
    // 至少 self_carrier_list 里不会留下悬空指针, 避免后续 save() 时崩溃.
    if (my_self_carrier_list)
    {
        my_self_carrier_list->removeOne(this);
    }
    if (geometry_plugin_root != nullptr)
    {
        delete geometry_plugin_root;
        geometry_plugin_root = nullptr;
    }
    if (geometry_host != nullptr)
    {
        delete geometry_host;
        geometry_host = nullptr;
    }
    Carrier_Registry::instance()->Unregister(self_carrier_id);
    if (move_Timer)
    {
        disconnect(move_Timer, &QTimer::timeout, this, nullptr);
        move_Timer->stop();
    }
}
void Self_Carrier::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == nullptr)
    {
        return;
    }
    if (know_what == load_geometry_plugin_action)
    {
        QString path = QFileDialog::getOpenFileName(nullptr,
                                                    tr("选择几何插件"),
                                                    QDir::homePath(),
                                                    tr("插件(*.so);;所有文件(*.*)"));
        My_X11_Libs::X11_Raise();
        if (!path.isEmpty() && geometry_plugin_root != nullptr)
        {
            geometry_plugin_root->load_plugin(path);
        }
        return;
    }
    else if (know_what == unload_geometry_plugin_action)
    {
        if (geometry_plugin_root != nullptr)
        {
            geometry_plugin_root->unload_plugin();
        }
        return;
    }
    else if (know_what == set_geometry_plugin_action)
    {
        if (geometry_plugin_root != nullptr)
        {
            geometry_plugin_root->call_plugin_settings();
        }
    }
    if (create_widget_func)
    {
        QWidget *target_page = container_widget();
        if (target_page)
        {
            QPoint pos_in_page = target_page->mapFrom(this, event->pos());
            Basic_Widget *created = nullptr;
            bool handled = create_widget_func(
                know_what,
                target_page,
                pos_in_page,
                &carrier_now_page,
                &carrier_page_number,
                &carrier_widget_list,
                &created);
            if (handled)
            {
                if (created)
                {
                    created->in_carrier = true;
                    created->current_carrier = self_carrier_id;
                    created->show();
                    if (created->is_select())
                    {
                        add_selected(created);
                    }
                    if (geometry_host != nullptr)
                    {
                        geometry_host->register_widget(created, carrier_now_page);
                    }
                }
                return;
            }
        }
    }
    if (know_what == create_page_action)
    {
        create_page();
    }
    else if (know_what == delete_page_action)
    {
        delete_page(carrier_now_page);
    }
    else if (know_what == inner_mouse_move_action)
    {
        inner_mouse_move = inner_mouse_move_action->isChecked();
    }
    else if (know_what == set_to_top_action)
    {
        control_dock_pos = Control_Dock_Pos::Top;
        control_Dock->Update_Widget();
        Update_Basic_Desktop();
    }
    else if (know_what == set_to_bottom_action)
    {
        control_dock_pos = Control_Dock_Pos::Bottom;
        control_Dock->Update_Widget();
        Update_Basic_Desktop();
    }
    else if (know_what == set_to_left_action)
    {
        control_dock_pos = Control_Dock_Pos::Left;
        control_Dock->Update_Widget();
        Update_Basic_Desktop();
    }
    else if (know_what == set_to_right_action)
    {
        control_dock_pos = Control_Dock_Pos::Right;
        control_Dock->Update_Widget();
        Update_Basic_Desktop();
    }
    else if (know_what == set_control_style_action)
    {
        Page_Control_Dock_Style_Dialog::showDialog(nullptr
                                                      , control_Dock->button_color
                                                      , control_Dock->button_pressed_color
                                                      , control_Dock->button_hover_color
                                                      , control_Dock->button_broder_radius
                                                      , control_Dock->button_length
                                                      , control_Dock->button_space
                                                      , [this](
                                                        QColor m_button_color
                                                      , QColor m_button_pressed_color
                                                      , QColor m_button_hover_color
                                                      , int    m_button_broder_radius
                                                      , int    m_button_length
                                                      , int    m_button_space
                                                      )
        {
            control_Dock->button_color         = m_button_color        ;
            control_Dock->button_pressed_color = m_button_pressed_color;
            control_Dock->button_hover_color   = m_button_hover_color  ;
            control_Dock->button_broder_radius = m_button_broder_radius;
            control_Dock->button_length        = m_button_length       ;
            control_Dock->button_space         = m_button_space        ;

            control_Dock->Page_Control_Dock::Update_Widget();
            control_Dock->Page_Control_Dock::Update_Color_style();
            Update_Basic_Desktop();
        }, nullptr);
    }
    else
    {
        basic_action_func(know_what);
    }
}
void Self_Carrier::Update_Basic_Desktop()
{
    for (int i = 0; i < carrier_widget_list.count(); i++)
    {
        switch (control_dock_pos)
        {
        case Control_Dock_Pos::Top:
        {
            carrier_widget_list[i]->move((i - carrier_now_page) * Carrier_Area->width(), control_Dock->height());
            carrier_widget_list[i]->resize(Carrier_Area->size() - QSize(0, control_Dock->height()));
            break;
        }
        case Control_Dock_Pos::Bottom:
        {
            carrier_widget_list[i]->move((i - carrier_now_page) * Carrier_Area->width(), 0);
            carrier_widget_list[i]->resize(Carrier_Area->size() - QSize(0, control_Dock->height()));
            break;
        }
        case Control_Dock_Pos::Left:
        {
            carrier_widget_list[i]->move(control_Dock->width(), (i - carrier_now_page) * Carrier_Area->height());
            carrier_widget_list[i]->resize(Carrier_Area->size() - QSize(control_Dock->width(), 0));
            break;
        }
        case Control_Dock_Pos::Right:
        {
            carrier_widget_list[i]->move(0, (i - carrier_now_page) * Carrier_Area->height());
            carrier_widget_list[i]->resize(Carrier_Area->size() - QSize(control_Dock->width(), 0));
            break;
        }
        }
        if (i == carrier_now_page)
        {
            carrier_widget_list[i]->show();
        }
        else
        {
            carrier_widget_list[i]->hide();
        }
        carrier_widget_list[i]->setMouseTracking(true);
    }
}
Carrier_Geometry_Host *Self_Carrier::container_geometry_host() const
{
    return geometry_host;
}
void Self_Carrier::rebind_widget_context(Basic_Widget *widget)
{
    if (!widget) return;
    widget->set_now_page(&carrier_now_page);
    widget->set_desktop_number(&carrier_page_number);
    widget->set_basic_list(&carrier_widget_list);
}
bool Self_Carrier::is_box_mode() const
{
    Qt::KeyboardModifiers mods = QApplication::keyboardModifiers();
    if (mods & Qt::ShiftModifier)
    {
        return false;
    }
    bool has_box_mod = (mods & Qt::AltModifier) || (mods & Qt::ControlModifier);
    if (inner_mouse_move)
    {
        return has_box_mod;
    }
    return true;
}
void Self_Carrier::mousePressEvent(QMouseEvent *event)
{
    if (is_box_mode())
    {
        if (event->button() == Qt::LeftButton)
        {
            for (Basic_Widget *widget : selected_list)
            {
                widget->set_select(false);
            }
            clear_selected();
            setup_rubber = true;
            origin_pos = event->pos();
            m_rubberBand->setGeometry(QRect(origin_pos, QSize()));
            m_rubberBand->show();
            return;
        }
    }
    Basic_Widget::mousePressEvent(event);
}
void Self_Carrier::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && setup_rubber)
    {
        setup_rubber = false;
        QRect sel_rect = m_rubberBand->geometry();
        m_rubberBand->hide();
        box_select(sel_rect);
        return;
    }
    Basic_Widget::mouseReleaseEvent(event);
}
void Self_Carrier::mouseMoveEvent(QMouseEvent *event)
{
    if (setup_rubber && m_rubberBand->isVisible() && (event->buttons() & Qt::LeftButton))
    {
        QRect rect = QRect(origin_pos, event->pos()).normalized();
        m_rubberBand->setGeometry(rect);
        return;
    }
    Basic_Widget::mouseMoveEvent(event);
}
void Self_Carrier::wheelEvent(QWheelEvent *event)
{
    if (event->angleDelta().y() == 0)
    {
        event->accept();
        return;
    }
    int angle = event->angleDelta().ry();
    if (angle > 0)
    {
        if (carrier_now_page <= 0)
        {
            event->accept();
            return;
        }
        carrier_now_page--;
        move_Timer->stop();
        desktop_move_x += Carrier_Area->width();
        Call_Timer_Move();
    }
    else
    {
        if (carrier_now_page >= carrier_page_number - 1)
        {
            event->accept();
            return;
        }
        carrier_now_page++;
        move_Timer->stop();
        desktop_move_x -= Carrier_Area->width();
        Call_Timer_Move();
    }
    control_Dock->Update_Widget();
    event->accept();
}

void Self_Carrier::setVisible(bool visible)
{
    if (m_owner_storage.isNull())
    {
        Basic_Widget::setVisible(visible);
    }
    else
    {
        Basic_Widget::setVisible(show_in_storage);
    }
}
void Self_Carrier::Call_Timer_Move()
{
    move_Timer->stop();
    timer_move_x = desktop_move_x;
    run_time = 0;
    for (int i = 0; i < carrier_widget_list.count(); ++i)
    {
        carrier_widget_list[i]->show();
    }
    move_Timer->start();
}
void Self_Carrier::Timer_End()
{
    if (run_time >= 15)
    {
        move_Timer->stop();
        Update_Carrier_Page();
        return;
    }
    run_time++;
    int move_x = timer_move_x / 15;
    desktop_move_x -= move_x;
    for (int i = 0; i < carrier_widget_list.count(); i++)
    {
        switch (control_dock_pos)
        {
        case Control_Dock_Pos::Top:
        {
            carrier_widget_list[i]->move(carrier_widget_list[i]->x() + move_x, 20);
            break;
        }
        case Control_Dock_Pos::Bottom:
        {
            carrier_widget_list[i]->move(carrier_widget_list[i]->x() + move_x, 0);
            break;
        }
        case Control_Dock_Pos::Left:
        {
            carrier_widget_list[i]->move(20, carrier_widget_list[i]->y() + move_x);
            break;
        }
        case Control_Dock_Pos::Right:
        {
            carrier_widget_list[i]->move(0, carrier_widget_list[i]->y() + move_x);
            break;
        }
        }
    }
}
void Self_Carrier::desktop_Move_Update(int delta_move)
{
    move_Timer->stop();
    desktop_move_x -= delta_move * Carrier_Area->width();
    Call_Timer_Move();
}
void Self_Carrier::box_select(QRect rect)
{
    if (carrier_now_page < 0 || carrier_now_page >= carrier_widget_list.count())
    {
        return;
    }
    QWidget *page = carrier_widget_list[carrier_now_page];
    QList<QObject *> children = page->children();
    for (QObject *obj : children)
    {
        auto *widget = qobject_cast<Basic_Widget *>(obj);
        if (!widget)
        {
            continue;
        }
        if (widget->geometry().intersects(rect))
        {
            if (widget->set_select(true))
            {
                add_selected(widget);
            }
        }
    }
}
void Self_Carrier::create_page()
{
    QWidget *new_page = new QWidget(Carrier_Area);
    new_page->setMouseTracking(true);
    new_page->hide();
    carrier_widget_list << new_page;
    carrier_page_number = carrier_widget_list.size();
    Update_Carrier_Page();
    control_Dock->Update_Widget();
}
void Self_Carrier::delete_page(int index)
{
    if (index < 0 || index >= carrier_widget_list.count())
    {
        return;
    }
    if (carrier_widget_list.count() <= 1)
    {
        QMessageBox::StandardButton box = QMessageBox::question(
            this, tr("删除载体页"), tr("只剩一页, 是否清空该页?"),
            QMessageBox::Yes | QMessageBox::No);
        if (box != QMessageBox::Yes)
        {
            return;
        }
        QWidget *fallback_parent = this->parentWidget();
        if (fallback_parent == nullptr)
        {
            return;
        }
        QList<QObject *> children = carrier_widget_list[index]->children();
        for (QObject *obj : children)
        {
            auto *widget = qobject_cast<Basic_Widget *>(obj);
            if (widget)
            {
                // 先记录全局坐标, 保证弹出前后 global_pos 不变
                QPoint global_topleft = widget->mapToGlobal(QPoint(0, 0));

                // 从旧几何宿主注销, 断开旧的 eventFilter / effect
                if (geometry_host != nullptr)
                {
                    geometry_host->unregister_widget(widget);
                }
                widget->set_geometry_host(nullptr);

                widget->current_carrier = -1;
                widget->in_carrier = false;
                widget->setParent(fallback_parent);
                QPoint local = fallback_parent->mapFromGlobal(global_topleft);
                widget->move(local);

                // attachment(如 Preview_File_Widget / Plugin_Widget) 跟随其他控件一起
                // 弹出时保持可见; 非 attachment(用户拖入页的) 保持原代码的 hide 语义,
                // 表示"清空该页"。
                if (widget->is_attachment)
                {
                    widget->show();
                }
                else
                {
                    widget->hide();
                }

                // 重新绑定上下文, 并注册到新的几何宿主
                QWidget *w = fallback_parent;
                while (w)
                {
                    if (auto *c = dynamic_cast<Container *>(w))
                    {
                        if (c->container_id() >= 0)
                        {
                            widget->in_carrier = true;
                            widget->current_carrier = c->container_id();
                        }
                        c->rebind_widget_context(widget);
                        Carrier_Geometry_Host *new_host = c->container_geometry_host();
                        if (new_host != nullptr)
                        {
                            widget->set_geometry_host(new_host);
                            new_host->register_widget(widget, c->current_page());
                        }
                        break;
                    }
                    w = w->parentWidget();
                }

                remove_selected(widget);
            }
        }
        return;
    }
    QMessageBox::StandardButton box = QMessageBox::question(
        this, tr("删除载体页"), tr("是否删除当前载体页?"),
        QMessageBox::Yes | QMessageBox::No);
    if (box != QMessageBox::Yes)
    {
        return;
    }
    QWidget *old_page = carrier_widget_list[index];

    // 在删除页面前，先剥离该页上的附属控件，防止它们被随之销毁或变成顶层窗口
    QWidget *fallback_parent = this->parentWidget();
    if (fallback_parent != nullptr)
    {
        const QList<QObject *> children = old_page->children();
        for (QObject *obj : children)
        {
            Basic_Widget *bw = qobject_cast<Basic_Widget *>(obj);
            if (bw && bw->is_attachment)
            {
                // 若 attachment 的拥有者仍在 old_page, 说明拥有者会随
                // old_page 一起销毁, attachment 应跟随拥有者一起消失,
                // 不应单独 detach.
                Basic_Widget *owner = bw->attachment_owner();
                if (owner != nullptr && owner->parentWidget() == old_page)
                {
                    continue;
                }
                // 先记录全局坐标, 保证弹出前后 global_pos 不变
                QPoint global_topleft = bw->mapToGlobal(QPoint(0, 0));

                // 从旧几何宿主注销
                if (geometry_host != nullptr)
                {
                    geometry_host->unregister_widget(bw);
                }
                bw->set_geometry_host(nullptr);

                bw->current_carrier = -1;
                bw->in_carrier = false;
                bw->setParent(fallback_parent);
                QPoint local = fallback_parent->mapFromGlobal(global_topleft);
                bw->move(local);
                bw->show();

                // 重新绑定上下文, 并注册到新的几何宿主
                QWidget *w = fallback_parent;
                while (w)
                {
                    if (auto *c = dynamic_cast<Container *>(w))
                    {
                        if (c->container_id() >= 0)
                        {
                            bw->in_carrier = true;
                            bw->current_carrier = c->container_id();
                        }
                        c->rebind_widget_context(bw);
                        Carrier_Geometry_Host *new_host = c->container_geometry_host();
                        if (new_host != nullptr)
                        {
                            bw->set_geometry_host(new_host);
                            new_host->register_widget(bw, c->current_page());
                        }
                        break;
                    }
                    w = w->parentWidget();
                }

                remove_selected(bw);
            }
        }
    }

    carrier_widget_list.removeAt(index);
    delete old_page;

    carrier_page_number = carrier_widget_list.size();
    if (carrier_now_page >= carrier_widget_list.count())
    {
        carrier_now_page = carrier_widget_list.count() - 1;
    }
    if (carrier_now_page < 0)
    {
        carrier_now_page = 0;
    }
    Update_Carrier_Page();
    control_Dock->Update_Widget();
}
void Self_Carrier::Update_Carrier_Page()
{
    Update_Basic_Desktop();
    close_button->raise();
    select_button->raise();
    control_Dock->raise();
}
bool Self_Carrier::is_selected(Basic_Widget *widget) const
{
    return selected_list.contains(widget);
}
void Self_Carrier::add_selected(Basic_Widget *widget)
{
    if (!widget)
    {
        return;
    }
    if (!selected_list.contains(widget))
    {
        selected_list.append(widget);
    }
    Select_Sender::instance()->Register_Selected(widget);
}
void Self_Carrier::remove_selected(Basic_Widget *widget)
{
    selected_list.removeOne(widget);
    Select_Sender::instance()->Unregister_Selected(widget);
}
void Self_Carrier::clear_selected()
{
    for (Basic_Widget *widget : selected_list)
    {
        Select_Sender::instance()->Unregister_Selected(widget);
    }
    selected_list.clear();
}
int Self_Carrier::container_id() const
{
    return self_carrier_id;
}
QWidget *Self_Carrier::container_widget() const
{
    if (carrier_now_page < 0 || carrier_now_page >= carrier_widget_list.count())
    {
        return nullptr;
    }
    return carrier_widget_list[carrier_now_page];
}
bool Self_Carrier::take_in(Basic_Widget *widget, QPoint global_pos)
{
    if (!widget)
    {
        return false;
    }
    // 防套娃: 不允许把自身拖入自身
    if (widget == this)
    {
        return false;
    }
    // 防套娃: 不允许把所属收纳容器拖入自身
    if (!m_owner_storage.isNull() && m_owner_storage.data() == widget)
    {
        return false;
    }
    // 防套娃: 不允许把包装了自身的收纳容器拖入自身
    Storage_Container *sc = qobject_cast<Storage_Container *>(widget);
    if (sc && sc->inner_carrier() == this)
    {
        return false;
    }
    // 防套娃: 如果 widget 是自己的某个祖先节点，也不能拖入
    QWidget *p = widget->parentWidget();
    while (p)
    {
        if (p == this)
        {
            return false;
        }
        p = p->parentWidget();
    }
    if (widget->current_carrier == self_carrier_id)
    {
        return false;
    }
    Container *c = dynamic_cast<Container *>(widget);
    if (c && c->owns_widget(this))
    {
        return false;
    }
    QWidget *target_page = container_widget();
    if (!target_page)
    {
        return false;
    }
    QPoint mouse_in_page = target_page->mapFromGlobal(global_pos);
    QPoint widget_topleft_global = widget->mapToGlobal(QPoint(0, 0));
    QPoint mouse_offset_in_widget = global_pos - widget_topleft_global;
    QPoint new_topleft = mouse_in_page - mouse_offset_in_widget;

    QSize page_size = target_page->size();
    QSize widget_size = widget->size();
    int max_x = page_size.width()  - widget_size.width();
    int max_y = page_size.height() - widget_size.height();
    if (max_x < 0)
    {
        max_x = 0;
    }
    if (max_y < 0)
    {
        max_y = 0;
    }
    new_topleft.setX(qBound(0, new_topleft.x(), max_x));
    new_topleft.setY(qBound(0, new_topleft.y(), max_y));

    widget->setParent(target_page);
    widget->in_carrier = true;
    widget->current_carrier = self_carrier_id;
    widget->set_now_page(&carrier_now_page);
    widget->set_desktop_number(&carrier_page_number);
    widget->set_basic_list(&carrier_widget_list);
    widget->move(new_topleft);
    widget->show();
    if (widget->is_select())
    {
        add_selected(widget);
    }
    if (geometry_host != nullptr)
    {
        geometry_host->register_widget(widget, carrier_now_page);
    }
    return true;
}
bool Self_Carrier::take_out(Basic_Widget *widget)
{
    if (!widget)
    {
        return false;
    }
    QWidget *new_parent = this->parentWidget();
    if (!new_parent)
    {
        return false;
    }
    QPoint global_topleft = widget->mapToGlobal(QPoint(0, 0));
    QPoint local_pos = new_parent->mapFromGlobal(global_topleft);
    widget->setParent(new_parent);
    widget->in_carrier = false;
    widget->current_carrier = -1;
    QWidget *w = new_parent;
    while (w)
    {
        if (auto *c = dynamic_cast<Container *>(w))
        {
            if (c->container_id() >= 0)
            {
                widget->in_carrier = true;
                widget->current_carrier = c->container_id();
            }
            break;
        }
        w = w->parentWidget();
    }
    widget->move(local_pos);
    widget->show();
    remove_selected(widget);
    return true;
}
int Self_Carrier::page_count() const
{
    return carrier_widget_list.count();
}
int Self_Carrier::current_page() const
{
    return carrier_now_page;
}
bool Self_Carrier::set_current_page(int page)
{
    if (page < 0 || page >= carrier_widget_list.count())
    {
        return false;
    }
    if (page == carrier_now_page)
    {
        return true;
    }
    carrier_now_page = page;
    Update_Carrier_Page();
    control_Dock->Update_Widget();
    return true;
}
QWidget *Self_Carrier::page_widget(int page) const
{
    if (page < 0 || page >= carrier_widget_list.count())
    {
        return nullptr;
    }
    return carrier_widget_list[page];
}
QList<Basic_Widget *> Self_Carrier::direct_basic_widgets(int page) const
{
    QList<Basic_Widget *> result;
    QWidget *w = page_widget(page);
    if (w == nullptr)
    {
        return result;
    }
    const QList<QObject *> children = w->children();
    for (QObject *obj : children)
    {
        Basic_Widget *bw = qobject_cast<Basic_Widget *>(obj);
        if (bw == nullptr)
        {
            continue;
        }
        result.append(bw);
    }
    return result;
}
int Self_Carrier::widget_page(Basic_Widget *widget) const
{
    if (widget == nullptr)
    {
        return -1;
    }
    int count = carrier_widget_list.count();
    for (int i = 0; i < count; ++i)
    {
        if (widget->parentWidget() == carrier_widget_list[i])
        {
            return i;
        }
    }
    return -1;
}
bool Self_Carrier::owns_widget(Basic_Widget *widget) const
{
    return widget_page(widget) >= 0;
}
void Self_Carrier::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    if (carrier_now_page != 0) settings->setValue("self_carrier_now_page", carrier_now_page);
    if (carrier_page_number != 1) settings->setValue("self_carrier_page_number", carrier_page_number);
    if (static_cast<int>(control_dock_pos) != 1) settings->setValue("control_dock_pos", static_cast<int>(control_dock_pos));
    if (inner_mouse_move != true) settings->setValue("self_carrier_inner_mouse_move", inner_mouse_move);

    control_Dock->save(settings);
    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->save(settings);
        geometry_plugin_root->notify_save();
    }
}
void Self_Carrier::load(QSettings *settings)
{
    Basic_Widget::load(settings);
    carrier_now_page = settings->value("self_carrier_now_page", 0).toInt();
    carrier_page_number = settings->value("self_carrier_page_number", 1).toInt();
    control_dock_pos = static_cast<Control_Dock_Pos>(settings->value("control_dock_pos", 1).toInt());
    inner_mouse_move = settings->value("self_carrier_inner_mouse_move", true).toBool();
    inner_mouse_move_action->setChecked(inner_mouse_move);
    if (carrier_page_number < 1)
    {
        carrier_page_number = 1;
    }
    if (carrier_now_page < 0 || carrier_now_page >= carrier_page_number)
    {
        carrier_now_page = 0;
    }
    for (int i = 0; i < carrier_widget_list.count(); ++i)
    {
        delete carrier_widget_list[i];
    }
    carrier_widget_list.clear();
    for (int i = 0; i < carrier_page_number; ++i)
    {
        QWidget *page = new QWidget(Carrier_Area);
        page->setMouseTracking(true);
        page->hide();
        carrier_widget_list << page;
    }
    control_Dock->load(settings);
    Update_Carrier_Page();
    control_Dock->Update_Widget();
    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->load(settings);
    }
}
void Self_Carrier::detach_attachments(QWidget *fallback_parent)
{
    if (fallback_parent == nullptr)
    {
        return;
    }
    for (QWidget *page : carrier_widget_list)
    {
        if (!page)
        {
            continue;
        }
        const QList<QObject *> children = page->children();
        for (QObject *obj : children)
        {
            auto *bw = qobject_cast<Basic_Widget *>(obj);
            if (!bw || !bw->is_attachment)
            {
                continue;
            }
            // 若 attachment 的拥有者(如 File_Tree)仍在同一页, 说明拥有者会
            // 随本页一起销毁, attachment 应跟随拥有者一起消失(由
            // ~File_Tree 的 deleteLater 删除), 不应单独 detach 到别处.
            Basic_Widget *owner = bw->attachment_owner();
            if (owner != nullptr && owner->parentWidget() == page)
            {
                continue;
            }
            QPoint global_topleft = bw->mapToGlobal(QPoint(0, 0));

            Container *new_container = nullptr;
            QWidget *w = fallback_parent;
            while (w)
            {
                if (auto *c = dynamic_cast<Container *>(w))
                {
                    new_container = c;
                    break;
                }
                w = w->parentWidget();
            }

            if (new_container)
            {
                bw->current_carrier = new_container->container_id();
                bw->in_carrier = bw->current_carrier >= 0;
            }
            else
            {
                bw->current_carrier = -1;
                bw->in_carrier = false;
            }

            QPoint local = fallback_parent->mapFromGlobal(global_topleft);
            // 先从旧几何宿主注销, 避免旧宿主留下悬挂的 eventFilter / transform / tracking
            if (geometry_host != nullptr)
            {
                geometry_host->unregister_widget(bw);
            }
            bw->setParent(fallback_parent);
            bw->set_geometry_host(nullptr);   // 断开旧宿主（若之前已加）
            bw->move(local);
            bw->show();

            if (new_container)
            {
                // 关键：重新绑定 now_page / desktop_number / basic_list
                new_container->rebind_widget_context(bw);

                // 几何宿主注册（之前讨论过）
                Carrier_Geometry_Host *new_host = new_container->container_geometry_host();
                if (new_host != nullptr)
                {
                    bw->set_geometry_host(new_host);
                    new_host->register_widget(bw, new_container->current_page());
                }

                if (bw->is_select())
                {
                    new_container->add_selected(bw);
                }
            }
        }
    }
}
void Self_Carrier::before_delete()
{
    // 关闭语义区分:
    //   auto_close == true  → Self_Carrier 真正被删除(deleteLater),
    //                         内部 attachment(如 Preview_File_Widget /
    //                         Plugin_Widget 的 carrier 等)必须弹到外层载体,
    //                         否则会被一起销毁。
    //   auto_close == false → Self_Carrier 属于 Storage_Container 的 inner_carrier,
    //                         关闭只是 hide(), 重新 show() 会恢复可见。
    //                         此时 attachment 应跟随 Self_Carrier 一起隐藏,
    //                         不要弹出(否则会失去原有"归属", 表现为
    //                         File_Tree 里第二次点击才出现、位置漂移)。
    //
    //   注意: Storage_Container 被真正销毁(不是隐藏)时, 由于它直接
    //   delete m_inner_carrier 而不走本函数, 会显式调用 detach_attachments().
    if (!auto_close)
    {
        return;
    }
    detach_attachments(this->parentWidget());
}
void Self_Carrier::set_external_menu(QMenu *menu)
{
    if (!menu)
    {
        return;
    }
    if (external_menu_added)
    {
        return;
    }
    external_menu = menu;
    this->menu->insertMenu(create_page_action, external_menu);
    external_menu_added = true;
}
void Self_Carrier::set_create_widget_func(Create_Widget_Func func)
{
    create_widget_func = func;
}
void Self_Carrier::set_drop_files_func(Drop_Files_Func func)
{
    drop_files_func = func;
}
void Self_Carrier::dragEnterEvent(QDragEnterEvent *event)
{
    if (!m_allow_drop || !(*m_allow_drop))
    {
        return;
    }
    if (!drop_files_func)
    {
        return;
    }
    if (event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
    }
}
void Self_Carrier::dropEvent(QDropEvent *event)
{
    if (!m_allow_drop || !(*m_allow_drop))
    {
        return;
    }
    if (!drop_files_func)
    {
        return;
    }
    if (!event->mimeData()->hasUrls())
    {
        return;
    }
    QWidget *target_page = container_widget();
    if (!target_page)
    {
        return;
    }
    QStringList filenames;
    for (QUrl url : event->mimeData()->urls())
    {
        if (url.isValid())
        {
            filenames << url.path();
        }
    }
    if (filenames.isEmpty())
    {
        return;
    }
    QPoint pos_in_page = target_page->mapFromGlobal(this->mapToGlobal(event->pos()));
    drop_files_func(target_page,
                    filenames,
                    pos_in_page,
                    &carrier_now_page,
                    &carrier_page_number,
                    &carrier_widget_list,
                    self_carrier_id);
    event->acceptProposedAction();
}
