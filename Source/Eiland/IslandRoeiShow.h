#pragma once

// What is drawn and heard of SPUTTER, the dragon boat (IslandRoeiShow.cpp): Game.werf.roei says where it is and who pulls, IslandRoei.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

struct FRoeiShow
{
    static constexpr int Rowers=6;
    UStaticMeshComponent *Boat=nullptr,*Head=nullptr,*Jaw=nullptr,*Drummer=nullptr,*Stick[2]{},*Rower[Rowers]{},*Paddle[Rowers]{},*Own[2]{};     // Own: the red paddles of the bench at the back
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bUp=false; }; FRow Floats,Bells;
    bool bTried=false,bUp=false;
    int Heard=0; double Works=0.,Roar=9.,Glad=9.,Look=0.,Tilt=0.,Phase=0.,NextWash=0.,NextPuff=3.,Cheer=9.; bool bLeapt=false;
    double Party=-1.; int Played=0;                                       // the whole song, played by the bells themselves
    double Ring[32]{};                                                    // of every bell: how long ago it sounded, as it is drawn
    // The picture behind the boat.
    double Yaw=0.,YawV=0.,Away=0.,AwayV=0.; FVector At=FVector::ZeroVector;
};
