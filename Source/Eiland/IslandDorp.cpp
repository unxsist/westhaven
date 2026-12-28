#include "IslandDorp.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
using namespace dorp;
namespace
{
#include "IslandDorpLijn.inl"
#include "IslandDorpVorm.inl"
constexpr double PIE=3.14159265358979323846,Zwaar=9.81,Dock=3.9;       // Dock: the cabins stand this far from the ends of the rope
constexpr double BrugA=148.,BrugB=528.;                    // where its two bridges over the roads begin, twenty metres each (BRUG in goudmijn.py)
constexpr double RotsVan=50.,RotsTot=119.;                 // metres along the mine line that lie inside the red rock (Tools/dorp/goudmijn.py)
bool InRock(double s) { return s>RotsVan-9. && s<RotsTot+9.; }
double Zacht(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
double Rond(double a) { while(a>PIE) a-=2.*PIE; while(a<-PIE) a+=2.*PIE; return a; }
double Naar(double a,double b,double most) { return a+std::clamp(b-a,-most,most); }
V Plus(V a,V b,double k=1.) { return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k}; }
V Kruis(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
V Een(V a) { const double l=std::max(1.e-9,std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z)); return {a.x/l,a.y/l,a.z/l}; }
template<class T,size_t N> constexpr int Aantal(const T(&)[N]) { return int(N); }
}

