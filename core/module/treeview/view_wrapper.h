#ifndef VIEW_WRAPPER_H
#define VIEW_WRAPPER_H

#include <QWidget>
#include <QStackedWidget>
#include <QStatusBar>
#include <QLabel>
#include <QAbstractItemView>
#include <QItemSelectionModel>
#include <QFutureWatcher>
#include <QTimer>
#include <atomic>
#include <QSettings>

class QFileSystemModel;
class My_ProxyModel;

#include "core/module/treeview/my_tree_view.h"
#include "core/module/treeview/my_table_view.h"

#include "core/module/treeview/my_treeview_delegate.h"

class View_Wrapper : public QWidget
{
    Q_OBJECT
public:
    explicit View_Wrapper(QWidget *parent, QString *root_path_ptr,
                          QObject *Delegate_parent, QColor *m_hover_color, QColor *m_select_color, QColor *m_alternate_background_color, int *m_radius, QModelIndex *m_proposed_action_index);
    ~View_Wrapper() override;

    void switchToTree();
    void switchToTable();
    bool isTreeView() const;

    QModelIndexList getSelections(bool sort = true) const;

    My_Tree_View *treeView() const;
    My_Table_View *tableView() const;

    void setFileSystemModel(QFileSystemModel *model);
    void setProxyModel(My_ProxyModel *proxy);

    void setModel(QAbstractItemModel *model);
    void setRootIndex(const QModelIndex &index);
    QItemSelectionModel *selectionModel() const;

    QAbstractItemModel *model() const;
    void selectAll();
    QModelIndex indexAt(const QPoint &point) const;

    void reset();
    void update(const QModelIndex &index = QModelIndex());

    void addAction(QAction *action);
    void installEventFilter(QObject *obj);

    void updateStatusBar();
    void setStatusBarVisible(bool visible);
    void updateStatusBar_style();

    void set_statusBar_font(QFont font);

    void p_save(QSettings *settings);
    void p_load(QSettings *settings);

    static View_Wrapper *catch_ptr;

    QColor statusBar_text_color = QColor(50, 50, 50, 255);
    int    statusBar_radius     = 7                      ;
    QColor statusBar_bg_color   = QColor(240,240,240,150);

    std::function<void()> backToPath = nullptr;
signals:
    void clicked(const QModelIndex &index);
    void doubleClicked(const QModelIndex &index);

    void reConnect();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void forwardClicked(const QModelIndex &index);
    void forwardDoubleClicked(const QModelIndex &index);
    void updateFolderSize();
    void onSizeCalculated();

private:
    QWidget *currentView() const;
    QString formatSize(qint64 bytes);
    void recurseStat(const QModelIndex &proxyParent, qint64 &outFileCount, qint64 &outFileSize, qint64 &outFolderCount);
    void updateStatusBarText();

    QStatusBar *m_statusBar = nullptr;
    QLabel *statusLabel = nullptr;

    QStackedWidget *m_stackedWidget = nullptr;
    My_Tree_View *m_treeView = nullptr;
    My_Table_View *m_tableView = nullptr;

    My_TreeView_Delegate *my_delegate = nullptr;

    QTimer *m_sizeUpdateTimer = nullptr;
    QFutureWatcher<qint64> *m_futureWatcher = nullptr;
    QStringList m_currentDirPath = {};
    QAtomicInteger<qint64> temp_folder_total_size{0};
    std::atomic<bool> m_cancelCalculation{false};
    QString for_bar_text = "";

    QFileSystemModel *m_fsModel = nullptr;
    My_ProxyModel *m_proxyModel = nullptr;
    QString *m_rootPathPtr = nullptr;
};

#endif // VIEW_WRAPPER_H
