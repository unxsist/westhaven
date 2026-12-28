#pragma once
// The brush of the interface: every screen is drawn with these. A desk of 720 high, as wide as
// the screen is, so that everything has the same size on any screen.
#include "IslandTaal.h"
#include "IslandGame.h"
#include "Dashboard.inl"
#include "Icons.inl"
#include "Logo.inl"
#include "Rides.inl"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TextureResource.h"

namespace island::spelers { struct Card; }
namespace bank { bool Sony(); bool Five(); }       // he holds a controller of the PlayStation sort (IslandSamenBank.h)

inline FLinearColor Ink(uint32 Rgb,float Alpha=1.f)
{
    auto Value=FLinearColor::FromSRGBColor(FColor((Rgb>>16)&255,(Rgb>>8)&255,Rgb&255));
    Value.A=Alpha;
    return Value;
}

// The symbol of a family of rides.
inline Dash::Part Family(island::Kind K)
{
    switch(K) {
    case island::Kind::Plane: return Dash::Play::Plane;
    case island::Kind::Heli: return Dash::Play::Heli;
    case island::Kind::Boat: return Dash::Play::Boat;
    case island::Kind::Walk: return Dash::Play::Glide;
    default: return Dash::Play::Car;
    }
}

// The symbol of a place on the map.
inline Dash::Part Emblem(island::Sort Place)
{
    using island::Sort;
    switch(Place) {
    case Sort::Home: return Dash::Play::House;
    case Sort::Car: return Dash::Play::Car;
    case Sort::Race: return Dash::Play::Flag;
    case Sort::Plane: return Dash::Play::Plane;
    case Sort::Heli: return Dash::Play::Heli;
    case Sort::Boat: return Dash::Play::Anchor;
    case Sort::Star: return Dash::Play::Chest;
    case Sort::Town: return Dash::Play::Towers;
    case Sort::Nature: return Dash::Play::Mountain;
    case Sort::Fun: return Dash::Play::Ferris;
    case Sort::Rescue: return Dash::Play::Siren;
    case Sort::Rocket: return Dash::Play::Rocket;
    case Sort::Beach: return Dash::Play::Beach;
    case Sort::Swim: return Dash::Play::Diving;
    case Sort::Person: return Dash::Play::Lighthouse;
    default: return Dash::Play::Pin;
    }
}
// And of one particular place, where it has something of its own to show. By name, so that new places may come in anywhere.
namespace Dash { constexpr int Other=8192; }     // a picture with this added to its X lies on the sheet of the map (ChartArt.inl) and not on the sheet of the symbols
// Sixteen of his house and his ship, on a sheet of their own, 4 x 4 (Tools/house/plaatjes.py; the same order there).
namespace Dash { constexpr int Huis=16384; enum class Hapje : int { Taart,Pannenkoek,Popcorn,IJsje,Koekje,Oliebol,Choco,Friet,Sap,Koffer,Boek,Kussen,Kijker,Worst,Trommel,Eend };
constexpr Part Of(Hapje What) { return {Huis+int(What)%4*256,int(What)/4*256,256,256}; } constexpr Part OnMap(Part P) { P.X+=Other; return P; } }
Dash::Part Emblem(const FString& Name,island::Sort Place);         // IslandGlass.cpp

// What the interface remembers from one picture to the next: how far everything has moved, grown or counted.
namespace glass
{
double Slide(uint32 Key,double Want,double Speed=12.,double First=-1.e9);     // runs after what it should be; begins at First, or at once there
double Spring(uint32 Key,double Want,double Stiff=260.,double Damp=17.);      // the same with a little bounce
double Since(uint32 Key,int64 Value);                                         // how long ago this number changed (large if it never did)
void Step(double Dt);
void Tap(uint32 Zone);                                                        // he clicked there
double Tapped(uint32 Zone);
constexpr uint32 Id(uint32 Group,int32 Value=0) { return Group*4096u+uint32(Value+1024); }
// Paper and stars that fly over the glass.
void Burst(double X,double Y,int Count,double Speed,int Sort);
struct FBit { double X,Y,Vx,Vy,Turn,Spin,Age,Life,Size; int Sort; uint32 Tint; };
const TArray<FBit>& Bits();
}

struct FSketch
{
    using EAct=AIslandPilot::EAct;
    AIslandHUD* Hud;
    UCanvas* Canvas;
    AIslandPilot* Pawn;
    UTexture2D *Sheet,*Play;
    double S,W,H,X0,Now,Beat,Dt;
    bool Pad,Pointing,bCalm=true;
    const FLinearColor Navy=Ink(0x102246),White=Ink(0xffffff),Lemon=Ink(0xffd92e),Blue=Ink(0x1f74f5);
    const FLinearColor Shade=Ink(0x04102d,.53f),Mint=Ink(0x40f3e5),Coral=Ink(0xff5031),Slate=Ink(0x24407a);
    const FLinearColor Glass=Ink(0x173780,.93f),Grass=Ink(0x36d06b);

