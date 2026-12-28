#include "IslandRacebaan.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <queue>
#include <unordered_set>

// The pieces, how they click together, and the road that comes out of them. See IslandRacebaan.h.
namespace island::racebaan
{
namespace
{
constexpr double Pi=3.14159265358979323846,Graad=Pi/180.;
constexpr int Meest=260;                                   // so many pieces and no more
constexpr double Krapst=2.25,Steilst=1.15,Bol=3.2;         // the sharpest bend (1/m), the steepest slope, the sharpest hump that a car goes over without its belly on it
constexpr double Plat=.03;                                 // so high above the carpet lies the road
double Zacht(double u) { u=std::clamp(u,0.,1.); return u*u*(3.-2.*u); }
double Zachter(double u) { u=std::clamp(u,0.,1.); return u*u*u*(u*(u*6.-15.)+10.); }
double Rond1(double a) { a=std::fmod(a+Pi,2.*Pi); return (a<0.?a+2.*Pi:a)-Pi; }
double Kort(double v) { return std::round(v*1000.)/1000.; }                     // a millimetre: what is saved is what lay there
Eind Kort(Eind e) { e.at={Kort(e.at.x),Kort(e.at.y),Kort(e.at.z)}; e.yaw=std::round(Rond1(e.yaw)/Graad*100.)/100.*Graad; if(e.yaw<-179.99*Graad) e.yaw=180.*Graad; return e; }
Eind Vooruit(const Eind& e,double heen,double zij,double op,double draai=0.) { return {e.at+Heen(e.yaw)*heen+Rechts(e.yaw)*zij+V3{0.,0.,op},Rond1(e.yaw+draai)}; }

// A slope that begins and ends level: how high at u of its length L (0 to 1), when it goes up by one. Straight in the middle, so that it lies on a staircase.
double Klim(double u,double L) { const double r=std::min(.5,.9/std::max(.01,L)); const auto half=[](double q) { return q*q*q-.5*q*q*q*q; }; const double m=1./(1.-r); u=std::clamp(u,0.,1.); if(u<r) return m*r*half(u/r); if(u>1.-r) return 1.-m*r*half((1.-u)/r); return m*(u-.5*r); }

// The loop: tighter towards its top, as a real one, so that he is not pressed flat at the bottom nor hangs still above. One for all sizes, two high.
struct Lusvorm { static constexpr int N=480; std::array<double,N+1> x{},z{},hoek{}; double ver=0.; };
const Lusvorm& Vorm()
{
    static const Lusvorm vorm=[] {
        Lusvorm l; constexpr int N=Lusvorm::N; std::array<double,N+1> w{}; double som=0.;
        for(int i=0;i<=N;i++) { const double u=double(i)/N; w[size_t(i)]=Zacht(u/.16)*Zacht((1.-u)/.16)*(1.+.55*std::pow(std::sin(Pi*u),2.)); if(i) som+=.5*(w[size_t(i)]+w[size_t(i-1)]); }
        double a=0.,x=0.,z=0.,top=0.; for(int i=1;i<=N;i++) { const double b=a+Pi*(w[size_t(i)]+w[size_t(i-1)])/som,m=.5*(a+b); x+=std::cos(m); z+=std::sin(m); a=b; l.x[size_t(i)]=x; l.z[size_t(i)]=z; l.hoek[size_t(i)]=a; top=std::max(top,z); }
        for(int i=0;i<=N;i++) { l.x[size_t(i)]*=2./top; l.z[size_t(i)]=(l.z[size_t(i)]-z*double(i)/N)*2./top; } l.ver=l.x[N]; return l;
    }(); return vorm;
}

struct Ruw { V3 at,voor,op; uint16_t soort=0; };
// Between two ends in the plane: as a bend of one radius when it can be, else as calm as it goes. Four points.
void Boog(const Eind& a,const Eind& b,double maat,double q[4][2])
{
    const double dx=b.at.x-a.at.x,dy=b.at.y-a.at.y,c=std::max(1.e-6,std::hypot(dx,dy)),r=std::atan2(dy,dx),p=Rond1(a.yaw-r)*.5,s=Rond1(b.yaw-r)*.5;
    const double ha=maat*c/(3.*std::max(.25,std::cos(p)*std::cos(p))),hb=maat*c/(3.*std::max(.25,std::cos(s)*std::cos(s)));
    q[0][0]=a.at.x; q[0][1]=a.at.y; q[1][0]=a.at.x+ha*std::cos(a.yaw); q[1][1]=a.at.y+ha*std::sin(a.yaw); q[2][0]=b.at.x-hb*std::cos(b.yaw); q[2][1]=b.at.y-hb*std::sin(b.yaw); q[3][0]=b.at.x; q[3][1]=b.at.y;
}
void Bezier(const double q[4][2],double u,double& x,double& y,double& dx,double& dy,double& krom)
{
    const double v=1.-u,a=v*v*v,b=3.*u*v*v,c=3.*u*u*v,d=u*u*u; x=a*q[0][0]+b*q[1][0]+c*q[2][0]+d*q[3][0]; y=a*q[0][1]+b*q[1][1]+c*q[2][1]+d*q[3][1];
    const double e=3.*v*v,f=6.*u*v,g=3.*u*u; dx=e*(q[1][0]-q[0][0])+f*(q[2][0]-q[1][0])+g*(q[3][0]-q[2][0]); dy=e*(q[1][1]-q[0][1])+f*(q[2][1]-q[1][1])+g*(q[3][1]-q[2][1]);
    const double ddx=6.*v*(q[2][0]-2.*q[1][0]+q[0][0])+6.*u*(q[3][0]-2.*q[2][0]+q[1][0]),ddy=6.*v*(q[2][1]-2.*q[1][1]+q[0][1])+6.*u*(q[3][1]-2.*q[2][1]+q[1][1]),l=std::max(1.e-9,dx*dx+dy*dy); krom=(dx*ddy-dy*ddx)/(l*std::sqrt(l));
}
double Krapte(const double q[4][2]) { double most=0.; for(int i=0;i<=16;i++) { double x,y,dx,dy,k; Bezier(q,i/16.,x,y,dx,dy,k); most=std::max(most,std::abs(k)); } return most; }
void Buig(const Eind& a,const Eind& b,std::vector<Ruw>& uit,uint16_t soort=0,double brug=0.)
{
    double q[4][2],best=1.e9,maat=1.; for(double m:{1.,.85,1.2,1.45,.7}) { Boog(a,b,m,q); const double k=Krapte(q); if(k<best-.02) { best=k; maat=m; } } Boog(a,b,maat,q);
    constexpr int N=160; double lang[N+1]; V3 plat[N+1],heen[N+1]; lang[0]=0.; for(int i=0;i<=N;i++) { double x,y,dx,dy,k; Bezier(q,double(i)/N,x,y,dx,dy,k); plat[i]={x,y,0.}; heen[i]=Een({dx,dy,0.}); if(i) lang[i]=lang[i-1]+Lang(plat[i]-plat[i-1]); }
    const double L=lang[N],dz=b.at.z-a.at.z; const auto hoog=[&](double s) { double z=a.at.z+dz*Klim(s/L,L); if(brug>0.) z+=brug*(s<L*.5?Klim(2.*s/L,L*.5):1.-Klim(2.*s/L-1.,L*.5)); return z; };
    for(int i=0;i<=N;i++) { const double s=lang[i],h=.004,m=(hoog(std::min(L,s+h))-hoog(std::max(0.,s-h)))/std::max(1.e-9,std::min(L,s+h)-std::max(0.,s-h)); Ruw r; r.at={plat[i].x,plat[i].y,hoog(s)}; r.voor=Een({heen[i].x,heen[i].y,m}); r.op=Een(V3{0.,0.,1.}-r.voor*r.voor.z); r.soort=soort; uit.push_back(r); }
}

// The jump: a ramp, a free flight, and a landing that lies exactly where that flight comes down. Whatever his speed is the flight has the same shape.
struct Sprongvorm { double aan=.8,af=.9,X=1.,t1=.45,t2=.45,q=.4; bool goed=false; };
Sprongvorm Springt(const Stuk& s)
{
    Sprongvorm v; const V3 d=s.naar.at-s.van.at; const double D=Dot(d,Heen(s.van.yaw)),dz=d.z; v.X=D-v.aan-v.af; if(v.X<.35) return v;
    v.t1=std::clamp(.34+.10*v.X,.36,.62); v.t2=(v.t1*(v.X+v.aan)-2.*dz)/(v.X+v.af); v.q=(v.t1+v.t2)/(2.*v.X); v.goed=v.t2>.06 && v.t2<1.15; return v;
}

int Lijnen(const Stuk& s) { return s.soort==Soort::Kruis || s.soort==Soort::Wissel || s.soort==Soort::Invoeg?2:1; }
double Kant(const Stuk& s) { return s.links?-1.:1.; }
constexpr double WisselR=1.5;

// One road of a piece, in many small points.
void Teken(const Stuk& s,int lijn,std::vector<Ruw>& uit)
{
    const V3 f=Heen(s.van.yaw),r=Rechts(s.van.yaw),op{0.,0.,1.}; const double kant=Kant(s); const V3 d=s.naar.at-s.van.at; uit.clear();
    switch(s.soort) {
    case Soort::Lus: {
        const Lusvorm& l=Vorm(); const double R=Racebaan::Lusmaat(s.maat); const V3 rest=d-f*(R*l.ver)-r*(kant*Naast);      // what the rounding to a millimetre left over
        for(int i=0;i<=l.N;i+=2) { const double a=l.hoek[size_t(i)],u=(a-std::sin(a))/(2.*Pi); Ruw p; p.at=s.van.at+f*(R*l.x[size_t(i)])+r*(kant*Naast*u)+op*(R*l.z[size_t(i)])+rest*u; p.voor=f*std::cos(a)+op*std::sin(a); p.op=op*std::cos(a)-f*std::sin(a); p.soort=Rond|Vast; uit.push_back(p); } break; }
    case Soort::Kurk: {
        const double L=Dot(d,f),R=.42; constexpr int N=240; for(int i=0;i<=N;i++) { const double u=double(i)/N,a=2.*Pi*Zachter(u); Ruw p; p.at=s.van.at+d*u+r*(kant*R*std::sin(a))+op*(R*(1.-std::cos(a))); p.op=op*std::cos(a)-r*(kant*std::sin(a)); p.soort=Draait|Vast; uit.push_back(p); } (void)L; break; }
    case Soort::Sprong: {
        const Sprongvorm v=Springt(s); const double D=v.aan+v.X+v.af; constexpr int N=240; const auto ramp=[](double u) { return u*u*u-.5*u*u*u*u; };
        for(int i=0;i<=N;i++) { const double x=D*i/N; double z,m; uint16_t w=Vast; if(x<v.aan) { const double u=x/v.aan; z=v.t1*v.aan*ramp(u); m=v.t1*Zacht(u); } else if(x<=v.aan+v.X) { const double a=x-v.aan; z=.5*v.t1*v.aan+v.t1*a-v.q*a*a; m=v.t1-2.*v.q*a; w|=Vlucht; } else { const double u=(D-x)/v.af; z=d.z+v.t2*v.af*ramp(u); m=-v.t2*Zacht(u); }
            Ruw p; p.at=s.van.at+f*x+op*z; p.voor=Een(f+op*m); p.op=Een(op-p.voor*p.voor.z); p.soort=w; uit.push_back(p); } break; }
    case Soort::Lift: {
        // In at the bottom, up, and out: with round corners, and his nose always the same way.
        const double D=Dot(d,f),H=d.z,h=std::min(.5*D,.5); std::vector<V3> ruw; const auto lijntje=[&](V3 a,V3 b) { const int n=std::max(1,int(Lang(b-a)/.02)); for(int i=ruw.empty()?0:1;i<=n;i++) ruw.push_back(a+(b-a)*(double(i)/n)); };
        lijntje({0.,0.,0.},{h,0.,0.}); lijntje({h,0.,0.},{h,0.,H}); lijntje({h,0.,H},{D,0.,H});
        const int n=int(ruw.size()); for(int keer=0;keer<2;keer++) { std::vector<V3> g=ruw; for(int i=0;i<n;i++) { const int m=std::min({i,n-1-i,8}); V3 som; for(int j=-m;j<=m;j++) som=som+ruw[size_t(i+j)]; g[size_t(i)]=som*(1./(2*m+1)); } ruw=g; }
        for(int i=0;i<n;i++) { Ruw p; p.at=s.van.at+f*ruw[size_t(i)].x+op*ruw[size_t(i)].z; p.voor=f; p.op=op; const double z=ruw[size_t(i)].z; p.soort=uint16_t(Vast|(std::abs(z)>.004 && std::abs(z-H)>.004?Heft:0)); uit.push_back(p); } break; }
    case Soort::Kruis: if(lijn==0) Buig(s.van,s.naar,uit,Kruist); else { const Eind m=Vooruit(s.van,.5*Dot(d,f),0.,.5*d.z,kant*.5*Pi); Buig(Vooruit(m,-.5,0.,0.),Vooruit(m,.5,0.,0.),uit,Kruist); } break;
    case Soort::Wissel: if(lijn==0) Buig(s.van,s.naar,uit,Splitst); else Buig(s.van,Racebaan::Uit(s)[1],uit,Splitst); break;
    case Soort::Invoeg: if(lijn==0) Buig(s.van,s.naar,uit,Splitst); else Buig(Racebaan::In(s)[1],s.naar,uit,Splitst); break;
    case Soort::Duwer: Buig(s.van,s.naar,uit,Duwt); break;
    case Soort::Lanceer: Buig(s.van,s.naar,uit,Lanceert); break;
    case Soort::Brug: Buig(s.van,s.naar,uit,0,s.maat?1.15:.75); break;
    default: Buig(s.van,s.naar,uit); break;
    }
    if(s.soort==Soort::Kurk) for(size_t i=0;i<uit.size();i++) { const size_t a=i?i-1:0,b=std::min(uit.size()-1,i+1); uit[i].voor=Een(uit[b].at-uit[a].at); uit[i].op=Een(uit[i].op-uit[i].voor*Dot(uit[i].op,uit[i].voor)); }
}

// The road from point to point, every Korrel metres as nearly as it comes out.
void Vak(const Stuk& s,int lijn,Baanvak& b)
{
    thread_local std::vector<Ruw> ruw; Teken(s,lijn,ruw); thread_local std::vector<double> lang; lang.assign(ruw.size(),0.); for(size_t i=1;i<ruw.size();i++) lang[i]=lang[i-1]+Lang(ruw[i].at-ruw[i-1].at);
    b.lang=std::max(.01,lang.back()); const int n=std::max(4,int(std::lround(b.lang/Korrel))); b.stap=b.lang/n; b.p.resize(size_t(n+1)); size_t j=1;
    for(int i=0;i<=n;i++) {
        const double q=std::min(b.lang,i*b.stap); while(j+1<ruw.size() && lang[j]<q) j++; const Ruw& a=ruw[j-1]; const Ruw& c=ruw[j]; const double u=std::clamp((q-lang[j-1])/std::max(1.e-9,lang[j]-lang[j-1]),0.,1.);
        Punt& p=b.p[size_t(i)]; p=Punt{}; p.at=a.at+(c.at-a.at)*u; p.voor=Een(a.voor+(c.voor-a.voor)*u); p.op=a.op+(c.op-a.op)*u; p.op=Een(p.op-p.voor*Dot(p.op,p.voor)); p.soort=u<.5?a.soort:c.soort;
    }
    for(int i=0;i<=n;i++) {
        Punt& p=b.p[size_t(i)]; const Punt& a=b.p[size_t(std::max(0,i-1))]; const Punt& c=b.p[size_t(std::min(n,i+1))]; p.gang=Een(c.at-a.at);
        const double ds=b.stap*(std::min(n,i+1)-std::max(0,i-1)); if(!(p.soort&(Rond|Draait|Heft))) p.bocht=Dot((c.voor-a.voor)*(1./ds),Kruis(p.op,p.voor));
    }
}

// ---- Is there room?
constexpr double Buiten=Half+.02;
bool Open(const Kamer& k,const Punt& p,bool grond,int rij)
{
    const V3 r=Kruis(p.op,p.voor); if(!k.Binnen(p.at)) return false;
    // Over the whole width, for a tap or the leg of a chair is thin.
    const double boven=Ruim-.01+(p.soort&Vlucht?.12:0.),onder=grond && !(p.soort&Vlucht)?-(Dik+.004):.02; // one row between the other, for a table leg
    for(double w=-Buiten+.01*((rij*2+(rij>>1&1))&3);w<Buiten+.02;w+=.04) { const V3 q=p.at+r*std::min(w,Buiten); if(p.op.z>.94) { if(!k.Zuil(q+V3{0.,0.,onder*p.op.z},(boven-onder)*p.op.z)) return false; } else for(double h=-(Dik+.004);h<boven+.02;h+=.019) if(h>=onder && !k.Vrij(q+p.op*std::min(h,boven))) return false; }
    return true;
}
// And between two points as well, at the height of a car every centimetre and a bit: a panel wall is a centimetre and a half thick, and the post of a stair no wider.
bool Tussen(const Kamer& k,const Punt& a,const Punt& b)
{
    const V3 r=Kruis(a.op,a.voor); for(const double f:{1./3.,2./3.,1.}) { const V3 m=a.at+(b.at-a.at)*f; if(f<1.) for(double w=f<.5?-Half:-Half+.04;w<=Half;w+=.08) if(!k.Vrij(m+r*w+a.op*.16)) return false; for(double w=-Half;w<Half+.001;w+=.0125) if(!k.Vrij(m+r*w+a.op*.045)) return false; } return true;
}
bool Raakt(const Punt& a,const Punt& b,double speling=0.)                    // do two pieces of road stand in each other's way?
{
    const V3 d=b.at-a.at; if(Dot(d,d)>.36) return false;
    const V3 ra=Kruis(a.op,a.voor),rb=Kruis(b.op,b.voor);
    const auto in=[speling](const Punt& q,const V3& r,const V3& p) { const V3 e=p-q.at; const double h=Dot(e,q.op); return h>-.05+speling && h<Ruim-speling*2. && std::abs(Dot(e,r))<Buiten-speling && std::abs(Dot(e,q.voor))<.05-speling*.4; };
    for(const double w:{-Half,0.,Half}) for(const double h:{0.,.12,.23}) if(in(b,rb,a.at+ra*w+a.op*h) || in(a,ra,b.at+rb*w+b.op*h)) return true;
    return false;
}
}

const char* Naam(Soort s) { static const char* const n[]={"Recht","Bocht","Helling","Lus","Kurk","Duwer","Lanceer","Sprong","Kruis","Lift","Wissel","Invoeg","Brug","Buig"}; return n[size_t(s)]; }
int Maten(Soort s) { switch(s) { case Soort::Recht: case Soort::Lus: case Soort::Sprong: case Soort::Lift: return 3; case Soort::Bocht: return 4; case Soort::Helling: return 3; case Soort::Brug: return 2; default: return 1; } }
double Racebaan::Lusmaat(int maat) { static constexpr double r[]={.50,.75,1.10}; return r[std::clamp(maat,0,2)]; }
double Racebaan::Lusver(int maat) { return Lusmaat(maat)*Vorm().ver; }

Stuk Racebaan::Maak(const Keus& w,const Eind& van)
{
    Stuk s; s.soort=w.soort; s.maat=uint8_t(std::clamp(w.maat,0,Maten(w.soort)-1)); s.links=w.links; s.kleur=uint8_t(w.kleur); s.van=Kort(van); const Eind& e=s.van; const double kant=Kant(s); const int m=s.maat;
    const auto bocht=[&](double R,double hoek) { return Vooruit(e,R*std::sin(hoek),kant*R*(1.-std::cos(hoek)),0.,kant*hoek); };
    switch(s.soort) {
    case Soort::Recht: s.naar=Vooruit(e,m==0?.5:m==1?1.:2.,0.,0.); break;
    case Soort::Bocht: s.naar=bocht(m&1?1.25:.75,m<2?Pi/4.:Pi/2.); break;
    case Soort::Helling: { static constexpr double h[]={.25,.5,1.},l[]={1.,1.4,2.2}; s.naar=Vooruit(e,l[m],0.,s.links?-h[m]:h[m]); break; }
    case Soort::Lus: s.naar=Vooruit(e,Lusver(m),kant*Naast,0.); break;
    case Soort::Kurk: s.naar=Vooruit(e,3.,0.,0.); break;
    case Soort::Duwer: s.naar=Vooruit(e,.5,0.,0.); break;
    case Soort::Lanceer: s.naar=Vooruit(e,1.2,0.,0.); break;
    case Soort::Sprong: s.naar=Vooruit(e,m==0?2.6:m==1?3.4:4.5,0.,0.); break;
    case Soort::Kruis: s.naar=Vooruit(e,1.,0.,0.); break;
    case Soort::Lift: s.naar=Vooruit(e,.9,0.,m==0?.75:m==1?1.5:3.); break;
    case Soort::Wissel: case Soort::Invoeg: s.naar=Vooruit(e,1.4,0.,0.); break;
    case Soort::Brug: s.naar=Vooruit(e,m?3.8:2.8,0.,0.); break;
    default: s.naar=Vooruit(e,1.,0.,0.); break;
    }
    s.naar=Kort(s.naar); return s;
}
std::vector<Eind> Racebaan::In(const Stuk& s)
{
    if(s.soort==Soort::Kruis) { const Eind m=Vooruit(s.van,.5*Dot(s.naar.at-s.van.at,Heen(s.van.yaw)),0.,.5*(s.naar.at.z-s.van.at.z),Kant(s)*.5*Pi); return {s.van,Vooruit(m,-.5,0.,0.)}; }
    if(s.soort==Soort::Invoeg) { const double R=WisselR,a=Pi/4.,k=Kant(s); return {s.van,Vooruit(s.naar,-R*std::sin(a),k*R*(1.-std::cos(a)),0.,-k*a)}; }
    return {s.van};
}
std::vector<Eind> Racebaan::Uit(const Stuk& s)
{
    if(s.soort==Soort::Kruis) { const Eind m=Vooruit(s.van,.5*Dot(s.naar.at-s.van.at,Heen(s.van.yaw)),0.,.5*(s.naar.at.z-s.van.at.z),Kant(s)*.5*Pi); return {s.naar,Vooruit(m,.5,0.,0.)}; }
    if(s.soort==Soort::Wissel) { const double R=WisselR,a=Pi/4.,k=Kant(s); return {s.naar,Vooruit(s.van,R*std::sin(a),k*R*(1.-std::cos(a)),0.,k*a)}; }
    return {s.naar};
}

static bool Zelfde(const Eind& a,const Eind& b) { return Lang(a.at-b.at)<.02 && std::abs(Rond1(a.yaw-b.yaw))<3.*Graad; }
bool Racebaan::Los(const Eind& e,bool uit) const
{
    for(const Stuk& s:stukken) for(const Eind& q:uit?In(s):Uit(s)) if(Zelfde(e,q)) return false;
    return true;
}

// ---- Where the road is, by place.
size_t Racebaan::Hoknr(int x,int y,int z) { return size_t((unsigned(x)*73856093u)^(unsigned(y)*19349663u)^(unsigned(z)*83492791u))&1023u; }
template<class F> void Racebaan::Rondom(const V3& p,double reik,F&& f) const
{
    if(hokken.empty()) return;
    constexpr double C=.5; const int x0=int(std::floor((p.x-reik)/C)),x1=int(std::floor((p.x+reik)/C)),y0=int(std::floor((p.y-reik)/C)),y1=int(std::floor((p.y+reik)/C)),z0=int(std::floor((p.z-reik)/C)),z1=int(std::floor((p.z+reik)/C));
    for(int x=x0;x<=x1;x++) for(int y=y0;y<=y1;y++) for(int z=z0;z<=z1;z++) for(const Hok& h:hokken[Hoknr(x,y,z)]) { const Punt& q=banen[size_t(h.baan)].p[size_t(h.punt)]; if(int(std::floor(q.at.x/C))==x && int(std::floor(q.at.y/C))==y && int(std::floor(q.at.z/C))==z) f(h.baan,h.punt,q); }
}
int Racebaan::Bij(const V3& p,double reik) const { int best=-1; double ver=reik; Rondom(p,reik,[&](int b,int,const Punt& q) { const double d=Lang(q.at-p); if(d<ver) { ver=d; best=banen[size_t(b)].stuk; } }); return best; }

bool Racebaan::Dicht(const V3& van,const V3& naar) const
{
    const V3 d=naar-van; const double lang=Lang(d); if(lang<.02) return false; const int n=int(std::ceil(lang/.2)); bool ja=false;
    for(int i=0;i<n && !ja;i++) Rondom(van+d*((i+.5)/n),.24,[&](int,int,const Punt& q) {
        if(ja || q.soort&(Rond|Draait|Heft|Vlucht)) return;
        const double a=Dot(van-q.at,q.op),b=Dot(naar-q.at,q.op); if((a>0.)==(b>0.)) return;
        const V3 x=van+d*(a/(a-b))-q.at; ja=std::abs(Dot(x,q.voor))<.02 && std::abs(Dot(x,Kruis(q.op,q.voor)))<q.half; });
    return ja;
}
bool Racebaan::Onder(const V3& p,double reik,Plek& uit) const
{
    double ver=1.e9; Rondom(p,reik,[&](int b,int i,const Punt& q) { const V3 d=p-q.at; const double h=Dot(d,q.op); if(h<-.03 || h>reik || std::abs(Dot(d,Kruis(q.op,q.voor)))>q.half || q.soort&(Vlucht|Heft)) return; const double l=std::abs(Dot(d,q.voor))+h; if(l<ver && std::abs(Dot(d,q.voor))<.05) { ver=l; uit={b,i*banen[size_t(b)].stap}; } }); return ver<1.e8;
}

// Two pieces that click to each other may lie beside each other at the joint, as long as they do not fold back over one another. The same answer whichever of the two is asked.
static bool Buren(const Stuk& s,const Stuk& o,const Punt& p,const Punt& q)
{
    if(std::abs(Dot(p.op,q.op))<=.2 || Dot(p.voor,q.voor)<=-.3) return false;
    const auto klik=[&](const std::vector<Eind>& hier,const std::vector<Eind>& daar) { for(const Eind& e:hier) for(const Eind& f:daar) if(Lang(e.at-f.at)<.02 && Lang(p.at-e.at)<.75 && Lang(q.at-e.at)<.75) return true; return false; };
    return klik(Racebaan::Uit(o),Racebaan::In(s)) || klik(Racebaan::Uit(s),Racebaan::In(o));
}
// Along the road from a place, both ways and across the joints, as far as this reaches.
template<class F> static void Langs(const std::vector<Baanvak>& banen,int a,int van,double reik,F&& doe)
{
    for(const bool na:{false,true}) { std::vector<std::pair<int,double>> rij{{a,0.}}; for(size_t j=0;j<rij.size() && j<24;j++) { const auto [q,d0]=rij[j]; const Baanvak& o=banen[size_t(q)]; const int l=int(o.p.size())-1,begin=j?(na?0:l):van; double d=d0; for(int i=begin;(na?i<=l:i>=0) && d<=reik;i+=na?1:-1,d+=o.stap) doe(q,i,d); if(d<=reik) for(const int x:na?o.na:o.voor) rij.push_back({x,d}); } }
}

// ---- Can this piece be driven, and is there room for it?
bool Racebaan::Past(const Kamer& k,const Stuk& s,Mis* waarom,int niet,double speling) const
{
    const auto nee=[&](Mis m) { if(waarom) *waarom=m; return false; };
    if(int(stukken.size())>=Meest) return nee(Mis::Vol);
    const V3 d=s.naar.at-s.van.at; const double plat=std::hypot(d.x,d.y);
    if(Buigbaar(s.soort)) {
        if(plat<.24) return nee(Mis::Krom);
        const double r=std::atan2(d.y,d.x); if(std::abs(Rond1(s.van.yaw-r))>100.*Graad || std::abs(Rond1(s.naar.yaw-r))>100.*Graad) return nee(Mis::Krom);
    }
    if(s.soort==Soort::Sprong && !Springt(s).goed) return nee(Mis::Steil);
    // A piece that lies there already: as it lies, with the bank that its neighbours gave it.
    const bool ligt=niet>=0 && niet<int(stukken.size()) && &s==&stukken[size_t(niet)];
    thread_local Baanvak v; for(int lijn=0;lijn<Lijnen(s);lijn++) {
        Vak(s,lijn,v); if(ligt) for(const Baanvak& o:banen) if(o.stuk==niet && o.lijn==lijn && o.p.size()==v.p.size()) v=o;
        const int n=int(v.p.size());
        if(Buigbaar(s.soort)) for(int i=1;i+1<n;i++) { const Punt& p=v.p[size_t(i)]; if(std::abs(p.voor.z)>Steilst/std::sqrt(1.+Steilst*Steilst)) return nee(Mis::Steil); if(std::abs(p.bocht)>Krapst || std::abs(v.p[size_t(i+1)].voor.z-v.p[size_t(i-1)].voor.z)/(2.*v.stap)>Bol) return nee(Mis::Krom); }
        for(int i=0;i<n;i++) if(!Open(k,v.p[size_t(i)],!ligt,i) || !Tussen(k,v.p[size_t(std::max(0,i-1))],v.p[size_t(i)])) return nee(Mis::Dicht);
        // Not through another road, but of course against the pieces that it clicks to, and there only near the joint.
        for(int i=0;i<n;i++) { const Punt& p=v.p[size_t(i)]; bool raak=false; Rondom(p.at,.62,[&](int baan,int punt,const Punt& q) {
            if(raak || banen[size_t(baan)].stuk==niet) return;
            if(!Raakt(p,q,speling)) { if(ligt || q.til<.005) return; Punt o=q; o.at=q.at-q.op*q.til; if(!Raakt(p,o,speling)) return; }      // nor when that road has to lie flatter because of this one
            const Baanvak& o=banen[size_t(baan)]; const Stuk& os=stukken[size_t(o.stuk)];
            if(Buren(s,os,p,q)) return;
            (void)punt; raak=true; }); if(raak) return nee(Mis::Baan); }
    }
    return true;
}

// ---- Laying -------------------------------------------------------------------------------------------------------------------------------
// Do two pieces that click to each other lie in each other's way further on?
static bool Botst(const Stuk& a,const Stuk& b)
{
    thread_local Baanvak v,w; for(int i=0;i<Lijnen(a);i++) for(int j=0;j<Lijnen(b);j++) { Vak(a,i,v); Vak(b,j,w); for(size_t x=0;x<v.p.size();x+=2) for(size_t y=0;y<w.p.size();y+=2) { const Punt& p=v.p[x]; const Punt& q=w.p[y]; if(!Raakt(p,q)) continue;
        const bool naast=Lang(p.at-b.van.at)<.75 && Lang(q.at-b.van.at)<.75 && std::abs(Dot(p.op,q.op))>.2 && Dot(p.voor,q.voor)>-.3; if(!naast) return true; } }
    return false;
}

// Can he go on from here? To the left, to the right, straight on or up over something. A piece that ends with its nose against a wall is the end of the fun.
bool Racebaan::Verderop(const Kamer& k,const Eind& e,const Stuk& s,int niet) const
{
    static constexpr double weg[][4]={{.55,.55,0.,90.},{.55,-.55,0.,-90.},{.75,0.,0.,0.},{.8,.3,.32,45.},{.8,-.3,.32,-45.}}; const V3 f=Heen(e.yaw),r=Rechts(e.yaw);
    for(const auto& w:weg) { Stuk q; q.soort=Soort::Buig; q.van=e; q.naar={e.at+f*w[0]+r*w[1]+V3{0.,0.,w[2]},Rond1(e.yaw+w[3]*Graad)}; if(!Past(k,q,nullptr,niet)) continue; if(s.soort==Soort::Count) return true;
        // Nor through the piece itself that he is laying now.
        const V3 m=q.naar.at; bool raak=false; thread_local Baanvak v; for(int lijn=0;lijn<Lijnen(s) && !raak;lijn++) { Vak(s,lijn,v); for(size_t i=0;i<v.p.size() && !raak;i+=3) { const V3 d=v.p[i].at-m; raak=std::hypot(d.x,d.y)<.38 && std::abs(d.z)<Ruim+.03; } } if(!raak) return true; }
    return false;
}

Voorstel Racebaan::Proef(const Kamer& k,const Keus& wat,const V3& waar,double yaw) const
{
    Keus w=wat; w.maat=std::clamp(w.maat,0,Maten(w.soort)-1); struct Punt1 { double ver; int nr; bool achter; Eind e; }; std::vector<Punt1> bij;
    // The open end nearest to where he points; else a place of its own on the floor.
    for(size_t i=0;i<stukken.size();i++) for(const bool eruit:{true,false}) for(const Eind& e:eruit?Uit(stukken[i]):In(stukken[i])) {
        const V3 m=e.at+Heen(e.yaw)*(eruit?.35:-.35)-waar; const double d=std::hypot(m.x,m.y)+.4*std::abs(m.z)+(eruit?0.:.25); if(d<1.1 && Los(e,eruit)) bij.push_back({d,int(i),!eruit,e}); }
    std::stable_sort(bij.begin(),bij.end(),[](const Punt1& a,const Punt1& b) { return a.ver<b.ver; }); Voorstel eerste; bool is=false;
    for(size_t i=0;i<bij.size() && i<3;i++) { Voorstel v=Aan(k,w,bij[i].e,bij[i].achter,false); v.aan=bij[i].nr; if(v.goed) return v; if(!is) { eerste=v; is=true; } }
    if(is) { if(!bij[0].achter) Wijken(k,w,bij[0].nr,eerste); return eerste; }
    // On a grid, the way he looks; but with its nose to where there is room.
    const double r0=std::round(Rond1(yaw)/(Pi/4.))*(Pi/4.),C=.25; Voorstel nood; for(const double draai:{0.,45.,-45.,90.,-90.,135.,-135.,180.}) {
        const double r=Rond1(r0+draai*Graad); const Stuk los=Maak(w,{{0.,0.,0.},r}); const V3 mid=los.naar.at*.5; const double x=std::round((waar.x-mid.x)/C)*C,y=std::round((waar.y-mid.y)/C)*C;
        double z=-1.e9; for(const double u:{0.,.25,.5,.75,1.}) z=std::max(z,k.Vloer({x+los.naar.at.x*u,y+los.naar.at.y*u,waar.z+.12})); if(z<waar.z-.6) z=k.Vloer(waar+V3{0.,0.,.12});
        Voorstel v=Aan(k,w,{{x,y,z+Plat},r},false,true); if(v.goed && Verderop(k,v.stuk.naar,v.stuk)) return v; if(v.goed && !nood.goed) nood=v; if(!is) { eerste=v; is=true; } }
    return nood.goed?nood:eerste;
}

namespace
{
struct Poging { double hoog,draai,lang,moeite; };
const std::vector<Poging>& Pogingen()
{
    static const std::vector<Poging> alle=[] { std::vector<Poging> v; for(const double h:{0.,.12,.25,.4,.6,.85,1.1,1.4,-.25,-.5}) for(const double d:{0.,22.5,-22.5,45.,-45.,67.5,-67.5,90.,-90.,135.,-135.}) for(const double l:{1.,.65,1.35,1.8}) { const double m=std::abs(h)*1.3+(h<0.?.4:0.)+std::abs(d)/45.*.5+std::abs(l-1.)*.7; if(m>0.) v.push_back({h,d*Graad,l,m}); } std::stable_sort(v.begin(),v.end(),[](const Poging& a,const Poging& b) { return a.moeite<b.moeite; }); return v; }(); return alle;
}
// One end of a soft piece somewhere else. The chord turns with half of the turn, as in a bend.
bool Buigt(Stuk& s,bool achter,const Poging& p)
{
    const Eind vast=achter?s.naar:s.van; const V3 d=achter?s.van.at-s.naar.at:s.naar.at-s.van.at; const double draai=Rond1((achter?s.van.yaw:s.naar.yaw)-vast.yaw),c=std::cos(p.draai*.5),z=std::sin(p.draai*.5),nodig=std::abs(d.z+p.hoog)/.62,lang=std::hypot(d.x,d.y); if(p.lang*lang<std::min(nodig,lang*1.8)*.8) return false;
    Eind e; e.at=vast.at+V3{d.x*c-d.y*z,d.x*z+d.y*c,0.}*p.lang+V3{0.,0.,d.z+p.hoog}; e.yaw=Rond1(vast.yaw+draai+p.draai); (achter?s.van:s.naar)=Kort(e); return true;
}
}

// Nothing goes there any more: then the last piece makes room, if it is a soft one, and the new one goes on from where that ends now.
bool Racebaan::Wijken(const Kamer& k,const Keus& w,int nr,Voorstel& v) const
{
    const Stuk& oud=stukken[size_t(nr)]; if(!Buigbaar(oud.soort) || !Los(oud.naar,true)) return false;
    for(const Poging& p:Pogingen()) { Stuk s=oud; if(!Buigt(s,false,p) || !Past(k,s,nullptr,nr)) continue; Keus q=w; for(const bool om:{false,true}) { q.links=w.links!=om; const Stuk n=Maak(q,s.naar); if(!Past(k,n,nullptr,nr) || Botst(s,n)) continue; bool door=true; for(const Eind& e:Uit(n)) door=door && Verderop(k,e,n,nr); if(!door) continue; v=Voorstel{}; v.goed=true; v.stuk=n; v.aan=v.wijkt=nr; v.weg=s; v.moeite=4.+p.moeite; return true; } }
    return false;
}

// This piece against this end: as it is, or with the least change that makes it fit and leaves him room to go on.
Voorstel Racebaan::Aan(const Kamer& k,const Keus& w,const Eind& aan,bool achter,bool los) const
{
    // Built backwards when it goes before a road: the piece as it is, moved until its end lies there.
    const auto zet=[&](const Keus& q) { Stuk s=Maak(q,aan); if(!achter) return s; const Stuk o=Maak(q,{{0.,0.,0.},0.}); const double y=Rond1(aan.yaw-o.naar.yaw); const V3 d=Heen(y)*o.naar.at.x+Rechts(y)*o.naar.at.y; s=Maak(q,{{aan.at.x-d.x,aan.at.y-d.y,aan.at.z-o.naar.at.z},y}); s.naar=Kort(aan); return s; };
    Voorstel uit; uit.achteruit=achter; Mis mis=Mis::Niets,eerste=Mis::Niets;
    const auto proef=[&](const Stuk& s,double moeite,const Stuk* eerst=nullptr) {
        if(!Past(k,s,&mis) || (eerst && Botst(*eerst,s))) { if(eerste==Mis::Niets) eerste=mis; return false; }
        uit.stuk=s; uit.goed=true; uit.moeite=moeite; uit.tussen=eerst!=nullptr; if(eerst) uit.eerst=*eerst; if(achter || los) return true; bool door=true; for(const Eind& e:Uit(s)) door=door && Verderop(k,e,s); if(door) return true; mis=Mis::Dicht; uit.goed=false; return false; };
    const Stuk eigen=zet(w); const auto klaar=[&] { uit=Voorstel{}; uit.achteruit=achter; uit.stuk=eigen; uit.mis=eerste; return uit; };
    if(proef(eigen,0.)) return uit;
    if(!Buigbaar(w.soort)) {
        // It does not bend: another side of it, a bend before it, or a smaller one, before it says no.
        Keus q=w; q.links=!w.links; if(proef(zet(q),1.)) return uit; if(los) return klaar();
        static constexpr double weg[][4]={{.75,.3,0.,45.},{.75,-.3,0.,-45.},{.6,.6,0.,90.},{.6,-.6,0.,-90.},{.9,0.,.37,0.},{.85,.32,.37,45.},{.85,-.32,.37,-45.},{.8,.8,.37,90.},{.8,-.8,.37,-90.},{.3,1.05,0.,135.},{.3,-1.05,0.,-135.}};
        if(!achter) for(const auto& g:weg) { Stuk b; b.soort=Soort::Buig; b.kleur=uint8_t(w.kleur); b.van=Kort(aan); b.naar=Kort({aan.at+Heen(aan.yaw)*g[0]+Rechts(aan.yaw)*g[1]+V3{0.,0.,g[2]},Rond1(aan.yaw+g[3]*Graad)}); if(!Past(k,b)) continue; if(proef(Maak(w,b.naar),1.5,&b)) return uit; q=w; q.links=!w.links; if(proef(Maak(q,b.naar),1.6,&b)) return uit; }
        for(int m=w.maat-1;m>=0;m--) for(const bool om:{false,true}) { q.maat=m; q.links=w.links!=om; if(proef(zet(q),2.+w.maat-m)) return uit; }
        if(w.soort==Soort::Lift && !achter) for(double h:{1.1,.5}) { Stuk s=eigen; s.naar.at.z=Kort(s.van.at.z+h); if(proef(s,3.)) return uit; }
        return klaar();
    }
    if(!achter) {
        // Its far end near an open one: it bends to it.
        double dicht=.95; Stuk naar=eigen; bool is=false; for(const Stuk& o:stukken) for(const Eind& e:In(o)) { const double d=Lang(e.at-eigen.naar.at)+.5*std::abs(Rond1(e.yaw-eigen.naar.yaw)); if(d<dicht && Los(e,false)) { Stuk s=eigen; s.naar=e; if(Past(k,s)) { dicht=d; naar=s; is=true; } } }
        if(is) { uit.stuk=naar; uit.goed=uit.sluit=true; return uit; }
        // Over a rug and off it: whatever lies on the floor stays on the floor.
        Stuk s=eigen; const double onder=k.Vloer(eigen.van.at+V3{0.,0.,.05}),daar=k.Vloer(eigen.naar.at+V3{0.,0.,.10}); if(w.soort!=Soort::Helling && eigen.van.at.z-onder<.06 && std::abs(daar+Plat-eigen.naar.at.z)<.12) { s.naar.at.z=Kort(daar+Plat); if(proef(s,0.)) return uit; }
    }
    // It bends along: a little aside, up over it, shorter or longer, until it can. The least change first.
    for(const Poging& p:Pogingen()) if(Stuk s=eigen;Buigt(s,achter,p) && proef(s,p.moeite)) return uit;
    return klaar();
}

int Racebaan::Leg(const Kamer& k,const Voorstel& v)
{
    if(!v.goed || int(stukken.size())+(v.tussen?2:1)>Meest) return 0;
    Laag laag; if(v.wijkt>=0) { laag.wijkt=v.wijkt; laag.was=stukken[size_t(v.wijkt)]; stukken[size_t(v.wijkt)]=v.weg; }
    int erbij=1; if(v.tussen) { stukken.push_back(v.eerst); ++erbij; } stukken.push_back(v.stuk); Reken(); Zoeken(k,erbij); laag.n=erbij; lagen.push_back(laag); ++versie; Reken(&k); return erbij;
}

// Ends that lie near each other find each other.
void Racebaan::Zoeken(const Kamer& k,int& erbij)
{
    for(int keer=0;keer<3 && int(stukken.size())<Meest;keer++) {
        std::vector<Eind> uit,in; for(const Stuk& s:stukken) { for(const Eind& e:Uit(s)) if(Los(e,true)) uit.push_back(e); for(const Eind& e:In(s)) if(Los(e,false)) in.push_back(e); }
        double best=1.75; Stuk b; bool is=false;
        for(const Eind& a:uit) for(const Eind& c:in) { const V3 d=c.at-a.at; const double l=Lang(d); if(l>=1.75 || Dot(d,Heen(a.yaw))<.1*l || Dot(d,Heen(c.yaw))<.1*l) continue; const double m=l+.35*std::abs(Rond1(a.yaw-c.yaw)); if(m>=best) continue; Stuk s; s.soort=Soort::Buig; s.van=a; s.naar=c; s.kleur=stukken.back().kleur; if(l>.24 && Past(k,s)) { best=m; b=s; is=true; } }
        if(!is) return;
        stukken.push_back(b); ++erbij; Reken();
    }
}

bool Racebaan::Terug(const Kamer& k)
{
    if(lagen.empty() || stukken.empty()) return false;
    const Laag l=lagen.back(); lagen.pop_back(); stukken.resize(stukken.size()-size_t(std::min(l.n,int(stukken.size())))); if(l.wijkt>=0 && l.wijkt<int(stukken.size())) stukken[size_t(l.wijkt)]=l.was; ++versie; Reken(&k); return true;
}
bool Racebaan::Haal(const Kamer& k,int stuk)
{
    if(stuk<0 || stuk>=int(stukken.size())) return false;
    int at=0; for(size_t i=0;i<lagen.size();i++) { at+=lagen[i].n; if(stuk<at) { if(--lagen[i].n==0) lagen.erase(lagen.begin()+long(i)); break; } } for(Laag& l:lagen) l.wijkt=-1;
    stukken.erase(stukken.begin()+stuk); ++versie; Reken(&k); return true;
}
void Racebaan::Leeg() { stukken.clear(); lagen.clear(); ++versie; Reken(); }

// One press and it is round: from an open end it looks for a way back to an open beginning, out of short pieces, past the furniture and over whatever lies in between.
bool Racebaan::Rondmaken(const Kamer& k,int zoeken)
{
    if(start<0 || Gesloten() || int(stukken.size())>=Meest-24) return false;
    // From an open end where his car really comes, to an open beginning from where it comes there again: then he drives on for ever. The way back to where the ride begins goes first.
    const int n=int(banen.size()); const auto loopt=[&](int van,bool na) { std::vector<char> er(static_cast<size_t>(n),0); std::vector<int> rij{van}; er[size_t(van)]=1; for(size_t i=0;i<rij.size();i++) for(const int q:na?banen[size_t(rij[i])].na:banen[size_t(rij[i])].voor) if(!er[size_t(q)]) { er[size_t(q)]=1; rij.push_back(q); } return er; };
    const auto eind=[&](int baan,bool uit) { const Baanvak& v=banen[size_t(baan)]; const Stuk& s=stukken[size_t(v.stuk)]; const std::vector<Eind> e=uit?Uit(s):In(s); return e[std::min(e.size()-1,size_t(v.lijn))]; };
    std::vector<std::pair<double,std::pair<Eind,Eind>>> paren; const std::vector<char> komt=loopt(start,true);
    for(int a=0;a<n;a++) if(komt[size_t(a)] && banen[size_t(a)].na.empty()) { const std::vector<char> terug=loopt(a,false); for(int c=0;c<n;c++) if(terug[size_t(c)] && banen[size_t(c)].voor.empty()) { const Eind u=eind(a,true),i=eind(c,false); paren.push_back({Lang(u.at-i.at)+.3*std::abs(Rond1(u.yaw-i.yaw))-(c==start?1.5:0.),{u,i}}); } }
    std::sort(paren.begin(),paren.end(),[](const auto& x,const auto& y) { return x.first<y.first; }); if(paren.size()>5) paren.resize(5);
    for(size_t i=0;i<paren.size();i++) if(Weg(k,paren[i].second.first,paren[i].second.second,i?zoeken/3:zoeken)) return Gesloten();
    return false;
}
bool Racebaan::Weg(const Kamer& k,const Eind& begin,const Eind& doel,int zoeken)
{
    struct Knoop { Eind e; int van; double weg; Stuk s; }; struct Open1 { double kost; int knoop; bool operator<(const Open1& o) const { return kost>o.kost; } };
    std::vector<Knoop> al{{begin,-1,0.,{}}}; std::priority_queue<Open1> rij; std::unordered_set<long long> gezien;
    const auto rest=[&](const Eind& e) { const V3 d=doel.at-e.at; const double l=std::hypot(d.x,d.y); return std::hypot(l,1.7*d.z)+.45*(l>.05?std::abs(Rond1(e.yaw-std::atan2(d.y,d.x)))+std::abs(Rond1(doel.yaw-std::atan2(d.y,d.x))):0.); };
    const auto sleutel=[](const Eind& e) { return ((((long long)std::floor(e.at.x/.2)+4096)*8192+(long long)std::floor(e.at.y/.2)+4096)*512+(long long)std::floor(e.at.z/.2)+64)*16+(long long)std::lround(Rond1(e.yaw)/(Pi/8.)+8.)%16; };
    rij.push({rest(begin),0}); static const Keus werk[]={{Soort::Recht,1,false},{Soort::Recht,0,false},{Soort::Bocht,0,false},{Soort::Bocht,0,true},{Soort::Bocht,1,false},{Soort::Bocht,1,true},{Soort::Helling,1,false},{Soort::Helling,1,true},{Soort::Helling,0,false},{Soort::Helling,0,true}};
    int last=-1; Stuk sluit; while(!rij.empty() && zoeken-->0) {
        const int nr=rij.top().knoop; rij.pop(); const Knoop at=al[size_t(nr)]; if(!gezien.insert(sleutel(at.e)).second) continue;
        if(const V3 d=doel.at-at.e.at;Lang(d)<2.2 && Lang(d)>.24 && Dot(d,Heen(at.e.yaw))>.2*Lang(d) && Dot(d,Heen(doel.yaw))>.2*Lang(d)) { sluit=Stuk{}; sluit.soort=Soort::Buig; sluit.van=at.e; sluit.naar=doel; if(Past(k,sluit)) { last=nr; break; } }
        int diep=0; for(int q=nr;q>=0;q=al[size_t(q)].van) ++diep; if(diep>40) continue;
        for(const Keus& w:werk) { Knoop n; n.s=Maak(w,at.e); n.e=n.s.naar; if(gezien.count(sleutel(n.e)) || !Past(k,n.s)) continue; n.van=nr; n.weg=at.weg+Lang(n.e.at-at.e.at)+(w.soort==Soort::Recht?0.:.12)+(w.maat==0?.05:0.); al.push_back(n); rij.push({n.weg+1.15*rest(n.e),int(al.size())-1}); }
    }
    if(last<0) return false;
    std::vector<Stuk> weg{sluit}; for(int q=last;q>0;q=al[size_t(q)].van) weg.push_back(al[size_t(q)].s); std::reverse(weg.begin(),weg.end());
    // It never looked whether its own pieces lie in each other's way: one by one, and all of it back when one of them does.
    const size_t was=stukken.size(); const int kleur=stukken.back().kleur; for(Stuk& s:weg) { s.kleur=uint8_t(kleur); if(!Past(k,s)) { stukken.resize(was); Reken(&k); return false; } stukken.push_back(s); Reken(); }
    int erbij=int(weg.size()); Zoeken(k,erbij); Laag l; l.n=erbij; lagen.push_back(l); ++versie; Reken(&k); return true;
}

// ---- What he built, in one line of text. ----------------------------------------------------------------------------------------------------
std::string Racebaan::Tekst() const
{
    std::string t="1"; char s[160]; size_t i=0; for(const Laag& l:lagen) { for(int j=0;j<l.n && i<stukken.size();j++,i++) { const Stuk& q=stukken[i]; const auto mm=[](double v) { return std::lround(v*1000.); }; const auto gr=[](double v) { const long g=std::lround(v/Graad*100.); return g==-18000?18000:g; };
        std::snprintf(s,sizeof s,";%d,%d,%d,%d,%d,%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld",j?1:0,int(q.soort),int(q.maat),int(q.links),int(q.kleur),mm(q.van.at.x),mm(q.van.at.y),mm(q.van.at.z),gr(q.van.yaw),mm(q.naar.at.x),mm(q.naar.at.y),mm(q.naar.at.z),gr(q.naar.yaw)); t+=s; } }
    return t;
}
bool Racebaan::Lees(const std::string& t)
{
    std::vector<Stuk> s; std::vector<int> l; size_t at=t.find(';'); if(t.empty() || t[0]!='1') return false;
    while(at!=std::string::npos && s.size()<size_t(Meest)) {
        int m,a,b,c,d; long v[8]; if(std::sscanf(t.c_str()+at,";%d,%d,%d,%d,%d,%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld",&m,&a,&b,&c,&d,v,v+1,v+2,v+3,v+4,v+5,v+6,v+7)!=13) break;
        at=t.find(';',at+1); if(a<0 || a>=Soorten) continue;      // a piece of a later game: the others lie there all the same
        Stuk q; q.soort=Soort(a); q.maat=uint8_t(std::clamp(b,0,Maten(q.soort)-1)); q.links=c!=0; q.kleur=uint8_t(d); q.van=Kort(Eind{{v[0]*.001,v[1]*.001,v[2]*.001},double(v[3])*.01*Graad}); q.naar=Kort(Eind{{v[4]*.001,v[5]*.001,v[6]*.001},double(v[7])*.01*Graad});
        if(q.soort==Soort::Sprong && !Springt(q).goed) continue;
        if(m && !l.empty()) ++l.back(); else l.push_back(1);
        s.push_back(q);
    }
    stukken=std::move(s); lagen.assign(l.size(),{}); for(size_t i=0;i<l.size();i++) lagen[i].n=l[i]; ++versie; Reken(); return true;
}

// ---- The road -----------------------------------------------------------------------------------------------------------------------------
Punt Racebaan::Op(const Plek& at) const
{
    const Baanvak& b=banen[size_t(at.baan)]; const int n=int(b.p.size())-1; const double q=std::clamp(at.s/b.stap,0.,double(n)); const int i=std::min(n-1,int(q)); const double u=q-i,v=1.-u; const Punt& a=b.p[size_t(i)]; const Punt& c=b.p[size_t(i+1)]; Punt p=u<.5?a:c;
    // Between two points as a curve, not as a line: at eighty centimetres above the carpet one sees every corner.
    const double h0=(1.+2.*u)*v*v,h1=u*v*v*b.stap,h2=u*u*(3.-2.*u),h3=-u*u*v*b.stap; const auto mix=[&](double x,double y) { return x*v+y*u; };
    p.at=a.at*h0+a.gang*h1+c.at*h2+c.gang*h3; p.voor=Een(a.voor*v+c.voor*u); p.op=a.op*v+c.op*u; p.op=Een(p.op-p.voor*Dot(p.op,p.voor)); p.gang=Een(a.gang*v+c.gang*u); p.bocht=mix(a.bocht,c.bocht); p.half=mix(a.half,c.half); p.nodig=mix(a.nodig,c.nodig); p.hoogst=mix(a.hoogst,c.hoogst);
    p.kalm=a.kalm*v+c.kalm*u; p.k=mix(a.k,c.k); p.arm=mix(a.arm,c.arm); p.zij=mix(a.zij,c.zij); p.hoog=mix(a.hoog,c.hoog); p.toon=mix(a.toon,c.toon); return p;
}

void Racebaan::Reken(const Kamer* k)
{
    banen.clear(); start=-1; hokken.assign(1024,{});
    for(size_t i=0;i<stukken.size();i++) for(int l=0;l<Lijnen(stukken[i]);l++) { Baanvak b; b.stuk=int(i); b.lijn=l; Vak(stukken[i],l,b); banen.push_back(std::move(b)); }
    const int n=int(banen.size()); if(!n) return;
    for(int a=0;a<n;a++) for(int c=0;c<n;c++) { const Baanvak& u=banen[size_t(a)]; const Baanvak& v=banen[size_t(c)]; if(Lang(u.p.back().at-v.p.front().at)<.02 && Dot(u.p.back().voor,v.p.front().voor)>.998) { banen[size_t(a)].na.push_back(c); banen[size_t(c)].voor.push_back(a); } }
    // From where one can go on for ever: whatever leads nowhere falls away until nothing falls any more.
    for(Baanvak& b:banen) b.rond=true;
    for(bool weer=true;weer;) { weer=false; for(Baanvak& b:banen) if(b.rond) { bool ja=false; for(const int q:b.na) ja|=banen[size_t(q)].rond; if(!ja) { b.rond=false; weer=true; } } }
    // A ride begins at the launcher; without one where the road begins; and when it is round, at the first piece he laid of it.
    for(int a=0;a<n && start<0;a++) if(stukken[size_t(banen[size_t(a)].stuk)].soort==Soort::Lanceer && banen[size_t(a)].rond) start=a;
    for(int a=0;a<n && start<0;a++) if(stukken[size_t(banen[size_t(a)].stuk)].soort==Soort::Lanceer) start=a;
    for(int a=0;a<n && start<0;a++) if(banen[size_t(a)].rond) start=a;
    for(int a=0;a<n && start<0;a++) if(banen[size_t(a)].voor.empty()) start=a;
    if(start<0) start=0;
    // How far it still is to the start.
    for(Baanvak& b:banen) b.tot=1.e9;
    banen[size_t(start)].tot=0.; for(int keer=0;keer<n;keer++) { bool weer=false; for(int a=0;a<n;a++) for(const int q:banen[size_t(a)].na) if(const double t=banen[size_t(a)].lang+(q==start?0.:banen[size_t(q)].tot);a!=start && t<banen[size_t(a)].tot-1.e-9) { banen[size_t(a)].tot=t; weer=true; } if(!weer) break; }

    omloop=banen[size_t(start)].lang; { double kort=1.e9; for(const int q:banen[size_t(start)].na) kort=std::min(kort,q==start?0.:banen[size_t(q)].tot); if(kort<1.e8) omloop+=kort; else { omloop=0.; for(const Baanvak& b:banen) omloop+=b.lang; } }

    // Leaning into the bends: from how sharp they are, made soft along the road, across the joints. The road is lifted a little, so that its low side stays above the floor.
    constexpr int W=16; std::vector<std::vector<double>> hel(static_cast<size_t>(n)),krom(static_cast<size_t>(n));
    for(int a=0;a<n;a++) for(const Punt& p:banen[size_t(a)].p) { hel[size_t(a)].push_back(p.soort&(Rond|Draait|Heft|Kruist|Splitst|Vlucht|Lanceert)?0.:std::clamp(p.bocht*.42,-.42,.42)); krom[size_t(a)].push_back(p.bocht); }
    const auto rondom=[&](const std::vector<std::vector<double>>& v,int a,int i) { const int m=int(v[size_t(a)].size())-1; if(i>=0 && i<=m) return v[size_t(a)][size_t(i)]; const auto& buur=i<0?banen[size_t(a)].voor:banen[size_t(a)].na; if(buur.empty()) return 0.; const auto& o=v[size_t(buur.front())]; const int q=int(o.size())-1; return o[size_t(i<0?std::max(0,q+i):std::min(q,i-m))]; };
    static const std::array<double,2*W+1> zacht=[] { std::array<double,2*W+1> g{}; double som=0.; for(int j=-W;j<=W;j++) som+=g[size_t(j+W)]=std::exp(-.5*j*j/36.); for(double& q:g) q/=som; return g; }();
    std::vector<std::vector<double>> hoek(static_cast<size_t>(n)); std::vector<std::vector<Punt>> vlak(static_cast<size_t>(n));
    for(int a=0;a<n;a++) { Baanvak& b=banen[size_t(a)]; for(int i=0;i<int(b.p.size());i++) { double h=0.,c=0.; for(int j=-W;j<=W;j++) { h+=zacht[size_t(j+W)]*rondom(hel,a,i+j); c+=zacht[size_t(j+W)]*rondom(krom,a,i+j); } Punt& p=b.p[size_t(i)]; if(!(p.soort&(Rond|Draait|Heft))) p.bocht=c; hoek[size_t(a)].push_back(h); } vlak[size_t(a)]=b.p; }
    const auto leun=[&] {
        hokken.assign(1024,{}); for(int a=0;a<n;a++) { Baanvak& b=banen[size_t(a)]; for(int i=0;i<int(b.p.size());i++) { Punt& p=b.p[size_t(i)]; p=vlak[size_t(a)][size_t(i)]; if(const double h=hoek[size_t(a)][size_t(i)];std::abs(h)>=1.e-4) { const V3 r=Kruis(p.op,p.voor); p.til=p.half*std::abs(std::sin(h)); p.at=p.at+p.op*p.til; p.op=Een(p.op*std::cos(h)+r*std::sin(h)); }
            hokken[Hoknr(int(std::floor(p.at.x/.5)),int(std::floor(p.at.y/.5)),int(std::floor(p.at.z/.5)))].push_back({a,i}); } } };
    leun();
    // Beside a wall, under a table or against another road there is no room to lean: there it stays flatter, and it begins to do so well before.
    if(k) for(int keer=0;keer<5;keer++) {
        std::vector<std::vector<double>> g(static_cast<size_t>(n)); for(int a=0;a<n;a++) g[size_t(a)].assign(banen[size_t(a)].p.size(),9.); bool krap=false;
        for(int a=0;a<n;a++) { const Baanvak& b=banen[size_t(a)]; for(int i=0;i<int(b.p.size());i++) {
            const double h=std::abs(hoek[size_t(a)][size_t(i)]); const Punt& p=b.p[size_t(i)]; bool mis=h>1.e-4 && (!Open(*k,p,false,i) || !Tussen(*k,b.p[size_t(std::max(0,i-1))],p));
            if(!mis) Rondom(p.at,.62,[&](int q,int,const Punt& o) { if(mis || banen[size_t(q)].stuk==b.stuk || (h<=.01 && std::abs(o.op.z-p.op.z)<.001) || !Raakt(p,o,.03)) return; mis=!Buren(stukken[size_t(b.stuk)],stukken[size_t(banen[size_t(q)].stuk)],p,o); });
            if(mis) { krap=true; Langs(banen,a,i,.9,[&](int q,int j,double d) { d=std::max(0.,d-.12); double& x=g[size_t(q)][size_t(j)]; x=std::min(x,(keer?0.:.35*h)+.9*d*d); }); } } }
        if(!krap) break;
        for(int a=0;a<n;a++) for(size_t i=0;i<g[size_t(a)].size();i++) { double& h=hoek[size_t(a)][i]; h=std::clamp(h,-g[size_t(a)][i],g[size_t(a)][i]); }
        leun();
    }
    Snelheden(); Kijklijn(k);
}

// How fast he has to be to get through what comes, and how fast the road lets him.
void Racebaan::Snelheden()
{
    for(Baanvak& b:banen) {
        const Stuk& s=stukken[size_t(b.stuk)]; const int m=int(b.p.size());
        if(s.soort==Soort::Lus) { double top=-1.e9; for(const Punt& p:b.p) top=std::max(top,p.at.z); const double t=1.35*Zwaar*Lusmaat(s.maat); for(Punt& p:b.p) p.nodig=std::sqrt(t+1.7*Zwaar*(top-p.at.z)); for(Punt& p:b.p) p.hoogst=std::max(3.7,p.nodig*1.1); }
        if(s.soort==Soort::Kurk) for(Punt& p:b.p) { p.nodig=2.1; p.hoogst=3.5; }
        if(s.soort==Soort::Sprong) { const Sprongvorm v=Springt(s); const double vh=std::max(1.5,std::sqrt(Zwaar/(2.*std::max(.05,v.q)))); for(Punt& p:b.p) { p.nodig=vh/std::max(.4,std::hypot(p.voor.x,p.voor.y)); p.hoogst=p.nodig*1.75; } }
        if(s.soort==Soort::Lift) { const double H=std::abs(s.naar.at.z-s.van.at.z),vol=std::min(3.4,1.5+.32*H); for(int i=0;i<m;i++) { const double in=std::min(i,m-1-i)*b.stap,v=1.25+(vol-1.25)*Zacht((in-.45)/std::min(1.6,.35*b.lang)); b.p[size_t(i)].hoogst=v; b.p[size_t(i)].nodig=v*.9; } }
    }
    const int n=int(banen.size());
    // The bend: what keeps him on the road, and over a longer piece what an eye can follow.
    for(int a=0;a<n;a++) {
        Baanvak& b=banen[size_t(a)]; const int m=int(b.p.size())-1; std::vector<double> som(size_t(m+2),0.); for(int i=0;i<=m;i++) som[size_t(i+1)]=som[size_t(i)]+std::abs(b.p[size_t(i)].bocht)*b.stap;
        const auto draai=[&](int van,int tot) { double t=som[size_t(std::min(m,tot)+1)]-som[size_t(std::max(0,van))]; const auto buur=[&](const std::vector<int>& bij,double over,bool na) { int q=bij.empty()?-1:bij.front(); double s=0.; for(int keer=0;q>=0 && over>0. && keer<8;keer++) { const Baanvak& o=banen[size_t(q)]; const int l=int(o.p.size())-1; for(int i=0;i<=l && over>0.;i+=2) { s+=std::abs(o.p[size_t(na?i:l-i)].bocht)*2.*o.stap; over-=2.*o.stap; } const auto& v=na?o.na:o.voor; q=v.empty()?-1:v.front(); } return s; }; if(van<0) t+=buur(b.voor,-van*b.stap,false); if(tot>m) t+=buur(b.na,(tot-m)*b.stap,true); return t; };
        const int R=int(1.5/b.stap); for(int i=0;i<=m;i++) { Punt& p=b.p[size_t(i)]; if(p.soort&Vast) continue; const double k=std::abs(p.bocht); double v=k>.05?std::sqrt(9.5/k):9.; if(i%4==0 || i==m) { const double w=draai(i-R,i+R)/3.; if(w>.3) v=std::min(v,2.1/w); } else v=std::min(v,b.p[size_t(i-1)].hoogst); p.hoogst=std::min(p.hoogst,std::max(1.4,v)); }
    }
    // Over a bridge not so fast that he would leave the road, or the lens has to leap over it.
    for(Baanvak& b:banen) { const int m=int(b.p.size())-1; for(int i=0;i<=m;i++) { Punt& p=b.p[size_t(i)]; if(p.soort&(Rond|Draait|Vlucht|Heft)) continue; const Punt& x=b.p[size_t(std::max(0,i-3))]; const Punt& y=b.p[size_t(std::min(m,i+3))]; const double bol=std::abs(y.voor.z-x.voor.z)/std::max(b.stap,Lang(y.at-x.at)); if(bol>.3) p.hoogst=std::min(p.hoogst,std::max(1.6,std::sqrt(9./bol))); } }
    // What comes is known before it is there: enough speed at the foot of a loop, and not too much at a sharp bend. Across the joints, until nothing changes.
    for(int keer=0;keer<12;keer++) {
        bool weer=false; for(int a=n-1;a>=0;a--) { Baanvak& b=banen[size_t(a)]; double nodig=0.,hoogst=9.; if(!b.na.empty()) { hoogst=0.; for(const int q:b.na) { nodig=std::max(nodig,banen[size_t(q)].p.front().nodig); hoogst=std::max(hoogst,banen[size_t(q)].p.front().hoogst); } }
            for(int i=int(b.p.size())-1;i>=0;i--) { Punt& p=b.p[size_t(i)]; const double x=std::sqrt(std::max(0.,nodig*nodig-2.*9.*b.stap)),y=std::sqrt(hoogst*hoogst+2.*4.5*b.stap); if(x>p.nodig+1.e-6) { p.nodig=x; weer=true; } if(y<p.hoogst-1.e-6) { p.hoogst=y; weer=true; } nodig=p.nodig; hoogst=p.hoogst; } }
        if(!weer) break;
    }
    for(Baanvak& b:banen) for(Punt& p:b.p) p.hoogst=std::max(p.hoogst,p.nodig*1.02);
}

// The road for the lens. Past a loop it goes straight on beside it, through a corkscrew along its middle; and near such a thing the lens stays further back and to the side.
void Racebaan::Kijklijn(const Kamer* k)
{
    const int n=int(banen.size()); struct Toont { double w=0.,arm=0.,zij=0.,hoog=0.,som=0.,naar=0.; V3 mid; }; std::vector<std::vector<Toont>> t(static_cast<size_t>(n));
    for(int a=0;a<n;a++) { Baanvak& b=banen[size_t(a)]; const Stuk& s=stukken[size_t(b.stuk)]; t[size_t(a)].resize(b.p.size()); const int m=int(b.p.size())-1; for(int i=0;i<=m;i++) { Punt& p=b.p[size_t(i)]; const double u0=double(i)/m; double u=u0; if(s.soort==Soort::Lus) { const double h=std::min(2.6,b.lang/std::max(.1,Lang(s.naar.at-s.van.at))); u=u0*u0*(3.-2.*u0)+h*(u0*(1.-u0)*(1.-u0)-u0*u0*(1.-u0)); }      // past a loop the lens does not brake all at once
        p.kalm=s.soort==Soort::Sprong?V3{p.at.x,p.at.y,.55*p.at.z+.45*(s.van.at.z+(s.naar.at.z-s.van.at.z)*Zacht(u))}:s.soort==Soort::Lus?s.van.at+(s.naar.at-s.van.at)*u:s.soort==Soort::Kurk?s.van.at+(s.naar.at-s.van.at)*u:s.soort==Soort::Lift?V3{p.at.x,p.at.y,s.van.at.z}:p.at; p.k=i?b.p[size_t(i-1)].k+Lang(p.kalm-b.p[size_t(i-1)].kalm):0.; } }
    for(int a=0;a<n;a++) {
        const Baanvak& b=banen[size_t(a)]; const Stuk& s=stukken[size_t(b.stuk)]; if(s.soort!=Soort::Lus && s.soort!=Soort::Kurk && s.soort!=Soort::Sprong) continue; const bool sprong=s.soort==Soort::Sprong;
        const bool lus=s.soort==Soort::Lus; const V3 f=Heen(s.van.yaw),r=Rechts(s.van.yaw); const double R=lus?Lusmaat(s.maat):.42; const V3 mid=(s.van.at+s.naar.at)*.5+V3{0.,0.,R};
        // Beside it, on the side where there is room: from there he is seen all the way round.
        double arm=lus?.35*R+.55:sprong?1.25:.95,zij=0.,hoog=lus?.62*R+.18:sprong?.36:.50;
        // On the outside of the bend that comes after it, and of the one before: on the inside he would drive round the lens.
        double bocht=0.; for(const bool na:{true,false}) { double over=2.6; int q=-1; for(int keer=0;keer<8 && over>0.;keer++) { const std::vector<int>& bij=q<0?(na?b.na:b.voor):(na?banen[size_t(q)].na:banen[size_t(q)].voor); if(bij.empty()) break; q=bij.front(); const Baanvak& o=banen[size_t(q)]; const int l=int(o.p.size())-1; for(int i=0;i<=l && over>0.;i++,over-=o.stap) if(!(o.p[size_t(na?i:l-i)].soort&(Rond|Draait))) bocht+=o.p[size_t(na?i:l-i)].bocht*o.stap*(na?1.:.6); } }
        if(lus) { double best=-1.; for(const double kant:{Kant(s),-Kant(s)}) for(const double ver:{1.,.8,.62}) { const double z=kant*(1.35*R+.55)*ver; double goed=ver+(kant==Kant(s)?.04:0.)-1.2*std::clamp(kant*bocht,-.6,.6); if(k) { const V3 oog=s.van.at-f*arm+r*z+V3{0.,0.,hoog}; const V3 d=mid-oog; for(int i=0;i<=16 && goed>0.;i++) if(!k->Vrij(oog+d*(i/16.*.8)) || !k->Vrij(oog+V3{0.,0.,.05}) || !k->Vrij(oog-r*(kant*.1*i*std::abs(z)/1.6))) goed=0.; } if(goed>best) { best=goed; zij=z; } } if(best<=0.) zij=0.; }
        const auto zet=[&](int baan,int i,double w) { Toont& q=t[size_t(baan)][size_t(i)]; w=Zacht(w); if(w<=0.) return; q.w=std::max(q.w,w); q.som+=w; q.arm+=w*arm; q.zij+=w*zij; q.hoog+=w*hoog; q.mid=q.mid+mid*w; q.naar+=sprong?0.:w; };
        for(int i=0;i<int(b.p.size());i++) zet(a,i,1.);
        for(const bool na:{false,true}) { const double ver=sprong?1.5:na?2.3:2.1; std::vector<std::pair<int,double>> rij; for(const int q:na?b.na:b.voor) rij.push_back({q,0.}); for(size_t j=0;j<rij.size() && j<40;j++) { const auto [q,d0]=rij[j]; const Baanvak& o=banen[size_t(q)]; const int l=int(o.p.size())-1; for(int i=0;i<=l;i++) { const double d=d0+(na?i:l-i)*o.stap; if(d<ver) zet(q,i,1.-d/ver); } if(d0+o.lang<ver) for(const int x:na?o.na:o.voor) rij.push_back({x,d0+o.lang}); } }
    }
    for(int a=0;a<n;a++) for(size_t i=0;i<banen[size_t(a)].p.size();i++) {
        Punt& p=banen[size_t(a)].p[i]; const Toont& q=t[size_t(a)][i]; p.toon=0.; p.arm=.72; p.hoog=.25; p.zij=0.; if(q.som>0.) { p.toon=q.w*q.naar/q.som; p.arm+=q.w*(q.arm/q.som-.72); p.hoog+=q.w*(q.hoog/q.som-.25); p.zij=q.w*q.zij/q.som; p.midden=q.mid*(1./q.som); }
    }
    if(!k) return;
    // A limit that he sees coming: it begins well before the wall and bends towards it, also across the joints, so that the lens need not brake.
    std::vector<std::vector<double>> g(static_cast<size_t>(n)); const auto leeg=[&] { for(int a=0;a<n;a++) g[size_t(a)].assign(banen[size_t(a)].p.size(),9.); };
    const auto grens=[&](int a,int i,double m,double krom,double reik) { Langs(banen,a,i,reik,[&](int q,int j,double d) { d=std::max(0.,d-.10); double& x=g[size_t(q)][size_t(j)]; x=std::min(x,m+.5*krom*d*d); }); };
    // Over a crest and at the landing of a jump the road itself would come between them: there it goes higher, and begins to rise well before.
    leeg(); for(int a=0;a<n;a++) std::fill(g[size_t(a)].begin(),g[size_t(a)].end(),0.);
    for(int a=0;a<n;a++) { const Baanvak& b=banen[size_t(a)]; for(int i=0;i<int(b.p.size());i+=4) {
        const Punt& p=b.p[size_t(i)]; Auto x; x.plek={a,i*b.stap}; x.at=p.at; V3 naar,doel; double helt=0.,h=0.; Kijker::Wil(*this,x,0.,naar,doel,helt); const V3 hij=p.at+p.op*.10,op{0.,0.,1.};
        const V3 weg=V3{naar.x-hij.x,naar.y-hij.y,0.}*(.35/std::max(.3,std::hypot(naar.x-hij.x,naar.y-hij.y)));
        while(h<1.2 && (Dicht(naar+op*h,hij) || Dicht(naar+weg+op*h,hij) || Dicht(naar+op*h,naar+op*(h-.14)))) h+=.06;
        if(h<=0. || h>=1.2) continue;
        Langs(banen,a,i,1.9,[&](int q,int j,double d) { d=std::max(0.,d-.15); double& y=g[size_t(q)][size_t(j)]; y=std::max(y,h+.12-.45*d*d); }); } }
    for(int a=0;a<n;a++) for(size_t i=0;i<g[size_t(a)].size();i++) banen[size_t(a)].p[i].hoog+=g[size_t(a)][i];
    // Under his bed the lens goes low as well.
    leeg(); for(int a=0;a<n;a++) { const Baanvak& b=banen[size_t(a)]; for(size_t i=0;i<b.p.size();i++) { const Punt& p=b.p[i]; double h=p.hoog; while(h>.09 && !k->Vrij(p.kalm+V3{0.,0.,h+.05})) h-=.02; if(h<p.hoog) grens(a,int(i),h,.35,1.6); } }
    for(int a=0;a<n;a++) for(size_t i=0;i<g[size_t(a)].size();i++) { Punt& p=banen[size_t(a)].p[i]; p.hoog=std::min(p.hoog,g[size_t(a)][i]); }
    // And where there is a wall beside him it does not go beside him: it knows that before the wall is there.
    leeg(); for(int a=0;a<n;a++) { const Baanvak& b=banen[size_t(a)]; for(size_t i=0;i<b.p.size();i+=3) {
        const Punt& p=b.p[i]; if(std::abs(p.zij)<.04) continue; const Baanvak* o=&b; double d=p.k-p.arm; for(int keer=0;d<0. && keer<8 && !o->voor.empty();keer++) { o=&banen[size_t(o->voor.front())]; d+=o->p.back().k; }
        V3 m; if(d<0.) m=o->p.front().kalm+o->p.front().voor*d; else { size_t lo=0,hi=o->p.size()-1; while(hi-lo>1) { const size_t x=(lo+hi)/2; (o->p[x].k<=d?lo:hi)=x; } m=o->p[lo].kalm; } m.z+=p.hoog;
        const V3 vr=Een(V3{p.kalm.x-m.x,p.kalm.y-m.y,0.}),r=V3{-vr.y,vr.x,0.}*(p.zij<0.?-1.:1.); const double wil=std::abs(p.zij); double ver=0.; const V3 dak=p.kalm+V3{0.,0.,.11};
        for(int stap=8;stap>=1;stap--) { const V3 q=m+r*(wil*stap/8.); bool open=true,dun=false; for(const V3& o1:{V3{},V3{0.,0.,.07},vr*.13,vr*-.13,r*.13,r*.22,r*-.13}) open=open && k->Vrij(q+o1); if(open && (Kijker::Zicht(*k,dak,q,dun)>=1. || dun)) { ver=wil*stap/8.; break; } }
        if(ver<wil) grens(a,int(i),ver,.9,2.1); } }
    for(int a=0;a<n;a++) for(size_t i=0;i<g[size_t(a)].size();i++) { Punt& p=banen[size_t(a)].p[i]; const double m=g[size_t(a)][i]; p.zij=std::clamp(p.zij,-m,m); }
}
}
