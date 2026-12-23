#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"

using namespace island;
using EPuff=EIslandMask;

// Fire, smoke, sparks and water for IslandCrash. Everything is a soft quad facing the
// camera in one of two batches: one that covers what is behind it and one that adds light.
namespace
{
const FVector Skyward=FVector::UpVector;
}

FVector FIslandWreck::Around(double Low,double High)
{
    const double A=Pick(0.,2.*PI),Z=Pick(Low,High),R=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
    return FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Z);
}

void FIslandWreck::Clear()
{
    Puffs.Reset(); Sparks.Reset(); Blasts.Reset(); Arms.Reset();
    for(auto& M:Marks) M.Age=1.e9;
    Jolt=Hop=Show=0.;
}

void FIslandWreck::Puff(const FPuff& New)
{
    if(Puffs.Num()>=2300) return;
    auto& N=Puffs.Add_GetRef(New);
    // No two clouds alike; and what burns is made of fire until it has cooled down to smoke.
    if(N.Shape==EPuff::Smoke) { static const EPuff Any[]={EPuff::Smoke,EPuff::Smoke2,EPuff::Smoke3,EPuff::Smoke2}; N.Shape=N.Burn>0.?EPuff::Fire:Any[Dice.RandRange(0,3)]; }
    const double Land=FMath::Max(0.,Surface(N.P.X,N.P.Y));
    if(N.P.Z-Land<7. && N.P.Z>Land-1.) N.Floor=Land;
}

// Sparks where metal hits something: mostly the way it was going.
void FIslandWreck::Shower(const FVector& P,const FVector& Way,double Power,int Count)
{
    for(int i=0;i<Count;i++) {
        const double Hot=Dice.FRand();
        Spark(P,(Way*Pick(.1,.75)+Around(-.1,.9)*Pick(.15,.6))*Power,Pick(.22,.75),Pick(.012,.034),
            FLinearColor(1.f,float(.45+.4*Hot),float(.08+.4*Hot),1.f),18.);
    }
}

