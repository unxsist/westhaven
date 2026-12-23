#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace stoep
{
using namespace stoep_;
constexpr double Tau=6.283185307179586;
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
double Away(double x,double y,double ox,double oy) { return std::hypot(x-ox,y-oy); }
// What she plays when nobody danced on her yet.
constexpr int Own[7]={0,2,4,0,4,2,0}; constexpr double OwnBeat[7]={.30,.30,.30,.30,.30,.30,.6};
constexpr double G=16.;
}
using namespace stoep;

int Stoep::Arm(double x,double y)
{
    // Her face looks to the stern, so arm 0 lies there: the same turn as in zee.py.
    const double dx=x-OctoX,dy=y-OctoY,r=std::hypot(dx,dy); if(r<ArmIn+.25 || r>ArmOut+.45) return -1;
    const double a=Turned(std::atan2(dy,dx)-Tau*.25-Swirl*(r-ArmIn)),b=(a<0.?a+Tau:a)/Tau*Arms; const int k=int(b)%Arms;
    // The arm is a good metre wide at the root and half a one at its tip; a little beside it counts too.
    return std::fabs(b-k-.5)*Tau/Arms*r>.80-.28*(r-ArmIn)/(ArmOut-ArmIn)?-1:k;
}

int Stoep::Next(int pad,double vx,double vy)
{
    const int first=pad<FishFirst?0:FishFirst,last=(pad<FishFirst?FishFirst:FishMany)-1; const Pad& p=stoep_::Fishes[pad];
    const double pace=std::hypot(vx,vy); const bool back=pace>.8 && vx*std::cos(p.yaw)+vy*std::sin(p.yaw)<-.45*pace;
    if(back) return pad>first?pad-1:-1;
    return pad<last?pad+1:-1;
}

double Stoep::Top() const
{
    const double apex=up/G; if(blast>2.*apex) return 0.;
    return std::max(0.,up*blast-.5*G*blast*blast);
}

void Stoep::Friends(const std::vector<std::array<double,4>>& others)
{
    for(size_t i=1;i<walkers.size();i++) if(i>others.size()) walkers[i]=Walker{};
    for(size_t i=0;i<others.size() && i+1<walkers.size();i++) {
        Walker& w=walkers[i+1]; const auto& o=others[i];
        if(w.who!=int(o[0])) { w=Walker{}; w.who=int(o[0]); w.x=o[1]; w.y=o[2]; }
        w.toX=o[1]; w.toY=o[2]; w.z=o[3];                  // where he is now; Around makes the speed out of it
    }
}

void Stoep::Play(int which,bool herself)
{
    lit[size_t(which)]=1.; arm=which; soft=herself; ++notes;
    if(herself) return;
    if(quiet>4. || length>=int(tune.size())) length=0;     // a new tune
    if(length>0) beat[size_t(length-1)]=std::clamp(quiet,.14,.62);
    tune[size_t(length)]=which; beat[size_t(length)]=.4; ++length; quiet=0.;
}

void Stoep::Blow(Game& g,int who,double hard)
{
    blast=0.; up=hard; by=who; ++blasts; charge=0.;
    if(who!=0) return;
    // He goes up with the water. With a car it is a hop.
    Pose& p=g.fleet[g.active]; const bool foot=g.active==Foot;
    if(foot && (g.riding>=0 || g.swim || g.throne>0.)) return;
    if(!foot) { p.vz=std::min(up,5.6); p.z+=.05; g.airborne=true; g.motion.chassis.vz=p.vz; for(bool& h:g.motion.chassis.held) h=false; return; }
    p.vz=up; p.z+=.02; g.airborne=true; g.airTime=0.;
    if(up>9.6 && row%2==1) { g.salto=1.; g.saltoTime=2.*up/G*.82; g.saltoWay=p.speed>1.?1:-1; }
}

