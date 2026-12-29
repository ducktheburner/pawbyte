#include "physics.hpp"
#include "sprites.hpp"
#include "interaction.hpp"
#include "compositor.hpp"
#include <LayerShellQt/Window>
#include <QApplication>
#include <QRasterWindow>
#include <QPainter>
#include <QMouseEvent>
#include <QScreen>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QActionGroup>
#include <QSettings>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDialog>
#include <QVBoxLayout>
#include <QToolButton>
#include <QLabel>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QFile>
#include <QFileInfo>
#include <QPaintEvent>
#include <QPixmap>
#include <QDebug>
#include <initializer_list>
#include <QDir>
#include <QSurfaceFormat>
#include <QMessageBox>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QSizePolicy>
#include <QIcon>
#include <memory>
#include <vector>
#include <functional>
#include <QHash>
#include <QSet>

static double rnd() { return QRandomGenerator::global()->generateDouble(); }

class Bridge : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface","io.github.pawbyte.Bridge")
public:
    QList<QRectF> rectangles;
    QRectF fullscreen;
    bool received=false;
signals:
    void changed();
    void showControls();
    void quitRequested();
public:
    void apply(const paw::Snapshot &snapshot) {
        if(received&&snapshot.windows==rectangles&&snapshot.fullscreen==fullscreen)return;
        rectangles=snapshot.windows;fullscreen=snapshot.fullscreen;received=true;emit changed();
    }
public slots:
    void ShowControls(){emit showControls();}
    void Quit(){emit quitRequested();}
    void Update(const QString &message) {
        if(message.size()>1000000) return;
        const auto doc=QJsonDocument::fromJson(message.toUtf8());
        if(!doc.isObject()) return;
        const auto obj=doc.object();
        if(!obj.value("rectangles").isArray()) return;
        auto rect=[](const QJsonArray &a)->QRectF {
            if(a.size()!=4) return {};
            for(auto n:a) if(!n.isDouble()||!std::isfinite(n.toDouble())||std::abs(n.toDouble())>100000) return {};
            return {a[0].toDouble(),a[1].toDouble(),a[2].toDouble(),a[3].toDouble()};
        };
        QList<QRectF> next;
        for(auto v:obj.value("rectangles").toArray()) {
            auto r=rect(v.toArray()); if(r.isValid()) next.append(r);
            if(next.size()>=256) break;
        }
        auto nextFull=rect(obj.value("fullscreen").toArray());
        if(received && next==rectangles && nextFull==fullscreen) return;
        rectangles=next;
        fullscreen=nextFull;
        received=true;
        emit changed();
    }
};

