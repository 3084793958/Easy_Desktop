#ifndef PLUGIN_WIDGET_H
#define PLUGIN_WIDGET_H
#include <QPluginLoader>
#include <QCoreApplication>
#include "basic_widget.h"

#include "interfaces/easy_desktop_class.h"

#include <QTimer>
#include <QPointer>

class PluginsItemInterface;
class PluginsItemInterface_V_2_0_0;
class PluginController;
class PluginController_V_2_0_0;
class Plugin_Widget;

class Plugin_Root : public QObject
{
    Q_OBJECT
public:
    explicit Plugin_Root(QWidget *parent);
    ~Plugin_Root();
    void close_plugin(bool force_remove = false);
    void set_now_page(int *m_now_page);
    void set_desktop_number(int *m_desktop_number);
    void set_basic_list(QList<QWidget *> *m_basic_list);
    void set_root_pos(QPoint pos);
    void call_update_plugin_carrier();
    void load_plugin(QString filepath);
    void unload_plugin();
    void save(QSettings *settings);
    void load(QSettings *settings);
    void disable_plugin_update();
    void click_call();
    void update_plugin();
    void update_plugin(PluginsItemInterface * const itemInter, const QString &itemKey);
    PluginsItemInterface *get_interface();
    bool isV_2_0_0_Plugin();

    void update_plugin(PluginsItemInterface_V_2_0_0 * const itemInter, const QString &itemKey);
    PluginsItemInterface_V_2_0_0 *get_interface_V_2_0_0();

    bool is_Ext_plugin();
    bool is_dde_dock_plugin();
    static bool is_tray_plugin_name(const QString &name);
    bool is_tray_plugin();
    QList<Plugin_Root *> *plugin_root_list;
    static bool Contains_Ext_Plugin(QString Ext_name, QString plugin_controller_name);
    QWidget *get_desktop_parent() const;
public:
    QString plugin_path = "";
    bool tips_always_show = false;
    bool popup_always_show = false;
    bool tips_always_follow = false;
    bool popup_always_follow = false;
    bool plugin_disabled = false;
    bool will_fully_remove = false;
    QString style_sheet = "";
    QString plugin_itemKey= "";
    bool has_been_closed = false;
    int plugin_position = 0;
    P_Sender *update_sender = new P_Sender(this, false, false);
    P_Sender *send_data_sender = new P_Sender(this, false, false);
private:
    QWidget *desktop_parent = nullptr;
    int *now_page = nullptr;
    int *desktop_number = nullptr;
    QList<QWidget *> *basic_list = nullptr;
    QPoint root_pos;
    QPluginLoader *plugin_loader = new QPluginLoader(this);
    PluginController *plugin_controller = nullptr;

    PluginController_V_2_0_0 *plugin_controller_V_2_0_0 = nullptr;

public:
    QPointer<class Plugin_Item_Widget> item_carrier;
    QPointer<class Plugin_Widget> tips_carrier;
    QPointer<class Plugin_Widget> popup_carrier;
    QWidget *item_widget = nullptr;
    QWidget *tips_widget = nullptr;
    QWidget *popup_widget = nullptr;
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
private:
    QColor  *theme_color                    = nullptr;
    QColor  *theme_background_color         = nullptr;
    QColor  *theme_text_color               = nullptr;
    QColor  *select_text_color              = nullptr;
    QColor  *disabled_text_color            = nullptr;
    QString *checked_icon_path              = nullptr;
    QString *checked_and_selected_icon_path = nullptr;
    int     *radius                         = nullptr;
    int     *icon_size                      = nullptr;
    QColor  *separator_color                = nullptr;
    int     *min_width                      = nullptr;
    int     *on_blurring_type               = nullptr;
    QFont   *text_font                      = nullptr;
    QColor  *menu_outline_color             = nullptr;
    int     *menu_outline_width             = nullptr;
    int     *blur_radius                    = nullptr;
    QColor  *highlight_color                = nullptr;
private:
    P_Sender *loader_seek_sender = new P_Sender(this, true, false);
    P_Sender *loader_recive_sender = new P_Sender(this, false, true);
};

class Plugin_Widget : public Basic_Widget
{
    Q_OBJECT
public:
    explicit Plugin_Widget(QWidget *parent, Plugin_Root *plugin_root, int m_carrier_type);
    virtual void P_save(QSettings *settings, QString Token);
    virtual void p_load(QSettings *settings, QString Token);
    int plugin_carrier_type = 0;
    QWidget *carrier = new QWidget(this->get_self());
    QWidget *save_ptr = nullptr;
    int distance_width = 10;
    int distance_height = 10;
    int delta_x = 0;
    int delta_y = 0;
    void set_widget(QWidget *ptr);
    void remove_widget();
    void plugin_set_size(PluginsItemInterface *const itemInter);
    void plugin_carrier_update(PluginsItemInterface * const itemInter);
    void plugin_carrier_sending_data(PluginsItemInterface * const itemInter);

    void plugin_set_size(PluginsItemInterface_V_2_0_0 *const itemInter);
    void plugin_carrier_update(PluginsItemInterface_V_2_0_0 * const itemInter);
    void plugin_carrier_sending_data(PluginsItemInterface_V_2_0_0 * const itemInter);

