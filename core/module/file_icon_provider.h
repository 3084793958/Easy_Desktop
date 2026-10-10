#ifndef FILE_ICON_PROVIDER_H
#define FILE_ICON_PROVIDER_H

#include <QFileIconProvider>
#include <QFileInfo>
#include <QIcon>
#include <QPixmap>
#include <QStringList>

class FileIcon_Provider : public QFileIconProvider
{
public:
    FileIcon_Provider() = default;
    ~FileIcon_Provider() override = default;
    QIcon icon(const QFileInfo &info) const override;
    QIcon icon(IconType type) const override;
    QPixmap get_pixmap(const QFileInfo &info, const QSize &size) const;
    QIcon base_icon(const QFileInfo &info) const;
    QIcon apply_emblems(const QIcon &baseIcon, const QFileInfo &info) const;
    static FileIcon_Provider *instance();
private:
    QStringList get_emblem_names(const QFileInfo &info) const;
    void draw_emblem(QPixmap &pixmap, const QString &themeName, int index) const;
    static FileIcon_Provider *m_instance;
};

#endif // FILE_ICON_PROVIDER_H
