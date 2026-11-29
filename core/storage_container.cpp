#include "storage_container.h"
#include "self_carrier.h"
#include "core/select/select_carrier_registry.h"
#include "core/carrier_geometry/carrier_geometry_host.h"

#include "core/dialog/three_color_widget_appearance_dialog.h"
#include "core/dialog/local_or_remote_image_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "core/tools/trans/trans_action.h"
#include "core/tools/my_x11_libs.h"
#include "core/libraryload/qnetwork_loader.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QColorDialog>
#include <QPointer>
#include <QFontDatabase>
#include <QInputDialog>
#include <QImageReader>

Storage_Container::Storage_Container(QWidget *parent)
    : Basic_Widget(parent)
{
    self_carrier_id = Carrier_Registry::instance()->Register(this);
    setMouseTracking(true);
    get_self()->setMouseTracking(true);

    m_double_click_timer = new QTimer(this);
    m_double_click_timer->setInterval(500);
    m_double_click_timer->setSingleShot(true);

    background_color = QColor(0, 0, 0, 0);
    Update_Background();

    init_ui();

    resize(75, 75);
    show();
}

void Storage_Container::init_ui()
{
    menu = new QMenu(this);
    single_press_mode_action = new Trans_Action(tr("单击模式"), "单击模式", this->metaObject()->className(), this);
    single_press_mode_action->setCheckable(true);
    single_press_mode_action->setChecked(true);
    menu->addAction(single_press_mode_action);
    set_image_action = new Trans_Action(tr("设置图像"), "设置图像", this->metaObject()->className(), this);
    reset_image_action = new Trans_Action(tr("还原图像"), "还原图像", this->metaObject()->className(), this);
    set_name_action = new Trans_Action(tr("设置名称"), "设置名称", this->metaObject()->className(), this);
    set_font_action = new Trans_Action(tr("设置字体"), "设置字体", this->metaObject()->className(), this);
    set_auto_resize_action = new Trans_Action(tr("自动缩放字体"), "自动缩放字体", this->metaObject()->className(), this);
    set_auto_resize_action->setCheckable(true);
    set_auto_resize_action->setChecked(false);
    set_text_color_action = new Trans_Action(tr("设置文本颜色"), "设置文本颜色", this->metaObject()->className(), this);
    set_out_line_width_action = new Trans_Action(tr("设置描边大小"), "设置描边大小", this->metaObject()->className(), this);
    set_out_line_color_action = new Trans_Action(tr("设置描边颜色"), "设置描边颜色", this->metaObject()->className(), this);
    menu->addSeparator();
    menu->addAction(set_image_action);
    menu->addAction(reset_image_action);
    menu->addAction(set_name_action);
    menu->addAction(set_font_action);
    menu->addAction(set_auto_resize_action);
    menu->addAction(set_text_color_action);
    menu->addAction(set_out_line_width_action);
    menu->addAction(set_out_line_color_action);
    menu->addSeparator();
    Basic_Widget::basic_context(menu);

    Carrier = new QWidget(this->get_self());
    Carrier->setMouseTracking(true);
    Carrier->setStyleSheet("background:rgba(0,0,0,0);");
    Carrier->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    Carrier->show();

    image_label = new QLabel(Carrier);
    image_label->setStyleSheet("background:rgba(0,0,0,0)");
    image_label->setAlignment(Qt::AlignCenter);
    image_label->setMouseTracking(true);
    image_label->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    just_show_image = new QPushButton(image_label);
    just_show_image->setStyleSheet("background:rgba(0,0,0,0);border-radius: 10px 10px;");
    just_show_image->setFocusPolicy(Qt::NoFocus);
    just_show_image->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    just_show_image->setMouseTracking(true);

    process_name_label = new Out_line_Label(Carrier);
    process_name_label->setAlignment(Qt::AlignCenter);
    process_name_label->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    process_name_label->setStyleSheet("background:rgba(0,0,0,0)");
    process_name_label->text_color = QColor(0, 0, 0, 255);
    process_name_label->outlineWidth = 2;
    process_name_label->outlineColor = QColor(255, 255, 255, 255);
    process_name_label->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    process_name_label->setText(tr("收纳容器"));

    movie = new QMovie;
    movie->setFileName(":/base/folder.svg");
    movie_size = get_Image_Size(movie->fileName());
    image_label->setMovie(movie);
    movie->start();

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
        if (set_auto_resize_action->isChecked())
        {
            auto_set_font_size();
        }
    });
    
    emit size_changed(this->get_self()->size());
}

