// What happens by itself, now and then, close to him: a whale that leaps, dolphins in a row, planes that draw a heart in the sky,
// balloons at sunrise, the fire engine that gives a salute of water, and the circus that walks through the old town. When, where
// and for how long is decided by Yule (IslandKerst.h), one at a time; this is what is seen and heard of it. The parts are built,
// hidden, by IslandWonders.inl. The whale and the dolphins swim in IslandCast.cpp with the others of their kind.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);

namespace wonder
{
using W=Yule::Wonder;
const FLinearColor Smoke[]={{1.f,.10f,.08f},{1.f,.62f,.06f},{.10f,.78f,.22f},{.12f,.42f,1.f},{.86f,.18f,.80f}};
double Ease(double A,double B,double X) { return FMath::SmoothStep(0.,1.,FMath::Clamp((X-A)/(B-A),0.,1.)); }

// The way of the parade over the old square: in by the western street, between the market and the houses, out by the eastern one.
struct FLeg { double X,Y,At; };
constexpr double Pace=1.72;
const TArray<FLeg>& Way()
{
    static const TArray<FLeg> Legs=[] {
        const double P[][2]={{-1136.,335.},{-1108.,335.},{-1098.,339.},{-1090.,344.5},{-1078.,346.},{-1030.,346.},{-1020.,342.},{-1010.,336.},{-1002.,335.},{-972.,335.}};
        TArray<FLeg> L; double Run=0.;
        for(int i=0;i<int(UE_ARRAY_COUNT(P));i++) { if(i) Run+=FMath::Sqrt(FMath::Square(P[i][0]-P[i-1][0])+FMath::Square(P[i][1]-P[i-1][1])); L.Add({P[i][0],P[i][1],Run}); }
        return L;
    }();
    return Legs;
}

// Half a heart, drawn at an even pace: U from the point below (0) to the notch above (1).
FVector2D Heart(double U)
{
    static const TArray<FVector2D> Line=[] {
        TArray<FVector2D> P; TArray<double> Far; constexpr int N=200;
        const auto At=[](double A) { return FVector2D(16.*FMath::Pow(FMath::Sin(A),3.),13.*FMath::Cos(A)-5.*FMath::Cos(2.*A)-2.*FMath::Cos(3.*A)-FMath::Cos(4.*A)); };
        for(int i=0;i<=N;i++) { const FVector2D Q=At(PI*(1.-double(i)/N)); Far.Add(i?Far.Last()+FVector2D::Distance(Q,P.Last()):0.); P.Add(Q); }
        TArray<FVector2D> Even; int k=0;
        for(int i=0;i<=60;i++) { const double Want=Far.Last()*i/60.; while(k<N-1 && Far[k+1]<Want) k++; Even.Add(FMath::Lerp(P[k],P[k+1],FMath::Clamp((Want-Far[k])/FMath::Max(1.e-6,Far[k+1]-Far[k]),0.,1.))); }
        return Even;
    }();
    const double F=FMath::Clamp(U,0.,1.)*60.; const int i=FMath::Min(59,int(F));
    return FMath::Lerp(Line[i],Line[i+1],F-i);
}
}

// Where somebody in the parade is who walks `Behind` metres after the first, `Flank` metres to the right of the middle.
FVector2D AIslandPilot::ParadeSpot(double Behind,double Flank,double& Yaw) const
{
    const auto& L=wonder::Way();
    const auto& N=Game.kerst.now;
    const double S=N.what==wonder::W::Circus?N.age*wonder::Pace-Behind:-1.;
    int i=0; while(i<L.Num()-2 && L[i+1].At<S) i++;
    const auto Spot=[&](double Q) { int k=0; while(k<L.Num()-2 && L[k+1].At<Q) k++; const double U=(Q-L[k].At)/(L[k+1].At-L[k].At); return FVector2D(FMath::Lerp(L[k].X,L[k+1].X,U),FMath::Lerp(L[k].Y,L[k+1].Y,U)); };
    const FVector2D A=Spot(S-.9), B=Spot(S+.9), Go=(B-A).GetSafeNormal();         // round the corners in a bow
    Yaw=FMath::Atan2(Go.Y,Go.X);
    return (A+B)*.5+FVector2D(-Go.Y,Go.X)*Flank;
}

