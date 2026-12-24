// The people and animals of Westhaven. Their movements are baked into textures, so the
// graphics card plays them and hundreds can be about at once. Here they get a will of their
// own: strolling, chatting, looking up when he drives by, and always getting out of the way.
// Nobody can be hit. Whoever stands in his path jumps aside well before he is there.
#include "IslandGame.h"
#include "IslandPotloodShow.h"
#include "Async/Async.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "IslandFolk.inl"

using namespace island;

namespace
{
    constexpr int Floats=9;                 // what M_Life (seven) and M_Hero (nine) read for each of them
    constexpr double Near=150.;             // how far away they still move
    float Row(const FGait& G,double Frame) { return float(G.Row+FMath::Fmod(FMath::Max(0.,Frame),double(FMath::Max<int>(1,G.Frames)))); }
    constexpr int Family=int(UE_ARRAY_COUNT(Casting));      // from here on: the people of the town (IslandTownsfolk.cpp)
    const FGait& Gait(const FCast& Who,uint8 Clip) { return Clip==0?Who.Idle:Clip==1?Who.Walk:Clip==2?Who.Fast:Clip==4?Who.Lie:Clip==5?Who.Dive:Who.Act; }
    constexpr uint8 Says=8;                 // a clip from here on is one of theirs by number: an answer
    // Anything on four legs, in the air or asleep keeps its own pace and takes no part in conversations.
    bool Beast(uint8 Set) { return Set>=uint8(EFigure::Cow); }
}

int AIslandPilot::AddFolk(EFigure Set,int Nth,double X,double Y,double Z,double Heading,double Reach,bool Act)
{
    const FCastSet& Group=CastSets[int(Set)];
    // Of some there are more than of others: one cock among the hens, now and then a brown sheep, a drake for every duck.
    static const int Hens[]={0,1,0,1,2,0,1},Sheep[]={0,1,0,0,1,2,0};
    if(Set==EFigure::Hen) Nth=Hens[FMath::Abs(Nth)%7]; else if(Set==EFigure::Sheep || Set==EFigure::LyingSheep) Nth=Sheep[FMath::Abs(Nth)%7]; else if(Set==EFigure::Duck) Nth=Folk.Num();
    FFolk One;
    One.Set=uint8(Set); One.Kind=uint8(Group.First+FMath::Abs(Nth)%Group.Count);
    One.Home={X,Y}; One.Z=Z; One.Heading=Heading; One.Face=Heading; One.Reach=Reach; One.bAct=Act;
    One.ZEnd=Z;
    const int Seed=Folk.Num()*7919+Nth*31;
    One.Luck=FMath::Frac(FMath::Sin(Seed*12.9898)*43758.5453);
    One.Along=Reach*One.Luck; One.Frame=One.Luck*200.; One.Size=1.;
    const bool Grown=Set==EFigure::Town || Set==EFigure::West;
    if(Grown) One.Size=.96+.09*FMath::Frac(One.Luck*17.);
    if(Reach>0.) One.Clip=1; else if(Act) One.Clip=3;
    CastTown(One,Nth);
    if(One.Person>=0) One.Kind=uint8(Family+One.Person);
    return Folk.Add(One);
}

void AIslandPilot::Recast(int Which) { if(Folk[Which].Person>=0) Folk[Which].Kind=uint8(Family+Folk[Which].Person); }

// He himself, when he is on foot.
void AIslandPilot::AnimateHero(double Dt,bool Seen)
{
    if(AnimateCast(Dt,Seen)) {
        Understudy(Dt);
        if(Hero && Hero->IsVisible()) Hero->SetVisibility(false);
        if(Walker->IsVisible()) Walker->SetVisibility(false,true);
        return;
    }
    constexpr double Tall=1.15;
    const FCast* Who=nullptr;
    for(const FCast& Each:Casting) if(FString(Each.Id)==TEXT("life/person_2015_boy_a")) Who=&Each;
    if(!Hero) {
        auto* Mesh=Who?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Generated/Assets/life/person_2015_boy_a/SM_person_2015_boy_a.SM_person_2015_boy_a")):nullptr;
        if(!Mesh) return;       // the figure in the racing suit stays
        Hero=NewObject<UInstancedStaticMeshComponent>(this);
        Hero->SetupAttachment(GetRootComponent());
        Hero->SetMobility(EComponentMobility::Movable);
        Hero->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hero->SetStaticMesh(Mesh);
        Hero->SetHasPerInstancePrevTransforms(true);
        Hero->SetNumCustomDataFloats(Floats);
        Hero->bAffectDistanceFieldLighting=false;
        Hero->AddInstance(FTransform::Identity,false);
        Hero->RegisterComponent();
        Hero->SetVisibility(false);
    }
    if(Hero->IsVisible()!=Seen) Hero->SetVisibility(Seen);
    if(Walker->IsVisible()) Walker->SetVisibility(false,true);
    if(!Seen) return;
    const double Crouch=FMath::Sin(PI*FMath::Clamp(Game.motion.landing/.28,0.,1.))*.07;
    // The figure moves inside a component that stays put. Otherwise the engine keeps blurring him by his last step.
    const FTransform Own(Walker->GetRelativeRotation(),Walker->GetRelativeLocation()+FVector(0.,0.,-5.),FVector(Tall*(1.+Crouch*.5),Tall*(1.+Crouch*.5),Tall*(1.-Crouch)));
    const TArray<FTransform> Now{Own*Rides[Foot]->GetComponentTransform()};
    const bool Far=FVector::DistSquared(Now[0].GetLocation(),HeroWas.GetLocation())>90000.;
    Hero->BatchUpdateInstancesTransforms(0,Now,{Far?Now[0]:HeroWas},true,false,false);
    HeroWas=Now[0];
    const auto& M=Game.motion;
    const double Phase=FMath::Frac(M.stride), Up=FMath::SmoothStep(0.,.12,Game.airTime);
    const double Move=FMath::SmoothStep(.05,1.2,M.gait), Run=FMath::Max(FMath::SmoothStep(1.9,3.4,M.gait),Up);
    HeroIdle+=30.*Dt;
    const double Stretch=Up>.5?.2+.06*FMath::Sin(Game.airTime*5.):Phase;   // in the air he holds a big step
    const float Stand=Row(Who->Idle,HeroIdle), Walk=Row(Who->Walk,Phase*Who->Walk.Frames), Dash=Row(Who->Fast,Stretch*Who->Fast.Frames);
    float A,B,Mix;
    if(Run<=0.) { A=Stand; B=Walk; Mix=float(Move); }
    else { A=Walk; B=Dash; Mix=float(Run); }
    float* C=HeroRows;
    const auto Before=[&](float Now,float Old) { return FMath::Abs(Now-Old)<4.f?Old:Now; };
    C[3]=Before(A,C[2]); C[5]=Before(B,C[4]); C[2]=A; C[4]=B; C[6]=Mix;
    for(int i=0;i<Floats;i++) Hero->SetCustomDataValue(0,i,C[i],false);
}

