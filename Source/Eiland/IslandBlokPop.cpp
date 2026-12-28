// See IslandBlokPop.h.
#include "IslandBlokPop.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr double Pi=3.14159265358979;
struct Q4 { double x=0.,y=0.,z=0.,w=1.; };
Q4 operator*(const Q4& a,const Q4& b) { return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z}; }
Q4 Om(int as,double a) { const double s=std::sin(a*.5); return {as==0?s:0.,as==1?s:0.,as==2?s:0.,std::cos(a*.5)}; }
struct V3 { double x,y,z; };
V3 Draai(const Q4& q,const V3& v) { const V3 t{2.*(q.y*v.z-q.z*v.y),2.*(q.z*v.x-q.x*v.z),2.*(q.x*v.y-q.y*v.x)}; return {v.x+q.w*t.x+q.y*t.z-q.z*t.y,v.y+q.w*t.y+q.z*t.x-q.x*t.z,v.z+q.w*t.z+q.x*t.y-q.y*t.x}; }
// A joint: where it is, how it is turned and how large everything on it is.
struct Lid
{
    V3 p{0.,0.,0.}; Q4 q; double m=1.;
    Lid Bij(double x,double y,double z,const Q4& r=Q4{}) const { const V3 d=Draai(q,{x*m,y*m,z*m}); return {{p.x+d.x,p.y+d.y,p.z+d.z},q*r,m}; }
};
void Zet(std::vector<Doos>& uit,const Lid& l,double x,double y,double z,double sx,double sy,double sz,uint8_t boven,uint8_t zij,double tint=.5,double schijn=0.)
{
    const V3 d=Draai(l.q,{x*l.m,y*l.m,z*l.m}); uit.push_back({{l.p.x+d.x,l.p.y+d.y,l.p.z+d.z},{l.q.x,l.q.y,l.q.z,l.q.w},{std::max(.0005,sx*l.m),std::max(.0005,sy*l.m),std::max(.0005,sz*l.m)},boven,zij,float(tint),float(schijn)});
}
void Zet(std::vector<Doos>& uit,const Lid& l,double x,double y,double z,double sx,double sy,double sz,uint8_t soort,double tint=.5,double schijn=0.) { Zet(uit,l,x,y,z,sx,sy,sz,Van(soort).boven,Van(soort).zij,tint,schijn); }

struct Stand { Lid wortel,lijf,kop; double arm[2],zij[2],pas,op; };
// The joints of Bouwbot: x is before him, y to his right, z up.
Stand Houding(const Bot& b)
{
    Stand s; const double groei=b.maat<=0.?0.:std::sin(std::min(1.,b.maat)*Pi*.5)*(1.+.25*std::sin(std::min(1.,b.maat)*Pi)); const double loopt=std::clamp(b.snel/2.,0.,1.)*(1.-b.vlucht);
    const double fase=b.pas*2.*Pi/.62,feest=std::clamp(b.juicht*2.,0.,1.),hup=feest*std::abs(std::sin(b.tijd*8.5)); s.pas=fase; s.op=loopt;
    s.wortel={{b.x,b.y,b.z+.22*hup+b.vlucht*.06*std::sin(b.tijd*3.1)},Om(2,b.yaw),std::max(.001,groei*.92)};
    s.lijf=s.wortel.Bij(0.,0.,.18+.018*loopt*std::abs(std::sin(fase)),Om(0,.09*loopt*std::sin(fase)+.12*feest*std::sin(b.tijd*8.5))*Om(1,.10*loopt+.16*b.vlucht*std::clamp(b.snel/6.,0.,1.)));
    const double nee=b.nee>0.?.5*std::sin(b.nee*16.)*std::min(1.,b.nee*3.):0.; s.kop=s.lijf.Bij(0.,0.,.44,Om(2,b.kijk+nee)*Om(1,b.knik*.7)*Om(0,.05*std::sin(b.tijd*.9)));
    for(int k=0;k<2;k++) {
        const double kant=k?1.:-1.; double a=.55*loopt*std::sin(fase)*kant-.08*std::sin(b.tijd*1.7),z=.08; a+=(-1.45-a)*b.strekt; a+=(-2.75-a)*feest; z+=feest*(.25+.25*std::sin(b.tijd*17.));
        if(k && b.hoi>0.) { const double h=std::min(1.,b.hoi*2.); a+=(-2.8-a)*h; z+=h*(.35+.4*std::sin(b.tijd*11.)); } if(b.vlucht>.5 && b.strekt<.3) a-=.35; s.arm[k]=a; s.zij[k]=z*kant;
    }
    return s;
}
}

