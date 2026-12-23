// The kart track as he sees and hears it (IslandSpelKart.h): balloons with a star over the road, a peel that flies out behind, a rocket under
// the seat, a bag of water that comes down on somebody's hat, and a kart that hangs from three balloons over all the others. Everything
// stands ready and hidden; outside a race on this track it costs nothing.
#include "IslandGame.h"
#include "IslandSamenGame.h"
#include "IslandSpelSport.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"

using namespace island;

namespace kartshow
{
double Bulge(double A,double B,double T) { const double K=FMath::Clamp((T-A)/(B-A),0.,1.); return K*K*(3.-2.*K); }
enum Sort1 : int { BalloonA, BalloonB, BalloonC, Pad, Duck, Peel, Banana, Rocket, Flame, Sack1, Bunch, Sorts };
const TCHAR* Names[Sorts]={TEXT("BalloonA"),TEXT("BalloonB"),TEXT("BalloonC"),TEXT("Pad"),TEXT("Duck"),TEXT("Peel"),TEXT("Banana"),TEXT("Rocket"),TEXT("Flame"),TEXT("Bag"),TEXT("Bunch")};
}
using namespace kartshow;

struct FKartShow
{
    TStrongObjectPtr<UStaticMesh> Shapes[Sorts]; TArray<UStaticMeshComponent*> Pool[Sorts]; int Used[Sorts]{}; bool bAny=false; double Clock=0., Drops=0.;
    int Pops=0, Quacks=0, Uses=0, Hits=0; double Spun[Karts::Riders], Lifted[Karts::Riders], Rushed[Karts::Riders], Trail=0.; TArray<uint32> Threw,Burst; double Popped[Karts::Rows][Karts::Across]{};
    FKartShow() { Forgets(); }
    void Forgets() { Pops=Quacks=Uses=Hits=0; for(int i=0;i<Karts::Riders;i++) Spun[i]=Lifted[i]=Rushed[i]=1.e18; Threw.Reset(); Burst.Reset(); for(auto& Row:Popped) for(double& T:Row) T=1.e18; }
    // One more of this kind, there where it is wanted. Made the first time that many are needed.
    UStaticMeshComponent* Put(AActor* Owner,Sort1 What,const FTransform& At,bool bShadow=true)
    {
        if(!Shapes[What]) return nullptr; auto& All=Pool[What]; const int N=Used[What]++;
        if(N>=All.Num()) {
            auto* One=NewObject<UStaticMeshComponent>(Owner); One->SetupAttachment(Owner->GetRootComponent()); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(Shapes[What].Get());
            One->SetUsingAbsoluteLocation(true); One->SetUsingAbsoluteRotation(true); One->SetUsingAbsoluteScale(true); One->SetCastShadow(bShadow); One->bAffectDistanceFieldLighting=false; One->SetAffectDynamicIndirectLighting(false); One->SetCullDistance(What<=BalloonC || What==Duck?36000.f:22000.f); One->RegisterComponent(); All.Add(One);
        }
        auto* One=All[N]; if(!One->IsVisible()) One->SetVisibility(true); One->SetWorldTransform(At); return One;
    }
    void Rest() { for(int k=0;k<Sorts;k++) { for(int i=Used[k];i<Pool[k].Num();i++) if(Pool[k][i]->IsVisible()) Pool[k][i]->SetVisibility(false); Used[k]=0; } }
};

