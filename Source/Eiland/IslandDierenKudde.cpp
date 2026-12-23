// The families of the new land (IslandDierenWild.h): zebras that gallop along with him, giraffes that bend down to his face, lions whose cubs
// play grandmother's footsteps, meerkats that pop up out of another hole, rabbits that dance by night, a crocodile with a smile, monkeys that do
// what he does and ride on the roof of his car, elephants with a shower, ducks in a row, a bear that waves back, flamingos that march and fly up
// as one. Nobody bites, nobody is ever ill, sad or lost. No engine types.
#include "IslandDierenKudde.h"
#if __has_include("IslandZuidHart.h")
#include "IslandZuidHart.h"
#endif
#if __has_include("IslandNoordHart.h")
#include "IslandNoordHart.h"
#endif
#include <string>
#include <vector>

namespace island
{
using namespace wildernis;
using Wild=Dieren::Wild;

namespace wildernis
{
Lid Wie(int volk,int rol,double luck)
{
    switch(Volk(volk)) {
    case Volk::Vos: return rol?Lid{Breed::Welp,.94+.12*luck,true,1+rol%3}:Lid{Breed::Vos,1.,false,1};
    case Volk::Hert: return rol>3?Lid{Breed::Kalf,.95+.1*luck,true,rol-3}:Lid{Breed::Hert,rol==0?1.06:.90+.06*luck,false,-1};
    case Volk::Otter: return {Breed::Otter,rol==2?.74:.95+.08*luck,false,-1};
    case Volk::Pinguin: return {Breed::Pinguin,rol==8?.66:.92+.14*luck,false,-1};
    case Volk::Zebra: return rol==5?Lid{Breed::Zebra,.60,true,1}:Lid{Breed::Zebra,rol==0?1.04:.92+.09*luck,false,-1};
    case Volk::Giraf: return rol==2?Lid{Breed::Giraf,.50,true,1}:Lid{Breed::Giraf,rol?.90:1.,false,-1};
    case Volk::Leeuw: return rol==0?Lid{Breed::Leeuw,1.,false,-1}:rol==1?Lid{Breed::Leeuwin,1.,false,-1}:Lid{Breed::Leeuwwelp,.94+.12*luck,true,2+(rol-1)%3};
    case Volk::Stokstaart: return rol>4?Lid{Breed::Stokstaart,.66,true,rol-1}:Lid{Breed::Stokstaart,.92+.14*luck,false,-1};
    case Volk::Konijn: return rol>3?Lid{Breed::Konijn,.60,true,rol==4?5:4}:Lid{Breed::Konijn,.90+.2*luck,false,-1};
    case Volk::Krokodil: return rol?Lid{Breed::Krokodil,.45,true,0}:Lid{Breed::Krokodil,1.,false,-1};
    case Volk::Aap: return rol==4?Lid{Breed::Aap,.58,true,3}:Lid{Breed::Aap,rol==0?1.1:.90+.12*luck,false,(rol+1)%4};
    case Volk::Olifant: return rol==2?Lid{Breed::Olifant,.40,true,0}:Lid{Breed::Olifant,rol?.90:1.,false,-1};
    case Volk::Eend: return rol?Lid{Breed::Eendje,.92+.16*luck,true,rol-1}:Lid{Breed::Eend,1.,false,-1};
    case Volk::Bruin: return rol?Lid{Breed::Beer,rol==1?.40:.36,true,3-rol}:Lid{Breed::Beer,.90,false,-1};
    case Volk::Rendier: return rol==4?Lid{Breed::Hert,.70,true,1}:Lid{Breed::Hert,rol==0?1.10:.96+.08*luck,false,-1};
    case Volk::Flamingo: return {Breed::Flamingo,.90+.16*luck,false,-1};
    case Volk::Wildpaard: return rol==5?Lid{Breed::Paard,.58,true,1}:Lid{Breed::Paard,rol==0?1.05:.94+.08*luck,false,-1};
    case Volk::Zeehond: return rol>3?Lid{Breed::Zeehondje,.95+.1*luck,true,rol-4}:Lid{Breed::Zeehond,rol==0?1.14:.92+.12*luck,false,-1};
    default: return {Breed::Vos,1.,false,-1};
    }
}
}

// Is this their country? What stays the same all day; and then whether they are about now.
bool Wild::Land(const Game& g,int volk,double x,double y) const
{
    if(Ijs(g,x,y)) return volk==int(Volk::Pinguin) || volk==int(Volk::Zeehond);
    const double z=Terrain(x,y); if(volk==int(Volk::Pinguin)) return z>.4 && Snowfield(x,y,z)>.45;
    if(volk!=int(Volk::Otter) && volk!=int(Volk::Flamingo) && z<.3) return false;
    const Streek s=Welk(g,x,y);
    const auto water=[&](double r0,double r1,double least) { for(double r:{r0,r1}) for(int k=0;k<8;k++) if(Diep(g,x+r*std::cos(k*.785),y+r*std::sin(k*.785))>least) return true; return false; };
    switch(Volk(volk)) {
    case Volk::Vos: return z>1.2 && s.bos+s.wei>.45 && s.dor<.3;
    case Volk::Hert: return z>1.5 && s.bos+.5*s.wei>.40 && s.dor<.3;
    case Volk::Otter: {
        if(s.wit>=.9 || z>=-1.5 || Diep(g,x,y)<1.5) return false;
        for(int k=0;k<8;k++) if(Terrain(x+14.*std::cos(k*.785),y+14.*std::sin(k*.785))>.2) return true;               // water with a bank close by
        return false; }
    case Volk::Zebra: case Volk::Giraf: case Volk::Leeuw: case Volk::Stokstaart: case Volk::Olifant: return z>1.2 && s.savanne>.6;
    case Volk::Wildpaard: return z>1.2 && s.steppe>.55 && s.wit<.4 && s.dor<.6;
    case Volk::Konijn: return z>1.2 && s.wei>.55 && s.dor<.3 && s.wit<.4;
    case Volk::Krokodil: return z<2.2 && std::max(s.moeras,s.oerwoud)>.4 && water(6.,12.,.9);
    case Volk::Aap: return z>.8 && s.oerwoud+.7*s.palm>.5;
    case Volk::Eend: return z>.5 && z<60. && s.wei+.5*s.bos+s.bloesem>.4 && s.dor<.4 && s.wit<.5 && water(12.,24.,.5);
    case Volk::Bruin: return z>2. && s.naald>.55 && s.wit<.7;
    case Volk::Rendier: return z>1.5 && (s.toendra>.4 || (s.wit>.3 && s.naald>.2));
    case Volk::Flamingo: { const double q=Diep(g,x,y); return q>.12 && q<.55 && std::max({s.moeras,s.palm,s.bloesem,s.savanne})>.4; }
    case Volk::Zeehond: return z<2.6 && s.dor<.45 && s.oerwoud<.3 && s.palm<.3 && water(7.,15.,1.3);
    default: return false;
    }
}
bool Wild::Uur(const Game& g,int volk,double x,double y) const
{
    const double h=g.weather.hour; const bool storm=g.weather.now==Climate::Storm;
    switch(Volk(volk)) {
    case Volk::Vos: case Volk::Konijn: return !storm;
    case Volk::Hert: return !storm && (h<10.5 || h>16. || Welk(g,x,y).bos>.6);
    case Volk::Stokstaart: return !storm && h>6.5 && h<20.;
    case Volk::Flamingo: return !storm;
    default: return true;
    }
}

// The places that were made for them, by the names natuur-noord and natuur-zuid gave them: the elephants at the waterhole, the king on his rock.
namespace
{
struct Honk { Volk volk; double x,y,from,to; };                             // how far from the middle they are at home
const std::vector<Honk>& Honken()
{
    static const std::vector<Honk> all=[]() {
        std::vector<Honk> t;
        [[maybe_unused]] const auto add=[&](const char* name,double x,double y,double size) {
            const std::string n=name;
            if(n=="drink") { t.push_back({Volk::Olifant,x,y,size+3.,size+12.}); t.push_back({Volk::Zebra,x,y,size+9.,size+24.}); t.push_back({Volk::Giraf,x,y,size+16.,size+34.}); }
            else if(n=="ondiep") t.push_back({Volk::Flamingo,x,y,0.,.8*size});
            else if(n=="stone_rots_troon") t.push_back({Volk::Leeuw,x,y,9.,17.});
            else if(n.starts_with("warm_")) t.push_back({Volk::Aap,x,y,size+1.5,size+8.});
        };
#if __has_include("IslandZuidHart.h")
        for(const auto& w:zuid::Wonders()) add(w.name,w.x,w.y,w.size);
#endif
#if __has_include("IslandNoordHart.h")
        for(const auto& w:noord::Wonders()) add(w.name,w.x,w.y,w.size);
        // The pack ice: in every square of theirs the penguins have the greatest floe, and the seals the greatest but one of a square of their own.
        for(const Volk v:{Volk::Pinguin,Volk::Zeehond}) {
            struct Keus { int i,j; double r[2]={0.,0.},x[2]={},y[2]={}; }; std::vector<Keus> keus; const double cel=Kaarten[int(v)].cel;
            for(const noord::Floe& f:noord::Floes()) {
                const double r=noord::FloeWide[f.kind]*f.size; if(r<5.5) continue; const int i=int(std::floor(f.x/cel)),j=int(std::floor(f.y/cel)); Keus* q=nullptr; for(Keus& o:keus) if(o.i==i && o.j==j) q=&o;
                if(!q) { keus.push_back({i,j}); q=&keus.back(); }
                const int n=r>q->r[0]?0:r>q->r[1]?1:2; if(n>1) continue; if(n==0) { q->r[1]=q->r[0]; q->x[1]=q->x[0]; q->y[1]=q->y[0]; } q->r[n]=r; q->x[n]=f.x; q->y[n]=f.y;
            }
            for(const Keus& q:keus) { const int n=v==Volk::Zeehond && q.r[1]>0.?1:0; t.push_back({v,q.x[n],q.y[n],0.,std::max(1.,q.r[n]-3.5)}); }
        }
#endif
        return t; }();
    return all;
}
}
// For the films: the nth home of a family, the nearest to his house first, and the best place to look at them from.
bool Wild::ThuisVan(const Game& g,int volk,int nth,double away,double& x,double& y,double& hisX,double& hisY) const
{
    if(volk<0 || volk>=Volken) return false;
    const auto& k=Kaarten[volk]; std::vector<V3> oord; double wx=WeiX,wy=WeiY; WeiPlek(wx,wy); const int I=int(world::HalfX/k.cel)+1,J=int(world::HalfY/k.cel)+1;
    for(int i=-I;i<=I;i++) for(int j=-J;j<=J;j++) if(double hx=0.,hy=0.;Woont(g,volk,i,j,hx,hy)) oord.push_back({hx,hy,std::hypot(hx-wx,hy-wy)});
    if(oord.empty()) return false;
    std::sort(oord.begin(),oord.end(),[](const V3& a,const V3& b) { return a.z<b.z; }); const V3 at=oord[size_t(std::max(0,nth))%oord.size()]; x=at.x; y=at.y;
    // The best place to stand: dry, free, a little higher than they are, and nothing between.
    const double low=g.Floor(x,y,Terrain(x,y)+1.5); double best=-1.e9;
    for(int n=0;n<48;n++) {
        const double a=n*.2618,r=away*(n<24?1.:1.35),px=x+r*std::cos(a),py=y+r*std::sin(a),z=g.Floor(px,py,Terrain(px,py)+1.5); if(z<.35 || g.Water(px,py,z+.2)>z+.3 || g.Obstructed(px,py,z+.9,.4,.8)) continue;
        double goed=std::clamp(z-low,-3.,3.)-.3*(n>=24);
        for(int q=1;q<12;q++) { const double u=q/12.,mx=px+(x-px)*u,my=py+(y-py)*u,eye=z+1.7+(low+.7-z-1.7)*u; if(Terrain(mx,my)>eye-.1) goed-=3.; if(g.Obstructed(mx,my,eye,.2,.2)) goed-=1.5; }
        if(goed>best) { best=goed; hisX=px; hisY=py; }
    }
    return best>-1.e8;
}
bool Wild::Woont(const Game& g,int volk,int i,int j,double& x,double& y) const
{
    unsigned s=unsigned(volk+1)*73856093u^unsigned(i+4096)*19349663u^unsigned(j+4096)*83492791u; const auto worpen=[&]() { s=s*1664525u+1013904223u; return double(s>>8)*(1./16777216.); }; for(int n=0;n<3;n++) worpen();
    const Kaart& k=Kaarten[volk];
    for(const Honk& t:Honken()) if(int(t.volk)==volk && int(std::floor(t.x/k.cel))==i && int(std::floor(t.y/k.cel))==j) for(int n=0;n<30;n++) {
        const double q=worpen()*2.*Pi,r=t.from+(t.to-t.from)*worpen(); x=t.x+r*std::cos(q); y=t.y+r*std::sin(q); if(volk==int(Volk::Flamingo)) { if(const double deep=Diep(g,x,y);deep>.10 && deep<.55) return true; continue; }
        int good=Droog(g,x,y); for(int m=0;m<6 && good;m++) good+=Droog(g,x+2.5*std::cos(m*1.047),y+2.5*std::sin(m*1.047)); if(good>=5) return true;
    }
    if(worpen()>k.kans) return false;
    for(int n=0;n<12;n++) {
        x=(i+.06+.88*worpen())*k.cel; y=(j+.06+.88*worpen())*k.cel; if(!Land(g,volk,x,y)) continue;
        if(volk==int(Volk::Otter) || volk==int(Volk::Flamingo)) return true;
        int good=Droog(g,x,y); if(!good) continue;
        for(int m=0;m<6;m++) good+=Droog(g,x+3.5*std::cos(m*1.047),y+3.5*std::sin(m*1.047));
        if(good>=5) return true;
    }
    return false;
}

void Wild::Zoek(Game& g,Troep& t,double from,double to,double least,double most)
{
    t.nat=false; double best=1.e9;
    for(int n=0;n<40;n++) { const double a=Rand()*2.*Pi,r=from+(to-from)*(n+1)/40.,x=t.hx+r*std::cos(a),y=t.hy+r*std::sin(a),q=Diep(g,x,y); if(q<least || q>most || g.Obstructed(x,y,Terrain(x,y)+.1,.5,1.)) continue; if(r<best) { best=r; t.nx=x; t.ny=y; t.nat=true; } if(n>8) break; }
}

// ---- What more of them do.
void Wild::Graast(Wezen& w,double dh,const Zicht& h)
{
    if(dh<60. && std::fmod(w.clock+w.luck*17.,17.)<3.2) { w.feel.ears=-1.; w.feel.chew=1.; w.at.watching=true; w.at.look={h.x,h.y,h.z+1.}; return; }
    const dino::Rig& rig=dino::Skeleton(w.breed); w.at.reach=1.; w.at.nose=.95; w.feel.chew=std::sin(w.clock*1.1+w.luck*6.)>-.3?1.:0.; w.at.to=w.body.Out({.12*std::sin(w.clock*.5+w.luck*9.),rig.mouth[1],.05});
}
bool Wild::Rent(Dieren& d,Wezen& w,Troep& t)
{
    if(t.ren<=0.) return false;
    const Zicht& h=d.him; const Tred& a=Treden(w); const double c=std::cos(h.yaw),s=std::sin(h.yaw),ahead=4.2*(w.rol%3)-1.5+1.8*std::sin(w.clock*.6+w.luck*6.),off=t.kant*(6.5+2.8*(w.rol/3)+1.4*w.luck),lead=ahead+h.speed*1.1;
    const double behind=(h.x+c*ahead-w.x)*c+(h.y+s*ahead-w.y)*s; Naar(w,h.x+c*lead-s*off,h.y+s*lead+c*off,std::clamp(h.speed+behind*.5,3.,a.rent),.8); w.feel.ears=.6; w.feel.happy=1.; w.duik=0.; return true;
}
// His dog is one of them: a cub runs up to it, bows, come on! and off it goes, round and round. Then another one has its turn.
bool Wild::Hond(const Game& g,Dieren& d,Wezen& w,const Troep& t)
{
    if(!g.pet.met || !d.him.foot || t.schrik>0. || t.roept>0. || (w.volk!=int(Volk::Vos) && w.volk!=int(Volk::Leeuw) && w.volk!=int(Volk::Konijn) && w.volk!=int(Volk::Bruin))) return false;
    const Pose p=g.pet.World(g); const double far=std::hypot(p.x-w.x,p.y-w.y); if(far>17. || std::abs(p.z-w.z)>1.6 || std::fmod(t.clock+w.rol*9.,31.)>12.) return false;
    const Tred& a=Treden(w); const double part=std::fmod(w.clock+w.luck*5.,6.5),side=w.luck>.5?1.:-1.; w.feel.happy=1.; w.feel.ears=-.6; w.at.watching=true; w.at.look={p.x,p.y,p.z+.5};
    if(part<1.5 && far<3.) { w.feel.lie=.5; if(part<.1 && w.call<=0.) { Roep(d,w); w.call=1.; } return true; }
    const double q=std::atan2(w.y-p.y,w.x-p.x)+side*.9,r=1.35+.5*std::sin(w.clock*1.3); Naar(w,p.x+r*std::cos(q),p.y+r*std::sin(q),far>4.?a.rent*.7:a.speelt*1.15,.1); return true;
}
bool Wild::Tik(Wezen& w,Troep& t,int from,double pace)
{
    const int n0=Eerste[w.volk],n=Eerste[w.volk+1]-n0-from; if(n<2 || w.maat<0) return false;
    Wezen& o=alle[size_t(w.maat)]; if(!o.is || w.maat==n0+w.rol) return false;
    const double way=std::atan2(o.y-w.y,o.x-w.x),far=std::hypot(o.x-w.x,o.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y),size=w.scale*w.body.high;
    if(home>9.) { Naar(w,t.x,t.y,pace,2.); return true; }
    if(w.tikker) {
        Naar(w,o.x,o.y,pace*1.12,.1); w.feel.happy=1.; w.feel.open=.4;
        if(far<.25+.6*size && o.val<=0.) { w.tikker=false; o.tikker=true; o.val=.55; o.joy=2.; w.hop=0.; w.maat=n0+from+(w.rol-from+1+int(Rand()*(n-1)))%n; o.maat=n0+w.rol; }      // got you: over it goes, and now it is the other way round
        return true;
    }
    bool hunted=false; for(int i=n0+from;i<Eerste[w.volk+1];i++) hunted|=alle[size_t(i)].tikker && alle[size_t(i)].maat==n0+w.rol && std::hypot(alle[size_t(i)].x-w.x,alle[size_t(i)].y-w.y)<4.5;
    if(!hunted) return false;
    const double run=way+Pi+.9*std::sin(w.clock*1.3+w.luck*6.)+(home>5.?Rond(std::atan2(t.y-w.y,t.x-w.x)-way-Pi)*.7:0.); Naar(w,w.x+2.5*std::cos(run),w.y+2.5*std::sin(run),pace,.1); w.feel.ears=.6; w.feel.happy=1.; return true;
}

void Wild::Kudden(Game& g,Dieren& d,Wezen& w,Troep& t,double dt)
{
    switch(Volk(w.volk)) {
    case Volk::Zebra: case Volk::Rendier: case Volk::Wildpaard: {
        if(Rent(d,w,t)) return;
        if(w.duik>0.) { w.duik-=dt; w.feel.rise=w.rol==0?1.:0.; w.feel.happy=1.; w.feel.ears=-1.; w.at.watching=true; w.at.look={d.him.x,d.him.y,d.him.z+1.}; return; }
        // Reindeer go on in a row over the white when nobody is near.
        if(w.volk==int(Volk::Rendier) && !w.jong && std::fmod(t.clock,46.)<20. && std::hypot(w.x-d.him.x,w.y-d.him.y)>16.) {
            if(w.rol==0) { const double q=std::floor(t.clock/46.)*2.4+w.luck*6.; Naar(w,t.hx+16.*std::cos(q),t.hy+16.*std::sin(q),Treden(w).loopt,1.); } else { const Wezen& o=alle[size_t(Eerste[w.volk]+w.rol-1)]; const double gap=std::hypot(o.x-w.x,o.y-w.y); if(gap>2.6) Naar(w,o.x-2.2*std::cos(o.yaw),o.y-2.2*std::sin(o.yaw),gap>6.?2.4:1.35,.3); }
            t.x=t.hx; t.y=t.hy; return;
        }
        Herten(g,d,w,t,dt); return; }
    case Volk::Giraf: Giraffen(d,w,t); return;
    case Volk::Leeuw: Leeuwen(d,w,t,dt); return;
    case Volk::Stokstaart: Stokstaarten(d,w,t,dt); return;
    case Volk::Konijn: Konijnen(d,w,t); return;
    case Volk::Krokodil: Krokodillen(g,d,w,t); return;
    case Volk::Aap: Apen(g,d,w,t); return;
    case Volk::Olifant: Olifanten(d,w,t,dt); return;
    case Volk::Eend: Eenden(g,d,w,t); return;
    case Volk::Bruin: Bruinen(d,w,t); return;
    case Volk::Zeehond: Zeehonden(g,d,w,t); return;
    default: Flamingos(g,d,w,t); return;
    }
}

// Giraffes eat out of the tops. Who stands still sees a head come down, and down, until it hangs before his nose.
void Wild::Giraffen(Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x); const dino::Rig& rig=dino::Skeleton(w.breed);
    const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; };
    if(h.foot && h.speed<2.2 && dh<38. && t.vertrouwen>(w.jong?.12:.25+.18*w.rol)) {
        const double kring=w.jong?1.8:2.45; look(); w.feel.ears=-1.;
        if(dh>kring+.7) { Naar(w,h.x+kring*std::cos(way),h.y+kring*std::sin(way),w.jong && dh>9.?a.speelt:a.loopt*1.25,.3); return; }
        if(w.jong) { w.feel.happy=1.; if(w.wait<0.) { w.wait=4.+3.*Rand(); w.hop=0.; } if(h.speed<.4) { w.at.reach=.8; w.at.to={h.x+.5*std::cos(way),h.y+.5*std::sin(way),h.z+1.05}; w.at.nose=.15; } return; }
        if(std::fmod(w.clock+w.rol*5.,13.)<9.5) { w.at.reach=1.; w.at.nose=.35; w.at.to={h.x+(.50+.05*std::sin(w.clock*1.3))*std::cos(way),h.y+(.50+.05*std::sin(w.clock*1.3))*std::sin(way),h.z+1.25+.06*std::sin(w.clock*.9)}; w.feel.chew=std::sin(w.clock*.8)>0.?1.:0.; }
        w.feel.happy=.4; return;
    }
    if(t.roept>0. || (dh<32. && h.speed>4.)) { look(); w.feel.ears=-1.; w.feel.alert=.6; return; }
    if(w.jong) { const Wezen& m=alle[size_t(w.maat)]; const double md=std::hypot(m.x-w.x,m.y-w.y); if(md>6.) { Naar(w,m.x+2.4*std::cos(w.luck*6.),m.y+2.4*std::sin(w.luck*6.),md>12.?a.speelt:a.loopt*1.4,1.); return; } if(std::fmod(w.clock,14.)<4.) { const double r=w.clock*.9; Naar(w,m.x+5.*std::cos(r),m.y+5.*std::sin(r),a.speelt,.2); w.feel.happy=1.; return; } }
    else if(w.wait<0.) { const bool eats=w.doet!=Doet::Eet || Rand()<.4; w.doet=eats?Doet::Eet:Doet::Loopt; w.wait=eats?9.+9.*Rand():6.+4.*Rand(); const double q=Rand()*2.*Pi,r=4.+6.*Rand(); w.helX=home>16.?t.x:w.x+r*std::cos(q); w.helY=home>16.?t.y:w.y+r*std::sin(q); }
    if(!w.jong && w.doet==Doet::Loopt) { Naar(w,w.helX,w.helY,a.loopt,1.); return; }
    // Up where nobody else can reach; and now and then it chews and looks over the land.
    if(std::fmod(w.clock+w.luck*9.,11.)<7.) { w.at.reach=.9; w.at.nose=-.35; w.at.to=w.body.Out({.5*std::sin(w.clock*.37+w.luck*6.),rig.mouth[1]*(1.02+.06*std::sin(w.clock*.9)),rig.mouth[2]*1.04}); w.feel.chew=1.; } else { w.feel.chew=1.; if(dh<70.) look(); }
}

