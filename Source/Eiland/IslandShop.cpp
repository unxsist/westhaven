// The garage as a shop window: a row of large pictures of all his rides along the bottom, the chosen one stands in the hall.
#include "IslandPaint.h"
#include "GameFramework/PlayerController.h"

using namespace island;

namespace shop
{
struct FKin { Kind Sort; const TCHAR* Name; };
constexpr FKin Kin[]={{Kind::Car,TEXT("Auto's")},{Kind::Plane,TEXT("Vliegtuigen")},{Kind::Heli,TEXT("Helikopters")},{Kind::Boat,TEXT("Boten")}};
}

// The keys that step along go on by themselves while he holds them: first one, then a stream of them.
int AIslandPilot::SweepShelf(const APlayerController* PC,double Dt)
{
    const auto Down=[&](FKey K) { return PC->IsInputKeyDown(K); };
    const int Way=int(Down(EKeys::D)||Down(EKeys::Right)||Down(EKeys::Gamepad_DPad_Right)||PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX)>.62f)-
                  int(Down(EKeys::A)||Down(EKeys::Left)||Down(EKeys::Gamepad_DPad_Left)||PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX)<-.62f);
    static double Held=0.; static int Last=0, Seen=0;
    if(!Way || Way!=Last) { Held=0.; Last=Way; Seen=0; return 0; }
    // Once round is all of them: a key that never comes up (another window took the keyboard, a stick that hangs) does not go on for ever.
    if(Seen>=Shelf.Num()) return 0;
    Held+=Dt;
    if(Held<.42) return 0;
    Held-=.105; Seen++;
    return Way;
}

