#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;

// What wheels, shoes and paws leave behind on the ground, and what cold and water do to who walks there (IslandSporen.cpp).
// One mesh that lies on the ground like a sheet of paper (M_Spoor, a decal), in pages: only the page that is being written goes to the card.
struct FSporen
{
    enum EStrip { Tyre, Coarse, Rubber, Rut, Narrow, Print, Grass, Wet };            // the strips of Tools/vuur/sporen.py
    enum EShape { Shoe, Bare, Paw, Hoof };
    enum class EGround : uint8 { None, Hard, Sand, Earth, Grass };
    static constexpr int Pages=24, Room=224;                                       // together 5400 pieces: three kilometres of two wheels
    UProceduralMeshComponent* Sheet=nullptr;
    TSharedPtr<struct FSpoorPage> Page;
    int Now=0, Count=0; bool bDirty=false, bMade[Pages]{};
    FVector Centre[Pages]; double Looked=0.;
    struct FWheel { FVector At=FVector::ZeroVector, L=FVector::ZeroVector, R=FVector::ZeroVector; double Yaw=0., V=0., Power=0., Damp=0., Mud=0.; int Strip=-1; bool bOn=false; } Wheels[6];
    struct FFoot { FVector Last=FVector::ZeroVector; int Step=0; double Damp=0., Mud=0.; bool bUp=false; } Him, Dog;
    // The others: friends, cars, boats.
    struct FOther { FFoot Foot; FVector Was=FVector::ZeroVector; double Speed=0., Seen=-9., Breath=0.; bool bWater=false, bKnown=false; };
    TMap<int32,FOther> Others; double NextOthers=0., NextPuff=0., Shown=-9.;
    double Breath=0., Drip=0., Soaked=0., Sparks=0., Arc=3.; bool bWasWet=false;
};
