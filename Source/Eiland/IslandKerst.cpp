// Winter and Christmas as he sees them. What it is and how it works, without the engine: IslandKerst.h.
#include "IslandGame.h"
#include "IslandInside.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);

namespace kerst
{
double Rise(double A,double B,double X) { const double T=FMath::Clamp((X-A)/(B-A),0.,1.); return T*T*(3.-2.*T); }
double Some(uint32 V) { V^=V>>16; V*=0x7feb352dU; V^=V>>15; V*=0x846ca68bU; V^=V>>16; return (V>>8)*(1./16777216.); }
}

bool AIslandPilot::Covered(const FVector& World,double EyeZ)
{
    const FVector AtM=OnDeck(World);              // on the ship that sails her roofs are where they are at the quay
    constexpr double Cell=1.5; constexpr int Side=24;
    if(!Eaves.Num()) Eaves.SetNum(Side*Side);
    const int X=FMath::FloorToInt(AtM.X/Cell), Y=FMath::FloorToInt(AtM.Y/Cell);
    FEaves& E=Eaves[((X%Side+Side)%Side)*Side+(Y%Side+Side)%Side];
    if(E.X!=X || E.Y!=Y || Game.time>E.When || Game.time<E.When-4.) {
        E.X=X; E.Y=Y; E.When=Game.time+1.+.9*kerst::Some(uint32(X*73+Y*31));
        E.Low=float(FMath::Min(1.e6,Game.Roof((X+.5)*Cell,(Y+.5)*Cell,EyeZ-2.2)));
    }
    return E.Low<9.e5f && AtM.Z<E.Low;          // open sky is no roof
}

// Is this place under water, in the sea, a lake or a pool? Nothing falls there and nothing blows about.
bool AIslandPilot::Drowned(const FVector& World) const
{
    if(Game.werf.aarde.Inside()) return true;                                       // right through the earth (IslandAarde.h) it does not rain or snow
    const FVector AtM=OnDeck(World);
    if(Ocean.bUnder) return true;
    for(const Basin& B:Game.basins) if(FMath::Abs(AtM.X-B.x)<B.halfX && FMath::Abs(AtM.Y-B.y)<B.halfY && AtM.Z<B.level && AtM.Z>B.level-B.depth-1.) return true;
    return false;
}

// Flakes in a box that travels with the camera, like the rain: each has its own line, its own size and its own way of swaying.
void AIslandPilot::SnowFall(double T,const FVector& EyeM,const FVector& Drift,double Day)
{
    using namespace kerst;
    auto& H=Heavens;
    const Weather& W=Game.weather;
    const double Much=W.snow*(1.-Rise(1200.,1800.,EyeM.Z))*(1.-SpaceSky);
    const int Flakes=Drowned(EyeM)?0:int(IslandTune(TEXT("flakes"),2300.)*Much);
    if(Flakes<=0) { H.Flakes.Flush(); return; }
    const FVector Room(30.,30.,17.), Fall(1.1*W.wind*4.,1.6*W.wind*3.,-1.75);
    H.Fallen+=Fall*FMath::Min(.1,FMath::Max(0.,T-H.SnowClock)); H.SnowClock=T;      // added up, or a change of wind would sweep them all aside
    const FVector Corner=EyeM+Camera->GetForwardVector()*9.-Room*.5;
    const FVector Right=Camera->GetRightVector(), Up=Camera->GetUpVector();
    const float Tone=float(.66+.45*Day);                       // grey flakes before white ground look like dirt
    const double Fat=IslandTune(TEXT("flakesize"),1.55);
    const double Veil=1.-.5*Rise(10.,32.,Drift.Size());         // thinner at speed: he must see where he goes
    for(int i=0;i<Flakes;i++) {
        const uint32 K=uint32(i)*5u;
        const double Own=Some(K+4), Beat=T*(.7+Own)+i;
        FVector Q(Some(K+1)*Room.X,Some(K+2)*Room.Y,Some(K+3)*Room.Z);
        Q+=H.Fallen*(.7+.6*Own)+FVector(FMath::Sin(Beat),FMath::Cos(Beat*.83),0.)*(.25+.35*Own)-Corner;
        Q.X=FMath::Fmod(Q.X,Room.X); if(Q.X<0.) Q.X+=Room.X;
        Q.Y=FMath::Fmod(Q.Y,Room.Y); if(Q.Y<0.) Q.Y+=Room.Y;
        Q.Z=FMath::Fmod(Q.Z,Room.Z); if(Q.Z<0.) Q.Z+=Room.Z;
        const FVector At=Corner+Q;
        const double Far=FVector::Dist(At,EyeM);
        if(Far<.7 || (At.Z<.05 && Terrain(At.X,At.Y)<0.) || Covered(At,EyeM.Z)) continue;       // it ends at the water
        // Near the edge of the box they fade, and close by they are soft: never a white blob before the lens.
        const double Edge=FMath::Min3(FMath::Min(Q.X,Room.X-Q.X),FMath::Min(Q.Y,Room.Y-Q.Y),FMath::Min(Q.Z,Room.Z-Q.Z));
        const double Size=((.016+.02*Own)*FMath::Min(1.,.35+Far*.18)+Far*.0011)*Fat;
        const FLinearColor White(Tone*.96f,Tone*.98f,Tone,float(.95*Veil*FMath::Min(1.,Edge*.7)*FMath::Min(1.,(Far-.6)*.6)));
        // Whoever drives fast sees them come as short stripes.
        const FVector Trace=(Fall-Drift)*.011;
        const FVector Long=Trace.SizeSquared()>Size*Size*1.5?Trace.GetClampedToMaxSize(.3):FVector::ZeroVector;
        if(Long.IsZero()) { const FVector X=Right*Size,Y=Up*Size; H.Flakes.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,White,White,EIslandMask::Core); }
        else {
            const FVector Across=FVector::CrossProduct(Long,At-EyeM).GetSafeNormal()*Size, Along=Long.GetSafeNormal()*Size;
            H.Flakes.Quad(At-Long-Along-Across,At-Long-Along+Across,At+Along+Across,At+Along-Across,White,White,EIslandMask::Core);
        }
    }
    H.Flakes.Flush();
}

// ---- What is there, and when ---------------------------------------------------------------------------------------------------
// The clock of the computer says whether it is Christmas; the bell in the winter village has the last word. In the tests and the
// pictures it is only Christmas when they ask for it: kerst=1 (2: New Year's Eve as well), or -IslandKerst. -KerstDag=20261231
// plays another day.
void AIslandPilot::KerstCalendar()
{
    static const bool bAsked=FParse::Param(FCommandLine::Get(),TEXT("IslandKerst"));
    static const int32 Day=[] { int32 D=0; FParse::Value(FCommandLine::Get(),TEXT("KerstDag="),D); return D; }();
    auto& Y=Game.kerst;
    if(const int Told=int(IslandTune(TEXT("kerst"),-1.)); Told>=0 || (bTest && !Day)) {
        const int Want=Told>=0?Told:bAsked?1:0;
        Y.lever=Yule::Lever::Auto; Y.season=Want>0; Y.eve=Want>1; Y.quiet=true;
        if(Game.weather.winter!=Y.season) Game.weather.winter=Y.season;      // the list says what the weather is
        return;
    }
    const FDateTime Now=Day?FDateTime(FMath::Clamp(Day/10000,1,9999),FMath::Clamp(Day/100%100,1,12),FMath::Clamp(Day%100,1,28)+0)+FTimespan::FromDays(FMath::Max(0,Day%100-28))+FTimespan::FromHours(20.):FDateTime::Now();
    Y.Calendar(Game,Now.GetYear(),Now.GetMonth(),Now.GetDay(),Now.GetHour());
}

