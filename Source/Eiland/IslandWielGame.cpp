// One button, eight pictures: his hands on the wheel, what each picture does, the weather as a row, what the arrow to the right remembers, and which buttons
// he knows by now. The rules are in IslandWiel.h (Tests/Wiel.cpp), how it looks in IslandWielShow.cpp, what is behind the gear in IslandWielPapa.cpp.
#include "IslandPaint.h"
#include "IslandPotloodShow.h"
#include "IslandSamenBank.h"
#include "IslandSamenGame.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ScopeExit.h"

using namespace island;

namespace
{
int Today() { static double Asked=-99.; static int Day=0; if(const double Now=FPlatformTime::Seconds(); Now-Asked>20.) { Asked=Now; Day=int((FDateTime::Now()-FDateTime(2000,1,1)).GetDays()); } return Day; }
const TCHAR* const LogNames[]={TEXT("garage"),TEXT("map"),TEXT("toybox"),TEXT("pencil"),TEXT("clothes"),TEXT("weather"),TEXT("dog"),TEXT("home")};
}

// ---------------------------------------------------------------- where it can be, and what each picture does
// Not over another screen, not in a film, not while the lights of a race count down. Everywhere else: on foot, in every ride, in the water, in the air, with the toy box open.
bool AIslandPilot::WielMay() const
{
    return !InMenu() && !bWaking && LaunchCam<0. && !Contest.Holding() && !(Contest.stage==Contest::Finished && Contest.since>2.) && Contest.Podium()<0. && !Wiel.bSky;
}

bool AIslandPilot::WielCan(int Which) const
{
    const bool Racing=Contest.Active();
    switch(Which) {
    case wiel::Garage: return !Racing && Game.splash<=0. && Shelf.Num()>0;
    case wiel::Kaart: return !Game.space.aboard;
    case wiel::Speelgoed: case wiel::Potlood: return !Racing && !Game.space.Busy() && Game.toybox.round.piece<0 && (Game.toybox.open || Game.pencil.open || !Game.Hauled() || Game.pencil.Busy());
    case wiel::Kleren: return !Racing && !Game.space.Busy() && (!Game.Hauled() || Game.heldpak.Busy());
    case wiel::Hond: return Game.pet.on || (!Racing && !Game.space.Busy() && !Game.Hauled());
    case wiel::Huis: return !Game.space.aboard && !Contest.Holding();
    default: return true;
    }
}

void AIslandPilot::WielDo(int Which,Control& C)
{
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIEL chose %s%s"),Which>=0 && Which<wiel::Aantal?LogNames[Which]:TEXT("nothing"),WielCan(Which)?TEXT(""):TEXT(", not here"));
    if(Which<0 || Which>=wiel::Aantal) return;
    if(!WielCan(Which)) { Wiel.NoWhich=Which; Wiel.No=0.; Sounds.Click(ESound::pop,.45,.55); return; }
    Wiel.Last.Chose(Which);
    switch(Which) {
    case wiel::Garage: OpenGarage(); break;
    case wiel::Kaart: OpenMap(); break;
    case wiel::Speelgoed: C.build=!Game.toybox.open; break;
    case wiel::Potlood: Wiel.bPen=!Game.pencil.open; break;
    case wiel::Kleren: Wiel.bSky=Wiel.bKast=true; Wiel.SkyAge=0.; Wiel.Late=0.; Wiel.Went=0.; Focus={EAct::Lucht,Game.heldpak.pak==held::Pak::Geen?20+HeldKeus.Laatst:20}; ButtonAge=0.; Wiel.bKeys=ByKeys(); break;      // his own clothes, the three suits, the dressing room (IslandHeldKast.cpp)
    case wiel::Weer: Wiel.bSky=true; Wiel.SkyAge=0.; Wiel.Late=0.; Wiel.Went=0.; Focus={EAct::Lucht,SkyNow()}; ButtonAge=0.; Wiel.bKeys=ByKeys(); break;
    case wiel::Hond:
        // His dog comes. Nobody there yet: then he chooses one, in the wardrobe where they live.
        if(Game.pet.on) C.whistle=true; else { OpenWardrobe(false); Wardrobe.Tab=4; Wardrobe.Row=0; }
        break;
    default:
        for(const Spot& S:Atlas->Spots()) if(!FCStringAnsi::Strcmp(S.name,"Mijn huis")) {
            FPlace To; To.Name=UTF8_TO_TCHAR(S.name); To.X=S.x; To.Y=S.y; To.Sort=S.sort; To.Trip=S.trip; To.Seen=S.mark; To.Rank=S.rank; To.Yaw=S.yaw;
            Game.toybox.open=Game.pencil.open=false; JumpTo(To); break;
        }
        break;
    }
}

