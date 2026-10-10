#ifndef CARRIER_TRANSFORM_EFFECT_H
#define CARRIER_TRANSFORM_EFFECT_H

#include "interfaces/carrier-geometry/carrier_geometry_types.h"

#include <QGraphicsEffect>
#include <QObject>

// 视觉变换效果, 仅影响渲染, 不影响命中
class Carrier_Transform_Effect : public QGraphicsEffect
{
    Q_OBJECT
public:
    explicit Carrier_Transform_Effect(QObject *parent = nullptr);
    void set_transform(const Carrier_Transform &transform);
    Carrier_Transform transform() const;
protected:
    void draw(QPainter *painter) override;
private:
    Carrier_Transform m_transform;
};

#endif // CARRIER_TRANSFORM_EFFECT_H
