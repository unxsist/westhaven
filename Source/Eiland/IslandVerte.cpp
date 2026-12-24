// The distance: the air between him and what is far away, the mist in the valleys, and the skin of the sea. Nothing here changes a ride.
// Also the dials with which a list of pictures may turn any number of a living material: "Ocean:Swell=1.3" (IslandTune for the rest).
#include "IslandGame.h"
#include "IslandNevel.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);      // IslandWeather.cpp

namespace verte {
double Vloei(double A,double B,double X) { const double T=FMath::Clamp((X-A)/(B-A),0.,1.); return T*T*(3.-2.*T); }
struct FTurned { TWeakObjectPtr<UMaterialInstanceDynamic> Skin; FName Dial; bool bColour; FLinearColor Was; };
TArray<FTurned> Turned;
}

// Pictures only: every key with a colon turns a dial of a living material, for one picture. "Name:Dial=1" or "Name:Dial.r=1" for one part of a colour.
void AIslandPilot::VerteKnoppen(const TMap<FString,double>& Keys)
{
    using namespace verte;
    for(const FTurned& T:Turned) if(auto* Skin=T.Skin.Get()) { if(T.bColour) Skin->SetVectorParameterValue(T.Dial,T.Was); else Skin->SetScalarParameterValue(T.Dial,T.Was.R); }
    Turned.Reset();
    for(const auto& Key:Keys) {
        FString Who,Dial; if(!Key.Key.Split(TEXT(":"),&Who,&Dial)) continue;
        if(Who==TEXT("engine")) { if(auto* Var=IConsoleManager::Get().FindConsoleVariable(*Dial)) { const double Full=Key.Value; if(Full==FMath::FloorToDouble(Full)&&FMath::Abs(Full)<2.e9) Var->Set(int32(Full),ECVF_SetByCode); else Var->Set(float(Full),ECVF_SetByCode); } else UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_DIAL_UNKNOWN %s"),*Dial); continue; }      // "engine:r.Something=0": holds until the next picture that says otherwise
        FString Part; const bool bColour=Dial.Split(TEXT("."),&Dial,&Part);
        int Found=0;
        for(auto& Each:GrowthSkins) {
            auto* Skin=Cast<UMaterialInstanceDynamic>(Each); if(!Skin || !Skin->Parent) continue;
            const FString Name=Skin->Parent->GetName(); if(Name!=Who && Name!=TEXT("M_")+Who && Name!=TEXT("MI_")+Who) continue;
            if(bColour) {
                FLinearColor C; if(!Skin->GetVectorParameterValue(FMaterialParameterInfo(FName(*Dial)),C)) continue;
                Turned.Add({Skin,FName(*Dial),true,C});
                (Part==TEXT("r")?C.R:Part==TEXT("g")?C.G:Part==TEXT("b")?C.B:C.A)=float(Key.Value); Skin->SetVectorParameterValue(FName(*Dial),C);
            } else {
                float V=0.f; if(!Skin->GetScalarParameterValue(FMaterialParameterInfo(FName(*Dial)),V)) continue;
                Turned.Add({Skin,FName(*Dial),false,FLinearColor(V,0.f,0.f)}); Skin->SetScalarParameterValue(FName(*Dial),float(Key.Value));
            }
            Found++;
        }
        if(!Found) UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_DIAL_UNKNOWN %s"),*Key.Key);
    }
}

// Light blue air, more of it the further it is: what is far away becomes softer and lighter, and the sea runs over into the sky. Never white, and
// never so much that a mountain on the other side of the world is gone.
void AIslandPilot::VerteLucht(double Dt,double Day,double Dark,double Low)
{
    using namespace verte;
    auto& H=Heavens; auto& V=Verte;
    const Weather& W=Game.weather;
    if(!H.Air || Ocean.bUnder) return;
    const double Grey=Vloei(.5,1.,W.cover), High=Camera->GetComponentLocation().Z*.01;
    // From high up he looks through more of it: there it takes a step back, or the land below him would grow pale.
    const double Deep=IslandTune(TEXT("verte"),2.6)*(1.-IslandTune(TEXT("verhoog"),.35)*Vloei(500.,2600.,High))*(1.+.35*Low)*(1.-.35*Dark)*(1.+.5*W.rain);
    if(FMath::Abs(Deep-V.Deep)>.02) { V.Deep=Deep; H.Air->SetAerialPespectiveViewDistanceScale(float(Deep)); }
    if(const double Reach=IslandTune(TEXT("wolkschaduw"),14.); Reach!=V.Shade) { V.Shade=Reach; H.Sun->CloudShadowExtent=float(Reach); H.Sun->MarkRenderStateDirty(); }

    // The low haze lies over that blue air, in the mean colour of the whole sky. From four kilometres on it hid everything behind it: that was the hard dark blue line along the
    // horizon. On a clear day it may take no more than a small part of what is far away; close by nothing changes, nor do the sunbeams. In mist and rain it does its own work.
    const double Fog=FMath::Max(Vloei(.05,.5,W.mist),.8*Vloei(.1,.7,W.rain)), Most=FMath::Lerp(IslandTune(TEXT("dek"),.14),1.,Fog);
    if(FMath::Abs(Most-V.Most)>.01) { V.Most=Most; H.Haze->SetFogMaxOpacity(float(Most)); }
    if(H.Vapour) if(const float Dim=float(Vloei(.05,.5,W.mist)*IslandTune(TEXT("wolkmist"),1.)); FMath::Abs(Dim-V.Dim)>.004f) { V.Dim=Dim; H.Vapour->SetScalarParameterValue(TEXT("Dim"),Dim); }      // and the clouds near the horizon get none either: they go
    if(H.Dome) {      // the sky itself gets no mist from the engine: how much of it hangs between him and the far sky (see M_Firmament), of both layers together. From higher up it stays as it is at sixty metres, or the white sea ended against a dark sky
        const auto Pile=[&](double Dense,double Fall) { return Dense/FMath::Max(Fall,.001)*FMath::Pow(2.,-FMath::Clamp(High,0.,60.)*Fall*.1); };
        const double Hangs=Fog<.01?0.:Fog*(Pile(H.Haze->FogDensity,H.Haze->FogHeightFalloff)+Pile(H.Haze->SecondFogData.FogDensity,H.Haze->SecondFogData.FogHeightFalloff))*IslandTune(TEXT("sluier"),1.);
        const FLinearColor Air=H.Haze->FogInscatteringLuminance; H.Dome->SetVectorParameterValue(TEXT("Veil"),FLinearColor(Air.R,Air.G,Air.B,float(Hangs)));
    }

    // In the evening the sky glows along the horizon; the far sea gets the very same glow (M_Ocean), or it lies there as a grey plank with a hard edge.
    if(H.Dome) {
        if(V.Skins!=GrowthSkins.Num()) {
            V.Skins=GrowthSkins.Num(); V.Seas.Reset(); V.Rose.R=-1.f;
            for(auto& Each:GrowthSkins) if(auto* Skin=Cast<UMaterialInstanceDynamic>(Each); Skin && Skin->Parent && Skin->Parent->GetName()==TEXT("M_Ocean")) V.Seas.Add(Skin);
        }
        const float Glow=float(IslandTune(TEXT("gloed"),1.)); FLinearColor Rose,Gold,SunAt;
        if(H.Dome->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Rose")),Rose) && H.Dome->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Gold")),Gold) && H.Dome->GetVectorParameterValue(FMaterialParameterInfo(TEXT("SunAt")),SunAt)) {
            Rose*=Glow; Gold*=Glow;
            if(Rose.R>0.f || V.Rose.R!=Rose.R) for(auto& Each:V.Seas) if(auto* Skin=Each.Get()) {
                Skin->SetVectorParameterValue(TEXT("Rose"),Rose); Skin->SetVectorParameterValue(TEXT("Gold"),Gold); Skin->SetVectorParameterValue(TEXT("SunAt"),SunAt);
            }
            V.Rose=Rose;
        }
    }

    // The mist in the valleys (M_Mist, Tools/Sea.py): one box for every bank, made at the first mist; the material finds the mist in it, thickest on the floor.
    const double Want=IslandTune(TEXT("nevel"),nevel::Much(W))*(1.-SpaceSky)*(1.-.4*Grey*(1.-W.mist));
    V.Mist=Dt<=0.?Want:FMath::FInterpTo(V.Mist,Want,Dt,.35);
    if(!V.Banks.Num() && V.Mist>.01 && !V.bMistless) {
        auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")); auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Mist.M_Mist"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        V.bMistless=!Box || !Skin;
        if(!V.bMistless) for(const nevel::Bank& B:nevel::Banks()) {
            auto* Fog=NewObject<UStaticMeshComponent>(this); auto* Skein=UMaterialInstanceDynamic::Create(Skin,Fog);
            Fog->SetupAttachment(GetRootComponent()); Fog->SetMobility(EComponentMobility::Movable); Fog->SetStaticMesh(Box); Fog->SetMaterial(0,Skein);
            Fog->SetCollisionEnabled(ECollisionEnabled::NoCollision); Fog->SetCanEverAffectNavigation(false); Fog->SetCastShadow(false); Fog->bReceivesDecals=false; Fog->bVisibleInReflectionCaptures=false;
            Fog->bAffectDynamicIndirectLighting=false; Fog->bAffectDistanceFieldLighting=false; Fog->bVisibleInRayTracing=false; Fog->TranslucencySortPriority=-20; Fog->ComponentTags.Add(TEXT("Zacht"));
            Fog->SetUsingAbsoluteLocation(true); Fog->SetUsingAbsoluteRotation(true); Fog->SetUsingAbsoluteScale(true);
            Fog->SetWorldScale3D(FVector(B.reach*2.,B.reach*2.,210.)); Fog->SetWorldLocation(FVector(B.x,B.y,B.z+67.)*100.);
            Skein->SetVectorParameterValue(TEXT("Bank"),FLinearColor(float(B.x),float(B.y),float(B.z),float(B.reach)));
            Fog->SetVisibility(false); Fog->RegisterComponent(); V.Banks.Add(Fog); V.Skeins.Add(Skein);
        }
    }
    const auto& Where=nevel::Banks();
    for(int i=0;i<V.Banks.Num() && i<int(Where.size());i++) {
        auto* Fog=V.Banks[i]; auto* Skein=V.Skeins[i].Get(); const nevel::Bank& B=Where[size_t(i)]; if(!Fog || !Skein) continue;
        const double Thick=V.Mist*B.thick; const bool On=Thick>.02;
        if(Fog->IsVisible()!=On) Fog->SetVisibility(On);
        if(!On) continue;
        // After so many metres half of what is behind it is gone. It breathes: very slowly up and down, each valley in its own time.
        const double Lift=3.*FMath::Sin(Game.time*.05+i*1.9)+IslandTune(TEXT("nevelop"),4.);
        Skein->SetVectorParameterValue(TEXT("Much"),FLinearColor(float(Thick*.69/IslandTune(TEXT("nevelver"),100.)),float(IslandTune(TEXT("nevelhoog"),32.)),float(Lift),float(IslandTune(TEXT("neveldik"),.85))));
    }
}

