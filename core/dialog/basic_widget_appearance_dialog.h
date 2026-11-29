#ifndef BASIC_WIDGET_APPEARANCE_DIALOG_H
#define BASIC_WIDGET_APPEARANCE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <functional>

// Basic_Widget 单色外观设置对话框
// 参数以 int 表示位置, 与 Basic_Widget::Button_Pos 枚举值一致:
//   0 = Top_Left, 1 = Top_Right, 2 = Bottom_Left, 3 = Bottom_Right
class Basic_Widget_Appearance_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Basic_Widget_Appearance_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        int &radius,
        QColor &background_color,
        bool &show_close_button,
        int &close_button_pos,
        bool &show_select_button,
        int &select_button_pos,
        std::function<void(int, QColor, bool, int, bool, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    int m_radius = 10;
    QColor m_background_color = QColor(0, 0, 0, 50);
    bool m_show_close_button = true;
    int m_close_button_pos = 1;
    bool m_show_select_button = true;
    int m_select_button_pos = 0;

    QSpinBox *m_radiusSpin = nullptr;
    QPushButton *m_bgColorBtn = nullptr;
    QCheckBox *m_showCloseCheck = nullptr;
    QComboBox *m_closePosCombo = nullptr;
    QCheckBox *m_showSelectCheck = nullptr;
    QComboBox *m_selectPosCombo = nullptr;

    QLabel *m_radiusLabel = nullptr;
    QLabel *m_bgLabel = nullptr;
    QLabel *m_showCloseLabel = nullptr;
    QLabel *m_closePosLabel = nullptr;
    QLabel *m_showSelectLabel = nullptr;
    QLabel *m_selectPosLabel = nullptr;
};

#endif // BASIC_WIDGET_APPEARANCE_DIALOG_H