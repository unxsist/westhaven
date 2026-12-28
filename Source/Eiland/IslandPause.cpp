// The pause: five large pictures and nothing else. What else stood here is on the wheel (IslandWielShow.cpp) or behind the small gear (IslandWielPapa.cpp).
// The old list of trips stands here as well.
#include "IslandPaint.h"
#include "IslandSamenBank.h"
#include "IslandSamenGame.h"

using namespace island;

void FSketch::Pause()
{
    const double Open=glass::Slide(glass::Id(200),1.,9.,0.); const bool bTall=H>900.;
    const auto Come=[&](int Row) { return (1.-FMath::Clamp(Open*1.6-Row*.16,0.,1.))*70.; };     // the rows arrive one after the other
    Rect(Ink(0x041335,float(.70*Open)),0.,0.,W,H);
    Stamp(Dash::Glow,X0,H*.42,W*1.1,H*1.5,Ink(0x2f7df2,float(.30*Open)));
    Logo(X0,(bTall?140.:88.)-Come(0),bTall?420.:330.,Open,FMath::Frac(Now*.16)*3.,0.);
    // ---- On he goes: the largest thing there is.
    {
        const double Y=(bTall?430.:270.)-Come(0), A=bTall?760.:700., B=bTall?230.:182.;
        const bool Over=Spot(EAct::Resume,0,X0,Y,A,B); const double K=Lift(EAct::Resume,0,Over,.035), Hop=3.*Beat;
        Soft(X0,Y,A*K,B*K,64.); Plate(X0,Y,A*K+12.,B*K+12.,White,70.); Plate(X0,Y,A*K,B*K,Over?Ink(0xffe763):Lemon,64.); Shine(X0,Y,A*K,B*K,64.);
        Mark(Dash::Play::Go,X0-A*.34,Y-2.,B*.86+Hop,B*.90+Hop); Label(TEXT("VERDER"),X0+A*.075,Y-2.,bTall?88.:78.,Navy,true,A*.52);
        Key(Pad?TEXT("A"):TEXT("Esc"),X0+A*.425,Y,46.);
    }
    // ---- Four beneath it.
    {
        const bool bTwo=SamenShown(); const int Many=bTwo?4:3; const double Gap=bTall?300.:286., A=Gap-20., B=bTall?250.:212., Y=(bTall?760.:506.)+Come(1);
        int At=0; const auto Next=[&] { return X0+(At++-(Many-1)*.5)*Gap; };
        const auto Under=[&](double X,const TCHAR* Word,double K) { Label(Word,X,Y+B*K*.5-25.,21.,White,true,A-24.); };
        {
            // Who plays: the two of them, side by side.
            const double X=Next(); const bool Over=Spot(EAct::Wie,0,X,Y,A,B); const double K=Lift(EAct::Wie,0,Over,.045);
            Soft(X,Y,A*K,B*K,34.); Plate(X,Y,A*K+8.,B*K+8.,Over?Lemon:White,36.); Plate(X,Y,A*K,B*K,Ink(0xd8384a),32.); Shine(X,Y,A*K,B*K,32.);
            const samen::Face One=Pawn->Samen?Pawn->Samen->Link.face:samen::Face(); samen::Face Two=One; Two.hair=(One.hair+1)%3; Two.top=(One.top+3)%6;
            Kid(Two,2,X+A*.18,Y-B*.13-Beat*1.5,B*.42); Kid(One,0,X-A*.15,Y-B*.10+Beat*1.5,B*.50); Under(X,TEXT("Wie speelt er?"),K);
        }
        if(bTwo) SamenButton(Next(),Y,A,B,false);
        {
            const bool bOn=!Pawn->Saga.resting; const double X=Next(); const bool Over=Spot(EAct::Story,0,X,Y,A,B); const double K=Lift(EAct::Story,0,Over,.045);
            Soft(X,Y,A*K,B*K,34.); Plate(X,Y,A*K+8.,B*K+8.,Over?Lemon:White,36.); Plate(X,Y,A*K,B*K,bOn?Ink(0xe8901c):Ink(0x56627c),32.); Shine(X,Y,A*K,B*K,32.);
            Mark(Dash::Play::Star,X,Y-B*.10,B*.60,B*.58,-5.+Beat*3.,bOn?White:FLinearColor(.62f,.66f,.76f,1.f)); if(bOn) Stamp(Dash::Tick,X+A*.29,Y+B*.10,58.,58.,Mint); else Stamp(Dash::Cross,X+A*.29,Y+B*.10,58.,58.,Coral);
            Under(X,bOn?TEXT("Verhaal aan"):TEXT("Verhaal uit"),K);
        }
        {
            // Done for today. Held for a second: the ring fills.
            const double X=Next(), Part=FMath::Max(Pawn->Wiel.Off,double(bank::Leaving())); const bool Over=Spot(EAct::Quit,0,X,Y,A,B); const double K=Lift(EAct::Quit,0,Over,.045);
            Soft(X,Y,A*K,B*K,34.); Plate(X,Y,A*K+8.,B*K+8.,Over?Lemon:White,36.); Plate(X,Y,A*K,B*K,Ink(0x2fae5b),32.); Shine(X,Y,A*K,B*K,32.);
            Mark(Dash::Play::Leave,X,Y-B*.13,B*.56,B*.54); if(Part>0.) { Arc(Dash::Ring,X,Y-B*.13,B*.76,-90.,270.,Ink(0x04102d,.4f),Ink(0x04102d,.4f)); Arc(Dash::Ring,X,Y-B*.13,B*.76,-90.,-90.+360.*FMath::Clamp(Part,0.,1.),Lemon,Lemon); }
            Label(TEXT("Houd vast"),X,Y+B*K*.5-50.,14.5,Ink(0xdcffe6),false,A-24.); Under(X,TEXT("Stoppen"),K);
        }
    }
    // ---- And the small gear, for his father.
    {
        const double X=W-62., Y=H-58., Part=Pawn->Wiel.Gear; const bool Over=Spot(EAct::Papa,0,X,Y,84.,84.); const double K=Lift(EAct::Papa,0,Over,.08), Come1=.62+.38*glass::Slide(glass::Id(201),Over?1.:0.,10.,0.);
        Coin(X,Y,62.*K,Over?Ink(0x2a4a94):Ink(0x0c1c48),.92); Mark(Dash::Play::Gear,X,Y,42.*K,42.*K,Now*12.+Part*300.);
        if(Part>0.) Arc(Dash::Ring,X,Y,82.,-90.,-90.+360.*FMath::Clamp(Part,0.,1.),Lemon,Lemon);
        Label(TEXT("Voor papa"),X-46.,Y-9.,18.,Faded(White,Come1),false,240.,1); Label(TEXT("Twee tellen vasthouden"),X-46.,Y+13.,13.5,Faded(Ink(0xc5d7ff),Come1),false,240.,1);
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
