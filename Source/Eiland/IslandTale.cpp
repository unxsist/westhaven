// The story as he sees and hears it. What happens is decided in IslandStory, IslandRace and
// IslandAtlas; here the words are spoken, the things stand in the world, the arrows run over
// the road to wherever he is wanted, and the race gets its lamps and its cars.
#include "IslandGame.h"
#include "IslandTaal.h"
#include "IslandSpelSport.h"
#include "IslandWay.h"
#include "Async/Async.h"
#include "Components/SpotLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace island;

namespace
{
void Show(USceneComponent* Obj,bool Visible) { if(Obj && Obj->IsVisible()!=Visible) Obj->SetVisibility(Visible,true); }
void Set(USceneComponent* Obj,const FVector& Metres,const FRotator& Turn,const FVector& Size)
{
    Obj->SetRelativeLocationAndRotation(Metres*100.,Turn);
    Obj->SetRelativeScale3D(Size);
}
FString Text(const char* Words) { return FString(UTF8_TO_TCHAR(Words)); }
double Flat(double X,double Y) { return FMath::Sqrt(X*X+Y*Y); }
// The recordings are called after the quest and the goal; friends by their own name.
FName VoiceKey(const std::string& Key)
{
    return FName(*FString(UTF8_TO_TCHAR(Key.c_str())).ToLower().Replace(TEXT(" "),TEXT("_")));
}

// The ribbon of arrows between two frames: where it lies, and what the graphics card has of it.
struct FWayTrail
{
    TWeakObjectPtr<UProceduralMeshComponent> Owner;
    WayRibbon Ribbon;
    TArray<FVector> Pts,SentPts;
    TArray<FVector2D> UV,SentUV;
    TArray<FLinearColor> Tone,SentTone;
    bool bLaid=false;
    double Duck=0.;                  // how far the big arrow hangs lower, under a ceiling
    double Sign=0.,Twist=0.;         // how much of the big arrow is there, and what is left of its turn to another aim
    bool bStraight=false;            // it points straight at the goal: there is no way on the ground to follow
    FVector Was=FVector::ZeroVector; // where he was: after a jump over the map everything begins anew

    // `Scale` is how many metres of pattern go into a metre of way, `Strength` how clear all of it is.
    void Send(double Scale,double Strength)
    {
        constexpr int All=WayRibbon::Rows*3;
        const auto& Lines=Ribbon.rows;
        const int Used=FMath::Min(int(Lines.size()),WayRibbon::Rows);
        Pts.Reset(All); UV.Reset(All); Tone.Reset(All);
        // The card keeps half precision of these: whole patterns are left out, and what is near him lies near zero.
        const double Base=Used?FMath::FloorToDouble(Lines[0].along*Scale/44.)*44.+88.:0.;
        bool bSeen=false;
        for(int i=0;i<WayRibbon::Rows;i++) {
            // What is not used lies folded up on the last line.
            const WayRibbon::Row Line=Used?Lines[FMath::Min(i,Used-1)]:WayRibbon::Row();
            const float Clear=i<Used?float(Line.alpha*Strength):0.f;
            bSeen|=Clear>.004f;
            const FVector Side(Line.sideX*Line.half,Line.sideY*Line.half,0.);
            Pts.Add((FVector(Line.x,Line.y,Line.left)-Side)*100.);
            Pts.Add(FVector(Line.x,Line.y,Line.z)*100.);
            Pts.Add((FVector(Line.x,Line.y,Line.right)+Side)*100.);
            for(int k=-1;k<=1;k++) { UV.Add(FVector2D(double(k),Line.along*Scale-Base)); Tone.Add(FLinearColor(1.f,1.f,1.f,Clear)); }
        }
        // Nothing to see, and there was nothing to see: let it lie. The same when nothing moved.
        if((!bSeen && !bLaid) || (Pts==SentPts && UV==SentUV && Tone==SentTone)) return;
        bLaid=bSeen;
        Owner->UpdateMeshSection_LinearColor(0,Pts,TArray<FVector>(),UV,Tone,TArray<FProcMeshTangent>(),false);
        Swap(Pts,SentPts); Swap(UV,SentUV); Swap(Tone,SentTone);
    }
};
// Kept as long as the game runs: there is one ribbon, and it remembers where its arrows lie.
FWayTrail& Ribbons() { static FWayTrail& One=*new FWayTrail; return One; }

// To an island there is no way over land. The arrows then lead him to a boat first, one that gets him there.
struct FFerry
{
    FVector Goal=FVector(1.e9), Was=FVector::ZeroVector;
    TArray<int> Boats;               // still to be looked at, the nearest last
    Kind Craft=Kind::Walk;
    int Boat=0, Stage=0;
    Waypoint Ashore{};
    double Gap=0.;
    std::shared_ptr<island::Atlas::Sketch> Draft;       // a long search goes on in the next frame, from the same two places
    Pose Start, Berth;

    // The way from one place to another, in steps of about two thousandths of a second. True when it is known.
    bool Finds(const Game& G,const island::Atlas& Map,const Pose& From,const Waypoint& To,Kind How,double Within,Route& Way)
    {
        const bool Begun=bool(Draft);
        if(!Begun) Draft=island::Atlas::Blank();
        island::Atlas::Allow(*Draft,3000,Begun);
        Way=Map.Find(From,To.x,To.y,To.z,How,&G,Within,Draft.get());
        if(!Way.pending) Draft.reset();
        return !Way.pending;
    }
    // True when he has to go to the boat.
    bool Takes(const Game& G,const island::Atlas& Map,const Guide& Scout,const FVector& At)
    {
        const Pose& P=G.Player();
        const Kind Now=G.KindOf(G.active);
        const bool OnLand=(Now==Kind::Walk || Now==Kind::Car) && !G.Aloft() && !G.skydive && !G.chute && !G.Hauled() && G.riding<0;
        const FVector Me(P.x,P.y,P.z);
        if(!OnLand || FVector::Dist2D(At,Goal)>60. || FVector::Dist2D(Me,Was)>60. || (Now!=Craft && Boat==0)) *this=FFerry();
        Was=Me; Craft=Now;
        if(!OnLand) return false;
        if(Boat>0) return true;
        if(Goal.X>1.e8) {
            if(!Scout.Knows(At.X,At.Y,Now)) return false;
            Goal=At; Gap=Scout.route.Valid()?Scout.route.gap:FVector::Dist2D(At,Me);
            if((Scout.route.Valid() && Scout.route.possible) || Gap<300.) return false;
            for(int i=1;i<VehicleCount;i++) if(G.present[i] && G.KindOf(Vehicle(i))==Kind::Boat) Boats.Add(i);
            const auto Far=[&](int i) { return Flat(G.fleet[i].x-P.x,G.fleet[i].y-P.y); };
            Boats.Sort([&](int A,int B) { return Far(A)>Far(B); });
            return false;
        }
        if(Boats.IsEmpty()) return false;
        if(!Draft) { Start=P; Berth=G.fleet[Boats.Last()]; }
        const Waypoint There{Goal.X,Goal.Y,Goal.Z};
        Route Way;
        bool Good=false;
        if(Stage==0) {
            if(!Finds(G,Map,Berth,There,Kind::Boat,14.,Way)) return false;
            Good=Way.Valid() && (Way.possible || Way.gap<.6*Gap);
            Stage=Way.possible?2:1;
            if(Good) Ashore=Way.line.back();
        } else if(Stage==1) {
            // From where he lands he has to be able to walk on.
            Pose Landed; Landed.x=Ashore.x; Landed.y=Ashore.y; Landed.z=-1.;
            if(!Finds(G,Map,Landed,There,Kind::Walk,14.,Way)) return false;
            Good=Way.possible; Stage=2;
        } else {
            if(!Finds(G,Map,Start,{Berth.x,Berth.y,Berth.z},Kind::Walk,4.,Way)) return false;
            Good=Way.possible;
            if(Good) { Boat=Boats.Last(); return true; }
        }
        if(!Good) { Boats.Pop(); Stage=0; }
        return false;
    }
};
FFerry& Ferries() { static FFerry& One=*new FFerry; return One; }
}

void AIslandPilot::BeginTale()
{
    if(!Atlas) Atlas=MakeUnique<island::Atlas>();      // the walls of small things needed the roads already (IslandSolids.inl)
    Game.stuurhand.Learn(*Atlas);                      // the light hand on the wheel knows the same roads (IslandHulp.h)
    bStory=!bTest;
    PaintChart();
}

// ---------------------------------------------------------------- what is said and shown
void AIslandPilot::SpeakUp(Who Person,const FString& Words,const FString& Key)
{
    Lore.Speaker=Person; Lore.Words=Words; Lore.Line=FName(*Key);
    Lore.WordsLife=Lore.WordsTime=FMath::Max(2.6,Words.Len()*.06+.8);
    if(Voice.Has(Lore.Line)) Voice.Say(Lore.Line,0.,30.);
    if(Person!=Who::None) {
        const Friend& F=FriendOf(Person);
        Lore.TalkAt=FVector(F.x,F.y,Surface(F.x,F.y));
    }
}

void AIslandPilot::Banner(int Sort,const FString& Title,const FString& Under,int Value,double Life)
{
    FTale::FBanner New;
    New.Kind=Sort; New.Title=Title; New.Under=Under; New.Value=Value; New.Life=Life;
    // A place he found can wait for nothing, so it makes way for the big moments.
    if(Sort==3) for(int i=Lore.Banners.Num()-1;i>=0;i--) if(Lore.Banners[i].Kind==3) Lore.Banners.RemoveAt(i);
    Lore.Banners.Add(New);
}

// He just wants to play: no goals, no arrows, nobody who asks him something. The story keeps its place, also in the save.
void AIslandPilot::PullStory()
{
    const bool bRest=!Saga.resting;
    if(bRest) {
        // A race that belongs to the story stops with it. One that he began himself goes on.
        if(const Goal* Task=Saga.Now(); Task && Task->what==Do::Race && Contest.Active()) Contest.Quit(Game);
        Voice.Moot(SpeechTopic::Tale);
        Lore.WordsTime=0.;
    }
    Saga.Rest(bRest,Game);
    Lore.CardAge=0.; Lore.Dwell=0.;
    Banner(5,bRest?TEXT("VRIJ SPELEN!"):TEXT("HET VERHAAL GAAT DOOR!"),bRest?TEXT("Het verhaal wacht op jou"):TEXT("Volg de pijlen"),bRest?0:1,3.);
    Sounds.Play(bRest?ESound::chime_star:ESound::chime_win,.5);
    ButtonAge=0.;
    Lore.SaveAge=99.;                 // at once, not in a while
    SaveProgress();
}

// Snow and Christmas on or off, the same as the bell in the winter village.
void AIslandPilot::PullWinter()
{
    Game.kerst.Pull(Game);
    const bool bOn=Game.kerst.Dressed();
    Banner(6,bOn?TEXT("HET SNEEUWT!"):TEXT("SNEEUW WEG!"),bOn?TEXT("Kerst is aan"):TEXT("Kerst is uit"),bOn?1:0,3.);
    Sounds.Play(bOn?ESound::magic_sparkle:ESound::chime_star,.6);
    ButtonAge=0.;
    SaveProgress();
}

