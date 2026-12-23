// What his arms do on top of walking and standing: he pushes a crate with both hands flat against it, throws a ball or a melon, and
// carries what he bought at the fair in his fist, and eats of it. Only what is drawn. Included after IslandZit.inl; IslandAlive.cpp plays
// it, Tests/Grijp.cpp counts it. Centimetres in the space of the mesh: x to his left, y ahead, z up.
#pragma once

namespace alive
{
enum class EHolds : uint8 { Nothing, Stick, Flat, String, Pan };
struct FHandsWant
{
    bool bPush=false; float Face[2]={30.f,30.f}, High=70.f;    // how far ahead of him the thing is before his left and his right hand, and how high he takes it
    EHolds Holds=EHolds::Nothing; double Bite=9.;              // seconds since he took a bite
    double Flick=9.,Plop=9.;                                   // a pan: seconds since he threw up what is in it, and since something came down in it
    bool bPat=false,bFlank=false; FVector3f Spot=FVector3f(0.f,40.f,55.f);      // his right hand on something alive: a head from above, or the side of something enormous
    float Out=0.f, Up=80.f;                                    // Flat: how far (0 to 1) he holds it out to somebody who comes for it, and how high
    bool bWands=false; FVector3f Reach[2],Tip[2];              // a stick in both his hands: where each hand is, from its shoulder, and which way the stick stands
    bool bFree=true;                                           // false: in the water, in the air: his arms have something else to do
};
struct FHands
{
    FEase Push, Carry, Pat, Near[2], High, Spot[3], Gives; bool bFlank=false; FSway Bob; double Toss=9., Rub=0.; int How=0, Strokes=1, Throws=1; EHolds Has=EHolds::Nothing; bool bNew=true;
    FEase Wands, Way2[12];                                    // both sticks: how much, and where (IslandZwaaiShow.cpp)
    FVector3f Grip=FVector3f(0.f,0.f,0.f), Axis=FVector3f(0.f,0.f,1.f);     // where what he carries is held, and which way it stands: from the hand that is drawn
    double Off=0.;                                             // how far his palms are from the crate (for the test)

