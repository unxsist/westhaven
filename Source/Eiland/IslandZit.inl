// How he sits in what he drives: his hands on the wheel, the bars or the stick as it really is in that model, his feet on the pegs, and
// his body that gives way to what the ride does. Included after IslandGang.inl; IslandAlive.cpp plays it, Tests/Zit.cpp counts it.
// The places were measured in the models themselves (rit/wiel.py of round six), metres in the frame of the ride: ahead, right, up.
#pragma once
#include "IslandLock.h"

namespace alive
{
enum class EGrasp : uint8 { Wheel, Bars, Stick, Levers };
struct FGrasp
{
    const char* Id; EGrasp Kind;
    float X,Y,Z;                          // the middle of the wheel, between the grips of the bars or the two levers, or the top of the stick
    float R,Tilt;                         // the radius, or half the distance between the grips; how far it leans back from upright; of bars that turn: of their steering head
    float Fx=0.f,Fy=0.f,Fz=0.f;           // the ball of his left foot: ahead, half the distance between his feet, up; nothing = as the movement has them
    float Out=0.f;                        // his knees apart, over what he sits astride of
};
#include "IslandGrips.inl"
#include "IslandGuests.h"
const FGrasp* GraspOf(const char* Id,const char* Body);
// The rides of round six stand at the end of the table, from the Motor on: nearly all of them are open, so one sees where he sits. And so are all with bars.
bool Open(const FGrasp& H) { static const FGrasp* From=GraspOf("Motor",nullptr); return H.Kind==EGrasp::Bars || (From && &H>=From); }
const FGrasp* GraspOf(const char* Id,const char* Body)
{
    for(const char* Name:{Id,Body}) if(Name) for(const FGrasp& H:Grasps) if(!std::strcmp(H.Id,Name)) return &H;
    return nullptr;
}

// What he holds goes round with a piece of the model: of the rides of round six the axis stands in the table of their pieces (IslandWagensParts.inl).
struct FPost { const char *Id,*Name,*Goes; double X,Y,Z,Bx,By,Bz,Amount,Rate,Phase; bool Paddle() const { return *Goes=='S' && Goes[1]=='w'; } };                // a place on the axis and its way (ahead, right, up); how many times the angle of the front wheels it turns
static constexpr FPost Posts[]={
#define WAGEN_PART(Ride,Piece,How,Ax,Ay,Az,Bx,By,Bz,Amount,Rate,Phase,On,Coat,Clear) {Ride,Piece,#How,Ax,Ay,Az,Bx,By,Bz,Amount,Rate,Phase},
#include "IslandWagensParts.inl"
};
constexpr double PostSteer=28.65;                                                          // degrees of the front wheels with the steering all the way over (.5 in IslandWagensShow.cpp)
// The paddle of the kayak does not turn with the steering but goes to and fro by itself: as far as MovedBy (IslandWagens.cpp) has it at this moment, degrees.
double Paddles(const FPost& P,double Time,double Speed) { return FMath::RadiansToDegrees(P.Amount*FMath::Sin(Time*P.Rate+P.Phase)*(.18+.82*FMath::Min(1.,FMath::Abs(Speed)/9.))); }
const FPost* PostOf(const FGrasp& H)
{
    constexpr int Many=int(sizeof(Grasps)/sizeof(Grasps[0]));
    struct FList { const FPost* Of[Many]={}; };
    static const FList Known=[] {
        FList L;
        for(int i=0;i<Many;i++) {
            double Near=.62;
            for(const FPost& P:Posts) if((!std::strcmp(P.Goes,"Steer") || !std::strcmp(P.Name,"Peddel")) && !std::strcmp(P.Id,Grasps[i].Id)) {
                bool bHeld=false; for(const char* Name:{"Stuur","Stang","Vork","Knuppel","Oren","Helm","Peddel"}) bHeld|=!std::strcmp(P.Name,Name);
                const double Dx=P.X-Grasps[i].X,Dy=P.Y-Grasps[i].Y,Dz=P.Z-Grasps[i].Z,Off=FMath::Sqrt(Dx*Dx+Dy*Dy+Dz*Dz);
                if(bHeld && Off<Near) { Near=Off; L.Of[i]=&P; }
            }
        }
        return L;
    }();
    const int At=int(&H-Grasps); return At>=0 && At<Many?Known.Of[At]:nullptr;
}

// What has pedals: the axle (ahead, right, up), how long the cranks are, how far round they stand, half the distance between the feet, and how often they go
// round with the road (IslandWagensParts.inl). Place: 0 = whoever steers, 1 = the second.
struct FPedals { const char* Id; int Place; double X,Y,Z,Arm,Phase,Half,Geared; };
static constexpr FPedals Pedals[]={{"Bakfiets",0,-.36,0.,.27,.115,0.,.14,1.5},{"Tandem",0,.36,0.,.30,.12,0.,.134,1.5},{"Tandem",1,-.44,0.,.30,.12,.6,.134,1.5},{"Zwaan",0,.36,-.31,.28,.12,3.1416,.105,1.1},{"Zwaan",1,.36,.31,.28,.12,3.1416,.105,1.1}};
const FPedals* PedalsOf(const char* Id,int Place) { if(Id) for(const FPedals& P:Pedals) if(P.Place==Place && !std::strcmp(P.Id,Id)) return &P; return nullptr; }

// The place of his seat in the ride: ahead, right, up in metres and how far he leans back in degrees (the table in IslandCast.cpp).
struct FSaddle { double X=0.,Y=0.,Z=0.,Back=0.; bool bUp=false; double Big=1.; };      // bUp: he stands there, and it is under his feet. Big: he is so many times as big as the boy, and to him the ride is so much smaller

// The hips and the legs of another movement under him: who goes along has the legs of whoever drives, and his own hands in his lap.
void Legs(FStance& St,const FStance& From)
{
    for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; K==B::Pelvis || (K>=B::ThighL && K<=B::ToeL) || (K>=B::ThighR && K<=B::ToeR)) { St.Turn[i]=From.Turn[i]; if(B::Keep[i].Moves>=0) St.Shift[B::Keep[i].Moves]=From.Shift[B::Keep[i].Moves]; }
}