// Whoever opens a row with a key goes on with the keys: the next Enter takes the picture that is lit, without an arrow first.
bool AIslandPilot::ByKeys() const { const auto* PC=::Cast<APlayerController>(GetController()); return PC && !bPad && (PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::E)); }
void AIslandPilot::WielShut() { if(Wiel.Ring.open) Wiel.Ring.Close(); if(Wiel.bSky) { Wiel.bSky=Wiel.bKast=false; Focus=FZone(); ButtonAge=0.; } }

// ---------------------------------------------------------------- his hands
int AIslandPilot::WielRead(Control& C,APlayerController* PC,double Lx,double Ly,double Rx,double Ry,double Dt)
{
    auto& R=Wiel.Ring; FSamen* S=Samen.Get();
    const auto Key=[&](FKey K) { return PC->IsInputKeyDown(K); };
    const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); };
    const bool bSony=bank::Sony(), bAlt=Key(EKeys::LeftAlt)||Key(EKeys::RightAlt), bLinked=S && S->Link.In();      // Alt and Tab is Windows, not him
    wiel::Hands H;
    H.press=(Press(EKeys::Tab) && !bAlt)||Press(bank::Touch())||(!bSony && Press(EKeys::Gamepad_Special_Left));
    H.down=(Key(EKeys::Tab) && !bAlt)||Key(bank::Touch())||(!bSony && Key(EKeys::Gamepad_Special_Left));
    // The other sort of controller has one small button for the wheel and for his friends: somebody who asks him something goes first, and so does what lies between two who
    // stand together when he holds it for long without pointing at anything.
    if(!bSony && S && Press(EKeys::Gamepad_Special_Left) && S->Invite.Who>=0) { SamenPress(); return 2; }
    if(!bSony && bLinked && R.open && R.holding && !R.seen && Key(EKeys::Gamepad_Special_Left)) {
        if(Press(EKeys::Gamepad_FaceButton_Bottom)) { R.Close(); SamenPoint(); Fingers.Hush=true; return 2; }
        if(R.held>1.2) { R.Close(); SamenPress(); return 2; }
    }
    H.lx=Lx; H.ly=Ly; H.rx=Rx; H.ry=Ry;
    if(R.open) {
        H.mx=(Pointer.X-Wiel.Middle.X)/FMath::Max(1.,Wiel.Reach.X); H.my=(Pointer.Y-Wiel.Middle.Y)/FMath::Max(1.,Wiel.Reach.Y); H.moved=PointerAge<=0. && MouseStir>6.; H.click=Press(EKeys::LeftMouseButton);
        H.stepX=int(Press(EKeys::Right)||Press(EKeys::D)||Press(EKeys::Gamepad_DPad_Right))-int(Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::Gamepad_DPad_Left));
        H.stepY=int(Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::Gamepad_DPad_Down))-int(Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::Gamepad_DPad_Up));
        H.yes=Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Bottom);
        H.no=Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::Gamepad_Special_Right);
    }
    R.calm=Wiel.bSky;
    const wiel::Zegt Said=R.Step(H,Dt,WielMay() && !SamenRowOpen(),!bLinked);
    if(R.pick>=0 || Said!=wiel::Zegt::Niets) bMouseGo=bMouseStop=false;
    // What he was doing goes on while he looks: the plane flies, the car rolls and straightens out. With a friend there the world goes on as fast as ever, so then he lets the gas go.
    const auto Goes=[&] {
        C=Wiel.Goes; const Pose& P=Game.Player();
        if(bLinked && Game.active!=Foot && !Game.airborne) { C.go=0.; C.brake=P.speed>3.?.35:0.; }
        if(bLinked && Game.active==Foot) C.go=C.brake=C.steer=0.;
        Wiel.Goes.steer*=FMath::Exp(-Dt*1.6); Wiel.Late+=Dt;
    };
    if(Said==wiel::Zegt::Open) {
        const Control& G=Chase.given; Wiel.Goes=Control(); Wiel.Goes.go=G.go; Wiel.Goes.brake=Game.active==Foot || Game.Player().speed>1.?G.brake:0.; Wiel.Goes.steer=G.steer; Wiel.Goes.up=G.up; Wiel.Goes.boost=G.boost; Wiel.Goes.viewYaw=G.viewYaw; Wiel.Goes.viewPitch=G.viewPitch;
        Wiel.Middle=Desk*.5; Pointer=Wiel.Middle; PointerAge=99.; Wiel.Drawn=0.; Wiel.Late=0.; Zones.Reset(); Target=FZone();
        Sounds.Click(ESound::whoosh,.30,1.55); Sounds.Click(ESound::pop,.40,1.2);
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIEL open at %.2f"),Game.time);
    }
    if(Said==wiel::Zegt::Beweegt) { static const double Scale[8]={1.,1.122,1.26,1.498,1.682,1.498,1.26,1.122}; Sounds.Click(ESound::pop,.32,1.05*Scale[R.pick]); }
    if(Said==wiel::Zegt::Kiest) {
        Fingers.Hush=true; Sounds.Click(ESound::ding,.42,1.15); Wiel.Knows[bPad].Did(wiel::HetWiel,Today());
        WielDo(R.chosen,C); return 2;
    }
    if(Said==wiel::Zegt::Dicht) { Fingers.Hush=true; Sounds.Click(ESound::pop,.30,.8); return 2; }
    if(R.open) { Goes(); Chase.Look(Game,C,{},Dt); return 1; }
    if(Wiel.bSky) {
        if(!SkyRead(C,PC,Lx,Ly,Dt) || H.press) { WielShut(); Fingers.Hush=true; Sounds.Click(ESound::pop,.30,.8); return 2; }
        const Control Asked=C; Goes(); C.weather=Asked.weather; C.clock=Asked.clock;
        const hand::Two Round=Fingers.Look.Step(Rx,Ry,MousePace,Dt); Chase.Look(Game,C,{0.,0.,Round.x,Round.y,false,0},Dt);      // he looks up at the sky he made
        return 1;
    }
    if(!InMenu() && Press(EKeys::Gamepad_DPad_Right) && !Game.toybox.open && !PenShow->Points() && LaunchCam<0.) {
        // Once more what he chose last. While a line comes out behind his ride it puts the pencil away: the circle is for going down there.
        const int Which=Game.pencil.open?int(wiel::Potlood):Wiel.Last.Again();
        Wiel.Again=0.;
        if(Which<0 || !WielCan(Which)) { Sounds.Click(ESound::pop,.20,.7); return 0; }
        if(Which==wiel::Kleren && HeldKeus.bSnel) { KastPick(Game.heldpak.pak==held::Pak::Geen?20+HeldKeus.Laatst:20); return 2; }      // his suit, on and off with one press
        Sounds.Click(ESound::pop,.42,1.12); WielDo(Which,C); if(Wiel.bPen) { Wiel.bPen=false; C.pen.take=true; }
        return 2;
    }
    return 0;
}

