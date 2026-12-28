#pragma once

// The view from his own seat: which rides have one, where his eyes are, how the cabin goes along with the ride and how the
// picture gets there from behind the ride and back. Plain arithmetic without engine types, like the camera behind him
// (IslandView.h): the pilot copies the result (IslandSeatShow.cpp), and Tests/Seat.cpp plays for hours with it.
// Everything in metres and radians, as the ride itself sees it: ahead, to the right, up.
#include "IslandView.h"

namespace island
{
namespace seat
{
using sight::Point;

// What sort of place he sits in. Nose: there is nothing worth seeing inside, so the picture is taken from the bonnet, the nose or the bow.
enum class Room : unsigned char { Nose, Car, Truck, Open, Bars, Plane, Heli, Boat };
struct Patch { Point mid,normal; double wide=0.,high=0.; };          // a flat place on the dashboard, in the real model
struct Pane { Point mid,normal,up; double low=0.,high=0.,left=0.,right=0.; };      // from its middle, along the glass
struct Cabin
{
    const char* id;              // of the body, not of the ride: a taxi and a police car may share one
    Room room=Room::Nose;
    Point eye;
    Point hub,axis;              // the middle of the steering wheel, and the way it points: at him
    double rim=0.;               // half its width; 0: there is no wheel to turn
    double plane=0.;             // the rim lies this far from the hub, towards him
    Patch dials;                 // where ours are drawn; wide 0: nowhere
    Point beside;                // the seat next to him, z 0: none
    Point hang;                  // where something can dangle, z 0: nowhere
    Pane screen;                 // the windscreen; high 0: none
    double tilt=-.05,fov=76.;    // how far down he looks by himself, and the lens
    bool own=false;              // it has a model of its inside (SM_<id>_In)
    int hands=0;                 // no round wheel: 2, the ends of a yoke or handlebars; 1, the top of a stick
    Point grip[2]{};             // the left one first
    int pod=0;                   // no dashboard: the dials have a little housing of their own; 1 on the ride, 2 on what he steers with
    // The mirrors: where the glass is, which way it faces, and how big. side: 0 the one in the middle, -1 on the left door, 1 on the right one.
    struct Glass { Point mid,normal; double wide=0.,tall=0.; int side=0; bool housing=false; } mirror[3]={};      // housing: the model has none, ours hangs there
    double hold=0.,deep=0.;      // where his hands close round the rim, at ten to two: so far from the hub, and so far before it (Tools/Mods/greep.py); 0: just within the edge
};
// The place of this ride, or a nose view that fits any model.
Cabin CabinOf(const Model& ride);
const Cabin* Known(const char* body);

// How the ride is drawn: where its middle on the ground is, and how it leans (as the engine turns things: yaw, then pitch, then roll).
struct Stand { double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,roll=0.; };
Point Place(const Stand& s,const Point& p);        // a place of the ride in the world
Point Own(const Stand& s,const Point& p);          // and the other way round

// Limits for whoever is six, for everything he did not do with the mouse. Tests/Seat.cpp guards them.
constexpr double Degree=sight::Degree;
constexpr double TurnMost=118.*Degree,TurnKick=420.*Degree;      // a second, and a second per second
constexpr double NodMost=34.*Degree,NodKick=150.*Degree;
constexpr double RollCar=2.2*Degree,RollAir=7.*Degree,RollBoat=2.*Degree;
constexpr double LensMost=13.;
constexpr double HeadYaw=2.45;                                   // over his shoulder, not through his own back

// Follows something that jerks without jerking itself: it never gathers speed faster than `most`, and does not swing past.
struct Glide {
    double at=0.,vel=0.;
    void Set(double v,double speed=0.) { at=v; vel=speed; }
    // `going`: how fast the goal moves by itself.
    void Step(double goal,double going,double w,double most,double dt);
};

// How the ride moves that he sits in: his own, or the one a friend steers (IslandSamen fills it in for him then).
struct Mover {
    int who=int(Foot);                   // another number: another ride. Of a friend: Friends + the number of that friend
    int model=0; Kind kind=Kind::Car;
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,bank=0.,speed=0.,vz=0.;
    double steering=0.,acceleration=0.,rush=0.;       // -1..1; metres a second per second; 0..1, how much it is blown forward
    bool airborne=false,tumbles=false;                // tumbles: a somersault, a loop, work with an arm, something nobody should see from inside
    int place=0;                                      // 0 at the wheel, 1 beside that one (or right behind him), 2 and 3 on the back seat
    static constexpr int Friends=1000;
    bool Friend() const { return who>=Friends; }
};
Mover MoverOf(const Game& g);                         // his own ride
// Where the eyes are of whoever sits on that place.
Point EyeOf(const Cabin& cabin,const Model& ride,int place);

class Seat
{
public:
    static constexpr int Kinds=4;
    bool wish[Kinds]={};                 // car, boat, plane, helicopter: what he chose for that kind, kept in the save
    double in=0.;                        // 0 behind his ride, 1 in his seat
    Cabin cabin;                         // of the ride he is in
    Stand body;                          // his ride as it is drawn now: calmer than it really moves, while he is inside
    bool away=false;                     // it rolls, loops or works with an arm: for so long the picture is outside
    Point eyes;                          // where he looks from: his own place in it
    // A friend drives and he sits with him. Set before every Step, for as long as that lasts.
    Mover mate; bool rides=false;
    double shape=2.389;                  // how much wider than high his picture is: half a screen needs a wider lens

