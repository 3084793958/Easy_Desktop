#include "no_style_lineedit.h"

#include <QMenu>
#include <QContextMenuEvent>

#include "core/tools/style/styleupdate_sender.h"
#include <QApplication>

No_Style_LineEdit::No_Style_LineEdit(QWidget *parent)
    : QLineEdit(parent)
{
    connect(StyleUpdate_Sender::instance(), &StyleUpdate_Sender::StyleUpdate_sig, this, [=]
    {
        QColor highlight = qApp->palette().highlight().color();
        QPalette pal = palette();
        pal.setColor(QPalette::Highlight, highlight);
        setPalette(pal);
    });
}
void No_Style_LineEdit::contextMenuEvent(QContextMenuEvent *event)//偷菜单
{
    QMenu *defaultMenu = createStandardContextMenu();

    QMenu *menu = new QMenu(nullptr);
    menu->addActions(defaultMenu->actions());

    defaultMenu->deleteLater();

    menu->exec(event->globalPos());

    delete menu;
}
