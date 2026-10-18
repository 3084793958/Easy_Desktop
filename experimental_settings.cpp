#include "experimental_settings.h"
#include "core/tools/my_x11_libs.h"
#include "core/tools/trans/trans_sender.h"
#include <QDir>
#include <QFileDialog>
#include <QApplication>
#include <QColorDialog>
#include <QDesktopWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>

#include "core/dialog/theme_style_dialog.h"
#include "core/dialog/libraryload_dialog.h"

Experimental_Settings::Experimental_Settings(QWidget *parent)
    : QWidget(parent)
{
    this->setMinimumSize(300, 500);
    this->setWindowTitle(tr("实验设置"));

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(6);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    auto addRow = [&](QLayout *layout)
    {
        mainLayout->addLayout(layout);
    };

    QHBoxLayout *row0 = new QHBoxLayout;
    row0->addWidget(load_path_label);
    row0->addWidget(load_path_edit, 1);
    row0->addWidget(set_load_path);
    addRow(row0);

    QHBoxLayout *row1 = new QHBoxLayout;
    row1->addWidget(workspace_label);
    row1->addWidget(workspace_box, 1);
    row1->addWidget(dbus_id_label);
    row1->addWidget(dbus_id_edit, 1);
    addRow(row1);

    QHBoxLayout *row3 = new QHBoxLayout;
    row3->addWidget(stay_on_top_box);
    row3->addWidget(stay_on_top_timer_label);
    row3->addWidget(stay_on_top_timer_edit, 1);
    row3->addWidget(allow_drop_box);

    addRow(row3);

    QHBoxLayout *row4 = new QHBoxLayout;
    row4->addWidget(keyscan_label);
    row4->addWidget(keyscan_timer_edit, 1);
    row4->addWidget(save_data_in_tmp_box);
    addRow(row4);

    QHBoxLayout *row7 = new QHBoxLayout;
    row7->addWidget(file_open_way_label);
    row7->addWidget(file_open_way_edit, 1);
    addRow(row7);

    QHBoxLayout *row8 = new QHBoxLayout;
    row8->addWidget(file_path_way_label);
    row8->addWidget(file_path_way_edit, 1);
    addRow(row8);

    QHBoxLayout *row9 = new QHBoxLayout;
    row9->addWidget(file_info_way_label);
    row9->addWidget(file_info_way_edit, 1);
    addRow(row9);

    QHBoxLayout *row10 = new QHBoxLayout;
    row10->addWidget(open_terminal_label);
    row10->addWidget(open_terminal_edit, 1);
    addRow(row10);

    QHBoxLayout *row11 = new QHBoxLayout;
    row11->addWidget(compressor_label);
    row11->addWidget(compressor_edit, 1);
    addRow(row11);

    QHBoxLayout *row12 = new QHBoxLayout;
    row12->addWidget(compressor_zip_label);
    row12->addWidget(compressor_zip_edit, 1);
    addRow(row12);

    QHBoxLayout *row13 = new QHBoxLayout;
    row13->addWidget(compressor_7z_label);
    row13->addWidget(compressor_7z_edit, 1);
    addRow(row13);

    QHBoxLayout *row14 = new QHBoxLayout;
    row14->addWidget(compressor_extract_label);
    row14->addWidget(compressor_extract_edit, 1);
    addRow(row14);

    QHBoxLayout *row15 = new QHBoxLayout;
    row15->addWidget(compressor_extract_here_label);
    row15->addWidget(compressor_extract_here_edit, 1);
    addRow(row15);

    QHBoxLayout *row16 = new QHBoxLayout;
    row16->addWidget(compressor_extract_to_specifypath_label);
    row16->addWidget(compressor_extract_to_specifypath_edit, 1);
    addRow(row16);

    QHBoxLayout *row17 = new QHBoxLayout;
    row17->addWidget(geometry_label);
    row17->addWidget(geometry_edit, 1);
    row17->addWidget(always_refresh);
    addRow(row17);

    QHBoxLayout *row18 = new QHBoxLayout;
    row18->addWidget(libraryLoad_button);
    row18->addWidget(set_theme_color_button);
    row18->addWidget(set_translation_path);
    row18->addWidget(set_icon_theme_button);
    row18->addWidget(update_button);
    addRow(row18);

    workspace_box->setRange(0, 2147483647);
    workspace_box->setValue(0);
    stay_on_top_timer_edit->setRange(10, 2147483647);
    stay_on_top_timer_edit->setValue(5000);
    keyscan_timer_edit->setRange(10, 2147483647);
    keyscan_timer_edit->setValue(20);
    dbus_id_edit->setRange(-1, 2147483647);
    dbus_id_edit->setValue(-1);
    load_path_edit->setPlaceholderText(QDir::homePath() + "/.local/lib/easy_desktop/config.ini");

    connect(update_button, &QPushButton::clicked, this, &Experimental_Settings::send_data);

    connect(set_load_path, &QPushButton::clicked, this, [=]()
    {
        QString filename = QFileDialog::getOpenFileName(nullptr,
                                                         tr("获取配置文件"),
                                                         QDir::homePath(),
                                                         tr("配置文件") + "(*.ini);;" + tr("所有文件") + "(*.*)");
        My_X11_Libs::X11_Raise();
        if (!filename.isEmpty())
        {
            load_path_edit->setText(filename);
        }
    });

    connect(libraryLoad_button, &QPushButton::clicked, this, [=]()
    {
        LibraryLoad_Dialog::showDialog(
            nullptr,
            defaultPath_Qt5Network      ,
            defaultPath_Qt5Pdf          ,
            defaultPath_Qt5Svg          ,
            defaultPath_KF5WindowSystem ,
            defaultPath_libpulse        ,
            defaultPath_libpulse_simple ,
            defaultPath_libasound       ,
            defaultPath_libcairo        ,
            defaultPath_libarchive      ,
            defaultPath_librsvg         ,
            defaultPath_libglib         ,
            defaultPath_dbus1           ,
            defaultPath_X11             ,
            defaultPath_Xext            ,
            defaultPath_Poppler         ,
            defaultPath_libavformat     ,
            defaultPath_libavcodec      ,
            defaultPath_libavutil       ,
            defaultPath_libswscale      ,
            defaultPath_libswresample   ,
            defaultPath_libavfilter     ,
            defaultPath_wayland_client  ,
            size_QNetworkAccessManager  ,
            size_QNetworkRequest        ,
            size_QPdfDocument           ,
            size_QPdfPageNavigation     ,
            size_QSvgRenderer           ,
            size_poppler_image          ,
            size_poppler_page_renderer  ,
            [this](
                    QString m_defaultPath_Qt5Network      ,
                    QString m_defaultPath_Qt5Pdf          ,
                    QString m_defaultPath_Qt5Svg          ,
                    QString m_defaultPath_KF5WindowSystem ,
                    QString m_defaultPath_libpulse        ,
                    QString m_defaultPath_libpulse_simple ,
                    QString m_defaultPath_libasound       ,
                    QString m_defaultPath_libcairo        ,
                    QString m_defaultPath_libarchive      ,
                    QString m_defaultPath_librsvg         ,
                    QString m_defaultPath_libglib         ,
                    QString m_defaultPath_dbus1           ,
                    QString m_defaultPath_X11             ,
                    QString m_defaultPath_Xext            ,
                    QString m_defaultPath_Poppler         ,
                    QString m_defaultPath_libavformat     ,
                    QString m_defaultPath_libavcodec      ,
                    QString m_defaultPath_libavutil       ,
                    QString m_defaultPath_libswscale      ,
                    QString m_defaultPath_libswresample   ,
                    QString m_defaultPath_libavfilter     ,
                    QString m_defaultPath_wayland_client  ,
                    size_t  m_size_QNetworkAccessManager  ,
                    size_t  m_size_QNetworkRequest        ,
                    size_t  m_size_QPdfDocument           ,
                    size_t  m_size_QPdfPageNavigation     ,
                    size_t  m_size_QSvgRenderer           ,
                    size_t  m_size_poppler_image          ,
                    size_t  m_size_poppler_page_renderer
                )
            {
                defaultPath_Qt5Network      = m_defaultPath_Qt5Network      ;
                defaultPath_Qt5Pdf          = m_defaultPath_Qt5Pdf          ;
                defaultPath_Qt5Svg          = m_defaultPath_Qt5Svg          ;
                defaultPath_KF5WindowSystem = m_defaultPath_KF5WindowSystem ;
                defaultPath_libpulse        = m_defaultPath_libpulse        ;
                defaultPath_libpulse_simple = m_defaultPath_libpulse_simple ;
                defaultPath_libasound       = m_defaultPath_libasound       ;
                defaultPath_libcairo        = m_defaultPath_libcairo        ;
                defaultPath_libarchive      = m_defaultPath_libarchive      ;
                defaultPath_librsvg         = m_defaultPath_librsvg         ;
                defaultPath_libglib         = m_defaultPath_libglib         ;
                defaultPath_dbus1           = m_defaultPath_dbus1           ;
                defaultPath_X11             = m_defaultPath_X11             ;
                defaultPath_Xext            = m_defaultPath_Xext            ;
                defaultPath_Poppler         = m_defaultPath_Poppler         ;
                defaultPath_libavformat     = m_defaultPath_libavformat     ;
                defaultPath_libavcodec      = m_defaultPath_libavcodec      ;
                defaultPath_libavutil       = m_defaultPath_libavutil       ;
                defaultPath_libswscale      = m_defaultPath_libswscale      ;
                defaultPath_libswresample   = m_defaultPath_libswresample   ;
                defaultPath_libavfilter     = m_defaultPath_libavfilter     ;
                defaultPath_wayland_client  = m_defaultPath_wayland_client  ;
                size_QNetworkAccessManager  = m_size_QNetworkAccessManager  ;
                size_QNetworkRequest        = m_size_QNetworkRequest        ;
                size_QPdfDocument           = m_size_QPdfDocument           ;
                size_QPdfPageNavigation     = m_size_QPdfPageNavigation     ;
                size_QSvgRenderer           = m_size_QSvgRenderer           ;
                size_poppler_image          = m_size_poppler_image          ;
                size_poppler_page_renderer  = m_size_poppler_page_renderer  ;
            },
            nullptr,
            &libraryLoad_dialogUpdateFunc
        );
    });

    connect(set_theme_color_button, &QPushButton::clicked, this, [=]()
    {
        Theme_Style_Dialog::showDialog(nullptr,
            m_theme_color, m_theme_background_color, m_theme_text_color,
            m_select_text_color, m_disabled_text_color,
            m_checked_icon_path, m_checked_and_selected_icon_path,
            m_radius, m_icon_size, m_separator_color,
            m_min_width, m_on_blurring_type, m_text_font,
            m_menu_outline_color, m_menu_outline_width,
            m_blur_radius, m_highlight_color,
            [this](
                QColor  mm_theme_color,
                QColor  mm_theme_background_color,
                QColor  mm_theme_text_color,
                QColor  mm_select_text_color,
                QColor  mm_disabled_text_color,
                QString mm_checked_icon_path,
                QString mm_checked_and_selected_icon_path,
                int     mm_radius,
                int     mm_icon_size,
                QColor  mm_separator_color,
                int     mm_min_width,
                int     mm_on_blurring_type,
                QFont   mm_text_font,
                QColor  mm_menu_outline_color,
                int     mm_menu_outline_width,
                int     mm_blur_radius,
                QColor  mm_highlight_color
            )
            {
                m_theme_color                    = mm_theme_color                   ;
                m_theme_background_color         = mm_theme_background_color        ;
                m_theme_text_color               = mm_theme_text_color              ;
                m_select_text_color              = mm_select_text_color             ;
                m_disabled_text_color            = mm_disabled_text_color           ;
                m_checked_icon_path              = mm_checked_icon_path             ;
                m_checked_and_selected_icon_path = mm_checked_and_selected_icon_path;
                m_radius                         = mm_radius                        ;
                m_icon_size                      = mm_icon_size                     ;
                m_separator_color                = mm_separator_color               ;
                m_min_width                      = mm_min_width                     ;
                m_on_blurring_type               = mm_on_blurring_type              ;
                m_text_font                      = mm_text_font                     ;
                m_menu_outline_color             = mm_menu_outline_color            ;
                m_menu_outline_width             = mm_menu_outline_width            ;
                m_blur_radius                    = mm_blur_radius                   ;
                m_highlight_color                = mm_highlight_color               ;
            },
            nullptr);
    });

    connect(set_translation_path, &QPushButton::clicked, this, [=]
    {
        QString save_path = m_translation_path;
        m_dialog->Setup(
            {"设置翻译",
             "设置翻译文件\n使用 换行符 分隔不同的翻译文件\n':/base/qtbase_zh_CN.qm'为基础QT中文翻译",
             staticMetaObject.className()},
            {tr("设置翻译"),
             tr("设置翻译文件\n使用 换行符 分隔不同的翻译文件\n':/base/qtbase_zh_CN.qm'为基础QT中文翻译")},
            save_path.replace("|", "\n"),
            [this]()
            {
                m_translation_path = m_dialog->getText().replace("\n", "|");
            },
            nullptr
        );
    });

    connect(set_icon_theme_button, &QPushButton::clicked, this, [=]
    {
        QString save_path = m_icon_theme_path;
        m_dialog->Setup(
            {"Icon主题",
             "Icon主题\n使用 换行符 分隔不同的Icon主题路径\n留空则恢复默认",
             staticMetaObject.className()},
            {tr("Icon主题"),
             tr("Icon主题\n使用 换行符 分隔不同的Icon主题路径\n留空则恢复默认")},
            save_path.replace("|", "\n"),
            [this]()
            {
                m_icon_theme_path = m_dialog->getText().replace("\n", "|");
            },
            nullptr
        );
    });

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        this->setWindowTitle(tr("实验设置"));
        if (this->layout())
        {
            this->layout()->invalidate();
            this->layout()->activate();
        }
    });

    resize(500, 700);
}
Experimental_Settings::~Experimental_Settings()
{
    if (m_dialog)
    {
        m_dialog->deleteLater();
        m_dialog = nullptr;
    }
}
void Experimental_Settings::update_data()
{
    load_path_edit->setText(*load_path);
    m_translation_path = *translation_path;
    m_icon_theme_path = *icon_theme_path;
    dbus_id_edit->setValue(*dbus_id);
    keyscan_timer_edit->setValue(*keyscan_timer);
    stay_on_top_box->setCheckState(*stay_on_top ? Qt::CheckState::Checked : Qt::CheckState::Unchecked);
    stay_on_top_timer_edit->setValue(*on_top_time);
    allow_drop_box->setCheckState(*allow_drop ? Qt::CheckState::Checked : Qt::CheckState::Unchecked);
    save_data_in_tmp_box->setCheckState(*save_data_in_tmp ? Qt::CheckState::Checked : Qt::CheckState::Unchecked);
    workspace_box->setValue(*workspace);
    always_refresh->setCheckState(*always_refresh_geometry ? Qt::CheckState::Checked : Qt::CheckState::Unchecked);
    geometry_edit->setText(QString("%1,%2,%3,%4").arg(geometry->x()).arg(geometry->y()).arg(geometry->width()).arg(geometry->height()));

    file_open_way_edit->setText(*file_open_way_process);
    file_path_way_edit->setText(*file_open_path_process);
    file_info_way_edit->setText(*file_open_info_process);
    open_terminal_edit->setText(*terminal_process);
    compressor_edit->setText(*compressor_process);
    compressor_zip_edit->setText(*compressor_zip_process);
    compressor_7z_edit->setText(*compressor_7z_process);
    compressor_extract_edit->setText(*compressor_extract_process);
    compressor_extract_here_edit->setText(*compressor_extract_here_process);
    compressor_extract_to_specifypath_edit->setText(*compressor_extract_to_specifypath_process);

    m_theme_color                    = *theme_color                    ;
    m_theme_background_color         = *theme_background_color         ;
    m_theme_text_color               = *theme_text_color               ;
    m_select_text_color              = *select_text_color              ;
    m_disabled_text_color            = *disabled_text_color            ;
    m_checked_icon_path              = *checked_icon_path              ;
    m_checked_and_selected_icon_path = *checked_and_selected_icon_path ;
    m_radius                         = *radius                         ;
    m_icon_size                      = *icon_size                      ;
    m_separator_color                = *separator_color                ;
    m_min_width                      = *min_width                      ;
    m_on_blurring_type               = *on_blurring_type               ;
    m_text_font                      = *text_font                      ;
    m_menu_outline_color             = *menu_outline_color             ;
    m_menu_outline_width             = *menu_outline_width             ;
    m_blur_radius                    = *blur_radius                    ;
    m_highlight_color                = *highlight_color                ;

    defaultPath_Qt5Network       = Global_Loader::defaultPath_Qt5Network      ;
    defaultPath_Qt5Pdf           = Global_Loader::defaultPath_Qt5Pdf          ;
    defaultPath_Qt5Svg           = Global_Loader::defaultPath_Qt5Svg          ;
    defaultPath_KF5WindowSystem  = Global_Loader::defaultPath_KF5WindowSystem ;
    defaultPath_libpulse         = Global_Loader::defaultPath_libpulse        ;
    defaultPath_libpulse_simple  = Global_Loader::defaultPath_libpulse_simple ;
    defaultPath_libasound        = Global_Loader::defaultPath_libasound       ;
    defaultPath_libcairo         = Global_Loader::defaultPath_libcairo        ;
    defaultPath_libarchive       = Global_Loader::defaultPath_libarchive      ;
    defaultPath_librsvg          = Global_Loader::defaultPath_librsvg         ;
    defaultPath_libglib          = Global_Loader::defaultPath_libglib         ;
    defaultPath_dbus1            = Global_Loader::defaultPath_dbus1           ;
    defaultPath_X11              = Global_Loader::defaultPath_X11             ;
    defaultPath_Xext             = Global_Loader::defaultPath_Xext            ;
    defaultPath_Poppler          = Global_Loader::defaultPath_Poppler         ;
    defaultPath_libavformat      = Global_Loader::defaultPath_libavformat     ;
    defaultPath_libavcodec       = Global_Loader::defaultPath_libavcodec      ;
    defaultPath_libavutil        = Global_Loader::defaultPath_libavutil       ;
    defaultPath_libswscale       = Global_Loader::defaultPath_libswscale      ;
    defaultPath_libswresample    = Global_Loader::defaultPath_libswresample   ;
    defaultPath_libavfilter      = Global_Loader::defaultPath_libavfilter     ;
    defaultPath_wayland_client   = Global_Loader::defaultPath_wayland_client  ;
    size_QNetworkAccessManager   = Global_Loader::size_QNetworkAccessManager  ;
    size_QNetworkRequest         = Global_Loader::size_QNetworkRequest        ;
    size_QPdfDocument            = Global_Loader::size_QPdfDocument           ;
    size_QPdfPageNavigation      = Global_Loader::size_QPdfPageNavigation     ;
    size_QSvgRenderer            = Global_Loader::size_QSvgRenderer           ;
    size_poppler_image           = Global_Loader::size_poppler_image          ;
    size_poppler_page_renderer   = Global_Loader::size_poppler_page_renderer  ;

    if (libraryLoad_dialogUpdateFunc)
    {
        libraryLoad_dialogUpdateFunc(
                    defaultPath_Qt5Network       ,
                    defaultPath_Qt5Pdf           ,
                    defaultPath_Qt5Svg           ,
                    defaultPath_KF5WindowSystem  ,
                    defaultPath_libpulse         ,
                    defaultPath_libpulse_simple  ,
                    defaultPath_libasound        ,
                    defaultPath_libcairo         ,
                    defaultPath_libarchive       ,
                    defaultPath_librsvg          ,
                    defaultPath_libglib          ,
                    defaultPath_dbus1            ,
                    defaultPath_X11              ,
                    defaultPath_Xext             ,
                    defaultPath_Poppler          ,
                    defaultPath_libavformat      ,
                    defaultPath_libavcodec       ,
                    defaultPath_libavutil        ,
                    defaultPath_libswscale       ,
                    defaultPath_libswresample    ,
                    defaultPath_libavfilter      ,
                    defaultPath_wayland_client   ,
                    size_QNetworkAccessManager   ,
                    size_QNetworkRequest         ,
                    size_QPdfDocument            ,
                    size_QPdfPageNavigation      ,
                    size_QSvgRenderer            ,
                    size_poppler_image           ,
                    size_poppler_page_renderer
                    );
    }
}
void Experimental_Settings::send_data()
{
    *load_path = load_path_edit->text();
    *translation_path = m_translation_path;
    *icon_theme_path = m_icon_theme_path;
    *dbus_id = dbus_id_edit->value();
    *keyscan_timer = keyscan_timer_edit->value();
    *stay_on_top = stay_on_top_box->checkState() == Qt::CheckState::Checked;
    *allow_drop = allow_drop_box->checkState() == Qt::CheckState::Checked;
    *on_top_time = stay_on_top_timer_edit->value();
    *workspace = workspace_box->value();
    *always_refresh_geometry = always_refresh->checkState() == Qt::CheckState::Checked;
    *save_data_in_tmp = save_data_in_tmp_box->checkState() == Qt::CheckState::Checked;

    if (*always_refresh_geometry)
    {
        *geometry = QApplication::desktop()->geometry();
        geometry_edit->setText(QString("%1,%2,%3,%4").arg(geometry->x()).arg(geometry->y()).arg(geometry->width()).arg(geometry->height()));
    }
    else
    {
        QStringList list = geometry_edit->text().split(",");
        QRect screen_geometry = QApplication::desktop()->geometry();
        if (list.count() == 4)
        {
            int x = list[0].toInt();
            int y = list[1].toInt();
            int width = list[2].toInt();
            int height = list[3].toInt();
            if (width == 0 || height == 0)
            {
                screen_geometry = QRect(x, y, screen_geometry.width(), screen_geometry.height());
            }
            else
            {
                screen_geometry = QRect(x, y, width, height);
            }
        }
        *geometry = screen_geometry;
    }

    *file_open_way_process = file_open_way_edit->text();
    *file_open_path_process = file_path_way_edit->text();
    *file_open_info_process = file_info_way_edit->text();
    *terminal_process = open_terminal_edit->text();
    *compressor_process = compressor_edit->text();
    *compressor_zip_process = compressor_zip_edit->text();
    *compressor_7z_process = compressor_7z_edit->text();
    *compressor_extract_process = compressor_extract_edit->text();
    *compressor_extract_here_process = compressor_extract_here_edit->text();
    *compressor_extract_to_specifypath_process = compressor_extract_to_specifypath_edit->text();

    *theme_color                    = m_theme_color                    ;
    *theme_background_color         = m_theme_background_color         ;
    *theme_text_color               = m_theme_text_color               ;
    *select_text_color              = m_select_text_color              ;
    *disabled_text_color            = m_disabled_text_color            ;
    *checked_icon_path              = m_checked_icon_path              ;
    *checked_and_selected_icon_path = m_checked_and_selected_icon_path ;
    *radius                         = m_radius                         ;
    *icon_size                      = m_icon_size                      ;
    *separator_color                = m_separator_color                ;
    *min_width                      = m_min_width                      ;
    *on_blurring_type               = m_on_blurring_type               ;
    *text_font                      = m_text_font                      ;
    *menu_outline_color             = m_menu_outline_color             ;
    *menu_outline_width             = m_menu_outline_width             ;
    *blur_radius                    = m_blur_radius                    ;
    *highlight_color                = m_highlight_color                ;

    Global_Loader::defaultPath_Qt5Network       = defaultPath_Qt5Network      ;
    Global_Loader::defaultPath_Qt5Pdf           = defaultPath_Qt5Pdf          ;
    Global_Loader::defaultPath_Qt5Svg           = defaultPath_Qt5Svg          ;
    Global_Loader::defaultPath_KF5WindowSystem  = defaultPath_KF5WindowSystem ;
    Global_Loader::defaultPath_libpulse         = defaultPath_libpulse        ;
    Global_Loader::defaultPath_libpulse_simple  = defaultPath_libpulse_simple ;
    Global_Loader::defaultPath_libasound        = defaultPath_libasound       ;
    Global_Loader::defaultPath_libcairo         = defaultPath_libcairo        ;
    Global_Loader::defaultPath_libarchive       = defaultPath_libarchive      ;
    Global_Loader::defaultPath_librsvg          = defaultPath_librsvg         ;
    Global_Loader::defaultPath_libglib          = defaultPath_libglib         ;
    Global_Loader::defaultPath_dbus1            = defaultPath_dbus1           ;
    Global_Loader::defaultPath_X11              = defaultPath_X11             ;
    Global_Loader::defaultPath_Xext             = defaultPath_Xext            ;
    Global_Loader::defaultPath_Poppler          = defaultPath_Poppler         ;
    Global_Loader::defaultPath_libavformat      = defaultPath_libavformat     ;
    Global_Loader::defaultPath_libavcodec       = defaultPath_libavcodec      ;
    Global_Loader::defaultPath_libavutil        = defaultPath_libavutil       ;
    Global_Loader::defaultPath_libswscale       = defaultPath_libswscale      ;
    Global_Loader::defaultPath_libswresample    = defaultPath_libswresample   ;
    Global_Loader::defaultPath_libavfilter      = defaultPath_libavfilter     ;
    Global_Loader::defaultPath_wayland_client   = defaultPath_wayland_client  ;
    Global_Loader::size_QNetworkAccessManager   = size_QNetworkAccessManager  ;
    Global_Loader::size_QNetworkRequest         = size_QNetworkRequest        ;
    Global_Loader::size_QPdfDocument            = size_QPdfDocument           ;
    Global_Loader::size_QPdfPageNavigation      = size_QPdfPageNavigation     ;
    Global_Loader::size_QSvgRenderer            = size_QSvgRenderer           ;
    Global_Loader::size_poppler_image           = size_poppler_image          ;
    Global_Loader::size_poppler_page_renderer   = size_poppler_page_renderer  ;

    emit has_sended();
}
void Experimental_Settings::load(QSettings *settings)
{
    settings->beginGroup("Experimental_Settings");
    m_dialog->p_load_no_text(settings, "Experimental_dialog_");
    settings->endGroup();
}
void Experimental_Settings::save(QSettings *settings)
{
    settings->beginGroup("Experimental_Settings");
    m_dialog->p_save_no_text(settings, "Experimental_dialog_");
    settings->endGroup();
}
