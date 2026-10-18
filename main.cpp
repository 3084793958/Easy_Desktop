/*************************************************************************/
/* main.cpp                                                              */
/*                              GPL v3.0                                 */
/*                  This file is part of: Easy_Desktop                   */
/*          <https://github.com/3084793958/Easy_Desktop.git>             */
/*************************************************************************/
/* Copyright (C) 2025-present github.com:3084793958                      */
/*                                                                       */
/* This program is free software: you can redistribute it and/or modify  */
/* it under the terms of the GNU General Public License as published by  */
/* the Free Software Foundation, either version 3 of the License, or     */
/* (at your option) any later version.                                   */
/*                                                                       */
/* This program is distributed in the hope that it will be useful,       */
/* but WITHOUT ANY WARRANTY; without even the implied warranty of        */
/* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         */
/* GNU General Public License for more details.                          */
/*                                                                       */
/* You should have received a copy of the GNU General Public License     */
/* along with this program.  If not, see <https://www.gnu.org/licenses/>.*/
/*************************************************************************/

#include "core/easy_desktop_version.h"
#include "core/tools/my_linux_libs.h"
#include "all_control.h"
#include "core/tools/trans/trans_sender.h"
#include "core/globalmenu/raw_globalmenu_manager.h"
#include "core/style/menustyle.h"
#include "core/tools/style/styleupdate_sender.h"
#include "core/libraryload/qdbus_loader.h"

#include <QApplication>

#ifdef USE_PLATFORM_WIN32
#  include <QLocalSocket>
#  include <QJsonDocument>
#  include <QJsonObject>
#  include <QJsonArray>
#endif

#ifdef USE_DTK
#include <DApplication>
#endif

