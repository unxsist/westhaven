#pragma once

// What is drawn and heard of the wind hall (IslandWindhalShow.cpp): Game.werf.wind says how it blows and where he floats, IslandWindhal.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;

struct FWindhalShow
{
    UStaticMeshComponent *Fan[3]{},*Ring[4]{},*Lamp[4]{},*Lid[2]{},*Wheel=nullptr,*Ball[4]{};
    int Heard=0; bool bReady=false,bNear=false; double Turn=0.,Speed=1.,Spin=0.,SpinV=0.,Lit=0.,NextStreak=0.,Open=0.,Pulse=9.;
    FVector At[4],V[4]; bool bAway[4]{};                          // the balls that dance in the tube, and those that flew out of the roof
    double Lean=0.,Nod=0.;                                       // of his body
    class UPointLightComponent* Day[2]{};                        // the lamps under the roof, by day
    FVector Eye=FVector::ZeroVector,EyeV=FVector::ZeroVector,Aim=FVector::ZeroVector,AimV=FVector::ZeroVector;        // the lens and where it looks
};
