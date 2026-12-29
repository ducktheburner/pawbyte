#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QHash>
#include <QRectF>
#include <QList>
#include <QString>
#include <QProcess>
#include <QLocalSocket>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QDir>
#include <functional>
#include <cmath>
#include <utility>
namespace paw {
enum class Desktop { KDE, Hyprland, Niri, Other };
inline Desktop desktop() {
    if(!qEnvironmentVariableIsEmpty("NIRI_SOCKET")) return Desktop::Niri;
    if(!qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE")) return Desktop::Hyprland;
    const auto d=qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower();
    if(d.contains("niri")) return Desktop::Niri;
    if(d.contains("hyprland")) return Desktop::Hyprland;
    if(d.contains("kde")||d.contains("plasma")) return Desktop::KDE;
    return Desktop::Other;
}
struct Snapshot { QList<QRectF> windows; QRectF fullscreen; };
inline QRectF rectangle(QJsonArray p,QJsonArray s) {
    if(p.size()!=2||s.size()!=2) return {};
    for(auto v:p) if(!v.isDouble()) return {};
    for(auto v:s) if(!v.isDouble()) return {};
    QRectF r(p[0].toDouble(),p[1].toDouble(),s[0].toDouble(),s[1].toDouble());
    if(!r.isValid()||std::abs(r.x())>100000||std::abs(r.y())>100000||r.width()>100000||r.height()>100000)return {};
    return r;
}
inline Snapshot hyprSnapshot(const QJsonArray &monitors,const QJsonArray &clients,const QHash<QString,QRectF> &screens) {
    Snapshot out;
    QHash<int,QJsonObject> mons;
    for(auto v:monitors) { auto m=v.toObject(); mons.insert(m["id"].toInt(-1),m); }
    for(auto v:clients) {
        auto c=v.toObject();
        if(!c["mapped"].toBool(true)||c["hidden"].toBool()) continue;
        auto m=mons.value(c["monitor"].toInt(-1)); if(m.isEmpty())continue;
        int ws=c["workspace"].toObject()["id"].toInt(-999);
        int active=m["activeWorkspace"].toObject()["id"].toInt(-998);
        int special=m["specialWorkspace"].toObject()["id"].toInt();
        if(ws!=active && !(special!=0&&ws==special) && !c["pinned"].toBool())continue;
        auto r=rectangle(c["at"].toArray(),c["size"].toArray()); if(!r.isValid())continue;
        out.windows.append(r);
        const auto f=c["fullscreen"];
        if((f.isBool()?f.toBool():(f.toInt()&2)!=0) && (c["focusHistoryID"].toInt(-1)==0 || m["focused"].toBool())) {
            auto screen=screens.value(m["name"].toString());
            out.fullscreen=screen.isValid()?screen:r;
        }
    }
    return out;
}
inline Snapshot niriSnapshot(const QJsonArray &workspaces,const QJsonArray &windows,const QHash<QString,QRectF> &screens) {
    Snapshot out;
    QHash<qint64,QString> outputs;
    for(auto v:workspaces) {
        const auto w=v.toObject();
        if(w["is_active"].toBool() && w["id"].isDouble()) outputs.insert(w["id"].toInteger(),w["output"].toString());
    }
    for(auto v:windows) {
        const auto w=v.toObject();
        if(!w["workspace_id"].isDouble())continue;
        const auto screen=screens.value(outputs.value(w["workspace_id"].toInteger()));
        if(!screen.isValid())continue;
        const auto layout=w["layout"].toObject();
        auto r=rectangle(layout["tile_pos_in_workspace_view"].toArray(),layout["tile_size"].toArray());
        // Niri's stable IPC can omit a tiled window's viewport position.
        // Never invent a ledge for a window whose position is unknown.
        if(r.isValid()) {
            r.translate(screen.topLeft());
            r=r.intersected(screen);
            if(r.isValid())out.windows.append(r);
        }
        if(w["is_fullscreen"].toBool()&&w["is_focused"].toBool())out.fullscreen=screen;
    }
    return out;
}

// One event connection and a debounced pair of asynchronous, read-only IPC queries.
// No shell command interpolation, no network, and no queries in the animation loop.
class CompositorFeed : public QObject {
public:
    CompositorFeed(Desktop mode,std::function<void(Snapshot)> callback,QObject *parent=nullptr)
        :QObject(parent),mode(mode),callback(std::move(callback)) {
        debounce.setSingleShot(true); debounce.setInterval(180);
        poll.setInterval(3000); poll.setTimerType(Qt::VeryCoarseTimer);
        timeout.setSingleShot(true); timeout.setInterval(1800);
        connect(&debounce,&QTimer::timeout,this,[this]{query();});
        connect(&poll,&QTimer::timeout,this,[this]{if(mode==Desktop::Hyprland&&events.state()==QLocalSocket::UnconnectedState)connectEvents();if(mode==Desktop::Niri&&stream.state()==QProcess::NotRunning)connectEvents();schedule();});
        connect(&timeout,&QTimer::timeout,this,[this]{if(process.state()!=QProcess::NotRunning)process.kill();});
        connect(&process,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e){if(e==QProcess::FailedToStart){timeout.stop();stage=0;pending=false;connected=false;}});
        connect(&process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this](int code,QProcess::ExitStatus status){
            timeout.stop(); auto doc=QJsonDocument::fromJson(process.readAllStandardOutput()); process.readAllStandardError();
            if(code!=0||status!=QProcess::NormalExit||!doc.isArray()){stage=0;pending=false;connected=false;return;}
            if(stage==1){first=doc.array();stage=2;startQuery(false);return;}
            QHash<QString,QRectF> screens; for(auto *screen:QGuiApplication::screens())screens.insert(screen->name(),screen->geometry());
            auto snapshot=mode==Desktop::Hyprland?hyprSnapshot(first,doc.array(),screens):niriSnapshot(first,doc.array(),screens);
            stage=0;connected=true;callback(std::move(snapshot));
            if(pending){pending=false;schedule();}
        });
        connect(&events,&QLocalSocket::readyRead,this,[this]{events.readAll();schedule();});
        stream.setProcessChannelMode(QProcess::SeparateChannels);
        connect(&stream,&QProcess::readyReadStandardOutput,this,[this]{stream.readAllStandardOutput();schedule();});
        connect(&stream,&QProcess::readyReadStandardError,this,[this]{stream.readAllStandardError();});
        connectEvents();poll.start();schedule();
    }
    ~CompositorFeed() override {
        debounce.stop();poll.stop();timeout.stop();
        events.abort();
        // Disconnect first to prevent a completion callback from starting another query.
        disconnect(&stream,nullptr,this,nullptr);disconnect(&process,nullptr,this,nullptr);
        if(stream.state()!=QProcess::NotRunning){stream.kill();stream.waitForFinished(300);}
        if(process.state()!=QProcess::NotRunning){process.kill();process.waitForFinished(300);}
    }
    void idle(bool on){if(on){poll.stop();}else {if(!poll.isActive())poll.start();schedule();}}
    bool connected=false;
private:
    void connectEvents(){
        if(mode==Desktop::Hyprland){
            QString path=qEnvironmentVariable("XDG_RUNTIME_DIR")+"/hypr/"+qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE")+"/.socket2.sock";
            events.connectToServer(path);
        }else if(mode==Desktop::Niri){stream.start("niri",{"msg","--json","event-stream"});}
    }
    void schedule(){if(!debounce.isActive())debounce.start();}
    void query(){if(stage!=0||process.state()!=QProcess::NotRunning){pending=true;return;}stage=1;startQuery(true);}
    void startQuery(bool initial){
        if(mode==Desktop::Hyprland)process.start("hyprctl",{"-j",initial?"monitors":"clients"});
        else process.start("niri",{"msg","--json",initial?"workspaces":"windows"});
        timeout.start();
    }
    Desktop mode;std::function<void(Snapshot)> callback;
    QProcess process,stream;QLocalSocket events;QTimer debounce,poll,timeout;
    QJsonArray first;int stage=0;bool pending=false;
};
}
