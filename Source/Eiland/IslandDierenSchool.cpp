// The whales off the coast (IslandDierenWild.h): a mother, her sister and a calf. Whoever looks out over deep water sees them blow, far away, three white
// plumes one after another, and now and then one of them comes right up out of the sea. Whoever honks or whistles has an answer: first the calf jumps, then
// the sister, then the mother, and the fourth time all three together. Whoever comes to them over the water has them swimming beside him for as long as he
// likes, and whoever lies still or swims there himself is looked at by the mother, very close by and very quietly. No engine types.
#include "IslandDierenKudde.h"

namespace island
{
using namespace wildernis;
using Wild=Dieren::Wild;
namespace
{
constexpr double Diepte=11.,Hoegroot[Wild::Scholen]={1.10,.94,.44},Naast[Wild::Scholen][2]={{0.,0.},{-14.,15.},{-1.5,-8.}};      // behind and beside the mother
bool Ruim(double x,double y,double r) { if(Terrain(x,y)>-Diepte) return false; for(int k=0;k<6;k++) if(Terrain(x+r*std::cos(k*1.047),y+r*std::sin(k*1.047))>-Diepte) return false; return true; }
}

void Wild::School(Game& g,Dieren& d,double dt)
{
    const Zicht& h=d.him; auto& s=zwemt; const Aard& a=Dieren::Van(Walvis); const double dh=std::hypot(h.x-s.x,h.y-s.y);
    if(!s.is) {
        if((s.kijkt-=dt)>0.) return;
        s.kijkt=1.7; if(g.space.Busy() || h.z>Terrain(h.x,h.y)+220. || h.speed>45.) return;
        // Before him first, then further to the sides; far enough off that nobody sees them come out of nothing.
        for(int k=0;k<4;k++) {
            const int n=s.zoekt++%26; const double way=h.yaw+(n+1)/2*.25*(n&1?1.:-1.),r=190.+70.*(n%3)+40.*Rand(),x=h.x+r*std::cos(way),y=h.y+r*std::sin(way); if(!Ruim(x,y,46.)) continue;
            double go=way+1.57; if(!Ruim(x+120.*std::cos(go),y+120.*std::sin(go),30.)) { go=way-1.57; if(!Ruim(x+120.*std::cos(go),y+120.*std::sin(go),30.)) continue; }
            s=Pod{}; s.is=true; s.x=x; s.y=y; s.way=s.wil=go; s.sprong=16.+12.*Rand(); s.zingt=5.;
            for(int i=0;i<Scholen;i++) { Dier& b=school[size_t(i)]; b=Dier(); b.soort=Soort::Walvis; b.scale=Hoegroot[i]; b.yaw=go; const double c=std::cos(go),q=std::sin(go); b.x=x+Naast[i][0]*c-Naast[i][1]*q; b.y=y+Naast[i][0]*q+Naast[i][1]*c; b.deep=9.; b.z=-a.hang*b.scale-9.; b.speed=2.; b.swims=true; b.luck=Rand(); b.clock=-1.4*i-1.; }
            return;
        }
        return;
    }
    if(dh>760. || g.space.Busy()) { s.is=false; s.kijkt=3.; return; }
    // Where they go: over the deep, or along with him.
    const bool water=!h.flies && h.z<2.6 && Terrain(h.x,h.y)<-4.5,samen=water && dh<(s.mee?230.:150.) && h.speed<19. && Terrain(h.x,h.y)<-7.5; if(samen && !s.mee) { s.kant=(s.x-h.x)*-std::sin(h.yaw)+(s.y-h.y)*std::cos(h.yaw)<0.?-1.:1.; s.sinds=0.; } s.mee=samen; s.sinds+=dt;
    double pace=2.3,gx=0.,gy=0.; const bool stil=samen && h.speed<1.6;
    if(stil) { s.ronde+=dt*.085*s.kant; s.way=s.ronde+1.57*s.kant; gx=h.x+15.*std::cos(s.ronde); gy=h.y+15.*std::sin(s.ronde); pace=std::clamp(std::hypot(gx-s.x,gy-s.y)*.5,1.3,7.); }
    else if(samen) { s.way=h.yaw; const double wide=13.+(h.foot?0.:3.); gx=h.x+5.*std::cos(h.yaw)-s.kant*wide*std::sin(h.yaw); gy=h.y+5.*std::sin(h.yaw)+s.kant*wide*std::cos(h.yaw); s.ronde=std::atan2(s.y-h.y,s.x-h.x); pace=std::clamp(h.speed+.35*std::hypot(gx-s.x,gy-s.y),2.,a.fast*1.25); }
    else {
        if((s.draait-=dt)<0.) { s.draait=.6; if(!Ruim(s.x+70.*std::cos(s.way),s.y+70.*std::sin(s.way),24.)) { bool vrij=false; for(double off:{.5,-.5,1.1,-1.1,1.8,-1.8,2.6,-2.6,3.14}) if(const double q=s.way+off;Ruim(s.x+80.*std::cos(q),s.y+80.*std::sin(q),24.)) { s.wil=q; vrij=true; break; } if(!vrij && dh>150.) { s.is=false; return; } } else if(std::abs(Rond(s.wil-s.way))<.05) s.wil=s.way+(Rand()-.5)*.25; }
        s.way=Rond(s.way+std::clamp(Rond(s.wil-s.way),-.16*dt,.16*dt)); gx=s.x+20.*std::cos(s.way); gy=s.y+20.*std::sin(s.way);
    }
    { const double dx=gx-s.x,dy=gy-s.y,q=std::hypot(dx,dy),go=std::min(q,pace*dt); if(q>.01) { const double nx=s.x+dx/q*go,ny=s.y+dy/q*go; if(Terrain(nx,ny)<-6.) { s.x=nx; s.y=ny; } } }
    // Who jumps, and when: by themselves now and then, and as soon as he makes himself heard.
    s.lag-=dt; if(toeter>.25 && dh<330. && s.lag<=0. && s.roept<0.) { s.roept=.35+dh*.0016; s.lag=3.2; s.gehoord=true; }
    if((s.sprong-=dt)<0.) { s.sprong=(samen?17.:30.)+22.*Rand(); if(s.roept<0.) { s.roept=0.; s.gehoord=false; } }
    unsigned nu=0u; if(s.roept>=0. && (s.roept-=dt)<0.) { if(s.gehoord) { const int n=s.nr++%4; nu=n==0?4u:n==1?2u:n==2?1u:7u; } else nu=1u<<int(Rand()*2.999); }
    // The room between a whale and what he is on, so many seconds from now when both go straight on: from side to side and from end to end, for both of them are long.
    const double boot=g.active==Foot?d.Busy()?5.:1.6:g.Ride().length,breed=g.active==Foot?d.Busy()?2.4:.8:g.Ride().width,ch=std::cos(h.yaw),sh=std::sin(h.yaw);
    const auto kier=[&](const Dier& w,double go,double t) {
        const double k=w.scale,cw=std::cos(w.yaw),sw=std::sin(w.yaw),x=h.x-w.x+(h.speed*ch-go*cw)*t,y=h.y-w.y+(h.speed*sh-go*sw)*t; double least=1.e9;
        for(double u:{-.45,0.,.45}) { const double px=x+u*boot*ch,py=y+u*boot*sh,m=std::clamp(px*cw+py*sw,a.rear*k,a.front*k); least=std::min(least,std::hypot(px-m*cw,py-m*sw)); }
        return least-1.6*k-.5*breed; };
    // A leap goes straight on for three seconds: only when that does not take her over his boat or onto it. Whoever cannot now lets another one go first; and when
    // none of them can, he hears her at once, and sees her blow when she is up: the leap comes as soon as there is room for it.
    const auto kan=[&](int i) {
        const Dier& w=school[size_t(i)]; if(!water) return true;
        for(double t=0.;t<=3.3;t+=.3) if(kier(w,std::max(w.speed,a.run*(i==2?.75:.9)),t)<1.5+w.scale) return false;
        return true; };
    if(nu && s.gehoord) {
        const auto nuKan=[&](int i) { const Dier& b=school[size_t(i)]; return !b.air && Terrain(b.x,b.y)<-8. && kan(i); };
        bool een=false; for(int i=0;i<Scholen;i++) een|=(nu>>i&1u) && nuKan(i);
        for(int i=Scholen-1;i>=0 && !een;i--) if(nuKan(i)) { nu=nu==7u?7u:1u<<i; een=true; }
        ++s.antwoorden; if(!een) for(int i=0;i<Scholen;i++) if(nu>>i&1u) { Dier& b=school[size_t(i)]; const double k=b.scale; d.Tell(Zeg::Stem,b.x,b.y,0.,k,Walvis); if(b.deep<.6*k) { ++s.pluimen; b.wait=6.; d.Tell(Zeg::Spuit,b.x+3.6*k*std::cos(b.yaw),b.y+3.6*k*std::sin(b.yaw),d.Water(g,b.x,b.y,0.),1.9*k,Walvis); } }
    }
    if((s.zingt-=dt)<0.) { s.zingt=21.+14.*Rand(); if(dh<270.) d.Tell(Zeg::Stem,school[0].x,school[0].y,0.,1.1,Walvis); }
    for(int i=0;i<Scholen;i++) {
        Dier& b=school[size_t(i)]; const double k=b.scale,c=std::cos(s.way),q=std::sin(s.way),along=Naast[i][0]*(stil?.6:1.),side=Naast[i][1]*(samen?s.kant:1.);
        double tx=s.x+along*c-side*q,ty=s.y+along*q+side*c; const double far=std::hypot(tx-b.x,ty-b.y),ver=std::hypot(h.x-b.x,h.y-b.y); b.clock+=dt; b.luck=std::fmod(b.luck+dt*.01,1.);
        // He is in her way: round him, never through his boat. Who would come too close within two and a half seconds dives, and goes through under him.
        const double ruim=3.5+4.5*k,cb=std::cos(b.yaw),sb=std::sin(b.yaw),hx=h.x-b.x,hy=h.y-b.y,opzij=hy*cb-hx*sb,marge=2.+1.5*k; const double nu0=water && ver<70.?kier(b,b.speed,0.):99.;
        const bool naastHem=nu0<marge; bool tegen=naastHem; for(double t=.4;t<2.6 && !tegen && nu0<60.;t+=.4) tegen=kier(b,b.speed,t)<marge;
        if(water && far>1. && ver<90.) { const double ux=(tx-b.x)/far,uy=(ty-b.y)/far,op2=hx*ux+hy*uy,naast=hy*ux-hx*uy,m=ruim+5.; if(op2>0. && op2<far && std::abs(naast)<m) { const double kant=naast>0.?-1.:1.; tx=h.x-uy*kant*1.3*m; ty=h.y+ux*kant*1.3*m; } }
        // Up for air, a plume, a while along the top, and down again with a bent back. Beside him they stay up longer.
        const double ronde=i==2?12.5:19.,op=samen?.74:.46,u=std::fmod(b.clock+1000.*ronde,ronde)/ronde; const bool boven=(u<op && !tegen) || b.air; const double want=tegen && !b.air?std::clamp(-Terrain(b.x,b.y)-4.,1.5,5.5):boven?0.:(samen?3.2:7.5)*std::sqrt(k);
        b.deep=Toe(b.deep,want,(tegen?3.6:boven?1.9:1.25)*dt); if(!b.air && b.deep<.25*k && b.wait<=0.) { b.wait=ronde*.55; ++s.pluimen; d.Tell(Zeg::Spuit,b.x+3.6*k*std::cos(b.yaw),b.y+3.6*k*std::sin(b.yaw),d.Water(g,b.x,b.y,0.),1.9*k,Walvis); } b.wait-=dt;
        if((nu>>i&1u) && !b.air) { b.leap=.01+.35*i*(nu==7u); } if(b.leap>0. && (b.leap-=dt)<=0. && Terrain(b.x,b.y)<-8.) if(b.leap=.3;kan(i)) { b.leap=0.; b.deep=0.; b.vz=a.jump*(i==2?.92:1.16+.06*(s.nr%3)); b.air=true; b.speed=std::max(b.speed,a.run*(i==2?.75:.9)); ++s.sprongen; d.Tell(Zeg::Sprong,b.x,b.y,0.,2.6*k,Walvis); d.Tell(Zeg::Spuit,b.x,b.y,0.,2.*k,Walvis); }
        if(b.leap>0. && !b.air && !kan(i)) { tx=b.x+30.*(c-hx/std::max(1.,ver)); ty=b.y+30.*(q-hy/std::max(1.,ver)); }        // she wants to leap: first a little further from him
        const double most=samen?a.fast*1.3:4.6,v=std::clamp(pace*(.55+.09*far)+(i==2?.4:0.),.7,most); const double ax=far<9.?tx+14.*c:tx,ay=far<9.?ty+14.*q:ty;
        if(b.air) { b.speed=std::max(b.speed,2.); d.Loop(g,b,b.x+40.*std::cos(b.yaw),b.y+40.*std::sin(b.yaw),b.speed,.5,dt); } else d.Loop(g,b,ax,ay,far<9.?std::max(.7,std::min(v,pace*(1.+.05*((tx-b.x)*c+(ty-b.y)*q)))):v,.5,dt);
        if(water && naastHem && !b.air && b.deep<3.) { const double weg=(opzij>0.?-1.:1.)*std::min(3.5*dt,marge-nu0),nx=b.x-sb*weg,ny=b.y+cb*weg; if(Terrain(nx,ny)<-6.) { b.x=nx; b.y=ny; } }
        b.at.watching=ver<40.; b.joy=std::max(0.,b.joy-dt); if(ver<16. && h.swims && b.met<=0.) { b.met=30.; d.Tell(Zeg::Zacht,b.x,b.y,0.,k,Walvis); } b.met=std::max(0.,b.met-dt);
    }
}
}