// The lights of a town on the other side of the water. The lamps near him are drawn one by one (UpdateWeather, up to 1500 metres); further on there is one point for every
// 45 metres of street, so that a far coast at night is a string of gold and not a black edge.
void AIslandPilot::VerteLichten(const FVector& EyeM,double Lit)
{
    using namespace verte;
    auto& V=Verte; const double On=IslandTune(TEXT("kust"),1.)*Vloei(.45,.9,Lit)*(1.-SpaceSky)*(1.-.75*Game.weather.mist)*(1.-.4*Game.weather.rain); if(On<.02) return;
    if(V.KustUit!=Lanterns.Num()) {
        V.KustUit=Lanterns.Num(); V.Kust.Reset(); TMap<FIntPoint,int> Seen;
        for(const FLantern& L:Lanterns) {
            if(L.bDay || L.Size<0.f) continue;      // in a tunnel under a mountain, or only the light of a front: no point on the coast
            const FIntPoint Cell(FMath::FloorToInt(L.At.X/45.),FMath::FloorToInt(L.At.Y/45.));
            if(const int* There=Seen.Find(Cell)) { V.Kust[*There].Power+=1.f; continue; }
            FLantern One=L; One.Power=1.f; Seen.Add(Cell,V.Kust.Add(One));
        }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_COASTLIGHTS %d of %d lamps"),V.Kust.Num(),Lanterns.Num());
    }
    const FVector Fore=Camera->GetForwardVector(),Side=Camera->GetRightVector(),Rise=Camera->GetUpVector(); const double T=Game.time;
    for(int i=0;i<V.Kust.Num();i++) {
        const FLantern& L=V.Kust[i]; const FVector To=L.At-EyeM; const double Deep=To|Fore; if(Deep<700.) continue;
        const double Far=To.Size(); if(Far<1300. || Far>7500.) continue;
        const double Many=FMath::Min(1.,.55+.12*double(L.Power)), Shiver=1.+.14*FMath::Sin(T*(1.1+.13*(i%7))+i*2.39);
        FLinearColor Tint=L.Tint.B>.72f && L.Tint.R>.8f?L.Tint*FLinearColor(1.f,.80f,.52f):L.Tint;      // white street lamps are warm from afar, like the pools under them
        Tint.A=float(On*.78*Many*Shiver*Vloei(1300.,1550.,Far)*Vloei(7500.,4800.,Far));
        const double Size=Far*.0021*(.75+.3*Many); const FVector X=Side*Size,Y=Rise*Size;
        Heavens.Shine.Quad(L.At-X-Y,L.At-X+Y,L.At+X+Y,L.At+X-Y,Tint,Tint,EIslandMask::Halo);
    }
}
