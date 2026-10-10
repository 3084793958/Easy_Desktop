#include "graphicsviewer.h"
#include "core/nostylecontrol/no_style_scrollbar.h"
#include "core/module/annotation/annotation_manager.h"
#include "core/module/annotation/annotationtool_manager.h"
#include "core/module/annotation/annotation_overlay.h"
#include "core/dialog/multilinetextinputdialog.h"
#include "core/dialog/viewer_appearance_dialog.h"
#include <QFileInfo>
#include <QMouseEvent>
#include <QGraphicsItem>
#include <QWheelEvent>
#include <QScrollBar>
#include <QColorDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QContextMenuEvent>
#include <QResizeEvent>
#include <QApplication>
#include <QToolTip>
#include <QBuffer>
#include <QScreen>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QAction>
#include <QVBoxLayout>
#include <QPainterPath>
#include <QTimer>
#include <cmath>

#include "core/tools/style/styleupdate_sender.h"
#include "core/dialog/double_font_dialog.h"
#include "core/dialog/single_double_dialog.h"
#include "core/dialog/two_double_dialog.h"
#include "core/dialog/local_or_remote_image_dialog.h"
#include "core/tools/my_x11_libs.h"

#include <QClipboard>
#include <QMimeData>
#include <QShortcut>

GraphicsViewer::GraphicsViewer(QWidget *parent,
                               std::function<int()> m_RenderingModeCombo_currentIndex_func,
                               std::function<void(int, QString)> m_emit_send_position_func,
                               std::function<void(qint64, qint64)> m_set_media_dialog_using_func,
                               std::function<QString()> m_current_filename_func, const QList<QVariant> &actions,
                               std::function<void(QAction *)> *m_actions_callBack_ptr)
    : QGraphicsView(parent)
    , RenderingModeCombo_currentIndex_func(m_RenderingModeCombo_currentIndex_func)
    , emit_send_position_func(m_emit_send_position_func)
    , set_media_dialog_using_func(m_set_media_dialog_using_func)
    , current_filename_func(m_current_filename_func)
    , actions_callBack_ptr(m_actions_callBack_ptr)
{
    setFocusPolicy(Qt::StrongFocus);
    setScene(m_scene);
    setDragMode(QGraphicsView::NoDrag);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setStyleSheet("background: transparent; border: none;");
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);
    viewport()->setStyleSheet("background: transparent;");
    gif_movie->setCacheMode(QMovie::CacheAll);
    setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, this));
    setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, this));
    m_annotationManager = new Annotation_Manager(this);

    // 注意:AnnotationTool_Manager 的生命周期与 GraphicsViewer 相同,不随场景重建。
    // 未来若在 GraphicsViewer 内支持切换"渲染后端"(目前是完全重构的方法),
    // 必须遵循 QPdf_Viewer 的做法:destroy 阶段只清 overlay,rebuild 阶段首次才创建
    // m_toolBarManager 并把 container 挂到 m_dock;否则样式变量、停靠边、可见性都会
    // 在每次切换时被重置成默认值(UI 上表现为工具栏"归位"到 Top,但逻辑状态已丢失)。
    m_toolBarManager = new AnnotationTool_Manager(this, m_annotationManager, this);
    m_overlay = new Annotation_Overlay(viewport());
    m_overlay->setDrawFunction([this](QPainter &painter)
    {
        drawAnnotations(painter);
    });
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->show();
    m_toolBarManager->container()->raise();
    setupAnnotationManagers();

    m_dock = new ViewportDock(this, this);
    m_bottomBar = new Viewer_Bottom_Bar(this);
    m_bottomBar->setShowPageControls(false);
    m_dock->addToViewPort(m_toolBarManager->container(), ViewportDock::Edge::Top);
    m_dock->addToViewPort(m_bottomBar, ViewportDock::Edge::Bottom);
    connect(m_bottomBar, &Viewer_Bottom_Bar::rotationChanged, this, &GraphicsViewer::onBottomRotationChanged);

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

    m_appearanceSettings->addAction(m_actSetAppearance);
    m_appearanceSettings->addAction(m_actSetToolBarAppearance);
    m_appearanceSettings->addAction(m_actSetBottomBarAppearance);

    m_toolBarManager->AddActions_ToMenu(m_menu, nullptr);
    m_menu->addAction(m_actToggleBottomBar);
    m_menu->addSeparator();
    for (int i = 0; i < actions.count(); ++i)
    {
        if (actions[i].canConvert<QMenu *>())
        {
            if (QMenu *m_extra_menu = actions[i].value<QMenu *>())
            {
                m_menu->addMenu(m_extra_menu);
            }
            else
            {
                m_menu->addSeparator();
            }
        }
        if (actions[i].canConvert<QAction *>())
        {
            if (QAction *m_extra_action = actions[i].value<QAction *>())
            {
                m_menu->addAction(m_extra_action);
            }
            else
            {
                m_menu->addSeparator();
            }
        }
    }
    m_menu->addMenu(m_appearanceSettings);
    m_menu->addSeparator();
    m_menu->addAction(m_actWindowControl);
    updateToolBarMargin();
    update_appearance();

    m_modeSwitchTimer = new QTimer(this);
    m_modeSwitchTimer->setSingleShot(true);
    m_modeSwitchTimer->setInterval(250);
    connect(m_modeSwitchTimer, &QTimer::timeout, this, [this]()
    {
        m_selectionBox.cycleScaleRotateMode();
        viewport()->update();
        m_overlay->update();
    });

    // Ctrl+Z 撤销
    QShortcut *undo_shortcut = new QShortcut(QKeySequence::Undo, this);
    undo_shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(undo_shortcut, &QShortcut::activated, this, [this]()
    {
        m_annotationManager->undo();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        m_selectionAltMode = false;
        viewport()->update();
        m_overlay->update();
    });

    // Ctrl+Shift+Z 重做
    QShortcut *redo_shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z), this);
    redo_shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(redo_shortcut, &QShortcut::activated, this, [this]()
    {
        m_annotationManager->redo();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        m_selectionAltMode = false;
        viewport()->update();
        m_overlay->update();
    });

    // Ctrl+Y 重做
    QShortcut *redo_y_shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Y), this);
    redo_y_shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(redo_y_shortcut, &QShortcut::activated, this, [this]()
    {
        m_annotationManager->redo();
        viewport()->update();
    });

    setFocusPolicy(Qt::StrongFocus);
    viewport()->setFocusPolicy(Qt::StrongFocus);
}
GraphicsViewer::~GraphicsViewer()
{
    clear();
    if (m_appearanceSettings)
    {
        delete m_appearanceSettings;
        m_appearanceSettings = nullptr;
    }
    delete m_menu;
    m_menu = nullptr;
    delete m_text_dialog;
    m_text_dialog = nullptr;
    if (m_bottomBar != nullptr)
    {
        delete m_bottomBar;
        m_bottomBar = nullptr;
    }
    if (m_dock != nullptr)
    {
        delete m_dock;
        m_dock = nullptr;
    }
}
void GraphicsViewer::setupAnnotationManagers()
{
    connect(m_toolBarManager, &AnnotationTool_Manager::toolChanged, m_annotationManager, &Annotation_Manager::setCurrentTool);
    connect(m_toolBarManager, &AnnotationTool_Manager::colorChangeRequested, this, &GraphicsViewer::choosePenColor);
    connect(m_toolBarManager, &AnnotationTool_Manager::widthChangeRequested, this, &GraphicsViewer::choosePenWidth);
    connect(m_toolBarManager, &AnnotationTool_Manager::zoomInRequested, this, &GraphicsViewer::zoomIn);
    connect(m_toolBarManager, &AnnotationTool_Manager::zoomOutRequested, this, &GraphicsViewer::zoomOut);
    connect(m_toolBarManager, &AnnotationTool_Manager::zoomResetRequested, this, &GraphicsViewer::zoomReset);
    connect(m_toolBarManager, &AnnotationTool_Manager::undoRequested, m_annotationManager, &Annotation_Manager::undo);
    connect(m_toolBarManager, &AnnotationTool_Manager::redoRequested, m_annotationManager, &Annotation_Manager::redo);
    connect(m_toolBarManager, &AnnotationTool_Manager::clearHistoryRequested, m_annotationManager, &Annotation_Manager::clearHistory);
    connect(m_toolBarManager, &AnnotationTool_Manager::editNoteRequested, this, &GraphicsViewer::editSelectedNote);
    connect(m_toolBarManager, &AnnotationTool_Manager::noteBgColorChangeRequested, this, &GraphicsViewer::chooseNoteBgColor);
    connect(m_toolBarManager, &AnnotationTool_Manager::noteFontChangeRequested, this, &GraphicsViewer::chooseNoteFont);
    connect(m_toolBarManager, &AnnotationTool_Manager::noteBoxSizeChangeRequested, this, &GraphicsViewer::chooseNoteBoxSize);
    connect(m_toolBarManager, &AnnotationTool_Manager::minStepChangeRequested, this, &GraphicsViewer::chooseMinStep);
    connect(m_toolBarManager, &AnnotationTool_Manager::clearAllRequested, this, &GraphicsViewer::clearAllAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::saveAnnotationsRequested, this, &GraphicsViewer::saveAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::loadAnnotationsRequested, this, &GraphicsViewer::loadAnnotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::save_user_AnnotationsRequested, this, &GraphicsViewer::save_user_Annotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::load_user_AnnotationsRequested, this, &GraphicsViewer::load_user_Annotations);
    connect(m_toolBarManager, &AnnotationTool_Manager::toggleToolBarRequested, this, &GraphicsViewer::toggleToolBarVisible);
    connect(m_annotationManager, &Annotation_Manager::textNoteRequested, this, [this](int, const QPointF &pos)
    {
        onTextNoteRequested(pos);
    });
    connect(m_annotationManager, &Annotation_Manager::imageRequested, this, [this](int, const QPointF &pos)
    {
        onImageRequested(pos);
    });
    connect(m_annotationManager, &Annotation_Manager::annotationsChanged, this, [this]()
    {
        m_overlay->update();
        viewport()->update();
    });
    connect(m_annotationManager, &Annotation_Manager::undoRedoChanged, this, [this]()
    {
        m_toolBarManager->updateUndoRedo(m_annotationManager->canUndo(), m_annotationManager->canRedo());
    });
    connect(m_annotationManager, &Annotation_Manager::annotationImageLoaded, this, &GraphicsViewer::onAnnotationImageLoaded);
}
void GraphicsViewer::applyViewTransform()
{
    QTransform t;
    const QRectF sceneRect = m_scene->sceneRect();
    QPointF c = QPointF(0, 0);
    if (sceneRect.isValid() && !sceneRect.isEmpty())
    {
        c = sceneRect.center();
    }
    t.translate(c.x(), c.y());
    t.rotate(m_viewRotation);
    t.scale(m_currentScale, m_currentScale);
    t.translate(-c.x(), -c.y());
    setTransform(t);
}
void GraphicsViewer::setImage(const QImage &image)
{
    setPixmap(QPixmap::fromImage(image));
}
void GraphicsViewer::setPixmap(const QPixmap &pixmap)
{
    clear();
    if (pixmap.isNull())
    {
        return;
    }
    if (RenderingModeCombo_currentIndex_func && RenderingModeCombo_currentIndex_func())
    {
        QSize viewSize = this->size();
        QSize targetSize = pixmap.size().scaled(viewSize, Qt::KeepAspectRatio);
        QPixmap scaledPix = pixmap.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        m_originalSize = scaledPix.size();
        m_item = m_scene->addPixmap(scaledPix);
        m_item->setTransformationMode(Qt::SmoothTransformation);
        m_scene->setSceneRect(m_item->boundingRect());
        m_currentScale = 1.0;
        applyViewTransform();
    }
    else
    {
        m_originalSize = pixmap.size();
        m_item = m_scene->addPixmap(pixmap);
        m_scene->setSceneRect(m_item->boundingRect());
        m_currentScale = get_scaled(pixmap.size(), this->size());
        applyViewTransform();
    }
    m_annotationManager->clearAllAnnotations();
    m_annotationManager->clearHistory();
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->update();

    if (current_filename_func && current_filename_func().isEmpty())
    {
        return;
    }
    QFileInfo pdfInfo(current_filename_func());
    QFileInfo annotationFile(pdfInfo.absolutePath() + "/" + pdfInfo.completeBaseName() + ".annotations.json");
    m_annotationManager->loadAnnotationsFromFile(annotationFile);
}
void GraphicsViewer::setGif(const QFileInfo &info)
{
    clear();
    gif_movie->setFileName(info.filePath());
    QPixmap firstFrame = gif_movie->currentPixmap();
    if (firstFrame.isNull())
    {
        gif_movie->jumpToNextFrame();
        firstFrame = gif_movie->currentPixmap();
    }
    m_originalSize = firstFrame.size();
    m_item = m_scene->addPixmap(firstFrame);
    if (RenderingModeCombo_currentIndex_func && RenderingModeCombo_currentIndex_func())
    {
        m_item->setTransformationMode(Qt::SmoothTransformation);
    }
    m_scene->setSceneRect(m_item->boundingRect());
    m_currentScale = get_scaled(firstFrame.size(), this->size());
    applyViewTransform();
    connect(gif_movie, &QMovie::frameChanged, this, [=]
    {
        m_item->setPixmap(gif_movie->currentPixmap());
        if (set_media_dialog_using_func)
        {
            set_media_dialog_using_func(gif_movie->currentFrameNumber(), gif_movie->frameCount());
        }
        if (emit_send_position_func)
        {
            if (gif_movie->frameCount())
            {
                emit_send_position_func(0, tr("无意义"));
                return;
            }
            emit_send_position_func(static_cast<int>((static_cast<double>(gif_movie->currentFrameNumber()) / gif_movie->frameCount()) * 100), QString("%1/%2").arg(gif_movie->currentFrameNumber()).arg(gif_movie->frameCount()));
        }
    });
    gif_movie->start();
    m_annotationManager->clearAllAnnotations();
    m_annotationManager->clearHistory();
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());

    if (current_filename_func && current_filename_func().isEmpty())
    {
        return;
    }
    QFileInfo pdfInfo(current_filename_func());
    QFileInfo annotationFile(pdfInfo.absolutePath() + "/" + pdfInfo.completeBaseName() + ".annotations.json");
    m_annotationManager->loadAnnotationsFromFile(annotationFile);
}
void GraphicsViewer::setGraphicsItem(QGraphicsItem *item)
{
    clear();
    if (!item)
    {
        return;
    }
    m_originalSize = item->boundingRect().size().toSize();
    m_scene->addItem(item);
    m_scene->setSceneRect(item->boundingRect());
    m_currentScale = 1.0;
    applyViewTransform();

    if (auto *obj = item->toGraphicsObject())
    {
        connect(obj, SIGNAL(nativeSizeChanged(QSizeF)), this, SLOT(onGraphicsItemSizeChanged(QSizeF)), Qt::UniqueConnection);
    }

    m_annotationManager->clearAllAnnotations();
    m_annotationManager->clearHistory();
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());

    if (current_filename_func && current_filename_func().isEmpty())
    {
        return;
    }
    QFileInfo pdfInfo(current_filename_func());
    QFileInfo annotationFile(pdfInfo.absolutePath() + "/" + pdfInfo.completeBaseName() + ".annotations.json");
    m_annotationManager->loadAnnotationsFromFile(annotationFile);
}
void GraphicsViewer::onGraphicsItemSizeChanged(const QSizeF &size)
{
    if (size.width() <= 0.0 || size.height() <= 0.0)
    {
        return;
    }
    QTimer::singleShot(0, this, [this]()
    {
        if (!m_scene || m_scene->items().isEmpty())
        {
            return;
        }
        QGraphicsItem *validItem = nullptr;
        const QList<QGraphicsItem *> items = m_scene->items();
        for (QGraphicsItem *it : items)
        {
            if (it && !it->boundingRect().isEmpty())
            {
                validItem = it;
                break;
            }
        }
        if (!validItem)
        {
            return;
        }
        const QRectF rect = validItem->boundingRect();
        m_originalSize = rect.size().toSize();
        m_scene->setSceneRect(rect);
        resetZoom();
        m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
        m_overlay->update();
        viewport()->update();
    });
}
void GraphicsViewer::clear()
{
    gif_movie->stop();
    disconnect(gif_movie, &QMovie::frameChanged, this, nullptr);
    m_scene->clear();
    m_item = nullptr;
    m_currentScale = 1.0;
    applyViewTransform();
    m_annotationManager->clearAllAnnotations();
    m_annotationManager->clearHistory();
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
}
double GraphicsViewer::get_scaled(QSize image, QSize size)
{
    double scale_x = static_cast<double>(size.width()) / image.width();
    double scale_y = static_cast<double>(size.height()) / image.height();
    return qMin(scale_x, scale_y);
}
void GraphicsViewer::wheelEvent(QWheelEvent *event)
{
    qreal scaleFactor = 1.1;
    if (event->angleDelta().y() < 0)
    {
        scaleFactor = 1.0 / scaleFactor;
    }
    qreal newScale = m_currentScale * scaleFactor;
    if (newScale < 0.01)
    {
        newScale = 0.01;
        scaleFactor = newScale / m_currentScale;
    }
    if (newScale > 100.0)
    {
        newScale = 100.0;
        scaleFactor = newScale / m_currentScale;
    }
    const QPointF mousePos = event->position();
    const QPointF oldScenePos = mapToScene(mousePos.toPoint());
    m_currentScale = newScale;
    applyViewTransform();
    const QPointF newViewPos = mapFromScene(oldScenePos);
    const QPointF diff = newViewPos - mousePos;
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() + qRound(diff.x()));
    verticalScrollBar()->setValue(verticalScrollBar()->value() + qRound(diff.y()));
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->update();
    event->accept();
}
void GraphicsViewer::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton)
    {
        m_panning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    if (event->button() != Qt::LeftButton)
    {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    AnnotationTool tool = m_annotationManager->currentTool();
    const QPointF scenePos = mapToScene(event->pos());

    if (tool == AnnotationTool::Select)
    {
        const qreal tol = 6.0 / qMax(0.001, m_currentScale);
        updateSelectionBoxFromManager();

        const bool shift = (event->modifiers() & Qt::ShiftModifier);
        const bool ctrl  = (event->modifiers() & Qt::ControlModifier);

        const bool hadSelectionBefore = !m_annotationManager->selectedIndices().isEmpty();

        Annotation_SelectionBox::Handle h = m_selectionBox.hitTest(scenePos, tol);
        const bool hitSelection = (h != Annotation_SelectionBox::Handle::None);

        int idx = -1;
        if (!hitSelection)
        {
            idx = m_annotationManager->findAnnotationAt(scenePos, 0, QString(), m_currentScale);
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
            m_rubberBandStartVP = event->pos();
            m_rubberBandCurrentVP = event->pos();
            event->accept();
            return;
        }

        // ---------- 处理选中集 ----------
        QList<int> sel = m_annotationManager->selectedIndices();
        bool newlySelected = false;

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
            if (!hadSelectionBefore)
            {
                m_selectionBox.setMode(Annotation_SelectionBox::Mode::Scale);
            }
            updateSelectionBoxFromManager();
            h = m_selectionBox.hitTest(scenePos, tol);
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
            viewport()->update();
            m_overlay->update();
            m_lastPressTimeMs = 0;
        }

        // ---------- 进入拖拽 ----------
        m_selectionAltMode = (QApplication::keyboardModifiers() & Qt::AltModifier);
        m_selectionSnapshot = m_annotationManager->annotations();
        m_selectionBox.beginDrag(h, scenePos);
        m_selectionDragging = true;

        m_potentialModeSwitch = hitSelection && !isDblClick && !newlySelected;
        m_pressPos = event->pos();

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

    if (m_scene && m_scene->sceneRect().contains(scenePos))
    {
        m_annotationManager->beginInteraction(0, scenePos);
    }
    event->accept();
}
void GraphicsViewer::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning && (event->buttons() & Qt::LeftButton || event->buttons() & Qt::MiddleButton))
    {
        QPointF delta = event->pos() - m_lastPanPoint;
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - static_cast<int>(delta.x()));
        verticalScrollBar()->setValue(verticalScrollBar()->value() - static_cast<int>(delta.y()));
        m_lastPanPoint = event->pos();
        m_overlay->update();
        viewport()->update();
        event->accept();
        return;
    }

    const QPointF scenePos = mapToScene(event->pos());

    if (m_selectionDragging)
    {
        if (m_potentialModeSwitch)
        {
            if ((event->pos() - m_pressPos).manhattanLength()
                > QApplication::startDragDistance())
            {
                m_potentialModeSwitch = false;
            }
        }
        m_selectionBox.updateDrag(scenePos);
        applySelectionDrag();
        event->accept();
        return;
    }

    if (m_rubberBanding)
    {
        m_rubberBandCurrentVP = event->pos();
        viewport()->update();
        m_overlay->update();
        event->accept();
        return;
    }

    if (m_annotationManager->currentTool() == AnnotationTool::Select)
    {
        updateCursorForSelection(scenePos);
        event->accept();
        return;
    }

    if (event->buttons() & Qt::LeftButton)
    {
        if (m_scene && m_scene->sceneRect().contains(scenePos))
        {
            m_annotationManager->continueInteraction(0, scenePos);
        }
    }
    else
    {
        if (m_scene && m_scene->sceneRect().contains(scenePos))
        {
            int noteIdx = m_annotationManager->findAnnotationAt(scenePos, 0, "note", m_currentScale);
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
    }
    event->accept();
}
void GraphicsViewer::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton || event->button() == Qt::MiddleButton)
    {
        if (m_selectionDragging)
        {
            const bool wasPotentialSwitch = m_potentialModeSwitch;

            m_selectionBox.endDrag();
            m_selectionDragging = false;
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
        }
        else if (m_rubberBanding)
        {
            m_rubberBanding = false;
            rubberBandSelect();
            viewport()->update();
            m_overlay->update();
        }
        else if (m_panning)
        {
            m_panning = false;
            setCursor(Qt::ArrowCursor);
        }
        else
        {
            m_annotationManager->endInteraction();
        }
    }
    event->accept();
}
void GraphicsViewer::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *selected = m_menu->exec(event->globalPos());
    if (selected == nullptr)
    {
        return;
    }

    if (selected == m_actToggleBottomBar)
    {
        if (m_bottomBar != nullptr)
        {
            m_bottomBar->setVisible(!m_bottomBar->isVisible());
        }
        if (m_dock != nullptr)
        {
            m_dock->layoutAll();
        }
        m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
        m_overlay->update();
        viewport()->update();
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
    else
    {
        if (actions_callBack_ptr && *actions_callBack_ptr)
        {
            (*actions_callBack_ptr)(selected);
        }
    }
    event->accept();
}
void GraphicsViewer::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (m_dock != nullptr)
    {
        m_dock->layoutAll();
    }
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->update();
}
void GraphicsViewer::showEvent(QShowEvent *event)
{
    QGraphicsView::showEvent(event);
    if (m_dock != nullptr)
    {
        m_dock->layoutAll();
    }
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
}
void GraphicsViewer::keyPressEvent(QKeyEvent *event)
{
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Z)
    {
        m_annotationManager->undo();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        m_selectionAltMode = false;
        viewport()->update();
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
        viewport()->update();
        event->accept();
        return;
    }
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Y)
    {
        m_annotationManager->redo();
        event->accept();
        return;
    }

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
            viewport()->update();
        }
        event->accept();
        return;
    }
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
        if (!data.isEmpty() && m_scene)
        {
            const QPointF centerScene = mapToScene(viewport()->rect().center());
            m_annotationManager->addAnnotationsFromJson(data, 0, centerScene);
        }
        event->accept();
        return;
    }
    if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_D)
    {
        m_annotationManager->duplicateSelection();
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::SelectAll))
    {
        m_annotationManager->selectAll(0);
        event->accept();
        return;
    }
    if ((event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
        && !m_annotationManager->selectedIndices().isEmpty())
    {
        m_annotationManager->deleteSelection();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        viewport()->update();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Escape)
    {
        m_annotationManager->clearSelection();
        m_selectionBox.cancelDrag();
        m_selectionDragging = false;
        viewport()->update();
        event->accept();
        return;
    }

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
        const QPointF sceneDelta = screenDelta / qMax(0.001, m_currentScale);
        m_annotationManager->translateSelection(sceneDelta);
        m_annotationManager->pushHistory();
        event->accept();
        return;
    }

    QGraphicsView::keyPressEvent(event);
}
void GraphicsViewer::drawBackground(QPainter *painter, const QRectF &rect)
{
    if (viewport_bg_color.alpha() > 0)
    {
        painter->save();
        painter->setTransform(QTransform());
        QPainterPath path;
        path.addRoundedRect(QRectF(viewport()->rect()), viewport_radius, viewport_radius);
        painter->fillPath(path, viewport_bg_color);
        painter->restore();
    }
    QGraphicsView::drawBackground(painter, rect);

    if (doc_bg_color.alpha() > 0 && m_item != nullptr && !m_item->boundingRect().isEmpty())
    {
        const QRectF itemRect = m_item->boundingRect();
        QPainterPath path;
        path.addRoundedRect(itemRect, doc_radius, doc_radius);
        painter->fillPath(path, doc_bg_color);
    }
}
void GraphicsViewer::zoomIn()
{
    qreal scaleFactor = 1.2;
    qreal newScale = m_currentScale * scaleFactor;
    if (newScale > 10.0)
    {
        newScale = 10.0;
    }
    if (!qFuzzyCompare(newScale, m_currentScale))
    {
        m_currentScale = newScale;
        applyViewTransform();
        m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
        m_overlay->update();
    }
}
void GraphicsViewer::zoomOut()
{
    qreal scaleFactor = 1.0 / 1.2;
    qreal newScale = m_currentScale * scaleFactor;
    if (newScale < 0.1)
    {
        newScale = 0.1;
    }
    if (!qFuzzyCompare(newScale, m_currentScale))
    {
        m_currentScale = newScale;
        applyViewTransform();
        m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
        m_overlay->update();
    }
}
void GraphicsViewer::zoomReset()
{
    resetZoom();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->update();
}
void GraphicsViewer::resetZoom()
{
    if (!m_scene || m_scene->items().isEmpty())
    {
        return;
    }
    QSize targetSize = m_originalSize;
    if (targetSize.isEmpty())
    {
        const QList<QGraphicsItem *> items = m_scene->items();
        for (QGraphicsItem *item : items)
        {
            if (!item)
            {
                continue;
            }
            const QRectF r = item->boundingRect();
            if (!r.isEmpty())
            {
                targetSize = r.size().toSize();
                m_originalSize = targetSize;
                break;
            }
        }
    }
    if (targetSize.isEmpty())
    {
        return;
    }
    const QSize viewSize = this->size();
    if (viewSize.isEmpty())
    {
        return;
    }
    QSize effectiveSize = targetSize;
    if (!qFuzzyIsNull(m_viewRotation))
    {
        QTransform rot;
        rot.rotate(m_viewRotation);
        const QRectF r = rot.mapRect(QRectF(QPointF(0, 0), QSizeF(targetSize)));
        effectiveSize = r.size().toSize();
    }
    const qreal newScale = get_scaled(effectiveSize, viewSize);
    if (!std::isfinite(newScale) || newScale <= 0.0)
    {
        return;
    }
    m_currentScale = newScale;
    applyViewTransform();
    horizontalScrollBar()->setValue(0);
    verticalScrollBar()->setValue(0);
}
QMovie *GraphicsViewer::get_gif_movie()
{
    return gif_movie;
}
void GraphicsViewer::update_appearance()
{
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->update_stylesheet();
    }
    if (m_toolBarManager != nullptr)
    {
        m_toolBarManager->updateToolBarStyle();
    }
    viewport()->update();
}
void GraphicsViewer::chooseAppearance()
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
void GraphicsViewer::onBottomRotationChanged(qreal deg)
{
    m_viewRotation = deg;
    applyViewTransform();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->update();
    viewport()->update();
}
void GraphicsViewer::choosePenColor()
{
    int currentIndex = m_annotationManager->selectedAnnotationIndex();
    QColor color = QColorDialog::getColor(m_annotationManager->penColor(), nullptr, tr("选择颜色"), QColorDialog::ShowAlphaChannel);
    if (color.isValid())
    {
        m_annotationManager->setPenColor(color);
        m_annotationManager->setAnnotationColor(currentIndex, color);
    }
}
void GraphicsViewer::choosePenWidth()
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
void GraphicsViewer::chooseNoteFont()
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
void GraphicsViewer::chooseNoteBgColor()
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
void GraphicsViewer::chooseNoteBoxSize()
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
void GraphicsViewer::chooseMinStep()
{
    Single_Double_Dialog::showDialog(nullptr, {"设置长度", "设置最小路径长度", "最小路径长度(像素):", staticMetaObject.className()},
                                     {tr("设置长度"), tr("设置最小路径长度"), tr("最小路径长度(像素):")},
    {0.0, m_annotationManager->minPathStep(), 1, 10240.0}, [this](qreal width)
    {
        m_annotationManager->setMinPathStep(width);
    }, nullptr);
}
void GraphicsViewer::editSelectedNote()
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
void GraphicsViewer::clearAllAnnotations()
{
    if (m_annotationManager->annotationCount() == 0)
    {
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(
        nullptr,
        tr("清除所有标注"),
        tr("确定要清除所有标注吗？(更改不会自动保存，请手动保存)"),
        QMessageBox::Yes | QMessageBox::No
    );
    if (reply == QMessageBox::Yes)
    {
        m_annotationManager->clearAllAnnotations();
    }
}
void GraphicsViewer::loadAnnotations()
{
    if (current_filename_func && current_filename_func().isEmpty())
    {
        QMessageBox::warning(nullptr, tr("加载标注"), tr("没有打开任何 PDF 文件"));
        return;
    }
    QFileInfo pdfInfo(current_filename_func());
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
void GraphicsViewer::saveAnnotations()
{
    if (current_filename_func && current_filename_func().isEmpty())
    {
        QMessageBox::warning(nullptr, tr("保存标注"), tr("没有打开任何 PDF 文件"));
        return;
    }
    QFileInfo pdfInfo(current_filename_func());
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
void GraphicsViewer::load_user_Annotations()
{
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
void GraphicsViewer::save_user_Annotations()
{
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
void GraphicsViewer::toggleToolBarVisible()
{
    bool visible = !m_toolBarManager->isVisible();
    m_toolBarManager->setVisible(visible);
    if (m_dock != nullptr)
    {
        m_dock->layoutAll();
    }
    updateToolBarMargin();
    m_overlay->setGeometry(0, 0, viewport()->width(), viewport()->height());
    m_overlay->update();
}
void GraphicsViewer::chooseToolBarAppearance()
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
        });
}
void GraphicsViewer::chooseBottomBarAppearance()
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
        });
}
void GraphicsViewer::onAnnotationImageLoaded(int, bool success)
{
    if (!success)
    {
        QMessageBox::warning(nullptr, tr("图像加载"), tr("图像加载失败"));
    }
    m_overlay->update();
    viewport()->update();
}
void GraphicsViewer::save(QSettings *settings, const QString &token)
{
    settings->setValue(token + "preview_Graphics_pen_color", m_annotationManager->penColor().rgba());
    if (!qFuzzyCompare(m_annotationManager->penWidth(), 12.0)) settings->setValue(token + "preview_Graphics_pen_width", m_annotationManager->penWidth());
    if (m_annotationManager->noteBgColor().rgba() != QColor(255,255,200).rgba()) settings->setValue(token + "preview_Graphics_note_bg_color", m_annotationManager->noteBgColor().rgba());
    settings->setValue(token + "preview_Graphics_note_font", m_annotationManager->noteFont());
    settings->setValue(token + "preview_Graphics_note_box_size", m_annotationManager->noteBoxSize());
    if (!qFuzzyCompare(m_annotationManager->minPathStep(), 2.0)) settings->setValue(token + "preview_Graphics_min_path_step", m_annotationManager->minPathStep());
    settings->setValue(token + "preview_Graphics_image_default_size", m_annotationManager->imageDefaultSize());

    if (doc_bg_color.rgba() != QColor(255, 255, 255, 0).rgba()) settings->setValue(token + "preview_Graphics_doc_bg_color", doc_bg_color.rgba());
    if (doc_radius != 5) settings->setValue(token + "preview_Graphics_doc_radius", doc_radius);
    if (viewport_bg_color.rgba() != QColor(255, 255, 255, 0).rgba()) settings->setValue(token + "preview_Graphics_viewport_bg_color", viewport_bg_color.rgba());
    if (viewport_radius != 5) settings->setValue(token + "preview_Graphics_viewport_radius", viewport_radius);
    if (!qFuzzyIsNull(m_viewRotation)) settings->setValue(token + "preview_Graphics_view_rotation", m_viewRotation);

    if (m_toolBarManager != nullptr)
    {
        m_toolBarManager->H_save(settings, token + "preview_Graphics_");
    }
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->H_save(settings, token + "preview_Graphics_");
    }
    if (m_dock != nullptr && m_bottomBar != nullptr)
    {
        settings->setValue(token + "preview_Graphics_bottom_bar_edge", static_cast<int>(m_dock->dockEdge(m_bottomBar)));
    }
    if (m_text_dialog != nullptr)
    {
        m_text_dialog->p_save_no_text(settings, token + "preview_Graphics_dialog_");
    }
}
void GraphicsViewer::load(QSettings *settings, const QString &token)
{
    QColor penColor = QColor::fromRgba(settings->value(token + "preview_Graphics_pen_color", QColor(Qt::yellow).rgba()).toUInt());
    qreal penWidth = settings->value(token + "preview_Graphics_pen_width", 12.0).toDouble();
    QColor noteBg = QColor::fromRgba(settings->value(token + "preview_Graphics_note_bg_color", QColor(255,255,200).rgba()).toUInt());
    QFont noteFont = settings->value(token + "preview_Graphics_note_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    QSizeF noteBoxSize = settings->value(token + "preview_Graphics_note_box_size", QSizeF(100, 50)).toSizeF();
    qreal minPathStep = settings->value(token + "preview_Graphics_min_path_step", 2.0).toDouble();
    QSizeF imageDefaultSize = settings->value(token + "preview_Graphics_image_default_size", QSizeF(100,100)).toSizeF();

    doc_bg_color = QColor::fromRgba(settings->value(token + "preview_Graphics_doc_bg_color", QColor(255, 255, 255, 0).rgba()).toUInt());
    doc_radius = settings->value(token + "preview_Graphics_doc_radius", 5).toInt();
    viewport_bg_color = QColor::fromRgba(settings->value(token + "preview_Graphics_viewport_bg_color", QColor(255, 255, 255, 0).rgba()).toUInt());
    viewport_radius = settings->value(token + "preview_Graphics_viewport_radius", 5).toInt();
    m_viewRotation = settings->value(token + "preview_Graphics_view_rotation", 0.0).toDouble();

    m_annotationManager->setPenColor(penColor);
    m_annotationManager->setPenWidth(penWidth);
    m_annotationManager->setNoteBgColor(noteBg);
    m_annotationManager->setNoteFont(noteFont);
    m_annotationManager->setNoteBoxSize(noteBoxSize);
    m_annotationManager->setMinPathStep(minPathStep);
    m_annotationManager->setImageDefaultSize(imageDefaultSize);

    if (m_toolBarManager != nullptr)
    {
        m_toolBarManager->H_load(settings, token + "preview_Graphics_");
    }
    if (m_bottomBar != nullptr)
    {
        m_bottomBar->H_load(settings, token + "preview_Graphics_");
        m_bottomBar->setRotationSlider(m_viewRotation);
    }
    if (m_dock != nullptr && m_bottomBar != nullptr)
    {
        m_dock->layoutAll();
    }
    if (m_text_dialog != nullptr)
    {
        m_text_dialog->p_load_no_text(settings, token + "preview_Graphics_dialog_");
    }

    resetZoom();
    applyViewTransform();
    update_appearance();
    updateToolBarMargin();
}
void GraphicsViewer::updateToolBarMargin()
{
    if (m_dock != nullptr)
    {
        m_dock->layoutAll();
    }
}
void GraphicsViewer::drawAnnotations(QPainter &painter)
{
    if (!m_scene || m_scene->items().isEmpty())
    {
        return;
    }
    auto mapScenePointFunc = [this](int, const QPointF &pt) -> QPointF
    {
        return mapScenePointToViewport(pt);
    };
    auto mapSceneRectFunc = [this](int, const QRectF &rect) -> QRectF
    {
        return mapSceneRectToViewport(rect);
    };
    const QRect visibleRect = m_overlay ? m_overlay->rect() : QRect();
    m_annotationManager->drawAnnotations(painter,
                                         1,
                                         mapScenePointFunc,
                                         mapSceneRectFunc,
                                         m_currentScale,
                                         visibleRect);

    if (!m_annotationManager->selectedIndices().isEmpty() && m_scene)
    {
        updateSelectionBoxFromManager();
        auto mapFn = [this](const QPointF &p) -> QPointF
        {
            return mapFromScene(p);
        };
        m_selectionBox.paint(painter, mapFn);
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
void GraphicsViewer::onTextNoteRequested(const QPointF &scenePos)
{
    if (!m_text_dialog)
    {
        return;
    }
    m_text_dialog->Setup({"获取文字", "输入文字", staticMetaObject.className()},
                         {tr("获取文字"), tr("输入文字")}, QString(),
                         [this, scenePos]()
    {
        QString text = m_text_dialog->getText();
        if (!text.isEmpty())
        {
            PdfAnnotation ann;
            ann.page = 0;
            ann.type = "note";
            ann.pos = scenePos;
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
void GraphicsViewer::onImageRequested(const QPointF &scenePos)
{
    QString pathOrUrl;
    bool isRemote = false;
    Local_or_Remote_Image_Dialog::showDialog(nullptr, pathOrUrl, isRemote,
                                             [this, scenePos](const QString &path, bool remote)
    {
        if (path.isEmpty())
        {
            return;
        }
        PdfAnnotation ann;
        ann.page = 0;
        ann.type = "image";
        ann.pos = scenePos;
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
Annotation_Manager *GraphicsViewer::annotationManager() const
{
    return m_annotationManager;
}
AnnotationTool_Manager *GraphicsViewer::toolBarManager() const
{
    return m_toolBarManager;
}
QPointF GraphicsViewer::mapScenePointToViewport(const QPointF &scenePt) const
{
    return mapFromScene(scenePt);
}
QRectF GraphicsViewer::mapSceneRectToViewport(const QRectF &sceneRect) const
{
    QPointF topLeft = mapFromScene(sceneRect.topLeft());
    QPointF bottomRight = mapFromScene(sceneRect.bottomRight());
    return QRectF(topLeft, bottomRight).normalized();
}
QPointF GraphicsViewer::mapViewportToScene(const QPoint &pos) const
{
    return mapToScene(pos);
}
void GraphicsViewer::updateSelectionBoxFromManager()
{
    const QRectF pageBounds = m_annotationManager->selectionBoundingRect(0);
    m_selectionBox.setBounds(pageBounds);
}
void GraphicsViewer::applySelectionDrag()
{
    if (!m_selectionBox.isDragging())
    {
        return;
    }
    m_annotationManager->setAnnotationsSilent(m_selectionSnapshot, false);

    const Annotation_SelectionBox::DragDelta d = m_selectionBox.lastDelta();
    const bool hasScale = (!qFuzzyCompare(d.scaleX, 1.0) || !qFuzzyCompare(d.scaleY, 1.0));
    const bool hasRotate = !qFuzzyIsNull(d.angleDelta);
    const bool hasTranslate = !d.translate.isNull();

    if (hasScale)     m_annotationManager->scaleSelection(d.scaleX, d.scaleY, d.anchor, false, m_selectionAltMode);
    if (hasRotate)    m_annotationManager->rotateSelection(d.angleDelta, d.anchor, false, m_selectionAltMode);
    if (hasTranslate) m_annotationManager->translateSelection(d.translate, false, m_selectionAltMode);

    emit m_annotationManager->annotationsChanged();
}
void GraphicsViewer::updateCursorForSelection(const QPointF &scenePos)
{
    using Handle = Annotation_SelectionBox::Handle;

    if (m_annotationManager->selectedIndices().isEmpty())
    {
        setCursor(Qt::ArrowCursor);
        return;
    }

    updateSelectionBoxFromManager();
    const qreal tol = 6.0 / qMax(0.001, m_currentScale);
    const Handle h = m_selectionBox.hitTest(scenePos, tol);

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
void GraphicsViewer::rubberBandSelect()
{
    const QRect bandRect = QRect(m_rubberBandStartVP, m_rubberBandCurrentVP).normalized();
    if (bandRect.isEmpty()) return;

    // viewport 矩形 → scene 多边形(处理旋转/缩放)
    const QPolygonF bandPoly = mapToScene(bandRect);

    const int n = m_annotationManager->annotationCount();
    QList<int> hits;
    for (int i = 0; i < n; ++i)
    {
        const PdfAnnotation ann = m_annotationManager->annotationAt(i);
        if (ann.page != 0) continue;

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

        // 用 scene 空间的旋转多边形与标注包围盒判断
        if (bandPoly.intersects(pageRect))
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
