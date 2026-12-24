// The people of the town (Tools/hero/town.py): thirty of them on three skeletons, each in his own colours. Here is who stands where,
// what he does there, what he holds or pushes, and how he answers: he looks at whoever comes by, waves, jumps along when the boy
// jumps, looks up when he whistles and dances when he dances. Where they walk and how they get out of his way is in IslandFolk.cpp.
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Misc/PackageName.h"
#include "IslandTownsfolk.inl"

using namespace island;

namespace town
{
using IslandTown::EDo;
using IslandTown::EHold;
using IslandTown::EGear;
using IslandTown::ERole;
constexpr int Floats=9;                  // what M_Hero reads for each of them: see Tools/ImportHero.py
constexpr uint8 Nothing=255;
uint32 Stir(uint32 X) { X^=X>>16; X*=0x7feb352dU; X^=X>>15; X*=0x846ca68bU; return X^(X>>16); }

// Everybody of a kind: grown-ups of the town with now and then a postman or a supporter in between.
const TArray<int>& Choir(EFigure Set)
{
    static TArray<int> Lists[int(EFigure::Washing)+1];
    auto& One=Lists[int(Set)];
    if(One.Num()) return One;
    for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) {
        const auto& P=IslandTown::People[i];
        const bool Child=P.Rig==2;
        int Tickets=0;
        switch(Set) {
        case EFigure::Kids: Tickets=Child && P.Role!=ERole::Kerst?(P.Role==ERole::Town?3:1):0; break;
        case EFigure::Crew: Tickets=P.Role==ERole::Build?5:P.Role==ERole::Post?1:0; break;
        case EFigure::West: Tickets=P.Role==ERole::West?1:0; break;
        case EFigure::Farmer: Tickets=P.Role==ERole::Farm?1:0; break;
        case EFigure::Travel: case EFigure::Seated: Tickets=Child?0:P.Role==ERole::Town?2:P.Role==ERole::Photo?1:0; break;
        case EFigure::Town: Tickets=Child?0:P.Role==ERole::Town?4:P.Role==ERole::Photo || P.Role==ERole::Post || P.Role==ERole::Fan?1:0; break;
        default: break;
        }
        for(int k=0;k<Tickets;k++) One.Add(i);
    }
    return One;
}
}

using namespace town;

bool AIslandPilot::TownReady()
{
    static const bool Ready=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(IslandTown::People[0].Mesh)));
    return Ready;
}

// The movements are rows of a picture (T_town_*_bones, ImportHero.py), and the code counts on those rows. Whoever is sent past the end of an older
// picture stands in his rest pose, arms wide and his head through the roof of his car. So that is looked at once, and said out loud.
bool AIslandPilot::TownFits()
{
    static const bool Fits=[]{
        if(!TownReady()) return false;
        bool bAll=true; static const TCHAR* const Rigs[]={TEXT("man"),TEXT("woman"),TEXT("child")};
        for(int r=0;r<3;r++) {
            int Wants=0; for(const auto& Each:IslandTown::Rows[r]) Wants=FMath::Max(Wants,int(Each.First)+int(Each.Frames));
            const auto* Card=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Generated/Hero/Textures/T_town_%s_bones.T_town_%s_bones"),Rigs[r],Rigs[r]),nullptr,LOAD_NoWarn|LOAD_Quiet);
            const int Has=Card?int(Card->GetImportedSize().Y):0;
            if(Has>=Wants) continue;
            bAll=false; UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING T_town_%s_bones has %d rows, the code wants %d: Content/Generated/Hero is older than the code"),Rigs[r],Has,Wants);
        }
        return bAll;
    }();
    return Fits;
}

// Somebody new: who of them is it, and what does he do when he stands there?
void AIslandPilot::CastTown(FFolk& One,int Nth,int Part)
{
    const EFigure Set=EFigure(One.Set);
    if(Set==EFigure::Guard || Set==EFigure::Station || Set==EFigure::Angler || Set>=EFigure::Cow) return;
    if(!TownReady()) return;
    const uint32 Dice=Stir(uint32(Nth)*2654435761U+uint32(Folk.Num())*40503U+17U);
    int Who=-1;
    if(Part>=0) {
        TArray<int,TInlineAllocator<8>> Fit;
        for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) if(int(IslandTown::People[i].Role)==Part && (IslandTown::People[i].Rig==2)==(Set==EFigure::Kids)) Fit.Add(i);
        if(Fit.Num()) Who=Fit[Dice%uint32(Fit.Num())];
    }
    if(Who<0) { const auto& All=Choir(Set); if(!All.Num()) return; Who=All[Dice%uint32(All.Num())]; }
    const auto& P=IslandTown::People[Who];
    One.Person=int16(Who);
    One.Size=P.Rig==2?.93+.14*FMath::Frac(One.Luck*17.):.965+.07*FMath::Frac(One.Luck*17.);
    One.Rest=uint8(One.Luck<.4?EDo::Idle:One.Luck<.7?EDo::Stand:EDo::Hips);
    One.Goes=uint8(P.Role==ERole::Jog?EDo::Jog:EDo::Walk);
    const double Which=FMath::Frac(One.Luck*31.7);
    if(Set==EFigure::Seated) { One.Does=uint8(Which<.5?EDo::Sit:EDo::Sittalk); One.Rest=One.Does; if(One.Does==uint8(EDo::Sit)) One.Holds=uint8(EHold::Cup); }
    else if(Set==EFigure::Travel) { One.Holds=uint8(EHold::Bag); One.Does=uint8(EDo::Stand); }
    else if(P.Role==ERole::Photo) { One.Does=uint8(EDo::Photo); One.Holds=uint8(EHold::Camera); }
    else if(P.Role==ERole::Fan) One.Does=uint8(Which<.5?EDo::Cheer:EDo::Clap);
    else if(Set==EFigure::Kids) { One.Does=uint8(Which<.3?EDo::Talk:Which<.5?EDo::Hop:Which<.7?EDo::Clap:EDo::Eat); }
    else if(Set==EFigure::Crew) One.Does=uint8(Which<.5?EDo::Point:EDo::Hips);
    else One.Does=uint8(Which<.36?EDo::Talk:Which<.60?EDo::Phone:Which<.78?EDo::Eat:EDo::Hips);
    if(One.Does==uint8(EDo::Phone)) One.Holds=uint8(EHold::Phone);
    if(One.Does==uint8(EDo::Eat)) One.Holds=uint8(EHold::Ice);
    if(One.Reach>0. && One.Holds==Nothing && P.Rig==1 && Which>.8) One.Holds=uint8(EHold::Bag);
}

