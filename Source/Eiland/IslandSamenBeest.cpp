// Dinosaurs and herds, the same in every game: see IslandSamenBeest.h.
#include "IslandSim.h"
#include "IslandSamenBeest.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Pi1=3.14159265358979323846, Often=1./15., OftenHerd=1./10., Reaches=1000.;
constexpr size_t OneBeast=9;
using Do=Dinos::Do; using Say=Dinos::Say;
double Turn1(double a) { return std::remainder(a,2.*Pi1); }
uint32_t Part(double v) { return uint32_t(std::clamp(v,0.,1.)*15.+.5); }
uint32_t Whole8(double v,double step) { return uint32_t(std::clamp(v/step,0.,255.)+.5); }
bool Fine(double a,double b,double c) { return std::isfinite(a) && std::isfinite(b) && std::isfinite(c); }

// What one game tells of one dinosaur.
struct Beast1 {
    bool has=false; int who=-1; double grip=0.; Do what=Do::Stand;
    double clock=0.,x=0.,y=0.,z=0.,yaw=0.,speed=0.,pitch=0.,bank=0.,jump=0.; dino::Feel feel; bool watching=false,reaching=false; dino::V3 look,to; double reach=0.,nose=0.;
};
struct News {
    Dinos::Ride on=Dinos::None; int mount=-1; double slide=0.,gate=0.; bool nest=false; int due=0,hatching=-1; double warm=0.,crack=0.;
    std::array<Beast1,Dinos::Count> all;
};
void Put(Bag& b,const dino::V3& p) { b.Fix(p.x-dino::X,.05,2).Fix(p.y-dino::Y,.05,2).Fix(p.z,.05,2); }
dino::V3 Take(Unbag& u) { dino::V3 p; p.x=dino::X+u.Fix(.05,2); p.y=dino::Y+u.Fix(.05,2); p.z=u.Fix(.05,2); return p; }

bool Read(const std::string& bytes,News& n)
{
    Unbag u(bytes); const uint32_t head=u.Byte(); n.on=Dinos::Ride(std::min(head&3u,2u)); n.nest=head>>2&1u; n.due=int(head>>3&3u)%Dinos::Babies; n.hatching=int(head>>5&3u)-1;
    n.mount=int(u.Byte())-1; n.slide=u.Byte()/255.; n.gate=u.Byte()/255.; n.warm=u.Byte()/255.; n.crack=u.Byte()*.05;
    if(n.mount<0 || n.mount>=Dinos::Count || (n.on==Dinos::Horns && n.mount!=Dinos::Tric && n.mount!=Dinos::Tric+1) || (n.on==Dinos::Neck && n.mount!=Dinos::Lang)) { n.on=Dinos::None; n.mount=-1; }
    if(n.on==Dinos::None) n.mount=-1;
    while(u.ok && u.at<bytes.size()) {
        const size_t id=u.Byte(); Beast1 b; b.grip=u.Byte()*.02; const uint32_t what=u.Byte(); b.clock=u.Byte()*.1;
        b.x=dino::X+u.Fix(.02,2); b.y=dino::Y+u.Fix(.02,2); b.z=u.Fix(.02,2); b.yaw=u.Fix(.0001,2); b.speed=u.Fix(.2,1); b.pitch=u.Fix(.0125,1); b.bank=u.Fix(.0125,1); b.jump=u.Byte()*.02;
        double* const feels[]={&b.feel.lie,&b.feel.sleep,&b.feel.sit,&b.feel.happy,&b.feel.dance,&b.feel.alert,&b.feel.stroke,&b.feel.open,&b.feel.chew,&b.feel.roar,&b.feel.flap,&b.feel.fold,&b.feel.hiccup};
        for(int i=0;i<13;i+=2) { const uint32_t v=u.Byte(); *feels[i]=(v&15u)/15.; if(i+1<13) *feels[i+1]=(v>>4)/15.; else { b.watching=v>>4&1u; b.reaching=v>>5&1u; } }
        if(b.watching) b.look=Take(u);
        if(b.reaching) { b.to=Take(u); b.reach=u.Byte()/255.; b.nose=u.Fix(.0125,1); }
        if(!u.ok || id>=size_t(Dinos::Count) || what>uint32_t(Do::Home) || Do(what)==Do::Egg || !Fine(b.x,b.y,b.yaw)) return false;
        b.what=Do(what); b.has=true; n.all[id]=b;
    }
    return u.ok;
}
}

