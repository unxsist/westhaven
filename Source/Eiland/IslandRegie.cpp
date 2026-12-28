// The hidden director, and the stage every story plays on. See IslandRegie.h.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include "IslandShape.h"
#include "IslandRegieSpul.h"
#include "IslandGeheim.h"
#include "IslandWeet.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace island
{
namespace regie
{
// ---------------------------------------------------------------- tools for a script
double Spring(double t) { if(t<=0.) return 0.; if(t>=1.) return 1.; return 1.-std::exp(-6.2*t)*std::cos(11.*t)*(1.-t); }
double Bounce(double t)
{
    if(t<=0.) return 1.;
    if(t>=1.) return 0.;
    if(t<.5) { const double u=t/.5; return 1.-u*u; }
    if(t<.8) { const double u=(t-.5)/.3; return .26*4.*u*(1.-u); }
    const double u=(t-.8)/.2; return .07*4.*u*(1.-u);
}
double Angle(double a) { return std::remainder(a,2.*Pi); }

int Me(const Game& g) { return g.words.on && g.words.me>=0 && g.words.me<Most?g.words.me:0; }
Body Who(const Game& g,int slot)
{
    Body b; if(slot<0 || slot>=Most) return b;
    if(slot==Me(g)) {
        const Pose p=g.Real(); b.here=true; b.x=p.x; b.y=p.y; b.z=p.z; b.yaw=p.yaw; b.speed=std::abs(p.speed); b.rides=g.active!=Foot; b.swims=g.Swimming(); b.flies=g.Aloft() && g.airborne;
        b.length=b.rides?g.Ride().length:.5; b.high=b.rides?std::clamp(g.Ride().length*.4,1.4,3.4):1.3; return b;
    }
    const auto& f=g.company.all[size_t(slot)]; if(!f.here || !g.words.There(slot)) return b;
    b.here=true; b.x=f.x; b.y=f.y; b.z=f.z; b.yaw=f.yaw; b.speed=std::hypot(f.vx,f.vy); b.rides=f.rides || f.guest; b.swims=f.swims; b.flies=f.aloft; b.high=b.rides?std::max(1.4,f.high):1.3; b.length=f.length; return b;
}

bool Dry(double x,double y,double* z)
{
    const double h=Terrain(x,y); if(h<.5 || shape::Stream(x,y)<1.25) return false;
    if(z) *z=h;
    return true;
}
bool Sees(const Game& g,double x,double y,double z)
{
    const Pose me=g.Real(); const double ez=me.z+2.4,whole=std::hypot(x-me.x,y-me.y);
    for(double d=6.;d<std::min(whole-7.,600.);d+=d<120.?5.:18.) {
        const double u=d/whole,px=me.x+(x-me.x)*u,py=me.y+(y-me.y)*u,pz=ez+(z-ez)*u;
        if(Terrain(px,py)>pz || (d<220. && g.Obstructed(px,py,pz-.4,.35,.8))) return false;
    }
    return true;
}
bool OnWay(const Game& g,double x,double y,double radius)
{
    double away=0.,z=0.,along=0.; int which=0;
    if(RoadNear(x,y,radius+9.,away,z,which,along) && away<radius+CountryRoads()[size_t(which)].half+1.) return true;
    if(TrackDistance(x,y)<radius+TrackWidth*.5+1.) return true;
    if(g.paved) { if(g.paved(x,y,Surface(x,y))) return true; for(int k=0;k<8;k++) { const double a=k*Pi*.25,px=x+radius*std::cos(a),py=y+radius*std::sin(a); if(g.paved(px,py,Surface(px,py))) return true; } }
    return false;
}
bool Flat(const Game& g,double x,double y,double radius,double bend,double& z)
{
    if(!Dry(x,y) || Reserved(x,y)) return false;
    z=Surface(x,y); if(z<.6 || std::abs(g.Floor(x,y,z+30.)-z)>.3 || std::abs(z-Terrain(x,y))>.4) return false;       // not under a roof and not on a bridge
    const Pose far{1.e6,1.e6}; const double grid=std::max(1.6,radius/3.);
    for(double r=0.;r<=radius+.01;r+=grid) {
        const int n=r<.1?1:std::max(6,int(2.*Pi*r/grid));
        for(int k=0;k<n;k++) {
            const double a=k*2.*Pi/n,px=x+r*std::cos(a),py=y+r*std::sin(a); if(!Dry(px,py)) return false;
            const double h=g.Floor(px,py,z+1.6); if(std::abs(h-z)>bend) return false;
            if(g.Obstructed(px,py,h+.06,grid*.62,3.2) || g.crash.Post(far,px,py,h+.06,grid*.62)) return false;
        }
    }
    return true;
}
bool Roomy(const Game& g,double x,double y,double radius)
{
    for(int k=0;k<Most;k++) { const Body b=Who(g,k); if(b.here && std::hypot(b.x-x,b.y-y)<radius+b.length*.5) return false; }
    for(int v=1;v<VehicleCount;v++) if(g.present[size_t(v)] && std::hypot(g.fleet[size_t(v)].x-x,g.fleet[size_t(v)].y-y)<radius+3.) return false;
    return true;
}
bool Walks(const Game& g,double x0,double y0,double x1,double y1)
{
    const double far=std::hypot(x1-x0,y1-y0); double z=Surface(x0,y0); const Pose away{1.e6,1.e6};
    for(double d=0.;d<=far;d+=.8) { const double u=far>0.?d/far:0.,x=x0+(x1-x0)*u,y=y0+(y1-y0)*u,h=g.Floor(x,y,z+.8); if(!Dry(x,y) || std::abs(h-z)>.55 || g.Obstructed(x,y,h+.06,.4) || g.crash.Post(away,x,y,h+.06,.4)) return false; z=h; }
    return true;
}
bool Comes(const Game& g,double x0,double y0,double x1,double y1,double close,V* by)
{
    const double far=std::hypot(x1-x0,y1-y0),u=far>close?(far-close)/far:0.,way=std::atan2(y1-y0,x1-x0); const V e{x0+(x1-x0)*u,y0+(y1-y0)*u,0.}; if(by) *by=e;
    if(Walks(g,x0,y0,e.x,e.y)) return true;
    for(double d:{.5,.3,.75}) for(double b:{.45,-.45,.85,-.85,1.25,-1.25}) { const V p{x0+far*d*std::cos(way+b),y0+far*d*std::sin(way+b),0.}; if(Walks(g,x0,y0,p.x,p.y) && Walks(g,p.x,p.y,e.x,e.y)) { if(by) *by=p; return true; } }
    return false;
}
V Hands(const Game& g,int who,double bob)
{
    const Body b=Who(g,who); return {b.x+.12*std::cos(b.yaw),b.y+.12*std::sin(b.yaw),b.z+b.high+(b.rides?.35:.42)+.05*std::sin(bob)};
}
bool Aboard(Regie& r,Act& a,const Game& g,double x,double y,double wait,bool& left)
{
    const double t=r.T(a); const int in=r.Riders(a); left=false; int near=0; for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && std::hypot(b.x-x,b.y-y)<45.) near++;
    if(in==0) { a.boards=-1.; left=t>wait || (t>14. && a.lonely>12.); return false; }
    if(a.boards<0. || a.boards>t) a.boards=t;
    return t-a.boards>(near>in?9.:1.6);          // whoever is still on the way gets a moment
}
Range Reach(const Game& g,const Regie& r)
{
    const double v=std::min(r.pace,45.); (void)g;
    return {26.+3.2*v,48.+6.*v};
}
bool Bay(const Game& g,Regie& r,double round,double deep,Cove& c)
{
    // From the beach near him out to the water: a round of open sea that is deep enough everywhere, and a beach he can walk on.
    const Body me=Who(g,Me(g)); if(me.z>40.) return false;
    const double eye=r.look<1.e8?r.look:me.yaw;
    for(int k=0;k<10;k++) {
        const double a=eye+(k%2?-1.:1.)*(.10+.09*double(k/2)); double shore=-1.;
        const bool afloat=Terrain(me.x,me.y)<-.4;
        if(!afloat) { for(double d=6.;d<170.;d+=3.) if(Terrain(me.x+d*std::cos(a),me.y+d*std::sin(a))<-.15) { shore=d; break; } }
        else for(double d=6.;d<190.;d+=3.) if(Terrain(me.x+d*std::cos(a),me.y+d*std::sin(a))>.4) { shore=d; break; }
        if(shore<0.) continue;
        const double way=afloat?a+Pi:a,sx=me.x+shore*std::cos(a),sy=me.y+shore*std::sin(a);
        double z=0.; bool beach=false; double bx=0.,by=0.;
        for(double d=2.;d<14. && !beach;d+=1.5) { bx=sx-d*std::cos(way); by=sy-d*std::sin(way); beach=Terrain(bx,by)>.45 && Terrain(bx,by)<4. && !g.Obstructed(bx,by,Terrain(bx,by)+.1,1.2) && std::abs(g.Floor(bx,by,Terrain(bx,by)+20.)-Terrain(bx,by))<.3; z=Terrain(bx,by); }
        if(!beach || z>4. || OnWay(g,bx,by,3.)) continue;
        for(double far=round+12.;far<round+64.;far+=8.) {
            const double cx=bx+far*std::cos(way),cy=by+far*std::sin(way); bool open=true;
            for(int n=0;open && n<18;n++) for(double part:{1.18,.62}) { const double t=n*Pi/9.,px=cx+round*part*std::cos(t),py=cy+round*part*std::sin(t); if(Terrain(px,py)>-deep || g.Obstructed(px,py,.3,3.,6.) || Surface(px,py)>.3) { open=false; break; } }
            if(!open || Terrain(cx,cy)>-deep) continue;
            // The way from the beach to the round is water too.
            bool wet=true; for(double d=10.;wet && d<far-round*.8;d+=3.) { const double px=bx+d*std::cos(way),py=by+d*std::sin(way); wet=Terrain(px,py)<(d<16.?.2:-.2) && !g.Obstructed(px,py,.3,2.,4.); }
            if(!wet) continue;
            if(!Sees(g,cx,cy,5.)) continue;
            c.cx=cx; c.cy=cy; c.round=round; c.sx=bx; c.sy=by; c.out=way; return true;
        }
    }
    return false;
}
}
using namespace regie;

