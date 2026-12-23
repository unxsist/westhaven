// The pool deck of his ship as he sees and hears it: the climbing wall, the wave, the chessmen that come alive, the basket and the red button between the
// funnels. The rules are in IslandDek.cpp, the models in Tools/ship/sport.py. Everything counts in the ship's own places (FDekView).
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace IslandDekShow
{
    const FVector Ship(LinerX,LinerY,0.);
    const FLinearColor Rainbow[6]={{.95f,.06f,.05f,1.f},{1.f,.35f,.02f,1.f},{1.f,.75f,.05f,1.f},{.12f,.65f,.12f,1.f},{.05f,.32f,.9f,1.f},{.42f,.12f,.75f,1.f}};
    constexpr double Notes[4]={.84,1.06,1.26,1.68};                 // do mi sol do
}

// What he does there, or a friend: `Who` below zero is he himself.
bool AIslandPilot::DekDo(const FName& Id,const FVector& At,double Yaw,int Who)
{
    using namespace IslandDekShow;
    FThuis& T=*Thuiswerk;
    const auto Is=[&](const TCHAR* Name) { return Id==FName(Name); };
    const double Soft=Who<0?1.:FMath::Clamp(1.15-FVector::Dist(At,Camera->GetComponentLocation()*.01)/34.,0.,1.);
    FVector From=At; double Looks=Yaw;
    if(Who>=0) for(const FOther& Mate:HomeOthers) if(Mate.Who==Who) { From=Mate.At; Looks=Mate.Yaw; }
    if(Is(TEXT("klimmuur"))) { Sounds.Play(ESound::whoosh,.3*Soft,0.,1.3); return true; }
    if(Is(TEXT("surfen"))) { Sounds.Play(ESound::splash_small,.6*Soft); Sounds.Play(ESound::kids_yay,.3*Soft); return true; }
    if(Is(TEXT("schaken"))) { if(Who>=0) Game.dek.Party(From.X-LinerX,From.Y-LinerY); Sounds.Play(ESound::magic_sparkle,.5*Soft); Sounds.Play(ESound::ding,.4*Soft,0.,1.3); return true; }
    if(Is(TEXT("sportveld"))) { if(Who>=0) Game.dek.Throw(From.X-LinerX,From.Y-LinerY,From.Z,Looks); Sounds.Play(ESound::whoosh,.25*Soft,0.,1.6); return true; }
    if(Is(TEXT("feestknop"))) {
        if(T.Feest<=0.) { T.Feest=8.; T.FeestNote=0; T.NextRainbow=0.; if(Who<0) { Wreck.Jolt=FMath::Max(Wreck.Jolt,.08); AlbumAsk(TEXT("schip"),-1,-1,2.6); } }
        Sounds.Play(ESound::pop,.6*Soft,0.,.7);
        return true;
    }
    return false;
}

