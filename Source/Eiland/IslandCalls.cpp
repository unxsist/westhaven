#include "IslandGame.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace
{
void Show(USceneComponent* Obj,bool Visible)
{
    if(Obj && Obj->IsVisible()!=Visible) Obj->SetVisibility(Visible,true);
}
void Set(USceneComponent* Obj,const FVector& Metres,double YawDegrees=0.,double Scale=1.)
{
    Obj->SetRelativeLocationAndRotation(Metres*100.,FRotator(0.,YawDegrees,0.));
    Obj->SetRelativeScale3D(FVector(Scale));
}
}

// Emergency calls in the world: whoever waits at the scene, what rides along afterwards,
// and the beam of light over the place to go next.
void AIslandPilot::UpdateCalls(double Dt)
{
    auto& C=Callout;
    if(!C.Arrow) return;
    const Call& Job=Game.call;
    const double T=Game.time;
    const bool On=Job.stage>0 && Job.story>=0;
    const Story& Tale=StoryAt(On?Job.story:0);
    const Subject Who=On?Tale.guest:Subject::None;
    const Pose& P=Game.Player();
    const bool Riding=On && Job.stage==3, Done=On && Job.stage==4;
    const bool Busy=On && Job.stage==2;
    const bool Hoist=On && Tale.task==Task::Hoist;
    const bool Ladder=On && Tale.service==Service::Fire && Tale.task==Task::Stay;
    const FVector Here(P.x,P.y,P.z);
    const FVector Scene(Job.scene.x,Job.scene.y,Job.scene.z);
    FVector At(Job.guest.x,Job.guest.y,Job.guest.z);
    if(Done && Tale.deliver) At=FVector(Job.goal.x+2.6,Job.goal.y+2.2,Job.goal.z);
    const double Facing=FMath::RadiansToDegrees(FMath::Atan2(P.y-At.Y,P.x-At.X));
    const double Roof=Game.active==Foot?1.9:FMath::Max(1.2,Game.Ride().beacon[2]+.15);
    const double Bob=FMath::Sin(T*2.4);

    // People wait, wave and step in. Over water they stand on a little raft and go up the rope.
    const bool Person=Who==Subject::Person && !Riding;
    Show(C.Person,Person);
    Show(C.Raft,Hoist && !Done);
    bool Cord=false;
    FVector CordEnd=At;
    if(Person) {
        FVector Feet=At;
        if(Hoist && !Done) {
            Feet.Z=Job.scene.z+.36+WaterTop(Scene);
            if(Busy) { Feet.Z=FMath::Lerp(Feet.Z,P.z-2.2,FMath::Clamp(Job.busy*1.1,0.,1.)); Cord=true; CordEnd=Feet+FVector(0,0,1.7); }
        }
        Set(C.Person,Feet,Facing,Tale.service==Service::Police && Tale.ride==Kind::Car?.78:1.);
    }
    if(Hoist && !Done) Set(C.Raft,FVector(Scene.X,Scene.Y,Job.scene.z+WaterTop(Scene)),T*6.);

    // The giant duck rides on the roof all the way home.
    Show(C.Duck,Who==Subject::Duck);
    if(Who==Subject::Duck) {
        const FVector Seat=Riding?Here+FVector(0,0,Roof+.1+.04*Bob):At+FVector(0,0,.1+.12*FMath::Abs(Bob));
        Set(C.Duck,Seat,Riding?FMath::RadiansToDegrees(P.yaw)+8.*Bob:Facing,Riding?1.5:2.2);
    }

    // The toy car keeps running until he reaches it, then it spins on the spot.
    Show(C.Toycar,Who==Subject::Toycar);
    if(Who==Subject::Toycar) {
        C.Wheel=Done?C.Wheel+Dt*320.:FMath::RadiansToDegrees(Job.guest.yaw);
        C.Toycar->SetRelativeLocationAndRotation(At*100.,FRotator(0.,C.Wheel,0.));
    }

    // Balls: the match ball goes in the boot, the beach ball sits in a tree for the ladder.
    const bool Match=Who==Subject::Ball && !Ladder && !Riding;
    Show(C.Football,Match);
    if(Match) Set(C.Football,At+FVector(0,0,.75+(Done?.5*FMath::Abs(FMath::Sin(T*5.)):0.)),T*40.,2.4);
    Show(C.TreeTop,Ladder);
    Show(C.BeachBall,Ladder);
    if(Ladder) {
        Set(C.TreeTop,Scene);
        const FVector Stuck=Scene+FVector(.6,-.4,Done?.6:6.9-FMath::Clamp(Job.busy,0.,1.)*.4);
        Set(C.BeachBall,Stuck,T*(Done?60.:9.),1.5);
        if(Busy) { Cord=true; CordEnd=Stuck; }
    }

    // Whatever is burning. The flames themselves come from the fire of the call.
    int Burning=-1;
    if(On && Tale.task==Task::Douse) {
        Burning=0;
        for(int i=0;i<Job.story;i++) if(StoryAt(i).task==Task::Douse) ++Burning;
    }
    Show(C.Bin,Burning==0);
    Show(C.Camp,Burning==1);
    Show(C.Bales,Burning>=2);
    if(Burning==0) Set(C.Bin,Scene,35.,1.7);
    if(Burning==1) Set(C.Camp,Scene,0.,2.4);
    if(Burning>=2) Set(C.Bales,Scene,20.);

    Show(C.Balloon,Who==Subject::Balloon);
    if(Who==Subject::Balloon) {
        const double Sink=Done?FMath::Clamp((5.-Job.done)/5.,0.,1.)*40.:0.;
        Set(C.Balloon,At+FVector(4.*FMath::Sin(T*.31),4.*FMath::Cos(T*.27),1.2*Bob-Sink),T*4.);
    }

    // The winch line of the helicopter, or the ladder of the fire engine.
    Show(C.Line,Cord);
    if(Cord) {
        const FVector Top=Here+FVector(0,0,Hoist?-.4:Roof);
        const FVector Span=CordEnd-Top;
        C.Line->SetRelativeLocationAndRotation((Top+Span*.5)*100.,FRotationMatrix::MakeFromZ(Span).Rotator());
        C.Line->SetRelativeScale3D(FVector(Hoist?.05:.22,Hoist?.05:.22,Span.Size()));
    }

    // The way there is shown by the arrows on the road and the pillar of light (IslandTale.cpp).
    for(auto* Beam:C.Beam) Show(Beam,false);
    Show(C.Arrow,false);
}
