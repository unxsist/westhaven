#pragma once

// Crashes, explosions and everything that breaks. Nobody is ever hurt: cars are knocked
// aside and drive on, whoever sits in an exploding ride sails out on his parachute, and
// a new one stands ready where he lands. Included by IslandSim.h, so include that one.
//
// Making scenery breakable takes one call, from the world builder or anywhere else with
// the pilot at hand (declared in IslandGame.h):
//
//   int AIslandPilot::Breakable(UInstancedStaticMeshComponent* Mesh,int32 Instance,
//                               island::Brittle Kind,int Wall=-1,int LampPost=-1,int With=-1);
//
//   int Id=Pawn->Breakable(Mesh,Instance,island::Brittle::Lamp);              // one instance
//   Pawn->Breakable(Mesh2,Instance2,island::Brittle::Lamp,-1,-1,Id);          // joins the first
//
//     Mesh, Instance   the instanced mesh component and the index AddInstance() returned
//     Kind             how it falls, how hard it must be hit and what it sounds like
//     Wall             index in Game.walls of the block that stops cars there, or -1
//     LampPost         index in Lanterns of the light it carries, or -1
//                      (a street lamp without a light of its own needs none)
//     With             an earlier id: this instance falls together with that one
//
// It takes the footprint and the height from the mesh itself. Lamps, flags, parasols and
// trees stand on the origin of their first instance, so put the foot of the pole there.
// Inside the world builder it is shorter still: Weak(Kind,[&]{ Put(...); Put(...); }).
//
// An explosive barrel takes one call too, on the simulation:
//
//   Game.AddBarrel(X,Y);                // on the ground there
//   Game.AddBarrel(X,Y,Size,Z);         // another size, or on top of something
//
// All of it is plain arithmetic in metres and seconds, without the engine's collision.
#include <array>
#include <cstdint>
#include <functional>
#include <vector>
#include "IslandBody.h"