// What he does there, for whoever puts him down.
AIslandPilot::FFolk& AIslandPilot::Busy(int Which,int Do,int Hold,int Vehicle)
{
    FFolk& One=Folk[Which];
    if(One.Person<0) return One;
    One.Does=uint8(Do); One.Holds=Hold>=0?uint8(Hold):Nothing;
    if(Vehicle>=0) {
        One.Rolls=uint8(Vehicle);
        One.Goes=uint8(Vehicle==int(EGear::Pram)?EDo::Push:Vehicle==int(EGear::Board)?EDo::Skate:EDo::Pedal);
    }
    return One;
}

FCast AIslandPilot::TownCast(const FFolk& F) const
{
    const auto& P=IslandTown::People[F.Person];
    const auto Of=[&](uint8 Do) { const auto& R=IslandTown::Rows[P.Rig][Do]; return FGait{R.First,R.Frames,float(R.Speed*F.Size)}; };
    FCast Who{TEXT(""),Of(F.Rest),Of(F.Goes),Of(uint8(EDo::Jog)),Of(F.Does)};
    if(F.Goes==uint8(EDo::Pedal)) Who.Walk.Speed=P.Rig==2?2.6f:3.5f;
    if(F.Goes==uint8(EDo::Skate)) Who.Walk.Speed=3.1f;
    return Who;
}

FGait AIslandPilot::TownGait(const FFolk& F,uint8 Do) const { const auto& R=IslandTown::Rows[IslandTown::People[F.Person].Rig][Do]; return {R.First,R.Frames,float(R.Speed*F.Size)}; }
FString AIslandPilot::TownMesh(int Person) { return IslandTown::People[Person].Mesh; }
int AIslandPilot::TownCount() { return int(UE_ARRAY_COUNT(IslandTown::People)); }
bool AIslandPilot::TownChild(const FFolk& F) { return F.Person>=0 && IslandTown::People[F.Person].Rig==2; }
bool AIslandPilot::TownWoman(const FFolk& F) { return F.Person>=0 && IslandTown::People[F.Person].Rig==1; }

bool AIslandPilot::TownSits(const FFolk& F) { return F.Burger!=-1?F.bSat:F.Does==uint8(EDo::Sit) || F.Does==uint8(EDo::Sittalk) || F.Does==uint8(EDo::Seatdrive) || F.Does==uint8(EDo::Rug); }

bool AIslandPilot::TownBusy(const FFolk& F) { return F.Does==uint8(EDo::Swing) || F.Does==uint8(EDo::Photo) || F.Does==uint8(EDo::Kite) || OnStage(F) || F.Rolls!=Nothing || F.Round>0.; }
void AIslandPilot::TownBeat(FFolk& F) const
{
    if(F.Does==uint8(EDo::Swing)) F.Frame=Game.time*30.;
    else if(OnStage(F) && F.Clip==3) for(const FArtiest& One:Artiesten.All) if(One.Who>=0 && &Folk[One.Who]==&F && One.Stage==FArtiest::EStage::Plays) F.Frame=(One.What==FArtiest::EWhat::Soaps?One.T:One.T+6.)*30.;      // with the balls, the strings or the hoop
}

// The swing: its axle is 2.05 m high, and it goes with the clip of whoever pushes (72 frames, his hands are out at the thirtieth).
namespace town { double SwingAngle(double Time) { return .50*FMath::Cos((Time*30.-24.)/72.*2.*PI); } }
void AIslandPilot::TownRides(const FFolk& F,FTransform& Place) const
{
    if(F.Mate==FPlekShow::Keeper) {
        // The goalkeeper throws himself to his side: over from his feet, and off the ground for a moment.
        const FQuat Over(FVector(-1.,0.,0.),Game.keeper.tilt);
        Place=FTransform(Over*Place.GetRotation(),Place.GetLocation()+FVector(0.,0.,Game.keeper.hop*100.+16.*FMath::Abs(FMath::Sin(Game.keeper.tilt))),Place.GetScale3D());
        return;
    }
    if(F.Rolls==uint8(EGear::Swingseat)) {
        // Back and up when the angle is above zero.
        const double A=SwingAngle(Game.time), Face=FMath::DegreesToRadians(F.Face), Drop=2.05-IslandTown::Bench*.95;
        const FVector Ahead(FMath::Cos(Face),FMath::Sin(Face),0.);
        const FQuat Tilt(FVector::CrossProduct(FVector::UpVector,Ahead),A);
        const FVector Axle=Place.GetLocation()+FVector(0.,0.,205.), Hang=Tilt.RotateVector(FVector(0.,0.,-205.));
        (void)Drop;
        Place=FTransform(Tilt*Place.GetRotation(),Axle+Hang,Place.GetScale3D());
        return;
    }
    if(F.Rolls==uint8(EGear::Board)) Place.AddToTranslation(FVector(0.,0.,10.));
}