    FSketch(AIslandHUD* Owner,UCanvas* On,AIslandPilot* Who)
        : Hud(Owner),Canvas(On),Pawn(Who),Sheet(Owner->Sheet),Play(Owner->PlaySheet)
    {
        S=FMath::Min(Canvas->SizeX/1280.,Canvas->SizeY/720.);
        W=Canvas->SizeX/S; H=Canvas->SizeY/S; X0=W*.5;
        Now=Owner->GetWorld()->GetRealTimeSeconds();
        Dt=FMath::Clamp(double(Owner->GetWorld()->GetDeltaSeconds()),0.,.05);
        Beat=FMath::Sin(Now*4.);
        Pad=Pawn->Knoppen();                                    // which buttons he sees: of what he touched last, unless his father chose
        Pointing=Pawn->bPad || Pawn->Wiel.bKeys?Pawn->bHelp || Pawn->bPapa || Pawn->Wiel.bSky:Pawn->PointerAge<6.;           // a pad and the arrows walk over the pictures of the pause
    }
    static FLinearColor Faded(FLinearColor C,double Alpha) { C.A*=float(Alpha); return C; }
    static FLinearColor Mixed(FLinearColor A,FLinearColor B,double T) { return FMath::Lerp(A,B,float(FMath::Clamp(T,0.,1.))); }

