#pragma once

// What is drawn and heard of ZOEF, the plane that does what his arms say (IslandZwaaiShow.cpp): Game.werf.zwaai says where it is, IslandZwaai.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;

struct FZwaaiShow
{
    UStaticMeshComponent *Plane=nullptr,*Prop=nullptr,*Wand[2]{};
    int Heard=0; double Turn=0.,NextPuff=0.,Beat=0.,Pace=0.,WasFar=0.; bool bUp=false,bTail=false; FVector Tail=FVector::ZeroVector;
    // The picture behind him while he waves, and beside the plane while he sits in it.
    double Side=0.,SideV=0.,Up=0.,UpV=0.,Want=0.; FVector Off=FVector::ZeroVector,OffV=FVector::ZeroVector;
};
