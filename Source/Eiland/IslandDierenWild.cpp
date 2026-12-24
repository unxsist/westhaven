// What lives here by itself, and the animals of whoever plays along: see IslandDierenWild.h. No engine types.
#include "IslandDierenKudde.h"
#include "IslandView.h"
#include "IslandCityPlan.h"
#include <cstring>

namespace island
{
Dieren::Doos::Doos():in(new Wild) {}
Dieren::Doos::Doos(const Doos& o):in(new Wild(*o.in)) {}
Dieren::Doos& Dieren::Doos::operator=(const Doos& o) { if(this!=&o) *in=*o.in; return *this; }
Dieren::Doos::~Doos() { delete in; }

using namespace wildernis;

const char* Dieren::Wild::Naam(int volk) { return Kaarten[std::clamp(volk,0,Volken-1)].naam; }

// The big ones that know him let him on their back.
int Dieren::Wild::Rijdbaar(int volk)
{
    switch(Volk(volk)) { case Volk::Leeuw: return Leeuw; case Volk::Zebra: return Zebra; case Volk::Rendier: return Rendier; case Volk::Krokodil: return Krokodil; case Volk::Giraf: return Giraf; case Volk::Bruin: return Bruin; case Volk::Olifant: return Reus; case Volk::Wildpaard: return Mustang; default: return -1; }
}
bool Dieren::Wild::Leent(Dieren& d,int i)
{
    const Wezen& w=alle[size_t(i)]; const int s=Rijdbaar(w.volk); if(!w.is || s<0) return false;
    Dier& b=d.all[size_t(s)]; const Dier leeg; b=leeg; b.soort=Soort(s); b.scale=w.scale; b.luck=w.luck; b.body=w.body; b.at=w.at; b.x=w.x; b.y=w.y; b.z=w.z; b.gz=w.z; b.yaw=w.yaw; b.speed=w.speed; b.swims=w.swims; b.what=Dieren::Doet::Draagt; leen=i; aait=-1; zweef=0.; return true;
}
void Dieren::Wild::Terug(Game& g,Dieren& d)
{
    Wezen& w=alle[size_t(leen)]; const Dier& b=d.all[size_t(std::max(0,Rijdbaar(w.volk)))]; leen=-1; zweef=0.; if(!w.is) return;
    w.x=b.x; w.y=b.y; w.z=b.z; w.yaw=b.yaw; w.speed=std::max(0.,b.speed); w.body=b.body; w.at=b.at; w.feel={}; w.vz=b.vz; w.air=b.air; w.swims=b.swims; w.deep=0.; w.roll=w.pitch=w.bank=0.; w.stroke=0.; w.joy=2.; w.wait=3.; w.gaat=false; w.hop=-1.;
    Troep& t=troepen[size_t(w.volk)]; t.x=t.wx=b.x; t.y=t.wy=b.y; t.vertrouwen=1.; t.schrik=t.hoort=0.; if(t.nat) Zoek(g,t,2.,30.,.7,9.);
}
// Where the one under him goes, the others go too: behind it and beside it, the little ones closest.
bool Dieren::Wild::Mee(Game& g,Wezen& w,double dt)
{
    if(leen<0 || alle[size_t(leen)].volk!=w.volk) return false;
    const Wezen& o=alle[size_t(leen)]; const Tred& a=Treden(w); const int me=int(&w-alle.data()),nth=me-Eerste[w.volk]-(me>leen?1:0); const double size=Kaarten[w.volk].groot?1.:.6,side=(nth&1?1.:-1.)*(1.5+.7*(nth/2))*size,back=(1.6+1.7*nth)*size,c=std::cos(o.yaw),s=std::sin(o.yaw);
    const double x=o.x-back*c-side*s,y=o.y-back*s+side*c,off=std::hypot(x-w.x,y-w.y); w.feel.happy=1.; w.feel.ears=-.6; w.at.watching=true; w.at.look={o.x,o.y,o.z+1.2*o.body.high};
    // Left behind a wood or a rock and out of his sight: it knows a way round, and comes running up from behind him.
    w.kwijt=off>17. && o.speed>1.?w.kwijt+dt:std::max(0.,w.kwijt-2.*dt);
    if(w.kwijt>1.2 && (w.x-o.x)*c+(w.y-o.y)*s<-4.) for(int n=0;n<8;n++) {
        const double q=o.yaw+Pi+(n&1?.13:-.13)*(1+n/2)*side/std::max(.1,std::abs(side)),r=17.+1.4*nth,px=o.x+r*std::cos(q),py=o.y+r*std::sin(q); if(!Kan(g,w,px,py) || std::abs(Grond(g,px,py)-o.z)>9.) continue;
        w.x=px; w.y=py; w.z=Grond(g,px,py); w.yaw=Rond(q+Pi); w.speed=std::max(w.speed,o.speed); w.wijk=0.; w.vz=0.; w.air=false; w.kwijt=0.; w.body.Forget(); break;
    }
    if(off>(w.gaat?.5:1.6) || o.speed>1.) Naar(w,x,y,std::clamp(std::max(0.,o.speed)+off*.55,a.loopt*.8,std::max(a.rent*1.35,off>5.?1.2*o.speed:0.)),.3);
    return true;
}

void Dieren::Wild::Weg(int volk) { troepen[size_t(volk)].is=false; troepen[size_t(volk)].rust=18.; for(int i=Eerste[volk];i<Eerste[volk+1];i++) { alle[size_t(i)].is=false; if(aait==i) aait=-1; } }

bool Dieren::Wild::Zet(Game& g,Dieren& d,int volk,double x,double y)
{
    Troep& t=troepen[size_t(volk)]; t={}; t.x=t.hx=x; t.y=t.hy=y; t.is=true; t.vertrouwen=Kent(d,volk)?.55:0.; t.wx=x; t.wy=y; const int n0=Eerste[volk],n1=Eerste[volk+1]; const Kaart& k=Kaarten[volk];
    if(k.nat) { if(volk==int(Volk::Flamingo)) Zoek(g,t,30.,70.,.12,.55); else Zoek(g,t,2.,volk==int(Volk::Olifant)?40.:26.,volk==int(Volk::Zeehond)?1.35:.7,9.); }
    const bool poel=Vijver(x,y); if(poel) { t.nat=volk==int(Volk::Eend); t.nx=vijverX; t.ny=vijverY; }                                       // at home in his own pond
    for(int i=n0;i<n1;i++) {
        Wezen& w=alle[size_t(i)]; const Wezen leeg; w=leeg; w.volk=volk; w.rol=i-n0; w.luck=Rand(); w.yaw=Rand()*6.28; w.wait=.5+3.*Rand(); w.beurt=i;
        const Lid lid=Wie(volk,w.rol,w.luck); w.breed=lid.breed; w.scale=lid.maat; w.jong=lid.jong; w.maat=lid.bij<0?-1:n0+lid.bij; w.tikker=w.jong && w.rol==k.jongen;
        const bool water=volk==int(Volk::Otter); const double room=poel?.3+2.1*std::sqrt(Rand()):k.groot?3.+9.*std::sqrt(Rand()):.6+3.4*std::sqrt(Rand());
        bool good=false; for(int n=0;n<24 && !good;n++) { const double a=Rand()*2.*Pi,r=room*(1.+n*.05); w.x=x+r*std::cos(a); w.y=y+r*std::sin(a); good=water?Diep(g,w.x,w.y)>.7:Kan(g,w,w.x,w.y); }
        if(!good) continue;
        w.is=true; w.z=Grond(g,w.x,w.y); w.swims=water; if(w.swims) w.z=g.Water(w.x,w.y,w.z+.5)-.10;
        w.doet=water?Doet::Zwemt:volk==int(Volk::Hert)?Doet::Eet:w.jong?Doet::Speelt:Doet::Rust; w.body.Make(w.breed);
    }
    if(!alle[size_t(n0)].is) { Weg(volk); return false; }
    return true;
}

// Who is where: it looks whose homes are near him, and they are there before he comes, out of his sight; and lets go of whoever is far behind.
void Dieren::Wild::Regie(Game& g,Dieren& d)
{
    const Zicht& h=d.him; int here=0,many=0; const bool high=h.flies || h.z>Terrain(h.x,h.y)+40.;
    if(std::hypot(h.x-wasX,h.y-wasY)>70.) net=2.; else net=std::max(0.,net-.5);                    // he came out of a door, or the day began: whoever lives here is here
    wasX=h.x; wasY=h.y;
    for(int v=0;v<Volken;v++) {
        Troep& t=troepen[size_t(v)]; const Kaart& k=Kaarten[v]; if(!t.is) { t.rust=std::max(0.,t.rust-.5); continue; }
        ++here; many+=Eerste[v+1]-Eerste[v]; if(leen>=0 && alle[size_t(leen)].volk==v) continue;                                  // (he sits on one of them)
        const double far=std::hypot(t.wx-h.x,t.wy-h.y); if(far>k.ver*1.3+30. || (k.schuw && t.schrik>0. && far>85.) || (far>120. && !Uur(g,v,t.hx,t.hy))) Weg(v);
    }
    if(here>=4 || many>=24) return;
    int best=-1,made=0; double bx=0.,by=0.,near=1.e9;
    for(int n=0;n<Volken;n++) {
        const int v=(n+zoek)%Volken; const Troep& t=troepen[size_t(v)]; const Kaart& k=Kaarten[v]; if(t.is || t.rust>0. || (high && !k.groot)) continue;
        auto& list=huizen[size_t(v)]; const int ci=int(std::floor(h.x/k.cel)),cj=int(std::floor(h.y/k.cel));
        for(int di=-1;di<=1;di++) for(int dj=-1;dj<=1;dj++) {
            const int i=ci+di,j=cj+dj; if(std::hypot(std::max({0.,i*k.cel-h.x,h.x-(i+1)*k.cel}),std::max({0.,j*k.cel-h.y,h.y-(j+1)*k.cel}))>k.ver) continue;
            const Huis* q=nullptr; for(const Huis& o:list) if(o.i==i && o.j==j) q=&o;
            if(!q) { if(made>=4) continue; ++made; Huis o; o.i=i; o.j=j; o.goed=Woont(g,v,i,j,o.x,o.y); if(list.size()>=40) list.erase(list.begin()); list.push_back(o); q=&list.back(); }
            if(!q->goed) continue;
            const double far=std::hypot(q->x-h.x,q->y-h.y); if(far>k.ver || far>=near) continue;
            if(net<=0. && (far<16. || (far<k.zicht && std::abs(Rond(std::atan2(q->y-h.y,q->x-h.x)-h.yaw))<1.15))) continue;      // never before his eyes
            if(!Uur(g,v,q->x,q->y)) continue;
            best=v; bx=q->x; by=q->y; near=far;
        }
    }
    // Whom he knows comes to see him: now this family, some hours later another one stands in the meadow beside his house.
    double wx=Dieren::WeiX,wy=Dieren::WeiY; Plek(wx,wy);
    if(const double home=std::hypot(wx-h.x,wy-h.y);home<170. && !high) {
        int known[Volken],n=0; for(int v=0;v<Volken;v++) if(v!=int(Volk::Eend) && v!=int(Volk::Flamingo) && v!=int(Volk::Otter) && v!=int(Volk::Krokodil) && v!=int(Volk::Zeehond) && Kent(d,v)) known[n++]=v;
        const int hour=int(g.weather.hour/2.5);
        for(int q=0;q<std::min(n,2);q++) {
            const int v=known[(hour*3+q*(n/2))%n]; const Troep& t=troepen[size_t(v)]; if(t.is || t.rust>0. || !Uur(g,v,wx,wy)) continue;
            const double x=wx+(q?17.:-15.),y=wy+(q?-7.:9.),far=std::hypot(x-h.x,y-h.y); if(net<=0. && (far<14. || (far<120. && std::abs(Rond(std::atan2(y-h.y,x-h.x)-h.yaw))<1.15))) continue;
            best=v; bx=x; by=y; break;
        }
        // And in his pond the ducks, or for a day the flamingos; the otters where his dolphin swims.
        if(best<0 && gebouwd) {
            const bool eend=Kent(d,int(Volk::Eend)),roze=Kent(d,int(Volk::Flamingo)); const int v=eend && roze?(hour%3==1?int(Volk::Flamingo):int(Volk::Eend)):eend?int(Volk::Eend):roze?int(Volk::Flamingo):-1;
            const double far=std::hypot(vijverX-h.x,vijverY-h.y); if(v>=0 && !troepen[size_t(v)].is && troepen[size_t(v)].rust<=0. && Uur(g,v,vijverX,vijverY) && (net>0. || (far>14. && (far>70. || std::abs(Rond(std::atan2(vijverY-h.y,vijverX-h.x)-h.yaw))>1.15)))) { best=v; bx=vijverX; by=vijverY; }
        }
    }
    ++zoek; if(best>=0 && !Zet(g,d,best,bx,by)) troepen[size_t(best)].rust=6.;
}

// What it wants, a few times a second. Everything that is the same for all of them; the rest is in the family's own part.
void Dieren::Wild::Denk(Game& g,Dieren& d,Wezen& w,double dt)
{
    Troep& t=troepen[size_t(w.volk)]; const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y);
    w.feel={}; w.at.reach=0.; w.at.watching=false; w.gaat=false; w.clock+=dt; w.wait-=dt; w.stroke=std::max(0.,w.stroke-dt); w.joy=std::max(0.,w.joy-dt); w.val=std::max(0.,w.val-dt);
    w.call=std::max(0.,w.call-dt); if(w.call>0.) w.feel.open=.8;
    if(w.stroke>0.) { w.feel.stroke=1.; w.feel.happy=1.; w.feel.lie=.25; w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; w.feel.ears=.5; if(w.volk==int(Volk::Leeuw) || w.volk==int(Volk::Bruin)) { w.feel.lie=1.; w.roll=Glad(w.roll,2.3,3.,dt); } return; }      // a big cat rolls over
    if(w.volk==int(Volk::Leeuw) || w.volk==int(Volk::Bruin)) w.roll=w.roll<.02?0.:Glad(w.roll,0.,3.,dt);
    if(Mee(g,w,dt)) return;
    // In a stream: out of it first, to the nearest dry place, straight on when that is as near as back. A herd that runs along with him splashes right through.
    if(w.inBeek && !Kaarten[w.volk].nat && t.ren<=0.) for(double r:{1.5,3.,5.,8.,12.,17.}) {
        double best=-2.,gx=0.,gy=0.; for(int k=0;k<12;k++) { const double q=w.yaw+k*.5236,x=w.x+r*std::cos(q),y=w.y+r*std::sin(q); if(std::cos(k*.5236)>best && Droog(g,x,y,.3)) { best=std::cos(k*.5236); gx=x; gy=y; } }
        if(best>-1.5) { Naar(w,gx,gy,a.speelt,.2); w.feel.ears=.4; w.duik=0.; return; }
    }
    if(Ruikt(g,d,w,t,dt)) return;
    if(w.jong && !w.swims && !w.air && Hond(g,d,w,t)) return;
    if(w.val>0.) { w.feel.lie=1.; w.feel.happy=1.; return; }                                             // it rolled over
    // Too loud, too fast: ears up, a look, and away. Never the penguins.
    if(t.schrik>0. && Kaarten[w.volk].schuw) {
        w.doet=Doet::Weg; w.feel.alert=1.; if(t.hoort>0.) { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.}; w.feel.ears=-1.; return; }
        const double way=std::atan2(w.y-h.y,w.x-h.x)+(w.luck-.5)*.5+(w.volk==int(Volk::Konijn)?.8*std::sin(w.clock*4.+w.luck*6.):0.); w.feel.ears=.8; if(dh<95.) Naar(w,w.x+14.*std::cos(way),w.y+14.*std::sin(way),a.rent*(.86+.14*w.luck),.5); else w.feel.alert=.4;
        return;
    }
    if(w.doet==Doet::Weg) { w.doet=Doet::Kijkt; w.clock=0.; w.wait=2.+2.*w.luck; t.x=t.wx; t.y=t.wy; }
    switch(Volk(w.volk)) {
    case Volk::Vos: Vossen(g,d,w,t,dt); break;
    case Volk::Hert: Herten(g,d,w,t,dt); break;
    case Volk::Otter: Otters(g,d,w,t,dt); break;
    case Volk::Pinguin: Pinguins(g,d,w,t,dt); break;
    default: Kudden(g,d,w,t,dt); break;
    }
}

