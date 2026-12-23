// What the work puts on the screen (see IslandWork.h): one card with two pictures, this goes there, how much of it is done
// and which way it is; and the one button, with a picture of what it will do.
#include "IslandPaint.h"
#include "IslandWork.h"

using namespace island;

namespace worksign
{
// In the order of Tools/work/signs.py, six to a row.
enum Sign { Digger, Scoop, Heap, Tipper, Pool, BoxRed, Crate, Pipes, Tower, Bell, BoxBlue, Bin, Garbage, Plough, Field, Bale, Crane, Flat, Cart, Cow };
Sign Of(Work::Thing Kind)
{
    switch(Kind) {
    case Work::BoxRed: return BoxRed;
    case Work::BoxBlue: return BoxBlue;
    case Work::Pipes: return Pipes;
    case Work::Bell: return Bell;
    default: return Crate;
    }
}
double Hop(double Age,double Life) { return FMath::Sin(PI*FMath::Clamp(Age/Life,0.,1.)); }
}

// True while the card of the work stands where the task of the story stands otherwise.
bool FSketch::OnDuty() const
{
    const auto& G=Pawn->Game;
    const bool Alarm=G.call.stage>0 && G.call.stage<4 && G.call.story>=0;
    return G.yards.Claims(G) && G.yards.task.job!=Work::Free && !Alarm && !Pawn->Lore.bPin && !Pawn->Contest.Active();
}

