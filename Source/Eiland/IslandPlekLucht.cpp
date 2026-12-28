// The airfield while he is there: the stunt plane in the hall that he can start, the radars that turn, the yellow car that drives ahead of
// him along the planes, and the lamps in the runway that run out in front of him.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandLoods.inl"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

void AIslandPilot::AnimateField(double Dt)
{
    using namespace loods_;
    auto& S=Plek;
    if(!S.Guide) return;
    const FVector Eye=Camera->GetComponentLocation()*.01, Shed(loods_::HallX,loods_::HallY,Ground);       // the pilot has a HallX of his own: the garage
    const Pose& P=Game.Player();
    auto& Dice=Effects.Random;
    const double T=Game.time;
    for(int k=0;k<2;k++) if(S.Radar[k] && FVector::Dist2D(Eye,S.Radar[k]->GetComponentLocation()*.01)<900.) S.Radar[k]->SetRelativeRotation(FRotator(0.,FMath::Fmod(T*52.+k*70.,360.),0.));

    // ---- The lamps in the runway. They run away from him when he comes onto it, and again and again under a plane.
    const double West=at::VX(-312.),East=at::VX(888.);
    const bool bStrip=P.x>West-2. && P.x<East+2. && FMath::Abs(P.y-JumpY)<19. && P.z<9.;
    const bool bNear=Game.Flying() && FMath::Abs(P.y-JumpY)<140. && P.x>West-590. && P.x<East+590. && P.z<90.;
    if((bStrip && !S.bOnStrip && S.StripAge>5.) || (bNear && S.StripAge>3.4)) {
        S.StripAge=0.;
        // Under a plane in the air they start at the end he comes from, and so they point the way down.
        S.StripFrom=bStrip?P.x:FMath::Cos(P.yaw)>0.?West:East;
        if(bStrip && !S.bOnStrip) Sounds.Play(ESound::magic_sparkle,.22,0.,1.2);
    }
    S.bOnStrip=bStrip;
    const double RunWas=S.StripAge; S.StripAge+=Dt;
    if(RunWas<9. || bStrip) for(auto* Skin:S.Strips) if(Skin) {
        Skin->SetVectorParameterValue(TEXT("At"),FLinearColor(float(P.x),float(S.StripFrom),float(S.StripAge*105.),0.f));
        Skin->SetScalarParameterValue(TEXT("Run"),float(FMath::SmoothStep(0.,.2,S.StripAge)*(1.-FMath::SmoothStep(3.6,6.,S.StripAge))));
        Skin->SetScalarParameterValue(TEXT("Near"),bStrip?1.f:0.f);
    }
    if(FVector::Dist2D(Eye,Shed)>420.) return;

    // ---- The stunt plane. One press and its engine starts, smokes, roars, and runs out again.
    const FVector Nose=Shed+FVector(0.,-3.9,1.62);
    if(Game.used>=0 && Game.used<int(Game.spots.size()) && !FCStringAnsi::Strcmp(Game.spots[Game.used].id,"loodsmotor") && S.MotorAge>9.) {
        S.MotorAge=0.; Sounds.Play(ESound::metal_clank,.25,0.,1.4);
    }
    const double Was=S.MotorAge; S.MotorAge+=Dt;
    const double Turn=FMath::SmoothStep(.2,2.2,S.MotorAge)*(1.-FMath::SmoothStep(7.,11.,S.MotorAge));
    if(Turn>.01) {
        S.PropTurn=FMath::Fmod(S.PropTurn+Turn*Dt*1500.,360.);
        if(S.StuntProp) S.StuntProp->SetRelativeRotation(FQuat(FVector::RightVector,FMath::DegreesToRadians(S.PropTurn)));
        const double Loud=FMath::Exp(-FMath::Square(FVector::Dist(Eye,Nose)/38.));
        Sounds.Hold(ESound::plane_prop,.62*Turn*Loud,.55+.55*Turn);
        // Blue puffs from the exhaust when it catches, then a wind that blows bits of paper out of the hall.
        if(int(S.MotorAge*14.)!=int(Was*14.)) {
            if(S.MotorAge<2.6) Effects.Emit(Nose+FVector(.6,.9,-.25),FVector(1.2,-.4,.7),FLinearColor(.55f,.62f,.75f,.5f),EIslandMask::Smoke,1.5,.22,.9,-.4,Dice.FRandRange(-1.f,1.f));
            else Effects.Emit(Nose+FVector(Dice.FRandRange(-1.2f,1.2f),2.2,Dice.FRandRange(-1.2f,.6f)),FVector(Dice.FRandRange(-1.2f,1.2f),7.5,Dice.FRandRange(.2f,1.8f)),
                Dice.FRand()<.5f?FLinearColor(1.f,.8f,.2f,1.f):FLinearColor(1.f,.95f,.85f,1.f),EIslandMask::Paper,1.3,.07,0.,3.,Dice.FRandRange(-6.f,6.f));
        }
    }
    if(Was<2.4 && S.MotorAge>=2.4) { Sounds.Play(ESound::kids_yay,.35); Lore.Confetti=FMath::Max(Lore.Confetti,.8); }

    // ---- The yellow car. It always wants to be some way ahead of him; when he stands in front of it, it waits.
    const double Lane=FPlekShow::GuideLane;
    const bool bHere=FMath::Abs(P.y-at::VY(12.))<46. && P.x>at::VX(226.) && P.x<at::VX(452.) && P.z<14.;
    if(bHere) { const double Along=FMath::Cos(P.yaw); if(FMath::Abs(Along)>.3) S.GuideWay=Along>0.?1.:-1.; }
    if(bHere && !S.bGuided && S.GuideRest<=0.) { S.GuideRest=40.; S.GuideToot=0.; }
    S.bGuided=bHere; S.GuideRest=FMath::Max(0.,S.GuideRest-Dt);
    const double TootWas=S.GuideToot; S.GuideToot+=Dt;
    const double Heard=FMath::Exp(-FMath::Square((P.x-S.GuideX)/90.));
    if(TootWas<=0. || (TootWas<.32 && S.GuideToot>=.32)) if(S.GuideToot<1.) Sounds.Play(ESound::horn_small,.34*Heard,0.,1.35);
    const double Goal=bHere?FMath::Clamp(P.x+S.GuideWay*(13.+FMath::Min(12.,FMath::Abs(P.speed)*.5)),at::VX(244.),at::VX(427.)):S.GuideX;
    const double Gap=Goal-S.GuideX, Side=Gap>0.?1.:-1.;
    const double Big=Game.Radius(Vehicle(Game.active)), Haste=FMath::Abs(P.speed);
    const bool bBlocked=FMath::Abs(P.y-Lane-S.GuideSide)<2.9+Big && P.z<7. && (P.x-S.GuideX)*Side>0. && FMath::Abs(P.x-S.GuideX)<6.5+Big;
    const double Quick=FMath::Max(18.,Haste+10.);                       // faster than he is, or he would drive into it
    const double Wish=bBlocked || FMath::Abs(Gap)<1.2?0.:FMath::Clamp(Gap*1.1,-Quick,Quick);
    // He comes down its lane and is nearly there: it makes room, to the side he is not on.
    const bool bRoom=bHere && P.z<7. && FMath::Abs(P.y-Lane)<4.6+Big && FMath::Abs(P.x-S.GuideX)<7.+Big+Haste*.7 && Haste>2.;
    const double Aside=bRoom?(P.y<Lane+.2?1.:-1.)*FMath::Min(4.2,2.4+Big):0., SideWas=S.GuideSide;
    if(!bRoom || FMath::Abs(S.GuideSide)<.4 || Aside*S.GuideSide>0.) S.GuideSide=FMath::FInterpConstantTo(S.GuideSide,Aside,Dt,bRoom?7.:2.);
    if(FMath::Abs(Wish)>.5) S.GuideTurn=FMath::Clamp(S.GuideTurn+(Wish>0.?-1.:1.)*Dt*150.,0.,180.);
    const double Facing=FMath::Cos(FMath::DegreesToRadians(S.GuideTurn));
    const double Aim=Wish*FMath::Max(0.,Facing*(Wish>0.?1.:-1.)), Before=S.GuideSpeed;
    S.GuideSpeed+=FMath::Clamp(Aim-S.GuideSpeed,-16.*Dt,(9.+Haste*.6)*Dt);
    if(bBlocked) S.GuideSpeed=0.;
    S.GuideX=FMath::Clamp(S.GuideX+S.GuideSpeed*Dt,at::VX(243.),at::VX(428.));
    const double Push=Dt>0.?(S.GuideSpeed-Before)/Dt*Facing:0.;
    S.GuideLean+=(FMath::Clamp(Push*.35,-3.5,3.5)-S.GuideLean)*(1.-FMath::Exp(-Dt*6.));
    const double Drift=Dt>0.?FMath::Clamp((S.GuideSide-SideWas)/Dt*2.6*Facing,-14.,14.):0.;       // its nose goes along when it steps aside
    S.GuideNose+=(Drift-S.GuideNose)*(1.-FMath::Exp(-Dt*7.));
    S.Guide->SetRelativeLocationAndRotation(FVector(S.GuideX,Lane+S.GuideSide,Ground+.02+.012*FMath::Sin(T*17.)*FMath::Min(1.,FMath::Abs(S.GuideSpeed)/6.))*100.,FRotator(S.GuideLean,S.GuideTurn+S.GuideNose,0.));
    for(int k=0;k<2;k++) if(S.GuideLamp[k]) S.GuideLamp[k]->SetVisibility(FMath::Fmod(T*(bHere?1.7:.8)+k*.5,1.)<.5);
}
