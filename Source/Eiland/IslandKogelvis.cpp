// The puffer fish in the aquarium of his living room. It swims along the glass with him, looks him in the eyes, startles when he comes running, eats what he throws in,
// and after the third meal it is as round as a ball, floats to the top, has the hiccups, and shoots through its tank like a balloon somebody let go of.
#include "IslandGame.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace
{
// Its water, in metres of the house: the glass is at y 7.16.
constexpr double Left=4.72,Right=10.08,Low=1.02,High=3.02,Lane=7.44;
}

// Somebody throws a handful in.
void AIslandPilot::FeedBol(const FVector& At,double Loud)
{
    auto& B=Thuiswerk->Bol;
    const double X=FMath::Clamp(At.X-Thuiswerk->Base.X,Left+.5,Right-.5);
    if(Loud>0.) { Sounds.Play(ESound::leaf_burst,.3*Loud,0.,1.7); Sounds.Play(ESound::splash_small,.18*Loud,0.,1.8); }
    if(B.Round>0. || B.Zoom>0.) { if(Loud>0.) Sounds.Play(ESound::boing,.3*Loud,0.,.8); B.Vel.Z+=.8; B.Vel.X+=Effects.Random.FRandRange(-1.2f,1.2f); return; }        // full is full
    B.Meals++;
    for(int i=0;i<6 && B.Flakes.Num()<12;i++) B.Flakes.Add({X+Effects.Random.FRandRange(-.55f,.55f),3.2+.06*i,Effects.Random.FRandRange(0.f,6.f)});
}

