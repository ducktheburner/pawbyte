#pragma once
#include <QPainter>
#include <QImage>
#include <QColor>
#include <array>
// Original 16 x 16 hand-drawn sprite maps, no external artwork.
inline QImage sprite(int kind, int pose, bool left) {
    static constexpr const char* art[3][16]={
        { // ember fox
          "................","...O.......O....","..OFO.....OFO...",
          "..OFFO...OFFO...","..OFFFFOFFFO....","..OFFffffffO....",
          "..OffOffOffO....","..OffOffOffO....","..OfffNOfffO....",
          "...OffffffO...O.","....OFFFFOO..OFO","....OFFFFFO.OFfO",
          "...OFFFFFFOOFfO.","...OFFFFFFFffO..","....OFO.OFOOO...",
          "....OO..OO......"},
        { // moss frog
          "................","................","................",
          "....OO....OO....","...OGGO..OGGO...","...OGNO..ONGO...",
          "..OGGGGGGGGGGO..","..OGGGGGGGGGGO..","..OGGggggggGGO..",
          "..OGgNggggNgGO..","...OggNNNNggO...","...OGggggggGO...",
          "..OGGGGGGGGGGO..",".OGGOGGGGGOGGO..",".OOO.OOOOO.OOO..",
          "................"},
        { // cloud cat
          "................","...O......O.....","..OCO....OCO....",
          "..OCCOOOOCCO....","..OCCCCCCCCO....","..OCCccccCCO....",
          "..OCNccccNCO....","..OCccNcccCO....","...OcccccCO.....",
          "....OCCCCO....O.","....OCCCCCO..OCO","...OCCCCCCO.OCO.",
          "...OCCCCCCOOCO..","...OCCCCCCCCO...","....OCO.OCOO....",
          "....OO..OO......"}
    };
    const QColor outline("#252636"), eyes("#20242d");
    QImage im(16,16,QImage::Format_ARGB32_Premultiplied); im.fill(Qt::transparent);
    const QColor main=kind==0?QColor("#e98a47"):kind==1?QColor("#65ad78"):QColor("#a7a6dc");
    const QColor highlight=kind==0?QColor("#ffe1ad"):kind==1?QColor("#c5e99b"):QColor("#f2e7ff");
    for(int y=0;y<16;++y) for(int x=0;x<16;++x) {
        char c=art[kind][y][x]; if(c=='.') continue;
        int yy=y;
        // Walking alternates feet; resting gives a one-pixel squash.
        if(pose==1 && y>=14 && x<8) yy=std::max(0,y-1);
        if(pose==2 && y>=14 && x>=8) yy=std::max(0,y-1);
        if(pose==3 && y<11) yy=std::min(15,y+1);
        if(kind==1) yy=std::min(15,yy+1);
        im.setPixelColor(left?15-x:x,yy,c=='O'?outline:c=='N'?eyes:(c=='f'||c=='g'||c=='c')?highlight:main);
    }
    return im;
}
