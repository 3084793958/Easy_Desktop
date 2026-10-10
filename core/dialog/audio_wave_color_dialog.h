#ifndef AUDIO_WAVE_COLOR_DIALOG_H
#define AUDIO_WAVE_COLOR_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QLabel>
#include <functional>

class Audio_Wave_Color_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Audio_Wave_Color_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &line1_color,
        QColor &line2_color,
        QColor &line3_color,
        QColor &line4_color,
        bool use_peaks,
        std::function<void(QColor, QColor, QColor, QColor)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);
    void updatePeakLabels();

    QColor m_line1_color = QColor(255, 0, 0, 255);
    QColor m_line2_color = QColor(0, 0, 255, 255);
    QColor m_line3_color = QColor(255, 176, 176, 255);
    QColor m_line4_color = QColor(72, 226, 237, 255);
    bool m_use_peaks = false;

    QPushButton *m_line1ColorBtn = nullptr;
    QPushButton *m_line2ColorBtn = nullptr;
    QPushButton *m_line3ColorBtn = nullptr;
    QPushButton *m_line4ColorBtn = nullptr;
    QWidget *m_valleyContainer = nullptr;

    QLabel *m_line1Label = nullptr;
    QLabel *m_line2Label = nullptr;
    QLabel *m_line3Label = nullptr;
    QLabel *m_line4Label = nullptr;
};

#endif // AUDIO_WAVE_COLOR_DIALOG_H