namespace island
{
class Game;
class RoadNetwork;

// Scenery that gives way. The table in IslandCrash.cpp has a line for each.
enum class Brittle : uint8_t { Lamp, Signal, Sign, Barrier, Fence, Bollard, Tree, Stall, Parasol, Bench, Flag,
                              Oak, Hay, Glass, Scrapped, Chimney, Count };
// What a piece of debris looks like.
enum class Scrap : uint8_t { Panel, Bar, Wheel, Glass, Plank, Leaf, Stone, Count };

// Things on a map of squares, so that a look-up touches a handful instead of everything.
class Squares
{
public:
    void Clear() { cells.clear(); }
    void Add(int id,double x,double y,double halfX,double halfY);
    void Add(int id,const struct Block& turned);        // only in the squares that it really lies in: a long wall at an angle crosses few
    const std::vector<int>& At(double x,double y) const;
    // Calls `see(id)` for everything within `reach`. Something large may come by twice.
    template<class See> void Near(double x,double y,double reach,See&& see) const {
        if(cells.empty()) return;
        const int x0=Index(x-reach),x1=Index(x+reach),y0=Index(y-reach),y1=Index(y+reach);
        for(int j=y0;j<=y1;j++) for(int i=x0;i<=x1;i++) for(int id:cells[j*Side+i]) see(id);
    }
    // Every square that has something in it, with its number; and one of them put back (IslandSolidKeep.cpp).
    template<class See> void Each(See&& see) const { for(size_t i=0;i<cells.size();i++) if(!cells[i].empty()) see(i,cells[i]); }
    bool Put(int square,const std::vector<int>& ids) { if(cells.empty()) cells.resize(size_t(Side)*Side); if(square<0 || square>=Side*Side) return false; cells[size_t(square)]=ids; return true; }
private:
    static constexpr double Cell=20., Edge=7200.;
    static constexpr int Side=720;
    static int Index(double v) { const int i=int((v+Edge)/Cell); return i<0?0:i>=Side?Side-1:i; }
    std::vector<std::vector<int>> cells;
};

// A body that takes part in a collision, seen from above.
struct Body2 {
    double x=0.,y=0.,z=0.,yaw=0.;        // the middle, and the height of its underside
    double halfL=2.3,halfW=.95,high=1.5;
    double mass=1.4;                      // tonnes
    double vx=0.,vy=0.,spin=0.;
};
struct Contact { double nx=0.,ny=0.,depth=0.,x=0.,y=0.; };   // normal from the first to the second
struct Driver;
Body2 ShapeOf(const Driver& car);
bool Touching(const Body2& a,const Body2& b,Contact& c);
// Exchanges momentum and turn. Returns the closing speed along the normal, or 0 when they part.
double Collide(Body2& a,Body2& b,const Contact& c,double bounce);

// A vehicle that was hit hard enough to leave its lane or its parking spot. It has a body in Game::bodies; the numbers
// here are what that does. Whoever changes one of them (a new push, a step aside) moves the body along with it.
enum class Owner : uint8_t { Driver, Ride, Extra };
struct Loose {
    Owner owner=Owner::Driver;
    int id=-1;                 // index among the drivers, the fleet or the extras
    double x=0.,y=0.,z=0.;     // the middle of the body
    double vx=0.,vy=0.,vz=0.;
    double yaw=0.,pitch=0.,bank=0.,spin=0.,tip=0.,tumble=0.;
    double halfL=2.3,halfW=.95,halfH=.72,mass=1.4;
    double rest=0.,age=0.,flat=0.,right=-1.,smoke=0.,quiet=0.;
    bool grounded=false,wet=false;
    Pose Shown() const;        // where to draw it: the ground point under an upright car
    int body=-1, tries=0;      // its body, and how often it tried to get back on its wheels
    double seen[12]={};        // the numbers as the body last wrote them
    double leant=0.;           // how long he has been pushing it along
};

// A piece of debris.
struct Bit {
    Scrap kind=Scrap::Panel;
    int tint=0;
    double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.;
    double yaw=0.,pitch=0.,bank=0.,spin=0.,tip=0.,tumble=0.;
    double size[3]={.5,.4,.05};
    double life=0.,hot=0.;     // seconds left, and seconds it still burns
    bool still=false;
    body::Quat q;              // how it is turned: the middle of a wheel is its axle, lying along y
    int body=-1;               // sheets, bars, planks and wheels have weight; glass and leaves only fall
};

// Something breakable and, once it is hit, the way it flies.
struct Frail {
    Brittle kind=Brittle::Sign;
    double x=0.,y=0.,z=0.,high=1.,wide=.3;   // the foot, the height and half the width
    double halfX=0.,halfY=0.;                // its footprint, for the longer ones
    int wall=-1;
    double top=0.;                           // the height of that wall when it stands
    // While down: how far its middle moved and how it is turned; `tilt` is how far it leans over.
    double dx=0.,dy=0.,dz=0.,tilt=0.,dir=0.;
    body::Quat q;
    int body=-1;
    double low=0.;                           // the centre of mass, above its middle
    double rest=0.;
    bool down=false,still=false;
    double core=0.,coreX=0.,coreY=0.;        // a pole or a trunk: how thick it is where he bumps into it, and where that is from its foot
};

// What happened during the last step, for the pictures, the sounds and the guide.
struct Happening {
    enum Type : uint8_t { Crunch, Tap, Scrape, Wall, Break, Blast, Splash, Poof, Honk, Beep, Eject, Fresh, Thump, Scatter, Knock } type=Crunch;
    double x=0.,y=0.,z=0.;
    double nx=0.,ny=0.;        // which way it went
    double power=0.;           // closing speed in m/s, or the size of a blast
    int id=-1;                 // the breakable or the kind, where there is one
    bool mine=false;           // the player's own ride was in it
};

namespace handje { struct Vrij; }
class Crash
{
    friend class Work;
    friend struct handje::Vrij;
public:
    // Limits, in m/s. The headless tests and the README name them too.
    static constexpr double Tap=4.5;             // below this a car is only nudged, and honks
    static constexpr double Hard=9.;             // below this a hit leaves no damage
    static constexpr double DiveLimit=21.;       // straight down into the ground
    static constexpr double RamLimit=16.;        // an aircraft against a building
    static constexpr double BoatLimit=30.;       // a boat against rocks, a quay or a ship: only on the turbo
    static constexpr double Fuse=2.;             // seconds of beeping before the bang
    static constexpr int MostLoose=24, MostBits=160;

