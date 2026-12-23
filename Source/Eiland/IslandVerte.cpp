// The distance: the air between him and what is far away, the mist in the valleys, and the skin of the sea. Nothing here changes a ride.
// Also the dials with which a list of pictures may turn any number of a living material: "Ocean:Swell=1.3" (IslandTune for the rest).
#include "IslandGame.h"
#include "IslandNevel.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/SkyAtmosphereComponent.h"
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
    const double Deep=IslandTune(TEXT("ver"),2.6)*(1.-IslandTune(TEXT("verhoog"),.35)*Vloei(500.,2600.,High))*(1.+.35*Low)*(1.-.35*Dark)*(1.+.5*W.rain);
    if(FMath::Abs(Deep-V.Deep)>.02) { V.Deep=Deep; H.Air->SetAerialPespectiveViewDistanceScale(float(Deep)); }
    if(const double Reach=IslandTune(TEXT("wolkschaduw"),14.); Reach!=V.Shade) { V.Shade=Reach; H.Sun->CloudShadowExtent=float(Reach); H.Sun->MarkRenderStateDirty(); }

    // The low haze lies over that blue air, in the mean colour of the whole sky. From four kilometres on it hid everything behind it: that was the hard dark blue line along the
    // horizon. On a clear day it may take no more than a small part of what is far away; close by nothing changes, nor do the sunbeams. In mist and rain it does its own work.
    const double Fog=FMath::Max(Vloei(.05,.5,W.mist),.8*Vloei(.1,.7,W.rain)), Most=FMath::Lerp(IslandTune(TEXT("dek"),.14),1.,Fog);
    if(FMath::Abs(Most-V.Most)>.01) { V.Most=Most; H.Haze->SetFogMaxOpacity(float(Most)); }
    if(H.Dome) {      // the sky itself gets no mist from the engine: how much of it hangs between him and the far sky (see M_Firmament), of both layers together
        const auto Pile=[&](double Dense,double Fall) { return Dense/FMath::Max(Fall,.001)*FMath::Pow(2.,-FMath::Clamp(High,0.,900.)*Fall*.1); };
        const double Hangs=Fog<.01?0.:Fog*(Pile(H.Haze->FogDensity,H.Haze->FogHeightFalloff)+Pile(H.Haze->SecondFogData.FogDensity,H.Haze->SecondFogData.FogHeightFalloff))*IslandTune(TEXT("sluier"),1.);
        const FLinearColor Air=H.Haze->FogInscatteringLuminance; H.Dome->SetVectorParameterValue(TEXT("Veil"),FLinearColor(Air.R,Air.G,Air.B,float(Hangs)));
    }

    // The mist in the valleys. Made at the start, thirty metres thick, with a flat top the sun lies on; the engine draws nothing of what is thinner than thin.
    if(!V.Banks.Num()) for(const nevel::Bank& B:nevel::Banks()) {
        auto* Fog=NewObject<ULocalFogVolumeComponent>(this);
        Fog->SetupAttachment(GetRootComponent()); Fog->SetMobility(EComponentMobility::Movable);
        Fog->RadialFogExtinction=0.f; Fog->HeightFogExtinction=0.f; Fog->HeightFogFalloff=1.f; Fog->FogPhaseG=.35f; Fog->FogAlbedo=FLinearColor(.93f,.96f,1.f);
        Fog->SetWorldScale3D(FVector(B.reach*100./ULocalFogVolumeComponent::GetBaseVolumeSize())); Fog->SetWorldLocation(FVector(B.x,B.y,B.z)*100.);
        Fog->SetVisibility(false); Fog->RegisterComponent(); V.Banks.Add(Fog);
    }
    const double Want=IslandTune(TEXT("nevel"),nevel::Much(W))*(1.-SpaceSky)*(1.-.4*Grey*(1.-W.mist));
    V.Mist=Dt<=0.?Want:FMath::FInterpTo(V.Mist,Want,Dt,.35);
    const auto& Where=nevel::Banks();
    for(int i=0;i<V.Banks.Num() && i<int(Where.size());i++) {
        auto* Fog=V.Banks[i]; const nevel::Bank& B=Where[size_t(i)];
        const double Thick=V.Mist*B.thick; const bool On=Thick>.02;
        if(Fog->IsVisible()!=On) Fog->SetVisibility(On);
        if(!On) continue;
        // One unit is the radius of the ball. Thin at the edge, thickest on the floor; about so many metres and half of what is behind it is gone.
        const double Half=IslandTune(TEXT("nevelver"),150.), Tall=IslandTune(TEXT("nevelhoog"),24.);
        const float Extinct=float(Thick*.69*B.reach/Half), Fall=float(B.reach/Tall);
        if(FMath::Abs(Fog->HeightFogExtinction-Extinct)>.02f*FMath::Max(.2f,Extinct)) Fog->SetHeightFogExtinction(Extinct);
        if(Fog->HeightFogFalloff!=Fall) Fog->SetHeightFogFalloff(Fall);
        // It breathes: very slowly up and down, each valley in its own time.
        const float Lift=float((3.*FMath::Sin(Game.time*.05+i*1.9)+IslandTune(TEXT("nevelop"),4.))/B.reach); if(FMath::Abs(Fog->HeightFogOffset-Lift)>.002f) Fog->SetHeightFogOffset(Lift);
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