// The vixen lies by her den and keeps an eye on it all. Her cubs play tag, tumble, fall asleep in a heap; and when he stands still, one of them comes.
void Dieren::Wild::Vossen(Game&,Dieren& d,Wezen& w,Troep& t,double)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y); const bool trusts=t.vertrouwen>.30 && dh<48. && h.foot;
    const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.1}; };
    if(w.rol==0) {
        if(d.nightly>.6 && dh>14. && h.speed<1.) { w.feel.lie=1.; w.feel.curl=1.; w.feel.sleep=w.clock>4.?1.:0.; if(home>1.5) { w.feel={}; Naar(w,t.x,t.y,a.loopt,1.); } return; }
        if(dh<34. && h.speed>.6) { look(); w.feel.ears=-1.; w.feel.sit=1.; w.wait=std::max(w.wait,1.); return; }
        if(trusts && t.vertrouwen>.7 && dh>5.) { Naar(w,h.x+4.*std::cos(w.luck*6.),h.y+4.*std::sin(w.luck*6.),a.loopt*1.6,.6); w.feel.happy=1.; look(); return; }
        if(w.wait<0.) { w.beurt=(w.beurt+1)%4; w.wait=5.+7.*Rand(); w.helX=t.x+(Rand()-.5)*9.; w.helY=t.y+(Rand()-.5)*9.; }
        if(w.beurt==0) { w.feel.lie=1.; w.feel.happy=.4; } else if(w.beurt==1) { w.feel.sit=1.; w.feel.ears=-1.; if(dh<40.) look(); } else if(w.beurt==2) Naar(w,w.helX,w.helY,a.loopt,.7);
        else { w.at.reach=1.; w.at.nose=.9; w.at.to=w.body.Out({.05*std::sin(w.clock*2.),-1.15*w.body.high,.05}); }              // she sniffs at the ground
        return;
    }
    // One comes to have a look at him, the next one a little later; they sit down before him, run off when he moves, and come again.
    if(trusts && t.vertrouwen>.22+.16*w.rol) {
        look(); w.feel.ears=-1.; const double kring=1.25+.35*w.rol,way=std::atan2(w.y-h.y,w.x-h.x);
        if(h.speed>2.6 && dh<6.) { Naar(w,h.x+9.*std::cos(way),h.y+9.*std::sin(way),a.rent*.8,.5); w.joy=1.; return; }
        if(dh>kring+.8) { Naar(w,h.x+kring*std::cos(way+.4*std::sin(w.clock*.7)),h.y+kring*std::sin(way+.4*std::sin(w.clock*.7)),dh>7.?a.speelt:a.loopt*1.5,.25); w.feel.happy=dh<9.?1.:0.; return; }
        if(w.wait<0.) { w.beurt=(w.beurt+1)%3; w.wait=2.+2.5*Rand(); if(w.beurt==1 && w.rol==1) { w.call=.5; Roep(d,w); } }
        if(w.beurt==0) w.feel.sit=1.; else if(w.beurt==1) { w.feel.happy=1.; w.feel.rise=dh<kring+.4 && w.rol==1?1.:0.; } else { const double r=way+1.1; Naar(w,h.x+(kring+.5)*std::cos(r),h.y+(kring+.5)*std::sin(r),a.speelt,.3); w.feel.happy=1.; }
        return;
    }
    if(d.nightly>.6 && std::fmod(d.clock,60.)>34.) { if(home>.9) Naar(w,t.x+.5*std::cos(w.rol*2.1),t.y+.5*std::sin(w.rol*2.1),a.loopt,.25); else { w.feel.lie=1.; w.feel.curl=1.; w.feel.sleep=1.; } return; }
    // Tag: who is it runs after another one; got you: over they go, and now it is the other way round.
    Wezen& o=alle[size_t(w.maat)]; if(!o.is || w.maat==Eerste[w.volk]+w.rol) { w.feel.sit=1.; return; }
    const double way=std::atan2(o.y-w.y,o.x-w.x),far=std::hypot(o.x-w.x,o.y-w.y);
    if(home>7.) { Naar(w,t.x,t.y,a.speelt,2.); return; }
    if(w.tikker) {
        Naar(w,o.x,o.y,a.speelt*1.12,.1); w.feel.happy=1.; w.feel.open=.4;
        if(far<.42 && o.val<=0.) { w.tikker=false; o.tikker=true; o.val=.55; o.joy=2.; w.hop=0.; w.maat=Eerste[w.volk]+1+(w.rol+int(Rand()*2.))%3; o.maat=Eerste[w.volk]+w.rol; }
        return;
    }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%5; w.wait=1.5+3.*Rand(); }
    bool hunted=false; for(int i=Eerste[w.volk]+1;i<Eerste[w.volk+1];i++) hunted|=alle[size_t(i)].tikker && alle[size_t(i)].maat==Eerste[w.volk]+w.rol && std::hypot(alle[size_t(i)].x-w.x,alle[size_t(i)].y-w.y)<4.;
    if(hunted) { const double run=way+Pi+.9*std::sin(w.clock*1.3+w.luck*6.)+(home>4.5?Rond(std::atan2(t.y-w.y,t.x-w.x)-way-Pi)*.7:0.); Naar(w,w.x+2.5*std::cos(run),w.y+2.5*std::sin(run),a.speelt,.1); w.feel.ears=.6; w.feel.happy=1.; }
    else if(w.beurt<2) { w.feel.sit=1.; w.at.watching=true; w.at.look={o.x,o.y,o.z+.3}; w.feel.ears=-1.; } else if(w.beurt==2) w.feel.lie=1.; else if(w.beurt==3) { w.at.reach=1.; w.at.nose=.9; w.at.to=w.body.Out({0.,-1.1*w.body.high,.04}); w.feel.chew=1.; } else Naar(w,t.x+3.*std::cos(w.luck*6.+w.clock*.4),t.y+3.*std::sin(w.luck*6.+w.clock*.4),a.loopt,.5);
}