// ---------------------------------------------------------------- what stays
// "1;day;tonight;gifts;story:times,...;pictures in the sky;secrets;what the island remembers". Whatever is damaged counts as nothing.
std::string Regie::Save() const
{
    char b[96]; std::snprintf(b,sizeof b,"1;%d;%llx;%llx;",day,static_cast<unsigned long long>(tonight),static_cast<unsigned long long>(gifts)); std::string s=b;
    for(size_t k=0;k<seen.size();k++) if(seen[k]) { std::snprintf(b,sizeof b,"%zu:%d,",k,int(seen[k])); s+=b; }
    s+=";"; for(uint8_t k:sky) { std::snprintf(b,sizeof b,"%d,",int(k)); s+=b; }
    s+=";"; if(geheim) s+=geheim->Save();
    s+=";"; if(weet) s+=weet->Save();
    return s;
}
void Regie::Load(const std::string& words)
{
    std::array<std::string,8> part1; size_t n=0; for(char c:words) { if(c==';') { if(++n>=part1.size()) break; } else if(part1[n].size()<600) part1[n].push_back(c); }
    if(part1[0]!="1") return;
    day=int(std::strtol(part1[1].c_str(),nullptr,10)); tonight=std::strtoull(part1[2].c_str(),nullptr,16); gifts=std::strtoull(part1[3].c_str(),nullptr,16)&((uint64_t(1)<<int(Gift::Count))-1u);
    const char* p=part1[4].c_str(); while(*p) { char* e=nullptr; const long k=std::strtol(p,&e,10); if(e==p || *e!=':') break; p=e+1; const long t=std::strtol(p,&e,10); if(e==p) break; if(k>=0 && k<long(seen.size())) seen[size_t(k)]=uint8_t(std::clamp(t,0L,250L)); p=*e==','?e+1:e; if(*e && *e!=',') break; }
    sky.clear(); p=part1[5].c_str(); while(*p && sky.size()<24) { char* e=nullptr; const long k=std::strtol(p,&e,10); if(e==p) break; if(k>=0 && k<64) sky.push_back(uint8_t(k)); p=*e==','?e+1:e; if(*e && *e!=',') break; }
    if(!part1[6].empty()) { geheim=std::make_shared<Geheim>(); geheim->Load(part1[6]); }
    if(!part1[7].empty()) { weet=std::make_shared<Weet>(); weet->Load(part1[7]); }
}
void Regie::Restart()
{
    // The island starts anew: whoever sat somewhere stands on his feet, and what was going on in his own game is over. What he knows, he knows.
    part=Part(); mine=nook=Act(); scene.Clear(); moments.clear(); can=Can(); canOf=-1; peeping=false; rest=std::max(rest,40.); free=0.; hr=0.; if(geheim) { geheim->wisp={}; geheim->Shut(); }
    if(weet) { weet->dolls=weet->balloons=0; weet->fan={}; weet->trail={}; }
}
void Regie::Give(Gift k)
{
    if(!Has(k)) { gifts|=uint64_t(1)<<int(k); changed=true; }
    if(weet) weet->Did(*this,int(k));
}