// What is new for all of them, once a picture: he jumped, he whistled, he dances, he sounded the horn.
void AIslandPilot::TownNews(double Dt)
{
    auto& N=News;
    const Pose& P=Game.Player();
    const bool OnFoot=Game.active==Foot && !Game.space.aboard;
    N.Jump+=Dt; N.Whistle+=Dt; N.Horn+=Dt; N.Bravo+=Dt; N.NextWave-=Dt; N.Party=FMath::Max(0.,N.Party-Dt);
    const bool Up=OnFoot && Game.airborne && Game.airTime>0. && Game.airTime<.12;
    if(Up && !N.bUp && P.z-Game.Floor(P.x,P.y,P.z)<1.2) N.Jump=0.;
    N.bUp=OnFoot && Game.airborne;
    if(HornEcho>N.HornWas+.5) N.Horn=0.;
    N.HornWas=HornEcho;
    if(Game.toastTime>N.ToastWas+.5 && (Game.toast==Toast::Star || Game.toast==Toast::AllStars || Game.toast==Toast::Strike || Game.toast==Toast::Goal || Game.toast==Toast::Rescue || Game.toast==Toast::Landed)) N.Bravo=0.;
    N.ToastWas=Game.toastTime;
    N.At={P.x,P.y};
    // He comes over: a plane, a helicopter, a leap from a ramp, the zip line from giraffe to giraffe. From how high that is in the sky for them, 0 to 1.
    N.Over=FMath::Clamp((P.z-FMath::Max(0.,Surface(P.x,P.y))-6.)/6.,0.,1.)*(!OnFoot || Game.airborne || Game.Sliding()?1.:0.);         // (Sliding: on a zip line over the roofs as well)
    // Something silly: his car lies on its roof, or he drops into the water with a splash.
    N.Oops+=Dt;
    const double Tumbles=!OnFoot && FMath::Abs(FMath::FindDeltaAngleRadians(0.,P.bank))>1.3 && P.z-FMath::Max(0.,Surface(P.x,P.y))<4.?1.:0., Wet=OnFoot && Game.Swimming()?1.:0.;
    if((Tumbles>0. && N.OopsWas<=0.) || (Wet>0. && N.WetWas<=0. && Game.airTime>.35)) N.Oops=0.;
    N.OopsWas=Tumbles; N.WetWas=Wet;
    // The ball that comes back.
    if(N.Passes!=Game.mates.passes) {
        N.Passes=Game.mates.passes;
        if(Game.mates.last>=0 && Game.mates.last<int(Game.mates.all.size())) { const auto& M=Game.mates.all[size_t(Game.mates.last)]; const double Far=FMath::Sqrt(FMath::Square(M.x-P.x)+FMath::Square(M.y-P.y)); Sounds.Play(ESound::ball_kick,.55/(1.+FMath::Square(Far/9.)),0.,1.15); if(M.turn%4==0) Sounds.Play(ESound::kids_yay,.3); }
    }
    // The party: Vader Jacob, on the piano that everybody has in his house, with a drum under it. He stops it by walking on.
    if(N.Party>0.) {
        if(!OnFoot || FMath::Abs(P.speed)>1.2) { N.Party=FMath::Min(N.Party,.6); Cast2.Dance=FMath::Min(Cast2.Dance,.3); for(FFolk& F:Folk) F.GuestLeft=0.; }
        static const int8 Tune[]={0,2,4,0, 0,2,4,0, 4,5,7,-9, 4,5,7,-9, 27,29,27,25,4,0, 27,29,27,25,4,0, 0,-5,0,-9, 0,-5,0,-9};       // above 20: half as long, and 20 higher
        N.Beat-=Dt;
        while(N.Beat<=0. && N.Party>.6) {
            const int Key=Tune[N.Note%int(UE_ARRAY_COUNT(Tune))]; const bool Short=Key>20;
            if(Key>-9) { const int Tone=Short?Key-20:Key; Sounds.Play(ESound::piano_note,.62,-.1,FMath::Pow(2.,(Tone+7)/12.)); Sounds.Play(ESound::piano_note,.22,.2,FMath::Pow(2.,(Tone-5)/12.)); }
            if(!Short) Sounds.Play(ESound::pop,N.Note%2?.22:.34,0.,N.Note%2?1.5:.7);
            N.Beat+=Short?.19:.38; N.Note++;
        }
    }
}

// Whoever is near comes running and stands in a ring round him. Not between him and the camera, not on a road, and nobody runs through a wall.
void AIslandPilot::InviteTown()
{
    const Pose& P=Game.Player();
    const FVector2D Him(P.x,P.y);
    struct FCome { int Who; double Far; };
    TArray<FCome> All;
    for(int i=0;i<Folk.Num();i++) {
        const FFolk& F=Folk[i];
        if(F.Person<0 || F.Rolls!=Nothing || F.Mate>=0 || F.Leash>=0 || (F.bDeck && F.Burger<0) || F.bAway || F.bBrolly || TownSits(F) || TownBusy(F) || FMath::Abs(F.Height-P.z)>1.2) continue;      // whoever lives in the town (Burger) comes too
        const double Far=FVector2D::Distance(F.Spot,Him);
        if(Far<44.) All.Add({i,Far});
    }
    All.Sort([](const FCome& A,const FCome& B) { return A.Far<B.Far; });
    constexpr int Places=14;
    bool Taken[Places]={};
    int Came=0;
    for(const FCome& One:All) {
        if(Came>=11) break;
        FFolk& F=Folk[One.Who];
        const double Own=FMath::Atan2(F.Spot.Y-Him.Y,F.Spot.X-Him.X);
        int Best=-1; double Least=1.e9;
        for(int k=0;k<Places;k++) {
            const double A=ViewYaw+PI+(k+.5)*2.*PI/Places;             // the first and the last are right in front of the lens
            if(Taken[k] || k<2 || k>=Places-2) continue;
            const double Turn=FMath::Abs(FMath::FindDeltaAngleRadians(Own,A));
            if(Turn<Least) { Least=Turn; Best=k; }
        }
        if(Best<0) break;
        const double A=ViewYaw+PI+(Best+.5)*2.*PI/Places, R=3.1+(Best%2)*1.1;
        const FVector2D To=Him+FVector2D(FMath::Cos(A),FMath::Sin(A))*R, Way=To-F.Spot;
        const double Long=Way.Size();
        bool Free=true;
        for(double K=0.;Free && K<=Long;K+=.8) {
            const FVector2D At=F.Spot+Way*(Long>0.?K/Long:0.);
            Free=!Game.Obstructed(At.X,At.Y,P.z+.5,.28,1.) && !(GroundAt(At.X,At.Y)&4) && FMath::Abs(Surface(At.X,At.Y)-P.z)<1.;
        }
        if(!Free) continue;
        Taken[Best]=true; F.Guest=To; F.GuestLeft=17.5; F.Calm=0.; Came++;
    }
}