    static FVector3f Unit(FVector3f V) { V.Normalize(); return V; }
    // The open hand as it is made, arms half down: where the fingers point and what the palm looks at.
    static FVector3f Fingers(int e) { return FVector3f(e?-.7071f:.7071f,0.f,-.7071f); }
    static FVector3f Palm(int e) { return FVector3f(e?.7071f:-.7071f,0.f,-.7071f); }
    static bool Finger(int K,int e) { return e?K>=B::Th1R && K<=B::Pi2R:K>=B::Th1L && K<=B::Pi2L; }
    static void Hang(FStance& S,FBody& Bones,int e,const FQuat4f& Hand)
    {
        // Half of what his wrist has to turn about his arm is done by the arm itself.
        const int M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL;
        FVector3f Arm=Bones.P[E]-Bones.P[M]; Arm.Normalize();
        FQuat4f Left=Hand*Bones.G[M].Inverse(); if(Left.W<0.f) Left=FQuat4f(-Left.X,-Left.Y,-Left.Z,-Left.W);
        const float Twist=2.f*FMath::Atan2(FVector3f(Left.X,Left.Y,Left.Z)|Arm,Left.W);
        Bones.G[M]=FQuat4f(Arm,FMath::Clamp(Twist*.55f,-1.2f,1.2f))*Bones.G[M]; FSeated::Keep(S,Bones,M,Bones.G[M]);
        Bones.G[E]=Hand; FSeated::Keep(S,Bones,E,Hand);
    }
    // The right arm in a throw: where his wrist is, from his shoulder, and how far his shoulders are turned (+ = to his right).
    // How: 0 one hand, 1 a heave from his chest with both, for something as big as he is, 2 he sets something down before him with both.
    static void Swing(double T,int Kind,FVector3f& At,double& Turn,double& Bow)
    {
        struct FKey { double T,X,Y,Z,Turn,Bow; };
        static const FKey One[]={{0.,-9.,2.,-24.,0.,0.},{.07,-17.,1.,-3.,14.,-4.},{.14,-13.,-9.,20.,26.,-7.},{.24,-5.,20.,22.,-12.,8.},{.37,6.,26.,-7.,-26.,15.},{.58,5.,14.,-24.,-13.,7.},{.90,-6.,4.,-29.,0.,0.}};
        static const FKey Two[]={{0.,-4.,14.,-10.,0.,8.},{.09,-2.,22.,10.,0.,-4.},{.20,-3.,16.,25.,0.,-12.},{.42,-5.,21.,8.,0.,-3.},{.62,-6.,14.,-19.,0.,3.},{.90,-6.,4.,-29.,0.,0.}};
        static const FKey Three[]={{0.,-6.,4.,-29.,0.,0.},{.12,-5.,17.,-7.,0.,-3.},{.26,-4.,25.,-19.,0.,13.},{.38,-5.,20.,-24.,0.,9.},{.62,-6.,4.,-29.,0.,0.}};
        const FKey* K=Kind==2?Three:Kind?Two:One; const int N=Kind==2?5:Kind?6:7; int i=0; while(i<N-2 && T>K[i+1].T) i++;
        const double L=K[i+1].T-K[i].T,U=FMath::Clamp((T-K[i].T)/L,0.,1.),U2=U*U,U3=U2*U;
        const auto Slope=[&](int j,double FKey::*V) { return j==0 || j==N-1?0.:(K[j+1].*V-K[j-1].*V)/(K[j+1].T-K[j-1].T); };
        const auto Of=[&](double FKey::*V) { return (2.*U3-3.*U2+1.)*(K[i].*V)+(U3-2.*U2+U)*L*Slope(i,V)+(3.*U2-2.*U3)*(K[i+1].*V)+(U3-U2)*L*Slope(i+1,V); };
        At=FVector3f(float(Of(&FKey::X)),float(Of(&FKey::Y)),float(Of(&FKey::Z))); Turn=Of(&FKey::Turn); Bow=Of(&FKey::Bow);
    }
    void Throw(int Kind) { Toss=0.; How=Kind; Throws=Carry.At>.05?0:1; }      // with his left when there is something in his right
    static constexpr double Leaves=.22;                        // the ball leaves his hand
    // A star! The arm on its side shoots out to it, his fist closes, and yes: elbow down. Way: from his chest to the star, in his own space.
    double Snap=9.; int Arm=1; FVector3f Way=FVector3f(0.f,.8f,.6f);
    static constexpr double Snaps=.92;
    void Grab(FVector3f To)
    {
        if(Snap<.45 || Push.At>.2 || Pat.At>.2 || Toss<.6) return;
        Arm=Carry.At>.05 || To.X>0.f?0:1;                      // with the hand that is free
        const float Sg=Arm?-1.f:1.f; To=Unit(To);
        To.X=Sg*FMath::Clamp(Sg*To.X,.12f,.85f); To.Y=FMath::Max(To.Y,.30f); To.Z=FMath::Clamp(To.Z,.05f,.95f);
        Way=Unit(To); Snap=0.;
    }
    void Snatch(double Dt,FStance& S,FBody& Bones)
    {
        Snap+=Dt; if(Snap>=Snaps) return;
        static FStance Old, Plain; static FBody Tmp; static bool bRead=false; if(!bRead) { bRead=true; Read(EClip::Drive,0.,Plain); }
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=S.Turn[Place(Bone)]; T=T*Q; };
        const FVector3f X(1.f,0.f,0.f),Z(0.f,0.f,1.f); const float Sg=Arm?-1.f:1.f;
        struct FKey { double T,X,Y,Z,Turn,Bow; };
        const FKey K[]={{0.,6.,6.,-27.,0.,0.},{.13,Sg*Way.X*33.,Way.Y*33.,Way.Z*33.,8.,-5.},{.21,Sg*Way.X*30.,Way.Y*30.,Way.Z*31.,7.,-5.},{.36,9.,15.,17.,-3.,-3.},{.50,8.,16.,-6.,-6.,7.},{.64,8.,16.,-7.,-4.,5.},{Snaps,6.,6.,-27.,0.,0.}};
        constexpr int N=7; int i=0; while(i<N-2 && Snap>K[i+1].T) i++;
        const double L=K[i+1].T-K[i].T,U=FMath::Clamp((Snap-K[i].T)/L,0.,1.),U2=U*U,U3=U2*U;
        const auto Slope=[&](int j,double FKey::*V) { return j==0 || j==N-1?0.:(K[j+1].*V-K[j-1].*V)/(K[j+1].T-K[j-1].T); };
        const auto Of=[&](double FKey::*V) { return float((2.*U3-3.*U2+1.)*(K[i].*V)+(U3-2.*U2+U)*L*Slope(i,V)+(3.*U2-2.*U3)*(K[i+1].*V)+(U3-U2)*L*Slope(i+1,V)); };
        const float T=float(FMath::SmoothStep(0.,.10,Snap)*(1.-FMath::SmoothStep(.62,Snaps,Snap))), Turn=Of(&FKey::Turn)*-Sg*T, Bow=Of(&FKey::Bow)*T;
        By(B::Spine,About(Z,Turn*.4f)*About(X,-Bow*.5f)); By(B::Chest,About(Z,Turn*.6f)*About(X,-Bow*.5f)); By(B::Neck,About(Z,-Turn*.5f)); By(B::Head,About(Z,-Turn*.4f));
        Old=S; FSeated::All(S,Bones); Tmp=Bones;
        const int A=Arm?B::UarmR:B::UarmL,M=Arm?B::FarmR:B::FarmL,E=Arm?B::HandR:B::HandL;
        FSeated::Reach(S,Tmp,A,M,E,Tmp.P[A]+FVector3f(Sg*Of(&FKey::X),Of(&FKey::Y),Of(&FKey::Z)),FVector3f(Sg*.7f,-.35f,-.75f));
        // Open on its way, a fist from then on.
        const float Shut=float(FMath::SmoothStep(.12,.21,Snap)*(1.-FMath::SmoothStep(.70,Snaps,Snap)));
        const float Open=float(.85*FMath::SmoothStep(0.,.08,Snap)*(1.-FMath::SmoothStep(.60,Snaps,Snap)));
        for(int k=0;k<Kinds;k++) if(const int Bone=B::Keep[k].Bone; Finger(Bone,Arm)) S.Turn[k]=Nlerp(Nlerp(S.Turn[k],FQuat4f(0.f,0.f,0.f,1.f),Open),Plain.Turn[k],Shut);
        const int From=Arm?B::ClavR:B::ClavL;
        for(int k=0;k<Kinds;k++) if(const int Bone=B::Keep[k].Bone; Bone>=From && Bone<=E) S.Turn[k]=Nlerp(Old.Turn[k],S.Turn[k],T);
    }

