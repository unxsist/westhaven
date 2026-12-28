// Life in his own house and on the cruise ship: doors that open for him, lamps that only burn
// where he is, lifts, the big wheel, and everything he can do there with one button.
#include "IslandTaal.h"
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "IslandTownsfolk.inl"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace
{
// What the button does at a place, and the line the guide says when he first stands there.
struct FDeed { const char* Id; const TCHAR* Words; const TCHAR* Said; };
constexpr FDeed Deeds[]={
    {"bed",TEXT("Slapen"),TEXT("huis_bed")},
    {"kleedkast",TEXT("Verkleden"),TEXT("huis_kleedkast")},
    {"pakken",TEXT("Held worden!"),nullptr},
    {"garage",TEXT("Kies een auto"),TEXT("huis_garage")},
    {"tv",TEXT("Televisie"),TEXT("huis_tv")},
    {"koelkast",TEXT("Smullen!"),TEXT("huis_koelkast")},
    {"arcade",TEXT("Karten!"),TEXT("huis_arcade")},
    {"racestoel",TEXT("Racen!"),TEXT("huis_racestoel")},
    {"piano",TEXT("Muziek!"),TEXT("huis_piano")},
    {"telescoop",TEXT("Kijken"),TEXT("huis_telescoop")},
    {"bad",TEXT("In bad!"),TEXT("huis_bad")},
    {"geheim",TEXT("Schat!"),TEXT("huis_geheim")},
    {"trampoline",nullptr,TEXT("huis_trampoline")},
    {"zwembad",nullptr,nullptr},
    {"zwemdier",TEXT("Klim erop!"),nullptr},
    {"kussens",TEXT("Kussengevecht!"),nullptr},
    {"boomhut",nullptr,TEXT("huis_boomhut")},
    {"prijzenkast",nullptr,TEXT("huis_prijzen")},
    {"hal",nullptr,TEXT("huis_hal")},
    {"aquarium",TEXT("Voeren!"),TEXT("huis_aquarium")},
    {"glijbaan",nullptr,TEXT("huis_glijbaan")},
    {"helidek",nullptr,TEXT("huis_helikopter")},
    {"strand",nullptr,TEXT("huis_strand")},
    {"drumstel",TEXT("Drummen!"),nullptr},
    {"fontein",TEXT("Doe een wens"),TEXT("huis_fontein")},
    {"bbq",TEXT("Smullen!"),nullptr},
    {"kampvuur",TEXT("Smullen!"),TEXT("huis_kampvuur")},
    {"bubbelbad",TEXT("Bubbels!"),nullptr},
    {"minigolf",TEXT("Golfen!"),nullptr},
    {"tafelvoetbal",TEXT("Spelen!"),nullptr},
    {"airhockey",TEXT("Spelen!"),nullptr},
    {"voetbal",TEXT("Juichen!"),TEXT("huis_voetbal")},
    {"voordeur",nullptr,TEXT("huis_welkom")},
    {"kade",nullptr,TEXT("schip_kade")},
    {"entree",nullptr,TEXT("schip_welkom")},
    {"topdek",nullptr,TEXT("schip_topdek")},
    {"ijswinkel",TEXT("Nog een bolletje!"),TEXT("schip_ijsje")},
    {"sapbar",TEXT("Drinken"),TEXT("schip_sap")},
    {"speelgoed",TEXT("Ballon!"),nullptr},
    {"theater",TEXT("Optreden!"),nullptr},
    {"grijper",TEXT("Grijpen!"),nullptr},
    {"speelkast",TEXT("Spelen!"),nullptr},
    {"etalage",TEXT("Zing maar!"),nullptr},
    {"fotohokje",TEXT("Op de foto!"),nullptr},
    {"periscoop",TEXT("Onder water kijken"),nullptr},
    {"podium",TEXT("Optreden!"),TEXT("schip_podium")},
    {"draaimolen",TEXT("Draaimolen!"),TEXT("schip_draaimolen")},
    {"reuzenrad",TEXT("Reuzenrad!"),TEXT("schip_reuzenrad")},
    {"duiktoren_3",nullptr,TEXT("schip_duiken")},
    {"duiktoren_10",nullptr,TEXT("schip_hoog")},
    {"brug",nullptr,TEXT("schip_brug")},
    {"kapitein",TEXT("Praten"),TEXT("schip_kapitein")},
    {"stuurwiel",TEXT("Sturen!"),TEXT("schip_stuur")},
    {"scheepshoorn",TEXT("Toeteren!"),TEXT("schip_hoorn")},
    {"klimmuur",TEXT("Klimmen!"),nullptr},
    {"surfen",TEXT("Surfen!"),nullptr},
    {"schaken",TEXT("Schaakfeest!"),nullptr},
    {"sportveld",TEXT("Gooi maar!"),nullptr},
    {"feestknop",TEXT("Feest!"),nullptr},
    {"uitkijk",TEXT("Kijken"),nullptr},
    {"koepel",TEXT("Kijken"),nullptr},
    // Winter and Christmas (IslandKerst.cpp).
    {"kerst_klok",TEXT("Luiden!"),nullptr},
    {"kerst_post",TEXT("Brief posten"),TEXT("kerst_post")},
    {"kerst_choco",TEXT("Warme choco!"),nullptr},
    {"kerst_oliebol",TEXT("Oliebol!"),nullptr},
    {"kerst_bal",TEXT("Kerstbal!"),nullptr},
    {"kerst_speelgoed",TEXT("Uitproberen!"),nullptr},
    {"kerst_koek",TEXT("Proeven!"),nullptr},
    {"kerst_boom",TEXT("Lichtjes!"),nullptr},
    {"kerst_kamer",TEXT("Lichtjes!"),nullptr},
    {"kerst_pakje",TEXT("Pakjes!"),nullptr},
    {"kerst_vuurwerk",TEXT("Aansteken!"),nullptr},
    // The castle (IslandPlekCastle.cpp).
    {"troon",TEXT("Zitten"),nullptr},
    {"kasteelvlag",TEXT("Vlag hijsen!"),nullptr},
    {"piratenroer",TEXT("Sturen!"),nullptr},
    {"scheepsbel",TEXT("Bel luiden!"),nullptr},
    {"piratenkist",TEXT("Schatkist open!"),nullptr},
    {"misthoorn",TEXT("Toeteren!"),nullptr},
    {"loodsmotor",TEXT("Motor aan!"),nullptr},
    // The hall of the airport (IslandWerfShow.cpp).
    {"halbalie",TEXT("Inchecken!"),nullptr},
    {"halkijker",TEXT("Kijken!"),nullptr},
    {"halijs",TEXT("IJsje!"),nullptr},
    {"schiptoeter",TEXT("Toeteren!"),nullptr},
    {"schipkijker",TEXT("Kijken!"),nullptr},
    {"bakeend",TEXT("Eendjes!"),nullptr},
    {"halband",TEXT("Koffer erop!"),nullptr},
    // The launch centre (IslandRaketShow.cpp).
    {"rookkleur",TEXT("Kleur kiezen!"),nullptr},
    {"raketverf0",TEXT("Verven!"),nullptr},
    {"raketverf1",TEXT("Verven!"),nullptr},
    {"raketverf2",TEXT("Verven!"),nullptr},
    {"raketverf3",TEXT("Verven!"),nullptr},
    {"raketverf4",TEXT("Verven!"),nullptr},
    {"raketmuts",TEXT("Andere muts!"),nullptr},
    {"vluchtkoek",TEXT("Koekje!"),nullptr},
    {"dakkijker",TEXT("Kijken!"),nullptr},
    {"torenboog",TEXT("Waterboog!"),nullptr},
    {"torenradio",TEXT("Roepen!"),nullptr},
    {"torenkijker",TEXT("Kijken!"),nullptr},
    {"schotel",TEXT("Luisteren!"),nullptr},
    {"kussen",TEXT("Springen!"),nullptr},
    {"boorknop",TEXT("Boren!"),nullptr},
    {"kasteelput",TEXT("Doe een wens"),nullptr},
    {"draak",TEXT("Aaien"),nullptr},
    // The stadium (IslandStadionHuis.cpp).
    {"stadion_hendel",TEXT("Andere avond!"),nullptr},
    {"stadion_trommel",TEXT("Trommelen!"),nullptr},
    {"stadion_nummer",TEXT("Ander nummer!"),nullptr},
    {"stadion_beker",TEXT("Juichen!"),nullptr},
    {"stadion_hemd",TEXT("Shirt aan!"),nullptr},
    {"stadion_handschoen",TEXT("Keepen!"),nullptr},
    {"stadion_ander",TEXT("Andere team!"),nullptr},
    {"stadion_friet",TEXT("Frietje!"),nullptr},
    {"stadion_ijs",TEXT("IJsje!"),TEXT("schip_ijsje")},
    // His own house (IslandThuis.cpp).
    {"raketlamp",TEXT("Lampje!"),nullptr},
    {"treintje",TEXT("Tuut tuut!"),nullptr},
    {"bakken",TEXT("Taart bakken!"),nullptr},
    {"pannenkoek",TEXT("Pannenkoeken!"),nullptr},
    {"boekdeur",TEXT("Trek aan het boek!"),nullptr},
    {"popcorn",TEXT("Popcorn!"),nullptr},
    {"bioscoop",TEXT("Film kijken!"),nullptr},
    {"machine",TEXT("Volle kracht!"),nullptr},
    {"hondenbak",TEXT("Brokjes!"),nullptr},
    {"wc",TEXT("Doortrekken!"),nullptr},
    {"bliep",TEXT("Hoi Bliep!"),nullptr},
    {"album",TEXT("Fotoboek!"),nullptr},
    // The bridges (IslandBruggen.h).
    {"schelpbel",TEXT("Tik op de parel!"),nullptr},
    {"wadbel_a",TEXT("Bel luiden!"),nullptr},
    {"wadbel_b",TEXT("Bel luiden!"),nullptr},
    {"klaphendel_a",TEXT("Brug open!"),nullptr},
    {"klaphendel_b",TEXT("Brug open!"),nullptr},
    {"boogbel_a",TEXT("Bel luiden!"),nullptr},
    {"boogbel_b",TEXT("Bel luiden!"),nullptr},{"incheck",TEXT("Koffer erbij!"),nullptr},{"zeeraam",TEXT("Tik tik!"),nullptr},{"giraf",TEXT("Hoe hoog?"),nullptr},{"wereld",TEXT("Tuut tuut!"),nullptr},
    {"rivierhendel_0",TEXT("Zwemwedstrijd!"),nullptr},
    {"rivierhendel_1",TEXT("Zwemwedstrijd!"),nullptr},
    {"rivierhendel_2",TEXT("Zwemwedstrijd!"),nullptr},
    {"rivierhendel_3",TEXT("Zwemwedstrijd!"),nullptr},
    {"rivierhendel_4",TEXT("Zwemwedstrijd!"),nullptr},
};
const FDeed* DeedOf(const char* Id)
{
    for(const FDeed& D:Deeds) if(!FCStringAnsi::Strcmp(D.Id,Id)) return &D;
    return nullptr;
}
// Two songs everybody knows, as steps above the first note. -99 is a rest.
constexpr int Songs[2][34]={
    {0,0,7,7,9,9,7,-99,5,5,4,4,2,2,0,-99,7,7,5,5,4,4,2,-99,0,0,7,7,9,9,7,-99,0,-99},
    {0,2,4,0,0,2,4,0,4,5,7,-99,4,5,7,-99,7,9,7,5,4,0,7,9,7,5,4,0,0,-5,0,-99,0,-99}};
}

