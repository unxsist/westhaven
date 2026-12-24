#pragma once
// The rocket of the launch centre by the sea. It counts down, goes up, lets its two boosters go, and they come home by themselves and land side by
// side; its body comes back too, and the arms of the tower catch it out of the air. Then it is put together again before his eyes: the boosters hop
// back into their places, a crane lifts a new nose out of the ground. Whoever stands at the gate or at the hatch at the top of the tower may come
// along: out through the hatch with a parachute on the way up, or all the way to the space station, where he floats around in his suit until a capsule
// takes him home, onto the biggest cushion in the world. Where every part is follows from the stage and the clock alone, so two who play together see the
// same. The station and the moon: IslandRuimte.h. Plain arithmetic in metres and seconds. Included by IslandSim.h.

namespace island
{
class Game;
struct Control;

struct Spaceport
{
    enum Stage : uint8_t { Waiting, Counting, Rising, Away, Landing } stage=Waiting;
    static constexpr double Rest=70.;        // seconds on the pad between two flights
    static constexpr double Count=20.;       // the countdown that everybody sees
    static constexpr double Boarded=12.;     // and the short one once he is aboard
    static constexpr double Ignition=2.6;    // the engines light before it lets go
    static constexpr double TopHeight=3400.; // where it goes out of sight
    static constexpr double Jump=1500.;      // the height the guide talks about when he may jump
    static constexpr double Low=150.;        // from here on the hatch opens for a parachute jump
    static constexpr double Beyond=9.;       // seconds out of sight
    static constexpr double Descent=20.;     // seconds back down to the pad: until Grip through the air, until Held the arms close, then they set it down
    static constexpr double Grip=15.5, Held=16.8, Caught=14.;      // Caught: how high above its table the arms take it
    static constexpr double FirstSight=900.; // how close he has to be to hurry the countdown along
    // The launch table: where the engines stand, and the floor of the platform around it (Tools/werf/lanceerplan.py).
    static constexpr double Table=Ground+15.5, Deck=Ground+6.;
    static constexpr double TowerY=RocketY-24.;                    // the middle of the tower; the crane turns round this line
    // The gate at the foot of the pad.
    static constexpr double LiftX=RocketX-46., LiftY=RocketY;
    // The hatch at the end of the arm of the tower, where he sits in the capsule.
    static constexpr double Seat=Table+60.;
    static constexpr double HatchX=RocketX, HatchY=RocketY-6.2, HatchZ=Seat;
    static constexpr double Slide=8.;        // metres that the arm goes back before the start
    // The space station, high over the middle of the islands, and the way home.
    static constexpr double StationX=400., StationY=200., StationZ=9000.;
    static constexpr double Dock=18.;        // his seat hangs this far below the middle of the station when the capsule is fast
    static constexpr double Roam=140.;       // he floats freely this far from the station, and is drawn back beyond
    static constexpr double Homeward=43.;    // seconds in the capsule from the station to the ground
    static constexpr double Glow=12.;        // of which the first part falls through the sky, glowing
    static constexpr double Bounce=39.;      // when it meets the cushion
    static constexpr double Chutes=900.;     // where the parachutes open
    static constexpr double LandX=RocketX-88., LandY=RocketY+58.;   // the middle of the great cushion, between the pad and mission control
    static constexpr double Cushion=17., CushionHigh=2.4;           // its radius and its height
    static constexpr double Drifts=42.;      // he can steer the parachutes this far from its middle

