// Something with two on foot, as he sees and hears it: the row of pictures from which he chooses, the clap, the squeeze, the tune they
// dance to, the ball between them and the picture of the two together. Who, what and since when is IslandSamenHand.cpp; how the figures
// stand and hold each other is IslandDuo.h and IslandAlive.cpp (samenbrug::Together puts them together).
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

using namespace island;

namespace samenhand
{
using Does=Twosome::Does;
constexpr int Faces=int(Does::Count);                                          // the last picture of the row: everybody's faces
const int Row[]={int(Does::Hug),int(Does::Five),int(Does::Piggyback),int(Does::Dance),int(Does::Ball),int(Does::Hands),int(Does::Selfie),Faces};
constexpr int Many=int(UE_ARRAY_COUNT(Row));
// Vader Jacob, in eighths of a beat and a half: every note a number of semitones above the do, or nothing.
constexpr int8 Hush=-99;
const int8 Tune1[]={0,Hush,2,Hush,4,Hush,0,Hush, 0,Hush,2,Hush,4,Hush,0,Hush, 4,Hush,5,Hush,7,Hush,Hush,Hush, 4,Hush,5,Hush,7,Hush,Hush,Hush,
    7,9,7,5,4,Hush,0,Hush, 7,9,7,5,4,Hush,0,Hush, 0,Hush,-5,Hush,0,Hush,Hush,Hush, 0,Hush,-5,Hush,0,Hush,Hush,Hush};
template<class T,class E> E Stem(T& Set,E Else,bool bGiggle)
{
    if constexpr(requires { Set.Or(E::samen_giechel,Else); }) { if(bGiggle) return Set.Or(E::samen_giechel,Else); }
    (void)Set; (void)bGiggle; return Else;
}
}
using namespace samenhand;

// Before his step: who is there, what the line says, and what just happened between the two.
void AIslandPilot::SamenHands(double Dt)
{
    FSamen& S=*Samen; const auto& L=S.Link; Twosome& T=Game.twosome; auto& H=S.Hand;
    T.clock=uint32(int64(FMath::Max(0.,L.Clock(S.Clock)))); T.slot=L.slot; T.grown=Saga.look.grown!=0;
    for(int i=0;i<samen::Most;i++) { T.bigs[size_t(i)]=S.Buddies[i].Face.tall>=28; if(!S.Buddies[i].bHere) S.Pairs[i].What=0; }
    for(const auto& E:T.out) S.Link.Tell(E);
    T.out.clear();
    H.Flash+=Dt; H.Age+=Dt; S.Waving=FMath::Max(0.,S.Waving-Dt); for(auto& B:S.Buddies) B.Waves=FMath::Max(0.,B.Waves-Dt);
    if(H.bRow) {
        // As long as his friend stands there. Whoever walks off or begins something else has no row any more.
        const int Near1=T.Near(Game); if(Near1>=0) { H.With=Near1; H.Off=0.; } else if((H.Off+=Dt)>.35) H.bRow=false;
        if(!L.In() || InMenu() || T.Busy() || S.Invite.Who>=0) H.bRow=false;
    }
    auto* PC=Cast<APlayerController>(GetController());
    const auto Shake=[&](float Hard,float Long) { if(PC && !bTest && bPad) PC->PlayDynamicForceFeedback(Hard,Long,true,true,true,true); };
    if(T.moment!=H.Seen) {
        H.Seen=T.moment; const int Who=T.with;
        const Pose& P=Game.fleet[Foot]; const FVector Me=AanM(FVector(P.x,P.y,P.z),Game.aboard);
        const FVector He=Who>=0?S.Buddies[Who].Real:Me, Mid=(Me+He)*.5;
        double Pan=0.; const double Loud=SamenNear(Mid,60.,Pan); auto& R=Effects.Random;
        switch(T.what) {
        case Does::Five: SamenClap(L.slot,Who); Shake(.7f,.12f); break;
        case Does::Hug:
            Lore.Cheered++; Shake(.35f,.5f);
            if(Loud>.01) { Sounds.Play(ESound::magic_sparkle,.35*Loud,Pan,.9); Sounds.Play(Stem(Sounds,ESound::kids_yay,true),.35*Loud,Pan); }
            for(int i=0;i<18;i++) { const double A=R.FRandRange(0.f,6.283f); Effects.Emit(Mid+FVector(.35*FMath::Cos(A),.35*FMath::Sin(A),R.FRandRange(.7f,1.3f)),FVector(FMath::Cos(A)*.5,FMath::Sin(A)*.5,R.FRandRange(.6f,1.5f)),FLinearColor(1.f,R.FRandRange(.25f,.5f),.5f,.95f),EIslandMask::Halo,R.FRandRange(.8f,1.5f),.10,.03,1.6,0.); }
            break;
        case Does::Dance:
            if(T.moment%2) Shake(.18f,.06f);
            for(int i=0;i<5;i++) { const double A=R.FRandRange(0.f,6.283f); Effects.Emit(Mid+FVector(.6*FMath::Cos(A),.6*FMath::Sin(A),R.FRandRange(.1f,.4f)),FVector(FMath::Cos(A)*.7,FMath::Sin(A)*.7,R.FRandRange(1.f,2.2f)),FLinearColor::MakeFromHSV8(uint8(R.RandRange(0,255)),170,255),i%2?EIslandMask::Halo:EIslandMask::Paper,R.FRandRange(.6f,1.1f),.07,.03,2.,R.FRandRange(-6.f,6.f)); }
            break;
        case Does::Selfie:
            if(!T.click) { if(Loud>.01) Sounds.Play(ESound::radio_beep,.25*Loud,Pan,1.4); break; }
            H.Flash=0.; H.Snap=Who; Shake(.3f,.1f); Lore.Cheered++; if(Loud>.01) Sounds.Play(ESound::camera_flash,.6*Loud,Pan);
            samenbrug::Snaps(*this,TEXT("samen"),Who);
            break;
        case Does::Ball: if(Loud>.01) Sounds.Play(ESound::pop,.30*Loud,Pan,.75); if(T.holds) Shake(.3f,.07f); break;
        default: break;
        }
    }
    // The tune is the same for both, because it hangs on the clock they share. Out of one pair of speakers it comes once.
    if(T.what==Does::Dance && T.off<0. && T.Since()>.3 && !bank::Right()) {
        const int Nth=int((T.Since()-.3)/.3);
        if(Nth!=H.Note) {
            H.Note=Nth; const int8 Is=Tune1[Nth%int(UE_ARRAY_COUNT(Tune1))]; const int Round=Nth/int(UE_ARRAY_COUNT(Tune1));
            if(Is!=Hush) Sounds.Play(ESound::piano_note,.42,0.,FMath::Pow(2.,(Is+(Round%3==2?2:Round%3==1?0:0))/12.));
            if(Nth%2==0) Sounds.Play(ESound::pop,Nth%4?.10:.16,0.,Nth%4?1.5:.55);
        }
    } else H.Note=-1;
    SamenBall();
}

