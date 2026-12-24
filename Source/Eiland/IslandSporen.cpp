// Tracks in sand, mud and grass, rubber on the road, wet feet on the quay, breath in the cold, water that drips off, and sparks from the train.
// What lies on the ground is one mesh of thin decals (M_Spoor in Tools/VuurArt.py, pictures from Tools/vuur/sporen.py): it costs nothing where nobody went,
// and the card lets it fade by itself. The prints in the snow are IslandKerst.cpp's.
#include "IslandGame.h"
#include "IslandChassis.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);

struct FSpoorPage
{
    TArray<FVector> Pts, Up; TArray<FVector2D> UV, When, Look, None; TArray<FColor> Tint; TArray<FProcMeshTangent> Side; TArray<int32> Order;
};

namespace
{
using EGround=FSporen::EGround;
struct FInk { FLinearColor Tint; double Power, Gloss, Life; };                     // how it colours the ground, how much of that, how it shines, and how long it stays
}

void AIslandPilot::InitSporen()
{
    auto& S=Sporen;
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Spoor.M_Spoor"));
    if(!Skin) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_VUUR_MISSING: M_Spoor, run Tools/VuurArt.py")); return; }
    S.Sheet=NewObject<UProceduralMeshComponent>(this);
    S.Sheet->SetupAttachment(GetRootComponent()); S.Sheet->SetMobility(EComponentMobility::Movable);
    S.Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); S.Sheet->SetCastShadow(false); S.Sheet->SetVisibleInRayTracing(false);
    S.Sheet->bAffectDynamicIndirectLighting=false; S.Sheet->bAffectDistanceFieldLighting=false; S.Sheet->bUseAsyncCooking=true;
    S.Sheet->RegisterComponent();
    for(int i=0;i<FSporen::Pages;i++) S.Sheet->SetMaterial(i,Skin);
    S.Page=MakeShared<FSpoorPage>();
    auto& G=*S.Page; constexpr int N=FSporen::Room*4;
    G.Up.Init(FVector::UpVector,N); G.Pts.Init(FVector::ZeroVector,N); G.UV.Init(FVector2D::ZeroVector,N); G.When.Init(FVector2D::ZeroVector,N); G.Look.Init(FVector2D::ZeroVector,N); G.Tint.Init(FColor(0,0,0,0),N); G.Side.Init(FProcMeshTangent(1.f,0.f,0.f),N);
    G.Order.Reserve(FSporen::Room*6); for(int i=0;i<N;i+=4) G.Order.Append({i,i+2,i+1,i,i+3,i+2});
}

// One piece. A and B: its left and right end where it begins, C and D right and left where it ends; V along the strip; a power at either end.
void AIslandPilot::SpoorPiece(int Strip,const FVector& A,const FVector& B,const FVector& C,const FVector& D,double V0,double V1,const FLinearColor& Tint,double P0,double P1,double Gloss,double Life,bool bMirror)
{
    auto& S=Sporen;
    if(!S.Sheet) return;
    auto& G=*S.Page;
    if(S.Count>=FSporen::Room) {
        FlushSporen();
        S.Now=(S.Now+1)%FSporen::Pages; S.Count=0;
        for(auto& Q:G.Pts) Q=FVector::ZeroVector;
        for(auto& Q:G.Tint) Q.A=0;
    }
    const int K=S.Count*4; S.Count++; S.bDirty=true;
    const FVector Corner[4]={A,B,C,D}; const double U0=(Strip+(bMirror?.985:.015))/8., U1=(Strip+(bMirror?.015:.985))/8.;
    const FVector2D At[4]={{U0,V0},{U1,V0},{U1,V1},{U0,V1}};
    const double T=FMath::Fmod(Game.time,4096.); const FVector2D Born(FMath::FloorToDouble(T/16.),FMath::Fmod(T,16.)), How(Life,Gloss);
    FVector X=((B-A)+(C-D)).GetSafeNormal()*(bMirror?-1.:1.); const FVector Y=((D-A)+(C-B)).GetSafeNormal()*(V1>V0?1.:-1.), Z=FVector::CrossProduct(D-A,B-A).GetSafeNormal()*(FVector::CrossProduct(D-A,B-A).Z<0.?-1.:1.);
    const bool bFlip=FVector::DotProduct(FVector::CrossProduct(Z,X),Y)<0.;
    const FColor Skin=Tint.ToFColor(true);
    for(int i=0;i<4;i++) {
        G.Pts[K+i]=Corner[i]*100.; G.Up[K+i]=Z; G.UV[K+i]=At[i]; G.When[K+i]=Born; G.Look[K+i]=How; G.Side[K+i]=FProcMeshTangent(X,bFlip);
        G.Tint[K+i]=FColor(Skin.R,Skin.G,Skin.B,uint8(FMath::Clamp((i<2?P0:P1)*255.,0.,255.)));
    }
    S.Centre[S.Now]=A;
}

