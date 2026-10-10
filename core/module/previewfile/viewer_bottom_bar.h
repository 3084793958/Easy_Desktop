#ifndef VIEWER_BOTTOM_BAR_H
#define VIEWER_BOTTOM_BAR_H

#include <QWidget>
#include <QLabel>
#include <QSlider>
#include <QPushButton>
#include <QBoxLayout>
#include <QScrollArea>
#include <QFont>
#include <QFontDatabase>
#include <QColor>
#include <QSettings>

#include "core/nostylecontrol/no_style_combobox.h"

class BottomBar_RotatedLabel : public QLabel
{
public:
    int textRotation = 0;
    explicit BottomBar_RotatedLabel(QWidget *parent = nullptr);

    void setSizingText(const QString &t);
    void forceSizingText(const QString &t);
    QString sizingText() const;
    void setTextRotation(int r);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override;

private:
    void updateFixedSize();
    QString m_sizingText;
};

class BottomBar_RotatedComboBox : public No_Style_ComboBox
{
public:
    int textRotation = 0;
    explicit BottomBar_RotatedComboBox(QWidget *parent = nullptr, QColor *bg_color = nullptr, QColor *text_color = nullptr, QColor *hover_text_color  = nullptr, QColor *disabled_text_color = nullptr, int *radius = nullptr);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override;
private:
    QColor *m_bg_color            = nullptr;
    QColor *m_text_color          = nullptr;
    QColor *m_hover_text_color    = nullptr;
    QColor *m_disabled_text_color = nullptr;
    int    *m_radius              = nullptr;
};

class BottomBar_RotatedPushButton : public QPushButton
{
public:
    int textRotation = 0;
    explicit BottomBar_RotatedPushButton(QWidget *parent = nullptr, QColor *bg_color = nullptr, QColor *text_color = nullptr, QColor *hover_text_color  = nullptr, QColor *disabled_text_color = nullptr, int *radius = nullptr);
    QSize sizeHint() const override;

    void setSizingText(const QString &t);
    void forceSizingText(const QString &t);
    QString sizingText() const;
    void setTextRotation(int r);

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override;

private:
    void updateFixedSize();
    QString m_sizingText;
    QColor *m_bg_color            = nullptr;
    QColor *m_text_color          = nullptr;
    QColor *m_hover_text_color    = nullptr;
    QColor *m_disabled_text_color = nullptr;
    int    *m_radius              = nullptr;
};

class Viewer_Bottom_Bar : public QWidget
{
    Q_OBJECT
public:
    explicit Viewer_Bottom_Bar(QWidget *parent = nullptr);

    void setShowPageControls(bool show);
    bool showPageControls() const;

    void setPageCount(int count);
    void setCurrentPage(int page);
    int currentPage() const;

    void setPagesPerRow(int n);
    int pagesPerRow() const;

    void setRotationSlider(qreal deg);
    qreal rotationDegrees() const;

    void setDockEdge(int edge);
    int dockEdge() const;

    QColor bottombar_bg_color            = QColor(255, 255, 255, 50);
    QColor bottombar_text_color          = QColor(0, 0, 0, 255);
    QColor bottombar_hover_text_color    = QColor(0, 170, 255, 255);
    QColor bottombar_disabled_text_color = QColor(0, 0, 0, 0);
    int    bottombar_radius              = 10;
    QFont  bottombar_font                = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    void update_stylesheet();

    void H_save(QSettings *settings, const QString &token) const;
    void H_load(QSettings *settings, const QString &token);

    QSize sizeHint() const override;

signals:
    void pageChanged(int page);
    void pagesPerRowChanged(int n);
    void rotationChanged(qreal deg);
    void rotationSliderPressed();
    void rotationSliderReleased();
    void pageJumpRequested(int page);

private slots:
    void onLayoutChanged(int index);
    void onRotationValueChanged(int value);
    void onResetClicked();
    void onPageLabelClicked();
    void onAngleLabelClicked();
    void retranslate();
    void onStyleUpdate();

private:
    void buildUI();
    void applyEdgeLayout();
    void applyStyleToControls();
    void updateAngleLabel(int value);
    void updatePageLabel();
    void applyPagesPerRowToCombo(int n);
    void promptForCustomN();
    int  verticalMaxWidth() const;

    QScrollArea *m_scrollArea  = nullptr;
    QWidget     *m_innerWidget = nullptr;
    QBoxLayout  *m_mainLayout  = nullptr;

    BottomBar_RotatedComboBox   *m_layoutCombo    = nullptr;
    BottomBar_RotatedPushButton *m_pageLabel      = nullptr;
    QSlider                     *m_rotationSlider = nullptr;
    BottomBar_RotatedPushButton *m_angleLabel     = nullptr;
    BottomBar_RotatedPushButton *m_resetBtn       = nullptr;

    bool m_showPageControls = true;
    int  m_pageCount = 0;
    int  m_currentPage = 0;
    int  m_pagesPerRow = 1;
    int  m_customN = 3;
    int  m_dockEdge = 1;
    bool m_suppressLayoutSignal = false;
};

#endif // VIEWER_BOTTOM_BAR_H
