#include "core/easy_desktop_version.h"
#include "plugin_widget.h"

#include "core/module/plugincontroller.h"
#ifdef USE_DTK
#include "core/module/plugincontroller_v_2_0_0.h"
#endif

#include "core/tools/trans/trans_sender.h"

#include "dialog/two_int_dialog.h"

#include <QContextMenuEvent>
#include <QFileDialog>
#include "core/tools/my_x11_libs.h"
#include "core/tools/my_linux_libs.h"
#include "core/style/menustyle.h"

#include "core/libraryload/loader_include.hpp"

#include <QMessageBox>

namespace CarrierType
{
    const int Unknown = 0;
    const int Plugin_Item = 1;
    const int Plugin_Popup = 2;
    const int Plugin_Tips = 3;
}
static Dock::Position intToPosition(int pos)
{
    switch (pos)
    {
        case 0: return Dock::Position::Top;
        case 1: return Dock::Position::Right;
        case 2: return Dock::Position::Bottom;
        case 3: return Dock::Position::Left;
        default: return Dock::Position::Top;
    }
}

Plugin_Root::Plugin_Root(QWidget *parent)
    :QObject(parent)
{
    desktop_parent = parent;
    item_carrier = new Plugin_Item_Widget(nullptr, this);
    tips_carrier = new Plugin_Widget(nullptr, this, CarrierType::Plugin_Tips);
    popup_carrier = new Plugin_Widget(nullptr, this, CarrierType::Plugin_Popup);
    connect(item_carrier, &Plugin_Item_Widget::real_close_event, this, [=]
    {
        close_plugin(true);
    });
    connect(item_carrier, &Plugin_Item_Widget::Released, this, [=]
    {
        if (will_fully_remove) return;
        if (popup_always_show || popup_carrier->isHidden())
        {
            if (plugin_disabled) return;
            if (isV_2_0_0_Plugin())
            {
#ifdef USE_DTK
                PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
                if (plugin_interface)
                {
                    plugin_controller_V_2_0_0->itemUpdate(plugin_interface, plugin_itemKey);
                }
#endif
            }
            else
            {
                PluginsItemInterface *plugin_interface = this->get_interface();
                if (plugin_interface)
                {
                    plugin_controller->itemUpdate(plugin_interface, plugin_itemKey);
                }
            }
            popup_carrier->call_to_show();
        }
        else
        {
            popup_carrier->hide();
        }
    });
    connect(item_carrier, &Plugin_Item_Widget::Hover, this, [=]
    {
        if (will_fully_remove) return;
        if (plugin_disabled) return;
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                plugin_controller_V_2_0_0->itemUpdate(plugin_interface, plugin_itemKey);
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface)
            {
                plugin_controller->itemUpdate(plugin_interface, plugin_itemKey);
            }
        }
        tips_carrier->call_to_show();
    });
    connect(item_carrier, &Plugin_Item_Widget::Hover_end, this, [=]
    {
        if (will_fully_remove) return;
        if (plugin_disabled) return;
        if (!tips_always_show)
        {
            tips_carrier->hide();
        }
    });
    connect(item_carrier, &Plugin_Item_Widget::Call_X11_Raise, this, [=]{My_X11_Libs::X11_Raise();});
    connect(item_carrier, &Plugin_Item_Widget::extra_menu_call, this, [=](QString menuId, bool checked)
    {
        if (will_fully_remove) return;
        if (plugin_disabled) return;
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                plugin_interface->invokedMenuItem(plugin_itemKey, menuId, checked);
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface)
            {
                plugin_interface->invokedMenuItem(plugin_itemKey, menuId, checked);
            }
        }
    });
    connect(item_carrier, &Basic_Widget::close_signals, this, [=]
    {
        close_plugin();
    });
    connect(update_sender, &P_Sender::sig_Send, this, [=]
    {
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                this->item_carrier->plugin_carrier_update(plugin_interface);
                this->popup_carrier->plugin_carrier_update(plugin_interface);
                this->tips_carrier->plugin_carrier_update(plugin_interface);
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface)
            {
                this->item_carrier->plugin_carrier_update(plugin_interface);
                this->popup_carrier->plugin_carrier_update(plugin_interface);
                this->tips_carrier->plugin_carrier_update(plugin_interface);
            }
        }
    });
    connect(send_data_sender, &P_Sender::sig_Send, this, [=]
    {
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                this->item_carrier->plugin_carrier_sending_data(plugin_interface);
                this->popup_carrier->plugin_carrier_sending_data(plugin_interface);
                this->tips_carrier->plugin_carrier_sending_data(plugin_interface);
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface)
            {
                this->item_carrier->plugin_carrier_sending_data(plugin_interface);
                this->popup_carrier->plugin_carrier_sending_data(plugin_interface);
                this->tips_carrier->plugin_carrier_sending_data(plugin_interface);
            }
        }
    });
    plugin_controller = new PluginController(this, this);
#ifdef USE_DTK
    plugin_controller_V_2_0_0 = new PluginController_V_2_0_0(this, this);