// A bang, or something else to run from.
void AIslandPilot::Scare(const FVector2D& At,double Reach)
{
    for(FFolk& One:Folk) {
        const FVector2D Off=One.Spot-At;
        const double D=Off.Size();
        if(D>Reach || D<.01 || One.Set==uint8(EFigure::Washing) || One.Set==uint8(EFigure::Seated)) continue;
        if(One.Beast>=0) { auto& B=Game.herds.all[size_t(One.Beast)]; B.fright=FMath::Max(B.fright,2.); B.dirX=Off.X/D; B.dirY=Off.Y/D; continue; }
        One.Run=Off/D; One.RunLeft=FMath::Max(One.RunLeft,FMath::Min(7.,Reach-D+2.)); One.RunSpeed=4.2+1.6*One.Luck; One.Calm=2.+2.*One.Luck;
    }
}

// The animals go to the herds: from there on they think for themselves. The horses at the rail of the frontier town are tied up.
void AIslandPilot::GatherBeasts()
{
    auto& H=Game.herds;
    const int Count=Folk.Num();
    for(int i=0;i<Count;i++) {
        const EFigure Set=EFigure(Folk[i].Set);
        const bool Lies=Set==EFigure::LyingCow || Set==EFigure::LyingSheep;
        if(Set!=EFigure::Cow && Set!=EFigure::Sheep && !Lies && Set!=EFigure::Horse && Set!=EFigure::Hen && Set!=EFigure::Duck) continue;
        if(Folk[i].Parade>=0.) continue;
        if(Set==EFigure::Horse && FMath::Abs(Folk[i].Home.X-WestX)<120. && FMath::Abs(Folk[i].Home.Y-WestY)<60.) continue;
        const Herds::Kind Kind=Set==EFigure::Cow || Set==EFigure::LyingCow?Herds::Kind::Cow:Set==EFigure::Sheep || Set==EFigure::LyingSheep?Herds::Kind::Sheep:
            Set==EFigure::Horse?Herds::Kind::Horse:Set==EFigure::Hen?Herds::Kind::Hen:Herds::Kind::Duck;
        const FFolk Old=Folk[i];
        const int Nth=H.Add(Kind,Old.Home.X,Old.Home.Y,Kind==Herds::Kind::Duck && Terrain(Old.Home.X,Old.Home.Y)<-.3?0.:Old.Z,FMath::DegreesToRadians(Old.Heading),Lies,Old.Luck);
        Folk[i].Beast=Nth;
        if(Kind==Herds::Kind::Duck) Folk[i].Z=0.;
    }
    H.used=[this](double X,double Y) { return (GroundAt(X,Y)&1)!=0; };
    H.Gather(Game);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BEASTS %d in %d herds"),int(H.all.size()),int(H.flocks.size()));
}

// The twin that is only a shadow: the same figure, for as many as may be close by at once.
void AIslandPilot::MakeShade(FShade& Shade,UInstancedStaticMeshComponent* Of,int Room)
{
    Of->SetCastShadow(false);
    auto* Body=NewObject<UInstancedStaticMeshComponent>(this);
    Body->SetupAttachment(GetRootComponent());
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetStaticMesh(Of->GetStaticMesh());
    Body->SetNumCustomDataFloats(Floats);
    Body->SetCullDistances(8000,9000);
    Body->bAffectDistanceFieldLighting=false;
    Body->SetAffectDynamicIndirectLighting(false);
    Body->SetRenderInMainPass(false);
    Body->SetRenderInDepthPass(false);
    Body->SetReceivesDecals(false);
    Shade.Now.Init(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001)),Room);
    Shade.Rows.SetNumZeroed(Room*Floats);
    Body->AddInstances(Shade.Now,false,true,false);
    Body->RegisterComponent();
    Shade.Body=Body;
}

// Who of the first `Among` is close enough for a shadow, the nearest first when there is no room for all.
void AIslandPilot::DropShade(FShade& Shade,const TArray<FTransform>& Now,const TArray<float>& Rows,int Among,const TArray<int>* Whose)
{
    if(!Shade.Body) return;
    const FVector View=Camera->GetComponentLocation();
    struct FPick { int Which; double Far; };
    TArray<FPick,TInlineAllocator<48>> Picks;
    for(int n=0;n<Among;n++) {
        if(Whose && Folk[(*Whose)[n]].bCoach) continue;
        const double Far=FVector::DistSquared(Now[n].GetLocation(),View);
        if(Far<FMath::Square(5500.) && Now[n].GetScale3D().X>.5) Picks.Add({n,Far});
    }
    const int Room=Shade.Now.Num();
    if(Picks.Num()>Room) Picks.Sort([](const FPick& A,const FPick& B) { return A.Far<B.Far; });
    const int Count=FMath::Min(Room,Picks.Num()), Last=FMath::Max(Count,Shade.Count);
    if(!Last) return;
    for(int n=0;n<Last;n++) {
        if(n<Count) { Shade.Now[n]=Now[Picks[n].Which]; FMemory::Memcpy(&Shade.Rows[n*Floats],&Rows[Picks[n].Which*Floats],Floats*sizeof(float)); }
        else Shade.Now[n]=FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001));
    }
    const TArray<FTransform> To(Shade.Now.GetData(),Last);
    Shade.Body->BatchUpdateInstancesTransforms(0,To,true,false,true);
    Shade.Body->SetCustomData(0,Last-1,TConstArrayView<float>(Shade.Rows.GetData(),Last*Floats),true);
    Shade.Count=Count;
}