void AIslandPilot::ReadNews()
{
    using News=Saga::News;
    std::vector<News> Fresh;
    Fresh.swap(Saga.news);
    const FVector Me(Game.Player().x,Game.Player().y,Game.Player().z+1.);
    for(const News& N:Fresh) {
        switch(N.type) {
        case News::Say:
            if(N.text.empty()) {      // a greeting in passing, something else every time
                if(N.who==Who::Flip) { Sounds.Play(ESound::dolphin,.7); break; }
                static const TCHAR* Hello[7][3]={
        {TEXT("Dag kanjer! Hoor je de meeuwen? Dat wordt mooi weer."),TEXT("Kijk eens over zee. Wat een uitzicht, hè?"),TEXT("Daar ben je weer! Altijd leuk om jou te zien.")},
        {TEXT("Hoi! Zin in een rondje op de baan?"),TEXT("Ik heb de banden net verwisseld. Hij is sneller dan ooit!"),TEXT("Weet je wat het geheim is? Op tijd remmen, en dan vol gas!")},
        {TEXT("Hallo piloot! Wat een prachtig vliegweer, hè?"),TEXT("Vanuit de lucht lijkt het hele eiland wel speelgoed!"),TEXT("Alle vliegtuigen staan klaar. Kies er maar eentje uit!")},
        {TEXT("Hoi! Wist je dat we vandaag al drie katten uit de boom hebben gehaald?"),TEXT("De brandweerauto is net gewassen. Hij glimt helemaal!"),TEXT("Goed dat je er bent. Samen zijn we het sterkst!")},
        {TEXT("O, hallo! Heb jij mijn bril gezien? O nee, die heb ik op!"),TEXT("Drie plus vier is... raket! Nee, wacht even."),TEXT("Wist je dat de maan heel ver weg is? Wel tien keer om de hele wereld!")},
        {TEXT("Hee! Wie het eerst bij de boom is! Grapje."),TEXT("Ik heb vannacht gedroomd dat ik kon vliegen. Echt waar!"),TEXT("Doen we nog een wedstrijdje? Deze keer win ik!")},
        {TEXT("Hoi! Het water is heerlijk vandaag."),TEXT("Vanochtend zag ik een zeeschildpad, zo groot als een tafel!"),TEXT("Vergeet je duikbril niet! Er is zoveel te zien daar beneden.")}};
                static int Turns[7]={0,1,2,0,1,2,0};
                const int Who1=FMath::Clamp(int(N.who)-1,0,6), Turn=Turns[Who1]++%3;
                SpeakUp(N.who,Hello[Who1][Turn],FString::Printf(TEXT("%s_%d"),*VoiceKey(N.key).ToString(),Turn+1));
            } else SpeakUp(N.who,Text(N.text.c_str()),VoiceKey(N.key).ToString());
            break;
        case News::NewGoal:
            Lore.CardAge=0.; Lore.GotAge=99.; Lore.bPin=false;
            Sounds.Play(ESound::ding,.5);
            break;
        case News::Got: {
            Lore.GotAge=0.;
            Sounds.Play(ESound::chime_star,.75,0.,1.+.07*FMath::Min(8,N.value));
            if(const Goal* Now=Saga.Now(); Now && Now->what==Do::Gather) Sounds.Play(Saga.quest==StoryQuests+6 || Game.Under()>1.?ESound::chest_open:ESound::coin_get,.7);
            const Waypoint Spot=Saga.Now()?Saga.Place(N.value):Waypoint{Me.X,Me.Y,Me.Z};
            const FVector At(Spot.x,Spot.y,FMath::Max(Spot.z,Me.Z-2.)+1.);
            for(int i=0;i<34;i++) {
                const FVector Way=Effects.Random.VRand();
                Effects.Emit(At,Way*Effects.Random.FRandRange(2.f,7.f)+FVector(0.,0.,2.),FLinearColor(1.f,.78f,.16f,.95f),EIslandMask::Core,Effects.Random.FRandRange(.5f,1.1f),Effects.Random.FRandRange(.05f,.16f),.02,5.);
            }
            break;
        }
        case News::QuestDone:
            Banner(0,Text(N.text.c_str()),N.value<StoryQuests?Text(ChapterName(Quests()[N.value].chapter)):FString(TEXT("Klusje gedaan")),N.value,4.4);
            Sounds.Play(ESound::fanfare_hero,.7); Sounds.Play(ESound::kids_yay,.45);
            Lore.Confetti=1.6; ChimeAge=0.; Lore.Cheered++;
            if(N.value==14) Heavens.NextShell=Game.time;
            break;
        case News::Piece:
            Banner(2,TEXT("STER-STUK!"),FString::Printf(TEXT("%d van de %d"),N.value,StarPieces),N.value,5.);
            Sounds.Play(ESound::magic_sparkle,.8); Sounds.Play(ESound::chest_open,.6);
            Voice.Say(TEXT("sterstuk"),5.,9.);
            break;
        case News::LevelUp: {
            FString New;
            for(const Prize& P:Prizes()) if(P.quest<0 && P.level==N.value && P.level>1) New=Text(P.name);
            Banner(1,FString::Printf(TEXT("LEVEL %d"),N.value),New.IsEmpty()?Text(N.text.c_str()):FString::Printf(TEXT("%s   Nieuw: %s"),*Text(N.text.c_str()),*New),N.value,4.2);
            Sounds.Play(ESound::level_up,.8);
            Voice.Say(New.IsEmpty()?TEXT("level_1"):TEXT("level_2"),30.,9.);
            Lore.LevelAge=0.; Lore.Confetti=FMath::Max(Lore.Confetti,.8);
            break;
        }
        case News::Found:
            Banner(3,Text(N.text.c_str()),TEXT("Nieuwe plek ontdekt!"),N.value,3.2);
            Sounds.Play(ESound::chime_star,.45,0.,.84);
            Voice.Say(N.value%2?TEXT("plek_1"):TEXT("plek_2"),70.,2.,true);
            break;
        case News::Miss:
            Banner(4,TEXT("BIJNA!"),Saga.Now() && Saga.Now()->what==Do::Leap?FString::Printf(TEXT("%d meter   Nog een keer!"),N.value):FString(TEXT("Probeer het nog een keer!")),N.value,2.8);
            Voice.Say(FMath::RandBool()?TEXT("bijna_1"):TEXT("bijna_2"),12.,2.);
            break;
        case News::Offer:
            if(N.value<StoryQuests) { Saga.Start(N.value,Game); Saga.clock=0.; }
            break;
        case News::Grid: SamenRace(N.value); break;          // the two of them race for it
        case News::Earned: Lore.Earned=N.value; Lore.EarnAge=0.; break;
        }
    }
}

// Where he is led: his own choice on the map first, then somebody in need, then the story.
bool AIslandPilot::LedTo(FVector& At,double& Reach) const
{
    if(Contest.Active() || Game.space.Busy() || FilmQuiet()) return false;
    // A game with his friends: there it is.
    if(const Romp& R=Game.romp; R.Busy()) {
        if(!R.aim.on || R.round.phase!=samen::Phase::Plays || (R.round.sort==samen::Fun::Tag && R.aim.far<40.)) return false;
        At=FVector(R.aim.x,R.aim.y,FMath::Max(R.aim.z,0.)); Reach=R.round.sort==samen::Fun::Dash?9.:4.; return true;
    }
    if(Lore.bPin) { At=Lore.Pin; Reach=Game.Aloft()?60.:14.; return true; }
    if(Game.call.stage>0 && Game.call.stage<4 && Game.call.story>=0) {
        const Pose& Q=Game.call.Target();
        At=FVector(Q.x,Q.y,Q.z); Reach=12.; return true;
    }
    // In a work machine the arrows go to the next thing to do.
    if(Waypoint Next{}; Game.yards.Goal(Game,Next,Reach)) { At=FVector(Next.x,Next.y,Next.z); return true; }
    if(!bStory || !Saga.guiding) return false;
    Waypoint W{}; double R=10.;
    if(!Saga.Target(Game,W,R)) return false;
    At=FVector(W.x,W.y,FMath::Max(W.z,0.)); Reach=R;
    if(SamenLed(At,Reach)) return true;
    const Goal* Now=Saga.Now();
    // Rings and things in the air or under water show themselves.
    At=FVector(W.x,W.y,FMath::Max(W.z,0.)); Reach=R;
    if(Now && Now->what==Do::Rings && !Now->a) At.Z=W.z;
    return true;
}

// ---------------------------------------------------------------- one step of everything
void AIslandPilot::StepTale(double Dt)
{
    const int Was=Contest.finished;
    // A race on the road is for wheels: his flying car stays on the ground.
    Game.mayFly=!Contest.Active() || Contest.Line().kind!=Kind::Car;
    Contest.Step(Game,Dt);
    // A race through a city: its streets are empty for as long as it lasts.
    Roads.Close(Contest.City());
    auto& L=Lore;
    const bool Busy=L.WordsTime>0.;
    if(L.WordsTime>0.) {
        L.WordsTime-=Dt;
        // The words stay for as long as the voice needs.
        if(L.WordsTime<.3 && Voice.Has(L.Line) && Voice.Talking()) L.WordsTime=.3;
    }
    if(bStory) {
        Saga.Step(Game,Contest,*Atlas,Dt,Busy);
        // One line at a time: what comes after it waits.
        if(L.WordsTime<=0.) ReadNews();
        else {
            bool Words=false;
            for(const auto& N:Saga.news) Words|=N.type==Saga::News::Say;
            if(!Words) ReadNews();
        }
        // Standing in one of the blue rings begins the job that belongs to it.
        int In=-1;
        const Pose& P=Game.Player();
        if(Saga.Asks() && !Contest.Active()) for(int i=0;i<L.Circles.Num();i++) {
            const FVector At=L.Circles[i]->GetRelativeLocation()*.01;
            if(Saga.Open(L.CircleJob[i]) && Flat(At.X-P.x,At.Y-P.y)<4.2 && FMath::Abs(At.Z-P.z)<3. && FMath::Abs(P.speed)<3.) In=i;
        }
        if(In<0 || In!=L.Dwelling) L.Dwell=0.;
        L.Dwelling=In;
        if(In>=0 && (L.Dwell+=Dt/1.1)>=1.) { L.Dwell=0.; Saga.Start(L.CircleJob[In],Game); Sounds.Play(ESound::chime_win,.5); }
    }
    if(Contest.finished>Was) { L.Confetti=Contest.result==1?2.4:1.2; L.Cheered++; }
    for(double* Age:{&L.CardAge,&L.GotAge,&L.EarnAge,&L.LevelAge}) *Age+=Dt;
    if(L.Banners.Num()) { L.Banners[0].Age+=Dt; if(L.Banners[0].Age>L.Banners[0].Life) L.Banners.RemoveAt(0); }
    L.Shown+=(Saga.xp-L.Shown)*(1.-FMath::Exp(-Dt*2.6));
    // The way there.
    FVector At; double Reach=10.;
    if(Contest.City()>=0 && Contest.stage!=Contest::Finished) {
        // Through the streets the arrows lie along the whole course, all rounds of it.
        if(!Scout.Led()) {
            const Loop& Lap=Contest.Line();
            std::vector<Waypoint> Way;
            for(double S=-60.;S<Lap.length*Contest.laps+80.;S+=6.) { const auto Q=Lap.At(S); Way.push_back({Q.x,Q.y,Surface(Q.x,Q.y)}); }
            Scout.Lead(Way,Game);
        }
        Scout.Step(*Atlas,Game,Dt);
    } else if(LedTo(At,Reach)) {
        const bool Ferry=Ferries().Takes(Game,*Atlas,Scout,At);
        if(Ferry) { const Pose& Boat=Game.fleet[Ferries().Boat]; At=FVector(Boat.x,Boat.y,FMath::Max(Boat.z,0.)); Reach=4.; }
        Scout.To(At.X,At.Y,At.Z,Reach);
        Scout.Step(*Atlas,Game,Dt);
        if(L.bPin && Scout.there && !Ferry) { L.bPin=false; Banner(4,L.PinName.IsEmpty()?FString(TEXT("JE BENT ER!")):L.PinName,TEXT("Je bent er!"),0,2.6); Sounds.Play(ESound::chime_win,.5); }
    } else if(Scout.on) Scout.Off();
    // Everything is kept, but not more than every few seconds.
    L.SaveAge+=Dt;
}

// ---------------------------------------------------------------- the way there
double AIslandPilot::WayHeading() const
{
    if(Ribbons().Sign>.01) return Lore.Turn;
    const Pose& P=Game.Player();
    return FMath::Atan2(Scout.ahead.y-P.y,Scout.ahead.x-P.x);
}

