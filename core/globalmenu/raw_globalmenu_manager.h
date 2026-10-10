#ifndef RAW_GLOBALMENU_MANAGER_H
#define RAW_GLOBALMENU_MANAGER_H

#include <QObject>
#include <QHash>
#include <QSet>
#include <QVariantList>
#include <QJsonObject>
#include <QPair>
#include <atomic>
#include <mutex>

using Window = unsigned long;

class QTimer;
class GMenu_Importer;

class Raw_GlobalMenu_Manager : public QObject
{
    Q_OBJECT
public:
    static Raw_GlobalMenu_Manager *instance();
    static void cleanup();
    Raw_GlobalMenu_Manager(const Raw_GlobalMenu_Manager &) = delete;
    Raw_GlobalMenu_Manager &operator=(const Raw_GlobalMenu_Manager &) = delete;

    void addGlobalAppMenu(Window target);
    void removeGlobalAppMenu(Window target);

    void aboutToShow(Window windowId, int itemId);
    void requestSubmenu(Window windowId, int parentId);
    void sendEvent(Window windowId, int itemId, const QString& eventId);

signals:
    void MenuChanged(Window target, const QString& json);
    void SubmenuChanged(Window target, int parentId, const QString& json);

private slots:
    void pollProperties();

private:
    explicit Raw_GlobalMenu_Manager(QObject *parent = nullptr);
    ~Raw_GlobalMenu_Manager();

    QString readStringProperty(Window id, const QString &propName) const;
    QPair<QString, QString> resolveMenuService(Window id) const;

    bool windowHasMenuProperties(Window id) const;
    bool isWindowValid(Window id) const;

    void loadMenuForWindow(Window id);
    void unloadMenuForWindow(Window id);
    void fetchSubmenu(Window windowId, int parentId);

    QJsonObject parseMenuLayout(const QVariant &item) const;

    struct WindowContext
    {
        QString service;
        QString path;
    };

    QHash<Window, WindowContext> m_contexts;
    QSet<Window> m_watchedWindows;
    QTimer *m_pollTimer = nullptr;

    // GMenu 协议(org.gtk.Menus)的消费者,用于支持 Geany 等 GTK3 应用
    GMenu_Importer *m_gmenuImporter = nullptr;

    // 缓存 GTK 属性指向的服务是否真的实现了 dbusmenu
    mutable QHash<Window, bool> m_gtkDbusmenuSupport;
    // 窗口是否走 GMenu 协议
    mutable QHash<Window, bool> m_useGMenu;
    // 缓存 registrar 里查到的真实服务
    mutable QHash<Window, QPair<QString, QString>> m_registrarService;

    static std::atomic<Raw_GlobalMenu_Manager *> m_instance;
    static std::mutex m_mutex;
};

#endif // RAW_GLOBALMENU_MANAGER_H
