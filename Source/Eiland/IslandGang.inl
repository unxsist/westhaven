// How his movements are put together, bone by bone: the clips of IslandPoses.inl, the way from one into the other, and what comes on
// top of them when he goes on his own two feet. IslandAlive.cpp plays it in the game; Tests/Gang.cpp plays exactly the same without
// an engine, at sixty pictures a second, and counts how far a foot slides and where a bone jumps.
// Included after IslandHero.inl, IslandPoses.inl and IslandTred.h.
#pragma once

namespace alive
{
namespace B=IslandPoses;
using IslandHero::EClip;
constexpr int Wide=B::Bones*3, Floats=Wide*4;
constexpr int Kinds=int(B::Kept);
const IslandHero::FClip& Film(EClip Which) { return IslandHero::Clips[int(Which)]; }

// Where a bone is in the list of those that are kept.
int Place(int Bone)
{
    static int At[B::Bones]; static bool Known=false;
    if(!Known) { for(int& A:At) A=-1; for(int i=0;i<Kinds;i++) At[B::Keep[i].Bone]=i; Known=true; }
    return At[Bone];
}

struct FStance
{
    FQuat4f Turn[B::Kept];
    FVector3f Shift[B::Moving];
};

FQuat4f Nlerp(const FQuat4f& A,const FQuat4f& C,float W)
{
    const float Sign=(A|C)<0.f?-1.f:1.f;
    FQuat4f R(A.X+(C.X*Sign-A.X)*W,A.Y+(C.Y*Sign-A.Y)*W,A.Z+(C.Z*Sign-A.Z)*W,A.W+(C.W*Sign-A.W)*W);
    R.Normalize();
    return R;
}

// One clip at a moment between two of its rows.
void Read(EClip Which,double Frame,FStance& Out)
{
    const auto& C=Film(Which);
    const double F=C.Loop?FMath::Fmod(FMath::Max(0.,Frame),double(C.Frames)):FMath::Clamp(Frame,0.,double(C.Frames-1));
    const int Row=FMath::Clamp(int(C.First+FMath::FloorToInt(F)),0,int(B::Rows)-2);
    const float Part=float(F-FMath::FloorToDouble(F));
    const int16 *P=B::Turns[Row], *Q=B::Turns[Row+1];
    constexpr float K=1.f/32767.f;
    for(int i=0;i<Kinds;i++,P+=4,Q+=4)
        Out.Turn[i]=Nlerp(FQuat4f(P[0]*K,P[1]*K,P[2]*K,P[3]*K),FQuat4f(Q[0]*K,Q[1]*K,Q[2]*K,Q[3]*K),Part);
    const int16 *S=B::Shifts[Row], *T=B::Shifts[Row+1];
    constexpr float M=B::Far/32767.f;
    for(int i=0;i<B::Moving;i++,S+=3,T+=3) Out.Shift[i]=FMath::Lerp(FVector3f(S[0],S[1],S[2]),FVector3f(T[0],T[1],T[2]),Part)*M;
}

void Mix(FStance& A,const FStance& C,float W)
{
    if(W<=0.f) return;
    for(int i=0;i<Kinds;i++) A.Turn[i]=W>=1.f?C.Turn[i]:Nlerp(A.Turn[i],C.Turn[i],W);
    for(int i=0;i<B::Moving;i++) A.Shift[i]=FMath::Lerp(A.Shift[i],C.Shift[i],W);
}

struct FBody { FQuat4f G[B::Bones]; FVector3f P[B::Bones]; };

// Whose bones these are. Everybody on the island has the same ones, only longer or shorter. They are all counted in the centimetres of
// a boy (Tall: how many times as big as he is somebody really is), so that a step, a lean and a hand on a shoulder are the same for each.
struct FFrame
{
    FVector3f Rest[B::Bones], Arm[B::Kept];              // where a joint is in the model at rest, and from the joint before it
    float Tall=1.f;
    mutable island::tred::V Home[2]; mutable double Toes[2]={0.,0.}; mutable bool bHome=false;      // where his feet are when he just stands
};
const FFrame& Boy()
{
    static FFrame One; static bool bKnown=false;
    if(!bKnown) {
        bKnown=true;
        for(int i=0;i<B::Bones;i++) One.Rest[i]=B::Rest[i];
        for(int i=0;i<Kinds;i++) {
            const auto& K=B::Keep[i]; FVector3f& Arm=One.Arm[i]; Arm=K.Parent<0?B::Rest[K.Bone]:B::Rest[K.Bone]-B::Rest[K.Parent];
            if(K.Bone==B::Head) Arm.Z-=2.8f;             // a child's neck: short and full, the head low between the shoulders
            if(K.Bone==B::Back1) Arm.Y-=1.9f;            // and long hair falls outside the hood it comes closer to
        }
    }
    return One;
}
const FFrame* Whose=nullptr;                               // whose turn it is, when it is not the boy (IslandVolkLeeft.inl sets it, and puts it back)
const FFrame& Frame() { return Whose?*Whose:Boy(); }

void Joint(const FStance& S,int i,FBody& Out)
{
    const auto& K=B::Keep[i]; const FVector3f& Arm=Frame().Arm[i];
    const FVector3f Moves=K.Moves>=0?S.Shift[K.Moves]:FVector3f::ZeroVector;
    if(K.Parent<0) { Out.G[K.Bone]=S.Turn[i]; Out.P[K.Bone]=Arm+Moves; return; }
    Out.G[K.Bone]=Out.G[K.Parent]*S.Turn[i];
    Out.P[K.Bone]=Out.P[K.Parent]+Out.G[K.Parent].RotateVector(Arm+Moves);
}

double Slack(double Rate,double Dt) { return Dt<=0.?1.:1.-FMath::Exp(-Dt*Rate); }

// A spring without overshoot.
struct FEase
{
    double At=0., Speed=0.;
    void To(double Goal,double Omega,double Dt)
    {
        const double Step=FMath::Min(Dt,.05), E=FMath::Exp(-Omega*Step), D=At-Goal, V=Speed+Omega*D;
        At=Goal+(D+V*Step)*E; Speed=(Speed-Omega*V*Step)*E;
    }
};
// And one that swings past and comes back: what has weight. Loose: 1 = never past it, .5 = once well past it.
struct FSway
{
    double At=0., Speed=0.;
    void To(double Goal,double Omega,double Loose,double Dt)
    {
        const int Parts=FMath::Clamp(FMath::CeilToInt(Dt*120.),1,12);
        for(int i=0;i<Parts;i++) { const double H=FMath::Min(Dt,.1)/Parts; Speed+=((Goal-At)*Omega*Omega-2.*Loose*Omega*Speed)*H; At+=Speed*H; }
    }
};

bool Wet(EClip X) { return X==EClip::Crawl || X==EClip::Dive || X==EClip::Tread; }
bool Kin(EClip X) { return X==EClip::Idle || X==EClip::Walk || X==EClip::Run || X==EClip::Sprint; }
FQuat4f About(const FVector3f& Axis,double Degrees) { return FQuat4f(Axis,float(FMath::DegreesToRadians(Degrees))); }

// The movements themselves. Standing, walking, running and sprinting are one movement here: how much of each follows from how fast he
// goes, smoothly, and all of them keep the time of his steps. From that into anything else (and back) every bone keeps its speed.
struct FGang
{
    EClip Now=EClip::Idle; bool bFresh=true, bGoing=false;
    double At=0., Rate=30., Quick=16.;
    FEase Pace;                                          // how fast his body thinks he goes: it is a moment behind his feet
    FSway Lean, Side; double Last=0., Pull=0.;           // degrees forward and to the side, from his feet
    double Clock=0.;
    FEase Up, Aloft; double High=0.;                     // off the ground: going up or coming down, and for how long
    island::tred::Flow Flow;
    island::tred::Walker Feet;

