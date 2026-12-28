// The light hand for his feet: round what he walks up against, and up a low step. See IslandHulp.h; called from the walking in IslandSim.cpp.
#include "IslandSim.h"
#include "IslandHulp.h"
#include "IslandRail.h"
#include <algorithm>
#include <cmath>

namespace island::handje
{
namespace
{
constexpr double Patience=.45;             // seconds without getting on before it looks for a way round
constexpr double Presses=.18;              // and before he hops
constexpr double Walks=.55,Hops=.95;       // metres he walks up by himself, and that he hops
constexpr double Body=.28;
constexpr double Beyond=1.3;               // so far past where he stood the way round ends, metres
constexpr double Aside=2.4;               // no further aside than this: he is helped past a thing, and not sent for a walk
constexpr double Longest=5.;               // and longer than this it never is
constexpr int Quick=40;                    // places it looks at in one picture: a few pictures, and no hitch
}

void Voet::Step(Game& g,Control& c,double dt)
{
    const Pose& p=g.fleet[Foot];
    const double go=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.),steer=std::clamp(c.steer,-1.,1.),press=std::hypot(go,steer);
    // Hands off, small as a mouse, in the water, or in a lift (or whatever else carries him): nothing of this.
    if(press<.5 || g.klein.on || g.wade>.4 || g.riding>=0 || g.Hauled()) { ax=p.x; ay=p.y; held=0.; state=0; leg=0; return; }
    const double means=c.viewYaw+std::atan2(steer,go);
    if(leg>0) {
        // On the way round, as long as he keeps the stick about where it was.
        walks+=dt;
        const double turned=std::abs(Wrap(std::atan2(steer,go)-std::atan2(sy,sx)));
        if(turned>.6 || std::abs(Wrap(means-wish))>1.4 || c.use || c.jump || walks>4.) { leg=0; ax=p.x; ay=p.y; held=0.; state=turned>.6?0:2; return; }
        const auto& to=way[leg]; const double far=std::hypot(to[0]-p.x,to[1]-p.y);
        if(far<near_-.02) { near_=far; since=0.; } else since+=dt;
        if(far<.14) { if(++leg>=way.size()) { leg=0; ax=p.x; ay=p.y; held=0.; state=0; return; } near_=1.e9; since=0.; }
        else if(since>.35) { leg=0; ax=p.x; ay=p.y; held=0.; state=2; return; }                     // it is not free after all
        const auto& on=way[leg]; const double left=std::hypot(on[0]-p.x,on[1]-p.y);
        c.viewYaw=std::atan2(on[1]-p.y,on[0]-p.x); c.go=leg+1<way.size() || left>.5?press:std::max(.5,press*.8); c.brake=c.steer=0.;
        return;
    }
    if(std::hypot(p.x-ax,p.y-ay)>.12) { if(state!=2 || std::hypot(p.x-ax,p.y-ay)>.35) { ax=p.x; ay=p.y; state=0; } held=0.; }
    else held+=dt;
    if(state==2) { if(std::abs(Wrap(means-wish))>.5) { state=0; held=0.; } return; }
    if(held<Patience || g.wens.hulp==speler::Groot) { state=0; return; }          // Groot: no light hand, he finds the way himself
    if(state==0) {
        state=1; wish=means; sx=go; sy=steer; next=0; found.clear(); seen.fill(false); seen[size_t(Half*Side+Half)]=true;
        found.push_back({float(p.x),float(p.y),float(p.z),0.f,-1,0,0});
    }
    Look(g);
}

