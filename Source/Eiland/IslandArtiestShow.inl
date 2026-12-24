// What the artists on the squares do (IslandArtiest.h): the clown and his five balls, the tune on the guitar, the golden statue that is alive after
// all, and the people round them who clap. Included at the end of IslandFolk.cpp.
#pragma once
#include "IslandArtiest.h"
#include "IslandTownsfolk.inl"
#include "Materials/MaterialInstanceDynamic.h"

bool AIslandPilot::OnStage(const FFolk& F) { return F.Does==uint8(IslandTown::EDo::Juggle) || F.Does==uint8(IslandTown::EDo::Strum) || F.Does==uint8(IslandTown::EDo::Soap); }

void AIslandPilot::StepArtiesten(double Dt)
{
    using IslandTown::EDo; using W=FArtiest::EWhat; using St=FArtiest::EStage; namespace A=artiest;
    auto& Set=Artiesten; if(!Set.All.Num()) return;
    const Pose& P=Game.Player(); const FVector Eye=Camera->GetComponentLocation()*.01, Ahead=Camera->GetForwardVector(); const FVector2D Him(P.x,P.y);
    const bool bFair=Game.weather.hour>8.2 && Game.weather.hour<22.5 && Game.weather.rain<.30;
    const ESound String=Sounds.Or(ESound::straat_snaar,ESound::piano_note);
    static FRandomStream Luck(991);
    int Juggler=-1; double Least=70.*70.;
    for(int k=0;k<Set.All.Num();k++) {
        FArtiest& One=Set.All[k]; const double Dist=FMath::Min(FVector::Dist(One.At,Eye),FVector2D::Distance(FVector2D(One.At.X,One.At.Y),Him));
        const FVector To=One.At+FVector(0.,0.,1.)-Eye; const bool bSeen=Dist<8. || (To|Ahead)>To.Size()*.45;
        // In the evening and in the rain they go home, and in the morning they are back: never before his eyes.
        if(One.bOut!=bFair && (Dist>75. || (!bSeen && Dist>12.))) {
            One.bOut=bFair; One.Stage=St::Rests; One.T=0.;
            if(One.Who>=0) Folk[One.Who].bAway=!bFair;
            for(int Id:One.Crowd) Folk[Id].bAway=!bFair;
            for(auto* Part:One.Brim) if(Part) Part->SetVisibility(bFair);
        }
        if(One.What==W::Golden) { StepGolden(One,Dt,Dist,bSeen); continue; }
        if(One.Who<0 || !One.bOut) continue;
        FFolk& F=Folk[One.Who];
        if(Dist>120.) { One.Stage=St::Rests; One.T=0.; F.bAct=false; continue; }
        const bool bClown=One.What==W::Juggles, bSoap=One.What==W::Soaps, bStands=F.RunLeft<=0. && F.Off.SizeSquared()<.03 && F.Calm<=0. && FMath::Abs(FMath::FindDeltaAngleDegrees(F.Face,F.Heading))<9.;
        One.T+=Dt; One.Tipped+=Dt;
        const FVector Out(FMath::Cos(One.Yaw),FMath::Sin(One.Yaw),0.), Left(Out.Y,-Out.X,0.); const double Size=IslandTown::People[F.Person].Tall/1.76*F.Size;
        const auto World=[&](const A::Point& Q) { return One.At+(Left*Q.x+Out*Q.y+FVector(0.,0.,Q.z))*Size; };
        const auto Bravo=[&](double Loud) {
            // Everybody who stands round him claps, and whoever comes by does so too.
            for(FFolk& Each:Folk) if(!Each.bAway && Each.Person>=0 && Each.SayLeft<=0. && Each.RunLeft<=0. && !OnStage(Each) && Each.Rolls==255 && !TownSits(Each) && FMath::Abs(Each.Height-One.At.Z)<1.5 && FVector2D::DistSquared(Each.Spot,F.Spot)<64. && FMath::Frac(Each.Luck*13.)<.85) {
                Each.Say=uint8(TownChild(Each) || Each.Luck<.25?EDo::Cheer:EDo::Clap); Each.SayLeft=2.4+1.4*Each.Luck; Each.bFaces=false;
            }
            Sounds.PlayAt(ESound::applause_short,Loud,One.At,ViewYaw,6.); if(Dist<30.) Sounds.PlayAt(ESound::kids_yay,Loud*.45,One.At,ViewYaw,6.);
        };
        switch(One.Stage) {
        case St::Rests:
            F.bAct=false;
            if(One.T>(bClown?3.4:bSoap?1.6:4.6) && bStands && F.SayLeft<=0.) { One.Stage=St::Plays; One.T=bClown?A::Opens:bSoap?0.:-.6; if(bClown && Dist<45.) Sounds.PlayAt(ESound::boing,.30,One.At,ViewYaw,6.,1.2); }
            break;
        case St::Plays: {
            const double Was=One.T-Dt; F.bAct=true; F.SayLeft=0.;
            // Whoever bumps into him gets the balls round his ears.
            if(!bStands || (Wreck.Hop>0. && FMath::Square(One.At.X-Game.crash.quakeX)+FMath::Square(One.At.Y-Game.crash.quakeY)<170.*170.)) {
                F.bAct=false; One.Stage=bClown?St::Oops:St::Rests; One.T=0.;
                if(bClown) {
                    for(int i=0;i<A::Balls;i++) { const auto Now=A::Ball(i,Was), Old=A::Ball(i,Was-.02); One.bBall[i]=Now.there; One.Ball[i]=World(Now.at); One.Goes[i]=Old.there && Now.there?(World(Now.at)-World(Old.at))/.02*.5+FVector(Luck.FRandRange(-1.1f,1.1f),Luck.FRandRange(-1.1f,1.1f),0.):FVector::ZeroVector; }
                    if(Dist<40.) { Sounds.PlayAt(ESound::boing,.36,One.At,ViewYaw,6.,.62); Sounds.PlayAt(ESound::samen_giechel,.40,One.At,ViewYaw,6.); }
                }
                break;
            }
            if(bClown) {
                for(int b=FMath::Max(0,FMath::FloorToInt(Was/A::Beat)+1);b<A::Throws && b*A::Beat<=One.T;b++) if(b%2==0 && Dist<16.) Sounds.PlayAt(ESound::pop,.07,One.At,ViewYaw,4.,1.5+.05*(b%5));
                if(One.T>A::Ends) { One.Stage=St::Bows; One.T=0.; F.bAct=false; F.Say=uint8(EDo::Bow); F.SayLeft=2.1; F.bFaces=false; Bravo(.6); }
            } else if(bSoap) {
                // Eight sweeps, and then a bow. What leaves the ring is on its own from there (StepBubbles).
                if(Dist<60.) for(int n=0;n<4;n++) { const double At=FMath::FloorToDouble(One.T/A::Sweep)*A::Sweep+A::Leaves[n]/30.; if(At<=Was || At>One.T) continue;
                    int Free=0; for(int i=0;i<A::Bubbles;i++) { if(!Set.Bubble[i].on) { Free=i; break; } if(Set.Bubble[i].age>Set.Bubble[Free].age) Free=i; }
                    A::Bubble& B=Set.Bubble[Free]; if(B.on) PopBubble(Free,false);
                    const auto R=A::RingAt(A::Leaves[n]); const FVector From=One.At+(Left*R.x+Out*R.y+FVector(0.,0.,R.z))*F.Size, Goes=(Left*(n-1.2)*.30+Out*(.75+.25*Luck.FRand()));
                    B=A::Bubble(); B.on=true; B.x=From.X; B.y=From.Y; B.z=From.Z; B.vx=Goes.X; B.vy=Goes.Y; B.vz=.1; B.floor=One.At.Z; B.wide=A::Broad[n]*Luck.FRandRange(.85f,1.25f); B.life=7.5+7.*Luck.FRand(); B.hangs=.85+.75*Luck.FRand(); B.luck=Luck.FRand();
                    if(Dist<25.) Sounds.PlayAt(ESound::pop,.05,From,ViewYaw,4.,.55);
                }
                if(One.T>A::Sweep*8.) { One.Stage=St::Bows; One.T=0.; F.bAct=false; Bravo(.35); }
            } else {
                for(int e=FMath::Max(0,FMath::FloorToInt(Was/A::Tick));e<A::Song && (e+1)*A::Tick<=One.T;e++) if(Dist<60.) {
                    const auto N=A::At(e); for(int i=0;i<N.count;i++) Sounds.PlayAt(String,.30*N.loud[i],One.At+FVector(0.,0.,1.),ViewYaw,5.,FMath::Pow(2.,(N.key[i]+Luck.FRandRange(-.04f,.04f))/12.));
                }
                if(One.T>A::Played+1.2) { One.Stage=St::Bows; One.T=0.; F.bAct=false; F.Say=uint8(EDo::Bow); F.SayLeft=2.1; F.bFaces=false; Bravo(.6); }
            }
            // Now and then somebody claps along.
            if((One.Clap-=Dt)<=0. && One.Crowd.Num()) { One.Clap=1.2+Luck.FRand()*2.6; FFolk& Fan=Folk[One.Crowd[Luck.RandRange(0,One.Crowd.Num()-1)]]; if(Fan.SayLeft<=0. && Fan.Person>=0 && Fan.Holds==255) { Fan.Say=uint8(TownChild(Fan)?(Luck.FRand()<.5f?EDo::Hop:EDo::Cheer):Luck.FRand()<.3f?EDo::Point:EDo::Clap); Fan.SayLeft=Fan.Say==uint8(EDo::Hop)?1.1:2.6; Fan.bFaces=false; } }
            break;
        }
        case St::Bows: if(One.T>2.3) { One.Stage=St::Rests; One.T=0.; } break;
        case St::Oops: {
            bool bAny=false;
            for(int i=0;i<A::Balls;i++) if(One.bBall[i]) {
                FVector &At=One.Ball[i],&V=One.Goes[i]; V.Z-=9.81*Dt; At+=V*Dt;
                const double Floor=FloorDrawn(At.X,At.Y,At.Z+.3)+.048; if(At.Z<Floor) { At.Z=Floor; if(V.Z<-.8 && Dist<25.) Sounds.PlayAt(ESound::pop,.16,At,ViewYaw,4.,.8+.1*i); V.Z=V.Z<-.5?-V.Z*.66:0.; V.X*=.86; V.Y*=.86; }
                if(One.T>4.) One.bBall[i]=false; bAny|=One.bBall[i];
            }
            if(One.T>.5 && One.T-Dt<=.5 && F.RunLeft<=0.) { F.Say=uint8(EDo::Cheer); F.SayLeft=1.9; F.bFaces=true; }
            if(!bAny && bStands) { One.Stage=St::Rests; One.T=0.; }
            break;
        }
        }
        if(bClown && Dist*Dist<Least) { Least=Dist*Dist; Juggler=k; }
        // He gives something: a golden coin flies from him into the hat.
        if(One.Tipped>14. && !One.Hat.IsZero() && Game.active==Foot && FMath::Abs(P.z-One.At.Z)<1. && FVector2D::DistSquared(Him,FVector2D(One.Hat.X,One.Hat.Y))<1.7) { One.Tipped=0.; Set.Tips=k; Sounds.Play(ESound::magic_sparkle,.22,0.,1.5); }
        if(Set.Tips==k && Set.Coin) {
            const double T=One.Tipped/.62; const FVector From(P.x,P.y,P.z+1.05), Into=One.Hat+FVector(0.,0.,.12);
            if(T<1.) { Set.Coin->SetVisibility(true); Set.Coin->SetWorldTransform(FTransform(FRotator(Game.time*900.,40.,0.),(FMath::Lerp(From,Into,T)+FVector(0.,0.,2.8*T*(1.-T)))*100.,FVector(.07,.07,.014))); }
            else {
                Set.Coin->SetVisibility(false); Set.Tips=-1; Sounds.PlayAt(ESound::ding,.42,One.Hat,ViewYaw,6.,1.5);
                for(int i=0;i<12;i++) Effects.Emit(One.Hat+FVector(0.,0.,.2),FVector(Luck.FRandRange(-.8f,.8f),Luck.FRandRange(-.8f,.8f),Luck.FRandRange(.8f,2.4f)),{1.f,.82f,.25f,1.f},EIslandMask::Halo,.9,.07,0.,1.6);
                if(One.Stage!=St::Plays) { F.Say=uint8(EDo::Bow); F.SayLeft=2.1; F.bFaces=true; } Bravo(.35);
            }
        }
    }
    StepBubbles(Dt);
    // Five balls are enough: they are with the one who is nearest.
    for(int i=0;i<A::Balls;i++) if(auto* Ball=Set.Ball[i]) {
        bool bShow=false;
        if(Juggler>=0) {
            const FArtiest& One=Set.All[Juggler]; const FFolk& F=Folk[One.Who]; const double Size=IslandTown::People[F.Person].Tall/1.76*F.Size;
            const FVector Out(FMath::Cos(One.Yaw),FMath::Sin(One.Yaw),0.), Left(Out.Y,-Out.X,0.); FVector At;
            if(One.Stage==St::Plays) { const auto Now=A::Ball(i,One.T); bShow=Now.there; At=One.At+(Left*Now.at.x+Out*Now.at.y+FVector(0.,0.,Now.at.z))*Size; }
            else if(One.Stage==St::Oops) { bShow=One.bBall[i]; At=One.Ball[i]; }
            if(bShow) Ball->SetWorldTransform(FTransform(FRotator(Game.time*140.+i*70.,i*40.,0.),At*100.,FVector(.096*(One.Stage==St::Oops?FMath::Clamp((4.-One.T)*4.,.05,1.):1.))));
        }
        if(Ball->IsVisible()!=bShow) Ball->SetVisibility(bShow);
    }
}