// He presses while there is nothing here to do, and a friend is over there: he waves, and the other one sees it wherever he looks.
void AIslandPilot::SamenGreets()
{
    if(!Samen || !Samen->Link.In() || Samen->Waving>2. || Game.active!=Foot || Game.Hauled() || Game.twosome.Busy() || Game.twosome.Near(Game)>=0 || Game.romp.Busy() || !Prompt().IsEmpty()) return;
    FSamen& S=*Samen; const Pose& P=Game.Player(); const FVector2D Ahead(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw)); int Who=-1; double Best=.72;
    for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; B.bHere && B.bKnown) {
        const FVector2D Way(B.Now.x-P.x,B.Now.y-P.y); const double Far=Way.Size(); if(Far<2. || Far>140.) continue;
        if(const double Is=FVector2D::DotProduct(Way/Far,Ahead); Is>Best) { Best=Is; Who=i; }
    }
    if(Who<0) return;
    S.Waving=3.; samen::Event E; E.say=samen::Say::Show; E.k=1; E.to=uint8(Who); S.Link.Tell(E); Sounds.Click(ESound::pop,.3,1.3);
}

// The ball that they throw: between their hands, or on its way.
void AIslandPilot::SamenBall()
{
    FSamen& S=*Samen; auto& H=S.Hand; const Twosome& T=Game.twosome;
    FVector At; const bool bOn=T.Busy() && T.what==Does::Ball && T.off<0. && samenbrug::BallAt(*this,T,S.Buddies[T.with&7].Now,.01*S.Buddies[T.with&7].Place.GetScale3D().X*100.,At);
    if(!bOn) { if(H.Ball && H.Ball->IsVisible()) H.Ball->SetVisibility(false); return; }
    if(!H.Ball) {
        UStaticMesh* Mesh=ToyMesh[int(Toy::Ball)]?ToyMesh[int(Toy::Ball)]->GetStaticMesh().Get():nullptr; if(!Mesh) return;
        H.Ball=NewObject<UStaticMeshComponent>(this); H.Ball->SetupAttachment(GetRootComponent()); H.Ball->SetMobility(EComponentMobility::Movable); H.Ball->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        H.Ball->SetStaticMesh(Mesh); for(int i=0;i<Mesh->GetStaticMaterials().Num();i++) if(auto* Skin=ToyMesh[int(Toy::Ball)]->GetMaterial(i)) H.Ball->SetMaterial(i,Skin);
        H.Ball->SetUsingAbsoluteLocation(true); H.Ball->SetUsingAbsoluteRotation(true); H.Ball->SetUsingAbsoluteScale(true); H.Ball->RegisterComponent();
    }
    const FBoxSphereBounds Is=H.Ball->GetStaticMesh()->GetBounds(); const double K=10.5/FMath::Max(1.,double(Is.BoxExtent.GetMax()));
    const FQuat Turn=FRotator(T.throwing?T.Flown()*-420.:0.,FMath::RadiansToDegrees(Game.fleet[Foot].yaw),0.).Quaternion();
    H.Ball->SetWorldTransform(Aan(FTransform(Turn,At*100.-Turn.RotateVector(Is.Origin*K),FVector(K)),Game.aboard));
    if(!H.Ball->IsVisible()) H.Ball->SetVisibility(true);
}