// Deer graze, and now and then one of them looks up. The fawns stay by their mothers, and are the first that dare.
void Dieren::Wild::Herten(Game&,Dieren& d,Wezen& w,Troep& t,double)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y); const bool kid=w.jong; const Kaart& k=Kaarten[w.volk];
    const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; };
    if(h.foot && dh<46. && t.vertrouwen>(kid?.47*k.tam+.10*(w.rol-k.jongen):k.tam+.05*w.rol)) {
        const double kring=kid?1.15:(k.schuw?4.:2.1)+.6*w.rol,way=std::atan2(w.y-h.y,w.x-h.x); look(); w.feel.ears=-1.;
        if(h.speed>2.8 && dh<8.) { Naar(w,h.x+13.*std::cos(way),h.y+13.*std::sin(way),a.speelt*1.5,.5); return; }
        if(dh>kring+(kid?.22:.7)) { if(w.wait<0.) { w.wait=2.6+1.5*Rand(); w.beurt^=1; } if(w.beurt&1) Naar(w,h.x+kring*std::cos(way),h.y+kring*std::sin(way),kid && dh>8.?a.speelt*.6:a.loopt,kid?.12:.3); return; }     // a few steps, a pause, a few steps; a fawn all the way to his hand
        w.feel.happy=kid?1.:.4; if(kid && dh<kring+1. && w.wait<0.) { w.wait=4.+3.*Rand(); w.hop=0.; w.joy=1.5; } if(kid && dh<2.4 && h.speed<.4) { w.at.reach=.8; w.at.to={h.x+.55*std::cos(way),h.y+.55*std::sin(way),h.z+1.}; w.at.nose=.1; w.at.watching=false; }
        return;
    }
    if(dh<40. && h.speed>1.2) { look(); w.feel.alert=.7; w.feel.ears=-1.; w.wait=std::max(w.wait,.6+w.luck); return; }
    if(kid) {
        const Wezen& m=alle[size_t(w.maat)]; const double md=std::hypot(m.x-w.x,m.y-w.y);
        if(md>4.5) { Naar(w,m.x+1.3*std::cos(w.luck*6.),m.y+1.3*std::sin(w.luck*6.),md>9.?a.speelt:a.loopt*1.4,1.2); return; }
        if(w.wait<0.) { w.beurt=(w.beurt+1)%4; w.wait=2.5+5.*Rand(); if(w.beurt==1) w.hop=0.; }
        if(w.beurt==1) { const double r=w.clock*1.1; Naar(w,m.x+3.4*std::cos(r),m.y+3.4*std::sin(r),a.speelt,.2); w.feel.happy=1.; if(w.hop<0. && Rand()<.06) w.hop=0.; return; }      // it runs a round and leaps for nothing
        if(w.beurt==2) { w.feel.lie=1.; w.feel.ears=-.5; return; }
    } else if(w.wait<0.) { const bool eats=w.doet!=Doet::Eet || Rand()<.45; w.doet=eats?Doet::Eet:Doet::Loopt; w.wait=eats?6.+8.*Rand():4.+3.*Rand(); const double q=Rand()*2.*Pi,r=2.+3.5*Rand(); w.helX=home>10.?t.x:w.x+r*std::cos(q); w.helY=home>10.?t.y:w.y+r*std::sin(q); }
    if(!kid && w.doet==Doet::Loopt) { Naar(w,w.helX,w.helY,a.loopt,.5); return; }
    if(std::fmod(w.clock+w.luck*17.,17.)<3.2) { w.feel.ears=-1.; w.feel.chew=1.; w.at.watching=dh<60.; w.at.look={h.x,h.y,h.z+1.}; return; }            // it looks up, chewing
    Graast(w,1.e9,h);
}

// Otters swim rounds, dive after each other and float on their backs, paw in paw. When he swims they come and swim round him.
void Dieren::Wild::Otters(Game& g,Dieren& d,Wezen& w,Troep& t,double dt)
{
    const Zicht& h=d.him; const double dh=std::hypot(h.x-w.x,h.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y); const Wezen& first=alle[size_t(Eerste[w.volk])];
    const bool friendly=(h.swims || (h.foot && Diep(g,h.x,h.y)>-1.5)) && dh<44. && (t.vertrouwen>.2 || h.swims); const bool dives=t.schrik>0.;
    if(!w.swims) { double q=0.; for(int k=0;k<8;k++) if(Diep(g,w.x+5.*std::cos(k*.785),w.y+5.*std::sin(k*.785))>.5) { q=k*.785; Naar(w,w.x+5.*std::cos(q),w.y+5.*std::sin(q),2.6,.2); break; } w.feel.happy=1.; if(!w.gaat) Naar(w,t.x,t.y,2.6,.5); return; }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%6; w.wait=w.beurt==2 || w.beurt==5?6.+4.*Rand():2.+2.5*Rand(); if(w.beurt==4 && !w.air) { w.vz=3.2; w.air=true; } }
    const double under=dives?1.6:w.beurt==1 || w.beurt==3?.9*std::max(0.,std::sin(w.clock*1.6)):0.; w.deep=Glad(w.deep,std::min(under,std::max(0.,Diep(g,w.x,w.y)-.55)),2.4,dt);
    const bool back=!dives && !friendly && (w.beurt==2 || w.beurt==5) && w.rol<2; w.roll=Glad(w.roll,back?Pi:0.,3.,dt); w.doet=back?Doet::Drijft:Doet::Zwemt;
    if(back) { if(w.rol==1 && first.is) { Naar(w,first.x-.34*std::sin(first.yaw)*1.,first.y+.34*std::cos(first.yaw),.5,.05); } w.feel.happy=1.; w.at.reach=0.; return; }
    double cx=friendly?h.x:t.x,cy=friendly?h.y:t.y,r=friendly?2.2+.9*w.rol:3.+1.6*w.rol;
    if(friendly && !h.swims) { const double l=std::max(1.,std::hypot(t.x-h.x,t.y-h.y)),ux=(t.x-h.x)/l,uy=(t.y-h.y)/l; for(double u=0.;u<l;u+=.8) if(Diep(g,h.x+ux*u,h.y+uy*u)>.65) { cx=h.x+ux*(u+1.2); cy=h.y+uy*(u+1.2); r=1.+.7*w.rol; break; } }      // as close to him as there is water
    const double q=std::atan2(w.y-cy,w.x-cx)+(w.rol%2?-.9:.9); double x=cx+r*std::cos(q),y=cy+r*std::sin(q);
    if(Diep(g,x,y)<.5) { x=t.x+(Rand()-.5)*4.; y=t.y+(Rand()-.5)*4.; }
    if(home>24.) { if(friendly) { t.x+=(h.x-t.x)*.02; t.y+=(h.y-t.y)*.02; if(Diep(g,t.x,t.y)<.8) { t.x=w.x; t.y=w.y; } } else { x=t.x; y=t.y; } }
    Naar(w,x,y,dives?4.:w.beurt==0?1.4:2.6,.3); if(friendly) { w.feel.happy=1.; w.at.watching=dh<7.; w.at.look={h.x,h.y,h.z+.8}; }
}

// Penguins walk in a line behind whoever knows the way, and slide on their fronts as soon as it goes down. When he comes they stand round him and
// do what he does: he jumps, they jump, one after the other; he walks, they come after him.
void Dieren::Wild::Pinguins(Game& g,Dieren& d,Wezen& w,Troep& t,double)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y); const int i0=Eerste[w.volk];
    const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.}; };
    if(horde>0.) { if(w.voices!=int(klok/9.) && horde<1.35-.11*w.rol) { Roep(d,w); w.voices=int(klok/9.); }
        w.feel.roar=1.; w.feel.happy=1.; look(); return; }                                      // somebody honks: they honk back, flippers out
    if(h.foot && dh<26. && (t.vertrouwen>.12 || dh<9.)) {
        const double way=w.luck*.3+(w.rol-4)*.36,front=h.yaw; const bool still=h.speed<.5;
        const double r=still?2.3+.35*(w.rol&1):1.6+.62*w.rol,q=still?front+way:front+Pi+.25*std::sin(w.rol*2.4); const double x=h.x+r*std::cos(q),y=h.y+r*std::sin(q),off=std::hypot(x-w.x,y-w.y);
        if(off>.7) Naar(w,x,y,off>5.?a.rent*1.25:a.speelt*1.2,.35);
        look(); w.feel.happy=still && off<1.?.8:0.; if(!still) w.feel.alert=.3;
        return;
    }
    if(w.rol==0) {
        if(w.wait<0.) { w.beurt^=1; w.wait=w.beurt?10.+8.*Rand():3.+3.*Rand(); if(w.beurt) for(int n=0;n<10;n++) { const double q=Rand()*2.*Pi,r=9.+14.*Rand(),x=t.x+r*std::cos(q),y=t.y+r*std::sin(q); if(Droog(g,x,y) && (Snowfield(x,y,Terrain(x,y))>.25 || Ijs(g,x,y))) { w.helX=x; w.helY=y; break; } if(n==9) { w.helX=t.x; w.helY=t.y; } } }
        if(w.beurt) Naar(w,w.helX,w.helY,a.loopt,.8); else { w.feel.happy=1.; if(dh<40.) look(); }
        return;
    }
    const Wezen& o=alle[size_t(i0+w.rol-1)]; const double gap=std::hypot(o.x-w.x,o.y-w.y); if(gap>.85) Naar(w,o.x-.7*std::cos(o.yaw),o.y-.7*std::sin(o.yaw),gap>3.?a.rent:a.loopt*1.25,.15); else if(std::sin(w.clock*.6+w.luck*6.)>.7) w.feel.happy=1.;
}

