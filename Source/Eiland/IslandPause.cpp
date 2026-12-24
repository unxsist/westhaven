// The pause: large pictures of where he can go, his own figure showing what the keys do, and small in the corner the
// switches for his father. The old list of trips stands here as well.
#include "IslandPaint.h"
#include "IslandSamenBank.h"
#include "IslandGrafiek.h"

using namespace island;

void FSketch::Pause()
{
    const auto& G=Pawn->Game;
    const bool Walking=G.active==Foot;
    const Vehicle Mine=Walking?G.Nearby():G.active;
    const Kind Sort=G.KindOf(G.active);
    const bool Car=Sort==Kind::Car, Boat=Sort==Kind::Boat, Air=Sort==Kind::Plane, Aloft=Air || Sort==Kind::Heli;
    const Trick Knack=G.Ride().trick;
    const double Open=glass::Slide(glass::Id(200),1.,9.,0.);
    // In half a screen (two play side by side) it is as wide as it is high: the pictures stand in two rows then, and are larger.
    const bool bTall=H>900.; const double Room=FMath::Max(0.,H-1072.)*.25;
    const bool bSeat=!Walking || Pawn->OwnSeat.rides || seat::Eyes::Free(G), bTwo=SamenShown();       // the two buttons beside VERDER
    const auto Come=[&](int Row) { return (1.-FMath::Clamp(Open*1.6-Row*.16,0.,1.))*70.; };     // the rows arrive one after the other
    Rect(Ink(0x041335,float(.70*Open)),0.,0.,W,H);
    Stamp(Dash::Glow,X0,H*.36,W*1.1,H*1.5,Ink(0x2f7df2,float(.30*Open)));
    // ---- The name of the game, and the way back into it.
    Logo(X0-318.,(bTall?130.+Room:96.)-Come(0),bTall?390.:340.,Open,FMath::Frac(Now*.16)*3.,0.);
    {
        const double X=X0+232., Y=(bTall?128.+Room:94.)-Come(0);
        const bool Over=Spot(EAct::Resume,0,X,Y,430.,112.);
        const double K=Lift(EAct::Resume,0,Over,.04), Hop=2.5*Beat;
        Soft(X,Y,430.*K,108.*K,48.); Plate(X,Y,430.*K+9.,108.*K+9.,White,50.); Plate(X,Y,430.*K,108.*K,Over?Ink(0xffe763):Lemon,46.); Shine(X,Y,430.*K,108.*K,46.);
        Mark(Dash::Play::Go,X-140.,Y-2.,106.+Hop,112.+Hop,0.);
        Label(TEXT("VERDER"),X+34.,Y-1.,46.,Navy,true,220.);
        Key(Pad?TEXT("A"):TEXT("Esc"),X+176.,Y,36.);
        // In a ride: from his own seat, or from behind it (IslandSeat.h).
        if(bSeat) {
            const bool Wheel=!Walking || Pawn->OwnSeat.rides;
            const double Sx=X+285., Sy=bTall && bTwo?Y-60.:Y; const bool Within=Wheel?Pawn->OwnSeat.Wants(G):Pawn->OwnEyes.wish, Here=Spot(EAct::Seat,0,Sx,Sy,116.,112.); const double Up=Lift(EAct::Seat,0,Here,.06);
            Soft(Sx,Sy,112.*Up,108.*Up,30.); Plate(Sx,Sy,112.*Up+8.,108.*Up+8.,White,32.); Plate(Sx,Sy,112.*Up,108.*Up,Here?Lemon:Within?Ink(0xffc83c):Ink(0x1fa6c8),28.); Shine(Sx,Sy,112.*Up,108.*Up,28.);
            if(Wheel) Helm(Sx,Sy-15.,62.*Up,Within); else if(Within) Mark(Dash::Play::Walk,Sx,Sy-14.,58.*Up,62.*Up); else Oog(Sx,Sy-15.,62.*Up);
            Label(Within?TEXT("Van buiten"):Wheel?TEXT("Van binnen"):TEXT("Eigen ogen"),Sx,Sy+35.,13.5,Here || Within?Navy:White,false,92.);
        }
    }
    // Who plays along: beside it on a whole screen, under it on half a one.
    if(bTall) SamenButton(X0+517.,(bSeat?188.:128.)+Room-Come(0),150.,bSeat?112.:130.); else SamenButton(X0+(bSeat?690.:545.),94.-Come(0),160.,130.);
    // ---- Where he can go.
    {
        const int Many=Pad?9:7, Top=Pad?5:4;           // on a controller the toy box and the pencil stand here as well
        const double Y=(bTall?350.+Room:278.)+Come(1), Gap=bTall?(Pad?234.:292.):FMath::Min(168.,(W-24.)/Many), A=Gap-(bTall?18.:12.), B=bTall?214.:176.;
        // Where picture I stands: in one row, or in two on half a screen.
        const auto Px=[&](int I) { return bTall?X0+(I<Top?I-(Top-1)*.5:I-Top-(Many-Top-1)*.5)*Gap:X0+(I-(Many-1)*.5)*Gap; };
        const auto Py=[&](int I) { return bTall && I>=Top?Y+B+20.:Y; };
        const Weather& Sky=G.weather;
        const Dash::Part Signs[]={Dash::Play::Sun,Dash::Play::Cloud,Dash::Play::Rain,Dash::Play::Storm,Dash::Play::Mist,Dash::Play::Snow};
        const bool Dark=Sky.hour<5.5 || Sky.hour>=20.2;
        const Dash::Part Hour=Dark?Dash::Play::Night:Sky.hour<11.?Dash::Play::Dawn:Sky.hour<17.2?Dash::Play::Noon:Dash::Play::Dusk;
        Tile(EAct::Places,0,Dash::Play::Chart,Pad?TEXT("Touch"):TEXT("M"),TEXT("Kaart"),Px(0),Py(0),A,B,Ink(0x1fa6c8));
        Tile(EAct::Shop,0,Dash::Play::Garage,Pad?nullptr:TEXT("G"),TEXT("Garage"),Px(1),Py(1),A,B,Ink(0x2f6ff0));
        Tile(EAct::Dress,0,Dash::Play::Shirt,Pad?nullptr:TEXT("V"),TEXT("Kleren"),Px(2),Py(2),A,B,Ink(0x2fae5b));
        Tile(EAct::Weather,0,Dark && int(Sky.now)==0?Dash::Play::Moon:Signs[FMath::Clamp(int(Sky.now),0,5)],Pad?nullptr:TEXT("T"),TEXT("Ander weer"),Px(Many-2),Py(Many-2),A,B,Ink(0x4f97f5));
        Tile(EAct::Clock,0,Hour,Pad?nullptr:TEXT("N"),TEXT("Later"),Px(Many-1),Py(Many-1),A,B,Ink(0x7a58e0));
        if(Pad) {
            Tile(EAct::Toys,0,Dash::Play::Toys,TEXT(">"),TEXT("Bouwen"),Px(3),Py(3),A,B,Ink(0xffb21e));
            Tile(EAct::Draw,0,Dash::Play::Star,TEXT("+"),TEXT("Toverpotlood"),Px(4),Py(4),A,B,Ink(0x7b4be0));
        }
        // Two that go on and off: the story, for when he just wants to play, and the snow with everything of Christmas.
        const auto Lever=[&](EAct Act,Dash::Part Picture,const TCHAR* Button,const TCHAR* On,const TCHAR* Off,int I,bool bOn,FLinearColor Color) {
            const double X=Px(I), Y1=Py(I);
            Tile(Act,0,Picture,Button,bOn?On:Off,X,Y1,A,B,bOn?Color:Ink(0x56627c));
            if(!bOn) Stamp(Dash::Cross,X+A*.27,Y1+24.,58.,58.,Coral); else Stamp(Dash::Tick,X+A*.30,Y1+28.,40.,40.,Mint);
        };
        Lever(EAct::Story,Dash::Play::Star,Pad?nullptr:TEXT("O"),TEXT("Verhaal aan"),TEXT("Verhaal uit"),Many-4,!Pawn->Saga.resting,Ink(0xe8901c));
        Lever(EAct::Winter,Dash::Play::Snowman,Pad?nullptr:TEXT("I"),TEXT("Kerst aan"),TEXT("Kerst uit"),Many-3,G.kerst.Dressed(),Ink(0xd8384a));
    }
    // ---- What the keys do, shown by himself.
    {
        const double Y=(bTall?818.+Room*2.:462.)+Come(2), A=bTall?186.:156., Gap=bTall?196.:165., Up=bTall?1.22:1.;
        Card(X0,Y,6.*Gap+16.,132.*Up,Glass,30.,Open);
        const auto Show=[&](int I,const TCHAR* Gamepad,const TCHAR* Keyboard,const TCHAR* Word,Dash::Part Picture,const Dash::Part* Rat=nullptr,int Model=-1) {
            const double X=X0+(I-2.5)*Gap;
            if(I) Rect(FLinearColor(1.f,1.f,1.f,.10f),X-Gap*.5-.75,Y-48.*Up,1.5,96.*Up);
            const double Bob=2.*FMath::Sin(Now*2.6+I);
            if(Model<0 || !Ride(Model,X+16.,Y-14.*Up+Bob,A*.86,82.*Up)) Mark(Picture,X+16.,Y-14.*Up+Bob,A*.74,90.*Up);
            const FString Button=Pad?Gamepad:Keyboard;
            const double Cap=KeyWide(Button,28.*Up);
            Key(Button,X-A*.5+4.+Cap*.5,Y-44.*Up,28.*Up);
            if(!Pad && Rat) Mark(*Rat,X-A*.5+18.*Up,Y+2.,30.*Up,40.*Up);
            Label(Word,X+6.,Y+48.*Up,15.*Up,White,false,A-16.);
        };
        const bool Copter=Sort==Kind::Heli && Pad;
        Show(0,Walking || Copter?TEXT("LS"):TEXT("RT"),TEXT("WASD"),Walking?TEXT("Lopen"):Copter?TEXT("Vliegen"):Pad?TEXT("Gas"):Aloft?TEXT("Vliegen"):Boat?TEXT("Varen"):TEXT("Rijden"),Walking?Dash::Play::Walk:Dash::Play::Drive,&Dash::Play::MouseLeft);
        if(Walking) Show(1,TEXT("A"),TEXT("Spatie"),TEXT("Spring"),Dash::Play::Jump,&Dash::Play::MouseRight);
        else if(Copter) Show(1,TEXT("LT"),TEXT("S"),TEXT("Omlaag"),Dash::Play::Land);
        else Show(1,TEXT("LT"),TEXT("S"),Air?TEXT("Landen"):TEXT("Rem"),Air?Dash::Play::Land:Dash::Play::Brake,&Dash::Play::MouseRight);
        if(Aloft) Show(2,TEXT("Y"),TEXT("E"),TEXT("Parachute"),Dash::Play::Glide);
        else if(!Walking) Show(2,TEXT("Y"),TEXT("E"),TEXT("Uitstappen"),Dash::Play::StepOut);
        else Show(2,TEXT("Y"),TEXT("E"),TEXT("Instappen"),Dash::Play::StepIn);
        Show(3,Walking?TEXT("L3"):TEXT("RB"),TEXT("Shift"),Walking?TEXT("Sprint"):TEXT("Turbo"),Walking?Dash::Play::Sprint:Dash::Play::Flame);
        if(Knack==Trick::Gift) Show(4,TEXT("LB"),TEXT("H"),TEXT("Pakjes"),Dash::Play::Gift);
        else if(Walking && G.kerst.Snowy(G)) Show(4,TEXT("RT"),TEXT("H"),TEXT("Sneeuwbal"),Dash::Play::Snowman);
        else if(Knack==Trick::Own) Show(4,TEXT("LB"),TEXT("H"),TEXT("Kunstje"),Dash::Play::Star);
        else if(Car && Knack==Trick::Siren) Show(4,TEXT("LB"),TEXT("H"),TEXT("Sirene"),Dash::Play::Siren);
        else if(Car && Knack==Trick::Hose) Show(4,TEXT("LB"),TEXT("H"),TEXT("Blussen"),Dash::Play::Drop);
        else if(Car && G.yards.Claims(G)) Show(4,TEXT("A"),TEXT("Spatie"),TEXT("Werken"),Dash::Play::Digger);
        else if(Car && Knack==Trick::Hop) Show(4,TEXT("A"),TEXT("Spatie"),TEXT("Spring"),Dash::Play::Jump);
        else if(Car) Show(4,TEXT("B"),TEXT("C"),TEXT("Drift"),Dash::Play::Tyre);
        else if(Aloft) Show(4,Copter?TEXT("RT"):TEXT("A"),TEXT("Spatie"),TEXT("Omhoog"),Dash::Play::Height);
        else if(Boat && G.Dives(G.active)) Show(4,TEXT("A"),TEXT("Spatie"),TEXT("Duiken"),Dash::Play::Diver);
        else if(Boat) Show(4,TEXT("LB"),TEXT("H"),G.active==Launch?TEXT("Slepen"):TEXT("Toeter"),G.active==Launch?Dash::Play::Hook:Dash::Play::Horn);
        else if(Pad) Show(4,TEXT("X"),TEXT("E"),TEXT("Doen"),Dash::Play::Hand);
        else Show(4,TEXT("RS"),TEXT("Muis"),TEXT("Kijken"),Dash::Play::Look,&Dash::Play::Mouse);
        Show(5,TEXT("v"),TEXT("R"),Pad?TEXT("Houd: terug"):TEXT("Terugzetten"),Dash::Play::Again,nullptr,Mine==Foot?-1:G.model[Mine]);
    }
    // ---- Begin again: hold it, so that a tap does nothing.
    const double Low=H-78.+Come(3);
    {
        const double X=X0-404.;
        const bool Over=Spot(EAct::Again,0,X,Low,200.,86.);
        const double Part=Pawn->RestartProgress;
        Card(X,Low,200.,82.,Over?Lemon:Ink(0xeaf1ff),28.);
        Coin(X-58.,Low,62.,White);
        if(Part>0.) Arc(Dash::Ring,X-58.,Low,70.,-90.,-90.+360.*FMath::Clamp(Part,0.,1.),Coral,Coral);
        Mark(Dash::Play::Again,X-58.,Low,46.,46.,-Now*(Part>0.?400.:0.));
        Label(TEXT("Opnieuw"),X+30.,Low-9.,18.,Navy,false,110.); Label(TEXT("Houd vast"),X+30.,Low+14.,13.,Ink(0x1757d6),false,110.);
        Key(Pad?TEXT("A"):TEXT("R"),X-84.,Low-34.,26.);
    }
    if(Pawn->Voice.Mode() && !Pawn->Voice.Latest().IsNone() && !Pawn->Saga.resting) {
        const double X=X0-230.;
        const bool Over=Spot(EAct::Repeat,0,X,Low,120.,86.);
        Card(X,Low,120.,82.,Over?Lemon:Ink(0xeaf1ff),28.); Mark(Dash::Play::Speech,X+6.,Low-12.,64.,56.); if(!Pad) Key(TEXT("H"),X-40.,Low-28.,24.); Label(TEXT("Nog eens"),X,Low+27.,13.,Navy,false,100.);
    }
    // ---- For his father: small, and apart from the rest.
    {
        const int Loud=Pawn->Voice.Volume, Pace=FMath::Clamp(Pawn->MousePace,0,2), Speech=Pawn->Voice.Mode();
        const bool Lead=Pawn->Saga.guiding;
        const bool bBeeld=!bank::On();                             // two halves on one PC have a picture of their own
        const int Count=6+bBeeld; const double Cell=bBeeld?80.:86., Right=X0+(bBeeld?604.:566.), Wide=Count*Cell+62.;
        const double Left=Right-Wide;
        Card(Left+Wide*.5,Low,Wide,82.,Ink(0x0c1c48,.88f),28.);
        Mark(Dash::Play::Gear,Left+30.,Low,38.,38.,Now*12.);
        int At=0;
        const auto Switch=[&](EAct Act,Dash::Part Picture,const TCHAR* Button,const TCHAR* Word,int Level,int Most) {
            const double X=Left+58.+(At+.5)*Cell; At++;
            const bool Over=Spot(Act,0,X,Low,Cell-4.,78.);
            const double K=Lift(Act,0,Over,.08);
            if(Over) Plate(X,Low,Cell-6.,72.,FLinearColor(1.f,1.f,1.f,.16f),20.);
            Mark(Picture,X+6.,Low-13.,42.*K,40.*K,0.,Level || Most==0?White:FLinearColor(.45f,.5f,.62f,1.f));
            if(Button) Key(Button,X-24.,Low-23.,19.);
            if(!Level && Most) Stamp(Dash::Cross,X+20.,Low-2.,22.,22.,Coral);
            for(int i=0;i<Most;i++) Disc(X+(i-(Most-1)*.5)*11.,Low+15.,7.,i<Level?Lemon:Ink(0x3a5796));
            Label(Word,X,Low+28.,11.,Ink(0xc5d7ff),false,Cell-8.);
        };
        Switch(EAct::Arrows,Dash::Play::Bend,Pad?nullptr:TEXT("P"),TEXT("Pijlen"),Lead?1:0,1);
        Switch(EAct::Speech,Dash::Play::Mic,Pad?nullptr:TEXT("J"),Speech==0?TEXT("Stem uit"):Speech==1?TEXT("Stem rustig"):TEXT("Stem extra"),Speech,2);
        Switch(EAct::Music,Dash::Play::Music,Pad?nullptr:TEXT("L"),Loud>=2?TEXT("Muziek aan"):Loud==1?TEXT("Muziek zacht"):TEXT("Muziek uit"),Loud,2);
        Switch(EAct::Pace,Pace==0?Dash::Play::Slow:Pace==1?(Pad?Dash::Part(Dash::Play::Look):Dash::Part(Dash::Play::Rat)):Dash::Play::Quick,Pad?nullptr:TEXT("K"),Pad?(Pace>=2?TEXT("Kijken snel"):Pace==1?TEXT("Kijken gewoon"):TEXT("Kijken rustig")):Pace>=2?TEXT("Muis snel"):Pace==1?TEXT("Muis gewoon"):TEXT("Muis rustig"),Pace+1,3);
        if(bBeeld) Switch(EAct::Beeld,Dash::Play::Look,Pad?nullptr:TEXT("F"),grafiek::Naam(),grafiek::Nu()+1,4);
        Switch(EAct::Taal,Dash::Play::Speech,Pad?nullptr:TEXT("Y"),taal::Nu()==taal::Engels?TEXT("English"):TEXT("Nederlands"),taal::Nu()+1,2);
        Switch(EAct::Quit,Dash::Play::Leave,Pad?nullptr:TEXT("F10"),Pad?TEXT("Houd: stoppen"):TEXT("Afsluiten"),0,0);
        if(const double Part=FMath::Max(bank::Leaving(),Pawn->Fingers.Quit.part); Part>0.) Arc(Dash::Ring,Left+58.+(At-.5)*Cell,Low-10.,66.,-90.,-90.+360.*Part,Coral,Coral);      // two on one PC: held for a moment
    }
    if(Pad) {          // how he walks over all this
        const double Y=bTall?26.:563.,Big=bTall?1.:1.2; double X=X0-(bTall?150.:190.);
        const auto Says=[&](const TCHAR* Button,const TCHAR* Word,double Room1) { Key(Button,X,Y,26.*Big); Label(Word,X+(16.+Room1*.5)*Big,Y,16.*Big,White,false,Room1*Big); X+=(Room1+48.)*Big; };
        Says(TEXT("LS"),TEXT("Kies"),44.); Says(TEXT("A"),TEXT("Doe het"),70.); Says(TEXT("B"),TEXT("Verder spelen"),112.);
    }
    Finger();
}