// The row of pictures. True: the buttons were for this. He keeps standing, the world goes on.
bool AIslandPilot::SamenRowOpen() const { return Samen && Samen->Hand.bRow; }
bool AIslandPilot::SamenRow(int Step,bool bYes,bool bBack,bool bClick)
{
    if(!Samen || !Samen->Hand.bRow) return false;
    auto& H=Samen->Hand;
    if(bBack) { H.bRow=false; ButtonAge=0.; return true; }
    if(Step) { H.Pick=(H.Pick+Step+Many)%Many; H.Age=FMath::Max(H.Age,.3); Sounds.Click(ESound::pop,.25,1.35); ButtonAge=0.; }
    const bool bHere=bClick && Target.Act==EAct::SamenHand; if(bHere) H.Pick=FMath::Clamp(Target.Value,0,Many-1);
    if((bYes && H.Age>.15) || bHere) {
        ButtonAge=0.; H.bRow=false; const int What1=Row[H.Pick];
        if(What1==Faces) { bSamen=true; Samen->Pick=-1; return true; }
        if(Game.twosome.Ask(Does(What1),H.With,Game)) Sounds.Click(ESound::ding,.35,1.3); else Sounds.Click(ESound::pop,.3,.7);
        return true;
    }
    // A step with the keys that walk chooses; the mouse still looks round.
    return true;
}

