#ifndef FOUR_TEXT_DIALOG_H
#define FOUR_TEXT_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>

class Four_Text_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "",
                       QString m_text1_str = "", QString m_text2_str = "",
                       QString m_text3_str = "", QString m_text4_str = "",
                       QString m_object_name = "");
        QString title;
        QString text;
        QString text1_str;
        QString text2_str;
        QString text3_str;
        QString text4_str;
        QString object_name;
    };

    explicit Four_Text_Dialog(QWidget *parent, raw_stringlist m_save_raw);

    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist ,
                           QString &text1, QString &text2, QString &text3, QString &text4,
                           std::function<void(QString, QString, QString, QString)> onAccepted,
                           std::function<void()> onRejected = nullptr);

private:
    void initUI();
private slots:
    void translateUI();

private:
    QLineEdit *m_text1Edit = nullptr;
    QLineEdit *m_text2Edit = nullptr;
    QLineEdit *m_text3Edit = nullptr;
    QLineEdit *m_text4Edit = nullptr;
    QLabel *m_text1Label = nullptr;
    QLabel *m_text2Label = nullptr;
    QLabel *m_text3Label = nullptr;
    QLabel *m_text4Label = nullptr;
    QLabel *text_label = nullptr;

    raw_stringlist save_raw;
};

#endif // FOUR_TEXT_DIALOG_H
