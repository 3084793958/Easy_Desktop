#ifndef LOCAL_OR_REMOTE_IMAGE_DIALOG_H
#define LOCAL_OR_REMOTE_IMAGE_DIALOG_H

#include <QDialog>
#include <QString>
#include <functional>

class QRadioButton;
class QLineEdit;
class QPushButton;

class Local_or_Remote_Image_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Local_or_Remote_Image_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QString &path_or_url,
        bool &isRemote,
        std::function<void(const QString &, bool)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );
private slots:
    void onBrowseLocal();
    void translateUI();
private:
    void initUI();

    QRadioButton *m_localRadio = nullptr;
    QRadioButton *m_remoteRadio = nullptr;
    QLineEdit *m_pathEdit = nullptr;
    QPushButton *m_browseBtn = nullptr;

    QString m_path_or_url;
    bool m_isRemote = false;
};

#endif // LOCAL_OR_REMOTE_IMAGE_DIALOG_H
