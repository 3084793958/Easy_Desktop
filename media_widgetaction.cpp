#include "media_widgetaction.h"
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/single_int64_dialog.h"
#include "core/dialog/time_dialog.h"
#include "core/style/menustyle.h"

Media_WidgetAction_Button::Media_WidgetAction_Button(QWidget *parent)
    : QPushButton(parent)
{
    setFlat(true);
    setAttribute(Qt::WA_Hover, true);
    m_text_color = QApplication::palette().color(QPalette::ButtonText);
}
void Media_WidgetAction_Button::setTextColor(const QColor &color)
{
    m_text_color = color;
    update();
}
void Media_WidgetAction_Button::paintEvent(QPaintEvent *event)
{
    (void)event;
    QPainter painter(this);
    QColor text_color = m_text_color;
    if (underMouse())
    {
        text_color = QApplication::palette().color(QPalette::Highlight);
    }
    painter.setPen(text_color);
    painter.setFont(MenuStyle::instance()->textFont());
    painter.drawText(rect(), Qt::AlignCenter, text());
}
bool Media_WidgetAction_Button::event(QEvent *e)
{
    if (e->type() == QEvent::HoverEnter || e->type() == QEvent::HoverLeave)
    {
        update();
    }
    return QPushButton::event(e);
}
QString Media_WidgetAction::formatMs(qint64 ms)
{
    qint64 total_seconds = ms / 1000;
    //qint64 millis = ms % 1000; //不使用ms,因为设计中只有mm::ss
    qint64 m = total_seconds / 60;
    qint64 s = total_seconds % 60;
    return QString("%1:%2")
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}
Media_WidgetAction::Media_WidgetAction(QWidget *parent)
    : QWidgetAction(parent)
{
    sliderbox->setContentsMargins(5, 5, 5, 5);
    sliderbox->setSpacing(0);
    QHBoxLayout *volume_row = new QHBoxLayout();
    volume_row->setContentsMargins(0, 0, 0, 0);
    volume_row->setSpacing(0);
    volume_row->addWidget(setvolume);
    volume_row->addWidget(set_volume_main);
    sliderbox->addLayout(volume_row);
    QHBoxLayout *time_row = new QHBoxLayout();
    time_row->setContentsMargins(0, 0, 0, 0);
    time_row->setSpacing(0);
    time_row->addWidget(setmusic_time);
    time_row->addWidget(set_music_time_main);
    sliderbox->addLayout(time_row);
    QHBoxLayout *speed_row = new QHBoxLayout();
    speed_row->setContentsMargins(0, 0, 0, 0);
    speed_row->setSpacing(0);
    speed_row->addWidget(setmusic_speed);
    speed_row->addWidget(set_music_speed_main);
    sliderbox->addLayout(speed_row);
    QHBoxLayout *pitch_row = new QHBoxLayout();
    pitch_row->setContentsMargins(0, 0, 0, 0);
    pitch_row->setSpacing(0);
    pitch_row->addWidget(setmusic_pitch);
    pitch_row->addWidget(set_music_pitch_main);
    sliderbox->addLayout(pitch_row);
    setvolume->setText(tr("设置音量\n100%"));
    setmusic_time->setText(tr("进度条\n00:00"));
    setmusic_speed->setText(tr("速度\n100%"));
    setmusic_pitch->setText(tr("音调\n100%"));
    set_volume_main->setMinimum(0);
    set_volume_main->setMaximum(300);
    set_volume_main->setSingleStep(10);
    set_volume_main->setValue(100);
    set_volume_main->setTickPosition(QSlider::TicksBelow);
    set_volume_main->setTickInterval(10);
    connect(set_volume_main, &QSlider::valueChanged, this, &Media_WidgetAction::music_value_volume);
    set_music_time_main->setMinimum(0);
    set_music_time_main->setMaximum(100);
    set_music_time_main->setSingleStep(10);
    set_music_time_main->setValue(0);
    set_music_time_main->setTickPosition(QSlider::TicksBelow);
    set_music_time_main->setTickInterval(10);
    connect(set_music_time_main, &QSlider::sliderPressed, this, [=]
    {
        position_changing = true;
    });
    connect(set_music_time_main, &QSlider::sliderReleased, this, [=]
    {
        position_changing = false;
        if (!updating)
        {
            emit change_signals_P(set_music_time_main->value());
        }
    });
    set_music_speed_main->setMinimum(10);
    set_music_speed_main->setMaximum(300);
    set_music_speed_main->setSingleStep(10);
    set_music_speed_main->setValue(100);
    set_music_speed_main->setTickPosition(QSlider::TicksBelow);
    set_music_speed_main->setTickInterval(10);
    connect(set_music_speed_main, &QSlider::valueChanged, this, &Media_WidgetAction::music_value_speed);
    set_music_pitch_main->setMinimum(10);
    set_music_pitch_main->setMaximum(300);
    set_music_pitch_main->setSingleStep(10);
    set_music_pitch_main->setValue(100);
    set_music_pitch_main->setTickPosition(QSlider::TicksBelow);
    set_music_pitch_main->setTickInterval(10);
    connect(set_music_pitch_main, &QSlider::valueChanged, this, &Media_WidgetAction::music_value_pitch);
    connect(setvolume, &QPushButton::clicked, this, &Media_WidgetAction::on_volume_clicked);
    connect(setmusic_time, &QPushButton::clicked, this, &Media_WidgetAction::on_time_clicked);
    connect(setmusic_speed, &QPushButton::clicked, this, &Media_WidgetAction::on_speed_clicked);
    connect(setmusic_pitch, &QPushButton::clicked, this, &Media_WidgetAction::on_pitch_clicked);
}
QWidget *Media_WidgetAction::createWidget(QWidget *parent)
{
    QWidget *resultWidget = new QWidget(parent);
    resultWidget->setLayout(sliderbox);
    resultWidget->setFixedSize(230, 170);
    return resultWidget;
}
void Media_WidgetAction::music_value_volume(int value)
{
    if (updating)
    {
        return;
    }
    setvolume->setText(tr("设置音量\n") + QString("%1%").arg(value));
    emit change_signals_V(value);
}
void Media_WidgetAction::music_value_speed(int value)
{
    if (updating)
    {
        return;
    }
    setmusic_speed->setText(tr("速度\n") + QString("%1%").arg(value));
    emit change_signals_S(value);
}
void Media_WidgetAction::music_value_pitch(int value)
{
    if (updating)
    {
        return;
    }
    setmusic_pitch->setText(tr("音调\n") + QString("%1%").arg(value));
    emit change_signals_Pitch(value);
}
void Media_WidgetAction::on_volume_clicked()
{
    int cur = set_volume_main->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置音量", "设置音量", "音量 (0~300):", staticMetaObject.className()},
        {tr("设置音量"), tr("设置音量"), tr("音量 (0~300):")},
        {0, cur, 10, 300},
        [this](int v)
        {
            set_volume_main->setValue(v);
        },
        nullptr);
}
void Media_WidgetAction::on_time_clicked()
{
    if (setmusic_time->text().contains(":"))
    {
        Time_Dialog::showDialog(nullptr,
            {"设置进度", "设置进度条", "设置进度:", staticMetaObject.className()},
            {tr("设置进度"), tr("设置进度条"), tr("设置进度:")},
            {0, dialog_using_position, dialog_using_duration},
            [this](qint64 ms)
            {
                if (dialog_using_duration == 0)
                {
                    set_second(0, tr("无意义"));
                }
                int value = static_cast<int>(ms / dialog_using_duration);
                set_second(value, formatMs(ms));
                emit change_signals_P_qint64(ms);
            },
            nullptr);
    }
    else
    {
        Single_Int64_Dialog::showDialog(nullptr,
            {"设置帧", "设置帧", "帧 (%1):", staticMetaObject.className()},
            {tr("设置帧"), tr("设置帧"), tr("帧 (%1):")},
            {0, dialog_using_position, 1, dialog_using_duration},
            [this](int v)
            {
                if (dialog_using_duration == 0)
                {
                    set_second(0, tr("无意义"));
                }
                set_second(v, QString("%1/%2").arg(v).arg(dialog_using_duration));
                emit change_signals_P_qint64(static_cast<qint64>(v));
            },
            nullptr,
            {"", "", QString("0~%1").arg(dialog_using_duration)});
    }
}
void Media_WidgetAction::on_speed_clicked()
{
    int cur = set_music_speed_main->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置速度", "设置速度", "速度 (10~300):", staticMetaObject.className()},
        {tr("设置速度"), tr("设置速度"), tr("速度 (10~300):")},
        {10, cur, 10, 300},
        [this](int v)
        {
            set_music_speed_main->setValue(v);
        },
        nullptr);
}
void Media_WidgetAction::on_pitch_clicked()
{
    int cur = set_music_pitch_main->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置音调", "设置音调", "音调 (10~300):", staticMetaObject.className()},
        {tr("设置音调"), tr("设置音调"), tr("音调 (10~300):")},
        {10, cur, 10, 300},
        [this](int v)
        {
            set_music_pitch_main->setValue(v);
        },
        nullptr);
}
void Media_WidgetAction::set_value(int m_volume, int m_speed)
{
    updating = true;
    setvolume->setText(tr("设置音量\n") + QString("%1%").arg(m_volume));
    set_volume_main->setValue(m_volume);
    setmusic_speed->setText(tr("速度\n") + QString("%1%").arg(m_speed));
    set_music_speed_main->setValue(m_speed);
    updating = false;
}
void Media_WidgetAction::set_second(int value, QString text)
{
    setmusic_time->setText(tr("进度条\n") + QString("%1").arg(text));
    if (!position_changing)
    {
        set_music_time_main->setValue(value);
    }
}
void Media_WidgetAction::save(QSettings *settings)
{
    settings->beginGroup("Media_Slider");
    if (set_volume_main->value() != 100) settings->setValue("Volume", set_volume_main->value());
    if (set_music_time_main->value() != 0) settings->setValue("music_time", set_music_time_main->value());
    if (set_music_speed_main->value() != 100) settings->setValue("music_speed", set_music_speed_main->value());
    if (set_music_pitch_main->value() != set_music_speed_main->value()) settings->setValue("music_pitch", set_music_pitch_main->value());
    settings->endGroup();
}
void Media_WidgetAction::load(QSettings *settings)
{
    settings->beginGroup("Media_Slider");
    int volume_value = settings->value("Volume", 100).toInt();
    int music_time_value = settings->value("music_time", 0).toInt();
    int music_speed_value = settings->value("music_speed", 100).toInt();
    int music_pitch_value = settings->value("music_pitch", music_speed_value).toInt();
    settings->endGroup();
    music_value_volume(volume_value);
    music_value_speed(music_speed_value);
    music_value_pitch(music_pitch_value);
    set_second(music_time_value, formatMs(static_cast<qint64>(music_time_value) * 1000));
    set_volume_main->setValue(volume_value);
    set_music_time_main->setValue(music_time_value);
    set_music_speed_main->setValue(music_speed_value);
    set_music_pitch_main->setValue(music_pitch_value);
    emit change_signals_V(volume_value);
    emit change_signals_P(set_music_time_main->value());
    emit change_signals_S(music_speed_value);
    emit change_signals_Pitch(music_pitch_value);
}
void Media_WidgetAction::slider_set_volume(int value)
{
    set_volume_main->setValue(value);
    emit change_signals_V(set_volume_main->value());
    music_value_volume(value);
}
void Media_WidgetAction::slider_set_position(int value)
{
    set_music_time_main->setValue(value);
    emit change_signals_P(set_music_time_main->value());
    set_second(set_music_time_main->value(), formatMs(static_cast<qint64>(value) * 1000));
}
void Media_WidgetAction::slider_set_speed(int value)
{
    set_music_speed_main->setValue(value);
    emit change_signals_S(set_music_speed_main->value());
    music_value_speed(value);
}
void Media_WidgetAction::slider_set_pitch(int value)
{
    set_music_pitch_main->setValue(value);
    emit change_signals_Pitch(set_music_pitch_main->value());
    music_value_pitch(value);
}
void Media_WidgetAction::slider_set_position_qint64(qint64 value)
{
    emit change_signals_P_qint64(value);//交给控制器处理,毕竟duration在他手上
}
void Media_WidgetAction::set_color(QColor color)
{
    setvolume->setTextColor(color);
    setmusic_time->setTextColor(color);
    setmusic_speed->setTextColor(color);
    setmusic_pitch->setTextColor(color);
}
void Media_WidgetAction::set_dialog_using_qint64(qint64 m_dialog_using_position, qint64 m_dialog_using_duration)
{
    dialog_using_position = m_dialog_using_position;
    dialog_using_duration = m_dialog_using_duration;
}
