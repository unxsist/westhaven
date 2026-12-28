// Playing together, on the glass: the button with the faces, who is where, an arrow to everybody he cannot see, the invitation, and
// the screen on which he picks a friend to go to. Pictures only; the words under them are for whoever reads along.
#include "IslandSamenGame.h"
#include "IslandPaint.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "Camera/CameraComponent.h"

using namespace island;

namespace samenscreen
{
uint32 Tone(uint8 Slot) { return samen::Colours[Slot%samen::Most]; }
}
using namespace samenscreen;

// A child as a round picture: his colour round it, his own skin, hair and hat. Drawn, so that it fits whatever he chose.
void FSketch::Kid(const samen::Face& F,int Slot,double X,double Y,double D,double Alpha,bool bAsleep) const
{
    using EDye=AIslandPilot::EDye;
    const auto Dyed=[&](EDye List,int Index) { return Ink(AIslandPilot::Dye(List,Index),float(Alpha)); };
    const FLinearColor Skin=Dyed(EDye::Skin,F.skin), Hair=Dyed(EDye::Hair,F.hair), Dark=Ink(0x2a1c1c,float(Alpha));
    Stamp(Dash::Blur,X,Y+4.,D*1.42,D*1.42,Ink(0x030c24,float(.6*Alpha)));
    Disc(X,Y,D+7.,Faded(White,Alpha)); Disc(X,Y,D,Faded(Ink(Tone(uint8(Slot))),Alpha));
    const double U=D*.01, Cy=Y+7.*U;
    // A closed shape round a middle: `Edge` gives its points.
    const auto Shape=[&](TArray<FVector2D> P,FLinearColor C) {
        TArray<FCanvasUVTri> List; FVector2D Mid=FVector2D::ZeroVector; for(const auto& A:P) Mid+=A/P.Num();
        for(int i=0;i<P.Num();i++) {
            FCanvasUVTri T; T.V0_Pos=Mid*S; T.V1_Pos=P[i]*S; T.V2_Pos=P[(i+1)%P.Num()]*S; T.V0_UV=T.V1_UV=T.V2_UV=FVector2D(.5,.5); T.V0_Color=T.V1_Color=T.V2_Color=C; List.Add(T);
        }
        Triangles(List,nullptr);
    };
    // 0 short, 1 curly, 2 spiky, 3 wavy, 4 ponytail, 5 plaits, 6 afro, 7 buzz, 8 bob. Behind the face first.
    const int Sort=F.head;
    if(Sort==6) { Disc(X,Cy-9.*U,78.*U,Hair); }
    if(Sort==3 || Sort==8) { Plate(X,Cy-3.*U,(Sort==8?67.:64.)*U,(Sort==8?46.:54.)*U,Hair,(Sort==8?7.:14.)*U); Disc(X,Cy-8.*U,62.*U,Hair); }
    if(Sort==4) { Disc(X+27.*U,Cy-17.*U,22.*U,Hair); Disc(X+33.*U,Cy-4.*U,17.*U,Hair); }
    if(Sort==5) for(double Side:{-1.,1.}) for(int k=0;k<3;k++) Disc(X+Side*(29.+k*1.5)*U,Cy+(4.+k*11.)*U,(15.-k*2.)*U,Hair);
    for(double Side:{-1.,1.}) Disc(X+Side*27.5*U,Cy+4.*U,11.*U,Skin);
    Disc(X,Cy,56.*U,Skin);
    // The hair over his forehead.
    {
        TArray<FVector2D> P;
        const double R=(Sort==7?28.6:30.5)*U, Low=(Sort==7?-15.:Sort==1 || Sort==6?-10.:-9.)*U;
        for(int i=0;i<=24;i++) {
            const double A=PI*(1.+i/24.), Bump=Sort==1 || Sort==6?1.+.07*FMath::Abs(FMath::Sin(i*PI/3.)):Sort==2 && F.hat==0?1.+.27*FMath::Abs(1.-FMath::Fmod((i+2)*.5,2.)):1.;
            P.Add(FVector2D(X+R*FMath::Cos(A)*Bump,Cy+Low*.35+R*FMath::Sin(A)*Bump));
        }
        // And along it: a parting, or a straight fringe.
        const int N=8; for(int i=0;i<=N;i++) { const double T=double(i)/N; const double Dip=Sort==8 || Sort==5?3.*U:Sort==0 || Sort==3 || Sort==4?9.*U*FMath::Sin(T*PI*.9):3.*U*FMath::Abs(FMath::Sin(T*PI*2.5)); P.Add(FVector2D(X+R*(1.-2.*T)*.98,Cy+Low-Dip+4.*U)); }
        Shape(P,Hair);
    }
    if(F.hat>0) {
        const FLinearColor Cap=F.hatTint?Dyed(EDye::Hat,F.hatTint):Ink(F.hat==5?0xffc21a:F.hat==10?0xd8283a:F.hat==9?0x24262c:F.hat==7?0xc8281e:F.hat==8?0xf4f6fa:0x2f6ff0,float(Alpha));
        TArray<FVector2D> P;
        if(F.hat==5) { const double B=Cy-14.*U; P={{X-24.*U,B},{X-27.*U,B-22.*U},{X-13.*U,B-11.*U},{X,B-26.*U},{X+13.*U,B-11.*U},{X+27.*U,B-22.*U},{X+24.*U,B}}; }
        else for(int i=0;i<=18;i++) { const double A=PI*(1.+i/18.); P.Add(FVector2D(X+32.*U*FMath::Cos(A),Cy-10.*U+(F.hat==10?34.:27.)*U*FMath::Sin(A))); }
        Shape(P,Cap);
        if(F.hat==10) { Plate(X,Cy-11.*U,68.*U,11.*U,Faded(White,Alpha),5.*U); Disc(X+20.*U,Cy-37.*U,13.*U,Faded(White,Alpha)); }
        else if(F.hat!=5) Plate(X+(F.hat==1?9.*U:0.),Cy-10.*U,(F.hat==1?66.:64.)*U,7.*U,Faded(Mixed(Cap,Navy,.35),Alpha),3.5*U);
    }
    // His eyes blink now and then, and he smiles.
    const bool Shut=bAsleep || FMath::Frac(Now*.31+Slot*.37)<.045;
    for(double Side:{-1.,1.}) {
        const double Ex=X+Side*10.5*U, Ey=Cy+4.*U;
        if(Shut) Plate(Ex,Ey,9.*U,2.4*U,Dark,1.2*U); else { Plate(Ex,Ey,7.4*U,10.*U,Dark,3.7*U); Disc(Ex+1.4*U,Ey-2.6*U,3.2*U,Faded(White,Alpha)); }
        Disc(X+Side*17.*U,Cy+12.*U,9.*U,Ink(0xff7a6a,float(.42*Alpha)));
    }
    TArray<FVector2D> Smile; for(int i=0;i<=8;i++) { const double A=PI*(.18+.64*i/8.); Smile.Add(FVector2D(X+10.*U*FMath::Cos(A),Cy+9.5*U+7.5*U*FMath::Sin(A))); }
    Stroke(Smile,FMath::Max(1.6,2.8*U),Dark);
    Stamp(Dash::Halo,X,Y,D+7.,D+7.,Faded(White,Alpha));
}

