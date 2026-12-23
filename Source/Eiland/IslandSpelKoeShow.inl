// Two in one cow, drawn (IslandSpelKoe.cpp has the rules). Part of IslandSpelWeideShow.cpp. Each wears half a cow that hangs on his shoulders, in between is
// a piece of rubber that is as long as they are apart, and in front nods a head on a spring. Nobody in it? Then the cow lies asleep at the start.
namespace weideshow
{
using Cow=Weide::Cow;
constexpr double SheepY=-2.6, SheepHalf=.42, SuitZ=.54;
const FTransform Facing(FRotator(0.,90.,0.));                   // a figure looks along y of its own frame, a costume is made along x
}

void FWeideShow::Herd(const W& G,FWho& One,int Place,double Tall,double Dt,FPose& P)
{
    const auto& R=G.cow; const double S=G.now-R.since, V=FMath::Abs(R.v[Place]), Long=R.x[0]-R.x[1]-W::CowLong, Beat=P.Frame; const FVector Up(0.,0.,1.);
    const auto Clip=[&](EClip Which,double Frame,double Fade=.16) { P.Clip=Which; P.Frame=FMath::Max(0.,Frame); P.Fade=Fade; };
    double X=0.,Y=0.,Z=0.,Way=0.; G.CowAt(Place,X,Y,Z,Way); bool bHolds=true;
    if(R.phase==Cow::Runs) {
        P.Joy=.55+.45*FMath::Min(1.,FMath::Abs(Long)); One.Step+=Dt*30.*FMath::Clamp(V/3.7,.25,1.7); if(FMath::Fmod(Clock+Place*1.9,3.6)<1.5 || FMath::Abs(Long)>.6) Look(P,W::Koe,Place);
        if(Z>.10) Clip(EClip::Jump,4.+14.*Z,.08); else if(V<.5) Clip(EClip::Hop,Beat,.14); else Clip(V>3.4?EClip::Sprint:V>1.4?EClip::Run:EClip::Walk,One.Step,.14);
        // Long and thin: the front one leans into it like an ox, the back one is dragged along on his heels. Short and fat: both bounce.
        const double Pull=FMath::Clamp((Long-.2)*.9,0.,1.), Push=FMath::Clamp(-Long*2.4,0.,1.); P.Pitch=-6.-3.*FMath::Min(2.,V/2.)-(Place?-24.*Pull:16.*Pull)+(Place?10.:-12.)*Push; if(Place && Pull>.45 && Z<.1) Clip(EClip::Skid,Beat,.12);
        P.At.Z+=.045*One.Heave+.05*Push*FMath::Abs(FMath::Sin(Clock*17.)); P.Roll=2.6*FMath::Sin(One.Step*.32)*FMath::Min(1.,V/3.);
    } else if(R.phase==Cow::Falls) {
        const double T0=Place?.16:0., T1=T0+.62, K=FMath::Clamp((S-T0)/(T1-T0),0.,1.); P.Joy=1.; P.About=.55; bHolds=false; P.bLooks=false;
        if(S<T1) { P.Pitch=-(Place?110.:290.)*Soft(0.,1.,K); Clip(K<.05?EClip::Sprint:EClip::Chute,K<.05?One.Step:Beat*1.7,.1); }
        else if(S<1.75) { P.Pitch=Place?-110.+20.*FMath::Exp(-6.*(S-T1))*FMath::Sin(S*20.):70.; Clip(EClip::Tread,Beat*2.1,.1); }
        else { const double U=Soft(1.75,2.05,S); P.Pitch=(Place?-110.:70.)*(1.-U); P.About=.55*(1.-U); P.At.Z+=.35*4.*U*(1.-U); Look(P,W::Koe,Place); P.Yaw+=(Place?-58.:62.)*U; Clip(S<2.05?EClip::Jump:S<4.2?EClip::Laugh:EClip::Cheer,S<2.05?6.:S<4.2?FMath::Fmod((S-2.05)*30.+Place*17.,83.):(S-4.2)*30.,.14); }
    } else if(R.phase==Cow::Back) {
        One.Step+=Dt*30.*1.5; Clip(EClip::Sprint,One.Step,.14); P.Pitch=-10.; P.Joy=.8; if(FMath::Fmod(Clock,2.4)<1.) Look(P,W::Koe,Place);
    } else {
        // Waiting and counting: they trample, and look at each other.
        const double Ready=R.phase==Cow::Counts?1.:0.; Clip(One.Heave>.25?EClip::Hop:EClip::Balance,Beat,.2); P.Pitch=-7.*Ready; P.Joy=.4+.4*Ready; P.At.Z+=Ready*.03*FMath::Abs(FMath::Sin(Clock*11.+Place)); if(FMath::Fmod(Clock+Place,5.)<3.4) Look(P,W::Koe,Place);
    }
    // Whoever moos throws his head back; whoever does the other thing lifts his behind.
    if(const double Calls=G.now-R.called[Place]; Calls<.7 && Calls>=0. && R.phase!=Cow::Falls) { const double K=FMath::Sin(PI*Calls/.7); P.Pitch+=(Place?-15.:13.)*K; P.At.Z+=Place?.10*K:0.; }
    if(bHolds) { const FQuat Q=FRotator(P.Pitch,P.Yaw,P.Roll).Quaternion(); for(int e=0;e<2;e++) P.Take(e,P.At+Q.RotateVector(FVector(.31,e?.095:-.095,.885))*Tall,Q.RotateVector(FVector(0.,0.,-1.)),Q.RotateVector(FVector(1.,0.,0.)),.95,.92); }
}