const TCHAR* AIslandPilot::NookWords(int Index) const
{
    if(Index<0 || Index>=int(Game.spots.size())) return nullptr;
    const char* const Id=Game.spots[Index].id;
    // The ship at the quay waits for him: from the lobby and at the wheel she can sail.
    if(!FCStringAnsi::Strcmp(Id,"entree")) return Game.voyage.stage==Voyage::Moored?TEXT("Varen!"):nullptr;
    if(!FCStringAnsi::Strcmp(Id,"stuurwiel") && Game.voyage.stage==Voyage::Moored) return TEXT("Varen!");
    const FDeed* D=DeedOf(Id);
    return D?D->Words:nullptr;
}

void AIslandPilot::UseNook(int Index)
{
    if(Index<0 || Index>=int(Game.spots.size())) return;
    const Spot3& N=Game.spots[Index];
    const FName Id(N.id);
    const FVector At(N.x,N.y,N.z);
    auto& Life=HomeLife;
    const auto Is=[&](const TCHAR* Name) { return Id==FName(Name); };
    const auto Scatter=[&](int Count,FLinearColor Tint,EIslandMask Shape,double Up,double Size,double Lasts,double Fall) {
        for(int i=0;i<Count;i++)
            Effects.Emit(At+FVector(FMath::Cos(N.yaw),FMath::Sin(N.yaw),0.)*.9+FVector(Effects.Random.FRandRange(-.5f,.5f),Effects.Random.FRandRange(-.5f,.5f),1.),
                FVector(Effects.Random.FRandRange(-1.f,1.f),Effects.Random.FRandRange(-1.f,1.f),Up*Effects.Random.FRandRange(.5f,1.2f)),Tint,Shape,Lasts,Size,.1,Fall,Effects.Random.FRandRange(-4.f,4.f));
    };
    if(KerstNook(Id,N) || ThuisNook(Id,N)) return;
    if(Is(TEXT("bed"))) {}                                                         // he lies down: IslandSlaap.cpp
    else if(Is(TEXT("kleedkast"))) OpenWardrobe(false);
    else if(Is(TEXT("pakken"))) KastOpen();              // the three suits: IslandHeldKast.cpp
    else if(Is(TEXT("garage"))) OpenGarage();
    else if(Is(TEXT("arcade"))) { if(Contest.Begin(Game,Arena::Oval,2,.3)) Sounds.Play(ESound::chime_win,.5); }
    else if(Is(TEXT("racestoel"))) { if(Contest.Begin(Game,Arena::Grand,2,.4)) Sounds.Play(ESound::chime_win,.5); }
    else if(Is(TEXT("tv"))) { Life.Channel++; Life.ChannelAge=0.; Sounds.Play(ESound::ding,.4,0.,1.5); }
    else if(Is(TEXT("piano"))) { Life.Song=(Life.Song+1)%2; Life.Note=0; Life.NextNote=Game.time; }
    else if(Is(TEXT("telescoop")) || Is(TEXT("uitkijk")) || Is(TEXT("koepel"))) { Life.bDeep=false; Life.Scope=Life.Scope>0.?0.:20.; }
    else if(Is(TEXT("periscoop"))) { Life.bDeep=true; Life.Scope=Life.Scope>0.?0.:40.; Sounds.Play(ESound::bubbles,.5,0.,.7); Sounds.Play(ESound::metal_clank,.2,0.,1.4); }
    else if(Is(TEXT("speelkast"))) { Sounds.Play(ESound::ding,.4,0.,1.5); Sounds.Play(ESound::radio_beep,.25,0.,1.8); }           // IslandKast.cpp
    else if(Is(TEXT("incheck"))) KofferPress(true);    // IslandKofferShow.cpp
    else if(Is(TEXT("zeeraam"))) { const Pose& Him=Game.Player(); BakKnock(0,FVector(Him.x,Him.y,Him.z)); }      // IslandBakShow.cpp
    else if(Is(TEXT("wereld"))) { const Pose& Him=Game.Player(); WereldPress(0,FVector(Him.x,Him.y,Him.z)); }      // IslandWereldShow.cpp
    else if(Is(TEXT("giraf"))) MeetPress();             // IslandMeetShow.cpp
    else if(Is(TEXT("etalage"))) KoorPress();           // IslandKoorShow.cpp
    else if(Is(TEXT("grijper"))) { Sounds.Play(ESound::ding,.4,0.,1.2); Sounds.Play(ESound::magic_sparkle,.3); }           // IslandSpeel.cpp
    else if(Is(TEXT("fotohokje"))) Sounds.Play(ESound::whoosh,.25,0.,1.4);
    else if(Is(TEXT("drumstel"))) { Sounds.Play(ESound::drum_fill,.8,0.,Effects.Random.FRandRange(.96f,1.06f)); Cast2.Cheer=1.6; }
    else if(Is(TEXT("fontein"))) { Sounds.Play(ESound::splash_small,.6,0.,1.4); Sounds.Play(ESound::magic_sparkle,.6); Scatter(22,{1.f,.85f,.3f,1.f},EIslandMask::Core,3.2,.05,1.5,4.); Voice.Say(TEXT("huis_wens"),6.,1.); }
    else if(Is(TEXT("bbq")) || Is(TEXT("kampvuur"))) { if(Is(TEXT("bbq")) && Sounds.Has(ESound::sissen)) Sounds.Play(ESound::sissen,.6); else Sounds.Play(Sounds.Or(ESound::vuur_woesj,ESound::pop),.5); Scatter(16,{1.f,.5f,.15f,1.f},EIslandMask::Core,2.4,.03,1.2,-.6); Voice.Say(TEXT("huis_mjam"),6.,1.); }
    else if(Is(TEXT("minigolf"))) Sounds.Play(Sounds.Or(ESound::minigolf,ESound::ding),.5,0.,Sounds.Has(ESound::minigolf)?1.:.8);      // IslandGolf.cpp
    else if(Is(TEXT("tafelvoetbal")) || Is(TEXT("airhockey"))) { Sounds.Play(Sounds.Or(ESound::airhockey,ESound::pop),.7,0.,Sounds.Has(ESound::airhockey)?1.:.8); Sounds.Play(ESound::kids_yay,.5); Cast2.Cheer=1.8; }
    else if(Is(TEXT("voetbal"))) { Sounds.Play(ESound::crowd_cheer,.6); Cast2.Cheer=2.4; Lore.Confetti=1.2; }
    else if(Is(TEXT("bad")) || Is(TEXT("bubbelbad"))) { Scatter(34,{.95f,.98f,1.f,.9f},EIslandMask::Drop,1.6,.07,2.4,.12); Sounds.Play(ESound::bubbles,.8); Sounds.Play(ESound::splash_small,.6); }
    else if(Is(TEXT("geheim"))) { Sounds.Play(ESound::chest_open,.8); Sounds.Play(ESound::magic_sparkle,.6); Lore.Confetti=1.6; Scatter(26,{1.f,.78f,.1f,1.f},EIslandMask::Core,2.6,.06,1.6,3.5); Voice.Say(TEXT("huis_schat"),30.,2.); }
    else if(Is(TEXT("koelkast"))) { Sounds.Play(Sounds.Or(ESound::koelkast,ESound::pop),.7); if(Sounds.Has(ESound::hap)) Sounds.Play(ESound::hap,.4,0.,1.,.9); Scatter(10,{1.f,.5f,.3f,.9f},EIslandMask::Paper,2.,.05,1.4,4.); Voice.Say(TEXT("huis_mjam"),6.,1.); }
    else if(Is(TEXT("ijswinkel"))) { if(Sounds.Has(ESound::hap)) Sounds.Play(ESound::hap,.35,0.,.85,.5); Scatter(6,{1.f,.75f,.85f,.95f},EIslandMask::Halo,1.4,.05,.9,2.); Voice.Say(TEXT("schip_smaak"),30.,1.); }            // another scoop: IslandLekker.cpp
    else if(Is(TEXT("sapbar"))) { if(Sounds.Has(ESound::slurp)) Sounds.Play(ESound::slurp,.6); Scatter(8,{1.f,.6f,.1f,.9f},EIslandMask::Drop,1.8,.04,1.,5.); }       // and then comes the burp
    else if(Is(TEXT("speelgoed"))) { Lore.Confetti=FMath::Max(Lore.Confetti,.35); }                          // another balloon
    else if(Is(TEXT("theater")) || Is(TEXT("podium"))) { Sounds.Play(ESound::whoosh,.35,0.,1.2); Sounds.Play(ESound::drum_fill,.55); }          // up on stage: IslandToneel.cpp
    else if(Is(TEXT("draaimolen")) || Is(TEXT("reuzenrad"))) { Game.RoundTrip(N.id); Life.Organ=1.; }
    else if(Is(TEXT("kapitein"))) { Voice.Say(FName(*FString::Printf(TEXT("schip_kapitein_%d"),1+Life.Captain%3)),.5,1.); Life.Captain++;
        // He taps his cap for whoever talks to him.
        if(Folk.IsValidIndex(Life.Skipper) && Folk[Life.Skipper].Person>=0) { FFolk& F=Folk[Life.Skipper]; F.Say=uint8(IslandTown::EDo::Wave); F.SayLeft=2.6; F.bFaces=true; F.Greeted=0.; }
    }
    else if(Is(TEXT("stuurwiel"))) { Sounds.Play(ESound::harbour_bells,.5); Voice.Say(TEXT("schip_draai"),12.,1.); Life.Helm=2.6; News.Bravo=0.; }      // and the captain and his mates clap
    else if(Is(TEXT("scheepshoorn")) && Game.time>Life.NextHorn) {
        Life.NextHorn=Game.time+3.2; News.Horn=0.;          // whoever stands near waves
        Sounds.Play(ESound::horn_boat,1.,0.,.5); Sounds.Play(ESound::horn_boat,.9,0.,.63);
        Wreck.Jolt=FMath::Max(Wreck.Jolt,.12);
        // Rockets go up from both sides of the ship.
        for(int i=0;i<6;i++) Heavens.Shells.Add({AanM(FVector(LinerX+(i%2?(bVaart?30.:36.):-30.),LinerY-120.+i*42.,44.),true),Game.time+i*.35,60.+i*9.,uint32(1+Effects.Random.RandRange(1,1<<28))});
    }
}