bool Beesten::SeatOf(const Dinos& d,int who,Dinos::Seat& at) const
{
    if(who<0 || who>=Words::Friends) return false;
    const Rider& r=riders[size_t(who)]; if(r.on==Dinos::None || r.mount<0 || !d.awake || d.all[size_t(r.mount)].led!=who) return false;
    at=d.Sits(r.mount,r.slide); return Fine(at.x,at.y,at.z);
}

// How much it is his: 3 when he sits on it, 2 when it does something with him, and otherwise more the nearer he is.
double Beesten::Grip(const Dinos& d,int i,const Pose& me)
{
    const auto& b=d.all[size_t(i)]; const double near=.95/(1.+std::hypot(b.x-me.x,b.y-me.y,(b.z-me.z)*.5)*.02);
    if(d.mount==i && d.Busy()) return 3.+near;
    if(b.stroke>0. || (i==Dinos::Rex && d.melon.flies && d.melon.his)) return 2.+near;
    if(b.breed==dino::Breed::Baby) return b.led<0 && (b.what==Do::Follow || b.what==Do::Crack)?2.+near:0.;
    if(b.led<0 && (b.what==Do::Race || (i==Dinos::Rex && b.what>=Do::Roar && b.what<=Do::Cheer && b.what!=Do::Sit))) return 2.+near;
    return 1.+near;
}

// Nobody tells about it any more: it goes on by itself from where it stands.
void Beesten::Release(Dinos& d,int i)
{
    auto& b=d.all[size_t(i)]; if(b.led<0) return;
    b.led=-1; b.taken=false; b.going=false; b.stuck=b.vz=b.tired=b.spin=0.; b.at.watching=false; b.at.reach=0.; b.feel={};
    if(b.breed==dino::Breed::Baby) { b.what=d.hatched>>(i-Dinos::Baby)&1?Do::Home:Do::Egg; b.clock=0.; b.body.Forget(); return; }
    if(b.what==Do::Carry || b.what==Do::Lift || b.what==Do::Top || b.what==Do::Slide) { b.what=Do::Look; b.clock=0.; b.wait=4.; }
}

void Beesten::Step(Game& g,double dt,bool stands)
{
    Dinos& d=g.dinos; Herds& h=g.herds;
    if(!g.words.on) {
        if(any) { for(int i=0;i<Dinos::Count;i++) Release(d,i); for(auto& f:h.flocks) f.led=-1; d.melon.his=true; *this=Beesten(); }
        return;
    }
    any=true; leads=follows=flocks=0;
    // He has just come here: then everything may still be put in its place at once.
    { const Pose& me=g.Player(); leapt=!d.awake || std::hypot(me.x-wasX,me.y-wasY)>60.?1.5:std::max(0.,leapt-dt); wasX=me.x; wasY=me.y; }
    if(d.awake) { HearDinos(g,dt); Events(g); TellDinos(g,stands); } else { for(int i=0;i<Dinos::Count;i++) { d.all[size_t(i)].led=-1; d.all[size_t(i)].taken=false; } for(auto& r:riders) r={}; for(Words::Word w;g.words.Take(Topic::Dino,w);) {} told=-1; }
    HearHerds(g,dt); if(!stands) TellHerds(g);
}