void AIslandPilot::AnimateDek(double Dt)
{
    using namespace IslandDekShow;
    FThuis& T=*Thuiswerk;
    DekGame& D=Game.dek;
    auto& Luck=Effects.Random;
    const double Now=Game.time;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01-Ship, Me=FVector(P.x,P.y,P.z)-Ship;
    const bool bNear=FMath::Abs(Eye.X)<130. && Eye.Y>-90. && Eye.Y<270. && Eye.Z>20.;
    if(bNear!=T.bDekSeen) {
        T.bDekSeen=bNear;
        for(auto* Row:T.Men) if(Row) Row->SetVisibility(bNear);
        if(T.Hoops) T.Hoops->SetVisibility(bNear);
        T.bMenPlaced=false;
    }
    // ---- Friends and his dog walk through the chessmen as well.
    D.pushes.clear();
    const auto Walks=[&](const FVector& World,int Key,double Wide) {
        const FVector At=World-Ship, Step=(At-T.DekWas[Key])/FMath::Max(Dt,.001); T.DekWas[Key]=At;
        if(FMath::Abs(At.X-DekGame::ChessX)<5. && FMath::Abs(At.Y-DekGame::ChessY)<5. && Step.Size2D()<14.) D.pushes.push_back({At.X,At.Y,At.Z,Step.X,Step.Y,Wide});
    };
    const Pose Dog=Game.pet.World(Game); if(Game.aboard || !bVaart) Walks(FVector(Dog.x,Dog.y,Dog.z),0,.22);
    for(int i=0;i<HomeOthers.Num() && i<8;i++) if(HomeOthers[i].bFoot) Walks(HomeOthers[i].At,1+i,.30);
    if(!bNear) { T.DekSounds[0]=D.clacks; T.DekSounds[1]=D.jumps; T.DekSounds[2]=D.scored; T.DekSounds[3]=D.rims; T.DekSounds[4]=D.rang; T.DekSounds[5]=D.splashes; T.DekSounds[6]=D.launches; T.DekSounds[7]=D.tricks; T.DekSounds[8]=D.kicks; }
    const auto Heard=[&](int Which,int Count) { const bool bNew=T.DekSounds[Which]!=Count; T.DekSounds[Which]=Count; return bNew && Dt>0.; };
    const auto Loud=[&](const FVector& At,double Far) { return FMath::Clamp(1.1-FVector::Dist(At,Eye)/Far,0.,1.); };

    // ---- The chessmen.
    if(bNear && D.set && (D.chessBusy || !T.bMenPlaced)) {
        T.bMenPlaced=!D.chessBusy;
        TArray<FTransform> Rows[12];
        for(const DekGame::Man& M:D.men) {
            // It falls over the edge of its foot, and turns in the air about its middle.
            const double Half=DekGame::Tall(M.kind)*.5, Edge=.15;
            const FVector Way(FMath::Cos(M.way),FMath::Sin(M.way),0.), Axis(-Way.Y,Way.X,0.);
            const FQuat Tip(Axis,M.tilt), Stance(FVector::UpVector,M.turn+M.spin);
            const FVector Foot(M.x+M.dx,M.y+M.dy,DekGame::Deck+.014+M.up);
            const FVector Hinge=Foot+Way*Edge;
            FVector At=Hinge+Tip.RotateVector(-Way*Edge);
            if(M.up>0.) At=Foot+FVector(0.,0.,Half)-Tip.RotateVector(FVector(0.,0.,Half));
            Rows[M.kind+(M.black?6:0)].Add(FTransform(Tip*Stance,(Ship+At)*100.));
        }
        for(int k=0;k<12;k++) if(k<T.Men.Num() && T.Men[k]) T.Men[k]->BatchUpdateInstancesTransforms(0,Rows[k],false,true,false);
    }
    const FVector Board(DekGame::ChessX,DekGame::ChessY,DekGame::Deck);
    if(Heard(0,D.clacks) && Now>T.NextClack) { T.NextClack=Now+.045; Sounds.Play(ESound::bumper_bonk,Loud(Board,26.)*FMath::Clamp(.10+D.clacked*.05,.08,.32),0.,Luck.FRandRange(1.7f,2.4f)); }
    if(Heard(1,D.jumps) && Now>T.NextHop) { T.NextHop=Now+.06; Sounds.Play(ESound::boing,Loud(Board,26.)*.14,0.,Luck.FRandRange(1.5f,2.3f)); }
    if(D.parties!=T.Parties) {
        T.Parties=D.parties;
        if(bNear && Dt>0.) for(int i=0;i<40;i++) Effects.Emit(Ship+Board+FVector(Luck.FRandRange(-2.f,2.f),Luck.FRandRange(-2.f,2.f),Luck.FRandRange(.3f,1.1f)),FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),Luck.FRandRange(.6f,2.2f)),Rainbow[i%6],EIslandMask::Halo,1.1,.09,0.,.8);
    }

    // ---- The basket.
    if(T.Hoops && bNear) {
        TArray<FTransform> Fly;
        for(const DekGame::Shot& S:D.shots) {
            const double Fades=S.t<0.?0.:FMath::Clamp((S.time+6.-S.t)*2.,0.,1.);
            Fly.Add(FTransform(FQuat(FVector(0.,1.,0.),S.t*5.),(Ship+FVector(S.bx,S.by,S.t<0.?DekGame::Deck-3.:S.bz))*100.,FVector(FMath::Max(.001,Fades))));
        }
        T.Hoops->BatchUpdateInstancesTransforms(0,Fly,false,true,false);
    }
    const FVector Court(0.,114.,DekGame::Deck+2.);
    if(Heard(3,D.rims)) Sounds.Play(ESound::metal_clank,.3*Loud(Court,45.),0.,1.7);
    if(Heard(2,D.scored)) {
        Sounds.Play(ESound::kids_yay,.45*Loud(Court,45.)); Sounds.Play(ESound::chime_win,.4*Loud(Court,45.),0.,1.+.12*(D.scored%5));
        int Side=1; for(const DekGame::Shot& S:D.shots) if(S.in && S.t<S.time+1.6) Side=S.side;
        for(int i=0;i<30;i++) Effects.Emit(Ship+FVector(Side*DekGame::HoopX,DekGame::HoopY,DekGame::HoopZ-.2),FVector(Luck.FRandRange(-1.6f,1.6f),Luck.FRandRange(-1.6f,1.6f),Luck.FRandRange(.5f,3.f)),Rainbow[i%6],EIslandMask::Paper,1.8,.07,.4,3.);
        if(FVector::Dist(Me,Court)<16.) Cast2.Cheer=1.6;
    }

    // ---- The wall: a bell for every rope, and after all four of them a rocket from the roof.
    if(Heard(4,D.rang) && D.bell>=0) {
        const FVector Bell(DekGame::Rope0+D.bell*DekGame::RopeStep,123.4,51.2);
        Sounds.Play(ESound::ship_bell,.7,0.,Notes[D.bell]); Sounds.Play(ESound::ding,.5,0.,Notes[D.bell]);
        for(int i=0;i<18;i++) Effects.Emit(Ship+Bell+FVector(0.,-.2,0.),FVector(Luck.FRandRange(-1.5f,1.5f),Luck.FRandRange(-1.8f,-.1f),Luck.FRandRange(-.4f,1.8f)),{1.f,.82f,.25f,1.f},EIslandMask::Halo,.9,.10,0.,1.6);
        if(D.rung==15 && T.AllBells<Now) {
            T.AllBells=Now+20.; Lore.Confetti=2.; Sounds.Play(ESound::crowd_cheer,.6); AlbumAsk(TEXT("schip"),-1,-1,.6);
            for(int i=0;i<4;i++) Heavens.Shells.Add({AanM(Ship+FVector(DekGame::Rope0+i*DekGame::RopeStep,128.,53.),true),Now+i*.3,52.+i*6.,uint32(1+Luck.RandRange(1,1<<28))});
        }
    }
    if(Heard(8,D.kicks)) Sounds.Play(ESound::whoosh,.35,0.,.95);
    if(D.does==DekGame::Climb && Dt>0. && FMath::FloorToInt(D.climbed/1.02)!=T.Grip) { T.Grip=FMath::FloorToInt(D.climbed/1.02); Sounds.Play(ESound::pop,.10,T.Grip%2?.2:-.2,Luck.FRandRange(.7f,.9f)); }

    // ---- The wave. A board under him, and one under every friend who stands on it.
    const auto OnWave=[&](const FVector& At,double& Foot) {
        const double U=At.X-DekGame::WaveX,W=At.Y-DekGame::WaveY;
        Foot=DekGame::Deck+DekGame::Wave(W)+.07;
        return FMath::Abs(U)<DekGame::WaveHalf+.5 && W>.6 && W<13.4 && At.Z>Foot-.35 && At.Z<Foot+4.2;
    };
    for(int k=0;k<T.Boards.Num();k++) if(auto* Plank=T.Boards[k]) {
        FVector At=FVector::ZeroVector; double Yaw=0., Roll=0., Turn=0., Tip=0.; bool bHere=false;
        if(k==0) { bHere=D.does==DekGame::Surf; At=Me; Yaw=P.yaw; Roll=Game.motion.lean; if(bHere && D.trick>0.) { const double S=FMath::SmoothStep(0.,1.,D.trick)*2.*PI*D.trickWay; if(D.trickKind==1) Tip=-FMath::Abs(S); else Turn=S*(D.trickKind==2?2.:1.); } }
        else if(HomeOthers.IsValidIndex(k-1)) { double Foot; At=HomeOthers[k-1].At-Ship; bHere=HomeOthers[k-1].bFoot && OnWave(At,Foot); Yaw=HomeOthers[k-1].Yaw; }
        if(bHere!=Plank->IsVisible()) Plank->SetVisibility(bHere);
        if(!bHere) continue;
        const double Slope=FMath::Atan(DekGame::Steep(At.Y-DekGame::WaveY));
        // Flat on the water, whichever way it points: the slope runs up to the south.
        const FQuat Lies=(k==0 && D.air>0.?FQuat::Identity:FQuat(FVector(1.,0.,0.),Slope))*FQuat(FVector::UpVector,Yaw+Turn+.5)*FQuat(FVector(0.,1.,0.),Tip)*FQuat(FVector(1.,0.,0.),Roll*.7);
        Plank->SetRelativeTransform(FTransform(Lies,(Ship+At-(Tip!=0.?Lies.RotateVector(FVector(0.,0.,.62))-FVector(0.,0.,.62):FVector::ZeroVector))*100.));
        // Water flies from its tail.
        if(Dt>0. && (k>0 || D.air<=0.)) {
            const double Pace=k?2.5:FMath::Sqrt(D.vu*D.vu+D.vw*D.vw);
            T.Wake+=Dt*(14.+Pace*9.);
            const FVector Tail=Lies.RotateVector(FVector(-.7,0.,.02));
            for(;T.Wake>=1.;T.Wake-=1.) Effects.Emit(Ship+At+Tail+FVector(Luck.FRandRange(-.12f,.12f),Luck.FRandRange(-.12f,.12f),0.),Tail.GetSafeNormal()*Luck.FRandRange(.6f,1.6f+float(Pace)*.35f)+FVector(k?0.:-D.vu*.2,.9,Luck.FRandRange(.5f,1.5f+float(Pace)*.28f)),{.93f,.98f,1.f,.85f},EIslandMask::Drop,.75,.055,0.,9.);
        }
    }
    if(D.does==DekGame::Surf) {
        const double Pace=FMath::Sqrt(D.vu*D.vu+D.vw*D.vw);
        Sounds.Hold(ESound::slide_water,D.air>0.?.12:.22+.05*FMath::Min(4.,Pace),1.05+.05*Pace);
    }
    if(Heard(5,D.splashes)) {
        const double Hard=FMath::Clamp(D.splashed/7.,.15,1.);
        Sounds.Play(ESound::splash_small,.25+.45*Hard,0.,1.15-.25*Hard);
        for(int i=0;i<int(14+30*Hard);i++) { const double A=Luck.FRand()*2.*PI; Effects.Emit(Ship+Me+FVector(FMath::Cos(A)*.4,FMath::Sin(A)*.4,.05),FVector(FMath::Cos(A)*Luck.FRandRange(.5f,2.6f),FMath::Sin(A)*Luck.FRandRange(.5f,2.6f),Luck.FRandRange(1.f,2.f+3.f*float(Hard))),{.93f,.98f,1.f,.9f},EIslandMask::Drop,1.,.07,0.,9.); }
    }
    if(Heard(6,D.launches)) Sounds.Play(ESound::whoosh,.35,0.,1.25);
    if(Heard(7,D.tricks) && D.tricks>0) {
        Sounds.Play(ESound::ding,.4,0.,1.+.09*(D.tricks%8));
        if(D.tricks%3==0) { Sounds.Play(ESound::kids_yay,.45); Lore.Confetti=FMath::Max(Lore.Confetti,.8); }
        if(D.tricks==3) AlbumAsk(TEXT("schip"),-1,-1,.2);
    }

    // ---- The red button: a rainbow out of the funnels, a tune on the horn, and rockets.
    if(T.Feest>0.) {
        const double Since=8.-T.Feest;
        T.Feest=FMath::Max(0.,T.Feest-Dt);
        static constexpr double Tune[8]={.5,.63,.75,1.,.75,.84,.94,1.};
        const double Hear=FMath::Clamp(1.2-FVector::Dist(FVector(0.,130.,56.),Eye)/420.,.12,1.);
        if(T.FeestNote<8 && Since>.15+.42*T.FeestNote) { Sounds.Play(ESound::horn_boat,.55*Hear,T.FeestNote%2?.25:-.25,Tune[T.FeestNote]*1.6); ++T.FeestNote; if(T.FeestNote==8) Sounds.Play(ESound::crowd_cheer,.7*Hear); }
        if(Now>T.NextRainbow || T.NextRainbow>Now+1.) {
            T.NextRainbow=Now+.05;
            const bool bWas=Effects.bDek; Effects.bDek=false;              // it stays hanging over the sea behind her
            const int Hue=int(Since*2.4)%6;
            for(int s:{-1,1}) for(int k=0;k<2;k++) Effects.Emit(AanM(Ship+FVector(s*4.6+Luck.FRandRange(-.5f,.5f),131.5+(k?1.6:-1.),67.4),bWas),FVector(Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-1.f,1.f)+1.2,Luck.FRandRange(7.f,11.f)),Rainbow[(Hue+(s>0?3:0)+k)%6],EIslandMask::Smoke,4.6,1.5,2.6,.6);
            Effects.bDek=bWas;
            for(int i=0;i<3;i++) Effects.Emit(Ship+FVector(Luck.FRandRange(-6.f,6.f),Luck.FRandRange(126.f,134.f),66.),FVector(Luck.FRandRange(-4.f,4.f),Luck.FRandRange(-6.f,4.f),Luck.FRandRange(1.f,5.f)),Rainbow[Luck.RandRange(0,5)],EIslandMask::Paper,6.,.13,.0,1.);
            if(FMath::Fmod(Since,1.)<.05) Heavens.Shells.Add({AanM(Ship+FVector(Luck.FRandRange(-20.f,20.f),Luck.FRandRange(60.f,160.f),46.),true),Now+.1,60.+Luck.FRandRange(0.f,40.f),uint32(1+Luck.RandRange(1,1<<28))});
        }
    }
}
