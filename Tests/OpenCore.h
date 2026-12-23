// Which walls of the builder (IslandSolid.cpp, the ones measured from the drawn models) lie over a place where somebody could stand by the plan of its owner:
// a floor or a stair he laid, or a room with his walls round it. Asked in the world as the owners made it, without any of those walls.
// Used by Tests/Open.cpp, on Tests/World.txt, and by whoever looks at a dump.
#pragma once
#include "IslandSim.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <vector>
namespace island::open
{
// The world without them: the walls that are not `firm`. (They keep their number: a loose thing points at its wall.)
inline std::unique_ptr<Game> Owners(const Game& g)
{
    auto own=std::make_unique<Game>(); own->walls=g.walls; own->stairs=g.stairs; own->base=g.base; own->fleet=g.fleet;
    for(Block& b:own->walls) if(b.firm) { b.halfX=b.halfY=.01; b.top=-90.; b.low=-91.; b.deck=false; }
    for(const Frail& f:g.crash.frails) own->crash.AddFrail(f.kind,f.x,f.y,f.z,f.high,f.wide,f.halfX,f.halfY,f.wall);
    own->crash.Walls(own->walls); return own;
}
inline bool Free(const Game& g,double x,double y,double z,double r=.28) { return !g.Obstructed(x,y,z+.02,r); }
// Everywhere he can come on foot in a square of the world: up steps and stairs, down as far as it goes, in from the land and the roads on its edge.
struct Field {
    struct Place { double z; bool open,here; };
    int n; double x0,y0,cell; std::vector<std::vector<Place>> at;
    Field(const Game& g,double x,double y,double wide,double step,double r):n(int(wide/step)),x0(x),y0(y),cell(step),at(size_t(n)*size_t(n))
    {
        std::vector<std::array<int,2>> todo;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
            const double px=x0+(i+.5)*cell,py=y0+(j+.5)*cell,land=Surface(px,py); double from=230.; auto& all=at[size_t(j*n+i)];
            for(int k=0;k<9;k++) {
                const double f=g.Floor(px,py,from); const bool wet=f<-.6;
                if(!all.empty() && f>=all.back().z-.3) break;
                const double z=wet?-.1:f; all.push_back({z,!g.Obstructed(px,py,z+.02,r) && !g.crash.Post(Pose{px+50.,py,z},px,py,z+.02,r),false});
                if(all.back().open && z<=land+.3 && (i==0 || j==0 || i==n-1 || j==n-1)) { all.back().here=true; todo.push_back({j*n+i,k}); }
                if(wet || z<=land+.02) break;
                from=f-1.2;
            }
        }
        for(size_t t=0;t<todo.size();t++) {
            const int c=todo[t][0],i=c%n,j=c/n; const double z=at[size_t(c)][size_t(todo[t][1])].z;
            for(int d=0;d<4;d++) {
                const int a=i+(d==0)-(d==1),b=j+(d==2)-(d==3); if(a<0 || b<0 || a>=n || b>=n) continue;
                auto& there=at[size_t(b*n+a)];
                for(size_t k=0;k<there.size();k++) if(there[k].z<=z+(z<0.?1.1:.56)) { if(there[k].open && !there[k].here) { there[k].here=true; todo.push_back({b*n+a,int(k)}); } break; }
            }
        }
    }
    bool Here(double x,double y,double z) const
    {
        const int i=int((x-x0)/cell),j=int((y-y0)/cell);
        for(int b=std::max(0,j-1);b<=std::min(n-1,j+1);b++) for(int a=std::max(0,i-1);a<=std::min(n-1,i+1);a++) for(const Place& p:at[size_t(b*n+a)]) if(p.here && std::abs(p.z-z)<.45) return true;
        return false;
    }
};
struct Shut {
    double area=0.;                  // square metres in it where he could stand
    double laid=0.;                  // of those: on a floor or a stair somebody put there, not on the land or a road
    double most=0.,floor=0.;         // the largest of its storeys, and how high that lies
    double x=0.,y=0.;                // a place there
    double part=0.;                  // how much of the whole that is, 0 to 1
    double ring=0.;                  // how much of its edge the owner had closed himself, 0 to 1
};
inline Shut Look(const Game& own,const Block& b)
{
    Shut s; if(b.top<-.3) return s;
    const int nx=std::clamp(int(std::ceil(b.halfX*4.)),1,60),ny=std::clamp(int(std::ceil(b.halfY*4.)),1,60); const double cell=4.*b.halfX*b.halfY/(nx*ny);
    std::map<int,std::array<double,5>> storeys;
    for(int i=0;i<nx;i++) for(int j=0;j<ny;j++) {
        double x,y; b.Out(b.halfX*((2.*i+1.)/nx-1.),b.halfY*((2.*j+1.)/ny-1.),x,y); const double land=Surface(x,y); double from=b.top-.45;
        for(int k=0;k<9;k++) {
            const double f=own.Floor(x,y,from-.6); if(f<-.6 || f<b.low-1.5 || f>b.top-.3) break;      // (Floor looks .6 above the height it is asked for)
            if(Free(own,x,y,f)) { const bool made=f>land+.04; s.area+=cell; s.laid+=made?cell:0.; auto& t=storeys[int(std::floor(f/1.5))]; t[0]+=cell; t[1]+=f*cell; if(t[2]==0.) { t[3]=x; t[4]=y; t[2]=1.; } }
            if(f<=land+.04) break;
            from=f-.9;
        }
    }
    for(const auto& [at,t]:storeys) if(t[0]>s.most) { s.most=t[0]; s.floor=t[1]/t[0]; s.x=t[3]; s.y=t[4]; }
    if(s.most<=0.) return s;
    s.part=s.most/(4.*b.halfX*b.halfY);
    const int ex=std::max(2,nx),ey=std::max(2,ny); int all=0,closed=0;
    const auto edge=[&](double u,double v) { double x,y; b.Out(u,v,x,y); ++all; closed+=!Free(own,x,y,s.floor,.45); };
    for(double side:{-1.,1.}) { for(int i=0;i<ex;i++) edge(b.halfX*((2.*i+1.)/ex-1.),side*b.halfY); for(int j=0;j<ey;j++) edge(side*b.halfX,b.halfY*((2.*j+1.)/ey-1.)); }
    s.ring=double(closed)/all; return s;
}
}
