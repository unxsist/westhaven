#pragma once
// What a ride tells its own lamps and paint (IslandShine.cpp). SIGNALS in Tools/ImportMods.py has the same order.
class USceneComponent;
namespace shine
{
enum Signal { Head, Brake, Tail, Reverse, Left, Right, Dirt, Free, Count };       // Free: 1 = driven clean of snow
// Every part of the ride hears all of it. With Said only what changed is told.
void Tell(USceneComponent* Root,const float (&Values)[Count]);
void Tell(USceneComponent* Root,const float (&Values)[Count],float (&Said)[Count],bool bAll);
// How free of snow a ride is after this picture: snow lies down on it where it stands, and blows off as somebody drives it. For his own and for his friend's.
double Blown(double Was,double Speed,bool bDrives,double White,double Falls,double Dt);
// Only that, for whatever has no lamps to listen: boats, aeroplanes, helicopters.
void Snow(USceneComponent* Root,double Is,float& Said,bool bAll);
}
