#ifndef FILE_MESSAGEBOX_H
#define FILE_MESSAGEBOX_H

#include <QMessageBox>
#include <QCheckBox>

#include "core/tools/trans/trans_action.h"
class File_MessageBox : public QMessageBox
{
public:
    explicit File_MessageBox(QWidget *parent, QString filename, int *strategy, int *autoConflictStrategy);
    void Setup();
private:
    QCheckBox *checkAuto = new Trans_CheckBox(tr("记住我的选择，以后自动处理"), "记住我的选择，以后自动处理", this->metaObject()->className(), this);
    QPushButton *buttonOverwrite = nullptr;
    QPushButton *buttonCoexist = nullptr;
    QPushButton *buttonCancel = nullptr;
    int *m_strategy = nullptr;
    int *m_autoConflictStrategy = nullptr;
};

#endif // FILE_MESSAGEBOX_H
