// The sea, seen from within. Once the camera goes under, the surface turns into a bright roof,
// the light goes blue and dances over the bottom, and coral and weed grow wherever he swims.
// Also the glass he looks through: drops after a dive, streaks at high speed, the veil after a jump.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Async/ParallelFor.h"
#include "ProceduralMeshComponent.h"
#include "IslandTochtHol.h"

double IslandTune(const TCHAR* Key,double Value);      // IslandWeather.cpp: a list of pictures may turn it
using namespace island;

namespace
{
double Dice(uint32 V) { V^=V>>16; V*=0x7feb352du; V^=V>>15; V*=0x846ca68bu; V^=V>>16; return (V&0xffffff)/16777216.; }
double SeaRise(double A,double B,double X) { const double T=FMath::Clamp((X-A)/(B-A),0.,1.); return T*T*(3.-2.*T); }
double Rise(double A,double B,double X) { const double T=FMath::Clamp((X-A)/(B-A),0.,1.); return T*T*(3.-2.*T); }
constexpr double SeaCell=7.;
// Corals, weed, shells and stars: how many of each fit into one square.
constexpr int SeaRoom[8]={3,3,2,2,2,7,2,2};

// The sheet that moves: points a metre apart round him, then two, four and eight, all on the corners of the still
// sheets where those have any. Half of it, from the middle outwards.
constexpr int SeaHalf=64;
double SeaStep(int I) { return I<16?1.:I<32?2.:I<44?4.:8.; }
struct FSeaLine { double At[SeaHalf*2+1],Fine[SeaHalf*2+1]; FSeaLine() {
    double X=0.;
    for(int i=0;i<=SeaHalf;i++) {
        At[SeaHalf+i]=X; At[SeaHalf-i]=-X;
        Fine[SeaHalf+i]=Fine[SeaHalf-i]=2.2*SeaStep(i);
        X+=SeaStep(i);
    }
} };
const FSeaLine& SeaLine() { static const FSeaLine Line; return Line; }
// Where a place lies between the corners of the still sheets: every eight metres in the middle of the world, 24 further out.
double SeaIndex(double X,int Count) { const double A=FMath::Abs(X); return (X<0.?-1.:1.)*(A<896.?A/8.:112.+(A-896.)/24.)+(Count-1)/2; }
}

double AIslandPilot::LaceTop(double X,double Y) const
{
    const auto& S=Ocean;
    constexpr int Side=SeaHalf*2+1;
    if(!S.bMoving || S.Lace.Num()!=Side*Side) return 0.;
    const auto Place=[](double A) {
        const double B=FMath::Abs(A),I=B<16.?B:B<48.?16.+(B-16.)*.5:B<96.?32.+(B-48.)*.25:44.+(B-96.)*.125;
        return FMath::Clamp(SeaHalf+(A<0.?-I:I),0.,Side-1.001);
    };
    const double U=Place(X-S.Middle.X),V=Place(Y-S.Middle.Y);
    const int I=int(U),J=int(V),K=J*Side+I;
    const double Fu=U-I,Fv=V-J,A=S.Lace[K],D=S.Lace[K+Side+1];
    // The two triangles of a square, cut the way the sheet cuts them.
    return Fu>Fv?A+(S.Lace[K+1]-A)*Fu+(D-S.Lace[K+1])*Fv:A+(S.Lace[K+Side]-A)*Fv+(D-S.Lace[K+Side])*Fu;
}

void AIslandPilot::LayFoam(USceneComponent* Foam,double X,double Y,double Yaw,double Along,double Aside)
{
    Ocean.Trails.Add({Foam,X,Y,Yaw,Along,Aside});
}