void FIslandWreck::Explode(const FVector& P,double Size,bool bWater)
{
    const double Root=FMath::Sqrt(Size);
    const double Under=P.Z-FMath::Max(0.,Surface(P.X,P.Y));
    const bool bGround=Under<6.;
    if(Blasts.Num()>=14) Blasts.RemoveAt(0,1,EAllowShrinking::No);
    // Barrels that go together share one pressure wave.
    bool bRing=bGround;
    for(const auto& B:Blasts) if(B.Age<.55 && B.bRing && FVector::Dist(B.P,P)<14.) bRing=false;
    Blasts.Add({P,0.,Size,bWater?0.:bGround?6.+2.*Size:1.2,0.,bWater,bGround,bRing});

    // The fireball: lumps thrown out from the middle that slow down, swell, roll upwards and turn into smoke one after the other.
    const bool bShroom=bGround && !bWater && Size>.7;
    const int Lumps=int((bWater?10:bShroom?22:30)*FMath::Pow(Size,.7));
    for(int i=0;i<Lumps;i++) {
        const FVector Out=Around(bGround?-.05:-.9,1.);
        const bool Heart=i%4==0;
        FPuff N;
        N.P=P+Out*Pick(.1,1.1)*Root;
        N.V=Out*(Heart?Pick(1.5,5.):Pick(8.,21.))*Root;
        N.Radius=(Heart?Pick(1.7,2.4):Pick(.9,1.7))*Root;
        N.Grow=(Heart?Pick(2.2,3.2):Pick(1.5,2.6))*Root;
        N.Burn=Heart?Pick(.8,1.35):Pick(.45,1.05);
        N.Life=N.Burn+(bWater?Pick(.3,.8):Pick(1.1,2.7));
        N.Drag=3.3; N.Rise=Pick(8.,16.);
        N.Turn=Pick(0.,6.28); N.Spin=Pick(-1.1,1.1);
        N.Alpha=.98; N.Wind=.6;
        const float Grime=float(Pick(.05,.13));
        N.Tint=FLinearColor(Grime,Grime,Grime);
        Puff(N);
    }
    // Then the mushroom: a ring of fire that climbs, widens and keeps rolling over itself, on a stem.
    if(bShroom) {
        const int Ring=int(52*FMath::Min(1.4,Root));
        for(int i=0;i<Ring+16;i++) {
            const bool bStem=i>=Ring;
            FPuff N;
            N.Heart=P; N.P=P; N.Big=Root; N.Way=i*2.399+Pick(-.2,.2); N.Curl=bStem?-9.:Pick(0.,6.28);
            N.Radius=(bStem?Pick(.7,1.1):Pick(1.0,1.6))*Root; N.Grow=(bStem?Pick(.7,1.3):Pick(1.0,1.8))*Root;
            N.Age=bStem?-(i-Ring)*.075:-Pick(0.,.10); N.Burn=bStem?Pick(.35,.7):Pick(.75,1.65); N.Life=N.Burn+(bStem?Pick(1.2,2.2):Pick(1.6,3.2));
            N.Turn=Pick(0.,6.28); N.Spin=Pick(-.7,.7); N.Alpha=.97; N.Wind=.8; N.Drag=0.;
            const float Grime=float(Pick(.05,.14)); N.Tint=FLinearColor(Grime,Grime,Grime);
            Puff(N);
        }
    }
    // Lumps that fly off in an arc, each with its own trail.
    if(!bWater && Size>.45) for(int i=0;i<(Blasts.Num()>3?3:int(5.+3.*Size));i++) {
        if(Arms.Num()>=30) break;
        const double A=i*2.4+Pick(-.5,.5), Up=Pick(.45,1.1);
        Arms.Add({P+Skyward*.6,(FVector(FMath::Cos(A),FMath::Sin(A),0.)*Pick(.5,1.)+Skyward*Up)*Pick(12.,19.)*Root,0.,Pick(.9,1.7),0.,Pick(.7,1.15)*Root});
    }
    // Sparks in every direction, some of them far; they bounce. The fine ones are flown by the card (DrawBlasts).
    const int Streaks=int((bWater?10:38)*Size);
    for(int i=0;i<Streaks;i++) {
        const double Hot=Dice.FRand();
        Spark(P,Around(-.1,1.)*Pick(10.,i%5?30.:52.)*Root,Pick(.6,2.1),Pick(.03,.075),
            FLinearColor(1.f,float(.4+.4*Hot),float(.06+.3*Hot),1.f),15.);
    }
    if(bWater) {
        // A column of water straight up, a crown around it and mist that hangs.
        const FVector Sea(P.X,P.Y,.15);
        for(int i=0;i<int(64*Root);i++) {
            const bool Crown=i%3==0;
            const FVector Out=Around(0.,0.);
            FPuff N;
            N.P=Sea+Out*Pick(0.,Crown?2.4:1.5)*Root;
            N.V=Out*(Crown?Pick(5.,13.):Pick(.2,2.6))*Root+Skyward*(Crown?Pick(5.,12.):Pick(9.,31.))*Root;
            N.Radius=Pick(.3,.7)*Root; N.Grow=Pick(.5,1.3)*Root;
            N.Life=Pick(1.1,2.5); N.Drag=.35; N.Rise=-17.; N.Wind=.3;
            // Long tongues of foam and fine spray, over a body of blue water.
            N.Shape=i%4==1?EPuff::Spray:i%4==3?EPuff::Smoke:EPuff::Foam;
            N.Tall=N.Shape==EPuff::Spray?1.6:2.7;
            if(N.Shape==EPuff::Spray) { N.Radius*=1.2; N.Grow*=1.1; }
            N.Alpha=N.Shape==EPuff::Smoke?.4:.85;
            N.Tint=N.Shape==EPuff::Smoke?FLinearColor(.30f,.46f,.52f):FLinearColor(.46f,.56f,.61f);
            Puff(N);
            if(i%2) continue;
            N.V*=Pick(.8,1.25); N.Radius=Pick(.05,.13)*Root; N.Grow=0.; N.Shape=EPuff::Drop; N.Tall=1.8;
            Puff(N);
        }
        for(int i=0;i<9;i++) {
            FPuff N;
            N.P=Sea+Around(0.,0.)*Pick(0.,4.)*Root+Skyward*Pick(.5,7.); N.V=Around(0.,.5)*Pick(1.,3.5);
            N.Radius=2.2*Root; N.Grow=Pick(3.,5.)*Root; N.Life=Pick(2.2,4.2); N.Drag=1.3; N.Rise=.3;
            N.Alpha=.26; N.Turn=Pick(0.,6.28); N.Spin=Pick(-.3,.3); N.Tint=FLinearColor(.44f,.52f,.56f);
            Puff(N);
        }
        return;
    }
    if(!bGround) return;
    // Dust rolls away over the ground, and a scorch mark stays behind.
    const double Z=P.Z-Under;
    for(int i=0;i<int(26*Root);i++) {
        const double A=i*2.*PI/(26.*Root)+Pick(-.1,.1);
        const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
        FPuff N;
        N.P=FVector(P.X,P.Y,Z+.5)+Out*Pick(.8,2.)*Root; N.V=Out*Pick(13.,24.)*Root+Skyward*Pick(.2,1.4);
        N.Radius=Pick(.6,1.)*Root; N.Grow=Pick(1.4,2.6)*Root; N.Life=Pick(.9,1.9); N.Drag=2.9; N.Rise=.9;
        N.Shape=EPuff::Dust; N.Life*=1.5; N.Alpha=.55; N.Turn=Pick(0.,6.28); N.Spin=Pick(-1.,1.); N.Tint=FLinearColor(.25f,.215f,.17f);
        Puff(N);
    }
    if(Under<3.5) {
        const auto High=[&](double X,double Y) { return FMath::Max(Surface(X,Y),Z-1.5); };
        const double A=Pick(0.,6.28),R=3.6*Root;
        FMark& M=Marks[NextMark++%18];
        const FVector X(FMath::Cos(A)*R,FMath::Sin(A)*R,0.),Y(-X.Y,X.X,0.);
        M={FVector(P.X,P.Y,Z+.07),X,Y,0.,Size};
        M.X.Z=(High(P.X+X.X,P.Y+X.Y)-High(P.X-X.X,P.Y-X.Y))*.5;
        M.Y.Z=(High(P.X+Y.X,P.Y+Y.Y)-High(P.X-Y.X,P.Y-Y.Y))*.5;
    }
}

