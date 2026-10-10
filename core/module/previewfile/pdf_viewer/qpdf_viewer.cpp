#include "qpdf_viewer.h"
#include "core/module/annotation/annotation_overlay.h"
#include "backend/qpdf_backend.h"
#include "backend/poppler_backend.h"
#include "core/dialog/viewer_appearance_dialog.h"

#include <QWheelEvent>
#include <QScrollBar>
#include <QPainter>
#include <QPainterPath>
#include <QColorDialog>
#include <QMessageBox>
#include <QFile>
#include <QContextMenuEvent>
#include <QResizeEvent>
#include <QApplication>
#include <QToolTip>
#include <QFileInfo>
#include <QTimer>
#include <QScreen>
#include <QAbstractScrollArea>
#include "core/tools/style/styleupdate_sender.h"
#include "core/dialog/double_font_dialog.h"
#include "core/dialog/single_double_dialog.h"
#include "core/dialog/two_double_dialog.h"
#include "core/dialog/local_or_remote_image_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "core/tools/my_x11_libs.h"
#include <QFileDialog>
#include <QClipboard>
#include <QMimeData>

QPdf_Viewer::QPdf_Viewer(QWidget *parent, std::function<int()> m_RenderingModeCombo_currentIndex_func)
    : QWidget(parent)
    , RenderingModeCombo_currentIndex_func(m_RenderingModeCombo_currentIndex_func)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);

    m_dock = new ViewportDock(this, this);
    m_bottomBar = new Viewer_Bottom_Bar(this);
    m_bottomBar->setShowPageControls(true);

    initAnnotationManager();

    int rendererIndex = 0;
    if (RenderingModeCombo_currentIndex_func)
    {
        rendererIndex = RenderingModeCombo_currentIndex_func();
    }
    createBackend(rendererIndex);

    if (m_toolBarManager != nullptr && m_toolBarManager->container() != nullptr)
    {
        m_dock->addToViewPort(m_toolBarManager->container(), ViewportDock::Edge::Top);
    }
    if (m_bottomBar != nullptr)
    {
        m_dock->addToViewPort(m_bottomBar, ViewportDock::Edge::Bottom);
        connectBottomBarSignals();
    }

    connect(StyleUpdate_Sender::instance(), &StyleUpdate_Sender::StyleUpdate_sig, this, [this]()
    {
        if (m_toolBarManager != nullptr)
        {
            m_toolBarManager->updateToolBarStyle();
        }
        if (m_bottomBar != nullptr)
        {
            m_bottomBar->update_stylesheet();
        }
    });
    update_appearance();
    updateLayoutGeometry();

    m_modeSwitchTimer = new QTimer(this);
    m_modeSwitchTimer->setSingleShot(true);
    m_modeSwitchTimer->setInterval(250);
    connect(m_modeSwitchTimer, &QTimer::timeout, this, [this]()
    {
        m_selectionBox.cycleScaleRotateMode();
        if (m_backend && m_backend->viewport())
        {
            m_backend->viewport()->update();
        }
    });


    m_pageOptions_singlePage->setCheckable(true);
    m_pageOptions_doublePage->setCheckable(true);
    m_pageOptions_allPage->setCheckable(true);
    m_pageOptions_nPage->setCheckable(true);

    QActionGroup *pageOptionGroup = new QActionGroup(this);
    pageOptionGroup->setExclusive(true);
    pageOptionGroup->addAction(m_pageOptions_singlePage);
    pageOptionGroup->addAction(m_pageOptions_doublePage);
    pageOptionGroup->addAction(m_pageOptions_allPage);
    pageOptionGroup->addAction(m_pageOptions_nPage);
    m_pageOptions_singlePage->setChecked(true);

    m_pageOptions->addAction(m_pageOptions_singlePage);
    m_pageOptions->addAction(m_pageOptions_doublePage);
    m_pageOptions->addAction(m_pageOptions_allPage);
    m_pageOptions->addAction(m_pageOptions_nPage);

    m_pdf_viewing_settings->addMenu(m_pageOptions);
    m_pdf_viewing_settings->addAction(m_moveToPage);

    m_appearanceSettings->addAction(m_actSetAppearance);
    m_appearanceSettings->addAction(m_actSetToolBarAppearance);
    m_appearanceSettings->addAction(m_actSetBottomBarAppearance);
}
QPdf_Viewer::~QPdf_Viewer()
{
    detachScrollBarFilters();
    clear();

    // 先拆 overlay
    if (m_overlay)
    {
        delete m_overlay;
        m_overlay = nullptr;
    }
    // 从 dock 移除 toolbar container,再删 manager
    if (m_toolBarManager)
    {
        QWidget *oldContainer = m_toolBarManager->container();
        if (m_dock != nullptr && oldContainer != nullptr)
        {
            m_dock->removeFromViewPort(oldContainer);
        }
        delete m_toolBarManager;
        m_toolBarManager = nullptr;
        if (oldContainer != nullptr)
        {
            oldContainer->setParent(nullptr);
            oldContainer->deleteLater();
        }
    }

    if (m_backend)
    {
        delete m_backend;
        m_backend = nullptr;
    }
    if (m_text_dialog)
    {
        m_text_dialog->deleteLater();
        m_text_dialog = nullptr;
    }
    if (menu)
    {
        menu->deleteLater();
        menu = nullptr;
    }
    if (m_bottomBar)
    {
        delete m_bottomBar;
        m_bottomBar = nullptr;
    }
    if (m_dock)
    {
        delete m_dock;
        m_dock = nullptr;
    }
}
void QPdf_Viewer::initAnnotationManager()
{
    m_annotationManager = new Annotation_Manager(this);
    connectAnnotationManagerSignals();
}
void QPdf_Viewer::createBackend(int rendererIndex)
{
    detachScrollBarFilters();
    destroyAnnotationComponents();

    if (m_backend)
    {
        QWidget *oldWidget = m_backend->widget();
        if (oldWidget)
        {
            oldWidget->setParent(nullptr);
            oldWidget->deleteLater();
        }
        delete m_backend;
        m_backend = nullptr;
    }

    m_isQPdfBackend = false;
    m_isPopplerBackend = false;
    m_currentRendererIndex = rendererIndex;

    if (rendererIndex == 0)
    {
        QPdf_Backend *qpdfBackend = new QPdf_Backend(this);
        if (!qpdfBackend->widget())
        {
            delete qpdfBackend;
            emit backendUnavailable(rendererIndex);
            return;
        }
        m_backend = qpdfBackend;
        m_isQPdfBackend = true;
    }
    else if (rendererIndex == 1)
    {
        Poppler_Backend *popplerBackend = new Poppler_Backend(this);
        if (!popplerBackend->widget())
        {
            delete popplerBackend;
            emit backendUnavailable(rendererIndex);
            return;
        }
        m_backend = popplerBackend;
        m_isPopplerBackend = true;
    }
    else
    {
        emit backendUnavailable(rendererIndex);
        return;
    }

    connect(m_backend, &IPdf_Backend::currentPageChanged, this, &QPdf_Viewer::onBackendCurrentPageChanged);

    if (m_backend->widget())
    {
        m_backend->widget()->setParent(this);
        m_backend->widget()->show();
        m_backend->widget()->lower();

        if (m_backend->viewport())
        {
            m_backend->viewport()->installEventFilter(this);
        }

        if (auto *area = qobject_cast<QAbstractScrollArea *>(m_backend->widget()))
        {
            attachScrollBarFilters(area);
        }
    }

    rebuildAnnotationComponents();
    updateLayoutGeometry();
}
void QPdf_Viewer::destroyAnnotationComponents()
{
    menu->clear();
    QWidget *viewport = m_backend ? m_backend->viewport() : nullptr;
    if (viewport)
    {
        viewport->setContentsMargins(0, 0, 0, 0);
    }

    // 只销毁 overlay;toolBarManager 长期保留,样式和停靠边不丢
    if (m_overlay)
    {
        delete m_overlay;
        m_overlay = nullptr;
    }
}
void QPdf_Viewer::rebuildAnnotationComponents()
{
    QWidget *viewport = m_backend ? m_backend->viewport() : nullptr;

    // 首次创建 toolBarManager;以后切换后端复用
    if (m_toolBarManager == nullptr)
    {
        m_toolBarManager = new AnnotationTool_Manager(this, m_annotationManager, this);
        connectToolBarSignals();
        if (m_dock != nullptr && m_toolBarManager->container() != nullptr)
        {
            m_dock->addToViewPort(m_toolBarManager->container(), ViewportDock::Edge::Top);
        }
    }

    // overlay 需要挂到新 viewport
    if (m_overlay == nullptr && viewport != nullptr)
    {
        m_overlay = new Annotation_Overlay(viewport);
        m_overlay->setDrawFunction([this](QPainter &painter)
        {
            drawAnnotations(painter);
        });
        m_overlay->setGeometry(0, 0, viewport->width(), viewport->height());
        m_overlay->show();
    }

    menu->clear();
    if (m_toolBarManager)
    {
        m_toolBarManager->AddActions_ToMenu(menu, nullptr);
    }
    menu->addAction(m_actToggleBottomBar);

    menu->addSeparator();
    menu->addMenu(m_pdf_viewing_settings);
    menu->addMenu(m_appearanceSettings);
    menu->addSeparator();
    menu->addAction(m_actWindowControl);
}
void QPdf_Viewer::connectAnnotationManagerSignals()
{
    connect(m_annotationManager, &Annotation_Manager::annotationsChanged, this, [this]()
    {
        if (m_overlay)
        {
            m_overlay->update();
        }
    });
    connect(m_annotationManager, &Annotation_Manager::undoRedoChanged, this, [this]()
    {
        if (m_toolBarManager)
        {
            m_toolBarManager->updateUndoRedo(m_annotationManager->canUndo(), m_annotationManager->canRedo());
        }
    });
    connect(m_annotationManager, &Annotation_Manager::annotationImageLoaded, this, &QPdf_Viewer::onAnnotationImageLoaded);
    connect(m_annotationManager, &Annotation_Manager::textNoteRequested, this, &QPdf_Viewer::onTextNoteRequested);
    connect(m_annotationManager, &Annotation_Manager::imageRequested, this, &QPdf_Viewer::onImageRequested);
}
void QPdf_Viewer::connectToolBarSignals()
{
    if (!m_toolBarManager)
    {
        return;
    }
    connect(m_toolBarManager, &AnnotationTool_Manager::toolChanged, m_annotationManager, &Annotation_Manager::setCurrentTool);
    connect(m_toolBarManager, &AnnotationTool_Manager::colorChangeRequested, this, &QPdf_Viewer::choosePenColor);
    connect(m_toolBarManager, &AnnotationTool_Manager::widthChangeRequested, this, &QPdf_Viewer::choosePenWidth);
    connect(m_toolBarManager, &AnnotationTool_Manager::zoomInRequested, this, &QPdf_Viewer::zoomIn);
    connect(m_toolBarManager, &AnnotationTool_Manager::zoomOutRequested, this, &QPdf_Viewer::zoomOut);
    connect(m_toolBarManager, &AnnotationTool_Manager::zoomResetRequested, this, &QPdf_Viewer::zoomReset);
    connect(m_toolBarManager, &AnnotationTool_Manager::undoRequested, m_annotationManager, &Annotation_Manager::undo);
    connect(m_toolBarManager, &AnnotationTool_Manager::redoRequested, m_annotationManager, &Annotation_Manager::redo);
    connect(m_toolBarManager, &AnnotationTool_Manager::clearHistoryRequested, m_annotationManager, &Annotation_Manager::clearHistory);
    connect(m_toolBarManager, &AnnotationTool_Manager::editNoteRequested, this, &QPdf_Viewer::editSelectedNote);
    connect(m_toolBarManager, &AnnotationTool_Manager::noteBgColorChangeRequested, this, &QPdf_Viewer::chooseNoteBgColor);
    connect(m_toolBarManager, &AnnotationTool_Manager::noteFontChangeRequested, this, &QPdf_Viewer::chooseNoteFont);
    connect(m_toolBarManager, &AnnotationTool_Manager::noteBoxSizeChangeRequested, this, &QPdf_Viewer::chooseNoteBoxSize);
    connect(m_toolBarManager, &AnnotationTool_Manager::minStepChangeRequested, this, &QPdf_Viewer::chooseMinStep);
    connect(m_toolBarManager, &AnnotationTool_Manager::clearPageRequested, this, &QPdf_Viewer::clearPageAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::clearAllRequested, this, &QPdf_Viewer::clearAllAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::saveAnnotationsRequested, this, &QPdf_Viewer::saveAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::loadAnnotationsRequested, this, &QPdf_Viewer::loadAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::save_user_AnnotationsRequested, this, &QPdf_Viewer::save_user_Annotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::load_user_AnnotationsRequested, this, &QPdf_Viewer::load_user_Annotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::toggleToolBarRequested, this, &QPdf_Viewer::toggleToolBarVisible);
}
void QPdf_Viewer::connectBottomBarSignals()
{
    if (m_bottomBar == nullptr)
    {
        return;
    }
    connect(m_bottomBar, &Viewer_Bottom_Bar::rotationChanged, this, &QPdf_Viewer::onBottomRotationChanged);
    connect(m_bottomBar, &Viewer_Bottom_Bar::rotationSliderPressed, this, &QPdf_Viewer::onBottomRotationSliderPressed);
    connect(m_bottomBar, &Viewer_Bottom_Bar::rotationSliderReleased, this, &QPdf_Viewer::onBottomRotationSliderReleased);
    connect(m_bottomBar, &Viewer_Bottom_Bar::pagesPerRowChanged, this, &QPdf_Viewer::onBottomPagesPerRowChanged);
    connect(m_bottomBar, &Viewer_Bottom_Bar::pageJumpRequested, this, [this](int page)
    {
        if (m_backend != nullptr)
        {
            m_backend->setCurrentPage(page - 1);
        }
    });
}
void QPdf_Viewer::updateLayoutGeometry()
{
    int top = 0;
    int bottom = 0;
    int left = 0;
    int right = 0;

    if (m_dock != nullptr)
    {
        if (m_toolBarManager != nullptr && m_toolBarManager->isVisible()
            && m_toolBarManager->container() != nullptr)
        {
            const ViewportDock::Edge e = m_dock->dockEdge(m_toolBarManager->container());
            const QSize s = m_toolBarManager->container()->size();
            if (e == ViewportDock::Edge::Top)
            {
                top += s.height();
            }
            else if (e == ViewportDock::Edge::Bottom)
            {
                bottom += s.height();
            }
            else if (e == ViewportDock::Edge::Left)
            {
                left += s.width();
            }
            else
            {
                right += s.width();
            }
        }
        if (m_bottomBar != nullptr && m_bottomBar->isVisible())
        {
            const ViewportDock::Edge e = m_dock->dockEdge(m_bottomBar);
            const QSize s = m_bottomBar->size();
            if (e == ViewportDock::Edge::Top)
            {
                top += s.height();
            }
            else if (e == ViewportDock::Edge::Bottom)
            {
                bottom += s.height();
            }
            else if (e == ViewportDock::Edge::Left)
            {
                left += s.width();
            }
            else
            {
                right += s.width();
            }
        }
    }

    if (m_backend != nullptr && m_backend->widget() != nullptr)
    {
        const int w = qMax(0, width() - left - right);
        const int h = qMax(0, height() - top - bottom);
        m_backend->widget()->setGeometry(left, top, w, h);
    }

    QWidget *vp = m_backend ? m_backend->viewport() : nullptr;
    if (m_overlay && vp)
    {
        m_overlay->setGeometry(0, 0, vp->width(), vp->height());
        m_overlay->update();
    }
    update();
}
void QPdf_Viewer::setFilePath(const QString &path)
{
    clear();
    if (path.isEmpty())
    {
        return;
    }

    int rendererIndex = 0;
    if (RenderingModeCombo_currentIndex_func)
    {
        rendererIndex = RenderingModeCombo_currentIndex_func();
    }
    if (!m_backend || rendererIndex != m_backend->getRenderIndex())
    {
        createBackend(rendererIndex);
    }

    if (!m_backend)
    {
        return;
    }
    if (!m_backend->load(path))
    {
        return;
    }
    m_currentFilePath = path;

    QFileInfo pdfInfo(path);
    QFileInfo annotationFile(pdfInfo.absolutePath() + "/" + pdfInfo.completeBaseName() + ".annotations.json");
    if (annotationFile.exists())
    {
        m_annotationManager->loadAnnotationsFromFile(annotationFile);
    }

    if (m_bottomBar != nullptr)
    {
        m_bottomBar->setPageCount(m_backend->pageCount());
        m_bottomBar->setCurrentPage(m_backend->currentPage() + 1);
        m_bottomBar->setPagesPerRow(m_backend->pagesPerRow());
        m_bottomBar->setRotationSlider(m_viewRotation);
    }
    if (m_backend != nullptr)
    {
        m_backend->setViewRotation(m_viewRotation);
    }

    QTimer::singleShot(0, this, [this]()
    {
        if (!m_backend)
        {
            return;
        }
        resetZoom();
        updateLayoutGeometry();
    });
    updateLayoutGeometry();
}
void QPdf_Viewer::clear()
{
    m_annotationManager->clearAllAnnotations();
    m_annotationManager->clearHistory();
    if (m_backend)
    {
        m_backend->clear();
    }
    m_currentFilePath.clear();
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->setPageCount(0);
        m_bottomBar->setCurrentPage(0);
    }
}
void QPdf_Viewer::goToPreviousPage()
{
    if (!m_backend)
    {
        return;
    }
    int cur = m_backend->currentPage();
    if (cur > 0)
    {
        m_backend->setCurrentPage(cur - 1);
    }
}
void QPdf_Viewer::goToNextPage()
{
    if (!m_backend)
    {
        return;
    }
    int cur = m_backend->currentPage();
    if (cur < m_backend->pageCount() - 1)
    {
        m_backend->setCurrentPage(cur + 1);
    }
}
int QPdf_Viewer::currentPage() const
{
    return m_backend ? m_backend->currentPage() : 0;
}
int QPdf_Viewer::pageCount() const
{
    return m_backend ? m_backend->pageCount() : 0;
}
void QPdf_Viewer::resetZoom()
{
    if (m_backend)
    {
        m_backend->resetZoom();
    }
}
void QPdf_Viewer::zoomIn()
{
    if (!m_backend)
    {
        return;
    }
    qreal curZoom = m_backend->zoomFactor();
    qreal newZoom = curZoom * 1.2;
    newZoom = qBound(0.01, newZoom, 100.0);
    m_backend->setZoomFactor(newZoom);
    updateLayoutGeometry();
}
void QPdf_Viewer::zoomOut()
{
    if (!m_backend)
    {
        return;
    }
    qreal curZoom = m_backend->zoomFactor();
    qreal newZoom = curZoom / 1.2;
    newZoom = qBound(0.01, newZoom, 100.0);
    m_backend->setZoomFactor(newZoom);
    updateLayoutGeometry();
}
void QPdf_Viewer::zoomReset()
{
    resetZoom();
}
void QPdf_Viewer::drawAnnotations(QPainter &painter)
{
    if (!m_backend || m_backend->pageCount() == 0)
    {
        return;
    }

    auto mapPagePointFunc = [this](int page, const QPointF &pt) -> QPointF
    {
        return m_backend->mapPagePointToViewport(page, pt);
    };
    auto mapPageRectFunc = [this](int page, const QRectF &rect) -> QRectF
    {
        return m_backend->mapPageRectToViewport(page, rect);
    };

    const QRect visibleRect = m_overlay ? m_overlay->rect() : QRect();
    m_annotationManager->drawAnnotations(painter,
                                         m_backend->pageCount(),
                                         mapPagePointFunc,
                                         mapPageRectFunc,
                                         m_backend->zoomFactor(),
                                         visibleRect);

    if (!m_annotationManager->selectedIndices().isEmpty() && m_backend)
    {
        // 取第一个选中标注所在页
        int firstIdx = m_annotationManager->selectedIndices().first();
        if (firstIdx >= 0 && firstIdx < m_annotationManager->annotationCount())
        {
            const int page = m_annotationManager->annotationAt(firstIdx).page;
            const QRectF pageBounds = m_annotationManager->selectionBoundingRect(page);
            m_selectionBox.setBounds(pageBounds);

            auto mapFn = [this, page](const QPointF &p) -> QPointF
            {
                return m_backend->mapPagePointToViewport(page, p);
            };
            m_selectionBox.paint(painter, mapFn);
        }
    }

    if (m_rubberBanding)
    {
        const QRect bandRect = QRect(m_rubberBandStartVP, m_rubberBandCurrentVP).normalized();
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        QPen pen(QColor(0, 150, 255), 1, Qt::DashLine);
        painter.setPen(pen);
        painter.setBrush(QColor(0, 150, 255, 30));
        painter.drawRect(bandRect);
        painter.restore();
    }
}
void QPdf_Viewer::update_appearance()
{
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->update_stylesheet();
    }
    if (m_toolBarManager != nullptr)
    {
        m_toolBarManager->updateToolBarStyle();
    }
    update();
}
void QPdf_Viewer::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QRect contentRect = rect();
    if (m_backend != nullptr && m_backend->widget() != nullptr && m_backend->widget()->isVisible())
    {
        contentRect = m_backend->widget()->geometry();
    }

    if (viewport_bg_color.alpha() > 0)
    {
        QPainterPath vpPath;
        vpPath.addRoundedRect(QRectF(contentRect), viewport_radius, viewport_radius);
        painter.fillPath(vpPath, viewport_bg_color);
    }

    if (doc_bg_color.alpha() > 0 && m_backend != nullptr && m_backend->widget() != nullptr)
    {
        QWidget *bw = m_backend->widget();
        const QPoint offset = bw->mapTo(this, QPoint(0, 0));
        const int n = m_backend->pageCount();
        for (int i = 0; i < n; ++i)
        {
            const QSizeF ps = m_backend->pageSize(i);
            if (ps.width() <= 0 || ps.height() <= 0)
            {
                continue;
            }
            QRectF pageView = m_backend->mapPageRectToViewport(i, QRectF(QPointF(0, 0), ps));
            if (pageView.isEmpty())
            {
                continue;
            }
            pageView.translate(offset);
            QPainterPath pagePath;
            pagePath.addRoundedRect(pageView, doc_radius, doc_radius);
            painter.fillPath(pagePath, doc_bg_color);
        }
    }
}
void QPdf_Viewer::choosePenColor()
{
    int currentIndex = m_annotationManager->selectedAnnotationIndex();
    QColor color = QColorDialog::getColor(m_annotationManager->penColor(), nullptr, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_annotationManager->setPenColor(color);
        m_annotationManager->setAnnotationColor(currentIndex, color);
    }
}
void QPdf_Viewer::choosePenWidth()
{
    int currentIndex = m_annotationManager->selectedAnnotationIndex();
    Single_Double_Dialog::showDialog(nullptr, {"设置大小", "设置笔刷大小", "笔刷大小(像素):", staticMetaObject.className()},
                                     {tr("设置大小"), tr("设置笔刷大小"), tr("笔刷大小(像素):")},
    {1.0, m_annotationManager->penWidth(), 1, 100.0}, [this, currentIndex](qreal width)
    {
        m_annotationManager->setPenWidth(width);
        m_annotationManager->setAnnotationWidth(currentIndex, width);
    }, nullptr);
}
void QPdf_Viewer::chooseNoteFont()
{
    const QList<int> noteIndices = m_annotationManager->selectedNoteIndices();

    QFont currentFont = m_annotationManager->noteFont();
    if (!noteIndices.isEmpty())
    {
        currentFont = m_annotationManager->annotationAt(noteIndices.first()).textData->font;
    }

    Double_Font_Dialog::showDialog(nullptr, currentFont, [this, noteIndices](QFont font)
    {
        // 无论有无选中,都更新默认值
        m_annotationManager->setNoteFont(font);
        // 有选中 note 时,一并应用到选中项
        if (!noteIndices.isEmpty())
        {
            m_annotationManager->setSelectedNotesFont(font);
        }
    }, nullptr);
}
void QPdf_Viewer::chooseNoteBgColor()
{
    const QList<int> noteIndices = m_annotationManager->selectedNoteIndices();

    QColor currentColor = m_annotationManager->noteBgColor();
    if (!noteIndices.isEmpty())
    {
        currentColor = m_annotationManager->annotationAt(noteIndices.first()).textData->bgColor;
    }

    QColor color = QColorDialog::getColor(currentColor, nullptr, tr("选择注释背景色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_annotationManager->setNoteBgColor(color);
        if (!noteIndices.isEmpty())
        {
            m_annotationManager->setSelectedNotesBgColor(color);
        }
    }
}
void QPdf_Viewer::chooseNoteBoxSize()
{
    const QList<int> noteIndices = m_annotationManager->selectedNoteIndices();

    QSizeF currentSize = m_annotationManager->noteBoxSize();
    if (!noteIndices.isEmpty())
    {
        currentSize = m_annotationManager->annotationAt(noteIndices.first()).textData->boxSize;
    }

    Two_Double_Dialog::showDialog(nullptr, {"设置注释框大小", "设置注释框大小", "宽度", "高度", staticMetaObject.className()},
                                  {tr("设置注释框大小"), tr("设置注释框大小"), tr("宽度"), tr("高度")},
                                  {1.0, currentSize.width(), 1.0, 10000.0},
                                  {1.0, currentSize.height(), 1.0, 10000.0},
                                  [this, noteIndices](double new_width, double new_height)
    {
        const QSizeF newSize(new_width, new_height);
        m_annotationManager->setNoteBoxSize(newSize);
        if (!noteIndices.isEmpty())
        {
            m_annotationManager->setSelectedNotesBoxSize(newSize);
        }
    }, nullptr);
}
void QPdf_Viewer::chooseMinStep()
{
    Single_Double_Dialog::showDialog(nullptr, {"设置长度", "设置最小路径长度", "最小路径长度(像素):", staticMetaObject.className()},
                                     {tr("设置长度"), tr("设置最小路径长度"), tr("最小路径长度(像素):")},
    {0.0, m_annotationManager->minPathStep(), 1, 10240.0}, [this](qreal width)
    {
        m_annotationManager->setMinPathStep(width);
    }, nullptr);
}
void QPdf_Viewer::editSelectedNote()
{
    int idx = m_annotationManager->selectedAnnotationIndex();
    if (idx < 0 || idx >= m_annotationManager->annotationCount())
    {
        return;
    }
    PdfAnnotation ann = m_annotationManager->annotationAt(idx);
    if (ann.type != "note" || !ann.hasTextData())
    {
        return;
    }

    if (m_text_dialog)
    {
        m_text_dialog->Setup(
            {"获取文字", "输入文字", staticMetaObject.className()},
            {tr("获取文字"), tr("输入文字")},
            ann.textData->note,
            [this, idx, ann]() mutable
            {
                QString newText = m_text_dialog->getText();
                if (!newText.isEmpty())
                {
                    ann.textData->note = newText;
                    m_annotationManager->updateAnnotation(idx, ann);
                }
            },
            nullptr,
            true,
            ann.textData->font
        );
    }
}
void QPdf_Viewer::clearPageAnnotations()
{
    int page = currentPage();
    m_annotationManager->clearPageAnnotations(page);
}
void QPdf_Viewer::clearAllAnnotations()
{
    if (m_annotationManager->annotationCount() == 0)
    {
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(
        nullptr,
        tr("清除所有标注"),
        tr("确定要清除所有标注吗?(更改不会自动保存,请手动保存)"),
        QMessageBox::Yes | QMessageBox::No
    );
    if (reply == QMessageBox::Yes)
    {
        m_annotationManager->clearAllAnnotations();
    }
}
void QPdf_Viewer::loadAnnotations()
{
    if (m_currentFilePath.isEmpty())
    {
        QMessageBox::warning(nullptr, tr("加载标注"), tr("没有打开任何 PDF 文件"));
        return;
    }
    QFileInfo pdfInfo(m_currentFilePath);
    QFileInfo annotationFile(pdfInfo.absolutePath() + "/" + pdfInfo.completeBaseName() + ".annotations.json");
    if (m_annotationManager->loadAnnotationsFromFile(annotationFile))
    {
        QMessageBox::information(nullptr, tr("加载标注"), tr("标注加载成功"));
    }
    else
    {
        QMessageBox::warning(nullptr, tr("加载标注"), tr("加载标注失败或文件不存在"));
    }
}
void QPdf_Viewer::saveAnnotations()
{
    if (m_currentFilePath.isEmpty())
    {
        QMessageBox::warning(nullptr, tr("保存标注"), tr("没有打开任何 PDF 文件"));
        return;
    }
    QFileInfo pdfInfo(m_currentFilePath);
    QFileInfo annotationFile(pdfInfo.absolutePath() + "/" + pdfInfo.completeBaseName() + ".annotations.json");
    if (m_annotationManager->saveAnnotationsToFile(annotationFile))
    {
        QMessageBox::information(nullptr, tr("保存标注"), tr("标注保存成功"));
    }
    else
    {
        QMessageBox::warning(nullptr, tr("保存标注"), tr("标注保存失败,请检查文件权限"));
    }
}
void QPdf_Viewer::load_user_Annotations()
{
    if (m_currentFilePath.isEmpty())
    {
        QMessageBox::warning(nullptr, tr("加载标注"), tr("没有打开任何 PDF 文件"));
        return;
    }
    QString filePath = QFileDialog::getOpenFileName(
        nullptr,
        tr("加载标注文件"),
        QDir::homePath(),
        tr("标注文件 (*.annotations.json);;所有文件 (*.*)")
    );
    My_X11_Libs::X11_Raise();
    if (filePath.isEmpty())
    {
        return;
    }
    QFileInfo fileInfo(filePath);
    if (m_annotationManager->loadAnnotationsFromFile(fileInfo))
    {
        QMessageBox::information(nullptr, tr("加载标注"), tr("标注加载成功"));
    }
    else
    {
        QMessageBox::warning(nullptr, tr("加载标注"), tr("标注加载失败或文件格式不正确"));
    }
}
void QPdf_Viewer::save_user_Annotations()
{
    if (m_currentFilePath.isEmpty())
    {
        QMessageBox::warning(nullptr, tr("保存标注"), tr("没有打开任何 PDF 文件"));
        return;
    }
    QString filePath = QFileDialog::getSaveFileName(
        nullptr,
        tr("保存标注文件"),
        QDir::homePath(),
        tr("标注文件 (*.annotations.json);;所有文件 (*.*)")
    );
    My_X11_Libs::X11_Raise();
    if (filePath.isEmpty())
    {
        return;
    }
    QFileInfo fileInfo(filePath);
    if (m_annotationManager->saveAnnotationsToFile(fileInfo))
    {
        QMessageBox::information(nullptr, tr("保存标注"), tr("标注保存成功"));
    }
    else
    {
        QMessageBox::warning(nullptr, tr("保存标注"), tr("标注保存失败，请检查文件权限"));
    }
}
void QPdf_Viewer::toggleToolBarVisible()
{
    if (!m_toolBarManager)
    {
        return;
    }
    bool visible = !m_toolBarManager->isVisible();
    m_toolBarManager->setVisible(visible);
    if (m_dock != nullptr && m_toolBarManager->container() != nullptr)
    {
        m_dock->layoutAll();
    }
    updateLayoutGeometry();
}
void QPdf_Viewer::chooseToolBarAppearance()
{
    if (m_toolBarManager == nullptr || m_dock == nullptr || m_toolBarManager->container() == nullptr)
    {
        return;
    }
    int edgeInt = static_cast<int>(m_dock->dockEdge(m_toolBarManager->container()));
    Dock_Bar_Appearance_Dialog::showDialog(nullptr,
        m_toolBarManager->toolbar_bg_color,
        m_toolBarManager->toolbar_text_color,
        m_toolBarManager->toolbar_hover_text_color,
        m_toolBarManager->toolbar_disabled_text_color,
        m_toolBarManager->toolbar_radius,
        m_toolBarManager->toolbar_font,
        edgeInt,
        [this](QColor bg, QColor fg, QColor hfg, QColor dfg, int r, QFont f, int edge)
        {
            m_toolBarManager->toolbar_bg_color = bg;
            m_toolBarManager->toolbar_text_color = fg;
            m_toolBarManager->toolbar_hover_text_color = hfg;
            m_toolBarManager->toolbar_disabled_text_color = dfg;
            m_toolBarManager->toolbar_radius = r;
            m_toolBarManager->toolbar_font = f;
            m_toolBarManager->updateToolBarStyle();

            m_dock->setDockEdge(m_toolBarManager->container(), static_cast<ViewportDock::Edge>(edge));
            m_toolBarManager->setDockEdge(static_cast<AnnotationTool_Manager::ToolbarEdge>(edge));
            m_dock->layoutAll();
            updateLayoutGeometry();
        });
}
void QPdf_Viewer::chooseBottomBarAppearance()
{
    if (m_bottomBar == nullptr || m_dock == nullptr)
    {
        return;
    }
    int edgeInt = static_cast<int>(m_dock->dockEdge(m_bottomBar));
    Dock_Bar_Appearance_Dialog::showDialog(nullptr,
        m_bottomBar->bottombar_bg_color,
        m_bottomBar->bottombar_text_color,
        m_bottomBar->bottombar_hover_text_color,
        m_bottomBar->bottombar_disabled_text_color,
        m_bottomBar->bottombar_radius,
        m_bottomBar->bottombar_font,
        edgeInt,
        [this](QColor bg, QColor fg, QColor hfg, QColor dfg, int r, QFont f, int edge)
        {
            m_bottomBar->bottombar_bg_color = bg;
            m_bottomBar->bottombar_text_color = fg;
            m_bottomBar->bottombar_hover_text_color = hfg;
            m_bottomBar->bottombar_disabled_text_color = dfg;
            m_bottomBar->bottombar_radius = r;
            m_bottomBar->bottombar_font = f;
            m_bottomBar->update_stylesheet();

            m_bottomBar->setDockEdge(edge);
            m_dock->setDockEdge(m_bottomBar, static_cast<ViewportDock::Edge>(edge));
            m_dock->layoutAll();
            updateLayoutGeometry();
        });
}
void QPdf_Viewer::chooseAppearance()
{
    Viewer_Appearance_Dialog::showDialog(nullptr,
        doc_bg_color, doc_radius, viewport_bg_color, viewport_radius,
        [this](QColor db, int dr, QColor vb, int vr)
        {
            doc_bg_color = db;
            doc_radius = dr;
            viewport_bg_color = vb;
            viewport_radius = vr;
            update_appearance();
        });
}
void QPdf_Viewer::onAnnotationImageLoaded(int, bool success)
{
    if (!success)
    {
        QMessageBox::warning(nullptr, tr("图像加载"), tr("图像加载失败"));
    }
    if (m_overlay)
    {
        m_overlay->update();
    }
}
void QPdf_Viewer::onBottomRotationChanged(qreal deg)
{
    m_viewRotation = deg;
    if (m_backend != nullptr)
    {
        m_backend->setViewRotation(deg);
    }
}
void QPdf_Viewer::onBottomRotationSliderPressed()
{
    if (m_backend != nullptr)
    {
        m_backend->setLowQualityMode(true);
    }
}
void QPdf_Viewer::onBottomRotationSliderReleased()
{
    if (m_backend != nullptr)
    {
        m_backend->setLowQualityMode(false);
    }
}
void QPdf_Viewer::onBottomPagesPerRowChanged(int n)
{
    if (m_backend != nullptr)
    {
        m_backend->setPagesPerRow(n);
    }
}
void QPdf_Viewer::onBackendCurrentPageChanged()
{
    if (m_bottomBar != nullptr && m_backend != nullptr)
    {
        m_bottomBar->setPageCount(m_backend->pageCount());
        m_bottomBar->setCurrentPage(m_backend->currentPage() + 1);
    }
    emit currentPageChanged();
    if (m_overlay)
    {
        m_overlay->update();
    }
}
void QPdf_Viewer::mousePressEvent(QMouseEvent *event)
{
    QWidget *vp = m_backend ? m_backend->viewport() : nullptr;
    const QPoint posInVP = vp ? vp->mapFrom(this, event->pos()) : event->pos();

    if (event->button() == Qt::MiddleButton)
    {
        m_middlePanning = true;
        m_lastMiddlePanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    if (event->button() != Qt::LeftButton)
    {
        if (vp)
        {
            QMouseEvent *fwd = new QMouseEvent(event->type(),
                                               QPointF(posInVP),
                                               event->button(),
                                               event->buttons(),
                                               event->modifiers());
            QApplication::postEvent(vp, fwd);
        }
        event->accept();
        return;
    }

    AnnotationTool tool = m_annotationManager->currentTool();
    const qreal zoom = m_backend ? m_backend->zoomFactor() : 1.0;

    int page = -1;
    QPointF pagePos;
    const bool hitPage = m_backend && m_backend->mapViewportToPage(posInVP, &page, &pagePos);

    if (tool == AnnotationTool::Select)
    {
        if (!hitPage)
        {
            event->accept();
            return;
        }

        const qreal tol = 6.0 / qMax(0.001, zoom);
        updateSelectionBoxFromManager(page);

        const bool shift = (event->modifiers() & Qt::ShiftModifier);
        const bool ctrl  = (event->modifiers() & Qt::ControlModifier);

        const bool hadSelectionBefore = !m_annotationManager->selectedIndices().isEmpty();

        Annotation_SelectionBox::Handle h = m_selectionBox.hitTest(pagePos, tol);
        const bool hitSelection = (h != Annotation_SelectionBox::Handle::None);

        int idx = -1;
        if (!hitSelection)
        {
            idx = m_annotationManager->findAnnotationAt(pagePos, page, QString(), zoom);
        }

        // ---------- 空白:清空 + 归位 + 框选 ----------
        if (!hitSelection && idx < 0)
        {
            if (!shift && !ctrl)
            {
                m_annotationManager->clearSelection();
            }
            m_lastPressTimeMs = 0;
            m_lastPressPos = QPoint();
            if (m_modeSwitchTimer->isActive())
            {
                m_modeSwitchTimer->stop();
            }
            m_selectionBox.setMode(Annotation_SelectionBox::Mode::Scale);

            m_rubberBanding = true;
            m_rubberBandStartVP = posInVP;
            m_rubberBandCurrentVP = posInVP;
            event->accept();
            return;
        }

        // ---------- 处理选中集 ----------
        QList<int> sel = m_annotationManager->selectedIndices();
        bool newlySelected = false;   // 本次点击是否"切换到另一个标注"

        if (idx >= 0)
        {
            if (shift || ctrl)
            {
                if (sel.contains(idx))
                {
                    sel.removeAll(idx);
                }
                else
                {
                    sel.append(idx);
                }
                m_annotationManager->setSelectedIndices(sel);
                event->accept();
                return;
            }
            if (!sel.contains(idx))
            {
                m_annotationManager->setSelectedIndices(QList<int>{idx});
                newlySelected = true;
            }
            // 无选中 → 有选中:归位到 Scale
            if (!hadSelectionBefore)
            {
                m_selectionBox.setMode(Annotation_SelectionBox::Mode::Scale);
            }
            updateSelectionBoxFromManager(page);
            h = m_selectionBox.hitTest(pagePos, tol);
        }

        if (h == Annotation_SelectionBox::Handle::None)
        {
            event->accept();
            return;
        }

        // ---------- 切换标注时,清悬留状态,并禁止双击判定 ----------
        if (newlySelected)
        {
            m_lastPressTimeMs = 0;
            m_lastPressPos = QPoint();
            if (m_modeSwitchTimer->isActive())
            {
                m_modeSwitchTimer->stop();
            }
        }

        // ---------- 双击检测 ----------
        const qint64 now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        const bool isDblClick = !newlySelected
                              && hitSelection
                              && (m_lastPressTimeMs > 0)
                              && (now - m_lastPressTimeMs < 300)
                              && ((event->pos() - m_lastPressPos).manhattanLength() < 8);
        m_lastPressTimeMs = now;
        m_lastPressPos = event->pos();

        if (isDblClick)
        {
            if (m_modeSwitchTimer->isActive())
            {
                m_modeSwitchTimer->stop();
            }
            m_selectionBox.setMode(Annotation_SelectionBox::Mode::Scale);
            m_selectionBox.toggleCornerMode();
            if (vp)
            {
                vp->update();
            }
            m_lastPressTimeMs = 0;
        }

        // ---------- 进入拖拽 ----------
        m_selectionAltMode  = (QApplication::keyboardModifiers() & Qt::AltModifier);
        m_selectionSnapshot = m_annotationManager->annotations();
        m_selectionBox.beginDrag(h, pagePos);
        m_selectionDragging = true;
        m_selectionDragPage = page;

        // 单击切模式的前提:点的是"已选中"的标注,且不是双击,且不是刚切换过来
        m_potentialModeSwitch = hitSelection && !isDblClick && !newlySelected;
        m_pressPos = posInVP;

        event->accept();
        return;
    }

    if (tool == AnnotationTool::Pan)
    {
        m_panning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    if (hitPage)
    {
        m_annotationManager->beginInteraction(page, pagePos);
    }
    event->accept();
}
void QPdf_Viewer::mouseMoveEvent(QMouseEvent *event)
{
    QWidget *vp = m_backend ? m_backend->viewport() : nullptr;
    const QPoint posInVP = vp ? vp->mapFrom(this, event->pos()) : event->pos();

    auto mapDeltaToScrollDelta = [this](const QPoint &delta) -> QPoint
    {
        if (qFuzzyIsNull(m_viewRotation))
        {
            return delta;
        }
        QTransform rotInv;
        rotInv.rotate(-m_viewRotation);
        const QPointF ds = rotInv.map(QPointF(delta));
        return QPoint(qRound(ds.x()), qRound(ds.y()));
    };

    if (m_middlePanning)
    {
        QPoint delta = event->pos() - m_lastMiddlePanPoint;
        QAbstractScrollArea *area = m_backend ? qobject_cast<QAbstractScrollArea *>(m_backend->widget()) : nullptr;
        if (area)
        {
            QScrollBar *hBar = area->horizontalScrollBar();
            QScrollBar *vBar = area->verticalScrollBar();
            const QPoint sd = mapDeltaToScrollDelta(delta);
            if (hBar) hBar->setValue(hBar->value() - sd.x());
            if (vBar) vBar->setValue(vBar->value() - sd.y());
        }
        m_lastMiddlePanPoint = event->pos();
        event->accept();
        return;
    }

    if (m_panning)
    {
        QPoint delta = event->pos() - m_lastPanPoint;
        QAbstractScrollArea *area = m_backend ? qobject_cast<QAbstractScrollArea *>(m_backend->widget()) : nullptr;
        if (area)
        {
            QScrollBar *hBar = area->horizontalScrollBar();
            QScrollBar *vBar = area->verticalScrollBar();
            const QPoint sd = mapDeltaToScrollDelta(delta);
            if (hBar) hBar->setValue(hBar->value() - sd.x());
            if (vBar) vBar->setValue(vBar->value() - sd.y());
        }
        m_lastPanPoint = event->pos();
        event->accept();
        return;
    }

    int page = -1;
    QPointF pagePos;
    const bool hitPage = m_backend && m_backend->mapViewportToPage(posInVP, &page, &pagePos);

    if (m_selectionDragging)
    {
        // 只要移动超过阈值,就不视为"单击",取消模式切换
        if (m_potentialModeSwitch)
        {
            if ((event->pos() - m_pressPos).manhattanLength()
                > QApplication::startDragDistance())
            {
                m_potentialModeSwitch = false;
            }
        }
        if (hitPage)
        {
            m_selectionBox.updateDrag(pagePos);
            applySelectionDrag();
        }
        event->accept();
        return;
    }

    if (m_rubberBanding)
    {
        m_rubberBandCurrentVP = posInVP;
        if (vp) vp->update();
        event->accept();
        return;
    }

    if (m_annotationManager->currentTool() == AnnotationTool::Select)
    {
        if (hitPage)
        {
            updateCursorForSelection(pagePos, page);
        }
        event->accept();
        return;
    }

    if (hitPage)
    {
        m_annotationManager->continueInteraction(page, pagePos);

        int noteIdx = m_annotationManager->findAnnotationAt(pagePos, page, "note",
                                                            m_backend->zoomFactor());
        if (noteIdx >= 0)
        {
            PdfAnnotation ann = m_annotationManager->annotationAt(noteIdx);
            if (ann.hasTextData())
            {
                QToolTip::showText(event->globalPos(), ann.textData->note, nullptr);
            }
        }
        else
        {
            QToolTip::hideText();
        }
    }
    event->accept();
}
void QPdf_Viewer::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton)
    {
        m_middlePanning = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
        return;
    }

    if (m_selectionDragging)
    {
        const bool wasPotentialSwitch = m_potentialModeSwitch;

        m_selectionBox.endDrag();
        m_selectionDragging = false;
        m_selectionDragPage = -1;
        m_selectionAltMode = false;
        m_potentialModeSwitch = false;
        m_selectionSnapshot.clear();

        if (wasPotentialSwitch)
        {
            m_modeSwitchTimer->start();
        }
        else
        {
            m_annotationManager->pushHistory();
        }

        event->accept();
        return;
    }
    if (m_rubberBanding)
    {
        m_rubberBanding = false;
        rubberBandSelect();
        if (m_backend && m_backend->viewport()) m_backend->viewport()->update();
        event->accept();
        return;
    }

    if (m_panning)
    {
        m_panning = false;
        setCursor(Qt::ArrowCursor);
    }
    else
    {
        m_annotationManager->endInteraction();
    }

    if (event->button() != Qt::LeftButton)
    {
        QWidget *vp = m_backend ? m_backend->viewport() : nullptr;
        if (vp)
        {
            QMouseEvent *fwd = new QMouseEvent(event->type(), event->localPos(),
                                               event->button(), event->buttons(),
                                               event->modifiers());
            QApplication::postEvent(vp, fwd);
        }
    }
    event->accept();
}
void QPdf_Viewer::contextMenuEvent(QContextMenuEvent *event)
{
    const int perRow = m_bottomBar ? m_bottomBar->pagesPerRow() : 1;
    if (perRow == 1)
    {
        m_pageOptions_singlePage->setChecked(true);
    }
    else if (perRow == 2)
    {
        m_pageOptions_doublePage->setChecked(true);
    }
    else if (perRow == 0)
    {
        m_pageOptions_allPage->setChecked(true);
    }
    else if (perRow > 2)
    {
        m_pageOptions_nPage->setChecked(true);
    }


    QAction *selected = menu->exec(event->globalPos());

    if (selected == nullptr)
    {
        return;
    }

    if (selected == m_pageOptions_singlePage)
    {
        if (m_bottomBar != nullptr)
        {
            m_bottomBar->setPagesPerRow(1);
        }
        onBottomPagesPerRowChanged(1);
    }
    else if (selected == m_pageOptions_doublePage)
    {
        if (m_bottomBar != nullptr)
        {
            m_bottomBar->setPagesPerRow(2);
        }
        onBottomPagesPerRowChanged(2);
    }
    else if (selected == m_pageOptions_allPage)
    {
        if (m_bottomBar != nullptr)
        {
            m_bottomBar->setPagesPerRow(0);
        }
        onBottomPagesPerRowChanged(0);
    }
    else if (selected == m_pageOptions_nPage)
    {
        const int curN = (m_bottomBar != nullptr && m_bottomBar->pagesPerRow() > 2)
                       ? m_bottomBar->pagesPerRow()
                       : 3;
        Single_Int_Dialog::showDialog(nullptr,
            {"设置页数", "设置每行页数", "每行页数 (3~10):", staticMetaObject.className()},
            {tr("设置页数"), tr("设置每行页数"), tr("每行页数 (3~10):")},
            {3, curN, 3, 10},
            [this](int v)
            {
                if (m_bottomBar != nullptr)
                {
                    m_bottomBar->setPagesPerRow(v);
                }
                onBottomPagesPerRowChanged(v);
            },
            nullptr);
    }
    else if (selected == m_moveToPage)
    {
        const int total = pageCount();
        if (total > 0 && m_backend != nullptr)
        {
            const int cur = currentPage() + 1;
            Single_Int_Dialog::showDialog(nullptr,
                {"跳转页面", "跳转到页面", "页码 (1~%1):", staticMetaObject.className()},
                {tr("跳转页面"), tr("跳转到页面"), tr("页码 (1~%1):")},
                {1, cur, 1, total},
                [this](int v)
                {
                    if (m_backend != nullptr)
                    {
                        m_backend->setCurrentPage(v - 1);
                    }
                },
                nullptr,
                {"", "", QString::number(total)});
        }
    }
    else if (selected == m_actToggleBottomBar)
    {
        if (m_bottomBar != nullptr)
        {
            m_bottomBar->setVisible(!m_bottomBar->isVisible());
        }
        if (m_dock != nullptr)
        {
            m_dock->layoutAll();
        }
        updateLayoutGeometry();
    }
    else if (selected == m_actSetAppearance)
    {
        chooseAppearance();
    }
    else if (selected == m_actSetToolBarAppearance)
    {
        chooseToolBarAppearance();
    }
    else if (selected == m_actSetBottomBarAppearance)
    {
        chooseBottomBarAppearance();
    }
    else if (selected == m_actWindowControl)
    {
        emit window_contextmenu(event->globalPos());
    }
    return;
}
void QPdf_Viewer::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_dock != nullptr)
    {
        m_dock->layoutAll();
    }
    updateToolBarMargin();
    updateLayoutGeometry();
}
bool QPdf_Viewer::eventFilter(QObject *obj, QEvent *event)
{
    QWidget *vp = m_backend ? m_backend->viewport() : nullptr;

    QWidget *bw = m_backend ? m_backend->widget() : nullptr;

    if ((obj == vp || obj == bw) && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *ke = static_cast<QKeyEvent *>(event);
        keyPressEvent(ke);
        if (ke->isAccepted())
        {
            return true;
        }
    }

    if (vp && obj == vp && event->type() == QEvent::Wheel)
    {
        QWheelEvent *we = static_cast<QWheelEvent *>(event);
        if (!m_backend || m_backend->pageCount() == 0)
        {
            we->ignore();
            return true;
        }
        QPoint angle = we->angleDelta();
        if (angle.y() == 0)
        {
            we->accept();
            return true;
        }
        qreal zoomDelta = (angle.y() > 0) ? 1.2 : (1.0 / 1.2);
        qreal oldZoom = m_backend->zoomFactor();
        qreal newZoom = qBound(0.01, oldZoom * zoomDelta, 100.0);
        m_backend->setZoomFactorAt(newZoom, we->position().toPoint());
        if (m_overlay && vp)
        {
            m_overlay->setGeometry(0, 0, vp->width(), vp->height());
            m_overlay->update();
        }
        we->accept();
        return true;
    }

    if ((obj == m_vScrollBar || obj == m_hScrollBar) && event->type() == QEvent::Wheel)
    {
        QWheelEvent *we = static_cast<QWheelEvent *>(event);
        QPoint delta = !we->pixelDelta().isNull() ? we->pixelDelta() : we->angleDelta();
        if (delta.isNull())
        {
            we->accept();
            return true;
        }
        const bool usingPixel = !we->pixelDelta().isNull();
        QWidget *areaViewport = vp ? vp : nullptr;
        int viewH = areaViewport ? areaViewport->height() : 0;
        int viewW = areaViewport ? areaViewport->width()  : 0;

        if (obj == m_vScrollBar && delta.y() != 0 && m_vScrollBar)
        {
            int dy;
            if (usingPixel)
            {
                dy = delta.y();
            }
            else
            {
                int step = qMax(60, viewH / 4);
                dy = delta.y() * step / 120;
                if (dy == 0)
                {
                    dy = (delta.y() > 0 ? -1 : 1);
                }
            }
            m_vScrollBar->setValue(m_vScrollBar->value() - dy);
        }

        if (obj == m_hScrollBar && delta.x() != 0 && m_hScrollBar)
        {
            int dx;
            if (usingPixel)
            {
                dx = delta.x();
            }
            else
            {
                int step = qMax(60, viewW / 4);
                dx = delta.x() * step / 120;
                if (dx == 0)
                {
                    dx = (delta.x() > 0 ? -1 : 1);
                }
            }
            m_hScrollBar->setValue(m_hScrollBar->value() - dx);
        }
        else if (obj == m_hScrollBar && delta.y() != 0 && m_hScrollBar)
        {
            int dx;
            if (usingPixel)
            {
                dx = delta.x();
            }
            else
            {
                int step = qMax(60, viewW / 4);
                dx = delta.y() * step / 120;
                if (dx == 0)
                {
                    dx = (delta.y() > 0 ? -1 : 1);
                }
            }
            m_hScrollBar->setValue(m_hScrollBar->value() - dx);
        }
        we->accept();
        return true;
    }
    return QWidget::eventFilter(obj, event);
}
void QPdf_Viewer::keyPressEvent(QKeyEvent *event)
{
    // Undo / Redo
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Z)
    {
        m_annotationManager->undo();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        m_selectionAltMode = false;
        if (m_backend && m_backend->viewport()) m_backend->viewport()->update();
        event->accept();
        return;
    }
    if ((event->modifiers() & Qt::ControlModifier) && (event->modifiers() & Qt::ShiftModifier)
        && event->key() == Qt::Key_Z)
    {
        m_annotationManager->redo();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        m_selectionAltMode = false;
        if (m_backend && m_backend->viewport()) m_backend->viewport()->update();
        event->accept();
        return;
    }
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Y)
    {
        m_annotationManager->redo();
        event->accept();
        return;
    }

    // Ctrl+C 复制
    if (event->matches(QKeySequence::Copy))
    {
        const QByteArray data = m_annotationManager->selectionToJson();
        if (!data.isEmpty())
        {
            QMimeData *mime = new QMimeData;
            mime->setData("application/x-pdf-annotations+json", data);
            mime->setText(QString::fromUtf8(data));
            QApplication::clipboard()->setMimeData(mime);
        }
        event->accept();
        return;
    }

    // Ctrl+X 剪切
    if (event->matches(QKeySequence::Cut))
    {
        const QByteArray data = m_annotationManager->selectionToJson();
        if (!data.isEmpty())
        {
            QMimeData *mime = new QMimeData;
            mime->setData("application/x-pdf-annotations+json", data);
            mime->setText(QString::fromUtf8(data));
            QApplication::clipboard()->setMimeData(mime);
            m_annotationManager->deleteSelection();
            m_selectionBox.cancelDrag();
            m_selectionDragging = false;
            if (m_backend && m_backend->viewport()) m_backend->viewport()->update();
        }
        event->accept();
        return;
    }

    // Ctrl+V 粘贴
    if (event->matches(QKeySequence::Paste))
    {
        const QMimeData *mime = QApplication::clipboard()->mimeData();
        QByteArray data;
        if (mime->hasFormat("application/x-pdf-annotations+json"))
        {
            data = mime->data("application/x-pdf-annotations+json");
        }
        else if (mime->hasText())
        {
            data = mime->text().toUtf8();
        }
        if (!data.isEmpty() && m_backend)
        {
            QWidget *vp = m_backend->viewport();
            int page = currentPage();
            QPointF centerPage;
            m_backend->mapViewportToPage(vp->rect().center(), &page, &centerPage);
            m_annotationManager->addAnnotationsFromJson(data, page, centerPage);
        }
        event->accept();
        return;
    }

    // Ctrl+D 原地复制
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_D)
    {
        m_annotationManager->duplicateSelection();
        event->accept();
        return;
    }

    // Ctrl+A 全选当前页
    if (event->matches(QKeySequence::SelectAll))
    {
        m_annotationManager->selectAll(currentPage());
        event->accept();
        return;
    }

    // Del 删除
    if ((event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
        && !m_annotationManager->selectedIndices().isEmpty())
    {
        m_annotationManager->deleteSelection();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        if (m_backend && m_backend->viewport()) m_backend->viewport()->update();
        event->accept();
        return;
    }

    // Esc 取消选择
    if (event->key() == Qt::Key_Escape)
    {
        m_annotationManager->clearSelection();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        if (m_backend && m_backend->viewport()) m_backend->viewport()->update();
        event->accept();
        return;
    }

    // 方向键平移
    const int k = event->key();
    if ((k == Qt::Key_Left || k == Qt::Key_Right || k == Qt::Key_Up || k == Qt::Key_Down)
        && !m_annotationManager->selectedIndices().isEmpty())
    {
        const qreal step = (event->modifiers() & Qt::ShiftModifier) ? 10.0 : 1.0;
        QPointF screenDelta;
        if (k == Qt::Key_Left)  screenDelta = QPointF(-step, 0);
        if (k == Qt::Key_Right) screenDelta = QPointF( step, 0);
        if (k == Qt::Key_Up)    screenDelta = QPointF(0, -step);
        if (k == Qt::Key_Down)  screenDelta = QPointF(0,  step);

        if (!qFuzzyIsNull(m_viewRotation))
        {
            QTransform rotInv;
            rotInv.rotate(-m_viewRotation);
            screenDelta = rotInv.map(screenDelta);
        }
        const qreal zoom = m_backend ? m_backend->zoomFactor() : 1.0;
        const QPointF pageDelta = screenDelta / qMax(0.001, zoom);

        m_annotationManager->translateSelection(pageDelta);
        m_annotationManager->pushHistory();
        event->accept();
        return;
    }

    QWidget::keyPressEvent(event);
}
void QPdf_Viewer::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_dock != nullptr)
    {
        m_dock->layoutAll();
    }
    updateToolBarMargin();
    updateLayoutGeometry();
}
void QPdf_Viewer::updateToolBarMargin()
{
    QWidget *vp = m_backend ? m_backend->viewport() : nullptr;
    if (!vp)
    {
        return;
    }
    vp->setContentsMargins(0, 0, 0, 0);
}
void QPdf_Viewer::updateViewportMargins()
{
    updateToolBarMargin();
    updateLayoutGeometry();
}
void QPdf_Viewer::attachScrollBarFilters(QAbstractScrollArea *area)
{
    if (!area)
    {
        return;
    }
    m_vScrollBar = area->verticalScrollBar();
    m_hScrollBar = area->horizontalScrollBar();
    if (m_vScrollBar)
    {
        m_vScrollBar->installEventFilter(this);
    }
    if (m_hScrollBar)
    {
        m_hScrollBar->installEventFilter(this);
    }
}
void QPdf_Viewer::detachScrollBarFilters()
{
    if (m_vScrollBar)
    {
        m_vScrollBar->removeEventFilter(this);
        m_vScrollBar = nullptr;
    }
    if (m_hScrollBar)
    {
        m_hScrollBar->removeEventFilter(this);
        m_hScrollBar = nullptr;
    }
}
void QPdf_Viewer::onTextNoteRequested(int page, const QPointF &pagePos)
{
    if (!m_text_dialog)
    {
        return;
    }
    m_text_dialog->Setup({"获取文字", "输入文字", staticMetaObject.className()}, {tr("获取文字"), tr("输入文字")}, QString(),
                         [this, page, pagePos]()
    {
        QString text = m_text_dialog->getText();
        if (!text.isEmpty())
        {
            PdfAnnotation ann;
            ann.page = page;
            ann.type = "note";
            ann.pos = pagePos;
            ann.textData = QSharedPointer<TextData>::create();
            ann.textData->note = text;
            ann.textData->bgColor = m_annotationManager->noteBgColor();
            ann.textData->font = m_annotationManager->noteFont();
            ann.textData->boxSize = m_annotationManager->noteBoxSize();
            m_annotationManager->addAnnotation(ann);
        }
    },
    nullptr, true, m_annotationManager->noteFont());
}
void QPdf_Viewer::onImageRequested(int page, const QPointF &pagePos)
{
    QString pathOrUrl;
    bool isRemote = false;
    Local_or_Remote_Image_Dialog::showDialog(nullptr, pathOrUrl, isRemote,
                                             [this, page, pagePos](const QString &path, bool remote)
    {
        if (path.isEmpty())
        {
            return;
        }
        PdfAnnotation ann;
        ann.page = page;
        ann.type = "image";
        ann.pos = pagePos;
        ann.imageData = QSharedPointer<ImageData>::create();
        ann.imageData->imagePath = path;
        ann.imageData->size = m_annotationManager->imageDefaultSize();
        m_annotationManager->addAnnotation(ann);
        int newIndex = m_annotationManager->annotationCount() - 1;
        if (remote)
        {
            m_annotationManager->loadRemoteImage(newIndex, path);
        }
        else
        {
            m_annotationManager->loadLocalImage(newIndex, path);
        }
    },
    nullptr);
}
QAbstractScrollArea *QPdf_Viewer::get_QPdfView() const
{
    if (m_isQPdfBackend && m_backend)
    {
        QPdf_Backend *qpdfBackend = qobject_cast<QPdf_Backend*>(m_backend);
        if (qpdfBackend)
        {
            return qpdfBackend->getQPdfView();
        }
    }
    return nullptr;
}
void *QPdf_Viewer::get_QPdfDocument() const
{
    if (m_isQPdfBackend && m_backend)
    {
        QPdf_Backend *qpdfBackend = qobject_cast<QPdf_Backend*>(m_backend);
        if (qpdfBackend)
        {
            return qpdfBackend->getQPdfDocument();
        }
    }
    return nullptr;
}
void *QPdf_Viewer::get_PopplerDocument() const
{
    if (m_isPopplerBackend && m_backend)
    {
        Poppler_Backend *popplerBackend = qobject_cast<Poppler_Backend*>(m_backend);
        if (popplerBackend)
        {
            return popplerBackend->getPopplerDocument();
        }
    }
    return nullptr;
}
QAbstractScrollArea *QPdf_Viewer::get_PopplerView() const
{
    if (m_isPopplerBackend && m_backend)
    {
        Poppler_Backend *popplerBackend = qobject_cast<Poppler_Backend*>(m_backend);
        if (popplerBackend)
        {
            return popplerBackend->getPopplerView();
        }
    }
    return nullptr;
}
Annotation_Manager *QPdf_Viewer::annotationManager() const
{
    return m_annotationManager;
}
AnnotationTool_Manager *QPdf_Viewer::toolBarManager() const
{
    return m_toolBarManager;
}
void QPdf_Viewer::save(QSettings *settings, QString Token)
{
    settings->setValue(Token + "preview_PDF_pen_color", m_annotationManager->penColor().rgba());
    if (!qFuzzyCompare(m_annotationManager->penWidth(), 12.0)) settings->setValue(Token + "preview_PDF_pen_width", m_annotationManager->penWidth());
    if (m_annotationManager->noteBgColor().rgba() != QColor(255, 255, 200).rgba()) settings->setValue(Token + "preview_PDF_note_bg_color", m_annotationManager->noteBgColor().rgba());
    settings->setValue(Token + "preview_PDF_note_font", m_annotationManager->noteFont());
    settings->setValue(Token + "preview_PDF_note_box_size", m_annotationManager->noteBoxSize());
    if (!qFuzzyCompare(m_annotationManager->minPathStep(), 2.0)) settings->setValue(Token + "preview_PDF_min_path_step", m_annotationManager->minPathStep());
    settings->setValue(Token + "preview_PDF_image_default_size", m_annotationManager->imageDefaultSize());

    if (doc_bg_color.rgba() != QColor(255, 255, 255, 0).rgba()) settings->setValue(Token + "preview_PDF_doc_bg_color", doc_bg_color.rgba());
    if (doc_radius != 5) settings->setValue(Token + "preview_PDF_doc_radius", doc_radius);
    if (viewport_bg_color.rgba() != QColor(255, 255, 255, 0).rgba()) settings->setValue(Token + "preview_PDF_viewport_bg_color", viewport_bg_color.rgba());
    if (viewport_radius != 5) settings->setValue(Token + "preview_PDF_viewport_radius", viewport_radius);
    if (!qFuzzyIsNull(m_viewRotation)) settings->setValue(Token + "preview_PDF_view_rotation", m_viewRotation);

    if (m_toolBarManager != nullptr)
    {
        m_toolBarManager->H_save(settings, Token + "preview_PDF_");
    }
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->H_save(settings, Token + "preview_PDF_");
    }
    if (m_dock != nullptr && m_bottomBar != nullptr)
    {
        settings->setValue(Token + "preview_PDF_bottom_bar_edge", static_cast<int>(m_dock->dockEdge(m_bottomBar)));
    }
    if (m_text_dialog != nullptr)
    {
        m_text_dialog->p_save_no_text(settings, Token + "preview_PDF_dialog_");
    }
}
void QPdf_Viewer::load(QSettings *settings, QString Token)
{
    QColor penColor = QColor::fromRgba(settings->value(Token + "preview_PDF_pen_color", QColor(Qt::yellow).rgba()).toUInt());
    qreal penWidth = settings->value(Token + "preview_PDF_pen_width", 12.0).toDouble();
    QColor noteBg = QColor::fromRgba(settings->value(Token + "preview_PDF_note_bg_color", QColor(255, 255, 200).rgba()).toUInt());
    QFont noteFont = settings->value(Token + "preview_PDF_note_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    QSizeF noteBoxSize = settings->value(Token + "preview_PDF_note_box_size", QSizeF(100, 50)).toSizeF();
    qreal minPathStep = settings->value(Token + "preview_PDF_min_path_step", 2.0).toDouble();
    QSizeF imageDefaultSize = settings->value(Token + "preview_PDF_image_default_size", QSizeF(100, 100)).toSizeF();

    doc_bg_color = QColor::fromRgba(settings->value(Token + "preview_PDF_doc_bg_color", QColor(255, 255, 255, 0).rgba()).toUInt());
    doc_radius = settings->value(Token + "preview_PDF_doc_radius", 5).toInt();
    viewport_bg_color = QColor::fromRgba(settings->value(Token + "preview_PDF_viewport_bg_color", QColor(255, 255, 255, 0).rgba()).toUInt());
    viewport_radius = settings->value(Token + "preview_PDF_viewport_radius", 5).toInt();
    m_viewRotation = settings->value(Token + "preview_PDF_view_rotation", 0.0).toDouble();

    m_annotationManager->setPenColor(penColor);
    m_annotationManager->setPenWidth(penWidth);
    m_annotationManager->setNoteBgColor(noteBg);
    m_annotationManager->setNoteFont(noteFont);
    m_annotationManager->setNoteBoxSize(noteBoxSize);
    m_annotationManager->setMinPathStep(minPathStep);
    m_annotationManager->setImageDefaultSize(imageDefaultSize);

    if (m_toolBarManager != nullptr)
    {
        m_toolBarManager->H_load(settings, Token + "preview_PDF_");
    }
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->H_load(settings, Token + "preview_PDF_");
        m_bottomBar->setRotationSlider(m_viewRotation);
    }
    if (m_dock != nullptr && m_bottomBar != nullptr)
    {
        m_dock->setDockEdge(m_bottomBar, static_cast<ViewportDock::Edge>(m_bottomBar->dockEdge()));
        m_dock->layoutAll();
    }
    if (m_text_dialog != nullptr)
    {
        m_text_dialog->p_load_no_text(settings, Token + "preview_PDF_dialog_");
    }

    if (m_backend != nullptr)
    {
        m_backend->setViewRotation(m_viewRotation);
        m_backend->setPagesPerRow(m_bottomBar != nullptr ? m_bottomBar->pagesPerRow() : 1);
    }

    update_appearance();
    updateToolBarMargin();
    updateLayoutGeometry();
}
void QPdf_Viewer::updateSelectionBoxFromManager(int page)
{
    const QRectF pageBounds = m_annotationManager->selectionBoundingRect(page);
    m_selectionBox.setBounds(pageBounds);
}
void QPdf_Viewer::applySelectionDrag()
{
    if (!m_selectionBox.isDragging())
    {
        return;
    }
    // 恢复快照,静默
    m_annotationManager->setAnnotationsSilent(m_selectionSnapshot, false);

    const Annotation_SelectionBox::DragDelta d = m_selectionBox.lastDelta();
    const bool hasScale = (!qFuzzyCompare(d.scaleX, 1.0) || !qFuzzyCompare(d.scaleY, 1.0));
    const bool hasRotate = !qFuzzyIsNull(d.angleDelta);
    const bool hasTranslate = !d.translate.isNull();

    if (hasScale)
    {
        m_annotationManager->scaleSelection(d.scaleX, d.scaleY, d.anchor, false, m_selectionAltMode);
    }
    if (hasRotate)
    {
        m_annotationManager->rotateSelection(d.angleDelta, d.anchor, false, m_selectionAltMode);
    }
    if (hasTranslate)
    {
        m_annotationManager->translateSelection(d.translate, false, m_selectionAltMode);
    }
    // 触发一次重绘
    emit m_annotationManager->annotationsChanged();
}
void QPdf_Viewer::updateCursorForSelection(const QPointF &pagePos, int page)
{
    using Handle = Annotation_SelectionBox::Handle;

    if (m_annotationManager->selectedIndices().isEmpty())
    {
        setCursor(Qt::ArrowCursor);
        return;
    }

    updateSelectionBoxFromManager(page);
    const qreal tol = 6.0 / qMax(0.001, m_backend ? m_backend->zoomFactor() : 1.0);
    const Handle h = m_selectionBox.hitTest(pagePos, tol);

    // Rotate 模式:所有位置统一用 CrossCursor,不再用缩放光标
    if (m_selectionBox.mode() == Annotation_SelectionBox::Mode::Rotate)
    {
        if (h == Handle::None)
        {
            setCursor(Qt::ArrowCursor);
        }
        else
        {
            setCursor(Qt::CrossCursor);
        }
        return;
    }

    // Scale / Corner 模式:按位置分
    switch (h)
    {
    case Handle::None:
    {
        setCursor(Qt::ArrowCursor);
        break;
    }
    case Handle::Inside:
    {
        setCursor(Qt::SizeAllCursor);
        break;
    }
    case Handle::Top:
    case Handle::Bottom:
    {
        setCursor(Qt::SizeVerCursor);
        break;
    }
    case Handle::Left:
    case Handle::Right:
    {
        setCursor(Qt::SizeHorCursor);
        break;
    }
    case Handle::TopLeft:
    case Handle::BottomRight:
    {
        setCursor(Qt::SizeFDiagCursor);
        break;
    }
    case Handle::TopRight:
    case Handle::BottomLeft:
    {
        setCursor(Qt::SizeBDiagCursor);
        break;
    }
    }
}
void QPdf_Viewer::rubberBandSelect()
{
    if (!m_backend) return;
    QWidget *vp = m_backend->viewport();
    if (!vp) return;

    const QRect bandRect = QRect(m_rubberBandStartVP, m_rubberBandCurrentVP).normalized();
    if (bandRect.isEmpty()) return;

    const int n = m_annotationManager->annotationCount();
    QList<int> hits;
    for (int i = 0; i < n; ++i)
    {
        const PdfAnnotation ann = m_annotationManager->annotationAt(i);
        if (ann.page < 0) continue;

        // 页内包围盒(含旋转/缩放)
        QRectF pageRect;
        if (ann.type == "note" || ann.type == "image")
        {
            const QRectF base = ann.pageBoundingRect();
            if (base.isNull()) continue;
            QTransform t;
            t.translate(ann.pos.x(), ann.pos.y());
            t.rotate(ann.rotation);
            t.scale(ann.scale, ann.scale);
            t.translate(-ann.pos.x(), -ann.pos.y());
            pageRect = t.mapRect(base);
        }
        else if (ann.hasPathData())
        {
            pageRect = ann.pageBoundingRect();
        }
        else
        {
            continue;
        }

        // 映射到 viewport 与框选矩形相交
        const QRectF viewRect = m_backend->mapPageRectToViewport(ann.page, pageRect);
        if (viewRect.intersects(bandRect))
        {
            hits.append(i);
        }
    }

    if (!hits.isEmpty())
    {
        QList<int> current = m_annotationManager->selectedIndices();
        for (int idx : hits)
        {
            if (!current.contains(idx)) current.append(idx);
        }
        m_annotationManager->setSelectedIndices(current);
    }
}
