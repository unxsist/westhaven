// The hall of the suitcases as he sees and hears it: suitcases that ride along and jump when he presses, the scanner that shows him (and his dog, and the two of them) as a
// skeleton, the stamp that stops right above his hair. The rules are in IslandKoffer.cpp, the models in Tools/ship/koffer.py and rontgen.py.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"

using namespace island;

namespace IslandKofferShow
{
    const FLinearColor Tints[Koffer::Kinds]={{.80f,.02f,.03f},{.04f,.28f,.85f},{1.f,.56f,.02f},{.04f,.44f,.13f},{.85f,.08f,.32f},{.19f,.08f,.62f}};
    const FVector Ship(LinerX,LinerY,0.);
}

// He presses on the belt: every suitcase jumps, the nearest first. At the desk: one more goes on it.
void AIslandPilot::KofferPress(bool bDesk)
{
    Koffer& K=Thuiswerk->Koffers.K;
    if(bDesk) { K.Order(); Sounds.Play(ESound::ding,.5,0.,1.35); Sounds.Play(ESound::magic_sparkle,.3,0.,1.2); }
    else { K.Press(Game.ridden); Sounds.Play(ESound::boing,.35,0.,1.25); }
    if(HomeOthers.Num() && HomeTold.Num()<16) { const Pose& P=Game.Player(); HomeTold.Add({FName(TEXT("speel")),7u|(bDesk?16u:0u),FVector(P.x,P.y,P.z),float(bDesk?0.:Game.ridden),0.f}); }
}

void AIslandPilot::KofferHeard(const FTouch& What)
{
    Koffer& K=Thuiswerk->Koffers.K; const double Loud=FMath::Clamp(1.2-FVector::Dist(What.At,Camera->GetComponentLocation()*.01)/45.,0.,1.);
    if(What.Seed>>4&1u) { K.Order(); if(Loud>0.) Sounds.Play(ESound::ding,.4*Loud,0.,1.35); }
    else { K.Press(FMath::Clamp(double(What.A),0.,Koffer::Long())); if(Loud>0.) Sounds.Play(ESound::boing,.3*Loud,0.,1.2); }
}

