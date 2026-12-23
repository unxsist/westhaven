// The house of the two teams: the lever that chooses the evening, his place in the dressing room, the cabinet that fills with his cups, the busts beside the
// pitch, the lamps that run round, the turnstiles on the square. Built by IslandStadionBouw.inl.
#include "IslandStadionShow.h"
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace stadionhuis
{
constexpr double Up=9.5;                                          // degrees that the lever leans away from him while it waits
double LeverAt(double Age)                                        // a pull towards him, and back with a little bounce
{
    if(Age>1.5) return -Up;
    if(Age<.16) return FMath::Lerp(-Up,68.,FMath::SmoothStep(0.,.16,Age));
    const double Back=Age-.16; return -Up+(68.+Up)*FMath::Exp(-5.2*Back)*FMath::Cos(7.4*Back);
}
}

void FStadionShow::AnimateHuis(double Dt)
{
    using namespace stadionhuis;
    if(!Huis.bReady) return;
    auto& Game=Pawn.Game; auto& S=Game.stadion; auto& Sounds=Pawn.Sounds; auto& Effects=Pawn.Effects;
    const FVector Eye=Pawn.Camera->GetComponentLocation()*.01; const Pose& P=Game.Player();
    const double Far=FVector2D::Distance({Eye.X,Eye.Y},{PitchX,0.});
    const bool bWalks=Game.active==Foot;

    // ---- Lamps: arrows of light after a goal and with the cup, dark for a moment while one evening makes way for another.
    const bool bParty=S.here && (Volk.Flits>0. || S.match.phase==voetbal::Phase::Goal || (S.match.phase==voetbal::Phase::Cup && S.match.bearer>=0) || Huis.Hoist<4.);
    Huis.Feest=FMath::FInterpTo(Huis.Feest,bParty?1.:0.,Dt,bParty?14.:1.6);
    const double Dark=S.change>0.?FMath::SmoothStep(0.,.22,.5-FMath::Abs(S.change-.5)):0.;
    if(Far<1500.) for(auto* Skin:Huis.Boards) if(Skin) { Skin->SetScalarParameterValue(TEXT("Feest"),float(Huis.Feest)); Skin->SetScalarParameterValue(TEXT("Uit"),float(Dark)); }
    // The beams in the evening sky lean and turn slowly, quicker when there is something to be glad about.
    const double Night=1.-Game.weather.Daylight(); const bool bBeams=Night>.35 && Far<2600.;
    // The masts go on with a clunk that he hears: when evening falls while he is there, and when the other evening is lit.
    const int Mast=Night>.35 && Dark<.5; if(Mast!=Huis.Mast) { if(Mast && !Huis.Mast && Dt>0. && Far<240. && Sounds.Has(ESound::stadion_licht)) Sounds.Play(ESound::stadion_licht,.8/(1.+FMath::Square(Far/140.))); Huis.Mast=Mast; }
    for(int i=0;i<Huis.Beams.Num();i++) {
        auto* Beam=Huis.Beams[i]; if(Beam->IsVisible()!=bBeams) Beam->SetVisibility(bBeams);
        if(!bBeams) continue;
        const double T=Game.time*(.10+.02*i)+i*1.7, Quick=Game.time*1.4+i*PI*.5;
        const double Lean=16.+7.*FMath::Sin(T*1.7)+Huis.Feest*9.*FMath::Sin(Quick), Way=FMath::RadiansToDegrees(T*(i%2?1.:-1.))+Huis.Feest*40.*FMath::Sin(Quick*.7);
        Beam->SetRelativeRotation(FRotator(Lean,Way,0.));
        if(auto* Skin=Huis.BeamSkins[i]) {
            const FLinearColor White(1.f,.95f,.84f), Gold(1.f,.60f,.12f);
            Skin->SetVectorParameterValue(TEXT("Tint"),FMath::Lerp(White,Gold,float(i%2?Huis.Feest:0.)));
            Skin->SetScalarParameterValue(TEXT("Power"),float(.085*(1.+1.4*Huis.Feest)*FMath::Clamp((Night-.35)*2.4,0.,1.)*(1.-Dark)));
        }
    }

    // ---- What he does.
    const auto Puffs=[&](const FVector& At,int Count,FLinearColor One,FLinearColor Two,double Wild) {
        for(int i=0;i<Count;i++) {
            const double A=Effects.Random.FRandRange(0.f,6.283f), V=Effects.Random.FRandRange(.4,1.)*Wild;
            Effects.Emit(At,FVector(V*FMath::Cos(A),V*FMath::Sin(A),Effects.Random.FRandRange(.8,2.6)),i%2?One:Two,EIslandMask::Paper,Effects.Random.FRandRange(.9,1.7),.045,0.,2.8,Effects.Random.FRandRange(-6.,6.));
        }
    };
    // ---- The stars in the pavement: one for every cup. A new one waits until he is there to see it jump into its stone.
    if(Huis.Stars && Huis.Stones.Num()) {
        const int Won=FMath::Min(S.cups,Huis.Stones.Num()); Huis.StarAge+=Dt; bool bNew=false;
        if(Huis.StarsShown<0 || Huis.StarsShown>Won) { Huis.StarsShown=Won; bNew=true; }
        else if(Huis.StarsShown<Won && Huis.StarAge>.7 && FVector::Dist(Eye,Huis.Stones[Huis.StarsShown])<26.) {
            const FVector At=Huis.Stones[Huis.StarsShown++]; Huis.StarAge=0.; bNew=true;
            Sounds.Play(ESound::magic_sparkle,.6,0.,1.1); Sounds.Play(ESound::ding,.4,0.,1.3); Puffs(At+FVector(0.,0.,.4),18,FLinearColor(1.f,.62f,.08f,1.f),FLinearColor(.95f,.95f,.93f,1.f),1.6);
        }
        if(bNew || (Huis.StarsShown>0 && Huis.StarAge<1.4)) {
            TArray<FTransform> All;
            for(int i=0;i<Huis.StarsShown;i++) {
                const double T=i==Huis.StarsShown-1?FMath::Clamp(Huis.StarAge/1.2,0.,1.):1., Up=.9*FMath::Sin(PI*T)*(1.-T*.4);
                All.Add(FTransform(FRotator(0.,-90.+(1.-T)*540.,0.),(Huis.Stones[i]+FVector(0.,0.,Up))*100.,FVector(1.+.8*FMath::Sin(PI*T))));
            }
            if(Huis.Stars->GetInstanceCount()!=All.Num()) { Huis.Stars->ClearInstances(); if(All.Num()) Huis.Stars->AddInstances(All,false,true); }
            else Huis.Stars->BatchUpdateInstancesTransforms(0,All,true,true,true);
        }
    }
    if(S.cageGoals!=Huis.CageWas) {
        // A goal in the cage: everybody round it is glad.
        Huis.CageWas=S.cageGoals;
        const FVector At(Stadion::CageX,Stadion::CageY+(S.cageSide?1.:-1.)*(Stadion::CageLong+.3),Ground+.9); const double Loud=1./(1.+FMath::Square(FVector::Dist(Eye,At)/16.));
        Sounds.Play(ESound::kids_yay,.7*Loud); Sounds.Play(ESound::ding,.5*Loud,0.,1.2);
        Puffs(At,26,FLinearColor(.95f,.95f,.93f,1.f),S.cageSide?FLinearColor(.02f,.18f,.8f,1.f):FLinearColor(.85f,.03f,.03f,1.f),1.8);
    }
    const FLinearColor White(.95f,.95f,.93f,1.f), Black(.02f,.02f,.022f,1.f), Gold(1.f,.62f,.08f,1.f);
    Huis.LeverAge+=Dt; Huis.Hoist+=Dt;
    if(Game.used>=0 && Game.used<int(Game.spots.size())) {
        const char* Id=Game.spots[size_t(Game.used)].id;
        const auto Is=[&](const char* Name) { return !FCStringAnsi::Strcmp(Id,Name); };
        const FVector Me(P.x,P.y,P.z);
        if(Is("stadion_hendel") && Huis.LeverAge>.7) {
            Huis.LeverAge=0.; S.Pull();
            if(Sounds.Has(ESound::stadion_hendel)) Sounds.Play(ESound::stadion_hendel,.9); else Sounds.Play(ESound::metal_clank,.75,0.,.8);
            Sounds.Play(ESound::drum_fill,.55); Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,2.5);
            Puffs(Huis.LeverAt+FVector(0.,0.,1.7),14,Gold,White,1.6);
        } else if(Is("stadion_trommel")) {
            S.Drum();                                                              // the stand answers: AnimatePubliek
        } else if(Is("stadion_nummer")) {
            S.Number(); Sounds.Play(ESound::pop,.6,0.,1.1); Sounds.Play(ESound::magic_sparkle,.4,0.,1.2); Puffs(Me+FVector(0.,-.9,1.8),16,White,Gold,1.3);
        } else if(Is("stadion_beker") && Huis.Hoist>2.5) {
            Huis.Hoist=0.; Sounds.Play(ESound::chime_win,.55); Sounds.Play(ESound::kids_yay,.6); Sounds.Play(ESound::crowd_cheer,.35); Puffs(Huis.Pillar+FVector(0.,0.,1.2),40,Gold,White,2.4);
        } else if(Is("stadion_friet") || Is("stadion_ijs")) {
            // As at the fair (IslandTreats.cpp): the same again is a fresh one. AnimateTreats makes the sound of getting it.
            auto& Q=Game.fair.treats; const auto Gives=Is("stadion_ijs")?Treats::Cornet:Treats::Chips;
            Q.shade=Q.holds==Gives?Q.shade+1:0; Q.holds=Gives; Q.left=1.; ++Q.gifts;
            Puffs(Me+FVector(-.7,0.,1.3),10,Gives==Treats::Cornet?FLinearColor(1.f,.55f,.75f,1.f):Gold,White,1.1);
        } else for(int k=0;k<3;k++) {
            static const char* const Puts[]={"stadion_hemd","stadion_handschoen","stadion_ander"};
            if(!Is(Puts[k])) continue;
            S.Take(k); Puff=1.; Sounds.Play(ESound::pop,.6,0.,k==1?.85:1.); Sounds.Play(ESound::magic_sparkle,.35);
            Puffs(Huis.PopAt[k]+FVector(0.,.3,1.2),14,k==1?Gold:k==2?FLinearColor(.85f,.16f,.04f,1.f):Black,White,1.4);
        }
    }
    if(Huis.Lever && (Huis.LeverAge<1.7 || Dt<=0.)) {
        // Its axle lies along its own x; the component looks at the wall of the tunnel.
        Huis.Lever->SetRelativeRotation((FQuat(FVector::UpVector,PI*.5)*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-LeverAt(Huis.LeverAge)))).Rotator());
    }
    if(Huis.Choice && Huis.Pick!=int(S.wish)) { Huis.Pick=int(S.wish); Huis.Choice->SetScalarParameterValue(TEXT("Pick"),float(Huis.Pick)); }

    // ---- The turnstiles: a third of a turn with whoever walks through. Where he is says how far they are, so they never lag behind him.
    if(Far<260.) for(auto& Arm:Huis.Arms) {
        const double Along=P.x-Arm.Lane.X, Aside=FMath::Abs(P.y-Arm.Lane.Y); double Turn=0.;
        const bool bIn=bWalks && Aside<.62 && FMath::Abs(Along)<.62;
        if(bIn) Turn=120.*FMath::SmoothStep(-.62,.62,Along);
        const int Third=bIn?int(Turn/60.):-1;
        if(bIn && Arm.Third>=0 && Third!=Arm.Third) { if(Sounds.Has(ESound::stadion_poortje)) { if(Third) Sounds.Play(ESound::stadion_poortje,.7); } else Sounds.Play(ESound::metal_clank,.32,0.,1.6); Sounds.Play(ESound::ding,.30,0.,1.25); }
        Arm.Third=Third;
        if(Turn==Arm.Turn) continue;
        Arm.Turn=Turn;
        // Round the leaning axle through (0, 0, .92) of the model (Tools/stadion/bouw.py: draaiarm).
        const FQuat Own(FVector(-.5774,0.,-.8165),FMath::DegreesToRadians(Turn)), Stand(FVector::UpVector,PI*.5);
        const FVector Hub(0.,0.,92.), Foot_(Arm.Lane.X*100.,(Arm.Lane.Y+.42)*100.,(Ground+.05)*100.);
        Arm.Body->SetRelativeLocationAndRotation(Foot_+Stand.RotateVector(Hub-Own.RotateVector(Hub)),Stand*Own);
    }

    Statue(Dt);

    // ---- Inside: the lamps burn while he is near, the shirt on his hook has his name, the cabinet has one cup more for every cup he won.
    const bool bNear=FMath::Abs(Eye.X-PitchX)<30. && Eye.Y<-24. && Eye.Y>-84. && Eye.Z<Ground+9.;
    if(bNear && !Huis.Lights.Num()) for(const auto& L:Huis.Lamps) {
        auto* Glow=NewObject<UPointLightComponent>(&Pawn);
        Glow->SetupAttachment(Pawn.GetRootComponent()); Glow->SetMobility(EComponentMobility::Movable); Glow->SetRelativeLocation(L.At*100.);
        Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetIntensity(L.Power); Glow->SetAttenuationRadius(L.Reach*100.f); Glow->SetLightColor(FLinearColor(1.f,.90f,.76f)); Glow->SetSourceRadius(24.f);
        Glow->SetCastShadows(false); Glow->SetVisibility(false); Glow->RegisterComponent(); Huis.Lights.Add(Glow);
    }
    if(bNear!=Huis.bLit) { Huis.bLit=bNear; for(auto* L:Huis.Lights) L->SetVisibility(bNear); }
    if(!bNear) return;
    if(Volk.Under>0.) for(int i=0;i<Huis.Lights.Num();i++) Huis.Lights[i]->SetIntensity(Huis.Lamps[i].Power*float(1.-.38*Volk.Thump));       // the stamping over his head (AnimatePubliek)
    PaintBack();
    if(Huis.Hook && Back) Huis.Hook->SetTextureParameterValue(TEXT("Map"),Back);
    const double Lift=Huis.Hoist<3.?FMath::Sin(PI*FMath::Clamp(Huis.Hoist/3.,0.,1.)):0.;
    const int Count=FMath::Min(S.cups,Huis.Shelves.Num());
    if(Huis.Cups && (Huis.Shown!=Count || Huis.Hoist<3.2)) {
        TArray<FTransform> All;
        All.Add(FTransform(FRotator(0.,Huis.Hoist<3.2?360.*FMath::SmoothStep(0.,3.,Huis.Hoist):0.,0.),(Huis.Pillar+FVector(0.,0.,.55*Lift))*100.,FVector(1.45)));
        for(int i=0;i<Count;i++) All.Add(FTransform(FRotator(0.,i*37%41-20.,0.),Huis.Shelves[i]*100.,FVector(.64+.07*(i*7%5)/4.)));
        if(Huis.Cups->GetInstanceCount()!=All.Num()) { Huis.Cups->ClearInstances(); Huis.Cups->AddInstances(All,false,true); }
        else Huis.Cups->BatchUpdateInstancesTransforms(0,All,true,true,true);
        Huis.Shown=Count;
    }
}