    double clock=25.;      // seconds left of waiting, counting or staying away; seconds since otherwise
    double height=0., speed=0.;
    bool aboard=false;
    int flights=0, trips=0;
    // For the pictures, the sounds and the guide: what happened, one bit each. Whoever
    // reads them clears them.
    enum Event : unsigned { Started=1, Ignited=2, Liftoff=4, Hatch=8, Touchdown=16, Orbiting=32, Homebound=64, Parachutes=128, Landed=256, Button=512, Suited=1024,
                            Parted=2048, SidesDown=4096, Clasped=8192, NoseOn=16384, SideOn=32768, Blown=65536, Quiet=131072, TopParted=262144, Bounced=524288 };
    unsigned events=0;
    // His own trip after the rocket: floating at the station, or in the capsule on the way home.
    enum Trip : uint8_t { Grounded, Floating, Returning } trip=Grounded;
    double tripClock=0.;          // seconds into the part of the trip he is in
    double vx=0., vy=0., vz=0.;   // how he floats
    double driftX=0., driftY=0., driftU=0., driftV=0.;      // how far and how fast he steers the parachutes
    bool suit=false;              // the white suit: on for the flight, and his own clothes come back after it
    bool bail=false;              // he asked to get out below the height where the hatch opens
    bool hatch=false;             // he came in at the top of the tower, and gets out there again
    bool fell=false;              // he jumped out on the way up: his clothes come back when he lands
    int presses=0;                // launches started with the big red button
    int coat=1, smoke=0;          // the colour of the stripes on everything that flies here (0 white, red, yellow, green, blue) and of the smoke (white, red, yellow, green, blue, pink)
    int hat=-1;                   // what it wears on its nose: 0 nothing, 1 shark, 2 unicorn, 3 crown, 4 cap with a propeller, 5 cat, 6 Christmas hat; -1: he never chose, then it goes with the season
    static constexpr int Hats=7;
    static constexpr double HatX=RocketX-66., HatY=RocketY+30., HatWay=-.4266;          // the stand where he chooses it: it looks at the rocket
    bool pressed=false;           // this launch is one he started himself: until the rocket is back on its pad

    // ---- The parts of the rocket.
    static constexpr double SideOff=620., TopOff=2500.;             // the heights where the boosters and the body are let go
    static constexpr double SideDown=26.;                           // seconds that the boosters need to stand on the ground again
    static constexpr double Building=24.;                           // seconds until everything is on the rocket again
    static constexpr double SideX=6.1;                              // the boosters hang this far beside the body
    static constexpr double PadX[2]={RocketX+112.,RocketX+112.}, PadY[2]={RocketY+205.,RocketY+285.}; // where they land
    double apart=-1.;             // seconds since the boosters were let go; below zero: they sit on the rocket
    double made=Building;         // seconds since the body was put down: how far it is with being put together
    double bridge=1.;             // the arm with the hatch: 1 against the rocket, 0 drawn back
    struct Loose { double x=0.,y=0.,z=0.,tilt=0.,way=0.,flame=0.,legs=0.; bool seen=true; };        // tilt: how far it leans over, and in which direction
    static double Over(double height);                              // how far along its way to the station it is by then, 0 to 1
    static double OverX(double height) { return (StationX-RocketX)*Over(height); }
    static double OverY(double height) { return (StationY-RocketY)*Over(height); }
    Loose Body() const;           // the long body with the nine engines
    Loose Side(int i) const;      // 0 the western, 1 the eastern booster
    Loose Nose() const;           // the upper stage with the capsule on it
    // ---- With friends (kinds 50 to 59 of Werf::Note). Once something has begun it runs by itself, on the clock that all PCs share; so only the beginnings are
    // told, and every two seconds how it stands. Whoever sits in it knows best, then who pressed the button, then the lowest number.
    enum Told : int { Stands=50, Called=51, Comes=53, Painted=54 };
    struct Mate { bool aboard=false; double home=-1., at=0., x=0., y=0., heard=-99.; bool joined=false; };           // home: how far he was on his way home at the time `at`, below zero: he is not
    std::array<Mate,8> mates{};
    bool hand=false;              // one sits on top and one stands in mission control: he counts, a number for every press; the clock only creeps on by itself
    static constexpr double ButtonX=RocketX+9., ButtonY=RocketY+137.1;             // the big red button
    static constexpr double Slow=.36;             // this fast
    void Hear(Game& g,int kind,int which,double a,double b,double c,double d);
    void Call(Game& g);           // one number further
    bool Together(int* who=nullptr) const { for(size_t i=0;i<mates.size();i++) if(aboard?mates[i].aboard:trip==Returning && mates[i].home>=0. && mates[i].joined) { if(who) *who=int(i); return true; } return false; }
    double Homing(int who,double now) const { const Mate& m=mates[size_t(who)]; if(m.home<0.) return -1.; const double t=m.home+now-m.at; return t>=0. && t<Homeward?t:-1.; }
    static void Climb(double t,double& high,double& fast);       // how high it is so long after the start, for whoever watches
    bool Whole() const { return stage>=Counting?stage!=Landing:made>=Building; }
    // The two arms that catch it: degrees from closed, and metres above where they set it down.
    double ArmsOpen() const; double ArmsHigh() const;
    // The crane on top of the tower: which way it points, how high its hook is, and whether the lid of the shaft is open (0 to 1).
    double CraneWay() const; double HookHigh() const; double Lid() const;
    static constexpr double NoseLong=27., NoseFoot=44.;             // its length, and where it stands on the body
    static constexpr double ShaftWay=.36;                           // the shaft in the platform, seen from the tower: radians from the east
    static constexpr double Reach=24.;                              // from the tower to the rocket, and to the shaft
    static constexpr double ArmsAt=36.53;                           // above the table: where the arms carry the body by its pins

