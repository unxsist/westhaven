// What stands on the glass while he plays. Little, and large: while he goes there is the map and the speed, and what he is
// asked to do; what he can do besides comes up when he stands still. Every screen that covers the picture has a file of its own.
#include "IslandPaint.h"
#include "IslandBlokShow.h"
#include "ChartArt.inl"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenGame.h"
#include "IslandSpelSport.h"
#include "IslandPace.h"
#include "IslandPotloodShow.h"
#include "GameFramework/PlayerController.h"

using namespace island;
#include "IslandWerfTeken.inl"

namespace
{
// How he gets going is only shown when he does not find it out by himself: after he has stood still for a while, a few times for every sort of ride. What he knows by
// now is kept beside the other buttons that he knows (IslandWiel.h).
struct FFirstSteps
{
    int32 Times[wiel::Lessen_]{};
    int Now=-1;
    double Still=0., Shown=0., Up=0.;
    // How far the hint is on the screen, from 0 to 1. `bQuiet`: there is room for it and he can use it.
    double Step(int Sort,bool bKnows,bool bMoves,bool bQuiet,double Dt)
    {
        if(Sort!=Now) { Now=Sort; Still=Shown=Up=0.; }
        Still=bQuiet && !bMoves?Still+Dt:FMath::Min(Still,0.);
        if(Shown<=0. && !bKnows && Still>3.5 && Times[Sort]<3) { Shown=8.; Times[Sort]++; }
        if(!bQuiet || bKnows) Shown=0.;
        // After the eight seconds it stays away for a good while.
        if(Shown>0. && (Shown-=Dt)<=0.) Still=-25.;
        Up=FMath::Clamp(Up+(Shown>0.?Dt/.3:-Dt/.2),0.,1.);
        return Up;
    }
};
FFirstSteps FirstSteps;
}

// The picture that belongs to something he can do in his house or on the ship.
Dash::Part RegiePicture(const island::Game& G);         // IslandRegieShow.cpp
static Dash::Part NookPicture(const char* Id)
{
    using H=Dash::Hapje;
    static const struct { const char* Id; Dash::Part Picture; } Art[]={
        {"bed",Dash::Play::Moon},{"kleedkast",Dash::Play::Shirt},{"pakken",Dash::Play::Star},{"garage",Dash::Play::Garage},{"tv",Dash::Play::Fireworks},{"koelkast",Dash::Of(H::Sap)},
        {"arcade",Dash::Play::Helmet},{"racestoel",Dash::Play::Wheel},{"piano",Dash::Play::Music},{"telescoop",Dash::Of(H::Kijker)},{"bad",Dash::Play::Drop},
        {"geheim",Dash::Play::Chest},{"ijswinkel",Dash::Of(H::IJsje)},{"sapbar",Dash::Of(H::Sap)},{"speelgoed",Dash::Play::Toys},{"theater",Dash::Play::Mic},{"grijper",Dash::Play::Toys},{"speelkast",Dash::Play::Rocket},{"etalage",Dash::Play::Music},{"fotohokje",Dash::Play::Smile},{"periscoop",Dash::Play::Diver},
        {"podium",Dash::Play::Mic},{"draaimolen",Dash::Play::Ferris},{"reuzenrad",Dash::Play::Ferris},{"kapitein",Dash::Play::Anchor},{"stuurwiel",Dash::Play::Wheel},{"entree",Dash::Play::Anchor},
        {"scheepshoorn",Dash::Play::Horn},{"kerst_klok",Dash::Play::Music},{"kerst_pakje",Dash::Play::Gift},{"kerst_kamer",Dash::Play::Star},{"kerst_post",Dash::Play::Star},{"kerst_choco",Dash::Of(H::Choco)},{"kerst_oliebol",Dash::Of(H::Oliebol)},
        {"kerst_koek",Dash::Of(H::Koekje)},{"kerst_bal",Dash::Play::Star},{"kerst_speelgoed",Dash::Play::Toys},{"kerst_vuurwerk",Dash::Play::Fireworks},
        {"treintje",Dash::Play::Train},{"bakken",Dash::Of(H::Taart)},{"pannenkoek",Dash::Of(H::Pannenkoek)},{"boekdeur",Dash::Of(H::Boek)},{"popcorn",Dash::Of(H::Popcorn)},{"bioscoop",Dash::Play::Star},{"machine",Dash::Play::Wheel},{"wc",Dash::Play::Drop},{"bliep",Dash::Play::Smile},{"album",Dash::Play::Photo},{"hondenbak",Dash::Play::Bone},{"airhockey",Dash::Play::Star},
        {"raketlamp",Dash::Play::Rocket},{"aquarium",Dash::Play::Dolphin},{"zeeraam",Dash::Play::Dolphin},{"giraf",Dash::OnMap(Dash::Kaart::Giraffe)},{"wereld",Dash::Play::Train},{"zwemdier",Dash::Play::Swan},{"kussens",Dash::Of(H::Kussen)},{"klimmuur",Dash::Play::Mountain},{"surfen",Dash::Play::Swimmer},{"schaken",Dash::Play::Crown},{"sportveld",Dash::Play::Ball},{"feestknop",Dash::Play::Fireworks},{"uitkijk",Dash::Of(H::Kijker)},{"koepel",Dash::Of(H::Kijker)},
        {"misthoorn",Dash::Play::Horn},{"stadion_hemd",Dash::Play::Shirt},{"stadion_ander",Dash::Play::Shirt},{"stadion_nummer",Dash::Play::Shirt},{"stadion_hendel",Dash::Play::Star},{"stadion_friet",Dash::Of(H::Friet)},{"stadion_ijs",Dash::Of(H::IJsje)},{"stadion_drums",Dash::Of(H::Trommel)},{"stadion_trommel",Dash::Of(H::Trommel)},{"stadion_rijden",Dash::Play::Wheel},{"loodsmotor",Dash::Play::Wheel},{"boorknop",Dash::Play::Drop},{"piratenroer",Dash::Play::Wheel},{"scheepsbel",Dash::Play::Music},{"piratenkist",Dash::Play::Coin},{"troon",Dash::Play::Crown},{"kasteelvlag",Dash::Play::Flag},{"kasteelput",Dash::Play::Coin},{"draak",Dash::Play::Palmed},
        {"drumstel",Dash::Of(H::Trommel)},{"fontein",Dash::Play::Coin},{"bbq",Dash::Of(H::Worst)},{"kampvuur",Dash::Of(H::Worst)},{"bubbelbad",Dash::Play::Drop},{"minigolf",Dash::Play::Flag},{"tafelvoetbal",Dash::Play::Ball},{"voetbal",Dash::Play::Ball},{"halbalie",Dash::Of(H::Koffer)},{"halband",Dash::Of(H::Koffer)},{"incheck",Dash::Of(H::Koffer)},{"halkijker",Dash::Of(H::Kijker)},{"halijs",Dash::Of(H::IJsje)},{"schiptoeter",Dash::Play::Horn},{"schipkijker",Dash::Of(H::Kijker)},{"bakeend",Dash::Of(H::Eend)},{"vluchtkoek",Dash::Of(H::Koekje)},{"dakkijker",Dash::Of(H::Kijker)},{"torenkijker",Dash::Of(H::Kijker)},{"torenboog",Dash::Play::Drop},{"torenradio",Dash::Play::Speech},{"schotel",Dash::Play::Loud},{"raketmuts",Dash::Play::Cap},{"rookkleur",Dash::Play::Brush},{"raketverf0",Dash::Play::Brush},{"raketverf1",Dash::Play::Brush},{"raketverf2",Dash::Play::Brush},{"raketverf3",Dash::Play::Brush},{"raketverf4",Dash::Play::Brush},{"stadion_beker",Dash::Play::Trophy},{"stadion_handschoen",Dash::Play::Hand},{"kerst_boom",Dash::Play::Tree},{"schelpbel",Dash::Play::Music},{"wadbel_a",Dash::Play::Music},{"wadbel_b",Dash::Play::Music},{"boogbel_a",Dash::Play::Music},{"boogbel_b",Dash::Play::Music},{"klaphendel_a",Dash::OnMap(Dash::Kaart::DrawBridge)},{"klaphendel_b",Dash::OnMap(Dash::Kaart::DrawBridge)},{"kussen",Dash::Play::Jump},{"rivierhendel_0",Dash::Play::Swimmer},{"rivierhendel_1",Dash::Play::Swimmer},{"rivierhendel_2",Dash::Play::Swimmer},{"rivierhendel_3",Dash::Play::Swimmer},{"rivierhendel_4",Dash::Play::Swimmer}};
    for(const auto& Each:Art) if(!FCStringAnsi::Strcmp(Each.Id,Id)) return Each.Picture;
    return Dash::Play::Star;
}