    static int Slot(const Model& m) { return m.shifts?0:m.kind==Kind::Boat?1:m.kind==Kind::Plane?2:m.kind==Kind::Heli?3:0; }   // the flying car stays one car, also in the air
    bool Seated(const Game& g) const { return rides || g.active!=Foot; }
    Mover Now(const Game& g) const { return rides?mate:MoverOf(g); }
    bool Wants(const Game& g) const { return Seated(g) && wish[Slot(ModelAt(Now(g).model))]; }
    bool Toggle(const Game& g);          // the one button; false on foot
    // Something else makes the picture (a race that starts, a photograph, the map): nothing of the inside is to be seen.
    void Leave() { in=0.; rest=0.; }

    // The mouse, as it came out of Chase::Look: what his hand really turned. With the button held he points and the ride turns.
    void Look(const Game& g,double dx,double dy,bool aims,double toward,double dt);
    // After the step, before the ride is drawn. `drawn` is how it would be drawn; what comes back is how it is drawn.
    // `pivot`: the height round which it leans.
    Stand Step(const Game& g,const Stand& drawn,double pivot,const sight::Scene& scene,double dt);
    // Before the camera behind him makes its picture: when he gets out, that one goes on from where his eyes were.
    void Hand(const Game& g,sight::Chase& chase);
    // The last picture from his seat, in the one moment that he got out of it (before Hand).
    const sight::Lens* Left(const Game& g) const { return seated!=int(Foot) && !Seated(g)?&last:nullptr; }
    void Soon() { rest=.75; }            // he looked through his own eyes while he got in: nothing to wait for
    // After it made its picture: that one, this one, or on the way.
    sight::Lens View(const Game& g,const sight::Lens& outside);

