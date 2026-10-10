#include "annotation_manager.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QFontMetrics>
#include <QPainterPath>
#include <QLineF>
#include <QUrl>
#include <QPointer>
#include <math.h>
#include <QtMath>

#include "core/libraryload/qnetwork_loader.h"

namespace
{
    const char *kJsonVersion = "0.0.1";
}

const char *Annotation_Manager::jsonVersion()
{
    return kJsonVersion;
}

bool PdfAnnotation::hasPathData() const
{
    return !pathData.isNull();
}
bool PdfAnnotation::hasTextData() const
{
    return !textData.isNull();
}
bool PdfAnnotation::hasImageData() const
{
    return !imageData.isNull();
}
QRectF PdfAnnotation::pageBoundingRect() const
{
    if (type == "note" && hasTextData())
    {
        const QSizeF s = textData->boxSize;
        return QRectF(pos - QPointF(s.width() / 2.0, s.height() / 2.0), s);
    }
    if (type == "image" && hasImageData())
    {
        const QSizeF s = imageData->size;
        return QRectF(pos - QPointF(s.width() / 2.0, s.height() / 2.0), s);
    }
    if (hasPathData() && !pathData->points.isEmpty())
    {
        qreal minX = pathData->points.first().x();
        qreal minY = pathData->points.first().y();
        qreal maxX = minX;
        qreal maxY = minY;
        for (const QPointF &p : pathData->points)
        {
            if (p.x() < minX) minX = p.x();
            if (p.y() < minY) minY = p.y();
            if (p.x() > maxX) maxX = p.x();
            if (p.y() > maxY) maxY = p.y();
        }
        const qreal half = width / 2.0;
        return QRectF(QPointF(minX - half, minY - half),
                      QPointF(maxX + half, maxY + half));
    }
    return QRectF();
}

// ========== 序列化辅助 ==========

QJsonObject Annotation_Manager::serializeOne(const PdfAnnotation &ann)
{
    QJsonObject obj;
    obj["page"] = ann.page;
    obj["type"] = ann.type;
    obj["color"] = ann.color.name(QColor::HexArgb);
    obj["width"] = ann.width;
    if (ann.type == "note")
    {
        obj["pos"] = QString("%1,%2").arg(ann.pos.x()).arg(ann.pos.y());
        obj["rotation"] = ann.rotation;
        obj["scale"] = ann.scale;
        if (ann.hasTextData())
        {
            obj["note"] = ann.textData->note;
            obj["bgColor"] = ann.textData->bgColor.name(QColor::HexArgb);
            obj["font"] = ann.textData->font.toString();
            obj["size"] = QString("%1,%2").arg(ann.textData->boxSize.width()).arg(ann.textData->boxSize.height());
        }
    }
    else if (ann.type == "image")
    {
        obj["pos"] = QString("%1,%2").arg(ann.pos.x()).arg(ann.pos.y());
        obj["rotation"] = ann.rotation;
        obj["scale"] = ann.scale;
        if (ann.hasImageData())
        {
            obj["imagePath"] = ann.imageData->imagePath;
            obj["size"] = QString("%1,%2").arg(ann.imageData->size.width()).arg(ann.imageData->size.height());
        }
    }
    else
    {
        if (ann.hasPathData())
        {
            QJsonArray pts;
            for (const QPointF &p : ann.pathData->points)
            {
                pts.append(QString("%1,%2").arg(p.x()).arg(p.y()));
            }
            obj["points"] = pts;
        }
    }
    return obj;
}

bool Annotation_Manager::deserializeOne(const QJsonObject &obj, PdfAnnotation &ann)
{
    ann.page = obj["page"].toInt();
    ann.type = obj["type"].toString();
    ann.color = QColor(obj["color"].toString());
    ann.width = obj["width"].toDouble(1.0);
    if (ann.type == "note")
    {
        QStringList pos = obj["pos"].toString().split(',');
        if (pos.size() == 2)
        {
            ann.pos = QPointF(pos[0].toDouble(), pos[1].toDouble());
        }
        ann.rotation = obj["rotation"].toDouble(0.0);
        ann.scale = obj["scale"].toDouble(1.0);
        if (qFuzzyIsNull(ann.scale)) ann.scale = 1.0;
        ann.textData = QSharedPointer<TextData>::create();
        ann.textData->note = obj["note"].toString();
        ann.textData->bgColor = QColor(obj["bgColor"].toString());
        QString fontStr = obj["font"].toString();
        if (!fontStr.isEmpty())
        {
            QFont font;
            font.fromString(fontStr);
            ann.textData->font = font;
        }
        QStringList sizeStr = obj["size"].toString().split(',');
        if (sizeStr.size() == 2)
        {
            ann.textData->boxSize = QSizeF(sizeStr[0].toDouble(), sizeStr[1].toDouble());
        }
    }
    else if (ann.type == "image")
    {
        QStringList pos = obj["pos"].toString().split(',');
        if (pos.size() == 2)
        {
            ann.pos = QPointF(pos[0].toDouble(), pos[1].toDouble());
        }
        ann.rotation = obj["rotation"].toDouble(0.0);
        ann.scale = obj["scale"].toDouble(1.0);
        if (qFuzzyIsNull(ann.scale)) ann.scale = 1.0;
        ann.imageData = QSharedPointer<ImageData>::create();
        ann.imageData->imagePath = obj["imagePath"].toString();
        QStringList sizeStr = obj["size"].toString().split(',');
        if (sizeStr.size() == 2)
        {
            ann.imageData->size = QSizeF(sizeStr[0].toDouble(), sizeStr[1].toDouble());
        }
        if (!ann.imageData->imagePath.isEmpty() && QFileInfo::exists(ann.imageData->imagePath))
        {
            ann.imageData->image.load(ann.imageData->imagePath);
            ann.imageData->imageLoaded = !ann.imageData->image.isNull();
        }
    }
    else
    {
        ann.pathData = QSharedPointer<PathData>::create();
        QJsonArray pts = obj["points"].toArray();
        for (QJsonValue v : pts)
        {
            QStringList p = v.toString().split(',');
            if (p.size() == 2)
            {
                ann.pathData->points.append(QPointF(p[0].toDouble(), p[1].toDouble()));
            }
        }
    }
    return true;
}
PdfAnnotation Annotation_Manager::deepCopyAnnotation(const PdfAnnotation &src)
{
    PdfAnnotation dst = src;
    if (src.hasPathData())
    {
        dst.pathData = QSharedPointer<PathData>::create();
        dst.pathData->points = src.pathData->points;
    }
    if (src.hasTextData())
    {
        dst.textData = QSharedPointer<TextData>::create();
        *dst.textData = *src.textData;
    }
    if (src.hasImageData())
    {
        dst.imageData = QSharedPointer<ImageData>::create();
        *dst.imageData = *src.imageData;
    }
    return dst;
}