Storage_Container::~Storage_Container()
{
    // 先把自己从 storage_container_list 移除, 防止后续操作中途失败
    // (比如内层 Self_Carrier 因 double-free 崩溃) 时 list 里残留悬空指针.
    if (my_storage_container_list)
    {
        my_storage_container_list->removeOne(this);
    }
    Carrier_Registry::instance()->Unregister(self_carrier_id);
    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }
    if (m_inner_carrier != nullptr)
    {
        // 关闭语义区分:
        //   - Storage_Container 的普通关闭(close_button)只是 hide(),
        //     由 Self_Carrier::before_delete() 的 auto_close == false 分支
        //     处理, 内部 attachment 跟随隐藏, 不走这里.
        //   - 本析构函数是真正销毁, 内层 Self_Carrier 会被 delete, 其内部
        //     attachment(如 Preview_File_Widget)必须弹到外层载体, 否则
        //     会被连带销毁.
        //
        // fallback_parent 用 this->parentWidget():
        //   - 主动关闭 Storage_Container 时, parent 是 Desktop_Main 页, 有效;
        //   - Storage_Container 本身被连带销毁(例如从某载体页删页)时,
        //     parent 也是即将销毁的页, attachment 弹到该页后跟着一起被删,
        //     不会崩, 等同于"跟随销毁".
        m_inner_carrier->detach_attachments(this->parentWidget());
        m_inner_carrier->hide();
        // QPointer 不支持 delete, 必须先取出原始指针. 若对象已被 Qt 的
        // parent-child 机制销毁, QPointer 已自动为 null, 上面的判空会
        // 拦截, 不会走到这里.
        Self_Carrier *inner = m_inner_carrier.data();
        m_inner_carrier = nullptr;
        delete inner;
    }
    if (movie)
    {
        movie->stop();
        delete movie;
        movie = nullptr;
    }
}

void Storage_Container::set_configure_carrier_func(Configure_Carrier_Func func)
{
    m_configure = func;
}

void Storage_Container::create_inner_carrier()
{
    if (m_inner_carrier != nullptr)
    {
        return;
    }
    if (!m_configure)
    {
        return;
    }
    QWidget *host = this->parentWidget();
    if (host == nullptr)
    {
        return;
    }
    Self_Carrier *carrier = new Self_Carrier(host);
    carrier->set_auto_close(false);
    carrier->hide();
    m_inner_carrier = carrier;
    m_configure(this, carrier);
    if (m_inner_carrier->width() <= 0 || m_inner_carrier->height() <= 0)
    {
        m_inner_carrier->resize(500, 400);
    }
    // 仅作为新建时的初始位置参考，load时会由配置覆盖
    QPoint global_pos = this->mapToGlobal(QPoint(this->width() + 10, 0));
    m_inner_carrier->move(host->mapFromGlobal(global_pos));
    emit inner_carrier_created(carrier);
}

Self_Carrier *Storage_Container::inner_carrier() const
{
    return m_inner_carrier.data();
}

bool Storage_Container::is_open() const
{
    return m_inner_carrier != nullptr && m_inner_carrier->show_in_storage;
}

void Storage_Container::set_open(bool open)
{
    if (m_inner_carrier == nullptr)
    {
        return;
    }
    if (open)
    {
        m_inner_carrier->Update_Carrier_Page();
        m_inner_carrier->show_in_storage = true;
        m_inner_carrier->show();
        m_inner_carrier->raise();
    }
    else
    {
        m_inner_carrier->show_in_storage = false;
        m_inner_carrier->hide();
    }
}

void Storage_Container::toggle_open()
{
    set_open(!is_open());
}

void Storage_Container::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_press_global_pos = event->globalPos();
        m_pressed = true;
        apply_style();
        if (!single_press_mode_action->isChecked())
        {
            if (!m_double_click_timer->isActive())
            {
                m_double_click_timer->start();
            }
            else
            {
                m_double_click_timer->stop();
                toggle_open();
            }
        }
    }
    Basic_Widget::mousePressEvent(event);
}