// It goes: round what stands in the way, up and down with the ground, through the air and the water.
void Dieren::Wild::Ga(Game& g,Wezen& w,double dt)
{
    const Tred& a=Treden(w); const bool otter=w.volk==int(Volk::Otter),penguin=w.volk==int(Volk::Pinguin);
    if(w.vliegt) { Wiekt(g,w,troepen[size_t(w.volk)],dt); return; }
    if(w.mee) { Lift(g,g.dieren,w,dt); return; }
    const double dx=w.gx-w.x,dy=w.gy-w.y,far=std::hypot(dx,dy); const double e=w.gaat?Rond(std::atan2(dy,dx)+w.wijk-w.yaw):0.;
    double want=w.gaat && far>w.near?w.pace*std::clamp(1.25-std::abs(e)*.8,.12,1.)*std::clamp((far-w.near)/(.25*w.pace+.15),.3,1.):0.;
    if(w.buik) {
        // On its front: down goes by itself.
        const double r=.8,c=std::cos(w.yaw),s=std::sin(w.yaw); const bool ijs=Ijs(g,w.x,w.y); const double steep=ijs?0.:(Terrain(w.x+r*c,w.y+r*s)-Terrain(w.x-r*c,w.y-r*s))/(2.*r); w.speed=std::clamp(w.speed+(-9.5*std::clamp(steep,-.8,.8)-(ijs?.55:.75)-.02*w.speed*w.speed)*dt,0.,11.);
        if(w.speed<1. || !w.gaat) w.buik=false;
    } else w.speed=Toe(w.speed,want,(want>w.speed?a.trekt:a.trekt*1.4)*dt);
    const double most=a.draait/(1.+w.speed*.12); w.spin=Glad(w.spin,want>0. || w.buik?std::clamp(e*3.2,-most,most):0.,9.,dt); w.yaw=Rond(w.yaw+w.spin*dt);
    w.x+=std::cos(w.yaw)*w.speed*dt; w.y+=std::sin(w.yaw)*w.speed*dt;
    const double hole=w.volk==int(Volk::Stokstaart)?w.deep:0.,f=g.Floor(w.x,w.y,w.z+(w.volk==int(Volk::Eend)?w.swims?.28:.48:.7)+hole)-hole,level=f<8. || Kaarten[w.volk].nat || w.inBeek?g.Water(w.x,w.y,f+.05):-99.; const bool deep=level-f>(otter?.28:.5)*w.scale*w.body.high+.1;
    if(w.air) { w.vz=std::max(w.vz-10.5*dt,-11.); w.z+=w.vz*dt; const double base=deep?level-.1:f; if(w.z<=base) { w.z=std::min(base,w.z+(2.5+.5*w.speed)*dt); if(w.vz<=0. || base-w.z>.25) { w.air=false; w.vz=0.; w.swims=deep; } } return; }      // the ground comes up to meet it: no jerk
    w.swims=deep;
    if(deep) w.z=Toe(w.z,Glad(w.z,level-(otter?.10:w.volk==int(Volk::Krokodil)?.33*w.scale:.32*w.body.high*w.scale)-w.deep,8.,dt),(otter?6.:2.8)*dt); else w.z=Toe(w.z,Glad(w.z,f,f>w.z?16.:20.,dt),std::min(9.,std::max(2.4,1.3*w.speed+6.*w.body.high*w.scale))*dt);      // a duck climbs over the edge of the pond, a lion does it in one step
    // Little leaps for joy, and big ones over whatever there is when they run.
    if(w.hop<-1.) { w.hop+=dt; if(w.hop>=-1.) { w.hop=-1.; w.vz=2.7; w.air=true; } }
    else if(w.hop>=0.) { w.hop=-1.; w.vz=w.volk==int(Volk::Hert)?3.4:2.1; w.air=!deep; }
    else if(w.volk==int(Volk::Hert) && w.speed>7. && !deep && std::fmod(w.clock+w.luck*2.,1.25)<dt*8. && Terrain(w.x+7.*std::cos(w.yaw),w.y+7.*std::sin(w.yaw))>w.z-1.6) { w.vz=2.9; w.air=true; }
    else if(w.volk==int(Volk::Konijn) && !deep && w.speed>.35) { w.vz=1.15+.12*w.speed; w.air=true; }                                                      // a rabbit does not walk
    if(penguin && !w.buik && !deep && w.gaat && w.speed>.3) { const double c=std::cos(w.yaw),s=std::sin(w.yaw); if(const bool ijs=Ijs(g,w.x,w.y); ijs?far>3. && w.speed>.75 && std::abs(e)<.5:(Terrain(w.x+1.4*c,w.y+1.4*s)-Terrain(w.x,w.y))/1.4<-.13) { w.buik=true; w.speed=std::max(w.speed,ijs?2.7:1.6); } }      // over the ice they go on their fronts wherever it is far
}

// ---- Birds.
bool Dieren::Wild::Tak(const Game& g,double x,double y,double from,double to,double& px,double& py,double& pz)
{
    int seen=0; bool found=false;
    g.crash.Posts(x,y,to,[&](int,const Frail& f) {
        if(f.down || f.high<1. || f.high>9. || (f.kind!=Brittle::Lamp && f.kind!=Brittle::Sign && f.kind!=Brittle::Fence && f.kind!=Brittle::Signal && f.kind!=Brittle::Flag)) return;
        const double q=std::hypot(f.x-x,f.y-y); if(q<from || q>to || std::abs(f.z-Terrain(x,y))>12. || g.dieren.Lijn(f.x,f.y,f.z+f.high+.2)<4.) return;
        if(Rand()*double(++seen)<1.) { px=f.x; py=f.y; pz=f.z+f.high; found=true; }
    });
    if(found) return true;
    // No lamp and no sign: the edge of a roof or of a wall, on his side.
    g.crash.Walls(g.walls).Near(x,y,to,[&](int i) {
        const Block& b=g.walls[size_t(i)]; const double ground=Terrain(x,y); if(b.top<ground+1.4 || b.top>ground+11. || b.halfX>60. || b.halfY>60.) return;
        const double ex=std::clamp(x,b.x-b.halfX+.06,b.x+b.halfX-.06),ey=std::clamp(y,b.y-b.halfY+.06,b.y+b.halfY-.06),q=std::hypot(ex-x,ey-y); if(q<from || q>to || g.dieren.Lijn(ex,ey,b.top+.2)<4. || g.Obstructed(ex,ey,b.top+.08,.12,.5)) return;
        if(Rand()*double(++seen)<1.) { px=ex; py=ey; pz=b.top; found=true; }
    });
    // Nothing at all: then it sits down in the grass.
    for(int n=0;n<24 && !found;n++) { const double q=Rand()*2.*Pi,r=from+(std::min(to,from+9.)-from)*Rand(),ex=x+r*std::cos(q),ey=y+r*std::sin(q); const double land=Terrain(ex,ey); if(land<.35 || std::abs(Terrain(ex+.8,ey)-land)>.7 || std::abs(Terrain(ex,ey+.8)-land)>.7 || g.Obstructed(ex,ey,std::max(land,g.Floor(ex,ey,land+.5))+.1,.25,.6)) continue; px=ex; py=ey; pz=std::max(land,g.Floor(ex,ey,land+.5)); found=true; }
    return found;
}
bool Dieren::Wild::Zweeft(Game& g,Vogel& u,double pace,double dt)
{
    // Much too high for where it wants to be: it comes down in a bow and does not fall.
    const double dx=u.tx-u.x,dy=u.ty-u.y,far=std::hypot(dx,dy);
    // Ten times a second it looks before it: round a trunk along the free side; and before a wall it brakes, climbs, and goes over.
    if((u.kijkt-=dt)<=0.) {
        u.kijkt=.1; u.wijkt=0.; u.muur=false; const double ver=std::min(far-1.,2.+.6*u.speed),op=u.z+.2;
        const auto vrij=[&](double off) { for(double q:{.4,.7,1.}) if(g.Obstructed(u.x+ver*q*std::cos(u.yaw+off),u.y+ver*q*std::sin(u.yaw+off),op,.35,.5)) return false; return true; };
        if(far>3. && !vrij(0.)) { u.muur=true; const double kant=u.luck>.5?1.:-1.; for(double off:{.45*kant,-.45*kant,.9*kant,-.9*kant}) if(vrij(off)) { u.wijkt=off; u.muur=false; break; } }
    }
    const double over=std::clamp((u.z-u.tz-2.2-far*.5)*.35,0.,1.),e=u.wijkt!=0.?u.wijkt:(far>.3?Rond(std::atan2(dy,dx)-u.yaw):0.)*(1.-over)+over*(u.luck>.5?.8:-.8);
    const double want=std::min(pace,.9+far*.62+over*6.)*(u.muur?.12:1.); u.speed=Glad(u.speed,want*(1.-.45*std::min(1.,std::abs(e))),u.muur?5.:1.6,dt);
    const double turn=std::clamp(e*1.9,-1.5,1.5)*(far<6.?1.8:1.); u.yaw=Rond(u.yaw+turn*dt); u.bank=Glad(u.bank,std::clamp(turn*.55,-.6,.6)*std::min(1.,u.speed/4.),4.,dt);
    if(far>.02) { u.recht=Glad(u.recht,u.wijkt!=0.?0.:std::clamp(1.-far/7.,0.,1.)*(1.-over),9.,dt); const double w=u.recht,vx=u.speed*(std::cos(u.yaw)*(1.-w)+dx/far*w),vy=u.speed*(std::sin(u.yaw)*(1.-w)+dy/far*w),s=over>0.?1.:std::min(1.,far/std::max(1.e-6,std::hypot(vx,vy)*dt));      // (never past it)
        u.x+=vx*dt*s; u.y+=vy*dt*s; }
    // Over whatever stands in the way, down along a bow at the end.
    const double voorX=u.x+std::cos(u.yaw)*std::min(far,6.),voorY=u.y+std::sin(u.yaw)*std::min(far,6.),land=g.Floor(voorX,voorY,u.z+6.),goal=u.tz+std::min(7.,far*.22),bodem=Terrain(u.x,u.y),voor=Terrain(u.x+std::cos(u.yaw)*std::min(far,5.),u.y+std::sin(u.yaw)*std::min(far,5.));
    // A deck high above the ground with nothing under it: below it through, and not up against it. A roof under its feet: not down through that.
    const bool onder=!u.muur && land>u.z+.6 && land>Terrain(voorX,voorY)+3.; double hoog=far>14. && !onder?std::max(goal,land+4.5):goal;
    if(onder) hoog=std::min(hoog,std::max(u.z,goal)); else if(far>2.5) hoog=std::max({hoog,land<u.z+.6?land+.8:goal,g.Floor(u.x,u.y,u.z)+.8});
    if(u.muur) hoog=std::max(hoog,u.z+3.);
    const double high=std::max(hoog,std::max(bodem,voor)+std::min(1.6,.3*far));
    const double rise=std::clamp((high-u.z)*1.3,-3.2,3.4); u.vz=Glad(u.vz,rise,2.6,dt); u.z+=u.vz*dt; if(far<1. && over<=0.) u.z+=std::clamp((u.tz-u.z)*5.,-3.2,3.2)*dt; if(u.z<bodem+.02) u.z=std::min(bodem+.02,u.z+6.*dt);      // a slope: over it, not into it
    u.pitch=Glad(u.pitch,far<4.?.55*(1.-far/4.):std::clamp(u.vz*.06,-.2,.35),3.,dt); u.flap=Glad(u.flap,u.vz>.4 || far<5.?.85:std::sin(u.clock*.9+u.luck*6.)>.1?.40:.04,3.,dt);
    if(far>.10 || std::abs(u.z-u.tz)>.12) return false;
    u.x=u.tx; u.y=u.ty; u.z=u.tz; u.speed=u.vz=0.; u.bank=0.; u.recht=u.wijkt=0.; u.muur=false; return true;
}
// What is built on the meadow looks for a level place of its own, as near as it can to where it was meant: whatever the land is like there. The same on both PCs.
struct Afstand { double x,y,r; };
static void Vlak(double& x,double& y,double halfX,double halfY,double far,const std::vector<Afstand>& weg)
{
    double best=1.e9,bx=x,by=y; const int most=int(far/2.);
    const auto kijk=[&](double X,double Y,double off) {
        double cost=off*.12; for(const auto& w:weg) cost+=std::max(0.,w.r-std::hypot(X-w.x,Y-w.y))*4.; if(cost>=best) return;
        double low=1.e9,high=-1.e9; for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) { const double z=Terrain(X+halfX*a*.5,Y+halfY*b*.5); low=std::min(low,z); high=std::max(high,z); }
        cost+=std::max(0.,high-low-.25)*12.+(low<1.?60.:0.); if(cost>=best) return;
        for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) if(Reserved(X+halfX*a*.5,Y+halfY*b*.5)) { cost+=80.; a=b=3; }
        if(cost<best-1.e-9) { best=cost; bx=X; by=Y; }
    };
    kijk(x,y,0.); for(int i=-most;i<=most;i++) for(int j=-most;j<=most;j++) if(const double off=std::hypot(i*2.,j*2.); off<=far && off>0.) kijk(x+i*2.,y+j*2.,off);
    x=bx; y=by;
}
void Dieren::Wild::Paal(const Game& g)
{
    std::vector<Afstand> weg; double wx=WeiX,wy=WeiY,nx=NestX,ny=NestY; Plek(wx,wy); Plek(nx,ny); weg.push_back({nx,ny,9.});
    paalX=PaalX; paalY=PaalY; Plek(paalX,paalY); Vlak(paalX,paalY,1.,1.,10.,weg); paalZ=std::max(Terrain(paalX,paalY),g.Floor(paalX,paalY,Terrain(paalX,paalY)+1.)); weg.push_back({paalX,paalY,9.});
    stalX=StalX; stalY=StalY; Plek(stalX,stalY); Vlak(stalX,stalY,5.,3.2,16.,weg); stalZ=1.e9; for(double x:{-4.,0.,4.}) for(double y:{-2.3,2.3}) stalZ=std::min(stalZ,Terrain(stalX+x,stalY+y)); kistX=stalX-5.9; kistY=stalY-1.9; kistZ=1.e9; for(double x:{-.35,.35}) for(double y:{-.25,.25}) kistZ=std::min(kistZ,Terrain(kistX+x,kistY+y)); weg.push_back({stalX,stalY,13.});
    // Nobody of the meadow has his own place in the water.
    for(int i=0;i<Vast;i++) if(const auto& a=Dieren::Van(i); a.waar!=Waar::Zee) weg.push_back({wx+a.weiX,wy+a.weiY,6.5});
    vijverX=VijverX; vijverY=VijverY; Plek(vijverX,vijverY); Vlak(vijverX,vijverY,5.6,4.4,34.,weg); vijverZ=-1.e9; for(double x:{-1.,-.5,0.,.5,1.}) for(double y:{-1.,0.,1.}) vijverZ=std::max(vijverZ,Terrain(vijverX+x*(VijverHalfX-.4),vijverY+y*(VijverHalfY-.4))-.04);
}

