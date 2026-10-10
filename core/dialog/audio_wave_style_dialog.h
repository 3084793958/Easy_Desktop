#ifndef AUDIO_WAVE_STYLE_DIALOG_H
#define AUDIO_WAVE_STYLE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QLabel>
#include <functional>

class Audio_Wave_Style_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Audio_Wave_Style_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &left_color,
        QColor &right_color,
        QColor &currentPos_color,
        QColor &bar_color,
        QColor &arrow_color,
        QColor &arrow_hover_color,
        std::function<void(QColor, QColor, QColor, QColor, QColor, QColor)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    QColor m_left_color = QColor(255, 176, 176, 255);
    QColor m_right_color = QColor(72, 226, 237, 255);
    QColor m_currentPos_color = QColor(255, 0, 0, 255);
    QColor m_bar_color = QColor(255, 255, 255, 50);
    QColor m_arrow_color = QColor(0, 0, 0, 255);
    QColor m_arrow_hover_color = QColor(0, 170, 255, 255);

    QPushButton *m_leftColorBtn = nullptr;
    QPushButton *m_rightColorBtn = nullptr;
    QPushButton *m_currentPosColorBtn = nullptr;
    QPushButton *m_barColorBtn = nullptr;
    QPushButton *m_arrowColorBtn = nullptr;
    QPushButton *m_arrowHoverColorBtn = nullptr;

    QLabel *m_leftLabel = nullptr;
    QLabel *m_rightLabel = nullptr;
    QLabel *m_currentPosLabel = nullptr;
    QLabel *m_barLabel = nullptr;
    QLabel *m_arrowLabel = nullptr;
    QLabel *m_arrowHoverLabel = nullptr;
};

#endif // AUDIO_WAVE_STYLE_DIALOG_H
