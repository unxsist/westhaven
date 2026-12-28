// The wheel round his own figure, the weather as a row of pictures, and the small pictures of a button beside what it is for. What they do: IslandWielGame.cpp.
#include "IslandPaint.h"
#include "IslandDierenWild.h"
#include "IslandPotloodShow.h"
#include "IslandSamenBank.h"
#include "IslandSamenGame.h"

using namespace island;

namespace
{
enum EKept : uint32 { KWiel=960, KLift, KWord, KSky, KPin, KSign };
const uint32 Tints[wiel::Aantal]={0x2f6ff0,0x1fa6c8,0xffb21e,0x7b4be0,0x2fae5b,0x4f97f5,0xe8901c,0xd8384a};
const TCHAR* const PlaatWords[wiel::Aantal]={TEXT("Garage"),TEXT("Kaart"),TEXT("Speelgoedkist"),TEXT("Toverpotlood"),TEXT("Kleren"),TEXT("Weer"),TEXT("Hond"),TEXT("Naar huis")};
}

// The weather as it is now, as one picture.
Dash::Part FSketch::Air() const
{
    const Weather& Sky=Pawn->Game.weather; const Dash::Part Signs[]={Dash::Play::Sun,Dash::Play::Cloud,Dash::Play::Rain,Dash::Play::Storm,Dash::Play::Mist,Dash::Play::Snow};
    return (Sky.hour<5.5 || Sky.hour>=20.2) && int(Sky.now)==0?Dash::Play::Moon:Signs[FMath::Clamp(int(Sky.now),0,5)];
}

// What is on a picture of the wheel, without its coin. Turn: how lively it is.
void FSketch::WielPlaat(int Which,double X,double Y,double D,double Turn,float Alpha) const
{
    const FLinearColor C(1.f,1.f,1.f,Alpha); const auto& G=Pawn->Game;
    switch(Which) {
    case wiel::Garage: Mark(Dash::Play::Garage,X,Y,D,D,Turn,C); break;
    case wiel::Kaart: Mark(Dash::Play::Chart,X,Y,D*.98,D*.92,Turn,C); break;
    case wiel::Speelgoed: Mark(Dash::Play::Toys,X,Y-D*.03,D*1.02,D*.96,Turn,C); break;
    case wiel::Potlood: if(Alpha>.5f) UIslandPenShow::Sign(*this,X,Y,D*.98,Turn*1.5); break;
    case wiel::Kleren: Mark(Dash::Play::Shirt,X,Y,D*.90,D*.90,Turn,C); break;
    case wiel::Weer: Mark(Air(),X,Y,D*1.02,D*.96,Turn,C); break;
    case wiel::Hond: if(G.pet.on && Alpha>.5f) Dog(G.pet.breed,X,Y,D*.98); else Mark(Dash::Play::Bone,X,Y,D*.88,D*.88,Turn,C); break;
    default: Mark(Dash::Play::House,X,Y-D*.02,D*.96,D*.94,Turn,C); break;
    }
}

// The wheel itself, small: eight coloured dots round a white one.
void FSketch::WielSign(double X,double Y,double D,float Alpha) const
{
    Coin(X,Y,D,Ink(0x173780),Alpha);
    for(int i=0;i<wiel::Aantal;i++) Disc(X+wiel::PlaceX(i)*D*.33,Y+wiel::PlaceY(i)*D*.33,D*(.20+.03*FMath::Max(0.,FMath::Sin(Now*2.4-i*.785))),Faded(Ink(Tints[i]),Alpha));
    Disc(X,Y,D*.22,Faded(White,Alpha));
}

