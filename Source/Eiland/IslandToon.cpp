// Ready effects for everybody: Toon(...) happens once, Blijf(...) is called every frame for as long as it lasts. Whoever makes something new takes one of these, so that
// everything that puffs, splashes, glitters or burns looks as if one hand made it. Sizes are in metres or times life size, places in metres of the world. Further off there are fewer
// and bigger pieces, and out of sight there is nothing.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"

using namespace island;

void AIslandPilot::Toon(EToon What,const FVector& At,double Size,const FVector& Along)
{
    using Mask=EIslandMask; using FMote=FIslandEffects::FMote;
    auto& Fx=Effects; const FVector Eye=Camera->GetComponentLocation()*.01; const double Far=FVector::Dist(At,Eye);
    if(!FMath::IsFinite(Size) || At.ContainsNaN() || Along.ContainsNaN() || Far>140.+60.*Size) return;
    Size=FMath::Clamp(Size,.05,8.);
    const double Less=FMath::Clamp(1.2-Far/110.,.35,1.), Root=FMath::Sqrt(Size);
    const auto Any=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const auto Many=[&](double N) { return FMath::Max(1,int(N*Less)); };
    const auto Round=[&](double A) { return FVector(FMath::Cos(A),FMath::Sin(A),0.); };
    const auto Ball=[&] { const double Z=Any(-.35,1.), A=Any(0.,2.*PI), R=FMath::Sqrt(FMath::Max(0.,1.-Z*Z)); return FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Z); };
    // What the ground under it is made of: dust, sand or snow.
    const auto Soil=[&] {
        const double White=FMath::Max(Game.weather.white,Snowfield(At.X,At.Y,At.Z)), Sandy=FMath::Max(Strand(At.X,At.Y),Desert(At.X,At.Y));
        return FMath::Lerp(FMath::Lerp(FLinearColor(.52f,.47f,.38f,.30f),FLinearColor(.74f,.59f,.40f,.40f),float(Sandy)),FLinearColor(.95f,.97f,1.f,.45f),float(White));
    };
    switch(What) {
    case EToon::Pof:
        // Something appears or is gone: a soft white cloud that rolls out, with a few sparkles in it.
        for(int i=0;i<Many(16);i++) { const FVector D=Ball(); auto& M=Fx.Emit(At+D*.18*Size,D*Any(1.2,3.4)*Root+Along,FLinearColor(.97f,.98f,1.f,.55f),Mask::Smoke,Any(.5,1.05)*Root,.22*Size,.75*Size,-.2,Any(-1.4,1.4)); M.Drag=3.2; M.Wind=.5; }
        for(int i=0;i<Many(10);i++) { auto& M=Fx.Emit(At,Ball()*Any(2.,5.)*Root,FLinearColor(1.f,.93f,.62f,1.f),Mask::Glint,Any(.4,.8),Any(.05,.12)*Root,0.,2.,Any(-2.,2.)); M.Drag=2.4; }
        break;
    case EToon::Plons: MakeSplash(At,Size,Along); break;
    case EToon::Vonken:
        // Iron on iron or on stone.
        // Streaks that bounce (IslandBoom.cpp), and a few that go on glowing.
        for(int i=0;i<Many(52);i++) Wreck.Spark(At,Ball()*Any(2.,9.)*Root+Along*Any(.5,1.),Any(.25,.9),Any(.014,.030)*Root,FLinearColor(1.f,float(Any(.50,.86)),float(Any(.12,.42)),1.f),14.);
        for(int i=0;i<Many(14);i++) { auto& M=Fx.Emit(At,Ball()*Any(1.5,6.)*Root+Along*Any(.5,1.),FLinearColor(1.f,float(Any(.55,.85)),float(Any(.18,.4)),1.f),Mask::Core,Any(.3,.9),Any(.018,.034)*Root,0.,9.8); M.Drag=.7; }
        Fx.Emit(At,FVector::ZeroVector,FLinearColor(1.f,.8f,.45f,.7f),Mask::Halo,.10,.25*Size,3.*Size,0.);
        if(Far<50.) Flare(At,FLinearColor(1.f,.62f,.25f),320.*Size,7.*Root,.14);
        break;
    case EToon::Confetti: {
        const FLinearColor Shades[]={{.98f,.20f,.18f},{1.f,.66f,.05f},{.16f,.74f,.30f},{.12f,.48f,1.f},{.82f,.24f,.86f},{1.f,.92f,.25f}};
        for(int i=0;i<Many(120);i++) { auto& M=Fx.Emit(At,FVector(Any(-1.2,1.2),Any(-1.2,1.2),Any(1.6,3.6))*2.6*Root+Along,Shades[Fx.Random.RandRange(0,5)],i%5?Mask::Paper:Mask::Leaf,Any(2.4,4.8),Any(.045,.085)*Root,0.,3.,Any(-7.,7.)); M.Drag=1.5; M.Wind=.7; }
        for(int i=0;i<Many(9);i++) { auto& M=Fx.Emit(At,FVector(Any(-1.,1.),Any(-1.,1.),Any(1.8,3.))*2.1*Root+Along,Shades[Fx.Random.RandRange(0,5)],Mask::Paper,Any(2.4,3.6),.04,0.,2.6,Any(-3.,3.)); M.Pose=FMote::Streamer; M.Drag=1.4; M.Wind=.6; }
        break; }
    case EToon::Glitter: Sprinkle(At,vuur::Soort::Glitter,Size,vuur::Gold,vuur::White); break;
    case EToon::Stofring: {
        // Something heavy comes down: the dust runs away over the ground.
        const FLinearColor Dust=Soil(); const double Turn=Any(0.,6.28); const int N=Many(26);
        for(int i=0;i<N;i++) { const FVector Out=Round(Turn+i*2.*PI/N+Any(-.1,.1)); auto& M=Fx.Emit(At+Out*.35*Size+FVector(0.,0.,.12),Out*Any(3.4,6.4)*Root+FVector(0.,0.,Any(.1,.9)),Dust.CopyWithNewOpacity(FMath::Min(1.f,Dust.A*1.5f)),Mask::Dust,Any(.9,1.8)*Root,.28*Size,1.05*Size,-.05,Any(-1.,1.)); M.Drag=2.9; M.Wind=.7; }
        for(int i=0;i<Many(18);i++) { FLinearColor C=Dust*.55f; C.A=1.f; Fx.Emit(At+Round(Any(0.,6.28))*Any(.1,.5)*Size,Round(Any(0.,6.28))*Any(.6,2.6)*Root+FVector(0.,0.,Any(1.5,4.5)*Root),C,Mask::Paper,Any(.4,.9),Any(.020,.055)*Root,0.,9.8,Any(-9.,9.)); }
        break; }
    case EToon::Bladeren: {
        const bool bAutumn=Fx.Random.FRand()<.35f;
        for(int i=0;i<Many(46);i++) { const FLinearColor C=bAutumn?FMath::Lerp(FLinearColor(.55f,.20f,.04f),FLinearColor(.75f,.50f,.08f),Fx.Random.FRand()):FMath::Lerp(FLinearColor(.10f,.26f,.05f),FLinearColor(.28f,.44f,.09f),Fx.Random.FRand());
            auto& M=Fx.Emit(At+Ball()*.4*Size,Ball()*Any(.8,3.)*Root+Along,C,Mask::Leaf,Any(1.8,4.),Any(.055,.105),0.,1.7,Any(-5.,5.)); M.Drag=1.6; M.Wind=.9; }
        break; }
    case EToon::Sneeuw:
        for(int i=0;i<Many(18);i++) { const FVector D=Ball(); auto& M=Fx.Emit(At+D*.2*Size,D*Any(1.,3.4)*Root+Along,FLinearColor(.96f,.98f,1.f,.58f),Mask::Smoke,Any(.7,1.6),.22*Size,.8*Size,.5,Any(-1.,1.)); M.Drag=2.6; M.Wind=.8; }
        for(int i=0;i<Many(64);i++) { auto& M=Fx.Emit(At,Ball()*Any(1.,5.4)*Root+Along,FLinearColor(1.f,1.f,1.f,.95f),i%7?Mask::Halo:Mask::Glint,Any(.6,1.6),i%7?Any(.022,.055)*Root:Any(.06,.14)*Root,0.,5.5); M.Drag=1.1; }
        break;
    case EToon::Veren:
        // They rock down slowly, and take their time over it.
        for(int i=0;i<Many(18);i++) { const float W=float(Any(.82,1.)); auto& M=Fx.Emit(At+Ball()*.25*Size,Ball()*Any(1.,3.2)*Root+Along,FLinearColor(W,W*.98f,W*.94f),Mask::Leaf,Any(2.8,5.4),Any(.055,.105),0.,.9,Any(-2.4,2.4)); M.Drag=2.4; M.Wind=.8; }
        break;
    case EToon::Bubbels:
        for(int i=0;i<Many(20);i++) { const double R=Any(.045,.150)*Root; auto& M=Fx.Emit(At+Ball()*.3*Size,Ball()*Any(.2,1.)+Along+FVector(0.,0.,.3),FLinearColor(.80f,.93f,1.f,.72f),Mask::Drop,Any(1.8,4.2),R,0.,-.12,Any(-.5,.5)); M.Pose=FMote::Facing; M.Drag=1.4; M.Wind=.9;
            auto& G=Fx.Emit(M.P+FVector(0.,0.,R*.5),M.Velocity,FLinearColor(1.f,.97f,1.f,.8f),Mask::Glint,M.Life,R*.7,0.,-.12,Any(-1.,1.)); G.Drag=1.4; G.Wind=.9; }
        break;
    case EToon::Hartjes: {
        // Hearts that float up, each drawn out of little lights: for whoever is stroked, hugged or kissed.
        const FVector Right=Camera->GetRightVector(), Up=Camera->GetUpVector(); const int N=FMath::Clamp(int(3.*Root*Less+.5),1,6);
        for(int h=0;h<N;h++) {
            const double R=Any(.12,.19)*Root, Late=h*.16, Life=Any(1.4,2.1); const FVector Mid=At+(Right*Any(-.4,.4)+Up*Any(0.,.25))*Size, Go=FVector(0.,0.,Any(.45,.8))*Root+Right*Any(-.22,.22)+Along; const FLinearColor C=FMath::Lerp(FLinearColor(.95f,.03f,.10f,1.f),FLinearColor(1.f,.22f,.42f,1.f),Fx.Random.FRand());
            // Shining beads close together by day, and a glow round them after dark.
            { auto& M=Fx.Emit(Mid,Go,FLinearColor(1.f,.16f,.30f,.42f),Mask::Halo,Life,R*2.3,0.,0.); M.Age=-Late; }
            for(int i=0;i<27;i++) {
                const bool bEdge=i<18; const double A=(bEdge?i/18.:(i-18)/9.)*2.*PI, S=FMath::Sin(A), X=S*S*S, Y=(13.*FMath::Cos(A)-5.*FMath::Cos(2.*A)-2.*FMath::Cos(3.*A)-FMath::Cos(4.*A))/16., In=bEdge?1.:.48;
                auto& M=Fx.Emit(Mid+(Right*X+Up*Y)*R*In,Go,C,Mask::Drop,Life,R*(bEdge?.21:.40),0.,0.); M.Pose=FMote::Facing; M.Age=-Late;
            }
        }
        break; }
    case EToon::Steentjes:
        // Pebbles and grit that jump up.
        for(int i=0;i<Many(40);i++) { const float G=float(Any(.16,.42)); Fx.Emit(At,Ball()*Any(1.,4.)*Root+Along+FVector(0.,0.,1.2),FLinearColor(G,G*.95f,G*.88f),Mask::Paper,Any(.6,1.2),Any(.020,.060)*Root,0.,9.8,Any(-10.,10.)); }
        { FLinearColor Dust=Soil(); for(int i=0;i<Many(8);i++) { auto& M=Fx.Emit(At,Ball()*Any(.4,1.4)*Root,Dust,Mask::Dust,Any(.7,1.4),.16*Size,.5*Size,-.05,Any(-1.,1.)); M.Drag=2.; M.Wind=.8; } }
        break;
    default: break;
    }
}

