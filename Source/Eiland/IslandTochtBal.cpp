// The snowball: from the summit down the north side of the mountain to where the river springs. It starts as big as he is and grows as it rolls; he sits in it and looks
// out, now upside down, now the right way up. Snowmen on the way stick to it with hat and carrot. It bounces, it never stops halfway, and at the bottom it bursts softly.
#include "IslandTochtKern.h"

namespace island::tocht
{
const Baan& Bal::Pad()
{
    // Drawn over the real slopes with tmp/pad.py: never steeper than seven in ten. The heights come from the land itself.
    static const Baan b=[] { static const double k[][2]={{-1190.,-2816.},{-1214.,-2824.},{-1244.,-2838.},{-1258.,-2862.},{-1248.,-2895.},{-1250.,-2922.},{-1238.,-2952.},{-1236.,-2982.},{-1256.,-3006.},{-1254.,-3036.},{-1244.,-3066.},{-1246.,-3098.},{-1236.,-3132.},{-1238.,-3158.},{-1268.,-3180.},{-1284.,-3212.},{-1306.,-3242.},{-1338.,-3270.},{-1356.,-3290.},{-1384.,-3308.},{-1406.,-3336.},{-1420.,-3362.},{-1426.,-3382.}};
        std::vector<V> v; for(const auto& q:k) v.push_back({q[0],q[1],0.}); Baan p; p.Trek(v,9.); for(V& q:p.p) q.z=Terrain(q.x,q.y); return p; }();
    return b;
}
bool NaarBal(double x,double y)
{
    // From where the cannon and the great bird set him down, straight to the ball. The fence of poles and ropes along the edge ran right across it.
    if(std::abs(x-SummitX)>60. || std::abs(y-SummitY)>80.) return false;
    const V b=Bal::Start(); const double ax=SummitX-18.,ay=SummitY-22.,dx=b.x-ax,dy=b.y-ay,t=std::clamp(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy),0.,1.); return std::hypot(x-ax-dx*t,y-ay-dy*t)<4.;
}
const std::vector<Vrijbaan>& Vrij()
{
    static const std::vector<Vrijbaan> all=[] { std::vector<Vrijbaan> v; const auto Langs=[&](const Baan& b,double van,double half,double laag,double hoog) { for(double s=van;s<b.lang;s+=1.5) { const Punt q=b.Op(s); v.push_back({q.at.x,q.at.y,q.at.z,std::atan2(q.ahead.y,q.ahead.x),half,laag,hoog}); } };
        Langs(Bal::Pad(),3.,4.8,1.4,7.5); Langs(Vlot::Rivier().loop,Vlot::Begin,3.6,.8,4.2); return v; }();
    return all;
}
V Bal::Start() { const V q=Pad().Op(3.).at; return {q.x,q.y,Terrain(q.x,q.y)}; }
const std::vector<Bal::Pop>& Bal::Poppen()
{
    static const std::vector<Pop> all=[] { std::vector<Pop> v; uint32_t d=5u; const auto K=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; }; const Baan& p=Pad(); for(double s=70.;s<p.lang-150. && v.size()<24;s+=24.+K()*10.) { const Punt q=p.Op(s); const double w=(K()-.5)*11.,x=q.at.x-q.ahead.y*w,y=q.at.y+q.ahead.x*w; v.push_back({x,y,Terrain(x,y),int(K()*4.)}); } return v; }();
    return all;
}
Zit Bal::Zitten() const { return {Plus({x,y,z},az,-.25),ax,az}; }      // his head comes out of it at the top

