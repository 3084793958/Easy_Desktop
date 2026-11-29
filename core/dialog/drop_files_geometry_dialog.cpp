#include "drop_files_geometry_dialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>

#include "core/tools/trans/trans_sender.h"

Drop_Files_Geometry_Dialog::Drop_Files_Geometry_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        translateUI();
    });
}
void Drop_Files_Geometry_Dialog::initUI()
{
    setWindowTitle(tr("拖入文件几何设置"));

    QFormLayout *leftLayout = new QFormLayout;
    QFormLayout *rightLayout = new QFormLayout;

    //左列
    m_xLabel = new QLabel(tr("X坐标:"));
    m_xSpin = new QSpinBox;
    m_xSpin->setRange(-2147483647, 2147483647);
    m_xSpin->setFixedSize(150, 40);
    leftLayout->addRow(m_xLabel, m_xSpin);

    m_yLabel = new QLabel(tr("Y坐标:"));
    m_ySpin = new QSpinBox;
    m_ySpin->setRange(-2147483647, 2147483647);
    m_ySpin->setFixedSize(150, 40);
    leftLayout->addRow(m_yLabel, m_ySpin);

    m_widthLabel = new QLabel(tr("宽度:"));
    m_widthSpin = new QSpinBox;
    m_widthSpin->setRange(0, 2147483647);
    m_widthSpin->setFixedSize(150, 40);
    leftLayout->addRow(m_widthLabel, m_widthSpin);

    m_heightLabel = new QLabel(tr("高度:"));
    m_heightSpin = new QSpinBox;
    m_heightSpin->setRange(0, 2147483647);
    m_heightSpin->setFixedSize(150, 40);
    leftLayout->addRow(m_heightLabel, m_heightSpin);

    //右列,在showDialog中判断隐藏
    m_deltaXLabel = new QLabel(tr("横向间隔:"));
    m_deltaXSpin = new QSpinBox;
    m_deltaXSpin->setRange(-2147483647, 2147483647);
    m_deltaXSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_deltaXLabel, m_deltaXSpin);

    m_deltaYLabel = new QLabel(tr("纵向间隔:"));
    m_deltaYSpin = new QSpinBox;
    m_deltaYSpin->setRange(-2147483647, 2147483647);
    m_deltaYSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_deltaYLabel, m_deltaYSpin);

    m_xNumLabel = new QLabel(tr("列数:"));
    m_xNumSpin = new QSpinBox;
    m_xNumSpin->setRange(1, 2147483647);
    m_xNumSpin->setFixedSize(150, 40);
    rightLayout->addRow(m_xNumLabel, m_xNumSpin);

    m_showCloseLabel = new QLabel(tr("显示关闭按钮:"));
    m_showCloseCheck = new QCheckBox;
    rightLayout->addRow(m_showCloseLabel, m_showCloseCheck);




    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);


    QHBoxLayout *hLayout = new QHBoxLayout;
    hLayout->addLayout(leftLayout);
    hLayout->addLayout(rightLayout);
    hLayout->setStretch(0, 1);
    hLayout->setStretch(1, 1);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->addLayout(hLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    translateUI();
}
void Drop_Files_Geometry_Dialog::translateUI()
{
    setWindowTitle(tr("拖放文件几何设置"));
    if (m_xLabel) m_xLabel->setText(tr("X坐标:"));
    if (m_yLabel) m_yLabel->setText(tr("Y坐标:"));
    if (m_widthLabel) m_widthLabel->setText(tr("宽度:"));
    if (m_heightLabel) m_heightLabel->setText(tr("高度:"));
    if (m_deltaXLabel) m_deltaXLabel->setText(tr("横向间隔:"));
    if (m_deltaYLabel) m_deltaYLabel->setText(tr("纵向间隔:"));
    if (m_xNumLabel) m_xNumLabel->setText(tr("列数:"));
    if (m_showCloseLabel) m_showCloseLabel->setText(tr("显示关闭按钮:"));

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok)) btn->setText(tr("确定"));
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel)) btn->setText(tr("取消"));
    }
}
void Drop_Files_Geometry_Dialog::showDialog(
    QWidget *parent,
    int fileCount,
    int &x,
    int &y,
    int &width,
    int &height,
    int &delta_x,
    int &delta_y,
    int &x_num,
    bool &show_close_button,
    std::function<void(int, int, int, int, int, int, int, bool)> onAccepted,
    std::function<void()> onRejected)
{
    Drop_Files_Geometry_Dialog *dialog = new Drop_Files_Geometry_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    dialog->m_fileCount = fileCount;

    dialog->m_xSpin->setValue(x);
    dialog->m_ySpin->setValue(y);
    dialog->m_widthSpin->setValue(width);
    dialog->m_heightSpin->setValue(height);
    dialog->m_deltaXSpin->setValue(delta_x);
    dialog->m_deltaYSpin->setValue(delta_y);
    dialog->m_xNumSpin->setValue(x_num);
    dialog->m_showCloseCheck->setChecked(show_close_button);

    bool showExtra = (fileCount > 1);
    dialog->m_deltaXLabel->setVisible(showExtra);
    dialog->m_deltaXSpin->setVisible(showExtra);
    dialog->m_deltaYLabel->setVisible(showExtra);
    dialog->m_deltaYSpin->setVisible(showExtra);
    dialog->m_xNumLabel->setVisible(showExtra);
    dialog->m_xNumSpin->setVisible(showExtra);

    if (!showExtra)
    {
        dialog->m_xNumSpin->setValue(1);
        dialog->m_deltaXSpin->setValue(0);
        dialog->m_deltaYSpin->setValue(0);
    }

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted(
                dialog->m_xSpin->value(),
                dialog->m_ySpin->value(),
                dialog->m_widthSpin->value(),
                dialog->m_heightSpin->value(),
                dialog->m_deltaXSpin->value(),
                dialog->m_deltaYSpin->value(),
                dialog->m_xNumSpin->value(),
                dialog->m_showCloseCheck->isChecked()
            );
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected) onRejected();
    });

    dialog->show();
}