UTexture2D* AIslandHUD::Album(int Which)
{
    const TCHAR* Names[]={Dash::Play::Photos,Dash::Rides::Asset,Dash::Logo::Asset,Dash::Logo::Picture};
    Albums.SetNum(4);
    static bool Asked[4]{};
    if(!Albums[Which] && !Asked[Which] && *Names[Which]) { Albums[Which]=LoadObject<UTexture2D>(nullptr,Names[Which]); Asked[Which]=!Albums[Which]; }
    return Albums[Which];
}

UTexture2D* AIslandHUD::OwnRide(int Model)
{
    // The importer lays them beside the game, one small picture for each ride. Whoever imported nothing has no such folder.
    static const FString Folder=FPaths::ProjectContentDir()/TEXT("Rides");
    static const bool bAny=IFileManager::Get().DirectoryExists(*Folder);
    if(!bAny || Model<0 || Model>=ModelCount()) return nullptr;
    if(const auto* Known=OwnRides.Find(Model)) return *Known;
    const FString File=Folder/ANSI_TO_TCHAR(ModelAt(Model).id)+TEXT(".png");
    const int64 Size=IFileManager::Get().FileSize(*File);
    return OwnRides.Add(Model,Size>0 && Size<(8<<20)?FImageUtils::ImportFileAsTexture2D(File):nullptr);
}

namespace
{
enum EKept : uint32 { KDial=1, KBoost, KHeight, KCalm, KPurse, KWho, KCorner=16, KToast=40, KPrompt, KEvent, KTag, KRescue, KCount, KRoll, KHands };

// A tall glass with a mark that goes up or down in it: how high he flies, or how deep he dives.
void Gauge(const FSketch& Pen,double X,double Y,double High,double Part,Dash::Part Icon,const FString& Words,FLinearColor Top,FLinearColor Low,double Turn)
{
    Pen.Card(X,Y,46.,High,Pen.Glass,23.);
    const double Inner=High-18.;
    for(int i=0;i<=8;i++) Pen.Rect(FLinearColor(1.f,1.f,1.f,i%4==0?.8f:.35f),X-(i%4==0?11.:7.),Y-Inner*.5+8.+(Inner-16.)*i/8.-1.,i%4==0?22.:14.,2.);
    const double At=Y+Inner*.5-8.-(Inner-16.)*FMath::Clamp(Part,0.,1.);
    const double Fill=Y+Inner*.5-At;
    if(Fill>6.) Pen.Plate(X,At+Fill*.5,26.,Fill,FSketch::Faded(FSketch::Mixed(Low,Top,Part),.75),13.);
    Pen.Mark(Icon,X,At,74.,64.,Turn);
    Pen.Card(X-(Words.Len()>5?8.:0.),Y+High*.5+20.,FMath::Max(80.,Pen.Length(Words,22.,true)+26.),36.,Pen.White,16.); Pen.Label(Words,X-(Words.Len()>5?8.:0.),Y+High*.5+19.,22.,Pen.Navy,true,96.);
}
}

// One big, legible instrument. The wide ring is how fast he goes, the thin one how hard the engine turns, and the flame
// below is the turbo. Beside it a glass that shows how high he is, or how deep.
void FSketch::Meters(bool Launching)
{
    const auto& G=Pawn->Game;
    const Pose& P=G.Player();
    // Beside a friend he sees the instruments of that ride, as his friend sees them.
    const Company::Friend* const Host=G.company.Busy() && G.company.all[size_t(G.company.host)].model>0?&G.company.all[size_t(G.company.host)]:nullptr;
    const Model& Type=Host?ModelAt(Host->model):G.Ride();
    const Kind Sort=Host?Type.kind:G.KindOf(G.active);
    const bool Walking=G.active==Foot && !Host, Aloft=Sort==Kind::Plane || Sort==Kind::Heli;
    const double Speed=Host?std::hypot(Host->vx,Host->vy):FMath::Abs(P.speed);
    const double In=glass::Slide(glass::Id(KDial),!Walking && !Launching && !(Pawn->Samen && Pawn->Contest.Podium()>=0.)?1.:0.,10.);      // on the stage nobody drives
    if(In>.01) {
        const double X=W-124.+(1.-In)*320., Y=H-124., D=212., Push=glass::Slide(glass::Id(KBoost),G.boost>.3?1.:0.,9.);
        if(Push>.01) Stamp(Dash::Glow,X,Y,D*(1.75+.08*FMath::Sin(Now*23.)),D*1.75,Ink(0x25d8ff,float(.55*Push)));
        Coin(X,Y,D,Ink(0x12296a,.95f));
        const double Limit=Type.drive.top*(Sort==Kind::Car?1.4:Sort==Kind::Plane?1.6:Sort==Kind::Heli?1.3:1.45);
        const double Part=FMath::Clamp(Speed/FMath::Max(1.,Limit),0.,1.), Whole=270.;
        Arc(Dash::Ring,X,Y,D-14.,135.,135.+Whole,Ink(0x050f2c,.85f),Ink(0x050f2c,.85f));
        Stamp(Dash::Ticks,X,Y,D-14.,D-14.,Ink(0xbfd6ff,.75f));
        const FLinearColor A=Mixed(Lemon,Ink(0x25d8ff),Push), B=Mixed(Ink(0xff9d1c),Ink(0x9af4ff),Push), C=Mixed(Coral,White,Push);
        Arc(Dash::Ring,X,Y,D-14.,135.,135.+Whole*FMath::Min(Part,.62),A,Mixed(A,B,Part/.62));
        if(Part>.62) Arc(Dash::Ring,X,Y,D-14.,135.+Whole*.62,135.+Whole*Part,B,Mixed(B,C,(Part-.62)/.3));
        if(Part>.012) {
            // A round tip at the end of it.
            const double T=FMath::DegreesToRadians(135.+Whole*Part), R=(D-14.)*.5*(231./256.);
            Disc(X+FMath::Cos(T)*R,Y+FMath::Sin(T)*R,24.,White);
        }
        // How hard it turns: right up to the change of gear.
        const double Revs=glass::Slide(glass::Id(KRoll),Host && Pawn->Samen?Pawn->Samen->Buddies[G.company.host].Now.revs:G.motion.revs,18.);
        Arc(Dash::Thin,X,Y,D*.635,135.,135.+Whole,Ink(0x050f2c,.7f),Ink(0x050f2c,.7f));
        Arc(Dash::Thin,X,Y,D*.635,135.,135.+Whole*FMath::Clamp(Revs,0.,1.),Ink(0x36d06b),Revs>.86?Coral:Mixed(Ink(0x36d06b),Lemon,(Revs-.3)/.5));
        Label(FString::FromInt(FMath::RoundToInt(Speed*3.6)),X-2.,Y-7.,50.,White,true,112.);
        Label(TEXT("KM/U"),X,Y+31.,12.,Ink(0xbfdbff));
        const double Hot=1.+.75*Push+(Push>.1?.10*FMath::Sin(Now*31.)+.06*FMath::Sin(Now*47.):0.);
        if(!Host) Mark(Dash::Play::Flame,X+(Pad?20.:30.),Y+78.-9.*Push,40.*Hot,44.*Hot,3.*Beat);
        if(!Host) Key(Pad?TEXT("RB"):TEXT("Shift"),X-(Pad?18.:24.),Y+82.,28.);
        // From his own seat, and back behind it. The first times it hops, until he has found it.
        {
            const bool Within=Pawn->OwnSeat.Wants(G); const double Tap=FMath::Clamp(1.-Pawn->SeatShow.Pressed*3.,0.,1.), Hop=Pawn->SeatShow.Pressed>90. && Speed<1.?3.*FMath::Abs(FMath::Sin(Now*2.4)):0.;
            const double Bx=X+52., By=Y-150.-Hop, Size=80.*(1.-.10*FMath::Sin(PI*Tap));
            Peek(Bx,By,Size,Within,true);
            // And what his other hand can do.
            if(!Pad || Host || (!G.Flying() && G.Ride().kind!=Kind::Heli)) Worp(X-38.,Y-146.,62.*(1.+.10*Pawn->MaatShown.Swing),Helper::ToyOf(Type),G.weather.white>.2,Pawn->MaatShown.bWorks);
        }
    }
    // On foot, and beside a friend who drives: the same button, by itself in the corner.
    if((Walking || (Pawn->OwnSeat.rides && !Host)) && !Launching && !G.toybox.open && (Pawn->OwnSeat.rides || Pawn->PerchSort>=0 || seat::Eyes::Free(G))) {
        const bool Rides1=Pawn->OwnSeat.rides, Within=Pawn->PerchSort>=0?Pawn->OwnPerch.wish[Pawn->PerchSort]:Rides1?Pawn->OwnSeat.Wants(G):Pawn->OwnEyes.wish;
        const double Tap=FMath::Clamp(1.-FMath::Min(Pawn->OwnEyes.asked,Pawn->OwnSeat.asked)*3.,0.,1.), Aside=glass::Slide(glass::Id(KHeight,1),(G.airborne && (G.skydive || G.chute)) || G.Swimming()?1.:0.,9.);
        Peek(W-62.-92.*Aside,H-58.,68.*(1.-.10*FMath::Sin(PI*Tap)),Within,Rides1);
        if(Rides1) Worp(W-150.,H-60.,76.*(1.+.10*Pawn->MaatShown.Swing),Helper::ToyOf(ModelAt(Pawn->OwnSeat.mate.model)),G.weather.white>.2,Pawn->MaatShown.bWorks);
    }
    // The height: in whatever flies, and under the parachute it counts down.
    const bool Dropping=Walking && G.airborne && (G.skydive || G.chute), Under=G.Swimming() && Pawn->Lore.WordsTime<=0.;
    const bool High=(Aloft && (Host?Host->aloft:G.airborne)) || Dropping;
    const double Up=glass::Slide(glass::Id(KHeight),(High || Under) && !Launching?1.:0.,9.);
    static bool bWet=false; if(High || Under) bWet=Under;
    if(Up>.01) {
        const double X=(Walking?W-66.:W-276.)+(1.-Up)*(Walking?200.:420.), Y=H-142.;
        if(bWet) {
            const double Depth=FMath::Max(0.,G.Under()); const bool Below=Depth>.35;
            Gauge(*this,X,Y,196.,1.-FMath::Sqrt(FMath::Clamp(Depth/30.,0.,1.)),Below?Dash::Play::Diver:Dash::Play::Swimmer,FString::Printf(TEXT("%.0f M"),Depth),Ink(0x7fe9ff),Ink(0x1f74f5),Beat*4.);
        } else {
            const double Tall=FMath::Max(0.,Dropping?P.z-G.Floor(P.x,P.y,P.z):P.z);
            Gauge(*this,X,Y,196.,FMath::Sqrt(FMath::Clamp(Tall/700.,0.,1.)),Dropping?Dash::Play::Glide:Type.trick==Trick::Gift?Dash::Play::Sleigh:Family(Sort),FString::Printf(TEXT("%.0f M"),Tall),Ink(0x9ad7ff),Ink(0x36d06b),Dropping?Beat*5.:0.);
        }
    }
}

