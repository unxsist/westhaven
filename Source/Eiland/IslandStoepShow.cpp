// The painted sea on the quay as he sees and hears it: the whale's jet, the pump, the arms that light up and sing, the bows of water, and the little fishes that leap out of
// the paving. The rules are in IslandStoep.cpp, the painting and the models in Tools/ship/zee.py. On land: nothing here sails along with the ship.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

using namespace island;

namespace IslandStoepShow
{
    const FVector Ship(LinerX,LinerY,0.);
    constexpr int Scale[8]={0,2,4,5,7,9,11,12}, Steps[8]={0,2,4,7,9,12,14,16};
    double Tone(int Half) { return FMath::Pow(2.,Half/12.); }
    FLinearColor Shade(int Arm) { static const FLinearColor C[8]={{1.f,.10f,.08f},{1.f,.34f,.03f},{1.f,.72f,.06f},{.12f,.75f,.12f},{.04f,.72f,.60f},{.06f,.38f,1.f},{.34f,.14f,1.f},{1.f,.14f,.52f}}; return C[Arm&7]; }
}

void AIslandPilot::AnimateStoep(double Dt)
{
    using namespace IslandStoepShow; using Mask=EIslandMask;
    if(!Thuiswerk || !Thuiswerk->Sea.Drops) return;
    auto& T=Thuiswerk->Sea; Stoep& S=Game.stoep; auto& Luck=Effects.Random; const double Now=Game.time;
    // ---- Who walks there, for the next step.
    std::vector<std::array<double,4>> Others;
    if(!Game.aboard) {
        for(const FOther& Mate:HomeOthers) if(Mate.bFoot && Others.size()<4) Others.push_back({double(1+Mate.Who%80),Mate.At.X-LinerX,Mate.At.Y-LinerY,Mate.At.Z});
        const Pose Dog=Game.pet.World(Game); Others.push_back({95.,Dog.x-LinerX,Dog.y-LinerY,Dog.z});
    }
    S.Friends(Others);
    const FVector Eye=Camera->GetComponentLocation()*.01-Ship;
    const bool bNear=S.awake && Eye.X>-10. && Eye.X<110. && Eye.Y>stoep_::From-60. && Eye.Y<stoep_::Till+60. && Eye.Z<60.;
    if(bNear!=T.bSeen || Dt==0.) { T.bSeen=bNear; for(auto* Row:T.All) if(Row) Row->SetVisibility(bNear); }
    const int Counts[10]={S.blasts,S.pumps,S.notes,S.echoes,S.tickles,S.falls,S.hops,S.landed,S.parties,S.spouts};
    const auto Heard=[&](int k) { return T.bKnown && Counts[k]!=T.Was[k] && Dt>0. && bNear; };
    const auto Soft=[&](double X,double Y) { return FMath::Clamp(1.12-FVector::Dist2D(Eye,FVector(X,Y,0.))/42.,0.,1.); };
    const auto Wet=[&](const FVector& At,int Many,double Out,double Up) { for(int i=0;i<Many;i++) { const double A=Luck.FRand()*2.*PI, V=Out*Luck.FRandRange(.3f,1.f); Effects.Emit(Ship+At,{FMath::Cos(A)*V,FMath::Sin(A)*V,Up*Luck.FRandRange(.35f,1.f)},FLinearColor(.84f,.95f,1.f,.92f),i%3?Mask::Drop:Mask::Spray,Luck.FRandRange(.5f,1.f),i%3?.035:.11,i%3?0.:.22,11.); } };
    const FVector Hole(stoep_::HoleX,stoep_::HoleY,Stoep::Ground+.04), Octo(stoep_::OctoX,stoep_::OctoY,Stoep::Ground+.05);
    // ---- The whale.
    if(Heard(0)) {
        const double Loud=Soft(Hole.X,Hole.Y), Hard=FMath::Clamp((S.up-7.)/6.,0.,1.);
        Sounds.Play(ESound::splash_small,.6*Loud,0.,.62); Sounds.Play(ESound::whoosh,(.35+.3*Hard)*Loud,0.,.85+.2*Hard); if(S.by>=0) Sounds.Play(Klank(TEXT("trampoline"),ESound::boing),.35*Loud,0.,.6*Tone(Steps[FMath::Min(S.row,7)]));
        Toon(EToon::Plons,Ship+Hole,.55+.35*Hard);
        if(S.by==0) { Wreck.Jolt=FMath::Max(Wreck.Jolt,.03+.04*Hard); if(S.row>=2 || Hard>.5) Sounds.Play(ESound::kids_yay,.45,0.,1.05); if(S.row==3 || (Hard>.6 && S.row<2)) AlbumAsk(TEXT("schip"),HomeOthers.Num()?0:-1,-1,S.up/16.*.9); }
        if(S.by>=0 && S.row%3==2) Sounds.Play(ESound::whale_song,.35*Loud,0.,1.25);
        T.Ring=1.;
    }
    if(Heard(1)) { const double Loud=Soft(stoep_::TailX,stoep_::TailY); Sounds.Play(ESound::splash_small,.4*Loud,0.,.9+.5*S.pump); Sounds.Play(ESound::boing,.28*Loud,0.,.6+.5*S.pump); Wet(FVector(stoep_::TailX,stoep_::TailY,Stoep::Ground+.05),14,2.4,2.2); T.Pump=1.; }
    // ---- The octopus.
    if(Heard(2) && S.arm>=0) {
        const double Loud=Soft(Octo.X,Octo.Y), A=(S.arm+.5)*PI/4.+PI/2.+stoep_::Swirl*1.5; const FVector At=Octo+FVector(FMath::Cos(A),FMath::Sin(A),0.)*2.6;
        Sounds.Play(ESound::piano_note,(S.soft?.62:.8)*Loud,0.,Tone(Scale[S.arm&7]));  if(S.soft) Sounds.Play(ESound::ding,.14*Loud,0.,2.*Tone(Scale[S.arm&7]));
        for(int i=0;i<(S.soft?10:6);i++) Effects.Emit(Ship+At+FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),.05),{Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),Luck.FRandRange(1.2f,2.8f)},Shade(S.arm),Mask::Core,.75,.055,.02,1.8);
    }
    if(Heard(4)) { Sounds.Play(ESound::boing,.4*Soft(Octo.X,Octo.Y),0.,1.5); Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.3*Soft(Octo.X,Octo.Y),0.,1.35); }
    if(Heard(3)) {      // and she squirts, in every colour
        Sounds.Play(ESound::pop,.6*Soft(Octo.X,Octo.Y),0.,.6); Sounds.Play(ESound::kids_yay,.35*Soft(Octo.X,Octo.Y),0.,1.2);
        for(int i=0;i<64;i++) { const double A=Luck.FRand()*2.*PI, V=Luck.FRandRange(1.f,4.2f); auto& M=Effects.Emit(Ship+Octo,{FMath::Cos(A)*V,FMath::Sin(A)*V,Luck.FRandRange(2.5f,6.5f)},Shade(i),Mask::Drop,Luck.FRandRange(.8f,1.5f),.06,0.,9.8); M.Drag=.2; }
    }
    // ---- The bows of water and the fishes.
    if(Heard(9)) { const double Loud=Soft(36.7,Eye.Y); if(Now>T.NextSpit || T.NextSpit>Now+1.) { T.NextSpit=Now+.09; Sounds.Play(ESound::whoosh,.14*Loud,0.,1.7+.1*(S.spouts%4)); Sounds.Play(ESound::surface_up,.16*Loud,0.,1.5); } }
    if(Heard(5)) { const auto& B=stoep_::Bows[FMath::Clamp(S.fell,0,Stoep::Bows-1)]; const FVector At(S.bows[size_t(FMath::Clamp(S.fell,0,Stoep::Bows-1))].west?B.east:B.west,B.y,Stoep::Ground+.05); Sounds.Play(ESound::splash_small,.24*Soft(At.X,At.Y),0.,Luck.FRandRange(1.3f,1.6f)); Wet(At,8,1.5,2.); }
    if(Heard(6) && S.hopAt>=0) {
        const auto& F=stoep_::Fishes[S.hopAt]; const double Loud=Soft(F.x,F.y);
        Sounds.Play(ESound::piano_note,.5*Loud,0.,2.*Tone(Steps[S.chain%8]+12*(S.chain/8%2))); Sounds.Play(ESound::splash_small,.35*Loud,0.,1.5); Wet(FVector(F.x,F.y,Stoep::Ground+.05),14,1.6,3.2);
    }
    if(Heard(7)) for(int k=0;k<Stoep::Fishes;k++) if(S.ring[size_t(k)]>.985) { const auto& F=stoep_::Fishes[k]; Sounds.Play(ESound::splash_small,.28*Soft(F.x,F.y),0.,1.75); Wet(FVector(F.x,F.y,Stoep::Ground+.05),12,1.5,2.4); break; }
    if(Heard(8)) { const auto& F=stoep_::Fishes[FMath::Clamp(S.hopAt,0,Stoep::Fishes-1)]; Sounds.Play(ESound::fanfare_hero,.4*Soft(F.x,F.y)); Sounds.Play(ESound::kids_yay,.5*Soft(F.x,F.y)); Toon(EToon::Confetti,Ship+FVector(F.x,F.y,Stoep::Ground+1.2),1.); for(double& Age:T.Party) if(Age>2.) Age=-.13*(&Age-T.Party); T.PartyAt=FVector(F.x,F.y,Stoep::Ground); }
    T.bKnown=true; FMemory::Memcpy(T.Was,Counts,sizeof(Counts));
    if(!bNear) return;
    T.Ring=FMath::Max(0.,T.Ring-Dt*1.2); T.Pump=FMath::Max(0.,T.Pump-Dt*3.);
    const auto Fill=[&](UInstancedStaticMeshComponent* Row,TArray<FTransform>& What) { if(!Row) return; const int Room=Row->GetInstanceCount(); What.SetNum(FMath::Min(What.Num(),Room)); while(What.Num()<Room) What.Add(FTransform(FQuat::Identity,(Ship+Hole-FVector(0.,0.,1.))*100.,FVector(.0005))); Row->BatchUpdateInstancesTransforms(0,What,false,true,false); };
    // ---- The water: the jet of the whale and the bows, out of drops that hang together.
    TArray<FTransform> Drops; const auto Drop=[&](const FVector& At,const FVector& Along,double Wide,double Long) { Drops.Add(FTransform(FRotationMatrix::MakeFromZ(Along.GetSafeNormal()).ToQuat(),(Ship+At)*100.,FVector(Wide,Wide,Long))); };
    if(const double High=S.Top(); High>.05) {
        const double Foot_=S.up*S.blast>0. && S.blast>S.up/16.?FMath::Min(1.,(S.blast-S.up/16.)/(S.up/16.))*High*.6:0.; constexpr int Parts=9;
        for(int i=0;i<Parts;i++) { const double U=(i+.5)/Parts, Z=FMath::Lerp(Foot_,High,U), Wob=.05*FMath::Sin(Now*21.+i*2.2); Drop(Hole+FVector(Wob,.05*FMath::Cos(Now*17.+i*1.7),Z),FVector(Wob*.3,0.,1.),(.17+.10*FMath::Sin(Now*26.+i*1.9)*.3+.10*U)*(.8+.02*S.up),(High-Foot_)/Parts*1.5); }
        if(Dt>0.) for(int n=0;n<3;n++) if(Luck.FRand()<Dt*60.) { const double A=Luck.FRand()*2.*PI; Effects.Emit(Ship+Hole+FVector(0.,0.,High),{FMath::Cos(A)*1.7,FMath::Sin(A)*1.7,Luck.FRandRange(-.5f,1.5f)},FLinearColor(.88f,.97f,1.f,.8f),Mask::Spray,.7,.16,.4,9.); }
        Sounds.Hold(ESound::slide_water,.4*Soft(Hole.X,Hole.Y),1.1);
    } else if(S.charge>0.) {      // it gurgles
        if(Dt>0. && Luck.FRand()<Dt*45.) { const double A=Luck.FRand()*2.*PI; Effects.Emit(Ship+Hole+FVector(FMath::Cos(A)*.3,FMath::Sin(A)*.3,0.),{FMath::Cos(A)*.8,FMath::Sin(A)*.8,Luck.FRandRange(1.f,2.6f)},FLinearColor(.88f,.97f,1.f,.9f),Mask::Drop,.5,.05,0.,9.8); }
        Sounds.Hold(ESound::slide_water,.25,.7+S.charge*2.);
    } else if(S.pump>.05 && Dt>0. && Luck.FRand()<Dt*24.*S.pump) Effects.Emit(Ship+Hole,{Luck.FRandRange(-.4f,.4f),Luck.FRandRange(-.4f,.4f),1.5+3.*S.pump},FLinearColor(.88f,.97f,1.f,.9f),Mask::Drop,.7,.05,0.,9.8);
    for(int k=0;k<Stoep::Bows;k++) {
        const auto& B=S.bows[size_t(k)]; if(B.to<=0.) continue;
        const auto& P=stoep_::Bows[k]; const double From=B.west?P.west:P.east, Wide=(B.west?1.:-1.)*(P.east-P.west), High=3.3+.2*(k%2);
        const auto Along=[&](double U) { return FVector(From+Wide*U,P.y,Stoep::Ground+.05+4.*High*U*(1.-U)); };
        constexpr int Parts=11; const double Flow=FMath::Frac(Now*2.4+k*.37)/Parts;
        for(int i=0;i<Parts;i++) { const double U=double(i)/Parts+Flow; if(U<B.from || U>B.to) continue; const FVector A=Along(FMath::Max(B.from,U-.055)), C=Along(FMath::Min(B.to,U+.055)); Drop((A+C)*.5,C-A,.052+.016*FMath::Sin(i*2.4+Now*9.),FVector::Dist(A,C)*1.15); }
        if(Dt>0. && B.to<1. && Luck.FRand()<Dt*50.) Effects.Emit(Ship+Along(B.to),{Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),.4},FLinearColor(.88f,.97f,1.f,.8f),Mask::Spray,.5,.10,.2,8.);
        if(Dt>0. && B.to>=1. && Luck.FRand()<Dt*22.) Effects.Emit(Ship+Along(1.),{Luck.FRandRange(-1.2f,1.2f),Luck.FRandRange(-1.2f,1.2f),Luck.FRandRange(.8f,2.2f)},FLinearColor(.88f,.97f,1.f,.85f),Mask::Drop,.5,.03,0.,9.8);
    }
    Fill(T.Drops,Drops);
    // ---- What lights up in the paving.
    TArray<FTransform> Arms,Rings;
    for(int k=0;k<Stoep::Arms;k++) if(const double L=S.lit[size_t(k)]; L>.03) Arms.Add(FTransform(FRotator(0.,90.+45.*(k+.5),0.),(Ship+Octo+FVector(0.,0.,-.02))*100.,FVector(1.+.03*L,1.+.03*L,1.)));
    const auto Ring=[&](double X,double Y,double Size) { Rings.Add(FTransform(FQuat::Identity,(Ship+FVector(X,Y,Stoep::Ground+.022))*100.,FVector(Size,Size,1.))); };
    for(int k=0;k<Stoep::Fishes;k++) if(const double L=S.ring[size_t(k)]; L>.04) Ring(stoep_::Fishes[k].x,stoep_::Fishes[k].y,.70+.55*(1.-L));
    if(T.Ring>.02) Ring(stoep_::HoleX,stoep_::HoleY,1.1+1.6*(1.-T.Ring));
    if(T.Pump>.02) Ring(stoep_::TailX,stoep_::TailY,1.2+.5*(1.-T.Pump));
    Fill(T.Arms,Arms); Fill(T.Rings,Rings);
    // ---- The fishes in the air.
    TArray<FTransform> Fish[3];
    const auto Leaps=[&](int Kind,const FVector& A,const FVector& C,double High,double U) {
        const FVector D=C-A, At=A+D*U+FVector(0.,0.,4.*High*U*(1.-U)-.1), Way=(D+FVector(0.,0.,4.*High*(1.-2.*U))).GetSafeNormal();
        const FVector Side=(FVector::UpVector^D).GetSafeNormal(); const FQuat Turn=FRotationMatrix::MakeFromXY(Way,Side.IsNearlyZero()?FVector::RightVector:Side).ToQuat();
        Fish[Kind%3].Add(FTransform(Turn*FQuat(FVector::UpVector,.35*FMath::Sin(U*30.)),(Ship+At)*100.,FVector(1.25*FMath::SmoothStep(0.,.12,FMath::Min(U,1.-U)+.03))));
    };
    for(const auto& L:S.leaps) if(L.from>=0) {
        const auto& A=stoep_::Fishes[L.from]; const FVector From(A.x,A.y,Stoep::Ground); FVector To=From+FVector(FMath::Cos(A.yaw),FMath::Sin(A.yaw),0.)*1.2;
        if(L.to>=0) To=FVector(stoep_::Fishes[L.to].x,stoep_::Fishes[L.to].y,Stoep::Ground);
        Leaps(L.from,From,To,L.to>=0?1.7:2.4,FMath::Clamp(L.age/Stoep::Flight,0.,1.));
    }
    for(int k=0;k<6;k++) { double& Age=T.Party[k]; if(Age>2.) continue; Age+=Dt; const double U=Age/1.1; if(U<0. || U>1.) { if(U>1.) Age=9.; continue; } const double A=k*PI/3.; const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); Leaps(k,T.PartyAt+Out*.7,T.PartyAt+Out*2.6,2.6,U); }
    for(int k=0;k<3;k++) Fill(T.Fish[k],Fish[k]);
}
