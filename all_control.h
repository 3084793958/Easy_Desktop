#ifndef ALL_CONTROL_H
#define ALL_CONTROL_H
#include "desktop_background.h"
#include "desktop_main.h"
#include "setting_widget.h"
#include "experimental_settings.h"

#ifdef USE_PLATFORM_WIN32
#  include <QLocalServer>
#  include <QLocalSocket>
#  include <QJsonDocument>
#  include <QJsonObject>
#  include <QJsonArray>
#endif

class All_Control : public QWidget
{
    Q_OBJECT
public:
    explicit All_Control(QWidget *parent = nullptr, QApplication *m_app = nullptr, QString m_load_path = "", QString m_translation_path = "", int m_workspace = 0, int m_dbus_id = 0, bool m_always_refresh_screen_size = true, QRect m_screen_geometry = QApplication::desktop()->geometry(), QString m_icon_theme_path = "");
    ~All_Control();
    void Update_Widget();
    QApplication *app = nullptr;
    QList<QTranslator *> customTranslator_list = {};
    QString load_path = QDir::homePath() + "/.local/lib/easy_desktop/config.ini";
    QString translation_path = "";
    bool stay_on_top = true;
    int on_top_time = 5000;
    bool workspace_donotshow = false;
    int workspace = 0;
    int dbus_id = 0;
    int keyscan_timer = 20;
    bool always_refresh_screen_size = true;
    bool allow_drop = true;
    bool save_data_in_tmp = true;


    QColor  theme_color = QColor(0, 129, 255, 255);
    QColor  theme_background_color = QColor(255, 255, 255, 75);
    QColor  theme_text_color = QColor(0, 0, 0, 255);
    QColor  select_text_color = QColor(255, 255, 255, 255);
    QColor  disabled_text_color = QColor(131, 136, 139, 255);
    QString checked_icon_path = ":/base/this.svg";
    QString checked_and_selected_icon_path = ":/base/this.svg";

    int     radius = 10;
    int     icon_size = 20;
    QColor  separator_color = QColor(150, 150, 150, 125);
    int     min_width = 160;
    int     on_blurring_type = 0;
    QFont   text_font = QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont);

    QColor  menu_outline_color = QColor(120, 120, 120);
    int     menu_outline_width = -1;

    int     blur_radius = 4;

    QColor highlight_color = QColor(0, 129, 255, 255);


    QRect screen_geometry = QApplication::desktop()->geometry();
    QString icon_theme_path = "";
    QString     m_default_icon_theme_name      = "";
    QStringList m_default_icon_search_paths    = {};
    QStringList m_default_icon_fallback_paths  = {};
    bool        m_icon_theme_default_cached    = false;
    bool        m_icon_theme_customized       = false;

#ifdef USE_PLATFORM_WIN32
    QString file_open_way_process = "explorer.exe";
    QString file_open_path_process = "explorer.exe /select,%F";
    QString file_open_info_process = "rundll32.exe shell32.dll,Control_RunDLL";
    QString terminal_process = "wt.exe -d";
    QString compressor_process = "7z a -tzip %F.zip %F";
    QString compressor_zip_process = "7z a -tzip %F.zip %F";
    QString compressor_7z_process = "7z a -t7z %F.7z %F";
    QString compressor_extract_process = "7z x %F";
    QString compressor_extract_here_process = "7z x %F -o.";
    QString compressor_extract_to_specifypath_process = "7z x %F -o%F.dir";
#else
    QString file_open_way_process = "dde-file-manager -d -o";
    QString file_open_path_process = "dde-file-manager --show-item";
    QString file_open_info_process = "dde-file-manager -p";
    QString terminal_process = "deepin-terminal -w";
    QString compressor_process = "deepin-compressor %F compress";
    QString compressor_zip_process = "deepin-compressor %F compress_to_zip";
    QString compressor_7z_process = "deepin-compressor %F compress_to_7z";

    QString compressor_extract_process = "deepin-compressor %F extract";
    QString compressor_extract_here_process = "deepin-compressor %F extract_here";
    QString compressor_extract_to_specifypath_process = "deepin-compressor %F extract_to_specifypath";
#endif

    /// Wayland 下鼠标效果壁纸不可用
    bool mouse_effect_supported = true;

    void Move_To_Workspace(int human_index);
    void Refresh_geometry(QRect geometry);
    void Update_Icon_Theme();

    void update_style();
private:
    int desktop_width;
    int desktop_height;
    Desktop_Background *background = new Desktop_Background(this);
    Desktop_Main *main_desktop = new Desktop_Main(this);
    Setting_Widget *setting_widget = new Setting_Widget;
    Experimental_Settings *experimental_settings = new Experimental_Settings;
    QTimer *stay_on_top_timer = new QTimer(this);
    QTimer *workspace_timer = new QTimer(this);
    QTimer *auto_save_timer = new QTimer(this);
#ifdef USE_PLATFORM_WIN32
    QLocalServer *m_localServer = nullptr;
#endif
private slots:
    void dbus_slot(const QVariantList &message);
};

#endif // ALL_CONTROL_H