#endif

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface && is_Ext_plugin())
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 2})
                {
                    plugin_interface->Trans_Update();
                }
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface && is_Ext_plugin())
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 2})
                {
                    plugin_interface->Trans_Update();
                }
            }
        }
    });

    connect(loader_seek_sender, &P_Sender::sig_Send_Data, this, [this](QVariant var)
    {
        if (!var.canConvert<QString>())
        {
            loader_recive_sender->Send_Ptr(nullptr);
            return;
        }
        QString loader_name = var.toString();
        if (loader_name == "Alsa_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Alsa_Loader_Interface *>(Alsa_Loader::instance()));
            return;
        }
        else if (loader_name == "Archive_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Archive_Loader_Interface *>(Archive_Loader::instance()));
            return;
        }
        else if (loader_name == "Cairo_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Cairo_Loader_Interface *>(Cairo_Loader::instance()));
            return;
        }
        else if (loader_name == "Ffmpeg_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Ffmpeg_Loader_Interface *>(Ffmpeg_Loader::instance()));
            return;
        }
        else if (loader_name == "Glib_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Glib_Loader_Interface *>(Glib_Loader::instance()));
            return;
        }
        else if (loader_name == "KF5_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<KF5_Loader_Interface *>(KF5_Loader::instance()));
            return;
        }
        else if (loader_name == "Multimedia_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Multimedia_Loader_Interface *>(Multimedia_Loader::instance()));
            return;
        }
        else if (loader_name == "Poppler_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Poppler_Loader_Interface *>(Poppler_Loader::instance()));
            return;
        }
        else if (loader_name == "Pulse_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Pulse_Loader_Interface *>(Pulse_Loader::instance()));
            return;
        }
        else if (loader_name == "Dbus_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QDbus_Loader_Interface *>(QDbus_Loader::instance()));
            return;
        }
        else if (loader_name == "QNetwork_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QNetwork_Loader_Interface *>(QNetwork_Loader::instance()));
            return;
        }
        else if (loader_name == "QPdf_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QPdf_Loader_Interface *>(QPdf_Loader::instance()));
            return;
        }
        else if (loader_name == "QSvg_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QSvg_Loader_Interface *>(QSvg_Loader::instance()));
            return;
        }
        else if (loader_name == "Rsvg_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Rsvg_Loader_Interface *>(Rsvg_Loader::instance()));
            return;
        }
        else if (loader_name == "X11_Loader")
        {
            if (!My_X11_Libs::isAvailable())
            {
                loader_recive_sender->Send_Ptr(nullptr);
                return;
            }
            loader_recive_sender->Send_Ptr(static_cast<X11_Loader_Interface *>(X11_Loader::instance()));
            return;
        }
        else if (loader_name == "Wayland_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Wayland_Loader_Interface *>(Wayland_Loader::instance()));
            return;
        }
        loader_recive_sender->Send_Ptr(nullptr);
    });
}
void Plugin_Root::click_call()
{
    if (will_fully_remove) return;
    if (plugin_disabled) return;
    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface)
        {
            QString command = plugin_interface->itemCommand(plugin_itemKey);
            if (command.isNull() || command.isEmpty()) return;
            My_Linux_Libs::make_command(QString(), command);
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface)
        {
            QString command = plugin_interface->itemCommand(plugin_itemKey);
            if (command.isNull() || command.isEmpty()) return;
            My_Linux_Libs::make_command(QString(), command);
        }
    }
}
void Plugin_Root::update_plugin()
{
    if (has_been_closed) return;
    if (will_fully_remove) return;
    if (plugin_disabled) return;
    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface)
        {
            plugin_controller_V_2_0_0->itemUpdate(plugin_interface, plugin_itemKey);
            plugin_interface->positionChanged(intToPosition(plugin_position));
            this->item_carrier->plugin_carrier_sending_data(plugin_interface);
            this->popup_carrier->plugin_carrier_sending_data(plugin_interface);
            this->tips_carrier->plugin_carrier_sending_data(plugin_interface);
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface)
        {
            plugin_controller->itemUpdate(plugin_interface, plugin_itemKey);
            plugin_interface->positionChanged(intToPosition(plugin_position));
            this->item_carrier->plugin_carrier_sending_data(plugin_interface);
            this->popup_carrier->plugin_carrier_sending_data(plugin_interface);
            this->tips_carrier->plugin_carrier_sending_data(plugin_interface);
        }
    }
}
void Plugin_Root::update_plugin(PluginsItemInterface * const itemInter, const QString &itemKey)
{
    auto m_item_widget = itemInter->itemWidget(itemKey);
    if (m_item_widget != item_widget)
    {
        item_widget = m_item_widget;
        item_carrier->remove_widget();
        item_carrier->set_widget(item_widget);
    }
    if (item_widget)
    {
        item_widget->setStyleSheet(style_sheet);
        item_widget->update();
        item_widget->show();
    }
    item_carrier->call_to_show();

    auto m_tips_widget = itemInter->itemTipsWidget(itemKey);
    if (m_tips_widget != tips_widget)
    {
        tips_widget = m_tips_widget;
        tips_carrier->remove_widget();
        tips_carrier->set_widget(tips_widget);
    }
    if (tips_widget)
    {
        tips_widget->setStyleSheet(style_sheet);
        tips_widget->update();
        tips_widget->show();
    }
    if (tips_always_show) tips_carrier->call_to_show();

    auto m_popup_widget = itemInter->itemPopupApplet(itemKey);
    if (m_popup_widget != popup_widget)
    {
        popup_widget = m_popup_widget;
        popup_carrier->remove_widget();
        popup_carrier->set_widget(popup_widget);
    }
    if (popup_widget)
    {
        popup_widget->setStyleSheet(style_sheet);
        popup_widget->update();
        popup_widget->show();
    }
    if (popup_always_show) popup_carrier->call_to_show();

    item_carrier->plugin_carrier_update(itemInter);
    popup_carrier->plugin_carrier_update(itemInter);
    tips_carrier->plugin_carrier_update(itemInter);

    if (itemInter)
    {
        itemInter->positionChanged(intToPosition(plugin_position));
    }
}
void Plugin_Root::update_plugin(PluginsItemInterface_V_2_0_0 * const itemInter, const QString &itemKey)
{
#ifdef USE_DTK
    auto m_item_widget = itemInter->itemWidget(itemKey);
    if (m_item_widget != item_widget)
    {
        item_widget = m_item_widget;
        item_carrier->remove_widget();
        item_carrier->set_widget(item_widget);
    }
    if (item_widget)
    {
        item_widget->setStyleSheet(style_sheet);
        item_widget->update();
        item_widget->show();
    }
    item_carrier->call_to_show();

    auto m_tips_widget = itemInter->itemTipsWidget(itemKey);
    if (m_tips_widget != tips_widget)
    {
        tips_widget = m_tips_widget;
        tips_carrier->remove_widget();
        tips_carrier->set_widget(tips_widget);
    }
    if (tips_widget)
    {
        tips_widget->setStyleSheet(style_sheet);
        tips_widget->update();
        tips_widget->show();
    }
    if (tips_always_show) tips_carrier->call_to_show();

    auto m_popup_widget = itemInter->itemPopupApplet(itemKey);
    if (m_popup_widget != popup_widget)
    {
        popup_widget = m_popup_widget;
        popup_carrier->remove_widget();
        popup_carrier->set_widget(popup_widget);
    }
    if (popup_widget)
    {
        popup_widget->setStyleSheet(style_sheet);
        popup_widget->update();
        popup_widget->show();
    }
    if (popup_always_show) popup_carrier->call_to_show();

    item_carrier->plugin_carrier_update(itemInter);
    popup_carrier->plugin_carrier_update(itemInter);
    tips_carrier->plugin_carrier_update(itemInter);

    if (itemInter)
    {
        itemInter->positionChanged(intToPosition(plugin_position));
    }
#else
    (void) itemInter;
    (void) itemKey;
#endif
}
PluginsItemInterface *Plugin_Root::get_interface()
{
    if (will_fully_remove) return nullptr;
    QObject *pluginInstance = plugin_loader->instance();
    if (pluginInstance)
    {
        PluginsItemInterface *plugin_interface = qobject_cast<PluginsItemInterface *>(pluginInstance);
        if (plugin_interface) return plugin_interface;
    }
    return nullptr;
}
bool Plugin_Root::isV_2_0_0_Plugin()
{
    QJsonObject root_obj = plugin_loader->metaData();
    bool jump = false;
#ifdef USE_DTK
    if (root_obj.contains("MetaData"))
    {
        QJsonValue meta_value = root_obj.value("MetaData");
        if (meta_value.isObject())
        {
            QJsonObject meta_obj = meta_value.toObject();
            if (meta_obj.contains("api"))
            {
                QJsonValue api_value = meta_obj.value("api");
                if (api_value.isObject())
                {
                    if (P_Version{api_value.toString()} >= P_Version{2, 0, 0})
                    {
                        jump = true;
                    }
                }
            }
        }
    }
#endif
    return jump;
}
PluginsItemInterface_V_2_0_0 *Plugin_Root::get_interface_V_2_0_0()
{
#ifdef USE_DTK
    if (will_fully_remove) return nullptr;
    QObject *pluginInstance = plugin_loader->instance();
    if (pluginInstance)
    {
        PluginsItemInterface_V_2_0_0 *plugin_interface = qobject_cast<PluginsItemInterface_V_2_0_0 *>(pluginInstance);
        if (plugin_interface) return plugin_interface;
    }
#endif
    return nullptr;
}
bool Plugin_Root::is_Ext_plugin()
{
    QJsonObject root_obj = plugin_loader->metaData();
    if (!root_obj.contains("MetaData")) return false;
    QJsonValue meta_value = root_obj.value("MetaData");
    if (!meta_value.isObject()) return false;
    QJsonObject meta_obj = meta_value.toObject();
    return meta_obj.contains("Ext_Plugin");
}
bool Plugin_Root::is_dde_dock_plugin()
{
    QJsonObject root_obj = plugin_loader->metaData();
    if (!root_obj.contains("MetaData")) return false;
    QJsonValue meta_value = root_obj.value("MetaData");
    if (!meta_value.isObject()) return false;
    QJsonObject meta_obj = meta_value.toObject();
    return meta_obj.contains("api");
}
bool Plugin_Root::is_tray_plugin_name(const QString &name)
{
    static const QStringList whitelist = {
        QStringLiteral("tray"),
        QStringLiteral("application-tray")
    };
    return whitelist.contains(name);
}
bool Plugin_Root::is_tray_plugin()
{
    if (has_been_closed)
    {
        return false;
    }
    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface)
        {
            return is_tray_plugin_name(plugin_interface->pluginName());
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface)
        {
            return is_tray_plugin_name(plugin_interface->pluginName());
        }
    }
    return false;
}
bool Plugin_Root::Contains_Ext_Plugin(QString Ext_name, QString plugin_controller_name)
{
    QStringList ext_list = Ext_name.split("|");
    return ext_list.contains(plugin_controller_name);
}
Plugin_Root::~Plugin_Root()
{
    close_plugin();
    if (!will_fully_remove) return;
}
void Plugin_Root::close_plugin(bool force_remove)
{
    if (has_been_closed) return;
    bool has_unload = false;
    if (!plugin_loader->isLoaded())
    {
        unload_plugin();
        has_unload = true;
        will_fully_remove = true;
    }
    else
    {
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                if (plugin_interface->pluginIsAllowDisable())
                {
                    if (!plugin_interface->pluginIsDisable())
                    {
                        plugin_interface->pluginStateSwitched();
                    }
                }
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface)
            {
                if (plugin_interface->pluginIsAllowDisable())
                {
                    if (!plugin_interface->pluginIsDisable())
                    {
                        plugin_interface->pluginStateSwitched();
                    }
                }
            }
        }


    }
    item_carrier->plugin_carrier_type = CarrierType::Unknown;
    plugin_path.clear();
    item_carrier->remove_widget();
    if (item_widget) item_widget->hide();
    tips_carrier->remove_widget();
    if (tips_widget) tips_widget->hide();
    popup_carrier->remove_widget();
    if (popup_widget) popup_widget->hide();
    item_carrier->hide();
    tips_carrier->hide();
    popup_carrier->hide();
    if (plugin_loader->isLoaded())
    {
        if (isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                if (is_Ext_plugin())
                {
                    if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                    {
                        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                        {
                            if (plugin_interface->pluginIsAllowUnload())
                            {
                                plugin_interface->pluginUnload();
                                will_fully_remove = true;
                                //hide_item
                                plugin_loader->unload();
                                has_unload = true;
                                plugin_path.clear();
                            }
                        }
                    }
                }
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = this->get_interface();
            if (plugin_interface)
            {
                if (is_Ext_plugin())
                {
                    if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                    {
                        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                        {
                            if (plugin_interface->pluginIsAllowUnload())
                            {
                                plugin_interface->pluginUnload();
                                will_fully_remove = true;
                                //hide_item
                                plugin_loader->unload();
                                has_unload = true;
                                plugin_path.clear();
                            }
                        }
                    }
                }
            }
        }
    }
    if (force_remove && !has_unload)
    {
        plugin_loader->unload();
    }
    if (plugin_root_list)
    {
        plugin_root_list->removeOne(this);
    }

    // 三个 carrier(item/tips/popup) 是 Plugin_Root 主动 new 出来的, 但通过
    // call_update_plugin_carrier() 的 setParent(desktop_parent) 或 take_in()
    // (用户把它们拖进某个 Self_Carrier) 换过父, 已不再是 Plugin_Root 的
    // Qt child, ~Plugin_Root 不会自动销毁它们.
    //
    // 若不在此处主动 delete:
    //   - carrier 会成为孤儿(hide 状态但活在 widget 树中, 内存泄漏);
    //   - 下次 save 时不在任何列表里(plugin_root_list 已 removeOne),
    //     重启后消失, 表现为"假消失";
    //   - 更严重: 若它们 parent 还在某 Self_Carrier 页里, 后续删页 /
    //     删 Storage_Container 时 Self_Carrier::detach_attachments 会把
    //     它们当普通 attachment detach 到 desktop, 用户会看到"已移除的
    //     插件载体"重新冒出来(不响应逻辑, Plugin_Root 已死).
    //
    // 先置空指针, 防止其他成员函数(update_plugin / disable_plugin_update /
    // save / set_now_page / etc.) 在 deleteLater 后访问悬空指针.
    // 相应函数已在本批修改里加 has_been_closed 判断.
    Plugin_Item_Widget *old_item = item_carrier;
    Plugin_Widget *old_tips = tips_carrier;
    Plugin_Widget *old_popup = popup_carrier;
    item_carrier = nullptr;
    tips_carrier = nullptr;
    popup_carrier = nullptr;
    if (old_item)
    {
        old_item->deleteLater();
    }
    if (old_tips)
    {
        old_tips->deleteLater();
    }
    if (old_popup)
    {
        old_popup->deleteLater();
    }

    has_been_closed = true;
    this->deleteLater();
}
void Plugin_Root::set_now_page(int *m_now_page)
{
    if (has_been_closed) return;
    now_page = m_now_page;
    if (item_carrier != nullptr)  item_carrier->set_now_page(m_now_page);
    if (tips_carrier != nullptr)  tips_carrier->set_now_page(m_now_page);
    if (popup_carrier != nullptr) popup_carrier->set_now_page(m_now_page);
}

