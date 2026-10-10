#include "file_icon_provider.h"

#include <QImageReader>
#include <QMimeDatabase>
#include <QMimeType>
#include <QPainter>
#include <QSettings>

FileIcon_Provider *FileIcon_Provider::m_instance = nullptr;

FileIcon_Provider *FileIcon_Provider::instance()
{
    if (!m_instance)
    {
        m_instance = new FileIcon_Provider();
    }
    return m_instance;
}

QIcon FileIcon_Provider::icon(const QFileInfo &info) const
{
    QIcon baseIcon = base_icon(info);
    return apply_emblems(baseIcon, info);
}
QIcon FileIcon_Provider::icon(IconType type) const
{
    return QFileIconProvider::icon(type);
}

QPixmap FileIcon_Provider::get_pixmap(const QFileInfo &info, const QSize &size) const
{
    QIcon baseIcon = base_icon(info);
    QIcon finalIcon = apply_emblems(baseIcon, info);
    return finalIcon.pixmap(size);
}
QIcon FileIcon_Provider::base_icon(const QFileInfo &info) const
{
    if (info.isDir())
    {
        return QIcon::fromTheme("folder");
    }
    QMimeDatabase mimeDb;
    QMimeType mimeType = mimeDb.mimeTypeForFile(info);
    QString mimeName = mimeType.name();
    if (mimeName.startsWith("image/"))
    {
        QIcon icon(info.filePath());
        QImageReader reader(info.filePath());
        if (!icon.isNull() && reader.canRead())
        {
            return icon;
        }
        QIcon themeIcon = QIcon::fromTheme(mimeType.iconName());
        QString themeName = mimeType.iconName();
        if (themeIcon.isNull())
        {
            themeIcon = QIcon::fromTheme(mimeType.genericIconName());
            themeName = mimeType.genericIconName();
        }
        if (themeIcon.isNull())
        {
            themeName = "unknown";
        }
        return QIcon::fromTheme(themeName);
    }
    if (mimeName == "application/x-desktop")
    {
        QSettings desktopSettings(info.filePath(), QSettings::IniFormat);
        desktopSettings.setIniCodec("UTF-8");
        desktopSettings.beginGroup("Desktop Entry");
        QString themeName = desktopSettings.value("Icon", "application").toString();
        desktopSettings.endGroup();
        return QIcon::fromTheme(themeName);
    }
    QIcon icon = QIcon::fromTheme(mimeType.iconName());
    QString themeName = mimeType.iconName();
    if (icon.isNull())
    {
        icon = QIcon::fromTheme(mimeType.genericIconName());
        themeName = mimeType.genericIconName();
    }
    if (icon.isNull())
    {
        themeName = "unknown";
    }
    return QIcon::fromTheme(themeName);
}
QIcon FileIcon_Provider::apply_emblems(const QIcon &baseIcon, const QFileInfo &info) const
{
    QStringList emblems = get_emblem_names(info);
    if (emblems.isEmpty())
    {
        return baseIcon;
    }
    QIcon result;
    const int sizes[] = {16, 24, 32, 48, 64, 96, 128, 256};
    for (int i = 0; i < static_cast<int>(sizeof(sizes) / sizeof(sizes[0])); ++i)
    {
        int size = sizes[i];
        QPixmap pixmap = baseIcon.pixmap(size, size);
        if (pixmap.isNull())
        {
            continue;
        }
        pixmap.setDevicePixelRatio(1.0);
        for (int j = 0; j < emblems.size() && j < 2; ++j)
        {
            draw_emblem(pixmap, emblems[j], j);
        }
        result.addPixmap(pixmap);
    }
    if (result.isNull())
    {
        return baseIcon;
    }
    return result;
}
QStringList FileIcon_Provider::get_emblem_names(const QFileInfo &info) const
{
    QStringList emblems;
    if (info.isSymLink())
    {
        emblems << "emblem-symbolic-link";
    }
    if (!info.exists())
    {
        emblems << "emblem-unreadable";
    }
    else if (!info.isReadable())
    {
        emblems << "emblem-unreadable";
    }
    else if (!info.isWritable())
    {
        emblems << "emblem-readonly";
    }
    return emblems;
}
void FileIcon_Provider::draw_emblem(QPixmap &pixmap, const QString &themeName, int index) const
{
    QIcon emblemIcon = QIcon::fromTheme(themeName);
    if (emblemIcon.isNull())
    {
        return;
    }
    const int width = pixmap.width();
    const int height = pixmap.height();
    const int emblemSize = qMax(1, qMin(width, height) / 3);
    QPixmap emblemPixmap = emblemIcon.pixmap(emblemSize, emblemSize);
    if (emblemPixmap.isNull())
    {
        return;
    }
    emblemPixmap.setDevicePixelRatio(1.0);
    if (emblemPixmap.width() != emblemSize || emblemPixmap.height() != emblemSize)
    {
        emblemPixmap = emblemPixmap.scaled(emblemSize, emblemSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    QRect target;
    if (index == 0)
    {
        target = QRect(width - emblemSize, height - emblemSize, emblemSize, emblemSize);
    }
    else
    {
        target = QRect(0, height - emblemSize, emblemSize, emblemSize);
    }
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(target, emblemPixmap);
}
