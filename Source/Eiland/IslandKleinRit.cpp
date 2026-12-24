#include "IslandSim.h"
#include "IslandKleinIn.h"
#include <algorithm>
#include <cmath>

// His toy car and the great course through his own house, threads of wool to slide along, a yo-yo that pulls him up. All of it for a boy of eight
// centimetres. See IslandKleinIn.h. The course is laid by Tools/klein/baan.py.
namespace island
{
namespace klein
{
namespace
{
#include "IslandKleinBaan.inl"
#include "IslandKleinRuim.inl"
constexpr double Rondje=2.*3.14159265358979323846;
P3 Som(const P3& a,const P3& b,double k=1.) { return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k}; }
double Dot1(const P3& a,const P3& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
P3 Kruis1(const P3& a,const P3& b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
P3 Eenheid(const P3& a) { const double l=std::sqrt(std::max(1.e-18,Dot1(a,a))); return {a.x/l,a.y/l,a.z/l}; }
double Weg1(const P3& a,const P3& b) { return std::hypot(std::hypot(a.x-b.x,a.y-b.y),a.z-b.z); }
P3 Rij(int i) { const int n=BaanN; const float* p=BaanP[((i%n)+n)%n]; return {HomeX+double(p[0]),HomeY+double(p[1]),HomeZ+double(p[2])}; }
P3 Boven(int i) { const int n=BaanN; const float* p=BaanP[((i%n)+n)%n]; return {double(p[3]),double(p[4]),double(p[5])}; }
double Rond1(double s,double lang) { s=std::fmod(s,lang); return s<0.?s+lang:s; }
constexpr double Zwaar1=1.75;                              // how hard a toy car falls, m/s2: as heavy as a real one seems from that near
}

const Baan1& Huisbaan() { static const Baan1 b{BaanN,BaanStap}; return b; }
double Zijruimte(double s,double w) { const uint8_t v=BaanRuim[w<0.?0:1][int(Rond1(s,Huisbaan().Long())/BaanStap+.5)%BaanN]; return v==255?9.:v*.002; }
const std::vector<Snoepje>& Snoepjes() { static const std::vector<Snoepje> all=[] { std::vector<Snoepje> v; for(const auto& q:BaanSuiker) v.push_back({double(q[0]),double(q[1])}); return v; }(); return all; }

Baanpunt Baan1::On(double s) const
{
    const double at=Rond1(s,Long())/stap; const int i=int(at); const double u=at-i;
    const P3 a=Rij(i-1),b=Rij(i),c=Rij(i+1),d=Rij(i+2); Baanpunt q;
    const auto mix=[&](double p0,double p1,double p2,double p3) { return p1+.5*u*(p2-p0+u*(2.*p0-5.*p1+4.*p2-p3+u*(3.*(p1-p2)+p3-p0))); };
    const auto way=[&](double p0,double p1,double p2,double p3) { return .5*(p2-p0)+u*(2.*p0-5.*p1+4.*p2-p3)+1.5*u*u*(3.*(p1-p2)+p3-p0); };
    q.at={mix(a.x,b.x,c.x,d.x),mix(a.y,b.y,c.y,d.y),mix(a.z,b.z,c.z,d.z)}; q.ahead=Eenheid({way(a.x,b.x,c.x,d.x),way(a.y,b.y,c.y,d.y),way(a.z,b.z,c.z,d.z)});
    const P3 ub=Boven(i),uc=Boven(i+1); P3 up{ub.x+(uc.x-ub.x)*u,ub.y+(uc.y-ub.y)*u,ub.z+(uc.z-ub.z)*u}; up=Som(up,q.ahead,-Dot1(up,q.ahead)); q.up=Eenheid(up);
    const int n1=((i%n)+n)%n; q.half=double(BaanP[n1][6]); q.soort=BaanS[n1]; q.bocht=double(BaanP[n1][7]); return q;
}

double Baan1::Near(const P3& p,double reach,double* aside,double* above) const
{
    // A box round every sixteenth part keeps this cheap: a car that drives about on the floor asks it all the time.
    static const std::vector<std::array<double,6>> boxes=[&] { std::vector<std::array<double,6>> v; for(int k=0;k<n;k+=16) { std::array<double,6> b{1e9,1e9,1e9,-1e9,-1e9,-1e9}; for(int i=k;i<=std::min(n,k+16);i++) { const P3 q=Rij(i); b={std::min(b[0],q.x),std::min(b[1],q.y),std::min(b[2],q.z),std::max(b[3],q.x),std::max(b[4],q.y),std::max(b[5],q.z)}; } v.push_back(b); } return v; }();
    double best=reach,s=-1.;
    for(size_t k=0;k<boxes.size();k++) {
        const auto& b=boxes[k]; if(p.x<b[0]-best || p.y<b[1]-best || p.z<b[2]-best || p.x>b[3]+best || p.y>b[4]+best || p.z>b[5]+best) continue;
        for(int i=int(k)*16;i<std::min(n,int(k)*16+16);i++) {
            const P3 a=Rij(i),c=Rij(i+1),d{c.x-a.x,c.y-a.y,c.z-a.z},r{p.x-a.x,p.y-a.y,p.z-a.z}; const double u=std::clamp(Dot1(r,d)/std::max(1e-12,Dot1(d,d)),0.,1.),f=Weg1(p,Som(a,d,u)); if(f<best) { best=f; s=(i+u)*stap; }
        }
    }
    if(s<0.) return s;
    const Baanpunt q=On(s); const P3 right=Kruis1(q.up,q.ahead),r{p.x-q.at.x,p.y-q.at.y,p.z-q.at.z}; if(aside) *aside=Dot1(r,right); if(above) *above=Dot1(r,q.up); return s;
}

double Lijn1::Long() const { double l=0.; for(size_t i=1;i<p.size();i++) l+=Weg1(p[i-1],p[i]); return l; }
P3 Lijn1::On(double s,P3* ahead) const
{
    for(size_t i=1;i<p.size();i++) { const double l=Weg1(p[i-1],p[i]); if(s<=l || i+1==p.size()) { const P3 d=Eenheid({p[i].x-p[i-1].x,p[i].y-p[i-1].y,p[i].z-p[i-1].z}); if(ahead) *ahead=d; return Som(p[i-1],d,std::clamp(s,0.,l)); } s-=l; }
    return p.front();
}
const std::vector<Lijn1>& Lijnen()
{
    static const std::vector<Lijn1> all=[] { std::vector<Lijn1> v; for(const auto& l:BaanLijnen) { Lijn1 q{l.naam,{},Lijn1::Soort(l.soort),l.snel}; for(int i=0;i<l.n;i++) q.p.push_back({HomeX+double(l.p[i][0]),HomeY+double(l.p[i][1]),HomeZ+double(l.p[i][2])}); v.push_back(std::move(q)); } return v; }();
    return all;
}

const std::vector<P3>& Knopen() { static const std::vector<P3> all=[] { std::vector<P3> v; for(const auto& k:Knoop) v.push_back({HomeX+double(k[0]),HomeY+double(k[1]),HomeZ+double(k[2])}); return v; }(); return all; }

// ---- The cars -------------------------------------------------------------------------------------------------------------------------
void Rit::Zet(const Game& g)
{
    vers=false; race=Race1{}; suiker=~0ull;
    for(int i=0;i<Autos;i++) {
        Auto1& a=autos[size_t(i)]; a=Auto1{}; a.kleur=i; a.at={HomeX+double(Parkeer[i][0]),HomeY+double(Parkeer[i][1]),HomeZ+double(Parkeer[i][2])}; a.yaw=double(Parkeer[i][3]);
        const Voel v=FeelAls(g,a.at.x,a.at.y,a.at.z+.02,{.05,.04,.09,Muis}); if(v.floor>-1e8 && std::abs(v.floor-a.at.z)<.2) a.at.z=v.floor;
        a.ahead={std::cos(a.yaw),std::sin(a.yaw),0.};
    }
}

int Rit::Bij(const P3& p) const
{
    int best=-1; double near=.21; for(int i=0;i<Autos;i++) { const Auto1& a=autos[size_t(i)]; const double d=std::hypot(p.x-a.at.x,p.y-a.at.y); if(i!=ander && d<near && std::abs(p.z-a.at.z)<.12 && std::abs(a.v)<.3) { near=d; best=i; } } return best;
}
int Rit::BijLijn(const P3& p) const
{
    const auto& all=Lijnen(); for(size_t i=0;i<all.size();i++) { const P3& a=all[i].p.front(); if(std::hypot(p.x-a.x,p.y-a.y)<.085 && a.z>p.z-.03 && a.z<p.z+.16) return int(i); } return -1;
}

void Rit::Instap(Game& g,int nr)
{
    // Whichever he takes is his own from now on: number 0.
    if(nr!=0) { std::swap(autos[0],autos[size_t(nr)]); if(ander==0) ander=nr; }
    in=0; Pose& p=g.fleet[Foot]; const P3 q=Stoel(); p.x=q.x; p.y=q.y; p.z=q.z; p.yaw=autos[0].yaw; p.speed=p.vz=0.; g.sound=Cue::Switch;
}

void Rit::Uitstap(Game& g)
{
    const Auto1 a=autos[0]; in=-1; race.stand=Race1::Vrij; weg=-1.; zweef=vast=0.; Pose& p=g.fleet[Foot]; const P3 right=Eenheid(Kruis1({0.,0.,1.},{std::cos(a.yaw),std::sin(a.yaw),0.}));
    // Beside it, on whichever side there is room; else on top of its nose.
    for(const double side:{-.105,.105,-.14,.14}) { const double x=a.at.x+right.x*side,y=a.at.y+right.y*side; const Voel v=Feel(g,x,y,a.at.z+.02,Muis); if(v.deep<.004 && v.floor>a.at.z-.06) { p.x=x; p.y=y; p.z=v.floor; p.yaw=a.yaw; autos[0].v*=.3; return; } }
    p.x=a.at.x; p.y=a.at.y; p.z=a.at.z+.09; p.yaw=a.yaw; autos[0].v=0.;
}

// Beside a car, or on its bonnet: not in it.
void Rit::Opzij(Pose& p) const
{
    for(const Auto1& a:autos) {
        const double c=std::cos(a.yaw),s=std::sin(a.yaw),dx=p.x-a.at.x,dy=p.y-a.at.y,u=dx*c+dy*s,w=-dx*s+dy*c,ru=.155+Breed*Muis,rw=.080+Breed*Muis; if(std::abs(u)>=ru || std::abs(w)>=rw || p.z>a.at.z+.055 || p.z<a.at.z-.07) continue;
        double nu=u,nw=w; if(ru-std::abs(u)<rw-std::abs(w)) nu=u<0.?-ru:ru; else nw=w<0.?-rw:rw; p.x=a.at.x+nu*c-nw*s; p.y=a.at.y+nu*s+nw*c;
    }
}

P3 Rit::Stoel() const { const Auto1& a=autos[0]; return Som(Som(a.at,a.up,.052),a.ahead,-.014); }

// Anywhere in the house: on the floor, over the carpet, off the edge of a table.
void Rit::Los(const Game& g,Auto1& a,double gas,double stuur,bool boost,bool hopt,double dt)
{
    const Vorm1 vorm{.066,.024,.10,Muis}; const double fwd=std::cos(a.yaw),sid=std::sin(a.yaw);
    a.turbo=std::max(0.,a.turbo-dt); const double top=gas<0.?.6:a.turbo>0.?2.5:boost?2.1:1.65;
    if(a.grond) { const double want=gas*top; a.v=Approach(a.v,want,dt*(std::abs(gas)<.05?.9:want*a.v<0.?5.:std::abs(want)<std::abs(a.v)?1.2:2.1)); }
    a.stuur+=(stuur-a.stuur)*(1.-std::exp(-dt*9.)); const double grip=std::min(1.,std::abs(a.v)/.35)*(a.v<0.?-1.:1.);
    a.wiel+=a.v*dt/.034; if(a.grond) a.yaw=Wrap(a.yaw+a.stuur*grip*(3.3-.55*std::min(2.,std::abs(a.v)))*dt);
    if(hopt && a.grond) { a.vz=.62; a.grond=false; a.lucht=0.; a.at.z+=.002; }
    double x=a.at.x+fwd*a.v*dt,y=a.at.y+sid*a.v*dt,nx=0.,ny=0.; Voel v; const double x0=a.at.x,y0=a.at.y;
    for(int k=0;k<5;k++) { v=FeelAls(g,x,y,a.at.z,vorm); if(v.deep<=1e-7) break; x+=v.nx*v.deep; y+=v.ny*v.deep; nx+=v.nx*v.deep; ny+=v.ny*v.deep; }
    if(v.deep>.02) { x=x0; y=y0; a.v*=-.3; } a.at.x=x; a.at.y=y;
    // The others stand in the way as well.
    for(auto& b:autos) if(&b!=&a && std::abs(b.at.z-a.at.z)<.08) { const double dx=a.at.x-b.at.x,dy=a.at.y-b.at.y,d=std::hypot(dx,dy); if(d<.17 && d>1e-6) { a.at.x+=dx/d*(.17-d); a.at.y+=dy/d*(.17-d); nx+=dx/d*.01; ny+=dy/d*.01; } }
    if(const double n=std::hypot(nx,ny);n>1e-6) {
        const double hard=-(fwd*nx+sid*ny)/n*a.v; if(hard>.12) { if(a.klap<=0.) { ++a.botst; a.klap=.25; } a.v*=hard>.6*std::abs(a.v)?-.32:.9; const double tx=-ny/n,ty=nx/n,side=fwd*tx+sid*ty; if(a.v>0.) a.yaw=Wrap(a.yaw+Wrap(std::atan2(ty*(side<0.?-1.:1.),tx*(side<0.?-1.:1.))-a.yaw)*std::min(1.,dt*8.)); }
    }
    // Up, down and over: its nose and its tail each feel the ground.
    const double cx=std::cos(a.yaw),cy=std::sin(a.yaw); const auto ground=[&](double ax,double ay) { const Ruimte1 k=OpKaart(ax,ay)?Kijk(ax,ay,a.at.z,.045,.05):Ruimte1{}; if(k.open) return k.floor; const Voel q=FeelAls(g,ax,ay,a.at.z,{.02,.045,.05,Muis}); return q.floor; };
    const double nose=ground(a.at.x+cx*.093,a.at.y+cy*.093),tail=ground(a.at.x-cx*.092,a.at.y-cy*.092),left=ground(a.at.x+cy*.06,a.at.y-cx*.06),right=ground(a.at.x-cy*.06,a.at.y+cx*.06);
    double floor=std::max(v.floor,-1e8); const bool heel=nose>a.at.z-.05 && tail>a.at.z-.05; if(heel) floor=std::max(.5*(nose+tail),std::min(floor,.5*(nose+tail)+.012));
    if(!a.grond) { a.lucht+=dt; a.vz=std::max(-3.4,a.vz-Zwaar1*dt); a.at.z+=a.vz*dt; if(a.vz<=0. && a.at.z<=floor) { a.at.z=floor; if(a.vz<-.5) ++a.landt; a.vz=0.; a.grond=true; a.lucht=0.; } }
    else if(a.at.z>floor+.018) { a.grond=false; a.vz=std::min(.8,std::max(0.,a.pitch*a.v)); a.lucht=0.; }
    else a.at.z+=(floor-a.at.z)*(1.-std::exp(-dt*30.));
    const double tip=a.grond && heel?std::atan2(nose-tail,.185):a.grond?a.pitch*.9:std::clamp(a.vz*.35,-.7,.5),over=a.grond && std::abs(left-right)<.05?std::atan2(right-left,.12):0.; const double k=1.-std::exp(-dt*(a.grond?18.:5.));
    a.pitch+=(std::clamp(tip,-.9,.9)-a.pitch)*k; a.roll+=(std::clamp(over,-.6,.6)+a.stuur*.05*a.v-a.roll)*k;
    a.ahead={std::cos(a.yaw)*std::cos(a.pitch),std::sin(a.yaw)*std::cos(a.pitch),std::sin(a.pitch)}; const P3 side{-std::sin(a.yaw),std::cos(a.yaw),0.},flat=Eenheid(Kruis1(a.ahead,side)); a.up=Eenheid(Som(flat,side,std::tan(std::clamp(a.roll,-.7,.7))));
    a.klap=std::max(0.,a.klap-dt);
    // Over the course it goes on on the course: at its open pieces, or out of the air onto it.
    double aside=0.,above=0.; const double s=Huisbaan().Near(a.at,.12,&aside,&above);
    if(s>=0.) { const Baanpunt q=Huisbaan().On(s); const double same=Dot1(q.ahead,a.ahead); if(!(q.soort&(Lus|Sprong)) && std::abs(aside)<q.half-.05 && above>-.03 && above<.03 && same>.55 && q.up.z>.7 && a.v>.1) { a.los=false; a.s=s; a.w=aside; a.e=std::clamp(Wrap(a.yaw-std::atan2(q.ahead.y,q.ahead.x)),-.8,.8); a.hop=std::max(0.,above); a.hv=0.; a.grond=true; } }
}

// On the course: the road leads, he steers beside its middle. The bends help him a little, and nothing throws him off.
void Rit::Baanrit(Auto1& a,double gas,double stuur,bool boost,bool hopt,double dt)
{
    const Baan1& b=Huisbaan(); const Baanpunt q=b.On(a.s); const bool lus=q.soort&Lus,sprong=q.soort&Sprong; a.turbo=std::max(0.,a.turbo-dt);
    if(q.soort&Turbo && a.hop<=0.) { if(a.turbo<.5) ++a.zoet; a.turbo=std::max(a.turbo,1.1); }
    const double top=gas<0.?.5:a.turbo>0.?2.95:boost?2.45:2.0; double want=gas*top; if(lus || sprong) want=std::max(want,1.9);
    a.v=Approach(a.v,want,dt*(a.turbo>0. && want>a.v?6.:std::abs(gas)<.05 && !lus && !sprong?.8:want<a.v?1.5:2.3)); if(!lus && !sprong) a.v-=q.ahead.z*.9*dt; if(a.turbo>0.) a.v=std::max(a.v,1.6);
    a.stuur+=(stuur-a.stuur)*(1.-std::exp(-dt*10.));
    if(sprong) a.e*=std::exp(-dt*4.); else a.e+=(a.stuur*3.0-a.e*(std::abs(stuur)<.1?6.5:3.2))*dt; a.e=std::clamp(a.e,-.75,.75);
    a.w+=a.v*std::sin(a.e)*dt-(sprong || lus?0.:q.bocht*a.v*a.v*.055*dt); if(vast>0. && &a==autos.data()) a.w*=std::exp(-dt*2.); const double rand=std::max(.01,q.half-.066); a.klap=std::max(0.,a.klap-dt);
    // What stands along the road, such as the board over the keys of the piano, is a wall, also where the road has no edge.
    if(const double muur=Zijruimte(a.s,a.w);std::abs(a.w)>muur) { if(std::abs(a.e)>.16 && a.e*a.w>0. && a.klap<=0.) { ++a.botst; a.klap=.3; } a.w=std::clamp(a.w,-muur,muur); if(a.e*a.w>0.) a.e*=-.25; a.v*=std::exp(-dt*.7); }
    if(std::abs(a.w)>rand) {
        // Only who steers off it leaves it: with one key he comes round.
        if(q.soort&Open && gas>=0. && std::abs(a.w)>q.half && stuur*a.w>0. && std::abs(stuur)>.3 && !(vast>0. && &a==autos.data())) { a.los=true; a.yaw=std::atan2(q.ahead.y,q.ahead.x)+a.e; a.grond=true; a.pitch=std::asin(std::clamp(q.ahead.z,-1.,1.)); return; }
        if(q.soort&Open && std::abs(a.w)>q.half) { a.w=std::clamp(a.w,-q.half,q.half); if(a.e*a.w>0.) a.e*=std::exp(-dt*12.); }
        if(!(q.soort&Open)) { if(std::abs(a.e)>.16 && a.klap<=0.) { ++a.botst; a.klap=.3; } a.w=std::clamp(a.w,-rand,rand); if(a.e*a.w>0.) a.e*=-.25; a.v*=std::exp(-dt*.7); }
    }
    a.s+=a.v*std::cos(a.e)*dt/std::max(.4,1.+q.bocht*a.w*-1.); const double lang=b.Long(); a.s=Rond1(a.s,lang); a.wiel+=a.v*dt/.034;
    if(hopt && a.hop<=0. && !lus && !sprong) a.hv=.66;
    if(a.hv!=0. || a.hop>0.) { a.hv-=Zwaar1*dt; a.hop+=a.hv*dt; if(a.hop<=0.) { if(a.hv<-.4) ++a.landt; a.hop=a.hv=0.; } }
    const Baanpunt n=b.On(a.s);
    // Under the bed he does not jump through its boards: his head comes near them, and down he goes.
    if(a.hop>0. && n.up.z>.8) for(double f:{-.12,0.,.12}) { const double x1=n.at.x+n.ahead.x*f,y1=n.at.y+n.ahead.y*f; if(!OpKaart(x1,y1)) continue; const Ruimte1 k1=Kijk(x1,y1,n.at.z+.04,.03,.02); if(const double most=k1.open?std::max(0.,k1.roof-n.at.z-.135):9.;a.hop>most) { a.hop=most; a.hv=std::min(0.,a.hv); } }
    const P3 right=Kruis1(n.up,n.ahead); a.at=Som(Som(n.at,right,a.w),n.up,a.hop); const double ce=std::cos(a.e),se=std::sin(a.e);
    a.ahead=Eenheid(Som({n.ahead.x*ce,n.ahead.y*ce,n.ahead.z*ce},right,se)); const double lean=std::clamp(-a.stuur*.05*a.v-n.bocht*a.v*.03,-.12,.12); a.up=Eenheid(Som(n.up,right,-lean)); a.yaw=std::atan2(a.ahead.y,a.ahead.x); a.pitch=std::asin(std::clamp(a.ahead.z,-1.,1.)); a.roll=lean; a.grond=a.hop<=0. && !sprong; a.lucht=a.grond?0.:a.lucht+dt;
}

// The other three. They keep near him: ahead when he is slow, just behind him when he is fast, and at the finish he may win.
void Rit::Anderen(double dt)
{
    const double lang=Huisbaan().Long();
    for(int i=1;i<Autos;i++) {
        Auto1& a=autos[size_t(i)]; if(a.los || i==ander) continue;
        const double lead=race.ver[size_t(i)]-race.ver[0]; static constexpr double Kan[]={0.,1.90,1.82,1.74};
        double go=race.stand==Race1::Telt?0.:Kan[i]*(1.-std::clamp(lead*.12,-.28,.34)); if(race.klaar[size_t(i)]) go=.9;
        const Baanpunt q=Huisbaan().On(a.s); double way=.045*std::sin(a.s*.6+i*2.1); 
        for(const auto& o:autos) if(&o!=&a && !o.los) { double gap=Rond1(o.s-a.s+lang*.5,lang)-lang*.5; if(gap>0. && gap<.5 && std::abs(o.w-a.w)<.15) way+=(a.w<=o.w?-1.:1.)*.09*(1.-gap/.5); }
        const double rand=std::max(.01,q.half-.066),aim=std::clamp(std::clamp(way,-rand,rand)-a.w,-.1,.1); const double s0=a.s,gas=go<=.01?0.:std::clamp(go/2.0,0.,1.);
        Baanrit(a,gas,std::clamp(aim*9.-a.e*1.2,-1.,1.),false,false,dt); race.ver[size_t(i)]+=Rond1(a.s-s0+lang*.5,lang)-lang*.5;
        // They bump softly, side by side.
        for(auto& o:autos) if(&o!=&a && !o.los && a.hop<.05 && o.hop<.05) { const double gap=Rond1(o.s-a.s+lang*.5,lang)-lang*.5,naast=o.w-a.w; if(std::abs(gap)<.29 && std::abs(naast)<.145) { const double push=(.145-std::abs(naast))*(naast<0.?-1.:1.); if(std::abs(gap)<.22) { a.w-=push*.6; o.w+=push*.4; } else { Auto1& back=gap>0.?a:o; Auto1& voor=gap>0.?o:a; if(back.v>voor.v) { if(back.klap<=0.) { ++back.botst; back.klap=.5; } voor.v+=.10; back.v=voor.v*.96; } } } }
    }
}

// A friend who is a mouse too drives his own car over there. Here it is one of the four: the one of his colour, or the next that is free.
void Rit::Mee(const Game& g)
{
    const Samen1& s=g.klein.in->samen; const Vriend* v=s.Op(OpAuto); if(!v) { ander=-1; return; }
    if(ander<0 || (ander==0 && in>=0)) { ander=-1; for(int i=0;i<Autos;i++) if(autos[size_t(i)].kleur==v->nr && (i || in<0)) ander=i; if(ander<0) for(int i=1;i<Autos && ander<0;i++) if(autos[size_t(i)].los || race.stand==Race1::Vrij) ander=i; if(ander<0) ander=1; }
    Auto1& a=autos[size_t(ander)]; const double lang=Huisbaan().Long(); const P3 at=Som(Som(v->at,v->up,-.052),v->ahead,.014); const double ver=std::sqrt((at.x-a.at.x)*(at.x-a.at.x)+(at.y-a.at.y)*(at.y-a.at.y)+(at.z-a.at.z)*(at.z-a.at.z));
    a.ahead=v->ahead; a.up=v->up; a.at=at; a.yaw=std::atan2(v->ahead.y,v->ahead.x); a.wiel+=ver<.4?ver/.034:0.; a.v=ver<.4?std::min(3.,ver*120.):a.v; a.los=v->los; a.grond=true; a.hop=a.hv=a.turbo=0.; a.s=v->los?0.:Rond1(BaanStart+v->getal,lang); a.w=v->los?9.:0.;
    race.ver[size_t(ander)]=v->getal;
}

// The three lamps: all where they start. With a friend the two of them stand in front, he who came to the game first on the left.
void Rit::Aan(const Game& g)
{
    Auto1& a=autos[0]; const double lang=Huisbaan().Long(); const Samen1& s=g.klein.in->samen; const Vriend* v=s.Op(OpAuto); const bool twee=v && !v->los && ander>0; const bool rechts=twee && int(v-s.al.data())<g.words.me;
    const double best=race.best,ver=ander>0?race.ver[size_t(ander)]:0.; race=Race1{}; race.best=best; race.stand=Race1::Telt; wachtte=0.; weg=-1.; zweef=vast=0.; eraf=0; a.s=BaanStart; a.w=rechts?.075:-.05; a.e=a.v=a.hop=a.hv=0.; race.ver.fill(0.); if(ander>0) race.ver[size_t(ander)]=ver; int n=twee?1:0;
    for(int i=1;i<Autos;i++) if(i!=ander) { Auto1& o=autos[size_t(i)]; const int kleur=o.kleur; const double terug=n==0?0.:.36; o=Auto1{}; o.kleur=kleur; o.los=false; o.s=Rond1(BaanStart-terug,lang); o.w=n==0?.075:n==1?-.05:.075; race.ver[size_t(i)]=-terug; Baanrit(o,0.,0.,false,false,1e-6); ++n; }
    Baanrit(a,0.,0.,false,false,1e-6);
}

void Rit::Wedstrijd(const Game& g,double dt)
{
    Auto1& a=autos[0]; const double lang=Huisbaan().Long(); race.t+=dt;
    if(race.stand==Race1::Vrij) {
        // Over the start for the first time: the others come and stand beside him, three lamps, and off they go.
        if(in==0 && !a.los && Huisbaan().On(a.s).soort&Meet && a.v>0.) Aan(g);
        return;
    }
    if(in!=0 || (a.los && weg<0.)) { if(race.stand!=Race1::Feest || race.t>6.) race.stand=Race1::Vrij; return; }
    // Together they start together: whoever is there first waits a while for the other one, who is on his way in his car.
    if(race.stand==Race1::Telt && race.t<.05+dt) { const Vriend* v=g.klein.in->samen.Op(OpAuto); if(v && v->stand==Race1::Vrij && wachtte<14.) { wachtte+=dt; race.t=0.; } }
    if(race.stand==Race1::Telt) { a.v=0.; if(race.t>3.2) { race.stand=Race1::Loopt1; race.t=0.; } return; }
    race.tijd+=race.stand==Race1::Loopt1?dt:0.; int voor=0; for(int i=1;i<Autos;i++) voor+=race.ver[size_t(i)]>race.ver[0]; if(race.stand==Race1::Loopt1) race.plek=1+voor;
    for(int i=0;i<Autos;i++) if(!race.klaar[size_t(i)] && race.ver[size_t(i)]>=lang*Rondes) race.klaar[size_t(i)]=1;
    const int ronde=std::min(Rondes,int(std::floor(race.ver[0]/lang))); if(ronde>race.ronde) { race.ronde=ronde; if(ronde>=Rondes) { race.stand=Race1::Feest; race.t=0.; race.laatste=race.tijd; race.nieuw=race.best<=0. || race.tijd<race.best; if(race.nieuw) race.best=race.tijd; } }
    if(race.stand==Race1::Feest && race.t>9.) { const double best=race.best; race=Race1{}; race.best=best; }
}

// Beside the road in the middle of a race: by himself he may come back on it close by; else he is fetched.
void Rit::Buiten(double dt)
{
    Auto1& a=autos[0]; const double lang=Huisbaan().Long(); if(race.stand!=Race1::Loopt1) { weg=-1.; zweef=0.; return; }
    if(!a.los) { const double ga=Rond1(a.s-weg+lang*.5,lang)-lang*.5; if(std::abs(ga)<2.5) { race.ver[0]+=zweef>0.?0.:ga; weg=-1.; zweef=0.; return; } a.los=true; }
    if(zweef>0.) return;
    spoor.push_back({a.at,a.ahead,a.up}); wegt+=dt;
    if(wegt>(a.at.z<spoor.front().at.z-.10?.85:1.7)) {
        // Fetched three times one after the other, and off it again: then that is what he wants, and he is free.
        eraf=sinds<9.?eraf+1:1; sinds=0.; if(eraf>3) { weg=-1.; eraf=0; return; }
        zweef=1.e-6; duur=std::max(.8,wegt*.95); ++gered;
    }
}

// Back along his own track, so there is always room: slowly off, slowly there.
void Rit::Terug(Auto1& a,double dt)
{
    zweef+=dt; const double u=std::clamp(zweef/duur,0.,1.),f=(1.-u*u*(3.-2.*u))*double(spoor.size()-1); const size_t i=std::min(size_t(f),spoor.size()-1),j=std::min(i+1,spoor.size()-1); const double k=f-double(i);
    const auto mix=[k](const P3& p,const P3& q) { return P3{p.x+(q.x-p.x)*k,p.y+(q.y-p.y)*k,p.z+(q.z-p.z)*k}; };
    a.at=mix(spoor[i].at,spoor[j].at); a.ahead=Eenheid(mix(spoor[i].ahead,spoor[j].ahead)); a.up=Eenheid(mix(spoor[i].up,spoor[j].up)); a.yaw=std::atan2(a.ahead.y,a.ahead.x); a.pitch=std::asin(std::clamp(a.ahead.z,-1.,1.)); a.v=.6; a.vz=0.; a.stuur*=std::exp(-dt*6.); a.grond=false;
    if(u<1.) return;
    a.los=false; a.s=weg; a.w=wegw; a.e=wege; a.hop=a.hv=a.lucht=0.; a.grond=true; vast=2.5; Baanrit(a,0.,0.,false,false,1.e-6);
}

void Rit::Step(Game& g,const Control& c,double dt)
{
    if(vers) Zet(g);
    if(g.words.on) Mee(g); else ander=-1;
    Pose& p=g.fleet[Foot];
    for(float& l:lampen) l=std::max(0.f,l-float(dt)*1.6f);
    if(in==0) {
        Auto1& a=autos[0]; const double gas=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.); const bool wacht=race.stand==Race1::Telt; const double s0=a.s; const bool was=!a.los;
        const double w0=a.w,e0=a.e; vast=std::max(0.,vast-dt); sinds+=dt;
        if(zweef>0.) Terug(a,dt); else if(a.los) Los(g,a,gas,std::clamp(c.steer,-1.,1.),c.boost,c.jump,dt); else if(!wacht) Baanrit(a,gas,std::clamp(c.steer,-1.,1.),c.boost,c.jump,dt);
        if(was && a.los && race.stand==Race1::Loopt1) { weg=s0; wegw=w0; wege=e0; wegt=0.; spoor.clear(); spoor.push_back({a.at,a.ahead,a.up}); }
        if(weg>=0.) Buiten(dt);
        const double lang=Huisbaan().Long(); if(was && !a.los && !wacht) race.ver[0]+=Rond1(a.s-s0+lang*.5,lang)-lang*.5;
        race.best=g.klein.rondje; Wedstrijd(g,dt); g.klein.rondje=race.best; Anderen(dt);
        if(!a.los) {
            const auto& all=Snoepjes(); for(size_t i=0;i<all.size() && i<64;i++) if(suiker>>i&1u && std::abs(Rond1(all[i].s-a.s+lang*.5,lang)-lang*.5)<.12 && std::abs(all[i].w-a.w)<.10 && a.hop<.07) { suiker&=~(uint64_t(1)<<i); ++snoep; a.turbo=std::max(a.turbo,1.3); a.v=std::max(a.v,2.); }
            // Every key that its wheels go over sounds.
            if(const Baanpunt q=Huisbaan().On(a.s);q.soort&Piano && a.hop<=0.) { const int k=std::clamp(int((a.s-PianoVan)/(PianoTot-PianoVan)*PianoToetsen),0,PianoToetsen-1); if(k!=toets) { toets=k; ++toetsen; luid=1.; lampen[size_t(k)]=1.f; } } else toets=-1;
        }
        weer+=dt; if(weer>14.) { weer=0.; suiker=~0ull; }
        const P3 q=Stoel(); p.x=q.x; p.y=q.y; p.z=q.z; p.yaw=a.yaw; p.speed=a.v; p.vz=a.vz; return;
    }
    if(race.stand!=Race1::Vrij) race.stand=Race1::Vrij;
    weg=-1.; zweef=0.;
    for(auto& a:autos) if((!a.los || a.v>0. || !a.grond) && ander!=int(&a-autos.data())) { if(!a.los) { a.v=Approach(a.v,0.,dt*1.2); Baanrit(a,0.,0.,false,false,dt); } else Los(g,a,0.,0.,false,false,dt); }
    if(lijn>=0) {
        const Lijn1& l=Lijnen()[size_t(lijn)]; lv=Approach(lv,l.snel,dt*(l.soort==Lijn1::Jojo?.5:.9)); ls+=lv*dt; P3 ahead; const P3 q=l.On(ls,&ahead); const double hangs=l.soort==Lijn1::Spaghetti?.0:.105;
        p.x=q.x; p.y=q.y; p.z=q.z-hangs; if(ls>=l.Long()-1.e-6 || c.jump) { lijn=-1; ls=lv=0.; } if(std::hypot(ahead.x,ahead.y)>.2) p.yaw=std::atan2(ahead.y,ahead.x); p.speed=lv*std::hypot(ahead.x,ahead.y); p.vz=lv*ahead.z;
    }
}
}
}
