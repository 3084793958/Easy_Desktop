#ifndef TWO_INT_DIALOG_H
#define TWO_INT_DIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QLabel>
#include <climits>

class Two_Int_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct region
    {
        region(int m_min = INT_MIN, int m_value = 0, int m_step = 1, int m_max = INT_MAX);
        int min = INT_MIN;
        int value = 0;
        int step = 1;
        int max = INT_MAX;
    };
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "", QString m_x_str = "", QString m_y_str = "", QString m_object_name = "");
        QString title;
        QString text;
        QString x_str;
        QString y_str;
        QString object_name;
    };
    explicit Two_Int_Dialog(QWidget *parent, raw_stringlist m_save_raw);
    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist tr_item,
                           region region1, region region2,
                           std::function<void(int, int)> onAccepted, std::function<void()> onRejected);
private:
    void initUI();
private slots:
    void translateUI();
private:
    QSpinBox *m_xNumSpin = nullptr;
    QSpinBox *m_yNumSpin = nullptr;
    QLabel *text_label = nullptr;
    QLabel *m_xLabel = nullptr;
    QLabel *m_yLabel = nullptr;

    raw_stringlist save_raw;
};

#endif // TWO_INT_DIALOG_H
