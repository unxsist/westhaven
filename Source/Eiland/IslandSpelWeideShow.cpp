// The play meadow as he sees and hears it (IslandSpelWeide.h): the child that tumbles round in the ball, the one who hangs in the sling and
// lands on his bottom, the board that throws them up, the plank over the water, the two who fall into the mud after each other. Every figure
// (himself, his friends, a child of the town who takes the free place) gets its pose from the same few lines, so what he sees of his friend
// is what his friend sees of himself. The rules are elsewhere; nothing in here decides anything.
#include "IslandGame.h"
#include "IslandSamenGame.h"
#include "IslandSamenBrug.h"
#include "IslandSpelSport.h"
#include "IslandSpelLampen.h"
#include "IslandSpelLens.h"
#include "IslandDuo.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "IslandHero.inl"

using namespace island;
using IslandHero::EClip;

namespace weideshow
{
using W=Weide; using Lane=Weide::Lane; using Rope=Weide::Rope;
double Soft(double A,double B,double T) { const double K=FMath::Clamp((T-A)/(B-A),0.,1.); return K*K*(3.-2.*K); }
double Toward(double Is,double Want,double Rate,double Dt) { return Is+(Want-Is)*(1.-FMath::Exp(-Rate*Dt)); }
double Degrees(double A) { return FMath::RadiansToDegrees(A); }
// The place of a toy: from its own frame (metres, x ahead, y to the right) into the world, and back.
struct FStage
{
    FVector O,Ahead,Right; double Yaw;
    explicit FStage(const W::Frame& F) : O(F.x,F.y,W::Ground), Ahead(FMath::Cos(F.yaw),FMath::Sin(F.yaw),0.), Right(-FMath::Sin(F.yaw),FMath::Cos(F.yaw),0.), Yaw(FMath::RadiansToDegrees(F.yaw)) {}
    FVector In(double X,double Y,double Z=0.) const { return O+Ahead*X+Right*Y+FVector(0.,0.,Z); }
    FVector Way(double X,double Y,double Z=0.) const { return Ahead*X+Right*Y+FVector(0.,0.,Z); }
    double Along(const FVector& P) const { return FVector::DotProduct(P-O,Ahead); }
    double Aside(const FVector& P) const { return FVector::DotProduct(P-O,Right); }
    FQuat Turn(const FQuat& Q=FQuat::Identity) const { return FQuat(FRotator(0.,Yaw,0.))*Q; }
};
duo::Dot Dot(const FVector& P) { return {P.X,P.Y,P.Z}; }

// What a figure does: metres and degrees, in the world.
struct FPose
{
    EClip Clip=EClip::Idle; double Frame=0., Fade=.16; bool bSits=false;
    FVector At=FVector::ZeroVector;                            // under his feet; when he sits: under his hips
    double Yaw=0., Pitch=0., Roll=0., About=0.;                // turned over a point so far above that. Pitch: plus is backwards
    duo::Hold Grips; bool bGrips=false; double Arms=0., Joy=0.; bool bLooks=false; FVector Looks=FVector::ZeroVector;
    void Take(int Hand,const FVector& Palm,const FVector& Faces,const FVector& Fingers,double Curl=.9,double Firm=1.) { bGrips=true; Grips.firm[Hand]=Firm; Grips.palm[Hand]=Dot(Palm); Grips.faces[Hand]=Dot(Faces); Grips.fingers[Hand]=Dot(Fingers); Grips.curl[Hand]=Curl; }
};
FTransform PlaceOf(const FPose& P,double Tall)
{
    const FQuat Q=FRotator(P.Pitch,P.Yaw,P.Roll).Quaternion(); const FVector Up(0.,0.,1.);
    const FVector Foot=P.At+Up*P.About-Q.RotateVector(Up*(P.About+(P.bSits?IslandHero::SeatHeight*.01*Tall:0.)));
    return FTransform(FQuat(FRotator(0.,-90.,0.)),FVector::ZeroVector,FVector(Tall))*FTransform(Q,Foot*100.);
}
// Five children of the town: who comes to play along on which toy.
const samen::Face Town[]={{4,1,1,1,3,2,3,1,0,0,0,0},{1,1,0,2,4,4,2,2,0,0,0,0},{6,0,0,4,0,3,1,3,0,0,0,0},{5,1,6,1,2,5,4,1,0,0,0,0},{2,8,0,3,5,0,0,0,0,0,0,0},{8,0,0,2,1,2,2,2,0,0,0,0},{3,4,2,1,3,1,4,2,0,0,0,0},{7,2,0,1,2,3,3,1,0,0,0,0}};
constexpr double Belly=.65;                                    // the middle of his body above his feet
int Bits(unsigned M) { int N=0; for(;M;M&=M-1u) N++; return N; }
// The small ball in his hands: before his chest, and then back beside him as far as he pulls.
FVector Hand(const FVector& At,const FVector& Fwd,const FVector& Side,double Pull,double Tall)
{
    const FVector Up(0.,0.,1.), Chest=At+Fwd*.29*Tall+Up*.84*Tall; const double A=FMath::DegreesToRadians(FMath::Lerp(38.,-78.,Soft(.05,1.,Pull)));
    return FMath::Lerp(Chest,At+Side*.23*Tall+Up*.93*Tall+(Fwd*FMath::Sin(A)-Up*FMath::Cos(A))*.52*Tall,Soft(.02,.25,Pull));
}
}
using namespace weideshow;

struct FWeideShow
{
    struct FWho
    {
        int Toy=0, Place=-1; double In=9., Long=.6, High=90.; FTransform From=FTransform::Identity, Was=FTransform::Identity; double Gone=9.;
        double Pull=-1., Backs=0., Step=0., Tumble=0., Heave=0., Shot=0.; int Taps=-1, Jump=-1; double Lands=9.;
    } Folk[20];                                                // 0..7 friends, 8 himself, 9 and on: the child of the town on that toy
    static constexpr int Him=8, Extra=9;
    TStrongObjectPtr<UStaticMeshComponent> Hung[W::Toys]; int Hangs=0, Lit=-1; bool bParty=false; double Rings=0., Bang=0., Danced=0.;      // the seven balls on the gate, and the party
    TStrongObjectPtr<UPointLightComponent> Roof[2];            // two lamps under the roof of the little hall: by day it is dark in there
    int Was1=-1, Hop1=-1, Cluck=0;                             // the thing on their heads at the board; and that it is heard hopping (2: the hen)
    double Clock=0., Lift=0., Help[2][W::HelpMost]{}, Tips=0., Shake=0., Wet=0.; bool bLive[W::Toys]{}, bKnown=false; double Seen=9., Snapped=60.;
    AIslandPilot::FPuppet Bodies[2]; int Dressed[2]={-1,-1}; duo::Hold Holds; FVector Looks=FVector::ZeroVector;
    FTransform Pins[3][pins::Alley::Count]; int Face[pins::Alley::Count]{}; bool bPins=false;
    // What has been heard and seen of it already.
    struct { int Phase[3]={-1,-1,-1},Knocks[3]{},Board=-1,Good=0,Throw=-1,Rope=-1,Heaves=0,Swaps=0,In=0; double Fell=-99.,Knock=0.,Spray=0.,Twang=0.; int Swing=-1,Loops=0,Hears=0,Cow=-1,Runs=0,Calls[2]={-1,-1},Stretch=0,Bumps=0,Step=0,Tumbles=0,Taps[2]={}; double Baa=6.; bool bHop[2]={},bWet[2]={},bLand[4]={true,true,true,true}; double Past=0.; bool bLands=true,bAgain=true; bool bMissed=true,bSplash=true,bUp=true,bMud[2]{},bPail=true,bTrick=false,bBeat[3]{}; } Heard;
    // His picture.
    struct { bool bOn=false; int Toy=0,Place=0; double In=0.,HandX=0.,HandY=0.,LookX=0.,LookY=0.,Still=9.,Yaw=0.,Pitch=0.,Fov=70.; FVector Eye=FVector::ZeroVector,From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity; double FromFov=70.; } View;

    FTransform Hops(FWho& Who,int Toy,int Place,const FTransform& Want,double Dt,const FTransform* Came=nullptr);
    void Pose(const W& G,int Who,int Toy,int Place,double Tall,double Dt,FPose& P);
    const FWho* Opposite(int Toy,int Place) const { for(const auto& One:Folk) if(One.Toy==Toy && One.Place==Place && One.Gone<.3) return &One; return nullptr; }
    void Look(FPose& P,int Toy,int Place) const { if(const auto* He=Opposite(Toy,1-Place)) { P.bLooks=true; P.Looks=He->Was.TransformPosition(FVector(0.,0.,100.))*.01; } }
    void Lanes(AIslandPilot& Me,const W& G,double Dt);
    void Things(AIslandPilot& Me,const W& G,double Dt);
    void Ropes(AIslandPilot& Me,const W& G,double Dt);
    void Extras(AIslandPilot& Me,const W& G,double Dt);
    void Hears(AIslandPilot& Me,const W& G,double Dt);
    void Gate(AIslandPilot& Me,const W& G,double Dt);
    // The cow for two (IslandSpelKoeShow.inl).
    struct { double Worn[2]={},Nod=0.,NodV=0.,Flop=99.,Sheep=0.; int Flops=-1; bool bLoose=false; FTransform Last[2],MidFrom,SheepAt; FVector FlopAt=FVector::ZeroVector; } Suit;
    void Herd(const W& G,FWho& One,int Place,double Tall,double Dt,FPose& P);
    void Cows(AIslandPilot& Me,const W& G,double Dt);
    bool Woolly(const W& G,int Nth,double Time,FTransform& At,float& RowA,float& RowB,float& Blend) const;
    static void Set(USceneComponent* One,const FVector& At,const FQuat& Q,double Size=1.) { if(One) One->SetWorldTransform(FTransform(Q,At*100.,FVector(Size))); }
    static void Shows(UPrimitiveComponent* One,bool bShow) { if(One && One->IsVisible()!=bShow) One->SetVisibility(bShow); }
};

// He changes places, or gets on: a jump through the air instead of being there all at once.
FTransform FWeideShow::Hops(FWho& Who,int Toy,int Place,const FTransform& Want,double Dt,const FTransform* Came)
{
    if(Who.Toy!=Toy || Who.Place!=Place) {
        const bool bSame=Who.Toy==Toy && Who.Gone<.5; const FTransform& Old=bSame || !Came?Who.Was:*Came; const double Far=FVector::Dist(Old.GetLocation(),Want.GetLocation());
        Who.In=(bSame && Far<4500.) || (Came && Far<1400.)?0.:9.; Who.From=Old; Who.Long=FMath::Clamp(.45+Far*.00025,.45,1.1); Who.High=FMath::Clamp(50.+Far*.12,60.,320.); Who.Toy=Toy; Who.Place=Place;
        Who.Pull=-1.; Who.Backs=0.; Who.Tumble=0.; Who.Lands=9.; Who.Jump=-1; Who.Shot=0.;
    }
    Who.Gone=0.; Who.In+=Dt/Who.Long; FTransform Now=Want;
    if(Who.In<1.) { const double K=Soft(0.,1.,Who.In); Now.Blend(Who.From,Want,float(K)); Now.SetScale3D(Want.GetScale3D()); Now.AddToTranslation(FVector(0.,0.,Who.High*4.*Who.In*(1.-Who.In))); }
    Who.Was=Now; return Now;
}

#include "IslandSpelKoeShow.inl"

