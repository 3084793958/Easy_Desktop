#ifndef PREVIEW_FILE_STYLE_DIALOG_H
#define PREVIEW_FILE_STYLE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <QFont>
#include <functional>

class Preview_File_Style_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Preview_File_Style_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        int &btn_radius,
        QColor &btn_text_color,
        QColor &btn_disabled_text_color,
        QColor &btn_color,
        QColor &btn_hover_color,
        QColor &btn_pressed_color,
        int &info_radius,
        QColor &info_bg_color,
        int &icon_radius,
        QColor &icon_bg_color,
        QFont &font,
        std::function<void(int, QColor, QColor, QColor, QColor, QColor,
                           int, QColor, int, QColor, QFont)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );
private slots:
    void translateUI();
private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    int m_btn_radius = 10;
    QColor m_btn_text_color = QColor(0, 0, 0);
    QColor m_btn_disabled_text_color = QColor(120, 120, 120);
    QColor m_btn_color = QColor(255, 255, 255, 150);
    QColor m_btn_hover_color = QColor(255, 255, 255, 200);
    QColor m_btn_pressed_color = QColor(255, 255, 255, 150);

    int m_info_radius = 7;
    QColor m_info_bg_color = QColor(255, 255, 255, 25);
    int m_icon_radius = 10;
    QColor m_icon_bg_color = QColor(255, 255, 255, 50);
    QFont m_font;

    QSpinBox *m_btnRadiusSpin = nullptr;
    QPushButton *m_btnTextColorBtn = nullptr;
    QPushButton *m_btnDisabledTextColorBtn = nullptr;
    QPushButton *m_btnColorBtn = nullptr;
    QPushButton *m_btnHoverColorBtn = nullptr;
    QPushButton *m_btnPressedColorBtn = nullptr;

    QSpinBox *m_infoRadiusSpin = nullptr;
    QPushButton *m_infoBgColorBtn = nullptr;
    QSpinBox *m_iconRadiusSpin = nullptr;
    QPushButton *m_iconBgColorBtn = nullptr;
    QPushButton *m_fontBtn = nullptr;

    QLabel *m_btnRadiusLabel = nullptr;
    QLabel *m_btnTextLabel = nullptr;
    QLabel *m_btnDisabledTextLabel = nullptr;
    QLabel *m_btnColorLabel = nullptr;
    QLabel *m_btnHoverLabel = nullptr;
    QLabel *m_btnPressedLabel = nullptr;

    QLabel *m_infoRadiusLabel = nullptr;
    QLabel *m_infoBgLabel = nullptr;
    QLabel *m_iconRadiusLabel = nullptr;
    QLabel *m_iconBgLabel = nullptr;
    QLabel *m_fontLabel = nullptr;
};

#endif // PREVIEW_FILE_STYLE_DIALOG_H
