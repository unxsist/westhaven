// The marina, drawn and heard: hulls that ride at their ropes, sails that shoot up with a picture on them, the balloon sail that fills with a bang, little boats
// with a duckling at the helm behind whoever leads them, and the duck between the brushes, under foam, paint and wind. Where all of it is comes from
// Game.werf.jachten (IslandJachten.cpp), so two who play together see the same.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace jachtshow
{
using J=Jachten;
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Of(const J::V& P) { return FVector(P.x,P.y,P.z); }
FTransform Of(const J::Body& B) { return FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),Of(B.at)*100.); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
double Any(double A,double B) { return FMath::FRandRange(A,B); }
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
constexpr int Bands[]={0xe2362b,0x2f9d6a,0xe07a9a,0xffc62b,0x2f7fd0,0xff7a1f,0x8a5bd6,0x3fc1c9,0x1b2f57,0x3aa655,0xc98a2b,0xe4572e};      // the hulls, by the colours of their sails
constexpr int Coats[]={0xffc62b,0xff7fae,0x3f9fe0,0x5cc46a,0xff8a3c,0xa07be0};                                                          // the duck: yellow first, then pink, blue ...
constexpr int Dots[]={0xe2362b,0x2f7fd0,0x3aa655,0xff7a1f,0x8a5bd6,0x3fc1c9};                                                           // the little boats
}