// ---------------------------------------------------------------- the poses
void FWeideShow::Pose(const W& G,int Who,int Toy,int Place,double Tall,double Dt,FPose& P)
{
    auto& One=Folk[Who]; const W::Toy T=W::Toy(Toy); const FStage F(W::Stands(T,1+Place)); const Perched Q=G.Seat(T,Place); const W::Kid* Kid=Who==Him?&G.me:Who<8?&G.mates[size_t(Who)]:nullptr;
    P.At=FVector(Q.x,Q.y,Q.z); P.Yaw=Degrees(FMath::Atan2(Q.fy,Q.fx)); const double Beat=Clock*30.+Who*13.; P.Frame=Beat; P.Joy=.3;
    const FVector Fwd=FRotator(0.,P.Yaw,0.).Vector(), Side(-Fwd.Y,Fwd.X,0.), Up(0.,0.,1.);
    const auto Clip=[&](EClip Which,double Frame,double Fade=.16) { P.Clip=Which; P.Frame=FMath::Max(0.,Frame); P.Fade=Fade; };
    if(Kid && Kid->taps!=One.Taps) { if(One.Taps>=0) One.Heave=1.; One.Taps=Kid->taps; }
    One.Heave=FMath::Max(0.,One.Heave-Dt*4.5);
    switch(T) {
    case W::Reus: {
        const Lane& L=G.lanes[0]; const double S=G.now-L.since, X=F.Along(P.At), Fast=FMath::Max(1.,L.sim.ball.v.x);
        if(!Place) {
            // In the ball. He looks through his fingers while he is drawn back, runs along for a few steps, and then he goes round with it.
            P.About=.82; Look(P,Toy,Place); P.Joy=.5;
            if(L.phase==Lane::Ready) {
                if(L.pull<.04) Clip(EClip::Hop,Beat); else if(L.pull<.5) Clip(EClip::Balance,Beat*1.2); else { Clip(EClip::Peep,14.+10.*FMath::Sin(Clock*2.),.12); P.bLooks=false; }
                P.Pitch=-7.*L.pull; One.Tumble=0.; One.Step=0.;
            } else if(L.phase==Lane::Rolls || L.phase==Lane::Falls) {
                One.Step+=Dt*30.*FMath::Clamp(Fast/5.2,.6,2.6); P.bLooks=false; P.Joy=1.;
                One.Tumble=FMath::Max(0.,X-11.)/L.sim.ballR;
                if(One.Tumble<=0.) { Clip(EClip::Sprint,One.Step,.1); P.Pitch=-13.; P.Roll=8.*L.lean; } else { Clip(EClip::Fall,Beat,.22); P.Pitch=-13.-Degrees(One.Tumble); }
            } else if(L.phase==Lane::Shows) {
                const double Whole=FMath::CeilToDouble(One.Tumble/6.2831853-.15)*6.2831853, A=FMath::Lerp(One.Tumble,Whole,Soft(0.,.75,S)), Dizzy=Soft(.3,.8,S)*FMath::Exp(-.55*FMath::Max(0.,S-.8));
                P.Pitch=-Degrees(A)-13.*(1.-Soft(0.,.5,S)); P.Roll=13.*Dizzy*FMath::Sin(S*5.2); P.Yaw+=34.*Dizzy*FMath::Sin(S*3.9); P.Joy=1.;
                if(S<.4) Clip(EClip::Fall,Beat); else if(S<1.5) Clip(EClip::Balance,Beat*1.5,.25); else if(L.Clean()) Clip(EClip::Cheer,(S-1.5)*30.); else Clip(EClip::Laugh,FMath::Min(83.,(S-1.5)*30.));
            } else { One.Step+=Dt*30.*2.1*FMath::Clamp(FMath::Min(S*2.,(W::Lasts(L,true,Lane::Back)-S)*2.),.3,1.); Clip(EClip::Sprint,One.Step,.2); P.Pitch=-12.; One.Tumble=0.; P.bLooks=false; }
            break;
        }
        // At the sling: both hands on the bar, and backwards he goes, further and further. And then he lets go.
        const FVector Middle=[&] { const Perched B=G.Seat(W::Reus,0); return FVector(B.x,B.y,B.z+1.); }(); P.bLooks=true; P.Looks=Middle; P.Joy=.4;
        if(L.phase==Lane::Ready) {
            if(One.Pull<0.) One.Pull=L.pull; const double Went=Dt>0.?(L.pull-One.Pull)*4.2/Dt:0.; One.Pull=L.pull; One.Backs=Toward(One.Backs,Went,12.,Dt); One.Step-=(One.Backs/1.74)*18.*Dt; if(One.Step<0.) One.Step+=18.*64.;
            if(FMath::Abs(One.Backs)>.35) Clip(EClip::Run,One.Step,.14); else Clip(L.pull>.02?EClip::Balance:EClip::Idle,Beat,.2);
            P.Pitch=5.+24.*L.pull; if(L.pull>.72) P.Roll=1.6*FMath::Sin(Clock*46.)*(L.pull-.72)*3.5;
            const double Bar=-L.pull*4.2-.30-1.25; for(int e=0;e<2;e++) P.Take(e,F.In(Bar,e?.24:-.24,.95),FVector(0.,0.,-1.)+F.Ahead*.35,F.Ahead-Up*.25,.92,Soft(0.,.35,G.now-L.since));
            One.Shot=L.pull;
        } else if(const double Shot=G.now-L.thrown; L.phase<=Lane::Falls && Shot<1.15) {
            // On his bottom, and his feet in the air.
            const double Down=Soft(0.,.26,Shot)*(1.-Soft(.72,1.1,Shot)); Clip(Shot<.8?EClip::Chute:EClip::Land,Shot<.8?Beat*2.:(Shot-.8)*30.,.12); P.Pitch=26.*One.Shot*(1.-Soft(0.,.1,Shot))+72.*Down; P.At.Z+=.10*Down*FMath::Abs(FMath::Sin(Shot*9.)); P.Joy=1.;
        } else if(L.phase<=Lane::Falls && Shot<2.45) { One.Step+=Dt*30.*1.2; Clip(EClip::Run,One.Step); P.Pitch=-6.; }
        else if(L.phase==Lane::Rolls) Clip(EClip::Hop,Beat);
        else if(L.phase==Lane::Falls) { Clip(EClip::Hop,Beat*1.3); P.Joy=1.; }
        else if(L.phase==Lane::Shows) { P.Joy=1.; if(L.Clean()) Clip(EClip::Cheer,S*30.); else if(L.All()) Clip(EClip::Clap,Beat); else Clip(EClip::Laugh,FMath::Min(83.,S*30.)); }
        else if(S<2.) Clip(EClip::Come,FMath::Min(61.,S*30.)); else Clip(EClip::Hop,Beat);
        break; }
    case W::Wip: {
        const auto& B=G.board; const double S=G.now-B.t0, Turned=Place?34.:-34.; P.Yaw+=Turned; Look(P,Toy,Place); P.Joy=.6;
        const bool bUp=B.going && B.flyer==Place && S>=0. && S<W::Airtime(B.v);
        if(B.going && One.Jump!=B.n) { One.Jump=B.n; if(B.flyer!=Place && S>-.2) One.Lands=FMath::Max(0.,S); }      // the other one flies: so he has just come down
        One.Lands+=Dt;
        if(bUp) {
            const double V=B.v-W::WipG*S, Left=W::Airtime(B.v)-S; P.About=Belly*Tall; P.Joy=1.;
            if(S<.16) Clip(EClip::Jump,6.+S*30.,.05); else if(V>1.2) Clip(EClip::Chute,Beat*1.6,.14); else if(Left>.22) Clip(EClip::Air,Beat*1.7,.22); else Clip(EClip::Jump,2.,.12);
            if(const double Kind=Kid?FMath::RoundToDouble(Kid->a):0.; Kind>0.) {
                const double K=Soft(0.,1.,Kid->b), Many=FMath::Max(1.,FMath::FloorToDouble(Kid->c)); if(Kind<2.5) { P.Pitch=(Kind<1.5?-360.:360.)*K*Many; Clip(EClip::Dive,24.,.12); } else { P.Yaw+=(Kind<3.5?360.:-360.)*K*2.*Many; Clip(EClip::Cheer,10.,.1); }
            } else P.Roll=5.*FMath::Sin(S*7.);
        } else if(B.going && B.flyer!=Place && S<0.) { Clip(EClip::Jump,FMath::Clamp((.6+S)*30.,0.,9.),.08); }
        else if(One.Lands<.42) { Clip(EClip::Land,One.Lands*34.,.04); P.Joy=1.; }
        else if(B.going) Clip((B.n/2)%3==0?EClip::Clap:EClip::Hips,Beat,.2); else Clip(G.Both(W::Wip)?EClip::Balance:EClip::Hop,Beat,.2);
        break; }
    case W::Plons: {
        if(!Place) {
            const double S=G.Fell(); const bool bIn=S>=0. && S<W::FellLong; const FVector Rest=F.In(W::PlonsFar,0.); P.Joy=.7;
            if(!bIn || S>3.62) {
                P.bSits=true; P.At=Rest+Up*1.567; Look(P,Toy,Place); const bool bSquirts=Kid?Kid->holds:G.Who(W::Plons,0)==W::Town && FMath::Fmod(G.now,11.)<1.5;
                P.Arms=0.; const double Dare=FMath::Fmod(Clock*.23+Who*.37,1.); if(!bSquirts && G.now-G.tub.t0>1.2 && Dare<.3) Clip(EClip::Wave,Beat); else if(!bSquirts && Dare>.7) Clip(EClip::Laugh,(Dare-.7)*277.); else Clip(EClip::Ride,Beat);
                if(G.tub.t0+G.tub.flies>G.now && G.tub.t0<=G.now) { P.Arms=.8; Clip(EClip::Ride,Beat,.08); }                    // there comes one!
            } else if(S<1.12) { P.bSits=true; P.At=Rest+Up*FMath::Max(.16,1.567-8.2*S*S); P.Arms=1.; P.Joy=1.; Clip(EClip::Ride,Beat*1.6,.08); P.Pitch=10.*FMath::Sin(S*9.)*Soft(.3,.6,S); }
            else if(S<3.08) { P.At=Rest+Up*(1.12-.90*Tall+.03*FMath::Sin(S*6.)-.5*(1.-Soft(1.12,1.34,S))); Clip(EClip::Tread,Beat); Look(P,Toy,Place); P.Joy=1.; }
            else { const double K=(S-3.08)/.54; P.At=Rest+Up*(FMath::Lerp(1.12-.90*Tall,1.567-.25*Tall,Soft(0.,1.,K))+3.4*K*(1.-K)); Clip(K<.6?EClip::Air:EClip::Jump,K<.6?Beat:2.,.1); P.About=Belly*Tall; P.Yaw+=360.*Soft(0.,1.,K); P.Joy=1.; }
            break;
        }
        const double S=G.now-G.tub.t0; Look(P,Toy,Place); const bool bWet=G.tub.wet>.35;
        P.Yaw+=Kid?Degrees(Kid->a)*.7:0.;
        if(S>=0. && S<.62) { Clip(EClip::Toss,FMath::Min(29.,10.+S*31.),.05); P.Joy=.8; }
        else if(const double Since=G.Fell(); Since>=.15 && Since<2.7) { if(Since<1.4) Clip(EClip::Cheer,(Since-.15)*30.); else Clip(EClip::Laugh,FMath::Min(83.,(Since-1.4)*34.)); P.Joy=1.; }
        else if(bWet) { Clip(EClip::Wipe,FMath::Fmod(Clock*34.,58.)); P.Joy=.8; }
        else {
            Clip(EClip::Idle,Beat,.2); const FVector Hold=P.At+Fwd*.27*Tall+Up*(.80*Tall+.03*FMath::Sin(Clock*3.)); const double Firm=Soft(.6,.95,S<0.?1.:S);
            for(int e=0;e<2;e++) P.Take(e,Hold+Side*(e?.105:-.105),Side*(e?-1.:1.),Fwd*.8+Up*.55,.35,Firm);
        }
        break; }
    case W::Trek: {
        const auto& R=G.rope; const double S=G.now-R.since, Out=Place?1.:-1.; Look(P,Toy,Place);
        const bool bFirst=R.ends==2 || R.ends==Place;
        if(R.phase<=Rope::Pulls) {
            // Beside the rope, leaning right back; every tap is a heave with the whole body.
            const double Strains=R.phase==Rope::Pulls?FMath::Min(1.2,R.drive[Place]):.15; P.At-=Side*.17*Tall;
            const double Ready=R.phase==Rope::Waits?0.:1.; P.Pitch=Ready*(9.+17.*Strains+11.*One.Heave); P.At.Z-=0.; P.Joy=.35+.6*One.Heave;
            One.Step+=(R.phase==Rope::Pulls?R.v:0.)*-Out*Dt/.884*26.; if(One.Step<0.) One.Step+=26.*64.; if(FMath::Abs(R.v)>.5 && R.phase==Rope::Pulls) Clip(EClip::Walk,One.Step,.2); else Clip(Ready>.5?EClip::Land:EClip::Idle,Ready>.5?6.+3.*One.Heave:Beat,.18);
            if(Lift>.3) for(int e=0;e<2;e++) {
                const double Reach=(e?.20:.47)*Tall-.10*One.Heave-.05*Strains; const FVector Line=P.At+Side*.17*Tall; FVector Grip=Line+Fwd*Reach; Grip.Z=W::Ground+.16+(.86-.16)*Lift;
                P.Take(e,Grip-Side*(e?-.02:.02),Side*(e?-1.:1.),Fwd*.6-Up*.8,.95,Soft(.3,.9,Lift));
            }
        } else if(R.phase==Rope::Mud) {
            P.Joy=1.; const double Goes=R.ends==2?.9:bFirst?0.:1.15, Lies=Goes+(R.ends==2?.7:bFirst?.55:.8), Up1=Lies+(R.ends==2?1.1:bFirst?1.5:.9);
            const double Edge=P.At.Z;
            if(S<Goes) { if(R.ends==2) { Clip(EClip::Chute,Beat*2.); P.Pitch=74.*Soft(0.,.22,S)*(1.-Soft(.6,.9,S)); } else { Clip(S<.35?EClip::Chute:EClip::Laugh,S<.35?Beat*2.:(S-.35)*36.); P.Pitch=26.*(1.-Soft(0.,.5,S)); } }
            else if(S<Up1) {
                // On his belly, right into it.
                const double K=Soft(Goes,Lies-.08,S), Out1=Soft(Up1-.45,Up1,S); P.About=Belly*Tall; Clip(Out1>.35?EClip::Balance:EClip::Fall,Beat*(S<Lies?1.6:.5),.16);
                P.At.Z=FMath::Lerp(Edge,W::Ground-Belly*Tall+.17,Soft(.55,1.,K)*(1.-Out1))-.2*Out1*(1.-Out1); if(S>Lies) P.Yaw+=9.*FMath::Sin((S-Lies)*7.)*(1.-Out1);
            } else { P.At.Z=W::Ground-.20; if(Tips>.12) Clip(EClip::Chute,Beat*1.8); else if(FMath::Fmod(S+Place*.7,2.6)<1.5) Clip(EClip::Laugh,FMath::Fmod(S+Place*.7,2.6)*50.); else Clip(EClip::Hop,Beat); P.Roll=3.*FMath::Sin(S*5.); }
        } else { P.Joy=.8; if(S<1.45) Clip(EClip::Wipe,FMath::Min(63.,S*42.)); else if(S<2.6) { Clip(EClip::Hop,Beat*1.2); P.Yaw+=180.*Soft(1.45,1.6,S)*(1.-Soft(2.3,2.55,S)); } else Clip(EClip::Idle,Beat); }
        break; }
    case W::Baan: {
        const Lane& L=G.lanes[size_t(1+Place)]; const double S=G.now-L.since; P.bLooks=true; double Bx=0., By=0., Bz=0.; G.Ball(L,Bx,By,Bz); P.Looks=F.In(Bx,By,.1);
        if(L.phase==Lane::Ready) {
            P.Looks=F.In(9.,0.,.4); const double Pull=L.pull; Clip(EClip::Idle,Beat,.2); P.Pitch=-19.*Pull; const FVector At=Hand(P.At,Fwd,Side,Pull,Tall); const double Near=1.-Soft(.02,.25,Pull);
            P.Take(1,At-Fwd*.02*(1.-Near)+Side*.10*Near-Up*.09*(1.-Near),Fwd*(1.-Near)*.4+Up*(1.-Near)-Side*Near,Fwd*(.25+.55*Near)-Up*(1.-Near)+Up*.4*Near,.45,Soft(.0,.3,S)); if(Near>.02) P.Take(0,At-Side*.10,Side,Fwd*.8+Up*.4,.35,Near*Soft(.0,.3,S));
        } else if(L.phase==Lane::Rolls || L.phase==Lane::Falls) {
            // He bends along with the ball, as everybody does.
            const double Lean=L.phase==Lane::Rolls?L.lean:0.; P.Pitch=-20.*(1.-Soft(0.,.5,L.phase==Lane::Rolls?S:9.)); P.Roll=17.*Lean; P.Yaw+=10.*Lean; P.Joy=.6; if(L.phase==Lane::Rolls && S<.45) Clip(EClip::Toss,FMath::Min(24.,12.+S*30.),.06); else Clip(L.phase==Lane::Rolls?EClip::Balance:EClip::Hop,Beat,.2);
        } else if(L.phase==Lane::Shows) { P.Joy=1.; P.Looks=F.In(11.,0.,.3); if(L.Clean()) Clip(EClip::Cheer,S*30.); else if(Bits(L.All())>4) Clip(EClip::Clap,Beat); else Clip(EClip::Laugh,FMath::Min(83.,S*40.)); }
        else Clip(EClip::Idle,Beat,.25);
        break; }
    case W::Zwaai: {
        const auto& G1=G.swing; const double S=G.now-G1.t, A=G1.Angle(), High=FMath::Clamp(G1.Power()*.5,0.,1.); Look(P,Toy,Place);
        if(!Place && !G1.away) {
            // On it: he leans back when it goes forward, his legs swing along, and up there he shrieks with his arms in the air.
            P.bSits=true; P.Pitch=Degrees(A)+FMath::Clamp(G1.rw*4.,-12.,12.); P.Joy=.35+.65*High; const bool bLets=G1.wants>-1. && G.now-G1.wants<4.;
            P.Arms=bLets || (High>.86 && FMath::Abs(A)>1.7)?1.:0.; Clip(High>.6 && FMath::Fmod(Clock,5.)<2.4?EClip::Laugh:EClip::Ride,High>.6?FMath::Fmod(Clock,5.)*32.:Beat,.25); if(FMath::Abs(A)>1.5) P.bLooks=false;
        } else if(!Place) {
            double X=0.,Y=0.,Z=0.,K=0.; int Part=0; G.Flight(S,X,Y,Z,Part,K); const auto L=G.Leaps(); P.Joy=1.;
            if(Part==0) { P.About=Belly*Tall; const bool bOver=L.flies>1.9 || G1.leaps%3==0; P.Pitch=bOver?-360.*Soft(.15,.85,K):-14.*FMath::Sin(PI*K); if(S<.18) Clip(EClip::Jump,6.+S*30.,.05); else if(K<.55) Clip(EClip::Chute,Beat*1.7,.14); else Clip(EClip::Air,Beat*1.7,.2); P.bLooks=false; }
            else if(Part==1) { P.About=Belly*Tall; P.Pitch=360.*Soft(0.,.9,K); Clip(K<.6?EClip::Chute:EClip::Fall,Beat*2.,.12); P.bLooks=false; }
            else if(Part==2) {
                // Gone: only his legs stick out and kick. Then up he comes, with half the heap on his head.
                const double Dive=L.zone==0?0.:1., Up1=Soft(.36,.52,K); P.About=Belly*Tall; if(Dive>.5 && Up1<.5) { P.Pitch=-168.; P.At.Z=W::Ground+.10-.12*Up1; Clip(EClip::Tread,Beat*2.2,.10); P.bLooks=false; }
                else { P.At.Z=W::Ground+(Dive>.5?FMath::Lerp(-.35,.30,Up1):.05)+.5*Up1*(1.-Up1); P.Yaw+=180.*Soft(.4,.7,K); if(K<.55) Clip(EClip::Jump,4.,.1); else if(K<.8) Clip(EClip::Laugh,(K-.55)*W::LiesLong*36.); else Clip(EClip::Cheer,(K-.8)*W::LiesLong*30.); }
            } else { P.Yaw+=0.; const double Gone1=Soft(.0,.08,K)*(1.-Soft(.9,1.,K)); One.Step+=Dt*30.*1.35; Clip(Gone1>.4?EClip::Sprint:EClip::Hop,Gone1>.4?One.Step:Beat,.14); P.Pitch=-8.*Gone1; P.Joy=.8; }
        } else if(const double Fell=G.now-G1.swept; Fell>=0. && Fell<1.6) {
            // Pushed too soon: it is the swing that pushes him.
            const double Down=Soft(0.,.2,Fell)*(1.-Soft(1.1,1.55,Fell)); Clip(Fell<1.1?EClip::Chute:EClip::Land,Fell<1.1?Beat*2.:(Fell-1.1)*30.,.1); P.Pitch=70.*Down; P.At.Z+=.08*Down*FMath::Abs(FMath::Sin(Fell*10.)); P.Joy=.9;
        } else if(G1.away) {
            const double End=G.Ends(), Back=(S-(End-W::WalksLong))/W::WalksLong; const auto L=G.Leaps(); P.Joy=1.; const FVector He=[&] { double X=0.,Y=0.,Z=0.,K=0.; int Part=0; G.Flight(S,X,Y,Z,Part,K); return F.In(X,Y,Z+.8); }(); P.bLooks=true; P.Looks=He;
            const double There=FMath::Max(1.75,End-W::WalksLong-W::LiesLong+.12);      // he is at the hay when the other one comes down (RunsAlong)
            if(S<.25) Clip(EClip::Cheer,S*30.); else if(S<There) { One.Step+=Dt*30.*1.15*(There>2.2?1.35:1.); Clip(There>2.2?EClip::Sprint:EClip::Run,One.Step,.12); P.Pitch=-7.; } else if(Back>.02 && Back<.86) { One.Step+=Dt*30.*1.15; Clip(EClip::Run,One.Step,.14); P.Pitch=-7.; } else if(Back>=.86) Clip(EClip::Jump,6.);
            else { P.Yaw+=-Degrees(FMath::Atan2(3.05,1.9)); const double T1=S-There; if(L.zone==2 && T1<.7) Clip(EClip::Clap,Beat*1.3); else Clip(EClip::Laugh,FMath::Fmod(T1*36.,83.)); }
        } else {
            // Beside the seat: his hands wait for it, and when it comes he pushes with all he has.
            const double Since=G.now-G1.pushed; P.Yaw+=-14.; P.Joy=.4+.5*High;
            if(Since<.75) { Clip(EClip::Shove,10.+Soft(0.,.5,Since)*14.,.06); P.Pitch=-17.*Soft(0.,.14,Since)*(1.-Soft(.35,.75,Since)); }
            else { if(Since<2. && High>.7) Clip(EClip::Cheer,(Since-.75)*30.,.2); else Clip(One.Heave>.3?EClip::Hop:EClip::Balance,Beat,.2); const double Ripe=G.Ripe(); if(Ripe>=0. && Ripe<.7) { const double Firm=Soft(.7,.3,Ripe); const FVector Hold=P.At+Fwd*.40*Tall+Up*.86*Tall; for(int e=0;e<2;e++) P.Take(e,Hold+Side*(e?.17:-.17),Fwd,Up,.12,Firm); } }
        }
        break; }
    case W::Koe: Herd(G,One,Place,Tall,Dt,P); break;
    default: break;
    }
}

