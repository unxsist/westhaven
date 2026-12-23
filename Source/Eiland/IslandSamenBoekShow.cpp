// "Samen gedaan": when he gets a sticker, how it flies into the book, and the book itself, open on two pages. What stands in it and how
// it is kept: IslandSamenBoek.h. Both of them were there, so both get it, each in his own game, at the same moment.
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"
#include "IslandPaint.h"
#include <cstring>

namespace samenhand { void Palm(const FSketch& Pen,double X,double Y,double D,double Clap,double Alpha); }      // IslandSamenHandShow.cpp
using namespace island;

namespace samenboek
{
using D=Gedaan;
Dash::Part PictureToo(int Which);                          // IslandSamenBoekMeer.cpp: everything from the cable car on
bool DoneToo(const Game& G,const samen::State& F,int Which,int Who,double Least,double& Long1);
const TCHAR* PlaceToo(const Game& G,int Which,FVector& At);
using Does=Twosome::Does;
int Of(Does What1)
{
    switch(What1) { case Does::Five: return D::Five; case Does::Hug: return D::Hug; case Does::Piggyback: return D::Back; case Does::Dance: return D::Dance; case Does::Ball: return D::Throw; case Does::Hands: return D::Hand; case Does::Selfie: return D::Selfie; case Does::Swing: return D::Swing; default: return -1; }
}
Dash::Part Picture(int Which)
{
    namespace P=Dash::Play; if(Which>=D::Cable) return PictureToo(Which);
    switch(Which) {
    case D::Five: return P::Hand; case D::Hug: return P::Hug; case D::Back: return P::Jump; case D::Dance: return P::Music; case D::Throw: return P::Ball; case D::Hand: return P::Walk; case D::Selfie: return P::Photo;
    case D::Ride: return P::Car; case D::Wheel: return P::Wheel; case D::Call: return P::Siren; case D::Mission: return P::Star; case D::Build: return P::Toys; case D::Race: return P::Flag; case D::Boats: return P::Boat;
    case D::Tag: return P::Sprint; case D::Hide: return P::Tree; case D::Dash: return P::Trophy; case D::Fight: return P::Snow; case D::Rocket: return P::Fireworks; case D::Football: return P::Stadium; case D::Fair: return P::Ferris;
    case D::Animal: return P::Dolphin; case D::Voyage: return P::Anchor; case D::Chest: return P::Chest; case D::Launch: return P::Rocket; case D::Octopus: return P::Hook;
    case D::Pillow: return P::Cloud; case D::Bounce: return P::Height; case D::Spray: return P::Drop; case D::Fly: return P::Plane; case D::Dive: return P::Diving; case D::Cup: return P::Crown; case D::Swing: return P::Palm;
    case D::Karts: return P::Kart; case D::Summit: return P::Mountain; default: return P::Train;
    }
}
// What he can ask of his friend there and then; and where on the map something is.
Does BookAsks(int Which)
{
    switch(Which) { case D::Five: return Does::Five; case D::Hug: return Does::Hug; case D::Back: return Does::Piggyback; case D::Dance: return Does::Dance; case D::Throw: return Does::Ball; case D::Hand: return Does::Hands; case D::Selfie: return Does::Selfie; default: return Does::None; }
}
const TCHAR* BookPlace(int Which)
{
    switch(Which) {
    case D::Football: case D::Cup: return TEXT("Stadion"); case D::Fair: return TEXT("Kermis"); case D::Voyage: return TEXT("Cruiseschip"); case D::Launch: return TEXT("Raketbasis"); case D::Pillow: return TEXT("Mijn huis");
    case D::Call: case D::Spray: return TEXT("Brandweer"); case D::Fly: return TEXT("Vliegveld"); case D::Dive: case D::Rocket: return TEXT("Strand"); case D::Animal: return TEXT("Dino-eiland"); default: return nullptr;
    }
}
}
using namespace samenboek;

