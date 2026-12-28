// The toy box: what he builds himself. See IslandBuild.h. No engine types.
#include "IslandInner.h"
#include "IslandSim.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace island
{
namespace build
{
using inner::Tau;
// In the order of fun: what he should find first is on the left.
const Part Row[Offered]={Part::Ramp,Part::Domino,Part::Loop,Part::Track,Part::Bend,Part::Boost,Part::High,Part::Tower,Part::Wall,Part::Giant,
    Part::Crate,Part::Barrel,Part::Pins,Part::Jump,Part::Arch,Part::Rockets};
const Stand Stands[2]={{-773.,531.,HomeZ-.08,-.35},{at::VX(-518.),at::VY(18.),Ground,-1.5707963}};
const char* Name(Part p)
{
    static const char* const names[Parts]={"Domino","Ramp","High","Crate","Barrel","Tyre","Bale","Beach","Giant","Pins","Track","Bend","Loop","Boost",
        "Jump","Seesaw","Tower","Wall","Arch","Rockets"};
    return names[int(p)];
}
bool Loose(Part p)
{
    switch(p) {
    case Part::Ramp: case Part::High: case Part::Track: case Part::Bend: case Part::Loop: case Part::Boost: case Part::Jump: case Part::Arch: case Part::Rockets: return false;
    default: return true;
    }
}

namespace
{
struct Local { double u,v; };
struct End { double x,y,z,yaw; };                  // a free end of track: where, how high its surface is, and which way it looks
Local In(double px,double py,double yaw,double x,double y)
{
    const double c=std::cos(yaw),s=std::sin(yaw),dx=x-px,dy=y-py;
    return {dx*c+dy*s,dy*c-dx*s};
}
build::Spot Out(double px,double py,double yaw,double u,double v)
{
    const double c=std::cos(yaw),s=std::sin(yaw);
    return {px+u*c-v*s,py+u*s+v*c,0.};
}
double Run(Part p) { return p==Part::High?HighRun:RampRun; }
double RiseOf(Part p) { return p==Part::High?HighRise:RampRise; }
double HalfOf(Part p) { return p==Part::High?HighHalf:RampHalf; }
bool Slope(Part p) { return p==Part::Ramp || p==Part::High; }
bool Laid(Part p) { return p==Part::Track || p==Part::Bend; }
// How far apart they stand in a row; nothing for what does not come in rows.
constexpr double Tall=.7;                          // the size of his dominoes: a little shorter than he is
constexpr double Gap=1.02;
bool Single(Part p) { return p==Part::Crate || p==Part::Barrel || p==Part::Tyre || p==Part::Bale || p==Part::Beach; }
double Apart(Part p)
{
    switch(p) {
    case Part::Domino: return Gap;
    case Part::Crate: return 1.04;
    case Part::Barrel: return .8;
    case Part::Tyre: return 1.;
    case Part::Bale: return 1.5;
    default: return 0.;
    }
}
// Half the room it takes, along and across.
void Size2(Part p,double& hu,double& hv)
{
    switch(p) {
    case Part::Domino: hu=.17*Tall; hv=.6*Tall; return;
    case Part::Ramp: case Part::High: hu=Run(p)*.5; hv=HalfOf(p); return;
    case Part::Crate: hu=hv=.5; return;
    case Part::Barrel: hu=hv=.34; return;
    case Part::Tyre: hu=hv=.43; return;
    case Part::Bale: hu=.68; hv=.45; return;
    case Part::Beach: hu=hv=.6; return;
    case Part::Giant: hu=hv=1.8; return;
    case Part::Pins: hu=1.6; hv=1.9; return;
    case Part::Track: hu=TrackLong*.5; hv=TrackHalf+Edge; return;
    case Part::Bend: hu=BendR*std::sin(BendTurn*.5); hv=TrackHalf+Edge+.5; return;
    case Part::Loop: hu=LoopLong; hv=LoopLane+LoopHalf+.35; return;
    case Part::Boost: hu=BoostHalfU; hv=BoostHalfV; return;
    case Part::Jump: hu=hv=JumpHalf; return;
    case Part::Seesaw: hu=2.7; hv=.55; return;
    case Part::Tower: hu=hv=.62; return;
    case Part::Wall: hu=.32; hv=2.45; return;
    case Part::Arch: hu=.4; hv=ArchHalf+ArchPost; return;
    default: hu=hv=.45; return;
    }
}
template<class Any> int Ends(const Any& p,End* out)
{
    const auto put=[&](int k,double u,double v,double z,double yaw) { const build::Spot s=Out(p.x,p.y,p.yaw,u,v); out[k]={s.x,s.y,p.z+z,Wrap(p.yaw+yaw)}; };
    switch(p.part) {
    case Part::Track: put(0,-TrackLong*.5,0.,Deck,Tau*.5); put(1,TrackLong*.5,0.,Deck+p.rise,0.); return 2;
    case Part::Bend: {
        const double a=BendTurn*.5,u=BendR*std::sin(a),v=BendR*(1.-std::cos(a));
        put(0,-u,v,Deck,Tau*.5-a); put(1,u,v,Deck+p.rise,a);
        return 2;
    }
    case Part::Loop: put(0,-LoopLong,LoopLane,Deck,Tau*.5); put(1,LoopLong,-LoopLane,Deck,0.); return 2;
    case Part::Ramp: case Part::High: put(0,-Run(p.part)*.5,0.,0.,Tau*.5); return 1;
    default: return 0;
    }
}
// How deep a circle is in a box that lies in some direction: below zero it is free of it.
double Deep(double u,double v,double hu,double hv,double r)
{
    const double du=std::abs(u)-hu,dv=std::abs(v)-hv;
    if(du>0. && dv>0.) return r-std::hypot(du,dv);
    return r-std::max(du,dv);
}
bool Boxes(double ax,double ay,double ayaw,double ahu,double ahv,double bx,double by,double byaw,double bhu,double bhv)
{
    const double dx=bx-ax,dy=by-ay;
    const double ac=std::cos(ayaw),as=std::sin(ayaw),bc=std::cos(byaw),bs=std::sin(byaw);
    const double cc=std::abs(ac*bc+as*bs),cs=std::abs(ac*bs-as*bc);
    return std::abs(dx*ac+dy*as)<ahu+bhu*cc+bhv*cs && std::abs(dy*ac-dx*as)<ahv+bhu*cs+bhv*cc &&
           std::abs(dx*bc+dy*bs)<bhu+ahu*cc+ahv*cs && std::abs(dy*bc-dx*bs)<bhv+ahu*cs+ahv*cc;
}
constexpr double Cell=16.;
int Key(int i,int j) { return int((uint32_t(i)*73856093u^uint32_t(j)*19349663u)&1023u); }
int Square(double v) { return int(std::floor(v/Cell)); }
}

double Builder::Reach(Part p) { double u=0.,v=0.; Size2(p,u,v); return std::hypot(u,v)+(p==Part::Bend?1.:0.); }

void Builder::LoopAt(double angle,double& u,double& v,double& z)
{
    const double t=std::clamp(angle/Tau,0.,1.);
    u=LoopR*std::sin(angle); z=Deck+LoopR*(1.-std::cos(angle)); v=LoopLane*(1.-2.*inner::Ease(t));
}

// ---- Where everything is.
template<class See> void Builder::Around(double x,double y,double far,See&& see) const
{
    if(solid<=0) return;
    const int i0=Square(x-far),i1=Square(x+far),j0=Square(y-far),j1=Square(y+far);
    if(i0==i1 && j0==j1) { for(int k:grid[size_t(Key(i0,j0))]) see(k); return; }
    int seen[48],n=0;
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) for(int k:grid[size_t(Key(i,j))]) {
        bool was=false;
        for(int q=0;q<n;q++) was|=seen[q]==k;
        if(was) continue;
        if(n<48) seen[n++]=k;
        see(k);
    }
}
void Builder::Enter(Piece& p,int me)
{
    if(Loose(p.part)) return;
    if(grid.empty()) grid.resize(1024);
    const double r=Reach(p.part)+.5;
    p.cells.clear();
    for(int j=Square(p.y-r);j<=Square(p.y+r);j++) for(int i=Square(p.x-r);i<=Square(p.x+r);i++) {
        const int k=Key(i,j);
        if(std::find(p.cells.begin(),p.cells.end(),k)!=p.cells.end()) continue;
        p.cells.push_back(k); grid[size_t(k)].push_back(me);
    }
    ++solid; ++changed; stirred.push_back({p.x,p.y,r});
}
void Builder::Leave(Piece& p,int me)
{
    if(p.cells.empty()) return;
    for(int k:p.cells) { auto& c=grid[size_t(k)]; c.erase(std::remove(c.begin(),c.end(),me),c.end()); }
    p.cells.clear();
    --solid; ++changed; stirred.push_back({p.x,p.y,Reach(p.part)+.5});
}

// ---- The decks: what wheels and feet stand on.
bool Builder::Height(const Piece& p,double x,double y,double& z)
{
    const Local l=In(p.x,p.y,p.yaw,x,y);
    switch(p.part) {
    case Part::Ramp: case Part::High: {
        const double run=Run(p.part);
        if(std::abs(l.v)>HalfOf(p.part) || std::abs(l.u)>run*.5) return false;
        z=p.z+RiseOf(p.part)*(l.u/run+.5);
        return true;
    }
    case Part::Track:
        if(std::abs(l.v)>TrackHalf+Edge || std::abs(l.u)>TrackLong*.5+.002) return false;
        z=p.z+Deck+p.rise*(l.u/TrackLong+.5);
        return true;
    case Part::Bend: {
        const double r=std::hypot(l.u,BendR-l.v),a=std::atan2(l.u,BendR-l.v);
        if(std::abs(r-BendR)>TrackHalf+Edge || std::abs(a)>BendTurn*.5+.0003) return false;
        z=p.z+Deck+p.rise*(a/BendTurn+.5);
        return true;
    }
    case Part::Loop:
        if(std::abs(l.u)>LoopLong+.002) return false;
        if(!(std::abs(l.v-LoopLane)<LoopHalf+.2 && l.u<3.) && !(std::abs(l.v+LoopLane)<LoopHalf+.2 && l.u>-3.)) return false;
        z=p.z+Deck;
        return true;
    case Part::Jump:
        if(std::abs(l.u)>JumpHalf || std::abs(l.v)>JumpHalf) return false;
        z=p.z+JumpHigh;
        return true;
    default: return false;
    }
}
double Builder::Floor(double x,double y,double z,double under) const
{
    if(solid<=0 || off) return under;
    Around(x,y,0.,[&](int k) {
        double h=0.;
        if(Height(pieces[size_t(k)],x,y,h) && h>under && h<=z+.6) under=h;
    });
    return under;
}
bool Builder::On(double x,double y) const
{
    bool found=false;
    if(!off) Around(x,y,0.,[&](int k) { double h=0.; found|=Height(pieces[size_t(k)],x,y,h); });
    return found;
}

bool Builder::Covers(double x,double y) const
{
    bool found=false;
    Around(x,y,0.,[&](int k) {
        const Piece& p=pieces[size_t(k)];
        double h=0.;
        found|=Height(p,x,y,h);
        if(p.part==Part::Boost) { const Local l=In(p.x,p.y,p.yaw,x,y); found|=std::abs(l.u)<BoostHalfU && std::abs(l.v)<BoostHalfV; }
    });
    return found;
}

bool Builder::Within(double x,double y,double z,double& outX,double& outY) const
{
    outX=outY=0.;
    for(const Piece& q:pieces) {
        if(std::abs(x-q.x)>10. || std::abs(y-q.y)>10. || std::abs(z-q.z)>2.2 || q.aside || q.part==Part::Boost) continue;
        const Local l=In(q.x,q.y,q.yaw,x,y);
        if(q.part==Part::Arch && std::abs(l.v)<ArchHalf-.7) continue;
        double hu=0.,hv=0.;
        Size2(q.part,hu,hv);
        const double u=hu+.45-std::abs(l.u),v=hv+.45-std::abs(l.v),c=std::cos(q.yaw),s=std::sin(q.yaw);
        if(u<=0. || v<=0.) continue;
        const double to=u<v?std::copysign(u,l.u):std::copysign(v,l.v);
        outX+=u<v?to*c:-to*s; outY+=u<v?to*s:to*c;
        if(outX==0. && outY==0.) outX=.1;
        return true;
    }
    return false;
}

// ---- The sides. For something at height z: whatever it could step onto does not count.
int Builder::Bars(const Piece& p,double z,Bar* out)
{
    const double up=z-p.z;
    switch(p.part) {
    case Part::Ramp: case Part::High: {
        const double run=Run(p.part),rise=RiseOf(p.part),half=HalfOf(p.part);
        if(up+.5>=rise) return 0;
        const double from=std::max(-run*.5,run*((up+.5)/rise-.5)),mid=(from+run*.5)*.5,hu=(run*.5-from)*.5;
        out[0]={mid,0.,hu,half,-9.,rise,0.};
        return 1;
    }
    case Part::Loop:
        out[0]={5.5,LoopLane,2.9,LoopHalf+.2,-9.,5.,0.};
        out[1]={-5.5,-LoopLane,2.9,LoopHalf+.2,-9.,5.,0.};
        return up>4.5?0:2;
    case Part::Arch:
        out[0]={0.,ArchHalf,ArchPost,ArchPost,-9.,4.,0.}; out[1]={0.,-ArchHalf,ArchPost,ArchPost,-9.,4.,0.};
        return up>3.5?0:2;
    default: return 0;
    }
}
bool Builder::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(solid<=0 || off) return false;
    bool found=false;
    Around(x,y,radius,[&](int k) {
        const Piece& p=pieces[size_t(k)];
        if(found || z+tall<p.z) return;
        Bar bar[4];
        const int n=Bars(p,z,bar);
        const Local l=In(p.x,p.y,p.yaw,x,y);
        for(int i=0;i<n;i++) {
            const double deep=Deep(l.u-bar[i].u,l.v-bar[i].v,bar[i].hu,bar[i].hv,radius);
            if(deep<=0.) continue;
            if(from) {
                const Local was=In(p.x,p.y,p.yaw,from->x,from->y);
                const double before=Deep(was.u-bar[i].u,was.v-bar[i].v,bar[i].hu,bar[i].hv,radius);
                if(before>0. && deep<=before+1.e-9) continue;
                if(radius<.5 && deep<.12) continue;                        // Fend slides him along it
            }
            found=true;
        }
    });
    return found;
}
Kick Builder::Under(const Pose& prev,const Pose& p,double dx,double dy) const
{
    Kick kick;
    if(solid<=0 || off) return kick;
    Around(prev.x,prev.y,0.,[&](int k) {
        const Piece& q=pieces[size_t(k)];
        double h=0.;
        if(!Slope(q.part) || kick.on || !Height(q,prev.x,prev.y,h) || h>std::max(prev.z,p.z)+.9 || h<std::min(prev.z,p.z)-.9) return;
        kick.on=true; kick.piece=k;
        kick.slope=RiseOf(q.part)/Run(q.part)*(dx*std::cos(q.yaw)+dy*std::sin(q.yaw));
        kick.lip=In(q.x,q.y,q.yaw,p.x,p.y).u>Run(q.part)*.5;
    });
    return kick;
}

