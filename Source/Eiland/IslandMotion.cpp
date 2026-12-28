#include "IslandGame.h"
#include "IslandKleinShow.h"
#include "IslandView.h"
#include "IslandPace.h"
#include "IslandPotloodShow.h"
#include "IslandBlokShow.h"
#include "IslandSpelSport.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace
{
sight::Point Metres(const FVector& At) { return {At.X*.01,At.Y*.01,At.Z*.01}; }
FVector Centimetres(const sight::Point& At) { return FVector(At.x,At.y,At.z)*100.; }
// How much of the way from one place to another is free, for a picture with a place of its own. In metres.
double FreeWay(const island::Game& G,const FVector& From,const FVector& To,double Radius)
{
    const sight::Point A{From.X,From.Y,From.Z},B{To.X,To.Y,To.Z};
    return FMath::Min(sight::Walls(G,A,B,Radius),sight::Trains(G,A,B,Radius));
}
}

// The camera goes on from the picture that is on the screen now, whoever made it, and flows back behind him.
void AIslandPilot::Handover()
{
    const FVector At=Camera->GetComponentLocation();
    const FRotator Way=Camera->GetComponentRotation();
    Chase.Adopt(Metres(At),FMath::DegreesToRadians(Way.Yaw),FMath::DegreesToRadians(Way.Pitch),Camera->FieldOfView);
}

// What is nearer than ViewClip is not drawn: so the lens sees him through a wall, a branch or a bus. Only from the place
// where the camera behind him stands; a menu, a film or a photograph shows everything.
void AIslandPilot::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    if((ViewClip>.11 || ViewClip<.09) && OutResult.Location.Equals(ClipEye,.5)) OutResult.PerspectiveNearClipPlane=float(ViewClip*100.);
}

