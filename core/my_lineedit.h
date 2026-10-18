#ifndef MY_LINEEDIT_H
#define MY_LINEEDIT_H
#include "basic_widget.h"
#include <QTextEdit>
#include <QStatusBar>
#include "core/nostylecontrol/no_style_lineedit.h"
#include <QFontDatabase>
#include <QSet>
#include "core/dialog/textedit_appearance_dialog.h"
#include "core/module/textedit/mark_rule_highlighter.h"
class Basic_TextEdit;
class SearchBar : public QWidget
{
    Q_OBJECT
public:
    explicit SearchBar(Basic_TextEdit *editor, QWidget *parent = nullptr);
    void showSearchBar();
    void hideSearchBar();
    QString findText() const;
    QString replaceText() const;
    void setfindText(QString &text);
    void update_stylesheet();
public:
    int    btn_radius              = 10                      ;
    QColor btn_text_color          = QColor(240, 240, 240)   ;
    QColor btn_disabled_text_color = QColor(128, 128, 128)   ;
    QColor btn_color               = QColor(60, 60, 60)      ;
    QColor btn_hover_color         = QColor(80, 80, 80)      ;
    QColor btn_pressed_color       = QColor(44, 123, 182)    ;
    QColor lineEdit_hover_color    = QColor(0, 170, 255, 255);
    int    hover_border            = 1                       ;
    QColor lineEdit_text_color     = QColor(240, 240, 240)   ;
signals:
    void findNext();
    void findPrevious();
    void replaceCurrent();
    void replaceAll();
    void visibilityChanged(bool visible);
private slots:
    void onTextChanged(const QString &text);
    void onCaseSensitiveToggled(bool checked);
    void onWholeWordToggled(bool checked);
protected:
    void keyPressEvent(QKeyEvent *event) override;
private:
    Basic_TextEdit *m_editor = nullptr;
    QLineEdit *m_findEdit = new No_Style_LineEdit(this);
    QLineEdit *m_replaceEdit = new No_Style_LineEdit(this);

    QLabel *findLabel = new Trans_Label(tr("查找:"), "查找:", this->metaObject()->className(), this);
    QLabel *replaceLabel = new Trans_Label(tr("替换为:"), "替换为:", this->metaObject()->className(), this);

