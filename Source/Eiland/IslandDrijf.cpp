#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace drijf
{
constexpr double Tau=6.283185307179586;
double Clamp(double v,double a,double b) { return std::min(b,std::max(a,v)); }
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
// Where they lie at first: at home in metres of the house, on board in metres of the ship.
struct Place { double x,y,yaw; int kind; };
constexpr Place First[Drijf::Many]={
    {22.2,-5.2,.6,Drijf::Eend},{26.1,-2.6,2.4,Drijf::Flamingo},{22.4,3.2,-1.,Drijf::Krokodil},{26.,6.8,3.,Drijf::Donut},{25.8,2.3,1.2,Drijf::Eenhoorn},
    {-2.5,-76.6,1.,Drijf::Eenhoorn},{2.5,-73.6,2.6,Drijf::Eend},{-2.3,-66.,-.6,Drijf::Donut},{2.4,-63.,-2.2,Drijf::Flamingo}};
}
using namespace drijf;

void Drijf::Ready(Game& g)
{
    for(int i=0;i<Many;i++) {
        Toy& t=toys[size_t(i)]; const Place& f=First[i]; const bool home=i<AtHome;
        t.x=(home?HomeX:LinerX)+f.x; t.y=(home?HomeY:LinerY)+f.y; t.yaw=f.yaw; t.kind=f.kind;
        for(int k=0;k<int(g.basins.size());k++) {
            const Basin& b=g.basins[size_t(k)];
            if(std::fabs(t.x-b.x)<b.halfX && std::fabs(t.y-b.y)<b.halfY && b.depth>1.2) t.pool=k;
        }
        if(t.pool<0) return;                              // the pools are not there yet
    }
    for(int i=0;i<Many;i++) { Toy& t=toys[size_t(i)]; t.spot=int(g.spots.size()); g.spots.push_back({"zwemdier",t.x,t.y,g.basins[size_t(t.pool)].level-.5,0.,1.9}); }
    ready=true;
}

void Drijf::Mount(Game& g,int toy)
{
    mine=toy; at=0.; row=0; rest=9.; use=jump=false; ++mounts; bumpA=toy;
    Toy& t=toys[size_t(toy)]; t.pushed=1.; t.who=-1;
    g.swim=g.airborne=false; g.fleet[Foot].speed=g.fleet[Foot].vz=0.;
}

bool Drijf::Begin(Game& g,const char* nook)
{
    if(std::strcmp(nook,"zwemdier") || !ready || mine>=0) return false;
    int one=-1; double best=3.;
    const Pose& me=g.fleet[Foot];
    for(int i=0;i<Many;i++) { const Toy& t=toys[size_t(i)]; const double d=std::hypot(t.x-me.x,t.y-me.y); if(t.who<0 && std::fabs(g.basins[size_t(t.pool)].level-me.z)<2.5 && d<best) { best=d; one=i; } }
    if(one<0) return true;
    Toy& t=toys[size_t(one)]; const Pose from=me;
    Mount(g,one); t.vx*=.2; t.vy*=.2; t.w*=.2;
    g.hoistFrom=from; g.hoistTo=from; g.hoistTo.x=t.x; g.hoistTo.y=t.y; g.hoistTo.z=g.basins[size_t(t.pool)].level; g.hoistTo.yaw=t.yaw; g.hoistTo.speed=g.hoistTo.vz=g.hoistTo.pitch=g.hoistTo.bank=0.;
    g.hoist=g.hoistTime=.42; g.hoistArc=.55;
    return true;
}

void Drijf::Keys(Game& g,Control& c)
{
    if(mine<0) return;
    if(g.active!=Foot || g.riding>=0 || (g.swim && g.hoist<=0.)) { mine=-1; return; }
    use=use || (c.use && at>.3); jump=jump || c.jump;
    c.use=c.jump=c.boost=c.build=false;
}

void Drijf::Stop(Game& g) { mine=-1; use=jump=false; away=.9; Pose& p=g.fleet[Foot]; p.pitch=p.bank=0.; g.motion.lean=0.; }