void AIslandPilot::TownCall()
{
    News.Whistle=0.;
    if(Game.active!=Foot || News.Party>0. || Game.airborne || Game.Swimming() || Lore.WordsTime>0.) return;
    int Near=0;
    for(const FFolk& F:Folk) if(F.Person>=0 && !F.bAway && !F.bBrolly && F.Rolls==Nothing && !TownSits(F) && FMath::Abs(F.Height-Game.Player().z)<2. && FVector2D::DistSquared(F.Spot,News.At)<26.*26.) Near++;
    if(Near<4) return;
    InviteTown();
    News.Party=17.; News.Beat=.5; News.Note=0;
    Cast2.Dance=17.; Lore.Confetti=FMath::Max(Lore.Confetti,1.4);
    Sounds.Play(ESound::kids_yay,.45); Sounds.Play(ESound::drum_fill,.4);
}

// One who plays football with him: IslandMate.cpp says where he is and what he does.
bool AIslandPilot::TownPlays(FFolk& F,uint8& Clip,double& Rate) const
{
    if(F.Mate==FPlekShow::Keeper) {
        const auto& K=Game.keeper;
        F.Spot={K.x,K.y}; F.Height=K.z; F.Face=FMath::RadiansToDegrees(K.yaw);
        switch(K.doing) {
        case Keeper::Doing::Jog: case Keeper::Doing::Aside: Clip=2; Rate=FMath::Clamp(K.speed/FMath::Max(.4,double(TownGait(F,uint8(EDo::Jog)).Speed)),.6,2.4); break;
        case Keeper::Doing::Dive: case Keeper::Doing::Lie: case Keeper::Doing::Cheer: Clip=8+uint8(EDo::Cheer); break;
        case Keeper::Doing::Clap: Clip=8+uint8(EDo::Clap); break;
        default: Clip=0; break;
        }
        return true;
    }
    if(F.Mate>=int(Game.mates.all.size())) return false;
    const auto& M=Game.mates.all[size_t(F.Mate)];
    F.Spot={M.x,M.y}; F.Height=M.z; F.Face=FMath::RadiansToDegrees(M.yaw);
    switch(M.doing) {
    case Mates::Doing::Run: { Clip=M.speed<1.7?1:2; const double Own=TownGait(F,uint8(Clip==1?EDo::Walk:EDo::Jog)).Speed; Rate=FMath::Clamp(M.speed/FMath::Max(.4,Own),.5,2.2); break; }
    case Mates::Doing::Kick: Clip=8+uint8(EDo::Kick); break;
    case Mates::Doing::Cheer: Clip=8+uint8(EDo::Cheer); break;
    case Mates::Doing::Wave: Clip=8+uint8(EDo::Wave); break;
    default: Clip=0; break;
    }
    return true;
}

// How he stands there, for whoever stands for a while: from one leg to the other, the hands on his hips and off again; children do not hop all
// day long. Two who talk take turns: one tells, the other listens and nods. Gives the clip; Nods is what comes on top of his head.
uint8 AIslandPilot::TownMood(const FFolk& F,uint8 Clip,double& Nods) const
{
    if(TownBusy(F)) return Clip;
    const EDo Does=EDo(F.Does);
    const auto As=[&](EDo What)->uint8 { return uint8(What)==F.Rest?uint8(0):Clip==3 && What==Does?uint8(3):uint8(8+uint8(What)); };
    const uint32 Own=uint32(F.Luck*1.e6)+1u;
    // One way of standing after the other, each of them for eight to sixteen seconds.
    const double Slowly=Game.time/(8.+8.*FMath::Frac(F.Luck*5.7))+F.Luck*37.;
    const auto Stands=[&](double At)->EDo {
        const uint32 X=Stir(Own+uint32(int64(FMath::FloorToDouble(At)))*2654435761U)%100u;
        return X<42u?EDo(F.Rest):X<62u?EDo::Idle:X<84u?EDo::Stand:EDo::Hips;
    };
    if(F.bBrolly) return Clip;
    if(Clip==0) return F.Holds==Nothing?As(Stands(Slowly)):Clip;
    if(Does==EDo::Talk) {
        // Of a pair both have the same spot between them: that is how they agree on whose turn it is.
        const double Turn=FMath::DegreesToRadians(F.Heading);
        const int Mx=FMath::RoundToInt((F.Home.X+FMath::Cos(Turn)*.62)*3.), My=FMath::RoundToInt((F.Home.Y+FMath::Sin(Turn)*.62)*3.);
        const uint32 Key=Stir(uint32(Mx)*73856093U^uint32(My)*19349663U);
        const double Beat=Game.time/(3.4+.03*double(Key%100u))+double(Key%977u), In=FMath::Frac(Beat);
        const uint32 Side=FMath::Fmod(F.Heading+7200.01,360.)<180.?0u:1u;
        if((Stir(Key+uint32(int64(FMath::FloorToDouble(Beat))))&1u)==Side) return Clip;
        if(In>.30 && In<.62) Nods=-.15*FMath::Square(FMath::Sin(2.*PI*(In-.30)/.32));               // yes, yes
        return As(F.Holds==Nothing?Stands(Beat*.34+F.Luck*37.):EDo(F.Rest));
    }
    if(Does==EDo::Hop || Does==EDo::Clap || Does==EDo::Cheer || Does==EDo::Point || Does==EDo::Hips) {
        const double Beat=Game.time/(3.6+2.8*FMath::Frac(F.Luck*8.9))+F.Luck*53.;
        const uint32 X=Stir(Own*7u+uint32(int64(FMath::FloorToDouble(Beat)))*2654435761U)%100u, Share=IslandTown::People[F.Person].Role==ERole::Fan?68u:Does==EDo::Hop?30u:45u;
        return X<Share?Clip:As(Stands(Slowly));
    }
    return Clip;                                          // on the telephone, or with an ice cream
}

