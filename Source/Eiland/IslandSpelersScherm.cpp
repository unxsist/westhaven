// "Wie speelt er?": big cards with the face, the colour, the stars and the last ride of everybody who plays here, and a plus for somebody new. No word on it
// has to be read, and one press goes on. The same cards come out of the pause, and behind his father's door there is a list of them.
#include "IslandPaint.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"

using namespace island;
namespace sp=island::spelers;

namespace
{
constexpr int Faces=100, Colours=200, Rows=300, Names1=400, Paints=500;          // what a click on EAct::WieKaart is about: these are added to its number
constexpr double Hold=2.;                                                        // so long his father has to press before somebody goes away
FLinearColor Tinted(int Kleur,float Alpha=1.f) { return Ink(sp::Tint[FMath::Clamp(Kleur,0,sp::Tints-1)],Alpha); }
// How the cards lie on the desk: in one row, or in two when the desk is as high as half a screen.
struct FLay
{
    int Many=0, Across=1, Lines=1; double K=1., Broad=0., High=0., X=0., Y=0.;
    FLay(int N,double W,double H)
    {
        Many=FMath::Max(1,N);
        for(int L=1;L<=2;L++) {
            // Two lines fill everything between the heading and the row of buttons, with room for the one that comes forward.
            const int A=(Many+L-1)/L; const double K1=FMath::Min3(1.12,(W-70.)/(A*Wide+(A-1)*Gap+30.),L==1?(H-240.)/(Tall+34.):(H-76.-Head(H))/(2.*Tall+100.));
            if(L==1 || K1>K*1.15) { Lines=L; Across=A; K=K1; }
        }
        Broad=Wide*K; High=Tall*K; X=W*.5; Y=Lines==1?H*.5+22.:(H-76.+Head(H))*.5;
    }
    FVector2D At(int i) const
    {
        const int Line=i/Across, Here=Line==Lines-1?Many-Line*Across:Across;
        return FVector2D(X+(i%Across-(Here-1)*.5)*(Wide+Gap)*K,Y+(Line-(Lines-1)*.5)*(Tall+58.)*K);
    }
    static double Head(double H) { return H>900.?240.:104.; }        // under the heading
    static constexpr double Wide=272., Tall=392., Gap=32.;
};
}