// ---------------------------------------------------------------- lines
namespace dorp
{
V Baan::At(double s) const
{
    double u=s/stap; const int m=n-1;
    if(rond) { u=std::fmod(u,double(m)); if(u<0.) u+=m; } else u=std::clamp(u,0.,double(m));
    const int i=std::min(int(u),m-1); const double t=u-i;
    const auto P=[&](int k,double* o) { if(rond) k=(k%m+m)%m; const int e=std::clamp(k,0,m),w=e==0?1:m-1; for(int j=0;j<3;j++) o[j]=k==e?double(p[e][j]):2.*p[e][j]-p[w][j]; };      // beyond an end it simply goes straight on: no slow first metre
    double a[3],b[3],c[3],d[3],q[3]; P(i-1,a); P(i,b); P(i+1,c); P(i+2,d);
    for(int j=0;j<3;j++) q[j]=.5*(2.*b[j]+(c[j]-a[j])*t+(2.*a[j]-5.*b[j]+4.*c[j]-d[j])*t*t+(3.*b[j]-a[j]-3.*c[j]+d[j])*t*t*t);
    return {begin.x+q[0],begin.y+q[1],q[2]};
}
double Baan::Lean(double s) const
{
    double u=s/stap; const int m=n-1; if(rond) { u=std::fmod(u,double(m)); if(u<0.) u+=m; } else u=std::clamp(u,0.,double(m));
    const int i=std::min(int(u),m-1); return p[i][3]+(double(p[i+1][3])-p[i][3])*(u-i);
}
Punt Baan::On(double s) const
{
    const double e=rond?.6:std::min(.6,Long()*.5); const double a0=rond?s-e:std::max(0.,s-e),a1=rond?s+e:std::min(Long(),s+e);
    const V a=At(a0),b=At(a1); const V f=Een({b.x-a.x,b.y-a.y,b.z-a.z}); const V r=Een({-f.y,f.x,0.}); const V u=Kruis(f,r);
    const double l=Lean(s); // leaning into a bend to the right: the right side goes down
    return {At(s),f,Een({u.x*std::cos(l)+r.x*std::sin(l),u.y*std::cos(l)+r.y*std::sin(l),u.z*std::cos(l)+r.z*std::sin(l)})};
}
double Baan::Bend(double s) const
{
    const double e=4.; const V a=At(rond?s-e:std::max(0.,s-e)),b=At(s),c=At(rond?s+e:std::min(Long(),s+e));
    const double d0=std::hypot(b.x-a.x,b.y-a.y),d1=std::hypot(c.x-b.x,c.y-b.y); if(d0<.1 || d1<.1) return 0.;
    return Rond(std::atan2(c.y-b.y,c.x-b.x)-std::atan2(b.y-a.y,b.x-a.x))/(.5*(d0+d1));
}
double Baan::Near(double x,double y,double z,double reach,double tall,double* aside) const
{
    static struct Kader { const float (*p)[4]=nullptr; double x0=0.,x1=0.,y0=0.,y1=0.; } ks[4];      // a box round each of the four lines
    int nr=0; while(nr<3 && ks[nr].p && ks[nr].p!=p) ++nr;
    Kader& k=ks[nr];
    if(k.p!=p) { k={p,1.e9,-1.e9,1.e9,-1.e9}; for(int i=0;i<n;i++) { k.x0=std::min(k.x0,double(p[i][0])); k.x1=std::max(k.x1,double(p[i][0])); k.y0=std::min(k.y0,double(p[i][1])); k.y1=std::max(k.y1,double(p[i][1])); } }
    x-=begin.x; y-=begin.y; if(x<k.x0-reach || x>k.x1+reach || y<k.y0-reach || y>k.y1+reach) return -1.;
    const int leap=std::max(1,int(6./stap)); const double wide=reach+leap*stap; double best=1.e18,found=-1.,off=0.;
    for(int i=0;i<n;i+=leap) {
        if(std::abs(p[i][0]-x)>wide || std::abs(p[i][1]-y)>wide || std::abs(p[i][2]-z)>tall+leap*stap) continue;
        for(int j=std::max(0,i-leap);j<std::min(n-1,i+leap);j++) {
            const double ax=p[j][0],ay=p[j][1],bx=p[j+1][0]-ax,by=p[j+1][1]-ay,l=std::max(1.e-9,bx*bx+by*by),t=std::clamp(((x-ax)*bx+(y-ay)*by)/l,0.,1.);
            const double ex=x-ax-bx*t,ey=y-ay-by*t,d=ex*ex+ey*ey,h=p[j][2]+(double(p[j+1][2])-p[j][2])*t; if(std::abs(h-z)>tall || d>=best) continue;
            best=d; found=(j+t)*stap; off=(bx*ey-by*ex)/std::sqrt(l);
        }
    }
    if(found<0. || best>reach*reach) return -1.;
    if(aside) *aside=off;
    return found;
}
const Baan& Slee(int baan)
{
    static const Baan b[Sleebanen]={{SleePunten,Aantal(SleePunten),SleeStap,SleeBegin,false},{AsPunten,Aantal(AsPunten),AsStap,AsBegin,false}};
    return b[baan==1?1:0];
}
const Baan& Vuurspoor() { static const Baan b{VuurPunten,Aantal(VuurPunten),VuurStap,VuurBegin,false}; return b; }
const Baan& Mijn() { static const Baan b{MijnPunten,Aantal(MijnPunten),MijnStap,MijnBegin,true}; return b; }

// ---------------------------------------------------------------- houses
const Vorm* VormVan(const char* naam) { for(const Vorm& v:Vormen) if(!std::strcmp(v.naam,naam)) return &v; return nullptr; }
const std::vector<Huis>& Huizen()
{
    static const std::vector<Huis> all=[]{ std::vector<Huis> l; for(const auto& h:Plaatsen) l.push_back({h.naam,h.x,h.y,h.z,h.yaw,h.gebied,VormVan(h.naam)}); return l; }();
    return all;
}
V Buiten(const Huis& h,double x,double y,double z)
{
    const double c=std::cos(h.yaw),s=std::sin(h.yaw);
    return {h.x+x*s+y*c,h.y-x*c+y*s,h.z+z};
}
bool Vind(const Huis& h,const char* plek,V& at)
{
    if(h.vorm) for(int i=0;i<h.vorm->nPlekken;i++) if(!std::strcmp(h.vorm->plekken[i].naam,plek)) { const Plek& p=h.vorm->plekken[i]; at=Buiten(h,p.x,p.y,p.z); return true; }
    return false;
}

const std::vector<Bok>& Bokken()
{
    static const std::vector<Bok> l=[]{
        std::vector<Bok> r;
        for(int baan=0;baan<Sleebanen;baan++) { const Baan& b=Slee(baan); double next=0.; for(double s=2.;s<b.Long()-2.;s+=1.) {
            const V p=b.At(s); const double g=Terrain(p.x,p.y); if(p.z-g<Stut || s<next) continue;
            const Punt q=b.On(s); r.push_back({s,p,g,std::atan2(q.ahead.y,q.ahead.x),baan}); next=s+(p.z-g>30.?24.:12.);
        } }
        return r; }();
    return l;
}

const std::vector<Stuk>& Stukken() { static const std::vector<Stuk> l(std::begin(StukkenRij),std::end(StukkenRij)); return l; }
const std::vector<Kijker>& Kijkers()
{
    // Four steps of a stand (juichtribune in bergtop.py), nine places on each; not every place is taken.
    static const std::vector<Kijker> l=[]{
        std::vector<Kijker> r; int n=0;
        for(const Huis& h:Huizen()) if(!std::strcmp(h.naam,"Juichtribune")) for(int k=0;k<4;k++) for(int i=0;i<9;i++) {
            ++n; const unsigned q=unsigned(n)*2654435761u>>7; if(q%10u<3u) continue;
            const double x=-6.3+i*1.55+.3*(double(q%97u)/97.-.5)+(k%2)*.35; r.push_back({Buiten(h,x,-.95-k*1.05,.45+k*.48),h.yaw*180./PIE+double(q%41u)-20.,q%3u==0u});
        }
        return r; }();
    return l;
}
const std::vector<Pad>& Voetpaden() { static const std::vector<Pad> l(std::begin(Paden),std::end(Paden)); return l; }
namespace
{
#include "IslandDorpVloer.inl"
struct Tapijt { double x0,y0; int nx,ny; bool zacht; std::vector<uint8_t> hoog; };
const std::vector<Tapijt>& Tapijten()
{
    static const std::vector<Tapijt> all=[]{ std::vector<Tapijt> l; for(const Vloer& v:Vloeren) { Tapijt t{double(v.x0),double(v.y0),v.nx,v.ny,!std::strcmp(v.naam,"winter") || !std::strcmp(v.naam,"top") || !std::strcmp(v.naam,"goud") || !std::strcmp(v.naam,"boer"),{}}; t.hoog.reserve(size_t(v.nx)*size_t(v.ny)); for(const char* c=v.rij;c[0] && c[1];c+=2) t.hoog.insert(t.hoog.end(),size_t(c[1]-'!'+1),uint8_t(c[0]-'0')); t.hoog.resize(size_t(v.nx)*size_t(v.ny),0); l.push_back(std::move(t)); } return l; }();
    return all;
}
}
double Voet(double x,double y,double z,bool zacht)
{
    double best=0.; if(!std::isfinite(x+y)) return 0.;             // it once came as no number at all, and that ended the game (24 December)
    for(const Tapijt& t:Tapijten()) {
        const double u=x-t.x0,w=y-t.y0; if((zacht && !t.zacht) || u<0. || w<0. || u>=t.nx-1. || w>=t.ny-1.) continue;
        const int i=int(u),j=int(w); const double p=u-i,q=w-j; const uint8_t* r=t.hoog.data()+size_t(j)*size_t(t.nx)+size_t(i);
        best=std::max(best,.01*((r[0]*(1.-p)+r[1]*p)*(1.-q)+(r[t.nx]*(1.-p)+r[t.nx+1]*p)*q));
    }
    if(best<=0.) return 0.;
    const double land=Terrain(x,y),top=Surface(x,y); return std::abs(z-(top-land<1.?top:land))<.05?best:0.;       // on a doorstep or a deck he stands on that; under a viaduct the paving lies on the land, not on the viaduct
}
const std::vector<Paal>& Lantaarns() { static const std::vector<Paal> l(std::begin(Palen),std::end(Palen)); return l; }

// Down from the roof of a team home, round the corner and on to the mat: the line of GLIJ in Tools/dorp/baan.py.
void Glijbanen(std::vector<Chute>& chutes)
{
    static constexpr double lijn[][3]={{-5.75,-.36,3.46},{-6.2,-.35,3.38},{-6.9,-.25,3.09},{-7.9,.30,2.54},{-8.45,1.35,1.96},{-8.5,2.6,1.36},{-8.5,3.9,.76},{-8.5,4.9,.44},{-8.5,5.9,.34},{-8.5,6.7,.09}};
    for(const Huis& h:Huizen()) {
        V a; if(!Vind(h,"Glij",a)) continue;
        Chute r{"speeltuin",{},{},4.2,false,false}; double far=0.;
        for(const auto& p:lijn) {
            const V q=Buiten(h,p[0],p[1],p[2]); const Waypoint w{q.x,q.y,q.z};
            if(!r.line.empty()) { const Waypoint& l=r.line.back(); far+=std::sqrt((w.x-l.x)*(w.x-l.x)+(w.y-l.y)*(w.y-l.y)+(w.z-l.z)*(w.z-l.z)); }
            r.line.push_back(w); r.far.push_back(far);
        }
        chutes.push_back(std::move(r));
    }
}
// ---- The summit (Tools/dorp/bergtop.py): the tower stands at -77, 8.5 from its middle, the floor of the cafe lies 31 m high, the platform 14 m.
namespace
{
constexpr double TopX=SummitX,TopY=SummitY,TopZ=SummitTop,TorenX=TopX-77.,TorenY=TopY+8.5,Kafe=TopZ+31.,Plat=TopZ+14.,LiftX=TopX-66.9;
void Voeg(Chute& r,V q) { const Waypoint w{q.x,q.y,q.z}; double far=0.; if(!r.line.empty()) { const Waypoint& l=r.line.back(); far=r.far.back()+std::sqrt((w.x-l.x)*(w.x-l.x)+(w.y-l.y)*(w.y-l.y)+(w.z-l.z)*(w.z-l.z)); } r.line.push_back(w); r.far.push_back(far); }
}
// LOOP in Tools/dorp/kust.py; the first and the last point lie beyond its ends, there the edge of the sand just goes on.
namespace
{
constexpr double Kust[][2]={{-178.,-80.},{-92.,-72.},{-73.,-63.},{-55.,-52.},{-39.,-42.},{-24.,-31.},{-10.,-21.},{5.,-11.},{17.,-1.},{29.,10.},{41.,22.},{54.,35.},{65.,47.},{76.,60.},{87.,76.},{96.,95.},{102.,117.},{107.,142.},{112.,172.}};
constexpr int KustN=int(std::size(Kust));
struct Looplijn { std::vector<V2> p; std::vector<double> far; };
const Looplijn& Loop_()
{
    static const Looplijn l=[]{ Looplijn r;
        for(int i=1;i+2<KustN;i++) for(int k=0;k<(i+3==KustN?9:8);k++) {
            const double t=k/8.; const auto B=[&](int as) { const double a=i==1?2.*Kust[1][as]-Kust[2][as]:Kust[i-1][as],b=Kust[i][as],c=Kust[i+1][as],d=i+3==KustN?2.*Kust[i+1][as]-Kust[i][as]:Kust[i+2][as]; return .5*(2.*b+(c-a)*t+(2.*a-5.*b+4.*c-d)*t*t+(3.*b-a-3.*c+d)*t*t*t); };
            const V2 q{B(0),B(1)}; r.far.push_back(r.p.empty()?0.:r.far.back()+std::hypot(q.x-r.p.back().x,q.y-r.p.back().y)); r.p.push_back(q);
        }
        return r; }();
    return l;
}
}
double PromenadeLang() { return Loop_().far.back(); }
V2 Promenade(double s,V2* ahead)
{
    const Looplijn& l=Loop_(); s=std::clamp(s,0.,l.far.back()); size_t i=size_t(std::upper_bound(l.far.begin(),l.far.end(),s)-l.far.begin()); i=std::clamp<size_t>(i,1,l.far.size()-1);
    const V2 &a=l.p[i-1],&b=l.p[i]; const double L=std::max(1.e-9,l.far[i]-l.far[i-1]),q=(s-l.far[i-1])/L; if(ahead) *ahead={(b.x-a.x)/L,(b.y-a.y)/L};
    return {a.x+(b.x-a.x)*q,a.y+(b.y-a.y)*q};
}
double Landzij(double x,double y)
{
    double best=1.e18,side=1.;
    for(int i=0;i+1<KustN;i++) {
        const double ax=Kust[i][0],ay=Kust[i][1],ux=Kust[i+1][0]-ax,uy=Kust[i+1][1]-ay,q=std::clamp(((x-ax)*ux+(y-ay)*uy)/(ux*ux+uy*uy),0.,1.),dx=x-ax-ux*q,dy=y-ay-uy*q,far=dx*dx+dy*dy;
        if(far<best) { best=far; side=dx*uy-dy*ux; }
    }
    return side>=0.?std::sqrt(best):-std::sqrt(best);
}
const std::vector<Hekje>& Hekken() { static const std::vector<Hekje> l(std::begin(HekkenRij),std::end(HekkenRij)); return l; }
V Kabel(double u)
{
    // From the post on the crown to the one beside the pirate ship; a rope with somebody on it hangs through.
    const double x0=TreasureX+3.7,y0=TreasureY+SchedelY+11.7,z0=Ground+25.12,x1=TreasureX+KabelX,y1=TreasureY+KabelY,z1=Ground+KabelZ;
    return {x0+(x1-x0)*u,y0+(y1-y0)*u,z0+(z1-z0)*u-5.2*u*(1.-u)};
}
const std::vector<V>& Fakkels()
{
    static const std::vector<V> l=[]{ std::vector<V> r; for(int i=0;i<5;i++) for(double s:{-1.,1.}) r.push_back({TreasureX+s*4.4,TreasureY-76.-i*13.,Ground+2.45});
        static constexpr double in[][3]={{-5.6,.55+.35,3.4+1.5},{5.6,.90,4.9},{-7.0+.26,-13.4,3.4},{6.8-.26,-11.6,3.4},{-2.2,-22.05,8.2},{2.3,-6.85,4.0}};      // `fakkel` in schat.py
        for(const Huis& h:Huizen()) if(!std::strcmp(h.naam,"Schedel")) for(const auto& p:in) r.push_back(Buiten(h,p[0],p[1],p[2]));
        return r; }();
    return l;
}
bool Schatvrij(double x,double y)
{
    const double dx=x-TreasureX,dy=y-TreasureY; if(std::abs(dx)>140. || std::abs(dy)>140.) return false;
    if(std::hypot(dx/24.,(dy-SchedelY-16.)/23.)<1. || (std::abs(dx)<6.5 && dy<SchedelY && dy>-145.) || std::hypot(dx-9.,dy-SchedelY+6.)<10. || std::hypot(dx-KabelX,dy-KabelY)<8. || std::hypot(dx-KampX,dy-KampY)<11.) return true;
    const double ux=KabelX-3.7,uy=KabelY-SchedelY-11.7,q=std::clamp(((dx-3.7)*ux+(dy-SchedelY-11.7)*uy)/(ux*ux+uy*uy),0.,1.); if(std::hypot(dx-3.7-ux*q,dy-SchedelY-11.7-uy*q)<4.) return true;
    for(const auto& d:Dingetjes) if(Dorp::Kind(d.kind)==Dorp::Kind::Kruis && std::hypot(x-d.x,y-d.y)<4.5) return true;
    return false;
}
void Schatbanen(std::vector<Chute>& chutes)
{
    for(const Huis& h:Huizen()) if(!std::strcmp(h.naam,"Schedel")) {
        // TRAAN in Tools/dorp/schat.py: straight out of the eye, once and a quarter round a mast, out over the sand.
        Chute traan{"speeltuin",{},{},6.2,false,false}; const auto Bij=[&](double x,double y,double z) { Voeg(traan,Buiten(h,x,y,z)); };
        Bij(-4.5,-1.6,10.24); Bij(-4.5,-.4,10.18); Bij(-4.5,.8,10.08); Bij(-4.5,2.2,9.88); constexpr int N=44; for(int k=1;k<=N;k++) { const double u=double(k)/N,a=2.5*PIE*u; Bij(-8.2+3.7*std::cos(a),3.6+3.7*std::sin(a),9.57-8.75*u); }
        Bij(-10.2,7.35,.54); Bij(-12.4,7.35,.36); Bij(-13.6,7.35,.30); Bij(-14.6,7.35,.10); chutes.push_back(std::move(traan));
        // The barrel: out of the niche behind the gallery up through the rock, and out on the deck.
        Chute lift{"speeltuin",{},{},3.6,true,false}; for(const V& q:{V{0.,-9.15,10.23},V{0.,-10.1,10.32},V{0.,-10.1,25.12},V{0.,-12.4,25.13}}) Voeg(lift,Buiten(h,q.x,q.y,q.z)); chutes.push_back(std::move(lift));
        Chute touw{"schatkabel",{},{},10.5,false,false}; for(int k=0;k<=40;k++) Voeg(touw,Kabel(k/40.)); chutes.push_back(std::move(touw));
    }
}
V Vuurhalte(int einde) { const Baan& b=Vuurspoor(); return b.At(einde?b.Long():0.); }
void Vuurbanen(std::vector<Chute>& chutes)
{
    // In from either side of the stop, up with the cabin, and out on the same side: with two, each has a cabin of his own.
    const Baan& b=Vuurspoor(); const Punt a=b.On(0.),e=b.On(b.Long()); const V over{0.,0.,.02};
    for(double kant:{-1.,1.}) {
        const auto Naast=[&](const Punt& p) { const double l=std::max(1.e-9,std::hypot(p.ahead.x,p.ahead.y)); return V{p.at.x-p.ahead.y/l*kant*3.3,p.at.y+p.ahead.x/l*kant*3.3,p.at.z+.02}; };
        Chute c{"vuurbaan",{},{},12.,true,false}; Voeg(c,Naast(a)); const int n=int(b.Long()/3.); for(int i=0;i<=n;i++) Voeg(c,Plus(b.At(b.Long()*i/n),over)); Voeg(c,Naast(e)); chutes.push_back(std::move(c));
    }
}
void Zeebanen(std::vector<Chute>& chutes)
{
    // GOLFGLIJ in Tools/dorp/kust.py: metres out of the tower, height. Side by side: who is first in the water?
    static constexpr double golf[][2]={{0.,6.6},{1.2,6.55},{3.2,5.},{5.4,3.9},{7.2,3.6},{9.4,2.2},{11.6,1.1},{13.4,.85},{15.6,-.6},{17.8,-1.55},{19.6,-1.75},{21.,-1.55}}; constexpr int N=int(std::size(golf));
    for(const Huis& h:Huizen()) for(const char* naam:{"Glij1","Glij2"}) {
        V a; if(h.gebied!=Zee || !Vind(h,naam,a)) continue;
        double u=0.,w=0.; for(int i=0;i<h.vorm->nPlekken;i++) if(!std::strcmp(h.vorm->plekken[i].naam,naam)) { u=h.vorm->plekken[i].x; w=h.vorm->plekken[i].y; }
        Chute r{"speeltuin",{},{},6.6,false,false}; Voeg(r,Buiten(h,u,w+.35,golf[0][1]+.02));
        for(int i=0;i+1<N;i++) for(int k=(i?1:0);k<=4;k++) {
            const double t=k*.25; const auto P=[&](int j,int as) { return golf[std::clamp(j,0,N-1)][as]; };
            const auto Bocht=[&](int as) { return .5*(2.*P(i,as)+(P(i+1,as)-P(i-1,as))*t+(2.*P(i-1,as)-5.*P(i,as)+4.*P(i+1,as)-P(i+2,as))*t*t+(3.*P(i,as)-P(i-1,as)-3.*P(i+1,as)+P(i+2,as))*t*t*t); };
            Voeg(r,Buiten(h,u,w-Bocht(0),Bocht(1)+.03));
        }
        chutes.push_back(std::move(r));
    }
}
void Bergbanen(std::vector<Chute>& chutes)
{
    // Round the tower one and a half times and on to the platform: WINDING in bergtop.py.
    Chute glij{"speeltuin",{},{},6.4,false,false}; constexpr int N=60;
    Voeg(glij,{TorenX,TorenY+7.6,Kafe+.06}); Voeg(glij,{TorenX,TorenY+8.7,Kafe-.02});
    for(int k=1;k<N;k++) { const double u=double(k)/(N-1),a=PIE*.5+3.*PIE*u,r=9.25-2.95*Zacht((u-.15)/.22); Voeg(glij,{TorenX+r*std::cos(a),TorenY+r*std::sin(a),Kafe-.25-(Kafe-Plat-1.35)*u}); }
    for(const auto& e:{V{2.2,0.,.72},V{4.6,0.,.50},V{7.4,0.,.40},V{9.,0.,.36},V{10.2,0.,.06}}) Voeg(glij,{TorenX+e.x,TorenY-6.3,Plat+e.z});
    chutes.push_back(std::move(glij));
    Chute lift{"speeltuin",{},{},3.4,true,false};
    Voeg(lift,{LiftX+1.9,TorenY,Plat+.03}); Voeg(lift,{LiftX,TorenY,Plat+.12}); Voeg(lift,{LiftX,TorenY,Kafe+.02}); Voeg(lift,{TorenX+7.1,TorenY,Kafe+.02});
    chutes.push_back(std::move(lift));
}
namespace
{
void Bergmuren(std::vector<Block>& walls)
{
    const auto Rail=[&](std::vector<Waypoint> l,double high=1.1) { WallAlong(walls,l,.09,high,.3); };
    for(double y:{-6.5,6.5,13.5,23.5}) Rail({{TopX-12.,TopY+y,TopZ},{TopX-56.,TopY+y,Plat}});
    Rail({{TopX-70.,TopY-7.,Plat},{TopX-70.,TopY+.9,Plat}}); Rail({{TopX-70.,TopY+3.5,Plat},{TopX-70.,TopY+24.,Plat}}); Rail({{TopX-56.,TopY+6.5,Plat},{TopX-56.,TopY+13.5,Plat}});
    for(double y:{-7.,24.}) Rail({{TopX-70.,TopY+y,Plat},{TopX-56.,TopY+y,Plat}});
    const auto Doosje=[&](double x,double y,double hx,double hy,double low,double top,bool deck=false,double turn=0.) { Block b{x,y,hx,hy,top,low}; b.deck=deck; b.turn=turn; walls.push_back(b); };
    for(double s:{-1.,1.}) { Doosje(TopX+8.,TopY+s*11.2,1.8,.8,TopZ-1.,TopZ+.3); Doosje(TopX+8.,TopY+s*11.2,1.3,.3,TopZ,TopZ+3.4); }
    // The tower: its mast, the round floor of the cafe with a glass room on it, a bar, tables, the rail round the terrace, the roof.
    for(double turn:{0.,PIE*.25}) { Doosje(TorenX,TorenY,2.35,2.35,TopZ-18.,Kafe-.6,false,turn); Doosje(TorenX,TorenY,3.7,3.7,TopZ-18.,TopZ-4.5,false,turn); }
    for(const V2& q:{V2{6.05,5.83},V2{3.2,7.77},V2{7.77,3.2}}) { Doosje(TorenX,TorenY,q.x,q.y,Kafe-.55,Kafe,true); Doosje(TorenX,TorenY,q.x*1.02,q.y*1.02,Kafe+3.05,Kafe+3.5,true); }
    Doosje(TorenX,TorenY,3.,3.,Kafe+3.05,Kafe+4.5,true);
    for(double a:{PIE*.125,PIE*.375,PIE*.625,PIE*.875}) Doosje(TorenX,TorenY,8.25,1.7,Kafe-.5,Kafe,true,a);
    Doosje(.5*(TorenX+8.+LiftX-.9),TorenY,.5*(LiftX-.9-TorenX-8.)+.1,.85,Kafe-.14,Kafe+.004,true);
    const auto Boog=[&](double r,double van,double tot,double high) { std::vector<Waypoint> l; const int n=std::max(2,int((tot-van)*r/1.1)); for(int i=0;i<=n;i++) { const double a=van+(tot-van)*i/n; l.push_back({TorenX+r*std::cos(a),TorenY+r*std::sin(a),Kafe}); } Rail(l,high); };
    Boog(8.2,.131,PIE*.5-.131,1.1); Boog(8.2,PIE*.5+.131,2.*PIE-.131,1.1);
    Boog(5.4,.524,PIE-.524,3.); Boog(5.4,PIE+.524,2.*PIE-.524,3.);
    Doosje(TorenX-1.6,TorenY,1.05,1.05,Kafe,Kafe+1.12);
    for(double a:{1.,1.75,-1.,-1.75}) Doosje(TorenX+3.9*std::cos(a),TorenY+3.9*std::sin(a),.5,.5,Kafe,Kafe+.78);
    for(double x:{-2.3,2.3}) for(double y:{-1.7,1.7}) Doosje(LiftX+x,TorenY+y,.1,.1,Plat,Plat+.95);
}
}

void Muren(std::vector<Block>& walls)
{
    Bergmuren(walls);
    const auto Add=[&](V at,double hx,double hy,double yaw,double low,double top,bool deck) { Block b{at.x,at.y,hx,hy,top,low}; b.turn=yaw; b.deck=deck; walls.push_back(b); };
    for(const Huis& h:Huizen()) if(h.vorm) for(int i=0;i<h.vorm->nDozen;i++) {
        const Doos& d=h.vorm->dozen[i]; const V m=Buiten(h,.5*(d.x0+d.x1),.5*(d.y0+d.y1),0.);
        // A mountain house at the edge of the level ground stands with its back over the slope: its walls go down to the land.
        double foot=d.low<.02?.6:0.; if(foot>0. && !d.deck && h.gebied==Winter) for(double x:{d.x0,d.x1}) for(double y:{d.y0,d.y1}) { const V q=Buiten(h,x,y,0.); foot=std::max(foot,std::min(3.,h.z-Terrain(q.x,q.y)+.3)); }
        Add(m,.5*(d.x1-d.x0),.5*(d.y1-d.y0),h.yaw-PIE*.5,h.z+d.low-foot,h.z+d.top,d.deck);
    }
    for(const Klomp& k:Rots) if(k.top>0.f) { Block b{k.x,k.y,k.hx,k.hy,k.top}; walls.push_back(b); }
    const auto& r=Rope(); for(int i=1;i+1<Masts;i++) { const Mast& m=r[size_t(i)]; Add(m.foot,1.3,1.3,std::atan2(r[Masts-1].foot.y-r[0].foot.y,r[Masts-1].foot.x-r[0].foot.x),m.foot.z-2.,m.rope+1.2,false); }
    for(const Bok& b:Bokken()) for(double side:{-1.,1.}) {
        const double high=b.top.z-b.ground,out=1.5+std::min(3.4,high*.045); const V p{b.top.x-std::sin(b.yaw)*side*out,b.top.y+std::cos(b.yaw)*side*out,0.};
        const double g=Terrain(p.x,p.y); if(b.top.z-g>1.) Add(p,.34,.34,b.yaw,g-1.,b.top.z-.5,false);
    }
    // The columns of the rack railway (spoorbaan in Tools/dorp/vulkaan.py): the lowest three metres of each.
    { const Baan& r_=Vuurspoor(); for(double k:{6.,22.,38.,64.,80.,96.,112.,128.,144.,160.,176.,192.}) {
        const Punt q=r_.On(k); const V n=q.up,zij=Kruis(q.up,q.ahead),v{q.at.x-n.x*2.95,q.at.y-n.y*2.95,q.at.z+1.25-n.z*2.95}; const double hoog=v.z-Terrain(v.x,v.y); if(hoog<.5) continue;
        const double uit=.95+std::min(3.2,hoog*.07),yaw=std::atan2(q.ahead.y,q.ahead.x); for(double kant:{-1.,1.}) { const V p{v.x+zij.x*kant*uit,v.y+zij.y*kant*uit,0.}; const double g=Terrain(p.x,p.y); Add(p,.34,.34,yaw,g-1.,std::min(g+3.2,v.z),false); }
    } }
    // The sea: seat walls along the boardwalk, the deck of the pier with its head, its rails.
    for(const Hekje& k:Hekken()) { const double dx=k.x1-k.x0,dy=k.y1-k.y0; Add({.5*(k.x0+k.x1),.5*(k.y0+k.y1),0.},.5*std::hypot(dx,dy)+.05,k.half,std::atan2(dy,dx),Ground+k.low,Ground+k.top,k.top<.55); }     // the seat wall is one step: up and over
    Add({BeachX+.5*(PierVan+KopOost),BeachY+PierY,0.},.5*(PierVan-KopOost),4.,0.,Ground-.6,Ground+Plank,true);
    // The fenders with the two ladders: a swimmer who pushes against them climbs out (Game::Ledge).
    Add({BeachX+KopWest+.1,BeachY+127.,0.},.3,4.5,0.,Ground-7.,Ground-.55,false); Add({BeachX-17.2,BeachY+KopZuid-.1,0.},1.4,.3,0.,Ground-7.,Ground-.55,false);
    Add({BeachX+.5*(KopWest+KopOost),BeachY+.5*(KopNoord+KopZuid),0.},.5*(KopOost-KopWest),.5*(KopZuid-KopNoord),0.,Ground-.6,Ground+Plank,true);
    // The trestles of the mine train (mijnbaan in Tools/dorp/goudmijn.py): every four metres two legs that lean out; none in the red rock, none on the roads under the two bridges.
    const Baan& m=Mijn(); for(double s=0.;s<m.Long()-1.;s+=4.) {
        if((s>RotsVan-1. && s<RotsTot+1.) || (s>BrugA && s<BrugA+20.) || (s>BrugB && s<BrugB+20.)) continue;
        const Punt q=m.On(s); const double g=Terrain(q.at.x,q.at.y),high=q.at.z-g; if(high<.9) continue;
        const V zij=Kruis(q.up,q.ahead); const double flat=std::max(1.e-6,std::hypot(zij.x,zij.y)),yaw=std::atan2(q.ahead.y,q.ahead.x),lean=std::min(2.6,high*.16),low=std::min(high,3.);
        for(double side:{-1.,1.}) { const double out=.75+lean*(1.-.5*low/high); const V p{q.at.x+zij.x/flat*side*out,q.at.y+zij.y/flat*side*out,0.}; const double e=Terrain(p.x,p.y); Add(p,.24,.24+.5*lean*low/high,yaw,e-.6,std::min(e+3.2,q.at.z-.5),false); }
        if(high>4.) Add(q.at,.24,.75+.35*lean,yaw,g+3.2,q.at.z-.5,false);
    }
}

// ---------------------------------------------------------------- the little train and the sunflowers
namespace
{
struct Rails { std::array<double,721> som{}; };
const Rails& R_()
{
    static const Rails r=[]{ Rails q; for(int i=1;i<=720;i++) { const double a=(i-1)*PIE/360.,b=i*PIE/360.; q.som[size_t(i)]=q.som[size_t(i-1)]+std::hypot((std::cos(b)-std::cos(a))*RailX,(std::sin(b)-std::sin(a))*RailY); } return q; }();
    return r;
}
double Segment(double x,double y,double x0,double y0,double x1,double y1)
{
    const double ux=x1-x0,uy=y1-y0,q=std::clamp(((x-x0)*ux+(y-y0)*uy)/std::max(1.e-9,ux*ux+uy*uy),0.,1.); return std::hypot(x-x0-ux*q,y-y0-uy*q);
}
}
double OvaalLang() { return R_().som[720]; }
V2 Ovaal(double s)
{
    // The station lies in the north, three quarters round.
    const double lang=OvaalLang(); s=std::fmod(s+lang*.75,lang); if(s<0.) s+=lang;
    const auto& som=R_().som; const size_t i=std::clamp<size_t>(size_t(std::upper_bound(som.begin(),som.end(),s)-som.begin()),1,720); const double a=(double(i-1)+(s-som[i-1])/(som[i]-som[i-1]))*PIE/360.;
    return {VillageX+std::cos(a)*RailX,VillageY+std::sin(a)*RailY};
}
Stoomtijd Stoom(double klok)
{
    constexpr double Top=11.,Trekt=.8,Staat=18.; const double lang=OvaalLang(),op=Top/Trekt,kort=Top*op*.5,rijdt=(lang-2.*kort)/Top,heel=Staat+2.*op+rijdt;
    const double keer=std::floor(klok/heel),t=klok-keer*heel; Stoomtijd r; double weg=0.;
    if(t<Staat) r.staat=true;
    else if(t<Staat+op) { const double u=t-Staat; r.v=Trekt*u; weg=.5*Trekt*u*u; }
    else if(t<Staat+op+rijdt) { r.v=Top; weg=kort+(t-Staat-op)*Top; }
    else { const double u=heel-t; r.v=Trekt*u; weg=lang-.5*Trekt*u*u; }
    r.kop=weg+27.; r.om=weg+keer*lang; return r;
}
Punt Rijtuig(int i,double klok)
{
    const double m=Stoom(klok).kop-Rijtuig_[std::clamp(i,0,Rijtuigen-1)]; const V2 a=Ovaal(m+4.2),b=Ovaal(m-4.2);
    return {{.5*(a.x+b.x),.5*(a.y+b.y),Ground+Spoorhoog},Een({a.x-b.x,a.y-b.y,0.}),{0.,0.,1.}};
}
const std::vector<Bloem>& Zonnebloemen()
{
    static const std::vector<Bloem> l=[]{
        std::vector<Bloem> r; uint32_t d=9241u; const auto Any=[&](double a,double b) { d=d*1664525u+1013904223u; return a+(b-a)*double(d>>8)/16777216.; };
        for(int j=0;j<42;j++) for(int i=0;i<42;i++) {
            const double x=6.+i*2.05+(j%2)*1.02+Any(-.34,.34),y=8.+j*1.80+Any(-.34,.34),ver=std::hypot(x,y),hoek=std::atan2(y,x),maat=Any(.80,1.22),kijkt=Any(-.25,.25);
            if(ver<40.5 || hoek<.36 || hoek>1.50 || std::hypot(x/RailX,y/RailY)>.815 || std::hypot(x-ReusX,y-ReusY)<5.2) continue;
            double pad=99.; for(const auto& q:BloemPad) pad=std::min(pad,Segment(x,y,q[0],q[1],q[2],q[3])); if(pad<1.75) continue;
            r.push_back({{VillageX+x,VillageY+y,Ground},float(maat),float(PIE+kijkt)});
        }
        return r; }();
    return l;
}

// ---------------------------------------------------------------- the rope
namespace
{
constexpr V2 KabelA{WinterX+68.,WinterY-116.},KabelB{SummitX+14.,SummitY+44.};       // the fronts of the two stations
struct Touwen { std::array<Mast,size_t(Masts)> m; std::vector<V> p; std::vector<double> far,over; double all=0.; V2 u; double plat=0.; };
const Touwen& T()
{
    static const Touwen t=[]{
        Touwen r; const double dx=KabelB.x-KabelA.x,dy=KabelB.y-KabelA.y,L=std::hypot(dx,dy); r.plat=L; r.u={dx/L,dy/L};
        const double at[Masts]={0.,126.,402.,440.,498.,L},high[Masts]={3.2+Hang,28.,30.,24.,13.,1.6+Hang};
        for(int i=0;i<Masts;i++) { const double x=KabelA.x+r.u.x*at[i],y=KabelA.y+r.u.y*at[i],g=i==0?WinterHigh:i==Masts-1?SummitTop:Terrain(x,y); r.m[size_t(i)]={at[i],{x,y,g},g+high[i]}; }
        const auto Add=[&](double s,double z) { const V q{KabelA.x+r.u.x*s,KabelA.y+r.u.y*s,z}; if(!r.p.empty()) { const V& o=r.p.back(); r.all+=std::sqrt((q.x-o.x)*(q.x-o.x)+(q.y-o.y)*(q.y-o.y)+(q.z-o.z)*(q.z-o.z)); } r.p.push_back(q); r.far.push_back(r.all); r.over.push_back(s); };
        Add(-6.,r.m[0].rope);
        for(int i=0;i+1<Masts;i++) { const Mast &a=r.m[size_t(i)],&b=r.m[size_t(i+1)]; const int k=std::max(2,int((b.s-a.s)/2.)); const double w=b.s-a.s; for(int j=0;j<k;j++) { const double q=double(j)/k; Add(a.s+w*q,a.rope+(b.rope-a.rope)*q-4.*q*(1.-q)*w*.022); } }
        Add(L,r.m[size_t(Masts-1)].rope); Add(L+6.,r.m[size_t(Masts-1)].rope);
        return r; }();
    return t;
}
}
const std::array<Mast,size_t(Masts)>& Rope() { return T().m; }
double RopeLong() { return T().all; }
Punt OnRope(double s,int side)
{
    const Touwen& t=T(); s=std::clamp(s,0.,t.all); size_t i=size_t(std::upper_bound(t.far.begin(),t.far.end(),s)-t.far.begin()); i=std::clamp<size_t>(i,1,t.far.size()-1);
    const double q=(s-t.far[i-1])/std::max(1.e-9,t.far[i]-t.far[i-1]); const V &a=t.p[i-1],&b=t.p[i];
    const V r{-t.u.y,t.u.x,0.}; // to the right of whoever goes up
    // Seen from the station below, x runs to the left of whoever goes up: cabin 0 hangs on the right hand of the one who looks at the front.
    const double k=-side*Apart;
    return {{a.x+(b.x-a.x)*q+r.x*-k,a.y+(b.y-a.y)*q+r.y*-k,a.z+(b.z-a.z)*q},Een({b.x-a.x,b.y-a.y,b.z-a.z}),{0.,0.,1.}};
}

// ---------------------------------------------------------------- bells, jumps and gold
const std::vector<double>& Schansen(int baan)
{
    static const auto Zoek=[](int k_){ std::vector<double> r; const Baan& b=Slee(k_);
        for(double want:k_?std::vector<double>{120.,452.}:std::vector<double>{265.,560.,1215.}) { double best=1.e9,at=want; for(double s=want-45.;s<want+45.;s+=5.) { double k=0.; for(double d=-6.;d<=22.;d+=4.) k=std::max(k,std::abs(b.Bend(s+d))); if(k<best) { best=k; at=s; } } r.push_back(at); }
        return r; };
    static const std::vector<double> l[Sleebanen]={Zoek(0),Zoek(1)};
    return l[baan==1?1:0];
}
const std::vector<Bel>& Bellen(int baan)
{
    // A song that everybody knows, in four lines, each line somewhere else on the way down. A beat is nine metres.
    // Down the volcano it is Vader Jacob, on gongs.
    static const auto Hang_=[](int welk){
        struct N { int toon; double beat; };
        static const std::vector<std::vector<N>> lieden[Sleebanen]={{
            {{4,0},{4,1},{4,2},{4,4},{4,5},{4,6}},{{4,0},{7,1},{0,2},{2,3.5},{4,4}},
            {{5,0},{5,1},{5,2},{5,3.5},{5,4},{4,5},{4,6},{4,7}},{{4,0},{2,1},{2,2},{4,3},{2,4},{7,6}}},
            {{{0,0},{1,1},{2,2},{0,3},{0,4},{1,5},{2,6},{0,7}},{{2,0},{3,1},{4,2},{2,4},{3,5},{4,6}},{{4,0},{5,.6},{4,1.2},{3,1.8},{2,2.6},{0,3.4}}}};
        const auto& lied=lieden[welk]; const double begint[4]={welk?34.:150.,welk?178.:430.,welk?352.:760.,1290.}; std::vector<Bel> r; const Baan& b=Slee(welk); int k=0;
        for(size_t i=0;i<lied.size();i++) for(const N& n:lied[i]) {
            const double s=begint[i]+n.beat*9.,v=19.,rust=std::atan(-v*v*b.Bend(s)/Zwaar)*.8;      // where a sledge wants to be there by itself
            r.push_back({s,std::clamp(rust+.42*std::sin(k*.62+double(i)*1.3),-.9,.9),n.toon}); ++k;
        }
        return r; };
    static const std::vector<Bel> l[Sleebanen]={Hang_(0),Hang_(1)};
    return l[baan==1?1:0];
}
const std::vector<Bel>& Klompen()
{
    static const std::vector<Bel> l=[]{ std::vector<Bel> r; const double s[]={176.,190.,206.,222.,238.,252.,268.,282.,296.,322.,338.,356.,374.,392.,410.,426.,452.,470.}; int k=0;
        for(double q:s) { static const int side[]={1,1,-1,-1,1,-1,1,1,-1}; r.push_back({q,double(side[k%9]),k%5}); ++k; } return r; }();
    return l;
}
}