void AIslandPilot::AnimateHomes(double Dt)
{
    auto& Life=HomeLife;
    const Pose& P=Game.Player();
    const double T=Game.time, Night=Game.weather.Night();
    const FVector Eye0=Camera->GetComponentLocation()*.01;
    const bool Walking=Game.active==Foot;

    if(Game.used>=0) { FDekView Aan1(*this,Game.aboard); UseNook(Game.used); }
    if(Game.riding>=0 && Life.Ridden!=Game.riding) Voice.Say(Game.Sliding()?(Game.chutes[Game.riding].called?NAME_None:FName(TEXT("schip_glijbaan"))):NAME_None,25.,1.);
    Life.Ridden=Game.riding;
    // What the guide has to say about a place, once.
    if(Walking && Game.nook!=Life.Last) {
        Life.Last=Game.nook;
        if(Life.Last>=0) if(const FDeed* D=DeedOf(Game.spots[Life.Last].id); D && D->Said) Voice.Once(D->Said,5.);
    }

    const bool bCount=T>=Life.NextLamps || T<Life.NextLamps-2.;
    if(bCount) Life.NextLamps=T+.2;
    for(FHome& Home:Homes) {
        // The ship may be under way: then he and the lens are measured in her own places (IslandVaren.cpp).
        const bool bSails=bVaart && !FCStringAnsi::Strcmp(Home.Plan->id,"schip");
        const Pose Mine=HimIn(bSails);
        const FVector Eye=EyeIn(bSails), Me(Mine.x,Mine.y,Mine.z);
        const double Away=FMath::Sqrt(Home.Plot.ComputeSquaredDistanceToPoint(FVector2D(Eye.X,Eye.Y)));
        const bool Near=Away<(Home.bNear?165.:150.);
        if(Near!=Home.bNear) {
            Home.bNear=Near;
            for(auto* Room:Home.Rooms) Room->SetVisibility(Near);
            if(!Near) for(auto& L:Home.Lamps) { L.bOn=false; L.Lit=0.; L.Light->SetVisibility(false); }
        }
        // ---- The wheel turns for everybody to see, also from across the bay.
        double Riding[2]={-1.,-1.};
        if(Game.riding>=0) {
            const Chute& C=Game.chutes[Game.riding];
            if(!FCStringAnsi::Strcmp(C.id,"draaimolen")) Riding[0]=Game.ridden/2.9;
            if(!FCStringAnsi::Strcmp(C.id,"reuzenrad")) Riding[1]=Game.ridden/8.2;
        }
        if(Away<2200.) for(int k=0;k<2;k++) {
            double& Angle=Home.Turned[k];
            if(Riding[k]<0.) { Angle=Wrap(Angle+Dt*(k?.11:-.5)); Life.Anchor[k]=1.e9; }
            else {
                if(Life.Anchor[k]>1.e8) Life.Anchor[k]=k?FMath::RoundToDouble(Angle/(PI*.25))*PI*.25:Angle;
                const double Goal=Life.Anchor[k]+(k?1.:-1.)*Riding[k];
                Angle=Wrap(Angle+Wrap(Goal-Angle)*(1.-FMath::Exp(-Dt*9.)));
            }
        }
        if(Away<2200.) for(auto& Q:Home.Turning) {
            if(Q.Sort==0) Q.Body->SetRelativeRotation(FRotator(0.,FMath::RadiansToDegrees(Home.Turned[0]),0.));
            // The big dish of the launch centre: slowly round, once in two minutes.
            else if(Q.Sort==3) Q.Body->SetRelativeRotation(FRotator(0.,Q.Angle+FMath::Fmod(Game.time*3.,360.),0.));
            // Around the line from bow to stern: the top moves to the right.
            else if(Q.Sort==1) Q.Body->SetRelativeRotation(FQuat(FVector::ForwardVector,-Home.Turned[1]));
            else {
                const double A=Q.Angle+Home.Turned[1];
                Q.Body->SetRelativeLocationAndRotation((Q.Hub+FVector(0.,FMath::Sin(A)*Q.Radius,FMath::Cos(A)*Q.Radius))*100.,
                    FRotator(0.,0.,2.6*FMath::Sin(T*1.3+Q.Angle*2.)));
            }
        }
        if(!Near) continue;

        // ---- Lifts: the car waits on his floor.
        for(auto& C:Home.Cars) {
            double Goal=FMath::Abs(Me.Z-C.Low)<FMath::Abs(Me.Z-C.Low-C.Up)?0.:C.Up;
            double Rate=7.;
            if(Game.riding>=0 && C.Lift==FName(Game.chutes[Game.riding].id)) { Goal=Me.Z-C.Low; Rate=40.; }
            else if(double Above=0.; SamenLift(C.Lift,Above)) { Goal=Me.Z+Above-C.Low; Rate=40.; }
            C.At=Approach(C.At,Goal,Dt*Rate);
            FVector Stand=C.Body->GetRelativeLocation(); Stand.Z=(C.Rest+C.At)*100.;
            C.Body->SetRelativeLocation(Stand);
        }

        // ---- Doors open by themselves, away from him.
        for(auto& D:Home.Doors) {
            const double Flatly=FVector2D(Me.X-D.Middle.X,Me.Y-D.Middle.Y).Size();
            const double Reach=D.Sort==2?(Walking?5.5:13.):FMath::Max(2.8,D.Width*1.25);
            // The case of books before the secret room only listens to its red book (IslandThuis.cpp).
            bool Wants=Thuiswerk && D.Body==Thuiswerk->Case?Huis.Open():Flatly<Reach+(D.Open>.5?.8:0.) && FMath::Abs(Me.Z-D.At.Z)<2.6;
            // And for a friend: nobody walks through a door that is shut.
            if(!Wants && Game.words.on && !(Thuiswerk && D.Body==Thuiswerk->Case)) for(const auto& F:Game.company.all) if(F.here) {
                const double Fx=Me.X+F.x-Game.Player().x-D.Middle.X,Fy=Me.Y+F.y-Game.Player().y-D.Middle.Y,Fr=D.Sort==2?(F.rides?13.:5.5):FMath::Max(2.8,D.Width*1.25); Wants|=Fx*Fx+Fy*Fy<Fr*Fr && FMath::Abs(Me.Z+F.z-Game.Player().z-D.At.Z)<2.6;
            }
            const double Was=D.Open;
            if(Wants && Was<=0.) {
                const FVector Front=FRotator(0.,FMath::RadiansToDegrees(D.Yaw),0.).RotateVector(FVector::ForwardVector);
                D.Side=FVector::DotProduct(Front,Me-D.Middle)>0.?1.:-1.;
                if(D.Sort==0 && D.Width<3. && Sounds.Has(ESound::deur_huis)) Sounds.Play(ESound::deur_huis,.5,0.,FMath::Clamp(1.2/FMath::Max(.7,D.Width),.8,1.15));
                else Sounds.Play(ESound::door_slide,D.Sort==2 || D.Width>6.?.55:.4,0.,D.Sort==2 || D.Width>6.?.62:D.Sort==0?.85:1.);
            }
            D.Open=Approach(D.Open,Wants?1.:0.,Dt*(D.Sort==2?.9:D.Width>6.?.42:1.9));
            if(D.Open==Was && Dt>0.) continue;
            if(D.Open<=0. && Was>0. && D.Sort==0 && D.Width<3. && Sounds.Has(ESound::deur_toe)) Sounds.Play(ESound::deur_toe,.4*FMath::Clamp(1.2-Flatly/14.,0.,1.));
            const double E=FMath::SmoothStep(0.,1.,D.Open);
            const double Yaw=FMath::RadiansToDegrees(D.Yaw);
            if(D.Sort==0) D.Body->SetRelativeRotation(FRotator(0.,Yaw+D.Side*96.*E,0.));
            else if(D.Sort==1) D.Body->SetRelativeLocation((D.At+FRotator(0.,Yaw,0.).RotateVector(FVector(0.,D.Width*E,0.)))*100.);
            else {
                // It rolls up into its box over the opening.
                const double Left=FMath::Max(.04,1.-E);
                D.Body->SetRelativeScale3D(FVector(1.,1.,Left));
                D.Body->SetRelativeLocation((D.At+FVector(0.,0.,D.High*(1.-Left)))*100.);
            }
        }

        // ---- Lamps. Only the nearest ones burn, and the very nearest cast shadows.
        if(bCount) {
            TArray<TPair<double,int>> Close;
            for(int i=0;i<Home.Lamps.Num();i++) {
                auto& L=Home.Lamps[i];
                L.bOn=false;
                const double Far=FVector::Dist(L.At,Eye);
                if(Far<L.Reach*1.6+26. && (L.bRoof || Night>.05)) Close.Add({Far-L.Reach*.4,i});
            }
            Close.Sort([](const TPair<double,int>& A,const TPair<double,int>& B) { return A.Key<B.Key; });
            for(int k=0;k<Close.Num() && k<14;k++) {
                auto& L=Home.Lamps[Close[k].Value];
                L.bOn=true;
                L.Light->SetCastShadows(k<4);
            }
        }
        // The halls of the ship have hardly a window: there the lamps give the daylight.
        const bool bShip=!FCStringAnsi::Strcmp(Home.Plan->id,"schip");
        const double Evening=bShip?.36:.67, Daytime=bShip?1.15:.5;
        for(auto& L:Home.Lamps) {
            const double Was=L.Lit;
            // The rocket in his room puts the lamps there out, or makes it a party (IslandThuis.cpp).
            const bool bOut=!bShip && Thuiswerk && Thuiswerk->Lamplight && L.bRoof && L.At.Z>HomeZ+6. && L.At.Z<HomeZ+9. && L.At.X>HomeX+1.6 && L.At.Y>HomeY+7.4;
            L.Lit=Approach(L.Lit,L.bOn && !bOut?(L.bRoof?FMath::Lerp(Daytime,Evening,Night):Night):0.,Dt*2.4);
            if(L.Lit==Was) continue;
            if(L.Lit<=0.) { L.Light->SetVisibility(false); continue; }
            if(Was<=0.) L.Light->SetVisibility(true);
            L.Light->SetIntensity(float(L.Power*L.Lit));
        }
    }

    // ---- His name on the boards.
    if(const FString Name=UTF8_TO_TCHAR(Saga.look.name.c_str()); Name!=Life.Name || Dt==0.) {
        Life.Name=Name;
        const FString Short=Name.IsEmpty()?FString(TEXT("MIJN HUIS")):Name.ToUpper();
        for(int i=0;i<Life.Names.Num();i++) {
            const FString Words=i==0 && !Name.IsEmpty()?TEXT("VILLA ")+Short:Short;
            const double Wide=i==0?2.15:i==1?2.6:1.9;
            Life.Names[i]->SetText(FText::FromString(taal::Zeg(Words)));
            Life.Names[i]->SetWorldSize(float(100.*FMath::Min(i==1?.62:.46,Wide/(.6*FMath::Max(3,Words.Len())))));
        }
    }
    // The trophy room fills up with what he did (IslandPrijsShow.cpp draws it).
    if(bCount && Thuiswerk) {
        int Finished=0; uint32 Won=0;
        for(int i=0;i<StoryQuests;i++) Finished+=Saga.Done(i);
        for(int i=0;i<Life.Trophies.Num();i++) if(Finished*Life.Trophies.Num()>=(i+1)*StoryQuests) Won|=1u<<i;
        static const char* Races[]={"beker","botenrace","karten","luchtrace","grandprix"};
        for(int i=0;i<Life.Cups.Num() && i<5;i++) {
            int Job=-1;
            for(int q=0;q<int(Quests().size());q++) if(!FCStringAnsi::Strcmp(Quests()[q].id,Races[i])) Job=q;
            if(Job>=0 && (Saga.Done(Job) || Saga.again[Job]>0)) Won|=1u<<(Life.Trophies.Num()+i);
        }
        Thuiswerk->Prijs.Won=bTest && IslandTune(TEXT("prijs"),0.)>0.?(1u<<int(IslandTune(TEXT("prijs"),0.)))-1u:Won;
    }

    // ---- The trampoline throws him up as soon as he steps on it; from there on it is the space bar (Game::BounceUp).
    if(Walking && Game.riding<0) for(const Spot3& N:Game.spots) if(!FCStringAnsi::Strcmp(N.id,"trampoline")) {
        const bool bOn=FMath::Square(P.x-N.x)+FMath::Square(P.y-N.y)<2.1*2.1 && P.z>N.z-.3 && P.z<N.z+9.;
        if(bOn && Life.Boing<=0. && !Game.airborne) {
            Game.fleet[Foot].vz=5.; Game.airborne=true;
            Sounds.Play(Sounds.Or(ESound::trampoline,ESound::boing),.6,0.,1.);
        }
        Life.Boing=bOn?1.:0.;
    }
    // ---- The piano plays its song, one key at a time.
    if(Life.Note>=0 && T>=Life.NextNote) {
        const int Step=Songs[Life.Song][Life.Note];
        if(Step>-99) Sounds.Play(ESound::piano_note,.75,0.,FMath::Pow(2.,Step/12.));
        Life.NextNote=T+.36;
        if(++Life.Note>=34) Life.Note=-1;
    }
    if(Life.Note>=0 && T<Life.NextNote-2.) Life.Note=-1;
    if(Life.Screen) BroadcastTV(Dt,FVector::DistSquared(Life.ScreenAt,Eye0)<17.*17.);
    if(Life.Scope>0.) {
        Life.Scope-=Dt;
        if(!Life.bScope) Life.ScopeAt=FVector(P.x,P.y,0.);
        if(!Walking || FMath::Abs(P.speed)>.4 || InMenu() || FVector::Dist2D(Life.ScopeAt,FVector(P.x,P.y,0.))>3.) Life.Scope=0.;      // also when the map took him elsewhere
    }
    Life.bScope=Life.Scope>0.;
    Life.Helm=FMath::Max(0.,Life.Helm-Dt);
    AnimateThuis(Dt);
}