    // Clip, Frame: what is wanted. Speed: over the ground, metres a second, or below zero when his feet have nothing to do with it.
    // Phase: of his stride. Fade: in how many seconds the new movement should be there.
    void Play(EClip Which,double Frame,double Speed,double Phase,double Dt,double Fade,FStance& Out)
    {
        const bool bKin=Kin(Which) && Speed>=0.;
        const bool bCut=!bFresh && (bKin?!(Kin(Now) && bGoing):Which!=Now || bGoing);
        if(bFresh) { Pace.At=FMath::Max(0.,Speed); Pace.Speed=0.; Flow.Forget(); }
        Pace.To(FMath::Max(0.,Speed),bKin?(Speed>Pace.At?11.:13.):13.,Dt);
        Clock+=Dt;
        if(!bCut && !bKin) { const double On=Frame-At; if(Dt>0. && On>=0.) Rate=FMath::Min(On/Dt,90.); }
        // Out of the water he finds his feet and comes upright: that takes a moment.
        if(bCut && !Wet(Which) && Wet(Now)) Fade=FMath::Max(Fade,.38);
        if(bCut) { Quick=FMath::Clamp(4.4/FMath::Max(.02,Fade),8.,24.); Rate=30.; }
        At=Frame; Now=Which; bGoing=bKin;
        const double Beat=Speed>.05?Speed/island::tred::Stride(Speed):0.;
        const auto Pose=[&](double Later,FStance& To) {
            if(bKin) Steps(Phase+Beat*Later,Later,To);
            else Read(Which,Frame+Rate*Later,To);
        };
        Flowing(bCut,Pose,Dt,Out);
    }

