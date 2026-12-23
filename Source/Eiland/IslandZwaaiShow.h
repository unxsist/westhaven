#pragma once

// What is drawn and heard of ZOEF, the plane that does what his arms say (IslandZwaaiShow.cpp): Game.werf.zwaai says where it is, IslandZwaai.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;
class UStaticMesh;
class UTextRenderComponent;

struct FZwaaiShow
{
    UStaticMeshComponent *Plane=nullptr,*Prop=nullptr,*Wand[2]{};
    // The box of building blocks: its nose, wings, belly and tail (in the order of Zwaai::Parts), what each of the six kinds looks like, and the four that were taken off
    // and tumble through the air. On: a component for each; none of them when a model is missing, and then Plane shows the one it always was.
    UStaticMesh* Kinds[4][6]{}; UStaticMeshComponent *Bits[4]{},*Loose[4]{}; int Shown[4]={-1,-1,-1,-1}; bool bBuilt=false;
    double Away[4]={9.,9.,9.,9.}; FVector LooseAt[4],LooseV[4]; FRotator LooseTurn[4],LooseSpin[4]; UTextRenderComponent* Name=nullptr;
    int Heard=0; double Turn=0.,NextPuff=0.,Beat=0.,Pace=0.,WasFar=0.; bool bUp=false,bTail=false; FVector Tail=FVector::ZeroVector;
    // The picture behind him while he waves, and beside the plane while he sits in it.
    double Side=0.,SideV=0.,Up=0.,UpV=0.,Want=0.; FVector Off=FVector::ZeroVector,OffV=FVector::ZeroVector;
};
