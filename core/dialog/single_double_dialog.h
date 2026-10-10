#ifndef SINGLE_DOUBLE_DIALOG_H
#define SINGLE_DOUBLE_DIALOG_H

#include <QDialog>
#include <QDoubleSpinBox>
#include <QLabel>

class Single_Double_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct region
    {
        region(double m_min = -1e9, double m_value = 0.0, double m_step = 0.1, double m_max = 1e9);
        double min = -1e9;
        double value = 0.0;
        double step = 0.1;
        double max = 1e9;
    };
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "", QString m_x_str = "", QString m_object_name = "");
        QString title;
        QString text;
        QString x_str;
        QString object_name;
    };
    explicit Single_Double_Dialog(QWidget *parent, raw_stringlist m_save_raw);
    static void showDialog(QWidget *parent,
                           raw_stringlist m_raw_stringlist,
                           raw_stringlist,
                           region region1,
                           std::function<void(double)> onAccepted,
                           std::function<void()> onRejected = nullptr);
private:
    void initUI();
private slots:
    void translateUI();
private:
    QDoubleSpinBox *m_xNumSpin = nullptr;
    QLabel *text_label = nullptr;
    QLabel *m_xLabel = nullptr;

    raw_stringlist save_raw;
};

#endif // SINGLE_DOUBLE_DIALOG_H
