// The hidden director, drawn and heard. A story (IslandRegieEerst.cpp and further) fills a list of things, people, lamps and sounds out of its state and the
// clock; here is one pencil for any such list: a row of instances for every model of /Game/Wonder, a small troupe of people who play whatever is asked, six
// lamps for whatever burns nearest, and the picture while something carries him. And the drawings he made in the sky with his own stars.
#include "IslandGame.h"
#include "IslandAlbum.h"
#include "IslandNaamklank.h"
#include "IslandPaint.h"
#include "IslandRegieSpul.h"
#include "IslandRegieSpeler.h"
#include "IslandGeheim.h"
#include "IslandWeet.h"
#include "IslandMorgen.h"
#include "IslandSamenBank.h"
#include "IslandView.h"
#include "IslandSamenGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"
#include "IslandHero.inl"
#include "IslandTownsfolk.inl"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace regieshow
{
using IslandTown::EDo;
constexpr int Models1=int(regie::Model::Count), Lamps1=6, Gives=4;
const FTransform Nowhere(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector At3(const regie::V& A) { return FVector(A.x,A.y,A.z); }
// Do re mi sol la: whatever is played in whatever order, it is a tune.
double Note(int n) { static const double Five[]={1.,1.12246,1.25992,1.49831,1.68179}; const int k=((n%10)+10)%10; return Five[k%5]*(k>=5?2.:1.); }
struct FTroop { int Id=-1; double Big=1.; int Key=-1; bool bNew=false; };
struct FRow1 { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; TArray<float> Rows; TArray<FVector4f> Deck; int Used=0,Before=0; };      // Deck: where the tiles were last asked for, and what came out
// In the towns the tiles are drawn up to sixteen centimetres above the ground that the stories know: whatever stands there is lifted by that, and what flies is not.
// Asked again only for what has moved, so a scene that stands still costs nothing.
double Tiles(const FIslandRoadDeck& Road,double X,double Y,double Z,FVector4f& Seen)
{
    if(FMath::Square(X-Seen.X)+FMath::Square(Y-Seen.Y)>.04 || FMath::Abs(Z-Seen.W)>.5 || Seen.X==0.f) {
        const double Soil=island::Surface(X,Y),Over=Z-Soil,Lies=Over<-1.5 || Over>8.?0.:Road.Rise(X,Y,Soil); Seen=FVector4f(float(X),float(Y),float(Lies*FMath::Clamp((8.-Over)/3.,0.,1.)),float(Z));
    }
    return Seen.Z;
}
}

struct FRegieShow
{
    regieshow::FRow1 Rows[regieshow::Models1]; bool bTried=false,bAny=false;
    TArray<regieshow::FTroop> Troupe[int(regie::Role::Count)];                 // who can play what
    AIslandPilot::FPuppet Selves[2]; samen::Face Worn[2]; bool bDressed[2]{},bStone[2]{}; double SelfClock=0.; FVector4f SelfDeck[2];
    struct FMural { UStaticMeshComponent* Body=nullptr; UMaterialInstanceDynamic* Skin=nullptr; UTexture* Shown=nullptr; UTexture* Below=nullptr; bool bUsed=false; FVector4f Deck{0.f,0.f,0.f,0.f}; } Murals[Weet::Walls]; TStrongObjectPtr<UTexture2D> Old[3]; bool bMurals=false; FVector Snap=FVector::ZeroVector;
    UPointLightComponent* Lamps[regieshow::Lamps1]{}; double Lit[regieshow::Lamps1]{};
    RegieView View; bool bRiding=false; int Seated=-1; double In=0.,FromFov=72.,HandX=0.,HandY=0.,Arms=0.; FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
    regie::Scene Sky; double NextSky=0.,Bright=0.; int Asked=0,AskWait=0,AskLeft=0,Did=0; bool bWas=false;
    bool bLaid=false,bStood=false; TStrongObjectPtr<UTexture2D> Sheet; int SheetOf=-1,Turned=-1,Scratch=-1; double TurnedAt=-9.;      // the little book (FSketch::Boekje)
};

// They are added to the people of the island after everybody else: whoever has a number keeps it.
void AIslandPilot::CrewRegie()
{
    using namespace regieshow;
    if(!RegieShow) RegieShow=MakeShared<FRegieShow>();
    auto& S=*RegieShow;
    if(S.Troupe[0].Num()) return;
    const auto Somebody=[&](regie::Role Role,EFigure Set,int Nth,int Do) {
        const int Id=AddFolk(Set,Nth,HomeX,HomeY,Terrain(HomeX,HomeY)-30.,0.,0.,false);
        FFolk& F=Folk[Id]; F.bHeld=F.bDeck=true; F.bFaces=false; F.Rolls=255; Busy(Id,Do); F.Rolls=255;
        FTroop One; One.Id=Id; One.Big=F.Size; F.Size=.001; S.Troupe[int(Role)].Add(One);
    };
    for(int i=0;i<13;i++) Somebody(regie::Role::Child,EFigure::Kids,5200+i*7,int(EDo::Cheer));
    for(int i=0;i<11;i++) Somebody(regie::Role::Grown,EFigure::Town,5300+i*11,int(EDo::Clap));
    for(int i=0;i<4;i++) Somebody(regie::Role::Drummer,EFigure::Kids,5400+i*5,int(EDo::Walk));
    for(int i=0;i<2;i++) Somebody(regie::Role::Clown,EFigure::Town,5500+i,int(EDo::Wave));
    for(int i=0;i<2;i++) {
        FFolk& F=Folk[S.Troupe[int(regie::Role::Clown)][i].Id];
        for(int k=0;k<int(UE_ARRAY_COUNT(IslandTown::People));k++) if(FCString::Strstr(IslandTown::People[k].Mesh,i?TEXT("SM_town_clownin."):TEXT("SM_town_clown."))) { F.Person=int16(k); F.Goes=uint8(EDo::Walk); Recast(S.Troupe[int(regie::Role::Clown)][i].Id); S.Troupe[int(regie::Role::Clown)][i].Big=1.; }
    }
    Somebody(regie::Role::Dog,EFigure::Dog,3,int(EDo::Idle));
}

bool AIslandPilot::DressRegie()
{
    using namespace regieshow;
    if(!RegieShow) RegieShow=MakeShared<FRegieShow>();
    auto& S=*RegieShow;
    if(S.bTried) return S.bAny;
    S.bTried=true;
    for(int k=1;k<Models1;k++) {
        const FString Name=ANSI_TO_TCHAR(regie::ModelName(regie::Model(k)));
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Wonder/SM_%s.SM_%s"),*Name,*Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh) { UE_LOG(LogTemp,Display,TEXT("ISLAND_REGIE no model %s"),*Name); continue; }
        auto* Body=NewObject<UInstancedStaticMeshComponent>(this);
        Body->SetupAttachment(GetRootComponent()); Body->SetMobility(EComponentMobility::Movable); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh); Body->SetHasPerInstancePrevTransforms(true); Body->SetNumCustomDataFloats(Gives); Body->bAffectDistanceFieldLighting=false;
        using M=regie::Model;
        const M Is=M(k); const bool bAir=Is==M::Beam || Is==M::Smoke || Is==M::Star || Is==M::Bloom || Is==M::Spark || Is==M::Line || Is==M::Ring || Is==M::Popcorn || Is==M::Jet || Is==M::Eyes || Is==M::Step || Is==M::Wisp || Is==M::MouseRoom || Is==M::Zed || Is==M::Leaf || Is==M::Feather || Is==M::Bubble || Is==M::Heart || Is==M::Coin || Is==M::Flame || Is==M::Bow || Is==M::Flowers;
        Body->SetCastShadow(!bAir);
        const bool bFar=Is==M::Saucer || Is==M::Beam || Is==M::Smoke || Is==M::Duck || Is==M::Whale || Is==M::Calf || Is==M::Fluke || Is==M::Star || Is==M::Line || Is==M::Spark || Is==M::Bloom || Is==M::Rocket || Is==M::Balloon || Is==M::Moon || Is==M::Bow || Is==M::Goose || Is==M::GooseWing || Is==M::Dragon || Is==M::Wing;
        if(!bFar) Body->SetCullDistance(Is==M::Popcorn || Is==M::Windup || Is==M::Pancake?18000.f:60000.f);
        for(int i=0;i<4;i++) Body->AddInstance(Nowhere,false);
        Body->RegisterComponent(); Body->SetVisibility(false);
        S.Rows[k].Body=Body; S.bAny=true;
    }
    for(int i=0;i<Lamps1;i++) {
        auto* Lamp=NewObject<UPointLightComponent>(this);
        Lamp->SetupAttachment(GetRootComponent()); Lamp->SetMobility(EComponentMobility::Movable); Lamp->IntensityUnits=ELightUnits::Candelas; Lamp->Intensity=0.f; Lamp->CastShadows=false; Lamp->SourceRadius=12.f;
        Lamp->VolumetricScatteringIntensity=.3f; Lamp->RegisterComponent(); Lamp->SetVisibility(false); S.Lamps[i]=Lamp;
    }
    return S.bAny;
}

