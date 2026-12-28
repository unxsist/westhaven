// The camera behind him (IslandView.h). He never has to think about it: it comes round after him by itself, it looks
// through what stands between, it stays level when his ride tumbles, and a look with the mouse is honoured and then given
// back. No engine types; the same at 30, 60 and 144 pictures a second.
#include "IslandView.h"
#include <array>
#include <cstring>

namespace island
{
namespace sight
{
namespace lens
{
constexpr double Pi=3.14159265358979;
constexpr double Curve=1.05;       // rad/s: forward and aside together is a bend, like a car's, not a new straight line
constexpr double Idle=.075;        // rad: a mouse that is only nudged (a millimetre or two on the table) does nothing
constexpr double Near=1.72;        // metres: no closer behind him than this for a wall, it looks through the wall instead
constexpr double Thin=.25;         // metres: half of a pole
constexpr double Brow=.35;         // metres: with nothing in between the picture begins this near (what hangs there is gone as a whole: IslandVeil.cpp)
constexpr double Leaf=1.;          // metres: the same for a ride with a house in its back, where the lens hangs in the plants of the front (they are part of the house)
constexpr double Honour=.9;        // seconds of walking or driving that a look of his own counts
double Dot(const Point& a,const Point& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
double Keep(double v,double most) { return std::clamp(v,-most,most); }

// A staircase is a sloping slab in the open: the free part of the way past it.
double Flight(const Stair& s,const Point& a,const Point& d)
{
    const double ux=s.x1-s.x0,uy=s.y1-s.y0,run=std::hypot(ux,uy);
    if(run<.1) return 1.;
    const double cx=ux/run,cy=uy/run,grade=(s.z1-s.z0)/run;
    const auto along=[&](double x,double y) { return x*cx+y*cy; };
    const double s0=along(a.x-s.x0,a.y-s.y0),sd=along(d.x,d.y),t0=(a.y-s.y0)*cx-(a.x-s.x0)*cy,td=d.y*cx-d.x*cy;
    // The part of the way that is on it, across it and in the thickness of it.
    const double from[3]={s0,t0,a.z-s.z0-grade*s0},go[3]={sd,td,d.z-grade*sd},low[3]={0.,-s.half-.2,-.5},high[3]={run,s.half+.2,-.02};
    double in=0.,out=1.;
    for(int i=0;i<3;i++) {
        if(std::abs(go[i])<1e-9) { if(from[i]<=low[i] || from[i]>=high[i]) return 1.; continue; }
        const double u=(low[i]-from[i])/go[i],v=(high[i]-from[i])/go[i];
        in=std::max(in,std::min(u,v)); out=std::min(out,std::max(u,v));
        if(in>=out) return 1.;
    }
    return in;
}
// Everything between him and the lens, stairs too: the free part of the way from him. What stands loose and what drives or is
// parked there is not drawn (IslandVeil.cpp), and past a pillar the lens swings aside.
double Between(const Game& g,const Point& him,const Point& eye,bool land,double body)
{
    const Point d=eye-him;
    double free=1.;
    g.crash.Walls(g.walls).Near((him.x+eye.x)*.5,(him.y+eye.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+.2,[&](int i) {
        const Block& b=g.walls[i];
        if(Small(b) || Post(b)) return;
        // Past a wall it has to be past what hangs on it as well, also when it looks along it: hence wider than what blocks.
        if(Touch(b,him,d,.04)<.998 && !Loose(g,i)) free=std::min(free,Touch(b,him,d,.32));
    });
    for(const Stair& s:g.stairs) if(std::abs((s.x0+s.x1)*.5-him.x)<14. && std::abs((s.y0+s.y1)*.5-him.y)<14.) free=std::min(free,Flight(s,him,d));
    // And a ridge of the land itself, not the slope right beside him.
    if(land) {
        const int n=std::clamp(int(std::ceil(Long(d)/1.2)),3,14);
        for(int k=1;k<n;k++) if(const double t=double(k)/n; t<free && t*Long(d)>body) {
            const Point q=Mix(him,eye,t);
            if(Soil(g,q,-1.e9)>q.z+.25) { free=std::min(free,t); break; }
        }
    }
    return std::min({free,Trains(g,him,eye,.05),g.blokken.Vrij(him.x,him.y,him.z,d.x,d.y,d.z,.05),g.blokken.rit.weg.Vrij(him.x,him.y,him.z,d.x,d.y,d.z)});
}
// How far something big or the ground is along an edge of the picture: as a part of the way to `to`. What the lens is
// inside of does not count, that is looked through anyway. What is drawn on the ground (paving, a kerb, grass) is
// higher than the ground he walks on, so it keeps well clear of that.
double Edge(const Game& g,const std::vector<Crate>& rides,const Point& from,const Point& to,double water)
{
    const Point d=to-from;
    double free=1.;
    g.crash.Walls(g.walls).Near((from.x+to.x)*.5,(from.y+to.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+.1,[&](int i) {
        if(!Small(g.walls[i]) && !Post(g.walls[i])) free=std::min(free,Touch(g.walls[i],from,d,.02));
    });
    for(const Crate& c:rides) free=std::min(free,Touch(c,from,d,.15));
    const auto over=[&](const Point& q) { return q.z-std::max(g.Floor(q.x,q.y,from.z),Soil(g,q,water))-.3; };
    double was=std::max(.01,over(from));
    for(int k=1;k<=4;k++) {
        const double t=k*.25;
        if(t-.25>=free) break;
        const double now=over(Mix(from,to,t));
        if(now<0.) { free=std::min(free,t-.25+.25*was/(was-now)); break; }
        was=now;
    }
    return free;
}
}

double Swivel::Step(double left,double k,double most,double kick,double dt)
{
    // In small steps of its own, so that the frame rate makes no difference.
    const int parts=std::max(1,int(std::ceil(dt*120.-1e-6)));
    const double h=dt/parts,quick=Part(std::max(4.*k,12.),h);
    double moved=0.;
    for(int i=0;i<parts;i++) {
        const double want=std::clamp(k*(left-moved),-most,most);
        rate+=std::clamp((want-rate)*quick,-kick*h,kick*h);
        moved+=rate*h;
    }
    return moved;
}

void Pointer::Step(double goal,double most,double kick,double dt)
{
    if(dt<=0.) return;
    double own=Wrap(goal-aim)/dt; aim=goal;
    if(std::abs(own)>6.) own=0.;                 // it was put somewhere else
    const double left=Wrap(goal-at)-own*dt,catches=std::min(std::abs(left)/dt,std::sqrt(1.4*kick*std::abs(left)));
    vel+=std::clamp(std::clamp(own+(left<0.?-catches:catches),-most,most)-vel,-kick*dt,kick*dt);
    at=Wrap(at+vel*dt);
}

void Track::Step(double goal,double w,double dt)
{
    if(dt<=0.) return;
    const double q=std::exp(-w*dt),off=goal-(at+vel*dt);
    at+=vel*dt+off*(1.-q*q);
    vel+=off*(1.-q)*(1.-q)/dt;
}

void Track::Along(double goal,double w,double dt,double going,double glide)
{
    if(dt<=0.) return;
    const int parts=std::max(1,int(std::ceil(dt*120.-1e-6))); const double h=dt/parts,from=seen;
    // It goes along with his speed and with how that changes: whoever only runs after him hangs a metre and a half too high in every fall and as much too low in every bow.
    for(int i=1;i<=parts;i++) { const double wins=(going-lead)*9.; lead+=(going-lead)*Part(9.,h); vel+=std::clamp(w*w*(from+(goal-from)*i/parts-at)+2.*w*(lead-vel)+std::clamp(.8*wins,-50.,50.),vel>0.?-glide:-1.5*Heave,1.5*Heave)*h; at+=vel*h; }
    seen=goal;
}

void Track::Ease(double goal,double w,double slack,double dt,double going,double heave)
{
    if(dt<=0.) return;
    const int parts=std::max(1,int(std::ceil(dt*120.-1e-6)));
    const double h=dt/parts,own=(goal-seen)/dt,speed=going<1.e8?going:own;
    for(int i=1;i<=parts;i++) {
        const double off=Mix({seen,0.,0.},{goal,0.,0.},double(i)/parts).x-at;
        const double deep=std::max(0.,std::abs(off)/slack-.4),k=w*(1.+3.2*std::min(1.3,deep*deep));
        lead+=(speed-lead)*Part(w,h);
        // Only a really deep fall may ask for more: as much as it takes to stop in time. And it never comes in faster than
        // it can stop again, so it does not swing past.
        const double gap=lead-vel,brake=(k*off+2.*gap)*gap>0.?gap*gap/std::max(1.2,slack):0.;
        const double most=slack>99.?slack:std::max(heave,brake)+heave*4.*std::max(0.,std::abs(off)/slack-1.);
        const double come=std::sqrt(1.1*most*std::abs(off)),pull=std::clamp(2.*k*(lens::Keep(.5*k*off,come)+gap),-most,most);
        vel+=pull*h; at+=vel*h;
    }
    seen=goal;
}

void Chase::Adopt(const Point& eye,double toward,double tilt,double angle)
{
    adopted=true; adoptEye=eye; fov=angle;
    yaw=seen=Wrap(toward); pitch=std::clamp(tilt,-.9,.3); above=tilt-pitch;       // the rest goes along with the way there: cut off at once it was a jolt of 17 degrees for who looked up at the sky
    if(!walking) frame=yaw;                            // the keys he holds go on meaning what they meant
    turn.rate=nod.rate=lean.rate=0.; bend=0.;         // and what it stood aside at the last picture of its own is long ago
}

void Chase::Look(const Game& g,Control& c,const Hand& hand,double dt)
{
    // Beside a looping the picture stands still, far away: three seconds nobody turns it, or it would sweep right across the sky.
    Hand in=hand;
    if(!g.wens.oud && g.wagens.loop>=0. && g.framing.hold) { in=Hand{}; looks=0.; }
    const bool foot=g.active==Foot,aloft=g.Aloft();
    const Pose& p=g.Player();
    if(yaw!=seen) { frame=yaw; turn.rate=0.; }         // somebody turned him round
    // ---- The mouse. Nudging the table does nothing; once he really looks, all of it counts, also the first bit.
    double dx=0.,dy=0.;
    const bool still=std::abs(in.x)+std::abs(in.y)<.0015;
    quiet=still?quiet+dt:0.;
    if(!engaged) {
        const double fade=1.-Part(3.5,dt);
        nudgeX=nudgeX*fade+in.x; nudgeY=nudgeY*fade+in.y;
        if(std::hypot(nudgeX,nudgeY)>lens::Idle) { engaged=true; nudgeX-=in.x; nudgeY-=in.y; }
    } else if(quiet>.3) { engaged=false; nudgeX=nudgeY=0.; }
    if(engaged) {
        const double part=Part(14.,dt),x0=nudgeX*part,y0=nudgeY*part;
        nudgeX-=x0; nudgeY-=y0;
        dx=in.x+x0; dy=in.y+y0;
    }
    dx+=in.stickX; dy+=in.stickY;
    handX+=dx; handY+=dy;
    const bool looked=(engaged && !still) || in.stickX!=0. || in.stickY!=0.;
    pitched=looked?0.:pitched+dt;
    if(looked) looks=std::max(looks,g.Hauled()?4.:lens::Honour);
    yaw=Wrap(yaw+dx); frame=Wrap(frame+dx);
    // Never at his toes and never at the sky. In the air the mouse also says up or down, and that needs room.
    const double down=aloft || g.Swimming() || g.Sliding()?-1.05:g.blokken.loopt?-1.38:-.7,high=g.blokken.loopt?.95:aloft || g.Swimming() || g.Sliding() || g.Hauled()?.34:.2;
    if(dy!=0.) pitch=std::clamp(pitch+dy,std::min(down,pitch),std::max(high,pitch));

    // ---- A ride with the button held: it turns until it looks the same way. Only after he really pointed, and once it
    // is there the view follows the ride again as always. So the two never chase each other.
    if(foot || !in.hold || c.steer!=0.) aiming=false;
    else if(looked) aiming=true;
    if(aiming) {
        looks=std::max(looks,.4);
        const double off=Wrap(yaw-p.yaw),swing=turning;
        const double away=std::abs(off)<.012?0.:off;
        const bool back=p.speed<(c.brake>.1?-.25:-1.2);
        c.steer=lens::Keep(away*2.5-swing*.34,1.)*(back?-1.:1.);
        if(aloft && c.up==0.) {
            // Pointing up climbs and pointing down sinks, never fast enough to crash by itself.
            const double rise=pitch+(g.Hovering()?.33:.29);
            if(std::abs(rise)>.11) c.up=std::clamp((rise-(rise>0.?.11:-.11))/.28,-.75,1.);
        }
        if(!aloft && std::abs(off)<.05 && std::abs(swing)<.12 && quiet>.35) { aiming=false; looks=0.; }
    }

    // ---- The wheel brings it closer or further, for a while.
    if(in.wheel) { zoom=std::clamp(zoom*std::pow(.88,double(in.wheel)),.7,1.6); wheeled=0.; }
    else if((wheeled+=dt)>14.) zoom+=(1.-zoom)*Part(.6,dt);

    // ---- The keys. What he pressed keeps its meaning for as long as he holds it, however the view comes round meanwhile:
    // left is a straight walk to what was on his left, back is a straight walk back. Forward and aside together is a bend.
    c.viewYaw=yaw;
    c.viewPitch=g.werf.on==Werf::Cannon || g.werf.on==Werf::Beam?pitch:0.;
    if(g.heldpak.pak!=held::Pak::Geen && foot) c.viewPitch=pitch;                          // his suit goes and throws where he looks
    if(g.space.trip==Spaceport::Floating) { const double rise=pitch+.26; c.viewPitch=std::abs(rise)<.10?0.:std::clamp((rise-(rise>0.?.10:-.10))*1.25,-1.3,1.3); }        // up there forward is where he looks
    const double ahead=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.),push=std::hypot(ahead,c.steer);
    if(!foot || g.space.Busy() || g.fair.Busy() || g.dinos.Busy() || g.dieren.Busy() || g.werf.Busy() || g.dorp.Busy() || g.tocht.Busy() || g.regie.Busy() || g.pencil.Busy() || g.Sliding()) { walking=false; seen=yaw; return; }
    if(push<=.04) {
        released+=dt; pressed=flutter=0.;
        if(released>.12) { walking=false; frame=yaw; }
        seen=yaw;
        return;
    }
    const double a=std::atan2(c.steer,ahead);
    const int count=int(c.go>.04)+int(c.brake>.04)+int(std::abs(c.steer)>.04);
    if(!walking) { walking=true; frame=yaw; key=a; keys=count; flutter=0.; if(std::abs(a)>2.2) drive=0.; }
    else if(const double d=std::abs(Wrap(a-key)); d>.2) {
        // Two fingers never let go at the same moment: that is not yet another direction.
        if(count<keys && flutter<.07) flutter+=dt;
        else {
            frame=Wrap(frame+Wrap(yaw-frame)*std::min(1.,d/.35));
            if(std::abs(a)>2.2 && std::abs(key)<=2.2) drive=0.;
            key=a; keys=count; flutter=0.;
        }
    } else { flutter=0.; keys=count; }
    released=0.; pressed+=dt;
    if(std::abs(key)<lens::Pi*.5 && looks<=0.) frame=Wrap(frame+lens::Curve*std::sin(2.*key)*std::min(1.,push)*dt);
    frame=Wrap(frame+g.winding*dt);                    // round the tower with the stair: forward stays forward
    c.viewYaw=flutter>0.?Wrap(frame+key-a):frame;
    seen=yaw;
}

Point Chase::Swing(const Game& g,const Boom& b,bool snap,double dt)
{
    const auto glide=[&](double& value,double goal,double rate) { value+=(goal-value)*(snap?1.:Part(rate,dt)); };
    if(snap) { lift=crane=armRate=0.; bow.rate=0.; heap.Set(0.); }
    const bool foot=b.halfL<1.,slow=!foot && std::hypot(x.vel,y.vel)<9. && g.KindOf(g.active)==Kind::Car;
    const Point right{-std::sin(yaw),std::cos(yaw),0.};
    // A step aside first, as far as there is room. From there the boom runs straight back.
    const Point high=b.focus+Point{0.,0.,b.height},aside=right*b.side;
    glide(shoulder,foot?Walls(g,high,high+aside,.2):1.,5.);
    const Point pivot=high+aside*shoulder;
    // Along a wall, through a door or in a corner there is often more room a little to one side. The lens swings that way,
    // so that it stays in the room with him. The less far the better, and it does not change its mind for nothing.
    // A small thing (a statue, a stall, a chair) may stand between them for a moment, not for longer: then the lens goes round it, and it
    // only comes back when the straight way is free again.
    const Point chest{x.at,y.at,z.at+.9};
    const auto small=[&](double turned) {
        const Point d=pivot+Along(yaw+turned,pitch-crane)*-(b.range*arm)-chest;
        bool hides=false;
        g.crash.Walls(g.walls).Near(chest.x+d.x*.5,chest.y+d.y*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+.1,[&](int i) {
            const Block& w=g.walls[i]; hides|=w.firm && !w.goes && !Post(w) && Touch(w,chest,d,.05)<.97 && !Loose(g,i);
        });
        return hides;
    };
    if(foot && held<=0. && !b.straight) {
        hid=small(bend)?std::min(1.,hid+dt):std::max(0.,hid-dt);
        // Who stands still behind a bar will not come out from behind it by himself: then sooner.
        if(hid>(std::hypot(x.vel,y.vel)<.5?.15:.25)) detour=true; else if(detour && hid<=0. && !small(0.)) detour=false;
    } else { hid=0.; detour=false; }
    if(snap) { hid=0.; detour=foot && held<=0. && small(0.); }
    if((foot || slow) && held<=0. && !b.straight) {
        pillars.clear();
        g.crash.Walls(g.walls).Near(pivot.x,pivot.y,b.range+.2,[&](int i) { const Block& w=g.walls[i]; if(!w.firm && Post(w) && (w.halfX>=lens::Thin || w.halfY>=lens::Thin) && w.low<pivot.z && w.top>pivot.z) pillars.push_back(&w); });
        double best=1.e9,to=0.;
        for(int i=-5;i<=5;i++) {
            const double turned=b.beside+i*.17,flat=b.range*.97;
            const Point q=pivot+Point{-std::cos(yaw+turned)*flat,-std::sin(yaw+turned)*flat,.12*flat};
            double open=Walls(g,pivot,q,.34);
            for(const Crate& c:around) if(c.parked) open=std::min(open,Touch(c,pivot,q-pivot,.3));
            double cost=(1.-open)*flat+(foot?.8:2.2)*std::abs(turned-b.beside)+.5*std::abs(turned-bend);
            for(const Block* post:pillars) if(Touch(*post,pivot,q-pivot,.12)<.97) { cost+=.9; break; }
            if(detour && small(turned)) cost+=1.6;
            if(cost<best-1e-6) { best=cost; to=turned; }
        }
        if(snap) { bend=to; lean.rate=0.; } else bend+=lean.Step(to-bend,3.2,.95,5.5,dt);
    } else if(bend!=0. || lean.rate!=0.) { bend=snap?0.:bend+lean.Step(-bend,3.2,.95,5.5,dt); if(snap) lean.rate=0.; }
    const auto back=[&](double steep) { return Along(yaw+bend,pitch-steep)*-1.; };
    const double most=.45*b.range+.6;

    // A hillside right behind him leaves no room: look down over him instead.
    const double margin=crane>.02?1.15:1.,apart=std::min(.6,.2+.15*b.halfL);
    const auto clear=[&](const Point& way) {
        // From a point in or beside the body: how far back until the lens is clear of it.
        const Point q=pivot-b.focus;
        const double cs=std::cos(b.heading),sn=std::sin(b.heading);
        const double at[3]={q.x*cs+q.y*sn,q.y*cs-q.x*sn,q.z},go[3]={way.x*cs+way.y*sn,way.y*cs-way.x*sn,way.z},half[3]={b.halfL+apart,b.halfW+apart,b.top+apart};
        double out=1.e9;
        for(int i=0;i<3;i++) {
            if(i<2?std::abs(at[i])>=half[i]:at[i]>=half[i]) return 0.;
            if(std::abs(go[i])<1e-6 || (i==2 && go[i]<0.)) continue;
            out=std::min(out,((go[i]>0.?half[i]:-half[i])-at[i])/go[i]);
        }
        return out;
    };
    const auto spare=[&](double steep) {
        const Point way=back(steep);
        Point to=pivot+way*b.range;
        to.z+=lift;
        const double shape=b.halfL>1.?std::min(.68*b.range,b.halfL*1.65+b.halfW):0.;
        return Land(g,pivot,to,b.water,most)*b.range-std::max(clear(way)*margin+.1,shape);
    };
    double goal=0.;
    if(spare(0.)<0.) {
        const double limit=std::max(0.,pitch+1.1);
        double best=-1.e9;
        for(double c=.16;c<limit+.16;c+=.16) {
            const double at=std::min(c,limit),left=spare(at);
            if(left>=0.) { goal=at; break; }
            if(left>best) { best=left; goal=at; }
        }
    }
    // On a steep slope it knows how the land runs: it rises before the lens swings in over the hill, not once it is in it. A cliff is not a
    // slope: that is left to what is above here.
    if(foot && hillside>.2) {
        double need=0.;
        for(int k=0;k<4;k++) {
            // Where it is, and on the way to where it is going.
            const double soon=.2*k,way=yaw+bend+lens::Keep(bound,1.5)*k/3.,cs=std::cos(way),sn=std::sin(way);
            for(const double part:{.35,.62,.9}) {
                const double far=part*b.range,up=Soil(g,{pivot.x+x.vel*soon-cs*far,pivot.y+y.vel*soon-sn*far,pivot.z},-1.e9)+Clear-pivot.z-z.vel*soon;
                if(up<2.1*far) need=std::max(need,std::atan2(up,far));
            }
        }
        goal=std::max(goal,std::min(need,1.05)+pitch);
    }
    if(snap) crane=goal; else crane=std::max(0.,crane+bow.Step(goal-crane,goal>crane?4.5:2.2,foot && hillside>.2?Mix(1.,std::clamp(.69-std::max(0.,goal>crane?-nod.rate:nod.rate),.21,.6),Soft(.3,.7,arm)):b.straight?std::clamp(.42-std::abs(nod.rate),.1,.36):.6,NodKick,dt));      // with the nodding itself never too fast

    Point eye=pivot+back(crane)*b.range;
    double rise=0.,least=0.;
    const double land=Land(g,pivot,eye,b.water,most,&rise,&least);
    // In a suit he comes down in the middle of a road, and what drives there stops for him: right before the lens. Then it looks over that, once it stands there.
    if(b.suit) {
        const Point knee{x.at,y.at,z.at+.6},d=eye-knee;
        double need=0.;
        for(const Crate& c:around) if(const double t=Touch(c,knee,d,.1); t<1.) need=std::max(need,(c.z+c.high+.2-knee.z-d.z*t)/std::max(.22,t));
        queued=std::clamp(queued+(need>0.?dt:-dt),0.,1.);
        const double wish=queued>.4?std::min(need>0.?need:kerb,2.):0.;
        kerb=snap?0.:Approach(kerb,wish,dt*1.4);
    } else kerb=queued=0.;
    const double higher=std::max({rise,least,kerb});
    if(snap) heap.Set(higher); else heap.Ease(higher,higher>heap.at?9.:3.,1.5,dt,lens::Keep((higher-heap.seen)/dt,8.));
    lift=std::max(0.,heap.at);
    eye.z+=lift;

    // In a room it comes as close as the room asks, but slowly: until it is there it looks through the wall.
    const double hard=Land(g,pivot,eye,b.water,most);
    double soft=std::min(hard,land);
    if(foot) {
        double behind=Walls(g,pivot,eye,.3);
        const Point d=eye-pivot;
        for(double beside:{-.3,.3}) {
            const double cs=std::cos(beside),sn=std::sin(beside),free=Walls(g,pivot,pivot+Point{d.x*cs-d.y*sn,d.x*sn+d.y*cs,d.z},Skin);
            behind=std::min(behind,1.+(free-1.)*(1.-std::abs(beside)/.6));
        }
        soft=std::min(soft,std::max(std::min(.9,lens::Near/b.range),behind));
    } else soft=std::min(soft,std::max(std::min(.9,(b.halfL+1.6)/b.range),Walls(g,pivot,eye,.3)));
    if(g.Lifting() && !g.chutes[g.riding].called) soft=1.;       // the floors come by, and it looks through all of them
    if(snap) arm=soft;
    else {
        // It gathers speed and slows down again, a few metres a second at the most. For the land itself it hurries.
        const bool hill=hard<soft+.001 && hard<arm;
        const double fastest=(hill?11.:b.straight?6.5:2.6)/b.range,want=std::clamp((soft-arm)*(hill?9.:soft<arm?(b.straight?6.:4.):1.6),-fastest,(b.straight?.24:.6)*fastest);      // straight: in a suit he is round a corner before it would have looked
        armRate+=(want-armRate)*Part(hill?14.:9.,dt);
        arm=std::clamp(arm+armRate*dt,.05,1.);
    }
    return Mix(pivot,eye,arm);
}

// Where the picture may begin. Two reasons to begin it further away than right at the lens: something stands between him and
// the lens, and out of doors there is always a branch, a lamp post or a car passing by close to it.
double Chase::Through(const Game& g,const Point& eye,const Point& him,double tall,double body,double angle,double aspect,bool snap,double dt)
{
    const double at=yaw+share*bend,tilt=pitch-crane-dip;
    const Point way=Along(at,tilt),right{-std::sin(at),std::cos(at),0.},up{-way.z*std::cos(at),-way.z*std::sin(at),std::cos(tilt)};
    // How far away he is: the middle of him, and what of him is nearest. The picture never begins behind that middle.
    const double middle=lens::Dot(him+Point{0.,0.,tall*.6}-eye,way),far=std::max(.1,middle-.4*tall*std::abs(way.z)-body);
    const double most=std::max(.1,middle-(g.active==Foot?.18:.3));
    double need=0.;
    int shut=0;
    for(const double part:{.95,.7,.4,.2}) {
        // Behind a kitchen counter his head still shows, and behind a low wall the roof: that is no reason. Of a ride that does
        // stand behind something the low side counts too: the picture begins on a slant.
        if(part<(g.active==Foot?.9:.5) && (!shut || (g.active==Foot && part<.5))) continue;
        const Point q=him+Point{0.,0.,tall*part};
        const double free=lens::Between(g,q,eye,part>.9,body+.6);
        if(free<.998) { need=std::max(need,lens::Dot(Mix(q,eye,free)-eye,way)+Gap); ++shut; }
    }
    if(g.Lifting() && !g.chutes[g.riding].called) need=std::max(need,far-.35);     // the floors go by behind him
    need=std::min(need,most);                          // rather a bit of his own tail away than a wall before him
    // Past the wall, but where exactly? There, where it cuts the least of other walls and of the floor in half.
    const double high=High(angle),wide=high*aspect;
    if(need>.12 && most>need+.05 && !g.Lifting()) {
        const Point mid=eye+way*most;
        std::array<int,48> near; size_t many=0;
        g.crash.Walls(g.walls).Near(mid.x,mid.y,most*(1.+wide),[&](int i) { if(many<near.size() && !Small(g.walls[i]) && !Post(g.walls[i]) && !Loose(g,i)) near[many++]=i; });
        double best=1.e9,to=need;
        for(int k=0;k<=6;k++) {
            const double at0=need+(most-need)*k/6.;
            int cut=0;
            for(int i=-4;i<=4;i++) for(int j=-2;j<=2;j++) {
                const Point q=eye+(way+right*(i*.25*wide)+up*(j*.5*high))*at0;
                bool in=q.z<him.z-.04;
                for(size_t n=0;n<many && !in;n++) in=Within(g.walls[size_t(near[n])],q,.2);
                cut+=in;
            }
            const double cost=cut+.6*k/6.+2.*std::min(1.,std::abs(at0-seeThrough));
            if(cost<best) { best=cost; to=at0; }
        }
        need=to;
    }
    if(snap) { seeThrough=need; clipHold=0.; }
    else if(need>seeThrough) { seeThrough+=(need-seeThrough)*Part(30.,dt); clipHold=.15; }
    else if((clipHold-=dt)<=0.) { clipHold=0.; seeThrough+=(need-seeThrough)*Part(20.,dt); }    // it never slides slowly through a wall
    // As far as nothing big and no ground is cut at the edges of the picture.
    double first=1.;
    const bool under=g.Swimming() || g.Submerged();
    const double water=under?-1.e9:wet>-1.e8?std::max(0.,std::max(wet,g.Water(eye.x,eye.y)))+.2:0.;
    if(under) first=0.;
    else for(const auto& [u,v]:{std::pair{-1.,-1.},{0.,-1.},{1.,-1.},{-1.,0.},{1.,0.},{-1.,1.},{0.,1.},{1.,1.},{-.5,-.4},{.5,-.4},{-.5,.2},{.5,.2}})
        first=std::min(first,lens::Edge(g,around,eye,eye+(way+right*(u*wide)+up*(v*high))*far,water));
    // Pressed in by a house behind it the lens is close to the front, and the little trees and flower boxes there belong to the house: IslandVeil.cpp
    // cannot hide those. So it looks a bit further, past the plants; never into his own tail.
    const double brow=g.active==Foot?lens::Brow:std::max(lens::Brow,std::min(Mix(lens::Leaf,lens::Brow,Soft(.9,1.,arm)),far-.4));
    const double open=std::clamp(first*far-.15,.1,brow);
    if(snap) fore=open;
    else fore+=open<fore?(open-fore)*Part(12.,dt):std::min((open-fore)*Part(3.,dt),3.*dt);
    return std::max({.1,std::min(seeThrough,most),std::min(fore,far)});
}

Pane Picture(const Lens& lens,double aspect)
{
    Pane s;
    s.eye=lens.eye; s.way=Along(lens.yaw,lens.pitch); s.right={-std::sin(lens.yaw),std::cos(lens.yaw),0.};
    s.up={-s.way.z*std::cos(lens.yaw),-s.way.z*std::sin(lens.yaw),std::cos(lens.pitch)};
    s.high=High(lens.fov); s.wide=s.high*aspect; s.clip=lens.clip;
    return s;
}

bool Cuts(const Pane& s,const Point& half,double slack)
{
    const Point fat{half.x+slack,half.y+slack,half.z+slack};
    const double far=2.*s.clip+1.;
    if(std::abs(s.eye.x)>fat.x+far || std::abs(s.eye.y)>fat.y+far || std::abs(s.eye.z)>fat.z+far) return false;
    for(int i=0;i<=8;i++) for(int j=0;j<=4;j++)
        if(Crosses(s.eye,s.way+s.right*((i*.25-1.)*s.wide)+s.up*((j*.5-1.)*s.high),fat,0.,s.clip+.12)) return true;
    return false;
}

bool Behind(const Point& eye,const Point* at,int count,const Point& half)
{
    for(int i=0;i<count;i++) if(!Crosses(eye,at[i]-eye,half,0.,1.)) return false;
    return count>0;
}

void Whole(const Point& feet,const Point& right,Point (&at)[Spots])
{
    int n=0;
    for(const double up:{.35,.9,1.46}) for(const double aside:{-.2,.2}) at[n++]=feet+Point{0.,0.,up}+right*aside;
}

bool Hiding::Step(bool cut,bool behind,bool parked,double dt)
{
    covered=behind?std::min(2.,covered+dt):std::max(0.,covered-3.*dt);
    if(cut || covered>(parked?.45:1.6)) wait=.3; else wait-=dt;
    return wait>0.;
}

void Watch(const Game& g,Framing& f,const Point* at,int count,double toward,double tilt,double least)
{
    const double high=High(76.),wide=high*1.7778;
    double best=1.e9;
    for(int i=-8;i<=8;i++) {
        const double yaw=toward+i*.16;
        const Point way=Along(yaw,tilt),right{-std::sin(yaw),std::cos(yaw),0.},up{-way.z*std::cos(yaw),-way.z*std::sin(yaw),std::cos(tilt)};
        // As near as it can be with everything in the calm part: the buttons are below that, and the card with the job above it.
        Point mid; double away=least;
        for(int n=0;n<count;n++) mid=mid+at[n]*(1./count);
        for(int round=0;round<6;round++) {
            double l=1.e9,r=-1.e9,lo=1.e9,hi=-1.e9,need=least;
            for(int n=0;n<count;n++) {
                const Point d=at[n]-mid;
                const double a=lens::Dot(d,right),b=lens::Dot(d,up),deep=lens::Dot(d,way);
                need=std::max({need,std::abs(a)/(Calm*wide)-deep,(b>0.?b/(.56*high):-b/(.5*high))-deep});
                const double depth=std::max(2.,away+deep);
                l=std::min(l,a/depth); r=std::max(r,a/depth); lo=std::min(lo,b/depth); hi=std::max(hi,b/depth);
            }
            away=need;
            mid=mid+right*((l+r)*.5*away)+up*(((lo+.5*high)+(hi-.56*high))*.5*away);
        }
        const Point eye=mid+way*-away;
        double cost=.8*std::abs(i*.16)+.03*away;
        if(g.Obstructed(eye.x,eye.y,eye.z,.6,.6) || eye.z<Soil(g,eye)+.8) cost+=2.5;
        for(int n=0;n<count;n++) {
            if(lens::Between(g,at[n]+Point{0.,0.,.3},eye,true,0.)<.998) cost+=1.;
            if(!n) continue;
            // Right behind his own ride, or right in front of it.
            const auto seen=[&](const Point& q) { const Point d=q-eye; const double deep=std::max(1.,lens::Dot(d,way)); return Point{lens::Dot(d,right)/(deep*wide),lens::Dot(d,up)/(deep*high),0.}; };
            const Point a=seen(at[0]),b=seen(at[n]);
            cost+=1.1*(1.-Soft(.1,.34,std::abs(a.x-b.x)));
        }
        if(cost<best) { best=cost; f.hold=true; f.x=mid.x; f.y=mid.y; f.z=mid.z; f.yaw=Wrap(yaw); f.tilt=tilt; f.away=away; }
    }
}

bool Shows(const Framing& f,const Point* at,int count)
{
    const double high=High(76.),wide=high*1.7778;
    const Point way=Along(f.yaw,f.tilt),right{-std::sin(f.yaw),std::cos(f.yaw),0.},up{-way.z*std::cos(f.yaw),-way.z*std::sin(f.yaw),std::cos(f.tilt)};
    for(int n=0;n<count;n++) {
        const Point d=at[n]-Point{f.x,f.y,f.z};
        const double deep=std::max(1.,f.away+lens::Dot(d,way)),b=lens::Dot(d,up);
        if(std::abs(lens::Dot(d,right))>.76*wide*deep || b>.7*high*deep || b<-.64*high*deep) return false;
    }
    return true;
}

bool Follows(const Framing& f,const Point& eye,const Point& he,double size)
{
    const Point d=he-eye;
    const double high=High(LoopLens),wide=high*1.7778,yaw=f.yaw,tilt=f.tilt+LoopEyes*(std::atan2(d.z,std::hypot(d.x,d.y))-f.tilt);
    const Point way=Along(yaw,tilt),right{-std::sin(yaw),std::cos(yaw),0.},up{-way.z*std::cos(yaw),-way.z*std::sin(yaw),std::cos(tilt)};
    const double deep=lens::Dot(d,way);
    return deep>2.*size && std::abs(lens::Dot(d,right))+size<.8*wide*deep && std::abs(lens::Dot(d,up))+.5*size<.72*high*deep;
}

Lens Chase::Follow(const Game& g,const Scene& scene,double dt)
{
    Grottoes=!g.wens.oud;
    const Pose& p=g.Player();
    const Motion& m=g.motion;
    const Model& type=g.Ride();
    const Kind family=g.KindOf(g.active);
    const bool foot=family==Kind::Walk,hover=family==Kind::Heli,flying=family==Kind::Plane || hover,boat=family==Kind::Boat,car=family==Kind::Car;
    const held::Lens pak=foot?g.heldpak.Kijkt(g):held::Lens{};                         // his suit moves him, and says how it is seen best (IslandHeld.h)
    const bool inpak=foot && g.heldpak.pak!=held::Pak::Geen;                             // he wears one, also while he swims or walks
    const bool falling=foot && (g.chute || g.skydive || pak.on),swims=g.Swimming(),aboard=g.Hauled() && !pak.on;
    const bool lifted=g.Lifting() && !g.chutes[g.riding].called,slides=g.Sliding() && !g.chutes[g.riding].called;
    const bool open=car && !std::strcmp(type.id,"Dinojeep");      // a round trip to look about: from further back and over the roof, or its spare wheel hides the animals
    const bool tall=car && (type.wheel>.45 || open);
    const bool below=swims || g.Submerged();         // the lens may go under water
    const double depth=g.Under(),speed=std::abs(p.speed),fast=Soft(0.,67.,speed),rush=std::max(g.boost,g.padBoost>0.?1.:0.);
    // Long rides need the camera further back: a bus, a ferry, an airliner.
    const double bulk=foot?1.:std::clamp(std::max(type.length/(flying?7.6:boat?7.2:4.9),type.width/(flying?12.5:2.4)),open?1.12:.82,5.2);
    const wagen::Lens* const perch=foot || !type.wagen?nullptr:g.blokken.rit.Oog(type.id);       // a tall ride of round six: from there he sees the road over it

    const bool loops=!g.wens.oud && g.wagens.loop>=0.;
    const Point here{p.x,p.y,p.z};
    const Point before=was; was=last;
    const bool swap=g.active!=ride;
    const double gone=Long(here-spot);
    const bool cut=scene.cut || dt<=0. || fresh || (swap?gone>(foot?range+14.:3.*range+40.):!scene.snap && !aboard && gone>6.+2.5*(speed+std::abs(p.vz))*dt);
    const bool snap=cut || scene.snap;
    spot=here; ride=g.active; fresh=false;
    const auto filter=[&](double& value,double goal,double rate) { value+=(goal-value)*(cut?1.:Part(rate,dt)); };
    const auto settle=[&](double& value,double goal,double rate) { value+=(goal-value)*(cut || swap?1.:Part(rate,dt)); };
    if(cut) { turn.rate=nod.rate=0.; looks=scene.snap?looks:0.; ease=1.; carried=1.; adopted=false; tumbled=9.; drive=0.; turning=0.; hauls=0.; if(!scene.snap) yaw=frame=p.yaw; }
    if(yaw!=seen && !cut) { frame=yaw; turn.rate=0.; }
    // How fast he turns himself.
    if(!cut && !swap) turning+=(std::clamp(Wrap(p.yaw-wasYaw)/dt,-12.,12.)-turning)*Part(14.,dt); else turning=0.;
    wasYaw=p.yaw;

    // ---- Where he is. A bump, a kerb, a hop or a crash moves him; the camera only follows where he goes.
    // Also when it takes over from another camera: he may be put down metres from his seat. What it trailed behind him then it made up in the very next picture, at 17 metres a second.
    if(cut || swap || adopted) {
        const double vx=p.speed*std::cos(p.yaw),vy=p.speed*std::sin(p.yaw);
        x.Set(p.x,vx); y.Set(p.y,vy); z.Set(p.z,p.vz);
    } else if(g.Swinging() && !g.OnVine()) {
        // The swing goes to and fro through a picture that hardly moves.
        const Waypoint& bar=g.chutes[g.riding].line[1];
        x.Step(bar.x+(p.x-bar.x)*.2,7.,dt); y.Step(bar.y+(p.y-bar.y)*.2,7.,dt); z.Ease(bar.z-1.8,5.,1.5,dt);
    } else if(aboard || g.riding>=0) {
        x.Set(p.x,(p.x-x.at)/dt); y.Set(p.y,(p.y-y.at)/dt); z.Ease(p.z,11.,1.5,dt);
    } else {
        x.Step(p.x,foot?22.:13.,dt); y.Step(p.y,foot?22.:13.,dt);
        const double wide=foot?.5:.9*std::max(1.,bulk*.8),high=pak.on?1.7:foot?1.15:boat?1.5:flying?2.2:1.7*std::max(1.,bulk*.8);
        // He is falling and the ground is near: it already slows down, instead of stopping dead with him.
        // (In a looping the picture does not go up with it: it comes to stand still beside it, IslandWagens.cpp.)
        const double pz=loops?g.wagens.loopZ:p.z;
        double going=(pz-z.seen)/dt;
        if(going<-4. && g.airborne && !(pak.on && pak.vangt)) { const double ahead=pak.on?.55:.4,floor=std::max(g.Floor(p.x+x.vel*ahead,p.y+y.vel*ahead,p.z),-1.); going=std::min(0.,std::max(p.z+going*ahead,floor)-p.z)/ahead; }
        // A hop hardly moves the picture, unless the lens is so close behind him that he would jump out of it.
        const double hop=3.6*std::clamp(std::pow(4.2/std::max(1.2,range*arm),1.6),1.,4.5);
        if(pak.on) { if(!waspak) z.lead=z.vel; z.Along(p.z,pak.traag*std::clamp(4.2/std::max(1.2,range*arm),1.,2.),dt,going,42.+63.*std::clamp((4.-range*arm)/2.,0.,1.)); }
        else z.Ease(pz,below?3.2:foot?(g.airborne && !falling?hop:std::max(7.,hop)):boat?1.6:flying?7.:g.airborne?7.:5.2,high,dt,going);
        waspak=pak.on;
        x.at=std::clamp(x.at,p.x-wide,p.x+wide); y.at=std::clamp(y.at,p.y-wide,p.y+wide); z.at=std::clamp(z.at,pz-5.*high,pz+5.*high);
    }
    const double pace=std::hypot(x.vel,y.vel);
    filter(climb,std::atan2(z.vel,std::max(foot?2.5:8.,pace)),foot?3.:5.);

    // How steep the land is that he walks on; a floor, a wall or a bridge over it is no land.
    double slope=0.;
    if(foot && !falling && !swims && !aboard && !lifted && Soil(g,here,-1.e9)>p.z-(g.airborne?5.:1.2)) {
        const double r=2.5;
        slope=std::min(1.6,std::hypot(Soil(g,{p.x+r,p.y,p.z},-1.e9)-Soil(g,{p.x-r,p.y,p.z},-1.e9),Soil(g,{p.x,p.y+r,p.z},-1.e9)-Soil(g,{p.x,p.y-r,p.z},-1.e9))/(2.*r));
    }
    filter(hillside,slope,5.);

    // ---- Which way it looks.
    const bool push=std::hypot(std::clamp(given.go,0.,1.)-std::clamp(given.brake,0.,1.),given.steer)>.3;
    const bool ijs=foot && g.blokken.Glijdt();
    const bool going=foot?push || falling || ijs:speed>1.2 || push;
    if(going || aboard || g.framing.hold) looks=std::max(0.,looks-dt);
    ease=looks>0.?0.:std::min(1.,ease+dt/.55);
    const double follow=Soft(0.,1.,ease);
    double goalYaw=yaw,k=0.,most=TurnMost;
    if(foot) {
        // He walks off sideways or towards the lens: it comes round behind him. While he stands or only turns on the spot it waits.
        const double behind=std::abs(Wrap(p.yaw-yaw));
        drive=push?std::min(1.,drive+dt/(behind>2.2?.42:.2)):std::max(0.,drive-dt/.12);
        if(g.Sliding()) { goalYaw=p.yaw; k=3.; }
        else if(ijs) { goalYaw=p.yaw; k=2.5; most=1.9; }                 // the slide on the island of blocks winds down the mountain: it comes along with him, slower than its bends
        else if(aboard) {
            // Along with the train round the bends, and back to the front after he looked around.
            const double rail=g.rail.aboard>=0?RailAt(g.rail.trains[size_t(g.rail.aboard)].s-g.rail.seat).yaw:p.yaw;
            // But he grabs a rope or a ladder and lets go of it from one picture to the next: the view gathers that speed, it does not have it at once.
            const double bends=dt>0. && railYaw<1.e8 && std::abs(Wrap(rail-railYaw))<.2?Wrap(rail-railYaw)/dt:0.;
            if(railYaw<1.e8) hauls+=lens::Keep(bends-hauls,.5*TurnKick*dt); else hauls=0.;
            yaw=Wrap(yaw+hauls*dt);
            railYaw=rail; goalYaw=rail; k=.7; most=.5;
        } else if(pak.on) { goalYaw=pak.yaw; k=pak.volgt; most=pak.meest; }
        else if(falling) { goalYaw=p.yaw; k=1.6; most=1.1; }
        else if(g.hoist<=0.) { goalYaw=p.yaw; k=(swims?2.6:3.3)*Soft(0.,1.,drive); }
        if(!aboard) { railYaw=1.e9; turn.rate+=hauls; hauls=0.; }
    } else {
        // His ride spins or rolls over: it tumbles, the picture does not.
        const bool wild=car && (g.flip || std::abs(turning)>3.4 || std::abs(Wrap(p.bank))>.8);
        tumbled=wild?0.:tumbled+dt;
        if(wild) { goalYaw=pace>5.?std::atan2(y.vel,x.vel):yaw; k=1.2; if(std::abs(Wrap(goalYaw-yaw))>1.6) k=0.; }
        else {
            // Almost at a standstill, against a wall, the way it slides says nothing.
            goalYaw=p.yaw-(car && p.speed>0.?m.slip*.7*Soft(3.,10.,speed):0.)+(car?lens::Keep(turning*.1,.2):0.);
            k=(car?4.2:boat?2.6:2.9)*(.25+.75*Soft(.2,1.2,tumbled));
        }
        // A ferry that swings clear of a rock on the spot does not whirl the lens round on its fifty metres of boom.
        if(!car) most=std::min(TurnMost,std::max(36./std::max(1.,range),1.3*type.drive.agility+.1));
    }
    // What is asked for somewhere else (he jumped across the map in the middle of it) does not count any more.
    Framing ask=g.framing;
    if((ask.share>0. || ask.hold) && std::hypot(ask.x-p.x,ask.y-p.y)>(foot?25.:loops?130.:60.)) ask=Framing{};
    // He goes round on rails, or works with an arm: the picture comes to stand still beside that, and lets go of it again.
    const double stood=held;
    held=cut?double(ask.hold):Approach(held,ask.hold?1.:0.,dt/(ask.hold?1.15:.95));
    if(ask.hold) {
        Track* const spots[3]={&stillX,&stillY,&stillZ};
        const double to[3]={ask.x,ask.y,ask.z};
        for(int i=0;i<3;i++) if(stood<=0.) spots[i]->Set(to[i]); else spots[i]->Ease(to[i],1.8,1.e3,dt,0.);
        if(stood<=0.) stillFar.Set(ask.away); else stillFar.Ease(ask.away,1.8,1.e3,dt,0.);
        goalYaw=ask.yaw; k=2.6; most=TurnMost;
    }
    if(held>0.) most=std::min(most,95.*Degree);        // on the way there and back calmer than round a corner
    if(foot) most*=1.-.25*Soft(.35,.9,hillside);       // round him on a steep slope goes up and down as well
    const double calm=Soft(0.,1.,held);
    if(ask.share>.01 && !ask.hold) {
        // Something is being built or lifted there: the view turns so that it is ahead of him rather than behind the lens.
        const double off=Wrap(std::atan2(ask.y-p.y,ask.x-p.x)-(k>0.?goalYaw:yaw));
        if(std::hypot(ask.x-p.x,ask.y-p.y)>1. && !(foot && push)) {
            const double extra=off-lens::Keep(off,.75);
            goalYaw=Wrap((k>0.?goalYaw:yaw)+extra*std::min(1.,ask.share*1.4)); k=std::max(k,1.4); 
        }
    }
    if(wishing>0.) { wishing-=dt; goalYaw=wish; k=2.4; }
    // While it still comes flying from far it keeps looking at him; after that it comes round.
    const double flown=carried<1. && Long(carry)>8.?Soft(.45,.95,carried):1.;
    bound=k*follow*flown>.5?Wrap(goalYaw-yaw):0.;
    if(!cut) yaw=Wrap(yaw+turn.Step(Wrap(goalYaw-yaw),k*follow*flown,std::max(pak.on?.2:.8,most-share*std::abs(lean.rate)),pak.on?pak.ruk:TurnKick*(flying && held>0.?.45:1.),dt));
    if(foot && !walking) frame=yaw;
    seen=yaw;

    // ---- How far down it looks.
    double crest=0.;
    if(car && !g.airborne && climb<.06 && pace>2.) {
        // Downhill it looks over the roof at the road below, and over the top of a bridge before he is there.
        const double nx=x.vel/pace,ny=y.vel/pace;
        double at=p.z;
        for(double run=7.5;run<31.;run+=7.5) {
            const double next=g.Floor(p.x+run*nx,p.y+run*ny,at+.6);
            if(at-next>2.2) { crest=0.; break; }               // a ledge or a quay is no road
            crest=std::max(crest,(p.z-next)/run+climb); at=next;
        }
        crest*=1.-Soft(0.,.06,climb);
    }
    const double grade=car?climb:0.;
    const double plain=flying?(g.airborne?(hover?-.33:-.29):-.235):
        lifted?-.2:g.Sliding()?(p.pitch<-1.3?-.5:std::clamp(p.pitch*.75-.2,-1.,.1)):swims?(depth>.35?std::clamp(p.pitch*.6,-.4,.4)-.1:-.21):
        pak.on?pak.pitch:foot?(g.skydive?-.78:g.chute?-.46:-.165-.035*roof+std::clamp(climb*.5,-.28,.16)):boat?(perch?-perch->Down():-.165):
        (perch?-perch->Down():-.131)+.026*fast+grade*(g.airborne?.12:.32)-(g.airborne?0.:std::min(.15,.7*std::max(0.,crest-grade-.03)+1.1*crest))-.09*reverse;
    const double steep=std::clamp(ask.pitch,-.2,.9);
    framedPitch+=(steep-framedPitch)*(cut?1.:Part(2.2,dt));
    // When he leaves the middle of the picture upwards or downwards (the foot of a ramp, a deep hop) it looks after him.
    const double off=loops?0.:p.z-z.at,lost=off-lens::Keep(off,.3*bulk);
    const double goalPitch=Mix(plain-framedPitch+(foot || cut?0.:.85*std::atan2(lost,std::max(3.,range))),ask.hold?ask.tilt:pitch,calm);
    const double back=foot && !going && !aboard?(pitched>2.2?.45:0.):follow;
    if(cut) pitch=goalPitch;
    else pitch+=nod.Step(goalPitch-pitch,(pak.on?pak.nikt:foot?2.6:3.4)*back,std::min(pak.on?pak.nik:inpak?.32:foot && hillside>.2?.46:NodMost,flying && calm>0.?.5:7.5/std::max(1.,range)),inpak?1.6:NodKick,dt);

    // ---- How far back. In a small room closer than in a hall, and outside further away.
    if(foot && !falling) {
        const double a=feeler*lens::Pi/4.;
        const Point from{p.x,p.y,p.z+1.2};
        feel[feeler]=8.*Walls(g,from,from+Point{8.*std::cos(a),8.*std::sin(a),0.},.05);
        feeler=(feeler+1)%8;
        double sorted[8]; std::copy(feel,feel+8,sorted); std::sort(sorted,sorted+8);
        filter(room,.5*(sorted[2]+sorted[4]),1.4);
    }
    const bool roofed=foot && !falling && !swims && g.Obstructed(p.x,p.y,p.z+2.3,.05,4.2);
    roof+=((roofed?1.:0.)-roof)*(cut?1.:Part(1.8,dt));
    const double sprint=Soft(1.5,7.4,speed);
    filter(reverse,car && p.speed<-1.2 && given.brake>.3?1.:0.,1.2);
    const double indoors=std::clamp(1.85+.42*room,2.6,4.1)+.2*sprint,outdoors=4.75+.45*sprint;
    // Out of the chest for two he may come as tall as a tree house, or as small as his dog: then the lens goes along. On other days this is 1.
    const double huge=foot?g.schat.Tall(g,g.words.me,1.):1.;
    const double wanted=lifted?3.:swims?5.2+.35*speed:slides?5.4:pak.on?pak.ver:foot?(g.skydive?8.6:g.chute?12.5:(outdoors+(indoors-outdoors)*roof)*(huge==1.?1.:.5+.5*huge)):
        perch?perch->Far()+bulk*(.9*reverse-.3*fast):bulk*(flying?(hover?14.2:16.8)+g.boost:boat?9.4:(tall?7.34:6.57)-.3*fast+.9*reverse);
    framedRange+=(std::clamp(ask.range,-2.,40.)-framedRange)*(cut?1.:Part(2.,dt));
    // The point that has to stay in the picture: look in between, and step back far enough for both.
    Point toward; double apart=0.;
    if(ask.share>.01) { toward=(Point{ask.x,ask.y,ask.z}-Point{p.x,p.y,p.z+.8})*std::min(.6,ask.share*.6); apart=.55*Long(toward); }
    Track* const ends[3]={&asideX,&asideY,&asideZ};
    const double wants[3]={toward.x,toward.y,toward.z};
    for(int i=0;i<3;i++) { if(cut) ends[i]->Set(wants[i]); else ends[i]->Ease(wants[i],2.4,1.e3,dt,0.); }
    const Point framed{asideX.at,asideY.at,asideZ.at};
    const double boom=wanted*zoom+framedRange+apart;
    if(cut || swap) range=boom;                        // in and out of a ride the whole lens flows over (below)
    else range+=std::clamp((boom-range)*Part(foot?2.4:2.8,dt),-std::max(5.*bulk,1.6*(range-boom))*dt,6.5*bulk*dt);      // and from too far it is back within a second or two
    // How high above its floor the middle of the picture is.
    settle(level,perch?perch->look:(swims?108.:pak.on?100.*pak.hoog:foot?(g.chute?330.:118.*huge):bulk*(flying?239.:boat?96.:90.))*.01,3.2);
    settle(height,perch?0.:(swims?46.-34.*Soft(.2,1.,depth):foot?27.:bulk*(flying?112.:boat?93.:52.+(tall?41.:0.)-16.*fast))*.01,3.2);
    settle(side,foot && !lifted && !swims && !falling?.3-.12*roof:0.,3.);

    // ---- The lens. It opens with the speed, slowly; and a little more for a plane that goes fast close to the ground or the sea.
    const double skims=family==Kind::Plane && g.airborne && !g.wens.oud?5.*fast*(1.-Soft(3.,30.,p.z-std::max(0.,g.Floor(p.x,p.y,p.z)))):0.;
    const double angle=swims?76.+speed:slides?86.:lifted?84.:pak.on?pak.wijd:foot?(falling?84.:78.+4.*roof+3.*sprint):flying?81.+6.*fast+rush*5.+skims:boat?76.+speed*.28+rush*5.:74.+18.*fast+rush*6.;
    if(cut) fov=angle; else fov+=std::clamp(((ask.hold && loops?LoopLens:angle)-fov)*Part(2.6,dt),-LensMost*dt,LensMost*dt);

    // Beside him: on the side where there is room, and it stays on that side.
    const double wantsBeside=foot && !aboard && !ask.hold?ask.aside:0.;
    if(wantsBeside>0. && besides<.02) {
        const Point at{p.x,p.y,p.z+1.6};
        const auto room1=[&](double way) { return Walls(g,at,at+Along(yaw+way*wantsBeside,-.2)*-range,.4); };
        const double left=room1(1.),right=room1(-1.);
        if(std::abs(left-right)>.12) besideWay=left>right?1.:-1.;
    }
    besides=cut?wantsBeside:Approach(besides,wantsBeside,dt*.9);
    share=Glance+(1.-Glance)*Soft(0.,.3,besides);           // there it looks straight at him
    // ---- The boom.
    Boom b;
    b.focus=Mix(Point{x.at,y.at,z.at+level}+framed,Point{stillX.at,stillY.at,stillZ.at},calm);
    b.range=Mix(range,stillFar.at*std::clamp(zoom,.75,1.4),calm); b.side=side*(1.-calm); b.height=height*(1.-calm); b.heading=foot?yaw:p.yaw; b.beside=besides*besideWay; b.straight=pak.on && pak.recht; b.suit=inpak;
    const double shape=flying?bulk*3.:boat?bulk*1.9:std::max({tall?2.3:0.,type.length<5.6?1.6:type.length<7.5?2.4:3.4,perch?1.3*perch->look:0.});
    if(!foot) { b.halfL=type.length*.5; b.halfW=flying?std::min(type.width*.5,1.+.12*type.length):type.width*.5; b.top=std::max(.2,shape-level); }
    // In a suit he shoots out of the sea: then the lens goes through the surface behind him, at his own speed, and is not pushed out before him.
    const bool leaps=inpak && !cut && g.airborne && p.vz>2. && last.z<.9 && (plunge>0. || leapt>0.);
    leapt=cut?0.:Approach(leapt,leaps?1.:0.,dt*(leaps?30.:2.5));
    b.water=below || leapt>0.?-1.e9:0.;
    around.clear();
    if(!aboard) Crates(g,p.x,p.y,1.2*range+6.,[&](const Crate& c) { around.push_back(c); });
    // In a tunnel a bus, a lorry or a truck on high wheels leaves no room over it or beside it, however he looks: the boom would be pulled in until its roof fills the
    // picture. There the lens stays behind it, just under the vault, and only the view turns on, part of the way.
    double ownYaw=yaw,ownPitch=pitch,headroom=1.e9;
    if(!g.wens.oud && !foot && !flying && (bulk>1.25 || type.wheel>.45) && held<=0.) {
        const double beyond=.8*std::clamp(p.speed,-15.,25.); double top=0.,far=0.;
        const Point next{p.x+std::cos(p.yaw)*beyond,p.y+std::sin(p.yaw)*beyond,p.z+z.vel*.8+.5};
        const bool in=Ceiling(here+Point{0.,0.,.5},top),soon=Ceiling(next,far); if(!in) top=far; else if(soon) top=std::min(top,far);
        vaulted=cut?double(in):Approach(vaulted,in || soon?1.:0.,dt/(in || soon?.7:1.1));
        if(in || soon) {
            // The tunnel may run down behind it; and in the air, or as high as a house, it has its middle near the vault itself: then the lens looks at a point below that.
            if(double back=0.;in && Grottoes && shape::Vault(p.x-std::cos(p.yaw)*b.range,p.y-std::sin(p.yaw)*b.range,back)) top=std::min(top,back);
            if(in) { b.focus.z-=std::max(0.,b.focus.z+b.height+1.-top)*Soft(0.,1.,vaulted); headroom=std::max(1.,top-p.z-.9); }
            const double tilts=std::asin(std::clamp((top-.75-b.focus.z-b.height)/std::max(4.,b.range),-.3,.9));
            if(cut || vaulted<=dt*2.) { lid=tilts; hood.rate=0.; } else lid+=hood.Step(tilts-lid,3.,1.2,NodKick,dt);
            // How far it may swing aside before it is in the wall.
            double free=0.; const double away=b.range*std::cos(lid),height1=b.focus.z+b.height+b.range*std::sin(lid)-.2;
            const double way=Wrap(yaw-p.yaw)<0.?-1.:1.;
            for(double a=.06;a<.75;a+=.06) { double floor=0.; if(!Tube({b.focus.x-std::cos(p.yaw+way*a)*away,b.focus.y-std::sin(p.yaw+way*a)*away,height1},.7,floor)) break; free=a; }
            for(double a=.03;a>.007;a*=.5) { double floor=0.; if(free>.05 && Tube({b.focus.x-std::cos(p.yaw+way*(free+a))*away,b.focus.y-std::sin(p.yaw+way*(free+a))*away,height1},.7,floor)) free+=a; }
            if(cut || vaulted<=dt*2.) { wings=free; flaps.rate=0.; } else wings+=flaps.Step(free-wings,2.5,1.5,TurnKick*.5,dt);
        }
    } else {
        // Out of the ride in the middle of a tunnel: on from what he saw and just as fast, and no jerk back to where the stick was. (And it was not he who turned it: `seen`.)
        vaulted=0.;
    }
    if(vaulted<=0.) {
        if(!cut && std::abs(vaultYaw)+std::abs(vaultPitch)>1.e-3) { ownYaw=yaw=seen=Wrap(glances.at+glances.vel*dt); turn.rate=glances.vel; ownPitch=pitch=vaultSees+vaultNod*dt; nod.rate=lens::Keep(vaultNod,NodMost); if(foot && !walking) frame=yaw; }
        vaultYaw=vaultPitch=0.;
    }
    Point eye;
    if(vaulted<=0.) eye=Swing(g,b,snap,dt);
    else {
        const auto past=[](double x) { constexpr double knee=.09; return x<=-knee?0.:x>=knee?x:(x+knee)*(x+knee)/(4.*knee); };        // what is over the limit, and no jerk where it begins
        const double part=Soft(0.,1.,vaulted),aside=Wrap(yaw-p.yaw),high=part*past(-pitch-lid),wide=part*past(std::abs(aside)-wings)*(aside<0.?-1.:1.);
        // (Looking right round he comes to the other side of it: it swings there, it does not jump. What he turns himself, with a mouse or a stick, comes at once.)
        // And never so far that he loses his ride over the side: on half a screen that is sooner.
        const double to=aside-wide,sees=to+lens::Keep(.4*wide,std::min(.4,std::atan(.42*High(fov)*scene.aspect))),kicks=pitched<.15?60.:TurnKick*.85,quick=pitched<.15?2.4:std::max(.8,2.05-share*std::abs(lean.rate));
        if(cut || vaulted<=dt*2.) { swung.Set(cut?Wrap(p.yaw+to):yaw,cut?0.:turn.rate); glances.Set(cut?Wrap(p.yaw+sees):yaw,cut?0.:turn.rate); }
        else { swung.Step(Wrap(p.yaw+to),quick,kicks,dt); glances.Step(Wrap(p.yaw+sees),quick,kicks,dt); }
        yaw=swung.at; pitch+=high;
        eye=Swing(g,b,snap,dt);
        yaw=glances.at; pitch-=lens::Keep(.25*high,.2);
        vaultYaw=Wrap(yaw-ownYaw); vaultPitch=pitch-ownPitch; vaultNod=cut || vaulted<=dt*2.?nod.rate:(pitch-vaultSees)/dt; vaultSees=pitch;
    }
    if(adopted || (swap && !cut)) {
        carry=(adopted?adoptEye:last)-eye;
        const double far=Long(carry);
        // It goes on at the speed it had, whatever he is thrown out of.
        carrySpeed=adopted?Point{}:(last-before)*(1./dt)-Point{x.vel,y.vel,z.vel};
        if(const double v=std::hypot(carrySpeed.x,carrySpeed.y); v>30.) { carrySpeed.x*=30./v; carrySpeed.y*=30./v; }
        carrySpeed.z=lens::Keep(carrySpeed.z,45.);
        carried=0.; carrying=adopted?std::clamp(.8+.03*far,.8,1.6):std::clamp(.55+.05*far,.6,1.8);
        if(adopted) { last=adoptEye; tail.Set(adoptEye.z); over.Set(0.); dip=-crane; tip.rate=0.; }        // it was there, not where this one stood
        adopted=false;
    }
    if(carried<1.) { carried=std::min(1.,carried+dt/carrying); const double left=1.-carried; eye=eye+carry*(1.-Soft(0.,1.,carried))+carrySpeed*(carrying*carried*left*left*left); }

    // ---- A little spice, and no more than that: his steps, the road at speed, a bang nearby.
    const auto wave=[&](double rate,double phase) { return std::sin(g.time*rate+phase)*Shown(rate,dt); };
    const double stride=foot && !swims?std::clamp(m.gait*.23,0.,1.):0.,tremble=car && !g.airborne?.4*fast*fast+.5*rush:flying || boat?.35*rush:0.;
    filter(seat,car?std::clamp(m.compression,-.06,.15):0.,7.);
    const double jolt=std::min(1.,scene.jolt);
    const double aside=stride*.005*std::sin(2.*lens::Pi*m.stride)+.006*tremble*(wave(31.,0.)+wave(43.,1.))+.012*jolt*(wave(17.,0.)+.6*wave(27.,1.));
    const double upward=stride*.006*std::cos(4.*lens::Pi*m.stride)+.006*tremble*(wave(37.,0.)+wave(53.,2.))+.012*jolt*(wave(21.,0.)+.6*wave(31.,2.))-.1*seat;
    eye=eye+Point{-std::sin(yaw),std::cos(yaw),0.}*lens::Keep(aside,SpiceMost)+Point{0.,0.,lens::Keep(upward,SpiceMost)};

    // ---- The last word on the ground and the water: a bridge or a hill above his head is not the ground.
    // Beside the bore of a tunnel, or in a cliff, it stays at his height and looks through that.
    double bore=0.;
    const bool tunnel=Tube(here,0.,bore);
    const double steepest=2.2+.35*range,own=Soil(g,here,-1.e9);
    const auto under=[&](const Point& q) {
        double b0=0.;
        if(tunnel && !Tube(q,0.,b0)) return bore;
        const double f=Soil(g,q,-1.e9);
        return f>std::max(q.z,here.z)+1.8*steepest && own<here.z+1.?own:f;
    };
    const double ground=under(eye);
    const bool wetHere=ground<(swims?g.tide:0.);
    if(wetHere && eye.z<9.) {
        // Above the tops of the waves, and not up and down with each of them.
        const double top=swims && g.tide>.5?g.tide:g.Water(eye.x,eye.y);
        wet=cut || wet<-1.e8?top:wet+(top-wet)*Part(top>wet?5.:.7,dt);
    } else wet=-1.e9;
    double dry=std::max(eye.z,std::max(wet,ground)+(swims?.38:.28));
    // When he dives the camera goes under with him, and it never stays halfway in the surface.
    const bool deeper=below && depth>(plunge>.5?.22:.5) && ground<-1.2 && g.tide<.5;
    plunge=cut?double(deeper):Approach(plunge,deeper?1.:0.,dt*2.2);
    if(plunge>0.) {
        const double low=std::max(std::min(eye.z,-.34),std::min(ground+.38,-.34));
        dry+=(low-dry)*Soft(0.,1.,plunge);
    }
    if(leapt>0. && wetHere) dry+=(std::max(eye.z,ground+.28)-dry)*leapt;
    // The ground comes up under it gently: it looks where the lens is going, and begins before it has to.
    double lack=dry-eye.z;
    const bool sheer=foot && (crag || hillside>.2 || z.vel<-7.);          // on steep land, or falling off the edge of it
    if(!cut && plunge<=0.) {
        const Point drift=(eye-last)*(1./dt);
        const double sinks=std::max(z.vel*(1.-calm),sheer?-8.:-1.e9);            // the lens goes down along with him, unless it stands still
        for(double ahead:{.12,.26}) {
            const Point q=eye+Point{drift.x,drift.y,0.}*ahead;
            lack=std::max(lack,std::max(wetHere && leapt<=0.?wet:-1.e9,under({q.x,q.y,eye.z}))+(swims?.38:.28)-eye.z-sinks*ahead);
        }
    }
    if(sheer && !cut && !wetHere) {
        // Off a crag he drops faster than the lens can climb over the edge behind him. It makes up its mind once for every drop, over the edge or
        // through it, and not again in every picture: that threw it up and down three times in a second.
        crag=lack>(crag?.45:.85)*steepest;
        through=Approach(through,crag?1.:0.,dt*2.2);
        lack=std::min(lack,steepest)*(1.-Soft(0.,1.,through));
    } else {
        crag=false; through=0.;
        if(!cut && !wetHere) lack*=1.-Soft(steepest,1.8*steepest,lack);
    }
    if(cut) over.Set(lack); else over.Ease(lack,lack>over.at?12.:3.5,1.5,dt,lens::Keep((lack-over.seen)/dt,8.));
    eye.z+=over.at;
    // And the lens itself never jumps up or down, whatever came together here.
    if(plunge<=0. && ground-eye.z<1.5) eye.z=std::max(eye.z,ground+.08);
    // On steep land gentler still: there the ground under it comes and goes with every step he takes.
    { const bool steep=sheer && !pak.on; steepness=cut?double(steep):Approach(steepness,steep?1.:0.,dt*2.); }      // (in a suit falling is nothing special: held back there it would have to catch up with him in the bow after it)
    // (On its way to the still picture beside a looping, and back until it is there, it only floats.)
    airy=cut?0.:Approach(airy,loops || (flying && held>0.)?1.:0.,dt*(loops?20.:flying && std::abs(eye.z-tail.at)>1.5?.08:.4));
    // (Into a looping out of a dive it soon stops sinking: he shoots up already.)
    suited=cut?double(inpak):Approach(suited,inpak?1.:0.,dt*2.5);          // (in a suit he comes out of the sea and off a roof faster than anywhere else)
    const double softly=steepness*(1.-airy);
    if(cut) tail.Set(eye.z); else tail.Ease(eye.z,26.-22.*airy,180.-106.*softly-(loops && tail.vel<0.?55.:105.)*airy-60.*suited*(1.-softly)*(1.-airy),dt);
    eye.z=tail.at;

    Lens out;
    // Over a hill, or with the boom pulled in by one, it aims down towards him.
    double bowed=std::atan2(std::max(0.,lift+std::max(0.,over.at)-.6),std::max(2.5,range*arm))*.8;
    if(!foot && arm<.9) {
        const double aim=std::atan2(z.at+level*.78-eye.z,std::max(.5,std::hypot(x.at-eye.x,y.at-eye.y)));
        bowed+=(pitch-crane-bowed-aim)*(1.-Soft(.3,.9,arm));
    }
    // However he falls or flies up, he stays in the picture.
    const double away=std::hypot(x.at-eye.x,y.at-eye.y),half=std::atan(High(fov));
    // Thrown up in the air he is past the lens before that has begun to follow, and then the lens is past him; and on a steep slope the lens
    // climbs over the hill behind him faster than he walks. It aims at where he will be a moment later.
    const double soon=foot && !falling && !swims?lens::Keep(((g.airborne?p.vz:z.vel)-tail.vel)*(hillside>.2?.32:.14),hillside>.2?5.:2.5):0.;
    const double aimed=std::atan2(p.z+soon+std::min(level*.8,foot?1.2:1.e9)-eye.z,std::max(1.,away)),shows=aimed-(pitch-crane-bowed);
    bowed-=std::clamp(shows-std::clamp(shows,-(pak.on?.75:.6)*half,(pak.on?.75:.55)*half),-1.,1.)*(1.-calm);
    // In a suit with the lens close behind him (a wall): there a little lower or higher is out of the picture at once, and then it may look along with him quicker.
    const double near1=pak.on?.45*Soft(3.6,2.2,range*arm)*Soft(.8,1.3,std::abs(shows)/std::max(.05,half)):0.;
    if(cut) { dip=bowed; tip.rate=0.; } else dip+=tip.Step(bowed-dip,7.,std::clamp((pak.on?pak.nik+.06+near1:inpak?.36:foot && hillside>.2?.7:1.2)-std::abs(nod.rate-bow.rate),pak.on?.08:.12,.7),inpak?1.6:NodKick,dt);      // together with the rest never too fast
    out.eye=eye; out.yaw=Wrap(yaw+share*bend); out.pitch=pitch-crane-dip+above*(1.-Soft(0.,1.,carried)); out.fov=fov; out.cut=cut;
    // Beside a looping it looks up along with him, part of the way and calmly.
    if(cut) gaze=eyes.rate=0.;
    else if(loops || gaze!=0. || eyes.rate!=0.) {
        const Point d=here+Point{0.,0.,1.}-eye;
        const double part=loops?ask.hold?calm:1.:0.,dev=std::atan2(d.z,std::hypot(d.x,d.y))-out.pitch,edge=.55*std::atan(High(fov));
        // Everything that nods together never goes faster than LoopMost.
        const double nods=(out.pitch-seenPitch)/dt,was=gaze,step=eyes.Step(part*(dev-std::clamp((1.-LoopEyes)*dev,-edge,edge))-gaze,LoopQuick,LoopMost*Degree,NodKick*.6,dt)/dt;
        gaze+=std::clamp(step,std::min(0.,-LoopMost*Degree-nods),std::max(0.,LoopMost*Degree-nods))*dt; eyes.rate=(gaze-was)/dt;
        if(part<=0. && std::abs(gaze)+std::abs(eyes.rate)<1.e-4) gaze=eyes.rate=0.;
        out.pitch+=gaze;
    }
    seenPitch=out.pitch-gaze;
    filter(roll,car?lens::Keep(-m.lean*.35*Degree*60.,TiltMost*.8):flying && g.roll==0.?lens::Keep(p.bank*.06,TiltMost):0.,3.);
    out.roll=roll;
    // ---- And what it looks through.
    const double cs=std::abs(std::cos(p.yaw-yaw)),sn=std::abs(std::sin(p.yaw-yaw));
    const double close=foot?.34:cs*b.halfL+sn*b.halfW+.25;
    clip=Through(g,eye,here,foot?(swims?.9:1.2):std::min({shape,3.4*bulk,headroom}),close,fov,scene.aspect,snap,dt);
    out.clip=clip; yaw=ownYaw; pitch=ownPitch;
    last=eye;
    return out;
}
double Open(const Game& g,const Point& a,const Point& b) { return lens::Between(g,a,b,true,.4); }
}
}
