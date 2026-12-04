#include "desktop_main.h"
#include "core/select/select_sender.h"
#include "core/select/select_carrier_registry.h"
#include <QMessageBox>
#include <QtConcurrent/QtConcurrent>
#include "core/dialog/drop_files_geometry_dialog.h"
#include <QMouseEvent>
#include "core/dialog/desktop_control_dock_style_dialog.h"

#include "core/tools/my_linux_libs.h"
#include "core/tools/my_x11_libs.h"
#include "core/tools/trans/trans_sender.h"

#include "core/tools/secure_settings/securesettings.h"

#include "core/libraryload/loader_include.hpp"
#include "core/dialog/loader_result_dialog.h"

#include "core/carrier_geometry/carrier_geometry_host.h"
#include "core/carrier_geometry/carrier_geometry_plugin_root.h"
#include "core/storage_container.h"

#include <QFileDialog>
#include <QtGlobal>

Basic_Desktop::Basic_Desktop(QWidget *parent, int m_desktop_width, int m_desktop_height)
    :QWidget(parent)
{
    desktop_width = m_desktop_width;
    desktop_height = m_desktop_height;
    Basic_Desktop::Update_Widget();
}
void Basic_Desktop::Update_Widget()
{
    move(0, 0);
    resize(desktop_width, desktop_height);
    show();
}
void Basic_Desktop::set_Desktop_Size(int d_width, int d_height)
{
    desktop_width = d_width;
    desktop_height = d_height;
}
Dock_Button::Dock_Button(QWidget *parent)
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
        dynamic_cast<Desktop_Control_Dock *>(this->parent())->Changed_Signals();
        dynamic_cast<Desktop_Main *>(this->parent()->parent())->desktop_Move_Update(delta_page);
    });
}
void Dock_Button::set_locking_desktop(bool *m_locking_desktop)
{
    locking_desktop = m_locking_desktop;
}
void Dock_Button::set_Number(int number)
{
    Button_Number = number;
}
void Dock_Button::set_Now_Page(int *m_now_page)
{
    now_page = m_now_page;
}
void Dock_Button::Update_Button()
{
    auto *ptr = dynamic_cast<Desktop_Control_Dock *>(this->parent());
    if (*now_page == Button_Number)
    {
        if (is_towards_up_and_down && *is_towards_up_and_down)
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
void Dock_Button::Update_Color_style()
{
    auto *ptr = dynamic_cast<Desktop_Control_Dock *>(this->parent());
    setStyleSheet(QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5)}"
                          "QPushButton:hover{border-radius:%1px %1px;background:rgba(%6,%7,%8,%9)}"
                          "QPushButton:pressed{border-radius:%1px %1px;background:rgba(%10,%11,%12,%13)}")
                  .arg(ptr->button_broder_radius)
                  .arg(ptr->button_color.red()).arg(ptr->button_color.green()).arg(ptr->button_color.blue()).arg(ptr->button_color.alpha())
                  .arg(ptr->button_hover_color.red()).arg(ptr->button_hover_color.green()).arg(ptr->button_hover_color.blue()).arg(ptr->button_hover_color.alpha())
                  .arg(ptr->button_pressed_color.red()).arg(ptr->button_pressed_color.green()).arg(ptr->button_pressed_color.blue()).arg(ptr->button_pressed_color.alpha())
                  );
}
void Dock_Button::set_towards_ptr(bool *m_is_towards_up_and_down)
{
    is_towards_up_and_down = m_is_towards_up_and_down;
}
Desktop_Control_Dock::Desktop_Control_Dock(QWidget *parent)
    :QWidget(parent)
{
    resize(0, 30);
    background->resize(0, 0);
    background->setStyleSheet("border-radius:10px 10px;background:rgba(0,0,0,75)");
    menu->addAction(to_center);
    menu->addAction(call_update);
    menu->addAction(hide_update);
    control_towards_menu->addAction(towards_up_and_down_action);
    control_towards_menu->addAction(towards_left_and_right_action);
    menu->addMenu(control_towards_menu);
    menu->addAction(set_control_style_action);
    show();
}
void Desktop_Control_Dock::Update_Widget()
{
    int basic_x;
    if (is_towards_up_and_down && *is_towards_up_and_down)
    {
        basic_x = y() + height() / 2;
    }
    else
    {
        basic_x = x() + width() / 2;
    }
    int delta_number = *Desktop_NUmber - Dock_Button_List.count();
    if (delta_number > 0)
    {
        for (int i = 0; i < delta_number; i++)
        {
            Dock_Button *push_button = new Dock_Button(this);
            Dock_Button_List << push_button;
            push_button->set_Now_Page(now_page);
            push_button->set_locking_desktop(locking_desktop);
            push_button->set_towards_ptr(is_towards_up_and_down);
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
            if (is_towards_up_and_down && *is_towards_up_and_down)
            {
                Dock_Button_List[i]->move(button_broder_radius * 2, 25);
            }
            else
            {
                Dock_Button_List[i]->move(25, button_broder_radius * 2);
            }
        }
        else
        {
            if (is_towards_up_and_down && *is_towards_up_and_down)
            {
                Dock_Button_List[i]->move(button_broder_radius * 2, Dock_Button_List[i - 1]->y() + Dock_Button_List[i - 1]->height() + button_space);
            }
            else
            {
                Dock_Button_List[i]->move(Dock_Button_List[i - 1]->x() + Dock_Button_List[i - 1]->width() + button_space, button_broder_radius * 2);
            }
        }
        Dock_Button_List[i]->raise();
    }
    if (Dock_Button_List.count() <= 1)
    {
        hide();
        return;
    }
    if (is_towards_up_and_down && *is_towards_up_and_down)
    {
        resize(button_broder_radius * 6, Dock_Button_List.back()->y() + Dock_Button_List.back()->height() + 25);
    }
    else
    {
        resize(Dock_Button_List.back()->x() + Dock_Button_List.back()->width() + 25, button_broder_radius * 6);
    }
    background->resize(this->size());
    if (is_towards_up_and_down && *is_towards_up_and_down)
    {
        basic_x -= height() / 2;
        move(x(), basic_x);
    }
    else
    {
        basic_x -= width() / 2;
        move(basic_x, y());
    }
    if (*allow_dock_show)
    {
        show();
    }
    else
    {
        hide();
    }
    raise();
}
void Desktop_Control_Dock::Update_Color_style()
{
    background->setStyleSheet(QString("border-radius:%1px %1px;background:rgba(%2,%3,%4,%5)")
                              .arg(bg_broder_radius)
                              .arg(bg_color.red()).arg(bg_color.green()).arg(bg_color.blue()).arg(bg_color.alpha())
                              );
    for (int i = 0; i < Dock_Button_List.count(); ++i)
    {
        Dock_Button_List[i]->Update_Color_style();
    }
}
void Desktop_Control_Dock::Changed_Signals()
{
    for (int i = 0; i < Dock_Button_List.count(); i++)
    {
        Dock_Button_List[i]->Update_Button();
    }
    Update_Widget();
}
void Desktop_Control_Dock::First_Set()
{
    resize(0, 30);
    move(desktop_width / 2, desktop_height - 120);
    Desktop_Control_Dock::Update_Widget();
    Desktop_Control_Dock::Update_Color_style();
}
void Desktop_Control_Dock::set_Desktop_Size(int d_width, int d_height)
{
    desktop_width = d_width;
    desktop_height = d_height;
}
void Desktop_Control_Dock::Set_Desktop_Number(int *number)
{
    Desktop_NUmber = number;
}
void Desktop_Control_Dock::Set_Dock_Show_Bool(bool *m_allow_dock_show)
{
    allow_dock_show = m_allow_dock_show;
}
void Desktop_Control_Dock::Set_Now_page(int *m_now_page)
{
    now_page = m_now_page;
}
void Desktop_Control_Dock::set_locking_desktop(bool *m_locking_desktop)
{
    locking_desktop = m_locking_desktop;
}
void Desktop_Control_Dock::set_towards_ptr(bool *m_is_towards_up_and_down)
{
    is_towards_up_and_down = m_is_towards_up_and_down;
}
void Desktop_Control_Dock::load(QSettings *settings)
{
    settings->beginGroup("Desktop_Control_Dock");

    bg_color = QColor::fromRgba(settings->value("bg_color", QColor(0, 0, 0, 75).rgba()).toUInt());
    button_color = QColor::fromRgba(settings->value("button_color", QColor(255, 255, 255, 150).rgba()).toUInt());
    button_pressed_color = QColor::fromRgba(settings->value("button_pressed_color", QColor(255, 255, 255, 200).rgba()).toUInt());
    button_hover_color = QColor::fromRgba(settings->value("button_hover_color", QColor(255, 255, 255, 150).rgba()).toUInt());

    button_broder_radius = settings->value("button_broder_radius", 5).toInt();
    bg_broder_radius = settings->value("bg_broder_radius", 10).toInt();
    button_length = settings->value("button_length", 50).toInt();
    button_space = settings->value("button_space", 20).toInt();

    settings->endGroup();
    Desktop_Control_Dock::Update_Color_style();
    Desktop_Control_Dock::Update_Widget();
}
void Desktop_Control_Dock::save(QSettings *settings)
{
    settings->beginGroup("Desktop_Control_Dock");

    if (bg_color.rgba() != QColor(0, 0, 0, 75).rgba()) settings->setValue("bg_color", bg_color.rgba());
    if (button_color.rgba() != QColor(255, 255, 255, 150).rgba()) settings->setValue("button_color", button_color.rgba());
    if (button_pressed_color.rgba() != QColor(255, 255, 255, 200).rgba()) settings->setValue("button_pressed_color", button_pressed_color.rgba());
    if (button_hover_color.rgba() != QColor(255, 255, 255, 150).rgba()) settings->setValue("button_hover_color", button_hover_color.rgba());

    if (button_broder_radius != 5) settings->setValue("button_broder_radius", button_broder_radius);
    if (bg_broder_radius != 10) settings->setValue("bg_broder_radius", bg_broder_radius);
    if (button_length != 50) settings->setValue("button_length", button_length);
    if (button_space != 20) settings->setValue("button_space", button_space);

    settings->endGroup();
}
void Desktop_Control_Dock::mousePressEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
    {
        press_point = event->pos();
        on_press = true;
    }
}
void Desktop_Control_Dock::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
    {
        on_press = false;
    }
}
void Desktop_Control_Dock::mouseMoveEvent(QMouseEvent *event)
{
    if (on_press)
    {
        if (basic_pos)
        {
            move(event->globalPos() - *basic_pos - press_point);
        }
        else
        {
            move(event->globalPos() - press_point);
        }
    }
}
void Desktop_Control_Dock::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == to_center)
    {
        hide();
        resize(0, 30);
        move(desktop_width / 2, y());
        Desktop_Control_Dock::Update_Widget();
    }
    else if (know_what == call_update)
    {
        Desktop_Control_Dock::Update_Widget();
        Desktop_Control_Dock::Update_Color_style();
    }
    else if (know_what == hide_update)
    {
        *allow_dock_show = false;
        hide();
    }
    else if (know_what == towards_up_and_down_action)
    {
        if (is_towards_up_and_down)
        {
            *is_towards_up_and_down = true;
        }
        Desktop_Control_Dock::Update_Widget();
        reinterpret_cast<Desktop_Main *>(this->parent())->Update_Basic_Desktop();
    }
    else if (know_what == towards_left_and_right_action)
    {
        if (is_towards_up_and_down)
        {
            *is_towards_up_and_down = false;
        }
        Desktop_Control_Dock::Update_Widget();
        reinterpret_cast<Desktop_Main *>(this->parent())->Update_Basic_Desktop();
    }
    else if (know_what == set_control_style_action)
    {
        Desktop_Control_Dock_Style_Dialog::showDialog(nullptr
                                                      , bg_color
                                                      , button_color
                                                      , button_pressed_color
                                                      , button_hover_color
                                                      , bg_broder_radius
                                                      , button_broder_radius
                                                      , button_length
                                                      , button_space
                                                      , [this](
                                                        QColor m_bg_color
                                                      , QColor m_button_color
                                                      , QColor m_button_pressed_color
                                                      , QColor m_button_hover_color
                                                      , int    m_bg_broder_radius
                                                      , int    m_button_broder_radius
                                                      , int    m_button_length
                                                      , int    m_button_space
                                                      )
        {
            bg_color             = m_bg_color            ;
            button_color         = m_button_color        ;
            button_pressed_color = m_button_pressed_color;
            button_hover_color   = m_button_hover_color  ;
            bg_broder_radius     = m_bg_broder_radius    ;
            button_broder_radius = m_button_broder_radius;
            button_length        = m_button_length       ;
            button_space         = m_button_space        ;

            Desktop_Control_Dock::Update_Color_style();
            Desktop_Control_Dock::Update_Widget();
        }, nullptr);
    }
}
Desktop_Main::Desktop_Main(QWidget *parent)
    :QWidget(parent)
{
    process_widget_p = Moving_Process_Widget(QList<Process_Widget *>(), nullptr);

    background_Add_Action->addAction(my_clock_action);
    background_Add_Action->addAction(text_edit_action);
    background_Add_Action->addAction(plain_text_edit_action);
    background_Add_Action->addAction(my_label_action);
    background_Add_Action->addAction(my_process_action);
    background_Add_Action->addAction(my_file_action);
    background_Add_Action->addAction(file_tree_action);
    background_Add_Action->addAction(file_table_action);
    background_Add_Action->addAction(my_process_Carrier_action);
    background_Add_Action->addAction(my_self_carrier_action);
    background_Add_Action->addAction(storage_container_action);
    background_Add_Action->addAction(my_program_INNER_action);
    background_Add_Action->addAction(plugin_widget_action);

    my_chart_menu->addAction(cpu_chart_action);
    my_chart_menu->addAction(ram_chart_action);
    my_chart_menu->addAction(net_chart_action);
    my_chart_menu->addAction(disk_chart_action);
    my_chart_menu->addAction(pulseaudio_chart_action);
    background_Add_Action->addMenu(my_chart_menu);

    visual_my_chart_menu->addAction(visual_cpu_chart_action);
    visual_my_chart_menu->addAction(visual_ram_chart_action);
    visual_my_chart_menu->addAction(visual_net_chart_action);
    visual_my_chart_menu->addAction(visual_disk_chart_action);
    visual_my_chart_menu->addAction(visual_pulseaudio_chart_action);
    background_Add_Action->addMenu(visual_my_chart_menu);

    menu->addMenu(background_Add_Action);
    desktop_control_action->addAction(lock_desktop);
    desktop_control_action->addAction(unlock_desktop);
    desktop_control_action->addAction(show_dock_action);
    desktop_control_action->addAction(hide_dock_action);
    desktop_control_action->addAction(desktop_control_move_to_center_action);
    desktop_control_action->addAction(Add_new_desktop);
    desktop_control_action->addAction(delete_this_desktop);
    menu->addMenu(desktop_control_action);
    menu->addSeparator();
    play_menu->addAction(background_play_Action);
    play_menu->addAction(background_pause_Action);
    menu->addMenu(play_menu);
    mouse_menu->addAction(mouse_play_Action);
    mouse_menu->addAction(mouse_pause_Action);
    menu->addMenu(mouse_menu);
    Slider_menu->addAction(slider_action);
    menu->addMenu(Slider_menu);
    menu->addSeparator();
    load_menu->addAction(save_Action);
    load_menu->addAction(load_Action);
    load_menu->addAction(load_dynamic_lib_Action);
    menu->addMenu(load_menu);
    load_geometry_plugin_menu->addAction(load_geometry_plugin_action);
    load_geometry_plugin_menu->addAction(unload_geometry_plugin_action);
    load_geometry_plugin_menu->addAction(set_geometry_plugin_action);
    menu->addMenu(load_geometry_plugin_menu);
    menu->addSeparator();
    menu->addAction(background_setting_Action);
    menu->addAction(debugging_setting_Action);
    menu->addAction(Quit_Action);


    Carrier_Registry::instance()->setDesktopPtr(this);

    m_createTimer = new QTimer(this);
    m_createTimer->setInterval(30);
    connect(m_createTimer, &QTimer::timeout, this, &Desktop_Main::createNextBatch);

    this->setAcceptDrops(true);
    move_Timer->setInterval(30);
    connect(move_Timer, &QTimer::timeout, this, &Desktop_Main::Timer_End);
    control_Dock->basic_pos = &basic_pos;
    m_rubberBand->hide();

    geometry_host = new Carrier_Geometry_Host(this, this);
    geometry_plugin_root = new Carrier_Geometry_Plugin_Root(geometry_host, this);
}
Desktop_Main::~Desktop_Main()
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
    if (move_Timer)
    {
        disconnect(move_Timer, &QTimer::timeout, this, nullptr);
        move_Timer->stop();
    }
    if (m_createTimer)
    {
        disconnect(m_createTimer, &QTimer::timeout, this, nullptr);
        m_createTimer->stop();
    }
    disconnect();
}
void Desktop_Main::configure_self_carrier(Self_Carrier *w,
                                          int *config_page,
                                          int *config_number,
                                          QList<QWidget *> *config_list,
                                          Storage_Container *owner)
{
    if (w == nullptr)
    {
        return;
    }
    w->set_now_page(config_page);
    w->set_desktop_number(config_number);
    w->set_basic_list(config_list);
    w->set_external_menu(background_Add_Action);
    w->set_create_widget_func([this](QAction *a, QWidget *p, QPoint pos2,
                                     int *cp, int *cn, QList<QWidget *> *cl,
                                     Basic_Widget **out) -> bool
    {
        return create_widget_by_action(a, p, pos2, cp, cn, cl, out);
    });
    w->set_drop_files_func([this](QWidget *p, const QStringList &fs, QPoint pos,
                                  int *cp, int *cn, QList<QWidget *> *cl, int to_carrier_id)
    {
        create_file_widgets_at(p, fs, pos, cp, cn, cl, to_carrier_id);
    });
    w->m_allow_drop = allow_drop;
    w->m_owner_storage = owner;
}
QWidget *Desktop_Main::get_N_parentWidget(QWidget *ptr, int num)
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
void Desktop_Main::Connection_Update()
{
    connect(desktop_background, &Desktop_Background::send_position, this, [=](int value, QString text)
    {
        slider_action->set_second(value, text);
    });
    connect(desktop_background, &Desktop_Background::set_dialog_using_qint64, this, [=](qint64 pos, qint64 dur)
    {
        slider_action->set_dialog_using_qint64(pos, dur);
    });
    connect(slider_action, &Media_WidgetAction::change_signals_P, this, [=](int value)
    {
        desktop_background->Set_Position(value);
    });
    connect(slider_action, &Media_WidgetAction::change_signals_V, this, [=](int value)
    {
        desktop_background->Set_Volume(value);
    });
    connect(slider_action, &Media_WidgetAction::change_signals_S, this, [=](int value)
    {
        desktop_background->Set_Speed(value);
    });
    connect(slider_action, &Media_WidgetAction::change_signals_Pitch, this, [=](int value)
    {
        desktop_background->Set_Pitch(value);
    });
    connect(slider_action, &Media_WidgetAction::change_signals_P_qint64, this, [=](qint64 value)
    {
        desktop_background->Set_Position_qint64(value);
    });
}
void Desktop_Main::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));

    Basic_Widget *created = nullptr;
    if (create_widget_by_action(know_what,
                                desktop_core_dock_list[now_page],
                                event->globalPos() - basic_pos,
                                &now_page,
                                &Desktop_NUmber,
                                reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list),
                                &created))
    {
        if (created != nullptr && geometry_host != nullptr)
        {
            geometry_host->register_widget(created, now_page);
        }
        return;
    }

    if (know_what == background_setting_Action)
    {
        if (setting_widget)
        {
            setting_widget->activateWindow();
            setting_widget->show();
            setting_widget->Table_Update();
        }
    }
    else if (know_what == debugging_setting_Action)
    {
        if (experimental_settings)
        {
            experimental_settings->activateWindow();
            experimental_settings->show();
        }
    }
    else if (know_what == Quit_Action)
    {
        while (file_widget_list.count() != 0)
        {
            auto *ptr = file_widget_list.last();
            file_widget_list.removeLast();
            ptr->deleteLater();
        }
        while (my_clock_list.count() != 0)
        {
            auto *ptr = my_clock_list.last();
            my_clock_list.removeLast();
            ptr->deleteLater();
        }
        while (my_label_list.count() != 0)
        {
            auto *ptr = my_label_list.last();
            my_label_list.removeLast();
            ptr->deleteLater();
        }
        while (my_lineedit_list.count() != 0)
        {
            auto *ptr = my_lineedit_list.last();
            my_lineedit_list.removeLast();
            ptr->deleteLater();
        }
        while (my_plainlineedit_list.count() != 0)
        {
            auto *ptr = my_plainlineedit_list.last();
            my_plainlineedit_list.removeLast();
            ptr->deleteLater();
        }
        while (my_process_carrier_list.count() != 0)
        {
            auto *ptr = my_process_carrier_list.last();
            my_process_carrier_list.removeLast();
            ptr->deleteLater();
        }
        while (self_carrier_list.count() != 0)
        {
            auto *ptr = self_carrier_list.last();
            self_carrier_list.removeLast();
            ptr->deleteLater();
        }
        while (my_program_container_list.count() != 0)
        {
            auto *ptr = my_program_container_list.last();
            my_program_container_list.removeLast();
            ptr->deleteLater();
        }
        while (process_widget_list.count() != 0)
        {
            auto *ptr = process_widget_list.last();
            process_widget_list.removeLast();
            ptr->deleteLater();
        }

        while (cpu_chart_list.count() != 0)
        {
            auto *ptr = cpu_chart_list.last();
            cpu_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (ram_chart_list.count() != 0)
        {
            auto *ptr = ram_chart_list.last();
            ram_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (net_chart_list.count() != 0)
        {
            auto *ptr = net_chart_list.last();
            net_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (disk_chart_list.count() != 0)
        {
            auto *ptr = disk_chart_list.last();
            disk_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (pulseaudio_chart_list.count() != 0)
        {
            auto *ptr = pulseaudio_chart_list.last();
            pulseaudio_chart_list.removeLast();
            ptr->deleteLater();
        }

        while (visual_cpu_chart_list.count() != 0)
        {
            auto *ptr = visual_cpu_chart_list.last();
            visual_cpu_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (visual_ram_chart_list.count() != 0)
        {
            auto *ptr = visual_ram_chart_list.last();
            visual_ram_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (visual_net_chart_list.count() != 0)
        {
            auto *ptr = visual_net_chart_list.last();
            visual_net_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (visual_disk_chart_list.count() != 0)
        {
            auto *ptr = visual_disk_chart_list.last();
            visual_disk_chart_list.removeLast();
            ptr->deleteLater();
        }
        while (visual_pulseaudio_chart_list.count() != 0)
        {
            auto *ptr = visual_pulseaudio_chart_list.last();
            visual_pulseaudio_chart_list.removeLast();
            ptr->deleteLater();
        }

        while (file_tree_list.count() != 0)
        {
            auto *ptr = file_tree_list.last();
            file_tree_list.removeLast();
            ptr->deleteLater();
        }
        while (plugin_root_list.count() != 0)
        {
            auto *ptr = plugin_root_list.last();
            plugin_root_list.removeLast();
            ptr->deleteLater();
        }
        QApplication::quit();
    }
    else if (know_what == background_play_Action)
    {
        desktop_background->Play();
    }
    else if (know_what == background_pause_Action)
    {
        desktop_background->Pause();
    }
    else if (know_what == mouse_play_Action)
    {
        desktop_background->Mouse_Play();
    }
    else if (know_what == mouse_pause_Action)
    {
        desktop_background->Mouse_Pause();
    }
    else if (know_what == Add_new_desktop)
    {
        Basic_Desktop *basic_desktop = new Basic_Desktop(this, desktop_width, desktop_height);
        desktop_core_dock_list << basic_desktop;
        Desktop_NUmber = desktop_core_dock_list.count();
        Desktop_Main::Update_Basic_Desktop();
        control_Dock->Update_Widget();
    }
    else if (know_what == delete_this_desktop)
    {
        QMessageBox::StandardButton box = QMessageBox::question(this, tr("删除当前桌面"), tr("是否删除当前桌面?"), QMessageBox::Yes | QMessageBox::No);
        if (box != QMessageBox::Yes)
        {
            return;
        }
        if (desktop_core_dock_list.count() <= 1)
        {
            auto desktop = desktop_core_dock_list[now_page];
            desktop_core_dock_list.removeAt(now_page);
            delete desktop;
            Basic_Desktop *basic_desktop = new Basic_Desktop(this, desktop_width, desktop_height);
            desktop_core_dock_list << basic_desktop;
            Desktop_Main::Update_Basic_Desktop();
            return;
        }
        if (now_page >= 0 && now_page < desktop_core_dock_list.count())
        {
            auto desktop = desktop_core_dock_list[now_page];
            const QList<QObject *> children = desktop->children();
            for (QObject *obj : children)
            {
                Basic_Widget *bw = qobject_cast<Basic_Widget *>(obj);
                if (!bw || !bw->is_attachment) continue;
                Basic_Widget *owner = bw->attachment_owner();
                if (owner != nullptr && owner->parentWidget() == desktop) continue;
                QWidget *target_parent = (owner != nullptr) ? owner->parentWidget() : nullptr;
                if (target_parent && target_parent != desktop)
                {
                    QPoint global_topleft = bw->mapToGlobal(QPoint(0, 0));
                    if (geometry_host != nullptr) geometry_host->unregister_widget(bw);
                    bw->set_geometry_host(nullptr);
                    bw->current_carrier = -1;
                    bw->in_carrier = false;
                    bw->setParent(target_parent);
                    QPoint local = target_parent->mapFromGlobal(global_topleft);
                    bw->move(local);
                    bw->show();
                    QWidget *w = target_parent;
                    while (w)
                    {
                        if (auto *c = dynamic_cast<Container *>(w))
                        {
                            if (c->container_id() >= 0) { bw->in_carrier = true; bw->current_carrier = c->container_id(); }
                            c->rebind_widget_context(bw);
                            Carrier_Geometry_Host *new_host = c->container_geometry_host();
                            if (new_host != nullptr) { bw->set_geometry_host(new_host); new_host->register_widget(bw, c->current_page()); }
                            break;
                        }
                        w = w->parentWidget();
                    }
                    remove_selected(bw);
                }
            }
            desktop_core_dock_list.removeAt(now_page);
            delete desktop;
            Desktop_NUmber = desktop_core_dock_list.count();
            if (now_page >= desktop_core_dock_list.count())
            {
                now_page = desktop_core_dock_list.count() - 1;
            }
            Desktop_Main::Update_Basic_Desktop();
            control_Dock->Update_Widget();
            control_Dock->raise();
        }
    }
    else if (know_what == show_dock_action)
    {
        allow_dock_show = true;
        control_Dock->show();
    }
    else if (know_what == hide_dock_action)
    {
        allow_dock_show = false;
        control_Dock->hide();
    }
    else if (know_what == desktop_control_move_to_center_action)
    {
        control_Dock->move(desktop_width / 2 - control_Dock->width() / 2, desktop_height / 2 - control_Dock->height() / 2);
        control_Dock->Desktop_Control_Dock::Update_Widget();
    }
    else if (know_what == lock_desktop)
    {
        locking_desktop = true;
    }
    else if (know_what == unlock_desktop)
    {
        locking_desktop = false;
    }
    else if (know_what == save_Action)
    {
        save(true);
    }
    else if (know_what == load_Action)
    {
        load();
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
    else if (know_what == load_dynamic_lib_Action)
    {
        struct LoaderEntry
        {
            const char *name;
            std::function<int(bool)> loadFunc;
        };

        QList<LoaderEntry> loaders =
        {
            {"Alsa_Loader",       [](bool force){ return Alsa_Loader::instance()->loadLibrary(force); }},
            {"Archive_Loader",    [](bool force){ return Archive_Loader::instance()->loadLibrary(force); }},
            {"Cairo_Loader",       [](bool force){ return Cairo_Loader::instance()->loadLibrary(force); }},
            {"Ffmpeg_Loader",     [](bool force){ return Ffmpeg_Loader::instance()->loadLibrary(force); }},
            {"Glib_Loader",       [](bool force){ return Glib_Loader::instance()->loadLibrary(force); }},
            {"KF5_Loader",        [](bool force){ return KF5_Loader::instance()->loadLibrary(force); }},
            {"Multimedia_Loader", [](bool force){ return Multimedia_Loader::instance()->loadLibrary(force); }},
            {"Poppler_Loader",    [](bool force){ return Poppler_Loader::instance()->loadLibrary(force); }},
            {"Pulse_Loader",      [](bool force){ return Pulse_Loader::instance()->loadLibrary(force); }},
            {"Dbus_Loader",       [](bool force){ return QDbus_Loader::instance()->loadLibrary(force); }},
            {"QNetwork_Loader",   [](bool force){ return QNetwork_Loader::instance()->loadLibrary(force); }},
            {"QPdf_Loader",       [](bool force){ return QPdf_Loader::instance()->loadLibrary(force); }},
            {"QSvg_Loader",       [](bool force){ return QSvg_Loader::instance()->loadLibrary(force); }},
            {"Rsvg_Loader",       [](bool force){ return Rsvg_Loader::instance()->loadLibrary(force); }},
            // X11 / Wayland 的"是否可用"取决于运行期会话,不能只看 loadLibrary 返回值:
            //   - XWayland 下 X11_Loader::loadLibrary 可以成功打开 display,
            //     但 My_X11_Libs::isAvailable() 会因 isXWayland() 返回 false;
            //   - 纯 X11 会话下 Wayland_Loader 的 wl_display_connect 失败,loadLibrary 本身已返回 -1。
            // 把可用性检查包进 loadFunc,重试对话框(force=true)也会走同一套判定。
            {"X11_Loader",
             [](bool force)
             {
                 int r = X11_Loader::instance()->loadLibrary(force);
                 if (r == 0 && !My_X11_Libs::isAvailable())
                 {
                     return -1;
                 }
                 return r;
             }},
            {"Wayland_Loader",
             [](bool force)
             {
                 int r = Wayland_Loader::instance()->loadLibrary(force);
                 if (r == 0 && !Wayland_Loader::instance()->isLoaded())
                 {
                     return -1;
                 }
                 return r;
             }}
        };

        QList<LoaderResult> results;
        for (const LoaderEntry &entry : loaders)
        {
            int code = entry.loadFunc(false);
            results.append({QString::fromUtf8(entry.name), code, entry.loadFunc});
        }

        Loader_Result_Dialog::showDialog(
            nullptr,
            results,
            nullptr,
            nullptr
        );
    }
}
void Desktop_Main::dropEvent(QDropEvent *event)
{
    if (!(*allow_drop && event->mimeData()->hasUrls()))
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
    QWidget *target_page = desktop_core_dock_list[now_page];
    if (!target_page)
    {
        return;
    }
    QPoint pos_in_page = event->pos();
    create_file_widgets_at(target_page,
                           filenames,
                           pos_in_page,
                           &now_page,
                           &Desktop_NUmber,
                           reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list),
                           -1);
    event->acceptProposedAction();
}
void Desktop_Main::dragEnterEvent(QDragEnterEvent *event)
{
    if (*allow_drop && event->mimeData()->hasUrls())
    {
        event->accept();
    }
}
void Desktop_Main::box_select(QRect rect)
{
    if (now_page < 0 || now_page >= desktop_core_dock_list.count())
    {
        return;
    }
    QWidget *page = desktop_core_dock_list[now_page];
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
void Desktop_Main::mousePressEvent(QMouseEvent *event)
{
    QWidget::mousePressEvent(event);
    if (!event->isAccepted())
    {
        if (event->button() == Qt::LeftButton)
        {
            if (!(QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
            {
                for (Basic_Widget *widget : select_basic_widget_list)
                {
                    widget->set_select(false);
                }
                clear_selected();
            }

            setup_rubber = true;
            origin_pos = event->pos();
            m_rubberBand->setGeometry(QRect(origin_pos, QSize()));
            m_rubberBand->show();
        }
    }
}
void Desktop_Main::mouseReleaseEvent(QMouseEvent *event)
{
    QWidget::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && setup_rubber)
    {
        setup_rubber = false;
        QRect sel_rect = m_rubberBand->geometry();
        m_rubberBand->hide();
        box_select(sel_rect);
    }
}
void Desktop_Main::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
    {
        if (setup_rubber && m_rubberBand->isVisible())
        {
            QRect rect = QRect(origin_pos, event->pos()).normalized();
            m_rubberBand->setGeometry(rect);
        }
    }
    QWidget::mouseMoveEvent(event);
}
bool Desktop_Main::is_selected(Basic_Widget *widget) const
{
    return select_basic_widget_list.contains(widget);
}
void Desktop_Main::add_selected(Basic_Widget *widget)
{
    if (!widget)
    {
        return;
    }
    if (!select_basic_widget_list.contains(widget))
    {
        select_basic_widget_list.append(widget);
    }
    Select_Sender::instance()->Register_Selected(widget);
}
void Desktop_Main::remove_selected(Basic_Widget *widget)
{
    select_basic_widget_list.removeOne(widget);
    Select_Sender::instance()->Unregister_Selected(widget);
}
void Desktop_Main::clear_selected()
{
    for (Basic_Widget *widget : select_basic_widget_list)
    {
        Select_Sender::instance()->Unregister_Selected(widget);
    }
    select_basic_widget_list.clear();
}
int Desktop_Main::container_id() const
{
    return -1;
}
QWidget *Desktop_Main::container_widget() const
{
    if (now_page < 0 || now_page >= desktop_core_dock_list.count())
    {
        return nullptr;
    }
    return desktop_core_dock_list[now_page];
}
bool Desktop_Main::take_in(Basic_Widget *widget, QPoint global_pos)
{
    if (!widget)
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
    widget->in_carrier = false;
    widget->current_carrier = -1;
    widget->set_now_page(&now_page);
    widget->set_desktop_number(&Desktop_NUmber);
    widget->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
    widget->move(new_topleft);
    widget->show();

    if (widget->is_select())
    {
        add_selected(widget);
    }
    return true;
}
bool Desktop_Main::take_out(Basic_Widget *widget)
{
    if (!widget)
    {
        return false;
    }
    widget->in_carrier = false;
    widget->current_carrier = -1;
    return true;
}
int Desktop_Main::page_count() const
{
    return desktop_core_dock_list.count();
}
int Desktop_Main::current_page() const
{
    return now_page;
}
bool Desktop_Main::set_current_page(int page)
{
    if (page < 0 || page >= desktop_core_dock_list.count())
    {
        return false;
    }
    if (page == now_page)
    {
        return true;
    }
    now_page = page;
    Update_Basic_Desktop();
    control_Dock->Update_Widget();
    return true;
}
QWidget *Desktop_Main::page_widget(int page) const
{
    if (page < 0 || page >= desktop_core_dock_list.count())
    {
        return nullptr;
    }
    return desktop_core_dock_list[page];
}
QList<Basic_Widget *> Desktop_Main::direct_basic_widgets(int page) const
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
int Desktop_Main::widget_page(Basic_Widget *widget) const
{
    if (widget == nullptr)
    {
        return -1;
    }
    int count = desktop_core_dock_list.count();
    for (int i = 0; i < count; ++i)
    {
        if (widget->parentWidget() == desktop_core_dock_list[i])
        {
            return i;
        }
    }
    return -1;
}
bool Desktop_Main::owns_widget(Basic_Widget *widget) const
{
    return widget_page(widget) >= 0;
}
Carrier_Geometry_Host *Desktop_Main::container_geometry_host() const
{
    return geometry_host;
}
void Desktop_Main::rebind_widget_context(Basic_Widget *widget)
{
    if (!widget) return;
    widget->set_now_page(&now_page);
    widget->set_desktop_number(&Desktop_NUmber);
    widget->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
}
void Desktop_Main::set_Desktop_Size(int d_width, int d_height)
{
    desktop_width = d_width;
    desktop_height = d_height;
}
void Desktop_Main::Update_Widget()
{
    move(0, 0);
    resize(desktop_width, desktop_height);
    Basic_Desktop *basic_desktop = new Basic_Desktop(this, desktop_width, desktop_height);
    desktop_core_dock_list << basic_desktop;
    Desktop_NUmber = desktop_core_dock_list.count();
    Desktop_Main::Update_Basic_Desktop();
    control_Dock->set_Desktop_Size(desktop_width, desktop_height);
    control_Dock->Set_Dock_Show_Bool(&allow_dock_show);
    control_Dock->set_locking_desktop(&locking_desktop);
    control_Dock->Set_Desktop_Number(&Desktop_NUmber);
    control_Dock->set_towards_ptr(&is_towards_up_and_down);
    control_Dock->Set_Now_page(&now_page);
    control_Dock->First_Set();
    control_Dock->raise();
}
void Desktop_Main::geometry_change()
{
    move(0, 0);
    resize(desktop_width, desktop_height);
    for (Basic_Desktop *basic_desktop : desktop_core_dock_list)
    {
        basic_desktop->resize(desktop_width, desktop_height);
    }
    Desktop_Main::Update_Basic_Desktop();
    control_Dock->set_Desktop_Size(desktop_width, desktop_height);
    control_Dock->raise();
}
void Desktop_Main::update_style_for_plugin()
{
    if (theme_color)
    {
        this->slider_action->set_color(*theme_text_color);
    }

    for (auto *item : plugin_root_list)
    {
        item->update_style(theme_color,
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
    for (auto *item : file_tree_list)
    {
        item->update_style(theme_color,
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
    if (geometry_plugin_root != nullptr && theme_color != nullptr)
    {
        geometry_plugin_root->notify_style(*theme_color,
                                            *theme_background_color,
                                            *theme_text_color,
                                            *select_text_color,
                                            *disabled_text_color,
                                            *checked_icon_path,
                                            *checked_and_selected_icon_path,
                                            *radius,
                                            *icon_size,
                                            *separator_color,
                                            *min_width,
                                            *on_blurring_type,
                                            *text_font,
                                            *menu_outline_color,
                                            *menu_outline_width,
                                            *blur_radius,
                                            *highlight_color);
    }
}
void Desktop_Main::wheelEvent(QWheelEvent *event)
{
    if (locking_desktop)
    {
        return;
    }
    if (event->angleDelta().y() != 0)
    {
        int angle = event->angleDelta().ry();
        if (angle > 0)
        {
            if (now_page <= 0)
            {
                return;
            }
            now_page--;
            move_Timer->stop();
            control_Dock->raise();
            if (is_towards_up_and_down)
            {
                desktop_move_x += desktop_height;
            }
            else
            {
                desktop_move_x += desktop_width;
            }
            Desktop_Main::Call_Timer_Move();
        }
        else
        {
            if (now_page >= Desktop_NUmber - 1)
            {
                return;
            }
            now_page++;
            move_Timer->stop();
            control_Dock->raise();
            if (is_towards_up_and_down)
            {
                desktop_move_x -= desktop_height;
            }
            else
            {
                desktop_move_x -= desktop_width;
            }
            Desktop_Main::Call_Timer_Move();
        }
        control_Dock->Update_Widget();
    }
    event->accept();
}
void Desktop_Main::desktop_Move_Update(int delta_move)
{
    move_Timer->stop();
    control_Dock->raise();
    if (is_towards_up_and_down)
    {
        desktop_move_x -= delta_move * desktop_height;
    }
    else
    {
        desktop_move_x -= delta_move * desktop_width;
    }
    Desktop_Main::Call_Timer_Move();
}
void Desktop_Main::Call_Timer_Move()
{
    move_Timer->stop();
    timer_move_x = desktop_move_x;
    run_time = 0;
    for (int i = 0; i < desktop_core_dock_list.count(); i++)
    {
        desktop_core_dock_list[i]->show();
    }
    move_Timer->start();
}
void Desktop_Main::Timer_End()
{
    if (run_time >= 20)
    {
        move_Timer->stop();
        Desktop_Main::Update_Basic_Desktop();
        return;
    }
    run_time++;
    int move_x;
    move_x = timer_move_x / 20;
    desktop_move_x -= move_x;
    for (int i = 0; i < desktop_core_dock_list.count(); i++)
    {
        if (is_towards_up_and_down)
        {
            desktop_core_dock_list[i]->move(0, desktop_core_dock_list[i]->y() + move_x);
        }
        else
        {
            desktop_core_dock_list[i]->move(desktop_core_dock_list[i]->x() + move_x, 0);
        }
    }
}
void Desktop_Main::Update_Basic_Desktop()
{
    for (int i = 0; i < desktop_core_dock_list.count(); i++)
    {
        if (is_towards_up_and_down)
        {
            desktop_core_dock_list[i]->move(0, (i - now_page) * desktop_height);
        }
        else
        {
            desktop_core_dock_list[i]->move((i - now_page) * desktop_width, 0);
        }
        if (i == now_page)
        {
            desktop_core_dock_list[i]->show();
        }
        else
        {
            desktop_core_dock_list[i]->hide();
        }
    }
}
void Desktop_Main::slider_set_volume(int value)
{
    slider_action->slider_set_volume(value);
}
void Desktop_Main::slider_set_position(int value)
{
    slider_action->slider_set_position(value);
}
void Desktop_Main::slider_set_position_qint64(qint64 value)
{
    slider_action->slider_set_position_qint64(value);
}
void Desktop_Main::slider_set_speed(int value)
{
    slider_action->slider_set_speed(value);
}
void Desktop_Main::slider_set_pitch(int value)
{
    slider_action->slider_set_pitch(value);
}
bool Desktop_Main::create_widget_by_action(QAction *action,
                                            QWidget *parent_widget,
                                            QPoint pos,
                                            int *config_page,
                                            int *config_number,
                                            QList<QWidget *> *config_list,
                                            Basic_Widget **out_widget)
{
    if (out_widget)
    {
        *out_widget = nullptr;
    }
    if (action == nullptr)
    {
        return false;
    }
    if (action == my_clock_action)
    {
        My_Clock *w = new My_Clock(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        my_clock_list.append(w);
        w->my_clock_list = &my_clock_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == text_edit_action)
    {
        My_LineEdit *w = new My_LineEdit(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        my_lineedit_list.append(w);
        w->my_lineedit_list = &my_lineedit_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == plain_text_edit_action)
    {
        My_PlainLineEdit *w = new My_PlainLineEdit(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        my_plainlineedit_list.append(w);
        w->my_lineedit_list = &my_plainlineedit_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == my_label_action)
    {
        My_Label *w = new My_Label(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        my_label_list.append(w);
        w->my_label_list = &my_label_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == my_process_action)
    {
        Process_Widget *w = new Process_Widget(parent_widget);
        w->connect(w, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (w->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *sel : selected_now)
                {
                    if (w == sel) continue;
                    if (Process_Widget *pw = qobject_cast<Process_Widget *>(sel))
                    {
                        ptr_list << pw;
                    }
                }
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, w);
            }
            else
            {
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, w);
            }
        });
        w->connect(w, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = w->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(w, 4))
            {
                m_global_pos = w->mapTo(ptr, QPoint(0, 0));
            }
            if (w->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(w, 3))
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
                                pw->setParent(desktop_core_dock_list[now_page]);
                                pw->set_now_page(&now_page);
                                pw->set_desktop_number(&Desktop_NUmber);
                                pw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                                if (pw->is_select())
                                {
                                    add_selected(pw);
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                w->in_carrier = false;
                w->current_carrier = -1;
                w->setParent(desktop_core_dock_list[now_page]);
                w->set_now_page(&now_page);
                w->set_desktop_number(&Desktop_NUmber);
                w->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                w->move(m_global_pos);
                w->show();
            }
        });
        w->connect(w, &Process_Widget::clean_Moving_List, this, [=]
        {
            process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        process_widget_list.append(w);
        w->process_widget_list = &process_widget_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == my_file_action)
    {
        File_Widget *w = new File_Widget(parent_widget);
        w->connect(w, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (w->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *sel : selected_now)
                {
                    if (w == sel) continue;
                    if (Process_Widget *pw = qobject_cast<Process_Widget *>(sel))
                    {
                        ptr_list << pw;
                    }
                }
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, w);
            }
            else
            {
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, w);
            }
        });
        w->connect(w, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = w->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(w, 4))
            {
                m_global_pos = w->mapTo(ptr, QPoint(0, 0));
            }
            if (w->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(w, 3))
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
                                pw->setParent(desktop_core_dock_list[now_page]);
                                pw->set_now_page(&now_page);
                                pw->set_desktop_number(&Desktop_NUmber);
                                pw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                                if (pw->is_select())
                                {
                                    add_selected(pw);
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                w->in_carrier = false;
                w->current_carrier = -1;
                w->setParent(desktop_core_dock_list[now_page]);
                w->set_now_page(&now_page);
                w->set_desktop_number(&Desktop_NUmber);
                w->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                w->move(m_global_pos);
                w->show();
            }
        });
        w->connect(w, &Process_Widget::clean_Moving_List, this, [=]
        {
            process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        file_widget_list.append(w);
        w->file_widget_list = &file_widget_list;
        w->file_open_way_process = file_open_way_process;
        w->file_open_info_process = file_open_info_process;
        w->file_open_path_process = file_open_path_process;
        w->terminal_process = terminal_process;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == my_process_Carrier_action)
    {
        My_Process_Carrier *w = new My_Process_Carrier(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->process_widget_p = &process_widget_p;
        w->move(pos);
        my_process_carrier_list.append(w);
        w->my_process_carrier_list = &my_process_carrier_list;
        w->process_widget_list = &process_widget_list;
        w->file_widget_list = &file_widget_list;
        w->m_allow_drop = allow_drop;
        w->file_open_way_process = file_open_way_process;
        w->file_open_info_process = file_open_info_process;
        w->file_open_path_process = file_open_path_process;
        w->terminal_process = terminal_process;

        w->set_drop_files_func([this](QWidget *p, const QStringList &fs, QPoint pos,
                                      int *cp, int *cn, QList<QWidget *> *cl, int to_carrier_id)
        {
            create_file_widgets_at(p, fs, pos, cp, cn, cl, to_carrier_id);
        });

        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == my_self_carrier_action)
    {
        Self_Carrier *w = new Self_Carrier(parent_widget);
        w->move(pos);
        configure_self_carrier(w, config_page, config_number, config_list, nullptr);
        self_carrier_list.append(w);
        w->my_self_carrier_list = &self_carrier_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == storage_container_action)
    {
        Storage_Container *w = new Storage_Container(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        storage_container_list.append(w);
        w->my_storage_container_list = &storage_container_list;
        w->set_configure_carrier_func([this, config_page, config_number, config_list, w](Storage_Container *, Self_Carrier *carrier)
        {
            configure_self_carrier(carrier, config_page, config_number, config_list, w);
            self_carrier_list.append(carrier);
            carrier->my_self_carrier_list = &self_carrier_list;
        });
        w->create_inner_carrier();
        if (geometry_host != nullptr)
        {
            int page = (config_page != nullptr) ? *config_page : 0;
            geometry_host->register_widget(w, page);
            if (w->inner_carrier() != nullptr)
            {
                geometry_host->register_widget(w->inner_carrier(), page);
            }
        }
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == my_program_INNER_action)
    {
        My_Program_Container *w = new My_Program_Container(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        my_program_container_list.append(w);
        w->my_program_container_list = &my_program_container_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == file_tree_action)
    {
        File_Tree *w = new File_Tree(parent_widget, true);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        w->first_set_preview_pos();
        file_tree_list.append(w);
        w->file_tree_list = &file_tree_list;
        w->file_open_way_process = file_open_way_process;
        w->file_open_info_process = file_open_info_process;
        w->file_open_path_process = file_open_path_process;
        w->terminal_process = terminal_process;
        w->compressor_process = compressor_process;
        w->compressor_zip_process = compressor_zip_process;
        w->compressor_7z_process = compressor_7z_process;
        w->compressor_extract_process                = compressor_extract_process               ;
        w->compressor_extract_here_process           = compressor_extract_here_process          ;
        w->compressor_extract_to_specifypath_process = compressor_extract_to_specifypath_process;
        w->m_allow_drop = allow_drop;
        w->update_style(  theme_color
                        , theme_background_color
                        , theme_text_color
                        , select_text_color
                        , disabled_text_color
                        , checked_icon_path
                        , checked_and_selected_icon_path
                        , radius
                        , icon_size
                        , separator_color
                        , min_width
                        , on_blurring_type
                        , text_font
                        , menu_outline_color
                        , menu_outline_width
                        , blur_radius
                        , highlight_color
                          );
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == file_table_action)
    {
        File_Tree *w = new File_Tree(parent_widget, false);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        w->first_set_preview_pos();
        file_tree_list.append(w);
        w->file_tree_list = &file_tree_list;
        w->file_open_way_process = file_open_way_process;
        w->file_open_info_process = file_open_info_process;
        w->file_open_path_process = file_open_path_process;
        w->terminal_process = terminal_process;
        w->compressor_process = compressor_process;
        w->compressor_zip_process = compressor_zip_process;
        w->compressor_7z_process = compressor_7z_process;
        w->compressor_extract_process                = compressor_extract_process               ;
        w->compressor_extract_here_process           = compressor_extract_here_process          ;
        w->compressor_extract_to_specifypath_process = compressor_extract_to_specifypath_process;
        w->m_allow_drop = allow_drop;
        w->update_style(  theme_color
                        , theme_background_color
                        , theme_text_color
                        , select_text_color
                        , disabled_text_color
                        , checked_icon_path
                        , checked_and_selected_icon_path
                        , radius
                        , icon_size
                        , separator_color
                        , min_width
                        , on_blurring_type
                        , text_font
                        , menu_outline_color
                        , menu_outline_width
                        , blur_radius
                        , highlight_color
                          );
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == plugin_widget_action)
    {
        Plugin_Root *plugin_widget = new Plugin_Root(parent_widget);
        plugin_widget->set_now_page(config_page);
        plugin_widget->set_desktop_number(config_number);
        plugin_widget->set_basic_list(config_list);
        plugin_widget->set_root_pos(pos);
        plugin_widget->call_update_plugin_carrier();
        plugin_root_list.append(plugin_widget);
        plugin_widget->plugin_root_list = &plugin_root_list;
        plugin_widget->update_style(  theme_color
                                    , theme_background_color
                                    , theme_text_color
                                    , select_text_color
                                    , disabled_text_color
                                    , checked_icon_path
                                    , checked_and_selected_icon_path
                                    , radius
                                    , icon_size
                                    , separator_color
                                    , min_width
                                    , on_blurring_type
                                    , text_font
                                    , menu_outline_color
                                    , menu_outline_width
                                    , blur_radius
                                    , highlight_color
                                      );

        if (geometry_host != nullptr)
        {
            int page = (config_page != nullptr) ? *config_page : 0;
            geometry_host->register_widget(plugin_widget->item_carrier, page);
            geometry_host->register_widget(plugin_widget->tips_carrier, page);
            geometry_host->register_widget(plugin_widget->popup_carrier, page);
        }

        if (out_widget) *out_widget = nullptr;
        return true;
    }
    else if (action == cpu_chart_action)
    {
        Visual_CPU_Chart *w = new Visual_CPU_Chart(parent_widget, true);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        cpu_chart_list.append(w);
        w->visual_cpu_chart_list = &cpu_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == ram_chart_action)
    {
        Visual_RAM_Chart *w = new Visual_RAM_Chart(parent_widget, true);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        ram_chart_list.append(w);
        w->visual_ram_chart_list = &ram_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == net_chart_action)
    {
        Visual_NET_Chart *w = new Visual_NET_Chart(parent_widget, true);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        net_chart_list.append(w);
        w->visual_net_chart_list = &net_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == disk_chart_action)
    {
        Visual_DISK_Chart *w = new Visual_DISK_Chart(parent_widget, true);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        disk_chart_list.append(w);
        w->visual_disk_chart_list = &disk_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == pulseaudio_chart_action)
    {
        Visual_PulseAudio_Chart *w = new Visual_PulseAudio_Chart(parent_widget, true);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        pulseaudio_chart_list.append(w);
        w->visual_pulseaudio_chart_list = &pulseaudio_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == visual_cpu_chart_action)
    {
        Visual_CPU_Chart *w = new Visual_CPU_Chart(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        visual_cpu_chart_list.append(w);
        w->visual_cpu_chart_list = &visual_cpu_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == visual_ram_chart_action)
    {
        Visual_RAM_Chart *w = new Visual_RAM_Chart(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        visual_ram_chart_list.append(w);
        w->visual_ram_chart_list = &visual_ram_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == visual_net_chart_action)
    {
        Visual_NET_Chart *w = new Visual_NET_Chart(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        visual_net_chart_list.append(w);
        w->visual_net_chart_list = &visual_net_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == visual_disk_chart_action)
    {
        Visual_DISK_Chart *w = new Visual_DISK_Chart(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        visual_disk_chart_list.append(w);
        w->visual_disk_chart_list = &visual_disk_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    else if (action == visual_pulseaudio_chart_action)
    {
        Visual_PulseAudio_Chart *w = new Visual_PulseAudio_Chart(parent_widget);
        w->set_now_page(config_page);
        w->set_desktop_number(config_number);
        w->set_basic_list(config_list);
        w->move(pos);
        visual_pulseaudio_chart_list.append(w);
        w->visual_pulseaudio_chart_list = &visual_pulseaudio_chart_list;
        if (out_widget) *out_widget = w;
        return true;
    }
    return false;
}
void Desktop_Main::create_file_widgets_at(QWidget *parent_widget,
                                          const QStringList &filenames,
                                          QPoint pos_in_parent,
                                          int *config_page,
                                          int *config_number,
                                          QList<QWidget *> *config_list,
                                          int to_carrier_id)
{
    if (filenames.isEmpty())
    {
        return;
    }
    if (!parent_widget)
    {
        return;
    }
    if (m_createTimer->isActive())
    {
        return;
    }
    int x = pos_in_parent.x(), y = pos_in_parent.y();
    int width = 90, height = 90;
    int delta_x = 5, delta_y = 5, x_num = 2;
    bool show_close_button_bool = true;

    QPointer<QWidget> parent_guard(parent_widget);

    Drop_Files_Geometry_Dialog::showDialog(
        nullptr,
        filenames.size(),
        x, y, width, height,
        delta_x, delta_y, x_num,
        show_close_button_bool,
        [this, parent_guard, filenames, config_page, config_number, config_list, to_carrier_id]
        (int x, int y, int width, int height, int delta_x, int delta_y, int x_num, bool show_close_button_bool)
        {
            if (!parent_guard)
            {
                return;
            }
            QWidget *parent_widget = parent_guard.data();

            m_pendingItems.clear();
            for (int i = 0; i < filenames.size(); ++i)
            {
                int posX = x + (width + delta_x) * (i % x_num);
                int posY = y + (height + delta_y) * (i / x_num);
                m_pendingItems.append({filenames[i], posX, posY, width, height, show_close_button_bool});
            }
            m_pendingContext.parent_widget = parent_widget;
            m_pendingContext.config_page = config_page;
            m_pendingContext.config_number = config_number;
            m_pendingContext.config_list = config_list;
            m_pendingContext.to_carrier_id = to_carrier_id;
            m_currentIndex = 0;

            m_createTimer->start();
        },
        nullptr);
}
void Desktop_Main::createNextBatch()
{
    const int BATCH_SIZE = 3;
    int end = qMin(m_currentIndex + BATCH_SIZE, m_pendingItems.size());

    QWidget *parent_widget = m_pendingContext.parent_widget;
    int *config_page = m_pendingContext.config_page;
    int *config_number = m_pendingContext.config_number;
    QList<QWidget *> *config_list = m_pendingContext.config_list;
    int to_carrier_id = m_pendingContext.to_carrier_id;

    if (!parent_widget)
    {
        m_createTimer->stop();
        m_pendingItems.clear();
        m_pendingContext = File_Widget_PendingContext();
        m_currentIndex = 0;
        return;
    }

    for (int i = m_currentIndex; i < end; ++i)
    {
        const File_Widget_CreateData &data = m_pendingItems[i];
        File_Widget *my_file = new File_Widget(parent_widget);
        my_file->connect(my_file, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (my_file->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *selected_widget : selected_now)
                {
                    if (my_file == selected_widget)
                    {
                        continue;
                    }
                    if (Process_Widget *ptr = qobject_cast<Process_Widget *>(selected_widget))
                    {
                        ptr_list << ptr;
                    }
                }
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, my_file);
            }
            else
            {
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, my_file);
            }
        });
        my_file->connect(my_file, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = my_file->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(my_file, 4))
            {
                m_global_pos = my_file->mapTo(ptr, QPoint(0, 0));
            }
            if (my_file->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(my_file, 3))
                {
                    if (My_Process_Carrier *carrier_ptr = qobject_cast<My_Process_Carrier *>(ptr))
                    {
                        QList<Basic_Widget *> copy_list = carrier_ptr->selected_list;
                        for (int j = 0; j < copy_list.count(); ++j)
                        {
                            if (Process_Widget *pw = qobject_cast<Process_Widget *>(copy_list[j]))
                            {
                                QPoint prev_pos = pw->pos();
                                pw->setParent(desktop_core_dock_list[now_page]);
                                pw->set_now_page(&now_page);
                                pw->set_desktop_number(&Desktop_NUmber);
                                pw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                                if (pw->is_select())
                                {
                                    add_selected(pw);
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                my_file->setParent(desktop_core_dock_list[now_page]);
                my_file->set_now_page(&now_page);
                my_file->set_desktop_number(&Desktop_NUmber);
                my_file->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                my_file->move(m_global_pos);
                my_file->show();
            }
        });
        my_file->connect(my_file, &Process_Widget::clean_Moving_List, this, [=]
        {
            process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });
        my_file->in_carrier = (to_carrier_id >= 0);
        my_file->current_carrier = to_carrier_id;
        my_file->set_now_page(config_page);
        my_file->set_desktop_number(config_number);
        my_file->set_basic_list(config_list);
        my_file->Basic_Widget::resize(data.w, data.h);
        my_file->move(data.x, data.y);
        file_widget_list.append(my_file);
        my_file->file_widget_list = &file_widget_list;
        my_file->quickly_set(data.filePath);
        my_file->close_button->setVisible(data.showCloseBtn);
        my_file->show_close_button->setChecked(data.showCloseBtn);
        my_file->file_open_way_process = file_open_way_process;
        my_file->file_open_info_process = file_open_info_process;
        my_file->file_open_path_process = file_open_path_process;
        my_file->terminal_process = terminal_process;
        my_file->show();

        if (geometry_host != nullptr)
        {
            int file_page = widget_page(my_file);
            if (file_page < 0)
            {
                file_page = now_page;
            }
            geometry_host->register_widget(my_file, file_page);
        }
    }
    m_currentIndex = end;
    if (m_currentIndex >= m_pendingItems.size())
    {
        m_createTimer->stop();
        m_pendingItems.clear();
        m_pendingContext = File_Widget_PendingContext();
        m_currentIndex = 0;
    }
}
void Desktop_Main::save(QString path, bool from_button)
{
    Trans_Sender::save_from_button = from_button;

    SecureSettings settings(path);
    settings.setIniCodec("UTF-8");
    settings.clear();
    desktop_background->save(&settings);
    experimental_settings->save(&settings);
    //
    settings.beginGroup("Desktop");
    if (locking_desktop != false) settings.setValue("locking_desktop", locking_desktop);
    if (allow_dock_show != true) settings.setValue("allow_dock_show", allow_dock_show);
    if (desktop_background->Get_Playing_State() != true) settings.setValue("background_playing", desktop_background->Get_Playing_State());
    if (desktop_background->Get_Mouse_Playing_State() != true) settings.setValue("mouse_moving", desktop_background->Get_Mouse_Playing_State());
    if (Desktop_NUmber != 0) settings.setValue("desktop_number", Desktop_NUmber);
    if (now_page != 0) settings.setValue("now_page", now_page);
    settings.setValue("control_Dock_pos", control_Dock->pos());
    if (is_towards_up_and_down != false) settings.setValue("is_towards_up_and_down", is_towards_up_and_down);
    if (file_widget_list.count() != 0) settings.setValue("file_widget_list_count", file_widget_list.count());
    if (my_clock_list.count() != 0) settings.setValue("my_clock_list_count", my_clock_list.count());
    if (my_label_list.count() != 0) settings.setValue("my_label_list_count", my_label_list.count());
    if (my_lineedit_list.count() != 0) settings.setValue("my_lineedit_list_count", my_lineedit_list.count());
    if (my_plainlineedit_list.count() != 0) settings.setValue("my_plainlineedit_list_count", my_plainlineedit_list.count());
    if (my_process_carrier_list.count() != 0) settings.setValue("my_process_carrier_list_count", my_process_carrier_list.count());
    int plain_self_carrier_count = 0;
    for (int i = 0; i < self_carrier_list.count(); ++i)
    {
        if (self_carrier_list[i]->m_owner_storage.isNull())
        {
            plain_self_carrier_count++;
        }
    }
    if (plain_self_carrier_count != 0) settings.setValue("self_carrier_list_count", plain_self_carrier_count);
    if (storage_container_list.count() != 0) settings.setValue("storage_container_list_count", storage_container_list.count());
    if (my_program_container_list.count() != 0) settings.setValue("my_program_container_list_count", my_program_container_list.count());
    if (process_widget_list.count() != 0) settings.setValue("process_widget_list_count", process_widget_list.count());

    if (cpu_chart_list.count() != 0) settings.setValue("cpu_chart_list_count", cpu_chart_list.count());
    if (ram_chart_list.count() != 0) settings.setValue("ram_chart_list_count", ram_chart_list.count());
    if (net_chart_list.count() != 0) settings.setValue("net_chart_list_count", net_chart_list.count());
    if (disk_chart_list.count() != 0) settings.setValue("disk_chart_list_count", disk_chart_list.count());
    if (pulseaudio_chart_list.count() != 0) settings.setValue("pulseaudio_chart_list_count", pulseaudio_chart_list.count());


    if (visual_cpu_chart_list.count() != 0) settings.setValue("visual_cpu_chart_list_count", visual_cpu_chart_list.count());
    if (visual_ram_chart_list.count() != 0) settings.setValue("visual_ram_chart_list_count", visual_ram_chart_list.count());
    if (visual_net_chart_list.count() != 0) settings.setValue("visual_net_chart_list_count", visual_net_chart_list.count());
    if (visual_disk_chart_list.count() != 0) settings.setValue("visual_disk_chart_list_count", visual_disk_chart_list.count());
    if (visual_pulseaudio_chart_list.count() != 0) settings.setValue("visual_pulseaudio_chart_list_count", visual_pulseaudio_chart_list.count());


    QList<File_Tree *> m_file_tree_list, m_file_table_list;

    for (int i = 0; i < file_tree_list.count(); ++i)
    {
        if (file_tree_list[i]->is_TreeView())
        {
            m_file_tree_list << file_tree_list[i];
        }
        else
        {
            m_file_table_list << file_tree_list[i];
        }
    }


    if (m_file_tree_list.count() != 0) settings.setValue("file_tree_list_count", m_file_tree_list.count());
    if (m_file_table_list.count() != 0) settings.setValue("file_table_list_count", m_file_table_list.count());


    if (plugin_root_list.count() != 0) settings.setValue("plugin_root_list_count", plugin_root_list.count());


    if (*stay_on_top != true) settings.setValue("stay_on_top", *stay_on_top);
    if (*on_top_time != 5000) settings.setValue("on_top_time", *on_top_time);
    if (*keyscan_timer != 20) settings.setValue("keyscan_timer", *keyscan_timer);
    if (*allow_drop != true) settings.setValue("allow_drop", *allow_drop);
    if (*save_data_in_tmp != true) settings.setValue("save_data_in_tmp", *save_data_in_tmp);
    if (*file_open_way_process != QStringLiteral("dde-file-manager -d -o")) settings.setValue("file_open_way_process", *file_open_way_process);
    if (*file_open_path_process != QStringLiteral("dde-file-manager --show-item")) settings.setValue("file_open_path_process", *file_open_path_process);
    if (*file_open_info_process != QStringLiteral("dde-file-manager -p")) settings.setValue("file_open_info_process", *file_open_info_process);
    if (*terminal_process != QStringLiteral("deepin-terminal -w")) settings.setValue("terminal_process", *terminal_process);
    if (*compressor_process != QStringLiteral("deepin-compressor %F compress")) settings.setValue("compressor_process", *compressor_process);
    if (*compressor_zip_process != QStringLiteral("deepin-compressor %F compress_to_zip")) settings.setValue("compressor_zip_process", *compressor_zip_process);
    if (*compressor_7z_process != QStringLiteral("deepin-compressor %F compress_to_7z")) settings.setValue("compressor_7z_process", *compressor_7z_process);
    if (*compressor_extract_process != QStringLiteral("deepin-compressor %F extract")) settings.setValue("compressor_extract_process", *compressor_extract_process);
    if (*compressor_extract_here_process != QStringLiteral("deepin-compressor %F extract_here")) settings.setValue("compressor_extract_here_process", *compressor_extract_here_process);
    if (*compressor_extract_to_specifypath_process != QStringLiteral("deepin-compressor %F extract_to_specifypath")) settings.setValue("compressor_extract_to_specifypath_process", *compressor_extract_to_specifypath_process);


    if (theme_color->rgba() != QColor(0, 129, 255, 255)  .rgba()) settings.setValue("theme_color", theme_color                   ->rgba());
    if (theme_background_color->rgba() != QColor(255, 255, 255, 75) .rgba()) settings.setValue("theme_background_color", theme_background_color        ->rgba());
    if (theme_text_color->rgba() != QColor(0, 0, 0, 255)      .rgba()) settings.setValue("theme_text_color", theme_text_color              ->rgba());
    if (select_text_color->rgba() != QColor(255, 255, 255, 255).rgba()) settings.setValue("select_text_color", select_text_color             ->rgba());
    if (disabled_text_color->rgba() != QColor(131, 136, 139, 255).rgba()) settings.setValue("disabled_text_color", disabled_text_color           ->rgba());
    if (*checked_icon_path != QStringLiteral(":/base/this.svg")) settings.setValue("checked_icon_path", *checked_icon_path);
    if (*checked_and_selected_icon_path != QStringLiteral(":/base/this.svg")) settings.setValue("checked_and_selected_icon_path", *checked_and_selected_icon_path);
    if (*radius != 10) settings.setValue("radius", *radius);
    if (*icon_size != 20) settings.setValue("icon_size", *icon_size);
    if (separator_color->rgba() != QColor(150, 150, 150, 125).rgba()) settings.setValue("separator_color", separator_color               ->rgba());
    if (*min_width != 160) settings.setValue("min_width", *min_width);
    if (*on_blurring_type != 0) settings.setValue("on_blurring_type", *on_blurring_type);
    settings.setValue("text_font", *text_font);
    if (menu_outline_color->rgba() != QColor(120, 120, 120)      .rgba()) settings.setValue("menu_outline_color", menu_outline_color            ->rgba());
    if (*menu_outline_width != -1) settings.setValue("menu_outline_width", *menu_outline_width);
    if (*blur_radius != 4) settings.setValue("blur_radius", *blur_radius);
    if (highlight_color->rgba() != QColor(0, 129, 255, 255)  .rgba()) settings.setValue("highlight_color", highlight_color               ->rgba());

    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->save(&settings);
        geometry_plugin_root->notify_save();
    }

    settings.endGroup();
    slider_action->save(&settings);
    control_Dock->save(&settings);

    //
    int plain_self_carrier_index = 0;
    for (int i = 0; i < self_carrier_list.count(); ++i)
    {
        if (!self_carrier_list[i]->m_owner_storage.isNull())
        {
            continue;
        }
        settings.beginGroup(QString("self_carrier%1").arg(plain_self_carrier_index));
        self_carrier_list[i]->save(&settings);
        settings.endGroup();
        plain_self_carrier_index++;
    }
    for (int i = 0; i < storage_container_list.count(); ++i)
    {
        settings.beginGroup(QString("storage_container%1").arg(i));
        storage_container_list[i]->save(&settings);
        settings.endGroup();
    }
    int count = my_process_carrier_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("my_process_carrier%1").arg(i));
        my_process_carrier_list[i]->save_index_number = i;
        my_process_carrier_list[i]->save(&settings);
        settings.endGroup();
    }
    count = process_widget_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("process_widget%1").arg(i));
        process_widget_list[i]->save(&settings);
        settings.endGroup();
    }
    count = file_widget_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("file_widget%1").arg(i));
        file_widget_list[i]->save(&settings);
        settings.endGroup();
    }
    count = my_clock_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("my_clock%1").arg(i));
        my_clock_list[i]->save(&settings);
        settings.endGroup();
    }
    count = my_label_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("my_label%1").arg(i));
        my_label_list[i]->save(&settings);
        settings.endGroup();
    }
    count = my_lineedit_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("my_lineedit%1").arg(i));
        my_lineedit_list[i]->save(&settings);
        settings.endGroup();
    }
    count = my_plainlineedit_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("my_plainlineedit%1").arg(i));
        my_plainlineedit_list[i]->save(&settings);
        settings.endGroup();
    }
    count = my_program_container_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("my_program_container%1").arg(i));
        my_program_container_list[i]->save(&settings);
        settings.endGroup();
    }

    count = cpu_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("cpu_chart%1").arg(i));
        cpu_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = ram_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("ram_chart%1").arg(i));
        ram_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = net_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("net_chart%1").arg(i));
        net_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = disk_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("disk_chart%1").arg(i));
        disk_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = pulseaudio_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("pulseaudio_chart%1").arg(i));
        pulseaudio_chart_list[i]->save(&settings);
        settings.endGroup();
    }


    count = visual_cpu_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("visual_cpu_chart%1").arg(i));
        visual_cpu_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = visual_ram_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("visual_ram_chart%1").arg(i));
        visual_ram_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = visual_net_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("visual_net_chart%1").arg(i));
        visual_net_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = visual_disk_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("visual_disk_chart%1").arg(i));
        visual_disk_chart_list[i]->save(&settings);
        settings.endGroup();
    }
    count = visual_pulseaudio_chart_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("visual_pulseaudio_chart%1").arg(i));
        visual_pulseaudio_chart_list[i]->save(&settings);
        settings.endGroup();
    }

    count = m_file_tree_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("file_tree%1").arg(i));
        m_file_tree_list[i]->save(&settings);
        settings.endGroup();
    }
    count = m_file_table_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("file_table%1").arg(i));
        m_file_table_list[i]->save(&settings);
        settings.endGroup();
    }
    count = plugin_root_list.count();
    for (int i = 0; i < count; i++)
    {
        settings.beginGroup(QString("plugin_root%1").arg(i));
        plugin_root_list[i]->save(&settings);
        settings.endGroup();
    }
    //
    settings.syncSecure(from_button);
}
void Desktop_Main::save(bool from_button)
{
    Desktop_Main::save(load_path, from_button);
}
void Desktop_Main::load()
{
    if (My_Linux_Libs::is_root())
    {
        QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("确认配置文件"), "Easy_Desktop警告(Warning):" + tr("当前为root环境,请确认配置文件安全.\n是否读取配置文件:"));
        if (name_ans != QMessageBox::Yes)
        {
            return;
        }
    }

    QString target_path = load_path;

    My_Linux_Libs::expandPath(target_path);

    QSettings settings(target_path, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");

    process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);

    desktop_background->load(&settings);
    experimental_settings->load(&settings);
    setting_widget->Table_Update();
    control_Dock->load(&settings);
    settings.beginGroup("Desktop");
    locking_desktop = settings.value("locking_desktop", false).toBool();
    allow_dock_show = settings.value("allow_dock_show", true).toBool();
    is_towards_up_and_down = settings.value("is_towards_up_and_down", false).toBool();
    control_Dock->setVisible(allow_dock_show);
    *stay_on_top = settings.value("stay_on_top", true).toBool();
    *on_top_time = settings.value("on_top_time", 5000).toInt();
    *keyscan_timer = settings.value("keyscan_timer", 20).toInt();
    *allow_drop = settings.value("allow_drop", true).toBool();
    *save_data_in_tmp = settings.value("save_data_in_tmp", true).toBool();
    *file_open_way_process = settings.value("file_open_way_process", "dde-file-manager -d -o").toString();
    *file_open_path_process = settings.value("file_open_path_process", "dde-file-manager --show-item").toString();
    *file_open_info_process = settings.value("file_open_info_process", "dde-file-manager -p").toString();
    *terminal_process = settings.value("terminal_process", "deepin-terminal -w").toString();
    *compressor_process = settings.value("compressor_process", "deepin-compressor %F compress").toString();
    *compressor_zip_process = settings.value("compressor_zip_process", "deepin-compressor %F compress_to_zip").toString();
    *compressor_7z_process = settings.value("compressor_7z_process", "deepin-compressor %F compress_to_7z").toString();
    *compressor_extract_process = settings.value("compressor_extract_process", "deepin-compressor %F extract").toString();
    *compressor_extract_here_process = settings.value("compressor_extract_here_process", "deepin-compressor %F extract_here").toString();
    *compressor_extract_to_specifypath_process = settings.value("compressor_extract_to_specifypath_process", "deepin-compressor %F extract_to_specifypath").toString();


    *theme_color                    = QColor::fromRgba(settings.value("theme_color"                   , QColor(0, 129, 255, 255)  .rgba() ).toUInt());
    *theme_background_color         = QColor::fromRgba(settings.value("theme_background_color"        , QColor(255, 255, 255, 75) .rgba() ).toUInt());
    *theme_text_color               = QColor::fromRgba(settings.value("theme_text_color"              , QColor(0, 0, 0, 255)      .rgba() ).toUInt());
    *select_text_color              = QColor::fromRgba(settings.value("select_text_color"             , QColor(255, 255, 255, 255).rgba() ).toUInt());
    *disabled_text_color            = QColor::fromRgba(settings.value("disabled_text_color"           , QColor(131, 136, 139, 255).rgba() ).toUInt());
    *checked_icon_path              =                  settings.value("checked_icon_path"             , ":/base/this.svg"                 ).toString();
    *checked_and_selected_icon_path =                  settings.value("checked_and_selected_icon_path", ":/base/this.svg"                 ).toString();
    *radius                         =                  settings.value("radius"                        , 10                                ).toInt();
    *icon_size                      =                  settings.value("icon_size"                     , 20                                ).toInt();
    *separator_color                = QColor::fromRgba(settings.value("separator_color"               ,  QColor(150, 150, 150, 125).rgba()).toUInt());
    *min_width                      =                  settings.value("min_width"                     , 160                               ).toInt();
    *on_blurring_type               =                  settings.value("on_blurring_type"              , 0                                 ).toInt();
    *text_font                      =                  settings.value("text_font"                     , QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont)).value<QFont>();
    *menu_outline_color             = QColor::fromRgba(settings.value("menu_outline_color"            , QColor(120, 120, 120)      .rgba()).toUInt());
    *menu_outline_width             =                  settings.value("menu_outline_width"            , -1                                ).toInt();
    *blur_radius                    =                  settings.value("blur_radius"                   , 4                                 ).toInt();
    *highlight_color                = QColor::fromRgba(settings.value("highlight_color"               , QColor(0, 129, 255, 255)  .rgba() ).toUInt());

    emit keyscan_loaded();
    bool background_playing = settings.value("background_playing", true).toBool();
    bool mouse_moving = settings.value("mouse_moving", true).toBool();
    if (background_playing)
    {
        desktop_background->Play();
    }
    else
    {
        desktop_background->Pause();
    }
    if (mouse_moving)
    {
        desktop_background->Mouse_Play();
    }
    else
    {
        desktop_background->Mouse_Pause();
    }

    Carrier_Registry::instance()->Reset();

    Desktop_NUmber = settings.value("desktop_number", 0).toInt();
    int desktop_core_dock_list_count = desktop_core_dock_list.count();
    for (int i = 0; i < desktop_core_dock_list_count; i++)
    {
        auto *ptr = desktop_core_dock_list[0];
        desktop_core_dock_list.removeAt(0);
        ptr->deleteLater();
    }

    for (int i = 0; i < Desktop_NUmber; i++)
    {
        Basic_Desktop *basic_desktop = new Basic_Desktop(this, desktop_width, desktop_height);
        desktop_core_dock_list << basic_desktop;
    }
    if (desktop_core_dock_list.count() == 0)
    {
        Basic_Desktop *basic_desktop = new Basic_Desktop(this, desktop_width, desktop_height);
        desktop_core_dock_list << basic_desktop;
    }
    now_page = settings.value("now_page", 0).toInt();
    if (now_page < 0)
    {
        now_page = 0;
    }
    if (now_page >= desktop_core_dock_list.count())
    {
        now_page = desktop_core_dock_list.count() - 1;
    }
    Update_Basic_Desktop();
    control_Dock->Update_Widget();
    control_Dock->move(settings.value("control_Dock_pos", control_Dock->pos()).toPoint());
    control_Dock->raise();
    int file_widget_list_count = settings.value("file_widget_list_count", 0).toInt();
    int my_clock_list_count = settings.value("my_clock_list_count", 0).toInt();
    int my_label_list_count = settings.value("my_label_list_count", 0).toInt();
    int my_lineedit_list_count = settings.value("my_lineedit_list_count", 0).toInt();
    int my_plainlineedit_list_count = settings.value("my_plainlineedit_list_count", 0).toInt();
    int my_process_carrier_list_count = settings.value("my_process_carrier_list_count", 0).toInt();
    int self_carrier_list_count = settings.value("self_carrier_list_count", 0).toInt();
    int storage_container_list_count = settings.value("storage_container_list_count", 0).toInt();
    int my_program_container_list_count = settings.value("my_program_container_list_count", 0).toInt();

    int cpu_chart_list_count = settings.value("cpu_chart_list_count", 0).toInt();
    int ram_chart_list_count = settings.value("ram_chart_list_count", 0).toInt();
    int net_chart_list_count = settings.value("net_chart_list_count", 0).toInt();
    int disk_chart_list_count = settings.value("disk_chart_list_count", 0).toInt();
    int pulseaudio_chart_list_count = settings.value("pulseaudio_chart_list_count", 0).toInt();


    int visual_cpu_chart_list_count = settings.value("visual_cpu_chart_list_count", 0).toInt();
    int visual_ram_chart_list_count = settings.value("visual_ram_chart_list_count", 0).toInt();
    int visual_net_chart_list_count = settings.value("visual_net_chart_list_count", 0).toInt();
    int visual_disk_chart_list_count = settings.value("visual_disk_chart_list_count", 0).toInt();
    int visual_pulseaudio_chart_list_count = settings.value("visual_pulseaudio_chart_list_count", 0).toInt();

    int process_widget_list_count = settings.value("process_widget_list_count", 0).toInt();
    int file_tree_list_count = settings.value("file_tree_list_count", 0).toInt();
    int file_table_list_count = settings.value("file_table_list_count", 0).toInt();
    int plugin_root_list_count = settings.value("plugin_root_list_count", 0).toInt();

    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->load(&settings);
    }
    settings.endGroup();
    slider_action->load(&settings);

    file_widget_list.clear();
    my_clock_list.clear();
    my_label_list.clear();
    my_lineedit_list.clear();
    my_plainlineedit_list.clear();
    my_process_carrier_list.clear();
    self_carrier_list.clear();
    storage_container_list.clear();
    my_program_container_list.clear();
    process_widget_list.clear();
    file_tree_list.clear();

    cpu_chart_list.clear();
    ram_chart_list.clear();
    net_chart_list.clear();
    disk_chart_list.clear();
    pulseaudio_chart_list.clear();


    visual_cpu_chart_list.clear();
    visual_ram_chart_list.clear();
    visual_net_chart_list.clear();
    visual_disk_chart_list.clear();
    visual_pulseaudio_chart_list.clear();

    plugin_root_list.clear();

    auto restore_carrier = [](Basic_Widget *widget) -> bool
    {
        if (!widget)
        {
            return false;
        }
        if (widget->current_carrier < 0)
        {
            return false;
        }
        int target_id = widget->current_carrier;
        widget->current_carrier = -1;
        widget->in_carrier = false;
        Container *c = Carrier_Registry::instance()->Get(target_id);
        if (c)
        {
            int target_page_idx = widget->saved_carrier_page;
            if (target_page_idx < 0 || target_page_idx >= c->page_count())
            {
                target_page_idx = c->current_page();
            }
            QWidget *target_page = c->page_widget(target_page_idx);
            if (target_page)
            {
                QPoint saved_pos = widget->pos();
                widget->setParent(target_page);
                widget->in_carrier = true;
                widget->current_carrier = target_id;
                widget->move(saved_pos);
                
                c->rebind_widget_context(widget);

                Carrier_Geometry_Host *new_host = c->container_geometry_host();
                Carrier_Geometry_Host *old_host = widget->geometry_host();
                if (old_host != nullptr && old_host != new_host)
                {
                    old_host->unregister_widget(widget);
                }
                if (new_host)
                {
                    widget->set_geometry_host(new_host);
                    new_host->register_widget(widget, target_page_idx);
                }
                return true;
            }
        }
        return false;
    };

    // ===== 阶段 A1：创建并 load 顶层 Self_Carrier（仅 load，不 restore、不 show） =====
    for (int i = 0; i < self_carrier_list_count; i++)
    {
        Self_Carrier *self_carrier = new Self_Carrier(desktop_core_dock_list[now_page]);
        self_carrier->move(0, 0);
        configure_self_carrier(self_carrier, &now_page, &Desktop_NUmber,
                               reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list), nullptr);
        self_carrier_list.append(self_carrier);
        self_carrier->my_self_carrier_list = &self_carrier_list;

        settings.beginGroup(QString("self_carrier%1").arg(i));
        self_carrier->load(&settings);
        settings.endGroup();
    }
    // ===== 阶段 A2：创建并 load Storage_Container（会创建 inner_carrier 并加入 self_carrier_list） =====
    for (int i = 0; i < storage_container_list_count; i++)
    {
        Storage_Container *sc = new Storage_Container(desktop_core_dock_list[now_page]);
        sc->set_now_page(&now_page);
        sc->set_desktop_number(&Desktop_NUmber);
        sc->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        sc->move(0, 0);
        storage_container_list.append(sc);
        sc->my_storage_container_list = &storage_container_list;
        sc->set_configure_carrier_func([this, sc](Storage_Container *, Self_Carrier *carrier)
        {
            configure_self_carrier(carrier, &now_page, &Desktop_NUmber,
                                   reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list), sc);
            self_carrier_list.append(carrier);
            carrier->my_self_carrier_list = &self_carrier_list;
        });
        sc->create_inner_carrier();
        settings.beginGroup(QString("storage_container%1").arg(i));
        sc->load(&settings);
        settings.endGroup();
    }
    // ===== 阶段 A3：创建并 load My_Process_Carrier =====
    for (int i = 0; i < my_process_carrier_list_count; i++)
    {
        My_Process_Carrier *my_process_Carrier = new My_Process_Carrier(desktop_core_dock_list[now_page]);
        my_process_Carrier->set_now_page(&now_page);
        my_process_Carrier->set_desktop_number(&Desktop_NUmber);
        my_process_Carrier->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_process_Carrier->process_widget_p = &process_widget_p;
        my_process_Carrier->move(0, 0);
        my_process_carrier_list.append(my_process_Carrier);
        my_process_Carrier->my_process_carrier_list = &my_process_carrier_list;
        my_process_Carrier->process_widget_list = &process_widget_list;
        my_process_Carrier->file_widget_list = &file_widget_list;
        my_process_Carrier->m_allow_drop = allow_drop;
        my_process_Carrier->file_open_way_process = file_open_way_process;
        my_process_Carrier->file_open_info_process = file_open_info_process;
        my_process_Carrier->file_open_path_process = file_open_path_process;
        my_process_Carrier->terminal_process = terminal_process;

        my_process_Carrier->set_drop_files_func([this](QWidget *p, const QStringList &fs, QPoint pos,
                                      int *cp, int *cn, QList<QWidget *> *cl, int to_carrier_id)
        {
            create_file_widgets_at(p, fs, pos, cp, cn, cl, to_carrier_id);
        });

        settings.beginGroup(QString("my_process_carrier%1").arg(i));
        my_process_Carrier->load(&settings);
        settings.endGroup();
    }

    // ===== 阶段 B：所有载体已创建并 load 完毕，统一 restore_carrier 完成嵌套 =====
    auto restore_and_show_carrier = [&](Basic_Widget *w)
    {
        if (w == nullptr)
        {
            return;
        }
        bool restored = restore_carrier(w);
        w->show();
        if (geometry_host != nullptr && !restored)
        {
            int page = widget_page(w);
            if (page < 0)
            {
                page = now_page;
            }
            if (w->geometry_host() == nullptr)
            {
                geometry_host->register_widget(w, page);
            }
        }
    };
    for (Self_Carrier *sc : self_carrier_list)
    {
        restore_and_show_carrier(sc);
    }
    for (Storage_Container *sc : storage_container_list)
    {
        restore_and_show_carrier(sc);
    }
    for (My_Process_Carrier *c : my_process_carrier_list)
    {
        restore_and_show_carrier(c);
    }

    for (int i = 0; i < my_clock_list_count; i++)
    {
        My_Clock *my_clock = new My_Clock(desktop_core_dock_list[now_page]);
        my_clock->set_now_page(&now_page);
        my_clock->set_desktop_number(&Desktop_NUmber);
        my_clock->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_clock->move(0, 0);
        my_clock_list.append(my_clock);
        my_clock->my_clock_list = &my_clock_list;
        settings.beginGroup(QString("my_clock%1").arg(i));
        my_clock->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_clock);
        my_clock->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_clock, now_page);
        }
    }
    for (int i = 0; i < my_lineedit_list_count; i++)
    {
        My_LineEdit *my_lineedit = new My_LineEdit(desktop_core_dock_list[now_page]);
        my_lineedit->set_now_page(&now_page);
        my_lineedit->set_desktop_number(&Desktop_NUmber);
        my_lineedit->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_lineedit->move(0, 0);
        my_lineedit_list.append(my_lineedit);
        my_lineedit->my_lineedit_list = &my_lineedit_list;
        settings.beginGroup(QString("my_lineedit%1").arg(i));
        my_lineedit->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_lineedit);
        my_lineedit->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_lineedit, now_page);
        }
    }
    for (int i = 0; i < my_plainlineedit_list_count; i++)
    {
        My_PlainLineEdit *my_lineedit = new My_PlainLineEdit(desktop_core_dock_list[now_page]);
        my_lineedit->set_now_page(&now_page);
        my_lineedit->set_desktop_number(&Desktop_NUmber);
        my_lineedit->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_lineedit->move(0, 0);
        my_plainlineedit_list.append(my_lineedit);
        my_lineedit->my_lineedit_list = &my_plainlineedit_list;
        settings.beginGroup(QString("my_plainlineedit%1").arg(i));
        my_lineedit->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_lineedit);
        my_lineedit->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_lineedit, now_page);
        }
    }
    for (int i = 0; i < my_label_list_count; i++)
    {
        My_Label *my_label = new My_Label(desktop_core_dock_list[now_page]);
        my_label->set_now_page(&now_page);
        my_label->set_desktop_number(&Desktop_NUmber);
        my_label->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_label->move(0, 0);
        my_label_list.append(my_label);
        my_label->my_label_list = &my_label_list;
        settings.beginGroup(QString("my_label%1").arg(i));
        my_label->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_label);
        my_label->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_label, now_page);
        }
    }
    for (int i = 0; i < my_program_container_list_count; i++)
    {
        My_Program_Container *my_program_Carrier = new My_Program_Container(desktop_core_dock_list[now_page]);
        my_program_Carrier->set_now_page(&now_page);
        my_program_Carrier->set_desktop_number(&Desktop_NUmber);
        my_program_Carrier->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_program_Carrier->move(0, 0);
        my_program_container_list.append(my_program_Carrier);
        my_program_Carrier->my_program_container_list = &my_program_container_list;
        settings.beginGroup(QString("my_program_container%1").arg(i));
        my_program_Carrier->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_program_Carrier);
        my_program_Carrier->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_program_Carrier, now_page);
        }
    }
    for (int i = 0; i < process_widget_list_count; i++)
    {
        Process_Widget *my_process = new Process_Widget(desktop_core_dock_list[now_page]);
        my_process->connect(my_process, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (my_process->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *selected_widget : selected_now)
                {
                    if (my_process == selected_widget)
                    {
                        continue;
                    }
                    if (Process_Widget *ptr = qobject_cast<Process_Widget *>(selected_widget))
                    {
                        ptr_list << ptr;
                    }
                }
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, my_process);
            }
            else
            {
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, my_process);
            }
        });
        my_process->connect(my_process, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = my_process->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(my_process, 4))
            {
                m_global_pos = my_process->mapTo(ptr, QPoint(0, 0));
            }
            if (my_process->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(my_process, 3))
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
                                pw->setParent(desktop_core_dock_list[now_page]);
                                pw->set_now_page(&now_page);
                                pw->set_desktop_number(&Desktop_NUmber);
                                pw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                                if (pw->is_select())
                                {
                                    add_selected(pw);
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                my_process->in_carrier = false;
                my_process->current_carrier = -1;
                my_process->setParent(desktop_core_dock_list[now_page]);
                my_process->set_now_page(&now_page);
                my_process->set_desktop_number(&Desktop_NUmber);
                my_process->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                my_process->move(m_global_pos);
                my_process->show();
            }
        });
        my_process->connect(my_process, &Process_Widget::clean_Moving_List, this, [=]
        {
            process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });
        my_process->set_now_page(&now_page);
        my_process->set_desktop_number(&Desktop_NUmber);
        my_process->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_process->move(0, 0);
        process_widget_list.append(my_process);
        my_process->process_widget_list = &process_widget_list;
        settings.beginGroup(QString("process_widget%1").arg(i));
        my_process->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_process);
        my_process->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_process, now_page);
        }
    }
    for (int i = 0; i < file_widget_list_count; i++)
    {
        File_Widget *my_file = new File_Widget(desktop_core_dock_list[now_page]);
        my_file->connect(my_file, &Process_Widget::set_to_Carrier_Sig, this, [=]
        {
            if (my_file->is_select())
            {
                QList<Process_Widget *> ptr_list = {};
                const QList<Basic_Widget *> &selected_now = Select_Sender::instance()->Get_Selected_List();
                for (Basic_Widget *selected_widget : selected_now)
                {
                    if (my_file == selected_widget)
                    {
                        continue;
                    }
                    if (Process_Widget *ptr = qobject_cast<Process_Widget *>(selected_widget))
                    {
                        ptr_list << ptr;
                    }
                }
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>(ptr_list, my_file);
            }
            else
            {
                process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, my_file);
            }
        });
        my_file->connect(my_file, &Process_Widget::move_To_Desktop_Sig, this, [=]
        {
            QPoint m_origin_pos = my_file->pos();
            QPoint m_global_pos = m_origin_pos;
            if (QWidget *ptr = get_N_parentWidget(my_file, 4))
            {
                m_global_pos = my_file->mapTo(ptr, QPoint(0, 0));
            }
            if (my_file->is_select())
            {
                QPoint m_delta_pos = m_global_pos - m_origin_pos;
                if (QWidget *ptr = get_N_parentWidget(my_file, 3))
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
                                pw->setParent(desktop_core_dock_list[now_page]);
                                pw->set_now_page(&now_page);
                                pw->set_desktop_number(&Desktop_NUmber);
                                pw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                                pw->move(prev_pos + m_delta_pos);
                                pw->show();
                                carrier_ptr->remove_selected(pw);
                                if (pw->is_select())
                                {
                                    add_selected(pw);
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                my_file->in_carrier = false;
                my_file->current_carrier = -1;
                my_file->setParent(desktop_core_dock_list[now_page]);
                my_file->set_now_page(&now_page);
                my_file->set_desktop_number(&Desktop_NUmber);
                my_file->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
                my_file->move(m_global_pos);
                my_file->show();
            }
        });
        my_file->connect(my_file, &Process_Widget::clean_Moving_List, this, [=]
        {
            process_widget_p = QPair<QList<Process_Widget *>, Process_Widget *>({}, nullptr);
        });
        my_file->set_now_page(&now_page);
        my_file->set_desktop_number(&Desktop_NUmber);
        my_file->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        my_file->move(0, 0);
        file_widget_list.append(my_file);
        my_file->file_widget_list = &file_widget_list;
        my_file->file_open_way_process = file_open_way_process;
        my_file->file_open_info_process = file_open_info_process;
        my_file->file_open_path_process = file_open_path_process;
        my_file->terminal_process = terminal_process;
        settings.beginGroup(QString("file_widget%1").arg(i));
        my_file->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(my_file);
        my_file->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(my_file, now_page);
        }
    }

    for (int i = 0; i < cpu_chart_list_count; i++)
    {
        Visual_CPU_Chart *cpu_chart = new Visual_CPU_Chart(desktop_core_dock_list[now_page], true);
        cpu_chart->set_now_page(&now_page);
        cpu_chart->set_desktop_number(&Desktop_NUmber);
        cpu_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        cpu_chart->move(0, 0);
        cpu_chart_list.append(cpu_chart);
        cpu_chart->visual_cpu_chart_list = &cpu_chart_list;
        settings.beginGroup(QString("cpu_chart%1").arg(i));
        cpu_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(cpu_chart);
        cpu_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(cpu_chart, now_page);
        }
    }
    for (int i = 0; i < ram_chart_list_count; i++)
    {
        Visual_RAM_Chart *ram_chart = new Visual_RAM_Chart(desktop_core_dock_list[now_page], true);
        ram_chart->set_now_page(&now_page);
        ram_chart->set_desktop_number(&Desktop_NUmber);
        ram_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        ram_chart->move(0, 0);
        ram_chart_list.append(ram_chart);
        ram_chart->visual_ram_chart_list = &ram_chart_list;
        settings.beginGroup(QString("ram_chart%1").arg(i));
        ram_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(ram_chart);
        ram_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(ram_chart, now_page);
        }
    }
    for (int i = 0; i < net_chart_list_count; i++)
    {
        Visual_NET_Chart *net_chart = new Visual_NET_Chart(desktop_core_dock_list[now_page], true);
        net_chart->set_now_page(&now_page);
        net_chart->set_desktop_number(&Desktop_NUmber);
        net_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        net_chart->move(0, 0);
        net_chart_list.append(net_chart);
        net_chart->visual_net_chart_list = &net_chart_list;
        settings.beginGroup(QString("net_chart%1").arg(i));
        net_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(net_chart);
        net_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(net_chart, now_page);
        }
    }
    for (int i = 0; i < disk_chart_list_count; i++)
    {
        Visual_DISK_Chart *disk_chart = new Visual_DISK_Chart(desktop_core_dock_list[now_page], true);
        disk_chart->set_now_page(&now_page);
        disk_chart->set_desktop_number(&Desktop_NUmber);
        disk_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        disk_chart->move(0, 0);
        disk_chart_list.append(disk_chart);
        disk_chart->visual_disk_chart_list = &disk_chart_list;
        settings.beginGroup(QString("disk_chart%1").arg(i));
        disk_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(disk_chart);
        disk_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(disk_chart, now_page);
        }
    }
    for (int i = 0; i < pulseaudio_chart_list_count; i++)
    {
        Visual_PulseAudio_Chart *pulseaudio_chart = new Visual_PulseAudio_Chart(desktop_core_dock_list[now_page], true);
        pulseaudio_chart->set_now_page(&now_page);
        pulseaudio_chart->set_desktop_number(&Desktop_NUmber);
        pulseaudio_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        pulseaudio_chart->move(0, 0);
        pulseaudio_chart_list.append(pulseaudio_chart);
        pulseaudio_chart->visual_pulseaudio_chart_list = &pulseaudio_chart_list;
        settings.beginGroup(QString("pulseaudio_chart%1").arg(i));
        pulseaudio_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(pulseaudio_chart);
        pulseaudio_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(pulseaudio_chart, now_page);
        }
    }


    for (int i = 0; i < visual_cpu_chart_list_count; i++)
    {
        Visual_CPU_Chart *cpu_chart = new Visual_CPU_Chart(desktop_core_dock_list[now_page]);
        cpu_chart->set_now_page(&now_page);
        cpu_chart->set_desktop_number(&Desktop_NUmber);
        cpu_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        cpu_chart->move(0, 0);
        visual_cpu_chart_list.append(cpu_chart);
        cpu_chart->visual_cpu_chart_list = &visual_cpu_chart_list;
        settings.beginGroup(QString("visual_cpu_chart%1").arg(i));
        cpu_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(cpu_chart);
        cpu_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(cpu_chart, now_page);
        }
    }
    for (int i = 0; i < visual_ram_chart_list_count; i++)
    {
        Visual_RAM_Chart *ram_chart = new Visual_RAM_Chart(desktop_core_dock_list[now_page]);
        ram_chart->set_now_page(&now_page);
        ram_chart->set_desktop_number(&Desktop_NUmber);
        ram_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        ram_chart->move(0, 0);
        visual_ram_chart_list.append(ram_chart);
        ram_chart->visual_ram_chart_list = &visual_ram_chart_list;
        settings.beginGroup(QString("visual_ram_chart%1").arg(i));
        ram_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(ram_chart);
        ram_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(ram_chart, now_page);
        }
    }
    for (int i = 0; i < visual_net_chart_list_count; i++)
    {
        Visual_NET_Chart *net_chart = new Visual_NET_Chart(desktop_core_dock_list[now_page]);
        net_chart->set_now_page(&now_page);
        net_chart->set_desktop_number(&Desktop_NUmber);
        net_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        net_chart->move(0, 0);
        visual_net_chart_list.append(net_chart);
        net_chart->visual_net_chart_list = &visual_net_chart_list;
        settings.beginGroup(QString("visual_net_chart%1").arg(i));
        net_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(net_chart);
        net_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(net_chart, now_page);
        }
    }
    for (int i = 0; i < visual_disk_chart_list_count; i++)
    {
        Visual_DISK_Chart *disk_chart = new Visual_DISK_Chart(desktop_core_dock_list[now_page]);
        disk_chart->set_now_page(&now_page);
        disk_chart->set_desktop_number(&Desktop_NUmber);
        disk_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        disk_chart->move(0, 0);
        visual_disk_chart_list.append(disk_chart);
        disk_chart->visual_disk_chart_list = &visual_disk_chart_list;
        settings.beginGroup(QString("visual_disk_chart%1").arg(i));
        disk_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(disk_chart);
        disk_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(disk_chart, now_page);
        }
    }
    for (int i = 0; i < visual_pulseaudio_chart_list_count; i++)
    {
        Visual_PulseAudio_Chart *pulseaudio_chart = new Visual_PulseAudio_Chart(desktop_core_dock_list[now_page]);
        pulseaudio_chart->set_now_page(&now_page);
        pulseaudio_chart->set_desktop_number(&Desktop_NUmber);
        pulseaudio_chart->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        pulseaudio_chart->move(0, 0);
        visual_pulseaudio_chart_list.append(pulseaudio_chart);
        pulseaudio_chart->visual_pulseaudio_chart_list = &visual_pulseaudio_chart_list;
        settings.beginGroup(QString("visual_pulseaudio_chart%1").arg(i));
        pulseaudio_chart->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(pulseaudio_chart);
        pulseaudio_chart->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(pulseaudio_chart, now_page);
        }
    }

    for (int i = 0; i < file_tree_list_count; i++)
    {
        File_Tree *file_tree = new File_Tree(desktop_core_dock_list[now_page], true);
        file_tree->set_now_page(&now_page);
        file_tree->set_desktop_number(&Desktop_NUmber);
        file_tree->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        file_tree->move(0, 0);
        file_tree_list.append(file_tree);
        file_tree->file_tree_list = &file_tree_list;
        file_tree->file_open_way_process = file_open_way_process;
        file_tree->file_open_info_process = file_open_info_process;
        file_tree->file_open_path_process = file_open_path_process;
        file_tree->terminal_process = terminal_process;
        file_tree->compressor_process = compressor_process;
        file_tree->compressor_zip_process = compressor_zip_process;
        file_tree->compressor_7z_process = compressor_7z_process;
        file_tree->compressor_extract_process                = compressor_extract_process               ;
        file_tree->compressor_extract_here_process           = compressor_extract_here_process          ;
        file_tree->compressor_extract_to_specifypath_process = compressor_extract_to_specifypath_process;
        file_tree->m_allow_drop = allow_drop;
        file_tree->first_set_preview_pos();
        file_tree->update_style(  theme_color
                                , theme_background_color
                                , theme_text_color
                                , select_text_color
                                , disabled_text_color
                                , checked_icon_path
                                , checked_and_selected_icon_path
                                , radius
                                , icon_size
                                , separator_color
                                , min_width
                                , on_blurring_type
                                , text_font
                                , menu_outline_color
                                , menu_outline_width
                                , blur_radius
                                , highlight_color
                                  );
        settings.beginGroup(QString("file_tree%1").arg(i));
        file_tree->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(file_tree);
        file_tree->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(file_tree, now_page);
        }

        Preview_File_Widget *pfw = file_tree->get_preview_file_widget();
        if (pfw)
        {
            pfw->set_now_page(&now_page);
            pfw->set_desktop_number(&Desktop_NUmber);
            pfw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
            QWidget *target_page = file_tree->parentWidget();
            if (pfw->current_carrier >= 0)
            {
                Container *c = Carrier_Registry::instance()->Get(pfw->current_carrier);
                if (c)
                {
                    int target_page_idx = pfw->saved_carrier_page;
                    if (target_page_idx < 0 || target_page_idx >= c->page_count()) target_page_idx = c->current_page();
                    target_page = c->page_widget(target_page_idx);
                }
            }
            if (target_page && pfw->parentWidget() != target_page)
            {
                pfw->setParent(target_page);
                int ft_page = this->widget_page(file_tree);
                if (geometry_host != nullptr) geometry_host->register_widget(pfw, ft_page >= 0 ? ft_page : now_page);
            }
            if (pfw->parentWidget() == nullptr) pfw->setParent(desktop_core_dock_list[now_page]);
            if (file_tree->is_preview_action_checked())
            {
                pfw->show();
                pfw->raise();
            }
            else
            {
                pfw->hide();
            }
        }
    }
    for (int i = 0; i < file_table_list_count; i++)
    {
        File_Tree *file_table = new File_Tree(desktop_core_dock_list[now_page], false);
        file_table->set_now_page(&now_page);
        file_table->set_desktop_number(&Desktop_NUmber);
        file_table->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
        file_table->move(0, 0);
        file_tree_list.append(file_table);
        file_table->file_tree_list = &file_tree_list;
        file_table->file_open_way_process = file_open_way_process;
        file_table->file_open_info_process = file_open_info_process;
        file_table->file_open_path_process = file_open_path_process;
        file_table->terminal_process = terminal_process;
        file_table->compressor_process = compressor_process;
        file_table->compressor_zip_process = compressor_zip_process;
        file_table->compressor_7z_process = compressor_7z_process;
        file_table->compressor_extract_process                = compressor_extract_process               ;
        file_table->compressor_extract_here_process           = compressor_extract_here_process          ;
        file_table->compressor_extract_to_specifypath_process = compressor_extract_to_specifypath_process;
        file_table->m_allow_drop = allow_drop;
        file_table->first_set_preview_pos();
        file_table->update_style(  theme_color
                                 , theme_background_color
                                 , theme_text_color
                                 , select_text_color
                                 , disabled_text_color
                                 , checked_icon_path
                                 , checked_and_selected_icon_path
                                 , radius
                                 , icon_size
                                 , separator_color
                                 , min_width
                                 , on_blurring_type
                                 , text_font
                                 , menu_outline_color
                                 , menu_outline_width
                                 , blur_radius
                                 , highlight_color
                                   );
        settings.beginGroup(QString("file_table%1").arg(i));
        file_table->load(&settings);
        settings.endGroup();
        bool restored = restore_carrier(file_table);
        file_table->show();

        if (!restored && geometry_host != nullptr)
        {
            geometry_host->register_widget(file_table, now_page);
        }

        Preview_File_Widget *pfw = file_table->get_preview_file_widget();
        if (pfw)
        {
            pfw->set_now_page(&now_page);
            pfw->set_desktop_number(&Desktop_NUmber);
            pfw->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
            QWidget *target_page = file_table->parentWidget();
            if (pfw->current_carrier >= 0)
            {
                Container *c = Carrier_Registry::instance()->Get(pfw->current_carrier);
                if (c)
                {
                    int target_page_idx = pfw->saved_carrier_page;
                    if (target_page_idx < 0 || target_page_idx >= c->page_count()) target_page_idx = c->current_page();
                    target_page = c->page_widget(target_page_idx);
                }
            }
            if (target_page && pfw->parentWidget() != target_page)
            {
                pfw->setParent(target_page);
                int ft_page = this->widget_page(file_table);
                if (geometry_host != nullptr) geometry_host->register_widget(pfw, ft_page >= 0 ? ft_page : now_page);
            }
            if (pfw->parentWidget() == nullptr) pfw->setParent(desktop_core_dock_list[now_page]);
            if (file_table->is_preview_action_checked())
            {
                pfw->show();
                pfw->raise();
            }
            else
            {
                pfw->hide();
            }
        }
    }
    for (int i = 0; i < plugin_root_list_count; i++)
    {
     Plugin_Root *plugin_widget = new Plugin_Root(desktop_core_dock_list[now_page]);
     plugin_widget->set_now_page(&now_page);
     plugin_widget->set_desktop_number(&Desktop_NUmber);
     plugin_widget->set_basic_list(reinterpret_cast<QList<QWidget *> *>(&desktop_core_dock_list));
     plugin_widget->set_root_pos(QPoint(0, 0));
     plugin_widget->call_update_plugin_carrier();
     plugin_root_list.append(plugin_widget);
     plugin_widget->plugin_root_list = &plugin_root_list;
     settings.beginGroup(QString("plugin_root%1").arg(i));
     plugin_widget->load(&settings);
     settings.endGroup();
     QWidget *plugin_target_page = plugin_widget->get_desktop_parent();
     auto fix_plugin_carrier = [this, plugin_target_page, plugin_widget](Basic_Widget *carrier) {
         if (!carrier) return;
         QWidget *target = plugin_target_page;
         if (carrier->current_carrier >= 0)
         {
             Container *c = Carrier_Registry::instance()->Get(carrier->current_carrier);
             if (c)
             {
                 int idx = carrier->saved_carrier_page;
                 if (idx < 0 || idx >= c->page_count()) idx = c->current_page();
                 target = c->page_widget(idx);
             }
         }
         if (target && carrier->parentWidget() != target)
         {
             carrier->setParent(target);
             int pw_page = this->widget_page(plugin_widget->item_carrier);
             if (geometry_host != nullptr) geometry_host->register_widget(carrier, pw_page >= 0 ? pw_page : this->now_page);
         }
     };
     fix_plugin_carrier(plugin_widget->item_carrier);
     fix_plugin_carrier(plugin_widget->tips_carrier);
     fix_plugin_carrier(plugin_widget->popup_carrier);
    }
    update_style_for_plugin();

    Trans_Sender::Trans_All();

    if (geometry_plugin_root != nullptr)
    {
        geometry_plugin_root->notify_trans_update();
    }
}
