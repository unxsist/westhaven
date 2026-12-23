#pragma once
// The fair and the sports for two. Everything here works alone as well (then a child of the town plays along); with friends it is one
// ride, one ball, one row of pins for all of them. How they stay the same: whoever touches something decides about it, at once on his own
// screen, and says so; what belongs to nobody (the rides, the other bumper cars) is decided by the lowest number that is there.
//   IslandSpel.cpp         what is said and heard: every game has a part of its own in one message (`Deel`), thirty times a second at most
//   IslandSpelKermis.cpp   the rides of the fair, both in one (the rules of a ride itself are in IslandPark.cpp)
//   IslandSpelWeide.*      the meadow opposite the fair: who is where on which toy, and the clock of it all
//   IslandSpelKegel.cpp    bowling, small and as big as a house (how pins fall: IslandSpelPins.*); IslandSpelWip.cpp the board that throws
//                          them up; IslandSpelPlons.cpp the plank over the water; IslandSpelTrek.cpp pulling a rope over the mud
//                          IslandSpelZwaai.cpp the swing that goes over the top; IslandSpelKart.* the balloons and bananas on the kart track
//   IslandSpelShow.cpp     how it looks and sounds (IslandSpelWeideShow.cpp the meadow, IslandSpelKartShow.cpp the karts)
// Nobody loses, nobody is held: whoever walks away spoils nothing for the other. No engine in here.
#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include "IslandSamenWoord.h"

namespace island
{
class Game;
struct Control;

struct Spel
{
    // The parts of a message. A new one: at the end.
    enum Deel : uint8_t { Niets, Zit, Rit, Bots, Kegel, Kart, Wip, Trek, Plons, Tikt, Band, Plek, Bal, Zwaai, Koe, Delen };
    struct Heard { double at=-9.; std::string bytes; };
    static constexpr int Friends=Words::Friends;

    // Into the message that goes out next. The newest of a part counts, and whoever does not hear one hears the next.
    void Say(Deel d,const Bag& b) { parts[d]=b.bytes; fresh[d]=true; }
    bool Due(Deel d,double now,double every) { if(now<next[d] && next[d]<now+5.) return false; next[d]=now+every; return true; }      // is it time to say it again
    // The last one of a friend, when it is younger than `old` seconds.
    const Heard* Last(int who,Deel d,double now,double old=1.) const { const auto& r=heard[size_t(who)][d]; return !r.empty() && now-r.back().at<old?&r.back():nullptr; }
    // The two on either side of a moment ago, and how far between them: what moves goes evenly like that.
    bool Two(const Words& w,int who,Deel d,const Heard*& a,const Heard*& b,double& part,double ago=.08) const;

    void Before(Game& g,Control& c,double dt);     // what the others said, before anything moves
    void After(Game& g,double dt);                 // and what he has to say himself
    bool busy=false;                               // he is in or on a toy of the meadow (IslandSpelWeide.h): then his own legs do nothing
    bool Use(Game& g);                             // E: into it, or out of it
    bool Wants(const Game& g) const;               // E means something here: a ride of the fair or a toy, and not a hand for his friend
    void Drop(Game& g);                            // put back on the grass beside it
    void Off();                                    // he is somewhere else all at once
    void Pause(Game& g);                           // instead of both while he looks at a menu: he keeps his place, and somebody else decides meanwhile

    // The games themselves are in IslandSpelSport.h: only whoever plays or draws them has to know them.
    struct Games;
    struct Shelf { std::shared_ptr<Games> all; Shelf(); Shelf(const Shelf& o); Shelf& operator=(const Shelf& o); };
    Games& Play() { return *shelf.all; }
    const Games& Play() const { return *shelf.all; }

private:
    std::array<std::string,Delen> parts; std::array<bool,Delen> fresh{}; std::array<double,Delen> next{};
    std::array<std::array<std::deque<Heard>,Delen>,size_t(Friends)> heard; std::array<double,size_t(Friends)> read{};
    double sent=-9.;
    Shelf shelf;
    void Out(Words& w);
};
}
