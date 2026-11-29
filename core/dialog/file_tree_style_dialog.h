#ifndef FILE_TREE_STYLE_DIALOG_H
#define FILE_TREE_STYLE_DIALOG_H

#include <QDialog>
#include <QColor>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <functional>

class File_Tree_Style_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit File_Tree_Style_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        //视图颜色
        QColor &hover_color,
        QColor &select_color,
        int &radius,
        //文字颜色
        QColor &first_color,
        QColor &second_color,
        QColor &selected_text_color,
        QColor &header_color,
        QColor &header_bg_color,
        //按钮
        int &btn_radius,
        QColor &btn_text_color,
        QColor &btn_disabled_text_color,
        QColor &btn_color,
        QColor &btn_hover_color,
        QColor &btn_pressed_color,
        //搜索框
        QColor &lineEdit_hover_color,
        int &hover_border,
        QColor &lineEdit_text_color,
        //状态栏
        QColor &statusBar_text_color,
        int &statusBar_radius,
        QColor &statusBar_bg_color,

        QColor &alternate_background_color,

        std::function<void(
            QColor, QColor, int,
            QColor, QColor, QColor, QColor, QColor,
            int, QColor, QColor, QColor, QColor, QColor,
            QColor, int, QColor,
            QColor, int, QColor, QColor
        )> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);

    //视图
    QColor m_hover_color = QColor(227, 242, 253, 255);
    QColor m_select_color = QColor(0, 170, 255, 255);
    int m_radius = 10;

    //文字
    QColor m_first_color = QColor(0, 0, 0);
    QColor m_second_color = QColor(60, 60, 60);
    QColor m_selected_text_color = QColor(255, 255, 255);
    QColor m_header_color = QColor(230, 230, 230);
    QColor m_header_bg_color = QColor(60, 60, 60, 200);

    //按钮
    int m_btn_radius = 10;
    QColor m_btn_text_color = QColor(0, 0, 0);
    QColor m_btn_disabled_text_color = QColor(120, 120, 120);
    QColor m_btn_color = QColor(0, 0, 0, 25);
    QColor m_btn_hover_color = QColor(0, 0, 0, 50);
    QColor m_btn_pressed_color = QColor(0, 0, 0, 25);

    //搜索框
    QColor m_lineEdit_hover_color = QColor(0, 170, 255, 255);
    int m_hover_border = 1;
    QColor m_lineEdit_text_color = QColor(40, 40, 40);

    //状态栏
    QColor m_statusBar_text_color = QColor(50, 50, 50, 255);
    int m_statusBar_radius = 7;
    QColor m_statusBar_bg_color = QColor(240, 240, 240, 150);

    QColor m_alternate_background_color = QColor(0, 0, 0, 15);


    QPushButton *m_hoverColorBtn = nullptr;
    QPushButton *m_selectColorBtn = nullptr;
    QSpinBox *m_radiusSpin = nullptr;

    QPushButton *m_firstColorBtn = nullptr;
    QPushButton *m_secondColorBtn = nullptr;
    QPushButton *m_selectedTextColorBtn = nullptr;
    QPushButton *m_headerColorBtn = nullptr;
    QPushButton *m_headerBgColorBtn = nullptr;

    QSpinBox *m_btnRadiusSpin = nullptr;
    QPushButton *m_btnTextColorBtn = nullptr;
    QPushButton *m_btnDisabledTextColorBtn = nullptr;
    QPushButton *m_btnColorBtn = nullptr;
    QPushButton *m_btnHoverColorBtn = nullptr;
    QPushButton *m_btnPressedColorBtn = nullptr;

    QPushButton *m_lineEditHoverColorBtn = nullptr;
    QSpinBox *m_hoverBorderSpin = nullptr;
    QPushButton *m_lineEditTextColorBtn = nullptr;

    QPushButton *m_statusBarTextColorBtn = nullptr;
    QSpinBox *m_statusBarRadiusSpin = nullptr;
    QPushButton *m_statusBarBgColorBtn = nullptr;

    QPushButton *m_ABgColorBtn = nullptr;


    QLabel *m_hoverLabel = nullptr;
    QLabel *m_selectLabel = nullptr;
    QLabel *m_radiusLabel = nullptr;
    QLabel *m_firstLabel = nullptr;
    QLabel *m_secondLabel = nullptr;
    QLabel *m_selectedTextLabel = nullptr;
    QLabel *m_headerLabel = nullptr;
    QLabel *m_headerBgLabel = nullptr;
    QLabel *m_btnRadiusLabel = nullptr;
    QLabel *m_btnTextLabel = nullptr;
    QLabel *m_btnDisabledTextLabel = nullptr;
    QLabel *m_btnColorLabel = nullptr;
    QLabel *m_btnHoverLabel = nullptr;
    QLabel *m_btnPressedLabel = nullptr;
    QLabel *m_lineEditHoverLabel = nullptr;
    QLabel *m_hoverBorderLabel = nullptr;
    QLabel *m_lineEditTextLabel = nullptr;
    QLabel *m_statusBarTextLabel = nullptr;
    QLabel *m_statusBarRadiusLabel = nullptr;
    QLabel *m_statusBarBgLabel = nullptr;
    QLabel *m_ABgLabel = nullptr;
};

#endif // FILE_TREE_STYLE_DIALOG_H