void AIslandPilot::ChaseCamera(double Dt)
{
    const Pose& P=Game.Player();
    const bool Walking=Game.active==Foot;
    const double Fast=FMath::SmoothStep(0.,67.,FMath::Abs(P.speed)), Rush=FMath::Max(Game.boost,Game.padBoost>0.?1.:0.);
    const auto NewPicture=[&] {
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
            PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    };
    // The telescope, the rocket, the train and the capsule have pictures of their own (below). Going there and back is
    // a cut, and so is being put somewhere far away: without saying so the old picture smears over the new one.
    const int Picture=HomeLife.Scope>0. && Game.active==Foot?1:Game.space.aboard?2:Game.rail.aboard>=0?3:Game.space.trip==Spaceport::Returning?4:Game.regie.peeping?5:Goodbye()?6:0;
    const bool Other=Picture!=ChaseShot && !bPhoto;
    ChaseShot=Picture;
    // After the finish of a race the camera flows back behind him.
    if(bChaseStaged && Contest.stage!=Contest::Finished) { bChaseStaged=false; if(Dt>0.) Handover(); }
    LastRide=Game.active;
    // On a ride of the fair the picture is made in IslandParkShow.cpp. It flows in from where this one stood, and back.
    const bool Waves=Game.werf.zwaai.mine && OwnEyes.in<.02;                            // he waves to the little plane, and looks at himself from behind
    const bool Mounted=(Game.dinos.Busy() || Game.dieren.Busy() || Game.werf.Busy() || Game.dorp.Busy() || Game.tocht.Busy() || Game.regie.Busy() || Game.klein.on || Waves) && !bPhoto;            // the same for whoever sits on a dinosaur (IslandDinoShow.cpp)
    const bool Thrill=Game.fair.Busy() && !bPhoto, Drawn=Game.pencil.Busy() && !bPhoto;      // Drawn: on the line he drew himself (IslandPotloodShow.cpp)
    const bool Plays=Game.spel.busy && !bPhoto;                 // and on a toy of the play meadow (IslandSpelWeideShow.cpp)
    const FTransform Before=Camera->GetComponentTransform();
    const double Angle=Camera->FieldOfView;
    const bool Poort=BlokShow->Sprong(); bool Beside=Poort,Back=false;      // through a gate of blocks: that is a cut
    const bool Bloks=BlokShow->Lens(!bPhoto && OwnEyes.in<.02 && !Mounted && !Thrill && !Drawn && !Plays);      // on foot among the blocks (IslandBlokShow.cpp)
    if(!Bloks && BlokShow->Verlaat() && !Beside) { if(Dt>0. && Game.sound!=Cue::Reset && !bPhoto) { Handover(); Back=true; } else Beside=true; }
    if(Fair.bRiding && !Thrill) {
        Fair.bRiding=false;
        if(Dt>0. && Game.sound!=Cue::Reset && !bPhoto && FVector::Dist(Before.GetLocation()*.01,FVector(P.x,P.y,P.z+1.2))<17.) { Handover(); Back=true; }          // he stands at the gate now: that is no cut
        else Beside=true;
    }
    if(DinoShow.bRiding && !Mounted) {
        DinoShow.bRiding=false;
        if(Dt>0. && Game.sound!=Cue::Reset && !bPhoto && FVector::Dist(Before.GetLocation()*.01,FVector(P.x,P.y,P.z+1.2))<17.) { Handover(); Back=true; } else Beside=true;
    }

    if(!Plays && WeideLeft()) {
        if(Dt>0. && Game.sound!=Cue::Reset && !bPhoto && FVector::Dist(Before.GetLocation()*.01,FVector(P.x,P.y,P.z+1.2))<17.) { Handover(); Back=true; } else Beside=true;
    }
    if(PenShow->bRiding && !Drawn) {
        PenShow->bRiding=false;
        if(Dt>0. && Game.sound!=Cue::Reset && !bPhoto && FVector::Dist(Before.GetLocation()*.01,FVector(P.x,P.y,P.z+1.2))<17.) { Handover(); Back=true; } else Beside=true;
    }

    sight::Scene Around;
    Around.cut=Dt==0. || Game.sound==Cue::Reset || Poort;       // and with a cut the lens is at the new height at once
    Around.snap=Other || Beside || Back;
    Around.jolt=Wreck.Jolt;
    if(const auto* PC=Cast<APlayerController>(GetController())) {
        int32 Wide=0,High=0;
        PC->GetViewportSize(Wide,High);
        if(Wide>0 && High>0) Around.aspect=double(Wide)/High;
    }
    if(bPhoto || LaunchCam>=0. || Wreck.Show>0. || Picture) OwnEyes.Leave();
    const sight::Lens* Left=OwnSeat.Left(Game);
    OwnSeat.Hand(Game,Chase);
    if(OwnEyes.Hand(Game,Chase)) OwnSeat.Soon();
    OwnEyes.tall=1.2*HeroTall;                                   // his father looks down at him, and whoever is a giant for a moment looks over everything
    const sight::Lens Outside=Chase.Follow(Game,Around,Dt);
    // From his own seat, through his own eyes, or on the way there (IslandSeat.h).
    const sight::Lens Now=OwnSeat.Seated(Game)?SeatView(Outside):OwnEyes.View(Game,Outside,Chase.yaw,Left,Around,Around.aspect,Dt);
    const bool Within=FMath::Max(OwnSeat.in,OwnEyes.in)>.35;
    const bool Cut=Now.cut;
    if((Cut && !Thrill && !Mounted && !Drawn && !Plays && !Bloks) || Other || Beside) NewPicture();
    Camera->SetWorldLocationAndRotation(Centimetres(Now.eye),FRotator(FMath::RadiansToDegrees(Now.pitch),FMath::RadiansToDegrees(Now.yaw),FMath::RadiansToDegrees(Now.roll)));
    Camera->SetFieldOfView(float(Now.fov));
    Camera->PostProcessSettings.MotionBlurAmount=float(Walking?.1:.12+.3*Fast+.14*Rush);
    ViewClip=Now.clip;
    if(!Walking) { double Up=0.,Back=0.; Game.spel.Play().kart.Lens(OwnSeat.in,Up,Back); if(Up!=0. || Back!=0.) Camera->AddWorldOffset(FVector(-Back*FMath::Cos(Now.yaw),-Back*FMath::Sin(Now.yaw),Up)*100.); }          // up on three balloons (IslandSpelKart.h)
    WatchBang(Dt);
    StoryCamera(Dt,Cut);
    if(Rumble>.01 && !Within) {                       // in his own seat the dashboard shakes for him, never the picture
        const auto RumbleWave=[&](double Rate,double Phase) { return FMath::Sin(Game.time*Rate+Phase)*sight::Shown(Rate,Dt); };
        Camera->AddWorldOffset(Camera->GetComponentRotation().RotateVector(FVector(0.,RumbleWave(37.,0.),RumbleWave(29.,0.)+RumbleWave(43.,2.))*FMath::Min(1.,Rumble)*sight::SpiceMost*60.));
    }
    ClipEye=Camera->GetComponentLocation();
    const bool Own=Picture==0 && LaunchCam<0. && !bPhoto && Wreck.Show<=0. && !Thrill && !Mounted && !Drawn && !Plays && !Bloks;
    if(!bPerched) { PerchSort=-1; if(OwnPerch.in>0.) OwnPerch.Leave(); }          // nothing carries him any more
    bPerched=false;                                              // whoever carries him says so again in every picture
    if(Thrill) {
        FairCamera(Dt,Before,Angle);
        const Perched Sits=Game.fair.Seat();
        PerchCamera({100+int(Game.fair.on),{Sits.x,Sits.y,Sits.z},{Sits.fx,Sits.fy,Sits.fz},{Sits.ux,Sits.uy,Sits.uz},.62*FMath::Min(HeroTall,1.3),0.,false,Game.fair.on==Park::Bumpers?1.:0.},0,Dt);
    } else if(Plays) WeideCamera(Dt,Before,Angle);
    else if(Bloks) BlokShow->Kijk(Dt,Before);
    else if(Mounted && Game.dieren.Busy()) DierenCamera(Dt,Before,Angle);
    else if(Mounted && (Game.werf.Busy() || Waves)) {                       // in the plane, the crane, the net (IslandWerfShow.cpp)
        WerfCamera(Dt,Before,Angle); DinoShow.bRiding=true;
    } else if(Mounted && Game.klein.on) {                          // as small as a mouse, as big as a tower (IslandKleinShow.cpp)
        KleinCamera(Dt,Before,Angle); DinoShow.bRiding=true;
    } else if(Mounted && Game.dorp.Busy()) {                       // in the cable car, on the sledge, in the mine train (IslandDorpShow.cpp)
        DorpCamera(Dt,Before,Angle); DinoShow.bRiding=true;
    } else if(Mounted && Game.tocht.Busy()) {                      // in the mine train of the volcano, up the chimney (IslandTochtShow.cpp)
        TochtCamera(Dt,Before,Angle); DinoShow.bRiding=true;
    } else if(Mounted && Game.regie.Busy()) {                      // a story carries him (IslandRegieShow.cpp)
        RegieCamera(Dt,Before,Angle); DinoShow.bRiding=true;
    } else if(Mounted) {
        DinoCamera(Dt,Before,Angle);
        FTransform Saddle; DinoSeat(Saddle);
        const FVector At=Saddle.GetLocation()*.01,Ahead=Saddle.GetUnitAxis(EAxis::X),Up=Saddle.GetUnitAxis(EAxis::Z);
        PerchCamera({200+Game.dinos.rides,{At.X,At.Y,At.Z},{Ahead.X,Ahead.Y,Ahead.Z},{Up.X,Up.Y,Up.Z},.62*FMath::Min(HeroTall,1.3),1.},1,Dt);
    } else if(Drawn) {                                           // on what he drew himself
        PenShow->Ride(Dt,Before,Angle);
        FTransform Sits; if(PenShow->Seat(Sits)) {
            const FVector At=Sits.GetLocation()*.01,Ahead=Sits.GetUnitAxis(EAxis::X),Up=Sits.GetUnitAxis(EAxis::Z);
            PerchCamera({300+Game.pencil.rides,{At.X,At.Y,At.Z},{Ahead.X,Ahead.Y,Ahead.Z},{Up.X,Up.Y,Up.Z},.62*FMath::Min(HeroTall,1.3)},0,Dt);
        }
    }
    if(!Game.werf.Busy() && !Waves) WerfShow.bRiding=false;
    if(!Game.dorp.Busy() || bPhoto) DorpShow.bRiding=false;
    TochtUit();
    if(Picture==6 && !bPhoto) RegieCamera(Dt,Before,Angle);         // "tot morgen": the lamps in his garden
    if(KleinShow && (!Game.klein.on || bPhoto)) KleinShow->bRiding=false;
    // Through the telescope: far away comes close, and he looks around by turning it.
    if(HomeLife.Scope>0. && HomeLife.bDeep && Game.active==Foot) {
        // The periscope in his cabin looks the wrong way: down, through the water under her bow, where the dolphins play.
        const FVector Glass=AanM(FVector(LinerX,LinerY-187.,-2.6),true);
        Camera->SetWorldLocationAndRotation(Glass*100.,FRotator(FMath::RadiansToDegrees(ViewPitch)+4.,FMath::RadiansToDegrees(ViewYaw),2.*FMath::Sin(Game.time*.7)));
        Camera->SetFieldOfView(72.f);
    }
    else if(HomeLife.Scope>0. && Game.active==Foot) {
        Camera->SetWorldLocationAndRotation(WorldPoint(P)+FVector(0.,0.,124.)+FRotator(0.,FMath::RadiansToDegrees(ViewYaw),0.).Vector()*70.,FRotator(FMath::RadiansToDegrees(ViewPitch)+6.,FMath::RadiansToDegrees(ViewYaw),0.));
        Camera->SetFieldOfView(13.f);
    }
    // In the rocket and in the capsule: from his seat, and from outside when there is most to see there (IslandRaketShow.cpp).
    if(!bPhoto || !Game.space.Hidden()) RaketCamera(Dt);
    RuimteCamera(Dt);                                                                  // at the station and on the moon (IslandRuimteShow.cpp)
    // In the train: from behind and above his carriage, or from his own seat at the window (IslandRailShow.cpp).
    if(Game.rail.aboard>=0 && !bPhoto) RailCamera(Dt,Cut || Other);
    LaunchCamera(Dt);
    if(!Own && OwnPerch.in<=0. && !(Mounted && Game.klein.on)) ViewClip=.1;
    KleinPalm(Dt);                                               // somebody as small as a mouse on his hand (IslandKleinReusShow.cpp)
    PenShow->Above(Dt,Own,1.-FMath::SmoothStep(0.,1.,FMath::Max3(OwnSeat.in,OwnEyes.in,OwnPerch.in)),Cut || Other || Beside);      // on the way to his own eyes it comes down along with them
    VeilAspect=Around.aspect;
    { PACE(DrawVeil); DrawVeil(Dt,Own && !Within); }             // from inside nothing has to make way
    { PACE(Growth); UpdateGrowth(Dt,Own && !Within); }
    { PACE(Noord); UpdateNoord(Dt); }
    // The photographer of the test tour stands wherever the picture is best.
    if(bPhoto) {
        Camera->SetWorldLocationAndRotation(PhotoEye,(PhotoAim-PhotoEye).Rotation());
        Camera->SetFieldOfView(62.f);
    }
}

