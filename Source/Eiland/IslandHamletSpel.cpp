#include "IslandHamletSpel.h"
#include "IslandKade.h"
#include "IslandHof.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island::hamlet
{
namespace
{
#include "IslandHamletPlays.inl"
constexpr double Tau=6.283185307179586;
bool Jumps(Toy k) { return k==Toy::Drum || k==Toy::Mushroom || k==Toy::Jelly; }
bool Passes(Toy k) { return k==Toy::Buoy || k==Toy::Ice || k==Toy::Tulip || k==Toy::Wheel || k==Toy::Jar; }
bool Calls(Toy k) { return k==Toy::Gong || k==Toy::Horn || k==Toy::Shell || k==Toy::Honk; }
bool Tuned(Toy k) { return Jumps(k) || Passes(k) || k==Toy::Key; }
double Reach(Toy k) { return k==Toy::Fire?2.9:k==Toy::Horn || k==Toy::Gong?1.7:k==Toy::Seesaw?3.1:k==Toy::Pump?1.5:Passes(k) || k==Toy::Key?1.0:1.5; }
// Where he stands to use it with the key: the mouthpiece of a horn, the front of a gong.
void Stand(const Play& p,double& x,double& y)
{
    const double v=p.kind==Toy::Horn?-2.45:p.kind==Toy::Shell?-1.6:p.kind==Toy::Gong?.9:0.;      // along where it looks
    x=p.x+std::cos(p.yaw)*v*p.size; y=p.y+std::sin(p.yaw)*v*p.size;
}
}
// The table of the hamlets, after it what stands on the barges in the cities, and then the play gardens.
const std::vector<Play>& All() { static const std::vector<Play> all=[] { std::vector<Play> v(std::begin(PlayTable),std::end(PlayTable)); int most=-1; for(const Play& p:v) most=std::max(most,p.group); kade::Toys(v,most+1); for(const Play& p:v) most=std::max(most,p.group); hof::Toys(v,most+1); return v; }(); return all; }
std::span<const Play> Plays() { return All(); }
double TopOf(const Play& p) { return p.size*(p.kind==Toy::Drum?.72:p.kind==Toy::Mushroom?1.03:p.kind==Toy::Jelly?.80:p.kind==Toy::Key?.19:0.); }
double WideOf(const Play& p) { return p.size*(p.kind==Toy::Drum?1.:p.kind==Toy::Mushroom?1.12:p.kind==Toy::Jelly?1.04:p.kind==Toy::Key?.95:.30); }

void Solid(std::vector<Block>& out)
{
    for(const Play& p:All()) {
        const double c=std::cos(p.yaw),n=std::sin(p.yaw),s=p.size;
        // along: the way it looks; aside: to its left. halves in the same order.
        const auto put=[&](double along,double aside,double ha,double hb,double top,double low,bool deck,double more=0.) { Block b{p.x+c*along-n*aside,p.y+n*along+c*aside,ha,hb,p.z+top,low>-90.?p.z+low:-1.e9}; b.turn=p.yaw+more; b.deck=deck; out.push_back(b); };
        const auto round=[&](double r,double top,bool deck) { put(0.,0.,r*.92,r*.40,top,-99.,deck); put(0.,0.,r*.40,r*.92,top,-99.,deck); put(0.,0.,r*.71,r*.71,top,-99.,deck); };
        switch(p.kind) {
        case Toy::Drum: case Toy::Mushroom: case Toy::Jelly: round(WideOf(p),TopOf(p),true); break;
        case Toy::Gong: for(double e:{-1.15,1.15}) put(0.,e*s,.16,.16,2.7,-99.,false); put(0.,0.,.07,.55,1.9,.75,false); break;
        case Toy::Horn: put(-.9,0.,.14,.30,1.,-99.,false); put(1.6,0.,1.4,.30,1.2,-99.,false); break;
        case Toy::Shell: put(0.,0.,.85,.50,1.7,-99.,false); break;
        case Toy::Buoy: put(0.,0.,.11,.11,2.4,-99.,false); break;
        case Toy::Ice: put(0.,0.,.25*s,.25*s,2.*s,-99.,false); break;
        case Toy::Key: put(0.,0.,.23*s,.95*s,.19*s,-99.,true); break;
        case Toy::Tulip: put(0.,0.,.07,.07,1.5,-99.,false); break;
        case Toy::Wheel: put(0.,0.,.13,.60,2.2,-99.,false); break;
        case Toy::Seesaw: put(0.,0.,.50,.40,.72,-99.,false); for(double e:{-2.15,2.15}) put(e,0.,.50,.50,.30,-99.,true); break;
        case Toy::Pump: put(0.,0.,.26,.26,1.6,-99.,false); put(.78,0.,.56,.56,.38,-99.,true); break;
        case Toy::Swing: for(double e:{-2.2,2.2}) put(0.,e,.55,.12,2.4,-99.,false); break;
        case Toy::Fire: put(0.,0.,.80,.80,.55,-99.,false); put(0.,0.,.80,.80,.55,-99.,false,.785); for(int k=0;k<5;k++) { const double a=6.283185307*k/5+.45; Block b{p.x+std::cos(p.yaw+a)*2.35,p.y+std::sin(p.yaw+a)*2.35,.22,.62,p.z+.46}; b.turn=p.yaw+a; b.deck=true; out.push_back(b); } break;
        case Toy::Honk: put(0.,0.,.14,.14,1.25,-99.,false); break;
        case Toy::Jar: put(0.,0.,.44*s,.44*s,1.12*s,-99.,false); break;
        case Toy::Count: break;
        }
    }
}

Playground::Playground() : states(All().size())
{
    int most=-1; for(const Play& p:All()) most=std::max(most,p.group);
    groups.resize(size_t(most+1)); for(int i=0;i<int(All().size());i++) { Group& g=groups[size_t(All()[i].group)]; if(!g.count) g.first=i; g.count++; }
}
int Playground::Within(double x,double y,double z) const
{
    int best=-1; double least=1.e9;
    for(const Group& g:groups) {
        if(!g.count) continue;
        const Play& a=All()[g.first]; if(std::abs(a.x-x)>45. || std::abs(a.y-y)>45.) continue;
        for(int i=g.first;i<g.first+g.count;i++) {
            const Play& p=All()[i]; if(p.kind==Toy::Swing || std::abs(p.z-z)>2.2) continue;
            double sx,sy; Stand(p,sx,sy); const double d=std::hypot(sx-x,sy-y)/Reach(p.kind); if(d<1. && d<least) { least=d; best=i; }
        }
    }
    return best;
}
void Playground::Heard(int toy,int who) { if(toy>=0 && toy<int(states.size()) && heard.size()<64) heard.push_back({toy,who}); }
void Playground::Hit(int toy,int who,double strong,double dx,double dy,std::vector<Event>& out,bool alone)
{
    const Play& p=All()[toy]; State& s=states[size_t(toy)]; Group& g=groups[size_t(p.group)];
    const bool own=who==0 && !alone; int note=p.note;
    if(now-s.last<.12 && s.by==who) return;
    // Two at the same time, each at one of the same company: more than twice as much.
    if(!alone && g.who>=0 && g.who!=who && now-g.hit<(Calls(p.kind)?6.:.45) && g.toy!=toy && now-g.joined>1.1) {
        g.joined=now; out.push_back({Says::Together,toy,note,1.,own,false});
        for(int i=g.first;i<g.first+g.count;i++) { states[size_t(i)].glow=1.4; states[size_t(i)].spin+=5.; if(p.kind!=Toy::Seesaw) states[size_t(i)].rate-=2.5; }
        strong*=1.4;
    }
    if(!alone) { g.hit=now; g.who=who; g.toy=toy; s.times++; }
    s.last=now; s.by=who; s.glow=std::max(s.glow,alone?.75:1.); s.rate-=(alone?3.5:7.)*std::min(1.3,strong); s.open=1.;
    // Every third time it does something more: a tone that slides up, a longer swing, one more turn.
    const bool third=!alone && s.times%3==0;
    const double u=dx*std::cos(p.yaw)+dy*std::sin(p.yaw),v=dy*std::cos(p.yaw)-dx*std::sin(p.yaw);
    s.sway+=(std::abs(u)>.2?std::clamp(u,-4.,4.)*.55:1.6)*(third?1.5:1.); s.spin+=(std::abs(v)+std::abs(u)>.4?std::clamp(v,-6.,6.)*1.2+(v>=0.?3.:-3.):4.)*(third?2.:1.);
    if(Calls(p.kind)) {
        out.push_back({p.kind==Toy::Gong?Says::Boom:Says::Horn,toy,note+(third?4:0),strong*(alone?.55:1.),own,alone});
        if(!alone) for(int i=g.first;i<g.first+g.count;i++) if(i!=toy && own) later.push_back({now+(p.kind==Toy::Gong?1.7:2.3)+.35*(i-g.first),i,0});      // from the other side the answer comes, softly; somebody who stands there is quicker
    } else if(p.kind==Toy::Fire) { s.colour=alone?s.colour:(s.colour+1)%6; s.flow=1.; out.push_back({Says::Flame,toy,s.colour,strong*(third?1.5:1.),own,alone}); }
    else if(p.kind==Toy::Pump) { s.flow=std::min(1.6,s.flow+.45); s.tilt=1.; out.push_back({Says::Spray,toy,note,s.flow,own,alone}); }
    else if(p.kind!=Toy::Seesaw) out.push_back({alone?Says::Echo:Says::Tone,toy,note+(third && !Jumps(p.kind)?12:0),strong*(alone?.6:1.),own,alone});
    if(own && Tuned(p.kind)) { g.echo.clear(); g.tune.push_back({now,toy}); if(g.tune.size()>8) g.tune.erase(g.tune.begin()); }
}
void Playground::Step(double dt,std::span<const Hand> hands,std::vector<Event>& out,double& launch,double& throwX,double& throwY)
{
    now+=dt; launch=0.; throwX=throwY=0.;
    for(const auto& [toy,who]:heard) if(All()[toy].kind!=Toy::Seesaw) Hit(toy,who,1.,0.,0.,out);
    else later.push_back({now,toy,2+who});
    heard.clear();
    for(size_t k=0;k<later.size();) {
        if(later[k].at>now) { k++; continue; }
        const Late l=later[k]; later.erase(later.begin()+long(k)); const Play& p=All()[l.toy];
        if(l.what==0) { const Group& g=groups[size_t(p.group)]; if(now-g.joined>3. && !(g.toy==l.toy && now-g.hit<3.)) Hit(l.toy,g.who,.7,0.,0.,out,true); }
        else {                                                           // something comes down on the other end of the seesaw: who stands on this one flies
            State& s=states[size_t(l.toy)]; const double c=std::cos(p.yaw),n=std::sin(p.yaw); int up=0; double x=0.,y=0.;
            for(const Hand& h:hands) if(h.who==0) { x=(h.x-p.x)*c+(h.y-p.y)*n; y=(h.y-p.y)*c-(h.x-p.x)*n; if(std::abs(y)<.75 && std::abs(std::abs(x)-2.15)<.8 && h.z<p.z+1.7) up=x>0.?1:-1; }
            const int end=l.what==1?-(s.lean>=0.?1:-1):l.what>=100?1:l.what<=-100?-1:0;
            if(up && (!end || up!=end)) { s.times++; const double v=(s.times%3==0?13.2:10.8)+(l.what!=1?1.2:0.); launch=v; throwX=c*up*-.6; throwY=n*up*-.6; out.push_back({Says::Launch,l.toy,0,v/12.,true,false}); s.lean=-up; s.last=now; }
        }
    }
    for(size_t k=0;k<groups.size();k++) {
        Group& g=groups[k]; if(!g.count) continue; const Play& a=All()[g.first];
        for(const Hand& h:hands) {
            if(std::abs(a.x-h.x)>45. || std::abs(a.y-h.y)>45.) continue;
            for(int i=g.first;i<g.first+g.count;i++) {
                const Play& p=All()[i]; State& s=states[size_t(i)]; const uint32_t bit=1U<<(h.who&31); const double dx=h.x-p.x,dy=h.y-p.y,d=std::hypot(dx,dy);
                const double c=std::cos(p.yaw),n=std::sin(p.yaw),u=dx*c+dy*n,v=dy*c-dx*n; bool on=false;
                if(p.kind==Toy::Seesaw) {
                    if(std::abs(v)<.75 && std::abs(std::abs(u)-2.15)<.85 && h.z<p.z+1.5) {
                        const double end=u>0.?1.:-1.; on=true; if(!(s.on&bit)) {
                            // He lands on this end, or steps on it: whoever stands on the other one goes up.
                            const bool falls=h.vz<-2.; bool other=false; for(const Hand& o:hands) if(o.who!=h.who) { const double q=(o.x-p.x)*c+(o.y-p.y)*n,w=(o.y-p.y)*c-(o.x-p.x)*n; if(std::abs(w)<.8 && std::abs(q+end*2.15)<.9) { other=true; if(falls && o.who==0) { launch=10.5+.35*std::min(8.,-h.vz); throwX=c*end*.6; throwY=n*end*.6; } } }
                            if(falls && other) { out.push_back({Says::Launch,i,0,1.,h.who!=0,false}); out.push_back({Says::Together,i,0,1.,h.who==0,false}); g.joined=now; } else out.push_back({Says::Tone,i,p.note+(end>0.?4:0),falls?1.:.45,h.who==0,false});
                            s.lean=end; s.last=now;
                        }
                    }
                } else if(Jumps(p.kind)) {
                    const double top=p.z+TopOf(p); on=d<WideOf(p)*.93 && std::abs(h.z-top)<.40 && h.vz<.6;
                    // Whoever walks against one that is too high to step on is tossed up onto it.
                    const double toward=-(dx*h.vx+dy*h.vy)/std::max(d,.1);
                    if(!on && h.foot && TopOf(p)>.55 && p.z+TopOf(p)>h.z+.45 && d<WideOf(p)+.55 && d>.3 && toward>.8 && std::abs(h.vz)<.8 && std::abs(h.z-p.z)<.5 && now-s.last>.5) { Hit(i,h.who,.5,h.vx,h.vy,out); if(h.who==0) { launch=std::sqrt(2.*16.*(p.z+TopOf(p)-h.z+.75)); throwX=-dx/d*1.6; throwY=-dy/d*1.6; } }
                    if(on && !(s.on&bit)) {
                        const bool quick=now-s.last<3.2 && s.by==h.who; s.turn=quick?std::min(1.,s.turn+.22):.12;      // every bounce a little higher
                        Hit(i,h.who,.7+.6*s.turn,h.vx,h.vy,out);
                        if(h.who==0) { const bool both=now-g.joined<.5; launch=(p.kind==Toy::Drum?5.0:5.8)+(p.kind==Toy::Drum?3.6:5.2)*s.turn+(both?2.5:0.); }
                    }
                } else if(p.kind==Toy::Key) {
                    on=std::abs(u)<.42*p.size && std::abs(v)<1.05*p.size && std::abs(h.z-p.z-TopOf(p))<.6;
                    if(on && !(s.on&bit)) Hit(i,h.who,h.vz<-2.?1.2:.8,h.vx,h.vy,out);
                } else if(Passes(p.kind)) {
                    on=d<(h.foot?.95:1.9)*std::max(1.,p.size) && std::abs(h.z-p.z)<2.; const double speed=std::hypot(h.vx,h.vy);
                    if(on && !(s.on&bit) && speed>.5) Hit(i,h.who,std::clamp(.45+speed*.08,.5,1.2),h.vx,h.vy,out);
                }
                if(on) s.on|=bit; else s.on&=~bit;
            }
        }
        // What he played comes back: after a moment of rest every toy moves by itself, in the time in which he played it.
        if(g.tune.size() && now-g.tune.back().at>1.5 && g.echo.empty()) {
            if(g.tune.size()>=3 && now-g.rest>4.) { g.rounds++; g.begin=now+.15; const double t=g.tune[0].at; for(const Kept& e:g.tune) g.echo.push_back({std::min(e.at-t,8.),e.toy});
                if(g.rounds%3==0) { const double e=g.echo.back().at; for(int j=0;j<g.count && j<6;j++) g.echo.push_back({e+.30+.11*j,g.first+j}); } }      // the third time with a run at the end
            g.tune.clear();
        }
        if(!g.echo.empty()) { while(!g.echo.empty() && now-g.begin>=g.echo.front().at) { const int t=g.echo.front().toy; g.echo.erase(g.echo.begin()); Hit(t,-2,.7,0.,0.,out,true); } if(g.echo.empty()) g.rest=now; }
    }
    // The key.
    for(const Hand& h:hands) if(h.press && h.who==0) {
        const int i=Within(h.x,h.y,h.z); if(i<0) continue; const Play& p=All()[i]; told.push_back(i);
        if(p.kind==Toy::Seesaw) { State& s=states[size_t(i)]; const double u=(h.x-p.x)*std::cos(p.yaw)+(h.y-p.y)*std::sin(p.yaw); bool waits=false; for(const Late& l:later) waits|=l.toy==i; if(!waits) { s.lean=u>0.?1.:-1.; out.push_back({Says::Drop,i,u>0.?-1:1,1.,true,false}); later.push_back({now+.95,i,1}); } }
        else Hit(i,0,1.,0.,0.,out);
    }
    // Everything swings, springs and fades by itself.
    const double q=std::min(dt,.05);
    for(size_t i=0;i<states.size();i++) { State& s=states[i]; const Toy k=All()[i].kind;
        if(now-s.last>14. && std::abs(s.squash)+std::abs(s.swing)+std::abs(s.spin)+s.glow+s.flow<.003 && k!=Toy::Seesaw) { s.squash=s.rate=s.swing=s.sway=s.spin=s.glow=s.flow=0.; s.open=std::max(0.,s.open-dt*.5); continue; }
        const double stiff=k==Toy::Jelly?150.:320.,damp=k==Toy::Jelly?3.2:7.; for(int n=0;n<2;n++) { const double h=q*.5; s.rate+=(-stiff*s.squash-damp*s.rate)*h; s.squash+=s.rate*h; s.sway+=(-9.5*s.swing-.55*s.sway)*h; s.swing+=s.sway*h; }
        s.squash=std::clamp(s.squash,-.45,.35); s.swing=std::clamp(s.swing,-1.,1.);
        s.spin*=std::exp(-dt*.55); if(k==Toy::Wheel) s.turn=std::fmod(s.turn+s.spin*dt,Tau); s.glow=std::max(0.,s.glow-dt*(k==Toy::Ice || k==Toy::Tulip?.45:.8)); s.flow=std::max(0.,s.flow-dt*(k==Toy::Fire?.30:.55)); s.open=now-s.last<9.?1.:std::max(0.,s.open-dt*.5);
        s.tilt=k==Toy::Seesaw?s.tilt+(s.lean-s.tilt)*std::min(1.,dt*14.):std::max(0.,s.tilt-dt*2.6);
    }
}
}