// Westhaven TV is live: cameras at the harbour, the racetrack, the ship and the city, and one that
// looks back at him. The button picks the next channel, and it changes by itself after a while.
// Nothing is filmed unless he stands in the room.
void AIslandPilot::BroadcastTV(double Dt,bool bWatched)
{
    auto& Life=HomeLife;
    if(!bWatched) { Life.ChannelAge=0.; return; }
    if(!Life.Lens) {
        Life.Screen->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Picture")),Life.Still);
        auto* Film=NewObject<UTextureRenderTarget2D>(this);
        Film->RenderTargetFormat=RTF_RGBA8_SRGB;
        Film->ClearColor=FLinearColor::Black;
        Film->InitAutoFormat(640,352);
        Film->UpdateResourceImmediate(true);
        auto* Filmer=NewObject<USceneCaptureComponent2D>(this);
        Filmer->bCaptureEveryFrame=false; Filmer->bCaptureOnMovement=false; Filmer->bAlwaysPersistRenderingState=true;
        Filmer->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        Filmer->TextureTarget=Film;
        Filmer->LODDistanceFactor=1.6f;
        Filmer->ShowFlags.SetLumenGlobalIllumination(false); Filmer->ShowFlags.SetLumenReflections(false);
        Filmer->ShowFlags.SetMotionBlur(false); Filmer->ShowFlags.SetVolumetricFog(false); Filmer->ShowFlags.SetDepthOfField(false);
        Filmer->RegisterComponent();
        Life.Lens=Filmer;
    }
    Life.ChannelAge+=Dt;
    if(Life.ChannelAge>11.) { Life.ChannelAge=0.; Life.Channel++; }
    constexpr int Channels=6;
    const int Now=(Life.Channel%Channels+Channels)%Channels;
    if(Life.Channel!=Life.Shown) {
        Life.Shown=Life.Channel; Life.NextShot=0.;
        Life.Screen->SetTextureParameterValue(TEXT("Picture"),Now?static_cast<UTexture*>(Life.Lens->TextureTarget):Life.Still);
    }
    if(!Now || Game.time<Life.NextShot) return;
    Life.NextShot=Game.time+1./15.;
    const Pose& P=Game.Player();
    const double Drift=FMath::Sin(Life.ChannelAge*.28);
    FVector From,To; double Wide=58.;
    switch(Now) {
    case 1: From=FVector(-404.+Drift*26.,96.,16.); To=FVector(-402.,330.,6.); break;                                   // the pier, the arch and the boats
    case 2: From=FVector(TrackStartX-16.,TrackStartY+6.+Drift*8.,3.4); To=FVector(TrackStartX+2.,TrackStartY+70.,1.); Wide=48.; break;   // the grid
    case 3: From=FVector(LinerX-190.,LinerY-210.+Drift*40.,36.); To=FVector(LinerX,LinerY+10.,24.); break;                                  // the ship
    case 4: { constexpr wijk::Stek K=wijk::Place("oud/kerk"),M=wijk::Place("oud/Markt"); From=FVector(M.x+190.+Drift*60.,M.y-230.,K.z+70.); To=FVector(K.x,K.y,K.z); } break;                                                 // the city
    default: From=Life.ScreenAt+FVector(.16,0.,1.15); To=FVector(P.x,P.y,P.z+.95); Wide=52.; break;                                          // himself
    }
    Life.Lens->PostProcessSettings=Camera->PostProcessSettings;
    Life.Lens->PostProcessBlendWeight=1.f;
    Life.Lens->FOVAngle=float(Wide);
    Life.Lens->SetWorldLocationAndRotation(From*100.,(To-From).Rotation());
    Life.Lens->CaptureSceneDeferred();
}

