#ifndef MOVE_ITEM_DIALOG_H
#define MOVE_ITEM_DIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <functional>

class Move_Item_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "",
                       QString m_item_label = "", QString m_target_label = "",
                       QString m_object_name = "");
        QString title;
        QString text;
        QString item_label;
        QString target_label;
        QString object_name;
    };

    explicit Move_Item_Dialog(QWidget *parent, raw_stringlist m_save_raw);

    static void showDialog(
        QWidget *parent,
        raw_stringlist m_raw_stringlist, raw_stringlist ,
        const QStringList &items,
        int currentIndex,
        std::function<void(int, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private:
    void initUI();
private slots:
    void translateUI();

private:
    QComboBox *m_itemCombo = nullptr;
    QSpinBox *m_targetSpin = nullptr;
    QLabel *m_itemLabel = nullptr;
    QLabel *m_targetLabel = nullptr;
    QLabel *text_label = nullptr;
    raw_stringlist save_raw;
};

#endif // MOVE_ITEM_DIALOG_H
