// His dog, drawn. What it wants and where it goes is in IslandPet.cpp, where every bone is in IslandPaws.cpp. Here the bones go to
// the card: a small texture of two rows, this picture and the one before, so that the moving legs blur as they should. Its voice,
// the drops it shakes off, the hearts, its parachute, and its kennel, basket and bowl at the house are here too.
#include "IslandGame.h"
#include "IslandBlokShow.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/UObjectGlobals.h"

using namespace island;

namespace petshow
{
constexpr int Data=7;
constexpr int Wide=paws::BoneCount*3, Floats=Wide*4;
FString MeshOf(const char* Id) { const FString Name=FString(TEXT("SM_"))+ANSI_TO_TCHAR(Id); return FString::Printf(TEXT("/Game/Generated/Pet/Meshes/%s.%s"),*Name,*Name); }
// The colour of its coat, for the moment that it becomes a dog of blocks.
FLinearColor Vacht(int Breed) { static constexpr uint32 Kleur[6]={0xe2ab5c,0x9a5f34,0x8b95a6,0xf2efe8,0x5a3826,0xd9c3a2}; const uint32 C=Kleur[FMath::Clamp(Breed,0,5)]; return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
// The models look along +Y, the game along +X.
FTransform Put(const FVector& Metres,double Yaw,double Size=1.) { return FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(0.,FMath::RadiansToDegrees(Yaw),0.),Metres*100.,FVector(Size)); }
void Feed(UTexture2D* Sheet,const float* Now,const float* Was)
{
    if(!Sheet || !Sheet->GetResource()) return;
    float* Copy=new float[size_t(Floats)*2];
    FMemory::Memcpy(Copy,Now,Floats*sizeof(float)); FMemory::Memcpy(Copy+Floats,Was,Floats*sizeof(float));
    auto* Part=new FUpdateTextureRegion2D(0,0,0,0,Wide,2);
    Sheet->UpdateTextureRegions(0,1,Part,Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
}
}

// A thing that stands still or moves as a whole.
UInstancedStaticMeshComponent* AIslandPilot::PetThing(const char* Id,int Count,float Cull)
{
    auto* Body=CastMesh(*petshow::MeshOf(Id),Count,Cull);
    if(!Body) return nullptr;
    for(int i=0;i<Count;i++) { const float Row[petshow::Data]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<petshow::Data;d++) Body->SetCustomDataValue(i,d,Row[d],false); }
    Body->MarkRenderStateDirty();
    return Body;
}

// The dog of his choice. Another one is another mesh; the collar is only a colour.
bool AIslandPilot::DressPet()
{
    auto& S=PetShow; const Pet& Dog=Game.pet;
    const int Breed=FMath::Clamp(Dog.breed,0,Pet::Breeds-1), Collar=FMath::Clamp(Dog.collar,0,Pet::Collars-1);
    if(!PetBones) {
        PetBones=UTexture2D::CreateTransient(petshow::Wide,2,PF_A32B32G32R32F);
        if(!PetBones) return false;
        PetBones->SRGB=false; PetBones->Filter=TF_Nearest; PetBones->NeverStream=true; PetBones->AddressX=PetBones->AddressY=TA_Clamp;
        PetBones->UpdateResource();
    }
    const Pose Hier=Dog.World(Game); const bool Blok=!bDress && BlokShow->Mens(UIslandBlokShow::Honden+UIslandBlokShow::Zelf,FVector(Hier.x,Hier.y,Hier.z)),Wisselt=S.Body && S.bSeen && S.bBlok!=Blok;      // on the island of blocks it is a dog of blocks
    if(!S.Body || S.Breed!=Breed || S.bBlok!=Blok) {
        if(S.Body) { S.Body->SetVisibility(false); S.Body->DestroyComponent(); S.Body=nullptr; }
        const FString Gewoon=petshow::MeshOf(paws::BreedId[Breed]); auto* Blokken=Blok?UIslandBlokShow::Deel(*Gewoon,false):nullptr;
        S.Body=CastMesh(Blokken?*Blokken->GetPathName():*Gewoon,1,14000.f);
        S.Breed=Breed; S.bBlok=Blok; S.Collar=-1; S.bSeen=false; S.Wet=-1.;
        if(!S.Body) { S.bMissing=true; return false; }
        const float Row[petshow::Data]={.3f,1.f,0.f,1.f,0.f,1.f,0.f};
        for(int d=0;d<petshow::Data;d++) S.Body->SetCustomDataValue(0,d,Row[d],d==petshow::Data-1);
        for(int m=0;m<S.Body->GetNumMaterials();m++) if(auto* Coat=S.Body->CreateDynamicMaterialInstance(m)) Coat->SetTextureParameterValue(TEXT("Bones"),PetBones);
    }
    const bool Wetter=FMath::Abs(S.Wet-S.Soak)>.02;
    if(S.Collar!=Collar || Wetter) for(int m=0;m<S.Body->GetNumMaterials();m++) if(auto* Coat=::Cast<UMaterialInstanceDynamic>(S.Body->GetMaterial(m))) {
        const uint32 C=Dye(EDye::Collar,Collar);
        Coat->SetVectorParameterValue(TEXT("TintA"),FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)));
        Coat->SetScalarParameterValue(TEXT("Wet"),float(S.Soak));
    }
    S.Collar=Collar; if(Wetter) S.Wet=S.Soak;
    if(Wisselt) { const uint32 C=Dye(EDye::Collar,Collar); BlokShow->Wissel(FVector(Hier.x,Hier.y,Hier.z)*100.,.7,{petshow::Vacht(Breed),petshow::Vacht(Breed),FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)),petshow::Vacht(Breed)}); }
    return true;
}

