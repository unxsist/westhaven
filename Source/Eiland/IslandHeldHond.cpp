// His dog in its little cape, for as long as he has a suit on. How the cloth moves is in IslandHeldHond.inl; here it goes to the card, the way the dog itself does (IslandPetShow.cpp).
#include "IslandGame.h"
#include "IslandHeldKern.h"
#include "IslandHeldShow.h"
#include "IslandHeldHond.inl"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

struct FHeldHond { held::HondKaap Kaap; UInstancedStaticMeshComponent* Body=nullptr; FTransform Was; TArray<float> Rows; int Verf=-1; bool bTried=false,bSeen=false; };

// At: where the dog stands, Now: its mesh in the world, Was: the picture before; both of IslandPetShow.cpp. bSeen: it is drawn.
void AIslandPilot::HeldHond(double Dt,const paws::Stance& At,const FTransform& Now,const FTransform& Was,bool bSeen)
{
    const int Mark=HeldMark(); if(!HondKaap) { if(!Mark || !bSeen) return; HondKaap=MakeShared<FHeldHond>(); } auto& S=*HondKaap; constexpr int Wide=held::HondKaap::Botten*3,Floats=held::HondKaap::Getallen;
    if(!bSeen || (!Mark && S.Kaap.groei<=0.) || Game.pet.aloft) { if(S.bSeen) { S.Body->SetVisibility(false); S.bSeen=false; } S.Kaap.Forget(); if(!Mark) S.Kaap.groei=0.; return; }
    if(!S.bTried) {
        S.bTried=true; S.Body=CastMesh(TEXT("/Game/Generated/Hero/Meshes/SM_pak_hond.SM_pak_hond"),1,14000.f); HeldHondBones=UTexture2D::CreateTransient(Wide,2,PF_A32B32G32R32F);
        if(!S.Body || !HeldHondBones) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH pak_hond")); S.Body=nullptr; return; }
        HeldHondBones->SRGB=false; HeldHondBones->Filter=TF_Nearest; HeldHondBones->NeverStream=true; HeldHondBones->AddressX=HeldHondBones->AddressY=TA_Clamp; HeldHondBones->UpdateResource();
        const float Rij[7]={.3f,1.f,0.f,1.f,0.f,1.f,0.f}; for(int d=0;d<7;d++) S.Body->SetCustomDataValue(0,d,Rij[d],d==6);
        for(int m=0;m<S.Body->GetNumMaterials();m++) if(auto* Stof=S.Body->CreateDynamicMaterialInstance(m)) Stof->SetTextureParameterValue(TEXT("Bones"),HeldHondBones);
    }
    if(!S.Body) return;
    if(Mark) if(const int Verf=Mark*16+HeldKeus.Kleur[Mark-1];Verf!=S.Verf) {
        S.Verf=Verf; static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC")};
        // The iron suit is mostly pale enamel: there the dog gets the colour that stands out.
        const int Deel[3]={Mark==3?1:0,Mark==3?0:1,2}; for(int m=0;m<S.Body->GetNumMaterials();m++) if(auto* Stof=::Cast<UMaterialInstanceDynamic>(S.Body->GetMaterial(m))) for(int k=0;k<3;k++) Stof->SetVectorParameterValue(Slots[k],HeldVerf(Mark,HeldKeus.Kleur[Mark-1],Deel[k]));
    }
    if(Mark && S.Kaap.groei<=0. && !bDress && Dt>0.) Toon(EToon::Glitter,Now.GetLocation()*.01+FVector(0.,0.,.6),.5);
    S.Kaap.Step(Paws,At,Dt,Mark!=0); if(bDress && Mark) S.Kaap.groei=1.;
    float Rij[Floats]; S.Kaap.Export(Paws,At,Rij); const bool bVers=!S.bSeen || S.Rows.Num()!=Floats; if(bVers) { S.Rows.SetNumUninitialized(Floats); FMemory::Memcpy(S.Rows.GetData(),Rij,sizeof(Rij)); }
    if(HeldHondBones->GetResource()) {
        float* Copy=new float[size_t(Floats)*2]; FMemory::Memcpy(Copy,Rij,sizeof(Rij)); FMemory::Memcpy(Copy+Floats,S.Rows.GetData(),sizeof(Rij)); auto* Part=new FUpdateTextureRegion2D(0,0,0,0,Wide,2);
        HeldHondBones->UpdateTextureRegions(0,1,Part,Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
    }
    FMemory::Memcpy(S.Rows.GetData(),Rij,sizeof(Rij));
    S.Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{bVers?Now:Was},true,true,false); if(!S.Body->IsVisible()) S.Body->SetVisibility(true); S.bSeen=true;
}