// The round buttons that come up round the little map when he stands still: pictures of what he can do, each with its key.
void FSketch::Corner(bool Shown)
{
    const auto& G=Pawn->Game;
    const bool Walking=G.active==Foot;
    // The arrow to the right does once more what this small picture shows.
    const int Once=Pad?Pawn->Wiel.Last.Again():-1; static const Dash::Part Plates[wiel::Aantal]={Dash::Play::Garage,Dash::Play::Chart,Dash::Play::Toys,Dash::Play::Star,Dash::Play::Shirt,Dash::Play::Sun,Dash::Play::Hug,Dash::Play::House};
    static const uint32 Tones[wiel::Aantal]={0x2f7df2,0x1fa6c8,0xffb21e,0x7b4be0,0x36c46b,0x5aa8ff,0xe8901c,0xd8384a};
    struct FKnob { const TCHAR* Button; Dash::Part Picture; uint32 Tint; double Size; bool Here; };
    const FKnob Knobs[]={
        // Everything he can take out is on the wheel (its button stands beside the little map). Here is only what has a button of its own as well.
        {Pad?TEXT("+"):TEXT("G"),Dash::Play::Garage,0x2f7df2,64.,!G.space.Busy()},
        {TEXT(">"),Once==wiel::Weer?Air():Plates[FMath::Max(0,Once)],Tones[FMath::Max(0,Once)],64.,Once>=0},
        {Pad?TEXT("<"):TEXT("X"),Dash::Play::Hug,0xe8901c,64.,G.pet.on && Walking},
        {Pad?TEXT("v"):TEXT("R"),Dash::Play::Again,0x8a63f0,64.,true}};
    const double Mx=126.,My=H-126.;
    double Turn=-92.;
    int Row=0;
    for(int i=0;i<4;i++) {
        const auto& Each=Knobs[i];
        if(!Each.Here) continue;
        // They come out of the map one after the other, and all go back at once.
        const double Out=glass::Spring(glass::Id(KCorner,i),Shown && glass::Slide(glass::Id(KCorner,20),Shown?1.:0.,5.,0.)>.10*Row?1.:0.,210.,18.);
        const double T=FMath::DegreesToRadians(Turn), R=60.+100.*Out;
        Turn+=23.6; Row++;
        if(Out<.04) continue;
        const uint32 Sign=uint32(Each.Picture.X)*4099u+uint32(Each.Picture.Y);
        const double New=glass::Since(glass::Id(KCorner,40+i),Sign), Hop=New<.5?.35*FMath::Sin(PI*New/.5):0.;
        Knob(Each.Picture,Each.Button,Mx+FMath::Cos(T)*R,My+FMath::Sin(T)*R,Each.Size*FMath::Min(1.15,Out)*(1.+Hop),i==3?0.:3.*FMath::Sin(Now*1.7+i),Ink(Each.Tint),FMath::Min(1.,Out*1.4));
        if(i==1 && Once==wiel::Potlood) { const double D=Each.Size*FMath::Min(1.15,Out); Coin(Mx+FMath::Cos(T)*R,My+FMath::Sin(T)*R,D,Ink(Each.Tint)); UIslandPenShow::Sign(*this,Mx+FMath::Cos(T)*R,My+FMath::Sin(T)*R,D*.82,0.); Key(TEXT(">"),Mx+FMath::Cos(T)*R-D*.36,My+FMath::Sin(T)*R+D*.38,D*.40); }
    }
    // And the way to the pause, small.
    const double Out=glass::Slide(glass::Id(KCorner,10),Shown?1.:0.,8.);
    if(Out>.02) {
        const double X=44.-90.*(1.-Out), Y=H-252.;
        Coin(X,Y,40.,Glass,Out); for(int i=-1;i<=1;i+=2) Plate(X+i*5.5,Y-5.,6.,16.,White,3.);
        Key(Pad?TEXT("Menu"):TEXT("Esc"),X,Y+18.,20.,Out);
    }
}

// Stars found so far. One that is new flies in from the middle, and the counter throws paper.
void FSketch::Purse(bool Shown)
{
    const auto& G=Pawn->Game;
    if(G.starTotal<=0) return;
    const bool Fresh=G.toast==Toast::Star || G.toast==Toast::AllStars;
    const double Age=Fresh?3.4-G.toastTime:99.;
    const double In=glass::Slide(glass::Id(KPurse),Shown || Fresh?1.:0.,Fresh?14.:8.);
    static int Told=-1; static bool bThrown=true;
    if(Told!=G.stars) { bThrown=Told<0; Told=G.stars; }
    if(In<.01) return;
    const double X=W-94.+240.*(1.-In), Y=50.;
    const bool All=G.stars>=G.starTotal, Flying=Fresh && Age<.62;
    if(!bThrown && Fresh && !Flying) { bThrown=true; glass::Burst(X-44.,Y,46,520.,0); glass::Burst(X-44.,Y,9,420.,1); }
    const double Bump=Fresh?FMath::Sin(PI*FMath::Clamp((Age-.6)/.45,0.,1.)):0.;
    Card(X+4.,Y,158.,54.,All?Lemon:Glass,27.);
    if(Bump>0.) Stamp(Dash::Rays,X-50.,Y,210.*Bump,210.*Bump,Ink(0xffe15a,float(.9*Bump)),Now*40.);
    Mark(Dash::Play::Star,X-50.,Y-2.,66.+Bump*34.,66.+Bump*34.,-10.+Bump*28.+3.*Beat);
    Label(FString::FromInt(Flying?FMath::Max(0,G.stars-1):G.stars),X+10.,Y,30.*(1.+.35*Bump),All?Navy:White,true,58.);
    Label(FString::Printf(TEXT("/%d"),G.starTotal),X+54.,Y+4.,17.,All?Navy:Ink(0xa9c4ff),true,44.);
    if(Flying) {
        // The way it takes: up a little first, then into the counter.
        const double T=FMath::Clamp(Age/.62,0.,1.), E=T*T*(3.-2.*T);
        const double Fx=FMath::Lerp(X0,X-50.,E), Fy=FMath::Lerp(H*.42,Y,E)-120.*FMath::Sin(PI*E), D=FMath::Lerp(150.,66.,E)*(T<.15?T/.15:1.);
        Stamp(Dash::Glow,Fx,Fy,D*2.4,D*2.4,Ink(0xffe15a,.8f)); Mark(Dash::Play::Star,Fx,Fy,D,D,-360.*(1.-E));
    }
}

