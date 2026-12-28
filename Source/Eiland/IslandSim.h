#pragma once

// The simulation is independent of the renderer. Positions are metres, angles radians.
#include "IslandSpeler.h"
#include "IslandHulp.h"
#include "IslandHockey.h"
#include "IslandReis.h"
#include "IslandDek.h"
#include "IslandGolf.h"
#include "IslandToneel.h"
#include "IslandLekker.h"
#include "IslandSpeel.h"
#include "IslandDrijf.h"
#include "IslandKussen.h"
#include "IslandStoep.h"
#include "IslandSlaap.h"
#include "IslandPan.h"
#include "IslandKast.h"
#include "IslandHeld.h"
#include "IslandSpeelkamer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <vector>
#include "IslandBody.h"
#include "IslandBuild.h"
#include "IslandChassis.h"
#include "IslandPotlood.h"
#include "IslandBlok.h"
#include "IslandSites.h"
#include "IslandCityPlaces.h"

namespace island
{
constexpr double Ground = 3.0;
constexpr double PitchX = at::stadion.X(761.), PitchY = at::stadion.Y(0.);              // the middle of the pitch
constexpr double JumpStart = at::vliegveld.X(-445.), JumpEnd = at::vliegveld.X(-418.), JumpRise = 10.8, JumpY = at::vliegveld.Y(0.);      // the big jump, on the line of the runway
constexpr double PierX = -404.0;
constexpr double EastBridgeStart=898., EastBridgeEnd=1520.;

// Every ride belongs to one family. The family decides the controls and physics.
enum class Kind : uint8_t { Walk, Car, Plane, Boat, Heli };
constexpr int ParkedCount=146;
// The big airliner stands on its own apron north of the second strip.
constexpr double JumboX=at::vliegveld.X(562.), JumboY=at::vliegveld.Y(56.);
// The fire engine waits in the yard of its station, south of the first road.
constexpr double StationX=at::vliegveld.X(-482.), StationY=at::vliegveld.Y(-28.);
// The ambulance bay of the hospital in the east city.
constexpr double HospitalX=wijk::Place("ziekenhuis").x, HospitalY=wijk::Place("ziekenhuis").y;      // the bay of the ambulance
// The fairground with the big wheel, north of the first road.
constexpr double FairX=at::kermis.X(-634.), FairY=at::kermis.Y(97.);   // clear of the road at x=-680
// The far corners of the map. Out at sea: a race circuit on its own island, a volcano,
// a treasure island, a castle in the southern bay and a platform with a helicopter deck.
// On land: a farm among the hills, a beach on the west coast and a jump from the summit.
constexpr double CircuitX=at::kartbaan.X(-3050.), CircuitY=at::kartbaan.Y(2450.);
constexpr double VolcanoX=at::vulkaan.X(3150.), VolcanoY=at::vulkaan.Y(2500.), LavaHeight=at::vulkaan.Z(93.);
constexpr double TreasureX=at::schateiland.X(-80.), TreasureY=at::schateiland.Y(3380.);
constexpr double PirateX=TreasureX+130., PirateY=TreasureY+28., PirateZ=1.1;   // the pirate ship on the treasure island
constexpr double LightX=-247., LightY=382.;                     // the lighthouse
constexpr double CastleX=at::kasteel.X(1200.), CastleY=at::kasteel.Y(2400.), CastleZ=at::kasteel.Z(6.2);     // the castle, and how high its yard lies
constexpr double RigX=at::booreiland.X(-4150.), RigY=at::booreiland.Y(-900.), RigDeck=at::booreiland.Z(27.);
constexpr double FarmX=at::boerderij.X(-1150.), FarmY=at::boerderij.Y(-470.);
constexpr double BeachX=at::strand.X(-3680.), BeachY=at::strand.Y(20.);      // the middle of its site (it was 20 m west of that): Tools/dorp/kust.py measures from here
constexpr double SummitX=at::top.X(-260.), SummitY=at::top.Y(-2400.), SummitTop=at::top.Z(470.);
// A village with a church, east of the east city. A little train runs around it.
constexpr double VillageX=at::dorp.X(3040.), VillageY=at::dorp.Y(-300.), RailX=128., RailY=104.;
// The waterfall drops from the cliff across the water from the circuit.
constexpr double FallX=at::waterval.X(-2618.), FallY=at::waterval.Y(2430.);
// Inland: an old town by the harbour, a frontier town in the red canyons, a winter village
// beside the mountain pass, a rocket base on the east coast, a container port across the
// channel and a yard full of things that go bang.
constexpr double TownX=-1060., TownY=335.;
constexpr double WestX=at::goudstad.X(1600.), WestY=at::goudstad.Y(-1700.), WestHigh=at::goudstad.Z(96.);
constexpr double WinterX=at::winterdorp.X(-520.), WinterY=at::winterdorp.Y(-1905.), WinterHigh=at::winterdorp.Z(224.);
constexpr double RocketX=at::raketbasis.X(3560.), RocketY=at::raketbasis.Y(10.);
// The launch centre round the pad: level ground from the railway to the sea.
constexpr double LaunchX=at::raketbasis.X(3500.), LaunchY=at::raketbasis.Y(15.), LaunchHalfX=200., LaunchHalfY=315.;
constexpr double PortX=1446., PortY=-385.;
constexpr double PortEdge=1402.;      // the quay wall; west of it lies deep water
constexpr double BoomX=-1346., BoomY=400.;
// His own house on the west bank of the bay. Across the water lies the biggest cruise ship in the
// world, with its bow to the north, along a quay on the east bank.
constexpr double HomeX=-715., HomeY=520., HomeZ=5.;
constexpr double LinerX=-290., LinerY=712., LinerLong=366.;
constexpr double QuayEdge=-262.;
// Fixed story vehicles first, then the garage ride that follows the player, then
// extra vehicles parked around the island for him to discover.
enum Vehicle { Foot, Rally, Aircraft, Striker, Launch, Trail, WestLakeBoat, EastLakeBoat, Rio,
               Garage, Parked, VehicleCount=Parked+ParkedCount };

struct Lake { double x,y,rx,ry,side; };
inline constexpr Lake Lakes[]={{at::meerhaven.X(-2070.),at::meerhaven.Y(-1410.),150.,391.,-1.},{at::lagunehaven.X(2210.),at::lagunehaven.Y(1360.),110.,435.,1.}};
// A ramp climbs along x from `start`, centred on `y`. A `north` ramp climbs along y
// instead: `start` is then its y and `y` its x. Floating ramps rise from the water.
struct Ramp { double start,y,dir,run,rise,half; bool north=false; double base=Ground; };
constexpr double Afloat=.13;
// A ramp at the end of one of the run-ups in the towns, over the water before it. (yaw is 0, half a turn, or a quarter to either side.)
consteval Ramp Leap(const char* name,double run,double rise,double half)
{
    const wijk::Stek s=wijk::Place(name);
    const bool back=s.yaw>3. || s.yaw< -3.,ahead=s.yaw> -.1 && s.yaw<.1,north=!back && !ahead;
    const double dir=back || s.yaw< -1.?-1.:1.;
    return {(north?s.y:s.x)-dir*run,north?s.x:s.y,dir,run,rise,half,north,s.z};
}
inline constexpr Ramp Ramps[]={
    {JumpStart,JumpY,1.,JumpEnd-JumpStart,JumpRise,10.},
    {at::stuntpark.X(-955.),at::stuntpark.Y(0.),-1.,34.,16.,7.1},
    Leap("nieuw/sprong",34.,9.,6.),              // from the edge of the plateau down to the port
    Leap("oud/sprong",22.,7.5,6.),               // over the canal, to the market
    // Stunt park north of the west road: small, medium and giant.
    {at::stuntpark.X(-1330.),at::stuntpark.Y(38.),1.,24.,7.,6.},
    {at::stuntpark.X(-1080.),at::stuntpark.Y(38.),-1.,24.,7.,6.},
    {at::stuntpark.X(-1310.),at::stuntpark.Y(62.),1.,32.,13.,7.},
    {at::stuntpark.X(-1290.),at::stuntpark.Y(88.),1.,44.,22.,8.5},
    // Floating ramps beside the three boat courses.
    {436.,PierX+15.5,1.,15.,4.4,4.6,true,Afloat},      // clear of whoever goes straight on from the berth (PierX+7)
    {at::meerhaven.Y(-1290.),Lakes[0].x+19.,-1.,15.,4.4,4.6,true,Afloat},
    {at::lagunehaven.Y(1230.),Lakes[1].x+19.,1.,15.,4.4,4.6,true,Afloat},
    // High up: the jump from the summit, and the level deck of the platform at sea.
    {SummitX+16.,SummitY,1.,54.,26.,9.,false,SummitTop},
    {RigX-32.,RigY,1.,64.,0.,23.,false,RigDeck},
    // The landing stage under the waterfall, from the beach of the circuit island.
    {FallX-82.,FallY-26.,1.,50.,0.,2.7,false,Ground},
    // Before the jump from the summit (Tools/dorp/bergtop.py): the run-in, the way up beside it, and the platform where both begin.
    {SummitX-12.,SummitY,-1.,44.,14.,6.5,false,SummitTop},
    {SummitX-12.,SummitY+18.5,-1.,44.,14.,5.,false,SummitTop},
    {SummitX-70.,SummitY+8.5,1.,14.,0.,15.5,false,SummitTop+14.},
    // On the head of the pier at the beach (Tools/dorp/kust.py, SPRONG).
    {BeachX-26.,BeachY+115.,-1.,18.,3.4,4.,false,Ground+.06}
};
// Is this in the run-up of a floating ramp, on it or right behind it? No buoy stands there.
constexpr bool RampWater(double x,double y)
{
    for(const Ramp& r:Ramps) if(r.north && r.base<=Afloat && x>r.y-r.half-.9 && x<r.y+r.half+.9 && (y-r.start)*r.dir>-45. && (y-r.start)*r.dir<r.run+12.) return true;
    return false;
}
constexpr int LandRamps=8, HighRamps=7, SummitRamp=11;      // SummitRamp: the great jump from the top of the mountain
enum Run { Free, Jump, CrossingRun, HarbourRun, NorthRun, SouthRun, RunCount };
struct Course { Run id; double x,y,dx,dy,length,width; };
inline constexpr Course Courses[]={
    {CrossingRun,905.,-90.,1.,0.,680.,11.7},             // over the great bridge; it ends before the gate of the new city, where the road begins to bend
    {HarbourRun,PierX,203.,0.,1.,500.,17.},
    {NorthRun,Lakes[0].x+7.,at::meerhaven.Y(-1105.),0.,-1.,585.,27.},
    {SouthRun,Lakes[1].x+7.,at::lagunehaven.Y(1015.),0.,1.,665.,27.}
};
enum class Cue { None, Switch, Lift, Thud, Splash, Reset, Horn, Star, Ring, Pad, Smash, Goal, Chute, Cheer, Radio, Aboard, Chime };

struct Pose
{
    double x = 0, y = 0, z = Ground, yaw = 0, pitch = 0, bank = 0;
    double speed = 0, vz = 0;
};
// A pose at one of the places in the towns.
consteval Pose Stand(const char* name) { const wijk::Stek s=wijk::Place(name); return {s.x,s.y,s.z,s.yaw}; }
consteval Pose Stand(const char* name,double dx,double dy,double yaw) { const wijk::Stek s=wijk::Place(name); return {s.x+dx,s.y+dy,Ground,yaw}; }      // a few metres from it

struct Control
{
    double go = 0, brake = 0, steer = 0, up = 0, viewYaw = 0;
    bool use = false, reset = false, jump = false, horn = false, boost = false;
    double viewPitch = 0;                 // how far he looks up: only where he floats (IslandRuimte.cpp)
    bool weather = false, clock = false;   // the two sky buttons
    bool build = false, whistle = false;   // the toy box and calling his dog
    build::Making make{};                  // what he does with the toy box while it is open: IslandBuild.h
    pen::Hand pen{};                       // and with the magic pencil: IslandPotlood.h
    int grip = 0;                         // a controller has two buttons for what is one key: 1 the ride goes first, 2 only what stands here, never a ride
    handje::By by = handje::Number;           // what gave `steer`: keys, a stick, or a number that is taken as it is (IslandHulp.h)
    blok::Handen blok{};                  // and on the island of blocks: IslandBlok.h
};

// What the thing he is busy with asks of the camera. All zero: the ordinary picture behind him.
// Set again in every step by whoever needs it; the camera decides how to get there calmly.
struct Framing {
    double range=0.;                        // metres further back than usual
    double pitch=0.;                        // radians further down
    double x=0.,y=0.,z=0.,share=0.;         // a point to keep in the picture, and how much it counts (0 to 1)
    double aside=0.;                        // radians that the lens stands beside him instead of right behind him: left or right, where there is room
    // Or the picture stands still beside what he does (the loop of his track, a machine at work): it looks at x, y and z from
    // this far, this way and this steep (above zero: up), and it does not turn or move until this stops.
    bool hold=false;
    double yaw=0.,tilt=0.,away=0.;
};

struct Outing {
    Vehicle ride;
    Pose start;
};
constexpr int TripCount=28;

struct Handling {
    double top, power, grip, agility;
};
enum class Trick : uint8_t { Horn, Siren, Hose, Hop, Gift, Own };      // Gift: the sleigh of the Kerstman, that drops presents
namespace wagen { struct Row; }                             // Own: what IslandWagens.h says about it
// One entry per kind of vehicle. `look` names the meshes the renderer builds.
struct Model {
    const char* id;
    const char* title;
    const char* look;
    Kind kind;
    Handling drive;
    double length, width, wheelbase, track, wheel;
    Trick trick;
    int paint;
    bool garage;
    // Imported models: where the main and tail rotors or the propeller turn,
    // and an optional third axle. Offsets are from the ground under the middle.
    double rotor[3]={0.,0.,0.}, tail[3]={0.,0.,0.};
    double thirdAxle=0.;
    double rearWheel=0.;   // radius of the rear tyres when they are larger
    double beacon[3]={.25,.42,2.4};   // flashing lights: ahead, half spacing, height
    const char* body=nullptr;         // built from the parts of another model
    bool shifts=false;                // the flying car: drives, floats and flies, whatever the place asks
    const wagen::Row* wagen=nullptr;  // the rides of round six: how they go (IslandWagens.h). Filled in by the table itself
};
int ModelCount();
const Model& ModelAt(int index);
int FindModel(const char* id);
// First model of the list that exists. Imported models come and go with the art.
int PickModel(std::initializer_list<const char*> ids);

// Transient suspension, drivetrain and stride state. Reset at every vehicle change.
struct Motion {
    double steering=0., yawRate=0., slip=0., handbrake=0., skid=0., throttle=0., braking=0.;
    double acceleration=0., lean=0., squat=0., compression=0., springSpeed=0.;
    double shift=0., revs=.14, path=0., stride=0., landing=0., gait=0.;
    int gear=1;
    // A car: its body, springs and tyres (IslandDrive.cpp), and how far each wheel is above the plane of Pose.
    // `springSpeed` is the way to knock on it: metres a second downward, used up in the next step.
    Chassis chassis;
    std::array<double,6> hub{};
    double beside=0.;                 // on foot: how far the way he really goes lies beside the way he wants to go, radians (along a fence or a wall)
};
Outing Trip(int index);

// A turn seen from above, in radians like Pose::yaw. It reads and writes like a plain number and keeps its sine and cosine at hand.
struct Askew
{
    double angle=0.,c=1.,s=0.;
    constexpr Askew()=default;
    Askew(double radians):angle(radians),c(radians==0.?1.:std::cos(radians)),s(radians==0.?0.:std::sin(radians)) {}
    operator double() const { return angle; }
};

// Something solid: a box that stands straight up, and may be turned (`turn`, the last member). Everybody who wants to know something
// about its outline asks Touches, Away, Own, Out, Corners or SpanX and SpanY, and never compares with halfX and halfY by himself.
struct Block
{
    double x, y, halfX, halfY, top;
    double low=-1.e9;         // the underside: he can walk below a floor or a bridge
    bool deck=false;          // a floor of a place he can walk around in, made to be stepped onto
    Askew turn{};             // halfX lies along this direction. Zero: along the axes, and then its corners are square for whoever
                              // comes close; a turned one is round at the corners, so that a row of them makes a smooth bend.
    bool firm=false;          // got its wall at the very end (IslandSolid.cpp): the map passes over it, and so does the lens, unless
    bool stays=false;         // it is a part of something too large to go out of the picture (Stays there): a rock face, a market hall
    bool goes=false;          // and a part of something that does go out of the picture as a whole when it stands before him: a boulder, a stall
    bool At(double z,double tall=1.6) const { return z<top && z+tall>low; }
    // A place in its own directions, from its middle: u along halfX, v along halfY. And back.
    void Own(double x_,double y_,double& u,double& v) const { const double dx=x_-x,dy=y_-y; u=dx*turn.c+dy*turn.s; v=dy*turn.c-dx*turn.s; }
    void Out(double u,double v,double& x_,double& y_) const { x_=x+u*turn.c-v*turn.s; y_=y+u*turn.s+v*turn.c; }
    // How far a place is from its outline, seen from above. Below zero: inside.
    double Away(double x_,double y_) const {
        double u,v; Own(x_,y_,u,v);
        const double ax=(u<0.?-u:u)-halfX,ay=(v<0.?-v:v)-halfY;
        return turn.angle!=0. && ax>0. && ay>0.?std::sqrt(ax*ax+ay*ay):ax>ay?ax:ay;
    }
    // Is a circle (or without r: a point) in it, seen from above?
    bool Touches(double x_,double y_,double r=0.) const {
        double u,v; Own(x_,y_,u,v);
        u=u<0.?-u:u; v=v<0.?-v:v;
        if(u>=halfX+r || v>=halfY+r) return false;
        return turn.angle==0. || u<=halfX || v<=halfY || (u-halfX)*(u-halfX)+(v-halfY)*(v-halfY)<r*r;
    }
    // The place on it that is nearest to another one.
    void Nearest(double x_,double y_,double& px,double& py) const {
        double u,v; Own(x_,y_,u,v);
        u=u<-halfX?-halfX:u>halfX?halfX:u; v=v<-halfY?-halfY:v>halfY?halfY:v;
        Out(u,v,px,py);
    }
    // Half the size of the upright rectangle round it, and its four corners (`r` further out), going round.
    double SpanX() const { return (turn.c<0.?-turn.c:turn.c)*halfX+(turn.s<0.?-turn.s:turn.s)*halfY; }
    double SpanY() const { return (turn.s<0.?-turn.s:turn.s)*halfX+(turn.c<0.?-turn.c:turn.c)*halfY; }
    void Corners(double (&at)[4][2],double r=0.) const {
        for(int k=0;k<4;k++) Out((k==1 || k==2?1.:-1.)*(halfX+r),(k>1?1.:-1.)*(halfY+r),at[k][0],at[k][1]);
    }
    // Who already touches it may always move out again. Out is back to his own side: the middle of the body never goes through the
    // middle of the wall, or a railing of a hand's width would let him out on the other side.
    bool Leaves(double fromX,double fromY,double x_,double y_,double r) const {
        double dx,dy,ox,oy;
        Own(x_,y_,dx,dy); Own(fromX,fromY,ox,oy);
        if(turn.angle!=0.) {
            const double now=r-Away(x_,y_),then=r-Away(fromX,fromY);
            if(then<=0. || now>then+1e-9) return false;
            return !(dx*ox<0. && (dy<0.?-dy:dy)<halfY && (oy<0.?-oy:oy)<halfY) && !(dy*oy<0. && (dx<0.?-dx:dx)<halfX && (ox<0.?-ox:ox)<halfX);
        }
        const double ax=halfX+r-(dx<0.?-dx:dx),ay=halfY+r-(dy<0.?-dy:dy),bx=halfX+r-(ox<0.?-ox:ox),by=halfY+r-(oy<0.?-oy:oy);
        if(bx<=0. || by<=0. || (ax<ay?ax:ay)>(bx<by?bx:by)+1e-9) return false;
        return !(dx*ox<0. && ay>r && by>r) && !(dy*oy<0. && ax>r && bx>r);
    }
};

// The inside of things (IslandInside.h has the rest). A walkable slope from the bottom to the top.
// `lap`: so far past its top it goes on level, to close the gap on the outside of a bend.
struct Stair { double x0,y0,z0,x1,y1,z1,half,lap=0.; };
// A stair that winds round a tower: the middle, the edges he walks between, and from which turn (degrees, clockwise from above) to
// which height it goes. Between the two doors the outer edge is open. Forward is up all the way: it leads him round by itself.
struct Winding {
    double x,y,inner,outer,turn[4],high[4],door0,door1;
    double Rise(double at) const;
};
// Swimming water that is not the sea: where it is, how high it stands and how deep it is.
struct Basin { double x,y,halfX,halfY,level,depth; bool lake=false; };      // lake: round, on the land as it lies (shape::Tarns)
struct Waypoint { double x,y,z; };
struct Inside;
// Carries him along by itself: down a slide, or up and down in a lift.
// One that is `called` is a round trip he asks for himself, like the Ferris wheel: it brings him back where he stood.
// A swing is one too: its line is how far it comes at the back, the bar it hangs from, and how far it comes in front.
struct Chute { const char* id; std::vector<Waypoint> line; std::vector<double> far; double speed; bool lift, called=false, swing=false; double rope=1.85; };
// Something to do: a bed, a horn, a television.
struct Spot3 { const char* id; double x,y,z,yaw,reach; };

// Things to collect. A star is kept for good, rings and pads come back.
enum class Item : uint8_t { Star, Ring, Pad };
struct Pickup {
    double x,y,z,yaw;
    Item kind;
    double gone=0.;
    bool taken=false;
};
// Loose objects that fly when the player drives into them.
enum class Toy : uint8_t { Cone, Box, Barrel, Ball, Pin, Bale, Bin, Tyre, Football, Duck, Fuel, Domino, Plank, Wrecker,
                           BrickRed, BrickYellow, BrickBlue, BrickGreen, DominoRed, DominoYellow, DominoGreen, DominoBlue, DominoPink, Count };
struct Prop {
    Toy kind;
    double x,y,z,yaw;              // the place on the ground below its middle when it stands upright
    double size=1.;
    int group=-1;
    double vx=0.,vy=0.,vz=0.;
    double rest=0.;                // seconds it has been lying still
    bool awake=false, moved=false; // moved: knocked over or pushed away by him, and counted
    double hx=0.,hy=0.,hz=0.,hyaw=0.;
    body::Quat q,hq;               // how it lies, and how it lay at first
    int body=-1;                   // in Game::bodies
    bool held=false;               // on a chain or an axle: it never goes home, but swings out
    bool mine=false, gone=false;   // out of the toy box; and put away again, for the next one of its kind
    bool laid=false;               // off one of his rides and not yet at rest: where it comes to lie is its place
};
// The middle of a toy above the ground it stands on, at size 1.
double ToyMiddle(Toy kind);
int ToyVoice(Toy kind);             // what it sounds like: 0 wood, 1 metal, 2 rubber and straw, 3 a ball, 4 a pin, 5 the heavy ball
enum class Toast : uint8_t { None, Star, AllStars, Ring, Strike, Smash, Goal, Fire, Skydive, Landed, Call, Aboard, Rescue,
                             Weather, Rainbow, Daytime, Boom, Fresh, Work };
// A small fire for the fire engine. Heat above zero burns. Below zero it is the
// number of seconds until it lights again.
struct Blaze { double x,y,z,heat=1.; };

// Emergency calls for the police, fire and ambulance rides. Nobody is chased and nobody
// is hurt badly: a call sends the ride somewhere to fetch, find, put out or help, and
// sometimes on to a second place. A call cannot fail. Being quick earns more medals.
enum class Service : uint8_t { None, Police, Fire, Medic };
// Fetch: stop beside it and take it along. Stay: keep close for a moment. Douse: spray
// the fire. Catch: touch something that keeps moving. Hoist: hover low above it.
enum class Task : uint8_t { Fetch, Stay, Douse, Catch, Hoist };
enum class Subject : uint8_t { None, Person, Duck, Toycar, Ball, Flames, Balloon };
// A venue on the water is for the rescue helicopter, a wild one for any helicopter.
enum class Setting : uint8_t { Road, Water, Wild };
struct Venue { const char* id; const char* phrase; double x,y; Setting sort; double room; };
struct Story {
    Service service;
    Kind ride;
    Task task;
    Subject guest;
    int scene;            // a fixed place, or -1 for the next one in turn
    bool deliver;         // a second leg to another place or to the hospital
    const char* brief;    // what happened
    const char* go;       // what to do there, followed by the place
    const char* busy;     // while it is happening
    const char* bring;    // second leg, followed by the place
    const char* thanks;   // when it is done
};
int VenueCount();
const Venue& VenueAt(int index);
int StoryCount();
const Story& StoryAt(int index);
struct Call {
    Service service=Service::None;
    int story=-1, place=-1, home=-1;
    int stage=0;          // 0 none, 1 on the way, 2 busy there, 3 bringing, 4 done
    Pose scene, goal;     // where it happens and where it ends
    Pose guest;           // the thing to fetch, catch or find
    double clock=0., busy=0., need=0., par=0., done=0., turn=0.;
    int medals=0;
    bool aboard=false;
    bool theirs=false;    // the call of a friend (playing together): he hears how it goes, and may help
    const Pose& Target() const { return stage==3?goal:guest; }
};

// The weather and the time of day. Neither changes how a ride handles: rain is for
// splashing through, the night is for lights, and lightning strikes far away.
enum class Climate : uint8_t { Sunny, Cloudy, Rain, Storm, Mist, Snow, Count };
// The parts of the day the clock button jumps between.
enum class Daypart : uint8_t { Morning, Noon, Evening, Night, Count };
struct Weather {
    double hour=9.5;          // 0 to 24
    Climate now=Climate::Sunny;
    double hold=165.;         // seconds until the weather changes by itself
    // What the renderer draws. All of them move smoothly between 0 and 1.
    double cover=.2, rain=0., mist=0., wet=0., wind=.22, bow=0.;
    double snow=0., white=0.; // flakes in the air, and how much of it lies on the land
    bool winter=false;        // the weeks round Christmas (IslandKerst.h): it snows often, and what lies stays until it rains
    double flash=0.;          // lightning: 1 at the strike, gone in half a second
    double boltX=0., boltY=0.;
    int bolts=0, booms=0;     // counters: a new value is a new flash or a new thunderclap
    double strike=5., thunder=-1., rush=0., bowTime=0., warp=-1.;
    double thaw=0.;           // seconds that the snow is sent away: it stops falling and melts quickly
    bool bowShown=false, dark=false;
    uint32_t seed=2463534242u;
    // The sine of the sun's height: below zero the sun is down and the moon is up.
    double Sun() const;
    double Daylight() const;  // 0 at night, 1 by day
    double Night() const;     // 1 when windows, lamps and headlights are lit
    Daypart Part() const;
    // Jump straight to a kind of weather at a time of day, without the gentle change.
    void Set(Climate kind,double at);
    // Christmas comes or goes: with it the land is white at once.
    void Winter(bool on);
};

struct Breeze { double x=0.,y=0.; };
double Terrain(double x, double y);
// How far out in the world this is: at 4850 he is turned round, on all four sides (world::TurnX and TurnY in metres), and the corners belong to it.
inline double Outward(double x, double y) { x*=4850./world::TurnX; y*=4850./world::TurnY; const double a=x*x,b=y*y; return std::sqrt(std::sqrt(a*a+b*b)); }
double Former(double x, double y);      // the island as it was until 22 December 2026: only for what was saved on it (IslandBuild.cpp) and where people live (IslandShape.cpp)
// What kind of country it is: how much snow lies at a height, and how dry and red the land is.
double Snowfield(double x,double y,double z);
double Snowline(double x,double y);         // from this height on; 62 m higher everything is white
double Desert(double x,double y);
// How sandy the ground is: the wide beach on the west coast.
double Strand(double x,double y);
// The winding side roads into the red canyons and up to the winter village.
const std::vector<Waypoint>& SideRoad(int index);
// Short quiet roads without traffic: the drive to his house and the road to the cruise ship.
const std::vector<Waypoint>& Drive(int index);
constexpr int Drives=2;
constexpr double DriveWidth=8.;
// The garden of his house and the quay of the cruise ship: nothing grows or stands there by itself.
bool Reserved(double x,double y);
// The buildings of the launch centre stand here: nothing else.
bool Launching(double x,double y);
constexpr int SideRoads=3;             // the third runs past the racetrack to the beach
constexpr double SideRoadWidth=11.;
// The racetrack between the west city and the beach: a closed line, from the starting grid on.
const std::vector<Waypoint>& TrackLine();
constexpr double TrackWidth=15.;
constexpr double TrackStartX=at::racebaan.X(-2850.), TrackStartY=at::racebaan.Y(150.);
constexpr double TrackGateY=at::racebaan.Y(262.);      // the way in from the beach road, through the paddock
// Distance to the middle of the track, or a large number when it is far away.
double TrackDistance(double x,double y);
// Roads keep the ground next to them level. The nearest point of a line, if it is close.
bool Beside(const std::vector<Waypoint>& line,bool closed,double x,double y,double within,double& away,double& height);
// On the frozen pond behind the winter village the wheels slide.
constexpr double PondX=WinterX-30., PondY=WinterY-92., PondSize=52.;
bool OnIce(double x,double y,double z);
double Bridge(double x);
double Crossing(double x);
// The railings of the two great bridges as solid pieces, where Tools/plek/brug.py draws them: nobody walks or drives through them.
void Railings(std::vector<Block>& walls,bool east);
// A wall, a hedge, a railing or a quay along a line that bends and climbs, as one row of turned blocks without gaps or steps to get
// caught on: `half` its half thickness, `high` how far it stands above the line, `deep` how far it goes on below it. `rise`: how much
// the line may climb within one piece; the pieces are cut so short that their tops stay that close to it. Returns how many were added.
int WallAlong(std::vector<Block>& walls,const std::vector<Waypoint>& line,double half,double high,double deep=1.,double rise=.25,bool closed=false);
double Ridge(double x, double y);
double PassY(double x);
double Surface(double x, double y);
double Distance(const Pose& a, const Pose& b);
double Wrap(double angle);
double Approach(double value, double target, double delta);
}
#include "IslandRocket.h"
#include "IslandRuimte.h"
#include "IslandRail.h"
#include "IslandWave.h"
#include "IslandWagens.h"
#include "IslandCrash.h"
#include "IslandWork.h"
#include "IslandPet.h"
#include "IslandDino.h"
#include "IslandDieren.h"
#include "IslandWerf.h"
#include "IslandHerd.h"
#include "IslandKeeper.h"
#include "IslandStadion.h"
#include "IslandMate.h"
#include "IslandGull.h"
#include "IslandPark.h"
#include "IslandKerst.h"
#include "IslandMaat.h"
#include "IslandSamenSpel.h"
#include "IslandSamenPret.h"
#include "IslandSamenHand.h"
#include "IslandSamenWoord.h"
#include "IslandSamenSchat.h"
#include "IslandRegie.h"
#include "IslandDorp.h"
#include "IslandSpel.h"
#include "IslandTocht.h"
#include "IslandKlein.h"
namespace island
{
class Game
{
    friend class Crash;
    friend class body::World;
    friend class build::Builder;
    friend class Work;
public:
    Game();
    std::array<Pose, VehicleCount> fleet;
    std::array<Pose, VehicleCount> base;   // where each ride waits after a reset
    std::array<int, VehicleCount> model{};
    std::array<bool, VehicleCount> present{};
    std::array<int, VehicleCount> paint{};
    std::vector<Block> walls;
    std::vector<Stair> stairs;
    std::vector<Basin> basins;
    std::vector<Winding> windings;
    double winding=0.;                   // how fast a winding stair turns him round (radians a second): the camera and his keys turn along
    bool Wind(const Control& c,const Pose& prev,double dt);
    std::vector<Chute> chutes;
    std::vector<Spot3> spots;
    // Puts the floors, walls, stairs, pools, slides and lifts of a place into the world.
    void Furnish(const Inside& place);
    const Basin* Pool(double x,double y,double z) const;
    double PoolBed(const Basin& b,double x,double y,double z) const;
    double tide=0.;                      // the surface of the water he is in: the sea, or a pool
    double crest=0.,surge=0.;            // and the wave that he is on, and how fast that rises
    int riding=-1;                       // the slide or lift that carries him
    int belled=0;                        // how often he pressed something on the belt of the suitcases (IslandKoffer.cpp)
    double ridden=0., rideSpeed=0.;      // how far along it, and how fast
    bool rideBack=false;                 // a lift on its way down
    void RoundTrip(const char* id);      // step into a round trip
    bool Sliding() const { return riding>=0 && !chutes[riding].lift; }
    bool Lifting() const { return riding>=0 && chutes[riding].lift; }
    bool Swinging() const { return riding>=0 && chutes[riding].swing; }      // `ridden` is the angle, `rideSpeed` how fast it turns
    bool OnVine() const { return riding>=0 && chutes[riding].rope>3.; }
    int nook=-1;                         // the thing to do that is within reach, or -1
    int used=-1;                         // set for one step when he does it
    int grip=0;                          // with which button of a controller: Control::grip
    double throne=0.;                    // how long he has been sitting on the throne of the castle (0: he is not)
    Pose throneFrom;
    bool Reign(const Control& c,double dt);
    Hockey hockey;                       // the table in his game room
    Reading reading;                     // the album on the landing
    void Play(Control& c,double dt);
    // Soft things he bounces on: trampoline, beds, sofas. Holding the jump key takes him higher every time.
    struct Bouncy { double x,y,halfX,halfY,top,keep,lift,most; int kind; };      // kind: 0 trampoline, 1 bed, 2 sofa, 3 pouf
    std::vector<Bouncy> bouncies;
    double meetBest[2]={0.,0.};                                                 // how high he and a friend reached at the giraffe by the stairs (IslandMeet.h); is saved
    int bounced=0, bouncedOn=0, bouncesInRow=0;                                  // how often, on what kind, how often one after the other
    double bouncedHard=0., jumpAsked=0., salto=0., saltoTime=0.; int saltoWay=1; // how fast up; the key pressed just before he lands; a somersault, 1 down to 0
    int bounceMates=0;                                                           // how many friends bounce along on it: two go higher
    bool BounceUp(Pose& p,double fell,const Control& c);
    // The voyage of the cruise ship (IslandReis.h). While she is away from the quay and he is on board, his place (and that of his dog) is
    // where he would be if she still lay there; Out() makes a place in the world of it.
    Voyage voyage;
    Dek dek;                             // to play on her pool deck: climbing wall, wave, chessmen, basket
    Golf golf;                           // mini golf on his roof and on the ship
    Toneel toneel;                       // he on stage in the theatre of his ship (IslandToneel.cpp)
    Speel speel;                         // the arcade on her promenade (IslandSpeel.cpp)
    Drijf drijf;                         // the blow-up animals in his pool and on her deck (IslandDrijf.cpp)
    Kussen kussen;                       // the pillow fight, and the penguin that always gets up again (IslandKussen.cpp)
    Stoep stoep;                         // the painted sea on the quay (IslandStoep.cpp)
    Slaap slaap;                         // asleep in one of his beds, and the morning after (IslandSlaap.cpp)
    Kast kast;                           // the two game boxes in that arcade, with one world on both screens (IslandKast.cpp)
    Pan pan;                             // pancakes: throwing, catching, the ceiling, the dog (IslandPan.cpp)
    Lekker lekker;                       // a tower of ice, a bunch of balloons, juice (IslandLekker.cpp)
    // Busy at a table, the wheel, a wall, a wave, on stage: the keys do something else than walk, and E ends it.
    bool Playing() const { return hockey.mine>=0 || reading.on || helming || dek.does!=Dek::Nothing || golf.state!=0 || toneel.On() || speel.On() || kast.On() || drijf.mine>=0 || slaap.On(); }
    void LetGo();                        // he is somewhere else all at once (the map, a friend, a story): no table, wheel, stage or chair holds him any more
    double feetX=0.,feetY=0.;            // where he stood at the last step, to notice that
    bool aboard=false;                   // on board of her while she is away
    bool helming=false;                  // he stands at her wheel
    double helmAt=0.;                    // since when
    int crossed=0;                       // this step he came on board (1) or left her (-1): camera and view turn along
    double crossedYaw=0.;                // by so much
    double hailing=0.;                   // how long he has been swimming beside her
    double sinceAboard=9., sinceAshore=9.;         // since he came on board, since he left her
    struct Berth { int wall[2]={0,0},stair[2]={0,0},basin[2]={0,0},chute[2]={0,0},spot[2]={0,0}; int deep=0; } berth;     // her parts in the lists; deep: 1 her own parts are out of the way, 2 those of the quay
    void JoinAboard(const Pose& at);     // straight to somebody on the sailing ship; `at` in the places on board
    void Sail(Control& c,double dt);
    void Deepen(int which);
    void Cross(bool on);
    bool Hail() const;                   // swimming near her: E brings him on board
    Pose Out(const Pose& p) const;       // where that is in the world
    Pose Real() const { return aboard?Out(fleet[active]):fleet[active]; }
    // The flying car. What it is right now: a car, a boat, or something that flies.
    std::array<Kind, VehicleCount> form{};
    bool mayFly=true;                    // not during a race on the ground
    bool Shifter() const { return Ride().shifts; }
    bool Floater() const { return Ride().shifts || (Ride().wagen && Ride().wagen->floats); }       // drives into the water and goes on
    // A plane that can land on the water and takes off from it again.
    bool Floats(Vehicle v) const;
    void TakeOff();
    Vehicle active = Foot;
    Cue sound = Cue::None;
    double time = 0, splash = 0, notice = 0, airTime = 0;
    bool airborne = false, didJump = false, touchedDown = false, autoLand = false;
    bool flip = false;
    double flipClock = 0, boost = 0, roll = 0;
    Run run=Free, result=Free;
    double elapsed=0, score=0, show=0;
    std::array<double,RunCount> records{};
    bool personalBest=false;
    // The local club's missing match ball travels in the trainer and then the
    // black-and-white car. No timer or failure condition during free exploration.
    enum class Match { Waiting, Flying, Arrived, Driving, Goal };
    Match match=Match::Waiting;
    double celebration=0.,matchNotice=0.;
    void MatchDay(double dt);
    int flips=0;
    double convoyTime=-1., flightTime=-1.;
    void Travel(int index);
    static constexpr Pose Mooring{-388.,842.,.13,-1.57079633};
    Pose tender=Mooring;
    bool towing=false;
    double delivered=0.;
    bool CanTow() const;
    Pose spray;
    Motion motion;
    speler::Wensen wens;                  // how the one who plays likes it: the helping hand, the old feel (IslandSpeler.h)
    handje::Hand stuurhand;                 // from his fingers to the wheel, and the light hand beside them (IslandHulp.h)
    Framing framing;
    // Swimming. Water deeper than his chest lifts him off the bottom and he floats by himself.
    // He dives for as long as he holds the button, and there is no air to run out of.
    static constexpr double Chest=.95, Float=-1.;   // how deep he still stands, and where his feet hang
    bool swim=false;
    int nets=0;                          // how often he was lifted out of a spot where nothing moved any more
    double hoist=0., hoistTime=.8;       // seconds left of climbing out, onto a quay or a deck
    double paddle=0.;                    // the strokes he swam
    double wade=0.;                      // how deep he stands in it, 0 to 1
    // Down a river he sits in a rubber ring of itself (band, 0 to 1): the current takes him along, over the rapids and over the falls, to the sea.
    struct Afloat_ { double band=0.,vx=0.,vy=0.,pace=0.,calm=9.,run=0.,held=0.,atx=0.,aty=0.; } raft;       // calm: seconds since the last rapid; run: metres of this trip; held: how long something has stopped him
    double ashore=0.,ashoreX=0.,ashoreY=0.;                // how long a boat lies against the shore with nowhere to go, and where (IslandHull.cpp)
    void Downstream(const Control& c,double dt);
    double Under() const { return swim?std::max(0.,tide+crest+Float-fleet[Foot].z):Submerged()?fathoms:0.; }   // how far he dived
    // The submarine (IslandHull.cpp): one press on the button of the jump and it goes down, keeps clear of the bottom by
    // itself, and comes up at the next press. `fathoms` is how many metres it is below the place where it would float.
    bool diver=false, dives=false;
    double fathoms=0., sinking=0.;
    bool Submerged() const { return diver && fathoms>.9; }
    bool Dives(Vehicle v) const;
    double Depth(const Pose& p) const;                  // how deep the submarine can go here
    bool Swimming() const { return active==Foot && swim; }
    double Brink() const { return active==Foot && hoist>0. && hoistArc<=0.?hoistTo.z:-1.e9; }      // the edge he pulls himself onto, out of the water
    static double Bed(double x,double y);

