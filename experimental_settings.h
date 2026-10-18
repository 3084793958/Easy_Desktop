#ifndef EXPERIMENTAL_SETTINGS_H
#define EXPERIMENTAL_SETTINGS_H
#include "core/dialog/multilinetextinputdialog.h"
#include "core/tools/trans/trans_action.h"
#include <QSpinBox>
#include <QLineEdit>
#include "core/libraryload/global_loader.h"
#include <stddef.h>

class Experimental_Settings : public QWidget
{
    Q_OBJECT
public:
    explicit Experimental_Settings(QWidget *parent = nullptr);
    ~Experimental_Settings();

    QLabel *load_path_label = new Trans_Label(tr("配置文件:"), "配置文件:", this->metaObject()->className(), this);
    QLineEdit *load_path_edit = new QLineEdit(this);
    QPushButton *set_load_path = new Trans_PushButton(tr("设置路径"), "设置路径", this->metaObject()->className(), this);

    QPushButton *set_translation_path = new Trans_PushButton(tr("设置翻译"), "设置翻译", this->metaObject()->className(), this);

    QLabel *workspace_label = new Trans_Label(tr("工作区:"), "工作区:", this->metaObject()->className(), this);
    QSpinBox *workspace_box = new QSpinBox(this);
    QCheckBox *stay_on_top_box = new Trans_CheckBox(tr("置顶"), "置顶", this->metaObject()->className(), this);
    QLabel *stay_on_top_timer_label = new Trans_Label(tr("置顶侦测(ms):"), "置顶侦测(ms):", this->metaObject()->className(), this);
    QSpinBox *stay_on_top_timer_edit = new QSpinBox(this);
    QLabel *keyscan_label = new Trans_Label(tr("鼠标侦测(ms):"), "鼠标侦测(ms):", this->metaObject()->className(), this);
    QSpinBox *keyscan_timer_edit = new QSpinBox(this);
    QCheckBox *save_data_in_tmp_box = new Trans_CheckBox(tr("在/tmp定时储存"), "在/tmp定时储存", this->metaObject()->className(), this);
    QCheckBox *allow_drop_box = new Trans_CheckBox(tr("允许拖入"), "允许拖入", this->metaObject()->className(), this);
    QLabel *dbus_id_label = new Trans_Label(tr("dbus-id:(-1为不使用)"), "dbus-id:(-1为不使用)", this->metaObject()->className(), this);
    QSpinBox *dbus_id_edit = new QSpinBox(this);
    QLabel *geometry_label = new Trans_Label(tr("空间结构:"), "空间结构:", this->metaObject()->className(), this);
    QCheckBox *always_refresh = new Trans_CheckBox(tr("持续刷新"), "持续刷新", this->metaObject()->className(), this);
    QLineEdit *geometry_edit = new QLineEdit(this);
    QLabel *file_open_way_label = new Trans_Label(tr("[打开方式]进程(%F为文件名):"), "[打开方式]进程(%F为文件名):", this->metaObject()->className(), this);
    QLineEdit *file_open_way_edit = new QLineEdit(this);
    QLabel *file_path_way_label = new Trans_Label(tr("[打开文件位置]进程:"), "[打开文件位置]进程:", this->metaObject()->className(), this);
    QLineEdit *file_path_way_edit = new QLineEdit(this);
    QLabel *file_info_way_label = new Trans_Label(tr("[属性]进程:"), "[属性]进程:", this->metaObject()->className(), this);
    QLineEdit *file_info_way_edit = new QLineEdit(this);

    QLabel *open_terminal_label = new Trans_Label(tr("[终端]进程:"), "[终端]进程:", this->metaObject()->className(), this);
    QLineEdit *open_terminal_edit = new QLineEdit(this);
    QLabel *compressor_label = new Trans_Label(tr("[压缩]:"), "[压缩]:", this->metaObject()->className(), this);
    QLineEdit *compressor_edit = new QLineEdit(this);
    QLabel *compressor_zip_label = new Trans_Label(tr("[压缩为zip]:"), "[压缩为zip]:", this->metaObject()->className(), this);
    QLineEdit *compressor_zip_edit = new QLineEdit(this);
    QLabel *compressor_7z_label = new Trans_Label(tr("[压缩为7z]:"), "[压缩为7z]:", this->metaObject()->className(), this);
    QLineEdit *compressor_7z_edit = new QLineEdit(this);

