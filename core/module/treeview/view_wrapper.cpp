#include <cmath>
#include "view_wrapper.h"

#include <QVBoxLayout>
#include <QEvent>
#include <QSettings>
#include <QFileSystemModel>
#include <QtConcurrent/QtConcurrent>
#include <QDirIterator>
#include "core/module/treeview/basic_my_proxymodel.h"
#include <QResizeEvent>

View_Wrapper *View_Wrapper::catch_ptr = nullptr;

View_Wrapper::View_Wrapper(QWidget *parent, QString *root_path_ptr,
                           QObject *Delegate_parent, QColor *m_hover_color, QColor *m_select_color, QColor *m_alternate_background_color, int *m_radius, QModelIndex *m_proposed_action_index)
    :QWidget(parent)
    ,m_fsModel(nullptr)
    ,m_proxyModel(nullptr)
    ,m_rootPathPtr(root_path_ptr)
{
    my_delegate = new My_TreeView_Delegate(Delegate_parent, m_hover_color, m_select_color, m_alternate_background_color, m_radius, m_proposed_action_index);

    m_statusBar = new QStatusBar(this);
    statusLabel = new QLabel(this);
    statusLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_statusBar->addPermanentWidget(statusLabel, 1);
    m_statusBar->setSizeGripEnabled(false);
    m_statusBar->setFixedHeight(24 * 2);
    m_statusBar->hide();

    m_treeView = new My_Tree_View(this, m_rootPathPtr);
    m_tableView = new My_Table_View(this, m_rootPathPtr);

    m_treeView->setItemDelegate(my_delegate);
    m_tableView->setItemDelegate(my_delegate);

    m_stackedWidget = new QStackedWidget(this);
    m_stackedWidget->addWidget(m_treeView);
    m_stackedWidget->addWidget(m_tableView);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_stackedWidget);
    layout->addWidget(m_statusBar);

    m_stackedWidget->setCurrentIndex(0);

    m_treeView->installEventFilter(this);
    m_tableView->installEventFilter(this);

    connect(m_treeView, &My_Tree_View::clicked, this, &View_Wrapper::forwardClicked);
    connect(m_tableView, &My_Table_View::clicked, this, &View_Wrapper::forwardClicked);
    connect(m_treeView, &My_Tree_View::doubleClicked, this, &View_Wrapper::forwardDoubleClicked);
    connect(m_tableView, &My_Table_View::doubleClicked, this, &View_Wrapper::forwardDoubleClicked);

    m_sizeUpdateTimer = new QTimer(this);
    m_sizeUpdateTimer->setInterval(1000);
    connect(m_sizeUpdateTimer, &QTimer::timeout, this, &View_Wrapper::onSizeCalculated);

    m_futureWatcher = new QFutureWatcher<qint64>(this);
    connect(m_futureWatcher, &QFutureWatcher<qint64>::finished, this, &View_Wrapper::onSizeCalculated);

    updateStatusBar();

    my_delegate->is_treeView = isTreeView();

    backToPath = [this]()
    {
        if (isTreeView())
        {
            m_treeView->backToPath();
        }
        else
        {
            m_tableView->backToPath();
        }
        updateStatusBar();
    };
}
View_Wrapper::~View_Wrapper()
{
    if (m_sizeUpdateTimer)
    {
        disconnect(m_sizeUpdateTimer, &QTimer::timeout, this, nullptr);
        m_sizeUpdateTimer->stop();
    }
    if (m_futureWatcher->isRunning())
    {
        m_cancelCalculation = true;
        m_futureWatcher->cancel();
    }
}