// ========== 构造/析构 ==========
Annotation_Manager::Annotation_Manager(QObject *parent)
    : QObject(parent)
{}
Annotation_Manager::~Annotation_Manager()
{
    ++m_networkRequestId;
}
const QList<PdfAnnotation> & Annotation_Manager::annotations() const
{
    return m_annotations;
}
void Annotation_Manager::setAnnotations(const QList<PdfAnnotation> &anns)
{
    m_annotations = anns;
    m_selectedAnnotationIndex = -1;
    m_selectedIndices.clear();
    pushHistory();
    emit annotationsChanged();
    emit selectionChanged(m_selectedIndices);
}
void Annotation_Manager::setAnnotationsSilent(const QList<PdfAnnotation> &anns, bool emitSignal)
{
    m_annotations = anns;
    // 深拷贝选中项,防止 snapshot 中的 QSharedPointer 被拖拽变换污染
    for (int idx : m_selectedIndices)
    {
        if (idx >= 0 && idx < m_annotations.size())
        {
            m_annotations[idx] = deepCopyAnnotation(m_annotations[idx]);
        }
    }
    if (emitSignal)
    {
        emit annotationsChanged();
    }
}
int Annotation_Manager::annotationCount() const
{
    return m_annotations.size();
}
PdfAnnotation Annotation_Manager::annotationAt(int index) const
{
    if (index >= 0 && index < m_annotations.size())
    {
        return m_annotations.at(index);
    }
    return PdfAnnotation();
}
int Annotation_Manager::selectedAnnotationIndex() const
{
    return m_selectedAnnotationIndex;
}
void Annotation_Manager::setSelectedAnnotationIndex(int index)
{
    if (m_selectedAnnotationIndex != index)
    {
        m_selectedAnnotationIndex = index;
        if (index >= 0)
        {
            m_selectedIndices = QList<int>{index};
        }
        else
        {
            m_selectedIndices.clear();
        }
        emit selectedAnnotationChanged(index);
        emit selectionChanged(m_selectedIndices);
        emit annotationsChanged();
    }
}
const QList<int> &Annotation_Manager::selectedIndices() const
{
    return m_selectedIndices;
}
void Annotation_Manager::setSelectedIndices(const QList<int> &indices)
{
    QList<int> filtered;
    filtered.reserve(indices.size());
    for (int i : indices)
    {
        if (i >= 0 && i < m_annotations.size())
        {
            filtered.append(i);
        }
    }
    if (filtered == m_selectedIndices)
    {
        return;
    }
    m_selectedIndices = filtered;
    m_selectedAnnotationIndex = filtered.isEmpty() ? -1 : filtered.first();
    emit selectedAnnotationChanged(m_selectedAnnotationIndex);
    emit selectionChanged(m_selectedIndices);
    emit annotationsChanged();
}
void Annotation_Manager::clearSelection()
{
    if (m_selectedIndices.isEmpty() && m_selectedAnnotationIndex < 0)
    {
        return;
    }
    m_selectedIndices.clear();
    m_selectedAnnotationIndex = -1;
    emit selectedAnnotationChanged(-1);
    emit selectionChanged(m_selectedIndices);
    emit annotationsChanged();
}
void Annotation_Manager::selectAll(int page)
{
    QList<int> indices;
    for (int i = 0; i < m_annotations.size(); ++i)
    {
        if (m_annotations[i].page == page)
        {
            indices.append(i);
        }
    }
    setSelectedIndices(indices);
}
AnnotationTool Annotation_Manager::currentTool() const
{
    return m_currentTool;
}
void Annotation_Manager::setCurrentTool(AnnotationTool tool)
{
    if (m_currentTool != tool)
    {
        m_currentTool = tool;
        m_currentPath.clear();
        m_currentPathPage = -1;
        m_pathTransactionActive = false;
        m_movingAnnotation = false;
        m_eraserSessionActive = false;
        emit annotationsChanged();
    }
}
QColor Annotation_Manager::penColor() const
{
    return m_penColor;
}
void Annotation_Manager::setPenColor(const QColor &color)
{
    if (m_penColor != color)
    {
        m_penColor = color;
        emit annotationsChanged();
    }
}
qreal Annotation_Manager::penWidth() const
{
    return m_penWidth;
}
void Annotation_Manager::setPenWidth(qreal width)
{
    if (!qFuzzyCompare(m_penWidth, width))
    {
        m_penWidth = width;
        emit annotationsChanged();
    }
}
QColor Annotation_Manager::noteBgColor() const
{
    return m_noteBgColor;
}
void Annotation_Manager::setNoteBgColor(const QColor &color)
{
    if (m_noteBgColor != color)
    {
        m_noteBgColor = color;
        emit annotationsChanged();
    }
}
QFont Annotation_Manager::noteFont() const
{
    return m_noteFont;
}
void Annotation_Manager::setNoteFont(const QFont &font)
{
    m_noteFont = font;
    emit annotationsChanged();
}
QSizeF Annotation_Manager::noteBoxSize() const
{
    return m_noteBoxSize;
}
void Annotation_Manager::setNoteBoxSize(const QSizeF &size)
{
    if (!qFuzzyCompare(m_noteBoxSize.width(), size.width()) ||
        !qFuzzyCompare(m_noteBoxSize.height(), size.height()))
    {
        m_noteBoxSize = size;
        emit annotationsChanged();
    }
}
qreal Annotation_Manager::minPathStep() const
{
    return m_minPathStep;
}
void Annotation_Manager::setMinPathStep(qreal step)
{
    qreal clamped = qMax<qreal>(0.1, step);
    if (!qFuzzyCompare(m_minPathStep, clamped))
    {
        m_minPathStep = clamped;
    }
}
QSizeF Annotation_Manager::imageDefaultSize() const
{
    return m_imageDefaultSize;
}
void Annotation_Manager::setImageDefaultSize(const QSizeF &size)
{
    if (!qFuzzyCompare(m_imageDefaultSize.width(), size.width()) ||
        !qFuzzyCompare(m_imageDefaultSize.height(), size.height()))
    {
        m_imageDefaultSize = size;
        emit annotationsChanged();
    }
}
void Annotation_Manager::setAnnotationSize(int index, const QSizeF &size)
{
    if (index >= 0 && index < m_annotations.size())
    {
        PdfAnnotation &ann = m_annotations[index];
        if (ann.type == "note" && ann.hasTextData())
        {
            ann.textData->boxSize = size;
            emit annotationsChanged();
        }
        else if (ann.type == "image" && ann.hasImageData())
        {
            ann.imageData->size = size;
            emit annotationsChanged();
        }
    }
}
void Annotation_Manager::setAnnotationColor(int index, const QColor &color)
{
    if (index >= 0 && index < m_annotations.size())
    {
        PdfAnnotation &ann = m_annotations[index];
        if (ann.type != "note" && ann.type != "image" && ann.hasPathData())
        {
            ann.color = color;
            emit annotationsChanged();
        }
    }
}
void Annotation_Manager::setAnnotationWidth(int index, const qreal &width)
{
    if (index >= 0 && index < m_annotations.size())
    {
        PdfAnnotation &ann = m_annotations[index];
        if (ann.type != "note" && ann.type != "image" && ann.hasPathData())
        {
            ann.width = width;
            emit annotationsChanged();
        }
    }
}
void Annotation_Manager::setAnnotationBgColor(int index, const QColor &color)
{
    if (index >= 0 && index < m_annotations.size())
    {
        PdfAnnotation &ann = m_annotations[index];
        if (ann.type == "note" && ann.hasTextData())
        {
            ann.textData->bgColor = color;
            emit annotationsChanged();
        }
    }
}
bool Annotation_Manager::hasSelectedNote() const
{
    for (int idx : m_selectedIndices)
    {
        if (idx >= 0 && idx < m_annotations.size())
        {
            const PdfAnnotation &ann = m_annotations.at(idx);
            if (ann.type == "note" && ann.hasTextData())
            {
                return true;
            }
        }
    }
    return false;
}
QList<int> Annotation_Manager::selectedNoteIndices() const
{
    QList<int> result;
    for (int idx : m_selectedIndices)
    {
        if (idx >= 0 && idx < m_annotations.size())
        {
            const PdfAnnotation &ann = m_annotations.at(idx);
            if (ann.type == "note" && ann.hasTextData())
            {
                result.append(idx);
            }
        }
    }
    return result;
}
void Annotation_Manager::setSelectedNotesFont(const QFont &font)
{
    bool changed = false;
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation &ann = m_annotations[idx];
        if (ann.type == "note" && ann.hasTextData())
        {
            ann.textData->font = font;
            changed = true;
        }
    }
    if (changed)
    {
        emit annotationsChanged();
        pushHistory();
    }
}
void Annotation_Manager::setSelectedNotesBgColor(const QColor &color)
{
    bool changed = false;
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation &ann = m_annotations[idx];
        if (ann.type == "note" && ann.hasTextData())
        {
            ann.textData->bgColor = color;
            changed = true;
        }
    }
    if (changed)
    {
        emit annotationsChanged();
        pushHistory();
    }
}
void Annotation_Manager::setSelectedNotesBoxSize(const QSizeF &size)
{
    bool changed = false;
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation &ann = m_annotations[idx];
        if (ann.type == "note" && ann.hasTextData())
        {
            ann.textData->boxSize = size;
            changed = true;
        }
    }
    if (changed)
    {
        emit annotationsChanged();
        pushHistory();
    }
}
void Annotation_Manager::addAnnotation(const PdfAnnotation& ann)
{
    m_annotations.append(ann);
    pushHistory();
    emit annotationsChanged();
}
void Annotation_Manager::removeAnnotationNoHistory(int index)
{
    if (index < 0 || index >= m_annotations.size())
    {
        return;
    }
    m_annotations.removeAt(index);
    if (m_selectedAnnotationIndex == index)
    {
        m_selectedAnnotationIndex = -1;
    }
    else if (m_selectedAnnotationIndex > index)
    {
        --m_selectedAnnotationIndex;
    }
    for (int i = 0; i < m_selectedIndices.size(); ++i)
    {
        if (m_selectedIndices[i] > index)
        {
            --m_selectedIndices[i];
        }
    }
    m_selectedIndices.removeAll(index);
    emit selectionChanged(m_selectedIndices);
    emit annotationsChanged();
}
void Annotation_Manager::removeAnnotation(int index)
{
    if (index < 0 || index >= m_annotations.size())
    {
        return;
    }
    removeAnnotationNoHistory(index);
    pushHistory();
}
void Annotation_Manager::updateAnnotation(int index, const PdfAnnotation& ann)
{
    if (index >= 0 && index < m_annotations.size())
    {
        m_annotations[index] = ann;
        pushHistory();
        emit annotationsChanged();
    }
}
void Annotation_Manager::clearPageAnnotations(int page)
{
    bool changed = false;
    for (int i = m_annotations.size() - 1; i >= 0; --i)
    {
        if (m_annotations[i].page == page)
        {
            m_annotations.removeAt(i);
            changed = true;
        }
    }
    if (changed)
    {
        m_selectedAnnotationIndex = -1;
        m_selectedIndices.clear();
        pushHistory();
        emit selectionChanged(m_selectedIndices);
        emit annotationsChanged();
    }
}
void Annotation_Manager::clearAllAnnotations()
{
    if (!m_annotations.isEmpty())
    {
        m_annotations.clear();
        m_selectedAnnotationIndex = -1;
        m_selectedIndices.clear();
        pushHistory();
        emit selectionChanged(m_selectedIndices);
        emit annotationsChanged();
    }
}
int Annotation_Manager::findAnnotationAt(const QPointF &pagePos, int page,
                                         const QString &typeFilter,
                                         qreal zoomFactor) const
{
    const qreal tolerance = (zoomFactor > 0.0) ? (6.0 / zoomFactor) : 6.0;

    for (int i = m_annotations.size() - 1; i >= 0; --i)
    {
        const PdfAnnotation &ann = m_annotations.at(i);
        if (ann.page != page)
        {
            continue;
        }
        if (!typeFilter.isEmpty() && ann.type != typeFilter)
        {
            continue;
        }
        if (ann.type == "note" || ann.type == "image")
        {
            QSizeF size;
            if (ann.type == "note" && ann.hasTextData())
            {
                size = ann.textData->boxSize;
            }
            else if (ann.type == "image" && ann.hasImageData())
            {
                size = ann.imageData->size;
            }
            QPointF localPos = pagePos - ann.pos;
            if (!qFuzzyIsNull(ann.rotation))
            {
                const qreal rad = qDegreesToRadians(ann.rotation);
                const qreal cs = qCos(rad);
                const qreal sn = qSin(rad);
                const qreal lx = localPos.x() * cs - localPos.y() * sn;
                const qreal ly = localPos.x() * sn + localPos.y() * cs;
                localPos = QPointF(lx, ly);
            }
            const qreal invScale = qFuzzyIsNull(ann.scale) ? 1.0 : 1.0 / ann.scale;
            localPos *= invScale;
            QRectF rect(-size.width() / 2.0 - tolerance,
                        -size.height() / 2.0 - tolerance,
                        size.width() + 2 * tolerance,
                        size.height() + 2 * tolerance);
            if (rect.contains(localPos))
            {
                return i;
            }
        }
        else
        {
            if (!ann.hasPathData())
            {
                continue;
            }
            const QVector<QPointF> &pts = ann.pathData->points;
            const qreal hitRadius = qMax(ann.width / 2.0, tolerance);
            for (int j = 0; j < pts.size() - 1; ++j)
            {
                const QPointF &A = pts[j];
                const QPointF &B = pts[j + 1];
                QPointF AB = B - A;
                if (qFuzzyIsNull(AB.x()) && qFuzzyIsNull(AB.y()))
                {
                    continue;
                }
                QPointF AP = pagePos - A;
                qreal ab2 = QPointF::dotProduct(AB, AB);
                qreal t = QPointF::dotProduct(AP, AB) / ab2;
                qreal dist;
                if (t <= 0.0)
                {
                    dist = std::sqrt(QPointF::dotProduct(AP, AP));
                }
                else if (t >= 1.0)
                {
                    QPointF BP = pagePos - B;
                    dist = std::sqrt(QPointF::dotProduct(BP, BP));
                }
                else
                {
                    QPointF proj = A + t * AB;
                    QPointF diff = pagePos - proj;
                    dist = std::sqrt(QPointF::dotProduct(diff, diff));
                }
                if (dist <= hitRadius)
                {
                    return i;
                }
            }
        }
    }
    return -1;
}