void Beesten::HearDinos(Game& g,double dt)
{
    Dinos& d=g.dinos; const Words& w=g.words; const Pose& me=g.Player();
    std::array<Beast1,Dinos::Count> best; for(auto& r:riders) r={};
    for(auto& b:d.all) b.taken=false;
    const double nest=std::hypot(me.x-dino::Nest.X(),me.y-dino::Nest.Y());
    for(int who=0;who<Words::Friends;who++) {
        const Words::Shown *s0=nullptr,*s1=nullptr; double k=0.; if(!w.Two(Topic::Dino,who,s0,s1,k,.12) || w.clock-s1->at>1.2) continue;
        News a,b; if(!Read(s1->bytes,b)) continue;
        if(s0==s1 || !Read(s0->bytes,a)) { a=b; k=1.; }
        for(int i=0;i<Dinos::Count;i++) {
            Beast1 o=b.all[size_t(i)]; const Beast1& p=a.all[size_t(i)]; if(!o.has) continue;
            const double gap=std::hypot(o.x-p.x,o.y-p.y,o.z-p.z);
            if(p.has && gap<6.) {
                const auto mix=[&](double x,double y) { return x+(y-x)*k; };
                o.x=mix(p.x,o.x); o.y=mix(p.y,o.y); o.z=mix(p.z,o.z); o.yaw=p.yaw+Turn1(o.yaw-p.yaw)*k; o.speed=mix(p.speed,o.speed); o.pitch=mix(p.pitch,o.pitch); o.bank=mix(p.bank,o.bank); o.jump=mix(p.jump,o.jump);
                if(o.watching && p.watching) { o.look={mix(p.look.x,o.look.x),mix(p.look.y,o.look.y),mix(p.look.z,o.look.z)}; }
                if(o.reaching && p.reaching) { o.to={mix(p.to.x,o.to.x),mix(p.to.y,o.to.y),mix(p.to.z,o.to.z)}; o.reach=mix(p.reach,o.reach); o.nose=mix(p.nose,o.nose); }
                if(o.what==p.what && o.clock>=p.clock) o.clock=mix(p.clock,o.clock); else if(k<.5) { o.what=p.what; o.clock=p.clock; }
            }
            o.who=who; if(auto& t=best[size_t(i)]; !t.has || o.grip>t.grip+.02) t=o;
        }
        riders[size_t(who)]={b.on,b.mount,a.on==b.on && b.slide>=a.slide?a.slide+(b.slide-a.slide)*k:b.slide};
        if(b.mount>=0) d.all[size_t(b.mount)].taken=true;
        // The gate that he opened stands open here too, and by the nest they warm the same egg.
        d.gate=std::max(d.gate,b.gate);
        if(b.nest && nest<30. && d.hatching<0) {
            if(b.hatching>=0 && b.hatching<Dinos::Babies && !(d.hatched>>b.hatching&1)) { d.hatching=b.hatching; d.crack=std::min(b.crack,1.6); d.warm=0.; Release(d,Dinos::Baby+b.hatching); }
            else if(b.hatching<0 && !(d.hatched>>b.due&1)) {
                // As warm as the warmest of them; and which egg it is says the lowest number, or two who begin together would each get another one.
                if(who<w.me || b.warm>d.warm+.1) d.due=b.due;
                d.warm=std::max(d.warm,std::min(b.warm,.99));
            }
        }
    }
    for(int i=0;i<Dinos::Count;i++) {
        auto& b=d.all[size_t(i)]; const Beast1& o=best[size_t(i)];
        const bool baby=b.breed==dino::Breed::Baby;
        // His own little one stays his own, and an egg that lies before him is an egg.
        if(!o.has || (baby && ((d.hatched>>(i-Dinos::Baby)&1) || d.hatching==i-Dinos::Baby || nest<20.))) { Release(d,i); continue; }
        const double mine=Grip(d,i,me); const bool his=b.led>=0?mine<=o.grip+.06:o.grip>mine+.02 || (o.grip>mine-.02 && o.who<w.me);
        if(!his) { Release(d,i); continue; }
        if(d.mount==i && d.Busy()) d.Drop(g);                    // both of them jumped on at the same moment
        const bool fresh=b.led<0; b.led=int8_t(o.who); ++follows;
        const double dx=o.x-b.x,dy=o.y-b.y,dz=o.z-b.z,off=std::hypot(dx,dy,dz), far=std::hypot(b.x-me.x,b.y-me.y);
        if((fresh && baby) || leapt>0. || off>40. || (off>6. && far>160.)) { b.x=o.x; b.y=o.y; b.z=o.z; b.yaw=o.yaw; b.body.Forget(); }
        else {
            // It goes there at its own pace and a little faster, so that nothing jumps when one game takes over from the other.
            const double most=(std::abs(o.speed)+3.+off*1.2+(o.grip>=3.?9.:0.))*dt, k=off>most?most/off:1.;
            b.x+=dx*k; b.y+=dy*k; b.z=k<1. && b.breed!=dino::Breed::Ptero?g.Floor(b.x,b.y,b.z+1.3):b.z+dz*k; b.yaw=Turn1(b.yaw+Turn1(o.yaw-b.yaw)*std::min(1.,dt*(k<1.?4.:30.)));
        }
        b.speed=o.speed; b.pitch=o.pitch; b.bank=o.bank; b.tired=o.jump; b.what=o.what; b.clock=o.clock; b.feel=o.feel;
        b.at.watching=o.watching; b.at.look=o.look; b.at.reach=o.reaching?o.reach:0.; b.at.to=o.to; b.at.nose=o.nose; b.spin=b.vz=0.;
        if(i==Dinos::Rex && o.what>=Do::Roar && o.what<=Do::Cheer) d.metRex=true;       // he has seen it roar: it does not have to do that again for him
    }
}