void AIslandPilot::FlushSporen()
{
    auto& S=Sporen;
    if(!S.bDirty || !S.Sheet) return;
    S.bDirty=false; auto& G=*S.Page;
    if(!S.bMade[S.Now]) { S.bMade[S.Now]=true; S.Sheet->CreateMeshSection(S.Now,G.Pts,G.Order,G.Up,G.UV,G.When,G.Look,G.None,G.Tint,G.Side,false); }
    else S.Sheet->UpdateMeshSection(S.Now,G.Pts,G.Up,G.UV,G.When,G.Look,G.None,G.Tint,G.Side);
}

// One print of a shoe, a foot, a paw or a hoof. Size: how wide the picture is (twice as long).
void AIslandPilot::SpoorPrint(int Shape,const FVector& At,double Yaw,double Size,bool bLeft,const FLinearColor& Tint,double Power,double Gloss,double Life)
{
    const FVector Go(FMath::Cos(Yaw),FMath::Sin(Yaw),0.), Side(-Go.Y,Go.X,0.);
    const auto On=[&](double Ahead,double Beside) { FVector Q=At+Go*Ahead+Side*Beside; Q.Z=FMath::Clamp(Game.Floor(Q.X,Q.Y,At.Z+.4)+(At.Z-Game.Floor(At.X,At.Y,At.Z+.4)),At.Z-.12,At.Z+.12); return Q; };
    const double Half=Size*.5;
    SpoorPiece(FSporen::Print,On(Size,-Half),On(Size,Half),On(-Size,Half),On(-Size,-Half),Shape*.25+.002,Shape*.25+.248,Tint,Power,Power,Gloss,Life,bLeft);
}

// What lies at a spot, how high that is drawn, and how wet it is there (0..1).
FSporen::EGround AIslandPilot::SpoorGround(double X,double Y,double Z,double& Drawn,double& Soggy) const
{
    const double Land=Surface(X,Y), White=FMath::Max(Game.weather.white,Snowfield(X,Y,Z));
    Drawn=Z+.012; Soggy=Game.weather.wet;
    if(Z>Land+.5) { if(Game.Roof(X,Y,Z)<Z+9.) Soggy=0.; return EGround::Hard; }                 // a deck, a floor, a bridge
    if(OnIce(X,Y,Z)) return EGround::None;
    Drawn=Z+FMath::Max(.004,RoadDeck.Rise(X,Y,Z)+.004)+.010;
    if(White>.4) return EGround::None;
    if(!Game.paved || Game.paved(X,Y,Z)) return EGround::Hard;
    const double Sandy=FMath::Max(Strand(X,Y),Desert(X,Y)), High=Terrain(X,Y);
    if(High<-.05) return EGround::None;
    if(Sandy>.45) { if(Strand(X,Y)>.45) Soggy=FMath::Max(Soggy,FMath::Clamp((1.1-High)/.8,0.,1.)); return EGround::Sand; }
    return Soggy>.35?EGround::Earth:EGround::Grass;
}

