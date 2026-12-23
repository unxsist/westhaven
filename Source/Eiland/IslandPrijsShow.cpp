// The prize room. On every stand something stands from the first day on: gold when he has won it, of blue glass when it is still to come. Who walks past makes them hop
// and ring, every stand its own note, so that running along the row is a tune. What is new since he was last here is celebrated when he comes in.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

using namespace island;

void AIslandPilot::AnimatePrijs(double Dt)
{
    auto& Z=Thuiswerk->Prijs; auto& Life=HomeLife;
    const FVector Base(HomeX,HomeY,HomeZ), Eye=Camera->GetComponentLocation()*.01-Base;
    const bool bNear=FMath::Abs(Eye.X+1.5)<11. && Eye.Y<-3. && Eye.Y>-28. && Eye.Z>3.5 && Eye.Z<10.;
    if(!bNear && Z.bKnown && Dt>0.) return;
    TArray<UStaticMeshComponent*,TInlineAllocator<24>> All; All.Append(Life.Trophies); All.Append(Life.Cups); if(All.Num()>24) All.SetNum(24);
    if(!Z.bKnown) {
        Z.Glass=TStrongObjectPtr<UMaterialInterface>(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/House/MI_House_BlueGlass.MI_House_BlueGlass"),nullptr,LOAD_NoWarn|LOAD_Quiet));
        for(int i=0;i<All.Num();i++) if(auto* One=All[i]) { Z.At[i]=One->GetRelativeLocation(); for(int k=0;k<One->GetNumMaterials();k++) Z.Own[i].Add(TStrongObjectPtr<UMaterialInterface>(One->GetMaterial(k))); One->SetVisibility(true); }
        Z.Shown=~Z.Won; Z.bKnown=true;
    }
    static constexpr int Tune[]={0,2,4,5,7,9,11,12,14,16,17,19,21,12,16,19,24,28};
    int Fresh=0;
    for(int i=0;i<All.Num();i++) {
        auto* One=All[i]; if(!One) continue;
        const uint32 Bit=1u<<i; const bool bWon=(Z.Won&Bit)!=0u;
        if(((Z.Shown^Z.Won)&Bit)!=0u) {
            for(int k=0;k<Z.Own[i].Num();k++) One->SetMaterial(k,bWon || !Z.Glass.IsValid()?Z.Own[i][k].Get():Z.Glass.Get());
            One->SetCastShadow(bWon); One->SetVisibility(bWon || Z.Glass.IsValid());
            if(bWon && Dt>0. && Game.time>4.) { ++Fresh; Z.Hop[i]=1.; Toon(EToon::Glitter,Z.At[i]*.01+FVector(0.,0.,.2),.8); }
        }
        // Who comes by: he, or a friend.
        const FVector At=Z.At[i]*.01; const Pose& P=Game.Player(); bool bBy=Game.active==Foot && FVector::Dist2D(At,FVector(P.x,P.y,P.z))<1.35 && FMath::Abs(P.z-At.Z)<2.2;
        for(const FOther& Mate:HomeOthers) bBy=bBy || (Mate.bFoot && FVector::Dist2D(At,Mate.At)<1.35 && FMath::Abs(Mate.At.Z-At.Z)<2.2);
        if(bBy && !(Z.Near&Bit) && Dt>0.) {
            Z.Hop[i]=bWon?1.:.55; Sounds.Play(ESound::piano_note,bWon?.4:.2,0.,FMath::Pow(2.,(Tune[i%UE_ARRAY_COUNT(Tune)]+(bWon?0:12))/12.));
            if(bWon) Toon(EToon::Glitter,At+FVector(0.,0.,.25),.45);
        }
        Z.Near=bBy?Z.Near|Bit:Z.Near&~Bit;
        Z.Hop[i]=FMath::Max(0.,Z.Hop[i]-Dt/.7);
        const double H=Z.Hop[i], Up=(bWon?.03+.02*FMath::Sin(Game.time*1.8+i):0.)+.34*4.*H*(1.-H);
        const bool bCup=i>=Life.Trophies.Num();
        One->SetRelativeLocationAndRotation(Z.At[i]+FVector(0.,0.,Up*100.),FRotator(0.,Game.time*(bCup?bWon?26.:0.:bWon?40.:12.)+i*27.+360.*FMath::SmoothStep(0.,1.,1.-H)*(H>0.),0.));
    }
    Z.Shown=Z.Won;
    if(Fresh) { Sounds.Play(ESound::fanfare_hero,.45); Lore.Confetti=FMath::Max(Lore.Confetti,.9); }
}
