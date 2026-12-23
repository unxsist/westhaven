#pragma once
// The story for two: every mission of the Golden Star, and every job, done together.
// Each PC plays the mission by itself, exactly as he would alone; they only tell each other how far they are. Whoever gets something done,
// gets it done for both: the goal of the one is the goal of the other. So a line that is slow or that drops out for a while spoils nothing,
// and when one of them goes home the other simply goes on. At the end both have the star.
//
// What the second one does, for every sort of goal (`ShareOf`):
//   Either  one of them is enough: he listens, flies high enough, dives down, lands on the spot. The other sits beside him, or helps look
//   Halves  rings and things to gather: what one has the other has too, and each is led to another one
//   Sum     what must be counted (knocking over): both of them count
//   Race    against each other, from the same lights, and nobody is waited for: who is in goes on when both are
//   Alarm   one call for both of them: the same fire, the same patient. With two engines it is out twice as fast, or one drives and one sprays
//   Along   somebody swims or drives ahead: he waits for the first of them
#include "IslandSamen.h"
#include "IslandStory.h"

namespace island
{
namespace samen
{
enum class Share : uint8_t { Either, Halves, Sum, Race, Alarm, Along };
Share ShareOf(Do what);
// May they sit in one ride for it? Then the arrow of whoever is on foot leads to the seat beside his friend.
bool Beside(Do what);

class Duet
{
public:
    enum Means : uint8_t { Tells, Asks, Joins, Over, Stops };   // what a word about the story means
    uint8_t crew=0;                    // one bit for each friend who does this mission with him
    uint8_t bond=0;                    // with whom he did one just now: the next one is for them as well, without asking again
    int offer=-1, from=-1;             // a mission that somebody asks him for, and who
    double age=0.;                     // seconds since then
    bool couch=false;                  // on one sofa nobody has to ask: whoever has nothing to do goes along
    int with=0;                        // missions they finished together
    std::vector<Event> out;            // for the others; whoever sends them empties it

    bool On() const { return crew!=0; }
    // `talking`: somebody is still speaking. `racing`: he is in a race. `here`: one bit for each friend who is there.
    void Step(Saga& s,Game& g,double dt,bool talking,bool racing,uint8_t here);
    void Hears(const Event& e,Saga& s,Game& g);
    void Join(Saga& s,Game& g);        // yes, he goes along
    void No() { offer=from=-1; }
    void Leave(Saga& s,Game& g);       // he does something else
    // To which of the things to collect he is led, when a friend is on his way to another one. -1: whatever he would do alone
    int Spot(const Saga& s,double x,double y,double hisX,double hisY) const;
private:
    struct Word { int quest=-1,goal=0; uint32_t got=0; int count=0; bool told=false; bool operator==(const Word&) const=default; };
    static Word Of(const Saga& s);
    void Say1(const Saga& s,Means what);
    void Ends(Saga& s,Game& g);
    Word last;                         // what the others know
    int finished=0;                    // how many missions he had finished in all
    std::array<int,Most> theirs{};     // what each of them counted
    int ahead=0,begins=0;              // the goal where the first of them is, and the one where the mission that is offered stands
    double waits=0.,rest=-1.,again=0.;
    bool known=false,heard=false;
};
int Finished(const Saga& s);

// One call for both: the fire engine of the one is the fire engine of the other.
struct Alarm
{
    int from=-1,me=0;                  // whose call he hears (his own: -1), and which one he is himself
    double quiet=0.,next=0.;
    int stage=0; double told=0.;
    double work=0.,seen=0.;            // what he took off his friend's fire since he last said so, and how hot it was when he last looked
    std::vector<Event> out;
    void Step(Game& g,double dt,uint8_t with);       // `with`: who hears it: who sits with him, and who does the mission with him
    void Hears(const Event& e,Game& g,uint8_t with);
};
}
}