// ---------------------------------------------------------------- what moves
void FWeideShow::Lanes(AIslandPilot& Me,const W& G,double Dt)
{
    // The lamps of the galas are for the dark; by day the sun does not come under the roof, and the pins stood in the shade.
    bool bHall=G.me.on==W::Baan; for(const auto& M:G.mates) bHall|=M.on==W::Baan; const double Day=Me.Game.weather.Daylight(); bHall=bHall && Day>.04;
    for(int i=0;i<2;i++) {
        auto& Lamp=Roof[i];
        if(!Lamp && bHall) {
            auto* New=NewObject<UPointLightComponent>(&Me); New->SetMobility(EComponentMobility::Movable); New->SetIntensityUnits(ELightUnits::Candelas); New->SetAttenuationRadius(i?760.f:700.f); New->SetSourceRadius(30.f); New->SetSpecularScale(.3f);
            New->SetLightColor(FLinearColor(1.f,.90f,.76f)); New->SetCastShadows(false); New->SetWorldLocation(FStage(W::Stands(W::Baan,1)).In(i?3.6:9.7,-.95,i?2.55:2.35)*100.); New->RegisterComponent(); Lamp=TStrongObjectPtr<UPointLightComponent>(New);
        }
        if(Lamp) { Lamp->SetVisibility(bHall); if(bHall) Lamp->SetIntensity(float((i?9.:17.)*Day)); }
    }
    auto& T=Me.WeideParts; auto& R=Me.Effects.Random; const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    for(int l=0;l<3;l++) {
        const Lane& L=G.lanes[size_t(l)]; const bool bBig=!l; const W::Toy Toy=bBig?W::Reus:W::Baan; const FStage F(W::Stands(Toy,bBig?0:l)); const double High=L.sim.high, S=G.now-L.since, Scale=High/3.;
        auto& Row=T.Pins[l]; if(Row.Num()<pins::Alley::Count) continue;
        int Side=0; const int Dodger=W::Dodger(L,bBig,Side); const double Hop=G.Dodges(L);
        for(int i=0;i<pins::Alley::Count;i++) {
            auto* One=Row[i]; if(!One) continue; const auto Home=L.sim.Home(i); const bool bUp=L.up>>i&1u, bDown=L.down>>i&1u;
            const FTransform Stands1(F.Turn(),F.In(Home.x,Home.y)*100.,FVector(Scale)); FTransform At=Stands1; int Look=0; bool bThere=bUp;
            switch(L.phase) {
            case Lane::Ready: At.SetRotation(F.Turn(FRotator(1.2*FMath::Sin(Clock*2.1+i*1.9),0.,1.6*FMath::Sin(Clock*1.7+i*2.7)).Quaternion())); if(bBig && Danced>.01) { At.AddToTranslation(FVector(0.,0.,95.*Danced*FMath::Abs(FMath::Sin(Clock*5.2+i*.7)))); At.SetRotation(FRotator(0.,26.*Danced*FMath::Sin(Clock*5.2+i*.7),0.).Quaternion()*At.GetRotation()); } break;
            case Lane::Rolls: {
                // They see it coming, and shiver; the cheeky one steps aside with a hop.
                const double Near=bBig?Soft(19.,7.,L.sim.run-L.sim.ball.at.x):Soft(5.,2.,L.sim.run-L.sim.ball.at.x); Look=Near>.12?1:0; const double Shiver=Near*(bBig?2.6:2.); FVector Foot=F.In(Home.x,Home.y);
                if(i==Dodger) { Look=0; Foot+=F.Way(0.,Side*1.12*High*Soft(0.,1.,Hop),.95*4.*Hop*(1.-Hop)); At=FTransform(F.Turn(FRotator(0.,0.,Side*14.*FMath::Sin(Hop*PI)).Quaternion()),Foot*100.,FVector(Scale)); }
                else At=FTransform(F.Turn(FRotator(Shiver*FMath::Sin(Clock*41.+i*2.),0.,Shiver*FMath::Sin(Clock*47.+i*3.1)).Quaternion()),Foot*100.,FVector(Scale));
                break; }
            case Lane::Falls: case Lane::Shows: {
                const auto& B=L.sim.pin[size_t(i)]; const FQuat Q(B.q.x,B.q.y,B.q.z,B.q.w); const double Tilt=FMath::Acos(FMath::Clamp(Q.GetAxisZ().Z,-1.,1.)); const FVector Foot=FVector(B.at.x,B.at.y,B.at.z)-Q.RotateVector(FVector(0.,0.,.42*High));
                At=FTransform(F.Turn(Q.GetNormalized()),F.In(Foot.X,Foot.Y,Foot.Z)*100.,FVector(Scale)); Look=Tilt>.45?2:bDown?1:L.phase==Lane::Shows?0:1;
                // It laughs at them all, wobbles, and falls over by itself.
                if(i==Dodger && L.phase==Lane::Shows && Tilt<.45) { const double K=FMath::Clamp((S-.55)/.75,0.,1.), Lean=K<=0.?7.*FMath::Sin(S*16.)*Soft(0.,.5,S):90.*K*K; At=FTransform(F.Turn(FRotator(0.,0.,-Side*Lean).Quaternion()),(F.In(Home.x,Home.y+Side*1.12*High)+FVector(0.,0.,.20*High*K*Scale))*100.,FVector(Scale)); Look=K>.4?2:0; }
                break; }
            case Lane::Back: {
                // One after the other they jump up again; what gets a second ball waits, and who lay down goes away behind the curtain.
                const double K=FMath::Clamp((S-.2-.13*i)/.5,0.,1.); const FTransform& Was=bPins?Pins[l][i]:Stands1; bThere=true;
                const bool bLay=Was.GetRotation().GetAxisZ().Z<.9 || FVector::Dist(Was.GetLocation(),Stands1.GetLocation())>20.*Scale;
                const FTransform To=bUp?Stands1:FTransform(F.Turn(),F.In(L.sim.End()+.55*High,Home.y*.8)*100.,FVector(Scale));
                if(bUp && !bLay) At=Stands1; else { At.Blend(Was,To,float(Soft(0.,1.,K))); At.SetScale3D(FVector(Scale)); At.AddToTranslation(FVector(0.,0.,100.*High*.55*4.*K*(1.-K))); if(!bUp && K>=1.) bThere=false; }
                Look=K>.35?0:2; if(bUp && bBig && K>0. && K<1. && K+Dt/.5>=1.) { Me.Sounds.PlayAt(ESound::blok_hout,.22,At.GetLocation()*.01,Me.ViewYaw,20.,.7+.06*i); }
                break; }
            }
            if(L.phase!=Lane::Back) Pins[l][i]=At;
            Shows(One,bThere); if(!bThere) continue;
            One->SetWorldTransform(At);
            if(bBig && Face[i]!=Look && T.Faces[Look]) { Face[i]=Look; One->SetStaticMesh(T.Faces[Look].Get()); }
        }
        if(bBig) {
            const Perched In=G.Seat(W::Reus,0); const FVector C(In.x,In.y,In.z+.82); const double X=F.Along(C), Y=F.Aside(C), Rad=L.sim.ballR;
            Set(T.Ball,C,F.Turn(FQuat(FVector(1.,0.,0.),-Y/Rad)*FQuat(FVector(0.,1.,0.),X/Rad)));
            // The sling: it goes along with the ball, and shoots through when he lets go.
            const double Pull=L.phase==Lane::Ready?L.pull:0., Shot=FMath::Clamp((L.speed-9.5)/7.5,0.,1.); double Hx=-.30-Pull*4.2;
            if(L.phase==Lane::Rolls) Hx=-.30+(-Shot*4.2*FMath::Cos(FMath::Min(S*24.,1.5708))+(S>.065?1.15*Shot*FMath::Exp(-3.2*(S-.065))*FMath::Sin((S-.065)*27.):0.));
            Set(T.Handle,F.In(Hx,0.,.95),F.Turn(FRotator(L.phase==Lane::Rolls?9.*FMath::Exp(-3.*S)*FMath::Sin(S*19.):0.,0.,0.).Quaternion()));
            for(int e=0;e<2;e++) if(T.Rubber[e]) { const double Way=e?1.:-1.; const FVector A=F.In(.64,Way*2.86,1.8), B=F.In(Hx-.25,Way*1.15,.95), D=B-A; T.Rubber[e]->SetWorldTransform(FTransform(D.ToOrientationQuat(),A*100.,FVector(D.Size(),1.-.35*Pull,1.-.35*Pull))); }
            if(T.BallWall>=0 && T.BallWall<int(Me.Game.walls.size())) Me.Game.walls[size_t(T.BallWall)].top=W::Ground+(L.phase==Lane::Ready && Pull<.02?2.1:-3.);
            // The pins are solid while they stand there; they do not come up again under somebody's feet.
            if(T.PinWalls>=0 && T.PinWalls+pins::Alley::Count<=int(Me.Game.walls.size())) { const struct Pose& He=Me.Game.Player(); const double Off=Me.Game.active==Foot?.95:3.6;
                for(int i=0;i<pins::Alley::Count;i++) { Block& Wall=Me.Game.walls[size_t(T.PinWalls+i)]; const bool bFree=Wall.top>W::Ground || FMath::Square(He.x-Wall.x)+FMath::Square(He.y-Wall.y)>Off*Off; Wall.top=W::Ground+((L.phase==Lane::Ready || L.phase==Lane::Rolls) && L.up>>i&1u && bFree?2.75:-3.); } }
        } else if(auto* Small=T.Small[l-1]) {
            struct { double x,y,z; } B{}; G.Ball(L,B.x,B.y,B.z); const FVector Fwd=F.Ahead, Right=F.Right; FVector At; FQuat Q=F.Turn(FQuat(FVector(0.,1.,0.),B.x/L.sim.ballR)); const Perched In=G.Seat(W::Baan,l-1); const int Who=G.Who(W::Baan,l-1); const double Tall=Who==W::Self?Me.HeroTall:1.;
            const FVector Held=Hand(FVector(In.x,In.y,In.z),Fwd,Right,L.phase==Lane::Ready?L.pull:0.,Tall), Rest=F.In(-.8,l==1?-.84:1.06,.60);
            if(L.phase==Lane::Ready) { At=Who==W::Nobody?Rest:FMath::Lerp(Rest,Held,Soft(0.,.35,S)); Q=F.Turn(); }
            else if(L.phase==Lane::Rolls && S<.16) At=FMath::Lerp(F.In(-.35,L.y+.12,.32),F.In(B.x,B.y,B.z),S/.16);
            else if(L.phase==Lane::Back || (L.phase==Lane::Shows && S>.7)) { const double K=L.phase==Lane::Back?Soft(0.,1.25,S):0., Gy=l==1?-.95:.95; At=F.In(FMath::Lerp(L.sim.run+.6,-.8,K),Gy*(l==1?1.:1.),.16+.44*Soft(.93,1.,K)); Q=F.Turn(FQuat(FVector(0.,1.,0.),At.X*-9.)); }
            else At=F.In(B.x,B.y,B.z);
            Set(Small,At,Q);
        }
    }
    bPins=true; (void)Any;
}

void FWeideShow::Things(AIslandPilot& Me,const W& G,double Dt)
{
    auto& T=Me.WeideParts; const FVector Up(0.,0.,1.);
    // ---- The board.
    if(T.Board) { const FStage F(W::Stands(W::Wip)); double Tilt=G.Tilt(); if(!G.board.going) { static double Rests=-1.; Rests=Toward(Rests,Tilt,5.,Dt); Tilt=Rests; } Set(T.Board,F.In(0.,0.,.5*(W::WipLow+W::WipHigh)-.145),F.Turn(FRotator(-Tilt*10.9,0.,0.).Quaternion())); }
    // ---- The tub: the target that dances aside, the plank that falls away, the ball that comes, the hat on his head.
    const FStage F(W::Stands(W::Plons)); const auto& B=G.tub; const double Fell=G.Fell(), S=G.now-B.t0; double Dy=0., Dz=0.; G.Disc(G.now,Dy,Dz);
    const bool bIn=Fell>=0. && Fell<W::FellLong; const double Tip=bIn?Soft(0.,.07,Fell)*(1.-Soft(.35,.9,Fell)):0.;
    if(bIn && Fell<.9) G.Disc(B.fell,Dy,Dz);
    Set(T.Disc,F.In(W::PlonsFar-.2,Dy,Dz),F.Turn(FRotator(62.*Tip,0.,0.).Quaternion()));
    Set(T.Plank,F.In(W::PlonsFar+.72,0.,1.505),F.Turn(FRotator((bIn?84.*Soft(0.,.10,Fell)*(1.-Soft(3.05,3.35,Fell)):0.)+(!bIn?1.2*FMath::Sin(Clock*2.3):0.),0.,0.).Quaternion()));
    { const double Calm=bIn?FMath::Exp(-.9*FMath::Max(0.,Fell-.4)):0.; Set(T.Water,F.In(W::PlonsFar,0.,1.12+.012*FMath::Sin(Clock*2.4)+(Fell>.4?.11*Calm*FMath::Sin((Fell-.4)*13.):0.)),F.Turn(FRotator(3.*Calm*FMath::Sin(Fell*9.),0.,3.*Calm*FMath::Cos(Fell*8.)).Quaternion())); }
    const int Thrower=G.Who(W::Plons,1), Sitter=G.Who(W::Plons,0);
    if(T.Thrown) {
        const Perched Q=G.Seat(W::Plons,1); const FVector Foot(Q.x,Q.y,Q.z); const double Tall=Thrower==W::Self?Me.HeroTall:1.; const auto* Who=Opposite(W::Plons,1); const FVector Face1=Who?Who->Was.TransformVectorNoScale(FVector(0.,1.,0.)):F.Ahead;
        const FVector Held=Foot+Face1.GetSafeNormal2D()*.27*Tall+Up*(.80*Tall+.03*FMath::Sin(Clock*3.)); FVector At=Held; bool bThere=Thrower!=W::Nobody;
        const FVector From=Foot+F.Ahead*.30+Up*1.02*Tall, To=F.In(W::PlonsFar-.32,B.py,B.pz);
        if(S>=0. && S<B.flies) { const double K=S/B.flies; At=FMath::Lerp(From,To,K)+Up*1.1*4.*K*(1.-K); bThere=true; }
        else if(S>=B.flies && S<B.flies+1.6) {
            // Off the target, off his head, or off the nose of the cow.
            const double After=S-B.flies; const bool bHead=!B.hits && FMath::Abs(B.py)<.36 && B.pz>1.5 && B.pz<2.95 && Sitter!=W::Nobody, bWall=!B.hits && !bHead;
            const double Goes=(W::PlonsFar+2.5-(W::PlonsFar-.32))/13.; const FVector Speed=(To-From)*(1./FMath::Max(.1,B.flies));
            FVector Off=To; double Age=After; if(bWall) { const double K=FMath::Min(After,Goes); Off=To+Speed*K-Up*4.4*K; Age=FMath::Max(0.,After-Goes); }
            At=Off+(F.Way(bHead?-1.6:-2.4,(B.n%2?1.:-1.)*(bHead?.9:1.3))+Up*(bHead?4.6:2.6))*Age-Up*4.9*Age*Age; const double Floor=W::Ground+.11; if(At.Z<Floor) At.Z=Floor+FMath::Abs(FMath::Sin(Age*8.))*.25*FMath::Exp(-Age*2.); bThere=Age<1.05;
        }
        Shows(T.Thrown,bThere); if(bThere) Set(T.Thrown,At,F.Turn(FRotator(-S*700.,0.,0.).Quaternion()));
    }
    // The water pistol, in the hand of whoever sits there.
    if(T.Squirt) {
        const W::Kid* K=G.Of(Sitter); const auto* Who=Opposite(W::Plons,0); const bool bUse=Who && (Fell<0. || Fell>W::FellLong), bSquirts=bUse && (K?K->holds:Sitter==W::Town && FMath::Fmod(G.now,11.)<1.5); Shows(T.Squirt,bUse);
        if(bUse) {
            const double A=K?K->a:FMath::Fmod(G.now,22.)<11.?.03:.35, E=K?K->b:0.; const FVector At=Who->Was.TransformPosition(FVector(-17.,33.,68.))*.01, Way=F.Way(-FMath::Cos(A),-FMath::Sin(A),.16+FMath::Tan(FMath::Clamp(E,-.4,.5))).GetSafeNormal(); Set(T.Squirt,At,Way.ToOrientationQuat());
            if(bSquirts && Dt>0.) for(int i=0;i<3;i++) { auto& R=Me.Effects.Random; Me.Effects.Emit(At+Way*(.36+.09*i),Way*(10.5+R.FRandRange(-.4f,.4f))+FVector(R.FRandRange(-.15f,.15f),R.FRandRange(-.15f,.15f),R.FRandRange(-.1f,.2f)),FLinearColor(.75f,.93f,1.f,.95f),i?EIslandMask::Drop:EIslandMask::Spray,.85,.035,.03,5.5,0.); }
        }
    }
    // ---- The swing, and the cushion that gives way under him.
    {
        const auto& Q=G.swing; const FStage Z(W::Stands(W::Zwaai)); if(T.Swing) Set(T.Swing,Z.In(0.,0.,W::ZwaaiTop),Z.Turn(FRotator(Degrees(Q.Angle()),0.,0.).Quaternion()));
        if(T.Cushion) { const auto L=G.Leaps(); const double S1=G.now-Q.t-L.flies, Flat=Q.away && L.zone==2 && S1>0. && S1<4.?.62*FMath::Exp(-3.2*S1)*FMath::Cos(S1*11.):0., Flaps=Q.away && L.zone==2 && S1>0. && S1<.9?.10*FMath::Sin(S1*95.)*(1.-S1/.9):0.; T.Cushion->SetWorldTransform(FTransform(Z.Turn(),Z.In(12.6,0.)*100.,FVector(1.+.28*Flat+Flaps*.4,1.+.28*Flat+Flaps,1.-Flat))); }
    }
    // What he brings up out of the water; and what they have on their heads when they come out of the mud.
    const auto Head=[](const FWho& Who) { return FTransform(FRotator(0.,90.,0.),FVector(0.,1.5,119.))*Who.Was; };
    const auto Sits=[&](int Hat,FTransform At,double Size) { if(!T.Hats.IsValidIndex(Hat) || !T.Hats[Hat]) return; const bool bOn=Size>.02; Shows(T.Hats[Hat],bOn); if(bOn) { At.SetScale3D(At.GetScale3D()*Size); T.Hats[Hat]->SetWorldTransform(At); } };
    const auto Wears=[&](int Hat,const FWho* Who,double Size) { if(Who) Sits(Hat,Head(*Who),Size); else Sits(Hat,FTransform::Identity,0.); };
    const double Worn=bIn?Soft(1.05,1.15,Fell)*(1.-Soft(3.3,3.6,Fell)):0.; double Hay=0.;
    { const auto& Q=G.swing; const auto L=G.Leaps(); const double From=L.flies+(L.zone==2?W::Bounce:0.)+W::LiesLong*.40, S1=G.now-Q.t; const bool bOn=Q.away && L.zone>0; Hay=bOn?Soft(From,From+.12,S1)*(1.-Soft(From+2.6,From+2.9,S1)):0.; }
    // The board: whoever comes down from high up has something on his head that was up there, a hen, a crab, a bucket. As soon as he lands it hops
    // after the other one, and so on, head to head; after seven jumps it has had enough and leaves, and the next time it is something else.
    // All of it follows from the count of the jumps, so both see the same.
    int Up1=-1;
    {
        const auto& B=G.board; const FWho *Flies=Opposite(W::Wip,B.flyer), *Lands=Opposite(W::Wip,1-B.flyer); const double S1=G.now-B.t0;
        if(B.going && B.n>=4 && Flies && Lands && S1>=0.) {
            static constexpr int Pool[]={10,6,3,0,2,5,1,4}; const int Turn=(B.n+4)/8-1, Of=(B.n+4)%8;
            for(int i=0;i<3;i++) { Up1=Pool[(Turn+i)%8]; if(!(Worn>.02 && Up1==G.Hat()) && !(Hay>.02 && Up1==9+G.swing.leaps%2)) break; }
            const double Top=B.v/W::WipG, Over=FMath::Min(.80,Top*.8); FTransform At=Head(*Flies); double Size=1.;
            if(!Of) Size=Soft(Top-.10,Top+.10,S1);
            else {
                if(S1<Over) { const FTransform Old=Head(*Lands); const double K=Soft(0.,1.,S1/Over); At.Blend(Old,At,float(K)); At.SetRotation(FRotator(0.,720.*K,0.).Quaternion()*At.GetRotation()); At.AddToTranslation(FVector(0.,0.,70.*4.*K*(1.-K))); }
                if(const double Off=S1-Top; Of==7 && Off>0.) { At.AddToTranslation(FVector(60.*Off,40.*Off,260.*Off+420.*Off*Off)); At.SetRotation(FRotator(0.,900.*Off,0.).Quaternion()*At.GetRotation()); Size=1.-Soft(.75,1.15,Off); }
            }
            Sits(Up1,At,Size);
            if(Up1!=Was1 || (B.n!=Hop1 && Of)) { Was1=Up1; Hop1=B.n; if(Dt>0. && Of) Cluck=Up1==10?2:1; }
        }
    }
    for(int i=0;i<7;i++) if(i!=Up1) Wears(i,i==G.Hat()?Opposite(W::Plons,0):nullptr,Worn);
    for(int i=0;i<2;i++) if(9+i!=Up1) Wears(9+i,i==G.swing.leaps%2?Opposite(W::Zwaai,0):nullptr,Hay);
    const double Mud=G.now-G.rope.since; for(int p=0;p<2;p++) { const bool bFirst=G.rope.ends==2 || G.rope.ends==p; const double From=G.rope.ends==2?1.6:bFirst?.55:1.95, On=G.rope.phase==Rope::Mud?Soft(From,From+.15,Mud):G.rope.phase==Rope::Washes?1.-Soft(.7,1.1,Mud):0.; Wears(7+p,Opposite(W::Trek,p),On); }
}

