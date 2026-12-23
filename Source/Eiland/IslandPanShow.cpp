// Pancakes as he sees and hears them: the pan in his fist, what flies, what sticks to the ceiling, the stack with syrup, and the pans of his friends.
// The rules are in IslandPan.cpp, the models in Tools/house/pannen.py, how he holds it in IslandGrijp.inl. Drawn after he himself is drawn.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandPanShow
{
    constexpr int Tones[]={0,2,4,5,7,9,11,12,14,16,17,19,21,23,24};
    double Tone(int Step) { return FMath::Pow(2.,(Tones[FMath::Clamp(Step,0,14)]-7)/12.); }
    constexpr double Reach=.34;                                    // from his fist to the middle of the pan
}

// What a friend tells: 1 = he has a pan, how many lie in it, and whether he throws just now; 2 = one is on its way, to whoever stands where it comes down; 3 = how high the stack is;
// 4 = one lies on my head; 5 = I caught yours.
void AIslandPilot::PanHeard(int Who,const FTouch& What)
{
    using namespace IslandPanShow;
    auto& T=Thuiswerk->Cook; Pan& K=Game.pan; const int Kind=int(What.Seed&15u);
    if(Kind==3) { K.Stacked(int(What.A)); return; }
    if(Kind==2) {
        const double A=What.A,B=What.B,C=What.C; if(!(FMath::Abs(A)<15. && FMath::Abs(B)<15. && C>.5 && C<15.)) return;
        Pan::Cake Cake; Cake.x=What.At.X; Cake.y=What.At.Y; Cake.z=What.At.Z; Cake.vx=A; Cake.vy=B; Cake.vz=C; Cake.load=int(What.Seed>>4&7u); Cake.sides=int(What.Seed>>7&3u);
        const double Took=2.*C/Pan::Pull; const Pose& P=Game.Player(); const FVector There(Cake.x+A*Took,Cake.y+B*Took,Cake.z-Pan::High);
        const bool bMine=Game.active==Foot && FVector::Dist2D(There,FVector(P.x,P.y,P.z))<1.7 && FMath::Abs(There.Z-P.z)<2.6;
        K.Gift(Cake,bMine);
        const double Soft=FMath::Clamp(1.15-FVector::Dist(What.At,EyeIn(false))/22.,0.,1.); if(Soft>0.) { Sounds.Play(ESound::whoosh,.30*Soft,0.,1.7); if(bMine) Sounds.Play(ESound::boing,.25,0.,1.7); }
        return;
    }
    FThuis::FCook::FMate* Seat=nullptr;
    for(auto& M:T.Mates) if(M.Who==Who) Seat=&M;
    if(!Seat) for(auto& M:T.Mates) if(M.Who<0 || Game.time-M.Heard>9. || M.Heard>Game.time) { Seat=&M; break; }
    if(!Seat) return;
    Seat->Who=Who; Seat->Heard=Game.time; if(Kind==1) { Seat->bHolds=What.Seed>>4&1u; Seat->Load=int(What.Seed>>6&7u); Seat->Sides=int(What.Seed>>9&3u); }
    if(Kind==4 || Kind==5) {
        const double Soft=FMath::Clamp(1.25-FVector::Dist(What.At,EyeIn(false))/22.,0.,1.); if(Soft<=0.) return;
        if(Kind==4) { Seat->OnHead=Game.time; Sounds.Play(ESound::boing,.45*Soft,0.,1.25); Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.7*Soft,0.,1.15); Toon(EToon::Pof,What.At+FVector(0.,0.,1.35),.25); AlbumAsk(TEXT("taart"),0,-1,.25); }
        else { Sounds.Play(ESound::ding,.4*Soft,0.,Tone(7)); Sounds.Play(ESound::kids_yay,.35*Soft,0.,1.2); Toon(EToon::Glitter,What.At+FVector(0.,0.,1.),.6); }
        return;
    }
    if(What.Seed>>5&1u) { Seat->Threw=Game.time; Seat->Up=FMath::Clamp(double(What.A),0.,12.); Seat->Load=FMath::Max(1,Seat->Load); }
}

