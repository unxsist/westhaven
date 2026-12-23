// The evenings of the stadium that are no football match, in the game: what stands on the pitch carries him, the trucks and cars see him, the
// sled holds him back, and at the drums his keys are drums. What happens there is decided in IslandAvond.cpp, on the PC that leads.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace
{
constexpr double Bottom1=Ground+.16;
int Spot1(const Game& g,const char* id) { for(size_t i=0;i<g.spots.size();i++) if(!std::strcmp(g.spots[i].id,id)) return int(i); return -1; }
}

avond::Kind Stadion::Of(Show what)
{
    switch(what) { case Show::Monster: return avond::Kind::Monster; case Show::CarBall: return avond::Kind::CarBall; case Show::Concert: return avond::Kind::Concert; case Show::Pull: return avond::Kind::Pull; default: return avond::Kind::None; }
}

double Stadion::Heap(double x,double y) const { return OnPitch(x,y,2.)?arena.Raised(x-PitchX,y):0.; }
bool Stadion::Icy(double x,double y,double z) const { return open && here && show==Show::Ice && OnPitch(x,y) && z<Ground+2.; }

bool Stadion::Solid(double x,double y,double z,double radius,const Pose* from) const
{
    if(!open || arena.kind==avond::Kind::None || !OnPitch(x,y,4.) || z>Ground+6.) return false;
    return arena.Solid(x-PitchX,y,z-Bottom1,radius,from?from->x-PitchX:1e6,from?from->y:0.);
}

// The two ramps of the monster trucks are there to fly from: over the edge he goes on the way they pointed (IslandDrive.cpp).
void Stadion::Kick(const Pose& from,const Pose& to,double dx,double dy,bool& on,bool& lip,double& slope) const
{
    if(!open || arena.kind!=avond::Kind::Monster || arena.rise<1. || std::abs(from.y)>5.2 || from.z>Ground+3.2) return;
    (void)dy; const double x=from.x-PitchX,s=x>0.?1.:-1.,in=-s*dx*(from.speed<0.?-1.:1.),ax=s*x,edge=s*(to.x-PitchX);
    if(in<.7 || ax<9.3 || ax>19.5 || std::abs(from.speed)<7.) return;
    on=true; lip=edge<10.; slope=in*(avond::Arena::Shape(avond::Kind::Monster,10.05,from.y)-avond::Arena::Shape(avond::Kind::Monster,11.05,from.y));
}

// At the drums: every direction is a drum, the button all of them after one another. The one to get in and out: he gets up.
void Stadion::Sticks(Game& g,Control& c)
{
    if(!drums) return;
    if(!open || show!=Show::Concert || g.active!=Foot || arena.kind!=avond::Kind::Concert) { drums=false; return; }
    if(c.use && sat>.4) { drums=false; c.use=false; Pose& p=g.fleet[Foot]; p.x=PitchX+avond::DrumX+1.4; p.y=avond::DrumY+1.2; p.yaw=2.6; p.speed=0.; return; }
    const bool now[5]={c.brake>.5 || c.go<-.5,c.jump,c.steer<-.5,c.steer>.5,c.go>.5};
    for(int i=0;i<5;i++) {
        held[i]=now[i]?held[i]+1./120.:0.;
        // Once when it goes down; and as long as it stays down it goes on by itself, on every half beat.
        const bool first=now[i] && !down[i],again=now[i] && held[i]>.36 && roll[i]!=int(arena.Beat()*2.);
        if(first || again) {
            roll[i]=int(arena.Beat()*2.); int which=i;
            if(i==1) { static const int fill[]={1,1,2,1,3,1,2,4}; which=fill[blow++%8]; }
            if(arena.Drum(me,which)>=0.) { ++presses; stick=which; }
        }
        down[i]=now[i];
    }
    c.go=c.brake=c.steer=0.; c.jump=c.boost=c.use=false;
}

