#pragma once
// A chest for two. Now and then, when friends are together, it comes down on a parachute somewhere near them. It has two locks, and
// nobody can open two of them: each opens one, with the button he uses for everything. What is inside does something funny with both
// for a minute: one grows as tall as a tree house and the other as small as his dog, and then the other way round.
// Nothing is counted and nothing is lost: if nobody goes to it, it goes away with a "poof", and another one comes later.
// The one with the lowest number decides where it comes; all the rest follows from one clock, so every screen shows the same moment.
#include <array>
#include <cstdint>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;

struct Schat
{
    enum class Phase : uint8_t { None, Falls, Stands, Opens, Gift };
    enum class Gift : uint8_t { None, Swap, Duck, Spring, Party, Quick, Trail, Count };
    static constexpr double Shows=7.;              // so long the open chest still stands there
    static constexpr double Drop=7., Lid=2.4, Waits=420., First=75., Rest=260., Reach=2.6;      // seconds; metres

    Phase phase=Phase::None; Gift gift=Gift::None;
    int id=0; double x=0.,y=0.,z=0.;
    double since=0.;                               // the common clock when this part began
    uint8_t locks=0;                               // who has opened one, a bit for each
    bool mine=false;                               // he himself opened one: known here at once
    bool busy=false;                               // told by the game: he is in a race, in a menu, in a mission: no new one now
    std::array<bool,8> grown{};                    // who of them is a father
    bool wish=false;                               // he asks for one, out of the picture book: whoever decides lets it come, here
    int asks=0; bool press=false;                  // the tests: one comes right now, here; and he presses

    double Age(const Game& g) const;
    static double Lasts(Gift what);
    int Locks() const { int n=0; for(int i=0;i<8;i++) n+=((locks|(mine?256:0))>>i)&1; return n; }
    bool Near(const Game& g) const;                // he stands at it, and his lock is still shut
    // It stands in the way like everything else that looks solid; whoever is in it already may always walk out.
    bool There(const Game& g) const { return phase==Phase::Stands || phase==Phase::Opens || (phase==Phase::Gift && Age(g)<Shows-.4); }
    bool Solid(const Game& g,double px,double py,double pz,double radius,double tall,const Pose* from=nullptr) const;
    // What it does with somebody. `usual`: how tall he is on other days.
    double Tall(const Game& g,int who,double usual) const;
    double Jump() const { return phase==Phase::Gift && gift==Gift::Spring?1.85:1.; }
    double Pace() const { return phase==Phase::Gift && gift==Gift::Quick?1.75:1.; }
    bool Ducks() const { return phase==Phase::Gift && gift==Gift::Duck; }
    bool Trails() const { return phase==Phase::Gift && gift==Gift::Trail; }

    enum class What : uint8_t { Comes, Lands, Lock, Open, Turn, Over, Poof };
    struct Moment { What what; int who=-1; };
    std::vector<Moment> moments;                   // for the ears and the eyes; emptied by whoever reads them

    void Step(Game& g,Control& c,double dt);
private:
    bool Pick(const Game& g,double& px,double& py,double& pz);
    void Goes(Phase to,double when);
    double rest=First,told=0.,said=0.,early=0.; bool turned=false; uint32_t dice=9u; double Luck();
    Phase seen=Phase::None; uint8_t had=0;
};
}