// A new ride appears: a soft white puff with stars and paper in it, nothing hot.
void FIslandWreck::Pop(const FVector& P,double Size)
{
    static const FLinearColor Party[]={{1.f,.62f,.04f},{.94f,.08f,.07f},{.07f,.4f,1.f},{.12f,.8f,.26f},{1.f,.96f,.86f},{.95f,.2f,.62f}};
    for(int i=0;i<18;i++) {
        const FVector Out=Around(-.2,.9);
        FPuff N;
        N.P=P+Out*Size*.4; N.V=Out*Pick(3.,9.); N.Radius=Pick(.4,.8); N.Grow=Pick(.8,1.5);
        N.Life=Pick(.45,.9); N.Drag=3.; N.Rise=2.; N.Alpha=.5; N.Turn=Pick(0.,6.28); N.Spin=Pick(-1.,1.);
        N.Tint=FLinearColor(.27f,.3f,.35f);
        Puff(N);
    }
    for(int i=0;i<70;i++) {
        FPuff N;
        N.P=P+Around()*Size*.3; N.V=Around(.1,1.)*Pick(5.,14.); N.Radius=Pick(.07,.13); N.Grow=0.;
        N.Life=Pick(1.1,2.2); N.Drag=.9; N.Rise=-9.; N.Alpha=1.; N.Turn=Pick(0.,6.28); N.Spin=Pick(4.,12.);
        N.Tint=Party[i%6]; N.Shape=EPuff::Paper; N.bFade=false; N.Life*=1.5; N.Rise=-5.5; N.V*=1.4; N.Drag=1.9;
        Puff(N);
    }
    for(int i=0;i<36;i++) Spark(P,Around(-.1,1.)*Pick(4.,13.),Pick(.5,1.1),Pick(.03,.06),FLinearColor(1.f,.8f,.3f,1.f),7.);
}

