// His hands on those of somebody else: what IslandDuo.h asks of him, put on his bones. Included after IslandGrijp.inl; IslandAlive.cpp
// plays it for himself and for whoever plays along, Tests/Duo.cpp counts it. Centimetres in the space of the mesh.
#pragma once

namespace alive
{
// Which movement is under it, and at which row. False: he goes on with his own (walking hand in hand; his feet in a piggyback).
bool Together(island::EDuo What,double T,bool bFirst,double Fly,EClip& Clip,double& Row)
{
    using island::EDuo; const auto At=[&](EClip X,double R) { Clip=X; Row=FMath::Max(0.,R); if(!Film(X).Loop) Row=FMath::Min(Row,double(Film(X).Frames-1)); return true; };
    switch(What) {
    case EDuo::Five: return At(EClip::Five,T*30.);
    case EDuo::Hug: return At(EClip::Hug,T*30.);
    case EDuo::Duet: return At(EClip::Duet,T*30.+(bFirst?0.:18.));            // a beat behind him who asked: so they sway the same way
    case EDuo::Selfie: return At(EClip::Selfie,T*30.);
    case EDuo::Swing: return bFirst?At(EClip::Shove,T*30.):false;
    case EDuo::Piggyback: return bFirst?false:At(EClip::Cling,T*30.);
    case EDuo::Ball: {
        if(bFirst) return T<.97?At(EClip::Toss,T*30.):At(EClip::Idle,T*30.);
        const double Comes=(island::duo::Leaves+Fly)*30.-10.;                  // he closes his hands at row 10
        return T*30.<Comes-2.?At(EClip::Idle,T*30.):At(EClip::Catch,T*30.-Comes); }
    default: return false;
    }
}

struct FDuoHands
{
    FEase On, Sinks, Bows, Nods, Tips, Back; island::duo::Hold Last; FVector3f Palm[2],Faces[2],Fingers[2]; bool bCarries=false;
    FQuat4f Way[2]; bool bWay[2]={false,false};                // which way round a hand goes from its movement to where it belongs: it keeps to that
    FEase Bend[2]; bool bBend[2]={false,false};                // and his elbow, which way round
    float Wrung[2]={0.f,0.f}; FEase Wring[2]; double Step=0.;                                  // how far a forearm is turned about itself: it goes on from there, never the other way round
    double Off=0.;                                             // how far a palm is from where it has to be, centimetres (for the test)

    static FVector3f Unit(FVector3f V) { V.Normalize(); return V; }
    // Before his feet are put down. In: from the world (metres) into the space of the mesh; To: the same for a direction.
    template<class FIn,class FTo> void Lean(island::EDuo What,const island::duo::Hold& H,bool bFirst,const FIn& In,const FTo& To,double Big,double Dt,FStance& S,FBody& Bones)
    {
        const bool bOn=What!=island::EDuo::None; Step=Dt; On.To(bOn?1.:0.,bOn?26.:11.,Dt); if(On.At<.004) { Back.At=Back.Speed=0.; return; }
        if(bOn) {
            Last=H; bCarries=What==island::EDuo::Piggyback && bFirst;
            for(int e=0;e<2;e++) if(H.firm[e]>.001) { Palm[e]=In(H.palm[e]); Faces[e]=Unit(To(H.faces[e])); Fingers[e]=Unit(To(H.fingers[e])); }
        }
        const FVector3f X(1.f,0.f,0.f),Y(0.f,1.f,0.f);
        const auto By=[&](int Bone,const FQuat4f& Q) { auto& T=S.Turn[Place(Bone)]; T=T*Q; };
        // Somebody on his back: bent forward, whether he stands or runs.
        Back.To(bCarries && bOn?1.:0.,8.,Dt);
        if(Back.At>.002) {
            const double K=Back.At; By(B::Spine,About(X,-13.*K)); By(B::Chest,About(X,-9.*K)); By(B::Neck,About(X,9.*K)); By(B::Head,About(X,10.*K));
        }
        Sinks.To(bOn?Last.sinks/Big*100.:0.,27.,Dt); Nods.To(bOn?Last.nods:0.,12.,Dt); Tips.To(bOn?Last.tips:0.,12.,Dt);
        if(Sinks.At>.05) S.Shift[B::Keep[Place(B::Pelvis)].Moves].Z-=float(Sinks.At);
        By(B::Neck,About(Y,Tips.At*.4)*About(X,-Nods.At*.4)); By(B::Head,About(Y,Tips.At*.6)*About(X,-Nods.At*.6));
        // As far as his arms are too short, his back goes after them: down, or ahead.
        FSeated::All(S,Bones); double Short=0.;
        for(int e=0;e<2;e++) if(Last.firm[e]>.001) Short=FMath::Max(Short,(double((Wrist(e)-Bones.P[e?B::UarmR:B::UarmL]).Size())-34.)*Last.firm[e]);
        Bows.To(bOn?FMath::Clamp(Short*2.4,0.,52.):0.,27.,Dt);
        if(Bows.At>.05) { By(B::Spine,About(X,-Bows.At*.5)); By(B::Chest,About(X,-Bows.At*.5)); By(B::Neck,About(X,Bows.At*.4)); By(B::Head,About(X,Bows.At*.35)); }
        FSeated::All(S,Bones);
    }
    // Where his wrist is when his palm is there.
    FVector3f Wrist(int e) const { return Palm[e]-Fingers[e]*7.f-Faces[e]*2.4f; }

