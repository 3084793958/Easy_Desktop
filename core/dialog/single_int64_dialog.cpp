#include "single_int64_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QCoreApplication>

#include "core/tools/trans/trans_sender.h"

Single_Int64_Dialog::Single_Int64_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist m_args1)
    : QDialog(parent)
    ,save_raw(m_save_raw)
    ,args1(m_args1)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Single_Int64_Dialog::initUI()
{
    QFormLayout *formLayout = new QFormLayout;

    m_xNumEdit = new QLineEdit;
    m_xNumEdit->setFixedSize(150, 40);
    {
        QRegularExpression re(QStringLiteral("-?\\d{0,19}"));
        QRegularExpressionValidator *validator = new QRegularExpressionValidator(re, m_xNumEdit);
        m_xNumEdit->setValidator(validator);
    }
    m_xLabel = new QLabel;
    formLayout->addRow(m_xLabel, m_xNumEdit);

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
void Single_Int64_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Single_Int64_Dialog") : save_raw.object_name.toUtf8();

    QString title_str = QCoreApplication::translate(ctxData, save_raw.title.toUtf8());
    if (!args1.title.isEmpty())
    {
        title_str = title_str.arg(args1.title);
    }
    setWindowTitle(title_str);

    if (text_label)
    {
        QString text_str = QCoreApplication::translate(ctxData, save_raw.text.toUtf8());
        if (!args1.text.isEmpty())
        {
            text_str = text_str.arg(args1.text);
        }
        text_label->setText(text_str);
    }

    if (m_xLabel)
    {
        QString x_str = QCoreApplication::translate(ctxData, save_raw.x_str.toUtf8());
        if (!args1.x_str.isEmpty())
        {
            x_str = x_str.arg(args1.x_str);
        }
        m_xLabel->setText(x_str);
    }

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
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
void Single_Int64_Dialog::applyRange()
{
    if (m_xNumEdit == nullptr)
    {
        return;
    }
    m_xNumEdit->setText(QString::number(m_value));
    m_xNumEdit->setPlaceholderText(QString("%1~%2").arg(m_min).arg(m_max));
}
qint64 Single_Int64_Dialog::value() const
{
    if (m_xNumEdit == nullptr)
    {
        return m_value;
    }
    bool ok = false;
    qint64 v = m_xNumEdit->text().toLongLong(&ok);
    if (!ok)
    {
        return m_value;
    }
    if (v < m_min)
    {
        v = m_min;
    }
    if (v > m_max)
    {
        v = m_max;
    }
    return v;
}
void Single_Int64_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist,
                                     region region1,
                                     std::function<void(qint64)> onAccepted, std::function<void()> onRejected, raw_stringlist args1)
{
    Single_Int64_Dialog *dialog = new Single_Int64_Dialog(parent, m_raw_stringlist, args1);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    qint64 min_v = region1.min;
    qint64 max_v = region1.max;
    if (max_v < min_v)
    {
        qSwap(min_v, max_v);
    }
    qint64 value_v = region1.value;
    if (value_v < min_v)
    {
        value_v = min_v;
    }
    if (value_v > max_v)
    {
        value_v = max_v;
    }
    dialog->m_min = min_v;
    dialog->m_max = max_v;
    dialog->m_step = region1.step > 0 ? region1.step : 1;
    dialog->m_value = value_v;
    dialog->applyRange();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        qint64 v = dialog->value();
        if (onAccepted)
        {
            onAccepted(v);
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
Single_Int64_Dialog::region::region(qint64 m_min, qint64 m_value, qint64 m_step, qint64 m_max)
    :min(m_min)
    ,value(m_value)
    ,step(m_step)
    ,max(m_max)
{}
Single_Int64_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text, QString m_x_str, QString m_object_name)
    :title(m_title)
    ,text(m_text)
    ,x_str(m_x_str)
    ,object_name(m_object_name)
{}
