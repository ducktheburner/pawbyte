#include "../src/compositor.hpp"
#include <cstdlib>
#include <iostream>
using namespace paw;
void check(bool b,const char *why){if(!b){std::cerr<<why<<'\n';std::exit(1);}}
QJsonArray data(const char *s){return QJsonDocument::fromJson(s).array();}
int main(){
    const QHash<QString,QRectF> screens{{"DP-1",QRectF(1000,0,1920,1080)}};
    auto mons=data(R"([{"id":1,"name":"DP-1","focused":true,"activeWorkspace":{"id":3},"specialWorkspace":{"id":0}}])");
    auto clients=data(R"([{"monitor":1,"workspace":{"id":3},"at":[1100,50],"size":[400,300],"mapped":true,"fullscreen":2,"focusHistoryID":0},{"monitor":1,"workspace":{"id":4},"at":[1200,50],"size":[400,300]},{"monitor":1,"workspace":{"id":3},"hidden":true,"at":[1200,50],"size":[400,300]}])");
    auto h=hyprSnapshot(mons,clients,screens);
    check(h.windows.size()==1&&h.windows[0]==QRectF(1100,50,400,300),"hypr active workspace only");
    check(h.fullscreen==screens.value("DP-1"),"hypr fullscreen screen");
    auto ws=data(R"([{"id":4,"is_active":true,"output":"DP-1"},{"id":5,"is_active":false,"output":"DP-1"}])");
    auto win=data(R"([{"workspace_id":4,"layout":{"tile_pos_in_workspace_view":[40,50],"tile_size":[300,200]}},{"workspace_id":4,"layout":{"tile_pos_in_workspace_view":null,"tile_size":[500,500]}},{"workspace_id":5,"layout":{"tile_pos_in_workspace_view":[10,10],"tile_size":[300,400]}}])");
    auto n=niriSnapshot(ws,win,screens);
    check(n.windows.size()==1&&n.windows[0]==QRectF(1040,50,300,200),"niri geometry and output offset, skip unknown/inactive");
    check(!n.fullscreen.isValid(),"no invented fullscreen");
    std::cout<<"Compositor parser fixture tests passed\n";
}