// The lion sleeps, and yawns so that you can see all of his breakfast. His cubs creep up on whoever comes: looks he at them, they lie still; looks he the other way, they come.
void Wild::Leeuwen(Dieren& d,Wezen& w,Troep& t,double)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x);
    const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.1}; };
    if(t.roept>0.) { look(); w.feel.roar=1.; w.feel.open=1.; if(t.roept<1.5-.2*w.rol && w.call<=0.) { Roep(d,w); w.call=1.6; } return; }                                     // he honks, they answer
    if(!w.jong) {
        if(h.foot && dh<3.4) { w.feel.lie=1.; w.feel.happy=.8; look(); w.wait=std::max(w.wait,3.); return; }
        if(h.foot && h.quiet>2. && t.vertrouwen>.50+.15*w.rol && dh<34.) { look(); Naar(w,h.x+1.9*std::cos(way+w.rol*.8),h.y+1.9*std::sin(way+w.rol*.8),a.loopt*1.15,.4); w.feel.happy=.4; return; }        // he comes and lies down with him
        if(w.wait<0.) { w.beurt=(w.beurt+1)%6; w.wait=8.+9.*Rand(); if(w.beurt==2) { Roep(d,w); w.call=1.7; } if(w.beurt==4) { const double q=Rand()*6.28,r=2.+4.*Rand(); w.helX=t.x+r*std::cos(q); w.helY=t.y+r*std::sin(q); } }
        if(w.beurt==4 && std::hypot(w.helX-w.x,w.helY-w.y)>.9) { Naar(w,w.helX,w.helY,a.loopt,.7); return; }
        if(w.beurt==5 && w.rol==1) { w.feel.sit=1.; w.feel.ears=-1.; if(dh<40.) look(); return; }
        w.feel.lie=1.; if(w.call>0.) { w.feel.open=1.; w.feel.roar=.35; } else if((w.beurt==1 || w.beurt==3) && dh>9.) w.feel.sleep=1.; else if(dh<34.) look();
        return;
    }
    const double see=std::abs(Rond(way-h.yaw)); const int nth=w.rol-2;
    if(h.foot && dh<28. && t.vertrouwen>.08+.06*nth) {
        look(); if(w.beurt==9) { if(w.wait<0. || dh>9.) w.beurt=0; Naar(w,h.x+10.*std::cos(way),h.y+10.*std::sin(way),a.speelt*1.1,.5); w.feel.happy=1.; return; }        // caught! and away
        if(dh<1.5) {
            w.feel.happy=1.; if(w.wait<0.) { w.wait=2.4+2.*Rand(); w.gat=(w.gat+1)%4; if(w.gat==0) { w.beurt=9; w.wait=2.6; Roep(d,w); } else if(w.gat==1) w.hop=0.; else if(w.gat==2) w.val=1.3; }
            if(w.gat==3) w.feel.rise=1.;
            return;
        }
        if(see<1.0 && dh<15. && h.speed<1.2 && std::fmod(w.clock+nth*.8,4.2)<2.6) { w.feel.lie=.85; w.feel.ears=1.; return; }                                              // he looks! lie still
        const double kring=.95+.15*nth; w.feel.ears=-1.; Naar(w,h.x+kring*std::cos(way+.25*std::sin(w.clock)),h.y+kring*std::sin(way+.25*std::sin(w.clock)),dh>12. || h.speed>2.?a.rent*.75:see<1.0?a.speelt:a.loopt*1.5,.2); return;
    }
    if(d.nightly>.6 && std::fmod(d.clock,60.)>26.) { const Wezen& m=alle[size_t(Eerste[w.volk]+1)]; if(std::hypot(m.x-w.x,m.y-w.y)>1.5) Naar(w,m.x+1.2*std::cos(w.rol*2.1),m.y+1.2*std::sin(w.rol*2.1),a.loopt,.25); else { w.feel.lie=w.feel.curl=w.feel.sleep=1.; } return; }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%5; w.wait=1.5+3.*Rand(); }
    if(Tik(w,t,2,a.speelt)) return;
    if(w.beurt==0) { const Wezen& m=alle[size_t(Eerste[w.volk])]; if(std::hypot(m.x-w.x,m.y-w.y)>1.4) Naar(w,m.x-1.1*std::cos(m.yaw),m.y-1.1*std::sin(m.yaw),a.loopt*1.6,.3); else { w.feel.rise=std::sin(w.clock*2.6)>.2?1.:0.; w.feel.happy=1.; } }          // at the tail of his father
    else if(w.beurt==1) w.feel.sit=1.; else if(w.beurt==2) { w.feel.lie=1.; w.feel.happy=.6; } else Naar(w,t.x+3.5*std::cos(w.luck*6.+w.clock*.4),t.y+3.5*std::sin(w.luck*6.+w.clock*.4),a.loopt,.5);
}