// The pop-up for what he achieves: a picture that jumps out of its plate, and one word.
void FSketch::Hurray()
{
    const auto& G=Pawn->Game;
    if(G.toast==Toast::None || Pawn->Lore.Banners.Num() || G.toybox.round.piece>=0) return;    // not across the top of his loop
    const bool Racing=Pawn->Contest.Active();
    const double Age=3.4-G.toastTime, Leave=FMath::Clamp(G.toastTime/.25,0.,1.);
    Dash::Part Symbol=Dash::Play::Star;
    FString Cry,Under;
    bool Medals=false, Big=false;
    switch(G.toast) {
    case Toast::Star: Cry=TEXT("STER!"); Under=FString::Printf(TEXT("%d van %d"),G.toastValue,G.starTotal); Big=true; break;
    case Toast::AllStars: Cry=TEXT("ALLE STERREN!"); Under=TEXT("Kampioen van Westhaven"); Big=true; break;
    case Toast::Ring: Symbol=Dash::Play::Hoop; Cry=G.toastValue>1?FString::Printf(TEXT("RING x%d"),G.toastValue):FString(TEXT("RING!")); Under=TEXT("Pak de volgende"); break;
    case Toast::Strike: Symbol=Dash::Play::Pins; Cry=TEXT("STRIKE!"); Under=TEXT("Alles om!"); Big=true; break;
    case Toast::Smash: Symbol=Dash::Play::Boom; Cry=TEXT("BOEM!"); Under=FString::Printf(TEXT("%d omver"),G.toastValue); break;
    case Toast::Goal: Symbol=Dash::Play::Ball; Cry=TEXT("GOAL!"); Under=FString::Printf(TEXT("%d gescoord"),G.toastValue); Big=true; break;
    case Toast::Fire: Symbol=Dash::Play::Drop; Cry=TEXT("GEBLUST!"); Under=TEXT("Goed gedaan"); break;
    case Toast::Call: Symbol=G.call.service==Service::Fire?Dash::Play::Flame:Dash::Play::Siren; Cry=TEXT("MELDING!"); Under=UTF8_TO_TCHAR(StoryAt(G.toastValue).brief); break;
    case Toast::Aboard: Symbol=Dash::Play::Siren; Cry=TEXT("AAN BOORD!"); Under=FString(UTF8_TO_TCHAR(StoryAt(G.toastValue).bring))+TEXT(" ")+UTF8_TO_TCHAR(VenueAt(G.call.home).phrase); break;
    case Toast::Rescue: Cry=TEXT("GOED GEDAAN!"); Under=G.call.story>=0?FString(UTF8_TO_TCHAR(StoryAt(G.call.story).thanks)):FString(TEXT("Top!")); Medals=Big=true; break;
    case Toast::Work: {
        static const TCHAR* Thanks[]={TEXT("Top!"),TEXT("De wagen zit vol"),TEXT("Het zwembad loopt vol"),TEXT("Alles ligt erop"),TEXT("Wat een toren!"),TEXT("De straat is schoon"),TEXT("Het veld is klaar"),TEXT("De koeien smullen")};
        Cry=TEXT("GOED GEDAAN!"); Under=Thanks[FMath::Clamp(int(G.yards.task.job),0,7)]; Medals=Big=true; break;
    }
    case Toast::Weather: {
        static const TCHAR* Names[]={TEXT("ZON!"),TEXT("WOLKEN"),TEXT("REGEN!"),TEXT("ONWEER!"),TEXT("MIST"),TEXT("SNEEUW!")};
        static const TCHAR* Notes[]={TEXT("Lekker weer"),TEXT("Het wordt bewolkt"),TEXT("Spetter door de plassen"),TEXT("Bliksem in de verte"),TEXT("Je ziet niet ver"),TEXT("Alles wordt wit")};
        const Dash::Part Signs[]={Dash::Play::Sun,Dash::Play::Cloud,Dash::Play::Rain,Dash::Play::Storm,Dash::Play::Mist,Dash::Play::Snow};
        const int Which=FMath::Clamp(G.toastValue,0,5);
        Symbol=Signs[Which]; Cry=Names[Which]; Under=Notes[Which];
        break;
    }
    case Toast::Rainbow: Symbol=Dash::Play::Rainbow; Cry=TEXT("REGENBOOG!"); Under=TEXT("Kijk eens omhoog"); break;
    case Toast::Daytime: {
        static const TCHAR* Names[]={TEXT("GOEDEMORGEN!"),TEXT("MIDDAG"),TEXT("AVOND"),TEXT("NACHT")};
        static const TCHAR* Notes[]={TEXT("De zon komt op"),TEXT("De zon staat hoog"),TEXT("De zon gaat onder"),TEXT("Alle lichtjes gaan aan")};
        const Dash::Part Signs[]={Dash::Play::Dawn,Dash::Play::Noon,Dash::Play::Dusk,Dash::Play::Night};
        const int When=FMath::Clamp(G.toastValue,0,3);
        Symbol=Signs[When]; Cry=Names[When]; Under=Notes[When];
        break;
    }
    case Toast::Boom: Symbol=Dash::Play::Boom; Cry=TEXT("KABOEM!"); Under=TEXT("Niks aan de hand"); break;
    case Toast::Fresh: Symbol=Dash::Play::Gift; Cry=TEXT("EEN NIEUWE!"); Under=TEXT("Stap maar weer in"); break;
    case Toast::Skydive: Symbol=Dash::Play::Jump; Cry=TEXT("SPRING!"); Under=!Pad?TEXT("E  Parachute"):bank::Sony()?TEXT("Driehoek: parachute"):TEXT("Y  Parachute"); break;
    default: Symbol=Dash::Play::Glide; Cry=TEXT("GELAND!"); Under=TEXT("Mooi gedaan"); break;
    }
    // It lands with a bounce, and leaves upwards.
    const double In=FMath::Clamp(Age/.38,0.,1.), Land=1.-FMath::Pow(1.-In,3.)+.16*FMath::Sin(PI*In)*(1.-In)*2.;
    const bool Below=Racing || Pawn->bStory || Pawn->Lore.bPin || Pawn->Scout.on || G.call.stage>0 || OnDuty();
    const double K=(.4+.6*Land)*(.75+.25*Leave), Y=(Below?182.:128.)-40.*(1.-Land)-30.*(1.-Leave);
    const double Tall=36.*K, Wide=FMath::Clamp(FMath::Max(Length(Cry,Tall,true),Length(Under,15.*K))+150.*K,280.*K,520.*K), High=88.*K, X=X0+22.*K;
    if(Big) Stamp(Dash::Rays,X-Wide*.5+24.*K,Y,300.*K,300.*K,Ink(0xffe15a,float(.75*Leave)),Now*30.);
    Soft(X,Y,Wide+8.,High+8.,32.*K,Leave); Plate(X,Y,Wide+9.*K,High+9.*K,Faded(White,Leave),32.*K); Plate(X,Y,Wide,High,Faded(Lemon,Leave),28.*K); Shine(X,Y,Wide,High,28.*K,Leave);
    Mark(Symbol,X-Wide*.5+22.*K,Y-6.*K,128.*K,122.*K,-8.+14.*FMath::Sin(PI*In)+Beat*3.,FLinearColor(1.f,1.f,1.f,float(Leave)));
    Label(Cry,X+44.*K,Y-13.*K,Tall,Faded(Navy,Leave),true,Wide-126.*K);
    Label(Under,X+44.*K,Y+24.*K,15.*K,Faded(Ink(0x1757d6),Leave),false,Wide-126.*K);
    // Something finished hangs its three stars under the plate.
    if(Medals) for(int i=0;i<3;i++) {
        const double Drop=FMath::Clamp((Age-.25-i*.18)/.2,0.,1.);
        if(Drop>0.) Mark(Dash::Play::Star,X+(i-1)*60.*K+24.*K,Y+High*.5+22.*K*Drop,(i==1?64.:54.)*K,(i==1?64.:54.)*K,-12.+i*12.,i<G.toastValue?FLinearColor(1.f,1.f,1.f,float(Leave)):FLinearColor(.12f,.18f,.36f,float(Leave*.8)));
    }
}

