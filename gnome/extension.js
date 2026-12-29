import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import St from 'gi://St';
import Meta from 'gi://Meta';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as PanelMenu from 'resource:///org/gnome/shell/ui/panelMenu.js';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';
import {action,advance,clamp} from './core.mjs';

export default class Pawbyte extends Extension {
    enable(){
        this.settings=this.getSettings();
        this.pets=[];this.icons=new Map();this.signals=[];this.windowSignals=new Map();
        this.timer=0;this.idle=0;this.last=0;this.dirty=true;this.ledges=[];
        this.paused=false;this.hidden=!this.settings.get_boolean('show-at-login');
        this.panel=new PanelMenu.Button(0,'Pawbyte',false);
        this.panel.add_child(new St.Icon({gicon:this.icon('0-0-0-32'),icon_size:20,style_class:'system-status-icon'}));
        Main.panel.addToStatusArea(this.uuid,this.panel);
        this.buildMenu();
        this.connectSignal(Main.layoutManager,'monitors-changed',()=>this.rebuild());
        this.connectSignal(global.display,'workareas-changed',()=>this.invalidate());
        this.connectSignal(global.display,'in-fullscreen-changed',()=>this.invalidate());
        this.connectSignal(global.workspace_manager,'active-workspace-changed',()=>this.invalidate());
        this.connectSignal(Main.overview,'showing',()=>this.invalidate());
        this.connectSignal(Main.overview,'hidden',()=>this.invalidate());
        this.connectSignal(Main.sessionMode,'updated',()=>this.invalidate());
        this.connectSignal(global.display,'window-created',(_d,w)=>{this.watchWindow(w);this.invalidate();});
        for(const actor of global.get_window_actors())this.watchWindow(actor.meta_window);
        this.rebuild();
    }
    connectSignal(obj,name,fn){
        try{this.signals.push([obj,obj.connect(name,fn)]);}catch(e){console.debug('Pawbyte: optional signal '+name+' unavailable');}
    }
    watchWindow(w){
        if(!w||this.windowSignals.has(w))return;
        const ids=[];
        for(const name of ['position-changed','size-changed','notify::minimized','workspace-changed','notify::fullscreen']){
            try{ids.push(w.connect(name,()=>this.invalidate()));}catch(e){}
        }
        try{ids.push(w.connect('unmanaged',()=>{
            for(const id of ids)try{w.disconnect(id);}catch(e){}
            this.windowSignals.delete(w);this.invalidate();
        }));}catch(e){}
        this.windowSignals.set(w,ids);
    }
    icon(name){
        if(!this.icons.has(name))
            this.icons.set(name,new Gio.FileIcon({file:Gio.File.new_for_path(this.path+'/assets/'+name+'.png')}));
        return this.icons.get(name);
    }
    buildMenu(){
        const menu=this.panel.menu;
        const pause=new PopupMenu.PopupSwitchMenuItem('Pause movement',this.paused);
        pause.connect('toggled',(_item,on)=>{this.paused=on;this.refresh();this.syncTimer();});menu.addMenuItem(pause);
        const hide=new PopupMenu.PopupSwitchMenuItem('Hide pets',this.hidden);
        hide.connect('toggled',(_item,on)=>{this.hidden=on;this.refresh();this.syncTimer();});menu.addMenuItem(hide);
        menu.addAction('Respawn pets',()=>this.rebuild());
        const inter=new PopupMenu.PopupSubMenuMenuItem('Interact with pets');menu.addMenuItem(inter);
        for(const [text,a] of [['Pat all','pat'],['Feed all','feed'],['Play with all','play'],['Nap time','nap'],['Wake all','wake']])
            inter.menu.addAction(text,()=>{for(const p of this.pets)this.interact(p,a);this.refresh();this.syncTimer();});
        inter.menu.addAction('Mouse controls',()=>Main.notify('Pawbyte','Click: pat • Double-click: play • Right-click: feed • Middle-click: nap/wake • Drag: move'));
        const opts=(name,key,values,rebuild=false)=>{
            const sub=new PopupMenu.PopupSubMenuMenuItem(name);menu.addMenuItem(sub);const items=[];
            for(const [label,val] of values){
                const item=sub.menu.addAction(label,()=>{this.settings.set_int(key,val);
                    for(const [i,v] of items)i.setOrnament(v===val?PopupMenu.Ornament.DOT:PopupMenu.Ornament.NONE);
                    if(rebuild)this.rebuild();else{this.syncTimer(true);}});
                item.setOrnament(this.settings.get_int(key)===val?PopupMenu.Ornament.DOT:PopupMenu.Ornament.NONE);items.push([item,val]);
            }
        };
        opts('Character','kind',[['Mixed',-1],['Ember fox',0],['Moss frog',1],['Cloud cat',2]],true);
        opts('Pet count','count',[1,2,3,4,6,8].map(v=>[String(v),v]),true);
        opts('Size','size',[32,48,64,96].map(v=>[v+' px',v]),true);
        opts('Movement','speed',[['Slow',24],['Normal',42],['Fast',76]]);
        opts('Animation rate','fps',[['Eco · 15 FPS',15],['Balanced · 20 FPS',20],['Smooth · 30 FPS',30]]);
        for(const [title,key] of [['Hide during fullscreen','avoid-fullscreen'],['Show pets at login','show-at-login']]){
            const item=new PopupMenu.PopupSwitchMenuItem(title,this.settings.get_boolean(key));
            item.connect('toggled',(_item,on)=>{this.settings.set_boolean(key,on);this.invalidate();});menu.addMenuItem(item);
        }
        menu.addMenuItem(new PopupMenu.PopupSeparatorMenuItem());
        menu.addAction('Quit Pawbyte',()=>Main.extensionManager.disableExtension(this.uuid));
    }
    destroyPets(){
        for(const p of this.pets){
            if(p.grab){p.grab.dismiss();p.grab=null;}
            Main.layoutManager.removeChrome(p.actor);p.actor.destroy();
        }
        this.pets=[];
    }
    rebuild(){
        this.stopTimer();this.destroyPets();this.dirty=true;
        const monitors=Main.layoutManager.monitors;
        const n=clamp(this.settings.get_int('count'),1,8);
        let size=this.settings.get_int('size');if(![32,48,64,96].includes(size))size=48;
        const kind=clamp(this.settings.get_int('kind'),-1,2);
        for(let i=0;i<n&&monitors.length;i++){
            const m=i%monitors.length,b=this.bounds(m);
            const actor=new St.Widget({reactive:true,width:size,height:size,clip_to_allocation:true});
            const image=new St.Icon({icon_size:size,reactive:false});actor.add_child(image);image.set_position(0,0);image.set_size(size,size);
            const badge=new St.Icon({icon_size:size,reactive:false});actor.add_child(badge);badge.set_position(0,0);badge.set_size(size,size);badge.hide();
            Main.layoutManager.addChrome(actor,{affectsInputRegion:true,affectsStruts:false,trackFullscreen:false});
            const p={actor,image,badge,monitor:m,kind:kind<0?i%3:kind,size,x:b.x+Math.random()*Math.max(0,b.width-size),y:b.y+Math.random()*b.height/3,vx:42,vy:0,grounded:false,
                direction:Math.random()<.5?-1:1,rest:0,time:0,reaction:'none',remaining:0,asleep:false,pressed:false,dragging:false,grab:null,
                sprite:'',badgeKey:'',lastX:null,lastY:null,clicks:0};
            actor.connect('button-press-event',(_a,e)=>this.press(p,e));
            actor.connect('motion-event',(_a,e)=>this.drag(p,e));
            actor.connect('button-release-event',(_a,e)=>this.release(p,e));
            this.pets.push(p);this.render(p,0);
        }
        this.refresh();this.syncTimer();
    }
    bounds(i){return Main.layoutManager.getWorkAreaForMonitor(i);}
    updateGeometry(){
        this.ledges=Main.layoutManager.monitors.map(()=>[]);
        const ws=global.workspace_manager.get_active_workspace();
        for(const actor of global.get_window_actors()){
            const w=actor.meta_window;
            if(!w||w.minimized||w.get_window_type()!==Meta.WindowType.NORMAL||!w.located_on_workspace(ws))continue;
            const r=w.get_frame_rect();
            if(r.width<=20||r.height<=20)continue;
            for(let i=0;i<this.ledges.length;i++){
                const m=Main.layoutManager.monitors[i];
                if(r.x<m.x+m.width&&r.x+r.width>m.x&&r.y<m.y+m.height&&r.y+r.height>m.y)
                    this.ledges[i].push({left:r.x,right:r.x+r.width,y:r.y});
            }
        }
        this.dirty=false;
    }
    invalidate(){
        this.dirty=true;
        if(this.idle)return;
        this.idle=GLib.idle_add(GLib.PRIORITY_DEFAULT_IDLE,()=>{this.idle=0;this.refresh();this.syncTimer();return GLib.SOURCE_REMOVE;});
    }
    shouldHide(p){
        if(this.hidden||Main.overview.visible||Main.sessionMode.isLocked||Main.sessionMode.isGreeter)return true;
        const m=Main.layoutManager.monitors[p.monitor];
        const full=typeof global.display.get_monitor_in_fullscreen==='function'?global.display.get_monitor_in_fullscreen(p.monitor):m?.inFullscreen;
        return this.settings.get_boolean('avoid-fullscreen')&&!!full;
    }
    refresh(){
        const now=GLib.get_monotonic_time();
        const dt=this.last?clamp((now-this.last)/1000000,0,.06):.04;this.last=now;
        if(this.dirty)this.updateGeometry();
        for(const p of this.pets){
            if(this.shouldHide(p)){
                if(p.actor.visible)p.actor.hide();
                if(p.grab){p.grab.dismiss();p.grab=null;}p.pressed=false;p.dragging=false;
                continue;
            }
            if(!p.actor.visible)p.actor.show();
            if(this.paused||p.pressed)continue;
            const pose=advance(p,dt,clamp(this.settings.get_int('speed'),20,90),this.bounds(p.monitor),this.ledges[p.monitor]??[]);
            this.render(p,pose);
        }
    }
    render(p,pose){
        const left=p.direction<0?1:0;
        const key=p.kind+'-'+pose+'-'+left+'-'+p.size;
        if(key!==p.sprite){p.sprite=key;p.image.gicon=this.icon(key);}
        const badge=p.reaction==='none'?'':p.reaction+'-'+left+'-'+p.size;
        if(badge!==p.badgeKey){p.badgeKey=badge;if(badge){p.badge.gicon=this.icon(badge);p.badge.show();}else p.badge.hide();}
        const x=Math.round(p.x),y=Math.round(p.y);
        if(x!==p.lastX||y!==p.lastY){p.actor.set_position(x,y);p.lastX=x;p.lastY=y;}
    }
    interact(p,a){action(p,a);this.render(p,p.asleep||p.reaction==='snack'?3:0);this.syncTimer();}
    press(p,e){
        const b=e.get_button();
        if(b===3){this.interact(p,'feed');return Clutter.EVENT_STOP;}
        if(b===2){this.interact(p,p.asleep?'wake':'nap');return Clutter.EVENT_STOP;}
        if(b!==1)return Clutter.EVENT_PROPAGATE;
        p.pressed=true;p.dragging=false;[p.gx,p.gy]=e.get_coords();
        p.dragTime=GLib.get_monotonic_time();
        if(typeof global.stage.grab==='function')p.grab=global.stage.grab(p.actor);
        return Clutter.EVENT_STOP;
    }
    drag(p,e){
        if(!p.pressed)return Clutter.EVENT_PROPAGATE;
        const [x,y]=e.get_coords(),dx=x-p.gx,dy=y-p.gy;
        if(!p.dragging&&Math.abs(dx)+Math.abs(dy)<4)return Clutter.EVENT_STOP;
        if(!p.dragging){p.dragging=true;action(p,'wake');p.vx=p.vy=0;}
        const b=this.bounds(p.monitor);
        p.x=clamp(p.x+dx,b.x,Math.max(b.x,b.x+b.width-p.size));
        p.y=clamp(p.y+dy,b.y,Math.max(b.y,b.y+b.height-p.size));
        const now=GLib.get_monotonic_time();p.vy=clamp(dy/Math.max(.016,(now-p.dragTime)/1000000),-440,440);
        p.dragTime=now;p.gx=x;p.gy=y;
        if(Math.abs(dx)>1)p.direction=dx<0?-1:1;
        this.render(p,0);return Clutter.EVENT_STOP;
    }
    release(p,e){
        if(e.get_button()!==1||!p.pressed)return Clutter.EVENT_PROPAGATE;
        p.pressed=false;if(p.grab){p.grab.dismiss();p.grab=null;}
        if(p.dragging){
            p.dragging=false;p.grounded=false;if(GLib.get_monotonic_time()-p.dragTime>100000)p.vy=0;this.syncTimer();
        }else{
            const now=GLib.get_monotonic_time(),double=now-p.clicks<350000;
            p.clicks=double?0:now;this.interact(p,double?'play':'pat');
        }
        return Clutter.EVENT_STOP;
    }
    stopTimer(){if(this.timer){GLib.Source.remove(this.timer);this.timer=0;}this.last=0;}
    syncTimer(force=false){
        if(force)this.stopTimer();
        const active=!this.hidden&&!this.paused&&this.pets.some(p=>p.actor.visible&&(!p.asleep||!p.grounded||p.dragging));
        if(!active){this.stopTimer();return;}
        if(this.timer)return;
        const fps=clamp(this.settings.get_int('fps'),15,30);this.last=GLib.get_monotonic_time();
        this.timer=GLib.timeout_add(GLib.PRIORITY_DEFAULT,Math.round(1000/fps),()=>{
            this.refresh();
            if(!this.pets.some(p=>p.actor.visible&&(!p.asleep||!p.grounded||p.dragging))){this.timer=0;this.last=0;return GLib.SOURCE_REMOVE;}
            return GLib.SOURCE_CONTINUE;
        });
    }
    disable(){
        this.stopTimer();if(this.idle){GLib.Source.remove(this.idle);this.idle=0;}
        for(const [obj,id] of this.signals)try{obj.disconnect(id);}catch(e){}
        for(const [w,ids] of this.windowSignals)for(const id of ids)try{w.disconnect(id);}catch(e){}
        this.signals=[];this.windowSignals.clear();this.destroyPets();
        this.panel.destroy();this.panel=null;this.icons.clear();this.settings=null;
    }
}
