#include "visual_chart_settings_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QColorDialog>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"

#include "core/nostylecontrol/no_style_combobox.h"

Visual_Chart_Settings_Dialog::Visual_Chart_Settings_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Visual_Chart_Settings_Dialog::initUI()
{
    setWindowTitle(tr("图表设置"));

    QFormLayout *formLayout = new QFormLayout;

    m_xNumSpin = new QSpinBox;
    m_xNumSpin->setRange(2, 1024);
    m_xNumSpin->setValue(m_settings.x_num);
    m_xNumSpin->setFixedSize(150, 40);
    m_xLabel = new QLabel(tr("X轴刻度数:"));
    formLayout->addRow(m_xLabel, m_xNumSpin);

    m_yNumSpin = new QSpinBox;
    m_yNumSpin->setRange(2, 1024);
    m_yNumSpin->setValue(m_settings.y_num);
    m_yNumSpin->setFixedSize(150, 40);
    m_yLabel = new QLabel(tr("Y轴刻度数:"));
    formLayout->addRow(m_yLabel, m_yNumSpin);

    {
        QHBoxLayout *layout = new QHBoxLayout;
        m_gridColorBtn = new QPushButton;
        m_gridColorBtn->setFixedSize(40, 40);
        updateColorButton(m_gridColorBtn, m_settings.grid_color);
        connect(m_gridColorBtn, &QPushButton::clicked, this, &Visual_Chart_Settings_Dialog::onGridColorClicked);
        m_gridLabel = new QLabel(tr("网格颜色:"));
        layout->addWidget(m_gridLabel);
        layout->addWidget(m_gridColorBtn);
        formLayout->addRow(layout);
    }

    {
        QHBoxLayout *layout = new QHBoxLayout;
        m_textColorBtn = new QPushButton;
        m_textColorBtn->setFixedSize(40, 40);
        updateColorButton(m_textColorBtn, m_settings.text_color);
        connect(m_textColorBtn, &QPushButton::clicked, this, &Visual_Chart_Settings_Dialog::onTextColorClicked);
        m_textLabel = new QLabel(tr("文字颜色:"));
        layout->addWidget(m_textLabel);
        layout->addWidget(m_textColorBtn);
        formLayout->addRow(layout);
    }

    {
        QHBoxLayout *layout = new QHBoxLayout;
        m_focusColorBtn = new QPushButton;
        m_focusColorBtn->setFixedSize(40, 40);
        updateColorButton(m_focusColorBtn, m_settings.focus_color);
        connect(m_focusColorBtn, &QPushButton::clicked, this, &Visual_Chart_Settings_Dialog::onFocusColorClicked);
        m_focusLabel = new QLabel(tr("高亮颜色:"));
        layout->addWidget(m_focusLabel);
        layout->addWidget(m_focusColorBtn);
        formLayout->addRow(layout);
    }

    m_legendPosCombo = new No_Style_ComboBox;
    m_legendPosCombo->addItem(tr("上"), 0);
    m_legendPosCombo->addItem(tr("下"), 1);
    m_legendPosCombo->addItem(tr("左"), 2);
    m_legendPosCombo->addItem(tr("右"), 3);
    int idx = m_legendPosCombo->findData(m_settings.legend_pos);
    if (idx >= 0)
    {
        m_legendPosCombo->setCurrentIndex(idx);
    }
    m_legendPosLabel = new QLabel(tr("图例位置:"));
    formLayout->addRow(m_legendPosLabel, m_legendPosCombo);

    m_legendStyleCombo = new No_Style_ComboBox;
    m_legendStyleCombo->addItem(tr("圆角式"), 0);
    m_legendStyleCombo->addItem(tr("非圆角式"), 1);
    idx = m_legendStyleCombo->findData(m_settings.legend_style);
    if (idx >= 0)
    {
        m_legendStyleCombo->setCurrentIndex(idx);
    }
    m_legendStyleLabel = new QLabel(tr("图例风格:"));
    formLayout->addRow(m_legendStyleLabel, m_legendStyleCombo);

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
void Visual_Chart_Settings_Dialog::translateUI()
{
    setWindowTitle(tr("图表设置"));

    if (m_xLabel) m_xLabel->setText(tr("X轴刻度数:"));
    if (m_yLabel) m_yLabel->setText(tr("Y轴刻度数:"));
    if (m_gridLabel) m_gridLabel->setText(tr("网格颜色:"));
    if (m_textLabel) m_textLabel->setText(tr("文字颜色:"));
    if (m_focusLabel) m_focusLabel->setText(tr("高亮颜色:"));
    if (m_legendPosLabel) m_legendPosLabel->setText(tr("图例位置:"));
    if (m_legendStyleLabel) m_legendStyleLabel->setText(tr("图例风格:"));

    if (m_legendPosCombo)
    {
        int oldPos = m_legendPosCombo->currentData().toInt();
        m_legendPosCombo->clear();
        m_legendPosCombo->addItem(tr("上"), 0);
        m_legendPosCombo->addItem(tr("下"), 1);
        m_legendPosCombo->addItem(tr("左"), 2);
        m_legendPosCombo->addItem(tr("右"), 3);
        int idx = m_legendPosCombo->findData(oldPos);
        if (idx >= 0)
        {
            m_legendPosCombo->setCurrentIndex(idx);
        }
    }

    if (m_legendStyleCombo)
    {
        int oldStyle = m_legendStyleCombo->currentData().toInt();
        m_legendStyleCombo->clear();
        m_legendStyleCombo->addItem(tr("圆角式"), 0);
        m_legendStyleCombo->addItem(tr("非圆角式"), 1);
        int idx = m_legendStyleCombo->findData(oldStyle);
        if (idx >= 0)
        {
            m_legendStyleCombo->setCurrentIndex(idx);
        }
    }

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

    if (m_gridColorBtn) updateColorButton(m_gridColorBtn, m_settings.grid_color);
    if (m_textColorBtn) updateColorButton(m_textColorBtn, m_settings.text_color);
    if (m_focusColorBtn) updateColorButton(m_focusColorBtn, m_settings.focus_color);
}
void Visual_Chart_Settings_Dialog::updateColorButton(QPushButton *button, const QColor &color)
{
    QString style = QString("background-color: rgba(%1, %2, %3, %4);border-radius: 10px 10px").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
    button->setStyleSheet(style);
    button->setToolTip(tr("rgba(%1,%2,%3,%4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha()));
}
void Visual_Chart_Settings_Dialog::onGridColorClicked()
{
    QColor color = QColorDialog::getColor(m_settings.grid_color, nullptr, tr("设置网格颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_settings.grid_color = color;
        updateColorButton(m_gridColorBtn, color);
    }
}
void Visual_Chart_Settings_Dialog::onTextColorClicked()
{
    QColor color = QColorDialog::getColor(m_settings.text_color, nullptr, tr("设置文字颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_settings.text_color = color;
        updateColorButton(m_textColorBtn, color);
    }
}
void Visual_Chart_Settings_Dialog::onFocusColorClicked()
{
    QColor color = QColorDialog::getColor(m_settings.focus_color, nullptr, tr("设置高亮颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_settings.focus_color = color;
        updateColorButton(m_focusColorBtn, color);
    }
}
Visual_Chart_Settings_Dialog::Settings Visual_Chart_Settings_Dialog::getSettings() const
{
    Settings settings;
    settings.x_num = m_xNumSpin->value();
    settings.y_num = m_yNumSpin->value();
    settings.grid_color = m_settings.grid_color;
    settings.text_color = m_settings.text_color;
    settings.focus_color = m_settings.focus_color;
    settings.legend_pos = static_cast<short>(m_legendPosCombo->currentData().toInt());
    settings.legend_style = m_legendStyleCombo->currentData().toInt();
    return settings;
}
void Visual_Chart_Settings_Dialog::showDialog(QWidget *parent, Settings &settings, std::function<void(const Settings &)> onAccepted, std::function<void()> onRejected)
{
    Visual_Chart_Settings_Dialog *dialog = new Visual_Chart_Settings_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    dialog->setModal(false);

    dialog->m_xNumSpin->setValue(settings.x_num);
    dialog->m_yNumSpin->setValue(settings.y_num);
    dialog->m_settings.grid_color = settings.grid_color;
    dialog->updateColorButton(dialog->m_gridColorBtn, settings.grid_color);
    dialog->m_settings.text_color = settings.text_color;
    dialog->updateColorButton(dialog->m_textColorBtn, settings.text_color);
    dialog->m_settings.focus_color = settings.focus_color;
    dialog->updateColorButton(dialog->m_focusColorBtn, settings.focus_color);

    int idx = dialog->m_legendPosCombo->findData(settings.legend_pos);
    if (idx >= 0)
    {
        dialog->m_legendPosCombo->setCurrentIndex(idx);
    }
    idx = dialog->m_legendStyleCombo->findData(settings.legend_style);
    if (idx >= 0)
    {
        dialog->m_legendStyleCombo->setCurrentIndex(idx);
    }

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        Settings result = dialog->getSettings();
        if (onAccepted)
        {
            onAccepted(result);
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

Visual_Chart_Settings_Dialog::Settings::Settings()
{}
Visual_Chart_Settings_Dialog::Settings::Settings(int m_x_num, int m_y_num,
                                                 QColor m_gird_color, QColor m_text_color, QColor m_focus_color,
                                                 short m_legend_pos, int m_legend_style)
    :x_num(m_x_num)
    ,y_num(m_y_num)
    ,grid_color(m_gird_color)
    ,text_color(m_text_color)
    ,focus_color(m_focus_color)
    ,legend_pos(m_legend_pos)
    ,legend_style(m_legend_style)
{}