void AIslandPilot::AnimateFolk(double Dt)
{
    if(!Folk.Num()) return;
    if(Game.herds.cries!=HeardCries) {
        HeardCries=Game.herds.cries;
        const FVector To=FVector(Game.herds.criedX,Game.herds.criedY,Camera->GetComponentLocation().Z*.01)-Camera->GetComponentLocation()*.01;
        const double Far=To.Size(), Side=FVector::DotProduct(To/FMath::Max(1.,Far),Camera->GetRightVector());
        const auto Kind=Game.herds.cried;
        // Hens and horses have a voice of their own as soon as it is there (sounds-new.json); until then a hen borrows the duck's.
        using B=Herds::Kind;
        const ESound Own=Kind==B::Cow?ESound::cow_moo:Kind==B::Sheep?ESound::sheep_baa:Kind==B::Horse?ESound::horse_whinny:Kind==B::Hen?ESound::hen_cluck:ESound::duck_quack;
        const bool bOwn=Sounds.Has(Own);
        if(Far<80. && (bOwn || Kind==B::Hen)) Sounds.Play(bOwn?Own:ESound::duck_quack,.26/(1.+FMath::Square(Far/20.)),.7*Side,!bOwn?1.75:.92+.2*FMath::Frac(HeardCries*.618));
    }
    if(!Troupes.Num()) {
        GatherBeasts();
        // One batch per figure.
        Troupes.SetNum(Family+TownCount());
        for(int i=0;i<Folk.Num();i++) {
            Folk[i].Spot=Folk[i].Home;
            Folk[i].Slot=Troupes[Folk[i].Kind].Who.Add(i);
        }
        int Kinds=0;
        for(int k=0;k<Troupes.Num();k++) {
            auto& Each=Troupes[k];
            if(!Each.Who.Num()) continue;
            FString Path=k>=Family?TownMesh(k-Family):FString(), Group, Name;
            if(k<Family) {
                FString(Casting[k].Id).Split(TEXT("/"),&Group,&Name);
                Path=Group==TEXT("farm")?FString::Printf(TEXT("/Game/Generated/Farm/Meshes/SM_%s.SM_%s"),*Name,*Name):       // Tools/farm
                    FString::Printf(TEXT("/Game/Generated/Assets/%s/%s/SM_%s.SM_%s"),*Group,*Name,*Name,*Name);
            }
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),*Path); Each.Who.Empty(); continue; }
            auto* Body=NewObject<UInstancedStaticMeshComponent>(this);
            Body->SetupAttachment(GetRootComponent());
            Body->SetMobility(EComponentMobility::Movable);
            Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Body->SetStaticMesh(Mesh);
            Body->SetHasPerInstancePrevTransforms(true);
            Body->SetNumCustomDataFloats(Floats);
            Body->SetCullDistances(26000,30000);
            Body->bAffectDistanceFieldLighting=false;
            Each.Now.Init(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001)),Each.Who.Num());
            Each.Rows.SetNumZeroed(Each.Who.Num()*Floats);
            for(int n=0;n<Each.Who.Num();n++) { Each.Rows[n*Floats]=float(Folk[Each.Who[n]].Luck); Each.Rows[n*Floats+1]=float(.92+.16*FMath::Frac(Folk[Each.Who[n]].Luck*7.)); }
            Body->AddInstances(Each.Now,false,true,false);
            Body->RegisterComponent();
            Each.Body=Body;
            MakeShade(Each.Shade,Body,FMath::Min(Each.Who.Num(),16));
            Kinds++;
        }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_FOLK %d of %d kinds"),Folk.Num(),Kinds);
        FurnishTown(); MirrorRoom(false);
    }
    // Whoever is on board of the cruise ship sails along with her: for them he, and the lens, are where they would be at her berth (IslandVaren.cpp).
    const bool Riding=Game.active!=Foot || Game.klein.size>2., Level=!Game.space.aboard;
    struct FFrame { Pose P; FVector2D Him,Way; FVector View; };
    const auto Frame=[&](bool bDek) { FFrame F{HimIn(bDek),{},{},EyeIn(bDek)}; F.Him={F.P.x,F.P.y}; F.Way=FVector2D(FMath::Cos(F.P.yaw),FMath::Sin(F.P.yaw))*(F.P.speed<0.?-1.:1.); return F; };
    const FFrame Frames[2]={Frame(false),Frame(true)};
    const double Going=FMath::Abs(Game.Player().speed);
    const double Broad=Game.klein.size>2.?3.6:Riding?FMath::Max(.9,ModelAt(Game.model[Game.active]).width*.5):.3, Long=Game.klein.size>2.?6.5:Riding?ModelAt(Game.model[Game.active]).length*.5:.3;
    const bool Launch=Game.space.stage==Spaceport::Counting || Game.space.stage==Spaceport::Rising || Game.space.stage==Spaceport::Landing;
    const bool Cheer=HornEcho>0. || Game.yards.party>0. || Game.show>0. || Game.celebration>0. || Game.klein.size>2.;
    TownNews(Dt);
    StepBurgers(Dt); StepArtiesten(Dt); StepBuiten(Dt); PickVolk();
    TArray<FIntPoint,TInlineAllocator<24>> Stretch;
    for(FTroupe& Each:Troupes) {
        if(!Each.Body) continue;
        const bool Towny=&Each-Troupes.GetData()>=Family;
        FCast Who=Casting[Towny?0:&Each-Troupes.GetData()];
        // Only what changed goes to the card, in stretches of neighbours.
        Stretch.Reset();
        if(Each.Live.Num()!=Each.Who.Num()) Each.Live.Init(1,Each.Who.Num());
        const auto Mark=[&](int n) { if(Stretch.Num() && n-Stretch.Last().Y<=6) Stretch.Last().Y=n; else Stretch.Add({n,n}); };
        for(int n=0;n<Each.Who.Num();n++) {
            FFolk& F=Folk[Each.Who[n]];
            float* C=&Each.Rows[n*Floats];
            // Indoors: nobody sees him.
            if(F.bAway) { if(Each.Now[n].GetScale3D().X>.002 && !Each.bFresh) { Each.Now[n].SetScale3D(FVector(.001)); if(Each.Before.IsValidIndex(n)) Each.Before[n]=Each.Now[n]; Each.Live[n]=1; Mark(n); } F.Blend=1.; continue; }
            const bool bNew=Each.Now[n].GetScale3D().X<.002;
            const bool bDek=bVaart && OfShip(F.Home.X,F.Home.Y,F.Z);
            const FFrame& Own=Frames[bDek]; const Pose& P=Own.P; const FVector2D &Him=Own.Him,&Way=Own.Way; const FVector& View=Own.View;
            const double Away=FVector2D::DistSquared(F.Spot,FVector2D(View.X,View.Y));
            if(!Each.bFresh && Away>Near*Near) {
                // Out of sight they stand still, and once they do nothing about them has to go to the card.
                if(Each.Live[n] || (bVaart!=bFolkSailed && OfShip(F.Home.X,F.Home.Y,F.Z))) {
                    Each.Live[n]=0; C[3]=C[2]; C[5]=C[4]; Mark(n);
                    // Nobody stays behind over the empty berth when she has gone.
                    if(OfShip(F.Home.X,F.Home.Y,F.Z)) Each.Now[n]=bDek?FTransform(FRotator::ZeroRotator,Vaart.GetLocation()-FVector(0.,0.,9000.),FVector(.001)):FTransform(FRotator(0.,F.Face-90.,0.),FVector(F.Spot.X,F.Spot.Y,F.Height)*100.,FVector(F.Size));
                }
                continue;
            }
            Each.Live[n]=1; Mark(n);
            if(Towny) Who=TownCast(F);
            uint8 Clip=0;
            double Rate=1., Want=F.Face;
            if(F.Beast>=0) {
                // The beasts have a head of their own: IslandHerd.cpp says where each of them is and what it does.
                const auto& B=Game.herds.all[size_t(F.Beast)];
                Clip=B.clip==Herds::Clip::Walk?1:B.clip==Herds::Clip::Run?2:B.clip==Herds::Clip::Graze?3:0;
                if(Clip==1 || Clip==2) Rate=FMath::Clamp(B.pace/FMath::Max(.1,double(Clip==1?Who.Walk.Speed:Who.Fast.Speed)),.4,3.4);
                F.Face=FMath::RadiansToDegrees(B.yaw); F.Spot={B.x,B.y};
                F.Height=B.z;
                if(F.Set==uint8(EFigure::Duck)) {
                    // On the water it swims and puts its head under, ashore it waddles and looks for something in the grass.
                    const bool Sea=Terrain(B.x,B.y)<-.3, Pond=!Sea && FMath::Square((B.x-FarmX-150.)/19.6)+FMath::Square((B.y-FarmY-96.)/11.6)<1.;
                    if(Sea || Pond) { Clip=Clip==3?5:4; Rate=FMath::Clamp(B.pace/.35,.7,3.); F.Height+=WaterTop(FVector(B.x,B.y,0.)); }
                }
                if(B.pace>4.6 && F.Hop<=0.) F.Hop=.8;
                F.Hop=FMath::Max(0.,F.Hop-Dt*2.6);
                if(B.lies && !B.up) { Clip=4; Rate=1.; }
            }
            else if(F.Mate>=0 && Towny) {
                uint8 Ignored=0;
                TownPlays(F,Clip,Rate); Want=F.Face; F.SayLeft=0.;
                TownAnswers(F,Dt,FVector2D::Distance(F.Spot,Him),false,Ignored); F.SayLeft=0.;
                C[7]=float(F.Look); C[8]=float(F.Nod);
            }
            else {
            const bool Animal=Beast(F.Set), Fixed=F.Set==uint8(EFigure::Washing) || F.Set==uint8(EFigure::Seated) || (Towny && TownSits(F) && !OnRug(F));      // (from a rug in the grass one jumps up)
            const bool Rolls=F.Rolls!=255;
            FVector2D Path(FMath::Cos(FMath::DegreesToRadians(F.Heading)),FMath::Sin(FMath::DegreesToRadians(F.Heading)));
            // Is he coming this way?
            if(Level && !Fixed && !F.bStays && FMath::Abs(P.z-F.Height)<4.) {
                const FVector2D Off=F.Spot-Him;
                const double Ahead=Off|Way, Side=Way^Off, Clear=Broad+(Animal?1.9:1.5);
                // On foot he is somebody like them: they let him come close, and only step out of the way when he would walk into them.
                const bool bMeets=!Riding && !Animal;
                if(bMeets) {
                    if(Going>2. && Ahead>-.2 && Ahead<.8+Going*.34 && FMath::Abs(Side)<.62 && F.RunLeft<=0.) {
                        F.Run=FVector2D(-Way.Y,Way.X)*(FMath::Abs(Side)<.05?(F.Luck<.5?-1.:1.):FMath::Sign(Side));
                        F.RunLeft=.80-FMath::Abs(Side); F.RunSpeed=FMath::Clamp(F.RunLeft/FMath::Max(.16,(Ahead-.35)/Going),1.5,3.4); F.Calm=1.2+F.Luck;
                    }
                }
                else if(Going>1.5 && Ahead>-Long-1. && Ahead<Long+2.5+Going*1.15 && FMath::Abs(Side)<Clear) {
                    const double Turn=FMath::Abs(Side)<.05?(F.Luck<.5?-1.:1.):FMath::Sign(Side);
                    F.Run=FVector2D(-Way.Y,Way.X)*Turn;
                    F.RunLeft=Clear-FMath::Abs(Side)+.35;
                    const double Time=FMath::Max(.12,(Ahead-Long-.6)/FMath::Max(1.,Going));
                    F.RunSpeed=FMath::Clamp(F.RunLeft/Time,Animal?2.6:3.,12.);
                    if(Going>7. && F.Hop<=0. && F.RunSpeed>5.) F.Hop=1.;
                    F.Calm=1.2+F.Luck;
                }
                // And if all else fails, he is simply pushed along, like a ball on the beach.
                const double Along=Off|Way, Across=Way^Off;
                if(FMath::Abs(Along)<Long+.35 && FMath::Abs(Across)<Broad+.35) {
                    const double Turn=Across<0.?-1.:1.;
                    const double Pushes=Broad+.36-FMath::Abs(Across); F.Off+=FVector2D(-Way.Y,Way.X)*Turn*(bMeets?FMath::Min(Pushes,2.4*Dt):Pushes);
                    F.Calm=1.2;
                }
            }
            double OutX=0., OutY=0.;
            // What he built: they stop in front of it and turn round, and step aside when it lands on their spot.
            const bool Made=!Game.toybox.pieces.empty() && !Fixed && !F.bDeck;
            if(Made && F.RunLeft<=0. && (n+int(GFrameCounter))%6==0 && Game.toybox.Within(F.Spot.X,F.Spot.Y,F.Height,OutX,OutY)) {
                F.Run=FVector2D(OutX,OutY).GetSafeNormal(); F.RunLeft=FMath::Sqrt(OutX*OutX+OutY*OutY)+.2; F.RunSpeed=2.2; F.Calm=1.+F.Luck;
            }
            // Whoever stands still right between him and the lens, while he looks at something, walks a step aside, and comes back when that place is free.
            const FVector2D Lens(View.X,View.Y), Line=Him-Lens; const double Deep=Line.Size();
            const bool bStander=Towny && Level && !Riding && !Fixed && !Rolls && !F.bHeld && F.Leash<0 && F.Round<=0. && F.Parade<0. && F.GuestLeft<=0. && Deep>1.2 && Deep<12. && !OnStage(F);
            const auto Covers=[&](const FVector2D& At,double Wide) {
                const double K=((At-Lens)|Line)/(Deep*Deep), Sight=FMath::Lerp(View.Z,P.z+.8,K);
                return K>.12 && K<.80 && FMath::Abs(Line^(At-Lens))<Wide*Deep && F.Height<Sight && F.Height+(F.Set==uint8(EFigure::Kids)?1.25:1.75)>Sight;
            };
            if(bStander && Dt>0. && Going<1.2 && F.RunLeft<=0. && F.Clip!=1 && F.Clip!=2 && (n+int(GFrameCounter))%5==0 && Covers(F.Spot,.42)) {
                const double Beside=(Line^(F.Spot-Lens))/Deep; const FVector2D Over=FVector2D(-Line.Y,Line.X)/Deep*(Beside<0.?-1.:1.);
                for(double Turn:{1.,-1.}) {
                    const double Far=.98-Turn*FMath::Abs(Beside); const FVector2D To=F.Spot+Over*Turn*Far;
                    if(Game.Obstructed(To.X,To.Y,F.Height+.5,.3,1.) || FMath::Abs(Game.Floor(To.X,To.Y,F.Height+.5)-F.Height)>.25) continue;
                    F.Run=Over*Turn; F.RunLeft=Far; F.RunSpeed=1.55; F.Calm=.8; break;
                }
            }
            // Nobody walks at full speed from one moment to the next, or stands still like that.
            const auto Ease=[&](double To,double Brisk) { F.Pace+=FMath::Clamp(To-F.Pace,-Brisk*Dt,1.9*Dt); };
            const auto Shut=[&](const FVector2D& To) { return Made && Game.toybox.Within(To.X,To.Y,F.Height,OutX,OutY); };
            if(F.RunLeft>0.) {
                const double Step=FMath::Min(F.RunLeft,F.RunSpeed*Dt);
                F.Off+=F.Run*Step; F.RunLeft-=Step;
                Clip=2; Rate=FMath::Clamp(F.RunSpeed/FMath::Max(.5f,Who.Fast.Speed),1.,3.4);
                if(Towny && F.RunSpeed<1.9) { Clip=1; Rate=FMath::Clamp(F.RunSpeed/FMath::Max(.5,double(Who.Walk.Speed)),.7,1.7); }      // a step aside is a step, not a sprint
                Want=FMath::RadiansToDegrees(FMath::Atan2(F.Run.Y,F.Run.X));
            } else if(F.Leash>=0) {
                // On a leash: beside whoever holds it, a little ahead.
                const FFolk& Boss=Folk[F.Leash];
                const double Turn=FMath::DegreesToRadians(Boss.Face);
                const FVector2D Go=Boss.Spot+FVector2D(FMath::Cos(Turn)*.55-FMath::Sin(Turn)*.62,FMath::Sin(Turn)*.55+FMath::Cos(Turn)*.62)-F.Home-F.Off;
                const double Far=Go.Size(), Step=FMath::Min(Far,FMath::Max(1.4,Far*3.)*Dt);
                if(Far>.05) F.Off+=Go/Far*Step;
                Clip=Far>.25 || Boss.Clip==1?1:0;
                if(Towny && Clip==1) Rate=FMath::Clamp((Boss.Person>=0?double(TownCast(Boss).Walk.Speed):1.3)/FMath::Max(.3,double(Who.Walk.Speed)),.7,1.7);
                if(Far>.4) Want=FMath::RadiansToDegrees(FMath::Atan2(Go.Y,Go.X)); else Want=Boss.Face;
            } else if(F.GuestLeft>0.) {
                // Come and dance! At a run to his place in the ring round him, and there it is the music that counts.
                F.GuestLeft-=Dt;
                const FVector2D To=F.Guest-F.Spot; const double Far=To.Size();
                const double Pace=(3.2+1.2*F.Luck)+1.6*FMath::Clamp((Far-6.)/14.,0.,1.);      // whoever comes from afar runs harder
                if(Far>.12) { F.Off+=To/Far*FMath::Min(Far,Pace*Dt); }
                if(Far>.5) { Clip=2; Rate=FMath::Clamp(Pace/FMath::Max(.5f,Who.Fast.Speed),.8,2.2); Want=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)); }
                else Want=FMath::RadiansToDegrees(FMath::Atan2(Him.Y-F.Spot.Y,Him.X-F.Spot.X));
            } else if(F.Parade>=0.) {
                double Turn=0.; ParadeSpot(F.Parade,F.Flank,Turn);
                F.Off*=FMath::Exp(-Dt*.9); Clip=1; Rate=1.72/FMath::Max(.4f,Who.Walk.Speed); Want=FMath::RadiansToDegrees(Turn);
            } else if(F.Round>0.) {
                // Round and round, and with a bend round whoever stands in the way.
                const bool bTag=F.Rolls==255;                      // children who chase each other: now the one is faster and then the other, and nobody keeps to a circle
                const double Pace=Who.Walk.Speed*(bTag?1.+.17*FMath::Sin(Game.time*.7+F.Luck*9.):1.);
                const FVector2D Arm(FMath::Cos(F.Along/F.Round),FMath::Sin(F.Along/F.Round)), Him2=Him-F.Home;
                const double Gap=(F.Home+Arm*F.Round-Him).Size(), Inner=F.Round-Him2.Size(), Room=(Riding?Long:0.)+2.3;
                FVector2D Bend=bTag?Arm*(.55*FMath::Sin(F.Along*.62+F.Luck*2.)):FVector2D::ZeroVector; const bool bPlain=!(Level && Gap<Room+4.5 && FMath::Abs(Inner)<Room && FMath::Abs(P.z-F.Height)<4.);
                if(Level && Gap<Room+4.5 && FMath::Abs(Inner)<Room && FMath::Abs(P.z-F.Height)<4.) {
                    const double Share=FMath::SmoothStep(0.,1.,FMath::Clamp((Room+4.5-Gap)/4.5,0.,1.));
                    double Side=Inner>=0.?1.:-1.;
                    const auto Free=[&](double S) { const FVector2D At=F.Home+Arm*(F.Round+S*Room-Inner); return !Game.Obstructed(At.X,At.Y,F.Height+.5,.5,1.); };
                    if(!Free(Side) && Free(-Side)) Side=-Side;
                    Bend=Arm*(Side*Room-Inner)*Share;
                }
                F.Off+=(Bend-F.Off)*FMath::Min(1.,Dt*(bPlain?.9:3.6));
                F.Along+=Pace*Dt; Clip=1;
                Want=FMath::RadiansToDegrees(F.Along/F.Round)+90.;
            } else if(F.Burger>=0 && F.Calm<=0. && (F.Off.SizeSquared()<.02 || (F.Off.SizeSquared()<.30 && Burg.Live.plan->all[size_t(F.Burger)].does==Burgers::Does::Walk))) {      // further off he walks back first: his day waits as long as he is more than .6 m from his way (StepBurgers)
                // He goes on with his day (IslandBurgers.h); where he stepped aside he slants back to his way.
                const auto& O=Burg.Live.plan->all[size_t(F.Burger)];
                F.Off*=FMath::Exp(-Dt*(O.pace>.4?1.5:.0)); Want=F.Heading; F.Pace=O.pace;
                if(O.does==Burgers::Does::Walk && O.pace>.16) {
                    const double Own=O.runs?Who.Fast.Speed:Who.Walk.Speed;
                    Clip=O.runs?2:1; Rate=FMath::Clamp(O.pace/FMath::Max(.35,double(Own)),.42,2.2);
                } else Clip=F.bAct?3:0;
            } else if(F.Calm>0.) {
                // He looks after whoever that was.
                F.Calm-=Dt;
                Want=FMath::RadiansToDegrees(FMath::Atan2(Him.Y-F.Spot.Y,Him.X-F.Spot.X));
            } else if(double Dish[3];F.Set==uint8(EFigure::Cow) && Game.yards.Fodder(Each.Who[n],F.Spot.X,F.Spot.Y,Dish[0],Dish[1],Dish[2])) {
                // Hay! He brought it with the tractor (IslandWork.h).
                const FVector2D To=FVector2D(Dish[0],Dish[1])-F.Spot;
                const double Left=To.Size();
                if(Left>.12) { F.Off+=To/Left*FMath::Min(Left,1.5*Who.Walk.Speed*Dt); Clip=1; Rate=1.5; Want=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)); }
                else { Clip=3; Want=FMath::RadiansToDegrees(Dish[2]); }
            } else if(F.Off.SizeSquared()>.02 && !(bStander && Covers(F.Home+Path*F.Along,.75)) && !Shut(F.Home+Path*F.Along) && !Shut(F.Spot-F.Off.GetSafeNormal()*.5)) {
                const FVector2D Back=-F.Off.GetSafeNormal();
                Ease(FMath::Max(.6f,Who.Walk.Speed),2.6);
                const double Step=FMath::Min(F.Off.Size(),F.Pace*Dt);
                F.Off+=Back*Step; Clip=1; Rate=FMath::Max(.42,F.Pace/FMath::Max(.6,double(Who.Walk.Speed)));
                Want=FMath::RadiansToDegrees(FMath::Atan2(Back.Y,Back.X));
            } else if(F.Reach>0.) {
                Want=F.Heading+(F.bBack?180.:0.);
                const double Usual=Who.Walk.Speed*(Animal && !F.bAct?.8:Animal?1.:.92+.15*FMath::Frac(F.Luck*23.));      // everybody has a pace of his own
                if(!Animal && Towny && F.Luck<.62 && F.Pause<=0. && RaketRises(F.Luck*4.)) F.Pause=1.;                 // he stands still to look at the rocket
                const bool Waits=F.Pause>0. || F.SayLeft>0.;
                if(Waits) F.Pause-=Dt;
                else if(F.Pace<.2 && Shut(F.Spot+Path*(F.bBack?-.8:.8))) { F.bBack=!F.bBack; F.Pause=.6+2.*F.Luck; }
                // He starts when he looks where he is going, comes to a stop before the end of his way, and only then turns round.
                const double Left=F.bBack?F.Along:F.Reach-F.Along, Askew=FMath::Abs(FMath::FindDeltaAngleDegrees(F.Face,Want));
                const bool Halts=Waits || Askew>50. || Shut(F.Spot+Path*(F.bBack?-.8:.8));
                Ease(Halts?0.:FMath::Min(Usual,.10+FMath::Sqrt(2.*1.3*FMath::Max(0.,Left))),F.SayLeft>0.?4.5:2.6);
                if(F.Pace>.01) F.Along=FMath::Clamp(F.Along+(F.bBack?-1.:1.)*F.Pace*Dt,0.,F.Reach);
                if(!Waits && Left<.05) {
                    F.bBack=!F.bBack; F.Pace=0.;
                    F.Pause=(Animal?4.:.5)+5.*FMath::Frac(F.Luck*13.+Game.time*.37);
                }
                if(F.Pace>(F.Clip==1?.06:.14)) { Clip=1; Rate=FMath::Max(.42,F.Pace/FMath::Max(.3,double(Who.Walk.Speed))); }
                if(Animal && F.Pause>0.) Clip=3;
            } else {
                Want=F.Heading;
                // Animals graze, look up, and graze on.
                Clip=F.bAct && (!Animal || FMath::Frac(Game.time/(17.+9.*F.Luck)+F.Luck)<.74)?3:0;
            }
            const double Dist=FVector2D::Distance(F.Spot,Him);
            if(!Fixed && Clip!=2 && Clip!=1 && F.Calm<=0.) {
                const FVector2D Pad(RocketX,RocketY), Bang(Game.crash.quakeX,Game.crash.quakeY);
                if(Wreck.Hop>0. && !Animal && FVector2D::Distance(F.Spot,Bang)<170.) {
                    // That was a big one! Everybody looks, and the bravest jump and cheer.
                    Want=FMath::RadiansToDegrees(FMath::Atan2(Bang.Y-F.Spot.Y,Bang.X-F.Spot.X)); Clip=0;
                    if(F.Hop<=0. && F.Luck<.6) F.Hop=1.;
                } else if(Launch && !Game.space.aboard && FVector2D::Distance(F.Spot,Pad)<420. && !Animal) {
                    Want=FMath::RadiansToDegrees(FMath::Atan2(Pad.Y-F.Spot.Y,Pad.X-F.Spot.X)); Clip=0;
                    if(Game.space.stage!=Spaceport::Counting && F.Hop<=0. && FMath::Frac(Game.time*.6+F.Luck)<.03) F.Hop=1.;
                } else if(!Animal && RaketRises(F.Luck*4.)) {
                    // On every island they see it go: they turn round to it, point, wave, and hold up their telephones (TownAnswers).
                    Want=FMath::RadiansToDegrees(FMath::Atan2(Pad.Y-F.Spot.Y,Pad.X-F.Spot.X)); if(Clip==3 && !(Towny && TownBusy(F))) Clip=0;
                    if(!Towny && F.Hop<=0. && F.Luck<.3 && FMath::Frac(Game.time*.6+F.Luck)<.02) F.Hop=1.;
                } else if(!Animal && Dist>5.5 && !(Towny && TownBusy(F)) && PenShow->Gaze(F.Spot,Want)) {
                    // One of his own trains comes by.
                    Clip=0; if(F.Hop<=0. && F.Luck<.5 && FMath::Frac(Game.time*.5+F.Luck*7.)<.02) F.Hop=1.;
                } else if(!Animal && (Dist<(Riding?11.:5.5) || (Cheer && Dist<48.))) {
                    // First the head goes round to him (TownAnswers), and the body only when that is not enough: for one sooner than for the next.
                    if(!(Towny && TownBusy(F))) {
                        const double To=FMath::RadiansToDegrees(FMath::Atan2(Him.Y-F.Spot.Y,Him.X-F.Spot.X));
                        Want=!Towny || Cheer || FMath::Abs(FMath::FindDeltaAngleDegrees(F.Face,To))>24.+44.*FMath::Frac(F.Luck*7.3)?To:F.Face;
                    }
                    if(F.Set==uint8(EFigure::Guard)) Clip=3; else if(Dist<5.5 && !F.bHeld && !(Towny && (F.Holds!=255 || TownBusy(F)))) Clip=0;
                    // Children jump for joy when he sounds the horn.
                    if(Cheer && F.Hop<=0. && (F.Set==uint8(EFigure::Kids) || F.Luck<.35)) F.Hop=1.;
                }
            }
            if(Towny) {
                // They answer him: with a hand, a jump, a dance, and always with their eyes.
                uint8 Do=0;
                if(TownAnswers(F,Dt,Dist,Clip!=1 && Clip!=2,Do)) {
                    Clip=Says+Do;
                    if(F.bFaces) Want=FMath::RadiansToDegrees(FMath::Atan2(Him.Y-F.Spot.Y,Him.X-F.Spot.X));
                }
                C[7]=float(F.Look); C[8]=float(F.Nod);
            }
            if(F.bHeld) Want=F.Face;
            const double Turn=FMath::FindDeltaAngleDegrees(F.Face,Want), Quick=(F.RunLeft>0.?(F.RunSpeed<1.9?400.:720.):F.Leash>=0 || F.Burger>=0?260.:Animal?70.:Rolls?150.:210.)*Dt;
            // A body has weight: it sets off turning, and comes to rest. And whoever turns on the spot does so with his feet.
            if(Dt>0.) {
                const double Fast=Quick/Dt, Go=FMath::Clamp(Turn*(F.RunLeft>0.?16.:Animal?3.:6.5),-Fast,Fast);
                F.Swivel+=FMath::Clamp(Go-F.Swivel,-Fast*7.*Dt,Fast*7.*Dt);
                const double Step=FMath::Clamp(F.Swivel*Dt,-FMath::Abs(Turn),FMath::Abs(Turn));
                F.Face+=Step; if(FMath::Abs(Turn)<.05) F.Swivel=0.;
            }
            if(Towny && !Fixed && !Rolls && Clip==0 && FMath::Abs(F.Swivel)>(F.Clip==1?12.:32.)) { Clip=1; Rate=FMath::Clamp(FMath::Abs(F.Swivel)/170.,.5,1.); }
            else if(Towny && (Clip==0 || Clip==3)) {
                // Nobody stands the same way all day, and of two who talk only one does at a time.
                Rate=.88+.24*FMath::Frac(F.Luck*11.);
                if(!Fixed && !Rolls && !F.bHeld) { double Nods=0.; const uint8 Now=TownMood(F,Clip,Nods); F.bMood=(Now!=F.Clip && F.Clip!=1 && F.Clip!=2) || (F.bMood && Now==F.Clip); Clip=Now; C[8]+=float(Nods); }
            } else F.bMood=false;
            F.Hop=FMath::Max(0.,F.Hop-Dt*2.1);
            if(double Walks=0.;F.bHeld) {}
            else if(F.Parade>=0.) F.Spot=ParadeSpot(F.Parade,F.Flank,Walks)+F.Off;
            else if(F.Round>0.) F.Spot=F.Home+FVector2D(FMath::Cos(F.Along/F.Round),FMath::Sin(F.Along/F.Round))*F.Round+F.Off;
            else F.Spot=F.Home+Path*F.Along+F.Off;
            double Level2=FMath::Lerp(F.Z,F.ZEnd,F.Reach>0.?F.Along/F.Reach:0.);
            // Over a slope they walk on the ground itself, as high above it as where they began: not along a straight line.
            if(!F.bDeck && F.Reach>0.) if(const double Soil=Surface(F.Spot.X,F.Spot.Y)+F.Z-Surface(F.Home.X,F.Home.Y); FMath::Abs(Soil-Level2)<2.2) Level2=Soil;
            if(!F.bHeld) {
                const double Was=F.Height; F.Height=Level2; if(F.Off.SizeSquared()>.4 && !F.bDeck) { const double Land=Surface(F.Spot.X,F.Spot.Y); F.Height=FMath::Max(.2,Land+RoadDeck.Rise(F.Spot.X,F.Spot.Y,Land)); }
                if(F.Burger>=0 && F.Off.SizeSquared()>.1) if(const double Soil=FloorDrawn(F.Spot.X,F.Spot.Y,Was+.45);FMath::Abs(Soil-Was)<.7) F.Height=FMath::Lerp(Was,Soil,FMath::Min(1.,Dt*14.));       // aside of his way: what is under his feet there
            }
            if(F.Set==uint8(EFigure::Duck)) F.Height+=WaterTop(FVector(F.Spot.X,F.Spot.Y,0.));
            if(!F.bDeck && !F.bHeld) F.Height+=Game.pencil.Raise(F.Spot.X,F.Spot.Y);                          // up the hill he drew
            }
            if(Clip!=F.Clip && Clip==F.Last && F.Blend<1.) { Swap(F.Last,F.Clip); Swap(F.LastFrame,F.Frame); F.Blend=1.-F.Blend; }      // back again halfway: the same way back
            else if(Clip!=F.Clip) { F.Last=F.Clip; F.LastFrame=F.Frame; F.Clip=Clip; F.Blend=0.; F.LastBeat=F.Beat; if(Clip==2 || Clip>=Says) F.Frame=0.; }
            F.Beat=Rate; F.Frame+=30.*Dt*Rate; F.LastFrame+=30.*Dt*F.LastBeat;      // whoever stops walking does not walk on faster in his last step
            F.Blend=FMath::Min(1.,F.Blend+Dt*(F.Beast>=0 && F.Set!=uint8(EFigure::Duck) && (F.Clip==4 || F.Last==4)?1.7:F.Clip==2?9.:F.bMood?2.1:F.Burger>=0 && F.bSat?2.:4.));      // getting up and lying down takes its time
            if(Towny && Clip!=1 && Clip!=2 && Clip<Says) TownBeat(F);
            const float A=Row(F.Last>=Says?TownGait(F,F.Last-Says):Gait(Who,F.Last),F.LastFrame), B=Row(F.Clip>=Says?TownGait(F,F.Clip-Says):Gait(Who,F.Clip),F.Frame);
            const float OldA=C[2], OldB=C[4];
            const auto Before=[&](float Now) { const float X=FMath::Abs(Now-OldA), Y=FMath::Abs(Now-OldB); return FMath::Min(X,Y)<4.f?(X<=Y?OldA:OldB):Now; };
            const float Mix=float(F.Blend*F.Blend*(3.-2.*F.Blend));
            C[3]=Before(F.Blend<1.?A:B); C[5]=Before(B);
            C[2]=F.Blend<1.?A:B; C[4]=B; C[6]=F.Blend<1.?Mix:0.f;
            // Whoever is so close to the lens that he fills the picture is not drawn for a moment.
            const bool bShy=F.Shy>0.;
            double Tall=1.8, Round=.35;
            switch(EFigure(F.Set)) {
            case EFigure::Horse: Tall=1.9; Round=1.1; break;
            case EFigure::Cow: Tall=1.5; Round=1.; break;
            case EFigure::LyingCow: Tall=.9; Round=1.; break;
            case EFigure::Sheep: case EFigure::LyingSheep: Tall=.9; Round=.6; break;
            case EFigure::Dog: Tall=.6; Round=.4; break;
            case EFigure::Duck: case EFigure::Hen: Tall=.4; Round=.2; break;
            case EFigure::Kids: Tall=1.25; Round=.3; break;
            case EFigure::Washing: Tall=2.; Round=.1; break;
            default: break;
            }
            // What lies a hand high on the ground is stood on: the tiles of the towns, the chessboard for giants. His own soles are lifted the same way (SoleLift). Asked now and then, and never in one jump.
            if(Away<45.*45. && F.Beast<0 && (Towny || F.Set==uint8(EFigure::Dog))) {
                if((n+int(GFrameCounter))%4==0) {
                    const bool bOwn=bDek || F.Rolls!=255 || (Towny && TownSits(F)); const double Over=bOwn?0.:RoadDeck.Rise(F.Spot.X,F.Spot.Y,F.Height);
                    F.LiftTo=Over<.2?Over:0.;
                }
                F.Lift=FMath::Lerp(F.Lift,F.LiftTo,FMath::Min(1.,Dt*14.));
            }
            if(Away<40. && InLens(AanM(FVector(F.Spot.X,F.Spot.Y,F.Height),bDek),Tall,Round,bShy?.25:0.)) F.Shy=.3; else F.Shy=FMath::Max(0.,F.Shy-Dt);
            Each.Now[n]=FTransform(FRotator(0.,F.Face-90.,0.),FVector(F.Spot.X,F.Spot.Y,F.Height+F.Lift+.62*FMath::Sin(PI*F.Hop))*100.,FVector(F.Shy>0.?.001:F.Size));
            // Four legs stand along the slope: level on a hillside, two hooves were in the ground and two in the air.
            if(F.Beast>=0 && F.Set!=uint8(EFigure::Duck) && F.Set!=uint8(EFigure::Hen)) {
                static TArray<FVector> Under; if(Under.Num()<=F.Beast) Under.SetNumZeroed(int(Game.herds.all.size()));
                FVector& Up=Under[F.Beast];
                if(Away<140.*140. && (Up.IsZero() || (n+int(GFrameCounter))%5==0)) {
                    const auto Kind=Game.herds.all[size_t(F.Beast)].kind;
                    const double L=Herds::HalfLong(Kind)*.75,W=FMath::Max(.3,Herds::HalfWide(Kind)),Cs=FMath::Cos(FMath::DegreesToRadians(F.Face)),Sn=FMath::Sin(FMath::DegreesToRadians(F.Face));
                    const auto Soil=[&](double U,double V) { return Surface(F.Spot.X+Cs*U-Sn*V,F.Spot.Y+Sn*U+Cs*V); };
                    const double Rise=FMath::Clamp((Soil(L,0.)-Soil(-L,0.))/(2.*L),-.55,.55), Side=FMath::Clamp((Soil(0.,W)-Soil(0.,-W))/(2.*W),-.45,.45);
                    const FVector Now2=FVector(-Cs*Rise+Sn*Side,-Sn*Rise-Cs*Side,1.).GetSafeNormal();
                    Up=Up.IsZero()?Now2:FMath::Lerp(Up,Now2,.35).GetSafeNormal();
                }
                if(!Up.IsZero()) Each.Now[n].SetRotation(FQuat::FindBetweenNormals(FVector::UpVector,Up)*Each.Now[n].GetRotation());
            }
            if(Towny && (F.Rolls!=255 || F.Mate==FPlekShow::Keeper)) TownRides(F,Each.Now[n]);
            if(Game.klein.size>1.5 && !bDek) KleinWijk(Each.Now[n]);          // nobody is ever under the feet of a giant
            if(bDek) Each.Now[n]*=Vaart;
            // Close to him he has a body of his own (IslandVolkShow.inl); the one in the batch is as good as gone.
            const bool bLives=F.Lives!=255; if(bLives) { Nearby[F.Lives].At=Each.Now[n]; Each.Now[n].SetScale3D(FVector(.001)); }
            if((bShy!=(F.Shy>0.) || bLives!=F.bLived || bNew || (bVaart!=bFolkSailed && OfShip(F.Home.X,F.Home.Y,F.Z))) && Each.Before.IsValidIndex(n)) Each.Before[n]=Each.Now[n];       // no smear
            F.bLived=bLives;
        }
        if(!Stretch.Num()) continue;
        DropShade(Each.Shade,Each.Now,Each.Rows,Each.Now.Num(),&Each.Who);
        if(Each.Before.Num()!=Each.Now.Num() || Each.bFresh) Each.Before=Each.Now;
        for(const FIntPoint& Part:Stretch) {
            const int Long2=Part.Y-Part.X+1;
            const TArray<FTransform> To(Each.Now.GetData()+Part.X,Long2), From(Each.Before.GetData()+Part.X,Long2);
            Each.Body->BatchUpdateInstancesTransforms(Part.X,To,From,true,false,false);
            Each.Body->SetCustomData(Part.X,Part.Y,TConstArrayView<float>(Each.Rows.GetData()+Part.X*Floats,Long2*Floats),false);       // "dirty" would build the whole row anew every picture
            FMemory::Memcpy(Each.Before.GetData()+Part.X,To.GetData(),Long2*sizeof(FTransform));
        }
        Each.bFresh=false;
    }
    bFolkSailed=bVaart;
    LiveVolk(Dt);
    CarryTown(Dt);
}