void Stadion::Evening(Game& g,const Control& c,double dt)
{
    using avond::Him; using avond::People; using avond::MostRigs; using avond::SledX; using avond::DrumX; using avond::DrumY; using Evening1=avond::Kind;
    const Evening1 want=Of(show);
    if(arena.kind!=want) { arena.Start(want,uint32_t(std::fmod(g.time*131.,1.e6))+3u); won=arena.cups; said=0; drums=false; }
    // What there is to do here now; elsewhere and on another evening those places are not there.
    if(want!=nooks) {
        nooks=want; const int seat=Spot1(g,"stadion_drums"),ride=Spot1(g,"stadion_rijden");
        if(seat>=0) g.spots[size_t(seat)].reach=want==Evening1::Concert?1.9:0.;
        if(ride>=0) g.spots[size_t(ride)].reach=want==Evening1::Monster || want==Evening1::CarBall || want==Evening1::Pull?1.6:0.;
    }
    if(want==Evening1::None) return;
    if(g.used>=0 && g.used<int(g.spots.size())) {
        const char* id=g.spots[size_t(g.used)].id;
        if(!std::strcmp(id,"stadion_drums")) { drums=true; sat=0.; for(bool& b:down) b=true; }
        else if(!std::strcmp(id,"stadion_rijden")) {
            // A ride that belongs to this evening, ready on the pitch.
            const int which=FindModel(want==Evening1::Monster?"MonsterTruck":want==Evening1::Pull?"Tractor":"Buggy");
            if(which>0) {
                g.Summon(which); Pose& p=g.fleet[g.active]; const double back=.5*ModelAt(which).length;
                if(want==Evening1::Pull) { p.x=PitchX+SledX+4.6+back; p.y=0.; p.yaw=0.; } else { p.x=PitchX+(want==Evening1::Monster?-3.:-8.); p.y=-28.5+back*.4; p.yaw=1.5707963; }
                p.z=g.Floor(p.x,p.y,Ground+2.); p.speed=p.vz=p.pitch=p.bank=0.;
            }
        }
    }
    const Pose& p=g.Player(); const bool foot=g.active==Foot;
    const bool loose=!g.space.aboard && !g.Hauled() && !g.Swimming() && !g.skydive && !g.chute && !spare;
    if(drums) {
        sat+=dt; Pose& me2=g.fleet[Foot]; me2.x=PitchX+DrumX; me2.y=DrumY; me2.yaw=3.14159265; me2.speed=0.; me2.z=g.Floor(me2.x,me2.y,Ground+2.5); me2.vz=0.;
        g.framing.range=std::max(g.framing.range,2.6);
    }
    plays=false; since=0.;
    const auto fill=[&](Him& h,bool there,bool walks,double x,double y,double z,double yaw,double speed,double half,double nose,bool air) { h.here=there; h.foot=walks; h.x=x-PitchX; h.y=y; h.z=std::max(0.,z-Bottom1); h.yaw=yaw; h.speed=speed; h.half=half; h.nose=nose; h.air=air; };
    const bool near=std::abs(p.x-PitchX)<57. && std::abs(p.y)<39. && p.z<Ground+12.;
    Him& mine=arena.him[size_t(me)];
    fill(mine,near && loose && (foot || g.Driving()),foot,p.x,p.y,p.z,p.yaw,p.speed,foot?.3:g.Ride().width*.5,foot?.3:g.Ride().length*.5,g.airborne);
    mine.aim=p.speed<.7?c.viewYaw:p.yaw;
    if(pressed) { mine.press=true; if(!drums) ++presses; }
    pressed=false;
    for(int i=0;i<People;i++) if(i!=me) {
        Friend& f=friends[size_t(i)]; Him& h=arena.him[size_t(i)];
        fill(h,f.known && std::abs(f.x-PitchX)<57. && std::abs(f.y)<39.,f.foot,f.x,f.y,f.z,f.yaw,f.speed,f.half,f.nose,f.z>Ground+.9 && !f.foot && f.z>Bottom1+arena.Raised(f.x-PitchX,f.y)+.35);
        h.aim=f.yaw; if((f.presses&255)!=(heard[size_t(i)]&255)) { heard[size_t(i)]=f.presses; h.press=f.foot; }
    }
    arena.guest=!leads; arena.Step(dt);
    // The sled holds him back: the further the more.
    if(!foot) { const double most=arena.Hold(MostRigs+me,p.speed); Pose& q=g.fleet[g.active]; if(q.speed>most) q.speed+=(most-q.speed)*(1.-std::exp(-dt*28.)); }
    // What of it is his.
    const int fresh=std::min(int(arena.words.size()),arena.said-said); said=arena.said;
    for(size_t i=arena.words.size()-size_t(std::max(0,fresh));i<arena.words.size();i++) {
        const avond::Word& w=arena.words[i];
        if(!near) continue;
        if(w.what==avond::Says::Goal) { ++goals; ++g.goals; g.celebration=std::max(g.celebration,4.2); g.Announce(Toast::Goal,g.goals); g.sound=Cue::Goal; }
        if(w.what==avond::Says::Full || w.what==avond::Says::Big) g.celebration=std::max(g.celebration,2.4);
    }
    if(arena.cups!=won) { if(near) { ++cups; g.celebration=std::max(g.celebration,6.); } won=arena.cups; }
}
}