// Where to? The old row of photographs, still used by the tests and the pad.
void FSketch::Trips()
{
    static const TCHAR* Names[]={TEXT("Grote sprong"),TEXT("Vliegveld"),TEXT("Haven"),TEXT("Brugsprint"),
        TEXT("Hoogbouw"),TEXT("Bergpas"),TEXT("Bergmeer"),TEXT("Zuidmeer"),TEXT("Westerstad"),TEXT("Stadion"),TEXT("Kia Stinger"),
        TEXT("Kermis"),TEXT("Boerderij"),TEXT("Strand"),TEXT("Circuit"),TEXT("Vulkaan"),TEXT("Schateiland"),TEXT("Kasteel"),TEXT("Booreiland"),TEXT("Megasprong"),TEXT("Dorp"),TEXT("Waterval"),
        TEXT("Raketbasis"),TEXT("Containerhaven"),TEXT("Oude stad"),TEXT("Goudstad"),TEXT("Winterdorp"),TEXT("Boemterrein")};
    const auto& G=Pawn->Game;
    if(Hud->LastCard!=Pawn->TripIndex) { Hud->LastCard=Pawn->TripIndex; Hud->CardTime=Now; }
    const double Pop=FMath::Sin(PI*FMath::Clamp((Now-Hud->CardTime)/.26,0.,1.));
    Mark(Dash::Play::Chart,66.,62.,96.,84.,-6.); Shout(TEXT("WAARHEEN?"),126.,60.,36.,Lemon,300.,-1);
    Action(Pad?TEXT("B"):TEXT("Esc"),TEXT("Terug"),W-119.,58.,177.,White,EAct::Back);
    for(int D:{-2,2,-1,1,0}) {
        const int I=(Pawn->TripIndex+D+TripCount)%TripCount;
        const bool Focus=D==0;
        const double A=Focus?300.:214., B=Focus?200.:146., X=X0+D*224.+FMath::Sign(D)*36., Y=H-(Focus?196.:166.)-Pop*(Focus?9.:0.);
        const bool Over=Spot(EAct::Card,D,X,Y,A+10.,B+10.);
        Soft(X,Y,A+10.,B+10.,24.); Plate(X,Y,A+10.,B+10.,Focus || Over?Lemon:White,24.); Plate(X,Y,A,B,Navy,20.);
        Photo(I,X,Y-15.,A-10.,B-40.);
        Label(I<int(UE_ARRAY_COUNT(Names))?Names[I]:TEXT(""),X,Y+B*.5-17.,Focus?22.:16.,White,false,A-20.);
        if(!Ride(G.model[Trip(I).ride],X+A*.36,Y-B*.42,Focus?120.:84.,Focus?76.:54.,Focus?-6.:0.)) Mark(Family(G.KindOf(Trip(I).ride)),X+A*.4,Y-B*.42,Focus?76.:54.,Focus?70.:50.,Focus?-6.:0.);
    }
    for(int D:{-1,1}) {
        const double X=X0+D*602., Y=H-166.;
        const bool Over=Spot(EAct::Step,D,X,Y,64.,64.);
        Coin(X,Y,56.,Over?Lemon:Glass); Stamp(Dash::Next,X+D*2.,Y,34.,34.,Over?Navy:White,D<0?180.:0.);
        if(!Pad) Key(D<0?TEXT("A"):TEXT("D"),X,Y+50.,28.);
    }
    Action(Pad?TEXT("A"):TEXT("Enter"),TEXT("Gaan!"),X0,H-52.,220.,Lemon,EAct::Go);
    Finger();
}