    // For the drawing of the cabin.
    double lead=0.;                      // how far he looks into the bend
    Point lift;                          // the ride stands so much higher than its place in the table: on floats, or deep in the water
    double Turning() const { return turning; }
    double Inside() const { return in; }
    double headYaw=0.,headPitch=0.;      // how far he looks round
    double asked=9.;                     // seconds since he pressed the button
    int side=-1;                         // through which window: -1 left, 1 right, 0 from above

private:
    bool Wild(const Mover& m) const;
    int Gap(const Game& g,const Stand& frame,const Point& from,const Point& eye) const;
    void Curve(const Point& from,const Point& eye,int way,Point (&at)[4]) const;
    int ride=int(Foot),model=-1,place=0;
    bool fresh=true;
    double apart=0.,reach=0.,hinge=0.,pace=0.,rest=0.,wild=9.,spin=0.,looks=0.; bool points=false;
    double wasYaw=0.,turned=0.,turning=0.,pull=0.,push=0.;
    sight::Track x,y;
    Glide z,yaw,pitch,roll,nod,rock,bend,glanceYaw,glancePitch;
    double Been(double ago) const;
    double Brace(const Game& g,const Mover& p,double off,double low) const;      // how hard his eyes brake before a landing, m/s2; 0: nothing to brace for
    bool braces=false;
    bool looped=false; double floats=0.,rises=0.,nose=0.,wing=0.,plain=0.;   // a looping begins: how much higher his eyes still come, and how fast; how it lay; and how straight the way out is
    static constexpr int Trail=48,Looks=7; static constexpr double Every=.055;
    Point trail[Trail]; int trails=0;          // x: how long ago, z: how high the ride was
    double high=0.,rise=0.;                    // how fast the ride goes up, smoothed
    double fov=76.;
    Point sway;
    Stand soft;                          // the ride as he feels it, also while it is on its way back to what it is
    bool moves=false;                    // it is about to leave the one place for the other
    bool on=false;                       // on the way in, or out
    sight::Lens last; int seated=int(Foot);  // the last picture from his seat, and of what
};

// And the same on his own feet: through his own eyes. The camera behind him goes on underneath, unseen, so all keys mean what they
// always mean and the way back flows. Nothing bobs: his eyes glide, stairs are a slope to them, and a jump ends in his knees.
class Eyes
{
public:
    bool wish=false;                     // what he chose, kept in the save
    double in=0.;                        // 0 behind him, 1 through his eyes
    double asked=9.;                     // seconds since he pressed the button
    double tall=1.2;                     // how high his eyes are; a grown-up, a giant: that much more (IslandMotion.cpp)
    double pitch=-.05;                   // up and down, his own
    double body=0.;                      // which way his body stands, for whoever looks down at himself
    // Things that nobody can follow from inside: a loop, building, the space station, somebody else at the wheel.
    static bool Free(const Game& g);
    bool Toggle(const Game& g);
    void Leave() { in=0.; rest=0.; }
    void Look(const Game& g,double dx,double dy,double dt);
    // `before`: the picture that was on the screen until now, when that was not the one behind him (he got out of a ride in which he looked out of
    // the window). `outside`: the one behind him, `yaw`: which way he looks there.
    sight::Lens View(const Game& g,const sight::Lens& outside,double yaw,const sight::Lens* before,const sight::Scene& scene,double shape,double dt);
    const sight::Lens& Last() const { return last; }
    // He got into something: the picture behind it begins where his eyes were. True: it did.
    bool Hand(const Game& g,sight::Chase& chase) { if(in<=.3 || g.active==Foot) return false; chase.Adopt(last.eye,last.yaw,last.pitch,last.fov); in=0.; return true; }
private:
    bool fresh=true,over=false;
    double rest=9.,looks=0.,rise=0.,slope=0.,pace=0.,fov=78.,was=0.;
    Point at0;
    sight::Track x,y;
    Glide z,nod,high;
    sight::Lens last,from;
};

// And on everything that carries him without being a ride of his own: a roller coaster, a dinosaur, an animal, a raft, a zip line. Whoever
// carries him says in one line where he sits (AIslandPilot::PerchCamera), and the same button works there.
struct Carrier {
    int who=1;                           // another number: something else
    Point at,ahead{1.,0.,0.},up{0.,0.,1.};       // where he sits, the way that seat points, and its own up; world, metres
    double high=.62;                     // his eyes above that
    double steps=0.;                     // it walks: 1. So much of its bobbing never reaches his eyes
    bool wild=false;                     // over his head in a moment: seen from outside for that long. What stands upside down is found by itself
    double loose=0.;                     // it spins under him (a bumper car): 1. His head turns along calmly, and the nose swings before his eyes
};
// A bumper car spins faster than any young child wants to see from the inside: so much of his steering is left, from outside to inside.
constexpr double BumperSteer(double in) { return 1.-.46*in; }
class Perch
{
public:
    static constexpr int Kinds=3;        // what runs on rails and ropes, what lives, and the rocket: there he sits inside from the start
    bool wish[Kinds]={false,false,true};
    double in=0.,asked=9.;
    double headYaw=0.,headPitch=0.;
    bool away=false;
    void Toggle(int kind) { wish[kind]=!wish[kind]; asked=0.; rest=9.; }
    void Leave() { in=was=0.; rest=0.; fresh=true; }
    void Look(double dx,double dy,double dt);
    sight::Lens View(const Carrier& c,int kind,const sight::Lens& outside,double shape,double dt);
    const sight::Lens& Last() const { return last; }
private:
    int who=0; bool fresh=true;
    double rest=9.,looks=0.,pace=0.,was=0.,fov=78.,wasYaw=0.,rate=0.,wasZ=0.,rise=0.,upright=9.;
    Glide yaw,nod,roll,z,glanceYaw,glancePitch; sight::Track x,y;
    sight::Lens last;
};
}
}
