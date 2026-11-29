#include "three_color_widget_appearance_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <climits>

#include "core/tools/trans/trans_sender.h"

Three_Color_Widget_Appearance_Dialog::Three_Color_Widget_Appearance_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}

void Three_Color_Widget_Appearance_Dialog::initUI()
{
    setWindowTitle(tr("设置外观"));

    QFormLayout *formLayout = new QFormLayout;

    m_radiusLabel = new QLabel(tr("圆角:"));
    m_radiusSpin = new QSpinBox;
    m_radiusSpin->setRange(0, INT_MAX);
    m_radiusSpin->setSingleStep(1);
    m_radiusSpin->setValue(m_radius);
    m_radiusSpin->setFixedSize(150, 40);
    formLayout->addRow(m_radiusLabel, m_radiusSpin);

    {
        QHBoxLayout *layout = new QHBoxLayout;
        m_basicLabel = new QLabel(tr("基础色:"));
        m_basicColorBtn = new QPushButton;
        m_basicColorBtn->setFixedSize(40, 40);
        updateColorButton(m_basicColorBtn, m_basic_color);
        layout->addWidget(m_basicLabel);
        layout->addWidget(m_basicColorBtn);
        formLayout->addRow(layout);
        connect(m_basicColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_basic_color, this, tr("基础色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_basic_color = color;
                updateColorButton(m_basicColorBtn, color);
            }
        });
    }

    {
        QHBoxLayout *layout = new QHBoxLayout;
        m_pressLabel = new QLabel(tr("按下色:"));
        m_pressColorBtn = new QPushButton;
        m_pressColorBtn->setFixedSize(40, 40);
        updateColorButton(m_pressColorBtn, m_press_color);
        layout->addWidget(m_pressLabel);
        layout->addWidget(m_pressColorBtn);
        formLayout->addRow(layout);
        connect(m_pressColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_press_color, this, tr("按下色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_press_color = color;
                updateColorButton(m_pressColorBtn, color);
            }
        });
    }

    {
        QHBoxLayout *layout = new QHBoxLayout;
        m_hoverLabel = new QLabel(tr("悬停色:"));
        m_hoverColorBtn = new QPushButton;
        m_hoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_hoverColorBtn, m_hover_color);
        layout->addWidget(m_hoverLabel);
        layout->addWidget(m_hoverColorBtn);
        formLayout->addRow(layout);
        connect(m_hoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_hover_color, this, tr("悬停色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_hover_color = color;
                updateColorButton(m_hoverColorBtn, color);
            }
        });
    }

    {
        m_showCloseLabel = new QLabel(tr("显示关闭按钮:"));
        m_showCloseCheck = new QCheckBox;
        m_showCloseCheck->setChecked(m_show_close_button);
        formLayout->addRow(m_showCloseLabel, m_showCloseCheck);
    }

    {
        m_closePosLabel = new QLabel(tr("关闭按钮位置:"));
        m_closePosCombo = new QComboBox;
        m_closePosCombo->addItem(tr("左上"), 0);
        m_closePosCombo->addItem(tr("右上"), 1);
        m_closePosCombo->addItem(tr("左下"), 2);
        m_closePosCombo->addItem(tr("右下"), 3);
        int idx = m_closePosCombo->findData(m_close_button_pos);
        if (idx >= 0)
        {
            m_closePosCombo->setCurrentIndex(idx);
        }
        formLayout->addRow(m_closePosLabel, m_closePosCombo);
    }

    {
        m_showSelectLabel = new QLabel(tr("允许选择:"));
        m_showSelectCheck = new QCheckBox;
        m_showSelectCheck->setChecked(m_show_select_button);
        formLayout->addRow(m_showSelectLabel, m_showSelectCheck);
    }

    {
        m_selectPosLabel = new QLabel(tr("选择按钮位置:"));
        m_selectPosCombo = new QComboBox;
        m_selectPosCombo->addItem(tr("左上"), 0);
        m_selectPosCombo->addItem(tr("右上"), 1);
        m_selectPosCombo->addItem(tr("左下"), 2);
        m_selectPosCombo->addItem(tr("右下"), 3);
        int idx = m_selectPosCombo->findData(m_select_button_pos);
        if (idx >= 0)
        {
            m_selectPosCombo->setCurrentIndex(idx);
        }
        formLayout->addRow(m_selectPosLabel, m_selectPosCombo);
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

void Three_Color_Widget_Appearance_Dialog::translateUI()
{
    setWindowTitle(tr("设置外观"));
    if (m_radiusLabel) m_radiusLabel->setText(tr("圆角:"));
    if (m_basicLabel) m_basicLabel->setText(tr("基础色:"));
    if (m_pressLabel) m_pressLabel->setText(tr("按下色:"));
    if (m_hoverLabel) m_hoverLabel->setText(tr("悬停色:"));
    if (m_showCloseLabel) m_showCloseLabel->setText(tr("显示关闭按钮:"));
    if (m_closePosLabel) m_closePosLabel->setText(tr("关闭按钮位置:"));
    if (m_showSelectLabel) m_showSelectLabel->setText(tr("允许选择:"));
    if (m_selectPosLabel) m_selectPosLabel->setText(tr("选择按钮位置:"));
    if (m_closePosCombo)
    {
        m_closePosCombo->setItemText(0, tr("左上"));
        m_closePosCombo->setItemText(1, tr("右上"));
        m_closePosCombo->setItemText(2, tr("左下"));
        m_closePosCombo->setItemText(3, tr("右下"));
    }
    if (m_selectPosCombo)
    {
        m_selectPosCombo->setItemText(0, tr("左上"));
        m_selectPosCombo->setItemText(1, tr("右上"));
        m_selectPosCombo->setItemText(2, tr("左下"));
        m_selectPosCombo->setItemText(3, tr("右下"));
    }
    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}

void Three_Color_Widget_Appearance_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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

void Three_Color_Widget_Appearance_Dialog::showDialog(
    QWidget *parent,
    int &radius,
    QColor &basic_color,
    QColor &press_color,
    QColor &hover_color,
    bool &show_close_button,
    int &close_button_pos,
    bool &show_select_button,
    int &select_button_pos,
    std::function<void(int, QColor, QColor, QColor, bool, int, bool, int)> onAccepted,
    std::function<void()> onRejected)
{
    Three_Color_Widget_Appearance_Dialog *dialog = new Three_Color_Widget_Appearance_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_radius = radius;
    dialog->m_basic_color = basic_color;
    dialog->m_press_color = press_color;
    dialog->m_hover_color = hover_color;
    dialog->m_show_close_button = show_close_button;
    dialog->m_close_button_pos = close_button_pos;
    dialog->m_show_select_button = show_select_button;
    dialog->m_select_button_pos = select_button_pos;

    dialog->m_radiusSpin->setValue(radius);
    dialog->updateColorButton(dialog->m_basicColorBtn, basic_color);
    dialog->updateColorButton(dialog->m_pressColorBtn, press_color);
    dialog->updateColorButton(dialog->m_hoverColorBtn, hover_color);
    dialog->m_showCloseCheck->setChecked(show_close_button);
    dialog->m_showSelectCheck->setChecked(show_select_button);
    int closeIdx = dialog->m_closePosCombo->findData(close_button_pos);
    if (closeIdx >= 0)
    {
        dialog->m_closePosCombo->setCurrentIndex(closeIdx);
    }
    int selectIdx = dialog->m_selectPosCombo->findData(select_button_pos);
    if (selectIdx >= 0)
    {
        dialog->m_selectPosCombo->setCurrentIndex(selectIdx);
    }

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_radiusSpin->value(),
                dialog->m_basic_color,
                dialog->m_press_color,
                dialog->m_hover_color,
                dialog->m_showCloseCheck->isChecked(),
                dialog->m_closePosCombo->currentData().toInt(),
                dialog->m_showSelectCheck->isChecked(),
                dialog->m_selectPosCombo->currentData().toInt()
            );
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