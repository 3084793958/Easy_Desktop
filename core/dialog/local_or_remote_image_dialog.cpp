#include "local_or_remote_image_dialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QRadioButton>
#include <QLineEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QDialogButtonBox>
#include "core/tools/trans/trans_sender.h"
#include "core/nostylecontrol/no_style_combobox.h"
#include "core/tools/my_x11_libs.h"

Local_or_Remote_Image_Dialog::Local_or_Remote_Image_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [this]()
    {
        translateUI();
    });
}
void Local_or_Remote_Image_Dialog::initUI()
{
    setWindowTitle(tr("图像标注"));

    m_localRadio = new QRadioButton(tr("本地文件"));
    m_remoteRadio = new QRadioButton(tr("网络地址"));
    m_localRadio->setChecked(true);

    m_pathEdit = new QLineEdit;
    m_pathEdit->setPlaceholderText(tr("选择本地文件或输入URL"));

    m_browseBtn = new QPushButton(tr("浏览"));
    connect(m_browseBtn, &QPushButton::clicked, this, &Local_or_Remote_Image_Dialog::onBrowseLocal);

    QHBoxLayout *radioLayout = new QHBoxLayout;
    radioLayout->addWidget(m_localRadio);
    radioLayout->addWidget(m_remoteRadio);
    radioLayout->addStretch();

    QHBoxLayout *pathLayout = new QHBoxLayout;
    pathLayout->addWidget(m_pathEdit, 1);
    pathLayout->addWidget(m_browseBtn);

    QFormLayout *formLayout = new QFormLayout;
    formLayout->addRow(radioLayout);
    formLayout->addRow(pathLayout);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    connect(m_localRadio, &QRadioButton::toggled, this, [this](bool checked)
    {
        m_browseBtn->setEnabled(checked);
        m_pathEdit->setPlaceholderText(checked ? tr("选择本地文件") : tr("输入网络地址"));
    });

    translateUI();
}
void Local_or_Remote_Image_Dialog::onBrowseLocal()
{
    QString filename = QFileDialog::getOpenFileName(nullptr, tr("选择图片"), QDir::homePath(), tr("图像文件") + "(*.png *.jpg *.jpeg *.bmp *.gif);;" + tr("所有文件") + "(*.*)");
    My_X11_Libs::X11_Raise();
    if (!filename.isEmpty())
    {
        m_pathEdit->setText(filename);
    }
}
void Local_or_Remote_Image_Dialog::translateUI()
{
    setWindowTitle(tr("图像标注"));
    if (m_localRadio) m_localRadio->setText(tr("本地文件"));
    if (m_remoteRadio) m_remoteRadio->setText(tr("网络地址"));
    if (m_browseBtn) m_browseBtn->setText(tr("浏览"));
    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Local_or_Remote_Image_Dialog::showDialog(
    QWidget *parent,
    QString &path_or_url,
    bool &isRemote,
    std::function<void(const QString &, bool)> onAccepted,
    std::function<void()> onRejected)
{
    Local_or_Remote_Image_Dialog *dialog = new Local_or_Remote_Image_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_path_or_url = path_or_url;
    dialog->m_isRemote = isRemote;
    dialog->m_localRadio->setChecked(!isRemote);
    dialog->m_remoteRadio->setChecked(isRemote);
    dialog->m_pathEdit->setText(path_or_url);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(dialog->m_pathEdit->text(), dialog->m_remoteRadio->isChecked());
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
