#ifndef MEDIA_WIDGETACTION_H
#define MEDIA_WIDGETACTION_H
#include "interfaces/media-widget-action/media_widgetaction_interface.h"
#include <QWidgetAction>
#include <QSettings>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSlider>
#include <QPushButton>
#include <QPainter>
#include <QPaintEvent>
#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QEvent>

class Media_WidgetAction_Button : public QPushButton
{
    Q_OBJECT
public:
    explicit Media_WidgetAction_Button(QWidget *parent = nullptr);
    void setTextColor(const QColor &color);
protected:
    virtual void paintEvent(QPaintEvent *event) override;
    virtual bool event(QEvent *e) override;
private:
    QColor m_text_color;
};

class Media_WidgetAction : public QWidgetAction, public Media_WidgetAction_Interface, public Media_WidgetAction_Interface_V_0_0_2
{
    Q_OBJECT
public:
    explicit Media_WidgetAction(QWidget *parent);
    virtual void set_value(int m_volume, int m_speed) override;
    virtual void set_second(int value, QString text) override;
    void save(QSettings *settings);
    void load(QSettings *settings);
    virtual void slider_set_volume(int value) override;
    virtual void slider_set_position(int value) override;
    virtual void slider_set_speed(int value) override;
    void slider_set_pitch(int value) override;
    void slider_set_position_qint64(qint64 value) override;
    virtual void set_color(QColor color) override;
    void set_dialog_using_qint64(qint64 m_dialog_using_position, qint64 m_dialog_using_duration) override;
signals:
    void change_signals_V(int m_volume);
    void change_signals_P(int m_Position);
    void change_signals_P_qint64(qint64 m_Position);
    void change_signals_S(int m_speed);
    void change_signals_Pitch(int m_pitch);
protected:
    virtual QWidget *createWidget(QWidget *parent) override;
private:
    static QString formatMs(qint64 ms);
    bool updating = false;
    bool position_changing = false;
    QVBoxLayout *sliderbox = new QVBoxLayout();
    Media_WidgetAction_Button *setvolume = new Media_WidgetAction_Button();
    QSlider *set_volume_main = new QSlider(Qt::Horizontal);
    Media_WidgetAction_Button *setmusic_time = new Media_WidgetAction_Button();
    QSlider *set_music_time_main = new QSlider(Qt::Horizontal);
    Media_WidgetAction_Button *setmusic_speed = new Media_WidgetAction_Button();
    QSlider *set_music_speed_main = new QSlider(Qt::Horizontal);
    Media_WidgetAction_Button *setmusic_pitch = new Media_WidgetAction_Button();
    QSlider *set_music_pitch_main = new QSlider(Qt::Horizontal);
private slots:
    void music_value_volume(int value);
    void music_value_speed(int value);
    void music_value_pitch(int value);
    void on_volume_clicked();
    void on_time_clicked();
    void on_speed_clicked();
    void on_pitch_clicked();
public:
    qint64 dialog_using_position = 0;
    qint64 dialog_using_duration = 1;
};

#endif // MEDIA_WIDGETACTION_H
