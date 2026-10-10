#ifndef VIEWER_APPEARANCE_DIALOG_H
#define VIEWER_APPEARANCE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <functional>

class Viewer_Appearance_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Viewer_Appearance_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &doc_bg_color,
        int &doc_radius,
        QColor &viewport_bg_color,
        int &viewport_radius,
        std::function<void(QColor, int, QColor, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    QColor m_doc_bg_color = QColor(255, 255, 255, 0);
    int m_doc_radius = 5;
    QColor m_viewport_bg_color = QColor(255, 255, 255, 0);
    int m_viewport_radius = 5;

    QPushButton *m_docBgBtn = nullptr;
    QSpinBox *m_docRadiusSpin = nullptr;
    QPushButton *m_viewportBgBtn = nullptr;
    QSpinBox *m_viewportRadiusSpin = nullptr;

    QLabel *m_docBgLabel = nullptr;
    QLabel *m_docRadiusLabel = nullptr;
    QLabel *m_viewportBgLabel = nullptr;
    QLabel *m_viewportRadiusLabel = nullptr;
};

#endif // VIEWER_APPEARANCE_DIALOG_H
