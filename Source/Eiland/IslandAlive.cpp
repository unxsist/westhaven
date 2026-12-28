// The hero comes alive. His clips (IslandPoses.inl) are taken apart and put together again every picture: the way he walks flows
// into the way he runs, a new movement starts from wherever he is, and on top of it he looks at what is interesting, blinks,
// breathes, gets out of breath, leans, puts his feet on the slope he stands on, and cannot stand still for long. The bones go to
// the card as a small texture of two rows, this picture and the one before, as those of his dog do.
#include "IslandBlokShow.h"
#include "IslandGame.h"
#include "IslandStadionShow.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"
#include "IslandPoses.inl"
#include "IslandTred.h"
#include "IslandGang.inl"
#include <cstring>
#include "IslandZit.inl"
#include "IslandWagensStand.inl"
#include "IslandGrijp.inl"
#include "IslandHeldPose.inl"
#include "IslandHeldKern.h"
#include "IslandHeldShow.h"
#include "IslandDierenHanden.inl"
#include "IslandDuo.inl"

using namespace island;
using namespace alive;

struct FHeroAlive
{
    FGang Gang;                              // his movements and his feet: IslandGang.inl
    FHands Hands; int Throws=-1,Swings=-1; bool bMelon=false; int Stars=-1,Blokken=-1; FVector GripAt=FVector::ZeroVector, GripAxis=FVector::UpVector, BallAt=FVector::ZeroVector, CrownAt=FVector::ZeroVector, WandAt[2]{}, WandUp[2]{}; FQuat CrownTurn=FQuat::Identity; uint64 GripAge=0,CrownAge=0,WandAge=0;      // what his arms do on top of it: IslandGrijp.inl
    FDuoHands Two; FVector3f Hips=FVector3f(0.f,0.f,0.f); double Phase=0.;      // with somebody else: IslandDuo.inl; where his hips were drawn; his own time of the steps when he is not as big as the boy
    FStance Left; bool bLeaves=false;                             // how he sat, for when he gets out
    FSeated Seat; int SitsIn=-1; FVector SeatAt, SeatPace, Felt=FVector::ZeroVector; int SeatFor=0; double SeatOff=0.;      // and how he sits: IslandZit.inl
    FStands Feet;                                              // or stands, on a board and on skates: IslandWagensStand.inl
    FHeldPose Pak; FHeldCape Cape; FHeldWant PakWil; FVector PakVuist[2]{}; FTransform PakBot[FHeldShow::BotCount]; uint64 PakAge=0,PakBotAge=0;      // in one of his three suits: IslandHeldPose.inl
    FEase Burner;                                              // his right arm up to the cord of the burner, in the balloon that climbs
    // From the ground into his seat and out of it again: a hop, instead of here one moment and there the next.
    FTransform HopFrom, HopLast; double HopAge=9., HopLong=.36, HopHigh=0.; bool bHopSat=false, bHopKnown=false;
    double Hopping() const { return HopAge<HopLong?FMath::Clamp(HopAge/HopLong,0.,1.):1.; }
    TArray<float> Was;
    FEase Round, Yaw, Pitch, Eyes, EyesUp, Twist, Push, Hunch;
    double Clock=0., NextBlink=2., Blink=9., Exert=0., Breath=0., Pace=0., Heading=0., Joy=0.;
    double Darts=0., DartX=0., DartY=0., NextLook=1., Dull=0.;
    FVector Seen=FVector::ZeroVector; int Sees=-1; double SeesFor=0.;
    double Still=0., NextWhim=5., WhimAt=0., WhimFor=0.; EClip Whim=EClip::Count, Last=EClip::Count, Before=EClip::Count; int Waved=0, Whims=0;
    double Skid=9., Kick=9., Call=9., Soak=0., Shown=-1.;
    bool bWasSwimming=false, bFresh=true;
    FString Told; FVector Trod[2][2]; double Over[2][2]{}, Held[2]{}, Worst=0., All=0., Leap=0.; int Steps=0, Bad=0; bool bOn[2]{}; FQuat4f Turned[2][6]; int Seen2=0, LeapOf=0; bool bToldIn=false; double ToldFor=0., LeapAt=0., OffAt=0.;
    int Toasts=0; double ToastWas=0.; int Barks=0;
    double PoseAt=9.; EClip Pose=EClip::Hips;
    int Rewired=0; bool bTold=false;
    double Tuck=0.;                      // his arms close to him, beside a wall
    FRandomStream Dice{20261221};
};