void AIslandPilot::AnimateRegie(double Dt)
{
    using namespace regieshow; using M=regie::Model;
    auto& G=Game.regie; const bool bModels=DressRegie(); auto& S=*RegieShow;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // What only the screen knows. In a test of something else the island stays quiet; a line of the photo list can ask for one: regie=1..6, regieage= seconds along.
    G.leads=!bTest || IslandTune(TEXT("regieleads"),0.)>.5; G.busy=InMenu() || bPhoto || LaunchCam>=0.; G.look=FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw); G.lens={Eye.X,Eye.Y,Eye.Z}; G.sees=true;
    if(Dt>0. || !G.today) { const FDateTime Now=FDateTime::Now(); G.today=Now.GetYear()*372+Now.GetMonth()*31+Now.GetDay(); }
    if(const int Wish=int(IslandTune(TEXT("regie"),0.)); Wish>0 && Wish<regie::Stories) {
        const int Key=Wish*100000+int(IslandTune(TEXT("atx"),0.)*7.+IslandTune(TEXT("aty"),0.)*13.)%90000;
        if(S.Asked!=Key) { S.Asked=Key; S.AskWait=8; S.AskLeft=18; if(G.mine.On()) G.Ends(G.mine); }
        // Only when he is where the line of the list puts him, and for six seconds long: whoever flies has no pace yet at the first picture.
        const bool bThere=IslandTune(TEXT("atx"),0.)==0. || FMath::Abs(Game.Player().x-IslandTune(TEXT("atx"),0.))+FMath::Abs(Game.Player().y-IslandTune(TEXT("aty"),0.))<400.*(Game.active!=island::Foot)+40.;
        if(S.AskWait==0 && S.AskLeft>0) { S.AskLeft--; S.AskWait=20; }
        if(S.AskWait>0 && --S.AskWait==0) {
            bool bOn=false; for(int Try=0;Try<40 && !bOn && bThere;Try++) bOn=G.Begin(Game,regie::Story(Wish));
            if(bOn) S.AskLeft=0;
            const double Age=IslandTune(TEXT("regieage"),0.); if(bOn && Age>0.) { Control Still; Still.viewYaw=ViewYaw; RegieKid Kid; const bool bKid=IslandTune(TEXT("regiekind"),0.)>.5; for(double T=0.;T<Age;T+=1./60.) { if(bKid) Kid.Play(Game,Still,1./60.); Game.Step(Still,1./60.); } if(bKid) { G.moments.clear(); ViewYaw=FMath::Atan2(G.mine.y-Game.Player().y,G.mine.x-Game.Player().x); } }      // regiekind=1: a child has played along all that time
            if(!S.AskLeft) UE_LOG(LogTemp,Display,TEXT("ISLAND_REGIE %d asked: %s at %.0f %.0f %.1f"),Wish,bOn?TEXT("begun"):TEXT("does not fit here"),G.mine.x,G.mine.y,G.mine.z);
        }
    } else if(S.Asked) { S.Asked=0; if(bTest && G.mine.On()) G.Ends(G.mine); }          // the pictures after it are of something else
    // An island where he already did so many things, for the pictures of his garden, the walls and the statues: regiedaden=
    if(const int Did=int(IslandTune(TEXT("regiedaden"),0.)); Did>0 && G.weet && S.Did!=Did) {
        S.Did=Did; G.gifts=(uint64_t(1)<<FMath::Min(Did,int(Regie::Gift::Count)))-1; auto& W=*G.weet; W.deeds=Did; W.painted.fill(FMath::Max(1,Did-1)); W.statues=Did>=9?15u:Did>=5?1u:0u; W.tree=Did*14.;
    }
    if(G.geheim && G.geheim->Ready() && !S.bLaid) { S.bLaid=true; int Lies=0,Feasts=0; const int All=Geheim::Chains()*Geheim::Chain; for(int k=0;k<int(G.geheim->spots.size());k++) (k<All?Lies:Feasts)+=G.geheim->spots[size_t(k)].here; UE_LOG(LogTemp,Display,TEXT("ISLAND_GEHEIM %d of %d lie on the island, %d feasts"),Lies,All,Feasts); }
    // Where what the island remembers stands: once in the log, so that a film can be sent there.
    if(G.weet && G.weet->Ready() && !S.bStood) { S.bStood=true; static const TCHAR* Kinds[]={TEXT("wall"),TEXT("statue"),TEXT("stall"),TEXT("gate"),TEXT("tree"),TEXT("book"),TEXT("toy")}; for(const auto& T:G.weet->things) UE_LOG(LogTemp,Display,TEXT("ISLAND_WEET %s %d %s %.1f %.1f %.1f yaw %.3f"),Kinds[FMath::Clamp(int(T.kind),0,6)],T.nth,T.here?TEXT("at"):TEXT("nowhere"),T.x,T.y,T.z,T.yaw); }

    const bool bShown=!bGarage && !bDress;
    // What he wears now: out of his own cupboard, for there is not always a line to the other children (in a film there is none).
    samen::Face Own; { const auto& L=Saga.look; Own.head=uint8(L.head); Own.outfit=uint8(L.outfit); Own.hat=uint8(L.hat); Own.skin=uint8(L.skin); Own.hair=uint8(L.hair); Own.top=uint8(L.top); Own.lower=uint8(L.lower); Own.shoes=uint8(L.shoes); Own.hatTint=uint8(L.hatTint); }
    // ---- The pictures he made in the sky with his stars: they stay there, every clear night, each on a side of its own.
    {
        const double Want=bShown && Game.Roof(Game.Player().x,Game.Player().y,Game.Player().z)>Game.Player().z+30.?FMath::Clamp((Game.weather.Night()-.45)*2.4,0.,1.)*FMath::Clamp(1.4-2.*Game.weather.rain,0.,1.):0.;
        S.Bright+=(Want-S.Bright)*(Dt>0.?1.-FMath::Exp(-Dt*.8):1.); S.Sky.Clear();
        if(S.Bright>.02 && G.sky.size()) for(size_t i=0;i<G.sky.size();i++) {
            const int k=G.sky[i]; const double Yaw=k*PI*.25+.2;
            regie::Heaven(k,Eye.X,Eye.Y,Eye.Z,Yaw,60.+Game.time,S.Bright*(.62+.12*FMath::Sin(Game.time*.7+k)),S.Sky,900.,135.,.50+.13*(k%3));
        }
    }
    const regie::Scene& Stage=G.scene; const bool bOn=bShown && bModels && (Stage.props.size() || S.Sky.props.size());
    const double Reach=GetWorld()?FMath::Clamp(double(GetWorld()->GetDeltaSeconds()),.004,.1)*150.+.6:3.;

    // ---- The things.
    if(bOn || S.bWas) {
        for(auto& R:S.Rows) R.Used=0;
        // The colours that somebody wears (regie::Wears): the doll of him has his own cap.
        const auto Worn=[&](uint32 Tint) {
            const int Part=int(Tint>>8&7u),Slot=int(Tint&255u); const samen::Face Is=!Samen || Slot==regie::Me(Game) || Slot>=samen::Most?Own:Samen->Buddies[Slot].Face; using namespace IslandHero;
            const auto Of=[](uint32 C) { return FLinearColor(float(C>>16&255u)/255.f,float(C>>8&255u)/255.f,float(C&255u)/255.f); }; const auto Own=[](const FLinearColor& C) { return FLinearColor(FMath::Pow(C.R,1.f/2.2f),FMath::Pow(C.G,1.f/2.2f),FMath::Pow(C.B,1.f/2.2f)); };
            const FPart& Suit=Outfits[FMath::Clamp(int(Is.outfit),0,int(EOutfit::Count)-1)]; const FPart& Hat=Hats[FMath::Clamp(int(Is.hat),0,int(EHat::Count)-1)];
            switch(Part) { case 0: return Of(Dye(EDye::Skin,Is.skin)); case 1: return Of(Dye(EDye::Hair,Is.hair)); case 2: return Is.top>0?Of(Dye(EDye::Top,Is.top)):Own(Suit.Tint[0]); case 3: return Is.lower>0?Of(Dye(EDye::Lower,Is.lower)):Own(Suit.Tint[1]); default: return Is.hat==0?Of(Dye(EDye::Hair,Is.hair)):Is.hatTint>0?Of(Dye(EDye::Hat,Is.hatTint)):Own(Hat.Tint[0]); }
        };
        const auto Lay=[&](const regie::Prop& P,bool bLand) {
            const int k=int(P.what); if(k<=0 || k>=Models1 || P.size<=.0005) return; auto& R=S.Rows[k]; if(!R.Body) return;
            double X=P.size*P.wide,Y=X,Z=P.size*P.squash;
            if(P.what==M::Rope || P.what==M::Line || P.what==M::Carpet || P.what==M::Bow) { Y=P.size; Z=P.size; }
            else if(P.what==M::Curtain) X=P.size;
            else { const double Fat=FMath::Clamp(1./FMath::Sqrt(FMath::Max(.05,P.squash)),.8,1.25); X*=Fat; Y*=Fat; }
            const int n=R.Used++; if(R.Now.Num()<=n) { R.Now.SetNum(n+8); R.Rows.SetNum((n+8)*Gives); }
            if(R.Deck.Num()<=n) R.Deck.SetNum(n+8);
            const double High=bLand?Tiles(RoadDeck,P.x,P.y,P.z,R.Deck[n]):0.;
            R.Now[n]=FTransform(FRotator(FMath::RadiansToDegrees(P.pitch),FMath::RadiansToDegrees(P.yaw),FMath::RadiansToDegrees(P.roll)).Quaternion(),FVector(P.x,P.y,P.z+High)*100.,FVector(X,Y,FMath::Max(.001,Z)));
            float* D=&R.Rows[n*Gives];
            if(P.tint>>24) { const FLinearColor C=Worn(P.tint); D[0]=C.R; D[1]=C.G; D[2]=C.B; }
            else for(int i=0;i<3;i++) D[i]=float(P.tint>>(16-8*i)&255u)/255.f;      // as it is seen: the material makes light of it
            D[3]=float(P.glow);
        };
        if(bShown) { for(const auto& P:Stage.props) Lay(P,true); for(const auto& P:S.Sky.props) Lay(P,false); }
        // Never tell the engine that such a row is dirty (the last word of SetCustomData, the last but one of BatchUpdate). Then it makes the row anew, and a new row counts as
        // something that never moves (FPrimitiveSceneProxy::bAlwaysHasVelocity is only set by UpdateInstances_RenderThread): everything that walks or hops is smeared. Without it the numbers go over by themselves.
        // Only in a test: the old ways (-RegieRij=1 or 2, or regierij= in a line of the list), and in the log what the engine was told.
        static const int Rij=[] { int N=0; FParse::Value(FCommandLine::Get(),TEXT("RegieRij="),N); return N; }();
        const int Way=bTest?Rij+int(IslandTune(TEXT("regierij"),0.)):0; double Most=0.; int Moves=0,Stands=0,Jumps=0,First=0,Who=0;
        for(auto& R:S.Rows) if(R.Body) {
            const int Rooms=R.Body->GetInstanceCount();
            if(!R.Used) { if(R.Body->IsVisible()) R.Body->SetVisibility(false); R.Before=0; continue; }
            if(R.Used>Rooms) { TArray<FTransform> More; More.Init(Nowhere,FMath::DivideAndRoundUp(R.Used-Rooms,8)*8); R.Body->AddInstances(More,false); }
            const int Many=R.Body->GetInstanceCount(); if(R.Now.Num()<Many) { R.Now.SetNum(Many); R.Rows.SetNum(Many*Gives); }
            for(int i=R.Used;i<Many;i++) R.Now[i]=Nowhere;
            // The list may begin anywhere: whatever jumps was not there a moment ago, and leaves no smear.
            if(R.Was.Num()<Many) R.Was.SetNum(Many);
            for(int i=0;i<Many;i++) if(i>=R.Before || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>FMath::Square(Reach*100.)) { if(i<R.Used) (i<R.Before?Jumps:First)++; R.Was[i]=R.Now[i]; }
            if(bTest) for(int i=0;i<R.Used;i++) { const double Far=FVector::Dist(R.Now[i].GetLocation(),R.Was[i].GetLocation()); (Far>.05?Moves:Stands)++; if(Far>Most) { Most=Far; Who=int(&R-&S.Rows[0]); } }
            R.Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>(R.Now.GetData(),Many),TArray<FTransform>(R.Was.GetData(),Many),false,Way==2,true);
            R.Body->SetCustomData(0,R.Used-1,TConstArrayView<float>(R.Rows.GetData(),R.Used*Gives),Way==1);
            if(!R.Body->IsVisible()) R.Body->SetVisibility(true);
            FMemory::Memcpy(R.Was.GetData(),R.Now.GetData(),Many*sizeof(FTransform)); R.Before=R.Used;
        }
        S.bWas=bOn;
        if(bTest && bOn) { static uint64 Last=0; static int Twice=0; Twice+=Last==GFrameCounter; Last=GFrameCounter; if(GFrameCounter%97==0) UE_LOG(LogTemp,Display,TEXT("ISLAND_REGIE_RIJ way %d: %d move, %d stand, %d jump, %d first, furthest %s %.1f cm, step %.1f ms, twice in a picture %d"),Way,Moves,Stands,Jumps,First,Who?ANSI_TO_TCHAR(regie::ModelName(regie::Model(Who))):TEXT("-"),Most,1000.*Dt,Twice); }
    }

    // ---- The people. Whoever plays a part keeps it as long as it is asked for.
    if(S.Troupe[0].Num() && Folk.Num()>S.Troupe[int(regie::Role::Dog)][0].Id) {
        for(int r=0;r<int(regie::Role::Count);r++) if(regie::Role(r)!=regie::Role::Self) {
            auto& T=S.Troupe[r]; TArray<const regie::Actor*,TInlineAllocator<32>> Want;
            if(bShown) for(const auto& A:Stage.actors) if(int(A.who)==r) Want.Add(&A);
            const auto KeyOf=[](const regie::Actor& A) { return FMath::Max(0,A.nth); };      // below nought means nobody: he would stay behind when the story is over
            for(auto& One:T) if(One.Key>=0 && !Want.ContainsByPredicate([&](const regie::Actor* A) { return KeyOf(*A)==One.Key; })) { One.Key=-1; Folk[One.Id].Size=.001; }
            for(const auto* A:Want) {
                FTroop* One=T.FindByPredicate([&](const FTroop& Each) { return Each.Key==KeyOf(*A); });
                if(!One) { One=T.FindByPredicate([](const FTroop& Each) { return Each.Key<0; }); if(!One) continue; One->Key=KeyOf(*A); One->bNew=true; }
                FFolk& F=Folk[One->Id]; const bool bWalks=A->does==regie::Act_::Walk;
                static const EDo Does[]={EDo::Stand,EDo::Walk,EDo::Wave,EDo::Cheer,EDo::Clap,EDo::Dance,EDo::Point,EDo::Hop,EDo::Talk};
                const uint8 Do=uint8(Does[FMath::Clamp(int(A->does),0,int(regie::Act_::Count)-1)]); if(F.Person>=0 && !bWalks && F.Does!=Do) F.Does=Do;
                F.Reach=bWalks?1.e9:0.; F.Pause=0.; F.bBack=false; F.Along=1.; F.bAct=!bWalks; F.Calm=0.; F.RunLeft=0.; F.Off=FVector2D::ZeroVector;
                F.Spot=F.Home=FVector2D(A->x,A->y); F.Height=F.Z=F.ZEnd=A->z; const double Face1=FMath::RadiansToDegrees(A->yaw); if(One->bNew) F.Face=Face1; else if(Dt>0.) F.Face+=FMath::Clamp(FMath::FindDeltaAngleDegrees(F.Face,Face1),-Dt*280.,Dt*280.);
                F.Heading=F.Face; F.Size=One->bNew?.001:One->Big*A->size; One->bNew=false;
            }
        }
    }
    // He himself, as large as a house.
    {
        S.SelfClock+=Dt; int n=0;
        if(bShown) for(const auto& A:Stage.actors) if(A.who==regie::Role::Self && n<2) {
            using IslandHero::EClip; auto& One=S.Selves[n]; const samen::Face Is=A.nth<0 || A.nth==regie::Me(Game) || !Samen?Own:Samen->Buddies[A.nth&7].Face;
            if(!S.bDressed[n] || !(S.Worn[n]==Is) || S.bStone[n]!=A.stone) {
                SamenDress(One,Is); S.Worn[n]=Is; S.bDressed[n]=true; S.bStone[n]=A.stone;
                // Of stone: every colour of him the same grey, a little darker in his hair and his trousers.
                if(A.stone) for(auto* Part:One.Body) if(Part) for(int i=0;i<Part->GetNumMaterials();i++) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(i))) { static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")}; static const float Grey[]={.42f,.33f,.28f,.46f}; for(int t=0;t<4;t++) Skin->SetVectorParameterValue(Slots[t],FLinearColor(Grey[t],Grey[t]*.97f,Grey[t]*.90f)); }
            }
            static const EClip Acts[]={EClip::Idle,EClip::Walk,EClip::Wave,EClip::Cheer,EClip::Clap,EClip::Dance,EClip::Point,EClip::Hop,EClip::Talk};
            // A giant moves slowly: that is how one sees that he is large.
            Perform(One,&IslandHero::Clips[int(Acts[FMath::Clamp(int(A.does),0,int(regie::Act_::Count)-1)])],S.SelfClock*30./FMath::Max(1.,FMath::Sqrt(A.size)*.72)+n*40.,Dt,.4);
            Stand(One,FTransform(FRotator(0.,FMath::RadiansToDegrees(A.yaw)-90.,0.),FVector(A.x,A.y,A.z+Tiles(RoadDeck,A.x,A.y,A.z,S.SelfDeck[n]))*100.,FVector(A.size)),true); n++;
        }
        for(;n<2;n++) if(S.Selves[n].bSeen) Stand(S.Selves[n],S.Selves[n].Was,false);
    }

    // ---- The walls with his picture on them.
    RegieMurals(bShown);

    // ---- The lamps: the six that matter most to where he looks from, each swelling and dying instead of jumping on.
    {
        TArray<int,TInlineAllocator<64>> Best; const auto Cost=[&](int i) { const auto& L=Stage.glims[size_t(i)]; return FVector::Dist(FVector(L.x,L.y,L.z),Eye)/FMath::Max(.2,double(L.power)); };
        if(bShown) for(int i=0;i<int(Stage.glims.size());i++) if(Stage.glims[size_t(i)].power>.02f && FVector::DistSquared(FVector(Stage.glims[size_t(i)].x,Stage.glims[size_t(i)].y,Stage.glims[size_t(i)].z),Eye)<260.*260.) Best.Add(i);
        Best.Sort([&](int A,int B) { return Cost(A)<Cost(B); });
        for(int i=0;i<Lamps1;i++) if(auto* Lamp=S.Lamps[i]) {
            const bool bLit=i<Best.Num();
            if(bLit) {
                const auto& L=Stage.glims[size_t(Best[i])]; const FVector To(L.x,L.y,L.z); if(FVector::DistSquared(Lamp->GetComponentLocation(),To*100.)>FMath::Square(400.)) S.Lit[i]=0.;
                S.Lit[i]=FMath::Min(1.,S.Lit[i]+(Dt>0.?Dt*4.:1.)); Lamp->SetWorldLocation(To*100.); Lamp->SetLightColor(FLinearColor(L.r,L.g,L.b)); Lamp->SetAttenuationRadius(L.reach*100.f);
                Lamp->SetIntensity(float(L.power*S.Lit[i]*(.6+.4*Game.weather.Night())*IslandTune(TEXT("regielamp"),26.)));
            } else S.Lit[i]=0.;
            if(Lamp->IsVisible()!=bLit) Lamp->SetVisibility(bLit);
        }
    }
    if(!Game.regie.Busy() || bPhoto) S.bRiding=false;
    if(Dt<=0. || !bShown) { G.moments.clear(); return; }
    RegieSounds(Dt);
}