// Moments with a picture of their own: somebody is talking to him, the grid before a race, and the finish.
void AIslandPilot::StoryCamera(double Dt,bool Cut)
{
    const Pose& P=Game.Player();
    auto& L=Lore;
    const FVector Was=Camera->GetComponentLocation()*.01;
    const FQuat Old=Camera->GetComponentQuat();
    const FVector Me(P.x,P.y,P.z+1.2);
    const auto Blend=[&](const FVector& Eye,const FVector& Aim,double Fov,double K) {
        Camera->SetWorldLocationAndRotation(FMath::Lerp(Was,Eye,K)*100.,FQuat::Slerp(Old,(Aim-Eye).Rotation().Quaternion(),K));
        Camera->SetFieldOfView(float(FMath::Lerp(double(Camera->FieldOfView),Fov,K)));
    };
    const FVector They=L.TalkAt+FVector(0.,0.,1.5);
    const double Away=FVector::Dist2D(Me,They);
    const bool Chat=bStory && !bPhoto && L.WordsTime>0. && L.Speaker!=island::Who::None && L.Speaker!=island::Who::Flip && Game.active==Foot && !Game.Swimming() &&
        !Game.airborne && FMath::Abs(P.speed)<1.4 && CameraWait<=0. && Away<9. && Away>.8;
    const FVector Way=(They-Me).GetSafeNormal2D();
    const auto Beside=[&](double Hand) { return Me-Way*(1.5+.1*Away)+FVector(-Way.Y,Way.X,0.)*Hand*(1.35+.16*Away)+FVector(0.,0.,.55); };
    if(L.Talk<=0. && Chat) {
        // On the side where the camera is already, unless there is a wall there and not on the other side.
        L.TalkSide=FVector::CrossProduct(They-Me,Was-Me).Z>0.?1.:-1.;
        if(FreeWay(Game,Me,Beside(L.TalkSide),.2)<1. && FreeWay(Game,Me,Beside(-L.TalkSide),.2)>=1.) L.TalkSide=-L.TalkSide;
        ChaseClear=1.;
    }
    L.Talk=Cut?0.:island::Approach(L.Talk,Chat?1.:0.,Dt*(Chat?.8:1.1));
    if(L.Talk>0.) {
        // Both of them in the picture, over his shoulder and a little from the side. When something comes in
        // between it goes back behind him, and it does not jump.
        const FVector Eye=Beside(L.TalkSide);
        ChaseClear=Approach(ChaseClear,FreeWay(Game,Me,Eye,.2)>=1.?1.:0.,Dt*1.5);
        const double K=FMath::SmoothStep(0.,1.,FMath::Min(L.Talk,ChaseClear));
        Blend(Eye,FMath::Lerp(Me,They,.72)+FVector(0.,0.,.02),50.,K);
        ViewClip=FMath::Lerp(ViewClip,.1,K);
    }
    if(Contest.stage==island::Contest::Grid && Contest.arena!=island::Arena::Sky) {
        // Low along the noses of the field, and round to behind him.
        const double T=FMath::Clamp(Contest.since/island::Contest::GridTime,0.,1.), K=FMath::SmoothStep(.66,1.,T);
        ViewClip=.1;
        const double Long=FMath::Max(4.,Game.Ride().length);
        const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Ahead.Y,Ahead.X,0.);
        const FVector Eye=Me+Ahead*FMath::Lerp(Long*6.2,Long*1.3,T)+Side*FMath::Lerp(-Long*1.4,Long*1.7,T)+FVector(0.,0.,FMath::Lerp(2.6,.5,T));
        const FVector Aim=Me+Ahead*FMath::Lerp(Long*3.,0.,T)-FVector(0.,0.,.6);
        Camera->SetWorldLocationAndRotation(FMath::Lerp(Eye,Was,K)*100.,FQuat::Slerp((Aim-Eye).Rotation().Quaternion(),Old,K));
        Camera->SetFieldOfView(float(FMath::Lerp(56.,double(Camera->FieldOfView),K)));
        ViewYaw=P.yaw;
    } else if(Contest.stage==island::Contest::Finished && Contest.arena!=island::Arena::Sky) {
        const double K=FMath::SmoothStep(.2,1.8,Contest.since), A=P.yaw+PI+.45*Contest.since, Long=FMath::Max(4.,Game.Ride().length);
        FVector Eye=Me+FVector(FMath::Cos(A),FMath::Sin(A),0.)*Long*2.+FVector(0.,0.,1.6);
        Eye.Z=FMath::Max(Eye.Z,island::Surface(Eye.X,Eye.Y)+.7);
        // A stand or a wall on its way round him: closer past it, and out again.
        const double Free=FMath::Max(.4,FreeWay(Game,Me,Eye,.25));
        ChaseClear=K<=0. || Cut?Free:Free<ChaseClear?ChaseClear+(Free-ChaseClear)*sight::Part(12.,Dt):ChaseClear+(Free-ChaseClear)*sight::Part(2.5,Dt);
        Blend(FMath::Lerp(Me,Eye,ChaseClear),Me-FVector(0.,0.,.3),62.,K);
        bChaseStaged=true; ViewClip=.1;
    }
    SamenPodium(Dt);                               // with friends: how the others come in, and a cup for everybody
}

