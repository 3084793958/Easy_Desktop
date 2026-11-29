#ifndef ZIP_TREEVIEW_H
#define ZIP_TREEVIEW_H
#include <QTreeView>
#include <QFileInfo>
#include <QStandardItemModel>
#include <QPointer>
#include <QSettings>
#include "core/module/treeview/my_treeview_delegate.h"
#include "core/module/previewfile/zip_view/zip_view_model.h"
#include <QSortFilterProxyModel>
#include <QRubberBand>
#include <QTimer>
#include <QMenu>
#include <QAction>
#include <QLineEdit>
#include <QFutureWatcher>

#include <QLabel>
#include <QStatusBar>

#include "interfaces/file-preview/preview_file_interface.h"

#include "core/tools/trans/trans_action.h"

#include "core/module/previewfile/zip_view/zip_treeview_proxymodel.h"

#include "core/nostylecontrol/no_style_lineedit.h"

class Zip_TreeView : public QTreeView
{
    Q_OBJECT
public:
    explicit Zip_TreeView(QWidget *parent = nullptr, QLineEdit *m_lineEdit_ptr = nullptr, QPushButton *m_flat_search_button = nullptr, QPushButton *deeply_search_button = nullptr);
    ~Zip_TreeView() override;
    static bool yIntersects(const QRect &r1, const QRect &r2);
    void setupTar(const QFileInfo &info);
    void clear();
    static void buildTreeModelFromPaths(Zip_View_Model *model, const QList<Paths_File_Info> &paths);
    static void buildFlatModelFromPaths(Zip_View_Model *model, const QList<Paths_File_Info> &paths);

    static void refreshTreeModel(Zip_View_Model *model, const QList<Paths_File_Info> &paths);
    static void refreshFlatModel(Zip_View_Model *model, const QList<Paths_File_Info> &paths);

    void load(QSettings *settings, QString Token);
    void save(QSettings *settings, QString Token);

    void setSearchPattern(const QString &pattern, int type);
    static Zip_TreeView * catch_ptr;
signals:
    void loadingFinished(bool success);
private:
    void startArchiveListing(const QFileInfo &info);
    void buildTreeModel(const QList<Paths_File_Info> &paths);

    Zip_View_Model *m_model = nullptr;
    QString m_currentArchivePath = "";
public:
    Zip_TreeView_ProxyModel *proxyModel = new Zip_TreeView_ProxyModel(this);
    QString search_text = "";
private:
    My_TreeView_Delegate *my_delegate = new My_TreeView_Delegate(this, &hover_color, &select_color, &alternate_background_color, &radius, &proposed_action_index);
    QModelIndex proposed_action_index;
    QColor hover_color = QColor(227, 242, 253, 255);
    QColor select_color = QColor(0, 170, 255, 255);
    QColor alternate_background_color = QColor(0, 0, 0, 15);
    int radius = 10;
    int column_width1 = 230;
    int column_width2 = 150;
    int column_width3 = 150;
    int column_width4 = 150;
    int header_visual_index1 = 0;
    int header_visual_index2 = 1;
    int header_visual_index3 = 2;
    int header_visual_index4 = 3;
    int sort_section = 0;
    bool sort_order = true;
private slots:
    void onListingFinished();
    void onListingCanceled();
private:
    bool m_isLoading = false;
    std::atomic<bool> m_cancelCalculation{false};
    char m_padding[5];
    QFutureWatcher<QList<Paths_File_Info>> *m_watcher = nullptr;
private:
    QLineEdit *lineEdit_ptr = nullptr;
    QWidget *parent_ptr = nullptr;
    QPushButton *flat_search_button = nullptr;
    QPushButton *deeply_search_button = nullptr;

    QMenu *menu = new QMenu(nullptr);
    QAction *copy_name_action = new Trans_Action(tr("复制名称"), "复制名称", this->metaObject()->className(), this);
    QAction *set_show_status_bar = new Trans_Action(tr("显示状态栏"), "显示状态栏", this->metaObject()->className(), this);
    QAction *single_press_mode_action = new Trans_Action(tr("单击模式"), "单击模式", this->metaObject()->className(), this);

    QMenu *sort_type_menu = new Trans_Menu(tr("排序方式"), "排序方式", this->metaObject()->className(), menu);
    QAction *sort_type_name = new Trans_Action(tr("名称(顺)"), "名称(顺)", this->metaObject()->className(), this);
    QAction *sort_type_size = new Trans_Action(tr("大小(顺)"), "大小(顺)", this->metaObject()->className(), this);
    QAction *sort_type_file_type = new Trans_Action(tr("类型(顺)"), "类型(顺)", this->metaObject()->className(), this);
    QAction *sort_type_date = new Trans_Action(tr("日期(顺)"), "日期(顺)", this->metaObject()->className(), this);
    QAction *sort_type_name_Z = new Trans_Action(tr("名称(反)"), "名称(反)", this->metaObject()->className(), this);
    QAction *sort_type_size_Z = new Trans_Action(tr("大小(反)"), "大小(反)", this->metaObject()->className(), this);
    QAction *sort_type_file_type_Z = new Trans_Action(tr("类型(反)"), "类型(反)", this->metaObject()->className(), this);
    QAction *sort_type_date_Z = new Trans_Action(tr("日期(反)"), "日期(反)", this->metaObject()->className(), this);

