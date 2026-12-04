#include "process_widget.h"
#include "core/select/select_sender.h"
#include "core/select/select_carrier_registry.h"
#include <QDir>
#include <QCursor>
#include <QMouseEvent>
#include <QFileDialog>
#include <QMessageBox>
#include "core/dialog/double_font_dialog.h"
#include "core/dialog/three_color_widget_appearance_dialog.h"
#include <QColorDialog>
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/three_color_dialog.h"
#include "core/dialog/single_double_dialog.h"
#include "core/tools/my_x11_libs.h"
#include "core/tools/my_linux_libs.h"
#include "core/libraryload/qnetwork_loader.h"
#include <QPointer>
#include "core/dialog/local_or_remote_image_dialog.h"
QSize Process_Widget::get_Image_Size(QString path)
{
    QImageReader reader(path);
    if (!reader.canRead())
    {
        return QSize(0, 0);
    }
    QSize size = reader.size();
    if (!size.isValid())
    {
        QImage image = reader.read();
        if (!image.isNull())
        {
            size = image.size();
        }
    }
    return size;
}
void Process_Widget::clearRemoteImage()
{
    m_isRemote = false;
    m_remoteUrl.clear();
    m_remoteImageData.clear();
    m_remoteImageReady = false;
    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }
    movie->stop();
    movie->setFileName("");
    movie->setDevice(nullptr);
    image_label->setMovie(nullptr);
    image_label->setText("");
    just_show_image->hide();
    theme_image = false;
}
void Process_Widget::Extra_Pressed_Do()
{}
void Process_Widget::Set_Base_Icon()
{
    clearRemoteImage();
    movie_size = get_Image_Size(":/base/deepin-launcher.svg");
    if (movie_size.isValid())
    {
        movie->setFileName(":/base/deepin-launcher.svg");
        emit Basic_Widget::size_changed(Carrier->size());
    }
}
void Process_Widget::background_changed()
{
    if (left_mouse_on_press)
    {
        Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(press_color.red()).arg(press_color.green()).arg(press_color.blue()).arg(press_color.alpha()).arg(background_radius));
    }
    else
    {
        Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(basic_color.red()).arg(basic_color.green()).arg(basic_color.blue()).arg(basic_color.alpha()).arg(background_radius));
    }
}
void Process_Widget::open_appearance_dialog()
{
    int radius = background_radius;
    QColor basic = basic_color;
    QColor press = press_color;
    QColor hover = hover_color;
    bool show_close = show_close_button->isChecked();
    int close_pos = static_cast<int>(close_button_pos);
    bool show_select = show_select_button->isChecked();
    int select_pos = static_cast<int>(select_button_pos);

    Three_Color_Widget_Appearance_Dialog::showDialog(
        nullptr,
        radius, basic, press, hover, show_close, close_pos, show_select, select_pos,
        [this](int r, QColor bc, QColor pc, QColor hc, bool sc, int cp, bool ss, int sp)
        {
            background_radius = r;
            basic_color = bc;
            press_color = pc;
            hover_color = hc;
            show_close_button->setChecked(sc);
            close_button->setVisible(sc);
            close_button_pos = static_cast<Button_Pos>(cp);
            show_select_button->setChecked(ss);
            if (!ss)
            {
                select_tags = false;
                select_button->setVisible(false);
            }
            select_button_pos = static_cast<Button_Pos>(sp);
            update_close_button_pos();
            background_changed();
        },
        nullptr);
}
void Process_Widget::on_image_set_by_user()
{}
void Process_Widget::sig_setBackgroundColor(QList<QColor> colors)
{
    basic_color = colors[0];
    if (colors.count() >= 3)
    {
        press_color = colors[1];
        hover_color = colors[2];
    }
    if (left_mouse_on_press)
    {
        Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(press_color.red()).arg(press_color.green()).arg(press_color.blue()).arg(press_color.alpha()).arg(background_radius));
    }
    else
    {
        Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(basic_color.red()).arg(basic_color.green()).arg(basic_color.blue()).arg(basic_color.alpha()).arg(background_radius));
    }
}
void Process_Widget::sig_run()
{
    emit Pressed();
}
Process_Widget::Process_Widget(QWidget *parent)
    :Basic_Widget(parent)
{
    m_isRemote = false;
    m_remoteImageReady = false;
    m_remoteImageBuffer = nullptr;
    m_networkRequestId = 0;
    show();
    this->background_color = QColor(255, 255, 255, 0);
    Update_Background();
    Carrier->setMouseTracking(true);
    this->Carrier->setStyleSheet("background:rgba(255,255,255,50);border-radius: 10px 10px;");
    just_show_image->setStyleSheet("background:rgba(0,0,0,0);border-radius: 10px 10px;");
    just_show_image->setFocusPolicy(Qt::NoFocus);
    just_show_image->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    just_show_image->setMouseTracking(true);
    movie->setFileName(":/base/deepin-launcher.svg");
    movie_size = get_Image_Size(movie->fileName());
    image_label->setMovie(movie);
    image_label->setAlignment(Qt::AlignCenter);
    image_label->setMouseTracking(true);
    image_label->setStyleSheet("background:rgba(0,0,0,0)");
    image_label->show();
    movie->start();
    process_name_label->setMouseTracking(true);
    process_name_label->setAlignment(Qt::AlignCenter);
    process_name_label->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    process_name_label->setText(tr("进程"));
    process_name_label->setStyleSheet("background:rgba(0,0,0,0)");
    process_name_label->text_color = QColor(0, 0, 0, 255);
    process_name_label->outlineWidth = 2;
    process_name_label->outlineColor = QColor(255, 255, 255, 255);
    menu->addAction(run_action);
    single_press_mode_action->setCheckable(true);
    single_press_mode_action->setChecked(true);
    setting_menu->addAction(single_press_mode_action);
    setting_menu->addAction(set_image);
    setting_menu->addAction(reset_image);
    setting_menu->addAction(set_name);
    setting_menu->addAction(set_font);
    setting_menu->addAction(set_auto_resize);
    set_auto_resize->setCheckable(true);
    set_auto_resize->setChecked(false);
    setting_menu->addAction(set_text_color);
    name_out_line_menu->addAction(set_out_line_width);
    name_out_line_menu->addAction(set_out_line_color);
    setting_menu->addMenu(name_out_line_menu);
    setting_menu->addAction(set_height_percent);
    setting_menu->addSeparator();
    setting_menu->addAction(set_process);
    setting_menu->addAction(set_by_desktop);
#ifdef USE_PLATFORM_WIN32
    set_by_desktop->setEnabled(false);
#endif
    menu->addAction(break_out);
    menu->addAction(clean_break_out);
    menu->addMenu(setting_menu);
    Basic_Widget::basic_context(menu);
#ifdef USE_PLATFORM_WIN32
    process_string = "dir";
#else
    process_string = "ls";
#endif
    running_path = QDir::homePath();
    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        Carrier->resize(size);
        if (movie_size.isValid())
        {
            int max_width = size.width() - 10;
            int max_height = static_cast<int>((size.height() - 15) * height_percent);
            float k_width = float(max_width) / movie_size.width();
            float k_height = float(max_height) / movie_size.height();
            QSize final_size;
            if (k_width < k_height)
            {
                final_size = QSize(max_width, int(movie_size.height() * k_width));
            }
            else
            {
                final_size = QSize(int(movie_size.width() * k_height), max_height);
            }
            just_show_image->setIconSize(final_size);
            image_label->resize(size.width(), final_size.height());
            just_show_image->resize(image_label->size());
            image_label->move(0, 5);
            process_name_label->resize(size.width(), size.height() - final_size.height() - 5);
            process_name_label->move(0, 7 + final_size.height());
            movie->setScaledSize(final_size);
            if (theme_image)
            {
                just_show_image->show();
                image_label->setMovie(nullptr);
                image_label->setText("");
            }
            else
            {
                just_show_image->hide();
                image_label->setMovie(movie);
                if (movie->state() == QMovie::NotRunning)
                {
                    movie->start();
                }
                else
                {
                    movie->jumpToNextFrame();
                    movie->setPaused(true);
                    movie->setPaused(false);
                }
            }
            just_show_image->lower();
        }
        if (set_auto_resize->isChecked())
        {
            auto_set_font_size();
        }
    });
    connect(this, &Process_Widget::Pressed, this, [=]
    {
        Extra_Pressed_Do();
        if (process_string.isEmpty())
        {
            return;
        }
        if (running_path.isEmpty())
        {
            return;
        }
        My_Linux_Libs::make_command(running_path, process_string);
    });
    double_click_timer->setInterval(500);
    double_click_timer->setSingleShot(true);
    resize(75, 75);
}
void Process_Widget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        left_mouse_on_press = true;
        moved = false;
        Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(press_color.red()).arg(press_color.green()).arg(press_color.blue()).arg(press_color.alpha()).arg(background_radius));
        if (!single_press_mode_action->isChecked())
        {
            if (!double_click_timer->isActive())
            {
                double_click_timer->start();
            }
            else
            {
                double_click_timer->stop();
                if (ask_batch_apply(tr("运行")))
                {
                    Select_Sender::instance()->Send_Sig(this, Signal::Run, QVariant());
                }
                emit Pressed();
            }
        }
    }
    Basic_Widget::mousePressEvent(event);
}
void Process_Widget::mouseReleaseEvent(QMouseEvent *event)
{
    if (left_mouse_on_press)
    {
        if (event->button() == Qt::LeftButton)
        {
            Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(basic_color.red()).arg(basic_color.green()).arg(basic_color.blue()).arg(basic_color.alpha()).arg(background_radius));
            if (!moved)
            {
                if (single_press_mode_action->isChecked())
                {
                    if (ask_batch_apply(tr("运行")))
                    {
                        Select_Sender::instance()->Send_Sig(this, Signal::Run, QVariant());
                    }
                    emit Pressed();
                }
            }
        }
    }
    left_mouse_on_press = false;
    Basic_Widget::mouseReleaseEvent(event);
}
void Process_Widget::mouseMoveEvent(QMouseEvent *event)
{
    if (Carrier->geometry().contains(event->pos()))
    {
        background_changed();
    }
    else
    {
        Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(basic_color.red()).arg(basic_color.green()).arg(basic_color.blue()).arg(basic_color.alpha()).arg(background_radius));
    }
    moved = true;
    Basic_Widget::mouseMoveEvent(event);
}
void Process_Widget::enterEvent(QEvent *event)
{
    (void)event;
    Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(hover_color.red()).arg(hover_color.green()).arg(hover_color.blue()).arg(hover_color.alpha()).arg(background_radius));
}
void Process_Widget::leaveEvent(QEvent *event)
{
    (void)event;
    Carrier->setStyleSheet(QString("background:rgba(%1,%2,%3,%4);border-radius: %5px %5px;").arg(basic_color.red()).arg(basic_color.green()).arg(basic_color.blue()).arg(basic_color.alpha()).arg(background_radius));
}
void Process_Widget::context_solution(QAction *know_what)
{
    if (know_what == run_action)
    {
        if (ask_batch_apply(tr("运行")))
        {
            Select_Sender::instance()->Send_Sig(this, Signal::Run, QVariant());
        }
        emit Pressed();
    }
    else if (know_what == set_image)
    {
        QString path_or_url;
        bool isRemote = false;
        Local_or_Remote_Image_Dialog::showDialog(
            nullptr,
            path_or_url,
            isRemote,
            [this](const QString &path_or_url, bool isRemote)
            {
                if (path_or_url.isEmpty())
                {
                    return;
                }
                clearRemoteImage();
                if (!isRemote)
                {
                    QSize sz = get_Image_Size(path_or_url);
                    if (sz.isValid())
                    {
                        movie_size = sz;
                        movie->setFileName(path_or_url);
                        emit Basic_Widget::size_changed(Carrier->size());
                    }
                    else
                    {
                        image_label->setText(tr("无效的本地图片"));
                    }
                }
                else
                {
                    m_isRemote = true;
                    m_remoteUrl = path_or_url;
                    loadRemoteImage(path_or_url);
                }
            },
            nullptr
        );
        My_X11_Libs::X11_Raise();
        on_image_set_by_user();
    }
    else if (know_what == reset_image)
    {
        Set_Base_Icon();
        on_image_set_by_user();
    }
    else if (know_what == set_name)
    {
        m_text_dialog->Setup({"获取文字", "输入文字", staticMetaObject.className()}, {tr("获取文字"), tr("输入文字")}, this->process_name_label->text(),
                             [this]()
        {
            this->process_name_label->setText(m_text_dialog->getText());
            if (set_auto_resize->isChecked())
            {
                auto_set_font_size();
            }
        }, nullptr, true, this->process_name_label->font());
    }
    else if (know_what == set_font)
    {
        QFont font = process_name_label->font();
        Double_Font_Dialog::showDialog(nullptr, font, [this](QFont font)
        {
            process_name_label->setFont(font);
        }, nullptr);
    }
    else if (know_what == set_text_color)
    {
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(this->process_name_label->text_color);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle(tr("获取颜色"));
        if (colorDialog.exec() != QDialog::Accepted)
        {
            return;
        }
        this->process_name_label->text_color = colorDialog.currentColor();
    }
    else if (know_what == set_out_line_width)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取描边大小", "描边大小", staticMetaObject.className()}, {tr("获取数值"), tr("获取描边大小"), tr("描边大小")},
        {1, this->process_name_label->outlineWidth, 1, 2147483647}, [this](int out_line_width)
        {
            this->process_name_label->outlineWidth = out_line_width;
        }, nullptr);
    }
    else if (know_what == set_out_line_color)
    {
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(this->process_name_label->outlineColor);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle(tr("获取颜色"));
        if (colorDialog.exec() != QDialog::Accepted)
        {
            return;
        }
        this->process_name_label->outlineColor = colorDialog.currentColor();
    }
    else if (know_what == set_height_percent)
    {
        Single_Double_Dialog::showDialog(nullptr, {"获取数值", "设置图像高占比", "高占比:", staticMetaObject.className()},
        {tr("获取数值"), tr("设置图像高占比"), tr("高占比:")}, {0, height_percent, 0.1, 1024.0}, [this](double m_height_percent)
        {
            height_percent = m_height_percent;
            emit Basic_Widget::size_changed(this->Carrier->size());
        }, nullptr);
    }
    else if (know_what == set_process)
    {
        m_text_dialog->Setup({"设置运行进程", "设置运行进程:", staticMetaObject.className()}, {tr("设置运行进程"), tr("设置运行进程:")}, process_string,
                             [this]()
        {
            QString first_string = m_text_dialog->getText();
            if (first_string.isEmpty())
            {
                return;
            }
            QMessageBox::information(nullptr, tr("设置运行路径"), tr("设置运行路径"));
            QString filepath = QFileDialog::getExistingDirectory(nullptr, tr("获取运行路径"), running_path);
            My_X11_Libs::X11_Raise();
            if (filepath.isEmpty())
            {
                filepath = QDir::homePath();
            }
            QMessageBox::StandardButton final_ans = QMessageBox::question(nullptr, tr("确认进程"), tr("最终指令:") + first_string + tr("\n运行路径:") + filepath);
            if (final_ans == QMessageBox::Yes)
            {
                process_string = first_string;
                running_path = filepath;
            }
        }, nullptr);
    }
    else if (know_what == set_by_desktop)
    {
        QString final_process = QFileDialog::getOpenFileName(nullptr, tr("获取.desktop文件"), running_path);
        My_X11_Libs::X11_Raise();
        if (!final_process.isEmpty())
        {
            if (QFile::exists(final_process))
            {
                QSettings desktopSettings(final_process, QSettings::IniFormat);
                desktopSettings.setIniCodec("UTF-8");
                desktopSettings.beginGroup("Desktop Entry");
                QString exec = desktopSettings.value("Exec", "ls").toString();
                exec.replace("%f", "");
                exec.replace("%F", "");
                exec.replace("%u", "");
                exec.replace("%U", "");
                QRegularExpression placeholderRegex("%[a-zA-Z]");
                exec.replace(placeholderRegex, "");
                process_string = exec;
                QDir new_running_path = QDir(final_process);
                new_running_path.cdUp();
                running_path = new_running_path.path();
                QString name;
                if (desktopSettings.contains("Name[zh_CN]"))
                {
                    name = desktopSettings.value("Name[zh_CN]").toString();
                }
                else if (desktopSettings.contains("Name[zh]"))
                {
                    name = desktopSettings.value("Name[zh]").toString();
                }
                else if (desktopSettings.contains("Name"))
                {
                    name = desktopSettings.value("Name").toString();
                }
                else
                {
                    name = "";
                }
                process_name_label->setText(name);
                clearRemoteImage();
                theme_image = true;
                theme_name = desktopSettings.value("Icon", "application").toString();
                just_show_image->setIcon(QIcon::fromTheme(theme_name));
                just_show_image->setIconSize(QSize(128, 128));
                just_show_image->show();
                movie->setFileName("");
                movie_size = QSize(128, 128);
                emit Basic_Widget::size_changed(Carrier->size());
                desktopSettings.endGroup();
            }
        }
        on_image_set_by_user();
    }
    else if (know_what == set_background_color)
    {
        Three_Color_Dialog::showDialog(nullptr, {"设置颜色", "设置按钮颜色", "基础颜色", "按下颜色", "悬停(hover)颜色", staticMetaObject.className()},
        {tr("设置颜色"), tr("设置按钮颜色"), tr("基础颜色"), tr("按下颜色"), tr("悬停(hover)颜色")}, basic_color, press_color, hover_color,
                                       [this](QColor m_basic_color, QColor m_press_color, QColor m_hover_color)
        {
            basic_color = m_basic_color;
            press_color = m_press_color;
            hover_color = m_hover_color;
            background_changed();
            if (select_tags)
            {
                QList<QColor> colors;
                colors << basic_color << press_color << hover_color;
                Select_Sender::instance()->Send_Sig(this, Signal::SetBackgroundColor, QVariant::fromValue(colors));
            }
        }, nullptr);
    }
    else if (know_what == set_auto_resize)
    {
        if (set_auto_resize->isChecked())
        {
            auto_set_font_size();
        }
    }
    else if (know_what == break_out)
    {
        // 统一走 take_in / take_out。批量行为通过选中集自然获得。
        // 若当前不在容器内且鼠标下没有可移入的容器, 退回原有的"载入按钮"流程,
        // 保证用户在 desktop 空白处右键仍能标记后续要移入的按钮。
        QPoint gp = QCursor::pos();
        if (in_carrier)
        {
            QList<Basic_Widget *> selected = Select_Sender::instance()->Get_Selected_List();
            QList<Basic_Widget *> targets;
            if (selected.contains(this))
            {
                targets = selected;
            }
            else
            {
                targets.append(this);
            }
            for (Basic_Widget *w : targets)
            {
                if (w == nullptr)
                {
                    continue;
                }
                if (!w->in_carrier)
                {
                    continue;
                }
                Container *cur = Carrier_Registry::instance()->Get(w->current_carrier);
                if (cur != nullptr)
                {
                    cur->take_out(w);
                }
            }
        }
        else
        {
            Container *target = find_target_carrier(this, gp);
            bool target_ok = (target != nullptr) && (target->container_id() >= 0);
            if (target_ok)
            {
                QList<Basic_Widget *> selected = Select_Sender::instance()->Get_Selected_List();
                QList<Basic_Widget *> targets;
                if (selected.contains(this))
                {
                    targets = selected;
                }
                else
                {
                    targets.append(this);
                }
                int target_id = target->container_id();
                for (Basic_Widget *w : targets)
                {
                    if (w == nullptr)
                    {
                        continue;
                    }
                    if (w->current_carrier == target_id)
                    {
                        continue;
                    }
                    target->take_in(w, gp);
                }
            }
            else
            {
                emit set_to_Carrier_Sig();
            }
        }
    }
    else if (know_what == clean_break_out)
    {
        emit clean_Moving_List();
    }
    else
    {
        basic_action_func(know_what);
    }
}
Process_Widget::~Process_Widget()
{
    disconnect(this, nullptr, this, nullptr);
    if (m_text_dialog)
    {
        m_text_dialog->deleteLater();
        m_text_dialog = nullptr;
    }
    if (!is_file_widget)
    {
        if (process_widget_list)
        {
            process_widget_list->removeOne(this);
        }
    }
    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }
}
void Process_Widget::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    context_solution(know_what);
}
void Process_Widget::auto_set_font_size()
{
    if (process_name_label->text().isEmpty())
    {
        return;
    }
    QFont font = process_name_label->font();
    const QRect label_rect = process_name_label->contentsRect();
    int font_size = 1;
    int step = 5;
    while (step > 0 && font_size < 250)
    {
        font.setPointSize(font_size);
        QFontMetrics fm(font);
        QRect text_rect = fm.boundingRect(label_rect, static_cast<int>(process_name_label->alignment() | Qt::TextWordWrap), process_name_label->text());
        if (text_rect.height() <= label_rect.height() && text_rect.width() <= label_rect.width())
        {
            font_size += step;
        }
        else
        {
            font_size -= step;
            step /= 2;
        }
    }
    font.setPointSize(std::max(1, font_size - 1));
    process_name_label->setFont(font);
}
void Process_Widget::save(QSettings *settings)
{
    if (in_carrier)
    {
        carrier_index = current_carrier;
        if (carrier_index != 0) settings->setValue("carrier_index", carrier_index);
    }

    Basic_Widget::save(settings);

    if (process_string != QStringLiteral("")) settings->setValue("process_string", process_string);
    if (running_path != QStringLiteral("")) settings->setValue("running_path", running_path);
    if (theme_image != false) settings->setValue("theme_image", theme_image);
    if (theme_image)
    {
        if (theme_name != QStringLiteral("")) settings->setValue("image_path", theme_name);
    }
    else
    {
        if (movie->fileName() != QStringLiteral("")) settings->setValue("image_path", movie->fileName());
    }
    if (process_name_label->text() != QStringLiteral("")) settings->setValue("label_name", process_name_label->text());
    settings->setValue("label_font", process_name_label->font());
    if (set_auto_resize->isChecked() != false) settings->setValue("label_auto_resize", set_auto_resize->isChecked());
    if (single_press_mode_action->isChecked() != true) settings->setValue("single_press_mode", single_press_mode_action->isChecked());
    if (process_name_label->text_color.rgba() != QColor(255, 255, 255, 255).rgba()) settings->setValue("label_text_color", process_name_label->text_color.rgba());
    if (process_name_label->outlineColor.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue("label_out_line_color", process_name_label->outlineColor.rgba());
    if (process_name_label->outlineWidth != 2) settings->setValue("label_out_line_width", process_name_label->outlineWidth);
    if (press_color.rgba() != QColor(255, 255, 255, 75).rgba()) settings->setValue("press_color", press_color.rgba());
    if (basic_color.rgba() != QColor(255, 255, 255, 50).rgba()) settings->setValue("basic_color", basic_color.rgba());
    if (hover_color.rgba() != QColor(255, 255, 255, 75).rgba()) settings->setValue("hover_color", hover_color.rgba());
    if (!qFuzzyCompare(height_percent, 0.75)) settings->setValue("height_percent", height_percent);
    if (m_isRemote != false) settings->setValue("is_remote", m_isRemote);
    if (m_remoteUrl != QStringLiteral("")) settings->setValue("remote_url", m_remoteUrl);
    m_text_dialog->p_save_no_text(settings, "Process_Widget_");
}
void Process_Widget::load(QSettings *settings)
{
    process_string = settings->value("process_string", "").toString();
    running_path = settings->value("running_path", "").toString();
    theme_image = settings->value("theme_image", false).toBool();
    QString filename = settings->value("image_path", "").toString();
    m_isRemote = settings->value("is_remote", false).toBool();
    m_remoteUrl = settings->value("remote_url", "").toString();
    carrier_index = settings->value("carrier_index", 0).toInt();
    movie->stop();
    movie->setFileName("");
    movie->setDevice(nullptr);
    image_label->setMovie(nullptr);
    image_label->setText("");
    just_show_image->hide();
    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }
    m_remoteImageData.clear();
    m_remoteImageReady = false;
    if (theme_image)
    {
        theme_name = filename;
        just_show_image->setIcon(QIcon::fromTheme(theme_name));
        just_show_image->setIconSize(QSize(128, 128));
        just_show_image->show();
        movie->setFileName("");
        movie_size = QSize(128, 128);
    }
    else if (m_isRemote && !m_remoteUrl.isEmpty())
    {
        loadRemoteImage(m_remoteUrl);
    }
    else if (!filename.isEmpty())
    {
        movie_size = get_Image_Size(filename);
        if (movie_size.isValid())
        {
            movie->setFileName(filename);
        }
    }
    process_name_label->setText(settings->value("label_name", "").toString());
    process_name_label->setFont(settings->value("label_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>());
    bool auto_resize = settings->value("label_auto_resize", false).toBool();
    set_auto_resize->setChecked(auto_resize);
    bool single_press_mode = settings->value("single_press_mode", true).toBool();
    single_press_mode_action->setChecked(single_press_mode);
    process_name_label->text_color = QColor::fromRgba(settings->value("label_text_color", QColor(255, 255, 255, 255).rgba()).toUInt());
    process_name_label->outlineColor = QColor::fromRgba(settings->value("label_out_line_color", QColor(0, 0, 0, 255).rgba()).toUInt());
    process_name_label->outlineWidth = settings->value("label_out_line_width", 2).toInt();
    press_color = QColor::fromRgba(settings->value("press_color", QColor(255, 255, 255, 75).rgba()).toUInt());
    basic_color = QColor::fromRgba(settings->value("basic_color", QColor(255, 255, 255, 50).rgba()).toUInt());
    hover_color = QColor::fromRgba(settings->value("hover_color",QColor(255, 255, 255, 75).rgba()).toUInt());
    height_percent = settings->value("height_percent", 0.75).toDouble();
    if (auto_resize)
    {
        auto_set_font_size();
    }
    background_changed();
    m_text_dialog->p_load_no_text(settings, "Process_Widget_");
    Basic_Widget::load(settings);

    if (in_carrier)
    {
        current_carrier = carrier_index;//Deepseek在干什么!(这里当时应该是是deepseek写的)
    }
}
void Process_Widget::loadRemoteImage(const QString &url)
{
    if (url.isEmpty())
    {
        return;
    }
    ++m_networkRequestId;
    int requestId = m_networkRequestId;
    QPointer<Process_Widget> guard(this);
    QNetwork_Loader::instance()->get(
        QUrl(url),
        [guard, requestId, this](const QByteArray &data, const QString &errorString)
        {
            if (!guard)
            {
                return;
            }
            if (requestId != m_networkRequestId)
            {
                return;
            }
            if (!errorString.isEmpty())
            {
                clearRemoteImage();
                image_label->setText(tr("远程加载失败: %1").arg(errorString));
                image_label->update();
                return;
            }
            if (data.isEmpty())
            {
                clearRemoteImage();
                image_label->setText(tr("远程加载数据为空"));
                image_label->update();
                return;
            }
            movie->stop();
            movie->setFileName("");
            movie->setDevice(nullptr);
            m_remoteImageData = data;
            m_remoteImageReady = true;
            if (m_remoteImageBuffer)
            {
                m_remoteImageBuffer->deleteLater();
                m_remoteImageBuffer = nullptr;
            }
            m_remoteImageBuffer = new QBuffer(&m_remoteImageData, this);
            if (!m_remoteImageBuffer->open(QIODevice::ReadOnly))
            {
                clearRemoteImage();
                image_label->setText(tr("无法打开数据缓冲"));
                image_label->update();
                return;
            }
            movie->setDevice(m_remoteImageBuffer);
            applyRemoteImage();
        }
    );
}
void Process_Widget::applyRemoteImage()
{
    if (!m_remoteImageReady && m_remoteImageData.isEmpty())
    {
        return;
    }
    QImage tmpImage;
    if (!tmpImage.loadFromData(m_remoteImageData))
    {
        clearRemoteImage();
        image_label->setText(tr("无效的图像数据"));
        image_label->update();
        return;
    }
    movie_size = tmpImage.size();
    theme_image = false;
    image_label->setText("");
    emit Basic_Widget::size_changed(Carrier->size());
}