// The photograph that was taken of his deed, made into paint on a wall (M_WonderMuur). The last deed is the newest photograph, and so on back.
void AIslandPilot::RegieMurals(bool bShown)
{
    auto& S=*RegieShow; const auto& Stage=Game.regie.scene; for(auto& M:S.Murals) M.bUsed=false;
    if(bShown && Stage.murals.size()) {
        if(!S.bMurals) { S.bMurals=true; for(int k=0;k<3;k++) S.Old[k].Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Wonder/Boekje/T_Muur_%d.T_Muur_%d"),k,k),nullptr,LOAD_NoWarn|LOAD_Quiet)); }
        const int Deeds=Game.regie.weet?Game.regie.weet->deeds:0;
        const auto Photo=[&](int Wall,int Deed)->UTexture* {
            UTexture* Old=S.Old[Wall%3].Get(); if(Deed<=0 || !Album) return Old;
            int Back=FMath::Max(0,Deeds-Deed); for(int i=Album->All.Num()-1;i>=0;i--) if(Album->All[i]->Why==TEXT("wonder") && Back--==0) { UTexture* Is=AlbumPicture(i); return Is?Is:Old; }
            return Old;
        };
        for(const auto& W:Stage.murals) {
            if(W.wall<0 || W.wall>=Weet::Walls) continue;
            auto& M=S.Murals[W.wall];
            if(!M.Body) {
                auto* Plate=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")); auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wonder/M_WonderMuur.M_WonderMuur"),nullptr,LOAD_NoWarn|LOAD_Quiet); if(!Plate || !Paint) continue;
                M.Body=NewObject<UStaticMeshComponent>(this); M.Body->SetupAttachment(GetRootComponent()); M.Body->SetMobility(EComponentMobility::Movable); M.Body->SetStaticMesh(Plate); M.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); M.Body->SetCastShadow(false); M.Body->bAffectDistanceFieldLighting=false; M.Body->SetCullDistance(22000.f);
                M.Skin=UMaterialInstanceDynamic::Create(Paint,this); M.Body->SetMaterial(0,M.Skin); M.Body->RegisterComponent();
            }
            // The plane of the engine lies flat with its picture to the sky: here it stands, its face along `yaw`.
            const FVector Out(FMath::Cos(W.yaw),FMath::Sin(W.yaw),0.),Right(Out.Y,-Out.X,0.);      // to the right for whoever stands before it: then its rows run down
            M.Body->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Right,Out).ToQuat(),(regieshow::At3(W.at)+FVector(0.,0.,regieshow::Tiles(RoadDeck,W.at.x,W.at.y,W.at.z,M.Deck)))*100.,FVector(4.4,3.,1.))); M.bUsed=true;
            UTexture *Now1=Photo(W.wall,W.deed),*Below=Photo(W.wall,W.under);
            if(Now1 && M.Shown!=Now1) { M.Shown=Now1; M.Skin->SetTextureParameterValue(TEXT("Foto"),Now1); } if(Below && M.Below!=Below) { M.Below=Below; M.Skin->SetTextureParameterValue(TEXT("Onder"),Below); }
            M.Skin->SetScalarParameterValue(TEXT("Klaar"),float(W.done));
        }
    }
    for(auto& M:S.Murals) if(M.Body && M.Body->IsVisible()!=M.bUsed) M.Body->SetVisibility(M.bUsed);
}
// Where the photographer stands for such a picture: he and what he met beside each other, and his face to be seen (AlbumStand).
bool AIslandPilot::RegieStand(FVector& From,FVector& To) const
{
    if(!RegieShow || RegieShow->Snap.IsZero()) return false;
    const Pose P=Game.Real(); const FVector Him(P.x,P.y,P.z+(Game.regie.part.seat>=0?.7:.95)),It=RegieShow->Snap; const double Apart=FMath::Min(FVector::Dist2D(Him,It),16.); const FVector Line=(It-Him).GetSafeNormal2D();
    const FVector Mid=Him+Line*Apart*.42+FVector(0.,0.,FMath::Clamp((It.Z-Him.Z)*.3,-.4,2.)); const double Off=2.7+Apart*.95; double Best=-9.;
    for(int i=0;i<24;i++) {
        const double Yaw=P.yaw+(i+.5)*UE_DOUBLE_PI/12.; const FVector Way(FMath::Cos(Yaw),FMath::Sin(Yaw),0.); double Good=.7*FMath::Cos(Yaw-P.yaw)-(Apart>1.2?.9*FMath::Abs(FVector::DotProduct(Way,Line)):0.); if(Good<=Best) continue;
        FVector Eye=Mid+Way*Off+FVector(0.,0.,.5+.10*Off); Eye.Z=FMath::Max(Eye.Z,FMath::Max(Terrain(Eye.X,Eye.Y),0.)+.6);
        if(sight::Open(Game,{Him.X,Him.Y,Him.Z+.1},{Eye.X,Eye.Y,Eye.Z})<.97) continue;
        Best=Good; From=Eye;
    }
    To=Mid; return Best>-9.;
}