void AIslandPilot::AnimateJacht(double Dt)
{
    using namespace jachtshow; using E=ESound; using W=J::Say; using Mask=EIslandMask;
    auto& S=WerfShow.Jacht; const auto& R=Game.werf.jachten; if(!S.Duck) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Mid(J::X,J::Y,0.); const double Far=FVector::Dist2D(Eye,Mid),T=Game.time;
    if(!S.bTried) {
        S.bTried=true;
        const auto Row=[&](FJachtShow::FRow& Q,const TCHAR* Name,int Count,const int* Tints,int Kinds) {
            Q.Body=CastMesh(Name,Count,0.f); if(!Q.Body) return;
            for(int i=0;i<Count;i++) { const FLinearColor C=Tints?Pigment(Tints[i%Kinds]):FLinearColor::White; const float Data[7]={C.R,C.G,C.B,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<7;d++) Q.Body->SetCustomDataValue(i,d,Data[d],false); }
            Q.Body->MarkRenderStateDirty(); Q.Now.Init(Away,Count); Q.Was=Q.Now;
        };
        Row(S.Hulls,TEXT("/Game/Werf/SM_WerfJachtRomp.SM_WerfJachtRomp"),J::Yachts,Bands,12); Row(S.Bows,TEXT("/Game/Werf/SM_WerfJachtBal.SM_WerfJachtBal"),J::Yachts,nullptr,1);
        Row(S.Cruisers,TEXT("/Game/Werf/SM_WerfJachtKruiser.SM_WerfJachtKruiser"),9,Coats,6); Row(S.Sloops,TEXT("/Game/Werf/SM_WerfJachtSloep.SM_WerfJachtSloep"),9,Dots,6);      // the last sloop is their teacher's
        Row(S.Little,TEXT("/Game/Werf/SM_WerfJachtOpti.SM_WerfJachtOpti"),J::Little,Dots,6); Row(S.Chicks,TEXT("/Game/Werf/SM_WerfSterEend.SM_WerfSterEend"),J::Little,nullptr,1);
        const int Lane[]={0xe2362b,0x36a853}; Row(S.Buoys,TEXT("/Game/Werf/SM_WerfJachtBoei.SM_WerfJachtBoei"),8,Lane,2);
    }
    const bool bUp=Far<950. && !bGarage && !bDress,bNear=Far<420.;
    const auto Send=[&](FJachtShow::FRow& Q,bool bOn,bool bMoves) {
        if(!Q.Body) return; const bool bFresh=Q.bUp!=bOn; if(bFresh) { Q.bUp=bOn; Q.Body->SetVisibility(bOn); Q.Was=Q.Now; } if(!bOn || (!bMoves && !bFresh)) return;
        for(int i=0;i<Q.Now.Num();i++) if(FVector::DistSquared(Q.Now[i].GetLocation(),Q.Was[i].GetLocation())>90000.) Q.Was[i]=Q.Now[i];
        Q.Body->BatchUpdateInstancesTransforms(0,Q.Now,Q.Was,true,true,true); Q.Was=Q.Now;
    };
    // On the water everything rides up and down, each in its own time; from far away nobody sees that.
    const double Sea=.55+.45*FMath::Sin(T*.11); const auto Ride=[&](double X,double Y,double Yaw,double Lean,double Size,int Nth) {
        const double A=T*(1.15/FMath::Sqrt(Size))+Nth*1.7,K=bNear?Sea:0.; return FTransform(FRotator(K*(1.1/Size)*FMath::Sin(A*.83+X*.2),FMath::RadiansToDegrees(Yaw),Lean+K*(2.0/Size)*FMath::Sin(A)),FVector(X,Y,.035*K*FMath::Sin(A*1.21+1.))*100.);
    };

    // ---- The yachts and their sails.
    const bool bMoves=bUp && bNear;
    if(bUp) for(int i=0;i<J::Yachts;i++) {
        const auto B=J::Lies(i); const auto& Q=R.sails[size_t(i)]; const double Up=Q.high,Lean=B.side*(1.3*Up+1.6*Q.balloon)*(1.+.3*FMath::Sin(T*.9+i));      // the wind comes over the land
        S.Hulls.Now[i]=Ride(B.x,B.y,B.side*.5*PI,Lean,1.,i);
        See(S.Sail[i],Up>.02);
        if(S.Sail[i] && Up>.02) {
            // It flaps while it goes up, and stands round and quiet once it is there.
            const double Flap=(1.-FMath::SmoothStep(.75,1.,Up))*FMath::Sin(T*17.+i)+(Q.since<1.8 && Up>=1.?FMath::Exp(-3.*Q.since)*FMath::Sin(T*21.):0.),Full=1.+.10*FMath::Sin(T*1.1+i*2.1)+.9*Flap;
            S.Sail[i]->SetRelativeTransform(FTransform(FRotator(0.,3.*FMath::Sin(T*.7+i)-9.*Flap,0.),FVector(90.,0.,260.),FVector(1.,Full,FMath::Max(.03,Up)))*S.Hulls.Now[i]);
        }
        const double Bow=Q.balloon; const double Puff=Bow>=1.?1.+.025*FMath::Sin(T*2.3+i):Bow; S.Bows.Now[i]=Bow>.01?FTransform(FRotator(5.*FMath::Sin(T*.8+i),0.,4.*FMath::Sin(T*1.1+i)),FVector(460.,0.,150.),FVector(.15+.85*Puff,Puff,.4+.6*FMath::Min(1.,Bow*1.6)))*S.Hulls.Now[i]:Away;
    } else for(auto* One:S.Sail) See(One,false);
    bool bBow=false,bBowMoves=false; for(const auto& Q:R.sails) { bBow|=Q.balloon>.01; bBowMoves|=Q.balloon>0. && Q.balloon<1.; }
    Send(S.Hulls,bUp,bMoves); Send(S.Bows,bUp && bBow,bMoves || bBowMoves);

    // ---- Who lies there besides, the buoys, their teacher.
    if(bUp && (bMoves || !S.Cruisers.bUp)) {
        int C=0,L=0; for(const auto& A:J::Guests()) if(A.what==J::Hull::Cruiser && C<9) { S.Cruisers.Now[C]=Ride(A.x,A.y,A.yaw,0.,1.2,C+20); ++C; } else if(A.what==J::Hull::Sloop && L<8) { S.Sloops.Now[L]=Ride(A.x,A.y,A.yaw,0.,.6,L+40); ++L; }
        for(int i=0;i<8;i++) S.Buoys.Now[i]=Ride(1287.-(i%2)*9.,200.+i*21.,0.,0.,.35,i+60);
    }
    if(bUp) { const auto& B=R.teacher; S.Sloops.Now[8]=Ride(B.at.x,B.at.y,B.yaw,0.,.7,77); }
    Send(S.Cruisers,bUp,bMoves); Send(S.Buoys,bUp,bMoves); Send(S.Sloops,bUp,bMoves);

    // ---- The little boats: also far from here, when somebody has them behind him.
    const FVector First(R.little[0].x,R.little[0].y,0.); const bool bLittle=FVector::Dist2D(Eye,First)<650. && !bGarage && !bDress;
    if(bLittle) for(int i=0;i<J::Little;i++) {
        const auto& B=R.little[size_t(i)]; const double Shock=FMath::Exp(-1.6*B.wob)*FMath::Sin(B.wob*9.)*(B.wob<3.?1.:0.),Glee=B.cheer<2.4?FMath::Abs(FMath::Sin((B.cheer-i*.12)*8.))*FMath::Exp(-B.cheer*.9)*(B.cheer>i*.12?1.:0.):0.;
        const FTransform At=FTransform(FRotator(5.*FMath::Min(1.,B.v*.12),0.,24.*Shock+4.*FMath::Sin(T*1.9+i)-8.*FMath::Min(1.,B.v*.12)),FVector(0.,0.,3.*FMath::Sin(T*2.3+i*1.3)))*FTransform(FRotator(0.,FMath::RadiansToDegrees(B.yaw),0.),FVector(B.x+B.ox,B.y+B.oy,0.)*100.);
        S.Little.Now[i]=At; S.Chicks.Now[i]=FTransform(FRotator(0.,14.*FMath::Sin(T*1.4+i*2.),9.*FMath::Sin(T*3.1+i)),FVector(-62.,0.,58.+26.*Glee),FVector(.34*(1.-.12*Glee),.34*(1.-.12*Glee),.34*(1.+.18*Glee)))*At;
    }
    Send(S.Little,bLittle,bLittle); Send(S.Chicks,bLittle,bLittle);

    // ---- The duck, what it hangs in, the brushes.
    const FVector Wash(J::BrushX,J::DuckY,J::Quay); const double Near=FVector::Dist(Eye,Wash); const bool bDuck=Near<700. && !bGarage && !bDress; const bool bIn=Game.werf.on==Werf::Eend;
    for(auto* One:{S.Duck,S.Lift,S.Strap,S.Band,S.Brush[0],S.Brush[1],S.Knob}) See(One,bDuck);
    const J::Body B=R.Duck(); const FTransform At=Of(B); const double Foam=R.Foam(); See(S.Foam,bDuck && Foam>.03);
    if(bDuck) {
        const double Squeak=R.squeeze<.7?.10*FMath::Sin(R.squeeze/.7*PI*2.)*FMath::Exp(-2.*R.squeeze):0.;
        S.Duck->SetRelativeTransform(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(1.+Squeak,1.+Squeak,1.-Squeak))*At); if(S.Foam) S.Foam->SetRelativeTransform(FTransform(FQuat::Identity,FVector(0.,0.,0.),FVector(.55+.45*Foam)*FVector(1.,1.,1.+.03*FMath::Sin(T*9.)))*At);
        const FLinearColor Want=Pigment(Coats[R.Colour()]); S.Paint=S.Coat<0?Want:FMath::Lerp(S.Paint,Want,float(1.-FMath::Exp(-2.2*FMath::Max(0.,Dt)))); if(S.Coat<0 || !S.Paint.Equals(Want,.002f) || S.Coat!=R.Colour()) { S.Coat=R.Colour(); S.Duck->SetCustomPrimitiveDataFloat(0,S.Paint.R); S.Duck->SetCustomPrimitiveDataFloat(1,S.Paint.G); S.Duck->SetCustomPrimitiveDataFloat(2,S.Paint.B); }
        const double X=R.Lift(R.t),Low=R.Strap(R.t),Top=J::Quay+9.0; const bool bHangs=R.Away() && R.t>J::Waits+2.4 && R.t<J::Lowers; const double Pitch=bHangs?FMath::RadiansToDegrees(B.pitch):0.;
        if(S.Lift) S.Lift->SetRelativeLocation(FVector(X,J::DuckY,J::Quay)*100.); if(S.Band) S.Band->SetRelativeLocationAndRotation(FVector(X,J::DuckY,Low)*100.,FRotator(Pitch,0.,0.)); if(S.Strap) S.Strap->SetRelativeTransform(FTransform(FRotator::ZeroRotator,FVector(X,J::DuckY,Low+.9)*100.,FVector(1.,1.,FMath::Max(.2,Top-Low-.9))));
        const bool bBrush=R.Away() && R.t>J::Rolls-1.4 && R.t<J::Foams+1.; S.Fast+=((bBrush?1.:0.)-S.Fast)*(1.-FMath::Exp(-2.*FMath::Max(0.,Dt))); S.Spin=FMath::Fmod(S.Spin+S.Fast*Dt*330.,360.);
        for(int k=0;k<2;k++) if(S.Brush[k]) { const double Lean=bBrush && R.t>J::Rolls?.35*FMath::Sin(R.t*2.1+k*2.):0.; S.Brush[k]->SetRelativeTransform(FTransform(FRotator(0.,k?-S.Spin:S.Spin,0.),FVector(J::BrushX+Lean,J::DuckY+(k?2.35:-2.35),J::Quay+.62)*100.,FVector(1.+.12*S.Fast,1.+.12*S.Fast,1.))); }
        if(S.Knob) S.Knob->SetRelativeLocation(FVector(J::ButtonX,J::ButtonY+.75,J::Quay+.985-.09*FMath::Exp(-7.*R.squirt))*100.);
    }

    // ---- What goes on as long as it lasts.
    if(Dt>0. && bDuck && Near<260. && R.Away()) {
        const double K=FMath::Clamp(1.15-Near/(bIn?400.:70.),0.,1.); const FVector M=Of(B.at);
        if(R.t>J::Lifts && R.t<J::Rolls) Sounds.Hold(E::lift_hum,.34*K,.8);
        if(R.t>J::Waits+2.4 && R.t<J::Lifts+3. && T>=S.NextDrip) { S.NextDrip=T+.03; Effects.Emit(M+FVector(Any(-2.2,1.8),Any(-1.,1.),-.6),FVector(0.,0.,-.4),FLinearColor(.85f,.95f,1.f,.85f),Mask::Drop,1.4,.055,0.,9.8); }
        if(R.t>J::Rolls-.8 && R.t<J::Foams+.4) {                                                                    // spouts from both posts, and bubbles that fly up
            Sounds.Hold(E::water_hose,.42*K,1.); Sounds.Hold(E::road_roll,.22*K*S.Fast,1.5);
            for(int k=0;k<5;k++) { const double Side=k%2?1.:-1.; Effects.Emit(FVector(J::BrushX+Any(-1.,1.),J::DuckY+Side*2.9,J::Quay+Any(1.2,6.)),FVector(Any(-.6,.6),-Side*Any(4.,7.5),Any(.5,2.)),FLinearColor(.82f,.95f,1.f,.55f),Mask::Drop,.8,.06,.02,9.8); }
            if(FMath::FRand()<Dt*16.) Effects.Emit(M+FVector(Any(-2.,2.),Any(-1.4,1.4),Any(.8,2.4)),FVector(Any(-.4,.4),Any(-1.2,1.2),Any(.8,2.)),FLinearColor(1.f,1.f,1.f,.9f),Mask::Foam,Any(1.6,3.),Any(.16,.34),.05,-.25);
        }
        if(R.t>J::ToPaint-.2 && R.t<J::Paints-.6) {                                                                 // three tubes on each side, and the coat it gets below them
            Sounds.Hold(E::mud_splash,.18*K,1.2); const FLinearColor C=Pigment(Coats[R.Colour()]); const FLinearColor Drops[]={C,Pigment(Coats[(R.Colour()+2)%6]),C};
            for(int k=0;k<4;k++) { const double Side=k%2?1.:-1.; const int Tube=int(Any(0.,2.999)); auto Tone=Drops[Tube]; Tone.A=.95f; Effects.Emit(FVector(J::PaintX+(Tube-1)*.95+Any(-.08,.08),J::DuckY+Side*2.0,J::Quay+5.15),FVector(Any(-.3,.3),-Side*Any(1.2,2.4),Any(-1.5,0.)),Tone,Mask::Drop,.7,Any(.10,.17),.03,9.8); }
        }
        if(R.Blow()>0.) {                                                                                           // the wind takes every drop with it
            Sounds.Hold(E::wind_fast,.55*K,1.25); if(bIn) Sounds.Hold(E::wind_gusts,.3,1.4);
            for(int k=0;k<3;k++) Effects.Emit(FVector(J::DryX+5.4,J::DuckY+Any(-1.,1.),J::Quay+3.4+Any(-1.,1.)),FVector(-Any(15.,24.),Any(-1.6,1.6),Any(-1.,1.)),FLinearColor(1.f,.93f,.82f,.12f),Mask::Smoke,.5,.35,1.6,0.);
            Effects.Emit(M+FVector(Any(-2.4,1.6),Any(-1.2,1.2),Any(.2,1.6)),FVector(-Any(6.,13.),Any(-2.,2.),Any(1.,4.)),FLinearColor(.86f,.96f,1.f,.9f),Mask::Drop,.9,.06,0.,9.8);
        }
    }
    // Whoever has the little boats behind him hears them peep now and then.
    if(Dt>0. && bLittle && FMath::FRand()<Dt*(R.leads>=0?.55:.18)) { const auto& Q=R.little[size_t(FMath::RandRange(0,J::Little-1))]; const double L=FMath::Clamp(1.1-FVector::Dist2D(Eye,FVector(Q.x,Q.y,0.))/70.,0.,1.); if(L>.02) Sounds.Play(E::duck_quack,.22*L,0.,Any(1.5,1.9)); }

    // ---- The feast: everything that has a horn blows it, and paper comes down from the masts.
    if(R.Feast() && bUp && Dt>0. && T>=S.NextShow) {
        const int i=FMath::RandRange(0,J::Yachts-1); const auto Q=J::Lies(i); const FVector P(Q.x,Q.y,14.5); const double L=FMath::Clamp(1.15-Far/520.,0.,1.); S.NextShow=T+(R.party<8.?.45:1.6);
        Toon(R.party<8.?EToon::Confetti:EToon::Glitter,P,R.party<8.?2.4:1.6); if(FMath::RandRange(0,2)==0) Sounds.Play(E::ship_bell,.35*L,0.,Any(.9,1.3)); if(R.party<8. && FMath::RandRange(0,3)==0) Sounds.Play(E::horn_boat,.35*L,0.,Any(.9,1.5));
    }

    // ---- What happened.
    if(R.events-S.Heard>24 || R.events<S.Heard) S.Heard=FMath::Max(0,R.events-24);
    const FVector Ear(Game.Player().x,Game.Player().y,Game.Player().z);
    for(;S.Heard<R.events;S.Heard++) {
        const auto& N=R.ring[size_t(S.Heard&31)]; const FVector P(N.x,N.y,N.z); const double Gap=FVector::Dist(Ear,P),L=FMath::Clamp(1.15-Gap/120.,0.,1.); if(Gap>500. || Dt<=0.) continue;
        const auto Play=[&](E What,double Gain,double Rate=1.,double Late=0.) { if(L>.02) Sounds.Play(What,Gain*L,0.,Rate,Late); };
        switch(N.what) {
        case W::Pull: Play(E::coaster_clack,.5,1.3); Play(E::whoosh,.45,.9,.15); Play(KlankOf(TEXT("wagen_zeil_wapper"),E::whoosh),.5,1.,.3); break;
        case W::Top: Toon(EToon::Glitter,P,1.2); Play(E::ship_bell,.5,1.+.06*(N.which%5)); if(R.Up()<J::Yachts) Play(E::ding,.45,.8+.06*R.Up(),.12); break;
        case W::Balloon: Toon(EToon::Pof,P,1.6); Toon(EToon::Hartjes,P+FVector(0.,0.,2.),1.2); Play(E::whoosh,.8,.7); Play(E::boing,.5,.7,.25); Play(E::kids_yay,.5,1.,.3); break;
        case W::Drop: Play(E::whoosh,.5,.7); Play(E::landing_thud,.35,1.4,.9); break;
        case W::Party: Toon(EToon::Confetti,P,3.); Play(E::horn_boat,.8,1.); Play(E::fanfare_hero,.55,1.,.4); Play(E::crowd_cheer,.6,1.,.8); break;
        case W::Follow: Play(E::duck_quack,.5,1.7); Play(E::duck_quack,.45,1.9,.18); Play(E::kids_yay,.45,1.15,.3); Toon(EToon::Hartjes,P+FVector(0.,0.,1.),.8); break;
        case W::Bye: Play(E::duck_quack,.4,1.5); Play(E::duck_quack,.4,1.4,.3); break;
        case W::Join: Play(E::ship_bell,.35,1.4); break;
        case W::Bump: Toon(EToon::Plons,P,.4*N.size); Play(E::bumper_bonk,.35*N.size,1.5); Play(E::duck_quack,.35,1.8,.08); break;
        case W::Aboard: Play(E::splash_small,.5,.9); Play(E::duck_quack,.6,1.2,.1); break;
        case W::Lift: Play(E::metal_clank,.5,.8); Toon(EToon::Plons,FVector(P.X,P.Y,0.),1.4); Play(E::splash_small,.6,.8); break;
        case W::Roll: Play(E::ding,.4,N.which?.8:1.1); break;
        case W::Brush: Play(E::splash_small,.6,1.2); Play(E::kids_yay,.35,1.2,.4); break;
        case W::Paint: Play(E::mud_splash,.7,1.1); Toon(EToon::Glitter,P+FVector(0.,0.,1.2),1.6); Play(E::magic_sparkle,.5,1.,.4); break;
        case W::Dry: Play(E::boost_whoosh,.6,.9); if(bIn) Play(E::kids_yay,.45,1.1,.5); break;
        case W::Splash: { Toon(EToon::Plons,P,3.6); for(int k=0;k<70;k++) { const double A=Any(0.,2.*PI),Q=Any(.2,1.); Effects.Emit(P+FVector(FMath::Cos(A)*Any(.6,2.6),FMath::Sin(A)*Any(.4,1.4),.2),FVector(FMath::Cos(A)*4.5*Q,FMath::Sin(A)*4.5*Q,8.5*Any(.4,1.)*(1.2-.6*Q)),FLinearColor(.88f,.96f,1.f,.85f),Mask::Drop,1.6,Any(.05,.10),.02,9.8); }
            Play(E::splash_big,.8,1.05); Wreck.Jolt=FMath::Max(Wreck.Jolt,bIn?.16:0.); break; }
        case W::Squirt: {                                                                                             // a wave of soap from the nearest post, over the duck
            for(int k=0;k<44;k++) { const double Side=k%2?1.:-1.; const FVector From(P.X+Any(-.8,.8),J::DuckY+Side*3.1,J::Quay+5.4),To=P+FVector(Any(-1.8,1.6),Any(-.6,.6),Any(.4,1.4)); const double Late=Any(.45,.7); FVector V=(To-From)/Late; V.Z+=.5*9.8*Late; Effects.Emit(From,V,FLinearColor(1.f,1.f,1.f,.95f),k%3?Mask::Foam:Mask::Drop,Late+.25,Any(.10,.24),.25,9.8); }
            Toon(EToon::Bubbels,P+FVector(0.,0.,1.),1.4); Play(E::water_hose,.5,1.3); Play(E::pop,.5,1.+.1*(N.which%4)); Play(E::bubbles,.5,1.2,.15); break; }
        case W::Kwak: Play(KlankOf(TEXT("wagen_badeend_kwaak"),E::duck_quack),.75,.85+.12*(N.which%4)); Toon(EToon::Bubbels,P+FVector(0.,0.,1.6),.6); break;
        case W::Out: Play(E::chime_win,.45); Toon(EToon::Confetti,P+FVector(0.,0.,2.4),1.); break;
        default: break;
        }
    }
}

