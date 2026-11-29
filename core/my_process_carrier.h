#ifndef MY_PROCESS_CARRIER_H
#define MY_PROCESS_CARRIER_H

class Process_Widget;

#include "basic_widget.h"
#include "file_widget.h"
#include "core/select/select_container.h"
#include "core/select/select_signal.h"
#include "core/carrier_geometry/carrier_geometry_host.h"
#include "core/carrier_geometry/carrier_geometry_plugin_root.h"
#include <QRubberBand>
#include <QTimer>
#include <QWheelEvent>
struct File_Widget_CreateData
{
    QString filePath;
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    bool showCloseBtn = true;
    File_Widget_CreateData(QString filePath, int x, int y, int w, int h, bool showCloseBtn);
};
enum class Control_Dock_Pos
{
    Top = 0,
    Bottom = 1,
    Left = 2,
    Right = 3
};

typedef QPair<QList<Process_Widget *>, Process_Widget *> Moving_Process_Widget;

class Page_Dock_Button : public QPushButton
{
    Q_OBJECT
public:
    explicit Page_Dock_Button(QWidget *parent);
    void set_Number(int number);
    void set_Now_Page(int *m_now_page);
    void Update_Button();
    void Set_Dock_Pos(Control_Dock_Pos *m_control_dock_pos);
    void Update_Color_style();
private:
    int Button_Number;
    int *now_page;
    Control_Dock_Pos *control_dock_pos = nullptr;
};
class Page_Control_Dock : public QWidget
{
    Q_OBJECT
public:
    explicit Page_Control_Dock(QWidget *parent);
    void Update_Widget();
    void Set_Desktop_Number(int *number);
    void Set_Now_page(int *m_now_page);
    void Changed_Signals();
    void Set_Dock_Pos(Control_Dock_Pos *m_control_dock_pos);
    void Update_Color_style();
    void save(QSettings *settings);
    void load(QSettings *settings);
signals:
    void pageChanged(int delta_page);
private:
    int *Desktop_NUmber;
    int *now_page;
    Control_Dock_Pos *control_dock_pos = nullptr;
    QList<Page_Dock_Button *> Dock_Button_List;
public:
    QColor button_color{255, 255, 255, 150};
    QColor button_pressed_color{255, 255, 255, 200};
    QColor button_hover_color{255, 255, 255, 150};

    int button_broder_radius = 5;
    int button_length = 50;
    int button_space = 20;
    char my_padding[4];
};

class My_Process_Carrier : public Basic_Widget, public Container
{
    Q_OBJECT
private:
    Control_Dock_Pos control_dock_pos = Control_Dock_Pos::Bottom;
public:
    using Drop_Files_Func = std::function<void(
            QWidget *parent_widget,
            const QStringList &filenames,
            QPoint pos_in_parent,
            int *config_page,
            int *config_number,
            QList<QWidget *> *config_list,
            int self_carrier_id)>;

    void set_drop_files_func(Drop_Files_Func func);

    explicit My_Process_Carrier(QWidget *parent);
    ~My_Process_Carrier() override;

    // Container 接口
    bool is_selected(Basic_Widget *widget) const override;
    void add_selected(Basic_Widget *widget) override;
    void remove_selected(Basic_Widget *widget) override;
    void clear_selected() override;
    int  container_id() const override;

    void before_delete() override;

    QWidget *container_widget() const override;
    bool take_in(Basic_Widget *widget, QPoint pos) override;
    bool take_out(Basic_Widget *widget) override;

    Carrier_Geometry_Host *container_geometry_host() const override;
    void rebind_widget_context(Basic_Widget *widget) override;

    // 页接口
    int page_count() const override;
    int current_page() const override;
    bool set_current_page(int page) override;
    QWidget *page_widget(int page) const override;
    QList<Basic_Widget *> direct_basic_widgets(int page) const override;
    int widget_page(Basic_Widget *widget) const override;
    bool owns_widget(Basic_Widget *widget) const override;