// The stable: 9 m wide, 5.4 m deep, thatched. Straight on the grid, like everything he can walk into. Over the ridge the roof is a stair of low steps.
void Dieren::Wild::Bouw(Game& g)
{
    if(gebouwd || paalZ<-.5) return;
    gebouwd=true; const auto in=[&](double x,double y,double hx,double hy,double low,double top,bool deck) { Block b{stalX+x,stalY+y,hx,hy,stalZ+top,stalZ+low}; b.deck=deck; g.walls.push_back(b); };
    for(double x:{-4.2,0.,4.2}) { in(x,-2.3,.13,.13,-1.,2.9,false); in(x,2.3,.13,.13,-1.,2.5,false); }
    in(0.,2.43,4.3,.07,-1.,2.5,false); for(double s:{-1.,1.}) in(s*4.33,.85,.07,1.5,-1.,2.0,false);
    in(2.55,.85,1.02,.26,-1.,.80,false);
    in(kistX-stalX,kistY-stalY,.36,.26,kistZ-stalZ-.5,kistZ-stalZ+.42,true);        // the crate with apples
    for(const Krat& k:Dieren::Kratten()) { const bool vrij=!g.Obstructed(k.x,k.y,k.z+.3,1.1,1.6) && !g.Pool(k.x,k.y,Terrain(k.x,k.y)+.12); kratGoed.push_back(vrij); if(!vrij) continue; const bool dwars=std::abs(std::sin(k.yaw))>.7071; Block b{k.x,k.y,dwars?.26:.36,dwars?.36:.26,k.z+.42,k.z-.5}; b.deck=true; g.walls.push_back(b); }
    for(int i=0;i<7;i++) { const double y=-3.08+i*.88,at=y+.44,k=at<0.?(4.35-2.95-.1)/2.3:(4.35-2.55-.1)/2.3,top=4.35+.16-std::sqrt(at*at+.05)*k+.19; in(0.,at,4.95,.45,top-.36,top,true); }
    in(paalX-stalX,paalY-stalY,.14,.14,paalZ-stalZ-1.,paalZ-stalZ+6.1,false); Block nest{paalX,paalY,.62,.62,paalZ+PaalHoog-.05,paalZ+6.1}; nest.deck=true; g.walls.push_back(nest);
    // The pond: water in the shape of a cross, a floor of mud, stones all round, and the house of the ducks on its post.
    const auto rand=[&](double x,double y,double hx,double hy,double low,double top) { Block b{vijverX+x,vijverY+y,hx,hy,vijverZ+top,vijverZ+low}; b.deck=true; g.walls.push_back(b); };
    const double a=VijverHalfX-VijverRond,q=VijverHalfY-VijverRond; g.basins.push_back({vijverX,vijverY,a+.35,VijverHalfY-.1,vijverZ+VijverDiep,VijverDiep}); g.basins.push_back({vijverX,vijverY,VijverHalfX-.1,q+.35,vijverZ+VijverDiep,VijverDiep});
    rand(0.,0.,VijverHalfX-.1,VijverHalfY-.1,-1.5,.03); for(double s:{-1.,1.}) { rand(0.,s*VijverHalfY,a+.2,.26,-1.5,.47); rand(s*VijverHalfX,0.,.26,q+.2,-1.5,.47); for(double t:{-1.,1.}) for(double w:{.40,.785,1.17}) rand(s*(a+VijverRond*std::cos(w)),t*(q+VijverRond*std::sin(w)),.33,.33,-1.5,.47); }
    rand(-1.75,-.55,.08,.08,-1.5,.72); rand(-1.75,-.55,.46,.42,.70,1.42);
}

