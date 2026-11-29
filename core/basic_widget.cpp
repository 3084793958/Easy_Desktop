#include "basic_widget.h"
#include "core/select/select_sender.h"
#include "core/select/select_container.h"
#include "core/select/select_carrier_registry.h"
#include "core/dialog/basic_widget_appearance_dialog.h"
#include "core/dialog/two_int_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include <QMessageBox>
#include <QMouseEvent>
#include <QColorDialog>
#include <QApplication>
#include <QToolTip>

#include "core/carrier_geometry/carrier_geometry_host.h"
#include "core/select/select_carrier_registry.h"
#include <algorithm>
#include <QTimer>

Basic_Widget::Basic_Widget(QWidget *parent)
    :QWidget(parent)
{
    setParent(parent);
    basic_control->addAction(move_to_page_action);
    basic_control->addAction(appearance_action);

    // close_button_pos_menu / select_button_pos_menu 以及它们的子 QAction 仍被保留,
    // 以兼容 basic_action_func 与外部引用, 但不再直接挂到 basic_control 菜单。
    close_button_pos_top_left->setCheckable(true);
    close_button_pos_top_left->setChecked(false);
    close_button_pos_menu->addAction(close_button_pos_top_left);
    close_button_pos_top_right->setCheckable(true);
    close_button_pos_top_right->setChecked(true);
    close_button_pos_menu->addAction(close_button_pos_top_right);
    close_button_pos_bottom_left->setCheckable(true);
    close_button_pos_bottom_left->setChecked(false);
    close_button_pos_menu->addAction(close_button_pos_bottom_left);
    close_button_pos_bottom_right->setCheckable(true);
    close_button_pos_bottom_right->setChecked(false);
    close_button_pos_menu->addAction(close_button_pos_bottom_right);

    show_select_button->setCheckable(true);
    show_select_button->setChecked(true);
    select_button_pos_top_left->setCheckable(true);
    select_button_pos_top_left->setChecked(true);
    select_button_pos_menu->addAction(select_button_pos_top_left);
    select_button_pos_top_right->setCheckable(true);
    select_button_pos_top_right->setChecked(false);
    select_button_pos_menu->addAction(select_button_pos_top_right);
    select_button_pos_bottom_left->setCheckable(true);
    select_button_pos_bottom_left->setChecked(false);
    select_button_pos_menu->addAction(select_button_pos_bottom_left);
    select_button_pos_bottom_right->setCheckable(true);
    select_button_pos_bottom_right->setChecked(false);
    select_button_pos_menu->addAction(select_button_pos_bottom_right);

    basic_control->addAction(set_pos_action);
    basic_control->addAction(set_size_action);
    basic_control->addAction(close_action);
    show_close_button->setCheckable(true);
    show_close_button->setChecked(true);
    close_button->resize(24, 24);
    close_button->setFocusPolicy(Qt::NoFocus);
    close_button->setStyleSheet("QPushButton{border-radius:12px 12px;background:rgba(255,255,255,150)}"
                                "QPushButton:hover{border-radius:12px 12px;background:rgba(255,255,255,200)}"
                                "QPushButton:pressed{border-radius:12px 12px;background:rgba(255,255,255,150)}");
    select_button->resize(24, 24);
    select_button->setFocusPolicy(Qt::NoFocus);
    select_button->setIcon(QIcon(":/base/select_blue.svg"));
    select_button->setIconSize(QSize(24, 24));
    select_button->setStyleSheet("QPushButton{border-radius:12px 12px;background:rgba(255,255,255,0)}"
                                 "QPushButton:hover{border-radius:12px 12px;background:rgba(255,255,255,0)}"
                                 "QPushButton:pressed{border-radius:12px 12px;background:rgba(255,255,255,0)}");
    select_button->hide();
    select_button->raise();

    background->setObjectName("background");

    Update_Background();
    connect(close_button, &QPushButton::released, this, [=]
    {
        if (select_tags)
        {
            QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("确认信息"), tr("是否批量关闭窗口"));
            bool ok = name_ans == QMessageBox::Yes;
            Select_Sender::instance()->Send_Sig(this, Signal::Close, QVariant::fromValue(ok));
        }
        before_delete();
        hide();
        emit close_signals();
        if (auto_close)
        {
            this->deleteLater();
        }
    });
    setMouseTracking(true);
    background->setMouseTracking(true);
    resize(200, 100);
}
Basic_Widget::~Basic_Widget()
{
    if (m_geometry_host != nullptr)
    {
        m_geometry_host->unregister_widget(this);
        m_geometry_host = nullptr;
    }
    Select_Sender::instance()->Unregister_Selected(this);
    disconnect();
}
void Basic_Widget::set_on_press(bool pressed)
{
    if (on_press == pressed)
    {
        return;
    }
    on_press = pressed;
    emit pressed_changed(on_press);
}
void Basic_Widget::Update_Background()
{
    background->setStyleSheet(QString("QWidget#background{border-radius: %1px %1px;background:rgba(%2,%3,%4,%5);}").arg(background_radius).arg(background_color.red()).arg(background_color.green()).arg(background_color.blue()).arg(background_color.alpha()));
    background_changed();
}
bool Basic_Widget::set_select(bool select)
{
    if (!show_select_button->isChecked())
    {
        return false;
    }
    select_tags = select;
    select_button->setVisible(select_tags);
    select_button->raise();
    return true;
}
bool Basic_Widget::is_select()
{
    return select_tags;
}
bool Basic_Widget::is_pressed() const
{
    return on_press;
}
void Basic_Widget::clear_pressed_state()
{
    set_on_press(false);
}
QWidget *Basic_Widget::get_self()
{
    return background;
}
void Basic_Widget::before_delete()
{}
void Basic_Widget::resize(int w, int h)
{
    background->move(5, 10);
    background->resize(w, h);
    update_close_button_pos();
    select_button->raise();
    QWidget::resize(w + 15, h + 15);
    emit size_changed(background->size());
}
void Basic_Widget::resize(QSize size)
{
    Basic_Widget::resize(size.width(), size.height());
}
void Basic_Widget::setParent(QWidget *parent)
{
    QWidget::setParent(parent);
}
void Basic_Widget::setGeometry(QRect rect)
{
    background->resize(rect.width() - 15, rect.height() - 15);
    update_close_button_pos();
    QWidget::setGeometry(rect);
    emit size_changed(background->size());
}
void Basic_Widget::reattach_to_container()
{
    if (parentWidget() != nullptr)
    {
        return;
    }
    if (is_attachment)
    {
        if (current_carrier >= 0)
        {
            Container *c = Carrier_Registry::instance()->Get(current_carrier);
            if (c != nullptr)
            {
                QWidget *target_page = c->container_widget();
                if (target_page != nullptr && target_page != this)
                {
                    this->setParent(target_page);
                    c->rebind_widget_context(this);
                    return;
                }
            }
        }
        if (basic_list != nullptr && now_page != nullptr)
        {
            int p = *now_page;
            if (p >= 0 && p < basic_list->count())
            {
                QWidget *target_page = basic_list->at(p);
                if (target_page != nullptr && target_page != this)
                {
                    this->setParent(target_page);
                    return;
                }
            }
        }
    }
}
bool Basic_Widget::event(QEvent *event)
{
    if (event->type() == QEvent::ParentAboutToChange)
    {
        if (m_parent_destroyed_conn)
        {
            disconnect(m_parent_destroyed_conn);
            m_parent_destroyed_conn = QMetaObject::Connection();
        }
    }
    else if (event->type() == QEvent::ParentChange)
    {
        if (is_attachment)
        {
            if (m_parent_destroyed_conn)
            {
                disconnect(m_parent_destroyed_conn);
                m_parent_destroyed_conn = QMetaObject::Connection();
            }
            if (parent() != nullptr)
            {
                m_parent_destroyed_conn = connect(parent(), &QObject::destroyed, this, [this]()
                {
                    this->setParent(nullptr);
                    this->hide();
                });
            }
        }
    }
    return QWidget::event(event);
}
void Basic_Widget::mousePressEvent(QMouseEvent *event)
{
    clear_drag_tip();
    raise();
    close_button->raise();
    if (close_button->isVisible() && close_button->geometry().contains(event->pos()))
    {
        set_on_press(false);
        press_resize = false;
        shift_dragging = false;
        return;
    }
    if (event->button() == Qt::LeftButton)
    {
        if (background->geometry().contains(event->pos()))
        {
            press_point = event->pos();
            set_on_press(true);
            shift_dragging = (QApplication::keyboardModifiers() & Qt::ShiftModifier) != 0;
            if (select_tags)
            {
                Select_Sender::instance()->Send_Sig(this, Signal::MousePress, QVariant::fromValue(event));
            }
        }
        else
        {
            set_on_press(false);
            shift_dragging = false;
            if (press_towards == Towards::No)
            {
                press_resize = false;
            }
            else
            {
                resize_point = event->pos();
                press_resize = true;
            }
        }
    }
}
void Basic_Widget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        set_on_press(false);
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::MouseRelease, QVariant::fromValue(event));
        }
        press_resize = false;
        setCursor(Qt::CursorShape::ArrowCursor);
        if (shift_dragging)
        {
            shift_dragging = false;
            resolve_shift_drop(event->globalPos());
        }
        clear_drag_tip();
    }
}
void Basic_Widget::mouseMoveEvent(QMouseEvent *event)
{
    if (on_press && !(QApplication::mouseButtons() & Qt::LeftButton))
    {
        set_on_press(false);
        shift_dragging = false;
    }
    if (on_press)
    {
        if (QApplication::keyboardModifiers() & Qt::ShiftModifier)
        {
            shift_dragging = true;
        }
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::MouseMove, QVariant::fromValue(event));
        }
        move(this->pos() + event->pos() - press_point);

        if (shift_dragging)
        {
            clear_drag_tip();
            Container *target = find_target_carrier(this, event->globalPos());

            // 命中载体若是被拖动项之一, 视为无目标
            bool target_is_dragged = false;
            if (target)
            {
                Basic_Widget *tw = dynamic_cast<Basic_Widget *>(target);
                if (tw)
                {
                    QList<Basic_Widget *> selected = Select_Sender::instance()->Get_Selected_List();
                    if (tw == this || selected.contains(tw))
                    {
                        target_is_dragged = true;
                    }
                }
            }

            if (target && !target_is_dragged && target->container_id() != current_carrier)
            {
                setCursor(Qt::CursorShape::DragMoveCursor);
            }
            else if ((!target || target_is_dragged) && in_carrier)
            {
                setCursor(Qt::CursorShape::PointingHandCursor);
            }
            else
            {
                setCursor(Qt::CursorShape::SizeAllCursor);
            }
        }
        else
        {
            setCursor(Qt::CursorShape::SizeAllCursor);
            update_drag_tip(event->globalPos());
        }
    }
    else
    {
        // resize 相关逻辑保持原样
        if (press_resize)
        {
            QRect new_rect = this->geometry();
            int w_line_1 = this->y() + background->y();
            int w_line_2 = this->y() + background->y() + background->height();
            int h_line_1 = this->x() + background->x();
            int h_line_2 = this->x() + background->x() + background->width();
            int m_x = this->x() + event->x();
            int m_y = this->y() + event->y();
            int delta_x = 0;
            int delta_y = 0;
            switch (press_towards)
            {
            case Towards::No:
            {
                break;
            }
            case Towards::Top:
            {
                delta_y = w_line_1 - m_y;
                new_rect.setY(new_rect.y() - delta_y);
                break;
            }
            case Towards::Bottom:
            {
                delta_y = m_y - w_line_2;
                new_rect.setHeight(new_rect.height() + delta_y);
                break;
            }
            case Towards::Left:
            {
                delta_x = h_line_1 - m_x;
                new_rect.setX(new_rect.x() - delta_x);
                break;
            }
            case Towards::Right:
            {
                delta_x = m_x - h_line_2;
                new_rect.setWidth(new_rect.width() + delta_x);
                break;
            }
            case Towards::Top_Left:
            {
                delta_y = w_line_1 - m_y;
                new_rect.setY(new_rect.y() - delta_y);
                delta_x = h_line_1 - m_x;
                new_rect.setX(new_rect.x() - delta_x);
                break;
            }
            case Towards::Top_Right:
            {
                delta_y = w_line_1 - m_y;
                new_rect.setY(new_rect.y() - delta_y);
                delta_x = m_x - h_line_2;
                new_rect.setWidth(new_rect.width() + delta_x);
                break;
            }
            case Towards::Bottom_Left:
            {
                delta_y = m_y - w_line_2;
                new_rect.setHeight(new_rect.height() + delta_y);
                delta_x = h_line_1 - m_x;
                new_rect.setX(new_rect.x() - delta_x);
                break;
            }
            case Towards::Bottom_Right:
            {
                delta_y = m_y - w_line_2;
                new_rect.setHeight(new_rect.height() + delta_y);
                delta_x = m_x - h_line_2;
                new_rect.setWidth(new_rect.width() + delta_x);
                break;
            }
            }
            if (new_rect.width() <= 50 && delta_x < 0)
            {
                new_rect.setX(this->geometry().x());
                new_rect.setWidth(50);
            }
            if (new_rect.height() <= 50 && delta_y < 0)
            {
                new_rect.setY(this->geometry().y());
                new_rect.setHeight(50);
            }
            QRect old_geometry = this->geometry();
            this->setGeometry(new_rect);
            if (select_tags)
            {
                QVariantList list;
                list.append(old_geometry);
                list.append(new_rect);
                Select_Sender::instance()->Send_Sig(this, Signal::SetSize, list);
            }
        }
        else
        {
            if (close_button->isVisible() && close_button->geometry().contains(event->pos()))
            {
                setCursor(Qt::CursorShape::ArrowCursor);
                return;
            }
            if (background->geometry().contains(event->pos()))
            {
                setCursor(Qt::CursorShape::ArrowCursor);
                return;
            }
            press_towards = get_towards(event->pos(), background->geometry());
            switch (press_towards)
            {
            case Towards::No:
            {
                setCursor(Qt::CursorShape::ArrowCursor);
                break;
            }
            case Towards::Top:
            {
                setCursor(Qt::CursorShape::SizeVerCursor);
                break;
            }
            case Towards::Bottom:
            {
                setCursor(Qt::CursorShape::SizeVerCursor);
                break;
            }
            case Towards::Left:
            {
                setCursor(Qt::CursorShape::SizeHorCursor);
                break;
            }
            case Towards::Right:
            {
                setCursor(Qt::CursorShape::SizeHorCursor);
                break;
            }
            case Towards::Top_Left:
            {
                setCursor(Qt::CursorShape::SizeFDiagCursor);
                break;
            }
            case Towards::Top_Right:
            {
                setCursor(Qt::CursorShape::SizeBDiagCursor);
                break;
            }
            case Towards::Bottom_Left:
            {
                setCursor(Qt::CursorShape::SizeBDiagCursor);
                break;
            }
            case Towards::Bottom_Right:
            {
                setCursor(Qt::CursorShape::SizeFDiagCursor);
                break;
            }
            }
        }
    }
}
void Basic_Widget::background_changed()
{}
void Basic_Widget::dispatch_signal(Signal signal, QVariant data)
{
    switch (signal)
    {
    case Signal::Unknown:
    {
        return;
    }
    case Signal::MousePress:
    {
        sig_mousePressEvent(qvariant_cast<QMouseEvent *>(data));
        break;
    }
    case Signal::MouseRelease:
    {
        sig_mouseReleaseEvent(qvariant_cast<QMouseEvent *>(data));
        break;
    }
    case Signal::MouseMove:
    {
        sig_mouseMoveEvent(qvariant_cast<QMouseEvent *>(data));
        break;
    }
    case Signal::Close:
    {
        bool close_all = data.toBool();
        if (close_all)
        {
            before_delete();

            // 从可载体自己维护的列表里移除
            Container *carrier = Carrier_Registry::instance()->Get(current_carrier);
            if (carrier != nullptr)
            {
                carrier->remove_selected(this);   // 内部会清可载体列表 + 全局列表
            }
            else
            {
                // 兜底: 没有 carrier 时至少清全局列表
                Select_Sender::instance()->Unregister_Selected(this);
            }

            sig_closeEvent();
        }
        break;
    }
    case Signal::MoveToPage:
    {
        int v = data.toInt();
        sig_moveToPage(v);
        break;
    }
    case Signal::SetRadius:
    {
        int v = data.toInt();
        sig_setRadius(v);
        break;
    }
    case Signal::SetBackgroundColor:
    {
        sig_setBackgroundColor(qvariant_cast<QList<QColor>>(data));
        break;
    }
    case Signal::SetShowCloseButton:
    {
        bool v = data.toBool();
        sig_setShowCloseButton(v);
        break;
    }
    case Signal::SetCloseButtonPos:
    {
        Button_Pos v = static_cast<Button_Pos>(data.toInt());
        sig_setCloseButtonPos(v);
        break;
    }
    case Signal::SetAllowSelectButton:
    {
        sig_setAllowSelectButton();
        break;
    }
    case Signal::SetSelectButtonPos:
    {
        Button_Pos v = static_cast<Button_Pos>(data.toInt());
        sig_setSelectButtonPos(v);
        break;
    }
    case Signal::SetPos:
    {
        QPoint v = data.toPoint();
        sig_setPos(v);
        break;
    }
    case Signal::SetSize:
    {
        QVariantList list = data.toList();
        if (list.size() != 2)
        {
            return;
        }
        QRect old_geometry = list.at(0).toRect();
        QRect new_geometry = list.at(1).toRect();
        sig_setSize(old_geometry, new_geometry);
        break;
    }
    case Signal::Run:
    {
        sig_run();
        break;
    }
    case Signal::OpenWay:
    {
        sig_openWay();
        break;
    }
    case Signal::OpenPath:
    {
        sig_openPath();
        break;
    }
    case Signal::ShowInfo:
    {
        sig_showInfo();
        break;
    }
    case Signal::OpenInTerminal:
    {
        sig_openInTerminal();
        break;
    }
    }
}
void Basic_Widget::resolve_shift_drop(QPoint global_pos)
{
    Container *target = find_target_carrier(this, global_pos);

    QList<Basic_Widget *> targets;
    QList<Basic_Widget *> selected = Select_Sender::instance()->Get_Selected_List();
    if (selected.contains(this))
    {
        targets = selected;
    }
    else
    {
        targets.append(this);
    }

    // 命中的载体若是被拖动项之一 (含自己), 视为无目标
    if (target)
    {
        Basic_Widget *tw = dynamic_cast<Basic_Widget *>(target);
        if (tw && targets.contains(tw))
        {
            target = nullptr;
        }
    }

    if (target)
    {
        int target_id = target->container_id();
        for (Basic_Widget *widget : targets)
        {
            if (!widget)
            {
                continue;
            }
            if (widget->current_carrier == target_id)
            {
                continue;
            }
            target->take_in(widget, global_pos);
        }
    }
    else
    {
        for (Basic_Widget *widget : targets)
        {
            if (!widget)
            {
                continue;
            }
            if (!widget->in_carrier)
            {
                continue;
            }
            Container *cur = Carrier_Registry::instance()->Get(widget->current_carrier);
            if (cur)
            {
                cur->take_out(widget);
            }
        }
    }
}
Container *Basic_Widget::find_target_carrier(Basic_Widget *exclude, QPoint global_pos)
{
    Container *target = nullptr;
    int target_area = -1;
    const QList<Container *> carriers = Carrier_Registry::instance()->GetAll();
    for (Container *carrier : carriers)
    {
        if (!carrier)
        {
            continue;
        }
        if (dynamic_cast<Basic_Widget *>(carrier) == exclude)
        {
            continue;
        }
        QWidget *w = carrier->container_widget();
        if (!w || !w->isVisible())
        {
            continue;
        }
        QPoint local = w->mapFromGlobal(global_pos);
        if (!w->rect().contains(local))
        {
            continue;
        }
        int area = w->width() * w->height();
        if (target == nullptr || area < target_area)
        {
            target = carrier;
            target_area = area;
        }
    }
    return target;
}
bool Basic_Widget::ask_batch_apply(const QString &operation_name)
{
    if (!select_tags)
    {
        return false;
    }
    QList<Basic_Widget *> selected = Select_Sender::instance()->Get_Selected_List();
    if (selected.count() <= 1)
    {
        return false;
    }
    QMessageBox::StandardButton ans = QMessageBox::question(
        nullptr,
        tr("批量操作"),
        tr("是否对其它选中的窗口执行 [%1] ?").arg(operation_name));
    return ans == QMessageBox::Yes;
}
bool Basic_Widget::can_take_in_here(Container *target) const
{
    if (target == nullptr)
    {
        return false;
    }
    return target->container_id() != current_carrier;
}
bool Basic_Widget::can_take_out_here() const
{
    return in_carrier;
}
void Basic_Widget::update_drag_tip(const QPoint &global_pos)
{
    Container *target = find_target_carrier(this, global_pos);
    bool can_in = (target != nullptr) && can_take_in_here(target);
    bool can_out = false;
    if (in_carrier && can_take_out_here())
    {
        Container *cur = Carrier_Registry::instance()->Get(current_carrier);
        if (cur != nullptr)
        {
            QWidget *cw = cur->container_widget();
            if (cw != nullptr)
            {
                QPoint local = cw->mapFromGlobal(global_pos);
                can_out = !cw->rect().contains(local);
            }
            else
            {
                can_out = true;
            }
        }
        else
        {
            can_out = true;
        }
    }
    QString tip;
    if (can_in && can_out)
    {
        tip = tr("按下 Shift 可移入/脱离");
    }
    else if (can_in)
    {
        tip = tr("按下 Shift 可移入");
    }
    else if (can_out)
    {
        tip = tr("按下 Shift 可脱离");
    }
    if (tip.isEmpty())
    {
        clear_drag_tip();
        return;
    }
    QToolTip::showText(global_pos, tip, this);
    m_drag_tip_visible = true;
}
void Basic_Widget::clear_drag_tip()
{
    if (!m_drag_tip_visible)
    {
        return;
    }
    QToolTip::hideText();
    m_drag_tip_visible = false;
}
void Basic_Widget::sig_mousePressEvent(QMouseEvent *event)
{
    raise();
    close_button->raise();
    if (close_button->isVisible() && close_button->geometry().contains(event->pos()))
    {
        m_dragging_by_proxy = false;
        press_resize = false;
        return;
    }
    if (event->button() == Qt::LeftButton)
    {
        press_point = event->pos();
        m_dragging_by_proxy = true;
    }
}
void Basic_Widget::sig_mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_dragging_by_proxy = false;
        press_resize = false;
        setCursor(Qt::CursorShape::ArrowCursor);
    }
}
void Basic_Widget::sig_mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging_by_proxy && !(QApplication::mouseButtons() & Qt::LeftButton))
    {
        m_dragging_by_proxy = false;
    }
    if (m_dragging_by_proxy)
    {
        move(this->pos() + event->pos() - press_point);
        setCursor(Qt::CursorShape::SizeAllCursor);
    }
}
void Basic_Widget::sig_closeEvent()
{
    clear_pressed_state();
    hide();
    emit close_signals();
    if (auto_close)
    {
        this->deleteLater();
    }
}
void Basic_Widget::sig_moveToPage(int &page)
{
    moveToDesktop(page);
}
void Basic_Widget::sig_setRadius(int &radius)
{
    background_radius = radius;
    background->setStyleSheet(QString("QWidget#background{border-radius: %1px %1px;background:rgba(%2,%3,%4,%5)}").arg(background_radius).arg(background_color.red()).arg(background_color.green()).arg(background_color.blue()).arg(background_color.alpha()));
}
void Basic_Widget::sig_setBackgroundColor(QList<QColor> colors)
{
    if (colors.isEmpty())
    {
        return;
    }
    background_color = colors[0];
    background->setStyleSheet(QString("QWidget#background{border-radius: %1px %1px;background:rgba(%2,%3,%4,%5)}").arg(background_radius).arg(background_color.red()).arg(background_color.green()).arg(background_color.blue()).arg(background_color.alpha()));
}
void Basic_Widget::sig_setShowCloseButton(bool &show)
{
    show_close_button->setChecked(show);
    close_button->setVisible(show);
}
void Basic_Widget::sig_setCloseButtonPos(Button_Pos &pos)
{
    close_button_pos = pos;
    update_close_button_pos();
}
void Basic_Widget::sig_setAllowSelectButton()
{
    show_select_button->setChecked(false);
    set_select(false);
}
void Basic_Widget::sig_setSelectButtonPos(Button_Pos &pos)
{
    select_button_pos = pos;
    update_close_button_pos();
}
void Basic_Widget::sig_setPos(QPoint &delta_pos)
{
    QWidget::move(delta_pos + this->pos());
}
void Basic_Widget::sig_setSize(QRect &old_geometry, QRect &new_geometry)
{
    if (old_geometry.width() == 0 || old_geometry.height() == 0)
    {
        return;
    }
    double k_width = static_cast<double>(new_geometry.width()) / old_geometry.width();
    double k_height = static_cast<double>(new_geometry.height()) / old_geometry.height();
    QPoint delta_top_left = this->geometry().topLeft() - old_geometry.topLeft();
    QPoint delta_bottom_right = this->geometry().bottomRight() - old_geometry.bottomRight();
    delta_top_left.setX(qRound(delta_top_left.x() * k_width));
    delta_top_left.setY(qRound(delta_top_left.y() * k_height));
    delta_bottom_right.setX(qRound(delta_bottom_right.x() * k_width));
    delta_bottom_right.setY(qRound(delta_bottom_right.y() * k_height));
    setGeometry(QRect(new_geometry.topLeft() + delta_top_left, new_geometry.bottomRight() + delta_bottom_right));
}
void Basic_Widget::sig_run()
{}
void Basic_Widget::sig_openWay()
{}
void Basic_Widget::sig_openPath()
{}
void Basic_Widget::sig_showInfo()
{}
void Basic_Widget::sig_openInTerminal()
{}
Basic_Widget *Basic_Widget::attachment_owner() const
{
    return nullptr;
}
Towards Basic_Widget::get_towards(QPoint point, QRect rect)
{
    Towards result = Towards::No;
    short x_towards = 0;
    short y_towards = 0;
    if (point.x() <= rect.x())
    {
        x_towards = -1;
    }
    else if (point.x() >= rect.x() + rect.width())
    {
        x_towards = 1;
    }
    if (point.y() <= rect.y())
    {
        y_towards = 1;
    }
    else if (point.y() >= rect.y() + rect.height())
    {
        y_towards = -1;
    }
    if (x_towards == 1)
    {
        if (y_towards == 1)
        {
            result = Towards::Top_Right;
        }
        else if (y_towards == 0)
        {
            result = Towards::Right;
        }
        else
        {
            result = Towards::Bottom_Right;
        }
    }
    else if (x_towards == -1)
    {
        if (y_towards == 1)
        {
            result = Towards::Top_Left;
        }
        else if (y_towards == 0)
        {
            result = Towards::Left;
        }
        else
        {
            result = Towards::Bottom_Left;
        }
    }
    else
    {
        if (y_towards == 1)
        {
            result = Towards::Top;
        }
        else if (y_towards == 0)
        {
            result = Towards::No;
        }
        else
        {
            result = Towards::Bottom;
        }
    }
    return result;
}
void Basic_Widget::set_now_page(int *m_now_page)
{
    now_page = m_now_page;
}
void Basic_Widget::set_desktop_number(int *m_desktop_number)
{
    desktop_number = m_desktop_number;
}
void Basic_Widget::set_basic_list(QList<QWidget *> *m_basic_list)
{
    basic_list = m_basic_list;
}
void Basic_Widget::moveToDesktop(int index)
{
    if (index < 0 || index >= *desktop_number)
    {
        return;
    }
    if (index == *now_page)
    {
        return;
    }
    if (basic_list->count() != *desktop_number)
    {
        return;
    }
    this->setParent(basic_list->at(index));
}
void Basic_Widget::basic_context(QMenu *menu)
{
    menu->addMenu(basic_control);
}
void Basic_Widget::open_appearance_dialog()
{
    int radius = background_radius;
    QColor bg = background_color;
    bool show_close = show_close_button->isChecked();
    int close_pos = static_cast<int>(close_button_pos);
    bool show_select = show_select_button->isChecked();
    int select_pos = static_cast<int>(select_button_pos);

    Basic_Widget_Appearance_Dialog::showDialog(
        nullptr,
        radius, bg, show_close, close_pos, show_select, select_pos,
        [this](int r, QColor c, bool sc, int cp, bool ss, int sp)
        {
            background_radius = r;
            background_color = c;
            show_close_button->setChecked(sc);
            close_button->setVisible(sc);
            close_button_pos = static_cast<Button_Pos>(cp);
            show_select_button->setChecked(ss);
            if (!ss)
            {
                select_tags = false;
                select_button->setVisible(false);
            }
            select_button_pos = static_cast<Button_Pos>(sp);
            update_close_button_pos();
            Update_Background();
        },
        nullptr);
}
void Basic_Widget::basic_action_func(QAction *action)
{
    if (action == nullptr)
    {
        return;
    }
    if (action == appearance_action)
    {
        open_appearance_dialog();
    }
    else if (action == move_to_page_action)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取移动到桌数:\n(人类索引,非计算机索引)", "移动到桌数:", staticMetaObject.className()},
                                            {tr("获取数值"), tr("获取移动到桌数:\n(人类索引,非计算机索引)"), tr("移动到桌数:")},
                                            {1, *now_page + 1, 1, *desktop_number},
        [this](int new_index)
        {
            new_index--;
            if (select_tags)
            {
                Select_Sender::instance()->Send_Sig(this, Signal::MoveToPage, QVariant::fromValue(new_index));
            }
            moveToDesktop(new_index);
        },
        nullptr);
    }
    else if (action == set_background_radius)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取圆角大小", "圆角大小:", staticMetaObject.className()},
                                            {tr("获取数值"), tr("获取圆角大小"), tr("圆角大小:")},
                                            {0, background_radius, 1, 2147483647},
        [this](int new_radius)
        {
            background_radius = new_radius;
            background->setStyleSheet(QString("QWidget#background{border-radius: %1px %1px;background:rgba(%2,%3,%4,%5)}").arg(background_radius).arg(background_color.red()).arg(background_color.green()).arg(background_color.blue()).arg(background_color.alpha()));
            background_changed();
            if (select_tags)
            {
                Select_Sender::instance()->Send_Sig(this, Signal::SetRadius, QVariant::fromValue(background_radius));
            }
        },
        nullptr);
    }
    else if (action == set_background_color)
    {
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(background_color);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle(tr("获取颜色"));
        if (colorDialog.exec() != QDialog::Accepted)
        {
            return;
        }
        QColor new_color = colorDialog.currentColor();
        background_color = new_color;
        background->setStyleSheet(QString("QWidget#background{border-radius: %1px %1px;background:rgba(%2,%3,%4,%5)}").arg(background_radius).arg(background_color.red()).arg(background_color.green()).arg(background_color.blue()).arg(background_color.alpha()));
        background_changed();
        if (select_tags)
        {
            QList<QColor> colors;
            colors.append(background_color);
            Select_Sender::instance()->Send_Sig(this, Signal::SetBackgroundColor, QVariant::fromValue(colors));
        }
    }
    else if (action == show_close_button)
    {
        bool ok = show_close_button->isChecked();
        close_button->setVisible(ok);
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetShowCloseButton, QVariant::fromValue(ok));
        }
    }
    else if (action == set_pos_action)
    {
        Two_Int_Dialog::showDialog(nullptr, {"获取数值", "获取坐标", "X坐标:", "Y坐标:", staticMetaObject.className()},
                                            {tr("获取数值"), tr("获取坐标"), tr("X坐标:"), tr("Y坐标:")},
                                            {-2147483647, x(), 1, 2147483647}, {-2147483647, y(), 1, 2147483647},
        [this](int new_X, int new_Y)
        {
            QPoint old_pos = this->pos();
            move(new_X, new_Y);
            QPoint delta_pos = this->pos() - old_pos;
            if (select_tags)
            {
                Select_Sender::instance()->Send_Sig(this, Signal::SetPos, QVariant::fromValue(delta_pos));
            }
        },
        nullptr);
    }
    else if (action == set_size_action)
    {
        Two_Int_Dialog::showDialog(nullptr, {"获取数值", "获取大小", "宽度width:", "高度height:", staticMetaObject.className()},
                                            {tr("获取数值"), tr("获取大小"), tr("宽度width:"), tr("高度height:")},
                                            {10, background->width(), 1, 2147483647}, {10, background->height(), 1, 2147483647},
        [this](int new_X, int new_Y)
        {
            QRect old_geometry = this->geometry();
            resize(new_X, new_Y);
            QRect new_geometry = this->geometry();
            if (select_tags)
            {
                QVariantList list;
                list.append(old_geometry);
                list.append(new_geometry);
                Select_Sender::instance()->Send_Sig(this, Signal::SetSize, list);
            }
        },
        nullptr);
    }
    else if (action == close_action)
    {
        if (select_tags)
        {
            QMessageBox::StandardButton name_ans = QMessageBox::question(
                nullptr, tr("确认信息"), tr("是否批量关闭窗口"));
            bool ok = (name_ans == QMessageBox::Yes);

            // 通知其他选中项
            Select_Sender::instance()->Send_Sig(this, Signal::Close, QVariant::fromValue(ok));
        }

        // 自己也从列表里移除
        Container *carrier = Carrier_Registry::instance()->Get(current_carrier);
        if (carrier != nullptr)
        {
            carrier->remove_selected(this);
        }
        else
        {
            Select_Sender::instance()->Unregister_Selected(this);
        }

        before_delete();
        hide();
        emit close_signals();
        if (auto_close)
        {
            this->deleteLater();
        }
    }
    else if (action == close_button_pos_top_left)
    {
        close_button_pos = Button_Pos::Top_Left;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetCloseButtonPos, QVariant::fromValue(static_cast<int>(close_button_pos)));
        }
    }
    else if (action == close_button_pos_top_right)
    {
        close_button_pos = Button_Pos::Top_Right;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetCloseButtonPos, QVariant::fromValue(static_cast<int>(close_button_pos)));
        }
    }
    else if (action == close_button_pos_bottom_left)
    {
        close_button_pos = Button_Pos::Bottom_Left;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetCloseButtonPos, QVariant::fromValue(static_cast<int>(close_button_pos)));
        }
    }
    else if (action == close_button_pos_bottom_right)
    {
        close_button_pos = Button_Pos::Bottom_Right;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetCloseButtonPos, QVariant::fromValue(static_cast<int>(close_button_pos)));
        }
    }
    else if (action == show_select_button)
    {
        if (!show_select_button->isChecked())
        {
            select_tags = false;
            select_button->setVisible(false);
            select_button->raise();
        }
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetAllowSelectButton, QVariant());
        }
    }
    else if (action == select_button_pos_top_left)
    {
        select_button_pos = Button_Pos::Top_Left;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetSelectButtonPos, QVariant::fromValue(static_cast<int>(select_button_pos)));
        }
    }
    else if (action == select_button_pos_top_right)
    {
        select_button_pos = Button_Pos::Top_Right;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetSelectButtonPos, QVariant::fromValue(static_cast<int>(select_button_pos)));
        }
    }
    else if (action == select_button_pos_bottom_left)
    {
        select_button_pos = Button_Pos::Bottom_Left;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetSelectButtonPos, QVariant::fromValue(static_cast<int>(select_button_pos)));
        }
    }
    else if (action == select_button_pos_bottom_right)
    {
        select_button_pos = Button_Pos::Bottom_Right;
        update_close_button_pos();
        if (select_tags)
        {
            Select_Sender::instance()->Send_Sig(this, Signal::SetSelectButtonPos, QVariant::fromValue(static_cast<int>(select_button_pos)));
        }
    }
}
void Basic_Widget::save(QSettings *settings)
{
    Basic_Widget::save(settings, "");
}
void Basic_Widget::load(QSettings *settings)
{
    Basic_Widget::load(settings, "");
}
void Basic_Widget::save(QSettings *settings, QString Token)
{
    settings->setValue(Token + "pos", this->pos());
    settings->setValue(Token + "size", this->get_self()->size());
    if (show_close_button->isChecked() != true) settings->setValue(Token + "show_close", show_close_button->isChecked());
    if (background_color.rgba() != QColor(0, 0, 0, 50).rgba()) settings->setValue(Token + "background_color", background_color.rgba());
    if (background_radius != 10) settings->setValue(Token + "background_radius", background_radius);
    int res = -1;
    if (basic_list != nullptr)
    {
        for (int i = 0; i < basic_list->count(); ++i)
        {
            if (this->parentWidget() != nullptr && this->parentWidget() == basic_list->at(i))
            {
                res = i;
                break;
            }
        }
    }
    settings->setValue(Token + "in_page", res);
    if (static_cast<int>(close_button_pos) != 1) settings->setValue(Token + "close_button_pos", static_cast<int>(close_button_pos));
    if (show_select_button->isChecked() != true) settings->setValue(Token + "show_select", show_select_button->isChecked());
    if (static_cast<int>(select_button_pos) != 0) settings->setValue(Token + "select_button_pos", static_cast<int>(select_button_pos));
    if (in_carrier != false) settings->setValue(Token + "in_carrier", in_carrier);
    if (current_carrier != -1) settings->setValue(Token + "current_carrier", current_carrier);
    
    if (in_carrier && current_carrier >= 0)
    {
        Container *c = Carrier_Registry::instance()->Get(current_carrier);
        if (c)
        {
            int c_page = c->widget_page(this);
            if (c_page >= 0)
            {
                settings->setValue(Token + "carrier_page", c_page);
            }
        }
    }

    if (m_z_index != 0) settings->setValue(Token + "z_index", m_z_index);
}
void Basic_Widget::load(QSettings *settings, QString Token)
{
    // 先读位置/尺寸并 resize（会触发 size_changed，但 parent 相关逻辑稍后再处理）
    QPoint saved_pos = settings->value(Token + "pos", pos()).toPoint();
    this->resize(settings->value(Token + "size", size()).toSize());
    bool show_close_button_bool = settings->value(Token + "show_close", true).toBool();
    show_close_button->setChecked(show_close_button_bool);
    close_button->setVisible(show_close_button_bool);
    background_color = QColor::fromRgba(settings->value(Token + "background_color", QColor(0, 0, 0, 50).rgba()).toUInt());
    background_radius = settings->value(Token + "background_radius", 10).toInt();
    background->setStyleSheet(QString("QWidget#background{border-radius: %1px %1px;background:rgba(%2,%3,%4,%5)}").arg(background_radius).arg(background_color.red()).arg(background_color.green()).arg(background_color.blue()).arg(background_color.alpha()));
    background_changed();
    int save_res = -1;
    if (basic_list != nullptr)
    {
        for (int i = 0; i < basic_list->count(); ++i)
        {
            if (this->parentWidget() != nullptr && this->parentWidget() == basic_list->at(i))
            {
                save_res = i;
                break;
            }
        }
    }
    // 先读载体相关状态，再决定是否 setParent 回桌面页：
    // 若控件本就在某个载体里 (in_carrier=true)，不在这里强行塞回桌面页，
    // 交给 Desktop_Main::load 阶段的 restore_carrier 统一处理，避免 parent 被两次切换导致位置错乱。
    in_carrier = settings->value(Token + "in_carrier", false).toBool();
    current_carrier = settings->value(Token + "current_carrier", -1).toInt();
    saved_carrier_page = settings->value(Token + "carrier_page", -1).toInt();
    int res = settings->value(Token + "in_page", save_res).toInt();
    if (!in_carrier && res >= 0 && basic_list != nullptr)
    {
        if (res >= basic_list->count())
        {
            res = basic_list->count() - 1;
        }
        this->setParent(basic_list->at(res));
    }
    // parent 确定之后再 move，保证坐标参照系正确
    this->move(saved_pos);
    close_button_pos = static_cast<Button_Pos>(settings->value(Token + "close_button_pos", 1).toInt());
    bool show_select_button_bool = settings->value(Token + "show_select", true).toBool();
    show_select_button->setChecked(show_select_button_bool);
    select_button_pos = static_cast<Button_Pos>(settings->value(Token + "select_button_pos", 0).toInt());
    update_close_button_pos();

    on_press = false;
    m_dragging_by_proxy = false;

    m_z_index = settings->value(Token + "z_index", 0).toInt();
    QTimer::singleShot(0, this, [this]()
    {
        update_z_order();
    });
}
void Basic_Widget::update_close_button_pos()
{
    QSize size = background->size();
    switch (close_button_pos)
    {
    case Button_Pos::Top_Left:
    {
        close_button_pos_top_left->setChecked(true);
        close_button_pos_top_right->setChecked(false);
        close_button_pos_bottom_left->setChecked(false);
        close_button_pos_bottom_right->setChecked(false);
        close_button->move(0, 0);
        break;
    }
    case Button_Pos::Top_Right:
    {
        close_button_pos_top_left->setChecked(false);
        close_button_pos_top_right->setChecked(true);
        close_button_pos_bottom_left->setChecked(false);
        close_button_pos_bottom_right->setChecked(false);
        close_button->move(size.width() - 9, 0);
        break;
    }
    case Button_Pos::Bottom_Left:
    {
        close_button_pos_top_left->setChecked(false);
        close_button_pos_top_right->setChecked(false);
        close_button_pos_bottom_left->setChecked(true);
        close_button_pos_bottom_right->setChecked(false);
        close_button->move(0, size.height() - 9);
        break;
    }
    case Button_Pos::Bottom_Right:
    {
        close_button_pos_top_left->setChecked(false);
        close_button_pos_top_right->setChecked(false);
        close_button_pos_bottom_left->setChecked(false);
        close_button_pos_bottom_right->setChecked(true);
        close_button->move(size.width() - 9, size.height() - 9);
        break;
    }
    }
    close_button->raise();

    switch (select_button_pos)
    {
    case Button_Pos::Top_Left:
    {
        select_button_pos_top_left->setChecked(true);
        select_button_pos_top_right->setChecked(false);
        select_button_pos_bottom_left->setChecked(false);
        select_button_pos_bottom_right->setChecked(false);
        select_button->move(0, 0);
        break;
    }
    case Button_Pos::Top_Right:
    {
        select_button_pos_top_left->setChecked(false);
        select_button_pos_top_right->setChecked(true);
        select_button_pos_bottom_left->setChecked(false);
        select_button_pos_bottom_right->setChecked(false);
        select_button->move(size.width() - 9, 0);
        break;
    }
    case Button_Pos::Bottom_Left:
    {
        select_button_pos_top_left->setChecked(false);
        select_button_pos_top_right->setChecked(false);
        select_button_pos_bottom_left->setChecked(true);
        select_button_pos_bottom_right->setChecked(false);
        select_button->move(0, size.height() - 9);
        break;
    }
    case Button_Pos::Bottom_Right:
    {
        select_button_pos_top_left->setChecked(false);
        select_button_pos_top_right->setChecked(false);
        select_button_pos_bottom_left->setChecked(false);
        select_button_pos_bottom_right->setChecked(true);
        select_button->move(size.width() - 9, size.height() - 9);
        break;
    }
    }
    select_button->raise();
}
void Basic_Widget::set_geometry_host(Carrier_Geometry_Host *host)
{
    m_geometry_host = host;
}
Carrier_Geometry_Host *Basic_Widget::geometry_host() const
{
    return m_geometry_host;
}
int Basic_Widget::get_z_index() const
{
    return m_z_index;
}
void Basic_Widget::set_z_index(int z)
{
    if (m_z_index == z)
    {
        return;
    }
    int old_z = m_z_index;
    m_z_index = z;
    update_z_order();
    emit z_index_changed(old_z, m_z_index);
}
void Basic_Widget::update_z_order()
{
    QWidget *p = parentWidget();
    if (p == nullptr)
    {
        return;
    }
    QList<Basic_Widget *> siblings;
    const QList<QObject *> children = p->children();
    for (QObject *obj : children)
    {
        Basic_Widget *bw = qobject_cast<Basic_Widget *>(obj);
        if (bw == nullptr)
        {
            continue;
        }
        siblings.append(bw);
    }
    std::stable_sort(siblings.begin(), siblings.end(),
        [](Basic_Widget *a, Basic_Widget *b)
        {
            return a->get_z_index() < b->get_z_index();
        });
    for (Basic_Widget *bw : siblings)
    {
        bw->raise();
    }
}
