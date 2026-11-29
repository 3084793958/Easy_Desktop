#include "preview_file_style_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QFontDialog>
#include <QDialogButtonBox>
#include <climits>

#include "core/tools/trans/trans_sender.h"

#include "core/dialog/double_font_dialog.h"

Preview_File_Style_Dialog::Preview_File_Style_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Preview_File_Style_Dialog::initUI()
{
    setWindowTitle(tr("控件样式设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;


    m_btnRadiusLabel = new QLabel(tr("控件圆角:"));
    m_btnRadiusSpin = new QSpinBox;
    m_btnRadiusSpin->setRange(1, INT_MAX);
    m_btnRadiusSpin->setSingleStep(1);
    m_btnRadiusSpin->setValue(m_btn_radius);
    m_btnRadiusSpin->setFixedSize(150, 40);
    leftLayout->addRow(m_btnRadiusLabel, m_btnRadiusSpin);

    {
        m_btnTextLabel = new QLabel(tr("按钮文字颜色:"));
        m_btnTextColorBtn = new QPushButton;
        m_btnTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnTextColorBtn, m_btn_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnTextLabel);
        layout->addWidget(m_btnTextColorBtn);
        leftLayout->addRow(layout);
        connect(m_btnTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_text_color, this, tr("按钮文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_text_color = color;
                updateColorButton(m_btnTextColorBtn, color);
            }
        });
    }
    {
        m_btnDisabledTextLabel = new QLabel(tr("不可用按钮文字颜色:"));
        m_btnDisabledTextColorBtn = new QPushButton;
        m_btnDisabledTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnDisabledTextColorBtn, m_btn_disabled_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnDisabledTextLabel);
        layout->addWidget(m_btnDisabledTextColorBtn);
        leftLayout->addRow(layout);
        connect(m_btnDisabledTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_disabled_text_color, this, tr("不可用按钮文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_disabled_text_color = color;
                updateColorButton(m_btnDisabledTextColorBtn, color);
            }
        });
    }
    {
        m_btnColorLabel = new QLabel(tr("控件颜色:"));
        m_btnColorBtn = new QPushButton;
        m_btnColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnColorBtn, m_btn_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnColorLabel);
        layout->addWidget(m_btnColorBtn);
        leftLayout->addRow(layout);
        connect(m_btnColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_color, this, tr("控件颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_color = color;
                updateColorButton(m_btnColorBtn, color);
            }
        });
    }
    {
        m_btnHoverLabel = new QLabel(tr("按钮悬浮颜色:"));
        m_btnHoverColorBtn = new QPushButton;
        m_btnHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnHoverColorBtn, m_btn_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnHoverLabel);
        layout->addWidget(m_btnHoverColorBtn);
        leftLayout->addRow(layout);
        connect(m_btnHoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_hover_color, this, tr("按钮悬浮颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_hover_color = color;
                updateColorButton(m_btnHoverColorBtn, color);
            }
        });
    }
    {
        m_btnPressedLabel = new QLabel(tr("按钮按下颜色:"));
        m_btnPressedColorBtn = new QPushButton;
        m_btnPressedColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnPressedColorBtn, m_btn_pressed_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnPressedLabel);
        layout->addWidget(m_btnPressedColorBtn);
        leftLayout->addRow(layout);
        connect(m_btnPressedColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_pressed_color, this, tr("按钮按下颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_pressed_color = color;
                updateColorButton(m_btnPressedColorBtn, color);
            }
        });
    }


    m_infoRadiusLabel = new QLabel(tr("信息栏圆角:"));
    m_infoRadiusSpin = new QSpinBox;
    m_infoRadiusSpin->setRange(1, INT_MAX);
    m_infoRadiusSpin->setSingleStep(1);
    m_infoRadiusSpin->setValue(m_info_radius);
    m_infoRadiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_infoRadiusLabel, m_infoRadiusSpin);

    {
        m_infoBgLabel = new QLabel(tr("信息栏背景色:"));
        m_infoBgColorBtn = new QPushButton;
        m_infoBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_infoBgColorBtn, m_info_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_infoBgLabel);
        layout->addWidget(m_infoBgColorBtn);
        rightLayout->addRow(layout);
        connect(m_infoBgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_info_bg_color, this, tr("信息栏背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_info_bg_color = color;
                updateColorButton(m_infoBgColorBtn, color);
            }
        });
    }

    m_iconRadiusLabel = new QLabel(tr("信息栏图标圆角:"));
    m_iconRadiusSpin = new QSpinBox;
    m_iconRadiusSpin->setRange(1, INT_MAX);
    m_iconRadiusSpin->setSingleStep(1);
    m_iconRadiusSpin->setValue(m_icon_radius);
    m_iconRadiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_iconRadiusLabel, m_iconRadiusSpin);

    {
        m_iconBgLabel = new QLabel(tr("信息栏图标背景色:"));
        m_iconBgColorBtn = new QPushButton;
        m_iconBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_iconBgColorBtn, m_icon_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_iconBgLabel);
        layout->addWidget(m_iconBgColorBtn);
        rightLayout->addRow(layout);
        connect(m_iconBgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_icon_bg_color, this, tr("信息栏图标背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_icon_bg_color = color;
                updateColorButton(m_iconBgColorBtn, color);
            }
        });
    }
    {
        m_fontLabel = new QLabel(tr("控件字体(不含预览控件):"));
        m_fontBtn = new QPushButton;
        m_fontBtn->setText(m_font.family() + " " + QString::number(m_font.pointSizeF()));
        connect(m_fontBtn, &QPushButton::clicked, this, [this]()
        {
            Double_Font_Dialog::showDialog(nullptr, m_font, [this](QFont newFont)
            {
                m_font = newFont;
                m_fontBtn->setText(m_font.family() + " " + QString::number(m_font.pointSizeF()));
            }, nullptr);
        });
        rightLayout->addRow(m_fontLabel, m_fontBtn);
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

    translateUI();
}

