// The space station, what floats in it, the sledge and the moon: see IslandRuimte.h. Engine-free, tested by Tests/Ruimte.cpp.
#include "IslandSim.h"
#include "IslandRuimte.inl"
#include <algorithm>
#include <cmath>

namespace island
{
using namespace ruimte_;
namespace {
constexpr double Pi=3.14159265358979323846;
double Turned(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
double Toward(double from,double to,double step) { return from<to?std::min(to,from+step):std::max(to,from-step); }
constexpr double Sx=Spaceport::StationX,Sy=Spaceport::StationY,Sz=Spaceport::StationZ;
double ToTube(const double (&t)[7],double x,double y,double z)
{
    const double ax=t[3]-t[0],ay=t[4]-t[1],az=t[5]-t[2],bx=x-t[0],by=y-t[1],bz=z-t[2];
    const double u=std::clamp((ax*bx+ay*by+az*bz)/(ax*ax+ay*ay+az*az),0.,1.),dx=bx-ax*u,dy=by-ay*u,dz=bz-az*u;
    return std::sqrt(dx*dx+dy*dy+dz*dz)-t[6];
}
double ToBox(const double (&b)[6],double x,double y,double z)
{
    const double dx=std::abs(x-b[0])-b[3],dy=std::abs(y-b[1])-b[4],dz=std::abs(z-b[2])-b[5];
    const double ox=std::max(0.,dx),oy=std::max(0.,dy),oz=std::max(0.,dz);
    return std::sqrt(ox*ox+oy*oy+oz*oz)+std::min(0.,std::max({dx,dy,dz}));
}
template<class F> void Slope(F f,double x,double y,double z,double& nx,double& ny,double& nz)
{
    constexpr double e=.02; nx=f(x+e,y,z)-f(x-e,y,z); ny=f(x,y+e,z)-f(x,y-e,z); nz=f(x,y,z+e)-f(x,y,z-e);
    const double l=std::sqrt(nx*nx+ny*ny+nz*nz); if(l<1e-9) { nx=ny=0.; nz=1.; } else { nx/=l; ny/=l; nz/=l; }
}
}
const double Ruimte::Holes[Ruimte::HoleCount][2]={{-52,38},{-44,33},{-59,31},{-61,42},{-46,47},{-54,51},{-38,41},{-66,36},{-51,25},{-40,25},{-57,60}};

double Ruimte::Rooms(double x,double y,double z)
{
    double d=1e9;
    for(const auto& b:Balls) d=std::min(d,std::sqrt((x-b[0])*(x-b[0])+(y-b[1])*(y-b[1])+(z-b[2])*(z-b[2]))-b[3]);
    for(const auto& t:Tubes) d=std::min(d,ToTube(t,x,y,z));
    return d;
}
double Ruimte::Hull(double x,double y,double z)
{
    double solid=std::abs(Rooms(x,y,z)-Wall*.5)-Wall*.5;                     // the wall lies round the rooms
    for(const auto& t:Doors) {
        const double d=ToTube(t,x,y,z);
        solid=std::min(solid,std::abs(d-Wall*.5)-Wall*.5);                     // and round the doorways, that go right through it
    }
    for(const auto& t:Doors) {
        // Open: the tube itself, also past its ends.
        const double ax=t[3]-t[0],ay=t[4]-t[1],az=t[5]-t[2],l=std::sqrt(ax*ax+ay*ay+az*az);
        double longer[7]={t[0]-ax/l*3.,t[1]-ay/l*3.,t[2]-az/l*3.,t[3]+ax/l*3.,t[4]+ay/l*3.,t[5]+az/l*3.,t[6]};
        solid=std::max(solid,-ToTube(longer,x,y,z));
    }
    solid=std::max(solid,-Rooms(x,y,z));                                      // no doorway stands inside a room
    for(const auto& b:Boxes) solid=std::min(solid,ToBox(b,x,y,z));
    return solid;
}
double Ruimte::Moon(double x,double y)
{
    x-=MoonX; y-=MoonY; const double r2=x*x+y*y;
    double z=std::sqrt(std::max(MoonRound*MoonRound-r2,1.))-MoonRound;
    z+=.55*std::sin(x/13.1+1.)*std::cos(y/16.7)+.22*std::sin(x/5.3+y/7.9)*std::cos(y/6.1-.7);
    for(const auto& c:Craters) {
        const double q=std::hypot(x-c[0],y-c[1])/c[2]; if(q>1.9) continue;
        if(q<1.) z-=c[3]*std::pow(1.-q*q,1.35);
        z+=c[3]*.30*std::exp(-std::pow((q-1.06)/.20,2.));
    }
    for(const auto& h:Holes) { const double q=std::hypot(x-h[0],y-h[1])/1.05; if(q<1.9) z+=.13*std::exp(-std::pow((q-1.18)/.22,2.))-.45*std::max(0.,1.-q*q); }      // the mouths of the mouse holes
    return MoonZ+z;
}

void Ruimte::Settle()
{
    if(ready) return;
    ready=true; things.clear();
    int i=0; for(const Home& h:Homes) { Thing t; t.kind=Kind(h.kind); t.x=Sx+h.x; t.y=Sy+h.y; t.z=Sz+h.z; t.r=h.r; t.home=i++; t.turn=Rand()*6.; t.spin=(Rand()-.5)*.5; t.vx=(Rand()-.5)*.12; t.vy=(Rand()-.5)*.12; t.vz=(Rand()-.5)*.12; things.push_back(t); }
    sledge={Sx+SledgeAt[0],Sy+SledgeAt[1],Sz+SledgeAt[2],Pi*.5,0.,0.,0.,false};
    for(int m=0;m<MouseCount;m++) { Mouse& q=mice[size_t(m)]; q.hole=m; q.x=MoonX+Holes[m][0]; q.y=MoonY+Holes[m][1]; q.wait=1.+m*.7; }
}
void Ruimte::Arrive(Game&) { ready=false; Settle(); rides=walks=false; spent=0.; puff=roll=9.; puffs=0; }
void Ruimte::Leave(Game&) { rides=walks=false; low=still=0.; }

// ------------------------------------------------------------------ what he can do
bool Ruimte::AtDoor(const Pose& p) const
{
    const double x=p.x-Sx,y=p.y-Sy,z=p.z+.6-Sz,flat=std::hypot(x,y);
    return (z>DoorZ-1.4 && z<DoorZ+2.6 && flat<DoorWide) || (z<=DoorZ-1.4 && std::hypot(flat,z-CapsuleZ)<CapsuleWide);
}
Ruimte::Offer Ruimte::Near(const Game& g) const
{
    if(!ready || g.space.trip!=Spaceport::Floating) return Offer::Nothing;
    const Pose& p=g.fleet[Foot];
    if(rides) return Offer::Off;
    if(std::sqrt(std::pow(p.x-sledge.x,2)+std::pow(p.y-sledge.y,2)+std::pow(p.z-sledge.z,2))<3.6) return Offer::Sledge;
    if(walks) {
        const double x=p.x-MoonX,y=p.y-MoonY;
        if(std::hypot(x-EagleX,y-EagleY)<4.6) return Offer::Home;
        if(!flag && std::hypot(x-FlagX,y-FlagY)<3.4) return Offer::Flag;
        if(std::hypot(x-CheeseX,y-CheeseY)<24. && low<.4) return Offer::Bite;
        return Offer::Nothing;
    }
    if(std::hypot(p.x-Sx,p.y-Sy-25.)<6.4 && std::abs(p.z-Sz)<6.4) return Offer::Lights;
    return spent>Early && puff>Calm && AtDoor(p)?Offer::Home:Offer::Zoef;
}
bool Ruimte::Use(Game& g)
{
    Pose& p=g.fleet[Foot]; const Offer what=Near(g);
    switch(what) {
    case Offer::Sledge: rides=true; walks=false; sledge.stands=false; sledge.v=0.; g.space.vx=g.space.vy=g.space.vz=0.; Tell(Say::Aboard,p.x,p.y,p.z); told.push_back({Ride,1,0.,0.,0.,0.}); return true;
    case Offer::Off: {
        rides=false; told.push_back({Ride,0,sledge.x,sledge.y,sledge.z,sledge.yaw});
        const double ground=Moon(p.x,p.y); const bool land=std::hypot(p.x-MoonX,p.y-MoonY)<MoonEdge+10. && p.z<ground+14.;
        const double c=std::cos(sledge.yaw),s=std::sin(sledge.yaw);
        p.x=sledge.x-s*1.7; p.y=sledge.y+c*1.7;
        if(land) { walks=true; p.z=std::max(sledge.z,Moon(p.x,p.y)); low=p.z-Moon(p.x,p.y); g.space.vz=0.; } else p.z=sledge.z;
        g.space.vx=g.space.vy=0.; sledge.v=0.; Tell(Say::Aboard,p.x,p.y,p.z,.7); return true; }
    case Offer::Lights: colour=(colour+1)%5; Tell(Say::Glow,Sx,Sy+25.,Sz,1.,colour); told.push_back({Lamps,colour,0.,0.,0.,0.}); return true;
    case Offer::Flag: flag=true; flagAge=0.; Tell(Say::Flag,MoonX+FlagX,MoonY+FlagY,Moon(MoonX+FlagX,MoonY+FlagY)); told.push_back({Planted,1,0.,0.,0.,0.}); return true;
    case Offer::Bite: bite=1.; ++bites; Tell(Say::Bite,p.x,p.y,p.z,1.,bites); return true;
    case Offer::Home: return false;
    case Offer::Zoef: {
        if(puff<PuffRest) return true;
        puffs=puff<2.2?puffs+1:1; puff=0.; if(puffs%3==0) roll=0.;
        auto& s=g.space; const double flat=std::cos(lookPitch),fx=std::cos(lookYaw)*flat,fy=std::sin(lookYaw)*flat,fz=std::sin(lookPitch);
        s.vx+=fx*PuffFast; s.vy+=fy*PuffFast; s.vz+=fz*PuffFast;
        const double v=std::sqrt(s.vx*s.vx+s.vy*s.vy+s.vz*s.vz),most=15.; if(v>most) { s.vx*=most/v; s.vy*=most/v; s.vz*=most/v; }
        Tell(Say::Puff,p.x-fx*.4,p.y-fy*.4,p.z+.6-fz*.4,1.,puffs); return true; }
    case Offer::Nothing: return true;                         // on the moon the button takes him home only beside the lander
    }
    return false;
}
bool Ruimte::Hear(const Note& n)
{
    if(n.kind<Place || n.kind>Ride) return false;
    if(!std::isfinite(n.a+n.b+n.c+n.d)) return true;
    Settle();
    const bool known=n.which>=0 && n.which<int(things.size());
    if(n.kind==Place && known) { Thing& t=things[size_t(n.which)]; if(std::hypot(n.a-Sx,n.b-Sy,n.c-Sz)<400.) { t.x=n.a; t.y=n.b; t.z=n.c; t.spin=std::clamp(n.d,-6.,6.); t.mine=0.; } }
    if(n.kind==Speed && known) { Thing& t=things[size_t(n.which)]; t.vx=std::clamp(n.a,-14.,14.); t.vy=std::clamp(n.b,-14.,14.); t.vz=std::clamp(n.c,-14.,14.); if(n.d==0.) { t.age=0.; Tell(Say::Push,t.x,t.y,t.z,.7,n.which); } }
    if(n.kind==Lamps) { colour=std::clamp(n.which,0,4); Tell(Say::Glow,Sx,Sy+25.,Sz,1.,colour); }
    if(n.kind==Planted && !flag) { flag=true; flagAge=0.; Tell(Say::Flag,MoonX+FlagX,MoonY+FlagY,Moon(MoonX+FlagX,MoonY+FlagY)); }
    if(n.kind==Ride && !rides && n.which==0 && std::abs(n.a)<9000. && std::abs(n.b)<9000. && n.c>5000. && n.c<20000.) { sledge.x=n.a; sledge.y=n.b; sledge.z=n.c; sledge.yaw=n.d; }
    return true;
}

// ------------------------------------------------------------------ swimming about
void Ruimte::Swim(Game& g,const Control& c,double dt)
{
    Settle(); flagAge+=dt; spent+=dt; puff+=dt; roll+=dt; lookYaw=c.viewYaw; lookPitch=c.viewPitch; bite=std::max(0.,bite-dt*1.4); lights=std::fmod(lights+dt,1000.); said-=dt;
    Drift(g,dt); Mice(g,dt);
    if(rides) { Fly(g,c,dt); return; }
    if(walks) { Walk(g,c,dt); return; }
    Spaceport& s=g.space; Pose& p=g.fleet[Foot];
    // Swimming in every direction: ahead where he looks, to the side, up and down.
    const double yaw=c.viewYaw,nose=c.viewPitch,ahead=c.go-c.brake,side=c.steer,up=std::clamp(c.up+(c.jump?1.:0.),-1.,1.),flat=std::cos(nose);
    double wx=std::cos(yaw)*ahead*flat-std::sin(yaw)*side,wy=std::sin(yaw)*ahead*flat+std::cos(yaw)*side,wz=up+std::sin(nose)*ahead;
    const double want=std::sqrt(wx*wx+wy*wy+wz*wz);
    if(want>1.) { wx/=want; wy/=want; wz/=want; }
    const bool in=Rooms(p.x-Sx,p.y-Sy,p.z+.6-Sz)<0.;
    const double top=(c.boost?11.:5.5)*(in?.72:1.),grip=std::min(1.,dt*(in?1.9:1.2));
    s.vx+=(wx*top-s.vx)*grip; s.vy+=(wy*top-s.vy)*grip; s.vz+=(wz*top-s.vz)*grip;
    // Beyond the free space he is drawn back to the station, gently but surely.
    double dx=p.x-Sx,dy=p.y-Sy,dz=p.z-Sz;
    const double far_=std::sqrt(dx*dx+dy*dy+dz*dz),Roam=Spaceport::Roam;
    if(far_>Roam) {
        const double pull=(far_-Roam)*.25*dt,out=(s.vx*dx+s.vy*dy+s.vz*dz)/far_;
        s.vx-=dx/far_*pull; s.vy-=dy/far_*pull; s.vz-=dz/far_*pull;
        if(out>0.) { const double brake=std::min(out,out*dt*1.5+pull); s.vx-=dx/far_*brake; s.vy-=dy/far_*brake; s.vz-=dz/far_*brake; }
    }
    p.x+=s.vx*dt; p.y+=s.vy*dt; p.z+=s.vz*dt;
    dx=p.x-Sx; dy=p.y-Sy; dz=p.z-Sz;
    const double now=std::sqrt(dx*dx+dy*dy+dz*dz),hard=Roam*2.;
    if(now>hard) { p.x=Sx+dx*hard/now; p.y=Sy+dy*hard/now; p.z=Sz+dz*hard/now; }
    // The station is solid: he bumps off it softly.
    constexpr double r=.62;
    for(int k=0;k<3;k++) {
        const double x=p.x-Sx,y=p.y-Sy,z=p.z+.6-Sz,d=Hull(x,y,z); if(d>=r) break;
        double nx,ny,nz; Slope([](double a,double b,double e) { return Hull(a,b,e); },x,y,z,nx,ny,nz);
        p.x+=nx*(r-d); p.y+=ny*(r-d); p.z+=nz*(r-d);
        const double into=-(s.vx*nx+s.vy*ny+s.vz*nz);
        if(into>0.) { s.vx+=nx*into*1.3; s.vy+=ny*into*1.3; s.vz+=nz*into*1.3; if(into>1.6 && said<=0.) { Tell(Say::Bump,p.x,p.y,p.z+.6,std::min(1.,into/8.)); said=.25; } }
    }
    const double level=std::hypot(s.vx,s.vy);
    if(level>.4) p.yaw+=Turned(std::atan2(s.vy,s.vx)-p.yaw)*std::min(1.,dt*5.);
    p.speed=level; p.vz=s.vz; p.pitch=std::atan2(s.vz,std::max(level,1.))*.5; p.bank=0.;
    g.airborne=g.chute=g.skydive=false;
    g.airTime=0.; g.motion.gait=g.motion.lean=g.motion.squat=0.;
}

// The sledge: it goes where he looks, quick in the open and slow near anything hard, so it never hits something with a bang.
void Ruimte::Fly(Game& g,const Control& c,double dt)
{
    Sledge& q=sledge; Pose& p=g.fleet[Foot];
    const double gas=std::clamp(c.go-c.brake*.5,-.5,1.),turn=Turned(c.viewYaw+c.steer*.6-q.yaw),rise=std::clamp(c.viewPitch+std::clamp(c.up+(c.jump?1.:0.),-1.,1.)*.8,-1.25,1.25);
    const double was=q.yaw; q.yaw=Turned(q.yaw+std::clamp(turn*2.6,-1.9,1.9)*dt); q.pitch+=std::clamp((rise-q.pitch)*2.4,-1.4,1.4)*dt;
    q.lean+=(std::clamp(Turned(q.yaw-was)/dt*.42,-.7,.7)-q.lean)*std::min(1.,dt*4.);
    const double cp=std::cos(q.pitch); double fx=std::cos(q.yaw)*cp,fy=std::sin(q.yaw)*cp,fz=std::sin(q.pitch);
    const double hull=Hull(q.x-Sx,q.y-Sy,q.z-Sz),mx=q.x-MoonX,my=q.y-MoonY,mz=q.z-(MoonZ-MoonRound),deep=std::max(1.,std::sqrt(mx*mx+my*my+mz*mz)),ball=deep-MoonRound;
    const bool over=std::hypot(mx,my)<MoonEdge+60. && mz>0.; const double ground=over?q.z-Moon(q.x,q.y):ball,nx_=mx/deep,ny_=my/deep,nz_=mz/deep;
    // Whoever flies at the moon from below or from the side goes round it to the top by himself: there he can stand.
    if(!over && gas>0. && ball<260.) {
        const double toward=-(fx*nx_+fy*ny_+fz*nz_);
        if(toward>0.) {
            double tx=-nx_*nz_,ty=-ny_*nz_,tz=1.-nz_*nz_; const double l=std::max(1e-6,std::sqrt(tx*tx+ty*ty+tz*tz)),u=std::clamp(1.-(ball-14.)/240.,0.,1.),w=u*u*(3.-2.*u)*std::min(1.,toward*4.);
            fx+=(tx/l-fx)*w; fy+=(ty/l-fy)*w; fz+=(tz/l-fz)*w; const double f=std::max(1e-6,std::sqrt(fx*fx+fy*fy+fz*fz)); fx/=f; fy/=f; fz/=f;
        }
    }
    // Slow only for what lies ahead of him: along the moon he may race.
    const double toward=std::max(.10,-(fx*nx_+fy*ny_+fz*nz_)),top=(c.boost?150.:80.),limit=std::min({top,7.+std::max(0.,hull-1.6)*.75,(5.+std::max(0.,ground-.9)*.75)/toward,over?22.+std::max(0.,ground)*2.:top});
    q.v+=(gas*limit-q.v)*std::min(1.,dt*(std::abs(gas)<.05?1.1:.85+(q.v>limit?4.:0.)));
    q.x+=fx*q.v*dt; q.y+=fy*q.v*dt; q.z+=fz*q.v*dt;
    if(std::abs(gas)<.05 && c.up==0. && !c.jump) q.z-=over && ground<60.?std::min(5.,ground*.6)*dt:0.;          // above the moon it settles down by itself
    // Not into the station, not into the moon, and not away for ever.
    for(int k=0;k<3;k++) { const double x=q.x-Sx,y=q.y-Sy,z=q.z-Sz,d=Hull(x,y,z); if(d>=1.5) break; double nx,ny,nz; Slope([](double a,double b,double e) { return Hull(a,b,e); },x,y,z,nx,ny,nz); q.x+=nx*(1.5-d); q.y+=ny*(1.5-d); q.z+=nz*(1.5-d); q.v*=.7; }
    if(over) { const double low_=Moon(q.x,q.y)+.75; if(q.z<low_) { if(q.v>6.) Tell(Say::Touch,q.x,q.y,low_,std::min(1.,q.v/20.)); q.z=low_; q.v*=std::exp(-dt*1.2); q.stands=true; } else q.stands=q.z<low_+.1; }
    else {
        const double x=q.x-MoonX,y=q.y-MoonY,z=q.z-(MoonZ-MoonRound),l=std::max(1.,std::sqrt(x*x+y*y+z*z)); if(l<MoonRound+3.) { const double out=(MoonRound+3.)/l; q.x=MoonX+x*out; q.y=MoonY+y*out; q.z=MoonZ-MoonRound+z*out; }
    }
    const double cx=(Sx+MoonX)*.5,cy=(Sy+MoonY)*.5,cz=(Sz+MoonZ)*.5,ax=q.x-cx,ay=q.y-cy,az=q.z-cz,far_=std::sqrt(ax*ax+ay*ay+az*az),most=2600.;
    if(far_>most) { q.x=cx+ax*most/far_; q.y=cy+ay*most/far_; q.z=cz+az*most/far_; }
    if(q.z<Sz-900.) q.z=Sz-900.;
    p.x=q.x; p.y=q.y; p.z=q.z-.1; p.yaw=q.yaw; p.pitch=q.pitch; p.bank=q.lean; p.speed=q.v; p.vz=fz*q.v; g.space.vx=fx*q.v; g.space.vy=fy*q.v; g.space.vz=fz*q.v; low=over?ground:999.;
    g.airborne=g.chute=g.skydive=false;
}

// The moon: he walks as at home, but whoever jumps stays up for a while.
void Ruimte::Walk(Game& g,const Control& c,double dt)
{
    constexpr double Pull=2.5; Spaceport& s=g.space; Pose& p=g.fleet[Foot];
    const double ahead=c.go-c.brake,side=c.steer,move=std::min(1.,std::hypot(ahead,side)); double wx=0.,wy=0.;
    if(move>.04) { const double way=c.viewYaw+std::atan2(side,ahead); wx=std::cos(way)*move; wy=std::sin(way)*move; p.yaw+=std::clamp(Turned(way-p.yaw),-9.*dt,9.*dt); }
    const double top=c.boost?8.2:5.2; double ground=Moon(p.x,p.y); const bool down=p.z<=ground+.02 && s.vz<=.01;
    const double grip=std::min(1.,dt*(down?7.:.9)); s.vx+=(wx*top-s.vx)*grip; s.vy+=(wy*top-s.vy)*grip;
    const double x=p.x-MoonX,y=p.y-MoonY,r=std::hypot(x,y);
    if(r>MoonEdge) { const double back=(r-MoonEdge)*2.2*dt; s.vx-=x/r*back; s.vy-=y/r*back; const double out=(s.vx*x+s.vy*y)/r; if(out>0.) { s.vx-=x/r*out*std::min(1.,dt*4.); s.vy-=y/r*out*std::min(1.,dt*4.); } }
    p.x+=s.vx*dt; p.y+=s.vy*dt; ground=Moon(p.x,p.y);
    // The lander, the sledge and the pole of the flag are solid.
    const auto Round=[&](double qx,double qy,double rr) { const double dx=p.x-qx,dy=p.y-qy,d=std::hypot(dx,dy); if(d<rr && d>1e-6 && p.z<ground+5.) { p.x=qx+dx/d*rr; p.y=qy+dy/d*rr; } };
    Round(MoonX+EagleX,MoonY+EagleY,3.); if(p.z<sledge.z+1.2) Round(sledge.x,sledge.y,1.1); if(flag) Round(MoonX+FlagX,MoonY+FlagY,.35);
    ground=Moon(p.x,p.y);
    if(down) {
        p.z=ground; s.vz=0.;
        if(c.jump) { s.vz=5.6; p.z+=.03; Tell(Say::Hop,p.x,p.y,p.z,1.); }
    } else {
        s.vz-=Pull*dt; p.z+=s.vz*dt;
        if(p.z<=ground) { if(s.vz<-1.5) { g.motion.landing=.28; Tell(Say::Touch,p.x,p.y,ground,std::min(1.,-s.vz/6.)); } p.z=ground; s.vz=0.; }
        else if(p.z<ground+.35 && s.vz<=0. && s.vz>-1. && !c.jump) { p.z=ground; s.vz=0.; }                     // downhill his feet stay on the ground
    }
    low=p.z-ground; p.speed=std::hypot(s.vx,s.vy); p.vz=s.vz; p.pitch=p.bank=0.;
    still=down && p.speed<.25?still+dt:0.;
    g.airborne=low>.12; g.chute=g.skydive=false;
    // For his figure: how fast his legs go, how long he is up already, and his knees when he comes down.
    g.airTime=g.airborne?g.airTime+dt:0.; g.motion.gait+=(p.speed*.8-g.motion.gait)*(1.-std::exp(-dt*(g.airborne?3.:14.))); g.motion.landing=std::max(0.,g.motion.landing-dt); g.motion.lean=g.motion.squat=0.;
}

// ------------------------------------------------------------------ everything that floats
void Ruimte::Drift(Game& g,double dt)
{
    const Pose& p=g.fleet[Foot]; const double hx=p.x,hy=p.y,hz=p.z+.6,body=rides?1.5:.62;
    if(std::hypot(hx-Sx,hy-Sy,hz-Sz)>420.) return;                              // nobody there to see it
    const double calm=std::exp(-dt*.05);
    for(size_t i=0;i<things.size();i++) {
        Thing& t=things[i]; t.age+=dt; t.turn+=t.spin*dt;
        if(!t.there) { if(t.age>9.) { t.there=true; t.age=9.; const Home& h=Homes[t.home]; t.x=Sx+h.x; t.y=Sy+h.y; t.z=Sz+h.z; t.vx=t.vy=t.vz=0.; t.r=h.r; } continue; }
        t.vx*=calm; t.vy*=calm; t.vz*=calm;
        // What floated off far comes back by itself; what lies still in a corner starts to drift again.
        const double dx=t.x-Sx,dy=t.y-Sy,dz=t.z-Sz,far_=std::sqrt(dx*dx+dy*dy+dz*dz);
        if(far_>70.) { const double k=dt*.10*(far_-70.)/far_; t.vx-=dx*k; t.vy-=dy*k; t.vz-=dz*k; }
        t.x+=t.vx*dt; t.y+=t.vy*dt; t.z+=t.vz*dt;
        for(int k=0;k<2;k++) {
            const double x=t.x-Sx,y=t.y-Sy,z=t.z-Sz,d=Hull(x,y,z); if(d>=t.r) break;
            double nx,ny,nz; Slope([](double a,double b,double e) { return Hull(a,b,e); },x,y,z,nx,ny,nz);
            t.x+=nx*(t.r-d); t.y+=ny*(t.r-d); t.z+=nz*(t.r-d);
            const double into=-(t.vx*nx+t.vy*ny+t.vz*nz); if(into>0.) { const double b=1.+(t.kind==Ball?.86:t.kind==Water?.3:.62); t.vx+=nx*into*b; t.vy+=ny*into*b; t.vz+=nz*into*b; t.spin=std::clamp(-t.spin*.6+into*.4*(Rand()-.5),-6.,6.); if(into>1. && t.age<20.) Tell(Say::Bump,t.x,t.y,t.z,std::min(1.,into/6.),int(i)); }
        }
        // He pushes it: it flies off the way he came, a little faster than he was.
        const double ax=t.x-hx,ay=t.y-hy,az=t.z-hz,gap=std::sqrt(ax*ax+ay*ay+az*az),reach=t.r+body;
        if(!walks && gap<reach && gap>1e-6) {
            const double nx=ax/gap,ny=ay/gap,nz=az/gap,rel=(g.space.vx-t.vx)*nx+(g.space.vy-t.vy)*ny+(g.space.vz-t.vz)*nz;
            t.x+=nx*(reach-gap); t.y+=ny*(reach-gap); t.z+=nz*(reach-gap);
            if(rel>.05) {
                if(t.kind==Water && rel>1.2) { t.there=false; t.age=0.; Tell(Say::Burst,t.x,t.y,t.z,t.r*2.,int(i)); continue; }          // a ball of water bursts into a hundred pearls
                const double kick=rel*(t.kind==Helper?.9:1.55)+.35; t.vx+=nx*kick; t.vy+=ny*kick; t.vz+=nz*kick; const double v=std::sqrt(t.vx*t.vx+t.vy*t.vy+t.vz*t.vz); if(v>14.) { t.vx*=14./v; t.vy*=14./v; t.vz*=14./v; }
                t.spin=std::clamp(t.spin+rel*(Rand()-.5)*1.6,-6.,6.); if(t.age>.25) { Tell(Say::Push,t.x,t.y,t.z,std::min(1.,rel/5.),int(i)); told.push_back({Place,int(i),t.x,t.y,t.z,t.spin}); told.push_back({Speed,int(i),t.vx,t.vy,t.vz,0.}); }
                t.age=0.; t.mine=45.; t.tell=.8;
            }
        }
    }
    // Off many walls two games would lose the same ball: whoever pushed it last says now and then where it is.
    for(size_t i=0;i<things.size();i++) {
        Thing& t=things[i]; if(t.mine<=0. || !t.there) continue;
        t.mine-=dt; if((t.tell-=dt)>0.) continue;
        t.tell=.8; if(std::abs(t.vx)+std::abs(t.vy)+std::abs(t.vz)<.05) { t.mine=0.; }
        told.push_back({Place,int(i),t.x,t.y,t.z,t.spin}); told.push_back({Speed,int(i),t.vx,t.vy,t.vz,1.});
    }
    for(size_t i=0;i<things.size();i++) for(size_t j=i+1;j<things.size();j++) {
        Thing &a=things[i],&b=things[j]; if(!a.there || !b.there) continue;
        const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,d=std::sqrt(dx*dx+dy*dy+dz*dz),reach=a.r+b.r; if(d>=reach || d<1e-6) continue;
        const double nx=dx/d,ny=dy/d,nz=dz/d,half=(reach-d)*.5; a.x-=nx*half; a.y-=ny*half; a.z-=nz*half; b.x+=nx*half; b.y+=ny*half; b.z+=nz*half;
        const double rel=(a.vx-b.vx)*nx+(a.vy-b.vy)*ny+(a.vz-b.vz)*nz; if(rel<=0.) continue;
        const double k=rel*.9; a.vx-=nx*k; a.vy-=ny*k; a.vz-=nz*k; b.vx+=nx*k; b.vy+=ny*k; b.vz+=nz*k; if(rel>.8) Tell(Say::Bump,a.x,a.y,a.z,std::min(1.,rel/6.),int(i));
    }
}

// ------------------------------------------------------------------ who lives there
void Ruimte::Mice(Game& g,double dt)
{
    if(!walks) { for(Mouse& m:mice) m.out=std::max(0.,m.out-dt*2.); return; }
    const Pose& p=g.fleet[Foot]; const double x=p.x-MoonX,y=p.y-MoonY,toCheese=std::hypot(x-CheeseX,y-CheeseY);
    // Whoever stands still among the holes for three seconds gets a visit: they come up to him and dance round him.
    const bool party=still>3. && toCheese<34.; dance=party?dance+dt:std::max(0.,dance-dt*3.);
    if(party && dance-dt<=0. && dance>0.) Tell(Say::Dance,p.x,p.y,p.z);
    for(int i=0;i<MouseCount;i++) {
        Mouse& m=mice[size_t(i)]; const double far_=std::hypot(p.x-m.x,p.y-m.y); m.hop=std::fmod(m.hop+dt*(party?2.4:1.),100.); m.wait-=dt;
        if(party || m.comes) {
            const double a=dance*.8+i*2.*Pi/MouseCount,tx=party?p.x+std::cos(a)*2.3:MoonX+Holes[m.hole][0],ty=party?p.y+std::sin(a)*2.3:MoonY+Holes[m.hole][1],d=std::hypot(tx-m.x,ty-m.y),step=std::min(d,(party?4.6+d*.35:7.)*dt);
            if(m.out<.98) { m.out=std::min(1.,m.out+dt*2.5); m.comes=true; }
            else if(d>1e-6) { m.x+=(tx-m.x)/d*step; m.y+=(ty-m.y)/d*step; m.yaw+=Turned((d>.4?std::atan2(ty-m.y,tx-m.x):std::atan2(p.y-m.y,p.x-m.x))-m.yaw)*std::min(1.,dt*7.); }
            if(!party && d<.15) { m.comes=false; m.wait=.6+Rand(); }
            continue;
        }
        m.yaw+=Turned(std::atan2(p.y-m.y,p.x-m.x)-m.yaw)*std::min(1.,dt*6.);
        const bool near_=far_<4.2 || m.wait>0.; const double was=m.out;
        m.out=Toward(m.out,near_ || toCheese>70.?0.:1.,dt*(near_?6.:1.6));
        if(was>.5 && far_<4.2 && m.wait<=0.) { ++squeaks; Tell(Say::Squeak,m.x,m.y,Moon(m.x,m.y)+.5,1.,i); m.wait=.7+Rand()*1.2; }
        // Gone below: it runs through its tunnel and looks out of another hole, one that he is not standing at.
        if(m.out<=0. && m.wait<=.25 && far_<9.) for(int k=0;k<12;k++) {
            const int h=int(Rand()*HoleCount)%HoleCount; bool used=false; for(const Mouse& o:mice) used|=o.hole==h; const double hx=MoonX+Holes[h][0],hy=MoonY+Holes[h][1];
            if(!used && std::hypot(p.x-hx,p.y-hy)>6.) { m.hole=h; m.x=hx; m.y=hy; break; }
        }
    }
}
}