// What is heard, and the melon: once, and in order.
void Beesten::Events(Game& g)
{
    Dinos& d=g.dinos; Words& w=g.words; Bag out;
    if(told<0 || told>d.events || d.events-told>32) told=d.events;
    for(;told<d.events;++told) {
        const auto& e=d.ring[size_t(told&31)];
        // A footstep comes from the feet that everybody sees, an egg and the gate from what they do in his own game.
        if(e.what==Say::Step || e.what==Say::Crack || e.what==Say::Shake || e.what==Say::Gate || (e.who>=0 && e.who<Dinos::Count && d.all[size_t(e.who)].led>=0) || out.bytes.size()>300) continue;
        out.Byte(uint32_t(e.what)).Byte(uint32_t(e.who+1)).Byte(Whole8(e.size,.02)); Put(out,{e.x,e.y,e.z});
    }
    const bool flies=d.melon.flies && d.melon.his;
    if(flies && !threw) { const auto& m=d.melon; out.Byte(255u); Put(out,{m.x,m.y,m.z}); out.Fix(m.vx,.01,2).Fix(m.vy,.01,2).Fix(m.vz,.01,2).Byte(Whole8(m.took,.01)); Put(out,d.juiceAt); }
    threw=flies;
    if(!out.bytes.empty()) w.Tell(Topic::Dino,out.bytes);
    for(Words::Word m;w.Take(Topic::Dino,m);) for(Unbag u(m.bytes);u.ok && u.at<m.bytes.size();) {
        const uint32_t what=u.Byte();
        if(what==255u) {
            Dinos::Melon n; const dino::V3 p=Take(u); n.x=p.x; n.y=p.y; n.z=p.z; n.vx=u.Fix(.01,2); n.vy=u.Fix(.01,2); n.vz=u.Fix(.01,2); n.took=std::max(.2,u.Byte()*.01); const dino::V3 to=Take(u);
            if(u.ok && !d.melon.flies) { n.flies=true; n.his=false; d.melon=n; d.juiceAt=to; }
            continue;
        }
        const int who=int(u.Byte())-1; const double size=u.Byte()*.02; const dino::V3 p=Take(u); if(!u.ok || what>=uint32_t(Say::Count) || who>=Dinos::Count) break;
        d.Tell(Say(what),p.x,p.y,p.z,size,who); if(Say(what)==Say::Snap) { d.juice=.5; d.juiceAt=p; }
    }
    told=d.events;                                      // what a friend told does not go back to him
}

void Beesten::TellDinos(Game& g,bool stands)
{
    Dinos& d=g.dinos; Words& w=g.words; for(const auto& b:d.all) leads+=b.led<0;
    if(w.clock<nextDino && nextDino<w.clock+1.) return;
    nextDino=w.clock+Often; bool near=false; for(const auto& f:g.company.all) near|=f.here && std::hypot(f.x-dino::X,f.y-dino::Y)<Reaches;
    if(!near) return;
    const Pose& me=g.Player(); const bool nest=std::hypot(me.x-dino::Nest.X(),me.y-dino::Nest.Y())<30.;
    Bag m; m.Byte(uint32_t(d.on)|uint32_t(nest)<<2|uint32_t(d.due&3)<<3|uint32_t(d.hatching+1)<<5).Byte(uint32_t(d.Busy()?d.mount+1:0)).Byte(Whole8(d.slide,1./255.)).Byte(Whole8(d.gate,1./255.)).Byte(Whole8(d.warm,1./255.)).Byte(Whole8(d.crack,.05));
    for(int i=0;i<Dinos::Count;i++) {
        const auto& b=d.all[size_t(i)]; if(b.led>=0 || b.what==Do::Egg || (stands && i!=d.mount)) continue;
        const double grip=Grip(d,i,me); if(grip<=0.) continue;
        const bool reaching=b.at.reach>.004;
        m.Byte(uint32_t(i)).Byte(Whole8(grip,.02)).Byte(uint32_t(b.what)).Byte(Whole8(b.clock,.1)).Fix(b.x-dino::X,.02,2).Fix(b.y-dino::Y,.02,2).Fix(b.z,.02,2).Fix(Turn1(b.yaw),.0001,2).Fix(stands?0.:b.speed,.2,1).Fix(b.pitch,.0125,1).Fix(b.bank,.0125,1)
            .Byte(i==d.mount && d.on==Dinos::Horns?Whole8(b.tired,.02):0u);
        const double feels[]={b.feel.lie,b.feel.sleep,b.feel.sit,b.feel.happy,b.feel.dance,b.feel.alert,b.feel.stroke,b.feel.open,b.feel.chew,b.feel.roar,b.feel.flap,b.feel.fold,b.feel.hiccup};
        for(int n=0;n<13;n+=2) m.Byte(Part(feels[n])|(n+1<13?Part(feels[n+1])<<4:uint32_t(b.at.watching)<<4|uint32_t(reaching)<<5));
        if(b.at.watching) Put(m,b.at.look);
        if(reaching) { Put(m,b.at.to); m.Byte(Whole8(b.at.reach,1./255.)).Fix(b.at.nose,.0125,1); }
    }
    w.Show(Topic::Dino,std::move(m.bytes));
}