// How each kind of ground takes it.
static FInk Ink(FSporen::EGround On,double Soggy,double Damp,double Mud)
{
    if(On==EGround::Sand) return {FMath::Lerp(FLinearColor(.40f,.29f,.18f),FLinearColor(.15f,.105f,.062f),float(Soggy)),FMath::Lerp(.66,.80,Soggy),.55*Soggy,FMath::Lerp(150.,70.,Soggy)};
    if(On==EGround::Earth) return {FLinearColor(.050f,.034f,.019f),.80,.72,170.};
    if(On==EGround::Grass) return {FLinearColor(.085f,.115f,.030f),.42,0.,40.};
    if(Mud>.12) return {FLinearColor(.085f,.056f,.031f),.62*FMath::Min(1.,Mud),.1,70.};
    return {FLinearColor(.022f,.023f,.025f),.52*FMath::Min(1.,Damp),.86,16.+10.*Damp};
}

// Somebody walks: every so many metres a shoe, a bare foot or a paw, left and right by turns, and what flies up behind him.
void AIslandPilot::SpoorWalk(FSporen::FFoot& F,const FVector& Here,bool bAir,double Pace,double Apart,int Shape,double Size,bool bSoaked,double Heading,double Speed)
{
    using Mask=EIslandMask;
    auto& Fx=Effects; const FVector Side(-FMath::Sin(Heading),FMath::Cos(Heading),0.);
    const auto Any=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const FVector D=Here-F.Last;
    if(bSoaked) { F.Damp=1.; F.Mud=0.; }
    const bool bLand=F.bUp && !bAir; F.bUp=bAir;
    if(bAir) return;
    if(D.Size()>4.) { F.Last=Here; return; }
    if(D.Size2D()<Pace && !bLand) return;
    const double Gone=D.Size2D(), Yaw=Gone>.1?FMath::Atan2(D.Y,D.X):Heading; F.Last=Here; F.Step++;
    double Drawn=0., Soggy=0.; const EGround On=SpoorGround(Here.X,Here.Y,Here.Z,Drawn,Soggy);
    if(PuddleAt(Here.X,Here.Y,Here.Z)>.25) { F.Damp=1.; F.Mud*=.5; }
    FInk Pen=Ink(On,Soggy,F.Damp,F.Mud);
    if(On==EGround::Earth) F.Mud=1.; else if(On==EGround::Hard) { F.Mud*=.86; F.Damp*=.90; }
    if(On==EGround::None || (On==EGround::Hard && F.Damp<.08 && F.Mud<.12)) return;
    if(On==EGround::Grass) Pen.Power*=.7;
    const FVector2D Off(-FMath::Sin(Yaw)*Apart,FMath::Cos(Yaw)*Apart);
    for(int k=0;k<(bLand?2:1);k++) { const bool bLeft=(F.Step+k)%2!=0; SpoorPrint(Shape,FVector(Here.X+Off.X*(bLeft?-1.:1.),Here.Y+Off.Y*(bLeft?-1.:1.),Drawn),Yaw+(bLeft?-.10:.10),Size*(bLand?1.08:1.),bLeft,Pen.Tint,Pen.Power,Pen.Gloss,Pen.Life); }
    // Sand and clods that fly up behind a running child.
    if(Shape==FSporen::Shoe && (bLand || Speed>3.) && (On==EGround::Sand || On==EGround::Earth)) for(int k=0;k<(bLand?22:6);k++) {
        const double A=Any(0.,2.*PI); const bool bSand=On==EGround::Sand;
        Fx.Emit(FVector(Here.X,Here.Y,Drawn+.03),(bLand?FVector(FMath::Cos(A),FMath::Sin(A),0.)*Any(.5,2.):-FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)*Any(.3,1.6)+Side*Any(-.5,.5))+FVector(0.,0.,Any(.8,2.6)),bSand?FLinearColor(.62f,.48f,.31f,.95f):FLinearColor(.10f,.07f,.04f,1.f),Mask::Drop,Any(.35,.7),Any(.006,bSand?.014:.02),0.,9.8);
    }
}

