#include "IslandGame.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "IslandTownsfolk.inl"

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

// Who waits in the stories and who stands at the wheel of the motorboats: people of the town, like everybody else on the island. They were test figures with
// bones of their own, and those came back torn to blades after they had been out of sight. They come after everybody else: whoever has a number keeps it.
void AIslandPilot::CrewCalls()
{
    using IslandTown::EDo;
    auto& C=Callout;
    if(C.Helped.Num()) return;
    const auto Somebody=[&](EFigure Group,int Nth,const TCHAR* Name,EDo Do) {
        const int Id=AddFolk(Group,Nth,HospitalX,HospitalY,Terrain(HospitalX,HospitalY)-30.,0.,0.,true);
        FFolk& F=Folk[Id]; F.bHeld=F.bDeck=F.bAway=F.bStays=true; F.bFaces=false; Busy(Id,int(Do)); F.Rolls=255;
        if(F.Person>=0 && Name) for(int k=0;k<int(UE_ARRAY_COUNT(IslandTown::People));k++) if(FCString::Strstr(IslandTown::People[k].Mesh,Name)) { F.Person=int16(k); Recast(Id); }
        return Id;
    };
    // In the order of the stories: the lost child, the walker, the footballer, grandpa, the cyclist, the swimmer, and she who is stuck on a boat.
    const TCHAR* const Names[]={TEXT("SM_town_sem."),TEXT("SM_town_toer."),TEXT("SM_town_luuk."),TEXT("SM_town_opa."),TEXT("SM_town_noa."),TEXT("SM_town_tom."),TEXT("SM_town_roos.")};
    for(int i=0;i<int(UE_ARRAY_COUNT(Names));i++) C.Helped.Add(Somebody(i?EFigure::Town:EFigure::Kids,6100+i,Names[i],EDo::Wave));
    for(int i=0;i<C.Helms.Num();i++) C.Helms[i].Who=Somebody(EFigure::Town,6200+i*7,nullptr,EDo::Stand);
}

// The helmsmen go where their boats go, just before everybody is drawn. Far off, or with the boat out of sight, they are not there.
void AIslandPilot::AnimateHelms()
{
    const FVector Eye=EyeIn(false);
    for(const auto& One:Callout.Helms) if(Folk.IsValidIndex(One.Who)) {
        FFolk& F=Folk[One.Who]; const FVector At=One.Seat->GetComponentLocation()*.01;
        F.bAway=F.Person<0 || !One.Seat->IsVisible() || FVector::DistSquared2D(At,Eye)>140.*140.; if(F.bAway) continue;
        F.Spot=F.Home=FVector2D(At.X,At.Y); F.Height=F.Z=F.ZEnd=At.Z; F.Face=F.Heading=One.Seat->GetComponentRotation().Yaw;
        F.Pause=F.Calm=F.RunLeft=0.; F.Off=FVector2D::ZeroVector;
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
    const bool Person=Who==Subject::Person && !Riding, bStood=C.Person->IsVisible();
    const FVector Stood=C.Person->GetRelativeLocation()*.01;          // where he was, after a step aside for what came driving (AnimateWreck)
    int Nth=-1;
    if(Person) { Nth=0; for(int i=0;i<Job.story;i++) if(StoryAt(i).guest==Subject::Person) ++Nth; }
    for(int i=0;i<C.Helped.Num();i++) if(i!=Nth) Folk[C.Helped[i]].bAway=true;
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
        Set(C.Person,Feet,Facing);
        if(C.Helped.IsValidIndex(Nth)) {
            FFolk& F=Folk[C.Helped[Nth]]; const bool bNew=F.bAway; F.bAway=F.Person<0;
            const bool bAside=bStood && FVector::DistSquared2D(Stood,Feet)<36.; const FVector2D To(bAside?Stood.X:Feet.X,bAside?Stood.Y:Feet.Y);
            if(bNew || FVector2D::Distance(F.Spot,To)>6.) { F.Spot=To; F.Face=Facing; }
            F.Spot=F.Home=F.Spot+(To-F.Spot)*FMath::Min(1.,Dt*9.); F.Face+=FMath::Clamp(FMath::FindDeltaAngleDegrees(F.Face,Facing),-200.*Dt,200.*Dt);
            F.Height=F.Z=F.ZEnd=Feet.Z; F.Heading=F.Face; F.bAct=true; F.Pause=F.Calm=F.RunLeft=0.; F.Off=FVector2D::ZeroVector;
            const uint8 Do=uint8(Done || Cord?IslandTown::EDo::Cheer:IslandTown::EDo::Wave); if(F.Does!=Do) F.Does=Do;
        }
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
