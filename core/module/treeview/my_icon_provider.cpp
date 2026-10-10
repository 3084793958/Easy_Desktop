#include "my_icon_provider.h"
#include "core/module/file_icon_provider.h"

#include <QImageReader>

QIcon My_Icon_Provider::icon(QFileIconProvider::IconType type) const
{
    return QFileIconProvider::icon(type);
}
QSize My_Icon_Provider::get_Image_Size(QString path) const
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
QIcon My_Icon_Provider::icon(const QFileInfo &info) const
{
    return FileIcon_Provider::instance()->icon(info);
}