// ---------------------------------------------------------------- places in and on what moves
double Dorp::CabinAt(int k) const { const double s=std::clamp(lift.s,0.,RopeLong()); return k==0?s:RopeLong()-s; }

Punt Dorp::InCabin(int k,double x,double y,double z) const
{
    const Punt p=OnRope(CabinAt(k),k==0?-1:1); const double h=std::max(1.e-9,std::hypot(p.ahead.x,p.ahead.y)); const V f0{p.ahead.x/h,p.ahead.y/h,0.},r{-f0.y,f0.x,0.};
    const double a=lift.sway[k],c=std::cos(a),s=std::sin(a); const V f{f0.x*c,f0.y*c,s},u{-f0.x*s,-f0.y*s,c};
    V q=Plus(p.at,u,-Hang+z); q=Plus(q,f,y); q=Plus(q,r,x); return {q,f,u};
}

Punt Dorp::OnSledge(double s,double w,double hop,int baan)
{
    const Punt p=dorp::Slee(baan).On(s); const V r=Kruis(p.up,p.ahead); const double c=std::cos(w),q=std::sin(w);
    V at=Plus(p.at,p.up,Goot*(1.-c)+hop); at=Plus(at,r,Goot*q);
    return {at,p.ahead,Een({p.up.x*c-r.x*q,p.up.y*c-r.y*q,p.up.z*c-r.z*q})};
}

Punt Dorp::InCart(int cart,double x,double y,double z) const
{
    const Punt p=Mijn().On(trein.s-cart*CartGap); const V r=Kruis(p.up,p.ahead);
    return {Plus(Plus(Plus(p.at,p.up,z),p.ahead,y),r,x),p.ahead,p.up};
}

double Dorp::WiekHoek(int k) const { return Rond(-molen.klok*Toer+k*PIE*.5); }      // seen from the front they turn to the left, as mills do here
V Dorp::Pin(int k) const
{
    const double a=WiekHoek(k),c=std::cos(molen.yaw),s=std::sin(molen.yaw),side=std::sin(a)*WiekLang;
    return {molen.as.x+c*WiekUit+s*side,molen.as.y+s*WiekUit-c*side,molen.as.z+std::cos(a)*WiekLang};
}
Punt Dorp::Schommel(int k,double zw) const
{
    const V p=Pin(k); const double c=std::cos(molen.yaw),s=std::sin(molen.yaw),q=std::sin(zw),h=std::cos(zw);
    return {{p.x+s*q*Hangt,p.y-c*q*Hangt,p.z-h*Hangt},{c,s,0.},{-s*q,c*q,h}};
}
V Dorp::Voet() const { return {molen.as.x+std::cos(molen.yaw)*(WiekUit+.2),molen.as.y+std::sin(molen.yaw)*(WiekUit+.2),0.}; }
V Dorp::BigAt(int i,double* yaw) const
{
    const Zwijn& b=biggen[size_t(i)]; const Huis& h=Huizen()[size_t(std::max(0,stal))]; if(yaw) *yaw=h.yaw+b.yaw; return Buiten(h,b.u,b.w,.03+b.hop);
}

Punt Dorp::InZomer(double x,double y,double z) const
{
    const Punt p=Rijtuig(Rijtuigen-1,stoomklok); const V rechts=Kruis(p.up,p.ahead);
    return {Plus(Plus(Plus(p.at,p.ahead,x),rechts,y),p.up,z),p.ahead,p.up};
}
V Dorp::BankAt(int k) const { k=std::clamp(k,0,Banken-1); return {3.7-1.85*double(k/2)+.02,k%2?-.71:.71,1.58}; }
Dorp::Seat Dorp::Sits() const
{
    Punt p; double turn=0.;
    if(on==Cabin) { p=InCabin(cabin,.0,bench?-1.12:1.12,.62); turn=bench?0.:PIE; }
    else if(on==Zomer) { const V b=BankAt(zetel); p=InZomer(b.x,b.y,b.z+.02*std::sin(stoomklok*7.)*std::min(1.,Stoom(stoomklok).v/8.)); }
    else if(on==Wiek) { p=Schommel(std::max(0,molen.wiek),molen.zw); p.at=Plus(p.at,p.up,.18); }
    else if(on==Train) { const int cart=place/2; p=InCart(cart,place%2?.0:.0,place%2?-.45:.38,.62); }
    else {
        const Ander* a=on==Behind && bij>=0 && bij<8?&anderen[size_t(bij)]:nullptr;
        p=a?OnSledge(a->s,a->w,a->hop,a->baan):OnSledge(slee.s,slee.w,slee.hop,slee.baan); p.at=Plus(Plus(p.at,p.up,.50),p.ahead,a?-.62:.10);
    }
    if(turn!=0.) p.ahead={-p.ahead.x,-p.ahead.y,-p.ahead.z};
    if(on==Train && std::abs(reik)>.01) { const V r=Kruis(p.up,p.ahead); const double a=reik*.42; p.at=Plus(p.at,r,reik*.18); p.up=Een(Plus({p.up.x*std::cos(a),p.up.y*std::cos(a),p.up.z*std::cos(a)},r,std::sin(a))); }
    return {p.at.x,p.at.y,p.at.z,p.ahead.x,p.ahead.y,p.ahead.z,p.up.x,p.up.y,p.up.z};
}

// ---------------------------------------------------------------- what he can do where he stands
V Dorp::Platform(int station) const
{
    const Mast& m=Rope()[station?size_t(Masts-1):0]; const V2 u=T().u; const double k=station?1.:-1.;     // the middle of the platform lies behind the front
    return {m.foot.x+u.x*k*3.2,m.foot.y+u.y*k*3.2,m.foot.z+(station?1.6:3.2)};
}
int Dorp::StationNear(double x,double y,double z,double reach) const
{
    for(int i=0;i<2;i++) { const V p=Platform(i); if(std::hypot(x-p.x,y-p.y)<reach && std::abs(z-p.z)<4.5) return i; }
    return -1;
}

Dorp::Offer Dorp::Near(const Game& g) const
{
    if(!ready) return Offer::Nothing;
    if(on==Cabin) return lift.way==0?Offer::Off:Offer::Jump;
    if(on==Sledge || on==Behind || on==Train || on==Wiek || on==Zomer) return Offer::Off;
    if(g.active!=Foot || g.airborne || g.Swimming()) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)];
    if(lift.way==0 && lift.open>.5) for(int k=0;k<2;k++) { const V c=InCabin(k,0.,0.,0.).at; if(std::hypot(p.x-c.x,p.y-c.y)<4.4 && std::abs(p.z-c.z)<1.4) return Offer::Cabin; }
    for(int baan=0;baan<Sleebanen;baan++) if(const V t=dorp::Slee(baan).At(1.5);std::hypot(p.x-t.x,p.y-t.y)<4.6 && std::abs(p.z-t.z)<2.5) {
        for(const Ander& a:anderen) if(a.rijdt && !a.achterop && a.baan==baan && a.age<.6 && a.s<4. && a.v<1.) return Offer::Behind;
        return Offer::Sledge;
    }
    if(!trein.out) for(int k=0;k<Carts;k++) { const V c=InCart(k,0.,0.,0.).at; if(std::hypot(p.x-c.x,p.y-c.y)<2.6 && std::abs(p.z-c.z)<1.8) return Offer::Train; }
    if(molen.er) if(const V v=Voet();std::hypot(p.x-v.x,p.y-v.y)<3.3 && std::abs(p.z-Terrain(v.x,v.y))<1.) return Offer::Wiek;
    if(wakeZon && Stoom(stoomklok).v<3.) { const Punt c=InZomer(0.,0.,0.); const double dx=p.x-c.at.x,dy=p.y-c.at.y; if(std::abs(dx*c.ahead.x+dy*c.ahead.y)<ZomerHalf+.4 && std::abs(dy*c.ahead.x-dx*c.ahead.y)<3.7 && std::abs(p.z-c.at.z)<1.8) return Offer::Zomer; }
    if(thing>=0) return Offer::Thing;
    return Offer::Nothing;
}

