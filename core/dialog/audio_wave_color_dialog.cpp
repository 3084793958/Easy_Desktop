#include "audio_wave_color_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"

Audio_Wave_Color_Dialog::Audio_Wave_Color_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}

void Audio_Wave_Color_Dialog::initUI()
{
    setWindowTitle(tr("音频波形颜色设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;

    {
        m_line1Label = new QLabel;
        m_line1ColorBtn = new QPushButton;
        m_line1ColorBtn->setFixedSize(40, 40);
        updateColorButton(m_line1ColorBtn, m_line1_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_line1Label);
        layout->addWidget(m_line1ColorBtn);
        leftLayout->addRow(layout);
        connect(m_line1ColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_line1_color, this, m_use_peaks ? tr("左声道峰值颜色") : tr("左声道颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_line1_color = color;
                updateColorButton(m_line1ColorBtn, color);
            }
        });
    }
    {
        m_line2Label = new QLabel;
        m_line2ColorBtn = new QPushButton;
        m_line2ColorBtn->setFixedSize(40, 40);
        updateColorButton(m_line2ColorBtn, m_line2_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_line2Label);
        layout->addWidget(m_line2ColorBtn);
        leftLayout->addRow(layout);
        connect(m_line2ColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_line2_color, this, m_use_peaks ? tr("右声道峰值颜色") : tr("右声道颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_line2_color = color;
                updateColorButton(m_line2ColorBtn, color);
            }
        });
    }


    m_valleyContainer = new QWidget;
    QFormLayout *valleyLayout = new QFormLayout(m_valleyContainer);
    valleyLayout->setContentsMargins(0, 0, 0, 0);
    {
        m_line3Label = new QLabel(tr("左声道谷值颜色:"));
        m_line3ColorBtn = new QPushButton;
        m_line3ColorBtn->setFixedSize(40, 40);
        updateColorButton(m_line3ColorBtn, m_line3_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_line3Label);
        layout->addWidget(m_line3ColorBtn);
        valleyLayout->addRow(layout);
        connect(m_line3ColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_line3_color, this, tr("左声道谷值颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_line3_color = color;
                updateColorButton(m_line3ColorBtn, color);
            }
        });
    }
    {
        m_line4Label = new QLabel(tr("右声道谷值颜色:"));
        m_line4ColorBtn = new QPushButton;
        m_line4ColorBtn->setFixedSize(40, 40);
        updateColorButton(m_line4ColorBtn, m_line4_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_line4Label);
        layout->addWidget(m_line4ColorBtn);
        valleyLayout->addRow(layout);
        connect(m_line4ColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_line4_color, this, tr("右声道谷值颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_line4_color = color;
                updateColorButton(m_line4ColorBtn, color);
            }
        });
    }
    rightLayout->addRow(m_valleyContainer);

    updatePeakLabels();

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
void Audio_Wave_Color_Dialog::translateUI()
{
    setWindowTitle(tr("音频波形颜色设置"));
    updatePeakLabels();
    if (m_line3Label) m_line3Label->setText(tr("左声道谷值颜色:"));
    if (m_line4Label) m_line4Label->setText(tr("右声道谷值颜色:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Audio_Wave_Color_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Audio_Wave_Color_Dialog::updatePeakLabels()
{
    if (m_line1Label)
    {
        QString text = m_use_peaks ? tr("左声道峰值颜色:") : tr("左声道颜色:");
        m_line1Label->setText(text);
    }
    if (m_line2Label)
    {
        QString text = m_use_peaks ? tr("右声道峰值颜色:") : tr("右声道颜色:");
        m_line2Label->setText(text);
    }
}
void Audio_Wave_Color_Dialog::showDialog(
    QWidget *parent,
    QColor &line1_color,
    QColor &line2_color,
    QColor &line3_color,
    QColor &line4_color,
    bool use_peaks,
    std::function<void(QColor, QColor, QColor, QColor)> onAccepted,
    std::function<void()> onRejected)
{
    Audio_Wave_Color_Dialog *dialog = new Audio_Wave_Color_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_line1_color = line1_color;
    dialog->m_line2_color = line2_color;
    dialog->m_line3_color = line3_color;
    dialog->m_line4_color = line4_color;
    dialog->m_use_peaks = use_peaks;

    dialog->updateColorButton(dialog->m_line1ColorBtn, line1_color);
    dialog->updateColorButton(dialog->m_line2ColorBtn, line2_color);
    dialog->updateColorButton(dialog->m_line3ColorBtn, line3_color);
    dialog->updateColorButton(dialog->m_line4ColorBtn, line4_color);

    if (dialog->m_valleyContainer) dialog->m_valleyContainer->setVisible(use_peaks);

    dialog->updatePeakLabels();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_line1_color,
                dialog->m_line2_color,
                dialog->m_line3_color,
                dialog->m_line4_color
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