void View_Wrapper::switchToTree()
{
    my_delegate->is_treeView = true;
    if (isTreeView())
    {
        return;
    }
    QAbstractItemView *from = qobject_cast<QAbstractItemView *>(currentView());
    if (!from || !m_fsModel || !m_proxyModel)
    {
        return;
    }

    QStringList selectedPaths;
    QItemSelectionModel *fromSel = from->selectionModel();
    if (fromSel)
    {
        QModelIndexList selectedIndexes;
        QItemSelection selection = fromSel->selection();
        for (const QItemSelectionRange &range : selection)
        {
            QModelIndex topLeft = range.topLeft();
            QModelIndex bottomRight = range.bottomRight();
            for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
            {
                for (int col = topLeft.column(); col <= bottomRight.column(); ++col)
                {
                    QModelIndex idx = fromSel->model()->index(row, col, topLeft.parent());
                    if (idx.isValid())
                    {
                        selectedIndexes << idx;
                    }
                }
            }
        }

        for (const QModelIndex &proxyIdx : selectedIndexes)
        {
            QString path = m_proxyModel->getFilePath(proxyIdx);
            if (!path.isEmpty())
            {
                selectedPaths << path;
            }
        }
    }

    m_stackedWidget->setCurrentIndex(0);
    QAbstractItemView *to = qobject_cast<QAbstractItemView *>(currentView());
    if (!to)
    {
        return;
    }

    //这里让他们同时持有模型即可,QT的黑魔法会处理的

    QAbstractItemModel *fromModel = from->model();
    if (to->model() != fromModel)
    {
        to->setModel(fromModel);
    }

    emit reConnect();

    if (!m_proxyModel->use_FlatModel())
    {
        if (m_rootPathPtr && !m_rootPathPtr->isEmpty())
        {
            QModelIndex srcRoot = m_fsModel->index(*m_rootPathPtr);
            if (srcRoot.isValid())
            {
                QModelIndex proxyRoot = m_proxyModel->mapFromSource(srcRoot);
                if (proxyRoot.isValid())
                {
                    to->setRootIndex(proxyRoot);
                }
                else
                {
                    to->setRootIndex(QModelIndex());
                }
            }
            else
            {
                to->setRootIndex(QModelIndex());
            }
        }
        else
        {
            to->setRootIndex(QModelIndex());
        }
    }

    if (to->selectionModel() && !selectedPaths.isEmpty())
    {
        QItemSelection selection;
        if (m_proxyModel->use_FlatModel())
        {
            for (const QString &path : selectedPaths)
            {
                QModelIndex proxyIdx = m_proxyModel->flatModel()->indexFromPath(path);
                if (proxyIdx.isValid())
                {
                    int colCount = m_proxyModel->columnCount(proxyIdx.parent());
                    if (colCount > 0)
                    {
                        QModelIndex left = proxyIdx.sibling(proxyIdx.row(), 0);
                        QModelIndex right = proxyIdx.sibling(proxyIdx.row(), colCount - 1);
                        if (left.isValid() && right.isValid())
                        {
                            selection.select(left, right);
                        }
                    }
                }
            }
        }
        else
        {
            for (const QString &path : selectedPaths)
            {
                QModelIndex srcIdx = m_fsModel->index(path);
                if (srcIdx.isValid())
                {
                    QModelIndex proxyIdx = m_proxyModel->mapFromSource(srcIdx);
                    if (proxyIdx.isValid())
                    {
                        int colCount = m_proxyModel->columnCount(proxyIdx.parent());
                        if (colCount > 0)
                        {
                            QModelIndex left = proxyIdx.sibling(proxyIdx.row(), 0);
                            QModelIndex right = proxyIdx.sibling(proxyIdx.row(), colCount - 1);
                            if (left.isValid() && right.isValid())
                            {
                                selection.select(left, right);
                            }
                        }
                    }
                }
            }
        }


        if (!selection.isEmpty())
        {
            to->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
        }
        else
        {
            to->selectionModel()->clear();
        }
    }
    else if (to->selectionModel())
    {
        to->selectionModel()->clear();
    }

    m_treeView->update();
}