void AIslandPilot::DrapeFoam()
{
    for(const auto& L:Ocean.Trails) {
        L.Foam->SetRelativeLocationAndRotation(FVector(L.X*100.,L.Y*100.,6.+7.*FMath::Clamp(L.Along-1.,0.,1.5)),FRotator(0.,FMath::RadiansToDegrees(L.Yaw),0.));
        L.Foam->SetRelativeScale3D(FVector(L.Along,L.Aside,1.));
        auto* Net=Cast<UProceduralMeshComponent>(L.Foam);
        if(!Net || FVector2D::Distance(FVector2D(L.X,L.Y),Ocean.Middle)>190.) continue;
        TArray<FVector> Pts;
        Pts.Reserve((FoamLong+1)*(FoamWide+1));
        const double C=FMath::Cos(L.Yaw),S=FMath::Sin(L.Yaw);
        const bool Close=FVector2D::Distance(FVector2D(L.X,L.Y),Ocean.Middle)<45.;
        for(int n=0;n<=FoamLong;n++) for(int k=0;k<=FoamWide;k++) {
            const double A=2.6-41.*n/FoamLong,B=-11.+22.*k/FoamWide;
            const double X=L.X+(A*C*L.Along-B*S*L.Aside),Y=L.Y+(A*S*L.Along+B*C*L.Aside);
            double Z=LaceTop(X,Y);
            // Close by it takes the highest of what lies round each point: a steep little wave would stick through it.
            // Behind a long boat the points lie two metres and more apart: there it looks twice as close, and lies a hand higher.
            if(Close) for(int Ring=L.Along>1.3?2:1;Ring>0;Ring--) for(int m=0;m<9;m++) if(m!=4) {
                const double U=(Ring>1?.95:.5)*(m%3-1)*L.Along,V=(Ring>1?.95:.5)*(m/3-1)*L.Aside;
                Z=FMath::Max(Z,LaceTop(X+U*C-V*S,Y+U*S+V*C));
            }
            Pts.Add(FVector(A*100.,B*100.,Z*100.));
        }
        static const TArray<FVector> None; static const TArray<FVector2D> Flat; static const TArray<FLinearColor> Bare; static const TArray<FProcMeshTangent> Plain;
        Net->UpdateMeshSection_LinearColor(0,Pts,None,Flat,Bare,Plain,false);
    }
    Ocean.Trails.Reset();
}

