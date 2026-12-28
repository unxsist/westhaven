// The coach on the square brings the substitutes of both teams. When he comes near, the door slides open: they climb out one after another,
// wave to whoever stands there, jog through the gate and along the pitch, and warm up before the dug-outs. When he comes from another side they
// are there already. Nobody walks into him: they go round him, and before something that drives they wait.
#include "IslandStadionShow.h"
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;
using Doe=voetbal::Do;

namespace stadionbus
{
constexpr int Squad=8;
const FVector2D DoorAt(at::SX(669.6),at::SY(-19.0));                                 // the bus stands at (664.8,-21) with its nose to the pitch (IslandStadionBouw.inl)
const FVector2D Path[]={{at::SX(671.2),at::SY(-16.7)},{at::SX(673.4),at::SY(-10.2)},{at::SX(683.),at::SY(-3.6)},{at::SX(697.),at::SY(-3.6)},{at::SX(702.4),at::SY(-12.)},{at::SX(702.6),at::SY(-36.2)},{at::SX(706.),at::SY(-37.6)}};
constexpr int Bends=int(UE_ARRAY_COUNT(Path));
// Home players 1 to 4 and four of the others: the same four faces, so it costs four rows.
int ManOf(int k) { return k<4?k+1:voetbal::Eleven+k-2; }
FVector2D SpotOf(int k) { return {PitchX+(k<4?-1.:1.)*(6.8+2.9*(k%4)),-37.6}; }
}

struct FBusShow
{
    FStadionShow::FTeam Team;
    struct FOne { FVector2D At=FVector2D::ZeroVector, Push=FVector2D::ZeroVector; double Yaw=0., Speed=0., Age=0., Wait=0., Away=0.; int Leg=-1; uint8 Does=0; } One[stadionbus::Squad];
    enum class EState : uint8 { None, Inside, Out } State=EState::None;      // still in the bus, or out of it
    double Clock=0.; int Left=0; bool bReady=false;
};