void AIslandPilot::AnimateWonders(double Dt)
{
    using namespace wonder;
    using S=ESound;
    auto& V=Wonders;
    auto& Fx=Effects;
    // For the pictures and the films: wonder=1..7 in a list line starts one, wonderage= seconds along.
    if(const int Asked=int(IslandTune(TEXT("wonder"),0.)); Asked>0 && Asked<int(W::Count)) {
        const int From=int(IslandTune(TEXT("wonderage"),0.)), Key=Asked*1000+From+int(IslandTune(TEXT("atx"),0.)*7.+IslandTune(TEXT("aty"),0.)*13.)*9000;
        if(V.Asked!=Key) { V.Asked=Key; V.Wait=6; }                                        // first he has to stand in his place
        if(V.Wait>0 && --V.Wait==0) { KerstCalendar(); Game.kerst.Begin(Game,W(Asked)); Game.kerst.now.age=From; }
    } else V.Asked=0;
    const auto& N=Game.kerst.now;
    const Pose& P=Game.Player();
    const double T=Game.time, Age=N.age;
    const FVector Me(P.x,P.y,P.z), Eye=Camera->GetComponentLocation()*.01, Middle(N.x,N.y,N.z);
    const auto Any=[&](double A,double B) { return double(Fx.Random.FRandRange(float(A),float(B))); };
    const auto Heard=[&](const FVector& At,double Reach) { return FMath::Clamp(1.2-FVector::Dist(At,Eye)/Reach,0.,1.); };
    const auto Side=[&](const FVector& At) { return .7*FVector::DotProduct((At-Eye).GetSafeNormal(),Camera->GetRightVector()); };
    const auto Shown=[](USceneComponent* C,bool bOn) { if(C && C->IsVisible()!=bOn) C->SetVisibility(bOn,true); };
    const bool bFirst=N.what!=W::None && Game.kerst.happened!=V.Seen;
    if(bFirst) {
        V.Seen=Game.kerst.happened; V.Next=0.; V.Drive=0.; V.bToot=false; V.Blow=0.;
        for(auto& One:V.Trail) One.Reset();
        static const TCHAR* const Lines[]={TEXT(""),TEXT("dieren_walvis"),TEXT("dieren_dolfijn"),TEXT("moment_vliegshow"),TEXT("moment_ballonnen"),TEXT("moment_brandweer"),TEXT("moment_circus"),TEXT("sky_rainbow"),TEXT("")};
        if(N.what!=W::Santa) Voice.Say(Lines[int(N.what)],420.,8.,true);
        UE_LOG(LogTemp,Display,TEXT("ISLAND_WONDER %d at %.0f %.0f %.0f for %.0f s"),int(N.what),N.x,N.y,N.z,N.span);
    }

    // ---- The air show: five planes pass in an arrow with coloured smoke behind them, and two of them come back to draw a heart.
    const bool bPlanes=N.what==W::Planes;
    if(bPlanes || V.bPlanes) {
        V.bPlanes=bPlanes;
        const FVector Along(FMath::Cos(N.yaw),FMath::Sin(N.yaw),0.), Deep(-Along.Y,Along.X,0.), Up(0.,0.,1.);
        const auto Sees=[&](int k,double A,bool& bSmoke,FVector& At) {
            // Where plane k is at time A. The arrow first; plane 0 and 1 then come up from below for the two halves of the heart.
            constexpr double Fast=62., Cross=6.2, From=13.5, Draw=8.5, Big=4.1;
            bSmoke=false;
            if(A<12.5 || k>1) {
                const int Row=(k+1)/2; const double Wing=(k%2?-1.:1.)*Row*13.;
                At=Middle+Along*((A-Cross)*Fast-Row*15.)+Deep*Wing+Up*(14.*FMath::Sin(PI*FMath::Clamp(A/12.4,0.,1.))-18.);
                bSmoke=A>1.2 && A<11.6;
                return A<12.6;
            }
            const double U=(A-From)/Draw, Mirror=k?-1.:1.;
            const FVector2D H=Heart(U);
            At=Middle+Along*H.X*Mirror*Big+Up*H.Y*Big+Deep*Mirror*4.;
            if(U<0.) At=Middle+Up*(-17.*Big+(U*Draw)*34.)+Deep*Mirror*(4.+U*Draw*-6.)+Along*Mirror*U*Draw*-8.;
            if(U>1.) { const double After=(U-1.)*Draw; At+=Up*(-After*30.+After*After*9.)+Deep*Mirror*After*26.; }
            bSmoke=U>=0. && U<=1.;
            return U<2.3;
        };
        double Loud=0.; FVector Near=Middle;
        for(int k=0;k<5;k++) {
            auto* Root=V.Plane[k];
            if(!Root) continue;
            bool bSmoke=false,b2=false; FVector At,Soon;
            const bool bThere=bPlanes && Sees(k,Age,bSmoke,At) && Sees(k,Age+.08,b2,Soon);
            Shown(Root,bThere);
            if(!bThere) continue;
            const FVector Go=(Soon-At).GetSafeNormal();
            FRotator Turn=Go.Rotation();
            Turn.Roll=Age>12.5 && k<2?(k?-1.:1.)*70.*Ease(13.5,15.,Age):28.*FMath::Sin(Age*1.1+k)*Ease(9.5,12.,Age);
            Root->SetRelativeLocationAndRotation(At*100.,Turn);
            if(V.Prop[k]) V.Prop[k]->SetRelativeRotation(FRotator(0.,0.,FMath::Fmod(T*2100.+k*50.,360.)));
            auto& Line=V.Trail[k];
            if(bSmoke) { if(!Line.Num() || T-Line.Last().T>.11) Line.Add({At-Go*4.,T,Age>12.5?uint8(0):uint8(k)}); }
            else if(Line.Num() && !Line.Last().bEnd) Line.Last().bEnd=true;
            if(const double H=Heard(At,620.); H>Loud) { Loud=H; Near=At; }
        }
        if(Loud>0.) Sounds.Hold(S::plane_prop,.42*Loud,1.18);
        if(bPlanes && Age>22.2 && !V.bToot) { V.bToot=true; Sounds.Play(S::crowd_cheer,.35); Sounds.Play(S::magic_sparkle,.5); }
    }
    for(auto& Line:V.Trail) while(Line.Num() && T-Line[0].T>19.) Line.RemoveAt(0);

    // ---- Balloons, all colours, that go up together. When he toots they answer with a tongue of fire.
    const bool bUp=N.what==W::Balloons;
    if(bUp || V.bBalloons) {
        V.bBalloons=bUp;
        const FVector2D Wind(FMath::Cos(N.yaw),FMath::Sin(N.yaw));
        if(bUp && (Game.kerst.tooted<.1) && T>V.Blow+1.6 && FVector::Dist2D(Middle,Me)<620.) { V.Blow=T; Sounds.Play(S::kids_yay,.35,Side(Middle)); }
        double Loud=0.;
        for(int k=0;k<V.Balloon.Num();k++) {
            auto* Root=V.Balloon[k];
            const double A=Age-k*4.2, Ring=k*2.4+N.seed;
            const FVector2D Off(FMath::Cos(Ring)*(26.+k*13.),FMath::Sin(Ring)*(26.+k*13.));
            const bool bThere=bUp && A>0.;
            Shown(Root,bThere);
            if(!bThere) continue;
            const double Rise=.85*A-.7+.7*FMath::Exp(-A*1.2)+FMath::Square(FMath::Max(0.,Age-N.span*.62))*.03;
            const FVector2D Flat=FVector2D(N.x,N.y)+Off+Wind*(.55*A);
            const double Soil=FMath::Max(0.,Terrain(Flat.X,Flat.Y));
            const FVector At(Flat.X,Flat.Y,FMath::Max(Soil+.2,FMath::Max(0.,Terrain(N.x+Off.X,N.y+Off.Y))+Rise+3.*FMath::Sin(A*.13+k)));
            const double Size=1.25*FMath::Clamp((N.span-Age)*.5,0.001,1.)*(.35+.65*Ease(0.,3.2,A));
            Root->SetRelativeLocationAndRotation(At*100.,FRotator(1.4*FMath::Sin(T*.4+k*2.),FMath::RadiansToDegrees(Ring)+T*2.,1.4*FMath::Cos(T*.33+k)));
            Root->SetRelativeScale3D(FVector(Size));
            // The burner: now and then by itself, and all together when he asks for it.
            const double Beat=FMath::Fmod(T+k*3.7,9.); const bool bBurns=Beat<1.5 || (T-V.Blow>k*.12 && T-V.Blow<1.5+k*.12);
            if(bBurns) {
                V.Fires.Add({At+FVector(0.,0.,4.3*Size),Size});
                Loud=FMath::Max(Loud,Heard(At,380.));
            }
        }
        if(Loud>0.) Sounds.Hold(S::wind_fast,.5*Loud,.62);
    }

    // ---- The fire brigade: a door goes up, out comes the engine, and there is a salute of water in all colours.
    const bool bEngine=N.what==W::Engine;
    V.Hose=0.;
    if((bEngine || V.bEngine) && V.Engine.Root) {
        V.bEngine=bEngine;
        const FVector Door(StationX+15.6,StationY-11.9,Ground);
        const double Open=bEngine?Ease(0.,1.4,Age)*(1.-Ease(27.6,29.,Age)):0.;
        // The door itself goes up when the station has real ones.
        AIslandPilot::FGevel::FLeaf* Real=nullptr;
        for(auto& D:Gevel.Leaves) if(D.bUp && D.Nth==2) Real=&D;
        if(Real) Real->Want=bEngine && Open>.01?1.:-1.;
        Shown(V.Gate,!Real && Open>.01);
        if(V.Gate) V.Gate->SetRelativeScale3D(FVector(7.1,.06,FMath::Max(.01,5.7*Open))), V.Gate->SetRelativeLocation(FVector(Door.X,Door.Y+.1,Ground+.05+2.85*Open)*100.);
        // It waits for whoever stands in its way.
        const double Aim=Age<1.5?0.:Age<21.5?1.:0.;
        const double Nose=Door.Y-4.+V.Drive*16.5;
        const bool bBlocked=FMath::Abs(P.x-Door.X)<3.6 && P.y>Nose-6. && P.y<Nose+9. && FMath::Abs(P.z-Ground)<3.;
        if(!bBlocked) V.Drive=Approach(V.Drive,Aim,Dt*.30);
        const double Along=V.Drive*V.Drive*(3.-2.*V.Drive);
        const FVector At(Door.X,Door.Y-7.+Along*18.,Ground+.02);
        Shown(V.Engine.Root,bEngine && (Along>.02 || Age<4.));
        V.Engine.Root->SetRelativeLocationAndRotation(At*100.,FRotator(0.,90.,0.));
        for(int k=0;k<2;k++) if(V.Engine.Beacon[k]) V.Engine.Beacon[k]->SetVisibility(bEngine && Along>.02 && FMath::Frac(T*2.3+k*.5)<.5);
        if(bEngine) {
            const double H=Heard(At,210.);
            if(Age>1. && Age<8.5) Sounds.Hold(S::siren_nl,.34*H);
            if(Along>.03 && (Age<7. || Age>21.5)) Sounds.Hold(S::engine_truck,.3*H,.8+.4*Along);
            const double Jet=Ease(6.2,7.6,Age)*(1.-Ease(19.6,21.,Age));
            if(Jet>0. && Along>.9) {
                Sounds.Hold(S::water_hose,.5*Jet*Heard(At,90.));
                // Two bows of water that swing to and fro, every band of them another colour.
                static const FLinearColor Bow[]={{1.f,.28f,.24f},{1.f,.66f,.18f},{1.f,.95f,.35f},{.35f,.95f,.45f},{.30f,.72f,1.f},{.72f,.45f,1.f}};
                V.Hose=Jet; V.HoseSwing=.35*FMath::Sin(Age*.9); V.HoseAt=At+FVector(0.,-1.2,3.1);         // drawn in WonderSky
                V.Spill+=Dt*90.*Jet;
                while(V.Spill>1.) {
                    V.Spill-=1.;
                    // Fine spray that comes loose from the bows on their way down.
                    const int c=Fx.Random.RandRange(0,5); const double Way=Fx.Random.FRand()<.5?-1.:1., t=Any(.9,2.2), Up=10.6+c*.5;
                    Fx.Emit(V.HoseAt+FVector(Way*(5.6+c*.42)*t,2.2*V.HoseSwing*t,Up*t-4.9*t*t),FVector(Way*Any(3.,5.),2.2*V.HoseSwing+Any(-.6,.6),(Up-9.8*t)*.7),FMath::Lerp(Bow[c],FLinearColor::White,.45f).CopyWithNewOpacity(.4f),EIslandMask::Spray,Any(.6,1.1),Any(.16,.34),.4,1.,Any(-1.,1.));
                }
            }
            if(Age>21.2 && !V.bToot) { V.bToot=true; Sounds.Play(S::kids_yay,.5*H); }
        }
    }

    // ---- The circus. The people and the horses walk in IslandFolk.cpp; here are the elephant, the balls of the clowns and the paper snow.
    const bool bCircus=N.what==W::Circus;
    if(bCircus || V.bCircus) {
        TArray<FTransform> Beast, Balls[3];
        const double Whole=Way().Last().At;
        for(int i=0;i<V.Parade.Num();i++) {
            FFolk& F=Folk[V.Parade[i]];
            const double Run=Age*Pace-F.Parade;
            const double Size=bCircus?FMath::Clamp(FMath::Min(Run-1.,Whole-1.-Run)*.8,0.001,1.):.001;
            if(FMath::Abs(F.Size-Size*V.Sizes[i])>1.e-4) F.Size=Size*V.Sizes[i];
        }
        if(bCircus) {
            double Yaw=0.;
            const double Run=Age*Pace-V.Trunk;
            const FVector2D Spot=ParadeSpot(V.Trunk,0.,Yaw);
            const double Soil=Ground+.12, Size=FMath::Clamp(FMath::Min(Run-1.,Whole-1.-Run)*.8,0.,1.);
            const FVector At(Spot.X,Spot.Y,Soil), Out(FMath::Cos(Yaw),FMath::Sin(Yaw),0.);
            if(Size>.01) Beast.Add(FTransform(FRotator(0.,FMath::RadiansToDegrees(Yaw),0.),At*100.,FVector(1.82*Size)));
            // It trumpets when he comes near or toots, and blows paper snow out of its trunk.
            const double Far=FVector::Dist(At,Me);
            if(Size>.9 && T>V.Next && (Far<11. || ((Game.kerst.tooted<.1) && Far<45.))) {
                V.Next=T+((Game.kerst.tooted<.1)?3.:9.); V.Blow=T;
                Sounds.Play(S::elephant,.9*Heard(At,80.),Side(At));
            }
            const bool bBlows=T-V.Blow<1.1;
            static const FLinearColor Paper[]={{1.f,.16f,.14f},{1.f,.78f,.10f},{.16f,.80f,.30f},{.18f,.55f,1.f},{.95f,.35f,.85f}};
            if(Dt>0. && bBlows) for(int i=0;i<6;i++) Fx.Emit(At+Out*2.9+FVector(0.,0.,1.1),Out*Any(3.,6.)+FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(5.5,8.5)),Paper[Fx.Random.RandRange(0,4)],EIslandMask::Paper,Any(2.6,4.2),Any(.06,.11),.01,.35,Any(-6.,6.));
            if(Dt>0. && Fx.Random.FRand()<Dt*14.) {
                double Turn=0.; const FVector2D Over=ParadeSpot(Any(0.,24.),Any(-2.2,2.2),Turn);
                Fx.Emit(FVector(Over.X,Over.Y,Soil+Any(3.2,4.4)),FVector(Any(-.5,.5),Any(-.5,.5),Any(-.4,.2)),Paper[Fx.Random.RandRange(0,4)],EIslandMask::Paper,Any(3.,4.5),Any(.05,.09),.01,.12,Any(-5.,5.));
            }
            // The clowns juggle three balls each.
            for(int k:V.Clowns) {
                const FFolk& F=Folk[k];
                if(F.Size<.6) continue;
                const double Face=FMath::DegreesToRadians(F.Face); const FVector To(FMath::Cos(Face),FMath::Sin(Face),0.), Right(-To.Y,To.X,0.);
                for(int b=0;b<3;b++) {
                    const double U=FMath::Frac(T*.62+b/3.+k*.17), Half=FMath::Frac(U*2.); const bool bBack=U>=.5;
                    const FVector Q=FVector(F.Spot.X,F.Spot.Y,F.Height)+To*.52+Right*(bBack?-1.:1.)*FMath::Lerp(-.36,.36,Half)+FVector(0.,0.,1.12+3.4*Half*(1.-Half));
                    Balls[b].Add(FTransform(FQuat::Identity,Q*100.,FVector(1.)));
                }
            }
        }
        // Its walk is told in its own space, so here the mesh itself goes along and its one copy stands still in it.
        const TArray<FTransform> One(&FTransform::Identity,Beast.Num());
        KerstFlock(V.Elephant,TEXT("Olifant"),One,1,260.f,true);
        if(V.Elephant.Mesh && Beast.Num()) V.Elephant.Mesh->SetWorldTransform(Beast[0]);
        if(V.Elephant.Mesh && !V.Stride) {
            // It walks slower than a reindeer, on longer legs.
            V.Elephant.Mesh->SetCustomPrimitiveDataFloat(0,.62f); V.Elephant.Mesh->SetCustomPrimitiveDataFloat(1,.2f);
            const auto Names=V.Elephant.Mesh->GetMaterialSlotNames();
            for(int i=0;i<Names.Num();i++) if(Names[i].ToString().Contains(TEXT("rendier"))) if((V.Stride=V.Elephant.Mesh->CreateDynamicMaterialInstance(i))!=nullptr) V.Stride->SetScalarParameterValue(TEXT("Rate"),.72f);
        }
        static const TCHAR* const Names[]={TEXT("Jongleerbal1"),TEXT("Jongleerbal2"),TEXT("Jongleerbal3")};
        for(int b=0;b<3;b++) KerstFlock(V.Ball[b],Names[b],Balls[b],2,120.f,false);
        V.bCircus=bCircus;
    }
    // ---- The Kerstman himself: bells in the distance, across before him, round, over his head, and there is a present.
    const bool bSanta=N.what==W::Santa;
    if((bSanta || V.bSanta) && V.Santa.Root) {
        const bool bOn=bSanta && Age>.1;
        if(bSanta && !V.bSanta) V.bHoHo=false;
        V.bSanta=bSanta;
        Shown(V.Santa.Root,bOn);
        if(V.Lamp && V.Lamp->IsVisible()!=bOn) V.Lamp->SetVisibility(bOn);
        FFolk* Rider=Folk.IsValidIndex(V.Rider)?&Folk[V.Rider]:nullptr;
        if(Rider) Rider->Size=bOn?1.45:.001;
        if(bOn) {
            const auto Now=Yule::SantaAt(N,Age), Soon=Yule::SantaAt(N,Age+.25);
            const FVector At(Now.x,Now.y,Now.z);
            const double Bend=Wrap(Soon.yaw-Now.yaw)*4., Yaw=FMath::RadiansToDegrees(Now.yaw);
            const FRotator Lie(FMath::RadiansToDegrees(Now.pitch)*.8+1.5*FMath::Sin(Age*1.7),Yaw,FMath::Clamp(Bend*26.,-24.,24.));
            const FTransform Frame(Lie,At*100.,FVector(1.45));
            V.Santa.Root->SetWorldLocationAndRotation(At*100.,Lie);
            if(V.Lamp) {
                // Between him and the sleigh, so that the side that he sees is lit; at night it takes more than by day.
                const FVector To=(Eye-At).GetSafeNormal();
                V.Lamp->SetWorldLocation((At+To*7.5+FVector(0.,0.,3.4))*100.);
                V.Lamp->SetIntensity(float(FMath::Lerp(300.,2400.,Game.weather.Night())*FMath::Clamp(FMath::Square(FVector::Dist(At,Eye)/72.),.05,1.)));
            }
            for(int k=0;k<5;k++) if(auto* Deer=V.Santa.Deer[k]) {
                Deer->SetCustomPrimitiveDataFloat(0,1.f);
                const FVector Rest=Deer->GetRelativeLocation();
                Deer->SetRelativeLocation(FVector(Rest.X,Rest.Y,6.*FMath::Sin(T*5.2+k*1.3)));
            }
            for(int k=0;k<2;k++) if(V.Santa.Beacon[k]) V.Santa.Beacon[k]->SetVisibility(false);
            if(Rider) {
                const FVector Feet=Frame.TransformPosition(FVector(-262.,0.,50.))*.01;
                Rider->Spot=FVector2D(Feet.X,Feet.Y); Rider->Height=Feet.Z;
                // He looks down at him over the side, and straight ahead when he is right above.
                const double To=FMath::RadiansToDegrees(FMath::Atan2(Me.Y-At.Y,Me.X-At.X));
                Rider->Face=Yaw+FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,To),-80.,80.);
            }
            const double Loud=Heard(At,330.);
            if(Sounds.Has(S::sleigh_bells)) Sounds.Hold(S::sleigh_bells,.55*Loud,1.02);
            else if(T>=V.Next) { V.Next=T+.19; Sounds.Play(S::ding,.12*Loud,Side(At),2.6+Any(-.06,.06)); }
            if(Age>16.6 && !V.bHoHo) { V.bHoHo=true; Sounds.Play(S::hohoho,.95,Side(At)); }
            // Stars behind it all the way.
            static const FLinearColor Dyes[]={{1.f,.82f,.32f,1.f},{1.f,.93f,.68f,1.f},{1.f,.70f,.25f,1.f},{.75f,.88f,1.f,1.f},{1.f,.55f,.75f,1.f}};
            V.Spill+=Dt*150.;
            while(V.Spill>1.) {
                V.Spill-=1.;
                const bool bBig=Fx.Random.FRand()<.36f;
                Fx.Emit(Frame.TransformPosition(FVector(-505.,Any(-85.,85.),Any(8.,60.)))*.01+FVector(FMath::Cos(Now.yaw),FMath::Sin(Now.yaw),0.)*Any(-.7,0.),FVector(Any(-1.2,1.2),Any(-1.2,1.2),Any(-.6,.8)),
                    Dyes[Fx.Random.RandRange(0,4)],bBig?EIslandMask::Halo:EIslandMask::Core,Any(1.8,3.6),bBig?Any(.45,1.1):Any(.09,.22),-.03,.5,Any(-3.,3.));
            }
        }
    }
    // The rainbow itself is in the sky (IslandWeather.cpp); at its beginning something tinkles.
    if(N.what==W::Rainbow && bFirst) Sounds.Play(S::magic_sparkle,.55,0.,.8);
}