// ---------------------------------------------------------------- keys, mouse and controller
void AIslandPilot::WieLees(APlayerController* PC,double Dt)
{
    using EPage=FWieScherm::EPage;
    FWieScherm& W=*Wie;
    const auto Key=[&](const FKey& K) { return PC->IsInputKeyDown(K); };
    const auto Press=[&](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
    const auto Raw=[&](const FKey& K) { return PC->PlayerInput?double(PC->PlayerInput->GetRawKeyValue(K)):0.; };
    const bool Click=Press(EKeys::LeftMouseButton);
    if(W.bFirst) {
        // There is no game yet that keeps the pointer and knows whether he holds a controller (ReadInput does that later on).
        static const FKey Pads[]={EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,
            EKeys::Gamepad_Special_Left,EKeys::Gamepad_Special_Right,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder};
        static const FKey Boards[]={EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::E,EKeys::Enter,EKeys::SpaceBar,EKeys::Escape,EKeys::BackSpace};
        const double MX=Raw(EKeys::MouseX),MY=Raw(EKeys::MouseY); MouseStir=MouseStir*FMath::Exp(-Dt*7.)+FMath::Abs(MX)+FMath::Abs(MY);
        for(const FKey& K:Boards) if(Press(K)) bPad=false;
        for(const FKey& K:Pads) if(Press(K)) bPad=true;
        if(Click || ((MX!=0. || MY!=0.) && MouseStir>25.)) bPad=false;
        if(FMath::Abs(Raw(EKeys::Gamepad_LeftX))>.4 || FMath::Abs(Raw(EKeys::Gamepad_LeftY))>.4) bPad=true;
        if(!bank::Keys()) bPad=true;
        Pointer.X=FMath::Clamp(Pointer.X+MX*.8,0.,Desk.X); Pointer.Y=FMath::Clamp(Pointer.Y-MY*.8,0.,Desk.Y);
        PointerAge=MX!=0. || MY!=0. || Click?0.:PointerAge+Dt; Target=FZone();
        for(const FZone& Each:Zones) if(Each.Area.IsInside(Pointer)) Target=Each;
    }
    const bool Points=Target.Act!=EAct::None && PointerAge<6. && !bPad, Moves=Points && PointerAge<=0.;
    const int On=Points && Target.Act==EAct::WieKaart?Target.Value:-1;
    const auto Hit=[&](EAct Act) { return Click && Points && Target.Act==Act; };
    // One step at a time, with the arrows, the four letters, the cross or the stick.
    int X=int(Press(EKeys::Right)||Press(EKeys::D)||Press(EKeys::Gamepad_DPad_Right))-int(Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::Gamepad_DPad_Left));
    int Y=int(Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::Gamepad_DPad_Down))-int(Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::Gamepad_DPad_Up));
    { const double Lx=Raw(EKeys::Gamepad_LeftX), Ly=Raw(EKeys::Gamepad_LeftY);
      if(FMath::Abs(Lx)<.31 && FMath::Abs(Ly)<.31) bMenuStick=false;
      else if(!bMenuStick && FMath::Max(FMath::Abs(Lx),FMath::Abs(Ly))>.62) { bMenuStick=true; if(FMath::Abs(Lx)>FMath::Abs(Ly)) X+=Lx>0.?1:-1; else Y+=Ly>0.?-1:1; } }
    const bool Yes=Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::Gamepad_Special_Right);
    const bool No=Press(EKeys::Escape)||Press(EKeys::BackSpace)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Right)||Hit(EAct::Back);
    const auto Turn=[&](EPage To) { W.Page=To; W.PageAge=0.; W.Hold=0.; ButtonAge=0.; Sounds.Click(ESound::whoosh,.3,1.4); };
    const auto Step=[&](int& Value,int By,int Many) { if(!By || Many<1) return; Value=((Value+By)%Many+Many)%Many; ButtonAge=0.; };
    // Who sits in the other half can have changed since the last picture.
    if(bank::On() && W.PageAge>.5 && (W.Told+=Dt)>.5) { W.Told=0.; wie::Taken(W); }
    if(W.PageAge<.12) return;                                         // the press that opened this page

    const int Many=int(W.Cards.size())+int(W.bRoom);
    switch(W.Page) {
    case EPage::Cards: {
        const FLay L(Many,Desk.X,Desk.Y);
        if(X) Step(W.At,X,Many);
        if(Y && L.Lines>1) { const int To=W.At+Y*L.Across; if(To>=0 && To<L.Many+(L.Across-1) && To/L.Across<L.Lines) { W.At=FMath::Min(To,Many-1); ButtonAge=0.; } }
        if(Moves && On>=0 && On<Many && On!=W.At) W.At=On;
        const bool Goes=Yes || (Click && On>=0 && On<Many);
        if(Hit(EAct::Sofa)) { if(bank::StartTogether()) FPlatformMisc::RequestExit(false); return; }
        if(No) { if(!W.bFirst) WieSluit(); return; }
        if(!Goes) return;
        if(Click && On>=0 && On<Many) W.At=On;
        if(W.At<int(W.Cards.size())) {
            if(W.Cards[size_t(W.At)].taken) { W.Nope=W.At; W.NopeAge=0.; Sounds.Click(ESound::pop,.5,.55); return; }
            WieKiest(W.Cards[size_t(W.At)].id); return;
        }
        // The first colour that nobody has yet.
        W.Kleur=0; for(int k=0;k<sp::Tints;k++) if(std::none_of(W.Cards.begin(),W.Cards.end(),[&](const sp::Card& C) { return C.kleur==k; })) { W.Kleur=k; break; }
        W.Kid=0; Turn(EPage::Kids); return;
    }
    case EPage::Kids: {
        const int Row=3;
        if(X) Step(W.Kid,X,sp::Children);
        if(Y) { const int To=W.Kid+Y*Row; if(To>=0 && To<sp::Children) { W.Kid=To; ButtonAge=0.; } }
        const int Over=On>=Faces && On<Faces+sp::Children?On-Faces:-1;
        if(Moves && Over>=0) W.Kid=Over;
        if(No) { if(!W.Cards.empty()) Turn(EPage::Cards); return; }
        if(Yes || (Click && Over>=0)) { if(Click && Over>=0) W.Kid=Over; Turn(EPage::Colours); }
        return;
    }
    case EPage::Colours: {
        if(X || Y) Step(W.Kleur,X?X:Y,sp::Tints);
        const int Over=On>=Colours && On<Colours+sp::Tints?On-Colours:-1;
        if(No) { Turn(EPage::Kids); return; }
        if(Click && Over>=0) { if(W.Kleur!=Over) { W.Kleur=Over; ButtonAge=0.; return; } }
        else if(!Yes && !Hit(EAct::WieDoe)) return;
        const int Id=wie::New(W.Kid,W.Kleur);
        if(Id==sp::Nobody) { wie::Fill(W); W.Page=EPage::Cards; W.PageAge=0.; Sounds.Click(ESound::pop,.5,.55); return; }
        wie::Fill(W); for(size_t i=0;i<W.Cards.size();i++) if(W.Cards[i].id==Id) W.At=int(i);
        WieKiest(Id); return;
    }
    case EPage::Lijst: {
        // His father's list: another name, another colour, or away for a while. Nothing is ever thrown away here.
        const int All=int(W.Cards.size());
        if(No) { WieSluit(); return; }
        if(W.bBin && (Hit(EAct::WieTerug) || Press(EKeys::T) || Press(EKeys::Gamepad_FaceButton_Top))) { const int Id=wie::Back(); wie::Fill(W); for(size_t i=0;i<W.Cards.size();i++) if(W.Cards[i].id==Id) W.At=int(i); ButtonAge=0.; return; }
        if(!All) return;
        W.At=FMath::Clamp(W.At,0,All-1);
        if(Y) { Step(W.At,Y,All); W.Hold=0.; }
        const int Value=On; int Name=X, Paint=int(Press(EKeys::F)||Press(EKeys::C)||Press(EKeys::Gamepad_FaceButton_Left));
        if(Click && Value>=Names1 && Value<Names1+2*All) { W.At=(Value-Names1)/2; Name=(Value-Names1)%2?1:-1; }
        if(Click && Value>=Paints && Value<Paints+All) { W.At=Value-Paints; Paint=1; }
        if(Click && Value>=Rows && Value<Rows+All) W.At=Value-Rows;
        sp::Card& C=W.Cards[size_t(W.At)]; const bool Own=C.id==wie::Id();
        if(Name || Paint) {
            int Is=-1; for(int i=0;i<sp::NameCount;i++) if(C.naam==sp::Names[i]) Is=i;
            std::string Naam=C.naam; int Kleur=C.kleur;
            if(Name) Naam=sp::Names[((FMath::Max(0,Is)+Name)%sp::NameCount+sp::NameCount)%sp::NameCount];
            if(Paint) Kleur=(Kleur+1)%sp::Tints;
            if(Own) { wie::Zelf()=Naam; wie::Kleur()=Kleur; C.naam=Naam; C.kleur=Kleur; SaveProgress(); SaveDone(); wie::Note(); }
            else if(wie::Away(C.id,FString(UTF8_TO_TCHAR(Naam.c_str())),Kleur)) { C.naam=Naam; C.kleur=Kleur; }
            else { W.Nope=W.At; W.NopeAge=0.; }
            ButtonAge=0.; return;
        }
        // Held for two seconds, with whatever he has in his hands; letting go in between undoes it.
        const bool Bin=Target.Act==EAct::WieWeg && Points;
        if(Click && Bin) W.At=Target.Value;
        const bool Down=(Key(EKeys::LeftMouseButton) && Bin && Target.Value==W.At) || Key(EKeys::Gamepad_FaceButton_Bottom) || Key(EKeys::Delete);
        if(!Down) W.bHeld=false;
        if(!Down || W.bHeld) { W.Hold=0.; return; }
        if(Own || C.taken) { W.Nope=W.At; W.NopeAge=0.; W.bHeld=true; return; }
        if((W.Hold+=Dt)<Hold) return;
        W.bHeld=true; W.Hold=0.; const int Was=W.At, Id=C.id;
        if(wie::Remove(Id)) { wie::Fill(W); W.At=FMath::Clamp(Was,0,FMath::Max(0,int(W.Cards.size())-1)); Sounds.Click(ESound::whoosh,.5,.8); } else { W.Nope=W.At; W.NopeAge=0.; }
        return;
    }
    default: return;
    }
}

