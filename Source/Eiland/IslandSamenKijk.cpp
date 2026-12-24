// "Look over there!" He holds U for a moment, and what is in the middle of his picture is marked for everybody: a ring of light on the
// spot, and an arrow with his face over it, on every screen. Then he does not have to explain where it is, and nobody has to read.
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandPaint.h"
#include "IslandView.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

using namespace island;

namespace samenkijk
{
constexpr double Stays=9.;                         // seconds that it can be seen
constexpr uint32 Points1=1u, Strokes1=2u;                          // the first byte of what is told: what it is about
FLinearColor Tinted(int Who) { const uint32 C=samen::Colours[Who&7]; return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
}
using namespace samenkijk;

// The key: a tap is the board with everybody, or the row of pictures beside a friend; held, it points. Alone it answers at once.
bool AIslandPilot::SamenTap(APlayerController* PC,double Dt)
{
    const bool bPress=PC->WasInputKeyJustPressed(EKeys::U);
    if(!Samen) return bPress;
    double& Held=Samen->Kijk.Held;
    if(!Samen->Link.In() || Samen->Invite.Who>=0 || Game.twosome.Busy() || Contest.Podium()>=0. || !SamenGathered()) { Held=-1.; return bPress; }
    if(bPress) Held=0.;
    if(Held<0.) return false;
    if(!PC->IsInputKeyDown(EKeys::U)) { Held=-1.; return true; }
    Held+=Dt;
    if(Held>.3) { Held=-1.; SamenPoint(); }
    return false;
}

void AIslandPilot::SamenPoint()
{
    FSamen& S=*Samen;
    if(!S.Link.In() || S.Clock<S.Kijk.Next) return;
    S.Kijk.Next=S.Clock+.7;
    // Along the middle of the picture, just over his own head, until something is there. Nothing: somewhere in the sky.
    const FVector Eye=Camera->GetComponentLocation()*.01; FRotator Way=Camera->GetComponentRotation(); Way.Pitch=FMath::Min(85.,Way.Pitch+3.5);
    const FVector Dir=Way.Vector();
    const double Skip=Game.active==Foot?4.:9.;     // past himself and his ride
    double Far=Skip; FVector At=Eye+Dir*Far; bool bHit=false;
    while(Far<900. && !bHit) {
        const double Step=FMath::Clamp(Far*.04,1.,14.); const FVector To=Eye+Dir*(Far+Step);
        const double Free=sight::Walls(Game,{At.X,At.Y,At.Z},{To.X,To.Y,To.Z},.1);
        FVector Is=FMath::Lerp(At,To,Free); bHit=Free<1.;
        const double Low=FMath::Max(Surface(Is.X,Is.Y),0.);
        if(Is.Z<=Low) { Is.Z=Low; bHit=true; }
        At=Is; Far+=Step;
    }
    if(!bHit) At=Eye+Dir*320.;
    Bag B; B.Byte(Points1).Fix(At.X,.01,3).Fix(At.Y,.01,3).Fix(At.Z,.01,3);
    Game.words.Tell(Topic::Samen,B.bytes);
    if(Game.active==Foot && FMath::Abs(Game.Player().speed)<.6) Game.fleet[Foot].yaw=FMath::Atan2(Dir.Y,Dir.X);      // he turns to it, and his arm goes up (IslandAlive.cpp)
    S.Kijk.Arm=2.2; SamenSpot(FMath::Max(0,S.Link.slot),At);
}

void AIslandPilot::SamenSpot(int Who,const FVector& At)
{
    auto& One=Samen->Kijk.Spots[Who&7]; One.At=At; One.Age=0.; One.bOn=true; One.Next=0.;
    if(bank::Right() && Who!=Samen->Link.slot) return;      // one pair of speakers: the left half lets it hear
    const FVector To=(At-Camera->GetComponentLocation()*.01).GetSafeNormal();
    Sounds.Play(ESound::ding,.5,FMath::Clamp(FVector::DotProduct(To,Camera->GetRightVector()),-1.,1.)*.8,1.3); Sounds.Play(ESound::magic_sparkle,.3);
}

void AIslandPilot::SamenPoints(double Dt)
{
    FSamen& S=*Samen;
    for(Words::Word W;Game.words.Take(Topic::Samen,W);) {
        Unbag U(W.bytes); const uint32 What1=U.Byte(); const double X=U.Fix(.01,3), Y=U.Fix(.01,3), Z=U.Fix(.01,3);
        if(What1==Strokes1 && U.End() && W.who>=0 && W.who<samen::Most) { const auto& F=Game.company.all[size_t(W.who)]; if(F.here) Game.pet.Loved(W.who,F.x,F.y,F.z); continue; }      // a friend strokes his dog
        if(What1!=Points1 || !U.End() || W.who<0 || W.who>=samen::Most || FMath::Abs(X)>20000. || FMath::Abs(Y)>20000. || Z<-60. || Z>4000.) continue;
        SamenSpot(W.who,FVector(X,Y,Z));
    }
    auto& C=Game.company; if(C.strokes) { C.strokes=false; Bag B; B.Byte(Strokes1).Fix(0.,.01,3).Fix(0.,.01,3).Fix(0.,.01,3); Game.words.Tell(Topic::Samen,B.bytes,C.patted); }
    if(FVector Head; C.hearts!=S.Hearts && SamenPats(Head)) { auto& One=PetShow.Rising[PetShow.Next++%FPetShow::Most]; auto& R=Effects.Random; One.At=Head*.01+FVector(R.FRandRange(-.16f,.16f),R.FRandRange(-.16f,.16f),.15); One.Age=0.; One.Lean=R.FRandRange(-14.f,14.f); PetSound(ESound::pop,.16,1.5); }
    S.Hearts=C.hearts;
    S.Kijk.Arm=FMath::Max(0.,S.Kijk.Arm-Dt);
    const FVector Eye=Camera->GetComponentLocation()*.01;
    for(int i=0;i<samen::Most;i++) {
        auto& One=S.Kijk.Spots[i]; if(!One.bOn) continue;
        One.Age+=Dt; if(One.Age>Stays || !S.Link.In()) { One.bOn=false; continue; }
        if(Dt<=0. || S.Clock<One.Next || InMenu()) continue;
        // Rings that open on the spot, and a few sparks that go up from it. As big as can be seen from where he stands.
        One.Next=S.Clock+.05; auto& R=Effects.Random; const FLinearColor Tint=Tinted(i);
        const double Size=FMath::Clamp(FVector::Dist(Eye,One.At)*.02,.5,7.), Turn1=One.Age*3.4, Open1=FMath::Frac(One.Age*.8);
        for(int k=0;k<4;k++) { const double A=Turn1+k*UE_DOUBLE_PI*.5; Effects.Emit(One.At+FVector(FMath::Cos(A),FMath::Sin(A),.05)*Size*(.4+1.1*Open1),FVector::ZeroVector,Tint.CopyWithNewOpacity(float(.95*(1.-Open1*.6))),EIslandMask::Halo,.45,.22*Size,.02,0.); }
        if(R.FRand()<.4f) Effects.Emit(One.At,FVector(R.FRandRange(-.3f,.3f),R.FRandRange(-.3f,.3f),R.FRandRange(1.f,2.f))*Size,FLinearColor(1.f,.92f,.5f,1.f),EIslandMask::Core,R.FRandRange(.6f,1.1f),.07*Size,0.,0.);
    }
}

bool AIslandPilot::SamenShows() const { return Samen && Samen->Kijk.Arm>0.; }

// The arrow with the face of whoever points: over the spot, or at the edge on the side where it is.
void FSketch::SamenKijk() const
{
    if(!Pawn->Samen || !Pawn->Samen->Link.In()) return;
    const FSamen& M=*Pawn->Samen; const FVector Eye=Pawn->Camera->GetComponentLocation(), Ahead=Pawn->Camera->GetForwardVector();
    for(int i=0;i<samen::Most;i++) {
        const auto& One=M.Kijk.Spots[i]; if(!One.bOn) continue;
        const FVector At=(One.At+FVector(0.,0.,.4))*100.; const double Away=FVector::Dist(At,Eye)*.01;
        const bool bFront=FVector::DotProduct(At-Eye,Ahead)>30.; const FVector Flat=bFront?Canvas->Project(At):FVector::ZeroVector;
        double X=Flat.X/S,Y=Flat.Y/S; const bool bSeen=bFront && X>60. && X<W-60. && Y>150. && Y<H-60.;
        const double In=FMath::Min(1.,One.Age*5.), Out=FMath::Clamp((Stays-One.Age)*2.5,0.,1.), K=FMath::Sin(In*UE_DOUBLE_PI*.5)*(1.+.35*FMath::Sin(In*UE_DOUBLE_PI)), Jump1=9.*FMath::Abs(FMath::Sin(One.Age*4.2));
        const samen::Face& F=i==M.Link.slot?M.Link.face:M.Buddies[i].Face;
        const FLinearColor Tint=Tinted(i);
        if(bSeen) {
            Stamp(Dash::Glow,X,Y-58.-Jump1,150.*K,150.*K,Faded(Tint,.55*Out)); Stamp(Dash::Nav,X,Y-26.-Jump1,46.*K,50.*K,Faded(White,Out),180.); Stamp(Dash::Nav,X,Y-27.-Jump1,34.*K,38.*K,Faded(Tint,Out),180.);
            Kid(F,i,X,Y-72.-Jump1,54.*K,Out);
            if(Away>60.) { Card(X,Y-112.-Jump1,82.,24.,Faded(White,.95*Out),11.); Label(Away<950.?FString::Printf(TEXT("%d M"),FMath::RoundToInt(Away/10.)*10):FString::Printf(TEXT("%.1f KM"),Away*.001),X,Y-112.-Jump1,14.,Faded(Navy,Out),true,76.); }
        } else {
            const double Side1=FMath::Atan2(One.At.Y-Eye.Y*.01,One.At.X-Eye.X*.01)-Pawn->ViewYaw; const bool bRight=FMath::Sin(Side1)>=0.;
            X=bRight?W-74.:74.; Y=FMath::Clamp(H*.40+(i%3)*70.,170.,H-280.); const double Push=(bRight?1.:-1.)*(4.+Jump1);
            Stamp(Dash::Glow,X,Y,150.*K,150.*K,Faded(Tint,.6*Out)); Kid(F,i,X,Y,60.*K,Out); Stamp(Dash::Nav,X+(bRight?40.:-40.)+Push,Y,38.*K,42.*K,Faded(Lemon,Out),bRight?90.:270.);
        }
    }
}