// The owl comes when it is dark, sits down near him without a sound and follows him with its head. When he stands still long enough it comes closer, and
// then it knows him. (On his shoulder it hid him from himself: opSchouder.) Whoever runs has a lamp without an owl.
void Dieren::Wild::Uilen(Game& g,Dieren& d,Vogel& u,double dt)
{
    const Zicht& h=d.him; const bool dark=d.nightly>.55 && g.weather.now!=Climate::Storm; const double dh=std::hypot(h.x-u.x,h.y-u.y); const bool bekend=(d.kent>>UilBit&1u)!=0u;
    if(!u.is) {
        if(!dark || (u.wait-=dt)>0. || !h.foot) return;
        u.wait=2.5; double x,y,z; if(!Tak(g,h.x,h.y,9.,34.,x,y,z)) return;
        const Vogel leeg; u=leeg; u.is=true; u.luck=Rand(); u.body.Make(Breed::Uil); const double way=std::atan2(y-h.y,x-h.x)+(Rand()-.5)*1.2; u.x=x+46.*std::cos(way); u.y=y+46.*std::sin(way); u.z=std::max(z,Terrain(u.x,u.y))+9.; u.yaw=way+Pi; u.speed=7.; u.tx=x; u.ty=y; u.tz=z; u.doet=Vlucht::Vliegt; u.straks=Vlucht::Zit; return;
    }
    u.clock+=dt; u.wait-=dt; u.call=std::max(0.,u.call-dt); u.feel={}; u.at.reach=0.; u.at.watching=false;
    const auto go=[&](double x,double y,double z,Vlucht then,bool gone) { u.tx=x; u.ty=y; u.tz=z; u.straks=then; u.heen=gone; u.doet=Vlucht::Vliegt; u.clock=0.; u.speed=std::max(u.speed,2.5); u.vz=std::max(u.vz,1.6); };
    const auto off=[&](bool gone) { double x,y,z; const double way=std::atan2(u.y-h.y,u.x-h.x); if(!gone && Tak(g,h.x+16.*std::cos(way),h.y+16.*std::sin(way),6.,34.,x,y,z)) go(x,y,z,Vlucht::Zit,false); else go(u.x+70.*std::cos(way),u.y+70.*std::sin(way),u.z+14.,Vlucht::Zit,true); };
    if(u.doet==Vlucht::Vliegt) {
        u.feel.flap=u.flap; u.at.watching=true; u.at.look={h.x,h.y,h.z+1.2};
        if(u.straks==Vlucht::Schouder) { if(h.speed>3.4 || !h.foot) { off(false); return; } u.tx=h.x-.17*std::sin(h.yaw)*-1.; u.ty=h.y+.17*std::cos(h.yaw)*-1.; u.tz=h.z+1.03; }
        if(Zweeft(g,u,u.straks==Vlucht::Schouder?5.:8.,dt)) { if(u.heen) { u.is=false; u.wait=20.; return; } u.doet=u.straks; u.clock=0.; u.wait=4.+3.*Rand(); if(u.doet==Vlucht::Schouder) { d.kent|=1u<<UilBit; d.cheer=std::max(d.cheer,.8); d.Tell(Zeg::Dans,u.x,u.y,u.z,.35,-1); d.Tell(Zeg::Aai,h.x,h.y,h.z+1.,1.,-1); } }
        return;
    }
    u.feel.fold=1.;
    if(u.doet==Vlucht::Schouder) {
        // On his shoulder: it rides along, looks where he looks, and now and then into his face.
        u.x=h.x+.17*std::sin(h.yaw); u.y=h.y-.17*std::cos(h.yaw); u.z=h.z+1.03; u.yaw=Rond(u.yaw+std::clamp(Rond(h.yaw-u.yaw)*9.,-9.,9.)*dt); u.feel.happy=.5; u.speed=0.;
        const bool face=std::fmod(u.clock,9.)<2.6; u.at.watching=true; u.at.look=face?dino::V3{h.x,h.y,h.z+1.2}:dino::V3{h.x+12.*std::cos(h.yaw+.6*std::sin(u.clock*.5)),h.y+12.*std::sin(h.yaw+.6*std::sin(u.clock*.5)),h.z+1.2};
        if(u.wait<0. && u.clock>3.) { u.wait=11.+8.*Rand(); u.call=.9; ++u.voices; d.Tell(Zeg::Stem,u.x,u.y,u.z,1.,Wilde+VogelStem); }
        if(h.speed>4.4 || !h.foot || d.Busy() || g.airborne) off(false); else if(!dark) off(true);
        return;
    }
    u.at.watching=true; if(dh<60.) u.at.look={h.x,h.y,h.z+1.2}; else { if(std::fmod(u.clock,5.)<dt) { const double q=Rand()*6.28; u.lookX=u.x+9.*std::cos(q); u.lookY=u.y+9.*std::sin(q); u.lookZ=u.z-1.; } u.at.look={u.lookX,u.lookY,u.lookZ}; }
    if(u.call>0.) { u.feel.open=.5; u.feel.happy=1.; }
    if(!dark || dh>90.) { off(true); return; }
    if(lawaai>14. && dh<20.) { u.wait=2.; off(false); return; }
    if(d.Lijn(u.x,u.y,u.z+.2)<2.9) { off(false); return; }                        // it sits between the lens and him: another lamp
    if(u.wait<0.) { u.wait=9.+9.*Rand(); u.call=1.1; ++u.voices; d.Tell(Zeg::Stem,u.x,u.y,u.z,1.,Wilde+VogelStem); }
    if(h.speed>1.5) u.beurt=0;
    if(h.foot && !d.Busy() && h.quiet>(bekend?4.5:9.) && u.clock>3. && dh<42.) {
        if(opSchouder) { go(h.x,h.y,h.z+1.03,Vlucht::Schouder,false); return; }
        if(u.beurt==0) { u.beurt=1; double x,y,z; if(dh>9. && Tak(g,h.x+3.5*std::cos(h.yaw),h.y+3.5*std::sin(h.yaw),.5,7.5,x,y,z)) { go(x,y,z,Vlucht::Zit,false); return; } }
        if(u.beurt==1) { u.beurt=2; u.call=1.1; ++u.voices; d.Tell(Zeg::Stem,u.x,u.y,u.z,1.,Wilde+VogelStem); if(!bekend) { d.kent|=1u<<UilBit; d.cheer=std::max(d.cheer,.8); d.Tell(Zeg::Dans,u.x,u.y,u.z,.35,-1); d.Tell(Zeg::Aai,h.x,h.y,h.z+1.,1.,-1); } }
    }
}

// Two storks and their nest. By day one of them stands on it and claps with its bill when he calls; the other one steps through the grass after frogs, or
// sails round high up without a beat. At night they stand on the nest together.
// From the church on the hill to the pole beside his meadow: the storks have a nest on both, and they live on the one that is nearest to him. They only
// move when he is too far away from the old one to see them go.
bool Dieren::Wild::Kerk(double& x,double& y,double& z)
{
    static const V3 top=[]() {
        for(const auto& l:wijk::Lots(wijk::OldTown)) if(!std::strcmp(l.name,"gevel/Kerk")) { constexpr double achter=31.4,nok=16.45; return V3{l.x-achter*std::cos(l.yaw),l.y-achter*std::sin(l.yaw),Ground+l.z+nok}; }      // on the ridge, at the far end of the nave (Tools/gevel/groot.py, kerk)
        return V3{0.,0.,-99.}; }();
    x=top.x; y=top.y; z=top.z; return z>0.;
}
void Dieren::Wild::Nest(double dt,double x,double y)
{
    if((nestKijkt-=dt)>0. || paalZ<-.5) return;
    nestKijkt=1.3; double kx=0.,ky=0.,kz=0.; const bool kerk=Kerk(kx,ky,kz) && std::hypot(kx-x,ky-y)<std::hypot(paalX-x,paalY-y);
    if(nestZ>0. && (int(kerk)==nestNr || std::hypot(nestX-x,nestY-y)<430.)) return;
    nestNr=kerk; nestX=kerk?kx:paalX; nestY=kerk?ky:paalY; nestZ=kerk?kz+.50:paalZ+PaalHoog; for(int i=Ooievaar;i<Toekan;i++) vogels[size_t(i)].is=false;
}
void Dieren::Wild::Ooievaars(Game& g,Dieren& d,Vogel& o,int nth,double dt)
{
    const Zicht& h=d.him; const double home=std::hypot(h.x-nestX,h.y-nestY);
    if(home>420.) { o.is=false; return; }
    if(!o.is) {
        const Vogel leeg; o=leeg; o.is=true; o.soort=1; o.luck=Rand(); o.body.Make(Breed::Ooievaar); o.x=nestX+(nth?-.28:.28); o.y=nestY+(nth?.18:-.18); o.z=nestZ; o.yaw=nth?2.6:-.4; o.doet=Vlucht::Nest; o.wait=nth?9.:30.;
    }
    o.clock+=dt; o.wait-=dt; o.feel={}; o.at.reach=0.; o.at.watching=false; const double dh=std::hypot(h.x-o.x,h.y-o.y); const bool day=d.nightly<.45 && g.weather.now!=Climate::Storm;
    const auto go=[&](double x,double y,double z,Vlucht then) { if(o.doet!=Vlucht::Kring) d.Tell(Zeg::Stem,o.x,o.y,o.z+.4,1.,Wilde+VogelStem+3); o.tx=x; o.ty=y; o.tz=z; o.straks=then; o.doet=Vlucht::Vliegt; o.clock=0.; o.speed=std::max(o.speed,2.5); o.vz=std::max(o.vz,1.8); };
    const auto nest=[&]() { go(nestX+(nth?-.28:.28),nestY+(nth?.18:-.18),nestZ,Vlucht::Nest); };
    switch(o.doet) {
    case Vlucht::Nest:
        if(d.Lijn(o.x,o.y,o.z+.6)<2.6) { o.doet=Vlucht::Kring; o.clock=0.; o.wait=12.; o.speed=3.; o.vz=2.; return; }                    // he is up here himself: room for him
        o.feel.fold=1.; o.speed=0.; o.yaw=Rond(o.yaw+std::clamp(Rond((nth?2.6:-.4)+.5*std::sin(o.clock*.17+o.luck*6.)-o.yaw),-.6*dt,.6*dt));
        if(klept>0.) { o.feel.roar=std::min(1.,klept); o.feel.happy=1.; return; }
        if(!day) { o.feel.sleep=1.; o.feel.lie=.12; return; }
        if(dh<70.) { o.at.watching=true; o.at.look={h.x,h.y,h.z+1.}; }
        if(nth==1 && o.wait<0.) { const int k=o.beurt++%3; if(k!=1 && nestNr==0) { for(int n=0;n<12;n++) { const double q=Rand()*2.*Pi,r=9.+17.*Rand(),x=nestX+r*std::cos(q),y=nestY+r*std::sin(q); if(!Droog(g,x,y,.5)) continue; go(x,y,Terrain(x,y),Vlucht::Wei); return; } } o.doet=Vlucht::Kring; o.clock=0.; o.wait=26.+14.*Rand(); o.speed=3.; o.vz=2.; d.Tell(Zeg::Stem,o.x,o.y,o.z+.4,1.,Wilde+VogelStem+3); }
        else if(nth==0 && o.wait<0.) { o.wait=34.+30.*Rand(); klept=2.2; ++o.voices; d.Tell(Zeg::Stem,o.x,o.y,o.z+1.,1.,Wilde+VogelStem+1); }
        return;
    case Vlucht::Vliegt: o.feel.flap=o.flap; if(Zweeft(g,o,9.5,dt)) { o.doet=o.straks; o.clock=0.; o.wait=o.doet==Vlucht::Wei?30.+20.*Rand():18.+14.*Rand(); if(o.doet==Vlucht::Nest && home<140.) { klept=2.4; d.Tell(Zeg::Stem,o.x,o.y,o.z+1.,1.,Wilde+VogelStem+1); } } return;     // home again: they clap for each other
    case Vlucht::Kring: {
        // Round and round in the warm air, wings still.
        const double q=std::atan2(o.y-nestY,o.x-nestX),r=26.+8.*std::sin(o.clock*.13),off=std::hypot(o.x-nestX,o.y-nestY),goal=q+Pi*.5+std::clamp((off-r)*.06,-.9,.9),e=Rond(goal-o.yaw),turn=std::clamp(e*1.6,-.9,.9); o.speed=Glad(o.speed,8.4,.6,dt); o.yaw=Rond(o.yaw+turn*dt); o.bank=Glad(o.bank,turn*.75,2.,dt);
        o.x+=std::cos(o.yaw)*o.speed*dt; o.y+=std::sin(o.yaw)*o.speed*dt; const double high=nestZ+9.+std::min(24.,o.clock*1.1); o.vz=Glad(o.vz,std::clamp(high-o.z,-2.,2.2),1.2,dt); o.z+=o.vz*dt; o.pitch=Glad(o.pitch,.05,2.,dt); o.flap=Glad(o.flap,o.vz>1.?.75:.03,1.5,dt); o.feel.flap=o.flap;
        if(o.wait<0. || !day) nest();
        return; }
    default: {
        // Stalking through the grass, step by step, and then: got it.
        o.feel.fold=1.; if(!day || o.wait<0. || (dh<5. && h.speed>2.4) || lawaai*.5>dh || d.Lijn(o.x,o.y,o.z+.6)<2.6) { nest(); return; }
        const double part=std::fmod(o.clock+o.luck*9.,9.); double want=0.; if(part<5.) { want=.75; const double e=Rond(std::atan2(nestY-o.y,nestX-o.x)-o.yaw),out=std::hypot(o.x-nestX,o.y-nestY)>26.?std::clamp(e,-.8,.8):.5*std::sin(o.clock*.4+o.luck*6.); o.yaw=Rond(o.yaw+out*dt); if(!Droog(g,o.x+1.2*std::cos(o.yaw),o.y+1.2*std::sin(o.yaw),.3)) { want=0.; o.yaw=Rond(o.yaw+1.1*dt); } }
        else if(part>5.8 && part<8.) { const dino::Rig& rig=dino::Skeleton(Breed::Ooievaar); o.at.reach=1.; o.at.nose=1.15; o.at.to=o.body.Out({.10*std::sin(o.luck*9.+std::floor(o.clock/9.)),rig.mouth[1]*1.15,part>7.1 && part<7.35?.02:.20}); o.feel.open=part>7.1 && part<7.35?1.:0.; } else if(dh<30.) { o.at.watching=true; o.at.look={h.x,h.y,h.z+1.}; }
        o.speed=Glad(o.speed,want,2.5,dt); o.x+=std::cos(o.yaw)*o.speed*dt; o.y+=std::sin(o.yaw)*o.speed*dt; o.z=Glad(o.z,g.Floor(o.x,o.y,o.z+.6),9.,dt); o.bank=0.; o.pitch=0.; return; }
    }
}
void Dieren::Wild::Vliegen(Game& g,Dieren& d,double dt)
{
    if(paalZ<-.5) Paal(g);
    Nest(dt,d.him.x,d.him.y);
    const bool was=klept>0.; klept=std::max(0.,klept-dt); (void)was;
    toeter=std::max(0.,toeter-dt); const double sun=g.weather.Sun(); const bool above=d.him.z>-2. && !g.space.Busy();
    // In the evening the starlings, wherever he is; by day over the mud flats the waders.
    const bool avond=g.weather.hour>13. && sun<.36 && sun>-.14 && g.weather.rain<.15 && g.weather.snow<.15;
    if((wadKijkt-=dt)<0.) { wadKijkt=1.9; wad=false; if(above && d.him.z<60.) for(int k=0;k<9 && !wad;k++) { const double x=d.him.x+(k?130.*std::cos(k*.7854):0.),y=d.him.y+(k?130.*std::sin(k*.7854):0.); wad=shape::SeabedAt(x,y)==shape::Seabed::Mud && Terrain(x,y)<1.; } }
    if(zwerm.aan<=0.) zwerm.wit=!avond;
    zwerm.Step(above && (zwerm.wit?wad && d.nightly<.35 && g.weather.now!=Climate::Storm:avond),d.him.x,d.him.y,&Terrain,klok,toeter>0. && std::hypot(zwerm.mid.x-d.him.x,zwerm.mid.y-d.him.y)<150.,dt);
    School(g,d,dt); Uilen(g,d,vogels[0],dt); for(int i=Ooievaar;i<Toekan;i++) Ooievaars(g,d,vogels[size_t(i)],i-1,dt); for(int i=Toekan;i<Vogels;i++) Toekans(g,d,vogels[size_t(i)],i-Toekan,dt);
}

