// How he moves in one of the three suits (workshop helden): up a wall at a run, upside down along a ceiling, at the end of his thread, on the wind, still in the air,
// and down on one knee. The movements of his feet are the recorded ones of IslandGang.inl; the rest is worked out here from what the suit does with him.
// Played by IslandAlive.cpp; Tools/held/pose.cpp plays the same without an engine. Included after IslandGrijp.inl.
#pragma once

namespace alive
{
// What the pose has to know of the suit, in metres and radians, everything counted from his feet (IslandHeldKern.h fills it: Kern::Houding).
struct FHeldWant
{
    int Does=0, Suit=0, Turns=0; double Since=0., Yaw=0., Up=0., Along=0., Swing=0., Bank=0., Steep=0., Fast=0., Beat=9., Arc=0., Gap=0., Air=0., Pull=0.;
    FVector3f V=FVector3f::ZeroVector, Wall=FVector3f::ZeroVector, Hook=FVector3f::ZeroVector; bool bThread=false, bTight=false, bRope=false, bDown=false, bWants=false;
};
// The same names as island::held::Doet, in the same order.
enum EHeld : int { Loopt, Vliegt, Muur, Plafond, Zit, Zwaai, Zweeft, Boog, Hangt, Knielt, Zeilt };

struct FHeldPose
{
    double In=0.;                                             // how much of him the suit has: 0 he is himself, 1 it is all the suit
    FQuat4f Turn; FVector3f Off=FVector3f::ZeroVector;        // the figure in the world: how it is turned, and where its foot point lies from his feet in the game (centimetres)
    FVector3f Hold[2]; bool bHolds[2]={false,false};          // where his fists are (in the figure), and whether a thread or a rope runs from them
    double Phase=0., Clock=0.;
    int Side=0;                                               // the hand that has the thread: 0 left, 1 right

    static float S1(double A,double Z,double X) { return float(FMath::SmoothStep(A,Z,X)); }
    static FVector3f Unit(FVector3f A,const FVector3f& Else) { return A.Normalize()?A:Else; }
    // The figure looks along +y, up is +z and x is on his left.
    static FQuat4f Stands(FVector3f Ahead,FVector3f Up)
    {
        Up=Unit(Up,FVector3f(0.f,0.f,1.f)); Ahead=Unit(Ahead-Up*(Ahead|Up),FVector3f(1.f,0.f,0.f)); const FVector3f X=Ahead^Up, &Y=Ahead, &Z=Up;
        const float T=X.X+Y.Y+Z.Z; FQuat4f Q;
        if(T>0.f) { const float S=FMath::Sqrt(T+1.f)*2.f; Q=FQuat4f((Y.Z-Z.Y)/S,(Z.X-X.Z)/S,(X.Y-Y.X)/S,.25f*S); }
        else if(X.X>Y.Y && X.X>Z.Z) { const float S=FMath::Sqrt(1.f+X.X-Y.Y-Z.Z)*2.f; Q=FQuat4f(.25f*S,(Y.X+X.Y)/S,(Z.X+X.Z)/S,(Y.Z-Z.Y)/S); }
        else if(Y.Y>Z.Z) { const float S=FMath::Sqrt(1.f+Y.Y-X.X-Z.Z)*2.f; Q=FQuat4f((Y.X+X.Y)/S,.25f*S,(Z.Y+Y.Z)/S,(Z.X-X.Z)/S); }
        else { const float S=FMath::Sqrt(1.f+Z.Z-X.X-Y.Y)*2.f; Q=FQuat4f((Z.X+X.Z)/S,(Z.Y+Y.Z)/S,.25f*S,(X.Y-Y.X)/S); }
        Q.Normalize(); return Q;
    }
    void Forget() { *this=FHeldPose(); } double ReachingNow() const { return Reaching.At; }

    // A friend from another island: his figure stands and turns already as it does over there (T), and what the suit does to him is told against that.
    void Follow(const FHeldWant& W,double Dt,const FQuat4f& T) { Counts(W,Dt); Turn=T; Off=FVector3f::ZeroVector; }

