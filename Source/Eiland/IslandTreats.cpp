#include "IslandSim.h"
#include "IslandTreats.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace treats
{
constexpr double Floor=Park::Ground+.12,Radius=.11,Tall=.25,Deg=3.14159265358979/180.;
// Which can stands where: the heap, its row and its place in the row.
struct Spot { double side; int row,at; };
constexpr Spot Spots[Treats::CanCount]={{-1.,0,0},{-1.,0,1},{-1.,0,2},{-1.,1,0},{-1.,1,1},{-1.,2,0},{1.,0,0},{1.,0,1},{1.,0,2},{1.,1,0},{1.,1,1},{1.,2,0}};
void Out(const Treats::Stall& s,double lx,double ly,double& x,double& y) { const double c=std::cos(s.turn*Deg),n=std::sin(s.turn*Deg); x=s.x+lx*c-ly*n; y=s.y+lx*n+ly*c; }
void In(const Treats::Stall& s,double x,double y,double& lx,double& ly) { const double c=std::cos(s.turn*Deg),n=std::sin(s.turn*Deg),dx=x-s.x,dy=y-s.y; lx=dx*c+dy*n; ly=dy*c-dx*n; }
}

const Treats::Stall Treats::At[Stalls]={{at::KX(-613.4),at::KY(73.5),90.,Sugar},{at::KX(-613.4),at::KY(81.5),90.,Balloon},{at::KX(-588.8),at::KY(73.5),-90.,Teddy},{at::KX(-588.8),at::KY(81.5),-90.,Duck},{at::KX(-622.5),at::KY(125.5),60.,Cornet},{at::KX(-592.),at::KY(125.5),-60.,Chips}};

void Treats::Stack()
{
    for(int i=0;i<CanCount;i++) {
        const auto& q=treats::Spots[i];
        Can& c=cans[size_t(i)]; c=Can();
        treats::Out(At[Throwing],q.side*.95+(q.at-(2-q.row)*.5)*.24,1.25,c.x,c.y);
        c.z=Park::Ground+1.35+.125+q.row*.26;
    }
    again=rest=0.;
}

int Treats::Near(const Game& g) const
{
    if(g.active!=Foot || g.airborne || g.Hauled() || g.space.Busy() || g.riding>=0) return -1;
    const Pose& p=g.fleet[Foot];
    if(p.x<at::KX(-640.) || p.x>at::KX(-575.) || p.y<at::KY(60.) || p.y>at::KY(135.) || std::abs(p.z-Park::Ground)>1.2) return -1;
    for(int i=0;i<Stalls;i++) {
        double lx,ly; treats::In(At[i],p.x,p.y,lx,ly);
        if(std::abs(lx)<2.3 && ly<-.3 && ly>-2.9) return i;
    }
    return -1;
}

void Treats::Give(Kind gives)
{
    shade=holds==gives?shade+1:gives==Balloon?gifts:0;
    holds=gives; left=1.; chew=0.; ++gifts;
}

bool Treats::Use(Game& g)
{
    const int at=Near(g);
    if(at<0) return false;
    if(at!=Throwing) {
        // The same again is another colour.
        Give(At[at].gives);
        g.sound=Cue::Switch;
        return true;
    }
    if(flies || again>0.) return true;
    // At the heap that has most left standing, a little to one side or the other: it takes him three or four throws.
    int most[2]={0,0};
    for(int i=0;i<CanCount;i++) if(!cans[size_t(i)].loose) ++most[i>=CanCount/2];
    const int heap=most[1]>most[0]?1:0;
    int aim=-1; double low=1e9;
    for(int i=heap*CanCount/2;i<(heap+1)*CanCount/2;i++) if(!cans[size_t(i)].loose) { const double want=treats::Spots[i].row+Rand()*1.3; if(want<low) { low=want; aim=i; } }
    if(aim<0) return true;
    const Pose& p=g.fleet[Foot];
    const Can& c=cans[size_t(aim)];
    ballX=p.x+.35*std::cos(p.yaw); ballY=p.y+.35*std::sin(p.yaw); ballZ=p.z+1.25;
    const double dx=c.x-ballX,dy=c.y-ballY+(Rand()-.5)*.16,dz=c.z-ballZ,far=std::max(.6,std::hypot(dx,dy)),t=far/8.5;
    ballVX=dx/t; ballVY=dy/t; ballVZ=dz/t+4.905*t;
    flies=true; rest=0.; ++throws;
    return true;
}

void Treats::Knock(int i,double vx,double vy,double vz)
{
    Can& c=cans[size_t(i)];
    if(c.loose) return;
    c.loose=true; c.vx=vx; c.vy=vy; c.vz=vz; c.spin=(Rand()-.5)*22.; c.turn=Rand()*6.28;
}