void Plugin_Root::set_desktop_number(int *m_desktop_number)
{
    if (has_been_closed) return;
    desktop_number = m_desktop_number;
    if (item_carrier != nullptr)  item_carrier->set_desktop_number(m_desktop_number);
    if (tips_carrier != nullptr)  tips_carrier->set_desktop_number(m_desktop_number);
    if (popup_carrier != nullptr) popup_carrier->set_desktop_number(m_desktop_number);
}

void Plugin_Root::set_basic_list(QList<QWidget *> *m_basic_list)
{
    if (has_been_closed) return;
    basic_list = m_basic_list;
    if (item_carrier != nullptr)  item_carrier->set_basic_list(m_basic_list);
    if (tips_carrier != nullptr)  tips_carrier->set_basic_list(m_basic_list);
    if (popup_carrier != nullptr) popup_carrier->set_basic_list(m_basic_list);
}
void Plugin_Root::set_root_pos(QPoint pos)
{
    root_pos = pos;
}
QWidget *Plugin_Root::get_desktop_parent() const
{
    return desktop_parent;
}
void Plugin_Root::call_update_plugin_carrier()
{
    if (has_been_closed) return;
    if (!item_carrier || !tips_carrier || !popup_carrier) return;
    item_carrier->setParent(desktop_parent);
    item_carrier->move(root_pos);
    tips_carrier->setParent(desktop_parent);
    tips_carrier->move(root_pos);
    popup_carrier->setParent(desktop_parent);
    popup_carrier->move(root_pos);
    item_carrier->call_to_show();
}
void Plugin_Root::load_plugin(QString filepath)
{
    if (has_been_closed) return;
    unload_plugin();
    if (filepath.isEmpty()) return;
    plugin_loader->setFileName(filepath);
    if (!plugin_loader->load())
    {
        QMessageBox::critical(nullptr, tr("错误"), tr("插件导入失败:") + " " + plugin_loader->errorString());
        return;
    }
    if (!is_Ext_plugin() && !is_dde_dock_plugin())
    {
        QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("是否加载"), filepath + "\n" + tr("该插件元数据不匹配,是否继续加载?"));
        if (name_ans != QMessageBox::Yes)
        {
            plugin_loader->unload();
            return;
        }
    }
    QObject *pluginInstance = plugin_loader->instance();
    if (!pluginInstance)
    {
        plugin_loader->unload();
        return;
    }
    QJsonObject root_obj = plugin_loader->metaData();
    bool jump = false;
#ifdef USE_DTK
    PluginsItemInterface_V_2_0_0 *plugin_interface_V_2_0_0 = nullptr;
    if (root_obj.contains("MetaData"))
    {
        QJsonValue meta_value = root_obj.value("MetaData");
        if (meta_value.isObject())
        {
            QJsonObject meta_obj = meta_value.toObject();
            if (meta_obj.contains("api"))
            {
                QJsonValue api_value = meta_obj.value("api");
                if (api_value.isObject())
                {
                    if (P_Version{api_value.toString()} >= P_Version{2, 0, 0})
                    {
                        plugin_interface_V_2_0_0 = qobject_cast<PluginsItemInterface_V_2_0_0 *>(pluginInstance);
                        jump = true;
                    }
                }
            }
        }
    }
