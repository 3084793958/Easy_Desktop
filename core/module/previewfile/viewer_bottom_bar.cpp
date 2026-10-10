#include "viewer_bottom_bar.h"
#include "core/tools/trans/trans_sender.h"
#include "core/tools/style/styleupdate_sender.h"
#include "core/dialog/single_int_dialog.h"
#include "core/nostylecontrol/no_style_scrollbar.h"
#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QSignalBlocker>
#include <QFontMetrics>

namespace
{
    const int kLayoutSingle = 1;
    const int kLayoutDouble = 2;
    const int kLayoutAll    = 0;
    const int kLayoutCustom = -1;
}

BottomBar_RotatedLabel::BottomBar_RotatedLabel(QWidget *parent)
    : QLabel(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}
void BottomBar_RotatedLabel::setSizingText(const QString &t)
{
    QFontMetrics fm(font());
    if (fm.horizontalAdvance(t) <= fm.horizontalAdvance(m_sizingText))
    {
        return;
    }
    m_sizingText = t;
    updateFixedSize();
}
void BottomBar_RotatedLabel::forceSizingText(const QString &t)
{
    if (m_sizingText == t)
    {
        updateFixedSize();
        return;
    }
    m_sizingText = t;
    updateFixedSize();
}
QString BottomBar_RotatedLabel::sizingText() const
{
    return m_sizingText;
}
void BottomBar_RotatedLabel::setTextRotation(int r)
{
    if (textRotation == r)
    {
        return;
    }
    textRotation = r;
    updateFixedSize();
}
void BottomBar_RotatedLabel::updateFixedSize()
{
    QFontMetrics fm(font());
    const QString measure = m_sizingText.isEmpty() ? text() : m_sizingText;
    const int textW = fm.horizontalAdvance(measure);
    const int textH = fm.height();

    int w, h;
    if (textRotation == 0)
    {
        w = textW + 8;
        h = textH + 6;
    }
    else
    {
        w = textH + 6;
        h = textW + 8;
    }
    setFixedSize(w, h);
}
void BottomBar_RotatedLabel::paintEvent(QPaintEvent *event)
{
    if (textRotation == 0)
    {
        QLabel::paintEvent(event);
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QString t = text();
    if (t.isEmpty())
    {
        return;
    }

    p.translate(rect().center());
    p.rotate(textRotation);

    QFontMetrics fm(font());
    const QRect textRect = fm.boundingRect(t);
    const QRect drawRect(-textRect.width() / 2 - 2,
                         -textRect.height() / 2,
                         textRect.width() + 4,
                         textRect.height());

    p.setPen(palette().color(QPalette::WindowText));
    p.setFont(font());
    p.drawText(drawRect, Qt::AlignCenter, t);
}
QSize BottomBar_RotatedLabel::sizeHint() const
{
    return size();
}
QSize BottomBar_RotatedLabel::minimumSizeHint() const
{
    return size();
}

BottomBar_RotatedComboBox::BottomBar_RotatedComboBox(QWidget *parent,
                                                     QColor *bg_color,
                                                     QColor *text_color,
                                                     QColor *hover_text_color,
                                                     QColor *disabled_text_color,
                                                     int *radius)
    : No_Style_ComboBox(parent)
    , m_bg_color(bg_color)
    , m_text_color(text_color)
    , m_hover_text_color(hover_text_color)
    , m_disabled_text_color(disabled_text_color)
    , m_radius(radius)
{
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover, true);
}
void BottomBar_RotatedComboBox::paintEvent(QPaintEvent *event)
{
    (void) event;

    QPainter p(this);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool hover   = underMouse() && enabled;

    QColor bg(Qt::transparent);
    if (m_bg_color != nullptr)
    {
        bg = *m_bg_color;
    }

    QColor fg(Qt::black);
    if (!enabled)
    {
        fg = (m_disabled_text_color != nullptr) ? *m_disabled_text_color : QColor(128, 128, 128);
    }
    else if (hover)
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

    const QString t = currentText();
    if (t.isEmpty())
    {
        return;
    }

    p.setPen(fg);
    p.setFont(font());

    if (textRotation == 0)
    {
        // 横排:左边文字,右边下拉箭头
        const int arrowW = 16;
        const QRect textRect = r.toRect().adjusted(6, 0, -arrowW - 4, 0);
        p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, t);

        const QPointF arrowCenter(r.right() - 6 - arrowW / 2.0, r.center().y());
        QPolygonF arrow;
        arrow << QPointF(arrowCenter.x() - 4, arrowCenter.y() - 2)
              << QPointF(arrowCenter.x() + 4, arrowCenter.y() - 2)
              << QPointF(arrowCenter.x(),     arrowCenter.y() + 3);
        p.setBrush(fg);
        p.setPen(Qt::NoPen);
        p.drawPolygon(arrow);
    }
    else
    {
        // 竖排:文字旋转,箭头也在下面
        p.save();
        p.translate(r.center());
        p.rotate(textRotation);

        QFontMetrics fm(font());
        const QRect textRect = fm.boundingRect(t);
        const int arrowW = 16;
        const QRect drawRect(-textRect.width() / 2 - 2 - arrowW / 2,
                             -textRect.height() / 2,
                             textRect.width() + 4,
                             textRect.height());
        p.drawText(drawRect, Qt::AlignCenter, t);
        p.restore();

        QPolygonF arrow;
        const QPointF arrowCenter(r.center().x(), r.bottom() - 8);
        arrow << QPointF(arrowCenter.x() - 4, arrowCenter.y() - 4)
              << QPointF(arrowCenter.x() + 4, arrowCenter.y() - 4)
              << QPointF(arrowCenter.x(),     arrowCenter.y() + 3);
        p.setBrush(fg);
        p.setPen(Qt::NoPen);
        p.drawPolygon(arrow);
    }
}
QSize BottomBar_RotatedComboBox::sizeHint() const
{
    QFontMetrics fm(font());
    int maxTextW = 0;
    for (int i = 0; i < count(); ++i)
    {
        maxTextW = qMax(maxTextW, fm.horizontalAdvance(itemText(i)));
    }
    const int textH = fm.height();
    const int arrowW = 16;

    if (textRotation == 0)
    {
        return QSize(maxTextW + arrowW + 20, textH + 10);
    }
    return QSize(textH + 14, maxTextW + arrowW + 20);
}
QSize BottomBar_RotatedComboBox::minimumSizeHint() const
{
    return sizeHint();
}
void BottomBar_RotatedPushButton::setSizingText(const QString &t)
{
    QFontMetrics fm(font());
    if (fm.horizontalAdvance(t) <= fm.horizontalAdvance(m_sizingText))
    {
        return;
    }
    m_sizingText = t;
    updateFixedSize();
}
void BottomBar_RotatedPushButton::forceSizingText(const QString &t)
{
    if (m_sizingText == t)
    {
        updateFixedSize();
        return;
    }
    m_sizingText = t;
    updateFixedSize();
}
QString BottomBar_RotatedPushButton::sizingText() const
{
    return m_sizingText;
}
void BottomBar_RotatedPushButton::setTextRotation(int r)
{
    if (textRotation == r)
    {
        return;
    }
    textRotation = r;
    updateFixedSize();
}
void BottomBar_RotatedPushButton::updateFixedSize()
{
    QFontMetrics fm(font());
    const QString measure = m_sizingText.isEmpty() ? text() : m_sizingText;
    const int textW = fm.horizontalAdvance(measure);
    const int textH = fm.height();

    int w, h;
    if (textRotation == 0)
    {
        w = textW + 20;
        h = textH + 10;
    }
    else
    {
        w = textH + 10;
        h = textW + 20;
    }
    setFixedSize(w, h);
}

