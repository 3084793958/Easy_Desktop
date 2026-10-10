#ifndef ANNOTATION_TOOL_MANAGER_H
#define ANNOTATION_TOOL_MANAGER_H

#include <QObject>
#include <QWidget>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QScrollArea>
#include <QBoxLayout>
#include <QPushButton>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QSettings>
#include "core/tools/trans/trans_action.h"
#include "core/module/annotation/annotation_manager.h"

class RotatedPushButton : public QPushButton
{
public:
    int textRotation = 0;

    explicit RotatedPushButton(QWidget *parent = nullptr,
                               QColor *bg_color = nullptr,
                               QColor *text_color = nullptr,
                               QColor *hover_text_color = nullptr,
                               QColor *disabled_text_color = nullptr,
                               int *radius = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor *m_bg_color            = nullptr;
    QColor *m_text_color          = nullptr;
    QColor *m_hover_text_color    = nullptr;
    QColor *m_disabled_text_color = nullptr;
    int    *m_radius              = nullptr;
};

class AnnotationTool_Manager : public QObject
{
    Q_OBJECT

public:
    enum class ToolbarEdge
    {
        Top,
        Bottom,
        Left,
        Right
    };

    explicit AnnotationTool_Manager(QWidget *viewport, Annotation_Manager *manager, QObject *parent = nullptr);
    ~AnnotationTool_Manager() override;

    QWidget *container() const;
    void setVisible(bool visible);
    bool isVisible() const;

    void setDockEdge(ToolbarEdge edge);
    ToolbarEdge dockEdge() const;

    // 顶栏样式(由挂载对象负责读写)
    QColor toolbar_bg_color            = QColor(255, 255, 255, 50);
    QColor toolbar_text_color          = QColor(0, 0, 0, 255);
    QColor toolbar_hover_text_color    = QColor(0, 170, 255, 255);
    QColor toolbar_disabled_text_color = QColor(128, 128, 128, 255);
    int    toolbar_radius              = 10;
    QFont  toolbar_font                = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    void updateToolBarStyle();
    void updateUndoRedo(bool canUndo, bool canRedo);
    void AddActions_ToMenu(QMenu *menu, QAction *before = nullptr);
    QMenu *contextMenu() const;

    void H_save(QSettings *settings, const QString &token) const;
    void H_load(QSettings *settings, const QString &token);

signals:
    void toolChanged(AnnotationTool tool);
    void colorChangeRequested();
    void widthChangeRequested();
    void zoomInRequested();
    void zoomOutRequested();
    void zoomResetRequested();
    void undoRequested();
    void redoRequested();
    void clearHistoryRequested();
    void editNoteRequested();
    void noteBgColorChangeRequested();
    void noteFontChangeRequested();
    void noteBoxSizeChangeRequested();
    void minStepChangeRequested();
    void clearPageRequested();
    void clearAllRequested();
    void saveAnnotationsRequested();
    void loadAnnotationsRequested();
    void save_user_AnnotationsRequested();
    void load_user_AnnotationsRequested();
    void toggleToolBarRequested();

private:
    void createToolBar();
    void connectSignals();
    void applyEdgeLayout();
    void applyStyleToButtons();

    QWidget *m_viewport = nullptr;
    Annotation_Manager *m_manager = nullptr;

    QWidget *m_toolBarContainer = nullptr;
    QScrollArea *m_toolBarScrollArea = nullptr;
    QWidget *m_toolBarInnerWidget = nullptr;
    QBoxLayout *m_toolBarLayout = nullptr;
    QList<RotatedPushButton *> m_buttons;

    ToolbarEdge m_edge = ToolbarEdge::Top;