void FWeideShow::Cows(AIslandPilot& Me,const W& G,double Dt)
{
    auto& T=Me.WeideParts; for(const auto* One:T.Suit) if(!One) return;
    const auto& R=G.cow; const FStage F(W::Stands(W::Koe)); const double S=G.now-R.since; const FVector Up(0.,0.,1.); const bool bOn=G.Who(W::Koe,0)!=W::Nobody || G.Who(W::Koe,1)!=W::Nobody; auto& C=Suit;
    // ---- The two halves: on whoever wears them, or flat on the ground.
    FTransform Half[2];
    for(int p=0;p<2;p++) {
        const FWho* Who=Opposite(W::Koe,p); C.Worn[p]=FMath::Clamp(C.Worn[p]+(Who?Dt/.40:-Dt/.55),0.,1.); double X=0.,Y=0.,Z=0.,Way=0.; G.CowAt(p,X,Y,Z,Way);
        const FTransform Lies(F.Turn(FRotator(p?-2.:3.,Degrees(Way),0.).Quaternion()),F.In(X,Y,Z-.27+.012*FMath::Sin(Clock*1.7-p*.6)+.30*FMath::Abs(FMath::Sin(Clock*8.5-p*1.1))*FMath::Clamp((FMath::Abs(X-(p?-W::CowLong:0.))-.2)*2.,0.,1.))*100.);      // left behind halfway it hops home by itself
        if(Who) C.Last[p]=Facing*Who->Was; Half[p]=Lies; if(C.Worn[p]>0.) { Half[p].Blend(Lies,C.Last[p],float(Soft(0.,1.,C.Worn[p]))); }
    }
    // On the way back they throw the halves to each other: whoever was the front will be the back.
    if(R.phase==Cow::Back) { const double K=Soft(1.0,1.65,S); const FTransform Is[2]={Half[0],Half[1]}; for(int p=0;p<2;p++) { Half[p].Blend(Is[p],Is[1-p],float(K)); Half[p].AddToTranslation(Up*(p?95.:170.)*4.*K*(1.-K)); if(K>0. && K<1.) Half[p].SetRotation(Half[p].GetRotation()*FRotator((p?360.:-360.)*K,0.,0.).Quaternion()); } }
    T.Suit[1]->SetWorldTransform(Half[0]); T.Suit[3]->SetWorldTransform(Half[1]);
    // ---- The rubber in between. When it is over it shoots out from between them, up into the air.
    const FVector A=Half[1].TransformPosition(FVector(17.,0.,SuitZ*100.)), B=Half[0].TransformPosition(FVector(-17.,0.,SuitZ*100.)); const double Long=FMath::Max(12.,FVector::Dist(A,B)); const auto Thick=[](double L) { return FMath::Clamp(FMath::Sqrt(75./L),.60,1.34); };
    const double Wobble=1.+.05*FMath::Sin(Clock*21.)*FMath::Min(1.,FMath::Abs(R.v[0]-R.v[1])*.4); FTransform Mid((B-A).ToOrientationQuat(),A,FVector(Long*.01,Thick(Long)*Wobble,Thick(Long)/Wobble));
    const bool bFell=R.phase==Cow::Falls, bBack=R.phase==Cow::Back; const double Loose=bFell?Soft(.08,.12,S):bBack?1.-Soft(.25,.95,S):0.;
    if(Loose<=0. || !C.bLoose) { C.bLoose=Loose>0.; C.MidFrom=Mid; }
    if(Loose>0.) {
        const double K=bFell?FMath::Clamp((S-.10)/1.45,0.,1.):1., After=bFell?FMath::Max(0.,S-1.55):9., Shrinks=.42+.75*FMath::Exp(-2.2*FMath::Max(0.,S-.1))*FMath::Cos(S*13.)*(bFell?1.:0.), L=FMath::Max(.20,Shrinks)*100.;
        const FVector To=F.In(W::CowRun+4.1,-1.0,.62), At=FMath::Lerp(C.MidFrom.GetLocation()*.01,To,K)+Up*(4.*3.1*K*(1.-K)+.55*FMath::Abs(FMath::Sin(After*6.))*FMath::Exp(-After*2.4)); const FQuat Turn=F.Turn(FRotator(-640.*K+12.*FMath::Sin(After*9.)*FMath::Exp(-After*2.),25.*K,0.).Quaternion());
        FTransform Flies(Turn,At*100.,FVector(L*.01,Thick(L),Thick(L))); if(Loose<1.) { FTransform Both; Both.Blend(Mid,Flies,float(Loose)); Mid=Both; } else Mid=Flies;
    }
    T.Suit[2]->SetWorldTransform(Mid);
    // ---- The head, on its spring. In the hay it flies off, and it lands on whom it likes: on his friend, on himself, or next to them, and then it moos.
    const double Moos=G.now-R.called[0], Moo=Moos>=0. && Moos<1.1?FMath::Sin(PI*FMath::Min(1.,Moos/1.1)):0., Asleep=1.-Soft(0.,1.,C.Worn[0]);
    if(G.now-R.stepped<Dt*1.5 || G.now-R.tapped<Dt*1.5) C.NodV-=70.; const double Wants=-34.*Asleep*(1.+.12*FMath::Sin(Clock*1.7))+30.*Moo+14.*FMath::Clamp(Long*.01-.9,0.,1.)*(R.phase==Cow::Runs?1.:0.);
    { double Left=FMath::Min(Dt,.1); while(Left>0.) { const double H=FMath::Min(Left,.008); C.NodV+=((Wants-C.Nod)*170.-C.NodV*9.)*H; C.Nod+=C.NodV*H; Left-=H; } }
    const FTransform Neck=FTransform(FRotator(C.Nod,(5.*FMath::Sin(Clock*2.3)+9.*Moo*FMath::Sin(Clock*31.)*.3)*(1.-Asleep),0.),FVector(47.,0.,83.6))*Half[0]; FTransform Head=Neck;
    if(bFell || (bBack && S<.75)) {
        const int Joke=G.turns[W::Koe]%3; const double K=bFell?FMath::Clamp((S-.24)/1.10,0.,1.):1.-Soft(.05,.70,S); FTransform To(F.Turn(FRotator(8.+(Joke==2?26.*FMath::Max(0.,FMath::Sin((S-2.2)*2.6))*(S>2.2 && S<3.4?1.:0.):0.),72.,0.).Quaternion()),F.In(W::CowRun+2.7,1.05,.74)*100.);
        if(Joke<2) if(const FWho* Who=Opposite(W::Koe,1-Joke)) To=FTransform(FRotator(-8.+7.*FMath::Sin(Clock*8.)*FMath::Exp(-2.*FMath::Max(0.,S-1.3)),0.,0.),FVector(-3.,0.,112.))*Facing*Who->Was;
        if(K>0.) { FTransform Now2; Now2.Blend(Neck,To,float(K)); if(K<1.) { Now2.AddToTranslation(Up*(bFell?230.:60.)*4.*K*(1.-K)); if(bFell) Now2.SetRotation(Now2.GetRotation()*FRotator(-720.*K,0.,0.).Quaternion()); } Head=Now2; }
    }
    T.Suit[0]->SetWorldTransform(Head);
    // ---- What it leaves behind, and it keeps lying there for a while.
    if(R.calls[1]!=C.Flops) { if(C.Flops>=0 && R.calls[1]>C.Flops) { C.FlopAt=Half[1].TransformPosition(FVector(-46.,0.,0.))*.01; C.FlopAt.Z=W::Ground+.045; C.Flop=0.; } C.Flops=R.calls[1]; } C.Flop+=Dt;
    { const double Down=FMath::Min(1.,C.Flop/.20), Size=C.Flop<14.?1.-Soft(13.,14.,C.Flop):0., Flat=1.-.35*FMath::Exp(-7.*FMath::Max(0.,C.Flop-.2))*FMath::Cos(26.*FMath::Max(0.,C.Flop-.2))*(C.Flop>.2?1.:0.); Shows(T.Suit[5],Size>.02 && C.Flop<14.); if(Size>.02) T.Suit[5]->SetWorldTransform(FTransform(F.Turn(),(C.FlopAt+Up*.42*(1.-Down*Down))*100.,FVector(Size/FMath::Sqrt(Flat),Size/FMath::Sqrt(Flat),Size*Flat))); }
    // ---- The sheep beside them, with two children of the town in it. They come out of their own little barn.
    C.Sheep=FMath::Clamp(C.Sheep+(bOn?Dt/.9:-Dt/.9),0.,1.);
    {
        const double X=R.sheep, Rem=R.flat-G.now, Flat=Rem>0.?FMath::Min(1.-Soft(1.12,1.30,Rem),Soft(0.,.28,Rem)):0., Z0=W::Hops(X-SheepHalf)*.8, Z1=W::Hops(X+SheepHalf)*.8, Up1=Soft(0.,1.,C.Sheep);
        const double Turns=bBack?180.*Soft(0.,.08,S/W::Lasts(Cow::Back))*(1.-Soft(.94,1.,S/W::Lasts(Cow::Back))):0.;
        C.SheepAt=FTransform(F.Turn(FRotator(Degrees(FMath::Atan2(Z1-Z0,2.*SheepHalf))*(1.-Flat),Turns,-84.*Flat).Quaternion()),F.In(X,SheepY,.5*(Z0+Z1)+.30*Flat)*100.);
        FTransform Wool=C.SheepAt; Wool.AddToTranslation(-Up*25.*(1.-Up1)); T.Suit[4]->SetWorldTransform(Wool);
    }
}