void Dieren::Wild::Step(Game& g,Dieren& d,double dt)
{
    Vliegen(g,d,dt);
    const Zicht& h=d.him; klok+=dt;
    // How much noise he makes: he scares nobody who walks quietly, and on the back of an animal he belongs to them.
    const bool berijder=d.Rides(); lawaai=h.flies?0.:berijder?(h.speed>8.?20.:8.):h.foot?(h.speed>5.?24.:h.speed>3.4?15.:h.speed>.8?5.:2.):h.speed>2.?32.:9.;
    const bool up=g.airborne && h.foot && !d.Busy(); sprongNu=up && !sprong; sprong=up; horde=std::max(0.,horde-dt);
    if((regie-=dt)<=0.) { regie=.5; Regie(g,d); }
    // His dog barks, and whoever hears it answers in its own way.
    blafRust=std::max(0.,blafRust-dt); if(g.pet.barks!=blaf) { const bool vers=blaf>=0 && blafRust<=0. && g.pet.met; blaf=g.pet.barks; if(vers) { const Pose p=g.pet.World(g); for(Troep& q:troepen) if(q.is && q.roept<=0. && std::hypot(q.wx-p.x,q.wy-p.y)<24.) { q.roept=1.5; blafRust=11.; } } }
    for(int v=0;v<Volken;v++) {
        Troep& t=troepen[size_t(v)]; if(!t.is) continue; t.clock+=dt; double near=1.e9,sx=0.,sy=0.; int n=0;
        for(int i=Eerste[v];i<Eerste[v+1];i++) { const Wezen& w=alle[size_t(i)]; if(!w.is) continue; near=std::min(near,std::hypot(w.x-h.x,w.y-h.y)); sx+=w.x; sy+=w.y; ++n; }
        if(n) { t.wx=sx/n; t.wy=sy/n; }
        t.hoort=std::max(0.,t.hoort-dt); t.schrik=std::max(0.,t.schrik-dt); if(v==int(Volk::Flamingo)) t.weg=std::max(0.,t.weg-dt);
        const Kaart& k=Kaarten[v]; t.roept=std::max(0.,t.roept-dt); const bool draagt=leen>=0 && alle[size_t(leen)].volk==v;
        if(draagt) { Wezen& w=alle[size_t(leen)]; const Dier& b=d.all[size_t(Rijdbaar(v))]; w.x=b.x; w.y=b.y; w.z=b.z; w.yaw=b.yaw; w.speed=b.speed; t.schrik=0.; t.vertrouwen=1.; t.x=b.x; t.y=b.y; }
        // Whoever goes fast near a herd that likes to run has it beside him.
        if(v==int(Volk::Zebra) || v==int(Volk::Rendier) || v==int(Volk::Wildpaard)) {
            const bool with=h.speed>5.5 && near<(t.ren>0.?75.:42.) && h.z<Terrain(h.x,h.y)+14. && std::hypot(t.wx-t.hx,t.wy-t.hy)<260.; const bool was=t.ren>0.;
            if(with) { if(!was) t.kant=(t.wx-h.x)*-std::sin(h.yaw)+(t.wy-h.y)*std::cos(h.yaw)>0.?1.:-1.; t.ren=2.2; } else t.ren=std::max(0.,t.ren-dt);
            if(was && t.ren<=0.) { t.x=t.wx; t.y=t.wy; Wezen& w=alle[size_t(Eerste[v])]; if(w.is) { w.val=0.; w.duik=2.2; Roep(d,w); } }                                        // and then the first of them stands up on its hind legs
            if(t.ren<=0. && near>60. && std::hypot(t.x-t.hx,t.y-t.hy)>4.) { const double l=std::hypot(t.hx-t.x,t.hy-t.y); t.x+=(t.hx-t.x)/l*dt*1.1; t.y+=(t.hy-t.y)/l*dt*1.1; }
        }
        if(draagt) {} else if(near<lawaai*(1.-.55*t.vertrouwen)) { if(t.schrik<=0. && k.schuw) { t.hoort=near<8.?.12:.55; t.vertrouwen=std::max(0.,t.vertrouwen-.25); } t.schrik=std::max(t.schrik,k.schuw?7.:3.); }
        else if(near<46. && h.speed<1.2 && h.foot) t.vertrouwen=std::min(1.,t.vertrouwen+dt*(h.quiet>2.?.055:.02)); else if(near>70.) t.vertrouwen=std::max(Kent(d,v)?.4:0.,t.vertrouwen-dt*.02);
        for(int i=Eerste[v];i<Eerste[v+1];i++) {
            Wezen& w=alle[size_t(i)]; if(!w.is || i==leen) continue;
            w.waadt=leen>=0 && alle[size_t(leen)].volk==v;
            if(sprongNu && (v==int(Volk::Pinguin) || v==int(Volk::Aap) || v==int(Volk::Stokstaart)) && w.duik<=0. && !w.mee && w.hop<0. && !w.air && !w.swims && std::hypot(w.x-h.x,w.y-h.y)<24.) w.hop=-1.-(.10+.07*w.rol);      // he jumps, they jump, one after the other; under -1: it waits for its turn
            // It thinks fifteen times a second, each at its own moment; moving goes on all the time.
            w.lag+=dt; if(w.lag>=.066) {
                w.inBeek=w.z>.35 && (g.Pool(w.x,w.y,Terrain(w.x,w.y)+.12) || (w.inBeek && !Droog(g,w.x,w.y,.3))); Denk(g,d,w,w.lag); w.lag=0.;
                if(w.gaat && w.speed>.05 && !w.swims && !w.vliegt && !w.mee) {
                    const double reach=.5+.5*w.speed; const auto open=[&](double off) { const double q=w.yaw+off; return Kan(g,w,w.x+reach*std::cos(q),w.y+reach*std::sin(q)); };
                    if(open(0.)) w.wijk=Glad(w.wijk,0.,2.,.066); else { const double q=w.luck>.5?1.:-1.; double best=q*2.2; for(double off:{.5,1.,1.6}) { if(open(q*off)) { best=q*off; break; } if(open(-q*off)) { best=-q*off; break; } } w.wijk=std::clamp(w.wijk+best*.6,-2.4,2.4); w.speed*=.86; }
                }
            }
            Ga(g,w,dt);
            if(w.stroke>0. && !w.swims) w.yaw=Rond(w.yaw+std::clamp(Rond(std::atan2(w.gy-w.y,w.gx-w.x)+(v==int(Volk::Pinguin)?0.:.7)-w.yaw),-3.*dt,3.*dt));      // it turns its cheek to him
        }
    }
    Balspel(g,d,dt);
    if(aait>=0) { const Wezen& w=alle[size_t(aait)]; if(!w.is || w.stroke<=0.) aait=-1; }
}