// Everybody knows him. Whoever he meets says hello, most of them by his name, and the more he
// has done for the island, the prouder they are of him.
void AIslandPilot::ChatStreet(double Dt)
{
    auto& A=SmallLife;
    auto& C=A.Chat;
    C.Age+=Dt;
    if(C.Who>=0 && C.Age>C.Life) C.Who=-1;
    A.NextChat-=Dt;
    if(A.NextChat>0. || C.Who>=0 || Dt<=0. || InMenu() || bHelp || Contest.Active() || Game.space.Busy() || Game.Hauled() || Game.airborne || Ocean.bUnder || Lore.WordsTime>0. || Lore.Banners.Num()) return;
    const Pose& P=Game.Player();
    const bool Riding=Game.active!=Foot;
    const double Speed=FMath::Abs(P.speed), Reach=Riding?15.:7.;
    if(Speed>17. || Game.Sailing()) return;
    const FVector2D Him(P.x,P.y), Look=FVector2D(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw));
    int Best=-1; double Nearest=Reach;
    for(int i=0;i<Folk.Num();i++) {
        const FFolk& F=Folk[i];
        if(F.Set>=uint8(EFigure::Cow) || F.RunLeft>0. || F.Size<.3) continue;      // (nor who is only there at Christmas)
        const FVector2D To=F.Spot-Him; const double Far=To.Size();
        if(Far>Nearest || Far<1. || FMath::Abs(F.Height-P.z)>4. || (To/Far|Look)<.45 || A.Met.Contains(i)) continue;
        Nearest=Far; Best=i;
    }
    if(Best<0) { A.NextChat=.4; return; }
    const FFolk& F=Folk[Best];
    A.Met.Add(Best); if(A.Met.Num()>14) A.Met.RemoveAt(0);
    const FString Id=F.Person>=0?FString():FString(Casting[F.Kind].Id);
    const bool Child=TownChild(F) || Id.Contains(TEXT("child")) || Id.Contains(TEXT("boy")) || Id.Contains(TEXT("girl"));
    const bool Woman=TownWoman(F) || Id.Contains(TEXT("woman")) || Id.Contains(TEXT("_f_"));
    const FString Name=Saga.look.name.empty()?FString():FString(UTF8_TO_TCHAR(Saga.look.name.c_str())).ToUpper();
    const bool Hero1=(Saga.done>>14&1u)!=0;
    struct FHello { const TCHAR* Words; const TCHAR* Key; int When; };     // 0 always, 1 in a car, 2 on foot, 3 when the star shines again, 4 in the rain, 5 at night, 6 in the snow, 7 at Christmas, 8 the Kerstman
    static const FHello All[]={
        {TEXT("HOI %s!"),TEXT("hoi"),0},{TEXT("HALLO %s!"),TEXT("hallo"),0},{TEXT("HE, %s!"),TEXT("he"),0},{TEXT("DAG %s!"),TEXT("dag"),0},
        {TEXT("MOOIE AUTO!"),TEXT("auto"),1},{TEXT("DAT IS EEN SNELLE!"),TEXT("snel"),1},{TEXT("TOET TOET!"),TEXT("toet"),1},
        {TEXT("LEUKE KLEREN!"),TEXT("kleren"),2},{TEXT("WAT GA JIJ DOEN?"),TEXT("doen"),2},{TEXT("FIJNE DAG!"),TEXT("fijn"),2},
        {TEXT("%s, ONZE HELD!"),TEXT("held"),3},{TEXT("BEDANKT, %s!"),TEXT("bedankt"),3},{TEXT("BRR, NAT!"),TEXT("nat"),4},{TEXT("WAT EEN STERREN!"),TEXT("nacht"),5},
        {TEXT("BRR, KOUD!"),TEXT("koud"),6},{TEXT("JOEPIE, SNEEUW!"),TEXT("sneeuw"),6},{TEXT("FIJN KERSTFEEST!"),TEXT("kerst"),7},{TEXT("VROLIJK KERSTFEEST, %s!"),TEXT("kerst"),7},{TEXT("HO HO HO!"),TEXT("hoho"),8},{TEXT("DAG %s! HO HO HO!"),TEXT("hoho"),8}};
    const bool bSanta=Best==Kerst.Santa;
    const FHello* Pick=nullptr;
    for(int Try=0;Try<12 && !Pick;Try++) {
        const FHello& H=All[FMath::RandRange(0,int(UE_ARRAY_COUNT(All))-1)];
        const bool Fits=bSanta?H.When==8:H.When==0 || (H.When==6 && Game.weather.white>.5) || (H.When==7 && Game.kerst.Dressed()) || (H.When==1 && Game.Driving()) || (H.When==2 && !Riding) || (H.When==3 && Hero1) || (H.When==4 && Game.weather.rain>.3) || (H.When==5 && Game.weather.Night()>.6 && Game.weather.rain<.1);
        if(Fits) Pick=&H;
    }
    if(!Pick) Pick=bSanta?&All[UE_ARRAY_COUNT(All)-2]:&All[0];
    if(bSanta) Sounds.Play(ESound::hohoho,.8);
    C.Who=Best; C.Age=0.; C.Life=2.8; C.bHappy=Child;
    C.Words=FString(Pick->Words).Replace(TEXT("%s"),*Name).Replace(TEXT(" !"),TEXT("!")).Replace(TEXT(", !"),TEXT("!")).TrimStartAndEnd();
    Folk[Best].Hop=Child?1.:Folk[Best].Hop;
    Voice.Say(FName(*FString::Printf(TEXT("straat_%s_%s"),Child?TEXT("kind"):Woman?TEXT("vrouw"):TEXT("man"),Pick->Key)),3.,.6);
    A.NextChat=Riding?9.:6.5; A.Said++;
}

#include "IslandBurgersFront.h"
#include "IslandBurgersShow.inl"
#include "IslandArtiestShow.inl"
#include "IslandBuitenShow.inl"