    // Once a picture, before his bones: where the figure stands and how it is turned. Tall: how many times as big as the boy.
    void Step(const FHeldWant& W,double Dt,double Tall)
    {
        const bool bNew=In<=0.; const bool bOn=Counts(W,Dt);
        if(!bOn && In<=0.) { Blend=1.; return; }
        const FVector3f Z(0.f,0.f,1.f), F(float(FMath::Cos(W.Yaw)),float(FMath::Sin(W.Yaw)),0.f), R(-F.Y,F.X,0.f);      // R: to his right in the world of the game
        const double Hard=W.V.Size(), Flat=FMath::Sqrt(double(W.V.X)*W.V.X+double(W.V.Y)*W.V.Y);
        FVector3f Ahead=F, Up=Z, Pivot(0.f,0.f,65.f), At(0.f,0.f,65.f); double Rate=13.;
        const auto Tip=[&](double Ahead1,double Aside) {          // degrees: forward over, and to his right over
            const float A=float(FMath::DegreesToRadians(Ahead1)),B1=float(FMath::DegreesToRadians(Aside));
            Up=F*float(FMath::Sin(A))+Z*float(FMath::Cos(A)); Ahead=F*float(FMath::Cos(A))-Z*float(FMath::Sin(A)); Up=Up*float(FMath::Cos(B1))+R*float(FMath::Sin(B1)); };
        if(bOn) switch(W.Does) {
            case Vliegt: { const double Long=S1(.35,1.1,W.Air)*S1(7.,16.,-W.V.Z)*S1(5.,11.,W.Gap); Tip(FMath::Clamp(Flat*.8,0.,17.)*(W.V.Z>0.f?1.:.35)+Long*52.,W.Bank*20.); Rate=7.; break; }
            case Muur: {
                // At a run his feet are on the wall and he stands out from it; standing still he hangs on close, his belly to it.
                const FVector3f N=W.Wall,T=FVector3f(-N.Y,N.X,0.f); 
                const FVector3f Way=Unit(T*float(W.Along)+Z*float(W.Up),Z); const float K=S1(0.,1.,Goes);
                Ahead=Unit(Way*K-N*(1.f-K),Way); Up=Unit(N*(.90f*K)+Z*(.44f*K*(Way.Z>-.3f?1.f:.2f)+(1.f-K)),N);
                Pivot=FVector3f(0.f,0.f,65.f*(1.f-K)); At=N*float(-(34.-13.*(1.-K)))+Z*(75.f*(1.f-K)+66.f*K); Rate=12.; break; }
            case Plafond: Ahead=F; Up=-Z; Pivot=FVector3f::ZeroVector; At=FVector3f(0.f,0.f,160.f); Rate=11.; break;
            case Zit: Pivot=At=FVector3f::ZeroVector; Rate=15.; break;
            case Zwaai: {
                if(!W.bTight) { Tip(FMath::Clamp(-double(W.V.Z)*.9,0.,14.),0.); Rate=7.; break; }
                // He hangs on it: his body lies in the line of the thread, and swings through a little.
                const FVector3f D=Unit(W.Hook-FVector3f(0.f,0.f,1.35f),Z), Lies=Unit(Unit(D+Z*.35f,Z)*.9f-F*float(.30*FMath::Sin(W.Swing*1.6))+Z*.15f,Z);
                Up=Lies; Ahead=F; Pivot=At=FVector3f(0.f,0.f,78.f); Rate=8.; break; }
            case Zeilt: Tip(13.,-W.Bank*42.); Pivot=At=FVector3f(0.f,0.f,110.f); Rate=7.; break;
            case Zweeft: {
                // Flat on the wind, his face down and ahead; slow, or about to land, his legs come under him.
                const double Down=FMath::Clamp((W.Fast-9.)/9.,0.,1.)*(W.Gap<3.2 && !W.bWants?S1(.8,3.2,W.Gap):1.), Lie=20.+58.*Down-FMath::RadiansToDegrees(W.Steep)*Down;
                Tip(FMath::Clamp(Lie,10.,132.),0.); const float B1=float(FMath::DegreesToRadians(W.Bank*62.)); const FVector3f Side=Ahead^Up; Ahead=Ahead*float(FMath::Cos(B1))+Side*float(FMath::Sin(B1));
                Pivot=At=FVector3f(0.f,0.f,72.f); Rate=8.; break; }
            case Boog: {
                if(W.bRope) { const FVector3f D=Unit(W.Hook-FVector3f(0.f,0.f,1.2f),Z); Up=Unit(D*.75f+Z*.45f,Z); Ahead=F; Pivot=At=FVector3f(0.f,0.f,75.f); Rate=10.; }
                else { Tip(FMath::Clamp(double(W.V.Z)*2.2,-10.,24.),0.); Rate=11.; }
                break; }
            case Hangt: { const double Lie=S1(4.,30.,Hard), Climb=Hard>1.?FMath::RadiansToDegrees(FMath::Atan2(W.V.Z,float(FMath::Max(1.,Flat)))):0.; Tip(FMath::Clamp(12.*S1(1.,8.,Flat)+(74.-Climb)*Lie*S1(2.,10.,Flat),-10.,120.),FMath::Clamp(-W.Bank*30.,-34.,34.)); Pivot=At=FVector3f(0.f,0.f,70.f); Rate=5.5; break; }
            case Knielt: Pivot=At=FVector3f::ZeroVector; Rate=16.; break;
            default: break;
        }
        else { Pivot=At=FVector3f::ZeroVector; Rate=16.; }
        const FQuat4f Goal=Stands(Ahead,Up); const float K=bNew?1.f:float(Slack(Rate,Dt));
        // From whatever he was doing into this: first quickly, then all of it.
        if(bNew) { Turn=Stands(F,Z); Mid=FVector3f(0.f,0.f,65.f); Lies=FVector3f(0.f,0.f,65.f*float(Tall)); }
        Turn=Nlerp(Turn,Goal,K); Mid=Mid+(Pivot-Mid)*K; Lies=Lies+(At*float(W.Does==Muur || W.Does==Plafond?1.:Tall)-Lies)*K;
        Off=Lies-Turn.RotateVector(Mid*float(Tall));
    }