void Treats::Step(Game& g,double dt)
{
    // Eating: a bite every now and then, for as long as there is some.
    if(holds==Sugar || holds==Cornet || holds==Chips) {
        chew+=dt;
        if(chew>3. && !g.Hauled() && !g.airborne) { chew=0.; left-=.125; ++bites; if(left<.1) holds=Nothing; }
    }
    // The bear goes to bed in his room.
    const Pose& he=g.fleet[Foot];
    if(holds==Teddy && g.active==Foot && std::abs(he.x-HomeX)<11. && std::abs(he.y-HomeY)<17. && he.z>HomeZ-.6) { holds=Nothing; ++homes; }

    const Stall& s=At[Throwing];
    bool moves=false;
    if(flies) {
        for(double todo=dt;todo>0.;todo-=.004) {
            const double h=std::min(todo,.004);
            ballVZ-=9.81*h; ballX+=ballVX*h; ballY+=ballVY*h; ballZ+=ballVZ*h;
            for(int i=0;i<CanCount;i++) if(!cans[size_t(i)].loose) {
                const Can& c=cans[size_t(i)];
                if(std::hypot(c.x-ballX,c.y-ballY)>treats::Radius+.09 || std::abs(c.z-ballZ)>treats::Tall*.5+.07) continue;
                const double hitX=c.x,hitY=c.y,hitZ=c.z;
                for(int k=0;k<CanCount;k++) {
                    const Can& o=cans[size_t(k)]; const double d=std::hypot(std::hypot(o.x-hitX,o.y-hitY),o.z-hitZ);
                    if(!o.loose && d<.30) Knock(k,ballVX*(k==i?.55:.3)+(o.x-hitX)*4.,ballVY*(k==i?.55:.3)+(o.y-hitY)*7.,1.1+Rand()*1.6);
                }
                ballVX*=.6; ballVY*=.6; ++clangs;
                break;
            }
        }
        double lx,ly; treats::In(s,ballX,ballY,lx,ly);
        if(ly>1.75 || ballZ<treats::Floor+.07) flies=false;
    }
    // A can stands on two others.
    for(int i=0;i<CanCount;i++) if(!cans[size_t(i)].loose && treats::Spots[i].row>0) for(int k=0;k<CanCount;k++)
        if(cans[size_t(k)].loose && treats::Spots[k].side==treats::Spots[i].side && treats::Spots[k].row==treats::Spots[i].row-1 && (treats::Spots[k].at==treats::Spots[i].at || treats::Spots[k].at==treats::Spots[i].at+1)) { Knock(i,(Rand()-.5)*.8,(Rand()-.5)*.8,.2); break; }
    for(Can& c:cans) if(c.loose) {
        if(c.vx==0. && c.vy==0. && c.vz==0.) continue;
        moves=true;
        c.vz-=9.81*dt; c.x+=c.vx*dt; c.y+=c.vy*dt; c.z+=c.vz*dt; c.tip+=c.spin*dt;
        double lx,ly; treats::In(s,c.x,c.y,lx,ly);
        // Between the boards of the stall.
        const double inX=std::clamp(lx,-1.8,1.8),inY=std::clamp(ly,.2,1.72);
        if(inX!=lx || inY!=ly) { treats::Out(s,inX,inY,c.x,c.y); c.vx*=-.35; c.vy*=-.35; }
        if(c.z<treats::Floor+treats::Radius) {
            c.z=treats::Floor+treats::Radius; const double fell=-c.vz;
            c.vz=fell>.8?fell*.36:0.; const double slow=fell>.8?.65:std::max(0.,1.-3.*dt); c.vx*=slow; c.vy*=slow; c.spin*=slow;
            // It ends up lying on its side.
            if(c.vz==0.) { const double flat=(std::floor(c.tip/3.14159265358979)+.5)*3.14159265358979; c.tip+=(flat-c.tip)*std::min(1.,8.*dt); if(std::hypot(c.vx,c.vy)<.05 && std::abs(flat-c.tip)<.01) c.vx=c.vy=c.vz=c.spin=0.; }
        }
    }
    if(again>0.) { again-=dt; if(again<=0.) Stack(); return; }
    if(Standing()==0 && !flies) {
        // All of them! The bear is for him.
        ++wins; bears=std::min(BearsAll,bears+1); shade=bears-1; holds=Teddy; left=1.; again=4.;
        g.sound=Cue::Star;
        return;
    }
    // He walked away from a heap that was half done: it is put right for the next one.
    rest=Near(g)==Throwing || moves?0.:rest+dt;
    if(rest>12. && Standing()<CanCount) Stack();
}
}
