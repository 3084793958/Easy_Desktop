#include "textedit_style_dialog.h"
#include "core/dialog/double_font_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <climits>

#include "core/tools/trans/trans_sender.h"

TextEdit_Style_Dialog::TextEdit_Style_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void TextEdit_Style_Dialog::initUI()
{
    setWindowTitle(tr("样式设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *midLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;

    //左列
    {
        m_selectionLabel = new QLabel(tr("Alt列选择颜色:"));
        m_selectionColorBtn = new QPushButton;
        m_selectionColorBtn->setFixedSize(40, 40);
        updateColorButton(m_selectionColorBtn, m_selection_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_selectionLabel);
        layout->addWidget(m_selectionColorBtn);
        leftLayout->addRow(layout);
        connect(m_selectionColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_selection_color, this, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_selection_color = color;
                updateColorButton(m_selectionColorBtn, color);
            }
        });
    }
    {
        m_lineAreaBgLabel = new QLabel(tr("行数区背景色:"));
        m_lineAreaBgColorBtn = new QPushButton;
        m_lineAreaBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineAreaBgColorBtn, m_lineArea_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineAreaBgLabel);
        layout->addWidget(m_lineAreaBgColorBtn);
        leftLayout->addRow(layout);
        connect(m_lineAreaBgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_lineArea_bg_color, this, tr("行数区背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_lineArea_bg_color = color;
                updateColorButton(m_lineAreaBgColorBtn, color);
            }
        });
    }

    m_lineAreaRadiusLabel = new QLabel(tr("行数区圆角:"));
    m_lineAreaRadiusSpin = new QSpinBox;
    m_lineAreaRadiusSpin->setRange(1, INT_MAX);
    m_lineAreaRadiusSpin->setSingleStep(1);
    m_lineAreaRadiusSpin->setValue(m_lineArea_radius);
    m_lineAreaRadiusSpin->setFixedSize(150, 40);
    leftLayout->addRow(m_lineAreaRadiusLabel, m_lineAreaRadiusSpin);

    {
        m_lineMarkLabel = new QLabel(tr("行标注颜色:"));
        m_lineMarkColorBtn = new QPushButton;
        m_lineMarkColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineMarkColorBtn, m_line_mark_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineMarkLabel);
        layout->addWidget(m_lineMarkColorBtn);
        leftLayout->addRow(layout);
        connect(m_lineMarkColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_line_mark_color, this, tr("行标注颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_line_mark_color = color;
                updateColorButton(m_lineMarkColorBtn, color);
            }
        });
    }
    {
        m_lineTextLabel = new QLabel(tr("行数区文字颜色:"));
        m_lineTextColorBtn = new QPushButton;
        m_lineTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineTextColorBtn, m_line_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineTextLabel);
        layout->addWidget(m_lineTextColorBtn);
        leftLayout->addRow(layout);
        connect(m_lineTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_line_text_color, this, tr("行数区文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_line_text_color = color;
                updateColorButton(m_lineTextColorBtn, color);
            }
        });
    }
    {
        m_CurrentlineTextLabel = new QLabel(tr("鼠标所在行 行数区文字颜色:"));
        m_CurrentlineTextColorBtn = new QPushButton;
        m_CurrentlineTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_CurrentlineTextColorBtn, m_current_line_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_CurrentlineTextLabel);
        layout->addWidget(m_CurrentlineTextColorBtn);
        leftLayout->addRow(layout);
        connect(m_CurrentlineTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_current_line_text_color, this, tr("鼠标所在行 行数区文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_current_line_text_color = color;
                updateColorButton(m_CurrentlineTextColorBtn, color);
            }
        });
    }

    m_btnRadiusLabel = new QLabel(tr("搜索栏圆角:"));
    m_btnRadiusSpin = new QSpinBox;
    m_btnRadiusSpin->setRange(1, INT_MAX);
    m_btnRadiusSpin->setSingleStep(1);
    m_btnRadiusSpin->setValue(m_btn_radius);
    m_btnRadiusSpin->setFixedSize(150, 40);
    leftLayout->addRow(m_btnRadiusLabel, m_btnRadiusSpin);

    //中列
    {
        m_btnTextLabel = new QLabel(tr("搜索栏文字颜色:"));
        m_btnTextColorBtn = new QPushButton;
        m_btnTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnTextColorBtn, m_btn_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnTextLabel);
        layout->addWidget(m_btnTextColorBtn);
        midLayout->addRow(layout);
        connect(m_btnTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_text_color, this, tr("搜索栏文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_text_color = color;
                updateColorButton(m_btnTextColorBtn, color);
            }
        });
    }
    {
        m_btnDisabledTextLabel = new QLabel(tr("搜索栏禁用文字颜色:"));
        m_btnDisabledTextColorBtn = new QPushButton;
        m_btnDisabledTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnDisabledTextColorBtn, m_btn_disabled_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnDisabledTextLabel);
        layout->addWidget(m_btnDisabledTextColorBtn);
        midLayout->addRow(layout);
        connect(m_btnDisabledTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_disabled_text_color, this, tr("搜索栏禁用文字颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_disabled_text_color = color;
                updateColorButton(m_btnDisabledTextColorBtn, color);
            }
        });
    }
    {
        m_btnColorLabel = new QLabel(tr("搜索栏控件颜色:"));
        m_btnColorBtn = new QPushButton;
        m_btnColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnColorBtn, m_btn_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnColorLabel);
        layout->addWidget(m_btnColorBtn);
        midLayout->addRow(layout);
        connect(m_btnColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_color, this, tr("搜索栏控件颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_color = color;
                updateColorButton(m_btnColorBtn, color);
            }
        });
    }
    {
        m_btnHoverLabel = new QLabel(tr("搜索栏控件悬浮颜色:"));
        m_btnHoverColorBtn = new QPushButton;
        m_btnHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnHoverColorBtn, m_btn_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnHoverLabel);
        layout->addWidget(m_btnHoverColorBtn);
        midLayout->addRow(layout);
        connect(m_btnHoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_hover_color, this, tr("搜索栏控件悬浮颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_hover_color = color;
                updateColorButton(m_btnHoverColorBtn, color);
            }
        });
    }
    {
        m_btnPressedLabel = new QLabel(tr("搜索栏控件按下颜色:"));
        m_btnPressedColorBtn = new QPushButton;
        m_btnPressedColorBtn->setFixedSize(40, 40);
        updateColorButton(m_btnPressedColorBtn, m_btn_pressed_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_btnPressedLabel);
        layout->addWidget(m_btnPressedColorBtn);
        midLayout->addRow(layout);
        connect(m_btnPressedColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_btn_pressed_color, this, tr("搜索栏控件按下颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_btn_pressed_color = color;
                updateColorButton(m_btnPressedColorBtn, color);
            }
        });
    }
    {
        m_lineEditHoverLabel = new QLabel(tr("搜索框外框颜色:"));
        m_lineEditHoverColorBtn = new QPushButton;
        m_lineEditHoverColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineEditHoverColorBtn, m_lineEdit_hover_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineEditHoverLabel);
        layout->addWidget(m_lineEditHoverColorBtn);
        midLayout->addRow(layout);
        connect(m_lineEditHoverColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_lineEdit_hover_color, this, tr("搜索框外框颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_lineEdit_hover_color = color;
                updateColorButton(m_lineEditHoverColorBtn, color);
            }
        });
    }

    m_hoverBorderLabel = new QLabel(tr("搜索框外框大小:"));
    m_hoverBorderSpin = new QSpinBox;
    m_hoverBorderSpin->setRange(1, INT_MAX);
    m_hoverBorderSpin->setSingleStep(1);
    m_hoverBorderSpin->setValue(m_hover_border);
    m_hoverBorderSpin->setFixedSize(150, 40);
    midLayout->addRow(m_hoverBorderLabel, m_hoverBorderSpin);

    {
        m_lineEditTextLabel = new QLabel(tr("搜索框文字颜色:"));
        m_lineEditTextColorBtn = new QPushButton;
        m_lineEditTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_lineEditTextColorBtn, m_lineEdit_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_lineEditTextLabel);
        layout->addWidget(m_lineEditTextColorBtn);
        midLayout->addRow(layout);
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

    //右列
    {
        m_searchLabel = new QLabel(tr("查找与替换颜色[非选中]:"));
        m_searchColorBtn = new QPushButton;
        m_searchColorBtn->setFixedSize(40, 40);
        updateColorButton(m_searchColorBtn, m_search_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_searchLabel);
        layout->addWidget(m_searchColorBtn);
        rightLayout->addRow(layout);
        connect(m_searchColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_search_color, this, tr("查找与替换颜色[非选中]"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_search_color = color;
                updateColorButton(m_searchColorBtn, color);
            }
        });
    }
    {
        m_searchAndSelectLabel = new QLabel(tr("查找与替换颜色[选中]:"));
        m_searchAndSelectColorBtn = new QPushButton;
        m_searchAndSelectColorBtn->setFixedSize(40, 40);
        updateColorButton(m_searchAndSelectColorBtn, m_search_and_select_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_searchAndSelectLabel);
        layout->addWidget(m_searchAndSelectColorBtn);
        rightLayout->addRow(layout);
        connect(m_searchAndSelectColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_search_and_select_color, this, tr("查找与替换颜色[选中]"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_search_and_select_color = color;
                updateColorButton(m_searchAndSelectColorBtn, color);
            }
        });
    }

    m_statusBarRadiusLabel = new QLabel(tr("状态栏圆角:"));
    m_statusBarRadiusSpin = new QSpinBox;
    m_statusBarRadiusSpin->setRange(1, INT_MAX);
    m_statusBarRadiusSpin->setSingleStep(1);
    m_statusBarRadiusSpin->setValue(m_statusBar_radius);
    m_statusBarRadiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_statusBarRadiusLabel, m_statusBarRadiusSpin);

    {
        m_statusBarTextLabel = new QLabel(tr("状态栏字体颜色:"));
        m_statusBarTextColorBtn = new QPushButton;
        m_statusBarTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_statusBarTextColorBtn, m_statusBar_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_statusBarTextLabel);
        layout->addWidget(m_statusBarTextColorBtn);
        rightLayout->addRow(layout);
        connect(m_statusBarTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_statusBar_text_color, this, tr("状态栏字体颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_statusBar_text_color = color;
                updateColorButton(m_statusBarTextColorBtn, color);
            }
        });
    }
    {
        m_statusBarBgLabel = new QLabel(tr("状态栏背景色:"));
        m_statusBarBgColorBtn = new QPushButton;
        m_statusBarBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_statusBarBgColorBtn, m_statusBar_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_statusBarBgLabel);
        layout->addWidget(m_statusBarBgColorBtn);
        rightLayout->addRow(layout);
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
    {
        m_fontLabel = new QLabel(tr("控件字体:"));
        m_fontBtn = new QPushButton;
        m_fontBtn->setFixedHeight(30);
        updateWidgets();
        connect(m_fontBtn, &QPushButton::clicked, this, &TextEdit_Style_Dialog::onFontButtonClicked);
        rightLayout->addRow(m_fontLabel, m_fontBtn);
    }


    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);


    QHBoxLayout *hLayout = new QHBoxLayout;
    hLayout->addLayout(leftLayout);
    hLayout->addLayout(midLayout);
    hLayout->addLayout(rightLayout);
    hLayout->setStretch(0, 1);
    hLayout->setStretch(1, 1);
    hLayout->setStretch(2, 1);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(hLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    translateUI();
}
void TextEdit_Style_Dialog::translateUI()
{
    setWindowTitle(tr("文本编辑器样式设置"));

    if (m_selectionLabel) m_selectionLabel->setText(tr("Alt列选择颜色:"));
    if (m_lineAreaBgLabel) m_lineAreaBgLabel->setText(tr("行数区背景色:"));
    if (m_lineAreaRadiusLabel) m_lineAreaRadiusLabel->setText(tr("行数区圆角:"));
    if (m_lineMarkLabel) m_lineMarkLabel->setText(tr("行标注颜色:"));
    if (m_lineTextLabel) m_lineTextLabel->setText(tr("行数区文字颜色:"));
    if (m_CurrentlineTextLabel) m_CurrentlineTextLabel->setText(tr("鼠标所在行 行数区文字颜色:"));
    if (m_btnRadiusLabel) m_btnRadiusLabel->setText(tr("搜索栏圆角:"));
    if (m_btnTextLabel) m_btnTextLabel->setText(tr("搜索栏文字颜色:"));
    if (m_btnDisabledTextLabel) m_btnDisabledTextLabel->setText(tr("搜索栏禁用文字颜色:"));
    if (m_btnColorLabel) m_btnColorLabel->setText(tr("搜索栏控件颜色:"));
    if (m_btnHoverLabel) m_btnHoverLabel->setText(tr("搜索栏控件悬浮颜色:"));
    if (m_btnPressedLabel) m_btnPressedLabel->setText(tr("搜索栏控件按下颜色:"));
    if (m_lineEditHoverLabel) m_lineEditHoverLabel->setText(tr("搜索框外框颜色:"));
    if (m_hoverBorderLabel) m_hoverBorderLabel->setText(tr("搜索框外框大小:"));
    if (m_lineEditTextLabel) m_lineEditTextLabel->setText(tr("搜索框文字颜色:"));
    if (m_searchLabel) m_searchLabel->setText(tr("查找与替换颜色[非选中]:"));
    if (m_searchAndSelectLabel) m_searchAndSelectLabel->setText(tr("查找与替换颜色[选中]:"));
    if (m_statusBarRadiusLabel) m_statusBarRadiusLabel->setText(tr("状态栏圆角:"));
    if (m_statusBarTextLabel) m_statusBarTextLabel->setText(tr("状态栏字体颜色:"));
    if (m_statusBarBgLabel) m_statusBarBgLabel->setText(tr("状态栏背景色:"));
    if (m_fontLabel) m_fontLabel->setText(tr("控件字体:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void TextEdit_Style_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void TextEdit_Style_Dialog::updateWidgets()
{
    if (m_fontBtn)
    {
        QString text = m_control_Font.family() + " " + QString::number(m_control_Font.pointSizeF(), 'f', 1) + "pt";
        m_fontBtn->setText(text);
    }
}
void TextEdit_Style_Dialog::onFontButtonClicked()
{
    Double_Font_Dialog::showDialog(nullptr, m_control_Font, [this](QFont newFont)
    {
        m_control_Font = newFont;
        updateWidgets();
    }, nullptr);
}
void TextEdit_Style_Dialog::showDialog(
    QWidget *parent,
    QColor &selection_color,
    QColor &lineArea_bg_color,
    int &lineArea_radius,
    QColor &line_mark_color,
    QColor &line_text_color,
    QColor &search_color,
    QColor &search_and_select_color,
    int &statusBar_radius,
    QColor &statusBar_text_color,
    QColor &statusBar_bg_color,
    QFont &control_Font,
    QColor &current_line_text_color,
    int &btn_radius,
    QColor &btn_text_color,
    QColor &btn_disabled_text_color,
    QColor &btn_color,
    QColor &btn_hover_color,
    QColor &btn_pressed_color,
    QColor &lineEdit_hover_color,
    int &hover_border,
    QColor &lineEdit_text_color,
    std::function<void(QColor, QColor, int, QColor, QColor,
                       QColor, QColor, int, QColor, QColor, QFont, QColor,
                       int, QColor, QColor, QColor, QColor, QColor,
                       QColor, int, QColor)> onAccepted,
    std::function<void()> onRejected)
{
    TextEdit_Style_Dialog *dialog = new TextEdit_Style_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_selection_color = selection_color;
    dialog->m_lineArea_bg_color = lineArea_bg_color;
    dialog->m_lineArea_radius = lineArea_radius;
    dialog->m_line_mark_color = line_mark_color;
    dialog->m_line_text_color = line_text_color;
    dialog->m_search_color = search_color;
    dialog->m_search_and_select_color = search_and_select_color;
    dialog->m_statusBar_radius = statusBar_radius;
    dialog->m_statusBar_text_color = statusBar_text_color;
    dialog->m_statusBar_bg_color = statusBar_bg_color;
    dialog->m_control_Font = control_Font;
    dialog->m_current_line_text_color = current_line_text_color;

    dialog->m_btn_radius = btn_radius;
    dialog->m_btn_text_color = btn_text_color;
    dialog->m_btn_disabled_text_color = btn_disabled_text_color;
    dialog->m_btn_color = btn_color;
    dialog->m_btn_hover_color = btn_hover_color;
    dialog->m_btn_pressed_color = btn_pressed_color;
    dialog->m_lineEdit_hover_color = lineEdit_hover_color;
    dialog->m_hover_border = hover_border;
    dialog->m_lineEdit_text_color = lineEdit_text_color;

    dialog->updateColorButton(dialog->m_selectionColorBtn, selection_color);
    dialog->updateColorButton(dialog->m_lineAreaBgColorBtn, lineArea_bg_color);
    dialog->m_lineAreaRadiusSpin->setValue(lineArea_radius);
    dialog->updateColorButton(dialog->m_lineMarkColorBtn, line_mark_color);
    dialog->updateColorButton(dialog->m_lineTextColorBtn, line_text_color);
    dialog->updateColorButton(dialog->m_searchColorBtn, search_color);
    dialog->updateColorButton(dialog->m_searchAndSelectColorBtn, search_and_select_color);
    dialog->m_statusBarRadiusSpin->setValue(statusBar_radius);
    dialog->updateColorButton(dialog->m_statusBarTextColorBtn, statusBar_text_color);
    dialog->updateColorButton(dialog->m_statusBarBgColorBtn, statusBar_bg_color);
    dialog->updateColorButton(dialog->m_CurrentlineTextColorBtn, current_line_text_color);

    dialog->m_btnRadiusSpin->setValue(btn_radius);
    dialog->updateColorButton(dialog->m_btnTextColorBtn, btn_text_color);
    dialog->updateColorButton(dialog->m_btnDisabledTextColorBtn, btn_disabled_text_color);
    dialog->updateColorButton(dialog->m_btnColorBtn, btn_color);
    dialog->updateColorButton(dialog->m_btnHoverColorBtn, btn_hover_color);
    dialog->updateColorButton(dialog->m_btnPressedColorBtn, btn_pressed_color);
    dialog->updateColorButton(dialog->m_lineEditHoverColorBtn, lineEdit_hover_color);
    dialog->m_hoverBorderSpin->setValue(hover_border);
    dialog->updateColorButton(dialog->m_lineEditTextColorBtn, lineEdit_text_color);

    dialog->updateWidgets();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_selection_color,
                dialog->m_lineArea_bg_color,
                dialog->m_lineAreaRadiusSpin->value(),
                dialog->m_line_mark_color,
                dialog->m_line_text_color,
                dialog->m_search_color,
                dialog->m_search_and_select_color,
                dialog->m_statusBarRadiusSpin->value(),
                dialog->m_statusBar_text_color,
                dialog->m_statusBar_bg_color,
                dialog->m_control_Font,
                dialog->m_current_line_text_color,
                dialog->m_btnRadiusSpin->value(),
                dialog->m_btn_text_color,
                dialog->m_btn_disabled_text_color,
                dialog->m_btn_color,
                dialog->m_btn_hover_color,
                dialog->m_btn_pressed_color,
                dialog->m_lineEdit_hover_color,
                dialog->m_hoverBorderSpin->value(),
                dialog->m_lineEdit_text_color
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