// ========== 选区包围盒 ==========

QRectF Annotation_Manager::annotationPageRect(const PdfAnnotation &ann) const
{
    QRectF base = ann.pageBoundingRect();
    if (base.isNull())
    {
        return base;
    }
    if (ann.type == "note" || ann.type == "image")
    {
        QTransform t;
        t.translate(ann.pos.x(), ann.pos.y());
        t.rotate(ann.rotation);
        t.scale(ann.scale, ann.scale);
        t.translate(-ann.pos.x(), -ann.pos.y());
        return t.mapRect(base);
    }
    return base;
}
QRectF Annotation_Manager::selectionBoundingRect(int page) const
{
    QRectF bounds;
    bool first = true;
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        const PdfAnnotation &ann = m_annotations.at(idx);
        if (ann.page != page)
        {
            continue;
        }
        const QRectF r = annotationPageRect(ann);
        if (first)
        {
            bounds = r;
            first = false;
        }
        else
        {
            bounds = bounds.united(r);
        }
    }
    return bounds;
}

// ========== 选区变换 ==========

void Annotation_Manager::translateSelection(const QPointF &pageDelta,
                                            bool emitSignal,
                                            bool aroundSelf)
{
    (void) aroundSelf;   // 平移与锚点无关
    if (m_selectedIndices.isEmpty() || pageDelta.isNull())
    {
        return;
    }
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation &ann = m_annotations[idx];
        if (ann.type == "note" || ann.type == "image")
        {
            ann.pos += pageDelta;
        }
        else if (ann.hasPathData())
        {
            for (QPointF &p : ann.pathData->points)
            {
                p += pageDelta;
            }
        }
    }
    if (emitSignal)
    {
        emit annotationsChanged();
    }
}
void Annotation_Manager::scaleSelection(qreal sx, qreal sy, const QPointF &anchor,
                                        bool emitSignal,
                                        bool aroundSelf)
{
    if (m_selectedIndices.isEmpty())
    {
        return;
    }
    if (qFuzzyIsNull(sx) || qFuzzyIsNull(sy))
    {
        return;
    }
    const qreal s = qSqrt(qAbs(sx * sy));
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation &ann = m_annotations[idx];
        // 每个标注各自的锚点
        QPointF localAnchor = anchor;
        if (aroundSelf)
        {
            localAnchor = annotationPageRect(ann).center();
        }
        if (ann.type == "note" || ann.type == "image")
        {
            ann.pos = localAnchor + QPointF((ann.pos.x() - localAnchor.x()) * sx,
                                            (ann.pos.y() - localAnchor.y()) * sy);
            ann.scale *= s;
        }
        else if (ann.hasPathData())
        {
            for (QPointF &p : ann.pathData->points)
            {
                p = localAnchor + QPointF((p.x() - localAnchor.x()) * sx,
                                          (p.y() - localAnchor.y()) * sy);
            }
            ann.width *= s;
        }
    }
    if (emitSignal)
    {
        emit annotationsChanged();
    }
}
void Annotation_Manager::rotateSelection(qreal degreeDelta, const QPointF &anchor,
                                         bool emitSignal,
                                         bool aroundSelf)
{
    if (m_selectedIndices.isEmpty() || qFuzzyIsNull(degreeDelta))
    {
        return;
    }
    const qreal rad = qDegreesToRadians(degreeDelta);
    const qreal cs = qCos(rad);
    const qreal sn = qSin(rad);
    auto rotateAround = [&](const QPointF &p, const QPointF &a) -> QPointF
    {
        const qreal dx = p.x() - a.x();
        const qreal dy = p.y() - a.y();
        return QPointF(a.x() + dx * cs - dy * sn,
                       a.y() + dx * sn + dy * cs);
    };

    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation &ann = m_annotations[idx];
        QPointF localAnchor = anchor;
        if (aroundSelf)
        {
            localAnchor = annotationPageRect(ann).center();
        }
        if (ann.type == "note" || ann.type == "image")
        {
            ann.pos = rotateAround(ann.pos, localAnchor);
            ann.rotation -= degreeDelta;
        }
        else if (ann.hasPathData())
        {
            for (QPointF &p : ann.pathData->points)
            {
                p = rotateAround(p, localAnchor);
            }
        }
    }
    if (emitSignal)
    {
        emit annotationsChanged();
    }
}