// Meerkats dig, and one keeps watch. He comes: they all stand up at once. He storms or honks: gone, down the holes; and up again out of another one.
void Wild::Stokstaarten(Dieren& d,Wezen& w,Troep& t,double dt)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x); const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; };
    const auto hole=[&](int k,double& x,double& y) { const double q=(k%4)*1.571+.6,r=2.1+.9*((k*7)%3)*.5; x=t.x+r*std::cos(q)+.10*(w.rol%2); y=t.y+r*std::sin(q); };
    if((t.schrik>0. || t.roept>0.) && w.duik<=0. && w.deep<.1) { w.duik=2.2+1.6*Rand(); w.weg=false; int best=0; double near=1.e9; for(int k=0;k<4;k++) { double x,y; hole(k,x,y); const double q=std::hypot(x-w.x,y-w.y); if(q<near) { near=q; best=k; } } w.gat=best; }
    if(w.duik>0.) {
        double x,y; hole(w.gat,x,y); const double far=std::hypot(x-w.x,y-w.y);
        if(!w.weg && far>.28) { Naar(w,x,y,a.rent,.1); w.feel.ears=1.; if(w.clock>9.) w.duik-=dt; return; }
        if(!w.weg) { w.x=x; w.y=y; w.speed=0.; w.deep=Glad(w.deep,.95,7.,dt); if(w.deep>.72) { w.weg=true; w.gat=(w.gat+1+int(Rand()*3.))%4; hole(w.gat,x,y); w.x=x; w.y=y; d.Tell(Zeg::Stap,x,y,Terrain(x,y)+.05,.22,-1); } return; }
        // Under the ground, and then first only a head.
        t.schrik=std::min(t.schrik,1.2); w.duik-=dt; w.deep=Glad(w.deep,w.duik>1.1?.95:.24,5.,dt); w.feel.rise=1.; look(); if(w.duik<=0.) { w.hop=0.; w.joy=1.2; if(w.rol%3==0) Roep(d,w); }
        return;
    }
    w.deep=w.deep<.02?0.:Glad(w.deep,0.,8.,dt);
    if(h.foot && dh<22. && t.vertrouwen>.12+.04*w.rol) {
        const bool still=h.speed<.5; look();
        if(!still) { const double r=1.2+.55*w.rol,x=h.x-r*std::cos(h.yaw)+.3*(w.rol%2?1.:-1.)*std::sin(h.yaw),y=h.y-r*std::sin(h.yaw)-.3*(w.rol%2?1.:-1.)*std::cos(h.yaw),off=std::hypot(x-w.x,y-w.y); if(off>.5) Naar(w,x,y,std::clamp(h.speed*1.1+off*.8,.8,a.rent),.2); return; }
        const double q=h.yaw+(w.rol-3)*.52,r=1.25+.35*(w.rol%2),x=h.x+r*std::cos(q),y=h.y+r*std::sin(q),off=std::hypot(x-w.x,y-w.y); if(off>.35) { Naar(w,x,y,off>2.?a.rent*.8:a.speelt,.12); return; }
        w.feel.rise=1.; w.feel.happy=w.luck>.5 && std::fmod(w.clock,5.)<1.5?1.:0.; return;                                     // in a ring before him, all on their hind legs
    }
    if(dh<24. && h.speed>.5) { if(w.clock>.12*w.rol) { w.feel.rise=1.; w.feel.ears=-1.; look(); } w.wait=std::max(w.wait,1.+w.luck); return; }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%4; w.wait=2.5+4.*Rand(); const double q=Rand()*6.28,r=1.+3.5*Rand(); w.helX=t.x+r*std::cos(q); w.helY=t.y+r*std::sin(q); }
    if(w.rol==int(t.clock/11.)%7) { w.feel.rise=1.; w.at.watching=true; const double q=w.clock*.5; w.at.look={w.x+9.*std::cos(q),w.y+9.*std::sin(q),w.z+.6}; return; }                  // the one on watch
    if(way>9. || w.beurt==0) { Naar(w,w.helX,w.helY,a.loopt,.3); return; }
    if(w.beurt==1) { w.feel.sit=1.; w.feel.happy=.4; return; }
    w.at.reach=1.; w.at.nose=.95; w.at.to=w.body.Out({.05*std::sin(w.clock*3.),-1.15*w.body.high,.03}); w.feel.chew=1.;                                                  // it digs
}