// ---------------------------------------------------------------- for the scripts
Act* Regie::ActOf(int owner)
{
    if(owner<0 || owner>=2*Most) return nullptr;
    const bool second=owner>=Most; const int slot=owner%Most; Act& a=slot==self?second?nook:mine:(second?nooks:theirs)[size_t(slot)]; return a.On()?&a:nullptr;
}
bool Regie::Cue(Act& a,int key,double at)
{
    const double t=T(a); if(t<at || key<0 || key>31) return false;
    uint32_t& s=a.said[size_t(a.phase&15)]; if(std::abs(a.entered-a.since)>.01) { a.entered=a.since; s=0u; }       // the same phase once more: everything may be heard again
    if(s>>key&1u) return false;
    s|=1u<<key; return t<at+1.2;
}
static Regie::Part Anew(const Regie::Part& p) { Regie::Part q; q.flags=p.flags; return q; }        // another story: only the number of his flags goes along
void Regie::Deed(const Game&,Act& a,int bit)
{
    if(bit<0 || bit>=Deeds || a.Has(bit)) return;
    a.done|=1u<<bit; a.when[size_t(bit)]=clock;
    if(!Own(a)) { if(part.owner!=a.owner || part.id!=a.id) { const int s=part.seat; part=Anew(part); part.seat=s; part.owner=a.owner; part.id=a.id; } part.bits|=1u<<bit; told=0.; }
}
void Regie::Grab(const Game&,Act& a,int item)
{
    if(item<0 || item>=a.items || a.holder[size_t(item)]>=0) return;
    if(part.owner!=a.owner || part.id!=a.id) { part=Anew(part); part.owner=a.owner; part.id=a.id; }
    part.hold=item; a.holder[size_t(item)]=self; told=0.;
}
bool Regie::Fresh(Act& a,int bit) { if(!a.Has(bit) || (a.said[15]>>bit&1u)) return false; a.said[15]|=1u<<bit; return clock<a.when[size_t(bit)]+1.5; }
bool Regie::Beaten(Act& a) { if(a.beats==a.rung) return false; a.rung=a.beats; return clock<a.beaten+1.2; }      // its own memory: heard belongs to the script (the choir sang every note three times when they shared one)
void Regie::Tap(const Game&,Act& a,int on)
{
    if(part.owner!=a.owner || part.id!=a.id) { part=Anew(part); part.owner=a.owner; part.id=a.id; }
    part.taps=(part.taps+1)&255; part.on=on&15; told=0.;
}
int Regie::Holds(const Game&,const Act& a) const { return part.owner==a.owner && part.id==a.id && part.hold>=0 && part.hold<a.items && (a.holder[size_t(part.hold)]==self || a.holder[size_t(part.hold)]<0)?part.hold:-1; }
int Regie::Rider(const Act& a,int k) const
{
    if(part.owner==a.owner && part.id==a.id && part.seat==k) return self;
    for(int i=0;i<Most;i++) if(i!=self && parts[size_t(i)].owner==a.owner && parts[size_t(i)].id==a.id && parts[size_t(i)].seat==k) return i;
    return -1;
}
int Regie::Riders(const Act& a) const { const Script* s=ScriptOf(a.what); int n=0; for(int k=0;s && k<s->seats;k++) n+=Rider(a,k)>=0; return n; }
double Regie::Nearest(const Game& g,double x,double y,int* who) const
{
    double d=1.e9; for(int k=0;k<Most;k++) { const Body b=Who(g,k); if(!b.here) continue; const double e=std::hypot(b.x-x,b.y-y); if(e<d) { d=e; if(who) *who=k; } } return d;
}
bool Regie::Board(Game& g,Act& a)
{
    const Script* s=ScriptOf(a.what); if(!s || !s->seat || g.active!=Foot) return false;
    for(int k=0;k<s->seats;k++) if(Seat q; Rider(a,k)<0 && s->seat(g,a,k,clock,q)) {
        if(part.owner!=a.owner || part.id!=a.id) { part=Anew(part); part.owner=a.owner; part.id=a.id; }
        part.seat=k; part.hold=-1; aboard=0.; ++rides; seat=q; told=0.; Pose& p=g.fleet[size_t(Foot)]; p.speed=p.vz=0.; g.airborne=false; g.sound=Cue::Switch; return true;
    }
    return false;
}
void Regie::Drop(Game& g)
{
    if(part.seat<0) return;
    // Beside it when it is low; from high up with a parachute.
    Pose& p=g.fleet[size_t(Foot)]; part.seat=-1; told=0.; p.pitch=p.bank=0.; p.yaw=std::atan2(seat.ahead.y,seat.ahead.x);
    const double rx=-seat.ahead.y,ry=seat.ahead.x,len=std::max(.01,std::hypot(rx,ry)); g.sound=Cue::Switch;
    const double under=std::max(g.Floor(seat.at.x,seat.at.y,seat.at.z+.3),0.);
    if(seat.at.z-under>6.) { p.x=seat.at.x+rx/len*2.6; p.y=seat.at.y+ry/len*2.6; p.z=seat.at.z; p.speed=5.; p.vz=2.; g.airborne=true; g.skydive=seat.at.z-under>60.; g.chute=!g.skydive; return; }
    for(double side:{2.2,-2.2,3.4,-3.4,0.}) {
        const double x=seat.at.x+rx/len*side,y=seat.at.y+ry/len*side,z=g.Floor(x,y,seat.at.z+1.); if(side!=0. && g.Obstructed(x,y,z+.05,.35)) continue;
        p.x=x; p.y=y; p.z=std::max(z,Terrain(x,y)); p.speed=p.vz=0.; g.airborne=false; return;
    }
}
void Regie::Ends(Act& a)
{
    if(!Own(a)) return;
    if(part.owner==a.owner) part=Anew(part);
    told=0.; if(&a==&nook) { nook=Act(); return; }
    mine=Act(); rest=240.+200.*Luck(); free=0.;
}