// Off: onto the side when it is within a step, else with a leap into the water.
void Drijf::Off(Game& g)
{
    Toy& t=toys[size_t(mine)]; Pose& p=g.fleet[Foot]; const double level=g.basins[size_t(t.pool)].level;
    Stop(g); ++off; t.vup=std::min(t.vup,-1.4);
    g.tide=level;
    for(const double turn:{0.,Tau*.25,-Tau*.25,Tau*.5}) {
        Pose to; if(!g.Ledge(Turned(t.yaw+turn),to) || std::hypot(to.x-p.x,to.y-p.y)>2.) continue;
        t.vx-=std::cos(t.yaw+turn)*1.3; t.vy-=std::sin(t.yaw+turn)*1.3;
        g.tide=0.; g.hoistFrom=p; g.hoistTo=to; g.hoist=g.hoistTime=.5; g.hoistArc=.45; return;
    }
    g.tide=0.;
    p.yaw=Turned(t.yaw+.9); p.speed=2.2; p.vz=3.6; p.z=level+.35; g.airborne=true; g.swim=false;
}

void Drijf::Carry(Game& g)
{
    const Toy& t=toys[size_t(mine)]; Pose& p=g.fleet[Foot];
    p.x=t.x; p.y=t.y; p.z=g.basins[size_t(t.pool)].level+t.up; p.yaw=t.yaw; p.vz=0.; p.pitch=t.nod;
    p.speed=t.vx*std::cos(t.yaw)+t.vy*std::sin(t.yaw);
    g.swim=g.airborne=false; g.tide=g.wade=0.; g.motion.lean=t.lean; g.motion.gait=0.;
}

bool Drijf::Step(Game& g,const Control& c,double dt)
{
    if(mine<0) return false;
    if(g.active!=Foot || g.riding>=0) { mine=-1; return false; }
    Toy& t=toys[size_t(mine)];
    at+=dt; rest+=dt; t.pushed=1.;
    if(use) { use=false; Off(g); return true; }
    // Paddling goes in strokes.
    // The keys mean what they mean on foot: away from the camera, towards it, to its left and right. It turns that way, and goes as soon as it looks there a little.
    const double ahead=c.go-c.brake,side=c.steer,want=std::min(1.,std::hypot(ahead,side)),turn=want>.1?Turned(c.viewYaw+std::atan2(side,ahead)-t.yaw):0.;
    const double steer=want>.1?Clamp(turn*2.2-t.w*.45,-1.,1.):0.,go=want*Clamp(.25+std::cos(turn),0.,1.),work=std::max(go,std::fabs(steer)*.6);
    const double was=stroke; stroke+=dt*1.45*work; if(std::floor(was)!=std::floor(stroke)) ++strokes;
    const double pull=.55+.9*std::max(0.,std::sin(Tau*stroke)),cy=std::cos(t.yaw),sy=std::sin(t.yaw);
    t.vx+=cy*go*pull*4.6*dt; t.vy+=sy*go*pull*4.6*dt; t.w+=steer*6.6*dt;
    t.vnod+=go*pull*1.2*dt*std::sin(Tau*stroke); t.vlean+=steer*2.2*dt;
    // It keeps its nose ahead.
    const double slip=-t.vx*sy+t.vy*cy; t.vx+=sy*slip*1.6*dt; t.vy-=cy*slip*1.6*dt;
    if(jump) {
        jump=false;
        if(t.up<.07) {
            row=rest<1.7?row+1:1; rest=0.; ++leaps; ++t.hops;
            t.vup=2.9+.75*std::min(row,3); t.vx+=cy*.9*go; t.vy+=sy*.9*go; t.vnod+=1.6;
            if(row>=3) { t.w+=(steer<0.?-1.:1.)*9.5; row=0; }
        }
    }
    Carry(g);
    return true;
}

