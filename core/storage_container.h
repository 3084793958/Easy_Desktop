#ifndef STORAGE_CONTAINER_H
#define STORAGE_CONTAINER_H

#include "basic_widget.h"
#include "core/select/select_container.h"
#include "core/module/out_line_label.h"

#include <QColor>
#include <QPoint>
#include <QMovie>
#include <QBuffer>
#include <QPointer>
#include <QList>
#include <functional>

class Self_Carrier;
class QTimer;

// 收纳容器：持有一个内部 Self_Carrier，单击/双击收纳容器按钮即可显示/隐藏
// 内部 Self_Carrier 的父窗口是该页, 与 Basic_Widget 的 Preview_File_widget 设计一致
// 内部 Self_Carrier 生命周期与收纳容器相同, 关闭时仅隐藏
class Storage_Container : public Basic_Widget, public Container
{
    Q_OBJECT
public:
    using Configure_Carrier_Func = std::function<void(Storage_Container *, Self_Carrier *)>;

    explicit Storage_Container(QWidget *parent);
    ~Storage_Container() override;

    void set_configure_carrier_func(Configure_Carrier_Func func);
    void create_inner_carrier();
    Self_Carrier *inner_carrier() const;

    /// 由 Desktop_Main 在创建 Storage_Container 后设置.
    /// 析构时从该列表里移除自己, 防止 storage_container_list 里残留
    /// 悬空指针, 导致后续 save() 遍历时崩溃.
    QList<Storage_Container *> *my_storage_container_list = nullptr;

    bool is_open() const;
    void set_open(bool open);
    void toggle_open();

    void save(QSettings *settings) override;
    void load(QSettings *settings) override;

    void background_changed() override;
    void open_appearance_dialog() override;

    // Container 接口
    bool is_selected(Basic_Widget *widget) const override;
    void add_selected(Basic_Widget *widget) override;
    void remove_selected(Basic_Widget *widget) override;
    void clear_selected() override;
    int container_id() const override;

    QWidget *container_widget() const override;
    bool take_in(Basic_Widget *widget, QPoint global_pos) override;
    bool take_out(Basic_Widget *widget) override;

    int page_count() const override;
    int current_page() const override;
    bool set_current_page(int page) override;
    QWidget *page_widget(int page) const override;
    QList<Basic_Widget *> direct_basic_widgets(int page) const override;
    int widget_page(Basic_Widget *widget) const override;
    bool owns_widget(Basic_Widget *widget) const override;
    Carrier_Geometry_Host *container_geometry_host() const override;
    void rebind_widget_context(Basic_Widget *widget) override;

signals:
    void inner_carrier_created(Self_Carrier *carrier);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void apply_style();
    void init_ui();
    void context_solution(QAction *know_what);

    void clearRemoteImage();
    QSize get_Image_Size(QString path);
    void loadRemoteImage(const QString &url);
    void applyRemoteImage();
    void auto_set_font_size();

    QPointer<Self_Carrier> m_inner_carrier;
    Configure_Carrier_Func m_configure = nullptr;
    QTimer *m_double_click_timer = nullptr;
    QAction *single_press_mode_action = nullptr;
    bool m_hover = false;
    bool m_pressed = false;
    QPoint m_press_global_pos;
    int self_carrier_id = -1;

    QWidget *Carrier = nullptr;
    QMovie *movie = nullptr;
    Out_line_Label *process_name_label = nullptr;
    QLabel *image_label = nullptr;
    QPushButton *just_show_image = nullptr;
    QSize movie_size;
    bool theme_image = false;
    QString theme_name;
    double height_percent = 0.75;
    bool m_isRemote = false;
    QString m_remoteUrl;
    QByteArray m_remoteImageData;
    QBuffer *m_remoteImageBuffer = nullptr;
    bool m_remoteImageReady = false;
    int m_networkRequestId = 0;

    QAction *set_image_action = nullptr;
    QAction *reset_image_action = nullptr;
    QAction *set_name_action = nullptr;
    QAction *set_font_action = nullptr;
    QAction *set_auto_resize_action = nullptr;
    QAction *set_text_color_action = nullptr;
    QAction *set_out_line_width_action = nullptr;
    QAction *set_out_line_color_action = nullptr;
    QMenu *menu = nullptr;
    QColor m_basic_color = QColor(255, 255, 255, 50);
    QColor m_press_color = QColor(255, 255, 255, 75);
    QColor m_hover_color = QColor(255, 255, 255, 75);
};

#endif // STORAGE_CONTAINER_H
