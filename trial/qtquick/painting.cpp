#include "painting.hpp"
#include <QQmlContext>
#include <QQuickWindow>
#include <QPainter>
#include <cmath>

static Model& model(const QQuickItem* item) {
    return *qmlContext(item)->contextProperty("game").value<Model*>();
}

World::World() {
    setAcceptedMouseButtons(Qt::LeftButton);
    setOpaquePainting(true);
    setFillColor(QColor());
}

trial::View World::view() const {
    const auto dpr = window()->effectiveDevicePixelRatio();
    const auto& session = model(this).session;
    auto v = trial::camera(session, qRound(width()*dpr), qRound(height()*dpr), qRound(100*dpr));
    auto origin = [v](int x, int length, int zoom) {
        return qRound((x + length/2.) * zoom / v.zoom - length/2.);
    };
    const int z = trial::zoom_by(v.zoom, level);
    v.left = origin(v.left, v.width, z) + offset.x();
    v.top = origin(v.top, v.height, z) + offset.y();
    v.zoom = z;
    return v;
}

void World::paint(QPainter* painter) {
    auto v = view();
    if (pixels.size() != QSize(v.width, v.height))
        pixels = QImage(v.width, v.height, QImage::Format_RGBA8888);
    auto& m = model(this);
    trial::render(m.session, v, m.fraction, {pixels.bits(), size_t(pixels.sizeInBytes())});
    painter->drawImage(boundingRect(), pixels);
}

void World::reset() {
    offset = {};
    level = 0;
    update();
}

void World::zoom(int direction) {
    const int previousZoom = view().zoom;
    level += (trial::zoom_by(previousZoom, direction) - previousZoom) / 16;
    offset *= double(view().zoom) / previousZoom;
    update();
}

void World::wheelEvent(QWheelEvent* event) {
    zoom(event->angleDelta().y() > 0 ? 1 : -1);
}

void World::mousePressEvent(QMouseEvent* event) {
    start = previous = event->position();
    dragging = false;
}

void World::mouseMoveEvent(QMouseEvent* event) {
    const auto pos = event->position();
    if (!dragging && (pos - start).manhattanLength() < 4) return;
    dragging = true;
    offset += ((previous - pos) * window()->effectiveDevicePixelRatio()).toPoint();
    previous = pos;
    update();
}

void World::mouseReleaseEvent(QMouseEvent* event) {
    if (dragging) return;
    const auto pos = (event->position() * window()->effectiveDevicePixelRatio()).toPoint();
    auto& m = model(this);
    auto hit = trial::pick(m.session, view(), m.fraction, {pos.x(), pos.y()});
    if (hit.individual) {
        m.session.pin(*hit.individual);
        reset();
        m.refresh();
    }
}

void Plot::componentComplete() {
    QQuickPaintedItem::componentComplete();
    connect(this, &Plot::settingsChanged, this, [this] { update(); });
    connect(&model(this), &Model::historyChanged, this, [this] { update(); });
}

void Plot::paint(QPainter* p) {
    auto& m = model(this);
    const auto history = m.session.history();
    const int count = range ? std::min(int(history.size()), range) : int(history.size());
    const int first = int(history.size()) - count;
    const auto points = history.last(count);
    int peak = 1;
    for (const auto& point : points)
        for (auto key : trial::series)
            if (mask & (1 << int(key))) peak = std::max(peak, trial::value(point, key));

    QFont font("Segoe UI");
    font.setPixelSize(13);
    p->setFont(font);
    const QColor ink("#adbfca"), grid("#354450");
    const int rows = height() < 240 ? 4 : 5;
    const int unit = std::pow(10., std::max(0., std::floor(std::log10(double(peak)/rows))-1));
    const int interval = ((peak + rows*unit-1) / (rows*unit)) * unit;
    const QRectF box(44, 12, width()-64, height()-44);
    auto x = [&](int i) { return box.left() + box.width()*i/std::max(1, count-1); };
    auto y = [&](int n) { return box.bottom() - box.height()*n/(rows*interval); };
    for (int i = 0; i <= rows; ++i) {
        const double line = y(i*interval);
        p->setPen(grid);
        p->drawLine(QPointF(box.left(), line), QPointF(box.right(), line));
        p->setPen(ink);
        p->drawText(QRectF(0, line-12, 32, 24), Qt::AlignVCenter|Qt::AlignRight,
                    QString::number(i*interval));
    }
    const int ticks = std::min(count-1, std::max(1, int(box.width()/76)));
    for (int i = 0; i <= ticks; ++i) {
        const int at = qRound(double(i)*(count-1)/std::max(1, ticks));
        p->drawText(QRectF(x(at)-20, box.bottom()+8, 40, 20), Qt::AlignCenter,
                    QString::number(first+at+1));
    }
    p->setRenderHint(QPainter::Antialiasing);
    for (auto key : trial::series) {
        if (!(mask & (1 << int(key))) || !count) continue;
        QPolygonF path;
        for (int i = 0; i < count; ++i)
            path.append({x(i), y(trial::value(points[i], key))});
        const QColor color(m.colors.at(int(key)));
        p->setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPolyline(path);
        p->setBrush(color);
        p->drawEllipse(path.last(), 2.5, 2.5);
    }
}