// Himself in gold in the middle of the square, his arms round the cup above his head. It is not there before he won one: then the plinth waits. The first time
// it comes up in a cloud of paper.
void FStadionShow::Statue(double Dt)
{
    auto& Game=Pawn.Game; const auto& S=Game.stadion;
    const FVector Eye=Pawn.Camera->GetComponentLocation()*.01; const double Far=FVector::Dist(Eye,Huis.StatueAt);
    if(Huis.CupsWas>=0 && !Huis.CupsWas && S.cups>0) Huis.Unveil=0.;
    Huis.CupsWas=S.cups; Huis.Unveil+=Dt;
    const bool bSeen=S.cups>0 && Far<220. && Pawn.Cast2.Hero.Body[1];
    if(!bSeen) { if(Golden.bShown) { for(auto* Part:Golden.Body) if(Part) Part->SetVisibility(false); Golden.bShown=false; } if(GoldCup) GoldCup->SetVisibility(false); return; }
    const bool bNew=!Golden.Body[1] || Golden.Mark!=KitMark();
    Dress(Golden,false);
    if(!Golden.Body[1]) return;
    if(bNew || !Golden.bShown) {
        // Everything he wears, his skin and his hair: the same gold.
        const FLinearColor Tone(.86f,.50f,.075f,1.f);
        for(auto* Part:Golden.Body) if(Part) for(int i=0;i<Part->GetNumMaterials();i++) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(i))) {
            for(const TCHAR* Name:{TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")}) Skin->SetVectorParameterValue(Name,Tone);
            Skin->SetVectorParameterValue(TEXT("SkinIs"),FLinearColor(0.f,0.f,0.f,0.f)); Skin->SetScalarParameterValue(TEXT("Wet"),.55f);
        }
        // One moment of the movement with the cup held high, for good.
        voetbal::Shape Lifts; Lifts.doing=uint8(voetbal::Do::Lift); double Rise=0.; FActor Still; Move(Still,Lifts,.5,false,1.,0.,Golden.Rows,Rise);
    }
    const double Size=2.25, Up=FMath::SmoothStep(.4,1.6,Huis.Unveil);
    const FTransform To(FRotator(0.,90.,0.),Huis.StatueAt*100.,FVector(Size*FMath::Max(.01,Up)));
    for(auto* Part:Golden.Body) if(Part) {
        if(!Part->IsVisible()) Part->SetVisibility(true);
        Part->BatchUpdateInstancesTransforms(0,TArray<FTransform>{To},TArray<FTransform>{To},true,false,false); Part->SetCustomData(0,0,TConstArrayView<float>(Golden.Rows,9),true);
    }
    Golden.bShown=true;
    if(!GoldCup && Cup) {
        GoldCup=NewObject<UStaticMeshComponent>(&Pawn); GoldCup->SetupAttachment(Pawn.GetRootComponent()); GoldCup->SetMobility(EComponentMobility::Movable); GoldCup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GoldCup->SetStaticMesh(Cup->GetStaticMesh()); GoldCup->RegisterComponent();
    }
    if(GoldCup) { GoldCup->SetVisibility(true); GoldCup->SetWorldTransform(FTransform(FRotator::ZeroRotator,(Huis.StatueAt+FVector(0.,0.,1.36*Size*Up))*100.,FVector(Size*FMath::Max(.01,Up)))); }
    if(Huis.Unveil<2.2) for(int i=0;i<3;i++) {
        const double A=Pawn.Effects.Random.FRandRange(0.f,6.283f);
        Pawn.Effects.Emit(Huis.StatueAt+FVector(1.3*FMath::Cos(A),1.3*FMath::Sin(A),Pawn.Effects.Random.FRandRange(0.,2.5)),FVector(1.6*FMath::Cos(A),1.6*FMath::Sin(A),Pawn.Effects.Random.FRandRange(1.,3.)),i%2?FLinearColor(1.f,.62f,.08f,1.f):FLinearColor(.95f,.95f,.93f,1.f),EIslandMask::Paper,1.6,.06,0.,2.6,7.);
    }
}

