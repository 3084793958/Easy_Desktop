#ifndef LOADER_RESULT_DIALOG_H
#define LOADER_RESULT_DIALOG_H

#include <QDialog>
#include <QLabel>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <functional>

struct LoaderResult
{
    QString name;
    int code;//0:全成功,1:部分成功,-1:彻底失败,-2:保留旧库
    std::function<int(bool)> loadFunc;//forceReload -> new code
};

class Loader_Result_Dialog : public QDialog
{
    Q_OBJECT

public:
    explicit Loader_Result_Dialog(QWidget *parent = nullptr, const QList<LoaderResult> &results = QList<LoaderResult>());

    static void showDialog(
        QWidget *parent,
        const QList<LoaderResult> &results,
        std::function<void()> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private:
    void initUI(const QList<LoaderResult> &results);

private slots:
    void translateUI();

private:
    QList<LoaderResult> m_results;
    QList<QLabel*> m_statusLabels;
    QList<QCheckBox*> m_checkBoxes;
};

#endif // LOADER_RESULT_DIALOG_H