void AIslandPilot::SamenDeed(int Which,int Who)
{
    if(!Samen || Who<0 || Who>=samen::Most || !SamenDeeds.Did(Which,Samen->Buddies[Who].Face)) return;
    auto& B=Samen->Book; B.Queue.Add(Which);
}

// Twice a second: what are the two of them doing?
void AIslandPilot::SamenBook(double Dt)
{
    FSamen& S=*Samen; auto& B=S.Book; const auto& L=S.Link;
    B.Age+=Dt;
    if(B.Queue.Num() && B.Age>3.6 && !InMenu()) {
        // One after another, and never in the middle of a race.
        B.Shown=B.Queue[0]; B.Queue.RemoveAt(0); B.Age=0.; Sounds.Play(ESound::ding,.5,0.,1.35); Sounds.Play(ESound::magic_sparkle,.35,0.,1.2);
    }
    SamenWishes(Dt);
    if(!L.In() || (B.Next-=Dt)>0.) return;
    B.Next=.5;
    int Near1=-1; double Least=40.; const Pose& P=Game.Player();
    for(int i=0;i<samen::Most;i++) if(const auto& F=S.Buddies[i]; F.bHere && F.bKnown) if(const double Far=FVector::Dist(FVector(F.Now.x,F.Now.y,F.Now.z),FVector(P.x,P.y,P.z)); Far<Least) { Least=Far; Near1=i; }
    const auto& T=Game.twosome; const auto& C=Game.company;
    if(T.Busy() && T.off<0. && T.with>=0 && T.Since()>(Twosome::Long(T.what)>0.?.9:3.5)) SamenDeed(Of(T.what),T.with);
    // Riding along: whoever sits in it and whoever drives, once they have really gone somewhere.
    int Guest1=-1; for(int i=0;i<samen::Most;i++) if(const auto& F=S.Buddies[i]; F.bHere && F.bKnown && F.Now.mode==samen::Mode::Guest && F.Now.host==L.slot) Guest1=i;
    const int Beside1=C.Busy()?C.host:Guest1; const double Pace1=C.Busy() && Beside1>=0?FVector(S.Buddies[Beside1].Now.vx,S.Buddies[Beside1].Now.vy,0.).Size():FMath::Abs(P.speed);
    B.Rode=Beside1>=0 && Pace1>3.?B.Rode+.5:B.Rode; if(Beside1>=0 && B.Rode>8.) SamenDeed(D::Ride,Beside1);
    if(S.Swaying>0. && Beside1>=0) SamenDeed(D::Wheel,Beside1);
    if(S.Duet.with>B.Missions) { B.Missions=S.Duet.with; if(Near1>=0) SamenDeed(D::Mission,Near1); else for(int i=0;i<samen::Most;i++) if(S.Duet.bond>>i&1) { SamenDeed(D::Mission,i); break; } }
    if(Game.call.stage==4 && (Game.call.theirs || Beside1>=0 || Least<30.) && Near1>=0) SamenDeed(D::Call,Near1);
    if(Contest.Shared() && Contest.stage==Contest::Finished) for(int i=0;i<L.meet.count;i++) if(const int Other=L.meet.order[size_t(i)]; Other!=L.slot && Other<samen::Most) { SamenDeed(Contest.Line().kind==Kind::Boat?D::Boats:Contest.arena==Arena::Oval?D::Karts:D::Race,Other); break; }
    if(const auto& R=Game.romp; R.In() && R.round.phase==samen::Phase::Over) for(int i=0;i<samen::Most;i++) if(i!=L.slot && R.round.Has(i)) { SamenDeed(R.round.sort==samen::Fun::Tag?D::Tag:R.round.sort==samen::Fun::Hide?D::Hide:R.round.sort==samen::Fun::Dash?D::Dash:D::Fight,i); break; }
    if(Game.toybox.open && Near1>=0 && (S.Buddies[Near1].Now.flags&samen::Flag::Builds)) { B.Built+=.5; if(B.Built>12.) SamenDeed(D::Build,Near1); }
    if(Near1>=0 && B.Fires[0]>0. && B.Fires[1]>0. && FMath::Abs(B.Fires[0]-B.Fires[1])<40.) SamenDeed(D::Rocket,Near1);
    // At sea on the big ship, in one train, at the fair, on the same pitch: as soon as they have been there together for a while.
    const bool bGoes=Near1>=0 && (S.Buddies[Near1].Now.flags&samen::Flag::Hides)!=0; const auto* Plays=Near1>=0?Game.stadion.Of(Near1):nullptr;      // in a carriage only his face is told
    const auto Stays=[&](int Nth,int Which,bool bIs,double Long1) { double& Sum=B.Stays[Nth]; Sum=bIs?Sum+.5:0.; if(bIs && Sum>Long1) SamenDeed(Which,Near1); };
    Stays(0,D::Voyage,Near1>=0 && Game.aboard && S.Buddies[Near1].bDeck,6.); Stays(1,D::Train,Near1>=0 && Game.rail.aboard>=0 && (Game.rail.friends[size_t(Near1)].train==Game.rail.aboard || (bGoes && Least<30.)),8.);
    Stays(2,D::Fair,bGoes && Game.fair.Busy() && Least<40.,6.); Stays(3,D::Football,Game.stadion.plays && Plays && Plays->here,20.);
    if(Game.stadion.cups!=B.Cups) { if(B.Cups>=0 && Game.stadion.cups>B.Cups && Plays) SamenDeed(D::Cup,Near1); B.Cups=Game.stadion.cups; }
    Stays(4,D::Chest,Near1>=0 && Least<25. && Game.schat.phase==Schat::Phase::Gift,1.); int With=-1; if(Game.space.Together(&With) && Game.space.stage==Spaceport::Rising) SamenDeed(D::Launch,With);
    Stays(5,D::Octopus,Near1>=0 && Least<16. && Game.werf.vangst.both && Game.werf.vangst.Octo(),1.); Stays(6,D::Pillow,Near1>=0 && Least<4. && Game.kussen.holds && Game.kussen.blows>0,6.); Stays(7,D::Bounce,Near1>=0 && Least<8. && Game.bounceMates>0,3.);
    const samen::State& Mine=S.Mine; const bool bSprays=C.Busy()?(Mine.does&4u)!=0:Guest1>=0 && (S.Buddies[Guest1].Now.does&4u)!=0; const int Truck=C.Busy()?S.Buddies[C.host&7].Model:Game.active!=Foot?int(Game.model[Game.active]):0;
    Stays(8,D::Spray,Beside1>=0 && bSprays && Truck>0 && Helper::ToyOf(ModelAt(Truck))==Helper::Toy::Jet,3.); Near1=Beside1>=0?Beside1:Near1;
    const Kind DrivesIn=Truck>0?ModelAt(Truck).kind:Kind::Walk; Stays(9,D::Fly,Beside1>=0 && (DrivesIn==Kind::Plane || DrivesIn==Kind::Heli) && P.z-FMath::Max(0.,double(Terrain(P.x,P.y)))>15.,8.);
    Stays(10,D::Dive,Beside1<0 && Near1>=0 && Least<25. && Game.Under()>.6 && (S.Buddies[Near1].Now.flags&samen::Flag::Under),5.);
    Stays(12,D::Animal,Near1>=0 && Least<70. && samenbrug::BothRide(*this,Near1),3.);
    Stays(11,D::Summit,Beside1<0 && Near1>=0 && Least<14. && Game.active==Foot && !Game.airborne && !Game.aboard && P.z>150. && S.Buddies[Near1].Now.mode==samen::Mode::Foot,3.);
    // And what the others made for two (IslandSamenBoekMeer.cpp). Near1 is who sits beside him, or else the nearest one.
    if(const int Cakes=Game.pan.gifts+Game.pan.thanks; Cakes!=B.Cakes) { if(B.Cakes>=0 && Cakes>B.Cakes && Near1>=0) SamenDeed(D::Pancake,Near1); B.Cakes=Cakes; }
    for(int Which=D::Cable;Which<D::Many;Which++) if(!SamenDeeds.stickers[Which].has) { double Long1=2.; int Who=Near1; if(Who<0 && (Which==D::Chute || Which==D::Volcano || Which==D::Space || Which==D::Gold)) { double Far=260.; for(int i=0;i<samen::Most;i++) if(const auto& F=S.Buddies[i]; F.bHere && F.bKnown) if(const double Away=FVector::Dist(FVector(F.Now.x,F.Now.y,F.Now.z),FVector(P.x,P.y,P.z)); Away<Far) { Far=Away; Who=i; } } const double Apart=Who<0?1.e9:FVector::Dist(FVector(S.Buddies[Who].Now.x,S.Buddies[Who].Now.y,S.Buddies[Who].Now.z),FVector(P.x,P.y,P.z)); const bool bIs=Who>=0 && DoneToo(Game,S.Buddies[Who].Now,Which,Who,Apart,Long1); double& Sum=B.Too[Which-D::Cable]; Sum=bIs?Sum+.5:0.; if(bIs && Sum>=Long1) SamenDeed(Which,Who); }
}