int Dieren::Wild::Dichtbij(const Dieren& d,double x,double y,double z,double within) const
{
    int best=-1; double near=within; for(int i=0;i<Meest;i++) { const Wezen& w=alle[size_t(i)]; if(!w.is || w.air || w.vliegt || w.mee || w.deep>.2 || std::abs(w.z-z)>1.6) continue; const double q=std::hypot(w.x-x,w.y-y)-w.scale*std::max(.25,.38*w.body.high); if(q>=within) continue; const double k=q-(!w.jong && Rijdbaar(w.volk)>=0 && Kent(d,w.volk)?1.3:0.); if(k<near) { near=k; best=i; } }
    return best;
}
void Dieren::Wild::Roep(Dieren& d,Wezen& w) { ++w.voices; w.call=std::max(w.call,.45); d.Tell(Zeg::Stem,w.x,w.y,w.z+.7*w.scale*w.body.high,w.scale,Wilde+int(&w-alle.data())); }
void Dieren::Wild::Hoort(double x,double y)
{
    toeter=.3; for(Troep& q:troepen) if(q.is && q.roept<=0. && std::hypot(q.wx-x,q.wy-y)<42.) q.roept=1.8;
    const Troep& t=troepen[size_t(Volk::Pinguin)]; if(t.is && std::hypot(t.wx-x,t.wy-y)<34. && horde<=0.) horde=1.5; if(klept<=0. && nestZ>0. && std::hypot(nestX-x,nestY-y)<130.) klept=2.8;
}
int Dieren::Wild::Aait(Dieren& d,int i,double hisX,double hisY)
{
    Wezen& w=alle[size_t(i)]; w.stroke=2.4; w.joy=3.; w.speed=0.; w.gaat=false; w.roll=0.; w.gx=hisX; w.gy=hisY; aait=i; if(w.volk<Oude) d.kent|=1u<<(16+w.volk); else kent2|=1u<<(w.volk-Oude); troepen[size_t(w.volk)].vertrouwen=1.; return w.volk;
}

// Once for every picture.
void Dieren::Wild::Show(Game& g,Dieren& d,double dt)
{
    // The animals of the others: their feet are worked out here.
    for(Ander& a:anderen) a.seen+=dt;
    for(const Vriend& v:d.vrienden) {
        const int soort=v.soort&31; const bool klein=v.soort>=32; if(v.soort<0 || v.soort>=64 || soort>=Count || !(Er(soort) || soort>=Vast) || !std::isfinite(v.x+v.y+v.z+v.yaw+v.speed+v.pitch+v.size)) continue;
        Ander* a=nullptr; for(Ander& q:anderen) if(q.who==v.who && q.klein==klein && !q.volgt) a=&q;
        const Aard& w=Dieren::Van(soort); bool fresh=false;
        if(!a) { if(anderen.size()>=12) continue; anderen.emplace_back(); a=&anderen.back(); a->who=v.who; a->klein=klein; fresh=true; }
        Dier& b=a->dier; if(fresh || int(b.soort)!=soort) { const Dier leeg; b=leeg; b.soort=Soort(soort); if(w.body!=Breed::Count) b.body.Make(w.body); fresh=true; }
        if(fresh || std::hypot(v.x-b.x,v.y-b.y)>12.) b.body.Forget();
        a->seen=0.; a->vrij=true; for(const Vriend& o:d.vrienden) if(o.soort==64+v.who) a->vrij=false; b.scale=std::clamp(v.size,.3,4.); b.x=v.x; b.y=v.y; b.z=v.z; b.yaw=v.yaw; b.pitch=v.pitch; b.speed=v.speed; b.air=(v.vlag&1u)!=0u; b.swims=(v.vlag&2u)!=0u; b.what=Dieren::Doet::Draagt;
        { const double was=b.fontein; b.fontein=soort==Walvis && !klein && (v.vlag&128u)?std::min(4.55,b.fontein+dt):0.; if(b.fontein>0. && b.fontein<3.9 && int(was*18.)!=int(b.fontein*18.)) d.Tell(Zeg::Fontein,v.x+std::cos(v.yaw)*3.9,v.y+std::sin(v.yaw)*3.9,v.z+1.6,std::max(1.2,Dieren::Hoogte(b.fontein)),Walvis); }       // the fountain of a friend's whale
        b.swim+=dt*(soort==Walvis?.35:.9)*(.45+std::abs(v.speed)/w.run);
        if(w.body==Breed::Count) continue;
        dino::Place p; p.x=v.x; p.y=v.y; p.z=v.z-w.low*b.scale; p.yaw=v.yaw; p.scale=b.scale; p.speed=v.speed; p.pitch=v.pitch; dino::Feel feel;
        p.flying=soort==Vlieg || b.air || (b.swims && w.waar==Waar::Land); feel.flap=b.air && w.waar==Waar::Lucht?.35:0.; feel.fold=w.waar==Waar::Lucht && !b.air?1.:0.;
        feel.lie=v.vlag&4u?1.:0.; feel.open=v.vlag&8u?.9:0.; feel.roar=v.vlag&8u?.6:0.; feel.hoist=v.vlag&8u?1.:0.; feel.rise=v.vlag&16u?1.:0.; feel.belly=v.vlag&32u?1.:0.; feel.happy=v.vlag&64u || std::abs(v.speed)<.3?.8:0.;
        if(soort==Lang && !(v.vlag&4u)) { p.reach=1.; p.nose=.06; p.to=b.body.Out({.4*std::sin(d.clock*.3),-7.9,11.8}); }
        const double level=v.z; const bool dak=klein && (v.vlag&128u)!=0u,swims=b.swims || dak; if(dak) { feel.sit=1.; feel.happy=1.; p.speed=0.; }      // the little one of a friend, on the roof of that car
        b.body.Step(p,feel,dt,[&](double x,double y) { if(swims) return level; const double f=g.Floor(x,y,level+.9*p.scale*b.body.high); return f>level+1.6*p.scale*b.body.high?level:f; });
        if(!klein) Volgers(g,v,dt);
    }
    // The wild ones: their bones. Far away the ground under them is a plane, close by it is the ground.
    for(int i=0;i<Meest;i++) {
        Wezen& w=alle[size_t(i)]; if(!w.is || i==leen) continue;
        const double dh=std::hypot(w.x-d.him.x,w.y-d.him.y); if(dh>(Kaarten[w.volk].groot?340.:190.)) continue;
        if(Zit q; w.mee && !w.air && Dieren::Zitplaats(g,w.rol==1?1:2,q)) { const V3 at=Dieren::Opzit(g.Player(),q.along,q.side,q.up); w.x=at.x; w.y=at.y; w.z=at.z; }      // the car has moved on in this picture
        dino::Place p=w.at; p.x=w.x; p.y=w.y; p.z=w.z; p.yaw=w.yaw; p.scale=w.scale; p.speed=w.air?.4*w.speed:w.swims?std::max(1.,.6*w.speed):w.speed; p.flying=w.air || w.swims || w.vliegt; p.pitch=w.pitch; p.bank=w.bank; if(w.vliegt) d.Ruimt(p.x,p.y,p.z); dino::Feel feel=w.feel; if(w.vliegt) { feel={}; feel.flap=w.flap; } else if(w.volk==int(Volk::Flamingo) || w.volk==int(Volk::Eend)) feel.fold=1.; if(w.buik || (w.swims && w.volk==int(Volk::Pinguin))) feel.belly=1.; if(w.joy>0.) feel.happy=std::max(feel.happy,.8);
        const double level=w.z; const bool flat=w.swims || w.air || w.vliegt || w.mee || w.deep>.02 || dh>45.; const bool plane=w.swims || w.vliegt || w.mee; const double sx=flat && !plane?(Terrain(w.x+1.,w.y)-Terrain(w.x-1.,w.y))*.5:0.,sy=flat && !plane?(Terrain(w.x,w.y+1.)-Terrain(w.x,w.y-1.))*.5:0.;
        w.body.Step(p,feel,dt,[&](double x,double y) { if(flat) return level+(x-w.x)*sx+(y-w.y)*sy; const double f=g.Floor(x,y,level+.9*p.scale*w.body.high); return f>level+1.6*p.scale*w.body.high?level:f; });
    }
    for(Vogel& u:vogels) {
        if(!u.is || std::hypot(u.x-d.him.x,u.y-d.him.y)>260.) continue;
        const bool flies=u.doet==Vlucht::Vliegt || u.doet==Vlucht::Kring || u.doet==Vlucht::Samen; dino::Place p=u.at; p.x=u.x; p.y=u.y; p.z=u.z; p.yaw=u.yaw; p.pitch=u.pitch; p.bank=u.bank; p.speed=u.speed; p.flying=flies; const bool walks=u.doet==Vlucht::Wei;
        // Round the line from the lens to him, and never across it. Only for what he holds out himself one comes close, the last metres to his hand.
        if(flies) { const double q=std::hypot(std::hypot(p.x-d.him.x,p.y-d.him.y),p.z-d.him.z-.8); d.Ruimt(p.x,p.y,p.z,(Vrijuit+(u.soort==2?.35:0.))*(u.doet==Vlucht::Vliegt && (u.straks==Vlucht::Hand || u.straks==Vlucht::Schouder)?std::clamp((q-.5)/2.5,0.,1.):1.)); p.z=std::max(p.z,Terrain(p.x,p.y)+.1); }
        const double level=p.z;
        u.body.Step(p,u.feel,dt,[&](double x,double y) { if(!walks) return level; const double f=g.Floor(x,y,level+.5); return f>level+.7?level:f; });
    }
    anderen.erase(std::remove_if(anderen.begin(),anderen.end(),[&](const Ander& a) { if(!a.volgt || a.seen<.6) return a.seen>.6; const double dx=a.dier.x-d.him.x,dy=a.dier.y-d.him.y; return a.seen>4. && (a.seen>90. || std::hypot(dx,dy)>70. || dx*std::cos(d.him.yaw)+dy*std::sin(d.him.yaw)<-8.); }),anderen.end());
}
}