// Every frame, for as long as it goes on. Dt is what this picture takes; without it nothing is added.
void AIslandPilot::Blijf(EBlijf What,const FVector& At,double Size,const FVector& Along)
{
    using Mask=EIslandMask; using FMote=FIslandEffects::FMote;
    auto& Fx=Effects; const double T=Game.time, Dt=FMath::Clamp(EffectTick,0.,.05); const FVector Eye=Camera->GetComponentLocation()*.01; const double Far=FVector::Dist(At,Eye);
    if(Dt<=0. || !FMath::IsFinite(Size) || At.ContainsNaN() || Along.ContainsNaN() || Far>260.+80.*Size) return;
    Size=FMath::Clamp(Size,.05,12.);
    const double Less=FMath::Clamp(1.25-Far/120.,.15,1.), Fat=1./FMath::Sqrt(Less), Root=FMath::Sqrt(Size), Night=Game.weather.Night();
    const auto Any=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    // So many a second on average, and never more than a few in one picture.
    const auto Times=[&](double Rate) { const double N=Rate*Less*Dt; int K=int(N); if(Fx.Random.FRand()<N-K) K++; return FMath::Min(K,8); };
    const auto Round=[&](double A) { return FVector(FMath::Cos(A),FMath::Sin(A),0.); };
    switch(What) {
    case EBlijf::Kampvuur: case EBlijf::Fakkel: {
        const bool bTorch=What==EBlijf::Fakkel; const double S=bTorch?Size*.34:Size;
        for(int k=Times(bTorch?24.:38.);k>0;k--) { const FVector Off=Round(Any(0.,6.28))*FMath::Sqrt(Any(0.,1.))*.34*S; auto& M=Fx.Emit(At+Off,Along+FVector(-Off.X*1.3,-Off.Y*1.3,Any(1.,2.3)*FMath::Sqrt(S)),FLinearColor(1.f,.5f,.05f,.92f),Mask::Core,Any(.35,.75)*FMath::Sqrt(S),FMath::Max(.145,.26*S)*Fat,-.10,-1.,Any(-1.5,1.5)); M.Wind=.35; M.Drag=.3; }
        for(int k=Times(bTorch?3.:7.);k>0;k--) { auto& M=Fx.Emit(At+FVector(0.,0.,.5*S),FVector(Any(-.5,.5),Any(-.5,.5),Any(1.4,3.4)),FLinearColor(1.f,.58f,.16f,1.f),Mask::Core,Any(.7,1.7),Any(.007,.013),0.,-.7); M.Wind=1.; M.Drag=.7; }
        for(int k=Times(bTorch?2.:5.);k>0;k--) { auto& M=Fx.Emit(At+FVector(0.,0.,1.*S),FVector(Any(-.2,.2),Any(-.2,.2),Any(1.1,1.8)),FLinearColor(.22f,.21f,.20f,.24f),Mask::Smoke,Any(2.2,3.8),.24*S*Fat,.42*S*Fat,-.22,Any(-.6,.6)); M.Wind=1.; M.Drag=.5; }
        const double Flick=.84+.10*FMath::Sin(T*17.+At.X)+.06*FMath::Sin(T*31.+At.Y); const FVector Heart=At+FVector(0.,0.,.45*S);
        Fx.Emit(Heart,FVector::ZeroVector,FLinearColor(1.f,.42f,.08f,float((.05+.12*Night)*Flick)),Mask::Halo,Dt*1.6,1.5*S,0.,0.);
        Vuur.Hot.Add({Heart,FLinearColor(1.f,.36f,.07f),.9*Flick*S,3.});
        if(Far<70. && Fx.Random.FRand()<Dt*11.) Flare(Heart+FVector(0.,0.,.35),FLinearColor(1.f,.50f,.16f),1100.*S*(.2+.8*Night)*Flick,11.*FMath::Sqrt(S)+4.,.26);
        break; }
    case EBlijf::Rook:
        for(int k=Times(9.);k>0;k--) { const float G=float(Any(.55,.75)); auto& M=Fx.Emit(At+Round(Any(0.,6.28))*Any(0.,.12)*Size,Along+FVector(Any(-.15,.15),Any(-.15,.15),Any(.9,1.6)*Root),FLinearColor(G,G*.98f,G*.95f,.26f),Mask::Smoke,Any(3.,5.5),.16*Size*Fat,.38*Size*Fat,-.10,Any(-.5,.5)); M.Wind=1.; M.Drag=.5; }
        break;
    case EBlijf::Stoom:
        // White, quick at first, and gone soon: a kettle, a hot spring, a pipe.
        for(int k=Times(16.);k>0;k--) { auto& M=Fx.Emit(At+Round(Any(0.,6.28))*Any(0.,.1)*Size,Along+FVector(Any(-.2,.2),Any(-.2,.2),Any(1.2,2.6)*Root),FLinearColor(.95f,.97f,1.f,.24f),Mask::Smoke,Any(1.1,2.4),.12*Size*Fat,.52*Size*Fat,-.25,Any(-.8,.8)); M.Wind=.9; M.Drag=1.; }
        break;
    case EBlijf::Nevel:
        // The foot of a waterfall: fine water that hangs and drifts, and drops that jump up out of it. Size: how wide it is.
        for(int k=Times(9.*FMath::Min(3.,Size));k>0;k--) { const FVector Off=Round(Any(0.,6.28))*FMath::Sqrt(Any(0.,1.))*Size; auto& M=Fx.Emit(At+Off,Off.GetSafeNormal()*Any(.3,1.2)+Along+FVector(0.,0.,Any(.6,2.2)),FLinearColor(.90f,.96f,1.f,.18f),Mask::Smoke,Any(2.,4.),.7*Root*Fat,.9*Root*Fat,-.04,Any(-.3,.3)); M.Wind=1.; M.Drag=.8; }
        if(Far<80.) for(int k=Times(22.*FMath::Min(3.,Size));k>0;k--) { const FVector Off=Round(Any(0.,6.28))*FMath::Sqrt(Any(0.,1.))*Size*.7; Fx.Emit(At+Off,Off.GetSafeNormal()*Any(.4,2.)+FVector(0.,0.,Any(1.5,4.5)),FLinearColor(.84f,.95f,1.f,.9f),k%3?Mask::Drop:Mask::Spray,Any(.4,.9),k%3?Any(.012,.036):.22,k%3?0.:.8,9.8); }
        break;
    case EBlijf::Geiser:
        // A column that stands as long as it is called, with steam blowing off its top. Size 1 is eight metres high.
        for(int k=Times(26.);k>0;k--) { auto& M=Fx.Emit(At+Round(Any(0.,6.28))*Any(0.,.25)*Size,Along+FVector(Any(-.7,.7),Any(-.7,.7),0.),FLinearColor(.80f,.93f,.98f,.9f),Mask::Splash,Any(.8,1.3)*FMath::Pow(Size,.35),Any(.55,1.)*Size,Any(5.,9.)*Size,0.); M.Pose=FMote::Standing; }
        if(Far<150.) for(int k=Times(70.);k>0;k--) { auto& M=Fx.Emit(At,FVector(Any(-1.3,1.3),Any(-1.3,1.3),Any(8.,13.))*Root,FLinearColor(.84f,.95f,1.f,.95f),Mask::Drop,Any(1.3,2.3)*Root,Any(.02,.055)*Root,0.,9.8); M.Drag=.15; }
        for(int k=Times(12.);k>0;k--) { auto& M=Fx.Emit(At+FVector(0.,0.,Any(3.,8.)*Size),FVector(Any(-.8,.8),Any(-.8,.8),Any(1.,2.4)),FLinearColor(.95f,.97f,1.f,.26f),Mask::Smoke,Any(2.4,4.5),.8*Size*Fat,.9*Size*Fat,-.15,Any(-.4,.4)); M.Wind=1.1; M.Drag=.7; }
        break;
    case EBlijf::Sterrenspoor:
        // Magic dust behind something that moves: it stays hanging, sinks, and twinkles out.
        for(int k=Times(64.);k>0;k--) { const double Pick=Any(0.,1.); auto& M=Fx.Emit(At+Fx.Random.VRand()*.12*Size,Along*Any(.1,.35)+Fx.Random.VRand()*.25,Pick<.5?FLinearColor(1.f,.84f,.36f,1.f):Pick<.8?FLinearColor(1.f,.97f,.86f,1.f):FLinearColor(.62f,.80f,1.f,1.f),k%2?Mask::Glint:Mask::Halo,Any(.7,1.8),(k%2?Any(.07,.17):Any(.025,.06))*Root*Fat,0.,.35,Any(-1.5,1.5)); M.Drag=1.6; M.Wind=.3; }
        break;
    case EBlijf::Stofhoos: {
        // A dust devil: it winds itself up out of what lies there. Size 1 is about six metres high.
        const double Sandy=FMath::Max(Strand(At.X,At.Y),Desert(At.X,At.Y)); const FLinearColor Dust=FMath::Lerp(FLinearColor(.50f,.43f,.32f,.36f),FLinearColor(.76f,.45f,.25f,.50f),float(Sandy));
        for(int k=Times(52.);k>0;k--) { const double Up=Any(0.,1.), A=T*(5.-2.6*Up)+Any(0.,6.28), R=(.25+1.1*Up*Up)*Size; const FVector Out=Round(A); auto& M=Fx.Emit(At+Out*R+FVector(0.,0.,Up*5.*Size),FVector(-Out.Y,Out.X,0.)*(3.4-1.4*Up)*Root-Out*.9+Along+FVector(0.,0.,Any(1.2,2.4)),Dust,Mask::Dust,Any(.8,1.6),(.30+.48*Up)*Size*Fat,.3*Size*Fat,0.,Any(-1.,1.)); M.Wind=.6; M.Drag=.6; }
        if(Far<60.) for(int k=Times(9.);k>0;k--) { const FVector Out=Round(Any(0.,6.28)); Fx.Emit(At+Out*.4*Size,FVector(-Out.Y,Out.X,0.)*3.*Root+FVector(0.,0.,Any(1.5,4.)),FMath::Lerp(FLinearColor(.40f,.28f,.10f),FLinearColor(.24f,.32f,.10f),Fx.Random.FRand()),Mask::Leaf,Any(1.,2.),Any(.03,.06),0.,1.,Any(-6.,6.)).Drag=.5; }
        break; }
    case EBlijf::Lava: {
        // Clots that are thrown up out of a hole, with a glow over it.
        for(int k=Times(15.);k>0;k--) { auto& M=Fx.Emit(At+Round(Any(0.,6.28))*Any(0.,.4)*Size,Along+FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(4.,9.))*Root,FLinearColor(1.f,float(Any(.28,.55)),.05f,1.f),Mask::Core,Any(.9,1.7)*Root,Any(.03,.10)*Root,0.,9.8); M.Drag=.1; }
        for(int k=Times(6.);k>0;k--) { auto& M=Fx.Emit(At,FVector(Any(-.4,.4),Any(-.4,.4),Any(1.2,2.4)),FLinearColor(.20f,.16f,.15f,.34f),Mask::Smoke,Any(2.4,4.6),.6*Size*Fat,.8*Size*Fat,-.2,Any(-.5,.5)); M.Wind=1.; M.Drag=.5; }
        Vuur.Hot.Add({At+FVector(0.,0.,.8*Size),FLinearColor(1.f,.30f,.05f),1.4*Size,4.*Root});
        if(Far<150. && Fx.Random.FRand()<Dt*9.) Flare(At+FVector(0.,0.,1.2*Size),FLinearColor(1.f,.34f,.08f),2400.*Size*(.3+.7*Night),24.*Root,.3);
        break; }
    default: break;
    }
}