// The dress goes on or off: its models, its blocks, its lamps, what he can do there and who stands behind the stalls.
void AIslandPilot::KerstShow(bool bShow)
{
    auto& K=Kerst;
    if(!K.Sizes.Num()) for(int Id:K.Guests) K.Sizes.Add(Folk[Id].Size);
    for(const auto& R:K.Rows) if(R.bDress && R.Mesh) R.Mesh->SetVisibility(bShow);
    for(const auto& B:K.Blocks) if(Game.walls.size()>size_t(B.Index)) Game.walls[size_t(B.Index)].top=bShow?B.Top:-1.e4;
    for(const auto& N:K.Nooks) if(Game.spots.size()>size_t(N.Index)) Game.spots[size_t(N.Index)].reach=bShow?N.Top:-1.;
    for(int i=0;i<K.Guests.Num();i++) Folk[K.Guests[i]].Size=bShow?K.Sizes[i]:.001;
    for(auto& Each:Troupes) Each.bFresh=true;
    for(const auto& Each:K.Trims) if(Each.Part) Each.Part->SetRelativeScale3D(bShow?Each.Scale:FVector(.0001));
    if(bShow && !K.Galas) { K.Galas=Galas.Num(); Galas.Append(K.Glow); }
    else if(!bShow && K.Galas) { Galas.SetNum(K.Galas); K.Galas=0; }
    K.bShown=bShow;
}

bool AIslandPilot::KerstTune(double X,double Y) const
{
    if(!Kerst.bShown) return false;
    for(const auto& Tree:Kerst.Trees) if(FMath::Square(X-Tree.At.X)+FMath::Square(Y-Tree.At.Y)<FMath::Square(Tree.High>14.?120.:55.)) return true;
    return false;
}

// A handful of one kind of thing that moves. The spare ones hide without a size in the first.
void AIslandPilot::KerstFlock(FKerst::FFlock& Herd,const TCHAR* Name,const TArray<FTransform>& Now,int Room,float Cull,bool bShadow)
{
    if(!Herd.Mesh) {
        if(!Now.Num()) return;
        const FString Id=Name;
        Herd.Mesh=CastMesh(*(Id.StartsWith(TEXT("/"))?Id:FString::Printf(TEXT("/Game/Kerst/SM_Kerst%s.SM_Kerst%s"),Name,Name)),Room,Cull*100.f);
        if(!Herd.Mesh) return;
        Herd.Mesh->SetCastShadow(bShadow); Herd.Mesh->SetAffectDynamicIndirectLighting(false);
    }
    const bool bSeen=Now.Num()>0;
    if(Herd.Mesh->IsVisible()!=bSeen) Herd.Mesh->SetVisibility(bSeen);
    if(!bSeen) { Herd.Was.Reset(); return; }
    TArray<FTransform> Here,Before; Here.Reserve(Room); Before.Reserve(Room);
    bool bSame=Herd.Was.Num()==Room;
    for(int i=0;i<Room;i++) {
        Here.Add(i<Now.Num()?Now[i]:FTransform(FQuat::Identity,Now[0].GetLocation(),FVector(.0001)));
        const bool bJump=!Herd.Was.IsValidIndex(i) || FVector::DistSquared(Herd.Was[i].GetLocation(),Here[i].GetLocation())>160000.;
        Before.Add(bJump?Here[i]:Herd.Was[i]);
        bSame=bSame && Here[i].Equals(Herd.Was[i],1.e-4);
    }
    if(bSame) return;
    Herd.Mesh->BatchUpdateInstancesTransforms(0,Here,Before,true,true,false);
    Herd.Was=Here;
}

// ---- Things to do ----------------------------------------------------------------------------------------------------------------
bool AIslandPilot::KerstNook(const FName& Id,const Spot3& Where)
{
    const FString Name=Id.ToString();
    if(!Name.StartsWith(TEXT("kerst_"))) return false;
    using S=ESound;
    auto& K=Kerst;
    auto& Fx=Effects;
    const FVector At(Where.x,Where.y,Where.z), Way(FMath::Cos(Where.yaw),FMath::Sin(Where.yaw),0.);
    const auto Any=[&](double A,double B) { return double(Fx.Random.FRandRange(float(A),float(B))); };
    const auto Stars=[&](const FVector& From,int Count,double Push,double Up) {
        static const FLinearColor Dyes[]={{1.f,.8f,.25f,1.f},{1.f,.25f,.2f,1.f},{.3f,1.f,.4f,1.f},{.4f,.7f,1.f,1.f},{1.f,.95f,.8f,1.f}};
        for(int i=0;i<Count;i++) Fx.Emit(From,FVector(Any(-Push,Push),Any(-Push,Push),Any(Up*.4,Up)),Dyes[i%5],EIslandMask::Core,Any(.9,1.8),Any(.03,.07),0.,3.2);
    };
    if(Name==TEXT("kerst_klok")) {
        if(K.Ring<1.6) return true;
        K.Ring=0.;
        Game.kerst.Pull(Game);
        const bool bOn=Game.kerst.Dressed();
        Sounds.Play(S::church_bell,.8,0.,1.5); Sounds.Play(S::church_bell,.5,0.,1.89);
        if(bOn) { Sounds.Play(S::magic_sparkle,.8); Sounds.Play(S::kids_yay,.6); Lore.Confetti=1.6; Cast2.Cheer=2.4; }
        if(bOn) Voice.Say(TEXT("kerst_klok_aan"),2.,1.);
        Stars(K.BellAt+FVector(0.,0.,2.3),bOn?90:24,3.6,6.);
        if(bOn) for(int i=0;i<7;i++) Heavens.Shells.Add({K.BellAt+FVector(30.+Any(-34.,10.),Any(-34.,34.),6.),Game.time+.5+i*.42,Any(46.,78.),uint32(1+Fx.Random.RandRange(1,1<<28))});
    } else if(Name==TEXT("kerst_post")) {
        K.Letter=2.4; K.PaperFrom=At+Way*.9+FVector(0.,0.,1.3);
        Sounds.Play(S::pop,.5,0.,1.5); Sounds.Play(S::magic_sparkle,.7);
        Voice.Say(TEXT("praise_1"),2.,1.);
    } else if(Name==TEXT("kerst_choco") || Name==TEXT("kerst_oliebol") || Name==TEXT("kerst_koek")) {
        Sounds.Play(S::pop,.6); Sounds.Play(S::ding,.3,0.,1.6);
        for(int i=0;i<10;i++) Fx.Emit(At+Way*.7+FVector(Any(-.2,.2),Any(-.2,.2),1.25),FVector(Any(-.1,.1),Any(-.1,.1),Any(.3,.7)),FLinearColor(1.f,1.f,1.f,.35f),EIslandMask::Smoke,Any(1.2,2.),.07,.16,-.05);
        K.Sip=1.6; Cast2.Cheer=1.2;
        Voice.Say(TEXT("huis_mjam"),6.,1.);
    } else if(Name==TEXT("kerst_bal")) { Sounds.Play(S::ding,.5,0.,1.9); Sounds.Play(S::magic_sparkle,.5); Stars(At+Way*.8+FVector(0.,0.,1.5),30,1.4,2.6); }
    else if(Name==TEXT("kerst_speelgoed")) { Sounds.Play(S::boing,.6); Sounds.Play(S::kids_yay,.45); Lore.Confetti=.9; Cast2.Cheer=1.8; }
    else if(Name==TEXT("kerst_pakje")) {
        // The next present opens. Are they all open? Then the cars race round the tree.
        if(K.Open<6) {
            auto& Tiny=K.Toys[K.Open++];
            const FVector From=Tiny.Lies.GetLocation()*.01;
            Tiny.Since=Game.time;
            if(Tiny.Paper && Tiny.Index>=0) Tiny.Paper->UpdateInstanceTransform(Tiny.Index,FTransform(FQuat::Identity,Tiny.Lies.GetLocation(),FVector(.0001)),true,true);
            Sounds.Play(S::pop,.7,0.,.9); Sounds.Play(S::chime_star,.5,0.,1.+.09*K.Open); Sounds.Play(S::magic_sparkle,.5);
            for(int i=0;i<46;i++) Fx.Emit(From+FVector(0.,0.,.25),FVector(Any(-1.1,1.1),Any(-1.1,1.1),Any(1.,3.)),FLinearColor(1.f,float(Any(.3,.95)),float(Any(.1,.8)),1.f),i%3?EIslandMask::Paper:EIslandMask::Core,Any(.8,1.7),Any(.025,.05),0.,3.,Any(-6.,6.));
            Cast2.Cheer=1.6;
            if(K.Open==6) { Lore.Confetti=1.4; Sounds.Play(S::kids_yay,.6); }
        } else { K.ToyRush=4.; Sounds.Play(S::kids_yay,.4); Sounds.Play(S::horn_small,.3,0.,1.7); Cast2.Cheer=1.2; }
    }
    else if(Name==TEXT("kerst_boom") || Name==TEXT("kerst_kamer")) {
        const bool bRoom=Name==TEXT("kerst_kamer");
        K.Show=6.; K.Mode++;
        Sounds.Play(S::magic_sparkle,.8); Sounds.Play(S::chime_star,.5,0.,1.2);
        Stars(At+Way*(bRoom?1.4:5.)+FVector(0.,0.,bRoom?2.3:15.),bRoom?40:140,bRoom?1.:5.,bRoom?1.2:3.);
        Cast2.Cheer=1.6;
    } else if(Name==TEXT("kerst_vuurwerk")) {
        // The whole show is his (IslandVuurwerk.cpp). Whoever presses again while it is on adds a big one.
        LightRack(K.Rack);
        Sounds.Play(S::pop,.5,0.,.7); Sounds.Play(S::fire_burn,.5,0.,1.6);
        for(int i=0;i<24;i++) Fx.Emit(K.Rack+FVector(Any(-.3,.3),Any(-1.2,1.2),1.5),FVector(Any(-1.,1.),Any(-1.,1.),Any(1.,3.4)),FLinearColor(1.f,.7f,.25f,1.f),EIslandMask::Core,Any(.4,1.),.035,0.,5.);
        Voice.Say(Game.kerst.eve?TEXT("kerst_lont"):TEXT("fireworks"),40.,1.);
    }
    return true;
}

