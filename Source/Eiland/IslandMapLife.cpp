// What lives on the big map: the sea with its waves, dolphins, ships and the monster, the sky over it with clouds, rain, snow
// and lightning as they are outside, and at the top the window in which the sun and the moon go round. All of it answers when he
// clicks on it: a cloud blows apart and rains, the monster dives, a train toots and the map goes along with it, and a click on the
// sun or on the weather makes it another hour or other weather, in the game as well.
#include "IslandPaint.h"
#include "IslandChartRoom.h"
#include "ChartArt.inl"

using namespace island;

namespace maplife
{
using EAct=AIslandPilot::EAct;
// Which thing on the map a zone belongs to: one act for all of them, MapPoke.
enum { Monster=900, Fish=901, Puff=1000, Track=940, Wing=960, Hull=1100 };
uint32 Of(int Which) { return FSketch::Zone(EAct::MapPoke,Which); }
double Age(int Which) { return glass::Tapped(Of(Which)); }              // seconds since he clicked it
bool Now1(int Which) { return Age(Which)<=0.; }                         // in this very picture

struct FLines
{
    const FSketch& Pen;
    TArray<FCanvasUVTri> List;
    void Add(FVector2D A,FVector2D B,double Wide,FLinearColor Ca,FLinearColor Cb)
    {
        const FVector2D Way=(B-A).GetSafeNormal(), Side=FVector2D(-Way.Y,Way.X)*Wide*.5; FCanvasUVTri T; T.V0_UV=T.V1_UV=T.V2_UV=FVector2D(.5,.5);
        T.V0_Pos=(A+Side)*Pen.S; T.V1_Pos=(B+Side)*Pen.S; T.V2_Pos=(B-Side)*Pen.S; T.V0_Color=Ca; T.V1_Color=T.V2_Color=Cb; List.Add(T);
        T.V1_Pos=(B-Side)*Pen.S; T.V2_Pos=(A-Side)*Pen.S; T.V2_Color=Ca; List.Add(T);
    }
    void Pour() { Pen.Triangles(List,nullptr); List.Reset(); }
};
double Dice(int A,int B) { return FMath::Frac(FMath::Sin(A*127.1+B*311.7)*43758.5453); }
// Something small that jumps up out of what he clicked: notes, drops.
void Toot(const FSketch& Pen,double X,double Y,int Which)
{
    const double T=Age(Which); if(T>1.5) return;
    for(int i=0;i<3;i++) { const double Q=T*1.1-i*.16; if(Q<=0. || Q>=1.) continue; Pen.Mark(Dash::Play::Music,X+(i-1)*22.+7.*FMath::Sin(T*9.+i),Y-26.-54.*Q,30.,30.,14.*FMath::Sin(T*7.+i*2.),FLinearColor(1.f,1.f,1.f,float(FMath::Sin(PI*Q)))); }
    Pen.Stamp(Dash::Ring,X,Y,34.+70.*FMath::Min(1.,T*1.6),34.+70.*FMath::Min(1.,T*1.6),FSketch::Faded(Pen.Lemon,FMath::Max(0.,1.-T*1.6)));
}
}

// The world does not wait while he looks at the map: the trains drive on over it, the ships sail, it rains and gets dark, and
// whoever sits in a train sees himself go. Only what he does himself waits for him, when he is in the middle of it.
void AIslandPilot::MapGoesOn(const Control& Input,double Dt)
{
    DrawWay(0.);                         // no arrow hangs still behind the map
    if(Dt<=0. || !bMap) return;
    if(Input.weather || Input.clock) { ButtonAge=0.; Sounds.Click(ESound::ding,.35,Input.clock?1.2:.9); }
    if(!Contest.Active() && Game.Rests()) {
        Control Hands; Hands.weather=Input.weather; Hands.clock=Input.clock; Hands.viewYaw=ViewYaw; Hands.pen.easy=true;       // still the same pencil in his hand: or the picture sinks behind the map
        Game.Step(Hands,Dt); UpdateWorld(Dt);
    } else {
        Game.Elsewhere(Dt,Input.weather,Input.clock);
        if(Game.rail.aboard<0) AnimateIsland(Dt);
    }
}