struct FSeated
{
    const FGrasp* Known=nullptr; double Slips[2]={0.,0.},Given=1.; double Bend=0.,Slide=0.,Hinge=0.;       // how far he bends over, moves up and leans from his hips to reach it: worked out once for a ride
    FEase Turn; FSway Fore,Side,Up,Nod,Tip;                    // his body on the seat: ahead, to the side, up and down; and his head after it
    double Went=0.;                                            // how far what he holds is turned, degrees (for the test)
    double Far=0.;                                             // how far his hands are from where they should be, centimetres (for the test)
    double Rocks=0.;                                           // 0 to 1: he is too small for the lowest pedal, and rocks his hips from side to side to get there
    double Rolled=0.,Loses=0.;                                 // how many metres the ride has rolled (IslandWagensShow.cpp), for his feet on the pedals; and how far those are off them at most
    // Where the pedal under that foot is, and how his foot stands on it: his heel is up at the back and down in front.
    void Pedal(const FPedals& P,const FSaddle& S,int e,FVector3f& Ball,double& Toes) const
    {
        const double A=P.Geared*Rolled,X0=(e?1.:-1.)*P.Arm*FMath::Cos(P.Phase),Z0=(e?1.:-1.)*P.Arm*FMath::Sin(P.Phase),Dx=X0*FMath::Cos(A)+Z0*FMath::Sin(A),Dz=Z0*FMath::Cos(A)-X0*FMath::Sin(A);
        Ball=Into(S,P.X+Dx,P.Y+(e?P.Half:-P.Half),P.Z+Dz+.012); Toes=9.-14.*Dx/P.Arm+(Dz<0.?-(14.+26.*Rocks)*Dz/P.Arm:0.);
    }

    // From the ride (metres) into the space of the mesh (centimetres: his left, ahead, up).
    static FVector3f Into(const FSaddle& S,double X,double Y,double Z)
    {
        const double A=FMath::DegreesToRadians(S.Back),Cm=100./S.Big,Dx=(X-S.X)*Cm,Dy=(Y-S.Y)*Cm,Dz=(Z-S.Z)*Cm;
        return FVector3f(float(-Dy),float(Dx*FMath::Cos(A)+Dz*FMath::Sin(A)),float(-Dx*FMath::Sin(A)+Dz*FMath::Cos(A))+(S.bUp?0.f:IslandHero::SeatHeight));
    }
    static FVector3f Along(const FSaddle& S,double X,double Y,double Z) { return Into(S,S.X+X*.01*S.Big,S.Y+Y*.01*S.Big,S.Z+Z*.01*S.Big)-FVector3f(0.f,0.f,S.bUp?0.f:IslandHero::SeatHeight); }

