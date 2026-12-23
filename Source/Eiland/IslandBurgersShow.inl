// The people who live in the towns, in the game: who of them is which figure, what they do as a clip, their front doors, and the traffic that
// stops for them. Their days are made in IslandBurgersPlan.cpp and lived in IslandBurgers.cpp. Included at the end of IslandFolk.cpp.
#pragma once
#include "IslandTownsfolk.inl"
#include "IslandTraffic.h"
#include "HAL/IConsoleManager.h"

namespace
{
constexpr uint8 Empty=255; constexpr int Bell=100;       // from this number on a door is one of the buildings with a face
// Who fits which part: the numbers of the people in IslandTownsfolk.inl.
struct FTypes { TArray<int> Men,Women,Kids,Old,Joggers; };
const FTypes& Types()
{
    static FTypes T; if(T.Men.Num()) return T;
    using IslandTown::ERole;
    for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) {
        const auto& P=IslandTown::People[i]; const FString Name(P.Mesh);
        if(P.Role==ERole::Jog) T.Joggers.Add(i);
        else if(Name.Contains(TEXT("_oma")) || Name.Contains(TEXT("_opa"))) T.Old.Add(i);
        else if(P.Role==ERole::Town || P.Role==ERole::Photo || (P.Role==ERole::Post && P.Rig!=2)) (P.Rig==2?T.Kids:P.Rig==1?T.Women:T.Men).Add(i);
    }
    return T;
}
}

// Somebody else of the same sort, when this one is among the others already: nobody sees the same boy twice in one ring.
void AIslandPilot::Another(int Id,const TArray<int>& Others)
{
    FFolk& F=Folk[Id]; if(F.Person<0) return;
    const auto Twice=[&](int Who) { for(int k:Others) if(k!=Id && Folk[k].Person==Who) return true; return false; };
    if(!Twice(F.Person)) return;
    const FTypes& T=Types(); const auto& P=IslandTown::People[F.Person]; const TArray<int>& All=P.Rig==2?T.Kids:P.Rig==1?T.Women:T.Men;
    for(int k=0;k<All.Num();k++) if(const int Who=All[(k+int(F.Luck*97.))%All.Num()];!Twice(Who)) { F.Person=int16(Who); Recast(Id); return; }
}

// Before the batches are made: enough of everybody, each with what he carries. Who of them is out there follows when the days are ready.
void AIslandPilot::HouseBurgers()
{
    if(!TownReady() || Burg.Pool[0].Num()) return;
    using IslandTown::EHold; using IslandTown::EGear; using IslandTown::EDo;
    const FTypes& T=Types();
    const auto Add=[&](const TArray<int>& From,int Nth,EFigure Set,int Hold,int Rolls)->int {
        if(!From.Num()) return -1;
        const int Id=AddFolk(Set,Nth,0.,0.,-90.,0.); FFolk& F=Folk[Id]; if(F.Person<0) return -1;
        const auto& P=IslandTown::People[From[Nth%From.Num()]];
        F.Person=int16(From[Nth%From.Num()]); Recast(Id);
        F.Size=P.Rig==2?.93+.14*FMath::Frac(F.Luck*17.):.965+.07*FMath::Frac(F.Luck*17.);
        F.Rest=uint8(F.Luck<.4?EDo::Idle:F.Luck<.75?EDo::Stand:EDo::Hips); F.Goes=uint8(P.Role==IslandTown::ERole::Jog?EDo::Jog:EDo::Walk); F.Does=uint8(EDo::Stand);
        F.Holds=Hold>=0?uint8(Hold):Empty; F.Rolls=Empty; if(Rolls>=0) { F.Rolls=uint8(Rolls); F.Goes=uint8(EDo::Push); }
        F.Burger=-2; F.bAway=true; F.bDeck=true; F.Spot={0.,0.}; return Id;
    };
    const auto Fill=[&](int Kind,const TArray<int>& From,int Many,EFigure Set,TFunctionRef<int(int)> Hold,int Rolls=-1) { for(int n=0;n<Many;n++) if(const int Id=Add(From,n,Set,Hold(n),Rolls);Id>=0) Burg.Pool[Kind].Add(Id); };
    const auto Grown=[](int N) { const int K=(N*7)%20; return K<4?int(EHold::Phone):K<7?int(EHold::Bag):K<9?int(EHold::Ice):K<11?int(EHold::Cup):-1; };
    const auto Small=[](int N) { return N%4==1?int(EHold::Ice):-1; };
    const auto None=[](int) { return -1; };
    Fill(0,T.Men,190,EFigure::Town,Grown); Fill(1,T.Women,200,EFigure::Town,Grown); Fill(2,T.Kids,190,EFigure::Kids,Small);
    Fill(3,T.Old,46,EFigure::Town,None); Fill(4,T.Joggers,26,EFigure::Town,None);
    TArray<int> Both=T.Women; for(int i=0;i<T.Men.Num();i++) Both.Insert(T.Men[i],FMath::Min(Both.Num(),i*2)); Fill(5,Both,34,EFigure::Town,None,int(EGear::Pram));
    // A dog goes with whoever has it: on a leash, beside him.
    for(int n=0;n<36;n++) { const int Id=AddFolk(EFigure::Dog,n,0.,0.,-90.,0.); FFolk& F=Folk[Id]; F.Burger=-2; F.bAway=true; F.bDeck=true; Burg.Pool[6].Add(Id); }
}

