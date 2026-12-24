// The kart track for two (IslandSpelKart.h).
#include "IslandSpelKart.h"
#include "IslandSim.h"
#include "IslandRace.h"
#include "IslandSpel.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace karts
{
constexpr double Round=6.28318530717958647692;
double Smooth(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
uint32_t Dice(uint32_t n) { n=(n^61u)^(n>>16); n*=9u; n^=n>>4; n*=0x27d4eb2du; return n^(n>>15); }
const Loop& Way() { return ArenaLoop(Arena::Oval); }
void At(double along,double lane,double& x,double& y,double& yaw) { const auto p=Way().At(along); x=p.x-lane*std::sin(p.yaw); y=p.y+lane*std::cos(p.yaw); yaw=p.yaw; }
double Off(double ax,double ay,double bx,double by) { return std::hypot(ax-bx,ay-by); }
// How far a point lies from the piece that somebody drove in this step: nobody drives through a balloon between two pictures.
double Along(double px,double py,double ax,double ay,double bx,double by) { const double dx=bx-ax,dy=by-ay,n=dx*dx+dy*dy,k=n>1e-9?std::clamp(((px-ax)*dx+(py-ay)*dy)/n,0.,1.):0.; return Off(px,py,ax+k*dx,ay+k*dy); }
void Ago(Bag& b,double now,double t) { b.Fix(std::clamp(t-now,-320.,320.),.01,2); }
double Ago(Unbag& b,double now) { return now+b.Fix(.01,2); }
}
using namespace karts;

void Karts::Row(int row,int across,double& x,double& y,double& yaw) { At(Way().length*(row+.42)/Rows,(across-1)*4.1,x,y,yaw); }
void Karts::Pad(int pad,double& x,double& y,double& yaw) { At(Way().length*(pad+.12)/Pads,(pad%2?1.:-1.)*3.4,x,y,yaw); }
void Karts::Duck(int duck,double& x,double& y,double& yaw,double& hop) const
{
    // A mother and four small ones, over the road and back again, on the second straight.
    const double t=now*.20-duck*.17,turn=t-std::floor(t),side=turn<.5?turn*4.-1.:3.-turn*4.; double along=0.; At(Way().length*.625+(duck?1.9*(duck%2?1.:-1.)*.3:0.),side*8.6,x,y,along);
    yaw=along+(turn<.5?1.:-1.)*Round*.25; hop=std::abs(std::sin(now*(duck?7.4:5.2)+duck))*(duck?.10:.16);
}

Karts::Item Karts::Holds(int row,int across,int place,int all) const
{
    const uint32_t d=Dice(uint32_t(row*3+across)+uint32_t(int64_t(std::floor(now/7.)))*31u)%100u; const double back=all>1?double(place-1)/double(all-1):.5;      // 0: he leads, 1: he is last
    if(back<.25) return d<62u?Banaan:Zweef;
    if(back>.75) return d<48u?Raket:d<78u?Waterbom:Zweef;
    return d<30u?Banaan:d<55u?Waterbom:d<80u?Raket:Zweef;
}

double Karts::Whirl(int who) const { const double k=(now-riders[size_t(who)].spun)/Spin; return k<0. || k>=1.?0.:Round*2.*(1.-(1.-k)*(1.-k)); }
double Karts::Hangs(int who) const
{
    const Rider& r=riders[size_t(who)]; const double s=now-r.lifted; if(s<0. || s>Lift) { const double q=now-r.quacked; return q>=0. && q<.5?.7*std::sin(q/.5*Round*.5):0.; }
    return High*Smooth(s/.7)*(1.-Smooth((s-Lift+.8)/.8))+.16*std::sin(s*5.)*Smooth(s/.7)*(1.-Smooth((s-Lift+.8)/.8));
}

// A weight on a spring that never swings through: it never jumps, whatever becomes of him in the meantime.
void Karts::Follows(double goal,double dt)
{
    constexpr double Rate=6.5; const double e=std::exp(-Rate*dt),off=rise-goal,n=(rose+Rate*off)*dt; rise=goal+(off+n)*e; rose=(rose-Rate*n)*e; if(goal==0. && std::abs(rise)+std::abs(rose)<1e-4) rise=rose=0.;
}
void Karts::Lens(double seat,double& up,double& back) const { const double own=Smooth(seat); up=rise*High*1.3*(1.-own)+(on?Hangs(Self)*own:0.); back=2.6*rise*(1.-own); }

void Karts::Shift(double by)
{
    for(Rider& r:riders) for(double* t:{&r.got,&r.spun,&r.rushed,&r.lifted,&r.wet,&r.quacked,&r.uses}) *t+=by;
    for(Skin& s:skins) s.at+=by;
    for(Bom& b:boms) b.t0+=by;
    for(auto& row:popped) for(double& t:row) t+=by;
    for(Took& t:took) t.at+=by;
}

// What he has in his hands goes off.
void Karts::Uses(int who,const Contest& race,double x,double y,double yaw,double speed)
{
    Rider& r=riders[size_t(who)]; const Item it=r.holds; r.holds=None; r.uses=now; if(it==None) return;
    if(who==Self) { ++used; last=it; urgent=true; }
    if(it==Raket) { r.rushed=now; r.rush=Rush; }
    if(it==Zweef) r.lifted=now;
    if(it==Banaan) {
        // Behind him, a little to the side; the oldest of his own goes away.
        int mine=0; for(const Skin& s:skins) mine+=s.owner==who; if(mine>=SkinsEach) skins.erase(std::find_if(skins.begin(),skins.end(),[&](const Skin& s) { return s.owner==who; }));
        const double side=(int(next)%3-1)*.7; skins.push_back({who,next++,x-2.3*std::cos(yaw)-side*std::sin(yaw),y-2.3*std::sin(yaw)+side*std::cos(yaw),now});
    }
    if(it==Waterbom) {
        // To the nearest one in front of him, where that one will be when it comes down. Nobody there: a big splash on the road.
        const double own=who==Self?race.along:who>=Friends?race.racers[size_t(who-Friends)].along:0.; double best=95.; int target=-1; double tx=0.,ty=0.,tv=0.,tyaw=0.;
        for(size_t i=0;i<race.racers.size();i++) { const Racer& o=race.racers[i]; const int his=o.guest>=0?o.guest:Friends+int(i); const double d=o.along-own; if(his==who || d<2. || d>best || his>=Riders) continue; best=d; target=his; tx=o.p.x; ty=o.p.y; tv=o.p.speed; tyaw=o.p.yaw; }
        if(who!=Self && race.along-own>2. && race.along-own<best && now-me.wet>14.) { target=Self; }
        Bom b; b.owner=who; b.id=next++; b.t0=now; b.x0=x; b.y0=y; b.target=target; b.flies=.55+std::min(best,95.)/75.; b.x1=target>=0 && target!=Self?tx+std::cos(tyaw)*tv*b.flies:x+std::cos(yaw)*(speed*b.flies+22.); b.y1=target>=0 && target!=Self?ty+std::sin(tyaw)*tv*b.flies:y+std::sin(yaw)*(speed*b.flies+22.);
        boms.push_back(b); if(boms.size()>12) boms.erase(boms.begin());
    }
}

void Karts::Step(Game& g,Contest& race,Control& c,double dt)
{
    const bool goes=race.Active() && race.arena==Arena::Oval && g.active==Garage;
    if(!goes) { if(on) { const double was=rise,fast=rose; Clear(); rise=was; rose=fast; if(!race.Active()) g.kindness=0.; } if(rise!=0. || rose!=0.) Follows(0.,dt); return; }
    const double clock=g.words.on?g.words.clock:g.time;
    if(!on) { const double was=rise,fast=rose; Clear(); rise=was; rose=fast; on=true; clockWas=-1.; for(auto& row:popped) row.fill(-99.); }
    if(clockWas>=0. && std::abs(clock-clockWas-dt)>.5) Shift(clock-clockWas-dt);
    clockWas=now=clock; if(!race.shared) g.kindness=0.;
    Pose& p=g.fleet[g.active]; const double ox=p.x-p.speed*dt*std::cos(p.yaw),oy=p.y-p.speed*dt*std::sin(p.yaw); const bool runs=race.stage==Contest::Running;
    int all=int(race.racers.size())+1;
    // ---- What he touches.
    if(runs) {
        const bool up=Hangs(Self)>1.;
        for(int r=0;r<Rows;r++) for(int a=0;a<Across;a++) { if(!There(r,a)) continue; double x=0.,y=0.,yaw=0.; Row(r,a,x,y,yaw); if(Off(x,y,p.x,p.y)>30. || Along(x,y,ox,oy,p.x,p.y)>1.75) continue; Takes(r,a); ++pops; urgent=true; if(me.holds==None) { me.holds=Holds(r,a,race.place,all); me.got=now; } }
        for(int i=0;i<Pads;i++) { double x=0.,y=0.,yaw=0.; Pad(i,x,y,yaw); if(!up && now>me.rushed+me.rush && Along(x,y,ox,oy,p.x,p.y)<1.9) { me.rushed=now; me.rush=PadRush; urgent=true; } }
        for(int i=0;i<Ducks;i++) { double x=0.,y=0.,yaw=0.,hop=0.; Duck(i,x,y,yaw,hop); if(!up && now-me.quacked>1.6 && Along(x,y,ox,oy,p.x,p.y)<(i?1.35:1.9)) { me.quacked=now; ++quacks; urgent=true; } }
        for(size_t i=0;i<skins.size();i++) { const Skin s=skins[i]; if(up || now-me.spun<Free || now-s.at<(s.owner==Self?1.2:.1) || Along(s.x,s.y,ox,oy,p.x,p.y)>1.35) continue;
            me.spun=now; me.hits++; me.rush=0.; urgent=true; if(s.owner!=Self) { std::rotate(took.begin(),took.end()-1,took.end()); took[0]={s.owner,s.id,now}; } skins.erase(skins.begin()+long(i)); break; }
        if(c.jump && me.holds!=None && now-me.got>.15) { c.jump=false; Uses(Self,race,p.x,p.y,p.yaw,p.speed); }
    }
    // ---- Water that comes down.
    for(Bom& b:boms) if(!b.burst && now>=b.t0+b.flies) { b.burst=true; if(b.target==Self && Hangs(Self)<1.) { me.wet=now; me.hits++; urgent=true; b.x1=p.x; b.y1=p.y; } else if(b.target>=Friends && b.target<Self) riders[size_t(b.target)].wet=now; }
    std::erase_if(boms,[&](const Bom& b) { return now>b.t0+b.flies+1.5; }); std::erase_if(skins,[&](const Skin& s) { return now-s.at>70.; });
    { const double s=now-me.lifted; Follows(s<0. || s>Lift?0.:Smooth(s/.6)*(1.-Smooth((s-Lift+.95)/.8)),dt); }        // down again a moment before he is
    // ---- What it does to him. Never for long, and he never stands still.
    if(Whirls(Self)) { c.go=p.speed<8.?.6:0.; c.steer=0.; c.boost=c.jump=false; c.brake=now-me.spun<.45 && p.speed>9.?.55:0.; c.up=0.; }
    if(Rushes(Self)>0.) { g.kindness+=.42; c.go=1.; c.brake=0.; }
    if(now-me.lifted<Lift) { g.kindness+=.08; c.jump=false; }
    if(now-me.wet<1.2) g.kindness-=.16;
    // ---- The children of the town: they find things as well, and use them a moment later. The two who are nearest behind him never lose him:
    // is he too far ahead, then they go round every peel and a rocket brings them back.
    double near1=-1.e9,near2=-1.e9; for(const Racer& q:race.racers) if(q.guest<0) { if(q.along>near1) { near2=near1; near1=q.along; } else near2=std::max(near2,q.along); }
    for(size_t i=0;i<race.racers.size() && i<size_t(Rivals);i++) {
        Racer& q=race.racers[i]; if(q.guest>=0) continue; const int who=Friends+int(i); Rider& r=riders[size_t(who)]; if(!runs) continue;
        const double lags=race.along-q.along; const bool keen=lags>26. && q.along>=near2; if(keen && lags>32. && now>r.rushed+r.rush+.7) { r.rushed=now; r.rush=Rush; }
        const bool up=Hangs(who)>1. || keen; const double qx=q.p.x-q.p.speed*dt*std::cos(q.p.yaw),qy=q.p.y-q.p.speed*dt*std::sin(q.p.yaw);
        if(r.holds==None && now-r.uses>4.) for(int k=0;k<Rows;k++) for(int a=0;a<Across;a++) { double x=0.,y=0.,yaw=0.; Row(k,a,x,y,yaw); if(!There(k,a) || Off(x,y,q.p.x,q.p.y)>20. || Along(x,y,qx,qy,q.p.x,q.p.y)>1.4) continue; Takes(k,a); int place=1; for(const Racer& o:race.racers) place+=o.along>q.along; place+=race.along>q.along; r.holds=Holds(k,a,place,all); r.got=now+1.+4.*Part(); }
        if(r.holds!=None && now>r.got) Uses(who,race,q.p.x,q.p.y,q.p.yaw,q.p.speed);
        for(size_t k=0;k<skins.size();k++) { const Skin& s=skins[k]; if(up || now-r.spun<Free || now-s.at<(s.owner==who?1.2:.1) || Along(s.x,s.y,qx,qy,q.p.x,q.p.y)>1.3) continue; r.spun=now; r.hits++; r.rush=0.; skins.erase(skins.begin()+long(k)); break; }
        if(Whirls(who)) q.p.speed=std::max(8.,q.p.speed-26.*dt);
        if(Rushes(who)>0.) q.bumpX=std::max(q.bumpX,q.top*.28);
        if(now-r.wet<1.2 && !keen) q.p.speed=std::max(9.,q.p.speed-9.*dt);
    }
}

void Karts::Tells(Game& g,Spel& s)
{
    if(!on) return;
    const double clock=g.words.clock; if(!urgent && !s.Due(Spel::Kart,clock,.12)) return;
    urgent=false;
    Bag b; b.Byte(uint32_t(me.holds)); for(double t:{me.spun,me.rushed,me.lifted,me.wet,me.quacked}) Ago(b,clock,t); b.Fix(me.rush,.05,1);
    // The balloons he took a moment ago, his peels, the peels he drove over, and his last bag of water.
    int n=0; Bag few; for(int r=0;r<Rows && n<6;r++) for(int a=0;a<Across && n<6;a++) if(clock-popped[size_t(r)][size_t(a)]<2.) { few.Byte(uint32_t(r*Across+a)); Ago(few,clock,popped[size_t(r)][size_t(a)]); n++; }
    b.Byte(uint32_t(n)); b.bytes+=few.bytes; n=0; few=Bag(); for(const Skin& k:skins) if(k.owner==Self && n<SkinsEach) { few.Byte(k.id).Fix(k.x,.01,3).Fix(k.y,.01,3); Ago(few,clock,k.at); n++; }
    b.Byte(uint32_t(n)); b.bytes+=few.bytes; n=0; few=Bag(); for(const Took& t:took) if(clock-t.at<4.) { few.Byte(uint32_t(t.owner)).Byte(t.id); n++; }
    b.Byte(uint32_t(n)); b.bytes+=few.bytes; const Bom* w=nullptr; for(const Bom& k:boms) if(k.owner==Self) w=&k;
    b.Byte(w?1u:0u); if(w) { b.Byte(w->id).Byte(w->target==Self?uint32_t(g.words.me):w->target<0?255u:uint32_t(w->target)).Fix(w->flies,.01,2); Ago(b,clock,w->t0); b.Fix(w->x0,.01,3).Fix(w->y0,.01,3).Fix(w->x1,.01,3).Fix(w->y1,.01,3); }
    s.Say(Spel::Kart,b);
}

void Karts::Hears(Game& g,const Spel& s)
{
    if(!on) return;
    const double clock=g.words.clock;
    for(int who=0;who<Friends;who++) {
        const auto* h=g.words.There(who)?s.Last(who,Spel::Kart,clock,1.5):nullptr; if(!h) { std::erase_if(skins,[&](const Skin& k) { return k.owner==who; }); riders[size_t(who)].holds=None; continue; }
        Rider& r=riders[size_t(who)]; if(h->at<=r.got) continue;
        const double at=h->at; Unbag b(h->bytes); Rider q=r; q.got=at; q.holds=Item(std::min<uint32_t>(b.Byte(),uint32_t(Items)-1u));
        for(double* t:{&q.spun,&q.rushed,&q.lifted,&q.wet,&q.quacked}) *t=Ago(b,at);
        q.rush=b.Fix(.05,1);
        struct Pop { uint32_t which; double t; }; std::vector<Pop> gone; std::vector<Skin> his; std::vector<std::pair<uint32_t,uint32_t>> ate; Bom w;
        uint32_t n=b.Byte(); for(uint32_t i=0;i<n && i<6u && b.ok;i++) { const uint32_t k=b.Byte(); gone.push_back({k,Ago(b,at)}); }
        n=b.Byte(); for(uint32_t i=0;i<n && i<uint32_t(SkinsEach) && b.ok;i++) { Skin k; k.owner=who; k.id=uint8_t(b.Byte()); k.x=b.Fix(.01,3); k.y=b.Fix(.01,3); k.at=Ago(b,at); his.push_back(k); }
        n=b.Byte(); for(uint32_t i=0;i<n && i<4u && b.ok;i++) { const uint32_t o=b.Byte(); ate.push_back({o,b.Byte()}); }
        const bool throws=b.Byte()==1u; if(throws) { w.owner=who; w.id=uint8_t(b.Byte()); const uint32_t t=b.Byte(); w.target=t==255u?-1:int(t)==g.words.me?int(Self):t<8u?int(t):-1; w.flies=std::clamp(b.Fix(.01,2),.2,3.); w.t0=Ago(b,at); w.x0=b.Fix(.01,3); w.y0=b.Fix(.01,3); w.x1=b.Fix(.01,3); w.y1=b.Fix(.01,3); }
        if(!b.End()) continue;
        r=q; for(const Pop& k:gone) if(k.which<uint32_t(Rows*Across)) { double& t=popped[size_t(k.which/uint32_t(Across))][size_t(k.which%uint32_t(Across))]; t=std::max(t,std::min(k.t,clock)); }
        // His peels as he tells them, without the ones I or somebody else drove over a moment ago.
        std::erase_if(skins,[&](const Skin& k) { return k.owner==who; }); for(const Skin& k:his) { bool eaten=false; for(const Took& t:took) eaten|=t.owner==who && t.id==k.id && clock-t.at<4.; if(!eaten) skins.push_back(k); }
        for(const auto& [o,id]:ate) std::erase_if(skins,[&,owner=int(o)==g.words.me?int(Self):int(o),what=id](const Skin& k) { return k.owner==owner && k.id==uint8_t(what); });
        if(throws && clock-w.t0<w.flies+1.) { bool known=false; for(const Bom& k:boms) known|=k.owner==who && k.id==w.id; if(!known) boms.push_back(w); }
    }
}
}