// The shapes are there from the start: nothing has to come from the disk when the lamps turn green.
void AIslandPilot::KartLoads()
{
    KartLook=MakeShared<FKartShow>(); for(int k=0;k<Sorts;k++) KartLook->Shapes[k]=TStrongObjectPtr<UStaticMesh>(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Spel/SM_Spel%s.SM_Spel%s"),Names[k],Names[k]),nullptr,LOAD_NoWarn|LOAD_Quiet));
}

// How a kart is turned and lifted besides what it drives: round like a top, or up on its balloons.
void AIslandPilot::KartTips(int Who,FVector& Stands,FRotator& Turned) const
{
    const Karts& K=Game.spel.Play().kart; if(!K.on || Who<0 || Who>=Karts::Riders) return; const bool bInside=Who==Karts::Self && OwnSeat.Seated(Game);
    const double Whirl=K.Whirl(Who), Hangs=K.Hangs(Who), Since=K.now-K.riders[size_t(Who)].spun; if(Whirl==0. && Hangs==0.) return;
    // From his own seat he does not turn round twice, that is no fun for the stomach: he sways, and the world stays where it is.
    FQuat Q=Turned.Quaternion(); if(Whirl!=0.) Q=bInside?Q*FQuat(FVector(1.,0.,0.),.13*FMath::Sin(Since*11.)*(1.-Since/Karts::Spin)):FQuat(FVector(0.,0.,1.),Whirl)*Q*FQuat(FVector(1.,0.,0.),-.16*FMath::Sin(PI*Since/Karts::Spin));
    if(Hangs>0.) { const double T=K.now-K.riders[size_t(Who)].lifted; Q=Q*FQuat(FVector(1.,0.,0.),.13*FMath::Sin(T*2.6)*FMath::Min(1.,Hangs))*FQuat(FVector(0.,1.,0.),-.08*FMath::Min(1.,Hangs)+.05*FMath::Sin(T*3.7)); Stands.Z+=100.*Hangs; }
    Turned=Q.Rotator();
}

void AIslandPilot::KartShow(double Dt)
{
    if(!KartLook) return; FKartShow& Show=*KartLook; const Karts& K=Game.spel.Play().kart;
    if(!K.on) { if(Show.bAny) { Show.Rest(); Show.bAny=false; Show.Forgets(); if(!Game.fair.Busy() && !Game.spel.busy) HeroJoy=0.; } return; }
    if(!Show.bAny) Show.Forgets();
    Show.bAny=true; Show.Clock+=Dt; const double T=K.now; const Pose& Me=Game.Player(); const FVector Mine(Me.x,Me.y,Me.z), Up(0.,0.,1.); using S=ESound; using M=EIslandMask; auto& R=Effects.Random; const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const auto Level=[&](double X,double Y) { const double Z=Surface(X,Y); return Z+.01*100.*RoadDeck.Rise(X,Y,Z); };
    const auto Sound=[&](S What,double Gain,const FVector& At,bool bMine,double Rate=1.) { if(bMine) Sounds.Play(What,Gain,0.,Rate); else Sounds.PlayAt(What,Gain*.8,At,ViewYaw,16.,Rate); };

    // ---- What lies and hangs over the road.
    for(int r=0;r<Karts::Rows;r++) for(int a=0;a<Karts::Across;a++) {
        double X=0., Y=0., Yaw=0.; Karts::Row(r,a,X,Y,Yaw); const double Since=T-K.popped[size_t(r)][size_t(a)]; const FVector At(X,Y,Level(X,Y)); const double Far=FVector::Dist2D(At,Mine);
        // It bursts: shreds in its colour, and what was in it goes up for a moment.
        const FLinearColor Skin=a==0?FLinearColor(1.f,.10f,.30f):a==1?FLinearColor(1.f,.60f,.02f):FLinearColor(.05f,.52f,1.f);
        if(double& Was=Show.Popped[r][a]; Was>1.e17) Was=K.popped[size_t(r)][size_t(a)]; else if(K.popped[size_t(r)][size_t(a)]>Was+.05) { Was=K.popped[size_t(r)][size_t(a)]; if(Far<90. && Dt>0.) { Sound(S::pop,.5,At+Up*1.4,Far<4.,Any(.92,1.12)); for(int i=0;i<16;i++) { const double A=Any(0.,2.*PI); Effects.Emit(At+FVector(.4*FMath::Cos(A),.4*FMath::Sin(A),Any(.8,2.)),FVector(FMath::Cos(A)*Any(1.,5.),FMath::Sin(A)*Any(1.,5.),Any(1.,5.)),Skin,M::Dust,Any(.35,.7),.10,-.05,9.); } Toon(EToon::Pof,At+Up*1.3,1.1); } }
        if(!K.There(r,a) || Far>340.) continue; const double In=(Since-Karts::Back)/.45, Grows=In<1.?Bulge(0.,1.,In)*(1.+.28*FMath::Sin(PI*FMath::Clamp(In,0.,1.))):1., Sway=T*1.3+r*1.7+a*2.1;
        Show.Put(this,Sort1(BalloonA+a),FTransform(FRotator(3.5*FMath::Sin(Sway),FMath::RadiansToDegrees(Yaw)+14.*FMath::Sin(Sway*.6),3.5*FMath::Cos(Sway*.8)),At*100.,FVector(FMath::Max(.01,Grows))));
    }
    for(int i=0;i<Karts::Pads;i++) { double X=0., Y=0., Yaw=0.; Karts::Pad(i,X,Y,Yaw); if(FVector2D(X-Me.x,Y-Me.y).Size()<260.) Show.Put(this,Pad,FTransform(FRotator(0.,FMath::RadiansToDegrees(Yaw),0.),FVector(X,Y,Level(X,Y)+.015)*100.),false); }
    for(int i=0;i<Karts::Ducks;i++) { double X=0., Y=0., Yaw=0., Hop=0.; K.Duck(i,X,Y,Yaw,Hop); if(FVector2D(X-Me.x,Y-Me.y).Size()>340.) continue; const double Big=i?.62:1.25, Step=T*(i?7.4:5.2)+i; double Squash=0.; if(const double Q=T-K.me.quacked; Q>=0. && Q<.6 && FVector2D(X-Me.x,Y-Me.y).Size()<14.) Squash=.35*FMath::Sin(Q*21.)*FMath::Exp(-Q*5.);
        Show.Put(this,Duck,FTransform(FRotator(4.*FMath::Sin(Step*2.),FMath::RadiansToDegrees(Yaw),11.*FMath::Sin(Step)),FVector(X,Y,Level(X,Y)+Hop)*100.,FVector(Big*(1.+Squash*.5),Big*(1.+Squash*.5),Big*(1.-Squash)))); }
    for(const auto& P:K.skins) {
        // Out behind in a bow, and once more a little up when it lands.
        const double Age=FMath::Max(0.,T-P.at), Fly=FMath::Min(1.,Age/.38), High=1.1*(1.-Fly)+1.6*Fly*(1.-Fly)+(Age>.38 && Age<.62?.22*FMath::Sin((Age-.38)/.24*PI):0.);
        Show.Put(this,Peel,FTransform(FRotator(0.,P.id*77.+(1.-Fly)*540.,(1.-Fly)*160.),FVector(P.x,P.y,Level(P.x,P.y)+High)*100.,FVector(1.15)));
    }

    // ---- Everybody: what he has with him, and what happens to him.
    const auto Rides1=[&](int Who,const FTransform& Body,bool bMine) {
        const auto& P=K.riders[size_t(Who)]; const FVector At=Body.GetLocation()*.01, Fwd=Body.GetUnitAxis(EAxis::X), Side=Body.GetUnitAxis(EAxis::Y), Head=Body.GetUnitAxis(EAxis::Z); const double Bob=FMath::Sin(Show.Clock*4.+Who);
        const auto On=[&](double X,double Y,double Z) { return At+Fwd*X+Side*Y+Head*Z; };
        const double Air=T-P.lifted; const bool bLifts=Air>=0. && Air<Karts::Lift;
        if(bLifts || P.holds==Karts::Zweef) { const double Big=bLifts?FMath::Lerp(.72,1.75,Bulge(0.,.6,Air))*(1.-.4*Bulge(Karts::Lift-.6,Karts::Lift,Air)):.72; Show.Put(this,Bunch,FTransform(FRotator(5.*Bob,Body.Rotator().Yaw,6.*FMath::Sin(Show.Clock*3.1+Who)),On(-.55,0.,.55)*100.,FVector(Big))); }
        if(P.holds==Karts::Banaan) Show.Put(this,Banana,FTransform(FRotator(10.*Bob,Body.Rotator().Yaw+90.,-20.),(On(-.80,.66,.72)+Up*.05*Bob)*100.,FVector(1.25)));
        if(P.holds==Karts::Waterbom) Show.Put(this,Sack1,FTransform(FRotator(6.*Bob,Body.Rotator().Yaw,0.),(On(-.80,.70,.62)+Up*.04*Bob)*100.,FVector(.92+.04*Bob,.92+.04*Bob,.92-.07*Bob)));
        const bool bRocket=T<P.rushed+P.rush && P.rush>1.2, bRush=T<P.rushed+P.rush && T>=P.rushed;
        if(P.holds==Karts::Raket || bRocket) { Show.Put(this,Sort1::Rocket,FTransform(Body.GetRotation()*FQuat(FVector(0.,1.,0.),FMath::DegreesToRadians(P.holds==Karts::Raket && !bRocket?-16.:0.)),On(-.98,0.,.62)*100.+(bRocket?FVector(Any(-1.5,1.5),Any(-1.5,1.5),Any(-1.5,1.5)):FVector::ZeroVector),FVector(1.25))); }
        if(bRush) {
            const double Long=(bRocket?1.7:.95)*Any(.8,1.2); if(bRocket) Show.Put(this,Flame,FTransform(Body.GetRotation(),On(-1.58,0.,.62)*100.,FVector(Long,1.25,1.25)),false); else for(int e=-1;e<2;e+=2) Show.Put(this,Flame,FTransform(Body.GetRotation(),On(-1.05,e*.30,.28)*100.,FVector(Long,.7,.7)),false);
            if(Dt>0. && R.FRand()<Dt*70.) Effects.Emit(On(-1.8,Any(-.3,.3),Any(.2,.6)),-Fwd*Any(1.,4.)+Up*Any(.2,1.4),bRocket?FLinearColor(1.f,.55f,.12f,.9f):FLinearColor(1.f,.86f,.35f,.8f),M::Halo,Any(.2,.45),.16,.3,-.4);
        }
        // Once each time: round like a top, up, away.
        double &Spun=Show.Spun[Who], &Lifted=Show.Lifted[Who], &Rushed=Show.Rushed[Who]; const bool bNew=Spun>1.e17;
        if(!bNew && P.spun>Spun+.05) { Sound(S::boing,.55,At,bMine,1.2); Sound(S::tyre_skid,.35,At,bMine,1.3); Sound(Sounds.Has(S::samen_giechel)?S::samen_giechel:S::kids_yay,.42,At,bMine,1.05); Toon(EToon::Vonken,At+Up*1.6,.9); for(int i=0;i<10;i++) Effects.Emit(At+Up*.15,FVector(Any(-4.,4.),Any(-4.,4.),Any(.5,2.)),FLinearColor(.93f,.9f,.84f,.6f),M::Dust,Any(.4,.8),.35,1.4,.3); }
        if(!bNew && P.lifted>Lifted+.05) { Sound(S::magic_sparkle,.45,At,bMine,1.1); Sound(S::whoosh,.4,At,bMine,.8); Toon(EToon::Stofring,At,1.2); }
        if(!bNew && P.rushed>Rushed+.05) { Sound(S::boost_whoosh,bRocket?.75:.5,At,bMine,bRocket?.9:1.2); if(bRocket) Toon(EToon::Pof,On(-1.6,0.,.5),1.3); }
        Spun=P.spun; Lifted=P.lifted; Rushed=P.rushed;
        // Stars round his head while he turns.
        if(K.Whirls(Who)) for(int i=0;i<3;i++) if(Dt>0. && R.FRand()<Dt*16.) { const double A=Show.Clock*9.+i*2.1; Effects.Emit(At+FVector(.6*FMath::Cos(A),.6*FMath::Sin(A),1.75),FVector(0.,0.,.3),FLinearColor(1.f,.88f,.2f),M::Halo,.35,.12,-.1,0.); }
        if(T-P.wet<1.6 && T>=P.wet && Dt>0. && R.FRand()<Dt*30.) Effects.Emit(At+FVector(Any(-.4,.4),Any(-.4,.4),1.3),FVector(Any(-.5,.5),Any(-.5,.5),0.),FLinearColor(.75f,.92f,1.f,.9f),M::Spray,.5,.10,.05,9.);
    };
    Rides1(Karts::Self,Rides[Game.active]->GetComponentTransform(),true);
    for(int i=0;i<int(Contest.racers.size()) && i<Karts::Rivals;i++) {
        const Racer& C=Contest.racers[size_t(i)]; if(FVector2D(C.p.x-Me.x,C.p.y-Me.y).Size()>200.) continue;
        if(C.guest>=0) { if(Samen && C.guest<samen::Most && Samen->Buddies[C.guest].bDrawn) Rides1(C.guest,Samen->Buddies[C.guest].Ride,false); }
        else if(Field.Rigs[i].Root) Rides1(Karts::Friends+i,Field.Rigs[i].Root->GetComponentTransform(),false);
    }

    // ---- Bags of water: up and over, and onto somebody's head.
    for(const auto& B:K.boms) {
        const uint32 Name1=uint32(B.owner)<<8|B.id; double X1=B.x1, Y1=B.y1; const double Far1=FVector2D(B.x1-B.x0,B.y1-B.y0).Size();
        // It follows whoever it is meant for: that is what makes him look over his shoulder.
        const auto Goes=[&](const FVector& To) { const double A=Bulge(.2,1.,(T-B.t0)/B.flies); X1=FMath::Lerp(X1,To.X,A); Y1=FMath::Lerp(Y1,To.Y,A); };
        if(!B.burst) { if(B.target==Karts::Self) Goes(Mine); else for(int i=0;i<int(Contest.racers.size());i++) { const Racer& C=Contest.racers[size_t(i)]; if(B.target==(C.guest>=0?C.guest:Karts::Friends+i)) Goes(FVector(C.p.x,C.p.y,C.p.z)); } }
        if(!Show.Threw.Contains(Name1)) { Show.Threw.Add(Name1); if(Show.Threw.Num()>40) Show.Threw.RemoveAt(0); Sound(S::whoosh,.45,FVector(B.x0,B.y0,Mine.Z+1.),B.owner==Karts::Self,1.4); }
        if(T<B.t0+B.flies) { const double G=FMath::Clamp((T-B.t0)/B.flies,0.,1.); const FVector At(FMath::Lerp(B.x0,X1,G),FMath::Lerp(B.y0,Y1,G),Level(B.x0,B.y0)+1.+(3.+.10*Far1)*4.*G*(1.-G)); Show.Put(this,Sack1,FTransform(FRotator(Show.Clock*420.,Show.Clock*200.,0.),At*100.,FVector(1.7,1.7,1.7+.3*FMath::Sin(Show.Clock*22.)))); if(Dt>0. && R.FRand()<Dt*24.) Effects.Emit(At,FVector(0.,0.,-1.),FLinearColor(.7f,.9f,1.f,.8f),M::Spray,.4,.08,.05,9.); }
        else if(!Show.Burst.Contains(Name1)) {
            Show.Burst.Add(Name1); if(Show.Burst.Num()>40) Show.Burst.RemoveAt(0); const FVector At(X1,Y1,Level(X1,Y1)+.9); const bool bMe=B.target==Karts::Self && K.now-K.me.wet<.5; Sound(S::splash_small,.7,At,bMe,1.05); if(bMe) Sound(S::kids_scream,.32,At,true,1.1); Toon(EToon::Plons,At,1.8);
            for(int i=0;i<26;i++) { const double A=Any(0.,2.*PI), V=Any(1.,5.5); Effects.Emit(At,FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,Any(1.5,6.)),FLinearColor(.72f,.92f,1.f,.9f),M::Spray,Any(.4,.9),.16,.12,9.); }
        }
    }
    Show.Rest();

    // ---- For the ears and for the glass.
    if(K.quacks!=Show.Quacks) { Show.Quacks=K.quacks; Sounds.Play(Sounds.Has(S::wagen_badeend_kwaak)?S::wagen_badeend_kwaak:S::duck_quack,.75,0.,1.); Sounds.Play(S::boing,.4,0.,1.4); Effects.Emit(Mine+Up*1.2,FVector(0.,0.,2.),FLinearColor(1.f,.85f,.1f),M::Dust,.6,.12,.1,3.); }
    if(K.pops!=Show.Pops) { Show.Pops=K.pops; Sounds.Play(S::ding,.24,0.,1.25); }
    HeroJoy=FMath::Max(K.Whirls(Karts::Self)?1.:0.,T-K.me.lifted<Karts::Lift?.9:K.Rushes(Karts::Self)>0.?.8:0.);
    // The water runs down his glass.
    const double Was=Show.Drops; Show.Drops=T>=K.me.wet && T-K.me.wet<Karts::Wet?1.-(T-K.me.wet)/Karts::Wet:0.; (void)Was;
}