// From before it and to the side, so that he sees its face, the brushes that come and himself on its back; at the dryer it steps aside. Smooth all the way.
void AIslandPilot::JachtCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov)
{
    using J=Jachten; auto& S=WerfShow.Jacht; const auto& L=WerfShow; const J::Body B=Game.werf.jachten.Duck(); const FVector Mid(J::DuckX+(B.at.x-J::DuckX),J::DuckY,B.at.z);
    const double Aside=FMath::SmoothStep(J::PaintX+1.,J::DryX,B.at.x),Water=1.-FMath::SmoothStep(J::DuckX,J::BrushX-6.,B.at.x); FVector Off=FMath::Lerp(FVector(6.6,-2.6,1.7),FVector(-1.5,-8.6,1.9),Aside); Off=FMath::Lerp(Off,FVector(6.9,-2.7,2.6),Water*(1.-Aside));
    const double A=L.LookX,C=FMath::Cos(A),N=FMath::Sin(A); FVector Goal=Mid+FVector(Off.X*C-Off.Y*N,Off.X*N+Off.Y*C,Off.Z-L.LookY*4.); Goal.Z=FMath::Max(Goal.Z,1.2);
    if(bFresh || FVector::Dist(S.Eye,Goal)>60.) { S.Eye=Goal; S.EyeV=FVector::ZeroVector; }
    const double Hard=3.6; for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double Q=FMath::Min(Left,1./120.); S.EyeV+=((Goal-S.Eye)*Hard*Hard-S.EyeV*2.*Hard)*Q; S.Eye+=S.EyeV*Q; Left-=Q; }
    Eye=S.Eye*100.; Turn=(Mid+FVector(.2,0.,1.15)-S.Eye).Rotation().Quaternion(); Fov=74.;
}
