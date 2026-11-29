#ifndef PROCESS_WIDGET_H
#define PROCESS_WIDGET_H
#include "basic_widget.h"
#include "core/module/out_line_label.h"
#include <QMovie>
#include <QTimer>
#include "core/dialog/multilinetextinputdialog.h"
#include <QBuffer>
class Process_Widget : public Basic_Widget
{
    Q_OBJECT
public:
    explicit Process_Widget(QWidget *parent);
    ~Process_Widget() override;
    QList<Process_Widget *> *process_widget_list;
    void save(QSettings *settings) override;
    void load(QSettings *settings) override;
    void sig_setBackgroundColor(QList<QColor> colors) override;
    void sig_run() override;
signals:
    void Pressed();
    void move_To_Desktop_Sig();
    void set_to_Carrier_Sig();
    void clean_Moving_List();
public:
    QString process_string;
    QString running_path;
    int carrier_index = 0;
protected:
    QSize movie_size;
    QWidget *Carrier = new QWidget(this->get_self());
    QMovie *movie = new QMovie;
    Out_line_Label *process_name_label = new Out_line_Label(Carrier);
    bool is_file_widget = false;
    bool theme_image = false;
    QLabel *image_label = new QLabel(Carrier);
    QPushButton *just_show_image = new QPushButton(image_label);
    QString theme_name;
    double height_percent = 0.75;
protected:
    bool m_isRemote = false;
    QString m_remoteUrl;
    QByteArray m_remoteImageData;
    QBuffer *m_remoteImageBuffer = nullptr;
    bool m_remoteImageReady = false;
    int m_networkRequestId = 0;
    void clearRemoteImage();
private:
    bool left_mouse_on_press = false;
    bool moved = false;
    QColor press_color = QColor(255, 255, 255, 75);
    QColor hover_color = QColor(255, 255, 255, 75);
    QColor basic_color = QColor(255, 255, 255, 50);
protected:
    QMenu *menu = new QMenu(this);
    QAction *run_action = new Trans_Action(tr("运行"), "运行", this->metaObject()->className(), this);
    QMenu *setting_menu = new Trans_Menu(tr("设置"), "设置", this->metaObject()->className(), this);
    QAction *single_press_mode_action = new Trans_Action(tr("单击模式"), "单击模式", this->metaObject()->className(), this);
    QAction *set_image = new Trans_Action(tr("设置图像"), "设置图像", this->metaObject()->className(), this);
    QAction *reset_image = new Trans_Action(tr("还原图像"), "还原图像", this->metaObject()->className(), this);
    QAction *set_name = new Trans_Action(tr("设置名称"), "设置名称", this->metaObject()->className(), this);
    QAction *set_font = new Trans_Action(tr("设置字体"), "设置字体", this->metaObject()->className(), this);
    QAction *set_auto_resize = new Trans_Action(tr("自动缩放字体"), "自动缩放字体", this->metaObject()->className(), this);
    QAction *set_text_color = new Trans_Action(tr("设置文本颜色"), "设置文本颜色", this->metaObject()->className(), this);
    QMenu *name_out_line_menu = new Trans_Menu(tr("设置描边"), "设置描边", this->metaObject()->className(), this);
    QAction *set_out_line_width = new Trans_Action(tr("设置描边大小"), "设置描边大小", this->metaObject()->className(), this);
    QAction *set_out_line_color = new Trans_Action(tr("设置描边颜色"), "设置描边颜色", this->metaObject()->className(), this);
    QAction *set_height_percent = new Trans_Action(tr("设置图像高占比"), "设置图像高占比", this->metaObject()->className(), this);
    QAction *set_process = new Trans_Action(tr("设置进程信息"), "设置进程信息", this->metaObject()->className(), this);
    QAction *set_by_desktop = new Trans_Action(tr("通过.desktop设置"), "通过.desktop设置", this->metaObject()->className(), this);
    QAction *break_out = new Trans_Action(tr("移入/脱离"), "移入/脱离", this->metaObject()->className(), this);
    QAction *clean_break_out = new Trans_Action(tr("清空移入信号"), "清空移入信号", this->metaObject()->className(), this);
    QTimer *double_click_timer = new QTimer(this);
private:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
protected:
    void auto_set_font_size();
    QSize get_Image_Size(QString path);
    void context_solution(QAction *know_what);
    virtual void Extra_Pressed_Do();
    virtual void Set_Base_Icon();
    void loadRemoteImage(const QString &url);
    void applyRemoteImage();
protected:
    MultiLineTextInputDialog *m_text_dialog = new MultiLineTextInputDialog(nullptr);
    void background_changed() override;
    void open_appearance_dialog() override;
protected:
    virtual void on_image_set_by_user();
};
#endif // PROCESS_WIDGET_H