void FSketch::Labour(UTexture2D* Signs) const
{
    namespace sign=worksign;
    const auto& G=Pawn->Game;
    const Work& Y=G.yards;
    if(!Signs) return;
    const auto Show=[&](int Which,double X,double At,double D,double Spin=0.,double Alpha=1.) {
        const double U=(Which%6)/6.,V=(Which/6)/4.;
        for(int Pass=0;Pass<2;Pass++)
            Hud->DrawTexture(Signs,(X-D*.5)*S,(At-D*.5+(Pass?0.:3.))*S,D*S,D*S,float(U),float(V),1.f/6.f,1.f/4.f,Pass?FLinearColor(1.f,1.f,1.f,float(Alpha)):Faded(Shade,Alpha),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
    };
    if(!OnDuty()) {
        // Somebody who can use a hand has a picture of the machine over his head.
        const bool Alarm=G.call.stage>0 && G.call.stage<4;
        if(Alarm || Pawn->Contest.Active() || G.Aloft() || G.Splashing() || Pawn->bGarage) return;
        const auto& P=G.Player();
        for(const auto& Each:Pawn->Workshop.Askers) {
            const double Away=FVector::Dist(Each.Head,FVector(P.x,P.y,P.z+1.6)), Alpha=FMath::Clamp((62.-Away)/8.,0.,1.);
            if(Alpha<=.02) continue;
            const FVector Seen=Hud->Project((Each.Head+FVector(0.,0.,.35))*100.);
            if(Seen.Z<=0.) continue;
            const double D=FMath::Clamp(1150./FMath::Max(8.,Away),46.,104.), X=Seen.X/S, Y0=Seen.Y/S-D*.72-FMath::Abs(FMath::Sin(Now*2.6))*5.;
            if(X<-60. || X>W+60. || Y0<100. || Y0>H+40.) continue;
            Coin(X,Y0,D*1.06,White,Alpha); Stamp(Dash::Tail,X+D*.04,Y0+D*.60,D*.26,D*.24,Faded(White,Alpha)); Coin(X,Y0,D*.95,Ink(0x2f6fe0),Alpha);
            Show(Each.Sign,X,Y0-D*.02,D*1.02,0.,Alpha);
        }
        return;
    }
    const auto& T=Y.task;
    const bool Cheering=T.cheer>0., Loaded=Y.Full(G), Can=Y.Can(G);
    // This goes there.
    int From=sign::Heap,To=sign::Tipper,Deed=sign::Scoop;
    const TCHAR *Line=TEXT(""),*Verb=TEXT("");
    bool Second=Loaded;                        // the picture he has to look at now
    if(T.job==Work::Hay) Second=T.done>=T.need;
    double Part=-1.;                           // a bar in place of dots
    switch(T.job) {
    case Work::Sand: From=sign::Heap; To=sign::Tipper; Deed=Loaded?sign::Tipper:sign::Scoop; Line=TEXT("Zand in de wagen"); Verb=Loaded?TEXT("Storten!"):TEXT("Scheppen!"); break;
    case Work::Pool: From=sign::Scoop; To=sign::Pool; Deed=Loaded?sign::Heap:sign::Scoop; Line=TEXT("Graaf het zwembad"); Verb=Loaded?TEXT("Storten!"):TEXT("Graven!"); Second=false; break;
    case Work::Load: case Work::Tower: {
        const int Next=Y.arm.held>=0?Y.arm.held:Y.Wanted();
        From=Next>=0?sign::Of(Y.cargo[size_t(Next)].kind):int(sign::Crate); To=T.job==Work::Load?sign::Flat:sign::Tower;
        Deed=Loaded?To:From; Line=T.job==Work::Load?TEXT("Laad de wagen"):TEXT("Bouw de toren"); Verb=Loaded?TEXT("Neerzetten!"):TEXT("Pakken!");
        break;
    }
    case Work::Bins: From=sign::Bin; To=sign::Garbage; Second=Y.arm.load>=T.need; Deed=Second?sign::Garbage:sign::Bin; Line=Second?TEXT("Naar de vuilstort"):TEXT("Leeg de bakken"); Verb=Second?TEXT("Leegmaken!"):TEXT("Pakken!"); break;
    case Work::Plough: From=sign::Plough; To=sign::Field; Line=TEXT("Ploeg het veld"); Part=FMath::Clamp(double(Y.turned)/(Y.soil.size()*.78),0.,1.); Second=true; break;
    case Work::Hay: From=Second?sign::Cart:sign::Bale; To=Second?sign::Cow:sign::Cart; Deed=sign::Cow; Line=Second?TEXT("Naar de koeien"):TEXT("Haal de balen"); Verb=TEXT("Uitladen!"); break;
    default: return;
    }
    const double Came=Pawn->Workshop.JobAge, Pop=sign::Hop(Came,.5), At=56.-30.*FMath::Max(0.,1.-Came*4.);
    // On the way there only the two pictures and the arrow, and the words when he stands still or when it is new.
    const bool Leads=Pawn->Scout.on && !Pawn->Scout.there;
    const double Full=glass::Slide(glass::Id(61),bCalm || Came<6. || !Leads || Cheering || Can?1.:0.,7.), Say=FMath::Clamp((Full-.75)*4.,0.,1.);
    const double Wide=FMath::Lerp(364.,600.,Full)*(1.+.05*Pop),Left=X0-Wide*.5,Right=X0+Wide*.5;
    if(Came<1.6 || Cheering) Plate(X0,At,Wide+9.,93.,Lemon,34.);
    Card(X0,At,Wide,84.,Glass,32.);
    const double Jump=FMath::Abs(FMath::Sin(Now*3.6))*6.;
    const double A=Left+56.,B=Left+186.;
    Coin(A,At,82.,Ink(0x2c62b8)); Coin(B,At,82.,Ink(0x2c62b8));
    if(!Cheering) { const double C=Second?B:A; Stamp(Dash::Glow,C,At,150.,150.,Ink(0xffe15a,.6f)); Coin(C,At,86.+Beat*2.,Ink(0x4f8df0)); }
    Show(From,A,At-(Second || Cheering?0.:Jump)+2.,92.,0.); Show(To,B,At-(Second && !Cheering?Jump:0.)+2.,96.,0.);
    Stamp(Dash::Next,(A+B)*.5+2.*Beat,At,36.,36.,Lemon);
    // How much of it is done.
    const double Text0=Left+246.;
    const bool Way=Pawn->Scout.on && !Pawn->Scout.there;
    const double Room=Right-Text0-(Way?112.:24.);
    if(Say>0.) Label(Line,Text0,At-17.,21.,Faded(White,Say),false,FMath::Max(1.,Room),-1);
    if(Say<=0.) {}
    else if(Part>=0.) Bar(Text0+Room*.5-3.,At+17.,Room-6.,20.,Cheering?1.:Part,Lemon,Say);
    else {
        const int Need=FMath::Max(1,T.need), Done=Cheering?Need:T.done;
        const double Gap=FMath::Min(40.,Room/Need);
        for(int i=0;i<Need;i++) {
            const double X=Text0+Gap*.5+i*Gap;
            if(i<Done) Mark(Dash::Play::Star,X,At+16.,Gap*.96,Gap*.96); else Stamp(Dash::Outline,X,At+17.,Gap*.8,Gap*.8,Ink(0x0a1a44,.9f));
        }
    }
    if(Way) {
        const double X=Right-54.,Aim=FMath::RadiansToDegrees(Wrap(Pawn->WayHeading()-Pawn->ViewYaw))-90.;
        Pointer(X,At-7.,66.,Aim,Pawn->Scout.left>=8.?Pawn->Scout.left:-1.,Blue);
    }
    // The button. It is there as soon as it does something, and only then.
    if(Can) {
        const double Y0=H-132.+Beat*1.5,Broad=Pad?330.:392.;
        Soft(X0,Y0,Broad,76.,38.); Plate(X0,Y0,Broad+10.,84.,White,42.); Plate(X0,Y0,Broad,74.,Lemon,37.); Shine(X0,Y0,Broad,74.,37.);
        Key(Pad?TEXT("A"):TEXT("Spatie"),X0-Broad*.5+(Pad?44.:74.),Y0,46.+FMath::Abs(Beat)*3.);
        Label(Verb,X0+(Pad?-4.:24.),Y0,23.,Navy,false,Pad?150.:148.);
        Show(Deed,X0+Broad*.5-46.,Y0-14.-Jump*.6,124.,-4.);
    }
}