void Preview_File_Style_Dialog::translateUI()
{
    setWindowTitle(tr("控件样式设置"));

    if (m_btnRadiusLabel) m_btnRadiusLabel->setText(tr("控件圆角:"));
    if (m_btnTextLabel) m_btnTextLabel->setText(tr("按钮文字颜色:"));
    if (m_btnDisabledTextLabel) m_btnDisabledTextLabel->setText(tr("不可用按钮文字颜色:"));
    if (m_btnColorLabel) m_btnColorLabel->setText(tr("控件颜色:"));
    if (m_btnHoverLabel) m_btnHoverLabel->setText(tr("按钮悬浮颜色:"));
    if (m_btnPressedLabel) m_btnPressedLabel->setText(tr("按钮按下颜色:"));

    if (m_infoRadiusLabel) m_infoRadiusLabel->setText(tr("信息栏圆角:"));
    if (m_infoBgLabel) m_infoBgLabel->setText(tr("信息栏背景色:"));
    if (m_iconRadiusLabel) m_iconRadiusLabel->setText(tr("信息栏图标圆角:"));
    if (m_iconBgLabel) m_iconBgLabel->setText(tr("信息栏图标背景色:"));
    if (m_fontLabel) m_fontLabel->setText(tr("控件字体(不含预览控件):"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Preview_File_Style_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Preview_File_Style_Dialog::showDialog(
    QWidget *parent,
    int &btn_radius,
    QColor &btn_text_color,
    QColor &btn_disabled_text_color,
    QColor &btn_color,
    QColor &btn_hover_color,
    QColor &btn_pressed_color,
    int &info_radius,
    QColor &info_bg_color,
    int &icon_radius,
    QColor &icon_bg_color,
    QFont &font,
    std::function<void(int, QColor, QColor, QColor, QColor, QColor,
                       int, QColor, int, QColor, QFont)> onAccepted,
    std::function<void()> onRejected)
{
    Preview_File_Style_Dialog *dialog = new Preview_File_Style_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_btn_radius = btn_radius;
    dialog->m_btn_text_color = btn_text_color;
    dialog->m_btn_disabled_text_color = btn_disabled_text_color;
    dialog->m_btn_color = btn_color;
    dialog->m_btn_hover_color = btn_hover_color;
    dialog->m_btn_pressed_color = btn_pressed_color;

    dialog->m_info_radius = info_radius;
    dialog->m_info_bg_color = info_bg_color;
    dialog->m_icon_radius = icon_radius;
    dialog->m_icon_bg_color = icon_bg_color;
    dialog->m_font = font;

    dialog->m_btnRadiusSpin->setValue(btn_radius);
    dialog->updateColorButton(dialog->m_btnTextColorBtn, btn_text_color);
    dialog->updateColorButton(dialog->m_btnDisabledTextColorBtn, btn_disabled_text_color);
    dialog->updateColorButton(dialog->m_btnColorBtn, btn_color);
    dialog->updateColorButton(dialog->m_btnHoverColorBtn, btn_hover_color);
    dialog->updateColorButton(dialog->m_btnPressedColorBtn, btn_pressed_color);

    dialog->m_infoRadiusSpin->setValue(info_radius);
    dialog->updateColorButton(dialog->m_infoBgColorBtn, info_bg_color);
    dialog->m_iconRadiusSpin->setValue(icon_radius);
    dialog->updateColorButton(dialog->m_iconBgColorBtn, icon_bg_color);
    dialog->m_fontBtn->setText(font.family() + " " + QString::number(font.pointSizeF()));

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_btnRadiusSpin->value(),
                dialog->m_btn_text_color,
                dialog->m_btn_disabled_text_color,
                dialog->m_btn_color,
                dialog->m_btn_hover_color,
                dialog->m_btn_pressed_color,
                dialog->m_infoRadiusSpin->value(),
                dialog->m_info_bg_color,
                dialog->m_iconRadiusSpin->value(),
                dialog->m_icon_bg_color,
                dialog->m_font
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