void AIslandPilot::DrawWay(double Dt)
{
    auto& L=Lore;
    FWayTrail& Laid=Ribbons();
    if(Laid.Owner.Get()!=L.Way) { Laid=FWayTrail(); Laid.Owner=L.Way; }
    const Pose& P=Game.Player();
    const Kind Craft=Game.KindOf(Game.active);
    const bool Air=Game.Aloft() || Game.skydive || Game.chute, Walk=Game.active==Foot;
    const bool Led=Scout.on && !Scout.there && !Game.Hauled(), On=Led && Scout.route.Valid();
    const FVector Me(P.x,P.y,P.z);
    if(FVector::Dist2D(Me,Laid.Was)>40.) { L.Seen=Laid.Sign=Laid.Twist=0.; Laid.Ribbon.Forget(); }
    Laid.Was=Me;
    // In a menu that shows the world nothing moves it, so it goes at once. Otherwise it fades, also when the way is gone.
    const bool Menu=InMenu();
    L.Seen=Menu?0.:Approach(L.Seen,On?1.:0.,Dt*2.5);
    // To an island no arrows can lie. Then the big one shows him which way it is.
    Laid.Sign=Menu?0.:Approach(Laid.Sign,On || (Led && !Scout.Looking())?1.:0.,Dt*2.5);
    if(L.Seen<=.01 && L.Way->IsVisible()) { L.Way->SetVisibility(false); Laid.Ribbon.Forget(); }
    if(Laid.Sign<=.01) { Show(L.Pointer,false); return; }
    const double Long=Walk && !Air?46.:Air?420.:Craft==Kind::Boat?150.:FMath::Clamp(105.+FMath::Abs(P.speed)*2.2,105.,210.);
    const double Margin=Walk && !Air?2.2:Air?34.:FMath::Max(5.,Game.Ride().length*.7+2.);
    WayRibbon& Ribbon=Laid.Ribbon;
    if(L.Seen>.01) {
        Ribbon.Step(Game,Scout,Long,Margin,Dt);
        Laid.Send(Air?.28:Walk?1.6:1.,L.Seen*.92*(1.-L.Talk));
        if(!L.Way->IsVisible()) L.Way->SetVisibility(true);
    }

    // The big arrow over his head always points along the way, and straight at the goal when there is none.
    const bool Straight=L.Seen<=.01 || Ribbon.lost || !Scout.route.Valid();
    const double Aim=Straight?FMath::Atan2(Scout.ahead.y-P.y,Scout.ahead.x-P.x):Ribbon.turn;
    if(Straight!=Laid.bStraight) { Laid.bStraight=Straight; Laid.Twist=Laid.Sign>.1?Wrap(L.Turn-Aim):0.; }
    Laid.Twist*=FMath::Exp(-Dt*6.);
    L.Turn=Wrap(Aim+Laid.Twist);
    const double Left=Straight?Scout.left:Ribbon.left;
    const Model& Type=Game.Ride();
    const double Bulk=Walk?1.:FMath::Clamp(Type.length/4.8,.9,3.2);
    const double Size=Walk?.3:Air?.52*Bulk:.36*Bulk;
    const double Over=Walk?2.15:Air?FMath::Max(1.5,Type.beacon[2]+.1)+1.05*Bulk:FMath::Max(1.25,Type.beacon[2])+.5*Bulk;
    // Not under a roof, where it fills the room, unless what he looks for is in this house. And not while somebody talks to him.
    bool Own=false; for(const FHome& Home:Homes) Own|=Home.Plot.IsInside(FVector2D(P.x,P.y));
    const bool Indoors=Walk && Left>70. && Game.Obstructed(P.x,P.y,P.z+2.3,.05,Own?14.:4.2);
    // Under a low ceiling it comes down a little, and when there is no room over his head it goes.
    const double Room=Air?99.:Headroom(Game,P,Walk?.3:Type.width*.5,24.)-.55*Size-.1, Least=Walk?1.75:Over-.35*Bulk;
    const double Low=FMath::Max(0.,Over-FMath::Max(Room,Least));
    Laid.Duck=Dt==0.?Low:Approach(Laid.Duck,Low,Dt*3.);
    const bool With=Game.twosome.Busy() || Game.company.Busy() || (Game.company.hand>=0 && FMath::Abs(P.speed)<.5);      // beside a friend it would hang before the two of them
    const bool Away=Indoors || L.Talk>.05 || Room<Least || Game.riding>=0 || With;
    L.Open=Dt==0.?(Away?0.:1.):Approach(L.Open,Away?0.:1.,Dt*3.);
    FVector Here(P.x,P.y,P.z+Over-Laid.Duck+.07*FMath::Sin(Game.time*4.));
    const FVector Eyes=Camera->GetComponentLocation()*.01, ToArrow=Here-Eyes;
    // Never behind the card at the top of the picture: from close by it hangs lower, and it is smaller when that does not help.
    const double HalfLens=FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5))*(Desk.X>1.?Desk.Y/Desk.X:.5625);
    const double Excess=FMath::Max(0.,(ToArrow|Camera->GetUpVector())+1.15*Size-.69*HalfLens*(ToArrow|Camera->GetForwardVector()));
    const double Sunk=FMath::Min(Excess,FMath::Max(0.,Over-Laid.Duck-Least)), Shrunk=1.-FMath::Clamp((Excess-Sunk)/(1.15*Size),0.,.45);
    Here.Z-=Sunk;
    // From his own seat it hangs before the windscreen, a little above the road.
    if(const double In=FMath::SmoothStep(.35,1.,OwnSeat.in); In>0.) {
        const seat::Point Seen=seat::Place(OwnSeat.body,OwnSeat.eyes+OwnSeat.lift);
        const double Far=8.5+FMath::Max(0.,Type.length*.5-OwnSeat.eyes.x);
        Here=FMath::Lerp(Here,FVector(Seen.x+FMath::Cos(OwnSeat.body.yaw)*Far,Seen.y+FMath::Sin(OwnSeat.body.yaw)*Far,Seen.z+.10*Far+.07*FMath::Sin(Game.time*4.)),In);
    }
    // And through his own eyes: over the way before him, as high as his forehead.
    if(const double In=FMath::SmoothStep(.35,1.,OwnEyes.in); In>0. && Walk) {
        const seat::Point& Seen=OwnEyes.Last().eye;
        Here=FMath::Lerp(Here,FVector(Seen.x+FMath::Cos(Chase.yaw)*4.6,Seen.y+FMath::Sin(Chase.yaw)*4.6,Seen.z+.62+.07*FMath::Sin(Game.time*4.)),In);
    }
    // In a corner the camera comes close. Then it would hang in front of everything.
    const double Big=Laid.Sign*L.Open*FMath::SmoothStep(1.1+Size,2.4+2.*Size,FVector::Dist(Eyes,Here));
    const bool Arrow=Laid.Sign>.3 && Big>.05 && !Game.space.Busy() && !Contest.Active() && !bPhoto;
    Show(L.Pointer,Arrow);
    if(Arrow) {
        const double Climb=Air?FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Scout.route.goalZ+8.-P.z,FMath::Max(1.,Left))),-30.,30.):0.;
        // Tipped towards the eye, so that he sees an arrow and not the edge of a board.
        const FVector Eye=(Eyes-Here).GetSafeNormal2D();
        const FVector Nose=FRotator(Climb,FMath::RadiansToDegrees(L.Turn),0.).Vector();
        const FRotator Lie=FRotationMatrix::MakeFromZX(FVector::UpVector*.62+Eye*.78,Nose).Rotator();
        Set(L.Pointer,Here,Lie,FVector(Size*Big*Shrunk*(1.+.06*FMath::Sin(Game.time*6.))));
    }
}

// ---------------------------------------------------------------- what stands in the world
void AIslandPilot::ShowGoal(double Dt)
{
    auto& L=Lore;
    const double T=Game.time, Bob=FMath::Sin(T*2.6);
    const Pose& P=Game.Player();
    const Goal* Now=bStory?Saga.Now():nullptr;
    const FString Job=Now?Text(Quests()[Saga.quest].id):FString();
    // Rings: the next one is bigger and beats, the ones after it are there already.
    const bool Rings=Now && Now->what==Do::Rings;
    int First=-1;
    for(int i=0;i<L.Gates.Num();i++) {
        const bool On=Rings && i<int(Saga.got.size()) && !Saga.got[i] && (First<0 || i<=First+3);
        Show(L.Gates[i],On);
        if(!On) continue;
        const bool Next=First<0; if(Next) First=i;
        const Waypoint A=Saga.Place(i), B=i+1<int(Saga.got.size())?Saga.Place(i+1):A, Z=i>0?Saga.Place(i-1):Waypoint{P.x,P.y,P.z};
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(i+1<int(Saga.got.size())?B.y-Z.y:A.y-Z.y,i+1<int(Saga.got.size())?B.x-Z.x:A.x-Z.x));
        const double Size=Now->r*(Now->a?.5:.8)*(Next?1.08+.05*FMath::Sin(T*7.):.86);
        Set(L.Gates[i],FVector(A.x,A.y,Now->a?.15:A.z),FRotator(0.,Yaw,Next?T*40.:0.),FVector(Size));
    }
    // Treasure, coins and rocket parts.
    TArray<UStaticMeshComponent*>* Pile=nullptr;
    bool Piece=false;
    if(Now && Now->what==Do::Dive) Pile=&L.Chests;
    if(Now && Now->what==Do::Gather) {
        if(Job==TEXT("onderdelen")) Pile=&L.Parts;
        else if(Job==TEXT("eendjes")) Pile=&L.Ducks;
        else if(Job==TEXT("bergtop")) Piece=true;
        else if(Job==TEXT("schatduiken") || (Job==TEXT("schateiland") && Saga.goal==3)) Pile=&L.Chests;
        else Pile=&L.Coins;
    }
    for(auto* Group:{&L.Coins,&L.Chests,&L.Parts,&L.Ducks}) for(int i=0;i<Group->Num();i++) {
        const bool Many=Now && Now->what==Do::Gather;
        const bool On=Group==Pile && (Many?i<int(Saga.got.size()) && !Saga.got[i]:i==0);
        Show((*Group)[i],On);
        if(!On) continue;
        const Waypoint W=Saga.Place(i);
        const bool Box=Group==&L.Chests;
        const double Face=FMath::RadiansToDegrees(FMath::Atan2(P.y-W.y,P.x-W.x));
        Set((*Group)[i],FVector(W.x,W.y,W.z+(Box?.02:1.35+.18*Bob)),FRotator(0.,Box?Face*.0+i*73.+40.:T*90.+i*50.,0.),FVector(Box?1.3:Group==&L.Ducks?1.:1.35));
        // A glitter that can be seen from far away.
        if(FVector2D(W.x-P.x,W.y-P.y).Size()<260. && FMath::Frac(T*2.3+i*.37)<Dt*2.3*6.) {
            const FVector At(W.x+Effects.Random.FRandRange(-.8f,.8f),W.y+Effects.Random.FRandRange(-.8f,.8f),W.z+.9);
            Effects.Emit(At,FVector(0.,0.,1.6),FLinearColor(1.f,.82f,.25f,.9f),EIslandMask::Core,1.3,.11,.02,-.2);
        }
    }
    Show(L.StarPiece,Piece);
    if(Piece) { const Waypoint W=Saga.Place(0); Set(L.StarPiece,FVector(W.x,W.y,W.z+.5+.2*Bob),FRotator(0.,T*70.,0.),FVector(2.4)); }
    // Pizza: first on the pavement, then on the roof.
    const bool Pizza=Now && Job==TEXT("pizza");
    Show(L.Pizza,Pizza);
    if(Pizza) {
        if(Saga.goal==0) Set(L.Pizza,FVector(Now->x,Now->y,Surface(Now->x,Now->y)+.6+.15*Bob),FRotator(0.,T*60.,0.),FVector(2.2));
        else Set(L.Pizza,FVector(P.x,P.y,P.z+(Game.active==Foot?1.75:FMath::Max(1.25,Game.Ride().beacon[2]+.02))),FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.),FVector(Game.active==Foot?.9:1.5));
    }
    // An exclamation mark over whoever waits for him.
    for(int i=1;i<int(Who::Count);i++) {
        const Who W=Who(i);
        const Friend& F=FriendOf(W);
        const double Away=Flat(F.x-P.x,F.y-P.y);
        bool On=bStory && i<int(Who::Flip) && Away<900. && Away>1. && !bFilm;
        if(On) On=Now?(Now->what==Do::Talk && Now->who==W && L.WordsTime<=0.):(Saga.OfferOf(W)>=0 && Saga.OfferOf(W)<StoryQuests && !Contest.Active());
        Show(L.Signs[i],On);
        if(On) Set(L.Signs[i],FVector(F.x,F.y,Surface(F.x,F.y)+2.3+.12*Bob+FMath::Clamp(Away/60.,0.,9.)),FRotator(0.,T*110.,0.),FVector(FMath::Clamp(Away/34.,.62,6.)));
    }
    // The Golden Star over the harbour, once all of it is back. During the film it hangs there too.
    const bool Whole=(bStory && Saga.Done(StoryQuests-1)) || (Now && Now->what==Do::Party) || (bFilm && Cinema.Shot==0) || (bFilm && Cinema.Shot==1 && Cinema.Time<2.2);
    for(int i=0;i<6;i++) {
        Show(L.Crown[i],Whole);
        if(Whole) L.Crown[i]->SetRelativeRotation(FRotator(0.,T*24.,0.));
    }
    if(Whole) {
        const FVector Star(-247.,382.,41.2);
        if(Game.weather.Night()>.2 || bFilm) {
            if(FMath::Frac(T*9.)<Dt*9.) Effects.Emit(Star+Effects.Random.VRand()*2.4,FVector(0.,0.,.8),FLinearColor(1.f,.8f,.3f,.9f),EIslandMask::Core,1.5,.2,.02,0.);
            Flare(Star,FLinearColor(1.f,.75f,.3f),26000.,130.,Dt*1.5+.02);
        }
    }
    // The blue rings of the jobs.
    for(int i=0;i<L.Circles.Num();i++) {
        const FVector At=L.Circles[i]->GetRelativeLocation()*.01;
        const double Away=Flat(At.X-P.x,At.Y-P.y);
        const bool On=bStory && !Contest.Active() && Saga.Asks() && Saga.Open(L.CircleJob[i]) && Away<420.;
        Show(L.Circles[i],On);
        if(On) { const double Size=3.4*(1.+.04*FMath::Sin(T*3.+i))*(i==L.Dwelling?1.-.5*L.Dwell:1.); L.Circles[i]->SetRelativeScale3D(FVector(Size,Size,2.+.5*Bob)); }
    }
    // The pillar of light over the goal.
    FVector At; double Reach=10.;
    const bool Led=LedTo(At,Reach) && !Scout.there && !InMenu();
    const double Away=Led?Flat(At.X-P.x,At.Y-P.y):0.;
    // In the yard and on the field it would only stand in front of what he is doing.
    const bool Goal2=Led && !(Away<30. && !L.bPin && Game.call.stage==0 && Game.yards.Claims(Game) && Game.yards.task.job!=Work::Free);
    L.Pillars=Approach(L.Pillars,Goal2 && Away>Reach*.8?1.:0.,Dt*2.);
    Show(L.Pillar,L.Pillars>.01 && Goal2);
    if(Goal2) {
        const double Wide=FMath::Clamp(Away/95.,.9,13.), High=FMath::Clamp(Away*.8,26.,420.);
        Set(L.Pillar,FVector(At.X,At.Y,At.Z-1.),FRotator(0.,T*15.,0.),FVector(Wide,Wide,High));
        const bool Alarm=!L.bPin && Game.call.stage>0 && Game.call.stage<4;
        L.PillarSkin->SetVectorParameterValue(TEXT("Tint"),L.bPin?FLinearColor(1.f,.16f,.3f):Alarm?FLinearColor(.1f,.55f,1.f):FLinearColor(1.f,.66f,.08f));
        L.PillarSkin->SetScalarParameterValue(TEXT("Power"),float(1.7*L.Pillars*(.45+.75*Game.weather.Daylight())));
    }
    // Paper in all colours when something went well.
    if(L.Confetti>0.) {
        L.Confetti-=Dt;
        const FVector Eye=Camera->GetComponentLocation()*.01, Ahead=Camera->GetForwardVector();
        const FLinearColor Bits[]={{1.f,.2f,.15f},{1.f,.75f,.05f},{.1f,.7f,1.f},{.2f,.9f,.35f},{1.f,.35f,.75f}};
        for(int i=0;i<5;i++) {
            const FVector From=Eye+Ahead*Effects.Random.FRandRange(4.f,11.f)+FVector(Effects.Random.FRandRange(-6.f,6.f),Effects.Random.FRandRange(-6.f,6.f),Effects.Random.FRandRange(2.5f,5.5f));
            FLinearColor Tint=Bits[Effects.Random.RandRange(0,4)]; Tint.A=.95f;
            Effects.Emit(From,FVector(Effects.Random.FRandRange(-1.5f,1.5f),Effects.Random.FRandRange(-1.5f,1.5f),-.6),Tint,EIslandMask::Paper,2.8,.07,.0,1.3,Effects.Random.FRandRange(-7.f,7.f));
        }
    }
}