// ---- The fields. A flock belongs to whoever is nearest to it.
namespace
{
struct Flock1 { int id=-1,count=0; double far=0.; size_t at=0; };
struct Beast2 { double x=0.,y=0.,z=0.,yaw=0.,speed=0.; Herds::Clip clip=Herds::Clip::Stand; bool lies=false,up=false; };
// Which flocks there are in this message; false when it does not fit this world.
bool ReadHerds(const std::string& bytes,const Herds& h,std::vector<Flock1>& all,int& cries,uint32_t& kind,double& x,double& y)
{
    all.clear(); Unbag u(bytes); cries=int(u.Byte()); kind=u.Byte(); x=u.Fix(.1,3); y=u.Fix(.1,3);
    while(u.ok && u.at<bytes.size()) {
        Flock1 f; f.id=int(u.Two()); f.count=int(u.Byte()); f.far=u.Byte()*2.; f.at=u.at; u.at+=size_t(f.count)*OneBeast;
        if(!u.ok || u.at>bytes.size() || size_t(f.id)>=h.flocks.size() || h.flocks[size_t(f.id)].count!=f.count) return false;
        all.push_back(f);
    }
    return u.ok;
}
Beast2 ReadBeast(const std::string& bytes,size_t at,const Herds::Flock& f)
{
    Unbag u(bytes); u.at=at; Beast2 b; b.x=f.x+u.Fix(.02,2); b.y=f.y+u.Fix(.02,2); b.z=u.Fix(.02,2); b.yaw=u.Fix(.025,1); b.speed=u.Fix(.1,1);
    const uint32_t v=u.Byte(); b.clip=Herds::Clip(v&3u); b.lies=v>>2&1u; b.up=v>>3&1u; return b;
}
}