class Pet : public QRasterWindow {
public:
    Pet(QScreen *s,int kind,int pixels,bool wayland,std::function<void()> changed):pixels(pixels),notify(std::move(changed)) {
        setScreen(s);
        setFlags(Qt::FramelessWindowHint|Qt::Tool|Qt::WindowStaysOnTopHint|
                 Qt::WindowDoesNotAcceptFocus|(wayland?Qt::WindowFlags():Qt::WindowFlags(Qt::X11BypassWindowManagerHint)));
        QSurfaceFormat fmt; fmt.setAlphaBufferSize(8); setFormat(fmt);
        resize(pixels,pixels); setMinimumSize(QSize(pixels,pixels)); setMaximumSize(QSize(pixels,pixels));
        if(wayland) {
            layer=LayerShellQt::Window::get(this);
            using W=LayerShellQt::Window;
            layer->setScope(QStringLiteral("pawbyte"));
            layer->setLayer(W::LayerTop);
            layer->setAnchors(W::Anchors{W::AnchorTop, W::AnchorLeft});
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(W::KeyboardInteractivityNone);
            layer->setDesiredSize(QSize(pixels,pixels));
        }
        const auto r=s->availableGeometry();
        body.x=r.x()+rnd()*std::max(0,r.width()-pixels);
        body.y=r.y()+rnd()*std::max(0,r.height()/3);
        direction=rnd()<.5?-1:1; body.vx=direction*42;
        for(int p=0;p<4;p++) for(int l=0;l<2;l++)
            frames[p][l]=sprite(kind,p,l).scaled(pixels,pixels,Qt::IgnoreAspectRatio,Qt::FastTransformation);
        position();
    }
    void interact(paw::Action action) {
        interaction.act(action);
        // A pat gives a little bounce; play produces a larger jump.
        if(action==paw::Action::Pat || action==paw::Action::Play) {
            rest=0;
            if(body.grounded || action==paw::Action::Play) { body.vy=action==paw::Action::Play?std::min(body.vy,-410.0):-210; body.grounded=false; }
        }
        if(action==paw::Action::Nap || action==paw::Action::Feed) body.vx=0;
        setVisual(interaction.stationary()?3:0);
        if(notify) notify();
    }
    bool needsTick() const {
        return isVisible() && (!interaction.asleep || !body.grounded || dragging);
    }
    void tick(double dt,const std::vector<paw::Ledge> &ledges,const QRectF &fullscreen,double speed,bool paused,bool hidden,bool avoidFull) {
        if(!screen()) return;
        const auto r=screen()->availableGeometry();
        if(layer && overlayMode==avoidFull) { overlayMode=!avoidFull; layer->setLayer(overlayMode?LayerShellQt::Window::LayerOverlay:LayerShellQt::Window::LayerTop); }
        const bool shouldHide=hidden||(avoidFull && fullscreen.isValid() &&
            fullscreen.intersects(QRectF(screen()->geometry())));
        if(shouldHide) {
            if(isVisible()) hide();
            dragging=false; pressed=false;
            return;
        }
        if(!isVisible()) { last=QPoint(-999999,-999999); position(); show(); }
        if(paused || pressed) return;
        interaction.advance(dt);
        const bool still=interaction.stationary();
        rest=std::max(0.,rest-dt);
        if(!still && body.grounded && rest<=0 && rnd()<dt*.16) rest=.5+rnd()*2.1;
        if(!still && body.grounded && rest<=0 && rnd()<dt*.23) body.vy=-280-rnd()*170;
        if(!still && body.grounded && rnd()<dt*.12) direction=-direction;
        body.vx=still||rest>0?0:direction*speed;
        paw::step(body,{double(r.x()),double(r.y()),double(r.x()+r.width()),double(r.y()+r.height())},pixels,ledges,dt);
        if(std::abs(body.vx)>1) direction=body.vx<0?-1:1;
        time=std::fmod(time+dt,1000.0);
        int next=!body.grounded?0:still||rest>0?3:1+int(time*7)%2;
        setVisual(next);
        position();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(QRect(0,0,width(),height()),Qt::transparent);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        p.setRenderHint(QPainter::SmoothPixmapTransform,false);
        p.drawImage(QPoint(0,0),frames[pose][facingLeft?1:0]);
        if(shownReaction!=paw::Reaction::None) {
            // Pixel reactions, using only the small pet surface.
            p.save(); p.scale(width()/16.0,height()/16.0);
            auto pixel=[&](int x,int y,QColor c){p.fillRect(QRect(x,y,1,1),c);};
            const int ox=facingLeft?0:10;
            const QColor edge("#252636");
            const char* symbol[5]={".....",".....",".....",".....","....."};
            QColor color;
            switch(shownReaction) {
            case paw::Reaction::Heart:
                symbol[0]=".#.#.";symbol[1]="#####";symbol[2]="#####";symbol[3]=".###.";symbol[4]="..#..";color=QColor("#ff7298");break;
            case paw::Reaction::Snack:
                symbol[0]="..#..";symbol[1]=".###.";symbol[2]="#####";symbol[3]="#####";symbol[4]=".###.";color=QColor("#f4b65b");break;
            case paw::Reaction::Star:
                symbol[0]="..#..";symbol[1]="..#..";symbol[2]="#####";symbol[3]=".###.";symbol[4]=".#.#.";color=QColor("#ffe37b");break;
            case paw::Reaction::Sleep:
                symbol[0]=".####";symbol[1]="...#.";symbol[2]="..#..";symbol[3]=".#...";symbol[4]="####.";color=QColor("#91caf4");break;
            default:break;
            }
            for(int y=0;y<5;y++)for(int x=0;x<5;x++)if(symbol[y][x]=='#')pixel(ox+x+1,y+1,edge);
            for(int y=0;y<5;y++)for(int x=0;x<5;x++)if(symbol[y][x]=='#')pixel(ox+x,y,color);
            p.restore();
        }
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton) {
            pressed=true; dragging=false; grab=e->position();
            dragClock.restart(); e->accept();
        } else if(e->button()==Qt::RightButton) {
            interact(paw::Action::Feed); e->accept();
        } else if(e->button()==Qt::MiddleButton) {
            interact(interaction.asleep?paw::Action::Wake:paw::Action::Nap); e->accept();
        }
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton) {
            pressed=false; dragging=false; interact(paw::Action::Play); e->accept();
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(!pressed || !screen()) return;
        const auto delta=e->position()-grab;
        if(!dragging && delta.manhattanLength()<4) return;
        if(!dragging) { dragging=true; interaction.act(paw::Action::Wake); body.vx=body.vy=0; setVisual(0); }
        const auto r=screen()->availableGeometry();
        body.x=std::clamp(body.x+delta.x(),double(r.x()),double(std::max(r.x(),r.x()+r.width()-pixels)));
        body.y=std::clamp(body.y+delta.y(),double(r.y()),double(std::max(r.y(),r.y()+r.height()-pixels)));
        body.vy=std::clamp(delta.y()/std::max(.016,dragClock.restart()/1000.),-440.,440.);
        if(std::abs(delta.x())>1) direction=delta.x()<0?-1:1;
        position(); e->accept();
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton && pressed) {
            pressed=false;
            if(dragging) {
                dragging=false; body.grounded=false;
                if(dragClock.elapsed()>100) body.vy=0;
                if(notify) notify();
            } else interact(paw::Action::Pat);
            e->accept();
        }
    }