// Their days, on a thread: with a copy of everything solid as it stands now.
void AIslandPilot::AskBurgers()
{
    if(Burg.bAsked || !Burg.Pool[0].Num()) return;
    Burg.bAsked=true;
    auto World=std::make_shared<Burgers::World>(); World->walls=Game.walls; World->spots=std::move(Burg.Live.offered); World->share=double(TuneBurgers());
    for(const auto& Spout:Town.Spouts) for(const FVector& Foot:Spout.Feet) World->walls.push_back({Foot.X,Foot.Y,.5,.5,Foot.Z+1.5,Foot.Z-1.5});      // and they go round the jets of a fountain
    for(const FArtiest& One:Artiesten.All) { World->walls.push_back({One.At.X,One.At.Y,.8,.8,One.At.Z+1.5,One.At.Z-1.5}); for(int Id:One.Crowd) World->walls.push_back({Folk[Id].Home.X,Folk[Id].Home.Y,.28,.28,Folk[Id].Z+1.5,Folk[Id].Z-1.5}); }      // and round the artists and whoever stands there
    // Every front door of the buildings with a face opens (IslandGevelBel.cpp): somebody lives behind each of them.
#if __has_include("IslandGevelVorm.inl")
    for(int k=0;k<Gevel.Bells.Num();k++) if(const auto& B=Gevel.Bells[k];wijk::Planned(B.At.X,B.At.Y)) World->spots.push_back({Burgers::Sort::Home,B.At.X,B.At.Y,B.At.Z,B.Yaw,Bell+k,1.,-1});
#else
    for(int Town=0;Town<wijk::Towns();Town++) for(const auto& L:wijk::Lots(Town)) if(L.kind==wijk::Build::Free || L.kind==wijk::Build::Tower) World->spots.push_back({Burgers::Sort::Home,L.x,L.y,Ground+L.z+wijk::WalkTop,L.yaw,0,1.,-1});
#endif
    Burg.Coming=Async(EAsyncExecution::Thread,[World] { return Burgers::Make(*World); });
}
float AIslandPilot::TuneBurgers() { float Share=1.f; FParse::Value(FCommandLine::Get(),TEXT("Burgers="),Share); return Share; }

void AIslandPilot::TakeBurgers()
{
    if(!Burg.Coming.IsValid() || !Burg.Coming.IsReady()) return;
    Burg.Live.Take(Burg.Coming.Consume()); const auto& Plan=*Burg.Live.plan;
    Burg.Who.Init(-1,int(Plan.all.size())); Burg.Dog.Init(-1,int(Plan.groups.size())); Burg.Till.Init(0.,Folk.Num());
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BURGERS %d people in %d groups; %d places, %d joints, %d out of reach, planned in %.1f s"),
        int(Plan.all.size()),int(Plan.groups.size()),int(Plan.spots.size()),Plan.nodes,Plan.lost,Plan.seconds);
}

// There are thousands of them, and figures for whoever is near. The same person gets the same figure as long as it is free.
int AIslandPilot::DressBurger(int Kind,uint32 Luck)
{
    const auto& Pool=Burg.Pool[Kind]; if(!Pool.Num()) return -1;
    for(int n=0;n<Pool.Num();n++) if(const int Id=Pool[int((Luck+uint32(n)*7u)%uint32(Pool.Num()))];Burg.Till[Id]<=Game.time && Folk[Id].bAway) { Burg.Till[Id]=1.e12; return Id; }
    return -1;
}
void AIslandPilot::UndressBurger(int Id)
{
    FFolk& F=Folk[Id]; F.bAway=true; F.Burger=-2; F.Leash=-1; if(F.bBrolly) { F.bBrolly=false; F.Goes=uint8(IslandTown::EDo::Walk); F.Rest=uint8(F.Luck<.4?IslandTown::EDo::Idle:F.Luck<.75?IslandTown::EDo::Stand:IslandTown::EDo::Hips); } Burg.Till[Id]=Game.time+.6;
}

