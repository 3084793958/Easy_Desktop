#include "createsymbollinks_messagebox.h"

CreateSymbolLinks_MessageBox::CreateSymbolLinks_MessageBox(QWidget *parent, QString filename, bool isLink, int *strategy, int *autoConflictStrategy)
    : QMessageBox(parent)
    , m_strategy(strategy)
    , m_autoConflictStrategy(autoConflictStrategy)
    , m_isLink(isLink)
{
    this->setWindowTitle(tr("目标已存在"));
    if (m_isLink)
    {
        this->setText(QString("\"%1\"").arg(filename) + tr(" 已被符号链接占用"));
    }
    else
    {
        this->setText(QString("\"%1\"").arg(filename) + tr(" 已被文件或目录占用"));
    }
    this->setInformativeText(tr("选择操作:"));
    buttonOverwrite = this->addButton(tr("覆盖"), QMessageBox::AcceptRole);
    buttonCoexist = this->addButton(tr("共存"), QMessageBox::ActionRole);
    buttonCancel = this->addButton(tr("取消"), QMessageBox::RejectRole);
    this->setCheckBox(checkAuto);
}

void CreateSymbolLinks_MessageBox::Setup()
{
    this->exec();
    if (!m_strategy) return;
    if (!m_autoConflictStrategy) return;
    if (this->clickedButton() == nullptr)
    {
        *m_strategy = 2;
    }
    if (this->clickedButton() == dynamic_cast<QAbstractButton *>(buttonOverwrite))
    {
        *m_strategy = 0;
    }
    else if (this->clickedButton() == dynamic_cast<QAbstractButton *>(buttonCoexist))
    {
        *m_strategy = 1;
    }
    else
    {
        *m_strategy = 2;
    }
    if (checkAuto->isChecked())
    {
        *m_autoConflictStrategy = *m_strategy;
    }
}