namespace samenhand
{
// An open hand, held up: that is a high five. (The hand of the menus points at something.)
void Palm(const FSketch& Pen,double X,double Y,double D,double Clap,double Alpha)
{
    const double U=D*.01, K=1.+.06*Clap;
    const auto Hand1=[&](double Grow,const FLinearColor& Tone) {
        const auto Part=[&](double Cx,double Cy,double Wide,double Long1) { Pen.Plate(X+Cx*U*K,Y+Cy*U*K,(Wide+Grow)*U*K,(Long1+Grow)*U*K,Tone,(Wide+Grow)*U*K*.5); };
        static constexpr double High[]={44.,54.,50.,38.}; for(int i=0;i<4;i++) Part(-20.+i*15.5,-4.-High[i]*.5,13.5,High[i]+14.);
        Pen.Plate(X+3.*U*K,Y+18.*U*K,(62.+Grow)*U*K,(52.+Grow)*U*K,Tone,(22.+Grow*.5)*U*K);
        for(int i=0;i<4;i++) Pen.Disc(X-(29.+i*6.2)*U*K,Y+(16.-i*8.)*U*K,(19.-i*1.4+Grow)*U*K,Tone);      // the thumb
    };
    Hand1(13.,FLinearColor(1.f,1.f,1.f,float(Alpha))); Hand1(0.,Ink(0xffc83a,float(Alpha)));
    Pen.Disc(X+8.*U*K,Y+20.*U*K,26.*U*K,Ink(0xffdc78,float(Alpha)));
}
// Two faces, as they do it. The picture says everything: it is the two of them.
void Two(const FSketch& Pen,int What1,double X,double Y,double D,const samen::Face& Me,int Mine,const samen::Face& He,int His,bool bMeBig,bool bHeBig)
{
    const double T=Pen.Now, B=Pen.Beat, K=D*.46, A=K*(bMeBig?1.14:1.), C=K*(bHeBig?1.14:1.);
    switch(Does(What1)) {
    case Does::Five: Pen.Kid(Me,Mine,X-D*.29,Y+D*.10,A); Pen.Kid(He,His,X+D*.29,Y+D*.10,C); Palm(Pen,X,Y-D*.20-B*1.5,D*.36,B,1.); break;
    case Does::Hug: Pen.Kid(Me,Mine,X-D*(.18-.02*B),Y+D*.08,A); Pen.Kid(He,His,X+D*(.18-.02*B),Y+D*.08,C); Pen.Mark(Dash::Play::Hug,X,Y-D*.27,D*(.34+.03*B),D*(.34+.03*B)); break;
    case Does::Dance: { const double S1=FMath::Sin(T*5.2); Pen.Kid(Me,Mine,X-D*.24+S1*3.,Y+D*.10-FMath::Abs(S1)*5.,A); Pen.Kid(He,His,X+D*.24+S1*3.,Y+D*.10-FMath::Abs(S1)*5.,C); Pen.Mark(Dash::Play::Music,X,Y-D*.26,D*.32,D*.32,S1*12.); break; }
    case Does::Hands: Pen.Rect(Pen.White,X-D*.16,Y+D*.12,D*.32,D*.07); Pen.Kid(Me,Mine,X-D*.27,Y,A); Pen.Kid(He,His,X+D*.27,Y,C); Pen.Mark(Dash::Play::Walk,X,Y+D*.30,D*.26,D*.26); break;
    case Does::Piggyback: { const bool bMe=bMeBig || !bHeBig; const double Hop=2.*FMath::Abs(FMath::Sin(T*6.)); Pen.Kid(bMe?He:Me,bMe?His:Mine,X-D*.11,Y-D*.20-Hop,K*.92); Pen.Kid(bMe?Me:He,bMe?Mine:His,X+D*.07,Y+D*.16-Hop,K*1.15); break; }
    case Does::Ball: { const double F=FMath::Fmod(T*.7,2.), G=F<1.?F:2.-F; Pen.Kid(Me,Mine,X-D*.30,Y+D*.14,A*.92); Pen.Kid(He,His,X+D*.30,Y+D*.14,C*.92); Pen.Mark(Dash::Play::Ball,X+D*(G-.5)*.42,Y-D*.10-D*.22*4.*G*(1.-G)*.8,D*.24,D*.24,G*200.); break; }
    case Does::Selfie: Pen.Kid(Me,Mine,X-D*.17,Y+D*.14,A*.92); Pen.Kid(He,His,X+D*.17,Y+D*.14,C*.92); Pen.Mark(Dash::Play::Photo,X,Y-D*.24,D*.40,D*.36,B*3.); break;
    default: Pen.Kid(Me,Mine,X-D*.20,Y,K*.9); Pen.Kid(He,His,X+D*.20,Y,K*.9); Pen.Mark(Dash::Play::Flag,X,Y-D*.26,D*.30,D*.30); break;
    }
}
}