// What sounds for a moment, with its puff; and what goes on.
void AIslandPilot::RegieSounds(double Dt)
{
    using namespace regieshow; using N=ESound; using H=regie::Hear; using Mask=EIslandMask;
    auto& G=Game.regie; auto& R=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01;
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const auto Own=[&](const TCHAR* Name,N Else) { return KlankOf(Name,Else); };
    const auto Ring=[&](N Which,double Gain,const FVector& At,double Near,double Rate=1.) { if(Which!=N::Count) Sounds.PlayAt(Which,Gain,At-Eye,ViewYaw,Near,Rate); };
    const double Calm=1.-.45*Game.weather.Night();              // in the dark the same rays are twice as bright
    for(const auto& M:G.moments) {
        const FVector At=At3(M.at); const double Big=M.size,Var=Any(.96,1.05),Far=FVector::Dist(At,Eye); const bool bNear=Far<160.;
        switch(M.what) {
        case H::Whistle: Ring(Own(TEXT("wonder_val"),N::vuur_fluit),.85,At,150.,.62); break;
        case H::Bang: Ring(N::boom_far,.75,At,110.,1.25); Ring(N::landing_thud,.8,At,60.,.7); Toon(EToon::Pof,At,2.4*Big); Toon(EToon::Steentjes,At,1.4*Big); Toon(EToon::Stofring,At,2.*Big); break;
        case H::Thud: Ring(N::landing_thud,.45*FMath::Min(1.6,Big),At,16.,1.1*Var); if(bNear) Toon(EToon::Stofring,At,.8*Big); break;
        case H::Pop: Ring(N::pop,.6,At,18.,(Big>1.2?.75:1.05)*Var+.03*M.n); if(bNear) Toon(EToon::Pof,At,.7*Big); break;
        case H::Tone: Ring(N::lijn_noot,.65,At,22.,Note(M.n)*(Big<.9?1.:.5)); if(bNear) Toon(EToon::Glitter,At,.45*Big); break;
        case H::Click: Ring(N::blok_klik,.6,At,14.,Var); if(bNear) Toon(EToon::Vonken,At,.4*Big); break;
        case H::Launch: Ring(N::wagen_ufo_straal,.7,At,60.,1.); Ring(N::boost_whoosh,.7,At,50.,.85); Toon(EToon::Stofring,At,1.6*Big); break;
        case H::Quack: Ring(Own(TEXT("wonder_reuzenkwaak"),N::wagen_badeend_kwaak),.95,At,70.+20.*Big,(Big>1.?.46:1.)*(1.+.05*(M.n%5))*Var); break;
        case H::Peep: Ring(Own(TEXT("wonder_kuiken"),N::dino_peep),.42,At,16.,(1.55+.12*(M.n%5))*Var); break;
        case H::Splash: MakeSplash(At,.55*Big,FVector::ZeroVector); Ring(Big>1.5?N::splash_big:N::splash_small,FMath::Min(1.,.4+.25*Big),At,14.+16.*Big,(Big>2.?.75:1.)*Var); break;
        case H::Boom: Ring(N::stadion_trom,.8*FMath::Min(1.2,Big),At,34.,(Big>1.?.8:1.)*(1.+.06*(M.n%4))); if(bNear) Toon(EToon::Stofring,At,.5*Big); break;
        case H::Popcorn: Ring(N::wagen_popcorn,.75,At,22.); break;
        case H::Fizz: Ring(N::vuur_ritsel,.5,At,40.,Var); if(bNear) Toon(EToon::Glitter,At,Big); break;
        case H::Song: Ring(N::whale_song,.9,At,130.*FMath::Max(.7,Big),(M.n==1?1.35:M.n==3?.9:1.)*Var); break;
        case H::Blow: {
            Ring(Own(TEXT("wonder_blaas"),N::zuid_spuitgat),.8,At,60.); const double Up=5.5+2.4*Big;
            for(int i=0;i<70;i++) { const double A=Any(0.,2.*PI),Out=Any(0.,1.)*.9; Effects.Emit(At+FVector(Any(-.2,.2),Any(-.2,.2),Any(0.,.6)),FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Up*Any(.55,1.)),FLinearColor(.86f,.95f,1.f,.55f),i%3?Mask::Drop:Mask::Dust,Any(.9,1.9),i%3?.10:.45,i%3?0.:.9,.8f); }
            // Sometimes the sun makes a rainbow in it.
            if(M.n==1) for(int i=0;i<60;i++) { const double U=Any(0.,1.),A=.35+2.4*Any(0.,1.),Rad=5.2+1.6*U; FLinearColor C=FLinearColor::MakeFromHSV8(uint8(200*U),210,255); C.A=.5f; Effects.Emit(At+FVector(FMath::Cos(A)*Rad*.8,FMath::Cos(A)*Rad*.6,FMath::Sin(A)*Rad),FVector(0.,0.,-.15),C,Mask::Glint,Any(1.,2.2),.35,0.,0.f); }
            break; }
        case H::Giggle: Ring(M.n==2?N::boem_giechel:N::samen_giechel,.6,At,24.,(M.n==1?1.2:M.n==2?1.4:1.)*Var); break;
        case H::Chime: Ring(N::chime_win,.7,At,40.,1.+.08*(M.n%4)); if(bNear) Toon(EToon::Glitter,At,1.1*Big*Calm); break;
        case H::Twinkle: Ring(Own(TEXT("wonder_ster"),N::chime_star),.42*FMath::Max(.6,Big),At,40.,Note(M.n)); if(bNear && Big>.55) Toon(EToon::Glitter,At,.7*Big*Calm); break;
        case H::Fanfare: Ring(N::fanfare_hero,.8,At,60.); break;
        case H::Cheer: Ring(N::kids_yay,.65,At,30.,Var); Ring(N::crowd_cheer,.5,At,34.); break;
        case H::Toot: Ring(M.n==1?N::wagen_harmonica:N::stadion_toeter,.6,At,34.,M.n==1?1.:1.2*Var); break;
        case H::Drumroll: Ring(N::drum_fill,.75,At,40.); break;
        case H::Confetti: Ring(N::pop,.6,At,30.,.8); Toon(EToon::Confetti,At,1.6*Big); break;
        case H::Whoosh: Ring(N::whoosh,.6,At,24.*FMath::Max(1.,Big),(Big>1.?.7:1.)*Var); break;
        case H::Heave: Ring(N::brug_touw,.55,At,16.,.9+.05*FMath::Min(8,M.n%12)); Ring(N::samen_tik,.35,At,14.,Note(M.n%5)); if(bNear) Toon(EToon::Pof,At,.35); break;
        case H::Magic: Ring(N::magic_sparkle,.8,At,50.); Toon(EToon::Glitter,At,2.*Big*Calm); Flare(At,FLinearColor(1.f,.86f,.55f),2600.*Big,22.,.7); break;
        case H::Goodbye: Ring(N::samen_weg,.6,At,60.); if(bNear) Toon(EToon::Hartjes,At,1.2); break;
        // The secrets.
        case H::Ring: Ring(Own(TEXT("wonder_bel"),N::wagen_fiets_bel),.8,At,34.,1.); if(bNear) Toon(EToon::Vonken,At+FVector(0.,0.,.9),.35); break;
        case H::Creak: Ring(Own(TEXT("wonder_piep"),N::gate_creak),.6*FMath::Min(1.,.5+.5*Big),At,20.,1.15*Var); break;
        case H::Rub: Ring(Own(TEXT("wonder_poets"),N::lijn_gum),.75,At,16.,1.+.12*M.n); if(bNear) Toon(EToon::Glitter,At,.5+.25*M.n); break;
        case H::Hoot: Ring(Own(TEXT("wonder_oehoe"),N::dier_uil),.7,At,46.,(1.+.06*(M.n%4))*Var); break;
        case H::Croak: Ring(Own(TEXT("wonder_kwaak"),N::kikker_groot),.6,At,24.,(1.25+.1*(M.n%4))*Var); break;
        case H::Babble: Ring(Own(TEXT("wonder_brabbel"),N::zoef_brabbel),.7,At,24.,(.8+.13*(M.n%5))*Var); break;
        case H::Dig: Ring(Own(TEXT("wonder_schep"),N::zuid_zand),.8,At,18.,(.9+.08*M.n)*Var); if(bNear) { Toon(EToon::Stofring,At,.6); Toon(EToon::Steentjes,At,.35); } break;
        case H::Rumble: Ring(N::noord_steen_wiebel,.75,At,34.,(Big>.8?.75:1.)*Var); if(bNear) Toon(EToon::Stofring,At,.7*Big); break;
        case H::Knock: Ring(Own(TEXT("wonder_klop"),N::blok_hout),M.n?.7:.5,At,20.,(M.n?.95:.7)*Var); if(bNear && M.n) Toon(EToon::Vonken,At,.4); break;
        case H::Call: Ring(Own(TEXT("wonder_hallo"),N::samen_roep),.7*FMath::Min(1.,Big),At,28.,M.n==0?1.1:M.n==1?.86:.68); break;
        case H::Snore: Ring(M.n==2?N::brug_trol_snurk:N::dragon_purr,FMath::Min(.9,.5*Big),At,36.,(Big>1.6?.8:1.15)*Var); break;
        // What the island remembers him with.
        case H::Brush: Ring(Own(TEXT("wonder_kwast"),N::lijn_gum),.45,At,16.,(.8+.05*(M.n%5))*Var); break;
        case H::Leaves: Ring(Own(TEXT("wonder_blad"),N::noord_struik),.65,At,24.,(1.1-.1*FMath::Min(2.,Big))*Var); if(bNear) { Toon(EToon::Glitter,At,.9*Big); Toon(EToon::Glitter,At-FVector(0.,0.,.8),.6*Big); } break;
        case H::Squeak: Ring(Own(TEXT("wonder_knijp"),N::wagen_badeend_kwaak),.5,At,20.,(1.5+.08*(M.n%5))*Var); break;
        // The later ones.
        case H::Honk: Ring(Own(TEXT("wonder_gak"),N::dier_eend),.6,At,40.,(.72+.09*(M.n%4))*Var); break;
        case H::Munch: Ring(Own(TEXT("wonder_smak"),N::boem_kauw),.6,At,24.,(.85+.08*(M.n%4))*Var); if(bNear) Toon(EToon::Pof,At,.25); break;
        case H::Growl: Ring(Own(TEXT("wonder_grom"),N::dragon_purr),.75,At,34.,(Big>1.?.72:.9)*Var); break;
        case H::Burp: Ring(Own(TEXT("wonder_boer"),N::boem_boer),.9,At,50.,(Big>1.?.68:1.)*Var); if(bNear) Toon(EToon::Pof,At,1.6*Big); break;
        case H::Bubbles: Ring(Own(TEXT("wonder_bellen"),N::bubbles),.5,At,26.,(1.1+.1*(Big-1.))*Var); break;
        case H::Baa: Ring(Own(TEXT("wonder_mee"),N::sheep_baa),.6,At,34.,(M.n==1?1.35:M.n==2?.82:1.08)*Var); break;
        case H::Puff: Ring(Own(TEXT("wonder_poef"),N::dragon_puff),.55,At,18.,1.5*Var); if(bNear) Toon(EToon::Pof,At,.3); break;
        case H::Note: Ring(Own(TEXT("wonder_koor"),N::lijn_noot),.6*FMath::Min(1.2,Big),At,30.,FMath::Pow(2.,M.n/12.)); if(bNear) Toon(EToon::Glitter,At,.4*Big); break;
        case H::Photo: RegieShow->Snap=At+FVector(0.,0.,1.1); if(Album) { Album->Last=-99.; AlbumAsk(TEXT("wonder"),-1,-1,.05); } break;
        default: break;
        }
    }
    G.moments.clear();
    for(const auto& One:G.scene.hums) {
        N Which=N::Count; double Reach=60.,Gain=.4;
        switch(One.what) {
        case regie::Loop::Hum: Which=N::wagen_ufo_zoem; Reach=90.; Gain=.42; break;
        case regie::Loop::Band: Which=Own(TEXT("wonder_fanfare"),N::stadion_band_c); Reach=130.; Gain=.6; break;
        case regie::Loop::Musicbox: Which=N::speeldoos; Reach=55.; Gain=.42; break;
        case regie::Loop::Murmur: Which=N::fair_crowd; Reach=60.; Gain=.34; break;
        case regie::Loop::Shimmer: Which=Own(TEXT("wonder_glans"),N::noord_licht); Reach=70.; Gain=.4; break;
        case regie::Loop::Bubble: Which=N::bubbles; Reach=45.; Gain=.35; break;
        default: break;
        }
        const double Far=FVector::Dist(At3(One.at),Eye),K=Gain*One.gain*FMath::Square(FMath::Clamp(1.08-Far/Reach,0.,1.));
        if(Which!=N::Count && K>.008) Sounds.Hold(Which,K,One.rate);
    }
    (void)Dt;
}