// Edges guide a ride, sides stop it. It is always pushed the way it came from, so it cannot be shut in.
void Builder::Fend(Game& g,const Pose& prev,const Control& c,double dt)
{
    if(solid<=0 || round.piece>=0) return;
    Pose& p=g.fleet[g.active];
    if(std::hypot(p.x-prev.x,p.y-prev.y)>6.) return;                      // he was put somewhere else
    const bool foot=g.active==Foot;
    const Model& m=g.Ride();
    const double r=foot?.28:std::clamp(m.width*.5,.6,2.2),nose=foot?0.:std::max(0.,m.length*.5-r);
    const bool car=g.Driving(),boat=g.Sailing();
    letgo=std::max(0.,letgo-dt);
    Around(p.x,p.y,nose+r+1.,[&](int k) {
        const Piece& q=pieces[size_t(k)];
        if(p.z>q.z+20. || p.z<q.z-6.) return;
        const double far=Reach(q.part)+nose+r+.5;
        if(std::abs(p.x-q.x)>far || std::abs(p.y-q.y)>far) return;
        if(car && Laid(q.part) && !g.airborne && letgo<=0.) {
            // Between the edges: like the rails beside a bowling lane.
            double h=0.;
            if(!Height(q,p.x,p.y,h) || std::abs(h-p.z)>.45) return;
            const Local l=In(q.x,q.y,q.yaw,p.x,p.y);
            double aside=l.v,tangent=q.yaw,curve=0.;
            if(q.part==Part::Bend) { const double a=std::atan2(l.u,BendR-l.v); aside=BendR-std::hypot(l.u,BendR-l.v); tangent+=a; curve=1./BendR; }
            double turn=Wrap(p.yaw-tangent);
            const double way=std::abs(turn)>Tau*.25?-1.:1.;
            if(way<0.) turn=Wrap(turn-Tau*.5);                             // along it, or back
            if(std::abs(std::sin(turn))>.66) return;                       // he crosses it
            const double steer=std::clamp(c.steer,-1.,1.),pace=std::abs(p.speed);
            // Without a hand on the wheel it follows the track by itself.
            if(std::abs(steer)<.15 && pace>2. && p.speed>0.) {
                const double wish=way*curve*pace*(std::abs(aside)<TrackHalf?1.:0.)-(turn+std::clamp(way*aside*.16,-.3,.3))*3.2;
                p.yaw=Wrap(p.yaw+wish*dt);
            }
            const double room=std::max(.1,TrackHalf-r),side=aside+way*nose*std::sin(turn);
            const double over=std::abs(side)-room;
            if(over<=0.) { lean=std::max(0.,lean-dt*2.); return; }
            const double out=side<0.?-1.:1.;
            // He keeps steering off it: let him.
            if(steer*way*out>.5) { lean+=dt; if(lean>1.1) { letgo=1.4; lean=0.; return; } } else lean=std::max(0.,lean-dt);
            const double push=std::min(over,over*14.*dt+.5*dt);
            const double nx=std::sin(tangent)*out,ny=-std::cos(tangent)*out;        // towards the middle
            if(!g.Hits(prev,p.x+nx*push,p.y+ny*push,p.z,r)) { p.x+=nx*push; p.y+=ny*push; }
            p.yaw=Wrap(p.yaw-out*way*std::min(2.6,over*9.+.6)*dt);
            const double vx=p.speed*std::cos(p.yaw-g.motion.slip),vy=p.speed*std::sin(p.yaw-g.motion.slip),vn=vx*nx+vy*ny;
            if(vn<0.) { g.crash.kickX-=nx*vn*.4; g.crash.kickY-=ny*vn*.4; }
            return;
        }
        if(q.part==Part::Loop && car) {
            // On his way in: the ring in front of him is not a wall.
            const Local l=In(q.x,q.y,q.yaw,p.x,p.y);
            const double turn=Wrap(p.yaw-q.yaw),way=std::abs(turn)>Tau*.25?-1.:1.;
            if(std::abs(std::sin(turn))<.5 && std::abs(l.v-way*LoopLane)<1.5 && way*l.u<.6) return;
            if(std::abs(std::sin(turn))<.5 && std::abs(l.v+way*LoopLane)<1.8 && way*l.u>-.6) return;       // and out
        }
        // Circles along its length, each where it is now and where it was.
        const int n=nose>0.?std::max(2,int(std::ceil(2.*nose/(1.6*r)))+1):1;
        for(int i=0;i<n;i++) {
            const double a=n>1?nose*(2.*i/(n-1)-1.):0.;
            const double cx=p.x+a*std::cos(p.yaw),cy=p.y+a*std::sin(p.yaw),bx=prev.x+a*std::cos(prev.yaw),by=prev.y+a*std::sin(prev.yaw);
            const double z=p.z+a*std::sin(p.pitch)+.12*std::abs(a);
            Bar bar[4];
            int count=Bars(q,z,bar);
            // A boat does not slide under the track that lies on the water.
            if(boat && (Laid(q.part) || q.part==Part::Jump) && q.z<p.z+2.) { double hu=0.,hv=0.; Size2(q.part,hu,hv); bar[0]={0.,0.,hu,hv,-9.,9.,0.}; count=1; }
            const Local l=In(q.x,q.y,q.yaw,cx,cy),was=In(q.x,q.y,q.yaw,bx,by);
            for(int j=0;j<count;j++) {
                const Bar& b=bar[j];
                const double u=l.u-b.u,v=l.v-b.v,deep=Deep(u,v,b.hu,b.hv,r);
                if(deep<=0.) continue;
                const double wu=was.u-b.u,wv=was.v-b.v;
                // The side it came from. A ramp has no wall at its foot.
                double nu=0.,nv=0.,by2=0.;
                const double du=std::abs(wu)-b.hu,dv=std::abs(wv)-b.hv;
                const bool slope=Slope(q.part);
                if(du>0. && dv>0. && std::abs(u)>b.hu && std::abs(v)>b.hv) {
                    const double len=std::max(1.e-6,std::hypot(std::abs(u)-b.hu,std::abs(v)-b.hv));
                    nu=(std::abs(u)-b.hu)/len*(u<0.?-1.:1.); nv=(std::abs(v)-b.hv)/len*(v<0.?-1.:1.); by2=deep;
                } else if(du>dv) { nu=wu<0.?-1.:1.; by2=b.hu+r-u*nu; }
                else { nv=wv<0.?-1.:1.; by2=b.hv+r-v*nv; }
                if(slope && nu<-.3) {
                    // Up the ramp, or through the middle of its foot: no wall there.
                    if(std::abs(v)<b.hv) continue;
                    // Beside its corner: no further aside than that corner asks.
                    const double ahead=std::max(0.,std::abs(u)-b.hu);
                    nu=0.; nv=v<0.?-1.:1.; by2=b.hv+std::sqrt(std::max(0.,r*r-ahead*ahead))-v*nv;
                }
                if(by2<=0.) continue;
                by2=std::min(by2,.05+(foot?6.:9.)*dt+std::hypot(p.x-prev.x,p.y-prev.y));
                const double co=std::cos(q.yaw),si=std::sin(q.yaw),nx=nu*co-nv*si,ny=nu*si+nv*co;
                if(g.Hits(prev,p.x+nx*by2,p.y+ny*by2,p.z,foot?.28:r*.8)) { p.x=prev.x; p.y=prev.y; p.speed*=.3; continue; }
                p.x+=nx*by2; p.y+=ny*by2;
                const double vx=p.speed*std::cos(p.yaw-g.motion.slip),vy=p.speed*std::sin(p.yaw-g.motion.slip),vn=vx*nx+vy*ny;
                if(foot) { if(vn<0.) { const double s=std::max(.1,std::abs(p.speed)),part=std::min(1.,-vn/s); p.speed*=1.-part*part*std::min(1.,dt*30.); } continue; }
                if(n>1) p.yaw=Wrap(p.yaw+std::clamp(a*(ny*std::cos(p.yaw)-nx*std::sin(p.yaw))*by2/(nose*nose*.6+1.),-.05,.05));
                if(vn<0.) {
                    const double back=1.+(n>1?.3:.1)*std::clamp((-vn-1.)/3.,0.,1.);       // leaning on it at walking pace does not bounce
                    g.crash.kickX-=nx*vn*back; g.crash.kickY-=ny*vn*back;
                    if(-vn>4. && g.bounceCooldown<=0.) { g.sound=Cue::Thud; g.bounceCooldown=.6; }
                }
            }
        }
    });
    if(car) { g.motion.chassis.x=p.x; g.motion.chassis.y=p.y; }
}

