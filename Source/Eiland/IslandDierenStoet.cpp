// The parade. He sits on the back of one of them and lets it call: whoever knows him and hears that falls in behind, one after the other,
// in the very track he made, big ones and small ones. Each time it calls they all answer, from the front to the back. When he climbs
// down they come and stand round him. Nobody has to: who is too far away just goes home. The picture is in IslandDierenShow.cpp.
#include "IslandSim.h"
#include "IslandDierenWild.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Rondje=6.283185307179586;
double Recht(double a) { return a-Rondje*std::floor(a/Rondje+.5); }
double Naartoe(double v,double to,double most) { return v+std::clamp(to-v,-most,most); }
double Mede(double v,double to,double rate,double dt) { return v+(to-v)*(1.-std::exp(-rate*dt)); }
}

int Dieren::Wild::Rij(int i) const { for(int n=0;n<lang;n++) if(stoet[size_t(n)]==i) return n; return -1; }

// It called, with him on its back.
void Dieren::Wild::Roept(Dieren& d)
{
    if(d.mount<0 || !d.OpLand()) return;
    const Dier& b=d.all[size_t(d.mount)]; const bool dans=b.voices%3==0;
    int vers[Vast]; int many=0; double ver[Vast];
    for(int i=0;i<Vast;i++) {
        const Dier& q=d.all[size_t(i)]; if(i==d.mount || i==Klein || !Er(i) || Dieren::Van(i).waar==Waar::Zee || !d.Kent(i) || Rij(i)>=0) continue;
        const double far=std::hypot(q.x-b.x,q.y-b.y); if(far>150. || std::abs(q.z-b.z)>40.) continue;
        int at=many++; while(at>0 && ver[at-1]>far) { ver[at]=ver[at-1]; vers[at]=vers[at-1]; --at; } ver[at]=far; vers[at]=i;
    }
    for(int n=0;n<many && lang<int(stoet.size());n++) { stoet[size_t(lang++)]=vers[n]; Dier& q=d.all[size_t(vers[n])]; q.what=Dieren::Doet::Volgt; q.clock=q.stuck=q.stroke=0.; q.wait=30.; }
    for(int n=0;n<lang;n++) { Dier& q=d.all[size_t(stoet[size_t(n)])]; q.call=-.35-.30*n; if(dans) q.joy=2.4+.30*n; }
    if(many && lang>=3 && lang-many<3) { const Dier& q=d.all[size_t(stoet[0])]; d.Tell(Zeg::Dans,q.x,q.y,q.z+1.5,2.,stoet[0]); }       // now it is a parade
}

// The track he makes, and the drum.
void Dieren::Wild::Stoet(Dieren& d,double dt)
{
    if(d.mount<0 || !d.OpLand()) {
        if(lang>0 && !d.Busy()) for(int n=0;n<lang;n++) { Dier& q=d.all[size_t(stoet[size_t(n)])]; if(q.what!=Dieren::Doet::Volgt) continue; q.wait=25.; q.clock=0.; q.joy=3.; }      // round him
        if(!d.Busy() || d.mount<0) { lang=0; sporen=0; } return;
    }
    const Dier& b=d.all[size_t(d.mount)]; const auto laatste=[&]() -> const dino::V3& { return spoor[size_t((sporen-1)%int(spoor.size()))]; };
    if(sporen==0 || std::hypot(b.x-laatste().x,b.y-laatste().y)>.9) { if(sporen>0 && std::hypot(b.x-laatste().x,b.y-laatste().y)>12.) sporen=0; spoor[size_t(sporen%int(spoor.size()))]={b.x,b.y,b.z}; ++sporen; }
    // Whoever cannot come along any more stays behind, and the line closes up.
    int keep=0; for(int n=0;n<lang;n++) { const int i=stoet[size_t(n)]; const Dier& q=d.all[size_t(i)]; if(q.what==Dieren::Doet::Volgt && std::hypot(q.x-b.x,q.y-b.y)<190.) stoet[size_t(keep++)]=i; }
    lang=keep; trom=std::max(0.,trom-dt);
    if(lang>=2 && std::abs(b.speed)>.9 && trom<=0.) { const Dier& q=d.all[size_t(stoet[0])]; trom=2.185; d.Tell(Zeg::Trom,q.x,q.y,q.z+1.5,std::min(1.,.4+.12*lang),stoet[0]); }
}