// Its kennel by the front door, with the bowl, and the basket by his bed. And a ball that fits in its mouth.
void AIslandPilot::FurnishPet()
{
    auto& S=PetShow;
    if(S.bHome) return;
    S.bHome=true;
    const double X=HomeX+Pet::KennelX, Y=HomeY+Pet::KennelY, Z=Game.Stand(X,Y-1.,HomeZ+1.2);
    const auto Set=[&](const char* Id,double Px,double Py,double Pz,double Yaw) {
        auto* Body=PetThing(Id,1,16000.f);
        if(!Body) return;
        const FTransform At=petshow::Put(FVector(Px,Py,Pz),Yaw);
        Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{At},TArray<FTransform>{At},true,true,true);
        Body->SetVisibility(true);
    };
    Set("pet_kennel",X,Y-1.25,Z,Pet::KennelYaw);
    Game.walls.push_back({X,Y-1.25,.52,.66,Z+1.05,Z-1.});
    Set("pet_bowl",X+.95,Y-.65,Z,0.);
    Set("pet_basket",HomeX+Pet::BasketX,HomeY+Pet::BasketY,HomeZ+Pet::BasketZ,Pet::BasketYaw);
    Game.AddProp(Toy::Ball,HomeX-17.2,HomeY+3.4,0.,.24,-1,HomeZ);
}

// From his ears: softer further away, left or right of him.
void AIslandPilot::PetSound(ESound Which,double Gain,double Rate)
{
    const Pose At=Game.pet.World(Game);
    const FVector Eye=Camera->GetComponentLocation()*.01, To=FVector(At.x,At.y,At.z+.5)-Eye;
    const double Far=To.Size();
    if(Far>90.) return;
    const double Side=FVector::DotProduct(To/FMath::Max(1.,Far),Camera->GetRightVector());
    Sounds.Play(Which,Gain/(1.+FMath::Square(Far/14.)),.75*Side*FMath::Min(1.,Far/4.),Rate);
}

