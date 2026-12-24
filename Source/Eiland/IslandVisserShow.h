#pragma once

// What is drawn and heard of the net at the end of the pier (IslandVisserShow.cpp): Game.werf.vangst says where everything is, IslandVisser.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

struct FVisserShow
{
    UStaticMeshComponent *Crank[2]{},*Arm=nullptr,*Rope=nullptr,*Net=nullptr,*Wide=nullptr;
    UStaticMeshComponent *Boot=nullptr,*Crab=nullptr,*Chest=nullptr,*Lid=nullptr,*Bike=nullptr,*Duck=nullptr,*Head=nullptr,*Eye[2]{};
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bUp=false; } Fish,Links;      // the fish; the pieces of the arms
    UPointLightComponent* Shed[2]{};                         // the lamps of the boat house, that burn by day as well: only for who stands at its door
    bool bTried=false,bUp=false; int Heard=0; double Wink=3.,NextDrip=0.,Turned=0.;
};
