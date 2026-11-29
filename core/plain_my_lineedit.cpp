#include "plain_my_lineedit.h"
#include "core/dialog/double_font_dialog.h"
#include "core/dialog/textedit_style_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "core/tools/trans/trans_sender.h"
#include "core/tools/style/styleupdate_sender.h"
#include "core/tools/my_x11_libs.h"
#include "core/module/textedit/markscrollbar.h"
#include <QScrollBar>
#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QColorDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QMimeData>
#include <QAbstractTextDocumentLayout>
#include <QTextCursor>
#include <QTextBlock>
#include "core/nostylecontrol/no_style_scrollbar.h"
#include "core/dialog/load_text_dialog.h"
#include <QTextStream>
#include <QMessageBox>

Basic_PlainTextEdit::Basic_PlainTextEdit(QWidget *parent)
    : QPlainTextEdit(parent)
{
    setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, this));
    setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, this));
    setCursorWidth(2);
    setWordWrapMode(QTextOption::NoWrap);
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QPlainTextEdit::customContextMenuRequested, this, &Basic_PlainTextEdit::self_contextMenuEvent);

    QFont defaultFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    setFont(defaultFont);

    BTE_basic_format.setFont(defaultFont);
    BTE_basic_format.setFontItalic(false);
    BTE_basic_format.setFontWeight(QFont::Normal);
    BTE_basic_format.setBackground(Qt::transparent);
    BTE_basic_format.setForeground(Qt::black);
    BTE_basic_format.setFontUnderline(false);
    BTE_basic_format.setFontStrikeOut(false);

    QColor viewFontColor = QColor(0, 0, 0);
    QPalette pal = palette();
    pal.setColor(QPalette::Text, viewFontColor);
    setPalette(pal);
    BTE_basic_format.setForeground(viewFontColor);

    extra_mode->addAction(auto_turn_line_action);
    auto_turn_line_action->setCheckable(true);
    auto_turn_line_action->setChecked(false);
    extra_mode->addAction(read_only_action);
    read_only_action->setCheckable(true);
    read_only_action->setChecked(false);
    extra_mode->addAction(wheel_change_size_action);
    wheel_change_size_action->setCheckable(true);
    wheel_change_size_action->setChecked(true);
    extra_mode->addAction(insert_mode_action);
    insert_mode_action->setCheckable(true);
    insert_mode_action->setChecked(false);
    extra_mode->addAction(center_paste_action);
    center_paste_action->setCheckable(true);
    center_paste_action->setChecked(true);

    set_apperance_menu->addAction(show_line_num_action);
    show_line_num_action->setCheckable(true);
    show_line_num_action->setChecked(false);
    set_show_line_pos_menu->addAction(set_show_line_pos_left_action);
    set_show_line_pos_left_action->setCheckable(true);
    set_show_line_pos_left_action->setChecked(true);
    set_show_line_pos_menu->addAction(set_show_line_pos_right_action);
    set_show_line_pos_right_action->setCheckable(true);
    set_show_line_pos_right_action->setChecked(false);
    set_apperance_menu->addMenu(set_show_line_pos_menu);
    set_apperance_menu->addSeparator();
    set_apperance_menu->addAction(set_show_status_bar);
    set_show_status_bar->setCheckable(true);
    set_show_status_bar->setChecked(false);
    set_apperance_menu->addAction(set_view_font_action);
    set_apperance_menu->addAction(set_view_font_color_action);
    set_apperance_menu->addAction(set_control_style_action);
    set_apperance_menu->addAction(set_doc_appearance_action);

    file_IO_control_menu->addAction(Input_file_action);
    file_IO_control_menu->addAction(Output_file_action);

    mark_rule_menu->addAction(load_mark_rule_action);
    mark_rule_menu->addAction(clear_mark_rule_action);
    provide_mark_rule_menu->addAction(load_cpp11_mark_rule_action);
    provide_mark_rule_menu->addAction(load_ini_mark_rule_action);
    mark_rule_menu->addMenu(provide_mark_rule_menu);

    m_mark_rule_highlighter = new Mark_Rule_Highlighter(document());

    lineNumberArea->setVisible(false);
    m_statusBar->setFixedHeight(24);
    m_statusBar->hide();
    m_statusBar->setSizeGripEnabled(false);
    statusLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_statusBar->addPermanentWidget(statusLabel, 1);

    MarkScrollBar *markBar = new MarkScrollBar(document(), &line_mark_color, &markedLines, this);
    setVerticalScrollBar(markBar);

    updateStatusBar();

    connect(this, &QPlainTextEdit::textChanged, this, &Basic_PlainTextEdit::updateLineNumberAreaWidth);
    connect(document(), &QTextDocument::blockCountChanged, this, [=]
    {
        Basic_PlainTextEdit::updateLineNumberAreaWidth();
    });
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &Basic_PlainTextEdit::updateLineNumberAreaWidth);
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [=]
    {
        if (lineNumberArea->isVisible())
            lineNumberArea->update();
    });
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &Basic_PlainTextEdit::updateStatusBar);
    connect(this, &QPlainTextEdit::selectionChanged, this, &Basic_PlainTextEdit::updateStatusBar);
    connect(this, &QPlainTextEdit::textChanged, this, &Basic_PlainTextEdit::updateStatusBar);

    m_searchBar->hide();
    connect(m_searchBar, &Plain_SearchBar::findNext, this, &Basic_PlainTextEdit::goToNextMatch);
    connect(m_searchBar, &Plain_SearchBar::findPrevious, this, &Basic_PlainTextEdit::goToPrevMatch);
    connect(m_searchBar, &Plain_SearchBar::replaceCurrent, this, &Basic_PlainTextEdit::replaceCurrentMatch);
    connect(m_searchBar, &Plain_SearchBar::replaceAll, this, &Basic_PlainTextEdit::replaceAllMatches);
    connect(m_searchBar, &Plain_SearchBar::visibilityChanged, this, &Basic_PlainTextEdit::setSearchBarVisible);

    connect(StyleUpdate_Sender::instance(), &StyleUpdate_Sender::StyleUpdate_sig, this, [=]
    {
        QColor highlight = qApp->palette().highlight().color();
        QPalette pal = palette();
        pal.setColor(QPalette::Highlight, highlight);
        setPalette(pal);
    });

    update_stylesheet();
}
int Basic_PlainTextEdit::lineNumberAreaWidth() const
{
    if (!show_line_num_action->isChecked())
    {
        return 0;
    }
    int digits = 1;
    int maxLines = document()->blockCount();
    while (maxLines >= 10)
    {
        maxLines /= 10;
        ++digits;
    }
    return 8 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits + 16;
}
void Basic_PlainTextEdit::updateLineNumberAreaWidth()
{
    if (!set_show_status_bar->isChecked())
    {
        m_statusBar->hide();
    }
    else
    {
        m_statusBar->show();
    }

    if (!show_line_num_action->isChecked())
    {
        setViewportMargins(0, 0, 0, m_statusBar->height() * m_statusBar->isVisible());
        lineNumberArea->setVisible(false);
        return;
    }

    int space = lineNumberAreaWidth();
    if (lineArea_left)
    {
        setViewportMargins(space, 0, 0, m_statusBar->height() * m_statusBar->isVisible());
    }
    else
    {
        setViewportMargins(0, 0, space, m_statusBar->height() * m_statusBar->isVisible());

    }

    lineNumberArea->setVisible(true);
    if (lineArea_left)
    {
        lineNumberArea->setGeometry(QRect(0, 0, space, height() - (m_statusBar->height() + 5) * m_statusBar->isVisible()));
    }
    else
    {
        lineNumberArea->setGeometry(QRect(this->width() - space, 0, space, height() - (m_statusBar->height() + 5) * m_statusBar->isVisible()));
    }

    if (lineNumberArea->isVisible())
    {
        lineNumberArea->update();
    }
}
void Basic_PlainTextEdit::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    (void)event;
    if (!show_line_num_action->isChecked())
    {
        return;
    }

    QPainter painter(lineNumberArea);

    int cursor_line_start_index = 0;
    int cursor_line_end = 1;
    if (extraSelections_list.isEmpty())
    {
        cursor_line_start_index = this->textCursor().block().firstLineNumber();
        cursor_line_end = cursor_line_start_index + this->textCursor().block().lineCount();
        if (!this->textCursor().hasSelection())
        {
            cursor_line_end = cursor_line_start_index + 1;
        }
        else
        {
            int start = this->textCursor().selectionStart();
            int end   = this->textCursor().selectionEnd();
            QTextDocument *doc = this->textCursor().document();
            int startBlockNum = doc->findBlock(start).blockNumber();
            int endBlockNum   = doc->findBlock(end).blockNumber();
            cursor_line_end = endBlockNum + 1;
            cursor_line_start_index = startBlockNum;
        }
    }
    else
    {
        cursor_line_start_index = extraSelections_list.first().cursor.block().firstLineNumber();
        cursor_line_end = extraSelections_list.last().cursor.block().firstLineNumber() + 1;
    }


    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= lineNumberArea->height())
    {
        if (bottom >= 0)
        {
            QString number = QString::number(blockNumber + 1);
            if (blockNumber >= cursor_line_start_index && blockNumber < cursor_line_end)
            {
                painter.setPen(current_line_text_color);
            }
            else
            {
                painter.setPen(line_text_color);
            }

            painter.setFont(lineNumberArea->font());
            if (lineArea_left)
            {
                painter.drawText(0, top, lineNumberArea->width() - 16, qRound(blockBoundingRect(block).height()), Qt::AlignRight | Qt::AlignVCenter, number);
            }
            else
            {
                painter.drawText(16, top, lineNumberArea->width() - 16 - 8, qRound(blockBoundingRect(block).height()), Qt::AlignRight | Qt::AlignVCenter, number);
            }

            if (markedLines.contains(blockNumber))
            {
                painter.setRenderHint(QPainter::Antialiasing, true);
                painter.setBrush(line_mark_color);
                painter.setPen(Qt::NoPen);
                int dotDiameter = 10;
                int dotY = top + qRound(blockBoundingRect(block).height()) / 2 - dotDiameter / 2 + 1;
                int dotX = 0;
                if (lineArea_left)
                {
                    dotX = lineNumberArea->width() - 10 - dotDiameter / 2;
                }
                else
                {
                    dotX = 3;
                }
                painter.drawEllipse(dotX, dotY, dotDiameter, dotDiameter);
            }
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }

    if (MarkScrollBar *bar = qobject_cast<MarkScrollBar *>(verticalScrollBar()))
    {
        bar->update();
    }
}
void Basic_PlainTextEdit::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    updateLineNumberAreaWidth();
    if (m_statusBar->isVisible())
    {
        m_statusBar->setGeometry(0, height() - m_statusBar->height(), width(), m_statusBar->height());
    }
    QRect editorRect = geometry();
    int x = editorRect.x() + editorRect.width() - 300 - 10;
    int y = 10;
    m_searchBar->setGeometry(x, y, 300, 140);
}
void Basic_PlainTextEdit::updateStatusBar_style()
{
    m_statusBar->setStyleSheet(QString("QStatusBar{background:rgba(%6,%7,%8,%9); color:rgba(%1,%2,%3,%4); border-radius: %5px %5px;}")
                               .arg(statusBar_text_color.red()).arg(statusBar_text_color.green()).arg(statusBar_text_color.blue()).arg(statusBar_text_color.alpha())
                               .arg(statusBar_radius)
                               .arg(statusBar_bg_color.red()).arg(statusBar_bg_color.green()).arg(statusBar_bg_color.blue()).arg(statusBar_bg_color.alpha()));
    statusLabel->setStyleSheet(QString("QLabel{background:rgba(0,0,0,0); color:rgba(%1,%2,%3,%4);}")
                               .arg(statusBar_text_color.red()).arg(statusBar_text_color.green()).arg(statusBar_text_color.blue()).arg(statusBar_text_color.alpha()));
}
void Basic_PlainTextEdit::updateStatusBar()
{
    if (!m_statusBar->isVisible())
    {
        return;
    }
    m_statusBar->setGeometry(0, height() - m_statusBar->height(), width(), m_statusBar->height());
    int totalChars = document()->characterCount() - 1;
    int totalLines = document()->blockCount();
    QTextCursor cursor = textCursor();
    int currentLine = cursor.block().blockNumber() + 1;
    int currentColumn = cursor.positionInBlock() + 1;
    int selectedChars = cursor.hasSelection() ? cursor.selectedText().length() : 0;
    QString statusText = QString(tr("选择: %1 字 | 行: %2, 列: %3 | 总字数: %4  总行数: %5"))
            .arg(selectedChars).arg(currentLine).arg(currentColumn).arg(totalChars).arg(totalLines);
    statusLabel->setText(statusText);
}
void Basic_PlainTextEdit::update_stylesheet()
{
    lineNumberArea->setStyleSheet(QString("background-color: rgba(%2,%3,%4,%5);border-radius: %1px %1px;")
                                  .arg(lineArea_radius)
                                  .arg(lineArea_bg_color.red()).arg(lineArea_bg_color.green()).arg(lineArea_bg_color.blue()).arg(lineArea_bg_color.alpha()));
    lineNumberArea->setFont(control_Font);
    QFont new_font = control_Font;
    new_font.setPixelSize(15);
    statusLabel->setFont(new_font);
    m_searchBar->setFont(new_font);

    updateColumnSelection();
    updateLineNumberAreaWidth();
    lineNumberArea->update();
    refreshSearchHighlights();
    updateStatusBar_style();
    m_searchBar->update_stylesheet();

    viewport()->setStyleSheet(QString("QWidget{background-color: rgba(%1,%2,%3,%4); border-radius: %5px;}")
                              .arg(doc_bg_color.red()).arg(doc_bg_color.green())
                              .arg(doc_bg_color.blue()).arg(doc_bg_color.alpha())
                              .arg(doc_radius));
}
void Basic_PlainTextEdit::load_mark_rules(const QString &path)
{
    if (m_mark_rule_highlighter == nullptr)
    {
        return;
    }
    QString error;
    if (!m_mark_rule_highlighter->load_from_file(path, &error))
    {
        QMessageBox::warning(this, tr("加载失败"), error);
        return;
    }
    m_current_mark_rule_path = path;
    QMessageBox::information(this, tr("加载成功"),
        tr("已加载 %1 标记规则 (版本 %2)")
        .arg(m_mark_rule_highlighter->language_name(), m_mark_rule_highlighter->rule_version()));
}
void Basic_PlainTextEdit::clear_mark_rules()
{
    if (m_mark_rule_highlighter == nullptr)
    {
        return;
    }
    m_mark_rule_highlighter->clear_rules();
    m_current_mark_rule_path.clear();
}
void Basic_PlainTextEdit::mouseMoveEvent(QMouseEvent *event)
{
    if (verticalScrollBar()->geometry().contains(event->pos()) || horizontalScrollBar()->geometry().contains(event->pos()))
    {
        setCursor(Qt::ArrowCursor);
    }

    if (QApplication::mouseButtons() & Qt::LeftButton)
    {
        Column_end_cursor = cursorForPosition(event->pos());
        if (QApplication::keyboardModifiers() & Qt::AltModifier)
        {
            updateColumnSelection();
            return;
        }
        else
        {
            clearColumnSelection();
            NormalSelection();
        }
    }
    QPlainTextEdit::mouseMoveEvent(event);
}
void Basic_PlainTextEdit::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton)
    {
        return;
    }
    if (event->button() == Qt::LeftButton)
    {
        clearColumnSelection();
        Column_start_cursor = cursorForPosition(event->pos());
        Column_end_cursor = Column_start_cursor;
    }
    QPlainTextEdit::mousePressEvent(event);
}
void Basic_PlainTextEdit::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton && center_paste_action->isChecked())
    {
        paste();
        return;
    }
    QPlainTextEdit::mouseReleaseEvent(event);
}
void Basic_PlainTextEdit::self_contextMenuEvent(const QPoint &pos)
{
    QMenu *menu = createStandardContextMenu();
    Add_Action(menu);
    QAction *res_action = menu->exec(this->viewport()->mapToGlobal(pos));
    Added_Action_Func(res_action, this->viewport()->mapToGlobal(pos));
    menu->deleteLater();
}
void Basic_PlainTextEdit::Add_Action(QMenu *menu)
{
    if (!extraSelections_list.isEmpty() && extraSelections_list[0].cursor.hasSelection())
    {
        for (int i = 0; i < menu->actions().size(); i++)
        {
            if (menu->actions()[i]->objectName() == "edit-cut")
            {
                menu->actions()[i]->setEnabled(true);
            }
            if (menu->actions()[i]->objectName() == "edit-copy")
            {
                menu->actions()[i]->setEnabled(true);
            }
        }
    }

    menu->insertMenu(menu->actions()[0], extra_mode);
    menu->insertMenu(menu->actions()[1], set_apperance_menu);
    menu->insertSeparator(menu->actions()[2]);
    menu->insertAction(menu->actions()[3], search_for_text_action);
    menu->insertAction(menu->actions()[4], jump_to_line);
    menu->insertMenu(menu->actions()[5], file_IO_control_menu);
    menu->insertMenu(menu->actions()[6], mark_rule_menu);
    menu->insertSeparator(menu->actions()[7]);
    menu->insertAction(window_control, set_doc_appearance_action);
    menu->addSeparator();
    menu->addAction(window_control);

    set_view_font_action->setEnabled(!isReadOnly());
}
void Basic_PlainTextEdit::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Insert)
    {
        setCursorWidth(insert_mode_action->isChecked() ? 8 : 2);
        event->accept();
        return;
    }

    if (event->matches(QKeySequence::Find) || (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_H))
    {
        QString text = (extraSelections_list.isEmpty() ? textCursor().selectedText() : extraSelections_list.first().cursor.selectedText());
        if (!text.isEmpty())
        {
            m_searchBar->setfindText(text);
        }
        m_searchBar->showSearchBar();
        return;
    }

    if (!extraSelections_list.isEmpty())
    {
        std::sort(extraSelections_list.begin(), extraSelections_list.end(), [](const QTextEdit::ExtraSelection &a, const QTextEdit::ExtraSelection &b)
        {
            return a.cursor.selectionStart() < b.cursor.selectionStart();
        });

        if (event->matches(QKeySequence::Copy))
        {
            QString text;
            for (const auto &sel : extraSelections_list)
            {
                text += sel.cursor.selectedText() + QChar::LineFeed;
            }
            text.chop(1);
            QApplication::clipboard()->setText(text);
            event->accept();
            return;
        }
        else if (event->matches(QKeySequence::Cut))
        {
            QString text;
            for (const auto &sel : extraSelections_list)
            {
                text += sel.cursor.selectedText() + QChar::LineFeed;
            }
            text.chop(1);
            QApplication::clipboard()->setText(text);
            if (!isReadOnly())
            {
                QTextCursor cursor = textCursor();
                cursor.beginEditBlock();
                for (auto it = extraSelections_list.rbegin(); it != extraSelections_list.rend(); ++it)
                {
                    it->cursor.removeSelectedText();
                }
                cursor.endEditBlock();
            }
            event->accept();
            return;
        }
        else if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Up || event->key() == Qt::Key_Down || event->key() == Qt::Key_Left || event->key() == Qt::Key_Right)
        {
            clearColumnSelection();
            event->accept();
            return;
        }
        else if (event->key() == Qt::Key_Backspace || event->key() == Qt::Key_Delete)
        {
            if (isReadOnly())
            {
                return;
            }
            QTextCursor cursor = textCursor();
            cursor.beginEditBlock();
            for (auto it = extraSelections_list.rbegin(); it != extraSelections_list.rend(); ++it)
            {
                QTextCursor editCursor = it->cursor;
                if (editCursor.hasSelection())
                {
                    editCursor.removeSelectedText();
                }
                else
                {
                    int pos = editCursor.position();
                    if (event->key() == Qt::Key_Backspace && pos > 0)
                    {
                        editCursor.setPosition(pos - 1);
                        editCursor.setPosition(pos, QTextCursor::KeepAnchor);
                        editCursor.removeSelectedText();
                    }
                    else if (event->key() == Qt::Key_Delete && pos < document()->characterCount() - 1)
                    {
                        editCursor.setPosition(pos + 1);
                        editCursor.setPosition(pos, QTextCursor::KeepAnchor);
                        editCursor.removeSelectedText();
                    }
                }
            }
            cursor.endEditBlock();
            event->accept();
            return;
        }
        else if (!event->text().isEmpty() && event->text()[0].isPrint())
        {
            if (isReadOnly())
            {
                return;
            }
            QString text = event->text();
            QTextCursor cursor = textCursor();
            cursor.beginEditBlock();
            if (insert_mode_action->isChecked())
            {
                for (auto &selection : extraSelections_list)
                {
                    QTextCursor c = selection.cursor;
                    if (c.hasSelection())
                    {
                        c.insertText(text);
                    }
                    else
                    {
                        int pos = c.position();
                        QChar nextChar = document()->characterAt(pos);
                        if (nextChar != QChar::ParagraphSeparator && nextChar != QChar::LineSeparator)
                        {
                            c.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1);
                            c.insertText(text);
                        }
                    }
                }
            }
            else
            {
                for (auto it = extraSelections_list.rbegin(); it != extraSelections_list.rend(); ++it)
                {
                    QTextCursor c = it->cursor;
                    if (c.hasSelection())
                    {
                        c.removeSelectedText();
                    }
                    c.insertText(text);
                }
            }
            cursor.endEditBlock();
            updateColumnSelection();
            event->accept();
            return;
        }
    }

    //非列编辑
    if (!event->text().isEmpty() && event->text()[0].isPrint())
    {
        QString text = event->text();
        QTextCursor cursor = textCursor();
        cursor.beginEditBlock();
        if (insert_mode_action->isChecked() && !cursor.hasSelection())
        {
            int pos = cursor.position();
            QChar nextChar = document()->characterAt(pos);
            if (nextChar != QChar::ParagraphSeparator && nextChar != QChar::LineSeparator)
            {
                cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1);
                cursor.insertText(text);
                cursor.endEditBlock();
                event->accept();
                return;
            }
        }
        cursor.insertText(text);
        cursor.endEditBlock();
        event->accept();
        return;
    }

    QPlainTextEdit::keyPressEvent(event);
}
void Basic_PlainTextEdit::inputMethodEvent(QInputMethodEvent *event)
{
    if (!extraSelections_list.isEmpty() && !event->commitString().isEmpty())
    {
        QString text = event->commitString();
        QTextCursor cursor = textCursor();
        cursor.beginEditBlock();
        for (auto it = extraSelections_list.rbegin(); it != extraSelections_list.rend(); ++it)
        {
            QTextCursor c = it->cursor;
            if (c.hasSelection())
            {
                c.removeSelectedText();
            }
            c.insertText(text);
        }
        cursor.endEditBlock();
        updateColumnSelection();
        event->accept();
        return;
    }
    QPlainTextEdit::inputMethodEvent(event);
}
QString Basic_PlainTextEdit::getSearchText() const
{
    return m_searchBar->findText();
}
QString Basic_PlainTextEdit::getReplaceText() const
{
    return m_searchBar->replaceText();
}
void Basic_PlainTextEdit::wheelEvent(QWheelEvent *event)
{
    if ((event->modifiers() & Qt::ControlModifier) && wheel_change_size_action->isChecked())
    {
        if (event->angleDelta().y() > 0)
        {
            ZoomIn();
        }
        else
        {
            ZoomOut();
        }
        event->accept();
    }
    else
    {
        QPlainTextEdit::wheelEvent(event);
        event->accept();
    }
}
void Basic_PlainTextEdit::updateColumnSelection()
{
    if (Column_start_cursor.isNull() || Column_end_cursor.isNull())
    {
        return;
    }

    QTextCursor cursor = textCursor();
    cursor.clearSelection();
    setTextCursor(cursor);

    QTextBlock startBlock = Column_start_cursor.block();
    QTextBlock endBlock = Column_end_cursor.block();
    int startCol = Column_start_cursor.positionInBlock();
    int endCol = Column_end_cursor.positionInBlock();
    if (startBlock.blockNumber() > endBlock.blockNumber())
    {
        qSwap(startBlock, endBlock);
    }
    int leftCol = qMin(startCol, endCol);
    int rightCol = qMax(startCol, endCol);

    extraSelections_list.clear();
    m_columnCursors.clear();

    QTextBlock block = startBlock;
    while (block.isValid())
    {
        int blockLen = block.length() - 1;
        int selStart = qMin(leftCol, blockLen);
        int selEnd = qMin(rightCol, blockLen);
        if (selStart <= selEnd)
        {
            QTextCursor c(block);
            c.setPosition(block.position() + selStart);
            c.setPosition(block.position() + selEnd, QTextCursor::KeepAnchor);
            QTextEdit::ExtraSelection extra;
            extra.cursor = c;
            extra.format.setBackground(selection_color);
            extraSelections_list.append(extra);
            QTextCursor insertCursor(block);
            insertCursor.setPosition(block.position() + selStart);
            m_columnCursors.append(insertCursor);
        }
        if (block == endBlock)
        {
            break;
        }
        block = block.next();
    }

    std::sort(extraSelections_list.begin(), extraSelections_list.end(), [](const QTextEdit::ExtraSelection &a, const QTextEdit::ExtraSelection &b)
    {
        return a.cursor.selectionStart() < b.cursor.selectionStart();
    });
    setExtraSelections(extraSelections_list);
    mergeAndSetExtraSelections();
}
void Basic_PlainTextEdit::clearColumnSelection()
{
    extraSelections_list.clear();
    if (!m_columnCursors.isEmpty() || !extraSelections().isEmpty())
    {
        m_columnCursors.clear();
        setExtraSelections(QList<QTextEdit::ExtraSelection>());
    }
    mergeAndSetExtraSelections();
}
void Basic_PlainTextEdit::NormalSelection()
{
    extraSelections_list.clear();
    m_columnCursors.clear();
    if (!Column_start_cursor.isNull() && !Column_end_cursor.isNull())
    {
        QTextCursor selectionCursor = Column_start_cursor;
        selectionCursor.setPosition(Column_end_cursor.position(), QTextCursor::KeepAnchor);
        setTextCursor(selectionCursor);
    }
    mergeAndSetExtraSelections();
}
void Basic_PlainTextEdit::ZoomIn()
{
    QFont font = this->font();
    font.setPointSizeF(font.pointSizeF() * 1.05);
    setFont(font);
    updateLineNumberAreaWidth();
    lineNumberArea->update();
}
void Basic_PlainTextEdit::ZoomOut()
{
    QFont font = this->font();
    font.setPointSizeF(font.pointSizeF() * 0.95);
    setFont(font);
    updateLineNumberAreaWidth();
    lineNumberArea->update();
}
void Basic_PlainTextEdit::Added_Action_Func(QAction *action, QPoint pos)
{
    if (action == nullptr)
    {
        return;
    }

    if (action == auto_turn_line_action)
    {
        setWordWrapMode(auto_turn_line_action->isChecked() ? QTextOption::WrapAnywhere : QTextOption::NoWrap);
    }
    else if (action == read_only_action)
    {
        setReadOnly(read_only_action->isChecked());
    }
    else if (action == window_control)
    {
        emit window_contextmenu(pos);
    }
    else if (action == insert_mode_action)
    {
        setCursorWidth(insert_mode_action->isChecked() ? 8 : 2);
    }
    else if (action == search_for_text_action)
    {
        QString text = (extraSelections_list.isEmpty() ? textCursor().selectedText() : extraSelections_list.first().cursor.selectedText());
        if (!text.isEmpty())
        {
            m_searchBar->setfindText(text);
        }
        m_searchBar->showSearchBar();
    }
    else if (action == jump_to_line)
    {
        int cursor_line = (extraSelections_list.isEmpty() ? textCursor().block().firstLineNumber() + 1 : extraSelections_list.first().cursor.block().firstLineNumber() + 1);
        Single_Int_Dialog::showDialog(nullptr,
        {"设置跳转", "跳转到行", "行号 (1~%1):", staticMetaObject.className()},
        {tr("设置跳转"), tr("跳转到行"), tr("行号 (1~%1):")},
        {1, cursor_line, 1, document()->blockCount()}, [this](int lineNumber)
        {
            QTextBlock targetBlock = document()->findBlockByNumber(lineNumber - 1);
            if (targetBlock.isValid())
            {
                QTextCursor cursor(targetBlock);
                cursor.movePosition(QTextCursor::StartOfBlock);
                setTextCursor(cursor);
                ensureCursorVisible();
            }
        },
        nullptr, {"", "", QString::number(document()->blockCount())});
    }
    else if (action == Input_file_action)
    {
        Load_Text_Dialog::showDialog(nullptr, [this](const QString &text, int )
        {
            this->setPlainText(text);
        });
    }
    else if (action == Output_file_action)
    {
        QString filePath = QFileDialog::getSaveFileName(
            nullptr,
            tr("导出文件"),
            QDir::homePath(),
            tr("文本文件 (*.txt);;所有文件 (*.*)")
        );
        My_X11_Libs::X11_Raise();
        if (filePath.isEmpty())
        {
            return;
        }
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            QMessageBox::warning(this, tr("导出失败"), tr("无法写入文件,请检查权限或路径"));
            return;
        }
        QTextStream out(&file);
        out << this->toPlainText();
        file.close();
        QMessageBox::information(this, tr("导出成功"), tr("文件已成功导出"));
    }
    else if (action == show_line_num_action)
    {
        updateLineNumberAreaWidth();
    }
    else if (action == set_show_line_pos_left_action)
    {
        lineArea_left = true;
        set_show_line_pos_left_action->setChecked(true);
        set_show_line_pos_right_action->setChecked(false);
        updateLineNumberAreaWidth();
    }
    else if (action == set_show_line_pos_right_action)
    {
        lineArea_left = false;
        set_show_line_pos_left_action->setChecked(false);
        set_show_line_pos_right_action->setChecked(true);
        updateLineNumberAreaWidth();
    }
    else if (action == set_show_status_bar)
    {
        updateLineNumberAreaWidth();
        updateStatusBar();
    }
    else if (action == set_view_font_action)
    {
        QFont currentFont = this->font();
        Double_Font_Dialog::showDialog(nullptr, currentFont, [this](QFont font)
        {
            setFont(font);
            update_stylesheet();
        });
    }
    else if (action == set_view_font_color_action)
    {
        QColor currentColor = palette().color(QPalette::Text);
        QColorDialog colorDialog;
        colorDialog.setOption(QColorDialog::ShowAlphaChannel);
        colorDialog.setCurrentColor(currentColor);
        colorDialog.setParent(nullptr);
        colorDialog.setWindowTitle(tr("设置字体颜色"));
        if (colorDialog.exec() == QDialog::Accepted)
        {
            QPalette pal = palette();
            pal.setColor(QPalette::Text, colorDialog.currentColor());
            setPalette(pal);
            BTE_basic_format.setForeground(colorDialog.currentColor());
        }
    }
    else if (action == load_mark_rule_action)
    {
        QString path = QFileDialog::getOpenFileName(nullptr, tr("加载标记规则"), QDir::homePath(), tr("规则文件 (*.json *.ini *.conf *.cfg);;JSON (*.json);;INI (*.ini);;所有文件 (*.*)"));
        My_X11_Libs::X11_Raise();
        if (path.isEmpty())
        {
            return;
        }
        this->load_mark_rules(path);
    }
    else if (action == clear_mark_rule_action)
    {
        this->clear_mark_rules();
    }
    else if (action == load_cpp11_mark_rule_action)
    {
        this->load_mark_rules(":/base/cpp11_rules.json");
    }
    else if (action == load_ini_mark_rule_action)
    {
        this->load_mark_rules(":/base/ini_rules.ini");
    }
    else if (action == set_doc_appearance_action)
    {
        TextEdit_Appearance_Dialog::showDialog(nullptr,
            doc_bg_color, doc_radius,
            [this](QColor color, int radius)
            {
                doc_bg_color = color;
                doc_radius = radius;
                update_stylesheet();
            });
    }
    else if (action == set_control_style_action)
    {
        TextEdit_Style_Dialog::showDialog(nullptr,
            selection_color, lineArea_bg_color, lineArea_radius, line_mark_color, line_text_color,
            search_color, search_and_select_color, statusBar_radius, statusBar_text_color, statusBar_bg_color,
            control_Font, current_line_text_color,
            m_searchBar->btn_radius, m_searchBar->btn_text_color, m_searchBar->btn_disabled_text_color,
            m_searchBar->btn_color, m_searchBar->btn_hover_color, m_searchBar->btn_pressed_color,
            m_searchBar->lineEdit_hover_color, m_searchBar->hover_border, m_searchBar->lineEdit_text_color,
            [this](QColor m_selection_color, QColor m_lineArea_bg_color, int m_lineArea_radius,
                   QColor m_line_mark_color, QColor m_line_text_color, QColor m_search_color,
                   QColor m_search_and_select_color, int m_statusBar_radius, QColor m_statusBar_text_color,
                   QColor m_statusBar_bg_color, QFont m_control_Font, QColor m_current_line_text_color,
                   int m_btn_radius, QColor m_btn_text_color, QColor m_btn_disabled_text_color,
                   QColor m_btn_color, QColor m_btn_hover_color, QColor m_btn_pressed_color,
                   QColor m_lineEdit_hover_color, int m_hover_border, QColor m_lineEdit_text_color)
            {
                selection_color         = m_selection_color;
                lineArea_bg_color       = m_lineArea_bg_color;
                lineArea_radius         = m_lineArea_radius;
                line_mark_color         = m_line_mark_color;
                line_text_color         = m_line_text_color;
                search_color            = m_search_color;
                search_and_select_color = m_search_and_select_color;
                statusBar_radius        = m_statusBar_radius;
                statusBar_text_color    = m_statusBar_text_color;
                statusBar_bg_color      = m_statusBar_bg_color;
                control_Font            = m_control_Font;
                current_line_text_color = m_current_line_text_color;

                m_searchBar->btn_radius              = m_btn_radius;
                m_searchBar->btn_text_color          = m_btn_text_color;
                m_searchBar->btn_disabled_text_color = m_btn_disabled_text_color;
                m_searchBar->btn_color               = m_btn_color;
                m_searchBar->btn_hover_color         = m_btn_hover_color;
                m_searchBar->btn_pressed_color       = m_btn_pressed_color;
                m_searchBar->lineEdit_hover_color    = m_lineEdit_hover_color;
                m_searchBar->hover_border            = m_hover_border;
                m_searchBar->lineEdit_text_color     = m_lineEdit_text_color;

                update_stylesheet();
            });
    }
}
void Basic_PlainTextEdit::insertFromMimeData(const QMimeData *source)
{
    if (!extraSelections_list.isEmpty() && source->hasText())
    {
        QStringList lines = source->text().split('\n');
        std::sort(extraSelections_list.begin(), extraSelections_list.end(), [](const QTextEdit::ExtraSelection &a, const QTextEdit::ExtraSelection &b)
        {
            return a.cursor.selectionStart() < b.cursor.selectionStart();
        });
        QTextCursor cursor = textCursor();
        cursor.beginEditBlock();
        for (int i = extraSelections_list.size() - 1; i >= 0; --i)
        {
            const auto &sel = extraSelections_list[i];
            QString lineText = (i < lines.size()) ? lines[i] : (lines.isEmpty() ? QString() : lines.last());
            QTextCursor editCursor = sel.cursor;
            if (editCursor.hasSelection())
            {
                editCursor.removeSelectedText();
            }
            editCursor.insertText(lineText);
        }
        cursor.endEditBlock();
        clearColumnSelection();
        return;
    }
    QPlainTextEdit::insertFromMimeData(source);
}
void Basic_PlainTextEdit::reset_Cursor_Format()
{
    setCurrentCharFormat(BTE_basic_format);
}
void Basic_PlainTextEdit::set_Basic_Font(QFont font)
{
    BTE_basic_format.setFont(font);
    BTE_basic_format.setFontItalic(font.italic());
    BTE_basic_format.setFontWeight(font.bold() ? QFont::Bold : QFont::Normal);
    BTE_basic_format.setFontUnderline(font.underline());
    BTE_basic_format.setFontStrikeOut(font.strikeOut());
    setFont(font);
    setCurrentCharFormat(BTE_basic_format);
}
void Basic_PlainTextEdit::clear_marks()
{
    markedLines.clear();
    lineNumberArea->update();
}
void Basic_PlainTextEdit::H_save(QSettings *settings, QString Token, bool no_text)
{
    if (auto_turn_line_action->isChecked() != false) settings->setValue(Token + "auto_turn_line", auto_turn_line_action->isChecked());
    if (read_only_action->isChecked() != false) settings->setValue(Token + "read_only", read_only_action->isChecked());
    if (center_paste_action->isChecked() != true) settings->setValue(Token + "center_paste", center_paste_action->isChecked());
    if (wheel_change_size_action->isChecked() != true) settings->setValue(Token + "wheel_change_size", wheel_change_size_action->isChecked());
    if (insert_mode_action->isChecked() != false) settings->setValue(Token + "insert_mode_action", insert_mode_action->isChecked());

    if (!no_text)
    {
        if (horizontalScrollBar()->value() != 0) settings->setValue(Token + "H_SValue", horizontalScrollBar()->value());
        if (verticalScrollBar()->value() != 0) settings->setValue(Token + "V_SValue", verticalScrollBar()->value());
        if (toPlainText() != QStringLiteral("")) settings->setValue(Token + "plain_text", toPlainText());
    }

    if (selection_color.rgba() != QColor(0, 100, 255, 80).rgba()) settings->setValue(Token + "selection_color", selection_color.rgba());
    if (search_color.rgba() != QColor(255, 255, 0, 255).rgba()) settings->setValue(Token + "search_color", search_color.rgba());
    if (search_and_select_color.rgba() != QColor(0, 129, 255, 255).rgba()) settings->setValue(Token + "search_and_select_color", search_and_select_color.rgba());
    if (show_line_num_action->isChecked() != false) settings->setValue(Token + "show_line_num_action", show_line_num_action->isChecked());
    if (line_mark_color.rgba() != QColor(255, 0, 0, 255).rgba()) settings->setValue(Token + "line_mark_color", line_mark_color.rgba());
    if (line_text_color.rgba() != QColor(30, 30, 30, 255).rgba()) settings->setValue(Token + "line_text_color", line_text_color.rgba());
    if (current_line_text_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue(Token + "current_line_text_color", current_line_text_color.rgba());
    if (statusBar_text_color.rgba() != QColor(30, 30, 30, 255).rgba()) settings->setValue(Token + "statusBar_text_color", statusBar_text_color.rgba());
    if (lineArea_left != true) settings->setValue(Token + "lineArea_left", lineArea_left);
    if (set_show_status_bar->isChecked() != false) settings->setValue(Token + "set_show_status_bar", set_show_status_bar->isChecked());

    if (!no_text)
    {
        QVariantList markList;
        for (int line : markedLines)
        {
            markList.append(line);
        }
        settings->setValue(Token + "markedLines", markList);
    }

    if (lineArea_bg_color.rgba() != QColor(240,240,240,100).rgba()) settings->setValue(Token + "lineArea_bg_color", lineArea_bg_color.rgba());
    if (lineArea_radius != 10) settings->setValue(Token + "lineArea_radius", lineArea_radius);
    if (statusBar_radius != 7) settings->setValue(Token + "statusBar_radius", statusBar_radius);
    if (statusBar_bg_color.rgba() != QColor(240,240,240,150).rgba()) settings->setValue(Token + "statusBar_bg_color", statusBar_bg_color.rgba());
    settings->setValue(Token + "control_Font", control_Font);
    settings->setValue(Token + "view_font", this->font());
    settings->setValue(Token + "view_font_color", palette().color(QPalette::Text).rgba());

    if (m_searchBar->btn_radius != 10) settings->setValue(Token + "searchBar_btn_radius", m_searchBar->btn_radius);
    if (m_searchBar->btn_text_color.rgba() != QColor(240, 240, 240).rgba()) settings->setValue(Token + "searchBar_btn_text_color", m_searchBar->btn_text_color.rgba());
    if (m_searchBar->btn_disabled_text_color.rgba() != QColor(128, 128, 128).rgba()) settings->setValue(Token + "searchBar_btn_disabled_text_color", m_searchBar->btn_disabled_text_color.rgba());
    if (m_searchBar->btn_color.rgba() != QColor(60, 60, 60).rgba()) settings->setValue(Token + "searchBar_btn_color", m_searchBar->btn_color.rgba());
    if (m_searchBar->btn_hover_color.rgba() != QColor(80, 80, 80).rgba()) settings->setValue(Token + "searchBar_btn_hover_color", m_searchBar->btn_hover_color.rgba());
    if (m_searchBar->btn_pressed_color.rgba() != QColor(44, 123, 182).rgba()) settings->setValue(Token + "searchBar_btn_pressed_color", m_searchBar->btn_pressed_color.rgba());
    if (m_searchBar->lineEdit_hover_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue(Token + "searchBar_lineEdit_hover_color", m_searchBar->lineEdit_hover_color.rgba());
    if (m_searchBar->hover_border != 1) settings->setValue(Token + "searchBar_hover_border", m_searchBar->hover_border);
    if (m_searchBar->lineEdit_text_color.rgba() != QColor(240, 240, 240).rgba()) settings->setValue(Token + "searchBar_lineEdit_text_color", m_searchBar->lineEdit_text_color.rgba());

    if (doc_bg_color.rgba() != QColor(255, 255, 255, 0).rgba()) settings->setValue(Token + "doc_bg_color", doc_bg_color.rgba());
    if (doc_radius != 5) settings->setValue(Token + "doc_radius", doc_radius);
    if (!m_current_mark_rule_path.isEmpty()) settings->setValue(Token + "mark_rule_path", m_current_mark_rule_path);
}
void Basic_PlainTextEdit::H_load(QSettings *settings, QString Token, bool no_text)
{
    bool auto_turn_line = settings->value(Token + "auto_turn_line", false).toBool();
    auto_turn_line_action->setChecked(auto_turn_line);
    setWordWrapMode(auto_turn_line_action->isChecked() ? QTextOption::WrapAnywhere : QTextOption::NoWrap);

    bool read_only = settings->value(Token + "read_only", false).toBool();
    read_only_action->setChecked(read_only);
    setReadOnly(read_only_action->isChecked());

    center_paste_action->setChecked(settings->value(Token + "center_paste", true).toBool());
    wheel_change_size_action->setChecked(settings->value(Token + "wheel_change_size", true).toBool());

    bool insert_mode = settings->value(Token + "insert_mode_action", false).toBool();
    insert_mode_action->setChecked(insert_mode);
    setCursorWidth(insert_mode ? 8 : 2);

    QFont viewFont = settings->value(Token + "view_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    setFont(viewFont);

    QColor viewFontColor = QColor::fromRgba(settings->value(Token + "view_font_color", QColor(Qt::black).rgba()).toUInt());
    QPalette pal = palette();
    pal.setColor(QPalette::Text, viewFontColor);
    setPalette(pal);
    BTE_basic_format.setForeground(viewFontColor);

    if (!no_text)
    {
        setPlainText(settings->value(Token + "plain_text", "").toString());
        horizontalScrollBar()->setValue(settings->value(Token + "H_SValue", 0).toInt());
        verticalScrollBar()->setValue(settings->value(Token + "V_SValue", 0).toInt());
    }

    selection_color = QColor::fromRgba(settings->value(Token + "selection_color", QColor(0, 100, 255, 80).rgba()).toUInt());
    search_color = QColor::fromRgba(settings->value(Token + "search_color", QColor(255, 255, 0, 255).rgba()).toUInt());
    search_and_select_color = QColor::fromRgba(settings->value(Token + "search_and_select_color", QColor(0, 129, 255, 255).rgba()).toUInt());

    show_line_num_action->setChecked(settings->value(Token + "show_line_num_action", false).toBool());
    lineArea_left = settings->value(Token + "lineArea_left", true).toBool();
    set_show_line_pos_left_action->setChecked(lineArea_left);
    set_show_line_pos_right_action->setChecked(!lineArea_left);
    line_mark_color = QColor::fromRgba(settings->value(Token + "line_mark_color", QColor(255, 0, 0, 255).rgba()).toUInt());
    line_text_color = QColor::fromRgba(settings->value(Token + "line_text_color", QColor(30, 30, 30, 255).rgba()).toUInt());
    current_line_text_color = QColor::fromRgba(settings->value(Token + "current_line_text_color", QColor(0, 170, 255, 255).rgba()).toUInt());
    statusBar_text_color = QColor::fromRgba(settings->value(Token + "statusBar_text_color", QColor(30, 30, 30, 255).rgba()).toUInt());
    set_show_status_bar->setChecked(settings->value(Token + "set_show_status_bar", false).toBool());

    markedLines.clear();
    if (!no_text)
    {
        QVariantList markList = settings->value(Token + "markedLines", {}).toList();
        for (const QVariant &v : markList)
        {
            bool ok = false;
            int line = v.toInt(&ok);
            if (ok)
            {
                markedLines.insert(line);
            }
        }
    }

    lineArea_bg_color  = QColor::fromRgba(settings->value(Token + "lineArea_bg_color", QColor(240,240,240,100).rgba()).toUInt());
    lineArea_radius    = settings->value(Token + "lineArea_radius", 10).toInt();
    statusBar_radius   = settings->value(Token + "statusBar_radius", 7).toInt();
    statusBar_bg_color = QColor::fromRgba(settings->value(Token + "statusBar_bg_color", QColor(240,240,240,150).rgba()).toUInt());
    control_Font       = settings->value(Token + "control_Font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();

    m_searchBar->btn_radius              = settings->value(Token + "searchBar_btn_radius", 10).toInt();
    m_searchBar->btn_text_color          = QColor::fromRgba(settings->value(Token + "searchBar_btn_text_color", QColor(240, 240, 240).rgba()).toUInt());
    m_searchBar->btn_disabled_text_color = QColor::fromRgba(settings->value(Token + "searchBar_btn_disabled_text_color", QColor(128, 128, 128).rgba()).toUInt());
    m_searchBar->btn_color               = QColor::fromRgba(settings->value(Token + "searchBar_btn_color", QColor(60, 60, 60).rgba()).toUInt());
    m_searchBar->btn_hover_color         = QColor::fromRgba(settings->value(Token + "searchBar_btn_hover_color", QColor(80, 80, 80).rgba()).toUInt());
    m_searchBar->btn_pressed_color       = QColor::fromRgba(settings->value(Token + "searchBar_btn_pressed_color", QColor(44, 123, 182).rgba()).toUInt());
    m_searchBar->lineEdit_hover_color    = QColor::fromRgba(settings->value(Token + "searchBar_lineEdit_hover_color", QColor(0, 170, 255, 255).rgba()).toUInt());
    m_searchBar->hover_border            = settings->value(Token + "searchBar_hover_border", 1).toInt();
    m_searchBar->lineEdit_text_color     = QColor::fromRgba(settings->value(Token + "searchBar_lineEdit_text_color", QColor(240, 240, 240).rgba()).toUInt());

    doc_bg_color = QColor::fromRgba(settings->value(Token + "doc_bg_color", QColor(255, 255, 255, 0).rgba()).toUInt());
    doc_radius   = settings->value(Token + "doc_radius", 5).toInt();

    m_current_mark_rule_path = settings->value(Token + "mark_rule_path", "").toString();
    if (!m_current_mark_rule_path.isEmpty() && m_mark_rule_highlighter != nullptr)
    {
        QString mark_rule_error;
        if (!m_mark_rule_highlighter->load_from_file(m_current_mark_rule_path, &mark_rule_error))
        {
            m_current_mark_rule_path.clear();
        }
    }

    update_stylesheet();
    updateStatusBar();
}
void Basic_PlainTextEdit::H_save_no_text(QSettings *settings, QString Token)
{
    H_save(settings, Token, true);
}
void Basic_PlainTextEdit::H_load_no_text(QSettings *settings, QString Token)
{
    H_load(settings, Token, true);
}


Basic_PlainTextEdit::LineNumberArea::LineNumberArea(Basic_PlainTextEdit *editor)
    : QWidget(editor), textEdit(editor)
{
    setStyleSheet("background-color: rgba(240,240,240,100);border-radius: 10px 10px;");
}
QSize Basic_PlainTextEdit::LineNumberArea::sizeHint() const
{
    return QSize(textEdit->lineNumberAreaWidth(), 0);
}
void Basic_PlainTextEdit::LineNumberArea::paintEvent(QPaintEvent *event)
{
    textEdit->lineNumberAreaPaintEvent(event);
}
void Basic_PlainTextEdit::LineNumberArea::mouseReleaseEvent(QMouseEvent *event)
{
    if (textEdit->show_line_num_action->isChecked() && ((textEdit->lineArea_left && event->x() > width() - 16) || (!textEdit->lineArea_left && event->x() < 16)))
    {
        QTextCursor cursor = textEdit->cursorForPosition(QPoint(1, event->y()));
        int line = cursor.block().blockNumber();
        if (textEdit->markedLines.contains(line))
        {
            textEdit->markedLines.remove(line);
        }
        else
        {
            textEdit->markedLines.insert(line);
        }
        update();
    }
    QWidget::mouseReleaseEvent(event);
}


QString Plain_SearchBar::findText() const
{
    return m_findEdit->text();
}
QString Plain_SearchBar::replaceText() const
{
    return m_replaceEdit->text();
}
void Plain_SearchBar::setfindText(QString &text)
{
    m_findEdit->setText(text);
}
void Plain_SearchBar::update_stylesheet()
{
    setStyleSheet(QString("QWidget{background:rgba(0,0,0,0);}"));

    m_findEdit->setStyleSheet(QString("QLineEdit{border: 0px solid rgba(%1,%2,%3,%4);border-radius:%6px %6px;background:rgba(%11,%12,%13,%14);color:rgba(%7,%8,%9,%10)}"
                                      "QLineEdit:hover{border: %5px solid rgba(%1,%2,%3,%4)}")
                              .arg(lineEdit_hover_color.red()).arg(lineEdit_hover_color.green()).arg(lineEdit_hover_color.blue()).arg(lineEdit_hover_color.alpha())
                              .arg(hover_border)
                              .arg(btn_radius)
                              .arg(lineEdit_text_color.red()).arg(lineEdit_text_color.green()).arg(lineEdit_text_color.blue()).arg(lineEdit_text_color.alpha())
                              .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha()));
    m_replaceEdit->setStyleSheet(m_findEdit->styleSheet());

    QString btnStyle = QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%14,%15,%16,%17)}"
                               "QPushButton:hover{border-radius:%1px %1px;background:rgba(%6,%7,%8,%9)}"
                               "QPushButton:pressed{border-radius:%1px %1px;background:rgba(%10,%11,%12,%13)}"
                               "QPushButton::disabled{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%18,%19,%20,%21)}")
            .arg(btn_radius)
            .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
            .arg(btn_hover_color.red()).arg(btn_hover_color.green()).arg(btn_hover_color.blue()).arg(btn_hover_color.alpha())
            .arg(btn_pressed_color.red()).arg(btn_pressed_color.green()).arg(btn_pressed_color.blue()).arg(btn_pressed_color.alpha())
            .arg(btn_text_color.red()).arg(btn_text_color.green()).arg(btn_text_color.blue()).arg(btn_text_color.alpha())
            .arg(btn_disabled_text_color.red()).arg(btn_disabled_text_color.green()).arg(btn_disabled_text_color.blue()).arg(btn_disabled_text_color.alpha());
    m_prevBtn->setStyleSheet(btnStyle);
    m_nextBtn->setStyleSheet(btnStyle);
    m_replaceBtn->setStyleSheet(btnStyle);
    m_replaceAllBtn->setStyleSheet(btnStyle);
    m_closeBtn->setStyleSheet(btnStyle);

    QString labelStyle = QString("QLabel{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%6,%7,%8,%9)}")
            .arg(btn_radius)
            .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
            .arg(btn_text_color.red()).arg(btn_text_color.green()).arg(btn_text_color.blue()).arg(btn_text_color.alpha());
    findLabel->setStyleSheet(labelStyle);
    replaceLabel->setStyleSheet(labelStyle);

    QString checkStyle = QString("QCheckBox{spacing: 6px;border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%6,%7,%8,%9)}")
            .arg(btn_radius)
            .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
            .arg(btn_text_color.red()).arg(btn_text_color.green()).arg(btn_text_color.blue()).arg(btn_text_color.alpha());
    m_caseSensitive->setStyleSheet(checkStyle);
    m_wholeWord->setStyleSheet(checkStyle);

    QFont m_font = this->font();
    m_font.setPixelSize(17);
    findLabel->setFont(m_font);
    replaceLabel->setFont(m_font);
    m_findEdit->setFont(m_font);
    m_replaceEdit->setFont(m_font);
    m_prevBtn->setFont(m_font);
    m_nextBtn->setFont(m_font);
    m_replaceBtn->setFont(m_font);
    m_replaceAllBtn->setFont(m_font);
    m_closeBtn->setFont(m_font);
    m_caseSensitive->setFont(m_font);
    m_wholeWord->setFont(m_font);
}
Plain_SearchBar::Plain_SearchBar(Basic_PlainTextEdit *editor, QWidget *parent)
    : QWidget(parent)
    , m_editor(editor)
{
    update_stylesheet();
    setVisible(false);
    setFocusPolicy(Qt::StrongFocus);

    QVBoxLayout *verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(4, 4, 4, 4);
    verticalLayout->setSpacing(4);

    m_findEdit->setFixedHeight(30);
    m_replaceEdit->setFixedHeight(30);
    findLabel->setFixedHeight(30);
    replaceLabel->setFixedHeight(30);
    m_closeBtn->setFixedSize(30, 30);

    QHBoxLayout *findRow = new QHBoxLayout();
    m_findEdit->setPlaceholderText(tr("查找内容"));
    m_findEdit->setMinimumWidth(200);
    findRow->addWidget(findLabel);
    findRow->addWidget(m_findEdit);
    findRow->addWidget(m_closeBtn);

    QHBoxLayout *replaceRow = new QHBoxLayout();
    m_replaceEdit->setPlaceholderText(tr("替换内容"));
    m_replaceEdit->setMinimumWidth(200);
    replaceRow->addWidget(replaceLabel);
    replaceRow->addWidget(m_replaceEdit);

    QHBoxLayout *controlRow = new QHBoxLayout();
    m_prevBtn->setFixedHeight(32);
    m_nextBtn->setFixedHeight(32);
    m_replaceBtn->setFixedHeight(32);
    m_replaceAllBtn->setFixedHeight(32);
    controlRow->addWidget(m_prevBtn);
    controlRow->addWidget(m_nextBtn);
    controlRow->addWidget(m_replaceBtn);
    controlRow->addWidget(m_replaceAllBtn);

    QHBoxLayout *optionsRow = new QHBoxLayout();
    m_caseSensitive->setFixedHeight(24);
    m_wholeWord->setFixedHeight(24);
    optionsRow->addWidget(m_caseSensitive);
    optionsRow->addWidget(m_wholeWord);

    verticalLayout->addLayout(findRow);
    verticalLayout->addLayout(replaceRow);
    verticalLayout->addLayout(optionsRow);
    verticalLayout->addLayout(controlRow);

    connect(m_findEdit, &QLineEdit::textChanged, this, &Plain_SearchBar::onTextChanged);
    connect(m_prevBtn, &QPushButton::clicked, this, &Plain_SearchBar::findPrevious);
    connect(m_nextBtn, &QPushButton::clicked, this, &Plain_SearchBar::findNext);
    connect(m_replaceBtn, &QPushButton::clicked, this, &Plain_SearchBar::replaceCurrent);
    connect(m_replaceAllBtn, &QPushButton::clicked, this, &Plain_SearchBar::replaceAll);
    connect(m_closeBtn, &QPushButton::clicked, this, &Plain_SearchBar::hideSearchBar);
    connect(m_caseSensitive, &QCheckBox::toggled, this, &Plain_SearchBar::onCaseSensitiveToggled);
    connect(m_wholeWord, &QCheckBox::toggled, this, &Plain_SearchBar::onWholeWordToggled);

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        m_findEdit->setPlaceholderText(tr("查找内容"));
        m_replaceEdit->setPlaceholderText(tr("替换内容"));
    });

    QRect editorRect = geometry();
    setGeometry(editorRect.x() + editorRect.width() - 310, 10, 300, 140);
}
void Plain_SearchBar::showSearchBar()
{
    if (m_editor->isReadOnly())
    {
        m_replaceBtn->setEnabled(false);
        m_replaceAllBtn->setEnabled(false);
    }
    else
    {
        m_replaceBtn->setEnabled(true);
        m_replaceAllBtn->setEnabled(true);
    }
    show();
    raise();
    m_findEdit->setFocus();
    m_findEdit->selectAll();
    emit visibilityChanged(true);
}
void Plain_SearchBar::hideSearchBar()
{
    hide();
    m_editor->setSearchBarVisible(false);
    emit visibilityChanged(false);
}
void Plain_SearchBar::onTextChanged(const QString &)
{
    if (m_editor)
    {
        m_editor->performSearch(false);
    }

}
void Plain_SearchBar::onCaseSensitiveToggled(bool checked)
{
    if (m_editor)
    {
        m_editor->setSearchOptions(checked, m_wholeWord->isChecked());
    }
}
void Plain_SearchBar::onWholeWordToggled(bool checked)
{
    if (m_editor)
    {
        m_editor->setSearchOptions(m_caseSensitive->isChecked(), checked);
    }
}
void Plain_SearchBar::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        hideSearchBar();
        event->accept();
    }
    else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        if (event->modifiers() & Qt::ShiftModifier)
        {
            emit findPrevious();
        }
        else
        {
            emit findNext();
        }
        event->accept();
    }
    else
    {
        QWidget::keyPressEvent(event);
    }
}


