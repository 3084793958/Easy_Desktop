#ifndef FILE_TREE_H
#define FILE_TREE_H
#include "basic_widget.h"
#include <QTreeView>
#include <QFileSystemModel>
#include <QResizeEvent>
#include "core/dialog/multilinetextinputdialog.h"
#include "core/module/previewfile/preview_file_widget.h"
#include "core/module/treeview/asyncfilesystemmodel.h"
#include "core/module/treeview/basic_my_proxymodel.h"
#include "core/module/treeview/view_wrapper.h"
#include "core/module/treeview/my_header_view.h"

#include "core/nostylecontrol/no_style_lineedit.h"

class File_Tree : public Basic_Widget
{
    Q_OBJECT
public:
    explicit File_Tree(QWidget *parent, bool m_use_TreeView);
    ~File_Tree() override;
    QList<File_Tree *> *file_tree_list;
    void save(QSettings *settings) override;
    void load(QSettings *settings) override;
    bool is_TreeView();

    void set_geometry_host(Carrier_Geometry_Host *host) override;
public:
    Preview_File_Widget *get_preview_file_widget() const { return preview_file_widget; }
    bool is_preview_action_checked() const { return preview_file_action->isChecked(); }
private:
    QMetaObject::Connection m_selectionChangedConn;
    QMetaObject::Connection m_currentChangedConn;
    void setupSelectionConnections(bool update_preview = true);
public:
    QString *file_open_way_process = nullptr;
    QString *file_open_path_process = nullptr;
    QString *file_open_info_process = nullptr;
    QString *terminal_process = nullptr;
    QString *compressor_process = nullptr;
    QString *compressor_zip_process = nullptr;
    QString *compressor_7z_process = nullptr;

    QString *compressor_extract_process = nullptr;
    QString *compressor_extract_here_process = nullptr;
    QString *compressor_extract_to_specifypath_process = nullptr;

    bool *m_allow_drop = nullptr;
    QString root_path = QDir::rootPath();
    void update_style(QColor  *m_theme_color,
                      QColor  *m_theme_background_color,
                      QColor  *m_theme_text_color,
                      QColor  *m_select_text_color,
                      QColor  *m_disabled_text_color,
                      QString *m_checked_icon_path,
                      QString *m_checked_and_selected_icon_path,
                      int     *m_radius,
                      int     *m_icon_size,
                      QColor  *m_separator_color,
                      int     *m_min_width,
                      int     *m_on_blurring_type,
                      QFont   *m_text_font,
                      QColor  *m_menu_outline_color,
                      int     *m_menu_outline_width,
                      int     *m_blur_radius,
                      QColor  *m_highlight_color);
protected:
    QModelIndex proposed_action_index;
    QColor hover_color = QColor(227, 242, 253, 255);
    QColor select_color = QColor(0, 170, 255, 255);

    QColor alternate_background_color = QColor(0, 0, 0, 15);

    int radius = 10;
    void set_tree_view_style();
    QWidget *carrier_widget = new QWidget(this->get_self());

    AsyncFileSystemModel *model = new AsyncFileSystemModel(this);
    View_Wrapper *treeView = new View_Wrapper(carrier_widget, &root_path, this, &hover_color, &select_color, &alternate_background_color, &radius, &proposed_action_index);
    My_ProxyModel *proxyModel = new My_ProxyModel(this, &root_path, treeView->backToPath, model);//这里不用慌,treeView已经初始化了,backToPath不会为空


    QPushButton *btnUp = new Trans_PushButton(tr("↑"), "↑", this->metaObject()->className(), carrier_widget);
    QPushButton *btnBack = new Trans_PushButton(tr("<"), "<", this->metaObject()->className(), carrier_widget);
    QPushButton *btnForward = new Trans_PushButton(tr(">"), ">", this->metaObject()->className(), carrier_widget);

    QPushButton *btnTreeView = new QPushButton(carrier_widget);
    QPushButton *btnTableView = new QPushButton(carrier_widget);

    QLineEdit *search_edit = new No_Style_LineEdit(carrier_widget);
    QPushButton *deeply_search_button = new Trans_PushButton(tr("深层搜索"), "深层搜索", this->metaObject()->className(), carrier_widget);
    QPushButton *flat_search_button = new Trans_PushButton(tr("平铺搜索"), "平铺搜索", this->metaObject()->className(), carrier_widget);
    QAction *search_img_action = new QAction(this);
    QAction *search_del_action = new QAction(this);
    QMenu *menu = new QMenu(this);