    // Collecting, smashing and the open garage.
    std::vector<Pickup> pickups;
    std::vector<Prop> props;
    std::vector<Blaze> fires;
    int stars=0, starTotal=0, rings=0, goals=0, smashed=0;
    int lastPickup=-1, lastProp=-1;
    Toast toast=Toast::None;
    int toastValue=0;
    double toastTime=0.;
    bool chute=false, skydive=false, siren=false;
    int hose=-1;     // the fire being sprayed, if any
    double pour=0.;  // seconds that water still falls out of the fire plane
    double padBoost=0., hold=0., streak=0.;
    double kindness=0.;               // in a race with friends: a little more for whoever is behind, a little less for a grown-up who is far ahead (part of his top speed)
    int combo=0;
    Pose ball;       // where the football lives when nobody has moved it
    void AddPickup(Item kind,double x,double y,double z,double yaw=0.);
    int AddProp(Toy kind,double x,double y,double yaw=0.,double size=1.,int group=-1,double z=-1000.);
    // A red barrel that goes off when it is rammed, or when something explodes nearby.
    int AddBarrel(double x,double y,double size=1.,double z=-1000.);
    // Lies or leans instead of standing: nose up and right side down, in radians. It stays like that until something moves it.
    void Lay(int prop,double pitch,double bank);
    // A heavy ball on a chain, and a plank on an axle that he can stand on. Where they hang from or turn on.
    struct Hook { int prop; double x,y,z,length; };
    std::vector<Hook> hooks;
    int AddWrecker(double x,double y,double z,double length,double size=1.);
    int AddSeesaw(double x,double y,double yaw,double size=1.);
    double shoving=0.;        // how hard he leans against something, in kilonewtons: he slows down and bends forward
    body::World bodies;       // everything loose, with its weight: IslandBody.h
    build::Builder toybox;    // what he builds himself: IslandBuild.h
    Crash crash;     // collisions, damage, explosions and what breaks: IslandCrash.h
    // Emergency calls. The siren of a police, fire or ambulance ride asks for the next one.
    Call call;
    std::array<int,4> rescues{};      // finished calls per service, kept between sessions
    std::array<int,4> callTurn{};
    int callFire=-1;                  // the fire that belongs to the running call
    Pose heliport{HospitalX,HospitalY,Ground,0.};   // the hospital roof, found by the world
    static Service ServiceOf(const Model& ride);
    Service Duty() const { return active==Foot?Service::None:ServiceOf(Ride()); }
    void Dispatch();
    void Theirs(const Call& his,double heat);        // the call of a friend (playing together)
    void EndCall();
    Weather weather;
    wagen::Show wagens;  // what the rides of round six do besides driving: IslandWagens.h
    wagen::Loads loads;  // and the bales, bars and balls that come off them
    Yule kerst;          // snow, Christmas and the big moments: IslandKerst.h
    void NextWeather();   // the weather button
    void NextDaypart();   // the clock button: the sun races to the next part of the day
    void SkyTo(Climate kind); void HourTo(Daypart part); void SkyOn(double seconds) { Skies(seconds); }      // the row of pictures: this weather, this part of the day, and quickly
    void Elsewhere(double seconds,bool other,bool later);   // he waits (over the big map), and the sky and the trains go on; the two buttons
    // From his map straight to what moves there: a seat in that train (the cab, when it carries no people), or in his own boat or plane beside another one.
    bool Catch(int train);
    bool Escort(const Pose& other,bool air);
    bool Rests() const;   // he stands still, or sits in a train: then all of the world can go on without him
    void Summon(int modelIndex);
    // Straight to a point on the map. Whatever he sits in comes along when there is room for it.
    void Teleport(double x,double y,double yaw);
    void Restart();
    // `size` is the length of the ride that has to fit there.
    Pose Place(Kind kind,const Pose& around,double size=0.,int mover=-1,std::vector<Waypoint>* dead=nullptr) const;         // mover: the ride it is for, so that its real outline has to fit; dead: rooms without a way out, for whoever searches more than once
    // Call once the scenery exists: moves any parked ride that ended up inside it.
    void Settle();
    double Radius(Vehicle v) const;