    std::vector<Loose> loose;
    std::array<Bit,MostBits> bits{};
    std::vector<Frail> frails;
    std::vector<Happening> events;
    std::vector<Happening> later;                   // what broke or went off in the game of a friend: here it does so in the next step
    // Scripted cars outside the lanes: the two jumpers, the sprint rival and whoever joins.
    struct Extra { Pose p; double halfL=2.4,halfW=1.,mass=1.4; bool on=false, gone=false; };
    std::array<Extra,8> extras{};                   // the last four: the lorries of the sand yards
    const std::vector<int>& Nearby() const { return close; }   // the drivers near him in this frame
    RoadNetwork* roads=nullptr;       // set by the renderer, and by the tests
    Pose eye;                         // the camera: nothing disappears while he is looking
    bool watched=false;               // the renderer sets `eye`; otherwise the player's own pose counts

    std::array<double,VehicleCount> condition;   // 1 as new, 0 about to blow
    double fuse=0.;                   // seconds left of the beeping
    int fused=-1;                     // the ride that beeps
    int lost=-1;                      // the ride that blew up and is on its way back
    bool ejected=false;               // he is in the air because of it
    // On foot against a wall: the step he made last, whether this one goes straight back again, and whether he may step back off a ridge here (once, not over and over).
    void Tread(const Pose& now,double dt) { trodX=now.x-lastX; trodY=now.y-lastY; lastX=now.x; lastY=now.y; ridge=std::max(0.,ridge-dt); }
    bool Back(double x,double y) const { const double was=std::hypot(trodX,trodY),is=std::hypot(x,y); return was>1e-4 && was<.4 && is>1e-4 && x*trodX+y*trodY<-.25*was*is; }
    bool Ridge(const Pose& at) { const bool same=ridge>0. && std::hypot(at.x-ridgeX,at.y-ridgeY)<.1; ridge=.6; if(!same) { ridgeX=at.x; ridgeY=at.y; } return !same; }
    double kickX=0.,kickY=0.,twist=0.;   // what a hit leaves on the player's ride
    double slow=0.;                   // seconds of slow motion left, in real time
    int blasts=0, broken=0, hits=0;   // counters since the start
    double quake=0.,quakeX=0.,quakeY=0.; // the last bang, for whoever stands around

    Crash() { condition.fill(1.); }
    int AddFrail(Brittle kind,double x,double y,double z,double high,double wide,double halfX=0.,double halfY=0.,int wall=-1);
    // More parts joined it: the same thing on another footprint, or taller.
    void Reshape(int id,double x,double y,double z,double high,double halfX,double halfY);
    // What stands there and has no wall of its own: a trunk, a lamp post, a sign. Solid for him on foot and for a ride that is too slow
    // to knock it over. False when it lies down, or when a wall of Game::walls does this already.
    static bool Upright(const Frail& f,Block& b);
    bool Post(const Pose& from,double x,double y,double z,double radius) const;       // is he against one? (On foot; out of it is always possible.)
    void Core(int id,double radius,double x=0.,double y=0.) { Frail& f=frails[size_t(id)]; f.core=radius; f.coreX=x; f.coreY=y; }
    // The breakables around a place, for whatever bumps into one.
    template<class See> void Posts(double x,double y,double reach,See&& see) const { spots.Near(x,y,reach,[&](int id) { see(id,frails[size_t(id)]); }); }
    // Wall look-ups by square. They follow Game::walls as it grows.
    const Squares& Walls(const std::vector<Block>& walls) const;
    void Lie(Squares&& known,size_t walls) { blocks=std::move(known); counted=walls; }                  // all walls at once, as they lay before
    void Rebuilt(int id,const Block& b) { if(size_t(id)<counted) blocks.Add(id,b); }     // that wall is larger than it was