// His own answer to it. True when he does something for the moment: then Do is what.
bool AIslandPilot::TownAnswers(FFolk& F,double Dt,double Dist,bool bFree,uint8& Do)
{
    const auto& N=News;
    const bool Child=IslandTown::People[F.Person].Rig==2, bRug=F.Does==uint8(EDo::Rug), Sits=TownSits(F) && !(bRug && (F.SayLeft>0. || N.Over>.5 || N.Bravo<3.5 || N.Oops<3.5 || N.Party>1.));      // from a rug they jump up, but not for every hello
    const bool Rolls=F.Rolls!=Nothing || F.Round>0. || ((OnStage(F) || F.Does==uint8(EDo::Kite)) && F.bAct);      // (whoever has five balls in the air has no hand left)
    F.SayLeft=FMath::Max(0.,F.SayLeft-Dt); F.Greeted+=Dt;
    const auto Start=[&](EDo What,double Long,bool bFace=true) { F.Say=uint8(What); F.SayLeft=Long; F.bFaces=bFace; };
    const double Late=.1+.45*F.Luck;                       // nobody is quite as quick as the next one
    const bool Riding=Game.active!=Foot;
    if(Dt>0. && !Sits && !Rolls && F.RunLeft<=0.) {
        // The children jump when he jumps.
        if((Child || F.Luck>.86) && Dist<13. && N.Jump>=Late && N.Jump-Dt<Late) { Start(EDo::Hop,1.2); }
        else if(N.Party>0. && Dist<17. && F.SayLeft<=.1 && N.Party>1.) Start(EDo::Dance,FMath::Min(N.Party,4.),false);
        else if(Dist<30. && N.Whistle>=Late && N.Whistle-Dt<Late && F.SayLeft<=0.) { if(F.Luck<.45 && Dist<16.) Start(EDo::Wave,2.6); else F.Calm=FMath::Max(F.Calm,2.2); }
        else if(Dist<(Game.rail.aboard>=0?80.:26.) && N.Horn>=Late && N.Horn-Dt<Late && F.SayLeft<=0. && F.Luck<.8) { Start(Child?EDo::Cheer:EDo::Wave,2.6); F.Greeted=0.; }
        else if(Dist<34. && N.Bravo>=Late && N.Bravo-Dt<Late && F.SayLeft<=0.) Start(F.Luck<.5?EDo::Cheer:EDo::Clap,2.8);
        else if(const int Groet=F.SayLeft<=0.?DierGroet(F,Dist,Child):0) { Start(Groet==1?EDo::Cheer:Groet==2?EDo::Photo:Groet==3?EDo::Hop:EDo::Wave,Groet==2?3.4:2.6); F.Greeted=0.; }      // he comes by on a dinosaur!
        else if(Dist<30. && N.Oops>=Late+.5 && N.Oops-Dt<Late+.5 && F.SayLeft<=0.) Start(F.Luck<.4?EDo::Clap:F.Luck<.75 || Child?EDo::Cheer:EDo::Point,2.4);
        // There he goes, over their heads: they stop, point at him, wave and jump.
        else if(N.Over>.5 && F.SayLeft<=0. && F.Greeted>14. && Dist<45.+50.*FMath::Frac(F.Luck*3.3) && FMath::Frac(F.Luck*17.)<(Child?.85:.5)) { Start(Child?(F.Luck<.5?EDo::Cheer:EDo::Wave):F.Luck<.45?EDo::Point:EDo::Wave,2.4+1.4*F.Luck); F.Greeted=0.; }
        // Whoever he comes by says hello with a hand, one after the other.
        else if(F.SayLeft<=0. && F.Greeted>28. && Dist<(Riding?16.:8.5) && Dist>1.4 && News.NextWave<=0. && F.Luck<.66 && FMath::Abs(Game.Player().speed)<16.) {
            const FVector2D To=(F.Spot-N.At)/FMath::Max(.1,Dist);
            if((To.X*FMath::Cos(ViewYaw)+To.Y*FMath::Sin(ViewYaw))>.35) { Start(EDo::Wave,2.5); F.Greeted=0.; News.NextWave=.55+.5*F.Luck; }
        }
    }
    // The rocket goes up, and everybody on all the islands sees it.
    const bool Rocket=RaketRises(F.Luck*4.) && !Rolls && F.RunLeft<=0.; const FVector2D ToPad(RocketX-F.Spot.X,RocketY-F.Spot.Y);
    if(Rocket && Dt>0. && !Sits && F.SayLeft<=0. && F.Greeted>3. && FMath::Abs(FMath::FindDeltaAngleDegrees(F.Face,FMath::RadiansToDegrees(FMath::Atan2(ToPad.Y,ToPad.X))))<40.) {
        const double Pick=FMath::Frac(F.Luck*17.3+FMath::FloorToDouble(Game.space.clock/5.)*.37); F.Greeted=0.;
        if(Child && Pick<.55) Start(EDo::Hop,1.2,false); else if(Pick<.34) Start(EDo::Point,3.4,false); else if(Pick<.52) Start(EDo::Photo,5.,false); else if(Pick<.66) Start(EDo::Wave,2.6,false); else if(Pick<.76) Start(EDo::Cheer,2.4,false);
    }
    // A picture stands on the clouds (the great lamps, IslandSchijnShow.cpp): who is under it looks up, points, takes a photograph.
    FVector Drawn=FVector::ZeroVector; const bool Picture=!Rocket && !Rolls && F.RunLeft<=0. && WerfShow.Lampen.Shows(FVector2D(F.Spot),Drawn) && FMath::Frac(Game.time*.045+F.Luck*5.)<.62; const FVector2D ToIt(Drawn.X-F.Spot.X,Drawn.Y-F.Spot.Y);
    if(Picture && Dt>0. && !Sits && F.SayLeft<=0. && F.Greeted>7. && FMath::Abs(FMath::FindDeltaAngleDegrees(F.Face,FMath::RadiansToDegrees(FMath::Atan2(ToIt.Y,ToIt.X))))<50.) {
        const double Pick=FMath::Frac(F.Luck*23.1+FMath::FloorToDouble(Game.time/7.)*.41); F.Greeted=0.;
        if(Child && Pick<.4) Start(EDo::Hop,1.2,false); else if(Pick<.3) Start(EDo::Point,3.2,false); else if(Pick<.45) Start(EDo::Photo,5.,false); else if(Pick<.55) Start(EDo::Cheer,2.4,false);
    }
    // Where the head goes: to him when he is near, and otherwise now and then somewhere else.
    double Want=0., Lift=0.;
    const double Eye=F.Height+(bRug?(Child?.62:.86):Child?1.12:1.55)*F.Size, His=Game.Player().z+1.15;
    if(Dist<(Riding?26.:15.) && Dist>.4 && N.Over<=0.) {
        Want=FMath::FindDeltaAngleDegrees(F.Face,FMath::RadiansToDegrees(FMath::Atan2(N.At.Y-F.Spot.Y,N.At.X-F.Spot.X)));
        if(FMath::Abs(Want)>110.) Want=0.; else Lift=FMath::Atan2(His-Eye,Dist);
        Want=FMath::Clamp(Want,-68.,68.);
        // Not for ever: he looks away, and back again.
        if(FMath::Frac(Game.time/(6.+5.*F.Luck)+F.Luck)<.30) Want*=.1;
    } else if(N.Over>0. && Dist<130.) {
        // Every head goes up and follows him.
        Want=FMath::FindDeltaAngleDegrees(F.Face,FMath::RadiansToDegrees(FMath::Atan2(N.At.Y-F.Spot.Y,N.At.X-F.Spot.X)));
        if(FMath::Abs(Want)>125.) Want=0.; else Lift=FMath::Atan2(His-Eye,FMath::Max(3.,Dist))*N.Over;
        Want=FMath::Clamp(Want,-72.,72.);
    } else if(const double Beat=Game.time/(3.4+3.*F.Luck)+F.Luck*9.;FMath::Frac(Beat*.5)<.5) Want=70.*(FMath::Frac(FMath::Sin(FMath::FloorToDouble(Beat*.5)*12.9898+F.Luck*78.)*43758.5453)-.5);
    if(Rocket) { Want=FMath::Clamp(FMath::FindDeltaAngleDegrees(F.Face,FMath::RadiansToDegrees(FMath::Atan2(ToPad.Y,ToPad.X))),-68.,68.); Lift=FMath::Atan2(Game.space.height+60.-Eye,ToPad.Size())*1.6; }
    else if(Picture) { Want=FMath::Clamp(FMath::FindDeltaAngleDegrees(F.Face,FMath::RadiansToDegrees(FMath::Atan2(ToIt.Y,ToIt.X))),-68.,68.); Lift=FMath::Atan2(Drawn.Z-Eye,ToIt.Size()); }
    if(F.Clip>=3 && F.bAct && F.Does==uint8(EDo::Talk) && F.Reach<=0. && Dist>4.5) Want*=.18;                     // two who talk look at each other
    if(F.SayLeft>0. && F.Say==uint8(EDo::Dance)) Want*=.4;
    if(F.Does==uint8(EDo::Juggle) && F.bAct) Want*=.15;                                                             // his eyes are on the balls
    if(F.RunLeft>0. || F.Does==uint8(EDo::Photo) || F.Does==uint8(EDo::Phone)) Want*=F.RunLeft>0.?0.:.35;
    const double Slow=1.-FMath::Exp(-Dt*4.5);
    F.Look+=(FMath::DegreesToRadians(Want)-F.Look)*Slow; F.Nod+=(FMath::Clamp(Lift,-.42,N.Over>0.?.85:Game.dieren.Rides()?.95:.42)*.8-F.Nod)*Slow;
    // With an umbrella up he has one hand left, and that is for whoever is close by.
    if(F.bBrolly && F.SayLeft>0.) { if(F.Lives==255) return false; F.Say=uint8(EDo::Wave); }
    if(F.SayLeft>0. && (bFree || F.Say!=uint8(EDo::Dance))) { Do=F.Say; return true; }
    return false;
}