int main(int argc, char* argv[])
{
    My_Linux_Libs::installCrashHandler();

    QString load_path = QDir::homePath() + "/.local/lib/easy_desktop/config.ini";
    QString translation_path = ":/base/qtbase_zh_CN.qm";
    int workspace = 0;
    int dbus_id = -1;
    bool send_dbus = false;
    QString method = "";
    QStringList argument;
    bool always_refresh_screen_size = true;
    QRect screen_geometry = QRect(0, 0, 1440, 900);
    bool has_set_geometry = false;
    QString icon_theme_path = "";

    std::vector<const char *> qt_argv_vector = {argv[0]};
    for (int i = 1; i < argc; ++i)
    {
        if ((strcmp(argv[i], "-library_path") == 0 || strcmp(argv[i], "-LP") == 0) && i + 2 < argc)
        {
            QString name = QString::fromUtf8(argv[++i]);
            QString path = QString::fromUtf8(argv[++i]);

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
        }
        else if ((strcmp(argv[i], "-class_size") == 0 || strcmp(argv[i], "-CS") == 0) && i + 2 < argc)
        {
            QString name = QString::fromUtf8(argv[++i]);
            size_t size = static_cast<size_t>(atoi(argv[++i]));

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
        }
        else if ((strcmp(argv[i], "-icon_theme") == 0 || strcmp(argv[i], "-I_T") == 0) && i + 1 < argc)
        {
            icon_theme_path = argv[++i];
        }
        else if ((strcmp(argv[i], "-config") == 0 || strcmp(argv[i], "-C") == 0) && i + 1 < argc)
        {
            load_path = argv[++i];
        }
        else if ((strcmp(argv[i], "-translation") == 0 || strcmp(argv[i], "-T") == 0) && i + 1 < argc)
        {
            translation_path = argv[++i];
        }
        else if ((strcmp(argv[i], "-workspace") == 0 || strcmp(argv[i], "-WS") == 0) && i + 1 < argc)
        {
            workspace = atoi(argv[++i]);
        }
        else if ((strcmp(argv[i], "-dbus_id") == 0 || strcmp(argv[i], "-D_I") == 0) && i + 1 < argc)
        {
            dbus_id = atoi(argv[++i]);
        }
        else if ((strcmp(argv[i], "-always_refresh") == 0 || strcmp(argv[i], "-A_R") == 0) && i + 1 < argc)
        {
            if (has_set_geometry)
            {
                continue;
            }
            always_refresh_screen_size = strcmp(argv[++i], "false") != 0;
        }
        else if ((strcmp(argv[i], "-G") == 0 || strcmp(argv[i], "-Geometry") == 0) && i + 4 < argc)
        {
            has_set_geometry = true;
            always_refresh_screen_size = false;
            int x = atoi(argv[++i]);
            int y = atoi(argv[++i]);
            int width = atoi(argv[++i]);
            int height = atoi(argv[++i]);
            if (width == 0 || height == 0)
            {
                screen_geometry = QRect(x, y, screen_geometry.width(), screen_geometry.height());
            }
            else
            {
                screen_geometry = QRect(x, y, width, height);
            }
        }
        else if ((strcmp(argv[i], "-send_dbus") == 0 || strcmp(argv[i], "-S_D") == 0) && i + 2 < argc)
        {
            send_dbus = true;
            dbus_id = atoi(argv[++i]);
            method = argv[++i];
            for (i++; i < argc; i++)
            {
                argument << argv[i];
            }
            break;
        }
        else if (strcmp(argv[i], "-h"       ) == 0 ||
                 strcmp(argv[i], "-H"       ) == 0 ||
                 strcmp(argv[i], "--help"   ) == 0 ||
                 strcmp(argv[i], "-help"    ) == 0 ||
                 strcmp(argv[i], "help"     ) == 0 ||
                 strcmp(argv[i], "--usage"  ) == 0)
        {
            std::cout << "用法: /path/to/Easy_Desktop [选项]" << std::endl << std::endl;
            std::cout << "示例: ./Easy_Desktop -G 0 0 1440 900" << std::endl;
            std::cout << "选项:" << std::endl;
            std::cout << "  -h, -H, --help, -help, help, --usage       获取帮助" << std::endl;
            std::cout << "  -version, -V, --version version            获取版本信息" << std::endl;
            std::cout << "  -config, -C <路径>                          指定配置文件路径" << std::endl;
            std::cout << "  -translation, -T <路径>                     设置自定义翻译文件路径" << std::endl;
            std::cout << "                                             使用'|'分隔不同的翻译文件" << std::endl;
            std::cout << "                                             ':/base/qtbase_zh_CN.qm'为基础QT中文翻译" << std::endl;
            std::cout << "  -workspace, -WS <索引号>                    设置工作空间索引 (0 表示任意空间)" << std::endl;
            std::cout << "  -dbus_id, -D_I <ID>                        设置 dbus_id 号(-1为不使用)(默认为-1)" << std::endl;
            std::cout << "  -always_refresh, -A_R <布尔值>              是否持续刷新空间结构 (true/false)" << std::endl;
            std::cout << "  -Geometry, -G <x y width height>           设置空间结构 (设置后 -always_refresh 自动为 false)" << std::endl;
            std::cout << "  -library_path, -LP <库名称> <路径>           设置动态库路径 (库名称见下方列表)" << std::endl;
            std::cout << "                                             建议使用绝对路径，避免使用通配符或相对路径。" << std::endl;
            std::cout << "  -class_size, -CS <类名称> <大小值>           设置类大小 (类名称见下方列表)" << std::endl;
            std::cout << "  -icon_theme, -I_T <路径>                    设置 icon 主题加载路径" << std::endl;
            std::cout << "                                             多个路径用'|'分隔, 不要用空格" << std::endl;
            std::cout << "                                             传空字符串""可恢复默认" << std::endl;
            std::cout << "  -send_dbus, -S_D <dbus_id> <方法> [参数]    发送 DBus 消息" << std::endl << std::endl;

            std::cout << "---------------------------------------------------------" << std::endl << std::endl;

            std::cout << "可用库名称 (-LP):" << std::endl;
            std::cout << "  Qt5Network, Qt5Pdf, Qt5Svg" << std::endl;
            std::cout << "  KF5WindowSystem" << std::endl;
            std::cout << "  libpulse, libpulse-simple, libasound" << std::endl;
            std::cout << "  libcairo, libarchive, librsvg, libglib, dbus-1" << std::endl;
            std::cout << "  X11, Xext, Poppler" << std::endl;
            std::cout << "  wayland-client" << std::endl;
            std::cout << "  libavformat, libavcodec, libavutil" << std::endl;
            std::cout << "  libswscale, libswresample, libavfilter" << std::endl << std::endl;

            std::cout << "可用类名称 (-CS):" << std::endl;
            std::cout << "  QNetworkAccessManager, QNetworkRequest" << std::endl;
            std::cout << "  QPdfDocument, QPdfPageNavigation, QSvgRenderer" << std::endl;
            std::cout << "  poppler::image, poppler::page_renderer" << std::endl << std::endl;

            std::cout << "---------------------------------------------------------" << std::endl << std::endl;

            std::cout << "示例: ./Easy_Desktop -S_D 0 add_wallpaper 0 deepin true /usr/share/wallpapers/deepin/Deepin-Technology-Brand-Logo.jpg Scale_Type::Full true true 0.1 0.1 0 0 true" << std::endl << std::endl;
            std::cout << "DBus 方法列表:" << std::endl;
            std::cout << "  save, S                             储存" << std::endl;
            std::cout << "  load, L                             读取" << std::endl;
            std::cout << "  exit, E                             退出" << std::endl;
            std::cout << "  library_path, LP <库名称> <路径>          设置动态库路径 (库名称见上方列表)" << std::endl;
            std::cout << "                                             建议使用绝对路径，避免使用通配符或相对路径。" << std::endl;
            std::cout << "  class_size, CS <类名称> <大小值>          设置类大小 (类名称见上方列表)" << std::endl;
            std::cout << "  icon_theme, I_T <路径>                设置 icon 主题加载路径" << std::endl;
            std::cout << "                                      多个路径用'|'分隔, 不要用空格" << std::endl;
            std::cout << "                                      传空字符串""可恢复默认" << std::endl;
            std::cout << "  config, C <路径>                     设置配置文件路径 (不自动加载)" << std::endl;
            std::cout << "  translation, T <路径>                设置翻译文件路径(自动加载)" << std::endl;
            std::cout << "                                      使用'|'分隔不同的翻译文件" << std::endl;
            std::cout << "                                      ':/base/qtbase_zh_CN.qm'为基础QT中文翻译" << std::endl;
            std::cout << "  workspace, WS <索引>                  切换工作空间" << std::endl;
            std::cout << "  geometry, G <值>                    设置空间结构或刷新模式" << std::endl;
            std::cout << "                                   格式1: x y width height (禁用自动刷新)" << std::endl;
            std::cout << "                                   格式2: [true/false], [T/F] (设置自动刷新开关)" << std::endl;
            std::cout << "  volume_slider, V_S <数值>              设置音量进度条 (取值范围: 0-300 的整数)" << std::endl;
            std::cout << "  position_slider, P_S <数值>            设置位置进度条 (取值范围: 0-100 的整数)" << std::endl;
            std::cout << "  speed_slider, S_S <数值>               设置速度进度条 (取值范围: 10-300 的整数)" << std::endl;
            std::cout << "  pitch_slider, Pit_S <数值>              设置声调进度条 (取值范围: 10-300 的整数)" << std::endl;
            std::cout << "  position_slider_qint64, P_S_I64 <数值>  设置位置进度条 (直接映射帧)" << std::endl;
            std::cout << "  set_wallpaper, S_W <wallpaper_id>      设置壁纸" << std::endl;
            std::cout << "  remove_wallpaper, R_W <wallpaper_id>   移除壁纸" << std::endl;
            std::cout << "  add_wallpaper, A_W [参数]               添加壁纸" << std::endl;
            std::cout << "                     ID(UInt32)" << std::endl;
            std::cout << "                     名称(String)" << std::endl;
            std::cout << "                     显示方式(String)     [图像:true/视频:false](gif属于图像) (插件的加载与该项无关,但插件可获取该项进行应用)" << std::endl;
            std::cout << "                     路径(String)" << std::endl;
            std::cout << "                     缩放方式(String)     [Scale_Type::No/Scale_Type::Each/Scale_Type::Width/Scale_Type::Height/Scale_Type::Short/Scale_Type::Long/Scale_Type::Full/Scale_Type::User], [对应索引号]" << std::endl;
            std::cout << "                     居中(String)        [true/false], [T/F]" << std::endl;
            std::cout << "                     鼠标效果(String)     [true/false], [T/F]" << std::endl;
            std::cout << "                     鼠标效果宽度系数(Double)" << std::endl;
            std::cout << "                     鼠标效果高度系数(Double)" << std::endl;
            std::cout << "                     X轴偏移量(Int32)" << std::endl;
            std::cout << "                     Y轴偏移量(Int32)" << std::endl;
            std::cout << "                     抗锯齿(String)       [true/false], [T/F]" << std::endl;
            std::cout << "                     鼠标控制类型(String) (允许为空)       [Mouse_Control_Type::Follow_Desktop/Mouse_Control_Type::Follow_Wallpaper] ,[对应索引号]" << std::endl;
            std::cout << "                     自定宽(Int32) (允许为空)" << std::endl;
            std::cout << "                     自定高(Int32) (允许为空)" << std::endl;
            std::cout << "                     壁纸类型(Int32) (允许为空)   [0:本地图像/1:本地视频/2:插件/3:远程图像/4:远程视频]" << std::endl;
            return 0;
        }
        else if (strcmp(argv[i], "-version") == 0 || strcmp(argv[i], "-V") == 0 || strcmp(argv[i], "version") == 0 || strcmp(argv[i], "--version") == 0)
        {
            std::cout << Easy_Desktop_Version::easy_desktop_version().VersionName().toStdString()
                      << " (AKA " << Easy_Desktop_Version::AKA_name().toStdString() << ")" << std::endl;
            return 0;
        }
        else
        {
            qt_argv_vector.push_back(argv[i]);
        }
    }

    char **argv_qt = const_cast<char **>(qt_argv_vector.data());
    int argc_qt = static_cast<int>(qt_argv_vector.size());
    if (argc_qt > 1)
    {
        std::cout << "存在Easy_Desktop无法解析数据,将交由QT处理" << std::endl << std::endl;
    }
#ifdef USE_DTK
    Dtk::Widget::DApplication app(argc_qt, argv_qt);
#else
    QApplication app(argc_qt, argv_qt);
#endif
    if (!has_set_geometry)
    {
        screen_geometry = QApplication::desktop()->geometry();
    }
    if (send_dbus)
    {
        if (dbus_id >= 0)
        {
            QVariantList args;
            args << dbus_id << method;
            for (const QString &arg : argument)
            {
                args << arg;
            }
#ifdef USE_PLATFORM_WIN32
            QLocalSocket sock;
            sock.connectToServer("Easy_Desktop_IPC");
            if (sock.waitForConnected(500))
            {
                QJsonObject obj;
                obj["dbus_id"] = dbus_id;
                obj["method"] = method;
                QJsonArray arr;
                for (const QString &a : argument)
                {
                    arr.append(a);
                }
                obj["args"] = arr;
                QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
                sock.write(data);
                sock.waitForBytesWritten(500);
                sock.disconnectFromServer();
            }
#else
            QDbus_Loader::instance()->emitSignal("/my/Easy_Desktop",
                                                 "my.Easy_Desktop",
                                                 "Easy_Desktop",
                                                 args);
#endif
            app.exit();
            return 0;
        }
        else
        {
            std::cerr << "禁止发送 dbus_id < 0 的信号!" << std::endl;
            app.exit();
            return 0;
        }
    }
    app.setQuitOnLastWindowClosed(false);
    app.setApplicationName("Easy_Desktop");

    app.setStyle(MenuStyle::instance());

    Trans_Sender::instance();
    QObject::connect(&app, &QCoreApplication::aboutToQuit, Trans_Sender::cleanup);

    StyleUpdate_Sender::instance();
    QObject::connect(&app, &QCoreApplication::aboutToQuit, StyleUpdate_Sender::cleanup);

    Raw_GlobalMenu_Manager::instance();
    QObject::connect(&app, &QCoreApplication::aboutToQuit, Raw_GlobalMenu_Manager::cleanup);

    All_Control *all_control = new All_Control(nullptr, &app, load_path, translation_path, workspace, dbus_id, always_refresh_screen_size, screen_geometry, icon_theme_path);
    std::cout << "Easy_Desktop: " << ">(O^<)<~GET!" << std::endl;
    all_control->show();

    return app.exec();
}