    QPushButton *m_prevBtn = new Trans_PushButton(tr("上一项"), "上一项", this->metaObject()->className(), this);
    QPushButton *m_nextBtn = new Trans_PushButton(tr("下一项"), "下一项", this->metaObject()->className(), this);
    QPushButton *m_replaceBtn = new Trans_PushButton(tr("替换"), "替换", this->metaObject()->className(), this);
    QPushButton *m_replaceAllBtn = new Trans_PushButton(tr("全部替换"), "全部替换", this->metaObject()->className(), this);
    QPushButton *m_closeBtn = new Trans_PushButton(tr("×"), "×", this->metaObject()->className(), this);
    QCheckBox *m_caseSensitive = new Trans_CheckBox(tr("区分大小写"), "区分大小写", this->metaObject()->className(), this);
    QCheckBox *m_wholeWord = new Trans_CheckBox(tr("全词匹配"), "全词匹配", this->metaObject()->className(), this);
};
class Basic_TextEdit : public QTextEdit
{
    Q_OBJECT
public:
    explicit Basic_TextEdit(QWidget *parent);
    void H_save(QSettings *settings, QString Token, bool no_text = false);
    void H_load(QSettings *settings, QString Token, bool no_text = false);
    void H_save_no_text(QSettings *settings, QString Token);
    void H_load_no_text(QSettings *settings, QString Token);
    void reset_Cursor_Format();
    void set_Basic_Font(QFont font);
    void force_use_basic_format();
    void clear_marks();

signals:
    void window_contextmenu(QPoint pos);
private:
    QMenu *extra_menu = new Trans_Menu(tr("标注"), "标注", this->metaObject()->className(), this);
    QAction *clear_style_action = new Trans_Action(tr("清除格式"), "清除格式", this->metaObject()->className(), this);
    QAction *record_style_action = new Trans_Action(tr("记录格式"), "记录格式", this->metaObject()->className(), this);
    QAction *set_style_action = new Trans_Action(tr("应用[记录格式]"), "应用[记录格式]", this->metaObject()->className(), this);
    QMenu *set_Aa_action = new Trans_Menu(tr("设置大小写"), "设置大小写", this->metaObject()->className(), this);
    QAction *set_Top_A_action = new Trans_Action(tr("首字母大写"), "首字母大写", this->metaObject()->className(), this);
    QAction *set_A_action = new Trans_Action(tr("大写"), "大写", this->metaObject()->className(), this);
    QAction *set_a_action = new Trans_Action(tr("小写"), "小写", this->metaObject()->className(), this);
    QAction *format_set_font = new Trans_Action(tr("设置字体"), "设置字体", this->metaObject()->className(), this);
    QAction *format_set_font_color = new Trans_Action(tr("设置字体颜色"), "设置字体颜色", this->metaObject()->className(), this);
    QAction *format_set_background_color = new Trans_Action(tr("设置背景颜色"), "设置背景颜色", this->metaObject()->className(), this);
    QAction *set_font_I = new Trans_Action(tr("斜体"), "斜体", this->metaObject()->className(), this);
    QAction *set_font_B = new Trans_Action(tr("粗体"), "粗体", this->metaObject()->className(), this);
    QAction *set_font_UnderLine = new Trans_Action(tr("下划线"), "下划线", this->metaObject()->className(), this);
    QAction *set_font_strikeOut = new Trans_Action(tr("删除线"), "删除线", this->metaObject()->className(), this);

    QMenu *set_control_menu = new Trans_Menu(tr("设置控件"), "设置控件", this->metaObject()->className(), this);
    QAction *set_image_size_action = new Trans_Action(tr("修改图片大小"), "修改图片大小", this->metaObject()->className(), this);
    QMenu *set_table = new Trans_Menu(tr("设置表格"), "设置表格", this->metaObject()->className(), this);
    QAction *set_table_size_action = new Trans_Action(tr("修改表格大小"), "修改表格大小", this->metaObject()->className(), this);
    QAction *merge_cells_action = new Trans_Action(tr("合并单元格"), "合并单元格", this->metaObject()->className(), this);
    QAction *split_cells_action = new Trans_Action(tr("拆分单元格"), "拆分单元格", this->metaObject()->className(), this);

    QMenu *insert_menu = new Trans_Menu(tr("插入"), "插入", this->metaObject()->className(), this);
    QAction *insert_image_action = new Trans_Action(tr("图片"), "图片", this->metaObject()->className(), this);
    QAction *insert_table_action = new Trans_Action(tr("插入表格"), "插入表格", this->metaObject()->className(), this);

    QMenu *extra_mode = new Trans_Menu(tr("模式"), "模式", this->metaObject()->className(), this);
    QAction *auto_turn_line_action = new Trans_Action(tr("自动换行"), "自动换行", this->metaObject()->className(), this);
    QAction *read_only_action = new Trans_Action(tr("只读"), "只读", this->metaObject()->className(), this);
    QAction *insert_mode_action = new Trans_Action(tr("插入模式"), "插入模式", this->metaObject()->className(), this);
    QAction *wheel_change_size_action = new Trans_Action(tr("Ctrl+滚轮修改大小"), "Ctrl+滚轮修改大小", this->metaObject()->className(), this);
    QAction *center_paste_action = new Trans_Action(tr("鼠标中键粘贴"), "鼠标中键粘贴", this->metaObject()->className(), this);