// ---------------------------------------------------------------- the pictures
void FSketch::WieBord()
{
    using EPage=FWieScherm::EPage;
    FWieScherm& C=*Pawn->Wie;
    const bool Alone=C.bFirst || C.bAway;                    // no island behind it, or not any more
    if(Alone) {
        UTexture2D* Painted=Hud->Album(3); const FTexture* Skin=Painted?Painted->GetResource():nullptr;
        if(!Skin) Rect(Ink(0x1553c8),0.,0.,W,H);
        else {
            const double Fit=FMath::Max(W/Dash::Logo::PictureWide,H/Dash::Logo::PictureHigh), A=.5*W/(Dash::Logo::PictureWide*Fit), B=.5*H/(Dash::Logo::PictureHigh*Fit);
            FCanvasTileItem Item(FVector2D(0.,0.),Skin,FVector2D(W*S,H*S),FVector2D(.5-A,.5-B),FVector2D(.5+A,.5+B),FLinearColor::White); Item.BlendMode=SE_BLEND_Opaque; Canvas->DrawItem(Item);
        }
    }
    const double In=FMath::Clamp(C.PageAge/.22,0.,1.), Ease=1.-FMath::Square(1.-In);
    if(C.Page==EPage::Going) { WieWeg(); return; }
    Rect(Ink(0x0a2358,Alone?.34f:.66f),0.,0.,W,H);
    const TCHAR* Go=Pad?TEXT("A"):TEXT("Enter"); const TCHAR* Off=Pad?TEXT("B"):TEXT("Esc");
    // The title stands in the middle; the name of the game in the corner, where there is room for it.
    const auto Title=[&](const TCHAR* Words,double Y) { Shout(Words,X0,Y-24.*(1.-Ease),62.,Lemon,FMath::Min(700.,W-120.)); };
    if(C.bFirst && (W>1500. || H>900.)) Logo(W>1500.?170.:X0,W>1500.?92.:96.,W>1500.?270.:300.);
    // What the buttons do, in pictures with one word: a row in the middle of the bottom.
    struct FHint { const TCHAR* Cap; const TCHAR* Word; EAct Act; bool Arrows; };
    const auto Hints=[&](TArray<FHint> All) {
        const auto Wide=[&](const FHint& E) { return (E.Arrows?70.:KeyWide(E.Cap,34.))+12.+Length(E.Word,22.); };
        double Long=-46.; for(const FHint& E:All) Long+=Wide(E)+46.;
        const double K=FMath::Min(1.,(W-90.)/Long), Y=H-38.; double X=X0-Long*K*.5;       // in half a screen they move together a little
        Plate(X0,Y,Long*K+56.,52.,Ink(0x04102d,.62f),26.);
        for(const FHint& E:All) {
            const double A=Wide(E)*K, First=(E.Arrows?70.:KeyWide(E.Cap,34.))*K; if(E.Act!=EAct::None) Spot(E.Act,0,X+A*.5,Y,A+20.,50.);
            if(E.Arrows) {
                Nine(Dash::Body,X+35.*K,Y+1.5,74.*K,39.*K,11.*K,64.,Navy); Nine(Dash::Cap,X+35.*K,Y,70.*K,34.*K,9.5*K,46.,White);
                Stamp(Dash::Next,X+19.*K,Y-1.,22.*K,22.*K,Navy,180.); Stamp(Dash::Next,X+51.*K,Y-1.,22.*K,22.*K,Navy);
            } else Key(E.Cap,X+First*.5,Y,34.*K);
            Label(E.Word,X+First+12.*K,Y,22.*K,White,false,300.,-1); X+=A+46.*K;
        }
    };
    const auto Shake=[&](int i) { return C.Nope==i && C.NopeAge<.5?FMath::Sin(C.NopeAge*46.)*13.*(1.-C.NopeAge/.5):0.; };
    const auto Plus=[&](double X,double Y,double D,FLinearColor Tone) { Plate(X,Y+D*.05,D,D*.34,Faded(Navy,.6),D*.09); Plate(X,Y+D*.05,D*.34,D,Faded(Navy,.6),D*.09); Plate(X,Y,D,D*.34,Tone,D*.09); Plate(X,Y,D*.34,D,Tone,D*.09); };

    if(C.Page==EPage::Cards) {
        const int Many=int(C.Cards.size())+int(C.bRoom); const FLay L(Many,W,H);
        const FVector2D Top=L.At(0); Title(TEXT("WIE SPEELT ER?"),FMath::Max(H>900.?186.:58.,Top.Y-L.High*.5-H*.112));
        // Whoever is chosen lies on top.
        for(int Pass=0;Pass<2;Pass++) for(int i=0;i<Many;i++) {
            const bool Mine=i==C.At; if(Mine!=(Pass==1)) continue;
            const double Late=FMath::Clamp((C.PageAge-i*.05)/.25,0.,1.), Up=glass::Spring(glass::Id(710,i),Mine?1.:0.,300.,20.), K=L.K*(1.+.085*Up)*(.86+.14*Late);
            const FVector2D At=L.At(i)+FVector2D(Shake(i),(1.-Late)*60.-4.*Up+(Mine?2.*FMath::Sin(Now*2.6):0.));
            Spot(EAct::WieKaart,i,L.At(i).X,L.At(i).Y,L.Broad+10.,L.High+20.);
            if(i<int(C.Cards.size())) WieKaart(C.Cards[size_t(i)],At.X,At.Y,K,Up,Late,C.Cards[size_t(i)].id==wie::Id());
            else {
                const double A=FLay::Wide*K, B=FLay::Tall*K; const FLinearColor Line=Mine?Lemon:White;
                Plate(At.X,At.Y,A,B,Ink(0x0b2a66,float(.42+.2*Up)),30.*K); Dashes(At.X,At.Y,A,B,30.*K,6.*K,Faded(Line,Late));
                Plus(At.X,At.Y-26.*K,(94.+8.*Up*FMath::Sin(Now*4.))*K,Lemon); Label(TEXT("NIEUW"),At.X,At.Y+B*.5-54.*K,38.*K,White,true,A-30.);
            }
        }
        FString Program; const bool Two=C.bFirst && !bank::On() && bank::Starter(Program);
        if(Two) { const double X=W-104., Y=H-(W>1500.?70.:120.); const bool Over=Spot(EAct::Sofa,0,X,Y,170.,110.); const double K=Lift(EAct::Sofa,0,Over); if(Over) Plate(X,Y,172.*K,112.*K,White,30.); Card(X,Y,164.*K,104.*K,Glass,26.); Sofa(X,Y-4.,118.*K); }
        if(C.bFirst) Hints({{Go,TEXT("Spelen"),EAct::None,false},{TEXT(""),TEXT("Kiezen"),EAct::None,true}});
        else Hints({{Go,TEXT("Spelen"),EAct::None,false},{TEXT(""),TEXT("Kiezen"),EAct::None,true},{Off,TEXT("Terug"),EAct::Back,false}});
    }
    else if(C.Page==EPage::Kids) {
        Title(TEXT("WIE BEN JIJ?"),H>900.?206.:62.);
        const double D=FMath::Min3((W-160.)/3.5,(H-250.)/2.35,260.), Gx=D*1.3, Gy=D*1.13, Y0=H*.5+14.;
        for(int i=0;i<sp::Children;i++) {
            const double X=X0+(i%3-1)*Gx, Y=Y0+(i/3-.5)*Gy, Up=glass::Spring(glass::Id(711,i),i==C.Kid?1.:0.,300.,20.), Late=FMath::Clamp((C.PageAge-i*.04)/.22,0.,1.), K=(.9+.1*Late)*(1.+.09*Up);
            Spot(EAct::WieKaart,Faces+i,X,Y,D*1.1,D*1.08);
            if(Up>.05) { Disc(X,Y,D*.94*K+22.*Up,Faded(Lemon,Late)); Stamp(Dash::Glow,X,Y,D*1.9,D*1.9,Ink(0xffe98a,float(.35*Up))); }
            Kop(sp::Child(i),X,Y+(i==C.Kid?2.*FMath::Sin(Now*2.6):0.),D*.90*K,White,Late);
        }
        if(C.Cards.empty()) Hints({{Go,TEXT("Kiezen"),EAct::None,false}}); else Hints({{Go,TEXT("Kiezen"),EAct::None,false},{Off,TEXT("Terug"),EAct::Back,false}});
    }
    else if(C.Page==EPage::Colours) {
        // His card as it is going to be, and six pots of paint.
        Title(TEXT("WELKE KLEUR?"),H>900.?206.:62.);
        const double K=FMath::Min((H-330.)/FLay::Tall,1.05), Y=H*.5-46.; sp::Card New; New.kleur=C.Kleur; New.look=sp::Child(C.Kid);
        WieKaart(New,X0,Y,K*(1.+.04*FMath::Max(0.,1.-Pawn->ButtonAge*5.)),.6,Ease,false);
        const double D=FMath::Min(92.,(W-120.)/8.), Low=Y+FLay::Tall*K*.5+70.;
        for(int i=0;i<sp::Tints;i++) {
            const double X=X0+(i-(sp::Tints-1)*.5)*D*1.34, Up=glass::Spring(glass::Id(712,i),i==C.Kleur?1.:0.,320.,20.); Spot(EAct::WieKaart,Colours+i,X,Low,D*1.24,D*1.24);
            Coin(X,Low,D*(1.+.2*Up)+9.,Mixed(White,Lemon,Up)); Coin(X,Low,D*(1.+.2*Up),Tinted(i)); if(Up>.5) Stamp(Dash::Tick,X,Low,D*.7*Up,D*.7*Up,White);
        }
        { const double X=X0+FLay::Wide*K*.5+120.; const bool Over=Spot(EAct::WieDoe,0,X,Y,130.,130.); const double Pulse=FMath::Max(0.,FMath::Sin(Now*4.4)), G=(104.+8.*Pulse)*Lift(EAct::WieDoe,0,Over); Coin(X,Y,G+10.,White); Coin(X,Y,G,Grass); Stamp(Dash::Next,X+3.,Y,G*.62,G*.62,White); }
        Hints({{Go,TEXT("Spelen"),EAct::None,false},{TEXT(""),TEXT("Kiezen"),EAct::None,true},{Off,TEXT("Terug"),EAct::Back,false}});
    }
    else if(C.Page==EPage::Lijst) WieLijst(Ease);
    if(C.Page==EPage::Lijst) {
        TArray<FHint> All={{Pad?TEXT("X"):TEXT("F"),TEXT("Kleur"),EAct::None,false},{TEXT(""),TEXT("Naam"),EAct::None,true}};
        const sp::Card* On=C.At<int(C.Cards.size())?&C.Cards[size_t(C.At)]:nullptr; if(On && On->id!=wie::Id() && !On->taken) All.Add({Go,TEXT("Vasthouden: weg"),EAct::None,false});
        if(C.bBin) All.Add({Pad?TEXT("Y"):TEXT("T"),TEXT("Haal terug"),EAct::WieTerug,false});
        All.Add({Off,TEXT("Terug"),EAct::Back,false}); Hints(All);
    }
    Finger();
}

