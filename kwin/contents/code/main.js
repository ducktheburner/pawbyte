// KWin 6 bridge. Geometry only: no window titles, app IDs, screenshots or network.
let previous = "";
function publish(force) {
    const windows = workspace.windowList();
    const rectangles = [];
    const active = workspace.activeWindow;
    const desktop = workspace.currentDesktop;
    for (let i=0; i<windows.length; ++i) {
        const w = windows[i];
        if (!w.normalWindow || w.minimized || w.hidden) continue;
        if (!w.onAllDesktops && w.desktops.length && !w.desktops.some(function(d) { return d.id === desktop.id; })) continue;
        if (w.activities.length && w.activities.indexOf(workspace.currentActivity) === -1) continue;
        const r = w.frameGeometry;
        if (r.width>20 && r.height>20)
            rectangles.push([r.x,r.y,r.width,r.height]);
    }
    const full = active && active.fullScreen ? active.frameGeometry : null;
    const snapshot = JSON.stringify({rectangles:rectangles, fullscreen:full?[full.x,full.y,full.width,full.height]:null});
    if (!force && snapshot === previous) return;
    previous = snapshot;
    callDBus("io.github.pawbyte", "/Pawbyte", "io.github.pawbyte.Bridge", "Update", snapshot);
}
function monitor(w) {
    for (const name of ["frameGeometryChanged","minimizedChanged","fullScreenChanged","desktopsChanged","activitiesChanged","hiddenChanged"]) {
        if (w[name] && w[name].connect) w[name].connect(function(){publish(false);});
    }
}
workspace.windowList().forEach(monitor);
workspace.windowAdded.connect(function(w){monitor(w);publish(false);});
workspace.windowRemoved.connect(function(){publish(false);});
workspace.windowActivated.connect(function(){publish(true);});
workspace.currentDesktopChanged.connect(function(){publish(true);});
if (workspace.currentActivityChanged) workspace.currentActivityChanged.connect(function(){publish(true);});
publish();