    void Do(const FHandsWant& W,double Dt,FStance& S,FBody& Bones)
    {
        const FVector3f X(1.f,0.f,0.f),Z(0.f,0.f,1.f);
        const auto By=[&](FStance& St,int Bone,const FQuat4f& Q) { auto& T=St.Turn[Place(Bone)]; T=T*Q; };
        Toss+=Dt; Off=0.;
        Push.To(W.bPush && W.bFree?1.:0.,W.bPush?13.:10.,Dt);
        if(W.Holds!=EHolds::Nothing && Carry.At<.02) Has=W.Holds;
        const bool bCarries=W.Holds!=EHolds::Nothing && W.Holds==Has && W.bFree;
        Carry.To(bCarries?1.:0.,12.,Dt);
        for(int e=0;e<2;e++) if(W.bPush) { if(Push.At<.05) { Near[e]=FEase(); Near[e].At=W.Face[e]; } else Near[e].To(W.Face[e],22.,Dt); }
        if(W.bPush) { if(Push.At<.05) { High=FEase(); High.At=W.High; } else High.To(W.High,9.,Dt); }
        static FStance Old; static FBody Tmp;
        // ---- Both hands flat against what he pushes, his back behind it.
        if(Push.At>.002) {
            const float P=float(FMath::Clamp(Push.At,0.,1.)); Old=S;
            const double Low=FMath::Clamp(FMath::Max((66.-High.At)/26.,0.)+(FMath::Max(Near[0].At,Near[1].At)-31.)/18.,0.,1.);      // for a low or a slanting thing he has to bend
            By(S,B::Spine,About(X,-(7.+34.*Low)*P)); By(S,B::Chest,About(X,-(6.+26.*Low)*P)); By(S,B::Neck,About(X,(5.+22.*Low)*P)); By(S,B::Head,About(X,(5.+24.*Low)*P));
            FSeated::All(S,Bones); Tmp=Bones;
            for(int e=0;e<2;e++) {
                const float Sg=e?-1.f:1.f;
                const FVector3f F=Unit(FVector3f(-Sg*.18f,.22f,1.f)); FVector3f N(-Sg*.05f,1.f,-.05f); N=Unit((N-F*(N|F)));
                const FQuat4f Hand=FSeated::Aim(Fingers(e),Palm(e),F,N);
                const FVector3f Goal=FVector3f(Sg*14.5f,float(Near[e].At),float(High.At))-F*5.5f-N*2.2f;
                const float Miss=FSeated::Reach(S,Tmp,e?B::UarmR:B::UarmL,e?B::FarmR:B::FarmL,e?B::HandR:B::HandL,Goal,FVector3f(Sg*.8f,-.35f,-.6f));
                Off=FMath::Max(Off,double(Miss)); Hang(S,Tmp,e,Hand);
                for(int i=0;i<Kinds;i++) if(Finger(B::Keep[i].Bone,e)) S.Turn[i]=Nlerp(S.Turn[i],FQuat4f(0.f,0.f,0.f,1.f),.85f);
            }
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) S.Turn[i]=Nlerp(Old.Turn[i],S.Turn[i],P);
        }
        // ---- Stroking: his hand goes to and fro over it.
        Pat.To(W.bPat && W.bFree?1.:0.,W.bPat?8.:9.,Dt);
        if(W.bPat && Pat.At<.05) Strokes=bCarries || Carry.At>.05?0:1;
        if(W.bPat) { const float V[3]={W.bFlank && !Strokes?-W.Spot.X:W.Spot.X,W.Spot.Y,W.Spot.Z}; for(int i=0;i<3;i++) { if(Pat.At<.05) { Spot[i]=FEase(); Spot[i].At=V[i]; } else Spot[i].To(V[i],14.,Dt); } bFlank=W.bFlank; Rub+=Dt*6.2; }
        if(Pat.At>.002) {
            const float P=float(FMath::Clamp(Pat.At,0.,1.)); Old=S; const int e=Strokes; const float Sg=e?-1.f:1.f;
            const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL,From=e?B::ClavR:B::ClavL,Till=e?B::Pi2R:B::Pi2L;
            FVector3f To(float(Spot[0].At),float(Spot[1].At),float(Spot[2].At)); const float R=float(FMath::Sin(Rub));
            To=To+(bFlank?FVector3f(5.f*R,0.f,2.f*float(FMath::Cos(Rub))):FVector3f(1.5f*R,5.5f*R,-1.5f*R*R));
            // He leans over to it as far as he has to.
            FSeated::All(S,Bones); const double Short=(To-Bones.P[A]).Size()-35.f, Over=FMath::Clamp(Short*2.3,0.,34.)*P;
            By(S,B::Spine,About(X,-Over*.55)); By(S,B::Chest,About(X,-Over*.45)*About(Z,9.*Sg*P)); By(S,B::Neck,About(X,Over*.4)); By(S,B::Head,About(X,Over*.3));
            FSeated::All(S,Bones); Tmp=Bones;
            const FVector3f F=bFlank?Unit(FVector3f(-Sg*.25f,.2f,1.f)):Unit(FVector3f(-Sg*.15f,1.f,-.12f)); FVector3f N=bFlank?FVector3f(0.f,1.f,0.f):FVector3f(0.f,-.05f,-1.f); N=Unit(N-F*(N|F));
            const float Miss=FSeated::Reach(S,Tmp,A,M,E,To-F*6.f-N*2.2f,FVector3f(Sg*.8f,-.35f,-.45f)); Off=FMath::Max(Off,double(Miss)); Hang(S,Tmp,e,FSeated::Aim(Fingers(e),Palm(e),F,N));
            for(int i=0;i<Kinds;i++) if(Finger(B::Keep[i].Bone,e)) S.Turn[i]=Nlerp(S.Turn[i],FQuat4f(0.f,0.f,0.f,1.f),.8f);
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; K>=From && K<=Till) S.Turn[i]=Nlerp(Old.Turn[i],S.Turn[i],P);
        }
        // ---- In his right hand what he bought: up beside him, and to his mouth for a bite.
        if(Carry.At>.002) {
            const float C=float(FMath::Clamp(Carry.At,0.,1.)); Old=S; FSeated::All(S,Bones); Tmp=Bones;
            const FVector3f Rib=Bones.P[B::Chest];
            Bob.To(Rib.Z,17.,.45,Dt); if(bNew || FMath::Abs(Bob.At-Rib.Z)>9.) { Bob=FSway(); Bob.At=Rib.Z; }
            const double Eats=W.Bite<.62?FMath::SmoothStep(0.,.17,W.Bite)*(1.-FMath::SmoothStep(.34,.62,W.Bite)):0.;
            FVector3f To=Has==EHolds::String?FVector3f(-21.f,15.f,-5.f):Has==EHolds::Flat?FVector3f(-15.f,22.f,-6.f):Has==EHolds::Pan?FVector3f(-11.f,23.f,-9.f):FVector3f(-18.f,21.f,-13.f);
            // With a pan: a flick up out of his wrist, and he gives with it when it comes down.
            const float Flicks=Has!=EHolds::Pan?0.f:float((W.Flick<.34?FMath::Sin(PI*FMath::Sqrt(W.Flick/.34)):0.)-(W.Plop<.36?.45*FMath::Sin(PI*FMath::Sqrt(W.Plop/.36)):0.)); To.Z+=13.f*Flicks; To.Y+=3.f*Flicks;
            To=To+(FVector3f(-9.f,20.f,-9.f)-To)*float(Has==EHolds::Stick?Eats:0.); To=FVector3f(Rib.X+To.X,Rib.Y+To.Y,float(Bob.At)+To.Z);
            Gives.To(Has==EHolds::Flat?W.Out:0.,7.,Dt); if(Gives.At>.002) To=To+(FVector3f(-9.f,Rib.Y+35.f,FMath::Clamp(W.Up,Rib.Z-34.f,Rib.Z+34.f))-To)*float(Gives.At);
            FQuat4f Hand; FVector3f Wrist;
            if(Has==EHolds::Flat) {
                const FVector3f F=Unit(FVector3f(.35f,1.f,.1f)); FVector3f N(.1f,-.1f,1.f); N=Unit((N-F*(N|F)));
                Hand=FSeated::Aim(Fingers(1),Palm(1),F,N); Wrist=To-F*6.f-N*2.f;
            } else {
                static FStance Plain; static FBody Straight; Read(EClip::Drive,0.,Plain); FSeated::All(Plain,Straight);
                const auto G0=FSeated::Made(1);
                const FVector3f Up=Has==EHolds::Pan?Unit(FVector3f(.33f,1.f,.05f+.45f*Flicks)):Unit((FVector3f(-.10f,.14f,1.f)*float(1.-Eats)+FVector3f(.23f,-.26f,1.f)*float(Eats)));
                FVector3f Him=Has==EHolds::Pan?FVector3f(-1.f,-.30f,-.15f):FVector3f(.35f,-1.f,.1f); Him=Unit((Him-Up*(Him|Up)));
                const FQuat4f R=FSeated::Aim(G0.Thumb,Unit((G0.Him-G0.Thumb*(G0.Him|G0.Thumb))),Up,Him);
                Hand=R*Straight.G[B::HandR]; Wrist=To+R.RotateVector(Straight.P[B::HandR]-G0.At);
                for(int i=0;i<Kinds;i++) if(Finger(B::Keep[i].Bone,1)) S.Turn[i]=Plain.Turn[i];
            }
            FSeated::Reach(S,Tmp,B::UarmR,B::FarmR,B::HandR,Wrist,FVector3f(-.55f,-.5f,-.8f)); Hang(S,Tmp,1,Hand);
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; K>=B::ClavR && K<=B::Pi2R) S.Turn[i]=Nlerp(Old.Turn[i],S.Turn[i],C);
            if(Has==EHolds::Stick) { By(S,B::Neck,About(X,-5.*Eats)); By(S,B::Head,About(X,-6.*Eats)); }
            bNew=false;
        } else bNew=true;
        // ---- A wand in both hands, for a plane that has to see from far where he points.
        Wands.To(W.bWands && W.bFree?1.:0.,11.,Dt);
        if(W.bWands) for(int e=0;e<2;e++) for(int i=0;i<3;i++) { FEase &P=Way2[e*6+i],&Q=Way2[e*6+3+i]; if(Wands.At<.02) { P=Q=FEase(); P.At=W.Reach[e][i]; Q.At=W.Tip[e][i]; } else { P.To(W.Reach[e][i],13.,Dt); Q.To(W.Tip[e][i],13.,Dt); } }
        if(Wands.At>.002) {
            const float C=float(FMath::Clamp(Wands.At,0.,1.)); Old=S; FSeated::All(S,Bones); Tmp=Bones; static FStance Plain; static FBody Straight; static bool bMade=false; if(!bMade) { bMade=true; Read(EClip::Drive,0.,Plain); FSeated::All(Plain,Straight); }
            for(int e=0;e<2;e++) {
                const float Sg=e?-1.f:1.f; const int A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL; const auto G0=FSeated::Made(e);
                const FVector3f To(float(Way2[e*6].At),float(Way2[e*6+1].At),float(Way2[e*6+2].At)),Up=Unit(FVector3f(float(Way2[e*6+3].At),float(Way2[e*6+4].At),float(Way2[e*6+5].At))); FVector3f Him=-To; Him=Him-Up*(Him|Up); if(Him.Size()<4.f) Him=FVector3f(0.f,-1.f,.2f)-Up*(FVector3f(0.f,-1.f,.2f)|Up); Him=Unit(Him);
                const FQuat4f R=FSeated::Aim(G0.Thumb,Unit((G0.Him-G0.Thumb*(G0.Him|G0.Thumb))),Up,Him);
                FSeated::Reach(S,Tmp,A,M,E,Tmp.P[A]+To+R.RotateVector(Straight.P[E]-G0.At),FVector3f(Sg*.75f,-.45f,-.6f)); Hang(S,Tmp,e,R*Straight.G[E]);
                for(int i=0;i<Kinds;i++) if(Finger(B::Keep[i].Bone,e)) S.Turn[i]=Plain.Turn[i];
            }
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) S.Turn[i]=Nlerp(Old.Turn[i],S.Turn[i],C);
        }
        // ---- A throw: back, over his shoulder, and after it.
        const double Long=How==2?.62:.90;
        if(Toss<Long && W.bFree) {
            const float T=float(FMath::SmoothStep(0.,How==2?.13:.09,Toss)*(1.-FMath::SmoothStep(Long*.6,Long,Toss))); Old=S;
            FVector3f At; double Turn,Bow; Swing(Toss,How,At,Turn,Bow); if(!Throws) { At.X=-At.X; Turn=-Turn; }
            const auto Body=[&](FStance& St) { By(St,B::Spine,About(Z,Turn*.45)*About(X,-Bow*.5)); By(St,B::Chest,About(Z,Turn*.55)*About(X,-Bow*.5)); By(St,B::Neck,About(Z,-Turn*.45)); By(St,B::Head,About(Z,-Turn*.45)); };
            Body(S); FSeated::All(S,Bones); Tmp=Bones;
            if(!Throws) FSeated::Reach(S,Tmp,B::UarmL,B::FarmL,B::HandL,Tmp.P[B::UarmL]+At,FVector3f(.8f,-.45f,-.3f));
            else FSeated::Reach(S,Tmp,B::UarmR,B::FarmR,B::HandR,Tmp.P[B::UarmR]+At,FVector3f(-.8f,-.45f,-.3f));
            if(!Throws) {} else if(How) FSeated::Reach(S,Tmp,B::UarmL,B::FarmL,B::HandL,Tmp.P[B::UarmL]+FVector3f(-At.X,At.Y,At.Z),FVector3f(.8f,-.45f,-.3f));
            else By(S,B::UarmL,About(X,float(FMath::Sin(PI*FMath::Min(1.,Toss/.45)))*38.));       // the other arm ahead of him, against it
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (Throws && K>=B::ClavR && K<=B::HandR) || (K>=B::ClavL && K<=B::HandL)) S.Turn[i]=Nlerp(Old.Turn[i],S.Turn[i],T);
        }
        if(W.bFree) Snatch(Dt,S,Bones);
    }
    // Out of the water onto a quay, a boat, the side of a pool. Edge: how high it is above his feet, centimetres. As he comes up his
    // hands stay on it; below a high one he goes hand over hand; then a knee on it, and he steps onto it. X0, Y0: where he is, metres: over the edge he takes steps.
    FEase Climbs, Strides; double Brink=0., Hauls=0., WasX=0., WasY=0., Walked=0.;
    void Climb(bool bClimbs,double Edge,double X0,double Y0,double Dt,FStance& S,FBody& Bones)
    {
        Climbs.To(bClimbs?1.:0.,bClimbs?17.:14.,Dt); if(bClimbs) Brink=Edge; Hauls=Climbs.At<.02?0.:Hauls+Dt;
        const double Gone=bClimbs && Climbs.At>.02?FMath::Min(.2,FMath::Sqrt((X0-WasX)*(X0-WasX)+(Y0-WasY)*(Y0-WasY))):0.; WasX=X0; WasY=Y0;
        Strides.To(bClimbs && Dt>0.?FMath::Clamp(Gone/Dt/2.6,0.,1.):0.,20.,Dt); Walked=Climbs.At<.02?0.:Walked+Gone;
        if(Climbs.At<.004) return;
        const FVector3f X(1.f,0.f,0.f); static FStance Old; static FBody Tmp;
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=S.Turn[Place(Bone)]; T=T*Q; };
        const double C=FMath::Clamp(Climbs.At,0.,1.), Tall=FMath::SmoothStep(84.,165.,Brink), Round=Hauls*2.*PI*2.3, Low=1.-FMath::SmoothStep(30.,86.,Brink);
        const double Knee=Low*FMath::SmoothStep(1.,26.,Brink)*C, Bow=(1.-Tall)*FMath::SmoothStep(4.,40.,Brink)*C;
        By(B::ThighR,About(X,88.*Knee+(34.+26.*FMath::Sin(Round))*Tall*C+10.*Bow)); By(B::ShinR,About(X,-104.*Knee-(62.+30.*FMath::Sin(Round))*Tall*C-16.*Bow));
        By(B::ThighL,About(X,-10.*Knee+(34.-26.*FMath::Sin(Round))*Tall*C+6.*Bow)); By(B::ShinL,About(X,-12.*Knee-(62.-30.*FMath::Sin(Round))*Tall*C-14.*Bow));
        // He knelt with his right knee: his left leg goes first.
        const double Goes=Strides.At*C, Beat=Walked*2.*PI/1.5;
        By(B::ThighL,About(X,Goes*(8.+32.*FMath::Sin(Beat)))); By(B::ShinL,About(X,-Goes*(22.+26.*FMath::Cos(Beat))));
        By(B::ThighR,About(X,Goes*(8.-32.*FMath::Sin(Beat)))); By(B::ShinR,About(X,-Goes*(22.-26.*FMath::Cos(Beat))));
        By(B::UarmL,About(X,-Goes*24.*FMath::Sin(Beat))); By(B::UarmR,About(X,Goes*24.*FMath::Sin(Beat)));
        By(B::Spine,About(X,-20.*Bow-4.*Tall*C)); By(B::Chest,About(X,-14.*Bow)); By(B::Neck,About(X,10.*Bow+12.*Tall*C)); By(B::Head,About(X,10.*Bow+12.*Tall*C));
        const float W=float(C*FMath::SmoothStep(34.,62.,Brink)); if(W<.004f) return;
        Old=S; FSeated::All(S,Bones); Tmp=Bones; Off=0.;
        for(int e=0;e<2;e++) {
            const float Sg=e?-1.f:1.f, H=float(Tall);
            FVector3f F=Unit(FVector3f(-Sg*.22f,FMath::Lerp(1.f,.25f,H),FMath::Lerp(.0f,1.f,H))), N(0.f,FMath::Lerp(0.f,1.f,H),FMath::Lerp(-1.f,0.f,H)); N=Unit((N-F*(N|F)));
            const float Lies=float(FMath::Min(Brink,104.)), Walks=float(90.+13.*FMath::Cos(Round+(e?PI:0.)));
            const FVector3f Goal=FVector3f(Sg*17.f,float(FMath::Lerp(17.,27.,FMath::SmoothStep(25.,80.,Brink))),FMath::Lerp(Lies,Walks,H))-F*5.5f-N*2.2f;
            const float Miss=FSeated::Reach(S,Tmp,e?B::UarmR:B::UarmL,e?B::FarmR:B::FarmL,e?B::HandR:B::HandL,Goal,FVector3f(Sg*.75f,-.6f,.15f));
            Off=FMath::Max(Off,double(Miss)); Hang(S,Tmp,e,FSeated::Aim(Fingers(e),Palm(e),F,N));
            for(int i=0;i<Kinds;i++) if(Finger(B::Keep[i].Bone,e)) S.Turn[i]=Nlerp(S.Turn[i],FQuat4f(0.f,0.f,0.f,1.f),.85f);
        }
        for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; (K>=B::ClavL && K<=B::Pi2L) || (K>=B::ClavR && K<=B::Pi2R)) S.Turn[i]=Nlerp(Old.Turn[i],S.Turn[i],W);
    }
    // A stick in this hand, as the hand is drawn in the end.
    static void Stick(const FBody& Bones,int e,FVector3f& At,FVector3f& Up)
    {
        const int H=e?B::HandR:B::HandL; static FStance Plain; static FBody Straight; static bool bMade=false; if(!bMade) { bMade=true; Read(EClip::Drive,0.,Plain); FSeated::All(Plain,Straight); }
        const auto G0=FSeated::Made(e); const FQuat4f R=Bones.G[H]*Straight.G[H].Inverse(); Up=R.RotateVector(G0.Thumb); At=Bones.P[H]+R.RotateVector(G0.At-Straight.P[H]);
    }
    // From the hand as it is drawn in the end.
    void Held(const FBody& Bones)
    {
        const FQuat4f& G=Bones.G[B::HandR]; const FVector3f& P=Bones.P[B::HandR];
        if(Has==EHolds::Flat) { Axis=G.RotateVector(Palm(1)); Grip=P+G.RotateVector(Fingers(1))*6.f+Axis*2.f; return; }
        static FStance Plain; static FBody Straight; static bool bMade=false; if(!bMade) { bMade=true; Read(EClip::Drive,0.,Plain); FSeated::All(Plain,Straight); }
        const auto G0=FSeated::Made(1); const FQuat4f R=G*Straight.G[B::HandR].Inverse();
        Axis=R.RotateVector(G0.Thumb); Grip=P+R.RotateVector(G0.At-Straight.P[B::HandR]);
    }
    FVector3f Ball(const FBody& Bones) const { const int H=Throws?B::HandR:B::HandL; return Bones.P[H]+Bones.G[H].RotateVector(Fingers(Throws)*7.f+Palm(Throws)*5.f); }
};

// The other way round: what his right arm did, his left does.
inline void Mirror(FStance& S)
{
    for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; K>=B::ClavL && K<=B::Pi2L) {
        const int j=Place(K-B::ClavL+B::ClavR); const auto Flip=[](const FQuat4f& Q) { return FQuat4f(Q.X,-Q.Y,-Q.Z,Q.W); };
        const FQuat4f L=S.Turn[i]; S.Turn[i]=Flip(S.Turn[j]); S.Turn[j]=Flip(L);
    }
}
}
