// How his movements are put together, bone by bone: the clips of IslandPoses.inl, the way from one into the other, and what comes on
// top of them when he goes on his own two feet. IslandAlive.cpp plays it in the game; Tests/Gang.cpp plays exactly the same without
// an engine, at sixty pictures a second, and counts how far a foot slides and where a bone jumps.
// Standing, walking, running, sprinting, setting off, stopping and leaping are real people, recorded (IslandOpname.inl).
// Included after IslandHero.inl, IslandPoses.inl and IslandTred.h.
#pragma once
#include "IslandOpname.inl"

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

// Several recorded pictures at once, each for a part: his back, arms and legs. His face and his fingers are not in it.
namespace O=IslandOpname;
struct FReal
{
    FQuat4f Sum[O::Bones]; FVector3f Hip=FVector3f::ZeroVector; float All=0.f;
    static FQuat4f Q(int Row,int i) { const int16* P=O::Turns[Row]+i*4; constexpr float K=1.f/32767.f; return FQuat4f(P[0]*K,P[1]*K,P[2]*K,P[3]*K); }
    // Row: between two pictures. bMirror: his left does what the right of the actor did.
    void Add(double Row,float W,bool bMirror=false)
    {
        if(W<=1.e-4f) return;
        const int R=FMath::Clamp(int(Row),0,O::Rows-2); const float Part=float(Row-R);
        for(int i=0;i<O::Bones;i++) {
            const int From=bMirror && i>4?(i<13?i+8:i-8):i;
            FQuat4f T=Nlerp(Q(R,From),Q(R+1,From),Part); if(bMirror) T=FQuat4f(T.X,-T.Y,-T.Z,T.W);
            const float S=All>0.f && (T|Sum[i])<0.f?-W:W;
            if(All>0.f) Sum[i]=FQuat4f(Sum[i].X+T.X*S,Sum[i].Y+T.Y*S,Sum[i].Z+T.Z*S,Sum[i].W+T.W*S); else Sum[i]=FQuat4f(T.X*S,T.Y*S,T.Z*S,T.W*S);
        }
        const int16 *A=O::Hips[R], *C=O::Hips[R+1];
        FVector3f H=FMath::Lerp(FVector3f(A[0],A[1],A[2]),FVector3f(C[0],C[1],C[2]),Part)*.01f; if(bMirror) H.X=-H.X;
        Hip+=H*W; All+=W;
    }
    // Over what is there: W=1 is only this. Trunk, Arms, Head: how much less for those (in the air his arms and his eyes are his own).
    // Side: only his left arm (0) or his right (1).
    void On(FStance& S,float W0=1.f,float Trunk=1.f,float Arms=1.f,float Head=1.f,int Side=-1) const
    {
        if(All<=0.f || W0<=0.f) return;
        for(int i=0;i<O::Bones;i++) { const float W=W0*(i==3 || i==4?Head:i>4 && (i-5)%8<4?(Side<0 || Side==(i>12)?Arms:0.f):Trunk); if(W<=0.f) continue; FQuat4f T=Sum[i]; T.Normalize(); FQuat4f& To=S.Turn[Place(O::Bone[i])]; To=W>=1.f?T:Nlerp(To,T,W); }
        FVector3f& To=S.Shift[0]; To=FMath::Lerp(To,Hip*(1.f/All),FMath::Min(W0*Trunk,1.f));
    }
};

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
    FEase Pace, Push;                                    // how fast his body thinks he goes: it is a moment behind his feet; and how hard he sets off or stops
    bool bTogether=false; FEase Calm;                    // hand in hand, or with somebody on his back: his shoulders keep still for the other one, his feet go as always
    double Peak=0., Rested=9., Run=0.; bool bOther=false;                 // how fast he went just now; since when he stands still again; how fast he leapt, and off which foot
    FSway Lean, Side; double Last=0., Pull=0.;           // degrees forward and to the side, from his feet
    double Clock=0., Felt=0., Last0=0.;
    FEase Up, Aloft; double High=0.;                     // off the ground: going up or coming down, and for how long
    island::tred::Flow Flow;
    island::tred::Walker Feet;

    // Clip, Frame: what is wanted. Speed: over the ground, metres a second, or below zero when his feet have nothing to do with it.
    // Phase: of his stride. Fade: in how many seconds the new movement should be there.
    void Play(EClip Which,double Frame,double Speed,double Phase,double Dt,double Fade,FStance& Out)
    {
        const bool bKin=Kin(Which) && Speed>=0.;
        const bool bCut=!bFresh && (bKin?!(Kin(Now) && bGoing):Which!=Now || bGoing);
        if(bFresh) { Pace.At=Felt=FMath::Max(0.,Speed); Pace.Speed=0.; Push=Calm=FEase(); Calm.At=bTogether?1.:0.; Peak=0.; Rested=9.; Flow.Forget(); }
        Calm.To(bTogether?1.:0.,bTogether?16.:3.5,Dt);    // and only after his hands are free do they start to swing again
        if(Dt>0.) { Push.To(bKin?FMath::Clamp((Speed-Felt)/Dt,-24.,24.):0.,20.,Dt); Felt=FMath::Max(0.,Speed); }
        Pace.To(FMath::Max(0.,Speed),bKin?(Speed>Pace.At?15.:16.):13.,Dt);
        Peak=FMath::Max(Peak-Dt*7.,Speed); Rested+=Dt; if(bKin && Speed<.3 && Peak>2.4) { Rested=0.; Peak=0.; }
        Clock+=Dt;
        if(!bCut && !bKin) { const double On=Frame-At; if(Dt>0. && On>=0.) Rate=FMath::Min(On/Dt,90.); }
        // Out of the water he finds his feet and comes upright: that takes a moment.
        if(bCut && !Wet(Which) && Wet(Now)) Fade=FMath::Max(Fade,.38);
        if(bCut) { Quick=FMath::Clamp(4.4/FMath::Max(.02,Fade),8.,24.); Rate=30.; }
        if(bKin) Last0=Phase;
        At=Frame; Now=Which; bGoing=bKin;
        const double Beat=Speed>.05?Speed/island::tred::Stride(Speed):0.;
        const auto Pose=[&](double Later,FStance& To) {
            if(bKin) Steps(Phase+Beat*Later,Later,To);
            else {
                Read(Which,Frame+Rate*Later,To);
                // Stopping short his legs brace and his arms run out low beside him; they do not fly out. Coming down from a jump only a little.
                if(Which==EClip::Skid || Which==EClip::Land) { const auto& Rests=O::Films[O::Rest]; FReal Low; Low.Add(Rests.First+FMath::Clamp((Frame/30.+Later)*Rests.Fps,0.,double(Rests.Frames-1)),1.f); Low.On(To,Which==EClip::Land?.6f:1.f,0.f,1.f,0.f); }
            }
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

    // How much of each recorded stride he is at a speed, setting off (Force above nothing) or stopping.
    static void Parts(double V,double Force,float (&W)[O::Strides])
    {
        const auto S=[](double A,double Z,double X) { return float(FMath::SmoothStep(A,Z,X)); };
        const float Jogs=S(1.2,2.3,V), Runs=S(2.9,4.6,V), Fast=S(5.3,7.2,V), Offs=.85f*S(2.5,9.,Force)*(1.f-.5f*Fast), Halts=.9f*S(4.,14.,-Force)*S(.6,2.4,V), Rest=(1.f-Offs)*(1.f-Halts);
        W[O::Walk]=(1.f-Jogs)*Rest; W[O::Jog]=Jogs*(1.f-Runs)*Rest; W[O::Run]=Runs*(1.f-Fast)*Rest; W[O::Sprint]=Fast*Rest; W[O::Off]=Offs*(1.f-Halts); W[O::Halt]=Halts;
    }
    static void Blend(double V,double Force,island::tred::Tread& To)
    {
        float W[O::Strides]; Parts(V,Force,W); constexpr int N=sizeof(island::tred::Tread)/sizeof(float); float* T=reinterpret_cast<float*>(&To);
        for(int k=0;k<N;k++) T[k]=0.f;
        for(int i=0;i<O::Strides;i++) if(W[i]>1.e-4f) { const float* F=reinterpret_cast<const float*>(&O::Feet[i]); for(int k=0;k<N;k++) T[k]+=F[k]*W[i]; }
    }

    // Standing, walking, running, sprinting: a mixture, at one moment of the stride.
    void Steps(double Phase,double Later,FStance& To) const
    {
        const double V=FMath::Max(0.,Pace.At+Pace.Speed*Later), Part=FMath::Frac(Phase);
        static FStance Second;
        const float Goes=float(FMath::SmoothStep(.05,.9,V));
        const auto Step=[&](EClip X,FStance& Into) { Read(X,Part*Film(X).Frames,Into); };
        if(V<2.7) { Step(EClip::Walk,To); if(V>1.3) { Step(EClip::Run,Second); Mix(To,Second,float(FMath::SmoothStep(1.3,2.7,V))); } }
        else { Step(EClip::Run,To); if(V>4.2) { Step(EClip::Sprint,Second); Mix(To,Second,float(FMath::SmoothStep(4.2,7.0,V))); } }
        if(Goes<1.f) { Read(EClip::Idle,(Clock+Later)*30.,Second); Mix(To,Second,1.f-Goes); }
        // And over that the recordings: everything but his face and his fingers.
        FReal Real; float W[O::Strides]; Parts(V,Push.At,W);
        for(int i=0;i<O::Strides;i++) Real.Add(i*(O::Beat+1)+Part*O::Beat,W[i]*Goes);
        if(Goes<1.f) {
            const auto& Stands=O::Films[O::Stand]; const auto& Rests=O::Films[O::Rest]; const double T=Rested+Later, Long=Rests.Frames/double(Rests.Fps);
            const float Still=float(FMath::SmoothStep(Long-.55,Long,T));
            Real.Add(Stands.First+FMath::Fmod((Clock+Later)*Stands.Fps,double(Stands.Frames)),(1.f-Goes)*Still);
            Real.Add(Rests.First+FMath::Clamp(T*Rests.Fps,0.,double(Rests.Frames-1)),(1.f-Goes)*(1.f-Still));
        }
        Real.On(To,float(1.-FMath::Clamp(Calm.At,0.,1.)));
    }

    // In the air he does not hang still: off he goes with one leg long behind him, at the top his knees are up, and coming down he
    // stretches a leg for the ground with his arms out. From high up his arms go round and his legs run, until just before he
    // lands. Climb: metres a second. Gap: how far below him the ground is.
    void Fly(FStance& S,double Climb,double Gap,bool bFlies,double Dt)
    {
        if(bFresh || Up.At>0. || (!bFlies && Aloft.At<.004)) High=0.; else High+=Dt;
        Up.To(bFlies?FMath::Clamp(Climb/3.6,-1.,1.):0.,bFlies?15.:12.,Dt); Aloft.To(bFlies?1.:0.,bFlies?13.:16.,Dt);
        if(!bFlies && Aloft.At<.02) { Run=Pace.At; bOther=FMath::Frac(Last0)>=.5; }
        const double A0=Aloft.At; if(A0<.004) return;
        // The leap of somebody real, by how fast he goes up or comes down: off one foot, and down on the other.
        const double High0=FMath::SmoothStep(.55,.95,High)*FMath::SmoothStep(.5,1.,-Up.At), Real=(.45+.55*FMath::SmoothStep(.8,3.,Run))*(1.-High0);
        { const auto& F=O::Films[O::Leap]; FReal Leap; Leap.Add(F.First+FMath::Clamp(Up.At>0.?23.-13.*Up.At:23.-11.*Up.At,0.,double(F.Frames-1)),1.f,bOther); Leap.On(S,float(A0*Real),1.f,.22f,.25f);
          // Running he leaps with the arms of a runner, off his left foot and down on his right: one ahead, one behind, and while he hangs there they go on to the other side.
          FReal Arm; Arm.Add(O::Run*(O::Beat+1)+(.44-.11*Up.At)*O::Beat,1.f,bOther); Arm.On(S,float(A0*(1.-High0)*.72*FMath::SmoothStep(1.5,4.,Run)),0.f,1.f,0.f);
          // From where he stands both arms swing ahead and up, bent, and come down with him.
          for(int e=0;e<2;e++) { FReal Both; Both.Add(O::Run*(O::Beat+1)+(.38-.08*Up.At)*O::Beat,1.f,e==1); Both.On(S,float(A0*(1.-High0)*.8*(1.-FMath::SmoothStep(1.5,4.,Run))),0.f,1.f,0.f,e); } }
        const double A=A0*(1.-.75*Real), Swing=A0*(1.-.35*Real);
        const double Rise=FMath::Max(0.,Up.At)*A, Falls=FMath::Max(0.,-Up.At)*A, Top=(1.-FMath::Min(1.,Up.At*Up.At))*A, Long=A*FMath::SmoothStep(.55,.95,High)*FMath::SmoothStep(.5,1.,-Up.At)*FMath::SmoothStep(.10,.34,Gap/FMath::Max(1.,-Climb));
        const FVector3f X(1.f,0.f,0.f), Y(0.f,1.f,0.f);
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=S.Turn[Place(Bone)]; T=T*Q; };
        const double Runs=High*11.;
        By(B::ThighL,About(X,9.*Top-20.*Falls+34.*Long*FMath::Sin(Runs))); By(B::ShinL,About(X,-12.*Top+30.*Falls-26.*Long*(1.+FMath::Cos(Runs))));
        By(B::ThighR,About(X,24.*Top-11.*Rise+8.*Falls-34.*Long*FMath::Sin(Runs))); By(B::ShinR,About(X,-28.*Top+17.*Rise+8.*Falls-26.*Long*(1.-FMath::Cos(Runs))));
        By(B::Spine,About(X,3.*Rise-6.*Top-3.*Falls)); By(B::Chest,About(X,3.*Rise-3.*Top));
        for(int e=0;e<2;e++) {
            const double Sg=e?1.:-1., Round=Runs*.8+e*2.2;
            const double M=Swing/FMath::Max(A,.001);
            By(e?B::UarmR:B::UarmL,About(Y,Sg*M*(8.*Rise-6.*Top+17.*Falls+26.*Long*FMath::Sin(Round)))*About(X,M*(10.*Rise+34.*Long*FMath::Cos(Round))));
        }
    }

    // His weight: he falls into a start, hangs back in a stop, and leans into a bend. Degrees, from his feet.
    void Weigh(double Speed,double Bend,bool bFeet,double Dt)
    {
        const double By=Dt>0. && !bFresh?FMath::Clamp((Speed-Last)/Dt,-30.,30.):0.; Last=Speed;
        Pull+=(By-Pull)*Slack(26.,Dt);
        Lean.To(bFeet?FMath::Clamp(Pull*(Pull>0.?.45:.40),-7.,7.):0.,12.,.62,Dt);                // the recordings lean by themselves; this is what comes on top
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
        T::Tread Way; Blend(Speed/Big,Push.At,Way); On.tread=&Way;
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
