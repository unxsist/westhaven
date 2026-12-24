// His house for a boy of eight centimetres, drawn and heard: golden buttons, threads of wool, the pan of spaghetti, half a walnut on the water, the train on its
// shelf, and what the piano says under his feet. Game.klein.in->huis moves it (IslandKleinHuis.cpp).
#include "IslandGame.h"
#include "IslandKleinShow.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"

using namespace island;

// While he is small the train goes as he likes it: his own rules say where it is, and whoever draws the house draws it there.
void AIslandPilot::KleinTrein()
{
    const auto& Me=Game.klein;
    if(const auto* V=Me.in && !Me.on && Game.words.on?Me.in->samen.Op(klein::OpIets+klein::Zit1::Trein):nullptr) { auto& H1=Me.in->huis; if(H1.trein<0.) { H1.trein=V->getal; H1.pas=0.; } Huis.geleid=true; Huis.train=H1.trein; Huis.pace=H1.pas; return; }      // a friend rides it, and he looks on
    if(!Me.Muisje() || !Me.in || !klein::OpKaart(Game.Player().x,Game.Player().y)) { if(Huis.geleid) { Huis.geleid=false; if(Me.in) Me.in->huis.trein=-1.; } return; }
    auto& H=Me.in->huis;
    if(!Huis.geleid || H.trein<0.) { Huis.geleid=true; if(H.trein<0.) { H.trein=Huis.train; H.pas=Huis.pace; } }
    Huis.train=H.trein; Huis.pace=H.pas;
}