// ---- Prints in the snow ------------------------------------------------------------------------------------------------------------
// One more print, flat on whatever slope there is. The row grows until it is full; then the oldest moves here.
void AIslandPilot::KerstStamp(FKerst::FPrints& Row,const TCHAR* Name,int Room,const FVector& AtM,double Yaw,const FVector& Size)
{
    if(Row.bMissing) return;
    if(!Row.Mesh) {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Kerst/SM_Kerst%s.SM_Kerst%s"),Name,Name));
        if(!Mesh) { Row.bMissing=true; return; }
        Row.Mesh=NewObject<UInstancedStaticMeshComponent>(this);
        Row.Mesh->SetupAttachment(GetRootComponent()); Row.Mesh->SetMobility(EComponentMobility::Movable);
        Row.Mesh->SetUsingAbsoluteLocation(true); Row.Mesh->SetUsingAbsoluteRotation(true);
        Row.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Row.Mesh->SetStaticMesh(Mesh);
        Row.Mesh->SetCastShadow(false); Row.Mesh->SetAffectDynamicIndirectLighting(false); Row.Mesh->SetAffectDistanceFieldLighting(false);
        Row.Mesh->SetCullDistances(7000,9000); Row.Mesh->RegisterComponent();
    }
    const FVector Go(FMath::Cos(Yaw),FMath::Sin(Yaw),0.), Side(-Go.Y,Go.X,0.);
    const auto High=[&](const FVector& Q) { return FMath::Clamp(Game.Floor(Q.X,Q.Y,AtM.Z+.4),AtM.Z-.12,AtM.Z+.12); };
    const double Climb=(High(AtM+Go*.3)-High(AtM-Go*.3))/.6, Tilt=(High(AtM+Side*.3)-High(AtM-Side*.3))/.6;
    const FTransform At(FRotationMatrix::MakeFromXY(FVector(Go.X,Go.Y,Climb),FVector(Side.X,Side.Y,Tilt)).ToQuat(),AtM*100.,Size);
    if(Row.Mesh->GetInstanceCount()<Room) Row.Mesh->AddInstance(At,true);
    else Row.Mesh->UpdateInstanceTransform(Row.Next%Room,At,true,true,true);
    Row.Next++;
}