// Where the ferries go: a line of dots over the water, that runs along with them. Asked of the ferries themselves, one in each
// picture when the map first opens: each is followed until it is back where it began.
void FSketch::MapLanes(const FOver& V)
{
    static TArray<TArray<FVector2D>> Lanes; static int Asked=0;
    if(Asked<SeaCount) {
        const int j=Asked++;
        if(SeaTraffic(j,0.).model==Vessel::Ferry) {
            TArray<FVector2D> Lane; double T=0., Long=0.; Pose At=SeaTraffic(j,0.).pose; const FVector2D From(At.x,At.y); Lane.Add(From);
            for(int k=0;k<3000 && T<7200.;k++) {
                T+=FMath::Clamp(24./FMath::Max(.1,FMath::Abs(At.speed)),.8,12.); At=SeaTraffic(j,T).pose;
                const FVector2D Next(At.x,At.y); const double Step=FVector2D::Distance(Next,Lane.Last()); if(Step<9.) continue;
                Long+=Step; Lane.Add(Next); if(Long>150. && FVector2D::Distance(Next,From)<26.) { Lane.Add(From); break; }
            }
            // Two on the same line are one line.
            bool bNew=Lane.Num()>4; for(const auto& Other:Lanes) for(const FVector2D& P:Other) if(FVector2D::Distance(P,From)<30.) { bNew=false; break; }
            if(bNew) Lanes.Add(MoveTemp(Lane));
        }
    }
    const double Gap=15., Run=FMath::Fmod(Now*7.,Gap), D=FMath::Clamp(3.2+V.Zoom*.25,3.6,6.);
    for(const auto& Lane:Lanes) {
        double Left1=Run; FVector2D A=V.On(Lane[0].X,Lane[0].Y);
        for(int i=1;i<Lane.Num();i++) {
            const FVector2D B=V.On(Lane[i].X,Lane[i].Y); const double Long=FVector2D::Distance(A,B); if(Long<1.e-3) continue;
            if(V.Shown(A,60.) || V.Shown(B,60.)) for(double Q=Left1;Q<Long;Q+=Gap) { const FVector2D P=FMath::Lerp(A,B,Q/Long); if(V.Shown(P,8.)) Disc(P.X,P.Y,D,FLinearColor(1.f,1.f,1.f,float(.62*V.Pop))); }
            Left1+=Gap*FMath::CeilToDouble(FMath::Max(0.,Long-Left1)/Gap)-Long; A=B;
        }
    }
}

// Where the waves, the dolphins and the penguins live: sought once, on the side, as soon as the painter knows the coasts (FChartRoom::Begin), far from every
// coast and every place, wherever the land lies.
namespace maplife
{
struct FLife { double X,Y; int Sort; };
static TArray<FVector2D> Ripples; static TArray<FLife> Life; static FVector2D Lairs[4]; static int Lair=0;
}
void FindSeaFolk(const chart::Plan& Plan)
{
    using namespace maplife;
    static FCriticalSection Door; FScopeLock Alone(&Door);      // the map of the world before this one may still be at it
    if(Life.Num()) return;
    const auto Wet=[&](double X,double Y,double Free) { return Plan.Offing(X,Y)>Free; };
    {
        FRandomStream Roll(31);
        for(int J=-10;J<=10;J++) for(int I=-17;I<=17;I++) {
            const double X=(I+Roll.FRandRange(-.42f,.42f)+(J&1)*.5)*660., Y=(J+Roll.FRandRange(-.42f,.42f))*610.;
            if(Wet(X,Y,270.)) Ripples.Add(FVector2D(X,Y));
        }
    }
    // The sea monster has a corner of the map to itself, in the deepest and quietest water there is, and three other holes to go to.
    for(int k=0;k<4;k++) {
        double Best=1.e18; const double Sx=k==0 || k==3?-1.:1., Sy=k<2?1.:-1.; const FVector2D Edge(chart::MiddleX+Sx*(chart::Wide*.5-620.),chart::MiddleY+(k<2?Sy:Sy*.9)*(chart::High*.5-470.));
        for(int J=0;J<int((chart::High-700.)/130.);J++) for(int I=0;I<int((chart::Wide-840.)/136.);I++) {
            const FVector2D P(chart::MiddleX-chart::Wide*.5+420.+I*136.,chart::MiddleY+chart::High*.5-360.-J*130.);
            double Cost=FVector2D::Distance(P,Edge);
            for(const auto& Each:Atlas::Spots()) if(FMath::Square(Each.x-P.X)+FMath::Square(Each.y-P.Y)<700.*700.) Cost+=4000.;
            if(!Wet(P.X,P.Y,430.)) Cost+=9000.;
            if(Cost<Best) { Best=Cost; Lairs[k]=P; }
        }
    }
    // Who lives where depends on the water: penguins where the ice drifts, turtles over the coral, seals in the kelp, flamingos on the
    // mud that falls dry, and on the open sea dolphins, whales and ships. All of it asked of the land, so nobody has a fixed address.
    FRandomStream Roll(77); int Many[8]={};
    for(int Try=0;Try<14000 && Life.Num()<44;Try++) {
        const double X=chart::MiddleX+Roll.FRandRange(-.48f,.48f)*chart::Wide, Y=chart::MiddleY+Roll.FRandRange(-.47f,.47f)*chart::High, Off=Plan.Offing(X,Y);
        if(Off<=0.) continue;
        const int Bed=chart::nature.bed?chart::nature.bed(X,Y):0;
        int Kind1=-1;
        if(Bed==19 && Off>50.) Kind1=4; else if((Bed==16 || Bed==17) && Off>60.) Kind1=5; else if(Bed==18 && Off>60.) Kind1=6; else if(Bed==20) Kind1=7;
        else if(Off>200.) { Kind1=0; for(int k=1;k<4;k++) if(Many[k]<Many[Kind1]) Kind1=k; }
        if(Kind1<0 || Many[Kind1]>=(Kind1==7?3:6)) continue;
        bool Free=FVector2D::Distance(FVector2D(X,Y),Lairs[0])>900.;
        for(const auto& Each:Life) Free&=FMath::Square(Each.X-X)+FMath::Square(Each.Y-Y)>FMath::Square(Each.Sort==Kind1?1500.:800.);
        for(const auto& Each:Atlas::Spots()) Free&=FMath::Square(Each.x-X)+FMath::Square(Each.y-Y)>FMath::Square(Kind1<4?420.:300.);
        if(Free) { Life.Add({X,Y,Kind1}); Many[Kind1]++; }
    }
    if(!Life.Num()) Life.Add({1.e7,1.e7,1});
}