    // His bones, over what he did (S). Body: his size, for the reach to a hook.
    void Pose(const FHeldWant& W,double Dt,double Tall,FStance& S,FBody& Bones)
    {
        bHolds[0]=bHolds[1]=false; if(In<=0.) { Gang.Forget(); return; }
        static FStance Own; const FVector3f X(1.f,0.f,0.f), Y(0.f,1.f,0.f), Z(0.f,0.f,1.f);
        // Which hand: the one on the side of the hook, chosen when he throws it.
        if(W.bThread || W.bRope) { const FVector3f H=Turn.Inverse().RotateVector(W.Hook-FVector3f(0.f,0.f,1.2f)); if(!bHeld) Side=FMath::Abs(H.X)>.6f?(H.X>0.f?0:1):W.Turns%2; bHeld=true; } else bHeld=false;
        if(W.bThread || W.bRope) Last=W.Hook; const FVector3f Hook=Last;            // let go, his arm sinks from where it was
        Reaching.To(W.bThread || W.bRope?1.:0.,W.bThread?16.:9.,Dt);
        const double Speed=W.Does==Muur?FMath::Min(8.5,FMath::Sqrt(W.Up*W.Up+W.Along*W.Along)):W.Does==Plafond?FMath::Min(6.,double(W.V.Size())):0.;
        const bool bRuns=(W.Does==Muur && Goes>.5) || W.Does==Plafond;
        if(Speed>.1) Phase=FMath::Frac(Phase+Dt*Speed/Tall/island::tred::Stride(Speed/Tall));
        if(bRuns) { Gang.Play(EClip::Run,0.,Speed/Tall,Phase,Dt,.14,Own); bRan=true; }
        else {
            const bool bFrom=bCut || bRan; bRan=false; if(bFrom) { Gang.Quick=W.Does==Knielt?24.:W.Does==Zwaai || W.Does==Boog?17.:13.; Gang.Now=EClip::Count; Gang.bGoing=false; }
            Gang.Clock+=Dt; Gang.Flowing(bFrom,[&](double Later,FStance& To) { Shape(W,Later,Tall,S,To); },Dt,Own);
        }
        Mix(S,Own,S1(0.,1.,In));
        // The hand with the thread reaches exactly for the hook, whatever the rest of him does.
        FSeated::All(S,Bones);
        for(int e=0;e<2;e++) {
            const bool bBoth=W.bRope || (W.bTight && FMath::Abs(W.Swing)<.55), bThis=e==Side || bBoth; const float K=float(Reaching.At)*S1(0.,1.,In)*(e==Side?1.f:0.f); if(K<.01f || !bThis) continue;
            const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL; const FVector3f To=Turn.Inverse().RotateVector(Hook*100.f-Off)*(1.f/float(Tall)), D=Unit(To-Bones.P[A],Z);
            const FVector3f Goal=Bones.P[E]+(Bones.P[A]+D*33.f-Bones.P[E])*K; FSeated::Reach(S,Bones,A,M,E,Goal,FVector3f(e?-.9f:.9f,-.5f,-.1f)); FSeated::All(S,Bones);
            // His fist round it: the thread runs up out of it on the side of his thumb.
            const FSeated::FGrip Grip{Goal,D,FVector3f(0.f,-1.f,.2f)}; const auto Fist=FSeated::Fist(e,Grip,Bones.P[M]); FSeated::Keep(S,Bones,E,Nlerp(Bones.G[E],Fist.Hand,K)); static FStance Shut; static bool bRead=false; if(!bRead) { bRead=true; Read(EClip::Drive,0.,Shut); }
            if(K>.4f) FSeated::Shuts(S,e,&Shut);
            FSeated::All(S,Bones);
        }
        for(int e=0;e<2;e++) { FVector3f Up1; FSeated::Held(Bones,e,Hold[e],Up1); }
        bHolds[Side]=W.bThread || W.bRope; if(W.Does==Zeilt) bHolds[0]=bHolds[1]=true;
    }
    // A place in the figure (centimetres) as the world has it, from his feet (centimetres).
    FVector3f World(const FVector3f& P,double Tall) const { return Off+Turn.RotateVector(P*float(Tall)); }

private:
    // How long he does what he does, and how much of him the suit has. True: it has him.
    bool Counts(const FHeldWant& W,double Dt)
    {
        const bool bOn=W.Does!=Loopt; const bool bNew=In<=0.; const int Was=Does; Does=W.Does; Clock+=Dt; Since=Was==Does?Since+Dt:0.; bCut=Was!=Does || bNew || (Does==Zwaai && bWasTight!=W.bTight); bWasTight=W.bTight;
        if(Does==Muur) { const double V=FMath::Sqrt(W.Up*W.Up+W.Along*W.Along); Goes=FMath::Clamp(Goes+(V>1.6?Dt:-Dt)*5.,bNew?(V>1.6?1.:0.):0.,1.); }
        In=FMath::Clamp(In+(bOn?Dt/.10:-Dt/.16),0.,1.); return bOn;
    }
    FGang Gang; FEase Reaching; FVector3f Last=FVector3f(0.f,0.f,9.f), Mid=FVector3f::ZeroVector, Lies=FVector3f::ZeroVector; int Does=0; double Since=0., Goes=0., Blend=1.; bool bCut=true, bRan=false, bHeld=false, bWasTight=false;