// ---- The loop. Real energy: what he comes in with has to carry him over the top, or he rolls back down the way he came.
// With the gas held and some speed the loop lends him what is missing.
bool Builder::Ride(Game& g,const Control& c,double dt)
{
    if(solid<=0) { round.piece=-1; return false; }
    Pose& p=g.fleet[g.active];
    if(round.piece<0) {
        if(!g.Driving() || g.airborne || g.pause>0. || p.speed<1.) return false;
        bool caught=false;
        Around(p.x,p.y,0.,[&](int k) {
            const Piece& q=pieces[size_t(k)];
            if(q.part!=Part::Loop || caught || std::abs(p.z-q.z)>1.2) return;
            const Local l=In(q.x,q.y,q.yaw,p.x,p.y);
            const double turn=Wrap(p.yaw-q.yaw),way=std::abs(turn)>Tau*.25?-1.:1.,off1=way>0.?turn:Wrap(turn-Tau*.5);
            const double ahead=way*l.u,aside=way*l.v-LoopLane;             // seen from the driver: right is above zero
            if(std::abs(off1)>.75 || ahead>.8 || ahead<-LoopLong-9. || std::abs(aside)>6.2) return;
            // A funnel: whoever comes more or less towards it ends up in front of it.
            if(std::abs(c.steer)<.6 || std::abs(aside)<1.2) {
                const double most=(1.5+.5*p.speed)*dt,move=std::clamp(-aside*3.*dt,-most,most);
                const double co=std::cos(q.yaw),si=std::sin(q.yaw),v=way*move;
                p.x-=v*si; p.y+=v*co;
                p.yaw=Wrap(p.yaw-off1*(1.-std::exp(-dt*(2.+.25*p.speed))));
            }
            if(ahead<0. || std::abs(aside)>1.2 || std::abs(off1)>.5) return;
            round={}; round.piece=k; round.way=way; round.speed=p.speed*std::cos(off1);
            const double need=std::sqrt(5.15*body::Gravity*LoopR);
            round.helped=(c.go>.1 || c.boost || g.padBoost>0.) && round.speed>.5*need;
            caught=true;
            Tell(Did::Loop,p.x,p.y,p.z,k);
        });
        if(!caught) return false;
    }
    Piece& q=pieces[size_t(round.piece)];
    const Model& m=g.Ride();
    const double gr=body::Gravity,gas=std::clamp(c.go,0.,1.);
    round.time+=dt;
    double& v=round.speed;
    v+=-gr*std::sin(round.angle)*dt;
    v-=std::copysign(std::min(std::abs(v),.5*dt),v);
    if(v>0. && gas>.1) v+=m.drive.power*.22*gas*dt;
    if(round.helped) {
        const double least=std::sqrt(gr*LoopR*(1.12+2.*(1.+std::cos(round.angle))));
        if(v<least) v+=(least-v)*(1.-std::exp(-dt*9.));
    } else if(round.angle>2.5 && v<3.) v+=(3.-v)*(1.-std::exp(-dt*6.));      // just over the top after all
    if(v<0.) round.turned=true;
    round.angle+=v/LoopR*dt;
    round.top=std::max(round.top,round.angle);
    const double angle=std::clamp(round.angle,0.,Tau);
    double u=0.,w=0.,z=0.;
    LoopAt(round.way>0.?angle:Tau-angle,u,w,z);
    // A long ride stands on its wheels: its middle hangs a little nearer to the centre, and its nose may not go through the deck.
    const double half=std::min(LoopR*.8,m.wheelbase*.5),tail=std::min(LoopR*.8,m.length*.5);
    const double sag=std::max(LoopR-std::sqrt(LoopR*LoopR-half*half),LoopR-std::sqrt(LoopR*LoopR-tail*tail)-.45)*inner::Ease(std::min(angle,Tau-angle)/.7);
    u-=sag*std::sin(round.way>0.?angle:Tau-angle); z+=sag*std::cos(angle);
    const build::Spot at=Out(q.x,q.y,q.yaw,u,w);
    g.motion.path+=std::abs(v)*dt;
    p.x=at.x; p.y=at.y; p.z=q.z+z; p.vz=0.; p.speed=v;
    p.yaw=Wrap(q.yaw+(round.way>0.?0.:Tau*.5)); p.pitch=angle; p.bank=0.;
    g.airborne=g.flip=false; g.heave=0.; g.airTime=0.; g.crash.kickX=g.crash.kickY=0.; g.crash.twist=0.;
    Motion& mo=g.motion;
    mo.slip=mo.yawRate=mo.squat=mo.lean=mo.compression=mo.springSpeed=mo.skid=mo.handbrake=0.; mo.hub.fill(0.);
    mo.steering*=std::exp(-dt*8.); mo.throttle+=(gas-mo.throttle)*(1.-std::exp(-dt*8.)); mo.braking=0.;
    mo.revs+=(std::clamp(.35+std::abs(v)/std::max(8.,m.drive.top)*.6,.13,1.)-mo.revs)*(1.-std::exp(-dt*8.));
    const double wheel=std::max(.12,m.wheel);
    g.Seat(mo.chassis,p.z,0.,0.);
    for(double& t:mo.chassis.turn) t=Wrap(t+v*dt/wheel);
    mo.chassis.x=p.x; mo.chassis.y=p.y; mo.chassis.at=p.z;
    const bool over=round.angle>=Tau,back=round.angle<=0. && v<=0.;
    if(over || back) {
        p.pitch=0.; p.z=q.z+Deck;
        mo.chassis.live=false;
        if(over) { ++loops; Tell(Did::Finish,p.x,p.y,p.z,round.piece); g.sound=Cue::Cheer; }
        else p.speed=std::max(v,-9.);
        g.safe=p; g.safe.speed=0.;
        round.piece=-1;
    }
    return true;
}

// Round the loop the picture does not turn with him. From a little before it until he is out of it, the lens stands
// beside it, low and far enough to have all of the ring in the picture, and he goes round in that. Straight from behind the
// deck would hide him on his way down, so it stands well to the side.
void Builder::Show(Game& g)
{
    const Pose& p=g.Player();
    int found=-1; double way=1.;
    if(round.piece>=0) { found=round.piece; way=rodeWay=round.way; rode=g.time; }
    else if(shown>=0 && shown<int(pieces.size()) && g.time-rode<1.2 && pieces[size_t(shown)].part==Part::Loop) {
        // And until he has left its last piece of track, or the lens would come back to him right through the ring.
        const Piece& q=pieces[size_t(shown)];
        const Local l=In(q.x,q.y,q.yaw,p.x,p.y);
        if(rodeWay*l.u<LoopLong && std::abs(l.v)<7.) { found=shown; way=rodeWay; }
    }
    if(found<0 && solid>0 && round.piece<0 && g.Driving() && !g.airborne && p.speed>6.) Around(p.x,p.y,8.,[&](int k) {
        const Piece& q=pieces[size_t(k)];
        if(q.part!=Part::Loop || q.aside || found>=0 || std::abs(p.z-q.z)>1.6) return;
        const Local l=In(q.x,q.y,q.yaw,p.x,p.y);
        const double turn=Wrap(p.yaw-q.yaw),to=std::abs(turn)>Tau*.25?-1.:1.,ahead=to*l.u;
        if(std::abs(to>0.?turn:Wrap(turn-Tau*.5))>.4 || ahead>.8 || ahead<-LoopLong-.45*p.speed || std::abs(to*l.v-LoopLane)>2.6) return;
        found=k; way=to;
    });
    if(found<0) { shown=-1; return; }
    const Piece& q=pieces[size_t(found)];
    const double heading=q.yaw+(way>0.?0.:Tau*.5),z=q.z+LoopR+1.2,far=27.,aside=1.3;
    if(shown!=found && g.time-shownAt>2.5) {
        // The side that is free. Both are: the one where it already is.
        double cost[2]{};
        for(int k=0;k<2;k++) {
            const double a=heading+(k?aside:-aside);
            for(double t:{.35,.5,.65,.8,.9,1.}) { const double x=q.x-far*t*std::cos(a),y=q.y-far*t*std::sin(a),h=z-2.7*t; cost[k]+=double(g.Obstructed(x,y,h,.5,.8))+double(Surface(x,y)>h-.8); }
        }
        if(const double side=Wrap(view-heading);cost[0]==cost[1] && std::abs(side)>.12) beside=side>0.?1.:-1.;
        else if(cost[0]!=cost[1]) beside=cost[1]<cost[0]?1.:-1.;
    }
    shown=found; shownAt=g.time;
    Framing& f=g.framing;
    f.hold=true; f.x=q.x; f.y=q.y; f.z=z; f.yaw=Wrap(heading+beside*aside); f.tilt=.1; f.away=far;
}

