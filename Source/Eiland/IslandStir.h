// Things out of a batch that move (rows with SetHasPerInstancePrevTransforms). Such a row keeps where everything stood a picture ago in a list of its own, and only
// the call with TWO lists writes that list: with one the engine goes on thinking it comes from where it was first laid down, and smears it for ever.
//
// Never tell the engine that such a row is "dirty" while it moves (the last but one word of BatchUpdateInstancesTransforms, the last of SetCustomData). Then the row is made anew every
// picture, and a new row counts as something that never moves (FPrimitiveSceneProxy::bAlwaysHasVelocity is only set by UpdateInstances_RenderThread): what rolls, hops or turns is smeared.
// Only a material that moves its own points (bones, wind) is safe from that. Places, colours and numbers go over by themselves without it.
// The other side of it: without "dirty" the engine keeps the last movement until it is told otherwise. So everything that moves goes through Rows(), and once a picture Settle() lays
// still whatever was not written any more, also in the pause (at the end of AIslandPilot::Tick).
#pragma once
#include "Components/InstancedStaticMeshComponent.h"
namespace stir
{
inline bool bOld=false;                                             // only a test: the old way, to see the two beside each other (vegen=1 in a line of the list)
struct FMoved { TWeakObjectPtr<UInstancedStaticMeshComponent> Row; int32 Many=0; uint64 When=0; };
inline TMap<TPair<UInstancedStaticMeshComponent*,int32>,FMoved>& Moved() { static auto* const All=new TMap<TPair<UInstancedStaticMeshComponent*,int32>,FMoved>(); return *All; }

// Where they are, and where they were a picture ago. In the world, or as seen from the row itself.
inline void Rows(UInstancedStaticMeshComponent* Row,int32 From,const TArray<FTransform>& Now,const TArray<FTransform>& Was,bool bTeleport=true,bool bWorld=true)
{
    Row->BatchUpdateInstancesTransforms(From,Now,Was,bWorld,bOld,bTeleport);
    if(bOld) return;
    auto& One=Moved().FindOrAdd(TPair<UInstancedStaticMeshComponent*,int32>(Row,From)); One.Row=Row; One.Many=Now.Num(); One.When=GFrameCounter;
}

// Whatever moved in the last picture and was left alone in this one stands still: said once.
inline void Settle(bool bOldWay=false)
{
    bOld=bOldWay;
    for(auto It=Moved().CreateIterator();It;++It) {
        if(It->Value.When==GFrameCounter) continue;
        if(auto* Row=It->Value.Row.Get()) {
            const int32 From=It->Key.Value,Many=FMath::Min(It->Value.Many,Row->GetInstanceCount()-From); TArray<FTransform> Rest; Rest.Reserve(FMath::Max(0,Many));
            for(int32 i=0;i<Many;i++) {                             // the spare ones are hidden without a size: that is no rotation to read back
                const FMatrix& M=Row->PerInstanceSMData[From+i].Transform; Rest.Add(M.GetScaleVector().GetMin()<.002?FTransform(FQuat::Identity,M.GetOrigin(),FVector(.0005)):FTransform(M)); }
            if(Rest.Num()) Row->BatchUpdateInstancesTransforms(From,Rest,Rest,false,false,true);
        }
        It.RemoveCurrent();
    }
}

// bJumps: it is put somewhere else, or it comes to rest: then it does not move in this picture.
inline void Put(UInstancedStaticMeshComponent* Row,int32 Index,const FTransform& Now,bool bJumps=false)
{
    FTransform Was; if(bJumps || !Row->GetInstanceTransform(Index,Was,true)) Was=Now;
    Rows(Row,Index,TArray<FTransform>{Now},TArray<FTransform>{Was},false);
}
}
