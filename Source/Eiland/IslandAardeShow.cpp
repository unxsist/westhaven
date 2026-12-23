// The drill and the way through the earth, drawn and heard: the lid that dances on the pipe, what flies out of it, the board on which one sees how far it is and who
// falls there; eight rooms full of what lies under the ground, the cave with the heart that wakes when he comes by, and the lens that falls after him.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "IslandVuurshow.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace aardeshow
{
using A_=Aarde;
FVector Of(const A_::V& P) { return FVector(P.x,P.y,P.z); }
FVector Mouth(int End) { const auto& E=A_::Ends[End]; return FVector(E.x,E.y,E.z+A_::Rim); }
FVector Out(int End) { const auto& E=A_::Ends[End]; return FVector(FMath::Cos(E.yaw),FMath::Sin(E.yaw),0.); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
void Spring(double& At,double& Speed,double Goal,double Hard,double Damp,double Dt) { for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double H=FMath::Min(Left,1./120.); Speed+=((Goal-At)*Hard*Hard-Speed*2.*Hard*Damp)*H; At+=Speed*H; Left-=H; } }
double Any(double A,double B) { return FMath::FRandRange(A,B); }
FLinearColor Pigment(int C,float Alpha=1.f) { FLinearColor L=FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); L.A=Alpha; return L; }
// The light in every room, and what drifts there.
constexpr int Glow[FAardeShow::Rooms]={0xbfefff,0xffe2b0,0xd8b8ff,0xffb070,0xffb0a0,0xfff0e0,0xffe0b8,0xffd8a0,0xffe6b8};
constexpr int Drift[FAardeShow::Rooms]={0xe8fbff,0xfff0c8,0xe0c0ff,0xffa040,0xffd070,0xff9ad0,0xffffff,0xffe0a0,0xc8ff9a};
constexpr double LidOpen=3.28;                                                                // it lies on its back on the ground, and laughs at the sky
// The middle of room k: its floor, and on which side of the heart.
FVector Floor(int k) { return FVector(A_::Mid.x+(k<4?-1.:1.)*A_::Side,A_::Mid.y,A_::Mid.z+(k<4?A_::High-30.*(k+1):A_::Cave+30.*(k-5))); }
constexpr double HoleTurn[FAardeShow::Rabbits]={.8,2.9,4.9,3.9,1.6},HoleHigh[FAardeShow::Rabbits]={21.,16.,23.5,8.,9.5};
constexpr double Skull=PI*.94,MolBig=1.4;                                                    // as in Tools/werf/aarde.py
}

