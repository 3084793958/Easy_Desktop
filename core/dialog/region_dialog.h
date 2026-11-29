#ifndef REGION_DIALOG_H
#define REGION_DIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QLabel>
#include <functional>
#include <climits>

struct _XRectangle;
typedef struct _XRectangle XRectangle;

class Region_Dialog : public QDialog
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
        raw_stringlist(QString m_title = "", QString m_text = "",
                       QString m_x_str = "", QString m_y_str = "",
                       QString m_w_str = "", QString m_h_str = "",
                       QString m_object_name = "");
        QString title;
        QString text;
        QString x_str;
        QString y_str;
        QString w_str;
        QString h_str;
        QString object_name;
    };
    explicit Region_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist args1);
    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist tr_item,
                           region regionX, region regionY, region regionW, region regionH,
                           std::function<void(XRectangle *, int)> onAccepted,
                           std::function<void()> onRejected,
                           raw_stringlist args1 = {});
private:
    void initUI();
private slots:
    void translateUI();
private:
    QSpinBox *m_xNumSpin = nullptr;
    QSpinBox *m_yNumSpin = nullptr;
    QSpinBox *m_wNumSpin = nullptr;
    QSpinBox *m_hNumSpin = nullptr;
    QLabel *text_label = nullptr;
    QLabel *m_xLabel = nullptr;
    QLabel *m_yLabel = nullptr;
    QLabel *m_wLabel = nullptr;
    QLabel *m_hLabel = nullptr;

    raw_stringlist save_raw;
    raw_stringlist args1;
};

#endif // REGION_DIALOG_H
