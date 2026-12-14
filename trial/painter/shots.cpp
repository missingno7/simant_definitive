#include "screen.hpp"
#include <iostream>

int main(int argc,char** argv) try {
    using namespace trial;
    using namespace painter;
    offscreen();
    if (argc==2 && string_view(argv[1])=="--test") {
        for (int scale : {100,125,150,200}) {
            for (auto size : {shots[0],shots[1],shots[3]}) {
                size.scale=scale;
                for (auto m : {Moment::focus,Moment::long_text}) {
                    auto plan=script(m,size);
                    Screen ui(plan);
                    replay(ui,plan);
                    ui.verify(m);
                    if (m==Moment::focus) ui.test_controls();
                }
            }
        }
    } else {
        for (auto size : shots) for (auto m : moments) {
            auto plan=script(m,size);
            Screen ui(plan);
            replay(ui,plan);
            ui.verify(m);
            auto path=shot_path(SHOT_DIR,m,size);
            write_png(path,size.width,size.height,ui.pixels());
            std::cout << path.filename() << std::endl;
        }
    }
    SDL_Quit();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