// The bubbles, wherever they have drifted to: he pops them by running into them, and every next one sounds a note higher.
void AIslandPilot::PopBubble(int Nth,bool bHis)
{
    auto& Set=Artiesten; auto& B=Set.Bubble[Nth]; if(!B.on) return;
    const FVector At(B.x,B.y,B.z); const double R=B.Size()*.5, Dist=FVector::Dist(At,Camera->GetComponentLocation()*.01); B.on=false;
    if(Dist<45.) {
        Sounds.PlayAt(ESound::pop,bHis?.42:.12,At,ViewYaw,5.,FMath::Clamp(1.5-B.wide*.9,.7,1.5));
        for(int i=0;i<(bHis?22:10);i++) { const double A2=i*2.39996,H=1.-2.*(i+.5)/(bHis?22:10),W2=FMath::Sqrt(1.-H*H); const FVector Way(FMath::Cos(A2)*W2,FMath::Sin(A2)*W2,H); const FLinearColor Film=FLinearColor::MakeFromHSV8(uint8(i*37),90,255); Effects.Emit(At+Way*R,Way*1.3+FVector(0.,0.,.4),{Film.R,Film.G,Film.B,.9f},EIslandMask::Drop,.55,.025+.03*R,0.,4.5); }
    }
    if(!bHis) return;
    // A row of them is a tune, and eight in a row a party.
    static const int8 Scale[]={0,2,4,7,9,12,14,16,19}; Set.Row=Set.RowLeft>0.?Set.Row+1:0; Set.RowLeft=5.; Set.Popped++;
    Sounds.Play(ESound::ding,.30,0.,FMath::Pow(2.,Scale[Set.Row%int(UE_ARRAY_COUNT(Scale))]/12.));
    if(Set.Row%8==7) { Toon(EToon::Glitter,At,1.4); Sounds.Play(ESound::kids_yay,.45); News.Bravo=0.; }
}
void AIslandPilot::StepBubbles(double Dt)
{
    auto& Set=Artiesten; Set.RowLeft=FMath::Max(0.,Set.RowLeft-Dt); const Pose& P=Game.Player(); const bool bFoot=Game.active==Foot;
    const Model& Ride=ModelAt(Game.model[Game.active]); const double Round=bFoot?.26:FMath::Max(.9,Ride.width*.5), Long=bFoot?0.:Ride.length*.5, High=bFoot?1.42:1.9;
    for(int i=0;i<artiest::Bubbles;i++) {
        auto& B=Set.Bubble[i]; auto* Body=Set.Soap[i]; if(!Body) continue;
        if(B.on) {
            if((i+int(GFrameCounter))%4==0 || B.age<=0.) B.floor=FloorDrawn(B.x,B.y,B.z);
            const double T=Game.time*.11; B.Step(Dt,.22*FMath::Cos(T),.22*FMath::Sin(T*1.3),B.floor);
            // Along the middle of whatever he drives.
            const double Along=FMath::Clamp((B.x-P.x)*FMath::Cos(P.yaw)+(B.y-P.y)*FMath::Sin(P.yaw),-FMath::Max(0.,Long-Round),FMath::Max(0.,Long-Round));
            if(B.Touched(P.x+FMath::Cos(P.yaw)*Along,P.y+FMath::Sin(P.yaw)*Along,P.z+.05,P.z+High,Round+.06)) PopBubble(i,true);
            else if(B.age>B.life || (B.age>1.5 && Game.Obstructed(B.x,B.y,B.z,B.Size()*.35,.2))) PopBubble(i,false);
        }
        if(Body->IsVisible()!=B.on) Body->SetVisibility(B.on);
        if(!B.on) continue;
        const double S=B.Size(), Wob=.055*FMath::Exp(-B.age*.25)+.018; const double T=B.age*7.+i;
        Body->SetWorldTransform(FTransform(FRotator(12.*FMath::Sin(T*.21),B.age*24.+i*40.,9.*FMath::Cos(T*.17)),FVector(B.x,B.y,B.z)*100.,FVector(S*(1.+Wob*FMath::Sin(T)),S*(1.+Wob*FMath::Sin(T+2.1)),S*(1.+Wob*FMath::Sin(T+4.2)))));
    }
}