void AIslandPilot::UpdateSporen(double Dt)
{
    auto& S=Sporen; auto& Fx=Effects;
    if(!S.Sheet) return;
    using Mask=EIslandMask;
    const double T=Game.time, Night=Game.weather.Night();
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01, Me(P.x,P.y,P.z), Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Ahead.Y,Ahead.X,0.);
    const double Speed=FMath::Abs(P.speed);
    const auto Any=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    S.Sheet->SetCustomPrimitiveDataFloat(0,float(FMath::Fmod(T,4096.)));
    if(Dt<=0. || Game.sound==Cue::Reset) { for(auto& W:S.Wheels) W=FSporen::FWheel(); S.Him=S.Dog=FSporen::FFoot(); FlushSporen(); return; }
    // Pages far away need not be drawn.
    if(T-S.Looked>.5 || T<S.Looked) { S.Looked=T; for(int i=0;i<FSporen::Pages;i++) if(S.bMade[i]) S.Sheet->SetMeshSectionVisible(i,i==S.Now || FVector::DistSquared(S.Centre[i],Eye)<260.*260.); }

    // ---- Wheels.
    const bool bRuns=Game.Driving() && !Game.airborne && Game.Ride().trick!=Trick::Gift;
    const Chassis& Car=Game.motion.chassis; const Undercart& Under=UndercartOf(Game.Ride()); const FRig* Rig=RigOf(Game.active);
    const bool bBike=Rig && Rig->Fork; const double Tall=Game.Ride().wheel, Wide=bBike?.10:FMath::Clamp(Tall*.40,.12,.42);
    for(int i=0;i<6;i++) {
        auto& W=S.Wheels[i];
        if(!bRuns || i>=Under.wheels || (bBike && i%2) || Car.load[i]<.1) { W.bOn=false; continue; }
        const double Beside=bBike?0.:Under.b[i];
        const FVector2D Q(P.x+Ahead.X*Under.a[i]+Side.X*Beside,P.y+Ahead.Y*Under.a[i]+Side.Y*Beside); const double Z=Car.ground[i];
        const FVector Here(Q.X,Q.Y,Z), Way=Here-W.At; const double Long=Way.Size2D();
        if(!W.bOn || Long>9.) { W.bOn=true; W.At=Here; W.Yaw=P.yaw; W.Strip=-1; W.Power=0.; continue; }
        const double Yaw=Long>.05?FMath::Atan2(Way.Y,Way.X):W.Yaw, Bend=FMath::Abs(Wrap(Yaw-W.Yaw));
        if(Long<.22 || (Long<.85 && Bend<.07)) continue;
        double Drawn=0., Soggy=0.; const EGround On=SpoorGround(Q.X,Q.Y,Z,Drawn,Soggy);
        const double Slide=Car.slide[i]; const bool bHard=On==EGround::Hard;
        // Out of a puddle, the sea or the mud he takes something with him, and leaves it on the road.
        const bool bWet=PuddleAt(Q.X,Q.Y,Z)>.25 || Terrain(Q.X,Q.Y)<-.02;
        W.Damp=bWet?1.:W.Damp*FMath::Exp(-Long/16.); W.Mud=On==EGround::Earth?1.:bHard?W.Mud*FMath::Exp(-Long/15.):W.Mud;
        const bool bRubber=bHard && Slide>.34 && Speed>2.5 && Game.weather.wet<.4 && W.Damp<.3;
        FInk Pen=Ink(On,Soggy,W.Damp,W.Mud); int Strip=FSporen::Tyre;
        if(bRubber) { Pen={FLinearColor(.011f,.011f,.012f),FMath::Clamp((Slide-.30)*1.7,0.,.86),.0,150.}; Strip=FSporen::Rubber; }
        else if(On==EGround::Grass) { Strip=Slide>.5?FSporen::Rut:FSporen::Grass; if(Slide>.5) Pen={FLinearColor(.12f,.083f,.045f),.75,0.,120.}; }
        else if(bHard && W.Mud<=.12) Strip=FSporen::Wet;
        else if(Slide>.55 && !bHard) Strip=FSporen::Rut;
        else if(bBike) Strip=FSporen::Narrow;
        else if(Tall>.44) Strip=FSporen::Coarse;
        // The front wheels only show where they do not run ahead of the rear ones.
        double Power=On==EGround::None?0.:Pen.Power; if(!bRubber && i<2 && !bBike && FMath::Abs(Car.steer)<.045 && Slide<.4) Power=0.;
        if(bHard && !bRubber && W.Damp<.06 && W.Mud<=.12) Power=0.;
        const double Half=Wide*(Strip==FSporen::Rut?.95:Strip==FSporen::Wet || Strip==FSporen::Rubber?.62:.74);
        const FVector Go(FMath::Cos(Yaw),FMath::Sin(Yaw),0.), Edge(-Go.Y*Half,Go.X*Half,0.); FVector Spot(Q.X,Q.Y,Drawn);
        // Across a slope both edges lie on the ground.
        const double Lean=FMath::Clamp((Surface(Q.X+Edge.X,Q.Y+Edge.Y)-Surface(Q.X-Edge.X,Q.Y-Edge.Y))*.5,-.2,.2);
        const FVector L=Spot-Edge-FVector(0.,0.,On==EGround::Hard?0.:Lean), R=Spot+Edge+FVector(0.,0.,On==EGround::Hard?0.:Lean);
        if(Strip!=W.Strip || W.Power<=.01) { W.L=FVector(W.At.X,W.At.Y,W.At.Z+(Drawn-Z))-Edge; W.R=FVector(W.At.X,W.At.Y,W.At.Z+(Drawn-Z))+Edge; W.Power=0.; }
        const double Tile=Long/(Half*16.), V1=W.V+Tile;
        if(Power>.01 || W.Power>.01) SpoorPiece(Strip,W.L,W.R,R,L,W.V,V1,Pen.Tint,W.Power,Power,Pen.Gloss,Pen.Life);
        W.V=FMath::Frac(V1); W.L=L; W.R=R; W.At=Here; W.Yaw=Yaw; W.Strip=Strip; W.Power=Power;
    }

    // ---- Shoes and paws.
    const bool bFoot=Game.active==Foot && !Game.Swimming() && !Game.skydive && !Game.chute && Game.rail.aboard<0;
    if(bFoot) SpoorWalk(S.Him,Me,Game.airborne || P.z>Game.Floor(P.x,P.y,P.z+.3)+.25,Speed<2.?.40:Speed<4.2?.62:.86,.085,FSporen::Shoe,.145,Terrain(P.x,P.y)<.25 && WaterTop(Me)>P.z+.03,P.yaw,Speed);
    else { if(Game.Swimming()) { S.Him.Damp=1.; S.Him.Mud=0.; } S.Him.Last=Me; S.Him.bUp=false; }
    if(const Pet& Pal=Game.pet; Pal.on && Pal.ride<0) {
        const FVector Here(Pal.x,Pal.y,Pal.z);
        if(Pal.where==Pet::Where::Walking) SpoorWalk(S.Dog,Here,false,.21,.065,FSporen::Paw,.105,false,Pal.yaw,1.);
        else { if(Pal.where==Pet::Where::Water) { S.Dog.Damp=1.; S.Dog.Mud=0.; } S.Dog.Last=Here; }
    }
    FlushSporen();

    // ---- Out of the water: it runs off him, and off his car.
    const bool bInWater=Game.Swimming() || (Game.Driving() && Terrain(P.x,P.y)<-.12 && WaterTop(Me)>P.z+.12);
    if(bInWater) S.Soaked=1.; else S.Soaked=FMath::Max(0.,S.Soaked-Dt/(Game.active==Foot?9.:6.));
    if(!bInWater && S.Soaked>0. && (bFoot || Game.Driving())) {
        S.Drip+=Dt*S.Soaked*S.Soaked*(bFoot?34.:90.);
        for(;S.Drip>1.;S.Drip-=1.) {
            const FVector From=bFoot?Me+FVector(Any(-.16,.16),Any(-.16,.16),Any(.15,1.05)):Me+Ahead*Any(-.48,.48)*Game.Ride().length+Side*(Any(0.,1.)<.5?-1.:1.)*Game.Ride().width*.49+FVector(0.,0.,Any(.25,.7));
            Fx.Emit(From,Ahead*Speed*.85+FVector(Any(-.2,.2),Any(-.2,.2),Any(-.4,.3)),FLinearColor(.80f,.92f,1.f,.85f),Mask::Drop,Any(.3,.6),Any(.006,.013),0.,9.8);
        }
    }

    // ---- Breath in the cold: one small cloud every time he breathes out, more often after running.
    const double Cold=FMath::Clamp(FMath::Max(Game.weather.white,Snowfield(P.x,P.y,P.z))*1.4-.25,0.,1.);
    if(Cold>.05 && bFoot && Game.Roof(P.x,P.y,P.z)>P.z+12.) {
        const double Rate=Speed>4.?.85:Speed>1.?.5:.33; S.Breath=FMath::Frac(S.Breath+Dt*Rate);
        if(S.Breath<.30 && Fx.Random.FRand()<Dt*26.) {
            const FVector Mouth=Me+Ahead*.17+FVector(0.,0.,1.03); const double Runs=FMath::Clamp((Speed-1.5)/3.,0.,1.);      // he runs on through it: then it hung between him and the lens, over his whole back
            auto& M=Fx.Emit(Mouth,Ahead*(.55+Speed*.9)+FVector(Any(-.08,.08),Any(-.08,.08),Any(.02,.14)),FLinearColor(.93f,.96f,1.f,float(.46*(1.-.72*Runs)*Cold*(1.-S.Breath*2.2))),Mask::Smoke,Any(.9,1.7)*(1.-.55*Runs),.045,.30*(1.-.4*Runs),-.05,Any(-.6,.6)); M.Drag=2.6; M.Wind=.5;
        }
    }

    // ---- The train: sparks from under the wheels when it brakes, and now and then a blue flash at the wire.
    for(const Train& Rail:Game.rail.trains) {
        if(Rail.speed<2.5) continue;
        const RailPoint Nose=RailAt(Rail.s); const double Far=FVector::Dist(FVector(Nose.x,Nose.y,Nose.z),Eye);
        if(Far>260.) continue;
        if(Rail.braking) {
            S.Sparks+=Dt*FMath::Min(70.,Rail.speed*5.)*(Far<120.?1.:.4);
            for(;S.Sparks>1.;S.Sparks-=1.) {
                const int Which=Fx.Random.RandRange(0,FMath::Min(2,Rail.cars)); const RailPoint At=RailAt(Rail.Middle(Which)+Any(-6.,6.)); const double D=Any(0.,1.)<.5?-1.:1.;
                const FVector Go(FMath::Cos(At.yaw),FMath::Sin(At.yaw),0.), Out(-Go.Y*D,Go.X*D,0.);
                auto& M=Fx.Emit(FVector(At.x,At.y,At.z+.10)+Out*.78,-Go*Any(-2.,Rail.speed*.35)+Go*Rail.speed*.55+Out*Any(.4,2.4)+FVector(0.,0.,Any(.2,2.4)),FLinearColor(1.f,.62f,.22f,1.f),Mask::Core,Any(.2,.6),Any(.010,.020),0.,9.8); M.Drag=.6;
            }
            if(Night>.3 && Fx.Random.FRand()<Dt*7.) { const RailPoint At=RailAt(Rail.Middle(0)); Flare(FVector(At.x,At.y,At.z+.4),FLinearColor(1.f,.55f,.2f),160.*Night,8.,.12); }
        }
        if(Rail.look==Train::Express && Rail.speed>8.) {
            S.Arc-=Dt; if(S.Arc<0.) {
                S.Arc=Any(4.,11.); const RailPoint At=RailAt(Rail.Middle(0)); const FVector Wire(At.x,At.y,At.z+5.1);
                for(int k=0;k<9;k++) { auto& M=Fx.Emit(Wire,FVector(Any(-2.,2.),Any(-2.,2.),Any(-1.,2.5)),FLinearColor(.55f,.75f,1.f,1.f),Mask::Glint,Any(.10,.35),Any(.05,.13),0.,7.); M.Drag=1.; }
                Fx.Emit(Wire,FVector::ZeroVector,FLinearColor(.45f,.65f,1.f,.8f),Mask::Glint,.12,.5,1.,0.);
                if(Night>.2) Flare(Wire,FLinearColor(.45f,.65f,1.f),700.*Night,26.,.14);
            }
        }
    }
}
