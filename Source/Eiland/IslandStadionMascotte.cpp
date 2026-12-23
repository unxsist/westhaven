// The zebra of the stadium as it is seen and heard. Where it goes and what it does is decided in IslandMascotte.cpp; its body is made alive like that of a
// friend (EnlivenMate), so that its palm really meets his in a high five, and it hugs, dances and goes in the picture with him (IslandDuo.h).
#include "IslandStadionShow.h"
#include "IslandGame.h"
#include "IslandMascotte.h"
#include "IslandSamenGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"

using namespace island;

struct FStadionShow::FMascot
{
    AIslandPilot::FPuppet Body; mascotte::Zebra Life;
    bool bTried=false; int Slot=-1, Passes=0, Times=0; double Height=0., Hail=0., Burst=0.; mascotte::Act Was=mascotte::Act::Stand;
    EDuo What=EDuo::None; double T=0., Off=-1.; duo::Spot Him, Them; FTransform Theirs=FTransform::Identity;      // what he does with it now
};

namespace stadionmascotte
{
constexpr double Seen=170.;
const FLinearColor Papers[]={{.95f,.94f,.91f,1.f},{.02f,.02f,.022f,1.f},{1.f,.52f,.02f,1.f}};
}

// Something to do with it, for the button: another thing every time.
EDuo FStadionShow::MascotWould() const
{
    if(!Zebra || !Zebra->Life.on || !Zebra->Body.bSeen || Zebra->What!=EDuo::None) return EDuo::None;
    const auto& Game=Pawn.Game; const auto& S=Game.stadion; const Pose& P=Game.Player(); const auto& Z=Zebra->Life;
    if(Game.active!=Foot || Game.airborne || Game.Swimming() || Game.space.aboard || Game.company.hand>=0 || Game.company.Busy() || Pawn.HeroDuo.What!=EDuo::None || Pawn.WithTown.What!=EDuo::None || Pawn.InMenu() || Pawn.Lore.WordsTime>0.) return EDuo::None;
    // In the match the button is his kick: only when he stands still and has no ball.
    if(S.Has() || S.drums || FMath::Abs(P.speed)>(S.plays?1.:3.6) || FMath::Abs(Zebra->Height-P.z)>.6) return EDuo::None;
    const double X=Z.x-P.x, Y=Z.y-P.y, Far=FMath::Sqrt(X*X+Y*Y);
    if(Far>2.7 || Far<.2 || FMath::Abs(FMath::FindDeltaAngleRadians(double(P.yaw),FMath::Atan2(Y,X)))>1.3) return EDuo::None;
    static const EDuo All[]={EDuo::Five,EDuo::Hug,EDuo::Duet,EDuo::Selfie}; return All[Zebra->Times%4];
}
const TCHAR* FStadionShow::MascotWords() const
{
    switch(MascotWould()) { case EDuo::Five: return TEXT("High five!"); case EDuo::Hug: return TEXT("Knuffel!"); case EDuo::Duet: return TEXT("Dansen!"); case EDuo::Selfie: return TEXT("Selfie!"); default: return nullptr; }
}

bool FStadionShow::MascotBusy() const { return Zebra && Zebra->What!=EDuo::None; }

// Before the game takes his step: his button, and his keys for as long as it lasts. True: the button was for the zebra.
bool FStadionShow::MascotJoins(Control& Input)
{
    if(!Zebra) return false;
    auto& Z=*Zebra;
    if(Z.What==EDuo::None) {
        if(!Input.use) return false;
        const EDuo Would=MascotWould(); if(Would==EDuo::None || Pawn.Prompt()!=MascotWords()) return false;
        Input.use=false; Z.What=Would; Z.T=0.; Z.Off=-1.; ++Z.Times; Z.Him=Pawn.DuoHere();
        Z.Them.x=Z.Life.x; Z.Them.y=Z.Life.y; Z.Them.z=Z.Height; Z.Them.yaw=Z.Life.yaw; Z.Them.tall=mascotte::Tall; Z.Theirs=AIslandPilot::DuoAt(Z.Them);
    }
    const double Bound=Z.What==EDuo::Five?.55:Z.What==EDuo::Hug?1.1:Z.What==EDuo::Selfie?2.5:.8;
    if(Z.Off<0. && Z.T>Bound && (FMath::Abs(Input.go)>.2 || FMath::Abs(Input.steer)>.2 || Input.jump || Input.use)) { Z.Off=0.; Input.use=false; }
    if(Z.Off<0.) { Input.go=Input.brake=Input.steer=0.; Input.jump=Input.use=false; }
    return true;
}

