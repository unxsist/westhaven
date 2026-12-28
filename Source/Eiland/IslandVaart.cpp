// The feeling of speed low over the sea and the land, and the lamps that run along the strip a plane comes down on (round eight).
// Only what is seen: how it flies is in IslandWing.cpp and IslandHulpVlucht.cpp. The lens opens a little in IslandView.cpp.
#include "IslandGame.h"
#include "IslandEffects.h"
#include "IslandStrook.h"
#include "Camera/CameraComponent.h"
#include "Misc/ScopeExit.h"

using namespace island;

void AIslandPilot::AnimateLowFlight(double Dt)
{
    if(Dt<=0. || !Game.Flying() || Game.wens.oud) return;
#if WITH_EDITOR
    // What it costs, once every three hundred pictures in the log of a film or a test.
    static double Spent=0.; static int Pictures=0;
    const double Began=FPlatformTime::Seconds();
    ON_SCOPE_EXIT { Spent+=FPlatformTime::Seconds()-Began; if(++Pictures>=300) { UE_LOG(LogTemp,Display,TEXT("ISLAND_LOWFLIGHT %.4f ms a picture"),Spent*1000./Pictures); Spent=0.; Pictures=0; } };
#endif
    using Mask=EIslandMask;
    auto& Fx=Effects;
    const auto Sample=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const double T=Game.time;
    if(T<LowFast.Next-1. || T<LowFast.Mote-1.) LowFast=FLowFast{};
    const Pose& P=Game.Player();
    const Model& Type=Game.Ride();
    const FVector Eye=Camera->GetComponentLocation()*.01, Sky=FVector::UpVector, Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Ahead.Y,Ahead.X,0.);

    // ---- The strip: two rows of lamps, and light that runs along them to where the wheels will touch.
    if(const int Which=Game.stuurhand.vlucht.strip; Which>=0) {
        const auto& B=strook::Strips[Which];
        const bool bBack=Game.stuurhand.vlucht.back;
        const FVector From(bBack?B.x1:B.x0,bBack?B.y1:B.y0,B.z+.35), To(bBack?B.x0:B.x1,bBack?B.y0:B.y1,B.z+.35);
        const double Long=FVector::Dist2D(From,To); const FVector Way=(To-From)/Long, Wide=FVector(-Way.Y,Way.X,0.)*(B.half-1.);
        const FVector View=Camera->GetForwardVector();
        const FVector X=FVector::CrossProduct(Sky,View).GetSafeNormal();
        LowFast.Lit=FMath::Min(1.,LowFast.Lit+Dt*1.5);
        for(int k=0;k<26;k++) {
            const double S=k*14.; if(S>Long) break;
            // Every second and a half a light sets off at the beginning, and it is brightest where it is just now.
            const double Runs=FMath::Fmod(T*170.-S,255.), Now=Runs>=0.?FMath::Exp(-Runs/34.):FMath::Exp(-(Runs+255.)/34.);
            for(double D:{-1.,1.,-.5,0.,.5}) {
                if(k && FMath::Abs(D)<1.) continue;                       // green, right across, is where the strip begins
                const FVector At=From+Way*S+Wide*D; const double Far=FVector::Dist(At,Eye);
                if(Far<6. || Far>1500. || FVector::DotProduct(At-Eye,View)<0.) continue;
                // A lamp of its own colour, so that it is seen in full sun as well, and its light round it. From far off as large as from nearby.
                const double Size=FMath::Max(.46,Far*.0062)*(1.+.7*Now);
                const FLinearColor Tint=k?FMath::Lerp(FLinearColor(1.f,.36f,.02f),FLinearColor(1.f,.93f,.45f),float(Now)):FLinearColor(.06f,.95f,.20f);
                const FVector Y=FVector::CrossProduct(View,X)*Size, Z=X*Size, Up=At+Sky*Size*.6;
                const auto Dot=[&](FEffectBatch& In,double Big,double Much,EIslandMask Shape) { const FLinearColor C=Tint.CopyWithNewOpacity(float(LowFast.Lit*Much)); In.Quad(Up-(Z+Y)*Big,Up-(Z-Y)*Big,Up+(Z+Y)*Big,Up+(Z-Y)*Big,C,C,Shape); };
                const FLinearColor Rim(.20f,.05f,.0f,float(.62*LowFast.Lit)); Fx.Cloud.Quad(Up-(Z+Y)*1.55,Up-(Z-Y)*1.55,Up+(Z+Y)*1.55,Up+(Z-Y)*1.55,Rim,Rim,Mask::Core);       // on pale sand too
                Dot(Fx.Cloud,1.05,1.,Mask::Core); Dot(Fx.Cloud,.85,1.,Mask::Core); Dot(Fx.Light,3.,.22+.6*Now,Mask::Halo);
            }
        }
    } else LowFast.Lit=0.;

    // ---- The sea torn open behind him: white on the water in two lines, and a thin curtain of spray that rises from them and falls back.
    for(int k=0;k<2;k++) {
        auto& Line=LowFast.Sea[k]; constexpr double Life=1.9;
        while(Line.Num() && (T-Line[0].Time>Life || T<Line[0].Time-.1)) Line.RemoveAt(0);
        for(int i=1;i<Line.Num();i++) {
            const auto &A=Line[i-1],&B=Line[i]; if(B.Time-A.Time>.2) continue;                  // here he was higher for a moment
            const FVector Along=(B.P-A.P).GetSafeNormal2D(), Out=FVector(-Along.Y,Along.X,0.)*(k?1.:-1.);
            const auto End=[&](const FLowFast::FWake& N,FVector& In,FVector& Off,FVector& Foot,FVector& Top,FLinearColor& Flat,FLinearColor& Veil) {
                const double Age=FMath::Clamp((T-N.Time)/Life,0.,1.), Fade=FMath::Pow(1.-Age,1.3)*N.Much, Wide=.36+1.15*Age, High=N.Rise*FMath::Sin(FMath::Min(1.,Age*1.9)*PI)*1.9;
                const FVector Mid=N.P+Out*(2.6*Age); In=Mid-Out*Wide; Off=Mid+Out*Wide; Foot=Mid-Sky*High*.45; Top=Mid+Sky*High+Out*High*.55;
                Flat=FLinearColor(.90f,.98f,1.f,float(.85*Fade)); Veil=FLinearColor(.93f,.985f,1.f,float(.55*Fade));
            };
            FVector In0,Off0,Foot0,Top0,In1,Off1,Foot1,Top1; FLinearColor Flat0,Veil0,Flat1,Veil1; End(A,In0,Off0,Foot0,Top0,Flat0,Veil0); End(B,In1,Off1,Foot1,Top1,Flat1,Veil1);
            Fx.Cloud.Quad(In0,Off0,Off1,In1,Flat0,Flat1,Mask::Trail); Fx.Cloud.Quad(Foot0,Top0,Top1,Foot1,Veil0,Veil1,Mask::Trail);
        }
    }

    // ---- Low and fast.
    if(!Game.airborne) return;
    const double Under=FMath::Max(0.,Game.Floor(P.x,P.y,P.z)), High=P.z-Under, Fast=FMath::Clamp((P.speed-18.)/45.,0.,1.5);
    const double Near=FMath::Clamp(1.-(High-2.)/24.,0.,1.);
    if(Near<=0. || Fast<=.05) return;
    // The wind past his ears: hardly there up high, and rising when the sea or the grass comes close.
    Sounds.Hold(ESound::wind_fast,.05+.34*Near*FMath::Min(1.,Fast),.82+.22*FMath::Min(1.2,Fast));
    const bool bWet=Surface(P.x,P.y)<.2 && Terrain(P.x,P.y)<.2;
    const double White=FMath::Max(Snowfield(P.x,P.y,Under),Game.weather.white), Red=Desert(P.x,P.y), Loose=FMath::Max3(White,Red,Strand(P.x,P.y));
    const bool bHard=!bWet && Game.paved && Game.paved(P.x,P.y,Under);
    const FLinearColor Earth=FMath::Lerp(FMath::Lerp(FLinearColor(.66f,.60f,.48f),FLinearColor(.76f,.44f,.24f),float(Red)),FLinearColor(.95f,.975f,1.f),float(White));
    const FVector Below(P.x,P.y,Under+.15);
    if(bWet) for(int k=0;k<2;k++) {
        FVector At=Below-Ahead*.12*Type.length+Side*(k?1.:-1.)*FMath::Clamp(Type.width*.5,2.,16.)*.36; At.Z=WaterTop(At)+.07; auto& Line=LowFast.Sea[k];
        if(const float Much=float(FMath::Pow(Near,1.5)*FMath::Min(1.,Fast*1.15)); Much>.10f && (!Line.Num() || FVector::DistSquared2D(Line.Last().P,At)>4.)) Line.Add({At,T,Much*float(Sample(.65,1.)),Much*float(Sample(.55,1.2))});
    }
    if(T>=LowFast.Next) {
        LowFast.Next=T+.026/Fx.Thrift;
        const double Hard=FMath::Pow(Near,1.5)*FMath::Min(1.,Fast*1.15), Half=FMath::Clamp(Type.width*.5,2.,16.);
        if(bWet) {
            // The air under the wings tears the sea open: a line of spray on either side, that falls back behind it, and white on the water.
            if(Hard>.12) for(double D:{-1.,1.}) {
                FVector At=Below-Ahead*Sample(.0,.4)*Type.length+Side*D*Half*Sample(.32,.44); At.Z=WaterTop(At)+.1;
                if(Fx.Random.FRand()<.55f) { auto& M=Fx.Emit(At,Ahead*P.speed*Sample(.05,.22)+Side*D*Sample(1.5,4.)*(1.+Hard)+Sky*Sample(1.2,4.)*Hard,FLinearColor(.90f,.98f,1.f,float(.14+.24*Hard)),Mask::Spray,Sample(.6,1.1),.22+.2*Hard,2.2,6.,Sample(-1.,1.)); M.Drag=.9; M.Wind=.6; }
                for(int n=0;n<2;n++) Fx.Emit(At,Ahead*P.speed*Sample(.1,.4)+Side*D*Sample(1.,6.)+Sky*Sample(2.,7.)*Hard,FLinearColor(.88f,.97f,1.f,.95f),Mask::Drop,Sample(.6,1.2),Sample(.03,.075),0.,9.);
            }
        } else if(!bHard && Hard>.05) {
            // Over grass, sand and snow it draws a cloud behind it, and whatever lies loose jumps up.
            const FVector At=Below-Ahead*Sample(.3,.8)*Type.length+Side*Sample(-.35,.35)*Half;
            auto& M=Fx.Emit(At,Ahead*P.speed*Sample(.04,.16)+Side*Sample(-2.,2.)+Sky*Sample(.4,2.2),Earth.CopyWithNewOpacity(float((.14+.30*Loose)*Hard)),Mask::Dust,Sample(.9,1.8),.6,2.4,-.2,Sample(-.6,.6)); M.Drag=1.1; M.Wind=1.;
        }
    }
    // What hangs in the air stands still, and he shoots past it: leaves and blades over land, flakes over snow, drops of foam over the sea.
    if(T>=LowFast.Mote) {
        LowFast.Mote=T+.05/(FMath::Max(.25,Near*Fast)*Fx.Thrift);
        const double D=Fx.Random.FRand()<.5f?-1.:1.;
        FVector At=FVector(P.x,P.y,0.)+Ahead*(P.speed*Sample(.7,1.2))+Side*D*Sample(3.,15.);
        const double Ground=FMath::Max(0.,Game.Floor(At.X,At.Y,P.z+3.));
        At.Z=FMath::Max(Ground+.6,P.z+Sample(-3.5,4.));
        const FLinearColor Bit=bWet?FLinearColor(.90f,.98f,1.f,.75f):White>.4?FLinearColor(1.f,1.f,1.f,.9f):Loose>.4?(Earth*.8f).CopyWithNewOpacity(.95f):FMath::Lerp(FLinearColor(.16f,.36f,.05f),FLinearColor(.80f,.52f,.08f),float(Sample(0.,1.))).CopyWithNewOpacity(1.f);
        auto& M=Fx.Emit(At,FVector(Sample(-.6,.6),Sample(-.6,.6),bWet?1.:-.3),Bit,bWet?Mask::Drop:White>.4?Mask::Halo:Loose>.4?Mask::Paper:Mask::Leaf,1.7,bWet?Sample(.03,.06):Sample(.05,.11),0.,bWet?1.:.4,Sample(-7.,7.)); M.Wind=1.;
    }
}