// Once a picture, before everybody is drawn.
void AIslandPilot::StepBurgers(double Dt)
{
    using D=Burgers::Does; using IslandTown::EDo;
    AskBurgers(); TakeBurgers();
    if(!Burg.Live.plan) return;
    auto& Plan=*Burg.Live.plan; const Pose& P=Game.Player();
    Burgers::See See; See.now=Game.words.on?Game.words.clock:Game.time; See.him=P; See.foot=Game.active==Foot && !Game.Hauled(); See.hour=Game.weather.hour; See.rain=FMath::Max(Game.weather.rain,0.);
    // Where one looks from: with a camera of its own (a photo, the title, a story) the town lives there, and not round him.
    const FVector Lens=Camera->GetComponentLocation()*.01; if(FMath::Max(FMath::Abs(Lens.X-P.x),FMath::Abs(Lens.Y-P.y))>90.) { See.apart=true; See.eyeX=Lens.X; See.eyeY=Lens.Y; }
    const double Hx=See.X(),Hy=See.Y(); See.look=FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw);
    static TArray<Pose> Cars; Cars.Reset();
    if(Game.crash.roads) for(const auto& C:Game.crash.roads->Cars()) if(FMath::Abs(C.p.x-Hx)<150. && FMath::Abs(C.p.y-Hy)<150.) Cars.Add(C.p);
    if(Game.active!=Foot) Cars.Add(P);
    See.cars=Cars.GetData(); See.many=Cars.Num();
    // Whoever is greeting him, stepping aside or dancing with him does not go on with his day.
    for(int i=0;i<Burg.Who.Num();i++) if(Burg.Who[i]<0) Plan.all[size_t(i)].held=false; else { const FFolk& F=Folk[Burg.Who[i]]; Plan.all[size_t(i)].held=!F.bAway && (F.RunLeft>0. || F.SayLeft>0. || F.GuestLeft>0. || F.Calm>0. || WithTown.Who==Burg.Who[i] || F.Off.SizeSquared()>.36); }
    Burg.Live.Reach=170.; Burg.Live.Step(Dt,See);
    Burg.Without=Burg.Brollies=0;
    for(int i=0;i<Burg.Who.Num();i++) {
        const auto& O=Plan.all[size_t(i)]; const auto& G=Plan.groups[size_t(O.group)]; int& Id=Burg.Who[i];
        const bool bHere=G.near && O.seen, bWas=Id<0 || FMath::Square(O.x-Folk[Id].Home.X)+FMath::Square(O.y-Folk[Id].Home.Y)>9.;      // new here, or gone to where he belongs behind his back
        if(!bHere) {
            if(Id>=0) { UndressBurger(Id); Id=-1; if(int& Pet=Burg.Dog[O.group];O.nth==0 && Pet>=0) { UndressBurger(Pet); Pet=-1; } }
            continue;
        }
        if(Id<0) {
            using K=Burgers::Kin; const uint32 Luck=G.luck*31u+uint32(O.nth)*977u;
            const int Own=G.kin==K::Old?3:G.kin==K::Jogger?4:G.kin==K::Pram?5:int(O.who);
            Id=DressBurger(Own,Luck); if(Id<0) Id=DressBurger(Own==2?2:int(O.who),Luck); if(Id<0 && O.who!=2) Id=DressBurger(O.who==0?1:0,Luck);
            if(Id<0) { Burg.Without++; continue; }
            Folk[Id].Burger=i; Folk[Id].bAway=false; Folk[Id].Greeted=99.*O.luck;
            if(G.kin==K::Dog && O.nth==0) if(const int Pet=DressBurger(6,Luck);Pet>=0) { Burg.Dog[O.group]=Pet; Folk[Pet].Leash=Id; }
        }
        FFolk& F=Folk[Id];
        F.Home={O.x,O.y}; F.Z=F.ZEnd=O.z; F.Along=0.; F.Reach=0.; F.Heading=FMath::RadiansToDegrees(O.yaw);
        if(bWas) { F.Spot=F.Home; F.Off=FVector2D::ZeroVector; F.Face=F.Heading; F.Height=O.z; F.RunLeft=F.SayLeft=F.Calm=F.GuestLeft=0.; F.Swivel=0.; }
        // On stairs and slopes his feet are where the floor is.
        if(G.near && O.seen && O.pace>.1 && FMath::Abs(O.x-Hx)<55. && FMath::Abs(O.y-Hy)<55.) if(const double Soil=FloorDrawn(O.x,O.y,O.z+.4);FMath::Abs(Soil-O.z)<.45) F.Z=F.ZEnd=FMath::Abs(Soil-F.Height)<.6?FMath::Lerp(F.Height,Soil,FMath::Min(1.,Dt*14.)):Soil;
        F.bSat=O.does==D::Sit || O.does==D::Chat;
        // Whoever stays out in the rain puts up his umbrella, each a moment after the other.
        if(F.Rolls==Empty && F.Goes!=uint8(EDo::Jog)) {
            const bool bUp=G.shelter && O.nth==0 && !F.bSat && See.rain>(F.bBrolly?.10:.14+.16*O.luck);
            if(bUp!=F.bBrolly) {
                F.bBrolly=bUp; F.Goes=uint8(bUp?EDo::Brolly:EDo::Walk); F.Rest=uint8(bUp?EDo::Brollystand:F.Luck<.4?EDo::Idle:F.Luck<.75?EDo::Stand:EDo::Hips);
                if(F.Clip<=1) { F.Last=F.Clip; F.LastFrame=F.Frame; F.Blend=1.; }
            }
            Burg.Brollies+=bUp?1:0;
        }
        if(O.does==D::Walk || O.does==D::Wait || O.does==D::In) { F.bAct=false; if(O.does==D::Walk && O.pace>.4 && F.Blend>=1.) F.bHandFull=F.Holds==uint8(IslandTown::EHold::Bag) || F.Holds==uint8(IslandTown::EHold::Ice); }
        else {
            // What he does there, by what he has with him.
            const double Own=FMath::Frac(F.Luck*31.7+O.x*.13); EDo Do=EDo::Stand; bool bAct=false;
            switch(O.does) {
            case D::Sit: Do=EDo::Sit; bAct=true; break;
            case D::Chat: Do=EDo::Sittalk; bAct=true; break;
            // Children who play on the corner hop, clap and dance; now and then one of them tells something.
            case D::Talk: Do=G.kin==Burgers::Kin::Kids && F.Holds==Empty?(Own<.30?EDo::Hop:Own<.52?EDo::Clap:Own<.74?EDo::Dance:EDo::Talk):EDo::Talk; bAct=true; break;
            case D::Buy: Do=Own<.6?EDo::Talk:EDo::Point; bAct=true; break;
            case D::Look: Do=Own<.35?EDo::Point:Own<.6?EDo::Hips:EDo::Stand; bAct=Do==EDo::Point; break;
            case D::Ring: Do=F.Holds==uint8(IslandTown::EHold::Phone)?EDo::Phone:EDo::Stand; bAct=Do==EDo::Phone; break;
            default: break;
            }
            if(F.Holds==uint8(IslandTown::EHold::Ice) && (O.does==D::Look || O.does==D::Ring || O.does==D::Stand)) { Do=EDo::Eat; bAct=true; }
            if(F.Rolls!=Empty) { Do=EDo::Stand; bAct=false; }
            if(F.bBrolly) { Do=EDo::Brollystand; bAct=false; }
            F.Does=uint8(Do); F.bAct=bAct; F.bHandFull=F.Holds!=uint8(IslandTown::EHold::Phone)?F.Holds!=uint8(IslandTown::EHold::Cup) || F.bSat:Do==EDo::Phone;
        }
    }
    for(int g=0;g<Burg.Dog.Num();g++) if(Burg.Dog[g]>=0) {
        FFolk& Pet=Folk[Burg.Dog[g]]; const FFolk& Boss=Folk[Pet.Leash]; const bool bWas=Pet.bAway;
        Pet.bAway=false; Pet.Z=Pet.ZEnd=Boss.Z; if(bWas || FVector2D::DistSquared(Pet.Spot,Boss.Spot)>400.) { Pet.Home=Pet.Spot=Boss.Spot; Pet.Off=FVector2D::ZeroVector; Pet.Face=Boss.Face; }
    }
    // The traffic waits for whoever is on a zebra.
    if(auto* Roads=Game.crash.roads) { Roads->stripes.clear(); for(int z:Burg.Live.walked) { const auto& Z=Plan.zebras[size_t(z)]; Roads->stripes.push_back({Z.x,Z.y,Z.yaw,Z.half}); } }
    // Their front doors: those of the buildings themselves, and those of the kit.
