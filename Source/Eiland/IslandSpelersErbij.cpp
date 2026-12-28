// "I want to join!" One of them plays by himself, his brother takes the other controller and presses a button: a row of faces comes down at the top of the picture,
// and the game goes on under it. He goes to his own face and presses once more. Then the game keeps what it has, and "Samen spelen" opens the two halves with
// both of them in it already: nobody chooses again. The same row stands on the screen with the sofa, for whoever goes there out of the pause.
// Who holds what follows from the hands (IslandSamenErbij.h). The first face is the one who plays: he who took another controller himself presses there.
#include "IslandPaint.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "IslandSamenErbij.h"
#include "HAL/PlatformMisc.h"

using namespace island;
namespace sp=island::spelers;

namespace
{
constexpr double Vooruit=.75;                           // so long the two of them stand there before it goes
FLinearColor Verf(int Kleur,float Alpha=1.f) { return Ink(sp::Tint[FMath::Clamp(Kleur,0,sp::Tints-1)],Alpha); }
TSharedPtr<FErbijScherm> Rij(bool bHand)
{
    auto R=MakeShared<FErbijScherm>(); FWieScherm All; wie::Fill(All); R->bHand=bHand;
    sp::Card Mine; Mine.id=wie::Id(); wie::Mijn(Mine); R->Cards.push_back(Mine);
    for(const sp::Card& C:All.Cards) if(C.id!=Mine.id && !C.taken) R->Cards.push_back(C);
    // His father has a place on the right as well, also before he ever played.
    if(Mine.id!=sp::Papa && std::none_of(R->Cards.begin(),R->Cards.end(),[](const sp::Card& C) { return C.id==sp::Papa; })) { sp::Card C=sp::CardOf("",sp::Papa); C.look.grown=1; R->Cards.push_back(C); }
    R->bRoom=All.bRoom; R->At=1; int64 Last=-1;           // whoever of the others played last
    for(size_t i=1;i<R->Cards.size();i++) if(R->Cards[i].id!=sp::Papa && R->Cards[i].when>Last) { Last=R->Cards[i].when; R->At=int(i); }
    return R;
}
}

