// The air: the wing suit and the paraglider from the summit, geese that fly ahead and know the way, warm air that carries, cannons that shoot softly, and the
// great bird that brings him back to the summit. Whoever flies behind the geese keeps his height; whoever goes his own way comes down softly wherever he likes.
#include "IslandTochtKern.h"

namespace island::tocht
{
const std::vector<Lucht::Bel>& Lucht::Warmte()
{
    static const std::vector<Bel> all={{-1130.,-2480.,80.,820.,6.},{-1010.,-1700.,80.,560.,7.},{-1500.,-700.,85.,430.,6.},{-720.,-820.,80.,430.,7.},{at::VX(-260.),at::VY(-40.),80.,400.,7.},{60.,720.,80.,380.,7.},{230.,1430.,75.,360.,7.},{760.,2250.,46.,760.,11.},{1240.,2380.,80.,420.,6.},
        {1840.,2560.,80.,400.,7.},{2420.,2620.,80.,430.,7.},{3010.,2660.,90.,900.,8.},{2250.,350.,80.,420.,6.},{-2050.,1000.,80.,420.,6.}};
    return all;
}
const Baan& Lucht::Route(int nr)
{
    static const std::array<Baan,size_t(Routes)> all=[] {
        std::array<Baan,size_t(Routes)> v; const V boom=Boom::Van(0).at;
        const std::vector<V> k[Routes]={{{SummitX+30.,SummitY+34.,SummitTop+18.},{-1120.,-2560.,640.},{-1010.,-2050.,500.},{-930.,-1250.,380.},{-520.,-420.,300.},{-90.,420.,230.},{140.,1120.,170.},{270.,1560.,100.},{330.,1770.,34.},{344.,1838.,12.}},
            {{hol::Cx,hol::Cy,440.},{hol::Cx+260.,hol::Cy+70.,400.},{1700.,2470.,330.},{2250.,2660.,262.},{2520.,2712.,boom.z+42.},{boom.x-26.,boom.y-7.1,boom.z+12.},{boom.x-4.1,boom.y-1.1,boom.z+1.}},
            {{Diep::Kwalbaan().p.back()},{1700.,1800.,190.},{1150.,1150.,250.},{420.,250.,330.},{-360.,-820.,400.},{-900.,-1850.,560.},{-1340.,-2440.,730.},{-1300.,-2700.,704.},{SummitX-14.,SummitY-24.,SummitTop+3.}}};
        for(int i=0;i<Routes;i++) { v[size_t(i)].Trek(k[i],90.); auto& p=v[size_t(i)].p; const int n=int(p.size()); std::vector<double> nodig(p.size(),-1.e9);
            // Well above whatever lies below it: hills are flown over in a wide bow.
            for(int j=0;j<n;j+=4) { const double rand=std::min(j,n-1-j); const double vrij=Terrain(p[size_t(j)].x,p[size_t(j)].y)+45.*Zacht(rand/260.); for(int m=std::max(0,j-120);m<std::min(n,j+121);m++) nodig[size_t(m)]=std::max(nodig[size_t(m)],vrij-Zacht(std::abs(m-j)/120.)*36.); }
            for(int j=0;j<n;j++) p[size_t(j)].z=std::max(p[size_t(j)].z,nodig[size_t(j)]); }
        return v; }();
    return all[size_t(std::clamp(nr,0,Routes-1))];
}
V Lucht::Start(int doek) { const double x=SummitX+(doek?22.:32.),y=SummitY+(doek?35.:30.); return {x,y,std::max(SummitTop,Terrain(x,y))}; }

void Lucht::Op(Kern& k,Game& g,Doek d,int nr,V at,double yaw,double vaart,double stijgt)
{
    doek=d; route=nr; x=at.x; y=at.y; z=at.z; koers=yaw; v=vaart; vz=stijgt; rol=neus=in=warm=wind=klonk=0.; const Baan& r=Route(nr); gs=r.Dichtst(x,y,0.,r.lang)+18.; vliegen=true;
    for(int i=0;i<Ganzen;i++) { Gans& q=gans[size_t(i)]; const Punt o=r.Op(gs+20.); q={o.at.x+(i-3)*6.,o.at.y+(i%3)*5.,std::max(z-8.,o.at.z-12.),std::atan2(o.ahead.y,o.ahead.x),0.,i*.7}; }
    k.Stap(g,Rit::Vlieg); k.Tell(Zeg::Vleugels,at,1.,int(d)); k.Tell(Zeg::Ganzen,Plus(at,{std::cos(yaw)*20.,std::sin(yaw)*20.,2.})); k.juich=1.4;
}
Zit Lucht::Zitten() const
{
    const double c=std::cos(neus),s=std::sin(neus); const V voor{std::cos(koers)*c,std::sin(koers)*c,s},r{-std::sin(koers),std::cos(koers),0.},op=Een(Kruis(voor,r)); return {{x,y,z},voor,Een(Plus({op.x*std::cos(rol),op.y*std::cos(rol),op.z*std::cos(rol)},r,std::sin(rol)))};
}

void Lucht::Vogels(Kern& k,double dt)
{
    if(k.on!=Rit::Vlieg && k.on!=Rit::Vogel) { vliegen=false; return; }
    if(k.on==Rit::Vogel) return;
    // The first one looks for its place ahead of him on the way; where he leaves the way they come and fly beside him.
    const Baan& r=Route(route); const double bij=r.Dichtst(x,y,gs-140.,gs+160.); const Punt o=r.Op(bij); const double weg=std::hypot(o.at.x-x,o.at.y-y),ver=doek==Doek::Pak?30.:17.; gs=std::clamp(gs+std::clamp(bij+ver-gs,-60.,60.)*Traag(dt,1.2),0.,r.lang);
    const double mee=1.-Zacht((weg-70.)/120.); const Punt w=r.Op(gs); const V vrij{x+std::cos(koers+.35)*ver,y+std::sin(koers+.35)*ver,z+1.5},op{w.at.x,w.at.y,Meng(z+1.5,w.at.z,.25)}; const V kop=Plus(vrij,Plus(op,vrij,-1.),mee); const double kk=Rond(koers+Rond(std::atan2(w.ahead.y,w.ahead.x)-koers)*mee);
    for(int i=0;i<Ganzen;i++) {
        Gans& q=gans[size_t(i)]; const int rij=(i+1)/2; const double kant=i%2?1.:-1.,ach=2.5*rij,zij=2.1*rij*kant*(i?1.:0.); const V plek{kop.x-std::cos(kk)*ach-std::sin(kk)*zij,kop.y-std::sin(kk)*ach+std::cos(kk)*zij,kop.z+.35*std::sin(k.klok*1.1+i)+.15*rij}; const V was{q.x,q.y,q.z};
        const double e=Traag(dt,2.6); q.x+=(plek.x-q.x)*e+std::cos(koers)*v*dt*(1.-e*0.)*.92; q.y+=(plek.y-q.y)*e+std::sin(koers)*v*dt*.92; q.z+=(plek.z-q.z)*e+vz*dt*.7;
        const double dx=q.x-was.x,dy=q.y-was.y; if(dx*dx+dy*dy>1.e-6) { const double wil=std::atan2(dy,dx),d=Rond(wil-q.koers); q.koers=Rond(q.koers+d*Traag(dt,4.)); q.rol+=(std::clamp(d*1.6,-.6,.6)-q.rol)*Traag(dt,3.); }
        q.slag+=dt*(5.2+.5*std::sin(i*2.1))*(q.z<was.z-1.5*dt?.35:1.);
    }
}

void Lucht::Step(Kern& k,Game& g,const Control& c,double dt)
{
    if(k.on==Rit::Vogel) {
        // On the back of the great bird: it knows the way, he looks around, and leans a little to both sides.
        const Baan& r=Route(2); in+=dt; const double rest=r.lang-gs; v+=(std::min(64.,7.+rest*.30)-v)*Traag(dt,.8); gs=std::min(r.lang,gs+v*dt); wind+=(std::clamp(c.steer,-1.,1.)*26.*Zacht(rest/500.)*Zacht(in/6.)-wind)*Traag(dt,.7); warm+=((c.go-c.brake)*14.*Zacht(rest/500.)*Zacht(in/6.)-warm)*Traag(dt,.6);
        const Punt q=r.Op(gs); const double was=koers,oz=z; x=q.at.x-q.ahead.y*wind; y=q.at.y+q.ahead.x*wind; z=std::max(q.at.z+warm,Terrain(x,y)+2.6); const double wil=std::atan2(q.ahead.y,q.ahead.x)+std::clamp(c.steer,-1.,1.)*.18*Zacht(rest/500.); koers=Rond(koers+Rond(wil-koers)*Traag(dt,2.)); rol+=(std::clamp(Rond(koers-was)/dt*1.1,-.55,.55)-rol)*Traag(dt,2.); neus+=(std::clamp((z-oz)/dt/std::max(8.,v),-.4,.4)-neus)*Traag(dt,2.);
        if((zucht-=dt)<=0.) { zucht=11.; k.Tell(Zeg::Vogel,{x,y,z}); }
        if(rest<.6) { k.gedaan|=2048u; k.Tell(Zeg::Juich,{x,y,z}); const double h=g.Floor(x,y,z+1.); k.Los(g,{x+std::cos(koers+1.57)*2.2,y+std::sin(koers+1.57)*2.2,std::max(h,z-2.6)+.5},koers,1.,1.); }
        return; }
    Vogels(k,dt); if(k.on!=Rit::Vlieg) return;
    in+=dt;
    // Whoever only circles gets tired wings after five and a half minutes; and who is still in the air two minutes later gets his own parachute and floats down: no flight lasts for ever.
    const double oud=Zacht((in-330.)/40.); if(in>460.) { vliegen=false; k.Los(g,{x,y,z},koers,3.,-3.); g.chute=true; k.Tell(Zeg::Scherm,{x,y,z}); return; }
    const bool pak=doek==Doek::Pak; const double stuur=std::clamp(c.steer,-1.,1.),duik=std::clamp(c.go,0.,1.),rem=std::clamp(c.brake,0.,1.);
    rol+=(stuur*(pak?.72:.55)-rol)*Traag(dt,2.4); koers=Rond(koers+rol*(pak?.72:1.15)*dt);
    double wensV=pak?41.+13.*duik-11.*rem:23.+8.*duik-8.*rem,daalt=(pak?6.6+7.*duik-2.6*rem:1.7+2.6*duik-.7*rem)*(1.+1.6*oud);
    // Warm air: a column of leaves and little birds that turn round; inside it he goes up.
    double op=0.; for(const Bel& b:Warmte()) { const double d=std::hypot(x-b.x,y-b.y)/b.r; if(d<1. && z<b.top) op+=b.kracht*(pak?1.8:1.)*(1.-d*d)*(1.-d*d)*Zacht((b.top-z)/60.); } op*=1.-Zacht((in-190.)/80.);      // whoever only turns round in it comes down as well, in the end
    if(op>1.) { if(klonk<=0.) k.Tell(Zeg::Wind,{x,y,z}); klonk=4.; } else if(op<.5) klonk=std::max(0.,klonk-dt);      // once for every column, and again only after four seconds outside (it told on every picture)
    warm+=(std::min(1.,op/4.)-warm)*Traag(dt,2.);
    // In the wake of the geese he keeps their height.
    const Baan& r=Route(route); const double hier=r.Dichtst(x,y,gs-120.,gs+60.); const Punt q=r.Op(hier); const double weg=std::hypot(q.at.x-x,q.at.y-y),zog=(1.-Zacht((weg-40.)/70.))*(hier<r.lang-60.?1.:.3)*(1.-oud); wind+=(zog-wind)*Traag(dt,2.);
    double wensZ=-daalt+op; if(const double laag=q.at.z-z;zog>0.) wensZ+=zog*(std::clamp(laag*.35+daalt*(laag>-14.?1.:0.),0.,pak?17.:8.)); if(rem<.3 && duik<.3 && std::abs(stuur)<.15 && zog>.3) koers=Rond(koers+std::clamp(Rond(std::atan2(r.Op(hier+40.).at.y-y,r.Op(hier+40.).at.x-x)-koers),-.5,.5)*zog*.45*dt);      // hands off: he drifts after them
    // Nothing to fly into: over a ridge or a roof the wind lifts him. Over level land and over the sea it does not: there he comes down when he has flown enough.
    const double cx=std::cos(koers),cy=std::sin(koers); double muur=-1.e9; const double hierg=std::max(Terrain(x,y),0.); for(double e:{12.,30.,60.}) if(pak || e<40.) if(const double t=std::max(Terrain(x+cx*e,y+cy*e),0.);t>hierg+1.+e*.06) muur=std::max(muur,t+9.-e*(pak?.02:.05)); if(g.Obstructed(x+cx*7.,y+cy*7.,z-1.,1.4)) muur=std::max(muur,z+7.);
    const double einde=std::hypot(r.p.back().x-x,r.p.back().y-y); if(muur>z && !(einde<46. && !pak)) { wensZ=std::max(wensZ,std::min(26.,(muur-z)*1.7)); wensV*=.72; }
    v+=(wensV-v)*Traag(dt,.9); vz+=(wensZ-vz)*Traag(dt,vz<wensZ?2.2:1.3);
    if(std::abs(x)>6500. || std::abs(y)>4950.) koers=Rond(koers+std::clamp(Rond(std::atan2(-y,-x)-koers),-1.,1.)*1.6*dt);      // the end of the world turns him round
    // To the trees and to the gate he is led in: slower, and exactly onto the place. The canopy slides there, so that he himself hardly has to turn.
    double schuin=0.;
    if(einde<90. && route<2 && zog>.2 && !pak) { const V e=r.p.back(); wensV=std::min({v,3.+einde*.22,.3+einde*1.1}); v+=(wensV-v)*Traag(dt,2.4); const double wil=Rond(std::atan2(e.y-y,e.x-x)-koers); koers=Rond(koers+std::clamp(wil*1.1,-.75,.75)*Zacht((einde-3.)/8.)*dt); schuin=wil*Zacht((75.-einde)/40.); const double grond=std::max(0.,g.Floor(e.x,e.y,e.z+.5)); vz+=(std::clamp((Meng(grond-1.2,e.z,Zacht((einde-5.)/20.))+einde*.10-z)*.9,-5.,6.)-vz)*Traag(dt,3.); }
    x+=std::cos(koers+schuin)*v*dt; y+=std::sin(koers+schuin)*v*dt; z+=vz*dt; neus+=(std::clamp(std::atan2(vz,v)*(pak?1.2:.5),-.8,.5)-neus)*Traag(dt,3.);
    const double vloer=g.Floor(x,y,z+.4),over=z-std::max(vloer,0.);
    if((zucht-=dt)<=0. && over>20.) { zucht=6.+4.*std::sin(k.klok); k.Tell(Zeg::Gak,{gans[0].x,gans[0].y,gans[0].z}); }
    if(pak && ((k.drukt && in>.8) || (in>14. && over<26.) || (einde<150. && zog>.2))) { doek=Doek::Scherm; vz=std::max(vz,-2.)+3.; k.Tell(Zeg::Scherm,{x,y,z}); return; }      // the canopy opens
    if(!pak && over<2.4 && vz<0.) vz+=(-1.1-vz)*Traag(dt,6.);
    if(over<.25) {
        const bool water=vloer<.05 && Terrain(x,y)<-.6; k.gedaan|=route==0?128u:256u; k.Tell(water?Zeg::Plons:Zeg::Land,{x,y,z}); vliegen=false;
        k.Los(g,{x,y,water?.6:vloer},koers,water?2.:std::min(v,3.5),water?-2.:0.); if(!water) g.airborne=false; }
}

// ---------------------------------------------------------------- the cannons
const Kanon::Plek& Kanon::Van(int i)
{
    static const std::array<Plek,size_t(Stuks)> all=[] {
        std::array<Plek,size_t(Stuks)> v; const V a{-1716.,-4022.,Terrain(-1716.,-4022.)},d{SummitX-18.,SummitY-22.,SummitTop}; v[0]={a,std::atan2(d.y-a.y,d.x-a.x),d,860.,0};
        const Boom::Huis& h=Boom::Van(Boom::Huizen-1); const V n{1836.,2462.,0.}; const double w=std::atan2(n.y-h.at.y,n.x-h.at.x); v[1]={{h.at.x+std::cos(w)*(h.r-1.9),h.at.y+std::sin(w)*(h.r-1.9),h.at.z},w,n,h.at.z+120.,1}; return v; }();
    return all[size_t(std::clamp(i,0,Stuks-1))];
}
double Kanon::Duur(int i) { const Plek& p=Van(i); return 3.4+std::hypot(p.doel.x-p.at.x,p.doel.y-p.at.y)/260.; }
double Kanon::Helling(int i) { const Plek& p=Van(i); const V a=Baan_(i,0.),b=Baan_(i,.05); (void)p; return std::atan2(b.z-a.z,std::hypot(b.x-a.x,b.y-a.y)); }
V Kanon::Baan_(int i,double t)
{
    const Plek& p=Van(i); const double u=std::clamp(t/Duur(i),0.,1.),e=p.soort?u:1.-std::pow(1.-u,1.5),z0=p.at.z+1.9,z1=p.doel.z+(p.soort?1.5:16.),zc=2.*p.top-.5*(z0+z1);
    return {Meng(p.at.x,p.doel.x,e),Meng(p.at.y,p.doel.y,e),(1.-u)*(1.-u)*z0+2.*u*(1.-u)*zc+u*u*z1};
}
Zit Kanon::Zitten(int plek) const
{
    const Plek& p=Van(welk); const V r{-std::sin(p.yaw),std::cos(p.yaw),0.}; const double zij=plek%2?.34:-.34;
    if(!los) { const double op=Helling(welk)*Zacht(tijd/1.6); const V voor{std::cos(p.yaw)*std::cos(op),std::sin(p.yaw)*std::cos(op),std::sin(op)}; return {Plus(Plus({p.at.x,p.at.y,p.at.z+1.2},voor,1.55),r,zij),voor,Een(Kruis(voor,r))}; }
    const double t=tijd-Lont; const V a=Baan_(welk,t),b=Baan_(welk,t+.05),voor=Een(Plus(b,a,-1.)); return {Plus(a,r,zij*(1.+t*.8)),voor,Een(Kruis(voor,r))};
}
void Kanon::Step(Kern& k,Game& g,const Control& c,double dt)
{
    for(double& t:knal) t+=dt;
    (void)c;
    if(k.on!=Rit::Kogel) return;
    const Plek& p=Van(welk); const double was=tijd;
    // The fuse waits for a friend who is on his way to it.
    bool komt=false; if(!los && tijd<.7) for(const V& a:k.anderen) if(const double d=std::hypot(a.x-p.at.x,a.y-p.at.y);d<9. && d>1.6) komt=true;
    tijd+=dt*(komt && k.since<7.?.12:1.);
    if(was<.8 && tijd>=.8) k.Tell(Zeg::Lont,p.at); 
    if(!los && tijd>=Lont) { los=true; tijd=Lont; knal[size_t(welk)]=0.; k.Tell(Zeg::Boem,Baan_(welk,0.),1.,welk); k.juich=2.; if(k.praat) k.woorden.push_back({Kern::WBoem,welk}); }
    if(los && tijd-Lont>=Duur(welk)) {
        const V e=Baan_(welk,Duur(welk)); k.gedaan|=512u; const double w=p.yaw;
        if(p.soort) { k.Los(g,{e.x,e.y,1.4},w,4.,-12.); k.Tell(Zeg::Plons,{e.x,e.y,0.},2.4); } else { k.Los(g,e,w,3.,-3.); g.chute=true; k.Tell(Zeg::Scherm,e); } }
}
}