void FWeideShow::Ropes(AIslandPilot& Me,const W& G,double Dt)
{
    auto& T=Me.WeideParts; const FStage F(W::Stands(W::Trek)); const auto& R=G.rope; const double S=G.now-R.since; const bool bAny=G.Who(W::Trek,0)!=W::Nobody || G.Who(W::Trek,1)!=W::Nobody, bMud=R.phase==Rope::Mud, bSnaps=bMud && R.ends==2;
    Lift=Toward(Lift,bAny && (R.phase<Rope::Mud || (bMud && !bSnaps && S<.5))?1.:0.,bMud?9.:5.,Dt);
    for(int s=0;s<2;s++) for(int i=0;i<W::HelpMost;i++) { const bool bIn=R.help[s]>i && R.phase!=Rope::Washes; Help[s][i]=FMath::Clamp(Help[s][i]+(bIn?Dt/.7:-Dt/.9),0.,1.); }
    Tips=bMud?Soft(3.05,3.35,S)*(1.-Soft(4.6,5.1,S)):0.;
    for(int k=0;k<2;k++) if(T.Pails[k]) Set(T.Pails[k],F.In(k?1.35:-1.35,0.,3.5),F.Turn(FQuat(FVector(0.,1.,0.),FMath::DegreesToRadians((k?-1.:1.)*(128.*Tips+2.*FMath::Sin(Clock*1.9+k*2.))))));
    const double High=.16+.70*Lift, Apart=bSnaps?1.1*Soft(0.,.25,S):0., Force=R.phase==Rope::Pulls?FMath::Min(1.,.5*(R.drive[0]+R.drive[1])):0.;
    const auto Line=[&](double X) { const double Falls=bSnaps?1.-Soft(0.,.4,S):1.; return .16+(High-.16)*Falls*(1.-.05*(1.-FMath::Min(1.,FMath::Abs(X)/3.)))+.022*Force*FMath::Sin(Clock*23.+X*2.4)*FMath::Exp(-FMath::Abs(X)*.2); };
    if(T.Knot) Set(T.Knot,F.In(R.at-(bSnaps?Apart:0.),0.,Line(0.)),F.Turn(FRotator(0.,0.,9.*FMath::Sin(Clock*3.1)).Quaternion()));
    if(T.Rope) {
        constexpr int Many=40; TArray<FTransform,TInlineAllocator<Many>> Now; const double Slides=R.at;
        for(int i=0;i<Many;i++) { const double Of=(i-(Many-1)*.5)*.30, X=Of+Slides+(Of<0.?-Apart:Apart), Z=Line(X), Z1=Line(X+.05); Now.Add(FTransform(F.Turn(FRotator(Degrees(FMath::Atan2(Z1-Z,.05)),0.,0.).Quaternion()),F.In(X,0.,Z)*100.)); }
        if(T.Rope->GetInstanceCount()!=Many) { T.Rope->ClearInstances(); T.Rope->AddInstances(TArray<FTransform>(Now),false,true); } else T.Rope->BatchUpdateInstancesTransforms(0,TArray<FTransform>(Now),true,true,true);
    }
}

// A child of the town on the place that is free: it has a body of its own for as long as it plays along.
void FWeideShow::Extras(AIslandPilot& Me,const W& G,double Dt)
{
    int Used=0; const auto* M=Me.Samen.Get();
    for(int t=1;t<W::Toys && Used<2;t++) for(int p=0;p<2 && Used<2;p++) {
        if(G.Who(W::Toy(t),p)!=W::Town) continue;
        // One of the eight cards of bones that no friend needs.
        int Slot=-1; for(int i=7,n=0;i>=0 && Slot<0;i--) if((!M || (i!=M->Link.slot && !M->Buddies[i].bHere && M->Buddies[i].Size<=0.)) && n++==Used) Slot=i;
        if(Slot<0) return;
        auto& Body=Bodies[Used]; if(Dressed[Used]!=t) { Me.SamenDress(Body,Town[t]); Dressed[Used]=t; }
        auto& One=Folk[Extra+t]; FPose P; Pose(G,Extra+t,t,p,.97,Dt,P); FTransform Want=PlaceOf(P,.97); FTransform Came(Want); Came.AddToTranslation(FVector(FMath::Sin(t*2.)*260.,-240.,0.)); const FTransform At=Hops(One,t,p,Want,Dt,&Came);
        AIslandPilot::FMateDoes Does; Does.Clip=int(P.Clip); Does.Frame=P.Frame; Does.Fade=P.Fade; Does.bGround=false; Does.Tall=.97; Does.Joy=P.Joy; Does.Arms=P.Arms; static const double Saddle[4]={}; if(P.bSits) Does.Saddle=Saddle; const FVector To=P.Looks*100.; if(P.bLooks) Does.Looks=&To; if(P.bGrips && One.In>=1.) Does.Grips=&P.Grips;
        Me.EnlivenMate(Slot,Body,Does,Dt,At); Me.Stand(Body,At,true); ++Used;
    }
    for(int i=Used;i<2;i++) if(Bodies[i].bSeen) Me.Stand(Bodies[i],Bodies[i].Was,false);
}

// ---------------------------------------------------------------- what it sounds like, and what flies about
// The gate: every toy he played gives a ball, which drops on to the arch. With all seven there is a party: fireworks, paper, and the giant pins dance.
void FWeideShow::Gate(AIslandPilot& Me,const W& G,double Dt)
{
    const SpelLampen& Balls=Me.Game.spel.Play().gate; const struct Pose& At1=Me.Game.Player(); const double Off=FMath::Sqrt(FMath::Square(At1.x-at::KX(-712.))+FMath::Square(At1.y-at::KY(100.))), Loud=1.-Soft(70.,130.,Off); Hangs=Balls.on;
    // A new ball: it is heard when it lands on the arch, each a note higher than the one before.
    if(Lit!=Balls.lit) { Rings=Lit>=0 && Balls.since<1.?.42:0.; Lit=Balls.lit; }
    if(Rings>0. && Dt>0. && (Rings-=Dt)<=0. && Loud>.02) { static const double Notes[]={1.,1.,1.122,1.26,1.335,1.498,1.682,2.}; Me.Sounds.Play(ESound::ding,.55*Loud,0.,.8*Notes[FMath::Clamp(Balls.Many(),0,7)]); Me.Sounds.Play(ESound::pop,.3*Loud,0.,1.1); }
    const FStage F(W::Frame{at::KX(-690.6),at::KY(62.05),UE_DOUBLE_PI}); const double Late=Balls.feast; const bool bNow=Balls.Feasts() && Late>=0.;
    for(int t=1;t<W::Toys;t++) {
        auto& One=Hung[t]; const bool bHas=Balls.Has(t);
        if(!One) {
            if(!bHas) continue;
            static const TCHAR* Names1[]={TEXT("/Game/Spel/SM_SpelSmallBallA.SM_SpelSmallBallA"),TEXT("/Game/Spel/SM_SpelSmallBallB.SM_SpelSmallBallB"),TEXT("/Game/Spel/SM_SpelSmallBallC.SM_SpelSmallBallC")};
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,Names1[t%3]); if(!Mesh) continue;
            auto* New=NewObject<UStaticMeshComponent>(&Me); New->SetMobility(EComponentMobility::Movable); New->SetCollisionEnabled(ECollisionEnabled::NoCollision); New->SetStaticMesh(Mesh); New->SetCullDistance(16000.f); New->RegisterComponent(); One=TStrongObjectPtr<UStaticMeshComponent>(New);
        }
        Shows(One.Get(),bHas); if(!bHas) continue;
        const double A=UE_DOUBLE_PI*t/double(W::Toys), Fresh=t==Balls.last?Balls.since:9., K=FMath::Clamp(Fresh/.9,0.,1.), Falls=4.*FMath::Abs(FMath::Cos(K*K*7.854))*(1.-K)*(1.-K), Hops=bNow?.5*FMath::Abs(FMath::Sin(Clock*5.2-t*.45)):0., Size=.30/.108;      // the small ball of the hall is 10.8 cm
        One->SetWorldTransform(FTransform(F.Turn(FRotator(0.,Clock*40.+t*50.,0.).Quaternion()),F.In(0.,-3.35*FMath::Cos(A),4.17+1.40*FMath::Sin(A)+.34+.29+Falls+Hops)*100.,FVector(Size*Soft(0.,.12,Fresh))));
    }
    Danced=bNow?Soft(0.,.6,Late)*(1.-Soft(SpelLampen::Party-1.2,SpelLampen::Party-.2,Late)):0.;
    if(bNow && !bParty) {
        const struct Pose& He=Me.Game.Player(); Me.StartShow(vuur::Stage::Party,FVector(at::KX(-729.),at::KY(104.),W::Ground+.4),FVector2D(He.x,He.y),true,false);
        if(Loud>.02) { Me.Sounds.Play(ESound::fanfare_hero,.5*Loud); Me.Sounds.Play(ESound::applause_short,.5*Loud); Me.Sounds.Play(ESound::kids_yay,.55*Loud); Me.Lore.Confetti=FMath::Max(Me.Lore.Confetti,3.); Me.Lore.Cheered++; } Bang=.4;
    }
    bParty=bNow;
    if(bNow && Loud>.02 && Dt>0. && (Bang-=Dt)<=0.) {
        Bang=.62; auto& R=Me.Effects.Random; const struct Pose& He=Me.Game.Player(); const double A=R.FRandRange(0.f,6.283f), Far=R.FRandRange(5.f,11.f);
        Me.Toon(R.FRand()<.6f?EToon::Confetti:EToon::Glitter,FVector(He.x+Far*FMath::Cos(A),He.y+Far*FMath::Sin(A),W::Ground+R.FRandRange(2.5f,5.f)),1.5); Me.Sounds.Play(ESound::pop,.16,R.FRandRange(-.6f,.6f),R.FRandRange(.8f,1.3f));
    }
}

