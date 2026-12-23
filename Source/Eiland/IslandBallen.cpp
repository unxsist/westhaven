// The ball pit: one beside the trampoline in his garden, one on the pool deck of the ship (Tools/house/ballen.py makes the models). Most of the balls lie
// still in the model; these ones fly when somebody jumps in or wades through. Every screen throws its own.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

using namespace island;

namespace IslandBallen
{
    constexpr double Wide=2.19, Rim=.46, Fill=.40, Radius=.09;       // as in ballen.py
    constexpr int Colours=6, Each=46;
}

void AIslandPilot::AnimateBallen(double Dt)
{
    using namespace IslandBallen;
    FThuis& T=*Thuiswerk;
    auto& Luck=Effects.Random;
    for(FThuis::FPit& Pit:T.Pits) {
        FDekView Deck(*this,Pit.bShip);
        const FVector Eye=Camera->GetComponentLocation()*.01-Pit.At;
        const bool bNear=Eye.SizeSquared()<(Pit.bSeen?900.:625.);
        if(bNear!=Pit.bSeen) { Pit.bSeen=bNear; for(auto* Row:Pit.Balls) if(Row) Row->SetVisibility(bNear); }
        if(!bNear) continue;
        const int Many=Pit.Pos.Num();
        // Who is in it: he himself, friends, and his dog when it comes along.
        struct FWho { FVector At; double Speed=0., Fall=0.; };
        FWho Who[10]; int Count=0;
        const auto Join=[&](const FVector& World,int Key) {
            const FVector At=World-Pit.At;
            if(Count>=10 || Key>=10) return;
            FThuis::FPit::FWas& Was=Pit.Was[Key];
            const FVector Step=(At-Was.At)/FMath::Max(Dt,.001);
            const bool bIn=FMath::Abs(At.X)<Wide+.1 && FMath::Abs(At.Y)<Wide+.1 && At.Z>-.4 && At.Z<.75;
            FWho One; One.At=At; One.Speed=Was.bKnown?FMath::Min(9.,Step.Size2D()):0.;
            if(bIn && !Was.bIn && Was.bKnown) One.Fall=FMath::Clamp(FMath::Max(-Was.Down,-Step.Z),0.,12.);
            Was.bIn=bIn; Was.Down=Step.Z; Was.At=At; Was.bKnown=true;
            if(bIn) Who[Count++]=One;
        };
        const Pose& P=Game.Player();
        if(Game.active==Foot && Game.riding<0) Join(FVector(P.x,P.y,P.z),0);
        const Pose Dog=Game.pet.World(Game); if(Pit.bShip==Game.aboard || !bVaart) Join(FVector(Dog.x,Dog.y,Dog.z),1);
        for(int i=0;i<HomeOthers.Num() && i<8;i++) if(HomeOthers[i].bFoot) Join(HomeOthers[i].At,2+i);
        if(!Count && Pit.Calm>1.) continue;
        // ---- They push the balls aside, and a jump throws them up.
        double Stir=0.;
        for(int k=0;k<Count;k++) {
            const FWho& W=Who[k];
            const bool bPlop=W.Fall>1.5;
            if(bPlop) Stir=FMath::Max(Stir,.35+W.Fall*.09); else if(W.Speed>.5) Stir=FMath::Max(Stir,.10+.03*W.Speed);
            const double Reach=bPlop?1.1+W.Fall*.12:.52;
            if(bPlop || W.Speed>.4) for(int i=0;i<Many;i++) {
                FVector Off=Pit.Pos[i]-W.At; const double Far=Off.Size2D();
                if(Far>Reach || Pit.Pos[i].Z>W.At.Z+1.5) continue;
                Off=Far>.02?FVector(Off.X/Far,Off.Y/Far,0.):FVector(1.,0.,0.);
                const double Near=1.-Far/Reach;
                if(bPlop) Pit.Vel[i]+=Off*W.Fall*Luck.FRandRange(.10f,.34f)+FVector(0.,0.,W.Fall*Near*Luck.FRandRange(.35f,.85f)+.6);
                else if(Pit.Vel[i].Z<.4) Pit.Vel[i]+=Off*W.Speed*Luck.FRandRange(.15f,.5f)+FVector(0.,0.,W.Speed*Luck.FRandRange(.12f,.5f));
            }
        }
        // ---- Down again on the others.
        double Stirred=0.;
        const double Dt2=FMath::Min(Dt,.05);
        for(int i=0;i<Many;i++) {
            FVector& At=Pit.Pos[i]; FVector& V=Pit.Vel[i];
            const double Rest=Fill-Radius*.25+.05*FMath::Sin(i*7.3);
            if(V.IsNearlyZero(.02) && At.Z<=Rest+.005) { V=FVector::ZeroVector; continue; }
            Stirred=FMath::Max(Stirred,V.Size());
            V.Z-=11.*Dt2; At+=V*Dt2;
            if(At.Z<Rest) { At.Z=Rest; const double Hit=-V.Z; V.Z=Hit>1.?Hit*.34:0.; V.X*=.55; V.Y*=.55; }
            if(FMath::Abs(At.X)>Wide-Radius) { At.X=FMath::Sign(At.X)*(Wide-Radius); V.X*=-.5; }
            if(FMath::Abs(At.Y)>Wide-Radius) { At.Y=FMath::Sign(At.Y)*(Wide-Radius); V.Y*=-.5; }
        }
        Pit.Calm=Stirred>.05?0.:Pit.Calm+Dt;
        for(int c=0;c<Colours;c++) if(auto* Row=Pit.Balls[c]) {
            Pit.Draw.Reset();
            for(int i=c;i<Many;i+=Colours) Pit.Draw.Add(FTransform((Pit.At+Pit.Pos[i])*100.));
            Row->BatchUpdateInstancesTransforms(0,Pit.Draw,false,true,false);
        }
        // ---- It rattles, and from high up everybody cheers.
        if(Stir>0. && Dt>0. && (Game.time>Pit.NextRattle || Pit.NextRattle>Game.time+1.)) {
            Pit.NextRattle=Game.time+(Stir>.3?.25:.17);
            Sounds.Play(Klank(TEXT("ballenbak"),ESound::debris_patter),FMath::Min(.6,Stir),0.,Luck.FRandRange(1.35f,1.7f));
            if(Stir>.35) Sounds.Play(ESound::pop,.3,0.,.7);
            if(Stir>.9) { Sounds.Play(ESound::kids_yay,.35); AlbumAsk(TEXT("trampoline"),-1,-1,.2); }
        }
    }
}