// ---------------------------------------------------------------- the clock they share, and what he did lately
void Regie::Clockwork(Game& g,double dt)
{
    const double now=g.words.on?g.words.clock:clock+dt,jump=now-(clock+dt);
    // Somebody came in, or he is alone again: another clock. What is going on goes on where it was.
    if(std::abs(jump)>.75) for(Act* a:{&mine,&nook}) { a->since+=jump; a->entered+=jump; a->began+=jump; a->beaten+=jump; for(double& w:a->when) w+=jump; }
    step=std::clamp(now-clock,0.,.1); clock=now;
    if(const int me=Me(g);me!=self) {
        for(Act* a:{&mine,&nook}) { for(int& h:a->holder) if(h==self) h=me; if(a->On()) a->owner+=me-self; if(a->beater==self) a->beater=me; }
        if(part.owner==self || part.owner==self+Most) part.owner+=me-self;
        self=me;
    }
}
void Regie::Watch(Game& g,double dt)
{
    { const Pose at=g.Real(); leapt=hereX<1.e8 && std::hypot(at.x-hereX,at.y-hereY)>60.; hereX=at.x; hereY=at.y; }
    const double fade=std::exp(-dt/600.); for(double* p:{&lately.foot,&lately.car,&lately.boat,&lately.air,&lately.swim,&lately.proud,&lately.together}) *p*=fade;
    const Pose& p=g.Player(); (g.Swimming()?lately.swim:g.active==Foot?lately.foot:g.Driving()?lately.car:g.Sailing()?lately.boat:lately.air)+=dt;
    pace+=(std::hypot(p.speed,0.)-pace)*(1.-std::exp(-dt/2.5)); if(!std::isfinite(pace)) pace=0.;
    // He won something, or got a new one: that is worth a parade.
    if(g.stars>lately.stars && lately.stars>0) { lately.proud+=60.; if(weet) weet->Won(clock); }
    if(g.goals>lately.goals && lately.goals>0) { lately.proud+=40.; if(weet) weet->Won(clock); }
    if(g.show>0. && g.personalBest) lately.proud+=30.*dt;
    lately.stars=g.stars; lately.goals=g.goals;
    double least=1.e9; const Pose me=g.Real(); for(const auto& f:g.company.all) if(f.here) least=std::min(least,std::hypot(f.x-me.x,f.y-me.y));
    met=least<220.?std::min(met+dt,20.):std::max(0.,met-dt*2.); if(met>3.) lately.together+=dt;
}
V Regie::Lens(const Game& g) const
{
    if(sees) return lens;
    const Pose p=g.Real(); const double a=look<1.e8?look:p.yaw; return {p.x-6.4*std::cos(a),p.y-6.4*std::sin(a),p.z+2.6};
}
bool Regie::Calm(const Game& g) const
{
    const Pose& p=g.Player();
    return !busy && g.run==Run::Free && g.call.stage==0 && !g.space.Busy() && !g.toybox.open && g.toybox.round.piece<0 && !g.Splashing() && g.riding<0 && (!g.Hauled() || g.heldpak.Busy()) && !Busy() && !(nook.On() && nook.phase>0 && nook.phase<regie::secret::After && nook.close) && !(geheim && (geheim->page>=0 || geheim->wisp.On())) && !g.Playing() && !g.Resting() && !g.pencil.open
        && !g.romp.Busy() && !g.twosome.Busy() && g.schat.phase==Schat::Phase::None && g.kerst.now.what==Yule::Wonder::None && !g.chute && !g.skydive && !g.framing.hold && !g.aboard && g.Under()<.5 && !g.towing && g.throne<=0. && g.hoist<=0.
        // On a ride, on a toy, in a race, in the middle of a match, with something in his hands: not now.
        && !g.fair.Busy() && !g.dinos.Busy() && !g.dorp.Busy() && !g.werf.Busy() && !g.werf.zwaai.mine && !g.pencil.Busy() && !g.company.Busy() && !g.spel.busy && !g.spel.Play().kart.on && !g.stadion.plays && !g.kussen.holds && !g.pan.holds
        && (g.heldpak.Busy() || !(g.active==Foot && g.airborne && p.z>g.Floor(p.x,p.y,p.z)+6.)) && g.Roof(p.x,p.y,p.z)>p.z+14.;
}

