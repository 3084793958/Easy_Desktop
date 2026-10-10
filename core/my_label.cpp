#include "my_label.h"
#include <QFontDatabase>
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QDir>
#include <QColorDialog>
#include <QInputDialog>
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include "core/dialog/four_text_dialog.h"
#include "core/tools/my_x11_libs.h"
#include "core/libraryload/qdbus_loader.h"
#include "core/libraryload/qnetwork_loader.h"

QSize My_Label::get_Image_Size(QString path)
{
    if (path.isEmpty())
    {
        return QSize(0, 0);
    }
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
My_Label::My_Label(QWidget *parent)
    : Basic_Widget(parent)
{
    m_isRemote = false;
    m_remoteImageReady = false;
    m_remoteImageBuffer = nullptr;
    m_networkRequestId = 0;

    this->main_label->setMovie(movie);
    this->main_label->setText(">(O^<)<~GET!");
    menu->addAction(set_image);
    menu->addAction(set_remote_image);
    menu->addAction(set_text);
    menu->addAction(set_font);
    menu->addAction(set_text_color);
    set_out_line_menu->addAction(set_out_line_width);
    set_out_line_menu->addAction(set_out_line_color);
    menu->addMenu(set_out_line_menu);
    menu->addAction(clear_label);
    set_dbus_service->addAction(dbus_setup_action);
    dbus_setup_action->setCheckable(true);
    dbus_setup_action->setChecked(false);
    set_dbus_service->addAction(set_dbus_info);
    menu->addMenu(set_dbus_service);
    Basic_Widget::basic_context(menu);
    main_label->setMouseTracking(true);
    main_label->setAlignment(Qt::AlignCenter);
    main_label->outlineWidth = 5;
    main_label->outlineColor = Qt::GlobalColor::black;
    main_label->text_color = Qt::GlobalColor::white;
    main_label->setStyleSheet("background:rgba(0,0,0,0)");
    main_label->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        this->main_label->resize(size);
        auto_set_font_size();
        if (image_size.isValid())
        {
            updateScale();
        }
    });

    resize(200, 100);
    show();
}
My_Label::~My_Label()
{
    for (const QString &key : m_dbus_connection_keys)
    {
        QStringList parts = key.split('|');
        if (parts.size() == 4)
        {
            QDbus_Loader::instance()->disconnectSignal(parts[0], parts[1], parts[2], parts[3]);
        }
    }

    if (m_text_dialog)
    {
        m_text_dialog->deleteLater();
        m_text_dialog = nullptr;
    }

    if (my_label_list)
    {
        my_label_list->removeOne(this);
    }

    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }
}
void My_Label::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));

    if (know_what == set_image)
    {
        QString filename = QFileDialog::getOpenFileName(nullptr, tr("获取图像"), QDir::homePath(),
                                                        tr("图像文件") + "(*.png *.jpg *.jpeg *.svg *.gif *.bmp);;" + tr("所有文件") + "(*.*)");
        My_X11_Libs::X11_Raise();
        if (filename.isEmpty())
        {
            return;
        }

        movie->stop();
        movie->setFileName("");
        movie->setDevice(nullptr);
        m_isRemote = false;
        m_remoteUrl.clear();
        m_remoteImageData.clear();
        m_remoteImageReady = false;
        if (m_remoteImageBuffer)
        {
            m_remoteImageBuffer->deleteLater();
            m_remoteImageBuffer = nullptr;
        }

        image_size = get_Image_Size(filename);
        if (image_size.isValid())
        {
            movie->setFileName(filename);
            this->main_label->setText("");
            updateScale();
        }
    }
    else if (know_what == set_remote_image)
    {
        bool ok;
        QString url = QInputDialog::getText(nullptr, tr("获取远程图像"),
                                            tr("请输入图片URL:"), QLineEdit::Normal,
                                            m_remoteUrl, &ok);
        My_X11_Libs::X11_Raise();
        if (!ok || url.isEmpty())
        {
            return;
        }

        movie->stop();
        movie->setFileName("");
        movie->setDevice(nullptr);
        main_label->setMovie(nullptr);
        main_label->setText("");
        image_size = QSize();

        m_isRemote = true;
        m_remoteUrl = url;
        loadRemoteImage(url);
    }
    else if (know_what == set_text)
    {
        m_text_dialog->Setup(
            {"获取文字", "输入文字", staticMetaObject.className()},
            {tr("获取文字"), tr("输入文字")},
            this->main_label->text(),
            [this]()
            {
                movie->stop();
                movie->setFileName("");
                movie->setDevice(nullptr);
                m_isRemote = false;
                m_remoteUrl.clear();
                m_remoteImageData.clear();
                m_remoteImageReady = false;
                if (m_remoteImageBuffer)
                {
                    m_remoteImageBuffer->deleteLater();
                    m_remoteImageBuffer = nullptr;
                }
                image_size = QSize(-1, -1);
                this->main_label->setMovie(nullptr);
                this->main_label->setText(m_text_dialog->getText());
                auto_set_font_size();
                main_label->update();
            },
            nullptr,
            true,
            this->main_label->font()
        );
    }
    else if (know_what == set_font)
    {
        QFont font = main_label->font();
        Double_Font_Dialog::showDialog(
            nullptr,
            font,
            [this](QFont font)
            {
                main_label->setFont(font);
                auto_set_font_size();
                main_label->update();
            },
            nullptr
        );
    }
    else if (know_what == set_text_color)
    {
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(this->main_label->text_color);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle(tr("获取颜色"));
        if (colorDialog.exec() != QDialog::Accepted)
        {
            return;
        }
        this->main_label->text_color = colorDialog.currentColor();
        main_label->update();
    }
    else if (know_what == set_out_line_color)
    {
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(this->main_label->outlineColor);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle("获取颜色");
        if (colorDialog.exec() != QDialog::Accepted)
        {
            return;
        }
        this->main_label->outlineColor = colorDialog.currentColor();
        main_label->update();
    }
    else if (know_what == set_out_line_width)
    {
        Single_Int_Dialog::showDialog(
            nullptr,
            {"获取数值", "描边大小", staticMetaObject.className()},
            {tr("获取数值"), tr("描边大小")},
            {1, this->main_label->outlineWidth, 1, 2147483647},
            [this](int out_line_width)
            {
                this->main_label->outlineWidth = out_line_width;
                auto_set_font_size();
                main_label->update();
            },
            nullptr
        );
    }
    else if (know_what == clear_label)
    {
        movie->stop();
        movie->setFileName("");
        movie->setDevice(nullptr);
        m_isRemote = false;
        m_remoteUrl.clear();
        m_remoteImageData.clear();
        m_remoteImageReady = false;
        if (m_remoteImageBuffer)
        {
            m_remoteImageBuffer->deleteLater();
            m_remoteImageBuffer = nullptr;
        }
        image_size = QSize(-1, -1);
        this->main_label->setMovie(nullptr);
        this->main_label->setText("");
        main_label->update();
    }
    else if (know_what == dbus_setup_action)
    {
        dbus_setup = dbus_setup_action->isChecked();
    }
    else if (know_what == set_dbus_info)
    {
        Four_Text_Dialog::showDialog(
            nullptr,
            {
                "获取dbus", "获取dbus",
                "service(dbus服务名):", "path(dbus路径):",
                "interface(dbus接口):", "name(dbus信号名):",
                staticMetaObject.className()
            },
            {
                tr("获取dbus"), tr("获取dbus"),
                tr("service(dbus服务名):"), tr("path(dbus路径):"),
                tr("interface(dbus接口):"), tr("name(dbus信号名):")
            },
            dbus_service,
            dbus_path,
            dbus_interface,
            dbus_name,
            [this](QString m_dbus_service, QString m_dbus_path, QString m_dbus_interface, QString m_dbus_name)
            {
                dbus_service = m_dbus_service;
                dbus_path = m_dbus_path;
                dbus_interface = m_dbus_interface;
                dbus_name = m_dbus_name;

                for (const QString &key : m_dbus_connection_keys)
                {
                    QStringList parts = key.split('|');
                    if (parts.size() == 4)
                    {
                        QDbus_Loader::instance()->disconnectSignal(parts[0], parts[1], parts[2], parts[3]);
                    }
                }
                m_dbus_connection_keys.clear();

                QString key = dbus_service + "|" + dbus_path + "|" + dbus_interface + "|" + dbus_name;
                bool ok = QDbus_Loader::instance()->connectSignal(
                            dbus_service,
                            dbus_path,
                            dbus_interface,
                            dbus_name,
                            [this](const QVariantList &args)
                            {
                                if (!dbus_setup || args.isEmpty())
                                {
                                    return;
                                }
                                QString text = args.first().toString();
                                main_label->setText(text);
                                auto_set_font_size();
                                main_label->update();
                            }
                        );
                if (ok)
                {
                    m_dbus_connection_keys.append(key);
                }
            },
            nullptr
        );
    }
    else
    {
        Basic_Widget::basic_action_func(know_what);
    }
}
void My_Label::auto_set_font_size()
{
    if (main_label->text().isEmpty())
    {
        return;
    }
    QFont font = main_label->font();
    const QRect label_rect = main_label->contentsRect();
    int font_size = 1;
    int step = 5;
    while (step > 0 && font_size < 250)
    {
        font.setPointSize(font_size);
        QFontMetrics fm(font);
        QRect text_rect = fm.boundingRect(label_rect, static_cast<int>(main_label->alignment() | Qt::TextWordWrap), main_label->text());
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
    main_label->setFont(font);
}
void My_Label::loadRemoteImage(const QString &url)
{
    if (url.isEmpty())
    {
        return;
    }

    ++m_networkRequestId;
    int requestId = m_networkRequestId;
    QPointer<My_Label> guard(this);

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
                main_label->setText(tr("远程加载失败: %1").arg(errorString));
                auto_set_font_size();
                main_label->update();
                return;
            }
            if (data.isEmpty())
            {
                main_label->setText(tr("远程加载数据为空"));
                auto_set_font_size();
                main_label->update();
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
                main_label->setText(tr("无法打开数据缓冲"));
                auto_set_font_size();
                main_label->update();
                return;
            }

            movie->setDevice(m_remoteImageBuffer);
            applyRemoteImage();
        }
    );
}
void My_Label::applyRemoteImage()
{
    if (!m_remoteImageReady && m_remoteImageData.isEmpty())
    {
        return;
    }

    QImage tmpImage;
    if (!tmpImage.loadFromData(m_remoteImageData))
    {
        main_label->setText(tr("无效的图像数据"));
        auto_set_font_size();
        main_label->update();
        return;
    }
    image_size = tmpImage.size();

    this->main_label->setText("");
    updateScale();
}
void My_Label::updateScale()
{
    if (!image_size.isValid() || image_size.width() <= 0 || image_size.height() <= 0)
    {
        return;
    }
    QSize label_size = main_label->size();
    if (label_size.width() <= 0 || label_size.height() <= 0)
    {
        return;
    }

    float k_width = float(label_size.width()) / image_size.width();
    float k_height = float(label_size.height()) / image_size.height();

    QSize scaled_size;
    if (k_width > k_height)
    {
        int scaled_width = int(image_size.width() * k_height);
        scaled_size = QSize(scaled_width, label_size.height());
    }
    else
    {
        int scaled_height = int(image_size.height() * k_width);
        scaled_size = QSize(label_size.width(), scaled_height);
    }

    movie->setScaledSize(scaled_size);
    main_label->setMovie(movie);

    if (movie->state() != QMovie::NotRunning)
    {
        movie->stop();
        movie->start();
    }
    else
    {
        movie->start();
    }

    main_label->update();
}
void My_Label::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    if (movie->fileName() != QStringLiteral("")) settings->setValue("image_path", movie->fileName());
    if (main_label->text() != QStringLiteral("")) settings->setValue("label_text", main_label->text());
    if (main_label->text_color.rgba() != QColor(255, 255, 255, 255).rgba()) settings->setValue("text_color", main_label->text_color.rgba());
    settings->setValue("text_font", main_label->font());
    if (main_label->outlineWidth != 5) settings->setValue("out_line_width", main_label->outlineWidth);
    if (main_label->outlineColor.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue("out_line_color", main_label->outlineColor.rgba());
    if (dbus_service != QStringLiteral("")) settings->setValue("dbus_service", dbus_service);
    if (dbus_path != QStringLiteral("")) settings->setValue("dbus_path", dbus_path);
    if (dbus_interface != QStringLiteral("")) settings->setValue("dbus_interface", dbus_interface);
    if (dbus_name != QStringLiteral("")) settings->setValue("dbus_name", dbus_name);
    if (dbus_setup != false) settings->setValue("dbus_setup", dbus_setup);
    if (m_isRemote != false) settings->setValue("is_remote", m_isRemote);
    if (m_remoteUrl != QStringLiteral("")) settings->setValue("remote_url", m_remoteUrl);
}
void My_Label::load(QSettings *settings)
{
    Basic_Widget::load(settings);

    m_isRemote = settings->value("is_remote", false).toBool();
    m_remoteUrl = settings->value("remote_url", "").toString();

    QString image_path = settings->value("image_path", "").toString();
    QString label_text = settings->value("label_text", "").toString();

    movie->stop();
    movie->setFileName("");
    movie->setDevice(nullptr);
    main_label->setMovie(nullptr);
    main_label->setText("");
    if (m_remoteImageBuffer)
    {
        m_remoteImageBuffer->deleteLater();
        m_remoteImageBuffer = nullptr;
    }
    m_remoteImageData.clear();
    m_remoteImageReady = false;

    if (m_isRemote && !m_remoteUrl.isEmpty())
    {
        loadRemoteImage(m_remoteUrl);
    }
    else if (!label_text.isEmpty())
    {
        main_label->setText(label_text);
        m_isRemote = false;
        m_remoteUrl.clear();
    }
    else if (!image_path.isEmpty())
    {
        m_isRemote = false;
        m_remoteUrl.clear();
        image_size = get_Image_Size(image_path);
        if (image_size.isValid())
        {
            movie->setFileName(image_path);
            updateScale();
        }
    }

    main_label->text_color = QColor::fromRgba(settings->value("text_color", QColor(255, 255, 255, 255).rgba()).toUInt());
    main_label->setFont(settings->value("text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>());
    main_label->outlineWidth = settings->value("out_line_width", 5).toInt();
    main_label->outlineColor = QColor::fromRgba(settings->value("out_line_color", QColor(0, 0, 0, 255).rgba()).toUInt());
    dbus_service = settings->value("dbus_service", "").toString();
    dbus_path = settings->value("dbus_path", "").toString();
    dbus_interface = settings->value("dbus_interface", "").toString();
    dbus_name = settings->value("dbus_name", "").toString();
    dbus_setup = settings->value("dbus_setup", false).toBool();
    dbus_setup_action->setChecked(dbus_setup);

    for (const QString &key : m_dbus_connection_keys)
    {
        QStringList parts = key.split('|');
        if (parts.size() == 4)
        {
            QDbus_Loader::instance()->disconnectSignal(parts[0], parts[1], parts[2], parts[3]);
        }
    }
    m_dbus_connection_keys.clear();

    QString key = dbus_service + "|" + dbus_path + "|" + dbus_interface + "|" + dbus_name;
    bool ok = QDbus_Loader::instance()->connectSignal(
                dbus_service,
                dbus_path,
                dbus_interface,
                dbus_name,
                [this](const QVariantList &args)
                {
                    if (!dbus_setup || args.isEmpty())
                    {
                        return;
                    }
                    QString text = args.first().toString();
                    main_label->setText(text);
                    auto_set_font_size();
                    main_label->update();
                }
            );
    if (ok)
    {
        m_dbus_connection_keys.append(key);
    }

    auto_set_font_size();
}
