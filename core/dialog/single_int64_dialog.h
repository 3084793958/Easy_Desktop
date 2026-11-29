#ifndef SINGLE_INT64_DIALOG_H
#define SINGLE_INT64_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <functional>
#include <limits>

class Single_Int64_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct region
    {
        region(qint64 m_min = std::numeric_limits<qint64>::min(),
               qint64 m_value = 0,
               qint64 m_step = 1,
               qint64 m_max = std::numeric_limits<qint64>::max());
        qint64 min = std::numeric_limits<qint64>::min();
        qint64 value = 0;
        qint64 step = 1;
        qint64 max = std::numeric_limits<qint64>::max();
    };
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "", QString m_x_str = "", QString m_object_name = "");
        QString title;
        QString text;
        QString x_str;
        QString object_name;
    };
    explicit Single_Int64_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist args1);
    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist tr_item,
                           region region1,
                           std::function<void(qint64)> onAccepted, std::function<void()> onRejected, raw_stringlist args1 = {});
    qint64 value() const;
private:
    void initUI();
    void applyRange();
private slots:
    void translateUI();
private:
    QLineEdit *m_xNumEdit = nullptr;
    QLabel *text_label = nullptr;
    QLabel *m_xLabel = nullptr;

    qint64 m_min = 0;
    qint64 m_value = 0;
    qint64 m_step = 1;
    qint64 m_max = 0;

    raw_stringlist save_raw;
    raw_stringlist args1;
};

#endif // SINGLE_INT64_DIALOG_H