void FSketch::Gamepad(double X,double Y,double D,double Alpha) const
{
    const FLinearColor Body=Ink(0xf4f6fa,float(Alpha)), Dark=Ink(0x24407a,float(Alpha));
    for(double Side:{-1.,1.}) { Disc(X+Side*D*.34,Y+D*.10,D*.40,Body); Disc(X+Side*D*.38,Y+D*.22,D*.26,Body); }
    Plate(X,Y,D*.86,D*.44,Body,D*.20);
    Plate(X-D*.24,Y-D*.04,D*.20,D*.068,Dark,D*.02); Plate(X-D*.24,Y-D*.04,D*.068,D*.20,Dark,D*.02);
    const uint32 Tint[]={0x36d06b,0xff5031,0x2f7df2,0xffc21a};
    for(int i=0;i<4;i++) Disc(X+D*(.24+(i==1?.08:i==2?-.08:0.)),Y+D*(-.04+(i==0?.08:i==3?-.08:0.)),D*.075,Ink(Tint[i],float(Alpha)));
    for(double Side:{-1.,1.}) Disc(X+Side*D*.11,Y+D*.12,D*.14,Dark);
}

// Two on one sofa, before a screen in two halves.
void FSketch::Sofa(double X,double Y,double A) const
{
    const FLinearColor Cloth=Ink(0xe0483c), Deep=Ink(0xb8332e), Light=Ink(0xf46a58);
    const double U=A*.01, Hop=1.2*U*Beat;
    Soft(X,Y+6.*U,92.*U,62.*U,14.*U);
    Plate(X,Y+4.*U,84.*U,46.*U,Deep,12.*U); Plate(X-20.5*U,Y+2.*U,40.*U,40.*U,Cloth,10.*U); Plate(X+20.5*U,Y+2.*U,40.*U,40.*U,Cloth,10.*U);
    samen::Face Dad; Dad.head=0; Dad.hair=2; Dad.top=4;
    const samen::Face Son=Pawn->Samen?Pawn->Samen->Link.face:samen::Face();
    Kid(Son,0,X-20.*U,Y-13.*U+Hop,27.*U); Kid(Dad,1,X+20.*U,Y-17.*U-Hop,33.*U);
    Plate(X,Y+25.*U,88.*U,16.*U,Light,8.*U);
    for(double Side:{-1.,1.}) Plate(X+Side*43.*U,Y+15.*U,13.*U,34.*U,Cloth,6.5*U);
    Mark(Dash::Play::MouseLeft,X-20.*U,Y+15.*U,13.*U,17.*U); Gamepad(X+20.*U,Y+15.*U,21.*U);
}

// Whether the button stands there without a key of its own: the pause screen makes room for it.
bool FSketch::SamenShown() const
{
    if(!Pawn->Samen) return false;
    const auto& L=Pawn->Samen->Link; FString Program;
    return L.In() || L.found.here || L.Wants() || (!bank::On() && bank::Starter(Program));
}

