#include "viewer_appearance_dialog.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <climits>
#include "core/tools/trans/trans_sender.h"

Viewer_Appearance_Dialog::Viewer_Appearance_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Viewer_Appearance_Dialog::initUI()
{
    setWindowTitle(tr("视口外观设置"));

    QFormLayout *formLayout = new QFormLayout;
    {
        m_docBgLabel = new QLabel(tr("文档背景色:"));
        m_docBgBtn = new QPushButton;
        m_docBgBtn->setFixedSize(40, 40);
        updateColorButton(m_docBgBtn, m_doc_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_docBgLabel);
        layout->addWidget(m_docBgBtn);
        formLayout->addRow(layout);
        connect(m_docBgBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_doc_bg_color, this, tr("文档背景色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_doc_bg_color = color;
                updateColorButton(m_docBgBtn, color);
            }
        });
    }
    {
        m_docRadiusLabel = new QLabel(tr("文档圆角:"));
        m_docRadiusSpin = new QSpinBox;
        m_docRadiusSpin->setRange(0, INT_MAX);
        m_docRadiusSpin->setSingleStep(1);
        m_docRadiusSpin->setValue(m_doc_radius);
        m_docRadiusSpin->setFixedSize(150, 40);
        formLayout->addRow(m_docRadiusLabel, m_docRadiusSpin);
    }
    {
        m_viewportBgLabel = new QLabel(tr("视口底色:"));
        m_viewportBgBtn = new QPushButton;
        m_viewportBgBtn->setFixedSize(40, 40);
        updateColorButton(m_viewportBgBtn, m_viewport_bg_color);
        QHBoxLayout *layout = new QHBoxLayout;
        layout->addWidget(m_viewportBgLabel);
        layout->addWidget(m_viewportBgBtn);
        formLayout->addRow(layout);
        connect(m_viewportBgBtn, &QPushButton::clicked, this, [this]()
        {
            QColor color = QColorDialog::getColor(m_viewport_bg_color, this, tr("视口底色"), QColorDialog::ShowAlphaChannel);
            if (color.isValid())
            {
                m_viewport_bg_color = color;
                updateColorButton(m_viewportBgBtn, color);
            }
        });
    }
    {
        m_viewportRadiusLabel = new QLabel(tr("视口圆角:"));
        m_viewportRadiusSpin = new QSpinBox;
        m_viewportRadiusSpin->setRange(0, INT_MAX);
        m_viewportRadiusSpin->setSingleStep(1);
        m_viewportRadiusSpin->setValue(m_viewport_radius);
        m_viewportRadiusSpin->setFixedSize(150, 40);
        formLayout->addRow(m_viewportRadiusLabel, m_viewportRadiusSpin);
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
void Viewer_Appearance_Dialog::translateUI()
{
    setWindowTitle(tr("视口外观设置"));
    if (m_docBgLabel)
    {
        m_docBgLabel->setText(tr("文档背景色:"));
    }
    if (m_docRadiusLabel)
    {
        m_docRadiusLabel->setText(tr("文档圆角:"));
    }
    if (m_viewportBgLabel)
    {
        m_viewportBgLabel->setText(tr("视口底色:"));
    }
    if (m_viewportRadiusLabel)
    {
        m_viewportRadiusLabel->setText(tr("视口圆角:"));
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
void Viewer_Appearance_Dialog::updateColorButton(QPushButton *button, const QColor &color)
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
void Viewer_Appearance_Dialog::showDialog(
    QWidget *parent,
    QColor &doc_bg_color,
    int &doc_radius,
    QColor &viewport_bg_color,
    int &viewport_radius,
    std::function<void(QColor, int, QColor, int)> onAccepted,
    std::function<void()> onRejected)
{
    Viewer_Appearance_Dialog *dialog = new Viewer_Appearance_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_doc_bg_color = doc_bg_color;
    dialog->m_doc_radius = doc_radius;
    dialog->m_viewport_bg_color = viewport_bg_color;
    dialog->m_viewport_radius = viewport_radius;

    dialog->updateColorButton(dialog->m_docBgBtn, doc_bg_color);
    dialog->m_docRadiusSpin->setValue(doc_radius);
    dialog->updateColorButton(dialog->m_viewportBgBtn, viewport_bg_color);
    dialog->m_viewportRadiusSpin->setValue(viewport_radius);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(dialog->m_doc_bg_color, dialog->m_docRadiusSpin->value(),
                       dialog->m_viewport_bg_color, dialog->m_viewportRadiusSpin->value());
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