    void Update_Basic_Desktop();
    void desktop_Move_Update(int delta_move);
    QList<My_Process_Carrier *> *my_process_carrier_list;
    QList<File_Widget *> *file_widget_list;
    QList<Process_Widget *> *process_widget_list;
    Moving_Process_Widget *process_widget_p = nullptr;
    void save(QSettings *settings) override;
    void load(QSettings *settings) override;
    int save_index_number = 0;
    int self_carrier_id = -1;
    bool *m_allow_drop;
    QString *file_open_way_process = nullptr;
    QString *file_open_path_process = nullptr;
    QString *file_open_info_process = nullptr;
    QString *terminal_process = nullptr;

    Carrier_Geometry_Host *geometry_host = nullptr;
    Carrier_Geometry_Plugin_Root *geometry_plugin_root = nullptr;
private:
    QWidget *Basic_Carrier = new QWidget(this);
public:
    QList<QWidget *> carrier_widget_list;
    int carrier_now_page = 0;
    int carrier_page_number = 1;
private:
    int desktop_move_x = 0;
    QTimer *move_Timer = new QTimer(this);
    int run_time = 0;
    int timer_move_x = 0;
    Page_Control_Dock *control_Dock = new Page_Control_Dock(this->Basic_Carrier);
protected:
    QMenu *menu = new QMenu(this);
    QAction *create_process_widget_action = new Trans_Action(tr("新建进程按钮"), "新建进程按钮", this->metaObject()->className(), this);
    QAction *create_file_widget_action = new Trans_Action(tr("新建文件按钮"), "新建文件按钮", this->metaObject()->className(), this);
    QAction *get_process_widget_action = new Trans_Action(tr("载入按钮"), "载入按钮", this->metaObject()->className(), this);
    QMenu *load_file_action = new Trans_Menu(tr("载入文件(夹)"), "载入文件(夹)", this->metaObject()->className(), this);
    QAction *load_files = new Trans_Action(tr("载入文件"), "载入文件", this->metaObject()->className(), this);
    QAction *load_dir = new Trans_Action(tr("载入文件夹"), "载入文件夹", this->metaObject()->className(), this);
    QAction *create_carrier_action = new Trans_Action(tr("新建页"), "新建页", this->metaObject()->className(), this);
    QAction *delete_carrier_action = new Trans_Action(tr("删除页"), "删除页", this->metaObject()->className(), this);
    QMenu *set_control_dock_pos_menu = new Trans_Menu(tr("设置控制窗口方位"), "设置控制窗口方位", this->metaObject()->className(), this);
    QAction *set_to_top_action = new Trans_Action(tr("顶部"), "顶部", this->metaObject()->className(), this);
    QAction *set_to_bottom_action = new Trans_Action(tr("底部"), "底部", this->metaObject()->className(), this);
    QAction *set_to_left_action = new Trans_Action(tr("左侧"), "左侧", this->metaObject()->className(), this);
    QAction *set_to_right_action = new Trans_Action(tr("右侧"), "右侧", this->metaObject()->className(), this);
    QAction *set_control_style_action = new Trans_Action(tr("设置控制窗口外观"), "设置控制窗口外观", this->metaObject()->className(), this);
    QAction *inner_mouse_move_action = new Trans_Action(tr("内视口鼠标移动"), "内视口鼠标移动", this->metaObject()->className(), this);
    bool inner_mouse_move = true;

    QAction *load_geometry_plugin_action = new Trans_Action(tr("载入几何插件"), "载入几何插件", this->metaObject()->className(), this);
    QAction *unload_geometry_plugin_action = new Trans_Action(tr("移除几何插件"), "移除几何插件", this->metaObject()->className(), this);
    QAction *set_geometry_plugin_action = new Trans_Action(tr("设置几何插件"), "设置几何插件", this->metaObject()->className(), this);

    void context_solution(QAction *know_what, QPoint pos);
private:
    void Call_Timer_Move();
    void Timer_End();
    void contextMenuEvent(QContextMenuEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
private:
    QRubberBand *m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    QPoint origin_pos = QPoint();
    bool setup_rubber = false;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void box_select(QRect rect);
    bool is_box_mode() const;
public:
    QList<Basic_Widget *> selected_list = {};
    static QWidget *get_N_parentWidget(QWidget *ptr, int num);
protected:
    Drop_Files_Func drop_files_func = nullptr;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
};

#endif // MY_PROCESS_CARRIER_H
