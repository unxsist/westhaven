// The volcano: its smoke, its fire, the light of the streams that run down it, and the steam where the lava meets the sea.
// Every twenty seconds or so it throws up a fan of glowing stones. When that happens follows from the clock alone, so two who play together see the same one.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "IslandSamenWoord.h"
#include "IslandLavaStroom.h"

using namespace island;
using Mask=EIslandMask;

namespace {
double Rise(double A,double B,double X) { const double t=FMath::Clamp((X-A)/(B-A),0.,1.); return t*t*(3.-2.*t); }
double Roll(uint32 N) { N^=N>>16; N*=0x7feb352du; N^=N>>15; N*=0x846ca68bu; N^=N>>16; return N/4294967296.; }
constexpr double Beat=21.;                                   // seconds for one breath of the mountain
struct FBreath { double Since, Force; uint32 Number; };      // seconds since the last eruption, and how big it is
FBreath Breath(double Clock)
{
    for(uint32 n=uint32(FMath::Max(0.,Clock/Beat))+1;;n--) {
        const double At=(n+.62*Roll(n*11u+3u))*Beat;
        if(Clock>=At || n==0) return {FMath::Max(0.,Clock-At),n%5==2?1.5:.55+.5*Roll(n*11u+5u),n};
    }
}
}