    void Rect(FLinearColor C,double X,double Y,double A,double B) const { Hud->DrawRect(C,float(X*S),float(Y*S),float(A*S),float(B*S)); }
    void Stamp(Dash::Part P,double X,double Y,double A,double B,FLinearColor Color=FLinearColor::White,double Spin=0.) const
    {
        Hud->DrawTexture(Sheet,(X-A*.5)*S,(Y-B*.5)*S,A*S,B*S,P.X/Dash::Wide,P.Y/Dash::High,P.W/Dash::Wide,P.H/Dash::High,Color,BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
    }
    // A symbol with its soft shadow, as large as fits.
    void Mark(Dash::Part P,double X,double Y,double A,double B,double Spin=0.,FLinearColor Color=FLinearColor::White,bool Flat=false) const
    {
        if(P.X>=Dash::Huis) {
            if(UTexture2D* Home=Hud->HomeSheet) { const double D=FMath::Min(A,B)*1.1; for(int Pass=Flat?1:0;Pass<2;Pass++) Hud->DrawTexture(Home,(X-D*.5)*S,(Y-D*.5+(Pass?0.:FMath::Max(2.,D*.045)))*S,D*S,D*S,(P.X-Dash::Huis)/1024.f,P.Y/1024.f,P.W/1024.f,P.H/1024.f,Pass?Color:FLinearColor(Shade.R,Shade.G,Shade.B,Shade.A*Color.A*.8f),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f}); return; }
            P=Dash::Play::Star;          // the sheet is not there
        }
        if(P.X>=Dash::Other) { P.X-=Dash::Other; if(!Flat) Art(P,X,Y+FMath::Max(2.,B*.045),A,B,Spin,FLinearColor(Shade.R,Shade.G,Shade.B,Shade.A*Color.A*.8f)); Art(P,X,Y,A,B,Spin,Color); return; }
        if(!Play) return;
        const double K=FMath::Min(A/P.W,B/P.H),Wide=P.W*K,High=P.H*K;
        const float N=Dash::Play::Size;
        for(int Pass=Flat?1:0;Pass<2;Pass++)
            Hud->DrawTexture(Play,(X-Wide*.5)*S,(Y-High*.5+(Pass?0.:FMath::Max(2.,High*.045)))*S,Wide*S,High*S,P.X/N,P.Y/N,P.W/N,P.H/N,
                Pass?Color:FLinearColor(Shade.R,Shade.G,Shade.B,Shade.A*Color.A*.8f),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
    }
    // A pot with paint of any colour in it.
    void Pot(double X,double Y,double D,uint32 Colour,double Spin=0.) const
    {
        Mark(Dash::Play::Pot,X,Y,D,D,Spin);
        const double K=FMath::Min(D/Dash::Play::Pot.W,D/Dash::Play::Pot.H);
        Mark(Dash::Play::Paint,X,Y,Dash::Play::Paint.W*K,Dash::Play::Paint.H*K,Spin,Ink(Colour),true);
    }
    // A photograph, cut to the shape it has to fill, and one in a round frame.
    void Photo(int Index,double X,double Y,double A,double B,FLinearColor Color=FLinearColor::White) const;
    void Lens(int Index,double X,double Y,double D,double Alpha=1.) const;
    // A ride as it looks, on a sheet the game photographed itself (Tools/RideCards.py). False: there is no picture of it.
    bool Ride(int Model,double X,double Y,double A,double B,double Spin=0.,FLinearColor Color=FLinearColor::White) const;
    void Logo(double X,double Y,double Wide,double Alpha=1.,double Shine=-1.,double Spin=0.) const;

    double Length(const FString& Dutch,double Height,bool Display=false) const { return Measure(taal::Zeg(Dutch),Height,Display); }
    double Measure(const FString& Words,double Height,bool Display=false) const
    {
        const auto* Letters=Dash::Type[Display?1:0];
        double L=0.;
        for(auto C:Words) L+=Letters[Dash::At(C)].Advance;
        return L*Height/Letters[0].Height;
    }
    // Align: 0 puts the middle at X, -1 begins there, 1 ends there.
    void Label(const FString& Dutch,double X,double Y,double Height,FLinearColor Color,bool Display=false,double MaxWidth=1000.,int Align=0,int Style=-1) const
    {
        const FString Words=taal::Zeg(Dutch);                     // every word on the glass passes here (IslandTaal.h)
        const auto* Letters=Dash::Type[Display?1:0];
        const auto* Drawn=Style>=0?Dash::Type[Style]:Letters;
        double L=0.;
        for(auto C:Words) L+=Letters[Dash::At(C)].Advance;
        const double K=FMath::Min(Height/Letters[0].Height,MaxWidth/FMath::Max(L,1.));
        X-=L*K*(Align<0?0.:Align>0?1.:.5);
        Y+=Letters[0].Height*K*.5;
        for(auto C:Words) {
            const auto& Glyph=Drawn[Dash::At(C)];
            if(C!=' ') Stamp(Glyph.UV,X+(Glyph.X+Glyph.UV.W*.5)*K,Y+(Glyph.Y+Glyph.UV.H*.5)*K,Glyph.UV.W*K,Glyph.UV.H*K,Color);
            X+=Letters[Dash::At(C)].Advance*K;
        }
    }
    // Large words that stand on the picture itself: filled, with a dark edge.
    void Shout(const FString& Words,double X,double Y,double Height,FLinearColor Color,double MaxWidth=1000.,int Align=0) const
    {
        Label(Words,X,Y+Height*.09,Height,Faded(Navy,Color.A),true,MaxWidth,Align,2);
        Label(Words,X,Y,Height,Faded(Navy,Color.A),true,MaxWidth,Align,2);
        Label(Words,X,Y,Height,Color,true,MaxWidth,Align);
    }
    // Cut a sentence into lines that fit.
    TArray<FString> Wrapped(const FString& Words,double Height,double Wide) const
    {
        TArray<FString> Parts,Lines; FString Line;
        taal::Zeg(Words).ParseIntoArray(Parts,TEXT(" "));
        for(const FString& Part:Parts) {
            const FString Longer=Line.IsEmpty()?Part:Line+TEXT(" ")+Part;
            if(!Line.IsEmpty() && Measure(Longer,Height)>Wide) { Lines.Add(Line); Line=Part; } else Line=Longer;
        }
        if(!Line.IsEmpty()) Lines.Add(Line);
        for(const FString& Each:Lines) taal::Ken(Each);
        return Lines;
    }
    // A picture cut in nine, so that its corners stay round at any size: `Cut` pixels of it make a corner of `Round`.
    void Nine(Dash::Part P,double X,double Y,double A,double B,double Round,double Cut,FLinearColor Color) const
    {
        const double R=FMath::Min(Round,FMath::Min(A,B)*.5);
        const double Xs[]={X-A*.5,X-A*.5+R,X+A*.5-R,X+A*.5}, Ys[]={Y-B*.5,Y-B*.5+R,Y+B*.5-R,Y+B*.5};
        const double Us[]={double(P.X),P.X+Cut,P.X+P.W-Cut,double(P.X+P.W)}, Vs[]={double(P.Y),P.Y+Cut,P.Y+P.H-Cut,double(P.Y+P.H)};
        for(int j=0;j<3;j++) for(int i=0;i<3;i++) {
            if(Xs[i+1]-Xs[i]<.01 || Ys[j+1]-Ys[j]<.01) continue;
            Hud->DrawTexture(Sheet,Xs[i]*S,Ys[j]*S,(Xs[i+1]-Xs[i])*S,(Ys[j+1]-Ys[j])*S,Us[i]/Dash::Wide,Vs[j]/Dash::High,(Us[i+1]-Us[i])/Dash::Wide,(Vs[j+1]-Vs[j])/Dash::High,Color,BLEND_Translucent);
        }
    }
    void Soft(double X,double Y,double A,double B,double Round,double Alpha=1.) const { Nine(Dash::Soft,X,Y+5.,A+34.,B+34.,Round+17.,112.,Faded(Ink(0x030c24,.62f),Alpha)); }
    // A flat plate with round corners, for what lies in or on another one.
    void Plate(double X,double Y,double A,double B,FLinearColor Color,double Round=22.) const { Nine(Dash::Body,X,Y,A,B,Round,64.,Color); }
    void Shine(double X,double Y,double A,double B,double Round,double Alpha=1.) const
    {
        Nine(Dash::Gloss,X,Y,A,B,Round,64.,Faded(White,.42*Alpha)); Nine(Dash::Rim,X,Y,A,B,Round,64.,Faded(White,.62*Alpha));
    }
    // The one plate everything on the glass stands on: a soft shadow, a body that darkens downwards and light along the edge.
    void Card(double X,double Y,double A,double B,FLinearColor Color,double Round=26.,double Alpha=1.) const
    {
        Soft(X,Y,A,B,Round,Alpha); Plate(X,Y,A,B,Faded(Color,Alpha),Round); Shine(X,Y,A,B,Round,Alpha);
    }
    void Panel(double X,double Y,double A,double B,FLinearColor Color) const { Card(X,Y,A,B,Color.R==Navy.R && Color.B==Navy.B?Faded(Glass,Color.A):Color,B*.5,Color.A); }
    void Board(double X,double Y,double A,double B,FLinearColor Color,double Alpha=1.) const
    {
        Soft(X,Y,A+8.,B+8.,30.,Alpha); Plate(X,Y,A+8.,B+8.,Faded(White,Alpha),30.); Plate(X,Y,A,B,Faded(Color.R==Navy.R && Color.B==Navy.B?Ink(0x173780):Color,Alpha),26.); Shine(X,Y,A,B,26.,Alpha*.8);
    }
    void Disc(double X,double Y,double D,FLinearColor Color) const { Stamp(Dash::Circle,X,Y,D,D,Color); }
    void Coin(double X,double Y,double D,FLinearColor Color,double Alpha=1.) const
    {
        Stamp(Dash::Blur,X,Y+4.+D*.02,D*1.34,D*1.34,Faded(Ink(0x030c24,.62f),Alpha)); Disc(X,Y,D,Faded(Color,Alpha));
        Stamp(Dash::Glint,X,Y,D,D,Faded(White,.42*Alpha)); Stamp(Dash::Halo,X,Y,D,D,Faded(White,.62*Alpha));
    }
    // A piece of a ring, from one angle to another (degrees, 0 to the right, clockwise).
    void Arc(Dash::Part P,double X,double Y,double D,double From,double To,FLinearColor A,FLinearColor B) const;
    void KartGlas() const; void Splashes(double Wet,bool bMud) const;      // the kart track (IslandSpelKartShow.cpp); water or mud that runs down the glass
    void WeideGlas() const;         // the play meadow (IslandSpelWeideShow.cpp)
    void SpelGlas() const;          // the fair and the games for two (IslandSpelShow.cpp)
    void Bar(double X,double Y,double A,double B,double Part,FLinearColor Color,double Alpha=1.) const
    {
        Plate(X,Y,A,B,Faded(Ink(0x04102d,.72f),Alpha),B*.5);
        const double Long=FMath::Clamp(Part,0.,1.)*(A-4.);
        if(Long>1.) { const double R=FMath::Max(Long,B-4.); Plate(X-A*.5+2.+R*.5,Y,R,B-4.,Faded(Color,Alpha),B*.5); Nine(Dash::Gloss,X-A*.5+2.+R*.5,Y,R,B-4.,B*.5,64.,Faded(White,.5*Alpha)); }
    }
    // Match the physical button colours and distinguish trigger caps from face buttons.
    static double KeyWide(const FString& KeyName,double Size) { return Size*FMath::Max(1.,.40+.315*KeyName.Len()); }
    void Key(FString KeyName,double X,double Y,double Size,double Alpha=1.) const
    {
        const bool Down=KeyName.Equals(TEXT("v"),ESearchCase::CaseSensitive);      // the V of the keyboard is a capital
        const bool Cross=KeyName.Len()==1 && (Down || KeyName==TEXT("+") || KeyName==TEXT("<") || KeyName==TEXT(">"));
        const bool Round=Pad && KeyName.Len()==1 && !Cross;
        const double A=KeyWide(KeyName,Size);        // as wide as the word was: what stands beside it was measured by that
        // "Touch" is his map: the large pad of a PlayStation controller, and the small button on the left of the other sort. "Samen" is that small button.
        if(Pad && !bank::Sony()) { if(KeyName==TEXT("Touch") || KeyName==TEXT("Samen")) KeyName=TEXT("View"); else if(KeyName==TEXT("L3")) KeyName=TEXT("LS in"); else if(KeyName==TEXT("R3")) KeyName=TEXT("RS in"); }
        if(Pad && KeyName==TEXT("Samen")) KeyName=TEXT("View");
        if(Pad && KeyName==TEXT("Touch")) {
            const double B=Size*.86;
            Plate(X,Y+Size*.07,A+Size*.12,B+Size*.12,Faded(Navy,Alpha),Size*.24); Plate(X,Y,A,B,Faded(White,Alpha),Size*.20); Plate(X,Y,A-Size*.16,B-Size*.16,Faded(Ink(0xc9d6ee),Alpha),Size*.14);
            Disc(X,Y+Size*.02,Size*.30,Faded(Navy,Alpha)); Stamp(Dash::Ring,X,Y+Size*.02,Size*.50,Size*.50,Faded(Navy,.55*Alpha));
            return;
        }
        if(Pad && (KeyName==TEXT("LS") || KeyName==TEXT("RS"))) {
            // A stick to push, seen from above; pressing it in is L3 or R3.
            const bool Left=KeyName==TEXT("LS"); Disc(X,Y+Size*.06,Size*1.12,Faded(Navy,Alpha)); Disc(X,Y,Size*.98,Faded(Ink(0x3a4668),Alpha)); Disc(X,Y-Size*.03,Size*.70,Faded(White,Alpha));
            for(int i=0;i<4;i++) { const double T=i*90., Q=FMath::DegreesToRadians(T); Stamp(Dash::Next,X+Size*.42*FMath::Cos(Q),Y+Size*.42*FMath::Sin(Q),Size*.17,Size*.17,Faded(White,Alpha),T); }
            Label(Left?TEXT("L"):TEXT("R"),X,Y-Size*.04,Size*.46,Faded(Navy,Alpha),false,Size);
            return;
        }
        const bool Small=Pad && bank::Sony() && (KeyName==TEXT("View") || KeyName==TEXT("Menu"));
        if(Pad && KeyName.Len()>1 && bank::Sony()) {
            // The same places have other names there.
            static const TCHAR* Names[][2]={{TEXT("LB"),TEXT("L1")},{TEXT("RB"),TEXT("R1")},{TEXT("LT"),TEXT("L2")},{TEXT("RT"),TEXT("R2")},{TEXT("View"),TEXT("Share")},{TEXT("Menu"),TEXT("Options")}};
            for(const auto& Each:Names) if(KeyName==Each[0]) { KeyName=Each[1]; break; }
        }
        if(Round && bank::Sony()) {
            // No letters but shapes: what is X on the one is the square of the other, and its cross sits where the A is.
            Disc(X,Y+Size*.08,Size*1.14,Faded(Navy,Alpha)); Disc(X,Y-Size*.03,Size*.96,Faded(Ink(0x2a3558),Alpha)); Stamp(Dash::Glint,X,Y-Size*.03,Size*.96,Size*.96,Faded(White,.5*Alpha));
            const double Yk=Y-Size*.03;
            if(KeyName==TEXT("A")) Stamp(Dash::Cross,X,Yk,Size*.52,Size*.52,Faded(Ink(0x8fbcff),Alpha));
            else if(KeyName==TEXT("B")) { Disc(X,Yk,Size*.56,Faded(Ink(0xff7a72),Alpha)); Disc(X,Yk,Size*.36,Faded(Ink(0x2a3558),Alpha)); }
            else if(KeyName==TEXT("X")) { Plate(X,Yk,Size*.50,Size*.50,Faded(Ink(0xff9bd6),Alpha),Size*.06); Plate(X,Yk,Size*.32,Size*.32,Faded(Ink(0x2a3558),Alpha),Size*.03); }
            else {
                // Three sides and round corners: a triangle, not an arrow that points up. The wider, thin line below it softens the slanted edges.
                const double R=Size*.30, Low=Yk+Size*.05, Broad=Size*.105; const FLinearColor Tone=Faded(Ink(0x66e6b4),Alpha);
                const FVector2D Top(X,Low-R), Right(X+R*.866,Low+R*.5), Left(X-R*.866,Low+R*.5), Foot(X,Low+R*.5);
                Stroke({Foot,Right,Top,Left,Foot},Broad+1.5/S,Faded(Tone,.4)); Stroke({Foot,Right,Top,Left,Foot},Broad,Tone);
                for(const FVector2D& At:{Top,Right,Left}) Disc(At.X,At.Y,Broad*1.08,Tone);
            }
            return;
        }
        if(Round) {
            const auto Tint=KeyName==TEXT("Y")?Lemon:KeyName==TEXT("X")?Ink(0x71bcff):KeyName==TEXT("B")?Ink(0xff7357):Ink(0x69ed81);
            Disc(X,Y+Size*.08,Size*1.14,Faded(Navy,Alpha)); Disc(X,Y+Size*.03,Size,Faded(Mixed(Tint,Navy,.45),Alpha)); Disc(X,Y-Size*.03,Size*.96,Faded(Tint,Alpha)); Stamp(Dash::Glint,X,Y-Size*.03,Size*.96,Size*.96,Faded(White,Alpha));
            Label(KeyName,X,Y-Size*.04,Size*.52,Faded(Navy,Alpha),false,A*.82);
            return;
        }
        // The cap stands on a dark edge and has a front below its face.
        Nine(Dash::Body,X,Y+Size*.04,A+Size*.15,Size*1.15,Size*.34,64.,Faded(Navy,Alpha));
        Nine(Dash::Cap,X,Y+Size*.02,A,Size,Size*.28,46.,Faded(White,Alpha));
        const double Mid=Y-Size*.035;
        if(Small && bank::Five()) {
            // The two small ones beside the touch pad have no name on them: three rays on the left, three lines on the right.
            const bool Rays=KeyName==TEXT("Share");
            for(int i=-1;i<2;i++) if(Rays) Stamp(Dash::Body,X+i*Size*.24,Mid-(i?0.:Size*.05),Size*.10,Size*.40,Faded(Navy,Alpha),i*32.); else Rect(Faded(Navy,Alpha),X-Size*.24,Mid+i*Size*.18-Size*.045,Size*.48,Size*.09);
        } else if(Cross) {
            // The cross on the pad, with the arm that he has to press.
            const double Turn=Down?90.:KeyName==TEXT("+")?-90.:KeyName==TEXT("<")?180.:0.;
            Stamp(Dash::Plus,X,Mid,Size*.92,Size*.92,Faded(Navy,Alpha));
            Stamp(Dash::Next,X+Size*.23*FMath::Cos(FMath::DegreesToRadians(Turn)),Mid+Size*.23*FMath::Sin(FMath::DegreesToRadians(Turn)),Size*.36,Size*.36,Faded(Lemon,Alpha),Turn);
        } else Label(KeyName,X,Mid,Size*(KeyName.Len()==1?.54:.36),Faded(Navy,Alpha),false,A*.84);
    }
    // What can be clicked, and whether the pointer is on it. The pawn looks these up when he clicks.
    static uint32 Zone(EAct Act,int32 Value) { return glass::Id(64u+uint32(Act),Value); }
    bool Spot(EAct Act,int32 Value,double X,double Y,double A,double B) const
    {
        Pawn->Zones.Add({Act,Value,FBox2D(FVector2D(X-A*.5,Y-B*.5),FVector2D(X+A*.5,Y+B*.5))});
        return Pointing && Pawn->Target.Act==Act && Pawn->Target.Value==Value;
    }
    // How far a button has come up under the pointer, and how far it is pressed in: a size to multiply with.
    double Lift(EAct Act,int32 Value,bool Over,double Grow=.06) const
    {
        const double Up=glass::Spring(Zone(Act,Value),Over?1.:0.,420.,24.), Gone=glass::Tapped(Zone(Act,Value));
        return 1.+Grow*Up+(Gone<.3?-.10*FMath::Sin(PI*FMath::Min(1.,Gone/.12))+.07*FMath::Sin(PI*FMath::Clamp((Gone-.12)/.18,0.,1.)):0.);
    }
    void Action(const TCHAR* Button,const FString& Word,double X,double Y,double Wide,FLinearColor Color,EAct Act=EAct::None) const
    {
        const bool Over=Act!=EAct::None && Spot(Act,0,X,Y,Wide,57.);
        const double K=Act!=EAct::None?Lift(Act,0,Over):1., A=KeyWide(Button,34.);
        const bool Dark=Color.R==Navy.R && Color.B==Navy.B, Night=Dark || (Color.R==Blue.R && Color.B==Blue.B);
        if(Over) Plate(X,Y,Wide*K+8.,52.*K+8.,White,30.);
        Card(X,Y,Wide*K,52.*K,Over && !Night?Lemon:Dark?Glass:Color,26.);
        Key(Button,X-Wide*K*.5+13.+A*.5,Y-1.,34.);
        Label(Word,X+A*.5+3.,Y,18.,Night?White:Navy,false,Wide-A-44.);
    }
    // A round picture with its key.
    void Knob(Dash::Part Picture,const TCHAR* Button,double X,double Y,double D,double Turn=0.,FLinearColor Color=Ink(0x2f6fe0),double Alpha=1.) const
    {
        Coin(X,Y,D,Color,Alpha); Mark(Picture,X,Y-D*.05,D*1.02,D*.98,Turn,Faded(White,Alpha));
        if(Button) Key(Button,X-D*.36,Y+D*.38,D*.40,Alpha);
    }
    // A large button that is a picture: the word below it is small.
    bool Tile(EAct Act,int32 Value,Dash::Part Picture,const TCHAR* Button,const FString& Word,double X,double Y,double A,double B,FLinearColor Color,double Turn=0.) const;
    // The glove. Its finger tip is what points.
    void Finger() const
    {
        if(!Pointing || Pawn->bPad || Pawn->Wiel.bKeys) return;
        const double Gone=glass::Tapped(1u), Press=Gone<.22?FMath::Sin(PI*Gone/.22):0., D=54.*(1.-.14*Press);
        if(Gone<.4) Stamp(Dash::Thin,Pawn->Pointer.X,Pawn->Pointer.Y,24.+90.*Gone/.4,24.+90.*Gone/.4,Faded(Lemon,1.-Gone/.4));
        Mark(Dash::Play::Hand,Pawn->Pointer.X+D*.44,Pawn->Pointer.Y+D*.39,D,D);
    }
    void Triangles(const TArray<FCanvasUVTri>& List,const FTexture* Skin) const
    {
        if(!List.Num()) return;
        FCanvasTriangleItem Item(List,Skin?Skin:GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Item);
    }
    // A line with round joints.
    void Stroke(const TArray<FVector2D>& Path,double Wide,FLinearColor Color) const
    {
        TArray<FCanvasUVTri> List;
        const auto Add=[&](FVector2D A,FVector2D B,FVector2D C) {
            FCanvasUVTri T; T.V0_Pos=A*S; T.V1_Pos=B*S; T.V2_Pos=C*S; T.V0_UV=T.V1_UV=T.V2_UV=FVector2D(.5,.5);
            T.V0_Color=T.V1_Color=T.V2_Color=Color; List.Add(T);
        };
        for(int i=0;i+1<Path.Num();i++) {
            const FVector2D Way=(Path[i+1]-Path[i]).GetSafeNormal();
            if(Way.IsNearlyZero()) continue;
            const FVector2D Side=FVector2D(-Way.Y,Way.X)*Wide*.5;
            Add(Path[i]+Side,Path[i+1]+Side,Path[i+1]-Side); Add(Path[i]+Side,Path[i+1]-Side,Path[i]-Side);
            if(i) {
                // Fill the gap on the outside of the bend.
                const FVector2D Old=(Path[i]-Path[i-1]).GetSafeNormal();
                const FVector2D Was=FVector2D(-Old.Y,Old.X)*Wide*.5;
                const double Turn=Old.X*Way.Y-Old.Y*Way.X;
                if(Turn>0.) Add(Path[i],Path[i]-Was,Path[i]-Side); else Add(Path[i],Path[i]+Side,Path[i]+Was);
            }
        }
        Triangles(List,nullptr);
    }
    // Somebody's face in a round frame.
    void Face(island::Who Who,double X,double Y,double D,FLinearColor Rim) const
    {
        Stamp(Dash::Blur,X,Y+4.,D*1.42,D*1.42,Ink(0x030c24,.6f)); Disc(X,Y,D+7.,White); Disc(X,Y,D,Rim); Stamp(Dash::Halo,X,Y,D+7.,D+7.,White);
        const int Index=int(Who)-1;
        if(Index>=0 && Index<8) Mark(Dash::Play::Face[Index],X,Y,D*.96,D*.96,0.,FLinearColor::White,true);
    }
    // Which way it is: an arrow on a coin, and how far.
    void Pointer(double X,double Y,double D,double Angle,double Metres,FLinearColor Color) const;
    void Confetti() const;

    // The screens, each in the file of what it shows.
    void Chart();            // IslandMap.cpp: the whole island
    // What lies over the paper of the big map (IslandMapLife.cpp), and how it lies on the desk now.
    struct FOver { TFunctionRef<FVector2D(double,double)> On; TFunctionRef<bool(const FVector2D&,double)> Shown; double Open,Pop,Night,Zoom,Px; };
    void MapLanes(const FOver& V); void MapSea(const FOver& V); void MapSky(const FOver& V); void MapGuests(const FOver& V); void MapInvite(); void MapWindow(double X,double Y);
    void Dog(int Breed,double X,double Y,double D) const;     // IslandDress.cpp: a portrait of one of the dogs
    void Compass();          // IslandCompass.cpp: and the little round one in the corner
    // What lives and moves on both of them (IslandCompass.cpp). On: from the world to the desk, false where it is not to be seen;
    // Least: how small a car may become there; Night: 0 to 1.
    using FOn=TFunctionRef<bool(double,double,FVector2D&)>;
    void Living(FOn On,double Least,double Night) const;
    void Sheet2(struct FChartPaper& Paper,const TArray<FCanvasUVTri>& List) const;       // a painted sheet, with night, snow and waves over it
    void Art(Dash::Part P,double X,double Y,double A,double B,double Spin=0.,FLinearColor Color=FLinearColor::White) const;     // out of ChartArt.inl
    void Closet();           // IslandDress.cpp
    void Toybox();           // IslandMaking.cpp: the row with pictures of what he can build
    bool OnDuty() const;     // IslandWorkSigns.cpp: the card and the button of the work
    void Labour(UTexture2D* Signs) const;
    void Tale();             // IslandScreens.cpp: who speaks, what to do, his level and what he won
    void Grid();             // the race
    void Cinema();           // the opening film
    void Shop();             // IslandShop.cpp: the garage
    void Pause();            // IslandPause.cpp
    // One button, eight pictures (IslandWielShow.cpp), the weather as a row, the button beside what it is for, and what is behind the gear (IslandWielPapa.cpp).
    void Wielen(); void Skies(); void Kast(); void HeldPlaat(int Which,double X,double Y,double D,double Turn=0.) const; bool Wijzer(bool bRoom); void WielPlaat(int Which,double X,double Y,double D,double Turn=0.,float Alpha=1.f) const; void WielSign(double X,double Y,double D,float Alpha=1.f) const;
    Dash::Part Air() const; void Papa(); void Buttons(double Open); double W1280() const { return FMath::Min(W,1500.); }
    void Trips();            // and the old list of trips
    void Curtain();          // IslandTitle.cpp: the picture while the island wakes up, and the moment with the logo after it
    void Weg(double Alpha,double Part) const;           // the road under the painting, with a car on it as far as Part
    // Who plays (IslandSpelersScherm.cpp).
    void Cadeaus(); void CadeauWinkel(double X,double Y);             // presents between the players (IslandSpelersCadeau.cpp)
    void Erbij(); void ErbijRij(const struct FErbijScherm& R,double X,double Y,double K) const;       // his brother wants to join (IslandSpelersErbij.cpp)
    void WieBord(); void WieWeg(); void WieLijst(double Ease) const; void WieGezicht(const island::spelers::Card& C) const;
    void WieKaart(const island::spelers::Card& C,double X,double Y,double K,double Up,double Alpha,bool bMine) const;
    static TArray<TPair<int,FLinearColor>> KopLagen(const island::Look& L,double Alpha);       // what a face is made of: which picture of the sheet, in which colour
    void Kop(const island::Look& L,double X,double Y,double D,FLinearColor Rim,double Alpha=1.) const;       // somebody's head as he dressed it, in a round frame
    void Dashes(double X,double Y,double A,double B,double R,double Wide,FLinearColor Color) const;
    void Meters(bool Launching);        // IslandHUD.cpp: speed, height, depth
    void RailBoard(bool Shown);         // IslandRailHud.cpp: the buttons in the train
    // The button for his own seat: a steering wheel while he sees his ride from behind, his ride while he looks out of it.
    // An eye, for the button that shows the world through his own.
    void Oog(double X,double Y,double D) const
    {
        const double Blink=FMath::Fmod(Now,5.3)<.13?.12:1.;
        Plate(X,Y,D,D*.62*Blink,White,D*.31*Blink); Disc(X,Y,D*.50*FMath::Sqrt(Blink),Ink(0x2f7df2)); Disc(X,Y,D*.26*Blink,Navy); Disc(X-D*.07,Y-D*.08,D*.11*Blink,White);
    }
    // The button itself, with its key: inside, or behind himself again.
    void Peek(double X,double Y,double Size,bool bWithin,bool bWheel) const
    {
        Coin(X,Y,Size,bWithin?Lemon:Ink(0x1fa6c8));
        if(bWheel) Helm(X,Y,Size*.68,bWithin); else if(bWithin) Mark(Dash::Play::Walk,X,Y-Size*.02,Size*.66,Size*.74); else Oog(X,Y,Size*.70);
        Key(Pad?TEXT("RS"):TEXT("Q"),X-Size*.5,Y+Size*.33,30.);
    }
    // What F does in a ride: water, a snowball, or a balloon full of water.
    void Worp(double X,double Y,double Size,island::Helper::Toy What,bool bSnow,bool bOn) const
    {
        Coin(X,Y,Size,bOn?Lemon:Ink(0x2f7df2));
        const double D=Size*.44;
        if(What==island::Helper::Toy::Jet) Mark(Dash::Play::Drop,X,Y-Size*.02,Size*.62,Size*.70);
        else if(bSnow) { Disc(X,Y,D+3.,Navy); Disc(X,Y,D,White); Disc(X+D*.10,Y+D*.12,D*.66,Ink(0xd5e6fb)); Disc(X-D*.06,Y-D*.06,D*.62,White); }
        else {
            Disc(X-1.,Y+D*.58,D*.26,Navy); Disc(X,Y-D*.06,D+4.,Navy); Disc(X-1.,Y+D*.56,D*.17,Ink(0xff4f8a));
            Disc(X,Y-D*.06,D,Ink(0xff4f8a)); Disc(X-D*.18,Y-D*.26,D*.30,Ink(0xffc0d6));
        }
        Key(Pad?TEXT("B"):TEXT("F"),X-Size*.5,Y+Size*.33,28.);
    }
    void Helm(double X,double Y,double D,bool bInside) const
    {
        if(bInside && Ride(Pawn->Game.model[Pawn->Game.active],X,Y-D*.02,D*1.16,D*.80)) return;
        const double Turn=8.*FMath::Sin(Now*1.7);
        for(int Pass=0;Pass<2;Pass++) {
            const FLinearColor Tint=Pass?Ink(0xf4f7ff):Faded(Shade,.7); const double Low=Pass?0.:D*.045;
            Stamp(Dash::Ring,X,Y+Low,D,D,Tint);
            for(int k=0;k<3;k++) { const double A=FMath::DegreesToRadians(Turn+(k==0?180.:k==1?0.:90.)), R=D*.23; Stamp(Dash::Plate,X+FMath::Cos(A)*R,Y+Low+FMath::Sin(A)*R,D*.40,D*.115,Tint,Turn+(k==0?180.:k==1?0.:90.)); }
            Disc(X,Y+Low,D*.30,Tint);
        }
        Disc(X,Y,D*.17,Coral);
    }
    void Corner(bool Shown);            // the round buttons round the little map
    void Purse(bool Shown);             // his stars
    void Hurray();                      // the pop-up for what he achieves
    void Playing();                     // all of it, while he plays
    void Ask() const;                   // the yellow card of the E key
    void Hands() const;                 // the keys of what he plays in his house or on his ship
    double FromSeat() const, BesideDial() const;

    // IslandSamenScreen.cpp: playing together.
    void Kid(const island::samen::Face& F,int Slot,double X,double Y,double D,double Alpha=1.,bool bAsleep=false) const;      // a friend, round, in his own colour
    void Gamepad(double X,double Y,double D,double Alpha=1.) const;          // a controller
    void Sofa(double X,double Y,double A) const;                             // two on one sofa: he with the keyboard, his father with a controller
    Dash::Part FunPicture(int Sort1) const; const TCHAR* FunWord(int Sort1) const;     // a game for all of them: its picture and its name
    void Kijker() const;                                                     // what he looks through: the periscope, a telescope
    bool Nacht(); void Boekje();                                                           // the little book of secrets (IslandRegieShow.cpp)
    void SamenSticker(); void SamenPages(); void SamenBoard(int Shows,double Pop) const; void Sticker(int Which,const island::Gedaan::Sticker& Is,double X,double Y,double D,bool bHas) const;      // the picture book of the two of them
    void SamenHand();                                                        // what they can do with two, as a row of pictures, and what they do now
    void SamenKijk() const;                                                  // what somebody points at (IslandSamenKijk.cpp)
    void SamenChest() const;                                                 // the chest with two locks (IslandSamenSchatShow.cpp)
    void SamenCups();                                                        // after a race with friends (IslandSamenPodium.cpp)
    void SamenGame() const;                                                  // the game that is on: the count, who is it, the peephole, the party at the end
    void SamenButton(double X,double Y,double A,double B,bool bKey=true) const; bool SamenShown() const;
    void SamenHeads() const;            // over their heads, along the edge, what there is to tell and the invitation
    void SamenPins(TFunctionRef<FVector2D(double,double)> On,double D,bool Click) const;      // on a map
    void SamenBoard();                  // the screen with everybody
};