void Beesten::HearHerds(Game& g,double dt)
{
    Herds& h=g.herds; const Words& w=g.words; const Pose& me=g.Player(); if(h.flocks.empty()) return;
    struct Best { int who=-1; double far=1.e9,k=1.; const std::string *a=nullptr,*b=nullptr; size_t atA=0,atB=0; };
    static thread_local std::vector<Best> best; best.assign(h.flocks.size(),{}); static thread_local std::vector<Flock1> old,now;
    for(int who=0;who<Words::Friends;who++) {
        const Words::Shown *s0=nullptr,*s1=nullptr; double k=0.; if(!w.Two(Topic::Kudde,who,s0,s1,k,.14) || w.clock-s1->at>1.2) continue;
        int cry=0; uint32_t kind=0; double x=0.,y=0.; if(!ReadHerds(s1->bytes,h,now,cry,kind,x,y)) continue;
        if(int& last=cries[size_t(who)]; last!=cry+1) { if(last>0 && kind<uint32_t(Herds::Kind::Count)) { ++h.cries; h.cried=Herds::Kind(kind); h.criedX=x; h.criedY=y; } last=cry+1; }
        { int c=0; uint32_t s=0; double p=0.,q=0.; if(s0==s1 || !ReadHerds(s0->bytes,h,old,c,s,p,q)) old.clear(); }
        for(const Flock1& f:now) {
            Best& t=best[size_t(f.id)]; if(t.who>=0 && t.far<=f.far+2.) continue;
            t={who,f.far,1.,nullptr,&s1->bytes,0,f.at};
            for(const Flock1& o:old) if(o.id==f.id) { t.a=&s0->bytes; t.atA=o.at; t.k=k; }
        }
    }
    for(size_t n=0;n<h.flocks.size();n++) {
        Herds::Flock& f=h.flocks[n]; const Best& t=best[n]; const double far=std::hypot(f.x-me.x,f.y-me.y);
        const bool his=t.who>=0 && (f.led>=0?far>t.far-6.:t.far<far-2. || (t.far<far+2. && t.who<w.me));
        if(!his || !f.awake) {
            if(f.led>=0) for(int i=f.first;i<f.first+f.count && size_t(i)<h.all.size();i++) { h.all[size_t(i)].going=false; h.all[size_t(i)].rest=1.; }
            f.led=-1; continue;
        }
        f.led=int8_t(t.who); ++flocks;
        for(int i=0;i<f.count && size_t(f.first+i)<h.all.size();i++) {
            Herds::Beast& b=h.all[size_t(f.first+i)]; Beast2 o=ReadBeast(*t.b,t.atB+size_t(i)*OneBeast,f);
            if(t.a) { const Beast2 p=ReadBeast(*t.a,t.atA+size_t(i)*OneBeast,f); if(std::hypot(o.x-p.x,o.y-p.y)<4.) { o.x=p.x+(o.x-p.x)*t.k; o.y=p.y+(o.y-p.y)*t.k; o.z=p.z+(o.z-p.z)*t.k; o.yaw=p.yaw+Turn1(o.yaw-p.yaw)*t.k; o.speed=p.speed+(o.speed-p.speed)*t.k; } }
            const double dx=o.x-b.x,dy=o.y-b.y,off=std::hypot(dx,dy),most=(std::abs(o.speed)+1.6+off*.8)*dt,k=off>most?most/off:1.;
            if(off>30.) { b.x=o.x; b.y=o.y; b.z=o.z; b.yaw=o.yaw; } else { b.x+=dx*k; b.y+=dy*k; b.z+=(o.z-b.z)*std::max(k,std::min(1.,dt*6.)); b.yaw=Turn1(b.yaw+Turn1((k<1. && off>1.?std::atan2(dy,dx):o.yaw)-b.yaw)*std::min(1.,dt*(k<1.?4.:20.))); }
            b.speed=o.speed; b.clip=k<1. && off>.6 && o.clip!=Herds::Clip::Run?Herds::Clip::Walk:o.clip; b.pace=k<1.?std::max(o.speed,most/std::max(dt,1.e-3)):std::abs(o.speed); b.lies=o.lies; b.up=o.up; b.rise=o.up?1.:0.; b.fright=0.; b.going=false; b.guest=false;
        }
        f.visitor=-1;
    }
}

void Beesten::TellHerds(Game& g)
{
    Herds& h=g.herds; Words& w=g.words; if(w.clock<nextHerd && nextHerd<w.clock+1.) return;
    nextHerd=w.clock+OftenHerd; const Pose& me=g.Player();
    struct Near { double far; int id; }; static thread_local std::vector<Near> all; all.clear();
    for(size_t n=0;n<h.flocks.size() && n<65535u;n++) {
        const Herds::Flock& f=h.flocks[n]; if(!f.awake || f.led>=0 || f.count<=0 || f.count>100) continue;
        bool seen=false; for(const auto& o:g.company.all) seen|=o.here && std::hypot(o.x-f.x,o.y-f.y)<std::max(f.halfX,f.halfY)+260.;
        if(seen) all.push_back({std::hypot(f.x-me.x,f.y-me.y),int(n)});
    }
    if(all.empty()) return;
    std::sort(all.begin(),all.end(),[](const Near& a,const Near& b) { return a.far<b.far; });
    Bag m; m.Byte(uint32_t(h.cries)&255u).Byte(uint32_t(h.cried)).Fix(h.criedX,.1,3).Fix(h.criedY,.1,3);
    for(const Near& n:all) {
        const Herds::Flock& f=h.flocks[size_t(n.id)]; if(m.bytes.size()+4u+size_t(f.count)*OneBeast>Words::Longest) continue;
        m.Two(uint32_t(n.id)).Byte(uint32_t(f.count)).Byte(Whole8(n.far,2.));
        for(int i=f.first;i<f.first+f.count;i++) {
            const Herds::Beast& b=h.all[size_t(i)]; m.Fix(b.x-f.x,.02,2).Fix(b.y-f.y,.02,2).Fix(b.z,.02,2).Fix(Turn1(b.yaw),.025,1).Fix(b.clip==Herds::Clip::Walk || b.clip==Herds::Clip::Run?std::max(b.pace,b.speed):b.speed,.1,1)
                .Byte(uint32_t(b.clip)|uint32_t(b.lies)<<2|uint32_t(b.up)<<3);
        }
    }
    w.Show(Topic::Kudde,std::move(m.bytes));
}
}