// ---------------------------------------------------------------- over the line
void Regie::Tell(Game& g)
{
    Words& w=g.words; if(!w.on) return;
    if(clock<told && told<clock+2.) return;
    double least=1.e9; for(const Act* a:{&mine,&nook}) if(a->On()) for(int i=0;i<Most;i++) if(i!=self) if(const Body b=Who(g,i);b.here) least=std::min(least,std::hypot(b.x-a->x,b.y-a->y));
    told=clock+(mine.On() || nook.On()?(least<600.?.05:.4):part.owner>=0 && part.owner%Most!=self?.08:.5);
    Bag b; b.Byte(3).Byte(uint32_t(part.owner+1)).Byte(uint32_t(part.id)).Four(part.bits).Byte(uint32_t(part.hold+1)).Byte(uint32_t(part.taps)).Byte(uint32_t(part.on)).Byte(uint32_t(part.seat+1)).Byte((geheim && geheim->crowned>clock?1u:0u)|(weet?uint32_t(weet->dolls&3)<<1|uint32_t(weet->balloons&3)<<3:0u));
    { const V f=weet?weet->flag:V{}; const int n=part.flags; b.Byte(uint32_t(n&255)).Fix(f.x,.1,3).Fix(f.y,.1,3).Fix(f.z,.1,2); }
    b.Byte(uint32_t(int(std::floor((look<1.e8?look:Who(g,self).yaw)/(2.*Pi)*256.+.5))&255));      // which way he looks
    for(const Act* p:{&mine,&nook}) {
        const Act& a=*p; b.Byte(uint32_t(a.what)); if(!a.On()) continue;
        b.Byte(uint32_t(a.id)).Fix(a.x,.01,3).Fix(a.y,.01,3).Fix(a.z,.01,3).Fix(a.yaw,.0002,2).Four(a.seed).Byte(uint32_t(a.phase)).Fix(a.since,.001,5).Fix(a.began,.001,5).Four(a.done);
        for(int k=0;k<Deeds;k++) if(a.Has(k)) b.Fix(a.when[size_t(k)],.01,4);
        b.Byte(uint32_t(a.items)); for(int k=0;k<a.items;k++) b.Fix(a.item[size_t(k)].x,.01,3).Fix(a.item[size_t(k)].y,.01,3).Fix(a.item[size_t(k)].z,.01,3).Byte(uint32_t(a.holder[size_t(k)]+1));
        b.Two(uint32_t(a.beats)).Byte(uint32_t(a.struck)).Byte(uint32_t(a.beater+1)).Fix(a.beaten,.01,4);
        for(double v:a.v) b.Fix(v,.005,3);
    }
    w.Show(Topic::Wonder,b.bytes);
}
namespace
{
// What somebody showed: what he does himself, the story he leads and the secret he woke. Whatever is damaged counts as nothing.
bool Read(const std::string& s,int from,double clock,Regie::Part& q,std::array<Act,2>& acts)
{
    Unbag u(s); if(u.Byte()!=3u) return false;
    q.owner=int(u.Byte())-1; q.id=int(u.Byte()); q.bits=u.Four(); q.hold=int(u.Byte())-1; q.taps=int(u.Byte()); q.on=int(u.Byte()&15u); q.seat=int(u.Byte())-1; { const uint32_t w=u.Byte(); q.crown=w&1u; q.dolls=int(w>>1&3u); q.balloons=int(w>>3&3u); } q.flags=int(u.Byte()); q.flag.x=u.Fix(.1,3); q.flag.y=u.Fix(.1,3); q.flag.z=u.Fix(.1,2); q.gaze=Angle(double(u.Byte())*2.*Pi/256.);
    if(!u.ok || q.owner>=2*Most || q.hold>=Items || q.seat>=8 || std::abs(q.flag.x)>20000. || std::abs(q.flag.y)>20000.) return false;
    for(int lane=0;lane<2;lane++) {
        Act& n=acts[size_t(lane)]; n=Act(); const uint32_t what=u.Byte(); if(!u.ok || what>=uint32_t(Stories)) return false;
        if(!what) continue;
        n.what=regie::Story(what); n.owner=from+lane*Most; n.id=int(u.Byte()); n.x=u.Fix(.01,3); n.y=u.Fix(.01,3); n.z=u.Fix(.01,3); n.yaw=u.Fix(.0002,2); n.seed=u.Four(); n.phase=int(u.Byte()); n.since=u.Fix(.001,5); n.began=u.Fix(.001,5); n.done=u.Four()&((1u<<Deeds)-1u);
        for(int k=0;k<Deeds;k++) if(n.Has(k)) n.when[size_t(k)]=u.Fix(.01,4);
        n.items=int(u.Byte()); if(n.items>Items) return false;
        for(int k=0;k<n.items;k++) { V& v=n.item[size_t(k)]; v.x=u.Fix(.01,3); v.y=u.Fix(.01,3); v.z=u.Fix(.01,3); n.holder[size_t(k)]=std::min(int(u.Byte())-1,Most-1); }
        n.beats=int(u.Two()); n.struck=int(u.Byte()&15u); n.beater=std::min(int(u.Byte())-1,Most-1); n.beaten=u.Fix(.01,4);
        for(double& v:n.v) v=u.Fix(.005,3);
        const double far=20000.; if(!u.ok || std::abs(n.x)>far || std::abs(n.y)>far || std::abs(n.z)>3000. || n.phase>15 || std::abs(n.since-clock)>9000. || std::abs(n.began-clock)>9000.) return false;
    }
    return u.End();
}
}
void Regie::Listen(Game& g)
{
    Words& w=g.words;
    for(int i=0;i<Most;i++) {
        Act& a=theirs[size_t(i)]; Part& p=parts[size_t(i)];
        if(i==self) { a=nooks[size_t(i)]=Act(); p=Part(); continue; }           // his own part is `part`, and what was counted of it stays counted
        const Words::Shown* s=!w.on || !w.There(i)?nullptr:w.See(Topic::Wonder,i);
        if(!s) {
            // Whoever had this story went home. The lowest one that is there goes on with it, when he has none of his own.
            if(a.On() && w.on) {
                bool first=true; for(int j=0;j<self;j++) if(j!=i && w.There(j)) first=false;
                const Body me=Who(g,self); if(first && !mine.On() && std::hypot(me.x-a.x,me.y-a.y)<220.) { mine=a; mine.owner=self; mine.id=a.id; if(part.owner==i && part.id==a.id) part.owner=self; for(int& h:mine.holder) if(h==i) h=-1; for(size_t j=0;j<parts.size();j++) tapped[j]=parts[j].taps; }
            }
            if(a.On() && !w.on) { const Body me=Who(g,self); if(!mine.On() && std::hypot(me.x-a.x,me.y-a.y)<220.) { const int from=a.owner; mine=a; mine.owner=self; if(part.owner==from) part.owner=self; for(int& h:mine.holder) h=-1; } }
            if(part.owner==i && part.id==a.id) part.seat=-1;
            if(part.owner==i+Most) part=Anew(part);
            a=nooks[size_t(i)]=Act(); p=Part(); tapped[size_t(i)]=tapped2[size_t(i)]=0; continue;
        }
        Part q; std::array<Act,2> now; if(!Read(s->bytes,i,clock,q,now)) continue;
        if(q.owner!=p.owner || q.id!=p.id) tapped[size_t(i)]=tapped2[size_t(i)]=0;
        p=q;
        for(int lane=0;lane<2;lane++) {
            Act &old=lane?nooks[size_t(i)]:a,&n=now[size_t(lane)]; const int owner=i+lane*Most;
            if(!n.On()) { if(part.owner==owner) part=Anew(part); old=Act(); continue; }
            if(old.On() && old.id==n.id && old.what==n.what) { n.said=old.said; n.entered=old.entered; n.heard=old.heard; n.rung=old.rung; } else n.rung=n.beats;
            if(part.owner==owner && part.id==n.id) {
                for(int k=0;k<Deeds;k++) if((part.bits>>k&1u) && !n.Has(k)) { n.done|=1u<<k; n.when[size_t(k)]=old.Has(k)?old.when[size_t(k)]:clock; }       // what he did himself he sees at once
                // Two hands on the same thing: he lets go when the other one had it first.
                if(part.hold>=0) { const int h=part.hold<n.items?n.holder[size_t(part.hold)]:-2; if((h>=0 && h!=self) || h==-2 || n.Has(part.hold)) part.hold=-1; else n.holder[size_t(part.hold)]=self; }
            } else if(part.owner==owner) part=Anew(part);
            old=n;
        }
    }
    // What moves goes evenly: between the two last messages on either side of a moment ago.
    if(w.on) for(int i=0;i<Most;i++) if(theirs[size_t(i)].On() || nooks[size_t(i)].On()) {
        const Words::Shown *s0=nullptr,*s1=nullptr; double k=0.; if(!w.Two(Topic::Wonder,i,s0,s1,k,.12) || s0==s1) continue;
        Part q; std::array<Act,2> a0,a1; if(!Read(s0->bytes,i,clock,q,a0) || !Read(s1->bytes,i,clock,q,a1)) continue;
        for(size_t lane=0;lane<2;lane++) { Act& a=lane?nooks[size_t(i)]:theirs[size_t(i)]; const Act &f=a0[lane],&t=a1[lane]; if(!a.On() || f.id!=a.id || t.id!=a.id || !f.On() || !t.On()) continue; for(size_t n=0;n<size_t(Numbers);n++) a.v[n]=std::abs(t.v[n]-f.v[n])<6.?f.v[n]+(t.v[n]-f.v[n])*k:t.v[n]; }
    }
    if(part.seat>=0) for(int i=0;i<self;i++) if(const Part& o=parts[size_t(i)];o.owner==part.owner && o.id==part.id && o.seat==part.seat) {         // two on one place: whoever has the higher number moves up
        const Act* a=ActOf(part.owner); const Script* s=a?ScriptOf(a->what):nullptr; int free1=-1; for(int k=0;s && k<s->seats && free1<0;k++) { bool taken=false; for(int j=0;j<Most;j++) taken|=j!=self && parts[size_t(j)].owner==part.owner && parts[size_t(j)].id==part.id && parts[size_t(j)].seat==k; if(!taken) free1=k; }
        if(free1>=0) part.seat=free1; else Drop(g);
    }
}

