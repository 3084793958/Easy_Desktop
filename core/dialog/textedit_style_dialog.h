#ifndef TEXTEDIT_STYLE_DIALOG_H
#define TEXTEDIT_STYLE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <QFont>
#include <functional>
#include <QFontDatabase>

class TextEdit_Style_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit TextEdit_Style_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &selection_color,
        QColor &lineArea_bg_color,
        int &lineArea_radius,
        QColor &line_mark_color,
        QColor &line_text_color,
        QColor &search_color,
        QColor &search_and_select_color,
        int &statusBar_radius,
        QColor &statusBar_text_color,
        QColor &statusBar_bg_color,
        QFont &control_Font,
        QColor &current_line_text_color,
        int &btn_radius,
        QColor &btn_text_color,
        QColor &btn_disabled_text_color,
        QColor &btn_color,
        QColor &btn_hover_color,
        QColor &btn_pressed_color,
        QColor &lineEdit_hover_color,
        int &hover_border,
        QColor &lineEdit_text_color,
        std::function<void(QColor, QColor, int, QColor, QColor,
                           QColor, QColor, int, QColor, QColor, QFont, QColor,
                           int, QColor, QColor, QColor, QColor, QColor,
                           QColor, int, QColor)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
    void onFontButtonClicked();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);
    void updateWidgets();

    QColor m_selection_color = QColor(0, 100, 255, 80);
    QColor m_lineArea_bg_color = QColor(240, 240, 240, 100);
    int m_lineArea_radius = 10;
    QColor m_line_mark_color = QColor(255, 0, 0, 255);
    QColor m_line_text_color = QColor(30, 30, 30, 255);
    QColor m_search_color = QColor(255, 255, 0, 255);
    QColor m_search_and_select_color = QColor(0, 129, 255, 255);
    int m_statusBar_radius = 7;
    QColor m_statusBar_text_color = QColor(30, 30, 30, 255);
    QColor m_statusBar_bg_color = QColor(240, 240, 240, 150);
    QFont m_control_Font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    QColor m_current_line_text_color = QColor(0, 170, 255, 255);

    int m_btn_radius = 10;
    QColor m_btn_text_color = QColor(240, 240, 240);
    QColor m_btn_disabled_text_color = QColor(128, 128, 128);
    QColor m_btn_color = QColor(60, 60, 60);
    QColor m_btn_hover_color = QColor(80, 80, 80);
    QColor m_btn_pressed_color = QColor(44, 123, 182);
    QColor m_lineEdit_hover_color = QColor(0, 170, 255, 255);
    int m_hover_border = 1;
    QColor m_lineEdit_text_color = QColor(240, 240, 240);

    QPushButton *m_selectionColorBtn = nullptr;
    QPushButton *m_lineAreaBgColorBtn = nullptr;
    QSpinBox *m_lineAreaRadiusSpin = nullptr;
    QPushButton *m_lineMarkColorBtn = nullptr;
    QPushButton *m_lineTextColorBtn = nullptr;
    QPushButton *m_searchColorBtn = nullptr;
    QPushButton *m_searchAndSelectColorBtn = nullptr;
    QSpinBox *m_statusBarRadiusSpin = nullptr;
    QPushButton *m_statusBarTextColorBtn = nullptr;
    QPushButton *m_statusBarBgColorBtn = nullptr;
    QPushButton *m_fontBtn = nullptr;
    QPushButton *m_CurrentlineTextColorBtn = nullptr;

    QSpinBox *m_btnRadiusSpin = nullptr;
    QPushButton *m_btnTextColorBtn = nullptr;
    QPushButton *m_btnDisabledTextColorBtn = nullptr;
    QPushButton *m_btnColorBtn = nullptr;
    QPushButton *m_btnHoverColorBtn = nullptr;
    QPushButton *m_btnPressedColorBtn = nullptr;
    QPushButton *m_lineEditHoverColorBtn = nullptr;
    QSpinBox *m_hoverBorderSpin = nullptr;
    QPushButton *m_lineEditTextColorBtn = nullptr;

    QLabel *m_selectionLabel = nullptr;
    QLabel *m_lineAreaBgLabel = nullptr;
    QLabel *m_lineAreaRadiusLabel = nullptr;
    QLabel *m_lineMarkLabel = nullptr;
    QLabel *m_lineTextLabel = nullptr;
    QLabel *m_searchLabel = nullptr;
    QLabel *m_searchAndSelectLabel = nullptr;
    QLabel *m_statusBarRadiusLabel = nullptr;
    QLabel *m_statusBarTextLabel = nullptr;
    QLabel *m_statusBarBgLabel = nullptr;
    QLabel *m_fontLabel = nullptr;
    QLabel *m_CurrentlineTextLabel = nullptr;

    QLabel *m_btnRadiusLabel = nullptr;
    QLabel *m_btnTextLabel = nullptr;
    QLabel *m_btnDisabledTextLabel = nullptr;
    QLabel *m_btnColorLabel = nullptr;
    QLabel *m_btnHoverLabel = nullptr;
    QLabel *m_btnPressedLabel = nullptr;
    QLabel *m_lineEditHoverLabel = nullptr;
    QLabel *m_hoverBorderLabel = nullptr;
    QLabel *m_lineEditTextLabel = nullptr;
};

#endif // TEXTEDIT_STYLE_DIALOG_H