    void plugin_set_size();
    void call_to_show();
    bool is_tray_plugin();
    void sync_tray_top_window_position();
    virtual void context_menu_event(QAction *know_what);
    P_Sender *carrier_action_sender = new P_Sender(this);
    P_Sender *plugin_action_sender = nullptr;
    QAction *plugin_menu_ptr = nullptr;
public:
    QMenu *menu = new Trans_Menu(tr("载体菜单"), "载体菜单", this->metaObject()->className(), this);
protected:
    QAction *set_distance_action = new Trans_Action(tr("设置间距"), "设置间距", this->metaObject()->className(), this);
    QAction *set_delta_action = new Trans_Action(tr("设置偏移"), "设置偏移", this->metaObject()->className(), this);
    virtual void contextMenuEvent(QContextMenuEvent *event);
    virtual void wheelEvent(QWheelEvent *event);
    //music-island补丁
    virtual void enterEvent(QEvent *event);
    virtual void leaveEvent(QEvent *event);
    //music-island补丁

    /// pluginGetCarrierQMenu 只应被调用一次 (插件把 carrier menu 缓存下来,
    /// 之后通过 carrier_action_sender 响应事件). 重复调用会让插件把
    /// 同一个 submenu 反复 addMenu 到 carrier 菜单里, 导致 Qt 内部
    /// QWidget::insertAction 断言失败 (qFatal → abort).
    /// Plugin_Root::load() 里由于 load_plugin / plugin_position_gui_update /
    /// update_plugin 三个入口都会走 plugin_carrier_sending_data, 必须做一次性保护.
    bool m_carrier_qmenu_initialized = false;

    Plugin_Root *root = nullptr;
};
class Plugin_Item_Widget : public Plugin_Widget
{
    Q_OBJECT
public:
    explicit Plugin_Item_Widget(QWidget *parent, Plugin_Root *plugin_root);
    ~Plugin_Item_Widget() override;
    virtual void P_save(QSettings *settings, QString Token) override;
    virtual void p_load(QSettings *settings, QString Token) override;
    void set_extra_menu(QString data);
    void parseMenuItemsArray(QMenu *parentMenu, const QJsonArray &itemsArray, bool checkableMenu, bool singleCheck);
    void parseMenuItemsArray(const QJsonArray &itemsArray, bool checkableMenu, bool singleCheck);
    void plugin_position_gui_update();
    void update_follow_carriers();
    void context_menu_event(QAction *know_what) override;
signals:
    void Released();
    void Hover();
    void Hover_end();
    void Call_X11_Raise();
    void extra_menu_call(QString menuId, bool checked);
    void real_close_event();
private:
    QAction *set_plugin_path_action = new Trans_Action(tr("设置插件路径"), "设置插件路径", this->metaObject()->className(), this);

    QMenu *plugin_windows_control_menu = new Trans_Menu(tr("窗口控制"), "窗口控制", this->metaObject()->className(), this);
    QAction *tips_always_show_action = new Trans_Action(tr("tips窗口永久显示"), "tips窗口永久显示", this->metaObject()->className(), this);
    QAction *popup_always_show_action = new Trans_Action(tr("popup窗口永久显示"), "popup窗口永久显示", this->metaObject()->className(), this);
    QAction *force_tips_follow_action = new Trans_Action(tr("强制tips窗口跟随"), "强制tips窗口跟随", this->metaObject()->className(), this);
    QAction *force_popup_follow_action = new Trans_Action(tr("强制popup窗口跟随"), "强制popup窗口跟随", this->metaObject()->className(), this);

    QAction *disable_plugin_action = new Trans_Action(tr("禁用插件"), "禁用插件", this->metaObject()->className(), this);
    QAction *follow_plugin_show_action = new Trans_Action(tr("插件指导窗口大小"), "插件指导窗口大小", this->metaObject()->className(), this);
    QAction *update_plugin_action = new Trans_Action(tr("强制更新插件"), "强制更新插件", this->metaObject()->className(), this);
    QAction *only_hide_widget_action = new Trans_Action(tr("移除插件"), "移除插件", this->metaObject()->className(), this);
    QMenu *set_plugin_position = new Trans_Menu(tr("设置插件位置"), "设置插件位置", this->metaObject()->className(), this);
    QAction *set_top_position = new Trans_Action(tr("Top"), "Top", this->metaObject()->className(), this);
    QAction *set_right_position = new Trans_Action(tr("Right"), "Right", this->metaObject()->className(), this);
    QAction *set_bottom_position = new Trans_Action(tr("Bottom"), "Bottom", this->metaObject()->className(), this);
    QAction *set_left_position = new Trans_Action(tr("Left"), "Left", this->metaObject()->className(), this);
public:
    QMenu *plugin_extra_context_menu = new QMenu(this);
private:
    QTimer *hover_timer = new QTimer(this);
    QPoint press_event_point = QPoint(0, 0);
    bool mouse_in = false;
    bool use_plugin_context = false;
    bool mouse_pressed = true;
    char m_padding2[5];//配位
    void contextMenuEvent(QContextMenuEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
};
#endif // PLUGIN_WIDGET_H