    // Pose(Later,To): the movement so many seconds from now. After a cut every bone keeps the speed it had, and the difference dies away.
    template<class FPose> void Flowing(bool bCut,const FPose& Pose,double Dt,FStance& Out)
    {
        Pose(0.,Out);
        constexpr double Soon=1./60.;
        static FStance Next;
        if(bCut) Pose(Soon,Next);
        static float Lazy[B::Kept]; static bool bKnown=false;
        if(!bKnown) {
            bKnown=true;
            for(int i=0;i<Kinds;i++) {
                const int K=B::Keep[i].Bone;
                const bool Arm=(K>=B::UarmL && K<=B::Pi2L) || (K>=B::UarmR && K<=B::Pi2R), Hand=(K>=B::HandL && K<=B::Pi2L) || (K>=B::HandR && K<=B::Pi2R);
                Lazy[i]=Hand?.74f:Arm?.82f:K==B::Head || K==B::Neck?.88f:1.f;
            }
        }
        static_assert(sizeof(FQuat4f)==16 && sizeof(FVector3f)==12);
        island::tred::Q Turn[B::Kept],Soonest[B::Kept]; island::tred::V Shift[B::Moving];
        for(int i=0;i<Kinds;i++) { const auto& Q=Out.Turn[i]; Turn[i]={Q.X,Q.Y,Q.Z,Q.W}; if(bCut) { const auto& R=Next.Turn[i]; Soonest[i]={R.X,R.Y,R.Z,R.W}; } }
        for(int i=0;i<B::Moving;i++) Shift[i]={Out.Shift[i].X*.01,Out.Shift[i].Y*.01,Out.Shift[i].Z*.01};
        Flow.Step(Turn,Shift,Kinds,B::Moving,bCut?Soonest:nullptr,Soon,bCut,Quick,Lazy,Dt);
        for(int i=0;i<Kinds;i++) Out.Turn[i]=FQuat4f(float(Turn[i].x),float(Turn[i].y),float(Turn[i].z),float(Turn[i].w));
        for(int i=0;i<B::Moving;i++) Out.Shift[i]=FVector3f(float(Shift[i].x*100.),float(Shift[i].y*100.),float(Shift[i].z*100.));
        bFresh=false;
    }

    // Standing, walking, running, sprinting: a mixture, at one moment of the stride.
    void Steps(double Phase,double Later,FStance& To) const
    {
        const double V=FMath::Max(0.,Pace.At+Pace.Speed*Later), Part=FMath::Frac(Phase);
        static FStance Second;
        const float Goes=float(FMath::SmoothStep(.05,1.1,V));
        const auto Step=[&](EClip X,FStance& Into) { Read(X,Part*Film(X).Frames,Into); };
        if(V<2.7) { Step(EClip::Walk,To); if(V>1.3) { Step(EClip::Run,Second); Mix(To,Second,float(FMath::SmoothStep(1.3,2.7,V))); } }
        else { Step(EClip::Run,To); if(V>4.2) { Step(EClip::Sprint,Second); Mix(To,Second,float(FMath::SmoothStep(4.2,7.0,V))); } }
        if(Goes<1.f) { Read(EClip::Idle,(Clock+Later)*30.,Second); Mix(To,Second,1.f-Goes); }
    }

