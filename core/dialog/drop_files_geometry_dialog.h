#ifndef DROP_FILES_GEOMETRY_DIALOG_H
#define DROP_FILES_GEOMETRY_DIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <functional>

class Drop_Files_Geometry_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Drop_Files_Geometry_Dialog(QWidget *parent = nullptr);

    static void showDialog(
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
        std::function<void(int, int, int, int, int, int, int, bool)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private:
    void initUI();
private slots:
    void translateUI();

private:
    QSpinBox *m_xSpin = nullptr;
    QSpinBox *m_ySpin = nullptr;
    QSpinBox *m_widthSpin = nullptr;
    QSpinBox *m_heightSpin = nullptr;
    QSpinBox *m_deltaXSpin = nullptr;
    QSpinBox *m_deltaYSpin = nullptr;
    QSpinBox *m_xNumSpin = nullptr;
    QCheckBox *m_showCloseCheck = nullptr;

    QLabel *m_xLabel = nullptr;
    QLabel *m_yLabel = nullptr;
    QLabel *m_widthLabel = nullptr;
    QLabel *m_heightLabel = nullptr;
    QLabel *m_deltaXLabel = nullptr;
    QLabel *m_deltaYLabel = nullptr;
    QLabel *m_xNumLabel = nullptr;
    QLabel *m_showCloseLabel = nullptr;

    int m_fileCount = 0;
};

#endif // DROP_FILES_GEOMETRY_DIALOG_H
