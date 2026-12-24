// Under the cables over the city (IslandKabel.h): a toucan on two wheels that he hangs on and that flies back by itself afterwards, a bell at the end that goes up a
// tone with every line he rides, a cheer for who is there first and for who comes right behind, and bears that go along by themselves. Nothing is sent: every PC sees
// where everybody hangs.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

void AIslandPilot::AnimateKabel(double Dt,std::span<const hamlet::Hand> Near)
{
    auto& K=Kabel; const auto Lines=kabel::Lines(); if(K.Grips.Num()!=int32(Lines.size())*2 || Dt<=0.) return;
    const FVector Eye=Camera->GetComponentLocation()*.01; auto& Dice=Effects.Random; const double T=Game.time; const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    // ---- Who is there: he himself as well while he hangs on a line (for the toys he does not count then).
    TArray<hamlet::Hand,TInlineAllocator<10>> Hands; const bool bHangs=Game.riding>=0 && kabel::Zips(Game.chutes[size_t(Game.riding)].id);
    if(bHangs) { const Pose& P=Game.Player(); hamlet::Hand& Me=Hands.AddDefaulted_GetRef(); Me.x=P.x; Me.y=P.y; Me.z=P.z; Me.vx=FMath::Cos(P.yaw)*FMath::Max(2.,P.speed); Me.vy=FMath::Sin(P.yaw)*FMath::Max(2.,P.speed); }
    for(const hamlet::Hand& Each:Near) if(Each.who || !bHangs) Hands.Add(Each);
    if(!Hands.Num() || Hands[0].who) { hamlet::Hand Me; Me.foot=false; Me.z=-900.; Hands.Insert(Me,0); }               // he always has the first place, or the tones he has earned go to somebody else
    K.Said.clear(); K.Fly.Step(FMath::Min(Dt,.1),std::span<const hamlet::Hand>(Hands.GetData(),size_t(Hands.Num())),K.Said); const auto Now=K.Fly.Now();
    const auto Ring=[&](ESound Which,ESound Else,double Gain,const FVector& At,double Rate,double Far=30.) { Sounds.PlayAt(Sounds.Has(Which)?Which:Else,Gain,At-Eye,ViewYaw,Far,Rate); };
    const auto Place=[&](int Line,int Side,double S) { const Waypoint W=kabel::At(Line,Side,S,true); return FVector(W.x,W.y,W.z); };

    // ---- What is heard: off he goes, the bell, who was first.
    static const int Scale[8]={0,2,4,5,7,9,11,12};
    for(const kabel::News& N:K.Said) {
        const kabel::Line& L=Lines[size_t(N.line)]; const FVector From=Place(N.line,N.side,0.),To=Place(N.line,N.side,L.length)+FVector(L.dx,L.dy,0.)*1.1+FVector(0.,0.,2.7);
        const FVector At=N.what==kabel::What::Off?From:To; if(!N.own && FVector::DistSquared(At,Eye)>240.*240.) continue; const double Tone=FMath::Pow(2.,Scale[FMath::Clamp(N.nth-1,0,7)]/12.);
        switch(N.what) {
        case kabel::What::Off: Ring(ESound::metal_clank,ESound::ding,.35,At,1.3); Ring(ESound::kids_yay,ESound::chime_star,N.own?.55:.4,At,N.own?1.1:1.02); Toon(EToon::Bladeren,At+FVector(0.,0.,.4),.6); break;
        case kabel::What::In: Ring(ESound::fair_bell,ESound::ship_bell,.7,At,Tone,40.); Toon(EToon::Glitter,At,.9); Toon(EToon::Pof,At-FVector(0.,0.,1.7),.8); break;
        case kabel::What::First: Ring(ESound::fanfare_hero,ESound::chime_win,.6,At,1.05); for(double E:{-1.5,1.5}) Toon(EToon::Confetti,At+FVector(-L.dy*E,L.dx*E,.2),1.2); break;
        case kabel::What::Second: Ring(ESound::kids_yay,ESound::chime_star,.6,At,.98); Toon(EToon::Hartjes,At-FVector(0.,0.,.6),1.2); Toon(EToon::Confetti,At,.8); break;      // together is the best of all
        case kabel::What::Round:                             // every line of this city: the giraffe rings a whole tune, and it rains paper from the crown
            Ring(ESound::fanfare_hero,ESound::chime_win,.8,At,.94); Ring(ESound::crowd_cheer,ESound::kids_yay,.6,At,1.05); K.Tones=8; K.Tone=0; K.NextTone=T+.9; K.ToneAt=At;
            for(int k=0;k<8;k++) Toon(EToon::Confetti,At+FVector(FMath::Cos(k*.785)*4.5,FMath::Sin(k*.785)*4.5,2.+(k%3)),1.6); break;
        }
    }
    if(K.Tones>0 && (T>=K.NextTone || K.NextTone>T+3.)) { static const int Tune[8]={0,4,7,12,7,9,11,12}; Ring(ESound::fair_bell,ESound::ship_bell,.6,K.ToneAt,FMath::Pow(2.,Tune[K.Tone&7]/12.),40.); Toon(EToon::Glitter,K.ToneAt+FVector(Any(-2.,2.),Any(-2.,2.),Any(0.,2.)),.8); K.Tone++; K.Tones--; K.NextTone=T+(K.Tone==3 || K.Tone==7?.44:.22); }

    // ---- The grips: with whoever hangs there, else back to the beginning; now and then with a bear.
    K.Swing+=Dt; if(K.Swing>6283.) K.Swing=0.;
    for(int I=0;I<K.Grips.Num();I++) {
        auto& G=K.Grips[I]; if(!G.Body) continue; const int Line=I/2,Side=I%2; const kabel::Line& L=Lines[size_t(Line)];
        int Who=-1; for(size_t H=0;H<Now.size();H++) if(Now[H].line==Line && Now[H].side==Side) { Who=int(H); break; }
        const double Bear=Side==0 && Who<0?K.Fly.Bear(Line):-1.; auto* Body=Side==0?K.Bears[Line]:nullptr; const double Was=G.S;
        if(Who>=0) { G.S=Now[size_t(Who)].s; G.Wait=1.6; }
        else if(Bear>=0. && (G.S<.01 || G.By==-2)) { G.S=Bear; G.Wait=2.2; }
        else if(G.Wait>0.) G.Wait-=Dt;
        else if(G.S>0.) G.S=FMath::Max(0.,G.S-FMath::Min(27.,4.+G.S*1.6)*Dt);
        const int By=Who>=0?Who:Bear>=0. && G.S==Bear?-2:-1; const bool bNew=By!=G.By; G.By=By;
        // He goes back with the grip, backwards; whoever takes hold of it finds him gone in a puff.
        if(By==-2) G.bBear=true; else if(G.bBear && (Who>=0 || G.S<=0.)) { G.bBear=false; if(FVector::DistSquared(Place(Line,Side,Was),Eye)<120.*120.) Toon(EToon::Pof,Place(Line,Side,Was)+FVector(0.,0.,1.),.7); }
        if(Body) { const bool bShow=G.bBear; if(Body->IsVisible()!=bShow) { Body->SetVisibility(bShow); if(bShow && FVector::DistSquared(Place(Line,0,0.),Eye)<90.*90.) Ring(ESound::kids_yay,ESound::ding,.16,Place(Line,0,0.),1.35); } }
        if(!bNew && Was==G.S && G.S<=0. && !G.bLate) continue;
        const FVector At=Place(Line,Side,G.S); G.bLate=FVector::DistSquared(At,Eye)>480.*480.; if(G.bLate) continue;      // too far to see: nothing moves, its place comes when he is near
        const FVector On=Place(Line,Side,FMath::Min(L.length,G.S+1.)),Back=Place(Line,Side,FMath::Max(0.,G.S-1.)); const FVector Way=(On-Back).GetSafeNormal(); const double Fast=FMath::Clamp(FMath::Abs(G.S-Was)/Dt/L.speed,0.,1.);
        const FRotator Turn(-FMath::RadiansToDegrees(FMath::Asin(Way.Z)),FMath::RadiansToDegrees(FMath::Atan2(-L.dy,-L.dx))-90.,0.);
        // It hangs from its wheels, so it swings about a point two metres above his feet.
        const FQuat Look=FRotator(0.,Turn.Yaw,0.).Quaternion(),Sway=FQuat(FVector(L.dx,L.dy,0.),(G.bBear?.10:.035)*Fast*FMath::Sin(K.Swing*2.1+I*1.7)); const FVector Hook(0.,0.,kabel::Hang);
        const FVector Foot=At+Hook-Sway.RotateVector(Hook); G.Body->SetRelativeLocationAndRotation(Foot*100.,(Sway*Look).Rotator());
        if(Body && G.bBear) Body->SetRelativeLocationAndRotation(Foot*100.,(Sway*Look).Rotator());
        // Paper streamers behind whoever flies.
        if(By!=-1 && G.S>6. && G.S<L.length-6. && FVector::DistSquared(At,Eye)<110.*110. && Dice.FRand()<Dt*(Who>=0?16.:7.)*Effects.Thrift) {
            FLinearColor C=FLinearColor::MakeFromHSV8(uint8(Dice.RandRange(0,255)),190,255); auto& E=Effects.Emit(At-Way*.6+FVector(Any(-.3,.3),Any(-.3,.3),Any(.2,1.9)),Way*L.speed*.25+FVector(Any(-.6,.6),Any(-.6,.6),Any(.1,.9)),C,EIslandMask::Paper,Any(1.8,3.),Any(.05,.09),0.,1.1,Any(-6.,6.)); E.Drag=1.1; E.Wind=.5;
        }
    }
    // ---- The giraffes look at who is nearest, follow whoever flies, nod when somebody goes or comes, and give a kiss to who stands with them on the crown.
    for(int I=0;I<K.Heads.Num();I++) {
        auto& H=K.Heads[I]; if(!H.Body || FVector::DistSquared(H.At,Eye)>190.*190.) continue;
        const FVector Snout=H.At+FVector(FMath::Cos(H.Yaw)*2.6,FMath::Sin(H.Yaw)*2.6,.3); double Best=75.*75.; FVector See=FVector::ZeroVector; bool bSees=false,bClose=false;
        for(size_t N=0;N<size_t(Hands.Num());N++) {
            const hamlet::Hand& Who=Hands[int32(N)]; if(Who.z<-800.) continue; const FVector P(Who.x,Who.y,Who.z+1.2); const bool bFlies=N<Now.size() && Now[N].line>=0;
            const double Far=FVector::DistSquared(P,H.At)*(bFlies?.35:1.); if(Far<Best) { Best=Far; See=P; bSees=true; bClose=!bFlies && FMath::Abs(Who.z-(H.At.Z-3.3))<.9 && FVector::DistSquaredXY(P,H.At)<4.6*4.6 && FMath::Square(Who.vx)+FMath::Square(Who.vy)<.3; }
        }
        for(const kabel::News& N:K.Said) { const kabel::Line& L=Lines[size_t(N.line)]; if((N.what==kabel::What::Off && L.from==I) || (N.what==kabel::What::In && L.to==I)) H.Nod=0.; }
        double Yaw=.55*FMath::Sin(T*.19+I*1.9)+.25*FMath::Sin(T*.43+I),Pitch=.06+.10*FMath::Sin(T*.31+I*.7);          // nobody there: it looks out over the town
        if(bSees) { const FVector To=See-H.At; Yaw=FMath::Clamp(FMath::FindDeltaAngleRadians(H.Rest,FMath::Atan2(To.Y,To.X)),-1.9,1.9); Pitch=FMath::Clamp(FMath::Atan2(-To.Z,FMath::Max(1.,To.Size2D()))*.8,-.22,.36); }
        H.Still=bClose?H.Still+Dt:0.; if(!bSees || Best>12.*12.) H.bKissed=false;
        if(H.Still>.9 && !H.bKissed) { H.bKissed=true; H.Nod=0.; Toon(EToon::Hartjes,(Snout+See)*.5+FVector(0.,0.,.5),1.1); Ring(ESound::chime_star,ESound::ding,.5,Snout,.9); }
        const double Soft=1.-FMath::Exp(-Dt*2.4),Now_=FMath::FindDeltaAngleRadians(H.Rest,H.Yaw); H.Yaw=H.Rest+Now_+FMath::Clamp((Yaw-Now_)*Soft,-1.5*Dt,1.5*Dt); H.Pitch+=(Pitch-H.Pitch)*Soft; H.Nod=FMath::Min(9.,H.Nod+Dt);
        const double Bow=H.Nod<1.5?.20*FMath::Square(FMath::Sin(H.Nod*UE_DOUBLE_PI/.75)):0.;
        const FQuat Look=FRotator(0.,FMath::RadiansToDegrees(H.Yaw)+90.,0.).Quaternion(),Down(FVector(-FMath::Sin(H.Yaw),FMath::Cos(H.Yaw),0.),FMath::Min(.42,H.Pitch+Bow));
        if(bSees || FVector::DistSquared(H.At,Eye)<90.*90.) H.Body->SetRelativeRotation((Down*Look).Rotator());      // far away and nobody there: it stands still, and so does its shadow
    }
    // ---- The wheels on the cable, under his own hands and over the street.
    K.Clack-=Dt; if(K.Clack<=0.) { K.Clack=.13; if(bHangs) Sounds.Play(ESound::coaster_clack,.09,0.,1.05+.03*FMath::Abs(Game.Player().speed)); for(size_t H=1;H<Now.size();H++) if(Now[H].line>=0) Ring(ESound::coaster_clack,ESound::coaster_clack,.10,Place(Now[H].line,Now[H].side,Now[H].s),1.3,18.); }
}