    QLabel *compressor_extract_label = new Trans_Label(tr("[解压]:"), "[解压]:", this->metaObject()->className(), this);
    QLineEdit *compressor_extract_edit = new QLineEdit(this);
    QLabel *compressor_extract_here_label = new Trans_Label(tr("[解压到当前文件夹]:"), "[解压到当前文件夹]:", this->metaObject()->className(), this);
    QLineEdit *compressor_extract_here_edit = new QLineEdit(this);
    QLabel *compressor_extract_to_specifypath_label = new Trans_Label(tr("[解压到对应文件夹]:"), "[解压到对应文件夹]:", this->metaObject()->className(), this);
    QLineEdit *compressor_extract_to_specifypath_edit = new QLineEdit(this);

    QPushButton *libraryLoad_button = new Trans_PushButton(tr("动态加载设置"), "动态加载设置", this->metaObject()->className(), this);
    QPushButton *set_theme_color_button = new Trans_PushButton(tr("颜色设置"), "颜色设置", this->metaObject()->className(), this);
    QPushButton *set_icon_theme_button = new Trans_PushButton(tr("Icon主题"), "Icon主题", this->metaObject()->className(), this);

    QPushButton *update_button = new Trans_PushButton(tr("更新"), "更新", this->metaObject()->className(), this);

    void update_data();
    void send_data();
    bool has_been_set = false;
signals:
    void has_sended();
public:
    QString *load_path = nullptr;
    QString *translation_path = nullptr;
    QString *icon_theme_path = nullptr;
    QString m_icon_theme_path = "";
    QString m_translation_path = "";
    int *workspace = nullptr;
    bool *stay_on_top = nullptr;
    int *on_top_time = nullptr;
    int *dbus_id = nullptr;
    int *keyscan_timer = nullptr;
    QRect *geometry = nullptr;
    bool *always_refresh_geometry = nullptr;
    bool *allow_drop = nullptr;
    QString *file_open_way_process;
    QString *file_open_path_process;
    QString *file_open_info_process;
    QString *terminal_process = nullptr;
    QString *compressor_process = nullptr;
    QString *compressor_zip_process = nullptr;
    QString *compressor_7z_process = nullptr;
    QString *compressor_extract_process = nullptr;
    QString *compressor_extract_here_process = nullptr;
    QString *compressor_extract_to_specifypath_process = nullptr;

    bool *save_data_in_tmp = nullptr;

    void load(QSettings *settings);
    void save(QSettings *settings);