// It turns after the ball by itself, and to whoever comes and stands before it: then the red lamp is for him, his face is on the big screen, and the stand is glad.
void FStadionShow::AnimateTv(double Dt)
{
    if(!Tv.Head) return;
    auto& Game=Pawn.Game; const auto& S=Game.stadion; const Pose& P=Game.Player(); const FVector Eye=Pawn.Camera->GetComponentLocation()*.01;
    Tv.Quiet=FMath::Max(0.,Tv.Quiet-Dt);
    if(!S.here || FVector::Dist(Eye,Tv.At)>220.) { Tv.On=Tv.Sees=0.; return; }
    const bool bFoot=Game.active==Foot; const double Dx=P.x-Tv.At.X, Dy=P.y-Tv.At.Y, Far=FMath::Sqrt(Dx*Dx+Dy*Dy), To2=FMath::Atan2(Dy,Dx);
    const bool bBefore=FMath::Abs(FMath::FindDeltaAngleRadians(PI,To2))<1.3 && P.z<Ground+3.;      // on the side of the grass
    const bool bSees=bBefore && Far>.7 && Far<(bFoot?4.6:11.) && FMath::Abs(P.speed)<(bFoot?2.4:6.);
    Tv.Sees=FMath::Clamp(Tv.Sees+(bSees?Dt:-2.*Dt),0.,.6);
    const bool bWas=Tv.On>0.; if(bSees && Tv.Sees>=.35) Tv.On=1.6; else Tv.On=FMath::Max(0.,Tv.On-Dt);
    if(Tv.On>0. && !bWas) {
        Pawn.Sounds.Play(ESound::radio_beep,.22,0.,1.6);
        if(Tv.Quiet<=0.) { Tv.Quiet=16.; Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,2.4); Pawn.Sounds.Play(ESound::kids_yay,.4); Volk.Push=1.4; }
    }
    // Slowly, like somebody who does this every week.
    const auto& B=S.match.ball; const bool bBall=S.Busy() && S.match.phase!=voetbal::Phase::Empty;
    const FVector Lens=Tv.At+FVector(0.,0.,1.20), Aim=bBefore && Far<8. && Far>.5?FVector(P.x,P.y,P.z+(bFoot?1.1:1.4)):bBall?FVector(PitchX+B.x,B.y,Ground+.3+B.z):FVector(PitchX+18.*FMath::Sin(Game.time*.17),26.*FMath::Sin(Game.time*.23),Ground+.8);
    const double Want=PI+FMath::Clamp(FMath::FindDeltaAngleRadians(PI,FMath::Atan2(Aim.Y-Lens.Y,Aim.X-Lens.X)),-1.35,1.35), Up=FMath::Clamp(FMath::Atan2(Aim.Z-Lens.Z,FMath::Max(.6,FVector::Dist2D(Aim,Lens))),-.5,.5);
    const double K=1.-FMath::Exp(-Dt*5.), Yaw=Tv.Yaw+FMath::Clamp((Want-Tv.Yaw)*K,-Dt*2.4,Dt*2.4), Tip=Tv.Tip+FMath::Clamp((Up-Tv.Tip)*K,-Dt*1.2,Dt*1.2);
    if(FMath::Abs(Yaw-Tv.Yaw)+FMath::Abs(Tip-Tv.Tip)>1.e-5) { Tv.Yaw=Yaw; Tv.Tip=Tip; Tv.Head->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Tip),FMath::RadiansToDegrees(Yaw),0.)); }
}