// Rabbits hop, sit up and are gone. When he stands still they come back; and by night, when the moon is up, they dance round him.
void Wild::Konijnen(Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x); const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.}; };
    if(h.foot && d.nightly>.6 && h.quiet>4. && dh<55. && t.vertrouwen>.15) {
        const double part=std::fmod(klok,26.),zin=part<13.?1.:-1.,q=.62*(13.-std::abs(part-13.))+w.rol*2.*Pi/6.,x=h.x+2.3*std::cos(q),y=h.y+2.3*std::sin(q),off=std::hypot(x-w.x,y-w.y); Naar(w,x+.7*std::cos(q+zin*1.57),y+.7*std::sin(q+zin*1.57),off>3.?a.speelt*1.6:1.4+off,.05); if(part>25.2 && w.hop<0. && !w.air) w.hop=0.; w.feel.happy=1.; w.feel.ears=-1.; return;
    }
    if(h.foot && dh<24. && t.vertrouwen>.30+.07*w.rol) {
        const double kring=.95+.22*w.rol; look(); w.feel.ears=-1.; if(dh>kring+.5) { if(w.wait<0.) { w.wait=.9+1.2*Rand(); w.beurt^=1; } if(w.beurt&1) Naar(w,h.x+kring*std::cos(way),h.y+kring*std::sin(way),a.speelt*.7,.2); else w.feel.sit=1.; return; }          // hop, hop, wait
        w.feel.sit=1.; w.feel.rise=std::fmod(w.clock+w.luck*7.,7.)<2.?1.:0.; w.feel.happy=.6; return;
    }
    if(dh<20. && h.speed>.8) { look(); w.feel.rise=.9; w.feel.ears=-1.; w.wait=std::max(w.wait,.8+w.luck); return; }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%5; w.wait=2.+4.*Rand(); const double q=Rand()*6.28,r=1.5+4.*Rand(); w.helX=t.x+r*std::cos(q); w.helY=t.y+r*std::sin(q); }
    if(w.jong && Tik(w,t,4,a.speelt)) return;
    if(w.beurt==0 || w.beurt==3) { Naar(w,w.helX,w.helY,w.beurt?a.loopt:a.speelt*.8,.3); return; }
    if(w.beurt==1) { w.feel.sit=1.; w.feel.rise=.7; w.feel.ears=-1.; return; }
    w.at.reach=1.; w.at.nose=.9; w.at.to=w.body.Out({0.,-1.05*w.body.high,.03}); w.feel.chew=1.;
}

// The crocodile lies in the sun with its mouth wide open, and shuts it with a clap. It is the kindest of them all: it swims along with him and shows its teeth only to smile.
void Wild::Krokodillen(Game& g,Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x); const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.}; };
    const double part=std::fmod(w.clock+w.luck*8.,14.);
    if(h.swims && dh<46. && t.nat) { const double q=way+(w.rol?-.6:.6); Naar(w,h.x+(2.6-w.rol)*std::cos(q),h.y+(2.6-w.rol)*std::sin(q),std::clamp(1.4+dh*.2,1.2,a.rent),.3); w.feel.happy=1.; if(dh<6.) look(); w.feel.open=part<1.6?.9:0.; return; }
    if(h.foot && dh<20. && t.vertrouwen>.15) {
        // To him, over land or up to the bank.
        const double kring=w.jong?1.2:2.3; look(); w.feel.happy=1.; if(dh>kring+.5 && !(w.swims && Terrain(h.x,h.y)>3.)) { Naar(w,h.x+kring*std::cos(way),h.y+kring*std::sin(way),a.loopt*(dh>6.?1.8:1.),.3); return; }
        w.feel.open=part<3.?.9:.15; if(!w.swims) w.feel.lie=.8; return;
    }
    if(w.swims) { const double q=std::atan2(w.y-t.ny,w.x-t.nx)+.7; if(t.clock>30. && std::fmod(t.clock,80.)<34.) Naar(w,t.hx,t.hy,.8,1.); else { Naar(w,t.nx+(3.+2.*w.rol)*std::cos(q),t.ny+(3.+2.*w.rol)*std::sin(q),.6,.3); if(Diep(g,w.x+2.*std::cos(w.yaw),w.y+2.*std::sin(w.yaw))<.6) Naar(w,t.nx,t.ny,.6,.5); } if(dh<30.) look(); return; }
    if(t.nat && (std::fmod(t.clock,80.)>=34. || t.schrik>0.)) { Naar(w,t.nx,t.ny,t.schrik>0.?a.rent:a.loopt,.5); return; }
    if(w.jong && std::fmod(w.clock,20.)<6.) { const Wezen& m=alle[size_t(Eerste[w.volk])]; Naar(w,m.x+1.4*std::cos(w.clock*.5),m.y+1.4*std::sin(w.clock*.5),a.speelt,.2); return; }
    w.feel.lie=1.; if(dh<26.) look(); w.feel.open=part<9.?1.:0.; if(part>=9. && w.beurt!=int((w.clock+w.luck*8.)/14.)) { w.beurt=int((w.clock+w.luck*8.)/14.); d.Tell(Zeg::Hap,w.x,w.y,w.z+.3,.5*w.scale,Dieren::Wilde+int(&w-alle.data())); }
}

