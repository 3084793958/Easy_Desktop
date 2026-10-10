#include "four_text_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"

Four_Text_Dialog::Four_Text_Dialog(QWidget *parent, raw_stringlist m_save_raw)
    : QDialog(parent)
    , save_raw(m_save_raw)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Four_Text_Dialog::initUI()
{
    QFormLayout *formLayout = new QFormLayout;

    m_text1Edit = new QLineEdit;
    m_text1Label = new QLabel;
    formLayout->addRow(m_text1Label, m_text1Edit);

    m_text2Edit = new QLineEdit;
    m_text2Label = new QLabel;
    formLayout->addRow(m_text2Label, m_text2Edit);

    m_text3Edit = new QLineEdit;
    m_text3Label = new QLabel;
    formLayout->addRow(m_text3Label, m_text3Edit);

    m_text4Edit = new QLineEdit;
    m_text4Label = new QLabel;
    formLayout->addRow(m_text4Label, m_text4Edit);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    text_label = new QLabel;
    mainLayout->addWidget(text_label);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    translateUI();
}
void Four_Text_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Four_Text_Dialog") : save_raw.object_name.toUtf8();
    setWindowTitle(QCoreApplication::translate(ctxData, save_raw.title.toUtf8()));

    if (text_label) text_label->setText(QCoreApplication::translate(ctxData, save_raw.text.toUtf8()));

    if (m_text1Label) m_text1Label->setText(QCoreApplication::translate(ctxData, save_raw.text1_str.toUtf8()));
    if (m_text2Label) m_text2Label->setText(QCoreApplication::translate(ctxData, save_raw.text2_str.toUtf8()));
    if (m_text3Label) m_text3Label->setText(QCoreApplication::translate(ctxData, save_raw.text3_str.toUtf8()));
    if (m_text4Label) m_text4Label->setText(QCoreApplication::translate(ctxData, save_raw.text4_str.toUtf8()));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Four_Text_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist ,
                                  QString &text1, QString &text2, QString &text3, QString &text4,
                                  std::function<void(QString, QString, QString, QString)> onAccepted,
                                  std::function<void()> onRejected)
{
    Four_Text_Dialog *dialog = new Four_Text_Dialog(parent, m_raw_stringlist);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_text1Edit->setText(text1);
    dialog->m_text2Edit->setText(text2);
    dialog->m_text3Edit->setText(text3);
    dialog->m_text4Edit->setText(text4);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted) onAccepted(dialog->m_text1Edit->text(),
                                   dialog->m_text2Edit->text(),
                                   dialog->m_text3Edit->text(),
                                   dialog->m_text4Edit->text());
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
Four_Text_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text,
                                                 QString m_text1_str, QString m_text2_str,
                                                 QString m_text3_str, QString m_text4_str,
                                                 QString m_object_name)
    : title(m_title)
    , text(m_text)
    , text1_str(m_text1_str)
    , text2_str(m_text2_str)
    , text3_str(m_text3_str)
    , text4_str(m_text4_str)
    , object_name(m_object_name)
{}