// The button: bright with the faces of whoever is there, and calm when nobody is.
void FSketch::SamenButton(double X,double Y,double A,double B,bool bKey) const
{
    if(!Pawn->Samen) return;
    const auto& L=Pawn->Samen->Link;
    const bool In=L.In(), Here=L.found.here && L.found.fits, Odd=L.found.here && !L.found.fits, Asks=L.Wants() && !In;
    // Nobody there to play with: then there is no button either, and everything is as it always was.
    const uint32 Me=glass::Id(822,bKey?1:0);
    FString Program;
    const bool bSofa=!In && !L.found.here && !L.Wants() && !bank::On() && !bKey && bank::Starter(Program);
    if(!In && !L.found.here && !L.Wants() && !bSofa) { glass::Slide(Me,0.,40.,0.); return; }
    const double Come1=FMath::SmoothStep(0.,1.,glass::Slide(Me,1.,7.,0.));
    const bool Over=Spot(EAct::Samen,0,X,Y,A,B);
    const double K=Lift(EAct::Samen,0,Over,.045)*(.6+.4*Come1);
    const bool bBig=A>=240.;                                       // one of the five in the pause: there it looks like its neighbours
    const FLinearColor Color=In?(bBig?Ink(0x1f93b8):Ink(0x2fae5b)):Here || Asks?Ink(0xf0820f):bBig?Ink(0x1f93b8):Ink(0x4c6ea6);
    const double Round=bBig?32.:26.;
    Soft(X,Y,A*K,B*K,Round+2.); Plate(X,Y,A*K+8.,B*K+8.,Over?Lemon:White,Round+4.); Plate(X,Y,A*K,B*K,Color,Round); Shine(X,Y,A*K,B*K,Round);
    TArray<TPair<int,samen::Face>> Kids;
    if(In) { for(int i=0;i<samen::Most;i++) if(L.friends[size_t(i)].here) Kids.Add({i,L.friends[size_t(i)].face}); }
    else if(Here) { for(int i=0;i<samen::Most;i++) if(L.found.mask>>i&1) Kids.Add({i,L.found.faces[size_t(i)]}); }
    const int All=FMath::Min(Kids.Num(),3); const double Hop=1.5*Beat;
    const double Mid=Y-B*.09, D=FMath::Min(B*.52,A*(All>1?.36:.42));
    if(bSofa) Sofa(X,Mid,B*.80);
    else if(Odd) { Mark(Dash::Play::Again,X,Mid,D*1.1,D*1.1,Now*40.); }                              // another version: that one has to be renewed first
    else {
        // He himself, and next to him whoever is there; or an empty place for a friend.
        const double Step=D*(All>1?.62:.86), From=X-Step*FMath::Max(1,All)*.5;
        for(int i=All-1;i>=0;i--) Kid(Kids[i].Value,Kids[i].Key,From+Step*(i+1),Mid+(i%2?1.:-1.)*Hop,D*.94);
        if(!All) {
            const double T=Asks?FMath::Frac(Now*.9):0.;
            Disc(From+Step,Mid,D,FLinearColor(1.f,1.f,1.f,.26f)); if(Asks) Stamp(Dash::Ring,From+Step,Mid,D*(1.+.7*T),D*(1.+.7*T),Faded(Lemon,1.-T)); else Label(TEXT("?"),From+Step,Mid,D*.6,Faded(White,.85),true);
        }
        Kid(L.face,In?L.slot:0,From,Mid-Hop,D);
    }
    if(bBig) Label(TEXT("Samen"),X,Y+B*K*.5-25.,21.,White,true,A-24.); else Label(TEXT("Samen"),X,Y+B*K*.5-15.,16.,White,false,A-20.);
    if(In) Stamp(Dash::Tick,X+A*.40,Y-B*.30,34.,34.,Mint);
    if(bKey && !Pad) Key(TEXT("U"),X-A*K*.5+22.,Y-B*K*.5+20.,30.);
}

// The picture of a game, and its name for whoever reads along.
Dash::Part FSketch::FunPicture(int Sort1) const { return Sort1==int(samen::Fun::Tag)?Dash::Play::Hand:Sort1==int(samen::Fun::Hide)?Dash::Play::Look:Sort1==int(samen::Fun::Dash)?Dash::Play::Sprint:Sort1==int(samen::Fun::Fight)?(Pawn->Game.weather.white>.4?Dash::Play::Snow:Dash::Play::Drop):Dash::Play::Ball; }
const TCHAR* FSketch::FunWord(int Sort1) const { return Sort1==int(samen::Fun::Tag)?TEXT("Tikkertje?"):Sort1==int(samen::Fun::Hide)?TEXT("Verstoppen?"):Sort1==int(samen::Fun::Dash)?TEXT("Wie eerst?"):Sort1==int(samen::Fun::Fight)?(Pawn->Game.weather.white>.4?TEXT("Sneeuwballen?"):TEXT("Waterballonnen?")):TEXT("Voetbal?"); }