#endif
    if (!jump)
    {
        PluginsItemInterface *plugin_interface = qobject_cast<PluginsItemInterface *>(pluginInstance);
        if (plugin_interface)
        {
            plugin_interface->init(plugin_controller);
            plugin_controller->itemUpdate(plugin_interface, "");
            plugin_interface->positionChanged(intToPosition(plugin_position));
            if (is_Ext_plugin())
            {
                if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                {
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                    {
                        this->item_carrier->plugin_carrier_sending_data(plugin_interface);
                        this->popup_carrier->plugin_carrier_sending_data(plugin_interface);
                        this->tips_carrier->plugin_carrier_sending_data(plugin_interface);
                        plugin_interface->pluginGetSender(update_sender, send_data_sender);
                    }
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
                    {
                        if (theme_color)
                        {
                            plugin_interface->update_style_V2(*theme_color,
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
                        plugin_interface->init_V_0_0_3({"Alsa_Loader",
                                                        "Archive_Loader",
                                                        "Cairo_Loader",
                                                        "Ffmpeg_Loader",
                                                        "Glib_Loader",
                                                        "KF5_Loader",
                                                        "Multimedia_Loader",
                                                        "Poppler_Loader",
                                                        "Pulse_Loader",
                                                        "Dbus_Loader",
                                                        "QNetwork_Loader",
                                                        "QPdf_Loader",
                                                        "QSvg_Loader",
                                                        "Rsvg_Loader",
                                                        "X11_Loader",
                                                        "Wayland_Loader"}, loader_seek_sender, loader_recive_sender);
                        plugin_interface->easy_desktop_version(Easy_Desktop_Version::easy_desktop_version(), Easy_Desktop_Version::AKA_name());
                    }
                }
            }
        }
    }
    else
    {
#ifdef USE_DTK
        if (plugin_interface_V_2_0_0)
        {
            plugin_interface_V_2_0_0->init(plugin_controller_V_2_0_0);
            plugin_controller_V_2_0_0->itemUpdate(plugin_interface_V_2_0_0, "");
            plugin_interface_V_2_0_0->positionChanged(intToPosition(plugin_position));
            if (is_Ext_plugin())
            {
                if (Plugin_Root::Contains_Ext_Plugin(plugin_interface_V_2_0_0->Ext_Name, "Easy_Desktop"))
                {
                    if (plugin_interface_V_2_0_0->Plugin_Version >= P_Version{0, 0, 1})
                    {
                        this->item_carrier->plugin_carrier_sending_data(plugin_interface_V_2_0_0);
                        this->popup_carrier->plugin_carrier_sending_data(plugin_interface_V_2_0_0);
                        this->tips_carrier->plugin_carrier_sending_data(plugin_interface_V_2_0_0);
                        plugin_interface_V_2_0_0->pluginGetSender(update_sender, send_data_sender);
                    }
                    if (plugin_interface_V_2_0_0->Plugin_Version >= P_Version{0, 0, 3})
                    {
                        if (theme_color)
                        {
                            plugin_interface_V_2_0_0->update_style_V2(*theme_color,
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
                        plugin_interface_V_2_0_0->init_V_0_0_3({"Alsa_Loader",
                                                        "Archive_Loader",
                                                        "Cairo_Loader",
                                                        "Ffmpeg_Loader",
                                                        "Glib_Loader",
                                                        "KF5_Loader",
                                                        "Multimedia_Loader",
                                                        "Poppler_Loader",
                                                        "Pulse_Loader",
                                                        "Dbus_Loader",
                                                        "QNetwork_Loader",
                                                        "QPdf_Loader",
                                                        "QSvg_Loader",
                                                        "Rsvg_Loader",
                                                        "X11_Loader",
                                                        "Wayland_Loader"}, loader_seek_sender, loader_recive_sender);
                        plugin_interface_V_2_0_0->easy_desktop_version(Easy_Desktop_Version::easy_desktop_version(), Easy_Desktop_Version::AKA_name());
                    }
                }
            }
        }
#endif
    }
}
void Plugin_Root::unload_plugin()
{
    if (has_been_closed) return;
    if (!plugin_loader->isLoaded()) return;
    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface)
        {
            if (plugin_interface->pluginIsAllowDisable() && !plugin_interface->pluginIsDisable())
            {
                plugin_interface->pluginStateSwitched();
            }
        }
        item_carrier->set_extra_menu(QString());
        item_carrier->remove_widget();
        tips_carrier->remove_widget();
        popup_carrier->remove_widget();
        if (item_widget) item_widget->hide();
        if (tips_widget) tips_widget->hide();
        if (popup_widget) popup_widget->hide();
        item_widget = nullptr;
        tips_widget = nullptr;
        popup_widget = nullptr;
        tips_carrier->hide();
        popup_carrier->hide();
        if (plugin_interface)
        {
            if (is_Ext_plugin())
            {
                if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                {
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                    {
                        if (plugin_interface->pluginIsAllowUnload())
                        {
                            plugin_interface->pluginUnload();
                        }
                    }
                }
            }
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface)
        {
            if (plugin_interface->pluginIsAllowDisable() && !plugin_interface->pluginIsDisable())
            {
                plugin_interface->pluginStateSwitched();
            }
        }
        item_carrier->set_extra_menu(QString());
        item_carrier->remove_widget();
        tips_carrier->remove_widget();
        popup_carrier->remove_widget();
        if (item_widget) item_widget->hide();
        if (tips_widget) tips_widget->hide();
        if (popup_widget) popup_widget->hide();
        item_widget = nullptr;
        tips_widget = nullptr;
        popup_widget = nullptr;
        tips_carrier->hide();
        popup_carrier->hide();
        if (plugin_interface)
        {
            if (is_Ext_plugin())
            {
                if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                {
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                    {
                        if (plugin_interface->pluginIsAllowUnload())
                        {
                            plugin_interface->pluginUnload();
                        }
                    }
                }
            }
        }
    }
    plugin_loader->unload();
    plugin_path.clear();
}
void Plugin_Root::save(QSettings *settings)
{
    if (plugin_path != QStringLiteral("")) settings->setValue("plugin_path", plugin_path);
    if (tips_always_show != false) settings->setValue("tips_always_show", tips_always_show);
    if (plugin_disabled != false) settings->setValue("plugin_disabled", plugin_disabled);
    if (plugin_position != 0) settings->setValue("plugin_position", plugin_position);
    if (item_carrier)  item_carrier->P_save(settings, "item_");
    if (tips_carrier)  tips_carrier->P_save(settings, "tips_");
    if (popup_carrier) popup_carrier->P_save(settings, "popup_");

    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface && is_Ext_plugin())
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (Trans_Sender::save_from_button) plugin_interface->call_plugin_save();
            }
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface && is_Ext_plugin())
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (Trans_Sender::save_from_button) plugin_interface->call_plugin_save();
            }
        }
    }
}
void Plugin_Root::load(QSettings *settings)
{
    plugin_path = settings->value("plugin_path", "").toString();
    tips_always_show = settings->value("tips_always_show", false).toBool();
    plugin_disabled = settings->value("plugin_disabled", false).toBool();
    plugin_position = settings->value("plugin_position", 0).toInt();
    item_carrier->p_load(settings, "item_");
    tips_carrier->p_load(settings, "tips_");
    popup_carrier->p_load(settings, "popup_");
    load_plugin(plugin_path);

    item_carrier->plugin_position_gui_update();
    update_plugin();

    emit item_carrier->size_changed(item_carrier->get_self()->size());
    emit tips_carrier->size_changed(tips_carrier->get_self()->size());
    emit popup_carrier->size_changed(popup_carrier->get_self()->size());
}
void Plugin_Root::disable_plugin_update()
{
    if (has_been_closed) return;
    if (will_fully_remove) return;
    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface)
        {
            if (plugin_interface->pluginIsAllowDisable())
            {
                if (plugin_interface->pluginIsDisable() && !plugin_disabled)
                {
                    plugin_interface->pluginStateSwitched();
                }
                else if (!plugin_interface->pluginIsDisable() && plugin_disabled)
                {
                    plugin_interface->pluginStateSwitched();
                }
            }
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface)
        {
            if (plugin_interface->pluginIsAllowDisable())
            {
                if (plugin_interface->pluginIsDisable() && !plugin_disabled)
                {
                    plugin_interface->pluginStateSwitched();
                }
                else if (!plugin_interface->pluginIsDisable() && plugin_disabled)
                {
                    plugin_interface->pluginStateSwitched();
                }
            }
        }
    }
    if (plugin_disabled)
    {
        if (item_widget) item_widget->hide();
        item_carrier->show();
        tips_carrier->hide();
        popup_carrier->hide();
    }
    else
    {
        if (item_widget) item_widget->show();
        item_carrier->call_to_show();
    }
}
void Plugin_Root::update_style(QColor  *m_theme_color,
                               QColor  *m_theme_background_color,
                               QColor  *m_theme_text_color,
                               QColor  *m_select_text_color,
                               QColor  *m_disabled_text_color,
                               QString *m_checked_icon_path,
                               QString *m_checked_and_selected_icon_path,
                               int     *m_radius,
                               int     *m_icon_size,
                               QColor  *m_separator_color,
                               int     *m_min_width,
                               int     *m_on_blurring_type,
                               QFont   *m_text_font,
                               QColor  *m_menu_outline_color,
                               int     *m_menu_outline_width,
                               int     *m_blur_radius,
                               QColor  *m_highlight_color)
{
    if (will_fully_remove) return;

    style_sheet = "QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                  "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                  "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                  "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                  "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}"
                  "QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                  "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                  "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                  "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                  "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}";
    if (item_widget) item_widget->setStyleSheet(style_sheet);
    if (tips_widget) tips_widget->setStyleSheet(style_sheet);
    if (popup_widget) popup_widget->setStyleSheet(style_sheet);

    theme_color                    = m_theme_color                   ;
    theme_background_color         = m_theme_background_color        ;
    theme_text_color               = m_theme_text_color              ;
    select_text_color              = m_select_text_color             ;
    disabled_text_color            = m_disabled_text_color           ;
    checked_icon_path              = m_checked_icon_path             ;
    checked_and_selected_icon_path = m_checked_and_selected_icon_path;
    radius                         = m_radius                        ;
    icon_size                      = m_icon_size                     ;
    separator_color                = m_separator_color               ;
    min_width                      = m_min_width                     ;
    on_blurring_type               = m_on_blurring_type              ;
    text_font                      = m_text_font                     ;
    menu_outline_color             = m_menu_outline_color            ;
    menu_outline_width             = m_menu_outline_width            ;
    blur_radius                    = m_blur_radius                   ;
    highlight_color                = m_highlight_color               ;
    if (isV_2_0_0_Plugin())
    {
#ifdef USE_DTK
        PluginsItemInterface_V_2_0_0 *plugin_interface = this->get_interface_V_2_0_0();
        if (plugin_interface && is_Ext_plugin())
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (theme_color)
                {
                    plugin_interface->update_style_V2(*theme_color,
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
        }
#endif
    }
    else
    {
        PluginsItemInterface *plugin_interface = this->get_interface();
        if (plugin_interface && is_Ext_plugin())
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (theme_color)
                {
                    plugin_interface->update_style_V2(*theme_color,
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
        }
    }
    if (plugin_disabled)
    {
        if (item_widget) item_widget->hide();
        item_carrier->show();
        tips_carrier->hide();
        popup_carrier->hide();
    }
    else
    {
        if (item_widget) item_widget->show();
        item_carrier->call_to_show();
    }
}
Plugin_Widget::Plugin_Widget(QWidget *parent, Plugin_Root *plugin_root, int m_carrier_type)
    :Basic_Widget(parent)
    ,plugin_carrier_type(m_carrier_type)
    ,root(plugin_root)
{
    is_attachment = true;
    auto_close = false;
    menu->addAction(set_distance_action);
    menu->addAction(set_delta_action);
    Basic_Widget::basic_context(menu);
    carrier->setMouseTracking(true);
    carrier->setObjectName("carrier");
    carrier->setStyleSheet("QWidget#carrier{background:rgba(255,255,255,0)}");
    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        carrier->move(distance_width + delta_x, distance_height + delta_y);
        carrier->resize(size - QSize(2 * distance_width, 2 * distance_height));;
        if (save_ptr)
        {
            save_ptr->resize(carrier->size());
        }
        sync_tray_top_window_position();
    });
    resize(300, 200);
    hide();
    connect(carrier_action_sender, &P_Sender::sig_Send_Ptr, this, [=](void *ptr)
    {
        if (ptr)
        {
            this->context_menu_event(reinterpret_cast<QAction *>(ptr));//无视风险,继续使用reinterpret_cast
        }
    });
}
void Plugin_Widget::P_save(QSettings *settings, QString Token)
{
    Basic_Widget::save(settings, Token);

    if (distance_width != 20) settings->setValue(Token + "distance_width", distance_width);
    if (distance_height != 20) settings->setValue(Token + "distance_height", distance_height);
    if (delta_x != 0) settings->setValue(Token + "delta_x", delta_x);
    if (delta_y != 0) settings->setValue(Token + "delta_y", delta_y);
}
void Plugin_Widget::p_load(QSettings *settings, QString Token)
{
    Basic_Widget::load(settings, Token);

    int new_width = settings->value(Token + "distance_width", 20).toInt();
    int new_height = settings->value(Token + "distance_height", 20).toInt();
    distance_width = new_width;
    distance_height = new_height;
    int new_delta_x = settings->value(Token + "delta_x", 0).toInt();
    int new_delta_y = settings->value(Token + "delta_y", 0).toInt();
    delta_x = new_delta_x;
    delta_y = new_delta_y;
    emit Basic_Widget::size_changed(this->get_self()->size());
}
bool Plugin_Widget::is_tray_plugin()
{
    if (!root)
    {
        return false;
    }
    return root->is_tray_plugin();
}
void Plugin_Widget::sync_tray_top_window_position()
{
    if (!save_ptr)
    {
        return;
    }
    if (!is_tray_plugin())
    {
        return;
    }
    if (!carrier)
    {
        return;
    }
    QPoint global_top_left = carrier->mapToGlobal(QPoint(0, 0));
    save_ptr->move(global_top_left);
    save_ptr->resize(carrier->size());
}
void Plugin_Widget::set_widget(QWidget *ptr)
{
    save_ptr = ptr;
    if (!save_ptr)
    {
        return;
    }
    if (is_tray_plugin())
    {
        save_ptr->hide();
        save_ptr->setParent(nullptr);
        save_ptr->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::BypassWindowManagerHint);
        save_ptr->setAttribute(Qt::WA_TranslucentBackground);
        save_ptr->setAttribute(Qt::WA_ShowWithoutActivating);
        save_ptr->setMouseTracking(true);
        sync_tray_top_window_position();
        save_ptr->show();
        return;
    }
    save_ptr->setParent(carrier);
    save_ptr->setMouseTracking(true);
    save_ptr->show();
}
void Plugin_Widget::remove_widget()
{
    if (save_ptr)
    {
        //save_ptr->disconnect();//不应该乱动别人的东西
        save_ptr->hide();
        save_ptr->setParent(nullptr);
        save_ptr = nullptr;
    }
}
void Plugin_Widget::plugin_set_size()
{
    if (!save_ptr) return;
    save_ptr->adjustSize();
    QSize res = save_ptr->sizeHint();
    if (!res.isValid())
    {
        res = save_ptr->size();
    }
    this->resize(res + QSize(2 * distance_width, 2 * distance_height));
}
void Plugin_Widget::plugin_set_size(PluginsItemInterface *const itemInter)
{
    if (!save_ptr) return;
    QSize res = QSize();
    if (root->is_Ext_plugin())
    {
        if (Plugin_Root::Contains_Ext_Plugin(itemInter->Ext_Name, "Easy_Desktop"))
        {
            if (itemInter->Plugin_Version >= P_Version{0, 0, 1})
            {
                bool ok = false;
                res = itemInter->pluginSetWidgetSize(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), &ok);
                if (!ok)
                {
                    res = itemInter->pluginSetCarrierSize(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), &ok);
                    if (!ok) return;
                }
            }
        }
    }
    save_ptr->adjustSize();
    if (!res.isValid())
    {
        res = save_ptr->sizeHint();
    }
    if (!res.isValid())
    {
        res = save_ptr->size();
    }
    this->resize(res + QSize(2 * distance_width, 2 * distance_height));
}
void Plugin_Widget::plugin_set_size(PluginsItemInterface_V_2_0_0 * const itemInter)
{
#ifdef USE_DTK
    if (!save_ptr) return;
    QSize res = QSize();
    if (root->is_Ext_plugin())
    {
        if (Plugin_Root::Contains_Ext_Plugin(itemInter->Ext_Name, "Easy_Desktop"))
        {
            if (itemInter->Plugin_Version >= P_Version{0, 0, 1})
            {
                bool ok = false;
                res = itemInter->pluginSetWidgetSize(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), &ok);
                if (!ok)
                {
                    res = itemInter->pluginSetCarrierSize(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), &ok);
                    if (!ok) return;
                }
            }
        }
    }
    save_ptr->adjustSize();
    if (!res.isValid())
    {
        res = save_ptr->sizeHint();
    }
    if (!res.isValid())
    {
        res = save_ptr->size();
    }
    this->resize(res + QSize(2 * distance_width, 2 * distance_height));
