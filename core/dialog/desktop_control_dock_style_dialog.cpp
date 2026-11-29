#include "desktop_control_dock_style_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <climits>

#include "core/tools/trans/trans_sender.h"

Desktop_Control_Dock_Style_Dialog::Desktop_Control_Dock_Style_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}

void Desktop_Control_Dock_Style_Dialog::initUI()
{
    setWindowTitle(tr("样式设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;

    //左列颜色
    {
        m_bgLabel = new QLabel(tr("背景颜色:"));
        m_bgColorBtn = new QPushButton;
        m_bgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_bgColorBtn, m_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_bgLabel);
        layout->addWidget(m_bgColorBtn);
        leftLayout->addRow(layout);
        connect(m_bgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_bg_color, this, tr("背景颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_bg_color = color;
                updateColorButton(m_bgColorBtn, color);
            }
        });
    }
    {
        m_buttonLabel = new QLabel(tr("按钮颜色:"));
        m_buttonColorBtn = new QPushButton;
        m_buttonColorBtn->setFixedSize(40, 40);
        updateColorButton(m_buttonColorBtn, m_button_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_buttonLabel);
        layout->addWidget(m_buttonColorBtn);
        leftLayout->addRow(layout);
        connect(m_buttonColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_button_color, this, tr("按钮颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_button_color = color;
                updateColorButton(m_buttonColorBtn, color);
            }
        });
    }
    {
        m_buttonPressedLabel = new QLabel(tr("按钮按下颜色:"));
        m_buttonPressedColorBtn = new QPushButton;
        m_buttonPressedColorBtn->setFixedSize(40, 40);
        updateColorButton(m_buttonPressedColorBtn, m_button_pressed_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_buttonPressedLabel);
        layout->addWidget(m_buttonPressedColorBtn);
        leftLayout->addRow(layout);
        connect(m_buttonPressedColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_button_pressed_color, this, tr("按钮按下颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_button_pressed_color = color;
                updateColorButton(m_buttonPressedColorBtn, color);
            }
        });
    }
    {
        m_buttonHoverLabel = new QLabel(tr("按钮悬浮颜色:"));
        m_buttonHoverColorBtn = new QPushButton;
        m_buttonHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_buttonHoverColorBtn, m_button_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_buttonHoverLabel);
        layout->addWidget(m_buttonHoverColorBtn);
        leftLayout->addRow(layout);
        connect(m_buttonHoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_button_hover_color, this, tr("按钮悬浮颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_button_hover_color = color;
                updateColorButton(m_buttonHoverColorBtn, color);
            }
        });
    }

    //右列
    m_windowRadiusLabel = new QLabel(tr("窗口圆角:"));
    m_windowRadiusSpin = new QSpinBox;
    m_windowRadiusSpin->setRange(0, INT_MAX);
    m_windowRadiusSpin->setSingleStep(1);
    m_windowRadiusSpin->setValue(m_window_radius);
    m_windowRadiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_windowRadiusLabel, m_windowRadiusSpin);

    m_buttonRadiusLabel = new QLabel(tr("按钮圆角:"));
    m_buttonRadiusSpin = new QSpinBox;
    m_buttonRadiusSpin->setRange(0, INT_MAX);
    m_buttonRadiusSpin->setSingleStep(1);
    m_buttonRadiusSpin->setValue(m_button_radius);
    m_buttonRadiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_buttonRadiusLabel, m_buttonRadiusSpin);

    m_buttonLengthLabel = new QLabel(tr("按钮长度:"));
    m_buttonLengthSpin = new QSpinBox;
    m_buttonLengthSpin->setRange(0, INT_MAX);
    m_buttonLengthSpin->setSingleStep(1);
    m_buttonLengthSpin->setValue(m_button_length);
    m_buttonLengthSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_buttonLengthLabel, m_buttonLengthSpin);

    m_buttonSpaceLabel = new QLabel(tr("按钮间距:"));
    m_buttonSpaceSpin = new QSpinBox;
    m_buttonSpaceSpin->setRange(0, INT_MAX);
    m_buttonSpaceSpin->setSingleStep(1);
    m_buttonSpaceSpin->setValue(m_button_space);
    m_buttonSpaceSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_buttonSpaceLabel, m_buttonSpaceSpin);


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
void Desktop_Control_Dock_Style_Dialog::translateUI()
{
    setWindowTitle(tr("样式设置"));

    if (m_bgLabel) m_bgLabel->setText(tr("背景颜色:"));
    if (m_buttonLabel) m_buttonLabel->setText(tr("按钮颜色:"));
    if (m_buttonPressedLabel) m_buttonPressedLabel->setText(tr("按钮按下颜色:"));
    if (m_buttonHoverLabel) m_buttonHoverLabel->setText(tr("按钮悬浮颜色:"));
    if (m_windowRadiusLabel) m_windowRadiusLabel->setText(tr("窗口圆角:"));
    if (m_buttonRadiusLabel) m_buttonRadiusLabel->setText(tr("按钮圆角:"));
    if (m_buttonLengthLabel) m_buttonLengthLabel->setText(tr("按钮长度:"));
    if (m_buttonSpaceLabel) m_buttonSpaceLabel->setText(tr("按钮间距:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Desktop_Control_Dock_Style_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Desktop_Control_Dock_Style_Dialog::showDialog(
    QWidget *parent,
    QColor &bg_color,
    QColor &button_color,
    QColor &button_pressed_color,
    QColor &button_hover_color,
    int &window_radius,
    int &button_radius,
    int &button_length,
    int &button_space,
    std::function<void(QColor, QColor, QColor, QColor, int, int, int, int)> onAccepted,
    std::function<void()> onRejected)
{
    Desktop_Control_Dock_Style_Dialog *dialog = new Desktop_Control_Dock_Style_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_bg_color = bg_color;
    dialog->m_button_color = button_color;
    dialog->m_button_pressed_color = button_pressed_color;
    dialog->m_button_hover_color = button_hover_color;
    dialog->m_window_radius = window_radius;
    dialog->m_button_radius = button_radius;
    dialog->m_button_length = button_length;
    dialog->m_button_space = button_space;

    dialog->updateColorButton(dialog->m_bgColorBtn, bg_color);
    dialog->updateColorButton(dialog->m_buttonColorBtn, button_color);
    dialog->updateColorButton(dialog->m_buttonPressedColorBtn, button_pressed_color);
    dialog->updateColorButton(dialog->m_buttonHoverColorBtn, button_hover_color);

    dialog->m_windowRadiusSpin->setValue(window_radius);
    dialog->m_buttonRadiusSpin->setValue(button_radius);
    dialog->m_buttonLengthSpin->setValue(button_length);
    dialog->m_buttonSpaceSpin->setValue(button_space);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_bg_color,
                dialog->m_button_color,
                dialog->m_button_pressed_color,
                dialog->m_button_hover_color,
                dialog->m_windowRadiusSpin->value(),
                dialog->m_buttonRadiusSpin->value(),
                dialog->m_buttonLengthSpin->value(),
                dialog->m_buttonSpaceSpin->value()
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