    struct FGrip { FVector3f At,Thumb,Him; };                  // where he holds it, which way his thumb points, and which way is towards him
    // His hand closed round it. In the hand itself, as it is made: which way his fingers go, what his palm looks at, and where a bar lies in his fist.
    static FVector3f Fingers(int e) { return FVector3f(e?-.7071f:.7071f,0.f,-.7071f); }
    static FVector3f Palm(int e) { return FVector3f(e?.7071f:-.7071f,0.f,-.7071f); }
    static FVector3f Inside(int e) { return Fingers(e)*5.2f+Palm(e)*1.9f+FVector3f(0.f,.4f,0.f); }
    static constexpr double Slant=14.;                         // degrees: a bar lies aslant through a fist, from the root of his first finger to the heel of his hand
    static FVector3f Through(int e,double Degrees) { const float A=float(FMath::DegreesToRadians(Degrees)); return FVector3f(0.f,FMath::Cos(A),0.f)+Fingers(e)*FMath::Sin(A); }
    struct FFist { FQuat4f Hand; FVector3f Wrist; };
    // From: about where his elbow is. His fist goes round the bar, and the bar aslant in his fist, until his wrist is as straight as it can be.
    // bRim: of a wheel, his palm a little on top of it. Fixed: always as aslant as that, for what he carries.
    static FFist Fist(int e,const FGrip& On,const FVector3f& From,bool bRim=false,const double* Fixed=nullptr)
    {
        const float Sg=e?-1.f:1.f; FVector3f T=On.Thumb,N=On.Him,Arm=From-On.At; T.Normalize(); N=N-T*(N|T); N.Normalize(); Arm.Normalize();
        const double Along=FMath::Clamp(double(-(Arm|T)),-1.,1.), Level=FMath::RadiansToDegrees(FMath::Atan2(Along,FMath::Sqrt(FMath::Max(0.,1.-Along*Along))));      // as aslant as that his wrist would be straight
        const double Tilts=Fixed?*Fixed:Slant+27.*(1.-2./(1.+FMath::Exp((Level-Slant)/14.6)));
        if(bRim) { const double A=FMath::DegreesToRadians(12.+15.*double(N.Z)); N=N*float(FMath::Cos(A))-(T^N)*(Sg*float(FMath::Sin(A))); }
        N=N*(bRim?1.f:.45f)+(Arm-T*(Arm|T))*.8f; if(!N.Normalize()) N=On.Him;
        const FQuat4f Hand=Aim(Through(e,Tilts),Through(e,Tilts-90.),T,N);
        return {Hand,On.At-Hand.RotateVector(Inside(e))};
    }
    // The other way round: where a bar is that this fist holds like that, and which way its top is.
    static void Held(const FBody& Bones,int e,FVector3f& At,FVector3f& Up,double Tilts=Slant) { const int H=e?B::HandR:B::HandL; Up=Bones.G[H].RotateVector(Through(e,Tilts)); At=Bones.P[H]+Bones.G[H].RotateVector(Inside(e)); }
    // Hands that hold something: the fingers of the movement at the wheel, and the thumb over it.
    static void Shuts(FStance& St,int e,const FStance* Like=nullptr)
    {
        if(Like) for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; e?K>B::HandR && K<=B::Pi2R:K>B::HandL && K<=B::Pi2L) St.Turn[i]=Like->Turn[i];
        const float Sg=e?-1.f:1.f; const FVector3f Y(0.f,1.f,0.f); auto &T1=St.Turn[Place(e?B::Th1R:B::Th1L)],&T2=St.Turn[Place(e?B::Th2R:B::Th2L)]; T1=About(Y,Sg*38.f)*T1; T2=About(Y,Sg*22.f)*T2;
    }
    // A stick is for one hand: the one it stands on the side of, or his right one. And a wheel that stands beside him and not ahead of him (the
    // swan, for two) he holds with the hand on that side, by the piece of the rim that is nearest to him. The other lies on his knee. -1: both.
    static int One(const FGrasp& H,const FSaddle& S)
    {
        if(H.Kind==EGrasp::Stick) return H.Y<S.Y-.10?0:1;
        return H.Kind==EGrasp::Wheel && FMath::Abs(double(H.Y)-S.Y)>.16?H.Y>S.Y?1:0:-1;
    }
    // Turned: degrees, + = to the right.
    static FGrip Real(const FGrasp& H,const FSaddle& S,int e,double Turned)
    {
        const double Sg=e?-1.:1.,T=FMath::DegreesToRadians(double(H.Tilt));
        const FVector3f L=Along(S,0.,-1.,0.);
        // About the head of the frame (IslandPerks.inl, the fork), or about the axis of that piece of the model.
        const FPost* P=H.Kind==EGrasp::Wheel?nullptr:PostOf(H); const double A0=FMath::DegreesToRadians(Turned),C0=FMath::Cos(A0),N0=FMath::Sin(A0);
        const double Ox=P?P->X:.42,Oy=P?P->Y:0.,Oz=P?P->Z:.95,Kx=P?P->Bx:-FMath::Sin(T),Ky=P?P->By:0.,Kz=P?P->Bz:FMath::Cos(T);
        const auto Round=[&](double& X,double& Y,double& Z) { const double D=(Kx*X+Ky*Y+Kz*Z)*(1.-C0),Cx=Ky*Z-Kz*Y,Cy=Kz*X-Kx*Z,Cz=Kx*Y-Ky*X; X=X*C0+Cx*N0+Kx*D; Y=Y*C0+Cy*N0+Ky*D; Z=Z*C0+Cz*N0+Kz*D; };
        const auto Goes=[&](double X,double Y,double Z) { Round(X,Y,Z); return Along(S,X,Y,Z); };
        const auto Lies=[&](double X,double Y,double Z) { X-=Ox; Y-=Oy; Z-=Oz; Round(X,Y,Z); return Into(S,X+Ox,Y+Oy,Z+Oz); };
        if(H.Kind==EGrasp::Bars) return {Lies(H.X,H.Y-Sg*H.R,H.Z),Goes(0.,Sg,0.),Along(S,-.94,0.,.34)};
        if(P && H.Kind!=EGrasp::Wheel) return {Lies(H.X,H.Y-(H.Kind==EGrasp::Levers?Sg*H.R:0.),H.Z),Goes(FMath::Sin(T),0.,FMath::Cos(T)),Along(S,-FMath::Cos(T),0.,FMath::Sin(T))};
        const FVector3f Top=Along(S,FMath::Sin(T),0.,FMath::Cos(T)), Him=Along(S,-FMath::Cos(T),0.,FMath::Sin(T)), Mid=Into(S,H.X,H.Y,H.Z);
        if(H.Kind==EGrasp::Stick) return {Mid,Top,Him};
        if(H.Kind==EGrasp::Levers) return {Mid+L*float(Sg*H.R*100./S.Big),Top,Him};
        if(One(H,S)==e) {      // like a bar that lies: his palm on it, his thumb to the middle of him
            const double Goes2=30.*(1.-2./(1.+FMath::Exp(Turned/15.))),A=FMath::DegreesToRadians(180.+Goes2),Sa=FMath::Sin(A),Ca=FMath::Cos(A);
            return {Mid-(L*float(Sa)-Top*float(Ca))*(H.R*100.f/float(S.Big)),(L*float(Ca)+Top*float(Sa))*float(Sg),Along(S,-.94,0.,.34)};
        }
        // The flatter the wheel, the nearer to him he takes it, a little. And his hands do not go all the way round with it: the one that comes
        // towards him would have to break its wrist, so there the rim slips through his fist, on a flat wheel sooner than on one that stands.
        const double Goes1=-Sg*Turned,Most=Goes1>0.?FMath::Max(10.,44.-.5*H.Tilt):90.-.9*FMath::Min(double(H.Tilt),75.),Gone=Most*(1.-2./(1.+FMath::Exp(2.*Goes1/Most)));
        const double A=Sg*FMath::DegreesToRadians((S.bUp?52.:70.+.2*H.Tilt)+Gone),Sa=FMath::Sin(A),Ca=FMath::Cos(A);
        return {Mid+(L*float(Sa)+Top*float(Ca))*(H.R*100.f/float(S.Big)),(L*float(Ca)-Top*float(Sa))*float(-Sg),Him};
    }
    static FQuat4f Aim(const FVector3f& T0,const FVector3f& N0,const FVector3f& T1,const FVector3f& N1)
    {
        const FQuat4f A=FQuat4f::FindBetweenVectors(T0,T1); const FVector3f M=A.RotateVector(N0),Across=T1^M;
        const float Angle=FMath::Atan2(N1|Across,N1|M);
        return FQuat4f(T1,Angle)*A;
    }
    // The side his elbows are on: they hang down and out; over wide bars more out.
    static FVector3f OutWay(const FGrasp& H,int e) { const float Sg=e?-1.f:1.f; return H.Kind==EGrasp::Bars?FVector3f(Sg*.75f,-.6f,.30f):FVector3f(Sg*.55f,-.25f,-.8f); }
    // Where his elbow comes with his fist there, about.
    static FVector3f Elbow(const FBody& B0,int e,const FVector3f& At,const FVector3f& Way)
    {
        constexpr float L1=18.f,L2=21.f; const FVector3f A=B0.P[e?B::UarmR:B::UarmL]; FVector3f D=At-A; const float L=FMath::Clamp(D.Size(),6.f,(L1+L2)*.97f); D.Normalize();
        const float X=(L1*L1-L2*L2+L*L)/(2.f*L); const FVector3f Out=Way-D*(Way|D);
        return A+D*X+Out*(FMath::Sqrt(FMath::Max(0.f,L1*L1-X*X))/FMath::Max(Out.Size(),.55f));
    }
    static void Keep(FStance& St,const FBody& B0,int Bone,const FQuat4f& G) { const int i=Place(Bone); St.Turn[i]=B0.G[B::Keep[i].Parent].Inverse()*G; St.Turn[i].Normalize(); }
    static void All(const FStance& St,FBody& Out) { for(int i=0;i<Kinds;i++) Joint(St,i,Out); }

    // Two bones that reach for a place; the joint between them stays on the side it is on, or goes the way of Pole.
    static float Reach(FStance& St,FBody& Bones,int A,int M,int E,const FVector3f& Goal,const FVector3f& Pole)
    {
        const FVector3f P0=Bones.P[A],P1=Bones.P[M],P2=Bones.P[E]; const float L1=(P1-P0).Size(),L2=(P2-P1).Size();
        FVector3f D=Goal-P0; const float Wants=D.Size(),L=FMath::Clamp(Wants,FMath::Abs(L1-L2)+2.f,(L1+L2)*.992f); D=D*(1.f/FMath::Max(Wants,.001f));
        const float X=(L1*L1-L2*L2+L*L)/(2.f*L),H=FMath::Sqrt(FMath::Max(0.f,L1*L1-X*X));
        FVector3f Out=Pole-D*(Pole|D); if(!Out.Normalize()) Out=FVector3f(0.f,0.f,-1.f);
        const FVector3f J=P0+D*X+Out*H,T=P0+D*L;
        const FQuat4f G1=FQuat4f::FindBetweenVectors(P1-P0,J-P0)*Bones.G[A]; Keep(St,Bones,A,G1); Bones.G[A]=G1;
        const FQuat4f G2=FQuat4f::FindBetweenVectors(P2-P1,T-J)*Bones.G[M]; Keep(St,Bones,M,G2); Bones.G[M]=G2;
        Bones.P[M]=J; Bones.P[E]=T;
        return (T-Goal).Size();
    }

    static constexpr double Lap=32., Soft=.915, Hard=.975;      // how far his arms stretch
    static constexpr double Stoop=42., Shrug=30.;               // how far he bends from his hips at most, and how far his shoulders come along with his arms
    // His shoulder goes along with an arm that reaches far ahead: what a child does on a motorbike that is too big for it. How far that arm is
    // stretched with it (1 is all the way); Q is what his collar bone turns.
    static double Shoulder(const FBody& Bones,int e,const FVector3f& Goal,FQuat4f& Q)
    {
        const int C=e?B::ClavR:B::ClavL,A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL;
        const double Arm=double((Bones.P[M]-Bones.P[A]).Size()+(Bones.P[E]-Bones.P[M]).Size()),Far1=double((Goal-Bones.P[A]).Size())/Arm;
        Q=FQuat4f(0.f,0.f,0.f,1.f); if(Far1<=.88) return Far1;
        const FVector3f Root=Bones.P[C],Out=Bones.P[A]-Root,To=Goal-Root; FVector3f Axis=Out^To; const float Across=Axis.Size(); if(!Axis.Normalize()) return Far1;
        // Never past the line to the grip, and it starts softly while the arm has some way to go yet.
        const double Most=FMath::Min(Shrug,.8*FMath::RadiansToDegrees(double(FMath::Atan2(Across,Out|To))));
        Q=About(Axis,Most*(1.-FMath::Exp(-(Far1-.88)/.12))); return double((To-Q.RotateVector(Out)).Size())/Arm;
    }
    // Hips: in an open ride (all of round six) he stays on his seat and bends from his hips; in the others he moves up on it.
    static void Lean(FStance& St,double Q,double& Over,double& On,double& Hips,bool bUp=false,double Knees=0.,double Ahead=Lap,bool bHips=false)
    {
        const double First=FMath::Min(1.,Q*3.),Then=FMath::Clamp(Q*3.-1.,0.,1.),Last=FMath::Clamp(Q*3.-2.,0.,1.);
        Over=14.*First+13.*Last; Hips=bHips?Stoop*Then:0.; On=bUp?-Knees*Then:bHips?Ahead*Last:Ahead*Then;              // standing at a low wheel: down through his knees
        FromHips(St,Hips); Bow(St,Over,On);
    }
    static void FromHips(FStance& St,double Hips)
    {
        if(Hips<=0.) return;
        const FVector3f X(1.f,0.f,0.f); auto& P=St.Turn[Place(B::Pelvis)]; P=P*About(X,-Hips);
        for(int Leg:{int(B::ThighL),int(B::ThighR)}) { auto& T=St.Turn[Place(Leg)]; T=About(X,Hips)*T; }
        auto& N=St.Turn[Place(B::Neck)]; N=N*About(X,Hips*.42); auto& H=St.Turn[Place(B::Head)]; H=H*About(X,Hips*.50);
    }
    static void Bow(FStance& St,double Over,double On)
    {
        const FVector3f X(1.f,0.f,0.f); const auto By=[&](int Bone,double A) { auto& Q=St.Turn[Place(Bone)]; Q=Q*About(X,A); };
        By(B::Spine,-Over*.5); By(B::Chest,-Over*.5); By(B::Neck,Over*.35); By(B::Head,Over*.55);
        auto& Hips=St.Shift[B::Keep[Place(B::Pelvis)].Moves]; (On<0.?Hips.Z:Hips.Y)+=float(On);
    }

    // What the ride does to him. Ahead, Aside (to the right), Upward: how fast it changes its speed, metres a second each second.
    void Feel(double Ahead,double Aside,double Upward,double Dt)
    {
        const double A=FMath::Clamp(Ahead,-22.,22.),S=FMath::Clamp(Aside,-16.,16.),U=FMath::Clamp(Upward,-30.,30.);
        Fore.To(A*.62,13.,.52,Dt); Side.To(S*.95,12.,.55,Dt); Up.To(FMath::Clamp(-U*.085,-3.2,2.6),21.,.42,Dt);
        Nod.To(Fore.At,11.,.45,Dt); Tip.To(Side.At,10.,.5,Dt);
    }
    void Forget() { *this=FSeated(); }

    // The movement (Drive) with all of it: his hands where the wheel is, his feet on the pegs. Steers: -1 to 1, + = to the right.
    // Round: how many degrees what he holds is turned, where the model shows that; or else it follows from how he steers.
    void Sit(const FGrasp* H,const FSaddle& S,double Steers,double Gas,double Dt,FStance& St,FBody& Bones,const double* Round=nullptr)
    {
        const FVector3f X(1.f,0.f,0.f),Y(0.f,1.f,0.f),Z(0.f,0.f,1.f);
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=St.Turn[Place(Bone)]; T=T*Q; };
        Turn.To(Steers,13.,Dt);
        // Standing at it: his arms and his fingers are those of the movement at the wheel, the rest of him stands; and his feet stay where they are.
        static FBody Stood;
        if(S.bUp) {
            static FStance Fists; Read(EClip::Drive,0.,Fists);
            if(H) for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) St.Turn[i]=Fists.Turn[i];
            All(St,Stood);
        }
        const double Steer=FMath::Clamp(Turn.At,-1.,1.);
        const FPost* Post=H?PostOf(*H):nullptr;
        const double Most2=!H?0.:H->Kind==EGrasp::Wheel?S.bUp?16.:46.:Post?Post->Paddle()?FMath::RadiansToDegrees(Post->Amount):Post->Amount*PostSteer*island::LockOf(H->Id):!std::strcmp(H->Id,"Crossmotor")?29.:0.;       // the bars of the motorbike turn; those of the others are cast in one piece
        const int Alone=H?One(*H,S):-1; const bool bRim=H && H->Kind==EGrasp::Wheel && Alone<0;
        if(Alone>=0) { const double To=Alone?-11.:11.; By(B::Spine,About(Z,To*.4)*About(Y,To*.5)); By(B::Chest,About(Z,To*.6)*About(Y,To*.3)); By(B::Neck,About(Z,-To*.5)*About(Y,-To*.4)); By(B::Head,About(Z,-To*.5)*About(Y,-To*.4)); }      // that shoulder ahead and down
        const bool bFirst=H!=Known;
        if(H && H!=Known) {
            // Once for every ride: how far he has to bend over and to move up for it.
            Known=H; double Lo=0.,Hi=1.; const double Knees=FMath::Clamp((.80-(H->Z-S.Z)/S.Big)*50.,0.,10.);
            const bool bHips=!S.bUp && Open(*H); const double Ahead=bHips?6.:H->Kind==EGrasp::Stick?FMath::Clamp((H->X-S.X)/S.Big*100.-14.,4.,Lap):Lap;      // a stick stands between his knees: he bends over to it and does not slide into it
            const auto Short=[&](double Q) {
                static FStance Try; static FBody Him; Try=St; double B1,S1,H1; Lean(Try,Q,B1,S1,H1,S.bUp,Knees,Ahead,bHips); All(Try,Him); double Most=0.;
                for(int e=0;e<2;e++) for(const double Part:{0.,H->Kind!=EGrasp::Bars?.6:bHips?.35:0.,H->Kind!=EGrasp::Bars?-.6:bHips?-.35:0.}) {
                    if(Alone>=0 && e!=Alone) continue;
                    const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL;
                    const FGrip On=Real(*H,S,e,Part*Most2); const FVector3f Wrist=Fist(e,On,Elbow(Him,e,On.At,OutWay(*H,e)),bRim).Wrist;
                    if(bHips) { FQuat4f Shrugs; const double Arm=double((Him.P[M]-Him.P[A]).Size()+(Him.P[E]-Him.P[M]).Size()); Most=FMath::Max(Most,(Shoulder(Him,e,Wrist,Shrugs)-.945)*Arm); continue; }
                    Most=FMath::Max(Most,double((Wrist-Him.P[A]).Size()-((Him.P[M]-Him.P[A]).Size()+(Him.P[E]-Him.P[M]).Size())*.925f));
                }
                return Most;
            };
            // The least that does; and where nothing does, what comes nearest: under a bar above his head he had better sit up.
            double Least=Short(0.),Best=0.; bool bDoes=false;
            for(int k=1;k<=9 && Least>0. && !bDoes;k++) { const double Q=k/9.,Off=Short(Q); if(Off<=0.) { Hi=Q; bDoes=true; } else { Lo=Q; if(Off<Least-.05) { Least=Off; Best=Q; } } }
            if(!bDoes) Hi=Best; else for(int k=0;k<6;k++) { const double Q=(Lo+Hi)*.5; (Short(Q)>0.?Lo:Hi)=Q; }
            static FStance Aside; Aside=St; Lean(Aside,Hi,Bend,Slide,Hinge,S.bUp,Knees,Ahead,bHips);
            Rocks=0.; if(const FPedals* P=PedalsOf(H->Id,0); P && P->Z<S.Z-.3) {      // under him, not ahead of him as in the swan
                static FBody Him; All(Aside,Him); const double Leg=double((Him.P[B::ShinR]-Him.P[B::ThighR]).Size()+(Him.P[B::FootR]-Him.P[B::ShinR]).Size());
                Rocks=FMath::Clamp((double((Into(S,P->X,P->Y,P->Z-P->Arm)-Him.P[B::ThighR]).Size())-Leg-4.)/10.,0.,1.);
            }
        }
        const double Wish=Round?*Round:Most2*Steer;
        const bool bPaddle=Post && Post->Paddle(); Went=Wish;
        const double Far2=H && H->Kind==EGrasp::Bars && !bPaddle?FMath::Sqrt(Wish*Wish+16.)-4.:0.;                 // the outer grip goes away from him
        if(H) { FromHips(St,Hinge); Bow(St,Bend+Far2*.3,Slide+Far2*.35); }
        // His shoulders go round with the bars of a motorbike.
        if(bPaddle) { By(B::Spine,About(Y,Wish*.10)*About(Z,-Wish*.16)); By(B::Chest,About(Y,Wish*.14)*About(Z,-Wish*.20)); By(B::Neck,About(Y,-Wish*.10)*About(Z,Wish*.16)); By(B::Head,About(Y,-Wish*.12)*About(Z,Wish*.18)); }      // the shoulder over the blade that is in the water goes down and ahead
        else if(H && H->Kind==EGrasp::Bars) { By(B::Spine,About(Z,Wish*.42)); By(B::Chest,About(Z,Wish*.42)); By(B::Neck,About(Z,-Wish*.34)); By(B::Head,About(Z,-Wish*.34)); }
        if(const FPedals* P=H && Rocks>0.?PedalsOf(H->Id,0):nullptr) {
            const double A=P->Geared*Rolled-P->Phase,Low=FMath::Sin(A)*Rocks; auto& Hips=St.Shift[B::Keep[Place(B::Pelvis)].Moves];      // 1: his right foot is down
            By(B::Pelvis,About(Y,-10.*Low)); By(B::Spine,About(Y,7.*Low)); By(B::Chest,About(Y,4.*Low)); Hips.X-=float(2.6*Low); Hips.Z-=float(2.2*FMath::Abs(Low));
        }
        By(B::Spine,About(Y,-Steer*3.)); By(B::Chest,About(Y,-Steer*2.)*About(Z,Steer*3.)); By(B::Neck,About(Y,Steer*2.)); By(B::Head,About(Y,Steer*2.));
        // His body: it hangs back, falls ahead, sways out of a bend and leans into it, and gives way to a bump. His head stays upright longer.
        // But never so far that he has to let go: his arms hold him, so Much of it is what they leave him.
        static FStance Quiet; Quiet=St;
        const auto Sways=[&](double Much) {
            const double F=Fore.At*Much,A=Side.At*Much,U=Up.At*Much,N=(Nod.At-Fore.At)*Much,T=(Tip.At-Side.At)*Much;
            St=Quiet;
            By(B::Pelvis,About(X,F*.25)*About(Y,A*.25));
            if(S.bUp) St.Shift[B::Keep[Place(B::Pelvis)].Moves]+=FVector3f(float(A*.12),float(-F*.12),-.4f);
            By(B::Spine,About(X,F*.45+U*.6)*About(Y,A*.4)); By(B::Chest,About(X,F*.35)*About(Y,A*.35));
            By(B::Neck,About(X,N*.5-F*.35)*About(Y,T*.5-A*.45)); By(B::Head,About(X,N*.6-F*.35+U*.7)*About(Y,T*.6-A*.4));
            St.Shift[B::Keep[Place(B::Pelvis)].Moves].Z+=float(FMath::Max(U,-1.4));
            All(St,Bones);
        };
        Far=0.;
        if(!H) { Sways(1.); if(S.bUp) Plant(St,Bones,Stood); return; }
        // ---- His hands.
        static FStance Plain; static FBody Straight; Read(EClip::Drive,0.,Plain); All(Plain,Straight);
        struct FHold { FQuat4f Hand; FVector3f Goal; } Holds[2];
        const auto Hold=[&](int e,double Turned) { const FGrip On=Real(*H,S,e,Turned); const FFist F=Fist(e,On,Elbow(Bones,e,On.At,OutWay(*H,e)),bRim); Holds[e]={F.Hand,F.Wrist}; };
        const auto Short=[&](int e,double Part) {
            const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL;
            return double((Holds[e].Goal-Bones.P[A]).Size()-((Bones.P[M]-Bones.P[A]).Size()+(Bones.P[E]-Bones.P[M]).Size())*float(Part));
        };
        Sways(0.);
        for(int e=0;e<2;e++) if(Alone<0 || e==Alone) {
            Hold(e,Wish);
            if(H->Kind!=EGrasp::Wheel) continue;
            // Where he cannot reach the wheel any more it slips through his hand: he holds it at the first place on the way to his own
            // side of it that he can reach, or else at the place that is nearest to him. Of a wheel that lies flat that is not its side.
            constexpr double Easy=Soft; constexpr int Tries=16;
            const double Mine=Alone>=0?0.:e?34.:-34.,Goes=(Mine-Wish)/Tries; double From=Wish,Best=Wish,Least=Short(e,Easy); bool bFound=Least<=0.;
            for(int k=1;k<=Tries && !bFound;k++) {
                const double T=Wish+Goes*k; Hold(e,T); const double Off=Short(e,Easy);
                if(Off<=0.) { double Lo=T,Hi=From; for(int i=0;i<9;i++) { const double Half=(Lo+Hi)*.5; Hold(e,Half); (Short(e,Easy)>0.?Hi:Lo)=Half; } Best=Lo; bFound=true; }
                else if(Off<Least) { Least=Off; Best=T; }
                From=T;
            }
            if(!bFound) for(double Step=FMath::Abs(Goes)*.5;Step>.05;Step*=.5) for(const double T:{Best-Step,Best+Step}) if((T-Wish)*(T-Mine)<=0.) { Hold(e,T); if(const double Off=Short(e,Easy);Off<Least) { Least=Off; Best=T; } }
            // Another place comes within reach all at once now and then: his hand slides there along the rim.
            double& Slid=Slips[e]; if(bFirst || Dt<=0.) Slid=Best-Wish; else Slid+=FMath::Clamp((Best-Wish-Slid)*(1.-FMath::Exp(-45.*Dt)),-700.*Dt,700.*Dt);
            Hold(e,Wish+Slid);
        }
        // How far his arms are stretched, at most: 1 is all the way. The last bit goes ever harder, or else his elbow snaps straight.
        const auto Reaches=[&](double Much) {
            Sways(Much); double Most=0.;
            for(int e=0;e<2;e++) if(Alone<0 || e==Alone) {
                FQuat4f Shrugs; Most=FMath::Max(Most,Shoulder(Bones,e,Holds[e].Goal,Shrugs));
            }
            return Most;
        };
        const double Rest=FMath::Max(Reaches(0.),Soft),Wants=Reaches(1.); double Gives=1.;
        if(Wants>Rest) {
            const double Room=FMath::Max(Hard-Rest,1.e-4),Gets=Rest+Room*(1.-FMath::Exp(-(Wants-Rest)/Room));
            // The first place where his arms say stop: it can be within reach again further on, and he must not jump to and fro between the two.
            double Lo=0.,Hi=1.; for(int k=1;k<6;k++) if(Reaches(k/6.)>Gets) { Hi=k/6.; break; } else Lo=k/6.;
            for(int k=0;k<8;k++) { const double Half=(Lo+Hi)*.5; (Reaches(Half)<=Gets?Lo:Hi)=Half; } Gives=Lo;
        }
        // Not from one picture to the next: his arms can be at their end for one picture only.
        Given=bFirst || Dt<=0.?Gives:FMath::Clamp(Gives,Given-14.*Dt,Given+6.*Dt); Sways(Given);
        // ---- His feet, before his hands: one of them may lie on his knee.
        const FPedals* Turns=PedalsOf(H->Id,0); Loses=0.;
        if(H->Fy>0.f) for(int e=0;e<2;e++) {
            const int A=e?B::ThighR:B::ThighL,M=e?B::ShinR:B::ShinL,E=e?B::FootR:B::FootL; const float Sg=e?-1.f:1.f;
            FVector3f Ball=Into(S,H->Fx,S.Y-Sg*H->Fy,H->Fz); double Toes=4.+(e?7.*Gas:0.); if(Turns) Pedal(*Turns,S,e,Ball,Toes);
            const FQuat4f Lies=About(Z,-Sg*(5.+9.*H->Out))*About(X,-Toes)*About(X,-S.Back);
            const FVector3f Goal=Ball-Lies.RotateVector(FVector3f(0.f,7.4f,-B::Rest[E].Z+1.2f));
            const double Hangs=double(Reach(St,Bones,A,M,E,Goal,FVector3f(Sg*(.15f+.9f*H->Out),.75f,.65f))); if(Turns) Loses=FMath::Max(Loses,Hangs);
            Bones.G[E]=Lies; Keep(St,Bones,E,Lies);
        }
        for(int e=0;e<2;e++) {
            const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL;
            const bool bHolds=Alone<0 || e==Alone; FQuat4f R,Hand=Holds[e].Hand; FVector3f Goal=Holds[e].Goal;
            if(bHolds) Shuts(St,e); else { Knee(Bones,e,17.,R,Goal); Hand=R*Straight.G[E]; }
            if(FQuat4f Shrugs; Shoulder(Bones,e,Goal,Shrugs)>0. && Shrugs.W<1.f) { const int C=e?B::ClavR:B::ClavL; Keep(St,Bones,C,Shrugs*Bones.G[C]); All(St,Bones); }
            Far=FMath::Max(Far,double(Reach(St,Bones,A,M,E,Goal,OutWay(*H,e))));
            // Half of what his wrist has to turn about his arm is done by the arm itself.
            FVector3f Arm=Bones.P[E]-Bones.P[M]; Arm.Normalize();
            FQuat4f Left=Hand*(bHolds?Bones.G[M]:Bones.G[M]*Straight.G[M].Inverse()*Straight.G[E]).Inverse(); if(Left.W<0.f) Left=FQuat4f(-Left.X,-Left.Y,-Left.Z,-Left.W);
            const float Twist=2.f*FMath::Atan2(FVector3f(Left.X,Left.Y,Left.Z)|Arm,Left.W);
            Bones.G[M]=FQuat4f(Arm,FMath::Clamp(Twist*.55f,-1.2f,1.2f))*Bones.G[M]; Keep(St,Bones,M,Bones.G[M]);
            Bones.G[E]=Hand; Keep(St,Bones,E,Hand);
        }
        if(H->Fy>0.f) {}
        else if(S.bUp) Plant(St,Bones,Stood);
        else By(B::FootR,About(X,-7.*Gas));
        All(St,Bones);
    }
    // One hand on his knee.
    static void Knee(const FBody& Bones,int e,double Far1,FQuat4f& R,FVector3f& Goal)
    {
        const float Sg=e?-1.f:1.f; const FVector3f Hip=Bones.P[e?B::ThighR:B::ThighL]; FVector3f Leg=Bones.P[e?B::ShinR:B::ShinL]-Hip; Leg.Normalize();
        R=FQuat4f(FVector3f(0.f,1.f,0.f),Sg*1.25f); Goal=Hip+Leg*float(Far1)+FVector3f(Sg*.5f,-6.f,7.f);
    }
    // His feet as they stood before he gave way, his knees take it up.
    static void Plant(FStance& St,FBody& Bones,const FBody& Stood)
    {
        for(int e=0;e<2;e++) {
            const int A=e?B::ThighR:B::ThighL,M=e?B::ShinR:B::ShinL,E=e?B::FootR:B::FootL;
            Reach(St,Bones,A,M,E,Stood.P[E],FVector3f(e?-.1f:.1f,1.f,.1f)); Bones.G[E]=Stood.G[E]; Keep(St,Bones,E,Stood.G[E]);
        }
        All(St,Bones);
    }

    // ---- Along with somebody else: IslandGuests.h says where. St comes in as he sits (or stands) there; Bones comes out.
    const char* With=nullptr; int Chair=0; double Sizes=0.; FVector3f Hold2[2];          // whose waist, in the ride: worked out once
    // Which way his hand points and where its thumb is, in a movement.
    static void Palm(const FBody& Of,int e,FVector3f& Points,FVector3f& Thumb)
    {
        const int E=e?B::HandR:B::HandL; Points=Of.P[e?B::Mi1R:B::Mi1L]-Of.P[E]; Points.Normalize();
        Thumb=Of.P[e?B::Th2R:B::Th2L]-Of.P[E]; Thumb=Thumb-Points*(Thumb|Points); Thumb.Normalize();
    }
    FVector3f Round(const FSaddle& S,int e) const { return Into(S,Hold2[e].X,Hold2[e].Y,Hold2[e].Z)+FVector3f(e?-2.5f:2.5f,-6.f,0.f); }      // his wrist
    void Guest(const FGuestPlace& G,const FSaddle& S,const FGrasp* H,const FSaddle& Driver,FStance& St,FBody& Bones)
    {
        const FVector3f X(1.f,0.f,0.f),Y(0.f,1.f,0.f),Z(0.f,0.f,1.f);
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=St.Turn[Place(Bone)]; T=T*Q; };
        const bool bArms=G.How==EGuest::Behind;
        if(bArms && (With!=G.Id || Chair!=G.Place || Sizes!=S.Big+10.*Driver.Big)) {
            With=G.Id; Chair=G.Place; Sizes=S.Big+10.*Driver.Big; Bend=0.;
            static FStance Sat; static FBody Him; FSeated One; Read(EClip::Drive,0.,Sat); One.Sit(H,Driver,0.,0.,0.,Sat,Him);
            // From the mesh of whoever drives into the ride, and from there into his own.
            const double A=FMath::DegreesToRadians(Driver.Back),Cm=.01*Driver.Big;
            const auto Out=[&](const FVector3f& P) { const double High=P.Z-(Driver.bUp?0.:double(IslandHero::SeatHeight)); return FVector3f(float(Driver.X+(P.Y*FMath::Cos(A)-High*FMath::Sin(A))*Cm),float(Driver.Y-P.X*Cm),float(Driver.Z+(P.Y*FMath::Sin(A)+High*FMath::Cos(A))*Cm)); };
            for(int e=0;e<2;e++) {
                const float Sg=e?-1.f:1.f;
                Hold2[e]=G.Hy>0.?FVector3f(float(G.Hx-(G.Place>1?GuestShoves(G.How,1.,Driver.Big):0.)),float(-Sg*G.Hy),float(G.Hz)):Out(Him.P[B::Spine]+Him.G[B::Spine].RotateVector(FVector3f(Sg*14.5f,3.f,2.f)));
            }
        }
        const auto Lies2=[&](double Lie) { By(B::Spine,About(X,-Lie*.5)); By(B::Chest,About(X,-Lie*.5)); By(B::Neck,About(X,Lie*.4)); By(B::Head,About(X,Lie*.5)); };
        if(bArms && Bend<=0.) {
            // How far he lies against that back to get his arms round it: worked out once too.
            static FStance Calm; Calm=St;
            for(Bend=8.;Bend<40.;Bend+=2.) {
                St=Calm; Lies2(Bend); All(St,Bones); double Short=0.;
                for(int e=0;e<2;e++) { const int Ua=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL; Short=FMath::Max(Short,double((Round(S,e)-Bones.P[Ua]).Size()-((Bones.P[M]-Bones.P[Ua]).Size()+(Bones.P[E]-Bones.P[M]).Size())*.94f)); }
                if(Short<=0.) break;
            }
            St=Calm;
        }
        if(bArms) Lies2(Bend);
        static FBody Stood; if(S.bUp) All(St,Stood);
        // He gives way to what the ride does as whoever drives does, and holds on to him.
        const double F=Fore.At*(bArms?.5:1.),A=Side.At*(bArms?.6:1.1),U=Up.At;
        By(B::Pelvis,About(X,F*.25)*About(Y,A*.25)); if(S.bUp) St.Shift[B::Keep[Place(B::Pelvis)].Moves]+=FVector3f(float(A*.12),float(-F*.12),-.4f);
        By(B::Spine,About(X,F*.45+U*.6)*About(Y,A*.4)); By(B::Chest,About(X,F*.35)*About(Y,A*.35));
        By(B::Neck,About(X,(Nod.At-Fore.At)*.5-F*.35)*About(Y,(Tip.At-Side.At)*.5-A*.45)); By(B::Head,About(X,(Nod.At-Fore.At)*.6-F*.35+U*.7)*About(Y,(Tip.At-Side.At)*.6-A*.4));
        St.Shift[B::Keep[Place(B::Pelvis)].Moves].Z+=float(FMath::Max(U,-1.4));
        All(St,Bones); Far=0.;
        if(bArms) {
            static FStance Plain; static FBody Open; Read(EClip::Idle,0.,Plain); All(Plain,Open);
            for(int e=0;e<2;e++) {
                const int Ua=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL; const float Sg=e?-1.f:1.f;
                FVector3f P0,T0; Palm(Open,e,P0,T0); FVector3f P1(-Sg*.38f,.92f,-.1f),T1(0.f,.1f,1.f);
                const FVector3f Goal=Round(S,e),Pole(Sg*.75f,-.3f,-.6f);
                P1.Normalize(); T1=T1-P1*(T1|P1); T1.Normalize();
                const FQuat4f Hand=Aim(P0,T0,P1,T1)*Open.G[E];
                Far=FMath::Max(Far,double(Reach(St,Bones,Ua,M,E,Goal,Pole)));
                Bones.G[E]=Hand; Keep(St,Bones,E,Hand);
                for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; e?K>B::HandR && K<=B::Pi2R:K>B::HandL && K<=B::Pi2L) St.Turn[i]=Plain.Turn[i];
            }
        }
        else if(!S.bUp) {
            // In his lap, one a little further than the other.
            static FStance Plain; static FBody Straight; Read(EClip::Drive,0.,Plain); All(Plain,Straight);
            for(int e=0;e<2;e++) {
                const int E=e?B::HandR:B::HandL; const float Sg=e?-1.f:1.f; FQuat4f R; FVector3f Goal; Knee(Bones,e,e?13.5:16.,R,Goal);
                Reach(St,Bones,e?B::UarmR:B::UarmL,e?B::FarmR:B::FarmL,E,Goal,FVector3f(Sg*.6f,-.35f,-.7f)); const FQuat4f Hand=R*Straight.G[E]; Bones.G[E]=Hand; Keep(St,Bones,E,Hand);
            }
        }
        if(S.bUp) Plant(St,Bones,Stood);
        else if(const FPedals* Turns=PedalsOf(G.Id,G.Place); Turns || G.Fy>0.) for(int e=0;e<2;e++) {
            const int A2=e?B::ThighR:B::ThighL,M=e?B::ShinR:B::ShinL,E=e?B::FootR:B::FootL; const float Sg=e?-1.f:1.f;
            FVector3f Ball=Into(S,G.Fx,S.Y-Sg*G.Fy,G.Fz); double Toes=4.; if(Turns) Pedal(*Turns,S,e,Ball,Toes);
            const FQuat4f Lies=About(Z,-Sg*(5.+9.*G.Out))*About(X,-Toes)*About(X,-S.Back);
            const FVector3f Goal=Ball-Lies.RotateVector(FVector3f(0.f,7.4f,-B::Rest[E].Z+1.2f));
            Reach(St,Bones,A2,M,E,Goal,FVector3f(float(Sg*(.15+.9*G.Out)),.75f,.65f));
            Bones.G[E]=Lies; Keep(St,Bones,E,Lies);
        }
        All(St,Bones);
    }
};

// Whoever goes along (IslandGuests.h). S comes in as he sits or stands there by himself (Ride or Idle).
FSaddle Chair(const FGuestSpot& G) { return {G.Ahead(),G.At.Y,G.At.Z,G.At.Back,G.bUp(),G.Big}; }
void GoesAlong(FSeated& Seat,const FGuestSpot& G,FStance& S,FBody& Bones)
{
    if(G.At.How==EGuest::Sits) { static FStance Under; Read(EClip::Drive,0.,Under); Legs(S,Under); }
    Seat.Guest(G.At,Chair(G),GraspOf(G.Ride,G.Body),{G.Driver[0],G.Driver[1],G.Driver[2],G.Driver[3],G.bDriverStands,G.DriverBig},S,Bones);
}
// What he can do with his arms while he sits.
bool Gestures(EClip Which)
{
    switch(Which) { case EClip::Wave: case EClip::Cheer: case EClip::Dance: case EClip::Point: case EClip::Talk: case EClip::Clap: case EClip::Whistle: case EClip::Wipe: case EClip::Stretch: case EClip::Selfie: case EClip::Thumb: case EClip::Come: case EClip::Laugh: case EClip::Peer: case EClip::Shiver: case EClip::Drops: return true; default: return false; }
}
}