void Basic_PlainTextEdit::setSearchOptions(bool caseSensitive, bool wholeWord)
{
    m_caseSensitive = caseSensitive;
    m_wholeWord = wholeWord;
    performSearch();
}
void Basic_PlainTextEdit::performSearch(bool moveToFirst)
{
    QString searchText = getSearchText();
    m_matchCursors.clear();
    m_searchHighlights.clear();
    m_currentMatchIndex = -1;

    if (searchText.isEmpty())
    {
        mergeAndSetExtraSelections();
        return;
    }

    QTextDocument *doc = document();
    QTextCursor cursor(doc);
    QTextDocument::FindFlags flags = QTextDocument::FindFlags();
    if (m_caseSensitive) flags |= QTextDocument::FindCaseSensitively;
    if (m_wholeWord)     flags |= QTextDocument::FindWholeWords;

    while (!cursor.isNull() && !cursor.atEnd())
    {
        cursor = doc->find(searchText, cursor, flags);
        if (!cursor.isNull())
        {
            m_matchCursors.append(cursor);
            QTextEdit::ExtraSelection highlight;
            highlight.cursor = cursor;
            highlight.format.setBackground(search_color);
            m_searchHighlights.append(highlight);
            cursor.setPosition(cursor.selectionEnd());
            cursor.clearSelection();
        }
    }

    if (moveToFirst && !m_matchCursors.isEmpty())
    {
        m_currentMatchIndex = 0;
        QTextCursor firstMatch = m_matchCursors.first();
        setTextCursor(firstMatch);
        ensureCursorVisible();
        m_searchHighlights[0].format.setBackground(search_and_select_color);
    }
    mergeAndSetExtraSelections();
}
void Basic_PlainTextEdit::goToNextMatch()
{
    if (m_matchCursors.isEmpty())
    {
        performSearch(true);
        if (m_matchCursors.isEmpty())
        {
            return;
        }
    }
    if (m_currentMatchIndex >= 0 && m_currentMatchIndex < m_searchHighlights.size())
    {
        m_searchHighlights[m_currentMatchIndex].format.setBackground(search_color);
    }

    m_currentMatchIndex = (m_currentMatchIndex + 1) % m_matchCursors.size();
    QTextCursor nextMatch = m_matchCursors[m_currentMatchIndex];
    setTextCursor(nextMatch);
    ensureCursorVisible();
    m_searchHighlights[m_currentMatchIndex].format.setBackground(search_and_select_color);
    mergeAndSetExtraSelections();
}
void Basic_PlainTextEdit::goToPrevMatch()
{
    if (m_matchCursors.isEmpty())
    {
        performSearch(true);
        if (m_matchCursors.isEmpty())
        {
            return;
        }
    }
    if (m_currentMatchIndex >= 0 && m_currentMatchIndex < m_searchHighlights.size())
    {
        m_searchHighlights[m_currentMatchIndex].format.setBackground(search_color);
    }

    m_currentMatchIndex = (m_currentMatchIndex - 1 + m_matchCursors.size()) % m_matchCursors.size();
    QTextCursor prevMatch = m_matchCursors[m_currentMatchIndex];
    setTextCursor(prevMatch);
    ensureCursorVisible();
    m_searchHighlights[m_currentMatchIndex].format.setBackground(search_and_select_color);
    mergeAndSetExtraSelections();
}
void Basic_PlainTextEdit::replaceCurrentMatch()
{
    if (m_matchCursors.isEmpty() || m_currentMatchIndex < 0 || m_currentMatchIndex >= m_matchCursors.size() || isReadOnly())
    {
        return;
    }

    QString replaceText = getReplaceText();
    QTextCursor cursor = m_matchCursors[m_currentMatchIndex];
    cursor.beginEditBlock();
    cursor.removeSelectedText();
    cursor.insertText(replaceText);
    cursor.endEditBlock();
    performSearch(false);
}
void Basic_PlainTextEdit::replaceAllMatches()
{
    if (m_matchCursors.isEmpty() || isReadOnly())
    {
        return;
    }

    QString replaceText = getReplaceText();
    QTextCursor cursor = textCursor();
    cursor.beginEditBlock();
    int lastStart = -1;
    for (int i = m_matchCursors.size() - 1; i >= 0; --i)
    {
        QTextCursor matchCursor = m_matchCursors[i];
        if (lastStart != -1 && matchCursor.selectionEnd() > lastStart)
        {
            continue;
        }
        lastStart = matchCursor.selectionStart();
        matchCursor.removeSelectedText();
        matchCursor.insertText(replaceText);
    }
    cursor.endEditBlock();
    performSearch(false);
}
void Basic_PlainTextEdit::setSearchBarVisible(bool visible)
{
    if (!visible)
    {
        m_searchHighlights.clear();
        m_matchCursors.clear();
        m_currentMatchIndex = -1;
        mergeAndSetExtraSelections();
    }
}
void Basic_PlainTextEdit::mergeAndSetExtraSelections()
{
    QList<QTextEdit::ExtraSelection> allSelections = extraSelections_list;
    allSelections.append(m_searchHighlights);
    setExtraSelections(allSelections);
}
void Basic_PlainTextEdit::refreshSearchHighlights()
{
    if (m_matchCursors.isEmpty())
    {
        m_searchHighlights.clear();
        mergeAndSetExtraSelections();
        return;
    }

    m_searchHighlights.clear();
    for (int i = 0; i < m_matchCursors.size(); ++i)
    {
        QTextEdit::ExtraSelection highlight;
        highlight.cursor = m_matchCursors[i];
        highlight.format.setBackground(i == m_currentMatchIndex ? search_and_select_color : search_color);
        m_searchHighlights.append(highlight);
    }
    mergeAndSetExtraSelections();
}


