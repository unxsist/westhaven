#pragma once
// What moves on the crossings, as the engine sees it. The builder fills this (IslandBruggen.inl), IslandBruggenShow.cpp keeps it going.
// Everything here belongs to the pilot and lives as long as he does.
#include "IslandBruggen.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

struct FBrugShow
{
    island::brug::Leven Leven;
    TArray<UStaticMeshComponent*> Los;         // one for each of the plan, in the same order
    TArray<FVector> Was; TArray<float> Gloed;
    UMaterialInstanceDynamic* Lampen=nullptr;
    UProceduralMeshComponent* Vloed=nullptr;   // the water of the tide on the Wadweg
    double Waaier=0.,Ruis=0.;
    double RunAge=99.,Echo=0.,Wind=0.,Kraak=0.; FVector2D RunFrom=FVector2D::ZeroVector;
    bool bOp=false;
};