BottomBar_RotatedPushButton::BottomBar_RotatedPushButton(QWidget *parent,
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
void BottomBar_RotatedPushButton::paintEvent(QPaintEvent *event)
{
    (void) event;

    QPainter p(this);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool hover   = underMouse() && enabled;
    const bool pressed = isDown() && enabled;

    QColor bg(Qt::transparent);

    QColor fg(Qt::black);
    if (!enabled)
    {
        fg = (m_disabled_text_color != nullptr) ? *m_disabled_text_color : QColor(128, 128, 128);
    }
    else if (pressed || hover)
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
QSize BottomBar_RotatedPushButton::sizeHint() const
{
    QFontMetrics fm(font());
    const int textW = fm.horizontalAdvance(text());
    const int textH = fm.height();

    if (textRotation == 0)
    {
        return QSize(textW + 20, textH + 10);
    }
    return QSize(textH + 10, textW + 20);
}
QSize BottomBar_RotatedPushButton::minimumSizeHint() const
{
    return sizeHint();
}

// ==================== Viewer_Bottom_Bar ====================

Viewer_Bottom_Bar::Viewer_Bottom_Bar(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(false);
    buildUI();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &Viewer_Bottom_Bar::retranslate);
    connect(StyleUpdate_Sender::instance(), &StyleUpdate_Sender::StyleUpdate_sig, this, &Viewer_Bottom_Bar::onStyleUpdate);
    applyEdgeLayout();
    update_stylesheet();
}
void Viewer_Bottom_Bar::buildUI()
{
    setMinimumHeight(32);
    setMaximumHeight(32);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setStyleSheet("QScrollArea{background:transparent;border:none;}"
                                "QScrollArea > QWidget > QWidget{background:transparent;}");
    m_scrollArea->setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, m_scrollArea));
    m_scrollArea->setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, m_scrollArea));

    m_innerWidget = new QWidget();
    m_innerWidget->setStyleSheet("QWidget{background:transparent;}");
    m_scrollArea->setWidget(m_innerWidget);

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    outer->addWidget(m_scrollArea);

    m_layoutCombo = new BottomBar_RotatedComboBox(
        m_innerWidget,
        &bottombar_bg_color,
        &bottombar_text_color,
        &bottombar_hover_text_color,
        &bottombar_disabled_text_color,
        &bottombar_radius);
    m_layoutCombo->addItem(tr("单页"), kLayoutSingle);
    m_layoutCombo->addItem(tr("双页"), kLayoutDouble);
    m_layoutCombo->addItem(tr("全部横排"), kLayoutAll);
    m_layoutCombo->addItem(tr("n 页..."), kLayoutCustom);
    m_layoutCombo->setCurrentIndex(0);

    m_pageLabel = new BottomBar_RotatedPushButton(
            m_innerWidget,
            &bottombar_bg_color,
            &bottombar_text_color,
            &bottombar_hover_text_color,
            &bottombar_disabled_text_color,
            &bottombar_radius);
    m_pageLabel->setText(tr("设置页数: 0/0"));
    m_pageLabel->setSizingText(tr("设置页数: 0/0"));

    m_rotationSlider = new QSlider(Qt::Horizontal, m_innerWidget);
    m_rotationSlider->setRange(-180, 180);
    m_rotationSlider->setValue(0);

    m_angleLabel = new BottomBar_RotatedPushButton(
            m_innerWidget,
            &bottombar_bg_color,
            &bottombar_text_color,
            &bottombar_hover_text_color,
            &bottombar_disabled_text_color,
            &bottombar_radius);
    m_angleLabel->setText(tr("设置角度: 0°"));
    m_angleLabel->setSizingText(tr("设置角度: -180°"));

    m_resetBtn = new BottomBar_RotatedPushButton(
        m_innerWidget,
        &bottombar_bg_color,
        &bottombar_text_color,
        &bottombar_hover_text_color,
        &bottombar_disabled_text_color,
        &bottombar_radius);
    m_resetBtn->setText(tr("重置"));

    connect(m_layoutCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Viewer_Bottom_Bar::onLayoutChanged);
    connect(m_rotationSlider, &QSlider::valueChanged, this, &Viewer_Bottom_Bar::onRotationValueChanged);
    connect(m_rotationSlider, &QSlider::sliderPressed, this, &Viewer_Bottom_Bar::rotationSliderPressed);
    connect(m_rotationSlider, &QSlider::sliderReleased, this, &Viewer_Bottom_Bar::rotationSliderReleased);
    connect(m_resetBtn, &QPushButton::clicked, this, &Viewer_Bottom_Bar::onResetClicked);
    connect(m_pageLabel, &QPushButton::clicked, this, &Viewer_Bottom_Bar::onPageLabelClicked);
    connect(m_angleLabel, &QPushButton::clicked, this, &Viewer_Bottom_Bar::onAngleLabelClicked);
}
int Viewer_Bottom_Bar::verticalMaxWidth() const
{
    QFontMetrics fm(bottombar_font);
    const int itemW = fm.height() + 20;
    int maxW = itemW;
    if (m_layoutCombo != nullptr)
    {
        maxW = qMax(maxW, m_layoutCombo->sizeHint().width());
    }
    if (m_pageLabel != nullptr)
    {
        maxW = qMax(maxW, m_pageLabel->sizeHint().width());
    }
    if (m_angleLabel != nullptr)
    {
        maxW = qMax(maxW, m_angleLabel->sizeHint().width());
    }
    if (m_resetBtn != nullptr)
    {
        maxW = qMax(maxW, m_resetBtn->sizeHint().width());
    }
    return maxW;
}
void Viewer_Bottom_Bar::setDockEdge(int edge)
{
    m_dockEdge = edge;
    applyEdgeLayout();
}
int Viewer_Bottom_Bar::dockEdge() const
{
    return m_dockEdge;
}
void Viewer_Bottom_Bar::applyEdgeLayout()
{
    const bool vertical = (m_dockEdge == 2 || m_dockEdge == 3);

    // 彻底销毁旧布局
    if (m_mainLayout != nullptr)
    {
        QLayoutItem *item = nullptr;
        while ((item = m_mainLayout->takeAt(0)) != nullptr)
        {
            delete item;
        }
        delete m_mainLayout;
        m_mainLayout = nullptr;
    }

    m_mainLayout = new QBoxLayout(vertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight, m_innerWidget);
    m_mainLayout->setSpacing(vertical ? 6 : 8);
    m_mainLayout->setContentsMargins(vertical ? 6 : 6,
                                     vertical ? 6 : 2,
                                     vertical ? 6 : 6,
                                     vertical ? 6 : 2);

    if (vertical)
    {
        m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    }
    else
    {
        m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }

    // 设置旋转角度,并通知控件重算 sizeHint
    m_layoutCombo->textRotation = vertical ? -90 : 0;
    m_pageLabel->setTextRotation(vertical ? -90 : 0);    // 内部会调 setFixedSize
    m_angleLabel->setTextRotation(vertical ? -90 : 0);   // 同上
    m_resetBtn->textRotation    = vertical ? -90 : 0;

    m_layoutCombo->updateGeometry();
    m_resetBtn->updateGeometry();

    // 布局:靠 sizeHint 自动决定尺寸
    m_layoutCombo->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_pageLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_angleLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_resetBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    m_layoutCombo->setVisible(m_showPageControls);
    m_pageLabel->setVisible(m_showPageControls);
    m_angleLabel->setVisible(true);
    m_resetBtn->setVisible(true);

    if (vertical)
    {
        m_mainLayout->addWidget(m_layoutCombo, 0, Qt::AlignHCenter);
        m_mainLayout->addWidget(m_pageLabel, 0, Qt::AlignHCenter);

        m_rotationSlider->setOrientation(Qt::Vertical);
        m_rotationSlider->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        m_rotationSlider->setMinimumWidth(0);
        m_rotationSlider->setMaximumWidth(QWIDGETSIZE_MAX);
        m_rotationSlider->setMinimumHeight(120);
        m_rotationSlider->setMaximumHeight(QWIDGETSIZE_MAX);
        m_mainLayout->addWidget(m_rotationSlider, 1, Qt::AlignHCenter);

        m_mainLayout->addWidget(m_angleLabel, 0, Qt::AlignHCenter);
        m_mainLayout->addWidget(m_resetBtn, 0, Qt::AlignHCenter);

        const int w = verticalMaxWidth() + 12;
        setMinimumWidth(w);
        setMaximumWidth(w);
        setMinimumHeight(0);
        setMaximumHeight(QWIDGETSIZE_MAX);
    }
    else
    {
        m_mainLayout->addWidget(m_layoutCombo);
        m_mainLayout->addWidget(m_pageLabel);
        m_mainLayout->addStretch(1);

        m_rotationSlider->setOrientation(Qt::Horizontal);
        m_rotationSlider->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_rotationSlider->setMinimumWidth(200);
        m_rotationSlider->setMaximumWidth(QWIDGETSIZE_MAX);
        m_rotationSlider->setMinimumHeight(0);
        m_rotationSlider->setMaximumHeight(QWIDGETSIZE_MAX);
        m_mainLayout->addWidget(m_rotationSlider);

        m_mainLayout->addWidget(m_angleLabel);
        m_mainLayout->addWidget(m_resetBtn);

        setMinimumWidth(0);
        setMaximumWidth(QWIDGETSIZE_MAX);
        setMinimumHeight(32);
        setMaximumHeight(32);
    }

    m_mainLayout->activate();
    m_innerWidget->adjustSize();
    m_innerWidget->updateGeometry();

    updateGeometry();
    update_stylesheet();
}
QSize Viewer_Bottom_Bar::sizeHint() const
{
    if (m_dockEdge == 2 || m_dockEdge == 3)
    {
        const int w = const_cast<Viewer_Bottom_Bar *>(this)->verticalMaxWidth() + 12;
        return QSize(w, 260);
    }
    return QSize(400, 32);
}
void Viewer_Bottom_Bar::setShowPageControls(bool show)
{
    m_showPageControls = show;
    applyEdgeLayout();
}
bool Viewer_Bottom_Bar::showPageControls() const
{
    return m_showPageControls;
}
void Viewer_Bottom_Bar::setPageCount(int count)
{
    m_pageCount = count;
    m_pageLabel->forceSizingText(tr("设置页数: %1/%1").arg(count));
    updatePageLabel();
}
void Viewer_Bottom_Bar::setCurrentPage(int page)
{
    m_currentPage = page;
    updatePageLabel();
}
int Viewer_Bottom_Bar::currentPage() const
{
    return m_currentPage;
}
void Viewer_Bottom_Bar::setPagesPerRow(int n)
{
    if (n == m_pagesPerRow)
    {
        return;
    }
    m_pagesPerRow = n;
    if (n > 2)
    {
        m_customN = n;
    }
    applyPagesPerRowToCombo(n);
}
int Viewer_Bottom_Bar::pagesPerRow() const
{
    return m_pagesPerRow;
}
void Viewer_Bottom_Bar::setRotationSlider(qreal deg)
{
    const int v = qRound(deg);
    QSignalBlocker b(m_rotationSlider);
    m_rotationSlider->setValue(v);
    updateAngleLabel(v);
}
qreal Viewer_Bottom_Bar::rotationDegrees() const
{
    return static_cast<qreal>(m_rotationSlider->value());
}
void Viewer_Bottom_Bar::applyPagesPerRowToCombo(int n)
{
    int data = kLayoutSingle;
    if (n == 0)
    {
        data = kLayoutAll;
    }
    else if (n == 1)
    {
        data = kLayoutSingle;
    }
    else if (n == 2)
    {
        data = kLayoutDouble;
    }
    else
    {
        data = kLayoutCustom;
    }
    const int idx = m_layoutCombo->findData(data);
    if (idx < 0)
    {
        return;
    }
    m_suppressLayoutSignal = true;
    m_layoutCombo->setCurrentIndex(idx);
    if (data == kLayoutCustom)
    {
        m_layoutCombo->setItemText(idx, tr("n 页(%1)").arg(n));
    }
    m_suppressLayoutSignal = false;
    m_layoutCombo->updateGeometry();
    m_layoutCombo->update();
}
void Viewer_Bottom_Bar::onLayoutChanged(int index)
{
    if (m_suppressLayoutSignal)
    {
        return;
    }
    const int data = m_layoutCombo->itemData(index).toInt();
    if (data == kLayoutCustom)
    {
        promptForCustomN();
        return;
    }
    if (data == kLayoutSingle)
    {
        m_pagesPerRow = 1;
    }
    else if (data == kLayoutDouble)
    {
        m_pagesPerRow = 2;
    }
    else if (data == kLayoutAll)
    {
        m_pagesPerRow = 0;
    }
    emit pagesPerRowChanged(m_pagesPerRow);
}
void Viewer_Bottom_Bar::promptForCustomN()
{
    const int idx = m_layoutCombo->findData(kLayoutCustom);
    int curN = m_customN;
    Single_Int_Dialog::showDialog(nullptr,
        {"设置页数", "设置每行页数", "每行页数 >= 3:", staticMetaObject.className()},
        {tr("设置页数"), tr("设置每行页数"), tr("每行页数 >= 3:")},
        {3, curN, 3, 10},
        [this, idx](int v)
        {
            m_customN = v;
            m_pagesPerRow = v;
            if (idx >= 0)
            {
                m_layoutCombo->setItemText(idx, tr("n 页(%1)").arg(v));
            }
            m_layoutCombo->updateGeometry();
            m_layoutCombo->update();
            emit pagesPerRowChanged(v);
        },
        [this, idx]()
        {
            applyPagesPerRowToCombo(m_pagesPerRow);
            if (idx >= 0 && m_pagesPerRow > 2)
            {
                m_layoutCombo->setItemText(idx, tr("n 页(%1)").arg(m_pagesPerRow));
            }
        });
}
void Viewer_Bottom_Bar::onRotationValueChanged(int value)
{
    updateAngleLabel(value);
    emit rotationChanged(static_cast<qreal>(value));
}
void Viewer_Bottom_Bar::onResetClicked()
{
    m_rotationSlider->setValue(0);
}
void Viewer_Bottom_Bar::onPageLabelClicked()
{
    if (m_pageCount <= 0)
    {
        return;
    }
    int cur = m_currentPage;
    if (cur < 1)
    {
        cur = 1;
    }
    if (cur > m_pageCount)
    {
        cur = m_pageCount;
    }
    Single_Int_Dialog::showDialog(nullptr,
        {"跳转页面", "跳转到页面", "页码 (1~%1):", staticMetaObject.className()},
        {tr("跳转页面"), tr("跳转到页面"), tr("页码 (1~%1):")},
        {1, cur, 1, m_pageCount},
        [this](int v)
        {
            emit pageJumpRequested(v);
        },
        nullptr,
        {"", "", QString::number(m_pageCount)});
}
void Viewer_Bottom_Bar::onAngleLabelClicked()
{
    int cur = m_rotationSlider->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置角度", "设置角度", "角度 (-180~180):", staticMetaObject.className()},
        {tr("设置角度"), tr("设置角度"), tr("角度 (-180~180):")},
        {-180, cur, -180, 180},
        [this](int v)
        {
            // 触发 valueChanged → rotationChanged 信号
            m_rotationSlider->setValue(v);
        },
        nullptr);
}
void Viewer_Bottom_Bar::onStyleUpdate()
{
    update_stylesheet();
}
void Viewer_Bottom_Bar::updateAngleLabel(int value)
{
    const QString t = tr("设置角度: %1°").arg(value);
    m_angleLabel->setText(t);

    QFontMetrics fm(m_angleLabel->font());
    if (fm.horizontalAdvance(t) > fm.horizontalAdvance(m_angleLabel->sizingText()))
    {
        m_angleLabel->setSizingText(t);
    }
}
void Viewer_Bottom_Bar::updatePageLabel()
{
    const QString t = tr("设置页数: %1/%2").arg(m_currentPage).arg(m_pageCount);
    m_pageLabel->setText(t);

    QFontMetrics fm(m_pageLabel->font());
    if (fm.horizontalAdvance(t) > fm.horizontalAdvance(m_pageLabel->sizingText()))
    {
        m_pageLabel->setSizingText(t);
    }
}
void Viewer_Bottom_Bar::applyStyleToControls()
{
    // 按钮/组合框通过指针直接读取 bottombar_* 变量,只需触发重绘
    if (m_resetBtn != nullptr)
    {
        m_resetBtn->update();
    }
    if (m_layoutCombo != nullptr)
    {
        m_layoutCombo->update();
    }
}
void Viewer_Bottom_Bar::update_stylesheet()
{
    // 只给外层容器 / label / slider 设 stylesheet;按钮/组合框靠自绘
    const QString bg = bottombar_bg_color.name(QColor::HexArgb);
    const QString fg = bottombar_text_color.name(QColor::HexArgb);
    const int r = bottombar_radius;

    const QColor hl = qApp->palette().color(QPalette::Highlight);
    const QString hlStr = hl.name(QColor::HexArgb);

    QString sheet = QString(
        "Viewer_Bottom_Bar{background:%1;color:%2;border:none;border-radius:%3px;}"
        "QLabel{background:transparent;color:%2;border:none;}"
        "QScrollArea{background:transparent;border:none;}"

        "QSlider::groove:horizontal{height:4px;background:rgba(255,255,255,60);border-radius:2px;}"
        "QSlider::sub-page:horizontal{height:4px;background:rgba(255,255,255,60);border-radius:2px;}"
        "QSlider::handle:horizontal{width:12px;margin:-4px 0;background:%4;border-radius:6px;}"

        "QSlider::groove:vertical{width:4px;background:rgba(255,255,255,60);border-radius:2px;}"
        "QSlider::sub-page:vertical{width:4px;background:rgba(255,255,255,60);border-radius:2px;}"
        "QSlider::handle:vertical{height:12px;margin:0 -4px;background:%4;border-radius:6px;}"
    )
    .arg(bg).arg(fg).arg(r).arg(hlStr);

    setStyleSheet(sheet);
    setFont(bottombar_font);

    if (m_innerWidget != nullptr)
    {
        m_innerWidget->setFont(bottombar_font);
    }
    if (m_layoutCombo != nullptr)
    {
        m_layoutCombo->setFont(bottombar_font);
    }
    if (m_pageLabel != nullptr)
    {
        m_pageLabel->setFont(bottombar_font);
    }
    if (m_angleLabel != nullptr)
    {
        m_angleLabel->setFont(bottombar_font);
    }
    if (m_resetBtn != nullptr)
    {
        m_resetBtn->setFont(bottombar_font);
    }

    applyStyleToControls();

    if (m_pageLabel != nullptr)
    {
        m_pageLabel->forceSizingText(tr("设置页数: %1/%1").arg(m_pageCount));
    }
    if (m_angleLabel != nullptr)
    {
        m_angleLabel->forceSizingText(tr("设置角度: -180°"));
    }
}
void Viewer_Bottom_Bar::retranslate()
{
    QSignalBlocker b(m_layoutCombo);
    const int idxSingle = m_layoutCombo->findData(kLayoutSingle);
    const int idxDouble = m_layoutCombo->findData(kLayoutDouble);
    const int idxAll    = m_layoutCombo->findData(kLayoutAll);
    const int idxCustom = m_layoutCombo->findData(kLayoutCustom);
    if (idxSingle >= 0)
    {
        m_layoutCombo->setItemText(idxSingle, tr("单页"));
    }
    if (idxDouble >= 0)
    {
        m_layoutCombo->setItemText(idxDouble, tr("双页"));
    }
    if (idxAll >= 0)
    {
        m_layoutCombo->setItemText(idxAll, tr("全部横排"));
    }
    if (idxCustom >= 0)
    {
        if (m_pagesPerRow > 2)
        {
            m_layoutCombo->setItemText(idxCustom, tr("n 页(%1)").arg(m_pagesPerRow));
        }
        else
        {
            m_layoutCombo->setItemText(idxCustom, tr("n 页..."));
        }
    }
    m_resetBtn->setText(tr("重置"));
    m_pageLabel->forceSizingText(tr("设置页数: %1/%1").arg(m_pageCount));
    m_angleLabel->forceSizingText(tr("设置角度: -180°"));
    updateAngleLabel(m_rotationSlider->value());
    updatePageLabel();
    applyEdgeLayout();
}
void Viewer_Bottom_Bar::H_save(QSettings *settings, const QString &token) const
{
    if (bottombar_bg_color.rgba() != QColor(255, 255, 255, 50).rgba()) settings->setValue(token + "bottombar_bg_color", bottombar_bg_color.rgba());
    if (bottombar_text_color.rgba() != QColor(0, 0, 0, 255).rgba()) settings->setValue(token + "bottombar_text_color", bottombar_text_color.rgba());
    if (bottombar_hover_text_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue(token + "bottombar_hover_text_color", bottombar_hover_text_color.rgba());
    if (bottombar_disabled_text_color.rgba() != QColor(0, 0, 0, 0).rgba()) settings->setValue(token + "bottombar_disabled_text_color", bottombar_disabled_text_color.rgba());
    if (bottombar_radius != 10) settings->setValue(token + "bottombar_radius", bottombar_radius);
    settings->setValue(token + "bottombar_font",                bottombar_font);

    if (m_pagesPerRow != 1) settings->setValue(token + "bottombar_pages_per_row", m_pagesPerRow);
    if (m_customN != 3) settings->setValue(token + "bottombar_custom_n", m_customN);
    if (m_dockEdge != 1) settings->setValue(token + "bottombar_dock_edge", m_dockEdge);
}
void Viewer_Bottom_Bar::H_load(QSettings *settings, const QString &token)
{
    bottombar_bg_color            = QColor::fromRgba(settings->value(token + "bottombar_bg_color",QColor(255, 255, 255, 50).rgba()).toUInt());
    bottombar_text_color          = QColor::fromRgba(settings->value(token + "bottombar_text_color",QColor(0, 0, 0, 255).rgba()).toUInt());
    bottombar_hover_text_color    = QColor::fromRgba(settings->value(token + "bottombar_hover_text_color",QColor(0, 170, 255, 255).rgba()).toUInt());
    bottombar_disabled_text_color = QColor::fromRgba(settings->value(token + "bottombar_disabled_text_color",QColor(0, 0, 0, 0).rgba()).toUInt());
    bottombar_radius              = settings->value(token + "bottombar_radius",10).toInt();
    bottombar_font                = settings->value(token + "bottombar_font",   bottombar_font).value<QFont>();

    m_customN = settings->value(token + "bottombar_custom_n",3).toInt();
    const int n = settings->value(token + "bottombar_pages_per_row",1).toInt();
    m_pagesPerRow = n;
    applyPagesPerRowToCombo(n);

    const int edge = settings->value(token + "bottombar_dock_edge",1).toInt();
    if (edge >= 0 && edge <= 3)
    {
        m_dockEdge = edge;
    }
    applyEdgeLayout();

    update_stylesheet();
}