void FStadionShow::AnimateBus(double Dt)
{
    using namespace stadionbus;
    const auto& Game=Pawn.Game; const auto& S=Game.stadion;
    const bool bDay=S.here && (S.show==Stadion::Show::Match || S.show==Stadion::Show::Penalties);
    if(!Bus) { if(!bDay) return; Bus=MakeShared<FBusShow>(); }
    auto& B=*Bus;
    if(!bDay) { if(B.State!=FBusShow::EState::None) { Hide(B.Team); B.State=FBusShow::EState::None; } return; }
    if(!B.bReady) { B.bReady=true; MakeTeam(B.Team,false,true); }
    const Pose& P=Game.Player(); const FVector2D He(P.x,P.y); const bool bFoot=Game.active==Foot;
    if(B.State==FBusShow::EState::None) {
        B.State=P.x<at::SX(692.)?FBusShow::EState::Inside:FBusShow::EState::Out; B.Clock=0.; B.Left=0;
        for(int k=0;k<Squad;k++) {
            auto& O=B.One[k]; O=FBusShow::FOne(); O.At=DoorAt; O.Yaw=UE_DOUBLE_HALF_PI;
            if(B.State==FBusShow::EState::Out) { O.Leg=Bends+1; O.At=SpotOf(k); O.Age=k*1.7; }
        }
        if(B.State==FBusShow::EState::Out) B.Left=Squad;
    }
    if(B.State==FBusShow::EState::Inside) {
        if(FVector2D::Distance(He,DoorAt)>62.) { Hide(B.Team); return; }
        B.State=FBusShow::EState::Out; B.Clock=0.;
        Pawn.Sounds.Play(ESound::door_slide,.5/(1.+FMath::Square(FVector2D::Distance(He,DoorAt)/30.)),0.,.8);
    }
    B.Clock+=Dt;
    if(B.Left<Squad && B.Clock>.9+B.Left*1.25) { auto& O=B.One[B.Left++]; O.Leg=0; O.Age=0.; }
    voetbal::Moment M; const auto Real=S.match.Now(); const bool bFeast=S.match.phase==voetbal::Phase::Goal || S.match.phase==voetbal::Phase::Cup;
    M.bx=Real.bx; M.by=Real.by; M.bz=Real.bz;
    const double Safe=bFoot?1.05:FMath::Clamp(Game.Ride().length*.5+1.2+FMath::Abs(P.speed)*.35,3.,9.);
    for(int k=0;k<Squad;k++) {
        auto& O=B.One[k]; auto& Me=M.who[size_t(ManOf(k))]; Me.on=O.Leg>=0;
        if(O.Leg<0) continue;
        O.Age+=Dt; const uint8 Was=O.Does; double Want=0.; FVector2D To=O.At;
        const bool bThere=O.Leg>Bends;
        if(O.Leg==0 && O.Age<1.5) { O.Does=uint8(Doe::Wave); To=Path[0]+FVector2D((k%4-1.5)*.5,0.); Want=O.Age<.6?1.6:0.; }
        else if(!bThere) {
            // In two files, a step apart, each at a pace of its own.
            const double Aside=(k%2?.62:-.62);
            To=O.Leg<Bends?Path[O.Leg]+(O.Leg>=5?FVector2D::ZeroVector:FVector2D(Aside*.7,Aside)):SpotOf(k);
            Want=3.35+.12*(k%4); O.Does=uint8(Doe::Move);
            const double Left=FVector2D::Distance(O.At,To);
            if(O.Leg<Bends?Left<1.4:Left<.25) { ++O.Leg; O.Age=0.; } else if(O.Leg==Bends) Want=FMath::Min(Want,.4+Left*1.6);
        } else {
            // Warming up: stretching, a little run along the line, clapping for the others; at a goal they are the first to jump.
            const double T=FMath::Fmod(O.Age+k*3.1,19.); const FVector2D Home=SpotOf(k);
            if(bFeast) O.Does=uint8(Doe::Cheer);
            else if(T<7.) O.Does=uint8(Doe::Stretch);
            else if(T<13.) { O.Does=uint8(Doe::Move); const double Go=T<10.?1.:0.; To=Home+FVector2D((k%2?1.:-1.)*4.4*Go*(k<4?-1.:1.)*(k%2?1.:-1.),0.); Want=FMath::Min(2.7,FVector2D::Distance(O.At,To)*1.5); }
            else O.Does=uint8(T<16.?Doe::Clap:Doe::Stand);
            if(O.Does!=uint8(Doe::Move)) { To=Home; const double Off=FVector2D::Distance(O.At,Home); if(Off>.4) { Want=FMath::Min(2.,Off*1.5); O.Does=uint8(Doe::Move); } }
        }
        if(O.Does!=Was) O.Wait=0.;
        O.Wait+=Dt;
        // Round him: aside on foot, and before a ride they stop and let it go first.
        const FVector2D From=O.At-He; const double Near=FMath::Max(.01,From.Size()); FVector2D Way=(To-O.At).GetSafeNormal();
        if(Near<Safe) {
            const FVector2D Off=From/Near, Side(-Off.Y,Off.X); Way=(Way*.35+Off*(Safe-Near)*2.2+Side*(FVector2D::DotProduct(Side,Way)>=0.?.8:-.8)).GetSafeNormal();
            Want=bFoot?FMath::Max(Want,2.2):FMath::Max(Want,3.6);
            if(O.Does!=uint8(Doe::Move) && Near<Safe*.8) O.Does=uint8(Doe::Move);
        } else if(!bFoot && Near<Safe+4. && FVector2D::DotProduct(Way,From)<0.) { Want=0.; if(O.Does==uint8(Doe::Move)) O.Does=uint8(Doe::Clap); }
        for(int j=0;j<Squad;j++) if(j!=k && B.One[j].Leg>=0) { const FVector2D D=O.At-B.One[j].At; const double L=D.Size(); if(L<.75 && L>.01) O.Push+=D/L*(.75-L)*6.*Dt; }
        O.Speed+=(Want-O.Speed)*(1.-FMath::Exp(-Dt*(Want>O.Speed?5.:8.)));
        O.At+=Way*O.Speed*Dt+O.Push; O.Push*=FMath::Exp(-Dt*9.);
        const double Look=O.Speed>.5?FMath::Atan2(Way.Y,Way.X):O.At.X<at::SX(697.)?FMath::Atan2(-From.Y,-From.X):UE_DOUBLE_HALF_PI;
        O.Yaw+=FMath::FindDeltaAngleRadians(O.Yaw,Look)*(1.-FMath::Exp(-Dt*8.));
        Me.x=float(O.At.X-PitchX); Me.y=float(O.At.Y); Me.yaw=float(O.Yaw); Me.speed=float(O.Speed); Me.doing=O.Does; Me.age=float(O.Wait);
        // The pavement lies a hand lower than the grass; and out of the door there is a step.
        Me.z=float(-.10*(1.-FMath::SmoothStep(at::SX(694.),at::SX(699.),O.At.X))+(O.Leg==0?.34*(1.-FMath::SmoothStep(.15,.7,O.Age)):0.));
    }
    Draw(B.Team,M,Dt,B.Left>0);
}