// The sea he sails on is the sea he sees: the sheet takes its heights from the same sum as the boats (IslandHull.cpp).
// It only exists near the water and not too high above it. The far sea stays flat, and the waves die out towards it.
void AIslandPilot::UpdateSwell(const FVector& Eye)
{
    auto& S=Ocean;
    if(!S.Moving || !S.Still.Num()) return;
    const FSeaLine& Line=SeaLine();
    constexpr int Side=SeaHalf*2+1;
    const double Half=Line.At[Side-1];
    const Pose& P=Game.Player();
    // Round him, or round the photographer when he is elsewhere.
    const bool Near=FVector2D::Distance(FVector2D(Eye.X,Eye.Y),FVector2D(P.x,P.y))<90.;
    const FVector2D Want=Near?FVector2D(P.x,P.y):FVector2D(Eye.X,Eye.Y);
    const double High=Near?FMath::Min(Eye.Z,P.z+30.):Eye.Z;
    bool Wet=High<240. && !S.bUnder;
    if(Wet) {
        // Only with water nearby. It comes up and dies down in a second or two, far enough away for nobody to see it.
        bool Any=false;
        const double Wide=S.bMoving?95.:80.;
        for(int j=-2;j<=2 && !Any;j++) for(int i=-2;i<=2 && !Any;i++) Any=CoastAt(Want.X+i*Wide,Want.Y+j*Wide).near>0.;
        const double Dt=FMath::Clamp(Game.time-S.Clock,0.,.1);
        const bool Jumped=FVector2D::Distance(Want,S.Was)>60.;
        S.Rise=Jumped?(Any?1.:0.):Approach(S.Rise,Any?1.:0.,Dt*.7);
        Wet=Any || S.Rise>0.;
    } else S.Rise=High<240.?1.:0.;
    S.Clock=Game.time; S.Was=Want;
    if(Wet!=S.bMoving) { S.bMoving=Wet; S.Moving->SetVisibility(Wet); if(!Wet) S.Middle.X=1.e9; }
    // The still sheets go down under the moving one, and come up again where it has left.
    const FVector2D Low=Wet?Want:FVector2D(1.e9,0.);
    if(FMath::Abs(Low.X-S.Low.X)>24. || FMath::Abs(Low.Y-S.Low.Y)>24.) {
        S.Low=Low;
        const double Deep=Half-34.;
        for(auto& Tile:S.Still) {
            const FBox2D Touch=Tile.Box.ExpandBy(1.);
            bool Changed=false;
            const bool Can=Touch.Intersect(FBox2D(Low-FVector2D(Half),Low+FVector2D(Half)));
            for(auto& V:Tile.P) {
                const double X=V.X*.01,Y=V.Y*.01,Cx=Tile.Cell>0.?Tile.Cell:FMath::Abs(X)<895.?8.:24.,Cy=Tile.Cell>0.?Tile.Cell:FMath::Abs(Y)<895.?8.:24.;
                const double Z=Can && FMath::Abs(X-Low.X)+Cx<Deep && FMath::Abs(Y-Low.Y)+Cy<Deep?-500.:0.;
                if(V.Z!=Z) { V.Z=Z; Changed=true; }
            }
            static const TArray<FVector> None; static const TArray<FVector2D> Flat; static const TArray<FLinearColor> Bare; static const TArray<FProcMeshTangent> Plain;
            if(Changed) Tile.Sheet->UpdateMeshSection_LinearColor(0,Tile.P,None,Flat,Bare,Plain,false);
        }
    }
    if(!Wet) return;
    if(!S.Faces.Num()) {
        S.P.SetNumUninitialized(Side*Side); S.N.SetNumUninitialized(Side*Side); S.UV.SetNumUninitialized(Side*Side); S.Know.SetNumUninitialized(Side*Side); S.Lace.SetNumUninitialized(Side*Side); S.Lean.SetNum(Side*Side);
        S.Faces.Reserve(SeaHalf*SeaHalf*24);
        for(int j=1;j<Side;j++) for(int i=1;i<Side;i++) { const int A=j*Side+i; S.Faces.Append({A-Side-1,A-1,A,A-Side-1,A,A-Side}); }
    }
    const FVector2D Middle(FMath::RoundToDouble(Want.X/8.)*8.,FMath::RoundToDouble(Want.Y/8.)*8.);
    const bool Moved=Middle!=S.Middle;
    // Water further off than a street or two: a third of the pictures is enough for it.
    if(!Moved && S.P.Num() && GFrameCounter%3) {
        bool Beside=false;
        for(int j=-1;j<=1 && !Beside;j++) for(int i=-1;i<=1 && !Beside;i++) Beside=CoastAt(Want.X+i*65.,Want.Y+j*65.).near>0.;
        if(!Beside) return;
    }
    S.Middle=Middle;
    const double Calm=(1.-SeaRise(130.,240.,High))*S.Rise;
    // What lies in the water near him keeps it out: nothing washes over the floor of a boat.
    struct FHullBox { FVector2D At,Way; double Long,Wide,Z,Nose,Heel; };
    TArray<FHullBox,TInlineAllocator<12>> Dry;
    const auto Float=[&](const Pose& V,double Length,double Width) {
        if(Dry.Num()<12 && FMath::Abs(V.x-Middle.X)<90. && FMath::Abs(V.y-Middle.Y)<90.) {
            // The deck of a ship lies well above the water: there the sea may come up along its side.
            Dry.Add({FVector2D(V.x,V.y),FVector2D(FMath::Cos(V.yaw),FMath::Sin(V.yaw)),Length*.47,Width*.43,V.z-Afloat+(Length>22.?.85:Length>13.?.2:-.12),FMath::Sin(V.pitch),FMath::Sin(V.bank)});
        }
    };
    for(int i=1;i<VehicleCount;i++) if(Game.present[i] && Game.KindOf(Vehicle(i))==Kind::Boat && Game.fleet[i].z<9. && Game.fleet[i].z>-1.) Float(Game.fleet[i],Game.Ride(Vehicle(i)).length,Game.Ride(Vehicle(i)).width);
    ParallelFor(Side,[&](int32 J) {
        const double Y=Middle.Y+Line.At[J];
        for(int i=0;i<Side;i++) {
            const int K=J*Side+i;
            const double X=Middle.X+Line.At[i],Far=FMath::Max(FMath::Abs(Line.At[i]),FMath::Abs(Line.At[J]));
            if(Moved) {
                const double U=FMath::Clamp(SeaIndex(X,S.Across),0.,S.Across-1.001),V=FMath::Clamp(SeaIndex(Y,S.Down),0.,S.Down-1.001);
                const int A=int(U),B=int(V),C=B*S.Across+A;
                const double Fu=U-A,Fv=V-B;
                const auto Mix=[&](const TArray<float>& F) { return (F[C]*(1.-Fu)+F[C+1]*Fu)*(1.-Fv)+(F[C+S.Across]*(1.-Fu)+F[C+S.Across+1]*Fu)*Fv; };
                S.UV[K]=FVector2D(X*.01,Y*.01); S.Know[K]=FVector2D(Mix(S.Depth),Mix(S.Shore));
            }
            const double Fade=Calm*(1.-SeaRise(Half-112.,Half-40.,Far));
            Swell W;
            if(Fade>0. && S.Know[K].X>-1.9) W=Game.Surf(X,Y,FMath::Max(Line.Fine[i],Line.Fine[J]));
            double Z=W.z*Fade+.015;
            const double Free=Z;
            bool Aboard=false;
            for(const FHullBox& D:Dry) {
                const double Dx=X-D.At.X,Dy=Y-D.At.Y,Along=Dx*D.Way.X+Dy*D.Way.Y,Aside=Dy*D.Way.X-Dx*D.Way.Y;
                // Round a hull that has dived into it the water stands up like the side of a bowl: the points are a metre apart.
                const double Out=FMath::Max(FMath::Abs(Along)-D.Long,FMath::Abs(Aside)-D.Wide);
                Aboard|=Out<.1;
                if(Out<3.) Z=FMath::Min(Z,D.Z+FMath::Clamp(Along,-D.Long,D.Long)*D.Nose-FMath::Clamp(Aside,-D.Wide,D.Wide)*D.Heel+FMath::Max(0.,Out)*.55);
            }
            S.P[K]=FVector(X*100.,Y*100.,Z*100.);
            S.Lace[K]=float(Aboard?Z:Free);
            S.N[K]=FVector(-W.sx*Fade,-W.sy*Fade,1.).GetSafeNormal();
            S.Lean[K]=FProcMeshTangent(FVector(1.,0.,W.sx*Fade).GetSafeNormal(),false);
        }
    });
    static const TArray<FVector2D> Flat; static const TArray<FLinearColor> Bare;
    if(S.Moving->GetNumSections()==0) {
        S.Moving->CreateMeshSection_LinearColor(0,S.P,S.Faces,S.N,S.UV,S.Know,Flat,Flat,Bare,S.Lean,false,false);
        S.Moving->SetMaterial(0,S.Still[0].Sheet->GetMaterial(0));
    } else if(Moved) S.Moving->UpdateMeshSection_LinearColor(0,S.P,S.N,S.UV,S.Know,Flat,Flat,Bare,S.Lean,false);
    else S.Moving->UpdateMeshSection_LinearColor(0,S.P,S.N,Flat,Flat,Flat,Flat,Bare,S.Lean,false);
}