bank::FErbijHand* wie::ProefHand=nullptr;
// Once a picture, whatever is on the screen.
void AIslandPilot::ErbijTik(double Dt)
{
    FString Program; const bool bMag=!bank::On() && !bWie && !bTitle && !bFilm && !bWaking && Intro.Stage>=5 && LaunchCam<0. && !Dusk() && (bank::Starter(Program) || FParse::Param(FCommandLine::Get(),TEXT("IslandErbij")));
    bank::ErbijMag(bMag);
    bank::FErbijHand Hand; const bool bHand=wie::ProefHand?(Hand=*wie::ProefHand,wie::ProefHand->Press=0,true):bMag && bank::Erbij(Hand);
    if(!Erbij && bHand) { Erbij=Rij(true); Sounds.Click(ESound::whoosh,.45,1.3); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_ERBIJ somebody takes another controller: %d faces"),int(Erbij->Cards.size())); }
    if(!Erbij) return;
    FErbijScherm& R=*Erbij; R.Age+=Dt;
    if(R.Going!=sp::Nobody || R.bNieuw) { R.GoingAge+=Dt; if(R.GoingAge>Vooruit && !R.bWeg) { R.bWeg=true; ErbijVertrek(); } return; }
    if(!R.bHand) { if(!bSamen) Erbij.Reset(); return; }       // the screen with the sofa reads the keys itself (BrowseSamen)
    if(!bHand) { Erbij.Reset(); return; }
    using island::samen::Greep; int Step=int((Hand.Press&Greep::Right)!=0)-int((Hand.Press&Greep::Left)!=0);
    if(FMath::Abs(Hand.X)<.31) R.bStick=false; else if(!R.bStick && FMath::Abs(Hand.X)>.62) { R.bStick=true; Step+=Hand.X>0.?1:-1; }
    R.bSony=Hand.bSony; ErbijKies(Step,R.Age>.3 && (Hand.Press&Greep::A)!=0,(Hand.Press&Greep::B)!=0);
}

void AIslandPilot::ErbijRoep() { Erbij=Rij(false); }

// One step along the row, or the press.
void AIslandPilot::ErbijKies(int Step,bool bYes,bool bNo)
{
    if(!Erbij) return;
    FErbijScherm& R=*Erbij; const int Many=int(R.Cards.size())+int(R.bRoom), From=R.bHand?0:1;      // out of the pause nobody asks whether it is he
    if(R.Going!=sp::Nobody || R.bNieuw) return;
    if(Step && Many>From) { R.At=From+((R.At-From+Step)%(Many-From)+Many-From)%(Many-From); R.Moved=R.Age; Sounds.Click(ESound::pop,.3,1.4); }
    if(bNo) { if(R.bHand) bank::ErbijDicht(); Erbij.Reset(); Sounds.Click(ESound::pop,.35,.8); return; }
    if(!bYes) return;
    if(R.At==0) { bank::ErbijDicht(true); Erbij.Reset(); Sounds.Click(ESound::pop,.45,1.1); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_ERBIJ it is the same child")); return; }
    R.Handen=R.bHand?bank::Handen():FString(); R.GoingAge=0.;
    if(R.At<int(R.Cards.size())) R.Going=R.Cards[size_t(R.At)].id; else R.bNieuw=true;
    Sounds.Click(ESound::magic_sparkle,.7);
}

// This game writes down what he has and makes room; the starter waits for that, and opens two beside each other.
void AIslandPilot::ErbijVertrek()
{
    FErbijScherm& R=*Erbij; const FString Hands=R.Handen.IsEmpty()?FString():TEXT(" -Handen=")+R.Handen;
    const FString Left=FString::Printf(TEXT("-Speler=%d"),wie::Id())+Hands, Right=(R.bNieuw?FString(TEXT("-SpelerNieuw")):FString::Printf(TEXT("-Speler=%d"),R.Going))+Hands;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_ERBIJ together: left %s, right %s"),*Left,*Right);
    if(wie::Verzin() || FParse::Param(FCommandLine::Get(),TEXT("IslandErbij"))) return;                                 // a photograph: nobody goes anywhere
    if(!bank::StartTogether(Left,Right)) { bank::ErbijDicht(); Erbij.Reset(); return; }
    Lore.SaveAge=Making.SaveAge=9.; SaveProgress(); SaveDone(); Globe.Veil.Fall(60.,60.); FPlatformMisc::RequestExit(false);
}

// The faces: he who plays, a plus, and everybody who may come. K: how large.
void FSketch::ErbijRij(const FErbijScherm& R,double X,double Y,double K) const
{
    const int Many=int(R.Cards.size())+int(R.bRoom); const double D=104.*K, Gap=126.*K, Wide=Many*Gap+56.*K, First=X-Wide*.5+Gap*.5;
    for(int Pass=0;Pass<2;Pass++) for(int i=0;i<Many;i++) {
        const bool Mine=i==R.At; if(Mine!=(Pass==1)) continue;
        const double Up=glass::Spring(glass::Id(716,i),Mine?1.:0.,300.,20.), Late=FMath::Clamp((R.Age-.08-i*.04)/.2,0.,1.), Px=First+i*Gap+(i?56.*K:0.), Py=Y+(1.-Late)*30.*K-5.*Up*K+(Mine?2.*FMath::Sin(Now*2.6):0.), E=D*(.9+.1*Late)*(1.+.12*Up);
        if(i || R.bHand) Spot(EAct::ErbijKies,i,Px,Py,Gap,D*1.25);
        Coin(Px,Py,E+12.*K,Mixed(White,Lemon,Up),Late);
        if(i<int(R.Cards.size())) { const sp::Card& C=R.Cards[size_t(i)]; Disc(Px,Py,E,Faded(Verf(C.kleur),Late)); Kop(C.look,Px,Py,E*.93,White,Late); }
        else { Disc(Px,Py,E,Faded(Ink(0x123a86),Late)); for(int t=0;t<2;t++) Plate(Px,Py,E*(t?.17:.52),E*(t?.52:.17),Faded(Lemon,Late),E*.07); }
        // Under the one he stands on: the button to press.
        if(Up<.3) continue;
        const double By=Y+D*.5+27.*K, B=40.*K*Up;
        if(!R.bHand) { Key(Pad?TEXT("A"):TEXT("Enter"),Px,By,B*.95); continue; }
        // The button of HIS controller: that can be another sort than the one that plays.
        Disc(Px,By+B*.07,B*1.14,Navy); Disc(Px,By,B,Ink(0x2a3558)); if(R.bSony) Stamp(Dash::Cross,Px,By,B*.54,B*.54,Ink(0x8fbcff)); else Label(TEXT("A"),Px,By,B*.62,Ink(0x7be07f),true);
    }
    // Between him and them: together.
    const double Px=First+Gap*.5+28.*K; if(R.bGift) Mark(Dash::Play::Gift,Px,Y+2.*FMath::Sin(Now*3.),50.*K,50.*K,-8.); else for(int t=0;t<2;t++) Plate(Px,Y,K*(t?9.:32.),K*(t?32.:9.),White,4.*K);
}
void FSketch::Erbij()
{
    if(!Pawn->Erbij) return;
    const FErbijScherm& R=*Pawn->Erbij;
    if(R.Going!=sp::Nobody || R.bNieuw) {
        // The two of them, and off they go.
        const double T=FMath::Clamp(R.GoingAge/.35,0.,1.), E=T*T*(3.-2.*T), D=FMath::Min(300.,W*.3), Step=D*(.95-.38*E);
        Rect(Ink(0x0a2358,float(.72*E)),0.,0.,W,H); Stamp(Dash::Glow,X0,H*.5,D*4.4,D*3.4,Ink(0xffe98a,float(.45*E)));
        for(int i=0;i<2;i++) {
            const double X=X0+(i?1.:-1.)*Step, Y=H*.5-8.*FMath::Abs(FMath::Sin(R.GoingAge*7.+i));
            Coin(X,Y,D+20.,White,E); if(i && R.bNieuw) { Disc(X,Y,D,Faded(Ink(0x123a86),E)); for(int t=0;t<2;t++) Plate(X,Y,D*(t?.17:.52),D*(t?.52:.17),Faded(Lemon,E),D*.07); }
            else { const sp::Card& C=R.Cards[i?size_t(R.At):0]; Disc(X,Y,D,Faded(Verf(C.kleur),E)); Kop(C.look,X,Y,D*.93,White,E); }
        }
        return;
    }
    if(!R.bHand) return;                                         // that one stands on the screen with the sofa
    const double In=FMath::Clamp(R.Age/.28,0.,1.), Ease=1.-FMath::Square(1.-In), K=FMath::Clamp(H/900.,.85,1.25)*FMath::Min(1.,(W-60.)/((R.Cards.size()+1.)*126.+90.)), Wide=((R.Cards.size()+(R.bRoom?1.:0.))*126.+56.+44.)*K, Y=24.+104.*K-190.*(1.-Ease);
    Soft(X0,Y+8.*K,Wide,196.*K,54.*K,Ease); Plate(X0,Y+8.*K,Wide+10.,196.*K+10.,White,58.*K); Plate(X0,Y+8.*K,Wide,196.*K,Ink(0x1f93b8),54.*K);
    ErbijRij(R,X0,Y-6.*K,K);
}