void AIslandHUD::DrawHUD()
{
    PACE(Dashboard);
    Super::DrawHUD();
    AIslandPilot* Pawn=PlayerOwner?Cast<AIslandPilot>(PlayerOwner->GetPawn()):nullptr;
    if(!Canvas || !Pawn || Pawn->Sweep || Pawn->bPhoto) return;
    if(!Sheet) Sheet=LoadObject<UTexture2D>(nullptr,Dash::Asset);
    if(!Sheet) return;
    if(!PlaySheet) PlaySheet=LoadObject<UTexture2D>(nullptr,Dash::Play::Asset);
    if(!bHomeAsked) { bHomeAsked=true; HomeSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/House/T_House_Plaatjes.T_House_Plaatjes")); PenSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Pen/T_Pen_Potlood.T_Pen_Potlood")); }
        if(!WorkSheet) WorkSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Island/Scenery/T_WesthavenWork.T_WesthavenWork"));
    FSketch Pen(this,Canvas,Pawn);
    if(!Pawn->PetFaces.Num()) Pen.Dog(-1,0.,0.,0.);           // the dog of the wheel: fetched behind the curtain, not when he opens it for the first time
    glass::Step(Pen.Dt);
    // Every button gives a little when he presses it, and sounds. So does whatever he does with a key.
    static double Heard=99.; static uint32 Touched=0;
    const uint32 Under=Pen.Pointing && Pawn->Target.Act!=AIslandPilot::EAct::None?FSketch::Zone(Pawn->Target.Act,Pawn->Target.Value):0;
    if(Under && (PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton) || (Pawn->bPad && PlayerOwner->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) || (Pawn->Wiel.bKeys && PlayerOwner->WasInputKeyJustPressed(EKeys::Enter)))) { glass::Tap(Under); Pawn->Sounds.Click(ESound::pop,.55,1.); }
    else if(Pawn->ButtonAge<Heard && Pawn->ButtonAge<.05) Pawn->Sounds.Click(ESound::pop,.42,1.12);
    else if(Under && Under!=Touched) Pawn->Sounds.Click(ESound::pop,.10,1.75);
    Heard=Pawn->ButtonAge; Touched=Under;
    ON_SCOPE_EXIT { Pen.Cadeaus(); Pen.Erbij(); Pen.Confetti(); Pen.Curtain(); };
    Pawn->Zones.Reset();
    Pawn->Desk=FVector2D(Pen.W,Pen.H);
    if(Pawn->bWie) { Pen.WieBord(); return; }
    if(Pawn->bWaking || Pen.Nacht()) return;
    if(Pawn->bFilm) { Pen.Cinema(); return; }
    if(Pawn->bMap) { Pen.Chart(); return; }
    if(Pawn->bDress) { Pen.Closet(); return; }
    if(Pawn->bBrowse) { Pen.Trips(); return; }
    LastCard=-1;
    if(Pawn->bGarage && Pawn->Shelf.Num()) { Pen.Shop(); return; }
    if(Pawn->bHelp) { Pen.Pause(); return; }
    if(Pawn->bPapa) { Pen.Papa(); return; }
    if(Pawn->bSamen) { Pen.SamenBoard(); return; }
    if(Pawn->bTitle) return;
    const auto& G=Pawn->Game;
    // The wheel has the whole picture while it is there, and so has the row with the weather.
    ON_SCOPE_EXIT { Pen.Wielen(); };
    if(Pawn->Wiel.Busy()) return;
    // With the toy box open there is only that: the world, the pictures and what is said.
    if(G.toybox.open) { Pen.Toybox(); Pen.Tale(); return; }
    Pawn->PenShow->Draw(Pen);
    if(Pawn->PenShow->Points()) { Pen.Tale(); return; }
    if(Pawn->BlokShow->Open()) { Pawn->BlokShow->Wand(Pen); Pen.Tale(); return; }
    Pawn->BlokShow->Draw(Pen);
    Pen.Playing();
    Pawn->DrawAlbum(Canvas); Pawn->DrawBooth(Canvas);
}