void AIslandPilot::AnimateAarde(double Dt)
{
    using namespace aardeshow; using E=ESound; using Say=A_::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Diep; const auto& Q=Game.werf.aarde; if(!S.bReady) return;
    const FVector Eye=Camera->GetComponentLocation()*.01; const double T=Game.time; const bool bWorld=!bGarage && !bDress;
    const auto Loud=[&](const FVector& At,double Near) { return FMath::Clamp(1.15-FVector::Dist(Eye,At)/Near,0.,1.); };

    // ---- At the pipes. The lid jumps with every layer and falls shut again; when it is through it lies open for good.
    if(Q.boring) S.Rattle=FMath::Min(1.,S.Rattle+Dt*1.4); else S.Rattle=FMath::Max(0.,S.Rattle-Dt*5.);
    for(int i=0;i<2;i++) {
        const auto& R=A_::Ends[i]; const FVector Mid=Mouth(i); if(FVector::Dist(Eye,Mid)>420.) continue;
        const bool bOpen=i==1 || Q.Open(); double Left=FMath::Min(.1,Dt);
        while(Left>1e-6) {
            const double H=FMath::Min(Left,1./120.); Left-=H;
            if(bOpen && S.LidAt[i]>1.35) { S.LidV[i]+=((LidOpen-S.LidAt[i])*46.-S.LidV[i]*3.4)*H; } else if(bOpen) S.LidV[i]+=26.*H; else S.LidV[i]-=(S.LidAt[i]>.01?22.:0.)*H;
            S.LidAt[i]+=S.LidV[i]*H;
            if(S.LidAt[i]>LidOpen) { S.LidAt[i]=LidOpen; S.LidV[i]*=-.34; }
            if(S.LidAt[i]<0.) { S.LidAt[i]=0.; S.LidV[i]*=S.LidV[i]<-.8?-.36:0.; }
        }
        const double Hinge=i==0?-.35:PI-.25,Shiver=i==0?S.Rattle*(.035+.03*FMath::Sin(T*41.)):0.,Yaw=Hinge+PI*.5; const FVector At=FVector(R.x+(A_::Round+.02)*FMath::Cos(Hinge),R.y+(A_::Round+.02)*FMath::Sin(Hinge),R.z+A_::Rim+.02);
        if(S.Lid[i]) S.Lid[i]->SetWorldTransform(FTransform(FQuat(FVector::UpVector,Yaw)*FQuat(FVector::ForwardVector,S.LidAt[i]+FMath::Max(0.,Shiver)),At*100.));
        // The board: how far the drill is, and who falls there now.
        const FVector Board(R.x,R.y+A_::BoardY+.13,R.z+3.1); const double Goal=2.06-4.12*FMath::Min(1.,Q.Drilled()/A_::Layers); if(i==0 || FVector::Dist(Eye,Mouth(0))>420.) S.DrillX+=(Goal-S.DrillX)*(1.-FMath::Exp(-Dt*9.));
        See(S.Drill[i],!Q.Open()); if(S.Drill[i] && !Q.Open()) S.Drill[i]->SetWorldTransform(FTransform(FQuat(FVector::ForwardVector,Q.boring?T*14.:0.),(Board+FVector(S.DrillX,0.,.012*S.Rattle*FMath::Sin(T*60.)))*100.));
        int Next=0; for(const auto& M:Q.mates) if(M.in && Next<2) if(auto* One=S.Child[i][Next++]) { See(One,true); One->SetWorldTransform(FTransform(FRotator(0.,0.,FMath::RadiansToDegrees(FMath::Sin(T*5.+Next)*.4)),(Board+FVector(2.06-4.12*M.q/A_::Long,.05,.02*FMath::Sin(T*9.)))*100.)); }
        for(;Next<2;Next++) See(S.Child[i][Next],false);
        // Out of an open pipe comes a breath of warm air with glitter in it: here one can jump in.
        if(bOpen && Dt>0. && FVector::Dist(Eye,Mid)<70. && FMath::FRand()<Dt*9.) { const double A=Any(0.,2.*PI),L=Any(.1,.9); Effects.Emit(Mid+FVector(L*FMath::Cos(A),L*FMath::Sin(A),-.25),FVector(0.,0.,Any(.5,1.4)),Pigment(Drift[int(T*2.)%9],.85f),Mask::Glint,Any(1.,2.),.07f,.0f,-.05f,0.f); }
        if(bOpen && FVector::Dist(Eye,Mid)<22.) Sounds.Hold(E::brug_wind,.10*(1.-FVector::Dist(Eye,Mid)/22.),.6);
    }
    Spring(S.ArmAt,S.ArmV,Q.pulled<.22?1.05:-.42,Q.pulled<.22?26.:11.,.45,Dt);
    if(S.Arm) { const auto& R=A_::Ends[0]; S.Arm->SetWorldTransform(FTransform(FQuat(FVector::ForwardVector,-S.ArmAt),FVector(R.x+A_::LeverX,R.y+A_::LeverY,R.z+.98)*100.)); }
    if(Q.boring) { const double L=Loud(Mouth(0),70.); Sounds.Hold(E::drill_rig,.42*L,.8+.5*FMath::Min(1.,Q.drills/1.5)); if(Dt>0. && L>.2) for(int k=0;k<2;k++) { const double A=Any(0.,2.*PI); Effects.Emit(Mouth(0)+FVector(1.3*FMath::Cos(A),1.3*FMath::Sin(A),.05),FVector(FMath::Cos(A)*Any(.6,1.6),FMath::Sin(A)*Any(.6,1.6),Any(.3,1.3)),FLinearColor(.78f,.72f,.62f,.35f),Mask::Dust,Any(.5,1.),.14f,.6f,.4f,0.f); } }
    // What flew out: it bounces, lies there for a while and is gone with a puff.
    for(auto& F:S.Fly) {
        if(F.Age>8.) { See(F.Part,false); continue; } F.Age+=Dt; F.V.Z-=11.*Dt; F.At+=F.V*Dt; F.Turn+=Dt*(F.Hops>2?0.:5.);
        if(F.At.Z<F.Floor+.28*F.Big) { F.At.Z=F.Floor+.28*F.Big; if(F.V.Z<-.6 && F.Hops<4) { ++F.Hops; F.V.Z*=-.46; F.V.X*=.62; F.V.Y*=.62; if(F.Hops<3) { const double L=.20*Loud(F.At,40.); if(L>.01) Sounds.Play(E::boing,L,0.,Any(1.3,1.9)); } } else F.V=FVector::ZeroVector; }
        const double Big=F.Big*FMath::SmoothStep(0.,.15,F.Age)*(1.-FMath::SmoothStep(7.4,7.9,F.Age)); if(F.Part) { See(F.Part,Big>.01); F.Part->SetWorldTransform(FTransform(FQuat(F.Axis,F.Turn),F.At*100.,FVector(FMath::Max(.01,Big)))); }
        if(F.Age>7.5 && F.Age-Dt<=7.5) Toon(EToon::Pof,F.At,.5);
    }
    const auto Throw=[&](int End,int Which,int Count,double Fast) {
        if(!S.Thing[FMath::Clamp(Which,0,8)]) return;
        for(int k=0;k<Count;k++) { auto& F=S.Fly[S.NextFly++%FAardeShow::Flies]; if(!F.Part) return; F.Part->SetStaticMesh(S.Thing[Which]); const double A=k*2.4+Any(0.,.8),L=Any(1.4,3.4); F.At=Mouth(End)+FVector(.3*FMath::Cos(A),.3*FMath::Sin(A),0.); F.V=FVector(L*FMath::Cos(A),L*FMath::Sin(A),Fast*Any(.8,1.15)); F.Axis=FVector(FMath::Cos(A+1.5),FMath::Sin(A+1.5),.3).GetSafeNormal(); F.Age=0.; F.Turn=A; F.Hops=0; F.Floor=A_::Ends[End].z; F.Big=Any(.9,1.35); }
    };
    // A gust out of the pipe that belongs to its layer.
    const auto Gust=[&](int End,int Which,double Size) {
        const FVector At=Mouth(End); const FVector Up(0.,0.,1.); const bool bNear=FVector::Dist(Eye,At)<160.; if(!bNear || Dt<=0.) return;
        switch(Which) {
        case 0: Toon(EToon::Plons,At,1.6*Size); Toon(EToon::Bubbels,At+Up,1.4*Size); break;
        case 1: Toon(EToon::Stofring,At,1.5*Size); Toon(EToon::Steentjes,At,1.4*Size); break;
        case 2: Toon(EToon::Glitter,At+Up,2.6*Size); Toon(EToon::Vonken,At,1.2*Size); break;
        case 3: Toon(EToon::Pof,At+Up,2.2*Size); for(int k=0;k<26;k++) Effects.Emit(At+FMath::VRand()*.4,FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(5.,10.)*Size),Pigment(k%3?0xff8a20:0xffd050,.9f),Mask::Fire,Any(.4,.9),.30f,.9f,1.5f,Any(-2.,2.)); break;
        case 4: Toon(EToon::Hartjes,At+Up,3.*Size); Toon(EToon::Glitter,At+Up*2.,2.*Size); break;
        case 5: Toon(EToon::Confetti,At+Up,1.8*Size); break;
        case 6: Toon(EToon::Pof,At+Up*.5,1.6*Size); Toon(EToon::Veren,At+Up*1.5,1.4*Size); break;
        case 7: Toon(EToon::Steentjes,At,1.8*Size); Toon(EToon::Stofring,At,1.4*Size); break;
        default: Toon(EToon::Bladeren,At+Up,1.8*Size); Toon(EToon::Steentjes,At,1.2*Size); break;
        }
    };
    const auto Voice=[&](int Which,double L,double Rate=1.) {
        switch(Which) {
        case 0: Sounds.Play(E::whale_song,.34*L,0.,1.3*Rate,.15); Sounds.Play(E::bubbles,.4*L); break;
        case 1: Sounds.Play(E::blok_hout,.6*L,0.,.8*Rate); Sounds.Play(E::blok_hout,.5*L,0.,1.1*Rate,.12); Sounds.Play(E::blok_hout,.5*L,0.,1.4*Rate,.22); break;
        case 2: Sounds.Play(E::magic_sparkle,.5*L,0.,Rate); Sounds.Play(E::glas_tik,.4*L,0.,1.2*Rate,.1); break;
        case 3: Sounds.Play(E::dragon_snore,.6*L,0.,1.1*Rate,.05); Sounds.Play(E::dragon_puff,.4*L,0.,1.,.35); break;
        case 4: Sounds.Play(E::roei_trommel,.7*L,0.,.55); Sounds.Play(E::roei_trommel,.55*L,0.,.5,.24); Sounds.Play(E::chime_win,.3*L,0.,1.,.3); break;
        case 5: Sounds.Play(E::chime_star,.45*L,0.,1.2*Rate); Sounds.Play(E::samen_giechel,.35*L,0.,1.2,.2); break;
        case 6: Sounds.Play(E::boing,.45*L,0.,.8*Rate); Sounds.Play(E::kleren,.4*L,0.,1.,.1); break;
        case 7: Sounds.Play(E::noord_mol,.6*L,0.,Rate); break;
        default: Sounds.Play(E::noord_blaadjes,.5*L,0.,Rate); Sounds.Play(E::dier_konijn,.45*L,0.,1.1,.15); break;
        }
    };

    // ---- What happened.
    if(Q.events-S.Heard>30) S.Heard=Q.events-30;
    for(;S.Heard<Q.events;S.Heard++) {
        const auto& R=Q.ring[size_t(S.Heard&31)]; const FVector At(R.x,R.y,R.z); const int End=FVector::Dist2D(At,Mouth(0))<30.?0:1;
        switch(R.what) {
        case Say::Lever: { const double L=Loud(At,50.); if(R.what==Say::Lever && Plek.DrillAge>13.) Plek.DrillAge=0.;                  // and the great pipe in the tower turns along
            if(L>.02) { Sounds.Play(E::werf_pak,.40*L,0.,1.2); Sounds.Play(E::spoor_stoom_sis,.22*L,0.,1.3,.05); } break; }
        case Say::Burst: { const double L=Loud(At,90.); S.LidV[End]=FMath::Max(S.LidV[End],7.8); Gust(End,R.which,1.); Throw(End,R.which==4?5:R.which,R.which==4?0:4,8.5+.4*R.which); if(L>.02) { Sounds.Play(E::plof,.55*L,0.,.9); Sounds.Play(E::boing,.35*L,0.,.8,.05); Voice(R.which,L); } if(L>.3) Wreck.Jolt=FMath::Max(Wreck.Jolt,.10*L); break; }
        case Say::Through: {
            // Right through: at both ends at once, and the sky above both says so.
            S.LidV[End]=11.; Gust(End,8,1.6); Gust(End,5,1.6); Gust(End,4,1.2); Throw(End,End?0:8,5,13.); const double L=Loud(At,140.); if(L>.02) { Sounds.Play(E::boom_near,.40*L,0.,1.2); Sounds.Play(E::fanfare_hero,.5*L,0.,1.,.25); Sounds.Play(E::kids_yay,.4*L,0.,1.,.5); } if(L>.3) Wreck.Jolt=FMath::Max(Wreck.Jolt,.22*L);
            if(FVector::Dist(Eye,At)<4000.) for(int k=0;k<4;k++) { vuur::Shell B; B.kind=k==1?vuur::Soort::Figure:k==2?vuur::Soort::Rings:vuur::Soort::Willow; B.picture=vuur::Heart; B.born=T+.35+.45*k; B.x=At.X+Any(-14.,14.); B.y=At.Y+Any(-14.,14.); B.z=At.Z+52.+9.*k; B.size=.5; B.one=k; B.two=(k+3)%vuur::Dyes; B.seed=uint32(S.Heard*7919+k*131+1); LightShell(B,T); }
            break; }
        case Say::Burp: { const double L=Loud(At,70.); Gust(End,R.which,.7); Throw(End,R.which==4?5:R.which,2,8.); if(L>.02) { Sounds.Play(KlankOf(TEXT("aarde_boer"),E::boem_boer),.55*L,0.,1.); Voice(R.which,.6*L); } break; }
        case Say::In: { const double L=R.his?1.:Loud(At,60.); if(L>.02) { Sounds.Play(E::whoosh,.5*L,0.,.8,.25); Sounds.Play(R.his?E::kids_scream:E::kids_yay,.28*L,0.,1.2,.35); } Toon(EToon::Stofring,At,1.); break; }
        case Say::Enter: Sounds.Play(E::boost_whoosh,.45); break;
        case Say::Touch: {
            static const EToon Pops[9]={EToon::Bubbels,EToon::Stofring,EToon::Glitter,EToon::Pof,EToon::Hartjes,EToon::Confetti,EToon::Veren,EToon::Plons,EToon::Glitter}; Toon(Pops[FMath::Clamp(R.which,0,8)],At,.8); Toon(EToon::Glitter,At,.7);
            const int High=Q.touched%8; static const double Tones[8]={0.,2.,4.,5.,7.,9.,11.,12.}; Sounds.Play(E::chime_star,.42,0.,.9*FMath::Pow(2.,Tones[High]/12.)); if(R.which==5) Sounds.Play(E::boing,.35,0.,1.3); else if(R.which==0) Sounds.Play(E::pop,.4,0.,1.1); else if(R.which==3) Sounds.Play(E::dragon_puff,.35,0.,1.3); break; }
        case Say::Flip: Sounds.Play(E::whoosh,.30,0.,1.25+.1*(R.which%3)); if(R.which%3==0) Sounds.Play(E::kids_yay,.28,0.,1.2,.2); break;
        case Say::Heart: Sounds.Play(KlankOf(TEXT("aarde_hart_wakker"),E::chime_win),.5); S.Woke=T; break;
        case Say::Meet: Sounds.Play(E::samen_highfive,.6); Sounds.Play(E::kids_yay,.45,0.,1.1,.1); Toon(EToon::Hartjes,At,1.8); Toon(EToon::Confetti,At,1.); break;
        case Say::Out: { const double L=R.his?1.:Loud(At,90.); S.LidV[End]=-5.; Gust(End,End?8:0,1.); Throw(End,End?8:0,2,8.); if(L>.02) { Sounds.Play(E::boem_plop,.6*L,0.,.9); Sounds.Play(E::kids_yay,.45*L,0.,1.1,.15); } break; }
        case Say::Bump: Sounds.Play(R.which==5?E::boing:E::kussen,.35,0.,R.which==5?1.4:1.); break;
        }
    }

    // ---- Down there. Everything is there as long as he falls, and nothing for anybody else.
    const bool bSet=bWorld && Q.Falls() && Q.t>.35 && Q.out<.2;
    if(bSet!=S.bSet) {
        S.bSet=bSet; for(auto* One:S.Room) See(One,bSet); for(auto* One:{S.Heart,S.Fish,S.Bears,S.Socks,S.Train,S.Jaw,S.Dragon,S.Mole,S.MoleArm}) See(One,bSet); for(auto* One:S.Rock) See(One,bSet); for(auto* One:S.Rabbit) See(One,bSet); for(auto* One:S.Toy) See(One,bSet);
        See(S.Awake,false); See(S.Asleep,false); for(auto* L:S.Lamp) if(L) L->SetVisibility(bSet); S.LastRoom=-1;
    }
    if(!bSet) { if(!Q.Falls()) S.Veiled=0; return; }
    if(Q.t>A_::Hop-.10 && !(S.Veiled&1)) { S.Veiled|=1; Globe.Veil.Fall(.14,.5); }
    const auto B=Q.Body(); const FVector Him=Of(B.at); const double Along=Q.Q(); const int Room=A_::Room(Along);
    // The heart: it sleeps until he comes by, then its eyes go open and it follows him with its whole face. It beats faster when two are there.
    const bool bAwake=Q.s>A_::High-A_::Cave*.62; const double Rate=Q.with>=0?1.9:bAwake?1.45:.95; S.Beat=FMath::Fmod(S.Beat+Dt*Rate,1.);
    const double Thump=FMath::Exp(-FMath::Square((S.Beat-.10)/.055))+.6*FMath::Exp(-FMath::Square((S.Beat-.32)/.06)); { const double Was=FMath::Fmod(S.Beat-Dt*Rate+1.,1.),L=FMath::Clamp(1.25-FVector::Dist(Him,Of(A_::Mid))/75.,0.,1.); if(L>.03) for(double Hit:{.06,.28}) if((Was<Hit && S.Beat>=Hit) || (Was>S.Beat && S.Beat>=Hit)) { const E Drum=KlankOf(TEXT("aarde_hart"),E::roei_trommel); Sounds.Play(Drum,(Hit<.1?.75:.5)*L,0.,(Drum==E::roei_trommel?.5:.95)*(Hit<.1?1.:.86)); } }
    const auto Middle=A_::On(Along,Q.from); const FVector Up=Of(Middle.up),Ahead=Of(Middle.ahead); const double Bump=bAwake?.12*FMath::Exp(-2.2*FMath::Max(0.,T-S.Woke))*FMath::Sin((T-S.Woke)*16.):0.;
    const FTransform Face(FRotationMatrix::MakeFromXZ(-Up,-Ahead).ToQuat()*FQuat(FVector::ForwardVector,.07*FMath::Sin(T*1.7)),(Of(A_::Mid)+Ahead*.5*FMath::Sin(T*.9))*100.,FVector(1.+.045*Thump+Bump,1.+.06*Thump+Bump,1.+.06*Thump-Bump));
    for(auto* One:{S.Heart,S.Awake,S.Asleep}) if(One) One->SetWorldTransform(Face); See(S.Awake,bAwake); See(S.Asleep,!bAwake);
    for(int i=0;i<FAardeShow::Rocks;i++) if(auto* One=S.Rock[i]) { const double A=T*(.16+.03*i)+i*1.257,R=9.3+.7*FMath::Sin(i*2.); One->SetWorldTransform(FTransform(FRotator(T*21.+i*50.,T*33.,0.),(Of(A_::Mid)+FVector(R*FMath::Cos(A)*.5,R*FMath::Sin(A),3.4*FMath::Sin(A*1.3+i)))*100.,FVector(.8+.12*i))); }
    // The rings that go round, the train of the moles, the great jaw, the dragon that snores, the mole that waves, the rabbits that look out of their holes.
    const auto Round=[&](UStaticMeshComponent* One,int k,double High,double Turn) { if(One) One->SetWorldTransform(FTransform(FQuat(FVector::UpVector,Turn),(Floor(k)+FVector(0.,0.,High))*100.)); };
    Round(S.Fish,0,19.+.6*FMath::Sin(T*.7),T*.42); Round(S.Bears,5,17.+.35*FMath::Abs(FMath::Sin(T*3.1)),T*.38); Round(S.Socks,6,16.+.7*FMath::Sin(T*.9),T*.62); Round(S.Train,7,28.,T*.75);
    const auto Close=[&](int k,double High) { const FVector P=Floor(k); return FMath::Abs(Him.Z-P.Z-High)<13. && FMath::Abs(Him.X-P.X)<9.; };
    if(S.Jaw) {
        const bool bLaughs=Close(1,17.6); const double Open=bLaughs?.24+.22*FMath::Sin(T*13.):.10+.05*FMath::Sin(T*1.3); const FVector P=Floor(1)+FVector(6.*FMath::Cos(Skull),6.*FMath::Sin(Skull),17.65);
        S.Jaw->SetWorldTransform(FTransform(FQuat(FVector::UpVector,Skull+PI)*FQuat(FVector::RightVector,Open),P*100.)); if(bLaughs && T>S.NextClack) { S.NextClack=T+.48; Sounds.Play(E::blok_hout,.42,0.,Any(.7,1.)); }
    }
    if(S.Dragon) {
        const double Breath=FMath::Sin(T*1.5); const FVector P=Floor(3)+FVector(5.35,0.,11.); S.Dragon->SetWorldTransform(FTransform(FQuat(FVector::UpVector,PI),P*100.,FVector(1.+.012*Breath,1.+.018*Breath,1.+.045*Breath)));
        if(Close(3,12.)) Sounds.Hold(E::dragon_purr,.32,.7);
        if(Dt>0. && T>S.NextPuff && Close(3,14.)) { S.NextPuff=T+1.05; Sounds.Play(E::dragon_snore,.5,0.,1.); for(int k=0;k<16;k++) { const double A=k*PI/8.; Effects.Emit(P+FVector(-2.7,.2+.25*FMath::Cos(A),1.+.25*FMath::Sin(A)),FVector(-1.7,.55*FMath::Cos(A),.5+.55*FMath::Sin(A)),FLinearColor(.95f,.9f,.86f,.5f),Mask::Smoke,1.8,.20f,.35f,-.05f,Any(-1.,1.)); } }
    }
    if(S.Mole) {
        const FTransform At(FQuat(FVector::UpVector,PI),(Floor(7)+FVector(6.25-.62*MolBig,-.55*MolBig,13.5+(-1.7+.14+.5)*MolBig))*100.,FVector(1.2)); S.Mole->SetWorldTransform(FTransform(FRotator(0.,0.,2.*FMath::Sin(T*2.)))*At);
        if(S.MoleArm) S.MoleArm->SetWorldTransform(FTransform(FQuat(FVector::ForwardVector,-.2+.5*FMath::Sin(T*(Close(7,13.)?9.:2.))),FVector(0.,33.,55.))*At);
    }
    for(int i=0;i<FAardeShow::Rabbits;i++) if(auto* One=S.Rabbit[i]) {
        const double A=HoleTurn[i]; const FVector P=Floor(8)+FVector(0.,0.,HoleHigh[i]-.15); const double Near=1.-FMath::SmoothStep(5.,11.,FMath::Abs(Him.Z-P.Z)),Peep=5.0+1.5*(1.-Near)*(.5+.5*FMath::Sin(T*.8+i*2.))+.25*FMath::Sin(T*7.+i);
        One->SetWorldTransform(FTransform(FRotator(9.*FMath::Sin(T*3.+i),FMath::RadiansToDegrees(A+PI)+14.*FMath::Sin(T*1.9+i),0.),(P+FVector(Peep*FMath::Cos(A),Peep*FMath::Sin(A),0.))*100.));
    }
    // What floats in his way.
    for(int k=0;k<A_::Toys;k++) if(auto* One=S.Toy[k]) {
        const auto& O=Q.toys[size_t(k)]; const double Big=O.gone<90.?FMath::Max(0.,1.-O.gone*7.)*(1.+O.gone*4.):1.; if(Big<=.01) { See(One,false); continue; }
        See(One,true); One->SetWorldTransform(FTransform(FRotator(18.*FMath::Sin(T*1.3+k),T*46.+k*77.,14.*FMath::Sin(T*1.1+k*2.)),(Of(Q.At(O))+FVector(0.,0.,.22*FMath::Sin(T*1.8+k)))*100.,FVector(1.15*Big)));
    }
    // Light goes with him: one lamp beside him, one ahead, in the colour of the room.
    const double Bias=FMath::Pow(2.,-double(Camera->PostProcessSettings.AutoExposureBias)); FLinearColor& Now=S.Shine; if(S.LastRoom<0) Now=Pigment(Glow[Room]); Now+=(Pigment(Glow[Room])-Now)*float(1.-FMath::Exp(-Dt*3.));
    const double Wide=FMath::SmoothStep(A_::High-26.,A_::High-6.,Q.s)*(1.-FMath::SmoothStep(A_::Long-A_::High+6.,A_::Long-A_::High+26.,Q.s));
    if(S.Lamp[0]) { S.Lamp[0]->SetWorldLocation((Him-Ahead*2.6+Up*1.4)*100.); S.Lamp[0]->SetIntensity(float(IslandTune(TEXT("aardelamp"),130.)*Bias)); S.Lamp[0]->SetLightColor(Now); }
    if(S.Lamp[1]) { const auto Next=A_::On(FMath::Clamp(Along+(Q.from==1?-1.:1.)*FMath::Lerp(13.,7.,Wide),0.,A_::Long),Q.from); S.Lamp[1]->SetWorldLocation((Of(Next.at)+Of(Next.up)*4.*Wide)*100.); S.Lamp[1]->SetIntensity(float(IslandTune(TEXT("aardelampver"),210.)*(1.+1.1*Wide)*Bias)); S.Lamp[1]->SetLightColor(Now); }
    // Wind, and what drifts past him.
    Sounds.Hold(E::wind_fast,.06+.014*Q.v*Q.rate,.75+.02*Q.v); if(const E Fall=KlankOf(TEXT("aarde_val")); Fall!=E::Count) Sounds.Hold(Fall,.30,1.); if(Room==0) Sounds.Hold(E::under_water,.12,1.); if(Room==3) Sounds.Hold(E::fire_crackle,.16,.8); if(Room==4) Sounds.Hold(E::volcano_rumble,.12,.7);
    if(Room!=S.LastRoom) { S.LastRoom=Room; if(Q.Inside() && Room!=4) Voice(Room,.62,1.05); }
    if(Dt>0. && Q.Inside() && T>S.NextMote) {
        S.NextMote=T+.028; const auto Far=A_::On(FMath::Clamp(Along+(Q.from==1?-1.:1.)*Any(9.,16.),0.,A_::Long),Q.from); const double A=Any(0.,2.*PI),R=Any(1.2,5.2); const FVector P=Of(Far.at)+Of(Far.up)*R*FMath::Cos(A)+Of(Far.right)*R*FMath::Sin(A);
        Effects.Emit(P,FMath::VRand()*.4,Pigment(Drift[Room],.9f),Room==0?Mask::Drop:Mask::Glint,Any(1.2,1.9),float(Any(.03,.08)),0.f,0.f,0.f);
        if(Q.with>=0 && FMath::FRand()<.3) Effects.Emit(Him+FMath::VRand()*.8,FMath::VRand()*.6,Pigment(0xffd86a,.95f),Mask::Glint,.8,.09f,-.02f,0.f,0.f);
    }
}

