// The shoals of the warm reef (natuur-zuid). No engine types; see IslandZuidVis.h.
#include "IslandZuidVis.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
namespace island::zuid
{
namespace
{
double Chance(uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return h/4294967296.; }
constexpr double Turn=6.283185307179586, Mesh=1.5; constexpr int Side=19;                     // the net of the floor: 27 m wide round its home
// How they swim: the pace they like, and how fast they are gone.
struct Way { int n; double size,pace,dash,room; };
constexpr Way Ways[]={ {60,1.,.7,4.6,1.}, {38,1.,.95,4.8,1.}, {8,1.,.55,4.2,1.}, {58,1.,1.5,5.2,1.}, {7,1.,.6,3.4,.8}, {4,1.,.7,3.4,1.1} };
}
int Shoals::Many(Fin sort) { return Ways[int(sort)].n; }
double Shoals::Size(Fin sort) { return Ways[int(sort)].size; }

double Shoals::Shoal::Floor(double x,double y) const
{
    const double u=std::clamp((x-home.x)/Mesh+Side/2,0.,Side-1.001),v=std::clamp((y-home.y)/Mesh+Side/2,0.,Side-1.001); const size_t i=size_t(u),j=size_t(v);
    return std::max({floor[j*Side+i],floor[j*Side+i+1],floor[(j+1)*Side+i],floor[(j+1)*Side+i+1]});
}

Shoals::Home Shoals::Find(int cx,int cy)
{
    const uint32_t seed=uint32_t(cx)*73856093u^uint32_t(cy)*19349663u^0x5ea51deu; double worth=0.,head=0.; Home best; best.seed=seed;
    if(Chance(seed+1u)>.86) return best;
    double hx=(cx+.5)*Cell,hy=(cy+.5)*Cell; const bool rock=HeadIn(hx,hy,Cell*.5);      // over a head of coral if there is one, else over the floor
    for(uint32_t k=rock?0u:1u;k<(rock?1u:9u);k++) {
        const double x=k?(cx+.12+.76*Chance(seed+10u+k*2u))*Cell:hx,y=k?(cy+.12+.76*Chance(seed+11u+k*2u))*Cell:hy,low=Terrain(x,y); if(low>-2.6 || low<-30. || !OwnReef(x,y)) continue;
        // Room for a shoal: water on all sides of it.
        int dry=0; for(int a=0;a<8;a++) dry+=Terrain(x+9.*std::cos(a*Turn/8.),y+9.*std::sin(a*Turn/8.))>-1.7; if(dry>2) continue;
        const double top=std::max(low,HeadOver(x,y,.9)),up=top-low,free=-top; if(free<(k?1.7:1.3)) continue; const double w=1.+std::min(up,5.)*.8+std::min(free,8.)*.12+Chance(seed+40u+k)*.6;
        if(w>worth) { worth=w; head=up; best.good=true; best.x=x; best.y=y; best.z=top; best.deep=-low; }
    }
    if(!best.good) return best;
    const double d=Chance(seed+3u); const bool deep=best.deep-head>6.5;
    best.sort=deep && d<.34?Fin::Silver:head>.9?(d<.58?Fin::Gold:d<.76?Fin::Parrot:d<.88?Fin::Striped:Fin::Yellow):d<.50?Fin::Blue:d<.72?Fin::Yellow:d<.90?Fin::Striped:Fin::Gold;
    return best;
}

// The net of the floor under a shoal, two dozen knots a turn: nothing waits for it.
bool Shoals::Learn(Shoal& s)
{
    for(int k=0;k<26 && s.known<Side*Side;k++,s.known++) { const double x=s.home.x+(s.known%Side-Side/2)*Mesh,y=s.home.y+(s.known/Side-Side/2)*Mesh; s.floor[size_t(s.known)]=float(std::max(Terrain(x,y),HeadOver(x,y,.6))); }
    return s.known>=Side*Side;
}

void Shoals::Step(double dt,const Sky& sky,std::span<const Hand> hands,double x,double y,double z,bool here)
{
    dt=std::min(dt,.1); bursts.clear(); if(dt<=0.) return;
    if(!hands.empty()) { const Hand& h=hands[0]; still=std::sqrt(h.vx*h.vx+h.vy*h.vy+h.vz*h.vz)<.35 && !h.wheels && h.z<-.3?still+dt:0.; } nibble-=dt;
    // One square a turn: does somebody live there, and is he near enough to be met?
    if(here && z<34.) {
        constexpr int Wide=5; look=(look+1)%(Wide*Wide); const int cx=int(std::floor(x/Cell))+look%Wide-Wide/2,cy=int(std::floor(y/Cell))+look/Wide-Wide/2;
        const int64_t key=int64_t(cx)*1000003+cy; auto it=homes.find(key); if(it==homes.end()) { if(homes.size()>400) homes.clear(); it=homes.emplace(key,Find(cx,cy)).first; } const Home& h=it->second;
        if(h.good && std::hypot(h.x-x,h.y-y)<Come && Count()+Many(h.sort)<=Most) {
            Shoal* room=nullptr; bool there=false; for(Shoal& s:all) { if(s.on && s.home.seed==h.seed && s.home.x==h.x) there=true; else if(!s.on && !room) room=&s; }
            if(!there && room) { Shoal& s=*room; s=Shoal{}; s.on=true; s.home=h; s.n=Many(h.sort); s.t=40.*Chance(h.seed+5u); s.mx=h.x; s.my=h.y; }
        }
    }
    for(Shoal& s:all) if(s.on) {
        const double far=std::hypot(s.home.x-x,s.home.y-y); s.goes=!here || z>40. || far>Go; if(!Learn(s)) continue;
        s.grow=std::clamp(s.grow+(s.goes?-dt:dt)*.8,0.,1.); if(s.goes && s.grow<=0.) { s.on=false; continue; }
        Swim(s,dt,sky,hands);
    }
}

void Shoals::Swim(Shoal& s,double dt,const Sky& sky,std::span<const Hand> hands)
{
    const Way& W=Ways[int(s.home.sort)]; const Fin sort=s.home.sort; const uint32_t seed=s.home.seed; const double sleep=std::clamp((sky.night-.35)*2.2,0.,1.),lazy=1.-.6*sleep; const bool first=s.fresh; s.fresh=false;
    s.t+=dt*lazy; const double t=s.t,phase=Turn*Chance(seed+7u),way=Chance(seed+8u)<.5?-1.:1.; const Hand* him=hands.empty()?nullptr:&hands[0]; const double hx=him?him->x:0.,hy=him?him->y:0.,hz=him?him->z+him->tall*.55:0.; const bool wet=him && hz<-.2 && !him->wheels;
    // The path of a shoal that goes about: a round with a dent in it.
    const double R=sort==Fin::Blue?8.2:sort==Fin::Striped?4.2:5.2; const auto path=[&](double when,double& px,double& py) { const double a=phase+way*when*W.pace/R,r=R*(1.+.22*std::sin(2.*a+phase*3.)); px=s.home.x+r*std::cos(a); py=s.home.y+r*std::sin(a); };
    // The middle of the silver ring: it stands in the open water over its home; when he hangs still inside it, it stays round him.
    if(sort==Fin::Silver) {
        double gx=s.home.x+1.5*std::sin(t*.05+phase),gy=s.home.y+1.5*std::cos(t*.043),gz=std::clamp(s.home.z*.5,-9.,-3.2);
        if(wet && still>.6 && std::hypot(hx-s.mx,hy-s.my)<3.4 && std::hypot(hx-s.home.x,hy-s.home.y)<7.5) { gx=hx; gy=hy; gz=std::min(hz,-1.9); }
        if(s.mz==0.) s.mz=gz;
        const double k=std::min(1.,dt*.5); s.mx+=(gx-s.mx)*k; s.my+=(gy-s.my)*k; s.mz+=(gz-s.mz)*k;
    }
    const bool curious=sort==Fin::Striped && wet && still>3. && std::hypot(hx-s.home.x,hy-s.home.y)<12.; int fled=0; double fx=0.,fy=0.,fz=0.; const double flow=phase+.6*std::sin(t*.09);
    for(int i=0;i<s.n;i++) {
        Swimmer& f=s.fish[size_t(i)]; const uint32_t own=seed+100u+uint32_t(i)*16u; const double a=Chance(own),b=Chance(own+1u),c=Chance(own+2u),d=Chance(own+3u);
        double x=0.,y=0.,z=0.,face=1.e9,nose=0.,lead=0.; const double hover=.10*std::sin(t*(1.+.5*c)+d*Turn);
        switch(sort) {
        case Fin::Gold: {        // a cloud over the coral, all with their noses into the same slow stream
            const double r=2.7*std::sqrt(a),q=b*Turn+.25*std::sin(t*.31+c*Turn),lift=.45*std::sin(t*.55+r*.8+q); x=s.home.x+std::cos(q)*r+.35*std::sin(t*.7+d*Turn); y=s.home.y+std::sin(q)*r+.35*std::cos(t*.6+c*Turn); z=s.home.z+.55+(c*2.3+.3*lift)*(1.15-r*.22); face=flow+.35*std::sin(t*.8+d*Turn); break; }
        case Fin::Blue: case Fin::Yellow: {        // a stream that bends like a ribbon
            const bool blue=sort==Fin::Blue; const double length=blue?7.5:3.6,at=t-(a-.5)*length/W.pace; double u,v,u2,v2; path(at,u,v); path(at+.25,u2,v2); const double l=std::max(1e-6,std::hypot(u2-u,v2-v)),nx=-(v2-v)/l,ny=(u2-u)/l,fat=blue?1.5*(1.-1.6*(a-.5)*(a-.5)):1.1;
            const double off=(b-.5)*2.*fat*.8+.2*std::sin(t*.9+d*Turn); x=u+nx*off; y=v+ny*off; const double high=std::min(-1.4,s.home.z+1.6+1.1*std::sin(at*.21+phase)); z=high+(c-.5)*(blue?1.7:1.2)+hover; face=std::atan2(v2-v,u2-u); lead=1.; break; }
        case Fin::Silver: {      // one ring, thick as a tower
            const double r=2.55+1.35*a,q=b*Turn+way*t*.44*(1.12-.24*a); x=s.mx+std::cos(q)*r; y=s.my+std::sin(q)*r; z=s.mz+(c-.5)*3.4+.35*std::sin(q*2.+t*.3); face=q+way*Turn/4.; lead=1.; break; }
        case Fin::Striped: {
            if(curious) { const double q=i*Turn/s.n+.13*t,r=1.75+.55*a+.22*std::sin(t*.6+b*Turn); x=hx+std::cos(q)*r; y=hy+std::sin(q)*r; z=hz+(c-.5)*1.1+hover; face=q+Turn/2.; }
            else { double u,v; path(t-(a-.5)*5.,u,v); x=u+(b-.5)*2.; y=v+(d-.5)*2.; z=s.home.z+1.+1.2*c+hover; }
            break; }
        default: {               // from coral to coral: down with the nose, a nibble, and on
            const double beat=t/(6.5+2.*a)+b; const uint32_t n=own+7u+uint32_t(std::floor(beat))*4u; const double part=beat-std::floor(beat),q=Chance(n)*Turn,r=1.2+5.2*Chance(n+1u); x=s.home.x+std::cos(q)*r; y=s.home.y+std::sin(q)*r; z=s.Floor(x,y)+.62; const bool eats=part>.35 && part<.85;
            if(eats) { nose=-.62; z-=.14+.05*std::sin(t*9.); if(nibble<0. && std::hypot(f.x-x,f.y-y)<.5) { nibble=.9+Chance(uint32_t(t*10.))*1.3; bursts.push_back({f.x,f.y,f.z,.4,true}); } } else z+=.5*std::sin(std::min(part,.35)/.35*Turn/2.); break; }
        }
        // Where the bottom comes up out of the water nobody has a place: it lies nearer home then.
        for(int k=0;k<5 && s.Floor(x,y)>-1.1;k++) { x=s.home.x+(x-s.home.x)*.6; y=s.home.y+(y-s.home.y)*.6; }
        // At night they hang low between the coral, each by itself.
        if(sleep>0.) { const double low=s.Floor(x,y)+.35+.5*c; if(z>low) z+=(low-z)*sleep*.85; face=face>1.e8?face:face+sleep*(d-.5)*4.; }
        const double floor=std::max(s.Floor(x,y),first?-1.e9:s.Floor(f.x+f.vx*.7,f.y+f.vy*.7))+.30+.10*c; z=std::min(std::max(z,floor),-.45-.2*d);
        if(first) { f.x=x; f.y=y; f.z=z; f.yaw=face<1.e8?face:phase; f.beat=d*Turn; f.size=W.size*(.78+.44*Chance(own+5u)); }
        // Towards its own place in the shoal, never faster than it can.
        const double gx=x-f.x,gy=y-f.y,gz=z-f.z,far=std::sqrt(gx*gx+gy*gy+gz*gz),most=(f.fright>.05?W.dash*.6:W.pace*(lead>0.?2.1:1.7)+std::min(1.4,far*.35)),pull=lead>0.?2.6:1.5,go=std::min(far*pull,most); double vx=far>1e-6?gx/far*go:0.,vy=far>1e-6?gy/far*go:0.,vz=far>1e-6?gz/far*go*.8:0.,quick=4.;
        // Whoever comes is given room, before he is there: aside, and round behind him together again.
        f.fright=std::max(0.,f.fright-dt*1.3); double hard=0.,ox=0.,oy=0.,oz=0.;
        for(const Hand& h:hands) {
            const double mid=std::clamp(f.z,h.z,h.z+h.tall),dx=f.x-h.x,dy=f.y-h.y,dz=f.z-mid,l=std::max(.02,std::sqrt(dx*dx+dy*dy+dz*dz)),pace=std::sqrt(h.vx*h.vx+h.vy*h.vy+h.vz*h.vz),room=(.85+std::min(pace*.55,2.6))*W.room+h.half; if(l>room) continue;
            const double push=1.-l/room,sideways=pace>.4?(dx*h.vy-dy*h.vx)/pace:0.,side=sideways>=0.?1.:-1.,to=W.dash*(.35+.9*push); double ux=dx/l,uy=dy/l,uz=dz/l*.8;
            if(pace>.4) { const double sx=h.vy/pace*side,sy=-h.vx/pace*side,ahead=(dx*h.vx+dy*h.vy)/pace; if(ahead>-.2) { ux=ux*.55+sx*.75; uy=uy*.55+sy*.75; } }
            vx=vx*(1.-push)+ux*to; vy=vy*(1.-push)+uy*to; vz=vz*(1.-push)+uz*to*.7; quick=13.; if(pace>.8 && f.fright<.05) { fled++; fx+=f.x; fy+=f.y; fz+=f.z; } if(pace>.4) f.fright=1.; const double must=h.half+.42-l; if(must>hard) { hard=must; ox=dx/l; oy=dy/l; oz=dz/l; }
        }
        const double k=std::min(1.,dt*quick); f.vx+=(vx-f.vx)*k; f.vy+=(vy-f.vy)*k; f.vz+=(vz-f.vz)*k;
        const double v=std::sqrt(f.vx*f.vx+f.vy*f.vy+f.vz*f.vz); if(v>W.dash*1.25) { const double cut=W.dash*1.25/v; f.vx*=cut; f.vy*=cut; f.vz*=cut; }
        // Coral is a wall: what stands higher than it swims it does not enter; it goes up along it, and over.
        double nx=f.x+f.vx*dt,ny=f.y+f.vy*dt; f.z+=f.vz*dt; if(hard>0.) { const double m=std::min(hard,9.*dt); nx+=ox*m; ny+=oy*m; f.z+=oz*m; }
        if(s.Floor(nx,ny)+.16>f.z+4.*dt) { nx=s.Floor(nx,f.y)+.16<=f.z?nx:f.x; ny=nx==f.x && s.Floor(f.x,ny)+.16<=f.z?ny:f.y; f.vz=std::max(f.vz,1.1+1.2*Chance(own+6u)); f.vx*=.8; f.vy*=.8; }
        f.x=nx; f.y=ny; const double under=s.Floor(f.x,f.y)+.16; if(f.z<under) { f.z=std::min(under,f.z+4.*dt); f.vz=std::max(f.vz,.3); }
        if(f.z>-.38) { f.z=-.38; f.vz=std::min(f.vz,0.); }
        if(under>-.5) { const double l=std::max(.1,std::hypot(s.home.x-f.x,s.home.y-f.y)); f.vx+=(s.home.x-f.x)/l*dt*9.; f.vy+=(s.home.y-f.y)/l*dt*9.; }
        // Its nose goes where it goes; hardly moving, it looks the way the shoal looks.
        const double flat=std::hypot(f.vx,f.vy),mine=flat>.05?std::atan2(f.vy,f.vx):f.yaw,see=std::clamp((flat-.25)/.35,0.,1.); double to=mine; if(face<1.e8) to=face+std::remainder(mine-face,Turn)*(curious || sort==Fin::Gold?see:1.);
        f.yaw=std::remainder(f.yaw+std::remainder(to-f.yaw,Turn)*std::min(1.,dt*(f.fright>.3?11.:4.5)),Turn); const double tilt=nose!=0. && far<.6?nose:std::clamp(std::atan2(f.vz,std::max(.5,flat)),-.55,.55); f.pitch+=(tilt-f.pitch)*std::min(1.,dt*5.);
        f.beat=std::fmod(f.beat+dt*(5.+7.5*std::min(v,3.)),Turn*64.);
    }
    s.shy-=dt; if(fled>4 && s.shy<=0.) { s.shy=2.5; bursts.push_back({fx/fled,fy/fled,fz/fled,std::min(1.,fled/18.),false}); }
}
}
