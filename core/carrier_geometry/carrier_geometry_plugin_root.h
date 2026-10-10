#ifndef CARRIER_GEOMETRY_PLUGIN_ROOT_H
#define CARRIER_GEOMETRY_PLUGIN_ROOT_H

#include "interfaces/carrier-geometry/carrier_geometry_types.h"
#include "interfaces/easy_desktop_class.h"

#include <QColor>
#include <QFont>
#include <QObject>
#include <QPluginLoader>
#include <QSettings>
#include <QString>

class Carrier_Geometry_Host;
class Ext_Carrier_Geometry_PluginInterface;

// 每个可载体实例持有一个, 负责加载/卸载插件, 缓存样式
class Carrier_Geometry_Plugin_Root : public QObject
{
    Q_OBJECT
public:
    explicit Carrier_Geometry_Plugin_Root(Carrier_Geometry_Host *host, QObject *parent = nullptr);
    ~Carrier_Geometry_Plugin_Root() override;

    bool load_plugin(const QString &filepath);
    void unload_plugin();
    bool is_loaded() const;
    QString plugin_path() const;

    void save(QSettings *settings);
    void load(QSettings *settings);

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
    void notify_trans_update();
    void notify_save();

    void call_plugin_settings();
private:
    Carrier_Geometry_Host *m_host = nullptr;
    QPluginLoader *m_loader = nullptr;
    Ext_Carrier_Geometry_PluginInterface *m_plugin = nullptr;
    QString m_plugin_path;
    bool m_has_style = false;
    QColor m_last_theme_color;
    QColor m_last_theme_background_color;
    QColor m_last_theme_text_color;
    QColor m_last_select_text_color;
    QColor m_last_disabled_text_color;
    QString m_last_checked_icon_path;
    QString m_last_checked_and_selected_icon_path;
    int m_last_radius = 0;
    int m_last_icon_size = 0;
    QColor m_last_separator_color;
    int m_last_min_width = 0;
    int m_last_on_blurring_type = 0;
    QFont m_last_text_font;
    QColor m_last_menu_outline_color;
    int m_last_menu_outline_width = 0;
    int m_last_blur_radius = 0;
    QColor m_last_highlight_color;
private:
    P_Sender *m_loader_seek_sender = new P_Sender(this, true, false);
    P_Sender *m_loader_recive_sender = new P_Sender(this, false, true);
};

#endif // CARRIER_GEOMETRY_PLUGIN_ROOT_H
