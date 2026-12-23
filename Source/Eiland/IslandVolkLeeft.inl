// Whoever is close to him is as alive as he is: the people of the town and his friends. Out of sight and further away they play their
// movements from a texture (IslandFolk.cpp); near him they are put together like the hero himself, out of the same movements (IslandVolk.inl),
// so nobody sees the change. And then: feet that stay where they stand, on a kerb and on a slope as well; steps when they turn; weight when
// they set off and stop; a jump aside with their knees up; eyes that go first and a head that follows; a smile for him; a hand that really
// meets his. No engine in here: Tests/Volk.cpp plays exactly this. IslandVolkShow.inl does it in the game.
// Included after IslandGang.inl and IslandDuo.inl.
#pragma once
#include "IslandVolk.inl"

namespace alive
{
// One of the ten figures, counted in the centimetres of a boy.
struct FKin : FFrame
{
    const IslandVolk::FFigure* Of=nullptr; FVector3f Skin[B::Bones]; FQuat4f Still[B::Kept];
    int Stand[2]={-1,-1}; mutable island::tred::V Homes[4][2]; mutable double Turns[4][2]; mutable int Known[4]={-1,-1,-1,-1};
};
constexpr int Kins=int(sizeof(IslandVolk::Figures)/sizeof(IslandVolk::Figures[0]));
const FKin& KinOf(int Which)
{
    static FKin All[Kins]; FKin& K=All[Which];
    if(!K.Of) {
        K.Of=&IslandVolk::Figures[Which]; K.Tall=K.Of->Tall; const float Less=1.f/K.Tall;
        const auto Of3=[](const float* V) { return FVector3f(V[0],V[1],V[2]); };
        for(int i=0;i<B::Bones;i++) { K.Skin[i]=Of3(K.Of->Rest[i]); K.Rest[i]=K.Skin[i]*Less; }
        for(int i=0;i<Kinds;i++) { K.Arm[i]=Of3(K.Of->Arm[i])*Less; const float* Q=K.Of->Still[i]; K.Still[i]=FQuat4f(Q[0],Q[1],Q[2],Q[3]); }
    }
    return K;
}

// One of their movements at a moment; Frame in pictures of 1/30 second, as the game counts them.
void Read(const FKin& K,int Clip,double Frame,FStance& Out)
{
    const auto& V=*K.Of; const auto& C=V.Strips[Clip];
    const double Span=C.Loop?double(C.Frames):FMath::Max(1.,double(C.Frames-1));
    const double F=(C.Loop?FMath::Fmod(FMath::Max(0.,Frame),Span):FMath::Clamp(Frame,0.,Span))*double(C.Steps)/Span;
    const int Step=FMath::Clamp(FMath::FloorToInt(F),0,int(C.Steps)-1), Row=C.First+Step; const float Part=float(F-Step);
    constexpr float U=1.f/32767.f;
    for(int i=0;i<Kinds;i++) Out.Turn[i]=K.Still[i];
    const int16 *P=V.Turns+Row*V.Count*3, *Q=P+V.Count*3;
    const auto Whole=[](const int16* A) { const float X=A[0]*U,Y=A[1]*U,Z=A[2]*U; return FQuat4f(X,Y,Z,FMath::Sqrt(FMath::Max(0.f,1.f-X*X-Y*Y-Z*Z))); };
    for(int n=0;n<V.Count;n++,P+=3,Q+=3) Out.Turn[V.Lives[n]]=Nlerp(Whole(P),Whole(Q),Part);
    const int16 *S=V.Shifts+Row*B::Moving*3, *T=S+B::Moving*3; const float M=B::Far/32767.f/K.Tall;
    for(int i=0;i<B::Moving;i++,S+=3,T+=3) Out.Shift[i]=FMath::Lerp(FVector3f(S[0],S[1],S[2]),FVector3f(T[0],T[1],T[2]),Part)*M;
}
// For as long as this is there everything counts with the bones of that figure.
struct FAs { explicit FAs(const FKin& K) { Whose=&K; } ~FAs() { Whose=nullptr; } };

// What is wanted of one of them in this picture. All lengths in the world are metres, and Body has the scale Big: how many times as big as the boy.
struct FVolkWants
{
    int Does=0; double Row=0., Beat=1.;                  // the movement, where it is (30 a second) and how fast it runs
    bool bKin=true; int Stands=0, Walks=-1, Runs=-1;     // or he just stands, walks and runs: which of his movements those are
    double Speed=0.;                                     // over the ground, metres a second
    bool bOwn=true;                                      // his feet are his own; or else they belong to the movement
    bool bGround=true; double Climb=0., Gap=0.;          // in the air: how fast he goes up, and how far below him the ground is
    double Look=0., Nod=0.;                              // where his eyes go: degrees to his left, and up
    double Glad=0.;                                      // 0 to 1: a smile
    double Speaks=0.;                                    // 0 to 1: how loud he talks; his mouth goes along
    int Hails=-1; double HailRow=0.;                     // he has something in his right hand: this movement of that arm is then for his left one, on top of what he does
    EClip Two=EClip::Count; double TwoRow=0.;            // together with him: a movement of the hero's, and his hands (IslandDuo.inl)
    double Fade=.28;
};
struct FVolkAlive
{
    FGang Gang; FDuoHands Two; FEase Yaw,Pitch,Glad,Clear,Hail,Jaw; int Hails=-1; double HailRow=0., Clock=0., Breath=0., NextBlink=1., Blink=9., Heading=0., Phase=0.; int Key=-1; bool bFresh=true, bBeat=false;
    double Head() const { return Yaw.At; }
};

// The whole of him, up to and with his feet. Chance: a number between 0 and 1, another one every time. Floor as in FGang::Stand.
template<class FPlace,class FFloor,class FChance,class FHandsOn> void Enliven(const FKin& K,FVolkAlive& A,const FVolkWants& W,const FPlace& Body,double Big,double Heading,double Dt,const FFloor& Floor,const FChance& Chance,const FHandsOn& HandsOn,FBody& Bones)
{
    const FAs As(K); static FStance S;
    const FVector3f X(1.f,0.f,0.f),Y(0.f,1.f,0.f),Z(0.f,0.f,1.f);
    const auto Turned=[&](int Bone,const FQuat4f& By) { auto& Q=S.Turn[Place(Bone)]; Q=Q*By; };
    auto& G=A.Gang; const bool bTwo=W.Two!=EClip::Count, bKin=W.bKin && !bTwo; const double V=FMath::Max(0.,W.Speed)/Big;
    if(A.bFresh) { G.Forget(); A.Two.Forget(); A.Yaw=A.Pitch=FEase(); A.Yaw.At=W.Look; A.Pitch.At=W.Nod; A.Glad=FEase(); A.Key=-1; }
    A.Clock+=Dt;
    // ---- The movement. Standing, walking and running are one: how much of each follows from how fast he really goes.
    const int Key=bTwo?2000+int(W.Two):bKin?1000+W.Stands:W.Does; const bool bCut=!A.bFresh && Key!=A.Key; A.Key=Key;
    if(A.bFresh) { G.Pace.At=V; G.Pace.Speed=0.; }
    G.Pace.To(V,V>G.Pace.At?9.:11.,Dt);
    if(bCut) G.Quick=FMath::Clamp(4.4/FMath::Max(.02,W.Fade),5.,24.);
    const double Beat=V>.05?V/island::tred::Stride(V):0.; if(bKin) A.Phase=FMath::Frac(A.Phase+Beat*Dt);
    const double Strolls=W.Walks>=0?FMath::Max(.3,double(K.Of->Strips[W.Walks].Speed)/K.Tall):1., Jogs=W.Runs>=0?FMath::Max(Strolls*1.4,double(K.Of->Strips[W.Runs].Speed)/K.Tall):2.;
    const auto Pose=[&](double Later,FStance& To) {
        if(bTwo) { Read(W.Two,W.TwoRow+30.*Later,To); return; }
        if(!bKin) { Read(K,W.Does,W.Row+30.*W.Beat*Later,To); return; }
        const double Goes=FMath::Max(0.,G.Pace.At+G.Pace.Speed*Later), Part=FMath::Frac(A.Phase+Beat*Later); static FStance More;
        const float Walk=W.Walks<0?0.f:float(FMath::SmoothStep(.05,.62,Goes));
        if(Walk>0.f) {
            Read(K,W.Walks,Part*K.Of->Strips[W.Walks].Frames,To);
            if(const float Run=W.Runs<0?0.f:float(FMath::SmoothStep(Strolls*1.25,Jogs*.95,Goes));Run>0.f) { Read(K,W.Runs,Part*K.Of->Strips[W.Runs].Frames,More); Mix(To,More,Run); }
            if(const float Flies=float(FMath::SmoothStep(Jogs*1.3,Jogs*2.1,Goes));Flies>0.f) { Read(EClip::Sprint,Part*Film(EClip::Sprint).Frames,More); Mix(To,More,Flies*.85f); }     // for his life, laughing
        }
        if(Walk<1.f) { Read(K,W.Stands,W.Row+30.*W.Beat*Later,More); if(Walk<=0.f) To=More; else Mix(To,More,1.f-Walk); }
    };
    G.bGoing=bKin; G.Flowing(bCut,Pose,Dt,S);
    // Somebody with a telephone or an ice cream waves with his other hand.
    if(W.Hails>=0) { A.Hails=W.Hails; A.HailRow=W.HailRow; } else A.HailRow+=30.*Dt;
    A.Hail.To(W.Hails>=0 && !bTwo?1.:0.,9.,Dt); if(A.bFresh) A.Hail=FEase();
    if(A.Hails>=0 && A.Hail.At>.003) {
        static FStance Arm; Read(K,A.Hails,A.HailRow,Arm); const float Part=float(FMath::Clamp(A.Hail.At,0.,1.));
        for(int i=B::ClavL;i<B::HimidL;i++) if(const int To=Place(i),From=Place(i+B::ClavR-B::ClavL);To>=0 && From>=0) { const FQuat4f& Q=Arm.Turn[From]; S.Turn[To]=Nlerp(S.Turn[To],FQuat4f(Q.X,-Q.Y,-Q.Z,Q.W),Part); }
    }
    G.Fly(S,W.Climb/Big,W.Gap/Big,!W.bGround,Dt);
    // ---- Breath, weight, a shoulder into the bend.
    A.Breath=FMath::Frac(A.Breath+Dt*(.26+FMath::Min(.4,V*.13))); const double Air=1.15*FMath::Sin(2.*PI*A.Breath);
    Turned(B::Chest,About(X,.9*Air)); Turned(B::Neck,About(X,-.6*Air));
    double By=Heading-A.Heading; while(By>PI) By-=2.*PI; while(By<-PI) By+=2.*PI;
    const double Rate=Dt>0. && !A.bFresh?FMath::Clamp(By/Dt,-6.,6.):0.; A.Heading=Heading;
    G.bFresh=A.bFresh; G.Weigh(bKin?V:0.,bKin?Rate*V*2.6:0.,bKin,Dt); G.bFresh=false;
    if(bKin) { Turned(B::Spine,About(X,-G.Lean.At*.5)*About(Y,-G.Side.At*.5)); Turned(B::Chest,About(X,-G.Lean.At*.3)*About(Y,-G.Side.At*.3)); }
    // Turning on the spot his shoulders and his head go first.
    if(bKin && V<.3) { const double Lead=FMath::Clamp(Rate*5.,-16.,16.); Turned(B::Spine,About(Z,Lead*.45)); Turned(B::Chest,About(Z,Lead*.35)); }
    HandsOn(S,Bones);
    for(int i=0;i<Kinds;i++) Joint(S,i,Bones);
    // ---- His eyes are there first, his head comes after them, and his shoulders do a little of it.
    A.Yaw.To(W.Look,6.2,Dt); A.Pitch.To(W.Nod,6.2,Dt);
    if(const double Aside=FMath::Clamp(A.Yaw.At-FMath::Clamp(A.Yaw.At,-34.,34.),-30.,30.);FMath::Abs(Aside)>.05 && !bTwo) { Turned(B::Chest,About(Z,-Aside*.5)); for(int i=0;i<Kinds;i++) Joint(S,i,Bones); }
    {
        const FQuat4f Half=About(Z,-A.Yaw.At*.40)*About(X,A.Pitch.At*.42), Nape=Half*Bones.G[B::Neck], Skull=Half*Half*Bones.G[B::Head];
        FSeated::Keep(S,Bones,B::Neck,Nape); Bones.G[B::Neck]=Nape; FSeated::Keep(S,Bones,B::Head,Skull);
        const double Side=FMath::Clamp((W.Look-A.Yaw.At)*.6+A.Yaw.At*.16,-20.,20.), Lift=FMath::Clamp((W.Nod-A.Pitch.At)*.6+A.Pitch.At*.16,-10.,10.);
        for(int e=0;e<2;e++) S.Turn[Place(e?B::EyeR:B::EyeL)]=About(Z,-Side)*About(X,Lift);
    }
    A.Glad.To(W.Glad,5.,Dt);
    if(A.Glad.At>.01) for(int e=0;e<2;e++) {
        S.Shift[B::Keep[Place(e?B::SmileR:B::SmileL)].Moves]+=FVector3f(e?-.35f:.35f,-.15f,.55f)*float(A.Glad.At);
        S.Shift[B::Keep[Place(e?B::BrowR:B::BrowL)].Moves]+=FVector3f(0.f,.05f,.1f)*float(A.Glad.At*1.2);
    }
    // His mouth: syllables of all lengths, and now and then a breath.
    {
        const double T=A.Clock, Word=FMath::Max(0.,FMath::Sin(T*19.)*.55+FMath::Sin(T*11.3+1.)*.45+.15)*(FMath::Sin(T*2.3)>-.72?1.:0.);
        A.Jaw.To(W.Speaks*Word,34.,Dt); if(A.bFresh) A.Jaw=FEase();
        if(A.Jaw.At>.01) { const int J=Place(B::Jaw); const FQuat4f Open=About(X,-15.*FMath::Clamp(A.Jaw.At,0.,1.)); S.Turn[J]=Nlerp(S.Turn[J],Open,float(FMath::Clamp(W.Speaks*2.,0.,1.))); }
    }
    // He blinks; and also when his eyes go somewhere else.
    A.NextBlink-=Dt; A.Blink+=Dt; if(A.NextBlink<=0. || (A.Blink>1.4 && FMath::Abs(W.Look-A.Yaw.At)>32.)) { A.NextBlink=1.5+3.8*Chance(); A.Blink=0.; }
    const double Shut=FMath::Max(0.,1.-FMath::Abs(A.Blink-.075)/.085);
    for(int e=0;e<2;e++) {
        auto& U=S.Turn[Place(e?B::LiduR:B::LiduL)]; auto& L=S.Turn[Place(e?B::LiddR:B::LiddL)];
        if(Shut>0.) { U=Nlerp(U,About(X,-B::LidUp),float(Shut)); L=Nlerp(L,About(X,B::LidLow),float(Shut)); }
    }
    for(int i=0;i<Kinds;i++) Joint(S,i,Bones);
    // ---- His feet.
    if(!(bTwo?OwnFeet(W.Two):W.bOwn)) G.Feet.Forget();
    else {
        const int Which=bKin?FMath::Clamp(W.Stands,0,3):0;
        if(K.Known[Which]!=W.Stands) { K.Known[Which]=W.Stands; static FStance Quiet; static FBody Stood; Read(K,W.Stands,0.,Quiet); for(int i=0;i<Kinds;i++) Joint(Quiet,i,Stood); FGang::FindHome(K,Stood); for(int e=0;e<2;e++) { K.Homes[Which][e]=K.Home[e]; K.Turns[Which][e]=K.Toes[e]; } }
        for(int e=0;e<2;e++) { K.Home[e]=K.Homes[Which][e]; K.Toes[e]=K.Turns[Which][e]; }
        G.Stand(Bones,Body,A.Phase,FMath::Max(0.,W.Speed),bKin && V>.10,W.bGround,true,false,W.Climb,Dt,Floor,Big);
    }
    // In a hop or a dance his feet are where the movement has them; but never in the ground.
    {
        double Up=0.; const auto Where=Body.GetLocation(); const auto Turn=Body.GetRotation(); const FQuat4f Q(float(Turn.X),float(Turn.Y),float(Turn.Z),float(Turn.W));
        if(!(bTwo?OwnFeet(W.Two):W.bOwn) || !W.bGround) for(int e=0;e<2;e++) {
            const int F=e?B::FootR:B::FootL;
            for(int k=0;k<2;k++) {
                const FVector3f At=Q.RotateVector(Bones.P[F]+Bones.G[F].RotateVector(FVector3f(0.f,k?7.4f:-4.f,-K.Rest[F].Z+(k?1.2f:.4f))))*float(Big);
                Up=FMath::Max(Up,(Floor((Where.X+At.X)*.01,(Where.Y+At.Y)*.01,Where.Z*.01)*100.+(k?1.2:.4)*Big-Where.Z-At.Z)/Big);
            }
        }
        A.Clear.To(FMath::Clamp(Up,0.,14.),Up>A.Clear.At?60.:14.,Dt); if(A.bFresh) { A.Clear=FEase(); A.Clear.At=FMath::Clamp(Up,0.,14.); }
        const float Lifts=float(FMath::Max(A.Clear.At,FMath::Clamp(Up,0.,14.))); if(Lifts>.01f) for(int i=0;i<Kinds;i++) Bones.P[B::Keep[i].Bone].Z+=Lifts;
    }
    A.Two.Take(Bones);
    G.Halve(Bones);
    A.bFresh=false;
}
}