// ---------------------------------------------------------------- the weather and the hour as a row of pictures
namespace
{
constexpr Climate Skies[6]={Climate::Sunny,Climate::Cloudy,Climate::Rain,Climate::Snow,Climate::Storm,Climate::Mist};
}
int AIslandPilot::SkyNow() const { for(int i=0;i<6;i++) if(Skies[i]==Game.weather.now) return i; return 0; }

void AIslandPilot::SkyPick(int Which)
{
    if(Wiel.bKast) { KastPick(Which); return; }
    if(Which<0 || Which>10) return;
    Weather& W=Game.weather; ButtonAge=0.; glass::Tap(glass::Id(64u+uint32(EAct::Lucht),Which));
    if(Which<6) { Game.SkyTo(Skies[Which]); static const double Tone[6]={1.26,1.12,.94,1.5,.7,.84}; Sounds.Click(Which==3?ESound::magic_sparkle:ESound::ding,.42,Tone[Which]); }
    else if(Which<10) { Game.HourTo(Daypart(Which-6)); static const double Tone[4]={1.33,1.12,.94,.75}; Sounds.Click(ESound::ding,.42,Tone[Which-6]); }
    else { Game.kerst.Pull(Game); Sounds.Click(Game.kerst.Dressed()?ESound::magic_sparkle:ESound::chime_star,.6); SaveProgress(); }
    Wiel.Haste=3.2; Wiel.bTell=true;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIEL sky %d: now %d, towards %.1f"),Which,int(W.now),W.warp);
}