// ========== 删除/复制 ==========

void Annotation_Manager::deleteSelection()
{
    if (m_selectedIndices.isEmpty())
    {
        return;
    }
    QList<int> sorted = m_selectedIndices;
    std::sort(sorted.begin(), sorted.end(), [](int a, int b) { return a > b; });
    for (int idx : sorted)
    {
        if (idx >= 0 && idx < m_annotations.size())
        {
            m_annotations.removeAt(idx);
        }
    }
    m_selectedIndices.clear();
    m_selectedAnnotationIndex = -1;
    emit selectionChanged(m_selectedIndices);
    emit annotationsChanged();
    pushHistory();
}
void Annotation_Manager::duplicateSelection()
{
    if (m_selectedIndices.isEmpty())
    {
        return;
    }
    const QPointF kOffset(20, 20);
    QList<int> newIndices;
    QList<int> sorted = m_selectedIndices;
    std::sort(sorted.begin(), sorted.end());
    for (int idx : sorted)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        PdfAnnotation copy = m_annotations.at(idx);
        if (copy.type == "note" || copy.type == "image")
        {
            copy.pos += kOffset;
        }
        if (copy.hasPathData() && m_annotations.at(idx).hasPathData())
        {
            copy.pathData = QSharedPointer<PathData>::create();
            copy.pathData->points.reserve(m_annotations.at(idx).pathData->points.size());
            for (const QPointF &p : m_annotations.at(idx).pathData->points)
            {
                copy.pathData->points.append(p + kOffset);
            }
        }
        m_annotations.append(copy);
        newIndices.append(m_annotations.size() - 1);
    }
    setSelectedIndices(newIndices);
    pushHistory();
    emit annotationsChanged();
}

