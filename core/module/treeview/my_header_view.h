#ifndef MY_HEADER_VIEW_H
#define MY_HEADER_VIEW_H

#include <QHeaderView>
#include <QColor>

// 自绘 QHeaderView, 供 File_Tree 的 QTreeView 使用
// 不依赖 QSS, 直接绘制圆角背景、列名与排序指示器。
class My_Header_View : public QHeaderView
{
    Q_OBJECT
public:
    explicit My_Header_View(Qt::Orientation orientation,
                            QWidget *parent,
                            QColor *header_color,
                            QColor *header_bg_color,
                            QColor *first_color,
                            QColor *second_color,
                            QColor *select_color,
                            QColor *hover_color,
                            QColor *alternate_background_color,
                            int *radius);

protected:
    void paintSection(QPainter *painter, const QRect &rect, int logicalIndex) const override;
    QSize sectionSizeFromContents(int logicalIndex) const override;
    QSize sizeHint() const override;

private:
    void drawSortIndicator(QPainter *painter, const QRect &rect, int logicalIndex) const;

    QColor *m_header_color = nullptr;
    QColor *m_header_bg_color = nullptr;
    QColor *m_first_color = nullptr;
    QColor *m_second_color = nullptr;
    QColor *m_select_color = nullptr;
    QColor *m_hover_color = nullptr;
    QColor *m_alternate_background_color = nullptr;
    int *m_radius = nullptr;
};

#endif // MY_HEADER_VIEW_H