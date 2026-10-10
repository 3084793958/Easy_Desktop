#ifndef MARKSCROLLBAR_H
#define MARKSCROLLBAR_H

#include <QScrollBar>
#include <QSet>
#include <QTextDocument>
#include <QColor>

class MarkScrollBar : public QScrollBar
{
    Q_OBJECT
public:
    explicit MarkScrollBar(QTextDocument *doc, QColor *color, QSet<int> *initialLines = nullptr, QWidget *parent = nullptr);
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QTextDocument *m_document = nullptr;
    QColor *m_markColor = nullptr;
    QSet<int> *m_markedLines = nullptr;
};


#endif // MARKSCROLLBAR_H
