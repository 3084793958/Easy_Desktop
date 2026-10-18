#include "core/easy_desktop_version.h"
#include "desktop_background.h"
#include <iostream>
#include <fstream>
#include "core/tools/trans/trans_sender.h"
#include <QMessageBox>
#include <QBuffer>
#include <QImageReader>

#include "core/libraryload/loader_include.hpp"

#include <QGraphicsItem>

#include "core/tools/my_x11_libs.h"

static bool sort_data(Path_Info list1, Path_Info list2);

QSize Desktop_Background::get_Image_Size(QString path)
{
    QImageReader reader(path);
    if (!reader.canRead())
    {
        return QSize(0,0);
    }
    QSize size = reader.size();
    if (!size.isValid())
    {
        QImage image =reader.read();
        if (!image.isNull())
        {
            size = image.size();
        }
    }
    return size;
}
void Desktop_Background::set_Desktop_Size(int d_width, int d_height)
{
    desktop_width = d_width;
    desktop_height = d_height;
}
void Path_List::Sort()
{
    std::sort(begin(), end(), sort_data);
}
void Desktop_Background::mouse_move_event(int mouse_x, int mouse_y)
{
    if (sending_info)
    {
        return;
    }
    if (!btnCheck->m_isRunning())
    {
        return;
    }
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->mouseMoveEvent(mouse_x, mouse_y);
                }
            }
        }
    }
    int move_x;
    int move_y;
    switch (path_list[Path_List_Index].mouse_control_type)
    {
    case Mouse_Control_Type::Follow_Desktop:
    {
        move_x = int(path_list[Path_List_Index].k_mouse_move_width * (mouse_x - (QApplication::desktop()->width() / 2)) * (static_cast<double>(desktop_width) / QApplication::desktop()->width()));
        move_y = int(path_list[Path_List_Index].k_mouse_move_height * (mouse_y - (QApplication::desktop()->height() / 2)) * (static_cast<double>(desktop_height) / QApplication::desktop()->height()));
        break;
    }
    case Mouse_Control_Type::Follow_Wallpaper:
    {
        move_x = static_cast<int>((save_final_size.width() * (1 + abs(path_list[Path_List_Index].k_mouse_move_width)) - desktop_width) / 2 * (static_cast<double>(mouse_x * 2) / QApplication::desktop()->width() - 1) * (path_list[Path_List_Index].k_mouse_move_width >= 0 ? 1 : -1));
        move_y = static_cast<int>((save_final_size.height() * (1 + abs(path_list[Path_List_Index].k_mouse_move_height)) - desktop_height) / 2 * (static_cast<double>(mouse_y * 2) / QApplication::desktop()->height() - 1) * (path_list[Path_List_Index].k_mouse_move_height >= 0 ? 1 : -1));
        break;
    }
    }
    if (path_list[Path_List_Index].is_image)
    {
        image_background->move(base_point.x() + move_x, base_point.y() + move_y);
    }
    else
    {
        graphicsView->move(base_point.x() + move_x, base_point.y() + move_y);
    }
}
void Desktop_Background::Update_Widget()
{
    if (sending_info)
    {
        return;
    }
    updating = true;
    btnCheck->m_stop();
    resize(desktop_width, desktop_height);
    if (path_list.count() == 0)
    {
        return;
    }
    if (Path_List_Index < 0 || Path_List_Index >= path_list.count())
    {
        return;
    }
    if (path_list[Path_List_Index].Empty)
    {
        return;
    }
    if (path_list[Path_List_Index].path.isEmpty())
    {
        return;
    }

    image_movie->stop();
    Multimedia_Loader::instance()->playerStop(media_player);
    Multimedia_Loader::instance()->playerClearMedia(media_player);
    image_background->hide();
    graphicsView->hide();
    unload_plugin();
    use_plugin = false;

    //取消正在进行的远程下载
    m_remoteImageReady = false;
    m_remoteImageData.clear();
    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }

    int wtype = path_list[Path_List_Index].wallpaper_type;

    if (wtype == 2)//Plugin
    {
        use_plugin = true;
        load_plugin(path_list[Path_List_Index].path);
        if (use_plugin)
        {
            if (plugin_interface)
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                {
                    if (plugin_interface->inited)
                    {
                        wallpaper_plugin_item = plugin_interface->wallpaperItem();
                        if (wallpaper_plugin_item)
                        {
                            wallpaper_plugin_item->setParent(this);
                            plugin_interface->sizeChange(this->size());
                            wallpaper_plugin_item->show();
                        }
                    }
                }
            }
        }

        if (mouse_effect_supported && path_list[Path_List_Index].mouse_effect)
        {
            btnCheck->m_start();
        }

        updating = false;
        return;
    }

    use_plugin = false;

    if (wtype == 0 || wtype == 3)//本地图像或远程图像
    {
        path_list[Path_List_Index].is_image = true;

        if (wtype == 0)//本地图像
        {
            image_movie->setFileName(path_list[Path_List_Index].path);
            Desktop_Background::Second_Update_Widget();
        }
        else//远程图像
        {
            QUrl url(path_list[Path_List_Index].path);

            //每次发起新请求,递增序号,使旧请求回调失效
            ++m_networkRequestId;
            int requestId = m_networkRequestId;

            // 使用QPointer保护,防止回调时对象已析构
            QPointer<Desktop_Background> guard(this);

            QNetwork_Loader::instance()->get(url, [guard, requestId](const QByteArray &data, const QString &errorString)
            {
                //检查对象是否存活
                if (!guard) return;

                //检查请求是否过期
                if (requestId != guard->m_networkRequestId) return;

                if (!errorString.isEmpty())
                {
                    guard->image_background->setText(QObject::tr("远程加载失败").arg(errorString));
                    guard->image_background->show();
                    guard->updating = false;
                    return;
                }

                if (data.isEmpty())
                {
                    guard->image_background->setText(QObject::tr("远程加载数据为空"));
                    guard->image_background->show();
                    guard->updating = false;
                    return;
                }

                guard->m_remoteImageData = data;
                guard->m_remoteImageBuffer = new QBuffer(&guard->m_remoteImageData, guard);
                if (!guard->m_remoteImageBuffer->open(QIODevice::ReadOnly))
                {
                    guard->image_background->setText(QObject::tr("远程加载Buffer错误"));
                    guard->image_background->show();
                    guard->updating = false;
                    return;
                }

                guard->image_movie->setDevice(guard->m_remoteImageBuffer);
                guard->m_remoteImageReady = true;
                guard->Desktop_Background::Second_Update_Widget();
            });
            //等待下载完成
            return;
        }
    }
    else if (wtype == 1 || wtype == 4)//本地或远程视频
    {
        path_list[Path_List_Index].is_image = false;

        static_cast<Ffmpeg_Video_Item *>(video_item)->resetForNewMedia();

        if (!graphicsView->updatesEnabled())
        {
            graphicsView->setUpdatesEnabled(true);
        }

        graphicsView->resetTransform();
        graphicsView->resetCachedContent();
        graphicsView->viewport()->update();

        graphicsView->resize(desktop_width, desktop_height);
        graphicsView->show();

        Multimedia_Loader::instance()->playerClearMedia(media_player);
        call_video_update = true;
        if (wtype == 1)
        {
            Multimedia_Loader::instance()->playerSetMedia(media_player, QUrl::fromLocalFile(path_list[Path_List_Index].path));
        }
        else
        {
            Multimedia_Loader::instance()->playerSetMedia(media_player, QUrl(path_list[Path_List_Index].path));
        }
        Multimedia_Loader::instance()->playerPlay(media_player);
    }
    else//未知类型,按本地图像处理
    {
        path_list[Path_List_Index].is_image = true;
        image_movie->setFileName(path_list[Path_List_Index].path);
        Desktop_Background::Second_Update_Widget();
    }
}
void Desktop_Background::geometry_change()
{
    if (sending_info)
    {
        return;
    }
    resize(desktop_width, desktop_height);
    if (path_list.count() == 0)
    {
        return;
    }
    if (Path_List_Index < 0 || Path_List_Index >= path_list.count())
    {
        return;
    }
    if (path_list[Path_List_Index].Empty)
    {
        return;
    }
    if (path_list[Path_List_Index].path.isEmpty())
    {
        return;
    }
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->sizeChange(QSize(desktop_width, desktop_height));
                }
            }
        }
    }
    if (path_list[Path_List_Index].is_image)
    {
        image_movie->setFileName(path_list[Path_List_Index].path);
    }
    else
    {
        graphicsView->resize(desktop_width, desktop_height);
        graphicsView->show();
    }
    Desktop_Background::Second_Update_Widget();
}
void Desktop_Background::plugin_settings_event()
{
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->settingsEvent();
                }
            }
        }
    }
}
void Desktop_Background::load_plugin(QString filepath)
{
    if (filepath.isEmpty())
    {
        return;
    }
    if (plugin_loader->isLoaded())
    {
        unload_plugin();
    }
    plugin_loader->setFileName(filepath);
    if (!plugin_loader->load())
    {
        QMessageBox::critical(nullptr, tr("错误"), tr("插件导入失败:") + " " + plugin_loader->errorString());
        use_plugin = false;
        return;
    }
    if (!is_Ext_plugin())
    {
        QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("是否加载"), filepath + "\n" + tr("该插件元数据不匹配,是否继续加载?"));
        if (name_ans != QMessageBox::Yes)
        {
            plugin_loader->unload();
            use_plugin = false;
            return;
        }
    }
    QObject *pluginInstance = plugin_loader->instance();
    if (!pluginInstance)
    {
        plugin_loader->unload();
        use_plugin = false;
        return;
    }
    plugin_interface = qobject_cast<Ext_Wallpaper_PluginInterface *>(pluginInstance);
    if (plugin_interface)
    {
        if (is_Ext_plugin())
        {
            if (Desktop_Background::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop_Wallpaper"))
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                {
                    plugin_interface->init(path_list[Path_List_Index], send_position_sender);
                    plugin_interface->inited = true;
                    if (theme_color)
                    {
                        plugin_interface->update_style(*theme_color,
                                                       *theme_background_color,
                                                       *theme_text_color,
                                                       *select_text_color,
                                                       *disabled_text_color,
                                                       *checked_icon_path);
                    }
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
                    {
                        if (plugin_interface->inited && theme_color)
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

                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
                    {
                        plugin_interface->init_V_0_0_3(path_list[Path_List_Index],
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
                         "X11_Loader",
                         "Wayland_Loader"}, loader_seek_sender, loader_recive_sender);
                        plugin_interface->easy_desktop_version(Easy_Desktop_Version::easy_desktop_version(), Easy_Desktop_Version::AKA_name());
                    }
                }
                else
                {
                    use_plugin = false;
                    plugin_loader->unload();
                    plugin_interface = nullptr;
                }
            }
        }
    }
}
void Desktop_Background::unload_plugin()
{
    if (!plugin_loader->isLoaded())
    {
        return;
    }
    if (!plugin_interface)
    {
        return;
    }
    if (is_Ext_plugin())
    {
        if (Desktop_Background::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop_Wallpaper"))
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (wallpaper_plugin_item)
                {
                    wallpaper_plugin_item->setParent(nullptr);
                    wallpaper_plugin_item->hide();
                    wallpaper_plugin_item = nullptr;
                }
                plugin_interface->RemovePlugin();
            }
        }
    }
    plugin_loader->unload();
}
bool Desktop_Background::Contains_Ext_Plugin(QString Ext_name, QString plugin_controller_name)
{
    QStringList ext_list = Ext_name.split("|");
    return ext_list.contains(plugin_controller_name);
}
bool Desktop_Background::is_Ext_plugin()
{
    QJsonObject root_obj = plugin_loader->metaData();
    if (!root_obj.contains("MetaData"))
    {
        return false;
    }
    QJsonValue meta_value = root_obj.value("MetaData");
    if (!meta_value.isObject())
    {
        return false;
    }
    QJsonObject meta_obj = meta_value.toObject();
    return meta_obj.contains("Ext_Wallpaper_Plugin");
}
void Desktop_Background::style_update()
{
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited && theme_color)
                {
                    plugin_interface->update_style(*theme_color, *theme_background_color, *theme_text_color, *select_text_color, *disabled_text_color, *checked_icon_path);
                }
            }
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (plugin_interface->inited && theme_color)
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
}
void Desktop_Background::Second_Update_Widget()
{
    if (sending_info)
    {
        return;
    }
    if (use_plugin)
    {
        return;
    }

    QSize image_size;
    int wtype = path_list[Path_List_Index].wallpaper_type;
    if (wtype == 3 && m_remoteImageReady)//远程图像
    {
        QImage tmpImage;
        if (tmpImage.loadFromData(m_remoteImageData))
        {
            image_size = tmpImage.size();
        }
        else
        {
            image_size = QSize(0, 0);
        }
    }
    else if (path_list[Path_List_Index].is_image)
    {
        image_size = Desktop_Background::get_Image_Size(path_list[Path_List_Index].path);
    }
    else
    {
        QSizeF ns = static_cast<Ffmpeg_Video_Item *>(video_item)->nativeSize();
        if (ns.width() > 0 && ns.height() > 0)
        {
            saving_videoSize = ns;
        }
        image_size = saving_videoSize.toSize();
    }

    QSize final_size;
    switch (path_list[Path_List_Index].scale_type)
    {
    case Scale_Type::No:
    {
        final_size = image_size;
        break;
    }
    case Scale_Type::Each:
    {
        final_size = QSize(desktop_width, desktop_height);
        break;
    }
    case Scale_Type::Width:
    {
        int final_height = static_cast<int>(image_size.height() * (static_cast<float>(desktop_width) / image_size.width()));
        final_size = QSize(desktop_width, final_height);
        break;
    }
    case Scale_Type::Height:
    {
        int final_width = static_cast<int>(image_size.width() * (static_cast<float>(desktop_height) / image_size.height()));
        final_size = QSize(final_width, desktop_height);
        break;
    }
    case Scale_Type::Short:
    {
        if (image_size.width() < image_size.height())
        {
            int final_height = static_cast<int>(image_size.height() * (static_cast<float>(desktop_width) / image_size.width()));
            final_size = QSize(desktop_width, final_height);
        }
        else
        {
            int final_width = static_cast<int>(image_size.width() * (static_cast<float>(desktop_height) / image_size.height()));
            final_size = QSize(final_width, desktop_height);
        }
        break;
    }
    case Scale_Type::Long:
    {
        if (image_size.width() > image_size.height())
        {
            int final_height = static_cast<int>(image_size.height() * (static_cast<float>(desktop_width) / image_size.width()));
            final_size = QSize(desktop_width, final_height);
        }
        else
        {
            int final_width = static_cast<int>(image_size.width() * (static_cast<float>(desktop_height) / image_size.height()));
            final_size = QSize(final_width, desktop_height);
        }
        break;
    }
    case Scale_Type::Full:
    {
        float R_width = static_cast<float>(desktop_width) / image_size.width();
        float R_height = static_cast<float>(desktop_height) / image_size.height();
        if (R_width > R_height)
        {
            int final_height = static_cast<int>(image_size.height() * (static_cast<float>(desktop_width) / image_size.width()));
            final_size = QSize(desktop_width, final_height);
        }
        else
        {
            int final_width = static_cast<int>(image_size.width() * (static_cast<float>(desktop_height) / image_size.height()));
            final_size = QSize(final_width, desktop_height);
        }
        break;
    }
    case Scale_Type::User:
    {
        final_size = QSize(path_list[Path_List_Index].wallpaper_width, path_list[Path_List_Index].wallpaper_height);
        break;
    }
    }
    save_final_size = final_size;
    if (path_list[Path_List_Index].mouse_effect)
    {
        final_size = QSizeF(final_size.width() * (1 + abs(path_list[Path_List_Index].k_mouse_move_width)),
                            final_size.height() * (1+ abs(path_list[Path_List_Index].k_mouse_move_height))).toSize();
    }
    else
    {
        final_size = QSizeF(final_size.width() + 4,
                            final_size.height() + 4 * (static_cast<qreal>(final_size.height()) / final_size.width())).toSize();
    }
    if (path_list[Path_List_Index].center)
    {
        base_point = QPoint((desktop_width - final_size.width()) / 2, (desktop_height - final_size.height()) / 2);
    }
    else
    {
        base_point = QPoint(0, 0);
    }
    base_point += QPoint(path_list[Path_List_Index].delta_x, path_list[Path_List_Index].delta_y);
    if (!path_list[Path_List_Index].is_image && path_list[Path_List_Index].on_Antialiasing)
    {
        graphicsView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    }
    else
    {
        graphicsView->setRenderHint(QPainter::Antialiasing, false);
        graphicsView->setRenderHint(QPainter::SmoothPixmapTransform, false);
    }
    if (path_list[Path_List_Index].is_image)
    {
        image_background->move(base_point);
        image_background->resize(final_size);
        image_movie->setScaledSize(final_size);
        image_background->show();
    }
    else
    {
        graphicsView->move(base_point);
        graphicsView->resize(final_size);
        graphicsView->resetTransform();
        static_cast<Ffmpeg_Video_Item *>(video_item)->setSize(final_size);
        static_cast<Ffmpeg_Video_Item *>(video_item)->setAspectRatioMode(Qt::IgnoreAspectRatio);
        graphicsView->show();
    }
    if (path_list[Path_List_Index].mouse_effect)
    {
        int move_x;
        int move_y;
        switch (path_list[Path_List_Index].mouse_control_type)
        {
        case Mouse_Control_Type::Follow_Desktop:
        {
            move_x = int(path_list[Path_List_Index].k_mouse_move_width * (QCursor::pos().x() - (QApplication::desktop()->width() / 2)) * (static_cast<double>(desktop_width) / QApplication::desktop()->width()));
            move_y = int(path_list[Path_List_Index].k_mouse_move_height * (QCursor::pos().y() - (QApplication::desktop()->height() / 2)) * (static_cast<double>(desktop_height) / QApplication::desktop()->height()));
            break;
        }
        case Mouse_Control_Type::Follow_Wallpaper:
        {
            move_x = static_cast<int>((save_final_size.width() * (1 + abs(path_list[Path_List_Index].k_mouse_move_width)) - desktop_width) / 2 * (static_cast<double>(QCursor::pos().x() * 2) / QApplication::desktop()->width() - 1) * (path_list[Path_List_Index].k_mouse_move_width >= 0 ? 1 : -1));
            move_y = static_cast<int>((save_final_size.height() * (1 + abs(path_list[Path_List_Index].k_mouse_move_height)) - desktop_height) / 2 * (static_cast<double>(QCursor::pos().y() * 2) / QApplication::desktop()->height() - 1) * (path_list[Path_List_Index].k_mouse_move_height >= 0 ? 1 : -1));
            break;
        }
        }
        if (path_list[Path_List_Index].is_image)
        {
            image_background->move(base_point + QPoint(move_x, move_y));
        }
        else
        {
            graphicsView->move(base_point + QPoint(move_x, move_y));
        }
        btnCheck->m_start();
    }
    updating = false;
    if (path_list[Path_List_Index].is_image)
    {
        image_movie->start();
    }
    else
    {
        Multimedia_Loader::instance()->playerPlay(media_player);
    }
}
void Desktop_Background::Play()
{
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->play();
                }
            }
        }
    }
    if (image_background->isVisible())
    {
        if (image_movie->state() != QMovie::MovieState::Running)
        {
            if (image_movie->state() == QMovie::MovieState::Paused)
            {
                image_movie->setPaused(false);
            }
            else
            {
                image_movie->start();
            }
        }
    }
    if (graphicsView->isVisible())
    {
        if (Multimedia_Loader::instance()->playerState(media_player) != Multimedia_Loader::PlayingState)
        {
            Multimedia_Loader::instance()->playerPlay(media_player);
        }
    }
}
void Desktop_Background::Pause()
{
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->pause();
                }
            }
        }
    }
    if (image_background->isVisible())
    {
        if (image_movie->state() == QMovie::MovieState::Running)
        {
            image_movie->setPaused(true);
        }
    }
    if (graphicsView->isVisible())
    {
        if (Multimedia_Loader::instance()->playerState(media_player) == Multimedia_Loader::PlayingState)
        {
            Multimedia_Loader::instance()->playerPause(media_player);
        }
    }
}
void Desktop_Background::Mouse_Play()
{
    if (!mouse_effect_supported)
    {
        return;
    }
    if (!btnCheck->m_isRunning())
    {
        btnCheck->m_start();
        Desktop_Background::mouse_move_event(QCursor::pos().x(), QCursor::pos().y());
    }
}
bool Desktop_Background::Get_Playing_State()
{
    if (image_background->isVisible())
    {
        return image_movie->state() == QMovie::MovieState::Running;
    }
    else
    {
        return Multimedia_Loader::instance()->playerState(media_player) == Multimedia_Loader::PlayingState;
    }
}
bool Desktop_Background::Get_Mouse_Playing_State()
{
    return btnCheck->m_isRunning();
}
void Desktop_Background::Mouse_Pause()
{
    btnCheck->m_stop();
}
Desktop_Background::Desktop_Background(QWidget *parent)
    :QWidget(parent)
{
    m_remoteImageReady = false;
    m_remoteImageBuffer = nullptr;
    QNetwork_Loader::instance();

    media_player = Multimedia_Loader::instance()->createMediaPlayer(this);
    video_item  = Multimedia_Loader::instance()->createVideoItem();

    image_movie->stop();
    Multimedia_Loader::instance()->playerStop(media_player);
    image_background->hide();
    graphicsView->hide();
    scene->setItemIndexMethod(QGraphicsScene::NoIndex);
    setAttribute(Qt::WA_StaticContents);
    graphicsView->setRenderHint(QPainter::RenderHint::SmoothPixmapTransform, true);
    move(0, 0);
    image_background->setMovie(image_movie);
    scene->addItem(static_cast<Ffmpeg_Video_Item *>(video_item));
    Multimedia_Loader::instance()->playerSetVideoOutput(media_player, video_item);
    Multimedia_Loader::instance()->playerSetPlaybackOption(media_player, 3);
    image_movie->setCacheMode(QMovie::CacheAll);

    graphicsView->setCacheMode(QGraphicsView::CacheNone);
    graphicsView->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    graphicsView->setOptimizationFlag(QGraphicsView::DontSavePainterState, true);

    holding_pos_timer->setInterval(50);
    connect(holding_pos_timer, &QTimer::timeout, this, [=]()
    {
        if (holding_value < 0)
        {
            if (holding_time < holding_max_time)
            {
                holding_time++;
                if (Multimedia_Loader::instance()->playerDuration(media_player) != 0)
                {
                    Multimedia_Loader::instance()->playerSetPosition(media_player, Multimedia_Loader::instance()->playerDuration(media_player) * -holding_value / 100);
                    holding_pos_timer->stop();
                    holding_time = 0;
                }
            }
            else
            {
                holding_pos_timer->stop();
                holding_time = 0;
            }
        }
        else
        {
            if (holding_time < holding_max_time)
            {
                holding_time++;
                if (Multimedia_Loader::instance()->playerDuration(media_player) != 0)
                {
                    Multimedia_Loader::instance()->playerSetPosition(media_player, holding_value);
                    holding_pos_timer->stop();
                    holding_time = 0;
                }
            }
            else
            {
                holding_pos_timer->stop();
                holding_time = 0;
            }
        }

    });


    Multimedia_Loader::instance()->setVideoItemNativeSizeChangedCallback(video_item, [=](const QSizeF &size)
    {
        if (size.width() <= 0 || size.height() <= 0)
        {
            return;
        }

        if (!graphicsView->updatesEnabled())
        {
            graphicsView->setUpdatesEnabled(true);
        }

        if (call_video_update)
        {
            call_video_update = false;
            Multimedia_Loader::instance()->playerPause(media_player);
            Multimedia_Loader::instance()->videoItemSetSize(video_item, size);
            saving_videoSize = size;
            Desktop_Background::Second_Update_Widget();
        }
        else
        {
            saving_videoSize = size;
        }

        graphicsView->viewport()->update();
    });
    connect(btnCheck, &keyScan::mouse_move, this, &Desktop_Background::mouse_move_event);
    if (mouse_effect_supported)
    {
        btnCheck->start();
    }
    connect(image_movie, &QMovie::frameChanged, this, [=](int frame)
    {
        if (!image_background->isVisible())
        {
            return;
        }
        int all_frame = image_movie->frameCount();
        emit set_dialog_using_qint64(frame, all_frame);
        if (all_frame <= 0)
        {
            emit send_position(0, tr("无意义"));
            return;
        }
        int result = frame * 100 / all_frame;
        emit send_position(result, QString::number(frame));
    });

    Multimedia_Loader::instance()->setPlayerPositionChangedCallback(media_player, [this](qint64 position)
    {
        if (!graphicsView->isVisible())
        {
            return;
        }
        qint64 all_position = Multimedia_Loader::instance()->playerDuration(media_player);
        emit set_dialog_using_qint64(position, all_position);
        if (all_position <= 0)
        {
            emit send_position(0, tr("无意义"));
            return;
        }
        int result = static_cast<int>(position * 100 / all_position);
        position /= 1000;
        int sec = position % 60;
        int min = static_cast<int>(position / 60);
        QString text;
        if (min < 10)
        {
            text = "0";
        }
        text += QString::number(min);
        text += ":";
        if (sec < 10)
        {
            text += "0";
        }
        text += QString::number(sec);
        emit send_position(result, text);
    });

    connect(send_position_sender, &P_Sender::sig_Send_Data, this, [=](QVariant var)
    {
        QList<QVariant> item_list = var.toList();
        if (item_list.count() == 2)
        {
            qint64 pos = 0;
            qint64 dur = 1;
            if (plugin_interface)
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
                {
                    if (plugin_interface->inited)
                    {
                        plugin_interface->get_qint64_pos_and_dur_sender(pos, dur);
                    }
                }
            }
            emit set_dialog_using_qint64(pos, dur);
            emit send_position(item_list[0].toInt(), item_list[1].toString());
        }
    });
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        if (use_plugin)
        {
            if (plugin_interface)
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 2})
                {
                    if (plugin_interface->inited)
                    {
                        plugin_interface->Trans_Update();
                    }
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
Desktop_Background::~Desktop_Background()
{
    if (holding_pos_timer)
    {
        disconnect(holding_pos_timer, &QTimer::timeout, this, nullptr);
        holding_pos_timer->stop();
    }

    if (media_player)
    {
        Multimedia_Loader::instance()->playerStop(media_player);
        Multimedia_Loader::instance()->playerSetVideoOutput(media_player, nullptr);
        Multimedia_Loader::instance()->removePlayerPositionChangedCallback(media_player);
        Multimedia_Loader::instance()->removePlayerStateChangedCallback(media_player);
        Multimedia_Loader::instance()->removePlayerMediaStatusChangedCallback(media_player);
        Multimedia_Loader::instance()->removePlayerCurrentIndexChangedCallback(media_player);
        Multimedia_Loader::instance()->destroyMediaPlayer(media_player);
        media_player = nullptr;
    }
}
void Desktop_Background::Set_Speed(int value)
{
    qreal result = static_cast<qreal>(value) / 100;
    Multimedia_Loader::instance()->playerSetPlaybackRate(media_player, result);
    image_movie->setSpeed(value);
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->setSpeed(value);
                }
            }
        }
    }
}
void Desktop_Background::Set_Pitch(int value)
{
    qreal result = static_cast<qreal>(value) / 100;
    Multimedia_Loader::instance()->playerSetPitch(media_player, result);
    image_movie->setSpeed(value);
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->setPitch(value);
                }
            }
        }
    }
}
void Desktop_Background::Set_Position_qint64(qint64 value)
{
    holding_value = value;
    holding_time = 0;
    holding_pos_timer->start();
    image_movie->jumpToFrame(static_cast<int>(value));
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->setPosition_qint64(value);
                }
            }
        }
    }
}
void Desktop_Background::Set_Volume(int value)
{
    Multimedia_Loader::instance()->playerSetVolume(media_player, value);
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->setVolume(value);
                }
            }
        }
    }
}
void Desktop_Background::Set_Position(int value)
{
    holding_value = -value;
    holding_time = 0;
    holding_pos_timer->start();
    image_movie->jumpToFrame(static_cast<int>(static_cast<double>(image_movie->frameCount() * value) / 100));
    if (use_plugin)
    {
        if (plugin_interface)
        {
            if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (plugin_interface->inited)
                {
                    plugin_interface->setPosition(value);
                }
            }
        }
    }
}
static bool sort_data(Path_Info list1, Path_Info list2)
{
    uint id_1 = list1.id;
    uint id_2 = list2.id;
    return id_1 < id_2;
}
void Desktop_Background::save(QSettings *settings)
{
    settings->beginGroup("Background");
    if (Path_List_Index != 0) settings->setValue("Path_List_Index", Path_List_Index);
    if (path_list.count() != 0) settings->setValue("Path_List_Count", path_list.count());
    settings->endGroup();
    for (int i = 0; i < path_list.count(); i++)
    {
        settings->beginGroup(QString("Wallpaper%1").arg(i));
        if (path_list[i].Empty != true) settings->setValue("Empty", path_list[i].Empty);
        if (path_list[i].id != 0) settings->setValue("id", path_list[i].id);
        if (path_list[i].name != QStringLiteral("")) settings->setValue("name", path_list[i].name);
        if (path_list[i].is_image != true) settings->setValue("is_image", path_list[i].is_image);
        if (path_list[i].path != QStringLiteral("")) settings->setValue("path", path_list[i].path);
        int index;
        switch (path_list[i].scale_type)
        {
        case Scale_Type::No:
        {
            index = 0;
            break;
        }
        case Scale_Type::Each:
        {
            index = 1;
            break;
        }
        case Scale_Type::Width:
        {
            index = 2;
            break;
        }
        case Scale_Type::Height:
        {
            index = 3;
            break;
        }
        case Scale_Type::Short:
        {
            index = 4;
            break;
        }
        case Scale_Type::Long:
        {
            index = 5;
            break;
        }
        case Scale_Type::Full:
        {
            index = 6;
            break;
        }
        case Scale_Type::User:
        {
            index = 7;
            break;
        }
        }
        if (index != 6) settings->setValue("scale_type", index);
        if (path_list[i].center != true) settings->setValue("center", path_list[i].center);
        if (path_list[i].mouse_effect != false) settings->setValue("mouse_effect", path_list[i].mouse_effect);
        if (!qFuzzyCompare(path_list[i].k_mouse_move_width, 0)) settings->setValue("k_mouse_move_width", path_list[i].k_mouse_move_width);
        if (!qFuzzyCompare(path_list[i].k_mouse_move_height, 0)) settings->setValue("k_mouse_move_height", path_list[i].k_mouse_move_height);
        if (path_list[i].delta_x != 0) settings->setValue("delta_x", path_list[i].delta_x);
        if (path_list[i].delta_y != 0) settings->setValue("delta_y", path_list[i].delta_y);
        if (path_list[i].on_Antialiasing != true) settings->setValue("on_Antialiasing", path_list[i].on_Antialiasing);
        index = 0;
        switch (path_list[i].mouse_control_type)
        {
        case Mouse_Control_Type::Follow_Desktop:
        {
            index = 0;
            break;
        }
        case Mouse_Control_Type::Follow_Wallpaper:
        {
            index = 1;
            break;
        }
        }
        if (index != 0) settings->setValue("mouse_control_type", index);
        if (path_list[i].wallpaper_width != 0) settings->setValue("wallpaper_width", path_list[i].wallpaper_width);
        if (path_list[i].wallpaper_height != 0) settings->setValue("wallpaper_height", path_list[i].wallpaper_height);

        if (path_list[i].wallpaper_type != -1) settings->setValue("wallpaper_type", path_list[i].wallpaper_type);
        settings->endGroup();
    }

    if (use_plugin && plugin_interface)
    {
        if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
        {
            if (Trans_Sender::save_from_button) plugin_interface->call_plugin_save();
        }
    }
}

