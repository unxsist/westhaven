#include "IslandSolid.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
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
// Of three play gardens these measured walls stay: found by laying them one at a time, the largest first, and walking the whole garden after each (Tests/Hof.cpp). Middle and foot of each;
// one that is not found (measured again, another model) simply is not there: then he walks through a tail, but never into a corner he cannot leave.
struct FStay { const char* id; float x,y,low; };
const FStay Stays[]={/*BEGIN*/
    {"HofDraak",4.78f,-5.62f,-2.60f},{"HofDraak",-2.40f,-15.65f,2.77f},{"HofDraak",-4.93f,-20.65f,2.77f},{"HofDraak",-1.15f,-19.40f,-2.60f},{"HofDraak",-0.75f,-15.55f,3.95f},{"HofDraak",-1.40f,-15.75f,2.77f},
    {"HofDraak",6.05f,-16.50f,-2.60f},{"HofDraak",-3.38f,-2.41f,2.77f},{"HofDraak",5.90f,-18.10f,-2.60f},{"HofDraak",3.88f,-5.28f,-2.60f},{"HofDraak",-8.95f,-11.10f,1.24f},{"HofDraak",6.45f,-16.06f,-2.60f},
    {"HofDraak",4.35f,-12.90f,-2.60f},{"HofDraak",-8.82f,-14.04f,-2.60f},{"HofDraak",-8.50f,-15.20f,-2.60f},{"HofDraak",1.80f,-9.95f,2.77f},{"HofDraak",-4.00f,-19.60f,-2.60f},{"HofDraak",9.90f,-14.50f,-2.60f},
    {"HofDraak",4.60f,-8.60f,-2.60f},{"HofDraak",-3.40f,-2.40f,-2.60f},{"HofDraak",7.15f,-8.00f,-2.60f},{"HofDraak",4.55f,-12.55f,-2.60f},{"HofSlak",-6.10f,-6.80f,-2.60f},{"HofSlak",4.40f,-4.10f,-2.60f},
    {"HofSlak",-6.55f,-5.10f,-2.60f},{"HofSlak",-4.95f,-5.25f,-2.60f},{"HofSlak",-3.95f,-6.80f,1.47f},{"HofSlak",-2.12f,-9.12f,-2.60f},{"HofSlak",-6.53f,-6.12f,-2.60f},{"HofSlak",3.65f,-9.40f,-2.60f},
    {"HofSlak",4.20f,-3.30f,-2.60f},{"HofSlak",-5.45f,-5.10f,-2.60f},{"HofSlak",-4.45f,-5.25f,-2.60f},{"HofSlak",-6.97f,-4.62f,-2.60f},{"HofSlak",-6.75f,-5.95f,-2.60f},{"HofSlak",0.10f,-8.15f,1.04f},
    {"HofSlak",2.15f,-8.15f,0.79f},{"HofSlak",6.90f,-11.90f,-2.60f},{"HofSlak",-2.80f,-11.50f,-2.60f},{"HofSlak",-2.60f,-2.00f,-2.60f},{"HofWalvis",-4.05f,-8.75f,-2.60f},{"HofWalvis",4.54f,-8.51f,-2.60f},
    {"HofWalvis",-2.06f,-18.90f,0.44f},{"HofWalvis",1.70f,-14.20f,-2.60f},{"HofWalvis",-1.67f,-14.70f,-2.60f},{"HofWalvis",-7.10f,-5.00f,-2.60f},{"HofWalvis",-3.05f,-10.95f,-2.60f},{"HofWalvis",-5.10f,-9.10f,-2.60f},
    {"HofWalvis",-5.60f,-5.80f,-2.60f},{"HofWalvis",2.52f,-12.99f,-2.60f},{"HofWalvis",0.75f,-14.10f,0.39f},{"HofWalvis",-2.65f,-19.95f,0.97f},{"HofWalvis",3.10f,-6.05f,-2.60f},{"HofWalvis",3.15f,-6.95f,-2.60f},
    {"HofWalvis",5.57f,-9.34f,-2.60f},{"HofWalvis",5.57f,-9.34f,-2.60f},{"HofWalvis",-2.70f,-11.30f,-2.60f},{"HofWalvis",-2.41f,-18.21f,-2.60f},{"HofWalvis",-5.65f,-9.30f,-2.60f},{"HofWalvis",-5.20f,-6.45f,1.13f},
    {"HofWalvis",4.45f,-18.95f,1.64f},{"HofWalvis",-1.70f,-14.00f,-2.60f},{"HofWalvis",-2.20f,-14.90f,-2.60f},{"HofWalvis",-2.65f,-19.45f,0.90f},{"HofWalvis",-3.75f,-7.65f,-2.60f},{"HofWalvis",7.55f,-12.50f,0.77f},
    {"HofWalvis",-2.15f,-16.80f,-2.60f},{"HofWalvis",5.20f,-9.65f,-2.60f},{"HofWalvis",-4.95f,-8.25f,-2.60f},{"HofWalvis",-5.90f,-9.50f,-2.60f},{"HofWalvis",2.65f,-18.85f,-2.60f},{"HofWalvis",-5.35f,-5.10f,-2.60f},
    {"HofWalvis",-1.80f,-14.35f,-2.60f},{"HofWalvis",-5.25f,-4.85f,-2.60f},{"HofWalvis",6.15f,-11.95f,0.89f},{"HofWalvis",-8.40f,-15.40f,-2.60f},{"HofWalvis",3.00f,-20.90f,-2.60f},{"HofWalvis",3.70f,-18.90f,-2.60f},
    {"HofWalvis",-4.20f,-2.90f,-2.60f},{"HofWalvis",4.40f,-2.90f,-2.60f},{"HofWalvis",-7.45f,-5.15f,0.71f},{"HofWalvis",5.85f,-9.75f,-2.60f},{"HofWalvis",-7.45f,-5.85f,-2.60f},/*END*/
};
bool Stay(const char* id,const Cut& c) { for(const FStay& s:Stays) if(!std::strcmp(s.id,id) && std::abs(s.x-c.x)<.03f && std::abs(s.y-c.y)<.03f && std::abs(s.low-c.low)<.03f) return true; return false; }
}
void OwnPlan(const std::string& mesh,std::vector<Cut>& cuts)
{
    if(mesh.compare(0,8,"SM_Gevel")) return;
    for(const gevel::FShape& s:gevel::Shapes) if(Same(s.Id,mesh.c_str()+8) && s.NumBoxes>0) {
        // Where the small ones together make a corner he does not walk out of (three gardens, which keep the list above; a house of peat, the barges), and the house with the porch that changed after it was measured: those keep to their own plan.
        for(const char* garden:{"HofDraak","HofSlak","HofWalvis"}) if(Begins(s.Id,garden)) { cuts.erase(std::remove_if(cuts.begin(),cuts.end(),[&](const Cut& c) { return !Stay(garden,c); }),cuts.end()); return; }
        for(const char* only:{"Turf1","Schuit","Huis2"}) if(Begins(s.Id,only)) { cuts.clear(); return; }
        // The house itself, and whatever would stand in one of its ways.
        cuts.erase(std::remove_if(cuts.begin(),cuts.end(),[&](const Cut& c) { return (c.high-c.low>2.2f && std::max(c.halfX,c.halfY)>1.25f) || Closes(c,s); }),cuts.end());
        return;
    }
}
}