void AIslandPilot::KleinHuis(double Dt)
{
    using K=FKleinShow; using N=ESound; auto& S=KleinShow1(); const auto& Me=Game.klein; if(S.Op<=0. || !Me.in || bGarage || bDress) return;
    const auto& H=Me.in->huis; const auto& R=Me.in->rit; const auto& Zit=Me.in->zit; const Pose& P=Game.Player(); const double T=Game.time; auto& Luck=Effects.Random;
    const FVector Huis1(HomeX*100.,HomeY*100.,HomeZ*100.),Hij(P.x,P.y,P.z); const auto Naar=[](const klein::P3& A) { return FVector(A.x,A.y,A.z); };
    // ---- What stands on its own place in the house folds up together with the course.
    const double U=FMath::Clamp((S.Op-.25)/.6,0.,1.),Hoog=U>=1.?1.:1.-FMath::Exp(-5.*U)*FMath::Cos(9.*U)*(1.-U);
    if(U>.002) for(const auto& [Kind,Vloer]:{TPair<int,double>(K::DradenBoven,500.),TPair<int,double>(K::DradenHal,0.),TPair<int,double>(K::Pan,93.6),TPair<int,double>(K::Strohoed,-10.)})
        S.Rows[Kind].Now[0]=FTransform(FQuat::Identity,Huis1+FVector(0.,0.,Vloer*(1.-Hoog)),FVector(1.,1.,FMath::Max(.01,Hoog)));
    // ---- The yo-yos: at the end of their string, or in his hands on the way up.
    int Jojo=0; const auto& Lijnen=klein::Lijnen(); if(U>.5) for(size_t i=0;i<Lijnen.size() && Jojo<2;i++) if(Lijnen[i].soort==klein::Lijn1::Jojo) {
        const bool Mee=R.lijn==int(i); const double Ver=Mee?FMath::Min(R.ls,Lijnen[i].Long()):0.; const klein::P3 Q=Lijnen[i].On(Ver);
        S.Rows[K::Jojo].Now[Jojo++]=FTransform(FQuat(FVector::UpVector,.5*FMath::Sin(T*.7+i))*FQuat(FVector::RightVector,Mee?-FMath::Fmod(Ver/.034,2.*PI):.16*FMath::Sin(T*1.9+i)),Naar(Q)*100.+(Mee?FVector(0.,0.,0.):FVector::ZeroVector));
    }
    // ---- The golden buttons turn and glitter; the one he has just found flies up over his head.
    const auto& Knopen=klein::Knopen(); for(size_t i=0;i<Knopen.size() && i<12;i++) {
        const bool Heeft=Me.knopen>>i&1u; if(Heeft && (int(i)!=H.laatst || H.gevonden>1.6)) continue;
        FVector At=Naar(Knopen[i])+FVector(0.,0.,.050+.006*FMath::Sin(T*2.2+i)); double Groot=FMath::SmoothStep(0.,1.,U),Draai=T*1.7+i;
        if(Heeft) { const double V=H.Vlucht(); At=FMath::Lerp(At,Hij+FVector(0.,0.,.15+.05*V),V); Draai+=14.*V*V; Groot*=1.-FMath::SmoothStep(1.1,1.6,H.gevonden); }
        else if(FVector::DistSquared(At,Hij)>25.*25.) continue;
        S.Rows[K::Knoop].Now[int(i)]=FTransform(FQuat(FVector::UpVector,Draai),At*100.,FVector(FMath::Max(.01,Groot)));
        if(Dt>0. && Luck.FRand()<Dt*(Heeft?40.:3.5)) Effects.Emit(At+FVector(Luck.FRandRange(-.04f,.04f),Luck.FRandRange(-.04f,.04f),Luck.FRandRange(-.03f,.04f)),FVector(0.,0.,.05),FLinearColor(1.f,.82f,.30f,1.f),EIslandMask::Glint,.7,.020,0.,0.);
    }
    if(H.raak!=S.Raak) {
        S.Raak=H.raak; const int Al=FMath::CountBits(uint64(Me.knopen)); const bool Alle=Al==int(Knopen.size());
        Sounds.Play(N::ding,.55,0.,.9+.07*Al); Sounds.Play(N::magic_sparkle,.6,0.,1.2,.12); Toon(EToon::Glitter,Hij+FVector(0.,0.,.10),.14);
        if(Alle) { Sounds.Play(N::level_up,.9,0.,1.,.5); Sounds.Play(N::crowd_cheer,.6,0.,1.2,.6); for(int i=0;i<5;i++) Toon(EToon::Confetti,Hij+FVector(.25*FMath::Cos(i*1.3),.25*FMath::Sin(i*1.3),.3),.16); }
    }
    // ---- A note flies up from every key; at the end of a song there is confetti.
    if(H.onder>=0 && H.goed!=S.Goed) { Toon(EToon::Glitter,Hij+FVector(0.,0.,.05),.07); }
    S.Goed=H.goed;
    if(const int Licht=H.Schijnt();Licht>=0 && Dt>0. && Luck.FRand()<Dt*9.) Effects.Emit(Huis1*.01+FVector(9.72+Luck.FRandRange(-.08f,.08f),-4.05-(Licht+.5)*.025,.735),FVector(0.,0.,.16),FLinearColor(1.f,.78f,.25f,1.f),EIslandMask::Glint,.8,.022,0.,0.);
    if(H.heel && Dt>0. && Luck.FRand()<Dt*26.) Effects.Emit(Huis1*.01+FVector(9.75,-4.05-Luck.FRand()*1.3,.76),FVector(Luck.FRandRange(-.12f,.12f),0.,.35),FLinearColor::MakeFromHSV8(uint8(Luck.RandRange(0,255)),170,255),EIslandMask::Halo,1.1,.030,0.,-.1);
    if(H.gespeeld!=S.Gespeeld) { S.Gespeeld=H.gespeeld; Sounds.Play(N::crowd_cheer,.55,0.,1.25); Sounds.Play(N::kids_yay,.45,0.,1.1,.3); for(int i=0;i<3;i++) Toon(EToon::Confetti,Hij+FVector(0.,-.3+.3*i,.3),.16); }
    // ---- The train.
    if(Zit.op==klein::Zit1::Trein) { Sounds.Hold(N::road_roll,.12*FMath::Min(1.,H.pas),1.5+.35*H.pas); Sounds.Hold(KlankOf(TEXT("klein_trein"),N::engine_electric),.05+.05*H.pas,.6+.2*H.pas); }
    if(H.toet!=S.Toet) { S.Toet=H.toet; Sounds.Play(N::train_horn,.42,0.,2.05); double X,Y,W; island::Thuis::Rail(H.trein+.12,X,Y,W); for(int i=0;i<7;i++) Effects.Emit(Huis1*.01+FVector(X,Y,island::Thuis::RailZ+.25),FVector(Luck.FRandRange(-.08f,.08f),Luck.FRandRange(-.08f,.08f),.25),{1.f,1.f,1.f,.6f},EIslandMask::Smoke,1.2,.035,.09,-.05,.6); }
    // ---- Half a walnut on the water. In the bath the foam flies up, in the pool she leaves rings.
    if(!H.vers) for(size_t i=0;i<H.boten.size();i++) {
        const auto& B=H.boten[i]; const FVector At=Naar(B.at); if(FVector::DistSquared(At,Hij)>30.*30.) continue;
        const FQuat Q=FQuat(FVector::UpVector,B.yaw)*FQuat(FVector::RightVector,-B.neus)*FQuat(FVector::ForwardVector,-B.helt); S.Rows[K::Notendop].Now[int(i)]=FTransform(Q,At*100.,FVector(FMath::Max(.01,Hoog)));
        const double V=FMath::Abs(B.v); if(Dt<=0. || V<.08) continue;
        if(klein::Wateren()[i].schuim) { if(Luck.FRand()<Dt*(20.+50.*B.schuim)*V) Effects.Emit(At+Q.RotateVector(FVector(.09,Luck.FRandRange(-.05f,.05f),.03)),Q.RotateVector(FVector(.10,Luck.FRandRange(-.18f,.18f),.28)),FLinearColor(1.f,1.f,1.f,.9f),EIslandMask::Halo,.8,.026,0.,.5); }
        else if((S.Kielzog+=Dt*V)>.05) { S.Kielzog=0.; for(const double Kant:{-1.,1.}) Effects.Emit(At+Q.RotateVector(FVector(.075,Kant*.045,.008)),Q.RotateVector(FVector(-.05,Kant*.12,.05)),FLinearColor(.95f,.99f,1.f,.8f),EIslandMask::Halo,.7,.016,.03,.3); }
        if(int(i)==Zit.nr && Zit.op==klein::Zit1::Boot) Sounds.Hold(KlankOf(TEXT("klein_boot"),N::slide_water),.05+.14*V,1.35+.3*V);
    }
    static int Bots=0; const int Nu=H.boten[0].botst+H.boten[1].botst; if(Nu!=Bots) { if(Zit.op==klein::Zit1::Boot) { Sounds.Play(N::pop,.4,0.,.6); Rumble=FMath::Max(Rumble,.08); } Bots=Nu; }
}