void Storage_Container::mouseReleaseEvent(QMouseEvent *event)
{
    m_pressed = false;
    apply_style();
    if (event->button() == Qt::LeftButton)
    {
        int dist = (event->globalPos() - m_press_global_pos).manhattanLength();
        if (dist < QApplication::startDragDistance())
        {
            if (single_press_mode_action->isChecked())
            {
                toggle_open();
            }
        }
    }
    Basic_Widget::mouseReleaseEvent(event);
}

void Storage_Container::enterEvent(QEvent *event)
{
    m_hover = true;
    apply_style();
    Basic_Widget::enterEvent(event);
}

void Storage_Container::leaveEvent(QEvent *event)
{
    m_hover = false;
    m_pressed = false;
    apply_style();
    Basic_Widget::leaveEvent(event);
}

void Storage_Container::hideEvent(QHideEvent *event)
{
    Basic_Widget::hideEvent(event);
}

void Storage_Container::showEvent(QShowEvent *event)
{
    Basic_Widget::showEvent(event);
}

void Storage_Container::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    context_solution(know_what);
}

void Storage_Container::context_solution(QAction *know_what)
{
    if (know_what == set_image_action)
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
    }
    else if (know_what == reset_image_action)
    {
        clearRemoteImage();
        movie_size = get_Image_Size(":/base/folder.svg");
        if (movie_size.isValid())
        {
            movie->setFileName(":/base/folder.svg");
            emit Basic_Widget::size_changed(Carrier->size());
        }
    }
    else if (know_what == set_name_action)
    {
        bool ok;
        QString text = QInputDialog::getText(this, tr("设置名称"), tr("输入名称:"), QLineEdit::Normal, process_name_label->text(), &ok);
        My_X11_Libs::X11_Raise();
        if (ok)
        {
            process_name_label->setText(text);
            if (set_auto_resize_action->isChecked())
            {
                auto_set_font_size();
            }
        }
    }
    else if (know_what == set_font_action)
    {
        QFont font = process_name_label->font();
        Double_Font_Dialog::showDialog(nullptr, font, [this](QFont font)
        {
            process_name_label->setFont(font);
        }, nullptr);
    }
    else if (know_what == set_auto_resize_action)
    {
        if (set_auto_resize_action->isChecked())
        {
            auto_set_font_size();
        }
    }
    else if (know_what == set_text_color_action)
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
        process_name_label->update();
    }
    else if (know_what == set_out_line_width_action)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取描边大小", "描边大小", staticMetaObject.className()}, {tr("获取数值"), tr("获取描边大小"), tr("描边大小")},
        {1, this->process_name_label->outlineWidth, 1, 2147483647}, [this](int out_line_width)
        {
            this->process_name_label->outlineWidth = out_line_width;
            process_name_label->update();
        }, nullptr);
    }
    else if (know_what == set_out_line_color_action)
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
        process_name_label->update();
    }
    else
    {
        basic_action_func(know_what);
    }
}

void Storage_Container::clearRemoteImage()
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

QSize Storage_Container::get_Image_Size(QString path)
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

void Storage_Container::loadRemoteImage(const QString &url)
{
    if (url.isEmpty())
    {
        return;
    }
    ++m_networkRequestId;
    int requestId = m_networkRequestId;
    QPointer<Storage_Container> guard(this);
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

void Storage_Container::applyRemoteImage()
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

void Storage_Container::auto_set_font_size()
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

void Storage_Container::apply_style()
{
    QColor color;
    if (m_pressed)
    {
        color = m_press_color;
    }
    else if (m_hover)
    {
        color = m_hover_color;
    }
    else
    {
        color = m_basic_color;
    }
    QWidget *bg = get_self();
    if (bg == nullptr)
    {
        return;
    }
    bg->setStyleSheet(QString("QWidget#background{border-radius: %1px; background: rgba(%2,%3,%4,%5);}")
                      .arg(background_radius)
                      .arg(color.red())
                      .arg(color.green())
                      .arg(color.blue())
                      .arg(color.alpha()));
}

void Storage_Container::background_changed()
{
    apply_style();
}

void Storage_Container::open_appearance_dialog()
{
    int radius = background_radius;
    QColor basic = m_basic_color;
    QColor press = m_press_color;
    QColor hover = m_hover_color;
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
            m_basic_color = bc;
            m_press_color = pc;
            m_hover_color = hc;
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
            apply_style();
        },
        nullptr);
}

