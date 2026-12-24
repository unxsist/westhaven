// The great control tower, drawn and heard: the button, the gate of water in three kinds (a rainbow in it, water in colours, bubbles and hearts), papers that fly
// out when somebody shoots past the glass, the radar that spins of it, and the airfield that answers his call. What goes on comes from Game.werf.toren.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace torenshow
{
using T=Toren;
double Any(double A,double B) { return FMath::FRandRange(A,B); }
FLinearColor Pigment(int C,float A=1.f) { FLinearColor L=FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); L.A=A; return L; }
constexpr int Bow[]={0xff3b30,0xff8a1f,0xffd52e,0x43d35a,0x2fb8ff,0x4a62ff,0xb055ff};
constexpr double Falls=9.8;
// The mouth of the cannon of one engine, and how fast the water leaves it to stand High above the middle with this much force.
FVector Mouth(double Side) { return FVector(T::GateX,Side*(T::GateY-2.4),T::Nozzle); }
// One link of a jet that flows, with only its own part of the picture of the ribbon (0..1 along it). The whole picture on every short link is pressed flat across the jet, and water looks like fur.
void Link(FEffectBatch& To,const FVector& A,const FVector& B,const FVector& C,const FVector& D,const FLinearColor& Front,const FLinearColor& Back,double Young,double Old)
{
    const int k=To.Count; To.Quad(A,B,C,D,Front,Back,EIslandMask::Trail); if(To.Count==k) return;
    const double Left=To.UV[k].X,Long=To.UV[k+2].X-Left; To.UV[k].X=To.UV[k+1].X=Left+Long*Young; To.UV[k+2].X=To.UV[k+3].X=Left+Long*Old;
}
}