void FSketch::Wielen()
{
    auto& W=Pawn->Wiel; const auto& R=W.Ring;
    if(!R.open && W.No<.55 && W.NoWhich>=0) {           // that one cannot be now: it shakes its head and goes
        const double Gone=W.No/.55, D=118.*(1.-.25*Gone), X=X0+9.*FMath::Sin(W.No*46.)*(1.-Gone), Y=H*.44;
        Coin(X,Y,D+10.,White,1.-Gone); Coin(X,Y,D,Ink(0x6b7690),1.-Gone); WielPlaat(W.NoWhich,X,Y,D*.80,0.,float(.75*(1.-Gone))); if(Gone<.7) Stamp(Dash::Cross,X+D*.34,Y+D*.32,46.,46.,Faded(Coral,1.-Gone));
    }
    if(W.bSky) { if(W.bKast) Kast(); else Skies(); return; }
    const double In=glass::Slide(glass::Id(KWiel),R.open?1.:0.,R.open?30.:20.,0.);           // there within a tenth of a second
    if(In<.02) return;
    const bool bTall=H>900.; const float Alpha=float(FMath::Min(1.,In*1.25));
    const double Mx=X0, My=H*.5-(bTall?14.:8.), Rx=bTall?430.:FMath::Min(366.,W1280()*.29), Ry=bTall?356.:244., D=bTall?164.:130.;
    W.Middle=FVector2D(Mx,My); W.Reach=FVector2D(Rx,Ry);
    // The world stays to be seen, a little darker, with him in the middle of it.
    Rect(Ink(0x041335,.42f*Alpha),0.,0.,this->W,H);
    Stamp(Dash::Blur,Mx,My,Rx*3.3,Ry*3.4,Ink(0x04102d,.34f*Alpha));
    const auto Coin1=[&](int i) {
        const bool Mine=R.pick==i, Can=Pawn->WielCan(i); const double Up=glass::Spring(glass::Id(KLift,i),Mine?1.:0.,420.,22.);
        // They fly out of the middle, one a hair later than the next, and hang there a little alive.
        const double Out=FMath::Clamp(In*1.18-.022*i,0.,1.), Soft1=1.-FMath::Square(1.-Out), Bob=2.2*FMath::Sin(Now*1.9+i*1.3);
        const double X=Mx+wiel::PlaceX(i)*Rx*Soft1*(1.+.035*Up), Y=My+wiel::PlaceY(i)*Ry*Soft1*(1.+.045*Up)+Bob, Size=D*(.35+.65*Soft1)*(1.+.24*Up);
        if(Mine) Stamp(Dash::Glow,X,Y,Size*2.0,Size*2.0,Ink(0xffe15a,.75f*Alpha*float(FMath::Clamp(Up,0.,1.))));
        Coin(X,Y,Size+12.,Mine?Lemon:White,Alpha); Coin(X,Y,Size,Can?Ink(Tints[i]):Ink(0x6b7690),Alpha);
        WielPlaat(i,X,Y-Size*.02,Size*.80,Mine?7.*FMath::Sin(Now*8.):2.5*FMath::Sin(Now*1.6+i),Can?Alpha:Alpha*.55f);
        if(!Can) Stamp(Dash::Cross,X+Size*.34,Y+Size*.32,Size*.30,Size*.30,Faded(Coral,Alpha));
        if(Out>.8 && !Mine) Shout(PlaatWords[i],X,Y+Size*.5+15.,17.,Faded(White,Alpha),D+34.);
    };
    for(int i=0;i<wiel::Aantal;i++) if(i!=R.pick) Coin1(i);
    if(R.pick>=0) Coin1(R.pick);
    // In the middle, just above his head: the word of the picture he is on, and the button that takes it. While he holds the wheel, letting go is what takes it.
    const double Word=glass::Slide(glass::Id(KWord),R.pick>=0?1.:0.,18.,0.);
    static int Last=0; if(R.pick>=0) Last=R.pick;
    const double Yw=My-10.;
    if(Word>.03) {
        const FString Text=PlaatWords[Last]; const double Tall=bTall?36.:31., Room=R.holding?0.:52., Wide=FMath::Max(220.,Length(Text,Tall,true)+Room+52.);
        Card(Mx,Yw,Wide*(.8+.2*Word),bTall?72.:62.,Ink(0x102246,.95f*Alpha*float(Word)),30.);
        Label(Text,Mx+Room*.5,Yw-1.,Tall,Faded(Lemon,Alpha*Word),true,Wide-Room-24.);
        if(!R.holding) Key(Pad?TEXT("A"):TEXT("Enter"),Mx-Wide*.5+40.,Yw-1.,34.,Alpha*Word);
    } else if(R.age>.5) {
        // Nothing yet: which way he can push.
        const double Hint=FMath::Clamp((R.age-.5)*4.,0.,1.)*Alpha;
        if(Pad) Key(TEXT("LS"),Mx,Yw,52.+3.*Beat,Hint); else { Mark(Dash::Play::Mouse,Mx,Yw-4.,56.,64.,6.*Beat,FLinearColor(1.f,1.f,1.f,float(Hint))); }
    }
    // The way his hand points, as a small arrow round the word.
    if(R.pick>=0) { const double T=R.pick*45.-90., Q=FMath::DegreesToRadians(T); Stamp(Dash::Next,Mx+FMath::Cos(Q)*Rx*.63,My-6.+FMath::Sin(Q)*Ry*.42,34.,34.,Faded(Lemon,Alpha),T); }
}