// False: he is done with it.
bool AIslandPilot::SkyRead(Control& C,APlayerController* PC,double Lx,double Ly,double Dt)
{
    const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); };
    Wiel.SkyAge+=Dt;
    if(Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::Gamepad_Special_Right)) return false;
    if(!Wiel.bKast) {
        C.weather=Press(EKeys::T); C.clock=Press(EKeys::N); if(C.weather || C.clock) { Wiel.Haste=3.2; Focus.Value=-1; }      // the two keys do what they always did
        if(Press(EKeys::I)) SkyPick(10);
    }
    const bool Click=Press(EKeys::LeftMouseButton);
    if(Click && Wiel.SkyAge>.2) { if(Target.Act==EAct::Lucht) { Focus=Target; SkyPick(Target.Value); } else if(Target.Act==EAct::None) return false; }
    else if((bPad || Wiel.bKeys) && Wiel.SkyAge>.2 && (Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Bottom)) && Focus.Act==EAct::Lucht) SkyPick(Focus.Value);
    return true;
}

// ---------------------------------------------------------------- every picture of the game, whatever he does
void AIslandPilot::WielAfter(const Control& C,double Dt)
{
    auto& W=Wiel; const int Day=Today(), Sort1=bPad?1:0; const double Speed=FMath::Abs(Game.Player().speed); const bool Walking=Game.active==Foot, Plays=!InMenu() && !bWaking;
    W.No+=Dt; W.Again+=Dt; W.Drawn+=Dt;
    ON_SCOPE_EXIT { W.DeedAge=9.; };
    if(bTest && !FParse::Param(FCommandLine::Get(),TEXT("IslandHand"))) { W.Was=Game.active; return; }
    if(Plays) W.Today.Step(Dt,Day);
    if(W.Kept.day!=W.Today.day || W.Today.Minutes()>=W.Kept.Minutes()+5 || (bHelp && W.Today.Minutes()!=W.Kept.Minutes())) W.Kept=W.Today;      // once in a while is enough for the disk
    if(!Plays) return;
    // Which buttons he used by himself.
    auto& L=W.Knows[Sort1];
    if(W.Was!=Game.active) {
        if(C.use) L.Did(W.Was==Foot?wiel::Instappen:Walking?wiel::Uitstappen:-1,Day);
        W.Was=Game.active; W.Went=0.; W.bInRide=false;
    } else if(W.DeedAge<=0.) L.Did(wiel::Doen,Day);
    if(!W.bInRide) {
        const Kind K=Game.KindOf(Game.active); const bool Magic=Game.Shifter() && Game.mayFly, Carried=Game.Hauled() || Game.riding>=0 || Game.space.Busy() || Game.Swimming();
        const bool Moves=!Carried && (Walking?Speed>1. && !Game.airborne:Magic || K==Kind::Plane || K==Kind::Heli?Game.airborne:Speed>4.);
        W.Went=Moves?W.Went+Dt:0.;
        if(W.Went>.6) { W.bInRide=true; L.Did(Walking?wiel::Lopen:Magic?wiel::Toveren:K==Kind::Boat?wiel::Varen:K==Kind::Plane?wiel::Vliegen:K==Kind::Heli?wiel::Heli:wiel::Rijden,Day); }
    }
}
