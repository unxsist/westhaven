// What the robot child (Child.cpp) sees of his dog when it comes along: CHILD_PET=1, and always in Tests/Pet.cpp.
#pragma once
#include "Meadows.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

struct PetWatch
{
    bool on=false;
    double hit=0.,hitOther=0.,lastX=0.,lastY=0.,lastZ=0.; island::Pet::Where lastWhere=island::Pet::Where::Home; int lastRide=-1,lastBack=0;
    double jumpFar=0.,seenJump=0.,wall=0.,wallMost=0.,water=0.,waterMost=0.,alone=0.,quiet=0.,hisX=0.,hisY=0.,next=0.; bool tell=false;
    const char* came="van het begin";
    void Start(island::Game& g,unsigned number)
    {
        on=true;
        const island::Pose& p=g.Player();
        if(g.herds.all.empty()) { unsigned dice=7u; meadows::Fill(g,[&](double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; }); }
        g.gulls.Settle(g);
        plan=6.+double(number%17);
        g.pet.on=g.pet.met=true; g.pet.breed=int(number%6);
        g.pet.Place(g,p.x,p.y,p.z,p.yaw);
        Eye(g,p.yaw);
        lastX=p.x; lastY=p.y; lastZ=p.z; lastWhere=g.pet.where;
    }
    // He plays with it too: he stands still and strokes it, calls it, and kicks a ball away for it.
    double plan=9.; int turn=0; double busy=0.; int stroked=0,called=0,kicked=0;
    void Wish(island::Game& g,island::Control& c,double dt)
    {
        c.whistle=false;
        if(away>=0) { Shoot(g); away=-1; }
        if(g.active!=island::Foot || g.airborne || g.Swimming() || g.riding>=0 || g.rail.aboard>=0 || g.space.Busy()) { busy=0.; return; }
        plan-=dt;
        if(plan<0.) { plan=19.; busy=6.; ++turn; if(turn%3==1) { c.whistle=true; ++called; } if(turn%3==2) Kick(g); }
        if(busy>0.) {
            busy-=dt; c.go=c.brake=c.steer=0.; c.jump=c.boost=c.use=false;
            const island::Pose& p=g.Player();
            if(turn%3==0 && g.pet.Visible()) {
                // He turns to his dog and presses E as soon as that works.
                const double to=island::Wrap(std::atan2(g.pet.y-p.y,g.pet.x-p.x)-p.yaw);
                if(std::abs(to)>.4) { c.viewYaw=p.yaw+to; c.go=.25; }
                if(g.pet.strokable && g.pet.stroking<=0.) { c.use=true; ++stroked; busy=std::min(busy,4.); }
            }
        }
    }
    // The ball first, and in the next picture the kick: a toy gets its body when the game takes a step.
    int away=-1;
    void Kick(island::Game& g)
    {
        const island::Pose& p=g.Player();
        away=g.AddProp(island::Toy::Ball,p.x+.8*std::cos(p.yaw),p.y+.8*std::sin(p.yaw),0.,.24,-1,p.z);
    }
    void Shoot(island::Game& g)
    {
        const island::Pose& p=g.Player();
        if(const int b=g.props[size_t(away)].body;b>=0) { auto& B=g.bodies.bodies[size_t(b)]; B.v={8.*std::cos(p.yaw),8.*std::sin(p.yaw),1.8}; B.touched=true; g.bodies.Wake(b); g.props[size_t(away)].awake=true; ++kicked; }
    }
    // The picture he has: behind him, at the height of the real camera.
    static void Eye(island::Game& g,double view)
    {
        const island::Pose& p=g.Player();
        const bool foot=g.active==island::Foot;
        const double yaw=foot?view:p.yaw,back=foot?5.6:8.+g.Ride().length*.7;
        island::Pose& e=g.crash.eye; e.x=p.x-back*std::cos(yaw); e.y=p.y-back*std::sin(yaw); e.z=p.z+2.6; e.yaw=yaw;
        g.crash.watched=true;
    }
    static bool Sees(const island::Game& g,double x,double y,double z)
    {
        if(!InPicture(g,x,y)) return false;
        const island::Pose& e=g.crash.eye;
        for(double up:{.15,.5,.8}) for(double off:{-.4,0.,.4}) {
            const double tx=x+off,ty=y+off,tz=z+up,far=std::sqrt((tx-e.x)*(tx-e.x)+(ty-e.y)*(ty-e.y)+(tz-e.z)*(tz-e.z));
            bool covered=false;
            const int n=std::max(2,int(far/.12));
            for(int i=1;i<n && !covered;i++) {
                const double k=double(i)/n,px=e.x+(tx-e.x)*k,py=e.y+(ty-e.y)*k,pz=e.z+(tz-e.z)*k;
                covered=g.Obstructed(px,py,pz,0.,.02) || pz<island::Terrain(px,py)-.02;
            }
            if(!covered) return true;
        }
        return false;
    }
    static bool InPicture(const island::Game& g,double x,double y)
    {
        const island::Pose& e=g.crash.eye;
        const double dx=x-e.x,dy=y-e.y,d=std::hypot(dx,dy);
        return d<120. && dx*std::cos(e.yaw)+dy*std::sin(e.yaw)>d*.64;      // 50 degrees to both sides
    }
    template<class Say> void Look(const island::Game& g,double dt,bool cut,Say&& say)
    {
        using W=island::Pet::Where;
        const island::Pet& d=g.pet;
        const island::Pose p=d.World(g);
        char text[200];
        const island::Pose& him=g.Player();
        cut|=std::hypot(him.x-hisX,him.y-hisY)>15.; hisX=him.x; hisY=him.y;
        if(tell) { next-=dt; if(next<=0.) { next=std::getenv("CHILD_FINE")?.0:.25; std::printf("        hond toestand %d bezig %d op %.2f %.2f %.2f v %.1f rit %d | hij %.2f %.2f %.2f v %.1f%s\n",int(d.where),int(d.doing),p.x,p.y,p.z,d.speed,d.ride,him.x,him.y,him.z,him.speed,g.airborne?" lucht":""); } }
        const bool ground=d.where==W::Walking || d.where==W::Water;
        if(!std::isfinite(p.x+p.y+p.z+p.yaw)) { say("hond: geen getal","NaN",1.); return; }
        // It jumps from one place to another in one picture, and he sees it.
        const double gone=std::hypot(p.x-lastX,p.y-lastY)+std::abs(p.z-lastZ);
        const bool shown=d.where!=W::Away && lastWhere!=W::Away;
        if(shown && !cut && ground && (lastWhere==W::Walking || lastWhere==W::Water) && gone>.9+14.*dt) {
            jumpFar=std::max(jumpFar,gone);
            if(Sees(g,p.x,p.y,p.z) || Sees(g,lastX,lastY,lastZ)) { seenJump+=1.; std::snprintf(text,sizeof text,"%.1f m verder in een stap, in beeld, naar %.1f %.1f %.1f",gone,p.x,p.y,p.z); say("hond: verspringt in beeld",text,1.); }
        }
        // A car over it.
        bool under=false;
        if(d.where==W::Walking || d.where==W::Water || (d.where==W::Leaping && d.ride<0)) {
            const auto over=[&](const island::Pose& c,double halfL,double halfW,double high) {
                const double dx=p.x-c.x,dy=p.y-c.y,a=dx*std::cos(c.yaw)+dy*std::sin(c.yaw),r=-dx*std::sin(c.yaw)+dy*std::cos(c.yaw);
                return std::abs(a)<halfL+.05 && std::abs(r)<halfW+.05 && p.z<c.z+high && p.z>c.z-1.;
            };
            if(g.crash.roads) for(const island::Driver& c:g.crash.roads->Cars()) if(std::abs(c.p.speed)>1. && over(c.p,c.type==island::Body::Bus?5.3:2.3,c.type==island::Body::Bus?1.25:.95,1.3)) { under=true; std::snprintf(text,sizeof text,"auto met %.1f m/s, hond %s v %.1f",c.p.speed,d.where==W::Leaping?"springt":"loopt",d.speed); }
        }
        if(under) { if(hit<=0.) say("hond: onder een auto",text,1.); hit=1.; } else hit-=dt;
        // In a wall or walking under water. (How it got there: with its last jump, or on its feet.)
        if(wall<=0. && d.where!=W::Walking) came=d.where==W::Leaping?"met een sprong":"van elders"; else if(wall==0. && lastWhere==W::Walking && gone>1e-4) came="te voet";
        const bool in=d.where==W::Walking && g.Obstructed(p.x,p.y,p.z+.32,.0,.2);
        wall=in?wall+dt:0.;
        if(wall>.5) {
            const island::Block* what=nullptr;
            g.crash.Walls(g.walls).Near(p.x,p.y,0.,[&](int i) { const island::Block& b=g.walls[size_t(i)]; if(b.At(p.z+.32,.2) && b.Touches(p.x,p.y,0.)) what=&b; });
            if(what) std::snprintf(text,sizeof text,"op %.2f %.2f %.2f in blok %.2f %.2f half %.2f %.2f van %.2f tot %.2f%s, gekomen %s",p.x,p.y,p.z,what->x,what->y,what->halfX,what->halfY,what->low,what->top,what->firm?" gemeten":"",came);
            else std::snprintf(text,sizeof text,"in iets vasts op %.2f %.2f %.2f, gekomen %s",p.x,p.y,p.z,came);
            say("hond: in een muur",text,1.); wall=-20.;
        }
        const bool wet=d.where==W::Walking && g.Floor(p.x,p.y,p.z+.3)<-1. ;
        water=wet?water+dt:0.; if(water>.4) { say("hond: loopt onder water","",1.); water=-20.; }
        const bool sunk=d.where==W::Walking && p.z<g.Floor(p.x,p.y,p.z+.3)-.15 && g.Floor(p.x,p.y,p.z+.3)<p.z+2. && !g.Pool(p.x,p.y,p.z+.3);
        if(sunk) quiet+=dt; else quiet=0.;
        if(quiet>.3) { std::snprintf(text,sizeof text,"%.2f m onder de vloer",g.Floor(p.x,p.y,p.z+.3)-p.z); say("hond: onder de grond",text,1.); quiet=-20.; }
        // Alone for a long time while he walks about.
        const island::Pose& he=g.Player();
        const bool dives=g.Swimming() && d.where==W::Water && std::hypot(p.x-he.x,p.y-he.y)<14.;
        const bool apart=g.active==island::Foot && !dives && !g.space.Busy() && g.rail.aboard<0 && g.riding<0 && !g.skydive && !g.chute && (d.where==W::Away || std::hypot(p.x-he.x,p.y-he.y)+2.*std::abs(p.z-he.z)>14.);
        alone=apart?alone+dt:0.;
        if(alone>8.) { std::snprintf(text,sizeof text,"al 8 s niet bij hem: hond %.1f %.1f %.1f, hij %.1f %.1f %.1f, toestand %d",p.x,p.y,p.z,he.x,he.y,he.z,int(d.where)); say("hond: kwijt",text,1.); alone=-25.; }
        lastX=p.x; lastY=p.y; lastZ=p.z; lastWhere=d.where; lastRide=d.ride;
    }
    template<class Map> void Tell(const island::Game& g,Map& m) const
    {
        const island::Pet::Tally& t=g.pet.tally;
        m["hond verder dan 25 m, s"]+=t.away; m["hond in zijn pad, s"]+=t.inWay; m["hond door hem heen, s"]+=t.through; m["hond teruggezet"]+=t.back; m["hond teruggezet in beeld"]+=t.seen;
        m["hond springt opzij"]+=t.dodges; m["hond sprongen"]+=t.leaps; m["hond aan parachute"]+=t.falls; m["hond balletjes gebracht"]+=g.pet.brought; m["hond munten"]+=g.pet.coins; m["hond blaft"]+=g.pet.barks; m["hond hartjes"]+=g.pet.hearts; m["hond geaaid"]+=stroked; m["hond geroepen"]+=called; m["hond ballen weggeschopt"]+=kicked; m["dieren opzij"]+=g.herds.dodged; m["dieren weggeduwd"]+=g.herds.pushed;
    }
};
