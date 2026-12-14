#include "screen.hpp"
#include "painting.hpp"
#include <QEventLoop>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQuickRenderControl>
#include <QQuickRenderTarget>
#include <QQuickWindow>
#include <QTimer>
#include <chrono>
#include <cstring>

using namespace trial;
using Clock = std::chrono::steady_clock;

void initialize() {
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    if (QGuiApplication::platformName() != "offscreen")
        throw std::runtime_error("Expected offscreen software Qt");
    for (auto path : {TRIAL_FONT_REGULAR, TRIAL_FONT_BOLD}) {
        int id = QFontDatabase::addApplicationFont(path);
        if (!QFontDatabase::applicationFontFamilies(id).contains("Segoe UI"))
            throw std::runtime_error(std::string("Missing Segoe UI in ") + path);
    }
    qmlRegisterType<World>("Trial", 1, 0, "World");
    qmlRegisterType<Plot>("Trial", 1, 0, "Plot");
}

namespace {
struct Screen {
    Model game;
    QQmlEngine engine;
    QImage target, presented;
    QQuickRenderControl control;
    QQuickWindow window{&control};
    QQuickItem* root;
    World* world;
    bool dirty = true;
    Qt::MouseButtons buttons;

    QQuickItem* item(QString name) {
        auto find = [&](auto& self, QQuickItem* top) -> QQuickItem* {
            if (top->objectName() == name) return top;
            for (auto* child : top->childItems())
                if (auto* result = self(self, child)) return result;
            return nullptr;
        };
        if (auto* result = find(find, window.contentItem())) return result;
        throw std::runtime_error("Missing control " + name.toStdString());
    }

    explicit Screen(const Script& plan) : game(plan.strings) {
        if (window.rendererInterface()->graphicsApi() != QSGRendererInterface::Software)
            throw std::runtime_error("Software renderer required");
        auto [w, h, scale] = plan.display;
        double dpr = scale/100.;
        target = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        presented = QImage(target.size(), target.format());
        target.setDevicePixelRatio(dpr);
        auto surface = QQuickRenderTarget::fromPaintDevice(&target);
        surface.setDevicePixelRatio(dpr);
        window.setRenderTarget(surface);
        window.resize(qRound(w/dpr), qRound(h/dpr));
        window.contentItem()->setSize(window.size());
        if (window.effectiveDevicePixelRatio() != dpr) throw std::runtime_error("DPR mismatch");
        QObject::connect(&control, &QQuickRenderControl::renderRequested, [&] { dirty = true; });
        QObject::connect(&control, &QQuickRenderControl::sceneChanged, [&] { dirty = true; });
        engine.rootContext()->setContextProperty("game", &game);
        QQmlComponent component(&engine, QUrl("qrc:/Main.qml"));
        if (!component.isReady()) throw std::runtime_error(component.errorString().toStdString());
        root = qobject_cast<QQuickItem*>(component.create());
        if (!root) throw std::runtime_error(component.errorString().toStdString());
        root->setParent(window.contentItem());
        root->setParentItem(window.contentItem());
        root->setSize(window.size());
        world = qobject_cast<World*>(item("world"));
        QObject::connect(&game, &Model::changed, world, [this] { world->update(); });
        QFocusEvent focus(QEvent::FocusIn);
        QCoreApplication::sendEvent(&window, &focus);
        layout();
    }

    ~Screen() {
        control.invalidate();
        delete root;
    }

    void layout() {
        QCoreApplication::processEvents();
        control.polishItems();
    }

    Frame frame(double fraction, bool step = false) {
        auto begin = Clock::now();
        if (step) game.refresh();
        if (game.fraction != fraction) {
            game.fraction = fraction;
            world->update();
        }
        layout();
        auto polished = Clock::now();
        const bool redraw = std::exchange(dirty, false);
        if (redraw) {
            control.sync();
            control.render();
        }
        auto painted = Clock::now();
        size_t bytes = redraw ? target.sizeInBytes() : 0;
        if (redraw) std::memcpy(presented.bits(), target.constBits(), bytes);
        auto end = Clock::now();
        using Ms = std::chrono::duration<double, std::milli>;
        return {Ms(polished-begin).count(), Ms(painted-polished).count(), Ms(end-begin).count(), bytes, redraw};
    }

