#pragma once

// What is drawn and heard of the great control tower of the airfield (IslandTorenShow.cpp): Game.werf.toren says what goes on, IslandToren.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;

struct FTorenShow
{
    UStaticMeshComponent *Knob=nullptr,*Radar=nullptr;
    int Heard=0; double Press=9.,Spins=0.,Owes[2]{},OwesMist=0.,NextBow=0.,Called=99.,NextPaper=0.; int Calls=0;
    double Honks[6]{};                                            // who still has to answer the call, and when
};