#else
    (void) itemInter;
#endif
}
void Plugin_Widget::plugin_carrier_update(PluginsItemInterface * const itemInter)
{
    if (!save_ptr) return;
    if (!itemInter) return;
    if (root->is_Ext_plugin())
    {
        if (Plugin_Root::Contains_Ext_Plugin(itemInter->Ext_Name, "Easy_Desktop"))
        {
            if (itemInter->Plugin_Version >= P_Version{0, 0, 1})
            {
                bool ok = true;
                auto ctype = static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type);
                QPair<int, int> Spacing = itemInter->pluginSetCarrierSpacing(ctype, &ok);
                if (ok)
                {
                    distance_width = Spacing.first;
                    distance_height = Spacing.second;
                }
                ok = true;
                QPair<int, int> Offset = itemInter->pluginSetCarrierOffset(ctype, &ok);
                if (ok)
                {
                    delta_x = Offset.first;
                    delta_y = Offset.second;
                }
                ok = true;
                QColor carrier_color = itemInter->pluginSetCarrierColor(ctype, &ok);
                if (ok)
                {
                    background_color = carrier_color;
                }
                ok = true;
                int Radius = itemInter->pluginSetCarrierRadius(ctype, &ok);
                if (ok)
                {
                    background_radius = Radius;
                }
                ok = true;
                int page_num = itemInter->pluginSetCarrierPage(ctype, *desktop_number, &ok);
                if (ok)
                {
                    moveToDesktop(page_num);
                }
                ok = true;
                bool show_close_button_bool = itemInter->pluginSetShowCarrierCloseButton(ctype, &ok);
                if (ok)
                {
                    show_close_button->setChecked(show_close_button_bool);
                    close_button->setVisible(show_close_button_bool);
                }
                ok = true;
                QPair<QMenu *, P_Sender * const> plugin_menu = itemInter->pluginAddToCarrierQMenu(ctype, &ok);
                if (ok)
                {
                    if (plugin_menu_ptr)
                    {
                        this->menu->removeAction(plugin_menu_ptr);
                        plugin_menu_ptr = nullptr;
                    }
                    if (plugin_action_sender)
                    {
                        plugin_action_sender = nullptr;
                    }
                    if (plugin_menu.first) plugin_menu_ptr = this->menu->addMenu(plugin_menu.first);
                    if (plugin_menu.second) plugin_action_sender = plugin_menu.second;
                }
                ok = true;
                QWidget *dp = root->get_desktop_parent();
                QPoint item_bg_global = root->item_carrier->mapToGlobal(root->item_carrier->get_self()->pos());
                QPoint item_bg_desktop_rel = dp ? dp->mapFromGlobal(item_bg_global) : item_bg_global;
                QPoint this_bg_desktop_rel = itemInter->pluginSetCarrierPos(ctype, item_bg_desktop_rel, root->item_carrier->get_self()->size(), &ok);
                if (ok)
                {
                    QPoint this_bg_global = dp ? dp->mapToGlobal(this_bg_desktop_rel) : this_bg_desktop_rel;
                    QWidget *my_parent = this->parentWidget();
                    if (my_parent)
                    {
                        QPoint this_bg_local = my_parent->mapFromGlobal(this_bg_global);
                        move(this_bg_local - this->get_self()->pos());
                    }
                }
                this->Update_Background();
                plugin_set_size(itemInter);
            }
        }
    }
}
void Plugin_Widget::plugin_carrier_update(PluginsItemInterface_V_2_0_0 * const itemInter)
{
#ifdef USE_DTK
    if (!save_ptr) return;
    if (!itemInter) return;
    if (root->is_Ext_plugin())
    {
        if (Plugin_Root::Contains_Ext_Plugin(itemInter->Ext_Name, "Easy_Desktop"))
        {
            if (itemInter->Plugin_Version >= P_Version{0, 0, 1})
            {
                bool ok = true;
                auto ctype = static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type);
                QPair<int, int> Spacing = itemInter->pluginSetCarrierSpacing(ctype, &ok);
                if (ok)
                {
                    distance_width = Spacing.first;
                    distance_height = Spacing.second;
                }
                ok = true;
                QPair<int, int> Offset = itemInter->pluginSetCarrierOffset(ctype, &ok);
                if (ok)
                {
                    delta_x = Offset.first;
                    delta_y = Offset.second;
                }
                ok = true;
                QColor carrier_color = itemInter->pluginSetCarrierColor(ctype, &ok);
                if (ok)
                {
                    background_color = carrier_color;
                }
                ok = true;
                int Radius = itemInter->pluginSetCarrierRadius(ctype, &ok);
                if (ok)
                {
                    background_radius = Radius;
                }
                ok = true;
                int page_num = itemInter->pluginSetCarrierPage(ctype, *desktop_number, &ok);
                if (ok)
                {
                    moveToDesktop(page_num);
                }
                ok = true;
                bool show_close_button_bool = itemInter->pluginSetShowCarrierCloseButton(ctype, &ok);
                if (ok)
                {
                    show_close_button->setChecked(show_close_button_bool);
                    close_button->setVisible(show_close_button_bool);
                }
                ok = true;
                QPair<QMenu *, P_Sender * const> plugin_menu = itemInter->pluginAddToCarrierQMenu(ctype, &ok);
                if (ok)
                {
                    if (plugin_menu_ptr)
                    {
                        this->menu->removeAction(plugin_menu_ptr);
                        plugin_menu_ptr = nullptr;
                    }
                    if (plugin_action_sender)
                    {
                        plugin_action_sender = nullptr;
                    }
                    if (plugin_menu.first) plugin_menu_ptr = this->menu->addMenu(plugin_menu.first);
                    if (plugin_menu.second) plugin_action_sender = plugin_menu.second;
                }
                ok = true;
                QWidget *dp = root->get_desktop_parent();
                QPoint item_bg_global = root->item_carrier->mapToGlobal(root->item_carrier->get_self()->pos());
                QPoint item_bg_desktop_rel = dp ? dp->mapFromGlobal(item_bg_global) : item_bg_global;
                QPoint this_bg_desktop_rel = itemInter->pluginSetCarrierPos(ctype, item_bg_desktop_rel, root->item_carrier->get_self()->size(), &ok);
                if (ok)
                {
                    QPoint this_bg_global = dp ? dp->mapToGlobal(this_bg_desktop_rel) : this_bg_desktop_rel;
                    QWidget *my_parent = this->parentWidget();
                    if (my_parent)
                    {
                        QPoint this_bg_local = my_parent->mapFromGlobal(this_bg_global);
                        move(this_bg_local - this->get_self()->pos());
                    }
                }
                this->Update_Background();
                plugin_set_size(itemInter);
            }
        }
    }