// What E does here; nullptr: nothing of ours. He cannot read: the picture beside it says the same (RegiePicture).
const TCHAR* AIslandPilot::RegieWords() const
{
    using W=regie::Word; using T=regie::Story;
    const auto& G=Game.regie; if(G.can.word==W::None) return G.Busy()?TEXT(""):nullptr;
    const regie::Act* A=G.ActOf(G.canOf); const T What=A?A->what:T::None;
    switch(G.can.word) {
    case W::Take: return TEXT("Oppakken!");
    case W::Give: return What==T::Ship?TEXT("Erin zetten!"):TEXT("Geven!");
    case W::Push: return TEXT("Duwen!");
    case W::Pull: return TEXT("Trekken!");
    case W::Board: return What==T::Duck?TEXT("Op de eend!"):What==T::Whale?TEXT("Op de walvis!"):What==T::Parade?TEXT("Meerijden!"):What==T::Cannon?TEXT("In het kanon!"):TEXT("Instappen!");
    case W::Off: return G.peeping?TEXT("Terug"):TEXT("Afstappen");
    case W::Join: return What==T::Parade?TEXT("Meelopen!"):TEXT("Meedoen!");
    case W::Throw: return TEXT("Gooien!");
    case W::Knock: return What==T::Market?TEXT("Spelen!"):TEXT("Kloppen!");
    case W::Launch: return TEXT("Omhoog!");
    case W::Wind: return TEXT("Opwinden!");
    case W::Up: return TEXT("Omhoog gooien!");
    case W::Heave: return TEXT("Hup!");
    case W::Stroke: return TEXT("Aaien");
    case W::Rub: return TEXT("Wrijven!");
    case W::Answer: return TEXT("Opnemen!");
    case W::Phone: return TEXT("Bellen!");
    case W::Turn: return TEXT("Draaien!");
    case W::Look: return TEXT("Kijken!");
    case W::Call: return TEXT("Roepen!");
    case W::Dig: return TEXT("Graven!");
    case W::Sing: return TEXT("Zingen!");
    case W::Hello: return TEXT("Hoi!");
    case W::Paint: return TEXT("Verven!");
    case W::Plant: return TEXT("Planten!");
    case W::Water: return TEXT("Water geven!");
    case W::Shake: return TEXT("Schudden!");
    case W::Climb: return What==T::Giant?TEXT("Op zijn hand!"):What==T::Cloud?TEXT("Op de wolk!"):What==T::Soap?TEXT("In de bel!"):TEXT("Klimmen!");
    case W::Slide: return TEXT("Glijden!");
    case W::Read: return TEXT("Boekje!");
    case W::Flag: return TEXT("Vlag planten!");
    case W::Tickle: return TEXT("Kietelen!");
    case W::Pop: return TEXT("Prik!");
    case W::Toot: return TEXT("Toeteren!");
    case W::Five: return TEXT("High five!");
    case W::Wake: return TEXT("Wakker maken!");
    case W::Cheer: return TEXT("Aanmoedigen!");
    case W::Pump: return TEXT("Pompen!");
    case W::Blow: return TEXT("Uitblazen!");
    default: return TEXT("");
    }
}