// One card. Up: how far it has come forward; bMine: this one plays now.
void FSketch::WieKaart(const sp::Card& C,double X,double Y,double K,double Up,double Alpha,bool bMine) const
{
    const double A=FLay::Wide*K, B=FLay::Tall*K, R=30.*K; const bool Off=C.taken;
    const FLinearColor Tone=Off?Ink(0x5b6478):Tinted(C.kleur), Edge=Mixed(White,Lemon,Up);
    Soft(X,Y+4.*K,A+12.*K,B+12.*K,R,Alpha);
    if(Up>.02) { Plate(X,Y,A+30.*K*Up,B+30.*K*Up,Faded(Lemon,.42*Up*Alpha),R+13.*K); }
    Plate(X,Y,A+12.*K,B+12.*K,Faded(Edge,Alpha),R+5.*K); Plate(X,Y,A,B,Faded(Tone,Alpha),R);
    // Darker towards the foot, and light along the top: painted metal, like the garage.
    for(int i=0;i<2;i++) { const double High=B*(i?.30:.55); Nine(Dash::Body,X,Y+B*.5-High*.5,A,High,R,64.,Faded(Ink(0x04102d,i?.16f:.12f),Alpha)); }
    Shine(X,Y,A,B,R,.75*Alpha);
    const double D=184.*K, Fy=Y-B*.5+D*.5+22.*K;
    Kop(C.look,X,Fy,D,White,Off?.55*Alpha:Alpha);
    if(C.breed>=0 && !Off) Dog(C.breed,X+D*.46,Fy+D*.38,58.*K);
    const FString Name=wie::Naam(C).ToUpper(); Shout(Name,X,Fy+D*.5+34.*K,33.*K,Faded(White,Alpha),A-26.*K);
    // What he has: his stars, and the cups of the races.
    const double Ly=Fy+D*.5+78.*K, Icon=38.*K, Tall=27.*K; const FString Stars=FString::FromInt(C.stars), Cups=FString::FromInt(C.cups);
    double Long=Icon+6.*K+Measure(Stars,Tall); if(C.cups) Long+=18.*K+Icon+6.*K+Measure(Cups,Tall);
    double Lx=X-Long*.5;
    Mark(Dash::Play::Star,Lx+Icon*.5,Ly,Icon,Icon,0.,FLinearColor(1.f,1.f,1.f,float(Alpha))); Label(Stars,Lx+Icon+6.*K,Ly,Tall,Faded(White,Alpha),false,200.,-1); Lx+=Icon+6.*K+Measure(Stars,Tall)+18.*K;
    if(C.cups) { Mark(Dash::Play::Trophy,Lx+Icon*.5,Ly,Icon,Icon,0.,FLinearColor(1.f,1.f,1.f,float(Alpha))); Label(Cups,Lx+Icon+6.*K,Ly,Tall,Faded(White,Alpha),false,200.,-1); }
    // The ride he chose last hangs over the edge at the bottom.
    const int Model=C.ride.empty()?-1:FindModel(C.ride.c_str());
    if(Model>=0 && !Off) Ride(Model,X,Y+B*.5-14.*K,212.*K,118.*K,Up>.5?FMath::Sin(Now*3.)*1.2:0.,FLinearColor(1.f,1.f,1.f,float(Alpha)));
    if(Off) { Gamepad(X,Y+B*.5-52.*K,96.*K,.9*Alpha); }                  // he plays in the other half
    if(bMine) { Coin(X-A*.5+16.*K,Y-B*.5+16.*K,58.*K,White,Alpha); Coin(X-A*.5+16.*K,Y-B*.5+16.*K,50.*K,Grass,Alpha); Stamp(Dash::Next,X-A*.5+18.*K,Y-B*.5+16.*K,31.*K,31.*K,Faded(White,Alpha)); }
}

