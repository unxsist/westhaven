// Where he chooses his suit: a row of five pictures under Kleren on the wheel (his own clothes, the three suits, the dressing room), the three pictures in the dressing room itself,
// and the line in his save. What he wears is IslandHeldKleed.cpp, what it does is IslandHeld.h.
#include "IslandPaint.h"
#include "IslandHeldKern.h"
#include "Engine/Texture2D.h"

using namespace island;

namespace
{
enum EKept : uint32 { KKast=990 };
const TCHAR* const Woorden[5]={TEXT("Gewoon"),TEXT("Spinner"),TEXT("Nachtuil"),TEXT("IJzerpak"),TEXT("Kleedkamer")};
}

// His own things, and the three suits that everybody has from the first day.
bool AIslandPilot::HeldOwns(int Sort,int Index) const { return Sort<0 || (Sort==Prize::Outfit && Index>8) || Saga.Owns(Prize::Sort(Sort),Index); }

void AIslandPilot::HeldTrek(int Which)
{
    Which=FMath::Clamp(Which,0,held::Pakken); if(Which) { HeldKeus.Laatst=Which; HeldKeus.bSnel=true; }
    if(Which==int(Game.heldpak.pak)) return;
    Game.toybox.open=Game.pencil.open=false; Game.heldpak.Trek(Game,held::Pak(Which)); ButtonAge=0.; SaveProgress();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_HELD suit %d"),Which);
}

// For the photo list and the tests: in that suit, in those colours, so long after he took it.
void AIslandPilot::HeldProef(int Which,int Set,double Aan)
{
    Which=FMath::Clamp(Which,0,held::Pakken); Game.heldpak.Trek(Game,held::Pak(Which)); if(!Which) return;
    HeldKeus.Kleur[Which-1]=FMath::Clamp(Set,0,HeldKleuren-1); auto* K=Game.heldpak.operator->(); K->aan=Aan; K->events=0;
}

// The row by itself: at the cupboard in his dressing room.
void AIslandPilot::KastOpen()
{
    if(InMenu() || Wiel.Busy()) return; const int Nu=int(Game.heldpak.pak); Wiel.bSky=Wiel.bKast=true; Wiel.SkyAge=0.; Wiel.Late=0.; Wiel.Went=0.; Focus={EAct::Lucht,Nu?20:20+HeldKeus.Laatst}; ButtonAge=0.; Wiel.bKeys=ByKeys(); Fingers.Hush=true; Sounds.Play(ESound::kleren,.4);
}

void AIslandPilot::KastPick(int Which)
{
    if(Which<20 || Which>24) return;
    ButtonAge=0.; glass::Tap(glass::Id(64u+uint32(EAct::Lucht),Which)); WielShut(); Fingers.Hush=true; Sounds.Click(ESound::ding,.42,Which==20?.94:1.12+.06*(Which-20));
    if(Which==24) { HeldKeus.bSnel=false; OpenWardrobe(false); return; }
    // The one he wears already: off with it, just as his own clothes do.
    HeldTrek(Which-20==int(Game.heldpak.pak)?0:Which-20); Wiel.Last.Chose(wiel::Kleren);
}

FString AIslandPilot::HeldTell() const
{
    const auto& K=HeldKeus; const int Now=int(Game.heldpak.pak); if(!Now && !K.bSnel && !K.Kleur[0] && !K.Kleur[1] && !K.Kleur[2]) return FString();
    return FString::Printf(TEXT("held=%d,%d,%d,%d,%d,%d\n"),Now,K.Kleur[0],K.Kleur[1],K.Kleur[2],K.Laatst,int(K.bSnel));
}
void AIslandPilot::HeldRead(const FString& Text)
{
    TArray<FString> Part; Text.ParseIntoArray(Part,TEXT(",")); if(Part.Num()<6) return;
    for(int i=0;i<3;i++) HeldKeus.Kleur[i]=FMath::Clamp(FCString::Atoi(*Part[i+1]),0,HeldKleuren-1);
    HeldKeus.Laatst=FMath::Clamp(FCString::Atoi(*Part[4]),1,held::Pakken); HeldKeus.bSnel=FCString::Atoi(*Part[5])!=0;
    // He had it on when he stopped: he has it on, without the show.
    if(const int Now=FMath::Clamp(FCString::Atoi(*Part[0]),0,held::Pakken)) { Game.heldpak.Trek(Game,held::Pak(Now)); auto* K=Game.heldpak.operator->(); K->aan=9.; K->events=0; }
}