#if __has_include("IslandGevelVorm.inl")
    const auto Swing=[&](int k,double Open) {
        auto& B=Gevel.Bells[k]; for(const auto& V:Gevel.Visits) if(V.Bell==k) return;       // he has rung there himself: that goes before it
        B.Open=Open; const double Turn=1.50*FMath::SmoothStep(0.,1.,Open);
        for(int n=0;n<B.Leaves;n++) if(B.Body && B.Index[n]>=0) { FTransform Now=B.Hung[n]; Now.SetRotation(FQuat(FVector::UpVector,(n?1.:-1.)*Turn)*B.Hung[n].GetRotation()); B.Body->UpdateInstanceTransform(B.Index[n],Now,true,true,false); }
    };
    for(int n=Burg.Ajar.Num()-1;n>=0;n--) { bool bStill=false; for(const auto& F:Burg.Live.leaves) bStill|=Plan.spots[size_t(F.spot)].id==Bell+Burg.Ajar[n]; if(!bStill) { Swing(Burg.Ajar[n],0.); Burg.Ajar.RemoveAtSwap(n); } }
    for(const auto& F:Burg.Live.leaves) if(const auto& S=Plan.spots[size_t(F.spot)];S.id>=Bell && S.id-Bell<Gevel.Bells.Num() && FMath::Square(S.x-Hx)+FMath::Square(S.y-Hy)<120.*120.) { Swing(S.id-Bell,F.open); Burg.Ajar.AddUnique(S.id-Bell); }