    // In the air he does not hang still: off he goes with one leg long behind him, at the top his knees are up, and coming down he
    // stretches a leg for the ground with his arms out. From high up his arms go round and his legs run, until just before he
    // lands. Climb: metres a second. Gap: how far below him the ground is.
    void Fly(FStance& S,double Climb,double Gap,bool bFlies,double Dt)
    {
        if(bFresh || Up.At>0. || (!bFlies && Aloft.At<.004)) High=0.; else High+=Dt;
        Up.To(bFlies?FMath::Clamp(Climb/3.6,-1.,1.):0.,bFlies?15.:12.,Dt); Aloft.To(bFlies?1.:0.,bFlies?13.:16.,Dt);
        const double A=Aloft.At; if(A<.004) return;
        const double Rise=FMath::Max(0.,Up.At)*A, Falls=FMath::Max(0.,-Up.At)*A, Top=(1.-FMath::Min(1.,Up.At*Up.At))*A, Long=A*FMath::SmoothStep(.55,.95,High)*FMath::SmoothStep(.5,1.,-Up.At)*FMath::SmoothStep(.10,.34,Gap/FMath::Max(1.,-Climb));
        const FVector3f X(1.f,0.f,0.f), Y(0.f,1.f,0.f);
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=S.Turn[Place(Bone)]; T=T*Q; };
        const double Runs=High*11.;
        By(B::ThighL,About(X,9.*Top-20.*Falls+34.*Long*FMath::Sin(Runs))); By(B::ShinL,About(X,-12.*Top+30.*Falls-26.*Long*(1.+FMath::Cos(Runs))));
        By(B::ThighR,About(X,24.*Top-11.*Rise+8.*Falls-34.*Long*FMath::Sin(Runs))); By(B::ShinR,About(X,-28.*Top+17.*Rise+8.*Falls-26.*Long*(1.-FMath::Cos(Runs))));
        By(B::Spine,About(X,3.*Rise-6.*Top-3.*Falls)); By(B::Chest,About(X,3.*Rise-3.*Top));
        for(int e=0;e<2;e++) {
            const double Sg=e?1.:-1., Round=Runs*.8+e*2.2;
            By(e?B::UarmR:B::UarmL,About(Y,Sg*(8.*Rise-6.*Top+17.*Falls+26.*Long*FMath::Sin(Round)))*About(X,10.*Rise+34.*Long*FMath::Cos(Round)));
        }
    }

    // His weight: he falls into a start, hangs back in a stop, and leans into a bend. Degrees, from his feet.
    void Weigh(double Speed,double Bend,bool bFeet,double Dt)
    {
        const double By=Dt>0. && !bFresh?FMath::Clamp((Speed-Last)/Dt,-30.,30.):0.; Last=Speed;
        Pull+=(By-Pull)*Slack(26.,Dt);
        Lean.To(bFeet?FMath::Clamp(Pull*(Pull>0.?.95:.72),-15.,15.):0.,12.,.62,Dt);
        Side.To(bFeet?FMath::Clamp(Bend,-14.,14.):0.,11.,.72,Dt);
        if(bFresh) { Lean=Side=FSway(); Pull=0.; }
    }

