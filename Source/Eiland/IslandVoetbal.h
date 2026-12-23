#pragma once

// A real football match for a young child: two teams of eight children on the pitch of the stadium, and he runs in and plays.
// The rules are only those that are fun. No offside, no fouls, no whistle that says no; the ball sticks kindly to his feet, team
// mates look for him, his shots are good ones, and at the end there is a cup. The other side is never ahead at the end.
//
// No engine types and nothing of Game: Tests/Voetbal.cpp plays a hundred matches with it. Metres, seconds, radians. The middle of the
// pitch is (0,0), the goals stand at x=-52.5 and x=+52.5. Team 0 (black and white, his) plays towards +x, team 1 towards -x.
// The same numbers in give the same match out: with two PCs one of them plays the match and tells the other (Pack and Unpack).
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
namespace voetbal
{
constexpr int Eleven=8;                            // of one team, the goalkeeper is the first
constexpr int Men=2*Eleven, Humans=4, Everyone=Men+Humans;       // a number below Men is a child of the team, Men+i is a player of flesh and blood
constexpr double Long=52.5, Wide=34.;              // half the pitch
constexpr double GoalWide=4., GoalHigh=3.24;       // half between the posts, and under the bar
constexpr double BoardX=58.6, BoardY=37.2;         // the ball does not roll further than this
constexpr double BallR=.20;
constexpr double Quick=5.2;                        // the fastest child without the ball

enum class Do : uint8_t
{
    Stand, Move, Pass, Shoot, Head, Volley, Slide, Dive, Lie, Rise, Hold, Throw, Cheer, Hug, Knees, Clap, Wave, Point, Stretch, Tumble,
    Aside, Lift, Juggle, Bow, Count
};
constexpr bool Moves(Do d) { return d==Do::Move || d==Do::Aside; }

struct Man
{
    double x=0.,y=0.,yaw=0.,speed=0.;              // on the pitch, looking along yaw
    double vx=0.,vy=0.;
    double tilt=0.,hop=0.;                         // a goalkeeper in the air: over to his left (+) or right, and how high
    Do doing=Do::Stand; double age=0.;             // seconds in this movement
    double way=0.;                                 // metres that he walked: for his steps
    int team=0,number=1;                           // on his back
    double luck=0.;                                // 0 to 1: who he is
    // ---- his thoughts
    double toX=0.,toY=0.,pace=0.;                  // where to, and how fast
    double think=0.,runs=0.,rest=0.,shy=0.;        // until he thinks again; seconds of a run into space; after a miss; before he may have the ball again
    double driftX=0.,driftY=0.;
    int marks=-1;
};
struct Human
{
    bool here=false;                               // on foot on the pitch: he plays
    int team=0; bool keeper=false;
    double x=0.,y=0.,yaw=0.,speed=0.,z=0.;
    double aim=0.;                                 // which way he wants it: his body, or the picture when he stands still
    bool press=false;                              // kicks, or calls for the ball
    // ---- what the match gives him
    double has=0.;                                 // seconds that the ball is at his feet
    double shy=0.,calls=0.,joined=0.;
    double waits=0.;                               // seconds of play since he had it: whoever waits longest is looked for first
    int kicks=0,goals=0,assists=0,saves=0;
    Do does=Do::Count; double age=99.;             // a movement of his own for his figure: Count is none
    double face=0.; bool turns=false;              // and which way he looks in it
};
struct Ball
{
    double x=0.,y=0.,z=BallR,vx=0.,vy=0.,vz=0.;
    double curl=0.;                                // metres a second squared, to its left
    double spinX=0.,spinY=0.;                      // how far it rolled, for whoever draws it
    int holder=-1;                                 // at whose feet, or in whose hands
    int last=-1,before=-1;                         // who touched it last, and the one before him
    int to=-1;                                     // who it is meant for
    bool shot=false; int verdict=0;                // on its way to a goal: 1 goal, 2 saved, 3 the bar and in, 4 just over or wide
    double aimX=0.,aimY=0.,aimZ=0.,fly=0.;
    double free=0.;                                // seconds that nobody has it
    bool net=false;                                // it lies in a goal
};

enum class Phase : uint8_t { Empty, Warm, Kickoff, Play, Restart, Goal, Aside, Cup, Penalties, Count };
enum class Says : uint8_t                          // what just happened, for sound, sparks and the big screen
{
    None, Kick, Shot, Save, Post, Goal, Theirs, Net, Bounce, Near, Kickoff, Joined, Pass, Header, Slide, Cup, Called, Corner, Caught, Lifted, Dog, Count
};
struct Word { Says what=Says::None; int who=-1; double x=0.,y=0.,z=0.,hard=0.; };

// What drives over the pitch: they hop aside in good time.
struct Car { double x=0.,y=0.,yaw=0.,speed=0.,half=1.,nose=2.; bool stops=true; };      // stops: the match waits at the side as long as it is there

// One moment of everybody, for the replay on the big screen and for the other PC.
struct Shape { float x=0.f,y=0.f,z=0.f,yaw=0.f,speed=0.f,tilt=0.f,age=0.f,way=0.f; uint8_t doing=0; bool on=false; };
struct Moment { std::array<Shape,Everyone> who; float bx=0.f,by=0.f,bz=0.f,sx=0.f,sy=0.f; };
constexpr int Beats=24, Kept=Beats*9;              // of the replay: a second, and in all

class Match
{
public:
    std::array<Man,Men> men;
    std::array<Human,Humans> humans;
    Ball ball;
    Phase phase=Phase::Empty; double clock=0.;     // seconds in this phase
    int score[2]={0,0}; int kit=0;                 // which colours the others wear, 0 to 5
    int matches=0,cups=0;                          // played to the end, and won by him
    int scorer=-1,helper=-1,goalSide=0;            // of the last goal; goalSide is the goal it lies in
    double played=0.;                              // seconds of this match
    int takes=0;                                   // team that kicks off or takes the corner
    double heat=0.;                                // 0 to 1: how exciting it is, for the crowd
    double cupX=0.,cupY=0.,cupZ=0.; bool cup=false; int bearer=-1;        // the cup: is it there, and who holds it
    std::vector<Word> words; int said=0;           // whoever reads them empties it; said counts on
    struct Hound { bool here=false; double x=0.,y=0.,yaw=0.,shy=0.; int nosed=0; } hound;        // his dog, when it runs along: a loose ball it noses back to him
    std::vector<Car> cars;                         // filled in before every step
    struct Net { double x=0.,y=0.,z=0.,push=0.; int hits=0; } net[2];
    int First=5;                                   // so many goals and there is a cup

