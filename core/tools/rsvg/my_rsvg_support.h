#ifndef MY_RSVG_SUPPORT_H
#define MY_RSVG_SUPPORT_H
#include <QImage>
#include <QString>
#include <QGraphicsItem>

typedef struct _RsvgHandle RsvgHandle;

class RsvgGraphicsItem : public QGraphicsItem
{
public:
    RsvgGraphicsItem(const QString &filePath, QGraphicsItem *parent = nullptr, bool useQtSvg = false);
    ~RsvgGraphicsItem() override;
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    bool isValid() const;
private:
    QString m_filePath = "";
    bool m_valid = false;
    QSizeF m_svgSize = QSizeF(0, 0);
    RsvgHandle *m_handle = nullptr;
private:
    void *m_svgRenderer = nullptr;
    bool m_useQtSvg = false;
};

#endif // MY_RSVG_SUPPORT_H