// Weather, hour and Christmas in a row under the world, so that he sees it happen behind it.
void FSketch::Skies()
{
    auto& W=Pawn->Wiel; const auto& G=Pawn->Game; const Weather& Sky=G.weather;
    static const TCHAR* Names[11]={TEXT("Zon"),TEXT("Wolken"),TEXT("Regen"),TEXT("Sneeuw"),TEXT("Onweer"),TEXT("Mist"),TEXT("Ochtend"),TEXT("Dag"),TEXT("Avond"),TEXT("Nacht"),TEXT("Kerst")};
    const Dash::Part Signs[11]={Dash::Play::Sun,Dash::Play::Cloud,Dash::Play::Rain,Dash::Play::Snow,Dash::Play::Storm,Dash::Play::Mist,Dash::Play::Dawn,Dash::Play::Noon,Dash::Play::Dusk,Dash::Play::Night,Dash::Play::Snowman};
    static const uint32 Tone[11]={0x3f9bff,0x5d8fd6,0x3a74c8,0x7fb7ea,0x4b4f9c,0x7d94b0,0xf09a4a,0x2f8df2,0xd3603c,0x2b3a8c,0xd8384a};
    const double Up=glass::Slide(glass::Id(KSky),1.,14.,0.); if(W.SkyAge<.02) glass::Slide(glass::Id(KSky),0.,1.e6,0.);
    const bool bTwo=H>900.; const double Gap=bTwo?196.:FMath::Min(134.,(this->W-50.)/11.35), D=bTwo?136.:Gap*.72, High=bTwo?430.:160., Y=H-High*.5-14.+(1.-FMath::Square(1.-FMath::Clamp(Up,0.,1.)))*0.+(1.-Up)*(High+30.);
    Card(X0,Y,bTwo?Gap*6.+40.:Gap*11.35+20.,High,Ink(0x102a66,.80f),40.);
    const int Part=int(Sky.warp>=0.?(Sky.warp<11.?0:Sky.warp<17.2?1:Sky.warp<20.2?2:3):int(Sky.Part())); const int Now1=Pawn->SkyNow(); const bool bXmas=G.kerst.Dressed();
    for(int i=0;i<11;i++) {
        const bool bRow=i<6; const double X=bTwo?bRow?X0+(i-2.5)*Gap:X0+(i-8)*Gap:X0+(i-5)*Gap+(i<6?-.10:i<10?.02:.14)*Gap, Yi=bTwo?Y+(bRow?-102.:102.)-14.:Y-13.;
        const bool Over=Spot(EAct::Lucht,i,X,Yi+12.,Gap-6.,bTwo?196.:150.), On=i<6?i==Now1:i<10?i-6==Part:bXmas;
        const double K=Lift(EAct::Lucht,i,Over,.11)*(On?1.06:1.), Dd=D*K;
        if(On) Stamp(Dash::Glow,X,Yi,Dd*1.75,Dd*1.75,Ink(0xffe15a,.55f));
        Coin(X,Yi,Dd+(Over?13.:9.),On || Over?Lemon:White); Coin(X,Yi,Dd,i==10 && !bXmas?Ink(0x56627c):Ink(Tone[i]));
        Mark(Signs[i],X,Yi-Dd*.02,Dd*.84,Dd*.80,On || Over?4.*FMath::Sin(Now*4.+i):0.);
        if(i==10) { if(bXmas) Stamp(Dash::Tick,X+Dd*.36,Yi+Dd*.32,Dd*.34,Dd*.34,Mint); else Stamp(Dash::Cross,X+Dd*.36,Yi+Dd*.32,Dd*.32,Dd*.32,Coral); }
        Label(Names[i],X,Yi+D*.5+(bTwo?26.:19.),bTwo?22.:16.5,On?Lemon:White,true,Gap-10.);
    }
    // And the way out of it.
    const double Cx=X0+(bTwo?Gap*3.+2.:Gap*5.675-2.), Cy=Y-High*.5+2.; Key(Pad?TEXT("B"):TEXT("Esc"),Cx,Cy,34.);
    Finger();
}

