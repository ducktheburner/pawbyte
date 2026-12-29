#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include "../src/interaction.hpp"
namespace winart {
using Pixels=std::array<uint32_t,256>;
inline Pixels draw(int kind,int pose,bool left,paw::Reaction reaction) {
    static constexpr const char* art[3][16]={
        {"................",
         "...O.......O....",
         "..OFO.....OFO...",
         "..OFFO...OFFO...",
         "..OFFFFOFFFO....",
         "..OFFffffffO....",
         "..OffOffOffO....",
         "..OffOffOffO....",
         "..OfffNOfffO....",
         "...OffffffO...O.",
         "....OFFFFOO..OFO",
         "....OFFFFFO.OFfO",
         "...OFFFFFFOOFfO.",
         "...OFFFFFFFffO..",
         "....OFO.OFOOO...",
         "....OO..OO......"},
        {"................",
         "................",
         "................",
         "....OO....OO....",
         "...OGGO..OGGO...",
         "...OGNO..ONGO...",
         "..OGGGGGGGGGGO..",
         "..OGGGGGGGGGGO..",
         "..OGGggggggGGO..",
         "..OGgNggggNgGO..",
         "...OggNNNNggO...",
         "...OGggggggGO...",
         "..OGGGGGGGGGGO..",
         ".OGGOGGGGGOGGO..",
         ".OOO.OOOOO.OOO..",
         "................"},
        {"................",
         "...O......O.....",
         "..OCO....OCO....",
         "..OCCOOOOCCO....",
         "..OCCCCCCCCO....",
         "..OCCccccCCO....",
         "..OCNccccNCO....",
         "..OCccNcccCO....",
         "...OcccccCO.....",
         "....OCCCCO....O.",
         "....OCCCCCO..OCO",
         "...OCCCCCCO.OCO.",
         "...OCCCCCCOOCO..",
         "...OCCCCCCCCO...",
         "....OCO.OCOO....",
         "....OO..OO......"}
    };
    constexpr uint32_t outline=0xff252636,eyes=0xff20242d;
    constexpr uint32_t main[3]={0xffe98a47,0xff65ad78,0xffa7a6dc};
    constexpr uint32_t light[3]={0xffffe1ad,0xffc5e99b,0xfff2e7ff};
    Pixels im{};
    kind=std::clamp(kind,0,2);
    for(int y=0;y<16;++y)for(int x=0;x<16;++x){
        char c=art[kind][y][x];if(c=='.')continue;
        int yy=y;
        if(pose==1&&y>=14&&x<8)yy=std::max(0,y-1);
        if(pose==2&&y>=14&&x>=8)yy=std::max(0,y-1);
        if(pose==3&&y<11)yy=std::min(15,y+1);
        if(kind==1)yy=std::min(15,yy+1);
        im[yy*16+(left?15-x:x)]=c=='O'?outline:c=='N'?eyes:(c=='f'||c=='g'||c=='c')?light[kind]:main[kind];
    }
    if(reaction==paw::Reaction::None)return im;
    const char* shape[5]={".....",".....",".....",".....","....."};
    uint32_t color=0xff7298ff;
    switch(reaction){
    case paw::Reaction::Heart:shape[0]=".#.#.";shape[1]="#####";shape[2]="#####";shape[3]=".###.";shape[4]="..#..";color=0xffff7298;break;
    case paw::Reaction::Snack:shape[0]="..#..";shape[1]=".###.";shape[2]="#####";shape[3]="#####";shape[4]=".###.";color=0xfff4b65b;break;
    case paw::Reaction::Star:shape[0]="..#..";shape[1]="..#..";shape[2]="#####";shape[3]=".###.";shape[4]=".#.#.";color=0xffffe37b;break;
    case paw::Reaction::Sleep:shape[0]=".####";shape[1]="...#.";shape[2]="..#..";shape[3]=".#...";shape[4]="####.";color=0xff91caf4;break;
    default:break;
    }
    int ox=left?0:10;
    for(int y=0;y<5;++y)for(int x=0;x<5;++x)if(shape[y][x]=='#')im[(y+1)*16+ox+x+1]=outline;
    for(int y=0;y<5;++y)for(int x=0;x<5;++x)if(shape[y][x]=='#')im[y*16+ox+x]=color;
    return im;
}
}