// ========== 剪贴板 ==========

QByteArray Annotation_Manager::selectionToJson() const
{
    if (m_selectedIndices.isEmpty())
    {
        return QByteArray();
    }
    QJsonObject root;
    root["version"] = QString::fromLatin1(kJsonVersion);
    QJsonArray arr;
    for (int idx : m_selectedIndices)
    {
        if (idx < 0 || idx >= m_annotations.size())
        {
            continue;
        }
        arr.append(serializeOne(m_annotations.at(idx)));
    }
    root["annotations"] = arr;
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}
bool Annotation_Manager::addAnnotationsFromJson(const QByteArray &data, int page, const QPointF &centerPos)
{
    if (data.isEmpty())
    {
        return false;
    }
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject())
    {
        return false;
    }
    QJsonArray arr = doc.object().value("annotations").toArray();
    if (arr.isEmpty())
    {
        return false;
    }

    // 先解析到临时列表
    QList<PdfAnnotation> parsed;
    parsed.reserve(arr.size());
    QPointF originPos;
    bool originSet = false;
    for (const QJsonValue v : arr)
    {
        if (!v.isObject()) continue;
        PdfAnnotation a;
        if (!deserializeOne(v.toObject(), a)) continue;
        a.page = page;
        if (!originSet)
        {
            if (a.type == "note" || a.type == "image")
            {
                originPos = a.pos;
                originSet = true;
            }
            else if (a.hasPathData() && !a.pathData->points.isEmpty())
            {
                originPos = a.pathData->points.first();
                originSet = true;
            }
        }
        parsed.append(a);
    }
    if (parsed.isEmpty())
    {
        return false;
    }
    if (!originSet)
    {
        originPos = QPointF(0, 0);
    }

    const QPointF delta = centerPos - originPos;
    const int startIdx = m_annotations.size();

    for (PdfAnnotation &a : parsed)
    {
        if (a.type == "note" || a.type == "image")
        {
            a.pos += delta;
        }
        else if (a.hasPathData())
        {
            for (QPointF &p : a.pathData->points)
            {
                p += delta;
            }
        }
        m_annotations.append(a);
    }
    QList<int> newIndices;
    for (int i = startIdx; i < m_annotations.size(); ++i)
    {
        newIndices.append(i);
    }
    setSelectedIndices(newIndices);
    pushHistory();
    emit annotationsChanged();
    return true;
}