// ---------------------------------------------------------------- the races
void AIslandPilot::AnimateRace(double Dt)
{
    auto& R=Field;
    const bool On=Contest.Active();
    const int Lit=On && Contest.arena==Arena::Grand?(Contest.stage==Contest::Lights?Contest.lamps:0):0;
    const bool Green=On && Contest.arena==Arena::Grand && Contest.green && Contest.clock<5.;
    if(Lit!=R.Lamps || Green!=R.bGreen) {
        R.Lamps=Lit; R.bGreen=Green;
        for(int i=0;i<5;i++) { Show(StartLamps[i],i<Lit); Show(GoLamps[i],Green); }
    }
    const double Now=Game.time;
    const int Events=Contest.events; Contest.events=0;
    if(On) {
        const auto Cry=[&](const TCHAR* Words) { R.Cry=Words; R.Shout=Now; };
        if(Events&Contest::OnGrid) { Voice.Say(TEXT("race_klaar"),8.); }
        if(Events&Contest::Lamp) Sounds.Play(ESound::start_lamp,.7);
        if(Events&Contest::Go) { Sounds.Play(ESound::horn_truck,.35,0.,1.7); Sounds.Play(ESound::crowd_cheer,.5); Cry(TEXT("GAAN!")); Voice.Say(TEXT("race_gaan"),8.); }
        if(Events&Contest::NewLap) { Sounds.Play(ESound::ding,.6); Cry(*FString::Printf(TEXT("RONDE %d"),Contest.lap)); }
        if(Events&Contest::LastLap) { Sounds.Play(ESound::chime_win,.5); Cry(TEXT("LAATSTE RONDE!")); Voice.Say(TEXT("race_laatste"),20.); }
        if(Events&Contest::Passed) { Sounds.Play(ESound::whoosh,.4); if(Now-R.Shout>2.5) Cry(*FString::Printf(TEXT("PLEK %d!"),Contest.place)); Voice.Say(Contest.place==1?FName(TEXT("race_eerste")):FName(*FString::Printf(TEXT("race_inhalen_%d"),1+Events%3)),Contest.place==1?25.:14.,1.5); }
        // Rikkie never races without telling everybody.
        if(Contest.stage==Contest::Running) for(const Racer& Each:Contest.racers) if(FCStringAnsi::Strcmp(Each.name,"Rikkie")==0) {
            const bool Front=Each.along>Contest.along;
            if(Front!=R.bRikkie && Contest.clock>6. && FMath::Abs(Each.along-Contest.along)<30. && Now-R.Tease>11.) {
                R.Tease=Now;
                Voice.Say(FName(*FString::Printf(TEXT("rikkie_%s_%d"),Front?TEXT("voorbij"):TEXT("ingehaald"),1+int(Now)%2)),9.,1.4);
            }
            R.bRikkie=Front;
        }
        if(Contest.wrong && Contest.stage==Contest::Running) Voice.Say(TEXT("race_verkeerd"),14.,2.);
        if((Events&Contest::Overtaken) && Now-R.Shout>2.5) Sounds.Play(ESound::whoosh,.3,0.,.8);
        if(Events&Contest::Rocket) { Sounds.Play(ESound::boost_whoosh,.8); Cry(TEXT("RAKETSTART!")); }
        if((Events&Contest::Bump) && Now-R.LastBump>.5) { R.LastBump=Now; Sounds.Play(ESound::crunch_small,.45); }
        if(Events&(Contest::Won|Contest::Done)) {
            Sounds.Play(ESound::crowd_cheer,.9); Sounds.Play(ESound::fanfare_hero,.7);
            Voice.Say(Contest.result==1?TEXT("race_gewonnen"):Contest.result<=3?TEXT("race_podium"):TEXT("race_gedaan"),4.);
        }
    }
    static const int Coats[]={0x2fbf3a,0xf2f2f2,0xff7a1a,0xe855b0,0x19b5c8,0x8a3fd0,0xf2c81e};
    // Without a race Noor's team drives its practice laps, so that there is always something to see here.
    const Loop& Round=ArenaLoop(Arena::Grand);
    const Pose& Mine=Game.Player();
    const bool Near=Atlas && FVector2D(Mine.x-TrackStartX+300.,Mine.y-TrackStartY).Size()<1500.;
    const bool Train=!On && Near && !Game.space.Busy() && Cinema.Shot<0;
    if(Train) {
        if(R.Practice.empty()) {
            const int Car=Contest.RideFor(Arena::Grand);
            for(int i=0;i<5;i++) { Racer New; New.model=Car; New.paint=Coats[i]; New.along=i*Round.length/5.+i*i*37.; New.p.speed=30.; New.pace=.93+.035*i; R.Practice.push_back(New); }
        }
        double Aside=0.;
        const double His=Round.Find(Mine.x,Mine.y,-1.,Aside);
        for(Racer& C:R.Practice) {
            // As fast as the bends ahead allow, and around whoever is in the way.
            double Top=C.pace*72.;
            for(double Ahead=0.;Ahead<150.;Ahead+=12.) {
                const double Bend=FMath::Abs(Round.At(C.along+Ahead).bend);
                const double There=FMath::Sqrt(19./FMath::Max(Bend,.0015));
                Top=FMath::Min(Top,FMath::Sqrt(There*There+2.*13.*Ahead));
            }
            double Want=FMath::Clamp(Round.At(C.along+40.).bend*-420.,-4.2,4.2);
            const double Gap=FMath::Fmod(His-C.along+Round.length*1.5,Round.length)-Round.length*.5;
            if(FMath::Abs(Aside)<Round.half+2. && Mine.z<Ground+6. && Gap>-6. && Gap<70.) {
                Want=Aside>0.?-4.8:4.8;
                if(Gap>3. && Gap<26. && FMath::Abs(C.lane-Aside)<2.6) Top=FMath::Min(Top,FMath::Max(0.,FMath::Abs(Mine.speed)-2.));
            }
            C.brake=Top<C.p.speed-2.?1.:0.;
            C.p.speed=FMath::Clamp(C.p.speed+FMath::Clamp(Top-C.p.speed,-26.*Dt,11.*Dt),0.,90.);
            C.along=FMath::Fmod(C.along+C.p.speed*Dt,Round.length);
            const double Old=C.lane;
            C.lane+=FMath::Clamp(Want-C.lane,-Dt*(1.+C.p.speed*.07),Dt*(1.+C.p.speed*.07));
            const auto Spot=Round.At(C.along);
            C.steer=FMath::Clamp(Spot.bend*9.+(C.lane-Old)/FMath::Max(Dt,.001)*.02,-1.,1.);
            C.p=Pose{Spot.x-C.lane*FMath::Sin(Spot.yaw),Spot.y+C.lane*FMath::Cos(Spot.yaw),Spot.z,Spot.yaw+FMath::Atan2((C.lane-Old)/FMath::Max(Dt,.001),FMath::Max(8.,C.p.speed)),Spot.pitch,0.,C.p.speed,0.};
        }
    } else if(On) R.Practice.clear();
    const std::vector<Racer>& Grid=On?Contest.racers:R.Practice;
    double Loud=0., Tone=1.;
    for(int i=0;i<Contest::Rivals;i++) {
        FRig& Rig=R.Rigs[i];
        const bool Here=(On || Train) && i<int(Grid.size()) && Grid[i].guest<0;       // a friend is drawn by SamenShow
        if(Here && R.Models[i]!=Grid[i].model) {
            // Another kind of race: the field gets other machines.
            if(Rig.Root) { TArray<USceneComponent*> All; Rig.Root->GetChildrenComponents(true,All); for(auto* Each:All) Each->DestroyComponent(); Rig.Root->DestroyComponent(); }
            Rig=FRig(); R.Tints[i]=-2;      // and the new one has no colour yet
            R.Models[i]=Grid[i].model;
            AssembleRig(Rig,R.Models[i]);
            if(Rig.Seat) Rig.Seat->SetVisibility(true,true);
            for(auto* Lamp:Rig.Beacon) if(Lamp) Lamp->SetVisibility(false);
        }
        if(Here && Rig.Root && R.Tints[i]!=(Grid[i].paint>=0?Grid[i].paint:Coats[i])) {
            const int Tint=R.Tints[i]=Grid[i].paint>=0?Grid[i].paint:Coats[i];
            for(auto* Coat:Rig.Coat) if(Coat) Coat->SetVectorParameterValue(Rig.CoatParam,FLinearColor::FromSRGBColor(FColor((Tint>>16)&255,(Tint>>8)&255,Tint&255)));
        }
        if(!Rig.Root) continue;
        if(Rig.Root->IsVisible()!=Here) {
            Rig.Root->SetVisibility(Here,true);
            if(Here) for(auto* Lamp:Rig.Beacon) if(Lamp) Lamp->SetVisibility(false);
        }
        if(!Here) continue;
        const Racer& C=Grid[i];
        const Model& M=ModelAt(C.model);
        const FRotator Turn(FMath::RadiansToDegrees(C.p.pitch),FMath::RadiansToDegrees(C.p.yaw),FMath::RadiansToDegrees(C.p.bank));
        const double Pivot=M.kind==Kind::Plane?144.:0.;
        const double Lift=M.kind==Kind::Car?100.*(RoadDeck.Rise(C.p.x,C.p.y,C.p.z)-WheelOrigin(M)):0.;
        FVector Stands=WorldPoint(C.p)+FVector(0,0,Pivot+Lift)-Turn.RotateVector(FVector(0,0,Pivot)); FRotator Turned=Turn; if(On) KartTips(Karts::Friends+i,Stands,Turned);
        Rig.Root->SetRelativeLocationAndRotation(Stands,Turned);
        Rig.Wheel.Rolled[0]=Wrap(Rig.Wheel.Rolled[0]-C.p.speed*Dt/FMath::Max(.2,M.wheel>0.?M.wheel:.36));
        for(int j=0;j<6;j++) if(Rig.Axle[j]) Rig.Axle[j]->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Rig.Wheel.Rolled[0]),j<2?C.steer*24.:0.,0.));
        if(M.kind==Kind::Car) {
            // The same springs as under his own car, from what the car really does.
            if(Dt>0.) {
                const bool Far=FMath::Square(C.p.x-Rig.Last.x)+FMath::Square(C.p.y-Rig.Last.y)>400.;
                if(Far) Rig.Springs=Sway();
                else Rig.Springs.Step(UndercartOf(M),FMath::Clamp((C.p.speed-Rig.Last.speed)/Dt,-34.,30.),FMath::Clamp(C.p.speed*Wrap(C.p.yaw-Rig.Last.yaw)/Dt,-24.,24.),
                    FMath::Clamp((C.p.z-Rig.Last.z)/Dt-C.p.speed*FMath::Sin(C.p.pitch),-2.,2.),FMath::Min(Dt,.1));
                Rig.Last=C.p;
            }
            island::Motion Body;
            Body.squat=Rig.Springs.dive; Body.lean=Rig.Springs.lean; Body.compression=-Rig.Springs.heave;
            SettleBody(Rig.Body,Rig.Rest,&Body);
        }
        Rig.Turn=FMath::Fmod(Rig.Turn+Dt*1700.,360.);
        for(int k=0;k<2;k++) if(Rig.Spin[k]) { const double A=Rig.Turn; Rig.Spin[k]->SetRelativeRotation(Rig.SpinAxis[k]==1?FRotator(0.,A,0.):Rig.SpinAxis[k]==2?FRotator(0.,0.,A):FRotator(A,0.,0.)); }
        // Their engines, louder when they come by, and higher while they come closer.
        {
            const FVector To(C.p.x-Mine.x,C.p.y-Mine.y,C.p.z-Mine.z);
            const double Far=FMath::Max(1.,To.Size());
            const double Closing=-(To.X*(FMath::Cos(C.p.yaw)*C.p.speed-FMath::Cos(Mine.yaw)*Mine.speed)+To.Y*(FMath::Sin(C.p.yaw)*C.p.speed-FMath::Sin(Mine.yaw)*Mine.speed))/Far;
            const double Gain=.62*FMath::Square(FMath::Max(0.,1.-Far/170.))*(M.kind==Kind::Car?1.:.7);
            if(Gain>Loud) { Loud=Gain; Tone=(.75+C.p.speed*.0095)*(1.+FMath::Clamp(Closing/340.,-.25,.3)); }
            if(M.kind==Kind::Car && Far<14. && C.p.speed-Mine.speed>22. && Now-R.Flyby>2.2 && !InMenu()) { R.Flyby=Now; Sounds.Play(ESound::f1_flyby,.6,FMath::Clamp(-To.X*FMath::Sin(ViewYaw)+To.Y*FMath::Cos(ViewYaw),-8.,8.)/10.); }
        }
        if(Dt>0. && M.kind==Kind::Boat && C.p.speed>3. && FMath::Frac(Now*14.+i*.3)<Dt*14.) {
            const FVector Back(-FMath::Cos(C.p.yaw),-FMath::Sin(C.p.yaw),0.);
            Effects.Emit(FVector(C.p.x,C.p.y,.4)+Back*M.length*.5,Back*3.+FVector(0.,0.,3.2),FLinearColor(.85f,.95f,1.f,.5f),EIslandMask::Spray,.7,.6,1.6,9.);
        }
    }
    R.Loud=Loud; R.Tone=Tone; R.bTrain=Train;
}

