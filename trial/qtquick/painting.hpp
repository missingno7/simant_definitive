#pragma once
#include "model.hpp"
#include <QImage>
#include <QQuickPaintedItem>

class World : public QQuickPaintedItem {
    Q_OBJECT
public:
    World();
    trial::View view() const;
    void paint(QPainter*) override;
    Q_INVOKABLE void reset();
    Q_INVOKABLE void zoom(int direction);
protected:
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
private:
    QPointF start, previous;
    QPoint offset;
    int level = 0;
    bool dragging = false;
    QImage pixels;
};

class Plot : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(int mask MEMBER mask NOTIFY settingsChanged)
    Q_PROPERTY(int range MEMBER range NOTIFY settingsChanged)
public:
    void paint(QPainter*) override;
    void componentComplete() override;
signals:
    void settingsChanged();
private:
    int mask = 3, range = 0;
};