    bool Burning() const { return (stage==Counting && clock<Ignition) || stage==Rising || (stage==Landing && clock>Descent*.35 && clock<Held); }
    // 0 silent, 1 the full thrust of a launch.
    double Thrust() const;
    bool Weightless() const { return aboard && stage==Rising && height>StationZ-Seat-1500.; }
    bool Busy() const { return aboard || trip!=Grounded; }
    bool Hidden() const { return aboard || trip==Returning; }   // he sits in the rocket or in the capsule
    double Retreat() const { return Slide*(1.-bridge); }        // how far the arm has gone back
    bool AtLift(const Game& g) const;                         // at the gate below or at the hatch above
    bool AtButton(const Game& g) const;
    bool AtSuit(const Game& g) const;
    // Whatever the button means for him here. False when the launch centre has nothing to do with it.
    bool Use(Game& g);
    void Board(Game& g);
    void Leave(Game& g);           // out again before it goes, or through the hatch above
    void Press(Game& g);           // the big red button in mission control: the countdown begins
    void Dress(Game& g);           // the suit on, or off again
    void Return(Game& g);          // from the station: into the capsule and home
    void Land(Game& g);            // home at once: he stands beside the capsule
    void Recover(Game& g);         // the reset button: out of whatever he is in, onto the ground
    void Off(Game& g);             // the map takes him away: everything stops, and he goes where it says
    void Step(Game& g,const Control& c,double dt);
    void Float(Game& g,const Control& c,double dt);
    void Carry(Game& g) const;     // he sits in the nose, or in the capsule
    Pose Capsule() const { return CapsuleAt(tripClock,driftX,driftY); }          // where the capsule is on its way home
    static Pose CapsuleAt(double t,double aside,double along);
    // The arm with the hatch room is solid, also while it moves.
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;
    double Floor(double x,double y,double z,double f) const;
    // The boosters that are home on their circles: the hull is solid, and over a leg he walks up to it. The third is the rocket on its table, for whoever flies
    // there, the fourth the capsule he came home in. Solid only once nobody is in it any more.
    static constexpr double Hull=2.45,LegFrom=2.3,LegTo=10.45,LegWide=.46;
    static double LegHigh(double out) { return Ground+1.88-.1835*(out-2.5); }          // the upper side of a leg, so far from the middle
    std::array<bool,4> stands{};
    double rest=-1.;              // the clock of the capsule goes on after he climbed out of it, for as long as he is near; below zero: there is none
    int guest=-1; double guestAt=0.;       // the friend whose capsule is coming down: when that one is out, his lies there
    bool Home(int i) const { if(i==2) return !aboard && (stage==Waiting || stage==Counting); if(i==3) return rest>Bounce+3.7; const Loose b=Side(i); return b.seen && b.legs>=1. && b.z<Ground+.31; }
    bool Within(int i,double x,double y,double z,double radius,double tall,double* deep=nullptr) const;
private:
    double slip=0., nextTold=0.; int toldAs=-1,worn=-1; int Paint() const { return coat|smoke<<3|(hat+1)<<6; }
    bool Watched(const Game& g) const;                              // is anybody near enough to see it go
    int Rank() const { return aboard?(stage==Rising && height>TopHeight?3:0):trip!=Grounded?3:pressed?1:2; }
    void Share(Game& g,double dt); void Say(Game& g); void Adopt(Stage now,double at,double more,bool close);
    void Blow(Game& g);            // nobody stays under the flames: the steam lifts him up and sets him down further away
    template<class F> void Arm(F f) const;
};
// The stars that float around the space station, from the station's middle. The world adds them last of all.
inline constexpr double SpaceStars[5][3]={{-30.,14.,8.},{0.,-30.,12.},{40.,6.,-6.},{6.,50.,2.},{-18.,-52.,-10.}};
}