void AIslandPilot::KerstPrints(double Dt)
{
    using S=ESound;
    auto& K=Kerst;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // The snow is gone: so are the prints. High up in the mountains it always lies.
    const bool bAny=FMath::Max(Game.weather.white,Snowfield(Eye.X,Eye.Y,Eye.Z-2.))>.3;
    for(auto* Row:{&K.Shoes,&K.Paws,&K.Tyres}) if(Row->Mesh) {
        if(Row->Mesh->IsVisible()!=bAny) Row->Mesh->SetVisibility(bAny);
        if(!bAny && Row->Next) { Row->Mesh->ClearInstances(); Row->Next=0; }
    }
    if(!bAny || Dt<=0.) { for(bool& b:K.bTyre) b=false; return; }
    // Where the snow lies: outside, on the land. How high it is drawn there: a road is a hand above the ground of the sums.
    const auto Lies=[&](double X,double Y,double Z) {
        return Z>.15 && Z<Surface(X,Y)+.6 && FMath::Max(Game.weather.white,Snowfield(X,Y,Z))>.4 && Game.Roof(X,Y,Z)>Z+9. && !OnIce(X,Y,Z);
    };
    const auto Drawn=[&](double X,double Y,double Z) { return Z+FMath::Max(.004,RoadDeck.Rise(X,Y,Z)+.004); };
    if(Game.active==Foot && !Game.airborne && !Game.Swimming() && !Game.Hauled()) {
        const double Speed=FMath::Abs(P.speed), Pace=Speed<2.?.40:Speed<4.2?.62:.86;
        const FVector Here(P.x,P.y,P.z), D=Here-K.LastShoe;
        if(D.Size()>4.) K.LastShoe=Here;
        else if(D.Size2D()>Pace) {
            K.LastShoe=Here; K.Step++;
            if(Lies(P.x,P.y,P.z)) {
                const double Yaw=FMath::Atan2(D.Y,D.X), Beside=K.Step%2?.085:-.085;
                const FVector At(P.x-FMath::Sin(Yaw)*Beside,P.y+FMath::Cos(Yaw)*Beside,Drawn(P.x,P.y,P.z));
                KerstStamp(K.Shoes,TEXT("Voetstap"),320,At,Yaw+(K.Step%2?.10:-.10),FVector(1.));
                if(Speed>2.5) for(int i=0;i<4;i++) Effects.Emit(At+FVector(0.,0.,.05),FVector(-FMath::Cos(Yaw)*.8+Effects.Random.FRandRange(-.5f,.5f),-FMath::Sin(Yaw)*.8+Effects.Random.FRandRange(-.5f,.5f),Effects.Random.FRandRange(.6f,1.5f)),FLinearColor(.95f,.98f,1.f,.8f),i?EIslandMask::Core:EIslandMask::Spray,Effects.Random.FRandRange(.3f,.6f),i?.022:.09,i?0.:.3,5.);
            }
        }
    } else K.LastShoe=FVector(P.x,P.y,P.z);
    const Pet& Dog=Game.pet;
    if(Dog.on && Dog.where==Pet::Where::Walking && Dog.ride<0) {
        const FVector Here(Dog.x,Dog.y,Dog.z), D=Here-K.LastPaw;
        if(D.Size()>4.) K.LastPaw=Here;
        else if(D.Size2D()>.19) {
            K.LastPaw=Here; K.Paw++;
            if(Lies(Dog.x,Dog.y,Dog.z)) {
                const double Yaw=FMath::Atan2(D.Y,D.X), Beside=K.Paw%2?.07:-.07;
                KerstStamp(K.Paws,TEXT("Pootje"),260,FVector(Dog.x-FMath::Sin(Yaw)*Beside,Dog.y+FMath::Cos(Yaw)*Beside,Drawn(Dog.x,Dog.y,Dog.z)),Yaw,FVector(1.));
            }
        }
    }
    // Wheels: a metre at a time, and shorter in a bend. The sleigh has its two runners.
    const bool bRuns=Game.Driving() && !Game.airborne && Game.sound!=Cue::Reset, bSleigh=bRuns && Game.Ride().trick==Trick::Gift;
    const Chassis& Car=Game.motion.chassis;
    const Undercart& Under=UndercartOf(Game.Ride());
    const FRig* Rig=RigOf(Game.active);
    const bool bBike=Rig && Rig->Fork;
    const double X=FMath::Cos(P.yaw), Y=FMath::Sin(P.yaw), Wide=bSleigh?.5:bBike?.55:FMath::Clamp(Game.Ride().wheel/.36,.6,2.2);
    for(int i=0;i<6;i++) {
        const bool bUsed=bSleigh?i<2:bRuns && i<Under.wheels && !(bBike && i%2) && Car.load[i]>.1;
        if(!bUsed) { K.bTyre[i]=false; continue; }
        const double Ahead=bSleigh?-3.6:Under.a[i], Beside=bSleigh?(i?.62:-.62):bBike?0.:Under.b[i];
        const double Qx=P.x+X*Ahead-Y*Beside, Qy=P.y+Y*Ahead+X*Beside;
        const FVector At(Qx,Qy,Drawn(Qx,Qy,bSleigh?Game.Floor(Qx,Qy,P.z+.5):Car.ground[i]));
        const FVector D=At-K.LastTyre[i];
        if(!K.bTyre[i] || D.Size()>9.) { K.bTyre[i]=true; K.LastTyre[i]=At; K.TyreYaw[i]=P.yaw; continue; }
        const double Long=D.Size2D(), Yaw=FMath::Atan2(D.Y,D.X);
        if(Long<.3 || (Long<1.05 && FMath::Abs(Wrap(Yaw-K.TyreYaw[i]))<.10)) continue;
        const FVector Mid=(At+K.LastTyre[i])*.5;
        K.LastTyre[i]=At; K.TyreYaw[i]=Yaw;
        if(Lies(Mid.X,Mid.Y,Mid.Z-.05)) KerstStamp(K.Tyres,TEXT("Bandspoor"),760,Mid,Yaw,FVector(Long+.03,Wide,1.));
    }
}

// ---- The sleigh ------------------------------------------------------------------------------------------------------------------
void AIslandPilot::KerstRide(double Dt)
{
    using S=ESound;
    auto& K=Kerst;
    auto& Fx=Effects;
    const double T=Game.time;
    const auto Any=[&](double A,double B) { return double(Fx.Random.FRandRange(float(A),float(B))); };
    // Every sleigh there is: the reindeer trot as fast as it goes, and in the air they gallop on.
    for(int Slot=Garage;Slot<VehicleCount;Slot++) {
        if(Game.Ride(Vehicle(Slot)).trick!=Trick::Gift || !Rides[Slot]) continue;
        FRig* R=RigOf(Slot);
        if(!R || !R->Deer[0]) continue;
        const bool bMine=Game.active==Slot;
        const Pose& V=Game.fleet[Slot];
        const bool bFlies=bMine && Game.airborne;
        const double Want=bFlies?FMath::Clamp(.72+FMath::Abs(V.speed)/70.,0.,1.):FMath::Clamp(FMath::Abs(bMine?V.speed:0.)/7.,0.,1.);
        R->Spread=island::Approach(R->Spread,Want,Dt*1.8);
        for(int k=0;k<5;k++) if(auto* Deer=R->Deer[k]) {
            Deer->SetCustomPrimitiveDataFloat(0,float(R->Spread));
            // In a climb and a bend the team runs a little ahead of the sleigh behind it.
            const FVector Rest=Deer->GetRelativeLocation();
            Deer->SetRelativeLocation(FVector(Rest.X,Rest.Y,bFlies?6.*FMath::Sin(T*5.2+k*1.3):0.));
        }
    }
    if(Game.active==Foot || Game.Ride().trick!=Trick::Gift || !Rides[Game.active]) { K.Trot=0.; return; }
    const Pose& P=Game.Player();
    const double Speed=FMath::Abs(P.speed);
    const FTransform Frame=Rides[Game.active]->GetComponentTransform();
    // Bells: a loop of their own when there is one, and else a little bell on every step.
    const double Pace=Game.airborne?FMath::Max(.55,FMath::Min(1.,Speed/40.)):FMath::Min(1.,Speed/14.);
    if(Pace>.03) {
        if(Sounds.Ears.Has(gehoor::bellen)) {}                 // his ears ring them (IslandGehoor.cpp)
        else if(Sounds.Has(S::sleigh_bells)) Sounds.Hold(S::sleigh_bells,.16+.24*Pace,.9+.16*Pace);
        else if(T>=K.NextJingle || T<K.NextJingle-2.) {
            K.NextJingle=T+.30-.11*Pace;
            Sounds.Play(S::ding,.05+.06*Pace,Any(-.4,.4),2.5+.5*FMath::Fmod(K.Trot,2.)+Any(-.06,.06)); K.Trot+=1.;
        }
        if(Game.airborne) Sounds.Hold(S::wind_fast,.05+.10*FMath::Min(1.,Speed/60.),.8);
    }
    // A trail of stars behind it, all the way through the air. On the ground it is snow that flies up.
    if(Dt<=0.) return;
    if(Game.airborne) {
        const double Gap=FMath::Clamp(.9/FMath::Max(8.,Speed),.010,.05);
        if(K.NextStar<T-.2 || K.NextStar>T+1.) K.NextStar=T;
        static const FLinearColor Dyes[]={{1.f,.82f,.32f,1.f},{1.f,.93f,.68f,1.f},{1.f,.70f,.25f,1.f},{.75f,.88f,1.f,1.f},{1.f,.55f,.75f,1.f}};
        for(int n=0;n<5 && K.NextStar<=T;n++,K.NextStar+=Gap) {
            const FVector Tail=Frame.TransformPosition(FVector(-505.,Any(-85.,85.),Any(8.,60.)))*.01;
            const FVector Drift(FMath::Cos(P.yaw)*P.speed*.12+Any(-1.1,1.1),FMath::Sin(P.yaw)*P.speed*.12+Any(-1.1,1.1),Any(-.5,.9));
            const bool bBig=Fx.Random.FRand()<.22f;
            Fx.Emit(Tail,Drift,Dyes[Fx.Random.RandRange(0,4)],bBig?EIslandMask::Halo:EIslandMask::Core,Any(1.2,2.6),bBig?Any(.22,.42):Any(.045,.11),-.02,.5,Any(-3.,3.));
        }
    } else if(Speed>3. && Game.weather.white>.3 && T>=K.NextStar) {
        K.NextStar=T+.03;
        for(double Side:{-1.,1.}) Fx.Emit(Frame.TransformPosition(FVector(Any(-460.,-380.),Side*62.,8.))*.01,
            FVector(-FMath::Cos(P.yaw)*Speed*.15-FMath::Sin(P.yaw)*Side*Any(.6,2.),-FMath::Sin(P.yaw)*Speed*.15+FMath::Cos(P.yaw)*Side*Any(.6,2.),Any(.8,2.)),FLinearColor(.95f,.98f,1.f,.75f),EIslandMask::Spray,Any(.4,.8),.12,.5,3.);
    }
}

