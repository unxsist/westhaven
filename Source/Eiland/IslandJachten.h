#pragma once

// The marina between the great bridge and the railway bridge, and what he can do there. Twelve yachts lie at the middle jetty with their sails rolled up:
// he pulls at the rope and a sail as high as a house goes up, every one with another picture on it; two who pull together make the balloon sail blow
// open as well, and once all twelve stand the whole harbour has a party. Six little sailing boats with children go round behind the boat of their
// teacher like ducklings; whoever sails past them with his own boat has them behind him, wherever he goes, until they turn for home. And the duck:
// a yellow boat for two that a lift takes out of the water and through the wash, with brushes, foam and a new coat of paint every time; the other
// one stands at the big button and squirts. Everything follows a clock or one message, so two who play together see the same.
// Part of Game.werf (IslandWerf.h). No engine types. Pictures: IslandJachtShow.cpp; models: Tools/werf/jacht.py; places: IslandJacht.inl.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Werf;

struct Jachten
{
    struct V { double x=0.,y=0.,z=0.; };
    struct Body { V at; double yaw=0.,pitch=0.,roll=0.; };
    // ---- Where everything is. Metres above the sea; the numbers of Tools/werf/jacht.py.
    static constexpr double X=1363.,Y=273.,Quay=3.04,QuayX=1455.,JettyZ=1.25,JettyX0=1299.,JettyX1=1451.,JettyHalf=2.3,Gap=94.;      // three jetties, Gap apart
    static constexpr double JettyY(int k) { return Y+(k-1)*Gap; }

    // ---- The sails.
    static constexpr int Yachts=12;
    struct Berth { double x=0.,y=0.; int side=1; };                                   // the middle of the hull; side: which way its bow looks (-1 north, 1 south)
    static Berth Lies(int yacht) { const int s=yacht%2?1:-1; return {1312.+yacht*11.,Y+s*(JettyHalf+6.55),s}; }
    struct Sail { bool up=false; double high=0.,balloon=0.,since=99.; int pulls=0; bool two=false; int8_t by=-1; };
    std::array<Sail,Yachts> sails; double party=1e6; int parties=0;
    int Up() const { int n=0; for(const Sail& s:sails) n+=s.up && s.high>.9; return n; }
    static constexpr double Party=46.;
    bool Feast() const { return party<Party; }
    unsigned Which() const { unsigned m=0; for(int i=0;i<Yachts;i++) if(sails[size_t(i)].up) m|=1u<<i; return m; }      // for his save
    void Hang(unsigned which) { for(int i=0;i<Yachts;i++) { Sail& s=sails[size_t(i)]; s.up=which>>i&1; s.high=s.up?1.:0.; } }

    // ---- The little boats that follow.
    static constexpr int Little=6;
    static constexpr double RoundX=1368.,RoundY=320.,RoundA=52.,RoundB=17.,RoundTime=118.;                                   // the round of their teacher, in the water between two jetties
    struct Boat { double x=0.,y=0.,yaw=0.,v=0.,ox=0.,oy=0.,wob=9.,cheer=9.; };
    std::array<Boat,Little> little; Body teacher;
    int leads=-1; bool homeward=false; double lost=0.; int joined=0;                  // leads: -1 the teacher, 0 to 7 the number of who has them behind him
    double Trail() const { return way.empty()?0.:way.back().s; }

    // ---- The duck and the wash. Seconds since somebody stepped in.
    static constexpr double DuckX=1445.6,DuckY=226.,Float=.30,HighZ=5.2,BrushX=1470.,PaintX=1481.,DryX=1492.,ButtonX=1467.,ButtonY=217.2,StepX=1446.4,StepY=228.9;
    static constexpr double Waits=1.6,Lifts=7.2,Rolls=13.4,Foams=21.4,ToPaint=24.,Paints=29.,ToDry=31.6,Dries=38.,Backs=47.,Lowers=53.,Home=54.6;
    double t=1e6; int washed=0; double squirt=9.,squeeze=9.; int squirts=0;           // squirts: how often somebody pressed the button
    bool Away() const { return t<Home; }
    Body Duck(double at) const; Body Duck() const { return Duck(t); }
    double Lift(double at) const;                                                     // where the lift stands, along the quay
    double Strap(double at) const;                                                    // how high its slings hang
    int Colour() const { return (washed-(Away() && t<ToPaint+2.4?1:0)+60)%6; }        // its coat: a new one from the paint shower on
    double Foam() const;                                                              // how much of it is under the foam, 0 to 1
    double Blow() const { return Away() && t>ToDry && t<Dries?1.:0.; }
    V Point(const Body& b,double x,double y,double z) const;
    V Sits(int place,double at) const;
    int place=0; std::array<int8_t,8> mates{-1,-1,-1,-1,-1,-1,-1,-1};
    bool Other(int which) const { for(int8_t m:mates) if(m==which) return true; return false; }

    // ---- What lies there besides, and everything solid: for the world and for the tests.
    enum class Hull : uint8_t { Cruiser, Sloop, House };
    struct Guest { Hull what=Hull::Cruiser; double x=0.,y=0.,yaw=0.; int colour=0; };
    static const std::vector<Guest>& Guests();
    static constexpr double TowerX=1481.,TowerY=Y,Balcony=Quay+10.9,LiftY=TowerY+5.9,ShopsX=1488.,ShopsY=303.;
    static std::vector<V> Slide();                                                    // the yellow one round the tower
    static void Stand(Game& g);

    enum class Say : uint8_t { Pull, Top, Balloon, Drop, Party, Follow, Join, Bye, Bump, Aboard, Lift, Roll, Brush, Paint, Dry, Splash, Squirt, Kwak, Out };
    struct Event { Say what=Say::Pull; double x=0.,y=0.,z=0.,size=1.; int which=0; };
    std::array<Event,32> ring; int events=0;
    void Tell(Say what,const V& at,double size=1.,int which=0) { ring[size_t(events&31)]={what,at.x,at.y,at.z,size,which}; ++events; }

    // ---- What it means to him.
    enum class Offer : uint8_t { Nothing, Hoist, Strike, In, Button };
    Offer Near(const Game& g,int* which=nullptr) const;
    bool Use(Game& g,Werf& w);
    enum Kind_ : int { Hauls=70, Leads=71, Washes=72, Presses=73, Sitting=74 };       // Werf::Note::kind
    void Hear(int kind,int which,double a,double b,double c);
    void Step(Game& g,Werf& w,const Control& c,double dt);
    bool Solid(double x,double y,double z,double radius,double tall) const;           // the duck where it lies, the legs of the lift
    static constexpr double Leg=5.2,Wide=1.7;                                         // the four legs of the lift: beside the duck, and along the quay
    void Leave(Pose& p) const;
    Jachten();
private:
    void Haul(int yacht,bool up,int who);
    void Press(double x,double y);
    void School(Game& g,Werf& w,double dt);
    struct Mark { double x,y,s; };
    std::vector<Mark> way,crumbs;                                                     // where the leader came along; and the way from their own water to here
    V chief; double told=0.,back=0.,pause=0.; bool started=false;
    V OnWay(double s) const;
    void Lay(double x,double y);
    Body Taught(double clock) const;
};
}