bool Dorp::Use(Game& g)
{
    Pose& p=g.fleet[size_t(Foot)];
    const auto Sit=[&](Ride r) { on=r; since=0.; ++rides; p.speed=p.vz=0.; g.airborne=false; g.sound=Cue::Switch; };
    switch(Near(g)) {
    case Offer::Nothing: return on!=None;
    case Offer::Cabin: {
        int kies=0; double d=1.e9; for(int k=0;k<2;k++) { const V c=InCabin(k,0.,0.,0.).at; const double e=std::hypot(p.x-c.x,p.y-c.y)+std::abs(p.z-c.z); if(e<d) { d=e; kies=k; } }
        cabin=kies; bench=0; for(const V& o:others) { const V b=InCabin(kies,0.,1.12,0.).at; if(std::hypot(o.x-b.x,o.y-b.y)<.8 && std::abs(o.z-b.z)<1.6) bench=1; }
        Sit(Cabin); const V c=InCabin(kies,0.,0.,0.).at; Tell(Say::Deur,c.x,c.y,c.z); return true; }
    case Offer::Sledge: Sit(Sledge); slee=Slee(); slee.baan=p.z>SummitTop-60.?0:1; slee.rijdt=true; slee.s=1.5; last=-1; Tell(Say::Stap,p.x,p.y,p.z); return true;
    case Offer::Behind: for(int i=0;i<8;i++) if(const Ander& a=anderen[size_t(i)];a.rijdt && !a.achterop && a.baan==(p.z>SummitTop-60.?0:1) && a.age<.6 && a.s<4.) bij=i; Sit(Behind); Tell(Say::Stap,p.x,p.y,p.z); return true;
    case Offer::Train: {
        double d=1.e9; for(int k=0;k<Seats;k++) { const V c=InCart(k/2,0.,k%2?-.45:.38,.6).at; double e=std::hypot(p.x-c.x,p.y-c.y); for(const V& o:others) if(std::hypot(o.x-c.x,o.y-c.y)<.5) e+=50.; if(e<d) { d=e; place=k; } }
        Sit(Train); reik=0.; rondje=0; geraapt=0; Tell(Say::Stap,p.x,p.y,p.z); return true; }
    case Offer::Zomer: {
        double d=1.e9; for(int k=0;k<Banken;k++) { const V b=BankAt(k),c=InZomer(b.x,b.y,b.z).at; double e=std::hypot(p.x-c.x,p.y-c.y); for(const V& o:others) if(std::hypot(o.x-c.x,o.y-c.y)<.55) e+=50.; if(e<d) { d=e; zetel=k; } }
        Sit(Zomer); rondje_=Stoom(stoomklok).om; cheer=1.2; Tell(Say::Perron,p.x,p.y,p.z,0.); return true; }
    case Offer::Wiek: molen.wil=5.; Tell(Say::Tik,p.x,p.y,p.z); return true;       // the next free swing that comes by takes him along (Farm)
    case Offer::Off:
        if(since>.5) { if(on==Train && trein.out && InRock(trein.s)) Tell(Say::Tik,p.x,p.y,p.z); else Drop(g); }
        return true;
    case Offer::Jump: {
        if(since<1.) return true;
        const V c=InCabin(cabin,1.9,0.,.6).at; const double under=g.Floor(c.x,c.y,c.z); if(c.z-under<14.) { Tell(Say::Tik,c.x,c.y,c.z); return true; }
        const Punt o=OnRope(CabinAt(cabin),1); on=None; p.x=c.x; p.y=c.y; p.z=c.z; p.yaw=std::atan2(o.ahead.y,o.ahead.x)+PIE*.5; p.pitch=p.bank=0.; p.speed=4.; p.vz=-1.; g.airborne=true; g.skydive=c.z-under>45.; g.chute=!g.skydive; Tell(Say::Parachute,c.x,c.y,c.z); g.sound=Cue::Lift; return true; }
    case Offer::Thing: Touch(g,thing,true); return true;
    }
    return false;
}

void Dorp::Drop(Game& g)
{
    if(on==None) return;
    Pose& p=g.fleet[size_t(Foot)]; const Ride from=on; const Seat q=Sits(); on=None; p.pitch=p.bank=p.speed=p.vz=0.; g.airborne=false; g.sound=Cue::Switch;
    if(from==Cabin) {
        const double s=CabinAt(cabin); const int st=s<RopeLong()*.5?0:1; const V a=Platform(st); const V2 u=T().u; const double back=st?1.:-1.;
        p.x=a.x+u.x*back*3.4; p.y=a.y+u.y*back*3.4; p.z=a.z; p.yaw=std::atan2(u.y*back,u.x*back); Tell(Say::Deur,p.x,p.y,p.z); return;
    }
    if(from==Train) {
        const Punt c=InCart(place/2,0.,0.,0.); const V r=Kruis(c.up,c.ahead); const bool home=!trein.out;
        if(home) { p.x=c.at.x+r.x*2.0; p.y=c.at.y+r.y*2.0; p.z=g.Floor(p.x,p.y,c.at.z+1.6); p.yaw=std::atan2(r.y,r.x); return; }
        p.x=c.at.x+r.x*2.6; p.y=c.at.y+r.y*2.6; p.z=c.at.z+.6; p.yaw=std::atan2(c.ahead.y,c.ahead.x); p.speed=2.; p.vz=2.; g.airborne=true; if(p.z-g.Floor(p.x,p.y,p.z)>9.) g.chute=true; return;
    }
    if(from==Zomer) {
        // Always to the side of the village: onto the platform, or with a jump into the grass.
        const Stoomtijd t=Stoom(stoomklok); const V b=BankAt(zetel); const Punt c=InZomer(b.x,2.55,0.); const V r=Kruis(c.up,c.ahead); p.x=c.at.x; p.y=c.at.y; p.z=g.Floor(p.x,p.y,c.at.z+1.6);
        if(t.v<1.) { p.yaw=std::atan2(r.y,r.x); return; }
        p.z+=.9; p.yaw=std::atan2(c.ahead.y+r.y*.5,c.ahead.x+r.x*.5); p.speed=std::min(6.,t.v*.6); p.vz=3.; g.airborne=true; Tell(Say::Zwiep,p.x,p.y,p.z); return;
    }
    if(from==Wiek) {
        // Low: he steps off in front of the sails. High: he flies off the way the swing goes, with a parachute.
        const V f{q.fx,q.fy,0.}; const double under=g.Floor(q.x+f.x*1.6,q.y+f.y*1.6,q.z+.5),a=WiekHoek(std::max(0,molen.wiek)); molen.wiek=-1; molen.wil=0.;
        p.x=q.x+f.x*1.6; p.y=q.y+f.y*1.6; p.yaw=std::atan2(f.y,f.x); if(q.z-under<2.3) { p.z=under; return; }
        p.z=q.z+.2; p.speed=5.; p.vz=std::max(1.,1.5+Toer*WiekLang*std::sin(a)); g.airborne=true; if(q.z-under>7.) { g.chute=true; Tell(Say::Parachute,p.x,p.y,p.z); } else Tell(Say::Zwiep,p.x,p.y,p.z); return;
    }
    // Off the sledge: beside it, and high on the bridge with a parachute.
    const V f{q.fx,q.fy,q.fz}; const V r=Een({-f.y,f.x,0.}); if(from==Sledge) slee.rijdt=false; bij=-1;
    p.x=q.x+r.x*2.9; p.y=q.y+r.y*2.9; p.yaw=std::atan2(f.y,f.x); const double under=g.Floor(p.x,p.y,q.z+1.5);
    if(q.z-under>9.) { p.z=q.z+.6; p.speed=6.; p.vz=2.; g.airborne=true; g.chute=true; Tell(Say::Parachute,p.x,p.y,p.z); } else p.z=under;
}

// ---------------------------------------------------------------- one step of the world
void Dorp::Lay()
{
    things.clear();
    const auto Add=[&](Kind k,V at,double yaw,double reach) { Thing t; t.kind=k; t.at=at; t.yaw=yaw; t.reach=reach; things.push_back(t); };
    for(const Huis& h:Huizen()) {
        V a;
        static const struct { const char* plek; Kind kind; double reach; } welke[]={{"Touw",Kind::Kerkklok,1.8},{"Klapdeur",Kind::Deur,1.3},{"Piano",Kind::Piano,1.9},{"Bar",Kind::Bar,2.2},{"Aambeeld",Kind::Aambeeld,1.7},{"Loket",Kind::Loket,1.9},{"Vuur",Kind::Vuur,2.6},{"Melk",Kind::Melk,1.9},{"Ei",Kind::Ei,2.},{"Vlag",Kind::Vlag,1.6},{"Bokaal",Kind::Bokaal,2.6},{"Friet",Kind::Friet,2.},{"Hijs",Kind::Hijs,1.9},{"Ster",Kind::Ster,2.6},{"Emmer",Kind::Emmer,2.2},{"Trom",Kind::Trom,2.1},{"Perronbel",Kind::Perronbel,1.7},{"Beving",Kind::Beving,2.3},{"Geiser",Kind::Geiser,2.2},{"Tank0",Kind::Tank,2.5},{"Tank1",Kind::Tank,2.5},{"Tank2",Kind::Tank,2.5},{"Tank3",Kind::Tank,2.5}};
        for(const auto& w:welke) if(Vind(h,w.plek,a)) { if(w.kind==Kind::Kerkklok && std::strcmp(h.naam,"Kerk")) continue; if(w.kind==Kind::Vuur && !std::strcmp(h.naam,"Smidse")) continue; Add(w.kind,a,h.yaw,w.reach); if(w.kind==Kind::Beving) beving=int(things.size())-1; if(w.kind==Kind::Geiser && Vind(h,"Pijp",pijp)) geiser=int(things.size())-1; }
        static const char* const wiel[]={"Wiel0","Wiel1","Wiel2","Wiel3"};
        static const char* const draai[]={"Slinger0","Slinger1"};
        for(int k=0;k<2;k++) if(Vind(h,draai[k],a)) { Add(Kind::Slinger,a,h.yaw,1.9); things.back().eerst=int(things.size())-1-k; if(Vind(h,"Top",a)) { stoet.er=true; stoet.top=a; } }
        for(int k=0;k<4;k++) if(Vind(h,wiel[k],a)) { Add(Kind::Wiel,a,h.yaw,1.75); things.back().eerst=int(things.size())-1-k; }
    }
    for(size_t i=0;i<Huizen().size();i++) {
        const Huis& h=Huizen()[i]; V a;
        if(!std::strcmp(h.naam,"Molen") && Vind(h,"As",a)) { molen.er=true; molen.as=a; molen.yaw=h.yaw; }
        if(!std::strcmp(h.naam,"Hooischuur") && Vind(h,"Hooi",a)) { heeftHooi=true; hooi=a; }
        if(!std::strcmp(h.naam,"Varkenshok") && h.vorm) stal=int(i);
        if(!std::strcmp(h.naam,"Kiepemmer") && Vind(h,"As",a)) { heeftEmmer=true; emmer=a; }
        if(!std::strcmp(h.naam,"Schedel")) { heeftSchedel=Vind(h,"Goud",schathoop) && Vind(h,"Tong",tong) && Vind(h,"Mast",kruin); if(Vind(h,"Schatkist",a)) Add(Kind::Kist,a,h.yaw,2.5); }
    }
    if(stal>=0) { eersteBig=int(things.size()); for(int i=0;i<Biggen;i++) { Zwijn& b=biggen[size_t(i)]; b.u=-1.6+i*1.4; b.w=-3.6-(i%2)*1.5; b.yaw=i*1.3; b.tik=1.+i; Add(Kind::Big,BigAt(i),0.,1.25); } }
    Add(Kind::Reus,{VillageX+ReusX,VillageY+ReusY,Ground},PIE,2.7); Add(Kind::Fluit,{0.,0.,-900.},0.,0.); fluit=int(things.size())-1;
    int kruis=0; for(const auto& d:Dingetjes) { Add(Kind(d.kind),{d.x,d.y,d.z},d.yaw,d.reach); if(Kind(d.kind)==Kind::Kruis) things.back().eerst=kruis++; }
    if(lift.s<Dock) lift.s=Dock;
    ready=true;
}

bool Dorp::Kan(const Thing& t) const
{
    if(t.kind==Kind::Deur) return false;
    if(t.kind==Kind::Hijs) return t.v<1. || t.clock<=0.;
    if(t.kind==Kind::Ster || t.kind==Kind::Emmer || t.kind==Kind::Kruis || t.kind==Kind::Geiser) return t.clock<=0.;
    if(t.kind==Kind::Beving) return uitbarsting>9.;
    if(t.kind==Kind::Wiel) return t.eerst>=0 && !t.count && t.clock<=0. && things[size_t(t.eerst)].v<=0.;
    return true;
}

