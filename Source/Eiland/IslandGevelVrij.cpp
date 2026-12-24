#include "IslandSolid.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#ifndef TEXT
#define TCHAR char
#define TEXT(x) x
#endif
#include "IslandGevelVorm.inl"

// What the measured walls of my buildings (IslandCuts.inl, Tools/Cuts.cpp) may not close. Tools/Cuts.cpp makes a whole house one block, and its portico with the steps
// another: right for a house he only walks round, but in fifty of these he walks into the hall, on more than a hundred somebody opens the door, and he climbs their
// stairs, rides their lifts and stands on their landings. Their own plan (IslandGevelVorm.inl, walked from corner to corner by Tests/Gevel.cpp) already has every wall
// and every stair; what the measured ones add to it is the small things: a bench, a counter, a flower box, the tail of the dragon.
namespace island
{
namespace
{
template<class Letter> bool Same(const Letter* a,const char* b) { for(;*a && *b;++a,++b) if(*a!=Letter(*b)) return false; return !*a && !*b; }
template<class Letter> bool Begins(const Letter* a,const char* b) { for(;*b;++a,++b) if(*a!=Letter(*b)) return false; return true; }
// Is this place, from his knees to his crown and .3 round him, inside the block?
bool Holds(const Cut& c,double x,double y,double z)
{
    if(c.high<z+.3 || c.low>z+1.55) return false;
    const double n=std::cos(double(c.turn)),s=std::sin(double(c.turn)),dx=x-c.x,dy=y-c.y;
    return std::abs(dx*n+dy*s)<c.halfX+.3 && std::abs(-dx*s+dy*n)<c.halfY+.3;
}
bool Closes(const Cut& c,const gevel::FShape& s)
{
    // A doorway: from its threshold to where he stands and rings, and where whoever lives there comes out to him; also down the steps before it.
    const auto way=[&](double x,double y,double z,double yaw,double half,double from,double to,bool down) {
        const double n=std::cos(yaw),e=std::sin(yaw); const int wide=std::max(1,int(std::ceil(half/.4)));
        for(double v=from;v<=to+1e-6;v+=.3) for(int k=-wide;k<=wide;k++) { const double u=half*k/wide,X=x+u*n-v*e,Y=y+u*e+v*n;
            if(Holds(c,X,Y,z) || (down && v>.1 && Holds(c,X,Y,z-std::min(1.8,v*.55)))) return true; }
        return false; };
    for(int k=0;k<s.NumBells;k++) { const auto& b=s.Bells[k]; if(way(b.X,b.Y,b.Z,b.Yaw,std::max(.05,b.Wide*.5-.3),0.,1.8,false)) return true; }
    for(int k=0;k<s.NumHalls;k++) { const auto& h=s.Halls[k]; if(way(h.X,h.Y,h.Z,h.Yaw,std::max(.05,h.Wide*.5-.65),-(h.Deep-.65),0.,false) || way(h.X,h.Y,h.Z,h.Yaw,std::max(.05,h.Door*.5-.3),0.,3.,true)) return true; }
    for(int k=0;k<s.NumDoors;k++) { const auto& d=s.Doors[k]; if(way(d.X,d.Y,0.,d.Yaw,std::max(.05,std::min(1.6,d.Wide*.5)-.3),0.,Begins(s.Id,"Hof")?3.6:.9,true)) return true; }
    // A lift with its landing, and the whole of a slide.
    for(int k=0;k<s.NumSpots;k++) { const auto& p=s.Spots[k];
        const bool top=Same(p.Id,"LiftBoven"),lift=top || Same(p.Id,"Lift"),slide=Begins(p.Id,"Glij"); if(!lift && !slide) continue;
        const double r=top?1.1:lift?.7:0.; for(double x:{-r,0.,r}) for(double y:{-r,0.,r}) if(Holds(c,p.X+x,p.Y+y,p.Z)) return true; }
    // Whatever he climbs: treads, the back of an animal, a landing, the edge of a flower box. Not a whole terrace: there a tub may stay a tub.
    for(int k=0;k<s.NumBoxes;k++) { const auto& b=s.Boxes[k]; const double x=b.X1-b.X0,y=b.Y1-b.Y0; if((!b.bDeck && b.Top>6.) || b.Top<.12 || std::min(x,y)>2.6 || std::max(x,y)<.3) continue;
        if(c.high<b.Top+.3 || c.low>b.Top+1.55) continue;
        const double u=std::max(0.,x*.5-.2),v=std::max(0.,y*.5-.2); const int n=1+int(u/.3),m=1+int(v/.3);
        for(int i=-n;i<=n;i++) for(int j=-m;j<=m;j++) if(Holds(c,(b.X0+b.X1)*.5+u*i/n,(b.Y0+b.Y1)*.5+v*j/m,b.Top)) return true; }
    return false;
}
}
void OwnPlan(const std::string& mesh,std::vector<Cut>& cuts)
{
    if(mesh.compare(0,8,"SM_Gevel")) return;
    for(const gevel::FShape& s:gevel::Shapes) if(Same(s.Id,mesh.c_str()+8) && s.NumBoxes>0) {
        // Where the small ones together make a corner he does not walk out of (three gardens, a house of peat, the barges), and the house with the porch that changed after it was measured: those keep to their own plan.
        for(const char* only:{"HofDraak","HofSlak","HofWalvis","Turf1","Schuit","Huis2"}) if(Begins(s.Id,only)) { cuts.clear(); return; }
        // The house itself, and whatever would stand in one of its ways.
        cuts.erase(std::remove_if(cuts.begin(),cuts.end(),[&](const Cut& c) { return (c.high-c.low>2.2f && std::max(c.halfX,c.halfY)>1.25f) || Closes(c,s); }),cuts.end());
        return;
    }
}
}
