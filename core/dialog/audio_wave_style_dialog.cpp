#include "audio_wave_style_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"

Audio_Wave_Style_Dialog::Audio_Wave_Style_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Audio_Wave_Style_Dialog::initUI()
{
    setWindowTitle(tr("音频示波图样式设置"));

    QFormLayout *formLayout = new QFormLayout;

    {
        m_leftLabel = new QLabel(tr("左波颜色:"));
        m_leftColorBtn = new QPushButton;
        m_leftColorBtn->setFixedSize(40, 40);
        updateColorButton(m_leftColorBtn, m_left_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_leftLabel);
        layout->addWidget(m_leftColorBtn);
        formLayout->addRow(layout);
        connect(m_leftColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_left_color, this, tr("左波颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_left_color = color;
                updateColorButton(m_leftColorBtn, color);
            }
        });
    }
    {
        m_rightLabel = new QLabel(tr("右波颜色:"));
        m_rightColorBtn = new QPushButton;
        m_rightColorBtn->setFixedSize(40, 40);
        updateColorButton(m_rightColorBtn, m_right_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_rightLabel);
        layout->addWidget(m_rightColorBtn);
        formLayout->addRow(layout);
        connect(m_rightColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_right_color, this, tr("右波颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_right_color = color;
                updateColorButton(m_rightColorBtn, color);
            }
        });
    }
    {
        m_currentPosLabel = new QLabel(tr("标线颜色:"));
        m_currentPosColorBtn = new QPushButton;
        m_currentPosColorBtn->setFixedSize(40, 40);
        updateColorButton(m_currentPosColorBtn, m_currentPos_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_currentPosLabel);
        layout->addWidget(m_currentPosColorBtn);
        formLayout->addRow(layout);
        connect(m_currentPosColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_currentPos_color, this, tr("标线颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_currentPos_color = color;
                updateColorButton(m_currentPosColorBtn, color);
            }
        });
    }
    {
        m_barLabel = new QLabel(tr("上下栏背景颜色:"));
        m_barColorBtn = new QPushButton;
        m_barColorBtn->setFixedSize(40, 40);
        updateColorButton(m_barColorBtn, m_bar_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_barLabel);
        layout->addWidget(m_barColorBtn);
        formLayout->addRow(layout);
        connect(m_barColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_bar_color, this, tr("上下栏背景颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_bar_color = color;
                updateColorButton(m_barColorBtn, color);
            }
        });
    }
    {
        m_arrowLabel = new QLabel(tr("箭头颜色:"));
        m_arrowColorBtn = new QPushButton;
        m_arrowColorBtn->setFixedSize(40, 40);
        updateColorButton(m_arrowColorBtn, m_arrow_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_arrowLabel);
        layout->addWidget(m_arrowColorBtn);
        formLayout->addRow(layout);
        connect(m_arrowColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_arrow_color, this, tr("箭头颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_arrow_color = color;
                updateColorButton(m_arrowColorBtn, color);
            }
        });
    }
    {
        m_arrowHoverLabel = new QLabel(tr("箭头悬停颜色:"));
        m_arrowHoverColorBtn = new QPushButton;
        m_arrowHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_arrowHoverColorBtn, m_arrow_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_arrowHoverLabel);
        layout->addWidget(m_arrowHoverColorBtn);
        formLayout->addRow(layout);
        connect(m_arrowHoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_arrow_hover_color, this, tr("箭头悬停颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_arrow_hover_color = color;
                updateColorButton(m_arrowHoverColorBtn, color);
            }
        });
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
void Audio_Wave_Style_Dialog::translateUI()
{
    setWindowTitle(tr("音频示波图样式设置"));
    if (m_leftLabel) m_leftLabel->setText(tr("左波颜色:"));
    if (m_rightLabel) m_rightLabel->setText(tr("右波颜色:"));
    if (m_currentPosLabel) m_currentPosLabel->setText(tr("标线颜色:"));
    if (m_barLabel) m_barLabel->setText(tr("上下栏背景颜色:"));
    if (m_arrowLabel) m_arrowLabel->setText(tr("箭头颜色:"));
    if (m_arrowHoverLabel) m_arrowHoverLabel->setText(tr("箭头悬停颜色:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Audio_Wave_Style_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Audio_Wave_Style_Dialog::showDialog(
    QWidget *parent,
    QColor &left_color,
    QColor &right_color,
    QColor &currentPos_color,
    QColor &bar_color,
    QColor &arrow_color,
    QColor &arrow_hover_color,
    std::function<void(QColor, QColor, QColor, QColor, QColor, QColor)> onAccepted,
    std::function<void()> onRejected)
{
    Audio_Wave_Style_Dialog *dialog = new Audio_Wave_Style_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_left_color = left_color;
    dialog->m_right_color = right_color;
    dialog->m_currentPos_color = currentPos_color;
    dialog->m_bar_color = bar_color;
    dialog->m_arrow_color = arrow_color;
    dialog->m_arrow_hover_color = arrow_hover_color;

    dialog->updateColorButton(dialog->m_leftColorBtn, left_color);
    dialog->updateColorButton(dialog->m_rightColorBtn, right_color);
    dialog->updateColorButton(dialog->m_currentPosColorBtn, currentPos_color);
    dialog->updateColorButton(dialog->m_barColorBtn, bar_color);
    dialog->updateColorButton(dialog->m_arrowColorBtn, arrow_color);
    dialog->updateColorButton(dialog->m_arrowHoverColorBtn, arrow_hover_color);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(dialog->m_left_color, dialog->m_right_color, dialog->m_currentPos_color,
                       dialog->m_bar_color, dialog->m_arrow_color, dialog->m_arrow_hover_color);
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