My_PlainLineEdit::My_PlainLineEdit(QWidget *parent)
    : Basic_Widget(parent)
{
    textEdit->viewport()->setStyleSheet("QWidget{background:rgba(0,0,0,0)}");
    textEdit->setFrameShape(QFrame::NoFrame);

    textEdit->verticalScrollBar()->setStyleSheet(
                "QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    textEdit->horizontalScrollBar()->setStyleSheet(
                "QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");

    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        textEdit->move(5, 20);
        textEdit->resize(size - QSize(10, 25));
    });
    connect(textEdit, &Basic_PlainTextEdit::window_contextmenu, this, [=](QPoint pos)
    {
        QAction *know_what = basic_control->exec(pos);
        if (know_what)
        {
            Basic_Widget::basic_action_func(know_what);
        }
    });
    textEdit->setMouseTracking(true);
    resize(400, 250);
    show();
}
My_PlainLineEdit::~My_PlainLineEdit()
{
    textEdit->deleteLater();
    if (my_lineedit_list)
    {
        my_lineedit_list->removeOne(this);
    }
}
void My_PlainLineEdit::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = basic_control->exec(mapToGlobal(event->pos()));
    if (know_what)
    {
        Basic_Widget::basic_action_func(know_what);
    }
}
void My_PlainLineEdit::wheelEvent(QWheelEvent *event)
{
    if (!textEdit->toPlainText().isEmpty())
    {
        event->accept();
        return;
    }
}
void My_PlainLineEdit::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    textEdit->H_save(settings, "");
}
void My_PlainLineEdit::load(QSettings *settings)
{
    Basic_Widget::load(settings);
    textEdit->H_load(settings, "");
}