// Its place in the line, along his track.
bool Dieren::Wild::Loopt(Game& g,Dieren& d,Dier& b,int i,double dt)
{
    const int plek=Rij(i); if(plek<0 || d.mount<0) return false;
    const Dier& he=d.all[size_t(d.mount)]; const Aard& a=Dieren::Van(i); const double v0=std::abs(he.speed),gap=1.3+.22*v0; const int size=int(spoor.size());
    double need=-Dieren::Van(d.mount).rear*he.scale; for(int n=0;n<plek;n++) { const int j=stoet[size_t(n)]; const Aard& o=Dieren::Van(j); need+=gap+(o.front-o.rear)*d.all[size_t(j)].scale; } need+=gap+a.front*b.scale;
    // Where along the track is it, and where should it be?
    double best=1.e18,along=0.,mine=0.,x=he.x,y=he.y,px=he.x,py=he.y; const int oldest=std::max(0,sporen-size);
    for(int n=sporen-1;n>=oldest;n--) { const dino::V3& p=spoor[size_t(n%size)]; along+=std::hypot(p.x-px,p.y-py); px=p.x; py=p.y; const double q=(p.x-b.x)*(p.x-b.x)+(p.y-b.y)*(p.y-b.y); if(q<best) { best=q; mine=along; } }
    const bool op=best<36.; const double look=2.2+.55*std::abs(b.speed),aim=op?std::max(need*.98,mine-look):need;
    const double tail=along; along=0.; px=he.x; py=he.y; bool found=false;
    for(int n=sporen-1;n>=oldest && !found;n--) { const dino::V3& p=spoor[size_t(n%size)]; const double l=std::hypot(p.x-px,p.y-py); if(along+l>=aim) { const double t=l>1.e-6?(aim-along)/l:0.; x=px+(p.x-px)*t; y=py+(p.y-py)*t; found=true; } along+=l; px=p.x; py=p.y; }
    if(!found) { x=px; y=py; }                            // he has not gone that far yet: they gather behind him
    const double rest=std::max(0.,need-tail),dx=x-b.x,dy=y-b.y,far=std::hypot(dx,dy),err=op && rest<=0.?mine-need:std::max(0.,far-rest);
    b.feel.happy=1.; b.stroke=0.; b.what=Dieren::Doet::Volgt;
    if(err<(v0<.4 && std::abs(b.speed)<.2?1.6:.15)) {
        d.Halt(g,b,dt); b.feel.dance=b.joy>1.2 && std::abs(b.speed)<.4 && v0<.4?1.:0.; if(v0<.4) { b.at.watching=true; b.at.look={d.him.x,d.him.y,d.him.z+1.}; } b.stuck=0.; return true;
    }
    const double e=Recht(std::atan2(dy,dx)-b.yaw),v=std::abs(b.speed),most=a.fast*1.25;
    const double want=std::clamp(v0+err*.75,.5*a.walk,most)*std::clamp(1.25-std::abs(e)*.8,.14,1.); b.speed=Naartoe(b.speed,want,(want>b.speed?1.3*a.push:a.brake)*dt);
    const double turn=1.2*a.turn*(1.3-std::min(.7,v/std::max(4.,a.fast))); b.spin=Naartoe(b.spin,std::clamp(e*2.8,-turn,turn),turn*5.*dt);
    if(!d.Schuif(g,b,Recht(b.yaw+b.spin*dt),dt,nullptr)) b.speed*=1.-std::min(1.,4.*dt);
    d.Zak(g,b,dt); b.pitch=Mede(b.pitch,0.,4.,dt); b.bank=Mede(b.bank,0.,4.,dt);
    // It hangs behind something where nobody looks: a little further along by itself.
    if(b.stuck>1.6 && err>7.) { b.x+=dx*std::min(1.,1.4/std::max(.1,far)); b.y+=dy*std::min(1.,1.4/std::max(.1,far)); b.z=d.Hoog(g,b,b.x,b.y,d.him.z+1.); b.gz=b.z; b.gv=0.; b.stuck=1.; }
    return true;
}

