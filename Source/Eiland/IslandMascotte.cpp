#include "IslandMascotte.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace mascotte
{
namespace
{
constexpr double Pi=3.14159265358979323846,MidX=at::SX(761.);
double Wrap(double a) { return std::remainder(a,2.*Pi); }
struct Dot { double x,y; };
// From the square through the gate to the side of the pitch: the way the substitutes of the bus take as well (IslandStadionBus.cpp).
constexpr Dot Way[]={{at::SX(672.6),at::SY(-9.)},{at::SX(683.),at::SY(-3.6)},{at::SX(697.),at::SY(-3.6)},{at::SX(702.4),at::SY(-12.)},{at::SX(702.6),at::SY(-35.)},{at::SX(709.),at::SY(-36.)}};
constexpr int Bends=int(sizeof(Way)/sizeof(Way[0])),Gate=2;
// Where it stands on the square: by the gate, near his statue, and by the way to the cage.
constexpr Dot Stand3[]={{at::SX(672.6),at::SY(-9.)},{at::SX(672.6),at::SY(-33.)},{at::SX(672.6),at::SY(11.)}};
constexpr double Runs=5.6,Walks=1.9;
}

void Zebra::Face(double to,double dt) { yaw=Wrap(yaw+std::clamp(Wrap(to-yaw)*(1.-std::exp(-dt*7.)),-6.*dt,6.*dt)); }

// To there, round everybody. It slows down before it arrives.
void Zebra::Go(double tx,double ty,double pace,const Sees& s,double dt,double close)
{
    double dx=tx-x,dy=ty-y; const double far=std::hypot(dx,dy); double want=far<close?0.:std::min(pace,.5+(far-close)*2.2);
    if(far>1e-6) { dx/=far; dy/=far; }
    // Aside for people: round them on the side where it already is. Before what drives it hops away straight to the side.
    double ox=0.,oy=0.;
    for(int i=0;i<s.many;i++) {
        const One& h=s.who[size_t(i)]; const double ax=x-h.x,ay=y-h.y,d=std::max(.05,std::hypot(ax,ay)); double room=h.room;
        // Whoever comes this way, on wheels or running: how near he will pass within a second and a half.
        const double cx=std::cos(h.yaw)*(h.speed<0.?-1.:1.),cy=std::sin(h.yaw)*(h.speed<0.?-1.:1.),v=std::abs(h.speed),ahead=ax*cx+ay*cy,side=-ax*cy+ay*cx,wide=h.foot?1.15:room+1.;
        if(v>(h.foot?2.4:1.) && ahead>(h.foot?0.:-room) && ahead<room+v*(h.foot?.8:1.6) && std::abs(side)<wide) { const double q=side>=0.?1.:-1.; ox+=-cy*q*3.; oy+=cx*q*3.; want=std::max(want,h.foot?3.2:Runs); dodge=h.foot?.15:.5; continue; }
        if(d<room) { const double k=(room-d)/room; ox+=ax/d*(.6+2.4*k); oy+=ay/d*(.6+2.4*k); if(want>.3 && (dx*ax+dy*ay)<0.) { const double q=(-ay*dx+ax*dy)>=0.?1.:-1.; ox+=-ay/d*q*1.4; oy+=ax/d*q*1.4; } want=std::max(want,h.foot?.8+1.8*k:3.4); }
    }
    ox+=s.aside; oy+=s.asideY; if(std::hypot(s.aside,s.asideY)>.05 && want>.2) want=std::max(want,1.);
    if(want>.05) { dx+=ox; dy+=oy; const double l=std::hypot(dx,dy); if(l>1e-6) { dx/=l; dy/=l; } }
    speed+=std::clamp(want-speed,-9.*dt,7.*dt); if(want<=0. && speed<.12) speed=0.;
    if(speed>0.) {
        if(want>0.) Face(std::atan2(dy,dx),dt);
        // Along where it looks, unless it has to step aside: that goes at once.
        const double push=std::clamp(std::hypot(ox,oy),0.,1.),mx=std::cos(yaw)*(1.-push)+dx*push,my=std::sin(yaw)*(1.-push)+dy*push;
        x+=mx*speed*dt; y+=my*speed*dt;
    }
}

void Zebra::Square(const Sees& s,int near,double far,double dt)
{
    const One* h=near>=0?&s.who[size_t(near)]:nullptr;
    if(leg>0 && !h) { leads=0.; }
    // It goes ahead to the pitch: as long as he comes along. Is he a bit behind, then it waits, turns and beckons.
    if(leads>0. && h) {
        const Dot& to=Way[size_t(leg)]; const bool gone=far>24. || tired>9.;
        if(gone) { leads=0.; shy=35.; tired=0.; }
        else if(far>9.5 || (leg>Gate && h->x<at::SX(692.))) {
            tired+=dt; Go(x,y,0.,s,dt); Face(std::atan2(h->y-y,h->x-x),dt); mind=near;
            if(act!=Act::Come && act!=Act::Wave) Set(Act::Come); else if(age>2.6) Set(act==Act::Come?Act::Wave:Act::Come);
            return;
        } else {
            tired=std::max(0.,tired-dt); mind=-1; Set(Act::Go); Go(to.x,to.y,std::clamp(2.4+(6.-far)*.6,1.8,Runs),s,dt,.7);
            if(std::hypot(to.x-x,to.y-y)<1.1 && leg<Bends-1 && !(leg==Gate && h->x<at::SX(684.) && far>5.)) ++leg;
            if(leg==Bends-1) { inside=true; leads=0.; }
            return;
        }
    }
    if(leg>0) {                                                                     // back to the square, by the way it came
        const Dot& to=Way[size_t(leg-1)]; Set(Act::Go); mind=-1; Go(to.x,to.y,3.,s,dt,.6); if(std::hypot(to.x-x,to.y-y)<1.) --leg;
        return;
    }
    stands+=dt; shy=std::max(0.,shy-dt);
    const Dot& at=Stand3[size_t(place)];
    if(h && far<17.) {
        // He is there! First a wave, then arms wide, and then: come along.
        met+=dt; mind=near; stands=0.;
        if(std::hypot(at.x-x,at.y-y)>3.5) { Set(Act::Go); Go(at.x,at.y,2.6,s,dt,2.); return; }
        Go(x,y,0.,s,dt); if(speed<.6) Face(std::atan2(h->y-y,h->x-x),dt);
        if(speed>.5) { Set(Act::Go); return; }
        if(!h->foot) { if(act!=Act::Cheer && act!=Act::Wave) Set(Act::Wave); else if(age>3.) Set(act==Act::Wave?Act::Cheer:Act::Wave); return; }
        if(met<2.6) Set(Act::Wave);
        else if(shy<=0. && met>(far<3.4?7.5:4.6) && place==0 && far<10.) { leads=1.; leg=1; tired=0.; met=0.; }
        else if(far<3.4) { if(act!=Act::Open && act!=Act::Laugh && act!=Act::Dance) Set(Act::Open); else if(age>3.6) Set(act==Act::Open?Act::Laugh:act==Act::Laugh?Act::Dance:Act::Open); }
        else if(act!=Act::Come && act!=Act::Dance && act!=Act::Wave) Set(Act::Come);
        else if(age>3.2) Set(act==Act::Come?Act::Dance:act==Act::Dance?Act::Wave:Act::Come);
        return;
    }
    met=0.; mind=-1;
    // Nobody close by: a little walk over the square, a wave to the people, a dance.
    if(stands>19.+8.*Chance()) { stands=0.; place=(place+1+int(Chance()*2.))%3; }
    if(std::hypot(at.x-x,at.y-y)>1.2) { Set(Act::Go); Go(at.x,at.y,Walks,s,dt,.6); return; }
    Go(x,y,0.,s,dt); if(speed<.4) Face(Pi+(place-1)*.4,dt);
    if(speed>.5) Set(Act::Go); else if(act==Act::Go || age>4.2) { static constexpr Act all[]={Act::Wave,Act::Dance,Act::Stand,Act::Clap}; Set(all[size_t(turn++)%4]); }
}

void Zebra::Field(const Sees& s,int near,double far,double dt)
{
    const One* h=near>=0?&s.who[size_t(near)]:nullptr;
    // A feast: to whoever scored, when that is not too far; or right here.
    if(s.feast) cheer=std::min(cheer+dt,60.); else cheer=0.;
    if(cheer>.25) {
        const double fx=std::clamp(s.feastX,MidX-55.,MidX+55.),fy=std::clamp(s.feastY,-36.5,36.5),away=std::hypot(fx-x,fy-y); mind=near;
        if(away<44. && away>3.4) { Set(Act::Go); Go(fx,fy,Runs,s,dt,2.9); return; }
        Go(x,y,0.,s,dt); if(speed>.6) { Set(Act::Go); return; }
        if(h && far<20.) Face(std::atan2(h->y-y,h->x-x),dt);
        if(act!=Act::Cheer && act!=Act::Dance && act!=Act::Clap) Set(Act::Cheer); else if(age>2.8) Set(act==Act::Cheer?Act::Dance:act==Act::Dance?Act::Clap:Act::Cheer);
        return;
    }
    // Its place: beside the pitch, a little behind the ball; with music where it is seen; with engines behind the line, halfway.
    double tx=s.football?MidX+std::clamp((s.ballX-MidX)*.72,-40.,40.):s.music?MidX+14.:MidX-13.; const double line=s.drives?LineY-1.1:LineY;
    // Whoever stands there is not pushed aside, and whoever comes to it is met.
    const bool meets=h && h->foot && far<9. && h->speed<2.2 && h->y<-29. && shy<=0.;
    if(meets) { met+=dt; if(met<9.) tx=h->x+(x>h->x?2.:-2.); else if(met>14.) { shy=9.; met=0.; } } else met=std::max(0.,met-dt*.5);
    shy=std::max(0.,shy-dt);
    const double off=std::abs(tx-x),out=std::abs(line-y); const bool walks=act==Act::Go?off>.8 || out>.5:off>(meets?1.1:5.5) || out>1.6;
    if(dodge>0.) dodge-=dt;
    if(glee>5.6 && dodge<=0.) { Go(x,y,0.,s,dt); Set(Act::Cheer); if(h && far<9.) Face(std::atan2(h->y-y,h->x-x),dt); mind=near; return; }
    if(walks || dodge>0.) {
        // Back to the line first when it is on the grass; from far away it runs.
        Set(Act::Go); mind=-1; Go(tx,line,off>14. || out>6.?4.4:off>5.?3.:1.9,s,dt,.5); return;
    }
    Go(x,y,0.,s,dt);
    if(speed>.5) { Set(Act::Go); return; }
    const bool sees=h && h->foot && far<7.5; mind=sees?near:-1;
    const double bx=s.football?s.ballX:MidX,by=s.football?s.ballY:0.; Face(sees?std::atan2(h->y-y,h->x-x):std::atan2(by-y,bx-x),dt);
    if(sees && far<3.4 && meets) { if(act!=Act::Open && act!=Act::Laugh && act!=Act::Wave) Set(met<1.5?Act::Wave:Act::Open); else if(age>3.) Set(act==Act::Open?Act::Laugh:Act::Open); return; }
    if(act==Act::Go || age>3.4+(turn%3)*1.1) {
        static constexpr Act calm[]={Act::Clap,Act::Dance,Act::Point,Act::Wave,Act::Stand,Act::Clap},wild[]={Act::Cheer,Act::Clap,Act::Dance,Act::Point},song[]={Act::Dance,Act::Clap,Act::Dance,Act::Cheer};
        ++turn; Set(s.music?song[size_t(turn)%4]:s.heat>.5?wild[size_t(turn)%4]:calm[size_t(turn)%6]);
    }
}

void Zebra::Step(const Sees& s,double dt)
{
    if(s.many<=0) { on=false; return; }
    age+=dt;
    // Whoever is nearest to it; and where most of the fun is: inside as soon as one of them is.
    const auto nearest=[&](double& far) { int best=-1; far=1e9; for(int i=0;i<s.many;i++) { const double d=std::hypot(s.who[size_t(i)].x-x,s.who[size_t(i)].y-y); if(d<far) { far=d; best=i; } } return best; };
    double far=1e9; int near=nearest(far);
    bool in=false,square=false; double least=1e9;
    for(int i=0;i<s.many;i++) { const One& h=s.who[size_t(i)]; const bool bowl=std::abs(h.x-MidX)<(inside?64.:58.) && std::abs(h.y)<66.; in|=bowl; square|=!bowl && h.x>at::SX(640.) && h.x<at::SX(692.) && std::abs(h.y)<85.; least=std::min(least,std::hypot(h.x-672.,h.y)); }
    if(!on) { on=true; const unsigned keep=dice; *this=Zebra(); dice=keep; on=true; inside=in; leg=inside?Bends-1:0; x=inside?MidX-13.:Way[0].x; y=inside?LineY:Way[0].y; yaw=inside?Pi*.5:Pi; near=nearest(far); }
    if(held) { speed=0.; shy=std::max(shy,6.); met=0.; age=0.; act=Act::Laugh; return; }
    // Nobody sees it go: then it simply is where they are.
    if(in && !inside && leads<=0. && far>30.) { inside=true; leg=Bends-1; x=MidX-24.; y=LineY; speed=0.; near=nearest(far); }
    if(inside && !in && square && far>34. && least<60.) { inside=false; leg=0; place=0; x=Way[0].x; y=Way[0].y; yaw=Pi; speed=0.; met=leads=0.; near=nearest(far); }
    if(inside) { leads=0.; Field(s,near,far,dt); } else Square(s,near,far,dt);
    // Running right past it, that is worth a hop.
    glee=std::max(0.,glee-dt);
    if(near>=0 && far<1.9 && s.who[size_t(near)].foot && std::abs(s.who[size_t(near)].speed)>2.6 && glee<=0.) { ++passes; glee=7.; Set(Act::Cheer); }
}
}
}
