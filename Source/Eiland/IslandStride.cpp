#include "IslandStride.h"
#include "IslandGame.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

struct FStrideProxy final : FAnimInstanceProxy
{
    explicit FStrideProxy(UAnimInstance* Owner) : FAnimInstanceProxy(Owner) {}
    enum { Idle, Walk, Jog, Jump, Fall, Land, Count };
    UAnimSequence* Clips[Count]{};
    double Times[Count]{}, Weights[Count]{};
    bool Ready=false;

    virtual void PreUpdate(UAnimInstance* Instance,float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Dt);
        auto* Pilot=Cast<AIslandPilot>(Instance->GetOwningActor());
        if(!Pilot || Pilot->Gaits.Num()!=Count) return;
        for(int i=0;i<Count;i++) {
            Clips[i]=Cast<UAnimSequence>(Pilot->Gaits[i]);
            if(!Clips[i]) return;
        }
        Ready=true;
        const auto& G=Pilot->Game;
        const auto& M=G.motion;
        const double Phase=FMath::Frac(M.stride);
        const double Up=FMath::SmoothStep(0.,.11,G.airTime);
        const double Apex=FMath::SmoothStep(.2,.41,G.airTime);
        const double Impact=FMath::SmoothStep(0.,.13,M.landing);
        const double Move=FMath::SmoothStep(.025,1.34,M.gait);
        const double Run=FMath::SmoothStep(1.85,4.35,M.gait);
        const double Grounded=(1.-Up)*(1.-Impact);
        Weights[Idle]=Grounded*(1.-Move);
        Weights[Walk]=Grounded*Move*(1.-Run);
        Weights[Jog]=Grounded*Move*Run;
        Weights[Jump]=Up*(1.-Apex);
        Weights[Fall]=Up*Apex;
        Weights[Land]=(1.-Up)*Impact;
        Times[Idle]=FMath::Fmod(G.time,double(Clips[Idle]->GetPlayLength()));
        for(int i:{Walk,Jog}) Times[i]=Phase*Clips[i]->GetPlayLength();
        Times[Jump]=FMath::Min(1.,G.airTime/.38)*Clips[Jump]->GetPlayLength();
        Times[Fall]=FMath::Fmod(G.airTime,double(Clips[Fall]->GetPlayLength()));
        Times[Land]=(1.-M.landing/.28)*Clips[Land]->GetPlayLength();
    }

    virtual bool Evaluate(FPoseContext& Output) override
    {
        Output.ResetToRefPose();
        if(!Ready) return true;
        FAnimationPoseData Result(Output);
        double Sum=0.;
        for(int i=0;i<Count;i++) {
            if(Weights[i]<.001) continue;
            const FAnimExtractContext At(Times[i],false,{},i<=Jog || i==Fall);
            if(Sum==0.) Clips[i]->GetAnimationPose(Result,At);
            else {
                FPoseContext Sample(Output);
                Sample.ResetToRefPose();
                FAnimationPoseData Layer(Sample);
                Clips[i]->GetAnimationPose(Layer,At);
                FAnimationRuntime::BlendTwoPosesTogetherInPlace(Result,Layer,float(Sum/(Sum+Weights[i])));
            }
            Sum+=Weights[i];
        }
        return true;
    }
};

FAnimInstanceProxy* UIslandStride::CreateAnimInstanceProxy() {return new FStrideProxy(this);}
void UIslandStride::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) {delete Proxy;}
