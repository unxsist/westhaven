// What a ride tells its own lamps and paint: headlights after dark, brake lights, the reverse light, the indicators and
// the dirt it picked up. One number per lamp travels with each part of the car (custom primitive data), so nothing here
// makes a material or a light. The materials that listen are in Tools/ImportMods.py; SIGNALS there has the same order.
#include "IslandGame.h"
#include "IslandShine.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"

using namespace island;

namespace shine
{
void Tell(USceneComponent* Root,const float (&Values)[Count])
{
    TArray<USceneComponent*> Parts;
    Root->GetChildrenComponents(true,Parts);
    for(auto* Each:Parts) if(auto* Shape=Each->IsVisible()?Cast<UPrimitiveComponent>(Each):nullptr)
        for(int k=0;k<Count;k++) if(const auto& Now=Shape->GetCustomPrimitiveData().Data; !Now.IsValidIndex(k) || FMath::Abs(Now[k]-Values[k])>.004f)
            Shape->SetCustomPrimitiveDataFloat(k,Values[k]);
}

void Tell(USceneComponent* Root,const float (&Values)[Count],float (&Said)[Count],bool bAll)
{
    bool Fresh=bAll;
    for(int k=0;k<Count;k++) Fresh=Fresh || FMath::Abs(Values[k]-Said[k])>.012f;
    if(!Fresh) return;
    TArray<USceneComponent*> Parts;
    Root->GetChildrenComponents(true,Parts);
    for(auto* Each:Parts) if(auto* Shape=Cast<UPrimitiveComponent>(Each))
        for(int k=0;k<Count;k++) if(bAll || Values[k]!=Said[k]) Shape->SetCustomPrimitiveDataFloat(k,Values[k]);
    for(int k=0;k<Count;k++) Said[k]=Values[k];
}

double Blown(double Was,double Speed,bool bDrives,double White,double Falls,double Dt)
{
    if(White<.02) return 1.;
    return bDrives && FMath::Abs(Speed)>4.?FMath::Min(1.,Was+Dt*FMath::Abs(Speed)*.0045):FMath::Max(Falls>.05?0.:Was,Was-Dt*.02*Falls);
}

void Snow(USceneComponent* Root,double Is,float& Said,bool bAll)
{
    if(!Root || (!bAll && FMath::Abs(float(Is)-Said)<=.012f && !(Is>=1. && Said<1.f))) return;
    TArray<USceneComponent*> Parts; Root->GetChildrenComponents(true,Parts);
    for(auto* Each:Parts) if(auto* Shape=Cast<UPrimitiveComponent>(Each)) Shape->SetCustomPrimitiveDataFloat(int(Free),float(Is));
    Said=float(Is);
}
}

void AIslandPilot::UpdateShine(double Dt)
{
    const auto& M=Game.motion;
    const double Dark=FMath::Clamp(1.25-1.6*Game.weather.Daylight(),0.,1.);
    for(int Slot=1;Slot<VehicleCount;Slot++) {
        auto& S=Shine[Slot];
        if(!Rides[Slot]) continue;
        const bool Active=Game.active==Slot;
        const Pose& V=Game.fleet[Slot];
        // Another model on the same place has other parts: tell those everything.
        const bool Other=S.Model!=Game.model[Slot];
        // Snow lies down on it where it stands, and blows off as he drives. Under the roof of his own garage it stays as it was.
        const bool bRoof=FMath::Abs(V.x-HomeX-1.)<18.5 && FMath::Abs(V.y-HomeY)<24.8 && V.z<HomeZ+4.5;
        // A boat or an aeroplane has no lamps that listen, but the snow blows off it all the same: his red boat stayed white, and was another colour on the
        // screen of his friend. Out of the garage it comes clean; what stands somewhere keeps its snow until he takes it.
        if(Game.Ride(Vehicle(Slot)).kind!=Kind::Car) {
            if(Other) S.Free=Slot==Garage?1.:0.;
            if(Active || S.Free>0.) S.Free=shine::Blown(S.Free,V.speed,Active,Game.weather.white,Game.weather.snow,Dt);
            shine::Snow(Rides[Slot],S.Free,S.Said[shine::Free],Other); S.Model=Game.model[Slot]; continue;
        }
        const double Free=bRoof?1.:shine::Blown(S.Free,V.speed,Active,Game.weather.white,Game.weather.snow,Dt);
        const bool bSnow=Free!=S.Free; S.Free=Free;
        if(!Active && !Other && !bSnow && S.Lit<=0. && S.Mud<=0.) continue;
        S.Model=Game.model[Slot];
        S.Lit=Approach(S.Lit,Active?1.:0.,Dt*2.4);
        // Off the road it gets dirty, in twenty seconds or so. Rain and the sea wash it clean again.
        const double Pace=FMath::Abs(V.speed);
        if(Active && !Game.airborne && Pace>3. && Game.paved && !Game.paved(V.x,V.y,V.z)) S.Mud=FMath::Min(1.,S.Mud+Dt*Pace*.003);
        if(Game.weather.wet>.35 || Game.splash>0.) S.Mud=FMath::Max(0.,S.Mud-Dt*(Game.splash>0.?1.5:.03));
        // The indicator follows the wheel, and only when he really turns in.
        const double Turn=Active && Pace>.5 && Pace<17.?M.steering:0.;
        S.Side=FMath::Abs(Turn)>.55?(Turn>0.?1:-1):FMath::Abs(Turn)<.15?0:S.Side;
        S.Clock=S.Side?S.Clock+Dt:0.;
        const float Wink=S.Side && FMath::Frac(S.Clock*1.45)<.55?1.f:0.f;
        const float Values[shine::Count]={float(S.Lit*(.16+.84*Dark)),float(Active && M.braking>.34?1.:0.),float(S.Lit*(.25+.75*Dark)),
            float(Active && V.speed<-.4?1.:0.),S.Side<0?Wink:0.f,S.Side>0?Wink:0.f,float(S.Mud),float(S.Free)};
        shine::Tell(Rides[Slot],Values,S.Said,Other);
    }
}
