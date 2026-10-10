#include "raw_globalmenu_manager.h"
#include "gmenu_importer.h"
#include "core/libraryload/x11_loader.h"
#include "core/libraryload/qdbus_loader.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QDateTime>

//原理:尝试读取目标窗口的X11属性(也就是下面定义的SERVICE_PROP和PATH_PROP)
//如果属性非空,会创建D-Bus接口,获取根菜单布局

//关于程序菜单是否隐藏,由是否存在注册中心服务(com.canonical.AppMenu.Registrar)决定,这里没有占用,便不会隐藏

// GTK 属性(UTF8_STRING),应用自己暴露的 dbusmenu 或 GMenu
static const char *GTK_SERVICE_PROP = "_GTK_UNIQUE_BUS_NAME";
static const char *GTK_PATH_PROP    = "_GTK_MENUBAR_OBJECT_PATH";
// KDE 属性(STRING),plasma gmenu proxy(依赖 X11 焦点)
static const char *KDE_SERVICE_PROP = "_KDE_NET_WM_APPMENU_SERVICE_NAME";
static const char *KDE_PATH_PROP    = "_KDE_NET_WM_APPMENU_OBJECT_PATH";
static const char *DBUS_SERVICE_PREFIX = "com.canonical.dbusmenu";

// 注册中心:查询窗口对应的真实应用服务名,绕过 plasma proxy
static const char *REGISTRAR_SERVICE = "com.canonical.AppMenu.Registrar";
static const char *REGISTRAR_PATH    = "/com/canonical/AppMenu/Registrar";
static const char *REGISTRAR_IFACE   = "com.canonical.AppMenu.Registrar";

// 本类只做 dbusmenu 的消费者。绝不注册 com.canonical.AppMenu.Registrar,
// 绝不注册任何 D-Bus 服务名,因此不会导致任何应用的菜单栏隐藏。

std::atomic<Raw_GlobalMenu_Manager *> Raw_GlobalMenu_Manager::m_instance{nullptr};
std::mutex Raw_GlobalMenu_Manager::m_mutex;

