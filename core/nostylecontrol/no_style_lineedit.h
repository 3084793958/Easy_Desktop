#ifndef NO_STYLE_LINEEDIT_H
#define NO_STYLE_LINEEDIT_H
#include <QLineEdit>

class No_Style_LineEdit : public QLineEdit
{
    Q_OBJECT
public:
    explicit No_Style_LineEdit(QWidget *parent = nullptr);
    void contextMenuEvent(QContextMenuEvent *event);
};

#endif // NO_STYLE_LINEEDIT_H