void AIslandPilot::AnimateKoffer(double Dt)
{
    using namespace IslandKofferShow;
    auto& T=Thuiswerk->Koffers; Koffer& K=T.K;
    if(!T.bBuilt || Dt<=0.) return;
    auto& Luck=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01-Ship;
    const bool bRides=Game.riding>=0 && !FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"koffers");
    const bool bNear=bRides || (Eye.X>-30. && Eye.X<130. && Eye.Y>-90. && Eye.Y<80. && Eye.Z<60.);
    if(bNear!=T.bSeen) { T.bSeen=bNear; for(auto* Row:T.Rows) if(Row) Row->SetVisibility(bNear); }
    if(!bNear) { T.bRode=bRides; return; }
    // ---- Who is on it.
    std::vector<std::array<double,4>> Others;
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) Others.push_back({double(1+Mate.Who%80),Mate.At.X-Ship.X,Mate.At.Y-Ship.Y,Mate.At.Z});
    if(Game.pet.Visible()) { const Pose D=Game.pet.World(Game); Others.push_back({double(Koffer::Dog),D.x-Ship.X,D.y-Ship.Y,D.z}); }
    K.Friends(Others);
    K.Around(Game,Dt);
    if(Game.belled!=T.Belled) { if(bRides) KofferPress(false); T.Belled=Game.belled; }
    if(bRides!=T.bRode) {
        T.bRode=bRides;
        if(bRides) { Sounds.Play(Klank(TEXT("band_start"),ESound::ding),.45,0.,.8); Sounds.Play(ESound::kids_yay,.35,0.,1.1); }
        else if(Game.fleet[Foot].z>8.) { Sounds.Play(ESound::pop,.5,0.,.7); Sounds.Play(ESound::chime_win,.4); Toon(EToon::Glitter,FVector(Game.fleet[Foot].x,Game.fleet[Foot].y,Game.fleet[Foot].z+.6),1.); }
    }
    const auto Where=[&](double S,double Up) { const auto Q=Koffer::At(S); return Ship+FVector(Q.x,Q.y,Q.z+Up); };
    for(const auto& E:K.events) {
        const FVector At=Where(E.s,.35); const double Far=FVector::Dist(At-Ship,Eye), Loud=E.who==0?1.:FMath::Clamp(1.1-Far/28.,0.,1.); const FLinearColor C=Tints[FMath::Clamp(E.kind,0,Koffer::Kinds-1)];
        const auto Hear=[&](ESound Which,double Gain,double Rate) { if(Loud*Gain>.015) Sounds.Play(Which,Gain*Loud,0.,Rate); };
        switch(E.what) {
        case Koffer::Event::Pop: Hear(ESound::pop,.28,.8+.1*E.kind); Effects.Emit(At,FVector(0.,0.,1.),FLinearColor::White,EIslandMask::Halo,.35,.45,.6,0.); break;
        case Koffer::Event::Gone: Hear(ESound::pop,.22,1.2); for(int i=0;i<6;i++) Effects.Emit(At,FVector(Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-1.f,1.f),Luck.FRandRange(.6f,1.8f)),C,EIslandMask::Core,.8,.05,.0,3.); break;
        case Koffer::Event::Hop: Hear(ESound::boing,.10,.95+.12*E.kind); break;
        case Koffer::Event::Scanned:
            Hear(Klank(TEXT("rontgen"),ESound::radio_beep),.45,E.who==Koffer::Dog?1.6:1.1); Hear(ESound::magic_sparkle,.35,1.3);
            if(E.who==0) { Hear(ESound::camera_flash,.25,1.); T.Laugh=.7; }
            T.Beam=1.; break;
        case Koffer::Event::Stamped: {
            Hear(Klank(TEXT("stempel"),ESound::metal_clank),E.who<0?.16:.42,E.who<0?.7:.62); if(E.who>=0) Hear(E.who==Koffer::Dog?ESound::dog_bark:ESound::boing,.35,.9);
            const FVector Hit=Where(E.s,E.who<0?.45:1.);
            for(int i=0;i<(E.who<0?5:16);i++) { const double A=i*2.*PI/(E.who<0?5:16); Effects.Emit(Hit,FVector(FMath::Cos(A)*2.,FMath::Sin(A)*2.,1.+Luck.FRand()),i%2?FLinearColor(1.f,.72f,.1f,1.f):FLinearColor(1.f,.25f,.25f,1.f),EIslandMask::Core,.8,.055,.0,3.5); }
            if(E.who==0) { Toon(EToon::Glitter,Hit,.8); AlbumAsk(TEXT("koffers"),HomeOthers.Num()?0:-1,-1,1.2); }
            break; }
        case Koffer::Event::Together: for(double Up:{1.,1.2599,1.4983}) Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),.3,0.,Up); Sounds.Play(ESound::kids_yay,.45); Lore.Confetti=FMath::Max(Lore.Confetti,.9); break;
        }
    }
    if(T.Laugh>0. && (T.Laugh-=Dt)<=0.) Sounds.Play(ESound::dino_hiccup,.25,0.,1.7);
    // ---- The hum of the belt and its rollers, higher as it goes faster.
    if(K.pace>.3 && bRides) { Sounds.Hold(ESound::lift_hum,.22,.8+.10*K.pace); if((T.NextTick-=Dt*K.pace)<=0.) { T.NextTick=1.5; Sounds.Play(ESound::coaster_clack,.07,0.,1.3); } }
    // ---- The suitcases.
    int Used[Koffer::Kinds]{};
    for(const auto& B:K.bags) if(B.kind>=0 && B.kind<Koffer::Kinds) {
        auto* Row=T.Rows[B.kind]; if(!Row || Used[B.kind]>=Row->GetInstanceCount()) continue;
        const auto Q=Koffer::At(B.s); const double In=FMath::Min(1.,B.age/.35), Grow=B.age<.5?In*(1.+.25*FMath::Sin(In*PI)):1., Size=FMath::Max(.001,Grow*(1.-FMath::Clamp(B.going,0.,1.)));
        const FRotator Turn(FMath::RadiansToDegrees(Q.pitch),FMath::RadiansToDegrees(Q.yaw)+7.*FMath::Sin(B.kind*2.3),0.); const FQuat Spin(FVector(0.,1.,0.),B.turn);
        // It turns over about its own middle.
        const FVector Middle(0.,0.,.25), Foot0=Ship+FVector(Q.x,Q.y,Q.z-.055+B.up); const FQuat Whole=Turn.Quaternion()*Spin; const FVector At=Foot0+Turn.Quaternion().RotateVector(Middle)-Whole.RotateVector(Middle);
        Row->UpdateInstanceTransform(Used[B.kind]++,FTransform(Whole,At*100.,FVector(Size)),false,false,false);
    }
    for(int k=0;k<Koffer::Kinds;k++) if(auto* Row=T.Rows[k]) {
        for(int i=Used[k];i<T.Used[k];i++) Row->UpdateInstanceTransform(i,FTransform(FQuat::Identity,(Ship+FVector(60.2,-23.,4.))*100.,FVector(.0005)),false,false,false);
        T.Used[k]=Used[k]; Row->MarkRenderInstancesDirty();
    }
    // ---- Both screens show the same; a new picture jumps in, a scan line runs over the light.
    const int Shows=FMath::Clamp(int(K.picture),0,6);
    if(Shows!=T.Shown) { T.Shown=Shows; for(auto* Glass:T.Screens) if(Glass && T.Pictures[Shows].IsValid()) Glass->SetStaticMesh(T.Pictures[Shows].Get()); }
    const double Wide=K.shown<.22?1.-.35*FMath::Square(1.-K.shown/.22):1.;
    if(FMath::Abs(Wide-T.Wide)>.002) { T.Wide=Wide; for(auto* Glass:T.Screens) if(Glass) Glass->SetRelativeScale3D(FVector(1.,Wide,Wide)); }
    T.Beam=FMath::Max(0.,T.Beam-Dt/.8);
    if(T.Light) { const bool bOn=T.Beam>0.; if(bOn!=T.Light->IsVisible()) T.Light->SetVisibility(bOn); if(bOn) T.Light->SetIntensity(float(420.*T.Beam*T.Beam)); }
    // ---- The stamp.
    if(T.Stamp) { const double Up=Koffer::At(Koffer::Gate()).z+K.Head(); if(FMath::Abs(Up-T.StampAt)>.001) { T.StampAt=Up; FVector At=T.Stamp->GetRelativeLocation(); At.Z=Up*100.; T.Stamp->SetRelativeLocation(At); } }
}