    QMenu *set_apperance_menu = new Trans_Menu(tr("设置外观"), "设置外观", this->metaObject()->className(), this);
    QAction *show_line_num_action = new Trans_Action(tr("显示行数"), "显示行数", this->metaObject()->className(), this);
    QMenu *set_show_line_pos_menu = new Trans_Menu(tr("设置行数区位置"), "设置行数区位置", this->metaObject()->className(), this);
    QAction *set_show_line_pos_left_action = new Trans_Action(tr("左"), "左", this->metaObject()->className(), this);
    QAction *set_show_line_pos_right_action = new Trans_Action(tr("右"), "右", this->metaObject()->className(), this);
    QAction *set_show_status_bar = new Trans_Action(tr("显示状态栏"), "显示状态栏", this->metaObject()->className(), this);

    QAction *set_control_style_action = new Trans_Action(tr("设置控件外观"), "设置控件外观", this->metaObject()->className(), this);
    QAction *set_doc_appearance_action = new Trans_Action(tr("设置文档外观"), "设置文档外观", this->metaObject()->className(), this);

    QAction *set_basic_format_action = new Trans_Action(tr("设置基态格式"), "设置基态格式", this->metaObject()->className(), this);

    QAction *force_use_basic_format_action = new Trans_Action(tr("强制应用基态格式"), "强制应用基态格式", this->metaObject()->className(), this);


    QAction *search_for_text_action = new Trans_Action(tr("查找与替换"), "查找与替换", this->metaObject()->className(), this);
    QAction *jump_to_line = new Trans_Action(tr("跳到行"), "跳到行", this->metaObject()->className(), this);

    QMenu  *file_IO_control_menu = new Trans_Menu(tr("文件管理"), "文件管理", this->metaObject()->className(), this);
    QAction *Input_file_action = new Trans_Action(tr("导入文件"), "导入文件", this->metaObject()->className(), this);
    QAction *Output_file_action = new Trans_Action(tr("导出文件"), "导出文件", this->metaObject()->className(), this);

    QMenu *mark_rule_menu = new Trans_Menu(tr("自动标记规则"), "自动标记规则", this->metaObject()->className(), this);
    QAction *load_mark_rule_action = new Trans_Action(tr("加载标记规则"), "加载标记规则", this->metaObject()->className(), this);
    QAction *clear_mark_rule_action = new Trans_Action(tr("清空标记规则"), "清空标记规则", this->metaObject()->className(), this);
    QMenu *provide_mark_rule_menu = new Trans_Menu(tr("现成标记规则"), "现成标记规则", this->metaObject()->className(), this);
    QAction *load_cpp11_mark_rule_action = new Trans_Action(tr("C++11标记规则(QC风格)"), "C++11标记规则(QC风格)", this->metaObject()->className(), this);
    QAction *load_ini_mark_rule_action = new Trans_Action(tr("ini标记规则"), "ini标记规则", this->metaObject()->className(), this);