    void Begin(Game& g,double seconds);          // once per frame, before the player moves
    void Step(Game& g,double dt);                // every substep, after he moved
    void Plough(Game& g,const Pose& prev);       // breakables and barrels in front of him
    // A wall against the body or the nose: he slides along it or bounces off. False when an
    // aircraft only brushes a building and should hop away from it.
    bool Met(const Game& g,const Pose& prev,double radius);
    bool Bounce(Game& g,const Pose& prev,double radius,double gas,double steer,double dt);
    bool Ledge(Game& g,const Pose& prev,double radius,double gas,double steer,double dt);
    // The rest of the ride, by its real outline: corners, flanks, tail and wings come out of whatever they went into (IslandOutline.cpp).
    void Contour(Game& g,const Pose& was,const Control& c,double dt);
    void ContourOud(Game& g,const Pose& was,const Control& c,double dt);     // as it was in package 8, for Game::wens.oud
    void Shoulder(Game& g,const Control& c,double dt);
    // He himself on foot against what is parked or waits in the street (IslandOutline.cpp).
    void Around(const Game& g,double x,double y,double reach,const std::function<void(const struct Rim&,const Pose&)>& see) const;
    bool Parked(const Game& g,const Pose& from,double x,double y,double z,double radius) const;
    int Parking(const Game& g,double x,double y,double z,double radius,double (&out)[3][3],int count) const;     // the ways out of it, beside Game::Askance
    double Under(const Game& g,double x,double y,double z) const;      // the underside of a wing above him
    void Afoot(Game& g,const Pose& was,const Control& c,double dt);
    bool Bumper(const Game& g,const Pose& prev);
    bool ledge=false;          // a step in the land: he bumps against it, but nothing breaks
    double Given() const { return given; }        // how much the sides of his ride give, because he is wedged and trying to get out
    double Pressed() const { return press; }     // seconds that he leans on another car
    // An aircraft touched the ground. True when it was hard enough to blow up.
    bool Touchdown(Game& g,const Pose& prev,double gas);
    bool Aground(Game& g,const Pose& prev);      // a boat ran into the land
    double Hump(const Game& g,const Pose& p,double floor,bool wheel=false) const;   // the roof under a monster truck, or under one of its wheels
    void Blast(Game& g,double x,double y,double z,double size,int except=-1);
    void Light(Game& g,int prop,double delay);   // a barrel starts to go
    void Boom(Game& g);                          // the player's ride, now
    void Boarded(Game& g,int next);              // the player changed rides
    void Renew(Game& g);                         // whatever was lost is back where it belongs
    void Clear(Game& g);                         // everything loose is gone, everything broken stands
    double Lead() const { return beat; }         // seconds since the last step of the bodies: draw them that much further on
    double Pace(double real);                    // slow motion: seconds of play for these real seconds
    double Wear() const { return wear; }         // damage of the ride he is in, smoothed for the eye
    bool Tossed(int ride) const { for(const Loose& l:loose) if(l.owner==Owner::Ride && l.id==ride) return true; return false; }     // knocked about, and not back yet
    bool Unseen(double x,double y,double far=150.) const;
    Pose GiveWay(const Game& g,Pose ship,double length) const;   // a ship steering clear of his boat
    static double Mass(const Model& m);
    Body2 Shape(const Game& g,int ride) const;   // the box other things feel of a ride
private:
    void Hurt(Game& g,double dv,bool blast=false);
    void Arrive(Game& g,double dt);
    void Steer(Game& g,double vx,double vy);     // gives the player's ride this velocity
    void Knock(Game& g,double x,double y,double z,double dvx,double dvy,double spin);   // how his car turns and rocks under a blow
    void Players(Game& g,double dt);
    void Movers(Game& g);                        // he, his ride and everything that drives, for the loose things
    void Pushes(Game& g);                        // and what they felt of it
    void Knocks(Game& g);                        // sounds, kicks and barrels that go off
    void Bodies(Game& g,double dt);
    void Embody(Game& g,Loose& l,double dt);             // gives it a body, or tells the body what somebody else changed
    void Report(Game& g,Loose& l);               // and back
    void Debris(Game& g,double dt);
    void Frails(Game& g,double dt);
    void Stand(Game& g,Frail& f);
    bool Topple(Game& g,int id,double vx,double vy,double power);
    void Scatter(double x,double y,double z,double vx,double vy,double power,int count,Scrap kind,int tint);
    int  Throw(Game& g,Owner owner,int id,bool insist);   // index in `loose`, or -1 when it is full
    bool Settle(Game& g,Loose& l,double dt);     // true when it is done and can go
    void Release(Game& g,const Loose& l,bool puff);
    void Strike(Game& g,Body2& me,int l,const Contact& c);
    double Mow(Game& g,const Body2& me,bool mine);        // tonnes of scenery he went through
    static bool Climbs(const Model& m);          // the monster truck rolls over cars
    void Say(Happening::Type type,double x,double y,double z,double power,double nx=0.,double ny=0.,int id=-1,bool mine=false);
    double Ground(const Game& g,double x,double y,double z) const;
    double Chance();
    mutable Squares blocks,spots;
    mutable size_t counted=0;
    size_t planted=0;
    std::vector<int> close;                      // drivers near the player this frame
    std::vector<int> fallen,waiting,strayed;     // frails that are down, drivers without a lane, rides away from home
    std::vector<Body2> ships;                    // the boats around him, when he sails
    double beat=0.,clatter=0.;                   // the clock of the bodies, and how much noise may still be made
    struct Mover { body::Tag tag; int id,body; double yaw,turn; body::Vec v; bool seen; };
    std::vector<Mover> movers;
    std::vector<int> hulks;                      // the bodies of what is loose
    bool Open(const Game& g) const;              // is there a way round it for him?
    int heaves=0;                                // how often he already heaved at it
    double jam=0.,footX=0.,footY=0.;             // seconds that he pushes against something that stays put, and where he last put his feet
    std::array<int,MostBits> pieces=[] { std::array<int,MostBits> a{}; a.fill(-1); return a; }();
    struct Wick { int prop; double left; };
    std::vector<Wick> wicks;
    double beep=0.,back=0.,quietTime=0.,honk=0.,press=0.,wear=0.,scrape=0.,crunch=0.,shield=0.,breath=0.;
    double nose=0.,flank=0.,blunt=0.;            // the circle that met a wall: how far ahead of the middle, how far to the left, and its size
    // And when that was a corner of the bumper: the wall, which way is out of it, which way it runs, and how far the whole
    // ride would have to go along it, back or forth, to be past its end.
    struct { int wall=-1; double nx=0.,ny=0.,tx=0.,ty=0.,deep=0.,was=0.,past[2]={}; } struck;
    struct Quest { int at=-1,ride=-1; double due=0.,nearest=1e9; Pose me,best; std::vector<Waypoint> dead; } quest;     // the search for the place of his new ride, one look in a picture
    double pressed=0.; int pushed=-1;           // how long he pushes slowly against a post, and which: then it gives way
    double leaned=0.;          // how long he has been pushing against something with his nose (or, backwards, with his tail)
    double sheer=0.;            // how fast he turns away from what sticks out ahead
    double perch=0.;            // how long he has been lying on top of something he slides off
    double slipX=0.,slipY=0.;   // and the way to the nearest place beside it, once he does not get off by himself
    double inside=0.; bool through=false;  // how deep he was in something a step ago; and he was put down in it, so it lets him go
    double wriggle=0.,given=0.,yielded=0.; // how long he has been steering in a spot he does not get out of, and how much the sides give there
    bool squeezed=false;        // something on both sides of him
    double recent=0.;                            // damage of the last two seconds: one pile-up is one crash
    double leanX=0.,leanY=0.,propped=0.,corner=0.; // the last wall he leaned on, and how long he still sits in a corner of two
    double trodX=0.,trodY=0.,lastX=0.,lastY=0.,ridge=0.,ridgeX=0.,ridgeY=0.;
    double aground=0.;                              // seconds with his bow against a bank; the sign is the side it comes round to
    double stuck=0.,clearing=0.;                   // seconds of pushing against a wall, and the way out
    int boarding=-1;                             // the new boat he is floating down to
    Pose spot;                                   // where the lost ride comes back
    uint32_t seed=90210u;
};
}
