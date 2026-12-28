#pragma once
// What the brothers tell each other of their suits: which one, in which colours, what it does with him now, and where his thread holds. Where he is and how he is turned is told
// already (samen::State), so the little that is here is enough to draw him as he is over there (IslandHeldVriend.cpp). His nets are real on every island: whoever comes along jumps in them.
// An older game does not know Topic::Held and passes over it. No engine.
#include "IslandHeldKern.h"
#include "IslandSamenWoord.h"

namespace island::held
{
struct Maat {
    int pak=0,set=0,doet=0,beurt=0; bool bezig=false,draad=false,strak=false,touw=false,knop=false,werpt=false;      // set: which of his six sets of colours; strak: his thread pulls
    double aan=9.,getal=0.,bank=0.,ruimte=0.; V haak,net;                                      // getal: how far his swing or his bow is, or how long ago his cape beat; ruimte: metres of air under him; haak, net: in the world
    bool Zelfde(const Maat& m) const { return pak==m.pak && set==m.set && doet==m.doet && beurt==m.beurt && bezig==m.bezig && draad==m.draad && strak==m.strak && touw==m.touw && werpt==m.werpt; }
};
std::string Schrijf(const Maat& m);                      // 1 byte for who only wears it, 6 in the air, 15 on a thread
bool Lees(const std::string& s,Maat& m);                 // false: that is not a suit
std::string SchrijfNet(const Zeil& z,int set);
bool LeesNet(const std::string& s,Zeil& z);

struct Samen {
    struct Vriend { Maat m; double klok=-9.; } al[Words::Friends];
    Maat ik; double rust=0.,na=0.,vers=0.; uint8_t wie=0;
    // Once a picture. set: his own colours for the suit he wears, net: those of his nets.
    // draagt: his suit is to be seen on him (in bed and in the shirt of his team it is not).
    void Step(Game& g,int set,int net,double dt,bool draagt=true);
    const Maat* Van(int friend1) const { return friend1>=0 && friend1<Words::Friends && al[friend1].m.pak?&al[friend1].m:nullptr; }
};
}
