#include "art.hpp"
#include <cstdlib>
#include <iostream>
int main(){
    for(int k=0;k<3;k++)for(int p=0;p<4;p++){
        auto l=winart::draw(k,p,true,paw::Reaction::None),r=winart::draw(k,p,false,paw::Reaction::None);
        int filled=0,clear=0;
        for(int y=0;y<16;y++)for(int x=0;x<16;x++){auto c=r[y*16+x];if(c!=l[y*16+15-x])return 1;
            if(c>>24)++filled;else ++clear;}
        if(!filled||!clear)return 2;
        for(auto reaction:{paw::Reaction::Heart,paw::Reaction::Snack,paw::Reaction::Star,paw::Reaction::Sleep})
            if(winart::draw(k,p,false,reaction)==r)return 3;
    }
    std::cout<<"Windows pixel sprite and reaction tests passed\n";
}
