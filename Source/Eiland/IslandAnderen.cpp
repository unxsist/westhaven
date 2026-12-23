// What everybody else raises: spray and dust behind the cars and the racers, white puffs out of an exhaust in the cold, and the steps, splashes and breath
// of the friends he plays with. A cheap form of what he has himself (IslandEffects.cpp): few and bigger clouds, only close by, and with one ceiling for all of them together.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);

namespace
{
// The friends stand in AIslandPilot::HomeOthers as soon as that is there (IslandThuis.h): who, where, which way he looks, on foot or not.
template<class TPilot,class TDo> void EachFriend(TPilot& Pilot,TDo&& Do)
{
    if constexpr(requires { Pilot.HomeOthers; }) for(const auto& O:Pilot.HomeOthers) Do(int(O.Who),O.At,double(O.Yaw),bool(O.bFoot));
}
}

void AIslandPilot::OthersEffects(double Dt)
{
    using Mask=EIslandMask;
    auto& S=Sporen; auto& Fx=Effects;
    const double T=Game.time;
    if(Dt<=0. || Game.sound==Cue::Reset) { S.Others.Reset(); S.NextOthers=S.NextPuff=T; return; }
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // A line of -IslandShots with toon=k or blijf=k shows ready effect k-1 (IslandToon.cpp) before the camera, toonver metres away.
    if(bTest) if(const int One=int(IslandTune(TEXT("toon"),0.)), Long=int(IslandTune(TEXT("blijf"),0.)); One>0 || Long>0) {
        const FVector2D On=FVector2D(Eye.X,Eye.Y)+FVector2D(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw))*IslandTune(TEXT("toonver"),6.); const FVector At(On.X,On.Y,FMath::Max(0.,Surface(On.X,On.Y))+IslandTune(TEXT("toonhoog"),Long>0?.05:.9));
        if(Long>0) Blijf(EBlijf(FMath::Clamp(Long-1,0,int(EBlijf::Count)-1)),At,IslandTune(TEXT("toongroot"),1.));
        else if(T-S.Shown>1.9 || T<S.Shown) { S.Shown=T; Toon(EToon(FMath::Clamp(One-1,0,int(EToon::Count)-1)),At,IslandTune(TEXT("toongroot"),1.)); }
    }
    const auto Any=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const double Soak=Game.weather.wet, White=Game.weather.white;

    // ---- Friends: every step of them, so every frame.
    EachFriend(*this,[&](int Who,const FVector& At,double Yaw,bool bFoot) {
        auto& O=S.Others.FindOrAdd(Who);
        if(!O.bKnown || T-O.Seen>.5 || FVector::Dist(O.Was,At)>12.) { O=FSporen::FOther(); O.bKnown=true; O.Was=At; O.Foot.Last=At; }
        O.Seen=T; const double Now=FVector::Dist2D(At,O.Was)/Dt; O.Speed+=(FMath::Min(Now,90.)-O.Speed)*(1.-FMath::Exp(-Dt*9.)); O.Was=At;
        const double Far=FVector::Dist(At,Eye); if(Far>70.) return;
        const double Depth=WaterTop(At)-At.Z; const bool bWater=Terrain(At.X,At.Y)<-.2 && Depth>.45;
        if(bWater && !O.bWater) MakeSplash(FVector(At.X,At.Y,At.Z+Depth),bFoot?.8:1.7,FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)*FMath::Min(8.,O.Speed*.45));
        O.bWater=bWater;
        if(!bFoot) return;
        if(bWater) { O.Foot.Damp=1.; O.Foot.Mud=0.; O.Foot.Last=At; return; }
        const bool bAir=At.Z>Game.Floor(At.X,At.Y,At.Z+.3)+.25;
        if(Far<45.) SpoorWalk(O.Foot,At,bAir,O.Speed<2.?.40:O.Speed<4.2?.62:.86,.085,FSporen::Shoe,.145,false,Yaw,O.Speed);
        const double Cold=FMath::Clamp(FMath::Max(White,Snowfield(At.X,At.Y,At.Z))*1.4-.25,0.,1.);
        if(Cold>.05 && Far<30. && Game.Roof(At.X,At.Y,At.Z)>At.Z+12.) {
            O.Breath=FMath::Frac(O.Breath+Dt*(O.Speed>4.?.85:O.Speed>1.?.5:.33));
            if(O.Breath<.3 && Fx.Random.FRand()<Dt*20.) {
                const FVector Way(FMath::Cos(Yaw),FMath::Sin(Yaw),0.);
                auto& M=Fx.Emit(At+Way*.17+FVector(0.,0.,1.03),Way*(.55+O.Speed*.9)+FVector(Any(-.08,.08),Any(-.08,.08),Any(.02,.14)),FLinearColor(.93f,.96f,1.f,float(.17*Cold*(1.-O.Breath*2.2))),Mask::Smoke,Any(.8,1.4),.035,.17,-.05,Any(-.6,.6)); M.Drag=2.6; M.Wind=.5;
            }
        }
    });

    // ---- Everything on wheels, twenty times a second.
    if(T<S.NextOthers) return;
    S.NextOthers=T+.05/FMath::Max(.25,Fx.Thrift);
    int Left=int(14*Fx.Thrift)+2;                                      // so many clouds at once for all of them together
    const auto Rolls=[&](const Pose& Q,double Long,double Wide,bool bLoose) {
        const FVector At(Q.x,Q.y,Q.z); const double Far=FVector::Dist(At,Eye), Speed=FMath::Abs(Q.speed);
        if(Far>95. || Left<=0 || Speed<5.) return;
        // Further off fewer, but bigger ones.
        const double Coarse=1.+FMath::Clamp((Far-25.)/70.,0.,1.); if(Coarse*Any(0.,1.)>1.) return;
        const FVector Ahead(FMath::Cos(Q.yaw),FMath::Sin(Q.yaw),0.), Side(-Ahead.Y,Ahead.X,0.); const double D=Any(0.,1.)<.5?-1.:1.;
        const FVector Tyre=At+Side*(D*Wide*.4)-Ahead*(Long*.38)+FVector(0.,0.,.14); const bool bFirm=!Game.paved || Game.paved(Q.x,Q.y,Q.z);
        const double Snowy=FMath::Max(White,Snowfield(Q.x,Q.y,Q.z));
        if(bLoose && bFirm && Soak<.4) { auto& M=Fx.Emit(Tyre,Side*(D*Any(.4,2.4))+FVector(0.,0.,Any(.2,1.5))+Ahead*Speed*.2,FLinearColor(.80f,.82f,.85f,.36f),Mask::Smoke,Any(.9,1.8),.3*Coarse,1.5*Coarse,-.2,Any(-1.,1.)); M.Drag=2.; M.Wind=.8; Left--; return; }
        if(Snowy>.35) { auto& M=Fx.Emit(Tyre,Side*(D*Any(.2,1.2))+FVector(0.,0.,Any(.3,1.3))+Ahead*Speed*.4,FLinearColor(.95f,.97f,1.f,float(.22*Snowy*FMath::Min(1.,Speed/14.))),Mask::Smoke,Any(.6,1.2),.24*Coarse,(1.+Speed*.02)*Coarse,.2,Any(-.8,.8)); M.Drag=1.6; M.Wind=.9; Left--; return; }
        if(Soak>.25) {
            const FLinearColor Plume(.78f,.84f,.92f,float(.10*Soak*FMath::Min(1.,Speed/24.)));
            Fx.Emit(Tyre,Side*(D*Any(.3,1.4))+FVector(0.,0.,Any(.7,2.2))+Ahead*Speed*.45,Plume,Mask::Spray,Any(.3,.55),.24*Coarse,(.9+Speed*.02)*Coarse,4.); Left--; return;
        }
        if(!bFirm && Terrain(Q.x,Q.y)>.4) {
            const double Sandy=FMath::Max(Strand(Q.x,Q.y),Desert(Q.x,Q.y));
            FLinearColor Earth=FMath::Lerp(FLinearColor(.3f,.26f,.16f,.15f),FLinearColor(.72f,.57f,.38f,.32f),float(Sandy)); Earth.A*=float(FMath::Min(1.,(Speed-4.)/14.));
            auto& M=Fx.Emit(Tyre,Side*(D*Any(.2,1.4))+FVector(0.,0.,Any(.6,1.8))+Ahead*Speed*Any(.12,.3),Earth,Mask::Dust,Any(1.1,2.4),.28*Coarse,(1.15+Speed*.022)*Coarse,-.06,Any(-.8,.8)); M.Drag=1.5; M.Wind=.9; Left--;
        }
    };
    for(const auto& Rig:Cars) if(Rig.Driver>=0 && Rig.Driver<int(Roads.Cars().size())) { const Driver& D=Roads.Cars()[size_t(Rig.Driver)]; Rolls(D.p,D.type==Body::Bus?10.5:4.4,D.type==Body::Bus?2.5:1.85,D.loose); }
    if(Contest.stage==Contest::Running || Contest.stage==Contest::Finished) for(const auto& R:Contest.racers) { const Model& M=ModelAt(R.model); if(M.kind!=Kind::Boat && !Contest.flying) Rolls(R.p,M.length,M.width,FMath::Abs(R.steer)>.5 && FMath::Abs(R.p.speed)>18.); }
    EachFriend(*this,[&](int Who,const FVector& At,double Yaw,bool bFoot) { const auto* O=S.Others.Find(Who); if(bFoot || !O || O->bWater) return; Pose Q; Q.x=At.X; Q.y=At.Y; Q.z=At.Z; Q.yaw=Yaw; Q.speed=O->Speed; Rolls(Q,4.4,1.9,false); });

    // ---- In the cold an engine smokes: of who waits for the light, and his own when he stands still.
    if(T<S.NextPuff) return;
    S.NextPuff=T+.16/FMath::Max(.25,Fx.Thrift);
    const Pose& Me=Game.Player(); const double Chill=FMath::Max(White,Snowfield(Me.x,Me.y,Me.z));
    if(Chill<.3) return;
    int Pipes=5;
    const auto Puffs=[&](const Pose& Q,double Long,double Wide) {
        const FVector At(Q.x,Q.y,Q.z); if(Pipes<=0 || FMath::Abs(Q.speed)>9. || FVector::DistSquared(At,Eye)>55.*55.) return;
        Pipes--;
        const FVector Ahead(FMath::Cos(Q.yaw),FMath::Sin(Q.yaw),0.), Side(-Ahead.Y,Ahead.X,0.);
        auto& M=Fx.Emit(At-Ahead*(Long*.5)+Side*(Wide*.28)+FVector(0.,0.,.32),-Ahead*Any(.5,1.1)+Ahead*Q.speed*.6+FVector(0.,0.,Any(.05,.3)),FLinearColor(.90f,.93f,.97f,float(.20*FMath::Min(1.,Chill))),Mask::Smoke,Any(1.3,2.4),.09,.42,-.10,Any(-.7,.7)); M.Drag=1.4; M.Wind=.8;
    };
    if(Game.Driving() && Game.Ride().id) Puffs(Me,Game.Ride().length,Game.Ride().width);
    for(const auto& Rig:Cars) if(Rig.Driver>=0 && Rig.Driver<int(Roads.Cars().size())) { const Driver& D=Roads.Cars()[size_t(Rig.Driver)]; Puffs(D.p,D.type==Body::Bus?10.5:4.4,1.85); }
}