bool Storage_Container::is_selected(Basic_Widget *widget) const
{
    return m_inner_carrier ? m_inner_carrier->is_selected(widget) : false;
}

void Storage_Container::add_selected(Basic_Widget *widget)
{
    if (m_inner_carrier)
    {
        m_inner_carrier->add_selected(widget);
    }
}

void Storage_Container::remove_selected(Basic_Widget *widget)
{
    if (m_inner_carrier)
    {
        m_inner_carrier->remove_selected(widget);
    }
}

void Storage_Container::clear_selected()
{
    if (m_inner_carrier)
    {
        m_inner_carrier->clear_selected();
    }
}

int Storage_Container::container_id() const
{
    return self_carrier_id;
}

QWidget *Storage_Container::container_widget() const
{
    return const_cast<Storage_Container *>(this);
}

bool Storage_Container::take_in(Basic_Widget *widget, QPoint global_pos)
{
    if (!m_inner_carrier)
    {
        return false;
    }
    // 防套娃
    if (widget == this || widget == m_inner_carrier)
    {
        return false;
    }
    Container *c = dynamic_cast<Container *>(widget);
    if (c && c->owns_widget(this))
    {
        return false;
    }
    if (!is_open())
    {
        set_open(true);
    }
    bool ok = m_inner_carrier->take_in(widget, global_pos);
    if (ok)
    {
        m_inner_carrier->raise();
    }
    return ok;
}

bool Storage_Container::take_out(Basic_Widget *widget)
{
    return m_inner_carrier ? m_inner_carrier->take_out(widget) : false;
}

int Storage_Container::page_count() const
{
    return m_inner_carrier ? m_inner_carrier->page_count() : 0;
}

int Storage_Container::current_page() const
{
    return m_inner_carrier ? m_inner_carrier->current_page() : 0;
}

bool Storage_Container::set_current_page(int page)
{
    return m_inner_carrier ? m_inner_carrier->set_current_page(page) : false;
}

QWidget *Storage_Container::page_widget(int page) const
{
    return m_inner_carrier ? m_inner_carrier->page_widget(page) : nullptr;
}

QList<Basic_Widget *> Storage_Container::direct_basic_widgets(int page) const
{
    return m_inner_carrier ? m_inner_carrier->direct_basic_widgets(page) : QList<Basic_Widget *>();
}

int Storage_Container::widget_page(Basic_Widget *widget) const
{
    return m_inner_carrier ? m_inner_carrier->widget_page(widget) : -1;
}

bool Storage_Container::owns_widget(Basic_Widget *widget) const
{
    return m_inner_carrier ? m_inner_carrier->owns_widget(widget) : false;
}

Carrier_Geometry_Host *Storage_Container::container_geometry_host() const
{
    return m_inner_carrier ? m_inner_carrier->container_geometry_host() : nullptr;
}

void Storage_Container::rebind_widget_context(Basic_Widget *widget)
{
    if (m_inner_carrier)
    {
        m_inner_carrier->rebind_widget_context(widget);
    }
}

void Storage_Container::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    if (single_press_mode_action->isChecked() != true)
    {
        settings->setValue("storage_single_press", single_press_mode_action->isChecked());
    }
    if (m_basic_color.rgba() != QColor(255, 255, 255, 50).rgba())
    {
        settings->setValue("storage_basic_color", m_basic_color.rgba());
    }
    if (m_press_color.rgba() != QColor(255, 255, 255, 75).rgba())
    {
        settings->setValue("storage_press_color", m_press_color.rgba());
    }
    if (m_hover_color.rgba() != QColor(255, 255, 255, 75).rgba())
    {
        settings->setValue("storage_hover_color", m_hover_color.rgba());
    }
    
    if (theme_image) settings->setValue("theme_image", theme_image);
    if (theme_image) settings->setValue("image_path", theme_name);
    else if (movie->fileName() != QStringLiteral("")) settings->setValue("image_path", movie->fileName());
    if (process_name_label->text() != QStringLiteral("")) settings->setValue("label_name", process_name_label->text());
    settings->setValue("label_font", process_name_label->font());
    if (set_auto_resize_action->isChecked() != false) settings->setValue("label_auto_resize", set_auto_resize_action->isChecked());
    if (process_name_label->text_color.rgba() != QColor(255, 255, 255, 255).rgba()) settings->setValue("label_text_color", process_name_label->text_color.rgba());
    if (process_name_label->outlineColor.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue("label_out_line_color", process_name_label->outlineColor.rgba());
    if (process_name_label->outlineWidth != 2) settings->setValue("label_out_line_width", process_name_label->outlineWidth);
    if (!qFuzzyCompare(height_percent, 0.75)) settings->setValue("height_percent", height_percent);
    if (m_isRemote != false) settings->setValue("is_remote", m_isRemote);
    if (m_remoteUrl != QStringLiteral("")) settings->setValue("remote_url", m_remoteUrl);

    if (m_inner_carrier != nullptr)
    {
        settings->beginGroup("inner_carrier");
        m_inner_carrier->save(settings);
        settings->endGroup();
    }
}

