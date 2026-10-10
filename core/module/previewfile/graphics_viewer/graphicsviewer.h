#ifndef GRAPHICSVIEWER_H
#define GRAPHICSVIEWER_H

#include "interfaces/file-preview/preview_file_interface.h"
#include <QGraphicsView>
#include <QMovie>
#include <QSettings>
#include <QMenu>
#include "core/dialog/multilinetextinputdialog.h"
#include "core/module/previewfile/viewport_dock.h"
#include "core/module/previewfile/viewer_bottom_bar.h"
#include "core/dialog/dock_bar_appearance_dialog.h"
#include "core/module/annotation/annotation_selection_box.h"
#include "core/module/annotation/annotation_manager.h"

class AnnotationTool_Manager;
class Annotation_Overlay;
class MultiLineTextInputDialog;

Q_DECLARE_METATYPE(QMenu*)
Q_DECLARE_METATYPE(QAction*)

class GraphicsViewer : public QGraphicsView, public GraphicsViewer_Interface
{
    Q_OBJECT
public:
    explicit GraphicsViewer(QWidget *parent = nullptr,
                            std::function<int()> m_RenderingModeCombo_currentIndex_func = nullptr,
                            std::function<void(int, QString)> m_emit_send_position_func = nullptr,
                            std::function<void(qint64, qint64)> m_set_media_dialog_using_func = nullptr,
                            std::function<QString()> m_current_filename_func = nullptr, const QList<QVariant> &actions = {},
                            std::function<void(QAction *)> *m_actions_callBack_ptr = nullptr);
    ~GraphicsViewer() override;

    void setImage(const QImage &image) override;
    void setPixmap(const QPixmap &pixmap) override;
    void setGif(const QFileInfo &info) override;
    void setGraphicsItem(QGraphicsItem *item) override;
    void clear() override;
    void resetZoom() override;
    QMovie *get_gif_movie() override;
    static double get_scaled(QSize image, QSize size);

    void save(QSettings *settings, const QString &token);
    void load(QSettings *settings, const QString &token);

    // 外观(由 viewer 负责读写)
    QColor doc_bg_color      = QColor(255, 255, 255, 0);
    int    doc_radius        = 5;
    QColor viewport_bg_color = QColor(255, 255, 255, 0);
    int    viewport_radius   = 5;
    void update_appearance();

    void drawAnnotations(QPainter &painter);

    Annotation_Manager *annotationManager() const;
    AnnotationTool_Manager *toolBarManager() const;
signals:
    void window_contextmenu(QPoint pos);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;

private slots:
    void zoomIn();
    void zoomOut();
    void zoomReset();
    void choosePenColor();
    void choosePenWidth();
    void chooseNoteBgColor();
    void chooseNoteFont();
    void chooseNoteBoxSize();
    void chooseMinStep();
    void editSelectedNote();
    void clearAllAnnotations();
    void loadAnnotations();
    void saveAnnotations();
    void load_user_Annotations();
    void save_user_Annotations();
    void toggleToolBarVisible();
    void chooseToolBarAppearance();
    void chooseBottomBarAppearance();
    void chooseAppearance();
    void onAnnotationImageLoaded(int index, bool success);
    void onGraphicsItemSizeChanged(const QSizeF &size);
    void onBottomRotationChanged(qreal deg);

private:
    QGraphicsScene *m_scene = new QGraphicsScene(this);
    QGraphicsPixmapItem *m_item = nullptr;
    QPointF m_lastPanPoint = QPointF(0, 0);
    bool m_panning = false;
    qreal m_currentScale = 0.5;
    qreal m_viewRotation = 0.0;
    std::function<int()> RenderingModeCombo_currentIndex_func = nullptr;
    std::function<void(int, QString)> emit_send_position_func = nullptr;
    std::function<void(qint64, qint64)> set_media_dialog_using_func = nullptr;
    std::function<QString()> current_filename_func = nullptr;
    std::function<void(QAction *)> *actions_callBack_ptr = nullptr;

    QMovie *gif_movie = new QMovie(this);
    QSize m_originalSize = QSize();

    Annotation_Manager *m_annotationManager = nullptr;
    AnnotationTool_Manager *m_toolBarManager = nullptr;
    Annotation_Overlay *m_overlay = nullptr;
    MultiLineTextInputDialog *m_text_dialog = new MultiLineTextInputDialog(nullptr);
    QMenu *m_menu = new QMenu(nullptr);
    QAction *m_actToggleBottomBar = new Trans_Action(tr("显示/隐藏状态栏"), "显示/隐藏状态栏", this->metaObject()->className(), this);

    QMenu *m_appearanceSettings = new Trans_Menu(tr("外观设置"), "外观设置", this->metaObject()->className(), nullptr);
    QAction *m_actSetAppearance = new Trans_Action(tr("设置视口外观"), "设置视口外观", this->metaObject()->className(), this);
    QAction *m_actSetToolBarAppearance   = new Trans_Action(tr("设置工具栏外观"), "设置工具栏外观", this->metaObject()->className(), this);
    QAction *m_actSetBottomBarAppearance = new Trans_Action(tr("设置状态栏外观"), "设置状态栏外观", this->metaObject()->className(), this);

    QAction *m_actWindowControl = new Trans_Action(tr("窗口控制菜单"), "窗口控制菜单", this->metaObject()->className(), this);


    ViewportDock *m_dock = nullptr;
    Viewer_Bottom_Bar *m_bottomBar = nullptr;

    void setupAnnotationManagers();
    void updateToolBarMargin();
    void onTextNoteRequested(const QPointF &scenePos);
    void onImageRequested(const QPointF &scenePos);
    QPointF mapScenePointToViewport(const QPointF &scenePt) const;
    QRectF mapSceneRectToViewport(const QRectF &sceneRect) const;
    QPointF mapViewportToScene(const QPoint &pos) const;
    void applyViewTransform();
private:
    Annotation_SelectionBox m_selectionBox;
    QList<PdfAnnotation> m_selectionSnapshot;
    bool m_selectionDragging = false;
    bool m_selectionAltMode  = false;
    void updateSelectionBoxFromManager();
    void updateCursorForSelection(const QPointF &scenePos);
    void applySelectionDrag();
private:
    bool   m_rubberBanding = false;
    QPoint m_rubberBandStartVP;
    QPoint m_rubberBandCurrentVP;

    void rubberBandSelect();
    bool   m_potentialModeSwitch = false;
    QPoint m_pressPos;

    QTimer *m_modeSwitchTimer = nullptr;
    qint64  m_lastPressTimeMs = 0;
    QPoint  m_lastPressPos;
};

#endif // GRAPHICSVIEWER_H