#else
    (void) itemInter;
#endif
}
void Plugin_Widget::plugin_carrier_sending_data(PluginsItemInterface * const itemInter)
{
    if (!save_ptr) return;
    if (!itemInter) return;
    if (root->is_Ext_plugin())
    {
        if (Plugin_Root::Contains_Ext_Plugin(itemInter->Ext_Name, "Easy_Desktop"))
        {
            if (itemInter->Plugin_Version >= P_Version{0, 0, 1})
            {
                itemInter->pluginGetCarrierColor(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), this->background_color);
                itemInter->pluginGetCarrierOffset(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), this->delta_x, this->delta_y);
                itemInter->pluginGetCarrierRadius(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), this->background_radius);
                itemInter->pluginGetCarrierSpacing(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), this->distance_width, this->distance_height);
                // pluginGetCarrierQMenu 只应被调用一次: 插件会把 menu 缓存下来,
                // 之后通过 carrier_action_sender 响应事件. 重复调用会让插件把
                // 同一 submenu 反复 addMenu 到 carrier 菜单里, 导致 Qt 内部
                // QWidget::insertAction 断言失败 (qFatal → abort).
                // Plugin_Root::load 里 load_plugin / plugin_position_gui_update /
                // update_plugin 三个入口都会走这里, 必须做一次性保护.
                if (!m_carrier_qmenu_initialized)
                {
                    itemInter->pluginGetCarrierQMenu(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), menu, carrier_action_sender);
                    m_carrier_qmenu_initialized = true;
                }
                itemInter->pluginGetShowCarrierCloseButton(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), show_close_button->isChecked());
            }
        }
    }
}
void Plugin_Widget::plugin_carrier_sending_data(PluginsItemInterface_V_2_0_0 * const itemInter)
{
#ifdef USE_DTK
    if (!save_ptr) return;
    if (!itemInter) return;
    if (root->is_Ext_plugin())
    {
        if (Plugin_Root::Contains_Ext_Plugin(itemInter->Ext_Name, "Easy_Desktop"))
        {
            if (itemInter->Plugin_Version >= P_Version{0, 0, 1})
            {
                itemInter->pluginGetCarrierColor(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), this->background_color);
                itemInter->pluginGetCarrierOffset(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), this->delta_x, this->delta_y);
                itemInter->pluginGetCarrierRadius(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), this->background_radius);
                itemInter->pluginGetCarrierSpacing(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), this->distance_width, this->distance_height);
                // pluginGetCarrierQMenu 只应被调用一次 (原因同 v1.2.3 重载).
                if (!m_carrier_qmenu_initialized)
                {
                    itemInter->pluginGetCarrierQMenu(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), menu, carrier_action_sender);
                    m_carrier_qmenu_initialized = true;
                }
                itemInter->pluginGetShowCarrierCloseButton(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), show_close_button->isChecked());
            }
        }
    }
#else
    (void) itemInter;
