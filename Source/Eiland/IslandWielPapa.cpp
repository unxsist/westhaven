// "Voor papa": what is behind the small gear of the pause, two seconds away. Calm rows with one picture each, and what is chosen stands lit. A second page has all the
// buttons of the game, and the players are behind the third (IslandSpelers*.cpp).
#include "IslandPaint.h"
#include "IslandGrafiek.h"
#include "IslandSamenBank.h"
#include "GameFramework/PlayerController.h"

using namespace island;

namespace
{
enum ERow { Stem, Muziek, Kijken, Hand, Gevoel, Plaatjes, Beeld, Taal, Pijlen, Zicht, Rijen };
enum EDoe { DoeKnoppen, DoeSpelers, DoeNog, DoeOpnieuw };
struct FRij { const TCHAR* Title; TArray<const TCHAR*> Words; };
const FRij& Rij(int Which)
{
    static const FRij All[Rijen]={
        {TEXT("Stem"),{TEXT("Uit"),TEXT("Rustig"),TEXT("Extra")}},{TEXT("Muziek"),{TEXT("Uit"),TEXT("Zacht"),TEXT("Aan")}},{TEXT("Kijksnelheid"),{TEXT("Rustig"),TEXT("Gewoon"),TEXT("Snel")}},
        {TEXT("Helpende hand"),{TEXT("Uit"),TEXT("Aan")}},{TEXT("Rijden voelt"),{TEXT("Nieuw"),TEXT("Zoals eerst")}},{TEXT("Plaatjes van knoppen"),{TEXT("Vanzelf"),TEXT("Controller"),TEXT("Toetsen")}},
        {TEXT("Beeld"),{TEXT("Vanzelf"),TEXT("Laag"),TEXT("Middel"),TEXT("Hoog"),TEXT("Ultra")}},{TEXT("Taal"),{TEXT("Nederlands"),TEXT("English")}},{TEXT("Pijlen op de weg"),{TEXT("Uit"),TEXT("Aan")}},
        {TEXT("Kijken"),{TEXT("Van buiten"),TEXT("Van binnen")}}};
    return All[Which];
}
}
bool AIslandPilot::PapaSees() const { return Game.active!=Foot || OwnSeat.rides || seat::Eyes::Free(Game); }

int AIslandPilot::PapaNow(int Row1) const
{
    switch(Row1) {
    case Stem: return Voice.Mode();
    case Muziek: return FMath::Clamp(Voice.Volume,0,2);
    case Kijken: return FMath::Clamp(MousePace,0,2);
    case Hand: return Game.wens.hulp==speler::Groot?0:1;
    case Gevoel: return Game.wens.oud?1:0;
    case Plaatjes: return Game.wens.invoer;
    case Beeld: return grafiek::Vanzelf()?0:grafiek::Nu()+1;
    case Taal: return taal::Nu();
    case Pijlen: return Saga.guiding?1:0;
    default: return (Game.active!=Foot || OwnSeat.rides?OwnSeat.Wants(Game):OwnEyes.wish)?1:0;
    }
}