void AIslandPilot::AnimatePet(double Dt)
{
    auto& S=PetShow; auto& Dog=Game.pet;
    // Its kennel stands there from the start (made behind the curtain); from the moment the house is his, the dog is there too.
    // Every breed is in memory by then: FetchCast in IslandReady.cpp.
    if(!bTest && bStory) {
        FurnishPet();
        if(!S.Body && !S.bMissing && bWaking) DressPet();
        if(!Dog.on && Saga.Done(0)) {
            Dog.on=true; Dog.Settle(Game);
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_PET %hs at home"),paws::BreedId[FMath::Clamp(Dog.breed,0,Pet::Breeds-1)]);
        }
    }
    PetTalk(Dt);
    const bool Posing=bDress && Dog.on;
    // In the dressing room every breed has its whole coat ready: no dalmatian that gets its spots a moment later.
    if(Posing && (S.Fresh-=Dt)<=0.) {
        S.Fresh=8.;
        for(const char* Id:paws::BreedId) if(const auto* Mesh=LoadObject<UStaticMesh>(nullptr,*petshow::MeshOf(Id))) for(const FStaticMaterial& Slot:Mesh->GetStaticMaterials())
            if(Slot.MaterialInterface) Slot.MaterialInterface->SetForceMipLevelsToBeResident(true,true,10.f,0,true);
    } else if(!Posing) S.Fresh=0.;
    const bool Seen=Dog.on && !S.bMissing && !bGarage && (Posing || (Dog.Visible() && !Dog.unseen));
    if(!Seen) {
        if(S.Body && S.bSeen) S.Body->SetVisibility(false);
        if(S.Chute && S.Chute->IsVisible()) S.Chute->SetVisibility(false);
        if(Ster.Bowl && Ster.Bowl->IsVisible()) Ster.Bowl->SetVisibility(false);
        S.bSeen=false; S.Barks=Dog.barks; S.Splashes=Dog.splashes; S.Shakes=Dog.shakes; S.Coins=Dog.coins;
        PetHearts(Dt);
        return;
    }
    S.Soak=FMath::Max(Dog.wet,S.Soak-Dt*.05); if(Dog.where==Pet::Where::Water) S.Soak=1.; else if(Paws.now.shake>.5) S.Soak=FMath::Min(S.Soak,.45);
    if(!DressPet()) return;

    // ---- Where, and how.
    paws::Stance At=Dog.Shown(); paws::Mood Wish=Dog.mood;
    FTransform Under=FTransform::Identity;                   // of what it sits in
    if(Posing) {
        const FVector Base=Stage->GetRelativeLocation()*.01, Eye=Camera->GetComponentLocation()*.01;
        At=paws::Stance{}; Wish=paws::Mood{};
        At.x=Base.X-.55; At.y=Base.Y+.62; At.z=Base.Z+MirrorFloor*.01; At.yaw=PI+.42+(Wardrobe.Tab==4?.35*FMath::Sin(Wardrobe.Time*.6):0.)+Wardrobe.Turn*(Wardrobe.Tab==4?1.:0.);
        At.rides=true; At.watching=true; At.lookX=Eye.X; At.lookY=Eye.Y; At.lookZ=Eye.Z;
        const bool Here=Wardrobe.Tab==4;
        Wish.sit=Here && FMath::Fmod(Wardrobe.Time,9.)<5.5?0.:1.; Wish.wag=Here?1.:.5; Wish.pant=.6; Wish.happy=Wardrobe.Swap<1.2?1.:.35;
    } else if(Dog.thrills) {
        Under=FairSeat(island::Park::Draak,1);
        At=paws::Stance{}; At.rides=true; At.watching=true; At.lookX=9.; At.lookY=-1.2*FMath::Sin(Game.time*.7); At.lookZ=.7;
    } else if(Dog.aloft==1 || Dog.aloft==4 || Dog.aloft==5) {                 // beside him in the rocket, behind him on the sledge, on the other seat of ZOEF
        Under=Dog.aloft==1?RaketSeat(1):Dog.aloft==4?RuimteSeat(1):ZoefSeat(1-Game.werf.zwaai.place);
        At=paws::Stance{}; At.rides=true; At.watching=true; At.lookX=6.; At.lookY=1.6*FMath::Sin(Game.time*.5); At.lookZ=.8;
    } else if(Dog.aloft) { At.flying=Dog.aloft==2 || Dog.aloft==6 || Dog.mood.air>.5; At.pitch=Dog.pitch; At.bank=0.;
    } else if(Dog.ride>=0) {
        Under=Rides[Dog.ride]->GetComponentTransform();
        if(const FRig* R=RigOf(Dog.ride); R && R->Fork) Under=R->Root->GetComponentTransform();     // it leans with the motorbike
        if(Dog.ride==int(Game.active)) Under=RideBody();             // and goes along with the body in its springs, as he does
        if(Dog.ride==int(Game.active) && SeatDog(At.x,At.y,At.z,At.yaw)) Wish.sit=1.;               // on the seat beside him
    }
    else if(!At.rides && !At.flying && Dog.where!=Pet::Where::Water) {
        const double Rise=RoadDeck.Rise(At.x,At.y,At.z);
        S.Sole+=(Rise-S.Sole)*(Dt<=0. || !S.bSeen?1.:1.-FMath::Exp(-Dt*22.));
        At.z+=S.Sole;
    } else { S.Sole*=FMath::Exp(-Dt*6.); At.z+=S.Sole; }
    const int Space=Posing?-2:Dog.thrills?-3:Dog.aloft?-3-Dog.aloft:Dog.ride;
    FTransform Now=petshow::Put(FVector(At.x,At.y,At.z),At.yaw)*Under;
    if(Dog.aloft==2 || Dog.aloft==6) {                       // weightless it rolls about its own middle
        const FVector Mid=FVector(At.x,At.y,At.z+.38)*100.; const FQuat Roll(FVector(FMath::Cos(At.yaw),FMath::Sin(At.yaw),0.),Dog.bank); Now=Now*FTransform(-Mid)*FTransform(Roll,Mid);
    }
    Now=Aan(Now,Game.aboard);
    const bool Jumped=!S.bSeen || Space!=S.Space || FVector::DistSquared(Now.GetLocation(),S.Was.GetLocation())>FMath::Square(Dog.ride>=0 || Dog.thrills?900.:260.);
    if(!S.bSeen || FVector::Dist(FVector(At.x,At.y,At.z),S.Stood)>2.2 || (Space==-2)!=(S.Space==-2)) Paws.Forget();
    S.Stood=FVector(At.x,At.y,At.z);
    Paws.Step(At,Wish,Dt,[this](double X,double Y,double Z) {
        const double Soil=Game.pet.Sole(Game,X,Y,Z);
        return Soil+RoadDeck.Rise(X,Y,Soil);
    });
    float Row[petshow::Floats];
    Paws.Export(Row);
    if(Jumped || S.Rows.Num()!=petshow::Floats) { S.Rows.SetNumUninitialized(petshow::Floats); FMemory::Memcpy(S.Rows.GetData(),Row,sizeof(Row)); }
    petshow::Feed(PetBones,Row,S.Rows.GetData());
    FMemory::Memcpy(S.Rows.GetData(),Row,sizeof(Row));
    const bool bShy=Space==-1 && !Game.klein.on && InLens(FVector(At.x,At.y,At.z),.6,.32,S.Body->IsVisible()?0.:.2);       // right before the lens: not drawn for a moment
    if(S.Body->IsVisible()==bShy) S.Body->SetVisibility(!bShy);
    S.Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{Jumped?Now:S.Was},true,true,false);
    S.Was=Now; S.bSeen=true; S.Space=Space;

    // Its helmet of glass, up there: it goes where the head goes.
    if(Ster.Bowl) {
        const bool bOn=Dog.aloft && Dog.aloft<5 && !Posing && !bShy; if(Ster.Bowl->IsVisible()!=bOn) Ster.Bowl->SetVisibility(bOn);
        if(bOn) {
            const auto Part=[&](double Y,double Z) { const paws::V3 V=Paws.World(paws::Bone::Head,{0.,Y,Z}); return FVector(V.x,V.y,V.z); };
            const FVector Middle=Part(-.36,.67),Nose=Part(-.50,.67)-Middle,Top=Part(-.36,.80)-Middle; const FTransform Rest=petshow::Put(FVector(At.x,At.y,At.z),At.yaw)*Under;
            Ster.Bowl->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(Nose,Top).ToQuat(),Middle*100.)*Under*Rest.Inverse()*Now);
        }
    }
    // The place of its mouth, for the ball.
    if(Space==-1) {
        const paws::V3 M=Paws.World(paws::Bone::Jaw,{0.,-.452,.632});
        const double Dx=M.x-Dog.x, Dy=M.y-Dog.y, C=FMath::Cos(Dog.yaw), Sn=FMath::Sin(Dog.yaw);
        Dog.mouthX=Dx*C+Dy*Sn; Dog.mouthY=-Dx*Sn+Dy*C; Dog.mouthZ=M.z-Dog.z; Dog.mouthAge=0.;
    }
    // ---- Its little parachute: it opens above its back.
    if(Dog.opened>.02) {
        if(!S.Chute) S.Chute=PetThing("pet_chute",1,0.f);
        if(S.Chute) {
            const double K=FMath::SmoothStep(0.,1.,FMath::Min(1.,Dog.opened));
            const FTransform Round=Aan(FTransform(FRotator(4.*FMath::Sin(Game.time*1.1),FMath::RadiansToDegrees(At.yaw),5.*FMath::Sin(Game.time*.9+1.)),FVector(At.x,At.y,At.z+.46)*100.,FVector(.25+1.*K,.25+1.*K,.4+.75*K)),Game.aboard);
            if(!S.Chute->IsVisible()) { S.Chute->SetVisibility(true); S.ChuteWas=Round; PetSound(ESound::parachute_open,.16,1.5); }
            S.Chute->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Round},TArray<FTransform>{S.ChuteWas},true,true,false);
            S.ChuteWas=Round;
        }
    } else if(S.Chute && S.Chute->IsVisible()) S.Chute->SetVisibility(false);

    // ---- What can be heard and what flies about.
    const FVector Here(At.x,At.y,At.z);
    auto& R=Effects.Random;
    if(Dog.barks!=S.Barks) {
        if(Dog.barks%2==1 && !Posing) PetSound(ESound::dog_bark,.34,Dog.barkAt);
        S.Barks=Dog.barks;
    }
    if(Dog.splashes!=S.Splashes) {
        S.Splashes=Dog.splashes;
        PetSound(ESound::splash_small,.34,1.15);
        for(int i=0;i<18;i++) Effects.Emit(Here+FVector(R.FRandRange(-.35f,.35f),R.FRandRange(-.35f,.35f),.08),FVector(R.FRandRange(-1.6f,1.6f),R.FRandRange(-1.6f,1.6f),R.FRandRange(1.2f,3.4f)),FLinearColor(.9f,.97f,1.f,.7f),EIslandMask::Spray,.7,.14,.4,8.);
    }
    if(Dt>0. && Paws.now.shake>.35 && Space==-1) for(int i=0;i<3;i++) {
        const double A=R.FRandRange(0.f,6.283f), Up=R.FRandRange(.3f,.7f);
        Effects.Emit(Here+FVector(FMath::Cos(A)*.16,FMath::Sin(A)*.16,Up),FVector(FMath::Cos(A)*R.FRandRange(1.2f,3.2f),FMath::Sin(A)*R.FRandRange(1.2f,3.2f),R.FRandRange(.6f,2.2f)),FLinearColor(.86f,.95f,1.f,.8f),EIslandMask::Drop,.55,.028,.02,9.);
    }
    if(Dog.shakes!=S.Shakes) { S.Shakes=Dog.shakes; PetSound(ESound::splash_small,.16,1.7); }
    if(Dt>0. && Paws.now.dig>.6 && Space==-1 && R.FRand()<.6f) {
        const double C=FMath::Cos(At.yaw), Sn=FMath::Sin(At.yaw), Side=R.FRandRange(-.2f,.2f);
        Effects.Emit(Here+FVector(.28*C-Side*Sn,.28*Sn+Side*C,.05),FVector(-C*R.FRandRange(1.2f,2.6f)-Sn*Side*3.,-Sn*R.FRandRange(1.2f,2.6f)+C*Side*3.,R.FRandRange(1.4f,2.6f)),FLinearColor(.30f,.20f,.11f,.95f),EIslandMask::Core,.6,.035,.0,9.);
    }
    if(Dog.coins!=S.Coins) {
        S.Coins=Dog.coins;
        PetSound(ESound::coin_get,.4,1.); PetSound(ESound::magic_sparkle,.2,1.2);
        for(int i=0;i<14;i++) Effects.Emit(Here+FVector(.45*FMath::Cos(At.yaw),.45*FMath::Sin(At.yaw),.15),FVector(R.FRandRange(-1.f,1.f),R.FRandRange(-1.f,1.f),R.FRandRange(1.2f,2.8f)),FLinearColor(1.f,.80f,.20f,1.f),EIslandMask::Halo,.8,.05,.0,3.5);
    }
    // In the water: a small wave in front of it.
    if(Dt>0. && Dog.where==Pet::Where::Water && Dog.speed>.6 && Game.time>S.NextRing) {
        S.NextRing=Game.time+.16;
        Effects.Emit(Here+FVector(.30*FMath::Cos(At.yaw),.30*FMath::Sin(At.yaw),.02),FVector(R.FRandRange(-.2f,.2f),R.FRandRange(-.2f,.2f),.05),FLinearColor(.92f,.97f,1.f,.32f),EIslandMask::Foam,.9,.12,.32,0.);
    }
    if(Dog.hearts!=S.Hearts) {
        for(int n=FMath::Min(2,Dog.hearts-S.Hearts);n>0;n--) {
            auto& One=S.Rising[S.Next++%FPetShow::Most];
            const FVector Out=Under.TransformPosition(Here*100.)*.01;
            One.At=Out+FVector(R.FRandRange(-.16f,.16f),R.FRandRange(-.16f,.16f),.82); One.Age=0.; One.Lean=R.FRandRange(-14.f,14.f);
        }
        S.Hearts=Dog.hearts;
        PetSound(ESound::pop,.16,1.5);
    }
    PetHearts(Dt);
}

