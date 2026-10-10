#ifndef GMENU_IMPORTER_H
#define GMENU_IMPORTER_H

#include <QObject>
#include <QHash>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonObject>
#include <QJsonArray>
#include <QPair>

using Window = unsigned long;

// GMenu 协议(org.gtk.Menus + org.gtk.Actions)的消费者
// 用于支持 Geany 等 GTK3 应用:它们不在 com.canonical.dbusmenu 下暴露菜单,
// 而是在 org.gtk.Menus 下暴露一个"扁平 + section 引用 + submenu 引用"的结构。
//
// 本类把扁平结构转换成和 dbusmenu 相同的嵌套 JSON,喂给 GlobalMenu_Manager。
class GMenu_Importer : public QObject
{
    Q_OBJECT
public:
    explicit GMenu_Importer(QObject *parent = nullptr);
    ~GMenu_Importer() override;

    // 开始监听 (service, path),菜单数据变化时通过 menuUpdated 发出
    void start(const QString &service, const QString &path, Window windowId);
    void stop(Window windowId);

    // 触发一个菜单项
    void activate(Window windowId, int itemId);

signals:
    void menuUpdated(Window windowId, const QString &json);

private:
    struct Sub
    {
        QString service;
        QString path;
        // (group, item) -> 属性字典数组
        QHash<QPair<int, int>, QList<QVariantMap>> items;
        // itemId(int) -> action 名(已按 Actions.List 校正)
        QHash<int, QString> idToAction;
        // Actions.List 返回的可用 action 名集合,用于校正 action 名
        QSet<QString> availableActions;
    };

    void refresh(Window windowId);
    QJsonObject buildRootJson(Sub &sub);
    QJsonArray expandGroup(Sub &sub, int g, int i,
                           QSet<QPair<int, int>> &visited, int &nextId);
    QJsonObject buildMenuItem(Sub &sub, const QVariantMap &attrs,
                              QSet<QPair<int, int>> &visited, int &nextId);
    static QString convertAccel(const QString &accel);
    static QString convertKeyName(const QString &key);

    QHash<Window, Sub> m_subs;
};

#endif // GMENU_IMPORTER_H
