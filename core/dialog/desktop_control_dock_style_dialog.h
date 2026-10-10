#ifndef DESKTOP_CONTROL_DOCK_STYLE_DIALOG_H
#define DESKTOP_CONTROL_DOCK_STYLE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <functional>

class Desktop_Control_Dock_Style_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Desktop_Control_Dock_Style_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &bg_color,
        QColor &button_color,
        QColor &button_pressed_color,
        QColor &button_hover_color,
        int &window_radius,
        int &button_radius,
        int &button_length,
        int &button_space,
        std::function<void(QColor, QColor, QColor, QColor, int, int, int, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    QColor m_bg_color = QColor(0, 0, 0, 75);
    QColor m_button_color = QColor(255, 255, 255, 150);
    QColor m_button_pressed_color = QColor(255, 255, 255, 200);
    QColor m_button_hover_color = QColor(255, 255, 255, 150);

    int m_window_radius = 10;
    int m_button_radius = 5;
    int m_button_length = 50;
    int m_button_space = 20;

    QPushButton *m_bgColorBtn = nullptr;
    QPushButton *m_buttonColorBtn = nullptr;
    QPushButton *m_buttonPressedColorBtn = nullptr;
    QPushButton *m_buttonHoverColorBtn = nullptr;

    QSpinBox *m_windowRadiusSpin = nullptr;
    QSpinBox *m_buttonRadiusSpin = nullptr;
    QSpinBox *m_buttonLengthSpin = nullptr;
    QSpinBox *m_buttonSpaceSpin = nullptr;

    QLabel *m_bgLabel = nullptr;
    QLabel *m_buttonLabel = nullptr;
    QLabel *m_buttonPressedLabel = nullptr;
    QLabel *m_buttonHoverLabel = nullptr;
    QLabel *m_windowRadiusLabel = nullptr;
    QLabel *m_buttonRadiusLabel = nullptr;
    QLabel *m_buttonLengthLabel = nullptr;
    QLabel *m_buttonSpaceLabel = nullptr;
};

#endif // DESKTOP_CONTROL_DOCK_STYLE_DIALOG_H
