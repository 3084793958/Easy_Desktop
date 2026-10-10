#include "file_messagebox.h"

File_MessageBox::File_MessageBox(QWidget *parent, QString filename, int *strategy, int *autoConflictStrategy)
    :QMessageBox(parent)
    ,m_strategy(strategy)
    ,m_autoConflictStrategy(autoConflictStrategy)
{
    this->setWindowTitle(tr("该文件已存在"));
    this->setText(QString("\"%1\"").arg(filename) + tr("已存在"));
    this->setInformativeText(tr("选择操作:"));
    buttonOverwrite = this->addButton(tr("覆盖"), QMessageBox::AcceptRole);
    buttonCoexist = this->addButton(tr("共存"), QMessageBox::ActionRole);
    buttonCancel = this->addButton(tr("取消"), QMessageBox::RejectRole);
    this->setCheckBox(checkAuto);
}
void File_MessageBox::Setup()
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