// The book is what they choose from as well: he presses on a picture, and the two of them go there or begin. No words needed, and what
// they have not done yet stands there pale, asking for it.
void AIslandPilot::SamenPlak(int Which)
{
    FSamen& S=*Samen; auto& B=S.Book; if(Which<0 || Which>=D::Many) return;
    int Who=S.Pick; if(Who<0 || Who>=samen::Most || !S.Buddies[Who].bHere) { Who=-1; for(int i=0;i<samen::Most;i++) if(S.Buddies[i].bHere) { Who=i; break; } }
    if(!S.Link.In() || Who<0) { Sounds.Click(ESound::pop,.25,.7); return; }
    ButtonAge=0.; B.bOpen=false; bSamen=false; SamenDeeds.fresh=false; Sounds.Click(ESound::ding,.4,1.25);
    switch(Which) {
    case D::Tag: SamenFun(int(samen::Fun::Tag)); return; case D::Hide: SamenFun(int(samen::Fun::Hide)); return; case D::Dash: SamenFun(int(samen::Fun::Dash)); return; case D::Fight: SamenFun(int(samen::Fun::Fight)); return;
    case D::Race: SamenRace(int(Arena::Grand)); return; case D::Boats: SamenRace(int(Arena::Bay)); return; case D::Karts: SamenRace(int(Arena::Oval)); return;
    default: break;
    }
    B.Wish=Which; B.WishWho=Who; B.WishAge=0.;
    // Something with the two of them: beside his friend, and the rest follows in a moment.
    const bool bHere=S.Buddies[Who].bKnown && FVector::Dist(S.Buddies[Who].Real,FVector(Game.Player().x,Game.Player().y,Game.Player().z))<14. && Game.active==Foot;
    if(BookAsks(Which)!=Does::None || Which==D::Ride || Which==D::Wheel || Which==D::Mission || Which==D::Build || Which==D::Chest) { if(!bHere) SamenGo(Who); return; }
    // And what has a place of its own: he goes there on foot, and calls his friend as soon as he stands there.
    if(Game.company.Busy()) Game.company.Out(Game);
    if(Game.active!=Foot) Game.SetActiveForTest(Foot);
    FPlace To; To.Trip=-1; const TCHAR* Name=BookPlace(Which); bool bFound=false; double High=-1.e9;
    if(Name) for(const Spot& Each:Atlas->Spots()) if(!bFound && !FCString::Strcmp(UTF8_TO_TCHAR(Each.name),Name)) { To.Name=Name; To.X=Each.x; To.Y=Each.y; To.Trip=Each.trip; bFound=true; }
    const Pose& P=Game.Player(); double Best=1.e18;
    const auto Closer=[&](double X,double Y,double Z) { const double Far=FMath::Square(X-P.x)+FMath::Square(Y-P.y); if(Far<Best) { Best=Far; To.X=X; To.Y=Y; High=Z; bFound=true; } };
    if(FVector At1; const TCHAR* Too=PlaceToo(Game,Which,At1)) { if(!*Too) Closer(At1.X,At1.Y,At1.Z); else for(const Spot& Each:Atlas->Spots()) if(!bFound && !FCString::Strcmp(UTF8_TO_TCHAR(Each.name),Too)) { To.Name=Too; To.X=Each.x; To.Y=Each.y; To.Trip=Each.trip; bFound=true; } }
    if(Which==D::Octopus) Closer(PierX+1.6,170.6,Ground);
    if(Which==D::Summit) Closer(SummitX-9.,SummitY,SummitTop);
    if(Which==D::Rocket) for(const Spot3& Each:Game.spots) if(!std::strcmp(Each.id,"kerst_vuurwerk")) Closer(Each.x,Each.y,Each.z);
    if(Which==D::Bounce) for(const auto& Soft:Game.bouncies) if(Soft.kind==0) Closer(Soft.x+Soft.halfX+1.2,Soft.y,Soft.top);
    if(Which==D::Swing) for(const Chute& Each:Game.chutes) if(Each.swing && Each.rope<3. && Each.line.size()>2) { const Waypoint &Old1=Each.line[0], &New1=Each.line[2]; const FVector2D Way=FVector2D(New1.x-Old1.x,New1.y-Old1.y).GetSafeNormal(); Closer(New1.x+Way.X*1.8,New1.y+Way.Y*1.8,New1.z-.6); }
    if(Which==D::Train || Which==D::Stoke) for(int i=0;i<int(Stations().size());i++) {
        const RailPoint At=RailAt(StopMark(i)-24.); const double Side=Stations()[size_t(i)].side;
        for(double Off=2.6;Off<6.5;Off+=.6) { const double X=At.x-FMath::Sin(At.yaw)*Side*Off, Y=At.y+FMath::Cos(At.yaw)*Side*Off, Z=Game.Floor(X,Y,At.z+2.); if(StationNear(X,Y,Z,1.5)==i && !Game.Obstructed(X,Y,Z,.4)) { Closer(X,Y,Z); break; } }
    }
    if(!bFound) { SamenGo(Who); B.Wish=-1; return; }
    JumpTo(To);
    // He stands on what is there: on the platform, the pier or the grass beside it, and not on the ground under it.
    if(High>-1.e8 && Game.active==Foot) { Pose& Me=Game.fleet[Foot]; const double Z=Game.Floor(To.X,To.Y,High+.9); if(FMath::Abs(Z-High)<1.6 && !Game.Obstructed(To.X,To.Y,Z,.35)) { Me.x=To.X; Me.y=To.Y; Me.z=Z; UpdateWorld(0.); } }
}
// A moment after he came there.
void AIslandPilot::SamenWishes(double Dt)
{
    FSamen& S=*Samen; auto& B=S.Book; if(B.Wish<0) return;
    B.WishAge+=Dt; const int Which=B.Wish, Who=B.WishWho; if(Who<0 || !S.Link.In() || !S.Buddies[Who].bHere || B.WishAge>9.) { B.Wish=-1; return; }
    if(InMenu() || Globe.Veil.shut || B.WishAge<1.1) return;
    if(const Does What1=BookAsks(Which); What1!=Does::None) { if(Game.twosome.Near(Game)==Who && !Game.twosome.Busy()) { B.Wish=-1; Game.twosome.Ask(What1,Who,Game); } return; }
    B.Wish=-1;
    if(Which==D::Chest) { Game.schat.wish=true; return; }
    if(Which==D::Build) { if(Game.active==Foot) Game.toybox.Open(Game); return; }
    if(Which==D::Ride || Which==D::Wheel) { if(!Game.company.Busy() && Game.active==Foot) { if(S.Buddies[Who].Now.mode==samen::Mode::Ride) SamenGo(Who); else OpenGarage(); } return; }
    if(Which!=D::Mission) SamenCall(Who);
}