// What he does by himself. True when it takes the place of standing still.
bool AIslandPilot::Whimsy(double Dt,double Speed,bool bStanding,int& Clip,double& Frame,double& Fade)
{
    if(!Alive) Alive=MakeShared<FHeroAlive>();
    auto& A=*Alive;
    const bool Swims=Game.Swimming();
    if(A.bWasSwimming && !Swims) { A.Soak=1.; A.Dull=-1.; }
    A.bWasSwimming=Swims;
    if(Swims) A.Soak=1.;
    else A.Soak=FMath::Max(0.,A.Soak-Dt/45.);
    A.Skid+=Dt; A.Kick+=Dt; A.Call+=Dt;
    // A ball that starts to roll at his feet was kicked.
    if(bStanding && A.Kick>1. && Speed>.8) for(const auto& Each:Game.props) {
        if((Each.kind!=Toy::Football && Each.kind!=Toy::Ball) || !Each.awake) continue;
        const auto& He=Game.Player();
        const double Dx=Each.x-He.x, Dy=Each.y-He.y;
        if(Dx*Dx+Dy*Dy<1.7 && FMath::Square(Each.vx)+FMath::Square(Each.vy)>FMath::Square(Speed+.8)) { A.Kick=0.; break; }
    }
    if(const auto& He=Game.stadion.Him();Game.stadion.plays && He.age<.05 && (He.does==voetbal::Do::Shoot || He.does==voetbal::Do::Pass)) A.Kick=0.;       // and in the match
    // Something good happened: it shows.
    if(Game.toastTime>A.ToastWas+.5 && (Game.toast==Toast::Star || Game.toast==Toast::AllStars || Game.toast==Toast::Ring || Game.toast==Toast::Strike || Game.toast==Toast::Goal || Game.toast==Toast::Landed || Game.toast==Toast::Rescue || Game.toast==Toast::Rainbow || Game.toast==Toast::Fresh)) {
        A.Joy=1.;
        if(bStanding && Speed<.3) { A.Whim=EClip::Cheer; A.WhimAt=0.; A.WhimFor=1.45; }
    }
    A.ToastWas=Game.toastTime;
    A.Joy=FMath::Max(0.,A.Joy-Dt/3.5);
    const double Was=A.Pace; A.Pace=Speed;
    if(!bStanding) { A.Still=0.; A.Whim=EClip::Count; return false; }
    // From a run to a stop within a step: heels in the ground.
    if(Dt>0. && Was>3.3 && Speed<Was-Dt*5. && A.Skid>1.2 && Game.motion.braking<=.01 && Game.motion.gait<Was) A.Skid=0.;
    if(A.Skid<.42 && Speed<3.4) { Clip=int(EClip::Skid); Frame=A.Skid*30.; Fade=.09; A.Still=0.; return true; }
    if(Speed>.12) { A.Still=0.; A.Whim=EClip::Count; A.NextWhim=4.+3.*A.Dice.FRand(); return false; }
    A.Still+=Dt;
    if(A.Dull<0. && A.Still>.12) { A.Dull=0.; A.Whim=EClip::Wipe; A.WhimAt=0.; A.WhimFor=Film(EClip::Wipe).Frames/30.; A.NextWhim=A.Still+7.; }
    if(A.Call<Film(EClip::Whistle).Frames/30. && A.Whim!=EClip::Whistle) { A.Whim=EClip::Whistle; A.WhimAt=0.; A.WhimFor=Film(EClip::Whistle).Frames/30.; }
    if(FilmWave() && A.Whim!=EClip::Wave) { A.Whim=EClip::Wave; A.WhimAt=0.; A.WhimFor=3.2; A.Waved++; }
    // To the little plane: his friends see him point, beckon and throw up his arms; what his own hands do with the wands is in HandsBusy.
    if(Game.werf.zwaai.mine) {
        const auto Arm=Game.werf.zwaai.arm; const EClip Says=Arm==Zwaai::Arm::Up?EClip::Cheer:Arm==Zwaai::Arm::Come?EClip::Come:Arm==Zwaai::Arm::Down?EClip::Count:EClip::Point;
        if(A.Whim!=Says) { A.Whim=Says; A.WhimAt=0.; } A.WhimFor=A.WhimAt+.4; A.NextWhim=A.Still+6.;
    }
    if(SamenShows() && A.Whim!=EClip::Point) { A.Whim=EClip::Point; A.WhimAt=0.; A.WhimFor=2.; }      // look over there! (IslandSamenKijk.cpp)
    if(A.Whim==EClip::Count && A.Still>A.NextWhim) {
        // What suits this moment: a hand out for the rain, arms round himself in the snow, a yawn at night, his hand over his eyes on a high place.
        const auto& W=Game.weather; const auto& P=Game.Player(); const double Night=W.Night(),Falls=FMath::Max(W.rain,W.snow),High=P.z-FMath::Max(0.,Terrain(P.x+30.,P.y))+(P.z>60.?20.:0.);
        const double Cold=FMath::Clamp(W.white*.8+W.snow*.5+(P.z>Snowline(P.x,P.y)?1.:0.),0.,1.3);
        if(A.Whims==0) A.Dice.Initialize(20261221+int32(FMath::Abs(P.x)*7.)+int32(FMath::Abs(P.y)*131.)+int32(Game.time*3.));
        const struct { EClip Which; double Long,Odds; } All[]={{EClip::Pockets,7.,.9},{EClip::Hop,2.2,.7},{EClip::Hips,4.,.25},{EClip::Stretch,2.8,Night>.5?1.6:A.Still>16.?.4:0.},{EClip::Wave,3.2,.8},{EClip::Dance,3.6,.35},
            {EClip::Heels,5.6,1.1},{EClip::Arms,4.4,1.},{EClip::Scratch,2.75,.8},{EClip::Peer,3.6,High>14.?2.2:Night>.5?.1:.7},{EClip::Squat,4.6,Falls>.3?.2:.8},{EClip::Shiver,4.6,Cold>.3?2.4*Cold:0.},
            {EClip::Drops,3.4,Falls>.15?2.6:0.},{EClip::Plane,3.3,.6},{EClip::Stone,2.3,.8},{EClip::Guitar,4.,.55},{EClip::Selfie,3.2,Falls>.3?0.:High>14.?1.6:.45}};
        const auto Shuns=[&](EClip Which) { return Which==A.Last || Which==A.Before; };
        double Sum=0.; for(const auto& One:All) if(!Shuns(One.Which)) Sum+=One.Odds;
        double Pick=Sum*A.Dice.FRand();
        // The first long wait: he turns round to who is playing, and waves.
        const bool Hello=A.Still>8. && A.Waved==0;
        for(const auto& One:All) if(!Shuns(One.Which) && One.Odds>0.) {
            Pick-=One.Odds;
            if(Hello?One.Which==EClip::Wave:Pick<=0.) { A.Whim=One.Which; A.WhimFor=One.Long; break; }
        }
        if(A.Whim==EClip::Wave) A.Waved++;
        A.WhimAt=0.; A.Before=A.Last; A.Last=A.Whim; A.Whims++;
    }
    if(A.Whim==EClip::Count) return false;
    const double Was2=A.WhimAt; A.WhimAt+=Dt;
    // What comes of it: the stone rolls away, and what he looked at on the ground flies up.
    if(A.Whim==EClip::Stone && Was2<1.2 && A.WhimAt>=1.2) {
        const auto& P=Game.Player(); const FVector To(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        Effects.Emit(FVector(P.x,P.y,P.z+.08)+To*.32,To*4.6+FVector(0.,0.,1.7),FLinearColor(.34f,.31f,.27f),EIslandMask::Core,1.3,.05,.05,9.);
        for(int n=0;n<4;n++) Effects.Emit(FVector(P.x,P.y,P.z+.05)+To*.3,To*(.6+.3*n)+FVector(0.,0.,.4),FLinearColor(.5f,.45f,.38f,.4f),EIslandMask::Core,.5,.05,.22,1.);
    }
    if(A.Whim==EClip::Selfie) {
        for(double Beep:{.7,1.3,1.9}) if(Was2<Beep && A.WhimAt>=Beep) Sounds.Play(ESound::radio_beep,.12,0.,1.4);
        if(Was2<2.5 && A.WhimAt>=2.5) Sounds.Play(ESound::camera_flash,.42);
    }
    if(A.Whim==EClip::Squat && Was2<3.0 && A.WhimAt>=3.0) {
        const auto& P=Game.Player(); const FVector To(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Side(-To.Y,To.X,0.);
        for(int n=0;n<5;n++) Effects.Emit(FVector(P.x,P.y,P.z+.12)+To*.40,To*(.35+.12*n)+Side*(.5*FMath::Sin(n*2.1))+FVector(0.,0.,.9+.22*n),FLinearColor::MakeFromHSV8(uint8(28+n*9),190,255),EIslandMask::Core,1.8,.045,.02,-.25);
    }
    if(A.WhimAt>A.WhimFor) { A.Whim=EClip::Count; A.NextWhim=A.Still+1.6+3.4*A.Dice.FRand(); Fade=.35; return false; }
    Clip=int(A.Whim); Frame=A.WhimAt*30.; Fade=A.Whim==EClip::Wipe || A.Whim==EClip::Cheer || A.Whim==EClip::Whistle?.12:.32;
    return true;
}

// The whole figure turned round to the camera, for a wave.
double AIslandPilot::HeroSpin(double Dt)
{
    if(!Alive || !Camera) return 0.;
    auto& A=*Alive;
    double Goal=0.;
    if(A.Whim==EClip::Wave) {
        const auto& P=Game.Player();
        const FVector Eye=Camera->GetComponentLocation()*.01;
        Goal=Wrap(FMath::Atan2(Eye.Y-P.y,Eye.X-P.x)-P.yaw);
        if(FMath::Abs(Goal)>2.6 && Goal*A.Round.At<0.) Goal+=A.Round.At>0.?2.*PI:-2.*PI;         // no way back halfway
    }
    A.Round.To(Goal,A.Whim==EClip::Wave?7.:12.,Dt);                                              // his feet step along by themselves
    if(Goal==0. && FMath::Abs(A.Round.At)<.002 && FMath::Abs(A.Round.Speed)<.01) A.Round=FEase();
    return A.Round.At;
}

// What there is to see from here. In the world, in metres; false when there is nothing in particular.
bool AIslandPilot::Curious(double Dt,FVector& At)
{
    auto& A=*Alive;
    const Pose& P=Game.Player();
    const FVector Me(P.x,P.y,P.z+1.15);
    const auto Where=[&](int Which,FVector& To) {
        if(Which<0) return false;
        if(Which==1) { if(!Game.pet.Visible()) return false; const Pose D=Game.pet.World(Game); To=FVector(D.x,D.y,D.z+.35); return true; }
        if(Which>=10 && Which<30) { const Friend& F=FriendOf(Who(Which-10+1)); To=FVector(F.x,F.y,Terrain(F.x,F.y)+1.5); return true; }
        if(Which>=100 && Which<100+int(VehicleCount)) { const Pose& R=Game.fleet[size_t(Which-100)]; To=FVector(R.x,R.y,R.z+.9); return true; }
        if(Which>=1000 && Folk.IsValidIndex(Which-1000)) { const FFolk& F=Folk[Which-1000]; To=FVector(F.Spot.X,F.Spot.Y,F.Z+1.4*F.Size); return true; }
        return false;
    };
    if(RaketRises(.3)) {                                         // there it goes! From wherever he stands
        const auto N=Game.space.Nose(); const double Off=FMath::Abs(Wrap(FMath::Atan2(N.y-P.y,N.x-P.x)-P.yaw)); if(Off<1.9) { At=FVector(N.x,N.y,N.z); return true; }
    }
    A.SeesFor-=Dt; A.NextLook-=Dt;
    if(A.NextLook<=0.) {
        A.NextLook=2.2+3.2*A.Dice.FRand(); A.Sees=-1;
        TArray<TPair<int,double>,TInlineAllocator<16>> Pool;
        const auto Try=[&](int Which,double Reach,double Odds) {
            FVector To; if(!Where(Which,To)) return;
            const double D=FVector::Dist(To,Me), Off=FMath::Abs(Wrap(FMath::Atan2(To.Y-Me.Y,To.X-Me.X)-P.yaw));
            if(D<Reach && D>.5 && Off<1.45) Pool.Emplace(Which,Odds*(1.2-D/Reach));
        };
        Try(1,9.,1.);
        if(bStory) for(int i=0;i<int(IslandHero::ECharacter::Count);i++) Try(10+i,18.,1.4);
        for(int i=1;i<int(VehicleCount);i++) if(Game.present[size_t(i)] && i!=int(Game.active)) Try(100+i,12.,.8);
        int Near=-1; double Best=11.;
        for(int i=0;i<Folk.Num();i++) { const double D=FMath::Abs(Folk[i].Spot.X-P.x)+FMath::Abs(Folk[i].Spot.Y-P.y); if(D<Best) { Best=D; Near=i; } }
        if(Near>=0) Try(1000+Near,11.,1.1);
        double Sum=.5; for(const auto& One:Pool) Sum+=One.Value;             // or just ahead
        double Pick=Sum*A.Dice.FRand()-.5;
        if(Pick>0.) for(const auto& One:Pool) if((Pick-=One.Value)<=0.) { A.Sees=One.Key; A.SeesFor=1.4+1.8*A.Dice.FRand(); break; }
    }
    return A.SeesFor>0. && Where(A.Sees,At);
}

// In a film: how far a foot slides that stands on the ground, and how much a thigh, a shin or an arm changes its speed from one picture to the next.
template<class FBones,class FGround> void AIslandPilot::HeroTell(const FBones& Bones,const FTransform& Body,const FGround& Soil,bool bFree,double Dt)
{
    auto& A=*Alive;
    const FString Now=FilmName();
    if(Now!=A.Told) {
        if(!A.Told.IsEmpty()) UE_LOG(LogTemp,Display,TEXT("ISLAND_FEET %s: %d steps, a standing foot slid %.2f cm on average, %.2f at most, %d more than 2 cm; greatest leap of a limb %.0f degrees a second, limb %d at %.2f s"),*A.Told,A.Steps,A.Steps?A.All/A.Steps:0.,A.Worst,A.Bad,A.Leap,A.LeapOf,A.LeapAt);
        if(!A.Told.IsEmpty() && A.SeatOff>=0.) UE_LOG(LogTemp,Display,TEXT("ISLAND_SEAT %s: his hands at most %.2f cm from where they hold on; at %.2f s; greatest leap of a limb %.0f degrees a second, limb %d at %.2f s"),*A.Told,A.SeatOff,A.OffAt,A.Leap,A.LeapOf,A.LeapAt);
        A.SeatOff=-1.; A.Told=Now; A.ToldFor=A.LeapAt=A.OffAt=0.; A.Worst=A.All=A.Leap=0.; A.Steps=A.Bad=A.Seen2=0; A.Held[0]=A.Held[1]=0.; A.bOn[0]=A.bOn[1]=false;
    }
    if(Now.IsEmpty() || Dt<=0.) return;
    if(const bool bIn=A.SitsIn>=0;bIn!=A.bToldIn) { A.bToldIn=bIn; A.Seen2=0; }                 // his limbs are counted against his ride, or against the world
    ++A.Seen2; A.ToldFor+=Dt;
    if(A.SitsIn>=0 && A.Seen2>3 && A.Seat.Far>A.SeatOff) { A.SeatOff=A.Seat.Far; A.OffAt=A.ToldFor; }
    for(int e=0;e<2;e++) {
        const int F=e?B::FootR:B::FootL; double Slid=1.e9;
        for(int k=0;k<2;k++) {
            const FVector3f Rest(0.f,k?7.4f:-4.f,-B::Rest[F].Z+(k?1.2f:.4f));
            const FVector At=Body.TransformPosition(FVector(Bones.P[F]+Bones.G[F].RotateVector(Rest)));
            const double Over=At.Z-Soil(At.X*.01,At.Y*.01,0.)*100.-(k?1.2:.4);
            if(A.Seen2>2 && Over<.6 && A.Over[e][k]<.6) Slid=FMath::Min(Slid,FVector::Dist2D(At,A.Trod[e][k]));
            A.Trod[e][k]=At; A.Over[e][k]=Over;
        }
        if(Slid<1.e8 && !bFree) { A.Held[e]+=Slid; A.bOn[e]=true; A.Worst=FMath::Max(A.Worst,A.Held[e]); }
        else if(A.bOn[e]) { A.Steps++; A.All+=A.Held[e]; A.Bad+=A.Held[e]>2.; A.Held[e]=0.; A.bOn[e]=false; }
    }
    static const int Limbs[]={B::ThighL,B::ShinL,B::ThighR,B::ShinR,B::UarmL,B::UarmR};
    for(int i=0;i<6;i++) {
        const FQuat4f Q=FQuat4f(Body.GetRotation())*Bones.G[Limbs[i]];
        const auto Spun=[](const FQuat4f& To,const FQuat4f& From) { FQuat4f D=To*From.Inverse(); if(D.W<0.f) D=FQuat4f(-D.X,-D.Y,-D.Z,-D.W); return FVector3f(D.X,D.Y,D.Z)*2.f; };
        const double Jerk=double((Spun(Q,A.Turned[0][i])-Spun(A.Turned[0][i],A.Turned[1][i])).Size())*57.29578/Dt;
        if(A.Seen2>3 && Jerk>A.Leap) { A.Leap=Jerk; A.LeapOf=i; A.LeapAt=A.ToldFor; }
        A.Turned[1][i]=A.Turned[0][i]; A.Turned[0][i]=Q;
    }
}

// Where he is drawn while he gets in or out. Where is the place he belongs, and what he moves along with; the way there shrinks to nothing.
FTransform AIslandPilot::HeroHops(const FTransform& Where,bool bSits,double Dt)
{
    if(!Alive) Alive=MakeShared<FHeroAlive>();
    auto& A=*Alive;
    A.HopAge+=Dt;
    if(FMath::Max(OwnSeat.Inside(),OwnEyes.in)>.5) { A.HopAge=9.; A.HopLast=Where; A.bHopSat=bSits; A.bHopKnown=true; return Where; }      // he looks out of his own head: nothing hops
    if(A.bHopKnown && A.bHopSat!=bSits && Dt>0. && Cast2.Hero.bSeen) {
        const double Far=FVector::Dist(A.HopLast.GetLocation(),Where.GetLocation());
        if(Far<620.) { A.HopFrom=A.HopLast*Where.Inverse(); A.HopAge=0.; A.HopLong=FMath::Clamp(.27+Far*.0005,.30,.52); A.HopHigh=16.+Far*.10; } else A.HopAge=9.;
    }
    FTransform Now=Where;
    if(const double K=A.Hopping(); K<1.) {
        const double Goes=K*K*(3.-2.*K);
        FTransform Part; Part.Blend(A.HopFrom,FTransform::Identity,float(Goes));
        Now=Part*Where; Now.AddToTranslation(FVector(0.,0.,A.HopHigh*4.*K*(1.-K)));
    }
    A.HopLast=Now; A.bHopSat=bSits; A.bHopKnown=true;
    return Now;
}
// Where the stiff pieces of a suit hang on. K: how big his head is drawn against his body (Skull).
static void HeldBotten(const FBody& Bones,double K,FTransform* Out)
{
    static constexpr int Van[]={B::Pelvis,B::Chest,B::Head,B::UarmL,B::UarmR,B::FarmL,B::FarmR,B::HandL,B::HandR,B::ShinL,B::ShinR,B::FootL,B::FootR}; static_assert(UE_ARRAY_COUNT(Van)==FHeldShow::BotCount);
    for(int e=0;e<FHeldShow::BotCount;e++) {
        const int i=Van[e]; const FQuat4f& Q=Bones.G[i]; FVector3f T=Bones.P[i]-Q.RotateVector(B::Rest[i]); const bool bHead=i==B::Head && K<.999; if(bHead) T=Bones.P[B::Head]*float(1.-K)+T*float(K);
        Out[e]=FTransform(FQuat(Q),FVector(T),FVector(bHead?K:1.));
    }
}
// In one of his suits: where the figure is drawn when the wall, the thread or the wind has him, and how it is turned. False: he is on his own feet.
bool AIslandPilot::HeldStands(FTransform& Place,double Dt)
{
    if(!Alive) Alive=MakeShared<FHeroAlive>();
    auto& A=*Alive; const auto* K=Game.heldpak.operator->(); if(!K || Game.heldpak.pak==held::Pak::Geen || Game.active!=Foot) { if(A.Pak.In>0.) A.Pak.Forget(); return false; }
    auto& W=A.PakWil; const held::Houding H=K->Staat(Game); const Pose& P=Game.Player(); const bool bOn=Game.heldpak.Busy();
    W.Does=bOn?H.doet:0; W.Suit=H.pak; W.Turns=H.beurt; W.Since=H.sinds; W.Yaw=bOn?H.koers:P.yaw; W.Up=H.op; W.Along=H.langs; W.Swing=H.hoek; W.Bank=H.bank; W.Steep=H.helling; W.Fast=H.snel; W.Beat=H.klapt; W.Arc=H.boog; W.Gap=H.ruimte; W.Air=H.lucht;
    W.V=FVector3f(float(H.v.x),float(H.v.y),float(H.v.z)); W.Wall=FVector3f(float(H.wand.x),float(H.wand.y),0.f); W.Hook=FVector3f(float(H.haak.x),float(H.haak.y),float(H.haak.z)); W.bThread=bOn && H.draad; W.bTight=H.strak; W.bRope=bOn && H.touw; W.bWants=H.knop;
    A.Pak.Step(W,Dt,HeroTall); if(A.Pak.In<=0.) return false;
    const double In=FMath::SmoothStep(0.,1.,A.Pak.In); Place.SetRotation(FQuat::Slerp(Place.GetRotation(),FQuat(A.Pak.Turn),In).GetNormalized()); Place.SetLocation(FMath::Lerp(Place.GetLocation(),FVector(P.x,P.y,P.z)*100.+FVector(A.Pak.Off),In)); return true;
}
bool AIslandPilot::HeldFists(FVector* Out,int Who) const { if(Who>=0) return MateHeldFists(Who,Out); if(!Alive || Alive->PakAge+2<GFrameCounter) return false; Out[0]=Alive->PakVuist[0]; Out[1]=Alive->PakVuist[1]; return true; }
int AIslandPilot::HeldSide(int Who) const { return Who>=0?MateHeldSide(Who):Alive?Alive->Pak.Side:1; }
// The bones that the pieces of a suit hang on, for a doll that stands as he does when he does nothing (IslandHeldKleed.cpp).
void AIslandPilot::HeldPopStand(TArray<FTransform>& Bot) const
{
    using namespace alive; static constexpr int Van[]={B::Pelvis,B::Chest,B::Head,B::UarmL,B::UarmR,B::FarmL,B::FarmR,B::HandL,B::HandR,B::ShinL,B::ShinR,B::FootL,B::FootR}; static_assert(UE_ARRAY_COUNT(Van)==FHeldShow::BotCount);
    static FStance S; static FBody Q; Read(EClip::Idle,8.,S); FSeated::All(S,Q); Bot.Reset(); for(int i:Van) Bot.Add(FTransform(FQuat(Q.G[i]),FVector(Q.P[i]-Q.G[i].RotateVector(B::Rest[i]))));
}
bool AIslandPilot::HeldBot(int Which,FTransform& Out,int Who) const { if(Who>=0) return MateHeldBot(Who,Which,Out); if(!Alive || Alive->PakBotAge+2<GFrameCounter || Which<0 || Which>=FHeldShow::BotCount) return false; Out=Alive->PakBot[Which]; return true; }
bool AIslandPilot::HeroHopping() const { return Alive && Alive->Hopping()<1.; }

// The place of his seat in the ride he is in, for his hands (SeatOf in IslandCast.cpp).
bool AIslandPilot::SaddleOf(double* Saddle) const { FTransform Spot; bool bWheel=false,bStands=false; return SeatOf(Spot,bWheel,bStands,Saddle); }

void AIslandPilot::HeroForgets() { if(Alive) Alive->Gang.Forget(); }

// Where he is drawn, from where he is: his body comes a moment after his steering, floats over the steps of a stair, falls into a start,
// hangs back in a stop and leans into a bend. Radians and metres; Pitch (forward is below nothing) and Roll in degrees.
void AIslandPilot::HeroWeighs(double Dt,double Speed,bool bFeet,double Lift,double& Yaw,double& Z,double& Pitch,double& Roll)
{
    if(!Alive) Alive=MakeShared<FHeroAlive>();
    auto& G=Alive->Gang;
    const Pose& P=Game.Player();
    G.Weigh(bFeet?Speed:0.,FMath::RadiansToDegrees(Game.motion.lean),bFeet,Dt);
    // Along a fence he turns the way he goes, in stead of running sideways with his nose to it. Only as he is drawn: where he goes, and the camera, do not notice.
    Yaw=G.Feet.Heading(P.yaw+(bFeet?.85*Game.motion.beside:0.),Dt); Z=G.Feet.Height(P.z+Lift,bFeet?0.:P.vz,bFeet,Dt);
    Pitch=-G.Lean.At; Roll=G.Side.At;
}

// From a figure, as Stand has it, to the place of IslandDuo.h and back.
duo::Spot AIslandPilot::DuoSpot(const FTransform& Figure)
{
    const FVector At=Figure.GetLocation()*.01, Ahead=Figure.TransformVectorNoScale(FVector(0.,1.,0.));
    duo::Spot S; S.x=At.X; S.y=At.Y; S.z=At.Z; S.yaw=FMath::Atan2(Ahead.Y,Ahead.X); S.tall=Figure.GetScale3D().X; return S;
}
FTransform AIslandPilot::DuoAt(const duo::Spot& Where)
{
    FTransform At=FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(0.,FMath::RadiansToDegrees(Where.yaw),0.),FVector(Where.x,Where.y,Where.z)*100.);
    At.SetScale3D(FVector(Where.tall)); return At;
}
bool AIslandPilot::HeroTogether(int& Clip,double& Frame) const
{
    if(HeroDuo.What==EDuo::None) return false;
    const FVector Here=HeroDuo.bPlaced?HeroDuo.Own.GetLocation():FVector(Game.Player().x,Game.Player().y,0.)*100.;
    EClip Which=EClip::Idle; double Row=0.;
    if(!Together(HeroDuo.What,HeroDuo.T,HeroDuo.bFirst,duo::Flight(FVector::Dist2D(Here,HeroDuo.Other.GetLocation())*.01),Which,Row)) return false;
    Clip=int(Which); Frame=Row; return true;
}
// What they look at: each other, the ball, or the little camera.
FVector AIslandPilot::DuoLooks(const FTwo& Two,const FTransform& Body)
{
    const duo::Spot Me=DuoSpot(Body), You=DuoSpot(Two.Other); const duo::Spot &A=Two.bFirst?Me:You, &C=Two.bFirst?You:Me; duo::Dot D;
    if(Two.What==EDuo::Selfie) D=duo::Of(A,-.13,.46,1.27);
    else if(Two.What==EDuo::Ball) { if(Two.bBall) return Two.Ball; D=duo::BallAt(Two.T,A,C); if(Two.T<duo::Leaves*.6 && Two.bFirst) D=duo::Of(You,0.,0.,1.05); }
    else D=duo::Of(You,0.,.05,1.05);
    return FVector(D.x,D.y,D.z)*100.;
}

// Puts him together and sends him to the card. Clip and Frame: what the game wants of him; Speed: how fast he goes on foot, or below zero for a pose of its own.
// Whatever moves with his head: his face, his hair.
static bool Crown(int i) { return (i>=B::Head && i<=B::BrowR) || (i>=B::Tail1 && i<=B::Plait2R); }
// The bones as twelve numbers each, two pictures of them: this one and the one before. False when the card is not there yet.
// Skull: how big his head is against the rest of him. A boy has a big one; somebody of 1.66 metres with the same would be a giant boy.
static double Skull(double Big) { return 1.-.62*FMath::Clamp(Big-1.,0.,.35); }
static bool ToCard(UTexture2D* Card,const FBody& Bones,TArray<float>& Was,bool bAnew,double Head=1.)
{
    if(!Card || !Card->GetResource()) return false;
    const FVector3f Ax(1.f,0.f,0.f),Ay(0.f,1.f,0.f),Az(0.f,0.f,1.f);
    float* Sheet=new float[size_t(Floats)*2];
    for(int i=0;i<B::Bones;i++) {
        const FQuat4f& Q=Bones.G[i];
        FVector3f Cx=Q.RotateVector(Ax), Cy=Q.RotateVector(Ay), Cz=Q.RotateVector(Az), T=Bones.P[i]-Q.RotateVector(B::Rest[i]);
        if(Head<.999 && Crown(i)) { const float K=float(Head); T=Bones.P[B::Head]*(1.f-K)+T*K; Cx*=K; Cy*=K; Cz*=K; }
        float* O=Sheet+i*12;
        O[0]=Cx.X; O[1]=Cy.X; O[2]=Cz.X; O[3]=T.X;
        O[4]=Cx.Y; O[5]=Cy.Y; O[6]=Cz.Y; O[7]=T.Y;
        O[8]=Cx.Z; O[9]=Cy.Z; O[10]=Cz.Z; O[11]=T.Z;
    }
    if(Was.Num()!=Floats || bAnew) { Was.SetNumUninitialized(Floats); FMemory::Memcpy(Was.GetData(),Sheet,Floats*sizeof(float)); }
    FMemory::Memcpy(Sheet+Floats,Was.GetData(),Floats*sizeof(float));
    FMemory::Memcpy(Was.GetData(),Sheet,Floats*sizeof(float));
    auto* Region=new FUpdateTextureRegion2D(0,0,0,0,Wide,2);
    Card->UpdateTextureRegions(0,1,Region,Wide*16,16,reinterpret_cast<uint8*>(Sheet),[](uint8* Old,const FUpdateTextureRegion2D* Gone) { delete[] reinterpret_cast<float*>(Old); delete Gone; });
    return true;
}
static UTexture2D* BoneCard()
{
    auto* Card=UTexture2D::CreateTransient(Wide,2,PF_A32B32G32R32F);
    if(!Card) return nullptr;
    Card->SRGB=false; Card->Filter=TF_Nearest; Card->NeverStream=true; Card->AddressX=Card->AddressY=TA_Clamp;
    Card->UpdateResource();
    return Card;
}

// How far ahead of him a loose thing begins, from a place beside his chest; metres, a lot when there is nothing. High and Low: its top and its foot.
static double Faces(const island::Prop& Thing,const FVector& From,const FVector& Way,double& High,double& Low)
{
    struct FSize { double X,Y,Z; bool bBall; };
    const auto Of=[](Toy Kind)->FSize {                         // half of it, as IslandToys.cpp has it
        switch(Kind) {
        case Toy::Box: return {.5,.5,.5,false};
        case Toy::Barrel: case Toy::Fuel: return {.335,.335,.45,false};
        case Toy::Ball: return {.6,.6,.6,true};
        case Toy::Football: case Toy::Wrecker: return {1.,1.,1.,true};
        case Toy::Pin: return {.30,.30,.67,false};
        case Toy::Bale: return {.675,.45,.42,false};
        case Toy::Bin: return {.33,.38,.53,false};
        case Toy::Duck: return {.8,.52,.42,false};
        case Toy::Domino: case Toy::DominoRed: case Toy::DominoYellow: case Toy::DominoGreen: case Toy::DominoBlue: case Toy::DominoPink: return {.17,.6,1.2,false};
        case Toy::BrickRed: case Toy::BrickYellow: case Toy::BrickBlue: case Toy::BrickGreen: return {.6,.3,.3,false};
        default: return {0.,0.,0.,false};
        }
    };
    const FSize Half=Of(Thing.kind); if(Half.X<=0. || Thing.gone) return 1.e9;
    const FVector Mid(Thing.x,Thing.y,Thing.z+ToyMiddle(Thing.kind)*Thing.size), To=From-Mid;
    if(FMath::Abs(To.X)>3.2 || FMath::Abs(To.Y)>3.2 || FMath::Abs(To.Z)>3.) return 1.e9;
    const double K=Thing.size;
    if(Half.bBall) {
        const double R=Half.X*K,B=To|Way,C=To.SizeSquared()-R*R,D=B*B-C; High=Mid.Z+R; Low=Mid.Z-R;
        return D<0. || C<0.?1.e9:-B-FMath::Sqrt(D);
    }
    const FQuat Turn(Thing.q.x,Thing.q.y,Thing.q.z,Thing.q.w); const FVector O=Turn.UnrotateVector(To),V=Turn.UnrotateVector(Way),Up=Turn.UnrotateVector(FVector::UpVector),E(Half.X*K,Half.Y*K,Half.Z*K);
    const double Rise=FMath::Abs(Up.X)*E.X+FMath::Abs(Up.Y)*E.Y+FMath::Abs(Up.Z)*E.Z; High=Mid.Z+Rise; Low=Mid.Z-Rise;
    double In=-1.e9,Out=1.e9;
    for(int i=0;i<3;i++) {
        if(FMath::Abs(V[i])<1.e-6) { if(FMath::Abs(O[i])>E[i]) return 1.e9; continue; }
        const double T0=(-E[i]-O[i])/V[i],T1=(E[i]-O[i])/V[i]; In=FMath::Max(In,FMath::Min(T0,T1)); Out=FMath::Min(Out,FMath::Max(T0,T1));
    }
    return In>Out || Out<0.?1.e9:In;
}

// What his hands are at: a crate he runs into, his dog, a dinosaur, what he bought at the fair, a ball. Nothing of it changes the game.
template<class TStance,class TBody> void AIslandPilot::HandsBusy(int Doing,const FTransform& Body,double Real,double Dt,bool bRides,bool bUpright,TStance& S,TBody& Bones)
{
    auto& A=*Alive; const Pose& P=Game.Player(); const EClip Which=EClip(Doing);
    FHandsWant W;
    const bool Afoot=!bRides && !bDress && bUpright && Game.riding<0 && Game.active==Foot && !Game.Hauled() && HeroDuo.What==EDuo::None;
    W.bFree=Afoot;
    const auto& Q=Game.fair.treats;
    // ---- A throw: at the cans, and the melon for the T-rex.
    if(A.Throws>=0 && Q.throws!=A.Throws && Afoot) A.Hands.Throw(0);
    A.Throws=Q.throws;
    if(Game.dinos.melon.flies && Game.dinos.melon.his && !A.bMelon && Afoot) A.Hands.Throw(1);
    A.bMelon=Game.dinos.melon.flies;
    // The pillow comes over his head with both hands (IslandKussen.cpp).
    if(A.Swings>=0 && Game.kussen.swings!=A.Swings && Afoot) { A.Hands.Throw(1); A.Hands.Throws=1; }
    A.Swings=Game.kussen.swings;
    // ---- A star, on the run or in a jump: he snatches it out of the air. (Standing still he cheers with both arms.)
    if(A.Stars>=0 && Game.stars==A.Stars+1 && Afoot && (Real>.3 || Game.airborne)) {
        FVector To=Body.TransformVectorNoScale(FVector(-.3,1.,.6))*100.;
        if(Game.lastPickup>=0 && Game.lastPickup<int(Game.pickups.size())) { const auto& Star=Game.pickups[size_t(Game.lastPickup)]; To=FVector(Star.x,Star.y,Star.z)*100.-Body.TransformPosition(FVector(0.,0.,82.)); }
        A.Hands.Grab(FVector3f(Body.InverseTransformVectorNoScale(To)));
    }
    A.Stars=Game.stars;
    // On the island of blocks he reaches for the block that he takes away or puts down.
    { FVector To; const int N=BlokShow->Greep(To); if(A.Blokken>=0 && N!=A.Blokken && Afoot) A.Hands.Grab(FVector3f(Body.InverseTransformVectorNoScale(To-Body.TransformPosition(FVector(0.,0.,82.))))); A.Blokken=N; }
    // On the bench of the dragon boat both his hands hold the paddle (IslandRoeiShow.cpp).
    if(FVector Grip[2],Axis[2]; bRides && !bDress && RoeiHands(Grip,Axis)) {
        FSeated::All(S,Bones); W.bWands=W.bFree=true; W.Holds=EHolds::Nothing;
        for(int e=0;e<2;e++) { W.Reach[e]=FVector3f(Body.InverseTransformPosition(Grip[e]))-Bones.P[e?B::UarmR:B::UarmL]; W.Tip[e]=FVector3f(Body.InverseTransformVectorNoScale(Axis[e])); }
        A.Hands.Do(W,Dt,S,Bones); return;
    }
    if(bRides || bDress) { A.Hands=FHands(); return; }
    // ---- What he carries.
    if(Afoot && !Game.airborne) switch(Q.holds) {
        case Treats::Balloon: W.Holds=EHolds::String; break;
        case Treats::Sugar: case Treats::Cornet: case Treats::Chips: W.Holds=EHolds::Stick; break;
        case Treats::Duck: W.Holds=EHolds::Flat; break;
        default: break;
    } else if(Afoot) W.Holds=A.Hands.Has;                       // he does not let go of it in a jump
    if(Q.holds==Treats::Nothing || Q.holds==Treats::Teddy) W.Holds=EHolds::Nothing;
    if(Game.kussen.holds && Afoot) W.Holds=EHolds::Stick;
    if(KleinHoudt(-1)) { W.Holds=EHolds::Flat; W.bFree=true; }      // a giant: a friend or a car on his open hand (IslandKleinReusShow.cpp)
    if(Game.pan.holds && Afoot) { W.Holds=EHolds::Pan; W.Flick=Game.pan.flick; W.Plop=Game.pan.sides>0?Game.pan.plop:9.; }
    // Two wands of light: far out, as a plane has to see it, and with a beat in it. x is to his left, y ahead of him, z up; centimetres from his shoulder.
    if(Afoot && Game.werf.zwaai.mine) {
        using Arm=Zwaai::Arm; const Arm Says=Game.werf.zwaai.arm; W.bWands=true; W.Holds=EHolds::Nothing;
        for(int e=0;e<2;e++) {
            const float Sg=e?-1.f:1.f,Beat=float(FMath::Sin(A.Clock*9.)),Slow=float(FMath::Sin(A.Clock*2.1+e)); const bool bThis=(Says==Arm::Left)==(e==0);
            switch(Says) {
            case Arm::Away: W.Reach[e]=FVector3f(Sg*3.f,27.f+4.f*Beat,7.f); W.Tip[e]=FVector3f(-Sg*.1f,.75f+.2f*Beat,.75f-.25f*Beat); break;
            case Arm::Come: W.Reach[e]=FVector3f(Sg*9.f,17.f-3.f*Beat,17.f+4.f*Beat); W.Tip[e]=FVector3f(-Sg*.15f,-.25f-.6f*Beat,.9f); break;
            case Arm::Left: case Arm::Right: if(bThis) { W.Reach[e]=FVector3f(Sg*30.f,5.f,5.f+2.f*Beat); W.Tip[e]=FVector3f(Sg*.8f,.1f,.6f); } else { W.Reach[e]=FVector3f(-Sg*(5.f+7.f*Beat),16.f,20.f); W.Tip[e]=FVector3f(-Sg*(.55f+.45f*Beat),.2f,.75f); } break;
            case Arm::Up: W.Reach[e]=FVector3f(Sg*(11.f+4.f*Beat),4.f,30.f); W.Tip[e]=FVector3f(Sg*(.15f+.55f*Beat),.35f,.85f); break;
            default: W.Reach[e]=FVector3f(Sg*13.f,11.f,-22.f+Slow); W.Tip[e]=FVector3f(Sg*.25f,.75f,.45f); break;
            }
        }
    }
    // The magic pencil writes where he points: his arm goes along with it, as a conductor's does (IslandPotlood.cpp).
    else if(Afoot && !Game.airborne && Game.pencil.open && Game.pencil.tip && W.Holds==EHolds::Nothing) {
        FVector3f To=FVector3f(Body.InverseTransformVectorNoScale(FVector(Game.pencil.tipX,Game.pencil.tipY,Game.pencil.tipZ)*100.-Body.TransformPosition(FVector(-14.,0.,78.)))); To.Normalize();
        if(To.Y>.12f) { To.X=FMath::Clamp(To.X,-.85f,.55f); To.Normalize(); W.bWands=true; W.Reach[1]=To*31.f; W.Tip[1]=To*.45f+FVector3f(0.f,0.f,.85f); W.Reach[0]=FVector3f(9.f,5.f,-38.f); W.Tip[0]=FVector3f(.15f,.95f,.25f); }
    }
    W.Bite=Fair.Bite;
    if(W.Holds!=EHolds::Nothing && (Which==EClip::Wave || Which==EClip::Whistle)) Mirror(S);      // then he waves with the other one
    // ---- Something loose before him: his hands are up before he bumps into it.
    const bool Low=Which==EClip::Land || Which==EClip::Skid || Which==EClip::Kick;
    if(Afoot && !Game.airborne && Game.airTime<.06 && !Low && Real>.18) {
        const FVector Ahead=Body.TransformVectorNoScale(FVector(0.,1.,0.)).GetSafeNormal2D(), Left(Ahead.Y,-Ahead.X,0.);
        double Near[2]={1.e9,1.e9},Top=0.;
        for(const island::Prop& Thing:Game.props) {
            if(FMath::Abs(Thing.x-P.x)>2.6 || FMath::Abs(Thing.y-P.y)>2.6 || Thing.held) continue;
            double One[2],Up=0.,Under=0.;
            const double Hand=A.Hands.Push.At>.05?A.Hands.High.At*.01:.62;
            for(int e=0;e<2;e++) One[e]=Faces(Thing,FVector(P.x,P.y,P.z+Hand)+Left*(e?-.145:.145),Ahead,Up,Under);
            if(FMath::Min(One[0],One[1])>=FMath::Min(Near[0],Near[1]) || Up-P.z<.40 || Under-P.z>.8) continue;
            Near[0]=One[0]; Near[1]=One[1]; Top=Up-P.z;
        }
        const double Nearest=FMath::Min(Near[0],Near[1]);
        if(Nearest>.02 && Nearest<.40+Real*.10+(A.Hands.Push.Speed>=0. && A.Hands.Push.At>.3?.12:0.)) {
            W.bPush=true; W.High=float(FMath::Clamp(Top-.09,.40,.74)*100.);
            for(int e=0;e<2;e++) W.Face[e]=float(FMath::Clamp(FMath::Min(Near[e],Nearest+.14),.20,.42)*100.);
        }
    }
    // ---- His dog, or a dinosaur.
    if(Afoot && Real<.5) {
        FVector At=FVector::ZeroVector; bool bOn=false;
        if(SamenPats(At)) bOn=true;                 // the dog of a friend
        else if(Game.pet.stroking>.12 && Game.pet.doing==Pet::Doing::Stroke && Game.pet.strokedBy<0 && Game.pet.Visible()) { const paws::V3 H=Paws.World(paws::Bone::Head,{0.,-.36,.80}); At=FVector(H.x,H.y,H.z)*100.; bOn=true; }
        else if(Game.dinos.petting>.12) {
            const auto& B=Game.dinos.all[size_t(FMath::Clamp(Game.dinos.pats,0,Dinos::Count-1))];
            if(B.breed!=dino::Breed::Baby && B.breed!=dino::Breed::Klein) { W.bPat=W.bFlank=true; W.Spot=FVector3f(-12.f,float(FMath::Clamp(Game.dinos.HeBeside(P.x,P.y)*100.,18.,44.)),84.f); }
            else { const auto H=B.body.Mouth(); At=FVector(H.x,H.y,H.z+.10*B.scale)*100.; bOn=true; }
        }
        if(bOn) { const FVector To=Body.InverseTransformPosition(At); if(To.Y>12. && To.Y<78. && FMath::Abs(To.X)<40. && To.Z>12. && To.Z<120.) { W.bPat=true; W.bFlank=false; W.Spot=FVector3f(To); } }
    }
    alive::DierHanden(Game,Body,W);
    A.Hands.Do(W,Dt,S,Bones);
}

// The hand he holds something in, as it was drawn last; false when he holds nothing.
bool AIslandPilot::HeroGrip(FVector& At,FVector& Axis) const
{
    if(!Alive || Alive->Hands.Carry.At<.5 || GFrameCounter>Alive->GripAge+2) return false;
    At=Alive->GripAt; Axis=Alive->GripAxis; return true;
}
bool AIslandPilot::HeroCrown(FVector& At,FQuat& Turn) const
{
    if(!Alive || !Alive->CrownAge || GFrameCounter>Alive->CrownAge+2) return false;
    At=Alive->CrownAt; Turn=Alive->CrownTurn; return true;
}
bool AIslandPilot::HeroWand(int Hand,FVector& At,FVector& Axis) const
{
    if(!Alive || Alive->Hands.Wands.At<.35 || GFrameCounter>Alive->WandAge+2) return false;
    At=Alive->WandAt[Hand]; Axis=Alive->WandUp[Hand]; return true;
}
// Between his two hands, for as long as he heaves something over his head.
bool AIslandPilot::HeroBoth(FVector& At,double& Since) const
{
    if(!Alive || Alive->Hands.How!=1 || Alive->Hands.Toss>.84 || GFrameCounter>Alive->GripAge+2) return false;
    At=Alive->BallAt; Since=Alive->Hands.Toss; return true;
}
// He puts something down out of the toy box.
void AIslandPilot::HeroPuts() { if(Alive && Alive->Hands.Toss>.25) Alive->Hands.Throw(2); }
// The ball that is on its way already: in his hand first, and then after itself.
FVector AIslandPilot::HeroBall(const FVector& True) const
{
    if(!Alive || Alive->Hands.How || GFrameCounter>Alive->GripAge+2) return True;
    const double T=Alive->Hands.Toss;
    return FMath::Lerp(Alive->BallAt,True,FMath::SmoothStep(FHands::Leaves,FHands::Leaves+.16,T));
}

void AIslandPilot::Enliven(FPuppet& One,int Clip,double Frame,double Speed,double Dt,double Fade,const FTransform& Body,bool bRides)
{
    if(!Alive) Alive=MakeShared<FHeroAlive>();
    auto& A=*Alive;
    if(!HeroSheet()) return;
    // His clothes must be played from that sheet and from nothing else. Whoever is dressed before the sheet exists, or gets a
    // new part from somewhere, stood still in his first pose for as long as the game ran: that was so from 22 December 2026 on.
    for(auto* Piece:One.Body) if(!Wired(Piece,HeroBones)) {
        Wire(Piece);
        if(A.Rewired++<8) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BONES connected again: %s"),*GetNameSafe(Piece?Piece->GetStaticMesh():nullptr));
    }
    if(!A.bTold && A.Clock>1.) {                                     // and said once, for every start: the tests look for this line
        A.bTold=true;
        int Parts=0; for(const auto* Piece:One.Body) Parts+=Piece?1:0;
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BONES %d parts play, %d had to be connected again"),Parts,A.Rewired);
    }
    A.Clock+=Dt;
    // ---- What he does. Standing, walking, running and sprinting are one movement, in the time of his steps; into anything else every
    // bone goes on with the speed it has (IslandGang.inl).
    const EClip Which=EClip(Clip);
    const auto& M=Game.motion;
    const Pose& P=Game.Player();
    const bool Walks=!bRides && !bDress && Kin(Which) && Speed>=0.;
    if(!One.bSeen || A.bFresh) A.Gang.Forget();
    static FStance S, Extra;
    // Somebody bigger takes bigger steps, and fewer: to him the world is so much smaller.
    const double Big=Body.GetScale3D().X; const bool bOther=FMath::Abs(Big-1.)>.01;
    if(bOther) A.Phase=FMath::Frac(A.Phase+(FMath::Abs(M.gait)>.05?Dt*FMath::Abs(M.gait)/Big/tred::Stride(FMath::Abs(M.gait)/Big):0.)); else A.Phase=M.stride;
    A.Gang.bTogether=HeroDuo.What!=EDuo::None && !bRides && !bDress;
    A.Gang.Play(Which,Frame,Walks?Speed/Big:-1.,A.Phase,Dt,Fade,S);
    A.Gang.Fly(S,P.vz,P.z-Game.Floor(P.x,P.y,P.z+.1),!bRides && (Which==EClip::Air || Which==EClip::Jump) && A.Hopping()>=1.,Dt);
    // A ball at his feet: a quick kick on top of whatever he does.
    if(A.Kick<.5) { Read(EClip::Kick,4.+A.Kick*30.,Extra); Mix(S,Extra,float(.85*FMath::SmoothStep(0.,.08,A.Kick)*(1.-FMath::SmoothStep(.28,.5,A.Kick)))); }

    // His arms swing out half a metre when he jumps, lands or fools about, and his body is .28 m wide for the walls: right beside
    // something solid they stay close to him.
    if(!bRides && !bDress && !HeroLoose && !Game.Swimming()) {
        const auto& Me=Game.Player();
        bool bNarrow=false;
        if(!(Walks && Speed>.12)) for(int k=-2;k<=2 && !bNarrow;k++) bNarrow=Game.Obstructed(Me.x+.28*FMath::Cos(Me.yaw+k*.8),Me.y+.28*FMath::Sin(Me.yaw+k*.8),Me.z+.5,.28,.6);
        A.Tuck+=((bNarrow?1.:0.)-A.Tuck)*(1.-FMath::Exp(-Dt*14.));
        if(A.Tuck>.02) {
            Read(EClip::Idle,A.Clock*30.,Extra);
            for(int i=0;i<Kinds;i++) { const int Bone=B::Keep[i].Bone; if((Bone>=B::ClavL && Bone<=B::HandL) || (Bone>=B::ClavR && Bone<=B::HandR)) S.Turn[i]=Nlerp(S.Turn[i],Extra.Turn[i],float(A.Tuck)); }
        }
    }

    // ---- On top of it.
    const auto Turned=[&](int Bone,const FQuat4f& By) { auto& Q=S.Turn[Place(Bone)]; Q=Q*By; };        // in its own space
    const FVector3f X(1.f,0.f,0.f), Y(0.f,1.f,0.f), Z(0.f,0.f,1.f);          // x to his left, y ahead, z up. About X: up is plus.
    const bool Upright=!Game.Swimming() && !Game.slaap.On() && !Game.skydive && !Game.chute && Game.space.trip!=Spaceport::Floating;
    A.Exert=FMath::Clamp(A.Exert+(Speed>4.?Dt*.11:-Dt*.09),0.,1.);
    A.Breath=FMath::Frac(A.Breath+Dt*(.28+.75*A.Exert));
    const double Air=FMath::Sin(2.*PI*A.Breath)*(.8+2.6*A.Exert);
    if(Upright) {
        Turned(B::Chest,About(X,.9*Air)); Turned(B::Neck,About(X,-.6*Air));
        for(int e=0;e<2;e++) Turned(e?B::ClavR:B::ClavL,About(Y,(e?1.:-1.)*1.1*Air));
    }
    // Setting off he falls forward, stopping he leans back; in a bend the shoulders go first.
    const double Rate=Dt>0.?FMath::Clamp(Wrap(P.yaw-A.Heading)/Dt,-6.,6.):0.; A.Heading=P.yaw;
    A.Twist.To(bRides || Speed<.3?0.:FMath::Clamp(-Rate*4.5,-16.,16.),9.,Dt);
    A.Push.To(bRides || Speed<0.?0.:FMath::Clamp(-FMath::RadiansToDegrees(M.squat)*1.4,-9.,9.),8.,Dt);
    if(Upright && !bRides) { Turned(B::Spine,About(Z,-A.Twist.At*.4)*About(X,A.Push.At*.5)); Turned(B::Chest,About(Z,-A.Twist.At*.6)*About(Y,A.Twist.At*.25)); }
    static FBody Bones;
    HandsBusy(Clip,Body,FMath::Abs(M.gait),Dt,bRides,Upright,S,Bones);
    { const double Edge=Game.Brink(); A.Hands.Climb(Edge>-1.e8 && !bRides && !bDress,(Edge-P.z)*100.,P.x,P.y,Dt,S,Bones); }
    // With somebody else: down to them, or after his arms. (The hands themselves come when his feet are down.)
    const bool bTwo=HeroDuo.What!=EDuo::None && !bRides && !bDress, bHangs=bTwo && HeroDuo.What==EDuo::Piggyback && !HeroDuo.bFirst;
    if(!bRides) {
        const duo::Hold H=bTwo?duo::Touch(HeroDuo.What,HeroDuo.T,DuoSpot(Body),DuoSpot(HeroDuo.Other),HeroDuo.bFirst):HeroGrips?*HeroGrips:duo::Hold();      // or he holds a rope, a handle, a ball (IslandSpelWeideShow.cpp)
        A.Two.Lean(bTwo?HeroDuo.What:HeroGrips?EDuo::Hands:EDuo::None,H,HeroDuo.bFirst,[&](const duo::Dot& D) { return FVector3f(Body.InverseTransformPosition(FVector(D.x,D.y,D.z)*100.)); },[&](const duo::Dot& D) { return FVector3f(Body.InverseTransformVectorNoScale(FVector(D.x,D.y,D.z))); },Big,Dt,S,Bones);
    } else A.Two.Forget();
    static FStance Loose; const double Sat=A.Hopping(); if(bRides && Sat<1.) Loose=S;
    // At the wheel, the bars or the stick of what he drives, his hands really on it; and his body gives way to what the ride does.
    if(bRides && (Which==EClip::Drive || Which==EClip::Ride || Which==EClip::Idle)) {
        double Own[4]={0.,0.,0.,0.}; bool bWheel=false,bStands=false; FTransform Spot;
        const bool bOwn=!HeroGuest && SeatOf(Spot,bWheel,bStands,Own);        // or else he goes along with somebody, he is at the fair, or up on a dinosaur
        const FSaddle Saddle=HeroGuest?alive::Chair(*HeroGuest):FSaddle{Own[0],Own[1],Own[2],Own[3],bStands,Big};
        const Model& Type=Game.Ride();
        const int Which2=HeroGuest?2000000+HeroGuest->At.Place*1000+int(Game.model[Game.active]):bOwn?int(Game.active)*1000+Game.model[Game.active]:999999;
        const FVector At=Body.TransformPosition(FVector(0.,0.,IslandHero::SeatHeight))*.01;
        if(A.SitsIn!=Which2 || A.bFresh || !One.bSeen) { A.Seat.Forget(); A.Feet.Forget(); A.SitsIn=Which2; A.SeatFor=0; A.Felt=FVector::ZeroVector; }
        // How fast his seat changes its speed, and what he weighs in it: in a bend that a plane leans into he feels nothing at all.
        const FVector Pace=A.SeatFor && Dt>0.?(At-A.SeatAt)/Dt:FVector::ZeroVector;
        if(A.SeatFor && FVector::Dist(At,A.SeatAt)>3.+150.*Dt) A.SeatFor=0;                       // put somewhere else
        if(Dt>0.) {
            const FVector Push=A.SeatFor>1?((Pace-A.SeatPace)/Dt).GetClampedToMaxSize(60.):FVector::ZeroVector;
            const double Back=FMath::DegreesToRadians(Saddle.Back);
            const FVector Weighs=Body.InverseTransformVectorNoScale(Push+FVector(0.,0.,9.81))-FVector(0.,FMath::Sin(Back),FMath::Cos(Back))*9.81;
            A.Felt+=(Weighs-A.Felt)*(1.-FMath::Exp(-Dt*18.));
            A.SeatAt=At; A.SeatPace=Pace; ++A.SeatFor;
        }
        A.Seat.Feel(A.Felt.Y,-A.Felt.X,A.Felt.Z,Dt);
        if(const FRig* Rolls=RigOf(Game.active)) A.Seat.Rolled=Rolls->Wagen.Roll;             // his feet on the pedals go round with them
        if(HeroGuest) GoesAlong(A.Seat,*HeroGuest,S,Bones);
        // His arms in the air: he stays in his seat, and they wave about.
        if(HeroArms>.001) {
            Read(EClip::Chute,A.Clock*30.,Extra);
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) S.Turn[i]=Nlerp(S.Turn[i],Extra.Turn[i],float(FMath::SmoothStep(0.,1.,HeroArms)));
            for(int e=0;e<2;e++) { const double Swing=HeroArms*(7.*FMath::Sin(A.Clock*8.3+e*1.1)+4.*FMath::Sin(A.Clock*13.1+e*2.3)); Turned(e?B::UarmR:B::UarmL,About(Y,Swing)); Turned(e?B::FarmR:B::FarmL,About(Y,Swing*.8)); }
        }
        const FRig* Rig=bOwn?RigOf(Game.active):nullptr;
        const bool bOffroad=bOwn && !Rig && Game.active==Trail && StoryHelm;
        const FGrasp* Grasp=!bWheel && Which!=EClip::Drive?nullptr:bOwn?GraspOf(Type.id,Type.body):GraspOf("Botsauto",nullptr);
        const FPost* Post=Rig && Grasp && !bOffroad?PostOf(*Grasp):nullptr;                       // the same angle as ShowWagens gives that piece
        const double Round=Post?Post->Paddle()?Paddles(*Post,Game.time,Game.Player().speed):Post->Amount*(Type.kind==island::Kind::Car && Game.Driving()?Rig->Wheel.Steer:PostSteer*M.steering):bOffroad?StoryWheel[0].Steer*2.4:Rig?Rig->Helm?Rig->Wheel.Steer*2.4:Rig->Wheel.Steer:0.;
        if(bOffroad) StoryHelm->SetRelativeRotation(FQuat(FVector(-FMath::Sin(1.10),0.,FMath::Cos(1.10)),FMath::DegreesToRadians(Round)));      // as IslandPerks.cpp does it for the others
        const double Steers=bOwn?M.steering:Which==EClip::Drive && Game.fair.on==Park::Bumpers?FMath::Clamp(Game.fair.cars[size_t(FMath::Clamp(Game.fair.seat,0,Park::BumperCount-1))].wheel,-1.,1.):0.;
        if(!HeroGuest) A.Seat.Sit(Grasp,Saddle,Steers,bOwn?FMath::Clamp(M.throttle,0.,1.):0.,Dt,S,Bones,Post || bOffroad || (Rig && (Rig->Fork || Rig->Helm))?&Round:nullptr);
        // Behind his own eyes he is as big as the seat is made for: then he does not bend over to the wheel, or he looks at the back of his own sweater instead of the dials
        // (23 December, Aventador and Porsche). Riding along his arms stay as they are, only his back is straight.
        if(SeatShow.Big>0. && OwnSeat.in>.05) {
            const float W=float(FMath::SmoothStep(.05,.6,OwnSeat.in)); Read(EClip::Drive,0.,Extra);
            if(!HeroGuest) Mix(S,Extra,W);
            else for(const int K:{int(B::Pelvis),int(B::Spine),int(B::Chest),int(B::Neck),int(B::Head)}) {
                const int i=Place(K); S.Turn[i]=Nlerp(S.Turn[i],Extra.Turn[i],W);
                if(const int Of=B::Keep[i].Moves; Of>=0) S.Shift[Of]=FMath::Lerp(S.Shift[Of],Extra.Shift[Of],W);
            }
        }
        if(const EFeet On=Saddle.bUp?FeetOf(HeroGuest?HeroGuest->Ride:bOwn?Type.id:nullptr):EFeet::None; On!=EFeet::None)
            A.Feet.Stand(On,HeroGuest?Pace.Size():Game.Player().speed,Steers,bOwn && Game.airborne,bOwn && Type.wagen && Game.wagens.Busy()?Game.wagens.Part(*Type.wagen):-1.,island::wagen::BeatOf(Game.time),Rig?Rig->Wagen.Push:0.,Dt,S,Bones);
        A.Burner.To(bOwn && !FCStringAnsi::Strcmp(Type.id,"Balloon")?FMath::SmoothStep(.35,1.3,Game.Player().vz):0.,7.,Dt);
        if(A.Burner.At>.003) {
            const float Up=float(FMath::Clamp(A.Burner.At,0.,1.)); const FVector3f Hand=Bones.P[B::HandR],Cord=Bones.P[B::Chest]+FVector3f(-24.f,16.f+float(1.5*FMath::Sin(A.Clock*9.)),50.f);
            FSeated::Reach(S,Bones,B::UarmR,B::FarmR,B::HandR,FMath::Lerp(Hand,Cord,Up),FVector3f(-.8f,-.5f,-.2f)); FSeated::All(S,Bones);
        }
        // Arms in the air, seen through his own eyes: straight up they are above the picture. There he throws them out before him, over the nose of the train.
        if(PerchSort==0 && OwnPerch.in>.2 && HeroArms>.001) {
            const float Up=float(FMath::SmoothStep(0.,1.,HeroArms)*FMath::SmoothStep(.2,.9,OwnPerch.in)); FSeated::All(S,Bones);
            for(int e=0;e<2;e++) {
                const int Upper=e?B::UarmR:B::UarmL, Fore=e?B::FarmR:B::FarmL, Hand=e?B::HandR:B::HandL;
                const float Side=e?-1.f:1.f, Long=FVector3f::Dist(Bones.P[Upper],Bones.P[Fore])+FVector3f::Dist(Bones.P[Fore],Bones.P[Hand]);
                const FVector3f Out(Side*(.16f+.05f*float(FMath::Sin(A.Clock*8.3+e*1.1))),.74f,.64f+.06f*float(FMath::Sin(A.Clock*13.1+e*2.3)));
                FSeated::Reach(S,Bones,Upper,Fore,Hand,FMath::Lerp(Bones.P[Hand],Bones.P[Upper]+Out.GetSafeNormal()*Long*.95f,Up),FVector3f(Side*.7f,-.2f,-.7f));
            }
            FSeated::All(S,Bones);
        }
    } else A.SitsIn=-1;
    if(Sat<1.) {
        // Halfway in the air his knees come up; only then he takes hold of the wheel.
        if(bRides) { const float W=float(FMath::SmoothStep(.35,1.,Sat)); Mix(Loose,S,W); S=Loose; }
        else if(A.bLeaves) Mix(S,A.Left,float(1.-FMath::SmoothStep(0.,.55,Sat)));                  // and getting out he lets go of it on the way up
        const double Tuck=FMath::Sin(PI*Sat);
        for(int e=0;e<2;e++) { Turned(e?B::ThighR:B::ThighL,About(X,(bRides?12.:34.)*Tuck)); Turned(e?B::ShinR:B::ShinL,About(X,-(bRides?18.:46.)*Tuck)); }
    }
    if(bRides) { A.Left=S; A.bLeaves=true; } else if(Sat>=1.) A.bLeaves=false;
    if(!bRides && !bDress && !HeroLoose && A.Pak.In>0.) A.Pak.Pose(A.PakWil,Dt,Big,S,Bones);
    for(int i=0;i<Kinds;i++) Joint(S,i,Bones);

    // ---- His eyes and his head. What he looks at is in the world; the angles are against his chest.
    FVector Goal=FVector::ZeroVector; double Wants=0.; bool Watches=false;
    const FVector HeadNow=Body.TransformPosition(FVector(Bones.P[B::Head]));
    const FVector Eye=Camera->GetComponentLocation();
    if(bDress) { Goal=Eye; Wants=1.; Watches=true; }
    else if(HeroLooks) { Goal=*HeroLooks; Wants=1.; Watches=true; }                      // his friend beside him, at the fair
    else if(bTwo && HeroDuo.What!=EDuo::Hands && !(HeroDuo.What==EDuo::Piggyback) && !(HeroDuo.What==EDuo::Hug && HeroDuo.T>.6 && HeroDuo.T<2.3)) { Goal=DuoLooks(HeroDuo,Body); Wants=1.; Watches=true; }
    else if(Game.werf.zwaai.mine) { const auto& Zoef=Game.werf.zwaai.plane.at; Goal=FVector(Zoef.x,Zoef.y,Zoef.z+1.)*100.; Wants=1.; Watches=true; }      // his plane, wherever it is
    else if(A.Whim==EClip::Wave) { Goal=Eye; Wants=1.; Watches=true; }
    else if(A.Whim==EClip::Selfie) { Goal=Body.TransformPosition(FVector(-13.,46.,127.)); Wants=1.; Watches=true; }
    else if(Lore.WordsTime>0. && int(Lore.Speaker)>0 && int(Lore.Speaker)<=int(IslandHero::ECharacter::Count)) {
        const Friend& F=FriendOf(Lore.Speaker);
        if(FVector2D::Distance(FVector2D(F.x,F.y),FVector2D(P.x,P.y))<14.) { Goal=FVector(F.x,F.y,Terrain(F.x,F.y)+1.5)*100.; Wants=1.; Watches=true; }
    }
    if(!Watches && Game.pet.stroking>0. && Game.pet.Visible()) { const Pose D=Game.pet.World(Game); Goal=FVector(D.x,D.y,D.z+.3)*100.; Wants=1.; Watches=true; }
    FVector Thing;
    if(!Watches && !bDress && Curious(Dt,Thing) && Speed<2.6) { Goal=Thing*100.; Wants=Speed>.3?.7:.95; Watches=true; }
    if(!Watches) {
        // Where he who plays looks, there he looks too.
        const FVector Ahead=Camera->GetForwardVector();
        Goal=HeadNow+FVector(Ahead.X,Ahead.Y,FMath::Clamp(Ahead.Z+.12,-.35,.5))*1500.;
        Wants=Which==EClip::Idle || Speed>.1 || bRides?.8:.35;
    }
    if(!Upright || Which==EClip::Wipe || Which==EClip::Cheer || Which==EClip::Fall || Which==EClip::Stretch) Wants*=.25;
    // What he does belongs to his eyes too: he looks at the stone, at the ground, along his wing.
    if(A.Whim==EClip::Squat || A.Whim==EClip::Stone || A.Whim==EClip::Scratch || A.Whim==EClip::Drops) Wants*=.15;
    else if(A.Whim==EClip::Plane || A.Whim==EClip::Guitar || A.Whim==EClip::Heels) Wants*=.45;
    const FVector3f Way=FVector3f(Body.InverseTransformPosition(Goal))-Bones.P[B::Head];
    const FQuat4f Chest=Bones.G[B::Chest];
    const auto Angles=[](const FVector3f& D,double& Side,double& Up) { Side=FMath::RadiansToDegrees(FMath::Atan2(D.X,D.Y)); Up=FMath::RadiansToDegrees(FMath::Atan2(D.Z,FMath::Sqrt(D.X*D.X+D.Y*D.Y))); };
    double Side,Up,HeadSide,HeadUp;
    Angles(Way,Side,Up); Angles(Bones.G[B::Head].RotateVector(Y),HeadSide,HeadUp);
    if(FMath::Abs(Side)>115.) { Wants*=.0; }                                  // behind him: he would have to be an owl
    const double Most=bRides?55.:72.;
    const double DownTo=-32., UpTo=38.;
    const double ToSide=(FMath::Clamp(Side,-Most,Most)-HeadSide)*Wants, ToUp=(FMath::Clamp(Up,DownTo,UpTo)-HeadUp)*Wants;
    A.Yaw.To(Upright?ToSide:ToSide*.5,Watches?8.5:7.,Dt); A.Pitch.To(ToUp,8.,Dt);
    if(One.bSeen==false || A.bFresh) { A.Yaw.At=ToSide; A.Yaw.Speed=0.; A.Pitch.At=ToUp; A.Pitch.Speed=0.; }
    const auto Aim=[&](double Part) {
        const FQuat4f Round=About(Z,-A.Yaw.At*Part);
        const FVector3f Across=About(Z,-(HeadSide+A.Yaw.At)).RotateVector(X);
        return About(Across,A.Pitch.At*Part)*Round;
    };
    {
        const double Low=bRides?0.:.14;
        const FQuat4f C2=Aim(Low)*Chest, N2=Aim(.55)*Bones.G[B::Neck], H2=Aim(1.)*Bones.G[B::Head];
        const FQuat4f SpineTurn=Bones.G[B::Spine];
        S.Turn[Place(B::Chest)]=SpineTurn.Inverse()*C2; S.Turn[Place(B::Neck)]=C2.Inverse()*N2; S.Turn[Place(B::Head)]=N2.Inverse()*H2;
        // The eyes are there first, and never quite still.
        A.Darts-=Dt;
        if(A.Darts<=0.) { A.Darts=.5+1.7*A.Dice.FRand(); A.DartX=A.Dice.FRandRange(-3.5f,3.5f); A.DartY=A.Dice.FRandRange(-2.f,2.f); }
        const FVector3f D=H2.UnrotateVector(Way.GetSafeNormal());
        double ESide,EUp; Angles(D,ESide,EUp);
        const double Look=Wants>.3?1.:.4;
        A.Eyes.To(FMath::Clamp(ESide*Look,-26.,26.)+A.DartX,26.,Dt); A.EyesUp.To(FMath::Clamp(EUp*Look,-16.,14.)+A.DartY,26.,Dt);
        if(FMath::Abs(A.Eyes.Speed)>260. && A.Blink>1.5) A.Blink=0.;         // a quick look away comes with a blink
        for(int e=0;e<2;e++) S.Turn[Place(e?B::EyeR:B::EyeL)]=About(Z,-A.Eyes.At)*About(X,A.EyesUp.At);
    }
    // ---- The face: blinking, and how he feels.
    A.NextBlink-=Dt; A.Blink+=Dt;
    if(A.NextBlink<=0.) { A.NextBlink=A.Dice.FRand()<.18f?.32:1.6+3.6*A.Dice.FRand(); A.Blink=0.; }
    const double Shut=FMath::Max3(0.,1.-FMath::Abs(A.Blink-.075)/.085,bDress?0.:Game.slaap.Lids());
    for(int e=0;e<2;e++) {
        auto& U=S.Turn[Place(e?B::LiduR:B::LiduL)]; auto& L=S.Turn[Place(e?B::LiddR:B::LiddL)];
        const double Now=FMath::RadiansToDegrees(2.*FMath::Asin(FMath::Min(1.,double(FMath::Abs(U.X)))))*(U.X*U.W<0.f?1.:-1.)/B::LidUp;
        const double Down=FMath::Clamp(FMath::Max(Now,Shut)-A.EyesUp.At*.012,-.25,1.);          // the lid follows the eye
        U=About(X,-Down*B::LidUp); L=About(X,FMath::Max(Down,0.)*B::LidLow);
        const double Glad=A.Joy*.55+(bDress?.25:0.);
        S.Shift[B::Keep[Place(e?B::SmileR:B::SmileL)].Moves]+=FVector3f(e?-.35f:.35f,-.15f,.55f)*float(Glad);
        S.Shift[B::Keep[Place(e?B::BrowR:B::BrowL)].Moves]+=FVector3f(0.f,.05f,.1f)*float(A.Joy*1.3);
    }
    A.Joy=FMath::Max(A.Joy,HeroJoy);
    Turned(B::Jaw,About(X,-(5.*A.Exert*(.5+.5*FMath::Sin(2.*PI*A.Breath))+4.*A.Joy+(HeroArms>.3?9.*HeroArms+2.*FMath::Sin(A.Clock*17.):0.))));        // over the edge: a wide open mouth
    for(int i=0;i<Kinds;i++) Joint(S,i,Bones);

    // ---- His own two feet on the ground as it lies there. A foot that stands does not move until it is lifted (IslandTred.cpp).
    if(bRides || bDress || bHangs || HeroLoose || A.Pak.In>0. || Game.riding>=0 || Game.throne>.1 || Game.slaap.On()) {
        A.Gang.Feet.Forget();
        if(A.SitsIn>=0) HeroTell(Bones,FTransform::Identity,[](double,double,double) { return -9.; },true,Dt);      // against his ride
    }
    else {
        const bool Water=!Upright, Flies=!Water && (Game.airborne || Game.airTime>.06 || Sat<.92);
        // On a crate or on a table he stands higher than the floor.
        const bool Raised=!Water && !Flies && P.z>Game.Floor(P.x,P.y,P.z)+.03;
        const auto Soil=[&](double Gx,double Gy,double) {
            const double F=Game.Floor(Gx,Gy,P.z+.35);
            return FMath::Max(F+RoadDeck.Rise(Gx,Gy,F),Raised?Game.Stand(Gx,Gy,P.z+.05):-1.e9);
        };
        const double Real=FMath::Abs(M.gait);                       // also when his arms do something else: he skids to a stop
        const bool Own=OwnFeet(Which) && !(A.Kick<.5 && Real<1.5);
        // A pose that is no number stays in his legs for good: he starts afresh, and the log says where it came from.
        bool bSound=!Body.ContainsNaN() && FMath::IsFinite(A.Phase+Real+P.vz+Dt+Big); for(int i=0;i<Kinds;i++) { const int K=B::Keep[i].Bone; bSound=bSound && !Bones.P[K].ContainsNaN() && !Bones.G[K].ContainsNaN(); }
        if(!bSound) { static int Said=0; if(Said++<6) UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_NAN %s clip %d frame %.2f phase %.2f real %.2f vz %.2f dt %.3f big %.2f gait %.2f speed %.2f place %.1f %.1f %.1f yaw %.2f, body %s"),bOther?TEXT("friend"):TEXT("him"),int(Which),double(Frame),A.Phase,Real,P.vz,Dt,Big,M.gait,P.speed,P.x,P.y,P.z,P.yaw,*Body.ToString()); A.Gang.Forget(); return; }
        A.Gang.Stand(Bones,Body,A.Phase,Real,Own && Real>.12,!Flies,Own,Water,P.vz,Dt,Soil,Big);
        if(Bones.P[B::FootL].ContainsNaN() || Bones.P[B::FootR].ContainsNaN()) { static int Told=0; if(Told++<6) UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_NAN out of his feet: clip %d phase %.2f real %.2f vz %.2f dt %.4f place %.1f %.1f %.1f"),int(Which),A.Phase,Real,P.vz,Dt,P.x,P.y,P.z); A.Gang.Forget(); return; }
        if(!bOther) HeroTell(Bones,Body,Soil,Flies || Water,Dt);
    }
    if(!bRides) A.Two.Take(Bones);
    A.Hips=Bones.P[B::Pelvis];
    if(Dt>=0. && !bRides) { A.CrownAt=Body.TransformPosition(FVector(Bones.P[B::Head])); A.CrownTurn=Body.GetRotation()*FQuat(Bones.G[B::Head]); A.CrownAge=GFrameCounter; }
    if(A.Hands.Wands.At>.002) { A.WandAge=GFrameCounter; for(int e=0;e<2;e++) { FVector3f At,Up; FHands::Stick(Bones,e,At,Up); A.WandAt[e]=Body.TransformPosition(FVector(At)); A.WandUp[e]=Body.TransformVectorNoScale(FVector(Up)); } }
    // Where what he holds has to be drawn, from the hand as it is in the end.
    if(A.Hands.Carry.At>.002 || A.Hands.Toss<1.) {
        A.Hands.Held(Bones); A.GripAge=GFrameCounter;
        A.GripAt=Body.TransformPosition(FVector(A.Hands.Grip)); A.GripAxis=Body.TransformVectorNoScale(FVector(A.Hands.Axis)); A.BallAt=Body.TransformPosition(FVector(A.Hands.Ball(Bones)));
    }
    if(!bOther && !bRides && !bDress && BlokShow->Op()) { const FQuat4f Hand=Bones.G[B::HandR]; BlokShow->InZijnHand(Body.TransformPosition(FVector(Bones.P[B::HandR]+Hand.RotateVector((B::Rest[B::Mi1R]-B::Rest[B::HandR])*1.6f))),Body.GetRotation()*FQuat(Hand)); }
    // ---- His hands where the wheel is, as he sees them from his own seat (IslandSeatShow.cpp).
    if(FVector Hold[2],Fingers[2],Thumbs[2]; bRides && !bDress && SeatShow.Big>0. && SeatHands(Hold,Fingers,Thumbs)) {
        const float W=float(FMath::SmoothStep(.25,.6,OwnSeat.in));
        for(int e=0;e<2;e++) {
            const int Upper=e?B::UarmR:B::UarmL, Fore=e?B::FarmR:B::FarmL, Hand=e?B::HandR:B::HandL;
            const FVector3f Rim(Body.InverseTransformPosition(Hold[e])), F=FVector3f(Body.InverseTransformVectorNoScale(Fingers[e])).GetSafeNormal();
            FVector3f Tip=FVector3f(Body.InverseTransformVectorNoScale(Thumbs[e])); Tip=(Tip-F*(Tip|F)).GetSafeNormal();
            // The hand as it is modelled: which way its fingers point, and its thumb.
            const FVector3f F0=(B::Rest[e?B::Mi1R:B::Mi1L]-B::Rest[Hand]).GetSafeNormal(); FVector3f T0=B::Rest[e?B::Th1R:B::Th1L]-B::Rest[Hand]; T0=(T0-F0*(T0|F0)).GetSafeNormal();
            const FQuat4f Turn=(FMatrix44f(F,Tip,F^Tip,FVector3f::ZeroVector).ToQuat()*FMatrix44f(F0,T0,F0^T0,FVector3f::ZeroVector).ToQuat().Inverse()).GetNormalized();
            const FVector3f Palm=(F^Tip)*(e?1.f:-1.f);
            const FVector3f H=Bones.P[Upper], K=Bones.P[Fore], P0=Bones.P[Hand];
            const float L1=FVector3f::Dist(H,K), L2=FVector3f::Dist(K,P0);
            FVector3f To=FMath::Lerp(P0,Rim-F*6.2f-Palm*1.7f,W), D=To-H; float Long=D.Size();
            const float Span=(L1+L2)*.998f; if(Long>Span) { D*=Span/Long; To=H+D; Long=Span; }
            if(Long<1.f) continue;
            const FVector3f Line=D/Long; const float Part=(L1*L1-L2*L2+Long*Long)/(2.f*Long), Off=FMath::Sqrt(FMath::Max(0.f,L1*L1-Part*Part));
            FVector3f Bend=FMath::Lerp((K-H).GetSafeNormal(),FVector3f(e?-.6f:.6f,-.65f,-.8f),W); Bend-=Line*(Bend|Line); if(!Bend.Normalize()) continue;      // elbows down and out, and back when he reaches down: not up before his eyes
            const FVector3f K2=H+Line*Part+Bend*Off;
            Bones.G[Upper]=FQuat4f::FindBetweenVectors(K-H,K2-H)*Bones.G[Upper]; Bones.G[Fore]=FQuat4f::FindBetweenVectors(P0-K,To-K2)*Bones.G[Fore];
            Bones.P[Fore]=K2; Bones.P[Hand]=To; Bones.G[Hand]=Nlerp(Bones.G[Hand],Turn,W);
            for(int i=Place(Hand)+1;i<Kinds;i++) { const int Of=B::Keep[i].Parent; if(Of==Hand || (Of>Hand && Of<=Hand+10)) Joint(S,i,Bones); else break; }
        }
    }
    A.Gang.Halve(Bones);
    if(!bRides && !bDress && !HeroLoose) {
        if(A.Pak.In>0.) { for(int e=0;e<2;e++) A.PakVuist[e]=Body.TransformPosition(FVector(A.Pak.Hold[e])); A.PakAge=GFrameCounter; }
        if(const int Mark=HeldMark(); Mark==1 || Mark==2) {      // the cape of the owl, and the two ends of the scarf
             const auto* K=Game.heldpak.operator->(); const bool bFlies=K && Game.heldpak.Busy(); const FVector V=bFlies?FVector(K->v.x,K->v.y,K->v.z):FVector(P.speed*FMath::Cos(P.yaw),P.speed*FMath::Sin(P.yaw),P.vz); A.Cape.Lay(Bones,FQuat4f(Body.GetRotation()),FVector3f(V),Dt,Mark==2 && bFlies && K->doet==held::Doet::Zweeft?1.:0.); }
        else A.Cape.Forget();
    }

    // Where the pieces of his suit hang on: each bone as the card gets it, against how he was drawn.
    if(HeldWorn) { HeldBotten(Bones,Skull(Big),A.PakBot); A.PakBotAge=GFrameCounter; }

    // ---- To the card.
    A.bFresh=!ToCard(HeroBones,Bones,A.Was,!One.bSeen || A.bFresh,Skull(Big));
    One.Rows[2]=0.f; One.Rows[3]=1.f; One.Rows[4]=0.f; One.Rows[5]=1.f; One.Rows[6]=0.f;
    // Wet from the water or the rain: dark and shiny, and slowly dry.
    if(FMath::Abs(A.Shown-A.Soak)>.02 && !bDress) {
        A.Shown=A.Soak;
        for(auto* Piece:One.Body) if(Piece) for(int i=0;i<Piece->GetNumMaterials();i++) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(i))) Skin->SetScalarParameterValue(TEXT("Wet"),float(A.Soak));
    }
}

