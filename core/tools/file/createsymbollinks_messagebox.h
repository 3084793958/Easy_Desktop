#ifndef CREATESYMBOLLINKS_MESSAGEBOX_H
#define CREATESYMBOLLINKS_MESSAGEBOX_H

#include <QMessageBox>
#include <QCheckBox>

#include "core/tools/trans/trans_action.h"

class CreateSymbolLinks_MessageBox : public QMessageBox
{
public:
    explicit CreateSymbolLinks_MessageBox(QWidget *parent, QString filename, bool isLink, int *strategy, int *autoConflictStrategy);
    void Setup();

private:
    QCheckBox *checkAuto = new Trans_CheckBox(tr("记住我的选择，以后自动处理"), "记住我的选择，以后自动处理", this->metaObject()->className(), this);
    QPushButton *buttonOverwrite = nullptr;
    QPushButton *buttonCoexist = nullptr;
    QPushButton *buttonCancel = nullptr;
    int *m_strategy = nullptr;
    int *m_autoConflictStrategy = nullptr;
    bool m_isLink = false;
};

#endif // CREATESYMBOLLINKS_MESSAGEBOX_H