void FStadionShow::AnimateMascot(double Dt)
{
    using namespace stadionmascotte; using IslandHero::EClip; using mascotte::Act;
    auto& Game=Pawn.Game; const auto& S=Game.stadion; auto& Sounds=Pawn.Sounds; auto& Effects=Pawn.Effects;
    if(!Zebra) { if(!S.here) return; Zebra=MakeShared<FMascot>(); }
    auto& Z=*Zebra; auto& Life=Z.Life;
    const auto Ends=[&] { if(Z.What!=EDuo::None && Z.Off<0.) Pawn.HeroDuo=AIslandPilot::FTwo(); Z.What=EDuo::None; };
    if(!S.here) { Ends(); Life.Restart(); if(Z.Body.bSeen) Pawn.Stand(Z.Body,Z.Body.Was,false); return; }
    if(!Z.bTried) {
        Z.bTried=true; auto* Body=Pawn.CastMesh(TEXT("/Game/Stadion/Meshes/SM_o_zebra.SM_o_zebra"),1,26000.f); Z.Body.Body[0]=Body;
        if(Body) for(int i=0;i<Body->GetNumMaterials();i++) Body->CreateDynamicMaterialInstance(i);
        else UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING SM_o_zebra"));
    }
    if(!Z.Body.Body[0]) return;
    const Pose& P=Game.Player();

    // ---- What it knows.
    mascotte::Sees Sees; const auto Adds=[&](double X,double Y,double Yaw,double Speed,bool bFoot,double Long) { if(Sees.many<int(Sees.who.size())) Sees.who[size_t(Sees.many++)]={X,Y,Yaw,Speed,bFoot,bFoot?1.25:Long+1.7}; };
    Adds(P.x,P.y,P.yaw,P.speed,Game.active==Foot,Game.active==Foot?0.:Game.Ride().length*.5);
    for(const auto& F:S.friends) if(F.known) Adds(F.x,F.y,F.yaw,F.speed,F.foot,F.nose);
    const auto& M=S.match; const auto Kind=S.arena.kind;
    Sees.football=S.Busy() && M.phase!=voetbal::Phase::Empty; Sees.ballX=PitchX+M.ball.x; Sees.ballY=M.ball.y; Sees.heat=Sees.football?M.heat:.7;
    Sees.music=Kind==avond::Kind::Concert || (S.trom.Busy() && S.trom.heat>.25); Sees.drives=Kind==avond::Kind::Monster || Kind==avond::Kind::CarBall || Kind==avond::Kind::Pull;
    if(Sees.football && ((M.phase==voetbal::Phase::Goal && M.clock>.7) || (M.phase==voetbal::Phase::Cup && M.bearer>=0))) {
        const int Who=M.phase==voetbal::Phase::Cup?M.bearer:M.scorer; Sees.feast=Who>=0;
        if(Who>=voetbal::Men) { Sees.feastX=PitchX+M.humans[size_t(Who-voetbal::Men)].x; Sees.feastY=M.humans[size_t(Who-voetbal::Men)].y; }
        else if(Who>=0) { Sees.feastX=PitchX+M.men[size_t(Who)].x; Sees.feastY=M.men[size_t(Who)].y; }
    } else if(!Sees.football && Game.celebration>.4) { Sees.feast=true; Sees.feastX=Sees.drives || Sees.music?Life.x:P.x; Sees.feastY=Sees.drives || Sees.music?Life.y:P.y; }
    for(const auto& F:Pawn.Folk) { const double X=Life.x-F.Spot.X, Y=Life.y-F.Spot.Y; if(FMath::Abs(X)>1.5 || FMath::Abs(Y)>1.5) continue; const double D=FMath::Max(.05,FMath::Sqrt(X*X+Y*Y)); if(D<1.5) { Sees.aside+=X/D*(1.5-D); Sees.asideY+=Y/D*(1.5-D); } }

    // ---- What it does.
    Life.held=Z.What!=EDuo::None;
    Life.Step(Sees,Dt);
    if(Life.act!=Z.Was) { if(Life.act==Act::Wave && Z.Hail<=0. && Sees.many && FVector2D::Distance({Life.x,Life.y},{P.x,P.y})<16.) { Z.Hail=14.; if(Sounds.Has(ESound::dier_zebra)) Sounds.Play(ESound::dier_zebra,.4,0.,1.12); } Z.Was=Life.act; }
    Z.Hail=FMath::Max(0.,Z.Hail-Dt);
    const double Floor=Game.Floor(Life.x,Life.y,Ground+.7); Z.Height=!Z.Body.bSeen || FMath::Abs(Floor-Z.Height)>.7?Floor:FMath::FInterpTo(Z.Height,Floor,Dt,12.);
    duo::Spot Now; Now.x=Life.x; Now.y=Life.y; Now.z=Z.Height; Now.yaw=Life.yaw; Now.tall=mascotte::Tall;
    FTransform Place=AIslandPilot::DuoAt(Now);
    const FVector Eye=Pawn.Camera->GetComponentLocation()*.01; const bool bSeen=FVector::Dist2D(Eye,FVector(Life.x,Life.y,0.))<Seen;

    // A place among the bodies that is not taken by a friend.
    if(Z.Slot<0 || (Pawn.Samen && Pawn.Samen->Buddies[Z.Slot].bHere)) { Z.Slot=7; for(int i=3;i<8;i++) if(!Pawn.Samen || !Pawn.Samen->Buddies[i].bHere) { Z.Slot=i; break; } }
    AIslandPilot::FMateDoes Does; Does.Tall=mascotte::Tall; Does.Frame=Game.time*30.; FVector Looks;
    const auto Paper=[&](const FVector& At,int Count,double Wild) {
        for(int i=0;i<Count;i++) { const double A=Effects.Random.FRandRange(0.f,6.283f), V=Effects.Random.FRandRange(.4,1.)*Wild; Effects.Emit(At,FVector(V*FMath::Cos(A),V*FMath::Sin(A),Effects.Random.FRandRange(1.,3.2)),Papers[i%3],EIslandMask::Paper,Effects.Random.FRandRange(1.,1.9),.05,0.,2.8,Effects.Random.FRandRange(-6.,6.)); }
    };
    const FVector Head(Life.x,Life.y,Z.Height+1.75);

    // ---- Together with him.
    if(Z.What!=EDuo::None) {
        const double Was=Z.T; Z.T+=Dt; if(Z.Off>=0.) Z.Off+=Dt;
        const double Lasts=duo::Long(Z.What)>0.?duo::Long(Z.What):9.6; if(Z.Off<0. && Z.T>=Lasts) Z.Off=0.;
        if(Game.active!=Foot || Game.Swimming() || (Game.airborne && Z.Off<0.) || Z.Off>.35) { Ends(); }
        else {
            Pawn.DuoStep(Z.What,Z.T,true,Z.Slot,Z.Him,Z.Them,Now,Does,Z.Theirs,Z.Off); Place=Z.Theirs;
            const FVector Mid=(Pawn.HeroDuo.Own.GetLocation()+Z.Theirs.GetLocation())*.005; auto& R=Effects.Random;
            const auto Hearts=[&](int Count,double Up) { for(int i=0;i<Count;i++) { auto& One=Pawn.PetShow.Rising[Pawn.PetShow.Next++%AIslandPilot::FPetShow::Most]; One.At=Mid+FVector(R.FRandRange(-.25f,.25f),R.FRandRange(-.25f,.25f),Up); One.Age=0.; One.Lean=R.FRandRange(-14.f,14.f); } };
            if(Z.Off<0.) for(int n=0;n<64;n++) {
                const double At=duo::Moment(Z.What,n); if(At<0. || At>Z.T) break; if(At<=Was && !(n==0 && Was<=0.)) continue;
                switch(Z.What) {
                case EDuo::Five: Sounds.Play(Sounds.Has(ESound::samen_highfive)?ESound::samen_highfive:ESound::applause_short,.9,0.,.95); Sounds.Play(ESound::kids_yay,.35); Paper(Mid+FVector(0.,0.,1.45),26,2.2); Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,1.5); break;
                case EDuo::Hug: Hearts(6,1.5); Sounds.Play(ESound::magic_sparkle,.25,0.,1.1); break;
                case EDuo::Duet: if(n%2==0) Sounds.Play(ESound::pop,.2,0.,n%4?1.5:.8); if(n%8==4) { Hearts(1,1.7); Paper(Mid+FVector(0.,0.,1.7),8,1.4); } break;
                case EDuo::Selfie: if(n<3) Sounds.Play(ESound::radio_beep,.18,0.,1.4); else { Sounds.Play(ESound::camera_flash,.6); Hearts(3,1.6); } break;
                default: break;
                }
            }
            if(Z.What==EDuo::Duet && Z.Off<0.) {                 // their own little tune, on the beat of the dance
                static const int8 Tune3[]={0,4,7,4, 5,9,12,-9, 7,5,4,2, 0,4,0,-9}; const int Beat=int(Z.T/duo::Beat), Old=Was<=0.?-1:int(Was/duo::Beat);
                if(Beat!=Old) if(const int Key=Tune3[Beat%int(UE_ARRAY_COUNT(Tune3))];Key>-9) Sounds.Play(ESound::piano_note,.45,.1,FMath::Pow(2.,(Key+5)/12.));
            }
        }
    }
    if(Z.What==EDuo::None || Z.Off>=0.) {
        // By itself: its feet go with where it goes; and what it does with its arms.
        const double Pace=Life.speed/mascotte::Tall; Does.Speed=-1.;
        switch(Life.act) {
        case Act::Wave: Does.Clip=int(EClip::Wave); break;
        case Act::Come: Does.Clip=int(EClip::Come); break;
        case Act::Cheer: Does.Clip=int(EClip::Cheer); Does.Fade=.1; break;
        case Act::Dance: Does.Clip=int(EClip::Dance); break;
        case Act::Clap: Does.Clip=int(EClip::Clap); break;
        case Act::Open: Does.Clip=int(EClip::Balance); break;
        case Act::Point: Does.Clip=int(EClip::Point); break;
        case Act::Laugh: Does.Clip=int(EClip::Laugh); break;
        default: Does.Clip=int(Pace>4.2?EClip::Sprint:Pace>2.1?EClip::Run:Pace>.12?EClip::Walk:EClip::Idle); Does.Speed=Life.speed; break;
        }
        if(Life.speed>.35) { Does.Clip=int(Pace>4.2?EClip::Sprint:Pace>2.1?EClip::Run:EClip::Walk); Does.Speed=Life.speed; }
        if(Life.mind>=0) { const auto& W=Sees.who[size_t(FMath::Min(Life.mind,Sees.many-1))]; Looks=FVector(W.x,W.y,(Life.mind==0?P.z:Z.Height)+1.05)*100.; Does.Looks=&Looks; }
        else if(Sees.football && Life.Inside()) { Looks=FVector(Sees.ballX,Sees.ballY,Ground+.2+M.ball.z)*100.; Does.Looks=&Looks; }
    }
    if(!bSeen) { if(Z.Body.bSeen) Pawn.Stand(Z.Body,Z.Body.Was,false); return; }
    Place.SetScale3D(FVector(mascotte::Tall));
    Pawn.EnlivenMate(Z.Slot,Z.Body,Does,Dt,Place); Pawn.Stand(Z.Body,Place,true);

    // ---- A hop when he runs past, and paper out of its hands as long as there is a feast.
    if(Life.passes!=Z.Passes) { Z.Passes=Life.passes; Sounds.Play(ESound::pop,.4,0.,1.2); Sounds.Play(ESound::kids_yay,.28,0.,1.05); Paper(Head,18,2.); }
    Z.Burst-=Dt; if(Sees.feast && Life.act!=Act::Go && Z.Burst<=0. && FVector::Dist(Eye,Head)<70.) { Z.Burst=1.15; Paper(Head+FVector(0.,0.,.5),16,1.8); }
}
