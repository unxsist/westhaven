// In the train: round buttons with a picture, bottom right. The window (from his own seat, and back over the roof), the
// horn (or the rope along the ceiling), and in the cab of the steam engine the coal. Each hops until he has pressed it once.
#include "IslandPaint.h"
#include "IslandRailShow.h"

using namespace island;

void FSketch::RailBoard(bool Shown)
{
    const auto& G=Pawn->Game;
    const bool bAboard=Shown && G.rail.aboard>=0 && Pawn->RailShow.IsValid();
    static bool bCab=false,bSteam=false;                     // while the buttons slide away they stay what they were
    if(bAboard) { bCab=G.rail.cab || G.rail.mate; bSteam=G.rail.trains[size_t(G.rail.aboard)].look==Train::Steam; }
    const double In=glass::Slide(glass::Id(371),bAboard?1.:0.,8.);
    if(In<.01 || !Pawn->RailShow) return;
    const FRailShow& Show=*Pawn->RailShow;
    struct FKnob { const TCHAR* Button; Dash::Part Picture; uint32 Tint; bool bHere,bKnown; int Pressed; };
    const Train& Ride=G.rail.trains[size_t(FMath::Max(0,G.rail.aboard))];
    const FKnob Knobs[]={
        {TEXT("Q"),Show.bInside?Dash::Play::Train:Dash::Play::Look,0x2f7df2,!Pad,Show.Looks>0,Show.Looks},
        {Pad?TEXT("LB"):TEXT("H"),Dash::Play::Horn,0xff8a1f,true,Show.Blows>0,Ride.horns+Ride.whistles},
        {Pad?TEXT("A"):TEXT("Spatie"),Dash::Play::Flame,0x24407a,bCab && bSteam,Show.Coals>0,Ride.coals}};
    double X=W-84.;
    for(int k=0;k<int(UE_ARRAY_COUNT(Knobs));k++) {
        const FKnob& K=Knobs[k];
        const double Here=glass::Slide(glass::Id(372,k),K.bHere?1.:0.,9.);
        if(Here<.01) continue;
        const double Press=FMath::Max(0.,1.-glass::Since(glass::Id(373,k),K.Pressed)*4.), Hop=K.bKnown?0.:5.*FMath::Abs(FMath::Sin(Now*2.6+k*.9));
        const double Y=H-84.-Hop+(1.-In*Here)*190., D=92.*(1.-.12*FMath::Sin(PI*Press));
        Coin(X,Y,D,Ink(K.Tint)); Mark(K.Picture,X,Y-4.,D*.74,D*.70,K.bKnown?0.:Beat*4.);
        Key(K.Button,X,Y+42.,30.);
        X-=112.*Here;
    }
}
