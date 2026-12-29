#include "../src/physics.hpp"
#include <cstdlib>
#include <iostream>
using namespace paw;
void check(bool b,const char* reason){ if(!b){ std::cerr<<reason<<'\n'; std::exit(1); } }
int main(){
    Bounds a{0,0,800,600}; Body b{100,0,0,0,false};
    for(int i=0;i<120;i++) step(b,a,48,{{0,300,240}},.04);
    check(b.grounded&&b.y==192,"land on window");
    b.vx=100;
    for(int i=0;i<130;i++) step(b,a,48,{{0,300,240}},.04);
    check(b.grounded&&b.y==552,"fall from window");
    b={751,552,100,0,true}; step(b,a,48,{},.04);
    check(b.x==752&&b.vx<0,"bounce at boundary");
    b={100,552,0,-370,true}; step(b,a,48,{},.04);
    check(b.y<552&&!b.grounded,"jump");
    b={100,192,0,0,true}; for(int i=0;i<120;i++) step(b,a,48,{},.04);
    check(b.y==552,"closed window falls");
    std::cout<<"Physics tests passed\n";
}