void View_Wrapper::switchToTable()
{
    my_delegate->is_treeView = false;
    if (!isTreeView())
    {
        return;
    }
    QAbstractItemView *from = qobject_cast<QAbstractItemView *>(currentView());
    if (!from || !m_fsModel || !m_proxyModel)
    {
        return;
    }

    QStringList selectedPaths;
    QItemSelectionModel *fromSel = from->selectionModel();
    if (fromSel)
    {
        QModelIndexList selectedIndexes = fromSel->selectedRows(0);
        for (const QModelIndex &proxyIdx : selectedIndexes)
        {
            QString path = m_proxyModel->getFilePath(proxyIdx);
            if (!path.isEmpty())
            {
                selectedPaths << path;
            }
        }
    }

    m_stackedWidget->setCurrentIndex(1);
    QAbstractItemView *to = qobject_cast<QAbstractItemView *>(currentView());
    if (!to)
    {
        return;
    }

    QAbstractItemModel *fromModel = from->model();
    if (to->model() != fromModel)
    {
        to->setModel(fromModel);
    }

    emit reConnect();

    if (!m_proxyModel->use_FlatModel())
    {
        if (m_rootPathPtr && !m_rootPathPtr->isEmpty())
        {
            QModelIndex srcRoot = m_fsModel->index(*m_rootPathPtr);
            if (srcRoot.isValid())
            {
                QModelIndex proxyRoot = m_proxyModel->mapFromSource(srcRoot);
                if (proxyRoot.isValid())
                {
                    to->setRootIndex(proxyRoot);
                }
                else
                {
                    to->setRootIndex(QModelIndex());
                }
            }
            else
            {
                to->setRootIndex(QModelIndex());
            }
        }
        else
        {
            to->setRootIndex(QModelIndex());
        }
    }

    if (to->selectionModel() && !selectedPaths.isEmpty())
    {
        QItemSelection selection;
        if (m_proxyModel->use_FlatModel())
        {
            for (const QString &path : selectedPaths)
            {
                QModelIndex proxyIdx = m_proxyModel->flatModel()->indexFromPath(path);
                if (proxyIdx.isValid())
                {
                    selection.select(proxyIdx, proxyIdx);
                }
            }
        }
        else
        {
            for (const QString &path : selectedPaths)
            {
                QModelIndex srcIdx = m_fsModel->index(path);
                if (srcIdx.isValid())
                {
                    QModelIndex proxyIdx = m_proxyModel->mapFromSource(srcIdx);
                    if (proxyIdx.isValid())
                    {
                        selection.select(proxyIdx, proxyIdx);
                    }
                }
            }
        }

        if (!selection.isEmpty())
        {
            to->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
        }
        else
        {
            to->selectionModel()->clear();
        }
    }
    else if (to->selectionModel())
    {
        to->selectionModel()->clear();
    }

    m_tableView->update();
}
bool View_Wrapper::isTreeView() const
{
    return m_stackedWidget->currentIndex() == 0;
}
QVector<int> getRowPath(const QModelIndex &idx)
{
    QVector<int> path;
    QModelIndex current = idx;
    while (current.isValid())
    {
        path.prepend(current.row());
        current = current.parent();
    }
    return path;
}
QModelIndexList View_Wrapper::getSelections(bool sort) const
{
    if (isTreeView())
    {
        if (!m_treeView->selectionModel()) return {};
        QModelIndexList result;
        QItemSelection selection = m_treeView->selectionModel()->selection();
        for (const QItemSelectionRange &range : selection)
        {
            QModelIndex topLeft = range.topLeft();
            QModelIndex bottomRight = range.bottomRight();
            for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
            {
                QModelIndex idx = m_treeView->selectionModel()->model()->index(row, 0, topLeft.parent());
                if (idx.isValid())
                {
                    result << idx;
                }
            }
        }

        if (sort)
        {
            std::sort(result.begin(), result.end(), [](const QModelIndex &a, const QModelIndex &b)
            {
                QVector<int> pathA = getRowPath(a);
                QVector<int> pathB = getRowPath(b);

                int minDepth = std::min(pathA.size(), pathB.size());
                for (int i = 0; i < minDepth; ++i)
                {
                    if (pathA[i] != pathB[i])
                    {
                        return pathA[i] < pathB[i];
                    }

                }
                return pathA.size() < pathB.size();
            });
        }

        return result;
    }
    else
    {
        if (!m_tableView->selectionModel()) return {};
        QModelIndexList result;
        QItemSelection selection = m_tableView->selectionModel()->selection();
        for (const QItemSelectionRange &range : selection)
        {
            QModelIndex topLeft = range.topLeft();
            QModelIndex bottomRight = range.bottomRight();
            for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
            {
                for (int col = topLeft.column(); col <= bottomRight.column(); ++col)
                {
                    QModelIndex idx = m_tableView->selectionModel()->model()->index(row, col, topLeft.parent());
                    if (idx.isValid())
                    {
                        result << idx;
                    }
                }
            }
        }

        if (sort)
        {
            std::sort(result.begin(), result.end(), [](const QModelIndex &a, const QModelIndex &b)
            {
                return a.row() < b.row();
            });
        }

        return result;
    }
}
My_Tree_View *View_Wrapper::treeView() const
{
    return m_treeView;
}
My_Table_View *View_Wrapper::tableView() const
{
    return m_tableView;
}
QWidget *View_Wrapper::currentView() const
{
    return m_stackedWidget->currentWidget();
}

