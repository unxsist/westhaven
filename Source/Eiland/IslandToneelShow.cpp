// On stage in the theatre of his ship and on the open stage at her stern, as he sees and hears it: the curtain, the light that follows him, the people who
// come running, the song his own feet play, the rabbit, the doves and the golden stars that light one by one. The rules are in IslandToneel.cpp, the stage
// itself in Tools/ship/toneel.py. Everything counts in the ship's own places (FDekView).
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace IslandToneelShow
{
    const FVector Ship(LinerX,LinerY,0.);
    const FLinearColor Rainbow[6]={{.95f,.06f,.05f,1.f},{1.f,.35f,.02f,1.f},{1.f,.75f,.05f,1.f},{.12f,.65f,.12f,1.f},{.05f,.32f,.9f,1.f},{.62f,.16f,.85f,1.f}};
    const FLinearColor Beams[6]={{1.f,.93f,.78f},{1.f,.62f,.80f},{.62f,.86f,1.f},{1.f,.86f,.42f},{.72f,1.f,.66f},{.86f,.72f,1.f}};
    // His feet play it: Vader Jacob, one note a step (semitones above the note of the piano).
    constexpr int Song[32]={0,2,4,0,0,2,4,0,4,5,7,4,5,7,7,9,7,5,4,0,7,9,7,5,4,0,0,-5,0,0,-5,0};
    constexpr double Hat[3]={3.3,-40.7,10.36};
    double Halves(int Half) { return FMath::Pow(2.,Half/12.); }
}

void AIslandPilot::ToneelHeard(int Who,const FTouch& What)
{
    const int Act=int(What.Seed&15u), Sort=int(What.Seed>>4&15u);
    if(Act<1 || Act>=int(Toneel::Acts)) return;
    Game.toneel.Does(Who,Toneel::Act(Act));
    ToneelDo(Act,Sort,int(What.Seed>>8&1u),What.At,Who);
}

// One movement on stage, his own or a friend's.
void AIslandPilot::ToneelDo(int Act,int Sort,int Place,const FVector& World,int Who)
{
    using namespace IslandToneelShow;
    FThuis::FShow& S=Thuiswerk->Show;
    auto& Luck=Effects.Random;
    const Toneel::Stage& B=Toneel::Places[FMath::Clamp(Place,0,1)];
    const FVector At=World-Ship, Eye=Camera->GetComponentLocation()*.01-Ship;
    const double Soft=FMath::Clamp(1.15-FVector::Dist(At,Eye)/46.,0.,1.)*(Who<0?1.:.8), Pan=FMath::Clamp(At.X*.09,-.5,.5);
    if(Soft<=0.) return;
    const auto Floor=[&](const FLinearColor& Tint,int Many,double Pace) {
        for(int i=0;i<Many;i++) { const double A=Luck.FRand()*2.*PI, V=Pace*Luck.FRandRange(.5f,1.f); Effects.Emit(Ship+FVector(At.X+FMath::Cos(A)*.2,At.Y+FMath::Sin(A)*.2,B.z+.06),FVector(FMath::Cos(A)*V,FMath::Sin(A)*V*.6,Luck.FRandRange(.1f,.7f)),Tint,EIslandMask::Halo,.65,.07,0.,.6); }
    };
    if(Act==Toneel::Step1) {
        const int k=S.Tune++%32;
        Sounds.Play(ESound::piano_note,.62*Soft,Pan,Halves(Song[k])); Sounds.Play(ESound::pop,.12*Soft,Pan,1.5);
        Floor(Rainbow[k%6],5,1.3);
    } else if(Act==Toneel::Leap) {
        Sounds.Play(ESound::whoosh,.34*Soft,Pan,1.25-.1*Sort); Sounds.Play(ESound::drum_fill,.30*Soft,-Pan,1.1);
        for(int k:{0,4,7,12}) S.Later.Add({Game.time+.05+k*.012,ESound::piano_note,.34*Soft,Halves(k)});
        S.Later.Add({Game.time+.80,ESound::ding,.4*Soft,Halves(12)});
        const FLinearColor Tint=Beams[(1+Sort*2)%6];
        for(int i=0;i<26;i++) { const double A=i*2.*PI/13.; Effects.Emit(Ship+FVector(At.X+FMath::Cos(A)*.45,At.Y+FMath::Sin(A)*.45,B.z+.2+i*.06),FVector(-FMath::Sin(A)*2.2,FMath::Cos(A)*1.4,.7),Tint,EIslandMask::Halo,.8,.085,0.,.4); }
    } else if(Act==Toneel::Bow) {
        Sounds.Play(ESound::applause_short,.62*Soft); if(Sort==1) Sounds.Play(ESound::kids_yay,.4*Soft);
        S.Throw=1.3; S.ThrowAt=At.X;
    } else {
        Sounds.Play(ESound::magic_sparkle,.6*Soft,0.,1.05); S.Trick=Sort; S.TrickAt=0.; S.TrickX=At.X; S.TrickPlace=Place; S.bTrick=false;
        for(int i=0;i<16;i++) Effects.Emit(Ship+FVector(At.X+Luck.FRandRange(-.5f,.5f),At.Y+.2,B.z+Luck.FRandRange(1.2f,2.f)),FVector(Luck.FRandRange(-.7f,.7f),.3,Luck.FRandRange(.4f,1.6f)),Rainbow[i%6],EIslandMask::Halo,.9,.08,0.,.8);
    }
}