void AIslandPilot::PapaPick(int Row1,int Value)
{
    ButtonAge=0.;
    if(Row1<0 || Row1>=Rijen || Value<0 || Value>=Rij(Row1).Words.Num() || Value==PapaNow(Row1)) return;
    switch(Row1) {
    case Stem: Voice.SetMode(Value); break;
    case Muziek: Voice.Volume=Value; break;
    case Kijken: MousePace=Value; break;
    case Hand: Game.wens.hulp=Value?speler::Gewoon:speler::Groot; break;
    case Gevoel: Game.wens.oud=Value==1; break;
    case Plaatjes: Game.wens.invoer=Value; break;
    case Beeld: grafiek::Kiezen(Value?Value-1:grafiek::Standen); break;
    case Taal: taal::Volgende(); Voice.Taal(taal::Nu()==taal::Engels); taal::Borden(this); break;
    case Pijlen: Saga.guiding=Value==1; break;
    default: SeatToggle(); break;
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_PAPA %d is %d"),Row1,PapaNow(Row1));
    SaveProgress();
}

void AIslandPilot::PapaOpen(bool bOpen)
{
    if(bOpen) { bHelp=bSamen=bBrowse=false; Wiel.Page=0; }
    bPapa=bOpen; RestartProgress=0.; Focus=FZone(); ButtonAge=0.; bMenuStick=true; Fingers.Hush=true;
    Sounds.Click(ESound::pop,.35,bOpen?.9:.75);
}

void AIslandPilot::PapaRead(APlayerController* PC,double,double,double Dt)
{
    const auto Key=[&](FKey K) { return PC->IsInputKeyDown(K); };
    const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); };
    const auto Cycle=[&](int Row1) { PapaPick(Row1,(PapaNow(Row1)+1)%Rij(Row1).Words.Num()); };
    const bool Click=Press(EKeys::LeftMouseButton)||(bPad && Press(EKeys::Gamepad_FaceButton_Bottom))||(Wiel.bKeys && Press(EKeys::Enter));
    // Back: from the drawing of the buttons to the rows, and from the rows to the world.
    if(Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right)||(Click && Target.Act==EAct::Back)) { if(Wiel.Page) { Wiel.Page=0; ButtonAge=0.; Focus=FZone(); } else PapaOpen(false); return; }
    if(Press(EKeys::Gamepad_Special_Right)||Press(EKeys::F1)) { PapaOpen(false); return; }
    if(Click && Target.Act==EAct::PapaRij) PapaPick(Target.Value/16,Target.Value%16);
    if(Click && Target.Act==EAct::PapaDoe) {
        ButtonAge=0.;
        if(Target.Value==DoeKnoppen) { Wiel.Page=1; Focus=FZone(); }
        else if(Target.Value==DoeSpelers) { SpelersPapa(); return; }
        else if(Target.Value==DoeNog && !Saga.resting && Voice.Repeat()) { if(Lore.Line==Voice.Latest()) Lore.WordsTime=Lore.WordsLife; PapaOpen(false); return; }
    }
    // The keys of the old pause, for whoever knows them.
    if(Press(EKeys::J)) Cycle(Stem);
    if(Press(EKeys::L)) Cycle(Muziek);
    if(Press(EKeys::Q) && PapaSees()) Cycle(Zicht);
    if(Press(EKeys::K)) Cycle(Kijken);
    if(Press(EKeys::P)) Cycle(Pijlen);
    if(Press(EKeys::Y)) Cycle(Taal);
    if(Press(EKeys::F) && !bank::On()) Cycle(Beeld);
    // Beginning again is held: a tap never wipes the records of today.
    const bool Presses=Key(EKeys::LeftMouseButton)||(bPad && Key(EKeys::Gamepad_FaceButton_Bottom))||(Wiel.bKeys && Key(EKeys::Enter)), On=Target.Act==EAct::PapaDoe && Target.Value==DoeOpnieuw;
    const bool Held=Key(EKeys::R)||(Presses && On), Starts=Press(EKeys::R)||(Click && On);
    RestartProgress=Held && (Starts || RestartProgress>0.)?RestartProgress+Dt/1.2:0.;
    if(RestartProgress>=1.) {
        Game.Restart();
        GarageShown=-1; ViewYaw=0.; ViewPitch=-.18; CameraWait=0.; Zoom=1.; TripIndex=0;
        PapaOpen(false);
    }
}