void BotHand(const Bot& b,double (&p)[3]) { const Stand s=Houding(b); const Lid h=s.lijf.Bij(.44,0.,.36); p[0]=h.p.x; p[1]=h.p.y; p[2]=h.p.z; }

void BotDozen(const Bot& b,std::vector<Doos>& uit)
{
    uit.clear(); if(!b.is || b.maat<=.002) return;
    const Stand s=Houding(b); const Lid &w=s.wortel,&l=s.lijf,&k=s.kop;
    // His feet: they shuffle one after the other; in the air they hang and dangle.
    for(int n=0;n<2;n++) {
        const double kant=n?1.:-1.,f=s.pas+(n?Pi:0.),vx=.13*s.op*std::sin(f),op=.07*s.op*std::max(0.,std::cos(f)); const Lid voet=w.Bij(vx-.05*b.vlucht,.125*kant,.055+op-.04*b.vlucht,Om(1,-.25*s.op*std::cos(f)+.35*b.vlucht+.12*b.vlucht*std::sin(b.tijd*4.+n)));
        Zet(uit,voet,.03,0.,0.,.25,.19,.11,PlankDonker,.3); Zet(uit,w.Bij(vx*.5,.125*kant,.15+op*.5),0.,0.,0.,.09,.09,.16,SteenDonker,.5);
    }
    // A chest for a belly, with a lid that opens when something comes out of it.
    Zet(uit,l,0.,0.,.135,.42,.48,.27,Van(PlankDonker).boven,Van(Kist).zij,.55); const Lid klep=l.Bij(-.21,0.,.27,Om(1,-1.1*std::min(1.,b.klep*1.4))); Zet(uit,klep,.215,0.,.045,.45,.50,.09,Van(Kist).boven,Van(Plank).zij,.6);
    // His head: yellow, with a dark window in which his face lights up.
    Zet(uit,k,0.,0.,.20,.42,.46,.36,WolGeel,.62); Zet(uit,k,.205,0.,.195,.035,.38,.26,WolZwart,.35);
    const bool knipoog=std::fmod(b.tijd,3.7)<.13 || (std::fmod(b.tijd,11.3)>5. && std::fmod(b.tijd,11.3)<5.12); const bool blij=b.juicht>0. || b.bloem || b.hoi>0.; const double oog=knipoog?.02:blij?.055:.105;
    for(double kant:{-1.,1.}) { Zet(uit,k,.226,.095*kant,.235+(blij?.02:0.),.02,.075,oog,KristalBlauw,.9,1.); Zet(uit,k,.216,.158*kant,.140,.022,.05,.035,WolRoze,.6,.4); Zet(uit,k,0.,.25*kant,.20,.13,.06,.13,WolOranje,.5); }
    for(int n=-1;n<=1;n++) Zet(uit,k,.226,.045*n,n?.135:blij?.112:.120,.02,.045,b.nee>0.?(n?.02:.03):blij?.045:.024,KristalBlauw,.9,1.);
    // The mast on his head, with a lamp, and the propeller that comes out of it.
    const double mast=.13+.10*b.vlucht; Zet(uit,k,-.05,0.,.38+mast*.5,.045,.045,mast,SteenDonker,.5); Zet(uit,k,-.05,0.,.38+mast+.045,.10,.10,.10,Lamp,.8,1.);
    if(b.vlucht>.02) for(int n=0;n<2;n++) { const Lid blad=k.Bij(-.05,0.,.38+mast*.72,Om(2,b.tijd*27.+n*Pi*.5)); Zet(uit,blad,0.,0.,.012*n,1.02*b.vlucht,.10,.02,WolRood,n?.35:.7); }
    // His arms.
    for(int n=0;n<2;n++) { const Lid arm=l.Bij(.02,(n?1.:-1.)*.285,.27,Om(0,-s.zij[n])*Om(1,s.arm[n])); Zet(uit,arm,0.,0.,-.12,.09,.08,.26,SteenGlad,.45); Zet(uit,arm,.01,0.,-.29,.14,.12,.12,WolOranje,.6); }
}