// The small cars that came out of the presents: out of the paper with a jump, and then round and round the tree, one behind the
// other. When he has been away the presents lie there again.
void AIslandPilot::KerstToys(double Dt)
{
    auto& K=Kerst;
    if(const int Shown=int(IslandTune(TEXT("toys"),0.)); Shown>K.Open) for(;K.Open<FMath::Min(6,Shown);K.Open++) { auto& Tiny=K.Toys[K.Open]; Tiny.Since=Game.time-9.; if(Tiny.Paper && Tiny.Index>=0) Tiny.Paper->UpdateInstanceTransform(Tiny.Index,FTransform(FQuat::Identity,Tiny.Lies.GetLocation(),FVector(.0001)),true,true); }
    if(!K.Open) return;
    const Pose& P=Game.Player();
    if(FVector::DistSquared(FVector(P.x,P.y,P.z),K.RoomTree)>FMath::Square(70.) || !K.bShown) {
        for(auto& Tiny:K.Toys) {
            Tiny.Since=-1.;
            if(Tiny.Rig.Root) Tiny.Rig.Root->SetVisibility(false,true);
            if(Tiny.Paper && Tiny.Index>=0) Tiny.Paper->UpdateInstanceTransform(Tiny.Index,Tiny.Lies,true,true);
        }
        K.Open=0; return;
    }
    K.ToyRush=FMath::Max(0.,K.ToyRush-Dt);
    K.ToyWay+=Dt*(.42+1.1*FMath::Min(1.,K.ToyRush));
    constexpr double Ring=1.12;
    for(int i=0;i<K.Open;i++) {
        auto& Tiny=K.Toys[i];
        if(!Tiny.Rig.Root) continue;
        const double Age=Game.time-Tiny.Since, A=K.ToyWay/Ring+i*PI/3., In=FMath::SmoothStep(0.,1.,FMath::Clamp((Age-.15)/1.1,0.,1.));
        const FVector Way=K.RoomTree+FVector(FMath::Cos(A)*Ring,FMath::Sin(A)*Ring,.012);
        const FVector At=FMath::Lerp(Tiny.Lies.GetLocation()*.01,Way,In)+FVector(0.,0.,1.5*In*(1.-In)*4.*.35);
        const double Pop=FMath::Min(1.,Age*2.6), Big=Tiny.Size*Pop*(1.+.35*FMath::Sin(PI*Pop));
        Tiny.Rig.Root->SetWorldTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(A)+90.+360.*(1.-In),0.),At*100.,FVector(FMath::Max(.001,Big))));
        if(!Tiny.Rig.Root->IsVisible()) { Tiny.Rig.Root->SetVisibility(true,true); if(Tiny.Rig.Seat) Tiny.Rig.Seat->SetVisibility(false,true); for(auto* Lamp:Tiny.Rig.Beacon) if(Lamp) Lamp->SetVisibility(false); }
        for(auto* Axle:Tiny.Rig.Axle) if(Axle) Axle->SetRelativeRotation(FRotator(-FMath::Fmod(K.ToyWay*1100.,360.),0.,0.));
    }
}