// One breath of smoke, with a flame under it when it is hot. Called about 25 times a second.
void FIslandWreck::Smoulder(const FVector& P,double Hot,double Size,const FVector& Along)
{
    const float Grey=float(FMath::Lerp(.42,.09,FMath::Clamp(Hot*1.5,0.,1.)));
    FPuff N;
    N.P=P+Around()*.15*Size; N.V=Along*.55+Around(.3,1.)*Pick(.3,1.2)+Skyward*Pick(1.2,2.6);
    N.Radius=Pick(.18,.32)*Size; N.Grow=Pick(.9,1.7)*Size; N.Life=Pick(.9,1.7)*(.7+.5*Size);
    N.Drag=1.6; N.Rise=3.4; N.Alpha=.24+.5*Hot; N.Turn=Pick(0.,6.28); N.Spin=Pick(-1.4,1.4);
    N.Tint=FLinearColor(Grey,Grey,Grey*1.03f);
    Puff(N);
    if(Hot<.62) return;
    FPuff F=N;
    F.P=P+Around(-.2,.4)*.25*Size; F.V=Along*.7+Skyward*Pick(1.8,3.6)+Around()*.5;
    F.Radius=Pick(.24,.46)*Size; F.Grow=Pick(.2,.5)*Size; F.Burn=Pick(.34,.66); F.Life=F.Burn+.2; F.Alpha=.95; F.Rise=5.;
    F.Tint=FLinearColor(.08f,.08f,.08f); F.Shape=EPuff::Smoke;
    Puff(F);
}