    QAction *window_control = new Trans_Action(tr("窗口控制菜单"), "窗口控制菜单", this->metaObject()->className(), this);
    QTextCharFormat basic_format;//这个是记录用的
    QTextCharFormat BTE_basic_format;
    QImage save_image;
    bool lineArea_left = true;
    bool had_selected = false;
    void self_contextMenuEvent(const QPoint &pos);
    void Add_Action(QMenu *menu);
    void Added_Action_Func(QAction *action, QPoint pos);
    void insertFromMimeData(const QMimeData *source) override;
    void insertImage(const QImage &image);
    void self_copy();
    bool isSelectionImage();
    bool isSelectionTable();
    void first_cut();
    void second_cut();
    QTextCharFormat Basic_format_Set(QTextCharFormat format);
    void ZoomIn();
    void ZoomOut();
private:
    virtual void mouseMoveEvent(QMouseEvent *event) override;
    virtual void mousePressEvent(QMouseEvent *event) override;
    virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void keyPressEvent(QKeyEvent *event) override;
    virtual void wheelEvent(QWheelEvent *event) override;
    virtual void inputMethodEvent(QInputMethodEvent *event) override;
private:
    bool m_caseSensitive = false;
    bool m_wholeWord = false;
    int m_currentMatchIndex = -1;
    SearchBar *m_searchBar = new SearchBar(this, this);
    QList<QTextEdit::ExtraSelection> m_searchHighlights;
    QList<QTextCursor> m_matchCursors;
    void updateSearchHighlights();
    void mergeAndSetExtraSelections();
public:
    void performSearch(bool moveToFirst = true);
    void refreshSearchHighlights();
    void goToNextMatch();
    void goToPrevMatch();
    void replaceCurrentMatch();
    void replaceAllMatches();
    void setSearchOptions(bool caseSensitive, bool wholeWord);
    QString getSearchText() const;
    QString getReplaceText() const;
    void setSearchBarVisible(bool visible);
private:
    void updateColumnSelection();
    void clearColumnSelection();
    void NormalSelection();
    QTextCursor Column_start_cursor;
    QTextCursor Column_end_cursor;
    QVector<QTextCursor> m_columnCursors;
    QList<QTextEdit::ExtraSelection> extraSelections_list;
private:
    class LineNumberArea : public QWidget
    {
    public:
        LineNumberArea(Basic_TextEdit *editor);
        QSize sizeHint() const override;
    protected:
        void paintEvent(QPaintEvent *event) override;
        virtual void mouseReleaseEvent(QMouseEvent *event) override;
    private:
        Basic_TextEdit *textEdit = nullptr;
    };
    friend class LineNumberArea;
public:
    void updateLineNumberAreaWidth();
private:
    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent *event);
    LineNumberArea *lineNumberArea = new LineNumberArea(this);
protected:
    virtual void resizeEvent(QResizeEvent *event) override;
private:
    QSet<int> markedLines;
private:
    QStatusBar *m_statusBar = new QStatusBar(this);
    QLabel *statusLabel = new QLabel(this);
public:
    void updateStatusBar_style();
    void updateStatusBar();
    void update_stylesheet();

    // 文档外观(由外部读写,改后调用 update_stylesheet)
    QColor doc_bg_color = QColor(255, 255, 255, 0);
    int    doc_radius   = 5;
private:
    QColor selection_color         = QColor(0, 100, 255, 80);//Alt列选择颜色
    QColor lineArea_bg_color       = QColor(240,240,240,100);//行数区背景色
    int    lineArea_radius         = 10;//行数区圆角
    QColor line_mark_color         = QColor(255, 0, 0, 255);//行标注颜色
    QColor line_text_color         = QColor(30, 30, 30, 255);//行数区文字颜色
    QColor search_color            = QColor(255, 255, 0, 255);//查找与替换颜色[非选中]
    QColor search_and_select_color = QColor(0, 129, 255, 255);//查找与替换颜色[选中]
    int    statusBar_radius        = 7;//状态栏圆角
    QColor statusBar_text_color    = QColor(30, 30, 30, 255);//状态栏字体颜色
    QColor statusBar_bg_color      = QColor(240,240,240,150);//状态栏背景色
    char mm_padding[4];
    QFont  control_Font            = QFontDatabase::systemFont(QFontDatabase::FixedFont);//控件字体

    QColor current_line_text_color = QColor(0, 170, 255, 255);//行数区当前行文字颜色
private:
    Mark_Rule_Highlighter *m_mark_rule_highlighter = nullptr;
    QString m_current_mark_rule_path;
public:
    void load_mark_rules(const QString &path);
    void clear_mark_rules();
};
class My_LineEdit : public Basic_Widget
{
    Q_OBJECT
public:
    explicit My_LineEdit(QWidget *parent);
    ~My_LineEdit();
    QList<My_LineEdit *> *my_lineedit_list;
    virtual void save(QSettings *settings);
    virtual void load(QSettings *settings);
private:
    Basic_TextEdit *textEdit = new Basic_TextEdit(this->get_self());
private:
    void contextMenuEvent(QContextMenuEvent *event);
    virtual void wheelEvent(QWheelEvent *event);
};
#endif // MY_LINEEDIT_H