// ---- What the pieces do by themselves.
void Builder::Work(Game& g,double dt)
{
    const bool foot=g.active==Foot;
    Pose& p=g.fleet[g.active];
    const double pace=std::abs(p.speed);
    for(int k=0;k<int(pieces.size());k++) {
        Piece& q=pieces[size_t(k)];
        q.born+=dt;
        if(q.part<Part::Boost || q.aside) continue;
        q.ready=std::max(0.,q.ready-dt);
        if(q.part!=Part::Boost && q.part!=Part::Jump && q.part!=Part::Arch && q.part!=Part::Rockets) continue;
        const double dx=p.x-q.x,dy=p.y-q.y;
        if(q.part==Part::Rockets) {
            if(q.lit>0.) {
                // Five rockets, one after the other.
                const int was=int(q.lit/.45);
                q.lit=std::max(0.,q.lit-dt);
                if(int(q.lit/.45)!=was || q.lit<=0.) Tell(Did::Rocket,q.x,q.y,q.z,k);
                if(q.lit<=0.) q.ready=3.;
                continue;
            }
            if(q.ready>0. || q.born<1.) continue;
            const double reach=foot?1.:g.Ride().width*.5+.9,along=foot?1.:g.Ride().length*.5+.6;
            const Local l=In(p.x,p.y,p.yaw,q.x,q.y);
            bool hit=pace>1.5 && std::abs(l.u)<along && std::abs(l.v)<reach && std::abs(p.z-q.z)<3.;
            if(!hit && !g.bodies.Live().empty()) g.bodies.Near(q.x,q.y,3.,[&](int b) {
                const body::Body& o=g.bodies.bodies[size_t(b)];
                if(!o.awake || o.mover || o.tag!=body::Tag::Toy || hit) return;
                const double far=o.reach+.5;
                hit=std::hypot(o.x.x-q.x,o.x.y-q.y)<far && std::abs(o.x.z-q.z)<far+.6 && body::Size(o.v)+body::Size(o.w)>.7;
            });
            if(hit) q.lit=2.24;
            continue;
        }
        if(std::abs(dx)>14. || std::abs(dy)>14.) continue;
        const Local l=In(q.x,q.y,q.yaw,p.x,p.y);
        if(q.part==Part::Boost) {
            if(foot || !g.Driving() || g.airborne || q.ready>0. || std::abs(p.z-q.z)>.8 || std::abs(l.u)>BoostHalfU+1. || std::abs(l.v)>BoostHalfV+.7 || p.speed<1.) continue;
            p.speed=std::min(std::max(p.speed+8.,26.),std::max(p.speed,g.Ride().drive.top*1.5));
            g.padBoost=std::max(g.padBoost,1.5); q.ready=.8; g.sound=Cue::Pad;
            Tell(Did::Boost,q.x,q.y,q.z,k);
        } else if(q.part==Part::Jump) {
            if(g.airborne || std::abs(l.u)>JumpHalf+.1 || std::abs(l.v)>JumpHalf+.1 || std::abs(p.z-q.z-JumpHigh)>.22 || !(foot || g.Driving()) || g.swim) continue;
            // Every time a bit higher, up to as high as a house.
            q.out1=q.ready>0.?std::min(3.,q.out1+1.):0.;
            q.ready=4.; p.vz=foot?9.5+1.6*q.out1:8.5+1.4*q.out1; g.airborne=true; g.hop=.5; p.z+=.02;
            if(foot) g.motion.landing=0.;
            g.sound=Cue::Lift;
            Tell(Did::Bounce,q.x,q.y,q.z+JumpHigh,k);
        } else if(q.part==Part::Arch) {
            const bool before=q.side;
            q.side=l.u>0.;
            if(q.ready>0. || before==q.side || std::abs(l.u)>3. || std::abs(l.v)>ArchHalf || std::abs(p.z-q.z)>4. || pace<1.) continue;
            q.ready=4.; g.sound=Cue::Cheer;
            Tell(Did::Finish,q.x,q.y,q.z,k);
            for(Piece& o:pieces) if(o.part==Part::Rockets && o.lit<=0. && o.ready<=0. && !o.aside && std::hypot(o.x-q.x,o.y-q.y)<60.) o.lit=2.24;
        }
    }
}

// Step aside for what he is doing now, and come back when it is over and he is not standing there.
void Builder::Aside(Game& g,double dt)
{
    for(Piece& q:pieces) q.out=std::clamp(q.out+(q.aside?dt:-dt)*2.5,0.,1.);
    const double before=now;
    now+=dt;
    if(int(before*4.)==int(now*4.)) return;
    const Pose& me=g.Player();
    const bool wings=g.Flying();
    for(int k=0;k<int(pieces.size());k++) {
        Piece& q=pieces[size_t(k)];
        const double r=Reach(q.part);
        bool need=wings && std::abs(me.x-q.x)<1500. && std::abs(me.y-q.y)<600. && q.x>at::VX(240.) && q.x<at::VX(760.) && std::abs(q.y-JumpY)<60.;
        for(const Need& n:needs) need|=std::hypot(n.x-q.x,n.y-q.y)<n.r+r && std::abs(n.z-q.z)<12.;
        if(need==q.aside) continue;
        if(need) { if(round.piece==k) continue; q.aside=true; Leave(q,k); Disarm(g,q); continue; }
        if(std::hypot(me.x-q.x,me.y-q.y)<r+(g.active==Foot?2.:g.Ride().length)) continue;
        q.aside=false; Enter(q,k); Arm(g,q,k);
    }
}

// ---- What the loose ones are made of.
int Builder::Bits(Part p,int look,Bit* out)
{
    static const Toy bricks[4]={Toy::BrickRed,Toy::BrickYellow,Toy::BrickBlue,Toy::BrickGreen};
    static const Toy stones[5]={Toy::DominoRed,Toy::DominoYellow,Toy::DominoGreen,Toy::DominoBlue,Toy::DominoPink};
    int n=0;
    const auto add=[&](Toy kind,double u,double v,double h,double turn,double size) { out[n++]={int(kind),u,v,h,turn,size}; };
    switch(p) {
    case Part::Domino: add(stones[look%5],0.,0.,0.,0.,Tall); break;
    case Part::Crate: add(Toy::Box,0.,0.,0.,0.,1.); break;
    case Part::Barrel: add(Toy::Barrel,0.,0.,0.,0.,1.); break;
    case Part::Tyre: add(Toy::Tyre,0.,0.,0.,0.,1.); break;
    case Part::Bale: add(Toy::Bale,0.,0.,0.,0.,1.); break;
    case Part::Beach: add(Toy::Ball,0.,0.,0.,0.,1.); break;
    case Part::Giant: add(Toy::Ball,0.,0.,0.,0.,3.); break;
    case Part::Pins: for(int r=0;r<4;r++) for(int k=0;k<=r;k++) add(Toy::Pin,-1.35+r*.9,(k-r*.5)*1.05,0.,0.,1.15); break;
    case Part::Seesaw: add(Toy::Plank,0.,0.,Hinge(),0.,1.); break;
    case Part::Tower: for(int r=0;r<8;r++) for(int k=0;k<2;k++) { const double side=k?.303:-.303; add(bricks[(r+k*2+look)%4],r%2?side:0.,r%2?0.:side,r*.6,r%2?Tau*.25:0.,1.); } break;
    case Part::Wall: for(int r=0;r<5;r++) for(int k=0;k<4-(r&1);k++) add(bricks[(r+k+look)%4],0.,(k-(3-(r&1))*.5)*1.205,r*.6,Tau*.25,1.); break;
    default: break;
    }
    return n;
}
void Builder::Stock(Game& g,int kind,int count)
{
    for(int k=0;k<count;k++) {
        const int i=g.AddProp(Toy(kind),HomeX,HomeY,0.,1.,-1,HomeZ);
        g.props[size_t(i)].mine=g.props[size_t(i)].gone=true;
        spare.push_back(i);
    }
}

