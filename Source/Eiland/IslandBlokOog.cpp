// The lens on the island of blocks (IslandBlokOog.h).
#include "IslandBlokOog.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr double Lens=.16,Kussen=.34,Draai=4.6,Opzij=2.7;      // so thick the lens is, so much room it likes to have, and how many metres of the way back a radian counts for, and a metre to the side
double Deel(double k,double dt) { return 1.-std::exp(-k*dt); }
double Klem(double v,double a,double b) { return v<a?a:v>b?b:v; }
}

void Oog::Stap(const Grond& g,double hx,double hy,double hz,double yaw,double pitch,double lang,double dt)
{
    // His height, followed softly: a stair is a slope for the lens, a jump half a jump. Never further behind than would show.
    if(vers) { hoogte=was=hz; opv=achter=klim=0.; ver=OogVer; }
    const int delen=std::max(1,int(std::ceil(dt*120.-1.e-6))); const double h=dt/delen;
    // Up a long stair it knows how fast he climbs, or it would hang a metre behind.
    const double nu=Klem((hz-was)/std::max(dt,1.e-4),-9.,9.); was=hz;
    for(int n=0;n<delen && !vers;n++) { constexpr double w=11.; klim+=(nu-klim)*Deel(7.,h); opv+=((hz+klim*2./w-hoogte)*w*w-2.*w*opv)*h; hoogte+=opv*h; }
    if(std::abs(hz-hoogte)>1.3) { hoogte=hz+Klem(hoogte-hz,-1.3,1.3); }

    const double cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),dx=cy*cp,dy=sy*cp,dz=sp;
    // From the middle of his chest, which is always free, up to beside his head; and from there back.
    const double borst=std::min(hoogte,hz+.9)+1.12*lang; 
    // As long as his own eyes are dry the lens keeps out of the water as well: not into a fountain behind him, not under the sea when he looks up from the beach. Softly: water never pushes it.
    const double nat=Spiegel(g,hx,hy,hz+.3); const bool droog=nat<hz+1.45*lang-.05; const int water=droog?8:0;
    const double bz=std::max(Klem(borst,hz+.55,hz+1.45*lang),droog?nat+Lens+.06:-99.);
    const bool voor=achter>.45;     // an awning he stays under counts as a roof after a moment (see below)
    const auto vrij=[&](double x0,double y0,double z0,double ex,double ey,double ez,double tot,double dik,int nog=0,bool dak=false) { return Vrij(g,x0,y0,z0,ex,ey,ez,tot,dik,2+nog,dak?1.e9:hz+1.8*lang); };
    const auto echt=[&](double x0,double y0,double z0,double ex,double ey,double ez,double tot,double dik) { return Vrij(g,x0,y0,z0,ex,ey,ez,tot,dik,1); };      // where he is himself everything counts
    const double boven=echt(hx,hy,bz,0.,0.,1.,.95*lang+Kussen,Lens)-.10; double wilh=Klem(boven,.0,.72*lang),hoogst=wilh;
    // Below a low roof the lens hangs lower: it looks along under it all the way back, and does not come closer for it.
    if(const double terug=echt(hx,hy,bz,-cy,-sy,0.,OogVer*zoom*lang*cp,Lens);sp<.35) for(double q:{.8,1.6,2.4,3.2,4.}) { if(q>terug) break; const double lucht=sp/std::max(.2,cp)*q-.06; wilh=std::min(wilh,std::max(0.,vrij(hx-cy*q,hy-sy*q,bz,0.,0.,1.,2.6,Lens,0,voor)+lucht)); if(voor) hoogst=std::min(hoogst,std::max(0.,vrij(hx-cy*q,hy-sy*q,bz,0.,0.,1.,2.6,Lens)+lucht)); }
    hoog=vers?wilh:wilh<hoog?std::max(0.,std::min(boven,hoog+(wilh-hoog)*Deel(12.,dt))):hoog+(wilh-hoog)*Deel(3.,dt);
    const double sz=bz+hoog,rx=-sy,ry=cy,ruimte=echt(hx,hy,sz,rx,ry,0.,.62+Kussen,Lens)-.10,wilz=Klem(ruimte,0.,.52)*(1.-.75*std::max(0.,-sp-.55)/.45);
    zij=vers?wilz:wilz<zij?std::max(0.,std::min(ruimte,zij+(wilz-zij)*Deel(14.,dt))):zij+(wilz-zij)*Deel(3.,dt);
    const double ax=hx+rx*zij,ay=hy+ry*zij;
    // How far back: as far as the lens itself can go is the end of it. Long before that it already comes closer, because it feels round it: what would be in the way after a
    // small turn or a step aside counts as well, less the further it is. So its way in and out is a slope, however square the corners are.
    const double tot=OogVer*zoom*lang,hard=vrij(ax,ay,sz,-dx,-dy,-dz,tot,Lens); double zacht=droog?std::min(hard,vrij(ax,ay,sz,-dx,-dy,-dz,tot,Lens,water)):hard;
    for(double af:{.09,.18,.28,.4,.55,.75}) for(int kant:{-1,1}) { const double extra=Draai*af; if(extra>=zacht) continue; const double cz=std::cos(yaw+kant*af),ss=std::sin(yaw+kant*af); zacht=std::min(zacht,extra+vrij(ax,ay,sz,-cz*cp,-ss*cp,-dz,std::min(tot,zacht),Lens,water)); }
    for(double af:{.12,.26}) for(int kant:{-1,1}) { const double extra=Draai*af; if(extra>=zacht || pitch+kant*af>1.3 || pitch+kant*af<-1.4) continue; const double c2=std::cos(pitch+kant*af),s2=std::sin(pitch+kant*af); zacht=std::min(zacht,extra+vrij(ax,ay,sz,-cy*c2,-sy*c2,-s2,std::min(tot,zacht),Lens,water)); }
    // The same for a step to any side: round the corner that he comes to, the wall will be close behind him.
    for(int r=0;r<12;r++) {
        const double a=r*.5235987756,ex=std::cos(a),ey=std::sin(a),kan=std::max(0.,echt(ax,ay,sz,ex,ey,0.,1.5,Lens)-.06);
        for(double q:{.2,.45,.75,1.1,1.45}) { const double stap=std::min(q,kan),extra=Opzij*stap; if(extra<zacht) zacht=std::min(zacht,extra+vrij(ax+ex*stap,ay+ey*stap,sz,-dx,-dy,-dz,std::min(tot,zacht),Lens,water)); if(q>=kan) break; }
    }
    // A trunk or the edge of an awning between him and the lens goes by. When it stays there, the lens comes to his side of it: before the trunk, and lower along under the
    // awning, all the way back when there is room. It goes up again when from up there he would be seen.
    const double op1=voor?bz+hoogst:sz,ver1=voor?vrij(ax,ay,op1,-dx,-dy,-dz,tot,Lens):std::min(zacht,hard); achter=Vrij(g,ax,ay,op1,-dx,-dy,-dz,tot,.05,1)<ver1-.05?achter+dt:std::max(0.,achter-dt*3.); achter=std::min(achter,1.4);
    if(voor) zacht=std::min({zacht,std::max(.5,Vrij(g,ax,ay,sz,-dx,-dy,-dz,tot,.05,1)-.2),std::max(.5,vrij(ax,ay,sz,-dx,-dy,-dz,tot,Lens,0,true))});
    // An awning or a crown it may go through, but it does not come to rest in one: it stays on this side of it, or goes all the way past.
    const auto los=[&](double q) { return Vrij(g,ax-dx*q,ay-dy*q,sz-dz*q,-dx,-dy,-dz,.01,voor?Lens-.02:.24,1)>0.; };
    if(const double rust=std::min(zacht,hard);!los(rust)) { double a=rust,b=rust; while(a>.6 && !los(a)) a-=.1; while(b<hard && !los(b)) b+=.1; if(a>1.2 || voor) zacht=std::max(.5,a-.05); else if(b<hard) zacht=b; else if(a>.6) zacht=a-.05; }
    ver=vers?std::min(hard,zacht):zacht<ver?ver+std::max((zacht-ver)*Deel(34.,dt),-16.*dt):ver+std::min((zacht-ver)*Deel(2.6,dt),4.*dt);
    // A post or a trunk close before the lens, just aside, fills half the picture. As long as he moves it goes by; when he stands still there the lens comes past it, slowly.
    const bool stil=!vers && std::abs(hx-wasX)+std::abs(hy-wasY)<.004+.25*dt && std::abs(std::remainder(yaw-wasYaw,6.283185307179586))<.002+.12*dt; wasX=hx; wasY=hy; wasYaw=yaw; staat=stil?staat+dt:0.;
    ver=std::min(ver,hard); double komt=0.;
    if(staat>.45) for(double af:{.14,.28,.42,.56}) for(int kant:{-1,1}) {
        const double cz=std::cos(yaw+kant*af),ss=std::sin(yaw+kant*af),d=Vrij(g,ax-dx*ver,ay-dy*ver,sz-dz*ver,cz*cp,ss*cp,dz,1.9,.05); if(d<1.85) komt=std::max(komt,d*std::cos(af)+.45);
    }
    komt=Klem(komt,0.,std::max(0.,ver-1.7)); naast=vers?0.:naast+(komt-naast)*Deel(komt>naast?2.6:1.8,dt); naast=std::min(naast,std::max(0.,ver-.5)); vers=false;
    const double tot2=ver-naast; x=ax-dx*tot2; y=ay-dy*tot2; z=sz-dz*tot2;
}
}