// What he has to know about it, each thing once, at the moment that it is so, and only when nobody else is talking.
void AIslandPilot::PetTalk(double Dt)
{
    auto& S=PetShow; const auto& Dog=Game.pet;
    if(!bStory || !Dog.on || InMenu() || Dt<=0.) return;
    const auto Say=[&](int Nth,const TCHAR* Key,const TCHAR* Words) {
        if(S.Told>>Nth&1u || S.Quiet>0. || Lore.WordsTime>0. || Lore.Banners.Num() || Contest.Active() || Game.call.stage>0 || Game.space.Busy() || Game.Hauled()) return;
        S.Told|=1u<<Nth; if(bPad && (Nth==1 || Nth==2)) return;      // "druk op E", "druk op X": those are keys of the keyboard
        S.Quiet=9.;
        SpeakUp(Who::None,Words,Key);
    };
    S.Quiet=FMath::Max(0.,S.Quiet-Dt); S.Ready+=Dt;
    const bool Walks=Game.active==Foot;
    if(!S.bNew && !Dog.met) S.bNew=true;
    if(S.bNew && Dog.met && Walks) {
        Say(0,TEXT("hond_hallo"),TEXT("Kijk! Dit is jouw hond. Hij gaat overal mee."));
        S.Near=Dog.strokable?S.Near+Dt:0.;
        if((S.Told&1u) && S.Near>.5) Say(1,TEXT("hond_aai"),TEXT("Druk op E. Dan kun je hem aaien."));
        const Pose& P=Game.Player();
        if((S.Told&2u) && FVector2D::Distance(FVector2D(P.x,P.y),FVector2D(Dog.x,Dog.y))>5.) Say(2,TEXT("hond_roep"),TEXT("Druk op X. Dan komt hij naar je toe."));
    }
    if(Dog.coins>0 && Dog.doing==Pet::Doing::Watch) Say(3,TEXT("hond_munt"),TEXT("Knap! Hij heeft een munt gevonden."));
    if(Dog.doing==Pet::Doing::Show) Say(4,TEXT("hond_ster"),TEXT("Hij ruikt een ster. Loop maar mee!"));
    if(Walks) for(const auto& F:Game.herds.flocks) if(F.awake && F.visitor>=0) {
        const auto& B=Game.herds.all[size_t(F.visitor)];
        if(FVector2D::Distance(FVector2D(B.x,B.y),FVector2D(Game.Player().x,Game.Player().y))<7.) Say(5,TEXT("dier_snuffel"),TEXT("Blijf maar stil staan. Het wil aan je snuffelen."));
    }
}