void AIslandPilot::AnimateToneel(double Dt)
{
    using namespace IslandToneelShow;
    FThuis::FShow& S=Thuiswerk->Show;
    if(!S.bBuilt) return;
    Toneel& T=Game.toneel;
    auto& Luck=Effects.Random;
    const double Now=Game.time;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01-Ship, Me=FVector(P.x,P.y,P.z)-Ship;
    for(int i=S.Later.Num()-1;i>=0;i--) if(S.Later[i].At<=Now || S.Later[i].At>Now+5.) { if(S.Later[i].At>Now-1.) Sounds.Play(S.Later[i].Which,S.Later[i].Gain,0.,S.Later[i].Rate); S.Later.RemoveAtSwap(i); }
    // ---- What he did: told to whoever plays along, and shown here.
    const auto Goes=[&](int Act,int Count,int& Was,int Sort) {
        if(Count==Was) return;
        const bool bNew=Count>Was; Was=Count;
        if(!bNew || !T.On() || Dt<=0.) return;
        const FVector At(P.x,P.y,P.z);
        if(HomeTold.Num()<16) HomeTold.Add({FName(TEXT("toneel")),uint32(Act)|uint32(Sort)<<4|uint32(T.place)<<8,At});
        ToneelDo(Act,Sort,T.place,At,-1);
    };
    Goes(Toneel::Step1,T.steps,S.Count[0],0); Goes(Toneel::Leap,T.leaps,S.Count[1],T.kind); Goes(Toneel::Bow,T.bows,S.Count[2],T.kind); Goes(Toneel::Magic,T.tricks,S.Count[3],T.kind);
    // ---- On which stage somebody stands: he himself, or a friend.
    const auto OnBoards=[&](const FVector& At,int Place) { const Toneel::Stage& B=Toneel::Places[Place]; return FMath::Abs(At.X)<6. && At.Y>B.y-(Place?3.5:4.8) && At.Y<B.y+(Place?1.9:3.) && At.Z>B.z-.2 && At.Z<B.z+2.6; };
    const bool bHall=FMath::Abs(Eye.X)<26. && Eye.Y>-46. && Eye.Y<40. && Eye.Z>8. && Eye.Z<20.5;
    for(int Place=0;Place<2;Place++) {
        bool bOn=T.place==Place || (Game.active==Foot && !T.On() && OnBoards(Me,Place));
        for(const FOther& Mate:HomeOthers) if(Mate.bFoot && OnBoards(Mate.At-Ship,Place)) { bOn=true; if(T.place!=Place) S.MateX=Mate.At.X-LinerX; }
        S.Busy[Place]=bOn?FMath::Min(9.,FMath::Max(0.,S.Busy[Place])+Dt):FMath::Min(0.,S.Busy[Place]>0.?0.:S.Busy[Place]-Dt);
    }
    // ---- The curtain. It opens for whoever comes up the steps as well.
    const bool bOpen=S.Busy[0]>.25 || (Game.active==Foot && FMath::Abs(Me.X)<5.4 && Me.Y<-34.9 && Me.Y>-44. && Me.Z<12.) || (S.Busy[0]>-1.6 && S.Open>.5);
    const double Before=S.Open;
    S.Open=Dt<=0.?double(bOpen):FMath::FInterpConstantTo(S.Open,bOpen?1.:0.,Dt,bOpen?.85:.6);
    if(bHall && Dt>0. && ((Before<=0. && S.Open>0.) || (Before>=1. && S.Open<1.))) Sounds.Play(ESound::door_slide,.35,0.,.7);
    const double E=FMath::SmoothStep(0.,1.,S.Open);
    if(bHall!=S.bSeen) { S.bSeen=bHall; for(auto* One:{S.Doek[0],S.Doek[1],S.Golf[0],S.Golf[1],S.Boot}) if(One) One->SetVisibility(bHall); if(S.Stars) S.Stars->SetVisibility(bHall); if(S.Dark) S.Dark->SetVisibility(bHall); }
    if(bHall) {
        for(int i=0;i<2;i++) if(S.Doek[i]) S.Doek[i]->SetRelativeScale3D(FVector((i?-1.:1.)*FMath::Lerp(1.,.11,E),1.+1.1*E,1.));
        if(S.Open>0.) {
            if(S.Golf[0]) S.Golf[0]->SetRelativeLocation((Ship+FVector(.55*FMath::Sin(Now*.8),-42.7,9.5+.05*FMath::Sin(Now*1.6)))*100.);
            if(S.Golf[1]) S.Golf[1]->SetRelativeLocation((Ship+FVector(-.6*FMath::Sin(Now*.8+.5),-42.0,9.5+.05*FMath::Sin(Now*1.6+1.)))*100.);
            if(S.Boot) S.Boot->SetRelativeLocationAndRotation((Ship+FVector(1.1*FMath::Sin(Now*.23),-42.35,9.98+.10*FMath::Sin(Now*1.3)))*100.,FRotator(4.*FMath::Sin(Now*1.3+.8),0.,0.));
        }
        // The stars round the frame: as many as the hall is glad.
        const int Lit=T.place==0?T.Lit():T.place<0 && T.finale<0.?0:T.finale>=0.?Toneel::Stars:0;
        if(S.Stars && S.Dark && (Lit!=S.Lit || T.finale>=0. || S.StarPop>0.)) {
            if(Lit>S.Lit) { S.StarPop=.5; if(Dt>0.) Sounds.Play(ESound::ding,.16,0.,Halves(FMath::Min(24,Lit))); }
            S.Lit=Lit; S.StarPop=FMath::Max(0.,S.StarPop-Dt);
            TArray<FTransform> On,Off;
            for(int i=0;i<Toneel::Stars;i++) {
                const FVector& At=S.StarAt[i];
                double Big=i<Lit?1.:.001; if(i==Lit-1) Big+=.9*FMath::Sin(PI*FMath::Clamp(S.StarPop/.5,0.,1.));
                if(T.finale>=0.) Big=1.+.45*FMath::Sin(Now*11.-i*.9);
                On.Add(FTransform(FQuat::Identity,(Ship+At)*100.,FVector(Big))); Off.Add(FTransform(FQuat::Identity,(Ship+At)*100.,FVector(i<Lit?.001:1.)));
            }
            S.Stars->BatchUpdateInstancesTransforms(0,On,false,true,false); S.Dark->BatchUpdateInstancesTransforms(0,Off,false,true,false);
        }
    }
    // ---- The light that follows him, and a wash in the colour of what he does.
    const int Lights=S.Busy[0]>0.?0:S.Busy[1]>0. && Game.weather.Daylight()<.75?1:-1;
    const bool bNearStage=Lights==0?bHall:Lights==1?FMath::Abs(Eye.X)<40. && Eye.Y>95. && Eye.Y<200.:false;
    const double Want=bNearStage?1.:0.; S.Beam=Dt<=0.?Want:FMath::FInterpConstantTo(S.Beam,Want,Dt,2.5);
    if(S.Spot && S.Wash) {
        const bool bLit=S.Beam>0.;
        if(bLit!=S.Spot->IsVisible()) { S.Spot->SetVisibility(bLit); S.Wash->SetVisibility(bLit); }
        if(bLit) {
            if(Lights>=0) S.LitPlace=Lights;
            const Toneel::Stage& B=Toneel::Places[S.LitPlace];
            const FVector Him(T.place==S.LitPlace?T.x:S.MateX,B.y,B.z+1.+(T.place==S.LitPlace?T.hop:0.)), From(Him.X*.4-2.5,B.y+8.,B.z+7.2);
            if(Dt<=0.) S.Aim=Him; else S.Aim+=(Him-S.Aim)*(1.-FMath::Exp(-Dt*7.));
            S.Spot->SetRelativeLocationAndRotation((Ship+From)*100.,(S.Aim-From).Rotation());
            const int Hue=T.finale>=0.?int(Now*4.)%6:T.act==Toneel::Leap?1+T.kind*2:T.act==Toneel::Magic?5:T.act==Toneel::Bow?3:0;
            S.Tint=FMath::CInterpTo(S.Tint,Beams[Hue%6],Dt<=0.?1.f:float(Dt),6.f);
            S.Spot->SetLightColor(S.Tint); S.Spot->SetIntensity(float(S.Beam*(S.LitPlace?950.:620.)));
            S.Wash->SetRelativeLocation((Ship+FVector(0.,B.y+.4,B.z+4.6))*100.); S.Wash->SetLightColor(FMath::Lerp(S.Tint,Beams[(Hue+2)%6],.5f)); S.Wash->SetIntensity(float(S.Beam*(S.LitPlace?26.:34.)));
        } else {
            // Nobody up there: the same lamp hangs before the curtain, whose upper half lay in the shadow of the beam above it.
            if(S.Wash->IsVisible()!=bHall) S.Wash->SetVisibility(bHall);
            if(bHall) { S.Wash->SetRelativeLocation((Ship+FVector(0.,-30.8,14.4))*100.); S.Wash->SetLightColor(FLinearColor(1.f,.90f,.74f)); S.Wash->SetIntensity(float(46.*FMath::Max(.25,1.-S.Open))); }
        }
    }
    // ---- The people. They come running as soon as somebody is up there, clap and jump, and run off again when it is over.
    const int Which=S.Busy[0]>.0?0:S.Busy[1]>0.?1:-1;
    if(Which>=0 && Which!=S.Crowd && S.Come<=0.) S.Crowd=Which;
    const bool bCome=Which==S.Crowd && Which>=0;
    const double CameWas=S.Come;
    S.Come=Dt<=0.?double(bCome):FMath::Clamp(S.Come+(bCome?Dt/2.6:-Dt/2.4),0.,1.);
    const bool bFolk=HallFolk(Dt,S.Crowd,bCome,S.Joy,T.On()?T.x:S.MateX);       // the people of the town (IslandToneelVolk.inl); the dolls only when those are not there
    if(S.Come>0. || CameWas>0.) {
        const double Glee=T.finale>=0.?1.:FMath::Clamp(.25+T.warm*.75,0.,1.);
        if(S.Cheerers) {
            S.Cheerers->SetScalarParameterValue(TEXT("TurnC"),bVaart?float(FMath::Cos(Game.voyage.yaw)):1.f); S.Cheerers->SetScalarParameterValue(TEXT("TurnS"),bVaart?float(FMath::Sin(Game.voyage.yaw)):0.f);
            const double Joy=T.finale>=0. || S.Throw>0. || T.act==Toneel::Magic?1.:.35+.4*Glee;
            S.Joy=FMath::FInterpTo(S.Joy,Joy,Dt,4.); S.Cheerers->SetScalarParameterValue(TEXT("Joy"),float(S.Joy));
        }
        for(int k=0;k<3;k++) if(auto* Row=S.People[k]) {
            if(bFolk) { Row->SetVisibility(false); continue; }
            TArray<FTransform> Seated; int n=0;
            for(int i=0;i<S.Seats.Num();i++) if(S.Seats[i].Kind==k) {
                FThuis::FShow::FSeat& Q=S.Seats[i];
                FVector Home=S.Crowd==0?Q.Hall:Q.Stern;
                // Whoever would stand between him and the camera makes room, arms and all.
                double Room=0.;
                if(T.place==S.Crowd) {
                    const Toneel::Stage& B=Toneel::Places[S.Crowd]; const double K=(Eye.Y-Home.Y)/FMath::Max(1.,Eye.Y-B.y);
                    if(K>-.05 && K<1. && Home.Z+(Q.Kind==2?1.9:2.5)*Q.Size>FMath::Lerp(Eye.Z,B.z+.4,K)) { const double Off=Home.X+Q.Aside*.5-FMath::Lerp(Eye.X,T.x,K); if(FMath::Abs(Home.X-FMath::Lerp(Eye.X,T.x,K))<1.15) Room=(Off<0.?-1.15:1.15)+FMath::Lerp(Eye.X,T.x,K)-Home.X; }
                }
                Q.Aside=Dt<=0.?Room:FMath::FInterpConstantTo(Q.Aside,Room,Dt,3.4); Home.X+=Q.Aside;
                const FVector Out=S.Crowd==0?FVector(Q.Hall.X>0.?7.6:-7.6,-9.-Q.Lag*5.,9.):FVector(Q.Stern.X>0.?15.5:-15.5,143.+Q.Lag*6.,21.);
                // Each has a moment of its own to start, runs at one pace, and pops up and away where he starts.
                const double M=FMath::Clamp(S.Come*1.45-.45*Q.Lag,0.,1.);
                const FVector Way=Home-Out; const FVector At=Out+Way*M; const bool bRuns=M>.001 && M<.999;
                const double Hop=bRuns?.12*FMath::Abs(FMath::Sin(M*Way.Size2D()*2.2)):(.05+.16*Glee)*FMath::Max(0.,FMath::Sin(Now*(5.2+Q.Lag)+Q.Lag*17.))*(S.Joy>.7?1.6:1.);
                const double Face=bRuns?FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X))+90.+(bCome?0.:180.):Q.Turn;
                Seated.Add(FTransform(FRotator(0.,Face,0.),(Ship+At+FVector(0.,0.,Hop))*100.,FVector(Q.Size*FMath::Clamp(M*14.,.001,1.)))); ++n;
            }
            Row->SetVisibility(S.Come>0.);
            if(n) Row->BatchUpdateInstancesTransforms(0,Seated,false,true,false);
        }
        if(Dt>0. && bCome && CameWas<=0.) Sounds.Play(ESound::kids_yay,.35);
        if(T.On() || S.Come>.5) { const double Near=FMath::Clamp(1.2-FVector::Dist(Eye,FVector(0.,Toneel::Places[S.Crowd].y,Toneel::Places[S.Crowd].z))/40.,0.,1.); Sounds.Hold(ESound::crowd_murmur,Near*(.10+.22*Glee),1.+.12*Glee); }
    }
    if(Dt<=0.) return;
    // ---- Flowers after a bow.
    if(S.Throw>0.) {
        S.Throw-=Dt; S.Flowers+=Dt*30.;
        const Toneel::Stage& B=Toneel::Places[FMath::Clamp(T.On()?T.place:S.Crowd,0,1)];
        for(;S.Flowers>=1.;S.Flowers-=1.) {
            const FVector From(Luck.FRandRange(-5.f,5.f),B.y+7.+Luck.FRandRange(0.f,2.f),B.ground+1.8), To(S.ThrowAt+Luck.FRandRange(-1.3f,1.3f),B.y+Luck.FRandRange(.2f,1.f),B.z);
            const double Time=1.05; const FVector V((To.X-From.X)/Time,(To.Y-From.Y)/Time,(To.Z-From.Z)/Time+.5*4.*Time);
            Effects.Emit(Ship+From,V,Luck.FRand()<.5f?FLinearColor(1.f,.18f,.30f,1.f):Luck.FRand()<.5f?FLinearColor(1.f,.55f,.75f,1.f):FLinearColor(1.f,.86f,.25f,1.f),EIslandMask::Leaf,1.5,.10,0.,4.);
        }
    }
    // ---- Magic, six sorts of it.
    if(S.TrickAt>=0.) {
        S.TrickAt+=Dt;
        const Toneel::Stage& B=Toneel::Places[S.TrickPlace];
        const bool bNow=!S.bTrick && S.TrickAt>.34; if(bNow) S.bTrick=true;
        const FVector Magic(S.TrickPlace==0?Hat[0]:S.TrickX,S.TrickPlace==0?Hat[1]:B.y-.8,S.TrickPlace==0?Hat[2]+.34:B.z+.1);
        if(bNow) {
            for(int i=0;i<22;i++) Effects.Emit(Ship+Magic+FVector(Luck.FRandRange(-.2f,.2f),Luck.FRandRange(-.1f,.3f),0.),FVector(Luck.FRandRange(-.9f,.9f),Luck.FRandRange(-.3f,.9f),Luck.FRandRange(.6f,2.6f)),FMath::Lerp(FLinearColor::White,Rainbow[i%6],.35f)*FLinearColor(1.f,1.f,1.f,.8f),EIslandMask::Smoke,1.1,.16,.5,-.2);
            if(S.Trick==0) { S.Rabbit=0.; Sounds.Play(ESound::boing,.55,.2,1.35); Sounds.Play(ESound::crowd_cheer,.3); }
            else if(S.Trick==1) { S.Doves=0.; Sounds.Play(ESound::whoosh,.3,0.,1.5); Sounds.Play(ESound::birds_forest,.5); }
            else if(S.Trick==2) { Sounds.Play(ESound::firework_burst_1,.45); Sounds.Play(ESound::kids_yay,.5); for(int s:{-1,1}) for(int i=0;i<60;i++) Effects.Emit(Ship+FVector(s*5.1,B.y+1.2,B.z+.3),FVector(-s*Luck.FRandRange(1.f,7.f),Luck.FRandRange(-.6f,3.2f),Luck.FRandRange(4.f,9.5f)),Rainbow[i%6],EIslandMask::Paper,4.2,.075,0.,4.2); }
            else if(S.Trick==3) Sounds.Play(ESound::firework_launch,.35,0.,1.2);
            else if(S.Trick==4) Sounds.Play(ESound::sleigh_bells,.45);
            else Sounds.Play(ESound::bubbles,.6,0.,1.2);
        }
        if(S.bTrick && S.TrickAt<3.4) {
            S.Drops+=Dt*(S.Trick==3?230.:S.Trick==4?120.:S.Trick==5?34.:0.);
            for(;S.Drops>=1.;S.Drops-=1.) {
                if(S.Trick==3) { const int j=Luck.RandRange(0,7); Effects.Emit(Ship+FVector(-4.9+j*1.4,B.y+2.4,B.z+.08),FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.2f,.3f),Luck.FRandRange(3.6f,6.2f)),j%2?FLinearColor(1.f,.82f,.35f,1.f):FLinearColor(1.f,.95f,.8f,1.f),EIslandMask::Core,.95,.045,0.,8.); if(Luck.FRand()<.012f) Sounds.Play(ESound::firework_crackle,.14); }
                else if(S.Trick==4) Effects.Emit(Ship+FVector(Luck.FRandRange(-5.4f,5.4f),B.y+Luck.FRandRange(-2.f,2.6f),B.z+5.2),FVector(Luck.FRandRange(-.4f,.4f),Luck.FRandRange(-.2f,.3f),-Luck.FRandRange(.7f,1.3f)),FLinearColor(1.f,1.f,1.f,.95f),EIslandMask::Halo,4.,.045,0.,.1);
                else Effects.Emit(Ship+FVector(Luck.FRandRange(-5.f,5.f),B.y+Luck.FRandRange(-.5f,2.f),B.z+.1),FVector(Luck.FRandRange(-.4f,.4f),Luck.FRandRange(-.1f,.5f),Luck.FRandRange(.5f,1.3f)),Rainbow[Luck.RandRange(0,5)]*FLinearColor(1.f,1.f,1.f,.5f),EIslandMask::Halo,3.6,Luck.FRandRange(.08f,.22f),.02,-.15);
            }
        }
        if(S.TrickAt>4.) S.TrickAt=-1.;
    }
    // The rabbit: out of the hat with a jump, looks round, waves its ears, and down it goes. On the open stage it sits beside him.
    if(S.Hare) {
        if(S.Rabbit>=0.) {
            S.Rabbit+=Dt; const double L=S.Rabbit;
            const double Up=L<.5?1.25*FMath::Sin(L/.5*PI*.72)/FMath::Sin(PI*.72):1.;        // a little too high, and back
            const double Out=L<3.6?FMath::Min(1.,L/.22):FMath::Clamp(1.-(L-3.6)/.3,0.,1.);
            const bool bHat=S.TrickPlace==0; const Toneel::Stage& B=Toneel::Places[S.TrickPlace];
            const double Bob=L>.5 && L<3.6?.035*FMath::Abs(FMath::Sin(L*7.5)):0.;
            FVector At=bHat?FVector(Hat[0],Hat[1],Hat[2]+.02+.26*Out*Up+Bob):FVector(FMath::Clamp(S.TrickX+1.1,-5.,5.),B.y+.5,B.z+Bob*2.+(L<.5?FMath::Sin(L/.5*PI)*.9:0.));
            S.Hare->SetVisibility(true);
            S.Hare->SetRelativeTransform(FTransform(FRotator(0.,24.*FMath::Sin(L*2.6)*(L>.6?1.:0.),6.*FMath::Sin(L*5.2)),(Ship+At)*100.,FVector(Out*(bHat?1.:1.9),Out*(bHat?1.:1.9),Out*(bHat?1.05:1.95)*(1.+.12*FMath::Sin(L*15.)*FMath::Exp(-L*3.)))));
            if(L>4.) { S.Rabbit=-1.; S.Hare->SetVisibility(false); Sounds.Play(ESound::pop,.3,.2,1.2); }
        }
    }
    // Eight doves: once round the stage, over the heads of the people, and away.
    if(S.Birds && S.Wings) {
        if(S.Doves>=0.) {
            S.Doves+=Dt;
            const Toneel::Stage& B=Toneel::Places[S.TrickPlace];
            const FVector From(S.TrickPlace==0?Hat[0]:S.TrickX,S.TrickPlace==0?Hat[1]:B.y,S.TrickPlace==0?Hat[2]+.4:B.z+1.6);
            const auto Path=[&](int i,double L) {
                const double Go=FMath::Max(0.,L-i*.16), A=.8+Go*1.9+i*.15, R=FMath::Min(3.6,Go*2.4), K=FMath::SmoothStep(0.,1.4,Go), Away=FMath::SmoothStep(2.2,5.6,Go);
                const FVector Round(R*FMath::Cos(A)*1.15,B.y+.6+R*.45*FMath::Sin(A)+Away*(S.TrickPlace?40.:22.),B.z+1.4+FMath::Min(3.1,Go*1.25)+.25*FMath::Sin(Go*3.+i)+Away*(S.TrickPlace?16.:2.6));
                return FMath::Lerp(From,Round,K);
            };
            TArray<FTransform> Doves_,Flaps;
            for(int i=0;i<8;i++) {
                const FVector At=Path(i,S.Doves), To=Path(i,S.Doves+.06)-At; const FQuat Way=To.IsNearlyZero()?FQuat::Identity:FRotationMatrix::MakeFromX(To).ToQuat();
                const double Big=(S.Doves<i*.16?.001:1.)*FMath::Clamp((6.4-S.Doves)*1.4,.001,1.)*1.25;
                Doves_.Add(FTransform(Way,(Ship+At)*100.,FVector(Big))); Flaps.Add(FTransform(Way,(Ship+At)*100.,FVector(Big,Big,Big*FMath::Sin(S.Doves*23.+i*1.7)*1.2)));
            }
            if(S.Doves>6.4) S.Doves=-1.;
            S.Birds->SetVisibility(S.Doves>=0.); S.Wings->SetVisibility(S.Doves>=0.);
            S.Birds->BatchUpdateInstancesTransforms(0,Doves_,false,true,false); S.Wings->BatchUpdateInstancesTransforms(0,Flaps,false,true,false);
        }
    }
    // ---- Two at once: a bow of stars from one to the other.
    if(T.together!=S.Together) {
        S.Together=T.together;
        if(T.On()) {
            const Toneel::Stage& B=Toneel::Places[T.place];
            Sounds.Play(ESound::chime_win,.6); Sounds.Play(ESound::crowd_cheer,.4);
            for(const FOther& Mate:HomeOthers) if(OnBoards(Mate.At-Ship,T.place)) {
                const FVector A(T.x,B.y,B.z+1.4), C=Mate.At-Ship+FVector(0.,0.,1.4);
                for(int i=0;i<48;i++) { const double K=(i+.5)/48.; Effects.Emit(Ship+FMath::Lerp(A,C,K)+FVector(0.,.1,1.3*4.*K*(1.-K)),FVector(0.,.1,.25),Rainbow[int(K*5.99)],EIslandMask::Halo,1.7,.13,0.,.1); }
            }
            AlbumAsk(TEXT("toneel"),-1,0,.35);
        }
    }
    // ---- The grand finale.
    if(T.finales!=S.Finales) {
        S.Finales=T.finales;
        if(T.On()) { Sounds.Play(ESound::fanfare_hero,.7); Sounds.Play(ESound::crowd_cheer,.8); Sounds.Play(ESound::drum_fill,.6); Lore.Confetti=3.; S.Throw=2.5; S.ThrowAt=T.x; S.NextBang=Now+.3; AlbumAsk(TEXT("toneel"),-1,-1,1.4); }
    }
    if(T.finale>=0. && T.finale<6.5 && S.Crowd>=0) {
        const Toneel::Stage& B=Toneel::Places[S.Crowd];
        S.Gold+=Dt*110.;
        for(;S.Gold>=1.;S.Gold-=1.) {
            if(Luck.FRand()<.45f) { const int s=Luck.FRand()<.5f?-1:1; Effects.Emit(Ship+FVector(s*5.,B.y+2.2,B.z+.1),FVector(-s*Luck.FRandRange(0.f,1.4f),Luck.FRandRange(-.2f,.4f),Luck.FRandRange(4.5f,7.f)),FLinearColor(1.f,.80f,.30f,1.f),EIslandMask::Core,1.15,.05,0.,8.); }
            else Effects.Emit(Ship+FVector(Luck.FRandRange(-7.f,7.f),B.y+Luck.FRandRange(-1.f,8.f),B.z+Luck.FRandRange(5.f,5.8f)),FVector(Luck.FRandRange(-.6f,.6f),Luck.FRandRange(-.4f,.6f),-.6),Luck.FRand()<.6f?FLinearColor(1.f,.78f,.22f,1.f):Rainbow[Luck.RandRange(0,5)],EIslandMask::Paper,5.,.075,0.,1.);
        }
        if(Now>S.NextBang || S.NextBang>Now+4.) {
            S.NextBang=Now+.75; Sounds.Play(Luck.FRand()<.5f?ESound::firework_burst_1:ESound::firework_burst_2,.35,Luck.FRandRange(-.4f,.4f),1.2);
            if(S.Crowd==1) Heavens.Shells.Add({AanM(Ship+FVector(Luck.FRandRange(-20.f,20.f),Luck.FRandRange(100.f,150.f),46.),true),Now+.05,56.+Luck.FRandRange(0.f,30.f),uint32(1+Luck.RandRange(1,1<<28))});
            else { const FVector Mid(Luck.FRandRange(-3.6f,3.6f),B.y-1.,B.z+Luck.FRandRange(3.4f,4.6f)); const FLinearColor Tint=Rainbow[Luck.RandRange(0,5)]; for(int i=0;i<46;i++) { const FVector D=FVector(Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-1.f,1.f)).GetSafeNormal(); Effects.Emit(Ship+Mid,D*Luck.FRandRange(1.8f,2.4f),i%3?Tint:FLinearColor(1.f,.95f,.8f,1.f),EIslandMask::Halo,1.1,.085,0.,1.2); } }
        }
    }
}

#include "IslandToneelVolk.inl"