void Dorp::Touch(Game& g,int i,bool mine)
{
    if(i<0 || i>=int(things.size())) return;
    Thing& t=things[size_t(i)]; const V& a=t.at;
    const auto Loud=[&](Say s,double size=1.) { Tell(s,a.x,a.y,a.z,size,i); };
    switch(t.kind) {
    case Kind::Kerkklok: t.v+=t.v>=0.?1.5:-1.5; t.v=std::clamp(t.v,-3.4,3.4); ++t.count; Loud(Say::Tik); if(mine) stars|=16; break;
    case Kind::Deur: t.v+=6.; Loud(Say::Klap); break;
    case Kind::Piano: t.clock=7.; Loud(Say::Piano,double(t.count++%4)); break;
    case Kind::Bar: if(t.clock>0.) return; t.clock=3.2; ++t.count; Loud(Say::Glas); break;
    case Kind::Aambeeld: if(t.clock>.05) return; t.clock=.42; ++t.count; if(t.count%6==0 && mine) cheer=1.6; break;
    case Kind::Douche: if(t.clock>0.) return; t.clock=4.2; ++t.count; Loud(Say::Plons); break;
    case Kind::Goudpan: if(t.clock>0.) return; t.clock=2.4; ++t.count; Loud(Say::Pan); break;
    case Kind::Pomp: t.v+=2.2; ++t.count; Loud(Say::Pomp,double(t.count%2)); break;
    case Kind::Jodel: if(t.clock>0.) return; t.clock=6.5; ++t.count; Loud(Say::Jodel,double(t.count%3)); if(mine) cheer=2.; break;
    case Kind::Loket: if(t.clock>0.) return; t.clock=4.; ++t.count; Loud(Say::Glas,.6); if(mine) cheer=1.4; break;
    case Kind::Vuur: t.clock=5.; ++t.count; Loud(Say::Stap,.5); break;
    case Kind::Melk: if(t.clock>0. || t.v>0.) return; t.clock=.38; ++t.count; Loud(Say::Melk,double(t.count%2)); if(t.count>=9) { t.count=0; t.v=5.; Loud(Say::Vol); if(mine) cheer=1.8; } break;
    case Kind::Ei: if(t.clock>0.) return; t.clock=1.3; if(t.count>=6) t.count=0; ++t.count; Loud(Say::Ei,double(t.count)); if(t.count==6) { Loud(Say::Vol); if(mine) cheer=1.8; } break;
    case Kind::Wiel: {
        if(!Kan(t)) return;
        Thing& eerste=things[size_t(t.eerst)]; t.clock=Wissel; t.count=1; int om=0; for(int k=0;k<4;k++) om+=things[size_t(t.eerst+k)].count;
        if(om==1) eerste.a=clock;
        Loud(Say::Wiel,double(om)); if(om==4) { eerste.v=Rijdt+Wissel; if(mine) { cheer=2.2; stars|=128; } }
        break; }
    case Kind::Vlag: if(t.clock>.6) return; t.clock=2.8; ++t.count; Loud(Say::Vlag); if(mine) stars|=256; break;
    case Kind::Bokaal: if(t.clock>0.) return; t.clock=4.; ++t.count; Loud(Say::Bokaal); if(mine) cheer=2.; break;
    case Kind::Friet: if(t.clock>0.) return; t.clock=3.; ++t.count; Loud(Say::Glas,.6); break;
    case Kind::Hijs:
        // Every turn of the winch lifts the flag a little; two at it go twice as fast. When it has flown for a while it comes down and somebody else may.
        if(t.v>=1.) { if(t.clock>0.) return; t.v=0.; t.count=0; Loud(Say::Hijs); break; }
        t.v=std::min(1.,t.v+.17); ++t.count; if(mine) t.who=g.words.me; Loud(Say::Hijs,double(t.count)); break;
    case Kind::Ster: if(t.clock>0.) return; t.clock=5.5; ++t.count; t.v+=1.25+.5*double(t.count%3); Loud(Say::Koepel); if(mine) cheer=1.2; break;
    case Kind::Emmer: if(t.clock>0.) return; t.clock=Kiept; ++t.count; t.v=std::max(.35,t.v); Loud(Say::Kiep); if(mine) cheer=1.2; break;
    case Kind::Trom: {
        // Every tap is the next note of the song. Two who drum together, each on his own: two tones at once, and those at the bar dance.
        const bool samen=t.clock>.9 && (t.who==g.words.me)!=mine; t.clock=2.2; ++t.count; t.v=samen?1.:std::max(0.,t.v-.2); Loud(Say::Trom,double(t.count-1)+(samen?1000.:0.)); if(mine && samen) cheer=1.2; break; }
    case Kind::Slinger: {
        // Every pull gives the parade a push. When somebody pulls the other handle at the same time it goes much quicker; fast enough, and it is a feast.
        const bool samen=t.eerst>=0 && things[size_t(t.eerst==i?i+1:t.eerst)].clock>.4; t.clock=1.3; ++t.count; t.v=std::min(10.,t.v+4.5); stoet.v=std::min(3.2,stoet.v+(samen?.75:.42)); Loud(Say::Slinger,stoet.v);
        if(mine) cheer=std::max(cheer,.6);
        if(stoet.v>2.5 && stoet.feest<=0.) { stoet.feest=14.; Tell(Say::Feest,stoet.top.x,stoet.top.y,stoet.top.z,samen?1.5:1.); if(mine) { cheer=2.6; stars|=4096; } }
        break; }
    case Kind::Reus: if(t.clock>1.2) return; t.clock=2.4; ++t.count; golf={a.x,a.y,0.,1.}; Loud(Say::Reus,double(t.count%3)); if(mine) cheer=1.4; break;
    case Kind::Perronbel: if(t.clock>1.6) return; t.clock=2.6; ++t.count; t.v=std::max(t.v,0.)+3.; Loud(Say::Perron,1.); break;
    case Kind::Kist: if(t.clock>4.) return; t.clock=6.; ++t.count; Loud(Say::Kist,double(t.count%4)); if(mine) cheer=1.4; break;
    case Kind::Kruis: {
        // Every press is a spadeful, his friends' count as well. Then it comes up: something else every time round, the same for everybody.
        if(t.clock>0.) return;
        ++t.count; Loud(Say::Schep,double(t.count));
        if(t.count<Diep) break;
        const int k=(t.eerst+3*std::max(0,t.keer))%Vondsten; ++t.keer; t.count=0; t.clock=42.; t.v=double(k); const bool nieuw=!Heeft(k);
        Loud(Say::Vondst,double(k)+(nieuw?100.:0.)); if(mine || std::hypot(him.x-a.x,him.y-a.y)<40.) { stars|=1<<(14+k); vondst=k; vondstTijd=0.; cheer=2.4; }
        if((stars>>14&255)==255 && !(stars>>22&1)) { stars|=1<<22; schatfeest=16.; Tell(Say::Schatfeest,kruin.x,kruin.y,kruin.z); }
        break; }
    case Kind::Beving: {
        // Every landing, his or a friend's, makes the needle swing wider. Two in the same moment count for more.
        if(uitbarsting<9.) return;
        const bool samen=t.clock>.7 && (t.who==g.words.me)!=mine; t.clock=1.3; ++t.count; t.a=std::min(1.6,t.a+.55); t.v=std::min(1.,t.v+(samen?Trilt*1.7:Trilt)); Loud(Say::Beving,t.v);
        if(t.v>=.999) { t.v=0.; uitbarsting=0.; ++uitbarstingen; Tell(Say::Uitbarsting,VolcanoX,VolcanoY,LavaHeight,samen?1.3:1.); if(mine || std::hypot(him.x-a.x,him.y-a.y)<60.) { stars|=1<<25; cheer=3.; } }
        break; }
    case Kind::Tank:
        // Full for whoever stopped there. A push on the pump while it runs helps; without a car it only says glug.
        if(t.clock>Napret) { if(!t.keer || clock-t.a<.25) return; t.a=clock; t.clock=std::max(Napret+.01,t.clock-.55); Loud(Say::Tank,1.-(t.clock-Napret)/Vultank); if(mine) cheer=std::max(cheer,.5); break; }
        if(t.clock>0.) return;
        t.clock=Napret+(t.keer?Vultank:.01); ++t.count; Loud(Say::Tank,0.); break;
    case Kind::Geiser: if(t.clock>0.) return; t.clock=.6+Spuit+Giet; ++t.count; Tell(Say::Water,pijp.x,pijp.y,pijp.z,1.,i); break;
    case Kind::Fluit: if(t.clock>0.) return; t.clock=1.; ++t.count; Loud(Say::Stoomfluit,double(t.count%2)); break;
    case Kind::Big: { if(t.clock>0.) return; t.clock=1.; ++t.count; Loud(Say::Knor,1.4); const int k=i-eersteBig; if(k>=0 && k<Biggen) { biggen[size_t(k)].blij=1.; biggen[size_t(k)].dhop=2.4; biggen[size_t(k)].hop=std::max(.01,biggen[size_t(k)].hop); } break; }
    }
    if(mine) { t.who=g.words.me; if(g.words.on) g.words.Tell(Topic::Dorp,Bag().Byte(Touched).Byte(uint32_t(i)).bytes); }
}

void Dorp::Leave(int way)
{
    if(lift.way) return;
    lift.way=way; lift.rest=0.; ++lift.trips; for(int k=0;k<2;k++) { const V c=InCabin(k,0.,0.,0.).at; Tell(Say::Vertrek,c.x,c.y,c.z,1.,k); }
}

void Dorp::Hear(Game& g)
{
    for(Words::Word w;g.words.Take(Topic::Dorp,w);) {
        Unbag u(w.bytes); const int kind=int(u.Byte());
        if(kind==Goes) { const int way=u.Byte()?1:-1; if(u.ok && lift.way==0 && (way>0)==(lift.s<RopeLong()*.5)) Leave(way); }
        else if(kind==Touched) { const int i=int(u.Byte()); if(u.ok) { if(i<int(things.size()) && things[size_t(i)].kind==Kind::Tank && things[size_t(i)].clock<=0. && !things[size_t(i)].keer) things[size_t(i)].keer=1; Touch(g,i,false); } }
        else if(kind==Flies) { const int n=int(u.Byte()); if(u.ok) { const int k=std::min(n&15,Lampen); vlucht.lampen=std::max(vlucht.lampen,k); vlucht.brandt=25.; vlucht.juich=n&128?6.:3.; Tell(n&128?Say::Geland:Say::Honderd,SummitX+8.,SummitY,SummitTop+11.,double(k),1); } }
        else if(kind==Heap) { const double b=u.Byte()/200.; if(u.ok) berg=std::max(berg,std::min(1.,b)); }
    }
    for(int i=0;i<8;i++) {
        Ander& a=anderen[size_t(i)]; a.age+=g.words.on?.02:1.;
        const Words::Shown *p=nullptr,*q=nullptr; double k=0.;
        if(!g.words.on || i==g.words.me || !g.words.Two(Topic::Dorp,i,p,q,k)) { if(a.age>1.5) a=Ander(); continue; }
        const auto Read=[](const std::string& b,double* v,int& vlag) { Unbag u(b); vlag=int(u.Byte()); for(int j=0;j<4;j++) v[j]=u.Fix(j==0?.02:.002,j==0?3:2); return u.ok; };
        double v0[4],v1[4]; int f0=0,f1=0; if(!Read(p->bytes,v0,f0) || !Read(q->bytes,v1,f1)) continue;
        const bool same=(f0&7)==(f1&7) && std::abs(v1[0]-v0[0])<20.; for(int j=0;j<4;j++) v0[j]=same?v0[j]+(v1[j]-v0[j])*k:v1[j];
        a.rijdt=f1&1; a.achterop=f1&2; a.baan=f1&4?1:0; a.s=std::clamp(v0[0],0.,dorp::Slee(a.baan).Long()); a.w=std::clamp(v0[1],-1.4,1.4); a.hop=std::clamp(v0[2],0.,6.); a.v=std::clamp(v0[3]*10.,0.,60.); a.age=0.; a.bij=(f1&2)?(f1>>4)&7:-1;
        // The one with the lowest number says where the cabins and the train are.
        if(f1&8) {
            Unbag u(q->bytes); u.Byte(); for(int j=0;j<4;j++) u.Fix(j==0?.02:.002,j==0?3:2);
            const double s=u.Fix(.02,3),v=u.Fix(.01,2),ts=u.Fix(.02,2),tv=u.Fix(.01,2); const int m=int(u.Byte()); if(!u.ok || g.words.Leads()) continue;
            const double behind=g.words.clock-q->at; const int way=(m&3)-1; const double here=std::clamp(s+way*v*behind,0.,RopeLong());
            if(std::abs(here-lift.s)>25. && on!=Cabin) lift.s=here; else lift.s=Naar(lift.s,here,.012+.02*std::abs(here-lift.s));
            if(way!=lift.way && lift.rest<.1 && way==0 && std::abs(here-lift.s)<2.) lift.way=0; else if(way && !lift.way) Leave(way);
            const bool out=m&4; const double all=Mijn().Long(); double off=ts+tv*behind-trein.s; off-=all*std::floor(off/all+.5);
            if(out!=trein.out && std::abs(off)<30.) { if(out) { trein.out=true; trein.v=std::max(trein.v,1.); } }
            if(std::abs(off)>30. && on!=Train) { trein.s+=off; trein.out=out; trein.v=tv; } else trein.s+=std::clamp(off,-.03,.03);
        }
    }
}

void Dorp::Cable(Game& g,const Control& c,double dt)
{
    const double all=RopeLong(),dock=Dock;
    Lift& l=lift; if(l.s<dock) l.s=dock; if(l.s>all-dock) l.s=all-dock;
    const bool low=l.s<all*.5;
    // Does somebody wait where no cabin stands? Then the empty ones hurry. Within half a minute one is there.
    const int here=StationNear(him.x,him.y,him.z,17.); called=std::max(0.,called-dt); if(on!=Cabin && him.foot && here>=0) called=.6;
    bool mate=false; for(const V& o:others) for(int k=0;k<2;k++) { const V q=InCabin(k,0.,0.,.8).at; if(std::hypot(o.x-q.x,o.y-q.y)<2. && std::abs(o.z-q.z)<1.8) mate=true; }
    const bool inside=on==Cabin || mate;
    if(l.way==0) {
        l.rest+=dt; l.v=0.; l.open=Naar(l.open,1.,dt*1.2);
        // Somebody sits in it: a moment for his father, then the bell and off. Nobody: now and then by itself, so that there is always something moving.
        bool friendly=false; for(const V& o:others) if(StationNear(o.x,o.y,o.z,14.)>=0) friendly=true;
        const bool goes=on==Cabin?since>(friendly && !mate?9.:2.4) && l.rest>2.4:(!called && !inside && l.rest>16. && g.words.Leads());
        if(goes) { const int way=low?1:-1; Leave(way); if(g.words.on) g.words.Tell(Topic::Dorp,Bag().Byte(Goes).Byte(way>0?1u:0u).bytes); }
    } else {
        const double left=l.way>0?all-dock-l.s:l.s-dock, top=inside?11.5:called>0.?38.:16.,a=inside?1.5:4.5;
        const double most=std::sqrt(2.*a*.7*std::max(0.,left))+.25; l.open=Naar(l.open,0.,dt*1.5);
        if(l.open<.05) l.v=Naar(l.v,std::min(top,most),a*dt);
        l.s+=l.way*l.v*dt;
        if(left<.06) { l.way=0; l.v=0.; l.rest=0.; for(int k=0;k<2;k++) { const V q=InCabin(k,0.,0.,0.).at; Tell(Say::Aankomst,q.x,q.y,q.z,1.,k); } if(on==Cabin) { since=.6; if(!low) stars|=8; } }
    }
    // They hang: they lag when it starts, rock over every mast, and he can make them swing a little by leaning.
    const double push=(l.v*l.way-l.was)/std::max(1.e-4,dt); l.was=l.v*l.way;
    for(int k=0;k<2;k++) {
        double want=-std::clamp(push,-3.,3.)*(k==0?1.:-1.)/Zwaar*.55; if(on==Cabin && cabin==k && l.way) want+=.05*std::clamp(c.go-c.brake,-1.,1.);
        l.swing[k]+=((want-l.sway[k])*2.6-l.swing[k]*.42)*dt; l.sway[k]=std::clamp(l.sway[k]+l.swing[k]*dt,-.22,.22);
        const V p=OnRope(CabinAt(k),k?1:-1).at; int m=-1; for(int i=1;i+1<Masts;i++) if(std::hypot(p.x-Rope()[size_t(i)].foot.x,p.y-Rope()[size_t(i)].foot.y)<4.4) m=i;
        if(m!=l.mast[k]) { if(m>=0) { l.swing[k]+=.20*(l.v/11.5)*(k?-1.:1.); Tell(Say::Mast,p.x,p.y,p.z,l.v/11.5,k); } l.mast[k]=m; }
    }
    if(on!=Cabin) return;
    if(std::abs(c.steer)>.5 && since>.8) { const int want=c.steer>0.?1:0; if(want!=bench) { bench=want; since=std::max(.8,since-.4); } }
    if(c.horn) { const V q=InCabin(cabin,0.,0.,1.5).at; if(l.way && since>1.2 && lookout<=0.) { Tell(Say::Vertrek,q.x,q.y,q.z,.7,cabin); lookout=1.2; } }
    lookout=std::max(0.,lookout-dt);
    // There: he only has to walk.
    if(l.way==0 && l.rest>.5 && l.rest<900. && l.trips>0 && (c.go>.4 || c.brake>.4 || c.jump) && since>1. && !(l.rest>2.3)) Drop(g);
}

void Dorp::Glide(Game& g,const Control& c,double dt)
{
    if(on==Behind) {
        const bool there=bij>=0 && bij<8 && anderen[size_t(bij)].rijdt && anderen[size_t(bij)].age<1.2;
        if(!there) { const Seat q=Sits(); (void)q; Drop(g); return; }
        slee.baan=anderen[size_t(bij)].baan; slee.s=anderen[size_t(bij)].s; slee.v=anderen[size_t(bij)].v; slee.w=anderen[size_t(bij)].w; slee.hop=anderen[size_t(bij)].hop;
        if(slee.s>dorp::Slee(slee.baan).Long()-3. && slee.v<1.) { ++runs; stars|=slee.baan?1<<24:1; Drop(g); }
        return;
    }
    Slee& q=slee; if(on!=Sledge) return; const Baan& b=dorp::Slee(q.baan); const bool as=q.baan==1;
    q.tijd+=dt; const Punt p=b.On(q.s); const double all=b.Long();
    if(since<.9) return;                                     // he sits down and takes hold
    const bool off=since>2.2 || c.go>.2 || q.v>.05; if(!off) return;
    const double steil=p.ahead.z,k=b.Bend(q.s);
    // Down it goes by itself; forward makes it a little quicker, back brakes, and high on the wall it costs something.
    // Ash is rougher than ice, and the volcano is steep: its run brakes by itself where it flies out over the slope.
    double a=-Zwaar*steil-(as?.42:.20)-(as?.0125:.0060)*q.v*q.v+(c.go>.2?.75+.0012*q.v*q.v:0.)-(q.hop<=0.?2.8*std::clamp(c.brake,0.,1.):0.)-(q.hop<=0.?.22*std::max(0.,std::abs(q.w)-.75)*q.v:0.);
    if(as && std::abs(k)>.035 && q.v>14.) a-=.55*(q.v-14.);
    if(q.s>all-52.) { const double left=std::max(.05,all-2.4-q.s),want=q.v*q.v/(2.*left); if(want>1.) a=std::min(a,-want); }
    q.v=std::max(q.s<all-6.?2.4:.0,q.v+a*dt); if(q.s>=all-2.6) { q.v=0.; }
    q.s=std::min(all-2.4,q.s+q.v*dt);
    const double stuur=std::clamp(c.steer,-1.,1.);
    if(q.hop<=0.) {
        // From side to side it is a pendulum in a pipe: bends press it up the outer wall, he leans it wherever he likes.
        const double grav=Zwaar*std::sqrt(std::max(.1,1.-steil*steil)); double dd=(-q.v*q.v*k*std::cos(q.w)-grav*std::sin(q.w))/Goot+stuur*(3.2+.16*std::min(q.v,22.))-q.dw*(2.1+(std::abs(q.w)>.8?1.8:0.));
        if(std::abs(q.w)>Rand*.88) dd-=(q.w>0.?1.:-1.)*(std::abs(q.w)-Rand*.88)*160.;
        q.dw+=dd*dt;
    } else { q.dw+=(stuur*2.2-q.dw*.8)*dt; q.dhop-=Zwaar*.80*dt; q.hop+=q.dhop*dt; if(q.hop<=0.) { Tell(Say::Val,p.at.x,p.at.y,p.at.z,std::clamp(-q.dhop/5.,.2,1.5)); q.hop=q.dhop=0.; } }
    q.w+=q.dw*dt; if(std::abs(q.w)>Rand) { q.w=q.w>0.?Rand:-Rand; q.dw*=-.15; }
    const double before=q.s-q.v*dt;
    for(double s:Schansen(q.baan)) if(before<s && q.s>=s && q.v>7.) { q.hop=.02; q.dhop=1.5+.13*q.v; cheer=1.6; const V at=OnSledge(q.s,q.w,0.,q.baan).at; Tell(Say::Juich,at.x,at.y,at.z); }
    if(c.jump && q.hop<=0. && q.v>4.) { q.hop=.02; q.dhop=2.7; }
    if(c.horn && q.schraap<=0.) { q.schraap=.7; const V at=OnSledge(q.s,q.w,0.,q.baan).at; Tell(Say::Fluit,at.x,at.y,at.z); } q.schraap=std::max(0.,q.schraap-dt);
    const auto& l=Bellen(q.baan);
    for(;q.volgende<int(l.size()) && l[size_t(q.volgende)].s<=q.s;++q.volgende) {
        const Bel& e=l[size_t(q.volgende)]; if(q.hop<1.6 && std::abs(e.w-q.w)<.40) { ++q.bellen; q.gehad|=1u<<q.volgende; last=e.toon; const V at=OnSledge(e.s,e.w,.9,q.baan).at; Tell(Say::Bel,at.x,at.y,at.z,double(e.toon),q.volgende); if(q.bellen%8==0) cheer=1.2; }
    }
    if(q.s>=all-2.6 && q.klaar==0.) { q.klaar=.01; ++runs; if(as) stars|=1<<24; else { best=std::max(best,q.bellen); stars|=1; if(q.bellen>=16) stars|=2; } cheer=3.; const V at=OnSledge(q.s,0.,0.,q.baan).at; Tell(as?Say::Asrit:Say::Finish,at.x,at.y,at.z,double(q.bellen)); }
    if(q.klaar>0.) { q.klaar+=dt; q.w*=std::exp(-4.*dt); if(q.klaar>1.1 && (q.klaar>3.2 || c.go>.4 || c.brake>.4 || c.jump || std::abs(c.steer)>.5)) Drop(g); }
}

