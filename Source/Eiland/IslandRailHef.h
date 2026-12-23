#pragma once
// The forklift truck on the square of Containerhaven: all day long it carries crates from one stack to the other and back again (IslandRailHef.cpp).
// It waits for whoever walks in front of it, hoots, and never comes near enough to touch him. Drawn in IslandRailShow.cpp.
#include <array>

namespace island
{
class Game;
struct Pose;

struct Heftruck
{
    static constexpr int Crates=3;
    static constexpr double High=.96, Apart=17.;                    // one crate with its pallet; from the one stack to the other
    static constexpr double Reach=1.92, Clear=3.5;                  // from the middle of the truck to the crate on its forks, and to the stack when it turns
    enum Stage : uint8_t { Aim, In, Pick, Out, Tuck, Spin, Ride, Rise, Set, Put, Back, Fold };
    Stage stage=Aim;
    double along=Clear;        // from stack 0, metres towards stack 1
    double turn=3.14159265358979;  // which way it looks: 0 towards stack 1, half a turn towards stack 0
    double fork=.10;           // how high its forks are
    double speed=0.;           // negative: it goes back
    double pause=0.;
    int from=0;                // the stack it is taking from
    int holds=-1;              // the crate on its forks
    std::array<std::array<int8_t,Crates>,2> pile{};          // which crate lies where, from below; -1 none
    bool waits=false;          // somebody stands in its way
    double waited=0.;
    int hoots=0, thuds=0;      // a new value: it hooted, it set something down
    Heftruck();
    void Step(const Game& g,double dt);
    int Count(int stack) const;
    static Pose Stack(int which);                   // the foot of a stack
    Pose At() const;                                // the truck: the middle of its wheels
    Pose Crate(int which) const;                    // where that crate is, on a stack or on the forks
    bool Solid(double x,double y,double z,double radius,const Pose* before=nullptr) const;
private:
    bool Free(const Game& g,double way) const;      // nobody where it wants to go: 1 forward, -1 back, 0 it turns
    bool Roll(const Game& g,double to,double top,double dt);
    bool Hoist(double to,double dt);
};
}