    // His legs on the ground. Body: from the space of the mesh to the world, centimetres. Big: how many times as big as the boy he is drawn;
    // to him the whole world is so much smaller, and so his feet stand still in it as well.
    template<class FPlace,class FFloor> void Stand(FBody& Bones,const FPlace& Body,double Phase,double Speed,bool bGoes,bool bGround,bool bOwn,bool bWater,double Climb,double Dt,const FFloor& Floor,double Big=1.)
    {
        namespace T=island::tred;
        const FFrame& Of=Frame(); T::V Rest[B::Bones]; for(int i=0;i<B::Bones;i++) Rest[i]={Of.Rest[i].X*.01,Of.Rest[i].Y*.01,Of.Rest[i].Z*.01};
        T::Body Legs; Legs.rest=Rest; Legs.bones=B::Bones; Legs.pelvis=B::Pelvis;
        Legs.leg[0]={B::ThighL,B::ShinL,B::FootL,B::ToeL}; Legs.leg[1]={B::ThighR,B::ShinR,B::FootR,B::ToeR};
        T::Q G[B::Bones]; T::V P[B::Bones];
        for(int i=0;i<Kinds;i++) { const int K=B::Keep[i].Bone; const auto& Q=Bones.G[K]; const auto& V=Bones.P[K]; G[K]={Q.X,Q.Y,Q.Z,Q.W}; P[K]={V.X*.01,V.Y*.01,V.Z*.01}; }
        T::On On;
        const auto Turn=Body.GetRotation(); const auto Where=Body.GetLocation();
        On.dt=Dt; On.turn={Turn.X,Turn.Y,Turn.Z,Turn.W}; On.at={Where.X*.01/Big,Where.Y*.01/Big,Where.Z*.01/Big};
        On.phase=Phase; On.speed=Speed/Big; On.goes=bGoes; On.ground=bGround; On.own=bOwn; On.plain=bGoing;
        // Where his feet are when he just stands.
        if(!Of.bHome && !Whose) {
            Of.bHome=true; static FStance Still; static FBody Stood; Read(EClip::Idle,0.,Still); for(int i=0;i<Kinds;i++) Joint(Still,i,Stood); FindHome(Of,Stood);
        }
        for(int e=0;e<2;e++) { On.home[e]=Of.Home[e]; On.toes[e]=Of.Toes[e]; } On.water=bWater; On.climb=Climb/Big;
        if(Big==1.) On.floor=Floor; else On.floor=[&Floor,Big](double Gx,double Gy,double Gz) { return Floor(Gx*Big,Gy*Big,Gz*Big)/Big; };
        Feet.Step(On,Legs,G,P);
        for(int i=0;i<Kinds;i++) { const int K=B::Keep[i].Bone; Bones.G[K]=FQuat4f(float(G[K].x),float(G[K].y),float(G[K].z),float(G[K].w)); Bones.P[K]=FVector3f(float(P[K].x*100.),float(P[K].y*100.),float(P[K].z*100.)); }
    }
    static void FindHome(const FFrame& Of,const FBody& Stood)
    {
        Of.bHome=true;
        for(int e=0;e<2;e++) { const int K=e?B::FootR:B::FootL; const FVector3f& V=Stood.P[K]; const FVector3f Toe=Stood.G[K].RotateVector(FVector3f(0.f,1.f,0.f)); Of.Home[e]={V.X*.01,V.Y*.01,0.}; Of.Toes[e]=FMath::Atan2(-Toe.X,Toe.Y); }
    }
    void Halve(FBody& Bones) const { for(const auto& H:B::Halves) { Bones.G[H.Bone]=Nlerp(Bones.G[H.From],Bones.G[H.To],.5f); Bones.P[H.Bone]=Bones.P[H.To]; } }
    void Forget() { bFresh=true; Feet.Forget(); Flow.Forget(); Up=Aloft=FEase(); }
};

// Whose feet these are: his own ones, that stand where they stand, or those of the movement (it hops, dances, kicks, swims).
bool OwnFeet(EClip X)
{
    switch(X) {
    case EClip::Idle: case EClip::Walk: case EClip::Run: case EClip::Sprint: case EClip::Land: case EClip::Wave: case EClip::Point: case EClip::Talk:
    case EClip::Pockets: case EClip::Wipe: case EClip::Skid: case EClip::Hips: case EClip::Arms: case EClip::Peer: case EClip::Shiver: case EClip::Drops: case EClip::Plane: case EClip::Guitar: case EClip::Clap: case EClip::Whistle:
    case EClip::Five: case EClip::Hug: case EClip::Duet: case EClip::Selfie: case EClip::Toss: case EClip::Catch: case EClip::Shove: case EClip::Carry: case EClip::Thumb: case EClip::Come: case EClip::Laugh: case EClip::Peep: case EClip::Tag: return true;
    default: return false;
    }
}
}
