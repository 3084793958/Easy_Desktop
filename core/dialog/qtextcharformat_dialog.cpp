#include "qtextcharformat_dialog.h"
#include "core/dialog/double_font_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>

#include "core/tools/trans/trans_sender.h"

QTextCharFormat_Dialog::QTextCharFormat_Dialog(QWidget *parent)
    : QDialog(parent)
{
    m_format.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_format.setFontItalic(false);
    m_format.setFontWeight(QFont::Normal);
    m_format.setBackground(Qt::transparent);
    m_format.setForeground(Qt::black);
    m_format.setFontUnderline(false);
    m_format.setFontStrikeOut(false);

    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void QTextCharFormat_Dialog::initUI()
{
    setWindowTitle(tr("字符格式设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;

    {
        m_fontLabel = new QLabel(tr("字体:"));
        m_fontBtn = new QPushButton;
        m_fontBtn->setFixedHeight(30);
        connect(m_fontBtn, &QPushButton::clicked, this, &QTextCharFormat_Dialog::onFontButtonClicked);
        leftLayout->addRow(m_fontLabel, m_fontBtn);
    }
    {
        m_boldLabel = new QLabel(tr("粗体:"));
        m_boldCheck = new QCheckBox;
        connect(m_boldCheck, &QCheckBox::toggled, this, &QTextCharFormat_Dialog::onBoldToggled);
        leftLayout->addRow(m_boldLabel, m_boldCheck);
    }
    {
        m_italicLabel = new QLabel(tr("斜体:"));
        m_italicCheck = new QCheckBox;
        connect(m_italicCheck, &QCheckBox::toggled, this, &QTextCharFormat_Dialog::onItalicToggled);
        leftLayout->addRow(m_italicLabel, m_italicCheck);
    }


    {
        m_underlineLabel = new QLabel(tr("下划线:"));
        m_underlineCheck = new QCheckBox;
        connect(m_underlineCheck, &QCheckBox::toggled, this, &QTextCharFormat_Dialog::onUnderlineToggled);
        rightLayout->addRow(m_underlineLabel, m_underlineCheck);
    }
    {
        m_strikeOutLabel = new QLabel(tr("删除线:"));
        m_strikeOutCheck = new QCheckBox;
        connect(m_strikeOutCheck, &QCheckBox::toggled, this, &QTextCharFormat_Dialog::onStrikeOutToggled);
        rightLayout->addRow(m_strikeOutLabel, m_strikeOutCheck);
    }


    {
        m_fgLabel = new QLabel(tr("前景色:"));
        m_fgColorBtn = new QPushButton;
        m_fgColorBtn->setFixedSize(40, 40);
        connect(m_fgColorBtn, &QPushButton::clicked, this, &QTextCharFormat_Dialog::onForegroundColorClicked);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_fgLabel);
        layout->addWidget(m_fgColorBtn);
        rightLayout->addRow(layout);
    }
    {
        m_bgLabel = new QLabel(tr("背景色:"));
        m_bgColorBtn = new QPushButton;
        m_bgColorBtn->setFixedSize(40, 40);
        connect(m_bgColorBtn, &QPushButton::clicked, this, &QTextCharFormat_Dialog::onBackgroundColorClicked);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_bgLabel);
        layout->addWidget(m_bgColorBtn);
        rightLayout->addRow(layout);
    }


    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QHBoxLayout *hLayout = new QHBoxLayout;
    hLayout->addLayout(leftLayout);
    hLayout->addLayout(rightLayout);
    hLayout->setStretch(0, 1);
    hLayout->setStretch(1, 1);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(hLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    syncFormatToFont();
    updateWidgets();
    translateUI();
}
void QTextCharFormat_Dialog::translateUI()
{
    setWindowTitle(tr("字符格式设置"));
    if (m_fontLabel) m_fontLabel->setText(tr("字体:"));
    if (m_boldLabel) m_boldLabel->setText(tr("粗体:"));
    if (m_italicLabel) m_italicLabel->setText(tr("斜体:"));
    if (m_underlineLabel) m_underlineLabel->setText(tr("下划线:"));
    if (m_strikeOutLabel) m_strikeOutLabel->setText(tr("删除线:"));
    if (m_fgLabel) m_fgLabel->setText(tr("前景色:"));
    if (m_bgLabel) m_bgLabel->setText(tr("背景色:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void QTextCharFormat_Dialog::updateWidgets()
{
    if (m_fontBtn)
    {
        QString text = m_font.family() + " " + QString::number(m_font.pointSizeF(), 'f', 1) + "pt";
        m_fontBtn->setText(text);
    }

    if (m_boldCheck) m_boldCheck->setChecked(m_font.bold());
    if (m_italicCheck) m_italicCheck->setChecked(m_font.italic());
    if (m_underlineCheck) m_underlineCheck->setChecked(m_format.fontUnderline());
    if (m_strikeOutCheck) m_strikeOutCheck->setChecked(m_format.fontStrikeOut());

    if (m_fgColorBtn) updateColorButton(m_fgColorBtn, m_format.foreground().color());
    if (m_bgColorBtn) updateColorButton(m_bgColorBtn, m_format.background().color());
}

void QTextCharFormat_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void QTextCharFormat_Dialog::syncFormatToFont()
{
    m_font = m_format.font();
    m_font.setUnderline(m_format.fontUnderline());
    m_font.setStrikeOut(m_format.fontStrikeOut());
    m_font.setBold(m_format.fontWeight() >= QFont::Bold);
    m_font.setItalic(m_format.fontItalic());
}
void QTextCharFormat_Dialog::syncFontToFormat()
{
    m_format.setFont(m_font);
    m_format.setFontWeight(m_font.weight());
    m_format.setFontItalic(m_font.italic());
    m_format.setFontUnderline(m_font.underline());
    m_format.setFontStrikeOut(m_font.strikeOut());
}
void QTextCharFormat_Dialog::onFontButtonClicked()
{
    syncFormatToFont();

    Double_Font_Dialog::showDialog(nullptr, m_font, [this](QFont newFont)
    {
        m_font = newFont;
        syncFontToFormat();
        updateWidgets();
    },nullptr);
}
void QTextCharFormat_Dialog::onBoldToggled(bool checked)
{
    m_font.setBold(checked);
    syncFontToFormat();
    updateWidgets();
}
void QTextCharFormat_Dialog::onItalicToggled(bool checked)
{
    m_font.setItalic(checked);
    syncFontToFormat();
    updateWidgets();
}
void QTextCharFormat_Dialog::onUnderlineToggled(bool checked)
{
    m_font.setUnderline(checked);
    syncFontToFormat();
    updateWidgets();
}
void QTextCharFormat_Dialog::onStrikeOutToggled(bool checked)
{
    m_font.setStrikeOut(checked);
    syncFontToFormat();
    updateWidgets();
}
void QTextCharFormat_Dialog::onForegroundColorClicked()
{
    QColor color = QColorDialog::getColor(m_format.foreground().color(), this, tr("选择前景色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_format.setForeground(color);
        updateWidgets();
    }
}
void QTextCharFormat_Dialog::onBackgroundColorClicked()
{
    QColor color = QColorDialog::getColor(m_format.background().color(), this, tr("选择背景色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_format.setBackground(color);
        updateWidgets();
    }
}
void QTextCharFormat_Dialog::showDialog(
    QWidget *parent,
    QTextCharFormat &format,
    std::function<void(QTextCharFormat)> onAccepted,
    std::function<void()> onRejected)
{
    QTextCharFormat_Dialog *dialog = new QTextCharFormat_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_format = format;
    dialog->syncFormatToFont();
    dialog->updateWidgets();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted) onAccepted(dialog->m_format);
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