    void Open(uint32_t luck);                      // the teams come out
    void Close();                                  // nobody there
    void Step(double dt);
    void Start(Phase what);                        // also from outside: Penalties, Warm
    bool Busy() const { return phase==Phase::Play || phase==Phase::Restart || phase==Phase::Kickoff; }
    bool Plays() const { for(const Human& h:humans) if(h.here) return true; return false; }
    int Him(int who) const { return who>=Men?who-Men:-1; }

    // Whom a kick of this human would go to now: Men+... or a man, -2 for a shot at the goal, -1 for nowhere. For the picture on the glass.
    int Target(int human) const;

    // ---- the replay
    const Moment& Back(double seconds) const;      // so long ago
    double Recorded() const { return double(filled)/Beats; }
    Moment Now() const;
    std::vector<Moment> film;                      // of the last goal, from the kick before it until the net
    int filmGoal=-1;                               // the frame in which it went in

    // ---- to the other PC, about fifteen times a second; a few hundred bytes
    int Pack(uint8_t* into,int room) const;
    bool Unpack(const uint8_t* from,int size);     // false: nonsense, and nothing has changed
    bool guest=false;                              // somebody else plays this match: Step only moves on what Unpack told
    bool KickFrom(int human,double yaw);           // a press of somebody on the other PC
    int self=-1;                                   // as a guest: which of the people is himself. What he does shows at once here
    void Lead();                                   // from guest to the one who plays it, from where it was
    void Swap(int a,int b);                        // two of the people change their number

    double Chance() { dice=dice*1664525u+1013904223u; return double(dice>>8&0xffffff)/16777216.; }
private:
    uint32_t dice=20261223u;
    std::array<Moment,Kept> reel; int filled=0,next=0; double tick=0.;
    int shotsHis=0,missedHis=0,shotsTheirs=0; double sinceKeeper=0.,sinceTheft=0.,wait=0.,slow=0.;
    int corner=0; double cornerY=0.; int taker=-1; int spot=0; double feast=0.; bool counted=false;
    struct Told { std::array<Shape,Everyone> from,to; float b0[5]={},b1[5]={}; double at=0.,span=.08,roll=0.; bool any=false; } told;
    struct Fore { bool on=false; double age=0.,x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.; } fore;      // the ball that he kicked just now, before the other PC knows
    void Ahead(int human);

    double Dir(int team) const { return team?-1.:1.; }
    void Say(Says what,int who,double x,double y,double z,double hard=0.) { if(words.size()<64) { words.push_back({what,who,x,y,z,hard}); ++said; } }
    void Set(Man& m,Do what) { if(m.doing!=what) { m.doing=what; m.age=0.; } }
    double PosX(int who) const { return who>=Men?humans[size_t(who-Men)].x:men[size_t(who)].x; }
    double PosY(int who) const { return who>=Men?humans[size_t(who-Men)].y:men[size_t(who)].y; }
    double VelX(int who) const;
    double VelY(int who) const;
    int Team(int who) const { return who>=Men?humans[size_t(who-Men)].team:men[size_t(who)].team; }
    bool On(int who) const { return who<Men || humans[size_t(who-Men)].here; }
    double Space(int who) const;                   // to the nearest of the others
    int Nearest(double x,double y,int team,bool keepers,bool people=false) const;
    void Place(int i,double& x,double& y) const;   // his place on the pitch now
    void Think(int i,double dt);
    void Carry(int i,double dt);
    void Keep(int i,double dt);
    void Go(Man& m,double x,double y,double pace,double dt);
    bool Dodge(Man& m,double dt);
    void Busy(Man& m,double dt);
    void Move(double dt);                          // the ball
    void Take(double dt); void Nose(double dt);                          // who gets it
    void Give(int who);
    void Pass(int from,int to,double lift=0.);
    void Shoot(int from,double yaw,bool human);
    bool Press(int human);
    void Cross(int from,int to);
    void Goal(int side);
    void Out(double side);
    void People(double dt);
    void Phases(double dt);
    void Record(double dt);
    void Dribble(double dt);
    void Follow(double dt);
    int Mate(int from,double yaw,double cone) const;
    int Wants(int team) const;                     // who of flesh and blood in this team should have the ball now, or -1
    int Best(int from,double& worth) const;
    int Verdict(int from,bool human);
    void Heat(double dt);
};
}
}
