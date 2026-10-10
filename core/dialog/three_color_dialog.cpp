#include "three_color_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QColorDialog>

#include "core/tools/trans/trans_sender.h"

Three_Color_Dialog::Three_Color_Dialog(QWidget *parent, raw_stringlist m_save_raw)
    : QDialog(parent)
    , save_raw(m_save_raw)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Three_Color_Dialog::initUI()
{
    QFormLayout *formLayout = new QFormLayout;

    //颜色1
    m_color1Btn = new QPushButton;
    m_color1Btn->setFixedSize(40, 40);
    updateColorButton(m_color1Btn, m_color1);
    m_color1Label = new QLabel;
    formLayout->addRow(m_color1Label, m_color1Btn);
    connect(m_color1Btn, &QPushButton::clicked, this, &Three_Color_Dialog::onColor1Clicked);

    //颜色2
    m_color2Btn = new QPushButton;
    m_color2Btn->setFixedSize(40, 40);
    updateColorButton(m_color2Btn, m_color2);
    m_color2Label = new QLabel;
    formLayout->addRow(m_color2Label, m_color2Btn);
    connect(m_color2Btn, &QPushButton::clicked, this, &Three_Color_Dialog::onColor2Clicked);

    //颜色3
    m_color3Btn = new QPushButton;
    m_color3Btn->setFixedSize(40, 40);
    updateColorButton(m_color3Btn, m_color3);
    m_color3Label = new QLabel;
    formLayout->addRow(m_color3Label, m_color3Btn);
    connect(m_color3Btn, &QPushButton::clicked, this, &Three_Color_Dialog::onColor3Clicked);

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
void Three_Color_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Three_Color_Dialog") : save_raw.object_name.toUtf8();
    setWindowTitle(QCoreApplication::translate(ctxData, save_raw.title.toUtf8()));

    if (text_label) text_label->setText(QCoreApplication::translate(ctxData, save_raw.text.toUtf8()));

    if (m_color1Label) m_color1Label->setText(QCoreApplication::translate(ctxData, save_raw.color1_str.toUtf8()));
    if (m_color2Label) m_color2Label->setText(QCoreApplication::translate(ctxData, save_raw.color2_str.toUtf8()));
    if (m_color3Label) m_color3Label->setText(QCoreApplication::translate(ctxData, save_raw.color3_str.toUtf8()));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Three_Color_Dialog::updateColorButton(QPushButton *button, const QColor &color)
{
    QString style = QString("QPushButton{background-color: rgba(%1, %2, %3, %4); border-radius: 10px; border: 1px solid rgb(%5, %6, %7);} QToolTip{background-color: rgba(%1, %2, %3, %4); border-radius: 10px; border: none;}")
            .arg(color.red())
            .arg(color.green())
            .arg(color.blue())
            .arg(color.alpha())
            .arg(255 - color.red())
            .arg(255 - color.green())
            .arg(255 - color.blue());
    button->setStyleSheet(style);
    button->setToolTip(tr("rgba(%1,%2,%3,%4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha()));
}
void Three_Color_Dialog::onColor1Clicked()
{
    QColor color = QColorDialog::getColor(m_color1, this, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_color1 = color;
        updateColorButton(m_color1Btn, color);
    }
}
void Three_Color_Dialog::onColor2Clicked()
{
    QColor color = QColorDialog::getColor(m_color2, this, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_color2 = color;
        updateColorButton(m_color2Btn, color);
    }
}
void Three_Color_Dialog::onColor3Clicked()
{
    QColor color = QColorDialog::getColor(m_color3, this, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_color3 = color;
        updateColorButton(m_color3Btn, color);
    }
}
void Three_Color_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist ,
                                    QColor &color1, QColor &color2, QColor &color3,
                                    std::function<void(QColor, QColor, QColor)> onAccepted,
                                    std::function<void()> onRejected)
{
    Three_Color_Dialog *dialog = new Three_Color_Dialog(parent, m_raw_stringlist);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_color1 = color1;
    dialog->m_color2 = color2;
    dialog->m_color3 = color3;
    dialog->updateColorButton(dialog->m_color1Btn, color1);
    dialog->updateColorButton(dialog->m_color2Btn, color2);
    dialog->updateColorButton(dialog->m_color3Btn, color3);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted) onAccepted(dialog->m_color1, dialog->m_color2, dialog->m_color3);
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
Three_Color_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text,
                                                   QString m_color1_str, QString m_color2_str, QString m_color3_str,
                                                   QString m_object_name)
    : title(m_title)
    , text(m_text)
    , color1_str(m_color1_str)
    , color2_str(m_color2_str)
    , color3_str(m_color3_str)
    , object_name(m_object_name)
{}
