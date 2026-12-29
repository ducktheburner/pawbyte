#include "../src/interaction.hpp"
#include <cstdlib>
#include <iostream>
using namespace paw;
void check(bool b,const char* why){if(!b){std::cerr<<why<<'\n';std::exit(1);}}
int main(){
    Interaction p;
    p.act(Action::Pat);check(p.reaction==Reaction::Heart&&!p.asleep,"pat");
    p.advance(2);check(p.reaction==Reaction::None,"heart expires");
    p.act(Action::Feed);check(p.stationary()&&p.reaction==Reaction::Snack,"feeding stops walking");
    p.advance(2);check(!p.stationary(),"feeding expires");
    p.act(Action::Nap);p.advance(100);check(p.asleep&&p.stationary()&&p.reaction==Reaction::Sleep,"nap persists");
    p.act(Action::Wake);check(!p.asleep&&p.reaction==Reaction::Heart,"wake");
    p.act(Action::Nap);p.act(Action::Play);check(!p.asleep&&p.reaction==Reaction::Star,"play wakes");
    p.advance(-10);check(p.remaining==1.5,"negative time ignored");
    std::cout<<"Interaction tests passed\n";
}