// The open water, and what swims and sails there.
void FSketch::MapSea(const FOver& V)
{
    using namespace maplife;
    const auto& G=Pawn->Game; const Weather& Sky=G.weather;
    const float Dark=float(V.Night);
    // Small waves over the open sea, on past the edge of the paper, going up and down; higher when it blows.
    const double Size=FMath::Clamp(13.+V.Zoom*2.5,15.,30.), Rough=.75+FMath::Clamp(Sky.wind,0.,1.);
    TArray<FVector2D> Line;
    for(int i=0;i<Ripples.Num();i++) {
        const FVector2D At=V.On(Ripples[i].X,Ripples[i].Y);
        if(!V.Shown(At,40.)) continue;
        const double T=Now*1.1*Rough+i*2.1, Up=FMath::Sin(T)*2.*Rough; Line.Reset();
        for(int K=0;K<=8;K++) Line.Add(FVector2D(At.X+(K-4)*Size*.5,At.Y+Up-FMath::Abs(FMath::Sin(K*PI*.25))*Size*.42*Rough));
        Stroke(Line,3.,FLinearColor(1.f,1.f,1.f,float(.22+.10*FMath::Sin(T))*(1.f-.5f*Dark)));
    }
    const FLinearColor Dusk=FMath::Lerp(FLinearColor::White,FLinearColor(.45f,.50f,.78f),Dark);
    const double Size2=FMath::Clamp(30.+V.Zoom*9.,38.,92.);
    for(int i=0;i<Life.Num();i++) {
        const auto& Each=Life[i];
        const double T=Now*.22+i*1.7, Swing=FMath::Sin(T), Roams=Each.Sort==4 || Each.Sort==7?0.:Each.Sort>=5?60.:130.;
        const FVector2D At=V.On(Each.X+Roams*Swing,Each.Y+Roams*.3*FMath::Cos(T*1.3));
        if(!V.Shown(At,90.)) continue;
        const double Since=Age(Fish+i);
        Spot(EAct::MapPoke,Fish+i,At.X,At.Y,Size2*1.1,Size2*1.1);
        const auto Beast=[&](Dash::Part P,double X,double Y,double D,double Spin,float Alpha=1.f) { FLinearColor C=Dusk; C.A=Alpha; const double Q=D/FMath::Max(P.W,P.H); Art(P,X,Y,P.W*Q,P.H*Q,Spin,C); };
        const auto Ringlet=[&](double Y,double Fast) { const double Q=FMath::Frac(Now*Fast+i*.31); Stamp(Dash::Thin,At.X,At.Y+Y,Size2*(.6+.7*Q),Size2*(.18+.2*Q),FLinearColor(1.f,1.f,1.f,float(.45*(1.-Q)))); };
        if(Each.Sort==4) {
            // Three penguins on the ice. A click, and one after another they slide over it on their bellies and back.
            if(Now1(Fish+i)) { Pawn->Sounds.Click(ESound::duck_quack,.5,1.4); Pawn->Sounds.Click(ESound::snow_step,.6); }
            for(int k:{1,2,0}) {
                const double Go=FMath::Clamp((Since-k*.16)/1.3,0.,1.), Slide=Go>0. && Go<1.?FMath::Sin(PI*Go):0., Flat=FMath::Clamp(Slide*4.,0.,1.), D=Size2*(k?.70:.95);
                const double Px=At.X+(k==0?0.:k==1?-.58:.60)*Size2+Slide*Size2*1.7, Py=At.Y+(k==0?.10:k==1?-.08:.0)*Size2;
                Beast(Dash::Kaart::Penguin,Px,Py-(1.-Flat)*FMath::Abs(FMath::Sin(Now*2.6+k*1.9+i))*Size2*.05,D,Flat*(Go<.5?82.:-82.)+(1.-Flat)*6.*FMath::Sin(Now*2.6+k*1.9+i));
            }
        } else if(Each.Sort==5) {
            // A turtle that paddles over the coral. It spins round in its shell.
            if(Now1(Fish+i)) { Pawn->Sounds.Click(ESound::bubbles,.6); Pawn->Sounds.Click(ESound::boing,.3,1.3); }
            const double Whirl=Since<1.1?FMath::Square(1.-Since/1.1)*-720.:0.;
            Ringlet(0.,.4); Beast(Dash::Kaart::Turtle,At.X,At.Y+Size2*.04*FMath::Sin(Now*1.5+i),Size2*.95,Whirl+7.*FMath::Sin(Now*1.7+i));
        } else if(Each.Sort==6) {
            // A seal that looks about, barks and claps when he clicks it.
            if(Now1(Fish+i)) { Pawn->Sounds.Click(ESound::dog_bark,.5,.72); Pawn->Sounds.Click(ESound::splash_small,.35); }
            const double Hop=Since<1.2?FMath::Abs(FMath::Sin(PI*Since*2.5))*(1.2-Since)*Size2*.42:0.;
            Ringlet(Size2*.36,.45); Beast(Dash::Kaart::Seal,At.X,At.Y-Hop+Size2*.05*FMath::Sin(Now*1.3+i),Size2,(Since<1.2?10.*FMath::Sin(Since*16.):0.)+4.*FMath::Sin(Now*.9+i));
        } else if(Each.Sort==7) {
            // Two flamingos on the mud, and they dance.
            if(Now1(Fish+i)) Pawn->Sounds.Click(ESound::parrot,.4,.8);
            for(int k:{1,0}) { const double Wild=Since<2.?(2.-Since)*.5:0., Beat1=Now*1.1+k*2.4+i+Since*Wild*3.; Beast(Dash::Kaart::Flamingo,At.X+(k?-.56:.18)*Size2,At.Y-(k?.10:0.)*Size2-Wild*FMath::Abs(FMath::Sin(Since*9.+k))*Size2*.3,Size2*(k?.85:1.05),(3.+15.*Wild)*FMath::Sin(Beat1+Since*Wild*8.)); }
        } else if(Each.Sort==2) {
            // A whale. It sings, goes under and comes up again.
            if(Now1(Fish+i)) { Pawn->Sounds.Click(ESound::whale_song,.7); Pawn->Sounds.Click(ESound::splash_big,.3); }
            const double Under=Since<2.2?FMath::Clamp(FMath::Min(Since/.5,(2.2-Since)/.5),0.,1.):0.;
            Ringlet(Size2*.5,.35); if(Under<.99) Beast(Dash::Kaart::Whale,At.X,At.Y+Size2*(.05*FMath::Sin(Now*.8+i)+.5*Under),Size2*1.45,5.*FMath::Sin(Now*.6+i)+26.*Under,float(1.-Under*Under));
        } else if(Each.Sort==0) {
            // A dolphin leaves the water now and then, and falls back into it. When he clicks it, it leaps at once, twice as high.
            if(Now1(Fish+i)) { Pawn->Sounds.Click(ESound::dolphin,.6); Pawn->Sounds.Click(ESound::splash_small,.5); }
            const bool bHigh=Since<1.; const double Leap=bHigh?Since:FMath::Fmod(Now*.45+i*.37,2.6), High=bHigh?1.7:.75;
            if(Leap<1.) { FLinearColor C=Dusk; C.A=float(FMath::Min(1.,FMath::Sin(PI*Leap)*4.)); Mark(Dash::Play::Dolphin,At.X+(Leap-.5)*Size2*1.1,At.Y-FMath::Sin(PI*Leap)*Size2*High,Size2,Size2,bHigh?-34.+428.*Leap:-34.+68.*Leap,C); }
            Stamp(Dash::Thin,At.X,At.Y+Size2*.2,Size2*(.5+.7*FMath::Frac(Leap)),Size2*(.16+.2*FMath::Frac(Leap)),FLinearColor(1.f,1.f,1.f,float(.5*(1.-FMath::Frac(Leap)))));
        } else {
            // A pirate or a small boat. It greets him.
            if(Now1(Fish+i)) Pawn->Sounds.Click(Each.Sort==1?ESound::ship_bell:ESound::horn_small,.55);
            const double Hop=Since<.6?FMath::Sin(PI*Since/.6)*Size2*.3:0.;
            Mark(Each.Sort==1?Dash::Play::Pirate:Dash::Play::Boat,At.X,At.Y-Hop,Size2*1.1,Size2*1.1,(4.+(Since<1.2?12.*(1.2-Since):0.))*FMath::Sin(Now*(Since<1.2?9.:1.4)+i),Dusk);
            Toot(*this,At.X,At.Y,Fish+i);
        }
    }
    // Its head, its back and its tail go up and down one after the other, so that it swims. It is curious: when he points at it, it
    // comes up. When he clicks it, it dives, and comes up in another corner.
    {
        const double Big=FMath::Clamp(70.+V.Zoom*34.,96.,230.), T=Now*1.25, Since=Age(Monster);
        static bool bMoved=true;
        if(Now1(Monster)) { bMoved=false; Pawn->Sounds.Click(ESound::dino_snort,.5,.7); Pawn->Sounds.Click(ESound::dive_in,.6); }
        if(!bMoved && Since>.9) {
            // The next corner that can be seen from here, or else the same one.
            bMoved=true; for(int k=1;k<4;k++) { const int To=(Lair+k)%4; if(V.Shown(V.On(Lairs[To].X,Lairs[To].Y),-Big*.6) && FVector2D::Distance(Lairs[To],Lairs[Lair])>500.) { Lair=To; break; } }
            Pawn->Sounds.Click(ESound::surface_up,.5); Pawn->Sounds.Click(ESound::dino_burp,.35,.8);
        }
        const FVector2D At=V.On(Lairs[Lair].X+90.*FMath::Sin(Now*.11),Lairs[Lair].Y);
        const double Down=Since<.9?FMath::Clamp(Since/.7,0.,1.):Since<1.7?FMath::Clamp(1.-(Since-.9)/.6,0.,1.):0.;      // 1: all of it is under water
        if(V.Shown(At,Big*1.6)) {
            Spot(EAct::MapPoke,Monster,At.X,At.Y,Big*1.9,Big*1.1);
            const double Up=glass::Spring(glass::Id(470),Pointing && FVector2D::Distance(Pawn->Pointer,At)<Big*.9?1.:0.,120.,9.);
            const auto Bob=[&](double Shift) { return FMath::Sin(T-Shift)*Big*.045; };
            for(int i=0;i<4;i++) { const double Q=FMath::Frac(Now*.35+i*.25); Stamp(Dash::Thin,At.X+(i-1.6)*Big*.42,At.Y+Big*.36,Big*(.35+.5*Q),Big*(.08+.12*Q),FLinearColor(1.f,1.f,1.f,float(.45*(1.-Q)))); }
            const auto Piece=[&](Dash::Part P,double X,double Y,double A,double B,double Spin,double Late) {
                const double D=FMath::Clamp(Down*1.5-Late,0.,1.); if(D>=.99) return;
                FLinearColor C=Dusk; C.A=float(1.-D*D); Art(P,X,Y+Big*.5*D,A,B*(1.-.35*D),Spin,C);
            };
            Piece(Dash::Kaart::Tail,At.X-Big*1.02,At.Y+Big*.16+Bob(2.4),Big*.52,Big*.52,4.*FMath::Sin(T*1.6),.45);
            Piece(Dash::Kaart::Bump,At.X-Big*.60,At.Y+Big*.20+Bob(1.6),Big*.46,Big*.40,0.,.3);
            Piece(Dash::Kaart::Hump,At.X-Big*.10,At.Y+Big*.13+Bob(.8),Big*.62,Big*.54,0.,.15);
            Piece(Dash::Kaart::Monster,At.X+Big*.52,At.Y-Big*(.10+.08*Up)+Bob(0.),Big*(.98+.10*Up),Big*(1.08+.12*Up),2.5*FMath::Sin(T*.7)-4.*Up,0.);
            if(Since<1.9) for(int i=0;i<9;i++) {
                const double Q=FMath::Frac((Since>.9?Since-.9:Since)*1.3+i*.03), A=-PI*(.15+.7*i/8.); if((Since>.9?Since-.9:Since)>.75) break;
                Disc(At.X+Big*.3+FMath::Cos(A)*Big*.7*Q,At.Y+Big*.3+FMath::Sin(A)*Big*.9*Q+Big*.8*Q*Q,Big*.10*(1.-Q*.6),Ink(0xe6f7ff,float(.9*(1.-Q))));
            }
        }
    }
}