// ---- The animals and the people. Short legs, a thick body and a large head with bright eyes: they have to be recognised from forty metres at a glance.
namespace
{
struct Lijf { Lid wortel; double hup,loopt,fase; };
Lijf Begin(const Wezen& w,double lengte)
{
    Lijf l; const double groei=std::sin(std::min(1.,w.maat)*Pi*.5)*(1.+.25*std::sin(std::min(1.,w.maat)*Pi)),feest=std::clamp(w.blij*2.,0.,1.); l.loopt=std::clamp(w.snel/1.2,0.,1.); l.fase=w.pas*2.*Pi/lengte; l.hup=feest*std::abs(std::sin(w.tijd*8.));
    l.wortel={{w.x,w.y,w.z+.20*l.hup},Om(2,w.yaw)*Om(0,.05*l.loopt*std::sin(l.fase)+.10*feest*std::sin(w.tijd*8.)),std::max(.001,groei)}; return l;
}
// Two eyes on a face at x, with a white spark; now and then they blink, and in joy they are half shut.
void Ogen(std::vector<Doos>& uit,const Lid& k,double x,double y,double z,double maat,const Wezen& w,uint8_t kleur=WolZwart)
{
    const double t=std::fmod(w.tijd+w.kleur*1.3,4.1); const double open=t<.12?.15:w.blij>.2?.55:1.;
    for(double kant:{-1.,1.}) { Zet(uit,k,x,y*kant,z,.02,maat,maat*1.25*open,kleur,.2); Zet(uit,k,x+.006,y*kant+maat*.18,z+maat*.28*open,.02,maat*.36*(open>.3),maat*.36*(open>.3),Sneeuw,.8); }
}
void Poten(std::vector<Doos>& uit,const Lijf& l,double vx,double vy,double hoog,double dik,uint8_t soort,double tint=.5)
{
    for(int n=0;n<4;n++) { const double f=l.fase+(n==0 || n==3?0.:Pi),zwaai=.45*l.loopt*std::sin(f); const Lid p=l.wortel.Bij(n<2?vx:-vx,(n&1?1.:-1.)*vy,hoog,Om(1,-zwaai)); Zet(uit,p,0.,0.,-hoog*.5+.02*l.loopt*std::max(0.,std::cos(f)),dik,dik,hoog,soort,tint); }
}

void SchaapD(const Wezen& w,std::vector<Doos>& uit)
{
    const Lijf l=Begin(w,.8); Poten(uit,l,.22,.17,.30,.12,WolZwart,.5); const double licht=Van(w.kleur).licht?1.:0.; const uint8_t gezicht=w.kleur==WolZwart?uint8_t(WolWit):uint8_t(Steel);
    const Lid b=l.wortel.Bij(0.,0.,.56+.012*l.loopt*std::abs(std::sin(l.fase))); Zet(uit,b,0.,0.,0.,.82,.58,.46,w.kleur,.5,licht); Zet(uit,b,0.,0.,.02,.66,.70,.34,w.kleur,.46,licht); Zet(uit,b,-.02,0.,.05,.60,.46,.50,w.kleur,.54,licht); Zet(uit,b,-.44,0.,.06,.14,.16,.16,w.kleur,.56,licht);
    const Lid k=b.Bij(.42,0.,.16,Om(2,w.kijk*.8)*Om(1,.95*w.eet+.4*w.knik)); Zet(uit,k,.13,0.,-.01,.30,.30,.32,gezicht,.5); Zet(uit,k,.06,0.,.17,.26,.34,.13,w.kleur,.56,licht); for(double kant:{-1.,1.}) Zet(uit,k.Bij(.05,.18*kant,.06,Om(0,.5*kant)),0.,.07*kant,0.,.09,.17,.06,gezicht,.42);
    Ogen(uit,k,.285,.085,.02,.055,w); Zet(uit,k,.285,0.,-.09,.02,.09,.035,WolRoze,.4);
}
void VarkenD(const Wezen& w,std::vector<Doos>& uit)
{
    const double t=w.kleur?.40:.56; const Lijf l=Begin(w,.6); Poten(uit,l,.20,.13,.20,.13,WolRoze,t-.12); const Lid b=l.wortel.Bij(0.,0.,.42); Zet(uit,b,0.,0.,0.,.74,.50,.42,WolRoze,t); Zet(uit,b,-.02,0.,.02,.58,.54,.32,WolRoze,t); if(w.kleur) { Zet(uit,b,-.12,.255,.05,.22,.06,.18,WolZwart,.5); Zet(uit,b,.08,-.255,.0,.17,.06,.20,WolZwart,.5); }
    const double kr=.4*std::sin(w.tijd*(w.blij>0.?22.:3.)); Zet(uit,b.Bij(-.38,0.,.10,Om(0,kr)),0.,0.,.03,.05,.05,.12,WolRoze,t-.1); Zet(uit,b.Bij(-.41,0.,.17,Om(0,kr)),0.,.04,0.,.05,.12,.05,WolRoze,t-.1);
    const Lid k=b.Bij(.36,0.,.08,Om(2,w.kijk*.7)*Om(1,.65*w.eet+.4*w.knik)); Zet(uit,k,.12,0.,.02,.30,.38,.36,WolRoze,t+.04); Zet(uit,k,.30,0.,-.05,.10,.20,.15,WolRoze,t-.16); for(double kant:{-1.,1.}) { Zet(uit,k,.352,.05*kant,-.05,.02,.04,.06,PlankDonker,.2); Zet(uit,k.Bij(.10,.14*kant,.20,Om(1,.5+.15*std::sin(w.tijd*2.+kant))),.03,0.,.04,.05,.13,.13,WolRoze,t-.14); }
    Ogen(uit,k,.275,.115,.07,.055,w);
}
void KoeD(const Wezen& w,std::vector<Doos>& uit)
{
    const uint8_t vlek=w.kleur?uint8_t(StamOerwoud):uint8_t(WolZwart); const Lijf l=Begin(w,1.05); Poten(uit,l,.30,.18,.40,.15,WolWit,.5); for(int n=0;n<4;n++) { const double f=l.fase+(n==0 || n==3?0.:Pi); Zet(uit,l.wortel.Bij(n<2?.30:-.30,(n&1?1.:-1.)*.18,.40,Om(1,-.45*l.loopt*std::sin(f))),0.,0.,-.35,.165,.165,.11,PlankDonker,.3); }
    const Lid b=l.wortel.Bij(0.,0.,.70+.015*l.loopt*std::abs(std::sin(l.fase))); Zet(uit,b,0.,0.,0.,1.02,.60,.58,WolWit,.52); Zet(uit,b,-.22,0.,.03,.34,.615,.40,vlek,.5); Zet(uit,b,.24,-.02,.09,.24,.59,.42,vlek,.5); Zet(uit,b,-.18,0.,-.31,.26,.24,.10,WolRoze,.6);
    const Lid st=b.Bij(-.52,0.,.20,Om(0,.35*std::sin(w.tijd*1.9))); Zet(uit,st,-.02,0.,-.18,.05,.05,.38,WolWit,.42); Zet(uit,st,-.02,0.,-.40,.10,.10,.12,vlek,.5);
    const Lid k=b.Bij(.52,0.,.20,Om(2,w.kijk*.8)*Om(1,1.05*w.eet+.35*w.knik)); Zet(uit,k,.13,0.,.03,.34,.38,.38,WolWit,.54); Zet(uit,k,.06,.13,.12,.27,.15,.22,vlek,.5); Zet(uit,k,.32,0.,-.08,.14,.34,.20,WolRoze,.62); for(double kant:{-1.,1.}) { Zet(uit,k,.395,.085*kant,-.06,.02,.05,.05,PlankDonker,.2); Zet(uit,k,.06,.15*kant,.27,.07,.07,.14,Steel,.6); Zet(uit,k.Bij(.04,.20*kant,.14,Om(0,.35*kant)),0.,.09*kant,0.,.09,.19,.08,kant>0.?vlek:uint8_t(WolWit),.45); }
    Ogen(uit,k,.306,.12,.09,.06,w); Zet(uit,b,.50,0.,-.16,.06,.44,.07,WolRood,.5); Zet(uit,b,.55,0.,-.25,.10,.12,.13,Goud,.6);
}
void KipD(const Wezen& w,std::vector<Doos>& uit)
{
    const uint8_t veer=w.kleur==0?uint8_t(WolWit):w.kleur==1?uint8_t(KleiOranje):uint8_t(WolGrijs); const Lijf l=Begin(w,.32); for(int n=0;n<2;n++) { const double f=l.fase+(n?Pi:0.); const Lid p=l.wortel.Bij(0.,n?.07:-.07,.16,Om(1,-.6*l.loopt*std::sin(f))); Zet(uit,p,0.,0.,-.07,.035,.035,.16,WolGeel,.3); Zet(uit,p,.04,0.,-.145,.13,.10,.03,WolGeel,.3); }
    const Lid b=l.wortel.Bij(0.,0.,.29,Om(1,.55*w.eet-.12)); Zet(uit,b,0.,0.,0.,.36,.27,.26,veer,.52); Zet(uit,b.Bij(-.17,0.,.10,Om(1,.6)),-.04,0.,.06,.10,.19,.22,veer,.42); const double klap=w.blij>0.?.9+.6*std::sin(w.tijd*30.):.08+.05*l.loopt*std::sin(l.fase*2.); for(double kant:{-1.,1.}) Zet(uit,b.Bij(-.01,.14*kant,.09,Om(0,klap*kant)),0.,.02*kant,-.09,.23,.04,.18,veer,.40);
    const Lid k=b.Bij(.15,0.,.15,Om(2,w.kijk)*Om(1,.7*w.eet+.3*w.knik)); Zet(uit,k,.02,0.,.09,.18,.18,.24,veer,.56); Zet(uit,k,.02,0.,.24,.15,.05,.08,WolRood,.5); Zet(uit,k,-.04,0.,.215,.08,.05,.07,WolRood,.5); Zet(uit,k,.145,0.,.09,.09,.09,.05,WolOranje,.6); Zet(uit,k,.12,0.,.01,.05,.05,.08,WolRood,.5); Ogen(uit,k,.112,.05,.14,.036,w);
}
void BijD(const Wezen& w,std::vector<Doos>& uit)
{
    const Lijf l=Begin(w,1.); const Lid b=l.wortel.Bij(0.,0.,.1,Om(1,.12+.1*std::sin(w.tijd*2.3))*Om(0,.12*std::sin(w.tijd*3.1))); Zet(uit,b,.0,0.,0.,.13,.29,.27,WolZwart,.5); Zet(uit,b,.115,0.,0.,.13,.31,.29,WolGeel,.6); Zet(uit,b,-.12,0.,0.,.12,.27,.25,WolGeel,.6); Zet(uit,b,-.215,0.,0.,.08,.20,.18,WolZwart,.5); Zet(uit,b,-.275,0.,0.,.06,.04,.04,Steel,.6);
    for(double kant:{-1.,1.}) { Zet(uit,b.Bij(.02,.10*kant,.15,Om(0,kant*(.45+.55*std::sin(w.tijd*62.)))*Om(2,-.35*kant)),-.03,.13*kant,0.,.17,.27,.015,Ijs,.9,.25); Zet(uit,b.Bij(.17,.07*kant,.14,Om(1,-.5)),.03,0.,.05,.025,.025,.12,WolZwart,.4); } Ogen(uit,b,.182,.08,.03,.06,w);
}
void KatD(const Wezen& w,std::vector<Doos>& uit)
{
    const uint8_t vel=w.kleur==0?uint8_t(WolOranje):w.kleur==1?uint8_t(WolZwart):uint8_t(WolGrijs); const Lijf l=Begin(w,.5); const double zit=w.zit; const Lid b=l.wortel.Bij(-.04*zit,0.,.27+.03*zit,Om(1,-.72*zit));
    for(int n=0;n<4;n++) { const bool voor=n<2; const double f=l.fase+(n==0 || n==3?0.:Pi),h=.20; const Lid p=l.wortel.Bij(voor?.15:-.15+.02*zit,(n&1?1.:-1.)*.07,h,Om(1,-.55*l.loopt*std::sin(f)-(voor?0.:1.2*zit))); Zet(uit,p,0.,0.,-h*.5+(voor?0.:.05*zit),.07,.075,h,n<2?uint8_t(Steel):vel,.5); }
    Zet(uit,b,0.,0.,0.,.46,.21,.20,vel,.5); Zet(uit,b,.12,0.,-.03,.18,.20,.17,Steel,.55); for(int n=0;n<2;n++) Zet(uit,b,-.02-.13*n,0.,.015,.05,.218,.18,w.kleur==1?uint8_t(WolZwart):uint8_t(vel),.30);
    Lid st=b.Bij(-.22,0.,.06,Om(1,.75-.4*zit)); for(int n=0;n<3;n++) { st=st.Bij(0.,0.,0.,Om(0,.28*std::sin(w.tijd*1.7-n*.9))*Om(1,.22)); Zet(uit,st,0.,0.,.075,.055,.055,.17,n==2?uint8_t(Steel):vel,.45); st=st.Bij(0.,0.,.14); }
    const Lid k=b.Bij(.22,0.,.09,Om(1,.72*zit)*Om(2,w.kijk)*Om(1,.3*w.knik+.35*w.eet)); Zet(uit,k,.06,0.,.06,.23,.29,.23,vel,.54); Zet(uit,k,.165,0.,.00,.05,.13,.09,Steel,.6); Zet(uit,k,.195,0.,.03,.02,.04,.03,WolRoze,.4); for(double kant:{-1.,1.}) { Zet(uit,k,.03,.095*kant,.20,.06,.085,.09,vel,.44); Zet(uit,k,.03,.095*kant,.255,.045,.045,.05,vel,.44); } Ogen(uit,k,.178,.075,.085,.05,w,w.kleur==1?uint8_t(WolGeel):uint8_t(WolZwart));
}

struct Mensje { uint8_t huid,haar,trui,broek,schoen,hoed,ding; double maat; };
// 0 the baker, 1 the farmer, 2 the fisherman, 3 a girl, 4 the keeper of the lighthouse, 5 who explores the jungle, 6 who digs in the desert, 7 who waves in the planes, 8 the miner
constexpr Mensje Mensen[]={{T_huidMidden,StamOerwoud,WolWit,WolHemel,WolBlauw,0,0,1.06},{T_huidLicht,WolOranje,WolWit,WolGroen,PlankDonker,1,0,1.},{T_huidLicht,WolGrijs,WolGeel,WolGeel,WolGroen,2,0,1.02},{T_huidDonker,WolZwart,WolPaars,WolRoze,WolWit,3,0,.80},{T_huidMidden,WolWit,WolBlauw,WolZwart,WolZwart,4,0,1.02},
    {T_huidDonker,WolZwart,Zandsteen,StamOerwoud,PlankDonker,5,0,1.},{T_huidMidden,WolZwart,WolLimoen,Zandsteen,PlankDonker,6,0,.97},{T_huidLicht,WolGeel,WolOranje,WolGrijs,WolZwart,7,0,1.},{T_huidLicht,StamOerwoud,WolGrijs,KleiOranje,PlankDonker,8,0,1.}};
void MensD(const Wezen& w,std::vector<Doos>& uit)
{
    const Mensje& m=Mensen[size_t(w.kleur)%std::size(Mensen)]; Lijf l=Begin(w,.95); l.wortel.m*=m.maat; const uint8_t H=m.huid; const double feest=std::clamp(w.blij*2.,0.,1.),adem=std::sin(w.tijd*1.7);
    for(int n=0;n<2;n++) { const double f=l.fase+(n?Pi:0.); const Lid p=l.wortel.Bij(0.,n?.115:-.115,.42,Om(1,-.62*l.loopt*std::sin(f))); Zet(uit,p,0.,0.,-.15,.19,.19,.30,m.broek,.45); Zet(uit,p,.035,0.,-.36,.29,.21,.13,m.schoen,.42); }
    const Lid b=l.wortel.Bij(0.,0.,.42+.02*l.loopt*std::abs(std::sin(l.fase)),Om(1,.05*l.loopt)); if(w.kleur==3) Zet(uit,b,0.,0.,.03,.40,.52,.20,m.trui,.44); else Zet(uit,b,0.,0.,.03,.27,.40,.12,m.broek,.45); Zet(uit,b,0.,0.,.26,.31,.46,.40,m.trui,.52); 
    if(w.kleur==0) Zet(uit,b,.16,0.,.12,.03,.36,.42,WolWit,.7);
    if(w.kleur==1 || w.kleur==8) { Zet(uit,b,.15,0.,.18,.04,.32,.26,m.broek,.5); for(double k:{-1.,1.}) Zet(uit,b,0.,.13*k,.40,.33,.06,.13,m.broek,.5); } if(w.kleur==5) Zet(uit,b,-.24,0.,.26,.18,.34,.36,PlankDonker,.6); if(w.kleur==7) for(double z:{.16,.34}) Zet(uit,b,0.,0.,z,.325,.475,.05,WolGeel,.9); if(w.kleur==6) Zet(uit,b,0.,0.,.45,.34,.36,.10,WolRood,.5); if(w.kleur==4) for(double z:{.16,.30}) for(double k:{-1.,1.}) Zet(uit,b,.16,.08*k,z,.02,.04,.04,Goud,.7);
    for(int n=0;n<2;n++) {
        const double kant=n?1.:-1.; double a=-.55*l.loopt*std::sin(l.fase+(n?Pi:0.)),z=.10+.02*adem; if(n && w.hoi>0.) { const double h=std::min(1.,w.hoi*3.)*std::min(1.,(2.1-w.hoi)*5.); a+=(-2.75-a)*h; z+=h*(.55+.38*std::sin(w.tijd*11.)); } a+=(-2.6-a)*feest; z+=.45*feest;
        Lid arm=b.Bij(0.,.275*kant,.41,Om(0,z*kant*std::cos(a))*Om(1,a)); if(n && w.wijst>0.) { const double h=std::min(1.,w.wijst*3.)*std::min(1.,(4.-w.wijst)*4.); double rel=w.wyaw-w.yaw; while(rel>Pi) rel-=2.*Pi; while(rel<-Pi) rel+=2.*Pi; arm=b.Bij(0.,.275,.41,Om(2,rel*h)*Om(1,a+(-1.52-a)*h)); }
        Zet(uit,arm,0.,0.,-.11,.15,.15,.28,m.trui,.44); Zet(uit,arm,0.,0.,-.31,.16,.16,.16,Van(m.trui).boven,H,.5); uit.back().boven=H; if(w.kleur==7) Zet(uit,arm,.10,0.,-.36,.30,.07,.07,n?WolRood:WolRood,.8,.7);
    }
    const Lid k=b.Bij(0.,0.,.47,Om(2,w.kijk*.85)*Om(1,(w.ja>0.?.30*std::sin(w.ja*13.)*std::min(1.,w.ja*2.):0.)+.02*adem)); Zet(uit,k,.01,0.,.20,.40,.46,.38,H,H,.5); Zet(uit,k,.225,0.,.155,.06,.09,.08,H,H,.42); Ogen(uit,k,.216,.115,.235,.062,w); Zet(uit,k,.212,0.,.065+(w.blij>0.?.01:0.),.02,w.blij>0. || w.hoi>0.?.15:.12,w.blij>0. || w.hoi>0.?.06:.028,WolRood,.3); 
    // Hair and hat.
    Zet(uit,k,-.13,0.,.24,.17,.50,.34,m.haar,.5); if(m.hoed==0 || m.hoed==3 || m.hoed==7) Zet(uit,k,-.01,0.,.41,.42,.50,.10,m.haar,.54);
    if(m.hoed==0) { Zet(uit,k,-.01,0.,.50,.40,.44,.14,WolWit,.6); Zet(uit,k,-.01,0.,.63,.48,.54,.16,WolWit,.66); Zet(uit,k,.216,0.,.105,.04,.26,.05,m.haar,.5); }
    if(m.hoed==1) { Zet(uit,k,0.,0.,.41,.78,.80,.05,Hooi,.5); Zet(uit,k,-.01,0.,.50,.40,.44,.16,Hooi,.55); Zet(uit,k,-.01,0.,.45,.42,.46,.05,WolRood,.5); }
    if(m.hoed==2) { Zet(uit,k,-.03,0.,.41,.62,.60,.06,WolGeel,.5); Zet(uit,k,-.02,0.,.49,.42,.46,.13,WolGeel,.6); Zet(uit,k,.19,0.,.06,.10,.34,.15,WolGrijs,.6); }
    if(m.hoed==3) for(double s:{-1.,1.}) { Zet(uit,k,-.04,.30*s,.30,.13,.12,.13,m.haar,.5); Zet(uit,k,-.04,.36*s,.18,.11,.10,.16,m.haar,.5); Zet(uit,k,-.04,.255*s,.33,.09,.04,.09,WolGeel,.7); }
    if(m.hoed==4) { Zet(uit,k,-.02,0.,.44,.44,.48,.12,WolBlauw,.5); Zet(uit,k,.24,0.,.405,.16,.36,.04,WolZwart,.5); Zet(uit,k,.21,0.,.46,.02,.10,.07,Goud,.8); Zet(uit,k,.17,0.,.03,.14,.42,.14,WolWit,.6); }
    if(m.hoed==5) { Zet(uit,k,0.,0.,.41,.66,.68,.05,KleiGeel,.45); Zet(uit,k,-.01,0.,.50,.38,.42,.16,KleiGeel,.5); Zet(uit,k,-.01,0.,.45,.40,.44,.05,PlankDonker,.4); }
    if(m.hoed==6) { Zet(uit,k,-.01,0.,.42,.43,.49,.12,WolHemel,.5); Zet(uit,k,.27,0.,.385,.18,.36,.04,WolHemel,.42); for(double s:{-1.,1.}) { Zet(uit,k,.222,.115*s,.235,.012,.15,.14,Steel,.3); } }
    if(m.hoed==7) { Zet(uit,k,0.,0.,.47,.08,.54,.06,WolZwart,.5); for(double s:{-1.,1.}) Zet(uit,k,0.,.26*s,.24,.16,.08,.20,WolRood,.5); }
    if(m.hoed==8) { Zet(uit,k,0.,0.,.42,.50,.54,.06,WolGeel,.5); Zet(uit,k,-.01,0.,.49,.42,.46,.14,WolGeel,.6); Zet(uit,k,.23,0.,.49,.07,.13,.12,Lamp,.9,1.); }
}
}

