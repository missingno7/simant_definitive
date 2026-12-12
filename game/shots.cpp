#include "play.hpp"

#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace play;
    if (argc!=6) throw simant::Fault("game_shots ASSETS OUTPUT MODE SEED PASSES");
    Assets assets(argv[1]);
    Type type;
    Session session(assets,mode_number(argv[3]),static_cast<unsigned>(std::stoul(argv[4])));
    script(session,std::stoi(argv[5]));
    const auto& g=session.game();
    const auto p=simant::player_status(g);
    std::cout << argv[3] << " after " << simant::progress(g).elapsed_steps.raw()
              << " steps, plane " << simant::logical_view(g).plane.raw()
              << ", " << p.followers.raw() << " followers\n";
    for (auto v : {View{1280,720},View{1920,1080},View{2560,1440},View{3440,1440},View{3840,2160}}) {
        v.mouse_x=v.width*3/5;
        v.mouse_y=v.height*2/5;
        const auto l=layout(type,session,v);
        auto frame=draw(assets,session,l).flatten();
        const auto path=std::filesystem::path(argv[2])/(std::string(argv[3])+"-"+
            std::to_string(v.width)+"x"+std::to_string(v.height)+".rgba");
        std::ofstream out(path,std::ios::binary);
        out.write(reinterpret_cast<const char*>(frame.pixels.data()),
                  static_cast<std::streamsize>(frame.pixels.size()*sizeof(Pixel)));
        out.close();
        if (!out) throw simant::Fault("Cannot write "+path.string());
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