void FSketch::Papa()
{
    auto& W1=Pawn->Wiel; const auto& G=Pawn->Game; const bool bTall=H>900.; const double Open=glass::Slide(glass::Id(980,W1.Page),1.,10.,0.);
    Rect(Ink(0x041335,.86f),0.,0.,W,H);
    Mark(Dash::Play::Gear,X0-572.,54.,52.,52.,Now*10.); Label(W1.Page?TEXT("Alle knoppen"):TEXT("Voor papa"),X0-532.,54.,34.,White,true,420.,-1);
    { const double X=X0+508.; const bool Over=Spot(EAct::Back,0,X,54.,170.,60.); const double K=Lift(EAct::Back,0,Over); Card(X,54.,164.*K,52.*K,Over?Lemon:Ink(0xeaf1ff),26.); Key(Pad?TEXT("B"):TEXT("Esc"),X-48.,53.,32.); Label(TEXT("Terug"),X+28.,54.,19.,Navy,false,84.); }
    if(W1.Page) { Buttons(Open); Finger(); return; }
    // How long he has played today.
    { const int Min=W1.Today.Minutes(); const FString Long=Min<60?FString::Printf(TEXT("Vandaag gespeeld: %d minuten"),Min):FString::Printf(TEXT("Vandaag gespeeld: %d uur en %d minuten"),Min/60,Min%60); Label(Long,X0+60.,56.,19.,Ink(0xc5d7ff),false,560.); }
    const Dash::Part Signs[Rijen]={Dash::Play::Mic,Dash::Play::Music,Dash::Play::Look,Dash::Play::Hand,Dash::Play::Wheel,Dash::Play::Rat,Dash::Play::Photo,Dash::Play::Speech,Dash::Play::Bend,Dash::Play::Walk};
    const TCHAR* const Keys[Rijen]={TEXT("J"),TEXT("L"),TEXT("K"),nullptr,nullptr,nullptr,TEXT("F"),TEXT("Y"),TEXT("P"),TEXT("Q")};
    const double Gap=bTall?122.:88., Top=bTall?170.:136., A=590., B=bTall?96.:76.;
    for(int i=0;i<Rijen;i++) {
        const double X=X0+(i%2?302.:-302.), Y=Top+(i/2)*Gap+(1.-Open)*26.; const auto& R=Rij(i); const int On=Pawn->PapaNow(i), Many=R.Words.Num();
        const bool Off=(i==Beeld && bank::On()) || (i==Zicht && !Pawn->PapaSees());                 // two halves on one PC have a picture of their own; and in the train he looks as he looks
        Card(X,Y,A,B,Ink(0x16306c,.95f),24.,Open);
        Mark(Signs[i],X-A*.5+42.,Y-2.,56.,54.,0.,Off?FLinearColor(.45f,.5f,.62f,1.f):White);
        if(!Pad && Keys[i]) Key(Keys[i],X-A*.5+18.,Y-B*.5+14.,21.);
        const double Left=X-A*.5+78., Room=Many>3?338.:Many>2?300.:252., Right=X+A*.5-12.; Label(R.Title,Left,Y,19.,Off?Ink(0x8fa0c4):White,false,A-Room-104.,-1);
        const double Cell=Room/Many; Plate(Right-Room*.5,Y,Room+6.,B-24.,Ink(0x0a1a44),20.);
        for(int k=0;k<Many;k++) {
            const double Px=Right-Room+(k+.5)*Cell; const bool Over=!Off && Spot(EAct::PapaRij,i*16+k,Px,Y,Cell-3.,B-28.), Lit=k==On; const double K=Off?1.:Lift(EAct::PapaRij,i*16+k,Over,.04);
            if(Lit || Over) Plate(Px,Y,(Cell-6.)*K,(B-32.)*K,Off?Ink(0x3c4c74):Lit?Lemon:Ink(0x3a62b8),17.); if(Over && Lit) Nine(Dash::Rim,Px,Y,(Cell-6.)*K,(B-32.)*K,17.,64.,White);
            Label(R.Words[k],Px,Y,Many>3?14.:16.,Lit && !Off?Navy:Off?Ink(0x8fa0c4):White,false,Cell-16.);
        }
    }
    // Below them what he can do.
    const double Low=bTall?Top+5.*Gap+70.:H-94., Wide=bTall?226.:226.; const bool bSay=Pawn->Voice.Mode() && !Pawn->Voice.Latest().IsNone() && !Pawn->Saga.resting;
    const auto Doe=[&](int What,double X,Dash::Part Picture,const TCHAR* Word,const TCHAR* Under,const TCHAR* Button,bool bCan) {
        const bool Over=bCan && Spot(EAct::PapaDoe,What,X,Low,Wide,96.); const double K=bCan?Lift(EAct::PapaDoe,What,Over,.04):1.;
        Card(X,Low,Wide*K,92.*K,!bCan?Ink(0x3c4c74):Over?Lemon:Ink(0xeaf1ff),28.); const double Part=What==DoeOpnieuw?FMath::Clamp(Pawn->RestartProgress,0.,1.):0.;
        Coin(X-Wide*.5+48.,Low,66.,White); if(Part>0.) Arc(Dash::Ring,X-Wide*.5+48.,Low,78.,-90.,-90.+360.*Part,Coral,Coral);
        Mark(Picture,X-Wide*.5+48.,Low-1.,52.,50.,What==DoeOpnieuw?-Now*(Part>0.?400.:0.):0.);
        Label(Word,X+36.,Low-(Under?10.:0.),18.,bCan?Navy:Ink(0xa9b7d6),false,Wide-104.); if(Under) Label(Under,X+36.,Low+14.,13.,bCan?Ink(0x1757d6):Ink(0x8fa0c4),false,Wide-104.);
        if(Button && !Pad) Key(Button,X-Wide*.5+16.,Low-38.,24.);
    };
    const double Each=Wide+16.;
    Doe(DoeKnoppen,X0-Each*1.5,Dash::Play::Hand,TEXT("Alle knoppen"),nullptr,nullptr,true); Doe(DoeSpelers,X0-Each*.5,Dash::Play::Smile,TEXT("Spelers"),nullptr,nullptr,true);
    Doe(DoeNog,X0+Each*.5,Dash::Play::Speech,TEXT("Nog eens"),TEXT("Wat moest ik doen?"),nullptr,bSay); Doe(DoeOpnieuw,X0+Each*1.5,Dash::Play::Again,TEXT("Opnieuw"),TEXT("Houd vast"),TEXT("R"),true);
    Finger();
}