Dash::Part RegiePicture(const Game& G)
{
    using W=regie::Word; using T=regie::Story;
    const regie::Act* A=G.regie.ActOf(G.regie.canOf); const T What=A?A->what:T::None;
    switch(G.regie.can.word) {
    case W::Give: return What==T::Ship?Dash::Play::Gear:Dash::Play::Gift;
    case W::Pull: case W::Heave: return Dash::Play::Hook;
    case W::Board: return What==T::Duck?Dash::Play::Swan:What==T::Whale?Dash::Play::Dolphin:Dash::Play::StepIn;
    case W::Off: return Dash::Play::StepOut;
    case W::Join: return What==T::Parade?Dash::Play::Music:Dash::Play::Smile;
    case W::Throw: case W::Up: return Dash::Play::Star;
    case W::Knock: return What==T::Market?Dash::Play::Toys:Dash::Play::Hand;
    case W::Launch: return Dash::Play::Rocket;
    case W::Wind: return Dash::Play::Toys;
    case W::Stroke: case W::Hello: return Dash::Play::Hug;
    case W::Look: return Dash::Play::Lens;
    case W::Sing: case W::Call: return Dash::Play::Music;
    case W::Phone: return Dash::Play::StepIn;
    case W::Dig: return Dash::Play::Chest;
    case W::Rub: return Dash::Play::Star;
    case W::Paint: return Dash::Play::Brush;
    case W::Plant: case W::Shake: return Dash::Play::Tree;
    case W::Water: return Dash::Play::Drop;
    case W::Climb: return Dash::Play::StepIn;
    case W::Slide: return Dash::Play::Glide;
    case W::Read: return Dash::Play::Chart;
    case W::Flag: return Dash::Play::Flag;
    case W::Tickle: case W::Five: case W::Wake: return Dash::Play::Hand;
    case W::Cheer: return Dash::Play::Smile;
    case W::Toot: return Dash::Play::Music;
    case W::Pop: return Dash::Play::Star;
    case W::Pump: return Dash::Play::Hook;
    case W::Blow: return Dash::Play::Drop;
    default: return Dash::Play::Hand;
    }
}

