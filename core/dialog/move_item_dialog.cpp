#include "move_item_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"
#include "core/nostylecontrol/no_style_combobox.h"

Move_Item_Dialog::Move_Item_Dialog(QWidget *parent, raw_stringlist m_save_raw)
    : QDialog(parent)
    , save_raw(m_save_raw)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Move_Item_Dialog::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout;

    text_label = new QLabel;
    mainLayout->addWidget(text_label);


    QFormLayout *formLayout = new QFormLayout;

    m_itemCombo = new No_Style_ComboBox;
    m_itemLabel = new QLabel;
    formLayout->addRow(m_itemLabel, m_itemCombo);

    m_targetSpin = new QSpinBox;
    m_targetSpin->setRange(0, 0);
    m_targetSpin->setFixedSize(150, 40);
    m_targetLabel = new QLabel;
    formLayout->addRow(m_targetLabel, m_targetSpin);

    mainLayout->addLayout(formLayout);


    connect(m_itemCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int num)
    {
        m_targetSpin->setValue(num);
    });


    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);

    setLayout(mainLayout);

    translateUI();
}
void Move_Item_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Move_Item_Dialog") : save_raw.object_name.toUtf8();
    setWindowTitle(QCoreApplication::translate(ctxData, save_raw.title.toUtf8()));

    if (text_label) text_label->setText(QCoreApplication::translate(ctxData, save_raw.text.toUtf8()));

    if (m_itemLabel) m_itemLabel->setText(QCoreApplication::translate(ctxData, save_raw.item_label.toUtf8()));
    if (m_targetLabel) m_targetLabel->setText(QCoreApplication::translate(ctxData, save_raw.target_label.toUtf8()));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Move_Item_Dialog::showDialog(
    QWidget *parent,
    raw_stringlist m_raw_stringlist, raw_stringlist ,
    const QStringList &items,
    int currentIndex,
    std::function<void(int, int)> onAccepted,
    std::function<void()> onRejected)
{
    Move_Item_Dialog *dialog = new Move_Item_Dialog(parent, m_raw_stringlist);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_itemCombo->addItems(items);
    if (currentIndex >= 0 && currentIndex < items.size()) dialog->m_itemCombo->setCurrentIndex(currentIndex);

    int maxIndex = items.size() - 1;
    dialog->m_targetSpin->setRange(0, maxIndex);
    dialog->m_targetSpin->setValue(currentIndex);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            int selectedIdx = dialog->m_itemCombo->currentIndex();
            int targetIdx = dialog->m_targetSpin->value();
            onAccepted(selectedIdx, targetIdx);
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
Move_Item_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text,
                                                 QString m_item_label, QString m_target_label,
                                                 QString m_object_name)
    : title(m_title)
    , text(m_text)
    , item_label(m_item_label)
    , target_label(m_target_label)
    , object_name(m_object_name)
{}
