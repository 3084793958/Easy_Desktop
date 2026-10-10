#ifndef QPDF_VIEWER_H
#define QPDF_VIEWER_H

#include <QWidget>
#include <QSettings>
#include <QMenu>
#include <functional>
#include "interfaces/file-preview/preview_file_interface.h"
#include "core/module/annotation/annotation_manager.h"
#include "core/module/annotation/annotationtool_manager.h"
#include "core/dialog/multilinetextinputdialog.h"
#include "backend/ipdf_backend.h"
#include "core/module/previewfile/viewport_dock.h"
#include "core/module/previewfile/viewer_bottom_bar.h"
#include "core/dialog/dock_bar_appearance_dialog.h"
#include "core/module/annotation/annotation_selection_box.h"

class Annotation_Overlay;

class QPdf_Viewer : public QWidget, public PdfViewer_Interface, public PdfViewer_Interface_V_0_0_2
{
    Q_OBJECT

public:
    explicit QPdf_Viewer(QWidget *parent = nullptr, std::function<int()> RenderingModeCombo_currentIndex_func = nullptr);
    ~QPdf_Viewer() override;

    void setFilePath(const QString &path) override;
    void clear() override;
    void goToPreviousPage() override;
    void goToNextPage() override;
    int  currentPage() const override;
    int  pageCount() const override;
    void resetZoom() override;

    void save(QSettings *settings, QString Token);
    void load(QSettings *settings, QString Token);

    QColor doc_bg_color      = QColor(255, 255, 255, 0);
    int    doc_radius        = 5;
    QColor viewport_bg_color = QColor(255, 255, 255, 0);
    int    viewport_radius   = 5;
    void update_appearance();

    void drawAnnotations(QPainter &painter);

    QAbstractScrollArea *get_QPdfView() const;
    void *get_QPdfDocument() const;
    void *get_PopplerDocument() const;
    QAbstractScrollArea *get_PopplerView() const;

    Annotation_Manager *annotationManager() const;
    AnnotationTool_Manager *toolBarManager() const;

signals:
    void currentPageChanged();
    void window_contextmenu(QPoint pos);
    void backendUnavailable(int rendererIndex);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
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
    void clearPageAnnotations();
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

    void onBottomRotationChanged(qreal deg);
    void onBottomRotationSliderPressed();
    void onBottomRotationSliderReleased();
    void onBottomPagesPerRowChanged(int n);
    void onBackendCurrentPageChanged();

private:
    IPdf_Backend *m_backend = nullptr;
    std::function<int()> RenderingModeCombo_currentIndex_func = nullptr;
    bool m_isQPdfBackend = false;
    bool m_isPopplerBackend = false;
    int m_currentRendererIndex = -1;
    QString m_currentFilePath;

    Annotation_Manager *m_annotationManager = nullptr;
    AnnotationTool_Manager *m_toolBarManager = nullptr;
    Annotation_Overlay *m_overlay = nullptr;
    MultiLineTextInputDialog *m_text_dialog = new MultiLineTextInputDialog(nullptr);

    ViewportDock *m_dock = nullptr;
    Viewer_Bottom_Bar *m_bottomBar = nullptr;

    QScrollBar *m_vScrollBar = nullptr;
    QScrollBar *m_hScrollBar = nullptr;

    bool m_panning = false;
    QPoint m_lastPanPoint;
    bool m_middlePanning = false;
    QPoint m_lastMiddlePanPoint;

    qreal m_viewRotation = 0.0;

    void initAnnotationManager();
    void createBackend(int rendererIndex);
    void destroyAnnotationComponents();
    void rebuildAnnotationComponents();
    void connectAnnotationManagerSignals();
    void connectToolBarSignals();
    void connectBottomBarSignals();
    void updateToolBarMargin();
    void updateViewportMargins();
    void updateLayoutGeometry();

    void attachScrollBarFilters(QAbstractScrollArea *area);
    void detachScrollBarFilters();

    void onTextNoteRequested(int page, const QPointF &pagePos);
    void onImageRequested(int page, const QPointF &pagePos);

    QMenu *menu = new QMenu(nullptr);
    QAction *m_actToggleBottomBar = new Trans_Action(tr("显示/隐藏状态栏"), "显示/隐藏状态栏", this->metaObject()->className(), this);

    QMenu *m_pdf_viewing_settings = new Trans_Menu(tr("PDF设置"), "PDF设置", this->metaObject()->className(), this);
    QMenu *m_pageOptions = new Trans_Menu(tr("页模式"), "页模式", this->metaObject()->className(), this);
    QAction *m_pageOptions_singlePage = new Trans_Action(tr("单页"), "单页", this->metaObject()->className(), this);
    QAction *m_pageOptions_doublePage = new Trans_Action(tr("双页"), "双页", this->metaObject()->className(), this);
    QAction *m_pageOptions_allPage = new Trans_Action(tr("全部横排"), "全部横排", this->metaObject()->className(), this);
    QAction *m_pageOptions_nPage = new Trans_Action(tr("n页"), "n页", this->metaObject()->className(), this);

    QAction *m_moveToPage = new Trans_Action(tr("移动到页"), "移动到页", this->metaObject()->className(), this);

    QMenu *m_appearanceSettings = new Trans_Menu(tr("外观设置"), "外观设置", this->metaObject()->className(), this);
    QAction *m_actSetAppearance = new Trans_Action(tr("设置视口外观"), "设置视口外观", this->metaObject()->className(), this);
    QAction *m_actSetToolBarAppearance   = new Trans_Action(tr("设置工具栏外观"), "设置工具栏外观", this->metaObject()->className(), this);
    QAction *m_actSetBottomBarAppearance = new Trans_Action(tr("设置状态栏外观"), "设置状态栏外观", this->metaObject()->className(), this);

    QAction *m_actWindowControl = new Trans_Action(tr("窗口控制菜单"), "窗口控制菜单", this->metaObject()->className(), this);
private:
    Annotation_SelectionBox m_selectionBox;
    QList<PdfAnnotation>    m_selectionSnapshot;
    bool m_selectionDragging = false;
    int  m_selectionDragPage = -1;
    bool m_selectionAltMode  = false;   // 拖拽期间的 Alt 状态(只读一次)

    void updateSelectionBoxFromManager(int page);
    void updateCursorForSelection(const QPointF &pagePos, int page);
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

#endif // QPDF_VIEWER_H
