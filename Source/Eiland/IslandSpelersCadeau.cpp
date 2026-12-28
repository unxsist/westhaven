// A present for his brother. In the garage stands a parcel beside the paint: he chooses a ride and a colour, presses the parcel, and then the face it is for.
// The other one sees it come down under a parachute in front of him, with the face of who gave it above it: at once when they play side by side, else the next
// time he plays. He walks into it, and the ride is there, in that colour; from then on it stands like that in his own garage. And his brother sees his hand wave.
// Nothing of it is counted, nothing goes away: whoever gives something keeps his own. The letter box is in IslandSpelersPost.h, the parcel falls in IslandKerst.h.
#include "IslandPaint.h"
#include "IslandSpelersSpel.h"
#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include <algorithm>

using namespace island;
namespace sp=island::spelers;

namespace
{
FLinearColor Verf(int Kleur,float Alpha=1.f) { return Ink(sp::Tint[FMath::Clamp(Kleur,0,sp::Tints-1)],Alpha); }
int Welke(const std::string& Rit) { for(int i=1;i<ModelCount();i++) if(Rit==ModelAt(i).id) return i; return 0; }
TFuture<wie::FPost> Bode; TFuture<void> Groet;
}
void wie::PostDicht() { if(Bode.IsValid()) { Bode.Wait(); Bode=TFuture<wie::FPost>(); } if(Groet.IsValid()) { Groet.Wait(); Groet=TFuture<void>(); } }

void AIslandPilot::CadeauLees(const FString& Line)
{
    if(!Cadeau) Cadeau=MakeShared<FCadeau>();
    Cadeau->Had=sp::PakjesUnpack(TCHAR_TO_UTF8(*Line)); wie::Gelezen(Cadeau->Had);        // read back out of his own save: those notes have done their work
}
FString AIslandPilot::CadeauText() const { return Cadeau?FString(UTF8_TO_TCHAR(sp::PakjesPack(Cadeau->Had).c_str())):FString(); }
int AIslandPilot::CadeauVerf(int Model) const
{
    if(Cadeau) for(const sp::Pakje& P:Cadeau->Had) if(P.rit==ModelAt(Model).id) return P.verf;
    return -1;
}