// The sticker he gets now: big, with the two of them on it, and then it goes to where the book is.
void FSketch::SamenSticker()
{
    if(!Pawn->Samen) return;
    const auto& B=Pawn->Samen->Book; const double T=B.Age; if(B.Shown<0 || T>3.2) return;
    const auto& Is=Pawn->SamenDeeds.stickers[B.Shown]; const double In=FMath::Min(1.,T*4.), Out=FMath::SmoothStep(2.4,3.1,T), Pop=1.+.22*FMath::Exp(-T*7.)*FMath::Cos(T*22.), K=In*Pop*(1.-.86*Out);
    const double Side=X0+FMath::Min(W*.27,470.), X=FMath::Lerp(Side,W-60.,Out*Out), Y=FMath::Lerp(H*.34,46.,Out);
    if(Out<.05) Stamp(Dash::Glow,X,Y,520.*K,520.*K,Faded(Lemon,.5*In));
    Sticker(B.Shown,Is,X,Y,210.*K,true);
    if(Out<=0.) { Shout(TEXT("SAMEN GEDAAN!"),X,Y+150.*K,40.,Lemon,520.); }
}

// One sticker: white edge, his picture, the two faces under it. What they have not done yet is there as well, pale: something to come.
void FSketch::Sticker(int Which,const Gedaan::Sticker& Is,double X,double Y,double D,bool bHas) const
{
    static constexpr uint32 Tints[]={0xff9f43,0xff6b81,0x5ec576,0xb07cf0,0x37b8f0,0xf7c531};
    const float A=bHas?1.f:.30f; const double R=bHas?1.:.86;
    Disc(X,Y+D*.03,D*1.06*R,FLinearColor(0.f,0.f,.08f,.22f*A)); Disc(X,Y,D*1.02*R,Faded(White,bHas?1.:.5)); Disc(X,Y,D*.92*R,Ink(bHas?Tints[Which%6]:0xb9c6dd,bHas?1.f:.55f));
    if(Which==Gedaan::Five) samenhand::Palm(*this,X,Y-(bHas?D*.10:0.),D*.46*R,0.,bHas?1.:.28); else
    Mark(Picture(Which),X,Y-(bHas?D*.10:0.),D*.52*R,D*.50*R,0.,Faded(White,bHas?1.:.28));
    if(bHas) { const auto& L=Pawn->Samen?Pawn->Samen->Link.face:Is.with; Kid(L,bank::Right()?1:0,X-D*.20,Y+D*.30,D*.34); Kid(Is.with,bank::Right()?0:1,X+D*.20,Y+D*.30,D*.34); }
}