// Over their heads and along the edge of the picture while he plays.
void FSketch::SamenHeads() const
{
    if(!Pawn->Samen) return;
    const FSamen& M=*Pawn->Samen; const auto& L=M.Link;
    if(L.In()) {
        const FVector Eye=Pawn->Camera->GetComponentLocation(), Ahead=Pawn->Camera->GetForwardVector();
        TArray<double,TInlineAllocator<8>> Lined[2];
        for(int i=0;i<samen::Most;i++) {
            const auto& B=M.Buddies[i];
            if(!B.bHere || !B.bKnown || (B.Now.mode==samen::Mode::Guest && int(B.Now.host)==L.slot)) continue;
            if(Pawn->Game.company.host==i || Pawn->SamenSecret(i)) continue;
            const auto& N=B.Now;
            const bool bDrives=N.mode==samen::Mode::Ride;
            const double Maat=bDrives?1.:Pawn->Game.klein.Van(i), Bij=Maat>1.?Maat:Maat<.5?.3:1.;            // over the head of a giant, just over a mouse; and close by is further away with the one, nearer with the other
            const double Up=bDrives?FMath::Clamp(ModelAt(N.model).length*.34,1.5,6.)+.7:Maat>1.?1.55*Maat+.2:Maat<1.?1.32*Maat+.43:1.75, Far=FVector::Dist(B.Real*100.,Eye)*.01;
            const FVector At=(B.Real+FVector(0.,0.,Up))*100.;
            const bool Front=FVector::DotProduct(At-Eye,Ahead)>30.;
            const FVector Flat=Front?Canvas->Project(At):FVector::ZeroVector; const FVector2D P(Flat.X/S,Flat.Y/S);
            const bool Seen=Front && P.X>50. && P.X<W-50. && P.Y>46. && P.Y<H-60.;
            const double Shown=glass::Slide(glass::Id(810,i),Seen?1.:0.,10.,Seen?1.:0.);
            const bool Asleep=(N.flags&samen::Flag::Menu)!=0;
            if(Seen) {
                // Close by he sees him anyway: then it steps back.
                const double Alpha=B.Waves>0.?Shown:FMath::SmoothStep(5.,11.,Far/Bij)*Shown;
                if(Alpha<.03) continue;
                const double D=FMath::Clamp(50.-Far*.03,34.,48.), Y=P.Y-D*.62;
                Stamp(Dash::Nav,P.X,Y+D*.60,16.,16.,Faded(White,Alpha),180.);
                Kid(B.Face,i,P.X,Y,D,Alpha,Asleep);
                if(B.Waves>0.) { const double K=FMath::Min(1.,B.Waves*3.)*FMath::Min(1.,(3.-B.Waves)*8.); Mark(Dash::Play::Hand,P.X+D*.72,Y-D*.18,46.*K,46.*K,20.*FMath::Sin(Now*11.)); }
                if(Far>90.) { const FString Range=Far<950.?FString::Printf(TEXT("%d M"),FMath::RoundToInt(Far/10.)*10):FString::Printf(TEXT("%.1f KM"),Far*.001); Card(P.X,Y-D*.5-15.,74.,21.,Faded(White,.95*Alpha),10.); Label(Range,P.X,Y-D*.5-15.5,13.,Faded(Navy,Alpha),true,66.); }
            } else {
                // Out of the picture: he waits at the edge, on the side where he is.
                const double Way=FMath::Atan2(N.y-Pawn->Game.Player().y,N.x-Pawn->Game.Player().x)-Pawn->ViewYaw;
                const double Side=FMath::Sin(Way), Back=FMath::Cos(Way);
                // Never on the pause button (left) or on the picture of the other ride (right), and never on another friend.
                const int Right=Side>=0.?1:0; const double X=Right?W-46.:46.; double Y=FMath::Clamp(H*.46-Back*H*.20,150.,H-(Right?346.:312.));
                for(int K=0;K<Lined[Right].Num();K++) if(FMath::Abs(Lined[Right][K]-Y)<48.) { Y=Lined[Right][K]-50.; K=-1; }
                Lined[Right].Add(Y);
                Kid(B.Face,i,X,Y,46.,1.,Asleep);
                if(B.Waves>0.) Mark(Dash::Play::Hand,X+(Side>=0.?-44.:44.),Y-4.,44.,44.,20.*FMath::Sin(Now*11.));
                const double Turn=Side>=0.?0.:180.; Stamp(Dash::Nav,X+(Side>=0.?1.:-1.)*(31.+2.*Beat),Y,22.,22.,Lemon,Turn+90.);
            }
        }
    }
    // What there is to tell, under one another on the right: his face and what is the matter.
    if(bank::On() && M.Swapped<3.2) {
        // They swapped: this is in your hands now.
        const double Pop=FMath::Min(glass::Spring(glass::Id(823),1.,260.,14.),1.15)*FMath::Clamp((3.2-M.Swapped)*4.,0.,1.);
        Disc(X0,H*.42,230.*Pop,Faded(Ink(0x173780),.9)); Stamp(Dash::Halo,X0,H*.42,230.*Pop,230.*Pop,Lemon);
        if(bank::Keys()) Mark(Dash::Play::Mouse,X0,H*.42,96.*Pop,130.*Pop); else Gamepad(X0,H*.42,150.*Pop);
    } else glass::Spring(glass::Id(823),0.,900.,60.);
    // Nobody can play here yet: there is no controller. What to do is a picture: the plug goes in, or the round button wakes it up.
    if(bank::On() && !bank::Keys()) {
        static const bool bRobot=[] { int Is=0; return FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Is); }();      // in a film the machine plays, and nobody holds anything
        const bool bHas=bank::Pads() || bRobot; static double Lacks=0.; Lacks=bHas?0.:Lacks+Dt;
        const double Asks=glass::Slide(glass::Id(824),Lacks>2.5?1.:0.,7.,0.);
        if(Asks>.02) {
            const double Yc=H*.40-26.*(1.-Asks), T=FMath::Frac(Now*.42), In1=FMath::SmoothStep(.10,.45,T)*(1.-FMath::SmoothStep(.92,1.,T)), Lit=FMath::SmoothStep(.45,.52,T)*(1.-FMath::SmoothStep(.92,1.,T));
            Card(X0,Yc,430.,270.,Faded(Ink(0x173780),.95*Asks),46.);
            if(Lit>.02) Stamp(Dash::Glow,X0-70.,Yc-14.,300.,260.,Faded(Lemon,.55*Lit*Asks));
            Gamepad(X0-70.,Yc-14.+2.*Lit*FMath::Sin(Now*40.),190.,Asks);
            // The plug with its cable, from the right.
            const double Px=X0+150.-46.*In1, Py=Yc-54.;
            Rect(Faded(White,.8*Asks),Px+22.,Py-4.,X0+214.-Px-22.,8.); Plate(Px,Py,46.,30.,Faded(White,Asks),8.); Rect(Faded(Ink(0xc9d6ea),Asks),Px-39.,Py-9.,17.,18.);
            // Or the round button in the middle.
            Disc(X0+136.,Yc+34.,54.+4.*Beat,Faded(Lemon,Asks)); Gamepad(X0+136.,Yc+33.,38.,Asks); Stamp(Dash::Ring,X0+136.,Yc+34.,60.+34.*FMath::Frac(Now*.9),60.+34.*FMath::Frac(Now*.9),Faded(Lemon,Asks*(1.-FMath::Frac(Now*.9))));
            Label(TEXT("Zet de controller aan"),X0,Yc+104.,25.,Faded(White,Asks),true,380.);
        }
        const double Got=glass::Since(glass::Id(825),bHas?1:0);
        if(bHas && !bRobot && Got<1.6 && Now>4.) { const double Pop=1.+.3*FMath::Exp(-Got*8.), Alpha=FMath::Clamp((1.6-Got)*3.,0.,1.); Disc(X0,H*.40,170.*Pop,Faded(Grass,.92*Alpha)); Gamepad(X0,H*.40,112.*Pop,Alpha); Stamp(Dash::Tick,X0+58.,H*.40+50.,56.,56.,Faded(White,Alpha)); }
    }
    // Another program makes a mouse of the same controller: that is said once, for a quarter of a minute, to whoever holds it (and to whoever plays by himself as well).
    if(bank::Sony() && (!bank::On() || !bank::Keys())) {
        static double Told=0.; const int Other=bank::Helper(); if(Other && Told<15.) Told+=Dt;
        const double Up=glass::Slide(glass::Id(826),Other && Told<15.?1.:0.,6.,0.);
        if(Up>.02) { Card(X0,H*.66,620.,92.,Faded(Ink(0x173780),.95*Up),40.); Gamepad(X0-256.,H*.66-2.,70.,Up); Label(Other==1?TEXT("Steam gebruikt de controller ook."):TEXT("DS4Windows gebruikt de controller ook."),X0+40.,H*.66-16.,22.,Faded(White,Up),false,480.); Label(TEXT("Sluit dat programma straks even af."),X0+40.,H*.66+17.,19.,Faded(Lemon,Up),false,480.); }
    }
    double Y=196.;
    for(int i=0;i<M.Notes.Num();i++) {
        const auto& N=M.Notes[i];
        const double In=FMath::Clamp(N.Age*4.,0.,1.), Out=FMath::Clamp((N.Life-N.Age)*3.,0.,1.), Slip=(1.-FMath::SmoothStep(0.,1.,FMath::Min(In,Out)))*330., X=W-150.+Slip;
        const bool Self=N.Who<0; const samen::Face& F=Self?L.face:M.Buddies[N.Who].Face;
        const Dash::Part Picture=N.Sort==FSamen::Left?Dash::Play::StepOut:N.Sort==FSamen::Trouble?Dash::Play::Again:N.Sort==FSamen::Rides?Dash::Play::StepIn:N.Sort==FSamen::Asked1?Dash::Play::Horn:N.Sort==FSamen::Comes?Dash::Play::Go:N.Sort==FSamen::Wheel?Dash::Play::Wheel:Dash::Play::Hug;
        const TCHAR* Words=N.Sort==FSamen::Left?TEXT("Dag!"):N.Sort==FSamen::Trouble?TEXT("Nieuwe versie nodig"):N.Sort==FSamen::Rides?TEXT("Rijdt mee!"):N.Sort==FSamen::Asked1?TEXT("Geroepen"):N.Sort==FSamen::Comes?TEXT("Ik kom!"):N.Sort==FSamen::Wheel?TEXT("Gewisseld!"):N.Sort==FSamen::Came?TEXT("Doet mee!"):TEXT("Samen!");
        Card(X,Y,256.,70.,N.Sort==FSamen::Trouble?White:Glass,32.);
        if(N.Sort==FSamen::Trouble) Mark(Dash::Play::Gear,X-88.,Y,48.,48.,Now*40.); else Kid(F,Self?L.slot:N.Who,X-88.,Y,54.);
        Label(Words,X+6.,Y,19.,N.Sort==FSamen::Trouble?Navy:White,false,110.); Mark(Picture,X+98.,Y-3.,54.,54.,Beat*4.);
        Y+=80.;
    }
    // A friend calls him: one press and he is there.
    if(M.Invite.Who>=0) {
        const double Pop=glass::Spring(glass::Id(820),1.,300.,15.), By=H-150.;
        Card(X0,By,430.*Pop,84.,Lemon,40.);
        Kid(M.Buddies[M.Invite.Who].Face,M.Invite.Who,X0-158.,By,66.+3.*Beat);
        const int Ask=M.Invite.What;
        if(Ask==FSamen::Mission) {
            // Who asks for something: her face, and the star that they both get.
            const int Of=FMath::Clamp(M.Duet.offer,0,int(Quests().size())-1); Face(Quests()[size_t(Of)].giver,X0-84.,By-2.,58.,Ink(0xffc27a)); Mark(Dash::Play::Star,X0+74.,By-2.,50.+4.*Beat,50.+4.*Beat,8.*Beat); Label(TEXT("Samen?"),X0+4.,By,26.,Navy,true,96.);
        } else { Mark(Ask>=2?FunPicture(Ask-2):Ask<0?Dash::Play::Wheel:Ask?Dash::Play::Flag:Dash::Play::Go,X0-84.,By-2.,56.,56.,Ask<0?20.*FMath::Sin(Now*4.):0.); Label(Ask>=2?FunWord(Ask-2):Ask<0?TEXT("Mag ik?"):Ask?TEXT("Racen?"):TEXT("Kom je?"),X0+18.,By,26.,Navy,true,140.); }
        Key(Pad?TEXT("Samen"):TEXT("U"),X0+150.,By,Pad?34.:46.);
        Spot(EAct::Samen,0,X0,By,430.,84.);
    } else glass::Spring(glass::Id(820),0.,900.,60.);
    // He is not in, and somebody plays: the button by itself, in the corner, for as long as he stands still.
    if(!L.In() && L.found.here && L.found.fits && L.found.mask && !L.Wants()) {
        const double Up=glass::Slide(glass::Id(821),bCalm?1.:0.,5.,0.);
        if(Up>.02) SamenButton(W-104.+240.*(1.-Up),H-150.,150.,124.,true);
    }
}

