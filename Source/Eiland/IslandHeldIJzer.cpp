// IJzerpak: he stands still in the air when he does nothing, goes where he looks, and fast when he holds on. Nothing in his way is ever hit: he slows down, goes round it or over it.
#include "IslandHeldKern.h"

namespace island::held
{
namespace { constexpr double Wandel=14.,Vlug=46.,Vlugst=60.; }

void Kern::Hangen(Game& g,double dt)
{
    const double grond=Land(g,at.x,at.y,at.z),over=at.z-Bodem(g,at.x,at.y,at.z); (void)grond;
    if(laat) daalt=true;
    if(daalt && ((knop && houdt>.12) || wil>.5)) daalt=false;
    const bool vlucht=knop && houdt>.12; snelt=vlucht?snelt+dt:0.;
    // Where he looks: as the picture stands by itself that is level. Only a tap: a hop up in the air.
    double op1=kijkOp+.17; op1=std::abs(op1)<.10?0.:std::clamp((op1-(op1>0.?.10:-.10))*1.3,-1.25,1.25);
    const double naar=wil>0.?wilHoek:kijk; const bool achter=wil>0. && std::cos(Rond(wilHoek-kijk))<.3; if(achter) op1=0.;
    if(drukt && sinds>.1) worp=.42;
    worp=std::max(0.,worp-dt);
    V w{}; if(vlucht) { const double tot=Zacht(snelt/2.6),hard=Wandel+(Vlug-Wandel)*Zacht(snelt/1.4)+(haast?Vlugst-Vlug:0.)*tot;
        // From the ground first up, then ahead; and on his own he climbs until he is well above everything.
        double stijg=op1; if(op1==0.) stijg=.20*Zacht((38.-over)/20.); w=Richting(naar,stijg)*hard; w.z+=7.*(1.-Zacht((over-2.)/7.))*(op1<-.05?0.:1.); }
    else if(wil>0.) { w=Richting(naar,op1)*(wil*(haast?24.:Wandel)); }
    if(worp>0.) w.z=std::max(w.z,10.);
    if(neer>.3) w.z=std::min(w.z,-9.*neer);
    if(daalt) w=V{w.x*.2,w.y*.2,-std::clamp(over*1.2,2.5,18.)};
    // Eyes ahead: a few feelers, ten times a second. The nearest free way to where he wants, and no faster than what is free.
    const double hard1=Lengte(w); const V voor=hard1>1.?w*(1./hard1):V{};
    if((wijkoud-=dt)<=0.) {
        wijkoud=.08; vrijuit=1.e3; if(hard1>2. && !daalt) {
            const double ver=std::clamp(Lengte(v)*1.25+6.,8.,70.),yaw=std::atan2(voor.y,voor.x),hel=std::asin(std::clamp(voor.z,-1.,1.)); const bool steil=Plat(voor)<.15;
            const auto kost=[&](double af,double o,double& r) { r=Ruim(g,at+V{0.,0.,-.35},Richting(yaw+af,std::clamp(hel+o,-1.5,1.5)),ver,.75,2.2); return (1.-r/ver)*4.+std::abs(af)*.9+std::abs(o)*.75; };
            double r=0.,beste=kost(0.,0.,r); double naf=0.,no=0.; vrijuit=r; if(r<ver-.01 && !steil) for(double o:{0.,.35,.8,1.25,-.3}) for(double af:{0.,.35,-.35,.8,-.8,1.35,-1.35}) { if(af==0. && o==0.) continue; double r1; const double q=kost(af,o,r1); if(q<beste-.02) { beste=q; naf=af; no=o; vrijuit=r1; } }
            // Between rocks, where there is no room round him: the same with narrow feelers, and back or straight up is good too.
            if(vrijuit<1.) { beste=1.e9; for(double o:{0.,.5,1.1,-.5}) for(double af:{0.,.5,-.5,1.1,-1.1,1.8,-1.8,2.6,-2.6}) { const double r1=Ruim(g,at+V{0.,0.,.02},Richting(yaw+af,std::clamp(hel+o,-1.5,1.5)),6.,Dik+.02,Lang+.02),q=(1.-r1/6.)*4.+std::abs(af)*.6+std::abs(o)*.4; if(q<beste-.02) { beste=q; naf=af; no=o; vrijuit=r1; } } if(vrijuit>=5.99) vrijuit=8.; }
            wijkt=naf; wijkOp=no; if(vrijuit>=ver-.01) vrijuit=1.e3; } else wijkt=wijkOp=0.; }
    if(hard1>2. && !daalt && Plat(voor)>=.15) { const double most=3.+std::max(0.,vrijuit-1.)*1.7; w=Richting(std::atan2(voor.y,voor.x)+wijkt,std::clamp(std::asin(std::clamp(voor.z,-1.,1.))+wijkOp,-1.5,1.5))*std::min(hard1,most); if(worp>0.) w.z=std::max(w.z,8.); }
    // Low over the ground or the water he keeps a hand's breadth of air, unless he wants down.
    if(neer<=.3 && !daalt) { double laag=-1.e9; for(double t:{0.,.35,.8}) { const V q=at+v*t; laag=std::max(laag,Land(g,q.x,q.y,at.z)); } const double wens1=laag+(hard1>16.?3.2:hard1>2.?1.5:.9); if(at.z<wens1) w.z=std::max(w.z,std::min(14.,(wens1-at.z)*3.)); }
    // Quickly off, softly still.
    const V d=w-v; const double l=Lengte(d),k=std::min(l,std::max(hard1>Lengte(v)?(vlucht?30.:24.):(vlucht?40.:22.),l*2.4)*dt*std::min(1.,.25+l*.12)); if(l>1.e-7) v=v+d*(k/l); if(hard1<.1 && Lengte(v)<.15) v=v*(1.-Traag(dt,6.));
    if(Plat(v)>1.5 && !(achter && !vlucht)) koers=Rond(koers+std::clamp(Rond(std::atan2(v.y,v.x)-koers)*5.,-3.2,3.2)*dt); else if(wil<=0. && Plat(v)<1.) koers=Rond(koers+std::clamp(Rond(kijk-koers)*2.,-1.6,1.6)*dt*(std::abs(Rond(kijk-koers))>.5?1.:0.));
    const double val=v.z; const Stoot s=Ga(g,at,v*dt,v);
    if(s.vloer) {
        if(vlucht) { v.z=std::max(v.z,2.); return; }
        if(neer>.3 || daalt || wil<=0. || val<-3.) { v={}; Zet(Doet::Knielt); Tell(Zeg::Knie,at,std::clamp(-val/9.,.4,1.4)); return; } }
    // In the water he swims as always, if he keeps pressing down.
    if((neer>.3 || daalt) && val<-.5 && at.z<1.4) { Stoot niets; if(Neer(g,niets)) return; }
    // Low, and he does nothing any more: then he comes to stand on his feet by himself.
    if(!knop && wil<=0. && over<2.4 && over>-.1 && los>.8 && Bodem(g,at.x,at.y,at.z)>.1) { if((stilt+=dt)>.9) daalt=true; } else stilt=0.;
}

void Kern::Knielen(Game& g,double dt)
{
    // On one knee, for a moment; whoever wants on goes on at once.
    v={}; (void)dt; if(sinds>.7 || (sinds>.18 && (wil>.2 || knop || drukt))) { Stoot s; s.vloer=true; v=wil>.2?Richting(wilHoek)*2.:V{}; if(wil>.2) koers=wilHoek; const bool weer=drukt || knop; Neer(g,s); if(!weer) rust=.1; }
}
}