// What they hold and push: small meshes on the same bones, or a pram that rolls ahead of its parent.
void AIslandPilot::FurnishTown()
{
    TMap<FString,int> Index;
    const auto Batch=[&](const FString& Path,bool Rigid) {
        const FString Key=Path+(Rigid?TEXT("#"):TEXT(""));
        if(const int* Old=Index.Find(Key)) return *Old;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),*Path); Index.Add(Key,-1); return -1; }
        FHeld One; One.bRigid=Rigid;
        One.Body=NewObject<UInstancedStaticMeshComponent>(this);
        One.Body->SetupAttachment(GetRootComponent());
        One.Body->SetMobility(EComponentMobility::Movable);
        One.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        One.Body->SetStaticMesh(Mesh);
        One.Body->SetHasPerInstancePrevTransforms(true);
        One.Body->SetNumCustomDataFloats(Floats);
        One.Body->SetCullDistances(Rigid?14000:5000,Rigid?16000:6000);
        One.Body->bAffectDistanceFieldLighting=false;
        One.Body->SetAffectDynamicIndirectLighting(false);
        const int At=Carried.Add(MoveTemp(One));
        Index.Add(Key,At);
        return At;
    };
    for(int i=0;i<Folk.Num();i++) {
        const FFolk& F=Folk[i];
        if(F.Person<0) continue;
        if(F.Holds!=Nothing && F.Rolls==Nothing) {
            const int Rig=IslandTown::People[F.Person].Rig;
            for(const auto& H:IslandTown::Holds) if(H.Rig==Rig && uint8(H.What)==F.Holds) { if(const int B=Batch(H.Mesh,false);B>=0) Carried[B].Who.Add(i); break; }
        }
        if(F.Rolls!=Nothing) if(const int B=Batch(IslandTown::Gear[F.Rolls],true);B>=0) Carried[B].Who.Add(i);
        // Whoever lives in a town has an umbrella as well, for when it rains.
        if(F.Burger!=-1 && F.Rolls==Nothing && F.Goes!=uint8(EDo::Jog)) for(const auto& H:IslandTown::Holds) if(H.Rig==IslandTown::People[F.Person].Rig && H.What==EHold::Brolly) if(const int B=Batch(H.Mesh,false);B>=0) { Carried[B].bBrolly=true; Carried[B].Body->SetCullDistances(15000,17000); Carried[B].Who.Add(i); }
        // And something warm on, for when it snows (DressWarm).
        if(F.Rolls!=uint8(EGear::Bike) && F.Rolls!=uint8(EGear::Bikered)) if(const int W=WarmFor(F.Person);W>=0) for(const auto& H:IslandTown::Holds) if(H.Rig==IslandTown::People[F.Person].Rig && int(H.What)==W) if(const int B=Batch(H.Mesh,false);B>=0) { Carried[B].bWarm=true; Carried[B].Body->SetCullDistances(15000,17000); Carried[B].Who.Add(i); }
    }
    // What stands there for good: tables, the ice-cream cart, the swing.
    for(const FStall& S:Stalls) if(const int B=Batch(IslandTown::Gear[S.Gear],true);B>=0) Carried[B].Fixed.Add(S);
    for(FHeld& One:Carried) {
        const int Count=One.Who.Num()+One.Fixed.Num();
        One.Now.Init(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001)),Count);
        One.Rows.SetNumZeroed(Count*Floats);
        for(int n=0;n<Count;n++) {
            float* C=&One.Rows[n*Floats];
            C[0]=n<One.Who.Num()?float(Folk[One.Who[n]].Luck):FMath::Frac(n*.618f); C[1]=1.f; C[2]=C[3]=C[4]=C[5]=-1.f;
            if(n>=One.Who.Num()) { const FStall& S=One.Fixed[n-One.Who.Num()]; One.Now[n]=FTransform(FRotator(0.,S.Heading-90.,0.),S.At*100.); }
        }
        One.Body->AddInstances(One.Now,false,true,false);
        One.Body->SetCustomData(0,Count-1,One.Rows,true);
        // Small things in a hand have no shadow; what stands there for good keeps the one it has; what rolls has one close by.
        if(!One.bRigid) One.Body->SetCastShadow(false);
        else if(!One.Who.Num()) One.Body->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Rigid;
        One.Body->RegisterComponent();
        if(One.bRigid && !One.Fixed.Num()) MakeShade(One.Shade,One.Body,FMath::Min(Count,12));
        One.Before=One.Now;
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TOWN %d things in %d batches"),Index.Num(),Carried.Num());
}

