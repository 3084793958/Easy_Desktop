#ifndef VISUAL_CHART_SETTINGS_DIALOG_H
#define VISUAL_CHART_SETTINGS_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QComboBox>
#include <QLabel>

class Visual_Chart_Settings_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Visual_Chart_Settings_Dialog(QWidget *parent = nullptr);

    struct Settings
    {
        explicit Settings();
        explicit Settings(int m_x_num, int m_y_num,
                          QColor m_gird_color, QColor m_text_color, QColor m_focus_color,
                          short m_legend_pos, int m_legend_style);
        int x_num = 6;
        int y_num = 5;
        QColor grid_color = Qt::black;
        QColor text_color = Qt::black;
        QColor focus_color = QColor(72, 226, 237, 255);
        short legend_pos = 3;
        int legend_style = 1;
    };

    Settings getSettings() const;
    static void showDialog(QWidget *parent, Settings &settings,
                           std::function<void(const Settings &)> onAccepted,
                           std::function<void()> onRejected);

private slots:
    void onGridColorClicked();
    void onTextColorClicked();
    void onFocusColorClicked();
    void translateUI();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    QSpinBox *m_xNumSpin = nullptr;
    QSpinBox *m_yNumSpin = nullptr;
    QPushButton *m_gridColorBtn = nullptr;
    QPushButton *m_textColorBtn = nullptr;
    QPushButton *m_focusColorBtn = nullptr;
    QComboBox *m_legendPosCombo = nullptr;
    QComboBox *m_legendStyleCombo = nullptr;
    QLabel *m_xLabel = nullptr;
    QLabel *m_yLabel = nullptr;
    QLabel *m_gridLabel = nullptr;
    QLabel *m_textLabel = nullptr;
    QLabel *m_focusLabel = nullptr;
    QLabel *m_legendPosLabel = nullptr;
    QLabel *m_legendStyleLabel = nullptr;

    Settings m_settings;
};
#endif // VISUAL_CHART_SETTINGS_DIALOG_H