// Monkeys do what he does. He walks, they walk behind him; he jumps, they jump; he stops his car, and two of them climb on the roof for a ride.
void Wild::Apen(Game& g,Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y); const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; };
    if(t.roept>0. && dh<45.) { look(); w.feel.rise=1.; w.feel.dance=1.; w.feel.happy=1.; w.feel.open=std::fmod(w.clock*2.4+w.luck,1.)<.5?.9:.2; if(t.roept<1.6-.25*w.rol && w.call<=0.) { Roep(d,w); w.call=1.8; } return; }
    if(Zit q;g.active!=Foot && !g.Hauled() && !h.flies && !d.Busy() && g.Driving() && dh<26. && (w.rol==1 || w.rol==2) && Zitplaats(g,w.rol,q) && h.speed<1.4 && t.vertrouwen+t.clock*.05>.2) {
        const Wagen car=Zijn(g); look(); w.feel.happy=1.; w.feel.ears=-1.;
        if(dh<car.halfL+1.5) { w.mee=true; w.clock=0.; w.vz=3.4; w.air=true; w.gaat=false; w.speed=0.; d.Tell(Zeg::Sprong,w.x,w.y,w.z+.4,.3,-1); Roep(d,w); return; }
        Naar(w,h.x,h.y,a.rent*.8,.3); return;
    }
    if(h.foot && dh<34. && t.vertrouwen>.06+.02*w.rol) {
        look(); if(h.speed>.5) { const double r=1.4+.85*w.rol,x=h.x-r*std::cos(h.yaw),y=h.y-r*std::sin(h.yaw),off=std::hypot(x-w.x,y-w.y); if(off>.4) Naar(w,x,y,std::clamp(h.speed*1.05+off*.7,.8,a.rent),.15); w.at.watching=off>2.; w.wait=.3+.2*w.rol; return; }
        const double q=h.yaw+(w.rol-2)*.58,r=1.7+.3*(w.rol%2),x=h.x+r*std::cos(q),y=h.y+r*std::sin(q),off=std::hypot(x-w.x,y-w.y); if(off>.45) { Naar(w,x,y,off>3.?a.rent*.7:a.speelt,.15); return; }
        // In a half ring before him: one sits, one stands up and calls, one bounces.
        const int turn=(int(w.clock/2.6)+w.rol)%5; if(turn==0) { w.feel.rise=1.; w.feel.happy=1.; if(w.wait<0.) { w.wait=9.+5.*Rand(); Roep(d,w); } } else if(turn==1) { w.feel.happy=1.; if(w.hop<0. && !w.air && Rand()<.05) w.hop=0.; } else w.feel.sit=1.;
        return;
    }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%5; w.wait=2.+4.*Rand(); const double q=Rand()*6.28,r=1.5+4.5*Rand(); w.helX=t.x+r*std::cos(q); w.helY=t.y+r*std::sin(q); }
    if(home>14.) { Naar(w,t.x,t.y,a.speelt,2.); return; }
    if(Tik(w,t,0,a.speelt)) return;
    if(w.beurt==0 || w.beurt==3) { Naar(w,w.helX,w.helY,w.beurt?a.loopt:a.speelt,.4); return; }
    w.feel.sit=1.; if(w.beurt==1 && w.maat>=0) { const Wezen& o=alle[size_t(w.maat)]; w.at.watching=true; w.at.look={o.x,o.y,o.z+.4}; } else if(w.beurt==2) { w.feel.chew=1.; w.feel.happy=.5; } else if(dh<30.) look();
}
// On the roof of his car: up in a bow, and then it sits there and looks about.
void Wild::Lift(Game& g,Dieren& d,Wezen& w,double dt)
{
    const bool car=g.active!=Foot && g.Driving(); const Pose& p=g.Player(); const Troep& t=troepen[size_t(w.volk)];
    if(!car || std::hypot(p.x-t.hx,p.y-t.hy)>420. || std::abs(p.speed)>27. || w.clock>110. || std::hypot(p.x-w.x,p.y-w.y)>9.) { w.mee=false; w.air=true; w.vz=2.6; w.speed=1.2; w.joy=2.; Roep(d,w); return; }
    Zit q; if(!Zitplaats(g,w.rol==1?1:2,q)) { w.mee=false; w.air=true; w.vz=2.6; w.speed=1.2; return; }
    const dino::V3 at=Opzit(p,q.along,q.side,q.up); const double x=at.x,y=at.y,z=at.z;
    const double k=std::min(1.,w.clock/.7); if(k<1.) { w.x+=(x-w.x)*std::min(1.,dt/std::max(dt,.7-w.clock)); w.y+=(y-w.y)*std::min(1.,dt/std::max(dt,.7-w.clock)); w.z=Glad(w.z,z+.9*std::sin(k*Pi),9.,dt); w.air=true; } else { w.x=x; w.y=y; w.z=z; w.air=false; }
    w.speed=0.; w.gaat=false; w.yaw=Rond(w.yaw+std::clamp(Rond(p.yaw+(w.rol==1?0.:Pi*.5)-w.yaw)*6.,-7.,7.)*dt);
    w.feel={}; w.feel.sit=1.; w.feel.happy=std::abs(p.speed)>7.?1.:.4; w.feel.rise=std::abs(p.speed)>14.?.8:0.; w.feel.open=std::abs(p.speed)>14.?.7:0.;
}

// Elephants walk one behind the other. The little one comes running and forgets its own feet; the big one lays its trunk on his head, and then: a shower.
void Wild::Olifanten(Dieren& d,Wezen& w,Troep& t,double dt)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),home=std::hypot(t.x-w.x,t.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x); const int me=int(&w-alle.data());
    const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; };
    if(w.duik>0.) { w.duik-=dt; look(); w.feel.hoist=1.; w.feel.happy=1.; if(w.duik<1.5 && w.duik>.15) { const V3 q=w.body.Mouth(); d.Tell(Zeg::Douche,q.x,q.y,q.z,1.,Dieren::Wilde+me); } return; }
    const bool kin=d.Rides() && Dieren::Slurf(d.mount) && dh<60.;
    if(t.roept>0. || (kin && std::fmod(t.clock,12.)<1.8)) { look(); w.feel.hoist=1.; w.feel.open=.8; w.feel.ears=-1.; if(w.call<=0.) { Roep(d,w); w.call=2.4; } return; }
    if((h.foot || kin) && dh<(w.jong?36.:26.) && t.vertrouwen>(w.jong?.08:.40+.12*w.rol)) {
        const double kring=w.jong?1.5:3.2+.7*w.rol; look(); w.feel.ears=-1.;
        if(dh>kring+.8) { Naar(w,h.x+kring*std::cos(way),h.y+kring*std::sin(way),w.jong && dh>6.?a.speelt:a.loopt*1.2,.3); if(w.jong && w.wait<0. && w.speed>2.) { w.wait=5.+4.*Rand(); w.val=.9; d.Tell(Zeg::Bonk,w.x,w.y,w.z+.1,.35,-1); } return; }
        if(w.jong) { w.feel.happy=1.; w.feel.hoist=std::fmod(w.clock,7.)<2.?1.:0.; if(w.wait<0.) { w.wait=6.+4.*Rand(); Roep(d,w); } return; }
        // Mother stands with him: a moment later comes the shower, and now and then another one. (beurt 4: she has come to him.)
        if(w.rol==0) { if(w.beurt!=4) { w.beurt=4; w.wait=1.6; } else if(w.wait<0.) { w.wait=15.+6.*Rand(); w.duik=2.1; return; } }
        const double part=std::fmod(w.clock+w.rol*9.,19.);
        if(part<13.) { w.at.reach=1.; w.at.nose=.1; w.at.to={h.x+.24*std::cos(way),h.y+.24*std::sin(way),h.z+1.30+.10*std::sin(w.clock*1.2)}; } w.feel.happy=.6; return;
    }
    const Wezen& m=alle[size_t(Eerste[w.volk])];
    if(w.rol==0) {
        if(w.wait<0.) { w.beurt=(w.beurt+1)%4; w.wait=10.+8.*Rand(); const double q=Rand()*6.28,r=6.+10.*Rand(); w.helX=w.beurt==1 && t.nat?t.nx:t.hx+r*std::cos(q); w.helY=w.beurt==1 && t.nat?t.ny:t.hy+r*std::sin(q); if(w.beurt==2 && dh<90.) w.duik=2.1; }
        if((w.beurt&1) && std::hypot(w.helX-w.x,w.helY-w.y)>3.) { Naar(w,w.helX,w.helY,a.loopt,2.); return; }
    } else {
        // The little one holds on to the tail in front of it; the aunt comes last.
        const Wezen& o=w.jong?m:alle[size_t(Eerste[w.volk]+2)]; const double gap=std::hypot(o.x-w.x,o.y-w.y),keep=w.jong?2.6:3.4; if(home>40. || gap>keep+1.2) { Naar(w,o.x-keep*std::cos(o.yaw),o.y-keep*std::sin(o.yaw),gap>keep+6.?a.speelt:a.loopt*1.25,.4); if(w.jong && gap<keep+1.6 && m.speed>.3) { w.at.reach=1.; w.at.to={m.x-1.55*std::cos(m.yaw),m.y-1.55*std::sin(m.yaw),m.z+1.1}; } return; }
        if(w.jong && std::fmod(w.clock,16.)<5.) { const double r=w.clock*1.1; Naar(w,m.x+4.2*std::cos(r),m.y+4.2*std::sin(r),a.speelt,.2); w.feel.happy=1.; w.feel.ears=-1.; return; }
    }
    // Grass: the trunk down, and up to its mouth.
    const double part=std::fmod(w.clock+w.luck*6.,6.); if(part<3.6) { w.at.reach=1.; w.at.nose=.1; w.at.to=w.body.Out({.25*std::sin(w.clock*.7),-1.05*w.body.high,.08}); } else w.feel.chew=1.; if(dh<60. && part>4.) look();
}