#endif
    for(int n=0;n<Burg.Leaves.Num();n++) {
        auto& L=Burg.Leaves[n]; if(!L.Hole || !L.Wing || !L.Panel) continue;
        const Burgers::Leaf* Now=nullptr; double Least=70.*70.; int Rank=0;
        for(const auto& F:Burg.Live.leaves) if(F.open>.01) { const auto& S=Plan.spots[size_t(F.spot)]; if(S.id>0 && S.id<Bell && FMath::Square(S.x-Hx)+FMath::Square(S.y-Hy)<Least && Rank++==n) Now=&F; }
        const bool bShow=Now!=nullptr; if(L.bShown!=bShow) { L.bShown=bShow; L.Hole->SetVisibility(bShow); L.Wing->SetVisibility(bShow); L.Panel->SetVisibility(bShow); }
        if(!bShow) { L.Spot=-1; continue; }
        const auto& S=Plan.spots[size_t(Now->spot)]; const auto& Front=burgerfront::Of(S.id);
        if(L.Spot!=Now->spot) {
            L.Spot=Now->spot; const FLinearColor C=FLinearColor::FromSRGBColor(FColor((Front.Hue>>16)&255,(Front.Hue>>8)&255,Front.Hue&255));
            for(auto* Part:{L.Wing.Get(),L.Panel.Get()}) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0))) for(const TCHAR* Key:{TEXT("Color"),TEXT("Tint")}) Skin->SetVectorParameterValue(Key,Part==L.Panel.Get()?C*1.5f:C);
            if(S.sort==Burgers::Sort::Shop && FMath::Square(S.x-Hx)+FMath::Square(S.y-Hy)<18.*18.) Sounds.Play(ESound::ding,.11,0.,1.05+.1*FMath::Frac(S.x*.37));
        }
        const double Yaw=FMath::RadiansToDegrees(S.yaw),Wide=Front.Wide*S.wide,High=Front.High; const FVector Out(FMath::Cos(S.yaw),FMath::Sin(S.yaw),0.),Side(-Out.Y,Out.X,0.);
        const FVector Foot=FVector(S.x,S.y,S.z)+Out*Front.In;
        L.Hole->SetWorldTransform(FTransform(FRotator(0.,Yaw,0.),(Foot+FVector(0.,0.,High*.5))*100.,FVector(.02,Wide,High)));
        const double Turn=Yaw+100.*FMath::SmoothStep(0.,1.,Now->open)*1.; const FVector Hinge=Foot+Out*.04-Side*(Wide*.5),Along(-FMath::Sin(FMath::DegreesToRadians(Turn)),FMath::Cos(FMath::DegreesToRadians(Turn)),0.);
        const auto Wing=[&](UStaticMeshComponent* Part,double Thick,double W,double H,double Up) { Part->SetWorldTransform(FTransform(FRotator(0.,Turn,0.),(Hinge+Along*(Wide*.5)+FVector(0.,0.,Up))*100.,FVector(Thick,W,H))); };
        Wing(L.Wing,.045,Wide-.02,High-.02,High*.5); Wing(L.Panel,.06,Wide-.36,High*.62,High*.60);
    }
}