// ========== 历史 ==========

void Annotation_Manager::pushHistory()
{
    if (m_historyIndex >= 0 && m_historyIndex < m_history.size() - 1)
    {
        m_history.remove(m_historyIndex + 1, m_history.size() - m_historyIndex - 1);
    }
    m_history.append(m_annotations);
    m_historyIndex = m_history.size() - 1;
    emit undoRedoChanged();
}
void Annotation_Manager::undo()
{
    if (canUndo())
    {
        --m_historyIndex;
        m_annotations = m_history.at(m_historyIndex);
        m_selectedAnnotationIndex = -1;
        m_selectedIndices.clear();
        emit selectionChanged(m_selectedIndices);
        emit annotationsChanged();
        emit undoRedoChanged();
    }
}
void Annotation_Manager::redo()
{
    if (canRedo())
    {
        ++m_historyIndex;
        m_annotations = m_history.at(m_historyIndex);
        m_selectedAnnotationIndex = -1;
        m_selectedIndices.clear();
        emit selectionChanged(m_selectedIndices);
        emit annotationsChanged();
        emit undoRedoChanged();
    }
}
bool Annotation_Manager::canUndo() const
{
    return m_historyIndex > 0;
}
bool Annotation_Manager::canRedo() const
{
    return m_historyIndex >= 0 && m_historyIndex < m_history.size() - 1;
}
void Annotation_Manager::clearHistory()
{
    m_history.clear();
    m_historyIndex = -1;

    // 记录当前状态作为基线, 使"撤销到初始状态"成为可能
    m_history.append(m_annotations);   // 此时 m_annotations 通常是空的
    m_historyIndex = 0;

    emit undoRedoChanged();
}

// ========== 文件 I/O ==========