#endif
}
void Plugin_Widget::call_to_show()
{
    if (this->plugin_carrier_type == CarrierType::Plugin_Item)
    {
        sync_tray_top_window_position();
        this->show();
        return;
    }
    if (save_ptr)
    {
        sync_tray_top_window_position();
        save_ptr->show();
        this->show();
        if (!this->isVisible())
        {
            this->showNormal();//逆天操作
            this->lower();
        }
    }
    else
    {
        this->hide();
    }
}
void Plugin_Widget::context_menu_event(QAction *know_what)
{
    if (!know_what) return;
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
    else
    {
        basic_action_func(know_what);
        if (this->plugin_action_sender)
        {
            plugin_action_sender->Send_Ptr(know_what);
        }
    }
}
void Plugin_Widget::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    context_menu_event(know_what);
}
void Plugin_Widget::wheelEvent(QWheelEvent *event)
{
    if (save_ptr)
    {
        event->accept();
        return;
    }
}
void Plugin_Widget::enterEvent(QEvent *event)
{
    if (!root->will_fully_remove)
    {
        if (root->isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = root->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                if (root->is_Ext_plugin())
                {
                    if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                    {
                        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                        {
                            plugin_interface->pluginGetIsMouseInPluginCarrier(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), true);
                        }
                    }
                }
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = root->get_interface();
            if (plugin_interface)
            {
                if (root->is_Ext_plugin())
                {
                    if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                    {
                        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                        {
                            plugin_interface->pluginGetIsMouseInPluginCarrier(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), true);
                        }
                    }
                }
            }
        }
    }
    Basic_Widget::enterEvent(event);
}
void Plugin_Widget::leaveEvent(QEvent *event)
{
    if (!root->will_fully_remove)
    {
        if (root->isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = root->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                if (root->is_Ext_plugin())
                {
                    if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                    {
                        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                        {
                            plugin_interface->pluginGetIsMouseInPluginCarrier(static_cast<PluginsItemInterface_V_2_0_0::Carrier_Type>(plugin_carrier_type), false);
                        }
                    }
                }
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = root->get_interface();
            if (plugin_interface)
            {
                if (root->is_Ext_plugin())
                {
                    if (Plugin_Root::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop"))
                    {
                        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                        {
                            plugin_interface->pluginGetIsMouseInPluginCarrier(static_cast<PluginsItemInterface::Carrier_Type>(plugin_carrier_type), false);
                        }
                    }
                }
            }
        }
    }
    Basic_Widget::leaveEvent(event);
}
Plugin_Item_Widget::Plugin_Item_Widget(QWidget *parent, Plugin_Root *plugin_root)
    :Plugin_Widget(parent, plugin_root, CarrierType::Plugin_Item)
{
    setMouseTracking(true);
    this->activateWindow();

    tips_always_show_action->setCheckable(true);
    tips_always_show_action->setChecked(false);
    popup_always_show_action->setCheckable(true);
    popup_always_show_action->setChecked(false);
    force_tips_follow_action->setCheckable(true);
    force_tips_follow_action->setChecked(false);
    force_popup_follow_action->setCheckable(true);
    force_popup_follow_action->setChecked(false);

    plugin_windows_control_menu->addAction(tips_always_show_action);
    plugin_windows_control_menu->addAction(popup_always_show_action);
    plugin_windows_control_menu->addAction(force_tips_follow_action);
    plugin_windows_control_menu->addAction(force_popup_follow_action);

    disable_plugin_action->setCheckable(true);
    disable_plugin_action->setChecked(false);
    set_top_position->setCheckable(true);
    set_top_position->setChecked(true);
    set_right_position->setCheckable(true);
    set_right_position->setChecked(false);
    set_bottom_position->setCheckable(true);
    set_bottom_position->setChecked(false);
    set_left_position->setCheckable(true);
    set_left_position->setChecked(false);
    set_plugin_position->addAction(set_top_position);
    set_plugin_position->addAction(set_right_position);
    set_plugin_position->addAction(set_bottom_position);
    set_plugin_position->addAction(set_left_position);
    menu->insertAction(set_distance_action, set_plugin_path_action);
    menu->insertMenu(set_distance_action, plugin_windows_control_menu);
    menu->insertAction(set_distance_action, follow_plugin_show_action);
    menu->insertAction(set_distance_action, disable_plugin_action);
    menu->insertAction(set_distance_action, only_hide_widget_action);
    menu->insertAction(set_distance_action, update_plugin_action);
    menu->insertMenu(set_distance_action, set_plugin_position);
    hover_timer->setSingleShot(true);
    hover_timer->setInterval(1000);
    connect(hover_timer, &QTimer::timeout, this, [=]
    {
        if (mouse_in && !mouse_pressed)
        {
            emit Hover();
        }
        if (mouse_pressed)
        {
            mouse_pressed = false;
        }
    });
    hover_timer->start();
}
Plugin_Item_Widget::~Plugin_Item_Widget()
{
    if (hover_timer)
    {
        disconnect(hover_timer, &QTimer::timeout, this, nullptr);
        hover_timer->stop();
    }
}
void Plugin_Item_Widget::set_extra_menu(QString data)
{
    for (auto child : plugin_extra_context_menu->children())
    {
        child->disconnect();
        child->deleteLater();
    }
    if (data.isEmpty())
    {
        use_plugin_context = false;
        return;
    }
    else
    {
        use_plugin_context = true;
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError)
        {
            return;
        }
        if (!doc.isObject())
        {
            return;
        }
        //(O_O)!好像没有详细定义
        QJsonObject menuObj = doc.object();
        bool checkableMenu = menuObj["checkableMenu"].toBool(false);
        bool singleCheck = menuObj["singleCheck"].toBool(false);
        if (singleCheck && checkableMenu)
        {
            QActionGroup *exclusiveGroup = new QActionGroup(plugin_extra_context_menu);
            exclusiveGroup->setExclusive(true);
        }
        if (!menuObj.contains("items") || !menuObj["items"].isArray())
        {
            return;
        }
        QJsonArray itemsArray = menuObj["items"].toArray();
        parseMenuItemsArray(itemsArray, checkableMenu, singleCheck);
    }
}
void Plugin_Item_Widget::parseMenuItemsArray(const QJsonArray &itemsArray, bool checkableMenu, bool singleCheck)
{
    QActionGroup *exclusiveGroup = nullptr;
    if (singleCheck && checkableMenu)
    {
        exclusiveGroup = new QActionGroup(plugin_extra_context_menu);
        exclusiveGroup->setExclusive(true);
    }
    for (const QJsonValue &itemValue : itemsArray)
    {
        if (!itemValue.isObject())
        {
            continue;
        }
        QJsonObject itemObj = itemValue.toObject();
        QString itemId = itemObj["itemId"].toString();
        QString itemText = itemObj["itemText"].toString();
        bool isActive = itemObj["isActive"].toBool(true);
        if (itemText.isEmpty())
        {
            continue;
        }
        QAction *action = plugin_extra_context_menu->addAction(itemText);
        if (!itemId.isEmpty())
        {
            action->setData(itemId);
        }
        action->setEnabled(isActive);
        if (checkableMenu)
        {
            action->setCheckable(true);
            if (itemObj.contains("checked"))
            {
                bool checked = itemObj["checked"].toBool(false);
                action->setChecked(checked);
            }
            if (singleCheck && exclusiveGroup)
            {
                exclusiveGroup->addAction(action);
            }
        }
        if (itemObj.contains("items") && itemObj["items"].isArray())
        {
            QMenu *subMenu = new QMenu(itemText, plugin_extra_context_menu);
            action->setMenu(subMenu);
            QJsonArray subItemsArray = itemObj["items"].toArray();
            parseMenuItemsArray(subMenu, subItemsArray, checkableMenu, singleCheck);
        }
        connect(action, &QAction::triggered, this, [this, action, itemId]
        {
            emit this->extra_menu_call(itemId, action->isChecked());
        });
    }
}
void Plugin_Item_Widget::parseMenuItemsArray(QMenu* parentMenu, const QJsonArray& itemsArray, bool checkableMenu, bool singleCheck)
{
    QActionGroup *exclusiveGroup = nullptr;

    if (singleCheck && checkableMenu)
    {
        exclusiveGroup = new QActionGroup(parentMenu);
        exclusiveGroup->setExclusive(true);
    }
    for (const QJsonValue &itemValue : itemsArray)
    {
        if (!itemValue.isObject())
        {
            continue;
        }
        QJsonObject itemObj = itemValue.toObject();
        QString itemId = itemObj["itemId"].toString();
        QString itemText = itemObj["itemText"].toString();
        bool isActive = itemObj["isActive"].toBool(true);
        if (itemText.isEmpty())
        {
            continue;
        }
        QAction *action = parentMenu->addAction(itemText);
        if (!itemId.isEmpty())
        {
            action->setData(itemId);
        }
        action->setEnabled(isActive);
        if (checkableMenu)
        {
            action->setCheckable(true);
            if (itemObj.contains("checked"))
            {
                bool checked = itemObj["checked"].toBool(false);
                action->setChecked(checked);
            }
            if (singleCheck && exclusiveGroup)
            {
                exclusiveGroup->addAction(action);
            }
        }
        if (itemObj.contains("items") && itemObj["items"].isArray())
        {
            QMenu *subMenu = new QMenu(itemText, parentMenu);
            action->setMenu(subMenu);
            QJsonArray subItemsArray = itemObj["items"].toArray();
            parseMenuItemsArray(subMenu, subItemsArray, checkableMenu, singleCheck);
        }
        connect(action, &QAction::triggered, this, [this, action, itemId]
        {
            emit this->extra_menu_call(itemId, action->isChecked());
        });
    }
}
void Plugin_Item_Widget::P_save(QSettings *settings, QString Token)
{
    Plugin_Widget::P_save(settings, Token);
}
void Plugin_Item_Widget::p_load(QSettings *settings, QString Token)
{
    Plugin_Widget::p_load(settings, Token);
    tips_always_show_action->setChecked(root->tips_always_show);
    popup_always_show_action->setChecked(root->popup_always_show);
    force_tips_follow_action->setChecked(root->tips_always_show);
    force_popup_follow_action->setChecked(root->popup_always_show);
    disable_plugin_action->setChecked(root->plugin_disabled);
}
void Plugin_Item_Widget::contextMenuEvent(QContextMenuEvent *event)
{
    bool is_tray = root->is_tray_plugin();

    if (is_tray)//libtray.so关小黑物里
    {
        if (event->reason() == QContextMenuEvent::Reason::Mouse)
        {
            return;
        }
    }

    if (save_ptr)
    {
        if (carrier->geometry().contains(event->pos() - this->get_self()->pos()) && use_plugin_context)
        {
            plugin_extra_context_menu->exec(mapToGlobal(event->pos()));
            return;
        }
    }

    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    context_menu_event(know_what);
}
void Plugin_Item_Widget::plugin_position_gui_update()
{
    switch (root->plugin_position)
    {
    case 0:
    {
        set_top_position->setChecked(true);
        set_right_position->setChecked(false);
        set_bottom_position->setChecked(false);
        set_left_position->setChecked(false);
        root->update_plugin();
        break;
    }
    case 1:
    {
        set_top_position->setChecked(false);
        set_right_position->setChecked(true);
        set_bottom_position->setChecked(false);
        set_left_position->setChecked(false);
        root->update_plugin();
        break;
    }
    case 2:
    {
        set_top_position->setChecked(false);
        set_right_position->setChecked(false);
        set_bottom_position->setChecked(true);
        set_left_position->setChecked(false);
        root->update_plugin();
        break;
    }
    case 3:
    {
        set_top_position->setChecked(false);
        set_right_position->setChecked(false);
        set_bottom_position->setChecked(false);
        set_left_position->setChecked(true);
        root->update_plugin();
        break;
    }
    }
}
void Plugin_Item_Widget::update_follow_carriers()
{
    QPoint my_global_center_bottom = this->mapToGlobal(QPoint(this->width() / 2, this->height()));
    if (root->tips_always_follow && root->tips_carrier)
    {
        QWidget *p = root->tips_carrier->parentWidget();
        if (p)
        {
            QPoint global_target = my_global_center_bottom - QPoint(root->tips_carrier->width() / 2, 0);
            QPoint local = p->mapFromGlobal(global_target);
            root->tips_carrier->QWidget::move(local);
        }
    }
    if (root->popup_always_follow && root->popup_carrier)
    {
        QWidget *p = root->popup_carrier->parentWidget();
        if (p)
        {
            QPoint global_target = my_global_center_bottom - QPoint(root->popup_carrier->width() / 2, 0);
            QPoint local = p->mapFromGlobal(global_target);
            root->popup_carrier->QWidget::move(local);
        }
    }
}
void Plugin_Item_Widget::context_menu_event(QAction *know_what)
{
    if (!know_what) return;
    if (know_what == set_plugin_path_action)
    {
        QString plugin_filename = QFileDialog::getOpenFileName(nullptr, tr("获取插件"), QDir::homePath(), tr("插件") + "(*.so);;" + tr("所有文件") + "(*.*)");
        emit Call_X11_Raise();
        if (!plugin_filename.isEmpty())
        {
            QFileInfo fileinfo(plugin_filename);
            if (fileinfo.isReadable())
            {
                root->plugin_path = plugin_filename;
                root->load_plugin(plugin_filename);
            }
        }
    }
    else if (know_what == tips_always_show_action)
    {
        root->tips_always_show = tips_always_show_action->isChecked();
        if (root->tips_always_show)
        {
            root->tips_carrier->call_to_show();
        }
        else
        {
            root->tips_carrier->hide();
        }
    }
    else if (know_what == popup_always_show_action)
    {
        root->popup_always_show = popup_always_show_action->isChecked();
        if (root->popup_always_show)
        {
            root->popup_carrier->call_to_show();
        }
        else
        {
            root->popup_carrier->hide();
        }
    }
    else if (know_what == force_tips_follow_action)
    {
        root->tips_always_follow = force_tips_follow_action->isChecked();
        update_follow_carriers();
    }
    else if (know_what == force_popup_follow_action)
    {
        root->popup_always_follow = force_popup_follow_action->isChecked();
        update_follow_carriers();
    }
    else if (know_what == disable_plugin_action)
    {
        root->plugin_disabled = disable_plugin_action->isChecked();
        root->disable_plugin_update();
    }
    else if (know_what == only_hide_widget_action)//改制
    {
        emit real_close_event();
    }
    else if (know_what == update_plugin_action)
    {
        root->update_plugin();
    }
    else if (know_what == follow_plugin_show_action)
    {
        if (root->isV_2_0_0_Plugin())
        {
#ifdef USE_DTK
            PluginsItemInterface_V_2_0_0 *plugin_interface = root->get_interface_V_2_0_0();
            if (plugin_interface)
            {
                if (root->item_widget)
                {
                    root->item_carrier->plugin_set_size(plugin_interface);
                    root->item_carrier->call_to_show();
                }
                if (root->tips_widget)
                {
                    root->tips_carrier->plugin_set_size(plugin_interface);
                    if (root->tips_always_show) root->tips_carrier->call_to_show();
                }
                if (root->popup_widget)
                {
                    root->popup_carrier->plugin_set_size(plugin_interface);
                    if (root->popup_always_show) root->popup_carrier->call_to_show();
                }
                return;
            }
#endif
        }
        else
        {
            PluginsItemInterface *plugin_interface = root->get_interface();
            if (plugin_interface)
            {
                if (root->item_widget)
                {
                    root->item_carrier->plugin_set_size(plugin_interface);
                    root->item_carrier->call_to_show();
                }
                if (root->tips_widget)
                {
                    root->tips_carrier->plugin_set_size(plugin_interface);
                    if (root->tips_always_show) root->tips_carrier->call_to_show();
                }
                if (root->popup_widget)
                {
                    root->popup_carrier->plugin_set_size(plugin_interface);
                    if (root->popup_always_show) root->popup_carrier->call_to_show();
                }
                return;
            }
        }

        if (root->item_widget)
        {
            root->item_carrier->plugin_set_size();
            root->item_carrier->call_to_show();
        }
        if (root->tips_widget)
        {
            root->tips_carrier->plugin_set_size();
            if (root->tips_always_show) root->tips_carrier->call_to_show();
        }
        if (root->popup_widget)
        {
            root->popup_carrier->plugin_set_size();
            if (root->popup_always_show) root->popup_carrier->call_to_show();
        }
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
    else if (know_what == set_top_position)
    {
        set_top_position->setChecked(true);
        set_right_position->setChecked(false);
        set_bottom_position->setChecked(false);
        set_left_position->setChecked(false);
        root->plugin_position = Dock::Position::Top;
        root->update_plugin();
    }
    else if (know_what == set_right_position)
    {
        set_top_position->setChecked(false);
        set_right_position->setChecked(true);
        set_bottom_position->setChecked(false);
        set_left_position->setChecked(false);
        root->plugin_position = Dock::Position::Right;
        root->update_plugin();
    }
    else if (know_what == set_bottom_position)
    {
        set_top_position->setChecked(false);
        set_right_position->setChecked(false);
        set_bottom_position->setChecked(true);
        set_left_position->setChecked(false);
        root->plugin_position = Dock::Position::Bottom;
        root->update_plugin();
    }
    else if (know_what == set_left_position)
    {
        set_top_position->setChecked(false);
        set_right_position->setChecked(false);
        set_bottom_position->setChecked(false);
        set_left_position->setChecked(true);
        root->plugin_position = Dock::Position::Left;
        root->update_plugin();
    }
    else
    {
        basic_action_func(know_what);
        if (this->plugin_action_sender)
        {
            plugin_action_sender->Send_Ptr(know_what);
        }
    }
}
void Plugin_Item_Widget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton)
    {
        bool is_tray = root->is_tray_plugin();
        if (is_tray)
        {
            if (save_ptr)
            {
                if (carrier->geometry().contains(event->pos() - this->get_self()->pos()) && use_plugin_context)
                {
                    plugin_extra_context_menu->exec(mapToGlobal(event->pos()));
                    return;
                }
            }

            QAction *know_what = menu->exec(mapToGlobal(event->pos()));
            context_menu_event(know_what);
            event->accept();
            return;
        }
    }

    press_event_point = event->globalPos();
    mouse_pressed = true;

    Plugin_Widget::mousePressEvent(event);
}
void Plugin_Item_Widget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        if (press_event_point == event->globalPos())
        {
            emit Released();
        }
        if (carrier->geometry().contains(event->pos() - this->get_self()->pos()) && press_event_point == event->globalPos())
        {
            root->click_call();
        }
    }
    mouse_pressed = false;
    mouse_in = true;
    if (save_ptr) save_ptr->update();
    hover_timer->start();
    Plugin_Widget::mouseReleaseEvent(event);
}
void Plugin_Item_Widget::enterEvent(QEvent *event)
{
    mouse_in = true;
    if (save_ptr) save_ptr->update();
    hover_timer->start();
    Plugin_Widget::enterEvent(event);
}
void Plugin_Item_Widget::leaveEvent(QEvent *event)
{
    mouse_in = false;
    Plugin_Widget::leaveEvent(event);
    emit Hover_end();
}
void Plugin_Item_Widget::moveEvent(QMoveEvent *)
{
    update_follow_carriers();
    sync_tray_top_window_position();
}
void Plugin_Item_Widget::resizeEvent(QResizeEvent *)
{
    update_follow_carriers();
    sync_tray_top_window_position();
}