// Outwards from his feet over little squares, the nearest first, each step as he would take it himself.
void Voet::Look(Game& g)
{
    const double cs=std::cos(wish),sn=std::sin(wish);
    // Not in under a railway or a low roof: there the land rises until he is stuck between the two.
    const auto low=[&](double x,double y,double z) { return g.Floor(x,y,z+1.7)>z+Walks; };
    const bool under=low(found[0].x,found[0].y,found[0].z);
    // And not into a river or a lake, wherever it lies: what keeps him out of it is there for that.
    const auto deep=[&](double x,double y,double z) { return g.Water(x,y,z+.1)>z+.3; };
    const bool wet=deep(found[0].x,found[0].y,found[0].z);
    for(int n=0;n<Quick && next<found.size();n++,next++) {
        const Node at=found[next]; const Pose from{at.x,at.y,at.z,0.};
        const double on=(at.x-found[0].x)*cs+(at.y-found[0].y)*sn;
        const auto free=[&](double x,double y,double& z) {
            z=g.Floor(x,y,at.z); if(z>at.z+Walks || z<at.z-.5 || (z<-.1 && z<at.z-.05) || (!under && low(x,y,z)) || (!wet && deep(x,y,z))) return false;
            return !g.Hits(from,x,y,z,Body+.02,true);
        };
        if(on>=Beyond) {
            // Past it, and he can go on from here?
            double z=0.; bool clear=true; for(double a:{.3,.6}) clear&=free(at.x+a*cs,at.y+a*sn,z);
            // And not round the end of a railing to the edge it stands there for.
            for(double a:{.6,1.,1.4}) clear&=g.Floor(at.x+a*cs,at.y+a*sn,at.z)>at.z-1.;
            if(!clear) continue;
            std::vector<std::array<double,3>> all; for(int k=int(next);k>=0;k=found[size_t(k)].up) all.push_back({found[size_t(k)].x,found[size_t(k)].y,found[size_t(k)].z}); std::reverse(all.begin(),all.end());
            // Straight wherever that is free: he does not walk in little squares.
            way.clear(); way.push_back({all[0][0],all[0][1]}); size_t i=0;
            while(i+1<all.size()) {
                size_t j=i+1;
                for(size_t k=i+2;k<all.size();k++) {
                    const double dx=all[k][0]-all[i][0],dy=all[k][1]-all[i][1],L=std::hypot(dx,dy); Pose was{all[i][0],all[i][1],all[i][2],0.}; bool ok=true;
                    for(double s=.12;s<=L && ok;s+=.12) { const double x=all[i][0]+dx*s/L,y=all[i][1]+dy*s/L,f=g.Floor(x,y,was.z); ok=f<=was.z+Walks && f>=was.z-.5 && !g.Hits(was,x,y,f,Body+.02,true); was.x=x; was.y=y; was.z=f; }
                    if(!ok) break;
                    j=k;
                }
                way.push_back({all[j][0],all[j][1]}); i=j;
            }
            leg=1; walks=since=0.; near_=1.e9; return;
        }
        for(int k=0;k<8;k++) {
            const int a=at.a+(k==0 || k==4 || k==5)-(k==1 || k==6 || k==7),b=at.b+(k==2 || k==4 || k==6)-(k==3 || k==5 || k==7);
            if(std::abs(a)>Half || std::abs(b)>Half) continue;
            if(std::abs(b)*Cell>Aside) continue;
            const size_t i=size_t((b+Half)*Side+a+Half); if(seen[i]) continue;
            const double cost=at.cost+(k<4?Cell:Cell*1.4142); if(cost>Longest) continue;
            const double x=found[0].x+(a*cs-b*sn)*Cell,y=found[0].y+(a*sn+b*cs)*Cell; double z=0.;
            if(!free(x,y,z)) continue;
            seen[i]=true; found.push_back({float(x),float(y),float(z),float(cost),short(next),(signed char)a,(signed char)b});
        }
    }
    if(next>=found.size()) state=2;                 // no way round here: he stands, as anybody would
}

bool Voet::Hop(Game& g,const Pose& from,double dx,double dy)
{
    if(held<Presses || leg>0 || g.time<rest || g.airborne || g.wade>.3 || g.klein.on || g.riding>=0 || g.Hauled()) return false;
    // Stuck in under the railway: its bed counts as the ground here from 1.6 m below it, and every way is too high a step. Then he is on top of it.
    if(const double f=RailFloor(from.x,from.y,from.z,Surface(from.x,from.y));f>from.z+Walks && f<from.z+2. && !g.Obstructed(from.x,from.y,f+.05,Body)) { Pose& p=g.fleet[Foot]; p=from; p.z=f; p.vz=0.; held=0.; return true; }
    if(g.wens.hulp==speler::Groot) return false;
    // Room to stand there: the same height from its edge until well past it. A slope of rock goes on rising, and a wall or a rail is over at once.
    double top=0.;
    for(double ahead:{.5,.75,1.}) {
        const double x=from.x+dx*ahead,y=from.y+dy*ahead,f=g.Floor(x,y,from.z+Hops-.6);
        if(f<=from.z+Walks-.02 || f>from.z+Hops || (top!=0. && std::abs(f-top)>.12) || g.Obstructed(x,y,f+.05,Body)) return false;
        top=f;
    }
    if(g.Obstructed(from.x,from.y,top+.05,Body)) return false;             // and nothing over his head
    // Three times in vain at one spot, and he lets it be for a while.
    tries=std::hypot(from.x-hx,from.y-hy)<1. && std::abs(from.z-hz)<.2?tries+1:1; hx=from.x; hy=from.y; hz=from.z;
    rest=g.time+(tries>=3?6.:.9); if(tries>=3) tries=0;
    Pose& p=g.fleet[Foot];
    p=from; p.speed=std::max(1.6,p.speed); p.vz=std::sqrt(32.*(top-from.z+.14)); g.airborne=true; held=0.;
    return true;
}
}