// Mother duck and her row. They cross the grass, the road and, if he stands still, the space between his feet. Who walks slowly enough is mother himself.
void Wild::Eenden(Game& g,Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y); const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.}; };
    if(t.roept>0. && dh<40.) { look(); w.feel.happy=1.; w.feel.open=std::fmod(w.clock*3.+w.luck,1.)<.5?1.:0.; if(t.roept<1.6-.12*w.rol && w.call<=0.) { Roep(d,w); w.call=2.; } return; }
    if(w.rol) {
        const Wezen& o=alle[size_t(Eerste[w.volk]+w.rol-1)]; if(!o.is) return;
        const double keep=w.rol==1?.34:.24,x=o.x-keep*std::cos(o.yaw),y=o.y-keep*std::sin(o.yaw),off=std::hypot(x-w.x,y-w.y);
        if(off>.07) Naar(w,x,y,std::clamp(.12+off*2.4,.15,a.rent),.02);
        if(off>1.) { w.feel.happy=1.; w.feel.open=std::fmod(w.clock*3.,1.)<.5?.8:0.; if(w.wait<0. && w.speed>.9) { w.wait=6.+5.*Rand(); if(!w.swims) w.val=.6; Roep(d,w); } }           // wait for me!
        else if(o.speed<.05 && std::fmod(w.clock+w.luck*9.,9.)<4.) { w.feel.sit=.8; w.feel.sleep=d.nightly>.6?1.:0.; }
        return;
    }
    if(h.foot && dh<16. && t.vertrouwen>.5 && h.speed>.4 && h.speed<3.6) { Naar(w,h.x-.8*std::cos(h.yaw),h.y-.8*std::sin(h.yaw),std::clamp(h.speed+dh*.3,.3,a.rent),.15); look(); w.feel.happy=1.; t.beeld=4; w.wait=4.; return; }          // he is mother now
    if(t.beeld==4 && w.wait<0.) { t.beeld=0; w.wait=3.; }
    // He stands still: they come out of their way for him, right between his feet, and on.
    if(h.foot && h.quiet>2.5 && dh<22. && w.gat==0 && t.vertrouwen>.12) { look(); Naar(w,h.x,h.y,a.loopt*1.5,.12); if(dh<.25) { w.gat=1; w.wait=std::max(w.wait,20.); } return; }
    if(w.wait<0. || (t.beeld&1)==0) { if(w.wait<0.) { t.beeld=(t.beeld+1)%4; w.wait=t.beeld==2?22.:t.beeld==0?12.:90.; w.gat=0; } }
    if(!t.nat && t.beeld==1) { const double q=std::floor(t.clock/20.)*2.1; t.nx=t.hx+9.*std::cos(q); t.ny=t.hy+9.*std::sin(q); }
    if(t.beeld==1 || t.beeld==3) {
        double x=t.beeld==1?t.nx:t.hx,y=t.beeld==1?t.ny:t.hy;
        if(w.gat==0) { if(h.foot && h.quiet>1.5 && dh<15.) { x=h.x; y=h.y; if(dh<.25) w.gat=1; } else if(dh<.8) w.gat=1; }                                         // between his feet
        Naar(w,x,y,a.loopt,.12); if(std::hypot(x-w.x,y-w.y)<.7 && !(x==h.x && y==h.y)) { t.beeld=(t.beeld+1)%4; w.wait=t.beeld==2?22.:12.; } return;
    }
    if(w.swims || (t.beeld==2 && t.nat)) { const double q=std::atan2(w.y-t.ny,w.x-t.nx)+.8,x=t.nx+(t.nat && Vijver(w.x,w.y,1.)?3.15:2.6)*std::cos(q),y=t.ny+(t.nat && Vijver(w.x,w.y,1.)?2.35:2.6)*std::sin(q); Naar(w,Diep(g,x,y)>.3?x:t.nx,Diep(g,x,y)>.3?y:t.ny,.5,.2); return; }
    if(d.nightly>.6) { w.feel.lie=1.; w.feel.sleep=1.; return; }
    if(std::fmod(w.clock,7.)<4.) { w.at.reach=1.; w.at.nose=.9; w.at.to=w.body.Out({.1*std::sin(w.clock),-1.5*w.body.high,.03}); w.feel.chew=1.; } else if(dh<30.) look();
}

// The brown bear sits against her tree and scratches herself. He honks, or stands there for a while: she gets up and waves.
void Wild::Bruinen(Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const double dh=std::hypot(h.x-w.x,h.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x); const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.1}; };
    if(!w.jong) {
        if(t.roept>0. || (h.quiet>3. && dh<30. && dh>4. && std::fmod(t.clock,12.)<3.4)) { look(); w.feel.rise=1.; w.feel.happy=1.; w.feel.open=.5; if(w.call<=0. && w.wait<6.) { Roep(d,w); w.call=1.2; w.wait=9.; } return; }
        if(h.foot && dh<30. && t.vertrouwen>.5) { look(); if(dh>2.6) { Naar(w,h.x+2.1*std::cos(way),h.y+2.1*std::sin(way),a.loopt*1.2,.3); return; } w.feel.sit=1.; w.feel.happy=1.; return; }
        if(w.wait<0.) { w.beurt=(w.beurt+1)%4; w.wait=7.+8.*Rand(); const double q=Rand()*6.28,r=2.+5.*Rand(); w.helX=t.x+r*std::cos(q); w.helY=t.y+r*std::sin(q); }
        if(w.beurt==1 && std::hypot(w.helX-w.x,w.helY-w.y)>1.2) { Naar(w,w.helX,w.helY,a.loopt,.8); return; }
        if(w.beurt==2) { w.feel.sit=1.; w.feel.happy=.7+.3*std::sin(w.clock*3.); if(dh<40.) look(); return; }
        if(w.beurt==3 || d.nightly>.6) { w.feel.lie=1.; w.feel.sleep=d.nightly>.6 && dh>12.?1.:0.; return; }
        w.at.reach=1.; w.at.nose=.9; w.at.to=w.body.Out({.1*std::sin(w.clock*.8),-1.2*w.body.high,.05}); w.feel.chew=1.; return;
    }
    if(h.foot && dh<30. && t.vertrouwen>.14+.07*(w.rol-1)) {
        const double kring=1.25+.3*w.rol; look(); w.feel.ears=-1.; w.feel.happy=1.; if(dh>kring+.6) { Naar(w,h.x+kring*std::cos(way),h.y+kring*std::sin(way),dh>5.?a.speelt:a.loopt*1.4,.25); if(w.wait<0. && w.speed>2.) { w.wait=6.+4.*Rand(); w.val=1.; } return; }
        if(w.wait<0.) { w.wait=2.5+2.5*Rand(); w.beurt=(w.beurt+1)%4; if(w.beurt==3) Roep(d,w); } if(w.beurt==0) w.feel.sit=1.; else if(w.beurt==1) w.feel.rise=1.; else if(w.beurt==2) { w.feel.lie=1.; w.roll=Glad(w.roll,2.2,3.,.066); } return;
    }
    if(d.nightly>.6) { const Wezen& m=alle[size_t(Eerste[w.volk])]; if(std::hypot(m.x-w.x,m.y-w.y)>1.7) Naar(w,m.x+1.4*std::cos(w.rol*2.),m.y+1.4*std::sin(w.rol*2.),a.loopt,.2); else w.feel.lie=w.feel.curl=w.feel.sleep=1.; return; }
    if(w.wait<0.) { w.beurt=(w.beurt+1)%4; w.wait=2.+3.*Rand(); }
    if(Tik(w,t,1,a.speelt)) return;
    if(w.beurt==0) w.feel.sit=1.; else if(w.beurt==1) w.feel.rise=1.; else Naar(w,t.x+4.*std::cos(w.luck*6.+w.clock*.5),t.y+4.*std::sin(w.luck*6.+w.clock*.5),a.loopt,.5);
}