private:
    void setVisual(int next) {
        auto reaction=interaction.reaction;
        if(next!=pose || (direction<0)!=facingLeft || reaction!=shownReaction) {
            pose=next; facingLeft=direction<0; shownReaction=reaction; update();
        }
    }
    void position() {
        if(!screen()) return;
        QPoint global(qRound(body.x),qRound(body.y));
        if(global==last) return;
        last=global;
        if(layer) {
            QPoint local=global-screen()->geometry().topLeft();
            layer->setMargins(QMargins(std::max(0,local.x()),std::max(0,local.y()),0,0));
        } else setPosition(global);
    }
    int pixels;
    std::function<void()> notify;
    paw::Interaction interaction;
    paw::Reaction shownReaction=paw::Reaction::None;
    LayerShellQt::Window *layer=nullptr;
    paw::Body body;
    QImage frames[4][2];
    int direction=1,pose=0;
    bool facingLeft=false,dragging=false,pressed=false,overlayMode=false;
    QPointF grab; QPoint last{-999999,-999999};
    double rest=0,time=0;
    QElapsedTimer dragClock;
};

class Controller : public QObject {
public:
    Controller(QApplication &app,bool wayland,paw::Desktop desktop,bool settingsRequested):app(app),wayland(wayland),desktop(desktop),settings("Pawbyte","Pawbyte") {
        count=std::clamp(settings.value("count",2).toInt(),1,8);
        size=std::clamp(settings.value("size",48).toInt(),32,96);
        speed=std::clamp(settings.value("speed",42).toInt(),20,90);
        kind=std::clamp(settings.value("kind",-1).toInt(),-1,2);
        fps=settings.value("fps",20).toInt(); if(fps!=15 && fps!=30) fps=20;
        avoidFull=settings.value("avoidFullscreen",true).toBool();
        tray.setIcon(QIcon(QPixmap::fromImage(sprite(0,0,false).scaled(64,64,Qt::IgnoreAspectRatio,Qt::FastTransformation))));
        tray.setToolTip("Pawbyte • click a pet to pat, right-click to feed");
        tray.setContextMenu(&menu);
        auto *title=menu.addAction("Pawbyte"); title->setEnabled(false);
        menu.addSeparator();
        auto *pause=menu.addAction("Pause movement"); pause->setCheckable(true);
        connect(pause,&QAction::toggled,this,[this](bool on){paused=on; if(feed)feed->idle(hidden||paused); refresh(); updateTimer();});
        auto *hide=menu.addAction("Hide pets"); hide->setCheckable(true);
        connect(hide,&QAction::toggled,this,[this](bool on){hidden=on; if(feed)feed->idle(hidden||paused); refresh(); updateTimer();});
        auto *respawn=menu.addAction("Respawn pets");
        connect(respawn,&QAction::triggered,this,[this]{rebuild();});
        auto *interactions=menu.addMenu("Interact with pets");
        auto addInteraction=[this,interactions](const QString &label,paw::Action action){
            auto *a=interactions->addAction(label);
            connect(a,&QAction::triggered,this,[this,action]{
                for(auto &pet:pets) pet->interact(action);
                refresh(); updateTimer();
            });
        };
        addInteraction("Pat all",paw::Action::Pat);
        addInteraction("Feed all",paw::Action::Feed);
        addInteraction("Play with all",paw::Action::Play);
        addInteraction("Nap time",paw::Action::Nap);
        addInteraction("Wake all",paw::Action::Wake);
        interactions->addSeparator();
        auto *mouseHelp=interactions->addAction("Mouse controls");
        connect(mouseHelp,&QAction::triggered,this,[this]{
            const QString message="Click: pat • Double-click: play • Right-click: feed • Middle-click: sleep/wake • Drag: move";
            if(QSystemTrayIcon::isSystemTrayAvailable())tray.showMessage("Pawbyte controls",message);
            else QMessageBox::information(&this->controls,"Pawbyte controls",message);
        });
        makeOptions(menu.addMenu("Character"),{{"Mixed",-1},{"Ember fox",0},{"Moss frog",1},{"Cloud cat",2}},kind,[this](int v){kind=v; save(); rebuild();});
        makeOptions(menu.addMenu("Pet count"),{{"1",1},{"2",2},{"3",3},{"4",4},{"6",6},{"8",8}},count,[this](int v){count=v; save(); rebuild();});
        makeOptions(menu.addMenu("Size"),{{"Small · 32 px",32},{"Medium · 48 px",48},{"Large · 64 px",64},{"XL · 96 px",96}},size,[this](int v){size=v; save(); rebuild();});
        makeOptions(menu.addMenu("Movement"),{{"Slow",24},{"Normal",42},{"Fast",76}},speed,[this](int v){speed=v; save();});
        makeOptions(menu.addMenu("Animation rate"),{{"Eco · 15 FPS",15},{"Balanced · 20 FPS",20},{"Smooth · 30 FPS",30}},fps,[this](int v){fps=v; save(); updateTimer();});
        auto *full=menu.addAction("Hide during fullscreen (bridge)"); full->setCheckable(true); full->setChecked(avoidFull);
        connect(full,&QAction::toggled,this,[this](bool on){avoidFull=on; save();refresh();updateTimer();});
        auto *autoStart=menu.addAction("Launch at login"); autoStart->setCheckable(true); autoStart->setChecked(QFile::exists(autoStartPath()));
        connect(autoStart,&QAction::toggled,this,[this,autoStart](bool on){
            if(!setAutoStart(on)) { autoStart->blockSignals(true); autoStart->setChecked(!on); autoStart->blockSignals(false); tray.showMessage("Pawbyte","Could not update autostart."); }
        });
        menu.addSeparator();
        auto *status=menu.addAction("Window integration status");
        connect(status,&QAction::triggered,this,[this]{QString message;
            if(feed)message=feed->connected?"Compositor IPC connected.":"No compositor geometry yet; pets use the screen floor.";
            else message=bridge.received?"KWin bridge connected.":"Enable Pawbyte Window Bridge in KWin Scripts, then switch to another window.";
            if(QSystemTrayIcon::isSystemTrayAvailable())tray.showMessage("Pawbyte",message);
            else QMessageBox::information(&this->controls,"Pawbyte",message);});
        auto *quit=menu.addAction("Quit Pawbyte");
        connect(quit,&QAction::triggered,&app,&QApplication::quit);
        connect(&tray,&QSystemTrayIcon::activated,this,[hide](QSystemTrayIcon::ActivationReason why){if(why==QSystemTrayIcon::MiddleClick) hide->toggle();});
        timer.setTimerType(Qt::CoarseTimer);
        connect(&timer,&QTimer::timeout,this,[this]{refresh();updateTimer();});
        connect(&bridge,&Bridge::changed,this,[this]{
            geometryDirty=true;
            // No recurring timer while paused, hidden or all pets sleeping.
            if(!timer.isActive() && !hidden) { refresh(); updateTimer(); }
        });
        connect(&app,&QGuiApplication::screenAdded,this,[this](QScreen*){QTimer::singleShot(0,this,[this]{rebuild();});});
        connect(&app,&QGuiApplication::screenRemoved,this,[this](QScreen*){QTimer::singleShot(0,this,[this]{rebuild();});});
        auto bus=QDBusConnection::sessionBus();
        bus.registerObject("/Pawbyte",&bridge,QDBusConnection::ExportAllSlots);
        connect(&bridge,&Bridge::showControls,this,[this]{openControls();});
        connect(&bridge,&Bridge::quitRequested,&app,&QApplication::quit);
        if(desktop==paw::Desktop::Hyprland||desktop==paw::Desktop::Niri)
            feed=std::make_unique<paw::CompositorFeed>(desktop,[this](paw::Snapshot snapshot){bridge.apply(snapshot);},this);
        buildControls();
        if(QSystemTrayIcon::isSystemTrayAvailable())tray.show();
        rebuild(); updateTimer();
        if(settingsRequested||!QSystemTrayIcon::isSystemTrayAvailable())openControls();
    }
    ~Controller() override { feed.reset(); }
private:
    void openControls(){controls.show();controls.raise();controls.activateWindow();}
    void buildControls(){
        controls.setWindowTitle("Pawbyte");controls.resize(270,420);
        auto *layout=new QVBoxLayout(&controls);
        auto *heading=new QLabel("Pawbyte desktop pets",&controls);layout->addWidget(heading);
        for(auto *action:menu.actions()){
            if(action->isSeparator()||!action->isEnabled())continue;
            auto *button=new QToolButton(&controls);
            button->setToolButtonStyle(Qt::ToolButtonTextOnly);
            button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
            if(action->menu()){button->setText(action->text());button->setMenu(action->menu());button->setPopupMode(QToolButton::InstantPopup);}
            else button->setDefaultAction(action);
            layout->addWidget(button);
        }
        layout->addStretch();
        auto *note=new QLabel("Close this window to keep pets running. Reopen with pawbyte --settings.",&controls);
        note->setWordWrap(true);layout->addWidget(note);
    }
    using Options=std::initializer_list<std::pair<const char*,int>>;
    template<class Fn> void makeOptions(QMenu *m,Options opts,int current,Fn fn) {
        auto *group=new QActionGroup(m); group->setExclusive(true);
        for(auto [label,v]:opts) {
            auto *a=m->addAction(QString::fromUtf8(label)); a->setCheckable(true); a->setChecked(v==current); group->addAction(a);
            connect(a,&QAction::triggered,this,[fn,v]{fn(v);});
        }
    }
    void refresh() {
        const double dt=clock.isValid()?std::clamp(clock.restart()/1000.0,0.,.06):.04;
        if(!clock.isValid()) clock.start();
        if(geometryDirty) {
            ledgeCache.clear();
            for(auto *screen:app.screens()) {
                auto &ledges=ledgeCache[screen];
                const QRectF bounds=screen->availableGeometry();
                for(const auto &w:bridge.rectangles)
                    if(w.intersects(bounds)) ledges.push_back({w.left(),w.right(),w.top()});
            }
            geometryDirty=false;
        }
        static const std::vector<paw::Ledge> empty;
        for(auto &p:pets) {
            const auto it=ledgeCache.constFind(p->screen());
            p->tick(dt,it==ledgeCache.cend()?empty:it.value(),bridge.fullscreen,speed,paused,hidden,avoidFull);
        }
    }
    void watchScreens() {
        for(auto *screen:app.screens()) {
            if(watchedScreens.contains(screen)) continue;
            watchedScreens.insert(screen);
            connect(screen,&QScreen::availableGeometryChanged,this,[this]{geometryDirty=true;refresh();updateTimer();});
            connect(screen,&QScreen::geometryChanged,this,[this]{geometryDirty=true;refresh();updateTimer();});
            connect(screen,&QObject::destroyed,this,[this,screen]{watchedScreens.remove(screen);});
        }
    }
    void rebuild() {
        pets.clear();
        geometryDirty=true;
        const auto screens=app.screens();
        watchScreens();
        if(!screens.isEmpty()) for(int i=0;i<count;++i) {
            auto p=std::make_unique<Pet>(screens[i%screens.size()],kind<0?i%3:kind,size,wayland,[this]{updateTimer();});
            pets.push_back(std::move(p));
        }
        refresh(); updateTimer();
    }
    void updateTimer() {
        bool active=!hidden&&!paused&&std::any_of(pets.begin(),pets.end(),[](const auto &p){return p->needsTick();});
        // Fully stop the shared timer when nothing needs simulation.
        if(!active) { timer.stop(); clock.invalidate(); return; }
        const int interval=1000/fps;
        if(!timer.isActive() || timer.interval()!=interval) {
            timer.start(interval); clock.restart();
        }
    }
    void save() {
        settings.setValue("count",count);settings.setValue("size",size);
        settings.setValue("speed",speed);settings.setValue("kind",kind);
        settings.setValue("fps",fps);settings.setValue("avoidFullscreen",avoidFull);
        settings.sync();
    }
    QString autoStartPath() const { return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)+"/autostart/pawbyte.desktop"; }
    bool setAutoStart(bool on) {
        const QString path=autoStartPath();
        if(!on) return !QFile::exists(path)||QFile::remove(path);
        if(!QDir().mkpath(QFileInfo(path).absolutePath())) return false;
        QFile f(path);
        if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate)) return false;
        return f.write("[Desktop Entry]\nType=Application\nName=Pawbyte\nExec=pawbyte\nIcon=pawbyte\nTerminal=false\n")>0;
    }
    QApplication &app; bool wayland; paw::Desktop desktop;
    QSettings settings; Bridge bridge; QSystemTrayIcon tray; QMenu menu; QDialog controls; QTimer timer; QElapsedTimer clock;
    std::unique_ptr<paw::CompositorFeed> feed;
    std::vector<std::unique_ptr<Pet>> pets;
    QHash<QScreen*,std::vector<paw::Ledge>> ledgeCache;
    QSet<QScreen*> watchedScreens;
    bool geometryDirty=true;
    int count,size,speed,kind,fps;
    bool paused=false,hidden=false,avoidFull=true;
};

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setApplicationName("Pawbyte"); app.setApplicationVersion("0.3.0"); app.setQuitOnLastWindowClosed(false);
    QCommandLineParser parser; parser.setApplicationDescription("Lightweight KDE desktop pets");
    parser.addHelpOption();parser.addVersionOption();
    QCommandLineOption showOption("settings","Open Pawbyte controls.");
    QCommandLineOption quitOption("quit","Stop the running Pawbyte instance.");
    parser.addOption(showOption);parser.addOption(quitOption);parser.process(app);
    const bool wayland=QGuiApplication::platformName().startsWith("wayland");
    const auto desktop=paw::desktop();
    if(wayland && desktop==paw::Desktop::Other) {
        QMessageBox::warning(nullptr,"Pawbyte","Unsupported Wayland session. Use the GNOME extension on GNOME."); return 1;
    }
    auto bus=QDBusConnection::sessionBus();
    if(parser.isSet(quitOption)) {
        QDBusInterface existing("io.github.pawbyte","/Pawbyte","io.github.pawbyte.Bridge",bus);
        if(existing.isValid()) existing.call(QDBus::NoBlock,"Quit");
        return 0;
    }
    if(!bus.registerService("io.github.pawbyte")){
        QDBusInterface existing("io.github.pawbyte","/Pawbyte","io.github.pawbyte.Bridge",bus);
        if(existing.isValid()){existing.call(QDBus::NoBlock,"ShowControls");return 0;}
        qWarning("Pawbyte session D-Bus unavailable.");return 1;
    }
    Controller controller(app,wayland,desktop,parser.isSet(showOption));
    return app.exec();
}
#include "main.moc"