// The two under the sheep: they are drawn with the guests of the fair (WeideGuest 8 and 9).
bool FWeideShow::Woolly(const W& G,int Nth,double Time,FTransform& At,float& RowA,float& RowB,float& Blend) const
{
    if(Suit.Sheep<=.02) return false;
    const auto& R=G.cow; const double S=G.now-R.since, K=Soft(0.,1.,Suit.Sheep), V=R.phase==Cow::Runs?R.sheepV:R.phase==Cow::Back?8.:0.; const bool bFlat=R.flat>G.now;
    const EClip Does=bFlat?EClip::Tread:Suit.Sheep<1.?EClip::Run:R.phase==Cow::Falls?(S<1.2?EClip::Run:EClip::Cheer):V>3.6?EClip::Sprint:V>.6?EClip::Run:EClip::Balance; const auto& Clip=IslandHero::Clips[int(Does)];
    const double Frame=FMath::Fmod(Time*30.*(bFlat?1.8:1.15)+Nth*11.,double(Clip.Frames)), Side=Nth?-1.:1.;
    const FTransform Local(FQuat(FRotator(0.,-90.,0.)),FVector((SheepHalf*Side-(1.-K)*2.2)*100.,0.,0.),FVector(Nth?.90:.96)); At=Local*Suit.SheepAt; RowA=RowB=float(Clip.First+Frame); Blend=0.f; return true;
}