    QAction *set_icon_size_action = new Trans_Action(tr("设置图标大小"), "设置图标大小", this->metaObject()->className(), this);
    QMenu *set_font_menu = new Trans_Menu(tr("设置字体"), "设置字体", this->metaObject()->className(), menu);
    QAction *set_view_font_action = new Trans_Action(tr("视图字体"), "视图字体", this->metaObject()->className(), this);
    QAction *set_lineEdit_font_action = new Trans_Action(tr("搜索框字体"), "搜索框字体", this->metaObject()->className(), this);
    QAction *set_btn_font_action = new Trans_Action(tr("按钮字体"), "按钮字体", this->metaObject()->className(), this);
    QAction *set_header_font_action = new Trans_Action(tr("表头字体"), "表头字体", this->metaObject()->className(), this);
    QAction *set_statusBar_font_action = new Trans_Action(tr("状态栏字体"), "状态栏字体", this->metaObject()->className(), this);

    QAction *set_style_action = new Trans_Action(tr("设置外观"), "设置外观", this->metaObject()->className(), this);
    //shortcut
    QAction *shortcut_copy_name_action = new QAction(tr("复制名称"), this);
    QAction *shortcut_cut_action = new QAction("剪切", this);
    QAction *shortcut_enter = new QAction("打开", this);

    void setMenu();
    void apply_fonts();
private:
    virtual void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void enterEvent(QEvent *event) override;
private:
    QRubberBand *m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    QPoint origin_pos = QPoint();
    bool setup_rubber = false;
    char my_padding[7];
    QList<Paths_File_Info> save_info_list;
public:
    QStatusBar *m_statusBar = new QStatusBar(this);
    QLabel *statusLabel = new QLabel(this);
    void updateStatusBar_style();
    void updateStatusBar();
    void set_tree_view_style();
private:
    void update_stylesheet();

    QColor first_color             = QColor(0, 0, 0)         ;
    QColor second_color            = QColor(60, 60, 60)      ;
    QColor selected_text_color     = QColor(255, 255, 255)   ;
    QColor header_color            = QColor(230, 230, 230)   ;
    QColor header_bg_color         = QColor(60, 60, 60, 200) ;
    int    btn_radius              = 10                      ;
    QColor btn_text_color          = QColor(0, 0, 0)         ;
    QColor btn_disabled_text_color = QColor(120, 120, 120)   ;
    QColor btn_color               = QColor(0, 0, 0, 25)     ;
    QColor btn_hover_color         = QColor(0, 0, 0, 50)     ;
    QColor btn_pressed_color       = QColor(0, 0, 0, 25)     ;
    QColor lineEdit_hover_color    = QColor(0, 170, 255, 255);
    int    hover_border            = 1                       ;
    QColor lineEdit_text_color     = QColor(40, 40, 40)      ;

    QColor statusBar_text_color = QColor(50, 50, 50, 255);
    int    statusBar_radius     = 7                      ;
    QColor statusBar_bg_color   = QColor(240,240,240,150);

    QFont m_lineEdit_font;
    QFont m_btn_font;
    QFont m_header_font;
    QFont m_statusBar_font;

    char my_sty_padding[4];

protected:
    virtual void resizeEvent(QResizeEvent *event) override;

public:
    QList<Paths_File_Info> getSaveInfoList() const;
    void setTemporaryModel(Zip_View_Model *model);
    void restoreOriginalModel();
    void setSort(int column, Qt::SortOrder order);
private:
    Zip_View_Model *m_tempModel = nullptr;
    void Pressed(bool from_key = false);
};

class Zip_TreeView_Carrier : public QWidget, public Zip_TreeView_Carrier_Interface
{
    Q_OBJECT
public:
    explicit Zip_TreeView_Carrier(QWidget *parent = nullptr);
    virtual void setupTar(const QFileInfo &info) override;
    virtual void clear() override;
    void load(QSettings *settings, QString Token);
    void save(QSettings *settings, QString Token);
    ~Zip_TreeView_Carrier() override;
    void update_statusBar();
signals:
    void loadingFinished(bool success);
private:
    virtual void wheelEvent(QWheelEvent *event) override;
    virtual void resizeEvent(QResizeEvent *event) override;
private:
    QLineEdit *m_searchEdit = new No_Style_LineEdit(this);
    QAction *m_searchImgAction = new QAction(QIcon(":/base/search.svg"), QString(), this);
    QAction *m_searchDelAction = new QAction(QIcon(":/base/del.svg"), QString(), this);
    QPushButton *flat_search_button = new Trans_PushButton(tr("平铺搜索"), "平铺搜索", this->metaObject()->className(), this);
    QPushButton *deeply_search_button = new Trans_PushButton(tr("深层搜索"), "深层搜索", this->metaObject()->className(), this);
private:
    Zip_TreeView *m_zip_treeview = new Zip_TreeView(this, m_searchEdit, flat_search_button, deeply_search_button);
private:
    bool m_buttonSearchMode = false;

};

#endif // ZIP_TREEVIEW_H
