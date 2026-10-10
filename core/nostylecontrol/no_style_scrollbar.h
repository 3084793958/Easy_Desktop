#ifndef NO_STYLE_SCROLLBAR_H
#define NO_STYLE_SCROLLBAR_H

#include <QScrollBar>

class No_Style_ScrollBar : public QScrollBar
{
    Q_OBJECT

public:
    explicit No_Style_ScrollBar(Qt::Orientation orientation, QWidget *parent = nullptr);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
};

#endif // NO_STYLE_SCROLLBAR_H