// ---- Making and taking away.
int Builder::Toy1(Game& g,int kind,double x,double y,double z,double yaw,double size,int group)
{
    int i=-1;
    for(size_t s=0;s<spare.size() && i<0;s++) if(int(g.props[size_t(spare[s])].kind)==kind) { i=spare[s]; spare.erase(spare.begin()+long(s)); }
    if(i<0) { i=g.AddProp(Toy(kind),x,y,yaw,size,group,z); g.props[size_t(i)].mine=true; return i; }
    Prop p;
    p.kind=Toy(kind); p.size=size; p.group=group; p.mine=true;
    p.x=p.hx=x; p.y=p.hy=y; p.z=p.hz=z; p.yaw=p.hyaw=yaw;
    p.q=p.hq=body::Attitude(yaw,0.,0.);
    if(group>=int(g.groupClock.size())) g.groupClock.resize(size_t(group)+1,-1.);
    g.props[size_t(i)]=p;
    if(size_t(i)<g.unpacked) g.Weigh(i);
    return i;
}
void Builder::Arm(Game& g,Piece& p,int me)
{
    p.toys.clear();
    const auto fix=[&](const body::Form& f,double u,double v,double h,double pitch,double friction,double bounce) {
        const build::Spot s=Out(p.x,p.y,p.yaw,u,v);
        p.fixed.push_back(g.bodies.Fix(f,{s.x,s.y,p.z+h},body::Attitude(p.yaw,pitch,0.),friction,bounce));
    };
    Bit bits[MostBits];
    const int count=Bits(p.part,p.look,bits);
    if(count) {
        int group=-1;
        // A row belongs together: it is counted together and it gets up together.
        if(p.part==Part::Domino)
            for(int k=me-1;k>=0 && k>me-4 && group<0;k--) if(const Piece& o=pieces[size_t(k)];o.part==Part::Domino && !o.toys.empty() && std::hypot(o.x-p.x,o.y-p.y)<2.6) group=g.props[size_t(o.toys[0])].group;
        if(group<0 && (count>1 || p.part==Part::Domino)) { group=int(g.groupClock.size()); g.groupClock.push_back(-1.); }
        for(int k=0;k<count;k++) {
            const build::Spot s=Out(p.x,p.y,p.yaw,bits[k].u,bits[k].v);
            p.toys.push_back(Toy1(g,bits[k].kind,s.x,s.y,p.z+bits[k].h,p.yaw+bits[k].turn,bits[k].size,group));
            ++loose;
        }
    }
    switch(p.part) {
    case Part::Seesaw: {
        const double up=Hinge();
        const int i=p.toys[0];
        g.props[size_t(i)].held=true;
        g.Lay(i,-std::asin((up+.02)/2.7),0.);
        g.hooks.push_back({i,p.x,p.y,p.z+up+.07,0.});
        if(size_t(i)<g.unpacked) { g.bodies.Drop(g.props[size_t(i)].body); g.Weigh(i); }
        break;
    }
    // ---- What stands fast, for the loose things.
    case Part::Ramp: case Part::High: {
        const double run=Run(p.part),rise=RiseOf(p.part),half=HalfOf(p.part),pitch=std::atan2(rise,run),slab=.2;
        fix(body::BoxForm({std::hypot(run,rise)*.5,half,slab}),slab*std::sin(pitch),0.,rise*.5-slab*std::cos(pitch),pitch,.6,.1);
        fix(body::BoxForm({run*.25,half,rise*.25}),run*.25,0.,rise*.25,0.,.6,.1);
        break;
    }
    case Part::Track: {
        const double pitch=std::atan2(p.rise,TrackLong),len=std::hypot(TrackLong,p.rise)*.5;
        fix(body::BoxForm({len,TrackHalf+Edge,.15}),0.,0.,Deck+p.rise*.5-.15,pitch,.6,.1);
        for(double s:{-1.,1.}) fix(body::BoxForm({len,Edge*.5,EdgeHigh*.5}),0.,s*(TrackHalf+Edge*.5),Deck+p.rise*.5+EdgeHigh*.5,pitch,.3,.3);
        break;
    }
    case Part::Bend: {
        constexpr int parts=4;
        for(int k=0;k<parts;k++) {
            const double a=BendTurn*((k+.5)/parts-.5),t=(k+.5)/parts;
            for(int e=-1;e<=1;e++) {
                const double r=BendR+e*(TrackHalf+Edge*.5),len=r*std::tan(BendTurn*.5/parts)+.02;
                const build::Spot s=Out(p.x,p.y,p.yaw,r*std::sin(a),BendR-r*std::cos(a));
                const double pitch=std::atan2(p.rise,BendR*BendTurn);
                p.fixed.push_back(e?g.bodies.Fix(body::BoxForm({len,Edge*.5,EdgeHigh*.5}),{s.x,s.y,p.z+Deck+p.rise*t+EdgeHigh*.5},body::Attitude(p.yaw+a,pitch,0.),.3,.3):
                    g.bodies.Fix(body::BoxForm({(BendR+TrackHalf)*std::tan(BendTurn*.5/parts),TrackHalf+Edge,.15}),{s.x,s.y,p.z+Deck+p.rise*t-.15},body::Attitude(p.yaw+a,pitch,0.),.6,.1));
            }
        }
        break;
    }
    case Part::Loop:
        for(double s:{-1.,1.}) {
            fix(body::BoxForm({(LoopLong+3.)*.5,LoopHalf+.2,.15}),-s*(LoopLong-3.)*.5,s*LoopLane,Deck-.15,0.,.6,.1);
            for(int k=1;k<=3;k++) {
                const double a=(k-.35)*.42,u=s*(LoopR+.15)*std::sin(a),z=LoopR-(LoopR+.15)*std::cos(a);
                fix(body::BoxForm({LoopR*.22,LoopHalf+.2,.15}),u,s*LoopLane,Deck+z,s*a,.6,.2);
            }
        }
        break;
    case Part::Jump: fix(body::BoxForm({JumpHalf,JumpHalf,JumpHigh*.5}),0.,0.,JumpHigh*.5,0.,.6,.92); break;
    case Part::Arch: for(double s:{-1.,1.}) fix(body::BoxForm({ArchPost*.6,ArchPost*.6,2.}),0.,s*ArchHalf,2.,0.,.5,.2); break;
    default: break;
    }
}
void Builder::Disarm(Game& g,Piece& p)
{
    for(int i:p.toys) {
        Prop& t=g.props[size_t(i)];
        g.hooks.erase(std::remove_if(g.hooks.begin(),g.hooks.end(),[i](const Game::Hook& h) { return h.prop==i; }),g.hooks.end());
        if(t.body>=0) { const body::Vec at=g.bodies.bodies[size_t(t.body)].x; g.bodies.Drop(t.body); g.bodies.WakeNear(at,1.2); }
        const Toy kind=t.kind;
        t=Prop(); t.kind=kind; t.mine=t.gone=true; t.x=t.hx=p.x; t.y=t.hy=p.y; t.z=t.hz=p.z;
        spare.push_back(i);
        --loose;
    }
    p.toys.clear();
    for(int b:p.fixed) g.bodies.Drop(b);
    if(!p.fixed.empty()) g.bodies.WakeNear({p.x,p.y,p.z+1.},Reach(p.part)+2.);
    p.fixed.clear();
}
int Builder::Add(Game& g,Part part,double x,double y,double z,double yaw,double rise,int look)
{
    if(Own()>=Most+60) return -1;
    Piece p;
    p.part=part; p.x=x; p.y=y; p.z=z; p.yaw=yaw; p.rise=rise; p.look=uint8_t(look); p.tag=++tags;
    const int me=int(pieces.size());
    pieces.push_back(p);
    Enter(pieces.back(),me);
    Arm(g,pieces.back(),me);
    return me;
}
// Only the last one goes away, so that the others keep their numbers.
void Builder::Remove(Game& g,int i)
{
    Leave(pieces[size_t(i)],i);
    Disarm(g,pieces[size_t(i)]);
    if(round.piece==i) round.piece=-1;
    pieces.erase(pieces.begin()+i);
    if(i==int(pieces.size())) return;
    for(auto& c:grid) for(int& k:c) if(k>i) --k;
    if(round.piece>i) --round.piece;
}
bool Builder::Share(Game& g,int from,uint32_t tag,const Ghost& what)
{
    for(size_t i=0;i<pieces.size();i++) if(pieces[i].from==from && pieces[i].tag==tag) {
        // The same one, turned a little because the row went on.
        Piece& p=pieces[i];
        if(p.part==what.part && std::hypot(p.x-what.x,p.y-what.y)<.05 && std::abs(p.z-what.z)<.05 && !p.toys.empty()) {
            p.yaw=what.yaw;
            Prop& t=g.props[size_t(p.toys[0])];
            if(p.part==Part::Domino && !t.moved && !t.awake) { t.hyaw=p.yaw; t.hq=body::Attitude(p.yaw,0.,0.); g.PutBack(t); }
            return true;
        }
        if(round.piece==int(i)) return false;
        const int had=loose; Remove(g,int(i)); --shared; sharedLoose-=had-loose;
        break;
    }
    if(shared>=MostShared || (Loose(what.part) && sharedLoose>=MostSharedLoose)) return true;      // more than this PC wants to carry: then they are not here
    // Two things on one place: what he built himself stays, and theirs waits until there is room.
    for(const Piece& q:pieces) if(std::hypot(q.x-what.x,q.y-what.y)<.5*std::min(Reach(q.part),Reach(what.part)) && std::abs(q.z-what.z)<1. && q.from!=from && q.part!=Part::Boost && what.part!=Part::Boost) return false;
    if(!Free(g,what)) return false;
    const int had=loose, i=Add(g,what.part,what.x,what.y,what.z,what.yaw,what.rise,what.look);
    if(i<0) return true;
    Piece& p=pieces[size_t(i)]; p.given=true; p.from=int8_t(from); p.tag=tag; ++shared; sharedLoose+=loose-had;
    return true;
}
bool Builder::Unshare(Game& g,int from,uint32_t tag)
{
    bool all=true;
    for(int i=int(pieces.size())-1;i>=0;i--) if(Piece& p=pieces[size_t(i)]; p.from==from && (!tag || p.tag==tag)) {
        if(round.piece==i) { if(from!=Nobody) p.from=Nobody; else all=false; continue; }
        const int had=loose; Remove(g,i); --shared; sharedLoose-=had-loose;
    }
    return all;
}
void Builder::Topple(Game& g,int from,uint32_t tag,double yaw,bool down)
{
    for(Piece& p:pieces) if(p.from==from && p.tag==tag && (from>=0 || !p.given)) {
        p.down=down;
        for(int i:p.toys) {
            Prop& t=g.props[size_t(i)];
            if(t.body<0 || t.held) continue;
            if(!down) { if(t.moved) g.PutBack(t); continue; }
            if(t.moved) return;                                            // here it lies already
            body::Body& b=g.bodies.bodies[size_t(t.body)];
            if(!b.awake) g.bodies.Wake(t.body);
            const double c=std::cos(yaw),s=std::sin(yaw);
            b.touched=true; b.v.x+=c*.9; b.v.y+=s*.9; b.w.x-=s*2.6; b.w.y+=c*2.6;
            return;                                                        // a push against the first of its things, the rest follows
        }
        return;
    }
}
void Builder::Undo(Game& g)
{
    for(int i=int(pieces.size())-1;i>=0;i--) if(!pieces[size_t(i)].given) {
        if(round.piece==i) return;
        const Piece& p=pieces[size_t(i)];
        Tell(Did::Undo,p.x,p.y,p.z);
        Remove(g,i);
        ++edits; still=laid=true; lone=false; clicked=point; stood=Spot{g.Player().x,g.Player().y,g.Player().yaw};      // the example goes back to that place
        return;
    }
    Tell(Did::Refused,ghost.x,ghost.y,ghost.z);
}
void Builder::Upright(Game& g)
{
    const Pose& me=g.Player();
    const double wide=g.active==Foot?.5:g.Ride().length*.5;
    for(size_t i=0;i<g.props.size();i++) {
        Prop& t=g.props[i];
        if(t.gone || t.body<0 || (!t.moved && !t.awake && !t.held)) continue;
        if(!t.mine && std::hypot(t.hx-me.x,t.hy-me.y)>70.) continue;
        if(t.held && std::abs(t.q.x-t.hq.x)+std::abs(t.q.y-t.hq.y)<.01) continue;
        g.PutBack(t);
        // Where he stands himself it waits for him to walk out of it.
        if(std::hypot(t.hx-me.x,t.hy-me.y)<wide+t.size && std::abs(t.hz-me.z)<3.) g.bodies.bodies[size_t(t.body)].ghost=3.;
    }
    for(double& c:g.groupClock) c=-1.;
    Tell(Did::Upright,me.x,me.y,me.z);
}
void Builder::Clear(Game& g)
{
    bool any=false;
    for(int i=int(pieces.size())-1;i>=0;i--) if(!pieces[size_t(i)].given && round.piece!=i) { Remove(g,i); any=true; }
    if(any) ++edits;
    still=laid=false;
    const Pose& me=g.Player();
    Tell(Did::Clear,me.x,me.y,me.z);
}

void Builder::Examples(Game& g)
{
    const auto add=[&](const Stand& s,Part part,double u,double v,double turn,int look=0) {
        const build::Spot o=Out(s.x,s.y,s.yaw,u,v);
        const int i=Add(g,part,o.x,o.y,g.Floor(o.x,o.y,s.z+1.),Wrap(s.yaw+turn),0.,look);
        if(i>=0) pieces[size_t(i)].given=true;
    };
    for(const Stand& s:Stands) {
        // A row of dominoes that runs off beside the box, in a bend, up to a tower. The box itself stays in sight.
        double u=.2,v=-2.7,way=-1.75;
        for(int k=0;k<9;k++) { add(s,Part::Domino,u,v,way,k); way+=.14; u+=Gap*std::cos(way); v+=Gap*std::sin(way); }
        add(s,Part::Tower,u+.35*std::cos(way),v+.35*std::sin(way),way);
        add(s,Part::Beach,.6,2.6,0.);
    }
}

