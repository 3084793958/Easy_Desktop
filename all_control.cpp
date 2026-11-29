#include "all_control.h"
#include "core/tools/trans/trans_sender.h"
#include <QTranslator>
#include <QGuiApplication>

#ifdef USE_PLATFORM_WIN32
#  include <QLocalServer>
#  include <QLocalSocket>
#  include <QJsonDocument>
#  include <QJsonObject>
#  include <QJsonArray>
#endif

#include "core/tools/my_linux_libs.h"
#include "core/tools/my_x11_libs.h"

#include "core/style/menustyle.h"
#include "core/tools/style/styleupdate_sender.h"
#include "core/libraryload/qdbus_loader.h"

void All_Control::Move_To_Workspace(int human_index)
{
    My_X11_Libs::Move_To_Workspace(human_index, workspace_donotshow, this, screen_geometry);
}
All_Control::All_Control(QWidget *parent, QApplication *m_app, QString m_load_path, QString m_translation_path, int m_workspace, int m_dbus_id, bool m_always_refresh_screen_size, QRect m_screen_geometry, QString m_icon_theme_path)
    :QWidget(parent)
    ,app(m_app)
    ,load_path(m_load_path)
    ,translation_path(m_translation_path)
    ,workspace(m_workspace)
    ,dbus_id(m_dbus_id)
    ,always_refresh_screen_size(m_always_refresh_screen_size)
    ,screen_geometry(m_screen_geometry)
    ,icon_theme_path(m_icon_theme_path)
{
    My_X11_Libs::WinId = this->winId();
    My_X11_Libs::set_As_Desktop(this);
    setting_widget->background_path = background;
    main_desktop->setting_widget = setting_widget;
    main_desktop->experimental_settings = experimental_settings;
    main_desktop->desktop_background = background;
    experimental_settings->workspace = &workspace;
    experimental_settings->dbus_id = &dbus_id;
    experimental_settings->load_path = &load_path;
    experimental_settings->translation_path = &translation_path;
    experimental_settings->icon_theme_path = &icon_theme_path;
    experimental_settings->stay_on_top = &stay_on_top;
    experimental_settings->allow_drop = &allow_drop;
    experimental_settings->on_top_time = &on_top_time;
    experimental_settings->keyscan_timer = &keyscan_timer;
    experimental_settings->has_been_set = true;
    experimental_settings->geometry = &screen_geometry;
    experimental_settings->always_refresh_geometry = &always_refresh_screen_size;
    experimental_settings->file_open_way_process = &file_open_way_process;
    experimental_settings->file_open_info_process = &file_open_info_process;
    experimental_settings->file_open_path_process = &file_open_path_process;
    experimental_settings->terminal_process = &terminal_process;
    experimental_settings->compressor_process = &compressor_process;
    experimental_settings->compressor_zip_process = &compressor_zip_process;
    experimental_settings->compressor_7z_process = &compressor_7z_process;
    experimental_settings->compressor_extract_process                = &compressor_extract_process               ;
    experimental_settings->compressor_extract_here_process           = &compressor_extract_here_process          ;
    experimental_settings->compressor_extract_to_specifypath_process = &compressor_extract_to_specifypath_process;
    experimental_settings->save_data_in_tmp = &save_data_in_tmp;

    experimental_settings->theme_color                    = &theme_color                   ;
    experimental_settings->theme_background_color         = &theme_background_color        ;
    experimental_settings->theme_text_color               = &theme_text_color              ;
    experimental_settings->select_text_color              = &select_text_color             ;
    experimental_settings->disabled_text_color            = &disabled_text_color           ;
    experimental_settings->checked_icon_path              = &checked_icon_path             ;
    experimental_settings->checked_and_selected_icon_path = &checked_and_selected_icon_path;
    experimental_settings->radius                         = &radius                        ;
    experimental_settings->icon_size                      = &icon_size                     ;
    experimental_settings->separator_color                = &separator_color               ;
    experimental_settings->min_width                      = &min_width                     ;
    experimental_settings->on_blurring_type               = &on_blurring_type              ;
    experimental_settings->text_font                      = &text_font                     ;
    experimental_settings->menu_outline_color             = &menu_outline_color            ;
    experimental_settings->menu_outline_width             = &menu_outline_width            ;
    experimental_settings->blur_radius                    = &blur_radius                   ;
    experimental_settings->highlight_color                = &highlight_color               ;


    main_desktop->load_path = load_path;
    main_desktop->stay_on_top = &stay_on_top;
    main_desktop->allow_drop = &allow_drop;
    main_desktop->on_top_time = &on_top_time;
    main_desktop->keyscan_timer = &keyscan_timer;
    main_desktop->file_open_way_process = &file_open_way_process;
    main_desktop->file_open_info_process = &file_open_info_process;
    main_desktop->file_open_path_process = &file_open_path_process;
    main_desktop->terminal_process = &terminal_process;
    main_desktop->compressor_process = &compressor_process;
    main_desktop->compressor_zip_process = &compressor_zip_process;
    main_desktop->compressor_7z_process = &compressor_7z_process;
    main_desktop->compressor_extract_process                = &compressor_extract_process               ;
    main_desktop->compressor_extract_here_process           = &compressor_extract_here_process          ;
    main_desktop->compressor_extract_to_specifypath_process = &compressor_extract_to_specifypath_process;

    main_desktop->theme_color                    = &theme_color                   ;
    main_desktop->theme_background_color         = &theme_background_color        ;
    main_desktop->theme_text_color               = &theme_text_color              ;
    main_desktop->select_text_color              = &select_text_color             ;
    main_desktop->disabled_text_color            = &disabled_text_color           ;
    main_desktop->checked_icon_path              = &checked_icon_path             ;
    main_desktop->checked_and_selected_icon_path = &checked_and_selected_icon_path;
    main_desktop->radius                         = &radius                        ;
    main_desktop->icon_size                      = &icon_size                     ;
    main_desktop->separator_color                = &separator_color               ;
    main_desktop->min_width                      = &min_width                     ;
    main_desktop->on_blurring_type               = &on_blurring_type              ;
    main_desktop->text_font                      = &text_font                     ;
    main_desktop->menu_outline_color             = &menu_outline_color            ;
    main_desktop->menu_outline_width             = &menu_outline_width            ;
    main_desktop->blur_radius                    = &blur_radius                   ;
    main_desktop->highlight_color                = &highlight_color               ;

    main_desktop->save_data_in_tmp = &save_data_in_tmp;


    background->theme_color                    = &theme_color                   ;
    background->theme_background_color         = &theme_background_color        ;
    background->theme_text_color               = &theme_text_color              ;
    background->select_text_color              = &select_text_color             ;
    background->disabled_text_color            = &disabled_text_color           ;
    background->checked_icon_path              = &checked_icon_path             ;
    background->checked_and_selected_icon_path = &checked_and_selected_icon_path;
    background->radius                         = &radius                        ;
    background->icon_size                      = &icon_size                     ;
    background->separator_color                = &separator_color               ;
    background->min_width                      = &min_width                     ;
    background->on_blurring_type               = &on_blurring_type              ;
    background->text_font                      = &text_font                     ;
    background->menu_outline_color             = &menu_outline_color            ;
    background->menu_outline_width             = &menu_outline_width            ;
    background->blur_radius                    = &blur_radius                   ;
    background->highlight_color                = &highlight_color               ;

    if (app)
    {
        while (!customTranslator_list.isEmpty())
        {
            auto ptr = customTranslator_list.last();
            customTranslator_list.pop_back();
            if (ptr)
            {
                app->removeTranslator(ptr);
                delete ptr;
            }
        }
        QStringList translation_path_list = translation_path.split("|", Qt::SkipEmptyParts);
        for (int i = 0; i < translation_path_list.count(); ++i)
        {
            if (translation_path_list[i] == ":/base/qtbase_zh_CN.qm")
            {
                QTranslator *qtTranslator = new QTranslator(app);
                if (qtTranslator->load("qtbase_zh_CN.qm",":/base"))
                {
                    app->installTranslator(qtTranslator);
                    customTranslator_list << qtTranslator;
                }
                else
                {
                    delete qtTranslator;
                }
            }

            QFileInfo trans_file(translation_path_list[i]);
            if (trans_file.exists() && trans_file.isFile())
            {
                QTranslator *customTranslator = new QTranslator(app);
                if (customTranslator->load(translation_path_list[i]))
                {
                    app->installTranslator(customTranslator);
                    customTranslator_list << customTranslator;
                }
                else
                {
                    delete customTranslator;
                }
            }
        }
    }

    Update_Widget();
    main_desktop->load();
    setting_widget->Table_Update();
    stay_on_top_timer->setInterval(on_top_time);
    if (stay_on_top)
    {
        stay_on_top_timer->start();
    }
    else
    {
        stay_on_top_timer->stop();
    }
    background->btnCheck->signal_delta_time = keyscan_timer;
    // 平台相关: Wayland 下鼠标效果壁纸与 keyscan 均不可用
    mouse_effect_supported = (QGuiApplication::platformName() != "wayland");
    background->mouse_effect_supported = mouse_effect_supported;

    experimental_settings->update_data();
    Update_Icon_Theme();
    Move_To_Workspace(workspace);
    show();
    connect(stay_on_top_timer, &QTimer::timeout, this, [=]
    {
        My_X11_Libs::X11_Raise();
    });
    connect(experimental_settings, &Experimental_Settings::has_sended, this , [=]
    {
        main_desktop->load_path = load_path;
        if (app)
        {
            while (!customTranslator_list.isEmpty())
            {
                auto ptr = customTranslator_list.last();
                customTranslator_list.pop_back();
                if (ptr)
                {
                    app->removeTranslator(ptr);
                    delete ptr;
                }
            }
            QStringList translation_path_list = translation_path.split("|", Qt::SkipEmptyParts);
            for (int i = 0; i < translation_path_list.count(); ++i)
            {
                if (translation_path_list[i] == ":/base/qtbase_zh_CN.qm")
                {
                    QTranslator *qtTranslator = new QTranslator(app);
                    if (qtTranslator->load("qtbase_zh_CN.qm",":/base"))
                    {
                        app->installTranslator(qtTranslator);
                        customTranslator_list << qtTranslator;
                    }
                    else
                    {
                        delete qtTranslator;
                    }
                }

                QFileInfo trans_file(translation_path_list[i]);
                if (trans_file.exists() && trans_file.isFile())
                {
                    QTranslator *customTranslator = new QTranslator(app);
                    if (customTranslator->load(translation_path_list[i]))
                    {
                        app->installTranslator(customTranslator);
                        customTranslator_list << customTranslator;
                    }
                    else
                    {
                        delete customTranslator;
                    }
                }
            }

            Trans_Sender::Trans_All();
        }
        stay_on_top_timer->setInterval(on_top_time);
        if (stay_on_top)
        {
            stay_on_top_timer->start();
        }
        else
        {
            stay_on_top_timer->stop();
        }
        background->btnCheck->signal_delta_time = keyscan_timer;
        Refresh_geometry(screen_geometry);
        Move_To_Workspace(workspace);

        Update_Icon_Theme();
        update_style();
    });
    connect(main_desktop, &Desktop_Main::keyscan_loaded, this, [=]
    {
        stay_on_top_timer->setInterval(on_top_time);
        if (stay_on_top)
        {
            stay_on_top_timer->start();
        }
        else
        {
            stay_on_top_timer->stop();
        }
        background->btnCheck->signal_delta_time = keyscan_timer;
        experimental_settings->update_data();

        update_style();
    });
    workspace_timer->setInterval(1000);
    connect(workspace_timer, &QTimer::timeout, this, [=]
    {
        Move_To_Workspace(workspace);
        if (always_refresh_screen_size)
        {
            screen_geometry = QApplication::desktop()->geometry();
            Refresh_geometry(QApplication::desktop()->geometry());
        }
    });
    workspace_timer->start();
    Refresh_geometry(screen_geometry);

#ifdef USE_PLATFORM_WIN32
    m_localServer = new QLocalServer(this);
    QLocalServer::removeServer("Easy_Desktop_IPC");
    m_localServer->listen("Easy_Desktop_IPC");
    connect(m_localServer, &QLocalServer::newConnection, this, [this]()
    {
        QLocalSocket *sock = m_localServer->nextPendingConnection();
        connect(sock, &QLocalSocket::readyRead, this, [this, sock]()
        {
            QByteArray data = sock->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (!doc.isObject())
            {
                return;
            }
            QJsonObject obj = doc.object();
            QVariantList args;
            args << obj["dbus_id"].toInt() << obj["method"].toString();
            for (const QJsonValue &v : obj["args"].toArray())
            {
                args << v.toString();
            }
            dbus_slot(args);
        });
        connect(sock, &QLocalSocket::disconnected, sock, &QLocalSocket::deleteLater);
    });
#else
    QDbus_Loader::instance()->connectSignal(
                "",
                "/my/Easy_Desktop",
                "my.Easy_Desktop",
                "Easy_Desktop",
                [this](const QVariantList &args)
    {
        dbus_slot(args);
    });
#endif


    auto_save_timer->setInterval(30000);
    auto_save_timer->setTimerType(Qt::VeryCoarseTimer);
    connect(auto_save_timer, &QTimer::timeout, this, [=]
    {
        if (save_data_in_tmp)
        {
            My_Linux_Libs::save_BackUp([this](QString name)
            {
                main_desktop->save(name);
            });
        }
    });
    auto_save_timer->start();

    update_style();
}
All_Control::~All_Control()
{
    if (stay_on_top_timer)
    {
        disconnect(stay_on_top_timer, &QTimer::timeout, this, nullptr);
        stay_on_top_timer->stop();
    }
    if (workspace_timer)
    {
        disconnect(workspace_timer, &QTimer::timeout, this, nullptr);
        workspace_timer->stop();
    }
    if (auto_save_timer)
    {
        disconnect(auto_save_timer, &QTimer::timeout, this, nullptr);
        auto_save_timer->stop();
    }
}
void All_Control::dbus_slot(const QVariantList &args)
{
    if (dbus_id < 0)
    {
        return;
    }

    int m_dbus_id;
    QString m_method;
    QStringList m_argument;

    m_dbus_id = args[0].toInt();
    m_method = args[1].toString();
    for (int i = 2; i < args.size(); i++)
    {
        m_argument << args[i].toString();
    }

    if (m_dbus_id != dbus_id)
    {
        return;
    }

    if (m_method == "save" || m_method == "S")
    {
        main_desktop->save();
    }
    else if (m_method == "load" || m_method == "L")
    {
        main_desktop->load();
    }
    else if (m_method == "exit" || m_method == "E")
    {
        QApplication::exit();
    }
    else if (m_method == "config" || m_method == "C")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        load_path = m_argument[0];
        main_desktop->load_path = load_path;
        experimental_settings->update_data();
    }
    else if (m_method == "translation" || m_method == "T")
    {
        translation_path = m_argument[0];
        experimental_settings->update_data();
    }
    else if (m_method == "workspace" || m_method == "WS")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        bool ok = false;
        int res = m_argument[0].toInt(&ok);
        if (ok)
        {
            workspace = res;
            Move_To_Workspace(res);
            experimental_settings->update_data();
        }
    }
    else if (m_method == "geometry" || m_method == "G")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        if (m_argument[0] == "true" || m_argument[0] == "T")
        {
            always_refresh_screen_size = true;
            experimental_settings->update_data();
            return;
        }
        else if (m_argument[0] == "false" || m_argument[0] == "F")
        {
            always_refresh_screen_size = false;
            experimental_settings->update_data();
            return;
        }
        else
        {
            always_refresh_screen_size = false;
        }

        if (m_argument.count() >= 4)
        {
            int x = m_argument[0].toInt();
            int y = m_argument[1].toInt();
            int width = m_argument[2].toInt();
            int height = m_argument[3].toInt();
            if (width == 0 || height == 0)
            {
                screen_geometry = QRect(x, y, screen_geometry.width(), screen_geometry.height());
            }
            else
            {
                screen_geometry = QRect(x, y, width, height);
            }
            experimental_settings->update_data();
            Refresh_geometry(screen_geometry);
        }
        else
        {
            QStringList pos_list = m_argument[0].split(",");
            if (pos_list.count() >= 4)
            {
                int x = pos_list[0].toInt();
                int y = pos_list[1].toInt();
                int width = pos_list[2].toInt();
                int height = pos_list[3].toInt();
                if (width == 0 || height == 0)
                {
                    screen_geometry = QRect(x, y, screen_geometry.width(), screen_geometry.height());
                }
                else
                {
                    screen_geometry = QRect(x, y, width, height);
                }
                experimental_settings->update_data();
                Refresh_geometry(screen_geometry);
            }
        }
    }
    else if (m_method == "library_path" || m_method == "LP")
    {
        if (m_argument.count() < 2)
        {
            return;
        }
        QString name = m_argument[0];
        QString path = m_argument[1];

        if (name == "Qt5Network")
        {
            Global_Loader::defaultPath_Qt5Network = path;
        }
        else if (name == "Qt5Pdf")
        {
            Global_Loader::defaultPath_Qt5Pdf = path;
        }
        else if (name == "Qt5Svg")
        {
            Global_Loader::defaultPath_Qt5Svg = path;
        }
        else if (name == "KF5WindowSystem")
        {
            Global_Loader::defaultPath_KF5WindowSystem = path;
        }
        else if (name == "libpulse")
        {
            Global_Loader::defaultPath_libpulse = path;
        }
        else if (name == "libpulse-simple")
        {
            Global_Loader::defaultPath_libpulse_simple = path;
        }
        else if (name == "libasound")
        {
            Global_Loader::defaultPath_libasound = path;
        }
        else if (name == "libcairo")
        {
            Global_Loader::defaultPath_libcairo = path;
        }
        else if (name == "libarchive")
        {
            Global_Loader::defaultPath_libarchive = path;
        }
        else if (name == "librsvg")
        {
            Global_Loader::defaultPath_librsvg = path;
        }
        else if (name == "libglib")
        {
            Global_Loader::defaultPath_libglib = path;
        }
        else if (name == "dbus-1")
        {
            Global_Loader::defaultPath_dbus1 = path;
        }
        else if (name == "X11")
        {
            Global_Loader::defaultPath_X11 = path;
        }
        else if (name == "Xext")
        {
            Global_Loader::defaultPath_Xext = path;
        }
        else if (name == "Poppler")
        {
            Global_Loader::defaultPath_Poppler = path;
        }
        else if (name == "libavformat")
        {
            Global_Loader::defaultPath_libavformat = path;
        }
        else if (name == "libavcodec")
        {
            Global_Loader::defaultPath_libavcodec = path;
        }
        else if (name == "libavutil")
        {
            Global_Loader::defaultPath_libavutil = path;
        }
        else if (name == "libswscale")
        {
            Global_Loader::defaultPath_libswscale = path;
        }
        else if (name == "libswresample")
        {
            Global_Loader::defaultPath_libswresample = path;
        }
        else if (name == "libavfilter")
        {
            Global_Loader::defaultPath_libavfilter = path;
        }
        else if (name == "wayland-client")
        {
            Global_Loader::defaultPath_wayland_client = path;
        }

        experimental_settings->update_data();
    }
    else if (m_method == "class_size" || m_method == "CS")
    {
        if (m_argument.count() < 2)
        {
            return;
        }
        QString name = m_argument[0];
        size_t size = static_cast<size_t>(m_argument[1].toUInt());

        if (name == "QNetworkAccessManager")
        {
            Global_Loader::size_QNetworkAccessManager = size;
        }
        else if (name == "QNetworkRequest")
        {
            Global_Loader::size_QNetworkRequest = size;
        }
        else if (name == "QPdfDocument")
        {
            Global_Loader::size_QPdfDocument = size;
        }
        else if (name == "QPdfPageNavigation")
        {
            Global_Loader::size_QPdfPageNavigation = size;
        }
        else if (name == "QSvgRenderer")
        {
            Global_Loader::size_QSvgRenderer = size;
        }
        else if (name == "poppler::image")
        {
            Global_Loader::size_poppler_image = size;
        }
        else if (name == "poppler::page_renderer")
        {
            Global_Loader::size_poppler_page_renderer = size;
        }

        experimental_settings->update_data();
    }
    else if (m_method == "icon_theme" || m_method == "I_T")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        icon_theme_path = m_argument[0];
        Update_Icon_Theme();
        experimental_settings->update_data();
    }
    else if (m_method == "volume_slider" || m_method == "V_S")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        int value = m_argument[0].toInt();
        main_desktop->slider_set_volume(value);
    }
    else if (m_method == "position_slider" || m_method == "P_S")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        int value = m_argument[0].toInt();
        main_desktop->slider_set_position(value);
    }
    else if (m_method == "speed_slider" || m_method == "S_S")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        int value = m_argument[0].toInt();
        main_desktop->slider_set_speed(value);
    }
    else if (m_method == "pitch_slider" || m_method == "Pit_S")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        int value = m_argument[0].toInt();
        main_desktop->slider_set_pitch(value);
    }
    else if (m_method == "position_slider_qint64" || m_method == "P_S_I64")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        qint64 value = m_argument[0].toLongLong();
        main_desktop->slider_set_position_qint64(value);
    }
    else if (m_method == "set_wallpaper" || m_method == "S_W")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        int wallpaper_id = m_argument[0].toInt();
        setting_widget->set_wallpaper(wallpaper_id);
    }
    else if (m_method == "remove_wallpaper" || m_method == "R_W")
    {
        if (m_argument.isEmpty())
        {
            return;
        }
        int wallpaper_id = m_argument[0].toInt();
        setting_widget->remove_wallpaper(wallpaper_id);
    }
    else if (m_method == "add_wallpaper" || m_method == "A_W")
    {
        if (m_argument.count() < 12)
        {
            return;
        }

        uint m_id = m_argument[0].toUInt();
        QString m_name = m_argument[1];
        bool m_is_image = true;
        if (m_argument[2] == "false" || m_argument[2] == "F")
        {
            m_is_image = false;
        }
        QString m_path = m_argument[3];
        Scale_Type m_scale_type;
        bool ok_4 = false;
        int res_4 = m_argument[4].toInt(&ok_4);
        if (ok_4 && res_4 <= 7 && res_4 >= 0)
        {
            m_scale_type = static_cast<Scale_Type>(res_4);
        }
        else
        {
            if (m_argument[4] == "Scale_Type::No")
            {
                m_scale_type = Scale_Type::No;
            }
            else if (m_argument[4] == "Scale_Type::Each")
            {
                m_scale_type = Scale_Type::Each;
            }
            else if (m_argument[4] == "Scale_Type::Width")
            {
                m_scale_type = Scale_Type::Width;
            }
            else if (m_argument[4] == "Scale_Type::Height")
            {
                m_scale_type = Scale_Type::Height;
            }
            else if (m_argument[4] == "Scale_Type::Short")
            {
                m_scale_type = Scale_Type::Short;
            }
            else if (m_argument[4] == "Scale_Type::Long")
            {
                m_scale_type = Scale_Type::Long;
            }
            else if (m_argument[4] == "Scale_Type::User")
            {
                m_scale_type = Scale_Type::User;
            }
            else
            {
                m_scale_type = Scale_Type::Full;
            }
        }

        bool m_center = true;
        if (m_argument[5] == "false" || m_argument[5] == "F")
        {
            m_center = false;
        }
        bool m_mouse_effect = false;
        if (m_argument[6] == "true" || m_argument[6] == "T")
        {
            m_mouse_effect = true;
        }
        qreal m_k_mouse_move_width = m_argument[7].toDouble();
        qreal m_k_mouse_move_height = m_argument[8].toDouble();
        int m_delta_x = m_argument[9].toInt();
        int m_delta_y = m_argument[10].toInt();
        bool m_on_Antialiasing = true;
        if (m_argument[11] == "false" || m_argument[11] == "F")
        {
            m_on_Antialiasing = false;
        }
        Mouse_Control_Type mouse_control_type = Mouse_Control_Type::Follow_Desktop;
        if (m_argument.count() > 12)
        {
            bool ok_12 = false;
            int res_12 = m_argument[12].toInt(&ok_12);
            if (ok_12 && res_12 >= 0 && res_12 <= 1)
            {
                mouse_control_type = static_cast<Mouse_Control_Type>(res_12);
            }
            else
            {
                if (m_argument[12] == "Mouse_Control_Type::Follow_Wallpaper")
                {
                    mouse_control_type = Mouse_Control_Type::Follow_Wallpaper;
                }
                else
                {
                    mouse_control_type = Mouse_Control_Type::Follow_Desktop;
                }
            }
        }
        int wallpaper_width = 0;
        if (m_argument.count() > 13)
        {
            wallpaper_width = m_argument[13].toInt();
        }
        int wallpaper_height = 0;
        if (m_argument.count() > 14)
        {
            wallpaper_height = m_argument[14].toInt();
        }
        int wallpaper_type = 0;
        if (m_argument.count() > 15)
        {
            wallpaper_type = m_argument[15].toInt();
        }
        else
        {
            if (m_path.endsWith(".so", Qt::CaseInsensitive))
            {
                wallpaper_type = 2;
            }
            else if (m_is_image)
            {
                wallpaper_type = 0;
            }
            else
            {
                wallpaper_type = 1;
            }
        }

        setting_widget->add_wallpaper(m_id, m_name, m_is_image, wallpaper_type, m_path, m_scale_type, m_center, m_mouse_effect,
                                      m_k_mouse_move_width, m_k_mouse_move_height, m_delta_x, m_delta_y,
                                      m_on_Antialiasing, mouse_control_type, wallpaper_width, wallpaper_height);
    }
}
void All_Control::Refresh_geometry(QRect geometry)
{
    if (workspace_donotshow)
    {
        return;
    }
    if (this->geometry() == geometry)
    {
        return;
    }
    if (geometry.width() <= 0 || geometry.height() <= 0)
    {
        return;
    }
    desktop_width = geometry.width();
    desktop_height = geometry.height();
    setGeometry(geometry);
    main_desktop->raise();
    main_desktop->basic_pos = geometry.topLeft();
    main_desktop->set_Desktop_Size(desktop_width, desktop_height);
    background->set_Desktop_Size(desktop_width, desktop_height);
    background->Desktop_point = geometry.topLeft();
    //
    main_desktop->geometry_change();
    background->geometry_change();
    //
}
void All_Control::Update_Icon_Theme()
{
    if (!m_icon_theme_default_cached)
    {
        m_default_icon_theme_name     = QIcon::themeName();
        m_default_icon_search_paths   = QIcon::themeSearchPaths();
        m_default_icon_fallback_paths = QIcon::fallbackSearchPaths();
        m_icon_theme_default_cached   = true;
    }

    if (icon_theme_path.isEmpty())
    {
        if (!m_icon_theme_customized)
        {
            return;
        }
        QIcon::setThemeSearchPaths(m_default_icon_search_paths);
        QIcon::setFallbackSearchPaths(m_default_icon_fallback_paths);
        if (!m_default_icon_theme_name.isEmpty())
        {
            QIcon::setThemeName(m_default_icon_theme_name);
        }
        m_icon_theme_customized = false;
        StyleUpdate_Sender::instance()->StyleUpdate();
        return;
    }

    QStringList raw_paths = icon_theme_path.split("|", Qt::SkipEmptyParts);
    if (raw_paths.isEmpty())
    {
        if (!m_icon_theme_customized)
        {
            return;
        }
        QIcon::setThemeSearchPaths(m_default_icon_search_paths);
        QIcon::setFallbackSearchPaths(m_default_icon_fallback_paths);
        if (!m_default_icon_theme_name.isEmpty())
        {
            QIcon::setThemeName(m_default_icon_theme_name);
        }
        m_icon_theme_customized = false;
        StyleUpdate_Sender::instance()->StyleUpdate();
        return;
    }

    QStringList search_paths;
    QString auto_theme_name = "";

    for (int i = 0; i < raw_paths.size(); ++i)
    {
        QString p = raw_paths[i].trimmed();
        while (p.length() > 1 && p.endsWith("/"))
        {
            p.chop(1);
        }
        if (p.isEmpty())
        {
            continue;
        }

        if (QFileInfo::exists(p + "/index.theme"))
        {
            if (auto_theme_name.isEmpty())
            {
                auto_theme_name = QDir(p).dirName();
            }
            QString parent = QFileInfo(p).absolutePath();
            if (!search_paths.contains(parent))
            {
                search_paths.append(parent);
            }
        }
        else
        {
            if (!search_paths.contains(p))
            {
                search_paths.append(p);
            }
            if (auto_theme_name.isEmpty())
            {
                QDir dir(p);
                QStringList subs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
                for (int j = 0; j < subs.size(); ++j)
                {
                    if (QFileInfo::exists(p + "/" + subs[j] + "/index.theme"))
                    {
                        auto_theme_name = subs[j];
                        break;
                    }
                }
            }
        }
    }

    for (int i = 0; i < m_default_icon_search_paths.size(); ++i)
    {
        if (!search_paths.contains(m_default_icon_search_paths[i]))
        {
            search_paths.append(m_default_icon_search_paths[i]);
        }
    }

    QIcon::setThemeSearchPaths(search_paths);
    QIcon::setFallbackSearchPaths(search_paths);

#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    if (!m_default_icon_theme_name.isEmpty())
    {
        QIcon::setFallbackThemeName(m_default_icon_theme_name);
    }
#endif

    if (!auto_theme_name.isEmpty())
    {
        QIcon::setThemeName(auto_theme_name);
    }

    m_icon_theme_customized = true;

    StyleUpdate_Sender::instance()->StyleUpdate();
}
void All_Control::update_style()
{
    MenuStyle::instance()->setMenuStyle(theme_color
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
                                        );

    if (app)
    {
        // app->setPalette / app->setStyleSheet 会同步遍历所有 widget.
        // 若此时存在 pending deleteLater 的 widget (例如关闭插件 /
        // Storage_Container / Self_Carrier 时投递的), 或在之前某次删除
        // 中状态不一致的 widget, 遍历会踩到 "半删除" 状态并崩在
        // libQt5Widgets 内部.
        //
        // 修复: 把这两个 app 级别的操作延后到事件循环, 让 pending
        // deleteLater 先执行完毕, 再重新 polish/palette.
        // 同时对 toolTipStyleSheet 做缓存, 只在真正变化时才下发, 避免
        // update_style 每次被调用都重算整个 widget 树的 stylesheet.
        QColor hl = highlight_color;
        QColor tip_text = MenuStyle::instance()->theme_text_color;
        QColor tip_bg(255 - tip_text.red(),
                      255 - tip_text.green(),
                      255 - tip_text.blue(),
                      255);
        QTimer::singleShot(0, app, [hl, tip_text, tip_bg]()
        {
            QApplication *qapp = qobject_cast<QApplication *>(QCoreApplication::instance());
            if (!qapp)
            {
                return;
            }
            QPalette pal = qapp->palette();
            pal.setColor(QPalette::Highlight, hl);
            pal.setColor(QPalette::ToolTipBase, tip_bg);
            pal.setColor(QPalette::ToolTipText, tip_text);
            qapp->setPalette(pal);
        });
    }

    StyleUpdate_Sender::instance()->StyleUpdate();//用于通知一些不好传递的位置,更新highlight


    main_desktop->update_style_for_plugin();
    background->style_update();
}
void All_Control::Update_Widget()
{
    desktop_width = QApplication::desktop()->width();
    desktop_height = QApplication::desktop()->height();
    resize(desktop_width, desktop_height);
    move(0, 0);
    main_desktop->raise();
    main_desktop->set_Desktop_Size(desktop_width, desktop_height);
    main_desktop->Connection_Update();
    main_desktop->Update_Widget();
    background->set_Desktop_Size(desktop_width, desktop_height);
    background->Desktop_point = this->pos();
    //background->path_list << Path_Info(0, "image", true, "/home/deepin/Pictures/2.png", Scale_Type::Full, true, true, 0.1, 0.1, 0, 0, true);
    //background->path_list << Path_Info(1, "video", false, "/usr/share/dde-introduction/demo.mp4", Scale_Type::Full, true, true, 0.1, 0.1, 0, 0, true);
    background->Path_List_Index = 0;
    background->Update_Widget();
}