// ---- He sits on it, and the picture that goes with it. It flows in from where the last one stood; afterwards the camera behind him takes over.
bool AIslandPilot::SeatAtRegie(double Dt)
{
    if(!Game.regie.Busy() || Game.regie.peeping || !RegieShow) return false;
    const regie::Seat& Q=Game.regie.seat; auto& S=*RegieShow;
    FVector Ahead(Q.ahead.x,Q.ahead.y,Q.ahead.z),Up(Q.up.x,Q.up.y,Q.up.z); if(Ahead.IsNearlyZero()) Ahead=FVector::ForwardVector;
    const FTransform At(FRotationMatrix::MakeFromXZ(Ahead,Up).ToQuat(),regieshow::At3(Q.at)*100.);
    Cast2.Time+=Dt; S.Arms+=((Q.share>.6?1.:0.)-S.Arms)*(1.-FMath::Exp(-4.*Dt));
    SitHero(At,false,S.Arms<.004?0.:S.Arms,Dt);
    return true;
}
void AIslandPilot::RegieCamera(double Dt,const FTransform& Before,double Angle)
{
    if(!RegieShow) return;
    if(Goodbye()) { const Morgen::Lens L=Game.regie.morgen->View(Game); Camera->SetWorldLocationAndRotation(FVector(L.x,L.y,L.z)*100.,FRotator(FMath::RadiansToDegrees(L.pitch),FMath::RadiansToDegrees(L.yaw),0.)); Camera->SetFieldOfView(float(L.fov)); Camera->PostProcessSettings.MotionBlurAmount=0.f; ViewYaw=L.yaw; ViewPitch=-.1; return; }
    if(Game.regie.peeping) {
        // With his eye before the hole: what is behind it stands still, and he can look round in it a little.
        const auto &A=Game.regie.peepAt,&B=Game.regie.peepTo; auto& S1=*RegieShow; if(!S1.bRiding) { S1.bRiding=true; S1.HandX=Chase.handX; S1.HandY=Chase.handY; } const double T=Game.time;
        const double X=FMath::Clamp(Chase.handX-S1.HandX,-.45,.45),Y=FMath::Clamp(Chase.handY-S1.HandY,-.25,.25); const FVector From(A.x,A.y,A.z+.02*FMath::Sin(T*1.1)),To(B.x,B.y,B.z);
        FRotator Look1=(To-From).Rotation(); Look1.Yaw+=FMath::RadiansToDegrees(X)+.6*FMath::Sin(T*.7); Look1.Pitch+=FMath::RadiansToDegrees(Y)+.4*FMath::Sin(T*.9);
        Camera->SetWorldLocationAndRotation(From*100.,Look1); Camera->SetFieldOfView(float(Game.regie.peepFov)); Camera->PostProcessSettings.MotionBlurAmount=0.f; return;
    }
    auto& S=*RegieShow; const bool Fresh=!S.bRiding || S.Seated!=Game.regie.rides;
    if(Fresh) { S.bRiding=true; S.Seated=Game.regie.rides; S.In=0.; S.From=Before.GetLocation(); S.FromTurn=Before.GetRotation(); S.FromFov=Angle; S.HandX=Chase.handX; S.HandY=Chase.handY; }
    S.View.Step(Game,Game.regie,Chase.handX-S.HandX,Chase.handY-S.HandY,Dt,Fresh); S.HandX=Chase.handX; S.HandY=Chase.handY;
    S.In=FMath::Min(1.,S.In+Dt/1.4); const double K=S.In*S.In*S.In*(S.In*(S.In*6.-15.)+10.);
    const FQuat Turn=FRotator(FMath::RadiansToDegrees(S.View.pitch),FMath::RadiansToDegrees(S.View.yaw),0.).Quaternion();
    Camera->SetWorldLocationAndRotation(FMath::Lerp(S.From,FVector(S.View.x,S.View.y,S.View.z)*100.,K),FQuat::Slerp(S.FromTurn,Turn,K));
    Camera->SetFieldOfView(float(FMath::Lerp(S.FromFov,S.View.fov,K))); Camera->PostProcessSettings.MotionBlurAmount=.10f;
    ViewYaw=S.View.yaw; ViewPitch=FMath::Clamp(S.View.pitch,-.5,.2);
    const regie::Seat& Q=Game.regie.seat; PerchCamera({400+Game.regie.rides,{Q.at.x,Q.at.y,Q.at.z},{Q.ahead.x,Q.ahead.y,Q.ahead.z},{Q.up.x,Q.up.y,Q.up.z}},0,Dt);
}

