#ifndef BASIC_MY_PROXYMODEL_H
#define BASIC_MY_PROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QFutureWatcher>
#include <QFileSystemModel>
#include <QTimer>
#include "core/module/treeview/flatfilelistmodel.h"

class Basic_My_ProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Basic_My_ProxyModel(QObject *parent = nullptr, QString *m_root_path_ptr = nullptr, std::function<void()> m_backToPath = nullptr, QFileSystemModel *m_fsModel = nullptr);
    ~Basic_My_ProxyModel() override;
    void setSearchPattern(const QString &pattern, bool deeply_search = false);
    void setSearchPattern(const QString &pattern, int type);
    QString searchPattern() const;
    void setShowHidden(bool show);
    FlatFileListModel *flatModel() const;
    QModelIndex mapToSource(const QModelIndex &sourceIndex) const override;
    QString getFilePath(const QModelIndex &sourceIndex) const;
    QIcon getIcon(const QModelIndex &sourceIndex);
    void Rename_File(const QModelIndex &proxyIndex, const QString &new_name);
    void refreshAll();
    void refreshFile(const QString &path);

    bool use_FlatModel() const;
protected:
    virtual bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
protected:
    QFileSystemModel *fsModel = nullptr;
private:
    QString m_pattern;
    bool m_showHidden = false;
    int m_searchType = 0;//0,1,2,顶替原m_deeply_search
private:
    QFuture<bool> hasMatchInSubtreeAsync(const QModelIndex &sourceIndex) const;
    mutable std::atomic<bool> m_cancelMatch{0};
    mutable QSet<QString> m_matchedDirsCache;//给const函数用
    mutable QMutex m_cacheMutex;
    mutable QSet<QString> m_pendingDirs;
    mutable QMutex m_pendingMutex;
protected slots:
    void onMatchCheckFinished(const QString &dirPath, bool hasMatch) const;

private slots:
    void addFlatMatches(const QStringList &paths);
    void finishFlatSearch();
    void updateFlatView();//定时更新

public:
    int m_sortColumn = 0;
    Qt::SortOrder m_sortOrder = Qt::AscendingOrder;
    int sortColumn() const;
    Qt::SortOrder sortOrder() const;

private:
    void startFlatSearch(const QString &pattern);

    FlatFileListModel *m_flatModel = new FlatFileListModel(this, &m_sortColumn, &m_sortOrder);
    QFutureWatcher<void> *m_flatWatcher = new QFutureWatcher<void>(this);
    std::atomic<bool> m_cancelFlat{0};
    QTimer *m_updateTimer = new QTimer(this);
    QStringList m_pendingAddPaths;//待添加路径
protected:
    QString *root_path_ptr = nullptr;
    std::function<void()> backToPath = nullptr;
};

class My_ProxyModel : public Basic_My_ProxyModel
{
    Q_OBJECT
public:
    explicit My_ProxyModel(QObject *parent = nullptr, QString *m_root_path_ptr = nullptr, std::function<void()> m_backToPath = nullptr, QFileSystemModel *m_fsModel = nullptr);
    virtual void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;
    bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;
};

#endif // BASIC_MY_PROXYMODEL_H