void Storage_Container::load(QSettings *settings)
{
    // 顺序对齐 Process_Widget::load：先加载自身所有属性、重置 movie、设置文件名，
    // 最后才调用 Basic_Widget::load(settings)，由其内部 resize 触发 size_changed，
    // 由 size_changed 回调统一设置 scaledSize 并启动 movie，保证图标正确显示。
    single_press_mode_action->setChecked(settings->value("storage_single_press", true).toBool());
    m_basic_color = QColor::fromRgba(settings->value("storage_basic_color", QColor(255, 255, 255, 50).rgba()).toUInt());
    m_press_color = QColor::fromRgba(settings->value("storage_press_color", QColor(255, 255, 255, 75).rgba()).toUInt());
    m_hover_color = QColor::fromRgba(settings->value("storage_hover_color", QColor(255, 255, 255, 75).rgba()).toUInt());
    apply_style();

    theme_image = settings->value("theme_image", false).toBool();
    QString filename = settings->value("image_path", "").toString();
    m_isRemote = settings->value("is_remote", false).toBool();
    m_remoteUrl = settings->value("remote_url", "").toString();
    // 重置 movie 状态（与 Process_Widget::load 一致）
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
        // 不再硬编码 128x128，movie_size 设为一个合法初值即可；
        // 最终图标尺寸由 size_changed 根据容器尺寸自适应（与 Process_Widget 一致）。
        movie->setFileName("");
        movie_size = QSize(128, 128);
        // 注意：不在这里 just_show_image->show()，统一交给 size_changed 回调处理
        // （size_changed 里会根据 theme_image 分支决定 show/hide just_show_image 并 setIconSize）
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
    else
    {
        movie_size = get_Image_Size(":/base/folder.svg");
        if (movie_size.isValid())
        {
            movie->setFileName(":/base/folder.svg");
        }
    }
    process_name_label->setText(settings->value("label_name", tr("收纳容器")).toString());
    process_name_label->setFont(settings->value("label_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>());
    bool auto_resize = settings->value("label_auto_resize", false).toBool();
    set_auto_resize_action->setChecked(auto_resize);
    process_name_label->text_color = QColor::fromRgba(settings->value("label_text_color", QColor(255, 255, 255, 255).rgba()).toUInt());
    process_name_label->outlineColor = QColor::fromRgba(settings->value("label_out_line_color", QColor(0, 0, 0, 255).rgba()).toUInt());
    process_name_label->outlineWidth = settings->value("label_out_line_width", 2).toInt();
    height_percent = settings->value("height_percent", 0.75).toDouble();
    if (auto_resize)
    {
        auto_set_font_size();
    }

    // inner_carrier 作为独立 Self_Carrier 先 load 自身属性；parent/carrier 归属
    // 由 Desktop_Main::load 阶段统一 restore_carrier 处理，不在这里覆盖其状态。
    if (m_inner_carrier != nullptr)
    {
        settings->beginGroup("inner_carrier");
        m_inner_carrier->load(settings);
        settings->endGroup();
    }

    // 最后调父类 load：内部的 resize 会触发 size_changed，此时 movie 状态/文件名/
    // movie_size/theme_image 都已就位，size_changed 回调能正确 setScaledSize + start movie。
    Basic_Widget::load(settings);
}