void Drijf::Heard(Game& g,int toy,int who,bool rides,double x,double y,double yaw,double vx,double vy,double w,int hops,double since)
{
    if(!ready || toy<0 || toy>=Many) return;
    Toy& t=toys[size_t(toy)]; const Basin& b=g.basins[size_t(t.pool)];
    if(std::fabs(x-b.x)>b.halfX+.5 || std::fabs(y-b.y)>b.halfY+.5) return;
    if(mine==toy) {
        // Two on one animal: who sat down first may stay, the other gets a push into the water.
        if(rides && since>at+.05) { t.who=who; Off(g); t.who=who; }
        else return;
    }
    if(!rides && t.pushed>.5) return;                     // I pushed it just now: mine is newer
    if(rides) t.who=who; else if(t.who==who) t.who=-1;
    t.told=0.; t.pushed=0.; t.ex=x-t.x; t.ey=y-t.y; t.eyaw=Turned(yaw-t.yaw);
    if(std::hypot(t.ex,t.ey)>4.) { t.x=x; t.y=y; t.yaw=yaw; t.ex=t.ey=t.eyaw=0.; }
    t.vx=Clamp(vx,-6.,6.); t.vy=Clamp(vy,-6.,6.); t.w=Clamp(w,-12.,12.);
    if(rides && ((hops-t.hops)&3) && t.up<.07) t.vup=3.9;
    t.hops=hops;
}