    QAction *open_it = new Trans_Action(tr("打开"), "打开", this->metaObject()->className(), this);
    QAction *open_way = new Trans_Action(tr("打开方式"), "打开方式", this->metaObject()->className(), this);
    QAction *open_path_way = new Trans_Action(tr("打开所在位置"), "打开所在位置", this->metaObject()->className(), this);

    QAction *open_in_Terminal_action = new Trans_Action(tr("在终端中打开"), "在终端中打开", this->metaObject()->className(), this);

    QMenu *compress_menu = new Trans_Menu(tr("归档功能"), "归档功能", this->metaObject()->className(), this);
    QAction *compressor_action = new Trans_Action(tr("压缩"), "压缩", this->metaObject()->className(), this);
    QAction *save_as_zip_action = new Trans_Action(tr("压缩到zip"), "压缩到zip", this->metaObject()->className(), this);
    QAction *save_as_7z_action = new Trans_Action(tr("压缩到7z"), "压缩到7z", this->metaObject()->className(), this);

    QAction *compressor_extract_action = new Trans_Action(tr("解压"), "解压", this->metaObject()->className(), this);
    QAction *extract_here_action = new Trans_Action(tr("解压到当前文件夹"), "解压到当前文件夹", this->metaObject()->className(), this);
    QAction *extract_to_specifypath_action = new Trans_Action(tr("解压到对应文件夹"), "解压到对应文件夹", this->metaObject()->className(), this);

    QMenu *create_menu = new Trans_Menu(tr("新建"), "新建", this->metaObject()->className(), this);
    QAction *create_new_file = new Trans_Action(tr("新建文件"), "新建文件", this->metaObject()->className(), this);
    QAction *create_new_folder = new Trans_Action(tr("新建文件夹"), "新建文件夹", this->metaObject()->className(), this);

    QMenu *control_menu = new Trans_Menu(tr("文件控制"), "文件控制", this->metaObject()->className(), this);
    QAction *set_as_path_way = new Trans_Action(tr("进入"), "进入", this->metaObject()->className(), this);
    QAction *set_parent_as_path_way = new Trans_Action(tr("返回上级"), "返回上级", this->metaObject()->className(), this);
    QAction *go_forward_action = new Trans_Action(tr("前进"), "前进", this->metaObject()->className(), this);
    QAction *go_back_action = new Trans_Action(tr("后退"), "后退", this->metaObject()->className(), this);
    QAction *show_hidden_action = new Trans_Action(tr("显示隐藏文件"), "显示隐藏文件", this->metaObject()->className(), this);
    QAction *preview_file_action = new Trans_Action(tr("显示预览窗口"), "显示预览窗口", this->metaObject()->className(), this);

    QAction *select_all_action = new Trans_Action(tr("全选"), "全选", this->metaObject()->className(), this);
    QAction *clean_selection_action = new Trans_Action(tr("清除选择"), "清除选择", this->metaObject()->className(), this);
    QAction *clean_history_action = new Trans_Action(tr("清除历史记录"), "清除历史记录", this->metaObject()->className(), this);
    QAction *refresh_action = new Trans_Action(tr("刷新"), "刷新", this->metaObject()->className(), this);

    QAction *cut_action = new Trans_Action(tr("剪切"), "剪切", this->metaObject()->className(), this);
    QAction *copy_action = new Trans_Action(tr("复制"), "复制", this->metaObject()->className(), this);
    QAction *paste_action = new Trans_Action(tr("粘贴"), "粘贴", this->metaObject()->className(), this);
    QAction *paste_as_links_action = new Trans_Action(tr("粘贴为链接"), "粘贴为链接", this->metaObject()->className(), this);
    QAction *rename_action = new Trans_Action(tr("重命名"), "重命名", this->metaObject()->className(), this);
    QAction *delete_action = new Trans_Action(tr("删除"), "删除", this->metaObject()->className(), this);
    QAction *show_info = new Trans_Action(tr("属性"), "属性", this->metaObject()->className(), this);

    QMenu *tree_setting = new Trans_Menu(tr("视图控制"), "视图控制", this->metaObject()->className(), this);
    QAction *single_press_mode_action = new Trans_Action(tr("单击模式"), "单击模式", this->metaObject()->className(), this);
    QAction *set_dir_path = new Trans_Action(tr("设置文件夹路径"), "设置文件夹路径", this->metaObject()->className(), this);

