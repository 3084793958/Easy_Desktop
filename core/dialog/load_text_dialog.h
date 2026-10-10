#ifndef LOAD_TEXT_DIALOG_H
#define LOAD_TEXT_DIALOG_H

#include <QDialog>
#include <QString>
#include <functional>

class QLineEdit;
class QPushButton;
class QComboBox;

class Load_Text_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Load_Text_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        std::function<void(const QString &, int)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

protected:
    void accept() override;

private slots:
    void onBrowseFile();
    void translateUI();

private:
    void initUI();
    QString loadFileContent() const;
    int currentMode() const;

    QLineEdit *m_pathEdit = nullptr;
    QPushButton *m_browseBtn = nullptr;
    QComboBox *m_modeCombo = nullptr;
    QComboBox *m_encodingCombo = nullptr;

    QString m_loadedText;
    int m_mode = 0;
};

#endif // LOAD_TEXT_DIALOG_H