    static void Moved(FBody& Bones,int First,int Last2,const FVector3f& From,const FQuat4f& Q,const FVector3f& To) { for(int i=First;i<=Last2;i++) { Bones.P[i]=To+Q.RotateVector(Bones.P[i]-From); Bones.G[i]=Q*Bones.G[i]; } }
    // After his feet are down, on the bones themselves.
    void Take(FBody& Bones)
    {
        Off=0.; if(On.At<.004) return;
        for(int e=0;e<2;e++) {
            const float W=float(FMath::Clamp(Last.firm[e]*FMath::Clamp(On.At,0.,1.),0.,1.)); if(W<.002f) { Wrung[e]=0.f; Wring[e]=FEase(); bWay[e]=bBend[e]=false; continue; }
            const float Sg=e?-1.f:1.f; const int C=e?B::ClavR:B::ClavL,A=e?B::UarmR:B::UarmL,M=e?B::FarmR:B::FarmL,E=e?B::HandR:B::HandL,End=e?B::Pi2R:B::Pi2L;
            const FVector3f F=Fingers[e]; FVector3f N=Unit(Faces[e]-F*(Faces[e]|F));
            FQuat4f Goes=FSeated::Aim(FHands::Fingers(e),FHands::Palm(e),F,N)*Bones.G[E].Inverse();
            if(bWay[e]?(Goes|Way[e])<0.f:Goes.W<0.f) Goes=FQuat4f(-Goes.X,-Goes.Y,-Goes.Z,-Goes.W);
            if(W>.998f && Goes.W<0.f) Goes=FQuat4f(-Goes.X,-Goes.Y,-Goes.Z,-Goes.W);       // as long as they hold on nothing shows of the way back: then it is the short one again, else his arm goes a whole turn round when they let go
            Way[e]=Goes; bWay[e]=true; FVector3f Spin(Goes.X,Goes.Y,Goes.Z); const float Far=2.f*FMath::Atan2(Spin.Size(),Goes.W); if(!Spin.Normalize()) Spin=FVector3f(0.f,0.f,1.f);
            const FQuat4f Hand=FQuat4f(Spin,Far*W)*Bones.G[E];
            const FVector3f Goal=Bones.P[E]+(Palm[e]-F*7.f-N*2.4f-Bones.P[E])*W;
            // His collarbone goes along a little.
            { const FQuat4f Q=FQuat4f::FindBetweenVectors(Bones.P[A]-Bones.P[C],Goal-Bones.P[C]); const FQuat4f Part=Nlerp(FQuat4f(0.f,0.f,0.f,1.f),Q,.16f*W); Moved(Bones,C,End,Bones.P[C],Part,Bones.P[C]); }
            const FVector3f P0=Bones.P[A],P1=Bones.P[M],P2=Bones.P[E]; const float L1=(P1-P0).Size(),L2=(P2-P1).Size();
            FVector3f D=Goal-P0; const float Wants=D.Size(),L=FMath::Clamp(Wants,FMath::Abs(L1-L2)+2.f,(L1+L2)*(1.f-.006f*W)); D=D*(1.f/FMath::Max(Wants,.001f)); Off=FMath::Max(Off,double(FMath::Max(0.f,Wants-L)*W));
            const float X=(L1*L1-L2*L2+L*L)/(2.f*L),H=FMath::Sqrt(FMath::Max(0.f,L1*L1-X*X));
            // The side that his elbow is on: from where it is to where it belongs.
            const auto& Points=Last.elbow[e]; FVector3f Now=P1-P0; Now=Now-D*(Now|D);
            FVector3f Pole=FVector3f(Sg*float(Points.x),float(Points.y),float(Points.z)); Pole=Unit(Pole-D*(Pole|D));
            {
                // Round the line from his shoulder to his hand, and always on the same way round.
                const float Bent=Now.Size(); double Round=Bend[e].At;
                if(Bent>1.2f) { Round=FMath::Atan2((Pole^Now)|D,Pole|Now); if(bBend[e]) Round-=6.283185307*FMath::FloorToInt((Round-Bend[e].At)/6.283185307+.5); }
                if(!bBend[e]) { Bend[e]=FEase(); Bend[e].At=Round; bBend[e]=true; } else Bend[e].To(Round,26.,Step);
                if(W>.998f) { const double Turns=6.283185307*FMath::FloorToInt(Bend[e].At/6.283185307+.5); Bend[e].At-=Turns; Round-=Turns; }
                // The looser the hand, the less his elbow lags behind his own movement: when it is free it is where it would have been.
                const double Own=FMath::Clamp(W/.2,0.,1.),At=Round+(Bend[e].At-Round)*Own*Own*(3.-2.*Own);
                Pole=FQuat4f(D,float(At*(1.-W))).RotateVector(Pole);
            }
            const FVector3f J=P0+D*X+Pole*H,T=P0+D*L;
            const FQuat4f Q1=FQuat4f::FindBetweenVectors(P1-P0,J-P0); Moved(Bones,A,End,P0,Q1,P0);
            const FQuat4f Q2=FQuat4f::FindBetweenVectors(Bones.P[E]-J,T-J); Moved(Bones,M,End,J,Q2,J);
            // Half of what his wrist has to turn about his arm is done by the arm itself.
            const FVector3f Arm=Unit(T-J); FQuat4f Left=Hand*Bones.G[M].Inverse(); if(Left.W<0.f) Left=FQuat4f(-Left.X,-Left.Y,-Left.Z,-Left.W);
            float Twist=2.f*FMath::Atan2(FVector3f(Left.X,Left.Y,Left.Z)|Arm,Left.W); const float Whole=6.2831853f;
            Twist-=Whole*float(FMath::FloorToInt(double((Twist-Wrung[e])/Whole+.5f))); Wrung[e]=Twist; Wring[e].To(double(FMath::Clamp(Twist*.55f,-1.2f,1.2f)*W),24.,Step);
            Bones.G[M]=FQuat4f(Arm,float(Wring[e].At))*Bones.G[M];
            Moved(Bones,E,End,Bones.P[E],Hand*Bones.G[E].Inverse(),T);
            // And his fingers: flat, or round something.
            const float Curl=float(Last.curl[e]);
            for(int i=0;i<Kinds;i++) if(const int K=B::Keep[i].Bone; FHands::Finger(K,e)) {
                const int Up2=B::Keep[i].Parent; const bool bThumb=K==(e?B::Th1R:B::Th1L) || K==(e?B::Th2R:B::Th2L);
                // About the line across his palm, towards what it looks at.
                const FVector3f Over=Unit(FHands::Fingers(e)^FHands::Palm(e)); const FQuat4f Bent(Over,float(FMath::DegreesToRadians(double((bThumb?26.f:80.f)*Curl))));
                const FQuat4f Was=Bones.G[Up2].Inverse()*Bones.G[K]; const FQuat4f G=Bones.G[Up2]*Nlerp(Was,Bent,W);
                Bones.P[K]=Bones.P[Up2]+Bones.G[Up2].RotateVector(Frame().Rest[K]-Frame().Rest[Up2]); Bones.G[K]=G;
            }
        }
    }
    void Forget() { bWay[0]=bWay[1]=bBend[0]=bBend[1]=false; Wrung[0]=Wrung[1]=0.f; On=Sinks=Bows=Nods=Tips=Back=FEase(); }
    FVector3f PalmOf(const FBody& Bones,int e) const { const int E=e?B::HandR:B::HandL; return Bones.P[E]+Bones.G[E].RotateVector(FHands::Fingers(e)*7.f+FHands::Palm(e)*2.4f); }
};

// Where somebody hangs on the back of a figure whose hips are drawn there, in the space of its mesh. Big: how many times as big as the other whoever hangs there is.
inline FVector3f OnBack(const FVector3f& Hips,float Big)
{
    static bool bKnown=false; static FVector3f Rest; static float Seat=0.f;
    if(!bKnown) { bKnown=true; static FStance S; static FBody Still; Read(EClip::Idle,0.,S); FSeated::All(S,Still); Rest=Still.P[B::Pelvis]; Read(EClip::Cling,0.,S); FSeated::All(S,Still); Seat=Still.P[B::Pelvis].Z; }
    const FVector3f Goes=Hips-Rest;
    return FVector3f(Goes.X*.8f,-16.5f+Goes.Y-5.f*(Big-1.f),Rest.Z+Goes.Z+4.f-Seat*Big);
}
}