    QPointF position(const Mouse& input) {
        QQuickItem* region = root;
        switch (input.region) {
        case Region::worker: {
            auto v = world->view();
            const auto center = project(v, worker(game.session).cell);
            return world->mapToScene(QPointF(center.x, center.y)/window.effectiveDevicePixelRatio());
        }
        case Region::window: break;
        case Region::statistics_toggle: region = item("toggle"); break;
        case Region::black_food: region = item("food"); break;
        case Region::attack: region = item("attack"); break;
        case Region::inspector_edge: region = item("edge"); break;
        }
        return region->mapToScene({input.x*region->width(), input.y*region->height()});
    }

    void dispatch(Mouse input) {
        auto pos = position(input);
        auto type = QEvent::MouseMove;
        if (input.event == Pointer::press) {
            type = QEvent::MouseButtonPress;
            buttons = Qt::LeftButton;
        } else if (input.event == Pointer::release) {
            type = QEvent::MouseButtonRelease;
            buttons = Qt::NoButton;
        }
        QMouseEvent event(type, pos, pos, pos, type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          buttons, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &event);
        if (input.region == Region::worker && input.event == Pointer::release &&
            (!game.session.pinned() || game.session.pinned()->last.id != worker(game.session).id))
            throw std::runtime_error("Worker missed");
    }

    void dispatch(Key key) {
        auto code = key == Key::space ? Qt::Key_Space : key == Key::enter ? Qt::Key_Return : Qt::Key_Tab;
        for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
            QKeyEvent event(type, code, key == Key::shift_tab ? Qt::ShiftModifier : Qt::NoModifier);
            QCoreApplication::sendEvent(&window, &event);
        }
    }

    void dispatch(RunTo run) {
        game.session.run_to(run.step);
        game.refresh();
    }

    void drive(const Script& plan, Moment moment) {
        for (const auto& action : plan.actions) {
            std::visit([&](auto input) { dispatch(input); }, action);
            layout();
        }
        if (moment == Moment::refused) {
            QEventLoop loop;
            QTimer::singleShot(420, &loop, &QEventLoop::quit);
            loop.exec();
        }
        if (moment != Moment::start && (!item("panel")->property("expanded").toBool() ||
            item("panel")->property("mask").toInt() != 7)) throw std::runtime_error("Statistics input failed");
        if (moment == Moment::long_text && item("inspector")->width() != 296)
            throw std::runtime_error("Splitter drag failed");
        if (moment == Moment::focus && !item("range")->hasActiveFocus())
            throw std::runtime_error("Tab sequence failed");
        frame(shot_fraction);
    }

    void testKeyboard() {
        dispatch(Key::enter);
        dispatch(Key::space);
        dispatch(Key::shift_tab);
        layout();
        if (!item("line9")->hasActiveFocus() || item("panel")->property("rangeIndex").toInt() != 2)
            throw std::runtime_error("Range activation or reverse focus failed");
        for (int i = 0; i < 10 && !item("log")->hasActiveFocus(); ++i)
            dispatch(Key::tab);
        if (!item("log")->hasActiveFocus()) throw std::runtime_error("Transitions unreachable");
        auto* log = item("log");
        if (log->property("contentHeight").toDouble() > log->height()) {
            QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
            QCoreApplication::sendEvent(&window, &down);
            layout();
            if (log->property("contentItem").value<QObject*>()->property("contentY").toDouble() <= 0)
                throw std::runtime_error("Transitions did not scroll");
        }
        dispatch(Key::shift_tab);
        if (!item("exchange")->hasActiveFocus()) throw std::runtime_error("Exchange unreachable");
        dispatch(Key::space);
        layout();
        if (!game.session.pinned()->last.controlled) throw std::runtime_error("Exchange failed");
        for (int i = 0; i < 6 && !item("unpin")->hasActiveFocus(); ++i)
            dispatch(Key::shift_tab);
        dispatch(Key::enter);
        layout();
        if (game.session.pinned()) throw std::runtime_error("Keyboard unpin failed");
    }
};
}

QImage replay(Moment moment, Display display, std::vector<Frame>* frames, bool advancing) {
    auto plan = script(moment, display);
    Screen screen(plan);
    screen.drive(plan, moment);
    if (moment == Moment::focus) screen.testKeyboard();
    if (frames) {
        frames->reserve(frame_count);
        for (int i = 0; i < frame_count; ++i) {
            bool step = advancing && i % frames_per_step == 0;
            if (step) screen.game.session.advance();
            double fraction = advancing ? (i % frames_per_step + 1.) / frames_per_step : shot_fraction;
            frames->push_back(screen.frame(fraction, step));
        }
    }
    return screen.presented;
}
