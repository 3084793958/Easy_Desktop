#ifndef TEXTEDIT_APPEARANCE_DIALOG_H
#define TEXTEDIT_APPEARANCE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <functional>

class TextEdit_Appearance_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit TextEdit_Appearance_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QColor &doc_bg_color,
        int &doc_radius,
        std::function<void(QColor, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    QColor m_doc_bg_color = QColor(255, 255, 255, 0);
    int m_doc_radius = 5;

    QPushButton *m_docBgBtn = nullptr;
    QSpinBox *m_docRadiusSpin = nullptr;

    QLabel *m_docBgLabel = nullptr;
    QLabel *m_docRadiusLabel = nullptr;
};

#endif // TEXTEDIT_APPEARANCE_DIALOG_H
