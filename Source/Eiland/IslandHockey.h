#pragma once

// The hockey table in his game room: a puck on a cushion of air, two bats, five goals wins. He plays against the robot of the
// house, which is as good as he is, or against somebody who plays along on another screen. No engine types; metres and seconds
// on the table itself: u along it (side 0 plays from -u to +u), v across. IslandTafel.cpp draws it and lets it sound.
#include <cstdint>

namespace island
{
// The big photograph album on the landing: which two pages lie open. The pictures are IslandAlbum.cpp.
struct Reading { bool on=false; double at=0.,again=0.; int page=0,pages=1; };

struct Hockey
{
    static constexpr double X=7.4,Y=14.2,Top=.742;                          // the middle of the table in the house (Tools/house/ground.py)
    static constexpr double HalfL=1.08,HalfW=.53,Puck=.058,Bat=.082,Mouth=.20,Stand=1.62;
    static constexpr int Enough=5;
    enum class Who : uint8_t { Robot,Here,Far };                            // the robot, somebody at this screen, somebody at another one
    struct Side { double u=0.,v=0.,vu=0.,vv=0.,tu=0.,tv=0.,heard=0.,lift=0.; int goals=0; Who who=Who::Robot; };
    Side side[2];
    double u=0.,v=0.,vu=0.,vv=0.,spin=0.,turn=0.;                           // the puck
    double offU=0.,offV=0.;                                                 // how far it is still drawn from where it is, after a correction from the other screen
    double wait=0.,since=0.,party=0.;                                       // until the puck comes; since the last goal; the winner is cheered
    int mine=-1,serve=0,winner=-1,games=0,won=0;
    double at=0.;                                                           // how long he has been standing at the table
    double skill=.3;                                                        // of the robot, 0 to 1: it follows him

    enum class What : uint8_t { None,Bat,Wall,Goal,Won,Serve };
    struct Heard { What what=What::None; int who=0; double hard=0.; };
    Heard heard[8]; int count=0;                                            // what happened in this step

    Hockey() { Home(); }
    bool Busy() const { return mine>=0 || side[0].who==Who::Far || side[1].who==Who::Far; }
    void Sit(int which);                                                    // he takes this end
    void Leave();
    void Step(double along,double across,double dt);                        // along: away from him, across: to his right (-1 to 1)

    // Two screens. Each is the judge of the goal behind his own back, and of what his own bat hits.
    void Arrives(int which);                                                // somebody else takes this end
    void Goes(int which);
    void Moves(int which,double bu,double bv);                              // his bat
    void Struck(int which,double pu,double pv,double pvu,double pvv);       // he hit the puck, there and that hard
    void Scored(int which);                                                 // the other says: that one went in, a goal for `which`
    bool told=false;                                                        // set when his own bat hit, or a goal fell behind him: tell the others

private:
    uint32_t dice=20240611u; double think=0.,aim=0.,verdict=0.,pinned=0.,loose=0.;
    double Roll();                                                          // 0 to 1
    double Tired() const { return since<45.?0.:since>65.?1.:(since-45.)/20.; }      // the robot, in a rally that goes on and on
    void Home();
    void Say(What w,int who,double hard);
    void Drop();                                                            // the puck comes, for whoever may begin
    void Goal(int which);
    void Robot(int which,double dt);
    void Slide(int which,double wantU,double wantV,double fast,double sharp,double dt);
    void Move(double dt);
};
}