void Dorp::Roll(Game& g,const Control& c,double dt)
{
    const Baan& b=Mijn(); Trein& t=trein; const double all=b.Long(); bool mate=false;
    for(const V& o:others) if(const V q=InCart(1,0.,0.,.6).at;std::hypot(o.x-q.x,o.y-q.y)<3.2 && std::abs(o.z-q.z)<1.2) mate=true;
    const bool inside=on==Train || mate;
    if(!t.out) {
        t.v=0.; t.rest+=dt; bool friendly=false; for(const V& o:others) if(const V q=InCart(1,0.,0.,.6).at;std::hypot(o.x-q.x,o.y-q.y)<11.) friendly=true;
        const bool near=him.foot && on==None && [&]{ const V q=InCart(1,0.,0.,0.).at; return std::hypot(him.x-q.x,him.y-q.y)<13.; }();
        if(on==Train?since>(friendly && !mate?8.:2.2):(!inside && !near && t.rest>34. && g.words.Leads())) { t.out=true; t.rest=0.; t.v=.3; const V q=InCart(0,0.,0.,1.).at; Tell(Say::Vertrek,q.x,q.y,q.z,1.,2); }
    } else {
        const double u=std::fmod(t.s,all),steil=b.On(u).ahead.z; const bool ketting=u>MijnKetting0 && u<MijnKetting1;
        if(ketting) { t.v+=((inside?4.6:6.)-t.v)*(1.-std::exp(-3.*dt)); if(int(u/1.6)!=int((u-t.v*dt)/1.6)) { const V q=InCart(1,0.,0.,0.).at; Tell(Say::Ketting,q.x,q.y,q.z); } }
        else { double a=-Zwaar*steil-.13-.0030*t.v*t.v; if(u<MijnKetting0) a+=std::max(0.,3.2-t.v)*2.; if(u>all-26.) { const double left=all-u,want=t.v*t.v/(2.*std::max(.05,left)); if(want>1.6) a=std::min(a,-want); } t.v=std::max(u>all-26.?std::min(1.4,.15+(all-u)):3.2,t.v+a*dt); }
        t.s+=t.v*dt; t.roll+=t.v*dt;
        if(t.s>=all-.05) {
            t.s=0.; t.v=0.; t.out=false; t.rest=0.; ++t.rounds; const V q=InCart(1,0.,0.,.8).at; Tell(Say::Aankomst,q.x,q.y,q.z,1.,2);
            if(on==Train) { since=.6; stars|=4; cheer=2.4; goud+=rondje; if(rondje) { berg=std::min(1.,berg+rondje*.012); Tell(Say::Goud,q.x,q.y,q.z,double(rondje),1); if(g.words.on) g.words.Tell(Topic::Dorp,Bag().Byte(Heap).Byte(uint32_t(berg*200.)).bytes); } rondje=0; geraapt=0; }
        }
    }
    if(on!=Train) return;
    reik+=(std::clamp(c.steer,-1.,1.)-reik)*(1.-std::exp(-9.*dt));
    const double me=t.s-(place/2)*CartGap; const auto& l=Klompen();
    for(size_t i=0;i<l.size();i++) if(!(geraapt>>i&1u) && std::abs(l[i].s-me)<1.5 && reik*l[i].w>.45) { geraapt|=1u<<i; ++rondje; const Punt p=b.On(l[i].s); const V r=Kruis(p.up,p.ahead),at=Plus(Plus(p.at,r,l[i].w*1.25),p.up,1.2); Tell(Say::Goud,at.x,at.y,at.z,double(rondje),0); }
    if(t.out && t.v>11. && cheer<=0. && b.On(t.s).ahead.z<-.2) cheer=1.2;
    if(!t.out && t.rest>.4 && t.rest<2.1 && since>.7 && (c.go>.4 || c.brake>.4 || c.jump)) Drop(g);
}

void Dorp::Farm(Game& g,const Control& c,double dt)
{
    Molen& m=molen; Pose& me=g.fleet[size_t(Foot)];
    if(m.er) {
        // One clock for everybody: a mill that lags behind catches up without a jump.
        m.klok+=dt; if(g.words.on) { const double round=2.*PIE/Toer; double off=g.words.clock-m.klok; off-=round*std::floor(off/round+.5); m.klok+=on==Wiek?std::clamp(off,-.25*dt,.25*dt):std::clamp(off,-2.5*dt,2.5*dt); }
        if(on!=Wiek) {
            m.wil=std::max(0.,m.wil-dt);
            if(m.wil>0. && him.foot) {
                const V v=Voet(); if(std::hypot(him.x-v.x,him.y-v.y)>4.6) m.wil=0.;
                for(int k=0;k<Wieken && m.wil>0.;k++) {
                    const double a=WiekHoek(k); if(std::cos(a)>-.975) continue;
                    const V s=Schommel(k,0.).at; bool taken=false; for(const V& o:others) if(std::hypot(o.x-s.x,o.y-s.y)<1.3 && std::abs(o.z-s.z)<1.8) taken=true;
                    if(taken) { m.wil=std::max(m.wil,5.); continue; }
                    on=Wiek; since=0.; ++rides; m.wiek=k; m.wil=0.; m.zw=0.; m.dzw=.5; m.rond=0.; me.speed=me.vz=0.; g.airborne=false; g.sound=Cue::Switch; cheer=1.2; Tell(Say::Zwiep,s.x,s.y,s.z);
                }
            }
        } else {
            // It hangs from its pin like a pendulum: the round makes it sway, he makes it swing.
            m.dzw+=(-Zwaar/Hangt*std::sin(m.zw)-.55*m.dzw+1.9*std::clamp(c.steer,-1.,1.))*dt; m.zw=std::clamp(m.zw+m.dzw*dt,-.8,.8);
            const double was=m.rond; m.rond+=Toer*dt; const double top=std::cos(WiekHoek(m.wiek));
            if(top>.96 && cheer<=0. && since>4.) { const V s=Schommel(m.wiek,m.zw).at; cheer=1.6; Tell(Say::Juich,s.x,s.y,s.z); }
            if(was<2.*PIE && m.rond>=2.*PIE) stars|=32;
            if(c.jump && since>.6) Drop(g);
        }
    }
    if(!wakeFarm) return;
    // The hay.
    if(heeftHooi && g.active==Foot && on==None) {
        const double d=std::hypot(him.x-hooi.x,him.y-hooi.y);
        if(!g.airborne && viel<-3.2 && d<HooiWijd && him.z<hooi.z+HooiHoog+.4) { const double hard=-viel; me.vz=std::min(5.4,hard*.52); g.airborne=true; stars|=64; cheer=1.4; Tell(Say::Hooi,him.x,him.y,him.z,std::min(1.6,hard/6.)); }
        viel=g.airborne?me.vz:0.;
    }
    if(stal<0) return;
    // The piglets, in the axes of their pen: u across, w from the gate inwards (below zero).
    const Huis& h=Huizen()[size_t(stal)]; constexpr double U0=-6.1,U1=6.1,W0=-8.6,W1=-.45;
    const auto In=[&](double x,double y,double& u,double& w) { const double co=std::cos(h.yaw),si=std::sin(h.yaw),dx=x-h.x,dy=y-h.y; u=dx*si-dy*co; w=dx*co+dy*si; };
    double pu=0.,pw=0.,dicht=11.; bool somebody=false,jumps=false;
    const auto By=[&](double x,double y,double z,bool hop) { double u=0.,w=0.; In(x,y,u,w); const double far=std::max({U0-u,u-U1,W0-w,w-W1,0.}); if(far<dicht && std::abs(z-h.z)<3.) { dicht=far; pu=u; pw=w; somebody=true; jumps=hop; } };
    if(him.foot) By(him.x,him.y,him.z,him.z>h.z+.28);
    for(const V& o:others) By(o.x,o.y,o.z,o.z>h.z+.28);
    const bool inside=somebody && dicht<=0.;
    for(int i=0;i<Biggen;i++) {
        Zwijn& b=biggen[size_t(i)]; b.blij=std::max(0.,b.blij-dt*.6); b.wacht-=dt;
        if(inside) { const double a=i*2.*PIE/Biggen+.6*std::sin(clock*.23+i); b.doelU=pu+std::cos(a)*1.2; b.doelW=pw+std::sin(a)*1.2; }
        else if(somebody) { b.doelU=std::clamp(pu,U0+.2,U1-.2)+(std::clamp(pu,U0,U1)==pu?(i-2)*.72:0.); b.doelW=std::clamp(pw,W0+.2,W1-.05)+(std::clamp(pu,U0,U1)==pu?0.:(i-2)*.72); }
        else if(b.wacht<=0.) { b.wacht=Any(3.,8.); const double q=Any(0.,1.); if(q<.4) { b.doelU=1.6+Any(-1.6,1.6); b.doelW=-3.4+Any(-1.,1.); } else if(q<.6) { b.doelU=Any(-1.,1.2); b.doelW=-1.45; } else { b.doelU=Any(U0,U1); b.doelW=Any(W0,W1); } }
        b.doelU=std::clamp(b.doelU,U0,U1); b.doelW=std::clamp(b.doelW,W0,W1);
        const double du=b.doelU-b.u,dw=b.doelW-b.w,far=std::hypot(du,dw),want=far<.22?0.:somebody?(far>2.2?3.4:1.5):.8;
        b.v+=(want-b.v)*(1.-std::exp(-6.*dt));
        // Standing still it looks at who is there.
        const double face=far>.3?std::atan2(-du,dw):somebody?std::atan2(-(pu-b.u),pw-b.w):b.yaw; b.yaw=Rond(b.yaw+std::clamp(Rond(face-b.yaw),-7.*dt,7.*dt)+(b.blij>.35?dt*7.:0.));
        if(far>.02) { const double go=std::min(far,b.v*dt); b.u+=du/far*go; b.w+=dw/far*go; }
        for(int j=0;j<Biggen;j++) if(j!=i) { Zwijn& o=biggen[size_t(j)]; const double x=b.u-o.u,y=b.w-o.w,d=std::hypot(x,y); if(d<.62) { const double k=(.62-d)*.5*std::min(1.,8.*dt)/std::max(.05,d); b.u+=x*k; b.w+=y*k; } }
        // Round the house and the trough.
        const auto Out=[&](double x0,double x1,double y0,double y1) { if(b.u<=x0 || b.u>=x1 || b.w<=y0 || b.w>=y1) return; const double l=b.u-x0,r=x1-b.u,v=b.w-y0,n=y1-b.w,k=std::min({l,r,v,n}); if(k==n) b.w=y1; else if(k==r) b.u=x1; else if(k==l) b.u=x0; else b.w=y0; };
        Out(-6.2,-1.45,-8.7,-5.1); Out(-1.55,1.75,-1.25,-.1); b.u=std::clamp(b.u,U0,U1); b.w=std::clamp(b.w,W0,W1);
        if(b.hop<=0. && (b.tik-=dt)<=0.) {
            b.tik=Any(somebody?1.4:5.,somebody?4.5:14.); const V a=BigAt(i); Tell(Say::Knor,a.x,a.y,a.z,Any(.75,1.1),eersteBig+i); if(somebody && Any(0.,1.)<.5) { b.hop=.01; b.dhop=Any(1.3,2.1); }
        }
        if(jumps && somebody && b.hop<=0. && Any(0.,1.)<dt*9.) { b.hop=.01; b.dhop=Any(2.2,3.); }
        if(b.hop>0.) { b.dhop-=Zwaar*dt; b.hop=std::max(0.,b.hop+b.dhop*dt); }
        if(eersteBig>=0 && eersteBig+i<int(things.size())) things[size_t(eersteBig+i)].at=BigAt(i);
    }
}