// ---------------------------------------------------------------- what begins, and when
void Regie::Start(Game& g,Act&& a)
{
    ids=ids%250+1; a.id=ids; a.owner=self; a.began=a.since=clock; a.phase=0; mine=std::move(a); part=part.owner==self?Anew(part):part; for(int i=0;i<Most;i++) tapped[size_t(i)]=parts[size_t(i)].taps;
    const size_t k=size_t(mine.what); if(seen[k]<250) seen[k]++; tonight|=uint64_t(1)<<k; changed=true; happened++; told=0.; (void)g;
}
bool Regie::Begin(Game& g,Story s)
{
    const Script* q=ScriptOf(s); if(!q || !q->fits) return false;
    Act a; a.what=s; a.seed=uint32_t(1.+Luck()*4.e9)|1u; a.owner=self;
    if(!q->fits(g,*this,a)) return false;
    // In a town a house or a fence may stand between: whoever is on foot has to be able to come there. (What happens at the water's edge found its own beach.)
    if(g.active==Foot && !g.Swimming() && !g.heldpak.Busy() && s!=Story::Tail && s!=Story::Duck && s!=Story::Whale && s!=Story::Geese) { const Pose& p=g.Player(); regie::Goal to{a.x,a.y,8.}; if(q->goal && !q->goal(g,*this,a,self,to)) to={a.x,a.y,8.}; if(!regie::Comes(g,p.x,p.y,to.x,to.y,std::max(to.close,2.))) return false; }
    if(mine.On()) Ends(mine);
    Start(g,std::move(a)); return true;
}
void Regie::Direct(Game& g,double dt)
{
    if(!leads) return;
    if(today!=day) { day=today; tonight=0u; changed=true; }       // a new day: everything may come again
    // The big things of winter and summer (IslandKerst.h) wait for the director too, except the Kerstman on his own two days.
    constexpr unsigned Santa=1u<<unsigned(Yule::Wonder::Santa); const bool holy=g.kerst.holy && !(g.kerst.done&Santa);
    if(!holy) g.kerst.calm=std::max(g.kerst.calm,20.);
    if(mine.On()) return;
    // Together one of them leads, and the others look on.
    for(int i=0;i<self;i++) if(const Body b=Who(g,i);b.here) { const Pose p=g.Real(); if(std::hypot(b.x-p.x,b.y-p.y)<220.) { rest=std::max(rest,30.); return; } }
    for(const Act& a:theirs) if(a.On()) { const Pose p=g.Real(); if(std::hypot(a.x-p.x,a.y-p.y)<420.) { rest=std::max(rest,60.); return; } }
    if(!Calm(g)) { free=0.; return; }
    // In a suit there is work for a hero, twice as soon; in the air nothing else fits. And whoever lit his star himself is called at once.
    const bool suit=g.heldpak.pak!=held::Pak::Geen,only=g.heldpak.Busy() || asked>0.; asked=std::max(0.,asked-dt); if(asked>0.) rest=std::min(rest,1.5); if(only!=hero) { hero=only; order.clear(); }
    free+=dt; rest-=suit?2.*dt:dt; if(rest>0. || free<(asked>0.?2.:9.)) return;
    think-=dt; if(think>0.) return;
    think=.25;
    if(order.empty()) {
        // What he never saw goes first, then what is longest ago; what fits the last ten minutes a little earlier; and chance has a word in it.
        std::vector<std::pair<double,int>> list;
        for(int k=1;k<Stories+int(Yule::Wonder::Count);k++) {
            double w=1.; if(k==Stories || (only && !(k<Stories && Heroic(Story(k))))) continue;
            if(k<Stories) {
                const Script* q=ScriptOf(Story(k)); if(!q || ((tonight>>k&1u) && asked<=0.)) continue;
                if(q->weight<=0.) continue;
                w=q->weight/(1.+2.2*seen[size_t(k)]); if(q->pair && Together()) w*=1.8;
                if(Heroic(Story(k))) w*=suit?4.:1.; if(asked>0. && (tonight>>k&1u)) w*=.02;
                if(Story(k)==Story::Parade) w*=1.+std::min(3.,lately.proud/40.);
                if(Story(k)==Story::Duck || Story(k)==Story::Whale) w*=1.+std::min(1.5,(lately.boat+lately.swim)/120.);
            } else { const int n=k-Stories; if(tonight>>(48+n)&1u) w*=.12; w*=.4; if(n==int(Yule::Wonder::Santa) && g.kerst.happened==0) w*=.5; }
            list.push_back({-std::log(std::max(1.e-6,Luck()))/w,k});
        }
        std::sort(list.begin(),list.end()); for(size_t k=list.size();k-->0;) order.push_back(list[k].second);
        if(order.empty()) { rest=30.; return; }
    }
    const int k=order.back(); order.pop_back();
    if(k<Stories) { if(Begin(g,Story(k))) { order.clear(); asked=0.; } }
    else {
        g.kerst.look=look<1.e8?look:g.kerst.look; Yule::Happening h;
        if(g.kerst.now.what==Yule::Wonder::None && g.kerst.Free(g) && g.kerst.Fits(g,Yule::Wonder(k-Stories),h)) { g.kerst.Start(g,h); tonight|=uint64_t(1)<<(48+k-Stories); happened++; rest=230.+160.*Luck(); free=0.; order.clear(); }
    }
    if(order.empty() && !mine.On() && rest<=0.) rest=asked>0.?1.5:only?5.:12.;          // nothing fits where he is now: a little later
}
void Regie::Gather(Game& g,Act& a,std::array<int,size_t(Most)>& last,double dt)
{
    // What everybody did, his own part first.
    for(int i=0;i<Most;i++) {
        const Part& p=i==self?part:parts[size_t(i)]; const bool in=p.owner==a.owner && p.id==a.id;
        for(int k=0;k<a.items;k++) { int& h=a.holder[size_t(k)]; if(a.Has(k)) h=-1; else if(h==i && !(in && p.hold==k)) h=-1; else if(h<0 && in && p.hold==k) h=i; }
        if(!in) { if(i!=self) last[size_t(i)]=p.taps; else last[size_t(i)]=0; continue; }
        for(int k=0;k<Deeds;k++) if((p.bits>>k&1u) && !a.Has(k)) { a.done|=1u<<k; a.when[size_t(k)]=clock; }
        const int n=(p.taps-last[size_t(i)])&255; last[size_t(i)]=p.taps; if(n>0 && n<40) { a.beats=(a.beats+n)&65535; a.beater=i; a.struck=p.on; a.beaten=clock; }
    }
    if(part.owner==a.owner && part.hold>=0 && (part.hold>=a.items || a.Has(part.hold) || (a.holder[size_t(part.hold)]>=0 && a.holder[size_t(part.hold)]!=self))) part.hold=-1;
    for(int k=0;k<a.items;k++) if(const int h=a.holder[size_t(k)];h>=0) if(const Body b=Who(g,h);b.here) a.item[size_t(k)]={b.x,b.y,b.z+b.high};
    const double least=Nearest(g,a.x,a.y); a.close=least<70.; a.lonely=a.close?0.:a.lonely+dt; a.missed=least>300.?a.missed+dt:0.;
}
void Regie::Owner(Game& g,double dt)
{
    if(!mine.On()) return;
    const Script* s=ScriptOf(mine.what); if(!s) { Ends(mine); return; }
    // He jumped away over the map: then it is over at once, also what flies along with him. Whoever plays with him and stayed there keeps it.
    if(leapt && part.seat<0 && Riders(mine)==0 && Nearest(g,mine.x,mine.y)>120.) { Ends(mine); return; }
    Gather(g,mine,tapped,dt);
    s->run(g,*this,mine,dt);
    // Everybody has gone: then it goes too, as soon as nobody can see it any more.
    if(mine.On() && Riders(mine)==0 && (mine.missed>14. || clock-mine.began>900.)) Ends(mine);
}