// Flamingos stand in the shallows, all their heads down; then they march, left, right, all their heads the same way. Who runs at them sees them go up as one, and come down again further on.
void Wild::Flamingos(Game&,Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const double dh=std::hypot(h.x-w.x,h.y-w.y),part=std::fmod(t.clock,30.); const int col=w.rol%4,row=w.rol/4;
    if(t.schrik>0. && t.nat && t.weg<=0. && t.vertrouwen<.8) { t.weg=14.; std::swap(t.hx,t.nx); std::swap(t.hy,t.ny); t.x=t.hx; t.y=t.hy; Roep(d,w); }
    if(t.weg>0. && std::hypot(t.x-w.x,t.y-w.y)>9. && t.weg<14.-.07*w.rol && t.weg>8.) { w.vliegt=true; w.gaat=false; w.clock=0.; w.vz=2.4; if(w.rol<5) d.Tell(Zeg::Stem,w.x,w.y,w.z+.3,1.,Wilde+VogelStem+3); return; }
    // Where it belongs in the row; the row walks up and down.
    const bool poel=Vijver(t.x,t.y); const double walk=(part<14.?0.:part<21.?(part-14.)*.55:part<23.?3.85:(30.-part)*.55)*(poel?.5:1.),q=poel?.06:t.beeld*.7+.4,c=std::cos(q),s=std::sin(q),x=t.x+c*(col*1.15-1.7+walk-(poel?.95:1.9))-s*(row*1.3-.6),y=t.y+s*(col*1.15-1.7+walk-(poel?.95:1.9))+c*(row*1.3-.6),off=std::hypot(x-w.x,y-w.y);
    if(off>.35) Naar(w,x,y,off>2.?1.1:.62,.15);
    if(part>=14.) { const double side=std::fmod(t.clock,1.6)<.8?1.:-1.,u=w.yaw+side*.9; w.at.watching=true; w.at.look={w.x+4.*std::cos(u),w.y+4.*std::sin(u),w.z+1.3*w.body.high}; w.feel.alert=.8; return; }                 // left! right!
    if(h.foot && dh<9. && h.speed<1.5 && std::fmod(w.clock+w.luck*5.,5.)<3.) { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.1}; w.feel.happy=.5; return; }
    if(d.nightly>.6) { w.feel.sleep=1.; return; }
    if(std::fmod(w.clock+w.luck*8.,8.)<5.4) { const dino::Rig& rig=dino::Skeleton(w.breed); w.at.reach=1.; w.at.nose=1.25; w.at.to=w.body.Out({.16*std::sin(w.clock*.9+w.luck*6.),rig.mouth[1]*1.05,.10}); w.feel.chew=1.; }
}
// Up, round in a bow all together, and down on the other shallow.
void Wild::Wiekt(Game& g,Wezen& w,Troep& t,double dt)
{
    const double gx=t.x+1.15*(w.rol%4)-1.7,gy=t.y+1.3*(w.rol/4)-.6,dx=gx-w.x,dy=gy-w.y,far=std::hypot(dx,dy); w.clock+=dt; const double bow=std::clamp((far-16.)/30.,0.,1.)*.7*(w.clock<3.5?1.:.3),e=Rond(std::atan2(dy,dx)+bow-w.yaw),want=std::clamp(2.2+far*.55,2.2,11.5);
    w.speed=Toe(w.speed,want,(want>w.speed?5.:6.)*dt); const double turn=std::clamp(e*1.8,-1.6,1.6)*(far<8.?1.6:1.); w.yaw=Rond(w.yaw+turn*dt); w.bank=Glad(w.bank,std::clamp(turn*.5,-.6,.6)*std::min(1.,w.speed/5.),4.,dt);
    const double k=std::clamp(1.-far/8.,0.,1.),vx=w.speed*(std::cos(w.yaw)*(1.-k)+(far>.01?dx/far:0.)*k),vy=w.speed*(std::sin(w.yaw)*(1.-k)+(far>.01?dy/far:0.)*k),part=std::min(1.,far/std::max(1.e-6,std::hypot(vx,vy)*dt)); w.x+=vx*dt*part; w.y+=vy*dt*part;
    const double land=g.Floor(w.x,w.y,w.z+4.),end=g.Floor(gx,gy,Terrain(gx,gy)+.6),high=std::max(end+std::min(9.,far*.34),far>12.?land+3.5:end); w.vz=far<1.2?Glad(w.vz,std::clamp((end-w.z)*4.,-2.6,2.6),7.,dt):Glad(w.vz,std::clamp((high-w.z)*1.3,-3.,3.6),2.8,dt); w.z+=w.vz*dt;
    w.pitch=Glad(w.pitch,far<5.?.45*(1.-far/5.):std::clamp(w.vz*.06,-.2,.35),3.,dt); w.flap=w.vz>.3 || far<7.?.9:.5; w.air=false; w.swims=false; w.gaat=false;
    if((far<.3 && std::abs(w.z-end)<.14) || w.clock>25.) { if(w.clock>25.) { w.x=gx; w.y=gy; } w.z=end; w.vliegt=false; w.speed=.4; w.vz=0.; w.pitch=w.bank=0.; w.clock=0.; }
}

