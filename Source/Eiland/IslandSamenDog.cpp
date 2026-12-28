// Playing together: the dog that goes with a friend. Where it is and what it feels like comes over the line; how its legs move is
// worked out here, by the same sums as for his own dog (IslandPaws.cpp), so that its paws stay where they are put down.
#include "IslandSamenGame.h"
#include "IslandBlokShow.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace samendog
{
constexpr int Wide=paws::BoneCount*3, Floats=Wide*4;
// What is told in one byte: how it goes (0 walks, 1 swims, 2 flies, 3 sits in his ride), and six things that it does or does not.
enum Way : int { AsWalks, AsSwims, AsFlies, AsRides };
enum Bit : int { OfSits=4, OfLies=8, OfWags=16, OfGlad=32, OfSill=64, OfBarks=128 };
void Feed(UTexture2D* Sheet,const float* Now,const float* Was)
{
    if(!Sheet || !Sheet->GetResource()) return;
    float* Copy=new float[size_t(Floats)*2];
    FMemory::Memcpy(Copy,Now,Floats*sizeof(float)); FMemory::Memcpy(Copy+Floats,Was,Floats*sizeof(float));
    auto* Part=new FUpdateTextureRegion2D(0,0,0,0,Wide,2);
    Sheet->UpdateTextureRegions(0,1,Part,Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
}
}
using namespace samendog;

// His own, for the others.
void AIslandPilot::SamenWalkies(samen::State& M) const
{
    const Pet& It=Game.pet;
    M.dog=samen::Dog();
    if(!It.Visible() || It.thrills || (M.flags&samen::Flag::Hides)) return;
    const bool In=It.ride>=0;
    if(In && (M.mode!=samen::Mode::Ride || It.ride!=int(Game.active))) return;
    const FVector Off=In?FVector(It.x,It.y,It.z):FVector(It.x-M.x,It.y-M.y,It.z-M.z);
    if(!In && Off.Size()>60.) return;
    M.dog.on=true; M.dog.x=Off.X; M.dog.y=Off.Y; M.dog.z=Off.Z; M.dog.yaw=It.yaw; M.dog.speed=It.speed;
    const int How=In || It.where==Pet::Where::Beside?AsRides:It.where==Pet::Where::Water?AsSwims:It.where==Pet::Where::Leaping || It.where==Pet::Where::Falling?AsFlies:AsWalks;
    if(How==AsRides && !In) { M.dog.on=false; return; }
    M.dog.doing=uint8(How|(It.mood.sit>.5?OfSits:0)|(It.mood.lie>.5?OfLies:0)|(It.mood.wag>.4?OfWags:0)|(It.mood.happy>.5?OfGlad:0)|(It.mood.sill>.5?OfSill:0)|(It.mood.bark>.05?OfBarks:0));
}

void AIslandPilot::SamenDog(FSamen& S,int Which,double Dt)
{
    auto& B=S.Buddies[Which]; auto& D=B.Dog; const auto& M=B.Raw;
    const bool Seen=B.bDrawn && B.bKnown && M.dog.on && B.Size>.5 && B.Far<130. && !bGarage && !bDress && !(SpelRides(Which) && Game.fair.mates[size_t(Which)].on==Park::Draak);      // in De Draak it sits behind him, and that goes far too fast to be told
    if(!Seen) {
        if(D.Body && D.bSeen) D.Body->SetVisibility(false);
        D.bSeen=false;
        return;
    }
    const int Breed=FMath::Clamp(int(B.Face.breed),0,Pet::Breeds-1), Collar=FMath::Clamp(int(B.Face.collar),0,Pet::Collars-1);
    if(!D.Bones) {
        D.Bones=TStrongObjectPtr<UTexture2D>(UTexture2D::CreateTransient(Wide,2,PF_A32B32G32R32F));
        if(!D.Bones) return;
        D.Bones->SRGB=false; D.Bones->Filter=TF_Nearest; D.Bones->NeverStream=true; D.Bones->AddressX=D.Bones->AddressY=TA_Clamp;
        D.Bones->UpdateResource();
    }
    const bool Blok=BlokShow->Mens(UIslandBlokShow::Honden+Which,FVector(M.dog.x,M.dog.y,M.dog.z)+((M.dog.doing&3)==AsRides?B.Place.GetLocation()*.01:FVector(M.x,M.y,M.z)));      // on the island of blocks it is made of blocks
    if(D.Breed!=Breed || D.bBlok!=Blok) {
        if(D.Body) { D.Body->DestroyComponent(); D.Body=nullptr; }
        const FString Name=FString(TEXT("SM_"))+ANSI_TO_TCHAR(paws::BreedId[Breed]);
        const FString Gewoon=FString::Printf(TEXT("/Game/Generated/Pet/Meshes/%s.%s"),*Name,*Name); auto* Blokken=Blok?UIslandBlokShow::Deel(*Gewoon,false):nullptr;
        D.Body=CastMesh(Blokken?*Blokken->GetPathName():*Gewoon,1,14000.f);
        D.bBlok=Blok; D.Breed=Breed; D.Collar=-1; D.bSeen=false;
        if(D.Body) {
            const float Row[]={.3f,1.f,0.f,1.f,0.f,1.f,0.f};
            for(int i=0;i<7;i++) D.Body->SetCustomDataValue(0,i,Row[i],i==6);
            for(int i=0;i<D.Body->GetNumMaterials();i++) if(auto* Coat=D.Body->CreateDynamicMaterialInstance(i)) Coat->SetTextureParameterValue(TEXT("Bones"),D.Bones.Get());
        }
    }
    if(!D.Body) return;
    if(D.Collar!=Collar) {
        D.Collar=Collar;
        const uint32 C=Dye(EDye::Collar,Collar);
        for(int i=0;i<D.Body->GetNumMaterials();i++) if(auto* Coat=::Cast<UMaterialInstanceDynamic>(D.Body->GetMaterial(i))) {
            Coat->SetVectorParameterValue(TEXT("TintA"),FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255))); Coat->SetScalarParameterValue(TEXT("Wet"),0.f);
        }
    }

    const int How=M.dog.doing&3;
    const bool In=How==AsRides && B.bRides;
    paws::Stance At; paws::Mood Wish;
    At.x=M.dog.x+(In?0.:M.x); At.y=M.dog.y+(In?0.:M.y); At.z=M.dog.z+(In?0.:M.z); At.yaw=M.dog.yaw; At.speed=M.dog.speed; At.flying=How==AsFlies; At.rides=In;
    const auto Does=[&](int Bit) { return M.dog.doing&Bit?1.:0.; };
    Wish.sit=Does(OfSits); Wish.lie=Does(OfLies); Wish.wag=Does(OfWags); Wish.happy=Does(OfGlad); Wish.sill=Does(OfSill); Wish.head=Wish.sill; Wish.swim=How==AsSwims?1.:0.; Wish.air=How==AsFlies?1.:0.; Wish.pant=.5; Wish.bark=Does(OfBarks)*.2;
    // It looks at him who looks.
    const Pose& Mine=Game.Player();
    if(!In && How==AsWalks && FMath::Square(Mine.x-At.x)+FMath::Square(Mine.y-At.y)<30.) { At.watching=true; At.lookX=Mine.x; At.lookY=Mine.y; At.lookZ=Mine.z+1.; }
    const FVector Here(At.x,At.y,At.z);
    const bool Moved=!D.bSeen || B.bLeapt || In!=D.bIn || FVector::Dist(Here,D.Stood)>2.2;
    if(!In && How==AsWalks) {
        // Its paws stand on the ground of this island.
        const double Soil=Game.pet.Sole(Game,At.x,At.y,At.z+.1), Want=FMath::Abs(Soil-At.z)<.4?Soil-At.z+RoadDeck.Rise(At.x,At.y,Soil):0.;
        D.Sole+=(Want-D.Sole)*(Moved || Dt<=0.?1.:1.-FMath::Exp(-Dt*20.));
    } else D.Sole*=FMath::Exp(-Dt*6.);
    if(!In) At.z+=D.Sole;
    if(Moved) D.Paws.Forget();
    D.Stood=Here; D.bIn=In;
    D.Paws.Step(At,Wish,Dt,[this](double X,double Y,double Z) { const double Soil=Game.pet.Sole(Game,X,Y,Z); return Soil+RoadDeck.Rise(X,Y,Soil); });
    float Row[Floats];
    D.Paws.Export(Row);
    if(Moved || D.Rows.Num()!=Floats) { D.Rows.SetNumUninitialized(Floats); FMemory::Memcpy(D.Rows.GetData(),Row,sizeof(Row)); }
    Feed(D.Bones.Get(),Row,D.Rows.GetData());
    FMemory::Memcpy(D.Rows.GetData(),Row,sizeof(Row));
    const FTransform Now=FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(0.,FMath::RadiansToDegrees(At.yaw),0.),FVector(At.x,At.y,At.z)*100.)*(In?B.Ride:Aan(FTransform::Identity,B.bDeck));
    const bool Shy=!In && InLens(AanM(FVector(At.x,At.y,At.z),B.bDeck),.6,.32,D.Body->IsVisible()?0.:.2);
    if(D.Body->IsVisible()==Shy) D.Body->SetVisibility(!Shy);
    D.Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{Moved?Now:D.Was},true,true,false);
    D.Was=Now; D.bSeen=true;
}

// Where the head is of the dog that he strokes: that of a friend.
bool AIslandPilot::SamenPats(FVector& Head) const
{
    const auto& C=Game.company; if(!Samen || C.pats<=.12 || C.patted<0 || C.patted>=samen::Most) return false;
    const auto& D=Samen->Buddies[C.patted].Dog; if(!D.bSeen) return false;
    const paws::V3 H=D.Paws.World(paws::Bone::Head,{0.,-.36,.80}); Head=FVector(H.x,H.y,H.z)*100.; return true;
}
