// Driver for worldgen_compare.py: prints every binding before and after one call.
#include <iostream>
#include "simant/binding.hpp"
#include "simant/presentation.hpp"
#include "simant/world_generation.hpp"
using namespace simant;
void dump(const Game& g) {
    for(const auto& b:bindings()){
        std::cout << b.name << ' ' << static_cast<int>(b.type);
        for(std::size_t i=0;i<b.count;i++) std::cout << ' ' << b.get(g,i);
        std::cout << '\n';
    }
    std::cout << "-\n";
}
int main(){
    Game g;
    int x;
    for(auto& k:g.sine){std::cin>>x;k=i16::wrap(x);}
    int type,seed,black,red,px,py;
    std::cin>>type>>seed>>black>>red>>px>>py;
    g.type=i16::wrap(type);
    g.runtime=RuntimeRng(424242);
    g.just_transferred=1;
    g.player.nest_started=i16::wrap(black>0);
    if(seed==-2) {
        g.type=0;

        g.lesson=6;
        g.lesson_given=1;
        g.view.columns=20;
        g.view.rows=13;
        g.just_transferred=0;
        g.controls.tool=10;
        g.view.prompts = {0x93000000, 26};
        g.controls.saved_pause=1;
        g.black.stored_queens=7;
        g.clocks.game_time=77;
        g.clocks.cycle=42;
        g.history.score=123;
    }
    dump(g);
    if(seed==-2){g.dirty=1;new_game(g,i16::wrap(type));}
    else if(seed<0)rand_yard(g);
    else rand_world(g,u16::wrap(seed),i16::wrap(black),i16::wrap(red),i16::wrap(px),i16::wrap(py));
    dump(g);
}