// ---- Where the next one comes.
double Builder::Ground(const Game& g,double x,double y,double z) const
{
    auto& self=const_cast<Builder&>(*this);
    self.off=true;
    double f=g.Floor(x,y,z+.6);
    self.off=false;
    if(f<.05) f=std::max(f,g.tide>0.?g.tide:0.);                          // on the water it floats
    return f;
}
Spot Builder::From(const Game& g,const Making& m) const
{
    // Along the line from the eye until it meets the ground or a thing.
    const Pose& me=g.Player();
    const double start=std::max(0.,(m.eye[0]-me.x)*-m.line[0]+(m.eye[1]-me.y)*-m.line[1]-3.);
    const auto floor=[&](double x,double y,double z) { double f=g.Floor(x,y,z); if(f<0.) f=std::max(f,0.); return std::max(f,g.bodies.Top(x,y,z,nullptr,2.2)); };
    double a=start,b=start;
    build::Spot hit{m.eye[0]+m.line[0]*(start+14.),m.eye[1]+m.line[1]*(start+14.),me.z};
    for(int k=0;k<150;k++) {
        b=a+.35;
        const double x=m.eye[0]+m.line[0]*b,y=m.eye[1]+m.line[1]*b,z=m.eye[2]+m.line[2]*b;
        if(b>start+1.5 && g.Obstructed(x,y,z,.05,.1)) { hit={m.eye[0]+m.line[0]*a,m.eye[1]+m.line[1]*a,z}; break; }
        if(z<=floor(x,y,z)) {
            for(int i=0;i<6;i++) {
                const double c=(a+b)*.5,cx=m.eye[0]+m.line[0]*c,cy=m.eye[1]+m.line[1]*c,cz=m.eye[2]+m.line[2]*c;
                if(cz<=floor(cx,cy,cz)) b=c; else a=c;
            }
            hit={m.eye[0]+m.line[0]*b,m.eye[1]+m.line[1]*b,m.eye[2]+m.line[2]*b};
            break;
        }
        a=b; hit={x,y,z};
    }
    const double dx=hit.x-me.x,dy=hit.y-me.y,far=std::hypot(dx,dy);
    if(far>24.) { hit.x=me.x+dx*24./far; hit.y=me.y+dy*24./far; hit.z=me.z; }
    return hit;
}
void Builder::Bed(const Game& g,Ghost& a) const
{
    const auto at=[&](double u,double v) { const build::Spot s=Out(a.x,a.y,a.yaw,u,v); return Ground(g,s.x,s.y,a.z+1.2); };
    switch(a.part) {
    case Part::Ramp: case Part::High: {
        const double run=Run(a.part),rise=RiseOf(a.part),half=HalfOf(a.part);
        double z=-1.e9;
        for(double u:{-.5,-.25,0.,.25,.5}) for(double v:{-half,0.,half}) z=std::max(z,at(u*run,v)-rise*(u+.5));
        a.z=z;
        break;
    }
    case Part::Track: case Part::Bend: {
        const double t=BendTurn*.5,u=a.part==Part::Bend?BendR*std::sin(t):TrackLong*.5,v=a.part==Part::Bend?BendR*(1.-std::cos(t)):0.;
        const double one=at(-u,v),two=at(u,v),mid=at(0.,0.);
        a.z=one; a.rise=std::clamp(two-one,-2.,2.);
        if(const double lift=mid-(a.z+a.rise*.5);lift>0.) a.z+=lift;
        break;
    }
    case Part::Loop: {
        double z=-1.e9;
        for(double u:{-1.,-.6,-.2,.2,.6,1.}) for(double v:{-4.4,0.,4.4}) z=std::max(z,at(u*LoopLong,v));
        a.z=z;
        break;
    }
    case Part::Jump: case Part::Arch: a.z=std::max({at(0.,0.),at(1.5,0.),at(-1.5,0.)}); break;
    case Part::Boost: case Part::Rockets: {
        double f=g.Floor(a.x,a.y,a.z+1.2);
        a.z=std::max(f,0.); a.rise=0.;
        break;
    }
    default: {
        // On top of whatever is there already.
        double hu=0.,hv=0.;
        Size2(a.part,hu,hv);
        double z=-1.e9;
        for(int k=0;k<5;k++) {
            const build::Spot s=Out(a.x,a.y,a.yaw,k<4?(k&1?.8:-.8)*hu:0.,k<4?(k&2?.8:-.8)*hv:0.);
            const double f=std::max(g.Floor(s.x,s.y,a.z+.4),Terrain(s.x,s.y)<-.3?0.:-1.e9);
            z=std::max({z,f,g.bodies.Top(s.x,s.y,a.z+1.2,nullptr,.4)});
        }
        // And on top of what stands on that: up to the top of the pile.
        for(int up=0;up<8;up++) {
            const double was=z;
            for(int k=0;k<5;k++) {
                const build::Spot s=Out(a.x,a.y,a.yaw,k<4?(k&1?.8:-.8)*hu:0.,k<4?(k&2?.8:-.8)*hv:0.);
                z=std::max(z,g.bodies.Top(s.x,s.y,was+.3,nullptr,.8));
            }
            if(z<was+.02) break;
        }
        a.z=z;
        break;
    }
    }
}
// Ends of track look for each other; a strip and an arch look for a piece of track.
bool Builder::Snap(const Game& g,Ghost& a) const
{
    const double limit=still?99.:5.5;
    int last=-1;
    for(int k=int(pieces.size())-1;k>=0 && last<0;k--) if(!pieces[size_t(k)].given) last=k;
    double best=1.e9;
    Ghost found=a;
    if(a.part==Part::Boost || a.part==Part::Arch) {
        for(int k=0;k<int(pieces.size());k++) {
            const Piece& q=pieces[size_t(k)];
            if(q.aside || (!Laid(q.part) && q.part!=Part::Loop) || (still && k!=last)) continue;
            // The middle of the track there.
            Local l=In(q.x,q.y,q.yaw,point.x,point.y);
            Ghost t=a;
            if(q.part==Part::Loop) {
                if(a.part==Part::Arch) continue;
                const double s=l.u<0.?-1.:1.;
                const build::Spot o=Out(q.x,q.y,q.yaw,s*(LoopLong-2.2),-s*LoopLane);
                t.x=o.x; t.y=o.y; t.yaw=q.yaw+(s>0.?Tau*.5:0.); t.z=q.z+Deck; t.rise=0.;
            } else if(q.part==Part::Track) {
                const double u=still?0.:std::clamp(l.u,-TrackLong*.5+BoostHalfU,TrackLong*.5-BoostHalfU);
                const build::Spot o=Out(q.x,q.y,q.yaw,u,0.);
                t.x=o.x; t.y=o.y; t.yaw=q.yaw; t.z=q.z+Deck+q.rise*(u/TrackLong+.5); t.rise=q.rise/TrackLong*2.*BoostHalfU;
            } else { t.x=q.x; t.y=q.y; t.yaw=q.yaw; t.z=q.z+Deck+q.rise*.5; t.rise=0.; }
            if(std::cos(a.yaw-t.yaw)<-.1) { t.yaw=Wrap(t.yaw+Tau*.5); t.rise=-t.rise; }
            t.yaw=Wrap(t.yaw+(int(std::lround(turned/(Tau*.25)))&2?Tau*.5:0.));
            const double far=std::hypot(t.x-point.x,t.y-point.y);
            if(far<best && far<(still?99.:3.6)) { best=far; found=t; found.snapped=true; }
        }
        if(best<1.e8) { a=found; return true; }
        return false;
    }
    End mine[2],ends[2];
    const int own=Ends(a,mine);
    if(!own) return false;
    for(int k=0;k<int(pieces.size());k++) {
        const Piece& q=pieces[size_t(k)];
        if(q.aside || Slope(q.part) || (still && k!=last)) continue;
        if(std::abs(q.x-point.x)>34. || std::abs(q.y-point.y)>34.) continue;
        const int n=Ends(q,ends);
        for(int e=0;e<n;e++) {
            // Is there something at that end already?
            bool taken=false;
            End other[2];
            for(int o=0;o<int(pieces.size()) && !taken;o++) if(o!=k && std::abs(pieces[size_t(o)].x-ends[e].x)<16. && std::abs(pieces[size_t(o)].y-ends[e].y)<16.) {
                const int count=Ends(pieces[size_t(o)],other);
                for(int i=0;i<count;i++) taken|=std::hypot(other[i].x-ends[e].x,other[i].y-ends[e].y)<.6;
            }
            if(taken) continue;
            // Put one of its own ends against it. A bend goes left or right: that is the same piece, turned round.
            Ghost t=a;
            const int use=own>1 && bend?1:0;
            t.x=t.y=t.z=t.yaw=0.; t.rise=0.;
            End local[2];
            Ends(t,local);
            t.yaw=Wrap(ends[e].yaw+Tau*.5-local[use].yaw);
            const build::Spot o=Out(0.,0.,t.yaw,local[use].x,local[use].y);
            t.x=ends[e].x-o.x; t.y=ends[e].y-o.y; t.z=ends[e].z-local[use].z;
            if(Laid(a.part)) {
                // Its other end goes down to the ground or up with it.
                End far[2];
                Ends(t,far);
                const double want=Ground(g,far[1-use].x,far[1-use].y,ends[e].z+1.)+Deck,rise=std::clamp(want-ends[e].z,-1.8,1.8);
                if(use==0) t.rise=rise; else { t.rise=-rise; t.z=ends[e].z-Deck+rise; }
            }
            const double far=std::hypot(t.x-point.x,t.y-point.y)+(still && e==0?.5:0.);
            if(far<best && far<limit) { best=far; found=t; found.snapped=true; }
        }
    }
    if(best>1.e8) return false;
    a=found;
    return true;
}
// He himself, his rides and the things of others are never built over.
bool Builder::Free(const Game& g,const Ghost& a) const
{
    double hu=0.,hv=0.;
    Size2(a.part,hu,hv);
    if(a.part==Part::Boost) return true;                                   // nothing to be shut in
    if(a.part==Part::Arch) {                                               // only its posts count
        for(double s:{-1.,1.}) {
            Ghost post=a;
            post.part=Part::Crate;
            const build::Spot o=Out(a.x,a.y,a.yaw,0.,s*ArchHalf);
            post.x=o.x; post.y=o.y;
            if(!Free(g,post)) return false;
        }
        return true;
    }
    const Pose& me=g.fleet[Foot];
    if(g.active==Foot && std::abs(me.z-a.z)<3.5) {
        const Local l=In(a.x,a.y,a.yaw,me.x,me.y);
        if(Deep(l.u,l.v-(a.part==Part::Bend?.5:0.),hu,hv,.5)>0.) return false;
    }
    for(int i=0;i<VehicleCount;i++) {
        if(i==Foot || !g.present[size_t(i)]) continue;
        const Pose& q=g.fleet[size_t(i)];
        if(std::abs(q.x-a.x)>45. || std::abs(q.y-a.y)>45. || std::abs(q.z-a.z)>6.) continue;
        const Model& m=ModelAt(g.model[size_t(i)]);
        const bool own=i==g.active;
        if(Boxes(a.x,a.y,a.yaw,hu,hv,q.x,q.y,q.yaw,m.length*.5+(own?.5:.2),m.width*.5+(own?.4:.2))) return false;
    }
    // Nor on top of somebody who drives by.
    if(const RoadNetwork* roads=g.crash.roads) for(int i:g.crash.Nearby()) {
        const Driver& c=roads->Cars()[size_t(i)];
        if(std::abs(c.p.x-a.x)>30. || std::abs(c.p.y-a.y)>30. || std::abs(c.p.z-a.z)>4.) continue;
        const double ahead=std::clamp(std::abs(c.p.speed)*.5,0.,8.);
        if(Boxes(a.x,a.y,a.yaw,hu,hv,c.p.x+.5*ahead*std::cos(c.p.yaw),c.p.y+.5*ahead*std::sin(c.p.yaw),c.p.yaw,RoadNetwork::HalfLength(c.type)+.5*ahead+.3,RoadNetwork::HalfWidth(c.type)+.3)) return false;
    }
    return true;
}
bool Builder::Fits(const Game& g,const Ghost& a) const
{
    if(Outward(a.x,a.y)>4700.) return false;
    double hu=0.,hv=0.;
    Size2(a.part,hu,hv);
    const bool loose1=Loose(a.part);
    // The railway stays free for the trains: only what they can push away may stand there.
    double s=0.,side=0.,rails=0.;
    if(!loose1 && RailNear(a.x,a.y,Reach(a.part)+3.,s,side,rails) && std::abs(rails-a.z)<6.) {
        for(int i=-4;i<=4;i++) for(double v:{-hv,0.,hv}) { const build::Spot o=Out(a.x,a.y,a.yaw,hu*i/4.,v); if(RailNear(o.x,o.y,2.8,s,side,rails)) return false; }
    }
    // Not through a wall or a tree.
    const int nu=std::max(1,int(std::ceil(hu/1.1))),nv=std::max(1,int(std::ceil(hv/1.1)));
    const double r=std::min({.45,hu,hv});
    for(int i=-nu;i<=nu;i++) for(int j=-nv;j<=nv;j++) {
        const double u=(hu-r)*i/nu,v=(hv-r)*j/nv;
        const build::Spot o=Out(a.x,a.y,a.yaw,u,v);
        if(g.Obstructed(o.x,o.y,a.z+.65,r*.9,loose1?.6:1.6)) return false;
        if(!loose1 && a.part!=Part::Boost) { const double low=Ground(g,o.x,o.y,a.z+2.); if(a.z+a.rise-low>3.2) return false; }
    }
    if(Slope(a.part)) for(double v:{-.7,0.,.7}) { const build::Spot o=Out(a.x,a.y,a.yaw,-hu-.1,v*hv); if(a.z-Ground(g,o.x,o.y,a.z+1.)>.42 && !a.snapped) return false; }
    // A doorway or a narrow passage stays open: nothing that stands fast in it or right in front of it.
    if(!loose1 && a.part!=Part::Boost) {
        const auto wall=[&](double x,double y) {
            bool hit=false;
            g.crash.Walls(g.walls).Near(x,y,.25,[&](int i) {
                const island::Block& w=g.walls[size_t(i)];
                hit|=w.top>a.z+1.4 && w.low<a.z+1. && w.Touches(x,y,.25);
            });
            return hit;
        };
        const double wu=hu+.8,wv=hv+.8;
        const int mu=std::max(1,int(std::ceil(wu/.8))),mv=std::max(1,int(std::ceil(wv/.8)));
        for(int i=-mu;i<=mu;i++) for(int j=-mv;j<=mv;j++) {
            const build::Spot o=Out(a.x,a.y,a.yaw,wu*i/mu,wv*j/mv);
            if(wall(o.x,o.y)) continue;
            if((wall(o.x-1.15,o.y) && wall(o.x+1.15,o.y)) || (wall(o.x,o.y-1.15) && wall(o.x,o.y+1.15))) return false;
        }
    }
    // Two things that stand fast do not stand in each other.
    if(!loose1) for(const Piece& q:pieces) {
        if(Loose(q.part) || q.aside) continue;
        const bool thin=q.part==Part::Boost || q.part==Part::Arch || q.part==Part::Rockets,flat=a.part==Part::Boost || a.part==Part::Arch || a.part==Part::Rockets;
        if(thin!=flat) continue;
        if(std::abs(q.z-a.z)>9.) continue;
        if(a.snapped && !flat) {
            // What it was clicked to may touch it.
            End own[2],their[2];
            const int n=Ends(a,own),m=Ends(q,their);
            bool joined=false;
            for(int i=0;i<n;i++) for(int j=0;j<m;j++) joined|=std::hypot(own[i].x-their[j].x,own[i].y-their[j].y)<.3;
            if(joined) continue;
        }
        double qu=0.,qv=0.;
        Size2(q.part,qu,qv);
        const double in=flat?.1:.45;
        if(Boxes(a.x,a.y,a.yaw,hu-in,hv-in,q.x,q.y,q.yaw,qu-in,qv-in)) return false;
    }
    return true;
}
void Builder::Aim(Game& g,const Making& m)
{
    const Pose& me=g.Player();
    const Part part=Chosen();
    ghost=Ghost{};
    ghost.part=part; ghost.look=uint8_t(looks);
    aimed=m.aimed;
    if(round.piece>=0 || g.Hauled() || g.space.Busy() || g.riding>=0 || std::abs(me.speed)>10. || (g.active==Foot && g.airborne && me.z>g.Floor(me.x,me.y,me.z)+6.)) return;
    const bool walks=g.active==Foot && me.speed>.6;
    double face=view;
    if(m.aimed) point=From(g,m);
    else {
        const double far=(g.active==Foot?1.6:g.Ride().length*.5+1.8)+Reach(part)*(Loose(part)?1.:.9);
        face=g.active==Foot?me.yaw:me.yaw;
        point={me.x+far*std::cos(face),me.y+far*std::sin(face),me.z+.3};
    }
    // Has he moved since the last click? The mouse, or else he himself.
    if(m.aimed!=pointed) { pointed=m.aimed; clicked=point; stood=Spot{me.x,me.y,me.yaw}; }
    if(still && (m.aimed?std::hypot(point.x-clicked.x,point.y-clicked.y)>.9:std::hypot(me.x-stood.x,me.y-stood.y)>.5 || std::abs(Wrap(me.yaw-stood.z))>.25)) still=false;
    const double step=Tau/24.;
    double yaw=std::lround(face/step)*step+turned;
    if(part==Part::Wall || part==Part::Seesaw) yaw+=part==Part::Seesaw?Tau*.25:0.;
    ghost.x=point.x; ghost.y=point.y; ghost.z=point.z; ghost.yaw=Wrap(yaw);
    ghost.shown=true;
    // The next stone of a row stands at the right distance, so that it always works.
    const Piece* last=Last(); if(last && last->given) last=nullptr;
    bool row=false;
    if(const double gap=Apart(part);gap>0. && last && last->part==part && laid) {
        const double dx=point.x-last->x,dy=point.y-last->y,far=std::hypot(dx,dy);
        if(part==Part::Domino && (still || far<2.6*gap)) {
            double way=last->yaw;
            if(!still && far>.25) {
                const double to=std::atan2(dy,dx);
                way=lone?to:Wrap(last->yaw+std::clamp(Wrap(to-last->yaw),-.62,.62));
                if(!lone && std::cos(to-last->yaw)<0.) way=last->yaw;
            }
            ghost.x=last->x+gap*std::cos(way); ghost.y=last->y+gap*std::sin(way); ghost.z=last->z+.3; ghost.yaw=way;
            row=true;
        } else if(part!=Part::Domino && still && m.aimed) { ghost.yaw=last->yaw; }        // straight on top of it
    }
    if(m.aimed && !row && Single(part)) {
        // On top of the thing he points at, not half beside it.
        int which=-1;
        const double n=std::max(.2,std::hypot(m.line[0],m.line[1])),x=point.x+m.line[0]/n*.12,y=point.y+m.line[1]/n*.12;
        g.bodies.Top(x,y,point.z,&which,2.2);
        if(which>=0) if(const body::Body& b=g.bodies.bodies[size_t(which)];b.tag==body::Tag::Toy && !b.awake) {
            const Prop& t=g.props[size_t(b.id)];
            if(t.size<1.5 && (t.kind==Toy::Box || t.kind==Toy::Barrel || t.kind==Toy::Tyre || t.kind==Toy::Bale)) { ghost.x=b.x.x; ghost.y=b.x.y; if(t.mine) ghost.yaw=t.yaw; }
        }
    }
    ghost.snapped=false;
    if(!row) Snap(g,ghost);
    if(!ghost.snapped) Bed(g,ghost);
    ghost.snapped|=row;
    // He steps out of his own way: it comes a little further on.
    ghost.fits=Free(g,ghost);
    if(!ghost.fits && !ghost.snapped) {
        double dx=ghost.x-me.x,dy=ghost.y-me.y;
        const double far=std::hypot(dx,dy);
        if(far<.3) { dx=std::cos(face); dy=std::sin(face); } else { dx/=far; dy/=far; }
        const Ghost from=ghost;
        for(int k=1;k<=30 && !ghost.fits;k++) {
            ghost=from; ghost.x+=dx*.5*k; ghost.y+=dy*.5*k; ghost.z=from.z+.3;
            Bed(g,ghost);
            ghost.fits=Free(g,ghost);
        }
    }
    if(walks && m.hold && Apart(part)>0.) ghost.shown=false;
    ghost.fits=ghost.fits && Fits(g,ghost) && Own()<Most && loose-sharedLoose<MostLoose && std::hypot(ghost.x-me.x,ghost.y-me.y)<46.;
}
bool Builder::Put(Game& g)
{
    if(!ghost.shown || !ghost.fits) {
        if(now-refusedAt>.4) { refusedAt=now; Tell(Did::Refused,ghost.x,ghost.y,ghost.z); }
        return false;
    }
    const Piece* last=Last(); if(last && last->given) last=nullptr;
    const bool follows=ghost.part==Part::Domino && last && last->part==Part::Domino && laid && std::hypot(last->x-ghost.x,last->y-ghost.y)<1.6*Gap;
    if(follows) {
        // The one before turns along, halfway the corner.
        Piece& p=pieces[size_t(last-pieces.data())];
        const double to=std::atan2(ghost.y-p.y,ghost.x-p.x);
        p.yaw=lone?to:Wrap(p.yaw+.5*Wrap(to-p.yaw));
        if(!p.toys.empty()) {
            Prop& t=g.props[size_t(p.toys[0])];
            if(!t.moved && !t.awake) { t.hyaw=p.yaw; t.hq=body::Attitude(p.yaw,0.,0.); g.PutBack(t); }
        }
    }
    const int i=Add(g,ghost.part,ghost.x,ghost.y,ghost.z,ghost.yaw,ghost.rise,ghost.look);
    if(i<0) return false;
    Tell(ghost.snapped && !Loose(ghost.part)?Did::Click:Did::Put,ghost.x,ghost.y,ghost.z,i);
    lone=!follows; laid=true; still=true; clicked=point; stood=Spot{g.Player().x,g.Player().y,g.Player().yaw};
    ++edits;
    looks=(looks+1)%20;
    return true;
}