// How he is when he sits at a wheel: his eyes, his left shoulder and how far his arm reaches, in centimetres of his own.
void AIslandPilot::DriverSize(FVector& Eyes,FVector& Shoulder,double& Reach) const
{
    static FVector E,H; static double R=0.;
    if(R<=0.) {
        static FStance S; static FBody Bones;
        Read(EClip::Drive,0.,S);
        for(int i=0;i<Kinds;i++) Joint(S,i,Bones);
        E=FVector(Bones.P[B::Head]+Bones.G[B::Head].RotateVector((B::Rest[B::EyeL]+B::Rest[B::EyeR])*.5f-B::Rest[B::Head])); E.X=0.;
        H=FVector(Bones.P[B::UarmL]);
        R=FVector3f::Dist(B::Rest[B::UarmL],B::Rest[B::FarmL])+FVector3f::Dist(B::Rest[B::FarmL],B::Rest[B::HandL]);
    }
    Eyes=E; Shoulder=H; Reach=R;
}

// The sheet with his bones, two pictures of it: this one and the one before.
bool AIslandPilot::HeroSheet()
{
    if(HeroBones) return true;
    HeroBones=BoneCard();
    if(!HeroBones) return false;
    return true;
}

// Does every material of this part play from that sheet?
bool AIslandPilot::Wired(const UInstancedStaticMeshComponent* Piece,const UTexture2D* Card) const
{
    if(!Piece) return true;
    if(!Card) return false;
    for(int i=0;i<Piece->GetNumMaterials();i++) {
        const auto* Skin=::Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(i));
        if(!Skin) continue;
        bool bThere=false;
        for(const FTextureParameterValue& Each:Skin->TextureParameterValues) bThere|=Each.ParameterInfo.Name==TEXT("Bones") && Each.ParameterValue.Get()==Card;
        if(!bThere) return false;
    }
    return true;
}