// ---- Every frame -----------------------------------------------------------------------------------------------------------------
void AIslandPilot::AnimateKerst(double Dt)
{
    using namespace kerst;
    using S=ESound;
    auto& K=Kerst;
    auto& Y=Game.kerst;
    auto& Fx=Effects;
    const double T=Game.time;
    const Pose& P=Game.Player();
    const FVector Me(P.x,P.y,P.z), Eye=Camera->GetComponentLocation()*.01;
    const auto Any=[&](double A,double B) { return double(Fx.Random.FRandRange(float(A),float(B))); };
    const auto Heard=[&](const FVector& At,double Reach) { return FMath::Clamp(1.2-FVector::Dist(At,Eye)/Reach,0.,1.); };
    const auto Pan=[&](const FVector& At) { return .7*FVector::DotProduct((At-Eye).GetSafeNormal(),Camera->GetRightVector()); };
    if(!K.bReady) {
        K.bReady=true; K.Dropped=Y.dropped; K.Landed=Y.landings; K.Houses=int(Y.houses.size());
        // Who stands in the way of a snowball: anybody of the town who is really there.
        Y.someone=[this](double X,double Yy,double Z,double Reach) {
            for(int i=0;i<Folk.Num();i++) {
                const FFolk& F=Folk[i];
                if(F.Person<0 || F.Size<.5 || FMath::Abs(F.Spot.X-X)>Reach || FMath::Abs(F.Spot.Y-Yy)>Reach || Z<F.Height-.3 || Z>F.Height+2.2) continue;
                return i;
            }
            return -1;
        };
    }
    Y.look=FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw);
    if(T>=K.NextDate || T<K.NextDate-60.) { K.NextDate=T+(bTest?.5:20.); KerstCalendar(); }
    if(Y.Dressed()!=K.bShown) KerstShow(Y.Dressed());
    KerstRide(Dt);
    KerstToys(Dt);
    KerstPrints(Dt);

    // ---- Presents under their parachutes, and on the roofs where they landed.
    {
        TArray<FTransform> Packs[4],Cloth;
        for(const auto& G:Y.gifts) {
            const FVector At(G.x,G.y,G.z);
            if(FVector::DistSquared(At,Eye)>FMath::Square(900.)) continue;
            const double Open=G.landed?FMath::Max(0.,G.open-G.rest*1.6):G.open;
            const double Rock=G.landed?0.:13.*G.open*FMath::Sin(T*2.1+G.swing);
            const FRotator Turn(Rock,FMath::RadiansToDegrees(G.yaw)+(G.landed?0.:T*12.),Rock*.6);
            const double Pop=G.landed?1.+.35*FMath::Exp(-G.rest*5.)*FMath::Sin(G.rest*18.):1.;
            // The one from the Kerstman himself is a big one, and stars rise from it until he has it.
            // Far ahead they are drawn a little bigger, so that he can follow the one he threw to its roof.
            const double Seen=FMath::Clamp(FVector::Dist(At,Eye)/55.,1.,2.3);
            const double Big=G.his?2.7+(G.landed?.12*FMath::Sin(T*4.):0.):1.7*Seen, Silk=G.his?1.9:1.9*Seen;
            if(!G.landed && !G.his && Dt>0. && Fx.Random.FRand()<Dt*34.) Fx.Emit(At+FVector(Any(-.4,.4),Any(-.4,.4),Any(.1,.8)),FVector(Any(-.3,.3),Any(-.3,.3),Any(-.1,.6)),FLinearColor(1.f,float(Any(.66,.95)),float(Any(.25,.7)),1.f),Fx.Random.FRand()<.35f?EIslandMask::Halo:EIslandMask::Core,Any(.7,1.4),Any(.05,.12)*Seen,0.,.1);
            Packs[G.look%4].Add(FTransform(Turn,At*100.,FVector(Big,Big,Big*Pop)));
            if(G.his && Dt>0. && Fx.Random.FRand()<Dt*16.) Fx.Emit(At+FVector(Any(-.6,.6),Any(-.6,.6),Any(.1,.7)),FVector(Any(-.2,.2),Any(-.2,.2),Any(.7,1.8)),FLinearColor(1.f,float(Any(.7,.95)),float(Any(.25,.7)),1.f),Fx.Random.FRand()<.3f?EIslandMask::Halo:EIslandMask::Core,Any(1.,2.),Any(.04,.11),0.,-.1);
            if(Open>.03) Cloth.Add(FTransform(FRotator(Turn.Pitch,Turn.Yaw,Turn.Roll+(G.landed?(1.-Open)*55.:0.)),(At+FVector(0.,0.,.25*Seen))*100.,FVector(Silk*Open,Silk*Open,Silk*.9*(.4+.6*Open))));
        }
        static const TCHAR* const Names[]={TEXT("Pakje1"),TEXT("Pakje2"),TEXT("Pakje3"),TEXT("Pakje4")};
        for(int k=0;k<4;k++) KerstFlock(K.Packs[k],Names[k],Packs[k],Yule::MostGifts,700.f,true);
        KerstFlock(K.Cloth,TEXT("Parachute"),Cloth,Yule::MostGifts,700.f,true);
    }
    if(Y.dropped>K.Dropped) {
        Sounds.Play(S::pop,.45,0.,1.1+.06*(Y.dropped%5)); Sounds.Play(S::chime_star,.20,0.,1.+.12*(Y.dropped%6));
        if(Y.dropped==1) Voice.Say(TEXT("praise_3"),60.,2.);
    }
    K.Dropped=Y.dropped;
    // He has unpacked the present of the Kerstman: coins, paper, and fireworks over his head.
    if(Y.unwrapped>K.Unwrapped) {
        const FVector At(Y.openX,Y.openY,Y.openZ);
        Sounds.Play(S::pop,.8,0.,.8); Sounds.Play(S::chime_win,.8); Sounds.Play(S::coin_get,.6); Sounds.Play(S::kids_yay,.7);
        for(int i=0;i<150;i++) Fx.Emit(At+FVector(0.,0.,.5),FVector(Any(-3.6,3.6),Any(-3.6,3.6),Any(2.5,9.)),FLinearColor(1.f,float(Any(.35,.95)),float(Any(.1,.7)),1.f),i%4?EIslandMask::Core:EIslandMask::Paper,Any(1.2,2.8),Any(.05,.13),0.,3.6,Any(-5.,5.));
        for(int i=0;i<6;i++) Heavens.Shells.Add({At+FVector(Any(-46.,46.),Any(-46.,46.),4.),T+.6+i*.45,Any(48.,80.),uint32(1+Fx.Random.RandRange(1,1<<28))});
        Flare(At+FVector(0.,0.,2.),FLinearColor(1.f,.78f,.4f),14000.,40.,1.2);
        Lore.Confetti=1.8; Cast2.Cheer=2.6; Voice.Say(TEXT("praise_3"),20.,2.);
    }
    K.Unwrapped=Y.unwrapped;
    if(Y.landings>K.Landed) {
        const FVector At(Y.lastX,Y.lastY,Y.lastZ);
        const bool bRoof=Y.roofs>K.Roofs;
        const double Loud=Heard(At,260.);
        Sounds.Play(bRoof?S::chime_win:S::landing_thud,(bRoof?.55:.35)*Loud,Pan(At),bRoof?1.05:1.5);
        for(int i=0;i<(bRoof?46:14);i++) Fx.Emit(At+FVector(0.,0.,.5),FVector(Any(-3.4,3.4),Any(-3.4,3.4),Any(1.,bRoof?7.:2.6)),bRoof?FLinearColor(1.f,float(Any(.5,.95)),float(Any(.15,.6)),1.f):FLinearColor(.95f,.98f,1.f,.7f),
            bRoof?EIslandMask::Core:EIslandMask::Spray,Any(.8,1.9),bRoof?Any(.05,.13):.16,bRoof?0.:.5,bRoof?3.4:3.);
        if(bRoof) { Flare(At+FVector(0.,0.,2.),FLinearColor(1.f,.75f,.4f),9000.,60.,.9); if(Y.roofs%5==0) Voice.Say(TEXT("praise_2"),40.,2.); else Sounds.Play(S::kids_yay,.35*Loud,Pan(At)); }
    }
    K.Landed=Y.landings; K.Roofs=Y.roofs;

    // ---- Every house that got one has lights round its walls and a star over its roof.
    if(int(Y.houses.size())!=K.Houses) {
        K.Houses=int(Y.houses.size());
        if(!K.Ropes && K.Houses) if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kerst/SM_KerstSnoerWarm.SM_KerstSnoerWarm"))) {
            K.Ropes=NewObject<UInstancedStaticMeshComponent>(this);
            K.Ropes->SetupAttachment(GetRootComponent()); K.Ropes->SetMobility(EComponentMobility::Movable);
            K.Ropes->SetCollisionEnabled(ECollisionEnabled::NoCollision); K.Ropes->SetStaticMesh(Mesh); K.Ropes->SetCastShadow(false);
            K.Ropes->SetAffectDynamicIndirectLighting(false); K.Ropes->SetCullDistances(70000,90000); K.Ropes->RegisterComponent();
        }
        if(K.Ropes) {
            TArray<FTransform> All;
            for(const auto& H:Y.houses) {
                const double Tall=H.top-H.low;
                for(double Share:Tall>9.?std::initializer_list<double>{.36,.66,.985}:std::initializer_list<double>{.52,.985}) {
                    const double Z=H.low+Tall*Share, Hx=H.halfX+.12, Hy=H.halfY+.12;
                    if(All.Num()>1300) break;
                    for(int Side=0;Side<4;Side++) {
                        const double Long=2.*(Side%2?Hy:Hx);
                        const int Count=FMath::Clamp(FMath::RoundToInt(Long/6.),1,14);
                        for(int i=0;i<Count;i++) {
                            const double A=((i+.5)/Count-.5)*Long;
                            const double U=Side%2?(Side==1?Hx:-Hx):A, V=Side%2?A:(Side?Hy:-Hy);           // in the directions of the house
                            const FVector At(H.x+U*H.turn.c-V*H.turn.s,H.y+U*H.turn.s+V*H.turn.c,Z);
                            All.Add(FTransform(FRotator(0.,(Side%2?90.:0.)+FMath::RadiansToDegrees(H.turn.angle),0.),At*100.,FVector(Long/(Count*6.),1.6,1.6)));
                        }
                    }
                }
            }
            K.Ropes->ClearInstances(); K.Ropes->AddInstances(All,false,true,false);
        }
    }
    {
        TArray<FTransform> Stars;
        for(const auto& H:Y.houses) {
            const FVector At(H.x,H.y,H.top+2.6);
            const double Far=FVector::Dist(At,Eye);
            if(Far>1500.) continue;
            const double Big=Rise(0.,.6,H.age)*(1.+.25*FMath::Exp(-H.age*3.)*FMath::Sin(H.age*14.))*FMath::Clamp(Far/160.,1.,3.);
            Stars.Add(FTransform(FRotator(0.,T*46.+H.x,0.),(At+FVector(0.,0.,.25*FMath::Sin(T*1.7+H.y)))*100.,FVector(1.15*Big)));
        }
        KerstFlock(K.Stars,TEXT("Ster"),Stars,Yule::MostHouses,1600.f,false);
    }

    // ---- Snowballs, where they burst, and the snowmen.
    {
        TArray<FTransform> Balls, Bags;
        for(const auto& B:Y.balls) if(Yule::Wet(Game,B.x,B.y,B.z)) Bags.Add(FTransform(FRotator(B.age*200.,B.age*130.,0.),FVector(B.x,B.y,B.z)*100.,FVector(.9+.1*FMath::Sin(B.age*30.),.9+.1*FMath::Cos(B.age*30.),1.)*(ToyMesh[int(Toy::Ball)] && ToyMesh[int(Toy::Ball)]->GetStaticMesh()?12./FMath::Max(1.,double(ToyMesh[int(Toy::Ball)]->GetStaticMesh()->GetBounds().BoxExtent.X)):1.)));
        else Balls.Add(FTransform(FRotator(B.age*300.,B.age*200.,0.),FVector(B.x,B.y,B.z)*100.,FVector(.21)));
        // Where there is no snow it is a balloon full of water.
        if(ToyMesh[int(Toy::Ball)] && ToyMesh[int(Toy::Ball)]->GetStaticMesh()) KerstFlock(K.Bags,*ToyMesh[int(Toy::Ball)]->GetStaticMesh()->GetPathName(),Bags,24,200.f,false);
        const bool bNew=!K.Balls.Mesh;
        KerstFlock(K.Balls,TEXT("/Engine/BasicShapes/Sphere.Sphere"),Balls,24,200.f,false);
        // Of the same snow as the snowmen.
        if(bNew && K.Balls.Mesh) if(auto* Man=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kerst/SM_KerstSneeuwpop.SM_KerstSneeuwpop")))
            for(const FStaticMaterial& M:Man->GetStaticMaterials()) if(M.MaterialSlotName.ToString().Contains(TEXT("snow"))) K.Balls.Mesh->SetMaterial(0,M.MaterialInterface);
        // Without snow it is a balloon full of water, out of the window of a ride (IslandMaat.h): every now and then another colour.
        if(const int Colour=Game.weather.white>.2?-1:(Game.helper.thrown/3)%4;K.Balls.Mesh && Balls.Num() && Colour!=K.Balloon) {
            K.Balloon=Colour;
            const FLinearColor Tints[]={FLinearColor(1.f,.06f,.22f),FLinearColor(.05f,.32f,1.f),FLinearColor(1.f,.55f,.02f),FLinearColor(.10f,.75f,.18f)};
            const TCHAR* From=TEXT("/Game/Island/M_Paint.M_Paint");
            if(Colour<0) { if(auto* Man=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kerst/SM_KerstSneeuwpop.SM_KerstSneeuwpop"))) for(const FStaticMaterial& M:Man->GetStaticMaterials()) if(M.MaterialSlotName.ToString().Contains(TEXT("snow"))) K.Balls.Mesh->SetMaterial(0,M.MaterialInterface); }
            else if(auto* Skin=LoadObject<UMaterialInterface>(nullptr,From)) {
                auto* Coat=UMaterialInstanceDynamic::Create(Skin,this);
                Coat->SetVectorParameterValue(TEXT("Tint"),Tints[Colour]); Coat->SetScalarParameterValue(TEXT("Roughness"),.12f);
                K.Balls.Mesh->SetMaterial(0,Coat);
            }
        }
    }
    if(Y.thrown>K.Thrown) { Sounds.Play(S::whoosh,.35,0.,1.5); Cast2.Cheer=FMath::Max(Cast2.Cheer,.35); }
    K.Thrown=Y.thrown;
    if(Y.burst>K.Burst) {
        for(const auto& Q:Y.splats) if(Q.age<Dt+1.e-3) {
            const FVector At(Q.x,Q.y,Q.z);
            if(Game.weather.white<=.2) {
                Sounds.Play(S::splash_small,.55*Heard(At,45.),Pan(At),1.25); Sounds.Play(S::pop,.22*Heard(At,30.),Pan(At),.8);
                for(int i=0;i<26;i++) Fx.Emit(At,FVector(Any(-3.6,3.6),Any(-3.6,3.6),Any(.6,5.2)),FLinearColor(.78f,.94f,1.f,.8f),i%4?EIslandMask::Drop:EIslandMask::Foam,Any(.35,.8),i%4?Any(.025,.07):Any(.15,.3),i%4?0.:1.2,11.);
                continue;
            }
            Sounds.Play(Sounds.Or(S::sneeuwbal,S::poof_new),.5*Heard(At,40.),Pan(At),Sounds.Has(S::sneeuwbal)?1.:1.5);
            for(int i=0;i<18;i++) Fx.Emit(At,FVector(Any(-2.4,2.4),Any(-2.4,2.4),Any(-.2,2.8)),FLinearColor(.97f,.99f,1.f,.95f),i%3?EIslandMask::Core:EIslandMask::Spray,Any(.4,.9),i%3?Any(.02,.05):Any(.1,.2),i%3?0.:.5,6.);
        }
    }
    K.Burst=Y.burst;
    if(Y.laughs>K.Laughs) {
        const FVector At(Y.amusedX,Y.amusedY,Y.amusedZ);
        Sounds.Play(S::kids_yay,.5*Heard(At,40.),Pan(At),1.1);
        if(Folk.IsValidIndex(Y.amused)) { FFolk& F=Folk[Y.amused]; F.Say=uint8(TownChild(F)?18:8); F.SayLeft=1.; F.bFaces=true; }
    }
    K.Laughs=Y.laughs;
    if(Y.hats>K.HatsOff) { Sounds.Play(S::boing,.55); Sounds.Play(S::pop,.4,0.,1.3); if(Y.hats%4==1) Voice.Say(TEXT("smash_2"),45.,1.); }
    K.HatsOff=Y.hats;
    {
        TArray<FTransform> Men,Hats;
        for(const auto& M:K.Men) {
            const auto& Q=Y.men[size_t(M.Index)];
            if(!Y.Stands(Q)) continue;
            const FVector At(Q.x,Q.y,Q.z);
            if(FVector::DistSquared(At,Eye)>FMath::Square(420.)) continue;
            const double Lean=Q.wobble*15.*FMath::Sin(Q.wobble*19.), Yaw=FMath::RadiansToDegrees(Q.yaw);
            const FQuat Tip=FQuat(FVector(-FMath::Sin(Q.push),FMath::Cos(Q.push),0.),FMath::DegreesToRadians(Lean));
            const FQuat Stand=Tip*FRotator(0.,Yaw,0.).Quaternion();
            Men.Add(FTransform(Stand,At*100.,FVector(M.Tall)));
            const FVector Crown=At+Stand.RotateVector(FVector(-.01,0.,1.80)*M.Tall);
            if(Q.hat<0.) Hats.Add(FTransform(Stand*FQuat(FVector::RightVector,.10),Crown*100.,FVector(M.Tall)));
            else {
                // Up it goes, turning over, and back down on his head.
                const double U=Q.hat/Yule::HatTime, High=4.*2.6*U*(1.-U), Off=.5*FMath::Sin(U*PI);
                Hats.Add(FTransform(FRotator(720.*U,Yaw+540.*U,0.).Quaternion(),(Crown+FVector(FMath::Cos(Q.push)*Off,FMath::Sin(Q.push)*Off,High))*100.,FVector(M.Tall)));
            }
        }
        KerstFlock(K.Snowmen,TEXT("Sneeuwpop"),Men,FMath::Max(1,K.Men.Num()),420.f,true);
        KerstFlock(K.Hats,TEXT("Hoed"),Hats,FMath::Max(1,K.Men.Num()),300.f,true);
    }

    // ---- The winter village: the bell swings, presents ride out of the workshop, and the smoke of his letter goes to the Kerstman.
    const double Village=FVector2D::Distance(FVector2D(Eye.X,Eye.Y),FVector2D(WinterX,WinterY));
    K.Ring+=Dt;
    if(K.Bell && (Village<300. || K.Ring<8.)) {
        const double A=K.Ring<7.?34.*FMath::Exp(-K.Ring*.55)*FMath::Sin(K.Ring*4.6):0.;
        K.Bell->SetRelativeRotation(FRotator(A,90.,0.));
    }
    if(K.bBelt) {
        TArray<FTransform> Riding[4];
        if(Village<260.) for(int i=0;i<6;i++) {
            const double Along=FMath::Fmod(T*.62+i*1.34,8.04);
            const double X=FMath::Min(Along,7.35), Fall=FMath::Max(0.,Along-7.15);
            const FVector At=K.Belt+FVector(.12*FMath::Sin(i*2.4),X-.15,.02-4.*Fall*Fall);
            Riding[i%4].Add(FTransform(FRotator(Fall*-60.,i*47.,0.),At*100.,FVector(1.15*FMath::Min(1.,Along*3.)*(1.-Rise(7.8,8.04,Along)))));
        }
        static const TCHAR* const Names[]={TEXT("Pakje1"),TEXT("Pakje2"),TEXT("Pakje3"),TEXT("Pakje4")};
        for(int k=0;k<4;k++) KerstFlock(K.Riding[k],Names[k],Riding[k],2,260.f,true);
        if(Village<150. && T>K.NextPuff) {
            K.NextPuff=T+.24;
            for(double E:{-3.6,3.2}) Fx.Emit(FVector(WinterX+28.4,WinterY-13.+E,WinterHigh+9.6),FVector(Any(.1,.5),Any(-.2,.2),Any(.9,1.4)),FLinearColor(.80f,.82f,.86f,.26f),EIslandMask::Smoke,Any(3.,4.6),.34,.42,-.03,Any(-.5,.5));
        }
    }
    if(K.Letter>0.) {
        K.Letter-=Dt;
        const double U=1.-K.Letter/2.4;
        if(!K.Paper) if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"))) {
            K.Paper=NewObject<UStaticMeshComponent>(this); K.Paper->SetupAttachment(GetRootComponent()); K.Paper->SetMobility(EComponentMobility::Movable);
            K.Paper->SetCollisionEnabled(ECollisionEnabled::NoCollision); K.Paper->SetStaticMesh(Mesh); K.Paper->RegisterComponent();
        }
        const FVector At=K.PaperFrom+FVector(.6*FMath::Sin(U*9.)*U,.6*FMath::Cos(U*9.)*U,7.*U*U);
        if(K.Paper) { K.Paper->SetVisibility(K.Letter>0.); K.Paper->SetRelativeTransform(FTransform(FRotator(20.*FMath::Sin(T*7.),T*220.,12.),At*100.,FVector(.34,.23,.02)*(1.-.5*U))); }
        if(Dt>0.) for(int i=0;i<3;i++) Fx.Emit(At,FVector(Any(-.5,.5),Any(-.5,.5),Any(-.6,.2)),FLinearColor(1.f,.85f,.4f,1.f),EIslandMask::Core,Any(.6,1.3),Any(.02,.05),0.,.6);
        if(K.Letter<=0. && K.Paper) K.Paper->SetVisibility(false);
    }

    // ---- A tree he comes to twinkles for him, once in a while, and its star rains sparks when he asks for it.
    K.Show=FMath::Max(0.,K.Show-Dt);
    for(auto& Tree:K.Trees) {
        const bool bThere=!Tree.bDress || K.bShown;
        const double Away=FVector2D::Distance(FVector2D(Tree.At.X,Tree.At.Y),FVector2D(Me.X,Me.Y));
        const bool bNear=bThere && Away<13. && FMath::Abs(Me.Z-Tree.At.Z)<9.;
        if(bNear && !Tree.bNear && T>Tree.Next) { Tree.Next=T+30.; Sounds.Play(S::magic_sparkle,.45); K.Show=FMath::Max(K.Show,2.4); }
        Tree.bNear=bNear;
        if(Dt>0. && K.Show>0. && bThere && Away<40.) for(int i=0;i<2;i++) {
            const double A=Any(0.,2.*PI), U=FMath::Sqrt(Any(0.,1.)), R=Tree.High*.33*U;
            Fx.Emit(Tree.At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Tree.High*(1.02-.86*U)),FVector(Any(-.3,.3),Any(-.3,.3),Any(-.9,.1)),FLinearColor(1.f,float(Any(.7,.95)),float(Any(.3,.8)),1.f),EIslandMask::Core,Any(.8,1.6),Any(.03,.08),0.,.8);
        }
    }

    // ---- Breath in the cold air: his own, and that of whoever is close to him.
    const double Cold=FMath::Max(Game.weather.white,Snowfield(P.x,P.y,P.z));
    if(Cold>.35 && Dt>0. && T>=K.NextBreath && !Game.Swimming()) {
        K.NextBreath=T+Any(.35,.6);
        const auto Cloudlet=[&](const FVector& Mouth,double Yaw) {
            for(int i=0;i<3;i++) Fx.Emit(Mouth+FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)*.05*i,FVector(FMath::Cos(Yaw)*Any(.35,.6),FMath::Sin(Yaw)*Any(.35,.6),Any(.05,.16)),FLinearColor(.93f,.96f,1.f,.20f),EIslandMask::Smoke,Any(.8,1.3),.035,.15,-.02,Any(-1.,1.));
        };
        // (His own comes with his steps: IslandSporen.cpp.)
        // Somebody nearby, each in his own time.
        for(int Try=0;Try<6;Try++) {
            const FFolk& F=Folk[Fx.Random.RandRange(0,Folk.Num()-1)];
            if(F.Person<0 || F.Size<.5 || FVector2D::DistSquared(F.Spot,FVector2D(Me.X,Me.Y))>20.*20.) continue;
            const double Yaw=FMath::DegreesToRadians(F.Face);
            Cloudlet(FVector(F.Spot.X+FMath::Cos(Yaw)*.2,F.Spot.Y+FMath::Sin(Yaw)*.2,F.Height+(TownChild(F)?1.12:1.55)*F.Size),Yaw); break;
        }
    }
}
