#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace island
{
namespace
{
constexpr double Close=170., Off=230.;       // the teams come out when he is this near, and go home when he is this far
}

bool Stadion::OnPitch(double x,double y,double more) { return std::abs(x-PitchX)<voetbal::Long+3.2+more && std::abs(y)<voetbal::Wide+2.6+more; }
double Stadion::Mouth(double x,double y) { return std::abs(x-PitchX)<2.2?std::clamp((y+54.)/12.5,0.,1.):0.; }

void Stadion::Restart()
{
    // Another place on the map: the match goes on where it was, he is not in it.
    const Stadion was=*this;
    *this=Stadion();
    open=was.open; show=wish=was.show; team=was.team; keeper=was.keeper; number=was.number; cups=was.cups; wears=false; goals=was.goals; matches=was.matches; leads=was.leads; me=was.me; presses=was.presses; evenings=was.evenings; linked=was.linked; spare=was.spare; told=was.told; heard=was.heard; blows=was.blows; drummed=was.drummed; arena.cups=won=was.arena.cups;
}

std::string Stadion::Tell() const { char text[80]; std::snprintf(text,sizeof text,"%d,%d,%d,%d,%d",cups,goals,matches,number,team); return text; }
void Stadion::Read(const char* text)
{
    int v[5]={}; for(int i=0;i<5;i++) { char* end=nullptr; v[i]=int(std::strtol(text,&end,10)); if(end==text || (i<4 && *end!=',')) return; text=end+1; }
    cups=std::clamp(v[0],0,99999); goals=std::clamp(v[1],0,999999); matches=std::clamp(v[2],0,99999); if(v[3]>0 && v[3]<100) number=v[3]; team=v[4]==1;
}

bool Stadion::Can(Show what) const { return what<Show::Count && (evenings>>unsigned(what)&1u); }
void Stadion::Pull()
{
    for(int i=1;i<int(Show::Count);i++) { const Show next=Show((int(wish)+i)%int(Show::Count)); if(Can(next)) { Choose(next); return; } }
}
void Stadion::Take(int which)
{
    const bool same=wears && (which==0?team==0 && !keeper:which==1?keeper:team==1 && !keeper);
    if(which==1) keeper=!same; else { keeper=false; team=which==2; }
    wears=plays || !same || which==1;                              // the same one again: hang it back
}
void Stadion::Number()
{
    static const int all[]={10,7,9,11,14,1,3,5,8,23,99};
    int i=0; while(i<int(std::size(all)) && all[i]!=number) ++i;
    number=all[size_t(i+1)%std::size(all)];
}

void Stadion::Choose(Show what)
{
    if(!Can(what) || what==wish) return;
    wish=what; change=1.;
}

// With the ball at his feet, or on its way to him, the button that makes him jump is a kick. The one to get in and out always calls for it.
void Stadion::Listen(Game& g,Control& c)
{
    pressed=false;
    Sticks(g,c);
    if(open && here && arena.kind==avond::Kind::CarBall && g.active==Foot && c.jump && !g.airborne && std::hypot(arena.ball.x+PitchX-g.Player().x,arena.ball.y-g.Player().y)<avond::BallR+1.5) { pressed=true; c.jump=false; return; }
    if(!open || !plays || !Busy()) return;
    const voetbal::Human& h=Him(); const voetbal::Ball& b=match.ball; const int he=voetbal::Men+me;
    const bool his=b.holder==he,comes=b.holder<0 && (b.to==he || std::hypot(b.x-h.x,b.y-h.y)<2.4),guards=keeper && b.shot;
    if(c.jump && (his || comes || guards) && !g.airborne) { pressed=true; c.jump=false; }
    if(c.use && (his || g.Nearby()==Foot) && g.nook<0) { pressed=true; c.use=false; }
}

// The big ball waits beside the pitch while they play, and drops onto the centre spot for whoever drives onto the grass: then it is his turn.
// The small one of the old goalkeeper lies by the benches, for him and his dog.
void Stadion::Balls(Game& g)
{
    if(big<0) for(int i=0;i<int(g.props.size());i++) {
        const Prop& toy=g.props[size_t(i)]; if(toy.kind!=Toy::Football || std::abs(toy.hx-PitchX)>70. || std::abs(toy.hy)>45.) continue;
        if(toy.size>.6 && big<0) big=i; else if(toy.size<.6 && small<0) small=i;
    }
    const auto lay=[&](int which,double x,double y,double high) {
        Prop& toy=g.props[size_t(which)];
        toy.hx=x; toy.hy=y; g.PutBack(toy);
        if(toy.body>=0 && high>0.) { g.bodies.bodies[size_t(toy.body)].x.z+=high; g.bodies.Moved(toy.body); g.bodies.Wake(toy.body); toy.z+=high; toy.awake=true; }
    };
    if(small>=0 && std::abs(g.props[size_t(small)].hy)<1.) lay(small,PitchX+3.,-38.2,0.);
    if(big<0) return;
    const bool want=match.phase==voetbal::Phase::Aside && g.active!=Foot;
    const double x=want?PitchX:PitchX-57.4,y=want?0.:24.;
    if(std::hypot(g.props[size_t(big)].hx-x,g.props[size_t(big)].hy-y)>.5) lay(big,x,y,want?4.:.4);
}

void Stadion::Football(Game& g,const Control& c,double dt)
{
    using namespace voetbal;
    const Pose& p=g.Player();
    const bool walks=g.active==Foot && !g.space.aboard && !g.Hauled() && !g.Swimming() && !g.skydive && !g.chute;
    const double bottom=Ground+.16;
    Human& h=match.humans[size_t(me)];
    const bool on=walks && !spare && OnPitch(p.x,p.y,plays?1.4:0.) && p.z<bottom+2.6 && match.phase!=Phase::Empty;
    if(on!=plays) { plays=on; since=0.; } else since+=dt;
    wears|=on;
    h.here=on; h.team=team; h.keeper=keeper;
    h.x=p.x-PitchX; h.y=p.y; h.z=std::max(0.,p.z-bottom); h.yaw=p.yaw; h.speed=std::max(0.,p.speed);
    h.aim=p.speed<.7?c.viewYaw:p.yaw;
    if(pressed && on) { h.press=true; ++presses; }
    pressed=false;
    for(int i=0;i<Humans;i++) {
        if(i==me) continue;
        Friend& f=friends[size_t(i)]; Human& o=match.humans[size_t(i)];
        o.here=f.here && OnPitch(f.x,f.y); o.team=f.team; o.keeper=f.keeper; o.x=f.x-PitchX; o.y=f.y; o.z=std::max(0.,f.z-bottom); o.yaw=o.aim=f.yaw; o.speed=f.speed; o.press|=o.here && (f.presses&255)!=(heard[size_t(i)]&255); heard[size_t(i)]=f.presses;
    }
    // What drives here, and the big ball: they hop aside for it.
    match.cars.clear();
    if(!walks && g.active!=Foot && std::abs(p.x-PitchX)<70. && std::abs(p.y)<46. && p.z<bottom+3.5) match.cars.push_back({p.x-PitchX,p.y,p.yaw,p.speed,g.Ride().width*.5,g.Ride().length*.5,true});
    for(const Prop& toy:g.props) if(toy.kind==Toy::Football && toy.awake && std::abs(toy.x-PitchX)<60. && std::abs(toy.y)<40. && std::hypot(toy.vx,toy.vy)>1.) match.cars.push_back({toy.x-PitchX,toy.y,std::atan2(toy.vy,toy.vx),std::hypot(toy.vx,toy.vy),toy.size,toy.size,false});
    Balls(g);
    const int cup=match.cups,matchesWas=match.matches;
    match.guest=!leads;
    if(leads && show==Show::Penalties && match.phase!=Phase::Penalties && match.phase!=Phase::Goal && match.phase!=Phase::Cup && match.phase!=Phase::Aside) match.Start(Phase::Penalties);
    if(leads && show!=Show::Penalties && match.phase==Phase::Penalties) match.Start(Phase::Kickoff);
    match.Step(dt);
    // The nets in the goals are those of the old goalkeeper: they are drawn from there.
    for(int s=0;s<2;s++) if(match.net[s].hits!=nets[s]) { nets[s]=match.net[s].hits; auto& n=g.keeper.net[s]; n.x=PitchX+match.net[s].x; n.y=match.net[s].y; n.z=bottom+match.net[s].z; n.push=match.net[s].push; ++n.hits; }
    if(match.cups>cup) ++cups;
    if(match.matches>matchesWas) ++matches;
    // Whoever draws this empties the list once a picture; there may be more steps than that.
    const int fresh=std::min(int(match.words.size()),match.said-told2); told2=match.said;
    for(size_t k=match.words.size()-size_t(std::max(0,fresh));k<match.words.size();k++) {
        const Word& w=match.words[k];
        if(w.what!=Says::Goal || !on) continue;
        // His team scored: the whole island knows how to be glad about that.
        if(w.who==Men+me) ++goals;
        ++g.goals; g.celebration=std::max(g.celebration,5.8); g.Announce(Toast::Goal,g.goals); g.sound=Cue::Goal;
    }
    if(on) {
        // A little further away and from a little higher, so that he sees who is free.
        const double in=std::clamp(since/1.6,0.,1.),k=in*in*(3.-2.*in);
        g.framing.range=std::max(g.framing.range,3.4*k); g.framing.pitch=std::max(g.framing.pitch,.10*k);
    }
}

// A small ball lies in the cage. In either little goal it counts, and drops back into the middle; and whoever takes it out finds it back there later.
void Stadion::Cage(Game& g,double dt)
{
    if(!caged) return;
    if(cage<0 || cage>=int(g.props.size())) {
        cage=-1; for(int i=0;i<int(g.props.size());i++) if(g.props[size_t(i)].kind==Toy::Football && std::hypot(g.props[size_t(i)].hx-CageX,g.props[size_t(i)].hy-CageY)<1.) cage=i;
        if(cage<0) { caged=false; return; }
    }
    Prop& toy=g.props[size_t(cage)]; if(toy.body<0) return;
    const double out=std::abs(toy.y-CageY)-CageLong; bool back=false;
    if(cageWait>0.) { cageWait-=dt; back=cageWait<=0.; }
    else if(out>.10 && out<1.1 && std::abs(toy.x-CageX)<.95 && toy.z<Ground+1.4) { ++cageGoals; cageSide=toy.y<CageY?0:1; cageWait=1.5; g.celebration=std::max(g.celebration,2.2); }
    else if((std::abs(toy.x-CageX)>CageWide+.4 || out>1.2) && toy.rest>7.) back=true;
    if(back) { g.PutBack(toy); g.bodies.bodies[size_t(toy.body)].x.z+=1.1; g.bodies.Moved(toy.body); g.bodies.Wake(toy.body); toy.z+=1.1; toy.awake=true; cageWait=0.; }
}

// A loose ball near his dog: it goes after it with its ears flat, noses it back to him, and is proud. Not all the time: it remains his match.
bool Stadion::Hound(Game& g,Pet& dog,double dt)
{
    using namespace voetbal;
    const Pose& he=g.fleet[Foot]; const double x=dog.x-PitchX,y=dog.y; auto& h=match.hound;
    if(!open || !here || !leads || !plays || !Busy() || !dog.on || g.active!=Foot || !OnPitch(dog.x,dog.y,2.)) { h.here=runs=false; return false; }
    h.here=true; h.x=x+.45*std::cos(dog.yaw); h.y=y+.45*std::sin(dog.yaw); h.yaw=dog.yaw; keen=std::max(0.,keen-dt);
    const Ball& b=match.ball; const double far=std::hypot(b.x-h.x,b.y-h.y); const bool loose=match.phase==Phase::Play && !b.net && b.holder!=Men+me && std::abs(b.x)<Long+1. && std::abs(b.y)<Wide+1.;
    if(!runs) {
        if(keen>0. || !loose || b.holder>=0 || b.shot || far>16. || std::hypot(b.x-(he.x-PitchX),b.y-he.y)<3.) return false;
        runs=true; ran=0.; dog.Quiet(); dog.Speak(1,1.35);
    }
    ran+=dt;
    const bool did=h.shy>2.3;                                                      // it had it just now
    if(did || !loose || ran>6. || far>26.) { runs=false; keen=did?22.+20.*dog.Rand():8.; if(did) { dog.Speak(2,1.5); dog.doing=Pet::Doing::Nothing; } return false; }
    dog.doing=Pet::Doing::Nothing; dog.Look(b.x+PitchX,b.y,Ground+.4); dog.mood.wag=1.; dog.mood.alert=.6;
    const double lead=std::min(.6,far*.07);
    dog.Walk(g,PitchX+b.x+b.vx*lead,b.y+b.vy*lead,far>1.?10.5:std::max(2.5,std::hypot(b.vx,b.vy)+2.*far),dt,false);
    return true;
}

void Stadion::Step(Game& g,const Control& c,double dt)
{
    if(!open) return;
    Together(g,dt); Embrace(g,c);
    const Pose& p=g.Player();
    const double far=std::hypot(p.x-PitchX,p.y);
    if(!here && far<Close) { here=true; if(match.phase==voetbal::Phase::Empty) match.Open(unsigned(std::fmod(g.time*97.,1.e6))+11u); }
    if(here && far>Off) { here=plays=wears=drums=false; match.Close(); arena.Close(); trom.Restart(); }
    if(!here) return;
    trom.Step(dt); struck+=dt;
    Cage(g,dt);
    if(change>0.) {
        const double was=change; change=std::max(0.,change-dt/3.2);
        if(was>.5 && change<=.5) { show=wish; if(Busy() && leads) match.Start(show==Show::Penalties?voetbal::Phase::Penalties:voetbal::Phase::Kickoff); }
    }
    // Between two evenings the lights are out: then everything makes way.
    if(Busy()) { if(arena.kind!=avond::Kind::None || nooks!=avond::Kind::None) Evening(g,c,dt); Football(g,c,dt); }
    else { Evening(g,c,dt); plays=false; since=0.; for(voetbal::Human& h:match.humans) h.here=false; }
}
}