// Seals lie at the edge of the sea like bananas, head and tail up. Who runs at them sees them flop into the water one after the other, and then six round
// heads come up and look at him. Two of them have a ball, and whoever stands beside them gets it too: on his head, and it goes back.
void Wild::Zeehonden(Game& g,Dieren& d,Wezen& w,Troep& t)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const int me=int(&w-alle.data()); const double dh=std::hypot(h.x-w.x,h.y-w.y),way=std::atan2(w.y-h.y,w.x-h.x),beat=.066; const auto look=[&]() { w.at.watching=true; w.at.look={h.x,h.y,h.z+1.2}; };
    if(w.swims!=w.tikker) { w.tikker=w.swims; if(w.swims) d.Tell(Zeg::Plons,w.x,w.y,w.z+.2,w.jong?.35:.7,Dieren::Wilde+me); }
    if(t.weg>0. && w.rol==0) t.weg-=beat;
    if(t.schrik>0. && t.nat && t.vertrouwen<.8 && dh<70.) { if(t.weg<=0.) { Roep(d,w); t.weg=24.; } else t.weg=std::max(t.weg,17.); }
    if(sprong && h.foot && dh<20. && w.duik<=0.) w.duik=2.1+.12*w.rol;                                          // he jumps: applause
    const bool samen=t.nat && h.swims && std::hypot(h.x-t.nx,h.y-t.ny)<60.; const double part=std::fmod(w.clock+1.7*w.rol,9.);
    if(samen || (t.weg>0. && 24.-t.weg>.35*w.rol)) {
        if(!w.swims) { w.deep=0.; Naar(w,t.nx,t.ny,a.rent,.4); w.feel.happy=samen?1.:0.; return; }
        const bool op=part<(samen && dh<7.?3.2:5.2); const double q=w.rol*1.05+std::floor((w.clock+1.7*w.rol)/9.)*2.4;
        // Heads up out of the water like bottles, and down again, and up somewhere else.
        if(op) { w.deep=Glad(w.deep,.52*w.scale,3.5,beat); w.pitch=Glad(w.pitch,1.15,4.,beat); look(); w.feel.happy=samen?1.:.3; if(samen && w.call<=0. && part<.1) Roep(d,w); return; }
        w.deep=Glad(w.deep,part>8.?.1:.55,3.,beat); w.pitch=Glad(w.pitch,part<6.4?-.45:part>7.8?.5:0.,4.,beat);
        const double mx=samen?h.x:t.nx,my=samen?h.y:t.ny,r=samen?1.9+.35*w.rol:1.6+.75*w.rol; double x=mx+r*std::cos(q),y=my+r*std::sin(q); if(Diep(g,x,y)<.8) { x=t.nx+.6*w.rol*std::cos(q); y=t.ny+.6*w.rol*std::sin(q); } Naar(w,x,y,3.1,.25); return;
    }
    w.deep=Glad(w.deep,0.,3.,beat); w.pitch=Glad(w.pitch,0.,4.,beat); w.duik=std::max(0.,w.duik-beat);
    // Its own place on the shore, side by side, a little askew.
    const double shore=std::atan2(t.ny-t.hy,t.nx-t.hx),along=(w.rol%3-1)*1.75+.5*(w.luck-.5),up=(w.rol/3)*-1.6+.4*std::sin(w.luck*20.),px=t.hx+up*std::cos(shore)-along*std::sin(shore),py=t.hy+up*std::sin(shore)+along*std::cos(shore),off=std::hypot(px-w.x,py-w.y);
    if(w.swims) { Naar(w,px,py,2.,.3); return; }
    if(t.roept>0. && dh<40.) { look(); w.feel.happy=1.; w.feel.dance=1.; if(t.roept<1.6-.16*w.rol && w.call<=0.) { Roep(d,w); w.call=2.; } return; }
    if(w.duik>0.) { look(); w.feel.dance=1.; w.feel.happy=1.; if(w.call<=0. && w.luck>.4) { Roep(d,w); w.call=2.4; } return; }
    if(w.jong && h.foot && h.speed<2. && dh<13. && t.vertrouwen>.3) {                                                // the pups come to have a look at his shoes
        const double q=way+(w.rol==4?.35:-.35); look(); w.feel.happy=1.; if(dh>1.5) Naar(w,h.x+1.05*std::cos(q),h.y+1.05*std::sin(q),a.speelt,.2); else if(std::fmod(w.clock+w.luck*5.,5.)<beat) Roep(d,w); return;
    }
    if(bal.is && d.nightly<=.6) {
        if(bal.bij==me) { w.at.watching=true; w.at.look={w.x+.9*std::cos(w.yaw),w.y+.9*std::sin(w.yaw),w.z+2.2*w.scale}; w.feel.happy=.6; const int o=me==Eerste[w.volk]?me+1:Eerste[w.volk]; const bool hem=bal.keer%2==1 && h.foot && dh<7. && t.vertrouwen>.3; const Wezen& v=alle[size_t(o)]; w.yaw=Rond(w.yaw+std::clamp(Rond(std::atan2((hem?h.y:v.y)-w.y,(hem?h.x:v.x)-w.x)-w.yaw),-1.6*beat,1.6*beat)); return; }
        if(bal.naar==me || (w.rol<2 && !bal.ligt)) { w.at.watching=true; w.at.look={bal.x,bal.y,bal.z}; w.feel.happy=1.; w.yaw=Rond(w.yaw+std::clamp(Rond(std::atan2(bal.y-w.y,bal.x-w.x)-w.yaw),-1.6*beat,1.6*beat)); return; }
        if(bal.ligt && w.rol==(std::hypot(alle[size_t(Eerste[w.volk])].x-bal.x,alle[size_t(Eerste[w.volk])].y-bal.y)<std::hypot(alle[size_t(Eerste[w.volk]+1)].x-bal.x,alle[size_t(Eerste[w.volk]+1)].y-bal.y)?0:1)) { Naar(w,bal.x,bal.y,a.speelt,.55); w.at.watching=true; w.at.look={bal.x,bal.y,bal.z}; return; }
    }
    if(off>.9) { Naar(w,px,py,a.loopt,.3); return; }
    if(d.nightly>.6) { w.feel.sleep=1.; w.feel.rise=0.; return; }
    const double beurt=std::fmod(w.clock+w.luck*24.,24.); if(h.foot && dh<16. && beurt>9. && beurt<20.) { look(); w.feel.alert=.5; return; }
    if(beurt<9.) { w.feel.rise=1.; if(dh<9.) look(); } else if(beurt<13.) { w.feel.happy=.7; w.feel.stroke=.6; } else if(beurt<14.6) { w.feel.roar=.8; w.feel.open=1.; } else if(beurt<20.) w.feel.sleep=1.; else w.feel.alert=.6;
}
void Wild::Gooit(Game&,Dieren& d,int naar)
{
    double x=d.him.x,y=d.him.y,z=d.him.z+1.42; if(naar>=0) { const Wezen& w=alle[size_t(naar)]; const V3 m=w.body.Mouth(); x=m.x; y=m.y; z=m.z+BalStraal+.05; }
    const double far=std::hypot(x-bal.x,y-bal.y); bal.lang=.75+.07*std::min(6.,far); bal.t=0.; bal.naar=naar; bal.bij=-1; bal.ligt=false; bal.vx=(x-bal.x)/bal.lang; bal.vy=(y-bal.y)/bal.lang; bal.vz=(z-bal.z)/bal.lang+.5*6.5*bal.lang; d.Tell(Zeg::Bonk,bal.x,bal.y,bal.z,.12,naar>=0?Dieren::Wilde+naar:-1);
}
void Wild::Balspel(Game& g,Dieren& d,double dt)
{
    const int v=int(Volk::Zeehond),e=Eerste[v]; Troep& t=troepen[size_t(v)]; const Zicht& h=d.him; const auto ready=[&](int i) { const Wezen& w=alle[size_t(i)]; return w.is && !w.swims && w.stroke<=0.; };
    if(!t.is) { bal.is=false; return; }
    const bool pauze=d.nightly>.6 || t.weg>0.;                             // at night, or while they are in the sea, it lies on the shore and waits
    if(!bal.is) { bal=Bal{}; bal.is=true; bal.x=t.hx; bal.y=t.hy; bal.z=g.Floor(t.hx,t.hy,Terrain(t.hx,t.hy)+1.)+BalStraal; if(!pauze && (ready(e) || ready(e+1))) bal.bij=ready(e)?e:e+1; else bal.ligt=true; }      // it comes with them, never out of nothing before his eyes
    if(pauze && bal.bij>=0) { bal.bij=bal.naar=-1; bal.ligt=true; bal.vz=0.; bal.t=0.; }
    const bool bijhem=h.foot && h.speed<2.5 && t.vertrouwen>.3; bal.t+=dt;
    if(bal.bij>=0) {
        const Wezen& w=alle[size_t(bal.bij)]; const V3 m=w.body.Mouth(); const double k=std::min(1.,bal.t*5.); if(!ready(bal.bij)) { bal.bij=-1; bal.naar=-1; bal.ligt=true; bal.vz=0.; return; }
        const double x=m.x+.03*std::sin(bal.t*2.3),y=m.y+.03*std::cos(bal.t*1.9),z=m.z+BalStraal*.93; bal.x+=(x-bal.x)*std::max(k*k,1.-std::exp(-14.*dt)); bal.y+=(y-bal.y)*std::max(k*k,1.-std::exp(-14.*dt)); bal.z+=(z-bal.z)*std::max(k*k,1.-std::exp(-14.*dt)); bal.draai+=dt*2.2;
        if(bal.t<2.4) return;
        const int o=bal.bij==e?e+1:e; const double dh=std::hypot(w.x-h.x,w.y-h.y);
        if(bal.keer%2==1 && bijhem && dh<7. && dh>1.2) { ++bal.keer; Gooit(g,d,-2); } else if(ready(o) && std::hypot(alle[size_t(o)].x-w.x,alle[size_t(o)].y-w.y)<9.) { ++bal.keer; Gooit(g,d,o); } else { bal.t=1.2; ++bal.keer; }
        return;
    }
    if(bal.ligt) {                                                        // it rolls out, and one of them fetches it
        const double f=std::max(g.Floor(bal.x,bal.y,bal.z+.4)+BalStraal,g.Water(bal.x,bal.y,bal.z+.4)+.05); bal.vz-=6.5*dt; bal.z+=bal.vz*dt; bal.x+=bal.vx*dt; bal.y+=bal.vy*dt; bal.draai+=dt*3.*std::hypot(bal.vx,bal.vy); if(bal.z<f) { bal.z=f; if(bal.vz<-.8) d.Tell(Zeg::Bonk,bal.x,bal.y,bal.z,.1,-1); bal.vz=bal.vz<-.5?-.6*bal.vz:0.; const double r=std::exp(-1.6*dt); bal.vx*=r; bal.vy*=r; }
        if(g.Hits(Pose{.x=bal.x,.y=bal.y,.z=bal.z},bal.x+bal.vx*.1,bal.y+bal.vy*.1,bal.z,BalStraal)) { bal.vx*=-.5; bal.vy*=-.5; }
        for(int i:{e,e+1}) if(!pauze && ready(i) && std::hypot(alle[size_t(i)].x-bal.x,alle[size_t(i)].y-bal.y)<1.05*alle[size_t(i)].scale && bal.t>.6) { bal.ligt=false; bal.bij=i; bal.t=0.; }
        if(bal.t>25. && !pauze && (ready(e) || ready(e+1)) && std::hypot(bal.x-h.x,bal.y-h.y)>18.) { bal.ligt=false; bal.bij=ready(e)?e:e+1; bal.t=0.; }      // gone too far: when he is not near they have it again
        return;
    }
    bal.vz-=6.5*dt; bal.x+=bal.vx*dt; bal.y+=bal.vy*dt; bal.z+=bal.vz*dt; bal.draai+=dt*5.;
    if(bal.naar>=0) {
        const Wezen& w=alle[size_t(bal.naar)]; const V3 m=w.body.Mouth(); const double q=std::clamp((bal.t/bal.lang-.55)*2.,0.,1.)*(1.-std::exp(-9.*dt)); bal.x+=(m.x-bal.x)*q; bal.y+=(m.y-bal.y)*q;                    // she goes to meet it with her nose
        if(!ready(bal.naar)) { bal.naar=-1; bal.ligt=true; } else if(bal.t>=bal.lang) { bal.bij=bal.naar; bal.naar=-1; bal.t=0.; d.Tell(Zeg::Bonk,bal.x,bal.y,bal.z,.12,Dieren::Wilde+bal.bij); }
        return;
    }
    if(bal.t<bal.lang) return;
    // On his head, and back it goes. The third time they all clap for bijhem.
    if(bijhem && std::hypot(h.x-bal.x,h.y-bal.y)<.75 && std::abs(h.z+1.42-bal.z)<.8) {
        ++bal.kopbal; d.Tell(Zeg::Boing,bal.x,bal.y,bal.z,.35,-1); const int back=ready(e) && (!ready(e+1) || std::hypot(alle[size_t(e)].x-h.x,alle[size_t(e)].y-h.y)<std::hypot(alle[size_t(e+1)].x-h.x,alle[size_t(e+1)].y-h.y))?e:e+1; Gooit(g,d,back);
        if(bal.kopbal%3==0) { d.cheer=std::max(d.cheer,1.6); for(int i=e;i<Eerste[v+1];i++) if(i!=back) alle[size_t(i)].duik=2.6; }
    } else { bal.ligt=true; bal.t=0.; bal.naar=-1; bal.vx*=.6; bal.vy*=.6; }
}

void Wild::Opweg(const Game& g,std::vector<Pose>& to) const
{
    const auto put=[&](double x,double y,double z,double yaw) { if(std::abs(Surface(x,y)-z)>1.2) return; Pose q; q.x=x; q.y=y; q.z=z; q.yaw=yaw; to.push_back(q); }; (void)g;
    for(int v=0;v<Volken;v++) if(troepen[size_t(v)].is && !Kaarten[v].schuw && v!=int(Volk::Otter)) { double lx=1.e9,ly=1.e9; for(int i=Eerste[v];i<Eerste[v+1];i++) { const Wezen& w=alle[size_t(i)]; if(!w.is || w.air || w.vliegt || w.mee || w.swims || w.deep>.1 || std::hypot(w.x-lx,w.y-ly)<1.4) continue; put(w.x,w.y,w.z,w.yaw); lx=w.x; ly=w.y; } }
}
}