// From the platform down the run-in, up the jump and far over the edge.
void Dorp::Zonnig(Game& g,const Control& c,double dt)
{
    // One clock for the little train, whoever looks: a game that lags behind catches up.
    const Stoomtijd was=Stoom(stoomklok); stoomklok+=dt; if(g.words.on) { const double off=g.words.clock-stoomklok; stoomklok+=std::abs(off)>30. && on!=Zomer?off:std::clamp(off,-.3*dt,(on==Zomer?.5:3.)*dt); }
    const Stoomtijd nu=Stoom(stoomklok); if(!wakeZon && on!=Zomer) return;
    const V schouw=[&]{ const Punt p=Rijtuig(0,stoomklok); return V{p.at.x+p.ahead.x*4.2,p.at.y+p.ahead.y*4.2,Ground+4.5}; }();
    if(fluit>=0) things[size_t(fluit)].at=schouw;
    if(was.staat && !nu.staat) Tell(Say::Stoomfluit,schouw.x,schouw.y,schouw.z,2.);
    if(on==Zomer) {
        if((c.horn || c.jump) && since>.4 && fluit>=0) { if(things[size_t(fluit)].clock<=0.) Touch(g,fluit,true); }
        if(nu.om-rondje_>OvaalLang()*.93 && !(stars&8192)) { stars|=8192; cheer=2.4; Tell(Say::Juich,him.x,him.y,him.z); }
    } else {
        // The engine never runs anybody over: whoever is on the rails is pushed aside, with a hop.
        Pose& me=g.fleet[size_t(g.active)]; const bool te=g.active==Foot; if(te?on==None && !g.Swimming():!g.airborne) if(me.z<Ground+3.6 && me.z>Ground-1. && nu.v>.4) for(int i=0;i<Rijtuigen;i++) {
            const Punt p=Rijtuig(i,stoomklok); const double dx=me.x-p.at.x,dy=me.y-p.at.y,langs=dx*p.ahead.x+dy*p.ahead.y,naast=dy*p.ahead.x-dx*p.ahead.y,ruim=te?1.80:2.9,half=(i?5.6:6.6)+(te?.4:2.);
            if(std::abs(langs)>half || std::abs(naast)>ruim) continue;
            const double kant=naast>=0.?1.:-1.,stap=std::min(ruim+.05-std::abs(naast),(te?9.:7.)*dt); me.x-=p.ahead.y*kant*stap; me.y+=p.ahead.x*kant*stap;
            if(te && !g.airborne && std::abs(naast)<1.4) { me.vz=3.6; g.airborne=true; Tell(Say::Zwiep,me.x,me.y,me.z); } if(!te) me.speed*=std::exp(-3.*dt);
            if(fluit>=0 && things[size_t(fluit)].clock<=0.) Touch(g,fluit,false);
            break;
        }
    }
    // The parade and its tune.
    Stoet& q=stoet; q.feest=std::max(0.,q.feest-dt); q.v=q.v<.04?0.:q.v*std::exp(-.24*dt); q.a=std::fmod(q.a+q.v*.40*dt,2.*PIE*64.);
    if(q.v>.14 && (q.noot-=dt)<=0.) { q.noot=.33/std::clamp(.55+.42*q.v,.6,1.9); Tell(Say::Klokspel,q.top.x,q.top.y,q.top.z-10.,double(q.toon++),q.feest>0.?1:0); }
    if(q.v<=.14 && q.noot<=0.) q.toon=0;
    // The clock strikes, and for every hour the parade goes round a little by itself.
    const int uur=int(std::floor(g.weather.hour+1.e-6))%24; if(q.uur>=0 && uur==(q.uur+1)%24) { q.slagen=(uur+11)%12+1; q.slag=.2; q.v=std::max(q.v,1.1); } q.uur=uur;
    if(q.slagen>0 && (q.slag-=dt)<=0.) { q.slag=1.35; --q.slagen; Tell(Say::Slag,q.top.x,q.top.y,q.top.z-9.); }
    // Sunflowers: when he lands from a jump between them, a small wave runs away from him.
    golf.t+=dt; const double bx=him.x-VillageX,by=him.y-VillageY; const bool tussen=him.foot && bx>10. && by>10. && std::hypot(bx,by)>38. && std::hypot(bx/RailX,by/RailY)<.84;
    if(tussen && sprong && !g.airborne && golf.t>.9) { golf={him.x,him.y,0.,.55}; Tell(Say::Ritsel,him.x,him.y,him.z+1.6,.6); } sprong=g.airborne;
}
double Dorp::Tonghoog(double u,double v) const
{
    // The rows of tong() in schat.py: outside at v=5, down its throat at -5.2.
    const double q=(v+5.2)/10.2; if(q<0. || q>1.) return -9.; const double half=q>.62?TongHalf*std::sqrt(std::max(0.,1.-std::pow((q-.62)/.38,2.6))):TongHalf-.25*(1.-q/.62); if(std::abs(u)>=half) return -9.;
    const double top=.52*std::pow(std::max(0.,std::sin(PIE*std::min(1.,.12+.92*q))),.6)*(q<.7?1.:(1.-(q-.7)*(q-.7)/.09)*.85+.15); return std::max(0.,top*std::pow(1.-u*u/(half*half),.225));
}
void Dorp::Schateiland(Game& g,double dt)
{
    lach+=dt; vondstTijd+=dt; schatfeest=std::max(0.,schatfeest-dt); if(!wakeSchat || !heeftSchedel) return;
    // Somebody comes in between the teeth: it laughs. Not every time, or it is no joke any more.
    const auto Binnen=[&](double x,double y,double z) { return std::abs(x-tong.x)<3.6 && y>tong.y+1.5 && y<tong.y+5.5 && z<Ground+3.; };
    bool in=him.foot && Binnen(him.x,him.y,him.z); for(const V& o:others) in=in || Binnen(o.x,o.y,o.z);
    if(in && !mondvol && lach>14.) { lach=0.; Tell(Say::Lach,tong.x,tong.y+4.,Ground+7.); } mondvol=in;
    if(schatfeest>0. && std::fmod(schatfeest,4.)<dt) { lach=0.; Tell(Say::Lach,tong.x,tong.y+4.,Ground+7.); }
    if(g.active!=Foot || on!=None) { valt=hoogst=0.; return; }
    Pose& me=g.fleet[size_t(Foot)]; if(g.airborne) hoogst=std::max(hoogst,me.z);
    // Through the hole in the crown, at a run or not: the draught of the cave takes him to the middle, so that he always comes down in the gold and never beside it.
    if(const double ox=schathoop.x-me.x,oy=schathoop.y-me.y;g.airborne && g.riding<0 && me.vz<0. && hoogst>schathoop.z+20. && me.z>schathoop.z+1. && me.z<schathoop.z+24.6 && std::hypot(ox,oy)<5.) {
        const double naar=1.-std::exp(-3.2*dt); me.speed*=std::exp(-6.*dt); me.x+=ox*naar; me.y+=oy*naar;
    }
    if(!g.airborne && valt<-2.2 && g.riding<0) {
        const double hard=-valt,u=me.x-tong.x,v=-(me.y-tong.y),ver=std::hypot(me.x-schathoop.x,me.y-schathoop.y);      // it looks north: along the tongue is -y
        if(const double t=Tonghoog(u,v);t>-1. && me.z<Ground+t+.5) {
            // Two on it at the same time throw each other higher.
            bool samen=false; for(const V& o:others) samen=samen || (std::abs(o.x-tong.x)<TongHalf+.3 && std::abs(o.y-tong.y)<5.4 && o.z<Ground+4.5);
            me.vz=std::min(samen?10.5:8.4,3.4+hard*(samen?.72:.60)); g.airborne=true; ++stuit; Tell(Say::Tong,me.x,me.y,me.z,std::min(2.,me.vz/6.)); if(stuit%4==0) { lach=0.; Tell(Say::Lach,tong.x,tong.y+4.,Ground+7.); } cheer=std::max(cheer,.8);
        } else if(ver<GoudWijd && me.z<schathoop.z+GoudHoog+.4 && hard>3.) {
            me.vz=std::min(5.2,hard*.34); g.airborne=true; Tell(Say::Munten,me.x,me.y,me.z,std::min(2.4,hard/7.)); cheer=1.4;
            if(hoogst>schathoop.z+20.) { stars|=1<<23; cheer=2.6; lach=0.; Tell(Say::Lach,tong.x,tong.y+4.,Ground+7.); } hoogst=me.z;
        }
    }
    valt=g.airborne?me.vz:0.; if(!g.airborne) hoogst=me.z;
}
// The laughing signs: where they stand follows from the roads, so that they move along when a road does.
static const struct { const char* weg; double langs; int heen; } Bordplek[]={{"ring",90.,1},{"pas",90.,1},{"pas",1320.,1},{"pas",1920.,-1},{"hoog",1120.,1},{"hoog",1920.,1},{"hoog",2720.,1},{"hoog",3150.,-1},{"goud-2",90.,1},{"goud-2",960.,1},{"goud-2",520.,-1},{"kust",90.,1},{"kust",890.,1},{"dorp",230.,1},{"dorp",670.,-1},{"raket",890.,1},{"race",540.,1},{"race",1340.,1},{"race",1890.,-1},{"zuid",120.,1},{"zuid",920.,1},{"kart",90.,1},{"kart",520.,-1},{"loch",90.,1},{"loch",1020.,1},{"reus-2",580.,1},{"reus-2",1410.,1},{"kaap",190.,1},{"kaap",620.,-1},{"vuur",120.,1},{"vuur",920.,1},{"vuur",1770.,1},{"heuvel",90.,1},{"heuvel",900.,1},{"rondweg",520.,1}};
// The lines from the driving seat to every sign, from sixty metres away until he is nearly there. No tree may take root on them.
const std::vector<Zicht>& dorp::Bordzicht()
{
    static const std::vector<Zicht> all=[] { std::vector<Zicht> l;
        for(const auto& w:Bordplek) for(const auto& r:CountryRoads()) if(!std::strcmp(r.id,w.weg)) {
            double yaw=0.; const Waypoint p=RoadAt(r,w.langs,&yaw); const double go=w.heen>0?yaw:yaw+PIE,off=r.half+1.9,sx=p.x-std::sin(go)*off,sy=p.y+std::cos(go)*off;
            for(double ver=12.;ver<=60.;ver+=8.) {
                const double s=w.langs-w.heen*ver; if(s<0. || s>RoadLength(r)) break;
                double hier=0.; const Waypoint q=RoadAt(r,s,&hier); if(w.heen<0) hier+=PIE; l.push_back({q.x-std::sin(hier)*r.half*.45,q.y+std::cos(hier)*r.half*.45,sx,sy});
            }
            break;
        }
        return l; }();
    return all;
}
void Dorp::Bordjes(Game& g,double dt)
{
    if(borden.empty()) for(const auto& w:Bordplek) for(const auto& r:CountryRoads()) if(!std::strcmp(r.id,w.weg)) {
        Bord b; double yaw=0.; const Waypoint p=RoadAt(r,w.langs,&yaw); const double go=w.heen>0?yaw:yaw+PIE,off=r.half+1.9;
        b.at={p.x-std::sin(go)*off,p.y+std::cos(go)*off,0.}; b.at.z=Terrain(b.at.x,b.at.y); b.yaw=go+PIE; b.er=std::abs(b.at.z-p.z)<.7 && !RailKeep(b.at.x,b.at.y); borden.push_back(b); break;
    }
    const Pose& me=g.Player(); const bool voet=g.active==Foot;
    for(size_t i=0;i<borden.size();i++) {
        Bord& b=borden[i]; if(!b.er) continue; b.laatst+=dt; int hoe=0;
        for(float& s:b.stil) s=std::max(0.f,s-float(dt));
        const auto Langs=[&](int wie,double x,double y,double z,double vx,double vy,bool te_voet,double wijd) {
            const double dx=x-b.at.x,dy=y-b.at.y,ver=std::hypot(dx,dy); if(ver>60. || std::abs(z-b.at.z)>7.) return;
            const double v=std::hypot(vx,vy)*(te_voet?2.6:1.); const bool voor=dx*std::cos(b.yaw)+dy*std::sin(b.yaw)>-4.;
            if(voor && ver<(te_voet?16.:60.)) {
                const int h=v>21.?3:v>11.5?2:v>1. || ver<16.?1:0; hoe=std::max(hoe,h);
                float& stil=b.stil[size_t(std::clamp(wie+1,0,8))];
                if(h>0 && v>1. && ver<(te_voet?5.:13.) && stil<=0.f) {
                    stil=5.f; const bool samen=b.wie!=wie && b.wie>-2 && b.laatst<5.; b.wie=wie; b.laatst=0.; if(samen) hoe=3;
                    if(samen || h==3) b.toer=samen?6.*PIE:4.*PIE;
                    Tell(samen?Say::Samenlach:Say::Bordlach,b.at.x,b.at.y,b.at.z+Bordhoog,double(h),int(i)); if(wie<0) cheer=std::max(cheer,.35*h);
                }
            }
            // Against the post: it bends along with him and swings back.
            if(ver<wijd+.25 && std::abs(z-b.at.z)<2.2 && v>.6) { if(b.buig<.15) Tell(Say::Boing,b.at.x,b.at.y,b.at.z+1.,std::min(1.6,.5+v/20.),int(i)); if(b.buig<.4) b.kant=std::atan2(vy,vx); b.buig=std::min(1.35,b.buig+dt*(3.+v*.6)); b.vbuig=std::max(b.vbuig,0.); }
        };
        Langs(-1,me.x,me.y,me.z,me.speed*std::cos(me.yaw),me.speed*std::sin(me.yaw),voet,voet?.35:g.Ride().width*.5);
        for(size_t k=0;k<g.company.all.size();k++) { const auto& f=g.company.all[k]; if(f.here) Langs(int(k),f.x,f.y,f.z,f.vx,f.vy,!f.rides,f.width); }
        if(hoe>=b.hoe) { b.hoe=hoe; b.na=1.8; } else if((b.na-=dt)<=0.) { b.hoe=hoe; b.na=.4; }
        b.toer*=std::exp(-1.7*dt); if(b.toer<.01) b.toer=0.;
        if(b.buig!=0. || b.vbuig!=0.) { b.vbuig+=(-70.*b.buig-2.6*b.vbuig)*dt; b.buig+=b.vbuig*dt; if(std::abs(b.buig)<.002 && std::abs(b.vbuig)<.02) b.buig=b.vbuig=0.; }
    }
}
// Beside a pump: `keer` is 1 while a friend's car stands there, 2 for his own, 3 when it is full; 0 as soon as it has left.
void Dorp::Tanken(Game& g)
{
    const Pose& p=g.Player();
    const bool rijdt=g.active!=Foot && g.Ride().kind==island::Kind::Car && !g.airborne;
    // Anywhere under the roof is good: the nearest pump serves him, and goes on serving him while he creeps along.
    int dicht=-1; double ver=7.;
    if(rijdt) for(size_t i=0;i<things.size();i++) { const Thing& t=things[i]; if(t.kind!=Kind::Tank || std::abs(p.z-t.at.z)>2.) continue; const double d=std::hypot(p.x-t.at.x,p.y-t.at.y); if(t.keer>=2 && d<8.) { dicht=int(i); break; } if(d<ver) { ver=d; dicht=int(i); } }
    for(size_t i=0;i<things.size();i++) {
        Thing& t=things[i]; if(t.kind!=Kind::Tank) continue;
        const bool hier=int(i)==dicht;
        if(!hier) { if(t.keer>=2) { t.keer=0; if(t.clock>Napret) t.clock=Napret; } if(t.keer==1 && t.clock<=0.) t.keer=0; continue; }
        if(t.keer==0 && t.clock<=0. && std::abs(p.speed)<1.2) { t.keer=2; Touch(g,int(i),true); }
    }
}
void Dorp::Vuurberg(Game& g,double dt)
{
    uitbarsting+=dt; if(!wakeVuur) { los=false; return; }
    Pose& me=g.fleet[size_t(Foot)]; const bool voet=g.active==Foot && on==None && g.riding<0;
    // The geyser takes along whoever stands in it, as high as a house; an umbrella brings him down.
    if(voet && Spuiten() && std::hypot(me.x-pijp.x,me.y-pijp.y)<Pijpwijd+(me.z>pijp.z+1.5?.9:0.) && me.z>pijp.z-1.6 && me.z<pijp.z+13.) {
        if(!g.airborne || me.vz<4.) { if(plof<=0.) { plof=1.; stars|=1<<26; cheer=2.4; Tell(Say::Zwiep,me.x,me.y,me.z); } }
        g.airborne=true; me.vz=std::max(me.vz,me.z<pijp.z+7.?12.:me.vz+30.*dt); me.speed*=std::exp(-3.*dt); nat=6.;
    }
    plof=std::max(0.,plof-dt);
    // The needle: a landing near it.
    if(voet && beving>=0 && los && !g.airborne) { const Thing& t=things[size_t(beving)]; if(std::hypot(me.x-t.at.x,me.y-t.at.y)<4.2 && std::abs(me.z-t.at.z)<1. && Kan(t)) Touch(g,beving,true); }
    los=voet && g.airborne;
}
void Dorp::Spring(Game& g,double dt)
{
    Vlucht& q=vlucht; const Pose& p=g.Player(); const bool rijdt=g.active!=Foot && g.Ride().kind==island::Kind::Car;
    q.brandt=std::max(0.,q.brandt-dt); q.juich=std::max(0.,q.juich-dt); if(q.brandt<=0. && !q.vliegt) q.lampen=0;
    const double dx=p.x-SummitX,dy=p.y-SummitY; const bool baan=rijdt && std::abs(dy)<7. && dx>-54. && dx<-14. && p.z>SummitTop+1. && std::cos(p.yaw)>.6 && p.speed>4.;
    if(baan && !q.aanloop) { q.aanloop=true; q.juich=5.; Tell(Say::Aanloop,p.x,p.y,p.z); }
    if(!rijdt || dx<-60. || std::abs(dy)>30. || dx>90.) q.aanloop=false;
    // Whoever comes up the way beside the run-in with full gas is slowed down on the platform, instead of sailing over its rail down the mountain.
    if(rijdt && dx<-46. && dx>-72. && dy>12.8 && dy<24.2 && p.z>SummitTop+8. && std::cos(p.yaw)<-.3) { Pose& me=g.fleet[size_t(g.active)]; const double most=2.5+std::sqrt(std::max(0.,2.*22.*(dx+66.))); if(me.speed>most) me.speed=most; if(g.airborne) me.vz=std::min(me.vz,3.); }
    const auto Deel=[&](int n) { if(g.words.on) g.words.Tell(Topic::Dorp,Bag().Byte(Flies).Byte(uint32_t(n)).bytes); };
    if(!q.vliegt) {
        if(rijdt && g.airborne && dx>66. && dx<100. && std::abs(dy)<11. && p.z>SummitTop+21. && p.speed>4.) { q.vliegt=true; q.ver=q.grond=0.; q.honderd=0; }
        return;
    }
    q.ver=std::max(q.ver,std::hypot(dx-70.,dy)); q.brandt=25.;
    if(const int n=std::min(Lampen,int(q.ver/100.));n>q.honderd) { q.honderd=n; q.lampen=std::max(q.lampen,n); q.juich=3.; cheer=1.2; Tell(Say::Honderd,p.x,p.y,p.z,double(n)); Deel(n); if(n>=3) stars|=1024; }
    q.grond=g.airborne?0.:q.grond+dt;
    if(q.grond>.12 || !rijdt) { q.vliegt=false; q.verst=std::max(q.verst,q.ver); q.juich=6.; if(rijdt) { cheer=1.6; Tell(Say::Geland,p.x,p.y,p.z,double(q.honderd)); Deel(q.honderd|128); } }
}

