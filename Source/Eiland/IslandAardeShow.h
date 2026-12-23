#pragma once

// What is drawn and heard of the drill and of the way through the earth (IslandAardeShow.cpp): Game.werf.aarde moves it, IslandAarde.inl puts it down.
#include "CoreMinimal.h"
#include "IslandAarde.h"
class UStaticMeshComponent;
class UStaticMesh;
class UPointLightComponent;

struct FAardeShow
{
    static constexpr int Rooms=9,Rocks=5,Rabbits=5,Flies=10;
    // At both pipes.
    UStaticMeshComponent *Lid[2]{},*Drill[2]{},*Child[2][2]{},*Arm=nullptr;
    double LidAt[2]{},LidV[2]{},ArmAt=0.,ArmV=0.,DrillX=0.,Rattle=0.; bool bLid[2]{};
    // What lies down there: unseen for whoever does not fall.
    UStaticMeshComponent *Room[Rooms]{},*Heart=nullptr,*Awake=nullptr,*Asleep=nullptr,*Rock[Rocks]{},*Fish=nullptr,*Bears=nullptr,*Socks=nullptr,*Train=nullptr,*Jaw=nullptr,*Dragon=nullptr,*Mole=nullptr,*MoleArm=nullptr,*Rabbit[Rabbits]{};
    UStaticMeshComponent* Toy[island::Aarde::Toys]{}; UStaticMesh* Thing[Rooms]{};
    UPointLightComponent* Lamp[2]{};
    // What was thrown out of a pipe.
    struct FFly { UStaticMeshComponent* Part=nullptr; FVector At=FVector::ZeroVector,V=FVector::ZeroVector,Axis=FVector::UpVector; double Age=99.,Turn=0.,Floor=0.,Big=1.; int Hops=0; } Fly[Flies];
    int NextFly=0;
    bool bReady=false,bSet=false; int Heard=0,LastRoom=-1; double Beat=0.,Woke=0.,NextMote=0.,NextPuff=0.,NextClack=0.; int Veiled=0;
    // The lens and himself.
    FVector2D Off=FVector2D::ZeroVector,OffV=FVector2D::ZeroVector; double Lean=0.,Nod=0.; FLinearColor Shine=FLinearColor::White;
};