// Once a picture, whatever is on the screen.
void AIslandPilot::CadeauTik(double Dt)
{
    static const bool bFoto=FParse::Param(FCommandLine::Get(),TEXT("IslandCadeau"));       // a photograph: somebody gave him something, and nothing touches the disk
    if((wie::Id()==sp::Nobody && !bFoto && !wie::Verzin()) || bWaking || Intro.Stage<5) return;
    if(!Cadeau) Cadeau=MakeShared<FCadeau>();
    FCadeau& C=*Cadeau; C.Got+=Dt; C.Thanked+=Dt; C.Sent+=Dt; C.Look-=Dt; if(C.Row) C.Row->Age+=Dt;
    if(bFoto && !C.bDown && C.Lies.empty() && C.Had.empty()) { sp::Pakje P; P.id="foto-2"; P.van=2; P.rit=ModelAt(Shelf[FMath::Min(3,Shelf.Num()-1)]).id; P.verf=0x8a45d8; C.Lies.push_back(P); }
    // His letter box, on a thread of its own: the disk may take its time.
    if(!bFoto && !wie::Verzin() && C.Look<=0. && !Bode.IsValid()) { C.Look=5.; Bode=Async(EAsyncExecution::ThreadPool,[Had=C.Had] { return wie::Post(Had); }); }
    if(Bode.IsValid() && Bode.IsReady()) {
        wie::FPost In=Bode.Get(); Bode=TFuture<wie::FPost>();
        In.Lies.erase(std::remove_if(In.Lies.begin(),In.Lies.end(),[&](const sp::Pakje& P) { return (C.bDown && P.id==C.Down.id) || !Welke(P.rit) || std::any_of(C.Had.begin(),C.Had.end(),[&](const sp::Pakje& H) { return H.id==P.id; }); }),In.Lies.end());
        C.Lies=In.Lies;
        if(In.Dank!=sp::Nobody && wie::Kaart(In.Dank,C.Thanks)) { C.Thanked=0.; Sounds.Play(ESound::chime_star,.6); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CADEAU player %d is glad with it"),In.Dank); }
    }
    if(InMenu()) return;
    auto& Y=Game.kerst;
    if(C.bDown) {
        const bool bThere=std::any_of(Y.gifts.begin(),Y.gifts.end(),[](const Yule::Gift& G) { return G.van>=0; });
        if(Y.gaf>=0) {
            // Open. A car stands there at once; a boat or a plane waits in his garage, or he would suddenly be somewhere else.
            Y.gaf=-1; C.bDown=false; C.Got=0.; C.Model=Welke(C.Down.rit); sp::Krijgt(C.Had,C.Down);
            if(C.Model && ModelAt(C.Model).kind==Kind::Car && Game.run==Run::Free) {
                Game.Summon(C.Model); if(C.Down.verf>=0) Game.paint[Garage]=C.Down.verf;
                ViewYaw=Game.Player().yaw; GarageShown=-1; ChimeAge=0.;
            }
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CADEAU opened: %s in %06x, from player %d"),UTF8_TO_TCHAR(C.Down.rit.c_str()),uint32(C.Down.verf),C.Down.van);
            if(!bFoto && !wie::Verzin()) { Lore.SaveAge=9.; SaveProgress(); Groet=Async(EAsyncExecution::ThreadPool,[Van=C.Down.van] { wie::Dank(Van); }); }
        } else if(!bThere) { C.bDown=false; C.Lies.push_back(C.Down); C.Calm=0.; }           // he went far away: it comes again later on
        return;
    }
    if(C.Lies.empty()) { C.Calm=0.; return; }
    // Not in the middle of something, and one at a time.
    C.Calm=C.Got<9. || Contest.Active() || !Game.regie.Calm(Game)?0.:C.Calm+Dt; if(C.Calm<3.) return;
    C.Calm=2.; if(!Y.Cadeau(Game,C.Lies.front().van)) return;
    C.Down=C.Lies.front(); C.Lies.erase(C.Lies.begin()); C.bDown=true; Y.gaf=-1;
    if(!wie::Kaart(C.Down.van,C.From)) { C.From=sp::Card(); C.From.id=C.Down.van; C.From.kleur=4; C.From.look=sp::Child(1); }
    Sounds.Play(ESound::magic_sparkle,.7); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CADEAU a parcel comes down, from player %d"),C.Down.van);
}

// In the garage: the parcel, and then the faces. True: the keys were for this and not for the rides.
bool AIslandPilot::CadeauWinkel(bool bKnop,int Step,bool bYes,bool bNo,int Face)
{
    if((wie::Id()==sp::Nobody && !wie::Verzin()) || !Shelf.IsValidIndex(ShelfIndex)) return false;
    if(!Cadeau) Cadeau=MakeShared<FCadeau>();
    FCadeau& C=*Cadeau;
    if(!C.Row) {
        if(!bKnop) return false;
        auto R=MakeShared<FErbijScherm>(); R->bGift=true; FWieScherm All; wie::Fill(All); sp::Card Mine; Mine.id=wie::Id(); wie::Mijn(Mine); R->Cards.push_back(Mine); int64 Last=-1; R->At=1;
        for(const sp::Card& Each:All.Cards) if(Each.id!=Mine.id) { R->Cards.push_back(Each); if(Each.id!=sp::Papa && Each.when>Last) { Last=Each.when; R->At=int(R->Cards.size())-1; } }
        if(Mine.id!=sp::Papa && std::none_of(R->Cards.begin(),R->Cards.end(),[](const sp::Card& Each) { return Each.id==sp::Papa; })) { sp::Card Pa; if(wie::Kaart(sp::Papa,Pa)) R->Cards.push_back(Pa); }
        if(R->Cards.size()<2) { Sounds.Click(ESound::pop,.4,.6); return true; }
        C.Row=R; ButtonAge=0.; Sounds.Click(ESound::whoosh,.4,1.3); return true;
    }
    FErbijScherm& R=*C.Row; const int Many=int(R.Cards.size())-1;
    const bool bFace=Face>0 && Face<=Many; if(bFace) R.At=Face;
    if(Step) { R.At=1+((R.At-1+Step)%Many+Many)%Many; Sounds.Click(ESound::pop,.3,1.4); }
    if(bNo || bKnop) { C.Row.Reset(); ButtonAge=0.; Sounds.Click(ESound::pop,.35,.8); return true; }
    if((!bYes && !bFace) || R.Age<.2) return true;
    const Model& M=ModelAt(Shelf[ShelfIndex]); sp::Pakje P; P.van=wie::Id(); P.rit=M.id; P.verf=ShelfPaint>=0?PaintAt(ShelfPaint):CadeauVerf(Shelf[ShelfIndex])>=0?CadeauVerf(Shelf[ShelfIndex]):int(M.paint);
    C.To=R.Cards[size_t(R.At)]; const bool bGood=wie::Verzin() || wie::Geef(C.To.id,P); C.Row.Reset(); ButtonAge=0.;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CADEAU given to player %d: %s in %06x, %s"),C.To.id,UTF8_TO_TCHAR(P.rit.c_str()),uint32(P.verf),bGood?TEXT("good"):TEXT("NOT GOOD, the disk does not take it"));
    if(bGood) { C.Sent=0.; Sounds.Click(ESound::magic_sparkle,.8); } else Sounds.Click(ESound::pop,.5,.55);
    return true;
}

// The parcel beside the pots of paint, the row above it, and the parcel that flies off.
void FSketch::CadeauWinkel(double X,double Y)
{
    if(wie::Id()==sp::Nobody && !wie::Verzin()) return;
    const FCadeau* C=Pawn->Cadeau.Get(); const bool Over=Spot(EAct::Cadeau,0,X,Y,96.,96.); const double K=Lift(EAct::Cadeau,0,Over,.08);
    Coin(X,Y,86.*K,Over || (C && C->Row)?Lemon:White); Disc(X,Y,74.*K,Ink(0xd9303c)); Mark(Dash::Play::Gift,X,Y-2.-2.*Beat,62.*K,62.*K); Key(Pad?TEXT("Y"):TEXT("K"),X-50.,Y+30.,28.);
    if(!C) return;
    // A ride that he was given: the face of who gave it stays with it.
    for(const sp::Pakje& P:C->Had) if(Pawn->Shelf.IsValidIndex(Pawn->ShelfIndex) && P.rit==ModelAt(Pawn->Shelf[Pawn->ShelfIndex]).id) {
        static int Seen=-9; static sp::Card Who; if(Seen!=P.van) { Seen=P.van; if(!wie::Kaart(P.van,Who)) Who.id=sp::Nobody; }
        if(Who.id!=sp::Nobody) { const double Gx=X-120.; Coin(Gx,Y,78.,White); Disc(Gx,Y,68.,Verf(Who.kleur)); Kop(Who.look,Gx,Y,63.,White); Mark(Dash::Play::Gift,Gx+30.,Y+26.,34.,34.); }
    }
    if(C->Row) {
        const double Wide=C->Row->Cards.size()*126.+56.+44., Q=FMath::Min(1.,(W-80.)/Wide), Yr=Y-150.; const double Xr=FMath::Min(X+40.-Wide*Q*.5,W-40.-Wide*Q*.5);
        Soft(Xr,Yr,Wide*Q,190.*Q,50.*Q); Plate(Xr,Yr,Wide*Q+10.,190.*Q+10.,White,54.*Q); Plate(Xr,Yr,Wide*Q,190.*Q,Ink(0xd9303c),50.*Q); ErbijRij(*C->Row,Xr,Yr-12.*Q,Q);
    }
}

// Over the game: whose parcel that is, what was in it, and whoever thanks him.
void FSketch::Cadeaus()
{
    const FCadeau* C=Pawn->Cadeau.Get(); if(!C) return;
    const auto Face=[&](const sp::Card& Who,double X,double Y,double D,double Alpha) { Coin(X,Y,D+10.,White,Alpha); Disc(X,Y,D,Faded(Verf(Who.kleur),Alpha)); Kop(Who.look,X,Y,D*.93,White,Alpha); };
    if(C->bDown && !Pawn->InMenu()) for(const auto& G:Pawn->Game.kerst.gifts) if(G.van>=0) {
        const FVector At=FVector(G.x,G.y,G.z+(G.landed?2.1:4.4))*100., Eye=Pawn->Camera->GetComponentLocation();
        if(FVector::DotProduct(At-Eye,Pawn->Camera->GetForwardVector())<100.) continue;
        const FVector Flat=Canvas->Project(At); const double X=FMath::Clamp(Flat.X/S,60.,W-60.), Y=FMath::Clamp(Flat.Y/S-34.-(G.landed?6.*FMath::Abs(FMath::Sin(Now*3.2)):0.),64.,H-120.);
        Stamp(Dash::Nav,X,Y+46.,22.,22.,White,180.); Face(C->From,X,Y,66.,1.);
    }
    // From him, for me: his face, and the ride.
    const auto Card3=[&](double Age,double Life,const sp::Card& Who,TFunctionRef<void(double,double,double)> What) {
        if(Age>Life) return;
        const double In=FMath::SmoothStep(0.,.3,Age)*(1.-FMath::SmoothStep(Life-.4,Life,Age)), Y=100.-190.*(1.-In), A=360.;
        Soft(X0,Y,A,132.,60.,In); Plate(X0,Y,A+10.,142.,White,70.); Plate(X0,Y,A,132.,Ink(0xd9303c),65.); Face(Who,X0-A*.5+72.,Y,104.,1.); What(X0+48.,Y,1.+.06*FMath::Sin(Now*5.));
    };
    Card3(C->Got,6.5,C->From,[&](double X,double Y,double K) { if(!C->Model || !Ride(C->Model,X-(C->Down.verf>=0?14.:0.),Y,184.*K,108.*K)) Mark(Dash::Play::Gift,X,Y,104.*K,104.*K);
        if(C->Down.verf>=0) Pot(X+92.,Y+26.,60.,uint32(C->Down.verf)); });          // the picture has its own colour: the pot says which one it got
    Card3(C->Thanked,6.,C->Thanks,[&](double X,double Y,double) { Mark(Dash::Play::Gift,X-44.,Y+4.,84.,84.); Mark(Dash::Play::Smile,X+58.,Y-6.*FMath::Abs(FMath::Sin(Now*6.)),92.,92.,7.*FMath::Sin(Now*6.)); });
    Card3(C->Sent,3.2,C->To,[&](double X,double Y,double) { const double T=FMath::Clamp(C->Sent/1.1,0.,1.), E=T*T*(3.-2.*T); Mark(Dash::Play::Gift,X+70.-176.*E,Y-34.*FMath::Sin(PI*E),92.*(1.-.45*E),92.*(1.-.45*E),-18.*E); if(T>=1.) Stamp(Dash::Tick,X+20.,Y,74.,74.,White); });
}