// The sky over the land: as many clouds as there are outside, and what falls out of them. Close by the clouds are gone, and only
// a little of the rain or the snow is left, so that everything can still be read.
void FSketch::MapSky(const FOver& V)
{
    using namespace maplife;
    const Weather& Sky=Pawn->Game.weather;
    const FLinearColor Dusk=FMath::Lerp(FLinearColor::White,FLinearColor(.45f,.50f,.78f),float(V.Night));
    const double Fog=FMath::Clamp((3.6-V.Zoom)/1.4,0.,1.)*V.Pop, Wet=Sky.rain, Cold=Sky.snow;
    FLines Drops{*this};
    if(Sky.mist>.03) for(int i=0;i<9;i++) {
        const double X=FMath::Frac(i*.377+Now*.006*(1.+i%3*.4))*1.3-.15, Y=FMath::Frac(i*.619);
        const FVector2D At(X*W,Y*H); if(V.Shown(At,W)) Stamp(Dash::Blur,At.X,At.Y,W*.55,H*.30,FLinearColor(.93f,.96f,1.f,float(.42*Sky.mist*V.Pop)));
    }
    if(Fog>.02) for(int i=0;i<18;i++) {
        const double Here=FMath::Clamp(7.+Sky.cover*12.-i,0.,1.); if(Here<=0.) continue;
        const double Span=chart::Wide+2400., X=FMath::Fmod(i*2741.+Now*(16.+i%3*5.)*(.7+Sky.wind),Span)-Span*.5, Y=chart::MiddleY+(FMath::Frac(i*.1393+.05)-.5)*(chart::High-1200.)+120.*FMath::Sin(Now*.05+i);
        const double Since=Age(Puff+i), Whole=Since<.45?1.-Since/.45:FMath::Clamp((Since-7.)/2.5,0.,1.);      // blown away, and slowly back again
        const FVector2D At=V.On(X,Y); const double Wide=(620.+i%3*190.)*V.Px*(1.+(Since<.45?.5*Since/.45:0.));
        if(!V.Shown(At,Wide*.6)) continue;
        if(Whole>.6) Spot(EAct::MapPoke,Puff+i,At.X,At.Y,Wide*.66,Wide*.34);
        if(Now1(Puff+i)) { Pawn->Sounds.Click(ESound::whoosh,.35,1.5); Pawn->Sounds.Click(ESound::bubbles,.25,1.3); }
        const double Alpha=Fog*Here*Whole*(.62+.28*FMath::Max(Sky.cover,Wet));
        // What falls out of it. A cloud that he pokes lets go of what it has.
        const double Pour=FMath::Max(Wet*Whole,Since<1.6?(1.6-Since)/1.6*(Cold>.2?0.:1.):0.), Flake=FMath::Max(Cold*Whole,Since<1.6 && Cold>.2?1.:0.);
        if(Pour>.04) for(int k=0;k<12;k++) {
            const double Q=FMath::Frac(Now*1.5+Dice(i,k)), Dx=(Dice(k,i+40)-.5)*Wide*.62; const FVector2D A(At.X+Dx-Wide*.05*Q,At.Y+Wide*(.10+.42*Q));
            const float Seen=float(Pour*Fog*Here*FMath::Sin(PI*Q)*.95); Drops.Add(A,A+FVector2D(-.03,.13)*Wide,FMath::Clamp(Wide*.012,1.6,3.4),Ink(0xe9f7ff,Seen*.25f),Ink(0x9fdcff,Seen));
        }
        if(Flake>.04) for(int k=0;k<9;k++) {
            const double Q=FMath::Frac(Now*.32+Dice(i,k)), Dx=(Dice(k,i+40)-.5)*Wide*.7+Wide*.05*FMath::Sin(Now*1.3+k); const double D=FMath::Clamp(Wide*(.022+.014*Dice(k,3)),4.,10.);
            Disc(At.X+Dx,At.Y+Wide*(.08+.50*Q),D,FLinearColor(1.f,1.f,1.f,float(Flake*Fog*Here*FMath::Sin(PI*Q)*.95)));
        }
        const Dash::Part P=i%2?Dash::Kaart::Cloud0:Dash::Kaart::Cloud1;
        if(Alpha<.02) continue;
        FLinearColor C=FMath::Lerp(FLinearColor::White,FLinearColor(.44f,.52f,.68f),float(FMath::Max(Wet*(Sky.now==Climate::Storm?1.:.72),FMath::Max(0.,Sky.cover-.55)*.5)))*Dusk; C.A=float(Alpha);
        Art(P,At.X+Wide*.07,At.Y+Wide*.17,Wide,Wide,0.,Ink(0x08204a,float(.32*Alpha))); Art(P,At.X,At.Y,Wide,Wide,0.,C);
    }
    // Close by: some drops and flakes that fall over the whole paper.
    const double Close=(1.-Fog)*V.Pop;
    if(Close>.02 && Wet>.05) for(int k=0;k<46;k++) {
        const double Q=FMath::Frac(Now*(1.1+.5*Dice(k,1))+Dice(k,2)); const FVector2D A(Dice(k,int(Now*(1.1+.5*Dice(k,1))+Dice(k,2))&63)*W,Q*(H+60.)-30.);
        if(V.Shown(A,0.)) Drops.Add(A,A+FVector2D(-4.,24.),2.,Ink(0xe9f7ff,0.f),Ink(0xcdeeff,float(.42*Wet*Close)));
    }
    if(Close>.02 && Cold>.05) for(int k=0;k<44;k++) {
        const double Q=FMath::Frac(Now*(.07+.05*Dice(k,1))+Dice(k,2)); const FVector2D A(FMath::Frac(Dice(k,5)+.03*FMath::Sin(Now*.7+k))*W,Q*(H+30.)-15.);
        if(V.Shown(A,0.)) Disc(A.X,A.Y,4.+4.*Dice(k,7),FLinearColor(1.f,1.f,1.f,float(.75*Cold*Close)));
    }
    Drops.Pour();
    // Lightning, where it strikes outside.
    if(Sky.flash>.02 && V.Open>.999) {
        const FVector2D At=V.On(Sky.boltX,Sky.boltY); const float A=float(FMath::Min(1.,Sky.flash*1.6));
        Rect(FLinearColor(.80f,.88f,1.f,.20f*A),0.,0.,W,H);
        if(V.Shown(At,0.)) {
            TArray<FVector2D> Way; for(int k=0;k<=7;k++) Way.Add(At+FVector2D(k==7?0.:(Dice(k,Sky.bolts)-.5)*52.,-(7-k)*26.));
            Stamp(Dash::Glow,At.X,At.Y-60.,300.,300.,Ink(0xbfe0ff,.8f*A)); Stroke(Way,12.,Ink(0x8fc4ff,.55f*A)); Stroke(Way,5.,Ink(0xffffff,A));
        }
    }
}

