#ifndef SELECT_CONTAINER_H
#define SELECT_CONTAINER_H

#include "core/select/select_signal.h"

#include <QList>
#include <QPoint>
#include <QVariant>
#include <QWidget>

class Basic_Widget;
class Carrier_Geometry_Host;

class Container
{
public:
    Container() = default;
    virtual ~Container() = default;

    // 页管理
    virtual int page_count() const = 0;
    virtual int current_page() const = 0;
    virtual bool set_current_page(int page) = 0;
    virtual QWidget *page_widget(int page) const = 0;

    // 返回指定页的直接子 Basic_Widget, 不递归
    virtual QList<Basic_Widget *> direct_basic_widgets(int page) const = 0;

    // 返回 -1 表示不属于本载体
    virtual int widget_page(Basic_Widget *widget) const = 0;
    virtual bool owns_widget(Basic_Widget *widget) const = 0;

    // 选中系统
    virtual bool is_selected(Basic_Widget *widget) const = 0;
    virtual void add_selected(Basic_Widget *widget) = 0;
    virtual void remove_selected(Basic_Widget *widget) = 0;
    virtual void clear_selected() = 0;
    virtual int container_id() const = 0;

    // 拖入拖出
    virtual QWidget *container_widget() const = 0;
    virtual bool take_in(Basic_Widget *widget, QPoint global_pos) = 0;
    virtual bool take_out(Basic_Widget *widget) = 0;

    virtual Carrier_Geometry_Host *container_geometry_host() const { return nullptr; }
    virtual void rebind_widget_context(Basic_Widget *widget) { (void) widget; }
};

#endif // SELECT_CONTAINER_H