void FWeideShow::Hears(AIslandPilot& Me,const W& G,double Dt)
{
    using S=ESound; using Mask=EIslandMask; auto& Q=Me.Sounds; auto& R=Me.Effects.Random; const FVector Up(0.,0.,1.); const struct Pose& He=Me.Game.Player(); const FVector Ear(He.x,He.y,He.z+1.);
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    // What he does himself is in the middle and loud; what happens over there comes from over there.
    const auto Play=[&](S Own,S Else,double Gain,const FVector& At,bool bHis,double Rate=1.) { const S What=Q.Or(Own,Else); if(bHis) Q.Play(What,Gain,0.,Rate); else if(FVector::Dist(At,Ear)<90.) Q.PlayAt(What,Gain,At,Me.ViewYaw,14.,Rate); };
    const auto Emit=[&](const FVector& P,const FVector& V,FLinearColor C,Mask M,double Life,double Big,double Grows,double Falls,double Spin=0.) { Me.Effects.Emit(P,V,C,M,Life,Big,Grows,Falls,Spin); };
    const auto Kids=[&](double Gain,const FVector& At,bool bHis,double Rate=1.) { Play(S::kids_yay,S::kids_yay,Gain,At,bHis,Rate); };
    auto& H=Heard; const bool bFirst=!bKnown; bKnown=true; H.Knock-=Dt; H.Spray-=Dt;
    if(!bFirst && G.gotIn!=H.In) { Q.Play(S::boing,.22,0.,1.3); } H.In=G.gotIn;
    if(!bFirst && G.swaps!=H.Swaps && G.me.on!=W::None) Q.Play(S::whoosh,.25,0.,1.3); H.Swaps=G.swaps;

    // ---- The lanes.
    for(int l=0;l<3;l++) {
        const Lane& L=G.lanes[size_t(l)]; const bool bBig=!l, bHis=bBig?G.me.on==W::Reus:G.me.on==W::Baan && G.Place(G.me)==l-1; const FStage F(W::Stands(bBig?W::Reus:W::Baan,bBig?0:l)); const FVector Ball=F.In(L.sim.ball.at.x,L.sim.ball.at.y,L.sim.ball.at.z), Row=F.In(L.sim.run+1.3*L.sim.high,0.,.3*L.sim.high); const double Since=G.now-L.since;
        if(L.phase==Lane::Ready && bBig && L.pull>.03 && L.pull<1.) { if(bHis) Q.Hold(Q.Or(S::spel_elastiek,S::gate_creak),.30+.25*L.pull,.75+.7*L.pull); }
        if(L.phase==Lane::Rolls) {
            const double Pace=L.sim.ball.v.x; if(bHis || FVector::Dist(Ball,Ear)<35.) Q.Hold(Q.Or(S::spel_rol,S::road_roll),(bHis?.5:.25)*FMath::Min(1.,Pace/9.),bBig?.62+.03*Pace:1.25);
            if(bBig && Dt>0. && L.sim.ball.at.x>0. && R.FRand()<Dt*40.) Emit(Ball+F.Way(-.6,Any(-.5,.5),-.95),F.Way(-Any(.5,2.),Any(-.6,.6),Any(.3,1.2)),FLinearColor(1.f,.93f,.78f,.42f),Mask::Dust,Any(.5,.9),.22,.6,.4);
        }
        if(L.phase!=H.Phase[l] && H.Phase[l]>=0) switch(L.phase) {
        case Lane::Rolls:
            if(bBig) { Play(S::spel_twang,S::boost_whoosh,.62,F.In(0.,0.,1.),bHis); if(bHis) { Q.Play(S::kids_scream,.36,.2,1.06); Shake=.35; } else Kids(.3,Ball,false); for(int i=0;i<14;i++) Emit(F.In(-.6-L.speed*.12,Any(-.8,.8),.2),F.Way(-Any(.5,3.),Any(-2.,2.),Any(.4,2.)),FLinearColor(.95f,.87f,.7f,.5f),Mask::Dust,Any(.5,1.),.25,.7,.6); }
            else Play(S::spel_rol,S::landing_thud,.30,Ball,bHis,1.3);
            break;
        case Lane::Falls:
            Play(bBig?S::spel_reuskegel:S::spel_kegels,bBig?S::ton:S::blok_hout,bBig?.85:.6,Row,bHis,bBig?.8:1.); if(bBig) { Shake=1.; Me.Toon(EToon::Stofring,F.In(L.sim.run-.6,L.sim.ball.at.y,.2),2.2); Me.Toon(EToon::Vonken,F.In(L.sim.run,L.sim.ball.at.y,1.6),1.8); if(bHis) Q.Play(S::boom_near,.16,0.,1.4); }
            break;
        case Lane::Shows: {
            const int Down=Bits(L.down); if(L.Clean()) { Play(S::applause_short,S::applause_short,bBig?.55:.4,Row,bHis); Kids(.55,Row,bHis); if(bHis) { Q.Play(S::fanfare_hero,.34); if(bBig) Me.Lore.Confetti=FMath::Max(Me.Lore.Confetti,2.2); Me.Lore.Cheered++; } Me.Toon(EToon::Confetti,Row+Up*(bBig?3.:1.2),bBig?2.4:1.); }
            else if(Down>4) Kids(.4,Row,bHis); else { Play(S::samen_giechel,S::kids_yay,.35,Row,bHis,1.05); }
            break; }
        case Lane::Back: Play(S::whoosh,S::whoosh,bBig?.3:.12,Row,bHis,bBig?.8:1.4); if(bBig) Play(S::boing,S::boing,.3,Row,bHis,.7); break;
        default: if(bBig) { Play(S::ding,S::ding,.35,F.In(0.,0.,1.),bHis,1.2); } break;
        }
        H.Phase[l]=L.phase;
        // Every pin that knocks against another one.
        if(L.sim.knocks!=H.Knocks[l]) { if(L.phase==Lane::Falls && H.Knock<=0.) { H.Knock=.045; const double Loud=FMath::Clamp(L.sim.loud/(bBig?9.:4.),.06,1.); Play(bBig?S::blok_groot:S::spel_kegel_tik,bBig?S::ton:S::blok_klik,(bBig?.5:.35)*Loud,Row,bHis,(bBig?.72:1.)+Any(-.08,.12)); if(bBig && Loud>.3) for(int i=0;i<4;i++) Emit(F.In(L.sim.where.x,L.sim.where.y,L.sim.where.z),FVector(Any(-3.,3.),Any(-3.,3.),Any(1.,5.)),i%2?FLinearColor(1.f,.86f,.25f):FLinearColor(1.f,1.f,1.f),Mask::Core,Any(.3,.6),.07,0.,7.); } H.Knocks[l]=L.sim.knocks; }
        // The one who shot sits down hard.
        if(bBig && L.phase==Lane::Rolls && Since<.4 && Since+Dt>=.26 && Since<.26+Dt*1.5) { const Perched P=G.Seat(W::Reus,1); const FVector At(P.x,P.y,P.z+.1); Play(S::landing_thud,S::landing_thud,.35,At,bHis,1.2); for(int i=0;i<10;i++) Emit(At,FVector(Any(-1.8,1.8),Any(-1.8,1.8),Any(.3,1.2)),FLinearColor(.93f,.86f,.7f,.5f),Mask::Dust,.7,.2,.6,.5); }
    }
    // ---- The board.
    {
        const auto& B=G.board; const bool bHis=G.me.on==W::Wip; const FStage F(W::Stands(W::Wip)); const double Side=B.flyer?W::WipArm:-W::WipArm, Hard=FMath::Clamp((B.v-5.)/7.,0.,1.);
        if(Cluck) { Play(Cluck==2?S::dorp_kip:S::poof_new,Cluck==2?S::dorp_kip:S::poof_new,Cluck==2?.5:.22,F.In(Side,0.,2.5),bHis,Cluck==2?1.15:1.5); Cluck=0; }
        if(B.n!=H.Board && G.now>=B.t0) {
            if(H.Board>=0 && B.going) {
                const FVector Down=F.In(-Side,0.,W::WipLow), Goes=F.In(Side,0.,.5); Play(S::spel_wip,S::landing_thud,.42+.3*Hard,Down,bHis,1.12-.25*Hard); Play(S::boing,S::boing,.20+.32*Hard,Goes,bHis,1.35-.5*Hard);
                if(G.Big(G.Who(W::Wip,1-B.flyer)) && !G.Big(G.Who(W::Wip,B.flyer))) { Play(S::landing_thud,S::landing_thud,.42,Down,bHis,.72); Play(S::kids_yay,S::kids_yay,.42,Goes,bHis,1.22); Me.Toon(EToon::Stofring,Down,1.3); if(bHis) Shake=FMath::Max(Shake,.75); }      // there comes father
                if(bHis || FVector::Dist(Down,Ear)<30.) { if(Hard>.72) { Play(S::boost_whoosh,S::whoosh,.34,Goes,bHis,1.2); Kids(.42,Goes,bHis,1.+.05*(B.n%4)); } Shake=FMath::Max(Shake,bHis?.12+.35*Hard:0.); }
                for(int i=0;i<int(6+16*Hard);i++) { const double A=Any(0.,6.283); Emit(Down,FVector(FMath::Cos(A)*Any(.6,2.6),FMath::Sin(A)*Any(.6,2.6),Any(.1,.9)),FLinearColor(.95f,.80f,.52f,.55f),Mask::Dust,Any(.5,.9),.16,.5,.6); if(Hard>.45 && i%2) Emit(Goes,FVector(FMath::Cos(A)*Any(.4,1.6),FMath::Sin(A)*Any(.4,1.6),Any(2.,7.)),FLinearColor::MakeFromHSV8(uint8(R.RandRange(0,255)),170,255),Mask::Core,Any(.5,.9),.075,0.,7.); }
                if(B.good!=H.Good && bHis) { Q.Play(S::ding,.28,0.,1.1+.1*FMath::Min(6,B.good%7)); } 
            }
            H.Good=B.good; H.Board=B.n;
        }
        if(bHis) { const bool bTurns=G.me.a>.5; if(bTurns && !H.bTrick) { Q.Play(S::whoosh,.34,0.,1.25); } H.bTrick=bTurns; }
    }
    // ---- The tub.
    {
        const auto& B=G.tub; const bool bHis=G.me.on==W::Plons; const FStage F(W::Stands(W::Plons)); const double After=G.now-B.t0-B.flies, Fell=G.Fell(); const FVector Seat=F.In(W::PlonsFar,0.,1.5);
        if(B.n!=H.Throw) { if(H.Throw>=0) { Play(S::whoosh,S::whoosh,.22,F.In(0.,0.,1.),bHis,1.5); H.bMissed=B.hits; } else H.bMissed=true; H.Throw=B.n; }
        if(!H.bMissed && After>=0.) {
            H.bMissed=true; const FVector At=F.In(W::PlonsFar-.3,B.py,B.pz); const bool bHead=FMath::Abs(B.py)<.36 && B.pz>1.5 && B.pz<2.95; Play(S::spel_mis,bHead?S::boing:S::pop,.40,At,bHis,bHead?1.3:.8);
            // Which of the painted heads has it: a cow, a duck, or the clown.
            const FVector2D Hit((B.py-.5)*1.24+.5,B.pz); if(!bHead) { if(FVector2D::Distance(Hit,FVector2D(-2.7,2.5))<1.15) Play(S::spoor_koe,S::boing,.42,At,bHis); else if(FVector2D::Distance(Hit,FVector2D(3.05,1.2))<1.1) Play(S::duck_quack,S::boing,.45,At,bHis); else if(FVector2D::Distance(Hit,FVector2D(3.05,3.))<1.1) Play(S::horn_small,S::boing,.4,At,bHis); }
            else Play(S::samen_giechel,S::kids_yay,.4,At,bHis,1.1); for(int i=0;i<7;i++) Emit(At,FVector(Any(-2.,2.),Any(-2.,2.),Any(.5,3.)),FLinearColor(1.f,.9f,.35f),Mask::Core,.45,.07,0.,5.);
        }
        if(B.fell!=H.Fell) { H.Fell=B.fell; H.bSplash=H.bUp=Fell>1.; if(Fell<1. && Fell>=0.) { Play(S::spel_raak,S::ding,.62,F.In(W::PlonsFar-.2,B.py,B.pz),bHis); Play(S::kids_scream,S::kids_yay,.34,Seat,bHis,1.08); Me.Toon(EToon::Vonken,F.In(W::PlonsFar-.35,B.py,B.pz),.8); } }
        if(!H.bSplash && Fell>.36) {
            H.bSplash=true; const FVector At=F.In(W::PlonsFar,0.,1.2); Play(S::splash_big,S::splash_big,.75,At,bHis); if(bHis) Shake=.5; Me.Toon(EToon::Plons,At,.62);
            for(int i=0;i<46;i++) { const double A=Any(0.,6.283), Out=Any(.4,3.2); Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*.7,FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Any(3.,7.5)),FLinearColor(.72f,.93f,1.f,.95f),i%3?Mask::Drop:Mask::Splash,Any(.7,1.3),i%3?.06:.30,i%3?.0:.5,8.5); }
        }
        if(Fell>.5 && Fell<1.2 && Dt>0. && R.FRand()<Dt*34.) Emit(F.In(W::PlonsFar+Any(-1.,.2),Any(-.6,.6),Any(.3,.9)),FVector(0.,0.,Any(.5,1.1)),FLinearColor(.9f,.98f,1.f,.8f),Mask::Halo,.7,Any(.03,.08),.02,0.);
        if(!H.bUp && Fell>1.15) { H.bUp=true; Play(S::surface_up,S::splash_small,.5,Seat,bHis); Kids(.5,Seat,bHis); if(bHis) Q.Play(S::samen_giechel,.35,.2); }
        // He blows a fountain, straight at whoever threw.
        if(Fell>1.7 && Fell<2.5 && Dt>0.) if(const auto* Who=Opposite(W::Plons,0)) { const FVector Mouth=Who->Was.TransformPosition(FVector(0.,20.,94.))*.01, Way=F.Way(-1.,0.,.75); for(int i=0;i<2;i++) Emit(Mouth,Way*(4.2+Any(-.3,.3))+FVector(Any(-.12,.12),Any(-.12,.12),0.),FLinearColor(.75f,.93f,1.f,.95f),Mask::Drop,.9,.04,.02,8.); if(H.Spray<=0.) { H.Spray=1.5; Play(S::spel_spuit,S::splash_small,.35,Mouth,bHis,1.3); } }
        const W::Kid* K=G.Of(G.Who(W::Plons,0)); if(K && K->holds && (bHis || FVector::Dist(Seat,Ear)<25.)) Q.Hold(Q.Or(S::spel_spuit,S::water_hose),.34,1.1);
    }
    // ---- The swing.
    {
        const auto& P=G.swing; const bool bHis=G.me.on==W::Zwaai; const FStage F(W::Stands(W::Zwaai)); const double Since=G.now-P.t, High=FMath::Clamp(P.Power()*.5,0.,1.), A=P.Angle(); const FVector Seat=F.In(W::ZwaaiArm*FMath::Sin(A),0.,W::ZwaaiTop-W::ZwaaiArm*FMath::Cos(A));
        if(P.n!=H.Swing) {
            if(H.Swing>=0 && Since<1.) switch(P.kind) {
            case 1: Play(S::whoosh,S::whoosh,.30+.25*High,Seat,bHis,.95+.25*High); Play(S::kleren,S::landing_thud,.18,Seat,bHis,1.1); if(High>.45) Kids(.30+.2*High,Seat,bHis,1.02+.05*(P.n%4)); for(int i=0;i<9;i++) Emit(F.In(-1.9,.9,.1),F.Way(-Any(.4,2.),Any(-.8,.8),Any(.2,1.)),FLinearColor(.95f,.87f,.7f,.5f),Mask::Dust,.6,.16,.5,.5); break;
            case 2: Play(S::boing,S::boing,.45,Seat,bHis,.8); Play(S::landing_thud,S::landing_thud,.40,Seat,bHis,1.2); Play(S::samen_giechel,S::kids_yay,.35,Seat,bHis,1.1); if(bHis) Shake=FMath::Max(Shake,.3); Me.Toon(EToon::Vonken,F.In(-2.2,1.1,1.),.8); break;
            case 3: Play(S::boing,S::boing,.5,Seat,bHis,1.25); Play(S::kids_scream,S::kids_yay,.42,Seat,bHis,1.08); Play(S::whoosh,S::whoosh,.4,Seat,bHis,1.2); H.bLands=H.bAgain=false; break;
            default: break;
            }
            H.Swing=P.n;
        }
        // It sings as it goes past below, louder and higher the faster it is; and over the top the bells ring.
        if(H.Past<0. && A>=0. && A<1. && !P.away && P.rw*W::ZwaaiArm>2.5) Play(S::whoosh,S::whoosh,FMath::Min(.5,.07*P.rw*W::ZwaaiArm),Seat,bHis,.7+.12*FMath::Abs(P.rw)); if(FMath::Abs(A)<1.5) H.Past=A;
        if(P.loops!=H.Loops) { if(P.loops>H.Loops && !P.away) { const int Nth=P.loops-P.sat; Play(S::fair_bell,S::ding,.6,F.In(0.,0.,5.),bHis,1.+.12*FMath::Min(5,Nth)); Kids(.55,Seat,bHis,1.1); Me.Toon(EToon::Vonken,F.In(0.,0.,W::ZwaaiTop+W::ZwaaiArm),1.6); if(Nth==1) { Play(S::applause_short,S::applause_short,.45,Seat,bHis); if(bHis) Me.Lore.Confetti=FMath::Max(Me.Lore.Confetti,1.6); } } H.Loops=P.loops; }
        const auto L=G.Leaps();
        if(P.away && !H.bLands && Since>=L.flies) {
            H.bLands=true; const FVector At=F.In(L.x1,0.,L.z1);
            if(L.zone==2) { Play(S::spel_scheet,S::horn_truck,.85,At,bHis,.62); Kids(.5,At,bHis,1.12); if(bHis) Shake=.5; for(int i=0;i<22;i++) Emit(F.In(12.6+Any(-.2,.2),1.9,.4),F.Way(Any(-1.,1.),Any(2.5,7.),Any(-.1,.9)),i%3?FLinearColor(.80f,1.f,.62f,.5f):FLinearColor(1.f,.75f,.9f,.6f),Mask::Dust,Any(.5,1.1),.2,.7,-.2); }
            else H.bAgain=true;
            if(L.zone!=2) { Play(S::spel_hooi,S::kleren,.6,At,bHis,L.zone?.9:1.2); if(bHis) Shake=.25; }
        }
        if(P.away && L.zone==2 && !H.bAgain && Since>=L.flies+W::Bounce) { H.bAgain=true; Play(S::spel_hooi,S::kleren,.6,F.In(16.2,0.,.6),bHis,.9); }
        // Hay in the air, where he goes in and where he comes up.
        { const double In=L.flies+(L.zone==2?W::Bounce:0.), Up1=In+W::LiesLong*.40, X1=L.zone==2?16.2:L.x1; for(const double When:{In,Up1}) if(P.away && Dt>0. && Since>=When && Since-Dt<When) for(int i=0;i<(When==In?60:34);i++) { const double B=Any(0.,6.283), Out=Any(.4,2.8); Emit(F.In(X1,0.,.5),FVector(FMath::Cos(B)*Out,FMath::Sin(B)*Out,Any(1.5,5.5)),FLinearColor::MakeFromHSV8(uint8(R.RandRange(26,34)),uint8(R.RandRange(120,190)),245),Mask::Paper,Any(.9,1.7),Any(.05,.10),0.,4.6,Any(-9.,9.)); }
          if(P.away && Since>=Up1 && Since-Dt<Up1 && Dt>0.) { Play(P.leaps%2?S::duck_quack:S::samen_giechel,S::kids_yay,.4,F.In(X1,0.,1.),bHis,P.leaps%2?1.5:1.1); Kids(.4,F.In(X1,0.,1.),bHis); } }
    }
    // ---- Two in one cow.
    {
        const auto& P=G.cow; const bool bHis=G.me.on==W::Koe; const FStage F(W::Stands(W::Koe)); const double Since=G.now-P.since; const FVector Front=F.In(P.x[0],0.,.8), Rear=F.In(P.x[1],0.,.6), Wool=F.In(P.sheep,-2.6,.7); const double Long=P.x[0]-P.x[1]-W::CowLong;
        const auto Straw=[&](const FVector& At,int Many,double Wide) { for(int i=0;i<Many;i++) { const double A=Any(0.,6.283), Out=Any(.3,Wide); Emit(At,FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Any(1.2,1.6+1.5*Wide)),FLinearColor::MakeFromHSV8(uint8(R.RandRange(26,34)),uint8(R.RandRange(120,190)),245),Mask::Paper,Any(.8,1.6),Any(.04,.09),0.,4.6,Any(-9.,9.)); } };
        if(int(P.phase)!=H.Cow) {
            if(H.Cow>=0) {
                if(P.phase==W::Cow::Runs) { Play(S::fair_bell,S::ding,.55,Front,bHis,1.3); Play(S::cow_moo,S::cow_moo,.45,Front,bHis,1.12); Play(S::sheep_baa,S::sheep_baa,.35,Wool,bHis,1.05); }
                if(P.phase==W::Cow::Falls) { Play(S::kids_scream,S::kids_yay,.45,Front,bHis,1.05); Play(S::spel_twang,S::boing,.5,Rear,bHis,.9); if(bHis) Me.Lore.Confetti=FMath::Max(Me.Lore.Confetti,1.4); for(bool& b:H.bLand) b=false; }
            }
            H.Cow=P.phase; if(P.phase==W::Cow::Counts) for(bool& b:H.bBeat) b=false; for(int p=0;p<2;p++) H.bHop[p]=H.bWet[p]=false;
        }
        if(P.phase==W::Cow::Counts) for(int i=0;i<3;i++) if(!H.bBeat[i] && Since>=.25+i*.65) { H.bBeat[i]=true; Play(S::start_lamp,S::ding,.34,Front,bHis,1.+.12*i); }
        // Every step; and when they step at the same moment, a bell that goes up and up.
        if(bHis && G.me.taps!=H.Taps[0] && P.phase==W::Cow::Runs) Q.Play(S::landing_thud,.13,0.,Any(1.5,1.9)); H.Taps[0]=G.me.taps;
        if(P.inStep!=H.Step) { if(P.inStep>H.Step && bHis) { Q.Play(S::ding,.22,0.,1.+.08*FMath::Min(9,P.inStep%10)); for(int i=0;i<4;i++) Emit((Front+Rear)*.5+Up*.7,FVector(Any(-1.,1.),Any(-1.,1.),Any(1.,2.6)),FLinearColor(1.f,.9f,.35f),Mask::Core,.5,.06,0.,4.); } H.Step=P.inStep; }
        // The rubber: it creaks the longer it gets, and when they bump into each other it squeaks.
        if(P.phase==W::Cow::Runs && Long>.45 && bHis) Q.Hold(Q.Or(S::spel_elastiek,S::gate_creak),.10+.22*FMath::Min(1.2,Long),.8+.55*Long);
        if(P.stretches!=H.Stretch) { if(P.stretches>H.Stretch) { Play(S::boing,S::boing,.30,Rear,bHis,.62); Kids(.25,Rear,bHis,1.15); } H.Stretch=P.stretches; }
        if(P.bumps!=H.Bumps) { if(P.bumps>H.Bumps) { Play(S::pop,S::pop,.40,(Front+Rear)*.5,bHis,.7); Play(S::samen_giechel,S::kids_yay,.34,Front,bHis,1.1); if(bHis) Shake=FMath::Max(Shake,.22); for(int i=0;i<9;i++) { const double A=Any(0.,6.283); Emit((Front+Rear)*.5,FVector(FMath::Cos(A)*1.4,FMath::Sin(A)*1.4,Any(.2,1.)),FLinearColor(1.f,1.f,1.f,.5f),Mask::Dust,.5,.12,.5,.4); } } H.Bumps=P.bumps; }
        // In front it moos. And at the back comes something else out.
        for(int p=0;p<2;p++) if(P.calls[p]!=H.Calls[p]) {
            if(H.Calls[p]>=0 && P.calls[p]>H.Calls[p]) {
                if(!p) { Play(P.calls[0]%4==3?S::spoor_koe:S::cow_moo,S::cow_moo,.62,Front,bHis,Any(.86,1.22)); if(P.calls[0]%3==2) Play(S::sheep_baa,S::sheep_baa,.4,Wool,bHis,.9); }
                else { Play(S::spel_scheet,S::horn_truck,.60,Rear,bHis,Any(.8,1.35)); Play(S::samen_giechel,S::kids_yay,.35,Front,bHis,1.15); const FVector Way=F.Way(-1.,0.); for(int i=0;i<16;i++) Emit(Rear+Way*.45,Way*Any(1.2,3.4)+FVector(Any(-.5,.5),Any(-.5,.5),Any(-.1,.7)),i%3?FLinearColor(.80f,1.f,.62f,.5f):FLinearColor(.95f,.9f,.55f,.5f),Mask::Dust,Any(.5,1.),.14,.6,-.2); }
            }
            H.Calls[p]=P.calls[p];
        }
        // Over the bales and through the puddle, each half for itself.
        for(int p=0;p<2 && P.phase==W::Cow::Runs;p++) {
            const bool bHop=W::Hops(P.x[p])>.05, bWet=FMath::Abs(P.x[p]-W::PuddleX)<1.; const FVector At=F.In(P.x[p],0.,.2); if(bHop!=H.bHop[p]) { if(bHop) { Play(S::whoosh,S::whoosh,.16,At,bHis,p?1.3:1.5); Straw(At+Up*.3,10,1.); } else { Play(S::spel_hooi,S::kleren,.26,At,bHis,1.3); if(bHis) Shake=FMath::Max(Shake,.16); Straw(At,8,1.2); } }
            if(bWet && P.v[p]>.4 && (!H.bWet[p] || (Dt>0. && R.FRand()<Dt*6.))) { Play(S::mud_splash,S::mud_splash,H.bWet[p]?.18:.42,At,bHis,Any(1.,1.35)); for(int i=0;i<(H.bWet[p]?8:24);i++) { const double A=Any(0.,6.283), Out=Any(.5,2.4); Emit(At,FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Any(1.5,4.2)),FLinearColor(.16f,.075f,.03f,1.f),i%3?Mask::Drop:Mask::Splash,.8,Any(.03,.08),.02,7.); } }
            H.bHop[p]=bHop; H.bWet[p]=bWet;
        }
        if(P.tumbles!=H.Tumbles) { if(P.tumbles>H.Tumbles) { Play(S::sheep_baa,S::sheep_baa,.5,Wool,bHis,1.35); Play(S::boing,S::boing,.35,Wool,bHis,1.1); Me.Toon(EToon::Vonken,Wool+Up*.8,.7); for(int i=0;i<14;i++) { const double A=Any(0.,6.283); Emit(Wool,FVector(FMath::Cos(A)*Any(.4,1.8),FMath::Sin(A)*Any(.4,1.8),Any(.6,2.2)),FLinearColor(1.f,.98f,.9f,.9f),Mask::Dust,Any(.8,1.4),.09,.15,1.4); } } H.Tumbles=P.tumbles; }
        H.Baa-=Dt; if(H.Baa<0.) { H.Baa=Any(4.,8.); if(P.phase==W::Cow::Runs) Play(S::sheep_baa,S::sheep_baa,.26,Wool,bHis,Any(.9,1.25)); }
        // Into the hay: the front, the back, the head on top of somebody, and the head has the last word.
        if(P.phase==W::Cow::Falls) {
            static const double When[4]={.60,.76,1.34,2.25}; const int Joke=G.turns[W::Koe]%3;
            for(int i=0;i<4;i++) if(!H.bLand[i] && Since>=When[i]) {
                H.bLand[i]=true; if(Since>When[i]+.6) continue; const FVector At=F.In(W::CowRun+(i==1?3.1:i==0?2.:2.6),i==0?-.45:.55,.5);
                if(i<2) { Play(S::spel_hooi,S::kleren,.65,At,bHis,i?.85:1.05); Play(S::landing_thud,S::landing_thud,.3,At,bHis,i?.9:1.2); Straw(At,46,2.6); Kids(.4,At,bHis,1.05+.1*i); if(bHis) Shake=.42; }
                else if(i==2) { Play(Joke<2?S::boing:S::spel_hooi,S::pop,.42,At+Up*.6,bHis,Joke<2?1.35:1.4); Play(S::samen_giechel,S::kids_yay,.42,At,bHis,1.1); if(Joke<2) Me.Toon(EToon::Vonken,At+Up*1.1,.8); }
                else { Play(Joke==1?S::spoor_koe:S::cow_moo,S::cow_moo,.66,At,bHis,Joke==2?.72:1.05); Play(S::sheep_baa,S::sheep_baa,.3,Wool,bHis); }
            }
        }
    }
    // ---- The rope.
    {
        const auto& P=G.rope; const bool bHis=G.me.on==W::Trek; const FStage F(W::Stands(W::Trek)); const double Since=G.now-P.since; const FVector Mid=F.In(0.,0.,.5);
        if(P.phase!=H.Rope) {
            if(P.phase==Rope::Counts) for(bool& b:H.bBeat) b=Since>1.;
            if(P.phase==Rope::Pulls && H.Rope==Rope::Counts) { Play(S::fair_bell,S::ding,.55,Mid,bHis,1.25); Kids(.35,Mid,bHis); }
            if(P.phase==Rope::Mud) { H.bMud[0]=H.bMud[1]=H.bPail=false; Play(P.ends==2?S::spel_twang:S::kids_scream,S::kids_yay,.45,Mid,bHis); }
            H.Rope=P.phase;
        }
        if(P.phase==Rope::Counts) for(int i=0;i<3;i++) if(!H.bBeat[i] && Since>=i*.7) { H.bBeat[i]=true; Play(S::start_lamp,S::ding,.34,Mid,bHis,1.); }
        if(P.phase==Rope::Pulls && bHis) { Q.Hold(Q.Or(S::spel_touw,S::gate_creak),.12+.16*FMath::Min(1.,P.drive[0]+P.drive[1]),.8+.12*FMath::Abs(P.at)); if(P.heaves!=H.Heaves) Q.Play(S::kleren,.16,0.,Any(.9,1.2)); if(Dt>0. && R.FRand()<Dt*14.) for(int s=-1;s<2;s+=2) Emit(F.In(s*(W::TrekEdge+.7)+P.at,Any(-.4,.1),.05),F.Way(-s*Any(.5,1.6),Any(-.4,.4),Any(.4,1.4)),FLinearColor(.45f,.62f,.25f,.9f),Mask::Leaf,.6,.06,0.,6.,Any(-6.,6.)); }
        H.Heaves=P.heaves;
        if(P.phase==Rope::Mud) {
            const double Lands[2]={P.ends==2?1.55:P.ends==0?.5:1.9,P.ends==2?1.55:P.ends==1?.5:1.9};
            for(int p=0;p<2;p++) if(!H.bMud[p] && Since>=Lands[p]) {
                H.bMud[p]=true; if(Since>Lands[p]+.6) continue; const FVector At=F.In((p?1.:-1.)*.9,0.,.1); Play(S::spel_modder,S::mud_splash,.8,At,bHis,p?.92:1.05); Kids(.5,At,bHis,1.05); if(bHis) Shake=.45;
                for(int i=0;i<40;i++) { const double A=Any(0.,6.283), Out=Any(.5,3.4); Emit(At,FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Any(1.5,6.)),i%4?FLinearColor(.16f,.075f,.03f,1.f):FLinearColor(.30f,.16f,.07f,1.f),i%3?Mask::Drop:Mask::Splash,Any(.6,1.2),i%3?Any(.05,.11):.24,i%3?0.:.4,9.); }
                if(bHis) Wet=1.;                               // a few drops on the glass
            }
            if(!H.bPail && Since>=3.15) { H.bPail=true; Play(S::spel_emmer,S::splash_big,.7,Mid,bHis); Kids(.45,Mid,bHis,1.1); }
            if(Since>3.15 && Since<4.3 && Dt>0.) for(int p=-1;p<2;p+=2) {
                for(const double Y:{-.16,.15}) Me.Effects.Ropes.Add({F.In(p*(1.35-.42),Y,3.25),F.Way(-p*.55,Y*.8,-.7),18.,.42});       // what pours out of the pail hangs together
                for(int i=0;i<3;i++) Emit(F.In(p*(1.35-.42),Any(-.3,.3),3.25),F.Way(-p*Any(.2,.9),Any(-.4,.4),-Any(.5,2.)),FLinearColor(.72f,.92f,1.f,.95f),Mask::Drop,.75,Any(.02,.055),0.,9.);
            }
        }
    }
}