void View_Wrapper::setFileSystemModel(QFileSystemModel *model)
{
    m_fsModel = model;
    m_treeView->F_model = model;
    m_tableView->F_model = model;
}
void View_Wrapper::setProxyModel(My_ProxyModel *proxy)
{
    m_proxyModel = proxy;
    m_treeView->proxyModel = proxy;
    m_tableView->proxyModel = proxy;
}
void View_Wrapper::setModel(QAbstractItemModel *model)
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        v->setModel(model);
    }
}
void View_Wrapper::setRootIndex(const QModelIndex &index)
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        v->setRootIndex(index);
    }
}
QItemSelectionModel *View_Wrapper::selectionModel() const
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        return v->selectionModel();
    }
    return nullptr;
}
QAbstractItemModel *View_Wrapper::model() const
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        return v->model();
    }
    return nullptr;
}

void View_Wrapper::selectAll()
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        v->selectAll();
    }
}
QModelIndex View_Wrapper::indexAt(const QPoint &point) const
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        return v->indexAt(point);
    }
    return QModelIndex();
}
void View_Wrapper::reset()
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        v->reset();
    }
}
void View_Wrapper::update(const QModelIndex &index)
{
    if (auto *v = qobject_cast<QAbstractItemView *>(currentView()))
    {
        v->update(index);
    }
}
void View_Wrapper::addAction(QAction *action)
{
    if (auto *v = qobject_cast<QWidget*>(currentView()))
    {
        v->addAction(action);
    }
}
void View_Wrapper::installEventFilter(QObject *obj)
{
    if (auto *v = qobject_cast<QWidget*>(currentView()))
    {
        v->installEventFilter(obj);
    }
}

