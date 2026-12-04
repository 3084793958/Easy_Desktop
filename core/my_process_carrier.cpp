#include "my_process_carrier.h"
#include "core/select/select_sender.h"
#include "core/select/select_carrier_registry.h"
#include "core/dialog/drop_files_geometry_dialog.h"
#include <QApplication>
#include <QMouseEvent>
#include <QFileDialog>
#include <QMessageBox>
#include <QMimeData>
#include "core/dialog/page_control_dock_style_dialog.h"
#include "core/tools/my_x11_libs.h"
#include "core/carrier_geometry/carrier_geometry_host.h"
#include "core/carrier_geometry/carrier_geometry_plugin_root.h"
void My_Process_Carrier::set_drop_files_func(Drop_Files_Func func)
{
    drop_files_func = func;
}
My_Process_Carrier::My_Process_Carrier(QWidget *parent)
    :Basic_Widget(parent)
{
    this->setMouseTracking(true);
    this->setAcceptDrops(true);
    Basic_Carrier->setMouseTracking(true);
    control_Dock->setMouseTracking(true);

    self_carrier_id = Carrier_Registry::instance()->Register(this);

    menu->addAction(create_process_widget_action);
    menu->addAction(create_file_widget_action);
    menu->addAction(get_process_widget_action);
    load_file_action->addAction(load_files);
    load_file_action->addAction(load_dir);
    menu->addMenu(load_file_action);
    menu->addSeparator();
    menu->addAction(create_carrier_action);
    menu->addAction(delete_carrier_action);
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

    control_Dock->Set_Now_page(&carrier_now_page);
    control_Dock->Set_Desktop_Number(&carrier_page_number);
    control_Dock->Set_Dock_Pos(&control_dock_pos);
    control_Dock->show();
    connect(control_Dock, &Page_Control_Dock::pageChanged, this, &My_Process_Carrier::desktop_Move_Update);

    connect(this, &Basic_Widget::size_changed, this, [=]
    {
        Basic_Carrier->setGeometry(this->get_self()->geometry());
        My_Process_Carrier::Update_Basic_Desktop();
        control_Dock->Update_Widget();
    });

    carrier_widget_list << new QWidget(this->Basic_Carrier);
    Update_Basic_Desktop();
    resize(245, 265);
    move_Timer->setInterval(30);
    connect(move_Timer, &QTimer::timeout, this, &My_Process_Carrier::Timer_End);
    show();
    close_button->raise();
    m_rubberBand->hide();

    geometry_host = new Carrier_Geometry_Host(this, this);
    geometry_plugin_root = new Carrier_Geometry_Plugin_Root(geometry_host, this);
}
My_Process_Carrier::~My_Process_Carrier()
{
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
    if (my_process_carrier_list)
    {
        my_process_carrier_list->removeOne(this);
    }
    clear_selected();
}
void My_Process_Carrier::box_select(QRect rect)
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
QWidget *My_Process_Carrier::container_widget() const
{
    if (carrier_now_page < 0 || carrier_now_page >= carrier_widget_list.count())
    {
        return nullptr;
    }
    return carrier_widget_list[carrier_now_page];
}
bool My_Process_Carrier::take_in(Basic_Widget *widget, QPoint global_pos)
{
    if (!widget)
    {
        return false;
    }
    if (!qobject_cast<Process_Widget *>(widget))
    {
        return false;
    }
    if (widget->current_carrier == self_carrier_id)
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
    int max_x = qMax(0, page_size.width()  - widget_size.width());
    int max_y = qMax(0, page_size.height() - widget_size.height());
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
bool My_Process_Carrier::take_out(Basic_Widget *widget)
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

Carrier_Geometry_Host *My_Process_Carrier::container_geometry_host() const
{
    return geometry_host;
}
void My_Process_Carrier::rebind_widget_context(Basic_Widget *widget)
{
    if (!widget) return;
    widget->set_now_page(&carrier_now_page);
    widget->set_desktop_number(&carrier_page_number);
    widget->set_basic_list(&carrier_widget_list);
}
int My_Process_Carrier::page_count() const
{
    return carrier_widget_list.count();
}
int My_Process_Carrier::current_page() const
{
    return carrier_now_page;
}
bool My_Process_Carrier::set_current_page(int page)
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
    Update_Basic_Desktop();
    control_Dock->Update_Widget();
    return true;
}
QWidget *My_Process_Carrier::page_widget(int page) const
{
    if (page < 0 || page >= carrier_widget_list.count())
    {
        return nullptr;
    }
    return carrier_widget_list[page];
}
QList<Basic_Widget *> My_Process_Carrier::direct_basic_widgets(int page) const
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
int My_Process_Carrier::widget_page(Basic_Widget *widget) const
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
bool My_Process_Carrier::owns_widget(Basic_Widget *widget) const
{
    return widget_page(widget) >= 0;
}
bool My_Process_Carrier::is_box_mode() const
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
void My_Process_Carrier::mousePressEvent(QMouseEvent *event)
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
void My_Process_Carrier::mouseReleaseEvent(QMouseEvent *event)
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
void My_Process_Carrier::mouseMoveEvent(QMouseEvent *event)
{
    if (setup_rubber && m_rubberBand->isVisible() && (event->buttons() & Qt::LeftButton))
    {
        QRect rect = QRect(origin_pos, event->pos()).normalized();
        m_rubberBand->setGeometry(rect);
        return;
    }
    Basic_Widget::mouseMoveEvent(event);
}
bool My_Process_Carrier::is_selected(Basic_Widget *widget) const
{
    return selected_list.contains(widget);
}
void My_Process_Carrier::add_selected(Basic_Widget *widget)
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
void My_Process_Carrier::remove_selected(Basic_Widget *widget)
{
    selected_list.removeOne(widget);
    Select_Sender::instance()->Unregister_Selected(widget);
}
void My_Process_Carrier::clear_selected()
{
    for (Basic_Widget *widget : selected_list)
    {
        Select_Sender::instance()->Unregister_Selected(widget);
    }
    selected_list.clear();
}
int My_Process_Carrier::container_id() const
{
    return self_carrier_id;
}
void My_Process_Carrier::before_delete()
{
    QWidget *new_parent = this->parentWidget();
    if (!new_parent)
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
            // 与 Self_Carrier::detach_attachments 保持一致:
            // 若 attachment 的拥有者(如 File_Tree)仍在本页, 说明拥有者会
            // 随本页一起销毁, attachment 应跟随拥有者一起消失, 不应单独
            // detach, 否则会出现 "File_Tree 死, Preview_File_Widget 活" 的
            // 生命周期不同步.
            Basic_Widget *owner = bw->attachment_owner();
            if (owner != nullptr && owner->parentWidget() == page)
            {
                continue;
            }
            QPoint global_topleft = bw->mapToGlobal(QPoint(0, 0));

            Container *new_container = nullptr;
            QWidget *w = new_parent;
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

            QPoint local = new_parent->mapFromGlobal(global_topleft);
            // 先从旧几何宿主注销, 避免旧宿主留下悬挂的 eventFilter / transform / tracking
            if (geometry_host != nullptr)
            {
                geometry_host->unregister_widget(bw);
            }
            bw->setParent(new_parent);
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
QWidget *My_Process_Carrier::get_N_parentWidget(QWidget *ptr, int num)
{
    for (int i = 0; i < num; ++i)
    {
        if (!ptr)
        {
            return nullptr;
        }
        ptr = ptr->parentWidget();
    }
    return ptr;
}
void My_Process_Carrier::contextMenuEvent(QContextMenuEvent *event)
{
    get_process_widget_action->setEnabled(process_widget_p && process_widget_p->second);
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == inner_mouse_move_action)
    {
        inner_mouse_move = inner_mouse_move_action->isChecked();
        return;
    }
    context_solution(know_what, event->globalPos());
}
void My_Process_Carrier::context_solution(QAction *know_what, QPoint pos)
{
    if (know_what == nullptr)
    {
        return;
    }
    else if (know_what == create_process_widget_action)
    {
        Process_Widget *new_process_widget = new Process_Widget(carrier_widget_list[carrier_now_page]);
        new_process_widget->connect(new_process_widget, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (new_process_widget->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *selected_widget : selected_now)
                {
                    if (new_process_widget == selected_widget)
                    {
                        continue;
                    }
                    if (Process_Widget *ptr = qobject_cast<Process_Widget *>(selected_widget))
                    {
                        ptr_list << ptr;
                    }
                }
                *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, new_process_widget);
            }
            else
            {
                *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, new_process_widget);
            }
        });
        new_process_widget->connect(new_process_widget, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = new_process_widget->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(new_process_widget, 4))
            {
                m_global_pos = new_process_widget->mapTo(ptr, QPoint(0, 0));
            }
            if (new_process_widget->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(new_process_widget, 3))
                {
                    if (My_Process_Carrier *carrier_ptr = qobject_cast<My_Process_Carrier *>(ptr))
                    {
                        QList<Basic_Widget *> copy_list = carrier_ptr->selected_list;
                        for (int i = 0; i < copy_list.count(); ++i)
                        {
                            if (Process_Widget *pw = qobject_cast<Process_Widget *>(copy_list[i]))
                            {
                                pw->in_carrier = false;
                                pw->current_carrier = -1;
                                QPoint prev_pos = pw->pos();
                                pw->setParent(this->parentWidget());
                                pw->set_now_page(now_page);
                                pw->set_desktop_number(desktop_number);
                                pw->set_basic_list(basic_list);
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                            }
                        }
                    }
                }
            }
            else
            {
                new_process_widget->in_carrier = false;
                new_process_widget->current_carrier = -1;
                new_process_widget->setParent(this->parentWidget());
                new_process_widget->set_now_page(now_page);
                new_process_widget->set_desktop_number(desktop_number);
                new_process_widget->set_basic_list(basic_list);
                new_process_widget->move(m_global_pos);
                new_process_widget->show();
            }
        });
        new_process_widget->connect(new_process_widget, &Process_Widget::clean_Moving_List, this, [=]
        {
            *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });

        new_process_widget->in_carrier = true;
        new_process_widget->current_carrier = self_carrier_id;
        new_process_widget->set_now_page(&carrier_now_page);
        new_process_widget->set_desktop_number(&carrier_page_number);
        new_process_widget->set_basic_list(&carrier_widget_list);
        new_process_widget->move(Basic_Carrier->mapFromGlobal(pos));
        process_widget_list->append(new_process_widget);
        new_process_widget->process_widget_list = process_widget_list;
        if (geometry_host != nullptr)
        {
            geometry_host->register_widget(new_process_widget, carrier_now_page);
        }
    }
    else if (know_what == create_file_widget_action)
    {
        File_Widget *new_process_widget = new File_Widget(carrier_widget_list[carrier_now_page]);
        new_process_widget->connect(new_process_widget, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (new_process_widget->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *selected_widget : selected_now)
                {
                    if (new_process_widget == selected_widget)
                    {
                        continue;
                    }
                    if (Process_Widget *ptr = qobject_cast<Process_Widget *>(selected_widget))
                    {
                        ptr_list << ptr;
                    }
                }
                *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, new_process_widget);
            }
            else
            {
                *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, new_process_widget);
            }
        });
        new_process_widget->connect(new_process_widget, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = new_process_widget->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(new_process_widget, 4))
            {
                m_global_pos = new_process_widget->mapTo(ptr, QPoint(0, 0));
            }
            if (new_process_widget->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(new_process_widget, 3))
                {
                    if (My_Process_Carrier *carrier_ptr = qobject_cast<My_Process_Carrier *>(ptr))
                    {
                        QList<Basic_Widget *> copy_list = carrier_ptr->selected_list;
                        for (int i = 0; i < copy_list.count(); ++i)
                        {
                            if (Process_Widget *pw = qobject_cast<Process_Widget *>(copy_list[i]))
                            {
                                pw->in_carrier = false;
                                pw->current_carrier = -1;
                                QPoint prev_pos = pw->pos();
                                pw->setParent(this->parentWidget());
                                pw->set_now_page(now_page);
                                pw->set_desktop_number(desktop_number);
                                pw->set_basic_list(basic_list);
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                            }
                        }
                    }
                }
            }
            else
            {
                new_process_widget->in_carrier = false;
                new_process_widget->current_carrier = -1;
                new_process_widget->setParent(this->parentWidget());
                new_process_widget->set_now_page(now_page);
                new_process_widget->set_desktop_number(desktop_number);
                new_process_widget->set_basic_list(basic_list);
                new_process_widget->move(m_global_pos);
                new_process_widget->show();
            }
        });
        new_process_widget->connect(new_process_widget, &Process_Widget::clean_Moving_List, this, [=]
        {
            *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });
        new_process_widget->in_carrier = true;
        new_process_widget->current_carrier = self_carrier_id;
        new_process_widget->set_now_page(&carrier_now_page);
        new_process_widget->set_desktop_number(&carrier_page_number);
        new_process_widget->set_basic_list(&carrier_widget_list);
        new_process_widget->move(Basic_Carrier->mapFromGlobal(pos));
        file_widget_list->append(new_process_widget);
        new_process_widget->file_widget_list = file_widget_list;
        new_process_widget->file_open_way_process = file_open_way_process;
        new_process_widget->file_open_info_process = file_open_info_process;
        new_process_widget->file_open_path_process = file_open_path_process;
        new_process_widget->terminal_process = terminal_process;
        if (geometry_host != nullptr)
        {
            geometry_host->register_widget(new_process_widget, carrier_now_page);
        }
    }
    else if (know_what == get_process_widget_action)
    {
        if (!process_widget_p)
        {
            return;
        }
        if (!process_widget_p->second)
        {
            return;
        }

        QPoint m_origin_pos = process_widget_p->second->pos();
        QPoint m_to_pos = Basic_Carrier->mapFromGlobal(pos);
        QPoint m_delta_pos = m_to_pos - m_origin_pos;
        for (int i = 0; i < process_widget_p->first.count(); ++i)
        {
            Process_Widget *pw = process_widget_p->first.at(i);
            QPoint prev_pos = pw->pos();
            pw->setParent(carrier_widget_list[carrier_now_page]);
            pw->in_carrier = true;
            pw->current_carrier = self_carrier_id;
            pw->set_now_page(&carrier_now_page);
            pw->set_desktop_number(&carrier_page_number);
            pw->set_basic_list(&carrier_widget_list);
            pw->move(prev_pos + m_delta_pos);
            pw->show();
            this->add_selected(pw);
            if (geometry_host != nullptr)
            {
                geometry_host->register_widget(pw, carrier_now_page);
            }
        }

        process_widget_p->second->setParent(carrier_widget_list[carrier_now_page]);
        process_widget_p->second->in_carrier = true;
        process_widget_p->second->current_carrier = self_carrier_id;
        process_widget_p->second->set_now_page(&carrier_now_page);
        process_widget_p->second->set_desktop_number(&carrier_page_number);
        process_widget_p->second->set_basic_list(&carrier_widget_list);
        process_widget_p->second->move(m_to_pos);
        process_widget_p->second->show();

        if (process_widget_p->second->is_select())
        {
            this->add_selected(process_widget_p->second);
        }
        if (geometry_host != nullptr)
        {
            geometry_host->register_widget(process_widget_p->second, carrier_now_page);
        }

        *process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
    }
    else if (know_what == load_files || know_what == load_dir)
    {
        QStringList filenames;
        if (know_what == load_files)
        {
            filenames = QFileDialog::getOpenFileNames(nullptr, tr("获取文件"), QDir::homePath());
        }
        else
        {
            filenames << QFileDialog::getExistingDirectory(nullptr, tr("获取文件夹"), QDir::homePath());
        }
        My_X11_Libs::X11_Raise();

        QWidget *target_page = container_widget();
        if (!target_page)
        {
            return;
        }

        drop_files_func(target_page,
                        filenames,
                        QPoint(90, 90),
                        &carrier_now_page,
                        &carrier_page_number,
                        &carrier_widget_list,
                        self_carrier_id);
    }
    else if (know_what == create_carrier_action)
    {
        carrier_widget_list << new QWidget(this->Basic_Carrier);
        Update_Basic_Desktop();
        carrier_page_number = carrier_widget_list.size();
        control_Dock->Update_Widget();
    }
    else if (know_what == delete_carrier_action)
    {
        QMessageBox::StandardButton box = QMessageBox::question(this, tr("删除当前载体页"), tr("是否删除当前载体页?"), QMessageBox::Yes | QMessageBox::No);
        if (box != QMessageBox::Yes)
        {
            return;
        }
        if (carrier_widget_list.count() <= 1)
        {
            auto desktop = carrier_widget_list[carrier_now_page];
            carrier_widget_list.removeAt(carrier_now_page);
            delete desktop;
            carrier_widget_list << new QWidget(this->Basic_Carrier);
            Update_Basic_Desktop();
            return;
        }
        if (carrier_now_page >= 0 && carrier_now_page < carrier_widget_list.count())
        {
            auto desktop = carrier_widget_list[carrier_now_page];
            carrier_widget_list.removeAt(carrier_now_page);
            delete desktop;
            carrier_page_number = carrier_widget_list.size();
            if (carrier_now_page >= carrier_widget_list.count())
            {
                carrier_now_page = carrier_widget_list.count() - 1;
            }
            control_Dock->Update_Widget();
            Update_Basic_Desktop();
        }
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
    else if (know_what == load_geometry_plugin_action)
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
    }
    else if (know_what == unload_geometry_plugin_action)
    {
        if (geometry_plugin_root != nullptr)
        {
            geometry_plugin_root->unload_plugin();
        }
    }
    else if (know_what == set_geometry_plugin_action)
    {
        if (geometry_plugin_root != nullptr)
        {
            geometry_plugin_root->call_plugin_settings();
        }
    }
    else
    {
        basic_action_func(know_what);
    }
}
void My_Process_Carrier::wheelEvent(QWheelEvent *event)
{
    if (event->angleDelta().y() != 0)
    {
        int angle = event->angleDelta().ry();
        if (angle > 0)
        {
            if (carrier_now_page <= 0)
            {
                return;
            }
            carrier_now_page--;
            move_Timer->stop();
            if (control_dock_pos == Control_Dock_Pos::Left || control_dock_pos == Control_Dock_Pos::Right)
            {
                desktop_move_x += this->Basic_Carrier->height();
            }
            else
            {
                desktop_move_x += this->Basic_Carrier->width();
            }
            My_Process_Carrier::Call_Timer_Move();
        }
        else
        {
            if (carrier_now_page >= carrier_page_number - 1)
            {
                return;
            }
            carrier_now_page++;
            move_Timer->stop();
            if (control_dock_pos == Control_Dock_Pos::Left || control_dock_pos == Control_Dock_Pos::Right)
            {
                desktop_move_x -= this->Basic_Carrier->height();
            }
            else
            {
                desktop_move_x -= this->Basic_Carrier->width();
            }
            My_Process_Carrier::Call_Timer_Move();
        }
        control_Dock->Update_Widget();
    }
    event->accept();
}
void My_Process_Carrier::dragEnterEvent(QDragEnterEvent *event)
{
    if (!drop_files_func)
    {
        return;
    }
    if (event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
    }
}
void My_Process_Carrier::dropEvent(QDropEvent *event)
{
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
void My_Process_Carrier::desktop_Move_Update(int delta_move)
{
    move_Timer->stop();
    if (control_dock_pos == Control_Dock_Pos::Left || control_dock_pos == Control_Dock_Pos::Right)
    {
        desktop_move_x -= delta_move * this->Basic_Carrier->height();
    }
    else
    {
        desktop_move_x -= delta_move * this->Basic_Carrier->width();
    }
    My_Process_Carrier::Call_Timer_Move();
}
void My_Process_Carrier::Call_Timer_Move()
{
    move_Timer->stop();
    timer_move_x = desktop_move_x;
    run_time = 0;
    for (int i = 0; i < carrier_widget_list.count(); i++)
    {
        carrier_widget_list[i]->show();
    }
    move_Timer->start();
}
void My_Process_Carrier::Timer_End()
{
    if (run_time >= 15)
    {
        move_Timer->stop();
        My_Process_Carrier::Update_Basic_Desktop();
        return;
    }
    run_time++;
    int move_x;
    move_x = timer_move_x / 15;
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
void My_Process_Carrier::Update_Basic_Desktop()
{
    for (int i = 0; i < carrier_widget_list.count(); i++)
    {
        switch (control_dock_pos)
        {
        case Control_Dock_Pos::Top:
        {
            carrier_widget_list[i]->move((i - carrier_now_page) * Basic_Carrier->width(), control_Dock->height());
            carrier_widget_list[i]->resize(Basic_Carrier->size() - QSize(0, control_Dock->height()));
            break;
        }
        case Control_Dock_Pos::Bottom:
        {
            carrier_widget_list[i]->move((i - carrier_now_page) * Basic_Carrier->width(), 0);
            carrier_widget_list[i]->resize(Basic_Carrier->size() - QSize(0, control_Dock->height()));
            break;
        }
        case Control_Dock_Pos::Left:
        {
            carrier_widget_list[i]->move(control_Dock->width(), (i - carrier_now_page) * Basic_Carrier->height());
            carrier_widget_list[i]->resize(Basic_Carrier->size() - QSize(control_Dock->width(), 0));
            break;
        }
        case Control_Dock_Pos::Right:
        {
            carrier_widget_list[i]->move(0, (i - carrier_now_page) * Basic_Carrier->height());
            carrier_widget_list[i]->resize(Basic_Carrier->size() - QSize(control_Dock->width(), 0));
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
Page_Dock_Button::Page_Dock_Button(QWidget *parent)
    :QPushButton(parent)
{
    setFocusPolicy(Qt::NoFocus);
    setStyleSheet("QPushButton{border-radius:5px 5px;background:rgba(255,255,255,150)}"
                  "QPushButton:hover{border-radius:5px 5px;background:rgba(255,255,255,200)}"
                  "QPushButton:pressed{border-radius:5px 5px;background:rgba(255,255,255,150)}");
    connect(this, &QPushButton::pressed, this, [=]
    {
        int delta_page = Button_Number - *now_page;
        *now_page = Button_Number;
        Page_Control_Dock *dock = qobject_cast<Page_Control_Dock *>(this->parent());
        if (dock)
        {
            dock->Changed_Signals();
            emit dock->pageChanged(delta_page);
        }
    });
    show();
}
void Page_Dock_Button::set_Number(int number)
{
    Button_Number = number;
}
void Page_Dock_Button::set_Now_Page(int *m_now_page)
{
    now_page = m_now_page;
}
void Page_Dock_Button::Update_Button()
{
    auto *ptr = dynamic_cast<Page_Control_Dock *>(this->parent());
    if (*now_page == Button_Number)
    {
        if (control_dock_pos && (*control_dock_pos == Control_Dock_Pos::Left || *control_dock_pos == Control_Dock_Pos::Right))
        {
            resize(ptr->button_broder_radius * 2, ptr->button_length);
        }
        else
        {
            resize(ptr->button_length, ptr->button_broder_radius * 2);
        }
    }
    else
    {
        resize(ptr->button_broder_radius * 2, ptr->button_broder_radius * 2);
    }
}
void Page_Dock_Button::Set_Dock_Pos(Control_Dock_Pos *m_control_dock_pos)
{
    control_dock_pos = m_control_dock_pos;
}
void Page_Dock_Button::Update_Color_style()
{
    auto *ptr = dynamic_cast<Page_Control_Dock *>(this->parent());
    setStyleSheet(QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5)}"
                          "QPushButton:hover{border-radius:%1px %1px;background:rgba(%6,%7,%8,%9)}"
                          "QPushButton:pressed{border-radius:%1px %1px;background:rgba(%10,%11,%12,%13)}")
                  .arg(ptr->button_broder_radius)
                  .arg(ptr->button_color.red()).arg(ptr->button_color.green()).arg(ptr->button_color.blue()).arg(ptr->button_color.alpha())
                  .arg(ptr->button_hover_color.red()).arg(ptr->button_hover_color.green()).arg(ptr->button_hover_color.blue()).arg(ptr->button_hover_color.alpha())
                  .arg(ptr->button_pressed_color.red()).arg(ptr->button_pressed_color.green()).arg(ptr->button_pressed_color.blue()).arg(ptr->button_pressed_color.alpha())
                  );
}
Page_Control_Dock::Page_Control_Dock(QWidget *parent)
    :QWidget(parent)
{
    show();
}
void Page_Control_Dock::Update_Widget()
{
    int delta_number = *Desktop_NUmber - Dock_Button_List.count();
    if (delta_number > 0)
    {
        for (int i = 0; i < delta_number; i++)
        {
            Page_Dock_Button *push_button = new Page_Dock_Button(this);
            Dock_Button_List << push_button;
            push_button->setMouseTracking(true);
            push_button->set_Now_Page(now_page);
            push_button->Set_Dock_Pos(control_dock_pos);
            push_button->setObjectName("button" + QString::number(i));
            push_button->show();
        }
    }
    else
    {
        for (int i = 0; i < -delta_number; i++)
        {
            QPushButton *button = Dock_Button_List[*Desktop_NUmber];
            Dock_Button_List.removeAt(*Desktop_NUmber);
            disconnect(button, nullptr, this, nullptr);
            delete button;
        }
    }
    for (int i = 0; i < Dock_Button_List.count(); i++)
    {
        Dock_Button_List[i]->set_Number(i);
        Dock_Button_List[i]->Update_Button();
        if (i == 0)
        {
            if (control_dock_pos && (*control_dock_pos == Control_Dock_Pos::Left || *control_dock_pos == Control_Dock_Pos::Right))
            {
                Dock_Button_List[i]->move(button_broder_radius, 25);
            }
            else
            {
                Dock_Button_List[i]->move(25, button_broder_radius);
            }
        }
        else
        {
            if (control_dock_pos && (*control_dock_pos == Control_Dock_Pos::Left || *control_dock_pos == Control_Dock_Pos::Right))
            {
                Dock_Button_List[i]->move(button_broder_radius, Dock_Button_List[i - 1]->y() + Dock_Button_List[i - 1]->height() + button_space);
            }
            else
            {
                Dock_Button_List[i]->move(Dock_Button_List[i - 1]->x() + Dock_Button_List[i - 1]->width() + button_space, button_broder_radius);
            }
        }
        Dock_Button_List[i]->raise();
    }
    if (Dock_Button_List.count() <= 1)
    {
        hide();
        return;
    }
    show();
    if (control_dock_pos && (*control_dock_pos == Control_Dock_Pos::Left || *control_dock_pos == Control_Dock_Pos::Right))
    {
        resize(button_broder_radius * 4, Dock_Button_List.back()->y() + Dock_Button_List.back()->height() + 25);
    }
    else
    {
        resize(Dock_Button_List.back()->x() + Dock_Button_List.back()->width() + 25, button_broder_radius * 4);
    }
    QSize parent_size = this->parentWidget()->size();
    if (control_dock_pos)
    {
        switch (*control_dock_pos)
        {
        case Control_Dock_Pos::Top:
        {
            int move_x = (parent_size.width() - this->width()) / 2;
            int move_y = 0;
            move(move_x, move_y);
            break;
        }
        case Control_Dock_Pos::Bottom:
        {
            int move_x = (parent_size.width() - this->width()) / 2;
            int move_y = parent_size.height() - button_broder_radius * 4;
            move(move_x, move_y);
            break;
        }
        case Control_Dock_Pos::Left:
        {
            int move_x = 0;
            int move_y = (parent_size.height() - this->height()) / 2;
            move(move_x, move_y);
            break;
        }
        case Control_Dock_Pos::Right:
        {
            int move_x = parent_size.width() - button_broder_radius * 4;
            int move_y = (parent_size.height() - this->height()) / 2;
            move(move_x, move_y);
            break;
        }
        }
    }
    else
    {
        int move_x = (parent_size.width() - this->width()) / 2;
        int move_y = parent_size.height() - button_broder_radius * 4;
        move(move_x, move_y);
    }
    raise();
}
void Page_Control_Dock::load(QSettings *settings)
{
    button_color = QColor::fromRgba(settings->value("Page_Control_Dock_button_color", QColor(255, 255, 255, 150).rgba()).toUInt());
    button_pressed_color = QColor::fromRgba(settings->value("Page_Control_Dock_button_pressed_color", QColor(255, 255, 255, 200).rgba()).toUInt());
    button_hover_color = QColor::fromRgba(settings->value("Page_Control_Dock_button_hover_color", QColor(255, 255, 255, 150).rgba()).toUInt());

    button_broder_radius = settings->value("Page_Control_Dock_button_broder_radius", 5).toInt();
    button_length = settings->value("Page_Control_Dock_button_length", 50).toInt();
    button_space = settings->value("Page_Control_Dock_button_space", 20).toInt();

    Page_Control_Dock::Update_Widget();
    Page_Control_Dock::Update_Color_style();
}
void Page_Control_Dock::save(QSettings *settings)
{
    if (button_color.rgba() != QColor(255, 255, 255, 150).rgba()) settings->setValue("Page_Control_Dock_button_color", button_color.rgba());
    if (button_pressed_color.rgba() != QColor(255, 255, 255, 200).rgba()) settings->setValue("Page_Control_Dock_button_pressed_color", button_pressed_color.rgba());
    if (button_hover_color.rgba() != QColor(255, 255, 255, 150).rgba()) settings->setValue("Page_Control_Dock_button_hover_color", button_hover_color.rgba());

    if (button_broder_radius != 5) settings->setValue("Page_Control_Dock_button_broder_radius", button_broder_radius);
    if (button_length != 50) settings->setValue("Page_Control_Dock_button_length", button_length);
    if (button_space != 20) settings->setValue("Page_Control_Dock_button_space", button_space);
}
void Page_Control_Dock::Changed_Signals()
{
    for (int i = 0; i < Dock_Button_List.count(); i++)
    {
        Dock_Button_List[i]->Update_Button();
    }
    Update_Widget();
}
void Page_Control_Dock::Set_Dock_Pos(Control_Dock_Pos *m_control_dock_pos)
{
    control_dock_pos = m_control_dock_pos;
}
void Page_Control_Dock::Update_Color_style()
{
    for (int i = 0; i < Dock_Button_List.count(); ++i)
    {
        Dock_Button_List[i]->Update_Color_style();
    }
}
void Page_Control_Dock::Set_Desktop_Number(int *number)
{
    Desktop_NUmber = number;
}
void Page_Control_Dock::Set_Now_page(int *m_now_page)
{
    now_page = m_now_page;
}
void My_Process_Carrier::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    if (carrier_now_page != 0) settings->setValue("carrier_now_page", carrier_now_page);
    if (carrier_page_number != 1) settings->setValue("carrier_page_number", carrier_page_number);
    if (static_cast<int>(control_dock_pos) != 1) settings->setValue("control_dock_pos", static_cast<int>(control_dock_pos));
    if (inner_mouse_move != true) settings->setValue("inner_mouse_move", inner_mouse_move);
    for (int i = 0; i < carrier_widget_list.count(); i++)
    {
        for (int j = 0; j < carrier_widget_list[i]->children().count(); j++)
        {
            if (auto *pw = qobject_cast<Process_Widget *>(carrier_widget_list[i]->children()[j]))
            {
                pw->current_carrier = save_index_number;
            }
        }
    }
    control_Dock->save(settings);
    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->save(settings);
        geometry_plugin_root->notify_save();
    }
}
void My_Process_Carrier::load(QSettings *settings)
{
    Basic_Widget::load(settings);
    carrier_now_page = settings->value("carrier_now_page", 0).toInt();
    carrier_page_number = settings->value("carrier_page_number", 1).toInt();
    control_dock_pos = static_cast<Control_Dock_Pos>(settings->value("control_dock_pos", 1).toInt());
    inner_mouse_move = settings->value("inner_mouse_move", true).toBool();
    inner_mouse_move_action->setChecked(inner_mouse_move);
    if (carrier_now_page < 0)
    {
        carrier_now_page = 0;
    }
    if (carrier_page_number < 1)
    {
        carrier_page_number = 1;
    }
    if (carrier_now_page >= carrier_page_number)
    {
        carrier_now_page = carrier_page_number - 1;
    }
    int carrier_widget_list_size = carrier_widget_list.count();
    for (int i = 0; i < carrier_widget_list_size; i++)
    {
        carrier_widget_list[0]->~QWidget();
        carrier_widget_list.removeAt(0);
    }
    for (int i = 0; i < carrier_page_number; i++)
    {
        carrier_widget_list << new QWidget(this->Basic_Carrier);
    }
    if (carrier_widget_list.count() == 0)
    {
        carrier_widget_list << new QWidget(this->Basic_Carrier);
    }
    control_Dock->load(settings);
    Update_Basic_Desktop();
    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->load(settings);
    }
}
File_Widget_CreateData::File_Widget_CreateData(QString filePath, int x, int y, int w, int h, bool showCloseBtn)
{
    this->filePath = filePath;
    this->x = x;
    this->y = y;
    this->w = w;
    this->h = h;
    this->showCloseBtn = showCloseBtn;
}