void Stoep::Around(Game& g,double dt)
{
    // ---- Who is there.
    const Pose& p=g.Player(); Walker& me=walkers[0];
    const double mx=p.x-LinerX,my=p.y-LinerY; const bool here=!g.Flying() && !g.aboard && !g.space.Busy() && mx>20. && mx<56. && my>From-14. && my<Till+14. && p.z<Ground+16.;
    if(!here) me=Walker{};
    else { if(me.who!=0) { me=Walker{}; me.who=0; me.x=mx; me.y=my; } me.toX=mx; me.toY=my; me.z=p.z; }
    bool any=false;
    for(Walker& w:walkers) any=any || (w.who>=0 && w.toX>20. && w.toX<56. && w.toY>From-14. && w.toY<Till+14.);
    if(dt<=0.) { for(Walker& w:walkers) if(w.who>=0) { w.x=w.toX; w.y=w.toY; w.vx=w.vy=0.; } return; }
    if(!any) {
        if(awake) { const int n[]={blasts,pumps,notes,echoes,tickles,spouts,falls,hops,landed,parties}; *this=Stoep{}; blasts=n[0]; pumps=n[1]; notes=n[2]; echoes=n[3]; tickles=n[4]; spouts=n[5]; falls=n[6]; hops=n[7]; landed=n[8]; parties=n[9]; }
        return;
    }
    awake=true; clock+=dt; blast+=dt; rest+=dt; quiet+=dt; since+=dt; pump=std::max(0.,pump-dt*.055);
    for(double& l:lit) l=std::max(0.,l-dt*2.2);
    for(double& r:ring) r=std::max(0.,r-dt*1.1);
    const bool car=g.active!=Foot; double charged=0.; bool played=false;
    for(size_t i=0;i<walkers.size();i++) {
        Walker& w=walkers[i]; if(w.who<0) continue;
        const double nx=w.toX,ny=w.toY; w.vx+=(std::clamp((nx-w.x)/dt,-30.,30.)-w.vx)*std::min(1.,dt*12.); w.vy+=(std::clamp((ny-w.y)/dt,-30.,30.)-w.vy)*std::min(1.,dt*12.); w.x=nx; w.y=ny;
        const bool was=w.down; w.down=w.z<Ground+.22 && w.z>Ground-.4 && !(i==0 && g.airborne); const bool lands=w.down && !was, dog=w.who==95; const double wide=i==0 && car?.7:0.;
        // The blowhole: it gurgles for a moment, and there he goes.
        w.hole=w.down && !dog && Away(nx,ny,HoleX,HoleY)<.82+wide;
        if(w.hole) { w.charge+=dt; charged=std::max(charged,w.charge); if(w.charge>(i==0 && car?.015:lands || row?.16:.34)) { row=rest<3.2?std::min(row+1,5):0; rest=0.; Blow(g,w.who==0?0:w.who,7.6+1.0*row+3.4*pump); pump*=.45; w.charge=0.; } }
        else w.charge=0.;
        if(!w.down && w.who==by && w.who>=0) rest=0.;       // still in the air
        // The pump: every stamp counts, and whoever stands there keeps it going.
        const bool tail=w.down && !dog && Away(nx,ny,TailX,TailY)<1.0+wide;
        if(tail && (!w.tail || lands)) { pump=std::min(1.,pump+.34); ++pumps; }
        w.tail=tail;
        // The octopus.
        const int on=w.down?Arm(nx,ny):-1;
        if(on>=0) { if(on!=w.arm || lands) { Play(on,false); played=true; echo=-1; } lit[size_t(on)]=std::max(lit[size_t(on)],.55); }
        w.arm=on;
        const bool head=w.down && Away(nx,ny,OctoX,OctoY)<ArmIn+.1;
        if(head && (!w.head || lands) && !dog) { ++tickles; echo=0; wait=.35; if(length<3) { length=7; for(size_t k=0;k<7;k++) { tune[k]=Own[k]; beat[k]=OwnBeat[k]; } } }
        w.head=head;
        // The little fishes: one leaps from here to the next painting.
        int pad=-1; if(w.down) for(int k=0;k<Fishes;k++) if(Away(nx,ny,stoep_::Fishes[k].x,stoep_::Fishes[k].y)<.72+wide) { pad=k; break; }
        if(pad>=0 && (pad!=w.pad || lands)) {
            chain=since<6. && hopAt>=0 && (pad==Next(hopAt,w.vx,w.vy) || pad==hopAt)?chain+(pad!=hopAt):0; since=0.; hopAt=pad; ring[size_t(pad)]=1.; ++hops;
            const int to=Next(pad,w.vx,w.vy); bool busy=false; for(const Leap& l:leaps) busy=busy || (l.from==pad && l.age<Flight*.5);
            if(!busy) for(Leap& l:leaps) if(l.from<0) { l=Leap{}; l.from=pad; l.to=to; l.last=to<0; break; }
            if(to<0 && chain>=5) { ++parties; chain=0; }
        }
        if(pad>=0) ring[size_t(pad)]=std::max(ring[size_t(pad)],.5);
        w.pad=pad;
    }
    charge=charged; (void)played;
    // Now and then the whale blows by himself, so that who comes by sees what he does.
    if(blast>9.+3.*std::sin(clock*.7) && charge<=0. && by!=0) { bool near=false; for(const Walker& w:walkers) near=near || (w.who>=0 && Away(w.x,w.y,HoleX,HoleY)<1.6); if(!near) Blow(g,-1,8.4); }
    if(blast>6.) by=-1;
    // ---- She plays it back.
    if(echo>=0) { wait-=dt; if(wait<=0.) { if(echo<length) { Play(tune[size_t(echo)],true); wait=beat[size_t(echo)]; ++echo; } else { echo=-1; ++echoes; } } }
    // ---- The bows of water: on just ahead of whoever comes, and off behind him.
    for(int k=0;k<Bows;k++) {
        Bow& b=bows[size_t(k)]; const auto& at=stoep_::Bows[k]; bool want=false;
        for(const Walker& w:walkers) if(w.who>=0 && w.who!=95 && w.x>at.west-2.2 && w.x<at.east+2.2 && w.z<Ground+5.) {
            const double ahead=at.y-w.y,pace=std::fabs(w.vy)>.6?(w.vy>0.?1.:-1.):0.,far=pace==0.?std::fabs(ahead):ahead*pace;
            want=want || (pace==0.?far<9.:far>-1.2 && far<11.+.5*std::fabs(w.vy));
        }
        if(want && !b.on && b.from<=0. && b.to<=0.) { b.on=true; b.west=k%2==0; ++spouts; }
        if(b.on) { const double was=b.to; b.to=std::min(1.,b.to+dt/.72); if(was<1. && b.to>=1.) { ++falls; fell=k; } if(!want && b.to>=1.) b.on=false; }
        else if(b.to>0.) { b.from+=dt/.72; if(b.from>=1.) b.from=b.to=0.; }
    }
    // ---- The fishes in the air.
    for(Leap& l:leaps) if(l.from>=0) { l.age+=dt; if(l.age>=Flight) { ++landed; if(l.to>=0) ring[size_t(l.to)]=1.; l=Leap{}; } }
}
}
