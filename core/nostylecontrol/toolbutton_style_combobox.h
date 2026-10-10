#ifndef TOOLBUTTON_STYLE_COMBOBOX_H
#define TOOLBUTTON_STYLE_COMBOBOX_H

#include "no_style_combobox.h"

class ToolButton_Style_ComboBox : public No_Style_ComboBox
{
    Q_OBJECT
public:
    explicit ToolButton_Style_ComboBox(QWidget *parent = nullptr);
    void set_Style(int m_radius = 10,
                   QColor m_color = QColor(255, 255, 255, 150), QColor m_hover_color = QColor(255, 255, 255, 200),
                   QColor m_pressed_color = QColor(255, 255, 255, 150),
                   QColor m_text_color = QColor(0, 0, 0), QColor m_disabled_text_color = QColor(120, 120, 120));
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    int    radius              = 10;
    QColor color               = QColor(255, 255, 255, 150);
    QColor hover_color         = QColor(255, 255, 255, 200);
    QColor pressed_color       = QColor(255, 255, 255, 150);
    QColor text_color          = QColor(0, 0, 0);
    QColor disabled_text_color = QColor(120, 120, 120);
};

#endif // TOOLBUTTON_STYLE_COMBOBOX_H
