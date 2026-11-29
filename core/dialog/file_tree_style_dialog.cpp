#include "file_tree_style_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <climits>

#include "core/tools/trans/trans_sender.h"

File_Tree_Style_Dialog::File_Tree_Style_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void File_Tree_Style_Dialog::initUI()
{
    setWindowTitle(tr("颜色与圆角设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;
    QFormLayout *currentLayout = leftLayout;
    int count = 0;


    auto switchLayout = [&]() {
        if (count < 10)
            currentLayout = leftLayout;
        else
            currentLayout = rightLayout;
    };


    switchLayout();
    {
        m_hoverLabel = new QLabel(tr("悬浮颜色:"));
        m_hoverColorBtn = new QPushButton;
        m_hoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_hoverColorBtn, m_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_hoverLabel);
        layout->addWidget(m_hoverColorBtn);
        currentLayout->addRow(layout);
        connect(m_hoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_hover_color, this, tr("悬浮颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_hover_color = color;
                updateColorButton(m_hoverColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_selectLabel = new QLabel(tr("选择颜色:"));
        m_selectColorBtn = new QPushButton;
        m_selectColorBtn->setFixedSize(40, 40);
        updateColorButton(m_selectColorBtn, m_select_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_selectLabel);
        layout->addWidget(m_selectColorBtn);
        currentLayout->addRow(layout);
        connect(m_selectColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_select_color, this, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_select_color = color;
                updateColorButton(m_selectColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    m_radiusLabel = new QLabel(tr("视图圆角:"));
    m_radiusSpin = new QSpinBox;
    m_radiusSpin->setRange(1, INT_MAX);
    m_radiusSpin->setSingleStep(1);
    m_radiusSpin->setValue(m_radius);
    m_radiusSpin->setFixedSize(150, 40);
    m_radiusSpin->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
    currentLayout->addRow(m_radiusLabel, m_radiusSpin);
    count++;


    switchLayout();
    {
        m_firstLabel = new QLabel(tr("首列文字颜色:"));
        m_firstColorBtn = new QPushButton;
        m_firstColorBtn->setFixedSize(40, 40);
        updateColorButton(m_firstColorBtn, m_first_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_firstLabel);
        layout->addWidget(m_firstColorBtn);
        currentLayout->addRow(layout);
        connect(m_firstColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_first_color, this, tr("首列文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_first_color = color;
                updateColorButton(m_firstColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_secondLabel = new QLabel(tr("次列文字颜色:"));
        m_secondColorBtn = new QPushButton;
        m_secondColorBtn->setFixedSize(40, 40);
        updateColorButton(m_secondColorBtn, m_second_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_secondLabel);
        layout->addWidget(m_secondColorBtn);
        currentLayout->addRow(layout);
        connect(m_secondColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_second_color, this, tr("次列文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_second_color = color;
                updateColorButton(m_secondColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_selectedTextLabel = new QLabel(tr("选择项文字颜色:"));
        m_selectedTextColorBtn = new QPushButton;
        m_selectedTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_selectedTextColorBtn, m_selected_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_selectedTextLabel);
        layout->addWidget(m_selectedTextColorBtn);
        currentLayout->addRow(layout);
        connect(m_selectedTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_selected_text_color, this, tr("选择项文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_selected_text_color = color;
                updateColorButton(m_selectedTextColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_headerLabel = new QLabel(tr("表头文字颜色:"));
        m_headerColorBtn = new QPushButton;
        m_headerColorBtn->setFixedSize(40, 40);
        updateColorButton(m_headerColorBtn, m_header_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_headerLabel);
        layout->addWidget(m_headerColorBtn);
        currentLayout->addRow(layout);
        connect(m_headerColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_header_color, this, tr("表头文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_header_color = color;
                updateColorButton(m_headerColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_headerBgLabel = new QLabel(tr("表头背景颜色:"));
        m_headerBgColorBtn = new QPushButton;
        m_headerBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_headerBgColorBtn, m_header_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_headerBgLabel);
        layout->addWidget(m_headerBgColorBtn);
        currentLayout->addRow(layout);
        connect(m_headerBgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_header_bg_color, this, tr("表头背景颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_header_bg_color = color;
                updateColorButton(m_headerBgColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_btnTextLabel = new QLabel(tr("按钮文字颜色:"));
        m_btnTextColorBtn = new QPushButton;
        m_btnTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnTextColorBtn, m_btn_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnTextLabel);
        layout->addWidget(m_btnTextColorBtn);
        currentLayout->addRow(layout);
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
    count++;


    switchLayout();
    {
        m_btnDisabledTextLabel = new QLabel(tr("不可用按钮文字颜色:"));
        m_btnDisabledTextColorBtn = new QPushButton;
        m_btnDisabledTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnDisabledTextColorBtn, m_btn_disabled_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnDisabledTextLabel);
        layout->addWidget(m_btnDisabledTextColorBtn);
        currentLayout->addRow(layout);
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
    count++;


    switchLayout();
    {
        m_btnColorLabel = new QLabel(tr("控件颜色:"));
        m_btnColorBtn = new QPushButton;
        m_btnColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnColorBtn, m_btn_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnColorLabel);
        layout->addWidget(m_btnColorBtn);
        currentLayout->addRow(layout);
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
    count++;


    switchLayout();
    {
        m_btnHoverLabel = new QLabel(tr("按钮悬浮颜色:"));
        m_btnHoverColorBtn = new QPushButton;
        m_btnHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnHoverColorBtn, m_btn_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnHoverLabel);
        layout->addWidget(m_btnHoverColorBtn);
        currentLayout->addRow(layout);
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
    count++;


    switchLayout();
    {
        m_btnPressedLabel = new QLabel(tr("按钮按下颜色:"));
        m_btnPressedColorBtn = new QPushButton;
        m_btnPressedColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnPressedColorBtn, m_btn_pressed_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnPressedLabel);
        layout->addWidget(m_btnPressedColorBtn);
        currentLayout->addRow(layout);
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
    count++;


    switchLayout();
    m_btnRadiusLabel = new QLabel(tr("控件圆角:"));
    m_btnRadiusSpin = new QSpinBox;
    m_btnRadiusSpin->setRange(1, INT_MAX);
    m_btnRadiusSpin->setSingleStep(1);
    m_btnRadiusSpin->setValue(m_btn_radius);
    m_btnRadiusSpin->setFixedSize(150, 40);
    currentLayout->addRow(m_btnRadiusLabel, m_btnRadiusSpin);
    count++;


    switchLayout();
    {
        m_lineEditHoverLabel = new QLabel(tr("搜索框外框悬浮颜色:"));
        m_lineEditHoverColorBtn = new QPushButton;
        m_lineEditHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineEditHoverColorBtn, m_lineEdit_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineEditHoverLabel);
        layout->addWidget(m_lineEditHoverColorBtn);
        currentLayout->addRow(layout);
        connect(m_lineEditHoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_lineEdit_hover_color, this, tr("搜索框外框悬浮颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_lineEdit_hover_color = color;
                updateColorButton(m_lineEditHoverColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    m_hoverBorderLabel = new QLabel(tr("搜索框外框大小:"));
    m_hoverBorderSpin = new QSpinBox;
    m_hoverBorderSpin->setRange(1, INT_MAX);
    m_hoverBorderSpin->setSingleStep(1);
    m_hoverBorderSpin->setValue(m_hover_border);
    m_hoverBorderSpin->setFixedSize(150, 40);
    currentLayout->addRow(m_hoverBorderLabel, m_hoverBorderSpin);
    count++;


    switchLayout();
    {
        m_lineEditTextLabel = new QLabel(tr("搜索框文字颜色:"));
        m_lineEditTextColorBtn = new QPushButton;
        m_lineEditTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineEditTextColorBtn, m_lineEdit_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineEditTextLabel);
        layout->addWidget(m_lineEditTextColorBtn);
        currentLayout->addRow(layout);
        connect(m_lineEditTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_lineEdit_text_color, this, tr("搜索框文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_lineEdit_text_color = color;
                updateColorButton(m_lineEditTextColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_statusBarTextLabel = new QLabel(tr("状态栏文字颜色:"));
        m_statusBarTextColorBtn = new QPushButton;
        m_statusBarTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_statusBarTextColorBtn, m_statusBar_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_statusBarTextLabel);
        layout->addWidget(m_statusBarTextColorBtn);
        currentLayout->addRow(layout);
        connect(m_statusBarTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_statusBar_text_color, this, tr("状态栏文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_statusBar_text_color = color;
                updateColorButton(m_statusBarTextColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    {
        m_ABgLabel = new QLabel(tr("交替背景色:"));
        m_ABgColorBtn = new QPushButton;
        m_ABgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_ABgColorBtn, m_alternate_background_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_ABgLabel);
        layout->addWidget(m_ABgColorBtn);
        currentLayout->addRow(layout);
        connect(m_ABgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_alternate_background_color, this, tr("交替背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_alternate_background_color = color;
                updateColorButton(m_ABgColorBtn, color);
            }
        });
    }
    count++;


    switchLayout();
    m_statusBarRadiusLabel = new QLabel(tr("状态栏圆角:"));
    m_statusBarRadiusSpin = new QSpinBox;
    m_statusBarRadiusSpin->setRange(1, INT_MAX);
    m_statusBarRadiusSpin->setSingleStep(1);
    m_statusBarRadiusSpin->setValue(m_statusBar_radius);
    m_statusBarRadiusSpin->setFixedSize(150, 40);
    currentLayout->addRow(m_statusBarRadiusLabel, m_statusBarRadiusSpin);
    count++;


    switchLayout();
    {
        m_statusBarBgLabel = new QLabel(tr("状态栏背景色:"));
        m_statusBarBgColorBtn = new QPushButton;
        m_statusBarBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_statusBarBgColorBtn, m_statusBar_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_statusBarBgLabel);
        layout->addWidget(m_statusBarBgColorBtn);
        currentLayout->addRow(layout);
        connect(m_statusBarBgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_statusBar_bg_color, this, tr("状态栏背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_statusBar_bg_color = color;
                updateColorButton(m_statusBarBgColorBtn, color);
            }
        });
    }
    count++;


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
void File_Tree_Style_Dialog::translateUI()
{
    setWindowTitle(tr("颜色与圆角设置"));

    if (m_hoverLabel) m_hoverLabel->setText(tr("悬浮颜色:"));
    if (m_selectLabel) m_selectLabel->setText(tr("选择颜色:"));
    if (m_radiusLabel) m_radiusLabel->setText(tr("视图圆角:"));
    if (m_firstLabel) m_firstLabel->setText(tr("首列文字颜色:"));
    if (m_secondLabel) m_secondLabel->setText(tr("次列文字颜色:"));
    if (m_selectedTextLabel) m_selectedTextLabel->setText(tr("选择项文字颜色:"));
    if (m_headerLabel) m_headerLabel->setText(tr("表头文字颜色:"));
    if (m_headerBgLabel) m_headerBgLabel->setText(tr("表头背景颜色:"));
    if (m_btnRadiusLabel) m_btnRadiusLabel->setText(tr("控件圆角:"));
    if (m_btnTextLabel) m_btnTextLabel->setText(tr("按钮文字颜色:"));
    if (m_btnDisabledTextLabel) m_btnDisabledTextLabel->setText(tr("不可用按钮文字颜色:"));
    if (m_btnColorLabel) m_btnColorLabel->setText(tr("控件颜色:"));
    if (m_btnHoverLabel) m_btnHoverLabel->setText(tr("按钮悬浮颜色:"));
    if (m_btnPressedLabel) m_btnPressedLabel->setText(tr("按钮按下颜色:"));
    if (m_lineEditHoverLabel) m_lineEditHoverLabel->setText(tr("搜索框外框悬浮颜色:"));
    if (m_hoverBorderLabel) m_hoverBorderLabel->setText(tr("搜索框外框大小:"));
    if (m_lineEditTextLabel) m_lineEditTextLabel->setText(tr("搜索框文字颜色:"));
    if (m_statusBarTextLabel) m_statusBarTextLabel->setText(tr("状态栏文字颜色:"));
    if (m_statusBarRadiusLabel) m_statusBarRadiusLabel->setText(tr("状态栏圆角:"));
    if (m_statusBarBgLabel) m_statusBarBgLabel->setText(tr("状态栏背景色:"));
    if (m_ABgLabel) m_ABgLabel->setText(tr("交替背景色:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void File_Tree_Style_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void File_Tree_Style_Dialog::showDialog(
    QWidget *parent,
    QColor &hover_color,
    QColor &select_color,
    int &radius,
    QColor &first_color,
    QColor &second_color,
    QColor &selected_text_color,
    QColor &header_color,
    QColor &header_bg_color,
    int &btn_radius,
    QColor &btn_text_color,
    QColor &btn_disabled_text_color,
    QColor &btn_color,
    QColor &btn_hover_color,
    QColor &btn_pressed_color,
    QColor &lineEdit_hover_color,
    int &hover_border,
    QColor &lineEdit_text_color,
    QColor &statusBar_text_color,
    int &statusBar_radius,
    QColor &statusBar_bg_color,
    QColor &alternate_background_color,
    std::function<void(QColor, QColor, int,
                       QColor, QColor, QColor, QColor, QColor,
                       int, QColor, QColor, QColor, QColor, QColor,
                       QColor, int, QColor,
                       QColor, int, QColor, QColor)> onAccepted,
    std::function<void()> onRejected)
{
    File_Tree_Style_Dialog *dialog = new File_Tree_Style_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_hover_color = hover_color;
    dialog->m_select_color = select_color;
    dialog->m_radius = radius;
    dialog->m_first_color = first_color;
    dialog->m_second_color = second_color;
    dialog->m_selected_text_color = selected_text_color;
    dialog->m_header_color = header_color;
    dialog->m_header_bg_color = header_bg_color;
    dialog->m_btn_radius = btn_radius;
    dialog->m_btn_text_color = btn_text_color;
    dialog->m_btn_disabled_text_color = btn_disabled_text_color;
    dialog->m_btn_color = btn_color;
    dialog->m_btn_hover_color = btn_hover_color;
    dialog->m_btn_pressed_color = btn_pressed_color;
    dialog->m_lineEdit_hover_color = lineEdit_hover_color;
    dialog->m_hover_border = hover_border;
    dialog->m_lineEdit_text_color = lineEdit_text_color;
    dialog->m_statusBar_text_color = statusBar_text_color;
    dialog->m_statusBar_radius = statusBar_radius;
    dialog->m_statusBar_bg_color = statusBar_bg_color;
    dialog->m_alternate_background_color = alternate_background_color;

    dialog->updateColorButton(dialog->m_hoverColorBtn, hover_color);
    dialog->updateColorButton(dialog->m_selectColorBtn, select_color);
    dialog->updateColorButton(dialog->m_firstColorBtn, first_color);
    dialog->updateColorButton(dialog->m_secondColorBtn, second_color);
    dialog->updateColorButton(dialog->m_selectedTextColorBtn, selected_text_color);
    dialog->updateColorButton(dialog->m_headerColorBtn, header_color);
    dialog->updateColorButton(dialog->m_headerBgColorBtn, header_bg_color);
    dialog->updateColorButton(dialog->m_btnTextColorBtn, btn_text_color);
    dialog->updateColorButton(dialog->m_btnDisabledTextColorBtn, btn_disabled_text_color);
    dialog->updateColorButton(dialog->m_btnColorBtn, btn_color);
    dialog->updateColorButton(dialog->m_btnHoverColorBtn, btn_hover_color);
    dialog->updateColorButton(dialog->m_btnPressedColorBtn, btn_pressed_color);
    dialog->updateColorButton(dialog->m_lineEditHoverColorBtn, lineEdit_hover_color);
    dialog->updateColorButton(dialog->m_lineEditTextColorBtn, lineEdit_text_color);
    dialog->updateColorButton(dialog->m_statusBarTextColorBtn, statusBar_text_color);
    dialog->updateColorButton(dialog->m_statusBarBgColorBtn, statusBar_bg_color);
    dialog->updateColorButton(dialog->m_ABgColorBtn, alternate_background_color);

    dialog->m_radiusSpin->setValue(radius);
    dialog->m_btnRadiusSpin->setValue(btn_radius);
    dialog->m_hoverBorderSpin->setValue(hover_border);
    dialog->m_statusBarRadiusSpin->setValue(statusBar_radius);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_hover_color, dialog->m_select_color, dialog->m_radiusSpin->value(),
                dialog->m_first_color, dialog->m_second_color, dialog->m_selected_text_color, dialog->m_header_color, dialog->m_header_bg_color,
                dialog->m_btnRadiusSpin->value(), dialog->m_btn_text_color, dialog->m_btn_disabled_text_color,
                dialog->m_btn_color, dialog->m_btn_hover_color, dialog->m_btn_pressed_color,
                dialog->m_lineEdit_hover_color, dialog->m_hoverBorderSpin->value(), dialog->m_lineEdit_text_color,
                dialog->m_statusBar_text_color, dialog->m_statusBarRadiusSpin->value(), dialog->m_statusBar_bg_color,
                dialog->m_alternate_background_color
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