// The dashed edge of a place that is still free.
void FSketch::Dashes(double X,double Y,double A,double B,double R,double Wide,FLinearColor Color) const
{
    TArray<FVector2D> Edge; const FVector2D Mid[]={{X+A*.5-R,Y-B*.5+R},{X+A*.5-R,Y+B*.5-R},{X-A*.5+R,Y+B*.5-R},{X-A*.5+R,Y-B*.5+R}};
    for(int c=0;c<4;c++) for(int i=0;i<=8;i++) { const double T=(-90.+c*90.+i*11.25)*PI/180.; Edge.Add(Mid[c]+FVector2D(FMath::Cos(T),FMath::Sin(T))*R); }
    Edge.Add(FVector2D(Edge[0]));
    double All=0.; for(int i=0;i+1<Edge.Num();i++) All+=(Edge[i+1]-Edge[i]).Size();
    const int N=FMath::Max(8,FMath::RoundToInt(All/(Wide*4.4))); const double Part=All/N, On=Part*.60; double Gone=0.; TArray<FVector2D> Now1;
    for(int i=0;i+1<Edge.Num();i++) {
        const double Long=(Edge[i+1]-Edge[i]).Size(); if(Long<.01) continue; double T=0.;
        while(T<Long-1.e-6) {
            const double In=FMath::Fmod(Gone+T,Part), Next=In<On?On-In:Part-In, To=FMath::Min(Long,T+FMath::Max(Next,1.e-3));
            if(In<On-1.e-6) { if(!Now1.Num()) Now1.Add(FMath::Lerp(Edge[i],Edge[i+1],T/Long)); Now1.Add(FMath::Lerp(Edge[i],Edge[i+1],To/Long)); if(In+To-T>=On-1.e-6) { Stroke(Now1,Wide,Color); Now1.Reset(); } }
            T=To;
        }
        Gone+=Long;
    }
    if(Now1.Num()>1) Stroke(Now1,Wide,Color);
}

