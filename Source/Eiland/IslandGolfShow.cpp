// Mini golf as he sees it: the ball, the club, a row of dots that shows where the ball will go, and a fountain out of the hole. The rules are in IslandGolf.cpp.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

void AIslandPilot::AnimateGolf(double Dt)
{
    FThuis& T=*Thuiswerk;
    Golf& G=Game.golf;
    auto& Luck=Effects.Random;
    static const FLinearColor Party[6]={{.95f,.06f,.05f,1.f},{1.f,.35f,.02f,1.f},{1.f,.75f,.05f,1.f},{.12f,.65f,.12f,1.f},{.05f,.32f,.9f,1.f},{.42f,.12f,.75f,1.f}};
    // A hit goes to the others at once: there the same ball rolls the same way.
    if(!G.told) { G.told=true; if(HomeTold.Num()<16) HomeTold.Add({FName(TEXT("golf")),uint32(G.tell.course)|uint32(G.tell.hole)<<4,FVector(G.tell.x,G.tell.y,0.),float(G.tell.vx),float(G.tell.vy)}); }
    bool bAny=G.state!=Golf::Off;
    for(const auto& Ball:G.others) bAny|=Ball.on;
    if(!bAny && !T.bGolf) return;
    T.bGolf=bAny;
    // Everything in the world as it is, also when his ship is under way.
    const auto Place=[&](const Golf::Ball& Ball,double Up) { return FVector(Golf::BaseX(Ball.course)+Ball.x,Golf::BaseY(Ball.course)+Ball.y,Golf::Floor(Ball.course)+Up); };
    const FTransform Away(FQuat::Identity,FVector(0.,0.,-200000.),FVector(.001));
    if(T.Golfballs) {
        TArray<FTransform> Balls;
        for(int i=0;i<=int(G.others.size());i++) {
            const Golf::Ball& Ball=i?G.others[size_t(i-1)]:G.ball;
            if(!Ball.on || (!i && G.state==Golf::Off)) { Balls.Add(Away); continue; }
            // Into the hole, and up again on the fountain.
            const double S=Ball.sunk, Up=S<0.?Golf::Radius:S<.25?Golf::Radius-.5*S:FMath::Max(-.07,-.07+4.4*(S-.45)-4.9*FMath::Square(FMath::Max(0.,S-.45)));
            Balls.Add(Aan(FTransform(FQuat(FVector(-Ball.vy,Ball.vx,0.).GetSafeNormal(1.e-6,FVector(0.,1.,0.)),Ball.t*FMath::Min(26.,FMath::Sqrt(Ball.vx*Ball.vx+Ball.vy*Ball.vy)/Golf::Radius)),Place(Ball,FMath::Max(-.07,Up))*100.),Ball.course==1));
        }
        T.Golfballs->BatchUpdateInstancesTransforms(0,Balls,true,true,false);
    }
    const bool bAims=G.state==Golf::Aim || G.state==Golf::Hit, bClub=G.state!=Golf::Off && G.there;
    if(T.Club) {
        if(T.Club->IsVisible()!=bClub) T.Club->SetVisibility(bClub);
        if(bClub) {
            const Pose& P=Game.Player();
            const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Right(-FMath::Sin(P.yaw),FMath::Cos(P.yaw),0.);
            const FVector Hands=FVector(P.x,P.y,Golf::Floor(G.course)+.80)+Ahead*.34+Right*.16;
            const FVector Down=(Ahead*(.24*FMath::Cos(G.swing)+.80*FMath::Sin(G.swing))-Right*(.16*FMath::Cos(G.swing))-FVector(0.,0.,FMath::Max(.12,.77*FMath::Cos(G.swing)))).GetSafeNormal();
            T.Club->SetWorldTransform(Aan(FTransform(FRotationMatrix::MakeFromZX(-Down,Ahead).ToQuat(),Hands*100.),G.course==1));
        }
    }
    if(T.Dots) {
        TArray<FTransform> Dots; Dots.Init(Away,12);
        if(bAims && G.there) {
            Golf::Ball Try=G.ball; const double Way=G.Aimed(), Pace=1.25+4.5*(G.charging?G.power:.0);
            Try.vx=Pace*FMath::Cos(Way); Try.vy=Pace*FMath::Sin(Way);
            const double Gap=.22+.22*(G.charging?G.power:0.);
            double Run=0., Next=.2; int n=0; FVector2D Was(Try.x,Try.y);
            for(int i=0;i<420 && n<12;i++) {
                const bool Moves=Golf::Roll(Try,1./90.);
                Run+=FVector2D::Distance(Was,FVector2D(Try.x,Try.y)); Was=FVector2D(Try.x,Try.y);
                if(Run>=Next || Try.sunk>=0. || !Moves) {
                    const bool Last=Try.sunk>=0.;
                    const double Size=(Last?2.1:1.-.045*n)*(1.+.12*FMath::Sin(Game.time*9.-n*.8));
                    Dots[n++]=Aan(FTransform(FQuat::Identity,Place(Try,.012)*100.,FVector(Size,Size,1.)),G.course==1);
                    Next=Run+Gap;
                }
                if(!Moves || Try.sunk>=0.) break;
            }
        }
        T.Dots->BatchUpdateInstancesTransforms(0,Dots,true,true,false);
    }
    // ---- What he hears.
    const auto New=[&](int Which,int Count) { const bool b=T.GolfHeard[Which]!=Count; T.GolfHeard[Which]=Count; return b && Dt>0.; };
    FDekView Deck(*this,G.course==1);
    if(G.charging && Dt>0. && int(G.power*8.)!=T.GolfTick) { T.GolfTick=int(G.power*8.); Sounds.Play(ESound::ding,.10,0.,.8+.9*G.power); }
    if(New(0,G.hits)) { Sounds.Play(ESound::bumper_bonk,.25+.3*G.hard,0.,2.3-.5*G.hard); Sounds.Play(ESound::whoosh,.15+.2*G.hard,0.,1.6); }
    if(New(1,G.walls)) Sounds.Play(ESound::bumper_bonk,.18,0.,1.9);
    const bool bAce=New(3,G.aces);
    if(New(2,G.sinks)) {
        FVector Hole=Place(G.ball,0.); for(const auto& Ball:G.others) if(Ball.on && Ball.sunk>=0. && Ball.sunk<.2) Hole=Place(Ball,0.);
        const double Soft=FMath::Clamp(1.2-FVector::Dist(Hole,Camera->GetComponentLocation()*.01)/30.,0.,1.);
        Sounds.Play(ESound::pop,.6*Soft,0.,.65); Sounds.Play(ESound::chime_win,.5*Soft,0.,1.+.08*G.hole); Sounds.Play(ESound::kids_yay,.35*Soft);
        for(int i=0;i<44;i++) Effects.Emit(Hole+FVector(0.,0.,.05),FVector(Luck.FRandRange(-.9f,.9f),Luck.FRandRange(-.9f,.9f),Luck.FRandRange(2.2f,5.2f)),Party[i%6],i%3?EIslandMask::Paper:EIslandMask::Halo,2.,.07,.3,4.5);
        if(G.state==Golf::Sunk) { Cast2.Cheer=1.8; if(G.strokes==1) AlbumAsk(TEXT("golf"),-1,-1,.5); }
        if(bAce) { Lore.Confetti=1.6; Sounds.Play(ESound::fanfare_hero,.4*Soft); for(int i=0;i<3;i++) Heavens.Shells.Add({AanM(Hole+FVector((i-1)*3.,4.,1.),G.course==1),Game.time+.2+i*.3,38.+i*8.,uint32(1+Luck.RandRange(1,1<<28))}); }
    }
    if(New(4,G.rounds)) { Sounds.Play(ESound::crowd_cheer,.5); Lore.Confetti=2.2; Voice.Say(TEXT("huis_golf"),8.,1.); }
}