void AIslandPilot::TrackTyres(double Dt)
{
    for(auto& Particle:Mist) {
        if(Particle.Age>=.83) continue;
        Particle.Age+=Dt;
        if(Particle.Age>=.83 || Game.sound==Cue::Reset) {
            Particle.Quad->SetVisibility(false); Particle.Age=1.; continue;
        }
        const double T=Particle.Age/.83;
        const FVector Centre=Particle.Origin+FVector(-19.*T,34.*T,95.*T);
        Particle.Quad->SetRelativeLocationAndRotation(Centre,
            FRotationMatrix::MakeFromZ(Camera->GetComponentLocation()-Centre).Rotator());
        Particle.Quad->SetRelativeScale3D(FVector(1.4+3.9*T));
        Particle.Shader->SetScalarParameterValue(TEXT("Density"),Particle.Power*(1.-T)*(1.-T));
        Particle.Quad->SetVisibility(true);
    }
    // Every wheel that really slides or spins leaves its own rubber behind.
    const Chassis& Car=Game.motion.chassis;
    const bool Runs=Game.Driving() && !Game.airborne && Dt>0. && Game.sound!=Cue::Reset;
    const Pose& P=Game.Player();
    const Undercart& Under=UndercartOf(Game.Ride());
    const double X=FMath::Cos(P.yaw),Y=FMath::Sin(P.yaw);
    const FRig* Rig=RigOf(Game.active);
    const bool Bike=Rig && Rig->Fork;                       // two wheels in one line
    for(int i=0;i<6;i++) {
        const double Beside=Bike?0.:Under.b[i];
        if(!Runs || i>=Under.wheels || (Bike && i%2) || Car.slide[i]<.32 || Car.load[i]<.4) { bTracing[i]=false; continue; }
        FVector At(P.x+X*Under.a[i]-Y*Beside,P.y+Y*Under.a[i]+X*Beside,Car.ground[i]);
        // Rubber on the road. In grass and sand the wheels dig a track and throw up earth instead of smoke.
        const bool Firm=!Game.paved || Game.paved(At.X,At.Y,At.Z);
        At.Z+=Firm?RoadDeck.Rise(At.X,At.Y,At.Z)+.012:.012;
        const FVector D=At-LastTracks[i];
        const bool Known=bTracing[i] && D.Size()<7.;
        if(Known && D.Size()<.43) continue;
        bTracing[i]=true;
        LastTracks[i]=At;
        if(!Known) {
            if(FMath::Abs(Car.speed[i])<3.) continue;
        } else if(Car.grip[i<4?i:i-2]>.2) {
            // A strip of rubber that runs into the one before it (Tools/Tread.py). The oldest ones wear away in four steps.
            auto& Row=Firm?Skids:Ruts;
            const int Now=(Firm?TrackIndex++:RutIndex++)%Row.Num();
            const auto Say=[&Row](int k,int Which,double Value,bool bOnlyLess=false) {
                auto* Strip=CastChecked<UPrimitiveComponent>(Row[k%Row.Num()]);
                const auto& Has=Strip->GetCustomPrimitiveData().Data;
                if(!bOnlyLess || (Has.IsValidIndex(Which) && Has[Which]>Value)) Strip->SetCustomPrimitiveDataFloat(Which,float(Value));
            };
            const double Long=D.Size()+.14, Power=FMath::Clamp((Car.slide[i]-.2)*1.5,.3,1.)*(Firm?.80:.46);
            Row[Now]->SetRelativeLocationAndRotation((At-D*.5)*100.,D.Rotation());
            Row[Now]->SetRelativeScale3D(FVector(Long,Bike?.17:.27,1.));
            Say(Now,0,Power); Say(Now,1,Long);
            for(int k=1;k<=4;k++) Say(Now+k*8,0,.14*k*(Firm?.80:.46),true);
            Row[Now]->SetVisibility(true);
        }
        if(!Firm) continue;
        auto& Particle=Mist[Puff++%48];
        Particle.Age=0.;
        Particle.Power=.41*Car.slide[i];
        Particle.Origin=At*100.+FVector(0,0,24.);
    }
}
