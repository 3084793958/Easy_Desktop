#ifndef THREE_COLOR_DIALOG_H
#define THREE_COLOR_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QLabel>

class Three_Color_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "",
                       QString m_color1_str = "", QString m_color2_str = "", QString m_color3_str = "",
                       QString m_object_name = "");
        QString title;
        QString text;
        QString color1_str;
        QString color2_str;
        QString color3_str;
        QString object_name;
    };

    explicit Three_Color_Dialog(QWidget *parent, raw_stringlist m_save_raw);

    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist ,
                           QColor &color1, QColor &color2, QColor &color3,
                           std::function<void(QColor, QColor, QColor)> onAccepted,
                           std::function<void()> onRejected = nullptr);

private:
    void initUI();
private slots:
    void translateUI();
    void onColor1Clicked();
    void onColor2Clicked();
    void onColor3Clicked();

private:
    void updateColorButton(QPushButton *button, const QColor &color);

    QPushButton *m_color1Btn = nullptr;
    QPushButton *m_color2Btn = nullptr;
    QPushButton *m_color3Btn = nullptr;
    QLabel *m_color1Label = nullptr;
    QLabel *m_color2Label = nullptr;
    QLabel *m_color3Label = nullptr;
    QLabel *text_label = nullptr;

    QColor m_color1;
    QColor m_color2;
    QColor m_color3;
    raw_stringlist save_raw;
};

#endif // THREE_COLOR_DIALOG_H
