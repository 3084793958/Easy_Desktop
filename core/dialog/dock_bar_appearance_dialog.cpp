#include "dock_bar_appearance_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include "core/tools/trans/trans_sender.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <climits>

Dock_Bar_Appearance_Dialog::Dock_Bar_Appearance_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Dock_Bar_Appearance_Dialog::initUI()
{
    setWindowTitle(tr("边栏外观设置"));

    QFormLayout *formLayout = new QFormLayout;
    {
        m_dockEdgeLabel = new QLabel(tr("停靠位置:"));
        m_dockEdgeCombo = new QComboBox;
        m_dockEdgeCombo->addItem(tr("上"), 0);
        m_dockEdgeCombo->addItem(tr("下"), 1);
        m_dockEdgeCombo->addItem(tr("左"), 2);
        m_dockEdgeCombo->addItem(tr("右"), 3);
        m_dockEdgeCombo->setCurrentIndex(0);
        formLayout->addRow(m_dockEdgeLabel, m_dockEdgeCombo);
    }
    {
        m_bgLabel = new QLabel(tr("背景色:"));
        m_bgBtn = new QPushButton;
        m_bgBtn->setFixedSize(40, 40);
        updateColorButton(m_bgBtn, m_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_bgLabel);
        layout->addWidget(m_bgBtn);
        formLayout->addRow(layout);
        connect(m_bgBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_bg_color, this, tr("背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_bg_color = color;
                updateColorButton(m_bgBtn, color);
            }
        });
    }
    {
        m_textLabel = new QLabel(tr("文字色:"));
        m_textBtn = new QPushButton;
        m_textBtn->setFixedSize(40, 40);
        updateColorButton(m_textBtn, m_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_textLabel);
        layout->addWidget(m_textBtn);
        formLayout->addRow(layout);
        connect(m_textBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_text_color, this, tr("文字色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_text_color = color;
                updateColorButton(m_textBtn, color);
            }
        });
    }
    {
        m_hoverTextLabel = new QLabel(tr("悬浮文字色:"));
        m_hoverTextBtn = new QPushButton;
        m_hoverTextBtn->setFixedSize(40, 40);
        updateColorButton(m_hoverTextBtn, m_hover_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_hoverTextLabel);
        layout->addWidget(m_hoverTextBtn);
        formLayout->addRow(layout);
        connect(m_hoverTextBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_hover_text_color, this, tr("悬浮文字色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_hover_text_color = color;
                updateColorButton(m_hoverTextBtn, color);
            }
        });
    }
    {
        m_disabledTextLabel = new QLabel(tr("禁用文字色:"));
        m_disabledTextBtn = new QPushButton;
        m_disabledTextBtn->setFixedSize(40, 40);
        updateColorButton(m_disabledTextBtn, m_disabled_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_disabledTextLabel);
        layout->addWidget(m_disabledTextBtn);
        formLayout->addRow(layout);
        connect(m_disabledTextBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_disabled_text_color, this, tr("禁用文字色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_disabled_text_color = color;
                updateColorButton(m_disabledTextBtn, color);
            }
        });
    }
    {
        m_radiusLabel = new QLabel(tr("圆角:"));
        m_radiusSpin = new QSpinBox;
        m_radiusSpin->setRange(0, INT_MAX);
        m_radiusSpin->setSingleStep(1);
        m_radiusSpin->setValue(m_radius);
        formLayout->addRow(m_radiusLabel, m_radiusSpin);
    }
    {
        m_fontLabel = new QLabel(tr("字体:"));
        m_fontBtn = new QPushButton;
        m_fontBtn->setFixedHeight(30);
        updateWidgets();
        connect(m_fontBtn, &QPushButton::clicked, this, &Dock_Bar_Appearance_Dialog::onFontButtonClicked);
        formLayout->addRow(m_fontLabel, m_fontBtn);
    }

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    translateUI();
}
void Dock_Bar_Appearance_Dialog::translateUI()
{
    setWindowTitle(tr("边栏外观设置"));
    if (m_dockEdgeLabel)
    {
        m_dockEdgeLabel->setText(tr("停靠位置:"));
    }
    if (m_dockEdgeCombo)
    {
        m_dockEdgeCombo->setItemText(0, tr("上"));
        m_dockEdgeCombo->setItemText(1, tr("下"));
        m_dockEdgeCombo->setItemText(2, tr("左"));
        m_dockEdgeCombo->setItemText(3, tr("右"));
    }
    if (m_bgLabel)
    {
        m_bgLabel->setText(tr("背景色:"));
    }
    if (m_textLabel)
    {
        m_textLabel->setText(tr("文字色:"));
    }
    if (m_hoverTextLabel)
    {
        m_hoverTextLabel->setText(tr("悬浮文字色:"));
    }
    if (m_disabledTextLabel)
    {
        m_disabledTextLabel->setText(tr("禁用文字色:"));
    }
    if (m_radiusLabel)
    {
        m_radiusLabel->setText(tr("圆角:"));
    }
    if (m_fontLabel)
    {
        m_fontLabel->setText(tr("字体:"));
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
void Dock_Bar_Appearance_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Dock_Bar_Appearance_Dialog::updateWidgets()
{
    if (m_fontBtn)
    {
        QString text = m_font.family() + " " + QString::number(m_font.pointSizeF(), 'f', 1) + "pt";
        m_fontBtn->setText(text);
    }
}
void Dock_Bar_Appearance_Dialog::onFontButtonClicked()
{
    Double_Font_Dialog::showDialog(nullptr, m_font, [this](QFont newFont)
    {
        m_font = newFont;
        updateWidgets();
    }, nullptr);
}
void Dock_Bar_Appearance_Dialog::showDialog(
    QWidget *parent,
    QColor &bg_color,
    QColor &text_color,
    QColor &hover_text_color,
    QColor &disabled_text_color,
    int &radius,
    QFont &font,
    int &dock_edge,
    std::function<void(QColor, QColor, QColor, QColor, int, QFont, int)> onAccepted,
    std::function<void()> onRejected)
{
    Dock_Bar_Appearance_Dialog *dialog = new Dock_Bar_Appearance_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_bg_color = bg_color;
    dialog->m_text_color = text_color;
    dialog->m_hover_text_color = hover_text_color;
    dialog->m_disabled_text_color = disabled_text_color;
    dialog->m_radius = radius;
    dialog->m_font = font;
    dialog->m_dock_edge = dock_edge;

    dialog->updateColorButton(dialog->m_bgBtn, bg_color);
    dialog->updateColorButton(dialog->m_textBtn, text_color);
    dialog->updateColorButton(dialog->m_hoverTextBtn, hover_text_color);
    dialog->updateColorButton(dialog->m_disabledTextBtn, disabled_text_color);
    dialog->m_radiusSpin->setValue(radius);
    dialog->updateWidgets();
    const int idx = dialog->m_dockEdgeCombo->findData(dock_edge);
    if (idx >= 0)
    {
        dialog->m_dockEdgeCombo->setCurrentIndex(idx);
    }

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(dialog->m_bg_color,
                       dialog->m_text_color,
                       dialog->m_hover_text_color,
                       dialog->m_disabled_text_color,
                       dialog->m_radiusSpin->value(),
                       dialog->m_font,
                       dialog->m_dockEdgeCombo->currentData().toInt());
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
