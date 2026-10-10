#include "core/easy_desktop_version.h"
#include "carrier_geometry_plugin_root.h"
#include "carrier_geometry_host.h"
#include "interfaces/carrier-geometry/carrier_geometry_plugin_interface.h"

#include <QFileInfo>
#include <QJsonObject>
#include <QMessageBox>

#include "core/libraryload/loader_include.hpp"

Carrier_Geometry_Plugin_Root::Carrier_Geometry_Plugin_Root(Carrier_Geometry_Host *host, QObject *parent)
    : QObject(parent)
    , m_host(host)
{
    m_loader = new QPluginLoader(this);

    connect(m_loader_seek_sender, &P_Sender::sig_Send_Data, this, [this](QVariant var)
    {
        if (!var.canConvert<QString>())
        {
            m_loader_recive_sender->Send_Ptr(nullptr);
            return;
        }
        QString loader_name = var.toString();
        if (loader_name == "Alsa_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Alsa_Loader::instance());
            return;
        }
        else if (loader_name == "Archive_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Archive_Loader::instance());
            return;
        }
        else if (loader_name == "Cairo_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Cairo_Loader::instance());
            return;
        }
        else if (loader_name == "Ffmpeg_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Ffmpeg_Loader::instance());
            return;
        }
        else if (loader_name == "Glib_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Glib_Loader::instance());
            return;
        }
        else if (loader_name == "KF5_Loader")
        {
            m_loader_recive_sender->Send_Ptr(KF5_Loader::instance());
            return;
        }
        else if (loader_name == "Multimedia_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Multimedia_Loader::instance());
            return;
        }
        else if (loader_name == "Poppler_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Poppler_Loader::instance());
            return;
        }
        else if (loader_name == "Pulse_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Pulse_Loader::instance());
            return;
        }
        else if (loader_name == "Dbus_Loader")
        {
            m_loader_recive_sender->Send_Ptr(QDbus_Loader::instance());
            return;
        }
        else if (loader_name == "QNetwork_Loader")
        {
            m_loader_recive_sender->Send_Ptr(QNetwork_Loader::instance());
            return;
        }
        else if (loader_name == "QPdf_Loader")
        {
            m_loader_recive_sender->Send_Ptr(QPdf_Loader::instance());
            return;
        }
        else if (loader_name == "QSvg_Loader")
        {
            m_loader_recive_sender->Send_Ptr(QSvg_Loader::instance());
            return;
        }
        else if (loader_name == "Rsvg_Loader")
        {
            m_loader_recive_sender->Send_Ptr(Rsvg_Loader::instance());
            return;
        }
        else if (loader_name == "X11_Loader")
        {
            m_loader_recive_sender->Send_Ptr(X11_Loader::instance());
            return;
        }
        m_loader_recive_sender->Send_Ptr(nullptr);
    });
}
Carrier_Geometry_Plugin_Root::~Carrier_Geometry_Plugin_Root()
{
    unload_plugin();
}
bool Carrier_Geometry_Plugin_Root::load_plugin(const QString &filepath)
{
    unload_plugin();
    if (filepath.isEmpty())
    {
        return false;
    }
    QFileInfo info(filepath);
    if (!info.exists())
    {
        return false;
    }
    if (!info.isReadable())
    {
        return false;
    }
    m_loader->setFileName(filepath);
    if (!m_loader->load())
    {
        return false;
    }
    QJsonObject root_obj = m_loader->metaData();
    if (root_obj.isEmpty())
    {
        m_loader->unload();
        return false;
    }
    if (!root_obj.contains("MetaData"))
    {
        m_loader->unload();
        return false;
    }
    QJsonValue meta_value = root_obj.value("MetaData");
    if (!meta_value.isObject())
    {
        m_loader->unload();
        return false;
    }
    QJsonObject meta_obj = meta_value.toObject();
    if (!meta_obj.contains("Ext_Carrier_Geometry_Plugin"))
    {
        QMessageBox::StandardButton name_ans = QMessageBox::question(
            nullptr,
            tr("是否加载"),
            filepath + "\n" + tr("该插件元数据不匹配,是否继续加载?"));
        if (name_ans != QMessageBox::Yes)
        {
            m_loader->unload();
            return false;
        }
    }
    QObject *instance = m_loader->instance();
    if (instance == nullptr)
    {
        m_loader->unload();
        return false;
    }
    Ext_Carrier_Geometry_PluginInterface *plugin =
        qobject_cast<Ext_Carrier_Geometry_PluginInterface *>(instance);
    if (plugin == nullptr)
    {
        m_loader->unload();
        return false;
    }
    if (plugin->Plugin_Version < P_Version{0, 0, 1})
    {
        m_loader->unload();
        return false;
    }
    plugin->easy_desktop_version(Easy_Desktop_Version::easy_desktop_version(), Easy_Desktop_Version::AKA_name());
    plugin->your_plugin_loader = m_loader;
    plugin->plugin_path = filepath;
    plugin->inited = true;
    m_plugin = plugin;
    m_plugin_path = filepath;
    if (m_host != nullptr)
    {
        m_host->set_plugin(m_plugin);

        m_plugin->Get_Loader(
            {"Alsa_Loader",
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
             "X11_Loader"},
            m_loader_seek_sender,
            m_loader_recive_sender);

        int count = m_host->page_count();
        for (int i = 0; i < count; ++i)
        {
            QList<Basic_Widget *> widgets = m_host->list_widgets(i);
            for (Basic_Widget *w : widgets)
            {
                if (w != nullptr)
                {
                    m_host->register_widget(w, i);
                }
            }
        }
    }
    if (m_has_style)
    {
        notify_style(m_last_theme_color,
                     m_last_theme_background_color,
                     m_last_theme_text_color,
                     m_last_select_text_color,
                     m_last_disabled_text_color,
                     m_last_checked_icon_path,
                     m_last_checked_and_selected_icon_path,
                     m_last_radius,
                     m_last_icon_size,
                     m_last_separator_color,
                     m_last_min_width,
                     m_last_on_blurring_type,
                     m_last_text_font,
                     m_last_menu_outline_color,
                     m_last_menu_outline_width,
                     m_last_blur_radius,
                     m_last_highlight_color);
    }
    return true;
}
void Carrier_Geometry_Plugin_Root::unload_plugin()
{
    if (m_host != nullptr)
    {
        m_host->set_plugin(nullptr);
    }
    if (m_plugin != nullptr)
    {
        m_plugin->clear();
        m_plugin->your_plugin_loader = nullptr;
        m_plugin->inited = false;
        m_plugin = nullptr;
    }
    if (m_loader != nullptr && m_loader->isLoaded())
    {
        m_loader->unload();
    }
    m_plugin_path.clear();
}
void Carrier_Geometry_Plugin_Root::call_plugin_settings()
{
    if (m_plugin == nullptr)
    {
        return;
    }
    m_plugin->call_settings_widget();
}
bool Carrier_Geometry_Plugin_Root::is_loaded() const
{
    return m_plugin != nullptr;
}
QString Carrier_Geometry_Plugin_Root::plugin_path() const
{
    return m_plugin_path;
}
void Carrier_Geometry_Plugin_Root::save(QSettings *settings)
{
    if (settings == nullptr)
    {
        return;
    }
    if (m_plugin_path != QStringLiteral("")) settings->setValue("carrier_geometry_plugin_path", m_plugin_path);
}
void Carrier_Geometry_Plugin_Root::load(QSettings *settings)
{
    if (settings == nullptr)
    {
        return;
    }
    QString path = settings->value("carrier_geometry_plugin_path", "").toString();
    if (path.isEmpty())
    {
        return;
    }
    load_plugin(path);
}
void Carrier_Geometry_Plugin_Root::notify_style(QColor theme_color,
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
    m_last_theme_color = theme_color;
    m_last_theme_background_color = theme_background_color;
    m_last_theme_text_color = theme_text_color;
    m_last_select_text_color = select_text_color;
    m_last_disabled_text_color = disabled_text_color;
    m_last_checked_icon_path = checked_icon_path;
    m_last_checked_and_selected_icon_path = checked_and_selected_icon_path;
    m_last_radius = radius;
    m_last_icon_size = icon_size;
    m_last_separator_color = separator_color;
    m_last_min_width = min_width;
    m_last_on_blurring_type = on_blurring_type;
    m_last_text_font = text_font;
    m_last_menu_outline_color = menu_outline_color;
    m_last_menu_outline_width = menu_outline_width;
    m_last_blur_radius = blur_radius;
    m_last_highlight_color = highlight_color;
    m_has_style = true;
    if (m_host != nullptr)
    {
        m_host->notify_style(theme_color,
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
void Carrier_Geometry_Plugin_Root::notify_trans_update()
{
    if (m_host != nullptr)
    {
        m_host->notify_trans_update();
    }
}
void Carrier_Geometry_Plugin_Root::notify_save()
{
    if (m_host != nullptr)
    {
        m_host->notify_save();
    }
}
