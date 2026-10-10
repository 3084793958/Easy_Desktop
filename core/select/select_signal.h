#ifndef SELECT_SIGNAL_H
#define SELECT_SIGNAL_H

#include <QMetaType>
#include <QMouseEvent>
#include <QColor>
#include <QList>

enum class Signal
{
    Unknown = 0,
    MousePress,
    MouseRelease,
    MouseMove,
    Close,
    MoveToPage,
    SetRadius,
    SetBackgroundColor,
    SetShowCloseButton,
    SetCloseButtonPos,
    SetAllowSelectButton,
    SetSelectButtonPos,
    SetPos,
    SetSize,
    Run,
    OpenWay,
    OpenPath,
    ShowInfo,
    OpenInTerminal
};

Q_DECLARE_METATYPE(Signal)
Q_DECLARE_METATYPE(QMouseEvent *)
Q_DECLARE_METATYPE(QList<QColor>)

#endif // SELECT_SIGNAL_H
