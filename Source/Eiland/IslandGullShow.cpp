// The gulls, drawn. Where they are and how they hold their wings is in IslandGull.cpp; here that goes to the card, the way his dog
// goes there (IslandPetShow.cpp): one small texture, two rows for every gull, this picture and the one before.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace gullshow
{
constexpr int Wide=Gulls::Bones*3, Each=Wide*4, High=Gulls::Count*2;
}

void AIslandPilot::AnimateGulls(double Dt)
{
    auto& S=GullShow; auto& Winged=Game.gulls;
    if(!bTest && bStory && !Winged.on) Winged.Settle(Game);
    if(!Winged.on || bGarage || Winged.place<0) { if(S.Body && S.bSeen) S.Body->SetVisibility(false); S.bSeen=false; S.Place=-1; S.Rose=Winged.rose; return; }
    if(!S.bTried) {
        S.bTried=true;
        S.Body=CastMesh(TEXT("/Game/Generated/Pet/Meshes/SM_pet_gull.SM_pet_gull"),Gulls::Count,16000.f);
        GullBones=UTexture2D::CreateTransient(gullshow::Wide,gullshow::High,PF_A32B32G32R32F);
        if(S.Body && GullBones) {
            GullBones->SRGB=false; GullBones->Filter=TF_Nearest; GullBones->NeverStream=true; GullBones->AddressX=GullBones->AddressY=TA_Clamp;
            GullBones->UpdateResource();
            for(int i=0;i<Gulls::Count;i++) {
                const float Row[7]={float(Winged.all[size_t(i)].luck),1.f,float(2*i),float(2*i+1),float(2*i),float(2*i+1),0.f};
                for(int d=0;d<7;d++) S.Body->SetCustomDataValue(i,d,Row[d],false);
            }
            S.Body->MarkRenderStateDirty();
            for(int m=0;m<S.Body->GetNumMaterials();m++) if(auto* Coat=S.Body->CreateDynamicMaterialInstance(m)) Coat->SetTextureParameterValue(TEXT("Bones"),GullBones);
        }
    }
    if(!S.Body || !GullBones || !GullBones->GetResource()) return;
    const bool New=S.Place!=Winged.place || S.Bent.Num()==0;
    S.Place=Winged.place;
    // Every even row is this picture, every odd one the picture before.
    if(S.Bent.Num()==0) S.Bent.SetNumZeroed(gullshow::Each*gullshow::High);
    S.Now.SetNum(Gulls::Count);
    for(int i=0;i<Gulls::Count;i++) {
        float* Row=S.Bent.GetData()+i*2*gullshow::Each;
        FMemory::Memcpy(Row+gullshow::Each,Row,gullshow::Each*sizeof(float));
        Winged.Bend(i,Row);
        if(New) FMemory::Memcpy(Row+gullshow::Each,Row,gullshow::Each*sizeof(float));
        const auto& B=Winged.all[size_t(i)];
        const bool Here=B.spot>=0 || B.mode!=Gulls::Mode::Stand;
        S.Now[i]=FTransform(FRotator(0.,-90.+FMath::RadiansToDegrees(B.yaw),0.),Here?FVector(B.x,B.y,B.z)*100.:FVector(0.,0.,-90000.),FVector(1.32+.14*(B.luck-.5)));
    }
    if(New) S.Was=S.Now;
    const int Size=S.Bent.Num();
    float* Copy=new float[size_t(Size)];
    FMemory::Memcpy(Copy,S.Bent.GetData(),Size*sizeof(float));
    auto* Part=new FUpdateTextureRegion2D(0,0,0,0,gullshow::Wide,gullshow::High);
    GullBones->UpdateTextureRegions(0,1,Part,gullshow::Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
    S.Body->BatchUpdateInstancesTransforms(0,S.Now,S.Was,true,true,true);
    S.Was=S.Now;
    if(!S.bSeen) { S.Body->SetVisibility(true); S.bSeen=true; }
    // They cry when they go up, and once more from above.
    S.Cry-=Dt;
    const auto Call=[&](double Gain,double Rate) {
        const FVector To=FVector(Winged.middleX,Winged.middleY,Winged.middleZ+4.)-Camera->GetComponentLocation()*.01;
        const double Far=To.Size();
        if(Far<90.) Sounds.Play(ESound::seagull,Gain/(1.+FMath::Square(Far/22.)),.7*FVector::DotProduct(To/FMath::Max(1.,Far),Camera->GetRightVector()),Rate);
    };
    if(Winged.rose!=S.Rose) { if(S.Cry<0.) { Call(.5,1.12); S.Cry=2.6; } }
    else if(S.Cry<0. && S.Cry>-1. ) { Call(.3,.94); S.Cry=-9.; }
    S.Rose=Winged.rose;
}
