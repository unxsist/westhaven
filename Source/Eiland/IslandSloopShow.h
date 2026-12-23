#pragma once

// What is drawn and heard of the Boemterrein (IslandSloopShow.cpp): Game.werf.sloop says where every piece is, IslandSloop.inl puts down what stands still.
#include "CoreMinimal.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

struct FSloopShow
{
    enum EKind : uint8 { Raam, Bloem, Balkon, Dicht, Deur, Vloer, Dak, Ring, Band, Kroon, Bal, Feest, Eend, Popcorn, Klodder0, Klodder1, Klodder2, KindCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bUp=false; };
    FRow Rows[KindCount];
    bool bTried=false,bUp=false,bNew=true;
    TArray<TPair<uint8,int>> Place;                                          // for every piece of the flat: in which row, and which one there
    // The press.
    UStaticMeshComponent *Body=nullptr,*Jaw=nullptr,*Eye[2]{},*Lid[2]{},*Handle=nullptr;
    double LookX=0.,LookY=0.,Open=62.,Pull=-32.,Blink=2.; int Fed=0,Flat=-1;
    // The flat with its face, the plungers and the board that counts.
    UStaticMeshComponent *Glance[2]{},*Pupil[2]{},*Brow[2]{},*Mouth[3]{},*Knob[2]{},*Digit[4]{},*Rubble=nullptr;
    FVector2D Look=FVector2D::ZeroVector; double Down[2]{},Glad=0.,Wink=3.; int Face=-1,Count=-1;
    // The cannons and the paint.
    UStaticMeshComponent *Turret[2]{},*Barrel[2]{};
    double Tips=99.; int Painted=0,Heard=0,ShotDye[24]{},Held=-1; bool bWet=false,bGun=false;
};