// The mine cart: a tub of planks with an iron rim, a lantern before it, and wheels that turn.
void KarDozen(const Kar& k,std::vector<Doos>& uit)
{
    const double groei=k.maat<=0.?.001:std::sin(std::min(1.,k.maat)*Pi*.5)*(1.+.25*std::sin(std::min(1.,k.maat)*Pi)),schok=k.schok*std::sin(k.schok*21.)*.09,hort=.006*std::min(1.,std::abs(k.v)/5.)*std::sin(k.rolt*7.); const Lid w={{k.x,k.y,k.z+hort},Om(2,k.yaw)*Om(1,-k.helt+schok),groei};
    Zet(uit,w,0.,0.,.27,1.02,.78,.10,PlankDonker,.42); for(double kant:{-1.,1.}) { Zet(uit,w,0.,.40*kant,.52,1.16,.08,.46,Plank,.44); Zet(uit,w,.55*kant,0.,.52,.08,.74,.46,Plank,.38); Zet(uit,w,0.,.41*kant,.77,1.26,.11,.07,SteenGlad,.5); Zet(uit,w,.58*kant,0.,.77,.11,.88,.07,SteenGlad,.46); for(double e:{-1.,1.}) Zet(uit,w,.55*kant,.40*e,.52,.12,.12,.46,SteenDonker,.55); Zet(uit,w,0.,.445*kant,.50,.34,.03,.20,WolRood,.6); }
    Zet(uit,w,.66,0.,.60,.12,.18,.20,SteenDonker,.5); Zet(uit,w,.725,0.,.60,.03,.12,.13,Lamp,.95,1.); Zet(uit,w,-.70,0.,.30,.20,.12,.08,SteenDonker,.5);
    for(double x:{-.34,.34}) for(double y:{-.34,.34}) { const Lid r=w.Bij(x,y,.13,Om(1,k.rolt/.15*(k.v<0.?-1.:1.))); Zet(uit,r,0.,0.,0.,.25,.08,.25,SteenDonker,.62); Zet(uit,r,0.,y>0.?.03:-.03,0.,.09,.09,.09,SteenGlad,.6); }
}

void WezenDozen(const Wezen& w,std::vector<Doos>& uit)
{
    if(!w.is || w.maat<=.002) return;
    switch(w.dier) { case Dier::Schaap: SchaapD(w,uit); break; case Dier::Varken: VarkenD(w,uit); break; case Dier::Koe: KoeD(w,uit); break; case Dier::Kip: KipD(w,uit); break; case Dier::Bij: BijD(w,uit); break; case Dier::Kat: KatD(w,uit); break; default: MensD(w,uit); break; }
}
}
