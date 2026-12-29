#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <climits>
#include <iterator>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "../src/physics.hpp"
#include "../src/interaction.hpp"
#include "art.hpp"

namespace {
constexpr wchar_t CTRL[]=L"Pawbyte.Controller.030", PET[]=L"Pawbyte.Pet.030";
constexpr UINT TRAY=WM_APP+1, GEOMETRY=WM_APP+2, CONTROLS=WM_APP+3, QUIT=WM_APP+4;
constexpr UINT_PTR ANIM=1, DEBOUNCE=2;
constexpr UINT ID_HIDE=100,ID_PAUSE=101,ID_RESPAWN=102,ID_FULLSCREEN=103,ID_LOGIN=104,ID_HELP=105,ID_QUIT=106;
constexpr UINT ID_PAT=110,ID_FEED=111,ID_PLAY=112,ID_NAP=113,ID_WAKE=114;
constexpr UINT ID_KIND=200,ID_COUNT=220,ID_SIZE=240,ID_SPEED=260,ID_FPS=280;
constexpr int sizes[]={32,48,64,96}, counts[]={1,2,3,4,6,8}, speeds[]={24,42,76}, rates[]={15,20,30};
std::mt19937 rng(std::random_device{}());
double rnd(){return std::generate_canonical<double,24>(rng);}
std::wstring settingsPath(){
    PWSTR path=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&path)))return {};
    std::wstring base(path);CoTaskMemFree(path);base+=L"\\Pawbyte";CreateDirectoryW(base.c_str(),nullptr);
    return base+L"\\settings.ini";
}
struct Settings{
    std::wstring path=settingsPath();int count=2,size=48,kind=-1,speed=42,fps=20;bool avoid=true;
    int get(const wchar_t*k,int d){return path.empty()?d:static_cast<int>(GetPrivateProfileIntW(L"Pawbyte",k,d,path.c_str()));}
    void load(){
        count=std::clamp(get(L"count",2),1,8);size=get(L"size",48);kind=std::clamp(get(L"kind",-1),-1,2);
        speed=std::clamp(get(L"speed",42),20,90);fps=get(L"fps",20);avoid=get(L"avoid",1)!=0;
        if(std::find(std::begin(sizes),std::end(sizes),size)==std::end(sizes))size=48;
        if(std::find(std::begin(rates),std::end(rates),fps)==std::end(rates))fps=20;
    }
    void save(){
        if(path.empty())return;
        auto put=[&](const wchar_t*k,int v){WritePrivateProfileStringW(L"Pawbyte",k,std::to_wstring(v).c_str(),path.c_str());};
        put(L"count",count);put(L"size",size);put(L"kind",kind);put(L"speed",speed);put(L"fps",fps);put(L"avoid",avoid);
    }
};
struct Monitor{HMONITOR handle{};RECT full{},work{};};
BOOL CALLBACK enumMon(HMONITOR h,HDC,LPRECT,LPARAM ptr){
    MONITORINFO mi{sizeof(mi)};if(GetMonitorInfoW(h,&mi))reinterpret_cast<std::vector<Monitor>*>(ptr)->push_back({h,mi.rcMonitor,mi.rcWork});return TRUE;
}
RECT frame(HWND h){RECT r{};if(FAILED(DwmGetWindowAttribute(h,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof(r))))GetWindowRect(h,&r);return r;}
bool overlap(RECT a,RECT b){RECT r{};return IntersectRect(&r,&a,&b)!=FALSE;}
bool covers(RECT a,RECT b){return a.left<=b.left+2&&a.top<=b.top+2&&a.right>=b.right-2&&a.bottom>=b.bottom-2;}
std::wstring exePath(){std::wstring path(32768,L'\0');DWORD n=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));path.resize(n);return path;}
constexpr wchar_t RUN_KEY[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
bool loginEnabled(){HKEY k{};if(RegOpenKeyExW(HKEY_CURRENT_USER,RUN_KEY,0,KEY_QUERY_VALUE,&k)!=ERROR_SUCCESS)return false;auto r=RegQueryValueExW(k,L"Pawbyte",nullptr,nullptr,nullptr,nullptr);RegCloseKey(k);return r==ERROR_SUCCESS;}
bool setLogin(bool on){
    HKEY k{};if(RegCreateKeyExW(HKEY_CURRENT_USER,RUN_KEY,0,nullptr,0,KEY_SET_VALUE,nullptr,&k,nullptr)!=ERROR_SUCCESS)return false;
    LONG result;
    if(on){std::wstring value=L"\""+exePath()+L"\"";result=RegSetValueExW(k,L"Pawbyte",0,REG_SZ,reinterpret_cast<const BYTE*>(value.c_str()),static_cast<DWORD>((value.size()+1)*sizeof(wchar_t)));}
    else result=RegDeleteValueW(k,L"Pawbyte");
    RegCloseKey(k);return result==ERROR_SUCCESS||(!on&&result==ERROR_FILE_NOT_FOUND);
}
class App;
App* app=nullptr;
class Pet {
public:
    Pet(App* owner,Monitor monitor,int kind,int size);
    ~Pet();
    static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM);
    void tick(double,const std::vector<paw::Ledge>&,int,bool,bool);
    void interact(paw::Action);
    void mouse(UINT);
    void draw(int);
    void move();
    void finishPress();
    bool active(bool paused)const{return visible&&(pressed||(!paused&&(!interaction.asleep||!body.grounded)));}
    HWND hwnd{};App* owner;Monitor mon;int kind,size;bool visible=false;
private:
    paw::Body body; paw::Interaction interaction;
    HDC dc{};HBITMAP bitmap{},oldBitmap{};uint32_t* bits{};
    int direction=1,lastX=INT_MIN,lastY=INT_MIN,pose=-1;bool lastLeft=false;
    paw::Reaction lastReaction=paw::Reaction::None;bool pressed=false,dragging=false;
    POINT start{},previous{};ULONGLONG lastDrag=0,lastClick=0;
    double rest=0,time=0;
};
class App{
public:
    Settings cfg;HWND hwnd{};std::vector<Monitor> monitors;std::vector<std::unique_ptr<Pet>> pets;
    std::vector<RECT> windows;HMONITOR fullscreen{};bool paused=false,hidden=false,running=false,geometryPending=false;
    std::atomic_bool eventQueued{false};ULONGLONG last=0;int timerInterval=0;
    NOTIFYICONDATAW tray{};HICON icon{};HWINEVENTHOOK foregroundHook{},geometryHook{},visibilityHook{};
    UINT taskbarCreated{};
    HINSTANCE instance{};
    App(HINSTANCE h):instance(h){cfg.load();}
    ~App(){
        if(foregroundHook)UnhookWinEvent(foregroundHook);if(geometryHook)UnhookWinEvent(geometryHook);if(visibilityHook)UnhookWinEvent(visibilityHook);
        pets.clear();if(hwnd){KillTimer(hwnd,ANIM);KillTimer(hwnd,DEBOUNCE);Shell_NotifyIconW(NIM_DELETE,&tray);}
        if(icon)DestroyIcon(icon);
    }
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
        if(m==WM_NCCREATE){auto c=reinterpret_cast<CREATESTRUCTW*>(l);auto a=static_cast<App*>(c->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(a));a->hwnd=h;}
        auto a=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        return a?a->message(m,w,l):DefWindowProcW(h,m,w,l);
    }
    bool init(){
        WNDCLASSW c{};c.hInstance=instance;c.lpfnWndProc=proc;c.lpszClassName=CTRL;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        if(!RegisterClassW(&c))return false;
        c.lpfnWndProc=Pet::proc;c.style=CS_DBLCLKS;c.lpszClassName=PET;
        if(!RegisterClassW(&c))return false;
        hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,CTRL,L"Pawbyte",WS_OVERLAPPED,0,0,0,0,nullptr,nullptr,instance,this);
        if(!hwnd)return false;
        icon=makeIcon();tray.cbSize=sizeof(tray);tray.hWnd=hwnd;tray.uID=1;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;tray.uCallbackMessage=TRAY;tray.hIcon=icon?icon:LoadIconW(nullptr,IDI_APPLICATION);
        lstrcpynW(tray.szTip,L"Pawbyte - click to control pets",ARRAYSIZE(tray.szTip));
        taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");addTray();
        foregroundHook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,event,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
        visibilityHook=SetWinEventHook(EVENT_OBJECT_CREATE,EVENT_OBJECT_HIDE,nullptr,event,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
        geometryHook=SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,EVENT_OBJECT_LOCATIONCHANGE,nullptr,event,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
        rebuild();return true;
    }
    static HICON makeIcon(){
        auto px=winart::draw(0,0,false,paw::Reaction::None);
        BITMAPV5HEADER h{};h.bV5Size=sizeof(h);h.bV5Width=32;h.bV5Height=-32;h.bV5Planes=1;h.bV5BitCount=32;h.bV5Compression=BI_BITFIELDS;
        h.bV5RedMask=0x00ff0000;h.bV5GreenMask=0x0000ff00;h.bV5BlueMask=0x000000ff;h.bV5AlphaMask=0xff000000;
        void* mem=nullptr;HDC screen=GetDC(nullptr);HBITMAP color=CreateDIBSection(screen,reinterpret_cast<BITMAPINFO*>(&h),DIB_RGB_COLORS,&mem,nullptr,0);ReleaseDC(nullptr,screen);
        if(!color||!mem){if(color)DeleteObject(color);return nullptr;}
        auto b=static_cast<uint32_t*>(mem);for(int y=0;y<32;++y)for(int x=0;x<32;++x)b[y*32+x]=px[(y/2)*16+x/2];
        std::array<unsigned char,128> mask{};HBITMAP mono=CreateBitmap(32,32,1,1,mask.data());
        ICONINFO info{};info.fIcon=TRUE;info.hbmColor=color;info.hbmMask=mono;auto result=CreateIconIndirect(&info);
        DeleteObject(color);if(mono)DeleteObject(mono);return result;
    }
    void addTray(){Shell_NotifyIconW(NIM_ADD,&tray);}
    static void CALLBACK event(HWINEVENTHOOK,DWORD event,HWND h,LONG object,LONG child,DWORD,DWORD){
        if(!app||!app->hwnd||!h)return;
        if(event!=EVENT_SYSTEM_FOREGROUND&&(object!=OBJID_WINDOW||child!=0))return;
        if(!app->eventQueued.exchange(true))PostMessageW(app->hwnd,GEOMETRY,0,0);
    }
    static BOOL CALLBACK collect(HWND h,LPARAM ptr){
        auto a=reinterpret_cast<App*>(ptr);DWORD pid=0;GetWindowThreadProcessId(h,&pid);
        if(pid==GetCurrentProcessId()||h==GetShellWindow()||h==GetDesktopWindow()||!IsWindowVisible(h)||IsIconic(h))return TRUE;
        LONG_PTR ex=GetWindowLongPtrW(h,GWL_EXSTYLE);if(ex&WS_EX_TOOLWINDOW)return TRUE;
        DWORD cloaked=0;if(SUCCEEDED(DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked)return TRUE;
        RECT r=frame(h);if(r.right-r.left>20&&r.bottom-r.top>20)a->windows.push_back(r);return TRUE;
    }
    void refreshGeometry(){
        windows.clear();EnumWindows(collect,reinterpret_cast<LPARAM>(this));fullscreen=nullptr;
        HWND fg=GetForegroundWindow();if(fg&&IsWindowVisible(fg)&&!IsIconic(fg)){
            DWORD pid=0;GetWindowThreadProcessId(fg,&pid);
            if(pid!=GetCurrentProcessId()&&fg!=GetShellWindow()){
                RECT r=frame(fg);for(const auto&m:monitors)if(covers(r,m.full)){fullscreen=m.handle;break;}
            }
        }
        ledgeCache.clear();ledgeCache.resize(monitors.size());
        for(size_t i=0;i<monitors.size();++i)for(auto r:windows)if(overlap(r,monitors[i].work))ledgeCache[i].push_back({double(r.left),double(r.right),double(r.top)});
    }
    void rebuild(){
        pets.clear();monitors.clear();EnumDisplayMonitors(nullptr,nullptr,enumMon,reinterpret_cast<LPARAM>(&monitors));
        refreshGeometry();
        for(int i=0;i<cfg.count&&!monitors.empty();++i){
            auto p=std::make_unique<Pet>(this,monitors[i%monitors.size()],cfg.kind<0?i%3:cfg.kind,cfg.size);
            if(p->hwnd)pets.push_back(std::move(p));
        }
        last=0;refresh();
    }
    void refresh(){
        const auto now=GetTickCount64();double dt=last?std::min(.06,(now-last)/1000.0):.04;last=now;
        static const std::vector<paw::Ledge> empty;
        for(auto& p:pets){
            size_t i=0;while(i<monitors.size()&&monitors[i].handle!=p->mon.handle)++i;
            bool hide=hidden||(cfg.avoid&&fullscreen==p->mon.handle);
            p->tick(dt,i<ledgeCache.size()?ledgeCache[i]:empty,cfg.speed,paused,hide);
        }
        updateTimer();
    }
    void updateTimer(){
        bool need=!hidden&&std::any_of(pets.begin(),pets.end(),[this](auto& p){return p->active(paused);});
        int interval=1000/cfg.fps;
        if(!need){if(running)KillTimer(hwnd,ANIM);running=false;last=0;return;}
        if(!running||timerInterval!=interval){if(running)KillTimer(hwnd,ANIM);running=SetTimer(hwnd,ANIM,interval,nullptr)!=0;timerInterval=interval;last=GetTickCount64();}
    }
    void all(paw::Action a){for(auto& p:pets)p->interact(a);refresh();}
    void menu(){
        HMENU m=CreatePopupMenu();if(!m)return;
        AppendMenuW(m,MF_STRING|(paused?MF_CHECKED:0),ID_PAUSE,L"Pause movement");
        AppendMenuW(m,MF_STRING|(hidden?MF_CHECKED:0),ID_HIDE,L"Hide pets");
        AppendMenuW(m,MF_STRING,ID_RESPAWN,L"Respawn pets");
        HMENU inter=CreatePopupMenu();
        AppendMenuW(inter,MF_STRING,ID_PAT,L"Pat all");AppendMenuW(inter,MF_STRING,ID_FEED,L"Feed all");AppendMenuW(inter,MF_STRING,ID_PLAY,L"Play with all");AppendMenuW(inter,MF_STRING,ID_NAP,L"Nap time");AppendMenuW(inter,MF_STRING,ID_WAKE,L"Wake all");AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(inter),L"Interact with pets");
        auto options=[&](const wchar_t* label,UINT first,const int* values,int n,int current,const wchar_t* const* labels){
            HMENU sub=CreatePopupMenu();for(int i=0;i<n;++i){std::wstring text=labels?labels[i]:std::to_wstring(values[i]);AppendMenuW(sub,MF_STRING|(current==values[i]?MF_CHECKED:0),first+i,text.c_str());}
            AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),label);
        };
        const int kinds[]={-1,0,1,2};const wchar_t* names[]={L"Mixed",L"Ember fox",L"Moss frog",L"Cloud cat"};const wchar_t* movement[]={L"Slow",L"Normal",L"Fast"};const wchar_t* fpsNames[]={L"Eco 15 FPS",L"Balanced 20 FPS",L"Smooth 30 FPS"};
        options(L"Character",ID_KIND,kinds,4,cfg.kind,names);options(L"Pet count",ID_COUNT,counts,6,cfg.count,nullptr);options(L"Size (px)",ID_SIZE,sizes,4,cfg.size,nullptr);options(L"Movement",ID_SPEED,speeds,3,cfg.speed,movement);options(L"Animation rate",ID_FPS,rates,3,cfg.fps,fpsNames);
        AppendMenuW(m,MF_STRING|(cfg.avoid?MF_CHECKED:0),ID_FULLSCREEN,L"Hide during fullscreen");
        AppendMenuW(m,MF_STRING|(loginEnabled()?MF_CHECKED:0),ID_LOGIN,L"Launch at login");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);AppendMenuW(m,MF_STRING,ID_HELP,L"Mouse controls");AppendMenuW(m,MF_STRING,ID_QUIT,L"Quit Pawbyte");
        POINT pt{};GetCursorPos(&pt);SetForegroundWindow(hwnd);
        UINT id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr);PostMessageW(hwnd,WM_NULL,0,0);DestroyMenu(m);
        if(id)command(id);else {refreshGeometry();refresh();}
    }
    void command(UINT id){
        bool rebuildNeeded=false,save=false;
        switch(id){
        case ID_PAUSE:paused=!paused;break;
        case ID_HIDE:hidden=!hidden;if(!hidden)refreshGeometry();break;
        case ID_RESPAWN:rebuildNeeded=true;break;
        case ID_FULLSCREEN:cfg.avoid=!cfg.avoid;save=true;break;
        case ID_LOGIN:if(!setLogin(!loginEnabled()))MessageBoxW(hwnd,L"Could not change login startup.",L"Pawbyte",MB_OK|MB_ICONWARNING);break;
        case ID_HELP:MessageBoxW(hwnd,L"Left click: pat\nDouble click: play\nRight click: feed\nMiddle click: nap or wake\nHold left and drag: move",L"Pawbyte controls",MB_OK);break;
        case ID_PAT:all(paw::Action::Pat);return;
        case ID_FEED:all(paw::Action::Feed);return;
        case ID_PLAY:all(paw::Action::Play);return;
        case ID_NAP:all(paw::Action::Nap);return;
        case ID_WAKE:all(paw::Action::Wake);return;
        case ID_QUIT:PostQuitMessage(0);return;
        default:
            if(id>=ID_KIND&&id<ID_KIND+4){cfg.kind=int(id-ID_KIND)-1;save=rebuildNeeded=true;}
            else if(id>=ID_COUNT&&id<ID_COUNT+6){cfg.count=counts[id-ID_COUNT];save=rebuildNeeded=true;}
            else if(id>=ID_SIZE&&id<ID_SIZE+4){cfg.size=sizes[id-ID_SIZE];save=rebuildNeeded=true;}
            else if(id>=ID_SPEED&&id<ID_SPEED+3){cfg.speed=speeds[id-ID_SPEED];save=true;}
            else if(id>=ID_FPS&&id<ID_FPS+3){cfg.fps=rates[id-ID_FPS];save=true;}
        }
        if(save)cfg.save();if(rebuildNeeded)rebuild();else refresh();
    }
    LRESULT message(UINT m,WPARAM w,LPARAM l){
        if(taskbarCreated&&m==taskbarCreated){addTray();return 0;}
        switch(m){
        case TRAY:if(l==WM_RBUTTONUP||l==WM_LBUTTONUP)menu();else if(l==WM_MBUTTONUP)command(ID_HIDE);return 0;
        case CONTROLS:menu();return 0;
        case QUIT:PostQuitMessage(0);return 0;
        case GEOMETRY:eventQueued=false;if(!hidden&&!geometryPending){ geometryPending=SetTimer(hwnd,DEBOUNCE,120,nullptr)!=0;}return 0;
        case WM_TIMER:if(w==ANIM)refresh();else if(w==DEBOUNCE){KillTimer(hwnd,DEBOUNCE);geometryPending=false;if(!hidden){refreshGeometry();refresh();}}return 0;
        case WM_DISPLAYCHANGE:rebuild();return 0;
        case WM_SETTINGCHANGE:if(w==SPI_SETWORKAREA)rebuild();return 0;
        case WM_CLOSE:PostQuitMessage(0);return 0;
        default:return DefWindowProcW(hwnd,m,w,l);
        }
    }