void Drijf::Around(Game& g,double dt)
{
    if(!ready) { Ready(g); if(!ready) return; }
    clock+=dt; away=std::max(0.,away-dt);
    Pose& me=g.fleet[Foot]; const bool foot=g.active==Foot && g.riding<0 && g.hoist<=0.;
    for(int part=0;part<2;part++) {
        const int from=part?AtHome:0,to=part?Many:AtHome;
        const Basin& b=g.basins[size_t(toys[size_t(from)].pool)];
        // Nobody there: they lie still.
        bool busy=std::hypot(me.x-b.x,me.y-b.y)<60. && std::fabs(me.z-b.level)<40.;
        for(int i=from;i<to;i++) busy=busy || toys[size_t(i)].who>=0;
        if(!busy) continue;
        for(int i=from;i<to;i++) {
            Toy& t=toys[size_t(i)]; const double r=Radius(t.kind);
            t.told+=dt; t.pushed=std::max(0.,t.pushed-dt);
            if(t.who>=0 && t.told>1.6) t.who=-1;            // that friend is gone
            const bool his=mine==i,far=t.who>=0;
            if(!his && !far) {
                // The pump of the pool keeps them going round a little.
                t.vx+=.085*std::sin(clock*.19+i*1.9)*dt; t.vy+=.085*std::cos(clock*.16+i*2.3)*dt; t.w+=.05*std::sin(clock*.23+i)*dt;
            }
            const double slow=far?.0:his?1.35:.62; const double keep=std::exp(-dt*slow); t.vx*=keep; t.vy*=keep; t.w*=std::exp(-dt*(his?2.7:far?0.:.9));
            const double ease=1.-std::exp(-dt*9.); t.x+=t.ex*ease; t.y+=t.ey*ease; t.yaw+=t.eyaw*ease; t.ex-=t.ex*ease; t.ey-=t.ey*ease; t.eyaw-=t.eyaw*ease;
            t.x+=t.vx*dt; t.y+=t.vy*dt; t.yaw=Turned(t.yaw+t.w*dt);
            // Up and down: a cork in the water, a ball in the air.
            const double old=t.up;
            t.vup+=(t.up>0.?-11.5:-70.*t.up-5.5*t.vup)*dt; t.up=std::max(-.42,t.up+t.vup*dt);
            if(old>0. && t.up<=0. && t.vup<-1.) {
                ++splashes; splashed=-t.vup; wet=i; t.vup*=.62;
                // Its wave shoves the others away.
                for(int k=from;k<to;k++) if(k!=i) { Toy& o=toys[size_t(k)]; const double dx=o.x-t.x,dy=o.y-t.y,d=std::max(.4,std::hypot(dx,dy)); if(d<5.5) { const double push=.62*splashed/(.7+d*.6); o.vx+=dx/d*push; o.vy+=dy/d*push; o.vnod+=push*.9; o.vup+=push*.4; if(his) o.pushed=.6; } }
            }
            t.vnod+=(-34.*t.nod-3.6*t.vnod)*dt; t.nod=Clamp(t.nod+t.vnod*dt,-.5,.5); t.vlean+=(-34.*t.lean-3.6*t.vlean)*dt; t.lean=Clamp(t.lean+t.vlean*dt,-.45,.45);
            // The side of the pool.
            const auto wall=[&](double& at0,double& v,double mid,double half) {
                const double over=std::fabs(at0-mid)-(half-r); if(over<=0.) return;
                const double way=at0>mid?1.:-1.; at0-=way*over;
                if(v*way>0.) { if(v*way>.7) { ++bumps; bumped=v*way; bumpA=i; bumpB=-1; t.vnod-=.5*v*way; t.w+=.5*v*(i%2?1.:-1.); } v*=-.62; }
            };
            wall(t.x,t.vx,b.x,b.halfX); wall(t.y,t.vy,b.y,b.halfY);
            // He swims against it, or comes up beside it.
            const double dx=t.x-me.x,dy=t.y-me.y,d=std::max(.05,std::hypot(dx,dy));
            if(foot && g.swim && !his && !far && d<r+.34 && me.z<b.level+.3 && me.z>b.level-2.1) {
                const double in=(me.speed*std::cos(me.yaw)*dx+me.speed*std::sin(me.yaw)*dy)/d-(t.vx*dx+t.vy*dy)/d, deep=r+.34-d;
                if(in>0.) { t.vx+=dx/d*in*1.15; t.vy+=dy/d*in*1.15; t.vnod+=.5*in; t.w+=.25*in*(i%2?1.:-1.); if(in>1.6) { ++bumps; bumped=in; bumpA=i; bumpB=-1; } }
                t.x+=dx/d*deep*std::min(1.,dt*8.); t.y+=dy/d*deep*std::min(1.,dt*8.); t.pushed=1.;
            }
            // He comes down on it: from the side of the pool he sits, from high up it throws him back.
            if(foot && g.airborne && mine<0 && away<=0. && !far && me.vz<-1. && d<r+.12 && me.z<b.level+.55 && me.z>b.level-.5) {
                const double hard=-me.vz;
                if(hard<9.2) { Mount(g,i); t.vx+=me.speed*std::cos(me.yaw)*.45; t.vy+=me.speed*std::sin(me.yaw)*.45; t.vup=-hard*.34; t.vnod-=1.2; Carry(g); }
                else { me.vz=std::min(9.5,hard*.6+1.2); me.z=b.level+.56; me.speed*=.7; t.vup=-3.4; t.w+=5.; ++throws; bumped=hard; bumpA=i; t.pushed=1.; away=.25; }
            }
        }
        // Against each other: as elastic as they look.
        for(int i=from;i<to;i++) for(int k=i+1;k<to;k++) {
            Toy &t=toys[size_t(i)],&o=toys[size_t(k)]; const double reach=Radius(t.kind)+Radius(o.kind),dx=o.x-t.x,dy=o.y-t.y,d=std::hypot(dx,dy);
            if(d>=reach || d<1.e-6 || std::fabs(t.up-o.up)>.7) continue;
            const double nx=dx/d,ny=dy/d,over=reach-d,mt=t.who>=0?0.:mine==i?.7:1.,mo=o.who>=0?0.:mine==k?.7:1.,sum=mt+mo; if(sum<=0.) continue;
            t.x-=nx*over*mt/sum; t.y-=ny*over*mt/sum; o.x+=nx*over*mo/sum; o.y+=ny*over*mo/sum;
            const double in=(t.vx-o.vx)*nx+(t.vy-o.vy)*ny; if(in<=0.) continue;
            const double hit=in*(in>.5?2.05:1.4)/sum;
            t.vx-=nx*hit*mt; t.vy-=ny*hit*mt; o.vx+=nx*hit*mo; o.vy+=ny*hit*mo;
            if(in>.5) {
                ++bumps; bumped=in; bumpA=i; bumpB=k;
                const double side=nx*std::sin(t.yaw)-ny*std::cos(t.yaw); if(mt>0.) { t.w+=side*in*.9; t.vlean+=in*.8; t.vup+=.25*in; } if(mo>0.) { o.w-=side*in*1.3; o.vlean-=in*.9; o.vup+=.35*in; }
            }
            if(mine==i || t.pushed>.5) o.pushed=std::max(o.pushed,.6);
            if(mine==k || o.pushed>.5) t.pushed=std::max(t.pushed,.6);
        }
        for(int i=from;i<to;i++) { const Toy& t=toys[size_t(i)]; Spot3& s=g.spots[size_t(t.spot)]; s.x=t.x; s.y=t.y; s.reach=mine>=0 || t.who>=0?0.:1.9; }
    }
    if(mine>=0 && g.hoist<=0.) Carry(g);
}
}
