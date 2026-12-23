#pragma once

// What is drawn and heard of the lifeboat and the flame of the oil rig (IslandReddingShow.cpp): Game.werf.redding says where everything is.
#include "CoreMinimal.h"
class UStaticMeshComponent;

struct FReddingShow
{
    UStaticMeshComponent *Boat=nullptr,*Cat=nullptr,*Hook=nullptr,*Rope=nullptr,*Glow[3]{},*Wheel[2]{};
    UStaticMeshComponent *Ducks[3]{},*Octo=nullptr,*OctoEye[2]{},*Crab=nullptr;      // who sits on its roof when it comes up
    bool bUp=false; int Heard=0; double NextFire=0.,NextWake=0.; FVector Eye=FVector::ZeroVector,EyeV=FVector::ZeroVector;
};