// ---------------------------------------------------------------- "tot morgen"
// F10, or the door in the menu. True: he does not go yet, the lamps are going out. Pressed once more it is over at once.
bool AIslandPilot::Goodnight(bool bPressed)
{
    auto& E=Game.regie.morgen; const bool bTwice=bank::On() && bank::Stopped()>1;
    if(E && E->On()) { if(bPressed || bTwice) E->skip=true; return !E->Done(); }
    if(bWaking || bTitle || bFilm || bTwice || (bTest && !bPressed)) return false;
    Lore.SaveAge=9.; SaveProgress();                             // first of all: what he did is safe, whatever comes after
    bHelp=bBrowse=bGarage=bMap=bDress=bSamen=false; if(Contest.Active()) Contest.Quit(Game); Game.toybox.open=false;
    E=std::make_shared<Morgen>(); E->Begin(Game,bank::On() && bank::Right()?1:0); Game.weather.Set(Climate::Sunny,20.9); EveningCuts=0;
    return true;
}
bool AIslandPilot::Goodbye() const { return Game.regie.morgen && Game.regie.morgen->Outside(); }
// Read before his hands are: true while the evening falls.
bool AIslandPilot::Dusk()
{
    auto* E=Game.regie.morgen.get(); if(!E || !E->On()) return false;
    const auto* PC=Cast<APlayerController>(GetController()); if(!PC || E->at<.8 || E->skip) return true;
    for(const FKey& K:{EKeys::F10,EKeys::Escape,EKeys::SpaceBar,EKeys::Enter,EKeys::E,EKeys::LeftMouseButton,EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_Special_Left,EKeys::Gamepad_Special_Right}) if(PC->WasInputKeyJustPressed(K)) { E->skip=true; if(bank::On()) bank::Stop(); break; }
    return true;
}
// Behind every step of the game.
void AIslandPilot::Evening(double Dt)
{
    // Through the telephone he stands somewhere else.
    if(const auto* G=Game.regie.geheim.get()) { if(G->trips>Trips && !bFilm) Arrive(); Trips=G->trips; }
    auto* E=Game.regie.morgen.get(); if(!E || !E->On()) return;
    E->After(Game,Globe.Veil.shut?0.:Dt);                        // behind the curtain the evening waits
    if(E->cuts!=EveningCuts) {
        EveningCuts=E->cuts; ViewYaw=E->Outside()?E->yaw:Slaap::Bed(FMath::Max(0,Game.slaap.bed)).yaw; ViewPitch=-.15; if(!bTest) Globe.Veil.Fall(.35,1.6); Game.sound=Cue::Reset;
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if(!E->Done() || bank::On() || bTest) return;
    static bool bGone=false; if(bGone) return;
    bGone=true; Lore.SaveAge=9.; SaveProgress(); UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
}
// Nothing on the glass but the dark at the end, with a small moon and the words his father reads to him.
bool FSketch::Nacht()
{
    const auto* E=Pawn->Game.regie.morgen.get(); if(!E || !E->On()) return false;
    const double Dark=E->skip?1.:E->Dark(),Say=E->skip?1.:E->Words(); if(Dark>.002) Rect(Ink(0x040a24,float(Dark)),0.,0.,W,H);
    if(Say<=.002) return true;
    const double R=FMath::Min(W*.09,H*.13),My=H*.40-6.*FMath::Sin(Now*1.2); const FLinearColor Glow=Faded(Ink(0xffe48a),Say);
    Disc(X0,My,R*2.5,Faded(Ink(0x16245c),Say*.6)); Disc(X0,My,R*2.,Glow); Disc(X0+R*.62,My-R*.30,R*1.72,Faded(Ink(0x16245c),Say));
    for(int i=0;i<13;i++) { const double A=i*2.399963,D=R*(2.0+.34*i),Twinkle=.6+.4*FMath::Sin(Now*2.+i*1.7); Mark(Dash::Play::Star,X0+D*1.35*FMath::Cos(A),H*.42+D*.62*FMath::Sin(A),R*.22*Twinkle,R*.22*Twinkle,A*20.,Faded(Ink(0xffe48a),Say*Twinkle),true); }
    Shout(TEXT("TOT MORGEN!"),X0,H*.72,FMath::Min(W*.075,H*.10),Faded(White,Say),W*.86);
    return true;
}

// ---------------------------------------------------------------- the little book
// What he found is drawn in it: a spread for each place, six drawings on a sheet of their own (Art/Wonder/boekje). When there is something new it comes up by
// itself for a moment and he sees it being drawn; from the desk at home he can turn its leaves (Geheim::Browse). It never says what is missing.
void FSketch::Boekje()
{
    auto* G=Pawn->Game.regie.geheim.get(); if(!G || !Pawn->RegieShow || Pawn->InMenu()) return;
    auto& B=*Pawn->RegieShow; if(G->page<0) { B.Turned=-1; return; }
    const double Clock1=Pawn->Game.regie.clock,T=Clock1-G->opened; const bool bAll=G->browsing; if(!bAll && T<0.) return;
    const int Page=G->page; if(B.SheetOf!=Page) { B.SheetOf=Page; B.Sheet.Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Wonder/Boekje/T_Blad_%d.T_Blad_%d"),Page,Page),nullptr,LOAD_NoWarn|LOAD_Quiet)); }
    if(B.Turned!=Page) { if(B.Turned>=0) B.TurnedAt=Now; B.Turned=Page; }
    const double Open=bAll?glass::Slide(glass::Id(9931),1.,8.,0.):FMath::SmoothStep(0.,.5,T)*(1.-FMath::SmoothStep(6.4,7.1,T)); if(Open<.01) return;
    // While he plays it lies in the corner, below on the left; at the desk it fills the picture.
    const double Bw=bAll?FMath::Min(W-120.,980.):FMath::Min(W*.42,430.),Bh=Bw*.64,X=bAll?X0:26.+Bw*.5,Y=bAll?H*.5+60.*(1.-Open):H-34.-Bh*.5+(1.-Open)*(Bh+60.),Half=Bw*.5;
    if(bAll) Rect(Ink(0x041335,float(.62*Open)),0.,0.,W,H);
    Card(X,Y+Bh*.012,Bw+Bw*.045,Bh+Bw*.045,Ink(0x7a3b1d),Bw*.03); for(int s=0;s<2;s++) Card(X+(s?1.:-1.)*Half*.5,Y,Half-Bw*.004,Bh,Ink(0xfff7e3),Bw*.014); Rect(Ink(0x000000,.09f),X-Bw*.008,Y-Bh*.5,Bw*.016,Bh);
    // Six drawings, three on a page, here and there, as somebody does who draws wherever there is room.
    static constexpr double Px[6]={.27,.71,.36,.29,.73,.60},Py[6]={.27,.50,.76,.24,.42,.77}; const double D=Half*.50,Goes=FMath::Clamp((Now-B.TurnedAt)/.34,0.,1.);
    if(B.Sheet) for(int n=0;n<6;n++) {
        const int k=Page*Geheim::Chain+n; if(!G->Found(k)) continue;
        const double Cx=X+(n<3?-Half:0.)+Half*Px[n],Cy=Y-Bh*.5+Bh*Py[n]; const float U=float(n%3)/3.f,V=float(n/3)/2.f; constexpr float Uw=1.f/3.f,Vh=.5f;
        if(k!=G->drawing || bAll) { Hud->DrawTexture(B.Sheet.Get(),float((Cx-D*.5)*S),float((Cy-D*.5)*S),float(D*S),float(D*S),U,V,Uw,Vh,FLinearColor::White,BLEND_Translucent); continue; }
        // Row by row, there and back, with the pencil on it.
        constexpr int Rows1=12; const double At=FMath::Clamp((T-.8)/3.2,0.,1.)*Rows1;
        for(int i=0;i<Rows1;i++) { const double Part=FMath::Clamp(At-i,0.,1.); if(Part<=0.) break; const double Left=i%2?1.-Part:0.; Hud->DrawTexture(B.Sheet.Get(),float((Cx-D*.5+D*Left)*S),float((Cy-D*.5+D*i/Rows1)*S),float(D*Part*S),float((D/Rows1+.4)*S),U+Uw*float(Left),V+Vh*float(i)/Rows1,Uw*float(Part),Vh/Rows1,FLinearColor::White,BLEND_Translucent); }
        if(At<Rows1 && T>.8) { const int i=FMath::Min(Rows1-1,int(At)); const double Part=At-i,Ox=i%2?1.-Part:Part; const double Tx=Cx-D*.5+D*Ox,Ty=Cy-D*.5+D*(i+.5)/Rows1; for(int j=0;j<9;j++) Disc(Tx+j*D*.030,Ty-j*D*.045,D*(j==0?.018:j==1?.045:.060),j==0?Navy:j==1?Ink(0xf2c998):j>7?Coral:Lemon); if(B.Scratch!=i) { B.Scratch=i; if(i%3==0) Pawn->Sounds.Play(ESound::lijn_teken,.28,0.,1.1+.03*i); } }
        else if(T>4.) { for(int j=0;j<5;j++) { const double A=j*1.257+T,R=D*(.52+.05*FMath::Sin(T*5.+j)); Mark(Dash::Play::Star,Cx+R*FMath::Cos(A),Cy+R*FMath::Sin(A),D*.13,D*.13,A*20.,Faded(White,FMath::Clamp(5.6-T,0.,1.)),true); } }
    }
    if(bAll && Goes<1.) { const double Wide=FMath::Abs(FMath::Cos(Goes*UE_DOUBLE_PI))*(Half-6.),To=Goes<.5?1.:-1.; Card(X+To*Wide*.5,Y,Wide,Bh+10.*FMath::Sin(Goes*UE_DOUBLE_PI),Ink(0xfdf0d2),Bw*.014); }
    if(bAll) for(int s:{-1,1}) { const double Ax=X+s*(Half+Bw*.055); Disc(Ax,Y,54.+3.*Beat,Lemon); Stamp(Dash::Nav,Ax+s*2.,Y,27.,27.,Navy,s>0?90.:-90.); }
}