void View_Wrapper::setStatusBarVisible(bool visible)
{
    m_statusBar->setVisible(visible);
    updateStatusBar();
}
void View_Wrapper::updateStatusBar_style()
{
    m_statusBar->setStyleSheet(QString("QStatusBar{background:rgba(%6,%7,%8,%9); color:rgba(%1,%2,%3,%4); border-radius: %5px %5px;}")
                               .arg(statusBar_text_color.red()).arg(statusBar_text_color.green()).arg(statusBar_text_color.blue()).arg(statusBar_text_color.alpha())
                               .arg(statusBar_radius)
                               .arg(statusBar_bg_color.red()).arg(statusBar_bg_color.green()).arg(statusBar_bg_color.blue()).arg(statusBar_bg_color.alpha())
                               );

    statusLabel->setStyleSheet(QString("QLabel{background:rgba(0,0,0,0); color:rgba(%1,%2,%3,%4);}").arg(statusBar_text_color.red()).arg(statusBar_text_color.green()).arg(statusBar_text_color.blue()).arg(statusBar_text_color.alpha()));
}
void View_Wrapper::set_statusBar_font(QFont font)
{
    statusLabel->setFont(font);
}
void View_Wrapper::updateStatusBar()
{
    if (!m_statusBar->isVisible() || !m_fsModel || !m_proxyModel || !selectionModel())
    {
        if (!m_statusBar->isVisible())
        {
            statusLabel->setText("");
            m_sizeUpdateTimer->stop();
            if (m_futureWatcher->isRunning())
            {
                m_cancelCalculation = true;
                m_futureWatcher->cancel();
            }
            m_currentDirPath.clear();
        }

        if (isTreeView())
        {
            m_treeView->updateViewportForStatusBar(m_statusBar->isVisible() ? m_statusBar->height() : 0);
        }
        else
        {
            m_tableView->updateViewportForStatusBar(m_statusBar->isVisible() ? m_statusBar->height() : 0);
        }
        return;
    }

    QModelIndexList selected = getSelections(false);
    QSet<QModelIndex> uniqueRows = QSet<QModelIndex>(selected.begin(), selected.end());

    qint64 selectedFileCount = 0, selectedFileSize = 0;
    qint64 selectedFolderCount = 0, selectedFolderChildrenCount = 0;
    for (const QModelIndex &idx : uniqueRows)
    {
        QModelIndex srcIdx = m_proxyModel->mapToSource(idx);
        QFileInfo info(m_fsModel->filePath(srcIdx));
        if (info.isFile())
        {
            ++selectedFileCount;
            selectedFileSize += info.size();
        }
        else if (info.isDir())
        {
            ++selectedFolderCount;
            selectedFolderChildrenCount += QDir(info.absoluteFilePath()).entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden).count();
        }
    }

    QList<QModelIndex> topLevelIndices;
    for (const QModelIndex &idx : uniqueRows)
    {
        bool hasAncestorSelected = false;
        QModelIndex parent = idx.parent();
        while (parent.isValid())
        {
            if (uniqueRows.contains(parent))
            {
                hasAncestorSelected = true;
                break;
            }
            parent = parent.parent();
        }
        if (!hasAncestorSelected)
        {
            topLevelIndices.append(idx);
        }

    }

    QModelIndex rootProxy = currentView() ? qobject_cast<QAbstractItemView *>(currentView())->rootIndex() : QModelIndex();
    qint64 totalFileCount = 0, totalFileSize = 0, totalFolderCount = 0;
    recurseStat(rootProxy, totalFileCount, totalFileSize, totalFolderCount);

    QStringList path_list;
    for (const QModelIndex &idx : topLevelIndices)
    {
        QModelIndex srcIdx = m_proxyModel->mapToSource(idx);
        path_list << m_fsModel->filePath(srcIdx);
    }

    if (path_list.isEmpty())
    {
        m_currentDirPath = path_list;

        QString statusText = tr("选择: %1 个文件 (共 %2)  %3 个文件夹(包含 %4 项) [总选择大小:%5] \n根文件夹: 总文件: %6 个 (共 %7)  总文件夹: %8 个")
                .arg(0)
                .arg(formatSize(0))
                .arg(0)
                .arg(0)
                .arg(0)
                .arg(totalFileCount)
                .arg(formatSize(totalFileSize))
                .arg(totalFolderCount);
        statusLabel->setText(statusText);
    }

    if (path_list != m_currentDirPath)
    {
        m_currentDirPath = path_list;
        if (!m_currentDirPath.isEmpty())
        {
            if (m_futureWatcher->isRunning())
            {
                m_cancelCalculation = true;
                m_futureWatcher->cancel();
            }
            m_cancelCalculation = false;
            temp_folder_total_size = 0;

            m_sizeUpdateTimer->start();
            for_bar_text = tr("选择: %1 个文件 (共 %2)  %3 个文件夹(包含 %4 项) [总选择大小:%8] \n根文件夹: 总文件: %5 个 (共 %6)  总文件夹: %7 个")
                    .arg(selectedFileCount)
                    .arg(formatSize(selectedFileSize))
                    .arg(selectedFolderCount)
                    .arg(selectedFolderChildrenCount)
                    .arg(totalFileCount)
                    .arg(formatSize(totalFileSize))
                    .arg(totalFolderCount);

            updateFolderSize();
        }
    }

    if (isTreeView())
    {
        m_treeView->updateViewportForStatusBar(m_statusBar->isVisible() ? m_statusBar->height() : 0);
    }
    else
    {
        m_tableView->updateViewportForStatusBar(m_statusBar->isVisible() ? m_statusBar->height() : 0);
    }
}
void View_Wrapper::updateFolderSize()
{
    if (!m_statusBar->isVisible() || m_currentDirPath.isEmpty())
    {
        return;
    }

    m_cancelCalculation = false;
    QFuture<qint64> future = QtConcurrent::run([this]() -> qint64
    {
        qint64 total = 0;
        for (const QString &path : m_currentDirPath)
        {
            QFileInfo info(path);
            if (info.isFile())
            {
                if (m_cancelCalculation.load()) return total;
                total += info.size();
            }
            else if (info.isDir())
            {
                QDirIterator it(path, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
                while (it.hasNext())
                {
                    if (m_cancelCalculation.load()) return total;
                    it.next();
                    total += it.fileInfo().size();
                }
            }
        }
        return total;
    });
    m_futureWatcher->setFuture(future);
}
void View_Wrapper::onSizeCalculated()
{
    if (!m_statusBar->isVisible() || !m_futureWatcher || m_currentDirPath.isEmpty())
    {
        return;
    }

    if (!m_futureWatcher->isFinished())
    {
        QString sizeStr = formatSize(temp_folder_total_size.loadRelaxed());
        statusLabel->setText(for_bar_text.arg(sizeStr + tr("(计算中)")));
        return;
    }

    if (m_futureWatcher->future().isResultReadyAt(0))
    {
        m_sizeUpdateTimer->stop();
        QString sizeStr = formatSize(m_futureWatcher->future().result());
        statusLabel->setText(for_bar_text.arg(sizeStr));
    }
}
void View_Wrapper::recurseStat(const QModelIndex &proxyParent, qint64 &outFileCount, qint64 &outFileSize, qint64 &outFolderCount)
{
    if (!m_fsModel || !m_proxyModel)
    {
        return;
    }

    QAbstractItemView *view = qobject_cast<QAbstractItemView *>(currentView());
    if (!view)
    {
        return;
    }

    if (view->model() == m_proxyModel)
    {
        QDir root_dir(m_fsModel->filePath(m_proxyModel->mapToSource(proxyParent)));
        auto file_list = root_dir.entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
        for (const QString &name : file_list)
        {
            QFileInfo info(root_dir.filePath(name));
            if (info.isDir())
            {
                ++outFolderCount;
            }
            else
            {
                ++outFileCount;
                outFileSize += info.size();
            }
        }
    }
    else
    {
        auto flatModel = m_proxyModel->flatModel();
        if (flatModel)
        {
            auto file_list = flatModel->file_list();
            for (const QString &path : file_list)
            {
                QFileInfo info(path);
                if (info.isDir())
                {
                    ++outFolderCount;
                }
                else
                {
                    ++outFileCount;
                    outFileSize += info.size();
                }
            }
        }
    }
}
QString View_Wrapper::formatSize(qint64 bytes)
{
    const char* units[] = {"B", "KiB", "MiB", "GiB"};
    double value = bytes;
    int unitIdx = 0;
    while (unitIdx < 3 && value > 2048.0)
    {
        value /= 1024.0;
        ++unitIdx;
    }
    return QString("%1 %2").arg(::round(value * 100) / 100).arg(units[unitIdx]);
}

void View_Wrapper::p_save(QSettings *settings)
{
    if ((isTreeView() ? "tree" : "table") != QStringLiteral("null")) settings->setValue("view_mode", isTreeView() ? "tree" : "table");
}
void View_Wrapper::p_load(QSettings *settings)
{
    QString type = settings->value("view_mode", "null").toString();
    if (type == "tree")
    {
        switchToTree();
    }
    else if (type == "table")
    {
        switchToTable();
    }
    updateStatusBar();
}

bool View_Wrapper::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Enter)
    {
        if (watched == m_treeView || watched == m_tableView)
        {
            View_Wrapper::catch_ptr = this;
        }
    }
    return QWidget::eventFilter(watched, event);
}
void View_Wrapper::resizeEvent(QResizeEvent *event)
{
    this->treeView()->resize(event->size());
    this->tableView()->resize(event->size());
}

void View_Wrapper::forwardClicked(const QModelIndex &index)
{
    if (sender() == currentView())
        emit clicked(index);
}
void View_Wrapper::forwardDoubleClicked(const QModelIndex &index)
{
    if (sender() == currentView())
        emit doubleClicked(index);
}
