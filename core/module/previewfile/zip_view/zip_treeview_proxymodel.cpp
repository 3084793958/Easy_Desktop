#include "zip_treeview_proxymodel.h"
#include <QtConcurrent/QtConcurrent>

#include "zip_view_model.h"

Zip_TreeView_ProxyModel::Zip_TreeView_ProxyModel(QObject *parent)
    :QSortFilterProxyModel(parent)
{}
bool Zip_TreeView_ProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    QVariant leftData = left.data(Qt::UserRole);
    QVariant rightData = right.data(Qt::UserRole);
    bool hasUserData = leftData.isValid() && rightData.isValid();
    if (!hasUserData)
    {
        return QSortFilterProxyModel::lessThan(left, right);
    }

    QList<QVariant> leftList = leftData.toList();
    QList<QVariant> rightList = rightData.toList();

    if (leftList.first().toString() != rightList.first().toString())
    {
        return QSortFilterProxyModel::lessThan(left, right);
    }

    if (leftList.first().toString() == "name")
    {
        if (leftList[1].toBool() != rightList[1].toBool())
        {
            return leftList[1].toBool();
        }
    }
    else if (leftList.first().toString() == "size")
    {
        return leftList[1].toLongLong() < rightList[1].toLongLong();//这里不用慌,文件夹是0
    }
    else if (leftList.first().toString() == "type")
    {
        if (leftList[1].toBool() != rightList[1].toBool())
        {
            return leftList[1].toBool();
        }
    }
    else if (leftList.first().toString() == "date")
    {
        return QSortFilterProxyModel::lessThan(left, right);
    }
    return QSortFilterProxyModel::lessThan(left, right);
}

void Zip_TreeView_ProxyModel::setSearchPattern(const QString &pattern, int type)
{
    m_cancelFlag.store(true);

    m_pattern = pattern;
    m_searchType = type;
    if (type == 1)
    {
        QMutexLocker locker(&m_cacheMutex);
        m_matchedDirsCache.clear();
        locker.unlock();
        QMutexLocker locker2(&m_pendingMutex);
        m_pendingDirs.clear();
    }
    invalidateFilter();
}
QString Zip_TreeView_ProxyModel::searchPattern() const
{
    return m_pattern;
}
int Zip_TreeView_ProxyModel::searchType() const
{
    return m_searchType;
}
bool Zip_TreeView_ProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_searchType == 2)//平铺交给其他模型
    {
        return true;
    }

    QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!idx.isValid())
    {
        return false;
    }

    QVariant data = idx.data(Qt::UserRole);

    if (!data.canConvert<QList<QVariant>>())
    {
        return false;
    }
    QList<QVariant> list = data.toList();
    if (list.size() < 3)
    {
        return false;
    }
    QString path = list[2].toString();
    bool isFolder = list[1].toBool();

    if (m_pattern.isEmpty())
    {
        return true;
    }

    if (m_searchType == 0)
    {
        return isFolder || path.contains(m_pattern, Qt::CaseInsensitive);
    }
    else//深层搜索
    {
        if (!isFolder)
        {
            return path.contains(m_pattern, Qt::CaseInsensitive);
        }
        else
        {
            {
                QMutexLocker locker(&m_cacheMutex);
                if (m_matchedDirsCache.contains(path))
                {
                    return true;
                }
            }
            {
                QMutexLocker locker(&m_pendingMutex);
                if (m_pendingDirs.contains(path))
                {
                    return false;
                }
            }

            QFuture<bool> future = hasMatchInSubtreeAsync(idx);
            QFutureWatcher<bool> *watcher = new QFutureWatcher<bool>();
            connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher, path]()
            {
                bool result = watcher->result();
                watcher->deleteLater();
                QMetaObject::invokeMethod(const_cast<Zip_TreeView_ProxyModel *>(this), [this, path, result]()
                {
                    const_cast<Zip_TreeView_ProxyModel *>(this)->onMatchCheckFinished(path, result);
                });
            });
            m_cancelFlag.store(false);
            watcher->setFuture(future);
            QMutexLocker locker(&m_pendingMutex);
            m_pendingDirs.insert(path);
            return false;
        }
    }
}
void Zip_TreeView_ProxyModel::onMatchCheckFinished(const QString &dirPath, bool hasMatch)
{
    if (hasMatch)
    {
        QMutexLocker locker(&m_cacheMutex);
        m_matchedDirsCache.insert(dirPath);
    }
    {
        QMutexLocker locker(&m_pendingMutex);
        m_pendingDirs.remove(dirPath);
    }
    invalidateFilter();
}
QFuture<bool> Zip_TreeView_ProxyModel::hasMatchInSubtreeAsync(const QModelIndex &sourceIndex) const
{
    if (!sourceIndex.isValid())
    {
        return QtConcurrent::run([]() -> bool { return false; });
    }
    Zip_View_Model *model = qobject_cast<Zip_View_Model*>(sourceModel());
    if (!model)
    {
        return QtConcurrent::run([]() -> bool { return false; });
    }
    QVariant data = sourceIndex.data(Qt::UserRole);
    if (!data.canConvert<QList<QVariant>>())
    {
        return QtConcurrent::run([]() -> bool { return false; });
    }
    QList<QVariant> list = data.toList();
    if (list.size() < 3)
    {
        return QtConcurrent::run([]() -> bool { return false; });
    }
    QString rootPath = list[2].toString();
    QString pattern = m_pattern;
    const QList<Paths_File_Info> *fullList = model->fullPathList();
    if (!fullList)
    {
        return QtConcurrent::run([]() -> bool { return false; });
    }

    return QtConcurrent::run([fullList, rootPath, pattern, this]() -> bool
    {
        for (const auto &info : *fullList)
        {
            if (m_cancelFlag.load())
            {
                return false;
            }
            QString stdPath = info.name;
            if (stdPath.startsWith(rootPath) || stdPath == rootPath)
            {
                if (stdPath.contains(pattern, Qt::CaseInsensitive))
                {
                    return true;
                }
            }
        }
        return false;
    });
}
