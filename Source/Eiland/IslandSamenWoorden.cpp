// Once a picture: everybody's own things talk with those on the other islands (IslandSamenWoord.h for the line, IslandSamenBrug.h for who is on it).
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"
#include "Camera/CameraComponent.h"

using namespace island;

void AIslandPilot::SamenWords(double Dt)
{
    FSamen& S=*Samen; Words& W=Game.words;
    const uint8 Was=W.who; Carry(W,S.Link,S.Clock); if(!S.Link.In()) W.clock=Game.time;
    TArray<samenbrug::FPlace> All;
    for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; S.Link.In() && B.bHere && B.bKnown && B.Size>.5 && !(B.Now.flags&samen::Flag::Hides) && !B.Now.guise)
        All.Add({i,B.Real,samenbrug::YawOf(B.Raw),B.Now.mode==samen::Mode::Foot,FVector(B.Raw.x,B.Raw.y,B.Raw.z)});
    samenbrug::Sparks(*this,W,bank::On()); samenbrug::Yard(*this,W,All); samenbrug::House(*this,W,All); samenbrug::Doors(*this,W,All); samenbrug::Bridges(*this,W,All); samenbrug::Animals(*this,W,S.NextAnimal); samenbrug::Pencil(*this,W,uint8(W.who&~Was),uint8(Was&~W.who));
    HeldSamen(Dt);                                             // his suit and theirs (IslandHeldVriend.cpp)
    // One traffic for all who are near each other: who sits in one car sees the same red taxi (IslandSamenVerkeer.h).
    static std::vector<Verkeer::Friend> Near; Near.clear();
    if(W.on) for(int i=0;i<samen::Most;i++) if(const auto& F=Game.company.all[size_t(i)]; F.here) {
        Verkeer::Friend One; One.who=i; One.p.x=F.x; One.p.y=F.y; One.p.z=F.z; One.p.yaw=F.yaw; One.p.speed=F.vx*FMath::Cos(F.yaw)+F.vy*FMath::Sin(F.yaw);
        One.foot=!F.rides; One.halfL=F.rides?F.length*.5:.3; One.halfW=F.rides?F.width*.5:.3; One.road=!F.aloft && !F.swims; One.host=F.guest?int(S.Buddies[i].Now.host):-1; Near.push_back(One);
    }
    const FVector Lens1=Camera->GetComponentLocation()*.01; const bool bStands=InMenu() || LaunchCam>=0.;
    S.Road.Step(Game,Roads,Near,{Lens1.X,Lens1.Y,Lens1.Z,FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw),FMath::DegreesToRadians(Camera->FieldOfView*.5)},Dt,bStands);
    // The stage stands in the middle of the street: the traffic waits for it.
    if(W.on && Contest.Podium()>=0. && Contest.Line().kind==Kind::Car) { const FTransform Stage=SamenStage(); Pose At; At.x=Stage.GetLocation().X; At.y=Stage.GetLocation().Y; At.z=Stage.GetLocation().Z; At.yaw=FMath::DegreesToRadians(Stage.Rotator().Yaw); Roads.others.push_back({At,2.2,4.2,false}); }
    for(const Pose& B:S.Road.bangs) { double Pan=0.; const double Loud=SamenNear(FVector(B.x,B.y,B.z),90.,Pan); if(Loud>.02) Sounds.Play(ESound::crunch_small,.5*Loud,Pan,.9); }
    S.Road.bangs.clear();
    if(!bStands) S.Rommel.Step(Game,Dt);
    S.Beesten.Step(Game,Dt,bStands);
}

bool AIslandPilot::SamenLift(FName Lift,double& Above) const
{
    if(!Game.words.on || Game.company.Alone()) return false;
    for(const auto& R:Game.chutes) if(R.lift && Lift==FName(R.id)) { 
        double Z=0.; const Pose& P=Game.Player(); const int Who1=Game.company.InLift(R,Z); if(Who1<0) return false;
        // He only stands there, and he himself comes to the lift: then it is for him.
        if(FMath::Abs(Game.company.all[size_t(Who1)].vz)<.2 && FMath::Square(R.line.front().x-P.x)+FMath::Square(R.line.front().y-P.y)<4.5*4.5 && FMath::Abs(Z-P.z)>1.) return false;
        Above=Z-P.z; return true;
    }
    return false;
}