void FSketch::Shop()
{
    const int Count=Pawn->Shelf.Num(), At=Pawn->ShelfIndex, Chosen=Pawn->Shelf[At];
    const Model& M=ModelAt(Chosen);
    const double Swap=Pawn->ShelfSwap, Pop=FMath::Sin(PI*FMath::Clamp(Swap/.26,0.,1.)), Open=glass::Slide(glass::Id(300),1.,8.,0.);
    const double Rise=(1.-Open)*240.;
    // A dark foot under the pictures, so that they stand out against any hall.
    Stamp(Dash::Fade,X0,H-130.+Rise*.5,W+4.,264.,Ink(0x04102d,.86f));
    // ---- The name of the place, the sorts, and the way out.
    Mark(Dash::Play::Garage,70.,62.-Rise*.4,112.,96.,-5.);
    if(W>1500.) Shout(TEXT("GARAGE"),138.,58.-Rise*.4,40.,Lemon,260.,-1);
    Action(Pad?TEXT("B"):TEXT("Esc"),TEXT("Terug"),W-112.,58.-Rise*.4,170.,White,EAct::Back);
    TArray<int,TInlineAllocator<8>> Sorts;
    for(int i=0;i<int(UE_ARRAY_COUNT(shop::Kin));i++) for(int Each:Pawn->Shelf) if(ModelAt(Each).kind==shop::Kin[i].Sort) { Sorts.Add(i); break; }
    for(int n=0;n<Sorts.Num();n++) {
        const auto& Kin=shop::Kin[Sorts[n]];
        const bool On=M.kind==Kin.Sort;
        const double X=X0+(n-(Sorts.Num()-1)*.5)*124., Y=66.-Rise*.4;
        const bool Over=Spot(EAct::Family,int(Kin.Sort),X,Y,116.,104.);
        const double Up=glass::Spring(glass::Id(301,n),On?1.:0.,240.,16.), D=(74.+18.*Up)*Lift(EAct::Family,int(Kin.Sort),Over,.07);
        Coin(X,Y,D+8.,White); Coin(X,Y,D,On?Lemon:Over?Ink(0x5aa0ff):Ink(0x2f6fe0));
        Mark(Family(Kin.Sort),X,Y-3.-5.*Up,D*1.06,D*.98,On?3.*Beat:0.);
        if(On) { const double Wide=Length(Kin.Name,15.)+30.; Card(X,Y+59.,Wide,28.,White,14.); Label(Kin.Name,X,Y+58.5,15.,Navy); }
    }
    const double Edge=Sorts.Num()*62.+34.;
    Key(Pad?TEXT("LB"):TEXT("W"),X0-Edge,66.-Rise*.4,32.); Key(Pad?TEXT("RB"):TEXT("S"),X0+Edge,66.-Rise*.4,32.);

    // ---- The row: only this sort. It slides along under the chosen one, which stays in the middle as far as that goes.
    TArray<int> Row; int Mine=0;
    for(int i=0;i<Count;i++) if(ModelAt(Pawn->Shelf[i]).kind==M.kind) { if(i==At) Mine=Row.Num(); Row.Add(i); }
    const double Cell=164., High=112., Yr=H-76.+Rise, Room=W-190.;
    const double Long=Row.Num()*Cell+30.;
    double Aim=(Mine+.5)*Cell+15.-Long*.5;                                             // of the chosen one, from the middle of the row
    Aim=Long<=Room?0.:FMath::Clamp(Aim,-(Long-Room)*.5,(Long-Room)*.5);
    const double Off=glass::Slide(glass::Id(310,int(M.kind)),Aim,11.);
    for(int Pass=0;Pass<2;Pass++) for(int k=0;k<Row.Num();k++) {
        const bool On=k==Mine;
        if(On!=(Pass==1)) continue;
        const double X=X0+(k+.5)*Cell+15.-Long*.5-Off;
        if(X<-Cell || X>W+Cell) continue;
        const bool Whole=X>95. && X<W-95.;                                             // the ones under the arrows can't be clicked
        const bool Over=Whole && Spot(EAct::Card,Row[k],X,Yr,Cell-8.,High+10.);
        const double Up=glass::Spring(glass::Id(320,Row[k]),On?1.:0.,300.,19.), K=(1.+.20*Up)*Lift(EAct::Card,Row[k],Over && !On,.05);
        const double A=(Cell-16.)*K, B=(High-8.)*K, Y=Yr-22.*Up;
        const int Model=Pawn->Shelf[Row[k]];
        const float Dim=float(FMath::Clamp((FMath::Min(X,W-X)-40.)/70.,.25,1.));
        Soft(X,Y,A,B,22.,Dim); Plate(X,Y,A+7.,B+7.,Faded(On?White:Over?Lemon:Ink(0xc8dbff),Dim),24.);
        Plate(X,Y,A,B,Faded(On?Lemon:Ink(0x2f62c8),Dim),20.); Shine(X,Y,A,B,20.,Dim);
        if(!Ride(Model,X,Y-(On?10.+2.*Beat:4.),A*(On?1.06:.94),B*(On?.98:.86),0.,FLinearColor(1.f,1.f,1.f,Dim))) Mark(Family(ModelAt(Model).kind),X,Y-6.,A*.7,B*.8,0.,FLinearColor(1.f,1.f,1.f,Dim));
    }
    for(int D:{-1,1}) {
        const double X=D<0?48.:W-48.;
        const bool Over=Spot(EAct::Step,D,X,Yr,88.,120.);
        const double K=Lift(EAct::Step,D,Over,.1);
        Coin(X+D*Pop*4.,Yr-6.,68.*K,Over?Lemon:White); Stamp(Dash::Next,X+D*(3.+Pop*4.),Yr-6.,42.,42.,Over?Navy:Ink(0x1f5fe0),D<0?180.:0.);
        if(!Pad) Key(D<0?TEXT("A"):TEXT("D"),X,Yr+38.,28.);
    }

    // ---- What it is and how fast, the button, and the paint.
    const double Line=H-204.+Rise;
    const double Left=FMath::Max(34.,X0-790.);
    Shout(FString(UTF8_TO_TCHAR(M.title)).ToUpper(),Left,Line-36.,38.*(1.+.10*Pop),White,X0-150.-Left,-1);
    double Fastest=1.;
    for(int Each:Pawn->Shelf) if(ModelAt(Each).kind==M.kind) Fastest=FMath::Max(Fastest,ModelAt(Each).drive.top);
    const int Bolts=FMath::Clamp(FMath::CeilToInt(M.drive.top/Fastest*5.-.3),1,5);
    for(int i=0;i<5;i++) {
        // They light up one after the other when another ride comes in.
        const double Lit=i<Bolts?FMath::Clamp((Swap-.05-i*.06)/.12,0.,1.):0., K=1.+.4*FMath::Sin(PI*Lit)*(Lit<1.?1.:0.);
        Mark(Dash::Play::Bolt,Left+18.+i*36.,Line+8.,36.*K,42.*K,0.,Lit>.5?White:FLinearColor(.06f,.10f,.24f,.75f));
    }
    if(M.trick==Trick::Own) {
        const FString Word=UTF8_TO_TCHAR(wagen::Word(M.id));
        const double X=Left+214., Wide=Length(*Word,16.)+76.;
        if(!Word.IsEmpty()) { Card(X+Wide*.5,Line+8.,Wide,38.,Glass,19.); Mark(Dash::Play::Star,X+26.,Line+4.,52.,50.,-6.+Beat*4.); Label(*Word,X+56.,Line+8.,16.,White,false,170.); }
    } else if(M.trick!=Trick::Horn) {
        const bool Fire=M.trick==Trick::Hose,Bounce=M.trick==Trick::Hop;
        const TCHAR* Word=Fire?TEXT("Blust brand"):Bounce?TEXT("Springt hoog"):TEXT("Met sirene");
        const double X=Left+214., Wide=Length(Word,16.)+76.;
        Card(X+Wide*.5,Line+8.,Wide,38.,Glass,19.); Mark(Fire?Dash::Play::Drop:Bounce?Dash::Play::Jump:Dash::Play::Siren,X+26.,Line+4.,56.,52.,-6.+Beat*4.); Label(Word,X+56.,Line+8.,16.,White,false,170.,-1);
    }
    {
        const TCHAR* Word=M.kind==Kind::Boat?TEXT("Varen!"):M.kind==Kind::Car?TEXT("Rijden!"):TEXT("Vliegen!");
        const bool Over=Spot(EAct::Go,0,X0,Line,236.,76.);
        const double K=Lift(EAct::Go,0,Over,.06)*(1.+.012*Beat);
        Soft(X0,Line,236.*K,72.*K,36.); Plate(X0,Line,236.*K+8.,72.*K+8.,White,40.); Plate(X0,Line,236.*K,72.*K,Over?Ink(0x5cf08c):Grass,36.); Shine(X0,Line,236.*K,72.*K,36.);
        const TCHAR* Button=Pad?TEXT("A"):TEXT("Enter"); const double Wide=KeyWide(Button,32.);
        Key(Button,X0-104.+Wide*.5,Line-1.,32.); Label(Word,X0-104.+Wide+(222.-Wide)*.5,Line-1.,28.,Navy,true,118.);
    }
    if(Pawn->Stock.IsValidIndex(Chosen) && Pawn->Stock[Chosen].Coat.Num()) {
        const int Pots=AIslandPilot::PaintCount; const double Gap=FMath::Min(62.,(W-X0-196.)/Pots), From=X0+176.+(W>1500.?20.:0.);
        Key(Pad?TEXT("X"):TEXT("C"),From-22.,Line-22.,28.);
        for(int i=0;i<Pots;i++) {
            const bool On=Pawn->ShelfPaint==i;
            const double X=From+(i+.5)*Gap;
            const bool Over=Spot(EAct::Paint,i,X,Line,Gap,74.);
            const double Up=glass::Spring(glass::Id(330,i),On?1.:Over?.45:0.,320.,15.), D=(Gap*.98)*(1.+.26*Up);
            if(On) Stamp(Dash::Glow,X,Line-6.,D*2.,D*2.,Ink(0xffe15a,.75f));
            Pot(X,Line-10.*Up,D,AIslandPilot::PaintAt(i),On?5.*Beat:0.);
        }
    }
    CadeauWinkel(W-70.,Line-118.);
    Finger();
}
