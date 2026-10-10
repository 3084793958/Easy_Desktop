#include "multilinetextinputdialog.h"
#include <QDialogButtonBox>
#include <QVBoxLayout>
MultiLineTextInputDialog::MultiLineTextInputDialog(QWidget *parent)
    :QDialog(parent)
{
    setVisible(false);
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    setModal(false);
    m_textEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(info_label);
    layout->addWidget(m_textEdit, 1);
    layout->addWidget(buttonBox, 0);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);
}
QString MultiLineTextInputDialog::getText() const
{
    return m_textEdit->toPlainText();
}
QStringList MultiLineTextInputDialog::getLines() const
{
    return getText().split('\n', Qt::SkipEmptyParts);
}
void MultiLineTextInputDialog::Setup(title_trans_data raw, title_trans_data, QString PlainText,
                                     std::function<void()> onAccepted, std::function<void()> onRejected, bool use_self_font, QFont font)
{
    if (this->isVisible())
    {
        this->reject();
    }

    save_raw = raw;

    if (use_self_font)
    {
        m_textEdit->set_Basic_Font(font);
    }

    trans_UI();
    m_textEdit->setText(PlainText);

    QMetaObject::Connection conn1;
    QMetaObject::Connection conn2;
    conn1 = QObject::connect(this, &QDialog::accepted, this, [conn1, conn2, onAccepted]()
    {
        if (onAccepted)
        {
            onAccepted();
        }
        QObject::disconnect(conn1);
        QObject::disconnect(conn2);
    });

    conn2 = QObject::connect(this, &QDialog::rejected, this, [conn1, conn2, onRejected]()
    {
        if (onRejected)
        {
            onRejected();
        }
        QObject::disconnect(conn1);
        QObject::disconnect(conn2);
    });

    this->show();
}
void MultiLineTextInputDialog::p_save(QSettings *settings, QString Token)
{
    m_textEdit->H_save(settings, Token);
}
void MultiLineTextInputDialog::p_load(QSettings *settings, QString Token)
{
    m_textEdit->H_load(settings, Token);
}
void MultiLineTextInputDialog::p_save_no_text(QSettings *settings, QString Token)
{
    m_textEdit->H_save_no_text(settings, Token);
}
void MultiLineTextInputDialog::p_load_no_text(QSettings *settings, QString Token)
{
    m_textEdit->H_load_no_text(settings, Token);
}
void MultiLineTextInputDialog::trans_UI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("MultiLineTextInputDialog") : save_raw.object_name.toUtf8();
    setWindowTitle(QCoreApplication::translate(ctxData, save_raw.Title.toUtf8()));

    info_label->setText(QCoreApplication::translate(ctxData, save_raw.Info.toUtf8()));
}
MultiLineTextInputDialog::title_trans_data::title_trans_data(QString m_title, QString m_info, QString m_object_name)
    :Title(m_title)
    ,Info(m_info)
    ,object_name(m_object_name)
{}
