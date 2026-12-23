#pragma once
// What is drawn and heard of the long adventure (IslandTochtShow.cpp). Only that file knows it; the game holds a pointer.
#include "CoreMinimal.h"
#include "IslandTochtKern.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UMaterialParameterCollection;

struct FTochtShow
{
    enum ESoort : uint8 { Kar, Kop1, Vonk0, Vonk1, Vonk2, Klein, Groot, Schijf, Boven, Onder, Oog, Lid, Gordijn_, Snotbel, SoortCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bNew=true; } Rows[SoortCount];
    UStaticMeshComponent *Kop=nullptr,*Lijf=nullptr,*Kam=nullptr,*Muts=nullptr; UMaterialParameterCollection* Dials=nullptr;
    struct FLamp { UPointLightComponent* Bulb=nullptr; FVector At=FVector(0.,0.,-1.e6); double Nu=0.; } Lampen[10];
    struct FPlek { FVector At; FLinearColor Tint; float Kracht; }; TArray<FPlek> Plekken;
    TArray<float> Gloed,GloedGroot; FVector Blik[2]{FVector::ZeroVector,FVector::ZeroVector};
    bool bTried=false,bShown=false,bRiding=false,bSnurkt=false,bLicht=false; int Heard=0,Rit=-1;
    double Heet=0.,Zing=0.,Gordijn=0.,NextBel=0.,Fase=0.,Dak=0.,Armen=0.,Bel=0.,BelRust=0.,HandX=0.,HandY=0.,In=0.,FromFov=76.;
    island::tocht::TochtBeeld Beeld; FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
};
