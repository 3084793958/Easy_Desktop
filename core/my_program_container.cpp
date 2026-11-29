#include "my_program_container.h"
#include <QWheelEvent>
#include <QMessageBox>
#include "core/dialog/two_int_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/region_dialog.h"
#include "core/dialog/region_editor.h"

#include "core/tools/my_x11_libs.h"

#include "core/globalmenu/raw_globalmenu_manager.h"
#include "core/globalmenu/globalmenu_manager.h"
#include "core/libraryload/compile_header/x11_internal_types.h"

My_Program_Container::My_Program_Container(QWidget *parent)
    :Basic_Widget(parent)
{
    close_button->raise();
    menu->addAction(set_program);
    menu->addAction(break_program);
    menu->addAction(focus_action);
    menu->addAction(set_distance_action);
    menu->addAction(set_delta_action);
    menu->addAction(set_target_radius_action);
    menu->addAction(set_mask_action);
    menu->addAction(set_mask_numeric_action);
    menu->addAction(clear_mask_action);
    menu->addSeparator();
    menu->addAction(toggle_menu_action);
    menu->addAction(set_menu_edge_action);
    menu->addAction(set_menu_appearance_action);
    Basic_Widget::basic_context(menu);
    Container_Widget->setStyleSheet("background:rgba(0,0,0,0)");
    Container_Widget->setMouseTracking(true);

    // 附加到 Container_Widget:菜单栏将作为 My_Program_Container 的子控件,
    // 位置根据 Container_Widget 的几何动态计算(在上/下/左/右外侧)
#ifdef USE_PLATFORM_X11
    globalMenuManager = new GlobalMenu_Manager(Container_Widget, this, this);
#endif

    connect(this, &Basic_Widget::size_changed, this, [=] (QSize size)
    {
        Container_Widget->move(distance_width + delta_x, distance_height + delta_y);
        Container_Widget->resize(size - QSize(2 * distance_width, 2 * distance_height));
        if (globalMenuManager != nullptr)
        {
            globalMenuManager->updatePosition();
        }
        if (targetWindow == 0)
        {
            return;
        }
        if (targetWidget)
        {
            targetWidget->resize(Container_Widget->size());
            apply_shape();
        }
        My_X11_Libs::focus_and_change_Window(targetWindow);
    });
    resize(800, 600);
    show();
}
void My_Program_Container::focusInEvent(QFocusEvent *event)
{
    Basic_Widget::focusInEvent(event);
    //My_X11_Libs::focus_and_change_Window(targetWindow);
}
void My_Program_Container::mousePressEvent(QMouseEvent *event)
{
    Basic_Widget::mousePressEvent(event);
    //My_X11_Libs::focus_and_change_Window(targetWindow);
}
void My_Program_Container::mouseReleaseEvent(QMouseEvent *event)
{
    Basic_Widget::mouseReleaseEvent(event);
    //My_X11_Libs::focus_and_change_Window(targetWindow);
}
void My_Program_Container::wheelEvent(QWheelEvent *event)
{
    if (targetWindow != 0)
    {
        event->accept();
        return;
    }
}
void My_Program_Container::contextMenuEvent(QContextMenuEvent *event)
{
    if (!My_X11_Libs::isAvailable())
    {
        set_program->setEnabled(false);
        break_program->setEnabled(false);
        focus_action->setEnabled(false);
        set_distance_action->setEnabled(false);
        set_delta_action->setEnabled(false);
        set_target_radius_action->setEnabled(false);
        set_mask_action->setEnabled(false);
        set_mask_numeric_action->setEnabled(false);
        clear_mask_action->setEnabled(false);
        toggle_menu_action->setEnabled(false);
        set_menu_edge_action->setEnabled(false);
        set_menu_appearance_action->setEnabled(false);
    }
    else
    {
    set_program->setEnabled(targetWindow == 0);
    break_program->setEnabled(targetWindow != 0);
    focus_action->setEnabled(targetWindow != 0);
    set_mask_action->setEnabled(targetWindow != 0);
    set_mask_numeric_action->setEnabled(targetWindow != 0);
    clear_mask_action->setEnabled(targetWindow != 0 && !maskRects.isEmpty());
    toggle_menu_action->setEnabled(targetWindow != 0);
    set_menu_edge_action->setEnabled(targetWindow != 0);
    set_menu_appearance_action->setEnabled(targetWindow != 0);
    if (globalMenuManager != nullptr)
    {
        toggle_menu_action->setText(globalMenuManager->isVisible() ? tr("隐藏菜单栏") : tr("显示菜单栏"));
    }
    }
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == set_program)
    {
        My_X11_Libs::selectWindowFromUser([this](bool success, Window windowId)
        {
            if (!success)
            {
                return;
            }

            pid_t m_pid = My_X11_Libs::get_window_pid(windowId);
            if (m_pid == -1)
            {
                return;
            }
            Window windowPId = static_cast<unsigned long>(m_pid);
            QString windowType = My_X11_Libs::get_window_class(windowId);
            if (windowPId == static_cast<unsigned long>(QCoreApplication::applicationPid()))
            {
                QMessageBox::question(nullptr, tr("无法设置"),tr("(#`Д´)ﾉ不能自食其果!\nPID:") + QString("%1").arg(windowPId));
                return;
            }
            QMessageBox::StandardButton final_ans = QMessageBox::question(nullptr, tr("确认WinId"), tr("选取WinId:") + QString("%1").arg(windowId));
            if (final_ans != QMessageBox::StandardButton::Yes)
            {
                return;
            }
            if (windowType != "_NET_WM_WINDOW_TYPE_NORMAL")
            {
                QMessageBox::StandardButton final_ans = QMessageBox::question(nullptr, tr("确认_NET_WM_WINDOW_TYPE"), tr(">_<|||窗口类型:") + QString("%1").arg(windowType) + tr("\n强行设置可能出错,是否设置"));
                if (final_ans != QMessageBox::StandardButton::Yes)
                {
                    return;
                }
            }
            if (targetWindow != 0 && targetWindow != windowId)
            {
                break_out_con();
            }
            targetWindow = windowId;
            update_container();
        });
    }
    else if (know_what == break_program)
    {
        break_out_con();
    }
    else if (know_what == focus_action)
    {
        My_X11_Libs::focus_and_change_Window(targetWindow);
    }
    else if (know_what == set_distance_action)
    {
        Two_Int_Dialog::showDialog(nullptr, {"获取数值", "设置间距", "宽度间距:", "高度间距:", staticMetaObject.className()}, {tr("获取数值"), tr("设置间距"), tr("宽度间距:"), tr("高度间距:")},
        {0, distance_width, 1, 2147483647}, {0, distance_height, 1, 2147483647}, [this](int new_width, int new_height)
        {
            distance_width = new_width;
            distance_height = new_height;
            emit Basic_Widget::size_changed(this->get_self()->size());
        }, nullptr);
    }
    else if (know_what == set_delta_action)
    {
        Two_Int_Dialog::showDialog(nullptr, {"获取数值", "设置偏移", "X偏移:", "Y偏移:", staticMetaObject.className()}, {tr("获取数值"), tr("设置偏移"), tr("X偏移:"), tr("Y偏移:")},
        {-2147483647, delta_x, 1, 2147483647}, {-2147483647, delta_y, 1, 2147483647}, [this](int new_x, int new_y)
        {
            delta_x = new_x;
            delta_y = new_y;
            emit Basic_Widget::size_changed(this->get_self()->size());
        }, nullptr);
    }
    else if (know_what == set_target_radius_action)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "设置嵌入窗口圆角", "圆角", staticMetaObject.className()}, {"获取数值", "设置嵌入窗口圆角", "圆角"},
        {0, target_radius, 1, 2147483647}, [this](int new_radius)
        {
            target_radius = new_radius;
            if (targetWidget)
            {
                apply_shape();
            }
        }, nullptr);
    }
    else if (know_what == set_mask_action)
    {
        if (targetWindow == 0 || !targetWidget)
        {
            return;
        }
        QSize csize = Container_Widget->size();
        Region_Editor_Dialog dlg(nullptr, csize, maskRects);
        if (dlg.exec() == QDialog::Accepted)
        {
            maskRects = dlg.rects();
            if (targetWidget)
            {
                apply_shape();
            }
            emit Basic_Widget::size_changed(this->get_self()->size());
        }
    }
    else if (know_what == set_mask_numeric_action)
    {
        if (targetWindow == 0 || !targetWidget)
        {
            return;
        }
        QSize csize = Container_Widget->size();
        Region_Dialog::showDialog(nullptr,
            {"数值设置遮罩", "输入遮罩矩形", "X:", "Y:", "宽:", "高:", staticMetaObject.className()},
            {tr("数值设置遮罩"), tr("输入遮罩矩形"), tr("X:"), tr("Y:"), tr("宽:"), tr("高:")},
            {0, 0, 1, csize.width()},
            {0, 0, 1, csize.height()},
            {1, 1, 1, csize.width()},
            {1, 1, 1, csize.height()},
            [this](XRectangle *rects, int count)
            {
                maskRects.clear();
                for (int i = 0; i < count; ++i)
                {
                    maskRects.append(rects[i]);
                }
                delete[] rects;
                if (targetWidget)
                {
                    apply_shape();
                }
                emit Basic_Widget::size_changed(this->get_self()->size());
            }, nullptr);
    }
    else if (know_what == clear_mask_action)
    {
        maskRects.clear();
        if (targetWidget)
        {
            apply_shape();
        }
        emit Basic_Widget::size_changed(this->get_self()->size());
    }
    else if (know_what == toggle_menu_action)
    {
        if (globalMenuManager != nullptr && targetWindow != 0)
        {
            globalMenuManager->setVisible(!globalMenuManager->isVisible());
        }
    }
    else if (know_what == set_menu_edge_action)
    {
        if (globalMenuManager == nullptr || targetWindow == 0)
        {
            return;
        }
        GlobalMenu_Manager::ToolbarEdge cur = globalMenuManager->dockEdge();
        GlobalMenu_Manager::ToolbarEdge next = GlobalMenu_Manager::ToolbarEdge::Top;
        switch (cur)
        {
        case GlobalMenu_Manager::ToolbarEdge::Top:
            next = GlobalMenu_Manager::ToolbarEdge::Bottom;
            break;
        case GlobalMenu_Manager::ToolbarEdge::Bottom:
            next = GlobalMenu_Manager::ToolbarEdge::Left;
            break;
        case GlobalMenu_Manager::ToolbarEdge::Left:
            next = GlobalMenu_Manager::ToolbarEdge::Right;
            break;
        case GlobalMenu_Manager::ToolbarEdge::Right:
            next = GlobalMenu_Manager::ToolbarEdge::Top;
            break;
        }
        globalMenuManager->setDockEdge(next);
    }
    else if (know_what == set_menu_appearance_action)
    {
        if (globalMenuManager != nullptr && targetWindow != 0)
        {
            globalMenuManager->showAppearanceDialog(this);
        }
    }
    else
    {
        basic_action_func(know_what);
    }
}
void My_Program_Container::update_container()
{
    close_button->raise();
    if (targetWindow == 0)
    {
        return;
    }

    // 顺序很重要:先 setTargetWindow,再 addGlobalAppMenu
    if (globalMenuManager != nullptr)
    {
        globalMenuManager->setTargetWindow(targetWindow);
    }
    Raw_GlobalMenu_Manager::instance()->addGlobalAppMenu(targetWindow);

    targetWidget = My_X11_Libs::Merge_Window(targetWindow, this->Container_Widget);
    if (targetWidget)
    {
        targetWidget->setAttribute(Qt::WA_TranslucentBackground, true);
        targetWidget->setAutoFillBackground(false);
        targetWidget->setFocusPolicy(Qt::FocusPolicy::StrongFocus);
        targetWidget->setFocus();
        targetWidget->setMouseTracking(false);
        targetWidget->resize(Container_Widget->size());
        targetWidget->show();
        targetWidget->installEventFilter(this);
        apply_shape();
        emit Basic_Widget::size_changed(this->get_self()->size());
    }
}
void My_Program_Container::apply_shape()
{
    if (targetWindow == 0 || !targetWidget)
    {
        return;
    }
    My_X11_Libs::set_RectangularShape(targetWindow, target_radius, Container_Widget->size());
    if (!maskRects.isEmpty())
    {
        My_X11_Libs::intersect_Region(targetWindow, maskRects.constData(), maskRects.size());
    }
}
void My_Program_Container::break_out_con()
{
    if (targetWindow == 0)
    {
        return;
    }

    if (globalMenuManager != nullptr)
    {
        globalMenuManager->setTargetWindow(0);
    }

    Raw_GlobalMenu_Manager::instance()->removeGlobalAppMenu(targetWindow);

    My_X11_Libs::clear_RectangularShape(targetWindow);
    My_X11_Libs::Break_Window(targetWindow, targetWidget, Container_Widget);
    targetWidget = nullptr;
    maskRects.clear();
    targetWindow = 0;
}
My_Program_Container::~My_Program_Container()
{
    break_out_con();
    if (my_program_container_list)
    {
        my_program_container_list->removeOne(this);
    }
}
void My_Program_Container::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    if (distance_width != 20) settings->setValue("distance_width", distance_width);
    if (distance_height != 20) settings->setValue("distance_height", distance_height);//这里因为历史兼容问题,不能更改,等到非兼容版本再说吧
    if (delta_x != 0) settings->setValue("delta_x", delta_x);
    if (delta_y != 0) settings->setValue("delta_y", delta_y);
    if (target_radius != 20) settings->setValue("target_radius", target_radius);
    if (globalMenuManager != nullptr)
    {
        globalMenuManager->H_save(settings, "global_menu_");
    }
}
void My_Program_Container::load(QSettings *settings)
{
    Basic_Widget::load(settings);
    int new_width = settings->value("distance_width", 20).toInt();
    int new_height = settings->value("distance_height", 20).toInt();
    distance_width = new_width;
    distance_height = new_height;
    int new_delta_x = settings->value("delta_x", 0).toInt();
    int new_delta_y = settings->value("delta_y", 0).toInt();
    delta_x = new_delta_x;
    delta_y = new_delta_y;
    target_radius = settings->value("target_radius", 20).toInt();
    if (globalMenuManager != nullptr)
    {
        globalMenuManager->H_load(settings, "global_menu_");
    }
    emit Basic_Widget::size_changed(this->get_self()->size());
}