private:std::vector<std::vector<paw::Ledge>> ledgeCache;
};
Pet::Pet(App* a,Monitor m,int k,int s):owner(a),mon(m),kind(k),size(s){
    direction=rnd()<.5?-1:1;body.x=m.work.left+rnd()*std::max(0L,m.work.right-m.work.left-size);body.y=m.work.top+rnd()*(m.work.bottom-m.work.top)/3;
    body.vx=direction*42;
    hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,PET,L"Pawbyte pet",WS_POPUP,
        int(body.x),int(body.y),size,size,nullptr,nullptr,a->instance,this);
    if(!hwnd)return;
    dc=CreateCompatibleDC(nullptr);
    BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=size;bmi.bmiHeader.biHeight=-size;
    bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
    void* mem=nullptr;bitmap=CreateDIBSection(dc,&bmi,DIB_RGB_COLORS,&mem,nullptr,0);bits=static_cast<uint32_t*>(mem);
    if(!dc||!bitmap||!bits){DestroyWindow(hwnd);hwnd=nullptr;return;}
    oldBitmap=reinterpret_cast<HBITMAP>(SelectObject(dc,bitmap));draw(0);
}
Pet::~Pet(){if(hwnd){if(GetCapture()==hwnd)ReleaseCapture();DestroyWindow(hwnd);}if(dc&&oldBitmap)SelectObject(dc,oldBitmap);if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);}
void Pet::draw(int next){
    if(!hwnd||!bits)return;
    bool left=direction<0;
    if(next==pose&&left==lastLeft&&interaction.reaction==lastReaction)return;
    pose=next;lastLeft=left;lastReaction=interaction.reaction;
    auto src=winart::draw(kind,pose,left,lastReaction);
    for(int y=0;y<size;++y)for(int x=0;x<size;++x)bits[y*size+x]=src[(y*16/size)*16+(x*16/size)];
    POINT dest{LONG(std::lround(body.x)),LONG(std::lround(body.y))},zero{};SIZE dims{size,size};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    HDC screen=GetDC(nullptr);UpdateLayeredWindow(hwnd,screen,&dest,&dims,dc,&zero,0,&blend,ULW_ALPHA);ReleaseDC(nullptr,screen);
    lastX=dest.x;lastY=dest.y;
}
void Pet::move(){
    int x=int(std::lround(body.x)),y=int(std::lround(body.y));if(x==lastX&&y==lastY)return;
    SetWindowPos(hwnd,nullptr,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);lastX=x;lastY=y;
}
void Pet::interact(paw::Action a){
    interaction.act(a);if(a==paw::Action::Pat||a==paw::Action::Play){rest=0;if(body.grounded||a==paw::Action::Play){body.vy=a==paw::Action::Play?std::min(body.vy,-410.0):-210;body.grounded=false;}}
    if(interaction.stationary())body.vx=0;draw(interaction.stationary()?3:0);owner->updateTimer();
}
void Pet::finishPress(){
    if(!pressed)return;pressed=false;if(GetCapture()==hwnd)ReleaseCapture();
    if(dragging){dragging=false;body.grounded=false;if(GetTickCount64()-lastDrag>100)body.vy=0;owner->updateTimer();}
    else{auto now=GetTickCount64();bool dbl=lastClick&&now-lastClick<=GetDoubleClickTime();lastClick=dbl?0:now;interact(dbl?paw::Action::Play:paw::Action::Pat);}
}
void Pet::mouse(UINT m){
    if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){pressed=true;dragging=false;GetCursorPos(&start);previous=start;lastDrag=GetTickCount64();SetCapture(hwnd);owner->updateTimer();}
    else if(m==WM_LBUTTONUP)finishPress();
    else if(m==WM_RBUTTONUP)interact(paw::Action::Feed);
    else if(m==WM_MBUTTONUP)interact(interaction.asleep?paw::Action::Wake:paw::Action::Nap);
}
void Pet::tick(double dt,const std::vector<paw::Ledge>& ledges,int speed,bool paused,bool hide){
    if(hide){if(visible)ShowWindow(hwnd,SW_HIDE);visible=false;pressed=dragging=false;if(GetCapture()==hwnd)ReleaseCapture();return;}
    if(!visible){ShowWindow(hwnd,SW_SHOWNOACTIVATE);visible=true;}
    if(pressed){
        if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000)){finishPress();return;}
        POINT now{};GetCursorPos(&now);if(!dragging&&std::abs(now.x-start.x)+std::abs(now.y-start.y)<4)return;
        if(!dragging){dragging=true;interaction.act(paw::Action::Wake);body.vx=body.vy=0;lastDrag=GetTickCount64();}
        double dx=now.x-previous.x,dy=now.y-previous.y;auto r=mon.work;
        body.x=std::clamp(body.x+dx,double(r.left),double(std::max(r.left,r.right-size)));
        body.y=std::clamp(body.y+dy,double(r.top),double(std::max(r.top,r.bottom-size)));
        auto t=GetTickCount64();body.vy=std::clamp(dy/std::max(.016,(t-lastDrag)/1000.),-440.,440.);
        previous=now;lastDrag=t;if(dx)direction=dx<0?-1:1;draw(0);move();return;
    }
    if(paused)return;
    interaction.advance(dt);bool still=interaction.stationary();rest=std::max(0.,rest-dt);
    if(!still&&body.grounded&&rest<=0&&rnd()<dt*.16)rest=.5+rnd()*2.1;
    if(!still&&body.grounded&&rest<=0&&rnd()<dt*.23)body.vy=-280-rnd()*170;
    if(!still&&body.grounded&&rnd()<dt*.12)direction=-direction;
    body.vx=still||rest>0?0:direction*speed;auto r=mon.work;
    paw::step(body,{double(r.left),double(r.top),double(r.right),double(r.bottom)},size,ledges,dt);
    if(std::abs(body.vx)>1)direction=body.vx<0?-1:1;time=std::fmod(time+dt,1000.);
    draw(!body.grounded?0:still||rest>0?3:1+int(time*7)%2);move();
}
LRESULT CALLBACK Pet::proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_NCCREATE){auto c=reinterpret_cast<CREATESTRUCTW*>(l);auto p=static_cast<Pet*>(c->lpCreateParams);p->hwnd=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(p));}
    auto p=reinterpret_cast<Pet*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(!p)return DefWindowProcW(h,m,w,l);
    switch(m){
    case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:p->mouse(m);return 0;
    case WM_ERASEBKGND:return 1;
    default:return DefWindowProcW(h,m,w,l);
    }
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);bool quit=false,settings=false;
    for(int i=1;i<argc;++i){std::wstring a=argv[i];if(a==L"--quit")quit=true;else if(a==L"--settings")settings=true;}
    if(argv)LocalFree(argv);
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\Pawbyte-Desktop-030");
    if(!mutex)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){HWND existing=FindWindowW(CTRL,nullptr);if(existing)PostMessageW(existing,quit?QUIT:CONTROLS,0,0);CloseHandle(mutex);return 0;}
    if(quit){CloseHandle(mutex);return 0;}
    int result=0;
    {App controller(instance);app=&controller;if(!controller.init()){MessageBoxW(nullptr,L"Could not start Pawbyte.",L"Pawbyte",MB_OK|MB_ICONERROR);result=1;}
     else{if(settings)PostMessageW(controller.hwnd,CONTROLS,0,0);MSG msg{};BOOL status;while((status=GetMessageW(&msg,nullptr,0,0))>0){TranslateMessage(&msg);DispatchMessageW(&msg);}if(status<0)result=1;}
     app=nullptr;}
    CloseHandle(mutex);return result;
}
