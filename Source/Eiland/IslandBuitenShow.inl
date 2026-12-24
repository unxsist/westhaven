// The kites over the parks and the beach (IslandVlieger.h says where they are), and the people on their rugs: when it rains or gets dark they pack up
// and go home, never before his eyes. Included at the end of IslandFolk.cpp.
#pragma once
#include "IslandVlieger.h"
#include "IslandTownsfolk.inl"
bool AIslandPilot::OnRug(const FFolk& F) { return F.Does==uint8(IslandTown::EDo::Rug); }
void AIslandPilot::StepBuiten(double Dt)
{
    using IslandTown::EDo; namespace V=vlieger;
    auto& Set=Buiten; if(!Set.Folk.Num()) return;
    const FVector Eye=Camera->GetComponentLocation()*.01, Ahead=Camera->GetForwardVector(); const double Hour=Game.weather.hour;
    const bool bFair=Hour>8. && Hour<21. && Game.weather.rain<.22;
    // One of them in every picture is enough: is it time to go, or to come?
    for(int k=0;k<Set.Folk.Num();k+=8) {
        FFolk& F=Folk[Set.Folk[(k+int(GFrameCounter%8))%Set.Folk.Num()]]; if(F.bAway!=bFair) continue;      // (away while it is fair, or here while it is not)
        const FVector To=FVector(F.Spot.X,F.Spot.Y,F.Height+.8)-Eye; const double Far=To.Size();
        if(Far>110. || (Far>14. && (To|Ahead)<To.Size()*.4)) F.bAway=!bFair;
    }
    // One hears them before one sees them.
    if((Set.Laugh-=Dt)<0.) {
        Set.Laugh=3.5+FMath::FRandRange(0.,4.); if(bFair) for(const FVector& At:Set.Tags) if(FVector::DistSquared(At,Eye)<34.*34.) { Sounds.PlayAt(FMath::RandBool()?ESound::samen_giechel:ESound::kids_yay,.26,At+FVector(0.,0.,1.),ViewYaw,7.,FMath::FRandRange(1.,1.14)); break; }
    }
    for(FKite& K:Set.Kites) {
        FFolk& F=Folk[K.Who]; const FVector Spot(F.Spot.X,F.Spot.Y,F.Height); const double Far=FVector::Dist(Spot,Eye);
        const bool bOut=bFair && !F.bAway && Far<380.;
        // Close by it goes up and comes down on its line; far away it is simply there.
        K.Out=Far>150.?(bOut?1.:0.):FMath::Clamp(K.Out+(bOut?.14:-.16)*Dt,0.,1.);
        const bool bShown=K.Out>.03 && !F.bAway; if(K.Sail->IsVisible()!=bShown) { K.Sail->SetVisibility(bShown); K.Line->SetVisibility(bShown); }
        F.Does=uint8(K.Out>.02 || bFair?EDo::Kite:EDo::Hips);
        if(!bShown) continue;
        // From his hands (kite in Tools/hero/straat.py): a little before him, as high as his chest.
        const double Tall=IslandTown::People[F.Person].Tall/1.76*F.Size, Turn=FMath::DegreesToRadians(F.Face); const FVector Hand=Spot+FVector(FMath::Cos(Turn)*.24*Tall,FMath::Sin(Turn)*.24*Tall,1.17*Tall);
        const double Wind=FMath::DegreesToRadians(F.Heading), T=Game.time;
        const auto At=[&](double When) { const auto P=V::At(When,Wind,K.Luck,K.Out); return FVector(P.x,P.y,P.z); };
        const FVector Now=At(T), Fast=(At(T+.03)-At(T-.03))/.06, Out=Now.GetSafeNormal();
        // It leans on the wind: its belly to him and a little down, its nose up, over towards him, and to where it goes.
        const FVector Up=FVector(0.,0.,1.)*7.+Fast, Nose=(Up-Out*(Up|Out)).GetSafeNormal(); const FVector Belly=(Out*.86+Nose*.50).GetSafeNormal();
        K.Sail->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Belly,Nose-Belly*(Nose|Belly)).ToQuat(),(Hand+Now)*100.));
        // The line hangs through a little, the tail comes behind on the way the kite went. Both as ribbons that lie flat before the camera, and never thinner than a picture point can show.
        K.Line->SetWorldTransform(FTransform(Hand*100.));
        TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV;
        const auto Ribbon=[&](TConstArrayView<FVector> Way,TFunctionRef<double(int)> Wide) {
            const int K0=P.Num();
            for(int i=0;i<Way.Num();i++) {
                const FVector Along=(Way[FMath::Min(i+1,Way.Num()-1)]-Way[FMath::Max(i-1,0)]).GetSafeNormal(), Look=Eye-Hand-Way[i]; const double Away=Look.Size(); const FVector Side=(Along^(Look/FMath::Max(.01,Away))).GetSafeNormal()*FMath::Max(Wide(i),Away*.00045);
                P.Append({(Way[i]-Side)*100.,(Way[i]+Side)*100.}); for(int q=0;q<2;q++) { N.Add(FVector(0.,0.,1.)); UV.Add(FVector2D(.5,.5)); }
                if(i) { const int A=K0+i*2; I.Append({A-2,A-1,A,A-1,A+1,A, A-2,A,A-1,A-1,A,A+1}); }
            }
        };
        const auto Lay=[&](int Section) { if(K.bMade[Section]) K.Line->UpdateMeshSection_LinearColor(Section,P,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false); else { K.bMade[Section]=true; K.Line->CreateMeshSection_LinearColor(Section,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); } P.Reset(); N.Reset(); I.Reset(); UV.Reset(); };
        TArray<FVector,TInlineAllocator<16>> Way; for(int i=0;i<=11;i++) { const double S=i/11.; Way.Add(Now*S-FVector(0.,0.,FMath::Sin(S*PI)*.055*Now.Size())); }
        Ribbon(Way,[](int) { return .004; }); Lay(0);
        const FVector End=Now-(Nose-Belly*(Nose|Belly)).GetSafeNormal()*1.12; Way.Reset();
        for(int i=0;i<=12;i++) { const double S=i/12.; Way.Add(End+(At(T-S*.55)-Now)*.85+(Out*.75*FMath::Cos(.8)-FVector(0.,0.,.62)-Nose*.35)*S*2.6*K.Out+FVector(0.,0.,FMath::Sin(T*5.-S*7.)*.10*S)); }
        Ribbon(Way,[](int i) { return i%3==1?.085:.012; }); Lay(1);        // with bows in it
    }
}