void AIslandPilot::AnimateToren(double Dt)
{
    using namespace torenshow; using E=ESound; using W=T::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Tower; const auto& R=Game.werf.toren; if(!S.Knob) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Ear(Game.Player().x,Game.Player().y,Game.Player().z),Gate(T::GateX,0.,T::Below+9.),Room(T::X,T::Y,T::Deck+1.5); const double Now=Game.time,Far=FVector::Dist(Eye,Gate);
    const bool bThere=Game.active==Foot && FVector::Dist2D(Ear,Room)<9. && FMath::Abs(Ear.Z-T::Deck)<2.;
    S.Press+=Dt; S.Called+=Dt; S.Knob->SetRelativeLocation(FVector(T::X,T::Y-3.36,T::Deck+.97-.07*FMath::Exp(-FMath::Square((S.Press-.12)*9.)))*100.);
    S.Spins=FMath::Fmod(S.Spins+Dt*(52.+900.*FMath::Exp(-R.ducks*.9)),360.); if(S.Radar && FVector::Dist2D(Eye,Room)<900.) S.Radar->SetRelativeRotation(FRotator(0.,S.Spins,0.));

    // ---- The gate: as long as there is force in it.
    const double Force=R.Force(); const int Kind=FMath::Max(0,R.count-1)%3; const double Night=Game.weather.Night();
    if(Force>.02 && Far<1100. && !bGarage && !bDress) {
        const double Tall=(T::High-T::Nozzle)*Force,Time=FMath::Sqrt(2.*Tall/Falls),Reach=(T::GateY-2.4)*(.25+.75*Force),Thick=FMath::Clamp(Far/190.,1.,3.6);
        const FLinearColor Water(.93f,.985f,1.f);
        const double Many=(Far<320.?95.:26.)*FMath::Max(.5,Effects.Thrift);
        for(int k=0;k<2;k++) {
            const double Side=k?1.:-1.; const FVector From=Mouth(Side),Goes(0.,-Side*Reach/Time,Falls*Time);
            const auto At=[&](double Late) { return From+Goes*Late-FVector(0.,0.,.5*Falls*Late*Late); };
            const auto Tone=[&](double U) { if(Kind!=1) return Water; const double H=Now*3.5+k*3.+20.-U*8.; const int c=int(H)%7; return FMath::Lerp(FMath::Lerp(Pigment(Bow[c]),Pigment(Bow[(c+1)%7]),float(FMath::SmoothStep(.55,1.,FMath::Frac(H)))),Water,.12f); };
            // A rope of water, thin and hard at the mouth, that swells and tears on its way over the top; at night the lamps of the engines shine through it from below.
            // It is cut into links of a tenth of a second that travel with the water, each with its own sixth of the picture of the ribbon: then the threads in it lie along the jet and run with it.
            constexpr double Beat=.1; const double Whole=Time*1.42,Young=FMath::FloorToDouble(Now/Beat); double Was=Now; const FLinearColor Lamp=FMath::Lerp(FLinearColor::White,FLinearColor(.66f,.86f,1.f),float(Night));
            FVector VeilL=From,VeilR=From,Strand[3][2]; FLinearColor Thin=Tone(0.),Old[3],Shone[3]; Thin.A=.06f;
            for(int i=0;i<40;i++) {
                const double Piece=Young-i,Late=FMath::Min(Whole,Now-Piece*Beat),U=Late/Whole,Born=Now-Late; FVector Mid=At(Late); const FVector Way=Goes-FVector(0.,0.,Falls*Late),Out=FVector::CrossProduct(Way,Mid-Eye).GetSafeNormal();
                const auto Part=[&](int Shift,double When) { const double Slot=Piece+Shift; return (Slot-6.*FMath::FloorToDouble(Slot/6.)+(When-Piece*Beat)/Beat)/6.; };
                Mid+=Out*(.42*U*U*FMath::Sin(Born*6.3+k)); const double Wide=(.19+1.02*FMath::Pow(U,1.35)+.10*U*FMath::Sin(Born*8.7+k))*Thick;
                // By day it has to be seen against a blue sky and white clouds: under the rope hangs a veil of what falls out of it.
                FLinearColor C=Tone(U); C.A=float(.34*FMath::Sin(PI*FMath::Pow(U,.8))*(1.-.55*Night)); { const FVector Low=Mid-FVector(0.,0.,1.25*U*U*Thick); const double Loose=Wide*2.3; Link(Effects.Cloud,VeilL,VeilR,Low+Out*Loose,Low-Out*Loose,Thin,C,Part(3,Was),Part(3,Born)); VeilL=Low-Out*Loose; VeilR=Low+Out*Loose; Thin=C; }
                // Not one white band but three strands that turn round each other, with air between them. The light hangs on the strands themselves: one glow over the whole width burned the jet white by night.
                for(int q=0;q<3;q++) {
                    const double Turn=Now*2.6-U*7.5+q*2.094,Apart=Wide*.84*FMath::Sin(Turn)*FMath::SmoothStep(.02,.35,U),Slim=Wide*(.58-.14*U),Front=.5+.5*FMath::Cos(Turn); const FVector Here=Mid+Out*Apart;
                    FLinearColor D=C*float(FMath::Lerp(.78,1.,Front)); D.A=float((.50+.36*Front)*FMath::Pow(1.-U,.45)); FLinearColor G=C*Lamp; G.A=float((.05+.12*Night)*FMath::Lerp(.45,1.,Front)*FMath::Pow(1.-U,.7));
                    if(i==0) { Strand[q][0]=Strand[q][1]=From; Old[q]=D; Shone[q]=G; }
                    Link(Effects.Cloud,Strand[q][0],Strand[q][1],Here+Out*Slim,Here-Out*Slim,Old[q],D,Part(2*q,Was),Part(2*q,Born)); Link(Effects.Light,Strand[q][0],Strand[q][1],Here+Out*Slim,Here-Out*Slim,Shone[q],G,Part(2*q,Was),Part(2*q,Born));
                    Strand[q][0]=Here-Out*Slim; Strand[q][1]=Here+Out*Slim; Old[q]=D; Shone[q]=G;
                }
                Was=Born; if(Late>=Whole) break;
            }
            // What tears loose from it: drops all the way, and thin veils from the top down.
            S.Owes[k]+=Dt*Many;
            for(;S.Owes[k]>=1.;S.Owes[k]-=1.) {
                const double Late=Time*Any(.15,1.25); const FVector Way=Goes-FVector(0.,0.,Falls*Late); FLinearColor C=Tone(Late/Whole); C.A=.9f;
                auto& One=Effects.Emit(At(Late)+FVector(Any(-.25,.25),Any(-.2,.2),Any(-.2,.2)),Way*Any(.90,1.03)+FVector(Any(-.8,.8),Any(-.6,.6),Any(-.6,.5)),C,Mask::Drop,Time*Any(.7,1.2),Any(.05,.10)*Thick,0.,Falls); One.Pose=FIslandEffects::FMote::Flying;
                if(Any(0.,1.)<.34) { C.A=.42f; Effects.Emit(At(Time*Any(.7,1.3)),Way*.55+FVector(Any(-.4,.4),0.,-Any(.6,1.6)),C,Mask::Spray,Any(.8,1.3),.55*Thick,.75,Falls*.5,Any(-.5,.5)); }
                if(Night>.3 && Any(0.,1.)<.22) Effects.Emit(At(Late),Way*.9,FLinearColor(.75f,.90f,1.f,.8f),Mask::Glint,Time*Any(.5,.9),.10*Thick,0.,Falls);
            }
            if(Far<140. && Effects.Random.FRand()<Dt*9.) Effects.Emit(From,Goes*.12,FLinearColor(.86f,.95f,1.f,.26f),Mask::Smoke,.8,.3,1.2,-.1,Any(-1.,1.));
        }
        // Where both meet hangs a mist that comes down over the runway, and the runway is wet.
        S.OwesMist+=Dt*(Far<320.?13.:7.)*Force; for(;S.OwesMist>=1.;S.OwesMist-=1.) {
            Effects.Emit(FVector(T::GateX+Any(-1.2,1.2),Any(-7.,7.),T::Nozzle+Tall*Any(.75,1.)),FVector(Any(-.5,.5),Any(-.6,.6),-Any(1.2,2.6)),FLinearColor(.86f,.95f,1.f,.12f),Mask::Smoke,Any(2.,3.2),1.3,1.1,.12,Any(-.4,.4));
            if(Far<160.) Effects.Emit(FVector(T::GateX+Any(-2.,2.),Any(-15.,15.),T::Below+.06),FVector(0.,0.,Any(.4,1.2)),FLinearColor(.86f,.95f,1.f,.5f),Mask::Splash,.35,.12,.8,2.);
        }
        if(Kind==0) {                                                                         // the rainbow between them
            S.NextBow+=Dt*(Far<500.?210.:110.)*FMath::Max(.5,Effects.Thrift); const double Fat=Far<500.?1.:1.7;
            for(;S.NextBow>=1.;S.NextBow-=1.) { const int c=Effects.Random.RandRange(0,6); const double A=Any(.02,.98)*PI,Q=15.6-.55*c; FLinearColor C=Pigment(Bow[c],float((.20+.10*Night)*Force)); Effects.Emit(FVector(T::GateX+1.4,Q*FMath::Cos(A),T::Below+Q*FMath::Sin(A)*.98),FVector::ZeroVector,C,Mask::Halo,1.7,.62*Fat,.05,0.); }
        } else if(Kind==2 && Effects.Random.FRand()<Dt*3.2) Toon(Effects.Random.FRand()<.6?EToon::Bubbels:EToon::Hartjes,FVector(T::GateX+Any(-2.,2.),Any(-12.,12.),T::Nozzle+Tall*Any(.4,1.)),1.6);
        const double Near=FMath::Clamp(1.15-FMath::Min(FVector::Dist(Ear,Gate),FMath::Min(FVector::Dist(Ear,Mouth(1.)),FVector::Dist(Ear,Mouth(-1.))))/150.,0.,1.); if(Near>.01) { Sounds.Hold(E::water_hose,.55*Near*Force,.85); Sounds.Hold(E::waterfall,.40*Near*Force,1.15); }
        // The blue lamps go round over the ground.
        if(Far<400.) for(int k=0;k<2;k++) if(Effects.Random.FRand()<Dt*5.) Effects.Emit(FVector(T::GateX+(k?1.:-1.),(k?1.:-1.)*(T::GateY-2.15),T::Below+3.25),FVector::ZeroVector,FLinearColor(.12f,.35f,1.f,.5f),Mask::Halo,.22,.9,1.5,0.);
    }

    // ---- What the airfield says back to whoever calls.
    for(int k=0;k<6;k++) if(S.Honks[k]>0. && (S.Honks[k]-=Dt)<=0.) {
        const FVector From=k==0?Mouth(1.):k==1?Mouth(-1.):k==2?FVector(290.,48.,4.):k==3?FVector(T::GateX+20.,-30.,4.):Room; const double L=FMath::Clamp(1.1-FVector::Dist(Ear,From)/360.,0.,1.);
        if(L<=.02) continue;
        Sounds.Play(k<2?E::horn_truck:k==2?E::horn_car:k==3?KlankOf(TEXT("wagen_roadtrain_hoorn"),E::train_horn):E::crowd_cheer,(k==4?.35:.5)*L,FMath::Clamp((From.Y-Ear.Y)/60.,-.6,.6),k==0?1.:k==1?1.25:1.1);
        if(k<2) for(int i=0;i<3;i++) Effects.Emit(From+FVector(Any(-1.,1.),0.,-.9),FVector(0.,0.,.6),FLinearColor(1.f,.9f,.55f,.8f),Mask::Halo,.35,.7,2.,0.);
        if(k==3) Toon(EToon::Hartjes,From+FVector(0.,0.,3.),2.); if(k==4) Toon(EToon::Confetti,Room+FVector(0.,0.,6.),3.);
    }

    // ---- What happened.
    if(R.events-S.Heard>6 || R.events<S.Heard) S.Heard=FMath::Max(0,R.events-6);
    for(;S.Heard<R.events;S.Heard++) {
        const auto& N=R.ring[size_t(S.Heard&7)]; const FVector P(N.x,N.y,N.z); const double Gap=FMath::Min(FVector::Dist(Ear,P),FVector::Dist(Ear,Room)); if(Dt<=0.) continue;
        const double L=N.his || bThere?1.:FMath::Clamp(1.15-Gap/420.,0.,1.); const auto Play=[&](E What,double Gain,double Rate=1.,double Late=0.) { if(L>.02) Sounds.Play(What,Gain*L,0.,Rate,Late); };
        switch(N.what) {
        case W::Gate:
            if(bThere) { S.Press=0.; Play(E::ding,.35,.8); Play(E::radio_beep,.35,1.1,.15); }
            Play(E::horn_truck,.40,1.1,.25); Play(E::horn_truck,.36,1.35,.55); Play(E::kids_yay,.35,1.1,1.3); break;
        case W::Through: {
            const FVector Along(Game.Player().speed*FMath::Cos(Game.Player().yaw),Game.Player().speed*FMath::Sin(Game.Player().yaw),0.);
            for(int i=0;i<46;i++) Effects.Emit(P+FVector(Any(-2.5,2.5),Any(-3.,3.),Any(-.5,2.5)),(N.his?Along*.75:FVector::ZeroVector)+FVector(Any(-3.,3.),Any(-3.,3.),Any(.5,5.)),FLinearColor(.93f,.97f,1.f,.85f),Mask::Drop,Any(.6,1.3),.09,0.,7.);
            Toon(EToon::Plons,P,N.his?1.6:2.2); Play(E::splash_big,.45,1.15); Play(E::crowd_cheer,.40,1.1,.2); Play(E::horn_truck,.35,1.2,.5); Play(E::horn_truck,.35,1.5,.7); if(N.his) Wreck.Jolt=FMath::Max(Wreck.Jolt,.05);
            for(double Side:{-1.,1.}) Toon(N.which%3==1?EToon::Confetti:N.which%3==2?EToon::Hartjes:EToon::Glitter,Mouth(Side)+FVector(0.,0.,2.),3.4);
            if(N.which%3==0) { Play(E::fanfare_hero,.35,1.15,.3); Toon(EToon::Glitter,Gate+FVector(0.,0.,9.),4.); } break; }
        case W::Past: {
            // The papers fly off the desks and out at the door.
            const double Pan=FMath::Clamp((P.Y-Ear.Y)/30.,-.8,.8); if(L>.02) Sounds.Play(E::f1_flyby,.45*L,Pan,.8); Play(E::whoosh,.7,.6,.05); Play(bThere?E::kids_scream:E::crowd_cheer,.35,1.1,.35);
            for(int i=0;i<40;i++) { const double A=Any(-1.,1.); Effects.Emit(i<26?FVector(T::X+A*1.1,T::Y+4.4,T::Deck+Any(.8,2.2)):FVector(T::X+A*2.2,T::Y-2.4,T::Deck+1.1),i<26?FVector(A*2.4+Any(-1.,1.),Any(2.,7.),Any(1.,4.)):FVector(Any(-1.6,1.6),Any(.2,2.),Any(1.2,3.)),i%7==0?FLinearColor(1.f,.82f,.25f):FLinearColor(.96f,.96f,.92f),Mask::Paper,Any(3.,6.),.13,0.,1.1,Any(-5.,5.)); }
            if(bThere) Wreck.Jolt=FMath::Max(Wreck.Jolt,.13);
            if(N.which%3==0) { Play(E::fanfare_hero,.4,1.,.5); Toon(EToon::Confetti,Room+FVector(0.,0.,7.),4.); Toon(EToon::Glitter,Room+FVector(0.,0.,9.),4.); } break; }
        case W::Call: {
            // His own voice in the microphone, or that of a friend out of every radio, wherever he is.
            const double Own=N.his?1.:.8; Sounds.Play(E::radio_beep,.35*Own,0.,1.2); Sounds.Play(KlankOf(TEXT("toren_roep"),KlankOf(TEXT("zoef_brabbel"),E::boing)),.45*Own,0.,N.his?1.25:1.05,.18); Sounds.Play(E::radio_beep,.25*Own,0.,.8,1.25);
            for(int k=0;k<5;k++) S.Honks[k]=1.5+.38*k+(N.which%3==2?.12*k:0.); if(N.which%3==1) Swap(S.Honks[0],S.Honks[3]); S.Called=0.; break; }
        default: break;
        }
    }
}