// Trains, ferries and planes: a click on one and it toots, and the map goes along with it until he drags the paper or chooses something else.
void FSketch::MapGuests(const FOver& V)
{
    using namespace maplife;
    if(V.Open<.999) return;
    auto& M=Pawn->Globe; const auto& G=Pawn->Game;
    FVector2D Led; bool bLed=false;
    const auto Guest=[&](int Which,double Wx,double Wy,double D,ESound Voice1,double Gain) {
        const FVector2D At=V.On(Wx,Wy); if(Which==M.Guest) { Led=FVector2D(Wx,Wy); bLed=true; }
        if(!V.Shown(At,20.)) return;
        const bool Over=Spot(EAct::MapPoke,Which,At.X,At.Y,D,D);
        if(Now1(Which)) { Pawn->Sounds.Click(Voice1,Gain); if(M.Guest==Which) M.Caught=Which; else { M.Guest=Which; Led=FVector2D(Wx,Wy); bLed=true; if(M.ZoomAim<4.8) M.ZoomAim=4.8; if(M.Pick!=-1) M.Pick=-1; } }
        if(Over || Which==M.Guest) Stamp(Dash::Thin,At.X,At.Y,D+6.+Beat*2.,D+6.+Beat*2.,Which==M.Guest?Lemon:White);
        Toot(*this,At.X,At.Y,Which);
    };
    for(int k=0;k<int(G.rail.trains.size());k++) { const RailPoint Q=RailAt(G.rail.trains[k].s-6.); Guest(Track+k,Q.x,Q.y,46.,ESound::train_horn,.45); }
    for(int j=0;j<Pawn->Flotilla.Num() && j<SeaCount;j++) if(const USceneComponent* C=Pawn->Flotilla[j]) {
        const Vessel Model=SeaTraffic(j,Pawn->LastClock).model; if(Model==Vessel::Runabout) continue;
        const FVector P=C->GetRelativeLocation()*.01; const bool bFerry=Model==Vessel::Ferry; Guest(Hull+j,P.X,P.Y,bFerry?44.:34.,bFerry?ESound::horn_boat:ESound::ship_bell,.5);
    }
    for(int j=0;j<Pawn->AirShow.Num() && j<40;j++) if(const USceneComponent* C=Pawn->AirShow[j]; C && C->IsVisible()) { const FVector P=C->GetComponentLocation()*.01; Guest(Wing+j,P.X,P.Y,38.,ESound::whoosh,.5); }
    if(M.Pick!=-1 || (M.bDrag && M.Moved>6.) || M.Open<1.) M.Guest=-1;
    if(M.Guest>=0 && !bLed) M.Guest=-1;
    if(M.Guest>=0) M.Aim=Led;
}

