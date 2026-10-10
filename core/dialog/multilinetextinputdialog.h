#ifndef MULTILINETEXTINPUTDIALOG_H
#define MULTILINETEXTINPUTDIALOG_H
#include "core/my_lineedit.h"
#include <QDialog>
class MultiLineTextInputDialog : public QDialog
{
    Q_OBJECT
public:
    struct title_trans_data
    {
        title_trans_data(QString m_title = "", QString m_info = "", QString m_object_name = "");
        QString Title;
        QString Info;
        QString object_name;
    };
    explicit MultiLineTextInputDialog(QWidget *parent = nullptr);
    QString getText() const;
    QStringList getLines() const;
    void Setup(title_trans_data raw, title_trans_data trans, QString PlainText, std::function<void()> onAccepted, std::function<void()> onRejected, bool use_self_font = false, QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont));
    void p_save(QSettings *settings, QString Token);
    void p_load(QSettings *settings, QString Token);
    void p_save_no_text(QSettings *settings, QString Token);
    void p_load_no_text(QSettings *settings, QString Token);
private:
    void trans_UI();
    title_trans_data save_raw;
    Basic_TextEdit *m_textEdit = new Basic_TextEdit(this);
    QLabel *info_label = new QLabel(this);
};

#endif // MULTILINETEXTINPUTDIALOG_H