// ---------------------------------------------------------------- the button beside what it is for
// The first times that he can do something: a small picture of the button he holds, on a string beside the car, the door or the animal. Never on top of him, never more than
// this one beside the yellow card, and gone for good when he has done it three times (IslandWiel.h: after some days away it comes back). True: it is there.
bool FSketch::Wijzer(bool bRoom)
{
    const auto& G=Pawn->Game; auto& W=Pawn->Wiel; const Pose& Me=G.Player(); const bool Walking=G.active==Foot;
    static FVector Where=FVector::ZeroVector; static FString Sign; static FVector2D At(0.,0.); static double Waits=0.; static int Which=-1;
    int Want=-1; FVector To=FVector::ZeroVector;
    if(bRoom && FMath::Abs(Me.speed)<2.6 && !G.airborne && !G.Swimming()) {
        const FString Word=Pawn->Prompt();
        if(!Word.IsEmpty() && Walking) {
            const Vehicle Near=G.Nearby(); int Who=-1; const auto Beast=G.dieren.Near(G,&Who); const bool bBeast=Who>=0 && (Beast==Dieren::Offer::Mount || Beast==Dieren::Offer::Stroke);
            if(bBeast && Word==(Beast==Dieren::Offer::Mount?TEXT("Opstappen"):TEXT("Aaien"))) {
                // An animal: over its back, his own ones and those that live in the wild.
                Want=Beast==Dieren::Offer::Mount?wiel::Instappen:wiel::Doen;
                if(Who<Dieren::Count) { const auto& B=G.dieren.all[size_t(Who)]; To=FVector(B.x,B.y,B.z+FMath::Clamp(Dieren::Van(Who).tall*B.scale,.8,4.)+.5); }
                else if(Who>=Dieren::Wilde) { const auto& B=G.dieren.wild->alle[size_t(Who-Dieren::Wilde)]; To=FVector(B.x,B.y,B.z+(Beast==Dieren::Offer::Mount?2.4:1.3)); }
                else Want=-1;
            } else if(Pawn->Boarding() && Near!=Foot && Word!=TEXT("Aaien")) {
                const Pose& P=G.fleet[Near]; const Model& M=ModelAt(G.model[Near]); const double Side=FMath::Sign(-FMath::Sin(P.yaw)*(Me.x-P.x)+FMath::Cos(P.yaw)*(Me.y-P.y));
                Want=wiel::Instappen; To=FVector(P.x-FMath::Sin(P.yaw)*Side*M.width*.42,P.y+FMath::Cos(P.yaw)*Side*M.width*.42,P.z+FMath::Clamp(M.length*.42,1.7,4.2));      // over the door on his side
            } else if(!Pawn->Boarding()) {
                if(Word==TEXT("Aaien") && G.pet.on) { Want=wiel::Doen; To=FVector(G.pet.x,G.pet.y,G.pet.z+1.15); }
                else if(G.nook>=0 && G.nook<int(G.spots.size())) { const auto& N=G.spots[size_t(G.nook)]; Want=wiel::Doen; To=FVector(N.x,N.y,N.z+1.9); }
            }
        }
        if(Want>=0 && W.Knows[Pawn->bPad].Knows(Want,W.Today.day)) Want=-1;
    }
    Waits=Want>=0?Waits+Dt:0.;
    if(Want>=0 && Waits>.25) { if(Which!=Want) { Which=Want; At=FVector2D::ZeroVector; } Where=To; Sign=Pawn->UseSign(); } else Want=-1;
    const double Up=glass::Spring(glass::Id(KPin),Want>=0?1.:0.,240.,18.);
    if(Up<.05 || Which<0) { if(Want<0) Which=-1; return false; }
    const FVector On=Canvas->Project(Where*100.); if(On.Z<=0.) return false;
    double X=On.X/S, Y=On.Y/S-62.; const double D=66.*FMath::Clamp(Up,0.,1.15);
    if(X<-60. || X>this->W+60. || Y<-60. || Y>H+20.) return false;                        // out of the picture: then the yellow card is enough
    X=FMath::Clamp(X,60.,this->W-60.); Y=FMath::Clamp(Y,60.,H-190.);
    // He himself stands in the middle: the picture goes to the side of him, never over him.
    const double HalfX=Walking?104.:150., Top=H*.34, Low=H*.86; double Foot1=X;
    if(FMath::Abs(X-X0)<HalfX && Y>Top && Y<Low) X=X0+(X<X0?-HalfX:HalfX);
    if(At.IsNearlyZero()) At=FVector2D(X,Y); At+=(FVector2D(X,Y)-At)*(1.-FMath::Exp(-Dt*14.)); X=At.X; Y=At.Y-3.*FMath::Abs(FMath::Sin(Now*2.6));
    Foot1=FMath::Clamp(Foot1,X-26.,X+26.);
    Stroke({FVector2D(X,Y+D*.40),FVector2D(Foot1,Y+D*.86)},11.,White); Coin(X,Y,D+8.,White); Coin(X,Y,D,Lemon); Key(Sign,X,Y-1.,D*.56);
    return Want>=0;
}
