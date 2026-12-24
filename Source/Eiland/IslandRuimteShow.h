#pragma once

// What is drawn and heard at the space station and on the moon (IslandRuimteShow.cpp): Game.ruimte says where everything is, SpaceHigh() puts it down.
#include "CoreMinimal.h"
class USceneComponent;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

struct FRuimteShow
{
    USceneComponent* Moon=nullptr;                                          // the ball, the cheese, the lander: all that stands there
    UStaticMeshComponent *Skin[3]{},*Sled=nullptr,*Flag=nullptr,*Eagle=nullptr,*Bowl=nullptr;         // Bowl: the helmet of his dog (IslandPetShow.cpp)
    UMaterialInstanceDynamic* Light[3]{};                                   // the skins of light in the doors; the components hold them
    TArray<UStaticMeshComponent*> Items;                                    // in the order of Game.ruimte.things
    UInstancedStaticMeshComponent *Mice=nullptr,*Steps=nullptr,*Bites=nullptr,*Jets=nullptr;
    TArray<FTransform> MiceNow,MiceWas,JetsNow,JetsWas;
    UPointLightComponent* Lamp[6]{};
    double Ripple[3]={9.,9.,9.},Pulse=0.;
    int Heard=0,Step=0,Bite=0,Side=0;                                       // events that were heard, prints and bites that lie there
    FVector LastStep=FVector::ZeroVector;
    double Bump=0.,NextTrail=0.,NextHum=0.,Planted=9.,Beat=0.; int Beats=0;
    bool bUp=false,bLit=false;
    // His picture up there.
    bool bRiding=false; double Reach=4.,Rise=0.,Wide=72.; FVector Mid=FVector::ZeroVector;
};