// ---------------------------------------------------------------- his friends, himself and the picture
namespace
{
FWeideShow& Of(TSharedPtr<FWeideShow>& All) { if(!All) All=MakeShared<FWeideShow>(); return *All; }
}

// A friend on a toy of the meadow (SpelSits asks first here).
bool AIslandPilot::WeideSits(int Who,FPuppet& Body,double Grown,double Dt,FTransform& Place)
{
    if(Who<0 || Who>=W::Friends) return false;
    const W& G=Game.spel.Play().weide; const W::Kid& Kid=G.mates[size_t(Who)]; if(Kid.on==W::None || !WeideParts.Ball) return false;
    auto& Show=Of(Wei); auto& One=Show.Folk[Who]; FPose P; Show.Pose(G,Who,Kid.on,G.Place(Kid),Grown,Dt,P); const FTransform Came=Place;
    Place=Show.Hops(One,Kid.on,G.Place(Kid),PlaceOf(P,Grown),Dt,&Came);
    static const double Saddle[4]={}; const FVector To=P.Looks*100.; const bool bAloft=One.In<1.;
    FMateDoes Does; Does.Clip=int(bAloft?EClip::Air:P.Clip); Does.Frame=P.Frame; Does.Fade=P.Fade; Does.bGround=false; Does.Tall=Grown; Does.Arms=P.Arms; Does.Joy=FMath::Max(P.Joy,Kid.joy*.5);
    if(P.bSits && !bAloft) Does.Saddle=Saddle; if(P.bLooks) Does.Looks=&To; if(P.bGrips && !bAloft) Does.Grips=&P.Grips;
    EnlivenMate(Who,Body,Does,Dt,Place);
    return true;
}

// Himself: the same pose, with his own bones.
bool AIslandPilot::SeatAtWeide(double Dt)
{
    if(!Game.spel.busy || !WeideParts.Ball) return false;
    auto& Show=Of(Wei); auto& One=Show.Folk[FWeideShow::Him]; const W& G=Game.spel.Play().weide; if(G.me.on==W::None) return false;
    auto& C=Cast2; C.Time+=Dt; FPose P; Show.Pose(G,FWeideShow::Him,G.me.on,G.Place(G.me),HeroTall,Dt,P);
    // The first jump, on to it, is that of every other seat (HeroHops); from one place to the other he jumps as his friends do.
    const FTransform Place=HeroHops(Show.Hops(One,G.me.on,G.Place(G.me),PlaceOf(P,HeroTall),Dt),true,Dt); const bool bAloft=One.In<1. || HeroHopping(), bSits=P.bSits && !bAloft;
    Show.Holds=P.Grips; Show.Looks=P.Looks*100.; HeroLoose=!bSits; HeroGrips=P.bGrips && !bAloft?&Show.Holds:nullptr; HeroLooks=P.bLooks?&Show.Looks:nullptr; HeroJoy=FMath::Max(P.Joy,G.me.joy*.5); HeroArms=bSits?P.Arms:0.;
    const EClip Does=bAloft?EClip::Air:P.Clip;
    Perform(C.Hero,&IslandHero::Clips[int(Does)],P.Frame,Dt,P.Fade); Enliven(C.Hero,int(Does),P.Frame,-1.,Dt,C.Hero.bSeen?P.Fade:0.,Place,bSits); Stand(C.Hero,Place,true);
    HeroLoose=false; HeroGrips=nullptr; HeroLooks=nullptr; HeroJoy=0.; HeroArms=0.; C.bAway=true;
    return true;
}