// ---------------------------------------------------------------- the step
void Regie::Step(Game& g,Control& c,double dt)
{
    Clockwork(g,dt); Watch(g,dt); Listen(g); Owner(g,dt); Direct(g,dt);
    if(!geheim && leads) geheim=std::make_shared<Geheim>();
    if(!weet && leads) weet=std::make_shared<Weet>();
    if(geheim) {
        if(nook.On()) { Gather(g,nook,tapped2,dt); if(const Script* s=ScriptOf(nook.what)) s->run(g,*this,nook,dt); }
        geheim->Step(g,*this,dt); changed|=geheim->changed; geheim->changed=false;
        if(geheim->browsing) {
            // Left and right turn a leaf; any other key shuts it.
            geheim->shut-=dt; const double off=look<1.e8?Angle(c.viewYaw-look):0.; const bool key=c.go>.4; const int by=key && std::abs(std::sin(off))>.6?(std::sin(off)>0.?1:-1):0;
            if(!key) geheim->shut=std::min(geheim->shut,0.); else if(by && geheim->shut<=0.) { geheim->Turn(by); geheim->shut=.55; g.sound=Cue::Switch; }
            if(c.use || c.jump || g.active!=Foot || (key && !by && geheim->shut<-.4)) geheim->Shut();
            const double yaw=c.viewYaw; c=Control(); c.viewYaw=yaw;
        }
    }
    if(weet) { weet->Step(g,*this,dt); changed|=weet->changed; weet->changed=false; }
    // A photograph for the album and for the walls: when he sits on it, and before that when he does something in it for the first time.
    if(const Act* a=part.owner>=0 && part.owner<Most?ActOf(part.owner):nullptr) {
        const int key=a->owner*1000+a->id; if(part.seat>=0 && aboard>3.4 && rode!=key) { rode=key; Say(Hear::Photo,a->x,a->y,a->z,1.,part.seat); } if(snapAt>0. && clock>snapAt) { snapAt=-1.; if(snapped!=key && part.seat<0) Say(Hear::Photo,a->x,a->y,a->z); snapped=key; }
    }
    if(peeping && (canOf<0 || !ActOf(canOf) || g.active!=Foot)) peeping=false;
    // What the button does for him.
    const int looks=canOf; can=Can(); canOf=-1;
    const Pose me=g.Real(); double best=1.e9;
    if(peeping) { can={Word::Off,0}; canOf=looks; }
    else if(!g.space.Busy() && !g.toybox.open && !g.Splashing()) for(int i=0;i<2*Most;i++) {
        const Act* a=ActOf(i); const Script* s=a?ScriptOf(a->what):nullptr; if(!s) continue;
        if(part.seat>=0) { if(part.owner==i && part.id==a->id) { can=s->offer(g,*this,*a); if(can.word==Word::None) can.word=Word::Off; canOf=i; break; } continue; }
        if(g.Hauled()) continue;
        const Can q=s->offer(g,*this,*a); const double d=std::hypot(a->x-me.x,a->y-me.y); if(q.word!=Word::None && d<best) { best=d; can=q; canOf=i; }
    }
    if(can.word==Word::None && weet && weet->top && weet->still>.8 && !g.space.Busy()) { can={Word::Flag,0}; canOf=2*Most; }
    if(c.use && can.word!=Word::None) {
        c.use=false; Act* a=ActOf(canOf); if(a && canOf<Most && part.seat<0) snapAt=clock+.7;
        if(can.word==Word::Flag && weet) { if(weet->Plant(g,*this)) { part.flags=part.flags%250+1; told=0.; } }
        else if(peeping) peeping=false;
        else if(can.word==Word::Off) { if(aboard>.6) Drop(g); }
        else if(a) ScriptOf(a->what)->does(g,*this,*a,can);
    }
    // The stage, on every screen out of the same numbers.
    scene.Clear(); hr=0.;
    for(int i=0;i<Most;i++) if(Act* a=ActOf(i)) { const Script* s=ScriptOf(a->what); if(s && std::hypot(a->x-me.x,a->y-me.y)<2200.) s->draw(g,*this,*a,scene); }
    if(geheim) geheim->Draw(g,*this,scene);
    if(weet) weet->Draw(g,*this,scene);
    double lx=1.e9,ly=1.e9,mx=-1.e9,my=-1.e9; for(regie::Prop& p:scene.props) if(p.round>0.) {
        // Something fast comes at it: it hops over, and comes down behind it.
        double lift=0.; for(int k=0;k<Most;k++) { const Body b=Who(g,k); if(!b.here || !b.rides || b.flies || b.speed<1.5) continue; const double d=std::hypot(b.x-p.x,b.y-p.y)-b.length*.5-p.round; if(d<5.) lift=std::max(lift,Soft(1.-d/5.)*(b.high+.8)); }
        p.z+=lift; if(lift>.4) continue;
        lx=std::min(lx,p.x-p.round); mx=std::max(mx,p.x+p.round); ly=std::min(ly,p.y-p.round); my=std::max(my,p.y+p.round);
    }
    if(mx>lx) { hx=.5*(lx+mx); hy=.5*(ly+my); hr=.5*std::hypot(mx-lx,my-ly); }
    if(moments.size()>48) moments.erase(moments.begin(),moments.begin()+16);
    Tell(g);
}
void Regie::Beat(Game& g,const Control& c,double dt)
{
    // He looks in: whoever wants to walk on simply walks on.
    if(peeping) { Pose& p=g.fleet[size_t(Foot)]; p.speed=0.; aboard+=dt; if(g.Aloft() || (aboard>1. && std::abs(c.go)>.4) || c.jump) peeping=false; return; }
    if(part.seat<0) return;
    aboard+=dt; const Act* a=ActOf(part.owner); const Script* s=a && a->id==part.id?ScriptOf(a->what):nullptr; Seat q;
    // Inside one step the clock goes on in small parts for the others too; the seat only needs the clock of the step.
    if(!s || !s->seat || g.active!=Foot || !s->seat(g,*a,part.seat,clock,q)) { Drop(g); return; }
    seat=q; Pose& p=g.fleet[size_t(Foot)]; p.x=q.at.x; p.y=q.at.y; p.z=q.at.z-.46; p.yaw=std::atan2(q.ahead.y,q.ahead.x); p.pitch=p.bank=p.speed=p.vz=0.; g.airborne=g.swim=false; g.chute=g.skydive=false;      // on the back of a whale he does not swim himself
}
bool Regie::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(hr<=0. || radius>.5 || std::hypot(x-hx,y-hy)>hr+radius) return false;        // for whatever drives it hops out of the way
    for(const regie::Prop& p:scene.props) if(p.round>0.) {
        const double r=p.round+radius,dx=x-p.x,dy=y-p.y; if(std::abs(dx)>r || std::abs(dy)>r || z>p.z+p.tall || z+tall<p.z || dx*dx+dy*dy>=r*r) continue;
        if(from) { const double was=std::hypot(from->x-p.x,from->y-p.y); if(was<r && std::hypot(dx,dy)>=was-1.e-9) continue; }
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- the picture while it carries him
void RegieView::Step(const Game& g,const Regie& r,double dx,double dy,double dt,bool fresh)
{
    const Seat& s=r.seat; double heading=std::atan2(s.ahead.y,s.ahead.x); (void)g;
    const auto evenly=[&](double rate) { return 1.-std::exp(-dt*rate); };
    if(fresh) { lookX=lookY=0.; still=9.; way=heading; tip=0.; back=s.back; rise=s.rise; share=0.; px=s.at.x; py=s.at.y; pz=wasZ=s.at.z; climb=0.; }
    if(dx!=0. || dy!=0.) still=0.; else still+=dt;
    lookX=std::clamp(lookX+dx,-3.1,3.1); lookY=std::clamp(lookY+dy,-1.1,.8);
    if(still>3.) { const double k=evenly(1.4*Soft((still-3.)/1.5)); lookX-=lookX*k; lookY-=lookY*k; }
    // Something worth seeing: the picture turns to it as far as he stays in it himself.
    share+=(s.share-share)*evenly(.8); double want=heading,down=-.21;
    if(share>.01) { const double ax=s.look.x-s.at.x,ay=s.look.y-s.at.y,az=s.look.z-s.at.z,flat=std::hypot(ax,ay); if(flat>2.) want=heading+std::clamp(Angle(std::atan2(ay,ax)-heading),-1.5,1.5)*share; down+=std::clamp(std::atan2(az,std::max(4.,flat)),-.7,.55)*share; }
    way=Angle(way+Angle(want-way)*evenly(1.9)); tip+=(down-tip)*evenly(1.6); back+=(s.back-back)*evenly(1.); rise+=(s.rise-rise)*evenly(1.);
    // He himself goes up and down with what carries him; the lens follows a little later, so that a wave or a hop is not in the whole picture.
    // On a long way up or down it does not fall behind: he stays at the same height in the picture.
    if(dt>0.) climb+=(std::clamp((s.at.z-wasZ)/dt,-25.,25.)-climb)*evenly(2.2);
    wasZ=s.at.z;
    px=s.at.x; py=s.at.y; pz+=climb*dt; pz+=(s.at.z-pz)*evenly(std::abs(s.at.z-pz)>3.?9.:4.5); const double over=.6*rise;      // he sits a little below the middle, clear of the button
    const double a=way+lookX,t=std::clamp(tip+lookY,-1.25,.75),c=std::cos(t),sn=std::sin(t); double b=back;
    for(int i=0;i<10;i++) { const double x1=px-std::cos(a)*c*b,y1=py-std::sin(a)*c*b,z1=pz+over-sn*b; if(z1>std::max(Terrain(x1,y1),0.)+.8) break; b*=.86; }
    x=px-std::cos(a)*c*b; y=py-std::sin(a)*c*b; z=std::max(pz+over-sn*b,std::max(Terrain(x,y),0.)+.7); yaw=a; pitch=t; fov=72.;
}
}
