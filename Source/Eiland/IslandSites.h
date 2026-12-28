#pragma once
// Where the places of the old island lie now. A site is a piece of the island of before 23 December 2026 that moved as a whole: everything on
// it keeps its place within the site, and all of it lies somewhere else and at another height. No turns: walls, stairs and doors keep their
// direction. The table stands in IslandSites.inl, and it is the only place where the numbers stand: whoever places something on a site writes
// at::strand.X(-3700.) for an old coordinate, or uses the constants of IslandSim.h (BeachX and so on), which are moved already. No engine types.
#include <span>

namespace island
{
// How big the world is. Metres from the middle, east and west, north and south. The land, the plants and the net of the ground end at Half; the sea goes on.
// Half - 896 has to be a multiple of 384 (IslandWorld.cpp: LandNX), and Half a multiple of 128 (IslandShape.cpp: the net).
namespace world
{
constexpr double HalfX=6656., HalfY=5120.;
constexpr double Far=7200.;                   // whatever is looked up by place (walls, water, roads, rails) reaches this far to all sides
constexpr double TurnX=7100., TurnY=5560.;    // here he is turned round
}
struct Waypoint;
struct Site
{
    const char* name;
    double x,y,hx,hy,round;        // on the old island: the middle, half its size, and how round its corners are
    double nx,ny,lift;             // where the middle lies now, and how much higher
    double soft,wide;              // over how many metres its own ground goes over into the land, and how far around it the land leans towards it
    double z;                      // how high the ground at its edge lies (with the lift), for the land around
};
inline constexpr Site SiteTable[]={
#include "IslandSites.inl"
};
constexpr std::span<const Site> Sites() { return SiteTable; }
const Site* SiteOld(double x,double y);                    // the site an old coordinate belongs to, or none
const Site* SiteAt(double x,double y,double more=0.);      // the site that lies here now, or none; more: so many metres round it as well
// Where something of the old island lies now. What belonged to no site stays where it was.
Waypoint New(double x,double y,double z=0.);
// What the old coordinate of a place is. In open country the answer is far away from everything, so that no old rule holds there.
Waypoint Old(double x,double y,double z=0.);

// The same shifts for the compiler: one name for each site that moved.
namespace at
{
struct Shift
{
    double x,y,z;
    constexpr double X(double old) const { return old+x; }
    constexpr double Y(double old) const { return old+y; }
    constexpr double Z(double old) const { return old+z; }
};
consteval bool Same(const char* a,const char* b) { while(*a && *a==*b) { ++a; ++b; } return *a==*b; }
consteval Shift Of(const char* name)
{
    for(const Site& s:SiteTable) if(Same(s.name,name)) return {s.nx-s.x,s.ny-s.y,s.lift};
    throw "no such site in IslandSites.inl";
}
inline constexpr Shift boerderij=Of("boerderij"),racebaan=Of("racebaan"),strand=Of("strand"),dorp=Of("dorp"),raketbasis=Of("raketbasis"),
    goudstad=Of("goudstad"),winterdorp=Of("winterdorp"),top=Of("top"),meerhaven=Of("meerhaven"),meereiland1=Of("meereiland1"),
    meereiland2=Of("meereiland2"),lagunehaven=Of("lagunehaven"),laguneeiland1=Of("laguneeiland1"),laguneeiland2=Of("laguneeiland2"),
    kartbaan=Of("kartbaan"),vulkaan=Of("vulkaan"),vulkaanstrand=Of("vulkaanstrand"),kasteel=Of("kasteel"),waterval=Of("waterval"),dinoeiland=Of("dinoeiland"),
    schateiland=Of("schateiland"),booreiland=Of("booreiland"),
    stadion=Of("stadion"),stuntpark=Of("stuntpark"),kermis=Of("kermis"),vliegveld=Of("vliegveld"),zandbak=Of("zandbak");      // the middle, since 27 December
// Short names for these four, whose files are full of old coordinates (Tools/land/verzet.py writes them): S the stadium, P the stunt park, K the fair, V the airfield.
constexpr double SX(double x) { return stadion.X(x); }   constexpr double SY(double y) { return stadion.Y(y); }
constexpr double PX(double x) { return stuntpark.X(x); } constexpr double PY(double y) { return stuntpark.Y(y); }
constexpr double KX(double x) { return kermis.X(x); }    constexpr double KY(double y) { return kermis.Y(y); }
constexpr double VX(double x) { return vliegveld.X(x); } constexpr double VY(double y) { return vliegveld.Y(y); }
// The old ship on the bottom of the bay that Flip swims to. It lay where the fair island is now; the story (IslandStory.cpp) and the drawn ship (IslandTale.inl) both ask here.
inline constexpr double WrakX=-360., WrakY=1400.;
}
}