// Is it a statue? As long as he looks it does not stir, but as soon as he turns his back it stands there in another way, and looks at him. Whoever waits
// before it for a moment gets a wave; it jumps when he jumps, and dances when he dances.
void AIslandPilot::StepGolden(FArtiest& One,double Dt,double Dist,bool bSeen)
{
    using IslandTown::EDo; if(One.Person<0) return;
    const auto& Who=IslandTown::People[One.Person]; const auto Of=[&](uint8 Do) { return IslandTown::Rows[Who.Rig][Do]; };
    if(!One.Body) {
        if(One.bTried || Dist>140.) return;
        One.bTried=true; One.Body=CastMesh(Who.Mesh,1,0.f); if(!One.Body) return;
        for(int i=0;i<One.Body->GetNumMaterials();i++) if(auto* Skin=One.Body->CreateDynamicMaterialInstance(i)) { Skin->SetScalarParameterValue(TEXT("Gild"),1.f); Skin->SetVectorParameterValue(TEXT("TintB"),FLinearColor(.80f,.46f,.10f)); }
        One.Body->SetCullDistances(12000,14000); One.Face=FMath::RadiansToDegrees(One.Yaw); One.Do=uint8(EDo::Hips); One.Was=One.Do; One.Frame=One.Froze=20.;
    }
    const bool bShow=One.bOut && Dist<140.; if(One.Body->IsVisible()!=bShow) One.Body->SetVisibility(bShow);
    if(!bShow) return;
    static const struct { EDo Do; double Frame; } Poses[]={{EDo::Hips,20.},{EDo::Point,34.},{EDo::Wave,18.},{EDo::Cheer,14.},{EDo::Dance,22.},{EDo::Clap,8.},{EDo::Dance,70.},{EDo::Talk,60.},{EDo::Bow,30.}};
    const Pose& P=Game.Player(); const bool bLevel=FMath::Abs(P.z-One.At.Z)<2.2; const double ToHim=FMath::RadiansToDegrees(FMath::Atan2(P.y-One.At.Y,P.x-One.At.X));
    bool bJumps=false; One.Woke+=Dt; One.Unseen=bSeen?0.:One.Unseen+Dt;
    const auto Take=[&](EDo Do,double Frame,double Long) { One.Was=One.Do; One.Froze=One.Frame; One.Do=uint8(Do); One.Frame=Frame; One.Blend=0.; One.Alive=Long; };
    const auto Next=[&] { One.Pose=(One.Pose+1+int(FMath::Frac(Game.time*7.31)*3.))%int(UE_ARRAY_COUNT(Poses)); return Poses[One.Pose]; };
    if(One.Alive>0.) {
        One.Alive-=Dt; One.Frame+=30.*Dt;
        if(News.Party>.6 && One.Do==uint8(EDo::Dance) && Dist<17.) One.Alive=FMath::Max(One.Alive,.5);
        if(One.Alive<=0.) { const auto Q=Next(); Take(Q.Do,Q.Frame,0.); if(Dist<20.) Sounds.PlayAt(ESound::ding,.10,One.At,ViewYaw,5.,2.); }
    } else {
        if(bLevel && Dist<13. && News.Jump>.35 && News.Jump-Dt<=.35) { Take(EDo::Hop,0.,1.1); One.Hop=1.; bJumps=true; }
        else if(News.Party>1. && Dist<17.) { Take(EDo::Dance,0.,2.); bJumps=true; }
        else if(One.Unseen>.7 && One.Unseen-Dt<=.7 && Dist<30.) { const auto Q=Next(); One.Do=One.Was=uint8(Q.Do); One.Frame=One.Froze=Q.Frame; One.Blend=1.; if(Dist>1.2) One.Face=ToHim; }      // behind his back
        One.Near=bLevel && Dist<3.6 && bSeen && Game.active==Foot && FMath::Abs(P.speed)<.6?One.Near+Dt:0.;
        if(One.Near>1.3 && One.Woke>8.) { Take(EDo::Wave,0.,2.6); bJumps=true; One.Near=0.; }
    }
    if(bJumps && One.Woke>2.) {
        One.Woke=0.; if(Dist<30.) { Sounds.PlayAt(ESound::magic_sparkle,.45,One.At,ViewYaw,6.); Sounds.PlayAt(ESound::kids_yay,.22,One.At,ViewYaw,6.); }
        for(int i=0;i<18;i++) { const double A2=i*.349; Effects.Emit(One.At+FVector(FMath::Cos(A2)*.4,FMath::Sin(A2)*.4,.3+.08*i),FVector(FMath::Cos(A2)*.6,FMath::Sin(A2)*.6,.9),{1.f,.82f,.25f,1.f},EIslandMask::Halo,1.1,.08,0.,.8); }
        for(int Id:One.Crowd) { FFolk& Fan=Folk[Id]; if(Fan.SayLeft<=0. && Fan.Person>=0 && !Fan.bAway) { Fan.Say=uint8(TownChild(Fan)?EDo::Hop:EDo::Clap); Fan.SayLeft=TownChild(Fan)?1.1:2.2; Fan.bFaces=false; } }
    }
    // When it is alive it turns to him as well.
    if(One.Alive>0. && Dist>1.2 && One.Do!=uint8(EDo::Dance)) One.Face+=FMath::Clamp(FMath::FindDeltaAngleDegrees(One.Face,ToHim),-160.*Dt,160.*Dt);
    One.Blend=FMath::Min(1.,One.Blend+Dt*3.4); One.Hop=FMath::Max(0.,One.Hop-Dt*2.1);
    const auto Row=[&](uint8 Do,double Frame) { const auto R=Of(Do); return float(R.First+FMath::Fmod(FMath::Max(0.,Frame),double(FMath::Max<int>(1,R.Frames)))); };
    const float Old=One.Blend<1.?Row(One.Was,One.Froze):Row(One.Do,One.Frame), New=Row(One.Do,One.Frame), Mix=One.Blend<1.?float(One.Blend*One.Blend*(3.-2.*One.Blend)):0.f;
    const float Rows[7]={.4f,1.f,Old,FMath::Abs(Old-One.Rows[0])<4.f?One.Rows[0]:Old,New,FMath::Abs(New-One.Rows[1])<4.f?One.Rows[1]:New,Mix}; One.Rows[0]=Old; One.Rows[1]=New;
    // Where it stood goes along: UpdateInstanceTransform leaves that where CastMesh parked it, 900 m down, and then it is one smear for ever (le-goud, build 6).
    const FTransform Now(FRotator(0.,One.Face-90.,0.),(One.At+FVector(0.,0.,.30*FMath::Sin(PI*One.Hop)))*100.); const bool bFar=!One.bStood || FMath::Abs(FMath::FindDeltaAngleDegrees(One.Stood.Rotator().Yaw,Now.Rotator().Yaw))>14.;
    One.Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{bFar?Now:One.Stood},true,false,true); One.Stood=Now; One.bStood=true;
    One.Body->SetCustomData(0,TConstArrayView<float>(Rows,7),false);
}