void FSketch::Playing()
{
    const auto& G=Pawn->Game;
    const bool Walking=G.active==Foot;
    const Kind Sort=G.KindOf(G.active);
    const bool Car=Sort==Kind::Car, Boat=Sort==Kind::Boat, Air=Sort==Kind::Plane, Heli=Sort==Kind::Heli, Aloft=Air || Heli;
    const Trick Knack=G.Ride().trick;
    const double Speed=FMath::Abs(G.Player().speed);
    const bool Talking=Pawn->Lore.WordsTime>0. && !Pawn->Lore.Words.IsEmpty(), Racing=Pawn->Contest.Active();
    const bool Still=Speed<1. && !G.airborne;
    // While the rocket goes up the picture is all there is to see.
    const bool Launching=Pawn->LaunchCam>=0.;
    // What he can do besides waits until he has stood still for a moment, so that nothing flits in and out as he walks about.
    static double Rest=9.; Rest=Speed<1. && !Launching?(G.airborne?FMath::Min(Rest,.3):Rest+Dt):0.;
    bCalm=Rest>.45 || (Pawn->bTest && Still);
    Kijker();
    if(!Launching) { SamenGame(); SamenKijk(); SamenChest(); SamenHeads(); SamenHand(); SamenSticker(); SpelGlas(); Boekje(); }
    Meters(Launching);
    RailBoard(!Launching && Pawn->Lore.WordsTime<=0.);
    if(!Racing) Purse(bCalm && !Launching);
    // What he has done for each service so far: only while he is at it.
    const Service Duty=G.Duty();
    const double Served=glass::Slide(glass::Id(KRescue),!Racing && bCalm && (Duty!=Service::None || G.call.stage>0)?1.:0.,8.);
    if(Served>.01) {
        const double X=W-104.+260.*(1.-Served), Y=112.;
        Card(X,Y,178.,46.,Glass,23.);
        const Dash::Part Signs[]={Dash::Play::Siren,Dash::Play::Flame,Dash::Play::Smile};
        for(int i=0;i<3;i++) { Mark(Signs[i],X-62.+i*56.,Y-1.,34.,34.); Label(FString::FromInt(G.rescues[i+1]),X-36.+i*56.,Y,18.,White,true,24.); }
    }
    Hurray();
    // An emergency call: what to do, how far it is and which way.
    if(G.call.stage>0 && G.call.stage<4 && G.call.story>=0) {
        const Call& Job=G.call;
        const Story& Tell=StoryAt(Job.story);
        const auto Tone=Job.service==Service::Police?Ink(0x1757d6):Job.service==Service::Fire?Ink(0xe2401c):Ink(0x14a05a);
        const double Wide=600.,Y=56.,Left=X0-Wide*.5+44.,Right=X0+Wide*.5-46.;
        Card(X0,Y,Wide,78.,Glass,30.);
        Coin(Left,Y,82.,White); Coin(Left,Y,74.,Tone);
        if(Job.service==Service::Medic) Stamp(Dash::Plus,Left,Y,70.+3.*Beat,70.+3.*Beat,White);
        else Mark(Job.service==Service::Fire?Dash::Play::Flame:Dash::Play::Siren,Left,Y-2.,68.,68.,Beat*5.);
        // Beside a friend at the wheel of that ride he is in it already, and reads what his friend reads.
        const auto& Driver=G.company.all[size_t(FMath::Clamp(G.company.host,0,Company::Most-1))];
        const bool Mine=Duty==Job.service || (G.company.Busy() && Driver.model>0 && Game::ServiceOf(ModelAt(Driver.model))==Job.service);
        const bool Working=Job.stage==2 && Tell.task!=Task::Catch;
        FString Line;
        if(!Mine) Line=TEXT("Stap weer in!");
        else if(Working) Line=UTF8_TO_TCHAR(Tell.busy);
        else if(Job.stage==3) Line=FString(UTF8_TO_TCHAR(Tell.bring))+TEXT(" ")+UTF8_TO_TCHAR(VenueAt(Job.home).phrase);
        else if(Job.clock<5.5) Line=UTF8_TO_TCHAR(Tell.brief);
        else Line=FString(UTF8_TO_TCHAR(Tell.go))+TEXT(" ")+UTF8_TO_TCHAR(VenueAt(Job.place).phrase);
        Label(Line,X0-6.,Working?Y-14.:Y,20.,White,false,Wide-210.);
        if(Working) Bar(X0-6.,Y+17.,330.,20.,Job.busy,Lemon);
        const Pose& Goal=Job.Target();
        const Pose& Me=G.Player();
        const double Range=FMath::Sqrt(FMath::Square(Goal.x-Me.x)+FMath::Square(Goal.y-Me.y));
        // The same way as the arrows on the road, when those go there.
        const double Bearing=FMath::RadiansToDegrees((Pawn->Scout.on && !Pawn->Lore.bPin?Pawn->WayHeading():FMath::Atan2(Goal.y-Me.y,Goal.x-Me.x))-Pawn->ViewYaw);
        Pointer(Right,Y-4.,62.,Bearing-90.,Working?-1.:Range,Blue);
    }
    const bool Rowed=Pawn->SamenRowOpen(), Paired=Rowed || (G.twosome.Busy() && island::Twosome::Long(G.twosome.what)>0.);      // the pictures of what they can do, or a hug: that has the picture
    Corner(bCalm && !Launching && !Talking && !Racing && !G.Swimming() && !Paired);
    if(bCalm && Walking && !Launching && !Talking && !Racing && !G.Swimming() && !G.space.Busy() && !G.Hauled() && !Paired) Toybox();
    // How he gets going, beside the yellow card: never on top of him or his ride.
    {
        const bool Magic=G.Shifter() && G.mayFly, Carried=G.Hauled() || G.riding>=0 || G.space.Busy() || G.Swimming();
        const int Which=Walking?wiel::Lopen:Magic?wiel::Toveren:Boat?wiel::Varen:Air?wiel::Vliegen:Heli?wiel::Heli:wiel::Rijden;
        const bool Moves=!Carried && (Walking?Speed>1. && !G.airborne:Magic || Aloft?G.airborne:Speed>4.);
        const bool Free=!Carried && !Paired && !Launching && !Talking && !Racing && !G.airborne && !Pawn->Lore.Banners.Num() && !(G.yards.Claims(G) && (G.yards.Busy() || G.yards.Can(G)));
        // Beside the car, the door or the animal stands the button for it. Together with the yellow card that is two pictures of a button: then this one waits.
        const bool Shows=Wijzer(Free && !Rowed);
        // Whoever has come some way in the story has walked and driven.
        const bool Knows=Pawn->bTest || Pawn->Wiel.Knows[Pawn->bPad].Knows(Which,Pawn->Wiel.Today.day) || ((Which==wiel::Lopen || Which==wiel::Rijden) && (Pawn->Saga.done || G.stars>0));
        const double Up=FirstSteps.Step(Which,Knows,Moves,Speed<1. && Free && !Shows && !Pawn->BlokShow->Op(),FMath::Min(.1,double(Hud->GetWorld()->GetDeltaSeconds())));
        if(Up>0.) {
            const double In=FromSeat(), Y=H-60.-76.*In+110.*FMath::Square(1.-Up), X=FMath::Lerp(X0+280.,BesideDial(),In);
            const TCHAR* Button=Which==wiel::Lopen?(Pad?TEXT("LS"):TEXT("WASD")):Which==wiel::Toveren?(Pad?TEXT("A"):TEXT("Spatie")):Pad?TEXT("RT"):TEXT("W");
            Card(X,Y,188.,60.,White,30.);
            Key(Button,X-82.+KeyWide(Button,36.)*.5,Y-1.,36.);
            Mark(Which==wiel::Lopen?Dash::Play::Walk:Which==wiel::Toveren?Dash::Play::Rocket:Dash::Play::Gas,X+34.,Y-14.+Beat*2.,84.,88.,Beat*3.);
            if(!Pad && Which!=wiel::Lopen && Which!=wiel::Toveren) Mark(Dash::Play::MouseLeft,X+82.,Y-2.,40.,52.,5.);
        }
    }
    if(!Paired) { Ask(); Hands(); }
    // Ten, nine, eight: everybody near the base counts along, on foot or in a ride, but not the train passing by;
    // and when he pressed the button himself, or a friend sits on top, he hears it wherever he is.
    const Spaceport& Base=G.space; bool Friend=false; for(const auto& M:Base.mates) Friend|=M.aboard;
    const bool ByBase=FMath::Square(G.Player().x-RocketX)+FMath::Square(G.Player().y-RocketY)<760.*760.;
    if(Base.aboard || Base.pressed || Friend || (ByBase && G.rail.aboard<0)) {
        const bool Counting=Base.stage==Spaceport::Counting && Base.clock<=10., Go=Base.stage==Spaceport::Rising && Base.clock<1.8;
        if(Go) { const double K=1.+.5*FMath::Max(0.,1.-Base.clock*5.); Mark(Dash::Play::Rocket,X0-190.*K,196.,120.*K,120.*K,-12.); Shout(TEXT("START!"),X0+20.,196.,74.*K,Lemon,420.); }
        else if(Counting) {
            const double Part=1.-FMath::Frac(Base.clock), Size=158.*(1.22-.22*FMath::Min(1.,Part*3.5));
            Coin(X0,200.,Size+12.,White); Coin(X0,200.,Size,Base.clock<3.?Ink(0xe2401c):Ink(0x173780)); Arc(Dash::Ring,X0,200.,Size,-90.,-90.+360.*(1.-Part),Lemon,Lemon);
            Label(FString::FromInt(FMath::CeilToInt(FMath::Max(.01,Base.clock))),X0-3.,198.,Size*.46,White,true);
        }
    }
    // What goes on with his ride just now: under the story when that is there, else in its place.
    const double Down=glass::Slide(glass::Id(KTag),Pawn->bStory && !Racing && (bCalm || Pawn->Lore.EarnAge<4. || Pawn->Lore.LevelAge<4.)?1.:0.,8.);
    const double Ty=56.+100.*Down;
    const auto Tag=[&](Dash::Part Picture,const TCHAR* Button,const FString& Word,double Wide,FLinearColor Tone,double Turn) {
        Card(18.+Wide*.5,Ty,Wide,60.,Tone,30.);
        const bool Night=Tone.R<.5f || Tone.G<.3f; double X=74.;
        if(Button) { X=18.+14.+KeyWide(Button,36.); Key(Button,18.+14.+KeyWide(Button,36.)*.5,Ty-1.,36.); }
        else Mark(Picture,48.,Ty-4.,82.,74.,Turn);
        const double End=18.+Wide-(Button?80.:16.);
        Label(Word,(X+End)*.5+(Button?2.:8.),Ty,19.,Night?White:Navy,false,End-X-8.);
        if(Button) Mark(Picture,18.+Wide-40.,Ty-5.,82.,74.,Turn);
    };
    // On foot in the snow: the first throws, and whenever a snowman stands close by.
    const auto OnSnow=[&] {
        if(G.active!=Foot || G.toybox.open || G.fair.Busy() || G.spel.busy || !G.kerst.Snowy(G)) return false;      // on a toy his hands are full
        if(G.kerst.thrown<3) return true;
        for(const auto& M:G.kerst.men) if(G.kerst.Stands(M) && std::hypot(M.x-G.Player().x,M.y-G.Player().y)<16.) return true;
        return false;
    };
    const bool Tow=G.active==Launch && (G.CanTow() || G.towing || G.delivered>11.);
    const bool Event=!Racing && (G.run!=Free || G.show>0.);
    if(Tow || Event) {
        const bool Done=Tow?G.delivered>11.:G.run==Free;
        const Run Current=G.run==Free?G.result:G.run;
        const bool Record=Done && G.personalBest;
        const double Age=Tow?3.:Done?3.2-G.show:G.elapsed, Hop=FMath::Sin(PI*FMath::Clamp(Age/.24,0.,1.));
        const double X=164.,Y=Ty+14.-13.*Hop,Wide=292.;
        Card(X,Y,Wide,84.,Done?Lemon:Glass,30.);
        const auto TextColor=Done?Navy:White;
        const bool Own=!Done && !Tow && Current==Jump && Ride(G.model[G.active],70.,Y-4.,112.,84.,-8.+Beat*4.);
        if(!Own) Mark(Done?Dash::Play::Trophy:Tow?Dash::Play::Hook:Dash::Play::Flag,68.,Y-5.,96.,92.,-8.+Beat*4.);
        if(Tow) {
            Label(Done?TEXT("Gered!"):G.towing?TEXT("Naar de haven"):TEXT("Pak de boot"),212.,Y-15.,18.,TextColor,false,180.);
            if(G.towing && !Done) Label(FString::Printf(TEXT("%.0f M"),Distance(G.Player(),Game::Home(Launch))),212.,Y+16.,25.,Lemon,true);
            else if(!Done) { Key(Pad?TEXT("LB"):TEXT("H"),176.,Y+17.,32.); Label(TEXT("Slepen"),240.,Y+17.,17.,TextColor); }
        } else {
            const TCHAR* Events[]={TEXT(""),TEXT("Sprong"),TEXT("Brugsprint"),TEXT("Haven"),TEXT("Bergmeer"),TEXT("Zuidmeer")};
            Label(Record?TEXT("Nieuw record!"):Events[Current],212.,Y-19.,17.,Done?Navy:Mint,false,176.);
            if(Current==Jump && !Done) { Key(Pad?TEXT("A"):TEXT("Spatie"),172.,Y+15.,32.); Label(TEXT("Salto!"),252.,Y+15.,18.,White,false,80.); }
            else Label(Current==Jump?FString::Printf(TEXT("%.0f M"),G.score):FString::Printf(TEXT("%.2f S"),Done?G.score:G.elapsed),212.,Y+14.,32.,TextColor,true);
        }
    } else if(Racing) {
        // The race has the corner to itself.
    } else if(G.stadion.plays && (G.stadion.Has() || (G.stadion.keeper && G.stadion.match.ball.shot))) {
        // In the match: with the ball the button is a shot or a pass, and in the goal it is a dive.
        const bool Dives=!G.stadion.Has(), Shot=!Dives && G.stadion.match.Target(G.stadion.me)==-2;
        Tag(Dives?Dash::Play::Hand:Dash::Play::Ball,Pad?TEXT("A"):TEXT("Spatie"),Dives?TEXT("Duik!"):Shot?TEXT("Schiet!"):TEXT("Speel!"),Pad?226.:282.,Shot || Dives?Lemon:Glass,Shot?Beat*8.:-4.+Beat*3.);
    } else if(Car && G.motion.skid>.58 && FMath::Abs(G.motion.slip)>.1) {      // spinning wheels alone are no drift
        Mark(Dash::Play::Tyre,72.,Ty,96.,84.,-6.+Beat*4.); Shout(TEXT("DRIFT!"),196.,Ty,38.,Lemon);
    } else if(const int Wenk=Pawn->BlokShow->Rit->Wenk()) {
        // The block car and the block robot: one of the buttons that he did not find yet.
        const struct { const TCHAR *Pads,*Keys,*Word; Dash::Part Picture; } Each[]={{TEXT("LB"),TEXT("H"),TEXT("Word een robot!"),Dash::Play::Star},{TEXT("A"),TEXT("Spatie"),TEXT("Leg een weg!"),Dash::Play::Drive},{TEXT("LB"),TEXT("H"),TEXT("Word een auto!"),Dash::Play::Car},
            {TEXT("X"),TEXT("F"),TEXT("Graven!"),Dash::Play::Hand},{TEXT("X"),TEXT("F"),TEXT("Pak en gooi!"),Dash::Play::Ball},{TEXT("B"),TEXT("C"),TEXT("Dansen!"),Dash::Play::Music}};
        const auto& Now1=Each[Wenk-1]; Tag(Now1.Picture,Pad?Now1.Pads:Now1.Keys,Now1.Word,(Pad || Now1.Keys[1]==0?170.:226.)+10.5*FCString::Strlen(Now1.Word),Glass,-5.+Beat*3.);
    } else if(Knack==Trick::Own && G.wagens.count<2 && G.wagens.aboard>1.5 && G.wagens.aboard<14.) {
        // What this one can do, until he found it out.
        const FString Word=FString(UTF8_TO_TCHAR(wagen::Word(G.Ride().id)))+TEXT("!");
        Tag(Dash::Play::Star,Pad?TEXT("LB"):TEXT("H"),*Word,190.+11.*Word.Len(),Glass,-5.+Beat*3.);
    } else if(Air && G.airborne && G.airTime<4.) Tag(Dash::Play::Again,Pad?TEXT("LB"):TEXT("H"),TEXT("Rol!"),190.,Glass,Now*140.);
    else if((Car || (Heli && G.airborne)) && (Knack==Trick::Siren || Knack==Trick::Hose)) {
        // Emergency rides: one button for the lights, and the fire engine sprays by itself.
        const bool Hose=Knack==Trick::Hose, Idle=G.call.stage==0 && G.Duty()!=Service::None;
        Tag(Hose?Dash::Play::Drop:Dash::Play::Siren,Pad?TEXT("LB"):TEXT("H"),G.hose>=0?TEXT("Blussen!"):G.siren?(Hose && Idle?TEXT("Zoek brand"):TEXT("Sirene aan")):Idle?TEXT("Melding!"):TEXT("Sirene"),264.,G.siren?Lemon:Glass,G.siren?Beat*9.:0.);
    } else if(Boat && G.Dives(G.active) && !G.airborne && (G.dives || G.Depth(G.Player())>0.)) {
        // The submarine: one press and it goes down, one more and it comes up. Only where it is deep enough.
        Tag(G.dives?Dash::Play::Height:Dash::Play::Diver,Pad?TEXT("A"):TEXT("Spatie"),G.dives?TEXT("Omhoog"):TEXT("Duiken"),Pad?230.:286.,Glass,-5.+Beat*3.);
    } else if(Knack==Trick::Gift) {
        // The sleigh: into the air first, and there the presents. Up there the hint stays until he has found the key.
        if(!G.airborne && !Heli) Tag(Dash::Play::Sleigh,Pad?TEXT("A"):TEXT("Spatie"),TEXT("Vliegen!"),Pad?220.:286.,Glass,-5.+Beat*3.);
        else Tag(Dash::Play::Gift,Pad?TEXT("LB"):TEXT("H"),G.kerst.dropped?FString::Printf(TEXT("%d"),G.kerst.dropped):FString(TEXT("Pakjes!")),G.kerst.dropped?200.:250.,Glass,-5.+Beat*3.);
    } else if(OnSnow()) {
        Tag(Dash::Play::Snowman,Pad?TEXT("LB"):TEXT("H"),TEXT("Sneeuwbal!"),266.,Glass,-5.+Beat*3.);
    } else if(Heli && !G.airborne) Tag(Dash::Play::Heli,Pad?TEXT("A"):TEXT("Spatie"),TEXT("Omhoog"),Pad?230.:286.,Glass,-5.+Beat*3.);
    else if(Car && Knack==Trick::Hop && !G.airborne && Speed>4.) Tag(Dash::Play::Jump,Pad?TEXT("A"):TEXT("Spatie"),TEXT("Spring!"),Pad?220.:276.,Glass,Beat*4.);
    if(!Rowed || W>1500.) Compass();
    if(Racing) Grid();
    if(!Racing && !Launching) Labour(Hud->WorkSheet);
    Tale();
}

