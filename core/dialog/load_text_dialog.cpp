#include "load_text_dialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QFileDialog>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QFile>
#include <QTextCodec>
#include <QDir>
#include "core/tools/trans/trans_sender.h"
#include "core/tools/my_x11_libs.h"
#include "core/nostylecontrol/no_style_combobox.h"

Load_Text_Dialog::Load_Text_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [this]()
    {
        translateUI();
    });
}
void Load_Text_Dialog::initUI()
{
    setWindowTitle(tr("加载文本"));
    m_pathEdit = new QLineEdit;
    m_pathEdit->setPlaceholderText(tr("请选择文本文件"));
    m_browseBtn = new QPushButton(tr("浏览"));
    connect(m_browseBtn, &QPushButton::clicked, this, &Load_Text_Dialog::onBrowseFile);
    QHBoxLayout *pathLayout = new QHBoxLayout;
    pathLayout->addWidget(m_pathEdit, 1);
    pathLayout->addWidget(m_browseBtn);
    m_modeCombo = new No_Style_ComboBox;
    m_modeCombo->addItem(tr("纯文本"), 0);
    m_modeCombo->addItem(tr("Markdown"), 1);
    m_modeCombo->addItem(tr("HTML"), 2);
    m_encodingCombo = new No_Style_ComboBox;
    m_encodingCombo->addItem(tr("UTF-8"), "UTF-8");
    m_encodingCombo->addItem(tr("UTF-16"), "UTF-16");
    m_encodingCombo->addItem(tr("UTF-16LE"), "UTF-16LE");
    m_encodingCombo->addItem(tr("UTF-16BE"), "UTF-16BE");
    m_encodingCombo->addItem(tr("GBK"), "GBK");
    m_encodingCombo->addItem(tr("GB2312"), "GB2312");
    m_encodingCombo->addItem(tr("Big5"), "Big5");
    m_encodingCombo->addItem(tr("Latin1 (ISO-8859-1)"), "ISO-8859-1");
    m_encodingCombo->addItem(tr("Shift-JIS"), "Shift-JIS");
    m_encodingCombo->setCurrentIndex(0);
    QFormLayout *formLayout = new QFormLayout;
    formLayout->addRow(tr("文件路径:"), pathLayout);
    formLayout->addRow(tr("加载模式:"), m_modeCombo);
    formLayout->addRow(tr("文件编码:"), m_encodingCombo);
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &Load_Text_Dialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);
    translateUI();
}
void Load_Text_Dialog::onBrowseFile()
{
    QString filename = QFileDialog::getOpenFileName(nullptr, tr("选择文本文件"), QDir::homePath(), tr("文本文件") + "(*.txt *.md *.html *.htm);;" + tr("所有文件") + "(*.*)");
    My_X11_Libs::X11_Raise();
    if (!filename.isEmpty())
    {
        m_pathEdit->setText(filename);
    }
}
void Load_Text_Dialog::accept()
{
    QString path = m_pathEdit->text().trimmed();
    if (path.isEmpty())
    {
        QMessageBox::warning(this, tr("警告"), tr("请选择文件"));
        return;
    }
    if (!QFile::exists(path))
    {
        QMessageBox::warning(this, tr("警告"), tr("文件不存在"));
        return;
    }
    QString content = loadFileContent();
    if (content.isNull())
    {
        QMessageBox::warning(this, tr("警告"), tr("无法读取文件"));
        return;
    }
    m_loadedText = content;
    m_mode = m_modeCombo->currentData().toInt();
    QDialog::accept();
}
QString Load_Text_Dialog::loadFileContent() const
{
    QString path = m_pathEdit->text().trimmed();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        return QString();
    }
    QByteArray data = file.readAll();
    file.close();
    QString codecName = m_encodingCombo->currentData().toString();
    QTextCodec *codec = QTextCodec::codecForName(codecName.toLatin1());
    if (!codec)
    {
        codec = QTextCodec::codecForLocale();
    }
    return codec->toUnicode(data);
}
int Load_Text_Dialog::currentMode() const
{
    return m_modeCombo->currentData().toInt();
}
void Load_Text_Dialog::showDialog(
    QWidget *parent,
    std::function<void(const QString &, int)> onAccepted,
    std::function<void()> onRejected)
{
    Load_Text_Dialog *dialog = new Load_Text_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(dialog->m_loadedText, dialog->m_mode);
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
void Load_Text_Dialog::translateUI()
{
    setWindowTitle(tr("加载文本"));
    if (m_pathEdit) m_pathEdit->setPlaceholderText(tr("请选择文本文件"));
    if (m_browseBtn) m_browseBtn->setText(tr("浏览"));
    if (m_modeCombo)
    {
        m_modeCombo->setItemText(0, tr("纯文本"));
        m_modeCombo->setItemText(1, tr("Markdown"));
        m_modeCombo->setItemText(2, tr("HTML"));
    }
    if (m_encodingCombo)
    {
        m_encodingCombo->setItemText(0, tr("UTF-8"));
        m_encodingCombo->setItemText(1, tr("UTF-16"));
        m_encodingCombo->setItemText(2, tr("UTF-16LE"));
        m_encodingCombo->setItemText(3, tr("UTF-16BE"));
        m_encodingCombo->setItemText(4, tr("GBK"));
        m_encodingCombo->setItemText(5, tr("GB2312"));
        m_encodingCombo->setItemText(6, tr("Big5"));
        m_encodingCombo->setItemText(7, tr("Latin1 (ISO-8859-1)"));
        m_encodingCombo->setItemText(8, tr("Shift-JIS"));
    }
    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