// Whoever comes to help pulling: children of the fair, behind the one who is losing. Asked for by DrawGuests.
bool AIslandPilot::WeideGuest(int Nth,FTransform& At,float& RowA,float& RowB,float& Blend) const
{
    if(!Wei || Nth<0) return false;
    if(Nth>=2*W::HelpMost) return Nth<2*W::HelpMost+2 && Wei->Woolly(Game.spel.Play().weide,Nth-2*W::HelpMost,Game.time,At,RowA,RowB,Blend);
    const int s=Nth/W::HelpMost, i=Nth%W::HelpMost; const double K=Wei->Help[s][i]; if(K<=.01) return false;
    const auto& R=Game.spel.Play().weide.rope; const FStage F(W::Stands(W::Trek)); const double Out=s?1.:-1., Tug=.5+.5*FMath::Sin(Game.time*6.+i*1.3+s), Since=Game.spel.Play().weide.now-R.since; const bool bPulls=R.phase<=Rope::Pulls, bIn=K>=1.;
    // They come running from the side, take hold behind him, and cheer when it is over.
    const FVector Hold=F.In(Out*(W::TrekEdge+1.55+.92*i)+(bPulls?R.at:0.),bPulls?-.17:-.17,0.), From=Hold+F.Way(Out*3.5,4.6), Foot=FMath::Lerp(From,Hold,Soft(0.,1.,K));
    const double Yaw=(s?180.:0.)+(bIn?0.:(s?1.:-1.)*50.*(1.-Soft(.7,1.,K))); const EClip Does=!bIn?EClip::Run:bPulls?EClip::Shove:Since<.7?EClip::Jump:EClip::Cheer;
    const auto& Clip=IslandHero::Clips[int(Does)]; const double Frame=!bIn?FMath::Fmod(Game.time*34.,double(Clip.Frames)):Does==EClip::Shove?11.+7.*Tug:Does==EClip::Jump?FMath::Min(9.,Since*20.):FMath::Fmod(Game.time*30.+i*13.,double(Clip.Frames));
    At=FTransform(FQuat(FRotator(0.,-90.,0.)),FVector::ZeroVector,FVector(.86+.05*((i*3+s)%4)))*FTransform(FRotator(bIn && bPulls?14.+8.*Tug:0.,Yaw,0.),Foot*100.); RowA=RowB=float(Clip.First+Frame); Blend=0.f; return true;
}

// Once a picture, when everybody has his place.
void AIslandPilot::WeideShow(double Dt)
{
    if(!WeideParts.Ball) return;
    const W& G=Game.spel.Play().weide; const Pose& P=Game.Player(); const double Far=FMath::Sqrt(FMath::Square(P.x-at::KX(-712.))+FMath::Square(P.y-at::KY(100.))); const SpelLampen& Balls=Game.spel.Play().gate; bool bUse=G.me.on!=W::None || Balls.Feasts() || Balls.since<5. || (Wei && Wei->Hangs!=Balls.on); for(const auto& M:G.mates) bUse|=M.on!=W::None; for(const auto& L:G.lanes) bUse|=L.phase!=Lane::Ready; bUse|=G.rope.phase!=Rope::Waits || G.Fell()<6. || G.swing.away || G.swing.Power()>.01;
    if((!bUse && Wei && Wei->Seen<=0.) || (Far>320. && G.me.on==W::None && Wei)) return;                    // nobody there: it costs nothing
    auto& Show=Of(Wei); Show.Seen=bUse?4.5:Show.Seen-FMath::Max(Dt,.01); Show.Clock+=Dt; for(auto& One:Show.Folk) { One.Gone+=Dt; if(One.Gone>.5) { One.Toy=0; One.Place=-1; } }
    Show.Extras(*this,G,Dt); Show.Lanes(*this,G,Dt); Show.Things(*this,G,Dt); Show.Ropes(*this,G,Dt); Show.Cows(*this,G,Dt); Show.Hears(*this,G,Dt); Show.Gate(*this,G,Dt);
    // The funniest moment of the game goes into the album of the two, by itself: both of them are in his picture then. At most once in a minute and a half.
    Show.Snapped+=Dt; const int Pal=G.me.on==W::None?W::Nobody:G.Who(G.me.on,1-G.Place(G.me));
    if(Pal>=0 && Pal<W::Friends && Dt>0. && Show.Snapped>90.) {
        const auto& L=G.lanes[0]; const auto Past=[&](double Since,double When) { return Since>=When && Since<When+.4; }; bool bNow=false;
        switch(G.me.on) {
        case W::Reus: bNow=L.phase==Lane::Shows && Bits(L.down)>6 && Past(G.now-L.since,.9); break;
        case W::Plons: bNow=G.Place(G.me)==1 && Past(G.Fell(),1.5); break;
        case W::Trek: bNow=G.rope.phase==Rope::Mud && Past(G.now-G.rope.since,2.2); break;
        case W::Zwaai: { const auto Q=G.Leaps(); bNow=G.swing.away && Q.zone==2 && Past(G.now-G.swing.t,Q.flies+.12); break; }
        case W::Koe: bNow=G.cow.phase==W::Cow::Falls && Past(G.now-G.cow.since,2.5); break;
        default: break;
        }
        if(bNow) { Show.Snapped=0.; Sounds.Play(Sounds.Waves[int(ESound::camera_flash)].Num()?ESound::camera_flash:ESound::pop,.4); samenbrug::Snaps(*this,TEXT("speelwei"),Pal); }
    }
    // Whoever is squirted has drops on the glass.
    if(G.me.on==W::Plons && G.Place(G.me)==1) Show.Wet=FMath::Max(Show.Wet,G.tub.wet); Show.Wet=FMath::Max(0.,Show.Wet-Dt*.28);
}
void AIslandPilot::WeideSounds(double) {}

// He has just got off: the picture flows back to behind him.
bool AIslandPilot::WeideLeft() { if(!Wei || !Wei->View.bOn || Game.spel.busy) return false; Wei->View.bOn=false; return true; }

