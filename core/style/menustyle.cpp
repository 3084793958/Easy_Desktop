#include "menustyle.h"
#include <QStyleOptionMenuItem>
#include <QPainter>
#include <QMenu>
#include <QApplication>

#include <QGraphicsScene>
#include <QGraphicsBlurEffect>
#include <QGraphicsPixmapItem>

#include "core/libraryload/kf5_loader.h"

#include <QCursor>
#include <QDesktopWidget>
#include <QTimer>

#include "core/tools/my_x11_libs.h"

std::atomic<MenuStyle *> MenuStyle::m_instance{nullptr};
std::mutex MenuStyle::m_mutex;

MenuStyle *MenuStyle::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new MenuStyle();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void MenuStyle::cleanup()
{
    MenuStyle *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        tmp->disconnect();
        delete tmp;
    }
}
MenuStyle::MenuStyle(QStyle *base)
    : QProxyStyle(base)
{}
void MenuStyle::setMenuStyle(
    const QColor &theme_color,
    const QColor &theme_background_color,
    const QColor &theme_text_color,
    const QColor &select_text_color,
    const QColor &disabled_text_color,
    const QString &checked_icon_path,
    const QString &checked_and_selected_icon_path,
    int radius,
    int icon_size,
    const QColor &separator_color,
    int min_width,
    int on_blurring_type,
    const QFont &text_font,
    QColor menu_outline_color,
    int menu_outline_width,
    int blur_radius)
{
    this->theme_color = theme_color;
    this->theme_background_color = theme_background_color;
    this->theme_text_color = theme_text_color;
    this->select_text_color = select_text_color;
    this->disabled_text_color = disabled_text_color;
    this->checked_icon_path = checked_icon_path;
    this->checked_and_selected_icon_path = checked_and_selected_icon_path;
    this->radius = radius;
    this->icon_size = icon_size;
    this->separator_color = separator_color;
    this->min_width = min_width;
    this->on_blurring_type = on_blurring_type;
    this->text_font = text_font;
    this->menu_outline_color = menu_outline_color;
    this->menu_outline_width = menu_outline_width;
    this->blur_radius = blur_radius;
    m_useCustomStyle = true;
}


bool MenuStyle::tryEnableSystemBlur(QMenu *menu) const
{
    if (!menu)
    {
        return false;
    }

    auto loader = KF5_Loader::instance();
    if (!loader->isBlurAvailable())
    {
        return false;
    }

    QPainterPath PP;
    PP.addRoundedRect(menu->rect(), radius, radius);

    loader->enableBlurBehind(menu->winId(), true, PP.toFillPolygon().toPolygon());
    return true;
}
void MenuStyle::disableSystemBlur(QMenu *menu) const
{
    if (!menu)
    {
        return;
    }

    auto loader = KF5_Loader::instance();
    if (!loader->isBlurAvailable())
    {
        return;
    }

    QPainterPath PP;
    PP.addRoundedRect(menu->rect(), radius, radius);

    loader->enableBlurBehind(menu->winId(), false, PP.toFillPolygon().toPolygon());
}
void MenuStyle::captureBlurBackground(QMenu *menu) const
{
    if (!menu)
    {
        return;
    }

    QRect geo = menu->geometry();


    QPixmap raw = My_X11_Libs::grabWindow(0, geo.x(), geo.y(), geo.width(), geo.height());//这时候菜单还没出生
    if (raw.isNull()) return;


    QGraphicsScene scene;
    QGraphicsPixmapItem *item = new QGraphicsPixmapItem(raw);
    QGraphicsBlurEffect *blur = new QGraphicsBlurEffect;
    blur->setBlurRadius(blur_radius);
    item->setGraphicsEffect(blur);
    scene.addItem(item);

    QPixmap blurred(raw.size());
    blurred.fill(Qt::transparent);
    QPainter p(&blurred);
    scene.render(&p);
    p.end();

    m_blurCache[menu] = blurred;

    m_selfDrawEnabled = true;
}
void MenuStyle::applyBlurForMenu(QMenu *menu) const
{
    if (!menu || !m_useCustomStyle) return;

    m_blurCache.remove(menu);

    m_selfDrawEnabled = false;
    sucessful_use_systemBlur_in_type_2 = true;


    switch (on_blurring_type)
    {
    case 0://交给默认合成器处理
    {
        break;
    }
    case 1://禁用模糊
    {
        disableSystemBlur(menu);
        break;
    }
    case 2://优先KF5,失败自绘
    {
        disableSystemBlur(menu);
        sucessful_use_systemBlur_in_type_2 = tryEnableSystemBlur(menu);
        if (!sucessful_use_systemBlur_in_type_2)
        {
            captureBlurBackground(menu);
        }
        break;
    }
    case 3://强制自绘
    {
        disableSystemBlur(menu);
        captureBlurBackground(menu);
        break;
    }
    case 4://强制KF5
    {
        disableSystemBlur(menu);
        tryEnableSystemBlur(menu);
        break;
    }
    default:
    {
        break;
    }
    }
}

void MenuStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    if (element == PE_PanelMenu)
    {
        QMenu *menu = const_cast<QMenu *>(qobject_cast<const QMenu*>(widget));
        if (!menu)
        {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            return;
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        QRect rect = option->rect;

        painter->setCompositionMode(QPainter::CompositionMode_Source);
        painter->fillRect(rect, Qt::transparent);
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);


        if (m_selfDrawEnabled && m_blurCache.contains(menu) && !m_blurCache[menu].isNull())
        {
            //绘制缓存
            QPainterPath clipPath;
            clipPath.addRoundedRect(rect, radius, radius);
            painter->setClipPath(clipPath);
            painter->drawPixmap(rect, m_blurCache[menu]);
            painter->setClipping(false);
        }

        //绘制纯色圆角背景
        QColor bgColor = m_useCustomStyle ? theme_background_color : option->palette.window().color();
        painter->setBrush(bgColor);
        if (menu_outline_width >= 0)
        {
            painter->setPen(QPen(menu_outline_color, menu_outline_width));
        }
        else
        {
            painter->setPen(Qt::NoPen);
        }

        painter->drawRoundedRect(rect, radius, radius);

        painter->restore();
        return;
    }

    if (element == PE_FrameMenu)
    {
        painter->save();
        painter->setCompositionMode(QPainter::CompositionMode_Source);
        painter->fillRect(option->rect, Qt::transparent);
        painter->restore();
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}
void MenuStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    if (QMenu *menu = qobject_cast<QMenu *>(widget))
    {
        menu->setAutoFillBackground(false);
        menu->setAttribute(Qt::WA_TranslucentBackground);
        menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint);

        menu->installEventFilter(this);

        QObject::connect(menu, &QObject::destroyed, this, [this, menu]()
        {
            m_blurCache.remove(menu);
        });
    }
}

bool MenuStyle::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::Show)
    {
        if (QMenu *menu = qobject_cast<QMenu*>(obj))
        {
            QTimer::singleShot(0, [this, menu]()
            {
                applyBlurForMenu(menu);
            });
        }
    }
    return QProxyStyle::eventFilter(obj, event);
}

void MenuStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    if (element == CE_MenuEmptyArea)
    {
        QCommonStyle::drawControl(element, option, painter, widget);//这个是deepin原始菜单的白色头顶,用QProxyStyle就会显示,我们不给他画,直接越过
        return;
    }
    if (element != CE_MenuItem)
    {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }

    const QStyleOptionMenuItem *menuOpt = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (!menuOpt)
    {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }


    if (menuOpt->menuItemType == QStyleOptionMenuItem::Separator)
    {
        painter->save();
        QRect rect = option->rect;
        QColor sepColor = m_useCustomStyle ? separator_color : QColor(150, 150, 150, 125);
        painter->setPen(Qt::NoPen);
        painter->setBrush(sepColor);
        int y = rect.top() + rect.height() / 2 - 1;
        painter->drawRect(rect.left() + 4, y, rect.width() - 8, 2);
        painter->restore();
        return;
    }


    painter->save();
    QRect rect = option->rect;
    bool enabled = menuOpt->state & State_Enabled;
    bool selected = menuOpt->state & State_Selected;
    bool hasCheck = menuOpt->checked;
    bool hasIcon = !menuOpt->icon.isNull();
    int iconSize = m_useCustomStyle ? icon_size : pixelMetric(PM_SmallIconSize, option, widget);
    int margin = 4;

    if (selected && enabled)
    {
        QColor selBg = m_useCustomStyle ? theme_color : option->palette.highlight().color();
        painter->fillRect(rect, selBg);
    }

    int leftWidth = iconSize;
    if (hasCheck && hasIcon)
    {
        leftWidth = 2 * iconSize;
    }

    int x = rect.left() + 3;
    int y = rect.top() + (rect.height() - iconSize) / 2;
    if (hasCheck)
    {
        QRect checkRect(x, y, iconSize, iconSize);
        QIcon checkIcon;
        if (m_useCustomStyle)
        {
            QString iconPath = (selected && !checked_and_selected_icon_path.isEmpty()) ? checked_and_selected_icon_path : checked_icon_path;
            if (!iconPath.isEmpty())
            {
                checkIcon = QIcon(iconPath);
            }
        }
        if (!checkIcon.isNull())
        {
            QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
            checkIcon.paint(painter, checkRect, Qt::AlignCenter, mode);
        }
        else
        {
            QStyleOptionMenuItem checkOpt = *menuOpt;
            checkOpt.rect = checkRect;
            QProxyStyle::drawPrimitive(PE_IndicatorMenuCheckMark, &checkOpt, painter, widget);
        }
        x += iconSize;
    }

    if (hasIcon)
    {
        QRect iconRect(x, y, iconSize, iconSize);
        QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
        menuOpt->icon.paint(painter, iconRect, Qt::AlignCenter, mode);
        x += iconSize;
    }


    int textX = rect.left() + leftWidth + margin;
    QRect textRect(textX, rect.top(), rect.right() - textX - margin, rect.height());

    QString text = menuOpt->text;
    QString textStr, shortcutStr;
    int tabPos = text.indexOf("(&");
    if (tabPos != -1)
    {
        textStr = text.left(tabPos);
        shortcutStr = text.mid(tabPos + 1);
        shortcutStr = shortcutStr.replace(0, 1, "");
        textStr += "(" + shortcutStr;
    }
    else
    {
        textStr = text;
    }

    QColor textColor;
    if (!enabled)
    {
        textColor = m_useCustomStyle ? disabled_text_color : option->palette.text().color().lighter(150);
    }
    else if (selected)
    {
        textColor = m_useCustomStyle ? select_text_color : option->palette.highlightedText().color();
    }
    else
    {
        textColor = m_useCustomStyle ? theme_text_color : option->palette.text().color();
    }

    if (m_useCustomStyle)
    {
        painter->setFont(text_font);
    }

    painter->setPen(textColor);
    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, textStr);

    if (menuOpt->menuItemType == QStyleOptionMenuItem::SubMenu)
    {
        int arrowSize = qRound(rect.height() * 0.45);
        if (arrowSize < 8) arrowSize = 8;//限制极小值

        QRect arrowRect(rect.right() - arrowSize - margin, rect.top() + (rect.height() - arrowSize) / 2, arrowSize, arrowSize);

        QStyleOptionMenuItem arrowOpt = *menuOpt;
        arrowOpt.rect = arrowRect;
        QProxyStyle::drawPrimitive(PE_IndicatorArrowRight, &arrowOpt, painter, widget);
    }

    painter->restore();
}
QSize MenuStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const
{
    QSize newSize = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_MenuItem && m_useCustomStyle)
    {
        const QStyleOptionMenuItem *menuOpt = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (menuOpt && menuOpt->menuItemType != QStyleOptionMenuItem::Separator)
        {
            if (newSize.width() < min_width)
            {
                newSize.setWidth(min_width + 10);//别管为什么+10,实践出来的
            }
        }
    }
    return newSize;
}
int MenuStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    if (metric == PM_MenuVMargin && m_useCustomStyle)
    {
        return 8;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}
const QFont &MenuStyle::textFont()
{
    return text_font;
}
QString MenuStyle::toolTipStyleSheet() const
{
    QColor bg(255 - theme_text_color.red(),
              255 - theme_text_color.green(),
              255 - theme_text_color.blue(),
              255);
    return QString(
        "QToolTip {"
        "  background-color: %1;"
        "  color: %2;"
        "  border: 1px solid %1;"
        "  padding: 4px 6px;"
        "}"
    ).arg(bg.name(QColor::HexArgb),
          theme_text_color.name(QColor::HexArgb));
}