// His new clothes play from the same bones.
void AIslandPilot::Wire(UInstancedStaticMeshComponent* Piece)
{
    if(!Piece || !HeroSheet()) return;
    for(int i=0;i<Piece->GetNumMaterials();i++) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(i))) Skin->SetTextureParameterValue(TEXT("Bones"),HeroBones);
    if(Alive) Alive->Shown=-1.;
}

// He holds a telephone at arm's length: together with somebody, or all by himself on a beautiful spot.
bool AIslandPilot::Selfies() const
{
    return (HeroDuo.What==EDuo::Selfie && HeroDuo.bFirst && HeroDuo.T>.12 && HeroDuo.T<2.95) || (Alive && Alive->Whim==EClip::Selfie && Alive->WhimAt<Alive->WhimFor-.1);
}

void AIslandPilot::HeroCalls() { if(Alive) Alive->Call=0.; TownCall(); }

// The room he dresses in stands on the stage of the showroom, high above the island. It is only there while he is in it.
void AIslandPilot::MirrorRoom(bool bShow)
{
    if(!Stage) return;
    if(!Mirrors) {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Generated/Hero/Meshes/SM_gear_stage.SM_gear_stage"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh) return;
        Mirrors=NewObject<UInstancedStaticMeshComponent>(this);
        Mirrors->SetupAttachment(GetRootComponent());
        Mirrors->SetMobility(EComponentMobility::Movable);
        Mirrors->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mirrors->SetStaticMesh(Mesh);
        Mirrors->SetNumCustomDataFloats(9);
        Mirrors->bAffectDistanceFieldLighting=false;
        Mirrors->SetVisibility(false);
        Mirrors->RegisterComponent();
        Mirrors->AddInstance(FTransform(FRotator(0.,90.,0.),Stage->GetRelativeLocation()+FVector(0.,0.,MirrorFloor)),true);
        const float Still[9]={.5f,1.f,-1.f,-1.f,-1.f,-1.f,0.f,0.f,0.f};
        Mirrors->SetCustomData(0,MakeArrayView(Still,9),true);
        MirrorLamp=NewObject<UPointLightComponent>(this);
        MirrorLamp->SetupAttachment(GetRootComponent());
        MirrorLamp->SetMobility(EComponentMobility::Movable);
        MirrorLamp->SetLightColor(FLinearColor(1.f,.78f,.48f));
        MirrorLamp->SetAttenuationRadius(420.f);
        MirrorLamp->SetSourceRadius(30.f);
        MirrorLamp->SetCastShadows(false);
        MirrorLamp->SetVisibility(false);
        MirrorLamp->RegisterComponent();
        MirrorLamp->SetWorldLocation(Stage->GetRelativeLocation()+FVector(178.,90.,200.));
    }
    Mirrors->SetVisibility(bShow); MirrorLamp->SetVisibility(bShow);
}