// ---------------------------------------------------------------- warm clothes
// What somebody puts on when the land is white: a knitted hat with a scarf, or the scarf alone for whoever has a hat of his own. Nobody from the land of gold or of Father Christmas: they are dressed for it.
int AIslandPilot::WarmFor(int Person)
{
    static const TArray<int8> All=[] {
        TArray<int8> Out;
        for(const auto& P:IslandTown::People) {
            const FString Name(P.Mesh); const auto Is=[&](std::initializer_list<const TCHAR*> List) { for(const TCHAR* One:List) if(Name.EndsWith(FString(TEXT("_town_"))+One)) return true; return false; };
            Out.Add(Is({TEXT("lotte"),TEXT("sem"),TEXT("emma"),TEXT("daan"),TEXT("mila"),TEXT("zoey"),TEXT("sofie"),TEXT("amira"),TEXT("roos"),TEXT("oma"),TEXT("yara"),TEXT("tom"),TEXT("karim"),TEXT("luuk"),TEXT("jay")})?int8(EHold::Wol)
                :Is({TEXT("eva"),TEXT("opa"),TEXT("post"),TEXT("bouw"),TEXT("toer"),TEXT("bakker"),TEXT("boer")})?int8(EHold::Das):int8(-1));
        }
        return Out;
    }();
    return All.IsValidIndex(Person)?All[Person]:-1;
}
void AIslandPilot::HideHair(UInstancedStaticMeshComponent* Body,bool bHide)
{
    if(Body) for(int i=0;i<Body->GetNumMaterials();i++) {
        auto* Skin=::Cast<UMaterialInstanceDynamic>(Body->GetMaterial(i)); if(!Skin) { if(!bHide) continue; Skin=Body->CreateDynamicMaterialInstance(i); }
        if(Skin) Skin->SetScalarParameterValue(TEXT("HideHair"),bHide?1.f:0.f);
    }
}
// One sort of person after another (the hair under a hat belongs to the whole batch), and not while one of them stands before his nose. Only when the land turns white at one stroke do they all at once.
void AIslandPilot::DressWarm(double Dt)
{
    if((Warm.Next-=Dt)>0.) return;
    Warm.Next=.2;
    if(!Carried.ContainsByPredicate([](const FHeld& One) { return One.bWarm; })) return;       // no hats to put on: then the hair stays as it is
    const FVector Eye=Camera->GetComponentLocation()*.01, Ahead=Camera->GetForwardVector();
    const double Cold=FMath::Max(Game.weather.white,Snowfield(Eye.X,Eye.Y,FMath::Min(Eye.Z,FMath::Max(0.,Terrain(Eye.X,Eye.Y))+2.)));
    const bool bAll=FMath::Abs(Cold-Warm.Was)>.35; Warm.Was=Cold;          // the first time too
    if(!Warm.Many && Cold<.34) return;
    const int Sorts=int(UE_ARRAY_COUNT(IslandTown::People));
    if(!Warm.On.Num()) {
        Warm.On.SetNumZeroed(Sorts); Warm.Waits.SetNumZeroed(Sorts); Warm.Whose.SetNum(Sorts);
        for(const FFolk& F:Folk) if(F.Person>=0 && F.Person<Sorts && Troupes.IsValidIndex(F.Kind)) Warm.Whose[F.Person].AddUnique(int(F.Kind));
    }
    for(int n=0;n<Sorts;n++) {
        const int k=(Warm.Turn+n)%Sorts, W=WarmFor(k); if(W<0) continue;
        const bool bWant=Cold>(Warm.On[k]?.22:.34); if(bWant==(Warm.On[k]!=0)) continue;
        if(!bAll && (Warm.Waits[k]+=.2f)<14.f) {
            bool bSeen=false;
            for(const FFolk& F:Folk) if(F.Person==k && !F.bAway) { const FVector To=FVector(F.Spot.X,F.Spot.Y,F.Height+1.)-Eye; if(To.SizeSquared()<45.*45. && FVector::DotProduct(To,Ahead)>-.5) { bSeen=true; break; } }
            if(bSeen) continue;
        }
        Warm.On[k]=bWant?1:0; Warm.Waits[k]=0.f; Warm.Many+=bWant?1:-1;
        if(W==int(EHold::Wol)) for(const int T:Warm.Whose[k]) HideHair(Troupes[T].Body,bWant);
        if(!bAll) { Warm.Turn=k+1; break; }
    }
}

