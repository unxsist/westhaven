// How the pieces of the block robot stand: see IslandBlokRobot.h. All angles are radians about the axis to the right: + bends forward.
#include "IslandBlokRobot.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::blok::robot
{
namespace
{
constexpr double Pi=3.14159265358979;
struct P3 { double x=0.,y=0.,z=0.; };
P3 operator+(const P3& a,const P3& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
P3 operator-(const P3& a,const P3& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
P3 operator*(const P3& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
double Klem(double v,double a,double b) { return std::clamp(v,a,b); }
double Zacht(double t) { t=Klem(t,0.,1.); return t*t*(3.-2.*t); }
double Tussen(double t,double a,double b) { return Zacht((t-a)/(b-a)); }
double Meng(double a,double b,double t) { return a+(b-a)*t; }
P3 Meng(const P3& a,const P3& b,double t) { return a+(b-a)*t; }
// A turn: x, y, z, w.
struct Q { double x=0.,y=0.,z=0.,w=1.; };
Q operator*(const Q& a,const Q& b) { return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z}; }
Q Om(const P3& as,double hoek) { const double s=std::sin(hoek*.5); return {as.x*s,as.y*s,as.z*s,std::cos(hoek*.5)}; }
Q Y(double a) { return Om({0.,1.,0.},a); }       // forward
Q X(double a) { return Om({1.,0.,0.},a); }       // over its right side is minus, over its left side plus (y is to the right)
Q Z(double a) { return Om({0.,0.,1.},a); }       // to the right
P3 Draai1(const Q& q,const P3& v) { const P3 t{2.*(q.y*v.z-q.z*v.y),2.*(q.z*v.x-q.x*v.z),2.*(q.x*v.y-q.y*v.x)}; return {v.x+q.w*t.x+q.y*t.z-q.z*t.y,v.y+q.w*t.y+q.z*t.x-q.x*t.z,v.z+q.w*t.z+q.x*t.y-q.y*t.x}; }
Q Tussenin(Q a,Q b,double t)
{
    double d=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w; if(d<0.) { b={-b.x,-b.y,-b.z,-b.w}; d=-d; }
    Q r; if(d>.9995) r={Meng(a.x,b.x,t),Meng(a.y,b.y,t),Meng(a.z,b.z,t),Meng(a.w,b.w,t)};
    else { const double h=std::acos(d),s=std::sin(h),k=std::sin((1.-t)*h)/s,l=std::sin(t*h)/s; r={a.x*k+b.x*l,a.y*k+b.y*l,a.z*k+b.z*l,a.w*k+b.w*l}; }
    const double n=std::sqrt(r.x*r.x+r.y*r.y+r.z*r.z+r.w*r.w); return {r.x/n,r.y/n,r.z/n,r.w/n};
}
struct T3 { P3 p; Q q; };
T3 Op(const T3& a,const P3& p,const Q& q) { return {a.p+Draai1(a.q,p),a.q*q}; }       // on a, at p, turned by q
Plaats Uit(const T3& t) { Plaats u; u.x=t.p.x; u.y=t.p.y; u.z=t.p.z; u.q[0]=t.q.x; u.q[1]=t.q.y; u.q[2]=t.q.z; u.q[3]=t.q.w; return u; }

constexpr double Taille=2.65,Bek=2.35,Schouder=3.70,Elleboog=2.85,Arm=1.08,Hals=4.05,Dij=Heup-Knie,Scheen=Knie-Enkel;
constexpr double Rug=.975;                                    // how high its spine lies as a car
constexpr P3 KopAuto{-.15,0.,1.55},NeusAuto{2.17,0.,.86},NeusRobot{.74,0.,3.32},WielAuto{1.22,1.20,Wiel},WielRug{-.76,.46,3.36};
constexpr const char* Namen[Delen]={"Bekken","Borst","Neus","Kop","ArmL","ArmR","OnderL","OnderR","DijL","DijR","ScheenL","ScheenR","VoetL","VoetR","WielVL","WielVR","WielAL","WielAR"};
}

const char* Naam(int d) { return d>=0 && d<Delen?Namen[d]:""; }
int Zoek(const char* n) { for(int d=0;d<Delen;d++) if(!std::strcmp(n,Namen[d])) return d; return -1; }
Plaats Na(const Plaats& a,const Plaats& b)
{
    const T3 s{{a.x,a.y,a.z},{a.q[0],a.q[1],a.q[2],a.q[3]}}; return Uit(Op(s,{b.x,b.y,b.z},{b.q[0],b.q[1],b.q[2],b.q[3]}));
}
Plaats Terug(const Plaats& a) { const Q t{-a.q[0],-a.q[1],-a.q[2],a.q[3]}; return Uit({Draai1(t,{-a.x,-a.y,-a.z}),t}); }
void Draai(const double (&q)[4],const double (&v)[3],double (&uit)[3]) { const P3 r=Draai1({q[0],q[1],q[2],q[3]},{v[0],v[1],v[2]}); uit[0]=r.x; uit[1]=r.y; uit[2]=r.z; }

void Recht(Plaats (&uit)[Delen])
{
    const auto zet=[&](int d,double x,double y,double z) { uit[d]=Plaats{}; uit[d].x=x; uit[d].y=y; uit[d].z=z; };
    zet(Bekken,0.,0.,Bek); zet(Borst,0.,0.,Taille); zet(Neus,NeusRobot.x,0.,NeusRobot.z); zet(Kop,0.,0.,Hals);
    for(int n=0;n<2;n++) {
        const double k=n?1.:-1.; zet(ArmL+n,0.,k*Arm,Schouder); zet(OnderL+n,0.,k*Arm,Elleboog); zet(DijL+n,0.,k*Wijd,Heup); zet(ScheenL+n,0.,k*Wijd,Knie); zet(VoetL+n,0.,k*Wijd,Enkel);
        zet(WielVL+n,WielRug.x,k*WielRug.y,WielRug.z); { const Q q=Z(-Pi*.5); uit[WielVL+n].q[0]=q.x; uit[WielVL+n].q[1]=q.y; uit[WielVL+n].q[2]=q.z; uit[WielVL+n].q[3]=q.w; }
        zet(WielAL+n,0.,k*1.20,.80);
    }
}

double Pas(double snel) { const double v=std::abs(snel); return v<.05?0.:1./Meng(1.02,.64,Klem((v-2.)/11.,0.,1.)); }

void Houding(const Stand& s,Plaats (&uit)[Delen])
{
    const double f=Klem(s.vouw,0.,1.),recht=Tussen(f,.12,.72),staat=Tussen(f,.70,1.);       // how far its back is up; and how far it stands on its own legs
    const double klaar=std::sin(Pi*Klem((f-.70)/.30,0.,1.));                                 // tadaa: its arms go up when it stands
    const double hurk=std::sin(Pi*Klem((f-.06)/.80,0.,1.));                                   // on the way up it goes through its knees
    const double tak=s.dans*2.*Pi*s.maat*.5;                                                 // two beats to and fro
    const double wieg=s.dans*std::sin(tak),veer=s.dans*std::abs(std::cos(tak));              // from the one leg on the other; up and down on the beat
    const double v=std::abs(s.snel),loopt=Klem((v-.15)/1.2,0.,1.)*(1.-s.los)*(1.-s.dans);
    const double adem=std::sin(s.tijd*1.7);

    // ---- Its legs, in its own frame: where each ankle goes.
    const double ritme=Pas(s.snel),ver=ritme>0.?std::min(2.05,v/ritme*.60):0.,steun=ritme>0.?Klem(ver*ritme/std::max(.1,v),.2,.6):.6,til=std::min(.72,.30+.032*v);
    P3 enkel[2]; double voet[2]={0.,0.};
    for(int n=0;n<2;n++) {
        double x=0.,z=0.,kant=0.;
        if(loopt>0.) {
            double t=s.fase+.5*n; t-=std::floor(t); if(s.snel<0.) t=1.-t;
            if(t<steun) x=ver*(.5-t/steun); else { const double u=(t-steun)/(1.-steun); x=ver*(-.5+Zacht(u)); z=til*std::sin(Pi*u); kant=(u<.45?.55*std::sin(Pi*u/.45):-.30*std::sin(Pi*(u-.45)/.55))*Klem(v/5.,0.,1.); }
        }
        x*=loopt; z*=loopt; voet[n]=kant*loopt;
        // Off the ground: the one knee up, the other leg behind; and both down again before it lands.
        const double op=s.los*Klem(.55+s.vz*.07,.12,1.);
        x=Meng(x,n?.55:-.45,s.los*op); z=Meng(z,n?.95:.35,s.los*op); voet[n]+=s.los*(n?.25:.75)*op;
        // Dancing: the leg without his weight on it kicks out.
        const double los1=s.dans*std::max(0.,n?-std::sin(tak):std::sin(tak)); x+=.45*los1*(std::fmod(std::floor(s.maat*.25),2.)<1.?1.:-.6); z+=.42*los1; voet[n]-=.35*los1;
        enkel[n]={x,(n?1.:-1.)*Wijd,Enkel+z+Klem(s.grond[n],-.7,1.2)*staat*(1.-s.los)};
    }
    // How high its hips are: never so high that a leg does not reach, a little lower at every step, and deep in its knees when it comes down.
    double heup=Heup-.05-.012*adem-.62*s.klap-.16*veer-loopt*(.05+.05*std::cos(4.*Pi*s.fase))-.25*s.draagt*0.;
    for(int n=0;n<2;n++) { const double dx=std::abs(enkel[n].x),lang=(Dij+Scheen)*.995; heup=std::min(heup,std::max(.9,enkel[n].z+(dx<lang?std::sqrt(lang*lang-dx*dx):.6))); }
    const double romp=s.leun+.30*s.klap+Klem(.010*s.snel,-.06,.16)*(1.-s.los)-.08*s.los*Klem(s.vz*.1,-1.,1.);

    // ---- The spine: lying as a car, standing as a robot.
    const double neer=(1.-recht)*Pi*.5;
    T3 wortel; wortel.q=X(-s.bocht*staat-.10*wieg)*Y(neer+.22*romp*staat);
    wortel.p=Meng(P3{Bek-2.,0.,Rug},P3{-.05*romp,.20*wieg,heup+(Bek-Heup)},recht);
    T3 d[Delen];
    d[Bekken]=wortel;
    const double draait=loopt*.13*std::sin(2.*Pi*s.fase)*(s.snel<0.?-1.:1.)+.28*s.dans*std::sin(tak+.6)+(s.daad==Daad::Stomp?-.45*s.hand*std::sin(Pi*Klem(s.deed,0.,1.))*(s.deed<.30?1.:-1.)*(1.-s.deed):0.);
    d[Borst]=Op(wortel,{0.,0.,Taille-Bek},Z(draait*staat)*Y(.78*romp*staat)*X(-.12*wieg));

    // ---- Legs.
    for(int n=0;n<2;n++) {
        const double k=n?1.:-1.;
        // As a car they lie straight back, half drawn up while it rises.
        const double ligt1=-1.15*hurk*(1.-staat),ligt2=1.75*hurk*(1.-staat);
        const T3 heup1=Op(wortel,{0.,k*Wijd,Heup-Bek},Q{});
        const double dx=enkel[n].x-heup1.p.x,dz=enkel[n].z-heup1.p.z,lang=Klem(std::hypot(dx,dz),.55,(Dij+Scheen)*.9995);
        const double b=std::atan2(-dx,-dz),a1=std::acos(Klem((Dij*Dij+lang*lang-Scheen*Scheen)/(2.*Dij*lang),-1.,1.)),a2=std::acos(Klem((Scheen*Scheen+lang*lang-Dij*Dij)/(2.*Scheen*lang),-1.,1.));
        const double dij=b-a1,scheen=b+a2;                          // against the world, forward is minus for a leg
        const Q qd=Tussenin(wortel.q*Y(ligt1),Y(dij),staat),qs=Tussenin(wortel.q*Y(ligt1+ligt2),Y(scheen),staat);
        d[DijL+n]={heup1.p,qd}; d[ScheenL+n]=Op(d[DijL+n],{0.,0.,-Dij},Q{}); d[ScheenL+n].q=qs;
        const T3 onder=Op(d[ScheenL+n],{0.,0.,-Scheen},Q{});
        // Its soles are the back of the car. They come down flat as soon as it can stand on them.
        const Q plat=Y(voet[n]),mee=qs*Y(-.35*hurk*(1.-staat)); d[VoetL+n]={onder.p+Draai1(qs,{-.24*(1.-recht),0.,0.}),Tussenin(mee,plat,Tussen(f,.30,.74))};
        d[WielAL+n]=Op(d[ScheenL+n],{Meng(.375,0.,recht),k*(1.20-Wijd),.80-Knie},Y(s.rol/Wiel));
    }

    // ---- Arms.
    for(int n=0;n<2;n++) {
        const double k=n?1.:-1.,slag=loopt*(.35+.035*std::min(v,14.))*std::cos(2.*Pi*(s.fase+.5*n))*(s.snel<0.?-1.:1.);
        double heen=slag+.03*adem,uit1=.07+.02*adem,buig=-.30-.55*loopt*Klem(v/9.,0.,1.);          // forward is minus
        // In the air they go up, and coming down they spread.
        heen=Meng(heen,s.vz>0.?-2.3:-1.0,s.los*.8); uit1=Meng(uit1,s.vz>0.?.25:.95,s.los*.8); buig=Meng(buig,-.35,s.los*.8);
        heen+=.55*s.klap; uit1+=.35*s.klap;
        if(s.dans>0.) {
            // Four figures of eight beats: up and down by turns, a windmill, pointing at the sky, and rowing.
            const int figuur=int(std::floor(s.maat/8.))%4; const double m=2.*Pi*s.maat; double h=0.,u=0.,e=0.;
            if(figuur==0) { h=-1.5-1.25*std::sin(m*.5+(n?0.:Pi)); u=.25; e=-1.0; }
            else if(figuur==1) { h=-1.35; u=1.15+.55*std::sin(m*.5); e=-1.25-.45*std::cos(m*.5); }
            else if(figuur==2) { const bool op=(int(std::floor(s.maat*.5))%2==0)==(n==1); h=op?-2.75+.15*std::sin(m):-.15; u=op?.35:.75; e=op?-.1:-1.7; }
            else { h=-1.2+.75*std::cos(m*.5); u=.3; e=-1.35-.65*std::sin(m*.5); }
            heen=Meng(heen,h,s.dans); uit1=Meng(uit1,u,s.dans); buig=Meng(buig,e,s.dans);
        }
        if(n==1) { heen=Meng(heen,-2.5,s.zwaai); uit1=Meng(uit1,.45+.38*std::sin(s.tijd*8.5),s.zwaai); buig=Meng(buig,-.35,s.zwaai); }
        if(s.draagt>0.) { heen=Meng(heen,-2.55,s.draagt); uit1=Meng(uit1,-.10,s.draagt); buig=Meng(buig,-.42,s.draagt); }
        const double t=Klem(s.deed,0.,1.);
        if(s.daad==Daad::Stomp && k*s.hand>0.) {
            // Back, and out with it, and home again.
            const double in1=Tussen(t,0.,.24),slaat=Tussen(t,.24,.42),thuis=Tussen(t,.58,1.); const double h=Meng(.95*in1,-1.50+s.hoog,slaat),e=Meng(-2.0*in1,-.05,slaat); heen=Meng(h,heen,thuis); buig=Meng(e,buig,thuis); uit1=Meng(.10-.22*slaat,uit1,thuis);
        } else if(s.daad==Daad::Pak) { const double w=std::sin(Pi*std::min(1.,t*1.15)); heen=Meng(heen,-.95,w); buig=Meng(buig,-.25,w); uit1=Meng(uit1,-.12,w); }
        else if(s.daad==Daad::Gooi) { const double terug=Tussen(t,0.,.28),slaat=Tussen(t,.28,.50),thuis=Tussen(t,.62,1.); heen=Meng(Meng(-2.55-.55*terug,-1.15,slaat),heen,thuis); buig=Meng(Meng(-.42-.7*terug,-.08,slaat),buig,thuis); uit1=Meng(-.05,uit1,thuis); }
        // On the way from car to robot they swing out wide, and go up for joy when it stands.
        heen=Meng(0.,heen,staat)-2.2*klaar*staat; uit1=Meng(.55*hurk,uit1,staat)+.55*klaar; buig=Meng(-.5*hurk,buig,staat)-.5*klaar;
        d[ArmL+n]=Op(d[Borst],{-.36*(1.-Tussen(f,.18,.55)),k*Arm,Schouder-Taille},X(k*uit1)*Y(heen)); d[OnderL+n]=Op(d[ArmL+n],{0.,0.,Elleboog-Schouder},Y(buig));
    }

    // ---- The head is the cabin, with him in it: always upright. It slides up its back and over its shoulders.
    {
        const double t=Tussen(f,.10,.86); const T3 hals=Op(d[Borst],{0.,0.,Hals-Taille},Q{});
        const P3 op{Meng(KopAuto.x,hals.p.x,t)-.62*std::sin(Pi*t),Meng(0.,hals.p.y,t),Meng(KopAuto.z,hals.p.z,t)+.58*std::sin(Pi*std::pow(t,.8))};
        const double schud=s.nee*.62*std::sin(s.nee>0.?s.tijd*9.5:0.);
        d[Kop]={op+P3{0.,0.,.16*s.nee*(1.-staat)},Z((s.kijk+.10*s.dans*std::sin(tak+1.))*staat+schud)*X(-.10*wieg-.6*s.bocht*staat)*Y((s.knik+.35*romp+.10*veer)*staat)};
    }
    // ---- Its nose with the lamps comes down on its chest and always looks ahead.
    { const double t=Tussen(f,.24,.82); const T3 borst=Op(d[Borst],{NeusRobot.x,0.,NeusRobot.z-Taille},Q{}); d[Neus]={Meng(NeusAuto,borst.p,t)+P3{.55*std::sin(Pi*t),0.,0.},Tussenin(Q{},borst.q,t)}; }
    // ---- The front wheels go up along its sides and hang on its back.
    for(int n=0;n<2;n++) {
        const double k=n?1.:-1.,t=Tussen(f,.20,.90); const T3 rug=Op(d[Borst],{WielRug.x,k*WielRug.y,WielRug.z-Taille},Z(-Pi*.5)); const P3 van{WielAuto.x,k*WielAuto.y,WielAuto.z};
        d[WielVL+n]={Meng(van,rug.p,t)+P3{-.35*std::sin(Pi*t),k*.75*std::sin(Pi*t),.2*std::sin(Pi*t)},Tussenin(Q{},rug.q,t)*Y(s.rol/Wiel)};
    }
    // ---- While it folds, what is lowest stands on the ground.
    if(f<1.) {
        double laag=1.e9;
        for(int n=0;n<2;n++) {
            laag=std::min({laag,d[WielAL+n].p.z-Wiel,d[WielVL+n].p.z-Wiel*(1.-Tussen(f,.2,.6))-9.*Tussen(f,.6,.7)*0.});
            for(double x:{-.35,.80}) for(double z:{-Enkel,.05}) laag=std::min(laag,(d[VoetL+n].p+Draai1(d[VoetL+n].q,{x,0.,z})).z);
        }
        const double op=-laag*(1.-staat); for(T3& e:d) e.p.z+=op;
    }
    for(int n=0;n<Delen;n++) uit[n]=Uit(d[n]);
}

void Zit(const Plaats (&d)[Delen],double (&uit)[3]) { const double v[3]={-.22,0.,.18}; Draai(d[Kop].q,v,uit); uit[0]+=d[Kop].x; uit[1]+=d[Kop].y; uit[2]+=d[Kop].z; }
void Handen(const Plaats (&d)[Delen],double (&uit)[3])
{
    double a[2][3]; for(int n=0;n<2;n++) { const double v[3]={0.,0.,-.95}; Draai(d[OnderL+n].q,v,a[n]); a[n][0]+=d[OnderL+n].x; a[n][1]+=d[OnderL+n].y; a[n][2]+=d[OnderL+n].z; }
    for(int k=0;k<3;k++) uit[k]=.5*(a[0][k]+a[1][k]);
}
}
