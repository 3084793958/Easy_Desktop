#ifndef THREE_COLOR_WIDGET_APPEARANCE_DIALOG_H
#define THREE_COLOR_WIDGET_APPEARANCE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <functional>

// 三色外观设置对话框 (基础色 / 按下色 / 悬停色)
// 位置以 int 表示, 与 Basic_Widget::Button_Pos 枚举值一致:
//   0 = Top_Left, 1 = Top_Right, 2 = Bottom_Left, 3 = Bottom_Right
class Three_Color_Widget_Appearance_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Three_Color_Widget_Appearance_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        int &radius,
        QColor &basic_color,
        QColor &press_color,
        QColor &hover_color,
        bool &show_close_button,
        int &close_button_pos,
        bool &show_select_button,
        int &select_button_pos,
        std::function<void(int, QColor, QColor, QColor, bool, int, bool, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    int m_radius = 10;
    QColor m_basic_color = QColor(255, 255, 255, 50);
    QColor m_press_color = QColor(255, 255, 255, 75);
    QColor m_hover_color = QColor(255, 255, 255, 75);
    bool m_show_close_button = true;
    int m_close_button_pos = 1;
    bool m_show_select_button = true;
    int m_select_button_pos = 0;

    QSpinBox *m_radiusSpin = nullptr;
    QPushButton *m_basicColorBtn = nullptr;
    QPushButton *m_pressColorBtn = nullptr;
    QPushButton *m_hoverColorBtn = nullptr;
    QCheckBox *m_showCloseCheck = nullptr;
    QComboBox *m_closePosCombo = nullptr;
    QCheckBox *m_showSelectCheck = nullptr;
    QComboBox *m_selectPosCombo = nullptr;

    QLabel *m_radiusLabel = nullptr;
    QLabel *m_basicLabel = nullptr;
    QLabel *m_pressLabel = nullptr;
    QLabel *m_hoverLabel = nullptr;
    QLabel *m_showCloseLabel = nullptr;
    QLabel *m_closePosLabel = nullptr;
    QLabel *m_showSelectLabel = nullptr;
    QLabel *m_selectPosLabel = nullptr;
};

#endif // THREE_COLOR_WIDGET_APPEARANCE_DIALOG_H