void AIslandPilot::CarryTown(double Dt)
{
    const FVector View=Camera->GetComponentLocation();
    DressWarm(Dt);
    for(FHeld& One:Carried) {
        if(!One.Who.Num() && !One.bSwings) continue;
        if(One.bBrolly) { if(Burg.Brollies<=0 && !One.Body->IsVisible()) continue; if(One.Body->IsVisible()!=(Burg.Brollies>0)) One.Body->SetVisibility(Burg.Brollies>0); }
        if(One.bWarm) { if(!Warm.Many && !One.Body->IsVisible()) continue; if(One.Body->IsVisible()!=(Warm.Many>0)) One.Body->SetVisibility(Warm.Many>0); if(!Warm.Many) continue; }
        TArray<FIntPoint,TInlineAllocator<24>> Moved;
        for(int n=0;n<One.Who.Num();n++) {
            const FFolk& F=Folk[One.Who[n]];
            const FTroupe& T=Troupes[F.Kind];
            if(!T.Now.IsValidIndex(F.Slot)) continue;
            const FTransform& He=T.Now[F.Slot];
            if(FVector::DistSquared(He.GetLocation(),View)>FMath::Square(One.bRigid || One.bBrolly || One.bWarm?17000.:6500.)) continue;
            if(Moved.Num() && n-Moved.Last().Y<=6) Moved.Last().Y=n; else Moved.Add({n,n});
            float* C=&One.Rows[n*Floats];
            if(One.bRigid) {
                const bool Pram=F.Rolls==uint8(EGear::Pram);
                if(F.Rolls==uint8(EGear::Swingseat)) {
                    One.Now[n]=He; One.Now[n].SetTranslation(He.TransformPositionNoScale(FVector(0.,0.,205.))); One.Now[n].SetScale3D(FVector(1.));
                    if(One.Before[n].GetScale3D().X<.5) One.Before[n]=One.Now[n];
                    continue;
                }
                const double Face=FMath::DegreesToRadians(F.Face), Ahead=Pram?33.:0.;
                One.Now[n]=He;
                One.Now[n].AddToTranslation(FVector(FMath::Cos(Face)*Ahead,FMath::Sin(Face)*Ahead,0.));
                if(One.Now[n].GetScale3D().X>.5) One.Now[n].SetScale3D(FVector(1.));
            } else {
                // The telephone goes with his bones, and is gone while he waves with that hand.
                One.Now[n]=He;
                if(One.bWarm?!WarmNow(F.Person):One.bBrolly?!F.bBrolly:(F.SayLeft>0. && F.Say!=uint8(EDo::Hop)) || !F.bHandFull || F.bBrolly) One.Now[n].SetScale3D(FVector(.001));
                FMemory::Memcpy(C,&T.Rows[F.Slot*Floats],Floats*sizeof(float));
            }
            if(FVector::DistSquared(One.Before[n].GetLocation(),One.Now[n].GetLocation())>90000. || One.Before[n].GetScale3D().X<.5) One.Before[n]=One.Now[n];
        }
        if(!Moved.Num()) continue;
        DropShade(One.Shade,One.Now,One.Rows,One.Who.Num());
        for(const FIntPoint& Part:Moved) {
            const int Long=Part.Y-Part.X+1;
            const TArray<FTransform> To(One.Now.GetData()+Part.X,Long), From(One.Before.GetData()+Part.X,Long);
            One.Body->BatchUpdateInstancesTransforms(Part.X,To,From,true,false,false);
            One.Body->SetCustomData(Part.X,Part.Y,TConstArrayView<float>(One.Rows.GetData()+Part.X*Floats,Long*Floats),false);       // "dirty" makes the row anew every picture, and a pram or a bicycle, which has no bones, then counts as standing still: a smear
            FMemory::Memcpy(One.Before.GetData()+Part.X,To.GetData(),Long*sizeof(FTransform));
        }
    }
}