Raw_GlobalMenu_Manager *Raw_GlobalMenu_Manager::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Raw_GlobalMenu_Manager();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Raw_GlobalMenu_Manager::cleanup()
{
    Raw_GlobalMenu_Manager *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Raw_GlobalMenu_Manager::Raw_GlobalMenu_Manager(QObject *parent)
    : QObject(parent)
{
    m_gmenuImporter = new GMenu_Importer(this);
    connect(m_gmenuImporter, &GMenu_Importer::menuUpdated,
            this, [this](Window w, const QString &json)
    {
        emit MenuChanged(w, json);
    });

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(2000);
    connect(m_pollTimer, &QTimer::timeout, this, &Raw_GlobalMenu_Manager::pollProperties);
}
Raw_GlobalMenu_Manager::~Raw_GlobalMenu_Manager()
{
    for (auto it = m_contexts.begin(); it != m_contexts.end(); ++it)
    {
        QDbus_Loader::instance()->disconnectSignal(
            it->service, it->path, DBUS_SERVICE_PREFIX, "LayoutUpdated");
    }
    m_contexts.clear();
}
void Raw_GlobalMenu_Manager::addGlobalAppMenu(Window target)
{
    if (!target)
    {
        return;
    }
    if (m_contexts.contains(target) || m_useGMenu.value(target, false))
    {
        return;
    }

    m_watchedWindows.insert(target);
    loadMenuForWindow(target);

    if (!m_pollTimer->isActive())
    {
        m_pollTimer->start();
    }
}
void Raw_GlobalMenu_Manager::removeGlobalAppMenu(Window target)
{
    if (!target)
    {
        return;
    }

    m_watchedWindows.remove(target);
    unloadMenuForWindow(target);

    if (m_watchedWindows.isEmpty() && m_pollTimer)
    {
        m_pollTimer->stop();
    }
}
QString Raw_GlobalMenu_Manager::readStringProperty(Window id, const QString &propName) const
{
    // reqType = 0 表示 AnyPropertyType,让 X 服务器返回任意类型的属性值
    QByteArray data;
    unsigned long actualType = 0;
    int actualFormat = 0;
    if (!X11_Loader::instance()->getWindowPropertyRaw(id, propName, 0, data, &actualType, &actualFormat))
    {
        return QString();
    }
    if (actualFormat != 8 || data.isEmpty())
    {
        return QString();
    }
    while (!data.isEmpty() && data.endsWith('\0'))
    {
        data.chop(1);
    }
    return QString::fromUtf8(data.constData(), data.size());
}
QPair<QString, QString> Raw_GlobalMenu_Manager::resolveMenuService(Window id) const
{
    // 1. GTK 属性(放在 registrar 前:避免对 GTK 应用白等 registrar 的超时)
    QString gtkService = readStringProperty(id, QString::fromLatin1(GTK_SERVICE_PROP));
    QString gtkPath    = readStringProperty(id, QString::fromLatin1(GTK_PATH_PROP));
    if (!gtkService.isEmpty() && !gtkPath.isEmpty())
    {
        bool verified = false;
        auto it = m_gtkDbusmenuSupport.find(id);
        if (it != m_gtkDbusmenuSupport.end())
        {
            verified = it.value();
        }
        else
        {
            QVariantList args;
            args << 0 << 1 << QStringList();
            QVariantList result = QDbus_Loader::instance()->callMethod(
                gtkService, gtkPath, DBUS_SERVICE_PREFIX, QStringLiteral("GetLayout"), args);
            verified = (result.size() >= 2);
            m_gtkDbusmenuSupport.insert(id, verified);
        }

        if (verified)
        {
            return qMakePair(gtkService, gtkPath);
        }

        // 探测是否支持 GMenu 协议(Geany 等 GTK3 应用)
        bool useGMenu = false;
        auto gmenuIt = m_useGMenu.find(id);
        if (gmenuIt != m_useGMenu.end())
        {
            useGMenu = gmenuIt.value();
        }
        else
        {
            QVariantList introArgs;
            QVariantList introResult = QDbus_Loader::instance()->callMethod(
                gtkService, gtkPath,
                QStringLiteral("org.freedesktop.DBus.Introspectable"),
                QStringLiteral("Introspect"),
                introArgs);

            if (!introResult.isEmpty())
            {
                QString xml = introResult[0].toString();
                useGMenu = xml.contains(QStringLiteral("org.gtk.Menus"));
            }
            m_useGMenu.insert(id, useGMenu);
        }

        if (useGMenu)
        {
            return qMakePair(QString(), QString());
        }
    }

    // 2. 查注册中心(非 GTK 应用,比如 Shotcut)
    {
        auto cacheIt = m_registrarService.find(id);
        if (cacheIt != m_registrarService.end())
        {
            if (!cacheIt->first.isEmpty() && !cacheIt->second.isEmpty())
            {
                return *cacheIt;
            }
        }
        else
        {
            QVariantList regArgs;
            regArgs << static_cast<uint>(id);
            QVariantList reg = QDbus_Loader::instance()->callMethod(
                QString::fromLatin1(REGISTRAR_SERVICE),
                QString::fromLatin1(REGISTRAR_PATH),
                QString::fromLatin1(REGISTRAR_IFACE),
                QStringLiteral("GetMenuForWindow"),
                regArgs);
            if (reg.size() >= 2)
            {
                QString service = reg[0].toString();
                QString path    = reg[1].toString();
                if (!service.isEmpty() && !path.isEmpty())
                {
                    m_registrarService.insert(id, qMakePair(service, path));
                    return qMakePair(service, path);
                }
            }
            m_registrarService.insert(id, qMakePair(QString(), QString()));
        }
    }

    // 3. 回退 KDE proxy(依赖 X11 焦点,仅作兜底)
    QString kdeService = readStringProperty(id, QString::fromLatin1(KDE_SERVICE_PROP));
    QString kdePath    = readStringProperty(id, QString::fromLatin1(KDE_PATH_PROP));
    return qMakePair(kdeService, kdePath);
}
bool Raw_GlobalMenu_Manager::windowHasMenuProperties(Window id) const
{
    if (m_useGMenu.value(id, false))
    {
        return true;
    }
    QPair<QString, QString> sp = resolveMenuService(id);
    return !sp.first.isEmpty() && !sp.second.isEmpty();
}
bool Raw_GlobalMenu_Manager::isWindowValid(Window id) const
{
    return X11_Loader::instance()->isWindowValid(id);
}
void Raw_GlobalMenu_Manager::loadMenuForWindow(Window id)
{
    if (m_contexts.contains(id))
    {
        return;
    }

    // GMenu 分流:探测阶段已经确认走 GMenu 的窗口,交给 GMenu_Importer
    if (m_useGMenu.value(id, false))
    {
        QString gtkService = readStringProperty(id, QString::fromLatin1(GTK_SERVICE_PROP));
        QString gtkPath    = readStringProperty(id, QString::fromLatin1(GTK_PATH_PROP));
        if (!gtkService.isEmpty() && !gtkPath.isEmpty())
        {
            m_gmenuImporter->start(gtkService, gtkPath, id);
        }
        return;
    }

    QPair<QString, QString> sp = resolveMenuService(id);
    QString service = sp.first;
    QString path    = sp.second;
    if (service.isEmpty() || path.isEmpty())
    {
        // resolveMenuService 内部探测可能刚刚把窗口标记为 GMenu
        if (m_useGMenu.value(id, false))
        {
            QString gtkService = readStringProperty(id, QString::fromLatin1(GTK_SERVICE_PROP));
            QString gtkPath    = readStringProperty(id, QString::fromLatin1(GTK_PATH_PROP));
            if (!gtkService.isEmpty() && !gtkPath.isEmpty())
            {
                m_gmenuImporter->start(gtkService, gtkPath, id);
            }
        }
        return;
    }

    bool connected = QDbus_Loader::instance()->connectSignal(
        service, path, DBUS_SERVICE_PREFIX, "LayoutUpdated",
        [this, id](const QVariantList &args)
        {
            if (args.size() < 2)
            {
                return;
            }
            uint revision = args[0].toUInt();
            int parentId  = args[1].toInt();
            (void) revision;
            fetchSubmenu(id, parentId);
        }
    );

    if (!connected)
    {
        return;
    }

    WindowContext ctx;
    ctx.service = service;
    ctx.path    = path;
    m_contexts[id] = ctx;

    fetchSubmenu(id, 0);
}
void Raw_GlobalMenu_Manager::unloadMenuForWindow(Window id)
{
    if (m_useGMenu.value(id, false))
    {
        m_gmenuImporter->stop(id);
    }

    auto it = m_contexts.find(id);
    if (it != m_contexts.end())
    {
        QDbus_Loader::instance()->disconnectSignal(
            it->service, it->path, DBUS_SERVICE_PREFIX, "LayoutUpdated");
        m_contexts.erase(it);
    }

    m_gtkDbusmenuSupport.remove(id);
    m_useGMenu.remove(id);
    m_registrarService.remove(id);
}
void Raw_GlobalMenu_Manager::aboutToShow(Window windowId, int itemId)
{
    if (m_useGMenu.value(windowId, false))
    {
        // GMenu 一次性拉全树,不需要 AboutToShow
        return;
    }

    auto it = m_contexts.find(windowId);
    if (it == m_contexts.end())
    {
        return;
    }

    {
        QVariantList args;
        args << itemId;
        QDbus_Loader::instance()->callMethod(
            it->service, it->path, DBUS_SERVICE_PREFIX, "AboutToShow", args);
    }
    {
        QVariantList args;
        args << itemId
             << QStringLiteral("opened")
             << QVariant()
             << static_cast<uint>(QDateTime::currentMSecsSinceEpoch());
        QDbus_Loader::instance()->callMethod(
            it->service, it->path, DBUS_SERVICE_PREFIX, "Event", args);
    }
}
void Raw_GlobalMenu_Manager::fetchSubmenu(Window windowId, int parentId)
{
    if (m_useGMenu.value(windowId, false))
    {
        return;
    }

    auto it = m_contexts.find(windowId);
    if (it == m_contexts.end())
    {
        return;
    }

    QVariantList args;
    args << parentId << 1 << QStringList();

    QVariantList result = QDbus_Loader::instance()->callMethod(
        it->service, it->path, DBUS_SERVICE_PREFIX, "GetLayout", args);

    if (result.size() < 2)
    {
        return;
    }

    QVariant layoutItem = result[1];
    QJsonObject itemJson = parseMenuLayout(layoutItem);
    QJsonDocument doc(itemJson);
    QString json = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

    if (parentId == 0)
    {
        emit MenuChanged(windowId, json);
    }
    else
    {
        emit SubmenuChanged(windowId, parentId, json);
    }
}
QJsonObject Raw_GlobalMenu_Manager::parseMenuLayout(const QVariant &item) const
{
    QJsonObject obj;
    if (!item.canConvert<QVariantList>())
    {
        return obj;
    }

    QVariantList list = item.toList();
    if (list.size() < 3)
    {
        return obj;
    }

    int id = list[0].toInt();
    obj["id"] = id;

    QVariantMap props = list[1].toMap();
    QJsonObject propsJson;
    for (auto it = props.begin(); it != props.end(); ++it)
    {
        propsJson[it.key()] = QJsonValue::fromVariant(it.value());
    }
    obj["properties"] = propsJson;

    QVariantList childrenList = list[2].toList();
    QJsonArray childrenArray;
    for (const QVariant &child : childrenList)
    {
        QJsonObject childObj = parseMenuLayout(child);
        if (!childObj.isEmpty())
        {
            childrenArray.append(childObj);
        }
    }
    obj["children"] = childrenArray;

    return obj;
}
void Raw_GlobalMenu_Manager::pollProperties()
{
    if (m_watchedWindows.isEmpty())
    {
        if (m_pollTimer)
        {
            m_pollTimer->stop();
        }
        return;
    }

    QSet<Window> toRemove;
    for (Window id : m_watchedWindows)
    {
        if (!isWindowValid(id))
        {
            unloadMenuForWindow(id);
            toRemove.insert(id);
            continue;
        }

        bool hasProps = windowHasMenuProperties(id);
        bool hasContext = m_contexts.contains(id) || m_useGMenu.value(id, false);

        if (hasProps && !hasContext)
        {
            loadMenuForWindow(id);
        }
        else if (!hasProps && hasContext)
        {
            unloadMenuForWindow(id);
        }
    }

    for (Window id : toRemove)
    {
        m_watchedWindows.remove(id);
    }
}
void Raw_GlobalMenu_Manager::requestSubmenu(Window windowId, int parentId)
{
    fetchSubmenu(windowId, parentId);
}
void Raw_GlobalMenu_Manager::sendEvent(Window windowId, int itemId, const QString& eventId)
{
    // GMenu 分流:走 org.gtk.Actions.Activate
    if (m_useGMenu.value(windowId, false))
    {
        if (eventId == QStringLiteral("clicked"))
        {
            m_gmenuImporter->activate(windowId, itemId);
        }
        return;
    }

    auto it = m_contexts.find(windowId);
    if (it == m_contexts.end())
    {
        return;
    }

    QPair<QString, QString> sp = resolveMenuService(windowId);
    if (!sp.first.isEmpty() && !sp.second.isEmpty())
    {
        it->service = sp.first;
        it->path    = sp.second;
    }

    QVariantList args;
    args << itemId
         << eventId
         << QVariant()
         << static_cast<uint>(QDateTime::currentMSecsSinceEpoch());

    QDbus_Loader::instance()->callMethod(
        it->service, it->path, DBUS_SERVICE_PREFIX, "Event", args);
}