void AIslandPilot::VulkaanLeeft(double Dt,double Dark)
{
    auto& H=Heavens; auto& Fire=Vuur.Berg;
    const FVector Crater(VolcanoX,VolcanoY,LavaHeight+4.), EyeM=Camera->GetComponentLocation()*.01;
    const double Range=FVector::Dist(Crater,EyeM); Fire.Glow=0.;
    if(Range>5600.) return;
    const auto& W=Game.weather; const double T=Game.time, Clock=Game.words.on?Game.words.clock:T;
    const FVector Right=Camera->GetRightVector(), Up=Camera->GetUpVector();
    const double Clear=1.-.7*FMath::Max(W.mist,.6*W.rain), Fine=Range*.0016;                 // Fine: what one can still see from here
    FBreath B=Breath(Clock); if(Game.dorp.uitbarsting<14.) B={Game.dorp.uitbarsting,2.2,0x40000000u+uint32(Game.dorp.uitbarstingen)};      // somebody jumped at the needle on the rim until it answered: the greatest of all
    // The glow swells with every eruption and sinks away again; in between it breathes.
    const double Burst=B.Force*FMath::Min(1.,B.Since/.25)*FMath::Exp(-B.Since*.42), Glow=.62+.10*FMath::Sin(T*.9)+.06*FMath::Sin(T*2.3)+.05*FMath::Sin(T*5.1)+1.1*Burst;
    Fire.Glow=Glow;

    const auto Soft=[&](const FVector& At,double Size,const FLinearColor& Tint,Mask Shape=Mask::Halo) {
        const FVector X=Right*Size,Y=Up*Size; H.Shine.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Tint,Tint,Shape);
    };
    // ---- The smoke. Old clouds first: they are above and behind the young ones.
    {
        static const Mask Clouds[]={Mask::Smoke,Mask::Smoke2,Mask::Smoke3,Mask::Smoke2};
        constexpr int Many=58; const double Round=T*.031, Past=FMath::Frac(Round*Many)/Many; const int First=FMath::FloorToInt(Round*Many);
        for(int i=0;i<Many;i++) {
            const uint32 Own=uint32(First-(Many-1-i)); const double Life=FMath::Min(1.,(Many-1-i)/double(Many)+Past);
            const FVector At=Crater+FVector((40.*W.wind+20.)*Life*Life*9.+(Roll(Own*5u+1u)-.5)*52.*FMath::Sqrt(Life),
                (26.*W.wind+9.)*Life*Life*9.+(Roll(Own*5u+2u)-.5)*52.*FMath::Sqrt(Life),16.+450.*Life*(1.-.22*Life));
            const double Billow=(28.+Life*128.)*(.8+.45*Roll(Own*5u+3u)), Lean=Roll(Own*5u+4u)*6.28+(Roll(Own*7u)-.5)*Life*3.;
            // Grey billows that glow from below: by day only in the crater, at night half-way up, and higher with every eruption.
            const double High=FMath::Lerp(5.8,2.4,Dark)/(.75+.45*Glow), Warm=FMath::Square(FMath::Max(0.,1.-Life*High))*(.22+.95*Dark)*Glow;
            const float Ash=float((.30+.30*Life)*FMath::Lerp(1.,.62,Dark));
            const FLinearColor Smoke(Ash*.80f+float(1.25*Warm),Ash*.77f+float(.27*Warm),Ash*.78f+float(.035*Warm),float(.80*FMath::Min(1.,Life*9.)*FMath::Pow(1.-Life,.9)));
            const FVector X=(Right*FMath::Cos(Lean)+Up*FMath::Sin(Lean))*Billow,Y=(Up*FMath::Cos(Lean)-Right*FMath::Sin(Lean))*Billow;
            // The side to the sky is darker than the side to the fire.
            FLinearColor Top=Smoke; Top.R-=float(.45*Warm); Top.G-=float(.10*Warm);
            H.Rain.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Smoke,Top,Clouds[Own%4u]);
        }
    }
    // ---- The light of the lake of lava on the rim and in the air above it.
    if(Range<2600.) Vuur.Hot.Add({Crater+FVector(0.,0.,14.),FLinearColor(1.f,.30f,.05f),3.6+2.2*Glow,58.});
    const double Away=Rise(70.,420.,Range);
    Soft(Crater+FVector(0.,0.,10.),66.+16.*Glow,FLinearColor(1.f,.25f,.035f,float(FMath::Min(1.,(.12+.62*Dark)*(.55+.55*Glow))*Away*Clear)));
    Soft(Crater+FVector(0.,0.,42.),170.+40.*Glow,FLinearColor(1.f,.17f,.02f,float((.02+.26*Dark)*(.4+.6*Glow)*Away*Clear)));

    // ---- An eruption: glowing stones in long arcs, that fall on the slopes and go on glowing there.
    if(B.Number!=Fire.Number) {
        Fire.Number=B.Number; Fire.Stones.Reset();
        if(B.Since<9.) {
            const int Many=int((34+60*B.Force)*Vuur.Thrift);
            for(int i=0;i<Many;i++) {
                const uint32 Own=B.Number*131u+uint32(i)*7u; const double Swing=Roll(Own+1u)*2.*PI, Push=3.+20.*FMath::Square(Roll(Own+2u))*FMath::Sqrt(B.Force);
                Fire.Stones.Add({FVector(FMath::Cos(Swing)*Push,FMath::Sin(Swing)*Push,(42.+28.*FMath::Square(Roll(Own+3u)))*FMath::Sqrt(B.Force)),i*.030*Roll(Own+4u),-1.,FVector::ZeroVector,.5+1.3*FMath::Square(Roll(Own+5u))});
            }
            // It is heard as well, as late as it is far away.
            if(B.Since<1. && Dt>0. && Range<2400.) Vuur.Bangs.Add({T+Range/340.,Crater,1.2,0});
        }
    }
    int Look=4;                                              // so many a frame look up where they will land
    for(auto& S:Fire.Stones) {
        const double Age=B.Since-S.Late; if(Age<0. || Age>15.) continue;
        if(S.Down<0. && Look-->0) {
            // Where it comes down is looked up once, while it is on its way: half-second steps, then halves.
            const auto High=[&](double A) { const FVector P=Crater+S.Way*A; return P.Z-4.905*A*A-Terrain(P.X,P.Y); };
            double A=S.Way.Z/4.905*.7, C=A; for(int i=0;i<24 && High(C)>0.;i++) { A=C; C+=.5; }
            for(int i=0;i<4;i++) { const double M=(A+C)*.5; (High(M)>0.?A:C)=M; }
            S.Down=C; S.Spot=Crater+S.Way*C; S.Spot.Z=FMath::Max(0.,Terrain(S.Spot.X,S.Spot.Y))+.6;
        }
        const double Cool=FMath::Clamp(Age/11.,0.,1.); const FLinearColor Tint(1.f,float(.78*FMath::Pow(1.-Cool,1.7)+.08),float(.42*FMath::Pow(1.-Cool,5.)),float((1.-FMath::Pow(Cool,2.5))*(.45+.55*Dark)*Clear));
        const double Thick=FMath::Max(S.Size,Fine);
        if(S.Down<0. || Age<S.Down) {
            const FVector P=Crater+S.Way*Age-FVector(0.,0.,4.905*Age*Age), Speed=S.Way-FVector(0.,0.,9.81*Age), Back=P-Speed*FMath::Min(Age,.17);
            const FVector Across=FVector::CrossProduct(P-Back,EyeM-P).GetSafeNormal()*Thick;
            FLinearColor End=Tint; End.A*=.1f; H.Shine.Quad(Back-Across,Back+Across,P+Across,P-Across,End,Tint,Mask::Trail);
            Soft(P,Thick*2.6,Tint);
        } else if(S.Spot.Z>.7) { FLinearColor Low=Tint; Low.A*=.8f; Soft(S.Spot,Thick*2.2,Low); }
    }
    // Small sparks that jump out of the lake all the time.
    if(Range<1500.) for(uint32 i=0;i<18;i++) {
        const double Life=FMath::Frac(T*.5+Roll(i*5u+1u)), Swing=Roll(i*5u+2u)*2.*PI, Push=8.+22.*Roll(i*5u+3u);
        Soft(Crater+FVector(FMath::Cos(Swing)*Push*Life,FMath::Sin(Swing)*Push*Life,Life*(70.-56.*Life)),(1.2+Range*.002)*(1.-.5*Life),FLinearColor(1.f,.5f,.1f,float((1.-Life)*(.5+.5*Dark))));
    }

    // ---- The streams: a red breath over the rock beside them, with hot places that travel down.
    if(Dark>.04) for(int i=0;i<Fire.Stream.Num();i++) {
        const FVector4& S=Fire.Stream[i]; const FVector At(S.X,S.Y,S.Z+1.5); const double Near=FVector::Dist(At,EyeM); if(Near>5200.) continue;
        const double Flow=.62+.38*FMath::Sin(i*.55-T*.8)+.18*FMath::Sin(i*.21-T*.33), Close=Rise(14.,90.,Near);
        const float Bright=float(Dark*Clear*Close*Flow*.34);
        Soft(At,S.W*2.6+Near*.0022,FLinearColor(1.f,.27f,.03f,Bright)); Soft(At+FVector(0.,0.,3.),S.W*6.5+Near*.0030,FLinearColor(1.f,.14f,.015f,Bright*.36f));
    }
    // ---- Where they run into the sea: white steam that drifts off, red from below at night, and it hisses and spits.
    for(int32 Which=0;Which<Fire.Seas.Num();Which++) {
        const FVector& Sea=Fire.Seas[Which]; const double Near=FVector::Dist(Sea,EyeM); if(Near>4200.) continue;
        constexpr int Puffs=16; const double Round=T*.085+Which*.37, Past=FMath::Frac(Round*Puffs)/Puffs; const int First=FMath::FloorToInt(Round*Puffs);
        for(int i=0;i<Puffs;i++) {
            const uint32 Own=uint32(First-(Puffs-1-i))+uint32(Which)*977u; const double Life=FMath::Min(1.,(Puffs-1-i)/double(Puffs)+Past);
            const FVector At=Sea+FVector((Roll(Own*5u+1u)-.5)*13.+(22.*W.wind+5.)*Life*1.6,(Roll(Own*5u+2u)-.5)*13.+(14.*W.wind+3.)*Life*1.6,1.5+Life*44.);
            const double Billow=(4.5+Life*17.)*(.8+.4*Roll(Own*5u+3u)), Lean=Roll(Own*5u+4u)*6.28, Warm=.42*Dark*FMath::Square(FMath::Max(0.,1.-Life*3.2))*(.7+.3*Glow);
            const float White=float(FMath::Lerp(.94,.20,Dark)); const FLinearColor Steam(White+float(.9*Warm),White+float(.22*Warm),White+float(.06*Dark),float(.55*FMath::Min(1.,Life*7.)*FMath::Pow(1.-Life,1.2)));
            const FVector X=(Right*FMath::Cos(Lean)+Up*FMath::Sin(Lean))*Billow,Y=(Up*FMath::Cos(Lean)-Right*FMath::Sin(Lean))*Billow;
            H.Rain.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Steam,Steam,Own%2u?Mask::Smoke2:Mask::Smoke3);
        }
        if(Near<900.) Vuur.Hot.Add({Sea+FVector(0.,0.,2.),FLinearColor(1.f,.30f,.05f),1.1,7.});
        if(Near<260. && Dt>0. && T>Fire.Hiss) {
            Fire.Hiss=T+Effects.Random.FRandRange(.5f,1.6f); const FVector At=Sea+FVector(Effects.Random.FRandRange(-4.f,4.f),Effects.Random.FRandRange(-4.f,4.f),.3);
            for(int n=0;n<9;n++) { const double A=Effects.Random.FRandRange(0.f,6.283f); Effects.Emit(At,{FMath::Cos(A)*Effects.Random.FRandRange(.5f,3.f),FMath::Sin(A)*Effects.Random.FRandRange(.5f,3.f),Effects.Random.FRandRange(4.f,9.f)},n<4?FLinearColor(1.f,.42f,.06f,1.f):FLinearColor(.9f,.96f,1.f,.7f),n<4?Mask::Core:Mask::Drop,1.4,.09,.03,9.8); }
            if(Near<120.) Sounds.Play(ESound::zuid_sis,float(.45*FMath::Square(1.-Near/125.)),0.,Effects.Random.FRandRange(.7f,1.1f));
        }
    }
    if(Fire.Vent.Z>0. && FVector::Dist(Fire.Vent,EyeM)<900.) Blijf(EBlijf::Lava,Fire.Vent+FVector(0.,0.,.5),1.5);
    // ---- Thin smoke over the streams near by, where the crust breaks.
    if(Dt>0.) for(int i=0;i<Fire.Stream.Num();i++) {
        const FVector4& S=Fire.Stream[i]; const double Near=FVector::Dist(FVector(S.X,S.Y,S.Z),EyeM); if(Near>240. || Effects.Random.FRand()>Dt*(Near<90.?2.2:.9)) continue;
        auto& M=Effects.Emit(FVector(S.X+Effects.Random.FRandRange(-.5f,.5f)*S.W,S.Y+Effects.Random.FRandRange(-.5f,.5f)*S.W,S.Z+.4),{0.,0.,Effects.Random.FRandRange(.8f,1.7f)},FLinearColor(.46f,.44f,.44f,.20f),Mask::Smoke2,Effects.Random.FRandRange(3.f,5.5f),.5,2.6,-.1,Effects.Random.FRandRange(-.4f,.4f)); M.Wind=1.; M.Drag=.4;
        if(Effects.Random.FRand()<.3) Effects.Emit(FVector(S.X,S.Y,S.Z+.3),{Effects.Random.FRandRange(-.9f,.9f),Effects.Random.FRandRange(-.9f,.9f),Effects.Random.FRandRange(2.f,4.5f)},FLinearColor(1.f,.45f,.08f,1.f),Mask::Core,1.1,.05,.02,6.);
    }
    // ---- Hot feet! Whoever steps on it is off again in one big hop, with smoke under his shoes; nothing hurts. A ride only gets smoking tyres.
    if(Dt>0. && Range<1300.) {
        const Pose& P=Game.Player(); const bool bWalks=Game.active==Foot;
        if(!Game.airborne && Game.riding<0 && P.z-Terrain(P.x,P.y)<1.2 && P.z>.3 && T-Fire.Hop>(bWalks?.25:.12) && stroom::Hot(P.x,P.y)) {
            const FVector Feet(P.x,P.y,P.z+.1); Fire.Hop=T;
            for(int n=0;n<(bWalks?12:4);n++) { const double A=Effects.Random.FRandRange(0.f,6.283f); auto& M=Effects.Emit(Feet,{FMath::Cos(A)*1.3,FMath::Sin(A)*1.3,Effects.Random.FRandRange(.6f,2.4f)},FLinearColor(.72f,.70f,.70f,.55f),Mask::Smoke2,Effects.Random.FRandRange(.8f,1.5f),.18,.8,-.4,Effects.Random.FRandRange(-1.f,1.f)); M.Drag=1.4; if(n%2) Effects.Emit(Feet,{FMath::Cos(A)*2.,FMath::Sin(A)*2.,Effects.Random.FRandRange(2.f,4.f)},FLinearColor(1.f,.5f,.1f,1.f),Mask::Core,.7,.05,.02,9.); }
            if(bWalks) { Game.fleet[Foot].vz=9.2; Game.airborne=true; Sounds.Play(ESound::boing,.55,0.,1.25); }
            Sounds.Play(ESound::sissen,bWalks?.6:.3,0.,Effects.Random.FRandRange(.95f,1.2f));
        }
    }
}
