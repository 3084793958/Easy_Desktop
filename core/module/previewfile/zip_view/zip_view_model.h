#ifndef ZIP_VIEW_MODEL_H
#define ZIP_VIEW_MODEL_H

#include <QStandardItemModel>

#include "paths_file_info.h"

#include <QSet>

class Zip_View_Model : public QStandardItemModel
{
    Q_OBJECT
public:
    explicit Zip_View_Model(QObject *parent = nullptr);

    void setFullPathList(const QList<Paths_File_Info> *paths);
    const QList<Paths_File_Info>* fullPathList() const;
    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;
    void clearLoadedPaths();
    bool hasChildren(const QModelIndex &parent) const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    void beginResetModel();
    void endResetModel();
private:
    const QList<Paths_File_Info> *m_fullPaths = nullptr;
    void loadChildren(const QString &parentPath, QStandardItem *parentItem);
private:
    QSet<QString> m_loadedPaths;
};

#endif // ZIP_VIEW_MODEL_H