void AIslandPilot::AnimateTale(double Dt)
{
    if(!Atlas) return;
    DrawWay(Dt);
    ShowGoal(Dt);
    AnimateRace(Dt);
}

// ---------------------------------------------------------------- how it began
// A short film in the world itself. He can skip it with any button.
void AIslandPilot::BeginFilm()
{
    bFilm=true; Cinema=FFilm();
    Cinema.Hour=Game.weather.hour; Cinema.Sky=int(Game.weather.now);
    Voice.Music(TEXT("mu_night"));
}

void AIslandPilot::PlayFilm(double Dt,bool bSkip)
{
    auto& F=Cinema;
    const FVector Tower(-247.,382.,0.), Star(-247.,382.,41.2);
    struct FShot { double Life; const TCHAR* Key; const TCHAR* Words; double Hour; Climate Sky; };
    static const FShot Shots[]={
        {8.6,TEXT("film_1"),TEXT("Lang geleden scheen er op de vuurtoren van Westhaven een Gouden Ster."),20.15,Climate::Sunny},
        {8.2,TEXT("film_2"),TEXT("Maar op een nacht kwam er een grote storm. En de ster brak in zes stukken!"),22.4,Climate::Storm},
        {8.4,TEXT("film_3"),TEXT("Nu is het donker op zee. Opa Kees zoekt iemand die hem kan helpen."),21.4,Climate::Cloudy},
        {8.6,TEXT("film_4"),TEXT("Iemand die kan racen, vliegen, varen en duiken. Iemand zoals jij!"),10.2,Climate::Sunny}};
    constexpr int Count=4;
    const auto Cut=[&](int Next) {
        F.Shot=Next; F.Time=0.;
        if(Next>=Count) return;
        Game.weather.Set(Shots[Next].Sky,Shots[Next].Hour);
        SpeakUp(Who::None,Shots[Next].Words,Shots[Next].Key);
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    };
    if(F.Shot<0) Cut(0);
    F.Time+=Dt;
    F.Hold+=Dt;
    if(Lore.WordsTime>0.) { Lore.WordsTime-=Dt; if(Lore.WordsTime<.3 && Voice.Has(Lore.Line) && Voice.Talking()) Lore.WordsTime=.3; }
    const bool Speaking=Voice.Has(Shots[FMath::Min(F.Shot,Count-1)].Key) && Voice.Talking();
    if(bSkip && F.Hold>.6) F.Shot=Count;
    else if(F.Shot<Count && F.Time>Shots[F.Shot].Life && !(Speaking && F.Time<Shots[F.Shot].Life+6.)) Cut(F.Shot+1);
    if(F.Shot>=Count) {
        bFilm=false; Lore.WordsTime=0.;
        if(Heavens.Show[0]) Heavens.Show[0]->SetVisibility(false);
        Game.weather.Set(Climate::Sunny,9.6);
        OpenWardrobe(true);
        return;
    }
    const double T=F.Time, K=FMath::SmoothStep(0.,1.,FMath::Clamp(T/(Shots[F.Shot].Life+1.5),0.,1.));
    Game.weather.hour=Shots[F.Shot].Hour;
    FVector Eye,Aim; double Lens2=52.;
    switch(F.Shot) {
    case 0: {
        const double A=2.1-.5*K;
        Eye=Tower+FVector(FMath::Cos(A)*(150.-58.*K),FMath::Sin(A)*(150.-58.*K),16.+22.*K); Aim=FMath::Lerp(Tower+FVector(0.,0.,24.),Star,K);
        break;
    }
    case 1: {
        const double A=1.1+.2*K;
        Eye=Tower+FVector(FMath::Cos(A)*64.,FMath::Sin(A)*64.,13.+4.*K); Aim=Star+FVector(0.,0.,3.+FMath::SmoothStep(2.2,4.2,T)*5.);
        Lens2=66.;
        if(T>2.2 && T-Dt<=2.2) {
            // The bolt strikes, and six pieces fly off in all directions.
            Game.weather.flash=1.; Game.weather.bolts++; Game.weather.booms++;
            Game.weather.boltX=Star.X; Game.weather.boltY=Star.Y;
            Flare(Star,FLinearColor(1.f,.85f,.5f),42000.,420.,1.1);
            Sounds.Play(ESound::thunder_1,1.); Sounds.Play(ESound::glass_smash,.8); Sounds.Play(ESound::magic_sparkle,.7);
            for(int i=0;i<150;i++) Effects.Emit(Star,Effects.Random.VRand()*Effects.Random.FRandRange(6.f,26.f),FLinearColor(1.f,.75f,.2f,1.f),EIslandMask::Core,Effects.Random.FRandRange(.8f,2.2f),Effects.Random.FRandRange(.1f,.4f),.1,4.);
        }
        if(T>2.2) for(int i=0;i<6;i++) {
            const double A2=i*PI/3.+.4, Age=T-2.2;
            const FVector At=Star+FVector(FMath::Cos(A2)*26.*Age,FMath::Sin(A2)*26.*Age,15.*Age-2.6*Age*Age+i%2*3.*Age);
            for(int k=0;k<3;k++) Effects.Emit(At+Effects.Random.VRand()*.7,Effects.Random.VRand()*1.6,FLinearColor(1.f,.72f,.18f,1.f),EIslandMask::Core,1.5,.5,.05,0.);
            Effects.Emit(At,FVector::ZeroVector,FLinearColor(1.f,.85f,.4f,1.f),EIslandMask::Halo,.08,2.6,0.,0.);
        }
        break;
    }
    case 2: {
        const Friend& Keeper=FriendOf(Who::Kees);
        const FVector Him(Keeper.x,Keeper.y,Surface(Keeper.x,Keeper.y));
        const double A=Keeper.yaw+.5-.35*K;
        Eye=Him+FVector(FMath::Cos(A)*(9.5-4.6*K),FMath::Sin(A)*(9.5-4.6*K),1.5+.4*K); Aim=Him+FVector(0.,0.,FMath::Lerp(7.,1.55,K));
        Lens2=58.;
        // He stands in the glow of his own lamp, with the dark sea behind him.
        if(auto* Lamp=Heavens.Show[0]) {
            const FVector At=Him+FVector(FMath::Cos(Keeper.yaw+.9)*5.,FMath::Sin(Keeper.yaw+.9)*5.,3.4);
            Lamp->SetWorldLocationAndRotation(At*100.,(Him+FVector(0.,0.,1.)-At).Rotation());
            Lamp->SetIntensity(float(170.*FMath::Pow(2.,-double(Camera->PostProcessSettings.AutoExposureBias))));
            Lamp->SetVisibility(true);
        }
        break;
    }
    default: {
        // Over the land, down to where he stands.
        if(Heavens.Show[0]) Heavens.Show[0]->SetVisibility(false);
        const Pose& P=Game.Player();
        const FVector Me(P.x,P.y,P.z);
        const double Far=FMath::Pow(1.-K,1.6);
        Eye=Me+FVector(-FMath::Cos(P.yaw)*(4.+700.*Far),-FMath::Sin(P.yaw)*(4.+700.*Far)+260.*Far,1.9+230.*Far); Aim=Me+FVector(FMath::Cos(P.yaw)*30.*K,FMath::Sin(P.yaw)*30.*K,1.4);
        Lens2=64.;
        break;
    }
    }
    PhotoEye=Eye*100.; PhotoAim=Aim*100.;
    Control Still;
    Game.Step(Still,Dt);
    UpdateWorld(Dt);
    Camera->SetWorldLocationAndRotation(PhotoEye,(PhotoAim-PhotoEye).Rotation());
    Camera->SetFieldOfView(float(Lens2));
}

