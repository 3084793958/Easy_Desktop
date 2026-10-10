#include "loader_result_dialog.h"
#include "core/tools/trans/trans_sender.h"

Loader_Result_Dialog::Loader_Result_Dialog(QWidget *parent, const QList<LoaderResult> &results)
    : QDialog(parent)
    , m_results(results)
{
    initUI(results);
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &Loader_Result_Dialog::translateUI);
}
void Loader_Result_Dialog::initUI(const QList<LoaderResult> &results)
{
    m_statusLabels.clear();
    m_checkBoxes.clear();

    setWindowTitle(tr("动态库加载结果"));

    QLayout *oldLayout = layout();
    if (oldLayout)
    {
        delete oldLayout;
    }

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    for (const LoaderResult &r : results)
    {
        QHBoxLayout *rowLayout = new QHBoxLayout;
        QString statusText;
        switch (r.code)
        {
            case 0:
            {
                statusText = tr("完全成功");
                break;
            }
            case 1:
            {
                statusText = tr("部分成功");
                break;
            }
            case -1:
            {
                statusText = tr("加载失败");
                break;
            }
            case -2:
            {
                statusText = tr("保留旧库");
                break;
            }
            default:
            {
                statusText = tr("未知状态");
                break;
            }
        }

        QLabel *nameLabel = new QLabel(r.name + ":", this);
        QLabel *statusLabel = new QLabel(statusText, this);
        m_statusLabels.append(statusLabel);

        rowLayout->addWidget(nameLabel);
        rowLayout->addWidget(statusLabel);

        if (r.code == -2)
        {
            QCheckBox *cb = new QCheckBox(tr("强制重载"), this);
            cb->setChecked(false);
            m_checkBoxes.append(cb);
            rowLayout->addWidget(cb);
        }

        rowLayout->addStretch();
        mainLayout->addLayout(rowLayout);
    }

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);

    setLayout(mainLayout);
    translateUI();
}
void Loader_Result_Dialog::translateUI()
{
    setWindowTitle(tr("动态库加载结果"));

    int idx = 0;
    for (const LoaderResult &r : m_results)
    {
        if (idx < m_statusLabels.size())
        {
            QString statusText;
            switch (r.code)
            {
                case 0:
                {
                    statusText = tr("完全成功");
                    break;
                }
                case 1:
                {
                    statusText = tr("*部分成功");
                    break;
                }
                case -1:
                {
                    statusText = tr("!加载失败");
                    break;
                }
                case -2:
                {
                    statusText = tr("*!保留旧库");
                    break;
                }
                default:
                {
                    statusText = tr("?未知状态");
                    break;
                }
            }
            m_statusLabels[idx]->setText(statusText);
        }
        idx++;
    }

    for (QCheckBox *cb : m_checkBoxes)
    {
        if (cb)
        {
            cb->setText(tr("强制重载"));
        }
    }

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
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

void Loader_Result_Dialog::showDialog(
    QWidget *parent,
    const QList<LoaderResult> &results,
    std::function<void()> onAccepted,
    std::function<void()> onRejected)
{
    Loader_Result_Dialog *dialog = new Loader_Result_Dialog(parent, results);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted, results]()
    {
        QList<LoaderResult> updatedResults = results;
        bool anyChecked = false;
        int checkIndex = 0;
        for (LoaderResult &r : updatedResults)
        {
            if (r.code == -2)
            {
                if (checkIndex < dialog->m_checkBoxes.size() && dialog->m_checkBoxes[checkIndex]->isChecked())
                {
                    int newCode = r.loadFunc(true);
                    if (newCode != r.code)
                    {
                        r.code = newCode;
                        anyChecked = true;
                    }
                }
                checkIndex++;
            }
        }

        if (anyChecked)
        {
            Loader_Result_Dialog::showDialog(
                nullptr,
                updatedResults,
                nullptr,
                nullptr
            );
        }
        else
        {
            if (onAccepted)
            {
                onAccepted();
            }
        }
    });

    if (onRejected)
    {
        QObject::connect(dialog, &QDialog::rejected, [onRejected]()
        {
            onRejected();
        });
    }

    dialog->show();
}