void AIslandPilot::AnimatePan(double Dt)
{
    using namespace IslandPanShow;
    if(!Thuiswerk || !Thuiswerk->Cook.Cakes || !Thuiswerk->Cook.Pans) return;
    auto& T=Thuiswerk->Cook; Pan& K=Game.pan; const double Now=Game.time;
    const Pose& P=Game.Player(); const FVector Me(P.x,P.y,P.z), Way(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Hob(HomeX+Pan::HobX,HomeY+Pan::HobY,HomeZ+Pan::HobZ), Plate(HomeX+Pan::PlateX,HomeY+Pan::PlateY,HomeZ+Pan::PlateZ);
    const FVector Eye=EyeIn(false); const bool bNear=FVector::Dist(Eye,Hob)<60.;
    // For the films (koek= in a list of pictures): he has the pan already; koek=7: six on the stack as well; koekrij=8: so many caught in a row already.
    const double Told=bTest?IslandTune(TEXT("koek"),0.):0.;
    if(Told<.5) T.bGave=false; else if(!T.bGave && Dt>0.) { T.bGave=true; if(!K.holds) K.Begin(Game,"pannenkoek"); K.stack=FMath::Clamp(int(Told)-1,0,Pan::Full-1); K.row=int(IslandTune(TEXT("koekrij"),0.)); }
    // ---- Whom he can throw it to: the one before him who is nearest.
    K.mate.here=false; double Best=9.;
    if(K.holds) for(const FOther& Mate:HomeOthers) if(Mate.bFoot) {
        const FVector To=Mate.At-Me; const double D=To.Size2D(); if(D<1.2 || D>Best || FVector::DotProduct(To.GetSafeNormal2D(),Way)<.8) continue;
        Best=D; K.mate.here=true; K.mate.x=Mate.At.X; K.mate.y=Mate.At.Y; K.mate.z=Mate.At.Z;
    }
    if(!bNear && !K.holds) { if(T.bSeen || Dt==0.) { T.bSeen=false; for(auto* One:{T.Cakes,T.Pans}) One->SetVisibility(false); for(auto* One:{T.Dish,T.Top}) if(One) One->SetVisibility(false); } T.bKnown=false; return; }
    if(!T.bSeen) { T.bSeen=true; for(auto* One:{T.Cakes,T.Pans}) One->SetVisibility(true); if(T.Dish) T.Dish->SetVisibility(true); }
    // ---- The pan as it is in his hand.
    TArray<FTransform> Pans, Cakes; FTransform Mine; bool bPan=false;
    // A cook wears a hat for it: on his head as it is drawn, and gone when he himself is not drawn.
    FVector Top; FQuat Skull; const bool bCrown=!bDress && HeroCrown(Top,Skull);
    if(T.Hat) {
        const bool bHat=K.holds && bCrown && Game.active==Foot && Cast2.Hero.Body[0] && Cast2.Hero.Body[0]->IsVisible();
        T.Worn=bHat?FMath::Min(9.,T.Worn+Dt):0.; if(bHat!=T.Hat->IsVisible()) T.Hat->SetVisibility(bHat);
        if(bHat) { const double In=T.Worn<.45?1.+.35*FMath::Exp(-T.Worn*9.)*FMath::Sin(T.Worn*26.)-FMath::Exp(-T.Worn*22.):1., Jig=K.plop<.4?.10*FMath::Exp(-K.plop*8.)*FMath::Sin(K.plop*28.):0.; T.Hat->SetRelativeTransform(FTransform(Skull,Top,FVector(1.-.5*Jig,1.-.5*Jig,1.+Jig)*In*HeroTall)); }
    }
    const FVector True=Me+Way*Pan::Out+FVector(0.,0.,Pan::High);
    const auto Lying=[&](const FTransform& In,int Load,int Sides,double Hop) {      // what lies in a pan
        for(int i=0;i<Load;i++) { const bool bFace=(Sides+i)%2==0; const double Z=.002+i*Pan::Thick+(bFace?0.:.019)+Hop*(1.+.5*i);
            Cakes.Add(FTransform(FQuat(FVector::ForwardVector,bFace?0.:PI)*FQuat(FVector::UpVector,i*1.3),FVector(Reach,0.,Z)*100.)*In); } };
    if(K.holds && Game.active==Foot && !bDress) {
        FVector Hand,Axis; const FVector Right(-Way.Y,Way.X,0.);
        if(HeroGrip(Hand,Axis)) { bPan=true; const FVector Along=Axis.GetSafeNormal(); Mine=FTransform(FRotationMatrix::MakeFromXY(Along,FVector::UpVector^Along).ToQuat(),Hand,FVector(HeroTall)); }
        else { bPan=true; Mine=FTransform(FRotationMatrix::MakeFromXZ(Way,FVector::UpVector).ToQuat(),(True-Way*Reach)*100.,FVector(HeroTall)); }
        Pans.Add(Mine);
        const FVector Mid=Mine.TransformPosition(FVector(Reach,0.,0.)*100.);
        // What he caught slides to the middle of it, with a little hop.
        if(K.catches!=T.Catches && T.bKnown) T.Slip=Mine.InverseTransformPosition(FVector(K.atX,K.atY,K.atZ)*100.)-FVector(Reach,0.,0.)*100.;
        T.Slip*=FMath::Exp(-Dt*16.); if(T.Slip.Size()>60.) T.Slip=FVector::ZeroVector;
        const double Hop=K.plop<.32?.035*FMath::Abs(FMath::Sin(K.plop*PI/.16))*FMath::Exp(-K.plop*7.):0., Grown=K.plop<.4 && K.sides==0 && K.load==1?FMath::SmoothStep(-.05,.34,K.plop):1.;
        const int First=Cakes.Num(); Lying(Mine,K.load,K.sides,Hop);
        for(int i=First;i<Cakes.Num();i++) { Cakes[i].AddToTranslation(Mine.TransformVector(FVector(T.Slip.X,T.Slip.Y,FMath::Max(0.,T.Slip.Z)))); Cakes[i].SetScale3D(Cakes[i].GetScale3D()*Grown); }
        // It smells good: a little steam.
        if(Dt>0. && K.load>0 && Now>T.NextSteam) { T.NextSteam=Now+.22; Effects.Emit(Mid*.01+FVector(0.,0.,.06),FVector(0.,0.,.32),{1.f,.98f,.95f,.16f},EIslandMask::Smoke,1.1,.05,.12,-.05); }
        if(Dt>0. && K.load>0 && (Now>T.NextSizzle || T.NextSizzle>Now+9.)) { T.NextSizzle=Now+Effects.Random.FRandRange(1.6f,3.2f); Sounds.Play(ESound::sissen,.07,0.,Effects.Random.FRandRange(1.1f,1.35f)); }
    }
    if(!K.holds) Pans.Add(FTransform(FQuat(FVector::UpVector,PI*.5),(Hob-FVector(0.,Reach,0.))*100.));
    // ---- What flies, sticks and lies about.
    for(const Pan::Cake& C:K.cakes) if(C.is!=Pan::Is::Off) {
        FVector At(C.x,C.y,C.z); const FVector Over(-FMath::Sin(C.yaw),FMath::Cos(C.yaw),0.);
        if(bPan && !C.gift && (C.is==Pan::Is::Air || C.is==Pan::Is::Plate) && C.t<.16) At=FMath::Lerp(Mine.TransformPosition(FVector(Reach,0.,.01)*100.)*.01+FVector(0.,0.,FMath::Max(0.,C.z-True.Z)),At,FMath::SmoothStep(0.,.16,C.t));
        double Flat=1.,Wide=1.,Lift=0.;
        if(C.is==Pan::Is::Floor) { const double S=FMath::Exp(-C.t*7.)*FMath::Cos(C.t*26.); Flat=1.-.45*S; Wide=1.12+.22*S; if(C.t>13.) Wide*=14.-C.t; }
        else if(C.is==Pan::Is::Ceiling) { const double S=FMath::Exp(-C.t*8.)*FMath::Cos(C.t*24.); Flat=1.+.5*S; Wide=1.10+.25*S; Lift=-.02-.05*FMath::SmoothStep(.8,1.25,C.t); }
        else if(C.is==Pan::Is::Head) { At=bCrown?(Top+Skull.RotateVector(FVector(0.,0.,29.8+(K.holds?21.5:0.)))*HeroTall)*.01:Me+FVector(0.,0.,Pan::Crown*HeroTall+.012*FMath::Abs(FMath::Sin(Now*7.))); Wide=1.25; }
        // It flaps as it goes: a pancake is no plate.
        else { const double S=FMath::Sin(C.t*19.)*.10; Flat=1.+2.*S; Wide=1.-.6*S; }
        const double Turn=C.is==Pan::Is::Head?0.:C.flip+(C.sides%2?PI:0.);
        const FQuat Q=C.is==Pan::Is::Head?FQuat(FVector::UpVector,P.yaw)*FQuat(FVector::RightVector,.12*FMath::Sin(Now*5.)):FQuat(Over,Turn)*FQuat(FVector::UpVector,C.yaw+(C.is==Pan::Is::Air?C.t*1.4:0.));
        for(int i=0;i<C.load;i++) Cakes.Add(FTransform(Q,(At+FVector(.05*i*FMath::Sin(C.t*3.+i),0.,Lift+i*(C.is==Pan::Is::Floor || C.is==Pan::Is::Head?Pan::Thick:.13)*(C.is==Pan::Is::Ceiling?-.2:1.)))*100.,FVector(Wide,Wide,Flat)));
    }
    // ---- The stack: it sways when something comes down on it, the higher the more.
    T.Sway+=Dt; const double Rocks=FMath::Exp(-T.Sway*1.5)*FMath::Sin(T.Sway*7.5);
    for(int i=0;i<K.stack;i++) { const double Up=double(i)/Pan::Full, Lean=.075*Rocks*Up*Up; Cakes.Add(FTransform(FQuat(FVector::UpVector,i*2.4)*FQuat(FVector::ForwardVector,.03*FMath::Sin(i*1.7)),(Plate+FVector(.006*FMath::Sin(i*2.1)+Lean,.006*FMath::Cos(i*3.3)+.4*Lean,.009+i*Pan::Thick))*100.,FVector(1.+.05*FMath::Sin(i*4.7),1.,1.05))); }
    if(T.Top) { const bool bTop=K.stack>=3; if(bTop!=T.Top->IsVisible()) T.Top->SetVisibility(bTop); if(bTop) { const double Up=double(K.stack)/Pan::Full, Lean=.075*Rocks*Up*Up; T.Top->SetRelativeLocation((Plate+FVector(Lean,.4*Lean,.009+K.stack*Pan::Thick))*100.); } }
    // ---- His friends and their pans.
    for(auto& M:T.Mates) if(M.Who>=0 && M.bHolds && Now-M.Heard<9. && M.Heard<=Now) for(const FOther& Mate:HomeOthers) if(Mate.Who==M.Who && Mate.bFoot && Pans.Num()<FThuis::FCook::PanRoom-1) {
        const FVector Ahead(FMath::Cos(Mate.Yaw),FMath::Sin(Mate.Yaw),0.); const double S=Now-M.Threw, Flies=M.Up>0.?2.*M.Up/Pan::Pull:0.; const bool bUp=S>=0. && S<Flies;
        const double Dip=S>=0. && S<.3?.12*FMath::Sin(S*PI/.3):0.;
        const FTransform His(FRotationMatrix::MakeFromXZ((Ahead+FVector(0.,0.,Dip*2.)).GetSafeNormal(),FVector::UpVector).ToQuat(),(Mate.At+Ahead*(Pan::Out-Reach)+FVector(0.,0.,Pan::High+Dip))*100.);
        Pans.Add(His); Lying(His,M.Load,M.Sides,bUp?M.Up*S-.5*Pan::Pull*S*S:0.);
    }
    // One that came down on a friend's head stays there for a moment.
    for(const auto& M:T.Mates) if(M.Who>=0 && Now-M.OnHead<2.6 && M.OnHead<=Now) for(const FOther& Mate:HomeOthers) if(Mate.Who==M.Who && Mate.bFoot)
        Cakes.Add(FTransform(FQuat(FVector::UpVector,Mate.Yaw)*FQuat(FVector::RightVector,.12*FMath::Sin(Now*5.)),(Mate.At+FVector(0.,0.,Pan::Crown+.012*FMath::Abs(FMath::Sin(Now*7.))))*100.,FVector(1.25,1.25,1.)));
    // ---- What is heard and what is told.
    if(T.bKnown && Dt>0.) {
        const FVector At(K.atX,K.atY,K.atZ); const double Soft=FMath::Clamp(1.2-FVector::Dist(At,Eye)/24.,0.,1.);
        if(K.holds!=T.bHeld) { Sounds.Play(ESound::metal_clank,.22,0.,K.holds?1.7:1.35); if(K.holds) Sounds.Play(ESound::sissen,.22,0.,1.); }
        if(K.pours!=T.Pours) Sounds.Play(ESound::sissen,.20,0.,.95);
        if(K.tosses!=T.Tosses) { Sounds.Play(ESound::whoosh,.26,0.,1.75); if(K.gifts!=T.Gifts) Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.35,0.,1.15); }
        if(K.served!=T.Served) Sounds.Play(ESound::whoosh,.24,0.,1.45);
        if(K.catches!=T.Catches) {
            Sounds.Play(ESound::landing_thud,.28,0.,2.1); Sounds.Play(ESound::sissen,.18,0.,1.15); Sounds.Play(ESound::ding,.34,0.,Tone(K.row-1));
            if(K.row>0 && K.row%5==0) { Sounds.Play(ESound::kids_yay,.45,0.,1.05+.03*K.row); Toon(EToon::Glitter,At+FVector(0.,0.,.25),.7); Lore.Confetti=FMath::Max(Lore.Confetti,K.row>=10?.8:.35); if(K.row==5 || K.row==10) AlbumAsk(TEXT("taart"),HomeOthers.Num()?0:-1,-1,.15); }
        }
        if(K.stuck!=T.Stuck && Soft>0.) { Sounds.Play(ESound::landing_thud,.45*Soft,0.,1.5); Sounds.Play(ESound::boing,.35*Soft,0.,.75); Toon(EToon::Stofring,At-FVector(0.,0.,.03),.25); Wreck.Jolt=FMath::Max(Wreck.Jolt,.03); if(K.stuck%3==1) Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.4,0.,1.2); }
        if(K.peels!=T.Peels && Soft>0.) Sounds.Play(ESound::pop,.4*Soft,0.,.7);
        if(K.heads!=T.Heads) { Sounds.Play(ESound::boing,.4,0.,1.25); Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.6,0.,1.2); Toon(EToon::Pof,At+FVector(0.,0.,.1),.25); AlbumAsk(TEXT("taart"),HomeOthers.Num()?0:-1,-1,.25); }
        if(K.splats!=T.Splats && Soft>0.) { Sounds.Play(ESound::landing_thud,.4*Soft,0.,1.75); Sounds.Play(ESound::boing,.22*Soft,0.,1.6); Toon(EToon::Stofring,At+FVector(0.,0.,.03),.22); }
        if(K.eaten!=T.Eaten) { Sounds.Play(ESound::hap,.6*Soft,0.,.9); Sounds.Play(ESound::slurp,.3*Soft,0.,1.2); Toon(EToon::Hartjes,At+FVector(0.,0.,.5),.5); }
        if(K.plates!=T.Plates) {
            T.Sway=0.; Sounds.Play(ESound::landing_thud,.3*Soft,0.,1.6); Sounds.Play(ESound::ding,.45*Soft,0.,Tone(K.stack/2)*1.5); Toon(EToon::Glitter,At+FVector(0.,0.,.05),.35);
            if(K.stack>0 && K.stack%5==0) Sounds.Play(ESound::kids_yay,.4*Soft,0.,1.1);
        }
        if(K.feasts!=T.Feasts) { Sounds.Play(ESound::kids_yay,.8,0.,1.); Sounds.Play(ESound::chime_win,.6); Lore.Confetti=FMath::Max(Lore.Confetti,1.6); Toon(EToon::Confetti,Plate+FVector(0.,0.,.5),1.2); AlbumAsk(TEXT("taart"),HomeOthers.Num()?0:-1,-1,.1); }
        // To the others: what is in his pan, at every change and now and then; what he throws to one of them; and how high the stack is.
        const auto Tell=[&](uint32 Seed,const FVector& Where,double A=0.,double B=0.,double C=0.) { if(HomeOthers.Num() && HomeTold.Num()<16) { FTouch One; One.Nook=FName(TEXT("pannenkoek")); One.Seed=Seed; One.At=Where; One.A=float(A); One.B=float(B); One.C=float(C); HomeTold.Add(One); } };
        if(K.gifts!=T.Gifts) Tell(2u|uint32(K.sent.load)<<4|uint32(FMath::Min(3,K.sent.sides))<<7,FVector(K.sent.x,K.sent.y,K.sent.z),K.sent.vx,K.sent.vy,K.sent.vz);
        const bool bThrew=K.tosses!=T.Tosses && K.gifts==T.Gifts; double Up=0.; if(bThrew) for(const Pan::Cake& C:K.cakes) if(C.is==Pan::Is::Air && C.t<.1) Up=FMath::Max(Up,C.vz);
        if(K.holds!=T.bHeld || bThrew || K.load!=T.Load || (K.holds && (Now>T.NextTell || T.NextTell>Now+4.))) { T.NextTell=Now+3.; Tell(1u|(K.holds?16u:0u)|(bThrew?32u:0u)|uint32(K.load)<<6|uint32(FMath::Min(3,K.sides))<<9,Me,Up); }
        if(K.plates!=T.Plates) Tell(3u,Plate,K.stack);
        if(K.heads!=T.Heads) Tell(4u,Me); if(K.thanks!=T.Thanks) Tell(5u,Me);
    }
    T.bKnown=true; T.bHeld=K.holds; T.Load=K.load; T.Tosses=K.tosses; T.Catches=K.catches; T.Stuck=K.stuck; T.Peels=K.peels; T.Splats=K.splats; T.Heads=K.heads; T.Plates=K.plates; T.Feasts=K.feasts; T.Gifts=K.gifts; T.Eaten=K.eaten; T.Pours=K.pours; T.Served=K.served; T.Thanks=K.thanks;
    const auto Lay=[](UInstancedStaticMeshComponent* Row,TArray<FTransform>& All,int Room,const FVector& Rest) { if(All.Num()>Room) All.SetNum(Room); while(All.Num()<Room) All.Add(FTransform(FQuat::Identity,Rest*100.,FVector(.0005))); Row->BatchUpdateInstancesTransforms(0,All,true,true,false); };
    Lay(T.Cakes,Cakes,FThuis::FCook::CakeRoom,Plate); Lay(T.Pans,Pans,FThuis::FCook::PanRoom,Hob);
}
