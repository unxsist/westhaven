// One thing out of a batch that moves (a row with SetHasPerInstancePrevTransforms). Such a row keeps where everything stood a picture ago in a list of its own, and only
// the call with TWO lists writes that list: with one the engine goes on thinking it comes from where it was first laid down, and smears it for ever.
#pragma once
#include "Components/InstancedStaticMeshComponent.h"
namespace stir
{
// bJumps: it is put somewhere else, or it comes to rest: then it does not move in this picture.
inline void Put(UInstancedStaticMeshComponent* Row,int32 Index,const FTransform& Now,bool bJumps=false,bool bDirty=true)
{
    FTransform Was; if(bJumps || !Row->GetInstanceTransform(Index,Was,true)) Was=Now;
    Row->BatchUpdateInstancesTransforms(Index,TArray<FTransform>{Now},TArray<FTransform>{Was},true,bDirty,false);
}
}