// In front of the mirror: something new asks for a pose.
int AIslandPilot::MirrorPose(double Dt,double& Frame,double& Fade)
{
    if(!Alive) Alive=MakeShared<FHeroAlive>();
    auto& A=*Alive;
    A.Soak=0.;
    static const EClip All[]={EClip::Hips,EClip::Clap,EClip::Hop,EClip::Pockets,EClip::Cheer,EClip::Wave,EClip::Dance};
    A.PoseAt+=Dt;
    if(Wardrobe.Swap<=Dt+.0001 && A.PoseAt>.25) { EClip New=A.Pose; while(New==A.Pose) New=All[A.Dice.RandRange(0,UE_ARRAY_COUNT(All)-1)]; A.Pose=New; A.PoseAt=0.; A.Joy=1.; }
    else A.Joy=FMath::Max(0.,A.Joy-Dt/3.);
    Fade=.22; Frame=A.PoseAt*30.;
    if(A.PoseAt<2.6) return int(A.Pose);
    Frame=Wardrobe.Time*30.; Fade=.4;
    return int(Wardrobe.Tab==3?EClip::Wave:FMath::Fmod(Wardrobe.Time,13.)<6.?EClip::Idle:EClip::Hips);
}

// ---- Somebody who plays along (IslandSamenShow.cpp) comes alive the same way: the steps, the feet, the seat, the eyes. Of his moods and
// whims nothing: what he does is what he does over there.
struct FMateAlive
{
    FHands Palm; FVector PalmAt=FVector::ZeroVector; uint64 PalmAge=0;      // a giant with somebody on his open hand (IslandKleinReusShow.cpp), and where that is drawn
    FDuoHands Two; FVector3f Hips=FVector3f(0.f,0.f,0.f);
    FEase Gest;                                                // how far his arms do what his movement says, while he sits
    FGang Gang; FSeated Seat; FStands Feet; TArray<float> Was; FEase Yaw, Pitch;
    FVector At=FVector::ZeroVector, Pace=FVector::ZeroVector, Felt=FVector::ZeroVector; int For=0;
    double Phase=0., Clock=0., NextBlink=2., Blink=9., Breath=0., Heading=0.; bool bFresh=true, bSat=false; const char* Ride=nullptr; int Chair=0;
    FHeldPose Pak; FHeldCape Cape; FHeldWant PakWil; FTransform PakBot[FHeldShow::BotCount]; FVector PakVuist[2]{}; uint64 PakAge=0,PakBotAge=0;      // in one of the three suits, as himself
    FRandomStream Dice;
};
bool AIslandPilot::MateHeldFists(int Who,FVector* Out) const { const auto* A=Mates.IsValidIndex(Who)?Mates[Who].Get():nullptr; if(!A || A->PakAge+2<GFrameCounter) return false; Out[0]=A->PakVuist[0]; Out[1]=A->PakVuist[1]; return true; }
int AIslandPilot::MateHeldSide(int Who) const { return Mates.IsValidIndex(Who)?Mates[Who]->Pak.Side:1; }
bool AIslandPilot::MateHeldBot(int Who,int Which,FTransform& Out) const { const auto* A=Mates.IsValidIndex(Who)?Mates[Who].Get():nullptr; if(!A || A->PakBotAge+2<GFrameCounter || Which<0 || Which>=FHeldShow::BotCount) return false; Out=A->PakBot[Which]; return true; }
bool AIslandPilot::MateGrip(int Who,FVector& At) const
{
    if(!Mates.IsValidIndex(Who) || !Mates[Who]->PalmAge || GFrameCounter>Mates[Who]->PalmAge+2) return false;
    At=Mates[Who]->PalmAt; return true;
}
bool AIslandPilot::BackOf(int Who,const FTransform& Figure,double Big,FTransform& At) const
{
    const FVector3f* Hips=Who<0?(Alive?&Alive->Hips:nullptr):Mates.IsValidIndex(Who)?&Mates[Who]->Hips:nullptr;
    if(!Hips || Hips->Z<1.f) return false;
    At=Figure; At.SetLocation(Figure.TransformPosition(FVector(OnBack(*Hips,float(Big/FMath::Max(.5,Figure.GetScale3D().X))))));
    At.SetScale3D(FVector(Big)); return true;
}
duo::Spot AIslandPilot::DuoHere() const { const Pose& P=Game.Player(); duo::Spot S; S.x=P.x; S.y=P.y; S.z=P.z; S.yaw=P.yaw; S.tall=HeroTall; return S; }
void AIslandPilot::DuoStep(EDuo What,double T,bool bFirst,int Which,const duo::Spot& HeThen,const duo::Spot& OtherThen,const duo::Spot& OtherNow,FMateDoes& Does,FTransform& Theirs,double Off)
{
    const bool bGoes=What==EDuo::Hands || What==EDuo::Piggyback; if(duo::Long(What)>0.) T=FMath::Min(T,duo::Long(What));
    // Whoever goes along keeps the side on which they stood when it began, wherever the two have got to.
    const auto Along=[](const duo::Spot& Then,const duo::Spot& Leads,const duo::Spot& Goes) {
        const double A=Leads.yaw-Then.yaw,Cs=FMath::Cos(A),Sn=FMath::Sin(A),X=Goes.x-Then.x,Y=Goes.y-Then.y; duo::Spot S=Goes;
        S.x=Leads.x+Cs*X-Sn*Y; S.y=Leads.y+Sn*X+Cs*Y; S.z=Leads.z+Goes.z-Then.z; S.yaw=Goes.yaw+A; return S; };
    duo::Spot Me=HeThen, You=OtherThen;
    if(bGoes) { if(bFirst) { Me=DuoHere(); You=Along(HeThen,Me,OtherThen); } else { You=OtherNow; Me=Along(OtherThen,You,HeThen); } }
    else if(What==EDuo::Swing) { if(bFirst) You=OtherNow; else Me=DuoHere(); }
    Me.z+=RoadDeck.Rise(Me.x,Me.y,Me.z); You.z+=RoadDeck.Rise(You.x,You.y,You.z);      // both on the tiles as they are drawn, or in the towns their hands miss each other by a hand's breadth
    duo::Spot Mine=Me, Yours=You; if(bFirst) duo::Places(What,T,Me,You,Mine,Yours); else duo::Places(What,T,You,Me,Yours,Mine);
    if(What==EDuo::Hands && bFirst) Yours.z=FloorDrawn(Yours.x,Yours.y,Yours.z+.4);
    FTransform At=DuoAt(Mine); Theirs=DuoAt(Yours);
    if(What==EDuo::Piggyback) {
        FTransform Hung; if(bFirst?BackOf(-1,Cast2.Hero.Was,OtherThen.tall,Hung):BackOf(Which,Theirs,HeroTall,Hung)) { FTransform Part; Part.Blend(bFirst?Theirs:At,Hung,float(duo::Soft(.12,.45,T))); (bFirst?Theirs:At)=Part; }
    }
    if(Off>=0.) {                                              // let go: back to their own feet, with a little hop down
        FTransform Part; Part.Blend(Theirs,DuoAt(OtherNow),float(duo::Soft(0.,.35,Off))); Theirs=Part;
        if(What==EDuo::Piggyback && bFirst) Theirs.AddToTranslation(FVector(0.,0.,10.*FMath::Sin(PI*FMath::Min(1.,Off/.35))));
        HeroDuo=FTwo(); Does.Duo=FTwo(); return;
    }
    HeroDuo.What=What; HeroDuo.T=T; HeroDuo.bFirst=bFirst; HeroDuo.Other=Theirs; HeroDuo.bPlaced=!(bGoes && bFirst) && !(What==EDuo::Swing && !bFirst); HeroDuo.Own=At;
    Does.Duo.What=What; Does.Duo.T=T; Does.Duo.bFirst=!bFirst; Does.Duo.Other=HeroDuo.bPlaced?At:Cast2.Hero.Was;
}
void AIslandPilot::EnlivenMate(int Who,FPuppet& One,const FMateDoes& Does,double Dt,const FTransform& Body)
{
    if(Who<0 || Who>=8) return;
    while(MateBones.Num()<=Who) { MateBones.Add(BoneCard()); Mates.Add(MakeShared<FMateAlive>()); Mates.Last()->Dice.Initialize(4711+Mates.Num()*977); Mates.Last()->Clock=Mates.Num()*3.7; }
    UTexture2D* Card=MateBones[Who]; auto& A=*Mates[Who]; if(!Card) return;
    for(auto* Piece:One.Body) if(!Wired(Piece,Card)) for(int i=0;i<Piece->GetNumMaterials();i++) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(i))) Skin->SetTextureParameterValue(TEXT("Bones"),Card);
    if(!One.bSeen || FVector::Dist(Body.GetLocation(),A.At)>300.+15000.*FMath::Min(Dt,.1)) A.bFresh=true;
    if(A.bFresh) { A.Gang.Forget(); A.Seat.Forget(); A.For=0; A.Felt=FVector::ZeroVector; }
    A.Clock+=Dt;
    EClip Which=EClip(FMath::Clamp(Does.Clip,0,int(EClip::Count)-1)); double Row=Does.Frame;
    const bool Sits=Does.Saddle!=nullptr || Does.Guest, bTwo=!Sits && Does.Duo.What!=EDuo::None, bHangs=bTwo && Does.Duo.What==EDuo::Piggyback && !Does.Duo.bFirst;
    One.bPhone=bTwo && Does.Duo.What==EDuo::Selfie && Does.Duo.bFirst && Does.Duo.T>.12 && Does.Duo.T<2.95;
    if(bTwo) Together(Does.Duo.What,Does.Duo.T,Does.Duo.bFirst,duo::Flight(FVector::Dist2D(Body.GetLocation(),Does.Duo.Other.GetLocation())*.01),Which,Row);
    const double Big=FMath::Max(.5,Does.Tall), Pace=Does.Speed/Big; const bool Walks=!Sits && Kin(Which) && Does.Speed>=0.;
    if(Walks) A.Phase=FMath::Frac(A.Phase+(Pace>.05?Dt*Pace/tred::Stride(Pace):0.));
    static FStance S; static FBody Bones;
    A.Gang.bTogether=bTwo;
    A.Gang.Play(Which,Row,Walks?Pace:-1.,A.Phase,Dt,bTwo?.16:Does.Fade,S);
    A.Gang.Fly(S,!Sits && Dt>0. && !A.bFresh?(Body.GetLocation().Z-A.At.Z)*.01/Dt:0.,Body.GetLocation().Z*.01-Game.Floor(Body.GetLocation().X*.01,Body.GetLocation().Y*.01,Body.GetLocation().Z*.01+.1),!Sits && (Which==EClip::Air || Which==EClip::Jump),Dt);
    const auto Turned=[&](int Bone,const FQuat4f& By) { auto& Q=S.Turn[Place(Bone)]; Q=Q*By; };
    const FVector3f X(1.f,0.f,0.f), Y(0.f,1.f,0.f), Z(0.f,0.f,1.f);
    A.Breath=FMath::Frac(A.Breath+Dt*(.28+(Does.Speed>4.?.45:0.))); const double Air=1.1*FMath::Sin(2.*PI*A.Breath);
    Turned(B::Chest,About(X,.9*Air)); Turned(B::Neck,About(X,-.6*Air));
    // His shoulders go first in a bend, and he leans into it.
    const double Head=FMath::DegreesToRadians(Body.Rotator().Yaw), Rate=Dt>0. && !A.bFresh?FMath::Clamp(Wrap(Head-A.Heading)/Dt,-6.,6.):0.; A.Heading=Head;
    A.Gang.Weigh(Walks?Does.Speed:0.,Walks?Rate*Does.Speed*2.4:0.,Walks,Dt);
    if(Walks) { Turned(B::Spine,About(X,-A.Gang.Lean.At*.5)*About(Y,-A.Gang.Side.At*.5)); Turned(B::Chest,About(X,-A.Gang.Lean.At*.3)*About(Y,-A.Gang.Side.At*.3)); }
    if(Sits) {
        const FSaddle Saddle=Does.Guest?alive::Chair(*Does.Guest):FSaddle{Does.Saddle[0],Does.Saddle[1],Does.Saddle[2],Does.Saddle[3],Does.bStands,Big};
        const char* In=Does.Guest?Does.Guest->Ride:Does.Ride; const int Chosen=Does.Guest?Does.Guest->At.Place:0;
        if(A.Ride!=In || A.Chair!=Chosen || !A.bSat) { A.Seat.Forget(); A.Feet.Forget(); A.Ride=In; A.Chair=Chosen; A.For=0; }
        const FVector At=Body.TransformPosition(FVector(0.,0.,IslandHero::SeatHeight))*.01, Goes=A.For && Dt>0.?(At-A.At*.01)/Dt:FVector::ZeroVector;
        if(Dt>0.) {
            const FVector Push=A.For>1?((Goes-A.Pace)/Dt).GetClampedToMaxSize(40.):FVector::ZeroVector;     // from over there it comes less smoothly
            const double Back=FMath::DegreesToRadians(Saddle.Back);
            const FVector Weighs=Body.InverseTransformVectorNoScale(Push+FVector(0.,0.,9.81))-FVector(0.,FMath::Sin(Back),FMath::Cos(Back))*9.81;
            A.Felt+=(Weighs*.7-A.Felt)*(1.-FMath::Exp(-Dt*9.)); A.Pace=Goes; A.At=At*100.; ++A.For;
        }
        A.Seat.Feel(A.Felt.Y,-A.Felt.X,A.Felt.Z,Dt); A.Seat.Rolled=Does.Rolled;
        // What his arms do besides: he waves, points or cheers from where he sits. Whoever drives does that with his right arm.
        A.Gest.To(Gestures(Which)?1.:0.,9.,Dt); const float Aired=float(FMath::Clamp(A.Gest.At,0.,1.));
        static FStance Does2; Does2=S;
        Read(Saddle.bUp?EClip::Idle:Does.Ride && !Does.Guest?EClip::Drive:EClip::Ride,A.Clock*30.,S);
        Turned(B::Chest,About(X,.9*Air)); Turned(B::Neck,About(X,-.6*Air));
        if(Does.Guest) GoesAlong(A.Seat,*Does.Guest,S,Bones);
        else {
            const FGrasp* Grasp=Does.Ride?GraspOf(Does.Ride,Does.RideBody):nullptr; const FPost* Post=Grasp && Does.bFront?PostOf(*Grasp):nullptr; const double Round=Post?Post->Paddle()?Paddles(*Post,Game.time,A.Pace.Size()):Post->Amount*Does.Front:0.;
            A.Seat.Sit(Grasp,Saddle,FMath::Clamp(Does.Steers,-1.,1.),0.,Dt,S,Bones,Post?&Round:nullptr);
        }
        if(const EFeet On=Saddle.bUp?FeetOf(In):EFeet::None; On!=EFeet::None) A.Feet.Stand(On,A.Pace.Size(),FMath::Clamp(Does.Steers,-1.,1.),false,-1.,island::wagen::BeatOf(Game.time),island::wagen::PushOf(A.Pace.Size(),1.),Dt,S,Bones);
        if(Does.Arms>.001) {                                                             // his arms in the air, as he does himself (HeroArms)
            static FStance Up1; Read(EClip::Chute,A.Clock*30.,Up1);
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) S.Turn[i]=Nlerp(S.Turn[i],Up1.Turn[i],float(FMath::SmoothStep(0.,1.,Does.Arms)));
            for(int e=0;e<2;e++) { const double Swing=Does.Arms*(7.*FMath::Sin(A.Clock*8.3+e*1.1)+4.*FMath::Sin(A.Clock*13.1+e*2.3)); Turned(e?B::UarmR:B::UarmL,About(Y,Swing)); Turned(e?B::FarmR:B::FarmL,About(Y,Swing*.8)); }
        }
        if(Aired>.002f) for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (!Does.Ride && K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) S.Turn[i]=Nlerp(S.Turn[i],Does2.Turn[i],Aired);
    } else A.At=Body.GetLocation();
    A.bSat=Sits;
    if(!Sits) {
        const duo::Hold H=bTwo?duo::Touch(Does.Duo.What,Does.Duo.T,DuoSpot(Body),DuoSpot(Does.Duo.Other),Does.Duo.bFirst):Does.Grips?*Does.Grips:duo::Hold();
        A.Two.Lean(bTwo?Does.Duo.What:Does.Grips?EDuo::Hands:EDuo::None,H,Does.Duo.bFirst,[&](const duo::Dot& D) { return FVector3f(Body.InverseTransformPosition(FVector(D.x,D.y,D.z)*100.)); },[&](const duo::Dot& D) { return FVector3f(Body.InverseTransformVectorNoScale(FVector(D.x,D.y,D.z))); },Big,Dt,S,Bones);
    } else A.Two.Forget();
    if(const bool bHoudt=KleinHoudt(Who); bHoudt || A.Palm.Carry.At>.002) { FHandsWant W; if(bHoudt) W.Holds=EHolds::Flat; A.Palm.Do(W,Dt,S,Bones); }
    // In one of the three suits: what the wall, the thread and the wind make of him, from the little that he tells (IslandHeldSamen.h).
    const auto* Held=HeldMaat && !Sits && !bTwo?HeldMaat->Praat.Van(Who):nullptr;
    if(Held) {
        auto& W=A.PakWil; const FVector V=HeldMaat->Al[Who].V,Haak=(FVector(Held->haak.x,Held->haak.y,Held->haak.z)-Body.GetLocation()*.01); const bool bOn=Held->bezig; W.Does=bOn?Held->doet:0; W.Suit=Held->pak; W.Turns=Held->beurt; W.V=FVector3f(V); W.Up=V.Size(); W.Along=0.; W.Fast=V.Size(); W.Bank=Held->bank; W.Gap=Held->ruimte;
        using D=island::held::Doet; W.Swing=W.Does==int(D::Zwaai)?Held->getal:0.; W.Arc=W.Does==int(D::Boog)?Held->getal:0.; W.Beat=W.Does==int(D::Zweeft)?Held->getal:9.; const bool bBij=Haak.Size()<90.; W.bThread=bOn && Held->draad && bBij; W.bRope=bOn && Held->touw && bBij; W.bTight=Held->strak; W.bWants=Held->knop; if(bBij) W.Hook=FVector3f(Haak);
        A.Pak.Follow(W,Dt,FQuat4f(Body.GetRotation())); if(A.Pak.In>0.) A.Pak.Pose(W,Dt,Big,S,Bones);
    } else if(A.Pak.In>0.) A.Pak.Forget();
    for(int i=0;i<Kinds;i++) Joint(S,i,Bones);
    // He looks at whoever is there, or where he goes.
    {
        double ToSide=0., ToUp=0.;
        const bool bTo=bTwo && Does.Duo.What!=EDuo::Hands && Does.Duo.What!=EDuo::Piggyback && !(Does.Duo.What==EDuo::Hug && Does.Duo.T>.6 && Does.Duo.T<2.3);
        if(Does.Looks || bTo) {
            const FVector3f Way=FVector3f(Body.InverseTransformPosition(bTo?DuoLooks(Does.Duo,Body):*Does.Looks))-Bones.P[B::Head];
            const double Aside=FMath::RadiansToDegrees(FMath::Atan2(Way.X,Way.Y));
            if(FMath::Abs(Aside)<105.) { ToSide=FMath::Clamp(Aside,-62.,62.)*.85; ToUp=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Way.Z,FMath::Sqrt(Way.X*Way.X+Way.Y*Way.Y))),-28.,34.)*.8; }
        } else if(Walks) ToSide=FMath::Clamp(-Rate*9.,-28.,28.);
        A.Yaw.To(ToSide,7.5,Dt); A.Pitch.To(ToUp,7.5,Dt); if(A.bFresh) { A.Yaw=A.Pitch=FEase(); }
        const FQuat4f Half=About(Z,-A.Yaw.At*.42)*About(X,A.Pitch.At*.4);
        const FQuat4f Nape=Half*Bones.G[B::Neck], Skull=Half*Half*Bones.G[B::Head];
        FSeated::Keep(S,Bones,B::Neck,Nape); Bones.G[B::Neck]=Nape; FSeated::Keep(S,Bones,B::Head,Skull);
        const double Rest=.16; for(int e=0;e<2;e++) S.Turn[Place(e?B::EyeR:B::EyeL)]=About(Z,-FMath::Clamp(A.Yaw.At*Rest,-14.,14.))*About(X,FMath::Clamp(A.Pitch.At*Rest,-8.,8.));
    }
    A.NextBlink-=Dt; A.Blink+=Dt; if(A.NextBlink<=0.) { A.NextBlink=1.6+3.6*A.Dice.FRand(); A.Blink=0.; }
    const double Shut=FMath::Max(0.,1.-FMath::Abs(A.Blink-.075)/.085);
    if(Shut>0.) for(int e=0;e<2;e++) {
        auto& U=S.Turn[Place(e?B::LiduR:B::LiduL)]; auto& L=S.Turn[Place(e?B::LiddR:B::LiddL)];
        U=Nlerp(U,About(X,-B::LidUp),float(Shut)); L=Nlerp(L,About(X,B::LidLow),float(Shut));
    }
    if(Does.Joy>.01) {                                                                    // he laughs, and over the edge his mouth is wide open
        for(int e=0;e<2;e++) { S.Shift[B::Keep[Place(e?B::SmileR:B::SmileL)].Moves]+=FVector3f(e?-.35f:.35f,-.15f,.55f)*float(Does.Joy*.55); S.Shift[B::Keep[Place(e?B::BrowR:B::BrowL)].Moves]+=FVector3f(0.f,.05f,.1f)*float(Does.Joy*1.3); }
        Turned(B::Jaw,About(X,-(4.*Does.Joy+(Does.Arms>.3?9.*Does.Arms+2.*FMath::Sin(A.Clock*17.):0.))));
    }
    for(int i=0;i<Kinds;i++) Joint(S,i,Bones);
    if(Sits || bHangs || !Does.bGround || !OwnFeet(Which) || A.Pak.In>0.) A.Gang.Feet.Forget();
    else A.Gang.Stand(Bones,Body,A.Phase,FMath::Max(0.,Does.Speed),Does.Speed>.12,true,true,false,0.,Dt,[&](double Gx,double Gy,double) { const double F=Game.Floor(Gx,Gy,Body.GetLocation().Z*.01+.35); return F+RoadDeck.Rise(Gx,Gy,F); },Big);
    if(!Sits) A.Two.Take(Bones);
    A.Hips=Bones.P[B::Pelvis];
    if(A.Palm.Carry.At>.5) { A.Palm.Held(Bones); A.PalmAt=Body.TransformPosition(FVector(A.Palm.Grip)); A.PalmAge=GFrameCounter; }
    A.Gang.Halve(Bones);
    if(A.Pak.In>0.) { for(int e=0;e<2;e++) A.PakVuist[e]=Body.TransformPosition(FVector(A.Pak.Hold[e])); A.PakAge=GFrameCounter; }
    if(const int Mark=HeldVan(Who)&15) {
        if(Held && Mark<3) A.Cape.Lay(Bones,FQuat4f(Body.GetRotation()),FVector3f(HeldMaat->Al[Who].V),Dt,Mark==2 && Held->bezig && Held->doet==int(held::Doet::Zweeft)?1.:0.); else A.Cape.Forget();
        HeldBotten(Bones,Skull(Big),A.PakBot); A.PakBotAge=GFrameCounter;
    }
    A.bFresh=!ToCard(Card,Bones,A.Was,A.bFresh,Skull(Big));
    One.Rows[2]=0.f; One.Rows[3]=1.f; One.Rows[4]=0.f; One.Rows[5]=1.f; One.Rows[6]=0.f;
}

#include "IslandVolkShow.inl"
