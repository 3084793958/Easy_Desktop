#include "two_double_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"

Two_Double_Dialog::Two_Double_Dialog(QWidget *parent, raw_stringlist m_save_raw)
    : QDialog(parent)
    ,save_raw(m_save_raw)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Two_Double_Dialog::initUI()
{

    QFormLayout *formLayout = new QFormLayout;
    m_xNumSpin = new QDoubleSpinBox;
    m_xNumSpin->setDecimals(3);
    m_xNumSpin->setFixedSize(150, 40);
    m_xLabel = new QLabel;
    formLayout->addRow(m_xLabel, m_xNumSpin);

    m_yNumSpin = new QDoubleSpinBox;
    m_yNumSpin->setDecimals(3);
    m_yNumSpin->setFixedSize(150, 40);
    m_yLabel = new QLabel;
    formLayout->addRow(m_yLabel, m_yNumSpin);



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
void Two_Double_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Two_Double_Dialog") : save_raw.object_name.toUtf8();
    setWindowTitle(QCoreApplication::translate(ctxData, save_raw.title.toUtf8()));

    if (text_label) text_label->setText(QCoreApplication::translate(ctxData, save_raw.text.toUtf8()));

    if (m_xLabel) m_xLabel->setText(QCoreApplication::translate(ctxData, save_raw.x_str.toUtf8()));
    if (m_yLabel) m_yLabel->setText(QCoreApplication::translate(ctxData, save_raw.y_str.toUtf8()));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok))
        {
            btn->setText(tr("确定"));
        }
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel))
        {
            btn->setText(tr("取消"));
        }
    }
}

void Two_Double_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist,
                                region region1, region region2,
                                std::function<void(double, double)> onAccepted, std::function<void()> onRejected)
{
    Two_Double_Dialog *dialog = new Two_Double_Dialog(parent, m_raw_stringlist);//多体问题还有用,不会去解决这个问题
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    dialog->setModal(false);

    dialog->m_xNumSpin->setRange(region1.min, region1.max);
    dialog->m_xNumSpin->setSingleStep(region1.step);
    dialog->m_xNumSpin->setValue(region1.value);

    dialog->m_yNumSpin->setRange(region2.min, region2.max);
    dialog->m_yNumSpin->setSingleStep(region2.step);
    dialog->m_yNumSpin->setValue(region2.value);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        double num1 = dialog->m_xNumSpin->value();
        double num2 = dialog->m_yNumSpin->value();
        if (onAccepted)
        {
            onAccepted(num1, num2);
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected)
        {
            onRejected();
        }
    });

    dialog->show();
}
Two_Double_Dialog::region::region(double m_min, double m_value, double m_step, double m_max)
    :min(m_min)
    ,value(m_value)
    ,step(m_step)
    ,max(m_max)
{}
Two_Double_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text, QString m_x_str, QString m_y_str, QString m_object_name)
    :title(m_title)
    ,text(m_text)
    ,x_str(m_x_str)
    ,y_str(m_y_str)
    ,object_name(m_object_name)
{}