// While the map goes along with one of them: a big button to go there himself. A second click on the thing does the same.
void FSketch::MapInvite()
{
    using namespace maplife;
    const int Which=Pawn->Globe.Guest; const bool bTrack=Which<Wing, bWing=!bTrack && Which<Hull;
    const double Y=H-62., Hop=Beat*3.;
    const bool Over=Spot(EAct::MapPoke,Which,X0,Y,420.,96.); const double K=Lift(EAct::MapPoke,Which,Over,.05);
    Soft(X0,Y,410.*K,90.*K,44.); Plate(X0,Y,410.*K+8.,90.*K+8.,White,46.); Plate(X0,Y,410.*K,90.*K,Over?Ink(0xffe763):Lemon,42.); Shine(X0,Y,410.*K,90.*K,42.);
    Mark(bTrack?Dash::Play::Train:bWing?Dash::Play::Plane:Dash::Play::Boat,X0-138.,Y-10.,112.+Hop,104.+Hop,4.*FMath::Sin(Now*3.));
    Label(bTrack?TEXT("Instappen!"):bWing?TEXT("Vlieg mee!"):TEXT("Vaar mee!"),X0+18.,Y-1.,34.,Navy,true,200.);
    Key(Pad?TEXT("A"):TEXT("Enter"),X0+160.,Y,32.);
}