void AIslandPilot::UpdateSea(double Dt)
{
    auto& S=Ocean;
    auto& H=Heavens;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const double T=Game.time, Day=Game.weather.Daylight();
    const double Top=Eye.Z<3.?WaterTop(Eye):0.;
    const bool Inside=Eye.Z<Top+(S.bUnder?.04:-.04) && Terrain(Eye.X,Eye.Y)<0. && Waters.Num()>0 && !tocht::hol::Droog(Eye.X,Eye.Y,Eye.Z);      // but for the hall of the treasure, which is dry
    if(Inside!=S.bUnder) {
        S.bUnder=Inside;
        for(auto* Each:Waters) Each->SetVisibility(!Inside);
        S.Roof->SetVisibility(Inside);
        for(auto* Each:S.Above) Each->SetVisibility(!Inside);
        H.Clouds->SetVisibility(!Inside);
        H.Sun->SetLightFunctionMaterial(Inside?Caustic.Get():nullptr);
        H.Haze->SetFogHeightFalloff(Inside?.001f:.065f);
        H.Haze->SetVolumetricFogAlbedo(Inside?FColor(120,215,235):FColor::White);
        H.Sun->SetVolumetricScatteringIntensity(Inside?3.2f:1.6f);
        H.Haze->SetFogMaxOpacity(1.f);
        if(!Inside && Dt>0.) S.Wet=1.;
        if(Dt>0.) { Sounds.Play(Inside?ESound::dive_in:ESound::surface_up,.7); if(Inside) Sounds.Play(ESound::bubbles,.5); }
        if(Inside) for(int i=0;i<46;i++)
            Effects.Emit(Eye+Camera->GetForwardVector()*2.+Effects.Random.VRand()*1.7,FVector(Effects.Random.FRandRange(-.6f,.6f),Effects.Random.FRandRange(-.6f,.6f),-.4),
                FLinearColor(.8f,.97f,1.f,.55f),EIslandMask::Drop,Effects.Random.FRandRange(.5f,1.3f),Effects.Random.FRandRange(.02f,.09f),.01,-5.);
    }
    S.Under=Approach(S.Under,Inside?1.:0.,Dt*5.);
    if(Inside) {
        // Clear warm water: green-blue near the top, bluer and darker further down, and he sees fifty metres of it.
        const double Deep=Rise(0.,26.,-Eye.Z), Light=.05+.95*Day*(1.-.35*Game.weather.cover);
        const FLinearColor Sea=FMath::Lerp(FLinearColor(.045f,.4f,.47f),FLinearColor(.008f,.13f,.33f),float(Deep))*float(Light*IslandTune(TEXT("seaglow"),1.));
        H.Haze->SetFogInscatteringColor(Sea);
        H.Haze->SetDirectionalInscatteringColor(FLinearColor(.12f,.42f,.42f)*float(Light*(1.-.6*Deep)));
        H.Haze->SetFogDensity(float(IslandTune(TEXT("murk"),.2)+.08*Game.weather.rain));
        H.Haze->SetSecondFogDensity(0.f); H.Haze->SetFogHeightFalloff(.001f);
        H.Haze->SetStartDistance(300.f);
        H.Haze->SetVolumetricFogExtinctionScale(float(IslandTune(TEXT("shafts"),.3)));
        // Low sunlight comes in from the side: then the whole sea would light up white.
        const double Steep=Rise(.1,.55,Game.weather.Sun());
        H.Sun->SetVolumetricScatteringIntensity(float(FMath::Lerp(.5,3.2,Steep)));
        // The net of light only takes light away, so the sun shines harder down here.
        H.Sun->SetIntensity(H.Sun->Intensity*float(FMath::Lerp(1.,IslandTune(TEXT("divesun"),1.9),Steep)));
        if(auto* Mirror=Cast<UMaterialInstanceDynamic>(S.Roof->GetMaterial(0))) { const FVector To=-H.Sun->GetForwardVector(); Mirror->SetVectorParameterValue(TEXT("SunAt"),FLinearColor(float(To.X),float(To.Y),float(To.Z),float(Steep))); }
        S.Roof->SetRelativeLocation(FVector(Eye.X*100.,Eye.Y*100.,Top*100.));
        // Tiny things drift by, so that he feels that he is moving.
        S.Breath+=Dt*34.;
        for(;S.Breath>1.;S.Breath-=1.) {
            const FVector At=Eye+Camera->GetForwardVector()*Effects.Random.FRandRange(1.5f,8.f)+Effects.Random.VRand()*Effects.Random.FRandRange(.5f,4.f);
            if(At.Z<-.1) Effects.Emit(At,Effects.Random.VRand()*.12,FLinearColor(.75f,.95f,1.f,float(.34*Light)),EIslandMask::Halo,3.2,Effects.Random.FRandRange(.006f,.02f),0.,0.);
        }
    }
    if(Game.Swimming()) {
        const double Depth=Game.Under(), Speed=FMath::Abs(P.speed);
        const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Ahead.Y,Ahead.X,0.);
        const FVector Body(P.x,P.y,P.z+1.05);
        if(Depth>.3) {
            // A string of bubbles from his mouth, in puffs, and a few from his flippers.
            S.Bubble+=Dt;
            const bool Breathes=FMath::Fmod(T,2.7)<.75;
            if(Breathes && !S.bPuff) Sounds.Play(ESound::bubbles,.16+.1*Dice(uint32(T)),0.,.85+.4*Dice(uint32(T*3.)));
            S.bPuff=Breathes;
            for(;S.Bubble>.055;S.Bubble-=.055) if(Breathes || Dice(uint32(T*90.))<.12*Speed) {
                const FVector From=Breathes?Body+Ahead*.35+FVector(0.,0.,.1):Body-Ahead*.7;
                Effects.Emit(From+Effects.Random.VRand()*.07,Ahead*Speed*.4+FVector(Effects.Random.FRandRange(-.2f,.2f),Effects.Random.FRandRange(-.2f,.2f),.7),
                    FLinearColor(.82f,.97f,1.f,.62f),EIslandMask::Drop,Effects.Random.FRandRange(1.1f,2.1f),Effects.Random.FRandRange(.014f,.045f),.012,-1.3);
            }
        } else if(Speed>.5) {
            // At the surface: foam at his feet, and a splash with every stroke.
            S.Bubble+=Dt*(2.+Speed*5.);
            for(;S.Bubble>1.;S.Bubble-=1.) {
                Effects.Emit(FVector(P.x,P.y,Game.crest+.06)-Ahead*Effects.Random.FRandRange(.75f,1.15f)+Side*Effects.Random.FRandRange(-.2f,.2f),Ahead*Speed*.25+FVector(Effects.Random.FRandRange(-.4f,.4f),Effects.Random.FRandRange(-.4f,.4f),Effects.Random.FRandRange(.8f,1.3f+.3f*float(Speed))),
                    FLinearColor(.9f,.98f,1.f,.6f),EIslandMask::Spray,.5,.12,.5,6.);
                Effects.Emit(FVector(P.x,P.y,Game.crest+.03)-Ahead*1.1+Side*Effects.Random.FRandRange(-.3f,.3f),Ahead*-.2,FLinearColor(.92f,.99f,1.f,.4f),EIslandMask::Foam,1.5,.16,.35,.0);
            }
            const double Beat=Game.paddle*2.;
            if(int(Beat)!=int(S.Stroke)) {
                const double Hand=int(Beat)%2?1.:-1.;
                for(int i=0;i<9;i++) Effects.Emit(FVector(P.x,P.y,Game.crest+.05)+Ahead*.75+Side*Hand*.3,Ahead*Speed*.6+Effects.Random.VRand()*.7+FVector(0.,0.,1.5),FLinearColor(.9f,.98f,1.f,.7f),EIslandMask::Drop,.5,Effects.Random.FRandRange(.015f,.04f),.0,8.);
                Sounds.Play(ESound::swim_stroke,.3+.2*Speed/5.8,Hand*.3,.9+.25*Dice(uint32(Beat)));
            }
            S.Stroke=Beat;
        }
    }
    UpdateSwell(Eye);
    DrapeFoam();
    PlantBed(Eye);
    // The glass.
    S.Wet=FMath::Max(0.,S.Wet-Dt*.3);
    if(Lens) {
        const Kind Craft=Game.KindOf(Game.active);
        const double Speed=FMath::Abs(P.speed), Limit=Craft==Kind::Car?1.:Craft==Kind::Boat?.75:Craft==Kind::Walk?0.:1.7;
        const double Streak=Limit>0.?Rise(26.*Limit,78.*Limit,Speed)*.55+.5*FMath::Max(Game.boost,Game.padBoost>0.?1.:0.)*Rise(8.,20.,Speed):Game.skydive?.6:0.;
        S.Deep+=(Streak-S.Deep)*(1.-FMath::Exp(-Dt*4.));
        const bool Open=Game.active==Foot || Craft==Kind::Boat;
        const double Shower=Inside || InMenu()?0.:Game.weather.rain*(Open?.17:.09);      // a few drops: he has to see where he goes
        Lens->SetScalarParameterValue(TEXT("Under"),float(S.Under));
        Lens->SetScalarParameterValue(TEXT("Wet"),float(Inside?0.:FMath::Max(S.Wet,Shower)));
        // The glass draws the picture six times over, each a little larger. At full strength those stood up to 44 points apart
        // on a wide screen, so that a ship or a house at the edge showed up six times. This close together they run into each
        // other, and the camera's own blur does the rest.
        Lens->SetScalarParameterValue(TEXT("Rush"),float(InMenu() || bPhoto?0.:S.Deep*.25));
        double Veil=Globe.Veil.Dark();
        const FLinearColor Tint(.01f,.02f,.06f);
        if(bFilm) Veil=FMath::Max(Veil,1.-Rise(0.,.55,Cinema.Time));
        Lens->SetScalarParameterValue(TEXT("Cover"),float(Veil));
        Lens->SetVectorParameterValue(TEXT("Tint"),Tint);
    }
}