// Everybody on the map: his face where he is. `Click` makes it a button that brings him there.
void FSketch::SamenPins(TFunctionRef<FVector2D(double,double)> On,double D,bool Click) const
{
    if(!Pawn->Samen || !Pawn->Samen->Link.In()) return;
    const FSamen& M=*Pawn->Samen;
    for(int i=0;i<samen::Most;i++) {
        const auto& B=M.Buddies[i];
        if(!B.bHere || !B.bKnown || Pawn->SamenSecret(i)) continue;
        const FVector2D At=On(B.Real.X,B.Real.Y);
        if(At.X<-60. || At.Y<-60. || At.X>W+60. || At.Y>H+60.) continue;
        const bool Over=Click && Spot(EAct::SamenGo,i,At.X,At.Y,D+14.,D+14.);
        const double K=Click?Lift(EAct::SamenGo,i,Over,.14):1., T=FMath::Frac(Now*.7+i*.21);
        if(Click) Stamp(Dash::Ring,At.X,At.Y,D+46.*T,D+46.*T,Ink(Tone(uint8(i)),float(.9*(1.-T))));
        Kid(B.Face,i,At.X,At.Y-2.,D*K,1.,(B.Now.flags&samen::Flag::Menu)!=0);
        if(Over) { Card(At.X,At.Y+D*.5+26.,150.,38.,Lemon,19.); Mark(Dash::Play::Go,At.X-46.,At.Y+D*.5+25.,34.,34.); Label(TEXT("Erheen!"),At.X+16.,At.Y+D*.5+25.,17.,Navy); }
    }
}