// He has chosen. His card comes to the middle; and while another game is on its way his face waits above the road of the painting.
void FSketch::WieWeg()
{
    FWieScherm& C=*Pawn->Wie; const sp::Card* His=nullptr; int At=0; for(size_t i=0;i<C.Cards.size();i++) if(C.Cards[i].id==C.Going) { His=&C.Cards[i]; At=int(i); }
    const double T=FMath::Clamp(C.GoingAge/.45,0.,1.), E=T*T*(3.-2.*T);
    if(!C.bAway) {
        Rect(Ink(0x0a2358,C.bFirst?.34f:.66f),0.,0.,W,H); if(!His) return;
        const FLay L(int(C.Cards.size())+int(C.bRoom),W,H); const FVector2D P=FMath::Lerp(L.At(At),FVector2D(X0,H*.5),E); WieKaart(*His,P.X,P.Y,FMath::Lerp(L.K*1.085,FMath::Min(1.25,(H-150.)/FLay::Tall),E),1.,1.,false);
        return;
    }
    Weg(1.,0.); if(His) WieGezicht(*His);
}
void FSketch::WieGezicht(const sp::Card& C) const
{
    const double D=FMath::Min(210.,H*.29), Y=H-62.-D*.5-74.; Coin(X0,Y,D+26.,White); Disc(X0,Y,D+14.,Tinted(C.kleur)); Kop(C.look,X0,Y,D,White,1.);
}