void Dorp::Step(Game& g,const Control& c,double dt)
{
    if(!ready) Lay();
    clock+=dt; since+=dt; cheer=std::max(0.,cheer-dt); nat=std::max(0.,nat-dt);
    const Pose& p=g.Player(); him={p.x,p.y,p.z,g.active==Foot && on==None};
    if((sight-=dt)<=0.) {
        sight=.1; others.clear(); for(const auto& f:g.company.all) if(f.here) others.push_back({f.x,f.y,f.z});
        const auto Close=[&](double x,double y,double r) { if(std::hypot(him.x-x,him.y-y)<r) return true; for(const V& o:others) if(std::hypot(o.x-x,o.y-y)<r) return true; return false; };
        wakeWinter=Close(-1000.,-2380.,900.); wakeGold=Close(WestX,WestY,700.); wakeFarm=Close(FarmX+40.,FarmY+70.,260.); wakeSea=Close(BeachX,BeachY,320.); wakeZon=Close(VillageX,VillageY,300.); wakeSchat=Close(TreasureX,TreasureY,300.); wakeVuur=Close(VolcanoX+130.,VolcanoY-60.,420.);
    }
    if(g.words.on) Hear(g); else for(Ander& a:anderen) a=Ander();
    if(wakeWinter || on==Cabin) Cable(g,c,dt);
    if(on==Sledge || on==Behind) Glide(g,c,dt);
    if(wakeGold || on==Train) Roll(g,c,dt);
    Farm(g,c,dt); Zonnig(g,c,dt); Schateiland(g,dt); Vuurberg(g,dt); Tanken(g); Bordjes(g,dt);
    if(wakeWinter || vlucht.vliegt || vlucht.brandt>0.) Spring(g,dt);
    // Two who got on in the same moment sit in each other: whoever comes later in the row moves up.
    if(on!=None && on!=Sledge && on!=Behind && since>.25 && since<2. && !g.words.Leads()) {
        const Seat q=Sits(); bool same=false; for(const V& o:others) if(std::hypot(o.x-q.x,o.y-q.y)<(on==Wiek?1.2:.42) && std::abs(o.z+.46-q.z)<.9) same=true;
        if(same && on==Cabin) bench=1-bench;
        else if(same && on==Train) place=(place+1)%Seats;
        else if(same && on==Zomer) zetel=(zetel+1)%Banken;
        else if(same && on==Wiek) { const V v=Voet(); Pose& me=g.fleet[size_t(Foot)]; on=None; molen.wiek=-1; molen.wil=6.; me.x=v.x; me.y=v.y; me.z=Terrain(v.x,v.y); me.speed=me.vz=0.; }
    }
    if(on!=None) {
        const Seat q=Sits(); Pose& me=g.fleet[size_t(Foot)]; me.x=q.x; me.y=q.y; me.z=q.z-.46; me.yaw=std::atan2(q.fy,q.fx); me.pitch=me.bank=me.speed=me.vz=0.; g.airborne=false;
    }
    // The things that answer.
    thing=-1; double near=1.e9;
    for(size_t i=0;i<things.size();i++) {
        Thing& t=things[i]; const double d=std::hypot(him.x-t.at.x,him.y-t.at.y);
        if(him.foot && d<t.reach && std::abs(him.z-t.at.z)<(t.kind==Kind::Kerkklok?3.:2.6) && Kan(t) && d<near) { near=d; thing=int(i); }
        const double klok=t.clock; t.clock=std::max(0.,t.clock-dt);
        if(t.kind==Kind::Friet) for(double hap:{2.1,1.4,.7}) if(klok>hap && t.clock<=hap) Tell(Say::Hap,t.at.x,t.at.y,t.at.z+1.2);
        if(t.kind==Kind::Wiel && t.eerst==int(i) && t.v>0.) {
            // All four are on: down from the jacks, the engine roars; then the next car stands there with worn tyres.
            const double was=t.v; t.v-=dt;
            if(was>Rijdt && t.v<=Rijdt) { const double tijd=clock-t.a; Tell(Say::Klaar,t.at.x,t.at.y,t.at.z,tijd<snelst?2.:1.,int(i)); snelst=std::min(snelst,tijd); }
            if(t.v<=0.) { t.v=0.; for(size_t k=0;k<4;k++) { things[i+k].count=0; things[i+k].clock=.5; } }
        }
        switch(t.kind) {
        case Kind::Hijs: {
            const double was=t.a; t.a=Naar(t.a,t.v,(t.v<t.a?.12:.30)*dt);
            if(was<1. && t.a>=1.) { t.clock=14.; Tell(Say::Wappert,t.at.x,t.at.y,t.at.z,1.,int(i)); if(std::hypot(him.x-t.at.x,him.y-t.at.y)<6.) { stars|=512; cheer=2.4; } }
            break; }
        case Kind::Ster: { t.a=Naar(t.a,t.v,.42*dt); if(klok>.8 && t.clock<=.8) Tell(Say::Ster,t.at.x,t.at.y,t.at.z,double(t.count),int(i)); break; }
        case Kind::Emmer:
            if(t.clock<=0.) {
                if(!wakeSea) break;
                const double was=t.v; t.v=std::min(1.,t.v+dt/Vult); t.a=Naar(t.a,0.,dt);
                if(was<.86 && t.v>=.86) Tell(Say::Klokje,emmer.x,emmer.y,emmer.z);
                if(t.v>=1. && g.words.Leads()) { Touch(g,int(i),false); if(g.words.on) g.words.Tell(Topic::Dorp,Bag().Byte(Touched).Byte(uint32_t(i)).bytes); }
                break;
            }
            t.a=Naar(t.a,t.clock>1.3?2.15:0.,(t.clock>1.3?3.6:1.9)*dt);
            if(klok>2.9 && t.clock<=2.9) {
                Tell(Say::Plets,emmer.x,emmer.y,t.at.z,t.v,int(i));
                if(him.foot && std::hypot(him.x-emmer.x,him.y-emmer.y)<Onder && him.z<emmer.z) { nat=9.; cheer=2.4; stars|=2048; }
            }
            if(t.clock<2.9) t.v=std::max(0.,t.v-.8*dt);
            break;
        case Kind::Kerkklok: { const double was=t.a; t.v+=(-7.5*std::sin(t.a)-.10*t.v)*dt; t.a+=t.v*dt; if((was<0.)!=(t.a<0.) && std::abs(t.v)>.55) Tell(Say::Kerkklok,t.at.x,t.at.y,t.at.z+11.,std::min(1.,std::abs(t.v)/2.4),int(i)); break; }
        case Kind::Deur: {
            // Whoever walks through pushes them open, whichever side he comes from; behind him they swing to and fro.
            const double co=std::cos(t.yaw),si=std::sin(t.yaw); double push=0.;
            const auto By=[&](double x,double y,double z) { const double f=(x-t.at.x)*co+(y-t.at.y)*si,s=(x-t.at.x)*si-(y-t.at.y)*co; if(std::abs(s)<1.1 && std::abs(f)<.95 && std::abs(z-t.at.z)<2.) push=f>0.?-(.95-f):.95+f; };
            if(him.foot) By(him.x,him.y,him.z);
            for(const V& o:others) By(o.x,o.y,o.z);
            if(push!=0. && std::abs(t.a)<.12 && std::abs(t.v)<.4) Tell(Say::Klap,t.at.x,t.at.y,t.at.z,1.,int(i));
            t.v+=((push==0.?0.:push>0.?1.35:-1.35)*(push!=0.?60.:0.)-(push!=0.?60.:16.)*t.a-(push!=0.?11.:1.5)*t.v)*dt; t.a=std::clamp(t.a+t.v*dt,-1.7,1.7); break; }
        case Kind::Aambeeld: if(t.clock>0. && t.a==0. && t.clock<.24) { t.a=1.; Tell(Say::Hamer,t.at.x,t.at.y,t.at.z,1.+.1*(t.count%6),int(i)); } if(t.clock<=0.) t.a=0.; break;
        case Kind::Goudpan: if(t.clock>0. && t.clock<=dt*1.01) { berg=std::min(1.,berg+.004); Tell(Say::Goud,t.at.x,t.at.y,t.at.z+.8,1.,0); if(near<2.5) cheer=1.2; } break;
        case Kind::Melk: if(t.v>0.) { t.v-=dt; if(t.v<=0.) t.v=0.; } t.a=Naar(t.a,t.v>0.?1.:t.count/9.,dt*(t.v>0. || t.count?.6:1.6)); break;
        case Kind::Beving: t.a*=std::exp(-(t.v>.5?.55:1.1)*dt); if(t.clock<=0.) t.v=std::max(0.,t.v-.045*dt); break;
        case Kind::Geiser: if(klok>.6+Spuit && t.clock<=.6+Spuit) Tell(Say::Geiser,pijp.x,pijp.y,pijp.z,1.,int(i)); break;
        case Kind::Tank: {
            const int glug=int(klok/.32); if(t.clock>Napret && int(t.clock/.32)!=glug) Tell(Say::Tank,t.at.x,t.at.y,t.at.z,1.-(t.clock-Napret)/Vultank,int(i));
            if(klok>Napret && t.clock<=Napret && t.keer) { Tell(Say::Getankt,t.at.x,t.at.y,t.at.z,1.,t.keer==2?1:0); if(t.keer==2) { cheer=2.; stars|=1<<27; } t.keer=3; }
            break; }
        case Kind::Kist: t.a=Naar(t.a,t.clock>1.1?1.:0.,(t.clock>1.1?2.6:1.5)*dt); break;
        case Kind::Slinger: t.a=std::fmod(t.a+t.v*dt,2.*PIE); t.v*=std::exp(-1.5*dt); break;
        case Kind::Perronbel: { t.v+=(-60.*t.a-1.6*t.v)*dt; t.a=std::clamp(t.a+t.v*dt,-.9,.9); if(klok>1.7 && t.clock<=1.7 && fluit>=0) { const V& f=things[size_t(fluit)].at; Tell(Say::Stoomfluit,f.x,f.y,f.z,1.); } break; }
        case Kind::Pomp: t.v=std::max(0.,t.v-dt*(.8+.5*t.v)); t.a=std::clamp(t.a+(t.v*.34-t.a)*(1.-std::exp(-1.4*dt)),0.,1.); break;
        default: break;
        }
    }
    // What the others must see of him, and, from the one who leads, of the cabins and the train.
    if(g.words.on && (shown-=dt)<=0.) {
        shown=.05; const bool rides_=on==Sledge || on==Behind, leads=g.words.Leads();
        Bag b; b.Byte((on==Sledge?1u:0u)|(on==Behind?2u:0u)|(rides_ && slee.baan?4u:0u)|(leads?8u:0u)|(on==Behind?uint32_t(bij&7)<<4:0u)).Fix(rides_?slee.s:0.,.02,3).Fix(slee.w,.002,2).Fix(slee.hop,.002,2).Fix(slee.v*.1,.002,2);
        if(leads) b.Fix(lift.s,.02,3).Fix(lift.v,.01,2).Fix(trein.s,.02,2).Fix(trein.v,.01,2).Byte(uint32_t(lift.way+1)|(trein.out?4u:0u));
        if(rides_ || leads || on==Cabin) g.words.Show(Topic::Dorp,b.bytes);
    }
}

double Dorp::Floor(double x,double y,double z,double f) const
{
    if(heeftHooi) if(const double d=std::hypot(x-hooi.x,y-hooi.y)/HooiWijd;d<1.) { const double own=hooi.z+HooiHoog*(1.-d*d)*(1.-.35*d*d); if(own<z+.55 && own>f) f=own; }
    if(heeftSchedel && z<Ground+4. && std::abs(x-tong.x)<6. && y>tong.y-6. && y<tong.y+24.) {
        if(const double d=std::hypot(x-schathoop.x,y-schathoop.y)/GoudWijd;d<1.) { const double own=schathoop.z+GoudHoog*(1.-d*d)*(1.-.35*d*d); if(own<z+.55 && own>f) f=own; }
        if(const double t=Tonghoog(x-tong.x,-(y-tong.y));t>-1.) { const double own=Ground+t; if(own<z+.55 && own>f) f=own; }
    }
    // The gutter carries him where it is a bridge and where it lies on the snow; there a bank goes up to its edge.
    constexpr double Edge=1.5302,High=.9593;       // Goot*sin(Rand), Goot*(1-cos(Rand))
    for(int baan=0;baan<Sleebanen;baan++) {
        double aside=0.; const Baan& b=dorp::Slee(baan); const double s=b.Near(x,y,z,Edge+Stut*Helling*1.7,5.,&aside); if(s<0.) continue;
        const double a=std::abs(aside),h=b.At(s).z;
        if(a<Edge) { const double own=h+Goot-std::sqrt(Goot*Goot-a*a); if(own<z+.55 && own>f) f=own; return f; }
        const V p=b.At(s); if(h-Terrain(p.x,p.y)>=Stut) return f;
        const double bank=h+High-(a-Edge)/Helling; if(bank<z+.55 && bank>f) f=bank;
        return f;
    }
    return f;
}

bool Dorp::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(on!=None) return false;
    if(from) {
        if(!Solid(x,y,z,radius,tall)) return false;
        if(!Solid(from->x,from->y,z,radius,tall)) return true;
        for(double part:{.75,.5,.25,.05}) if(Solid(x,y,z,radius*part,tall) && !Solid(from->x,from->y,z,radius*part,tall)) return true;
        return false;
    }
    // The carts and the cabins, where they stand or go by; the little train while it stands.
    if(wakeZon && z<Ground+3.8 && Stoom(stoomklok).staat) for(int k=0;k<Rijtuigen;k++) { const Punt q=Rijtuig(k,stoomklok); const double dx=x-q.at.x,dy=y-q.at.y; if(std::abs(dx*q.ahead.x+dy*q.ahead.y)<(k?5.5:6.5)+radius && std::abs(dy*q.ahead.x-dx*q.ahead.y)<1.42+radius) return true; }
    if(wakeGold) for(int k=0;k<Carts;k++) { const V q=InCart(k,0.,0.,0.).at; if(std::hypot(x-q.x,y-q.y)<radius+.72 && z<q.z+1.1 && z+tall>q.z) return true; }
    if(wakeWinter) for(int k=0;k<2;k++) { const V q=InCabin(k,0.,0.,0.).at; if(std::abs(z-q.z)<2.4 && std::hypot(x-q.x,y-q.y)<radius+1.3) return true; }
    // On the bridges a rope along both sides keeps him in the gutter.
    for(int baan=0;baan<Sleebanen;baan++) {
        double aside=0.; const Baan& b=dorp::Slee(baan); const double s=b.Near(x,y,z,2.2+radius,3.,&aside); if(s<(baan?8.:0.)) continue;      // the run of ash begins at a deck: open there
        const V p=b.At(s); return p.z-Terrain(p.x,p.y)>=Stut && z>p.z-1.2 && z<p.z+2.1 && std::abs(aside)>1.36 && std::abs(aside)<1.72+radius*.5;
    }
    return false;
}

// ---------------------------------------------------------------- the picture
void DorpView::Step(const Game& g,const Dorp& d,double dx,double dy,double dt,bool fresh)
{
    if(!d.Busy()) return;
    const Dorp::Seat s=d.Sits(); const int now=d.on==Dorp::Cabin?0:d.on==Dorp::Train?2:d.on==Dorp::Wiek?3:d.on==Dorp::Zomer?4:1; const double speed=now==3?0.:now==4?Stoom(d.stoomklok).v:now==1?d.slee.v:now==2?d.trein.v:d.lift.v;
    double heading=std::atan2(s.fy,s.fx); const double slope=std::asin(std::clamp(s.fz,-1.,1.));
    if(now==0) { const Punt p=OnRope(d.CabinAt(d.cabin),1); const double up=std::atan2(p.ahead.y,p.ahead.x); heading=Rond(up+PIE*(d.cabin==0?-.24:.24)+(d.lift.s<0.?0.:0.)); }       // out over the valley, past the other cabin
    if(now==3) { const double fx=std::cos(d.molen.yaw),fy=std::sin(d.molen.yaw); heading=std::atan2(-fy*.36+fx*.93,-fx*.36-fy*.93); }      // from beside him, just in front of the sails: he goes round with the whole land behind him
    if(dx!=0. || dy!=0.) still=0.; else still+=dt;
    if(fresh) { lookX=lookY=0.; still=9.; way=heading; tip=slope; mode=now; back=now==0?7.5:now==3?7.4:now==4?11.5:now==1?4.6:5.4; rise=now==0?1.6:now==4?3.2:1.7; }
    lookX=now==3?std::clamp(lookX+dx,-.12,2.4):std::clamp(lookX+dx,-3.1,3.1); lookY=std::clamp(lookY+dy,-1.1,.7);
    if(still>(now==0 || now==3?7.:now==4?5.:1.6)) { const double k=1.-std::exp(-dt*1.8*Zacht((still-1.6)/1.2)); lookX-=lookX*k; lookY-=lookY*k; }
    way=Rond(way+Rond(heading-way)*(1.-std::exp(-dt*(now==0?.8:now==4?1.6:4.2)))); tip+=(slope-tip)*(1.-std::exp(-dt*3.));
    const double wantBack=now==0?7.5:now==3?7.4:now==4?11.5:now==1?4.4+.05*speed:5.2+.04*speed; back+=(wantBack-back)*(1.-std::exp(-dt*1.6));
    const double a=way+lookX,t=std::clamp((now==0 || now==3?-.10:now==4?-.17:tip*.75-.16)+lookY,-1.25,.75),c=std::cos(t),sn=std::sin(t);
    const double mx=s.x,my=s.y,mz=s.z+(now==0?.9:.75);
    double b=back; // never into the ground
    for(int i=0;i<10;i++) { const double x1=mx-std::cos(a)*c*b,y1=my-std::sin(a)*c*b,z1=mz-sn*b+rise*.35,under=std::max(Terrain(x1,y1),-1.); if(z1>under+.7) break; b*=.86; }
    x=mx-std::cos(a)*c*b; y=my-std::sin(a)*c*b; z=mz-sn*b+rise*.35; z=std::max(z,Terrain(x,y)+.6);
    yaw=a; pitch=t; fov=now==0?72.:now==3?74.:now==4?70.:68.+std::min(14.,speed*.5); (void)g;
    // In the gallery the picture is taken from the rails behind him, so that it never looks out through the rock.
    if(now==2) if(const double in=Zacht((d.trein.s-RotsVan+14.)/12.)*Zacht((RotsTot+22.-d.trein.s)/12.);in>0.) {
        const Baan& l=Mijn(); const double me_=d.trein.s-(d.place/2)*Dorp::CartGap-(d.place%2?.45:-.38); const Punt o=l.On(me_-3.9); const V e=Plus(o.at,o.up,2.05),v=Plus(l.At(me_+4.),V{0.,0.,1.},1.35);
        const double y1=std::atan2(v.y-e.y,v.x-e.x)+lookX*.55,p1=std::atan2(v.z-e.z,std::hypot(v.x-e.x,v.y-e.y))+lookY*.5;
        x+=(e.x-x)*in; y+=(e.y-y)*in; z+=(e.z-z)*in; yaw=Rond(yaw+Rond(y1-yaw)*in); pitch+=(p1-pitch)*in; fov+=(82.-fov)*in;
    }
}
}