void Bal::Step(Kern& k,Game& g,const Control& c,double dt)
{
    for(double& t:weg) t=std::max(0.,t-dt);
    if(k.on!=Rit::Bal) return;
    const Baan& p=Pad(); tijd+=dt; const double was=z;
    // The slope under it, felt over as much ground as it covers; and the way: a wide gutter that leads to the spring.
    const double e=std::max(1.2,r),hier=Terrain(x,y),gx=(Terrain(x+e,y)-Terrain(x-e,y))/(2.*e),gy=(Terrain(x,y+e)-Terrain(x,y-e))/(2.*e),helt=std::hypot(gx,gy);
    s=std::max(s,p.Dichtst(x,y,s-4.,s+40.)); const Punt q=p.Op(s),v1=p.Op(s+9.+std::hypot(vx,vy)*.6); const double naar=std::atan2(v1.at.y-y,v1.at.x-x),opzij=(x-q.at.x)*-q.ahead.y+(y-q.at.y)*q.ahead.x,v=std::hypot(vx,vy);
    if(tijd<.05) koers=naar;
    // He leans to the left or to the right, and it goes there; where it strays far it is led back.
    const double stuur=std::clamp(c.steer,-1.,1.),trek=Zacht((std::abs(opzij)-5.)/9.); koers=Rond(koers+(stuur*1.25*(1.-trek)+std::clamp(Rond(naar-koers),-1.,1.)*(.8+2.4*trek))*dt);
    const double wens=std::clamp(5.5+13.*helt+1.5*std::max(0.,c.go),5.5,16.5),nv=v+(wens-v)*Traag(dt,lucht?.15:wens>v?.9:1.3); const double vw=std::atan2(vy,vx),kw=v<1.?koers:Rond(vw+Rond(koers-vw)*Traag(dt,lucht?.6:4.)); vx=std::cos(kw)*nv; vy=std::sin(kw)*nv;
    double nx=x+vx*dt,ny=y+vy*dt; if(g.Obstructed(nx,ny,z-r+.6,std::min(1.,r))) { nx=x+std::cos(naar)*nv*dt; ny=y+std::sin(naar)*nv*dt; }       // past whatever stands in the way
    x=nx; y=ny; const double grond=Terrain(x,y),daal=vx*gx+vy*gy;
    if(z-r>grond+.12) { vz-=Val*1.15*dt; if(!lucht && z-r>grond+.6) lucht=true; } else { if(lucht) { lucht=false; const double plof=daal-vz; if(plof>2.5) { k.Tell(Zeg::Bons,{x,y,grond},std::min(2.,.5+plof*.12)); if(plof>7.) { k.juich=1.2; k.Tell(Zeg::Lach,{x,y,z}); } vz=daal+std::min(4.5,plof*.38); } } else vz=std::max(daal,vz-Val*dt); }
    z+=vz*dt; if(z-r<grond) { z=grond+r; vz=std::max(vz,daal); } if(z>was+22.*dt) z=was+22.*dt; (void)hier;
    // Snow sticks: the further, the fatter. Below the snow it gets no bigger.
    const double sneeuw=y>-3330.?1.:0.; r=std::min(3.1,r+dt*nv*.0062*sneeuw);
    // It rolls: turned round the axis across its way, as fast as it covers ground.
    if(nv>.1) { const V as{-std::sin(kw),std::cos(kw),0.}; const double a=nv*dt/r*(lucht?.8:1.),co=std::cos(a),si=std::sin(a); const auto Draai=[&](V u) { const V kr=Kruis(as,u); const double pu=Punten(as,u)*(1.-co); return Een({u.x*co+kr.x*si+as.x*pu,u.y*co+kr.y*si+as.y*pu,u.z*co+kr.z*si+as.z*pu}); }; ax=Draai(ax); az=Draai(az); ay=Kruis(az,ax); }
    for(size_t i=0;i<Poppen().size() && i<32;i++) { const Pop& o=Poppen()[i]; if(weg[i]>0. || std::hypot(x-o.x,y-o.y)>r+.7 || z-r>o.z+2.) continue; weg[i]=45.; mee|=1u<<i; ++hoeden; r=std::min(3.1,r+.09); k.Tell(Zeg::Pop,{o.x,o.y,o.z+1.},1.,o.hoed,int(i)); k.juich=std::max(k.juich,.6); if(k.praat) k.woorden.push_back({Kern::WPop,int(i)}); }
    stil=nv<2.?stil+dt:0.;
    if(s>p.lang-2.5 || stil>2.5 || tijd>140.) {
        // Plof: a heap of snow, and he sits on top of it.
        k.gedaan|=64u; k.Tell(Zeg::Barst,{x,y,z},r); k.Tell(Zeg::Lach,{x,y,z}); k.juich=2.; const double h=g.Floor(x,y,z+1.); k.Los(g,{x,y,std::max(h,z-r)+.6},koers,3.,5.); }
}
}