// Hearts that rise from where it is stroked: a pop, a sway, and gone.
void AIslandPilot::PetHearts(double Dt)
{
    auto& S=PetShow;
    bool Any=false;
    for(auto& One:S.Rising) { One.Age+=Dt; Any|=One.Age<FPetShow::Lasts; }
    if(!Any) { if(S.Heart && S.Heart->IsVisible()) S.Heart->SetVisibility(false); return; }
    if(!S.Heart) S.Heart=PetThing("pet_heart",FPetShow::Most,0.f);
    if(!S.Heart) return;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    TArray<FTransform> Now,Was;
    for(auto& One:S.Rising) {
        const double K=One.Age/FPetShow::Lasts;
        const double Size=K>=1.?0.:FMath::Min(1.,One.Age/.16)*(1.+.35*FMath::Exp(-One.Age*9.)*FMath::Sin(One.Age*26.))*FMath::Min(1.,(1.-K)*4.);
        const FVector At=One.At+FVector(.05*FMath::Sin(One.Age*4.+One.Lean),0.,.55*One.Age);
        const double Yaw=FMath::Atan2(Eye.Y-At.Y,Eye.X-At.X);
        Now.Add(FTransform(FRotator(0.,0.,One.Lean))*petshow::Put(At,Yaw,FMath::Max(.0001,Size)));
        Was.Add(One.Age<=Dt || K>=1.?Now.Last():One.Was);
        One.Was=Now.Last();
    }
    if(bVaart && Game.aboard) for(int k=0;k<Now.Num();k++) { Now[k]*=Vaart; Was[k]*=Vaart; }
    S.Heart->BatchUpdateInstancesTransforms(0,Now,Was,true,true,false);
    if(!S.Heart->IsVisible()) S.Heart->SetVisibility(true);
}
