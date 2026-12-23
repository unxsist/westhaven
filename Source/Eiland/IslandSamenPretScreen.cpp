// The games that they play together, on the glass: three lamps, a big number, two hands before his eyes, the slit he looks through
// when he is a crate, small faces with what they did, and a podium on which everybody stands. Pictures only.
#include "IslandSamenGame.h"
#include "IslandPaint.h"
#include "IslandSamenBank.h"

using namespace island;

namespace samenprent
{
using samen::Fun; using samen::Phase;
uint32 Colour1(int Who) { return samen::Colours[Who&7]; }
}
using namespace samenprent;

void FSketch::SamenGame() const
{
    if(!Pawn->Samen) return;
    const FSamen& M=*Pawn->Samen; const auto& L=M.Link; const Romp& R=Pawn->Game.romp; const auto& G=R.round;
    const auto FaceOf=[&](int Who)->const samen::Face& { return Who==L.slot?L.face:M.Buddies[Who&7].Face; };
    const uint32 Lamp=glass::Id(840), Pops=glass::Id(841), Party=glass::Id(842);
    if(!R.In()) { glass::Spring(Lamp,0.,900.,60.); glass::Spring(Party,0.,900.,60.); return; }
    TArray<int> Who; for(int i=0;i<8;i++) if(G.in>>i&1) Who.Add(i);
    const int Sort1=int(G.sort);
    if(G.phase==Phase::Asks) {
        // Who joins? His own face is there already, and an empty place beats.
        const double Y=H-150., T=FMath::Frac(Now*.8);
        Card(X0,Y,330.,92.,Glass,42.); Mark(FunPicture(Sort1),X0-112.,Y-3.,66.,66.,Beat*4.);
        for(int i=0;i<Who.Num();i++) Kid(FaceOf(Who[i]),Who[i],X0-36.+i*58.,Y,56.);
        const double X=X0-36.+Who.Num()*58.; Disc(X,Y,52.,FLinearColor(1.f,1.f,1.f,.2f)); Stamp(Dash::Ring,X,Y,52.*(1.+.6*T),52.*(1.+.6*T),Faded(Lemon,1.-T)); Label(TEXT("?"),X,Y,30.,White,true);
        return;
    }
    // His half is on the same screen as that of whoever seeks: so he looks out through a slit, and the place stays a secret.
    if(R.Hiding() && bank::On() && R.guise!=Guise::None) {
        const double In=FMath::SmoothStep(0.,1.,glass::Slide(glass::Id(843),1.,5.,0.)), Slit=H*(.17+.006*FMath::Sin(Now*1.3)), Mid=H*.47, Lid=(H*.5)*In;
        const uint32 Wood=R.guise==Guise::Bush?0x2c5a2a:R.guise==Guise::Hay?0xb98a35:R.guise==Guise::Snowman?0xdfeaf6:R.guise==Guise::Present?0xc8323c:R.guise==Guise::Duck?0xf2b81c:R.guise==Guise::Cone?0xe8641e:0x6a4526;
        const FLinearColor Dark=Mixed(Ink(Wood),Navy,.42), Rim=Ink(Wood);
        const double Top=FMath::Min(Mid-Slit*.5,Lid), Low=FMath::Max(Mid+Slit*.5,H-Lid);
        Rect(Dark,0.,0.,W,Top); Rect(Dark,0.,Low,W,H-Low); Rect(Rim,0.,Top-10.,W,10.); Rect(Rim,0.,Low,W,10.);
        for(int i=0;i<=8;i++) { const double X=W*i/8.; Rect(Faded(Navy,.22),X-2.,0.,4.,Top-10.); Rect(Faded(Navy,.22),X-2.,Low+10.,4.,H-Low-10.); }
        // Himself, with a finger to his mouth.
        const double Fy=Low+(H-Low)*.46, D=FMath::Min(150.,(H-Low)*.62); Kid(FaceOf(L.slot),L.slot,X0,Fy+3.*Beat,D);
        Label(TEXT("Ssst!"),X0+D*.9,Fy-D*.2,34.,White,true,200.); Mark(FunPicture(Sort1),X0-D*.95,Fy,54.,54.);
    } else glass::Slide(glass::Id(843),0.,30.,0.);
    // He counts, with his hands before his eyes. Between his fingers there is a little light.
    if(R.Counts()) {
        const double Up=FMath::SmoothStep(0.,.35,R.Age()), Away=FMath::SmoothStep(0.,.35,FMath::Max(0.,R.Left()));
        const double Shut=FMath::Min(Up,Away), Off=(1.-Shut)*W*.62;
        const FLinearColor Skin=Ink(AIslandPilot::Dye(AIslandPilot::EDye::Skin,L.face.skin)), Dim=Mixed(Skin,Navy,.28);
        Rect(FLinearColor(.02f,.03f,.08f,float(.97*Shut)),0.,0.,W,H);
        for(double Side:{-1.,1.}) {
            const double X=X0+Side*(W*.27+Off), Y=H*.62+4.*FMath::Sin(Now*2.+Side);
            Disc(X+Side*W*.10,Y+H*.20,H*.95,Dim);
            for(int i=0;i<4;i++) { const double Fx=X-Side*(W*.19-i*W*.105), Tall=H*(.78-.05*FMath::Abs(i-1)); Plate(Fx,Y-H*.30,W*.098,Tall,Dim,W*.049); Plate(Fx-Side*2.,Y-H*.30-4.,W*.090,Tall-8.,Skin,W*.045); }
            Disc(X+Side*W*.10,Y+H*.20,H*.90,Skin);
        }
    }
    // The lamps, or the number.
    if(G.phase==Phase::Ready) {
        const int Left=FMath::CeilToInt(R.Left());
        if(R.Counts() || R.Hiding()) {
            const double Pop=glass::Spring(Pops,1.,300.,13.), Beat1=1.+.22*FMath::Exp(-M.Fun.Age*7.), Y=R.Counts()?H*.36:92., D=R.Counts()?190.:92.;
            Disc(X0,Y,D*Pop,Faded(Ink(0x173780),.92)); Stamp(Dash::Halo,X0,Y,D*Pop,D*Pop,Lemon); Shout(FString::FromInt(FMath::Max(1,Left)),X0,Y,D*.62*Beat1,Lemon,200.);
            if(R.Hiding()) {
                // Hide! And the button that makes him a crate.
                Card(X0,H-150.,300.,86.,Lemon,42.); Mark(FunPicture(Sort1),X0-96.,H-153.,60.,60.,Beat*5.); Label(TEXT("Verstop je!"),X0+6.,H-150.,24.,Navy,true,150.); Key(Pad?TEXT("X"):TEXT("E"),X0+112.,H-150.,42.);
            }
        } else {
            const double Pop=glass::Spring(Lamp,1.,300.,15.); const int On=Left>3?0:4-Left;
            Card(X0,130.,300.*Pop,104.,Ink(0x101a33,.93f),50.);
            for(int i=0;i<3;i++) { Disc(X0+(i-1)*88.,130.,70.,Ink(0x2a3a5e)); if(i<On) { Stamp(Dash::Glow,X0+(i-1)*88.,130.,130.,130.,Ink(0xff4a2e,.8f)); Disc(X0+(i-1)*88.,130.,64.,Ink(0xff4a2e)); } }
        }
    } else { glass::Spring(Pops,0.,900.,60.); }
    if(G.phase==Phase::Plays && R.Age()<1.3 && !(R.Is(Fun::Hide) && !R.It())) {
        const double T=R.Age(), Alpha=FMath::Clamp((1.3-T)*3.,0.,1.);
        if(R.Is(Fun::Hide)) { Shout(TEXT("IK KOM!"),X0,H*.36,84.*(1.+.2*FMath::Exp(-T*8.)),Faded(Lemon,Alpha),700.); }
        else { Card(X0,130.,300.,104.,Ink(0x101a33,float(.93*Alpha)),50.); for(int i=0;i<3;i++) { Stamp(Dash::Glow,X0+(i-1)*88.,130.,140.,140.,Ink(0x3ce06a,float(.8*Alpha))); Disc(X0+(i-1)*88.,130.,64.,Ink(0x3ce06a,float(Alpha))); } }
    }
    if(G.phase==Phase::Plays) {
        // Everybody in a row, with what he did, and round it how long it still lasts.
        const double Gap=84., Y=50.; const double Full=samen::Referee::Lasts(G.sort,G.phase), Part1=Full>0.?FMath::Clamp(R.Left()/Full,0.,1.):0.;
        Card(X0,Y,Who.Num()*Gap+88.,72.,Glass,35.); Mark(FunPicture(Sort1),X0-Who.Num()*Gap*.5,Y-2.,50.,50.);
        for(int i=0;i<Who.Num();i++) {
            const int k=Who[i]; const double X=X0-(Who.Num()-1)*Gap*.5+i*Gap+34.; const bool bIt=G.lead==k && G.sort!=Fun::Dash;
            if(bIt) Stamp(Dash::Halo,X,Y,66.+4.*Beat,66.+4.*Beat,Lemon);
            Kid(FaceOf(k),k,X,Y,50.);
            if(bIt) Mark(G.sort==Fun::Hide?Dash::Play::Look:Dash::Play::Hand,X+22.,Y+18.,32.,32.,Beat*6.);
            else if(G.done>>k&1) Stamp(Dash::Tick,X+20.,Y+16.,28.,28.,Mint);
            if(G.sort==Fun::Fight) { const double Pop1=1.+.5*FMath::Exp(-glass::Since(glass::Id(845,k),G.points[size_t(k)])*7.); Disc(X+20.,Y+18.,26.*Pop1,Lemon); Label(FString::FromInt(G.points[size_t(k)]),X+20.,Y+18.,16.*Pop1,Navy,true); }
            else for(int n=0;n<FMath::Min(5,int(G.points[size_t(k)])) && G.sort!=Fun::Dash;n++) Mark(Dash::Play::Star,X-16.+n*8.,Y+27.,13.,13.);
        }
        Rect(Faded(White,.22),X0-Who.Num()*Gap*.5-20.,Y+41.,Who.Num()*Gap+40.,4.); Rect(Lemon,X0-Who.Num()*Gap*.5-20.,Y+41.,(Who.Num()*Gap+40.)*Part1,4.);
        // What he has to do, for as long as it is new to him.
        if(G.sort==Fun::Tag && R.It() && M.Fun.Age<3.4) {
            const double Pop=glass::Spring(glass::Id(844),1.,300.,13.), Alpha=FMath::Clamp((3.4-M.Fun.Age)*3.,0.,1.);
            Disc(X0,H*.32,150.*Pop,Faded(Ink(Colour1(L.slot)),.9*Alpha)); Stamp(Dash::Halo,X0,H*.32,150.*Pop,150.*Pop,Faded(White,Alpha)); Mark(Dash::Play::Hand,X0,H*.32,100.*Pop,100.*Pop,FMath::Sin(Now*9.)*9.);
            Shout(TEXT("JIJ BENT HEM!"),X0,H*.32+104.,40.,Faded(Lemon,Alpha),600.);
        } else glass::Spring(glass::Id(844),0.,900.,60.);
        if(G.sort==Fun::Hide && R.It() && R.tagged>=0) { const double Y1=H-150.; Card(X0,Y1,200.,84.,Lemon,40.); Mark(Dash::Play::Look,X0-44.,Y1-2.,60.,60.,Beat*6.); Key(Pad?TEXT("X"):TEXT("E"),X0+48.,Y1,46.); }
        if(M.Fun.Who>=0 && M.Fun.Age<2.6 && (G.sort==Fun::Hide || G.sort==Fun::Dash)) {
            // Found! Or: there first.
            const double T=M.Fun.Age, Alpha=FMath::Clamp((2.6-T)*3.,0.,1.), K=1.+.35*FMath::Exp(-T*7.);
            Kid(FaceOf(M.Fun.Who),M.Fun.Who,X0,H*.30,120.*K,Alpha); Shout(G.sort==Fun::Hide?TEXT("GEVONDEN!"):TEXT("GEHAALD!"),X0,H*.30+96.,46.*K,Faded(Lemon,Alpha),700.);
        }
    }
    // Hit: snow, or drops, on the glass for a moment. Never over the middle.
    if(M.Splat<1.5 && G.sort==Fun::Fight) {
        const double T=M.Splat, Alpha=FMath::Clamp((1.5-T)*1.4,0.,1.);
        // Snow: a few lumps with a ragged edge and a blue shadow, that stick for a moment and then slide down the glass.
        if(!M.bWet) for(int i=0;i<7;i++) {
            const double Own1=FMath::Frac(i*.618+R.round.turn*.37), A=i*.8976+.5+R.round.turn*1.7, Far=.78+.20*Own1, Big=(62.+46.*FMath::Frac(i*.41+.2))*(1.+.35*FMath::Exp(-T*16.));
            const double Slides=FMath::Max(0.,T-.28-.10*(i%3)), X=X0+FMath::Cos(A)*W*.5*Far, Y=H*.5+FMath::Sin(A)*H*.5*Far+(60.+70.*Own1)*Slides*Slides*2.2, Long1=1.+.5*FMath::Min(1.,Slides);
            const auto Lump=[&](double Dx,double Dy,const FLinearColor& Tone) {
                Disc(X+Dx,Y+Dy,Big*1.15,Tone);
                for(int k=0;k<7;k++) { const double B1=k*.8976+i*1.3, Out=Big*(.52+.20*FMath::Frac(k*.755+i*.33)); Disc(X+Dx+FMath::Cos(B1)*Out,Y+Dy+FMath::Sin(B1)*Out*Long1,Big*(.30+.34*FMath::Frac(k*.529+i*.17)),Tone); }
                for(int k=0;k<4;k++) { const double B1=k*1.7+i*2.1, Out=Big*(1.05+.45*FMath::Frac(k*.37+i*.71)); Disc(X+Dx+FMath::Cos(B1)*Out,Y+Dy+FMath::Sin(B1)*Out,Big*(.10+.10*FMath::Frac(k*.61+i*.29)),Tone); }
            };
            Lump(3.,6.,FLinearColor(.36f,.55f,.80f,float(.85*Alpha))); Lump(0.,0.,FLinearColor(.93f,.965f,1.f,float(Alpha)));
        }
        else for(int i=0;i<11;i++) {
            const double A=i*2.39996+R.round.turn*1.7, Far=.72+.24*FMath::Frac(i*.618+R.round.turn*.37), X=X0+FMath::Cos(A)*W*.5*Far, Y=H*.5+FMath::Sin(A)*H*.52*Far+T*(60.+30.*(i%3)), D=54.*(.6+.8*FMath::Frac(i*.41))*(1.+.4*FMath::Exp(-T*14.));
            Disc(X,Y,D,FLinearColor(.72f,.9f,1.f,float(.42*Alpha))); Disc(X-D*.14,Y-D*.16,D*.36,FLinearColor(1.f,1.f,1.f,float(.55*Alpha)));
        }
    }
    if(G.sort==Fun::Fight && G.phase==Phase::Plays) {
        // What his button does, and that it throws three at a time now.
        const bool bThree=R.Behind()>=3; const double Y1=H-104.; Card(X0,Y1,bThree?210.:150.,78.,Glass,36.);
        for(int i=0;i<(bThree?3:1);i++) Mark(FunPicture(Sort1),X0-(bThree?70.:38.)+i*40.,Y1-2.-(bThree?3.*FMath::Abs(FMath::Sin(Now*6.+i)):0.),46.,46.);
        Key(Pad?TEXT("X"):TEXT("E"),X0+(bThree?70.:36.),Y1,44.+(bThree?3.*Beat:0.));
    }
    // The end: they stand on it all together. Whoever was first a little higher, and everybody has a cup.
    if(G.phase==Phase::Over) {
        const double Pop=glass::Spring(Party,1.,220.,14.), Y=H*.36, Gap=150.;
        TArray<int> Row=Who; if(G.sort==Fun::Fight) Row.Sort([&](int A,int B) { return G.points[size_t(A)]>G.points[size_t(B)]; }); if(G.sort==Fun::Dash) Row.Sort([&](int A,int B) { const int a=G.points[size_t(A)]?G.points[size_t(A)]:99, b=G.points[size_t(B)]?G.points[size_t(B)]:99; return a<b; });
        Card(X0,Y+30.,(Row.Num()*Gap+90.)*Pop,270.*Pop,Glass,48.);
        for(int i=0;i<Row.Num();i++) {
            const int k=Row[i]; const bool bFirst=G.sort==Fun::Dash && i==0; const double X=X0+(i-(Row.Num()-1)*.5)*Gap, Up=bFirst?26.:0., Hop=6.*FMath::Abs(FMath::Sin(Now*5.+i*1.3));
            Plate(X,Y+112.-Up*.5,126.*Pop,(56.+Up)*Pop,bFirst?Lemon:Ink(Colour1(k)),14.);
            Kid(FaceOf(k),k,X,Y+20.-Up-Hop,108.*Pop); Mark(Dash::Play::Trophy,X,Y+112.-Up*.5,46.,46.);
            if(bFirst) Mark(Dash::Play::Crown,X,Y-46.-Up-Hop,56.,44.,Beat*4.);
        }
        Shout(TEXT("SAMEN!"),X0,Y-124.,50.*Pop,Lemon,600.);
    } else glass::Spring(Party,0.,900.,60.);
}