void Builder::Open(Game& g)
{
    if(open || round.piece>=0 || g.Hauled() || g.space.Busy()) return;
    open=true; still=laid=false; clearing=rowing=0.;
    Tell(Did::Open,g.Player().x,g.Player().y,g.Player().z);
}
void Builder::Shut(Game& g)
{
    if(!open) return;
    open=false; ghost=Ghost{}; clearing=0.;
    Tell(Did::Shut,g.Player().x,g.Player().y,g.Player().z);
}
void Builder::Step(Game& g,const Control& c,double dt)
{
    events.clear();
    if(stirred.size()>400) stirred.clear();                               // nobody draws grass
    if(c.build) { if(open) Shut(g); else Open(g); }
    if(open && (g.Hauled() || g.space.Busy())) Shut(g);
    Aside(g,dt);
    view=c.viewYaw;
    Show(g);
    if(!open) return;
    // A bit further back and from higher up, so that he sees the ground in front of him; more for what is big.
    const Part big=Chosen();
    const double size=big==Part::Loop?9.:big==Part::High?4.5:big==Part::Arch || Laid(big)?2.6:1.5;
    const Making& m=c.make;
    // A row that grows behind him: from a little higher and from beside it, or the stones would hide him. There he sees all of
    // the row as well. It stays there for as long as he stands looking at it, and for a moment when he walks on.
    const bool walks=g.active==Foot && g.Player().speed>.5;
    if(m.hold && walks && Loose(big)) rowing=2.2;
    else if(walks || rowing<1.4 || g.active!=Foot || !Loose(big)) rowing=std::max(0.,rowing-dt);
    const double rows=g.active==Foot?inner::Ease(std::min(1.,rowing/1.4)):0.;
    if(round.piece<0) { g.framing.range+=size+2.6*rows; g.framing.pitch+=g.active!=Foot?.12:.24+.12*rows; if(rows>0.) g.framing.aside=.87; }
    if(m.pick>=0 && m.pick<Offered && m.pick!=choice) { choice=m.pick; turned=0.; laid=false; Tell(Did::Pick,ghost.x,ghost.y,ghost.z); }
    else if(m.next) { choice=(choice+m.next%Offered+Offered)%Offered; turned=0.; laid=false; Tell(Did::Pick,ghost.x,ghost.y,ghost.z); }
    const Part part=Chosen();
    if(m.turn) {
        bend=!bend;
        turned=Wrap(turned+(part==Part::Domino || part==Part::Wall || part==Part::Crate || part==Part::Bale?Tau*.125:Tau*.125));
        if(part==Part::Domino) laid=false;
        Tell(Did::Turn,ghost.x,ghost.y,ghost.z);
    }
    if(m.undo) Undo(g);
    if(m.upright) Upright(g);
    clearing=std::clamp(m.clear/1.2,0.,1.);
    if(m.clear>=1.2) { if(!cleared) { cleared=true; Clear(g); } } else if(m.clear<=0.) cleared=false;
    Aim(g,m);
    const double gap=Apart(part);
    const Pose& me=g.Player();
    if(m.place) { Put(g); Aim(g,m); held=0.; }
    else if(m.hold && gap>0.) {
        held+=dt;
        if(g.active==Foot && me.speed>.6 && !g.airborne) {
            // A row grows behind him while he walks.
            const double back=part==Part::Domino?.95:.75+gap*.5,x=me.x-back*std::cos(me.yaw),y=me.y-back*std::sin(me.yaw);
            const Piece* last=Last();
            const double far=last && last->part==part && laid?std::hypot(x-last->x,y-last->y):99.;
            if(far>=gap) {
                Ghost a;
                a.part=part; a.look=uint8_t(looks); a.shown=true; a.snapped=far<2.*gap;
                a.yaw=far<2.*gap?std::atan2(y-last->y,x-last->x):me.yaw;
                a.x=far<2.*gap?last->x+gap*std::cos(a.yaw):x; a.y=far<2.*gap?last->y+gap*std::sin(a.yaw):y; a.z=me.z+.3;
                Bed(g,a);
                a.fits=Free(g,a) && Fits(g,a) && Own()<Most && loose-sharedLoose<MostLoose;
                if(a.fits) { ghost=a; Put(g); still=false; }
                ghost.shown=false;
            }
        } else if(held>.25 && m.aimed) {
            // Or along the line that he draws.
            for(int k=0;k<4 && !still && laid;k++) {
                const Piece* there=Last(); if(!there) break;                     // knocked away or blown up while he was still drawing
                const Piece& last=*there;
                if(last.part!=part || std::hypot(point.x-last.x,point.y-last.y)<gap*(part==Part::Domino?1.1:1.3) || !ghost.fits) break;
                if(part!=Part::Domino) {
                    const double to=std::atan2(point.y-last.y,point.x-last.x);
                    ghost.x=last.x+gap*std::cos(to); ghost.y=last.y+gap*std::sin(to); ghost.z=last.z+.3; ghost.yaw=to; Bed(g,ghost);
                    if(!Free(g,ghost) || !Fits(g,ghost)) break;
                }
                if(!Put(g)) break;
                still=false;
                Aim(g,m);
            }
        } else if(!m.aimed && held>.45) { held=.2; if(ghost.fits) { Put(g); Aim(g,m); } }      // on and on in front of him
    } else held=0.;
}
void Builder::Beat(Game& g,const Control&,double dt) { Work(g,dt); }

