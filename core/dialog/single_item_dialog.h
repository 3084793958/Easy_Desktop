#ifndef SINGLE_ITEM_DIALOG_H
#define SINGLE_ITEM_DIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLabel>
#include <functional>

class Single_Item_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "", QString m_item_label = "", QString m_object_name = "");
        QString title;
        QString text;
        QString item_label;
        QString object_name;
    };

    explicit Single_Item_Dialog(QWidget *parent, raw_stringlist m_save_raw);

    static void showDialog(
        QWidget *parent,
        raw_stringlist m_raw_stringlist, raw_stringlist ,
        const QStringList &items,
        int currentIndex,
        std::function<void(int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private:
    void initUI();
private slots:
    void translateUI();

private:
    QComboBox *m_itemCombo = nullptr;
    QLabel *m_itemLabel = nullptr;
    QLabel *text_label = nullptr;
    raw_stringlist save_raw;
};

#endif // SINGLE_ITEM_DIALOG_H
