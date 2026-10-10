#include "no_style_scrollbar.h"
#include <QContextMenuEvent>
#include <QMenu>
#include <QAction>

No_Style_ScrollBar::No_Style_ScrollBar(Qt::Orientation orientation, QWidget *parent)
    : QScrollBar(orientation, parent)
{
    if (orientation == Qt::Vertical)
    {
        setStyleSheet(
            "QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px 0px 0px 0px;}"
            "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
            "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}"
        );
    }
    else
    {
        setStyleSheet(
            "QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px 0px 0px 0px;}"
            "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
            "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
            "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
            "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}"
        );
    }
}
void No_Style_ScrollBar::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu *menu = new QMenu(nullptr);

    QAction *scrollHere = menu->addAction(tr("滚动到这里"));
    QAction *top = menu->addAction(tr("顶部"));
    QAction *bottom = menu->addAction(tr("底部"));
    menu->addSeparator();
    QAction *pageUp = menu->addAction(tr("向上翻页"));
    QAction *pageDown = menu->addAction(tr("向下翻页"));
    QAction *scrollUp = menu->addAction(tr("向上滚动"));
    QAction *scrollDown = menu->addAction(tr("向下滚动"));

    scrollHere->setEnabled(maximum() > minimum());
    top->setEnabled(value() > minimum());
    bottom->setEnabled(value() < maximum());
    pageUp->setEnabled(value() > minimum());
    pageDown->setEnabled(value() < maximum());
    scrollUp->setEnabled(value() > minimum());
    scrollDown->setEnabled(value() < maximum());

    connect(scrollHere, &QAction::triggered, this, [this, event]() {
        int newValue = 0;
        if (orientation() == Qt::Vertical)
        {
            int length = height();
            if (length > 0)
            {
                int pos = event->pos().y();
                newValue = minimum() + (pos * (maximum() - minimum() + pageStep())) / length - pageStep() / 2;
            }
        }
        else
        {
            int length = width();
            if (length > 0)
            {
                int pos = event->pos().x();
                newValue = minimum() + (pos * (maximum() - minimum() + pageStep())) / length - pageStep() / 2;
            }
        }
        setValue(qBound(minimum(), newValue, maximum()));
    });

    connect(top, &QAction::triggered, this, [this]() { setValue(minimum()); });
    connect(bottom, &QAction::triggered, this, [this]() { setValue(maximum()); });
    connect(pageUp, &QAction::triggered, this, [this]() { setValue(value() - pageStep()); });
    connect(pageDown, &QAction::triggered, this, [this]() { setValue(value() + pageStep()); });
    connect(scrollUp, &QAction::triggered, this, [this]() { setValue(value() - singleStep()); });
    connect(scrollDown, &QAction::triggered, this, [this]() { setValue(value() + singleStep()); });

    menu->exec(event->globalPos());
    delete menu;
}