    Kind KindOf(Vehicle v) const { const Model& m=ModelAt(model[v]); return (m.shifts || (m.wagen && m.wagen->floats)) && form[v]!=Kind::Walk?form[v]:m.kind; }
    bool Is(Kind k) const { return KindOf(active)==k; }
    bool Driving() const { return Is(Kind::Car); }
    bool Sailing() const { return Is(Kind::Boat); }
    bool Flying() const { return Is(Kind::Plane); }
    bool Hovering() const { return Is(Kind::Heli); }
    bool Aloft() const { return Is(Kind::Plane) || Is(Kind::Heli); }
    const Model& Ride() const { return ModelAt(model[active]); }
    const Model& Ride(Vehicle v) const { return ModelAt(model[v]); }
    const Pose& Player() const { return fleet[active]; }
    Vehicle Nearby() const;
    bool WalledOff(const Pose& ride,double length) const;
    void Step(const Control& input, double seconds);
    // What the parts of the physics ask each other.
    double Water(double x,double y,double z=0.) const;     // IslandHull.cpp: the surface with its waves, in metres
    Breeze Wind(double z) const;                           // IslandWing.cpp: metres a second
    Swell Surf(double x,double y,double fine=0.,int own=-2) const;         // the same surface with its slope: sea and wakes, no pools
    Pose Riding(Pose p,double length,double width) const;  // a ship or a buoy that goes up and down with it
    static constexpr int OwnWake=-1;                       // everybody else's has a number of its own
    std::vector<Wake> wakes;
    std::array<Buoy, VehicleCount> hulls;
    Airs aloft;                                              // of what he flies, or of his parachute
    void Furrow(int id,const Pose& boat,double length,double width);        // once a frame for each boat that has no place in the fleet
    void Jolt(double x,double y,double z,double jx,double jy,double jz);   // IslandDrive.cpp: tonne metres a second, at that point of his ride
    void Buffet(double x,double y,double z,double jx,double jy,double jz); // what Jolt does to a boat and to what flies: it rocks
    void Recover();
    bool Splashing() const { return splashTimer>0.; }   // a ride that lies in the water comes back in a moment
    bool Resting() const { return pause>0.; }            // and after a first landing it stands still for a moment
    bool Obstructed(double x, double y, double z, double radius, double tall=1.6) const;
    bool Besides(double x, double y, double z, double radius, double tall=1.6) const;      // of that only what has no wall in `walls`: trains, toys, animals, what moves
    // How well a tyre holds there, against dry asphalt. `paved` knows where the roads lie: the renderer sets it.
    // `rough` gets the size of the little bumps there, in metres.
    double Grip(double x,double y,double z,double* rough=nullptr) const;
    double Tread(double x,double y,double z,double* rough=nullptr) const;       // the same for what he sits in: runners, tracks, a cushion of air
    std::function<bool(double,double,double)> paved;
    std::function<double(double,double)> relief;      // bumps of its own, for the tests: a washboard
    // Like Obstructed, but a body already overlapping a block may always move out of it.
    double Sunk(double x,double y,double z,double radius) const;
    int Askance(const Pose& from,double x,double y,double z,double radius,double (&out)[3][3]) const;
    bool Hits(const Pose& from,double x,double y,double z,double radius,bool built=false,bool rides=true) const;      // `built`: also against what he built himself; and `rides`: what is parked there
    // Road, deck, ramp or the roof underneath a height.
    double Floor(double x,double y,double z) const;
    double Roof(double x,double y,double z) const;       // the underside of what hangs over him, or very high
    double Stand(double x,double y,double z) const;      // the same for his feet: small things count when he is on top
    bool CanExit() const;
    static Pose Home(Vehicle id);
    void SetActiveForTest(Vehicle next=Foot) { SetActive(next); }
    void Return(Vehicle v) { fleet[v]=base[v]; crash.condition[size_t(v)]=1.; }      // it stands where it lives again
    void HeaveForTest(Pose& p,Buoy& h,double length,double width,const Keel& k,double dt) { Heave(p,h,length,width,k,0.,0.,0.,dt,-2); }
    Spaceport space;     // the rocket base: IslandRocket.h
    Ruimte ruimte;       // the space station, the sledge, the moon: IslandRuimte.h
    Railway rail;        // the railway round the island: IslandRail.h
    Park fair;           // the fair and its rides: IslandPark.h
    // Something carries him that is not his own ride: the train, or a ride of the fair.
    bool Hauled() const { return rail.aboard>=0 || fair.Busy() || dinos.Busy() || dieren.Busy() || werf.Busy() || dorp.Busy() || tocht.Busy() || company.Busy() || pencil.Busy() || spel.busy || regie.Busy() || klein.Busy() || heldpak.Busy() || speelkamer.Busy(); }
    pen::Pencil pencil;  // the magic pencil and what he drew: IslandPotlood.h
    Work yards;          // the work machines and their jobs: IslandWork.h
    Herds herds;                     // the beasts in the fields (IslandHerd.cpp)
    Mates mates;                     // children who play football with him (IslandMate.cpp)
    Keeper keeper;                   // of the stadium, and the ball on the penalty spot (IslandKeeper.cpp)
    Stadion stadion;                 // what goes on in the stadium (IslandStadion.cpp)
    Gulls gulls;                     // on the beach and the quays (IslandGull.cpp)
    Pet pet;             // his dog: IslandPet.h
    Dinos dinos;         // Dino-eiland and who lives there: IslandDino.h
    Dieren dieren;       // the animals he rides on and lives with: IslandDieren.h
    Werf werf;           // airfield, ports, launch centre: what drives, lifts and flies there: IslandWerf.h
    Helper helper;       // whoever rides along, and what he does: IslandMaat.h
    Company company;     // his friends on the other PCs: IslandSamenSpel.h
    Romp romp;           // the game that they play together: IslandSamenPret.h
    Twosome twosome;     // something with a friend on foot: IslandSamenHand.h
    Schat schat;         // a chest with two locks, for two: IslandSamenSchat.h
    Regie regie;         // the hidden director and his stories: IslandRegie.h
    Dorp dorp;           // the villages: cable car, sledge run, mine train, bells and doors: IslandDorp.h
    Spel spel;           // the fair and the sports for two: IslandSpel.h
    Tocht tocht;         // the long adventure: the volcano from inside, the raft, wings, under water, climbing: IslandTocht.h
    Klein klein;         // one sip and he is as small as a mouse or as big as a tower: IslandKlein.h
    blok::Eiland blokken;     // the island of blocks that he digs in and builds on: IslandBlok.h
    Heldpak heldpak;        // the three suits: up walls, on a rope, on a cape, still in the air: IslandHeld.h
    Speelkamer speelkamer;  // the track for his toy cars, in his room and through his whole house: IslandSpeelkamer.h
    Words words;                               // what everybody's own things tell the other islands (IslandSamenWoord.h)
    void Tailwind(double seconds) { padBoost=std::max(padBoost,seconds); }      // a push in the back, as from a boost pad
private:
    friend struct Spaceport;
    friend struct handje::Vrij;
    friend struct handje::Vlucht;
    friend struct wagen::Show;
    friend struct Helper;
    friend struct Klein; friend struct speelkamer::Kern;
    friend struct blok::Eiland; friend struct blok::Rit;
    void Interact();
    void Move(const Control& input, double dt);
    void Drive(const Control& input, double dt);
    bool Roll(const Pose& prev,double floor,double gas,double steer,double dt);
    void Springs(double under,const struct WheelStance* stance,double dt);
    void Seat(Chassis& body,double z,double nose,double side) const;
    void Shown();
    void Hover(const Control& input, double dt);
    void Drift(const Control& c,double dt);              // the balloon
    void Dangle(double turned,double faster,double dt);  // under the parachute
    bool Alight(double floor);
    void Fly(const Control& input, double dt);
    void Sail(const Control& input, double dt);
    bool Wallow(const Control& input,const Pose& prev,double floor,double dt);
    bool Submerge(const Control& input,double dt);
    void Heave(Pose& p,Buoy& h,double length,double width,const Keel& k,double trim,double lean,double lift,double dt,int own);
    void Moor(double dt);
    void Tide();
    void Ships(const Pose& me);          // IslandTraffic.cpp: the wakes of the ships around him
    void Stroll(const Control& input, double dt);
    void Swim(const Control& input, double dt);
    void Shift(Kind next);
    void Shape(Vehicle v);
    void Fold(double dt);
    void Look();
    double Steps(double x,double y,double z,double floor) const;
    bool Carried(const Control& input,double dt);
    bool Ledge(double yaw,Pose& out) const;   // something he can pull himself onto
    bool Slim(double x,double y,double z,double radius) const;    // is that only a post or a trunk?
    void Plunge(double speed);
    void Bail();
    void Wet();
    void SetActive(Vehicle next);
    void Activities(double dt);
    void Collect();
    void Toys(double dt);
    void Unpack();                 // gives new toys their body
    void Weigh(int prop);
    friend struct Mates;
    friend struct Keeper;
    friend struct Stadion;
    friend struct wagen::Loads;
    void PutBack(Prop& toy);
    void Calls(double dt);
    void Skies(double dt);
    void Announce(Toast what,int value);
    Pose takeoff;
    double hitch=0.;
    int outing=-1;
    bool guided = false, firstStop = false;
    double heave=0.;
    int lastRide=-1;
    double swung=0.;               // seconds on the swing
    bool leant=false;              // he was already pushing forwards
    void Swing(const Control& c,double dt);
    int vineLast=-1; double vineOff=-9.; bool GrabVine(int i); void Vine(const Control& c,double dt);      // lianas: IslandZuidLiaan.cpp
    Pose rideFrom;
    double pause = 0, splashTimer = 0, bounceCooldown = 0, recenter = 0;
    double ballTimer=0., hop=0., press=0., knock=0.;
    size_t unpacked=0;
    std::vector<int> swimmers;               // toys that float from the start
    std::vector<double> groupClock;
    Pose safe;
    Pose hoistFrom, hoistTo;
    // The last net: he pushes and pushes, and nothing moves.
    void Net(const Control& c,double dt);
    Pose jamFrom;
    friend struct Dek; friend struct Golf; friend struct Toneel; friend struct Speel; friend struct Kast; friend struct Drijf; friend struct Kussen; friend struct Stoep; friend struct Slaap;
    double jam=0., idle=0., jamWays[8]={}, hoistArc=0.;      // seconds of pushing, of not pushing, and each way he tried
    Pose jamWas; double jamGoes=0.;                              // where he was a step ago, and how fast he really gets on (m/s; the wheels of who is stuck say otherwise)
};
}
#include "IslandShape.h"
