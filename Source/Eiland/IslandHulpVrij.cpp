// Never stuck: the way out for a ride that pushes and gets nowhere. IslandHulp.h says what it does.
#include "IslandInner.h"
#include "IslandOutline.h"
#include "IslandGrounding.h"
#include "IslandHulp.h"
#include <algorithm>
#include <cmath>

namespace island::handje
{
namespace
{
constexpr double Wait=.18;                       // so long he may try it himself (s), after the moment it is seen
double Smooth(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
// Two convex shapes, corner by corner: is there no line between them?
bool Cross(const double* ax,const double* ay,int an,const double* bx,const double* by,int bn)
{
    const auto apart=[](const double* px,const double* py,int pn,const double* qx,const double* qy,int qn) {
        for(int i=0;i<pn;i++) {
            const int j=(i+1)%pn; const double nx=py[j]-py[i],ny=px[i]-px[j],size=std::hypot(nx,ny); if(size<1e-9) continue;
            double most=-1e9,least=1e9; for(int k=0;k<pn;k++) most=std::max(most,(px[k]*nx+py[k]*ny)/size); for(int k=0;k<qn;k++) least=std::min(least,(qx[k]*nx+qy[k]*ny)/size);
            if(least>most-.03) return true;
        }
        return false;
    };
    return !apart(ax,ay,an,bx,by,bn) && !apart(bx,by,bn,ax,ay,an);
}
}

// Can its middle roll from here to there? A step in the land, higher than its wheels climb, stops it like a wall.
bool Vrij::Rolls(const Game& g,double x0,double y0,double z,double x1,double y1) const
{
    const double far=std::hypot(x1-x0,y1-y0); const int bits=int(std::ceil(far/.22)); double was=z;
    for(int i=1;i<=bits;i++) { const double t=double(i)/bits,now=g.Floor(x0+(x1-x0)*t,y0+(y1-y0)*t,was+.7); if(now>was+.53) return false; was=now; }
    return true;
}

// Does the end he goes with run into something there? Also when it is a step of a hair less than he can climb: that is one he sticks behind.
bool Vrij::Bumps(const Game& g,double x,double y,double z,double nx,double ny) const
{
    const double radius=g.Radius(g.active),end=std::min(g.Ride().length*.5,20.)-radius*.6; if(end<.5) return false;
    const double ex=x+end*nx,ey=y+end*ny; if(g.Obstructed(ex,ey,z+.002,radius*.59)) return true;
    bool step=false; g.crash.Walls(g.walls).Near(ex,ey,radius*.6,[&](int i) { const Block& b=g.walls[size_t(i)]; step|=b.deck && b.top>z+.49 && b.top<z+.62 && b.low<z && b.Touches(ex,ey,radius*.6); });
    return step;
}

// Could it stand there, all of it? On ground (or water) it can roll on to from where he is, and in nothing.
bool Vrij::Fits(const Game& g,double x,double y,double yaw,double& z) const
{
    const Vehicle ride=g.active; const Model& m=g.Ride(); const bool boat=g.Sailing(); const Outline& o=OutlineOf(m);
    const double c=std::cos(yaw),s=std::sin(yaw),gone=std::hypot(x-at.x,y-at.y),far=.42*m.length;
    Pose q; q.x=x; q.y=y; q.yaw=yaw;
    if(boat) {
        q.z=at.z; z=q.z;
        const Rim& hull=o.rims[0];
        if(Terrain(x,y)>-.45) return false;
        for(int k=0;k<hull.count;k+=hull.count>8?2:1) if(Terrain(x+hull.x[k]*c-hull.y[k]*s,y+hull.x[k]*s+hull.y[k]*c)>-.3) return false;
    } else {
        q.z=z=g.Floor(x,y,at.z+.7);
        if(std::abs(z-at.z)>.35+.5*gone || (z<.14 && at.z>.2)) return false;
        const double nose=g.Floor(x+far*c,y+far*s,z+.75),tail=g.Floor(x-far*c,y-far*s,z+.75),most=.25+.55*far;
        if(std::abs(nose-z)>most || std::abs(tail-z)>most) return false;
        // And under both his sides: not half over the edge of a bridge or a quay.
        const double wide=.42*m.width; for(double e:{-wide,wide}) for(double d:{-far*.8,far*.8}) if(std::abs(g.Floor(x+d*c-e*s,y+d*s+e*c,z+.75)-(z+(nose-tail)*.5*d/far))>.25+.6*wide) return false;
        q.pitch=std::atan2(nose-tail,2.*far);
    }
    const double beam=std::max(.3,.42*m.width);
    if(!boat && g.Obstructed(x,y,z+.002,g.Radius(ride)*.98)) return false;                      // the circle he drives with (Crash::Met), and his nose and tail
    // The end he goes with, as Crash::Met has it: smaller, and at the height of his middle. Uphill a low stone is a wall for it.
    if(!boat && Bumps(g,x,y,z,c*way,s*way)) return false;
    if(!boat) for(double d:{far-beam*.7,beam*.7-far}) if(g.Obstructed(x+d*c,y+d*s,z+d*std::sin(q.pitch)+.1,beam)) return false;
    for(const Thing& t:things) for(int r=0;r<o.count;r++) {
        const Rim& rim=o.rims[r]; if(z+rim.low>t.high || z+rim.high<t.low) continue;
        double px[Rim::Most],py[Rim::Most]; for(int k=0;k<rim.count;k++) { px[k]=x+rim.x[k]*c-rim.y[k]*s; py[k]=y+rim.x[k]*s+rim.y[k]*c; }
        if(Cross(px,py,rim.count,t.x.data(),t.y.data(),int(t.x.size()))) return false;
    }
    return Buried(g,ride,q)<.05 && !Rooted(g,ride,q);
}

// What he could do, the least first: a little aside, a little back, a little round. With the wheel over he goes to that side when there is any way there.
void Vrij::Ask(const Game& g,double steer,bool high)
{
    const Pose& p=g.Player(); at={p.x,p.y,p.z,p.yaw}; over=high; found=false; next=0; asked=steer; above=0.; second=false; wants.clear(); things.clear();
    const double size=std::max(1.,OutlineOf(g.Ride()).reach/3.);
    static const double backs[]={0.,.5,1.2,2.2},sides[]={0.,.45,-.45,1.,-1.,1.7,-1.7},ups[]={0.,1.2,2.4,3.8,5.2},lies[]={0.,1.2,-1.2,2.4,-2.4,3.6,-3.6};
    for(int b=0;b<(high?5:4);b++) for(double lie:high?lies:sides) for(int k=0;k<23;k++) {
        const double turn=.13*((k+1)/2)*(k%2?1.:-1.)*(1.+.045*k),back=high?-ups[b]:backs[b]*size;
        double much=std::abs(turn)+(high?.32:.55)*std::abs(lie)+(high?.35*std::abs(back):.4*backs[b]);
        if(steer!=0.) much+=turn*steer*way<-.05 || (turn==0. && lie*steer<0.)?1.3:0.;
        if(exitSide!=0. && turn*exitSide<0.) much+=.35;                                     // not now this way and then the other
        if(high && std::abs(back)+std::abs(lie)<(vain>3?2.4:.6) && (vain>3 || std::abs(turn)<.3)) continue;      // (a hand's breadth further on did not help him: a real step then)
        if(!high && ((turn==0. && lie==0. && back==0.) || much<least)) continue;             // there he stands, or that did not help a moment ago
        wants.push_back({back,lie*(high?1.:std::min(1.6,size)),turn,much});
    }
    std::sort(wants.begin(),wants.end(),[](const Want& a,const Want& b) { return a.cost<b.cost; });
    g.crash.Around(g,p.x,p.y,OutlineOf(g.Ride()).reach+7.,[&](const Rim& rim,const Pose& q) {
        Thing t; t.low=q.z+rim.low; t.high=q.z+rim.high; const double c=std::cos(q.yaw),s=std::sin(q.yaw);
        for(int k=0;k<rim.count;k++) { t.x.push_back(q.x+rim.x[k]*c-rim.y[k]*s); t.y.push_back(q.y+rim.x[k]*s+rim.y[k]*c); }
        if(rim.count>=3) things.push_back(std::move(t));
    });
    // And what lies loose there: a car he pushed against the wall.
    for(const Loose& l:g.crash.loose) if(std::hypot(l.x-p.x,l.y-p.y)<OutlineOf(g.Ride()).reach+9. && l.halfL>.6) {
        Thing t; t.low=l.z-l.halfH; t.high=l.z+l.halfH; const double c=std::cos(l.yaw),s=std::sin(l.yaw);
        for(int k=0;k<4;k++) { const double a=k==0 || k==3?l.halfL:-l.halfL,b=k<2?l.halfW:-l.halfW; t.x.push_back(l.x+a*c-b*s); t.y.push_back(l.y+a*s+b*c); }
        things.push_back(std::move(t));
    }
}

bool Vrij::Search(const Game& g,int most)
{
    for(;next<wants.size() && most>0 && !found;most--) {
        const Want& w=wants[next++];
        const double c=std::cos(at.yaw)*way,s=std::sin(at.yaw)*way,x=at.x-c*w.back-std::sin(at.yaw)*w.side,y=at.y-s*w.back+std::cos(at.yaw)*w.side,yaw=Wrap(at.yaw+w.turn),nx=std::cos(yaw)*way,ny=std::sin(yaw)*way;
        double z=0.,on=0.;
        if(!Fits(g,x,y,yaw,z)) continue;
        // And from there he must be able to go on, further than where he stands now.
        const double room=(g.Sailing()?6.:3.4)+std::max(0.,w.back); bool open=true;
        for(double d=1.2;open && d<room+1.;d+=1.2) open=Fits(g,x+nx*std::min(d,room),y+ny*std::min(d,room),yaw,on);
        if(open && !g.Sailing()) open=(over || Rolls(g,at.x,at.y,at.z,x,y)) && Rolls(g,x,y,z,x+nx*room,y+ny*room);
        // (A step in the land that his nose finds before his middle is high enough for it.)
        if(open && !g.Sailing()) { double high=z; for(double d=.1;open && d<room;d+=.1) { const double px=x+nx*d,py=y+ny*d; high=g.Floor(px,py,high+.7); open=!Bumps(g,px,py,high,nx,ny); } }
        if(!open) continue;
        // Nor through a thin wall or a railing on the way there: his middle and a hand's breadth to either side of it stay in the open.
        if(!over && !g.Sailing()) {
            const double far=std::hypot(x-at.x,y-at.y); bool blocks=false;
            for(double d=.15;d<far && !blocks;d+=.15) blocks=g.Obstructed(at.x+(x-at.x)*d/far,at.y+(y-at.y)*d/far,at.z+(z-at.z)*d/far+.5,.12,.3);
            if(blocks) continue;
        }
        if(over) {                                                                            // through no house
            bool blocks=false; const double far=std::hypot(x-at.x,y-at.y),low=std::max(at.z,z); double top=0.;
            for(double d=.3;d<far && !blocks;d+=.3) {
                const double px=at.x+(x-at.x)*d/far,py=at.y+(y-at.y)*d/far;
                blocks=g.Obstructed(px,py,low+1.5,.25,.6);
                for(double h:{1.2,.9,.6,.3}) if(h>top && g.Obstructed(px,py,low+h,.25,.3)) { top=h; break; }
            }
            if(blocks) continue;
            // Over a wall that he could look over: only when there is nothing on this side of it.
            if(top>0.) { if(!second) { second=true; goal={x,y,z,yaw}; cost=w.cost; above=top+.3; } continue; }
        }
        goal={x,y,z,yaw}; cost=w.cost; above=0.; found=true;
    }
    if(!found && second && next>=wants.size()) found=true;
    return found || next>=wants.size();
}

void Vrij::Lift(Game& g)
{
    Pose& p=g.fleet[g.active]; const double far=std::hypot(goal.x-p.x,goal.y-p.y);
    g.hoistFrom=p; g.hoistTo=p; Pose& t=g.hoistTo; t.x=goal.x; t.y=goal.y; t.z=goal.z; t.yaw=goal.yaw; t.pitch=t.bank=t.vz=0.; t.speed=2.5*way;
    g.hoistArc=std::max(.35+.06*far,above>0.?(above+.25)/.8:0.); g.hoist=g.hoistTime=.42+.07*far; g.sound=Cue::Lift; ++lifted; Rest(); rest=.5; rocks=0.; firstX=goal.x; firstY=goal.y;
}

void Vrij::Step(Game& g,const Control& c,double dt)
{
    const Vehicle ride=g.active; const double push=c.go-c.brake;
    if(ride==Foot || (!g.Driving() && !g.Sailing()) || g.hoist>0. || g.towing || g.guided || g.Playing() || g.riding>=0 || g.pause>0. || g.splashTimer>0. || g.crash.lost==int(ride) || g.toybox.open || g.toybox.round.piece>=0) { const int kept=g.hoist>0.?vain:0; Out(); vain=kept; return; }
    Pose& p=g.fleet[ride];
    const double gone=std::hypot(p.x-lastX,p.y-lastY),sank=std::abs(p.z-lastZ)/std::max(dt,1e-4);
    if(rider!=int(ride) || gone>3.) { if(rider>=0) vain=0; rider=int(ride); Rest(); firstX=p.x; firstY=p.y; least=rocks=0.; shut=0; paceX=9.; paceY=0.; nosed=0.; exitSide=0.; lastX=p.x; lastY=p.y; lastZ=p.z; return; }
    // How fast he gets on: to and fro against a wall is standing still.
    const double soft=1.-std::exp(-dt*10.); paceX+=((p.x-lastX)/std::max(dt,1e-4)-paceX)*soft; paceY+=((p.y-lastY)/std::max(dt,1e-4)-paceY)*soft; pace=std::hypot(paceX,paceY);
    lastX=p.x; lastY=p.y; lastZ=p.z; rest=std::max(0.,rest-dt); nosed=std::max(0.,nosed-dt);
    // Something holds him: he leans on it, he lies in the air on top of something, or his keel is on the sand.
    const bool holds=g.bounceCooldown>0. || g.crash.leaned>0. || g.crash.Pressed()>0. || (g.airborne && sank<.6) || (g.Sailing() && Terrain(p.x,p.y)>-1.);
    if(g.airborne && !holds && sank>1.5) { if(stage!=Free) Rest(); still=touch=0.; return; }                  // he falls: that is not being stuck
    // Or nothing of that, and yet the gas is down and he stays where he is: pinned with a screaming engine, or with no weight on his wheels.
    still=pace<.25 && std::abs(push)>.4?still+dt:0.;
    touch=holds || still>.4 || (std::abs(p.speed)>2. && pace<.4)?.25:touch-dt;
    // He hit something here, and still he is on this same spot: to and fro, on his own bounce.
    if(holds || rocks>0.) rocks+=dt;
    if(std::hypot(p.x-firstX,p.y-firstY)>(g.Sailing()?3.:1.7)) { firstX=p.x; firstY=p.y; total=least=rocks=0.; shut=0; if(stage!=Comes) { stage=Free; held=0.; } }
    if(std::abs(push)<.4) { if((idle+=dt)>.35) { Rest(); rocks=here=0.; shut=vain=0; } return; }
    idle=0.;
    const int now=push>0.?1:-1; const double steer=std::abs(c.steer)>.25?(c.steer>0.?1.:-1.):0.;
    // Backing out after he stood with his nose against something: without a hand on the wheel his nose comes round to where there was room.
    if(now<0 && way>0 && held>.1) nosed=3.;
    if(now!=way) { way=now; stage=Free; held=least=0.; here=0.; vain=0; }
    // All of that and still on the same few metres, pushing the same way all the time: that is enough.
    if(std::hypot(p.x-hereX,p.y-hereY)>3.5) { hereX=p.x; hereY=p.y; here=0.; vain=0; } else if(rocks>0. || here>0.) here+=dt;
    // (And sooner when it has helped him round here three times already, or over something, and here he still is.)
    if((here>5. || (here>1.6 && vain>5 && total>.25)) && pace<.8) { shut=2; here=0.; vain=0; }
    if(way<0 && nosed>0. && steer==0. && exitSide!=0. && g.Driving() && !g.airborne && p.speed<-.6) p.yaw=Wrap(p.yaw+exitSide*.75*Smooth((-p.speed-.6)/2.5)*Smooth(nosed)*dt);
    if((run-=dt)>0. && !g.airborne && p.speed*way<3.) p.speed=std::min(3.,p.speed*way+13.*dt)*way;
    if(least>0. && total>0. && veers!=0.) g.crash.clearing=veers;                                       // whatever else turns him against a wall turns him the same way
    if(stage!=Comes) {
        // He gets nowhere; or he does move, but it brings him no further than this same spot.
        if((touch>0. || rocks>2.5) && (std::abs(p.speed)<4. || pace<.4) && (pace<.8 || total>.9 || rocks>2.5)) { held+=dt; total+=dt; } else { held=std::max(0.,held-2.*dt); if(held==0.) stage=Free; }
        if(rest>0.) return;
        if(stage==Free && held>.08) { Ask(g,steer,vain>1); stage=Looks; }
        if(stage==Looks) {
            const bool done=Search(g,30); if(found || !done) g.crash.stuck=std::min(g.crash.stuck,.2);      // he is being helped: nothing else turns him meanwhile
            if(!done) return;
            if(!found) {
                // No way on level ground: over it, once he has had a moment to try it himself.
                if(!over) { if(total>.7) Ask(g,steer,true); return; }
                if(total>1.2 && held>.3) { stage=Free; held=0.; rest=.7; shut=least==0. || total>3.?1:0; }                      // nor that: Game::Net lifts him out, and has not to wait for it
                return;
            }
            if(way>0) exitSide=goal.yaw==at.yaw?0.:Wrap(goal.yaw-at.yaw)<0.?-1.:1.;
            if(over) { if(held>.2 && (total>1.1 || vain>1)) { Lift(g); vain=std::max(vain,2)+2; } return; }
            if(held<Wait) return;
            if(std::hypot(p.x-at.x,p.y-at.y)>.4 || std::abs(Wrap(p.yaw-at.yaw))>.3) { stage=Free; held=.12; return; }         // he came round meanwhile: look again from here
            stage=Comes; shut=0; stall=0.; least=cost+.25; ++came; ++vain; veers=Wrap(goal.yaw-p.yaw)<0.?-1.:1.; g.crash.clearing=veers;
        }
        if(stage!=Comes) return;
    }
    total+=dt;
    const double reach=OutlineOf(g.Ride()).reach,quick=std::min(1.,(held-Wait)/.12+.35),most=std::clamp(7.5/reach,.55,2.6); held+=dt;
    const double dx=goal.x-p.x,dy=goal.y-p.y,far=std::hypot(dx,dy),round=Wrap(goal.yaw-p.yaw);
    const double steps=std::min(far,(g.Sailing()?2.:2.8)*quick*dt),turns=std::clamp(round,-most*quick*dt,most*quick*dt);
    if(std::abs(Wrap(p.yaw-lastYaw))+gone<.35*(std::abs(turns)+steps)) stall+=dt; else stall=std::max(0.,stall-.5*dt);
    lastYaw=p.yaw;
    // There: he drives on by himself. Also when he is off already, or steers the other way.
    if((far<.3 && std::abs(round)<.06) || (far<.6 && std::abs(round)<.12 && stall>.2) || pace>4. || (steer!=0. && steer!=asked && round*steer*way<-.4)) {
        if(far<.35 && std::abs(round)<.1) run=.3;                                             // and with a soft push in the back, not from a standstill
        stage=Free; held=0.; rest=.12; return;
    }
    if(stall>.35 || held>2.2 || total>2.4) { stage=Looks; Ask(g,steer,true); held=.3; total=std::max(total,1.21); return; }
    if(far>1e-6) { p.x+=dx/far*steps; p.y+=dy/far*steps; }
    p.yaw=Wrap(p.yaw+turns);
    // Until his nose is clear the engine only hums, and nothing else turns him.
    if(std::abs(round)>.3 || far>.4) p.speed=std::clamp(p.speed,-.5,.5);
    g.crash.stuck=0.; g.crash.leaned=std::min(g.crash.leaned,.1); g.crash.twist*=1.-std::min(1.,12.*dt);
}
}