void Builder::Boxes1(const Piece& q,double out[2][5],int& n)
{
    n=1;
    out[0][0]=q.x; out[0][1]=q.y; out[0][2]=q.yaw;
    Size2(q.part,out[0][3],out[0][4]);
    if(q.part!=Part::Arch) return;
    n=2;
    for(int k=0;k<2;k++) { const build::Spot o=Out(q.x,q.y,q.yaw,0.,k?ArchHalf:-ArchHalf); out[k][0]=o.x; out[k][1]=o.y; out[k][2]=q.yaw; out[k][3]=out[k][4]=.4; }
}

// ---- The save: one line of whole numbers, in millimetres.
std::string Builder::Text() const
{
    std::string out;
    out.reserve(pieces.size()*36);
    char line[128];
    for(const Piece& p:pieces) {
        if(p.given) continue;
        std::snprintf(line,sizeof line,"%d,%d,%ld,%ld,%ld,%ld,%ld;",int(p.part),int(p.look),std::lround(p.x*1000.),std::lround(p.y*1000.),std::lround(p.z*1000.),
            std::lround(Wrap(p.yaw)*10000.),std::lround(p.rise*1000.));
        out+=line;
    }
    return out;
}
// What he built on the old island comes to stand on the new one. Everything that touches keeps its shape and moves as one; where a road,
// a railway, water or a wall came, it goes to the nearest good place beside it. Loose things each follow the ground under them.
namespace
{
struct Old { Part part; int look; double x,y,z,yaw,rise; };
void Settle(const Game& g,std::vector<Old>& all)
{
    std::vector<int> group(all.size());
    for(size_t i=0;i<all.size();i++) group[i]=int(i);
    const auto root=[&](int i) { while(group[size_t(i)]!=i) i=group[size_t(i)]; return i; };
    for(size_t i=0;i<all.size();i++) for(size_t j=0;j<i;j++)
        if(std::hypot(all[i].x-all[j].x,all[i].y-all[j].y)<Builder::Reach(all[i].part)+Builder::Reach(all[j].part)+.6) group[size_t(root(int(i)))]=root(int(j));
    for(size_t k=0;k<all.size();k++) if(root(int(k))==int(k)) {
        std::vector<Old*> mine; bool fast=false,same=true;      // fast: something in it is no toy that falls
        for(size_t i=0;i<all.size();i++) if(root(int(i))==int(k)) { mine.push_back(&all[i]); fast|=!Loose(all[i].part); }
        // Where the ground under it lies, seen from its own height, when all of it goes dx,dy further: the least and the most.
        const auto lift=[&](double dx,double dy,double& low,double& high,bool old) {
            low=1.e9; high=-1.e9; double wet=1.e9;
            for(const Old* o:mine) for(int c=0;c<5;c++) {
                const double r=c?Builder::Reach(o->part)*.7:0.,x=o->x+r*std::cos(c*1.5708+o->yaw),y=o->y+r*std::sin(c*1.5708+o->yaw),now=old?Former(x,y):Terrain(x+dx,y+dy);
                same=same && (old || (std::abs(now-Former(x,y))<.05 && dx==0. && dy==0.));
                low=std::min(low,now-o->z); high=std::max(high,now-o->z); wet=std::min(wet,now);
            }
            return wet;
        };
        double low,high,least,most; lift(0.,0.,low,high,false);
        if(same) continue;
        lift(0.,0.,least,most,true);
        double bx=0.,by=0.,best=1.e9; bool found=false;
        for(int ring=0;ring<=45 && !found;ring++) for(int a=0;a<(ring?12:1) && !found;a++) {
            const double r=ring*(ring<10?8.:14.),dx=r*std::cos(a*.5236+ring*.3),dy=r*std::sin(a*.5236+ring*.3);
            if(lift(dx,dy,low,high,false)<.4) continue;
            const double more=high-low-(std::max(0.,-least)+(fast?.8:4.)); if(more>=best) continue;      // nowhere flat enough: then the flattest there is
            bool free=true;
            for(const Old* o:mine) {
                const double x=o->x+dx,y=o->y+dy,reach=Builder::Reach(o->part);
                double away,z,along,s,side,rails; int which;
                if(RoadNear(x,y,8.+reach,away,z,which,along) || RailNear(x,y,4.+reach,s,side,rails) || g.Obstructed(x,y,Terrain(x,y)+.65,std::min(1.,reach*.5),1.6)) { free=false; break; }
            }
            if(free) { found=more<=0.; best=more; bx=dx; by=dy; }
        }
        lift(bx,by,low,high,false);
        for(const Old* o:mine) high=std::max(high,Terrain(o->x+bx,o->y+by)-o->z+most);      // and none stands with its middle in the ground
        for(Old* o:mine) { o->z+=fast?high-most:Terrain(o->x+bx,o->y+by)-Former(o->x,o->y); o->x+=bx; o->y+=by; }
    }
}
}
void Builder::Read(Game& g,const std::string& text,bool former)
{
    std::vector<Old> all;
    const char* s=text.c_str();
    int kept=0;
    while(*s && kept<Most && loose<MostLoose) {
        double n[7]={};
        int got=0;
        bool good=true;
        while(*s && *s!=';') {
            const bool minus=*s=='-';
            if(minus) ++s;
            double v=0.;
            int digits=0;
            while(*s>='0' && *s<='9') { if(digits<12) v=v*10.+(*s-'0'); ++digits; ++s; }
            if(!digits || digits>11) good=false;
            if(got<7) n[got]=minus?-v:v;
            ++got;
            if(*s==',') ++s;
            else if(*s && *s!=';') { good=false; ++s; }
        }
        const bool whole=*s==';';                                          // cut off in the middle: that one is lost
        if(whole) ++s;
        const double x=n[2]*.001,y=n[3]*.001,z=n[4]*.001,yaw=n[5]*.0001,rise=n[6]*.001;
        if(!good || !whole || got!=7 || n[0]<0. || n[0]>=Parts || n[1]<0. || n[1]>255. || std::abs(x)>world::Far || std::abs(y)>world::Far || z<-70. || z>900. ||
           std::abs(yaw)>7. || std::abs(rise)>2.5) continue;
        if(former) { all.push_back({Part(int(n[0])),int(n[1]),x,y,z,Wrap(yaw),rise}); if(++kept>=Most) break; continue; }
        if(Add(g,Part(int(n[0])),x,y,z,Wrap(yaw),rise,int(n[1]))>=0) ++kept;
    }
    if(!former || all.empty()) return;
    Settle(g,all);
    for(const Old& o:all) if(loose<MostLoose) Add(g,o.part,o.x,o.y,o.z,o.yaw,o.rise,o.look);
    ++edits;
}
void Builder::Moved(Game& g)
{
    open=false; ghost=Ghost{}; round=Round{}; still=laid=false;
    g.hooks.erase(std::remove_if(g.hooks.begin(),g.hooks.end(),[&](const Game::Hook& h) { return g.props[size_t(h.prop)].gone; }),g.hooks.end());
    // The toys get their weight from Game::Unpack. What stands fast is made again here.
    for(Piece& p:pieces) {
        if(Loose(p.part) || p.aside) continue;
        p.fixed.clear(); p.lit=p.ready=0.;
        Arm(g,p,0);
    }
}
}
}