// Pictures of his own face in each suit (Tools/hero/pakfoto.py).
UTexture2D* AIslandPilot::HeldFoto(int Which)
{
    if(!HeldFotos.Num()) for(int i=1;i<4;i++) { const FString Name=FString::Printf(TEXT("T_HeldGezicht%d"),i); HeldFotos.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Island/Held/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn|LOAD_Quiet)); }
    return HeldFotos.IsValidIndex(Which-1)?HeldFotos[Which-1].Get():nullptr;
}
void FSketch::HeldPlaat(int Which,double X,double Y,double D,double Turn) const
{
    if(auto* Foto=Pawn->HeldFoto(Which)) { Hud->DrawTexture(Foto,(X-D*.5)*S,(Y-D*.5)*S,D*S,D*S,0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Translucent,1.f,false,float(Turn),FVector2D(.5,.5)); return; }
    Disc(X,Y,D*.62,AIslandPilot::HeldVerf(Which,Pawn->HeldKeus.Kleur[Which-1],0)); Disc(X,Y,D*.34,AIslandPilot::HeldVerf(Which,Pawn->HeldKeus.Kleur[Which-1],1));
}

void FSketch::Kast()
{
    auto& W=Pawn->Wiel; const int Now1=int(Pawn->Game.heldpak.pak);
    static const uint32 Tone[5]={0x3f9bff,0x1fa6c8,0x4a3a78,0xe8901c,0x2fae5b};
    const double Up=glass::Slide(glass::Id(KKast),1.,14.,0.); if(W.SkyAge<.02) glass::Slide(glass::Id(KKast),0.,1.e6,0.);
    const bool bTall=H>900.; const double Gap=FMath::Min(bTall?232.:196.,(this->W-70.)/5.), D=Gap*.76, High=D+(bTall?92.:76.), Y=H-High*.5-16.+(1.-Up)*(High+40.);
    Card(X0,Y,Gap*5.+34.,High,Ink(0x102a66,.80f),40.);
    for(int i=0;i<5;i++) {
        const double X=X0+(i-2)*Gap, Yi=Y-(bTall?17.:14.); const bool Over=Spot(EAct::Lucht,20+i,X,Yi+10.,Gap-6.,High-14.), On=i<4 && i==Now1; const double K=Lift(EAct::Lucht,20+i,Over,.10)*(On?1.05:1.), Dd=D*K, Leeft=On || Over?4.*FMath::Sin(Now*4.+i):0.;
        if(On) Stamp(Dash::Glow,X,Yi,Dd*1.7,Dd*1.7,Ink(0xffe15a,.55f));
        Coin(X,Yi,Dd+(Over?14.:10.),On || Over?Lemon:White); Coin(X,Yi,Dd,Ink(Tone[i]));
        if(i>0 && i<4) HeldPlaat(i,X,Yi,Dd*.96,Leeft); else Mark(i?Dash::Play::Shirt:Dash::Play::Head[FMath::Clamp(Pawn->Saga.look.head,0,8)],X,Yi-Dd*.01,Dd*.80,Dd*.80,Leeft);
        Label(Woorden[i],X,Yi+D*.5+(bTall?28.:22.),bTall?25.:21.,On?Lemon:White,true,Gap-10.);
    }
    const double Cx=X0+Gap*2.5+8., Cy=Y-High*.5+2.; Key(Pad?TEXT("B"):TEXT("Esc"),Cx,Cy,34.);
    Finger();
}