// ---------------------------------------------------------------- on the glass: what he has, on the key that sends it off
void FSketch::KartGlas() const
{
    const Karts& K=Pawn->Game.spel.Play().kart; const bool bRuns=K.on && Pawn->Contest.stage==Contest::Running; const auto* Show=Pawn->KartLook.Get(); if(!Show) return;
    const double On=glass::Slide(glass::Id(890),bRuns && K.me.holds!=Karts::None?1.:0.,11.,0.); static Karts::Item Last=Karts::None; if(K.on && K.me.holds!=Karts::None) Last=K.me.holds;
    if(On>.02) {
        const double Since=K.now-K.me.got, Pops=Since<.5?1.+.35*FMath::Sin(FMath::Min(1.,Since/.5)*PI):1.+.035*Beat, X=X0, Y=H-118.+150.*(1.-On), D=112.*Pops;
        Disc(X,Y+4.,D+16.,Faded(Navy,.35*On)); Coin(X,Y,D,Glass,On); Arc(Dash::Ring,X,Y,D+10.,-90.,270.,Faded(Lemon,On),Faded(Coral,On)); const double Tips=8.*FMath::Sin(Now*5.);
        if(Last==Karts::Banaan) { const double B=54.*Pops; for(int i=0;i<13;i++) { const double A=FMath::DegreesToRadians(200.+i*140./12.), Fat=17.*Pops*FMath::Sin(PI*(i+1.6)/15.2); Disc(X+B*.72*FMath::Cos(A),Y+22.*Pops+B*.72*FMath::Sin(A),Fat*1.35+5.,Faded(Navy,.8*On)); } for(int i=0;i<13;i++) { const double A=FMath::DegreesToRadians(200.+i*140./12.), Fat=17.*Pops*FMath::Sin(PI*(i+1.6)/15.2); Disc(X+B*.72*FMath::Cos(A),Y+22.*Pops+B*.72*FMath::Sin(A),Fat*1.35,Faded(i==0 || i==12?Ink(0x6b4a1c):Lemon,On)); } }
        else if(Last==Karts::Zweef) for(int i=0;i<3;i++) {
            const double Bx=X+(i-1)*21.*Pops+1.6*FMath::Sin(Now*3.+i), By=Y-(i==1?26.:12.)*Pops, B=34.*Pops; Plate((X+Bx)*.5,(Y+30.*Pops+By)*.5,2.5,28.*Pops,Faded(White,.9*On),1.); Disc(Bx,By,B+5.,Faded(Navy,.8*On)); Disc(Bx,By,B,Faded(i==0?Coral:i==1?Lemon:Blue,On)); Disc(Bx-B*.18,By-B*.2,B*.26,Faded(White,.85*On));
        } else Mark(Last==Karts::Raket?Dash::Play::Rocket:Dash::Play::Drop,X,Y-2.,D*.80,D*.80,Tips,Faded(White,On));
        Key(Pad?TEXT("A"):TEXT("Spatie"),X,Y+D*.5+12.,Pad?40.:28.,On);
    }
    if(Show->Drops>.02) Splashes(Show->Drops,false);
}
