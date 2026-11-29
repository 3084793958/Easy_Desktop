#include "theme_style_dialog.h"
#include "double_font_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <climits>

#include "core/tools/trans/trans_sender.h"
#include "core/nostylecontrol/no_style_combobox.h"
#include "core/tools/my_x11_libs.h"

Theme_Style_Dialog::Theme_Style_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}

void Theme_Style_Dialog::initUI()
{
    setWindowTitle(tr("主题样式设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *midLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;


    {
        m_themeColorLabel = new QLabel(tr("主题色:"));
        m_themeColorBtn = new QPushButton;
        m_themeColorBtn->setFixedSize(40, 40);
        updateColorButton(m_themeColorBtn, m_theme_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_themeColorLabel);
        layout->addWidget(m_themeColorBtn);
        leftLayout->addRow(layout);
        connect(m_themeColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_theme_color, this, tr("主题色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_theme_color = color;
                updateColorButton(m_themeColorBtn, color);
            }
        });
    }
    {
        m_themeBgColorLabel = new QLabel(tr("背景色:"));
        m_themeBgColorBtn = new QPushButton;
        m_themeBgColorBtn->setFixedSize(40, 40);
        updateColorButton(m_themeBgColorBtn, m_theme_background_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_themeBgColorLabel);
        layout->addWidget(m_themeBgColorBtn);
        leftLayout->addRow(layout);
        connect(m_themeBgColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_theme_background_color, this, tr("背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_theme_background_color = color;
                updateColorButton(m_themeBgColorBtn, color);
            }
        });
    }
    {
        m_themeTextColorLabel = new QLabel(tr("字体色:"));
        m_themeTextColorBtn = new QPushButton;
        m_themeTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_themeTextColorBtn, m_theme_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_themeTextColorLabel);
        layout->addWidget(m_themeTextColorBtn);
        leftLayout->addRow(layout);
        connect(m_themeTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_theme_text_color, this, tr("字体色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_theme_text_color = color;
                updateColorButton(m_themeTextColorBtn, color);
            }
        });
    }
    {
        m_selectTextColorLabel = new QLabel(tr("选择字体色:"));
        m_selectTextColorBtn = new QPushButton;
        m_selectTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_selectTextColorBtn, m_select_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_selectTextColorLabel);
        layout->addWidget(m_selectTextColorBtn);
        leftLayout->addRow(layout);
        connect(m_selectTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_select_text_color, this, tr("选择字体色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_select_text_color = color;
                updateColorButton(m_selectTextColorBtn, color);
            }
        });
    }
    {
        m_highlightColorLabel = new QLabel(tr("高亮色:"));
        m_highlightColorBtn = new QPushButton;
        m_highlightColorBtn->setFixedSize(40, 40);
        updateColorButton(m_highlightColorBtn, m_highlight_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_highlightColorLabel);
        layout->addWidget(m_highlightColorBtn);
        leftLayout->addRow(layout);
        connect(m_highlightColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_highlight_color, this, tr("选择高亮色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_highlight_color = color;
                updateColorButton(m_highlightColorBtn, color);
            }
        });
    }


    {
        m_disabledTextColorLabel = new QLabel(tr("禁用字体色:"));
        m_disabledTextColorBtn = new QPushButton;
        m_disabledTextColorBtn->setFixedSize(40, 40);
        updateColorButton(m_disabledTextColorBtn, m_disabled_text_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_disabledTextColorLabel);
        layout->addWidget(m_disabledTextColorBtn);
        midLayout->addRow(layout);
        connect(m_disabledTextColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_disabled_text_color, this, tr("禁用字体色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_disabled_text_color = color;
                updateColorButton(m_disabledTextColorBtn, color);
            }
        });
    }
    {
        m_separatorColorLabel = new QLabel(tr("分格栏颜色:"));
        m_separatorColorBtn = new QPushButton;
        m_separatorColorBtn->setFixedSize(40, 40);
        updateColorButton(m_separatorColorBtn, m_separator_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_separatorColorLabel);
        layout->addWidget(m_separatorColorBtn);
        midLayout->addRow(layout);
        connect(m_separatorColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_separator_color, this, tr("分格栏颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_separator_color = color;
                updateColorButton(m_separatorColorBtn, color);
            }
        });
    }
    {
        m_menuOutlineColorLabel = new QLabel(tr("菜单外框颜色:"));
        m_menuOutlineColorBtn = new QPushButton;
        m_menuOutlineColorBtn->setFixedSize(40, 40);
        updateColorButton(m_menuOutlineColorBtn, m_menu_outline_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_menuOutlineColorLabel);
        layout->addWidget(m_menuOutlineColorBtn);
        midLayout->addRow(layout);
        connect(m_menuOutlineColorBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_menu_outline_color, this, tr("菜单外框颜色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_menu_outline_color = color;
                updateColorButton(m_menuOutlineColorBtn, color);
            }
        });
    }
    {
        m_checkedIconLabel = new QLabel(tr("选中图标:"));
        m_checkedIconCombo = new No_Style_ComboBox;
        m_checkedIconCombo->setEditable(true);
        QStringList candidates = {":/base/this.svg", ":/base/this_white.svg", ":/base/empty.svg", ":/base/select.svg", ":/base/select_blue.svg"};
        for (const QString &s : candidates) m_checkedIconCombo->addItem(s, QVariant());
        m_checkedIconCombo->setEditable(true);
        m_checkedIconCombo->setCurrentText(m_checked_icon_path);

        m_importIcon1Btn = new QPushButton;
        connect(m_importIcon1Btn, &QPushButton::clicked, this, &Theme_Style_Dialog::onImportIcon1);

        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_checkedIconLabel);
        layout->addWidget(m_checkedIconCombo);
        layout->addWidget(m_importIcon1Btn);
        midLayout->addRow(layout);
    }
    {
        m_checkedSelectedIconLabel = new QLabel(tr("悬浮选中图标:"));
        m_checkedSelectedIconCombo = new No_Style_ComboBox;
        m_checkedIconCombo->setEditable(true);
        QStringList candidates = {":/base/this.svg", ":/base/this_white.svg", ":/base/empty.svg", ":/base/select.svg", ":/base/select_blue.svg"};
        for (const QString &s : candidates) m_checkedSelectedIconCombo->addItem(s, QVariant());
        m_checkedSelectedIconCombo->setEditable(true);
        m_checkedSelectedIconCombo->setCurrentText(m_checked_and_selected_icon_path);

        m_importIcon2Btn = new QPushButton;
        connect(m_importIcon2Btn, &QPushButton::clicked, this, &Theme_Style_Dialog::onImportIcon2);

        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_checkedSelectedIconLabel);
        layout->addWidget(m_checkedSelectedIconCombo);
        layout->addWidget(m_importIcon2Btn);
        midLayout->addRow(layout);
    }


    {
        m_blurTypeLabel = new QLabel(tr("模糊状态:"));
        m_blurTypeCombo = new No_Style_ComboBox;
        m_blurTypeCombo->addItem(tr("默认合成器处理"), 0);
        m_blurTypeCombo->addItem(tr("禁用模糊"), 1);
        m_blurTypeCombo->addItem(tr("优先KF5,失败自绘"), 2);
        m_blurTypeCombo->addItem(tr("强制自绘"), 3);
        m_blurTypeCombo->addItem(tr("强制KF5"), 4);
        m_blurTypeCombo->setCurrentIndex(m_on_blurring_type);
        rightLayout->addRow(m_blurTypeLabel, m_blurTypeCombo);
    }

    m_radiusLabel = new QLabel(tr("菜单圆角:"));
    m_radiusSpin = new QSpinBox;
    m_radiusSpin->setRange(1, INT_MAX);
    m_radiusSpin->setSingleStep(1);
    m_radiusSpin->setValue(m_radius);
    m_radiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_radiusLabel, m_radiusSpin);

    m_iconSizeLabel = new QLabel(tr("图标大小:"));
    m_iconSizeSpin = new QSpinBox;
    m_iconSizeSpin->setRange(1, INT_MAX);
    m_iconSizeSpin->setSingleStep(1);
    m_iconSizeSpin->setValue(m_icon_size);
    m_iconSizeSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_iconSizeLabel, m_iconSizeSpin);

    m_minWidthLabel = new QLabel(tr("最小宽度:"));
    m_minWidthSpin = new QSpinBox;
    m_minWidthSpin->setRange(1, INT_MAX);
    m_minWidthSpin->setSingleStep(1);
    m_minWidthSpin->setValue(m_min_width);
    m_minWidthSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_minWidthLabel, m_minWidthSpin);

    m_outlineWidthLabel = new QLabel(tr("外框宽度:"));
    m_outlineWidthSpin = new QSpinBox;
    m_outlineWidthSpin->setRange(-1, INT_MAX);
    m_outlineWidthSpin->setSingleStep(1);
    m_outlineWidthSpin->setValue(m_menu_outline_width);
    m_outlineWidthSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_outlineWidthLabel, m_outlineWidthSpin);

    m_blurRadiusLabel = new QLabel(tr("模糊圆角:"));
    m_blurRadiusSpin = new QSpinBox;
    m_blurRadiusSpin->setRange(1, INT_MAX);
    m_blurRadiusSpin->setSingleStep(1);
    m_blurRadiusSpin->setValue(m_blur_radius);
    m_blurRadiusSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_blurRadiusLabel, m_blurRadiusSpin);

    {
        m_fontLabel = new QLabel(tr("字体:"));
        m_fontBtn = new QPushButton;
        m_fontBtn->setMinimumHeight(30);
        updateWidgets();
        connect(m_fontBtn, &QPushButton::clicked, this, &Theme_Style_Dialog::onFontButtonClicked);
        midLayout->addRow(m_fontLabel, m_fontBtn);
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
void Theme_Style_Dialog::translateUI()
{
    setWindowTitle(tr("主题样式设置"));

    if (m_themeColorLabel) m_themeColorLabel->setText(tr("主题色:"));
    if (m_themeBgColorLabel) m_themeBgColorLabel->setText(tr("背景色:"));
    if (m_themeTextColorLabel) m_themeTextColorLabel->setText(tr("字体色:"));
    if (m_selectTextColorLabel) m_selectTextColorLabel->setText(tr("选择字体色:"));
    if (m_disabledTextColorLabel) m_disabledTextColorLabel->setText(tr("禁用字体色:"));
    if (m_separatorColorLabel) m_separatorColorLabel->setText(tr("分格栏颜色:"));
    if (m_menuOutlineColorLabel) m_menuOutlineColorLabel->setText(tr("菜单外框颜色:"));
    if (m_checkedIconLabel) m_checkedIconLabel->setText(tr("选中图标:"));
    if (m_checkedSelectedIconLabel) m_checkedSelectedIconLabel->setText(tr("悬浮选中图标:"));
    if (m_blurTypeLabel) m_blurTypeLabel->setText(tr("模糊状态:"));
    if (m_radiusLabel) m_radiusLabel->setText(tr("菜单圆角:"));
    if (m_iconSizeLabel) m_iconSizeLabel->setText(tr("图标大小:"));
    if (m_minWidthLabel) m_minWidthLabel->setText(tr("最小宽度:"));
    if (m_outlineWidthLabel) m_outlineWidthLabel->setText(tr("外框宽度:"));
    if (m_blurRadiusLabel) m_blurRadiusLabel->setText(tr("模糊圆角:"));
    if (m_fontLabel) m_fontLabel->setText(tr("字体:"));

    if (m_importIcon1Btn) m_importIcon1Btn->setText(tr("导入图像"));
    if (m_importIcon2Btn) m_importIcon2Btn->setText(tr("导入图像"));

    if (m_highlightColorLabel) m_highlightColorLabel->setText(tr("高亮色:"));

    if (m_blurTypeCombo)
    {
        int idx = m_blurTypeCombo->currentIndex();
        m_blurTypeCombo->clear();
        m_blurTypeCombo->addItem(tr("默认合成器处理"), 0);
        m_blurTypeCombo->addItem(tr("禁用模糊"), 1);
        m_blurTypeCombo->addItem(tr("优先KF5,失败自绘"), 2);
        m_blurTypeCombo->addItem(tr("强制自绘"), 3);
        m_blurTypeCombo->addItem(tr("强制KF5"), 4);
        if (idx >= 0 && idx < m_blurTypeCombo->count())
        {
            m_blurTypeCombo->setCurrentIndex(idx);
        }

    }

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Theme_Style_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Theme_Style_Dialog::updateWidgets()
{
    if (m_fontBtn)
    {
        QString text = m_text_font.family() + " " + QString::number(m_text_font.pointSizeF(), 'f', 1) + "pt";
        m_fontBtn->setText(text);
    }
}
void Theme_Style_Dialog::onFontButtonClicked()
{
    Double_Font_Dialog::showDialog(nullptr, m_text_font, [this](QFont newFont)
    {
        m_text_font = newFont;
        updateWidgets();
    },
    nullptr);
}
void Theme_Style_Dialog::onImportIcon1()
{
    QString filename = QFileDialog::getOpenFileName(nullptr, tr("获取图像"), QDir::homePath(), tr("图像文件") + "(*.png *.jpg *.jpeg *.svg *.gif *.bmp);;" + tr("所有文件") + "(*.*)");
    My_X11_Libs::X11_Raise();
    if (!filename.isEmpty())
    {
        m_checkedIconCombo->setCurrentText(filename);
    }
}
void Theme_Style_Dialog::onImportIcon2()
{
    QString filename = QFileDialog::getOpenFileName(nullptr, tr("获取图像"), QDir::homePath(), tr("图像文件") + "(*.png *.jpg *.jpeg *.svg *.gif *.bmp);;" + tr("所有文件") + "(*.*)");
    My_X11_Libs::X11_Raise();
    if (!filename.isEmpty())
    {
        m_checkedSelectedIconCombo->setCurrentText(filename);
    }
}
void Theme_Style_Dialog::showDialog(
    QWidget *parent,
    QColor &theme_color,
    QColor &theme_background_color,
    QColor &theme_text_color,
    QColor &select_text_color,
    QColor &disabled_text_color,
    QString &checked_icon_path,
    QString &checked_and_selected_icon_path,
    int &radius,
    int &icon_size,
    QColor &separator_color,
    int &min_width,
    int &on_blurring_type,
    QFont &text_font,
    QColor &menu_outline_color,
    int &menu_outline_width,
    int &blur_radius,
    QColor &highlight_color,
    std::function<void(QColor, QColor, QColor, QColor, QColor,
                       QString, QString, int, int, QColor, int, int,
                       QFont, QColor, int, int, QColor)> onAccepted,
    std::function<void()> onRejected)
{
    Theme_Style_Dialog *dialog = new Theme_Style_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_theme_color = theme_color;
    dialog->m_theme_background_color = theme_background_color;
    dialog->m_theme_text_color = theme_text_color;
    dialog->m_select_text_color = select_text_color;
    dialog->m_disabled_text_color = disabled_text_color;
    dialog->m_checked_icon_path = checked_icon_path;
    dialog->m_checked_and_selected_icon_path = checked_and_selected_icon_path;
    dialog->m_radius = radius;
    dialog->m_icon_size = icon_size;
    dialog->m_separator_color = separator_color;
    dialog->m_min_width = min_width;
    dialog->m_on_blurring_type = on_blurring_type;
    dialog->m_text_font = text_font;
    dialog->m_menu_outline_color = menu_outline_color;
    dialog->m_menu_outline_width = menu_outline_width;
    dialog->m_blur_radius = blur_radius;
    dialog->m_highlight_color = highlight_color;

    dialog->updateColorButton(dialog->m_themeColorBtn, theme_color);
    dialog->updateColorButton(dialog->m_themeBgColorBtn, theme_background_color);
    dialog->updateColorButton(dialog->m_themeTextColorBtn, theme_text_color);
    dialog->updateColorButton(dialog->m_selectTextColorBtn, select_text_color);
    dialog->updateColorButton(dialog->m_disabledTextColorBtn, disabled_text_color);
    dialog->updateColorButton(dialog->m_separatorColorBtn, separator_color);
    dialog->updateColorButton(dialog->m_menuOutlineColorBtn, menu_outline_color);
    dialog->updateColorButton(dialog->m_highlightColorBtn, highlight_color);

    dialog->m_checkedIconCombo->setCurrentText(checked_icon_path);
    dialog->m_checkedSelectedIconCombo->setCurrentText(checked_and_selected_icon_path);

    dialog->m_blurTypeCombo->setCurrentIndex(on_blurring_type);

    dialog->m_radiusSpin->setValue(radius);
    dialog->m_iconSizeSpin->setValue(icon_size);
    dialog->m_minWidthSpin->setValue(min_width);
    dialog->m_outlineWidthSpin->setValue(menu_outline_width);
    dialog->m_blurRadiusSpin->setValue(blur_radius);

    dialog->updateWidgets();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_theme_color,
                dialog->m_theme_background_color,
                dialog->m_theme_text_color,
                dialog->m_select_text_color,
                dialog->m_disabled_text_color,
                dialog->m_checkedIconCombo->currentText(),
                dialog->m_checkedSelectedIconCombo->currentText(),
                dialog->m_radiusSpin->value(),
                dialog->m_iconSizeSpin->value(),
                dialog->m_separator_color,
                dialog->m_minWidthSpin->value(),
                dialog->m_blurTypeCombo->currentIndex(),
                dialog->m_text_font,
                dialog->m_menu_outline_color,
                dialog->m_outlineWidthSpin->value(),
                dialog->m_blurRadiusSpin->value(),
                dialog->m_highlight_color
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