    QAction *set_show_status_bar = new Trans_Action(tr("显示状态栏"), "显示状态栏", this->metaObject()->className(), this);

    QMenu *sort_type_menu = new Trans_Menu(tr("排序方式"), "排序方式", this->metaObject()->className(), this);
    QAction *sort_type_name = new Trans_Action(tr("名称(顺)"), "名称(顺)", this->metaObject()->className(), this);
    QAction *sort_type_size = new Trans_Action(tr("大小(顺)"), "大小(顺)", this->metaObject()->className(), this);
    QAction *sort_type_file_type = new Trans_Action(tr("类型(顺)"), "类型(顺)", this->metaObject()->className(), this);
    QAction *sort_type_date = new Trans_Action(tr("日期(顺)"), "日期(顺)", this->metaObject()->className(), this);
    QAction *sort_type_name_Z = new Trans_Action(tr("名称(反)"), "名称(反)", this->metaObject()->className(), this);
    QAction *sort_type_size_Z = new Trans_Action(tr("大小(反)"), "大小(反)", this->metaObject()->className(), this);
    QAction *sort_type_file_type_Z = new Trans_Action(tr("类型(反)"), "类型(反)", this->metaObject()->className(), this);
    QAction *sort_type_date_Z = new Trans_Action(tr("日期(反)"), "日期(反)", this->metaObject()->className(), this);

    QAction *set_icon_size_action = new Trans_Action(tr("设置图标大小"), "设置图标大小", this->metaObject()->className(), this);
    QMenu *set_font_menu = new Trans_Menu(tr("设置字体"), "设置字体", this->metaObject()->className(), this);
    QAction *set_view_font_action = new Trans_Action(tr("视图字体"), "视图字体", this->metaObject()->className(), this);
    QAction *set_lineEdit_font_action = new Trans_Action(tr("搜索框字体"), "搜索框字体", this->metaObject()->className(), this);
    QAction *set_btn_font_action = new Trans_Action(tr("按钮字体"), "按钮字体", this->metaObject()->className(), this);
    QAction *set_header_font_action = new Trans_Action(tr("表头字体"), "表头字体", this->metaObject()->className(), this);
    QAction *set_statusBar_font_action = new Trans_Action(tr("状态栏字体"), "状态栏字体", this->metaObject()->className(), this);

    QAction *set_style_menu = new Trans_Action(tr("设置颜色与圆角"), "设置颜色与圆角", this->metaObject()->className(), this);


    //shortcut
    QAction *shortcut_enter = new QAction("打开", this);
    QAction *shortcut_copy_action = new QAction("复制", this);
    QAction *shortcut_cut_action = new QAction("剪切", this);
    QAction *shortcut_paste_action = new QAction("粘贴", this);
    QAction *shortcut_delete_action = new QAction("删除", this);
    QAction *shortcut_force_delete_action = new QAction("强制删除", this);
    QAction *shortcut_rename_action = new QAction("重命名", this);
    QAction *shortcut_find_action = new QAction("搜索", this);
    QAction *shortcut_show_info = new QAction("属性", this);
    QAction *shortcut_show_hidden_action = new QAction("显示隐藏文件", this);
    QAction *shortcut_refresh = new QAction("刷新", this);
    //shortcut
private:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void Pressed(bool from_key = false);
    void setSort(int column, Qt::SortOrder order);

    void setMenu();
    void setShortcut();
    void apply_fonts();
    void layout_widgets();

    struct HistoryItem
    {
        QString path;
        QString searchPattern;
    };

    void goToPath(const QString &newPath, bool isFlatSearch = false, const QString &searchPattern = QString());
    void goBack();
    void goForward();
    void updateNavButtons();
    void applyHistoryItem(const HistoryItem &item);

    QList<HistoryItem> m_history;//历史记录
    int m_historyIndex = -1;
public:
    void first_set_preview_pos();
private:
    MultiLineTextInputDialog *m_dialog = new MultiLineTextInputDialog(nullptr);
    QPointer<Preview_File_Widget> preview_file_widget;

    QStringList last_file_tree = {"null"};
private:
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

    void update_stylesheet();

    QFont m_lineEdit_font;
    QFont m_btn_font;
    QFont m_header_font;
    QFont m_statusBar_font;

private:
    bool use_treeView = true;
};

#endif // FILE_TREE_H