// ---- The parade of a friend. Nine of them can walk along; an order of some of those nine has a number below a million.
namespace
{
constexpr int Lopers=9,Loper[Lopers]={0,1,2,3,9,10,11,12,13};
}
unsigned Dieren::Wild::Stoetcode() const
{
    unsigned r=0u,offset=1u,rows=1u; bool used[Lopers]{}; int many=0;
    for(int n=0;n<lang;n++) {
        int k=-1; for(int i=0;i<Lopers;i++) if(Loper[i]==stoet[size_t(n)] && !used[i]) k=i; if(k<0) continue;
        unsigned at=0u; for(int i=0;i<k;i++) at+=!used[i]; used[k]=true; r=r*unsigned(Lopers-many)+at; if(many) offset+=rows; rows*=unsigned(Lopers-many); ++many;
    }
    return many?offset+r:0u;
}
int Dieren::Wild::Stoetlijst(unsigned code,int* wie)
{
    if(!code) return 0;
    unsigned offset=1u,rows=unsigned(Lopers); int many=1; while(many<Lopers && code>=offset+rows) { offset+=rows; rows*=unsigned(Lopers-many); ++many; }
    unsigned r=code-offset; if(r>=rows) return 0;
    unsigned at[Lopers]{}; for(int n=many-1;n>=0;n--) { at[n]=r%unsigned(Lopers-n); r/=unsigned(Lopers-n); }
    bool used[Lopers]{}; for(int n=0;n<many;n++) { unsigned k=at[n]; for(int i=0;i<Lopers;i++) { if(used[i]) continue; if(k--==0u) { used[i]=true; wie[n]=Loper[i]; break; } } }
    return many;
}
void Dieren::Wild::Volgers(Game& g,const Vriend& v,double dt)
{
    int wie[Lopers]{}; const int many=Stoetlijst(v.vlag>>8,wie); Ander* he=nullptr; for(Ander& q:anderen) if(q.who==v.who && !q.klein && !q.volgt) he=&q;
    if(!he) return;
    auto& track=he->spoor; if(track.empty() || std::hypot(track.back().x-v.x,track.back().y-v.y)>.7) { if(!track.empty() && std::hypot(track.back().x-v.x,track.back().y-v.y)>14.) track.clear(); if(track.size()>=170) track.erase(track.begin()); track.push_back({v.x,v.y,v.z}); }
    if(!many || dt<=0.) return;
    const std::vector<dino::V3> way=track;                       // (a new one in the list may move `he`)
    double need=-Dieren::Van(v.soort&31).rear*v.size; const double gap=1.3+.22*std::abs(v.speed);
    for(int n=0;n<many;n++) {
        const int i=wie[n]; const Aard& a=Dieren::Van(i); const double k=a.scale; need+=gap+a.front*k; const double ver=need; need-=a.rear*k;
        Ander* q=nullptr; for(Ander& o:anderen) if(o.who==v.who && o.volgt && int(o.dier.soort)==i) q=&o;
        bool fresh=false; if(!q) { if(anderen.size()>=12) continue; anderen.emplace_back(); q=&anderen.back(); q->who=v.who; q->volgt=true; q->vrij=false; q->ver=ver+16.; q->dier.soort=Soort(i); q->dier.scale=k; q->dier.body.Make(a.body); fresh=true; }
        q->seen=0.; q->ver=Naartoe(q->ver,ver,5.*dt);
        // The point of his track so many metres back, and the way it runs there.
        const auto point=[&](double back) { double x=v.x,y=v.y,z=v.z,left=back; dino::V3 u{-std::cos(v.yaw),-std::sin(v.yaw),0.}; for(size_t m=way.size();m-->0;) { const double l=std::hypot(way[m].x-x,way[m].y-y); if(l<1.e-6) continue; u={(way[m].x-x)/l,(way[m].y-y)/l,0.}; if(l>=left) return dino::V3{x+u.x*left,y+u.y*left,z+(way[m].z-z)*left/l}; left-=l; x=way[m].x; y=way[m].y; z=way[m].z; } return dino::V3{x+u.x*left,y+u.y*left,z}; };
        const dino::V3 at=point(q->ver),front=point(std::max(0.,q->ver-1.4)),back=point(q->ver+1.2); Dier& b=q->dier; const double yaw=std::atan2(front.y-back.y,front.x-back.x),went=std::hypot(at.x-b.x,at.y-b.y);
        if(fresh || went>12.) { b.yaw=yaw; b.speed=0.; b.body.Forget(); b.z=g.Floor(at.x,at.y,at.z+1.); } else { b.speed=Mede(b.speed,went/dt,8.,dt); b.yaw=Recht(b.yaw+std::clamp(Recht(yaw-b.yaw),-3.*dt,3.*dt)); }
        b.x=at.x; b.y=at.y; b.z=Mede(b.z,g.Floor(at.x,at.y,std::max(at.z,b.z)+.8),14.,dt); b.what=Dieren::Doet::Volgt;
        dino::Place p; p.x=b.x; p.y=b.y; p.z=b.z-a.low*k; p.yaw=b.yaw; p.scale=k; p.speed=b.speed; dino::Feel feel; feel.happy=1.; const bool still=b.speed<.3; feel.dance=still && (v.vlag&64u)?1.:0.; if(v.vlag&8u) { feel.open=.8; feel.hoist=1.; }
        p.flying=i==Vlieg; feel.fold=a.waar==Waar::Lucht?(i==Vlieg?.82:1.):0.; if(i==Lang) { p.reach=1.; p.nose=.06; p.to=b.body.Out({0.,-7.9,11.8}); } const double level=b.z;
        b.body.Step(p,feel,dt,[&](double x,double y) { const double f=g.Floor(x,y,level+.9*k*b.body.high); return f>level+1.6*k*b.body.high?level:f; });
    }
}
}
