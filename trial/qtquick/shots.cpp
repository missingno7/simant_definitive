#include "screen.hpp"
#include <QGuiApplication>
#include <chrono>
#include <iostream>

int main(int argc, char** argv) try {
    using namespace trial;
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    QGuiApplication app(argc, argv);
    initialize();
    for (auto d : shots) {
        for (auto moment : moments) {
            auto image = replay(moment, d);
            if (d == shots[0] && moment == Moment::start) {
                std::chrono::duration<double, std::milli> startup = Clock::now()-start;
                std::cout << "Startup ms " << startup.count() << std::endl;
            }
            image = image.convertToFormat(QImage::Format_RGBA8888);
            auto path = shot_path(SHOT_DIR, moment, d);
            write_png(path, d.width, d.height, {image.constBits(), size_t(image.sizeInBytes())});
            std::cout << path.filename().string() << std::endl;
        }
    }
    // Exercise compact layouts without producing extra PNGs.
    for (auto scale : {125, 150, 200}) {
        replay(Moment::long_text, {1280,720,scale});
        replay(Moment::focus, {1280,720,scale});
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
