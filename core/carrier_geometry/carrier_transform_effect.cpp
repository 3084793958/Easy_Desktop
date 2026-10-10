#include "carrier_transform_effect.h"

#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QTransform>
#include <QtMath>

Carrier_Transform_Effect::Carrier_Transform_Effect(QObject *parent)
    : QGraphicsEffect(parent)
{}
void Carrier_Transform_Effect::set_transform(const Carrier_Transform &transform)
{
    m_transform = transform;
}
Carrier_Transform Carrier_Transform_Effect::transform() const
{
    return m_transform;
}
void Carrier_Transform_Effect::draw(QPainter *painter)
{
    if (painter == nullptr)
    {
        return;
    }
    QPoint offset;
    QPixmap source = sourcePixmap(Qt::LogicalCoordinates, &offset, QGraphicsEffect::NoPad);
    if (source.isNull())
    {
        return;
    }
    const qreal w = source.width();
    const qreal h = source.height();
    if (w <= 0.0 || h <= 0.0)
    {
        return;
    }
    painter->save();
    painter->setOpacity(m_transform.opacity);

    const qreal cx = w / 2.0;
    const qreal cy = h / 2.0;

    const bool has_rotation = !qFuzzyIsNull(m_transform.rotation);
    const bool has_tilt = !qFuzzyIsNull(m_transform.tilt_x) || !qFuzzyIsNull(m_transform.tilt_y);
    const bool has_scale = !qFuzzyCompare(m_transform.scale_x, 1.0) || !qFuzzyCompare(m_transform.scale_y, 1.0);
    const bool has_perspective = m_transform.perspective > 0.0;

    if (has_tilt || has_perspective)
    {
        // 3D 倾斜: 四角投影到屏幕坐标
        const qreal rx = qDegreesToRadians(m_transform.tilt_x);
        const qreal ry = qDegreesToRadians(m_transform.tilt_y);
        const qreal cos_x = qCos(rx);
        const qreal sin_x = qSin(rx);
        const qreal cos_y = qCos(ry);
        const qreal sin_y = qSin(ry);
        // 焦距, 用控件宽度做基准
        // perspective 越大, 焦距越小, 透视越强
        qreal f = w;
        if (has_perspective && m_transform.perspective > 0.0)
        {
            f = w / (1.0 + m_transform.perspective * 4.0);
        }
        QPolygonF src;
        src << QPointF(0.0, 0.0)
            << QPointF(w,   0.0)
            << QPointF(w,   h)
            << QPointF(0.0, h);
        QPolygonF dst;
        const qreal corners[4][2] = {
            {0.0, 0.0},
            {w,   0.0},
            {w,   h},
            {0.0, h}
        };
        for (int i = 0; i < 4; ++i)
        {
            qreal x = corners[i][0] - cx;
            qreal y = corners[i][1] - cy;
            qreal z = 0.0;
            // 绕 Y 轴旋转
            qreal x1 = x * cos_y + z * sin_y;
            qreal z1 = -x * sin_y + z * cos_y;
            qreal y1 = y;
            // 绕 X 轴旋转
            qreal y2 = y1 * cos_x - z1 * sin_x;
            qreal z2 = y1 * sin_x + z1 * cos_x;
            // 透视除法
            qreal scale = f / (f + z2);
            if (scale < 0.05) scale = 0.05;
            qreal sx = x1 * scale + cx;
            qreal sy = y2 * scale + cy;
            dst << QPointF(sx, sy);
        }
        QTransform tf;
        if (QTransform::quadToQuad(src, dst, tf))
        {
            // 叠加平面旋转和缩放
            QTransform extra;
            extra.translate(cx, cy);
            extra.rotate(m_transform.rotation);
            extra.scale(m_transform.scale_x, m_transform.scale_y);
            extra.translate(-cx, -cy);
            painter->setTransform(extra * tf, true);
            painter->drawPixmap(offset, source);
            painter->restore();
            return;
        }
    }
    // 无倾斜无透视时走平面路径
    if (has_rotation || has_scale)
    {
        QTransform tf;
        tf.translate(cx, cy);
        tf.rotate(m_transform.rotation);
        tf.scale(m_transform.scale_x, m_transform.scale_y);
        tf.translate(-cx, -cy);
        painter->setTransform(tf, true);
        painter->drawPixmap(offset, source);
        painter->restore();
        return;
    }
    painter->drawPixmap(offset, source);
    painter->restore();
}