void AIslandPilot::DrawBlasts(double Dt)
{
    auto& W=Wreck;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const FVector Right=Camera->GetRightVector(),Top=Camera->GetUpVector();
    const double Day=Game.weather.Daylight(),T=Game.time;
    const double Tone=.42+.58*Day*(1.-.35*Game.weather.cover);          // the material knows how light it is; this only keeps the smoke from glowing after dark
    const auto Gust=Game.Wind(12.);
    const FVector Breeze(.6+Gust.x*.42,.3+Gust.y*.42,0.);
    const auto Plain=[&](FEffectBatch& Batch,const FVector& At,EPuff Shape,double Wide,double High,FLinearColor Colour,double Turn=0.) {
        const double C=FMath::Cos(Turn),S=FMath::Sin(Turn);
        const FVector X=(Right*C+Top*S)*Wide,Y=(Top*C-Right*S)*High;
        Batch.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Colour,Colour,Shape);
    };

    // Scorch marks lie on the ground, under everything else.
    for(auto& M:W.Marks) {
        if(M.Age>48.) continue;
        M.Age+=Dt;
        const double Far=FVector::Dist(M.P,Eye);
        if(Far>500.) continue;
        const float Black=float(.82*FMath::Clamp((48.-M.Age)/14.,0.,1.)*FMath::Clamp(M.Age/.12,0.,1.));
        const FVector At=M.P+Skyward*(Far*.0007);
        const FLinearColor Coal(.006f,.005f,.005f,Black);
        for(int k=0;k<2;k++) {
            const FVector X=k?M.Y*.82:M.X,Y=k?M.X*-.82:M.Y;
            W.Smoke.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Coal,Coal,EPuff::Dust);
        }
        // It glows for a moment.
        if(M.Age<3.5) {
            const float Ember=float(.34*FMath::Square(1.-M.Age/3.5));
            W.Fire.Quad(At-M.X*.6-M.Y*.6,At-M.X*.6+M.Y*.6,At+M.X*.6+M.Y*.6,At+M.X*.6-M.Y*.6,
                FLinearColor(1.f,.2f,.02f,Ember),FLinearColor(1.f,.2f,.02f,Ember),EPuff::Dust);
        }
    }

    // A row of barrels is many flashes at once: together they are hardly brighter than one.
    int Together=0;
    for(const auto& B:W.Blasts) Together+=B.Age<.25;
    // Draws a little nearer to the lens, at the same size on screen, so that the ground does
    // not cut a straight line through it.
    const auto Nearer=[&](FVector& At,double& Wide,double Shift) {
        const double Far=FVector::Dist(At,Eye),Step=FMath::Min(Shift,Far*.5);
        if(Far<.5) return;
        At+=(Eye-At)*(Step/Far);
        Wide*=(Far-Step)/Far;
    };
    for(int b=W.Blasts.Num()-1;b>=0;b--) {
        auto& B=W.Blasts[b];
        const double Root=FMath::Sqrt(B.Size);
        if(B.bFresh) {
            // Golden arms and a crackle of fine sparks, thousands of them: that is what makes it a feast instead of a fright.
            B.bFresh=false;
            const FVector Heart=B.P+Skyward*(B.bGround?1.2:0.);
            if(B.bWater) MakeSplash(FVector(B.P.X,B.P.Y,.12),2.4*Root,FVector::ZeroVector);
            else if(FVector::Dist(B.P,Eye)<900.) { Sprinkle(Heart,vuur::Soort::Palm,.20*Root,vuur::Gold,vuur::Orange); if(Together<3) Sprinkle(Heart+Skyward*2.*Root,vuur::Soort::Crackle,.26*Root,vuur::Amber,vuur::White); }
        }
        B.Age+=Dt;
        // Its light falls on all the smoke round it, and shines out from inside.
        if(!B.bWater || B.Age<.3) Vuur.Hot.Add({B.P+Skyward*FMath::Min(9.,1.5+5.*B.Age)*Root,FLinearColor(1.f,.40f,.09f),(7.*FMath::Exp(-B.Age*4.5)+1.5*FMath::Max(0.,1.-B.Age/FMath::Max(.6,B.Burn)))*Root,6.5*Root});
        if(B.Age>FMath::Max(1.2,B.Burn)) { W.Blasts.RemoveAt(b,1,EAllowShrinking::No); continue; }
        // The first moment is white.
        if(B.Age<.17) {
            const double U=B.Age/.17,Away=FMath::Clamp((FVector::Dist(B.P,Eye)-3.)/16.,.1,1.);
            const double Fade=FMath::Square(1.-U)*Away/(.35+.65*FMath::Max(1,Together));
            FVector At=B.P;
            double Wide=(5.+6.*U)*Root;
            Nearer(At,Wide,Wide*.8);
            Plain(W.Fire,At,EPuff::Halo,Wide,Wide,FLinearColor(1.f,.62f,.26f,float(.62*Fade)));
            Plain(W.Fire,At,EPuff::Halo,Wide*.45,Wide*.45,FLinearColor(1.f,.93f,.75f,float(Fade)));
            // Rays all around, long and short, so close to the lens that the ground cuts none.
            At+=(Eye-At)*.5; Wide*=.5;
            for(int k=0;k<6;k++) Plain(W.Fire,At,EPuff::Core,Wide*(k%2?1.5:2.3),Wide*.06,
                FLinearColor(1.f,.8f,.45f,float(.42*Fade)),.2+b*1.3+(k+.35*FMath::Sin(b*5.+k*2.))*PI/6.);
        }
        // The pressure wave: a thin ring that races over the ground or the water.
        if(B.bRing && B.Age<.6) {
            const double U=B.Age/.6,R=(2.+25.*(1.-FMath::Exp(-4.6*B.Age)))*Root,Thick=.5+1.7*U;
            const FLinearColor Ring(.8f,.86f,.92f,float((B.bWater?.7:.24)*(.25+.75*Tone)*FMath::Pow(1.-U,1.4)));
            FVector In,Out;
            for(int k=0;k<=44;k++) {
                const double A=k*2.*PI/44.;
                const FVector D(FMath::Cos(A),FMath::Sin(A),0.);
                const auto On=[&](double Reach) {
                    FVector Q=B.P+D*Reach;
                    Q.Z=FMath::Max(0.,Surface(Q.X,Q.Y));
                    Q.Z=(Q.Z>B.P.Z+3. || Q.Z<B.P.Z-7.?B.P.Z-.6:Q.Z)+.16;
                    return Q;
                };
                const FVector I=On(FMath::Max(.2,R-Thick)),O=On(R+Thick);
                if(k) W.Smoke.Quad(In,Out,O,I,Ring,Ring,EPuff::Trail);
                In=I; Out=O;
            }
        }
        // It goes on burning for a while, under a column of smoke that the wind carries off.
        if(!B.bWater && B.bGround) {
            B.Next-=Dt;
            const double Left=1.-B.Age/B.Burn;
            while(B.Next<=0. && Dt>0. && Left>0.) {
                B.Next+=.05;
                const FVector Base=B.P+FVector(W.Pick(-1.,1.),W.Pick(-1.,1.),-.3)*1.3*Root;
                FIslandWreck::FPuff N;
                N.P=Base+Skyward*Root; N.V=W.Around(0.,.4)*W.Pick(.3,1.4)+Skyward*W.Pick(3.,6.5)*Root;
                N.Radius=W.Pick(.7,1.2)*Root; N.Grow=W.Pick(3.,5.4)*Root*(.45+.55*Left);
                N.Life=W.Pick(3.4,6.2); N.Drag=.55; N.Rise=2.4; N.Alpha=.3+.5*Left;
                N.Burn=Left>.45?W.Pick(.1,.5):0.;
                N.Turn=W.Pick(0.,6.28); N.Spin=W.Pick(-.5,.5);
                const float Grime=float(W.Pick(.07,.14)+.14*(1.-Left));
                N.Tint=FLinearColor(Grime,Grime*.97f,Grime*.95f);
                W.Puff(N);
                if(Left<.12) continue;
                FIslandWreck::FPuff F;
                F.P=Base; F.V=Skyward*W.Pick(2.,5.); F.Radius=W.Pick(.4,.9)*Root*(.4+.6*Left); F.Grow=.3;
                F.Burn=W.Pick(.35,.7); F.Life=F.Burn+.1; F.Drag=1.; F.Rise=3.; F.Alpha=.95;
                F.Turn=W.Pick(0.,6.28); F.Spin=W.Pick(-2.,2.); F.Tint=FLinearColor(.08f,.07f,.06f);
                W.Puff(F);
            }
        }
    }

    // The lumps that flew off: a head of fire, and behind it a string of smoke that hangs in the air in an arc.
    for(int k=W.Arms.Num()-1;k>=0;k--) {
        auto& A=W.Arms[k];
        A.Age+=Dt; A.V.Z-=11.*Dt; A.V*=FMath::Exp(-.35*Dt); A.P+=A.V*Dt;
        if(A.Age>=A.Life || (A.V.Z<0. && A.P.Z<FMath::Max(0.,Surface(A.P.X,A.P.Y))+.2)) { W.Arms.RemoveAtSwap(k,1,EAllowShrinking::No); continue; }
        const double U=A.Age/A.Life;
        A.Next-=Dt;
        while(A.Next<=0. && Dt>0.) {
            A.Next+=.024;
            FIslandWreck::FPuff N;
            N.P=A.P-A.V*W.Pick(0.,.024); N.V=A.V*.10+W.Around()*.5; N.Radius=.40*A.Size*(1.-.45*U); N.Grow=W.Pick(.7,1.2)*A.Size; N.Burn=W.Pick(.12,.30)*(1.2-U); N.Life=N.Burn+W.Pick(.9,1.8);
            N.Drag=1.8; N.Rise=1.1; N.Alpha=.85*(1.-.4*U); N.Turn=W.Pick(0.,6.28); N.Spin=W.Pick(-1.2,1.2);
            const float Grime=float(W.Pick(.09,.2)); N.Tint=FLinearColor(Grime,Grime,Grime);
            W.Puff(N);
        }
        const double Big=.75*A.Size*(1.-.5*U); Plain(W.Fire,A.P,EPuff::Halo,Big,Big,FLinearColor(1.f,.62f,.2f,float(.8*(1.-U))));
    }

    // Move the smoke, then draw it from the back to the front.
    // Smoke that hangs between the lens and him thins out, so he never loses sight of himself.
    const FVector Him=WorldPoint(Game.Player())*.01+FVector(0.,0.,1.);
    const FVector Sight=Him-Eye;
    const double Span=FMath::Max(1.,Sight.SizeSquared());
    struct FOrder { float Far; int32 Index; };
    TArray<FOrder> Order;
    Order.Reserve(W.Puffs.Num());
    for(int k=W.Puffs.Num()-1;k>=0;k--) {
        auto& N=W.Puffs[k];
        N.Age+=Dt;
        if(N.Age>=N.Life || (N.Rise<-6. && N.P.Z<-.3)) { W.Puffs.RemoveAtSwap(k,1,EAllowShrinking::No); continue; }
        if(N.Age<0.) continue;                       // it has yet to come
        if(N.Big>0.) {
            const double A=N.Age,Slow=1.-FMath::Exp(-1.05*A),Climb=(1.4+9.5*(1.-FMath::Exp(-.8*A))+.7*A)*N.Big;
            const FVector Drift=Breeze*(N.Wind*FMath::Square(FMath::Min(1.6,A))*.5+N.Wind*FMath::Max(0.,A-1.6)*1.6);
            if(N.Curl<-6.5) { const double Spot=FMath::Min(1.,.25+A*.5); N.P=N.Heart+Drift*.6+FVector(FMath::Cos(N.Way),FMath::Sin(N.Way),0.)*(.55*N.Big)+Skyward*(Climb*Spot*.62); }
            else {
                const double Ring=(1.3+3.1*Slow)*N.Big,Tube=(1.0+1.35*Slow)*N.Big,Roll=N.Curl-3.4*(1.-FMath::Exp(-.75*A));
                N.P=N.Heart+Drift+FVector(FMath::Cos(N.Way),FMath::Sin(N.Way),0.)*(Ring+Tube*FMath::Cos(Roll))+Skyward*(Climb+Tube*.85*FMath::Sin(Roll));
            }
            continue;
        }
        N.V*=FMath::Exp(-N.Drag*Dt);
        N.V.Z+=N.Rise*Dt;
        N.P+=(N.V+Breeze*(N.Wind*FMath::Min(1.,N.Age)))*Dt;
    }
    for(int k=0;k<W.Puffs.Num();k++) if(W.Puffs[k].Age>=0.) Order.Add({float(FVector::DistSquared(W.Puffs[k].P,Eye)),k});
    Order.Sort([](const FOrder& A,const FOrder& B) { return A.Far>B.Far; });
    for(const FOrder& O:Order) {
        const auto& N=W.Puffs[O.Index];
        const double U=N.Age/N.Life,Angle=N.Turn+N.Spin*N.Age,Far=FMath::Sqrt(double(O.Far));
        if(!N.bFade) {
            FLinearColor Tint=N.Tint*float(.2+.8*Tone);
            Tint.A=float(N.Alpha*FMath::Min(1.,(1.-U)*4.));
            Plain(W.Smoke,N.P,N.Shape,N.Radius,N.Radius*.5*FMath::Sin(Angle*1.8),Tint,Angle);
            continue;
        }
        const double Radius=N.Radius+N.Grow*(1.-FMath::Exp(-2.3*N.Age));
        // A puff right in front of the lens would only blind him.
        const double Heat=N.Burn>0.?1.-N.Age/N.Burn:0.;
        const double Near=FMath::Clamp((Far-Radius*.4-.8)/(Heat>0.?4.:8.),0.,1.);
        const double Cold=N.Burn>0.?FMath::Clamp((N.Age-N.Burn)/FMath::Max(.1,N.Life-N.Burn),0.,1.):U;
        const double Alpha=N.Alpha*Near*(1.-FMath::Pow(Cold,1.6))*FMath::Clamp(N.Age/.035+.3,0.,1.);
        double Veil=1.;
        if(Heat<=0. && W.Show<=0. && !bPhoto) {
            const double Along=FVector::DotProduct(N.P-Eye,Sight)/Span;
            if(Along>-.2 && Along<1.) {
                const double Off=FVector::Dist(N.P,Eye+Sight*FMath::Max(0.,Along));
                Veil=FMath::Clamp(Off/(Radius+2.5)-.1,.08,1.);
            }
        }
        if(Alpha*Veil<.006) continue;
        // Fire: how hot it still is, and how black the soot will be. Everything else is lit by the material: sun, sky, and what burns beside it.
        FLinearColor Look=N.Shape==EPuff::Fire?FLinearColor(float(FMath::Pow(Heat,.8)),float(N.Tint.R*(.9+.5*Cold)),0.f):N.Tint*float(1.5*Tone);
        Look.A=float(Alpha*Veil);
        FVector At=N.P;
        double Wide=Radius;
        At.Z=FMath::Max(At.Z,N.Floor+Radius*.5);
        Nearer(At,Wide,Radius*.45);
        if(N.Tall>1.) {
            // Water is drawn out along the way it flies.
            const FVector Flow=(N.V+Skyward*.5).GetSafeNormal();
            const FVector Y=Flow*Wide*N.Tall,X=FVector::CrossProduct(Flow,At-Eye).GetSafeNormal()*Wide;
            W.Smoke.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Look,Look,N.Shape);
            continue;
        }
        Plain(W.Smoke,At,N.Shape,Wide,Wide,Look,Angle);
    }

    for(int k=W.Sparks.Num()-1;k>=0;k--) {
        auto& S=W.Sparks[k];
        S.Age+=Dt;
        if(S.Age>=S.Life) { W.Sparks.RemoveAtSwap(k,1,EAllowShrinking::No); continue; }
        S.V*=FMath::Exp(-.9*Dt);
        S.V.Z-=S.Pull*Dt;
        S.P+=S.V*Dt;
        const double Floor=FMath::Max(0.,Surface(S.P.X,S.P.Y))+.03;
        if(S.P.Z<Floor && S.V.Z<0.) { S.P.Z=Floor; S.V.Z*=-.38; S.V.X*=.6; S.V.Y*=.6; }
        const double U=S.Age/S.Life,Far=FVector::Dist(S.P,Eye);
        const FVector Tail=S.P-S.V*.034;
        const FVector Across=FVector::CrossProduct(S.V,S.P-Eye).GetSafeNormal()*(S.Wide+Far*.0007);
        FLinearColor Head=S.Tint; Head.G*=float(1.-.5*U); Head.B*=float(1.-U); Head.A=float(1.-U*U);
        FLinearColor End=Head; End.A*=.1f;
        W.Fire.Quad(S.P-Across,S.P+Across,Tail+Across,Tail-Across,Head,End,EPuff::Halo);
    }

    // Real light on whatever stands around, from the three latest fires.
    for(int k=0;k<3;k++) {
        auto* Bulb=W.Flare[k];
        if(!Bulb) continue;
        const int b=W.Blasts.Num()-1-k;
        const bool On=b>=0;
        if(Bulb->IsVisible()!=On) Bulb->SetVisibility(On);
        if(!On) continue;
        const auto& B=W.Blasts[b];
        const double Left=FMath::Max(0.,1.-B.Age/FMath::Max(1.2,B.Burn));
        const double Flicker=.78+.16*FMath::Sin(T*31.+b*2.)+.12*FMath::Sin(T*53.+b)+.08*FMath::Sin(T*17.);
        Bulb->SetWorldLocation((B.P+Skyward*(1.5+FMath::Min(5.,B.Age*6.))+FVector(FMath::Sin(T*23.),FMath::Cos(T*19.),0.)*.4)*100.);
        Bulb->SetIntensity(float(B.Size*(2.3e6*FMath::Exp(-B.Age*7.)+(B.bWater?0.:5.2e5*Left*Flicker))));
    }
    W.Smoke.Flush();
    W.Fire.Flush();
}
