// The public of the two stages of the cruise ship: the people of the town themselves, with faces and hands, instead of dolls. They come
// running past him, clap, cheer and dance, and walk off again when it is over. Where each has his place is said in IslandThuis.inl
// (FShow::Seats). Included at the end of IslandToneelShow.cpp.
#pragma once
#include "IslandTownsfolk.inl"

// Before the batches are made (IslandCrowd.inl): eighteen who wait out of sight. The same children among them as in FShow::Seats.
void AIslandPilot::HouseHall()
{
    using IslandTown::EDo;
    if(!TownReady() || Burg.Hall.Num()) return;
    bool bAll=true;
    for(int i=0;i<18;i++) {
        const bool bChild=i%5==1 || i%5==3;
        const int Id=AddFolk(bChild?EFigure::Kids:EFigure::Town,7300+i*13,0.,0.,-90.,0.);
        { FFolk& F=Folk[Id]; F.bHeld=F.bDeck=F.bAway=true; F.bFaces=false; bAll&=F.Person>=0; }
        if(!bAll) break;
        { TArray<int> Others; for(const auto& One:Burg.Hall) Others.Add(One.Id); Another(Id,Others); }
        FFolk& F=Busy(Id,int(bChild?(i%2?EDo::Hop:EDo::Cheer):i%3==0?EDo::Dance:EDo::Cheer)); F.Rolls=255; F.Rest=uint8(EDo::Clap); F.Goes=uint8(EDo::Walk);
        Burg.Hall.Add({Id,F.Size,0.,0.});
    }
    if(!bAll) Burg.Hall.Reset();
}

// Place: which stage; bCome: somebody is up there; Joy: how glad they are. Says whether they are there at all (else the dolls do it).
bool AIslandPilot::HallFolk(double Dt,int Place,bool bCome,double Joy,double StageX)
{
    using IslandTown::EDo;
    const auto& S=Thuiswerk->Show; const int Many=Burg.Hall.Num();
    if(!Many || S.Seats.Num()<Many || !Folk.IsValidIndex(Burg.Hall.Last().Id)) return false;
    if(Place!=Burg.HallPlace) { Burg.HallPlace=Place; Burg.bHall=false; for(auto& One:Burg.Hall) { One.Went=0.; Folk[One.Id].bAway=true; } }
    if(bCome!=Burg.bHall) {
        Burg.bHall=bCome;       // the front row goes first when they come, and last when they leave
        for(int i=0;i<Many;i++) { const int Line=i/6; Burg.Hall[i].Waits=(bCome?Line*.55:(2-FMath::Min(2,Line))*.4+.5)+S.Seats[i].Lag*.6; }
    }
    const Toneel::Stage& B=Toneel::Places[FMath::Clamp(Place,0,1)];
    const FVector Eye=Camera->GetComponentLocation()*.01-FVector(LinerX,LinerY,0.); const bool bWatched=Game.toneel.place==Place;
    for(int i=0;i<Many;i++) {
        auto& One=Burg.Hall[i]; FFolk& F=Folk[One.Id]; const auto& Q=S.Seats[i];
        if(!bCome && One.Went<=0.) { F.bAway=true; continue; }
        const FVector Own=Place==0?Q.Hall:Q.Stern, Out=Place==0?FVector(Q.Hall.X>0.?7.6:-7.6,-9.-Q.Lag*5.,9.):FVector(Q.Stern.X>0.?15.5:-15.5,143.+Q.Lag*6.,21.);
        const FVector Dir=(Own-Out).GetSafeNormal2D(); const double Far=FMath::Min(12.,(Own-Out).Size2D());
        const double Pace=double(TownGait(F,uint8(EDo::Jog)).Speed)*(1.08+.22*Q.Lag);
        One.Waits-=Dt;
        if(Dt<=0. && bCome) One.Went=Far; else if(One.Waits<=0.) One.Went=FMath::Clamp(One.Went+(bCome?Pace:-Pace)*Dt,0.,Far);
        const bool bRuns=One.Went>0. && (bCome?One.Went<Far:One.Waits<=0.); FVector At=Own-Dir*(Far-One.Went);
        // Whoever stands between him and the lens takes two steps aside, and stays there until his own place is well clear again.
        const auto Blocks=[&](double X,double Clear) {
            const double K=(Eye.Y-Own.Y)/FMath::Max(1.,Eye.Y-B.y); if(!bWatched || K<=-.05 || K>=1.) return false;
            return Own.Z+(Q.Kind==2?1.9:2.5)*Q.Size>FMath::Lerp(Eye.Z,B.z+.4,K) && FMath::Abs(X-FMath::Lerp(Eye.X,StageX,K))<Clear;
        };
        if(bRuns || !bCome) One.Goes=0.;
        else if(Blocks(Own.X+One.Goes,.8)) { const double Line=FMath::Lerp(Eye.X,StageX,(Eye.Y-Own.Y)/FMath::Max(1.,Eye.Y-B.y)); One.Goes=Line-Own.X+(Own.X>=Line?1.3:-1.3); if(FMath::Abs(Own.X+One.Goes)>5.6) One.Goes=Line-Own.X-(Own.X>=Line?1.3:-1.3); }
        else if(One.Goes!=0. && !Blocks(Own.X,1.25)) One.Goes=0.;
        const double Left=One.Goes-One.Aside; const bool bSteps=!bRuns && FMath::Abs(Left)>.03;
        One.Aside=Dt<=0.?One.Goes:FMath::FInterpConstantTo(One.Aside,One.Goes,Dt,bSteps?FMath::Max(.5,F.Pace):2.5);
        At.X+=One.Aside;
        F.bAway=One.Went<=0.; F.Size=One.Big*FMath::Clamp(One.Went*2.,.05,1.);
        F.Spot=F.Home=FVector2D(LinerX+At.X,LinerY+At.Y); F.Height=F.Z=F.ZEnd=Own.Z;
        const FVector To=bRuns?(bCome?Dir:-Dir):bSteps?FVector(Left>0.?1.:-1.,-.35,0.):FVector((StageX-At.X)*.5,B.y-At.Y,0.);
        const double Face=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X))+(bRuns || bSteps?0.:Q.Turn);
        if(Dt<=0. || (bRuns && bCome && One.Went<.5)) F.Face=Face; else F.Face+=FMath::Clamp(FMath::FindDeltaAngleDegrees(F.Face,Face),-Dt*300.,Dt*300.);
        // Running goes by itself as long as there is something left to run (AnimateFolk); where he is, is said here.
        F.Heading=F.Face; F.Off=FVector2D::ZeroVector; F.Run=FVector2D(To.X,To.Y).GetSafeNormal(); F.RunLeft=bRuns?.3:0.; F.RunSpeed=Pace;
        F.Reach=bSteps?1.e9:0.; F.Along=bSteps?1.:0.; F.Pause=0.; F.Calm=0.; F.bBack=false; if(!bSteps) F.Pace=0.;
        F.bAct=!bSteps && (Joy>.75 || FMath::Frac(Game.time/6.+F.Luck*7.)<.25+.5*Joy);       // clapping by turns with whatever each of them does for joy
        if(!bRuns && Dt>0. && Joy>.75 && F.Hop<=0. && Q.Kind==2 && FMath::Frac(Game.time*.6+F.Luck*5.)<.03) F.Hop=1.;
    }
    return true;
}