void AIslandPilot::CatchGuest(int Which)
{
    using namespace maplife;
    if(Contest.Active()) Contest.Quit(Game);
    // Where it is and where it goes, as the picture shows it.
    const auto Seen=[&](const USceneComponent* C,double Speed) { const FVector P=C->GetComponentLocation()*.01; Pose Q; Q.x=P.X; Q.y=P.Y; Q.z=P.Z; Q.yaw=FMath::DegreesToRadians(C->GetComponentRotation().Yaw); Q.speed=Speed; return Q; };
    bool bDone=false;
    if(Which>=Track && Which<Wing) bDone=Game.Catch(Which-Track);
    else if(Which>=Wing && Which<Wing+40) { const int j=Which-Wing; if(AirShow.IsValidIndex(j) && AirShow[j] && j<AirCount) bDone=Game.Escort(Seen(AirShow[j],AirTraffic(j,LastClock).pose.speed),true); }
    else if(Which>=Hull) { const int j=Which-Hull; if(Flotilla.IsValidIndex(j) && Flotilla[j] && j<SeaCount) bDone=Game.Escort(Seen(Flotilla[j],SeaTraffic(j,LastClock).pose.speed),false); }
    ButtonAge=0.;
    if(!bDone) { Sounds.Click(ESound::boing,.4); return; }
    Globe.Guest=-1; bMap=false; Lore.bPin=false;
    Arrive();
}

