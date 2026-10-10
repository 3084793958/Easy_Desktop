#include "basic_my_proxymodel.h"
#include <QtConcurrent/QtConcurrent>
Basic_My_ProxyModel::Basic_My_ProxyModel(QObject *parent, QString *m_root_path_ptr, std::function<void()> m_backToPath, QFileSystemModel *m_fsModel)
    :QSortFilterProxyModel(parent)
    ,fsModel(m_fsModel)
    ,root_path_ptr(m_root_path_ptr)
    ,backToPath(m_backToPath)
{
    m_updateTimer->setInterval(1000);
    connect(m_updateTimer, &QTimer::timeout, this, &My_ProxyModel::updateFlatView);
}
Basic_My_ProxyModel::~Basic_My_ProxyModel()
{
    if (m_updateTimer)
    {
        disconnect(m_updateTimer, &QTimer::timeout, this, nullptr);
        m_updateTimer->stop();
    }
}
FlatFileListModel *Basic_My_ProxyModel::flatModel() const
{
    return m_flatModel;
}
void Basic_My_ProxyModel::setSearchPattern(const QString &pattern, bool deeply_search)
{
    setSearchPattern(pattern, deeply_search ? 1 : 0);
}
void Basic_My_ProxyModel::setSearchPattern(const QString &pattern, int type)
{
    if (m_flatWatcher->isRunning())
    {
        m_cancelFlat.store(true);
        m_flatWatcher->cancel();
        m_flatWatcher->waitForFinished();
    }

    m_cancelMatch.store(true);

    m_updateTimer->stop();
    m_pendingAddPaths.clear();

    m_pattern = pattern;
    m_searchType = type;

    if (type == 2)
    {
        m_flatModel->clear();
        startFlatSearch(pattern);
        m_updateTimer->start();

    }
    else
    {
        m_flatModel->clear();
        invalidateFilter();
    }
}
QString Basic_My_ProxyModel::searchPattern() const
{
    return m_pattern;
}
void Basic_My_ProxyModel::setShowHidden(bool show)
{
    if (m_showHidden != show)
    {
        m_showHidden = show;
        invalidateFilter();
    }
}
void Basic_My_ProxyModel::onMatchCheckFinished(const QString &dirPath, bool hasMatch) const
{
    if (hasMatch)
    {
        QMutexLocker locker(&m_cacheMutex);
        m_matchedDirsCache.insert(dirPath);
    }

    //新作用域
    {
        QMutexLocker locker(&m_pendingMutex);
        m_pendingDirs.remove(dirPath);
    }
    const_cast<Basic_My_ProxyModel *>(this)->invalidateFilter();//刷新
    if (backToPath)
    {
        backToPath();
    }
}
void Basic_My_ProxyModel::addFlatMatches(const QStringList &paths)
{
    if (m_searchType != 2)
    {
        return;
    }
    QMutexLocker locker(&m_pendingMutex);
    m_pendingAddPaths.append(paths);
}
void Basic_My_ProxyModel::finishFlatSearch()
{
    if (m_searchType != 2)
    {
        return;
    }
    m_updateTimer->stop();
    updateFlatView();
}
void Basic_My_ProxyModel::updateFlatView()
{
    if (m_searchType != 2)
    {
        m_updateTimer->stop();
        return;
    }
    QStringList paths;
    {
        QMutexLocker locker(&m_pendingMutex);
        if (m_pendingAddPaths.isEmpty())
        {
            return;
        }
        paths = m_pendingAddPaths;
        m_pendingAddPaths.clear();
    }
    m_flatModel->appendFiles(paths);
}
void Basic_My_ProxyModel::startFlatSearch(const QString &pattern)
{
    if (!root_path_ptr || root_path_ptr->isEmpty())
    {
        return;
    }
    QString rootDir = *root_path_ptr;
    bool showHidden = m_showHidden;
    m_cancelFlat.store(false);
    QFuture<void> future = QtConcurrent::run([this, pattern, rootDir, showHidden]()
    {
        QDirIterator it(rootDir, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | (showHidden ? QDir::Hidden : QDir::NoDot), QDirIterator::Subdirectories);
        QStringList batch;
        while (it.hasNext())
        {
            if (m_cancelFlat.load())
            {
                return;
            }
            it.next();
            if (it.fileName().contains(pattern, Qt::CaseInsensitive))
            {
                batch << it.filePath();
                if (batch.size() >= 50)
                {
                    QMetaObject::invokeMethod(const_cast<Basic_My_ProxyModel *>(this), "addFlatMatches", Qt::QueuedConnection, Q_ARG(QStringList, batch));
                    batch.clear();
                }
            }
        }
        if (!batch.isEmpty())
        {
            QMetaObject::invokeMethod(const_cast<Basic_My_ProxyModel *>(this), "addFlatMatches", Qt::QueuedConnection, Q_ARG(QStringList, batch));
        }
        QMetaObject::invokeMethod(const_cast<Basic_My_ProxyModel *>(this), "finishFlatSearch", Qt::QueuedConnection);
    });
    m_flatWatcher->setFuture(future);
}
int Basic_My_ProxyModel::sortColumn() const
{
    return m_sortColumn;
}
Qt::SortOrder Basic_My_ProxyModel::sortOrder() const
{
    return m_sortOrder;
}
bool Basic_My_ProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (use_FlatModel())
    {
        return true;
    }
    QModelIndex sourceIndex = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!sourceIndex.isValid())
    {
        return false;
    }
    QFileInfo fileInfo = fsModel->fileInfo(sourceIndex);
    if (fileInfo.isHidden() && !m_showHidden)
    {
        return false;
    }
    if (m_pattern.isEmpty())
    {
        return true;
    }
    if (m_searchType == 1)
    {
        if (!fileInfo.isDir())
        {
            return fileInfo.fileName().contains(m_pattern, Qt::CaseInsensitive);
        }
        else
        {
            QString dirPath = fileInfo.absoluteFilePath();
            {
                QMutexLocker locker(&m_cacheMutex);
                if (m_matchedDirsCache.contains(dirPath))
                {
                    return true;
                }
            }
            bool shouldStartTask = false;
            {
                QMutexLocker locker(&m_pendingMutex);
                if (!m_pendingDirs.contains(dirPath))
                {
                    m_pendingDirs.insert(dirPath);
                    shouldStartTask = true;
                }
            }
            if (!dirPath.startsWith(*root_path_ptr))//怎么还有钉子户啊
            {
                return true;
            }
            if (shouldStartTask)
            {
                QFuture<bool> future = hasMatchInSubtreeAsync(sourceIndex);
                QFutureWatcher<bool> *watcher = new QFutureWatcher<bool>();

                connect(watcher, &QFutureWatcher<bool>::finished, this, [=]()
                {
                    bool result = watcher->result();
                    watcher->deleteLater();

                    //需要在主进程中运行,不然会出现许多奇怪的行为
                    QMetaObject::invokeMethod(const_cast<Basic_My_ProxyModel *>(this),[this, dirPath, result]()
                    {
                        this->onMatchCheckFinished(dirPath, result);
                    });
                });
                m_cancelMatch.store(false);
                watcher->setFuture(future);
            }
            return false;//先不显示,其他算出来在说
        }
    }
    else
    {
        if (fileInfo.isDir())
        {
            return true;
        }
        else
        {
            return fileInfo.fileName().contains(m_pattern, Qt::CaseInsensitive);
        }
    }
    return QSortFilterProxyModel::filterAcceptsRow(sourceRow, sourceParent);
}
QModelIndex Basic_My_ProxyModel::mapToSource(const QModelIndex &sourceIndex) const
{
    if (use_FlatModel())
    {
        QString filePath = m_flatModel->filePath(sourceIndex);
        return fsModel->index(filePath);
    }
    else
    {
        return QSortFilterProxyModel::mapToSource(sourceIndex);
    }
}
QString Basic_My_ProxyModel::getFilePath(const QModelIndex &sourceIndex) const
{
    if (!sourceIndex.isValid())
    {
        return QString();
    }
    if (use_FlatModel())
    {
        return m_flatModel->filePath(sourceIndex);
    }
    else
    {
        QModelIndex proxyIndex = QSortFilterProxyModel::mapToSource(sourceIndex);
        if (proxyIndex.isValid())
        {
            return fsModel->filePath(proxyIndex);
        }
        else
        {
            return QString();
        }
    }
}
QIcon Basic_My_ProxyModel::getIcon(const QModelIndex &sourceIndex)
{
    if (use_FlatModel())
    {
        return m_flatModel->getIcon(sourceIndex);
    }
    else
    {
        return fsModel->fileIcon(this->QSortFilterProxyModel::mapToSource(sourceIndex));
    }
}
void Basic_My_ProxyModel::Rename_File(const QModelIndex &proxyIndex, const QString &new_name)
{
    fsModel->setData(mapToSource(proxyIndex), new_name, Qt::EditRole);
    if (use_FlatModel())
    {
        m_flatModel->Rename_File(proxyIndex, new_name);
    }
}
void Basic_My_ProxyModel::refreshAll()
{
    //这里没有QFSModel的fresh,不想include了
    if (use_FlatModel())
    {
        m_flatModel->refreshAll();
    }
}
void Basic_My_ProxyModel::refreshFile(const QString &path)
{
    if (use_FlatModel())
    {
        m_flatModel->refreshFile(path);
    }
}
bool Basic_My_ProxyModel::use_FlatModel() const
{
    return m_searchType == 2;
}
QFuture<bool> Basic_My_ProxyModel::hasMatchInSubtreeAsync(const QModelIndex &sourceIndex) const
{
    if (!sourceIndex.isValid())
    {
        return QtConcurrent::run([]() -> bool
        {
            return false;
        });
    }

    QString rootPath = fsModel->filePath(sourceIndex);
    QFileInfo rootInfo = fsModel->fileInfo(sourceIndex);
    QString pattern = m_pattern;
    bool showHidden = m_showHidden;

    if (!rootInfo.isDir())
    {
        bool immediateMatch = rootInfo.fileName().contains(pattern, Qt::CaseInsensitive);
        return QtConcurrent::run([immediateMatch]() -> bool
        {
            return immediateMatch;
        });
    }

    return QtConcurrent::run([rootPath, pattern, showHidden, this]() -> bool
    {
        QFileInfo rootInfo(rootPath);
        if (rootInfo.fileName().contains(pattern, Qt::CaseInsensitive))
        {
            return true;
        }
        QDirIterator::IteratorFlags flags = QDirIterator::Subdirectories | QDirIterator::FollowSymlinks;
        QDirIterator it(rootPath, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | (showHidden ? QDir::Hidden : QDir::NoDot), flags);
        while (it.hasNext())
        {
            it.next();
            if (it.fileName().contains(pattern, Qt::CaseInsensitive))
            {
                return true;
            }
            if (m_cancelMatch.load())
            {
                return false;
            }
        }
        return false;
    });
}
My_ProxyModel::My_ProxyModel(QObject *parent, QString *m_root_path_ptr, std::function<void()> m_backToPath, QFileSystemModel *m_fsModel)
    :Basic_My_ProxyModel(parent, m_root_path_ptr, m_backToPath, m_fsModel)
{
    setDynamicSortFilter(true);
    Basic_My_ProxyModel::sort(0, Qt::AscendingOrder);
}
void My_ProxyModel::sort(int column, Qt::SortOrder order)
{
    if (m_sortColumn == column && m_sortOrder == order)
    {
        return;
    }
    m_sortColumn = column;
    m_sortOrder = order;
    if (use_FlatModel())
    {
        flatModel()->sort(column, order);//通知文件表修改值
    }
    invalidate();
    Basic_My_ProxyModel::sort(column, order);
}
bool My_ProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    QFileInfo infoA;
    QFileInfo infoB;
    if (use_FlatModel())
    {
        if (!flatModel())
        {
            return QSortFilterProxyModel::lessThan(source_left, source_right);
        }
        infoA = QFileInfo(flatModel()->filePath(source_left));
        infoB = QFileInfo(flatModel()->filePath(source_right));
    }
    else
    {
        if (!fsModel)
        {
            return QSortFilterProxyModel::lessThan(source_left, source_right);
        }
        infoA = QFileInfo(fsModel->filePath(source_left));
        infoB = QFileInfo(fsModel->filePath(source_right));//全改现场算
    }

    if (!infoA.path().startsWith(*root_path_ptr) || !infoB.path().startsWith(*root_path_ptr))//过滤不合理项
    {
        return false;
    }

    bool less = false;

    static QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    switch (m_sortColumn)
    {
    case 0:
    {
        if (infoA.isDir() != infoB.isDir())
        {
            less = infoA.isDir();
            break;
        }
        less = collator.compare(infoA.fileName(), infoB.fileName()) < 0;
        break;
    }
    case 1:
    {
        if (infoA.isDir() && infoB.isDir())
        {
            less = collator.compare(infoA.fileName(), infoB.fileName()) < 0;
            break;
        }
        qint64 sizeA = infoA.isDir() ? -1 : infoA.size();
        qint64 sizeB = infoB.isDir() ? -1 : infoB.size();
        less = sizeA < sizeB;
        break;
    }
    case 2:
    {
        QString typeA = FlatFileListModel::getFileType(infoA);
        QString typeB = FlatFileListModel::getFileType(infoB);
        less = typeA.compare(typeB, Qt::CaseInsensitive) < 0;
        break;
    }
    case 3:
    {
        less = infoA.lastModified() < infoB.lastModified();
        break;
    }
    default:
    {
        less = false;
        break;
    }
    }
    return less;//神奇的QT设计,这里不用管order
}
