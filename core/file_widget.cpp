#include "file_widget.h"
#include "tools/file/file_control.h"
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QMimeDatabase>
#include <QRegularExpression>
#include "core/tools/my_x11_libs.h"
#include "core/tools/my_linux_libs.h"
#include <QMessageBox>
#include "core/module/file_icon_provider.h"
#include "core/select/select_sender.h"
void File_Widget::Set_Base_Icon()
{
    clearRemoteImage();
    movie_size = get_Image_Size(":/base/folder.svg");
    if (movie_size.isValid())
    {
        movie->setFileName(":/base/folder.svg");
        emit Basic_Widget::size_changed(Carrier->size());
    }
}
File_Widget::File_Widget(QWidget *parent)
    :Process_Widget(parent)
{
    is_file_widget = true;
    Set_Base_Icon();
    this->process_name_label->setText(tr("文件"));
    if (set_auto_resize->isChecked())
    {
        auto_set_font_size();
    }
    menu->insertAction(break_out, open_way);
    menu->insertAction(break_out, open_path_way);
    menu->insertAction(break_out, open_in_Terminal_action);
    menu->insertSeparator(open_in_Terminal_action);
    menu->insertSeparator(break_out);
    set_file_process->addAction(set_file_as_file);
    set_file_process->addAction(set_file_as_dir);
    setting_menu->insertMenu(set_process, set_file_process);

    use_file_name_icon_action->setCheckable(true);
    use_file_name_icon_action->setChecked(use_file_name_icon);
    setting_menu->addAction(use_file_name_icon_action);

    setting_menu->insertAction(set_name, use_file_name_icon_action);
    menu->addSeparator();
    menu->addAction(show_info);

    process_string = "dde-file-manager --show-item " + File_Control::FilenameForBash(file_path);
    Extra_Pressed_Do();
}
File_Widget::~File_Widget()
{
    if (file_widget_list)
    {
        file_widget_list->removeOne(this);
    }
}
void File_Widget::Extra_Pressed_Do()
{
    update_running_path();
}
void File_Widget::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == open_way)
    {
        if (ask_batch_apply(tr("打开方式")))
        {
            Select_Sender::instance()->Send_Sig(this, Signal::OpenWay, QVariant());
        }
        sig_openWay();
    }
    else if (know_what == open_path_way)
    {
        if (ask_batch_apply(tr("打开所在位置")))
        {
            Select_Sender::instance()->Send_Sig(this, Signal::OpenPath, QVariant());
        }
        sig_openPath();
    }
    else if (know_what == open_in_Terminal_action)
    {
        if (ask_batch_apply(tr("在终端中打开")))
        {
            Select_Sender::instance()->Send_Sig(this, Signal::OpenInTerminal, QVariant());
        }
        sig_openInTerminal();
    }
    else if (know_what == set_file_as_file || know_what == set_file_as_dir)
    {
        clearRemoteImage();
        update_running_path();
        QString filepath;
        QString name;
        if (know_what == set_file_as_file)
        {
            filepath = QFileDialog::getOpenFileName(nullptr, tr("获取文件"), running_path);
            name = QFileInfo(filepath).fileName();
        }
        else
        {
            filepath = QFileDialog::getExistingDirectory(nullptr, tr("获取文件夹"), running_path);
            name = QDir(filepath).dirName();
        }
        My_X11_Libs::X11_Raise();
        if (filepath.isEmpty())
        {
            return;
        }
        file_path = filepath;
        QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("确认名称"), tr("将设为名称:") + name + tr("\n请确认是否应用"));
        if (name_ans == QMessageBox::Yes)
        {
            this->process_name_label->setText(name);
            if (set_auto_resize->isChecked())
            {
                auto_set_font_size();
            }
        }
        QMessageBox::StandardButton image_ans = QMessageBox::question(nullptr, tr("确认图像"), tr("是否使用推测图像"));
        if (image_ans == QMessageBox::Yes)
        {
            if (know_what == set_file_as_file)
            {
                QFileInfo fileInfo(filepath);
                QMimeDatabase mimeDb;
                QMimeType mimeType;
                mimeType = mimeDb.mimeTypeForFile(fileInfo);
                QString mimeName = mimeType.name();
                if (mimeName.startsWith("image/"))
                {
                    movie_size = get_Image_Size(file_path);
                    if (movie_size.isValid())
                    {
                        theme_image = false;
                        movie->setFileName(file_path);
                        emit Basic_Widget::size_changed(Carrier->size());
                    }
                    else
                    {
                        theme_image = true;
                        QIcon icon = QIcon::fromTheme(mimeType.iconName());
                        theme_name = mimeType.iconName();
                        if (icon.isNull())
                        {
                            icon = QIcon::fromTheme(mimeType.genericIconName());
                            theme_name = mimeType.genericIconName();
                        }
                        if (icon.isNull())
                        {
                            theme_name = "unknown";
                        }
                        just_show_image->setIcon(QIcon::fromTheme(theme_name));
                        just_show_image->setIconSize(QSize(128, 128));
                        just_show_image->show();
                        movie->setFileName("");
                        movie_size = QSize(128, 128);
                        emit Basic_Widget::size_changed(Carrier->size());
                    }
                }
                else if (mimeName == "application/x-desktop")
                {
                    theme_image = true;
                    QSettings desktopSettings(file_path, QSettings::IniFormat);
                    desktopSettings.setIniCodec("UTF-8");
                    desktopSettings.beginGroup("Desktop Entry");
                    theme_name = desktopSettings.value("Icon", "application").toString();
                    desktopSettings.endGroup();
                    just_show_image->setIcon(QIcon::fromTheme(theme_name));
                    just_show_image->setIconSize(QSize(128, 128));
                    just_show_image->show();
                    movie->setFileName("");
                    movie_size = QSize(128, 128);
                    emit Basic_Widget::size_changed(Carrier->size());
                }
                else
                {
                    theme_image = true;
                    QIcon icon = QIcon::fromTheme(mimeType.iconName());
                    theme_name = mimeType.iconName();
                    if (icon.isNull())
                    {
                        icon = QIcon::fromTheme(mimeType.genericIconName());
                        theme_name = mimeType.genericIconName();
                    }
                    if (icon.isNull())
                    {
                        theme_name = "unknown";
                    }
                    just_show_image->setIcon(QIcon::fromTheme(theme_name));
                    just_show_image->setIconSize(QSize(128, 128));
                    just_show_image->show();
                    movie->setFileName("");
                    movie_size = QSize(128, 128);
                    emit Basic_Widget::size_changed(Carrier->size());
                }
            }
            else
            {
                theme_image = true;
                theme_name = "folder";
                just_show_image->setIcon(QIcon::fromTheme(theme_name));
                just_show_image->setIconSize(QSize(128, 128));
                just_show_image->show();
                movie->setFileName("");
                movie_size = QSize(128, 128);
                emit Basic_Widget::size_changed(Carrier->size());
            }
        }
        process_string = get_running_process(file_path);
        QMessageBox::StandardButton final_ans = QMessageBox::question(nullptr, tr("确认进程"), tr("默认进程:") + process_string + tr("\n请确认是否应用"));
        if (final_ans != QMessageBox::Yes)
        {
            m_text_dialog->Setup({"设置运行进程", "设置运行进程:", staticMetaObject.className()}, {"设置运行进程", "设置运行进程:"}, process_string,
                                 [this]()
            {
                QString final_string = m_text_dialog->getText();
                if (final_string.isEmpty())
                {
                    process_string = "";
                }
                else
                {
                    process_string = final_string;
                }
            }, nullptr);
        }
    }
    else if (know_what == show_info)
    {
        if (ask_batch_apply(tr("属性")))
        {
            Select_Sender::instance()->Send_Sig(this, Signal::ShowInfo, QVariant());
        }
        sig_showInfo();
    }
    else if (know_what == use_file_name_icon_action)
    {
        use_file_name_icon = use_file_name_icon_action->isChecked();
        update_icon_by_mode();
    }
    else
    {
        context_solution(know_what);
    }
}
void File_Widget::quickly_set(QString filepath)
{
    if (filepath.isEmpty())
    {
        return;
    }
    if (!QUrl(filepath).isValid())
    {
        return;
    }
    clearRemoteImage();
    QFileInfo fileInfo(filepath);
    this->process_name_label->setText(fileInfo.fileName());
    file_path = filepath;
    use_file_name_icon = true;
    use_file_name_icon_action->setChecked(true);
    update_icon_by_mode();
    process_string = get_running_process(file_path);
}
void File_Widget::sig_openWay()
{
    if (file_path.isEmpty())
    {
        return;
    }
    QString m_process_str = "dde-file-manager -d -o";
    if (file_open_way_process)
    {
        m_process_str = *file_open_way_process;
    }
    if (!m_process_str.contains("%F"))
    {
        m_process_str += " %F";
    }
    m_process_str.replace("%F", File_Control::FilenameForBash(file_path));
    My_Linux_Libs::make_command(running_path, m_process_str);
}
void File_Widget::sig_openPath()
{
    if (file_path.isEmpty())
    {
        return;
    }
    QString m_process_str = "dde-file-manager --show-item";
    if (file_open_path_process)
    {
        m_process_str = *file_open_path_process;
    }
    if (!m_process_str.contains("%F"))
    {
        m_process_str += " %F";
    }
    m_process_str.replace("%F", File_Control::FilenameForBash(file_path));
    My_Linux_Libs::make_command(running_path, m_process_str);
}
void File_Widget::sig_openInTerminal()
{
    if (file_path.isEmpty())
    {
        return;
    }
    QString m_process_str = "deepin-terminal -w";
    if (terminal_process)
    {
        m_process_str = *terminal_process;
    }
    if (!m_process_str.contains("%F"))
    {
        m_process_str += " %F";
    }
    if (QFileInfo(file_path).isDir())
    {
        m_process_str.replace("%F", File_Control::FilenameForBash(file_path));
    }
    else
    {
        m_process_str.replace("%F", File_Control::FilenameForBash(QFileInfo(file_path).absolutePath()));
    }
    My_Linux_Libs::make_command(running_path, m_process_str);
}
void File_Widget::sig_showInfo()
{
    if (file_path.isEmpty())
    {
        return;
    }
    QString m_process_str = "dde-file-manager -p";
    if (file_open_info_process)
    {
        m_process_str = *file_open_info_process;
    }
    m_process_str += " ";
    m_process_str += File_Control::FilenameForBash(file_path);
    My_Linux_Libs::make_command(running_path, m_process_str);
}
QString File_Widget::get_running_process(QString m_file_path)
{
    return My_Linux_Libs::get_command_by_file(m_file_path);
}
void File_Widget::update_running_path()
{
    QFileInfo fileInfo = QFileInfo(file_path);
    if (fileInfo.isDir())
    {
        QDir file_dir = QDir(file_path);
        file_dir.cdUp();
        running_path = file_dir.path();
    }
    else
    {
        running_path = fileInfo.absolutePath();
    }
    QDir file_dir = QDir(file_path);
    if (!file_dir.exists())
    {
        running_path = QDir::homePath();
    }
}
void File_Widget::set_file_or_dir(bool file)
{
    clearRemoteImage();
    update_running_path();
    QString filepath;
    if (file)
    {
        filepath = QFileDialog::getOpenFileName(nullptr, tr("获取文件"), running_path);
    }
    else
    {
        filepath = QFileDialog::getExistingDirectory(nullptr, tr("获取文件夹"), running_path);
    }
    My_X11_Libs::X11_Raise();
    if (filepath.isEmpty())
    {
        return;
    }
    file_path = filepath;
    process_string = get_running_process(file_path);
    QMessageBox::StandardButton final_ans = QMessageBox::question(nullptr, tr("确认进程"), tr("默认进程:") + process_string + tr("\n请确认是否应用"));
    if (final_ans != QMessageBox::Yes)
    {
        m_text_dialog->Setup({"设置运行进程", "设置运行进程:", staticMetaObject.className()}, {"设置运行进程", "设置运行进程:"}, process_string,
                             [this]()
        {
            QString final_string = m_text_dialog->getText();
            if (final_string.isEmpty())
            {
                process_string = "";
            }
            else
            {
                process_string = final_string;
            }
        }, nullptr);
    }

    update_icon_by_mode();
}
void File_Widget::save(QSettings *settings)
{
    Process_Widget::save(settings);
    settings->setValue("file_path", file_path);
    if (use_file_name_icon != true) settings->setValue("use_file_name_icon", use_file_name_icon);
}
void File_Widget::load(QSettings *settings)
{
    Process_Widget::load(settings);
    QStringList process_string_list = process_string.split(" ");
    file_path = process_string_list.last();
    if (file_path.isEmpty())
    {
        file_path = QDir::homePath();
    }
    file_path = settings->value("file_path", file_path).toString();
    use_file_name_icon = settings->value("use_file_name_icon", true).toBool();
    use_file_name_icon_action->setChecked(use_file_name_icon);
    update_icon_by_mode();
}
void File_Widget::update_icon_from_file_path()
{
    if (file_path.isEmpty())
    {
        Set_Base_Icon();
        return;
    }
    QFileInfo fileInfo(file_path);
    QIcon icon = FileIcon_Provider::instance()->icon(fileInfo);
    QPixmap pixmap = icon.pixmap(QSize(128, 128));
    if (pixmap.isNull())
    {
        Set_Base_Icon();
        return;
    }
    clearRemoteImage();
    theme_image = true;
    theme_name = "";
    movie->setFileName("");
    just_show_image->setIcon(QIcon(pixmap));
    just_show_image->setIconSize(QSize(128, 128));
    just_show_image->show();
    movie_size = QSize(128, 128);
    emit Basic_Widget::size_changed(Carrier->size());
}
void File_Widget::on_image_set_by_user()
{
    use_file_name_icon = false;
    use_file_name_icon_action->setChecked(false);
}
void File_Widget::update_icon_by_old_logic()
{
    if (file_path.isEmpty())
    {
        Set_Base_Icon();
        return;
    }
    clearRemoteImage();
    QFileInfo fileInfo(file_path);
    this->process_name_label->setText(fileInfo.fileName());
    if (!fileInfo.isDir())
    {
        QMimeDatabase mimeDb;
        QMimeType mimeType;
        mimeType = mimeDb.mimeTypeForFile(fileInfo);
        QString mimeName = mimeType.name();
        if (mimeName.startsWith("image/"))
        {
            movie_size = get_Image_Size(file_path);
            if (movie_size.isValid() && movie_size != QSize(0, 0))
            {
                theme_image = false;
                movie->setFileName(file_path);
                emit Basic_Widget::size_changed(Carrier->size());
            }
            else
            {
                theme_image = true;
                QIcon icon = QIcon::fromTheme(mimeType.iconName());
                theme_name = mimeType.iconName();
                if (icon.isNull())
                {
                    icon = QIcon::fromTheme(mimeType.genericIconName());
                    theme_name = mimeType.genericIconName();
                }
                if (icon.isNull())
                {
                    theme_name = "unknown";
                }
                just_show_image->setIcon(QIcon::fromTheme(theme_name));
                just_show_image->setIconSize(QSize(128, 128));
                just_show_image->show();
                movie->setFileName("");
                movie_size = QSize(128, 128);
                emit Basic_Widget::size_changed(Carrier->size());
            }
        }
        else if (mimeName == "application/x-desktop")
        {
            theme_image = true;
            QSettings desktopSettings(file_path, QSettings::IniFormat);
            desktopSettings.setIniCodec("UTF-8");
            desktopSettings.beginGroup("Desktop Entry");
            theme_name = desktopSettings.value("Icon", "application").toString();
            desktopSettings.endGroup();
            just_show_image->setIcon(QIcon::fromTheme(theme_name));
            just_show_image->setIconSize(QSize(128, 128));
            just_show_image->show();
            movie->setFileName("");
            movie_size = QSize(128, 128);
            emit Basic_Widget::size_changed(Carrier->size());
        }
        else
        {
            theme_image = true;
            QIcon icon = QIcon::fromTheme(mimeType.iconName());
            theme_name = mimeType.iconName();
            if (icon.isNull())
            {
                icon = QIcon::fromTheme(mimeType.genericIconName());
                theme_name = mimeType.genericIconName();
            }
            if (icon.isNull())
            {
                theme_name = "unknown";
            }
            just_show_image->setIcon(QIcon::fromTheme(theme_name));
            just_show_image->setIconSize(QSize(128, 128));
            just_show_image->show();
            movie->setFileName("");
            movie_size = QSize(128, 128);
            emit Basic_Widget::size_changed(Carrier->size());
        }
    }
    else
    {
        theme_image = true;
        theme_name = "folder";
        just_show_image->setIcon(QIcon::fromTheme(theme_name));
        just_show_image->setIconSize(QSize(128, 128));
        just_show_image->show();
        movie->setFileName("");
        movie_size = QSize(128, 128);
        emit Basic_Widget::size_changed(Carrier->size());
    }
}
void File_Widget::update_icon_by_mode()
{
    if (use_file_name_icon)
    {
        update_icon_from_file_path();
    }
    else
    {
        update_icon_by_old_logic();
    }
}
