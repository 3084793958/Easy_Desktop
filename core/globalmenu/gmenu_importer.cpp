#include "gmenu_importer.h"
#include "core/libraryload/qdbus_loader.h"

#include <QJsonDocument>

GMenu_Importer::GMenu_Importer(QObject *parent)
    : QObject(parent)
{
}
GMenu_Importer::~GMenu_Importer()
{
    for (auto it = m_subs.begin(); it != m_subs.end(); ++it)
    {
        QDbus_Loader::instance()->disconnectSignal(
            it->service, it->path, "org.gtk.Menus", "Changed");
    }
    m_subs.clear();
}
void GMenu_Importer::start(const QString &service, const QString &path, Window windowId)
{
    if (service.isEmpty() || path.isEmpty())
    {
        return;
    }

    if (m_subs.contains(windowId))
    {
        refresh(windowId);
        return;
    }

    Sub sub;
    sub.service = service;
    sub.path    = path;
    m_subs.insert(windowId, sub);

    // 订阅 org.gtk.Menus.Changed 信号。该信号无参数,收到即视为"菜单有变化",
    // 重新调用 Start 拉取完整数据即可。
    QDbus_Loader::instance()->connectSignal(
        service, path, "org.gtk.Menus", "Changed",
        [this, windowId](const QVariantList &)
        {
            refresh(windowId);
        });

    refresh(windowId);
}
void GMenu_Importer::stop(Window windowId)
{
    auto it = m_subs.find(windowId);
    if (it == m_subs.end())
    {
        return;
    }

    QDbus_Loader::instance()->disconnectSignal(
        it->service, it->path, "org.gtk.Menus", "Changed");

    m_subs.erase(it);
}
void GMenu_Importer::refresh(Window windowId)
{
    auto it = m_subs.find(windowId);
    if (it == m_subs.end())
    {
        return;
    }
    Sub &sub = *it;

    // 先查 Actions.List,拿可用的 action 名集合。
    // Geany 的菜单数据里 action 名带 "unity." 前缀(如 "unity.gtk-new"),
    // 但 org.gtk.Actions.Activate 需要不带前缀的原始名(如 "gtk-new")。
    // 用这个集合在 buildMenuItem 里校正 action 名。
    QVariantList listResult = QDbus_Loader::instance()->callMethod(
        sub.service, sub.path, "org.gtk.Actions", "List", QVariantList());
    sub.availableActions.clear();
    if (!listResult.isEmpty())
    {
        QVariantList names = listResult[0].toList();
        for (const QVariant &n : names)
        {
            sub.availableActions.insert(n.toString());
        }
    }

    // 订阅 0..63 的 group。GMenu 的 group 是稀疏编号的,
    // 从 0 开始按需分配;订阅一段连续范围可一次性拉全树。
    // 参数是 au(uint32 数组),必须包成一个 QVariant 塞进 args。
    QVariantList groups;
    for (int g = 0; g < 64; ++g)
    {
        groups.append(QVariant(static_cast<uint>(g)));
    }

    QVariantList args;
    args.append(QVariant(groups));

    QVariantList result = QDbus_Loader::instance()->callMethod(
        sub.service, sub.path, "org.gtk.Menus", "Start", args);

    if (result.isEmpty())
    {
        return;
    }

    QVariantList entries = result[0].toList();

    sub.items.clear();
    sub.idToAction.clear();

    for (const QVariant &entry : entries)
    {
        QVariantList e = entry.toList();
        if (e.size() < 3)
        {
            continue;
        }
        int g = e[0].toInt();
        int i = e[1].toInt();
        QVariantList attrsList = e[2].toList();

        QList<QVariantMap> attrsMaps;
        for (const QVariant &a : attrsList)
        {
            attrsMaps.append(a.toMap());
        }
        sub.items.insert(qMakePair(g, i), attrsMaps);
    }

    QJsonObject root = buildRootJson(sub);
    QJsonDocument doc(root);
    emit menuUpdated(windowId, QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
}
QJsonObject GMenu_Importer::buildRootJson(Sub &sub)
{
    QJsonObject root;
    root["id"] = 0;

    QJsonObject props;
    props["children-display"] = QStringLiteral("submenu");
    root["properties"] = props;

    QSet<QPair<int, int>> visited;
    int nextId = 1;
    QJsonArray children = expandGroup(sub, 0, 0, visited, nextId);
    root["children"] = children;

    return root;
}
QJsonArray GMenu_Importer::expandGroup(Sub &sub, int g, int i,
                                       QSet<QPair<int, int>> &visited, int &nextId)
{
    QJsonArray result;

    QPair<int, int> key = qMakePair(g, i);
    if (visited.contains(key))
    {
        // 防止 section 循环引用
        return result;
    }
    visited.insert(key);

    QList<QVariantMap> attrsList = sub.items.value(key);
    for (const QVariantMap &attrs : attrsList)
    {
        if (attrs.contains(QStringLiteral(":section")))
        {
            // :section (g, i) 表示"把 (g, i) 的内容展开到当前位置"
            QVariantList target = attrs.value(QStringLiteral(":section")).toList();
            if (target.size() >= 2)
            {
                QJsonArray subResult = expandGroup(
                    sub, target[0].toInt(), target[1].toInt(), visited, nextId);
                for (const QJsonValue v : subResult)
                {
                    result.append(v);
                }
            }
            continue;
        }

        QJsonObject item = buildMenuItem(sub, attrs, visited, nextId);
        if (!item.isEmpty())
        {
            result.append(item);
        }
    }
    return result;
}
QJsonObject GMenu_Importer::buildMenuItem(Sub &sub, const QVariantMap &attrs,
                                          QSet<QPair<int, int>> &visited, int &nextId)
{
    (void) visited;
    QJsonObject item;

    QString label = attrs.value(QStringLiteral("label")).toString();
    if (label.isEmpty())
    {
        return item;
    }

    QJsonObject props;
    props["label"] = label;

    QString accel = attrs.value(QStringLiteral("accel")).toString();
    if (!accel.isEmpty())
    {
        props["shortcut"] = convertAccel(accel);
    }

    const int itemId = nextId++;
    item["id"] = itemId;

    if (attrs.contains(QStringLiteral(":submenu")))
    {
        // 有子菜单:递归展开
        props["children-display"] = QStringLiteral("submenu");

        QVariantList target = attrs.value(QStringLiteral(":submenu")).toList();
        if (target.size() >= 2)
        {
            QSet<QPair<int, int>> subVisited;
            QJsonArray children = expandGroup(
                sub, target[0].toInt(), target[1].toInt(), subVisited, nextId);
            item["children"] = children;
        }
        else
        {
            item["children"] = QJsonArray();
        }
    }
    else
    {
        item["children"] = QJsonArray();

        QString actionName = attrs.value(QStringLiteral("action")).toString();
        if (!actionName.isEmpty())
        {
            // 校正 action 名:
            // 优先用菜单数据里给的原名,不行再去掉 "unity." 前缀,
            // 用 Actions.List 里的可用名做验证。
            if (!sub.availableActions.isEmpty()
                && !sub.availableActions.contains(actionName))
            {
                if (actionName.startsWith(QStringLiteral("unity.")))
                {
                    QString stripped = actionName.mid(6);
                    if (sub.availableActions.contains(stripped))
                    {
                        actionName = stripped;
                    }
                }
            }
            sub.idToAction.insert(itemId, actionName);
        }
        else
        {
            // 没有 action 又没有子菜单,视为不可点击的标题
            props["enabled"] = false;
        }
    }

    item["properties"] = props;
    return item;
}
QString GMenu_Importer::convertAccel(const QString &accel)
{
    QString result;
    QString rest = accel;

    if (rest.contains(QStringLiteral("<Primary>")))
    {
        result += QStringLiteral("Ctrl+");
        rest.replace(QStringLiteral("<Primary>"), QString());
    }
    if (rest.contains(QStringLiteral("<Control>")))
    {
        result += QStringLiteral("Ctrl+");
        rest.replace(QStringLiteral("<Control>"), QString());
    }
    if (rest.contains(QStringLiteral("<Shift>")))
    {
        result += QStringLiteral("Shift+");
        rest.replace(QStringLiteral("<Shift>"), QString());
    }
    if (rest.contains(QStringLiteral("<Alt>")))
    {
        result += QStringLiteral("Alt+");
        rest.replace(QStringLiteral("<Alt>"), QString());
    }
    if (rest.contains(QStringLiteral("<Meta>")))
    {
        result += QStringLiteral("Meta+");
        rest.replace(QStringLiteral("<Meta>"), QString());
    }
    if (rest.contains(QStringLiteral("<Super>")))
    {
        result += QStringLiteral("Meta+");
        rest.replace(QStringLiteral("<Super>"), QString());
    }

    if (!rest.isEmpty())
    {
        result += convertKeyName(rest);
    }
    return result;
}
QString GMenu_Importer::convertKeyName(const QString &key)
{
    if (key == QStringLiteral("period"))
    {
        return QStringLiteral(".");
    }
    if (key == QStringLiteral("comma"))
    {
        return QStringLiteral(",");
    }
    if (key == QStringLiteral("plus"))
    {
        return QStringLiteral("+");
    }
    if (key == QStringLiteral("minus"))
    {
        return QStringLiteral("-");
    }
    if (key == QStringLiteral("space"))
    {
        return QStringLiteral("Space");
    }
    if (key == QStringLiteral("Escape"))
    {
        return QStringLiteral("Esc");
    }
    if (key == QStringLiteral("BackSpace"))
    {
        return QStringLiteral("Backspace");
    }
    if (key == QStringLiteral("Return"))
    {
        return QStringLiteral("Return");
    }
    if (key == QStringLiteral("Tab"))
    {
        return QStringLiteral("Tab");
    }
    if (key.length() == 1)
    {
        return key.toUpper();
    }
    if (key.startsWith(QLatin1Char('F')) && key.length() <= 3)
    {
        return key;
    }
    QString r = key;
    if (!r.isEmpty())
    {
        r[0] = r[0].toUpper();
    }
    return r;
}
void GMenu_Importer::activate(Window windowId, int itemId)
{
    auto it = m_subs.find(windowId);
    if (it == m_subs.end())
    {
        return;
    }
    Sub &sub = *it;

    QString actionName = sub.idToAction.value(itemId);
    if (actionName.isEmpty())
    {
        return;
    }

    // 兜底校正:如果 action 名不在 List 里,尝试去掉 "unity." 前缀
    if (!sub.availableActions.isEmpty()
        && !sub.availableActions.contains(actionName)
        && actionName.startsWith(QStringLiteral("unity.")))
    {
        actionName = actionName.mid(6);
    }

    // org.gtk.Actions.Activate(s action_name, av parameter, a{sv} platform_data)
    QVariantList args;
    args << actionName
         << QVariant(QVariantList())    // 空 av
         << QVariant(QVariantMap());    // 空 a{sv}

    QDbus_Loader::instance()->callMethod(
        sub.service, sub.path, "org.gtk.Actions", "Activate", args);
}
