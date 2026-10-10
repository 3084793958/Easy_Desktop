#ifndef DOCK_BAR_APPEARANCE_DIALOG_H
#define DOCK_BAR_APPEARANCE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QComboBox>
#include <functional>

class Dock_Bar_Appearance_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Dock_Bar_Appearance_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &bg_color,
        QColor &text_color,
        QColor &hover_text_color,
        QColor &disabled_text_color,
        int &radius,
        QFont &font,
        int &dock_edge,
        std::function<void(QColor, QColor, QColor, QColor, int, QFont, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
    void onFontButtonClicked();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);
    void updateWidgets();

    QColor m_bg_color              = QColor(0, 0, 0, 50);
    QColor m_text_color            = QColor(240, 240, 240, 255);
    QColor m_hover_text_color      = QColor(0, 170, 255, 255);
    QColor m_disabled_text_color   = QColor(128, 128, 128, 255);
    int    m_radius                = 5;
    QFont  m_font                  = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    int    m_dock_edge             = 0;

    QPushButton *m_bgBtn = nullptr;
    QPushButton *m_textBtn = nullptr;
    QPushButton *m_hoverTextBtn = nullptr;
    QPushButton *m_disabledTextBtn = nullptr;
    QSpinBox *m_radiusSpin = nullptr;
    QPushButton *m_fontBtn = nullptr;
    QComboBox *m_dockEdgeCombo = nullptr;

    QLabel *m_bgLabel = nullptr;
    QLabel *m_textLabel = nullptr;
    QLabel *m_hoverTextLabel = nullptr;
    QLabel *m_disabledTextLabel = nullptr;
    QLabel *m_radiusLabel = nullptr;
    QLabel *m_fontLabel = nullptr;
    QLabel *m_dockEdgeLabel = nullptr;
};

#endif // DOCK_BAR_APPEARANCE_DIALOG_H