bool Annotation_Manager::saveAnnotationsToFile(const QFileInfo &fileInfo) const
{
    QString jsonPath = fileInfo.absoluteFilePath();
    QFile file(jsonPath);
    if (!file.open(QIODevice::WriteOnly))
    {
        return false;
    }
    QJsonObject root;
    root["version"] = QString::fromLatin1(kJsonVersion);
    QJsonArray arr;
    for (const PdfAnnotation &ann : m_annotations)
    {
        arr.append(serializeOne(ann));
    }
    root["annotations"] = arr;
    QJsonDocument doc(root);
    if (file.write(doc.toJson()) == -1)
    {
        file.close();
        return false;
    }
    file.close();
    return true;
}
bool Annotation_Manager::loadAnnotationsFromFile(const QFileInfo &fileInfo)
{
    QString jsonPath = fileInfo.absoluteFilePath();
    QFile file(jsonPath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
    {
        return false;
    }
    QByteArray data = file.readAll();
    file.close();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    QJsonArray arr;
    if (doc.isArray())
    {
        // 老格式:顶层直接是标注数组(无 version、无 annotations 包裹)
        arr = doc.array();
    }
    else if (doc.isObject())
    {
        QJsonObject root = doc.object();
        QString version = root.value("version").toString();
        if (version.isEmpty())
        {
            version = QString::fromLatin1(kJsonVersion);   // 无 version 视为 0.0.1
        }
        arr = root.value("annotations").toArray();
    }
    else
    {
        return false;
    }

    QList<PdfAnnotation> loaded;
    for (const QJsonValue val : arr)
    {
        if (!val.isObject()) continue;
        PdfAnnotation ann;
        if (deserializeOne(val.toObject(), ann))
        {
            loaded.append(ann);
        }
    }
    setAnnotations(loaded);
    return true;
}

// ========== 绘制 ==========
void Annotation_Manager::drawAnnotations(QPainter &painter,
                                          int pageCount,
                                          const std::function<QPointF(int, const QPointF &)> &mapPagePointToViewport,
                                          const std::function<QRectF(int, const QRectF &)> &mapPageRectToViewport,
                                          qreal zoomFactor,
                                          const QRect &visibleViewportRect) const
{
    if (m_annotations.isEmpty() && m_currentPath.isEmpty())
    {
        return;
    }
    const bool clipEnabled = visibleViewportRect.isValid() && !visibleViewportRect.isEmpty();
    const QRect clipRect = clipEnabled ? visibleViewportRect : QRect();

    for (const PdfAnnotation &ann : m_annotations)
    {
        if (ann.page < 0 || ann.page >= pageCount)
        {
            continue;
        }
        if (ann.type == "note")
        {
            if (!ann.hasTextData())
            {
                continue;
            }
            QPointF centerVP = mapPagePointToViewport(ann.page, ann.pos);
            const QSizeF localSize(ann.textData->boxSize.width()  * zoomFactor * ann.scale,
                                   ann.textData->boxSize.height() * zoomFactor * ann.scale);
            const QRectF localRect(-localSize.width()  / 2.0,
                                   -localSize.height() / 2.0,
                                   localSize.width(), localSize.height());

            if (clipEnabled)
            {
                const QRectF approx(centerVP.x() - localSize.width(),
                                    centerVP.y() - localSize.height(),
                                    localSize.width()  * 2,
                                    localSize.height() * 2);
                if (!clipRect.intersects(approx.toAlignedRect()))
                {
                    continue;
                }
            }

            painter.save();
            painter.translate(centerVP);
            painter.rotate(-ann.rotation);
            painter.fillRect(localRect, ann.textData->bgColor);
            painter.setPen(Qt::black);
            painter.drawRect(localRect);

            QFont font = ann.textData->font;
            qreal fontSize = font.pointSizeF() * zoomFactor * ann.scale;
            if (fontSize <= 0)
            {
                fontSize = localRect.height() * 0.3;
            }
            font.setPointSizeF(fontSize);
            painter.setFont(font);
            painter.drawText(localRect, Qt::AlignCenter | Qt::TextWordWrap, ann.textData->note);
            painter.restore();
        }
        else if (ann.type == "image")
        {
            if (!ann.hasImageData())
            {
                continue;
            }
            QSizeF size = ann.imageData->size;
            if (size.isEmpty())
            {
                size = m_imageDefaultSize;
            }
            QPointF centerVP = mapPagePointToViewport(ann.page, ann.pos);
            const QSizeF localSize(size.width()  * zoomFactor * ann.scale,
                                   size.height() * zoomFactor * ann.scale);
            const QRectF localRect(-localSize.width()  / 2.0,
                                   -localSize.height() / 2.0,
                                   localSize.width(), localSize.height());

            if (clipEnabled)
            {
                const QRectF approx(centerVP.x() - localSize.width(),
                                    centerVP.y() - localSize.height(),
                                    localSize.width()  * 2,
                                    localSize.height() * 2);
                if (!clipRect.intersects(approx.toAlignedRect()))
                {
                    continue;
                }
            }

            painter.save();
            painter.translate(centerVP);
            painter.rotate(-ann.rotation);
            if (ann.imageData->imageLoaded && !ann.imageData->image.isNull())
            {
                painter.drawImage(localRect, ann.imageData->image);
            }
            else
            {
                painter.fillRect(localRect, QColor(200, 200, 200, 100));
                painter.setPen(Qt::gray);
                painter.drawRect(localRect);
                painter.drawText(localRect, Qt::AlignCenter, tr("图像未加载"));
            }
            painter.restore();
        }
        else
        {
            if (!ann.hasPathData())
            {
                continue;
            }
            QRectF pageBounds = ann.pageBoundingRect();
            QRectF viewBounds = mapPageRectToViewport(ann.page, pageBounds);
            if (clipEnabled && !clipRect.intersects(viewBounds.toAlignedRect()))
            {
                continue;
            }
            QPainterPath viewPath;
            bool first = true;
            for (const QPointF &pt : ann.pathData->points)
            {
                QPointF vp = mapPagePointToViewport(ann.page, pt);
                if (first)
                {
                    viewPath.moveTo(vp);
                    first = false;
                }
                else
                {
                    viewPath.lineTo(vp);
                }
            }
            QColor color = ann.color;
            if (ann.type == "highlight")
            {
                color.setAlpha(80);
            }
            QPen pen(color, ann.width * zoomFactor, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(pen);
            painter.drawPath(viewPath);
        }
    }
    if (!m_currentPath.isEmpty() && m_currentPathPage >= 0 && m_currentPathPage < pageCount)
    {
        QPainterPath tempPath;
        bool first = true;
        for (const QPointF &pt : m_currentPath)
        {
            QPointF vp = mapPagePointToViewport(m_currentPathPage, pt);
            if (first)
            {
                tempPath.moveTo(vp);
                first = false;
            }
            else
            {
                tempPath.lineTo(vp);
            }
        }
        QColor color = m_penColor;
        if (m_currentTool == AnnotationTool::HighlightPen)
        {
            color.setAlpha(80);
        }
        QPen pen(color, m_penWidth * zoomFactor, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);
        painter.drawPath(tempPath);
    }
}

// ========== 交互 ==========

void Annotation_Manager::beginInteraction(int page, const QPointF &pagePos)
{
    m_currentPath.clear();
    m_currentPathPage = -1;
    m_pathTransactionActive = false;
    switch (m_currentTool)
    {
    case AnnotationTool::Pan:
        break;
    case AnnotationTool::Select:
    {
        // Select 由 viewer 侧的 SelectionBox 处理,这里只保留单选移动的兼容
        int idx = findAnnotationAt(pagePos, page);
        if (idx >= 0)
        {
            setSelectedAnnotationIndex(idx);
            const PdfAnnotation &ann = m_annotations.at(idx);
            startMovingAnnotation(idx, ann.pos - pagePos);
        }
        else
        {
            setSelectedAnnotationIndex(-1);
        }
        break;
    }
    case AnnotationTool::HighlightPen:
    case AnnotationTool::FreehandLine:
    {
        m_currentPathPage = page;
        m_currentPath.append(pagePos);
        m_pathTransactionActive = true;
        break;
    }
    case AnnotationTool::TextNote:
    {
        emit textNoteRequested(page, pagePos);
        break;
    }
    case AnnotationTool::Image:
    {
        emit imageRequested(page, pagePos);
        break;
    }
    case AnnotationTool::Eraser:
    {
        int idx = findAnnotationAt(pagePos, page);
        if (idx >= 0)
        {
            removeAnnotationNoHistory(idx);
        }
        m_eraserSessionActive = true;
        break;
    }
    }
    emit annotationsChanged();
}
void Annotation_Manager::closeCurrentSubPath()
{
    if (m_currentPath.size() > 1 && m_currentPathPage >= 0)
    {
        optimizePath(m_currentPath);
        PdfAnnotation ann;
        ann.page = m_currentPathPage;
        ann.type = (m_currentTool == AnnotationTool::HighlightPen) ? "highlight" : "line";
        ann.color = m_penColor;
        ann.width = m_penWidth;
        ann.pathData = QSharedPointer<PathData>::create();
        ann.pathData->points = m_currentPath;
        m_annotations.append(ann);
    }
    m_currentPath.clear();
    m_currentPathPage = -1;
}
void Annotation_Manager::continueInteraction(int page, const QPointF &pagePos)
{
    switch (m_currentTool)
    {
    case AnnotationTool::HighlightPen:
    case AnnotationTool::FreehandLine:
    {
        if (m_currentPath.isEmpty())
        {
            return;
        }
        if (page != m_currentPathPage)
        {
            closeCurrentSubPath();
            m_currentPathPage = page;
            m_currentPath.append(pagePos);
            m_pathTransactionActive = true;
            emit annotationsChanged();
            return;
        }
        const qreal stepInPage = m_minPathStep;
        if (QLineF(m_currentPath.last(), pagePos).length() >= stepInPage)
        {
            m_currentPath.append(pagePos);
        }
        break;
    }
    case AnnotationTool::Select:
    {
        if (m_movingAnnotation && m_movingAnnotationIndex >= 0)
        {
            PdfAnnotation &ann = m_annotations[m_movingAnnotationIndex];
            ann.pos = pagePos + m_movingAnnotationOffset;
            emit annotationsChanged();
        }
        break;
    }
    case AnnotationTool::Eraser:
    {
        int idx = findAnnotationAt(pagePos, page);
        if (idx >= 0)
        {
            removeAnnotationNoHistory(idx);
        }
        break;
    }
    default:
        break;
    }
}
void Annotation_Manager::endInteraction()
{
    switch (m_currentTool)
    {
    case AnnotationTool::HighlightPen:
    case AnnotationTool::FreehandLine:
    {
        closeCurrentSubPath();
        if (m_pathTransactionActive)
        {
            m_pathTransactionActive = false;
            pushHistory();
        }
        break;
    }
    case AnnotationTool::Select:
    {
        if (m_movingAnnotation)
        {
            finishMovingAnnotation();
        }
        break;
    }
    case AnnotationTool::Eraser:
    {
        if (m_eraserSessionActive)
        {
            m_eraserSessionActive = false;
            pushHistory();
        }
        break;
    }
    default:
        break;
    }
    emit annotationsChanged();
}
void Annotation_Manager::cancelInteraction()
{
    m_currentPath.clear();
    m_currentPathPage = -1;
    m_pathTransactionActive = false;
    m_eraserSessionActive = false;
    if (m_movingAnnotation)
    {
        m_movingAnnotation = false;
        m_movingAnnotationIndex = -1;
    }
    emit annotationsChanged();
}
bool Annotation_Manager::isMovingAnnotation() const
{
    return m_movingAnnotation;
}
void Annotation_Manager::startMovingAnnotation(int index, const QPointF &offset)
{
    if (index >= 0 && index < m_annotations.size())
    {
        m_movingAnnotation = true;
        m_movingAnnotationIndex = index;
        m_movingAnnotationOffset = offset;
    }
}
void Annotation_Manager::moveAnnotationTo(const QPointF &newPos)
{
    if (m_movingAnnotation && m_movingAnnotationIndex >= 0)
    {
        m_annotations[m_movingAnnotationIndex].pos = newPos + m_movingAnnotationOffset;
        emit annotationsChanged();
    }
}
void Annotation_Manager::finishMovingAnnotation()
{
    if (m_movingAnnotation)
    {
        pushHistory();
        m_movingAnnotation = false;
        m_movingAnnotationIndex = -1;
        emit annotationsChanged();
    }
}
void Annotation_Manager::loadRemoteImage(int annotationIndex, const QString &url)
{
    if (annotationIndex < 0 || annotationIndex >= m_annotations.size())
    {
        return;
    }
    PdfAnnotation &ann = m_annotations[annotationIndex];
    if (ann.type != "image" || !ann.hasImageData())
    {
        return;
    }
    ann.imageData->imagePath = url;
    ann.imageData->imageLoaded = false;
    ann.imageData->image = QImage();
    emit annotationsChanged();
    ++m_networkRequestId;
    int requestId = m_networkRequestId;
    QPointer<Annotation_Manager> guard(this);
    QNetwork_Loader::instance()->get(QUrl(url), [guard, requestId, annotationIndex, this](const QByteArray &data, const QString &errorString)
    {
        if (!guard || requestId != m_networkRequestId)
        {
            return;
        }
        if (!errorString.isEmpty() || data.isEmpty())
        {
            emit annotationImageLoaded(annotationIndex, false);
            return;
        }
        applyRemoteImage(annotationIndex, data);
    });
}
void Annotation_Manager::applyRemoteImage(int annotationIndex, const QByteArray &data)
{
    if (annotationIndex < 0 || annotationIndex >= m_annotations.size())
    {
        return;
    }
    PdfAnnotation &ann = m_annotations[annotationIndex];
    if (ann.type != "image" || !ann.hasImageData())
    {
        return;
    }
    QImage img;
    if (!img.loadFromData(data))
    {
        emit annotationImageLoaded(annotationIndex, false);
        return;
    }
    ann.imageData->image = img;
    ann.imageData->imageLoaded = true;
    if (ann.imageData->size.isEmpty())
    {
        ann.imageData->size = img.size();
    }
    emit annotationImageLoaded(annotationIndex, true);
    emit annotationsChanged();
}
void Annotation_Manager::loadLocalImage(int annotationIndex, const QString &path)
{
    if (annotationIndex < 0 || annotationIndex >= m_annotations.size())
    {
        return;
    }
    PdfAnnotation &ann = m_annotations[annotationIndex];
    if (ann.type != "image" || !ann.hasImageData())
    {
        return;
    }
    ann.imageData->imagePath = path;
    ann.imageData->image.load(path);
    ann.imageData->imageLoaded = !ann.imageData->image.isNull();
    if (ann.imageData->imageLoaded && ann.imageData->size.isEmpty())
    {
        ann.imageData->size = ann.imageData->image.size();
    }
    emit annotationImageLoaded(annotationIndex, ann.imageData->imageLoaded);
    emit annotationsChanged();
}
void Annotation_Manager::optimizePath(QVector<QPointF> &path) const
{
    if (path.size() <= 2)
    {
        return;
    }
    QVector<QPointF> optimized;
    optimized.reserve(path.size());
    optimized.append(path.first());
    for (int i = 1; i < path.size() - 1; ++i)
    {
        const QPointF &prev = optimized.last();
        const QPointF &curr = path.at(i);
        const QPointF &next = path.at(i + 1);
        if (QLineF(prev, curr).length() < m_minPathStep || QLineF(curr, next).length() < m_minPathStep)
        {
            continue;
        }
        optimized.append(curr);
    }
    optimized.append(path.last());
    path = optimized;
}