// While he plays something of his house or his ship: the keys that do it, as pictures of keys. For a while when he begins, and again when he lets go of them.
void FSketch::Hands() const
{
    const auto& G=Pawn->Game;
    static double Shown=0.,Idle=0.,WasAt=0.; static int Was=0;
    const auto& Claw=G.speel.claws[size_t(FMath::Max(0,G.speel.machine))]; const auto& Bat=G.hockey.side[FMath::Max(0,G.hockey.mine)];
    const int What=G.werf.zwaai.mine?14:!G.Playing()?G.kussen.holds?10:G.pan.holds?12:0:G.speel.machine>=0?1:G.kast.On()?13:G.toneel.On()?2:G.dek.does==DekGame::Climb?3:G.dek.does==DekGame::Surf?4:G.golf.state!=Golf::Off?5:G.hockey.mine>=0?6:G.helming?7:G.reading.on?8:G.drijf.mine>=0?9:G.slaap.On() && G.slaap.at<Slaap::Dims?11:0;
    // What moves under his keys: as long as that changes he has found them.
    const double At=What==1?Claw.u+Claw.v+G.speel.drops:What==2?G.toneel.x+G.toneel.tricks+G.toneel.leaps:What==3?G.dek.high+G.dek.across:What==4?G.dek.vu+G.dek.tricks:What==5?G.golf.aim+G.golf.power:What==6?Bat.u+Bat.v:What==7?G.voyage.helm+G.voyage.wish:What==9?G.drijf.stroke+G.drijf.leaps:What==10?double(G.kussen.swings):What==11?G.slaap.turn:What==12?double(G.pan.tosses):What==14?G.werf.zwaai.plane.at.x+G.werf.zwaai.plane.at.y:What==13?G.kast.crew[size_t(FMath::Max(0,G.kast.mine))].x+G.kast.beams:double(G.reading.page);
    if(What && What!=Was) { Was=What; Shown=0.; Idle=0.; }
    Idle=FMath::Abs(At-WasAt)>.001?0.:Idle+Dt; WasAt=At;
    if(What) Shown+=Dt; else Shown=0.;
    const double Up=glass::Slide(glass::Id(KHands),What && (Shown<6. || Idle>5.)?1.:0.,7.);
    if(Up<.01 || !Was) return;
    // Left and right, or all four; and the long key when it does something.
    const bool bFour=Was==1 || Was==2 || Was==3 || Was==6 || Was==7 || Was==9 || Was==10 || Was==12 || Was==14, bLong=Was<=5 || Was>=9;
    const FString First=Pad?TEXT("LS"):bFour?TEXT("WASD"):TEXT("A - D"), Second=Pad?TEXT("A"):TEXT("Spatie");
    const double A=KeyWide(First,38.), B=bLong?KeyWide(Second,38.):0., Wide=A+B+(bLong?66.:44.), X=X0+206.+Wide*.5, Y=H-60.+110.*FMath::Square(1.-Up);
    Card(X,Y,Wide,62.,White,30.);
    Key(First,X-Wide*.5+22.+A*.5,Y-1.+(bLong?0.:2.*Beat),38.);
    if(bLong) Key(Second,X+Wide*.5-22.-B*.5,Y-1.+2.*Beat,38.);
}
// In a ride the middle of the screen is his: his car from behind, or his own wheel and dials. The cards of the keys then stand left of the big dial, and of
// the height when he flies. 0: in the middle, 1: there. Only the jump out of a plane, seen from behind, stays large and in the middle.
double FSketch::FromSeat() const { const auto& G=Pawn->Game; return glass::Slide(glass::Id(KPrompt,1),G.active!=Foot && (!G.airborne || Pawn->OwnSeat.Wants(G))?1.:0.,5.); }
double FSketch::BesideDial() const { return W-338.-(Pawn->Game.airborne?152.:0.); }

