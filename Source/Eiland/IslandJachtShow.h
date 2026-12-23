#pragma once

// What is drawn and heard of the marina (IslandJachtShow.cpp): Game.werf.jachten says where everything is, IslandJacht.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

struct FJachtShow
{
    UStaticMeshComponent *Sail[12]{},*Duck=nullptr,*Foam=nullptr,*Lift=nullptr,*Band=nullptr,*Strap=nullptr,*Brush[2]{},*Knob=nullptr;
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bUp=false; } Hulls,Bows,Cruisers,Sloops,Little,Chicks,Buoys;      // Bows: the balloon sails
    bool bTried=false,bUp=false,bStill=false; int Heard=0,Coat=-1; double Spin=0.,Fast=0.,NextDrip=0.,NextShow=0.; FLinearColor Paint=FLinearColor::White; FVector Eye=FVector::ZeroVector,EyeV=FVector::ZeroVector;
};
