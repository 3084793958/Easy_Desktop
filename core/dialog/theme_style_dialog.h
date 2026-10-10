#ifndef THEME_STYLE_DIALOG_H
#define THEME_STYLE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <QFont>
#include <functional>
#include <QFontDatabase>
#include <QComboBox>

class Theme_Style_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Theme_Style_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &theme_color,
        QColor &theme_background_color,
        QColor &theme_text_color,
        QColor &select_text_color,
        QColor &disabled_text_color,
        QString &checked_icon_path,
        QString &checked_and_selected_icon_path,
        int &radius,
        int &icon_size,
        QColor &separator_color,
        int &min_width,
        int &on_blurring_type,
        QFont &text_font,
        QColor &menu_outline_color,
        int &menu_outline_width,
        int &blur_radius,
        QColor &highlight_color,
        std::function<void(QColor, QColor, QColor, QColor, QColor,
                           QString, QString, int, int, QColor, int, int,
                           QFont, QColor, int, int, QColor)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
    void onFontButtonClicked();
    void onImportIcon1();
    void onImportIcon2();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);
    void updateWidgets();


    QColor m_theme_color = QColor(0, 129, 255, 255);
    QColor m_theme_background_color = QColor(255, 255, 255, 75);
    QColor m_theme_text_color = QColor(0, 0, 0, 255);
    QColor m_select_text_color = QColor(255, 255, 255, 255);
    QColor m_disabled_text_color = QColor(131, 136, 139, 255);
    QColor m_separator_color = QColor(150, 150, 150, 125);
    QColor m_menu_outline_color = QColor(120, 120, 120);

    QString m_checked_icon_path = ":/base/this.svg";
    QString m_checked_and_selected_icon_path = ":/base/this.svg";

    int m_radius = 10;
    int m_icon_size = 20;
    int m_min_width = 160;
    int m_on_blurring_type = 0;
    int m_menu_outline_width = 0;
    int m_blur_radius = 4;
    QColor m_highlight_color = QColor(0, 129, 255, 255);

    QFont m_text_font = QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont);

    QPushButton *m_themeColorBtn = nullptr;
    QPushButton *m_themeBgColorBtn = nullptr;
    QPushButton *m_themeTextColorBtn = nullptr;
    QPushButton *m_selectTextColorBtn = nullptr;
    QPushButton *m_disabledTextColorBtn = nullptr;
    QPushButton *m_separatorColorBtn = nullptr;
    QPushButton *m_menuOutlineColorBtn = nullptr;

    QComboBox *m_checkedIconCombo = nullptr;
    QPushButton *m_importIcon1Btn = nullptr;
    QComboBox *m_checkedSelectedIconCombo = nullptr;
    QPushButton *m_importIcon2Btn = nullptr;

    QComboBox *m_blurTypeCombo = nullptr;

    QSpinBox *m_radiusSpin = nullptr;
    QSpinBox *m_iconSizeSpin = nullptr;
    QSpinBox *m_minWidthSpin = nullptr;
    QSpinBox *m_outlineWidthSpin = nullptr;
    QSpinBox *m_blurRadiusSpin = nullptr;

    QPushButton *m_fontBtn = nullptr;
    QPushButton *m_highlightColorBtn = nullptr;

    QLabel *m_themeColorLabel = nullptr;
    QLabel *m_themeBgColorLabel = nullptr;
    QLabel *m_themeTextColorLabel = nullptr;
    QLabel *m_selectTextColorLabel = nullptr;
    QLabel *m_disabledTextColorLabel = nullptr;
    QLabel *m_separatorColorLabel = nullptr;
    QLabel *m_menuOutlineColorLabel = nullptr;
    QLabel *m_checkedIconLabel = nullptr;
    QLabel *m_checkedSelectedIconLabel = nullptr;
    QLabel *m_blurTypeLabel = nullptr;
    QLabel *m_radiusLabel = nullptr;
    QLabel *m_iconSizeLabel = nullptr;
    QLabel *m_minWidthLabel = nullptr;
    QLabel *m_outlineWidthLabel = nullptr;
    QLabel *m_blurRadiusLabel = nullptr;
    QLabel *m_fontLabel = nullptr;
    QLabel *m_highlightColorLabel = nullptr;
};

#endif // THEME_STYLE_DIALOG_H