// Every button there is, as the pause used to show the six of the moment: a picture, the button and one word.
void FSketch::Buttons(double Open)
{
    const bool bTall=H>900.; struct FCell { const TCHAR *Pads,*Keys,*Word; Dash::Part Picture; };
    namespace P=Dash::Play; static const TCHAR* Heads[4]={TEXT("Altijd"),TEXT("Te voet"),TEXT("In de auto"),TEXT("In de lucht en op zee")};
    static const FCell All[4][6]={
        {{TEXT("Touch"),TEXT("Tab"),TEXT("Het wiel"),P::Star},{TEXT("+"),TEXT("G"),TEXT("Garage"),P::Garage},{TEXT(">"),TEXT("M"),TEXT("Nog een keer"),P::Chart},{TEXT("<"),TEXT("X"),TEXT("Hond"),P::Hug},{TEXT("v"),TEXT("R"),TEXT("Terugzetten"),P::Again},{TEXT("R3"),TEXT("Q"),TEXT("Van binnen"),P::Look}},
        {{TEXT("LS"),TEXT("WASD"),TEXT("Lopen"),P::Walk},{TEXT("A"),TEXT("Spatie"),TEXT("Spring"),P::Jump},{TEXT("Y"),TEXT("E"),TEXT("Instappen"),P::StepIn},{TEXT("X"),TEXT("E"),TEXT("Doen"),P::Hand},{TEXT("L3"),TEXT("Shift"),TEXT("Sprint"),P::Sprint},{TEXT("RT"),TEXT("H"),TEXT("Gooien"),P::Ball}},
        {{TEXT("RT"),TEXT("W"),TEXT("Gas"),P::Gas},{TEXT("LT"),TEXT("S"),TEXT("Rem"),P::Brake},{TEXT("Y"),TEXT("E"),TEXT("Uitstappen"),P::StepOut},{TEXT("RB"),TEXT("Shift"),TEXT("Turbo"),P::Flame},{TEXT("B"),TEXT("C"),TEXT("Drift"),P::Tyre},{TEXT("LB"),TEXT("H"),TEXT("Toeter"),P::Horn}},
        {{TEXT("RT"),TEXT("W"),TEXT("Vliegen"),P::Plane},{TEXT("A"),TEXT("Spatie"),TEXT("Omhoog"),P::Height},{TEXT("B"),TEXT("C"),TEXT("Omlaag"),P::Land},{TEXT("Y"),TEXT("E"),TEXT("Parachute"),P::Glide},{TEXT("LB"),TEXT("H"),TEXT("Kunstje"),P::Star},{TEXT("X"),TEXT("F"),TEXT("Water spuiten"),P::Drop}}};
    // While he wears one of his suits the row on foot says what that one does.
    static const FCell Pakken[3][6]={
        {{TEXT("LS"),TEXT("WASD"),TEXT("Lopen"),P::Walk},{TEXT("A"),TEXT("Spatie"),TEXT("Slingeren"),P::Glide},{TEXT("B"),TEXT("C"),TEXT("Omlaag"),P::Land},{TEXT("Y"),TEXT("E"),TEXT("Loslaten"),P::Hand},{TEXT("RB"),TEXT("Shift"),TEXT("Sneller"),P::Sprint},{TEXT("RT"),TEXT("H"),TEXT("Net gooien"),P::Ball}},
        {{TEXT("LS"),TEXT("WASD"),TEXT("Lopen"),P::Walk},{TEXT("A"),TEXT("Spatie"),TEXT("Zweven"),P::Glide},{TEXT("B"),TEXT("C"),TEXT("Duiken"),P::Land},{TEXT("Y"),TEXT("E"),TEXT("Loslaten"),P::Hand},{TEXT("RB"),TEXT("Shift"),TEXT("Sneller"),P::Sprint},{TEXT("RT"),TEXT("H"),TEXT("Touw naar boven"),P::Height}},
        {{TEXT("LS"),TEXT("WASD"),TEXT("Lopen"),P::Walk},{TEXT("A"),TEXT("Spatie"),TEXT("Vliegen"),P::Plane},{TEXT("B"),TEXT("C"),TEXT("Omlaag"),P::Land},{TEXT("Y"),TEXT("E"),TEXT("Landen"),P::Jump},{TEXT("RB"),TEXT("Shift"),TEXT("Sneller"),P::Flame},{TEXT("RS"),TEXT("Muis"),TEXT("Kijken"),P::Look}}};
    const int Pak=int(Pawn->Game.heldpak.pak);
    const double Gap=bTall?226.:146., Top=bTall?210.:156., Across=162.;
    for(int r=0;r<4;r++) {
        const double Y=Top+r*Gap+(1.-Open)*24.; Card(X0,Y,1228.,Gap-14.,Ink(0x16306c,.95f),28.,Open);
        Label(Pak && r==1?TEXT("In je pak"):Heads[r],X0-520.,Y,20.,Lemon,true,170.);
        for(int c=0;c<6;c++) {
            const FCell& Q=Pak && r==1?Pakken[Pak-1][c]:All[r][c]; const double X=X0-338.+c*Across, Up=bTall?1.3:1.;
            const TCHAR* const Word=!Pad && r==0 && c==2?TEXT("Kaart"):Q.Word;
            if(r==0 && c==0) WielSign(X+8.,Y-14.*Up,72.*Up); else Mark(Q.Picture,X+8.,Y-14.*Up,92.*Up,80.*Up); const FString Button=Pad?Q.Pads:Q.Keys; const double Cap=KeyWide(Button,30.*Up); Key(Button,X-66.+Cap*.5,Y-40.*Up,30.*Up);
            Label(Word,X+6.,Y+46.*Up,16.*Up,White,false,Across-16.);
        }
    }
}
