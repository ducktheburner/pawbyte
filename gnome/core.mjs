// Same units, constants and interaction semantics as the native C++ engine.
export function clamp(n,a,b){return Math.max(a,Math.min(b,n));}
export function step(b,a,size,ledges,dt){
    dt=clamp(dt,0,.06);
    const maxX=Math.max(a.x,a.x+a.width-size), maxY=Math.max(a.y,a.y+a.height-size);
    b.x+=b.vx*dt;
    if(b.x<a.x){b.x=a.x;b.vx=Math.abs(b.vx);}
    if(b.x>maxX){b.x=maxX;b.vx=-Math.abs(b.vx);}
    const oldBottom=b.y+size;
    b.vy=Math.min(650,b.vy+760*dt);b.y+=b.vy*dt;b.grounded=false;
    if(b.vy>=0){
        let floor=a.y+a.height;
        const foot=b.x+size*.5;
        for(const l of ledges)if(foot>=l.left&&foot<=l.right&&l.y>=a.y+size&&oldBottom<=l.y+1&&b.y+size>=l.y)floor=Math.min(floor,l.y);
        if(b.y+size>=floor){b.y=Math.max(a.y,floor-size);b.vy=0;b.grounded=true;}
    }
    if(b.y<a.y){b.y=a.y;b.vy=Math.max(0,b.vy);}
    if(b.y>maxY){b.y=maxY;b.vy=0;b.grounded=true;}
}
export function action(p,a){
    p.asleep=a==='nap';p.reaction=({pat:'heart',feed:'snack',play:'star',nap:'sleep',wake:'heart'})[a];
    p.remaining=({pat:1.2,feed:1.6,play:1.5,nap:0,wake:.9})[a];
    if(a==='pat'||a==='play'){
        p.rest=0;
        if(p.grounded||a==='play'){p.vy=a==='play'?Math.min(p.vy,-410):-210;p.grounded=false;}
    }
    if(a==='nap'||a==='feed')p.vx=0;
}
export function advance(p,dt,speed,bounds,ledges){
    if(!p.asleep){p.remaining=Math.max(0,p.remaining-dt);if(p.remaining===0)p.reaction='none';}
    const still=p.asleep||p.reaction==='snack';
    p.rest=Math.max(0,p.rest-dt);
    if(!still&&p.grounded&&p.rest<=0&&Math.random()<dt*.16)p.rest=.5+Math.random()*2.1;
    if(!still&&p.grounded&&p.rest<=0&&Math.random()<dt*.23)p.vy=-280-Math.random()*170;
    if(!still&&p.grounded&&Math.random()<dt*.12)p.direction=-p.direction;
    p.vx=still||p.rest>0?0:p.direction*speed;
    step(p,bounds,p.size,ledges,dt);
    if(Math.abs(p.vx)>1)p.direction=p.vx<0?-1:1;
    p.time=(p.time+dt)%1000;
    return !p.grounded?0:still||p.rest>0?3:1+Math.floor(p.time*7)%2;
}