// The picture while he plays. Where it is best is said by the rules (Weide::Watch); here it goes there evenly, and his hand aims or looks about.
void AIslandPilot::WeideCamera(double Dt,const FTransform& Before,double Angle)
{
    W& G=Game.spel.Play().weide; auto& Show=Of(Wei); auto& V=Show.View; const int Toy=G.me.on, At=G.Place(G.me); if(Toy==W::None) return;
    const bool bFresh=!V.bOn;
    if(bFresh) { V.bOn=true; V.In=Dt>0.?0.:1.; V.From=Before.GetLocation(); V.FromTurn=Before.GetRotation(); V.FromFov=Angle; V.HandX=Chase.handX; V.HandY=Chase.handY; V.LookX=V.LookY=0.; V.Still=9.; }
    const double Mx=Chase.handX-V.HandX, My=Chase.handY-V.HandY; V.HandX=Chase.handX; V.HandY=Chase.handY; V.Still=Mx!=0. || My!=0.?0.:V.Still+Dt;
    const Lane* L=Toy==W::Reus || Toy==W::Baan?&G.lanes[size_t(W::LaneOf(W::Toy(Toy),At))]:nullptr; const double Fell=G.Fell();
    const bool bAims=(Toy==W::Plons && !(Fell>=0. && Fell<W::FellLong-.4)) || (L && L->phase==Lane::Ready && (Toy==W::Baan || At));
    if(bAims) { const double Most=L?(Toy==W::Reus?.10:.075):.42; G.aimX=FMath::Clamp(G.aimX+Mx*(L?.45:.8),-Most,Most); G.aimY=FMath::Clamp(G.aimY+My*.8,L?-.05:-.22,L?.08:.30); }
    else { V.LookX=FMath::Clamp(V.LookX+Mx,-1.2,1.2); V.LookY=FMath::Clamp(V.LookY+My,-.35,.5); if(V.Still>1.4) { const double K=1.-FMath::Exp(-Dt*1.8); V.LookX-=V.LookX*K; V.LookY-=V.LookY*K; } }
    if(bAims) { const double K=1.-FMath::Exp(-Dt*7.); V.LookX-=V.LookX*K; V.LookY-=V.LookY*K; }
    // The pad and the keys aim as well: at the tub there is nothing to steer.
    double Ex=0.,Ey=0.,Ez=0.,Yaw=0.,Pitch=0.,Fov=70.; G.Watch(0.,0.,0.,Ex,Ey,Ez,Yaw,Pitch,Fov); const FVector Eye(Ex,Ey,Ez);
    // Another view altogether, right round or far away: that is a cut and no swing of the lens. Otherwise it goes there evenly.
    const double Turn=FMath::Abs(FMath::FindDeltaAngleRadians(V.Yaw,Yaw)); const bool bNew=bFresh || V.Toy!=Toy; const bool bCut=!bNew && (Turn>1.5 || FVector::Dist(Eye,V.Eye)>15.); V.Toy=Toy; V.Place=At;
    if(bNew || bCut || Dt<=0.) { V.Eye=Eye; V.Yaw=Yaw; V.Pitch=Pitch; V.Fov=Fov; if(bCut) if(auto* PC=::Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
    else { const double K=1.-FMath::Exp(-Dt*(L && L->phase==Lane::Rolls?9.:5.)), Q=1.-FMath::Exp(-Dt*6.); V.Eye+=(Eye-V.Eye)*K; V.Yaw+=FMath::FindDeltaAngleRadians(V.Yaw,Yaw)*Q; V.Pitch+=(Pitch-V.Pitch)*Q; V.Fov+=(Fov-V.Fov)*(1.-FMath::Exp(-Dt*4.)); }
    const double HandX=V.LookX+(bAims?G.aimX*(L?1.:.55):0.), HandY=V.LookY+(bAims?G.aimY*(L?1.:.55):0.);
    // A bump that is felt: short, and small enough for a young stomach.
    Show.Shake=FMath::Max(0.,Show.Shake-Dt*2.6); const double Bump=Show.Shake*Show.Shake*.055; const FVector Trembles(0.,0.,Bump*FMath::Sin(Show.Clock*46.));
    V.In=FMath::Min(1.,V.In+Dt/1.05); const double K=V.In*V.In*V.In*(V.In*(V.In*6.-15.)+10.); const FQuat Way=FRotator(Degrees(V.Pitch+HandY),Degrees(V.Yaw+HandX),0.).Quaternion();
    Camera->SetWorldLocationAndRotation(FMath::Lerp(V.From,(V.Eye+Trembles)*100.,K),FQuat::Slerp(V.FromTurn,Way,K)); Camera->SetFieldOfView(float(FMath::Lerp(V.FromFov,HalfLens(*this,V.Fov),K))); Camera->PostProcessSettings.MotionBlurAmount=.14f;
    ViewYaw=V.Yaw+HandX; ViewPitch=FMath::Clamp(V.Pitch+HandY,-.5,.2);
    const Perched S=G.Seat(W::Toy(Toy),At); const bool bSits=(Toy==W::Plons || Toy==W::Zwaai) && !At; PerchCamera({300+Toy*2+At,{S.x,S.y,S.z+(bSits?0.:.52)},{S.fx,S.fy,0.},{0.,0.,1.},.62,0.,Toy==W::Reus && !At},0,Dt);
}

// ---------------------------------------------------------------- on the glass: one key, drawn as what it does
void FSketch::WeideGlas() const
{
    using D=Dash::Part; const Weide& G=Pawn->Game.spel.Play().weide; const int Toy=Pawn->Game.spel.busy?int(G.me.on):0, At=Toy?G.Place(G.me):0; const FString Space=Pad?TEXT("A"):TEXT("Spatie");
    const auto* Set=Pawn->Wei.Get(); if(!Set) return;
    const auto Ring=[&](double X,double Y,double Wide,double Part,FLinearColor C,double Alpha) { Arc(Dash::Ring,X,Y,Wide,-90.,270.,Faded(Ink(0x050f2c,.7f),Alpha),Faded(Ink(0x050f2c,.7f),Alpha)); if(Part>.01) Arc(Dash::Ring,X,Y,Wide,-90.,-90.+360.*FMath::Clamp(Part,0.,1.),Faded(Lemon,Alpha),Faded(C,Alpha)); };
    const auto Point=[&](const FVector& P,double& X,double& Y) { const FVector Eye=Pawn->Camera->GetComponentLocation(); if(FVector::DotProduct(P*100.-Eye,Pawn->Camera->GetForwardVector())<40.) return false; const FVector Flat=Canvas->Project(P*100.); X=Flat.X/S; Y=Flat.Y/S; return X>0. && Y>0. && X<W && Y<H; };
    // The big key at the bottom: how far it is pressed, how full it is.
    const auto Big=[&](double On,double Full,bool bDown,bool bCalls,FLinearColor C) { if(On<.02) return; const double Y=H-104.+110.*(1.-On), K=bCalls?1.+.05*Beat:1.; Ring(X0,Y,128.*K,Full,C,On); Coin(X0,Y,100.*K,bDown?C:Glass,On); Key(Space,X0,Y+(bDown?5.:bCalls?-3.-4.*FMath::Abs(Beat):0.),Pad?54.:34.,On); };
    const Lane* L=Toy==Weide::Reus || Toy==Weide::Baan?&G.lanes[size_t(Weide::LaneOf(Weide::Toy(Toy),At))]:nullptr;

    // ---- He is on foot, and his friend sits on something over there: his face hops above the free place, with an arrow down.
    if(const auto* M=Pawn->Samen.Get(); M && M->Link.In() && !Toy && Pawn->Game.active==Foot && !Pawn->Game.Hauled()) for(int i=0;i<Weide::Friends;i++) {
        const auto& One=G.mates[size_t(i)]; const bool bAsks=One.on!=Weide::None && M->Buddies[i].bHere && !G.Real(G.Who(One.on,1-G.Place(One))); const struct Pose& P=Pawn->Game.Player();
        const Perched Free=bAsks?G.Seat(One.on,1-G.Place(One)):Perched{}; const Weide::Frame Spot=bAsks?Weide::Spot(One.on,1-G.Place(One)):Weide::Frame{0.,0.,0.}; const bool bNear=bAsks && FMath::Square(Spot.x-P.x)+FMath::Square(Spot.y-P.y)<75.*75.;
        const FVector Over=bNear?FVector(Spot.x,Spot.y,FMath::Max(Weide::Ground+2.1,Free.z+1.7))*100.:FVector::ZeroVector, Eye=Pawn->Camera->GetComponentLocation(); const bool bAhead=bNear && FVector::DotProduct(Over-Eye,Pawn->Camera->GetForwardVector())>50.;
        const double In=glass::Slide(glass::Id(895,i),bAhead?1.:0.,9.,0.); if(In<.03 || !bAhead) continue;
        const FVector Flat=Canvas->Project(Over); const double Hop=10.*FMath::Abs(FMath::Sin(Now*4.4)), X=FMath::Clamp(double(Flat.X/S),80.,W-80.), Y=FMath::Clamp(double(Flat.Y/S),190.,H-190.)-26.-Hop;
        Stamp(Dash::Glow,X,Y-30.,190.*In,190.*In,Faded(Lemon,.5*In)); Stamp(Dash::Nav,X,Y,58.*In,62.*In,Faded(White,In),180.); Stamp(Dash::Nav,X,Y-1.,44.*In,48.*In,Faded(Lemon,In),180.); Kid(M->Buddies[i].Face,i,X,Y-52.,66.*In,In);
    }

    // ---- The seven balls of the gate: a row of pictures when he gets a new one, so that he sees which toys are left; at the party they dance.
    const struct Pose& Mine=Pawn->Game.Player(); const bool bThere=FMath::Square(Mine.x-at::KX(-712.))+FMath::Square(Mine.y-at::KY(100.))<130.*130.;
    if(const auto& B=Pawn->Game.spel.Play().gate; true) if(const double On=glass::Slide(glass::Id(898),bThere && (B.since<4.6 || B.Feasts())?1.:0.,8.,0.); On>.02) {
        static const Dash::Part* Which[]={nullptr,&Dash::Play::Pins,&Dash::Play::Jump,&Dash::Play::Swimmer,&Dash::Play::Palm,&Dash::Play::Pin,&Dash::Play::Again,&Dash::Play::Shoes};
        const FLinearColor Hues[]={Coral,Blue,Ink(0x8a3fd0)}; const double Y=168.-250.*(1.-On); Card(X0,Y,7.*74.+36.,92.,Faded(Glass,On),40.);
        for(int t=1;t<Weide::Toys;t++) {
            const bool bGot=B.Has(t), bNew=t==B.last && bGot; const double Pops=bNew?FMath::Sin(PI*FMath::Clamp((B.since-.35)/.5,0.,1.)):0., Hops=B.Feasts()?14.*FMath::Abs(FMath::Sin(Now*5.2-t*.5)):0., X=X0+(t-4)*74., Big1=60.*(1.+.45*Pops), Show1=bNew?FMath::Clamp((B.since-.3)/.2,0.,1.):bGot?1.:0.;
            Coin(X,Y-Hops,Big1,Mixed(Navy,Hues[t%3],Show1),On); Mark(*Which[t],X,Y-Hops,.66*Big1,.66*Big1,0.,Faded(White,On*(.30+.70*Show1)));
        }
    }

    // ---- Bowling: hold it, let go. Dots on the lane say where it goes.
    const bool bShoots=L && L->phase==Lane::Ready && (Toy==Weide::Baan || At || G.Who(Weide::Reus,1)==Weide::Town);
    { const double On=glass::Slide(glass::Id(894),bShoots?1.:0.,9.,0.), Pull=L?L->pull:0.; const bool bFull=Pull>.98; Big(On,Pull,G.me.holds || Pull>.03,Pull<.03,bFull?Coral:Mint); if(On>.3 && bFull) { const double Up=6.*FMath::Abs(FMath::Sin(Now*9.)); Stamp(Dash::Nav,X0,H-190.-Up,46.,50.,Faded(White,On)); Stamp(Dash::Nav,X0,H-190.-Up,36.,40.,Faded(Lemon,On)); } }
    if(bShoots && (Toy==Weide::Baan || At)) {
        const FStage F(Weide::Stands(Weide::Toy(Toy),Toy==Weide::Baan?1+At:0)); const double From=Toy==Weide::Baan?L->y:0., Way=FMath::Clamp(G.aimX,Toy==Weide::Baan?-.075:-.10,Toy==Weide::Baan?.075:.10);
        for(int i=0;i<7;i++) { const double X1=L->sim.run*(.16+.11*i); double X=0., Y=0.; if(Point(F.In(X1,From+X1*FMath::Tan(Way),.03*L->sim.high),X,Y)) { const double Runs=.5+.5*FMath::Sin(Now*7.-i*.9), Size=(17.-1.5*i)*(1.+.25*Runs); Disc(X,Y,Size+5.,Faded(Navy,.55)); Disc(X,Y,Size,Faded(Mixed(White,Lemon,Runs),.95)); } }
    }
    // In the ball: left and right.
    if(const double On=glass::Slide(glass::Id(881),L && L->phase==Lane::Rolls && (Toy==Weide::Baan || !At)?1.:0.,9.,0.); On>.02) for(int e=0;e<2;e++) { const double Way=e?1.:-1., Lean=L?FMath::Max(0.,L->lean*Way):0., X=X0+Way*(118.+26.*Lean), Y=H-96.+100.*(1.-On); Coin(X,Y,78.+14.*Lean,Lean>.3?Mint:Glass,On); if(Pad) Stamp(Dash::Nav,X,Y,36.,40.,Faded(White,On),Way*90.); else Key(e?TEXT("D"):TEXT("A"),X,Y,42.,On); }

    // ---- The board: a ring that shrinks towards the key. When it fits, that is the moment.
    if(Toy==Weide::Wip) {
        const auto& B=G.board; const bool bFlies=B.going && B.flyer==At && G.now>=B.t0; const double Left=B.t0+Weide::Airtime(B.v)-G.now, Y=H-96., Close=FMath::Clamp(Left/1.05,0.,1.); const bool bNow=bFlies && Left<.17 && Left>-.02;
        const double On=glass::Slide(glass::Id(882),bFlies?1.:.35,14.,0.); Coin(X0,Y,bNow?108.:84.,bNow?Mint:Glass,On); Key(Space,X0,Y+(bNow?4.:0.),Pad?48.:31.,On);
        if(bFlies && Left<1.05) { const double Wide=96.+190.*Close; Arc(Dash::Ring,X0,Y,Wide,-90.,270.,Faded(bNow?Mint:Lemon,1.-.55*Close),Faded(bNow?Mint:Lemon,1.-.55*Close)); }
        if(const double May=glass::Slide(glass::Id(883),bFlies && Left>.75 && G.me.a<.5?1.:0.,10.,0.); May>.02) for(int i=0;i<4;i++) { const double A=i*1.5707963; const double X=X0+176.+44.*FMath::Sin(A), Yy=Y-6.-44.*FMath::Cos(A); Coin(X,Yy,40.,Glass,May); Stamp(Dash::Nav,X,Yy,20.,22.,Faded(White,May),i*90.); }
        // How well it was: stars that fly up from the key.
        static int Was=0; static double Star=9., Many=0.; if(B.good!=Was) { if(B.good>Was) { Star=0.; Many=B.perfect; } Was=B.good; } Star+=Dt; if(Star<.8) for(int i=0;i<5;i++) { const double A=-1.57+(i-2)*.45, R1=70.+150.*FMath::Sqrt(Star/.8); Mark(Dash::Play::Star,X0+R1*FMath::Cos(A),Y+R1*FMath::Sin(A),44.,44.,Now*90.,Faded(White,1.-Star/.8)); } (void)Many;
    }
    // ---- The tub: where his ball goes, or his water; and three splashes, then they change places.
    if(Toy==Weide::Plons) {
        const double Fell=G.Fell(); const bool bDry=!(Fell>=0. && Fell<Weide::FellLong-.4); const FStage F(Weide::Stands(Weide::Plons));
        if(const double On=glass::Slide(glass::Id(884),bDry?1.:0.,10.,0.); On>.02) {
            double X=0., Y=0.; const double Yaw=FMath::Atan2(.45-.5,Weide::PlonsFar+2.6)+G.aimX, Pitch=FMath::Atan2(1.75-2.2,Weide::PlonsFar+2.6)+G.aimY; const FVector To=At?F.In(Weide::PlonsFar,.5+FMath::Tan(Yaw)*(Weide::PlonsFar+2.6),2.2+FMath::Tan(Pitch)*(Weide::PlonsFar+2.6)/FMath::Max(.3,FMath::Cos(Yaw))):F.In(0.,-FMath::Tan(G.aimX)*Weide::PlonsFar,1.+G.aimY*Weide::PlonsFar);
            if(Point(To,X,Y)) { const double Wide=58.+4.*Beat; Arc(Dash::Ring,X,Y,Wide+6.,-90.,270.,Faded(Navy,.6*On),Faded(Navy,.6*On)); Arc(Dash::Ring,X,Y,Wide,-90.,270.,Faded(At?Lemon:Mint,On),Faded(At?Coral:Blue,On)); Disc(X,Y,9.,Faded(White,On)); }
            const double Yk=H-92.+90.*(1.-On); Coin(X0,Yk,92.,G.me.holds?Mint:Glass,On); if(Pad || !Pointing) Key(Space,X0,Yk,Pad?50.:32.,On); else Mark(Dash::Play::MouseLeft,X0,Yk-2.,64.,64.,0.,Faded(White,On)); Mark(At?Dash::Play::Ball:Dash::Play::Drop,X0+66.,Yk-34.,48.,48.,8.*Beat,Faded(White,On));
        }
        for(int i=0;i<Weide::PlonsRound;i++) { const bool bGot=i<G.tub.dunks; const double In=glass::Slide(glass::Id(885,i),bGot?1.:0.,9.,0.), X=X0+(i-1)*74.; Coin(X,58.,60.,bGot?Blue:Glass); Mark(Dash::Play::Swimmer,X,56.,(40.+16.*In)*(1.+.25*FMath::Sin(PI*In)),(40.+16.*In)*(1.+.25*FMath::Sin(PI*In)),0.,Faded(White,.25+.75*In)); }
    }
    // ---- The rope: the key that goes up and down as fast as it can, and who is winning, as two faces and a ribbon.
    if(Toy==Weide::Trek) {
        const auto& R=G.rope; const bool bPulls=R.phase==Rope::Pulls; const double On=glass::Slide(glass::Id(886),R.phase==Rope::Pulls || R.phase==Rope::Counts?1.:0.,9.,0.), Since=G.now-R.since;
        if(On>.02) {
            const double Y=H-96.+110.*(1.-On), Down=bPulls?FMath::Abs(FMath::Sin(Now*15.)):0.; Coin(X0,Y,96.+16.*G.me.c,G.me.c>.3?Mint:Glass,On); Key(Space,X0,Y-10.*Down+4.,Pad?52.:33.,On); if(bPulls) for(int e=-1;e<2;e+=2) for(int k=0;k<2;k++) Arc(Dash::Ring,X0,Y,126.+30.*k+14.*Down,e<0?150.:-30.,e<0?210.:30.,Faded(Lemon,On*(1.-Down)*(1.-.4*k)),Faded(Lemon,On*(1.-Down)*(1.-.4*k)));
            const double Yb=62.-90.*(1.-On); Card(X0,Yb,440.,30.,Faded(Glass,On),15.); Plate(X0,Yb,6.,26.,Faded(White,.8*On),3.); const double Knob=X0-FMath::Clamp(R.at/Weide::TrekEdge,-1.,1.)*170.; Coin(Knob,Yb,40.,Coral,On); Mark(Dash::Play::Palm,Knob,Yb-1.,30.,30.,0.,Faded(White,On));
            for(int p=0;p<2;p++) { const double X=X0+(p?-1.:1.)*252.; const int Who=G.Who(Weide::Trek,p); const auto* M=Pawn->Samen.Get(); if(Who==Weide::Self) { if(M && M->Link.In()) this->Kid(M->Link.face,M->Link.slot,X,Yb,66.,On); else { Coin(X,Yb,64.,Lemon,On); Mark(Dash::Play::Smile,X,Yb-1.,54.,54.,0.,Faded(White,On)); } } else if(Who>=0 && Who<8 && M) this->Kid(M->Buddies[Who].Face,Who,X,Yb,66.,On); else { Coin(X,Yb,64.,Mint,On); Mark(Dash::Play::Face[3],X,Yb-1.,54.,54.,0.,Faded(White,On)); } }
            if(R.phase==Rope::Counts) { const int Three=FMath::Clamp(int(Since/.7),0,2); for(int i=0;i<3;i++) Coin(X0+(i-1)*70.,H*.36,56.,i<=Three?(i==2?Mint:Coral):Glass,On); }
        }
    }
    // ---- The swing. Whoever pushes sees a ring that closes round the key: when it fits, that is the moment. Whoever sits sees himself fly.
    if(Toy==Weide::Zwaai) {
        const auto& Q=G.swing; const double Y=H-96.; const bool bBoth=G.Both(Weide::Zwaai) && !Q.away;
        if(const double On=glass::Slide(glass::Id(893),bBoth && At?1.:0.,10.,0.); On>.02) {
            const double Ripe=bBoth && At?G.Ripe():-1., Yk=Y+100.*(1.-On); const bool bNow=Ripe==0. && G.now-Q.pushed>1.; Coin(X0,Yk,bNow?110.:86.,bNow?Mint:Glass,On); Key(Space,X0,Yk+(bNow?4.:0.),Pad?48.:31.,On);
            if(Ripe>=0. && Ripe<.95 && G.now-Q.pushed>.6) { const double Wide=98.+190.*Ripe; Arc(Dash::Ring,X0,Yk,Wide,-90.,270.,Faded(bNow?Mint:Lemon,On*(1.-.6*Ripe)),Faded(bNow?Mint:Lemon,On*(1.-.6*Ripe))); }
            static int Was=0; static double Star=9.; if(Q.good!=Was) { if(Q.good>Was) Star=0.; Was=Q.good; } Star+=Dt; if(Star<.8) for(int i=0;i<5;i++) { const double A=-1.57+(i-2)*.45, R1=70.+150.*FMath::Sqrt(Star/.8); Mark(Dash::Play::Star,X0+R1*FMath::Cos(A),Yk+R1*FMath::Sin(A),44.,44.,Now*90.,Faded(White,1.-Star/.8)); }
        }
        if(const double On=glass::Slide(glass::Id(891),bBoth && !At && G.now-G.me.since>.7?1.:0.,10.,0.); On>.02) { const bool bHigh=Q.loops>Q.sat || Q.Power()>1.2, bGoes=G.now-Q.wants<4.; const double Yk=Y+100.*(1.-On), K=bHigh?1.+.06*Beat:.86; Coin(X0,Yk,100.*K,bGoes?Mint:bHigh?Lemon:Glass,On); Key(Space,X0,Yk+(bGoes?5.:0.),Pad?50.:32.,On); Mark(Dash::Play::Jump,X0+82.*K,Yk-30.-(bHigh?6.*FMath::Abs(Beat):0.),58.*K,58.*K,0.,Faded(White,On*(bHigh?1.:.55))); }
        // How high it goes: a dot that runs round, further every time, until it is a whole circle.
        if(const double On=glass::Slide(glass::Id(892),bBoth?1.:0.,8.,0.); On>.02) {
            const double A=Q.Angle(), Top=FMath::Clamp(Q.Power(),0.,2.), Reach=Top>=1.98?PI:FMath::Acos(1.-Top), X=X0, Yc=74.-110.*(1.-On); const int Nth=FMath::Max(0,Q.loops-Q.sat); Coin(X,Yc,104.,Faded(Glass,On)); Arc(Dash::Ring,X,Yc,92.,90.-Degrees(Reach),90.+Degrees(Reach),Faded(Lemon,On),Faded(Top>=1.98?Mint:Lemon,On)); const double Dx=X+46.*FMath::Sin(A), Dy=Yc+46.*FMath::Cos(A); Coin(Dx,Dy,28.,Coral,On);
            Mark(Dash::Play::Star,X,Yc,Nth?46.+4.*Beat:34.,Nth?46.+4.*Beat:34.,Nth?Now*60.:0.,Faded(White,On*(Nth?1.:.35))); for(int i=0;i<FMath::Min(5,Nth);i++) Mark(Dash::Play::Star,X+86.+34.*i,Yc,34.,34.,0.,Faded(White,On));
        }
    }
    // ---- Two in one cow: a key that goes like his feet, two faces with rubber in between, and an arrow for the moo.
    if(Toy==Weide::Koe) {
        const auto& R=G.cow; const bool bRuns=R.phase==Weide::Cow::Runs; const double Since=G.now-R.since, Y=H-96., Both1=FMath::Max(0.,1.-(G.now-R.together)/.45);
        if(const double On=glass::Slide(glass::Id(896),bRuns || R.phase==Weide::Cow::Counts?1.:0.,9.,0.); On>.02) {
            const double Yk=Y+110.*(1.-On), Down=bRuns?FMath::Abs(FMath::Sin(Now*11.)):0.; if(Both1>0.) Stamp(Dash::Glow,X0,Yk,(170.+120.*Both1),(170.+120.*Both1),Faded(Lemon,.7*Both1)); Coin(X0,Yk,96.+16.*G.me.c,Both1>0.?Lemon:G.me.c>.3?Mint:Glass,On); Key(Space,X0,Yk-9.*Down+4.,Pad?52.:33.,On);
            for(int e=-1;e<2;e+=2) { const double Up1=bRuns?FMath::Max(0.,FMath::Sin(Now*11.+(e>0?PI:0.))):0.; Coin(X0+e*92.,Yk-14.*Up1,52.,Glass,On*.9); Mark(Dash::Play::Jump,X0+e*92.,Yk-14.*Up1,38.,38.,0.,Faded(White,On)); }
            if(Both1>0.) for(int i=0;i<5;i++) { const double A=-1.57+(i-2)*.45, R1=70.+140.*FMath::Sqrt(1.-Both1); Mark(Dash::Play::Star,X0+R1*FMath::Cos(A),Yk+R1*FMath::Sin(A),40.,40.,Now*90.,Faded(White,Both1)); }
            // The other key: the noise he makes with it.
            const double Xm=X0+206., Calls=G.now-R.called[At], Big1=Calls<.5?1.+.35*(1.-Calls/.5):1.; Coin(Xm,Yk,62.*Big1,Calls<.5?Mint:Glass,On); Stamp(Dash::Nav,Xm,Yk-1.,28.*Big1,30.*Big1,Faded(White,On)); for(int k=0;k<2;k++) Arc(Dash::Ring,Xm,Yk,(84.+22.*k)*Big1,-35.,35.,Faded(Lemon,On*(.35+.45*FMath::Abs(Beat))*(1.-.35*k)),Faded(Lemon,On*(.35+.45*FMath::Abs(Beat))*(1.-.35*k)));
            // Above: his face and that of his friend, as far apart as they are in the cow.
            const double Long=FMath::Clamp(R.x[0]-R.x[1]-Weide::CowLong,-.45,1.8), Half=72.+58.*Long, Yb=66.-110.*(1.-On), Thick=FMath::Clamp(26.-9.*Long,9.,32.); Card(X0,Yb,2.*Half,Thick+8.,Faded(Navy,.6*On),(Thick+8.)*.5); Card(X0,Yb,2.*Half-4.,Thick,Faded(Long>.75?Coral:Long<-.3?Lemon:White,On),Thick*.5);
            for(int p=0;p<2;p++) { const int Who=G.Who(Weide::Koe,p); const double Tapped=p==At?G.me.c:FMath::Max(0.,1.-(G.now-R.stepped)*5.), X=X0+(p?-1.:1.)*Half, Yf=Yb-13.*Tapped; const auto* M=Pawn->Samen.Get(); if(Who==Weide::Self && M && M->Link.In()) this->Kid(M->Link.face,M->Link.slot,X,Yf,70.,On); else if(Who>=0 && Who<8 && M) this->Kid(M->Buddies[Who].Face,Who,X,Yf,70.,On); else { Coin(X,Yf,66.,Who==Weide::Self?Lemon:Glass,On); Mark(Dash::Play::Smile,X,Yf-1.,54.,54.,0.,Faded(White,On)); } }
            if(R.phase==Weide::Cow::Counts) { const int Three=FMath::Clamp(int((Since-.25)/.65),0,2); for(int i=0;i<3;i++) Coin(X0+(i-1)*70.,H*.36,56.,i<=Three?(i==2?Mint:Coral):Glass,On); }
        }
    }
    if(Set->Wet>.02) Splashes(Set->Wet,Toy==Weide::Trek);
}

// Water or mud on the glass: it runs down and is gone.
void FSketch::Splashes(double Wet,bool bMud) const
{
    for(int i=0;i<16;i++) { const double A=FMath::Frac(FMath::Sin(i*127.1+.7)*43758.5), B=FMath::Frac(FMath::Sin(i*311.7+.3)*24634.6), C=FMath::Frac(FMath::Sin(i*74.7+.1)*15731.7), Slides=(1.-Wet)*(30.+90.*C); if(C>Wet*1.4) continue; const double Size=26.+56.*C, Alpha=FMath::Min(1.,Wet*1.6)*(bMud?.92:.55); if(FMath::Abs(A-.5)<.22 && FMath::Abs(B-.5)<.25) continue; Stamp(Dash::Blur,A*W,B*H+Slides,Size*1.2,Size*1.35,Faded(bMud?Ink(0x3a1f0e):Ink(0xd8f1ff),Alpha)); Disc(A*W,B*H+Slides,Size*.62,Faded(bMud?Ink(0x4a2912):Ink(0xeefaff),Alpha*.8)); if(!bMud) Stamp(Dash::Glint,A*W,B*H+Slides,Size*.6,Size*.6,Faded(White,Alpha)); }
}