// The screen with all of them: big faces, and under each two things to do.
void FSketch::SamenBoard()
{
    if(!Pawn->Samen) return;
    const FSamen& M=*Pawn->Samen; const auto& L=M.Link;
    if(M.Book.bOpen) { SamenPages(); return; }
    const double Open=glass::Slide(glass::Id(830),1.,9.,0.);
    Rect(Ink(0x041335,float(.62*Open)),0.,0.,W,H); Stamp(Dash::Glow,X0,H*.42,W*1.1,H*1.5,Ink(0x2f7df2,float(.34*Open)));
    Shout(TEXT("SAMEN"),X0,70.,58.,Lemon,500.);
    Action(Pad?TEXT("B"):TEXT("Esc"),TEXT("Terug"),W-119.,58.,177.,White,EAct::Back);
    if(Pawn->SamenDeeds.All()) {
        // The book of what they did together.
        const bool Over=Spot(EAct::SamenBook,0,96.,70.,150.,104.); const double K=Lift(EAct::SamenBook,0,Over,.06), Nods=Pawn->SamenDeeds.fresh?4.*Beat:0.;
        Card(96.,70.,146.*K,100.*K,Over?Ink(0xffe763):Ink(0x7a3b1d),20.); for(int s=0;s<2;s++) Card(96.+(s?1.:-1.)*32.*K,70.,60.*K,82.*K,Ink(0xfff7e3),8.);
        Mark(Dash::Play::Hug,64.,66.-Nods,48.,48.); Mark(Dash::Play::Star,128.,66.-Nods,44.,44.); if(Pawn->SamenDeeds.fresh) { Disc(162.,26.,34.+3.*Beat,Ink(0xff4d5e)); Label(TEXT("!"),162.,26.,22.,White,true); }
    }
    TArray<int> Who; for(int i=0;i<samen::Most;i++) if(M.Buddies[i].bHere) Who.Add(i);
    // Half a screen is as good as square: then the games lie in two rows of big pictures, and the rest in one line under them.
    const bool bTall=H>940.;
    const double Y=H*(bTall?.335:.44);
    if(!L.In()) {
        // Nobody else in the house: two on the sofa, side by side on this screen. Whoever comes along stands in the row; one press on his face.
        const double K1=FMath::Clamp(H/900.,.8,1.3), B1=FMath::Min(330.,H*.36); const bool Over=Spot(EAct::Sofa,0,X0,H*.36,B1*1.5,B1*1.1); const double K=Lift(EAct::Sofa,0,Over,.03);
        Card(X0,H*.36,B1*1.5*K,B1*1.12*K,Over?Ink(0x2456c8,.98f):Ink(0x173780,.96f),44.); Sofa(X0,H*.36-4.,B1*K);
        if(Pawn->Erbij) ErbijRij(*Pawn->Erbij,X0,H*.36+B1*.56+104.*K1,K1*FMath::Min(1.,(W-60.)/((Pawn->Erbij->Cards.size()+1.)*126.*K1+80.)));
        Finger(); return;
    }
    if(!Who.Num()) {
        // Alone so far: he, and a place that waits.
        const double T=FMath::Frac(Now*.6);
        Kid(L.face,L.slot,X0-110.,Y,170.); Disc(X0+110.,Y,170.,FLinearColor(1.f,1.f,1.f,.16f)); Stamp(Dash::Ring,X0+110.,Y,170.+80.*T,170.+80.*T,Faded(Lemon,1.-T));
        Label(TEXT("Wachten op een vriendje"),X0,Y+140.,26.,White);
    }
    const double Gap=FMath::Min(250.,(W-60.)/FMath::Max(1,Who.Num())), A=Gap-18.;
    for(int n=0;n<Who.Num();n++) {
        const int i=Who[n]; const auto& B=M.Buddies[i];
        const double X=X0+(n-(Who.Num()-1)*.5)*Gap, Rise=(1.-FMath::Clamp(Open*1.6-n*.12,0.,1.))*80.;
        const bool Chosen=M.Pick==i;
        Card(X,Y+Rise,A,336.,Chosen?Ink(0x2456c8,.97f):Ink(0x173780,.95f),34.);
        if(Chosen) Stamp(Dash::Thin,X,Y-74.+Rise,A*.78,A*.78,Lemon);
        Kid(B.Face,i,X,Y-74.+Rise,FMath::Min(150.,A*.66)+(Chosen?4.*Beat:0.),1.,(B.Now.flags&samen::Flag::Menu)!=0);
        // What he is doing now.
        if(B.bKnown) { const auto& N=B.Now;
            if(N.mode==samen::Mode::Ride) { if(!Ride(N.model,X+A*.32,Y-6.+Rise,104.,68.,-4.)) Mark(Family(ModelAt(N.model).kind),X+A*.32,Y-6.+Rise,70.,60.); }
            else Mark(N.mode==samen::Mode::Guest?Dash::Play::StepIn:N.flags&samen::Flag::Swims?Dash::Play::Diver:N.flags&samen::Flag::Builds?Dash::Play::Toys:Dash::Play::Walk,X+A*.34,Y-10.+Rise,58.,58.); }
        const auto Do=[&](EAct Act,Dash::Part Picture,const TCHAR* Word,double By,FLinearColor Tint) {
            const bool Over=Spot(Act,i,X,By,A-24.,56.); const double K=Lift(Act,i,Over,.05);
            Card(X,By,(A-26.)*K,52.*K,Over?Ink(0xffe763):Tint,25.); Mark(Picture,X-A*.5+46.,By-3.,48.,48.); Label(Word,X+18.,By,18.,Navy,false,A-104.);
        };
        Do(EAct::SamenGo,Dash::Play::Go,TEXT("Erheen!"),Y+62.+Rise,Lemon);
        Do(EAct::SamenCall,Dash::Play::Horn,TEXT("Kom hier!"),Y+124.+Rise,White);
    }
    // And what they do all together.
    const double Low=H-84.;
    if(Who.Num()) {
        // Hold U out there: look over there! Shown as it goes: the key goes down, stays down, and the arrow with his face stands somewhere.
        const double X=150., Yt=bTall?Low:Low-100., T=FMath::Frac(Now*.34), Held=FMath::SmoothStep(.12,.2,T)*(1.-FMath::SmoothStep(.62,.68,T)), Out=FMath::SmoothStep(.34,.44,T)*(1.-FMath::SmoothStep(.93,1.,T));
        Card(X,Yt,252.,82.,Ink(0x173780,.95f),30.); Key(Pad?TEXT("Samen"):TEXT("U"),X-84.,Yt+5.*Held,50.-4.*Held); if(Held>.01) Stamp(Dash::Ring,X-84.,Yt+5.*Held,74.,74.,Faded(Lemon,Held));
        Mark(Dash::Play::Look,X-18.,Yt-2.,56.,52.); if(Out>.01) { Kid(L.face,L.slot,X+72.,Yt-12.-8.*Out,42.*Out); Stamp(Dash::Nav,X+72.,Yt+24.,24.*Out,24.*Out,Ink(Tone(uint8(FMath::Max(0,L.slot)))),180.); }
    }
    if(bank::On()) {
        // Two halves: he gets the controller and his father the keyboard, or back.
        const double X=bTall?X0:W-156., Yt=bTall?Low:Low-100.; const bool Over=Spot(EAct::Swap,0,X,Yt,250.,86.); const double K=Lift(EAct::Swap,0,Over,.05);
        Card(X,Yt,246.*K,82.*K,Over?Lemon:White,30.); Mark(Dash::Play::Mouse,X-76.,Yt,38.,50.); Gamepad(X+76.,Yt,60.);
        Stamp(Dash::Nav,X-14.,Yt-10.,24.,24.,Navy,-90.); Stamp(Dash::Nav,X+14.,Yt+10.,24.,24.,Navy,90.);
    }
    {
        const double X=W-128.;
        const bool Over=Spot(EAct::SamenOff,0,X,Low,200.,70.); const double K=Lift(EAct::SamenOff,0,Over,.05);
        Card(X,Low,196.*K,64.*K,Over?Lemon:Ink(0xeaf1ff),30.); Mark(Dash::Play::StepOut,X-62.,Low-3.,54.,48.); Label(TEXT("Alleen"),X+26.,Low,18.,Navy,false,110.);
    }
    if(Who.Num()) {
        // What they can play together: four games, and six races. The picture says which.
        const double Step1=bTall?FMath::Min(194.,(W-60.)/6.):FMath::Min(112.,(W-290.)/10.), Wide=10.*Step1+22., Mid=FMath::Max(12.+Wide*.5+7.,FMath::Min(X0-70.,W-246.-Wide*.5)), Left=Mid-Wide*.5+3., Broad=Step1-(bTall?14.:8.);
        const double High1=bTall?148.:84., Big=bTall?1.75:1., Upper=H*.615, Lower=Upper+166.;
        if(bTall) for(int r=0;r<2;r++) Card(X0,r?Lower:Upper,(r?6.:4.)*Step1+14.,166.,Ink(0x173780,.95f),40.); else Card(Mid,Low,Wide+14.,100.,Ink(0x173780,.95f),36.);
        const auto Tile=[&](EAct Act,int Value,int Nth,bool bRace,const FLinearColor& Tint,Dash::Part Picture,const TCHAR* Word) {
            const double X=bTall?X0+(Nth-(bRace?2.5:1.5))*Step1:Left+(Nth+(bRace?4.5:.5))*Step1+(bRace?16.:0.), Yt=bTall?(bRace?Lower:Upper):Low;
            const bool Over=Spot(Act,Value,X,Yt,Broad+2.,High1+4.); const double K=Lift(Act,Value,Over,.07);
            Card(X,Yt,Broad*K,High1*K,Over?Lemon:Tint,bTall?30.:24.); Mark(Picture,X,Yt-11.*Big-(bRace && Nth>3?3.*Big:0.)-(Act==EAct::SamenFun && Nth==1?2.*Beat:0.)-(Over?3.*Beat:0.),(bRace?60.:62.)*Big,(bRace?56.:60.)*Big);
            if(bRace && Nth>3) Mark(Dash::Play::Car,X+.22*Broad,Yt+4.*Big,40.*Big,30.*Big);
            Label(Word,X,Yt+28.*Big+(bTall?4.:0.),bTall?21.:14.,Navy,bTall,Broad-8.);
        };
        const samen::Fun Games[]={samen::Fun::Tag,samen::Fun::Hide,samen::Fun::Dash,samen::Fun::Fight}; const TCHAR* Names[]={TEXT("Tikkertje"),TEXT("Verstoppen"),TEXT("Wie eerst?"),Pawn->Game.weather.white>.4?TEXT("Sneeuwballen"):TEXT("Ballonnen")};
        for(int i=0;i<4;i++) Tile(EAct::SamenFun,int(Games[i]),i,false,Ink(0xfff3c4),FunPicture(int(Games[i])),Names[i]);
        const Dash::Part Sort[]={Dash::Play::Helmet,Dash::Play::Kart,Dash::Play::Boat,Dash::Play::Plane,Dash::Play::House,Dash::Play::Towers}; const TCHAR* Words[]={TEXT("Racebaan"),TEXT("Karts"),TEXT("Boten"),TEXT("Vliegen"),TEXT("Oude stad"),TEXT("Grote stad")};      // in the order of Arena
        for(int i=0;i<6;i++) Tile(EAct::SamenRace,i,i,true,White,Sort[i],Words[i]);
    }
    Finger();
}
