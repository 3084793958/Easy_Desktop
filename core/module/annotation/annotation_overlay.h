#ifndef ANNOTATION_OVERLAY_H
#define ANNOTATION_OVERLAY_H

#include <QWidget>
#include <functional>

class QPainter;

class Annotation_Overlay : public QWidget
{
    Q_OBJECT
public:
    explicit Annotation_Overlay(QWidget *parent = nullptr);

    void setDrawFunction(const std::function<void(QPainter &)> &func);
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    std::function<void(QPainter &)> m_drawFunc;
};

#endif // ANNOTATION_OVERLAY_H