    QColor  *theme_color                    = nullptr;
    QColor  *theme_background_color         = nullptr;
    QColor  *theme_text_color               = nullptr;
    QColor  *select_text_color              = nullptr;
    QColor  *disabled_text_color            = nullptr;
    QString *checked_icon_path              = nullptr;
    QString *checked_and_selected_icon_path = nullptr;
    int     *radius                         = nullptr;
    int     *icon_size                      = nullptr;
    QColor  *separator_color                = nullptr;
    int     *min_width                      = nullptr;
    int     *on_blurring_type               = nullptr;
    QFont   *text_font                      = nullptr;
    QColor  *menu_outline_color             = nullptr;
    int     *menu_outline_width             = nullptr;
    int     *blur_radius                    = nullptr;
    QColor  *highlight_color                = nullptr;

private:
    QColor  m_theme_color = QColor(0, 129, 255, 255);
    QColor  m_theme_background_color = QColor(255, 255, 255, 75);
    QColor  m_theme_text_color = QColor(0, 0, 0, 255);
    QColor  m_select_text_color = QColor(255, 255, 255, 255);
    QColor  m_disabled_text_color = QColor(131, 136, 139, 255);
    QString m_checked_icon_path = ":/base/this.svg";
    QString m_checked_and_selected_icon_path = ":/base/this.svg";
    int     m_radius = 10;
    int     m_icon_size = 20;
    QColor  m_separator_color = QColor(150, 150, 150, 125);
    int     m_min_width = 160;
    int     m_on_blurring_type = 0;
    QFont   m_text_font = QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont);
    QColor  m_menu_outline_color = QColor(120, 120, 120);
    int     m_menu_outline_width = 0;
    int     m_blur_radius = 4;
    QColor  m_highlight_color = QColor(0, 129, 255, 255);

    QString defaultPath_Qt5Network       = Global_Loader::defaultPath_Qt5Network      ;
    QString defaultPath_Qt5Pdf           = Global_Loader::defaultPath_Qt5Pdf          ;
    QString defaultPath_Qt5Svg           = Global_Loader::defaultPath_Qt5Svg          ;
    QString defaultPath_KF5WindowSystem  = Global_Loader::defaultPath_KF5WindowSystem ;
    QString defaultPath_libpulse         = Global_Loader::defaultPath_libpulse        ;
    QString defaultPath_libpulse_simple  = Global_Loader::defaultPath_libpulse_simple ;
    QString defaultPath_libasound        = Global_Loader::defaultPath_libasound       ;
    QString defaultPath_libcairo         = Global_Loader::defaultPath_libcairo        ;
    QString defaultPath_libarchive       = Global_Loader::defaultPath_libarchive      ;
    QString defaultPath_librsvg          = Global_Loader::defaultPath_librsvg         ;
    QString defaultPath_libglib          = Global_Loader::defaultPath_libglib         ;
    QString defaultPath_dbus1            = Global_Loader::defaultPath_dbus1           ;
    QString defaultPath_X11              = Global_Loader::defaultPath_X11             ;
    QString defaultPath_Xext             = Global_Loader::defaultPath_Xext            ;
    QString defaultPath_Poppler          = Global_Loader::defaultPath_Poppler         ;
    QString defaultPath_libavformat      = Global_Loader::defaultPath_libavformat     ;
    QString defaultPath_libavcodec       = Global_Loader::defaultPath_libavcodec      ;
    QString defaultPath_libavutil        = Global_Loader::defaultPath_libavutil       ;
    QString defaultPath_libswscale       = Global_Loader::defaultPath_libswscale      ;
    QString defaultPath_libswresample    = Global_Loader::defaultPath_libswresample   ;
    QString defaultPath_libavfilter      = Global_Loader::defaultPath_libavfilter     ;
    QString defaultPath_wayland_client   = Global_Loader::defaultPath_wayland_client  ;
    size_t  size_QNetworkAccessManager   = Global_Loader::size_QNetworkAccessManager  ;
    size_t  size_QNetworkRequest         = Global_Loader::size_QNetworkRequest        ;
    size_t  size_QPdfDocument            = Global_Loader::size_QPdfDocument           ;
    size_t  size_QPdfPageNavigation      = Global_Loader::size_QPdfPageNavigation     ;
    size_t  size_QSvgRenderer            = Global_Loader::size_QSvgRenderer           ;
    size_t  size_poppler_image           = Global_Loader::size_poppler_image          ;
    size_t  size_poppler_page_renderer   = Global_Loader::size_poppler_page_renderer  ;

    std::function<void(
            QString, QString, QString, QString, QString,
            QString, QString, QString, QString, QString,
            QString, QString, QString, QString, QString,
            QString, QString, QString, QString, QString,
            QString, QString,
            size_t, size_t, size_t, size_t, size_t, size_t, size_t)> libraryLoad_dialogUpdateFunc = nullptr;
private:
    MultiLineTextInputDialog *m_dialog = new MultiLineTextInputDialog(nullptr);
};

#endif // EXPERIMENTAL_SETTINGS_H