// Once the house is his, that is where he begins: on the court, in front of his own door.
void AIslandPilot::StartAtHome()
{
    if(!bStory || !Saga.Done(0)) return;
    for(const FHome& Home:Homes) if(Home.Plan && !FCStringAnsi::Strcmp(Home.Plan->id,"house")) {
        auto& Me=Game.fleet[Foot];
        Me.x=Home.Plan->x-21.; Me.y=Home.Plan->y+2.; Me.z=Game.Floor(Me.x,Me.y,Home.Plan->z+1.); Me.yaw=0.; Me.speed=0.;
        Game.SetActiveForTest(Foot);
        ViewYaw=0.; ViewPitch=-.06;
        // Or in his bed, when he went to sleep there last time (IslandSlaapShow.cpp wakes him when the title is gone).
        double X=0.,Y=0.,Z=0.,Yaw=0.;
        if(Thuiswerk && Thuiswerk->Night.Early>=0 && Slaap::Beside(Game,Thuiswerk->Night.Early,X,Y,Z,Yaw)) { Me.x=X; Me.y=Y; Me.z=Z; Me.yaw=Yaw; ViewYaw=Slaap::Bed(Thuiswerk->Night.Early).yaw; }
        else { if(Thuiswerk) Thuiswerk->Night.Early=-1; Voice.Say(TEXT("huis_thuis"),30.,2.); }
    }
}