void FSketch::SamenPages()
{
    const auto& Book=Pawn->SamenDeeds; const double Open=glass::Slide(glass::Id(870),1.,8.,0.);
    Rect(Ink(0x041335,float(.72*Open)),0.,0.,W,H);
    const double Bw=FMath::Min(W-60.,1240.), Bh=FMath::Min(H-150.,Bw*.60), Y=H*.52+90.*(1.-Open), Half=Bw*.5;
    Card(X0,Y+8.,Bw+34.,Bh+34.,Ink(0x7a3b1d),34.);
    for(int s=0;s<2;s++) Card(X0+(s?1.:-1.)*Half*.5,Y,Half-6.,Bh,Ink(0xfff7e3),18.);
    Rect(Ink(0x000000,.10f),X0-10.,Y-Bh*.5,20.,Bh);
    Shout(TEXT("SAMEN GEDAAN"),X0,FMath::Max(44.,Y-Bh*.5-46.),46.,Lemon,620.);
    Action(Pad?TEXT("B"):TEXT("Esc"),TEXT("Terug"),W-119.,58.,177.,White,EAct::Back);
    // Two pages of three by four. While a leaf goes over he sees its back.
    const auto& Reads=Pawn->Samen->Book; const double Goes=FMath::Clamp((Pawn->Samen->Clock-Reads.Turned)/.36,0.,1.); const int From1=Reads.Leaf*2*Gedaan::Page;
    const double Cw=(Half-40.)/3., Ch=(Bh-30.)/4., D=FMath::Min(Cw*.78,Ch*.74);
    for(int i=From1;i<FMath::Min(int(Gedaan::Many),From1+2*Gedaan::Page);i++) {
        const int Side=(i-From1)/Gedaan::Page, N=i%Gedaan::Page; const double X=X0+(Side?1.:-1.)*Half*.5+(N%3-1)*Cw, Y1=Y-Bh*.5+15.+Ch*(N/3+.44); const auto& Is=Book.stickers[i];
        // Under his hand it lights up with a green arrow: press, and they do it.
        const bool Over=Pawn->Samen->Link.In() && Goes>=1. && Spot(EAct::SamenPlak,i,X,Y1+D*.06,Cw-4.,Ch-4.); const double Pop=(Is.has && Book.newest==i && Book.fresh?1.+.05*Beat:1.)*Lift(EAct::SamenPlak,i,Over,.09);
        if(Over) { Disc(X,Y1,D*1.16*Pop,Lemon); }
        Sticker(i,Is,X,Y1,D*Pop,Is.has); if(Over) Mark(Dash::Play::Go,X+D*.42,Y1-D*.36,D*.42+3.*Beat,D*.42+3.*Beat); Label(UTF8_TO_TCHAR(Gedaan::Of(i).words),X,Y1+D*.5+13.,14.,Is.has?Navy:Ink(0x9aa7bf),false,Cw-6.);
    }
    if(Gedaan::Many-From1<=Gedaan::Page) {
        // The last page is for the two of them: big, with a star for every few things they did.
        const double X=X0+Half*.5, D1=FMath::Min(Half*.36,Bh*.34); Stamp(Dash::Glow,X,Y-Bh*.08,D1*4.,D1*3.4,Faded(Lemon,.55));
        const Gedaan::Sticker* Last=nullptr; for(const auto& One:Book.stickers) if(One.has && (!Last || One.order>Last->order)) Last=&One;
        Kid(Pawn->Samen->Link.face,bank::Right()?1:0,X-D1*.56,Y-Bh*.08,D1); if(Last) Kid(Last->with,bank::Right()?0:1,X+D1*.56,Y-Bh*.08,D1); else Disc(X+D1*.56,Y-Bh*.08,D1*.8,Ink(0x9aa7bf,.35f));
        const int Got=Book.All()*6/Gedaan::Many; for(int i=0;i<6;i++) { const double Is=i<Got?1.+.08*FMath::Sin(Now*3.+i):.82; Mark(Dash::Play::Star,X+(i-2.5)*Half*.14,Y+Bh*.24,Half*.13*Is,Half*.13*Is,0.,Faded(White,i<Got?1.:.25)); }
    }
    if(Goes<1.) { const double Wide=FMath::Abs(FMath::Cos(Goes*UE_DOUBLE_PI))*(Half-6.), To=(Goes<.5?1.:-1.)*Reads.Way; Card(X0+To*Wide*.5,Y,Wide,Bh+10.*FMath::Sin(Goes*UE_DOUBLE_PI),Ink(0xfdf0d2),16.); }
    for(int s:{-1,1}) if(Reads.Leaf+s>=0 && Reads.Leaf+s<Gedaan::Leaves) {
        const double X=FMath::Clamp(X0+s*(Half+44.),40.,W-40.); const bool Over=Spot(EAct::SamenBook,s,X,Y,76.,76.); const double K=Lift(EAct::SamenBook,s,Over,.08);
        Disc(X,Y,68.*K,Over?Ink(0xffe763):Lemon); Stamp(Dash::Nav,X+s*(2.+2.*Beat),Y,34.,34.,Navy,s>0?90.:-90.);
    }
    Finger();
}