void FSketch::SamenHand()
{
    if(!Pawn->Samen || !Pawn->Samen->Link.In()) return;
    const FSamen& M=*Pawn->Samen; const auto& L=M.Link; const auto& H1=M.Hand; const Twosome& T=Pawn->Game.twosome;
    const auto Is=[&](int What1,double X,double Y,double D,int Who) { const auto& F=M.Buddies[Who&7].Face; Two(*this,What1,X,Y,D,L.face,L.slot,F,Who,T.grown,F.tall>=28); };
    static const TCHAR* Names[]={TEXT("Knuffel"),TEXT("High five"),TEXT("Op de rug"),TEXT("Dansen"),TEXT("Overgooien"),TEXT("Hand in hand"),TEXT("Selfie"),TEXT("Meer")};
    const uint32 Rises=glass::Id(850), Chip=glass::Id(851);
    if(H1.bRow && H1.With>=0) {
        const double Up=glass::Spring(Rises,1.,320.,19.), Gap=FMath::Min(112.,(W-24.)/Many), A=Gap-8., Y=H-132.+150.*(1.-FMath::Min(1.,Up));
        Card(X0,Y,Gap*Many+18.,146.,Glass,34.);
        for(int i=0;i<Many;i++) {
            const double X=X0+(i-(Many-1)*.5)*Gap; const bool Over=Spot(EAct::SamenHand,i,X,Y,A,132.), On=H1.Pick==i; const double K=Lift(EAct::SamenHand,i,Over || On,.06), Big=glass::Slide(glass::Id(852,i),On?1.:0.,14.,0.);
            Card(X,Y-8.*Big,A*K,128.*K,On?Lemon:Over?Ink(0xfff0a0):Ink(0x2456c8,.98f),24.);
            Is(Row[i],X,Y-20.-8.*Big,A*.92*K,H1.With); Label(Names[i],X,Y+44.-8.*Big,13.5,On || Over?Navy:White,true,A-10.);
        }
        Key(Pad?TEXT("A"):TEXT("E"),X0+(H1.Pick-(Many-1)*.5)*Gap+A*.40,Y-72.,34.);
        Finger();
        return;
    }
    glass::Spring(Rises,0.,900.,60.);
    // What they do now, and the button that belongs to it.
    const bool bOn=T.Busy() && T.off<0. && T.with>=0 && T.what!=Does::Selfie && Twosome::Long(T.what)<=0. && T.Since()>.6;
    const double In=glass::Slide(Chip,bOn?1.:0.,9.,0.);
    if(bOn && In>.02) {
        const double Y=H-104.+130.*(1.-In); Card(X0,Y,286.,96.,Glass,40.); Is(int(T.what),X0-84.,Y,84.,T.with);
        if(T.what==Does::Ball) {
            const bool bMay=T.holds && !T.throwing; const double B1=bMay?Beat:0.;
            Mark(Dash::Play::Ball,X0+6.,Y-2.,52.+4.*B1,52.+4.*B1,Now*(bMay?0.:200.)); Key(Pad?TEXT("X"):TEXT("E"),X0+72.,Y,bMay?50.+3.*B1:40.,bMay?1.:.4);
        } else { Mark(Dash::Play::StepOut,X0+6.,Y-2.,52.,48.); Key(Pad?TEXT("A"):TEXT("Spatie"),X0+82.,Y,Pad?46.:34.); }
    }
    // Beside a friend who stands still: there is something to do here.
    if(!T.Busy() && bCalm) if(const int Who=T.Near(Pawn->Game); Who>=0 && M.Invite.Who<0 && !M.Hand.bRow && M.Buddies[Who].bKnown) {
        const FVector At=(M.Buddies[Who].Real+FVector(0.,0.,1.42*M.Buddies[Who].Place.GetScale3D().X+.22))*100.;
        if(FVector::DotProduct(At-Pawn->Camera->GetComponentLocation(),Pawn->Camera->GetForwardVector())>30.) {
            const FVector Flat=Canvas->Project(At); const double X=Flat.X/S, Y=FMath::Clamp(Flat.Y/S-26.+2.*Beat,60.,H-190.);
            // Only over a friend he sees, and not in the corner where the map and the buttons are.
            if(X>70. && X<W-70. && !(X<330. && Flat.Y/S>H-430.)) { Card(X,Y,116.,52.,Glass,25.); Mark(Dash::Play::Smile,X-28.,Y-1.,40.,40.); Key(Pad?TEXT("View"):TEXT("U"),X+26.,Y,Pad?30.:36.); }
        }
    }
    // The flash, and the picture that comes out of it: beside their heads, with the two who were on it, also when they have let go by then.
    if(M.Hand.Flash<3.4) {
        const double T1=M.Hand.Flash; if(T1<.5) Rect(FLinearColor(1.f,1.f,1.f,float(.95*FMath::Exp(-T1*9.))),0.,0.,W,H);
        const double In1=FMath::SmoothStep(.15,.5,T1), Out=FMath::SmoothStep(2.7,3.3,T1), K=In1*(1.-.7*Out), X=FMath::Lerp(X0-FMath::Min(W*.26,430.),W-70.,Out), Y=FMath::Lerp(H*.36,60.,Out);
        if(const int Who=M.Hand.Snap; K>.05 && Who>=0) {
            Card(X,Y,250.*K,280.*K,White,12.); Card(X,Y-20.*K,222.*K,206.*K,Ink(0x7fd0ff),8.);
            Kid(L.face,L.slot,X-48.*K,Y-10.*K,112.*K); Kid(M.Buddies[Who&7].Face,Who&7,X+48.*K,Y-10.*K,112.*K);
            Mark(Dash::Play::Hug,X,Y+106.*K,42.*K,42.*K);
        }
    }
}