// His father's list.
void FSketch::WieLijst(double Ease) const
{
    const FWieScherm& C=*Pawn->Wie; const int Many=int(C.Cards.size()); const double Wide=FMath::Min(920.,W-80.), Line=FMath::Min(84.,(H-220.)/FMath::Max(1,Many)), Y0=H*.5+16.-(Many-1)*Line*.5, Left=X0-Wide*.5;
    Shout(TEXT("SPELERS"),X0,Y0-Line*.5-46.-20.*(1.-Ease),52.,Lemon,600.);
    for(int i=0;i<Many;i++) {
        const sp::Card& One=C.Cards[size_t(i)]; const bool Mine=i==C.At, Own=One.id==wie::Id(); const double Y=Y0+i*Line, High=Line-12.;
        const double X=X0+(C.Nope==i && C.NopeAge<.5?FMath::Sin(C.NopeAge*46.)*10.*(1.-C.NopeAge/.5):0.), L=Left+(X-X0);
        Spot(EAct::WieKaart,Rows+i,X,Y,Wide,High);
        if(Mine) Plate(X,Y,Wide+10.,High+10.,Lemon,High*.5+5.);
        Card(X,Y,Wide,High,Tinted(One.kleur),High*.5); Plate(X,Y,Wide,High,Ink(0x04102d,.18f),High*.5);
        Kop(One.look,L+High*.5+4.,Y,High*.96,White,1.);
        // The name between two arrows, the colour, the stars, and the bin on the right.
        const double Nx=L+High+206., Size=FMath::Min(44.,High*.62);
        for(int Side=0;Side<2;Side++) { const double Ax=Nx+(Side?168.:-168.); const bool Over=Spot(EAct::WieKaart,Names1+i*2+Side,Ax,Y,50.,High); Coin(Ax,Y,Size*(Over?1.12:1.),White); Stamp(Dash::Next,Ax,Y,Size*.62,Size*.62,Navy,Side?0.:180.); }
        Label(wie::Naam(One),Nx,Y,27.,White,false,270.);
        { const double Px=Nx+232.; const bool Over=Spot(EAct::WieKaart,Paints+i,Px,Y,56.,High); Coin(Px,Y,Size*(Over?1.16:1.04)+6.,White); Coin(Px,Y,Size*(Over?1.16:1.04),Tinted(One.kleur)); }
        Mark(Dash::Play::Star,Nx+306.,Y,Size*.9,Size*.9); Label(FString::FromInt(One.stars),Nx+334.,Y,25.,White,false,90.,-1);
        const double Bx=L+Wide-High*.5-6.;
        if(Own || One.taken) { Coin(Bx,Y,Size*1.1,Grass); Stamp(Dash::Next,Bx+1.,Y,Size*.66,Size*.66,White); continue; }       // he plays now
        const bool Over=Spot(EAct::WieWeg,i,Bx,Y,High+8.,High); const double Part=Mine?C.Hold/Hold:0.; Coin(Bx,Y,Size*1.22,Over || Part>0.?Coral:Ink(0x24407a)); Stamp(Dash::Cross,Bx,Y,Size*.7,Size*.7,White);
        if(Part>0.) Arc(Dash::Ring,Bx,Y,Size*1.75,-90.,-90.+360.*FMath::Min(1.,Part),Lemon,Lemon);
    }
}
