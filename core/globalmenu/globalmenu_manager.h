#ifndef GLOBALMENU_MANAGER_H
#define GLOBALMENU_MANAGER_H

#include <QObject>
#include <QWidget>
#include <QBoxLayout>
#include <QPushButton>
#include <QMenu>
#include <QAction>
#include <QHash>
#include <QSet>
#include <QList>
#include <QRect>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QSettings>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QRegularExpression>
#include <QIcon>

#include "core/globalmenu/raw_globalmenu_manager.h"

// 用于显示 Raw_GlobalMenu_Manager 拉取到的 dbusmenu
// 不使用QMenuBar:一个容器 QWidget + 一排 QPushButton
// 点击按钮弹出对应的 QMenu(按需拉取子菜单),叶子被点击后向 dbusmenu 发送事件

class QTimer;

class GlobalMenu_Manager : public QObject
{
    Q_OBJECT
public:
    enum class ToolbarEdge
    {
        Top,
        Bottom,
        Left,
        Right
    };

    explicit GlobalMenu_Manager(QWidget *attach_widget, QWidget *parent_widget, QObject *parent = nullptr);
    ~GlobalMenu_Manager() override;

    QWidget *container() const;
    void setVisible(bool visible);
    bool isVisible() const;

    void setTargetWindow(Window target);
    Window targetWindow() const;

    void setDockEdge(ToolbarEdge edge);
    ToolbarEdge dockEdge() const;

    void showAppearanceDialog(QWidget *parent);

    // 仅描述容器背景与按钮文字颜色。QMenu 外观交给 QApplication style
    QColor menu_bg_color            = QColor(255, 255, 255, 50);
    QColor menu_text_color          = QColor(0, 0, 0, 255);
    QColor menu_hover_text_color    = QColor(0, 170, 255, 255);
    QColor menu_disabled_text_color = QColor(128, 128, 128, 255);
    int    menu_radius              = 10;
    QFont  menu_font                = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    void updateStyle();
    void updatePosition();

    int menuBarThickness() const;
    QRect menuBarGeometry() const;

    void H_save(QSettings *settings, const QString &token) const;
    void H_load(QSettings *settings, const QString &token);

private slots:
    void onMenuChanged(Window window, const QString &json);
    void onSubmenuChanged(Window window, int parentId, const QString &json);
    void onButtonClicked();
    void onSubMenuAboutToShow();
    void onActionTriggered();

private:
    void rebuildButtons(const QJsonObject &root);
    bool buildAction(const QJsonObject &item, QMenu *parentMenu, Window window);
    QString convertMnemonic(const QString &label) const;
    void applyEdgeLayout();
    void clearAll();

    QWidget *m_attachWidget    = nullptr;
    QWidget *m_parentWidget    = nullptr;
    QWidget *m_containerWidget = nullptr;
    QBoxLayout *m_layout       = nullptr;
    Window m_targetWindow      = 0;

    ToolbarEdge m_edge = ToolbarEdge::Top;

    QList<QPushButton *> m_buttons;
    QHash<QPushButton *, QMenu *> m_buttonToMenu;
    // 所有 QMenu 的 parent 均为 nullptr,统一由 m_ownedMenus 管理生命周期,
    // 避免父子自动删除 + 手动 delete 造成的 double-free。
    QList<QMenu *> m_ownedMenus;
    QHash<QMenu *, int> m_menuToItemId;
    QSet<QMenu *> m_filledMenus;
    QHash<int, QMenu *> m_pendingSubMenus;

    // 定期检测 m_targetWindow 是否还有效,无效则自动清理菜单栏
    QTimer *m_aliveTimer = nullptr;
};

#endif // GLOBALMENU_MANAGER_H