void AIslandPilot::AnimateBol(double Dt,const FVector& Eye)
{
    FThuis& T=*Thuiswerk; auto& B=T.Bol;
    if(!B.Body) return;
    const bool Seen=Eye.X>-9. && Eye.X<24. && Eye.Y>-12. && Eye.Y<9. && Eye.Z>-.5 && Eye.Z<5.2;
    if(!Seen && Dt>0.) return;
    auto& Luck=Effects.Random;
    const Pose& P=Game.Player();
    const double Now=Game.time, Loud=FMath::Clamp(1.1-FVector::Dist(Eye,FVector(B.At.X,7.1,B.At.Z))/9.,0.,1.);
    const auto Hear=[&](ESound Which,double Gain,double Rate) { if(Loud>0. && Dt>0.) Sounds.Play(Which,Gain*Loud,0.,Rate); };
    const auto Bubble=[&](const FVector& At,double Size,double Out=0.) {
        Effects.Emit(T.Base+At,FVector(Out+Luck.FRandRange(-.08f,.08f),Luck.FRandRange(-.03f,.03f),Luck.FRandRange(.35f,.6f)),{.75f,.93f,1.f,.75f},EIslandMask::Halo,FMath::Clamp((3.2-At.Z)/.5,.25,3.),Size,.004,0.); };
    // ---- Who stands before the glass: he, or a friend who is nearer.
    double Near=4.6; FVector Who(B.At.X,2.,1.4); bool bSomebody=false;
    const auto Look=[&](const FVector& World,bool bHe) {
        const FVector At=World-T.Base;
        if(At.Y>7.2 || At.Z<-.4 || At.Z>3.4) return;
        const double D=FMath::Sqrt(FMath::Square(At.X-FMath::Clamp(At.X,Left,Right))+FMath::Square(7.1-At.Y));
        if(D<Near) { Near=D; Who=At+FVector(0.,0.,1.25); bSomebody=true; if(bHe) B.Rush=FMath::Abs(P.speed); }
    };
    B.Rush=0.;
    if(Game.active==Foot) Look(FVector(P.x,P.y,P.z),true);
    for(const FOther& Mate:HomeOthers) Look(Mate.At,false);
    if(Dt>0.) {
        // ---- What it wants.
        FVector Aim(7.4+2.2*FMath::Sin(Now*.23)+.4*FMath::Sin(Now*.71),0.,2.+.45*FMath::Sin(Now*.41)); double Haste=1.1;
        if(bSomebody) { Aim=FVector(Who.X+.12*FMath::Sin(Now*1.3),0.,Who.Z+.35+.05*FMath::Sin(Now*2.1)); Haste=2.6; }
        // He comes running up to the glass: startled, round for a moment, and then it has to laugh about it.
        if(B.Rush>3.6 && Near<1.5 && Now>B.NextFright && B.Round<=0. && B.Zoom<=0.) { B.NextFright=Now+5.; B.Fright=.9; B.Vel+=FVector((B.At.X<Who.X?-1.:1.)*1.6,0.,.7); Hear(ESound::boing,.3,1.5); Hear(ESound::bubbles,.25,1.4); for(int i=0;i<6;i++) Bubble(FVector(B.At.X,Lane,B.At.Z+.1),.014); }
        B.Fright=FMath::Max(0.,B.Fright-Dt);
        // ---- Its food, that sinks and sways.
        int Next=INDEX_NONE; double Best=99.;
        for(int i=B.Flakes.Num()-1;i>=0;i--) {
            auto& F=B.Flakes[i]; F.Z-=Dt*(F.Z>3.1?.5:.17); F.X+=Dt*.09*FMath::Sin(Now*2.3+F.Turn);
            const double D=FMath::Sqrt(FMath::Square(F.X-B.At.X)+FMath::Square(F.Z-B.At.Z));
            if(D<.24 && B.Round<=0. && B.Zoom<=0.) {
                B.Flakes.RemoveAtSwap(i); B.Bite=.22; B.Full=FMath::Min(1.,B.Full+.14); Hear(ESound::pop,.35,1.5+.12*(B.Eaten%6)+.1*Luck.FRand()); B.Eaten++; Bubble(FVector(B.At.X+.16*B.Way,Lane,B.At.Z+.05),.010);
                if(B.Flakes.IsEmpty()) {
                    if(B.Meals%3==0) { B.Round=3.4; B.NextHiccup=Now+.7; Hear(ESound::boing,.5,.62); Hear(ESound::bubbles,.4,.8); B.Laps++; }
                    else { Hear(ESound::dino_burp,.4,B.Meals%3==2?1.55:2.1); for(int k=0;k<(B.Meals%3==2?9:3);k++) Bubble(FVector(B.At.X+.18*B.Way,Lane,B.At.Z+.03*k*.3),.012+.004*k); }
                }
                Next=INDEX_NONE; Best=99.; continue;
            }
            if(F.Z<Low-.15) { B.Flakes.RemoveAtSwap(i); Next=INDEX_NONE; Best=99.; continue; }
            if(F.Z<3.05 && D<Best) { Best=D; Next=i; }
        }
        if(Next!=INDEX_NONE && B.Flakes.IsValidIndex(Next)) { Aim=FVector(B.Flakes[Next].X,0.,B.Flakes[Next].Z); Haste=5.5; }
        B.Bite=FMath::Max(0.,B.Bite-Dt); B.Full=FMath::Max(0.,B.Full-Dt*.018);
        // ---- Swimming.
        if(B.Zoom>0.) {
            const double Was=B.Zoom; B.Zoom-=Dt; B.Heading+=Dt*(5.5*FMath::Sin(Now*6.1)+3.7*FMath::Sin(Now*10.7)+2.);
            const double V=3.9*FMath::Clamp(.25+B.Zoom/1.8,0.,1.); B.Vel=FVector(FMath::Cos(B.Heading),0.,FMath::Sin(B.Heading))*V;
            Bubble(FVector(B.At.X-.2*FMath::Cos(B.Heading),Lane,B.At.Z-.2*FMath::Sin(B.Heading)),.013,-.5*FMath::Cos(B.Heading));
            if(FMath::FloorToInt(Was/.11)!=FMath::FloorToInt(B.Zoom/.11)) Hear(ESound::dino_burp,.16,1.5+.6*B.Zoom);
            if(B.Zoom<=0.) { B.Dizzy=2.2; B.Full=0.; Hear(ESound::dino_hiccup,.4,1.7); Hear(ESound::kids_yay,.2,1.25); }
        }
        else if(B.Round>0.) {
            B.Round-=Dt; const FVector Up(FMath::Clamp(B.At.X,Left+1.,Right-1.),0.,High-.22);
            B.Vel+=((Up-B.At)*1.5-B.Vel*2.1)*Dt; B.At.Y=0.;
            if(Now>B.NextHiccup) { B.NextHiccup=Now+.8; B.Vel.Z-=.7; B.Hic=.2; Hear(ESound::dino_hiccup,.4,1.75); Bubble(FVector(B.At.X+.3*B.Way,Lane,B.At.Z),.022); }
            if(B.Round<=0.) { B.Zoom=1.8; B.Heading=B.Way>0.?.4:PI-.4; Hear(ESound::boost_whoosh,.45,1.7); Hear(ESound::dino_burp,.5,1.3); }
        }
        else {
            FVector Pull=(Aim-B.At)*(Haste*2.2)-B.Vel*(2.6+Haste*.3); Pull.Y=0.;
            B.Vel+=Pull.GetClampedToMaxSize(9.)*Dt; B.Vel=B.Vel.GetClampedToMaxSize(B.Dizzy>0.?.5:1.1+Haste*.32);
        }
        B.Dizzy=FMath::Max(0.,B.Dizzy-Dt); B.Hic=FMath::Max(0.,B.Hic-Dt);
        B.At+=B.Vel*Dt;
        // The glass and the sand push back.
        const double Fat=.18+.16*B.Puff;
        const auto Wall=[&](double& X,double& V,double A,double C) { if(X<A || X>C) { X=FMath::Clamp(X,A,C); if(FMath::Abs(V)>1.4) { Hear(ESound::boing,.16,1.7); B.Heading+=PI*.7; } V*=-.6; } };
        Wall(B.At.X,B.Vel.X,Left+Fat,Right-Fat); Wall(B.At.Z,B.Vel.Z,Low+Fat*.6,High+.12-Fat);
        const double Wants=B.Round>0.?1.:B.Zoom>0.?FMath::Clamp(B.Zoom/1.8,0.,1.):B.Fright>.25?.62:0.;
        B.Swell+=((Wants-B.Puff)*(Wants>B.Puff?150.:60.)-B.Swell*13.)*Dt; B.Puff=FMath::Clamp(B.Puff+B.Swell*Dt,-.05,1.18);
        // It turns by way of the glass, never with its back to him. 0 is along x, -90 to him, -180 back.
        double Turn=-90.;
        if(FMath::Abs(B.Vel.X)>.3) { Turn=B.Vel.X>0.?-12.:-168.; B.Way=B.Vel.X>0.?1.:-1.; }
        else if(bSomebody) Turn=FMath::Clamp(-90.+38.*(Who.X-B.At.X),-150.,-30.);
        B.Yaw+=(Turn-B.Yaw)*FMath::Min(1.,Dt*7.);
        B.Beat+=Dt*(5.+9.*FMath::Min(2.,B.Vel.Size()));
    }
    // ---- Drawing it.
    const double Wide=1.+.16*B.Full+.72*B.Puff, Squash=1.+.12*FMath::Sin(B.Hic*31.)*(B.Hic>0.?1.:0.);
    const FVector Mid=T.Base+FVector(B.At.X,Lane+.15*FMath::Max(0.,B.Puff),B.At.Z);
    const double Pitch=B.Zoom>0.?FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FMath::Sin(B.Heading),-1.,1.))),-80.,80.):FMath::Clamp(B.Vel.Z*26.,-32.,32.);
    const double Roll=(B.Dizzy>0.?28.*FMath::Sin(Now*5.)*FMath::Min(1.,B.Dizzy):0.)+(B.Round>0.?9.*FMath::Sin(Now*3.4):0.)+(B.Zoom>0.?300.*FMath::Sin(Now*4.):0.)+4.*FMath::Sin(B.Beat*.5);
    const FQuat Turned=FRotator(Pitch,B.Yaw,Roll).Quaternion();
    const auto Place=[&](UStaticMeshComponent* Part,const FVector& Local,const FQuat& Own,const FVector& Size) { if(Part) Part->SetRelativeTransform(FTransform(Turned*Own,(Mid+Turned.RotateVector(Local*Wide))*100.,Size)); };
    Place(B.Body,FVector::ZeroVector,FQuat::Identity,FVector(Wide,Wide*Squash,Wide/Squash));
    Place(B.Spines,FVector::ZeroVector,FQuat::Identity,FVector(Wide*(.74+.31*FMath::Max(0.,B.Puff))));
    const FVector Ahead=Turned.GetForwardVector(), To=bSomebody?(T.Base+Who-Mid).GetSafeNormal():Ahead;
    const double Blink=FMath::Fmod(Now,3.7)<.12?.12:1., Stare=1.+.28*FMath::Max(0.,B.Puff)+(B.Fright>0.?.25:0.);
    for(int i=0;i<2;i++) {
        const double Side=i?1.:-1.;
        if(B.Eyes[i]) {
            FQuat Sees=(Ahead*.7+Turned.GetRightVector()*Side*.55+To*.9).GetSafeNormal().ToOrientationQuat();
            if(B.Dizzy>0.) Sees=Turned*FRotator(38.*FMath::Sin(Now*9.+i*2.),Side*24.+38.*FMath::Cos(Now*9.+i*2.),0.).Quaternion();
            B.Eyes[i]->SetRelativeTransform(FTransform(Sees,(Mid+Turned.RotateVector(FVector(.108,Side*.088,.062)*Wide))*100.,FVector(Stare,Stare,Stare*Blink)));
        }
        const double Flap=(B.Puff>.4?70.:34.)+(B.Puff>.4?22.:26.)*FMath::Sin(B.Puff>.4?Now*24.:B.Beat*1.3+i*.4);
        Place(B.Fins[i],FVector(-.012,Side*.150,-.018),FRotator(0.,-Side*Flap,0.).Quaternion(),FVector(1.));
    }
    Place(B.Tail,FVector(-.180,0.,.004),FRotator(0.,24.*FMath::Sin(B.Beat),0.).Quaternion(),FVector(1.));
    const double Open=B.Bite>0.?1.:B.Zoom>0.?.8:B.Hic>0.?.9:B.Fright>0.?.7:.18+.12*FMath::Sin(Now*2.4);
    Place(B.Mouth,FVector(.166,0.,-.026),FQuat::Identity,FVector(1.,.62+.5*Open,.45+1.1*Open));
    if(B.Food) {
        TArray<FTransform> Draw;
        for(int i=0;i<12;i++) {
            const bool bIs=B.Flakes.IsValidIndex(i) && B.Flakes[i].Z<3.24;
            const FVector At=bIs?T.Base+FVector(B.Flakes[i].X,Lane+.02*FMath::Sin(B.Flakes[i].Turn),B.Flakes[i].Z):Mid;
            Draw.Add(FTransform(bIs?FRotator(40.*FMath::Sin(Now*3.+B.Flakes[i].Turn),57.*B.Flakes[i].Turn,30.*FMath::Cos(Now*2.6+B.Flakes[i].Turn)):FRotator::ZeroRotator,At*100.,FVector(bIs?1.:.001)));
        }
        if(B.Food->GetInstanceCount()!=12) { B.Food->ClearInstances(); B.Food->AddInstances(Draw,false,true,false); }
        else if(!B.Flakes.IsEmpty() || B.bFood) B.Food->BatchUpdateInstancesTransforms(0,Draw,true,true,false);
        B.bFood=!B.Flakes.IsEmpty();
    }
}