    // One pose, a little later than now. Base: what his ordinary movements make of it.
    void Shape(const FHeldWant& W,double Later,double Tall,const FStance& Base,FStance& S) const
    {
        const FVector3f X(1.f,0.f,0.f), Y(0.f,1.f,0.f), Z(0.f,0.f,1.f); const double T=Since+Later, C=Clock+Later;
        FBody Q; const auto By=[&](int Bone,const FQuat4f& T1) { auto& R=S.Turn[Place(Bone)]; R=R*T1; };
        const auto Legs=[&](double ThighL,double ShinL,double ThighR,double ShinR,double Wide=3.,double Toes=-24.) {
            for(int e=0;e<2;e++) { const double Sg=e?-1.:1.; S.Turn[Place(e?B::ThighR:B::ThighL)]=About(Y,Sg*Wide)*About(X,e?ThighR:ThighL); S.Turn[Place(e?B::ShinR:B::ShinL)]=About(X,e?ShinR:ShinL); S.Turn[Place(e?B::FootR:B::FootL)]=About(X,Toes); } };
        const auto Back=[&](double Spine,double Chest,double Neck,double Head) { By(B::Spine,About(X,Spine)); By(B::Chest,About(X,Chest)); By(B::Neck,About(X,Neck)); By(B::Head,About(X,Head)); };
        const auto Arm=[&](int e,FVector3f To,FVector3f Pole,float K=1.f) { const float Sg=e?-1.f:1.f; To.X*=Sg; Pole.X*=Sg; FSeated::All(S,Q); const FVector3f P=Q.P[e?B::HandR:B::HandL]; FSeated::Reach(S,Q,e?B::UarmR:B::UarmL,e?B::FarmR:B::FarmL,e?B::HandR:B::HandL,P+(To-P)*K,Pole); };
        const auto Hand=[&](int e,double Bend,double Twist) { By(e?B::HandR:B::HandL,About(X,Bend)*About(Z,(e?-1.:1.)*Twist)); };
        const auto Foot=[&](int e,FVector3f To,FVector3f Pole) { const float Sg=e?-1.f:1.f; To.X*=Sg; Pole.X*=Sg; FSeated::All(S,Q); FSeated::Reach(S,Q,e?B::ThighR:B::ThighL,e?B::ShinR:B::ShinL,e?B::FootR:B::FootL,To,Pole); };
        const auto Hips=[&](float Ahead,float Up1) { auto& P=S.Shift[B::Keep[Place(B::Pelvis)].Moves]; P=P+FVector3f(0.f,Ahead,Up1); };
        Read(EClip::Idle,C*30.,S);
        const double Sway=FMath::Sin(C*2.1), Flut=FMath::Sin(C*13.);
        switch(W.Does) {
            case Vliegt: {
                // Thrown up he stretches, one knee up; over the top he is wide and round; down from high he lies on the air.
                S=Base; const double Rise=S1(1.,10.,W.V.Z), Top=1.-FMath::Min(1.,FMath::Abs(double(W.V.Z))/6.), Fall=S1(3.,13.,-W.V.Z)*S1(2.,6.,W.Gap); const float K=float(FMath::Min(1.,FMath::Max(Rise,FMath::Max(Fall,Top*.6))));
                FStance Own=S; Read(EClip::Idle,C*30.,S);
                Back(4.*Rise-8.*Top+10.*Fall,4.*Rise-6.*Top+9.*Fall,2.*Fall,10.*Fall);
                Legs(8.+46.*Top+26.*Rise-14.*Fall+5.*Flut*Fall,-18.-52.*Top-34.*Rise-30.*Fall,-12.*Rise+30.*Top-4.*Fall-5.*Flut*Fall,-14.-40.*Top-12.*Rise-42.*Fall,4.+9.*Fall);
                // (The hand that goes up passes his shoulder in front of it, never through it.)
                for(int e=0;e<2;e++) { const bool bHigh=e==W.Turns%2; const float Up1=float(Rise),Dn=float(Fall),Tp=float(Top),Wv=float(1.6*Flut*Fall*(e?1.:-1.)),Past=bHigh?4.f*Up1*(1.f-Up1):0.f; Arm(e,FVector3f(20.f+7.f*Tp+20.f*Dn-4.f*Up1+8.f*Past,(bHigh?10.f:-13.f)*Up1+13.f*Tp+4.f*Dn+27.f*Past,(bHigh?121.f:70.f)*Up1+(1.f-Up1)*(92.f+8.f*Dn+Wv)),FVector3f(.8f,-.6f,-.3f)); }
                FStance Mine=S; S=Own; Mix(S,Mine,K); break; }
            case Zwaai: case Zeilt: {
                if(W.Does==Zwaai && !W.bTight) { // falling towards it: his free arm wide, his knees up
                    Back(3.,3.,0.,6.); Legs(34.+4.*Sway,-46.,12.-4.*Sway,-40.,5.); for(int e=0;e<2;e++) Arm(e,FVector3f(36.f,4.f,88.f+3.f*float(Sway)),FVector3f(.5f,-.8f,-.3f)); break; }
                if(W.Does==Zeilt) { const double B1=W.Bank; Back(5.,4.,-2.,4.); Legs(-6.+7.*Sway,-26.-6.*Sway,9.-7.*Sway,-32.+6.*Sway,4.); for(int e=0;e<2;e++) Arm(e,FVector3f(23.f,9.f,(116.f+(e?1.f:-1.f)*float(B1)*8.f)),FVector3f(.9f,-.35f,-.2f)); break; }
                // On the way down his legs are ahead, through the lowest place he is long, and up on the other side he throws them out.
                const double A=FMath::Clamp(W.Swing/.8,-1.,1.),Down=FMath::Max(0.,-A),Up1=FMath::Max(0.,A),Low=1.-FMath::Abs(A);
                Back(-7.*Down+10.*Low-11.*Up1,-5.*Down+9.*Low-9.*Up1,3.,8.*Low); Legs(48.*Down-10.*Low+66.*Up1,-52.*Down-14.*Low-34.*Up1,30.*Down-20.*Low+46.*Up1,-40.*Down-34.*Low-26.*Up1,3.);
                for(int e=0;e<2;e++) Arm(e,e==Side?FVector3f(9.f,6.f,121.f):FVector3f(30.f,float(-15.*Low+11.*Up1),float(76.+16.*Up1+4.*Down)),FVector3f(.7f,-.8f,-.2f)); break; }
            case Muur: {
                // Still against the wall, like a frog: hands flat above him, knees out.
                Back(6.,4.,4.,14.); Hips(-4.f,-2.f); const float Br=float(.7*FMath::Sin(C*2.6));
                Foot(0,FVector3f(15.f,17.f,26.f),FVector3f(1.f,.15f,.3f)); Foot(1,FVector3f(13.f,17.f,12.f),FVector3f(1.f,.25f,.3f));
                Arm(0,FVector3f(19.f,17.f,101.f+Br),FVector3f(1.f,-.2f,-.5f)); Arm(1,FVector3f(21.f,17.f,113.f+Br),FVector3f(1.f,-.2f,-.5f)); for(int e=0;e<2;e++) Hand(e,58.,0.); break; }
            case Zit: Read(EClip::Squat,28.,S); break;
            case Zweeft: {
                // His arms are the edge of the cape: wide on the wind, back along him in a dive, and one beat down when he taps.
                const double Dive=S1(24.,40.,W.Fast), Slow=1.-S1(10.,18.,W.Fast), Flap=W.Beat+Later<.5?FMath::Sin(PI*FMath::Min(1.,(W.Beat+Later)/.5)):0., Lands=W.bWants?0.:1.-S1(.8,3.,W.Gap);
                Back(9.-4.*Slow,10.-4.*Slow,6.+9.*(1.-Slow),20.*(1.-Lands)+12.*(1.-Slow)); Legs(-8.+30.*Slow+34.*Lands,-9.-22.*Slow-30.*Lands,-5.+16.*Slow+10.*Lands,-14.-26.*Slow-14.*Lands,2.+6.*Slow,-38.+34.*Lands);
                for(int e=0;e<2;e++) { const float Sg=e?1.f:-1.f, Tilt=float(Sg*W.Bank*7.); Arm(e,FVector3f(float(43.-15.*Dive-5.*Flap),float(-3.+16.*Flap-3.*Dive+.7*Sway),float(94.-34.*Dive+6.*Slow)+Tilt),FVector3f(.1f,-1.f,.1f)); }
                break; }
            case Boog: {
                if(W.bRope) { const double Late=S1(.55,1.,W.Arc); Back(4.,5.,4.,10.); Legs(40.+22.*Late,-58.-12.*Late,18.+34.*Late,-46.-16.*Late,4.); for(int e=0;e<2;e++) Arm(e,e==Side?FVector3f(8.f,8.f,121.f):FVector3f(5.f,10.f,112.f),FVector3f(.9f,-.3f,-.3f)); break; }
                // Over an edge: knees up, his hands down on it.
                const double Mid1=FMath::Sin(PI*FMath::Clamp(W.Arc,0.,1.)); S=Base; Legs(20.+52.*Mid1,-26.-56.*Mid1,8.+58.*Mid1,-20.-60.*Mid1,6.); Back(-10.*Mid1,-8.*Mid1,4.*Mid1,8.*Mid1); for(int e=0;e<2;e++) Arm(e,FVector3f(20.f,20.f,62.f),FVector3f(.8f,-.6f,.1f),float(.8*Mid1)); break; }
            case Hangt: {
                // Still: at his ease, his palms on the air under him. Fast: long and thin, both fists ahead, like somebody who dives into the water.
                const double Hard=W.V.Size(), Fast=S1(12.,30.,Hard), Mid1=S1(3.,14.,Hard)*(1.-Fast);
                Back(-1.+7.*Fast,-1.+7.*Fast,2.*Fast,4.+18.*Fast); Legs(7.+2.*Sway+7.*Mid1-13.*Fast,-13.-3.*Sway-16.*Mid1+7.*Fast,1.-2.*Sway-5.*Fast,-7.+3.*Sway-9.*Mid1-1.*Fast,3.,-26.-12.*Fast);
                for(int e=0;e<2;e++) { const FVector3f Rest1(27.f,float(4.+1.5*Sway),float(63.+1.2*FMath::Sin(C*2.6+e))), Goes1(22.f,-9.f,62.f), Dive(6.5f,9.f,126.f); Arm(e,Rest1*float((1.-Fast)*(1.-Mid1))+Goes1*float(Mid1)+Dive*float(Fast),FVector3f(.9f,-.5f+.3f*float(Fast),.1f)); if(Fast<.5) Hand(e,float(46.*(1.-Fast*2.)),0.); }
                break; }
            case Knielt: {
                // Down on one knee, a fist on the ground, the other arm out behind him; then his head comes up.
                const double Hit=S1(0.,.10,T), Rises=S1(.42,.70,T); Hips(float(3.*Hit),float(-29.*Hit*(1.-.7*Rises))); Back(-26.*Hit*(1.-Rises),-20.*Hit*(1.-Rises),-4.,(6.+34.*S1(.14,.36,T))*(1.-Rises));
                Foot(0,FVector3f(10.f,15.f,7.f),FVector3f(.35f,1.f,.2f)); Foot(1,FVector3f(9.f,-19.f*float(Hit),11.f),FVector3f(.25f,1.f,-.6f));
                const float K=float(Hit*(1.-Rises)); Arm(1,FVector3f(13.f,25.f,5.f),FVector3f(1.f,-.2f,.2f),K); Arm(0,FVector3f(33.f,-17.f,68.f),FVector3f(.4f,-1.f,.3f),K); break; }
            default: S=Base; break;
        }
        (void)Tall; (void)T;
    }
};

// The cape: three strings of five points that hang from his shoulders, in the wind of his own speed, round his back and his legs. On the wind the outer
// strings go to his hands and his ankles, and the cloth stands between them like the skin of a flying squirrel. Twelve bones of his rig follow the points.
struct FHeldCape
{
    static constexpr int Rows=5;
    void Forget() { bNew=true; }
    // Bones: his body as it is drawn now (centimetres, the figure looks along +y). T: the figure in the world. V: his speed in the world (metres a second). Wing: how far the cape is spread.
    void Lay(FBody& Bones,const FQuat4f& T,const FVector3f& V,double Dt,double Wing)
    {
        const FQuat4f Back=T.Inverse(); const FVector3f Heart=Bones.P[B::Chest]; FVector3f Top[3]; const FQuat4f Ch=Bones.G[B::Chest];
        for(int c=0;c<3;c++) Top[c]=T.RotateVector(Ch.RotateVector(Rest(0,c)-B::Rest[B::Chest]));
        const auto Out=[&](const FVector3f& A) { return T.RotateVector(A-Heart); };
        if(bNew) { bNew=false; for(int k=0;k<Rows;k++) for(int c=0;c<3;c++) { P[k][c]=T.RotateVector(Ch.RotateVector(Rest(k,c)-B::Rest[B::Chest])); S[k][c]=FVector3f::ZeroVector; } for(int c=0;c<3;c++) Was[c]=Top[c]; Spread=Wing; }
        Spread+=(Wing-Spread)*Slack(6.,Dt);
        const int Parts=FMath::Clamp(int(Dt*120.+.9999),1,8); const float H=float(FMath::Min(Dt,.066)/Parts); if(H<=0.f) { Turnings(Bones,Back,Heart); return; }
        const FVector3f Air=V*-100.f; const float Hard=float(Air.Size()); Beat=FMath::Frac(Beat+Dt*(1.1+Hard*.0021)); Slow=FMath::Frac(Slow+Dt*.23);
        // What it may not go through: his back, his seat and his legs.
        struct FRound { FVector3f A,Z; float R; }; const FRound Body[]={{Out(Bones.P[B::Neck]),Out(Bones.P[B::Pelvis]),11.5f},{Out(Bones.P[B::ThighL]),Out(Bones.P[B::ShinL]),8.6f},{Out(Bones.P[B::ThighR]),Out(Bones.P[B::ShinR]),8.6f},{Out(Bones.P[B::ShinL]),Out(Bones.P[B::FootL]),7.f},{Out(Bones.P[B::ShinR]),Out(Bones.P[B::FootR]),7.f},{Out(Bones.P[B::Head])+T.RotateVector(FVector3f(0.f,0.f,8.f)),Out(Bones.P[B::Head])+T.RotateVector(FVector3f(0.f,0.f,18.f)),13.f}};
        for(int Part=1;Part<=Parts;Part++) {
            const float F=float(Part)/float(Parts); FVector3f Old[Rows][3]; for(int k=0;k<Rows;k++) for(int c=0;c<3;c++) Old[k][c]=P[k][c];
            for(int c=0;c<3;c++) P[0][c]=Was[c]+(Top[c]-Was[c])*F;
            for(int k=1;k<Rows;k++) for(int c=0;c<3;c++) {
                const FVector3f Down=P[k][c]-P[k-1][c],Side=c==1?P[k][0]-P[k][2]:c?P[k][1]-P[k][2]:P[k][0]-P[k][1]; FVector3f N=Down^Side; N.Normalize();
                const FVector3f Rel=Air-S[k][c]; const float Wave=float(FMath::Sin(2.*PI*(Beat-k*.21)+(c-1)*.9)+.5*FMath::Sin(2.*PI*(2.*Beat-k*.33+Slow)+(c-1)*1.7));
                FVector3f A=N*((Rel|N)*2.6f)+Rel*.42f+N*(Wave*(30.f+FMath::Min(Hard,3200.f)*.55f)*(.35f+.2f*k)); A.Z-=880.f;
                S[k][c]=(S[k][c]+A*H)*(1.f-1.1f*H); P[k][c]+=S[k][c]*H;
            }
            for(int Turn1=0;Turn1<7;Turn1++) {
                for(int k=1;k<Rows;k++) for(int c=0;c<3;c++) Pull(P[k-1][c],P[k][c],Long(k,c),.0f,k==1?0.f:.5f);
                for(int k=1;k<Rows;k++) for(int c=0;c<2;c++) { const float L=(Rest(k,c)-Rest(k,c+1)).Size(); Pull(P[k][c],P[k][c+1],L,.30f,.5f); }
                for(int k=1;k<Rows;k++) for(int c=0;c<3;c++) for(const FRound& R:Body) {
                    const FVector3f D=R.Z-R.A; const float W=FMath::Clamp(((P[k][c]-R.A)|D)/FMath::Max(1.f,D|D),0.f,1.f); FVector3f Off=P[k][c]-(R.A+D*W); const float L=float(Off.Size()); if(L<R.R && L>.01f) P[k][c]+=Off*((R.R-L)/L); }
            }
            for(int k=1;k<Rows;k++) for(int c=0;c<3;c++) { S[k][c]=(P[k][c]-Old[k][c])*(1.f/H); if(const float L=float(S[k][c].Size());L>2600.f) S[k][c]*=2600.f/L; }
        }
        for(int c=0;c<3;c++) Was[c]=Top[c];
        // Spread on the wind.
        if(Spread>.004) {
            const float K=float(FMath::SmoothStep(0.,1.,Spread)),Bol=float(3.+1.1*FMath::Sin(2.*PI*Beat)); const auto Mid=[](const FVector3f& A,const FVector3f& Z,float W) { return A+(Z-A)*W; };
            FVector3f To[Rows][3]; const FVector3f Rug(0.f,-1.f,0.f);
            for(int e=0;e<2;e++) { const int c=e?2:0; const FVector3f Ha=Bones.P[e?B::HandR:B::HandL],Fo=Bones.P[e?B::FootR:B::FootL],Sh=Bones.P[e?B::ShinR:B::ShinL],Outer(e?-1.f:1.f,0.f,0.f);
                To[1][c]=Ha+Rug*2.f; To[2][c]=Mid(Ha,Sh,.46f)+Rug*(2.f+Bol)-Outer*4.f; To[3][c]=Mid(Ha,Fo,.80f)+Rug*(2.f+Bol*.6f)-Outer*1.5f; To[4][c]=Fo+Rug*2.f+Outer*3.f; }
            const FVector3f Hip=Bones.P[B::Pelvis],Voet=(Bones.P[B::FootL]+Bones.P[B::FootR])*.5f,Knie=(Bones.P[B::ShinL]+Bones.P[B::ShinR])*.5f;
            To[1][1]=Mid(Bones.P[B::Chest],Hip,.12f)+Rug*(11.f+Bol); To[2][1]=Hip+Rug*(10.f+Bol*1.6f); To[3][1]=Knie+Rug*(6.f+Bol*1.6f); To[4][1]=Voet+Rug*(2.f+Bol);
            for(int k=1;k<Rows;k++) for(int c=0;c<3;c++) { const FVector3f Goal=Out(To[k][c]); P[k][c]+=(Goal-P[k][c])*K; S[k][c]*=1.f-K; }
        }
        Turnings(Bones,Back,Heart);
    }

private:
    FVector3f P[Rows][3],S[Rows][3],Was[3]; double Beat=0.,Slow=0.,Spread=0.; bool bNew=true;
    // The places in the rig, left, middle, right; the last row is the hem.
    static FVector3f Rest(int k,int c) { if(k<4) return B::Rest[B::Cape1l+k*3+c]; return B::Rest[B::Cape4l+c]*2.f-B::Rest[B::Cape3l+c]; }
    static float Long(int k,int c) { return float((Rest(k,c)-Rest(k-1,c)).Size()); }
    // Two points no further apart than Most (and no nearer than so much of it). Mine: how much of it the first one gives.
    static void Pull(FVector3f& A,FVector3f& Z,float Most,float Folds,float Mine)
    {
        const FVector3f D=Z-A; const float L=float(D.Size()); if(L<.001f) return; const float Least=Folds>0.f?Most*(1.f-Folds):Most,Goal=FMath::Clamp(L,Least,Most); if(Goal==L) return;
        const FVector3f M=D*((L-Goal)/L); A+=M*Mine; Z+=M*(Mine-1.f);
    }
    static FQuat4f Lies(const FVector3f& Down,const FVector3f& Left) { const FVector3f Up=FHeldPose::Unit(Down*-1.f,FVector3f(0.f,0.f,1.f)); return FHeldPose::Stands(Up^Left,Up); }
    void Turnings(FBody& Bones,const FQuat4f& Back,const FVector3f& Heart) const
    {
        for(int k=0;k<4;k++) for(int c=0;c<3;c++) {
            const auto At=[&](int k1,int c1) { return Back.RotateVector(P[k1][c1]); }; const int a=FMath::Max(0,c-1),z=FMath::Min(2,c+1);
            const FVector3f D=At(k+1,c)-At(k,c),L=(At(k,a)-At(k,z))+(At(k+1,a)-At(k+1,z)),D0=Rest(k+1,c)-Rest(k,c),L0=(Rest(k,a)-Rest(k,z))+(Rest(k+1,a)-Rest(k+1,z));
            const int Bone=B::Cape1l+k*3+c; Bones.P[Bone]=At(k,c)+Heart; Bones.G[Bone]=Lies(D,L)*Lies(D0,L0).Inverse();
        }
    }
};
}