// ---------------------------------------------------------------- photographs for the tests
// The keys behind a line of the shot list put him, the story or a screen in any state.
void AIslandPilot::StageShot(Control& Input,bool First,TFunctionRef<double(const TCHAR*,double)> Tune)
{
    const auto Has=[&](const TCHAR* Key) { return Tune(Key,-1.e9)>-1.e8; };
    static double Depth=0., X=0., Y=0.;
    // keep=1 goes on where the line before it stopped, with one thing more: another ride, a menu, a jump.
    const bool Keep=Has(TEXT("keep"));
    // hud=0 leaves the glass empty, to weigh what the drawing on it costs.
    if(First) if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->MyHUD) PC->MyHUD->bShowHUD=Tune(TEXT("hud"),1.)>.5;
    // px=,py= holds the hand of the mouse on the map, mapo= stops it while it unrolls.
    if(bMap && Has(TEXT("px"))) { Pointer=FVector2D(Tune(TEXT("px"),0.),Tune(TEXT("py"),0.)); PointerAge=0.; }
    if(bMap && Has(TEXT("mapo"))) Globe.Open=FMath::Min(Globe.Open,Tune(TEXT("mapo"),1.));
    if(First && Keep) {
        if(Has(TEXT("swap"))) { Game.Summon(int(Tune(TEXT("swap"),1.))); UpdateWorld(0.); }
        if(Has(TEXT("hop"))) { const Spot& To=Atlas->Spots()[size_t(FMath::Clamp(int(Tune(TEXT("hop"),0.)),0,int(Atlas->Spots().size())-1))]; const FVector Pin=Lore.Pin; const bool Led=Lore.bPin;
            FPlace At; At.X=To.x; At.Y=To.y; At.Trip=To.trip; JumpTo(At); Lore.bPin=Led; Lore.Pin=Pin; }
        if(Has(TEXT("menu"))) {
            const int Which=int(Tune(TEXT("menu"),0.));
            if(Which==0) { bMap=bHelp=false; if(bDress) CloseWardrobe(); if(bGarage) BrowseGarage(0.,0,0,false,false,true); }
            else if(Which==1) OpenMap(); else if(Which==2) bHelp=true; else if(Which==3) OpenGarage(); else if(Which==4) OpenWardrobe(false);
        }
    }
    if(First && !Keep) {
        if(Contest.Active()) Contest.Quit(Game);
        if(bDress) CloseWardrobe();
        bMap=bFilm=bStory=bTitle=false; Intro.Stage=5;
        Lore.Banners.Reset(); Lore.WordsTime=0.; Lore.bPin=false;
        // asis=1 leaves him exactly as he came out of the start, as when the game is really played. The clothes that every film gave
        // him first, put on again what the start had forgotten: nobody saw that he stood still while he ran.
        const bool bAsIs=Tune(TEXT("asis"),0.)>0.;
        if(!bAsIs) Saga=island::Saga();
        if(Tune(TEXT("story"),0.)>0. || Has(TEXT("quest"))) bStory=true;
        Saga.started=true;
        if(!bAsIs) {
        Saga.look.name="Superheld";
        Saga.done=uint32(Tune(TEXT("done"),1.));
        Saga.xp=Saga::PointsFor(int(Tune(TEXT("level"),3.)))+40; Lore.Shown=Saga.xp;
        Saga.seen=0x35c7a1u; Saga.far={0x9a41c3e5ull,0x2c35ull};
        Saga.look.head=int(Tune(TEXT("head"),0.)); Saga.look.outfit=int(Tune(TEXT("outfit"),0.)); Saga.look.hat=int(Tune(TEXT("hat"),0.));
        Saga.look.skin=int(Tune(TEXT("skin"),1.)); Saga.look.hair=int(Tune(TEXT("hair"),1.)); Saga.look.top=int(Tune(TEXT("top"),0.));
        }
        if(Has(TEXT("atx"))) {
            X=Tune(TEXT("atx"),0.); Y=Tune(TEXT("aty"),0.); Depth=Tune(TEXT("swim"),-1.);
            if(Has(TEXT("model"))) Game.Summon(int(Tune(TEXT("model"),1.)));
            if(Has(TEXT("lot"))) Game.SetActiveForTest(Vehicle(int(Tune(TEXT("lot"),0.))));      // one of the rides that stand about
            // binnen=1: from his own seat; kijk= and kijkz= how far he looks round and up, in radians.
            for(bool& b:OwnSeat.wish) b=Tune(TEXT("binnen"),0.)>0.;
            OwnEyes.wish=Tune(TEXT("ogen"),0.)>0.;                 // ogen=1: on foot through his own eyes
            MateTest=int(Tune(TEXT("mee"),0.));                    // mee=1..3: as if a friend drives and he sits on that place beside or behind him
            if(Has(TEXT("seat"))) Game.SetActiveForTest(Vehicle(int(Tune(TEXT("seat"),0.))));      // a ride that stands in the world, by number
            Pose& P=Game.fleet[Game.active];
            P=Pose(); P.x=X; P.y=Y; P.yaw=Tune(TEXT("yaw"),0.); P.z=Depth>=0.?-1.-Depth:Tune(TEXT("atz"),Game.Sailing()?Afloat:Game.Floor(X,Y,FMath::Max(0.,Surface(X,Y))+1.));
            if(const int k=int(Tune(TEXT("buiten"),0.))-1;k>=0 && Buiten.Folk.Num()) { const auto& Who=Folk[k<100?Buiten.Folk[FMath::Min(k,Buiten.Folk.Num()-1)]:Buiten.Kites[FMath::Min(k-100,Buiten.Kites.Num()-1)].Who]; const double Far=Tune(TEXT("ver"),4.2),Turn=FMath::DegreesToRadians(Who.Heading)+Tune(TEXT("schuin"),0.); P.x=X=Who.Home.X+FMath::Cos(Turn)*Far; P.y=Y=Who.Home.Y+FMath::Sin(Turn)*Far; P.z=Game.Floor(X,Y,Who.Z+1.); P.yaw=Turn+PI; }      // buiten=1..: before somebody on a rug, 101..: before a kite
            if(const int k=int(Tune(TEXT("artiest"),0.))-1;k>=0 && k<Artiesten.All.Num()) { const auto& Who=Artiesten.All[k]; const double Far=Tune(TEXT("ver"),5.2),Turn=Who.Yaw+Tune(TEXT("schuin"),0.); P.x=X=Who.At.X+FMath::Cos(Turn)*Far; P.y=Y=Who.At.Y+FMath::Sin(Turn)*Far; P.z=Game.Floor(X,Y,Who.At.Z+1.); P.yaw=Turn+PI; }      // artiest=1..6: before one of the artists on the squares (IslandArtiestPlek.inl)
            if(Depth>=0.) { Game.SetActiveForTest(Foot); Game.fleet[Foot]=P; Game.swim=true; }
            if(Has(TEXT("model")) && Game.Shifter()) {
                // The flying car, on its wheels, on the water or up in the air.
                if(Has(TEXT("fly"))) { P.z+=Tune(TEXT("fly"),20.); P.speed=Tune(TEXT("speed"),50.); Game.TakeOff(); Game.fleet[Game.active].bank=Tune(TEXT("bank"),0.); }
                else { const double Pace=Tune(TEXT("speed"),0.); Game.SetActiveForTest(Game.active); Game.fleet[Game.active].speed=Pace; }
            }
            // In a car the camera follows the slope of the road, unless the line says how it looks.
            ViewYaw=P.yaw; ViewPitch=Tune(TEXT("pitch"),-.146); CameraWait=Has(TEXT("pitch")) || Game.active==Foot?9.:0.;
            if(!bPhoto) UpdateWorld(0.);
        }
        if(Has(TEXT("pak"))) HeldProef(int(Tune(TEXT("pak"),0.)),int(Tune(TEXT("pakverf"),0.)),Tune(TEXT("pakt"),9.));      // in one of his three suits: which set of colours, and how far its show is
        if(Has(TEXT("tocht"))) TochtProef(int(Tune(TEXT("tocht"),0.)),Tune(TEXT("ts"),0.));      // in the middle of a ride of the long adventure
        if(Has(TEXT("work"))) { Game.yards.Restart(Game); Game.yards.turn.fill(int(Tune(TEXT("work"),0.))); Game.yards.arm.kind=Work::Of(Game.Ride()); Game.yards.arm.load=int(Tune(TEXT("load"),0.)); for(int i=0;i<FMath::Min(Game.yards.arm.load,int(Work::Rounds));i++) { auto& B=Game.yards.bales[size_t(i)]; B.state=Work::Bale::Aboard; B.slot=i; B.pop=1.; } }      // which job is next
        if(Tune(TEXT("rest"),0.)>0.) Saga.Rest(true,Game);        // the story waits
        if(Has(TEXT("quest"))) { Saga.Start(int(Tune(TEXT("quest"),0.)),Game); if(const int To=int(Tune(TEXT("goal"),0.)); To>0) Saga.Skip(Game,To); }
        bPad=Tune(TEXT("pad"),0.)>0.;                          // as with a controller in his hands
        if(Has(TEXT("race"))) Contest.Begin(Game,Arena(int(Tune(TEXT("race"),0.))),int(Tune(TEXT("laps"),2.)),.45);
        if(Has(TEXT("map"))) {
            OpenMap(); Globe.Zoom=Globe.ZoomAim=Tune(TEXT("map"),1.);
            if(Has(TEXT("mapx"))) Globe.Middle=Globe.Aim=FVector2D(Tune(TEXT("mapx"),0.),Tune(TEXT("mapy"),0.));
            if(Has(TEXT("pick"))) PickPlace(int(Tune(TEXT("pick"),0.)),true);
        }
        if(Has(TEXT("shop"))) { OpenGarage(); const int At=Shelf.Find(int(Tune(TEXT("shop"),1.))); if(At>=0) ShelfIndex=At; ShowGarageRide(); }
        if(Has(TEXT("dress"))) { OpenWardrobe(Tune(TEXT("first"),0.)>0.); Wardrobe.Tab=int(Tune(TEXT("dress"),0.)); }
        if(Has(TEXT("title"))) { bTitle=true; OpenTitle(false); DropTitle(); Intro.Age=Tune(TEXT("title"),0.); }
        if(Has(TEXT("film"))) { BeginFilm(); Cinema.Shot=int(Tune(TEXT("film"),0.))-1; Cinema.Time=99.; }
        if(Has(TEXT("banner"))) {
            const int Sort=int(Tune(TEXT("banner"),0.));
            static const TCHAR* Titles[]={TEXT("Vliegles"),TEXT("LEVEL 4"),TEXT("STER-STUK!"),TEXT("Schateiland"),TEXT("BIJNA!"),TEXT("VRIJ SPELEN!"),TEXT("SNEEUW WEG!")};
            static const TCHAR* Unders[]={TEXT("Vliegen"),TEXT("Durfal   Nieuw: Superheld"),TEXT("2 van de 6"),TEXT("Nieuwe plek ontdekt!"),TEXT("Probeer het nog een keer!"),TEXT("Het verhaal wacht op jou"),TEXT("Kerst is uit")};
            Banner(Sort,Titles[Sort],Unders[Sort],Sort==1?4:Sort>4?0:2,30.); Lore.Confetti=Sort<3?3.:0.;
        }
        if(Has(TEXT("say"))) SpeakUp(Who(int(Tune(TEXT("say"),1.))),TEXT("Ahoi! Ik ben opa Kees, van de vuurtoren. Wat fijn dat je er bent! Ik heb jouw hulp nodig."),TEXT("geen"));
        // The other trains keep out of the picture: one left from the picture before would stand in this one.
        const auto KeepClear=[&](int Which) {
            const double Here=Game.rail.trains[Which].s;
            for(int Other=0;Other<TrainCount;Other++) if(Other!=Which && !Has(*FString::Printf(TEXT("t%d"),Other))) { island::Train& Aside=Game.rail.trains[Other]; if(FMath::Min(RailAhead(Aside.s,Here),RailAhead(Here,Aside.s))<900.) { Aside.s=FMath::Fmod(Here+RailLength()*(.3+.13*Other),RailLength()); Aside.stop=-1; } }
        };
        // train=k puts him in train k (cab=1: in the cab), trains=s moves that train along the line first.
        if(Has(TEXT("train"))) {
            const int K=FMath::Clamp(int(Tune(TEXT("train"),0.)),0,TrainCount-1);
            island::Train& Ride=Game.rail.trains[K];
            if(Has(TEXT("trains"))) Ride.s=Tune(TEXT("trains"),Ride.s);
            KeepClear(K);
            Ride.speed=Tune(TEXT("speed"),0.); Ride.stop=-1; Ride.dwell=0.;
            Game.SetActiveForTest(Foot);
            Game.rail.aboard=K; Game.rail.cab=Tune(TEXT("cab"),0.)>0.; Game.rail.seat=Game.rail.cab?Ride.Cab():Ride.Engine()+12.; Game.rail.look=0.;
            Game.fleet[Foot]=Game.rail.Seat();
            ViewYaw=Game.fleet[Foot].yaw+Tune(TEXT("turn"),0.); ViewPitch=Tune(TEXT("pitch"),-.146); CameraWait=9.;
            if(Tune(TEXT("in"),0.)>0.) RailSeatKey(true,true);       // in=1: from his own seat
        } else if(Has(TEXT("trains"))) Game.rail.trains[0].s=Tune(TEXT("trains"),0.);
        // ogen=1 also on the fair and on a dinosaur. raket=h: in the rocket, so high (0: it counts down, `count` seconds left); with ogen=0 from outside.
        OwnPerch.wish[0]=OwnPerch.wish[1]=Tune(TEXT("ogen"),0.)>0.; OwnPerch.wish[2]=Tune(TEXT("ogen"),1.)>0.;
        if(Has(TEXT("raket"))) {
            Spaceport& Port=Game.space; Game.SetActiveForTest(Foot); Port.trip=Spaceport::Grounded;
            Port.aboard=Port.suit=true; Port.height=Tune(TEXT("raket"),0.); Port.stage=Port.height>0.?Spaceport::Rising:Spaceport::Counting;
            Port.clock=Port.height>0.?12.:Tune(TEXT("count"),8.); Port.speed=Port.height>0.?FMath::Min(300.,20.+Port.height*.09):0.;
        }
        // vlucht=t: the rocket left t seconds ago without him; landt=t: its body comes down to the arms, t seconds on; kleur=k the colour of its smoke;
        // vriend=1: a friend sits in it (raket) or comes home (capsuleziet=t) while he looks on.
        if(Has(TEXT("muts"))) {
            Spaceport& Port=Game.space; Port.hat=FMath::Clamp(int(Tune(TEXT("muts"),0.)),0,6);
            if(!Has(TEXT("raket")) && !Has(TEXT("vlucht")) && !Has(TEXT("landt"))) { Port.trip=Spaceport::Grounded; Port.aboard=false; Port.stage=Spaceport::Waiting; Port.made=Spaceport::Building; Port.clock=Spaceport::Rest; Port.height=Port.speed=0.; Port.apart=-1.; }      // it stands there to wear it
        }
        if(Has(TEXT("kleur"))) Game.space.smoke=FMath::Clamp(int(Tune(TEXT("kleur"),0.)),0,5);
        if(Has(TEXT("vlucht")) || Has(TEXT("landt"))) {
            Spaceport& Port=Game.space; Port.trip=Spaceport::Grounded; Port.aboard=false; const bool bUp=Has(TEXT("vlucht")); const double At=Tune(bUp?TEXT("vlucht"):TEXT("landt"),6.);
            Port.stage=bUp?Spaceport::Rising:Spaceport::Landing; Port.clock=At; Port.made=Spaceport::Building; Raket.bColumn=false; double Ago=0.;
            if(bUp) { Spaceport::Climb(At,Port.height,Port.speed); for(double High=0.,Fast=0.;Ago<At && High<Spaceport::SideOff;Ago+=.05) Spaceport::Climb(Ago,High,Fast); Port.apart=Port.height>Spaceport::SideOff?At-Ago:-1.; } else Port.apart=99.;
        }
        // zeilen=<bits>: which sails of the marina stand. feest=t: t seconds into its feast. eend=t: he sits in the duck, t seconds on its way through the wash.
        if(Has(TEXT("zeilen"))) Game.werf.jachten.Hang(unsigned(FMath::Clamp(int(Tune(TEXT("zeilen"),0.)),0,4095)));
        if(Has(TEXT("feest"))) Game.werf.jachten.party=Tune(TEXT("feest"),0.);
        // wind=k: the wind hall blows k hard; windin=t: he floats in it since t seconds; windsirene=t: the siren sounds since t seconds (from 2.6 on he is blown out).
        if(Has(TEXT("wind")) || Has(TEXT("windin")) || Has(TEXT("windsirene"))) {
            auto& Q=Game.werf.wind; Q.power=FMath::Clamp(int(Tune(TEXT("wind"),2.)),1,4);
            if(Has(TEXT("windin")) && !Q.gone) { Game.SetActiveForTest(Foot); auto& P=Game.fleet[Foot]; P.x=Windhal::CX; P.y=Windhal::CY+Windhal::R+1.5; P.z=Windhal::Floor; P.yaw=-.5*PI; P.speed=0.; Game.airborne=false; Q.in=false; Game.werf.on=Werf::None; if(Q.Near(Game)==Windhal::Offer::In && Q.Use(Game,Game.werf)) { Game.werf.on=Werf::Blown; Game.werf.since=5.; const double In=Tune(TEXT("windin"),3.); Q.now=Game.werf.clock; for(double S=0.;S<In;S+=1./60.) Q.Step(Game,Game.werf,Control{},1./60.); } }
            if(Has(TEXT("windsirene"))) { Q.power=4; Q.fired=Game.werf.clock-Tune(TEXT("windsirene"),1.); }
        }
        // zoefneus, zoefvleugel, zoefromp, zoefstaart=k: which kind each part of the little plane is (0 itself, 1 shark, 2 bee, 3 dragon, 4 robot, 5 ice cream); zoefwissel=s: they were put on s seconds ago.
        for(int i=0;i<4;i++) { static const TCHAR* const Bits[]={TEXT("zoefneus"),TEXT("zoefvleugel"),TEXT("zoefromp"),TEXT("zoefstaart")}; if(Has(Bits[i])) { Game.werf.zwaai.parts[size_t(i)]=uint8(FMath::Clamp(int(Tune(Bits[i],0.)),0,5)); Game.werf.zwaai.swapped[size_t(i)]=Tune(TEXT("zoefwissel"),99.); } }
        // zoef=t: he waves on the yellow dot and the plane flies since t seconds (below zero: it stands before him, his arms say 1 away, 2 here, 3 left, 4 right: zoef=-1 ...); zoefin=t: he sits in it. truc=k: which trick.
        if(Has(TEXT("zoef")) || Has(TEXT("zoefin"))) {
            auto& Zoef=Game.werf.zwaai; const bool bIn=Has(TEXT("zoefin")); const double At=Tune(bIn?TEXT("zoefin"):TEXT("zoef"),0.); Game.SetActiveForTest(Foot); Game.werf.on=bIn?Werf::Zoef:Werf::None; Game.werf.since=5.; Zoef.place=0; Zoef.mine=!bIn; Zoef.since=5.;
            auto& P=Game.fleet[Foot]; P.x=Zwaai::SpotX; P.y=Zwaai::SpotY; P.z=Zwaai::Floor; P.yaw=.5*PI; P.speed=0.; Zoef.plane={{Zwaai::HomeX,Zwaai::HomeY-3.,Zwaai::Floor},-.5*PI,0.,0.}; Zoef.prop=1.; Zoef.t=1e6; Zoef.count=FMath::Max(0,int(Tune(TEXT("truc"),0.)));
            if(At>=0.) { Zoef.Start(Game.werf.clock-At); Zoef.t=At; } else { Zoef.arm=Zwaai::Arm(FMath::Clamp(int(-At),0,4)); Zoef.show=true; }
        }
        // poort=k: the gate of water over the runway stands since k seconds (10 more: the coloured one, 20 more: bubbles); langs=1: somebody shoots past the glass of the tower.
        if(Has(TEXT("poort"))) { const double At=Tune(TEXT("poort"),5.); auto& Gate=Game.werf.toren; Gate.count=1+FMath::Clamp(int(At/10.),0,2); Gate.t=FMath::Fmod(At,10.); }
        if(Has(TEXT("langs"))) { auto& Gate=Game.werf.toren; Gate.ducks=0.; Gate.Tell(Toren::Say::Past,Toren::X,Toren::Y-14.,Toren::Deck+4.,1,false); }
        // roei=a: he sits in the dragon boat on the ring of bells, a degrees round from the east; hop=t: so long since it leapt; samenroei=1: somebody beside him.
        if(Has(TEXT("roei"))) {
            auto& Boat=Game.werf.roei; const double A=FMath::DegreesToRadians(Tune(TEXT("roei"),0.)); Game.SetActiveForTest(Foot); Boat.boat={{Roei::RingX+(Roei::RingR+3.2)*FMath::Cos(A),Roei::RingY+(Roei::RingR+3.2)*FMath::Sin(A),Roei::Water},A+PI*.5,0.,0.};
            Boat.v=4.6; Boat.turn=.12; Boat.place=0; Boat.idle=0.; Boat.hop=Tune(TEXT("hop"),9.); Game.werf.on=Werf::Draak; Game.werf.since=5.; for(int i=0;i<8;i++) Boat.rang[size_t(i)]=.1+i*.35;
        }
        // schijn=i: great lamp i burns with picture beeld=k, schijnyaw degrees round and schijnhoog degrees up; schijnmee=j: lamp j as well, with the next picture, and both at the same cloud (they dance since schijndans seconds); schijnin=1: he stands behind lamp i.
        if(Has(TEXT("schijn"))) {
            auto& Q=Game.werf.schijn; const int i=FMath::Clamp(int(Tune(TEXT("schijn"),0.)),0,Schijn::Lamps-1),k=FMath::Clamp(int(Tune(TEXT("beeld"),0.)),0,Schijn::Pictures-1);
            const auto Burn=[&](int Which,int Picture,double Yaw,double Pitch) { auto& L=Q.lamps[size_t(Which)]; L.left=Schijn::Burns; L.lit=1.; L.shown=1.; L.slide=9.; L.picture=Picture; L.his=true; L.yaw=L.toYaw=Yaw; L.pitch=L.toPitch=Pitch; };
            Burn(i,k,FMath::DegreesToRadians(Tune(TEXT("schijnyaw"),0.)),FMath::DegreesToRadians(Tune(TEXT("schijnhoog"),48.)));
            if(Has(TEXT("schijnmee"))) {
                const int j=FMath::Clamp(int(Tune(TEXT("schijnmee"),1.)),0,Schijn::Lamps-1); const auto At=Q.Sky(i); const auto& F=Schijn::Feet[j]; Burn(j,(k+1)%Schijn::Pictures,FMath::Atan2(At.y-F.y,At.x-F.x),FMath::Atan2(At.z-F.z-Schijn::Axle,FMath::Sqrt(FMath::Square(At.x-F.x)+FMath::Square(At.y-F.y))));
                Q.one=FMath::Min(i,j); Q.two=FMath::Max(i,j); Q.together=Tune(TEXT("schijndans"),4.);
            }
            if(Tune(TEXT("schijnin"),0.)>0.) { Game.SetActiveForTest(Foot); Q.mine=i; Q.since=5.; Game.werf.on=Werf::Beam; Game.werf.since=5.; ViewYaw=Q.lamps[size_t(i)].yaw; }
        }
        // aarde=n: the drill has done n layers (9: it is open); aardeplof=k: k flew out of it just now (aardeplofver=1: at the rocket). aardein=s: he falls through the earth, s metres deep; aardevan=1: from the rocket. aardemee=m: a friend m metres ahead of him.
        if(Has(TEXT("aarde")) || Has(TEXT("aardein"))) {
            auto& Deep=Game.werf.aarde; Deep.depth=FMath::Clamp(int(Tune(TEXT("aarde"),9.)),0,Aarde::Layers); Deep.boring=false; Deep.drills=9.;
            if(Has(TEXT("aardeplof"))) Deep.Tell(Aarde::Say::Burst,{Aarde::Ends[int(Tune(TEXT("aardeplofver"),0.))&1].x,Aarde::Ends[int(Tune(TEXT("aardeplofver"),0.))&1].y,Aarde::Ends[int(Tune(TEXT("aardeplofver"),0.))&1].z+Aarde::Rim},FMath::Clamp(int(Tune(TEXT("aardeplof"),0.)),0,8));
            if(Has(TEXT("aardein"))) {
                Game.SetActiveForTest(Foot); Deep.from=int(Tune(TEXT("aardevan"),0.))&1; Deep.t=Aarde::Hop+1.; Deep.s=FMath::Clamp(Tune(TEXT("aardein"),40.),0.,Aarde::Long-2.); Deep.v=Aarde::Pace(Deep.s); Deep.right=.4; Deep.up=-.3; Deep.vr=Deep.vu=0.; Deep.out=-1.; Deep.start={Aarde::Ends[Deep.from].x,Aarde::Ends[Deep.from].y,Aarde::Ends[Deep.from].z};
                Game.werf.on=Werf::Earth; Game.werf.since=5.;
            }
        }
        if(Has(TEXT("eend"))) { auto& Duck=Game.werf.jachten; Game.SetActiveForTest(Foot); Duck.t=Tune(TEXT("eend"),0.); Duck.place=0; Duck.washed=FMath::Max(Duck.washed,1); Game.werf.on=Werf::Eend; Game.werf.since=5.; }
        if(Has(TEXT("capsuleziet"))) { auto& Mate1=Game.space.mates[1]; Mate1.home=Tune(TEXT("capsuleziet"),20.); Mate1.at=Game.werf.clock; Mate1.heard=Game.werf.clock; }
        // fair=k puts him on that ride of the fair (1 De Draak ... 7 the big wheel, 8 the log ride), fairt seconds after he sat down. fair=0: only that much later.
        if(Has(TEXT("fair"))) {
            const auto Which=Park::Ride(FMath::Clamp(int(Tune(TEXT("fair"),1.)),0,int(Park::Rides)-1));
            Control Calm; Game.SetActiveForTest(Foot);
            if(Which!=Park::None) {
                for(int i=0;i<60*150 && Game.fair.on!=Which;i++) { Pose At=Game.fair.Gate(Which); Game.fleet[Foot]=At; Calm.use=i>60*9 && i%60==0; Game.Step(Calm,1./60.); }
                Calm.use=false;
                if(Tune(TEXT("pet"),0.)>0.) { const Pose At=Game.fleet[Foot]; Game.pet.on=true; Game.pet.met=true; Game.pet.Place(Game,At.x,At.y,At.z,At.yaw); }
            }
            for(double T=0.;T<Tune(TEXT("fairt"),1.);T+=1./60.) Game.Step(Calm,1./60.);
            ViewYaw=Game.fleet[Foot].yaw; ViewPitch=-.146;
            if(!bPhoto) UpdateWorld(0.);
        }
        // orbit=t: floating at the space station, t seconds after arriving, at ox/oy/oz from its middle.
        // capsule=t: on the way home in the capsule, t seconds after leaving the station.
        if(Has(TEXT("orbit")) || Has(TEXT("capsule"))) {
            Spaceport& Port=Game.space;
            Game.SetActiveForTest(Foot);
            Pose& Me=Game.fleet[Foot];
            Me=Pose(); Me.x=Spaceport::StationX+Tune(TEXT("ox"),22.); Me.y=Spaceport::StationY+Tune(TEXT("oy"),-14.); Me.z=Spaceport::StationZ+Tune(TEXT("oz"),4.); Me.yaw=Tune(TEXT("yaw"),2.4);
            Port.suit=true;
            Port.trip=Has(TEXT("orbit"))?Spaceport::Floating:Spaceport::Returning;
            Port.tripClock=Has(TEXT("orbit"))?Tune(TEXT("orbit"),10.):Tune(TEXT("capsule"),5.);
            ViewYaw=Me.yaw; ViewPitch=Tune(TEXT("pitch"),-.1); CameraWait=9.;
        }
        // t0..t7=s put that train with its front at s along the line; park=1 keeps them standing there.
        for(int Which=0;Which<TrainCount;Which++) if(const FString Slot=FString::Printf(TEXT("t%d"),Which); Has(*Slot)) {
            island::Train& Placed=Game.rail.trains[Which];
            Placed.s=Tune(*Slot,Placed.s); Placed.stop=-1; Placed.speed=Tune(TEXT("tspeed"),0.);
            Placed.dwell=Tune(TEXT("park"),0.)>0.?90.:0.;
            KeepClear(Which);
            // park=2: at the station there, with its doors open.
            if(Tune(TEXT("park"),0.)>1.) for(int k=0;k<StationCount;k++) if(FMath::Abs(Placed.s-StopMark(k))<60.) { Placed.stop=k; Placed.stood=9.; Placed.s=StopMark(k); }
        }
        if(Has(TEXT("goud"))) for(auto& Heap:Game.rail.gold) Heap=Tune(TEXT("goud"),1.);            // the wagons of the goods trains, so full of gold
        // count=t: the rocket counts down from t, as if the red button was pressed a moment ago.
        if(Has(TEXT("count")) && !Has(TEXT("raket"))) { Game.space.stage=Spaceport::Counting; Game.space.clock=Tune(TEXT("count"),3.); }
        // lcam=1: he has just pressed the red button and stands at it, a moment before ignition, so the launch
        // camera starts at once; the seconds of the shot count from there. Leave the eye empty for it.
        if(Has(TEXT("lcam"))) {
            Game.SetActiveForTest(Foot);
            Pose& Me=Game.fleet[Foot];
            Me=Pose(); Me.x=RocketX+9.; Me.y=RocketY+136.4; Me.z=Ground+.05; Me.yaw=-PI*.5;
            Spaceport& Port=Game.space;
            Port.stage=Spaceport::Waiting; Port.Press(Game); Port.clock=Spaceport::Ignition+.05;
            LaunchCam=-1.; ViewYaw=Me.yaw; CameraWait=9.;
        }
        // Repeat the garage playtest at a specific spot without driving
        // through the entire island. Summon chooses the actual safe position.
        if(Has(TEXT("summon"))) {
            Game.SetActiveForTest(Foot);
            Game.fleet[Foot]={Tune(TEXT("x"),-262.),Tune(TEXT("y"),-34.),Tune(TEXT("z"),Ground),Tune(TEXT("face"),.5)};
            Game.Summon(int(Tune(TEXT("summon"),1.)));
            UpdateWorld(0.);
        }
        bHelp=Has(TEXT("help"));
        SamenStill(Tune);
        // wiel=1: the wheel, 2..9: and he is on that picture; lucht=1: the weather as a row; papa=1: what is behind the gear, 2: all the buttons; taal=1: English, 0: Dutch again.
        WielShut(); bPapa=false; if(Has(TEXT("taal")) && int(Tune(TEXT("taal"),0.))!=taal::Nu()) taal::Volgende();
        if(const int On=int(Tune(TEXT("wiel"),0.)); On>0) { Wiel.Ring.Open({}); Wiel.Ring.pick=On-2; Pointer=Desk*.5; }
        if(Tune(TEXT("lucht"),0.)>0.) { Wiel.bSky=true; Wiel.SkyAge=0.; Focus={EAct::Lucht,SkyNow()}; }
        if(const int Row=int(Tune(TEXT("kast"),0.)); Row>0) { Wiel.bSky=Wiel.bKast=true; Wiel.SkyAge=0.; Focus={EAct::Lucht,19+Row}; }      // his clothes and his suits as a row, and he is on that one
        if(const int Page=int(Tune(TEXT("papa"),0.)); Page>0) { PapaOpen(true); Wiel.Page=Page-1; }
        if(Has(TEXT("pinx"))) { Lore.bPin=true; Lore.Pin=FVector(Tune(TEXT("pinx"),0.),Tune(TEXT("piny"),0.),Tune(TEXT("pinz"),0.)); Lore.PinName=TEXT("RACEBAAN"); }
    }
    if(Depth>=0. && Has(TEXT("swim")) && !Has(TEXT("act"))) {
        // He keeps his depth, and swims on when asked to. With a script of his own (act=) he really swims, and stands up by himself.
        Pose& P=Game.fleet[Foot];
        P.z=FMath::Lerp(P.z,-1.-Depth,.2); Input.viewYaw=P.yaw; CameraWait=9.;
    }
    // beast=k (0 cows, 1 sheep, 2 horses, 3 hens, 4 ducks, nth=: which of them): the camera goes along with that beast, va degrees from its nose, vd metres off, vz up.
    if(Has(TEXT("beast"))) {
        int Left=int(Tune(TEXT("nth"),0.));
        for(const auto& B:Game.herds.all) if(int(B.kind)==int(Tune(TEXT("beast"),0.)) && Left--==0) {
            const double A=B.yaw+FMath::DegreesToRadians(Tune(TEXT("va"),60.)), Far=Tune(TEXT("vd"),4.), Z=B.z;
            bPhoto=true; PhotoAim=FVector(B.x,B.y,Z+Tune(TEXT("vt"),.8))*100.; PhotoEye=FVector(B.x+FMath::Cos(A)*Far,B.y+FMath::Sin(A)*Far,FMath::Max(Z+Tune(TEXT("vz"),1.3),Surface(B.x+FMath::Cos(A)*Far,B.y+FMath::Sin(A)*Far)+.7))*100.;
            if(First) { Game.SetActiveForTest(Foot); const double Off=Tune(TEXT("him"),11.); Pose& P=Game.fleet[Foot]; P=Pose(); P.x=B.x+FMath::Cos(A)*Off; P.y=B.y+FMath::Sin(A)*Off; P.z=Surface(P.x,P.y); P.yaw=A+PI; UpdateWorld(0.); }
            break;
        }
    }
    if(Has(TEXT("kijk")) || Has(TEXT("kijkz"))) { OwnSeat.Look(Game,Tune(TEXT("kijk"),0.)-OwnSeat.headYaw,Tune(TEXT("kijkz"),0.)-OwnSeat.headPitch,false,0.,0.); OwnEyes.Look(Game,0.,(Tune(TEXT("kijkz"),0.)-OwnEyes.pitch)/1.15,0.);
        if(PerchSort>=0) OwnPerch.Look(Tune(TEXT("kijk"),0.)-OwnPerch.headYaw,(Tune(TEXT("kijkz"),0.)-OwnPerch.headPitch)/1.1,0.); }
    Input.go=Tune(TEXT("go"),0.); Input.boost=Tune(TEXT("boost"),0.)>0.;
    if(Has(TEXT("turnto"))) Input.viewYaw=ViewYaw=Tune(TEXT("turnto"),0.);
    // lead=v: he follows the arrows at that speed, and with a minus he goes the wrong way.
    if(const double Pace=Tune(TEXT("lead"),0.); Pace!=0. && Scout.route.Valid()) {
        const Pose& P=Game.Player();
        const double Aim=Pace<0.?P.yaw:FMath::Atan2(Scout.ahead.y-P.y,Scout.ahead.x-P.x), Off=Wrap(Aim-P.yaw), Top=FMath::Abs(Pace)*(FMath::Abs(Off)>.5?.4:1.);
        if(Game.active==Foot) { Input.go=1.; Input.viewYaw=Aim; if(CameraWait<=0.) ViewYaw=Wrap(ViewYaw+Wrap(Aim-ViewYaw)*.1); }
        else { Input.steer=FMath::Clamp(Off*1.8,-1.,1.); Input.go=P.speed<Top?1.:0.; Input.brake=P.speed>Top+3.?.6:0.; }
    }
    // trace=1 writes down what the arrows do, frame by frame; plan=1 everything solid in the world.
    if(Has(TEXT("trace"))) {
        const WayRibbon& R=Ribbons().Ribbon; const Pose& P=Game.Player();
        FString Line=FString::Printf(TEXT("%.3f %d %.2f %.2f %.2f %.3f %.2f turn %.3f card %.3f left %.1f lost %d seen %.2f open %.2f sign %.2f boat %d gap %.0f way %d looks %d plans %d rows"),Game.time,First,P.x,P.y,P.z,P.yaw,P.speed,Lore.Turn,WayHeading(),R.left,R.lost,Lore.Seen,Lore.Open,Ribbons().Sign,Ferries().Boat,Scout.route.gap,Scout.route.possible,Scout.route.looks,Scout.Plans());
        for(const auto& Each:R.rows) if(Each.alpha>.01) Line+=FString::Printf(TEXT(" %.2f:%.2f:%.2f:%.2f:%.2f"),Each.along,Each.x,Each.y,Each.z,Each.alpha);
        FFileHelper::SaveStringToFile(Line+TEXT("\n"),*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Way.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    }
    if(First && Has(TEXT("plan"))) {
        FString Plan;
        for(const auto& B:Game.walls) Plan+=FString::Printf(TEXT("w %.4f %.4f %.4f %.4f %.4f %.4f %d %.5f\n"),B.x,B.y,B.halfX,B.halfY,B.top,FMath::Max(-999.,B.low),int(B.deck),B.turn.angle);
        for(const auto& B:Game.stairs) Plan+=FString::Printf(TEXT("s %.4f %.4f %.4f %.4f %.4f %.4f %.4f\n"),B.x0,B.y0,B.z0,B.x1,B.y1,B.z1,B.half);
        for(const auto& B:Game.basins) Plan+=FString::Printf(TEXT("b %.4f %.4f %.4f %.4f %.4f %.4f\n"),B.x,B.y,B.halfX,B.halfY,B.level,B.depth);
        for(const auto& C:Game.chutes) { Plan+=FString::Printf(TEXT("c %s %d %.3f %d %d"),UTF8_TO_TCHAR(C.id),int(C.lift),C.speed,int(C.called),int(C.line.size())); for(const auto& W:C.line) Plan+=FString::Printf(TEXT(" %.4f %.4f %.4f"),W.x,W.y,W.z); Plan+=TEXT("\n"); }
        for(int i=1;i<VehicleCount;i++) if(Game.present[i]) Plan+=FString::Printf(TEXT("v %d %d %.3f %.3f %.3f %.3f\n"),i,Game.model[i],Game.fleet[i].x,Game.fleet[i].y,Game.fleet[i].z,Game.fleet[i].yaw);
        for(const auto& N:Game.spots) Plan+=FString::Printf(TEXT("n %s %.3f %.3f %.3f %.3f\n"),UTF8_TO_TCHAR(N.id),N.x,N.y,N.z,N.reach);
        for(int i=0;i<Lore.Circles.Num();i++) { const FVector At=Lore.Circles[i]->GetRelativeLocation()*.01; Plan+=FString::Printf(TEXT("r %d %.3f %.3f %.3f\n"),Lore.CircleJob[i],At.X,At.Y,At.Z); }
        FFileHelper::SaveStringToFile(Plan,*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Plan.txt")));
    }
    if(Contest.stage==Contest::Running && Tune(TEXT("go"),0.)>0.) {
        // Keep to the line by itself, so that a race can be photographed.
        const Pose& P=Game.Player();
        const auto Ahead=Contest.Line().At(Contest.along+10.+FMath::Abs(P.speed)*.7);
        Input.steer=FMath::Clamp(Wrap(FMath::Atan2(Ahead.y-P.y,Ahead.x-P.x)-P.yaw)*3.,-1.,1.);
        const auto Far=Contest.Line().At(Contest.along+30.+FMath::Abs(P.speed)*1.6);
        if(FMath::Abs(P.speed)>FMath::Sqrt(11./FMath::Max(.002,FMath::Abs(Far.bend)))) { Input.go=0.; Input.brake=.7; }
    }
}
