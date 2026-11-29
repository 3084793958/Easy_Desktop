#include "double_font_dialog.h"

#include <QFontComboBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPlainTextEdit>

#include "core/tools/trans/trans_sender.h"

namespace
{
// 当字体以像素制(setPixelSize)设置时 pointSizeF() 返回 -1,
// 直接用会把字号显示成 1, 这里回退到像素值作为显示字号.
double font_display_size(const QFont &f)
{
    double pt = f.pointSizeF();
    if (pt > 0.0)
    {
        return pt;
    }
    int px = f.pixelSize();
    if (px > 0)
    {
        return static_cast<double>(px);
    }
    return 1.0;
}
}

Double_Font_Dialog::Double_Font_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Double_Font_Dialog::initUI()
{
    setWindowTitle(tr("选择字体"));

    QVBoxLayout *mainLayout = new QVBoxLayout;

    QHBoxLayout *familyLayout = new QHBoxLayout;
    m_familyLabel = new QLabel(tr("字体:"));
    m_familyCombo = new QFontComboBox;
    m_familyCombo->setCurrentFont(m_font);
    familyLayout->addWidget(m_familyLabel);
    familyLayout->addWidget(m_familyCombo);
    mainLayout->addLayout(familyLayout);

    QHBoxLayout *sizeLayout = new QHBoxLayout;
    m_sizeLabel = new QLabel(tr("字号:"));
    m_sizeSpin = new QDoubleSpinBox;
    m_sizeSpin->setRange(1.0, 200.0);
    m_sizeSpin->setSingleStep(0.5);
    m_sizeSpin->setDecimals(3);
    m_sizeSpin->setValue(font_display_size(m_font));
    sizeLayout->addWidget(m_sizeLabel);
    sizeLayout->addWidget(m_sizeSpin);
    mainLayout->addLayout(sizeLayout);

    QHBoxLayout *styleLayout = new QHBoxLayout;
    m_styleLabel = new QLabel(tr("样式:"));
    m_boldCheck = new QCheckBox(tr("粗体"));
    m_boldCheck->setChecked(m_font.bold());
    m_italicCheck = new QCheckBox(tr("斜体"));
    m_italicCheck->setChecked(m_font.italic());
    styleLayout->addWidget(m_styleLabel);
    styleLayout->addWidget(m_boldCheck);
    styleLayout->addWidget(m_italicCheck);
    styleLayout->addStretch();
    mainLayout->addLayout(styleLayout);

    QHBoxLayout *effectLeftLayout = new QHBoxLayout;
    m_effectLabel = new QLabel(tr("效果"));
    m_strikeOutCheck = new QCheckBox(tr("删除线"));
    m_strikeOutCheck->setChecked(m_font.strikeOut());
    m_underlineCheck = new QCheckBox(tr("下划线"));
    m_underlineCheck->setChecked(m_font.underline());
    effectLeftLayout->addWidget(m_effectLabel);
    effectLeftLayout->addWidget(m_strikeOutCheck);
    effectLeftLayout->addWidget(m_underlineCheck);
    effectLeftLayout->addStretch();
    mainLayout->addLayout(effectLeftLayout);

    m_plain_textEdit = new QPlainTextEdit(tr("示例文本 ABC abc (IiLlOo0) XxYyZz 123"));
    m_plain_textEdit->setMinimumHeight(60);
    mainLayout->addWidget(m_plain_textEdit);


    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);

    setLayout(mainLayout);

    connect(m_familyCombo, &QFontComboBox::currentFontChanged, this, &Double_Font_Dialog::onFontChanged);
    connect(m_sizeSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &Double_Font_Dialog::onFontChanged);
    connect(m_boldCheck, &QCheckBox::toggled, this, &Double_Font_Dialog::onFontChanged);
    connect(m_italicCheck, &QCheckBox::toggled, this, &Double_Font_Dialog::onFontChanged);
    connect(m_strikeOutCheck, &QCheckBox::toggled, this, &Double_Font_Dialog::onFontChanged);
    connect(m_underlineCheck, &QCheckBox::toggled, this, &Double_Font_Dialog::onFontChanged);

    updateExample();
    translateUI();
}

void Double_Font_Dialog::translateUI()
{
    setWindowTitle(tr("选择字体"));
    if (m_familyLabel) m_familyLabel->setText(tr("字体:"));
    if (m_sizeLabel) m_sizeLabel->setText(tr("字号:"));
    if (m_styleLabel) m_styleLabel->setText(tr("样式:"));
    if (m_boldCheck) m_boldCheck->setText(tr("粗体"));
    if (m_italicCheck) m_italicCheck->setText(tr("斜体"));
    if (m_effectLabel) m_effectLabel->setText(tr("效果"));
    if (m_strikeOutCheck) m_strikeOutCheck->setText(tr("删除线"));
    if (m_underlineCheck) m_underlineCheck->setText(tr("下划线"));
    if (m_plain_textEdit) m_plain_textEdit->setPlainText(tr("示例文本 ABC abc (IiLlOo0) XxYyZz 123"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Double_Font_Dialog::onFontChanged()
{
    m_font.setFamily(m_familyCombo->currentFont().family());
    m_font.setPointSizeF(m_sizeSpin->value());
    m_font.setBold(m_boldCheck->isChecked());
    m_font.setItalic(m_italicCheck->isChecked());
    m_font.setStrikeOut(m_strikeOutCheck->isChecked());
    m_font.setUnderline(m_underlineCheck->isChecked());
    updateExample();
}
void Double_Font_Dialog::updateExample()
{
    if (m_plain_textEdit) m_plain_textEdit->setFont(m_font);
}
void Double_Font_Dialog::showDialog(
    QWidget *parent,
    QFont &font,
    std::function<void(QFont)> onAccepted,
    std::function<void()> onRejected)
{
    Double_Font_Dialog *dialog = new Double_Font_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_font = font;
    dialog->m_familyCombo->setCurrentFont(font);
    dialog->m_sizeSpin->setValue(font_display_size(font));
    dialog->m_boldCheck->setChecked(font.bold());
    dialog->m_italicCheck->setChecked(font.italic());
    dialog->m_strikeOutCheck->setChecked(font.strikeOut());
    dialog->m_underlineCheck->setChecked(font.underline());
    dialog->updateExample();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted) onAccepted(dialog->m_font);
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
