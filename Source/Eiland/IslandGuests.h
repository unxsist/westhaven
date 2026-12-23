// A second, a third and a fourth one in every ride: where they sit and what they hold on to. No engine in it (Tests/Zit.cpp counts it,
// rit/twee.py draws it). Asked for by AIslandPilot::GuestOf and GuestAt, for whoever plays along (IslandSamenShow.cpp) and for first person.
#pragma once
#include <cmath>
#include <cstring>

enum class EGuest : unsigned char
{
    Sits,          // on a chair or a bench
    Behind,        // astride behind whoever drives, both arms round his waist
    Stands,        // on a deck
    Perch          // up on something that is no chair, his legs hanging down
};
struct FGuestPlace
{
    const char* Id; int Place;                 // 1 = beside or behind whoever drives, 2 and 3 = the back seat
    double X,Y,Z,Back; EGuest How;             // ahead, right, up in metres in the frame of the ride (under his hips, or under his feet), degrees he leans back
    double Fx=0.,Fy=0.,Fz=0.,Out=0.;           // the ball of his left foot: ahead, half the distance between his feet, up; nothing = as his movement has them. Out: his knees apart
    double Hx=0.,Hy=0.,Hz=0.;                  // Behind: what he holds instead of a waist: ahead, half the distance between his hands, up
    double Yaw=0.;                             // on a bench along the side: degrees he is turned to the right
};
constexpr FGuestPlace SatAside(FGuestPlace P,double Yaw) { P.Yaw=Yaw; return P; }
// Measured in the models themselves (rit/gast.py, rit/kaal.py of round six). Whoever is not in it has the chair beside the driver.
static constexpr FGuestPlace GuestPlaces[]={
#include "IslandGuests.inl"
};
// How big somebody can be in a ride without his hair going through the roof: his father is 1.28 times as big as the boy, but not in everything.
struct FHeadroom { const char* Id; double Room; };
static constexpr FHeadroom GuestRoofs[]={
#include "IslandRoof.inl"
};
inline double BigIn(const char* Id,double Wants)
{
    if(Wants<=1.) return Wants;
    if(Id) for(const auto& R:GuestRoofs) if(!std::strcmp(R.Id,Id)) { const double Most=1.+(R.Room>0.?R.Room:0.)*1.9; return Wants<Most?Wants:Most; }
    return Wants;
}
// Whoever sits in the traffic (IslandInzit.cpp): the top of his head above the hips of his chair for somebody of size 1 (seatdrive in Tools/hero/more.py,
// measured with tmp/kop.py: man, woman, child), and how big he may be so that it stays two centimetres under the roof. `Down`: how deep he sits in the cushion.
static constexpr double RiderTop[3]={.965,.92,.785};
inline double RoofOver(const char* Id) { if(Id) for(const auto& R:GuestRoofs) if(!std::strcmp(R.Id,Id)) return .79+R.Room; return 9.; }
inline double RiderFits(const char* Id,const char* Body,int Rig,double Down,double Wants)
{
    const double Roof=RoofOver(Id)<9.?RoofOver(Id):RoofOver(Body), Most=(Roof+Down-.02)/RiderTop[Rig]; return Wants<Most?Wants:Most;
}
// Behind a broad back he sits further back, and so does a big one behind a little one: metres.
inline double GuestShoves(EGuest How,double Big,double DriverBig) { return How==EGuest::Behind?(DriverBig-1.)*.24+(Big-1.)*.06:0.; }
// One of them, as AIslandPilot::GuestOf gives it: where he sits, and who drives what. Big, DriverBig: how big they are (BigIn), 1 = as the boy.
struct FGuestSpot { FGuestPlace At{}; double Driver[4]={}; bool bDriverStands=false; const char *Ride=nullptr,*Body=nullptr; double Big=1.,DriverBig=1.; bool bUp() const { return At.How==EGuest::Stands; } double Ahead() const { return At.X-GuestShoves(At.How,Big,DriverBig); } };
// Driver: his own seat, as SeatIn gives it (ahead, right, up, degrees back). False = there is no room for one more.
inline bool GuestPlaceOf(const char* Id,const char* Body,const double* Driver,bool bStands,int Place,FGuestPlace& Out)
{
    for(const char* Name:{Id,Body}) if(Name) for(const auto& P:GuestPlaces) if(P.Place==Place && !std::strcmp(P.Id,Name)) { Out=P; return true; }
    if(Place!=1 || !Driver || std::fabs(Driver[1])<.24) return false;
    Out={Id,1,Driver[0],-Driver[1],Driver[2],Driver[3],bStands?EGuest::Stands:EGuest::Sits}; return true;
}