// A garden on the bottom that travels along with him, the same for every visit.
void AIslandPilot::PlantBed(const FVector& Eye)
{
    auto& S=Ocean;
    if(!S.Bed[0]) return;
    constexpr int Side=FSea::Side, Kinds=FSea::Kinds;
    if(!S.bReady) {
        S.bReady=true;
        for(int k=0;k<Kinds;k++) {
            TArray<FTransform> Away; Away.Init(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001)),Side*Side*SeaRoom[k]);
            S.Bed[k]->ClearInstances(); S.Bed[k]->AddInstances(Away,false,false);
            S.Bed[k]->SetVisibility(false);
        }
        for(auto& Each:S.At) Each=FIntPoint(MAX_int32,0);
    }
    const bool Near=Eye.Z<28. && Terrain(Eye.X,Eye.Y)<6.;
    if(Near!=S.bBed) { S.bBed=Near; for(auto* Each:S.Bed) Each->SetVisibility(Near); }
    if(!Near) return;
    const int Cx=FMath::FloorToInt(Eye.X/SeaCell), Cy=FMath::FloorToInt(Eye.Y/SeaCell);
    const auto Wrap2=[](int V) { return ((V%Side)+Side)%Side; };
    TArray<FTransform> Beds[Kinds];
    for(int j=-Side/2;j<=Side/2;j++) for(int i=-Side/2;i<=Side/2;i++) {
        const FIntPoint Cell(Cx+i,Cy+j);
        const int Slot=Wrap2(Cell.Y)*Side+Wrap2(Cell.X);
        if(S.At[Slot]==Cell) continue;
        S.At[Slot]=Cell;
        const uint32 Seed=HashCombine(GetTypeHash(Cell.X*3+1),GetTypeHash(Cell.Y*7+5));
        for(auto& Each:Beds) Each.Reset();
        int Nth=0;
        for(int k=0;k<Kinds;k++) for(int n=0;n<SeaRoom[k];n++,Nth++) {
            FTransform Where(FRotator::ZeroRotator,FVector((Cell.X+.5)*SeaCell,(Cell.Y+.5)*SeaCell,-90.)*100.,FVector(.001));
            const double X=(Cell.X+Dice(Seed+Nth*7+1))*SeaCell, Y=(Cell.Y+Dice(Seed+Nth*7+2))*SeaCell, Z=Terrain(X,Y);
            const double Reef=FMath::PerlinNoise2D(FVector2D(X,Y)*.021)+.35*FMath::PerlinNoise2D(FVector2D(X,Y)*.09);
            const double Forest=FMath::PerlinNoise2D(FVector2D(X+700.,Y-300.)*.016);
            const double Luck=Dice(Seed+Nth*7+3);
            const bool Coral=k<5, Weed=k==5;
            bool Grows=Z<-1.1 && Z>-34. && !Game.Obstructed(X,Y,Z+.5,.5) && !island::zuid::OwnReef(X,Y);
            if(Coral) Grows=Grows && Z<-2.6 && Luck<Rise(-.05,.3,Reef)*.95;
            else if(Weed) Grows=Grows && Z<-4.2 && Luck<Rise(.04,.42,Forest)*.5;
            else Grows=Grows && Luck<.45;
            if(Grows) {
                const FVector Slope=FVector(Terrain(X-.8,Y)-Terrain(X+.8,Y),Terrain(X,Y-.8)-Terrain(X,Y+.8),1.6).GetSafeNormal();
                double Size=Coral?.65+.95*Dice(Seed+Nth*7+4):Weed?FMath::Min(.45+.7*Dice(Seed+Nth*7+4),(-Z-.7)/5.2):.8+.8*Dice(Seed+Nth*7+4);
                if(Coral) Size=FMath::Min(Size,(-Z-.6)*.6);
                const FQuat Lean=Weed?FQuat::Identity:FQuat::FindBetweenNormals(FVector::UpVector,(Slope+FVector(0.,0.,Coral?1.:0.)).GetSafeNormal());
                Where=FTransform(Lean*FQuat(FVector::UpVector,Dice(Seed+Nth*7+5)*6.283),FVector(X,Y,Z-(Coral?.06:.01))*100.,FVector(Size));
            }
            Beds[k].Add(Where);
        }
        for(int k=0;k<Kinds;k++) S.Bed[k]->BatchUpdateInstancesTransforms(Slot*SeaRoom[k],Beds[k],true,false,true);
    }
}
