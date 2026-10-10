#include "globalmenu_manager.h"
#include "core/dialog/dock_bar_appearance_dialog.h"
#include "core/libraryload/x11_loader.h"

#include <QTimer>

// 用于显示 Raw_GlobalMenu_Manager 拉取到的 dbusmenu
// 不使用QMenuBar:一个容器 QWidget + 一排 QPushButton
// 点击按钮弹出对应的 QMenu(按需拉取子菜单),叶子被点击后向 dbusmenu 发送事件

GlobalMenu_Manager::GlobalMenu_Manager(QWidget *attach_widget, QWidget *parent_widget, QObject *parent)
    : QObject(parent)
    , m_attachWidget(attach_widget)
    , m_parentWidget(parent_widget)
{
    m_containerWidget = new QWidget(parent_widget);
    m_containerWidget->setObjectName("GlobalMenuBarContainer");
    m_containerWidget->setAttribute(Qt::WA_StyledBackground, true);
    m_containerWidget->setAutoFillBackground(false);

    m_layout = new QBoxLayout(QBoxLayout::LeftToRight, m_containerWidget);
    m_layout->setContentsMargins(4, 1, 4, 1);
    m_layout->setSpacing(2);

    connect(Raw_GlobalMenu_Manager::instance(), &Raw_GlobalMenu_Manager::MenuChanged,
            this, &GlobalMenu_Manager::onMenuChanged);
    connect(Raw_GlobalMenu_Manager::instance(), &Raw_GlobalMenu_Manager::SubmenuChanged,
            this, &GlobalMenu_Manager::onSubmenuChanged);

    // 目标窗口被外部关闭(比如通过目标应用自己的菜单退出)时,
    // 自动清空并隐藏菜单栏
    m_aliveTimer = new QTimer(this);
    m_aliveTimer->setInterval(1000);
    connect(m_aliveTimer, &QTimer::timeout, this, [this]()
    {
        if (m_targetWindow == 0 || !isVisible())
        {
            return;
        }
        if (!X11_Loader::instance()->isWindowValid(m_targetWindow))
        {
            m_targetWindow = 0;
            clearAll();
            setVisible(false);
        }
    });
    m_aliveTimer->start();

    updateStyle();
    applyEdgeLayout();
    m_containerWidget->hide();
}
GlobalMenu_Manager::~GlobalMenu_Manager()
{
    if (m_aliveTimer != nullptr)
    {
        m_aliveTimer->stop();
    }
    clearAll();
    if (m_containerWidget != nullptr)
    {
        m_containerWidget->hide();
        delete m_containerWidget;
        m_containerWidget = nullptr;
    }
    m_attachWidget = nullptr;
    m_parentWidget = nullptr;
}
QWidget *GlobalMenu_Manager::container() const
{
    return m_containerWidget;
}
void GlobalMenu_Manager::setVisible(bool visible)
{
    if (m_containerWidget == nullptr)
    {
        return;
    }
    if (visible)
    {
        updatePosition();
    }
    m_containerWidget->setVisible(visible);
}
bool GlobalMenu_Manager::isVisible() const
{
    return m_containerWidget != nullptr && m_containerWidget->isVisible();
}
void GlobalMenu_Manager::setTargetWindow(Window target)
{
    if (m_targetWindow == target)
    {
        return;
    }
    m_targetWindow = target;
    clearAll();
    if (m_targetWindow == 0)
    {
        setVisible(false);
        return;
    }
    setVisible(true);
    updatePosition();

    const Window w = m_targetWindow;
    QTimer::singleShot(50, this, [this, w]()
    {
        if (m_targetWindow != w)
        {
            return;
        }
        Raw_GlobalMenu_Manager::instance()->requestSubmenu(w, 0);
    });
}
Window GlobalMenu_Manager::targetWindow() const
{
    return m_targetWindow;
}
void GlobalMenu_Manager::setDockEdge(ToolbarEdge edge)
{
    if (m_edge == edge)
    {
        return;
    }
    m_edge = edge;
    applyEdgeLayout();
    updatePosition();
}
GlobalMenu_Manager::ToolbarEdge GlobalMenu_Manager::dockEdge() const
{
    return m_edge;
}
int GlobalMenu_Manager::menuBarThickness() const
{
    if (m_edge == ToolbarEdge::Top || m_edge == ToolbarEdge::Bottom)
    {
        return 26;
    }
    return 70;
}
QRect GlobalMenu_Manager::menuBarGeometry() const
{
    if (m_attachWidget == nullptr || m_parentWidget == nullptr)
    {
        return QRect();
    }
    const QPoint tl = m_attachWidget->mapTo(m_parentWidget, QPoint(0, 0));
    const int cw = m_attachWidget->width();
    const int ch = m_attachWidget->height();
    const int t  = menuBarThickness();
    switch (m_edge)
    {
    case ToolbarEdge::Top:    return QRect(tl.x(),      tl.y() - t, cw, t);
    case ToolbarEdge::Bottom: return QRect(tl.x(),      tl.y() + ch, cw, t);
    case ToolbarEdge::Left:   return QRect(tl.x() - t,  tl.y(),      t,  ch);
    case ToolbarEdge::Right:  return QRect(tl.x() + cw, tl.y(),      t,  ch);
    }
    return QRect();
}
void GlobalMenu_Manager::updatePosition()
{
    if (m_containerWidget == nullptr || m_attachWidget == nullptr || m_parentWidget == nullptr)
    {
        return;
    }
    if (!m_containerWidget->isVisible())
    {
        return;
    }
    m_containerWidget->setGeometry(menuBarGeometry());
    m_containerWidget->raise();
}
void GlobalMenu_Manager::applyEdgeLayout()
{
    if (m_containerWidget == nullptr || m_layout == nullptr)
    {
        return;
    }
    const bool vertical = (m_edge == ToolbarEdge::Left || m_edge == ToolbarEdge::Right);
    if (!vertical)
    {
        m_layout->setDirection(QBoxLayout::LeftToRight);
        for (int i = 0; i < m_buttons.size(); ++i)
        {
            QPushButton *btn = m_buttons.at(i);
            if (btn != nullptr)
            {
                btn->setMinimumSize(0, 0);
                btn->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
                btn->updateGeometry();
            }
        }
    }
    else
    {
        m_layout->setDirection(QBoxLayout::TopToBottom);
        for (int i = 0; i < m_buttons.size(); ++i)
        {
            QPushButton *btn = m_buttons.at(i);
            if (btn != nullptr)
            {
                btn->setMinimumWidth(0);
                btn->setMaximumWidth(QWIDGETSIZE_MAX);
                btn->setMinimumHeight(24);
                btn->setMaximumHeight(QWIDGETSIZE_MAX);
                btn->updateGeometry();
            }
        }
    }
    if (m_containerWidget->layout() != nullptr)
    {
        m_containerWidget->layout()->invalidate();
    }
    m_containerWidget->updateGeometry();
    updatePosition();
}
void GlobalMenu_Manager::updateStyle()
{
    if (m_containerWidget == nullptr)
    {
        return;
    }

    int pt = menu_font.pointSize();
    QString fontSize = (pt > 0) ? (QString::number(pt) + "pt")
                                : (QString::number(menu_font.pixelSize()) + "px");

    // 容器负责背景。按钮只负责文字颜色,背景一律透明。
    // QMenu 自身不设 styleSheet,由 QApplication 的 style 负责。
    QString sheet = QString(
        "QWidget#GlobalMenuBarContainer{"
        "  background:%1;"
        "  border-radius:%2px;"
        "}"
        "QPushButton{"
        "  background:transparent;"
        "  color:%3;"
        "  border:none;"
        "  padding:3px 8px;"
        "  font-family:\"%4\";"
        "  font-size:%5;"
        "}"
        "QPushButton:hover{"
        "  color:%6;"
        "}"
        "QPushButton:pressed{"
        "  color:%6;"
        "}"
        "QPushButton:disabled{"
        "  color:%7;"
        "}"
    ).arg(
        menu_bg_color.name(QColor::HexArgb),
        QString::number(menu_radius),
        menu_text_color.name(QColor::HexArgb),
        menu_font.family(),
        fontSize,
        menu_hover_text_color.name(QColor::HexArgb),
        menu_disabled_text_color.name(QColor::HexArgb)
    );
    m_containerWidget->setStyleSheet(sheet);
}
void GlobalMenu_Manager::onMenuChanged(Window window, const QString &json)
{
    if (window != m_targetWindow || m_targetWindow == 0)
    {
        return;
    }
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
    if (!doc.isObject())
    {
        return;
    }
    rebuildButtons(doc.object());
    updatePosition();
}
void GlobalMenu_Manager::onSubmenuChanged(Window window, int parentId, const QString &json)
{
    if (window != m_targetWindow || m_targetWindow == 0)
    {
        return;
    }
    QMenu *menu = m_pendingSubMenus.value(parentId, nullptr);
    if (menu == nullptr)
    {
        return;
    }
    m_pendingSubMenus.remove(parentId);

    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
    if (!doc.isObject())
    {
        return;
    }

    menu->clear();
    QJsonArray children = doc.object().value("children").toArray();
    for (int i = 0; i < children.size(); ++i)
    {
        buildAction(children.at(i).toObject(), menu, window);
    }
    m_filledMenus.insert(menu);
    menu->adjustSize();
}
void GlobalMenu_Manager::onButtonClicked()
{
    QPushButton *btn = qobject_cast<QPushButton *>(sender());
    if (btn == nullptr || m_targetWindow == 0)
    {
        return;
    }
    QMenu *menu = m_buttonToMenu.value(btn, nullptr);
    if (menu == nullptr)
    {
        return;
    }

    const int itemId = m_menuToItemId.value(menu, -1);
    if (itemId >= 0 && !m_filledMenus.contains(menu))
    {
        m_pendingSubMenus.insert(itemId, menu);
        Raw_GlobalMenu_Manager::instance()->aboutToShow(m_targetWindow, itemId);
        Raw_GlobalMenu_Manager::instance()->requestSubmenu(m_targetWindow, itemId);
    }

    QPoint pos;
    if (m_edge == ToolbarEdge::Bottom)
    {
        pos = btn->mapToGlobal(QPoint(0, -menu->sizeHint().height()));
    }
    else if (m_edge == ToolbarEdge::Left)
    {
        pos = btn->mapToGlobal(QPoint(btn->width(), 0));
    }
    else if (m_edge == ToolbarEdge::Right)
    {
        pos = btn->mapToGlobal(QPoint(-menu->sizeHint().width(), 0));
    }
    else
    {
        pos = btn->mapToGlobal(QPoint(0, btn->height()));
    }
    menu->popup(pos);
}
void GlobalMenu_Manager::onSubMenuAboutToShow()
{
    QMenu *menu = qobject_cast<QMenu *>(sender());
    if (menu == nullptr || m_targetWindow == 0)
    {
        return;
    }

    const int itemId = m_menuToItemId.value(menu, -1);
    if (itemId < 0)
    {
        return;
    }

    m_pendingSubMenus.insert(itemId, menu);
    Raw_GlobalMenu_Manager::instance()->aboutToShow(m_targetWindow, itemId);
    Raw_GlobalMenu_Manager::instance()->requestSubmenu(m_targetWindow, itemId);
}
void GlobalMenu_Manager::onActionTriggered()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (action == nullptr || m_targetWindow == 0)
    {
        return;
    }
    const int itemId = action->data().toInt();
    Raw_GlobalMenu_Manager::instance()->sendEvent(m_targetWindow, itemId, QStringLiteral("clicked"));
}
void GlobalMenu_Manager::rebuildButtons(const QJsonObject &root)
{
    clearAll();

    QJsonArray children = root.value("children").toArray();
    for (int i = 0; i < children.size(); ++i)
    {
        QJsonObject item = children.at(i).toObject();
        QJsonObject props = item.value("properties").toObject();

        if (props.contains("visible") && !props.value("visible").toBool())
        {
            continue;
        }
        if (props.value("type").toString() == QStringLiteral("separator"))
        {
            continue;
        }

        QString label = convertMnemonic(props.value("label").toString());
        if (label.isEmpty())
        {
            continue;
        }

        const int itemId = item.value("id").toInt();
        const bool enabled = props.contains("enabled") ? props.value("enabled").toBool() : true;

        QPushButton *btn = new QPushButton(label, m_containerWidget);
        btn->setEnabled(enabled);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setFlat(true);
        btn->setFont(menu_font);
        m_layout->addWidget(btn);

        // QMenu parent = nullptr,不设 font,不设 stylesheet,不设 size,
        // 完全交给 QApplication style 控制
        QMenu *menu = new QMenu(nullptr);
        m_ownedMenus.append(menu);
        m_menuToItemId.insert(menu, itemId);

        // JSON 里已经内嵌 children(GMenu 一次性拉全树)时直接递归填充;
        // 否则连 aboutToShow,菜单弹出时再按需拉取(dbusmenu 场景)。
        QJsonArray subChildren = item.value("children").toArray();
        if (!subChildren.isEmpty())
        {
            for (int j = 0; j < subChildren.size(); ++j)
            {
                buildAction(subChildren.at(j).toObject(), menu, m_targetWindow);
            }
            m_filledMenus.insert(menu);
        }
        else
        {
            connect(menu, &QMenu::aboutToShow, this, &GlobalMenu_Manager::onSubMenuAboutToShow);
        }

        m_buttons.append(btn);
        m_buttonToMenu.insert(btn, menu);

        connect(btn, &QPushButton::clicked, this, &GlobalMenu_Manager::onButtonClicked);
    }
    applyEdgeLayout();
}
bool GlobalMenu_Manager::buildAction(const QJsonObject &item, QMenu *parentMenu, Window window)
{
    (void) window;
    if (parentMenu == nullptr)
    {
        return false;
    }

    QJsonObject props = item.value("properties").toObject();
    if (props.contains("visible") && !props.value("visible").toBool())
    {
        return false;
    }

    if (props.value("type").toString() == QStringLiteral("separator"))
    {
        parentMenu->addSeparator();
        return true;
    }

    QString label = convertMnemonic(props.value("label").toString());
    if (label.isEmpty())
    {
        return false;
    }

    const int itemId = item.value("id").toInt();
    const bool enabled = props.contains("enabled") ? props.value("enabled").toBool() : true;

    QAction *action = new QAction(label, parentMenu);
    action->setEnabled(enabled);
    action->setData(itemId);

    QString iconName = props.value("icon-name").toString();
    if (!iconName.isEmpty())
    {
        QIcon icon = QIcon::fromTheme(iconName);
        if (!icon.isNull())
        {
            action->setIcon(icon);
        }
    }

    QString shortcutStr = props.value("shortcut").toString();
    if (!shortcutStr.isEmpty())
    {
        action->setShortcut(QKeySequence(shortcutStr));
    }

    QString toggleType = props.value("toggle-type").toString();
    if (toggleType == QStringLiteral("checkmark") || toggleType == QStringLiteral("radio"))
    {
        action->setCheckable(true);
        action->setChecked(props.value("toggle-state").toInt() == 1);
    }

    QString childrenDisplay = props.value("children-display").toString();
    if (childrenDisplay == QStringLiteral("submenu"))
    {
        QMenu *subMenu = new QMenu(nullptr);
        action->setMenu(subMenu);
        m_ownedMenus.append(subMenu);
        m_menuToItemId.insert(subMenu, itemId);

        QJsonArray children = item.value("children").toArray();
        if (!children.isEmpty())
        {
            for (int i = 0; i < children.size(); ++i)
            {
                buildAction(children.at(i).toObject(), subMenu, window);
            }
            m_filledMenus.insert(subMenu);
        }
        else
        {
            connect(subMenu, &QMenu::aboutToShow, this, &GlobalMenu_Manager::onSubMenuAboutToShow);
        }
    }
    else
    {
        connect(action, &QAction::triggered, this, &GlobalMenu_Manager::onActionTriggered);
    }

    parentMenu->addAction(action);
    return true;
}
QString GlobalMenu_Manager::convertMnemonic(const QString &label) const
{
    QString result = label;
    static QRegularExpression re("\\(_([A-Za-z0-9])\\)");
    result.replace(re, QStringLiteral("(&\\1)"));
    return result;
}
void GlobalMenu_Manager::clearAll()
{
    // 先删 QMenu(parent 均为 nullptr,互相独立,顺序无关)
    for (int i = 0; i < m_ownedMenus.size(); ++i)
    {
        QMenu *menu = m_ownedMenus.at(i);
        if (menu != nullptr)
        {
            menu->clear();
            delete menu;
        }
    }
    m_ownedMenus.clear();
    m_menuToItemId.clear();
    m_filledMenus.clear();
    m_pendingSubMenus.clear();

    // 再删按钮
    for (int i = 0; i < m_buttons.size(); ++i)
    {
        QPushButton *btn = m_buttons.at(i);
        if (btn != nullptr)
        {
            m_layout->removeWidget(btn);
            delete btn;
        }
    }
    m_buttons.clear();
    m_buttonToMenu.clear();
}
void GlobalMenu_Manager::H_save(QSettings *settings, const QString &token) const
{
    if (menu_bg_color.rgba() != QColor(255, 255, 255, 50).rgba()) settings->setValue(token + "menu_bg_color", menu_bg_color.rgba());
    if (menu_text_color.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue(token + "menu_text_color", menu_text_color.rgba());
    if (menu_hover_text_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue(token + "menu_hover_text_color", menu_hover_text_color.rgba());
    if (menu_disabled_text_color.rgba() != QColor(128, 128, 128, 255).rgba()) settings->setValue(token + "menu_disabled_text_color", menu_disabled_text_color.rgba());
    if (menu_radius != 10) settings->setValue(token + "menu_radius", menu_radius);
    settings->setValue(token + "menu_font",                menu_font);
    settings->setValue(token + "menu_edge",                static_cast<int>(m_edge));
    if (isVisible() != true) settings->setValue(token + "menu_visible", isVisible());
}
void GlobalMenu_Manager::H_load(QSettings *settings, const QString &token)
{
    menu_bg_color            = QColor::fromRgba(settings->value(token + "menu_bg_color",            QColor(255, 255, 255, 50).rgba()).toUInt());
    menu_text_color          = QColor::fromRgba(settings->value(token + "menu_text_color",          QColor(0, 0, 0, 255).rgba()).toUInt());
    menu_hover_text_color    = QColor::fromRgba(settings->value(token + "menu_hover_text_color",    QColor(0, 170, 255, 255).rgba()).toUInt());
    menu_disabled_text_color = QColor::fromRgba(settings->value(token + "menu_disabled_text_color", QColor(128, 128, 128, 255).rgba()).toUInt());
    menu_radius              = settings->value(token + "menu_radius", 10).toInt();
    menu_font                = settings->value(token + "menu_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();

    const int edgeInt = settings->value(token + "menu_edge", static_cast<int>(m_edge)).toInt();
    if (edgeInt >= static_cast<int>(ToolbarEdge::Top) && edgeInt <= static_cast<int>(ToolbarEdge::Right))
    {
        m_edge = static_cast<ToolbarEdge>(edgeInt);
        applyEdgeLayout();
    }
    updateStyle();
    setVisible(settings->value(token + "menu_visible", true).toBool());
    updatePosition();
}
void GlobalMenu_Manager::showAppearanceDialog(QWidget *parent)
{
    int edgeInt = static_cast<int>(m_edge);
    Dock_Bar_Appearance_Dialog::showDialog(parent,
        menu_bg_color,
        menu_text_color,
        menu_hover_text_color,
        menu_disabled_text_color,
        menu_radius,
        menu_font,
        edgeInt,
        [this](QColor bg, QColor text, QColor hoverText, QColor disabledText, int radius, QFont font, int edge)
        {
            menu_bg_color            = bg;
            menu_text_color          = text;
            menu_hover_text_color    = hoverText;
            menu_disabled_text_color = disabledText;
            menu_radius              = radius;
            menu_font                = font;
            if (edge >= static_cast<int>(ToolbarEdge::Top) && edge <= static_cast<int>(ToolbarEdge::Right))
            {
                m_edge = static_cast<ToolbarEdge>(edge);
                applyEdgeLayout();
            }
            updateStyle();
            updatePosition();
        },
        nullptr);
}
