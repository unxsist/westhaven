#pragma once
// What a ride tells its own lamps and paint (IslandShine.cpp). SIGNALS in Tools/ImportMods.py has the same order.
class USceneComponent;
namespace shine
{
enum Signal { Head, Brake, Tail, Reverse, Left, Right, Dirt, Free, Count };       // Free: 1 = driven clean of snow
// Every part of the ride hears all of it. With Said only what changed is told.
void Tell(USceneComponent* Root,const float (&Values)[Count]);
void Tell(USceneComponent* Root,const float (&Values)[Count],float (&Said)[Count],bool bAll);
}