// The coloured smoke of the planes and the fire under the balloons: drawn with everything else that hangs in the sky.
void AIslandPilot::WonderSky(const FVector& EyeM,double Day)
{
    using namespace wonder;
    auto& V=Wonders;
    const double T=Game.time;
    for(auto& Line:V.Trail) for(int i=1;i<Line.Num();i++) {
        const auto &A=Line[i-1],&B=Line[i];
        if(A.bEnd) continue;
        const auto Look=[&](const FPuff& Q,FVector& Across,FLinearColor& C) {
            const double Old=T-Q.T, Wide=1.7+.75*FMath::Min(Old,9.);
            Across=FVector::CrossProduct(B.At-A.At,Q.At-EyeM).GetSafeNormal()*Wide;
            C=Smoke[Q.Dye]*float(.12+.95*Day); C.A=float(.86*FMath::Min(1.,Old*2.5)*Ease(19.,11.,Old));
            return Q.At+FVector(FMath::Sin(Q.T*3.)*.05,0.,-.05)*Old;
        };
        FVector Xa,Xb; FLinearColor Ca,Cb;
        const FVector Pa=Look(A,Xa,Ca), Pb=Look(B,Xb,Cb);
        Heavens.Rain.Quad(Pa-Xa,Pa+Xa,Pb+Xb,Pb-Xb,Ca,Cb,EIslandMask::Trail);
    }
    const FVector Right=Camera->GetRightVector(), Up=Camera->GetUpVector();
    for(const auto& F:V.Fires) {
        const double R=.55*F.Size*(1.+.2*FMath::Sin(T*41.)), Far=FVector::Dist(F.At,EyeM);
        const FVector X=Right*R, Y=Up*R*2.4;
        Heavens.Shine.Quad(F.At-X-Y*.3,F.At+X-Y*.3,F.At+X*.4+Y,F.At-X*.4+Y,FLinearColor(1.f,.72f,.25f,1.f),FLinearColor(1.f,.35f,.08f,.2f),EIslandMask::Halo);
        const FVector Gx=Right*(3.6*F.Size+Far*.012), Gy=Up*(3.6*F.Size+Far*.012);
        Heavens.Shine.Quad(F.At-Gx-Gy,F.At-Gx+Gy,F.At+Gx+Gy,F.At+Gx-Gy,FLinearColor(1.f,.55f,.2f,.42f),FLinearColor(1.f,.55f,.2f,.42f),EIslandMask::Halo);
    }
    V.Fires.Reset();
    // The salute of the fire brigade: two bows of water, and in each of them all the colours beside each other.
    if(V.Hose>.02) {
        static const FLinearColor Bands[]={{1.f,.20f,.16f},{1.f,.58f,.12f},{1.f,.92f,.28f},{.25f,.92f,.38f},{.22f,.62f,1.f},{.64f,.36f,1.f}};
        for(double Way:{-1.,1.}) for(int b=0;b<6;b++) {
            const FVector Go(Way*(5.6+b*.42),2.2*V.HoseSwing,10.6+b*.5);
            constexpr int Bits=22; const double Whole=2.3*V.Hose;
            FVector Was=V.HoseAt, Wax=FVector::ZeroVector; FLinearColor Wac=Bands[b]*float(.25+.85*Day); Wac.A=.75f;
            for(int i=1;i<=Bits;i++) {
                const double t=Whole*i/Bits;
                const FVector P=V.HoseAt+Go*t-FVector(0.,0.,4.9*t*t);
                const double Wide=.10+.085*t+.02*FMath::Sin(T*17.+i*1.3+b);
                const FVector X=FVector::CrossProduct(P-Was,P-EyeM).GetSafeNormal()*Wide;
                FLinearColor C=Bands[b]*float((.25+.85*Day)*(.88+.24*FMath::Sin(T*21.-i*1.9+b*2.))); C.A=float(.75*(1.-.8*FMath::Square(double(i)/Bits)));
                if(i==1) Wax=X;
                Heavens.Rain.Quad(Was-Wax,Was+Wax,P+X,P-X,Wac,C,EIslandMask::Trail);
                Was=P; Wax=X; Wac=C;
            }
        }
    }
}
