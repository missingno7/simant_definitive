#include "screen.hpp"
#include <QGuiApplication>
#include <iostream>

int main(int argc, char** argv) try {
    using namespace trial;
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    QGuiApplication app(argc, argv);
    initialize();
    Measurements results;
    for (size_t i = 0; i < results.size(); ++i)
        replay(Moment::pinned, cases[i].display, &results[i], cases[i].advancing);
    write_bench(SHOT_DIR, results);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
