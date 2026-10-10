#include "annotationtool_manager.h"
#include <QApplication>
#include <QPalette>
#include <QPainter>
#include <QFontMetrics>

#include "core/nostylecontrol/no_style_scrollbar.h"

AnnotationTool_Manager::AnnotationTool_Manager(QWidget *viewport, Annotation_Manager *manager, QObject *parent)
    : QObject(parent)
    , m_viewport(viewport)
    , m_manager(manager)
{
    m_actPan->setCheckable(true);
    m_actSelect->setCheckable(true);
    m_actHighlightPen->setCheckable(true);
    m_actFreehandLine->setCheckable(true);
    m_actTextNote->setCheckable(true);
    m_actImage->setCheckable(true);
    m_actEraser->setCheckable(true);
    m_actPan->setChecked(true);

    m_toolGroup->setExclusive(true);
    m_toolGroup->addAction(m_actPan);
    m_toolGroup->addAction(m_actSelect);
    m_toolGroup->addAction(m_actHighlightPen);
    m_toolGroup->addAction(m_actFreehandLine);
    m_toolGroup->addAction(m_actTextNote);
    m_toolGroup->addAction(m_actImage);
    m_toolGroup->addAction(m_actEraser);

    m_actUndo->setEnabled(false);
    m_actRedo->setEnabled(false);
    m_actClearHistory->setEnabled(false);

    m_toolMenu->addAction(m_actPan);
    m_toolMenu->addAction(m_actSelect);
    m_toolMenu->addAction(m_actHighlightPen);
    m_toolMenu->addAction(m_actFreehandLine);
    m_toolMenu->addAction(m_actTextNote);
    m_toolMenu->addAction(m_actImage);
    m_toolMenu->addAction(m_actEraser);

    m_annotationMenu->addAction(m_actSetColor);
    m_annotationMenu->addAction(m_actSetWidth);
    m_annotationMenu->addAction(m_actSetNoteBgColor);
    m_annotationMenu->addAction(m_actSetNoteFont);
    m_annotationMenu->addAction(m_actSetNoteBoxSize);
    m_annotationMenu->addAction(m_actSetminStep);
    m_annotationMenu->addSeparator();
    m_annotationMenu->addAction(m_actEditNote);
    m_annotationMenu->addAction(m_actClearPage);
    m_annotationMenu->addAction(m_actClearAll);

    m_zoomMenu->addAction(m_actZoomIn);
    m_zoomMenu->addAction(m_actZoomOut);
    m_zoomMenu->addAction(m_actZoomReset);

    m_editMenu->addAction(m_actUndo);
    m_editMenu->addAction(m_actRedo);
    m_editMenu->addAction(m_actClearHistory);

    m_fileMenu->addAction(m_actLoadAnnotations);
    m_fileMenu->addAction(m_actSaveAnnotations);
    m_fileMenu->addAction(m_actLoad_user_Annotations);
    m_fileMenu->addAction(m_actSave_user_Annotations);

    m_contextMenu->addMenu(m_toolMenu);
    m_contextMenu->addMenu(m_annotationMenu);
    m_contextMenu->addMenu(m_zoomMenu);
    m_contextMenu->addMenu(m_editMenu);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction(m_actToggleToolBar);
    m_contextMenu->addSeparator();
    m_contextMenu->addMenu(m_fileMenu);

    createToolBar();
    connectSignals();
    updateUndoRedo(m_manager->canUndo(), m_manager->canRedo());
}
AnnotationTool_Manager::~AnnotationTool_Manager()
{
    if (m_contextMenu)
    {
        delete m_contextMenu;
        m_contextMenu = nullptr;
    }
    m_buttons.clear();
    m_toolBarContainer    = nullptr;
    m_toolBarScrollArea   = nullptr;
    m_toolBarInnerWidget  = nullptr;
    m_toolBarLayout       = nullptr;
    m_viewport            = nullptr;
    m_manager             = nullptr;
}
QWidget *AnnotationTool_Manager::container() const
{
    return m_toolBarContainer;
}
void AnnotationTool_Manager::setVisible(bool visible)
{
    if (m_toolBarContainer)
    {
        m_toolBarContainer->setVisible(visible);
    }
}
bool AnnotationTool_Manager::isVisible() const
{
    return m_toolBarContainer ? m_toolBarContainer->isVisible() : false;
}
void AnnotationTool_Manager::setDockEdge(ToolbarEdge edge)
{
    if (m_edge == edge)
    {
        return;
    }
    m_edge = edge;
    applyEdgeLayout();
}
AnnotationTool_Manager::ToolbarEdge AnnotationTool_Manager::dockEdge() const
{
    return m_edge;
}
void AnnotationTool_Manager::updateToolBarStyle()
{
    if (!m_toolBarContainer)
    {
        return;
    }
    const QString bg = toolbar_bg_color.name(QColor::HexArgb);
    const int r = toolbar_radius;

    QString sheet = QString(
        "QWidget#AnnotationToolBarContainer{background:%1;border:none;border-radius:%2px;}"
        "QScrollArea{background:transparent;border:none;}"
        "QToolTip{background:%1;border-radius: 10px; border: none;}"
    ).arg(bg).arg(r);

    m_toolBarContainer->setStyleSheet(sheet);
    m_toolBarInnerWidget->setStyleSheet("QWidget{background:transparent;}");
    applyStyleToButtons();
}
void AnnotationTool_Manager::applyStyleToButtons()
{
    for (RotatedPushButton *btn : m_buttons)
    {
        if (btn == nullptr)
        {
            continue;
        }
        btn->setFont(toolbar_font);
        btn->update();
    }
}
void AnnotationTool_Manager::updateUndoRedo(bool canUndo, bool canRedo)
{
    if (m_actUndo)
    {
        m_actUndo->setEnabled(canUndo);
    }
    if (m_actRedo)
    {
        m_actRedo->setEnabled(canRedo);
    }
    if (m_actClearHistory)
    {
        m_actClearHistory->setEnabled(canRedo || canUndo);
    }
}
void AnnotationTool_Manager::AddActions_ToMenu(QMenu *menu, QAction *before)
{
    if (!menu)
    {
        return;
    }
    if (m_toolMenu)
    {
        QMenu *toolSubMenu = new QMenu(m_toolMenu->title());
        toolSubMenu->addActions(m_toolMenu->actions());
        if (before)
        {
            menu->insertMenu(before, toolSubMenu);
        }
        else
        {
            menu->addMenu(toolSubMenu);
        }
    }
    if (m_annotationMenu)
    {
        QMenu *annotSubMenu = new QMenu(m_annotationMenu->title());
        annotSubMenu->addActions(m_annotationMenu->actions());
        if (before)
        {
            menu->insertMenu(before, annotSubMenu);
        }
        else
        {
            menu->addMenu(annotSubMenu);
        }
    }
    if (m_zoomMenu)
    {
        QMenu *zoomSubMenu = new QMenu(m_zoomMenu->title());
        zoomSubMenu->addActions(m_zoomMenu->actions());
        if (before)
        {
            menu->insertMenu(before, zoomSubMenu);
        }
        else
        {
            menu->addMenu(zoomSubMenu);
        }
    }
    if (m_editMenu)
    {
        QMenu *editSubMenu = new QMenu(m_editMenu->title());
        editSubMenu->addActions(m_editMenu->actions());
        if (before)
        {
            menu->insertMenu(before, editSubMenu);
        }
        else
        {
            menu->addMenu(editSubMenu);
        }
    }
    if (m_fileMenu)
    {
        QMenu *fileSubMenu = new QMenu(m_fileMenu->title());
        fileSubMenu->addActions(m_fileMenu->actions());
        if (before)
        {
            menu->insertMenu(before, fileSubMenu);
        }
        else
        {
            menu->addMenu(fileSubMenu);
        }
    }
    menu->addSeparator();
    if (m_actToggleToolBar)
    {
        if (before)
        {
            menu->insertAction(before, m_actToggleToolBar);
        }
        else
        {
            menu->addAction(m_actToggleToolBar);
        }
    }
}
QMenu *AnnotationTool_Manager::contextMenu() const
{
    return m_contextMenu;
}
void AnnotationTool_Manager::createToolBar()
{
    m_toolBarContainer = new QWidget(m_viewport);
    m_toolBarContainer->setObjectName("AnnotationToolBarContainer");
    m_toolBarContainer->setAttribute(Qt::WA_StyledBackground, true);
    m_toolBarContainer->setAutoFillBackground(false);
    m_toolBarContainer->setFixedHeight(32);

    m_toolBarScrollArea = new QScrollArea(m_toolBarContainer);
    m_toolBarScrollArea->setWidgetResizable(true);
    m_toolBarScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_toolBarScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_toolBarScrollArea->setFrameShape(QFrame::NoFrame);
    m_toolBarScrollArea->setStyleSheet("QScrollArea{background:transparent;}");
    m_toolBarScrollArea->setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, m_toolBarScrollArea));
    m_toolBarScrollArea->setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, m_toolBarScrollArea));

    m_toolBarInnerWidget = new QWidget();
    m_toolBarInnerWidget->setStyleSheet("QWidget{background:transparent;}");
    m_toolBarLayout = new QBoxLayout(QBoxLayout::LeftToRight, m_toolBarInnerWidget);
    m_toolBarLayout->setContentsMargins(4, 2, 4, 2);
    m_toolBarLayout->setSpacing(2);

    // 仅保留高频按钮:7 个工具 + 撤销/重做 + 设置颜色
    QAction *visibleActions[] = {
        m_actPan,
        m_actSelect,
        m_actHighlightPen,
        m_actFreehandLine,
        m_actTextNote,
        m_actImage,
        m_actEraser,
        nullptr,
        m_actUndo,
        m_actRedo,
        nullptr,
        m_actSetColor
    };

    for (QAction *act : visibleActions)
    {
        if (act == nullptr)
        {
            m_toolBarLayout->addSpacing(6);
            continue;
        }
        RotatedPushButton *btn = new RotatedPushButton(
            m_toolBarInnerWidget,
            &toolbar_bg_color,
            &toolbar_text_color,
            &toolbar_hover_text_color,
            &toolbar_disabled_text_color,
            &toolbar_radius);
        btn->setText(act->text());
        btn->setToolTip(act->toolTip());
        btn->setEnabled(act->isEnabled());
        btn->setCheckable(act->isCheckable());
        btn->setChecked(act->isChecked());
        btn->setIcon(act->icon());
        connect(act, &QAction::changed, btn, [btn, act]()
        {
            btn->setText(act->text());
            btn->setToolTip(act->toolTip());
            btn->setEnabled(act->isEnabled());
            btn->setCheckable(act->isCheckable());
            btn->setChecked(act->isChecked());
        });
        connect(btn, &QPushButton::clicked, act, &QAction::trigger);
        m_toolBarLayout->addWidget(btn);
        m_buttons.append(btn);
    }

    m_toolBarScrollArea->setWidget(m_toolBarInnerWidget);

    QVBoxLayout *containerLayout = new QVBoxLayout(m_toolBarContainer);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->addWidget(m_toolBarScrollArea);

    applyStyleToButtons();
}
void AnnotationTool_Manager::applyEdgeLayout()
{
    if (m_toolBarContainer == nullptr || m_toolBarLayout == nullptr)
    {
        return;
    }
    const bool vertical = (m_edge == ToolbarEdge::Left || m_edge == ToolbarEdge::Right);
    if (!vertical)
    {
        m_toolBarLayout->setDirection(QBoxLayout::LeftToRight);
        m_toolBarContainer->setMinimumHeight(32);
        m_toolBarContainer->setMaximumHeight(32);
        m_toolBarContainer->setMinimumWidth(0);
        m_toolBarContainer->setMaximumWidth(QWIDGETSIZE_MAX);
        m_toolBarScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_toolBarScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        for (RotatedPushButton *btn : m_buttons)
        {
            btn->textRotation = 0;
            btn->setMinimumSize(0, 0);
            btn->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
            btn->updateGeometry();
            btn->update();
        }
    }
    else
    {
        m_toolBarLayout->setDirection(QBoxLayout::TopToBottom);
        m_toolBarContainer->setMinimumWidth(36);
        m_toolBarContainer->setMaximumWidth(36);
        m_toolBarContainer->setMinimumHeight(0);
        m_toolBarContainer->setMaximumHeight(QWIDGETSIZE_MAX);
        m_toolBarScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_toolBarScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        for (RotatedPushButton *btn : m_buttons)
        {
            btn->textRotation = -90;
            const int textW = btn->fontMetrics().horizontalAdvance(btn->text());
            const int btnH = qMax(48, textW + 16);
            btn->setFixedSize(32, btnH);
            btn->update();
        }
    }
    if (m_toolBarScrollArea->widget() && m_toolBarScrollArea->widget()->layout())
    {
        m_toolBarScrollArea->widget()->layout()->invalidate();
    }
    m_toolBarScrollArea->updateGeometry();
}
void AnnotationTool_Manager::connectSignals()
{
    connect(m_actPan, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::Pan); });
    connect(m_actSelect, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::Select); });
    connect(m_actHighlightPen, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::HighlightPen); });
    connect(m_actFreehandLine, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::FreehandLine); });
    connect(m_actTextNote, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::TextNote); });
    connect(m_actImage, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::Image); });
    connect(m_actEraser, &QAction::triggered, this, [this]() { emit toolChanged(AnnotationTool::Eraser); });

    connect(m_actSetColor, &QAction::triggered, this, &AnnotationTool_Manager::colorChangeRequested);
    connect(m_actSetWidth, &QAction::triggered, this, &AnnotationTool_Manager::widthChangeRequested);
    connect(m_actSetNoteBgColor, &QAction::triggered, this, &AnnotationTool_Manager::noteBgColorChangeRequested);
    connect(m_actSetNoteFont, &QAction::triggered, this, &AnnotationTool_Manager::noteFontChangeRequested);
    connect(m_actSetNoteBoxSize, &QAction::triggered, this, &AnnotationTool_Manager::noteBoxSizeChangeRequested);
    connect(m_actSetminStep, &QAction::triggered, this, &AnnotationTool_Manager::minStepChangeRequested);

    connect(m_actZoomIn, &QAction::triggered, this, &AnnotationTool_Manager::zoomInRequested);
    connect(m_actZoomOut, &QAction::triggered, this, &AnnotationTool_Manager::zoomOutRequested);
    connect(m_actZoomReset, &QAction::triggered, this, &AnnotationTool_Manager::zoomResetRequested);

    connect(m_actUndo, &QAction::triggered, this, &AnnotationTool_Manager::undoRequested);
    connect(m_actRedo, &QAction::triggered, this, &AnnotationTool_Manager::redoRequested);
    connect(m_actClearHistory, &QAction::triggered, this, &AnnotationTool_Manager::clearHistoryRequested);

    connect(m_actEditNote, &QAction::triggered, this, &AnnotationTool_Manager::editNoteRequested);
    connect(m_actClearPage, &QAction::triggered, this, &AnnotationTool_Manager::clearPageRequested);
    connect(m_actClearAll, &QAction::triggered, this, &AnnotationTool_Manager::clearAllRequested);
    connect(m_actLoadAnnotations, &QAction::triggered, this, &AnnotationTool_Manager::loadAnnotationsRequested);
    connect(m_actSaveAnnotations, &QAction::triggered, this, &AnnotationTool_Manager::saveAnnotationsRequested);
    connect(m_actLoad_user_Annotations, &QAction::triggered, this, &AnnotationTool_Manager::load_user_AnnotationsRequested);
    connect(m_actSave_user_Annotations, &QAction::triggered, this, &AnnotationTool_Manager::save_user_AnnotationsRequested);

    connect(m_actToggleToolBar, &QAction::triggered, this, &AnnotationTool_Manager::toggleToolBarRequested);
}
void AnnotationTool_Manager::H_save(QSettings *settings, const QString &token) const
{
    if (toolbar_bg_color.rgba() != QColor(255, 255, 255, 50).rgba()) settings->setValue(token + "toolbar_bg_color", toolbar_bg_color.rgba());
    if (toolbar_text_color.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue(token + "toolbar_text_color", toolbar_text_color.rgba());
    if (toolbar_hover_text_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue(token + "toolbar_hover_text_color", toolbar_hover_text_color.rgba());
    if (toolbar_disabled_text_color.rgba() != QColor(128, 128, 128, 255).rgba()) settings->setValue(token + "toolbar_disabled_text_color", toolbar_disabled_text_color.rgba());
    if (toolbar_radius != 10) settings->setValue(token + "toolbar_radius", toolbar_radius);
    settings->setValue(token + "toolbar_font",                toolbar_font);
    settings->setValue(token + "toolbar_edge",                static_cast<int>(m_edge));
    if (isVisible() != true) settings->setValue(token + "toolbar_visible", isVisible());
}
void AnnotationTool_Manager::H_load(QSettings *settings, const QString &token)
{
    toolbar_bg_color            = QColor::fromRgba(settings->value(token + "toolbar_bg_color",            QColor(255, 255, 255, 50).rgba()).toUInt());
    toolbar_text_color          = QColor::fromRgba(settings->value(token + "toolbar_text_color",          QColor(0, 0, 0, 255).rgba()).toUInt());
    toolbar_hover_text_color    = QColor::fromRgba(settings->value(token + "toolbar_hover_text_color",    QColor(0, 170, 255, 255).rgba()).toUInt());
    toolbar_disabled_text_color = QColor::fromRgba(settings->value(token + "toolbar_disabled_text_color", QColor(128, 128, 128, 255).rgba()).toUInt());
    toolbar_radius              = settings->value(token + "toolbar_radius", 10).toInt();
    toolbar_font                = settings->value(token + "toolbar_font",   QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();

    const int edgeInt = settings->value(token + "toolbar_edge", static_cast<int>(m_edge)).toInt();
    if (edgeInt >= static_cast<int>(ToolbarEdge::Top) && edgeInt <= static_cast<int>(ToolbarEdge::Right))
    {
        m_edge = static_cast<ToolbarEdge>(edgeInt);
        applyEdgeLayout();
    }
    setVisible(settings->value(token + "toolbar_visible", true).toBool());
    updateToolBarStyle();
}

RotatedPushButton::RotatedPushButton(QWidget *parent,
                                     QColor *bg_color,
                                     QColor *text_color,
                                     QColor *hover_text_color,
                                     QColor *disabled_text_color,
                                     int *radius)
    : QPushButton(parent)
    , m_bg_color(bg_color)
    , m_text_color(text_color)
    , m_hover_text_color(hover_text_color)
    , m_disabled_text_color(disabled_text_color)
    , m_radius(radius)
{
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover, true);
}
void RotatedPushButton::paintEvent(QPaintEvent *event)
{
    (void) event;

    QPainter p(this);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool hover   = underMouse() && enabled;
    const bool pressed = isDown() && enabled;
    const bool checked = isChecked() && enabled;

    QColor bg(Qt::transparent);

    QColor fg(Qt::black);
    if (!enabled)
    {
        fg = (m_disabled_text_color != nullptr) ? *m_disabled_text_color : QColor(128, 128, 128);
    }
    else if (pressed || checked || hover)
    {
        fg = (m_hover_text_color != nullptr) ? *m_hover_text_color
                                              : ((m_text_color != nullptr) ? *m_text_color : QColor(Qt::black));
    }
    else
    {
        fg = (m_text_color != nullptr) ? *m_text_color : QColor(Qt::black);
    }

    const int radius = (m_radius != nullptr) ? *m_radius : 5;
    const QRectF r = rect();

    // 背景(无边框)
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(r, radius, radius);

    const QString btnText = text();
    if (btnText.isEmpty())
    {
        return;
    }

    p.setPen(fg);
    p.setFont(font());

    if (textRotation == 0)
    {
        p.drawText(rect(), Qt::AlignCenter, btnText);
    }
    else
    {
        p.translate(r.center());
        p.rotate(textRotation);

        QFontMetrics fm(font());
        const QRect textRect = fm.boundingRect(btnText);
        const QRect drawRect(-textRect.width() / 2 - 2,
                             -textRect.height() / 2,
                             textRect.width() + 4,
                             textRect.height());
        p.drawText(drawRect, Qt::AlignCenter, btnText);
    }
}