    QActionGroup *m_toolGroup = new QActionGroup(this);
    QAction *m_actPan = new Trans_Action(tr("平移"), "平移", this->metaObject()->className(), this);
    QAction *m_actSelect = new Trans_Action(tr("选择"), "选择", this->metaObject()->className(), this);
    QAction *m_actHighlightPen = new Trans_Action(tr("高亮笔"), "高亮笔", this->metaObject()->className(), this);
    QAction *m_actFreehandLine = new Trans_Action(tr("自由划线"), "自由划线", this->metaObject()->className(), this);
    QAction *m_actTextNote = new Trans_Action(tr("文字注释"), "文字注释", this->metaObject()->className(), this);
    QAction *m_actImage = new Trans_Action(tr("图像标注"), "图像标注", this->metaObject()->className(), this);
    QAction *m_actEraser = new Trans_Action(tr("橡皮擦"), "橡皮擦", this->metaObject()->className(), this);

    QAction *m_actSetColor = new Trans_Action(tr("设置颜色"), "设置颜色", this->metaObject()->className(), this);
    QAction *m_actSetWidth = new Trans_Action(tr("设置大小"), "设置大小", this->metaObject()->className(), this);
    QAction *m_actSetNoteBgColor = new Trans_Action(tr("设置注释背景色"), "设置注释背景色", this->metaObject()->className(), this);
    QAction *m_actSetNoteFont = new Trans_Action(tr("设置注释字体"), "设置注释字体", this->metaObject()->className(), this);
    QAction *m_actSetNoteBoxSize = new Trans_Action(tr("设置注释框大小"), "设置注释框大小", this->metaObject()->className(), this);
    QAction *m_actSetminStep = new Trans_Action(tr("设置绘线最小步长"), "设置绘线最小步长", this->metaObject()->className(), this);

    QAction *m_actZoomIn = new Trans_Action(tr("放大"), "放大", this->metaObject()->className(), this);
    QAction *m_actZoomOut = new Trans_Action(tr("缩小"), "缩小", this->metaObject()->className(), this);
    QAction *m_actZoomReset = new Trans_Action(tr("重置缩放"), "重置缩放", this->metaObject()->className(), this);

    QAction *m_actUndo = new Trans_Action(tr("撤销"), "撤销", this->metaObject()->className(), this);
    QAction *m_actRedo = new Trans_Action(tr("重做"), "重做", this->metaObject()->className(), this);
    QAction *m_actClearHistory = new Trans_Action(tr("清空历史"), "清空历史", this->metaObject()->className(), this);

    QAction *m_actEditNote = new Trans_Action(tr("修改注释"), "修改注释", this->metaObject()->className(), this);
    QAction *m_actClearPage = new Trans_Action(tr("清除本页标注"), "清除本页标注", this->metaObject()->className(), this);
    QAction *m_actClearAll = new Trans_Action(tr("清除所有标注"), "清除所有标注", this->metaObject()->className(), this);
    QAction *m_actLoadAnnotations = new Trans_Action(tr("加载推导标注文件"), "加载推导标注文件", this->metaObject()->className(), this);
    QAction *m_actSaveAnnotations = new Trans_Action(tr("保存到推导标注文件"), "保存到推导标注文件", this->metaObject()->className(), this);
    QAction *m_actLoad_user_Annotations = new Trans_Action(tr("加载自定义标注文件"), "加载自定义标注文件", this->metaObject()->className(), this);
    QAction *m_actSave_user_Annotations = new Trans_Action(tr("另存为自定义标注文件"), "另存为自定义标注文件", this->metaObject()->className(), this);

    QAction *m_actToggleToolBar = new Trans_Action(tr("显示/隐藏工具栏"), "显示/隐藏工具栏", this->metaObject()->className(), this);

    QMenu *m_contextMenu = new QMenu();
    QMenu *m_toolMenu = new Trans_Menu(tr("工具"), "工具", this->metaObject()->className(), nullptr);
    QMenu *m_annotationMenu = new Trans_Menu(tr("标注"), "标注", this->metaObject()->className(), nullptr);
    QMenu *m_zoomMenu = new Trans_Menu(tr("缩放"), "缩放", this->metaObject()->className(), nullptr);
    QMenu *m_editMenu = new Trans_Menu(tr("编辑"), "编辑", this->metaObject()->className(), nullptr);
    QMenu *m_fileMenu = new Trans_Menu(tr("文件"), "文件", this->metaObject()->className(), nullptr);
};

#endif // ANNOTATION_TOOL_MANAGER_H