// The yellow card at the bottom: the one thing the E key does here, as a picture.
void FSketch::Ask() const
{
    // Held on the controller: putting back. The ring fills, and letting go is changing his mind.
    if(const double Part=Pawn->Fingers.Back.part; Pad && Part>.12) {
        Coin(X0,H*.5,104.,White); Mark(Dash::Play::Again,X0,H*.5,78.,78.,-Now*260.); Arc(Dash::Ring,X0,H*.5,132.,-90.,-90.+360.*FMath::Clamp(Part,0.,1.),Coral,Coral);
        Card(X0,H*.5+88.,190.,42.,Glass,21.); Label(TEXT("Terugzetten"),X0,H*.5+88.,19.,White,false,170.);
    }
    const auto& G=Pawn->Game;
    const bool Walking=G.active==Foot, Boat=G.KindOf(G.active)==Kind::Boat, Aloft=G.KindOf(G.active)==Kind::Plane || G.KindOf(G.active)==Kind::Heli;
    // High enough to jump: tell him the parachute is one button away.
    const bool Leap=Aloft && G.airborne && !G.CanExit() && G.Player().z-G.Floor(G.Player().x,G.Player().y,G.Player().z)>45.;
    const bool May=!Pawn->Contest.Active() && Pawn->LaunchCam<0. && !G.Swimming() && ((G.skydive && Walking) || Leap || (!G.airborne && (Walking || bCalm)));
    const FString Verb=May?Pawn->Prompt():FString();
    if(Verb.IsEmpty()) return;
    const bool Locked=Boat && !G.CanExit(), Jumping=Leap || G.skydive;
    const double New=glass::Since(glass::Id(KPrompt),int64(GetTypeHash(Verb))), Pop=New<.35?.12*FMath::Sin(PI*New/.35):0., K=1.+Pop, Y=H-60.-Pawn->BlokShow->Ruimte();        // never on his row of blocks
    if(Locked) { Card(X0,Y,300.,58.,White,29.); Label(Verb,X0,Y,19.,Navy,false,260.); return; }
    // In a ride it is a small card beside the big dial, with the picture alone.
    const double In=FromSeat(), Middle=FMath::Lerp(X0,BesideDial(),In), Wide=FMath::Lerp(356.,176.,In)*K;
    Card(Middle,Y,Wide,FMath::Lerp(68.,62.,In)*K,Lemon,34.);
    Key(Pawn->UseSign(),Middle-Wide*.5+FMath::Lerp(40.,36.,In),Y-1.+1.5*Beat,FMath::Lerp(48.,42.,In));
    bool Front=false;
    const bool ByRail=G.rail.aboard>=0 || (Walking && (G.rail.Boardable(G,Front)>=0 || G.rail.AtLever(G)>=0));
    const double Px=Middle+Wide*.5-54., Py=Y-15.+Beat*2.5;
    const TCHAR* Deed=Walking?Pawn->NookWords(G.nook):nullptr;
    if(Walking && G.slaap.On()) Mark(Dash::Play::Sun,Px,Py-2.,92.,92.,Now*8.);                       // out of bed: the sun, not a parachute
    else if(Jumping || (G.space.aboard && Verb==TEXT("Springen!"))) Mark(Dash::Play::Glide,Px,Py-4.,108.,108.,-4.);
    else if(G.dieren.Busy()) Mark(Dash::Play::Dino,Px,Py-4.,100.,96.,-4.);
    else if(Walking && Verb==TEXT("Klaar") && (G.Playing() || Pawn->HomeLife.Scope>0.)) Mark(Dash::Play::StepOut,Px,Py,112.,96.,-3.);
    else if(Walking && G.rail.AtWheel(G)) Mark(Dash::Play::Chest,Px,Py-2.,104.,100.,-4.);
    else if(ByRail) Mark(Dash::Play::Train,Px,Py,104.,96.,-4.);
    else if(G.space.trip==Spaceport::Floating) {
        const auto There=G.ruimte.Near(G); using O=Ruimte::Offer;
        Mark(There==O::Sledge?Dash::Play::Sleigh:There==O::Zoef?Dash::Play::Rocket:There==O::Off?Dash::Play::StepOut:There==O::Lights?Dash::Play::Star:There==O::Flag?Dash::Play::Flag:There==O::Bite?Dash::Play::Pizza:Dash::Play::House,Px,Py,96.,92.,-4.);
    }
    else if(G.space.aboard || G.space.AtLift(G) || G.space.AtButton(G)) Mark(Dash::Play::Rocket,Px,Py,96.,96.,-6.);
    else if(G.space.AtSuit(G)) Mark(Dash::Play::Shirt,Px,Py,92.,90.,-6.);
    else if(const auto Dino=G.dinos.Near(G); Walking && Dino!=Dinos::Offer::Nothing && Dino!=Dinos::Offer::Stroke) Mark(Dino==Dinos::Offer::Melon || Dino==Dinos::Offer::Mount || Dino==Dinos::Offer::Off?Dash::Play::Dino:Dino==Dinos::Offer::Down?Dash::Play::Again:Dash::Play::Jump,Px,Py-4.,100.,96.,-4.);
    else if(const auto Dier=G.dieren.Near(G); Walking && (Dier==Dieren::Offer::Mount || Dier==Dieren::Offer::Achter || Dier==Dieren::Offer::Off || Dier==Dieren::Offer::Pick)) Mark(Dier==Dieren::Offer::Pick?Dash::Play::Hug:Dash::Play::Dino,Px,Py-4.,100.,96.,-4.);
    else if(Walking && (Dier==Dieren::Offer::Appel || Dier==Dieren::Offer::Gooi)) Mark(Dier==Dieren::Offer::Gooi?Dash::Play::Ball:Dash::Play::Gift,Px,Py-4.,94.,94.,-4.);
    else if(const TCHAR* Yard=Pawn->WerfWords(); Walking && Yard) Mark(WerfPicture(G,Verb),Px,Py-4.,104.,96.,-4.);
    else if(Walking && G.schat.Near(G)) Mark(Dash::Play::Chest,Px,Py-2.,104.,100.,-4.);
    else if(const TCHAR* Story=Walking?Pawn->RegieWords():nullptr; Story && Verb==Story) Mark(RegiePicture(G),Px,Py-3.,104.,100.,-4.);
    else if(const TCHAR* Toy=Walking?Pawn->HamletWords():nullptr; Toy && Verb==Toy) Mark(Verb==TEXT("Slaan!")?Dash::Play::Music:Verb==TEXT("Blazen!")?Dash::Play::Horn:Verb==TEXT("Toveren!")?Dash::Play::Flame:Verb==TEXT("Spuiten!")?Dash::Play::Rain:Dash::Play::Jump,Px,Py-3.,98.,96.,-4.);
    else if(Walking && Verb==TEXT("Aaien")) Mark(Dash::Play::Hug,Px,Py-4.,104.,100.,-3.);
    else if(Weide::Toy Toy=Weide::None; Walking && [&] { int Side=0; if(G.spel.busy) Toy=G.spel.Play().weide.me.on; else G.spel.Play().weide.Near(G,Toy,Side); return Toy!=Weide::None; }()) Mark(G.spel.busy?Dash::Play::StepOut:Toy==Weide::Wip?Dash::Play::Jump:Toy==Weide::Plons?Dash::Play::Drop:Toy==Weide::Trek?Dash::Play::Palm:Toy==Weide::Zwaai?Dash::Play::Glide:Toy==Weide::Koe?Dash::Play::Hug:Dash::Play::Pins,Px,Py-4.,98.,96.,-4.);
    else if(Walking && (G.fair.Busy() || G.fair.Near(G)!=Park::None || G.pencil.Busy() || G.pencil.Near(G)>=0)) Mark(Dash::Play::Ferris,Px,Py-4.,100.,100.,-4.);
    else if(Walking && G.fair.treats.Near(G)>=0) Mark(G.fair.treats.Near(G)==Treats::Throwing?Dash::Play::Ball:Dash::Play::Gift,Px,Py-4.,94.,94.,-4.);
    else if(Deed && Verb==Deed) Mark(NookPicture(G.spots[G.nook].id),Px,Py,96.,90.,-6.);
    else if(Walking && G.company.Busy()) Mark(Dash::Play::StepOut,Px,Py,112.,96.,-3.);
    else if(Walking && Pawn->Samen && G.company.lift>=0) Kid(Pawn->Samen->Buddies[G.company.lift].Face,G.company.lift,Px,Py+4.,76.);
    else if(Walking && Pawn->Samen && G.company.hand>=0) Kid(Pawn->Samen->Buddies[G.company.hand].Face,G.company.hand,Px,Py+4.,76.);
    else if(const TCHAR* Together=Walking?Pawn->TownWords():nullptr; Together && Verb==Together) {
        if(Verb==TEXT("Knuffel!")) Mark(Dash::Play::Hug,Px,Py-3.,104.,100.,-3.); else if(Verb==TEXT("Dansen!")) Mark(Dash::Play::Music,Px,Py-3.,96.,96.,-4.);
        else if(Verb==TEXT("Selfie!")) Mark(Dash::Play::Photo,Px,Py-3.,100.,92.,-4.); else Mark(Dash::Play::Hand,Px,Py-3.,96.,100.,-8.);
    }
    else if(!Walking) Mark(Dash::Play::StepOut,Px,Py,112.,96.,-3.);
    else if(!Ride(G.model[G.Nearby()],Px-6.,Py+2.,140.,96.,-3.)) Mark(Family(G.KindOf(G.Nearby())),Px,Py,112.,92.,-4.);
    if(In<.02) Label(Verb,X0-22.,Y,21.,Navy,false,160.);
}
