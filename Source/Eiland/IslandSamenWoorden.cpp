// Once a picture: everybody's own things talk with those on the other islands (IslandSamenWoord.h for the line, IslandSamenBrug.h for who is on it).
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"

using namespace island;

void AIslandPilot::SamenWords()
{
    FSamen& S=*Samen; Words& W=Game.words;
    const uint8 Was=W.who; Carry(W,S.Link,S.Clock); if(!S.Link.In()) W.clock=Game.time;
    TArray<samenbrug::FPlace> All;
    for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; S.Link.In() && B.bHere && B.bKnown && B.Size>.5 && !(B.Now.flags&samen::Flag::Hides) && !B.Now.guise)
        All.Add({i,B.Real,samenbrug::YawOf(B.Raw),B.Now.mode==samen::Mode::Foot,FVector(B.Raw.x,B.Raw.y,B.Raw.z)});
    samenbrug::Sparks(*this,W,bank::On()); samenbrug::Yard(*this,W,All); samenbrug::House(*this,W,All); samenbrug::Doors(*this,W,All); samenbrug::Bridges(*this,W,All); samenbrug::Animals(*this,W,S.NextAnimal); samenbrug::Pencil(*this,W,uint8(W.who&~Was),uint8(Was&~W.who));
}
