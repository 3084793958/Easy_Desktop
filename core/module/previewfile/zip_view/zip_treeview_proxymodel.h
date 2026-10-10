#ifndef ZIP_TREEVIEW_PROXYMODEL_H
#define ZIP_TREEVIEW_PROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QFutureWatcher>
#include <QMutex>

class Zip_TreeView_ProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Zip_TreeView_ProxyModel(QObject *parent = nullptr);

    void setSearchPattern(const QString &pattern, int type = 0);
    QString searchPattern() const;
    int searchType() const;
protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private slots:
    void onMatchCheckFinished(const QString &dirPath, bool hasMatch);
private:
    QFuture<bool> hasMatchInSubtreeAsync(const QModelIndex &sourceIndex) const;

    QString m_pattern = "";
    int m_searchType = 0;
    mutable QSet<QString> m_matchedDirsCache{};
    mutable QMutex m_cacheMutex;
    mutable QSet<QString> m_pendingDirs{};
    mutable QMutex m_pendingMutex;
    mutable std::atomic<bool> m_cancelFlag{0};
};

#endif // ZIP_TREEVIEW_PROXYMODEL_H