void Desktop_Background::load(QSettings *settings)
{
    sending_info = true;
    settings->beginGroup("Background");
    path_list.clear();
    Path_List_Index = settings->value("Path_List_Index", 0).toInt();
    int path_list_count = settings->value("Path_List_Count", 0).toInt();
    settings->endGroup();
    for (int i = 0; i < path_list_count; i++)
    {
        settings->beginGroup(QString("Wallpaper%1").arg(i));
        bool Empty = settings->value("Empty", true).toBool();
        Ext_Path_Info_V_0_0_1 info{0};
        if (Empty)
        {
            info.Empty = true;
            info.id = 0;
            info.name = "";
            info.is_image = true;
            info.path = "";
            info.scale_type = Scale_Type::Full;
            info.center = true;
            info.mouse_effect = false;
            info.k_mouse_move_width = 0;
            info.k_mouse_move_height = 0;
            info.delta_x = 0;
            info.delta_y = 0;
            info.on_Antialiasing = true;
            info.mouse_control_type = Mouse_Control_Type::Follow_Desktop;
            info.wallpaper_width = 0;
            info.wallpaper_height = 0;
            info.wallpaper_type = 0;
        }
        else
        {
            info.Empty = false;
            info.id = static_cast<uint>(settings->value("id", 0).toInt());
            info.name = settings->value("name", "").toString();
            info.is_image = settings->value("is_image", true).toBool();
            info.path = settings->value("path", "").toString();
            info.scale_type = (QList<Scale_Type>()
                               <<Scale_Type::No
                               <<Scale_Type::Each
                               <<Scale_Type::Width
                               <<Scale_Type::Height
                               <<Scale_Type::Short
                               <<Scale_Type::Long
                               <<Scale_Type::Full
                               <<Scale_Type::User
                               )[settings->value("scale_type", 6).toInt()];
            info.center = settings->value("center", true).toBool();
            info.mouse_effect = settings->value("mouse_effect", false).toBool();
            info.k_mouse_move_width = settings->value("k_mouse_move_width", 0).toDouble();
            info.k_mouse_move_height = settings->value("k_mouse_move_height", 0).toDouble();
            info.delta_x = settings->value("delta_x", 0).toInt();
            info.delta_y = settings->value("delta_y", 0).toInt();
            info.on_Antialiasing = settings->value("on_Antialiasing", true).toBool();
            info.mouse_control_type = (QList<Mouse_Control_Type>()
                                       <<Mouse_Control_Type::Follow_Desktop
                                       <<Mouse_Control_Type::Follow_Wallpaper
                                       )[settings->value("mouse_control_type", 0).toInt()];
            info.wallpaper_width = settings->value("wallpaper_width", 0).toInt();
            info.wallpaper_height = settings->value("wallpaper_height", 0).toInt();

            int wtype = settings->value("wallpaper_type", -1).toInt();
            if (wtype == -1)
            {
                if (info.path.endsWith(".so"))
                {
                    wtype = 2;//Plugin
                }
                else if (info.is_image)
                {
                    wtype = 0;//本地图像
                }
                else
                {
                    wtype = 1;//本地视频
                }
            }
            info.wallpaper_type = wtype;
        }
        path_list << info;
        settings->endGroup();
    }
    if (path_list.count() == 0)
    {
        Ext_Path_Info_V_0_0_1 defaultInfo(0);
        defaultInfo.Empty = true;
        defaultInfo.id = 0;
        defaultInfo.name = "";
        defaultInfo.is_image = true;
        defaultInfo.path = "";
        defaultInfo.scale_type = Scale_Type::Full;
        defaultInfo.center = true;
        defaultInfo.mouse_effect = false;
        defaultInfo.k_mouse_move_width = 0;
        defaultInfo.k_mouse_move_height = 0;
        defaultInfo.delta_x = 0;
        defaultInfo.delta_y = 0;
        defaultInfo.on_Antialiasing = true;
        defaultInfo.mouse_control_type = Mouse_Control_Type::Follow_Desktop;
        defaultInfo.wallpaper_width = 0;
        defaultInfo.wallpaper_height = 0;
        defaultInfo.wallpaper_type = 0;
        path_list << defaultInfo;
    }
    sending_info = false;
    Update_Widget();
}