// The window at the top: the sun goes from left to right through it, and at night the moon. A click on it and it is the next part of
// the day; a click on the weather beside it and it rains, snows or clears up. The key stands beside each.
void FSketch::MapWindow(double X,double Y)
{
    using namespace maplife;
    const Weather& Sky=Pawn->Game.weather;
    const double Sun=Sky.Sun(), Dark=Sky.Night(), Red=FMath::Clamp(1.-FMath::Abs(Sun-.05)/.30,0.,1.);
    const FLinearColor Day=FMath::Lerp(Ink(0x58b4ff),Ink(0x8b9bb5),float(FMath::Clamp(Sky.cover*1.2-.35,0.,.85))), Air=FMath::Lerp(FMath::Lerp(Day,Ink(0xff9a55),float(Red*.8)),Ink(0x14245c),float(Dark));
    const double A=214., B=58., Bx=X-38.;
    {
        const bool Over=Spot(EAct::Clock,0,Bx,Y,A,B+8.); const double K=Lift(EAct::Clock,0,Over,.05);
        Plate(Bx,Y,A*K+7.,B*K+7.,Over?Lemon:White,30.); Card(Bx,Y,A*K,B*K,Air,27.);
        if(Dark>.05) for(int i=0;i<9;i++) Disc(Bx-A*.44+A*.88*Dice(i,11),Y-B*.36+B*.62*Dice(i,23),2.2+1.6*Dice(i,5),Ink(0xfff6cf,float(Dark*(.55+.45*FMath::Sin(Now*2.+i*2.3)))));
        // After the rain the bow stands here in the little sky. It used to hang over the whole map, half a screen wide, and hid the places he wanted to click on.
        if(Sky.bow>.03) Mark(Dash::Play::Rainbow,Bx,Y+4.,92.,50.,0.,FLinearColor(1.f,1.f,1.f,float(.92*Sky.bow)),true);
        // Its way: up on the left, down on the right.
        constexpr double Rise=6.25, Set=18.75; const bool bSun=Sky.hour>=Rise-.4 && Sky.hour<=Set+.4;
        const double T=bSun?FMath::Clamp((Sky.hour-Rise)/(Set-Rise),0.,1.):FMath::Clamp((Sky.hour>Set?Sky.hour-Set:Sky.hour+24.-Set)/(24.-Set+Rise),0.,1.);
        const auto Way=[&](double Q) { return FVector2D(Bx+(Q-.5)*A*.74,Y+13.-25.*FMath::Sin(PI*Q)); };
        for(int i=0;i<=8;i++) { const FVector2D P=Way(i/8.); Disc(P.X,P.Y,4.,FLinearColor(1.f,1.f,1.f,.55f)); }
        const FVector2D At=Way(T); if(bSun) Stamp(Dash::Glow,At.X,At.Y,118.,118.,Ink(0xffe27a,.75f));
        Mark(bSun?Dash::Play::Sun:Dash::Play::Moon,At.X,At.Y,56.+Beat*1.5,56.+Beat*1.5,bSun?Now*9.:0.);
        if(!Pad) Key(TEXT("N"),Bx-A*.5+4.,Y+B*.5-4.,26.);
    }
    {
        const Dash::Part Signs[]={Dash::Play::Sun,Dash::Play::Cloud,Dash::Play::Rain,Dash::Play::Storm,Dash::Play::Mist,Dash::Play::Snow};
        const int Which=FMath::Clamp(int(Sky.now),0,5); const double Cx=X+116., New=glass::Since(glass::Id(472),Which), Hop=New<.5?.3*FMath::Sin(PI*New/.5):0.;
        const bool Over=Spot(EAct::Weather,0,Cx,Y,72.,72.); const double K=Lift(EAct::Weather,0,Over,.10)*(1.+Hop);
        Coin(Cx,Y,70.*K,Over?Lemon:White); Disc(Cx,Y,62.*K,Ink(0x5aa8ff)); Mark(Which==0 && Dark>.5?Dash::Play::Moon:Signs[Which],Cx,Y-2.,62.*K,60.*K,3.*FMath::Sin(Now*1.7));
        if(!Pad) Key(TEXT("T"),Cx-25.,Y+B*.5-4.,26.);
    }
}
