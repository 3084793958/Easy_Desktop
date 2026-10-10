#ifndef ANNOTATION_MANAGER_H
#define ANNOTATION_MANAGER_H

#include <QObject>
#include <QList>
#include <QSet>
#include <QColor>
#include <QPointF>
#include <QVector>
#include <QPainter>
#include <QRectF>
#include <QFont>
#include <QFileInfo>
#include <QImage>
#include <QSizeF>
#include <QSharedPointer>
#include <QTransform>
#include <QJsonObject>
#include <functional>

struct PathData
{
    QVector<QPointF> points;
};
struct TextData
{
    QString note;
    QColor bgColor = QColor(255, 255, 200);
    QFont font;
    QSizeF boxSize = QSizeF(100, 50);
};
struct ImageData
{
    QString imagePath;
    QImage image;
    bool imageLoaded = false;
    QSizeF size = QSizeF(100, 100);
};
struct PdfAnnotation
{
    int page = -1;
    QString type;
    QColor color;
    qreal width = 1.0;
    QPointF pos;
    qreal rotation = 0.0;
    qreal scale = 1.0;

    QSharedPointer<PathData> pathData;
    QSharedPointer<TextData> textData;
    QSharedPointer<ImageData> imageData;

    bool hasPathData() const;
    bool hasTextData() const;
    bool hasImageData() const;

    QRectF pageBoundingRect() const;
};
enum class AnnotationTool
{
    Pan,
    Select,
    HighlightPen,
    FreehandLine,
    TextNote,
    Image,
    Eraser
};
class Annotation_Manager : public QObject
{
    Q_OBJECT

public:
    explicit Annotation_Manager(QObject *parent = nullptr);
    ~Annotation_Manager() override;

    static const char *jsonVersion();

    const QList<PdfAnnotation> & annotations() const;
    void setAnnotations(const QList<PdfAnnotation> &anns);
    void setAnnotationsSilent(const QList<PdfAnnotation> &anns, bool emitSignal = false);
    int annotationCount() const;
    PdfAnnotation annotationAt(int index) const;
    int selectedAnnotationIndex() const;
    void setSelectedAnnotationIndex(int index);

    const QList<int> &selectedIndices() const;
    void setSelectedIndices(const QList<int> &indices);
    void clearSelection();
    void selectAll(int page);

    AnnotationTool currentTool() const;
    void setCurrentTool(AnnotationTool tool);

    QColor penColor() const;
    void setPenColor(const QColor &color);

    qreal penWidth() const;
    void setPenWidth(qreal width);

    QColor noteBgColor() const;
    void setNoteBgColor(const QColor &color);

    QFont noteFont() const;
    void setNoteFont(const QFont &font);

    QSizeF noteBoxSize() const;
    void setNoteBoxSize(const QSizeF &size);

    qreal minPathStep() const;
    void setMinPathStep(qreal step);

    QSizeF imageDefaultSize() const;
    void setImageDefaultSize(const QSizeF &size);

    void setAnnotationSize(int index, const QSizeF &size);
    void setAnnotationColor(int index, const QColor &color);
    void setAnnotationWidth(int index, const qreal &width);
    void setAnnotationBgColor(int index, const QColor &color);

    bool hasSelectedNote() const;
    QList<int> selectedNoteIndices() const;
    void setSelectedNotesFont(const QFont &font);
    void setSelectedNotesBgColor(const QColor &color);
    void setSelectedNotesBoxSize(const QSizeF &size);

    void addAnnotation(const PdfAnnotation& ann);
    void removeAnnotation(int index);
    void removeAnnotationNoHistory(int index);
    void updateAnnotation(int index, const PdfAnnotation& ann);
    void clearPageAnnotations(int page);
    void clearAllAnnotations();

    int findAnnotationAt(const QPointF &pagePos, int page,
                         const QString &typeFilter = QString(),
                         qreal zoomFactor = 1.0) const;

    // 选区
    QRectF selectionBoundingRect(int page) const;

    void translateSelection(const QPointF &pageDelta,
                            bool emitSignal = true,
                            bool aroundSelf = false);
    void scaleSelection(qreal sx, qreal sy, const QPointF &anchor,
                        bool emitSignal = true,
                        bool aroundSelf = false);
    void rotateSelection(qreal degreeDelta, const QPointF &anchor,
                         bool emitSignal = true,
                         bool aroundSelf = false);

    void deleteSelection();
    void duplicateSelection();

    // 剪贴板
    QByteArray selectionToJson() const;
    bool addAnnotationsFromJson(const QByteArray &data, int page, const QPointF &centerPos);

    void pushHistory();
    void undo();
    void redo();
    bool canUndo() const;
    bool canRedo() const;
    void clearHistory();

    bool saveAnnotationsToFile(const QFileInfo &fileInfo) const;
    bool loadAnnotationsFromFile(const QFileInfo &fileInfo);

    void drawAnnotations(QPainter &painter,
                         int pageCount,
                         const std::function<QPointF(int, const QPointF &)> &mapPagePointToViewport,
                         const std::function<QRectF(int, const QRectF &)> &mapPageRectToViewport,
                         qreal zoomFactor,
                         const QRect &visibleViewportRect = QRect()) const;

    void beginInteraction(int page, const QPointF &pagePos);
    void continueInteraction(int page, const QPointF &pagePos);
    void endInteraction();
    void cancelInteraction();

    bool isMovingAnnotation() const;
    void startMovingAnnotation(int index, const QPointF &offset);
    void moveAnnotationTo(const QPointF &newPos);
    void finishMovingAnnotation();

    void loadRemoteImage(int annotationIndex, const QString &url);
    void loadLocalImage(int annotationIndex, const QString &path);

signals:
    void annotationsChanged();
    void undoRedoChanged();
    void selectedAnnotationChanged(int index);
    void selectionChanged(const QList<int> &indices);
    void annotationImageLoaded(int index, bool success);

    void textNoteRequested(int page, const QPointF &pagePos);
    void imageRequested(int page, const QPointF &pagePos);

private:
    void optimizePath(QVector<QPointF> &path) const;
    void applyRemoteImage(int annotationIndex, const QByteArray &data);
    void closeCurrentSubPath();
    QRectF annotationPageRect(const PdfAnnotation &ann) const;

    static QJsonObject serializeOne(const PdfAnnotation &ann);
    static bool deserializeOne(const QJsonObject &obj, PdfAnnotation &out);
    static PdfAnnotation deepCopyAnnotation(const PdfAnnotation &src);

    QList<PdfAnnotation> m_annotations;
    QVector<QList<PdfAnnotation>> m_history;
    int m_historyIndex = -1;

    AnnotationTool m_currentTool = AnnotationTool::Pan;
    QColor m_penColor = Qt::yellow;
    qreal m_penWidth = 12.0;
    QColor m_noteBgColor = QColor(255, 255, 200);
    QFont m_noteFont;
    QSizeF m_noteBoxSize = QSizeF(200, 100);
    qreal m_minPathStep = 2.0;
    QSizeF m_imageDefaultSize = QSizeF(100, 100);

    QVector<QPointF> m_currentPath;
    int m_currentPathPage = -1;
    bool m_pathTransactionActive = false;

    bool m_movingAnnotation = false;
    int m_movingAnnotationIndex = -1;
    QPointF m_movingAnnotationOffset;

    int m_selectedAnnotationIndex = -1;
    QList<int> m_selectedIndices;

    bool m_eraserSessionActive = false;

    int m_networkRequestId = 0;
};

#endif // ANNOTATION_MANAGER_H
