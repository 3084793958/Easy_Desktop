#include "zip_view_model.h"
#include <QModelIndex>
#include <QMimeDatabase>
#include <QDateTime>
#include <QIcon>

Zip_View_Model::Zip_View_Model(QObject *parent)
    :QStandardItemModel(parent)
{}
QVariant Zip_View_Model::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
    {
        return QVariant();
    }
    if (role == Qt::ToolTipRole)
    {

        switch (index.column())
        {
        case 3:
        {
            return index.data();
        }
        default:
        {
            auto ptr = QStandardItemModel::index(index.row(), 0, index.parent());
            return ptr.data();
        }
        }
    }
    return QStandardItemModel::data(index, role);
}

void Zip_View_Model::beginResetModel()
{
    QStandardItemModel::beginResetModel();
}
void Zip_View_Model::endResetModel()
{
    QStandardItemModel::endResetModel();
}

void Zip_View_Model::setFullPathList(const QList<Paths_File_Info> *paths)
{
    m_fullPaths = paths;
}

const QList<Paths_File_Info> *Zip_View_Model::fullPathList() const
{
    return m_fullPaths;
}
bool Zip_View_Model::canFetchMore(const QModelIndex &parent) const
{
    if (!parent.isValid() || parent.column() != 0 || !m_fullPaths)
    {
        return false;
    }
    QStandardItem *item = itemFromIndex(parent);
    if (!item)
    {
        return false;
    }
    QVariant data = item->data(Qt::UserRole);
    if (!data.canConvert<QList<QVariant>>())
    {
        return false;
    }
    QList<QVariant> list = data.toList();
    if (list.size() < 2)
    {
        return false;
    }
    bool isFolder = list[1].toBool();
    if (!isFolder)
    {
        return false;
    }
    return item->rowCount() == 0;
}
void Zip_View_Model::fetchMore(const QModelIndex &parent)
{
    if (!parent.isValid() || !m_fullPaths)
    {
        return;
    }
    QStandardItem *parentItem = itemFromIndex(parent);
    if (!parentItem)
    {
        return;
    }
    QVariant data = parentItem->data(Qt::UserRole);
    if (!data.canConvert<QList<QVariant>>())
    {
        return;
    }
    QList<QVariant> list = data.toList();
    if (list.size() < 3)
    {
        return;
    }
    QString parentPath = list[2].toString();
    if (m_loadedPaths.contains(parentPath))
    {
        return;
    }
    loadChildren(parentPath, parentItem);
    m_loadedPaths.insert(parentPath);
}
void Zip_View_Model::clearLoadedPaths()
{
    m_loadedPaths.clear();
}
void Zip_View_Model::loadChildren(const QString &parentPath, QStandardItem *parentItem)
{
    if (!m_fullPaths)
    {
        return;
    }

    if (parentItem->rowCount() > 0)
    {
        return;
    }

    QString prefix = parentPath.isEmpty() ? QString() : parentPath;

    //寻一次子项
    for (const Paths_File_Info &info : *m_fullPaths)
    {
        QString stdPath = info.name;
        if (!stdPath.startsWith(prefix))
        {
            continue;
        }
        if (stdPath == parentPath)
        {
            continue;
        }
        if (stdPath.endsWith('/'))
        {
            stdPath.chop(1);
        }


        QString remaining = stdPath.mid(prefix.length());
        if (remaining.contains('/'))
        {
            continue;
        }

        bool isFolder = info.name.endsWith('/');
        QString namePart = info.name.split("/", Qt::SkipEmptyParts).last();
        QStandardItem *nameItem = new QStandardItem(namePart);
        QStandardItem *sizeItem = new QStandardItem;
        QStandardItem *typeItem = new QStandardItem;
        QStandardItem *timeItem = new QStandardItem;

        if (isFolder)
        {
            nameItem->setIcon(QIcon::fromTheme("folder"));
            sizeItem->setText(tr("文件夹"));
            typeItem->setText(tr("文件夹"));
        }
        else
        {
            QMimeDatabase mimeDb;
            QMimeType mimeType = mimeDb.mimeTypeForFile(info.name);
            QString iconName = mimeType.iconName();
            QIcon icon = QIcon::fromTheme(iconName);
            if (icon.isNull())
            {
                iconName = mimeType.genericIconName();
                icon = QIcon::fromTheme(iconName);
            }
            if (icon.isNull())
            {
                iconName = "unknown";
            }
            nameItem->setIcon(QIcon::fromTheme(iconName));
            sizeItem->setText(Paths_File_Info::formatSize(info.length.toLongLong()));
            QString suffix = info.name.split(".").last();
            if (suffix.isEmpty() || info.name == suffix)
            {
                typeItem->setText(tr("文件"));
            }
            else
            {
                typeItem->setText(suffix + " " + tr("文件"));
            }

        }
        timeItem->setText(QDateTime::fromString(info.date + " " + info.time, "yyyy-MM-dd hh:mm").toString(Qt::LocalDate));

        nameItem->setData(QList<QVariant>() << "name" << isFolder << info.name << info.length.toLongLong(), Qt::UserRole);
        sizeItem->setData(QList<QVariant>() << "size" << info.length.toLongLong() << isFolder, Qt::UserRole);
        typeItem->setData(QList<QVariant>() << "type" << isFolder, Qt::UserRole);
        timeItem->setData(QList<QVariant>() << "date" << QDateTime::fromString(info.date + " " + info.time, "yyyy-MM-dd hh:mm"), Qt::UserRole);

        parentItem->appendRow({nameItem, sizeItem, typeItem, timeItem});
    }
}
bool Zip_View_Model::hasChildren(const QModelIndex &parent) const
{
    if (!parent.isValid())
    {
        return QStandardItemModel::hasChildren(parent);
    }

    QStandardItem *item = itemFromIndex(parent);
    if (!item)
    {
        return false;
    }

    QVariant data = item->data(Qt::UserRole);
    if (!data.canConvert<QList<QVariant>>())
    {
        return false;
    }

    QList<QVariant> list = data.toList();
    if (list.size() < 2)
    {
        return false;
    }

    bool isFolder = list[1].toBool();
    if (!isFolder)
    {
        return false;
    }

    return true;
}