// The lens: over the edge and after him into the dark; behind him while he falls; in the cave it bends towards the heart, with him before it; and at the other end
// it waits beside the pipe until he comes out.
void AIslandPilot::AardeCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov)
{
    using namespace aardeshow; auto& W=WerfShow; auto& S=W.Diep; const auto& Q=Game.werf.aarde; const int End=FMath::Clamp(Q.from,0,1);
    if(Q.out>=0.) {
        if(!(S.Veiled&2)) { S.Veiled|=2; Globe.Veil.Fall(.16,.4); }
        const FVector P=Mouth(1-End),Way=Out(1-End); Eye=(P-Way*7.4+FVector(0.,0.,2.5))*100.; Turn=(P+Way*1.5+FVector(0.,0.,2.4)-Eye*.01).Rotation().Quaternion(); Fov=80.; return;
    }
    if(!Q.Inside()) {
        const FVector P=Mouth(End); FVector Back=(W.From*.01-P)*FVector(1.,1.,0.); Back=Back.IsNearlyZero(.1)?-Out(End):Back.GetSafeNormal(); const double Dive=FMath::SmoothStep(.42,A_::Hop,Q.t);
        Eye=(P+Back*FMath::Lerp(1.5,.06,Dive)+FVector(0.,0.,FMath::Lerp(4.6,.35,Dive)))*100.; const FVector Look=(P-FVector(0.,0.,1.5)-Eye*.01).GetSafeNormal(); Turn=FRotationMatrix::MakeFromXZ(Look,-Back).ToQuat(); Fov=84.; return;
    }
    const auto F=A_::On(Q.Q(),End); const FVector Mid=Of(F.at),Up=Of(F.up),Ahead=Of(F.ahead),Right=Of(F.right); const FVector2D Him(Q.right,Q.up);
    if(bFresh) { S.Off=Him*.6; S.OffV=FVector2D::ZeroVector; }
    for(int i=0;i<2;i++) { double At=S.Off[i],V=S.OffV[i]; Spring(At,V,Him[i]*.62,3.4,1.,Dt); S.Off[i]=At; S.OffV[i]=V; }
    const double Cave=FMath::SmoothStep(A_::High-30.,A_::High+1.,Q.s)*(1.-FMath::SmoothStep(A_::Long-A_::High-18.,A_::Long-A_::High+13.,Q.s))          /* back to the way out before he is there */,Tilt=FMath::DegreesToRadians(71.)*Cave,Cs=FMath::Cos(Tilt),Sn=FMath::Sin(Tilt);
    const FVector Look=Ahead*Cs+Up*Sn,Top=Up*Cs-Ahead*Sn,From=Mid+Right*S.Off.X+Up*S.Off.Y-Look*FMath::Lerp(4.5+.05*Q.v*Q.rate,3.9,Cave)+Top*FMath::Lerp(.75,1.05,Cave);
    Eye=From*100.; Turn=FRotationMatrix::MakeFromXZ(Look,Top).ToQuat()*FRotator(FMath::RadiansToDegrees(FMath::Clamp(W.LookY,-.8,.8))-4.*(1.-Cave),FMath::RadiansToDegrees(FMath::Clamp(W.LookX,-1.3,1.3)),0.).Quaternion(); Fov=84.+4.*FMath::Clamp((Q.v*Q.rate-10.)/8.,0.,1.);
}
