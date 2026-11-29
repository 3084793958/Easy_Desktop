#include "region_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QCoreApplication>

#include "core/tools/trans/trans_sender.h"

#include "core/libraryload/compile_header/x11_internal_types.h"

Region_Dialog::Region_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist m_args1)
    : QDialog(parent)
    , save_raw(m_save_raw)
    , args1(m_args1)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Region_Dialog::initUI()
{
    QFormLayout *formLayout = new QFormLayout;

    m_xNumSpin = new QSpinBox;
    m_xNumSpin->setFixedSize(150, 40);
    m_xLabel = new QLabel;
    formLayout->addRow(m_xLabel, m_xNumSpin);

    m_yNumSpin = new QSpinBox;
    m_yNumSpin->setFixedSize(150, 40);
    m_yLabel = new QLabel;
    formLayout->addRow(m_yLabel, m_yNumSpin);

    m_wNumSpin = new QSpinBox;
    m_wNumSpin->setFixedSize(150, 40);
    m_wLabel = new QLabel;
    formLayout->addRow(m_wLabel, m_wNumSpin);

    m_hNumSpin = new QSpinBox;
    m_hNumSpin->setFixedSize(150, 40);
    m_hLabel = new QLabel;
    formLayout->addRow(m_hLabel, m_hNumSpin);
    
    setMinimumWidth(320);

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
void Region_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Region_Dialog") : save_raw.object_name.toUtf8();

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
    if (m_yLabel)
    {
        QString y_str = QCoreApplication::translate(ctxData, save_raw.y_str.toUtf8());
        if (!args1.y_str.isEmpty())
        {
            y_str = y_str.arg(args1.y_str);
        }
        m_yLabel->setText(y_str);
    }
    if (m_wLabel)
    {
        QString w_str = QCoreApplication::translate(ctxData, save_raw.w_str.toUtf8());
        if (!args1.w_str.isEmpty())
        {
            w_str = w_str.arg(args1.w_str);
        }
        m_wLabel->setText(w_str);
    }
    if (m_hLabel)
    {
        QString h_str = QCoreApplication::translate(ctxData, save_raw.h_str.toUtf8());
        if (!args1.h_str.isEmpty())
        {
            h_str = h_str.arg(args1.h_str);
        }
        m_hLabel->setText(h_str);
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
void Region_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist,
                               region regionX, region regionY, region regionW, region regionH,
                               std::function<void(XRectangle *, int)> onAccepted,
                               std::function<void()> onRejected, raw_stringlist args1)
{
    Region_Dialog *dialog = new Region_Dialog(parent, m_raw_stringlist, args1);
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    dialog->setModal(false);

    dialog->m_xNumSpin->setRange(regionX.min, regionX.max);
    dialog->m_xNumSpin->setSingleStep(regionX.step);
    dialog->m_xNumSpin->setValue(regionX.value);

    dialog->m_yNumSpin->setRange(regionY.min, regionY.max);
    dialog->m_yNumSpin->setSingleStep(regionY.step);
    dialog->m_yNumSpin->setValue(regionY.value);

    dialog->m_wNumSpin->setRange(regionW.min, regionW.max);
    dialog->m_wNumSpin->setSingleStep(regionW.step);
    dialog->m_wNumSpin->setValue(regionW.value);

    dialog->m_hNumSpin->setRange(regionH.min, regionH.max);
    dialog->m_hNumSpin->setSingleStep(regionH.step);
    dialog->m_hNumSpin->setValue(regionH.value);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        XRectangle *rects = new XRectangle[1];
        rects[0].x = static_cast<short>(dialog->m_xNumSpin->value());
        rects[0].y = static_cast<short>(dialog->m_yNumSpin->value());
        rects[0].width = static_cast<unsigned short>(dialog->m_wNumSpin->value());
        rects[0].height = static_cast<unsigned short>(dialog->m_hNumSpin->value());
        if (onAccepted)
        {
            onAccepted(rects, 1);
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
Region_Dialog::region::region(int m_min, int m_value, int m_step, int m_max)
    : min(m_min)
    , value(m_value)
    , step(m_step)
    , max(m_max)
{}
Region_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text,
                                              QString m_x_str, QString m_y_str,
                                              QString m_w_str, QString m_h_str,
                                              QString m_object_name)
    : title(m_title)
    , text(m_text)
    , x_str(m_x_str)
    , y_str(m_y_str)
    , w_str(m_w_str)
    , h_str(m_h_str)
    , object_name(m_object_name)
{}
