#include "IslandGame.h"
#include "IslandTochtKern.h"
#include "IslandBiomes.h"
#include "IslandHavens.h"
#include "IslandHamlets.h"
#include "IslandLagune.h"
#include "IslandRegenboog.h"
#include "IslandKoepel.h"
#include "IslandKade.h"
#include "IslandHof.h"
#include "IslandHamletSpel.h"
#include "IslandLines.h"
#include "IslandFlank.h"
#include "IslandLavaStroom.h"
#include "IslandRail.h"
#include "IslandStride.h"
#include "IslandBurgersFront.h"
#include "Animation/AnimationAsset.h"
#include "Async/ParallelFor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "Algo/Reverse.h"
#include "IslandInside.h"
#include "IslandFittings.h"
#include "IslandThuis.h"
#include "IslandAlbum.h"
#include "IslandSolid.h"
#if __has_include("IslandHouse.inl")
#include "IslandHouse.inl"
#endif
#if __has_include("IslandShip.inl")
#include "IslandShip.inl"
#endif
#if __has_include("IslandSpace.inl")
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandBoor.inl"
#endif

class UTexture2D;
UStaticMesh* FlowerBed(bool Poppies);      // IslandBloom.cpp
UTexture2D* FlowerPaints();
using namespace island;
namespace
{
constexpr int White=0xe7e6df, Grey=0x82878b, Ink=0x15191e, Road=0x49515e, Black=0x080c12;
constexpr int Orange=0xba411b, Yellow=0xe9a323, Teal=0x2b4946, Blue=0x3c505e, Pane=0x243b4a;
constexpr int Red=0xe13b3a, Wood=0xbe814a;
constexpr int Runway=0x36393d,Concrete=0x626568,Hangar=0x878b8e,Sea=0x0f3758;
constexpr int Facade=0x100100;
constexpr int Candy=0x7e0000;      // sixteen kinds of striped canvas: round ones, and from 8 on straight ones
// Colour numbers that name a textured skin (see the list in the builder).
constexpr int Cobbles=0x857c6e,Flags=0x93918b,Ashlar=0xa7a298,Boards=0xe9e1cd,BoardsBlue=0x4f7f9f,BoardsGreen=0x5f8f6a,BoardsRed=0xa52820,
              Gravel=0x8f897e,Dirt=0x8b7350,Brick=0xb89a5c,Thatch=0x8f7a50,Straw=0xd0a840,Snowy=0xf2f6fb,Cliffs=0x8a6a55,Ochre=0xd9a860;
enum Shape { Box, Sphere, Cylinder, Cone, Barrier, Rock, Shrub, Grass, Lamppost, Boulder, PalmTree, ShapeCount };
const TCHAR* Models[]={TEXT("concrete_road_barrier"),TEXT("coast_rocks_03"),TEXT("shrub_02"),TEXT("grass_medium_01"),TEXT("street_lamp_02"),TEXT("rock_09")};
UMaterialInterface* MaterialNamed(const FString& Name)
{
    return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Island/M_%s.M_%s"),*Name,*Name));
}
// Ask only for parts exported by the converter. A missing declared part is a
// packaging error, even if the body alone would have been usable.
UStaticMesh* VehiclePart(const FString& Id,const TCHAR* Suffix)
{
    static const TSet<FString> Parts={
#if __has_include("Mine/IslandParts.inl")
#include "Mine/IslandParts.inl"
#else
#include "IslandParts.inl"
#endif
    };
    const FString Name=TEXT("SM_")+Id+Suffix;
    if(*Suffix && !Parts.Contains(Name)) return nullptr;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Mods/%s/%s.%s"),*Id,*Name,*Name));
    if(!Mesh || !Mesh->GetBoundingBox().IsValid || Mesh->GetBoundingBox().GetExtent().IsNearlyZero())
        UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_INVALID_MESH %s"),*Name);
    return Mesh;
}
// Does this part of an imported model take the colour he picks? Plain paint has it in its name. A livery has a mask in
// its picture (Tools/Mods/livery.py) and is recognised by the material it wears.
bool TakesPaint(const UMeshComponent* Shape,int Slot,const FString& Name)
{
    if(Name.StartsWith(TEXT("Paint2"))) return false;
    if(Name.StartsWith(TEXT("Paint"))) return true;
    const UMaterialInterface* Worn=Shape->GetMaterial(Slot);
    const UMaterial* Base=Worn?Worn->GetMaterial():nullptr;
    return Base && Base->GetName()==TEXT("M_ModPaintMap");
}
// Colours that stand for the painted ground of the cities (IslandStreets.inl).
#include "IslandPlan.inl"
FLinearColor Pigment(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
FVector Point(double X,double Y,double Z) { return FVector(X,Y,Z)*100.; }
}

#define GEVEL_TAKEN
namespace gevel { struct FShape; struct FTaken { const FShape* Shape; double X,Y; }; }        // FTaken: a building that stands already, and where
class FIslandBuilder
{
    AIslandPilot* Pawn;
    UStaticMesh* Meshes[ShapeCount]{};
    TMap<int,UMaterialInterface*> Finishes;
    // Plants wait here until everything else stands.
    struct FSapling { double X,Y,H,Turn; bool Collider; int Kind; bool bPaved=false; };
    struct FSeed { int Type; FVector At,Size; FRotator Rot; bool bWild, bWeak; };
    TArray<FSapling> Saplings;
    TArray<FSeed> Seeds;
    // Dino-eiland (IslandDino.inl): its own models, its own trees, its fires.
    struct FDinoTree { const TCHAR *Id,*Other; double X,Y,Size,Turn; bool bOther; double High; };
    TArray<FDinoTree> DinoTrees; TArray<FVector> Flames,Puddles; TMap<FString,UInstancedStaticMeshComponent*> Relics;
    UInstancedStaticMeshComponent* Relic(const TCHAR* Name,const FTransform& At,float Cull);
    void Dinoland();
    void DinoGreen();
    void DinoFalls();
    void LavaWeg(); void LavaStroom(); void LavaMeer();                   // the streams of lava on the volcano (IslandLavaStroom.inl)
    void Waterkraag(const FVector& Brim,double R,double Down);      // water that falls from the brim of a bowl (there too)
    // The library models in use, one instanced component each.
    struct FStock { UInstancedStaticMeshComponent* Group=nullptr; FVector Lo=FVector::ZeroVector,Hi=FVector::ZeroVector; const struct FRoof* Shape=nullptr; FTransform Own; };       // Own: how a stand-in stands in for it (StandIn)
    // The highest standing place of every large building: a flat deck, or the top of its last block.
    struct FTop { FVector At; double Half; bool bFlat; };
    TArray<FTop> Tops;
    uint32 Nudge=0;
    TMap<FString,TSharedRef<FStock>> Depot;
    TMap<FName,UMaterialInterface*> Wardrobe;
    UStaticMesh* Posies[2]={};      // the two patches of flowers (IslandBloom.cpp)
    UMaterialInterface* Paint;
    UMaterialInterface* Matt;
    UMaterialInterface* Light;
    TMap<int,UMaterialInstanceDynamic*> Materials;
    TMap<int,UInstancedStaticMeshComponent*> Groups;
    FRandomStream Random{7453};
public:
    explicit FIslandBuilder(AIslandPilot* P) : Pawn(P)
    {
        Meshes[Box]=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Meshes[Sphere]=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Meshes[Cylinder]=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Meshes[Cone]=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        for(int i=Barrier;i<PalmTree;i++) {
            const TCHAR* Name=Models[i-Barrier];
            Meshes[i]=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Scenery/%s.%s"),Name,Name));
            Finishes.Add(i,MaterialNamed(Name));
        }
        Finishes.Add(Boulder,MaterialNamed(TEXT("Limestone")));
        Meshes[PalmTree]=AIslandPilot::LandModel(TEXT("Coconut"));
        if(!Meshes[PalmTree]) Meshes[PalmTree]=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Island/Scenery/SM_Coconut.SM_Coconut"));
        for(int i=0;i<6;i++) Finishes.Add(Facade+i,MaterialNamed(FString::Printf(TEXT("Block%d"),i)));
        Finishes.Add(Road,MaterialNamed(TEXT("Avenue")));
        Finishes.Add(Runway,MaterialNamed(TEXT("Tarmac")));
        Finishes.Add(Concrete,MaterialNamed(TEXT("Slab")));
        Finishes.Add(Hangar,MaterialNamed(TEXT("Hangar")));
        // Colours that stand for a real material: every plain shape in them wears it.
        const struct { int Tint; const TCHAR* Skin; } Skins[]={
            {0x93918a,TEXT("Paving")},{0x7b766b,TEXT("Paving")},{0x888a83,TEXT("Paving")},{0x857c6d,TEXT("Cobble")},{Cobbles,TEXT("Cobble")},{Flags,TEXT("Paving")},
            {0x9a968c,TEXT("Rubble")},{0x86827a,TEXT("Ashlar")},{0xa7a297,TEXT("Ashlar")},{Ashlar,TEXT("Ashlar")},{0x8a4b32,TEXT("BrickRed")},{0x855844,TEXT("BrickRed")},
            {0xb4372d,TEXT("RoofClay")},{0x8a3a2a,TEXT("RoofClayDark")},{0xc2552d,TEXT("RoofClay")},{0x39434f,TEXT("RoofSlate")},{0x443832,TEXT("RoofSlate")},
            {0x8a5a33,TEXT("Timber")},{0x8c6c4a,TEXT("Timber")},{0x8c7862,TEXT("Timber")},{0xa29680,TEXT("Timber")},{Wood,TEXT("Timber")},{0x976342,TEXT("Timber")},{0x6b4423,TEXT("TimberDark")},{0x5a3a20,TEXT("TimberDark")},
            {0xe6dcc6,TEXT("Plaster")},{0xf1ead6,TEXT("Plaster")},{0x918675,TEXT("BrickBuff")},{0xa5281f,TEXT("PlanksRed")},{Boards,TEXT("PlanksCream")},{BoardsBlue,TEXT("PlanksBlue")},{BoardsGreen,TEXT("PlanksGreen")},{BoardsRed,TEXT("PlanksRed")},
            {0xb59a6a,TEXT("Path")},{0xa39a8b,TEXT("Path")},{0x8f897d,TEXT("Gravel")},{Gravel,TEXT("Gravel")},{Dirt,TEXT("Soil")},{Brick,TEXT("BrickYellow")},{Thatch,TEXT("Thatch")},{Straw,TEXT("Wheat")},{Snowy,TEXT("Snow")},{Cliffs,TEXT("Cliff")},{Ochre,TEXT("Ochre")}};
        for(const auto& Each:Skins)
            Finishes.Add(Each.Tint,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Island/Skins/M_%s.M_%s"),Each.Skin,Each.Skin)));
        // The dusty lanes and the street of Goudstad: in the blue shade of the rocks the plain soil was as grey as gravel.
        if(auto* Soil=Finishes.FindRef(Dirt)) { auto* Dust=UMaterialInstanceDynamic::Create(Soil,Pawn); Dust->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1.62f,1.12f,.72f)); Finishes.Add(Dirt,Dust); }
        if(auto* Ice=MaterialNamed(TEXT("Ice"))) Finishes.Add(0xd9ecf7,Ice);
        for(int Water:{0x2f7fb5,0x3f9fd6}) if(auto* Pond=MaterialNamed(TEXT("Pool"))) Finishes.Add(Water,Pond);
        if(auto* Fire=MaterialNamed(TEXT("Lava"))) {
            Finishes.Add(0xff4a0a,Fire);
            auto* Lake=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Lavameer.M_Lavameer")); Finishes.Add(0xff4a0b,Lake?Lake:Fire);      // the lake in the crater
        }
        // Candy stripes for tents, parasols and the rides at the fair: round ones first, then straight.
        const int Sweets[]={0xd8281f,0x1f63d8,0xf2b81e,0x1f9d4d,0xe8559a,0x7a3fc4,0xf2711c,0x17a3b8};
        for(int i=0;i<16;i++) if(auto* Cloth=MaterialNamed(TEXT("Stripe"))) {
            auto* M=UMaterialInstanceDynamic::Create(Cloth,Pawn);
            M->SetVectorParameterValue(TEXT("Tint"),Pigment(Sweets[i%8]));
            if(i>7) { M->SetScalarParameterValue(TEXT("Straight"),1.f); M->SetScalarParameterValue(TEXT("Count"),6.f); }
            Finishes.Add(Candy+i,M);
        }
        Finishes.Add(Sea,MaterialNamed(TEXT("Sea")));
        // The streets, pavements and squares of the cities paint themselves from their place on the map.
        const auto Ground_=[](const FString& Name) { return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Island/Stad/%s.%s"),*Name,*Name)); };
        for(int i=0;i<5;i++) Finishes.Add(stad::Slabs+i,Ground_(FString::Printf(TEXT("MI_StadStoep%d"),i)));
        for(int i=0;i<4;i++) Finishes.Add(stad::Squares+i,Ground_(FString::Printf(TEXT("MI_StadPlein%d"),i)));
        Finishes.Add(plekveld::Pitch,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Plek/M_PlekVeld.M_PlekVeld")));
        Finishes.Add(plekveld::Square,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Stadion/M_StadionPlein.M_StadionPlein"),nullptr,LOAD_NoWarn|LOAD_Quiet));
        for(int i=0;i<6;i++) { static const TCHAR* const Kinds[]={TEXT("Plaat"),TEXT("Baan0"),TEXT("Baan1"),TEXT("Taxi"),TEXT("Kade"),TEXT("Hof")}; Finishes.Add(werfgrond::Plaat+i,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Werf/MI_WerfGrond%s.MI_WerfGrond%s"),Kinds[i],Kinds[i]))); }
        Finishes.Add(stad::Asphalt,Ground_(TEXT("M_StadStraat")));
        Finishes.Add(stad::Mown,Ground_(TEXT("M_StadGras")));
        if(auto* Country=Ground_(TEXT("M_StadWeg"))) Finishes.Add(Road,Country);
        Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Paint.M_Paint"));
        Matt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Coat.M_Coat"));
        Light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Light.M_Light"));
        // What nothing in the world happens to wear went out with the rubbish, and was read from the disk again by the next builder, in the middle of play.
        static TWeakObjectPtr<AIslandPilot> Kept;
        if(Kept.Get()!=P) { Kept=P; for(auto* Each:Meshes) if(Each) P->Cupboard.AddUnique(Each); for(const auto& Each:Finishes) if(Each.Value) P->Cupboard.AddUnique(Each.Value); }
    }

    template<class T> T* Part(USceneComponent* Parent=nullptr)
    {
        T* Item=NewObject<T>(Pawn);
        Item->SetupAttachment(Parent?Parent:Pawn->GetRootComponent());
        Item->SetMobility(EComponentMobility::Movable);
        Item->RegisterComponent();
        return Item;
    }
    UMaterialInstanceDynamic* Color(int C,bool Lit=true,bool Fixed=false)
    {
        const bool Glassy=C==Pane || C==0x122632 || C==0x172b3b || C==0x3e505b || C==0x384f58 || C==0x2a3c45;
        const int Key=C+(Lit?0:1<<24)+(Fixed?1<<25:0);
        if (auto* Cached=Materials.Find(Key)) return *Cached;
        auto* M=UMaterialInstanceDynamic::Create(Lit?(Fixed?(Glassy?MaterialNamed(TEXT("Pane")):Matt):Paint):(Fixed?MaterialNamed(TEXT("Bulb")):Light),Pawn);
        if (M) {
            M->SetVectorParameterValue(TEXT("Tint"),Pigment(C)*(Lit?1.f:Fixed?1.f:2.1f));
            if(!Lit && Fixed) { M->SetScalarParameterValue(TEXT("Day"),1.5f); M->SetScalarParameterValue(TEXT("Dark"),9.f); }
            if(Lit && Fixed && Glassy) M->SetScalarParameterValue(TEXT("Share"),.6f);
            if (Lit && (C==Pane || C==0x122632 || C==0x172b3b)) M->SetScalarParameterValue(TEXT("Roughness"),.16f);
        }
        Materials.Add(Key,M);
        return M;
    }
    // Batch the repeated scenery. Only moving parts need individual components.
    void Put(Shape Type,int C,FVector At,FVector Size,FRotator Rot=FRotator::ZeroRotator,bool Lit=true)
    {
        if(bDry) return;
        if((Type==Rock || Type==Shrub || Type==Grass || Type==PalmTree) && (InPark(At.X,At.Y) || (!bPlanting && Cleared(At.X,At.Y)))) return;
        // What lies a hand high on the ground is stood on and not waded through: roads, and the stone of pavements and squares.
        const double Proud=At.Z+Size.Z*.5-Terrain(At.X,At.Y);
        const bool Lane=Type==Box && (C==Road || C==Runway || C==Dirt || werfgrond::Is(C));
        const bool Slab=Type==Box && Lit && !bTaking && Size.Z<=.6 && FMath::Min(Size.X,Size.Y)>1.4 && Size.X*Size.Y>6. && FMath::Abs(Rot.Pitch)+FMath::Abs(Rot.Roll)<5. && Proud>.0 && Proud<.42;
        if(Lane || Slab) Pawn->RoadDeck.Add(At,Size,Rot);
        if(Lane) { Ways.Add(At,Size,Rot); Mark(At.X,At.Y,Size.X*.5,Size.Y*.5,Rot.Yaw,4); }
        if(Type==Lamppost) {
            const FVector Head=At+FVector(FMath::Cos(FMath::DegreesToRadians(Rot.Yaw)),FMath::Sin(FMath::DegreesToRadians(Rot.Yaw)),0.)*.2;
            Lantern(Head-FVector(0.,0.,.2),FLinearColor(1.f,.72f,.4f),480.,.42);
        }
        if(Type==Shrub || Type==Grass || Type==PalmTree || Type==Rock) { Seeds.Add({Type,At,Size,Rot,!bPlanting,bTaking}); return; }
        // What lies on the ground keeps plants away: roads keep trees off, any floor keeps grass off.
        if(Type==Box || Type==Cylinder) {
            const bool Way=C==Road || C==Runway || C==Dirt || C==Cobbles || C==0x857c6d || C==0xb59a6a || werfgrond::Is(C);
            const double Land=Terrain(At.X,At.Y);
            // The marks are squares of two metres, so a floor needs a metre on every side to keep all its grass off.
            if((Way || Size.X*Size.Y>1.2) && FMath::Abs(Rot.Roll)<20. && At.Z-Size.Z*.5<Land+(Way?9.:1.2))
                Mark(At.X,At.Y,Size.X*.5+(Way?1.6:1.),Size.Y*.5+(Way?1.6:1.),Rot.Yaw,Way?3:2);
            const double Top=At.Z+Size.Z*.5;
            if(Type==Box && FMath::Min(Size.X,Size.Y)>1.4 && FMath::Abs(Rot.Roll)<20. && FMath::Abs(Rot.Pitch)<32. && Top>Land-.4 && Top<Land+1.)
                Floors.Add({At,Size,Rot,C==Road || C==Runway || C==Dirt || C==Cobbles || C==0x857c6d || werfgrond::Is(C),C});
        }
        // The boulder is modelled a few centimetres big. A size in metres says how big it has to become, round its middle.
        if(Type==Boulder && Size.X<40.) {
            Size*=FVector(13.5,6.9,30.4);
            At-=Rot.RotateVector(Size*FVector(.0003,.0112,.016));
        }
        const int Skin=bCity && C==Road?stad::Asphalt:C;
        const int Key=Skin+(Type<<25)+(Lit?0:1<<24);
        UInstancedStaticMeshComponent*& Group=Groups.FindOrAdd(Key);
        if (!Group) {
            Group=Part<UInstancedStaticMeshComponent>();
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetStaticMesh(Meshes[Type]);
            UMaterialInterface* Finish=Finishes.FindRef(Type>=Barrier && !(Type==Boulder && C)?int(Type):Lit?Skin:-1);
            if (!Finish) Finish=Color(C,Lit,true);
            for (int i=0;i<Group->GetNumMaterials();i++) Group->SetMaterial(i,Finish);
            Group->SetCastShadow(Lit && C!=Road && C!=Runway && !werfgrond::Is(C) && (C<stad::Slabs || C>stad::Asphalt));
        }
        // Two faces in one plane flicker. So every box is a hair larger than drawn: nothing for what is big,
        // up to seven millimetres for what is small, which then lies on top; and neighbours never the same.
        if(Type==Box || Type==Cylinder) {
            const double Mean=FMath::Pow(FMath::Max(1.e-9,Size.X*Size.Y*Size.Z),1./3.);
            const double Hair=.0016*((Mean>4.?0:Mean>1.2?1:Mean>.35?2:3)*1.+(Nudge++%4)*.25);
            for(int k=0;k<3;k++) Size[k]+=2.*FMath::Min(Hair,.12*Size[k]);
        }
        // The engine keeps the three sizes of an instance with one exponent, 15 bits for the longest of them: a road of
        // 1127 m is as thick as 6 cm, or 12, and nothing between. So a crossing street lay 2 cm too high over the other,
        // with its side as a ragged line across the road. A long box gets a thickness that exists; its top stays put.
        if(Type==Box && FMath::IsNearlyZero(Rot.Pitch) && FMath::IsNearlyZero(Rot.Roll)) {
            const double Step=FMath::Pow(2.,FMath::FloorToDouble(FMath::Log2(Size.GetMax()))+1.)/32768.;
            if(Step>.003) {
                const double Thick=FMath::CeilToDouble(Size.Z/Step-1.e-6)*Step;
                At.Z-=(Thick-Size.Z)*.5; Size.Z=Thick;
                for(int k=0;k<2;k++) Size[k]=FMath::Max(Size[k],Step);
            }
        }
        const int32 Index=Group->AddInstance(FTransform(Rot,At*100.,Size));
        if(bTaking) Taken.Add({Group,Index});
    }
    // A boulder of the family that stands higher than a bumper stops whoever drives into it, unless there
    // is something to fetch beside it. `Big` is its scale: the stones are 3.5 m wide and 1 m high at one.
    void Hard(double X,double Y,double Z,double Big)
    {
        if(Big<1.25) return;
        for(const Pickup& Each:Pawn->Game.pickups) if(FMath::Abs(Each.x-X)<Big*1.7+3. && FMath::Abs(Each.y-Y)<Big*1.7+3.) return;
        Pawn->Game.walls.push_back({X,Y,Big*1.05,Big*1.05,Z+Big*.85});
    }
    void Plant(const FSeed& Seed)
    {
        if(Seed.Type==Shrub || Seed.Type==Grass) {
            static const TCHAR* Bushes[]={TEXT("nature/bush_a"),TEXT("nature/bush_b"),TEXT("nature/bush_c")};
            static const TCHAR* Tufts[]={TEXT("nature/grass_tuft_b"),TEXT("nature/grass_tuft_a"),TEXT("nature/flowers_patch_a"),TEXT("nature/flowers_patch_b")};
            const int Dice=FMath::Abs(int(Seed.At.X*37.+Seed.At.Y*91.));
            const FTransform Where(Seed.Rot,Seed.At*100.,Seed.Type==Shrub?Seed.Size*.33:Seed.Size*(Dice%4>1?.3:.45));
            if(Seed.Type==Shrub) {
                for(const TCHAR* Half:{TEXT("_wood"),TEXT("_foliage")}) if(auto* Group=Stock(FString(Bushes[Dice%3])+Half).Group) Group->AddInstance(Where);
            } else if(auto* Group=Stock(Tufts[Dice%4]).Group) Group->AddInstance(Where);
            return;
        }
        if(Seed.Type==Rock) {
            // Boulders lie half in the ground, a family of six shapes.
            static const TCHAR* Stones[]={TEXT("nature/rock_c"),TEXT("nature/rock_c2"),TEXT("nature/rock_b"),TEXT("nature/rock_c3"),TEXT("nature/rock_b2"),TEXT("nature/rock_b3")};
            const int Dice=FMath::Abs(int(Seed.At.X*37.+Seed.At.Y*91.));
            const double Big=Seed.Size.X*(.8+.1*(Dice%9));
            if(auto* Pile=Stock(Stones[Dice%6]).Group) Pile->AddInstance(FTransform(FRotator(Dice%17-8.,Seed.Rot.Yaw,Dice%13-6.),Seed.At*100.,FVector(Big)));
            if(Seed.bWild) Hard(Seed.At.X,Seed.At.Y,Seed.At.Z,Big);
            return;
        }
        UInstancedStaticMeshComponent*& Group=Groups.FindOrAdd(Seed.Type<<25);
        if(!Group) {
            Group=Part<UInstancedStaticMeshComponent>();
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetStaticMesh(Meshes[Seed.Type]);
            for(int i=0;i<Group->GetNumMaterials();i++) Group->SetMaterial(i,Finishes.FindRef(Seed.Type));
            if(Seed.Type==PalmTree && Meshes[PalmTree]->GetPathName().StartsWith(TEXT("/Game/Land/"))) {
                for(int k=0;k<Group->GetNumMaterials();k++) Group->SetMaterial(k,Meshes[PalmTree]->GetMaterial(k));
                Group->WorldPositionOffsetDisableDistance=6000; Group->bAffectDistanceFieldLighting=false;
                Group->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;
                Group->MarkRenderStateDirty();
            } else if(Seed.Type==PalmTree) {
                const FLinearColor Tints[]={{.2f,.14f,.09f},{.26f,.18f,.11f},{.13f,.24f,.05f},{.08f,.17f,.035f},{.3f,.32f,.09f}};
                for(int k=0;k<5;k++) {
                    auto* Leaves=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Frond")),Pawn);
                    Leaves->SetVectorParameterValue(TEXT("Tint"),Tints[k]);
                    if(k<2) Leaves->SetScalarParameterValue(TEXT("Flutter"),0.f);
                    Group->SetMaterial(k,Leaves);
                }
                Group->WorldPositionOffsetDisableDistance=9000;
                Group->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;
                Group->MarkRenderStateDirty();
            }
        }
        const int32 Index=Group->AddInstance(FTransform(Seed.Rot,Seed.At*100.,Seed.Size));
        if(Seed.bWeak) Pawn->Breakable(Group,Index,Brittle::Tree);
    }
    UMaterialInterface* Dressed(UStaticMesh* Mesh,int Slot,bool Nearby=false);
    UStaticMesh* Library(const FString& Id);
    const FStock& Stock(const FString& Id);
    void Bulk(double X,double Y,double HalfX,double HalfY,double Yaw,double Top);
    void Mark(double X,double Y,double HalfX,double HalfY,double Yaw,uint8 Bits);
    bool Place(const FString& Id,const FVector& At,double Heading,double Scale=1.,bool Stands=true);
    UStaticMeshComponent* Solo(USceneComponent* Parent,const FString& Id,const FVector& At=FVector::ZeroVector,double Heading=90.,double Scale=1.);
    FVector2D Footprint(const FString& Id);
    void Lantern(const FVector& At,const FLinearColor& Tint,double Power,double Size);
    void StreetLight(double X,double Y,double Heading,int Kind=1,double Z=-1.);
    void Cactus(double X,double Y,double Z,double Size,double Turn);
    void Meadow();
    // Places made of library models (IslandPlaces.inl).
    bool Centre(const FString& Id,double X,double Y,double Z,double Heading,double Scale=1.,bool Stands=true);
    void Frontage(const TArray<const TCHAR*>& Kinds,FVector2D From,FVector2D To,double Heading,double Z,FRandomStream& Luck,double Gap=.15,double Deepest=99.);
    // The streets of the towns, from our own kit (IslandStreets.inl).
    bool bCity=false;             // the roads put down now belong to a city and wear its street
    bool bDry=false;              // nothing is put down: only the draws are made, so that everything after them stays where it was
    TArray<FBox2D> Standing;      // the tall buildings of the block that is being built
    int32 Stad(const TCHAR* Name,double X,double Y,double Z,double Heading,int Hue=-1,int Pick=-1,double Wide=1.,double Big=1.);
    void Loose(const TCHAR* Name,Brittle Kind,double X,double Y,double Z,double Heading,double Stop=0.,double High=1.,int Hue=-1,int Pick=-1);
    void StreetTree(double X,double Y,double Z,double Tall,FRandomStream& Dice,bool bGrate=true);
    void ParkedCar(double X,double Y,double Z,double Heading,FRandomStream& Dice,double Pitch=0.);
    double House(double X,double Y,double Z,double Heading,double Wide,int Shop_,int Storeys,int Hue,bool bGables,FRandomStream& Dice);
    void HouseRow(FVector2D From,FVector2D To,double Heading,double Z,int Least,int Most,bool bGables,FRandomStream& Dice);
    void EndWall(const FString& Id,const FVector2D& At,const FVector2D& Out,const FVector2D& Face,double Z);
    bool bEnds=false;
    void Backside(const FVector2D& At,int Side,double Z,double Wide,int Storeys,int Hue);
    void Ring(double BX,double BY,const double* F,double Z,int Least,int Most,int Gates,bool bGables,FRandomStream& Dice,bool bQuiet=false);
    void Court(double BX,double BY,double HalfX,double HalfY,double Z,int Kind,FRandomStream& Dice);
    int Courts=0;                                             // how many he can walk into so far
    double Pitch(double X,double Y,double Wx,double Wy,double Top);
    void Porch(double X,double Front,double Side,double Wide,double Z,int N);
    void GoldStreet(double X,double Y,double Z);
    void Verge(const FVector2D& A,const FVector2D& B,const FVector2D& Out,double Z,int Tint);
    void Fountain(const FVector& At,double Heading);
    void Trampoline(const FVector2D& C,double Z,double Heading);
    void Slide(const FVector2D& C,double Z,double Heading);
    void Swings(const FVector2D& C,double Z,double Heading);
    void CarWash(const FVector2D& C,double Z,double Heading);
    void SpringDuck(const FVector2D& C,double Z,double Heading);
    void PavementPiano(const FVector2D& C,double Z,double Heading);
    void RoofLife();
    int Openside=-1; bool bOpen=false;     // the block is a square; the side where the fountain is
    void Wagon(const TCHAR* Id,double X,double Y,double Z,double Heading,Brittle Kind);
    // Winter and Christmas: IslandKerst.inl.
    UInstancedStaticMeshComponent* KerstRow(const TCHAR* Name,bool bDress);
    int32 Hang(const TCHAR* Name,const FVector& At,double Heading,double Big=1.,bool bDress=true,const FVector& Stretch=FVector::OneVector,double Pitch=0.);
    void KerstWall(double X,double Y,double W,double D,double Top);
    void KerstNook(const char* Id,double X,double Y,double Z,double Yaw,double Reach,bool bDress);
    void Lights(const TCHAR* Name,const FVector& A,const FVector& B,double Each,bool bDress);
    void Eaves(const TArray<FBox2D>& Roofs,double Z,const TCHAR* Name,double Each);
    void Presents(double X,double Y,double Z,double R,int Count,bool bDress,FRandomStream& Luck);
    void KerstTree(double X,double Y,double Z,double Big,bool bDress,FRandomStream& Luck,bool bPark);
    void KerstStall(int Which,double X,double Y,double Z,double Heading,bool bDress);
    void KerstMan(double X,double Y,double Z,double Yaw,double Tall,bool bDress);
    void Festoon(double X,double Y,double Z,double Heading,double Tall);
    bool PlayPerson(int Id,const TCHAR* Who);
    void KerstVillage();
    void KerstDress(); void WonderParts();
    void Welcome(const TCHAR* Words,double X,double Y,double Z,double Heading,int Tint,double Size);
    void Garland(const FVector& A,const FVector& B,double Sag,bool Colours);
    void Street(const TArray<FVector2D>& Points,double Width,int Tint,bool Lines);
    bool GroundUsed(double X,double Y) const { return (Pawn->GroundAt(X,Y)&1)!=0; }
    void OldTown();
    void Harbour();
    void Frontier();
    void WinterVillage();
    void RocketBase(); void RocketGarden();
    void Wreckers();
    void FishingHarbour();             // IslandVisser.inl
    void Marina();                     // IslandJacht.inl
    void DragonBoat();                 // IslandRoei.inl
    void CloudLamps();                 // IslandSchijn.inl
    void ThroughTheEarth();            // IslandAarde.inl
    void ZoefField();                  // IslandZwaai.inl
    void Hangars();                    // IslandWindhal.inl
    void GreatTower();                 // IslandToren.inl
    // The country and everybody in it (IslandCountry.inl, IslandCrowd.inl).
    void Garden(double X,double Y,double Z,double Heading,double Deep,FRandomStream& Luck);
    void SunVillage(); void DorpZon(FRandomStream& Luck); void DorpSchat(); void DorpVuur(); void DorpTank(const dorp::Huis& H);
    void Farm();
    bool Roomy(double X,double Y,double R) const;
    void Mill(double X,double Y,double HalfX,double HalfY,int Count,double Children,EFigure Set,FRandomStream& Luck,double Z=-100.);
    void Stroll(FVector2D From,FVector2D To,double Z,EFigure Set,int Nth,bool Deck=false);
    void People();
    // Groups that are doing something (IslandCompany.inl).
    TArray<FVector> Taken2;                                          // where they are: x, y and how wide
    TArray<FVector> PlayRounds;                                          // the play places in the green of the cities, a little higher than the grass: x, y and how wide (TownGreen)
    bool Room(double& X,double& Y,double R,double Far,bool bSquare=false) const;      // bSquare: on the paving of a town as well
    bool OnStreet(double X,double Y) const { return island::wijk::Planned(X,Y)?island::wijk::Driven(X,Y):OnRoad(X,Y); }      // where cars come; OnRoad says yes to every square and pavement too
    void Company();
    void Outdoors();                                                 // rugs in the grass and kites (IslandBuiten.inl)
    void Artists();                                                  // on the squares of both cities (IslandArtiestPlek.inl)
    void Lay(const TArray<FVector>& Path,double Width,int Tint,bool Lines);
    // One unbroken strip of road along a path, with its edge lines: no steps or gaps at the joints.
    void Pave(const TArray<FVector>& Path,double Width,int Tint,double Top,double Line=0.,int LineTint=0,double Depth=.6,const double* Skew=nullptr);      // Skew: metres that the corners reach on past the first point (left, right) and past the last
    FIslandRoadDeck Ways;         // only what is driven on
    bool OnRoad(double X,double Y) const { return island::wijk::Driven(X,Y) || Ways.Rise(X,Y,Terrain(X,Y))>0.; }
    // Everything put down inside `Make` is one thing that falls over when something drives
    // into it. `Block` is the one in Game.walls that stops cars there, if it has one.
    struct FTaken { UInstancedStaticMeshComponent* Group; int32 Index; };
    TArray<FTaken> Taken;
    bool bTaking=false;
    template<class F> int Weak(Brittle Kind,F&& Make,int Block=-1)
    {
        const int Lights=Pawn->Lanterns.Num();
        Taken.Reset(); bTaking=true;
        Make();
        bTaking=false;
        const int Post=Pawn->Lanterns.Num()>Lights?Lights:-1;
        int Id=-1;
        for(const FTaken& Part:Taken) Id=Pawn->Breakable(Part.Group,Part.Index,Kind,Id<0?Block:-1,Id<0?Post:-1,Id);
        return Id;
    }
    int LastWall() const { return int(Pawn->Game.walls.size())-1; }
    void Wrecks();
    void Galleon(const FTransform& Ship);
    void Pirates();
    void Redden(UInstancedStaticMeshComponent* Barrels);
    void Wall(double X,double Y,double W,double D,double Top)
    {
        if(W*D>2.) Mark(X,Y,W*.5+1.2,D*.5+1.2,0.,3);
        Pawn->Game.walls.push_back({X,Y,W*.5,D*.5,Top});
    }
    void Solid(int C,double X,double Y,double Base,double W,double D,double H)
    {
        Put(Box,C,{X,Y,Base+H*.5},{W,D,H});
        Wall(X,Y,W,D,Base+H);
    }
    UTextRenderComponent* Label(const TCHAR* Words,FVector At,double Size,double Heading=180.,int C=White)
    {
        auto* Sign=Part<UTextRenderComponent>();
        Sign->SetText(FText::FromString(Words));
        Sign->SetWorldSize(float(Size*100.));
        Sign->SetCullDistance(Size<1.?16000.f:120000.f);
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->SetVerticalAlignment(EVRTA_TextCenter);
        Sign->SetTextRenderColor(Pigment(C).ToFColorSRGB());
        if(auto* Neon=MaterialNamed(TEXT("Sign"))) Sign->SetTextMaterial(Neon);
        Sign->SetRelativeLocationAndRotation(At*100.,FRotator(0.,Heading,0.));
        return Sign;
    }
    UStaticMeshComponent* Moving(USceneComponent* Parent,Shape Type,int C,FVector At,FVector Size,
                             FRotator Rot=FRotator::ZeroRotator,bool Lit=true)
    {
        auto* M=Part<UStaticMeshComponent>(Parent);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetStaticMesh(Meshes[Type]);
        UMaterialInterface* Cloth=C>=Candy && C<Candy+16?Finishes.FindRef(C):nullptr;
        M->SetMaterial(0,Cloth?Cloth:Color(C,Lit));
        M->SetRelativeTransform(FTransform(Rot,At*100.,Size));
        M->SetCastShadow(Lit);
        return M;
    }
    void Tree(double X,double Y,double H,bool Collider=true);
    void Canopy();
    void Nature();
    void ZuidVoor(); void Spring(const island::zuid::Wonder& W); void Gloed(); void Duinzand();            // IslandZuid.inl
    void Noord(); void Zuid();    // what the two halves of nature put down once, with a place of its own (IslandNoord.inl, IslandZuid.inl)
    void NoordVoor();            // IslandNoord.inl
    // What stands fast between the trees, and what the land is told about itself (IslandGrowth.inl).
    TArray<FVector> Stems;        // every tree that grew: where, and how high
    int Planted=0;                // the first of them were put down by hand, the rest by the biomes
    static UStaticMesh* LandMesh(const FString& Name);
    void Undergrowth();
    void LeafHeaps();
    void RockFaces();
    void Shores();
    void Crops();
    void FallBed();
    void Falls();
    void Pond();
    void Vijver(double X,double Y,double Rx,double Ry,int Seed,double Open);     // a pond; Open: on which side it has no reeds (below zero: west of that cosine, above: south of that sine)
    void Mooring(double X,double Y,double Deck,int Nth,double Heading,double Big=1.);
    void JumpArch(double X,double Y,double Z);
    void WreckYard();
    void BeachHut(int Nth,double X,double Y);
    void BeachShade(int Nth,double X,double Y,double Z);
    void ParkEdge(FVector At,FVector Size,FRotator Lie);
    static UMaterialInterface* MaterialAt(const TCHAR* Name);
    bool Free(double X,double Y,double Round) const;
    UInstancedStaticMeshComponent* Bed(const FString& Name,bool bShadow=true,float Cull=0.f);
    TMap<FString,UInstancedStaticMeshComponent*> Beds2;
    void Region();
    void Promenade(double X,double Y,double Direction,bool Canopy);
    void Landmark(double TowerX,double TowerY,bool East);
    void Gallery(double X,double Y);          // the glass lift on the outside of the lookout tower, and the balcony it goes to
    void Hours(const FVector2D& Mid,double Top,const TArray<FVector>& Stalls); void Belfry(const FVector& At,double Yaw);
    // The city in the west after its plan (IslandWest.inl).
    void Bar(double X,double Y,double HalfU,double HalfV,double Yaw,double Top,double Low=-1.e9);
    // The buildings with a face (IslandGevel.inl), and the hamlets of the islands without a city (IslandHamlets.inl).
    bool Gevel(const char* Name,const FVector2D& Front,double Yaw,double Z,int Hue=-1);
    const char* GevelFor(const FString& Old,double Wide,double Deep_,const FVector2D& Where,double Behind_=99.);     // which of them stands where an old model of the library was asked for
    std::vector<gevel::FTaken> Swapped; bool bSwapped=false;
    void GevelMoves(const gevel::FShape& S,const FVector2D& Front,double Yaw,double Z);
    void GevelBells(const gevel::FShape& S,const FVector2D& Front,double Yaw,double Z);
    void GevelHalls(const gevel::FShape& S,const FVector2D& Front,double Yaw,double Z);
    void Hamlets(); void Quays(); bool QuayGate(double X,double Y); bool QuayTaken(double X,double Y,double More); void Gardens(); void Kabels(); bool HofAt(double X,double Y,double More);
    void Lagune();                     // IslandLagune.inl: the village on piles
    void Regenboog();                  // IslandRegenboog.inl: the fishing hamlet in the cove
    void Koepel();                     // IslandKoepel.inl: the white village in the wall of the Kettle
    std::vector<island::lines::Front> LineFronts; TArray<FVector> LineTrees; void Lines();    // over the narrow streets, from front to front (IslandLines.inl)
    std::vector<island::flank::Wall> FlankWalls; void FlankOf(const TCHAR* Id,const FVector2D& Front,double Yaw,double Z); void Flanks();    // bare side walls, and what dresses them (IslandFlank.inl)
    int InTown=0; bool bWestern=true;          // the town that is being built, and whether it wears the clothes of an old one
    void Enter(int Town); void Settle(int Town); static const island::wijk::Street* Inward(int Town,double X,double Y,double Far,double& Run);
    void Harbour(const island::wijk::Canal& C); void HarbourBridge(double Half,double Reach,int Street_,double Run); void Skyway(const island::wijk::Flyover& F); void StarFountain(double X,double Y,double Z,double Ring_); void Plaza(const island::wijk::Patch& F); void Lookout(double X,double Y,double Yaw,double R); void SingingStairs(const char* Name); void StartArch(int Town); void Pinwheels(double X,double Y,double Yaw,int Many); void GlowStreet(const char* Name);
    void TownFloor(); void TownHouses(); void TownKerbs(); void TownSignals(); void TownWater(); void TownGreen(); void TownMarket(const island::wijk::Patch& F); void TownRings(); void TownPeople(); void BurgerSeat(const TCHAR* Name,double X,double Y,double Z,double Heading); void BurgerDoor(double X,double Y,double Z,double Heading,int Id,double Wide); void BurgerLeaves(); void MarketFountain(const FVector2D& Mid,double Z); void GiantChess(const FVector2D& Mid,double Z); void TownGate(const FVector& At_,double Yaw,double Half); void BackGarden(const FVector2D& At,double Yaw,double Wide,int Seed);
    UStaticMeshComponent* Straal(const FVector& Foot,float Cull);
    static double TownLand(double X,double Y,double H);
    static bool InRing(double X,double Y);
    void Behind(const FVector2D& At,double Heading,double Z,double Wide,int Storeys,int Hue,bool bYard);
    void FrontGarden(double X,double Y,double Yaw,double Wide,int Street_,int Seed);
    void Monument(const char* Name,const FVector2D& Front,const FVector2D& Mid,double Yaw,double Z);
    void Church(const FVector2D& Mid,double Yaw,double Z);
    void Rack(const FVector2D& At,double Yaw,double Heading,double Z);
    void Alley(const island::wijk::Lot& L,int Nth);
    void TownCourt(const island::wijk::Patch& F,int Nth);
    void TallLamp(const FVector2D& P,double In,double Z,bool East);
    void StoneBridge(double X,double Y,double Yaw,double Half,double Reach,int Street_,double Run);
    void Viaduct(bool East);
    // The roads outside the cities (IslandWegen.inl).
    void Countryside();
    void KeepLanes();             // nothing grows where the traffic drives (IslandWegen.inl)
    void Bruggen();               // the crossings (IslandBruggen.inl)
    // Along the country roads (IslandBruggenWeg.inl).
    TMap<FString,UInstancedStaticMeshComponent*> Wegrijen;
    bool Wegding_(const TCHAR* Name,const FVector& At,double Yaw,double Scale,float Far,int Kind,double Pitch=0.,double Long=1.);
    bool Kat_(double X,double Y,double Z,double Yaw,int Nth);
    bool Rail_(const FVector& A,const FVector& B,bool Wood);
    bool Bocht_(double X,double Y,double Z,const FVector& In);
    bool Wijzers_();
    bool Landing_(const Haven& Bay,int Nth);
    bool Uitzicht_(double X,double Y,double Heading,bool Glass);
    void Avenue();
    void Spanned(const RoadSpan& S);
    void Fence_(const FVector& A,const FVector& B,double Tall,double Thick=.4,double Low=-1.e9);
    void Wall_(const FVector& At,double Heading,double HalfX,double HalfY,double Top);
    // Places to find, and what is hollow under the land (IslandVondsten.inl).
    struct FMason;
    void Hollowed();
    void HighWater();
    void RiverWater(); void Ring(); void Duck(UProceduralMeshComponent* Mesh);      // IslandRivers.inl
    void RopeBridge(const RoadSpan& S);
    void Wreck(double X,double Y,double Heading);
    void SeaArch(double X,double Y,double Heading,double Wide,double Tall);
    void Outlook(double X,double Y,double Heading,bool Glass);
    void Picture_(double X,double Y,double Heading,int What);
    void Signs();
    void Finds();
    void Palm(double X,double Y,double H=1.) {
        // The draw comes first, so every other palm keeps its place. None of them stands in the sea, or on a country road (the ring round the kart track is older than the road through it).
        const double Turn=Random.FRandRange(0,360),Land=Terrain(X,Y);
        if(Land<1.5) return;
        double Away=0.,Level=0.,Along=0.; int Which=0;
        if(RoadNear(X,Y,10.,Away,Level,Which,Along) && Away<CountryRoads()[size_t(Which)].half+1.6 && FMath::Abs(Land-Level)<3.) return;
        Weak(Brittle::Tree,[&]{ Put(PalmTree,0,{X,Y,Terrain(X,Y)-.1},FVector(H),FRotator(0,Turn,0)); });
    }
    void Beam(FVector A,FVector B,double Width,int Tint,double Depth=-1.) {
        auto D=B-A; Put(Box,Tint,(A+B)*.5,{D.Size()+.02,Width,Depth<0.?Width:Depth},D.Rotation());
    }
    void Sky();
    void GroundMesh();
    // The drawn ground: squares of four metres in the middle and twelve further out, each cut in two
    // or four where the land would otherwise stand apart from what is built, driven or grown on it.
    static constexpr int LandSpan=64, LandNX=2*(224+int((world::HalfX-896.)/12.)), LandNY=2*(224+int((world::HalfY-896.)/12.)), LandRow=4*LandNX+1;
    TArray<double> LandZ;         // the corners of the squares
    TArray<float> LandFine;       // the points in between, four to a side
    TArray<uint8> LandCut;        // 1, 2 or 4 for every square
    struct FFloor { FVector At,Size; FRotator Rot; bool bWay; int Tint; };
    TArray<FFloor> Floors;        // everything flat that lies on the land
    static double LandAt(int I) { const double A=FMath::Abs(I); return (I<0?-1.:1.)*(FMath::Min(A,224.)*4.+FMath::Max(0.,A-224.)*12.); }
    static double LandIndex(double X) { const double A=FMath::Abs(X); return (X<0.?-1.:1.)*(A<896.?A*.25:224.+(A-896.)/12.); }
    int LandStep(int Cx,int Cy) const { return Cx<0||Cy<0||Cx>=LandNX||Cy>=LandNY?4:4/LandCut[Cy*LandNX+Cx]; }
    double LandPoint(int Gx,int Gy) const;
    void LandLower(int Gx,int Gy,double By);
    template<class F> void LandCorner(double X,double Y,F&& Use) const;
    double Drawn(double X,double Y) const;
    void Roadbed();
    void Roadway();
    void Stadium();
    bool StadiumHall(); void StadiumSquare(); void StadiumFolk(); void StadiumPeople(const TArray<FTransform>& Laps); void Plek6(const TCHAR* Name,const FVector& At,double Heading,float Cull=0.f,bool bShadow=true);      // IslandStadionBouw.inl
    void Castle();
    void Lighthouse();                 // IslandPlekCastle.inl
    void PlekFolk(); void HofFolk();
    TMap<FString,UInstancedStaticMeshComponent*> PlekRows;       // the parts of the great buildings (IslandPlek.inl)
    void Plek(const TCHAR* Name,const FVector& At,double Heading=0.,const FVector& Size=FVector::OneVector,float Cull=0.f,bool bShadow=true);
    UMaterialInstanceDynamic* PlekSkin(UPrimitiveComponent* Of,const TCHAR* Slot);
    void Village();
    void Water();
    void Vehicles();
    UStaticMeshComponent* Fit(USceneComponent* Parent,const TCHAR* Asset);
    void FinishFleet(UStaticMeshComponent* Model,int Tint,int Contrast,AIslandPilot::FAuto* Rig=nullptr);
    UStaticMeshComponent* FleetModel(USceneComponent* Parent,const TCHAR* Name,int Tint,int Contrast=0x20344b,AIslandPilot::FAuto* Rig=nullptr);
    UStaticMeshComponent* Craft(USceneComponent* Parent,bool Plane);
    USceneComponent* Coxswain(USceneComponent* Parent,int Jacket);
    void StoryCar(int Index,USceneComponent* Ride,USceneComponent* Frame,const Model& Type,const Fitting& Fits);
    // The body of a ride from the garage for what sails and flies by, with its windows. Null when it is not there.
    USceneComponent* Borrow(USceneComponent* Parent,const char* Name,int Tint,float Cull);
    USceneComponent* BorrowProp(USceneComponent* Parent,const char* Name);
    // Free play: every model as a drivable rig, the showroom, and things to find.
    UStaticMesh* Scenery(const TCHAR* Name);
    UMaterialInstanceDynamic* Shine(int C);
    UMaterialInstanceDynamic* Jewel(int C);
    TMap<int,UMaterialInstanceDynamic*> Jewels;
    void Dress(UMeshComponent* Model,AIslandPilot::FRig* Rig=nullptr,int Tint=0xe82118,int Contrast=0xf4f4f0,bool Imported=false);
    int Formation=0;
    // The stunt park is kept clear of trees, rocks and grass.
    static bool InPark(double X,double Y) { return X> -1446. && X< -726. && Y>9. && Y<114.; }
    // Later additions that need open ground: the airliner's apron and the fire station's yard.
    // Set while a clearing is being planted on purpose: its own trees and palms may stand in it.
    bool bPlanting=false;
    int Species=-1;               // what the next tree is, or -1 when the ground decides
    static bool Cleared(double X,double Y) {
        return (FMath::Abs(X-(JumboX-16.))<68. && Y>19. && Y<94.) ||
               (FMath::Abs(X-StationX)<36. && Y>StationY-36. && Y<StationY+12.) ||
               (X>-676. && X<-538. && Y>46. && Y<233.) || (X>-540. && X<-436. && Y>138. && Y<222.) || (X>-540. && X<-508. && Y>82. && Y<127.) ||       // the fair, De Draak and the log ride
               // The far corners: the whole circuit island, the farm's fields, the castle, the beach and the summit.
               FVector2D((X-CircuitX)/400.,(Y-CircuitY)/245.).SizeSquared()<1. ||
               FVector2D((X-FarmX)/268.,(Y-FarmY)/168.).SizeSquared()<1. ||
               FVector2D(X-CastleX,Y-CastleY).SizeSquared()<56.*56. ||
               (X>FallX-4. && X<FallX+206. && FMath::Abs(Y-FallY-(X-FallX)*.18)<9.) ||
               FVector2D((X-VillageX)/(RailX+12.),(Y-VillageY)/(RailY+12.)).SizeSquared()<1. ||
               FVector2D(X-SummitX,Y-SummitY).SizeSquared()<60.*60. ||
               Reserved(X,Y) || Dieren::Wei(X,Y,6.) || Work::Yard(X,Y) || Work::Acre(X,Y,2.) || dino::Near(X,Y) ||           // the island of the dinosaurs has a jungle of its own
               (X>BeachX-178. && X<BeachX+122. && Y>BeachY-92. && Y<BeachY+172. && dorp::Landzij(X-BeachX,Y-BeachY)<34.);
    }
    void Services();
    void Fairground();         // IslandPark.inl
    void Speelwei(); void SpeelweiPeople();      // IslandSpelWeide.inl
    void ParkPeople();
    // Rides, oil wells, the airfield, the observatory and the paddock (IslandSights.inl).
    USceneComponent* Figure(USceneComponent* Parent,const TCHAR* Id,const FVector& At,double Heading,double Size,float Row=0.f);
    void Motor(int Kind,double X,double Y,double Z,double Heading,int Load=0);
    void Paddock();
    void OilField();
    void Airfield();
    void Platform();                   // IslandPlekRig.inl
    void RocketShow();                 // IslandPlekRuimte.inl
    void AirShow();                    // IslandPlekLucht.inl
    void WerfField();                  // IslandWerfVeld.inl
    void ControlTower(double X,double Y,int Which);
    void Torch(double X,double Y,double Z,double High);
    void Lands();
    // The racetrack (IslandTrack.inl) and the things of the story (IslandTale.inl).
    UProceduralMeshComponent* Ribbon(const TArray<struct FRib>& Ribs,const TArray<FVector2D>& Profile,UMaterialInterface* Skin);
    // The circuits (IslandPlekRace.inl).
    struct FSeat { FVector At; double Yaw; bool bBank; };
    void Audience(const TArray<FSeat>& Seats,UMaterialInstanceDynamic* Skin,double Cx,double Cy,double Share,int Seed);
    void Tribune(double X,double Y,double Z,double Heading,double Length,int Kind,int Which);
    void Pits(double X,double Y,double Z,double Heading,int Count,bool Rear);
    void RacePost(double X,double Y,double Z,double Heading,double Size);
    void RaceGate(double X,double Y,double Z,double Heading);
    void RaceScreen(double X,double Y,double Z,double Heading);
    void RacePodium(double X,double Y,double Z,double Heading);
    void Raceway();
    // His house and the cruise ship (IslandHome.inl).
    void Furnish(const island::Inside& Plan,const TCHAR* Folder);
    // The railway and the launch centre (IslandRailway.inl).
    UStaticMesh* KitMesh(const TCHAR* Folder,const TCHAR* Name,bool Quiet=false);
    UInstancedStaticMeshComponent* KitRow(const TCHAR* Folder,const TCHAR* Name,float Cull=0.f);
    UStaticMeshComponent* KitPiece(USceneComponent* Parent,const TCHAR* Folder,const TCHAR* Name,const FVector& At,double Heading,bool Quiet=false);
    void Railroad();
    void RailHill_(const RailSpan& Span,double Hand);
    void RailDeck_(const RailDeck& D,const TCHAR* Name);      // a station up in the air
    void RailCrew();
    // The winter village, the gold town and what goes between them (IslandDorpPlek.inl).
    UStaticMeshComponent* DorpStuk(const TCHAR* Name,const FVector& At,double Heading,float Cull);
    UInstancedStaticMeshComponent* DorpRij(const TCHAR* Name,float Cull);
    void DorpTouw(const FVector& A,const FVector& B,double Thick,int Tint);
    void DorpHuizen(int Gebied); void DorpLijnen(); void DorpWinter(); void DorpGoud(); void DorpVolk(); void DorpTop(); void DorpBoer(); void DorpRace(); void DorpStrand(); void DorpKart(); void DorpRaceVolk(int Gebied);
    UStaticMeshComponent* TochtStuk(const TCHAR* Name,const FVector& At,double Yaw,float Cull); void TochtBerg(); class UInstancedStaticMeshComponent* TochtRij(const TCHAR* Name,float Cull); void TochtReis(); void TochtSterren();      // the volcano from inside, and the ring after it (IslandTochtPlek.inl)
    // The work machines and the sand yards (IslandWorkshop.inl).
    void Machine(AIslandPilot::FRig& R,const Model& M);
    void Yards();
    void Sandpits();
    static double Shading(double X,double Y) { return FMath::Clamp(.18+(FMath::PerlinNoise2D(FVector2D(X,Y)*.012)*.52+FMath::PerlinNoise2D(FVector2D(X,Y)*.0035)*.81+.47)*.79,.28,1.); }
    void SpaceCentre();
    void RaketParts();                 // IslandLanceer.inl
    void WerfStars();                  // the stars of round six at the airfield, the port and in space
    void SpaceHigh();                  // the station and the moon, the same
    void LateStars();
    void Residences();
    void OwnHouse();                                         // IslandThuis.inl
    void OwnShip();
    void BallPit(const FVector& At,double Turn,bool bShip);
    void Storyland();
    UStaticMeshComponent* Piece(USceneComponent* Parent,const TCHAR* Name,AIslandPilot::FRig* Rig=nullptr,int Tint=0xe82118);
    UInstancedStaticMeshComponent* Crowd(const TCHAR* Name,float Cull=0.f);
    void BuildRig(AIslandPilot::FRig& Rig,int Index,USceneComponent* Parent);
    // Doors that open, and what belongs to one ride alone (IslandPerks.inl).
    template<class FAdd> void Doors(AIslandPilot::FRig& R,const Model& M,FAdd& Add);
    void Perk(AIslandPilot::FRig& R,const Model& M);
    void Vessel(AIslandPilot::FRig& R,const Model& M);
    USceneComponent* Cockpit(USceneComponent* Body,const FVector& Rest);      // a steering wheel and a cushion for the buggy (IslandCockpit.inl)
    void Safari(AIslandPilot::FRig& R,const Model& M);          // the open jeep of the dinosaur island
    void Wagen(AIslandPilot::FRig& R,const Model& M);           // the rides of round six (IslandWagensRig.inl)
    UMaterialInstanceDynamic* Keel(USceneComponent* Parent,const TCHAR* Name,int Tint,float Cull=0.f);
    void Garage();
    void Hall();
    void Playground();
    void Toybox();
    void Heaps();
    void StuntPark();
    void Pickups();
    void Solids();                     // IslandSolids.inl: what looks solid is solid
    void FloatingRamp(const Ramp& R);
    // One after the other, and in the log how long each took when it took long: that is what he waits for (WESTHAVEN_CLOCK).
    void Build()
    {
        struct FStep { const TCHAR* Name; void (FIslandBuilder::*Do)(); };
        #define S(Name) {TEXT(#Name),&FIslandBuilder::Name}
        const FStep Steps[]={S(Sky),S(Roadway),S(Stadium),S(Village),S(Region),S(Water),S(Vehicles),
            S(Garage),S(Hall),S(Services),S(Fairground),S(Speelwei),S(Lands),
            S(Paddock),S(Airfield),S(SunVillage),S(Farm),S(OldTown),S(Harbour),S(Frontier),S(OilField),S(WinterVillage),S(RocketBase),S(Wreckers),S(Playground),S(Raceway),S(Residences),S(Storyland),
            S(Railroad),S(SpaceCentre),S(Toybox),S(Yards),S(KerstVillage),S(KerstDress),S(WonderParts),S(Dinoland),
            // The land last but for what grows on it: it has to stay under every road and floor.
            S(GroundMesh),S(RiverWater),S(Hamlets),S(Lagune),S(Regenboog),S(Koepel),S(Quays),S(Gardens),S(Kabels),S(Lines),S(Flanks),S(Sandpits),S(People),S(KeepLanes),S(Canopy),S(NoordVoor),S(ZuidVoor),S(Nature),S(Noord),S(Zuid),S(Undergrowth),S(DinoGreen),S(Meadow),S(Wrecks),
            // The newest stars after all others: the save counts them in this order. Last of all, so that every plant knows what stands where.
            S(LateStars),S(RoofLife),S(RailCrew),
            // And when everything stands: a wall for whatever looks solid and has none.
            S(Solids)};
        #undef S
        FString Long; const double Began=FPlatformTime::Seconds();
        island::wijk::Warm();
        // The bar on the picture he looks at moves along with every step, by how long each one takes (seconds, measured in the package of 24 Dec); what is not named is short.
        const auto Weight=[](const TCHAR* Name) {
            const TPair<const TCHAR*,double> Slow[]={{TEXT("Region"),1.3},{TEXT("Vehicles"),.6},{TEXT("Garage"),.8},{TEXT("Railroad"),1.9},{TEXT("GroundMesh"),1.4},{TEXT("People"),.9},{TEXT("Nature"),.95},{TEXT("Noord"),.6},{TEXT("Solids"),2.}};
            for(const auto& Each:Slow) if(!FCString::Strcmp(Each.Key,Name)) return Each.Value;
            return .1;
        };
        double All=0.,Done=0.,Drawn=Began; for(const FStep& Each:Steps) All+=Weight(Each.Name);
        for(const FStep& Each:Steps) {
            const double At=FPlatformTime::Seconds(); (this->*Each.Do)(); const double Now=FPlatformTime::Seconds(),Took=Now-At; if(Took>.15) Long+=FString::Printf(TEXT(" %s %.2f"),Each.Name,Took);
            Done+=Weight(Each.Name); if(Now-Drawn>.3) { Pawn->ShowLoading(.12+.5*Done/All); Drawn=FPlatformTime::Seconds(); }
        }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CLOCK built in %.2f s:%s"),FPlatformTime::Seconds()-Began,*Long);
    }
};

void AIslandPilot::BuildWorld() { FIslandBuilder(this).Build(); }

void FIslandBuilder::Sky()
{
    auto& H=Pawn->Heavens;
    // Two lights share the sky: the sun by day and a full moon opposite it by night.
    // Both colour the air, so dawn, dusk and the night sky come from where they stand.
    const auto Body=[&](int Index) {
        auto* Orb=NewObject<UDirectionalLightComponent>(Pawn);
        Orb->SetupAttachment(Pawn->GetRootComponent());
        Orb->SetMobility(EComponentMobility::Movable);
        Orb->bAtmosphereSunLight=true;
        Orb->AtmosphereSunLightIndex=Index;
        Orb->AtmosphereSunDiskColorScale=Index?FLinearColor::Black:FLinearColor(.05f,.05f,.05f);
        Orb->bCastCloudShadows=Index==0;
        Orb->CloudShadowStrength=.82f;
        Orb->CloudShadowExtent=42.f;
        Orb->CloudShadowMapResolutionScale=.65f; Orb->CloudShadowRaySampleCountScale=.6f;      // soft shadows need no more, and it is half a millisecond
        Orb->DynamicShadowDistanceMovableLight=28000.f;
        Orb->DynamicShadowCascades=4;
        Orb->CastShadows=Index==0;
        Orb->RegisterComponent();
        return Orb;
    };
    H.Sun=Body(0);
    // Soft edges on far shadows, and crisp little ones where things touch the ground.
    H.Sun->SetLightSourceAngle(1.1f);
    H.Sun->SetLightSourceSoftAngle(0.f);
    H.Sun->ContactShadowLength=.025f;
    H.Sun->SetVolumetricScatteringIntensity(1.6f);
    H.Sun->SetRelativeRotation(FRotator(-27.,117.,0.));
    H.Sun->SetLightColor(FLinearColor(1.f,.97f,.92f));
    H.Sun->SetIntensity(8.2f);
    // Rays that fan out from the sun past trees and towers.
    H.Sun->SetEnableLightShaftBloom(true);
    H.Sun->SetBloomThreshold(.0f);
    H.Sun->SetBloomTint(FColor(255,226,170));
    H.Moonlight=Body(1);
    H.Moonlight->SetRelativeRotation(FRotator(27.,-63.,0.));
    H.Moonlight->SetLightColor(FLinearColor(.56f,.7f,1.f));
    H.Moonlight->SetIntensity(0.f);
    H.Air=Part<USkyAtmosphereComponent>();
    // Our own heaped clouds (M_Vapour in Tools/Light.py): how much of the sky they fill and how
    // stormy they look are two dials the weather turns.
    if(auto* Stuff=MaterialNamed(TEXT("Vapour"))) {
        // Trace the clouds at half size instead of a quarter: the quarter leaves blocky edges round every palm.
        if(auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricRenderTarget.Mode"))) Mode->Set(1);
        if(auto* Near=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricCloud.DistanceToSampleMaxCount"))) Near->Set(6.f);
        H.Clouds=NewObject<UVolumetricCloudComponent>(Pawn);
        H.Clouds->SetupAttachment(Pawn->GetRootComponent());
        H.Clouds->SetMobility(EComponentMobility::Movable);
        H.Clouds->LayerBottomAltitude=1.35f;
        H.Clouds->LayerHeight=2.2f;
        H.Clouds->TracingMaxDistance=50.f;
        H.Clouds->TracingStartMaxDistance=60.f;
        H.Clouds->SkyLightCloudBottomOcclusion=.12f;
        H.Clouds->ViewSampleCountScale=1.8f;      // or the clouds overhead fall apart in grains
        H.Clouds->ShadowTracingDistance=1.8f; H.Clouds->ShadowViewSampleCountScale=1.5f;      // finer steps towards the sun, or their sides show plates
        H.Clouds->bUsePerSampleAtmosphericLightTransmittance=true;
        H.Vapour=UMaterialInstanceDynamic::Create(Stuff,Pawn);
        H.Clouds->Material=H.Vapour;
        H.Clouds->RegisterComponent();
    } else UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_CLOUDS_MISSING"));
    H.Dials=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Island/MPC_Sky.MPC_Sky"));
    H.Library=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Generated/Materials/MPC_Weather.MPC_Weather"));
    H.Seasons=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Generated/Materials/MPC_Season.MPC_Season"));
    if(!H.Dials) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_DIALS_MISSING"));

    // The dome carries the stars. Its material draws the air itself, so the stars sit
    // behind the sky's colour and behind every cloud.
    // It is a static mesh on purpose: only those are in the picture of the sky that lights the world.
    auto* Dome=Part<UStaticMeshComponent>();
    Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Dome->SetStaticMesh(Meshes[Sphere]);
    Dome->SetCastShadow(false);
    Dome->bDisallowNanite=true;
    Dome->bAffectDynamicIndirectLighting=Dome->bAffectDistanceFieldLighting=false;
    Dome->SetWorldScale3D(FVector(2.e6));   // a thousand kilometres out, so no cloud ever ends up behind it
    TArray<FVector> P,N;
    TArray<int32> I;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Fade;
    H.Dome=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Firmament")),Pawn);
    Dome->SetMaterial(0,H.Dome);
    auto* Disc=Part<UStaticMeshComponent>();
    Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // The dome paints the moon; this only marks where it stands.
    Disc->SetCastShadow(false);
    Disc->SetVisibility(false);
    H.Moon=Disc;

    // A rainbow is a ring 42 degrees around the point opposite the sun; its colours come from the material. The ground hides
    // the lower half, unless he is flying.
    H.Bow=Part<UProceduralMeshComponent>();
    H.Bow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    H.Bow->SetCastShadow(false);
    H.Bow->SetTranslucentSortPriority(-4);
    P.Reset(); N.Reset(); I.Reset(); UV.Reset(); Fade.Reset();
    constexpr int Arc=120;
    for(int i=0;i<=Arc;i++) for(int k=0;k<8;k++) {
        const double Around=double(i)/Arc*PI*2.,Wide=FMath::DegreesToRadians(29.+k*4.);      // 29 to 57 degrees: the bow, the pale one around it and the light inside
        const FVector Dir(FMath::Cos(Wide),FMath::Sin(Wide)*FMath::Cos(Around),FMath::Sin(Wide)*FMath::Sin(Around));
        P.Add(Dir*900000.);
        N.Add(-Dir);
        UV.Add({double(i)/Arc,k/7.});
        Fade.Add(FLinearColor::White);
        if(i&&k) {const int a=P.Num()-1; I.Append({a-9,a-1,a,a-9,a,a-8});}
    }
    H.Bow->CreateMeshSection_LinearColor(0,P,I,N,UV,Fade,TArray<FProcMeshTangent>(),false,false);
    H.BowGlow=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Rainbow")),Pawn);
    H.Bow->SetMaterial(0,H.BowGlow);
    H.Bow->SetVisibility(false);

    H.Ambient=NewObject<USkyLightComponent>(Pawn);
    H.Ambient->SetupAttachment(Pawn->GetRootComponent());
    H.Ambient->SetMobility(EComponentMobility::Movable);
    H.Ambient->bRealTimeCapture=true;
    H.Ambient->Intensity=1.f;
    // Light that bounces up from grass and roads: without it every underside is dead grey.
    H.Ambient->bLowerHemisphereIsBlack=true;
    H.Ambient->LowerHemisphereColor=FLinearColor(.1f,.12f,.07f);
    H.Ambient->RegisterComponent();
    H.Haze=Part<UExponentialHeightFogComponent>();
    H.Haze->SetFogDensity(.0041f);
    H.Haze->SetFogHeightFalloff(.065f);
    H.Haze->SetStartDistance(10500.f);
    // The fog reaches past the farthest cloud, and stops short of the dome that carries the stars.
    H.Haze->SetFogCutoffDistance(6.e7f);
    H.Haze->SetFogInscatteringColor(FLinearColor::Black);
    // Sunbeams through the haze by day, cones of light under the lamps at night.
    H.Haze->SetVolumetricFog(true);
    H.Haze->SetVolumetricFogDistance(26000.f);
    H.Haze->SetVolumetricFogScatteringDistribution(.45f);
    H.Haze->SetVolumetricFogExtinctionScale(1.f);

    // Lights after dark. They are few, and move to whatever is nearest: see UpdateLights.
    const auto Beam=[&](double Outer,double Inner,double Reach,bool Shadows,double Haze) {
        auto* Bulb=NewObject<USpotLightComponent>(Pawn);
        Bulb->SetupAttachment(Pawn->GetRootComponent());
        Bulb->SetMobility(EComponentMobility::Movable);
        Bulb->IntensityUnits=ELightUnits::Candelas;
        Bulb->Intensity=0.f;
        Bulb->AttenuationRadius=float(Reach*100.);
        Bulb->OuterConeAngle=float(Outer);
        Bulb->InnerConeAngle=float(Inner);
        Bulb->CastShadows=Shadows;
        Bulb->VolumetricScatteringIntensity=float(Haze);
        Bulb->RegisterComponent();
        Bulb->SetVisibility(false);
        return Bulb;
    };
    const auto Globe=[&](double Reach,double Haze) {
        auto* Bulb=NewObject<UPointLightComponent>(Pawn);
        Bulb->SetupAttachment(Pawn->GetRootComponent());
        Bulb->SetMobility(EComponentMobility::Movable);
        Bulb->IntensityUnits=ELightUnits::Candelas;
        Bulb->Intensity=0.f;
        Bulb->AttenuationRadius=float(Reach*100.);
        Bulb->CastShadows=false;
        Bulb->VolumetricScatteringIntensity=float(Haze);
        Bulb->RegisterComponent();
        Bulb->SetVisibility(false);
        return Bulb;
    };
    for(int k=0;k<2;k++) {
        H.Headlight[k]=Beam(30.,9.,150.,k==0,1.4);
        H.Headlight[k]->SetLightColor(FLinearColor(1.f,.9f,.74f));
    }
    for(int k=0;k<H.StreetLights;k++) H.Street[k]=Beam(68.,34.,30.,k<H.Shadowed,1.1);
    for(auto*& Bulb:H.CarBeam) { Bulb=Beam(34.,14.,48.,false,.3); Bulb->SetLightColor(FLinearColor(1.f,.9f,.74f)); Bulb->SpecularScale=.22f; }
    for(auto*& Bulb:H.Burst) Bulb=Globe(200.,.6);
    for(auto*& Bulb:H.Blue) Bulb=Globe(45.,1.);
    for(auto*& Bulb:H.Festive) Bulb=Globe(40.,1.);
    // The showroom brings its own lamps, so every ride looks its best at any hour: warm from the front,
    // soft and cool from the other side, and an edge of light from behind.
    for(int k=0;k<3;k++) {
        H.Show[k]=Beam(40.,22.,220.,k==0,0.);
        H.Show[k]->SetLightColor(k==0?FLinearColor(1.f,.95f,.87f):k==1?FLinearColor(.74f,.86f,1.f):FLinearColor(1.f,.98f,.95f));
    }
    H.Lava=Globe(330.,1.2);
    H.Lava->SetRelativeLocation(FVector(VolcanoX,VolcanoY,LavaHeight+26.)*100.);
    H.Lava->SetLightColor(FLinearColor(1.f,.3f,.05f));

    // The look of the picture itself: a little more contrast and colour than plain reality.
    auto& Look=Pawn->Camera->PostProcessSettings;
    Look.bOverride_ColorContrast=Look.bOverride_ColorSaturation=Look.bOverride_ColorGain=Look.bOverride_ColorOffsetShadows=true;
    Look.bOverride_BloomIntensity=Look.bOverride_BloomThreshold=Look.bOverride_VignetteIntensity=true;
    Look.bOverride_LocalExposureHighlightContrastScale=Look.bOverride_LocalExposureShadowContrastScale=Look.bOverride_LocalExposureDetailStrength=true;
    Look.bOverride_AutoExposureBias=Look.bOverride_AmbientOcclusionIntensity=Look.bOverride_LensFlareIntensity=true;
    // Light that finds its way round corners: no pitch-black alleys on a sunny day.
    Look.bOverride_LumenSkylightLeaking=Look.bOverride_LumenDiffuseColorBoost=true;
    Look.bOverride_FilmSlope=Look.bOverride_FilmToe=Look.bOverride_FilmShoulder=Look.bOverride_FilmWhiteClip=true;
    Look.BloomThreshold=-1.f;
    Look.AmbientOcclusionIntensity=.6f;
    Look.LocalExposureHighlightContrastScale=.82f;
    Look.LocalExposureShadowContrastScale=.78f;
    Look.LocalExposureDetailStrength=1.08f;
    Pawn->Cover.Init(0,AIslandPilot::CoverW*AIslandPilot::CoverH);
    Pawn->LayPuddles();
}

// The ground under a paved floor or a pool lies deeper, or it would come through the tiles.
static double Sunken(double X,double Y,double H)
{
#if __has_include("IslandHouse.inl")
    const Inside& Plan=HouseInside;
    const double Px=X-Plan.x, Py=Y-Plan.y;
    if(FMath::Abs(Px)>110. || FMath::Abs(Py)>90.) return H;
    const auto Paved=[&](double Qx,double Qy) {
        // The court is round at its west end (Tools/house/outside.py), though its floor in the plan is not.
        if(Qx<-42. && Qx>-57. && FMath::Abs(Qy)>13. && FMath::Abs(Qy)<28.5 && FVector2D(Qx+42.,FMath::Abs(Qy)-13.).Size()>13.8) return false;
        for(int i=0;i<Plan.basinCount;i++) { const Basin& B=Plan.basins[i]; if(FMath::Abs(Qx-B.x)<B.halfX && FMath::Abs(Qy-B.y)<B.halfY) return true; }
        for(int i=0;i<Plan.slabCount;i++) { const Slab& S=Plan.slabs[i]; if(S.low<.05 && S.top>-.15 && FMath::Abs(Qx-S.x)<S.halfX && FMath::Abs(Qy-S.y)<S.halfY) return true; }
        return false;
    };
    // Every corner of the four squares around this point has to be covered.
    for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++) if(!Paved(Px+i*1.95,Py+j*1.95)) return H;
    return H-3.2;
#else
    return H;
#endif
}

// A point of the land, counted in quarters of a square. Where a finely cut square meets a coarse one,
// the points between lie on the straight edge of the coarse one, so there is never a gap.
double FIslandBuilder::LandPoint(int Gx,int Gy) const
{
    const int Cx=Gx>>2, Cy=Gy>>2, A=Gx&3, B=Gy&3;
    if(!A && !B) return LandZ[Cy*(LandNX+1)+Cx];
    if(!A || !B) {
        const int Step=A?FMath::Max(LandStep(Cx,Cy),LandStep(Cx,Cy-1)):FMath::Max(LandStep(Cx,Cy),LandStep(Cx-1,Cy));
        const int Over=(A?A:B)%Step;
        if(Over) return A?FMath::Lerp(LandPoint(Gx-Over,Gy),LandPoint(Gx-Over+Step,Gy),double(Over)/Step)
                         :FMath::Lerp(LandPoint(Gx,Gy-Over),LandPoint(Gx,Gy-Over+Step),double(Over)/Step);
    }
    return LandFine[Gy*LandRow+Gx];
}
void FIslandBuilder::LandLower(int Gx,int Gy,double By)
{
    const int Cx=Gx>>2, Cy=Gy>>2, A=Gx&3, B=Gy&3;
    if(!A && !B) { LandZ[Cy*(LandNX+1)+Cx]-=By; return; }
    if(!A || !B) {
        const int Step=A?FMath::Max(LandStep(Cx,Cy),LandStep(Cx,Cy-1)):FMath::Max(LandStep(Cx,Cy),LandStep(Cx-1,Cy));
        const int Over=(A?A:B)%Step;
        if(Over) {
            if(A) { LandLower(Gx-Over,Gy,By); LandLower(Gx-Over+Step,Gy,By); }
            else { LandLower(Gx,Gy-Over,By); LandLower(Gx,Gy-Over+Step,By); }
            return;
        }
    }
    LandFine[Gy*LandRow+Gx]-=By;
}
// The triangle over this spot: its three points and how much each of them counts.
template<class F> void FIslandBuilder::LandCorner(double X,double Y,F&& Use) const
{
    const double Ix=FMath::Clamp(LandIndex(X)+LandNX/2,0.,LandNX-1.e-6), Iy=FMath::Clamp(LandIndex(Y)+LandNY/2,0.,LandNY-1.e-6);
    const int Cx=int(Ix), Cy=int(Iy), Step=LandStep(Cx,Cy), Cut=4/Step;
    const double Fx=(Ix-Cx)*Cut, Fy=(Iy-Cy)*Cut;
    const int Sx=FMath::Min(int(Fx),Cut-1), Sy=FMath::Min(int(Fy),Cut-1);
    const double U=Fx-Sx, V=Fy-Sy;
    const int Gx=Cx*4+Sx*Step, Gy=Cy*4+Sy*Step;
    Use(Gx,Gy,1.-FMath::Max(U,V)); Use(Gx+Step,Gy+Step,FMath::Min(U,V));
    if(U<V) Use(Gx,Gy+Step,V-U); else Use(Gx+Step,Gy,U-V);
}
double FIslandBuilder::Drawn(double X,double Y) const
{
    double H=0.;
    LandCorner(X,Y,[&](int Gx,int Gy,double Share) { H+=LandPoint(Gx,Gy)*Share; });
    return H;
}

// Every road and floor that lies on the land keeps the land below itself, over its whole width. And
// where the land falls away beside a road, the road stands on a low wall instead of hanging in the air.
void FIslandBuilder::Roadbed()
{
    int Pressed=0;
    for(const FFloor& F:Floors) {
        const FRotationMatrix Axes(F.Rot);
        const FVector Long=Axes.GetUnitAxis(EAxis::X), Across=Axes.GetUnitAxis(EAxis::Y), Up=Axes.GetUnitAxis(EAxis::Z);
        const FVector Top=F.At+Up*(F.Size.Z*.5);
        const int Nx=FMath::Max(1,FMath::CeilToInt(F.Size.X/.9)), Ny=FMath::Max(1,FMath::CeilToInt(F.Size.Y/.9));
        const double Deep=F.bWay?.06:.03;
        for(int i=0;i<=Nx;i++) {
            const FVector Line=Top+Long*((double(i)/Nx-.5)*(F.Size.X+.2));
            // Where the land lies well over the middle of a road it is a tunnel, and stays what it is.
            if(Drawn(Line.X,Line.Y)>Line.Z+1.5) continue;
            for(int j=0;j<=Ny;j++) {
                const FVector P=Line+Across*((double(j)/Ny-.5)*(F.Size.Y+.2));
                const double Over=Drawn(P.X,P.Y)-(P.Z-Deep);
                if(Over<=0. || Over>4.) continue;
                LandCorner(P.X,P.Y,[&](int Gx,int Gy,double) { LandLower(Gx,Gy,Over); });
                Pressed++;
            }
        }
    }
    int Banks=0;
    const TArray<FFloor> Laid=MoveTemp(Floors);
    Floors.Reset();
    for(const FFloor& F:Laid) {
        if(!F.bWay || F.Size.X*F.Size.Y<12.) continue;
        const FRotationMatrix Axes(F.Rot);
        const FVector Long=Axes.GetUnitAxis(EAxis::X), Across=Axes.GetUnitAxis(EAxis::Y), Up=Axes.GetUnitAxis(EAxis::Z);
        const FVector Under=F.At-Up*(F.Size.Z*.5);
        double Gap=0.;
        const int Nx=FMath::Max(1,FMath::CeilToInt(F.Size.X/3.));
        for(int i=0;i<=Nx;i++) for(double S:{-1.,1.}) {
            const FVector P=Under+Long*((double(i)/Nx-.5)*F.Size.X)+Across*(S*(F.Size.Y*.5-.1));
            const double Land=Drawn(P.X,P.Y);
            if(Land>.2) Gap=FMath::Max(Gap,P.Z-Land);
        }
        if(Gap<.02 || Gap>6.) continue;
        const double H=Gap+.4;
        Put(Box,0x9a968c,Under-Up*(H*.5-.05),{F.Size.X-.02,F.Size.Y-.3,H},F.Rot);
        Banks++;
    }
    Floors.Empty();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_LAND %d floors, %d points pressed down, %d road banks"),Laid.Num(),Pressed,Banks);
}

namespace island::shape { bool Sill(double x,double y,double& z); }      // IslandShape.cpp
void FIslandBuilder::GroundMesh()
{
    // Match the simulation's coast and passes, in individually culled tiles.
    constexpr int Span=LandSpan,NX=LandNX,NY=LandNY;
    const auto Coordinate=[](int I) { return LandAt(I); };
    const auto Height=[](double Wx,double Wy) {
        double H=TownLand(Wx,Wy,Sunken(Wx,Wy,Terrain(Wx,Wy)));
        if(double Road=0.;shape::Sill(Wx,Wy,Road)) H=FMath::Min(H,Road-.06);      // (bruggen: points of rock stood on the road in the mouth of the Dassentunnel)
        // Recess the coarse meadow grid under the driveways, including the
        // vertices just outside the edges of the asphalt on a cross slope.
        if(Wx>-790. && Wx<-130. && Wy>230. && Wy<566.) {
            const int Lane=Wx<-500.?0:1;
            double Distance=0.,Grade=0.;
            if(Beside(Drive(Lane),false,Wx,Wy,10.,Distance,Grade))
                H-=.105*(1.-FMath::SmoothStep(4.,10.,Distance));
        }
        // The squares are twelve metres wide out here. On a slope they would stick through the racetrack.
        if(H>Ground+.12 && Wx<at::racebaan.X(-2780.) && Wx>at::racebaan.X(-3540.)) H-=.5*(1.-FMath::SmoothStep(18.,27.,TrackDistance(Wx,Wy)));
        return H;
    };
    auto& Z=LandZ;
    Z.SetNumUninitialized((NX+1)*(NY+1));
    LandFine.SetNumUninitialized(LandRow*(4*NY+1));
    LandCut.Init(1,NX*NY);
    Height(0.,0.);
    ParallelFor(NY+1,[&](int32 Y) {
        for(int X=0;X<=NX;X++) Z[Y*(NX+1)+X]=Height(Coordinate(X-NX/2),Coordinate(Y-NY/2));
    });
    // Cut a square finer where its two flat halves would lie apart from the real land: a hand's breadth
    // is too much beside anything that was built, a step of the stairs in the wild.
    ParallelFor(NY,[&](int32 Cy) {
        const double Y0=Coordinate(Cy-NY/2),Dy=(Coordinate(Cy-NY/2+1)-Y0)*.25;
        for(int Cx=0;Cx<NX;Cx++) {
            const double* C=&Z[Cy*(NX+1)+Cx];
            if(FMath::Max(FMath::Max(C[0],C[1]),FMath::Max(C[NX+1],C[NX+2]))<-1.5) continue;
            const double X0=Coordinate(Cx-NX/2),Dx=(Coordinate(Cx-NX/2+1)-X0)*.25;
            // The land is let into the cellar of his house: those squares are right as they are.
            if(FMath::Abs(X0+715.)<100. && FMath::Abs(Y0-520.)<80.) continue;
            bool Built=false;
            for(double Y=Y0-3.;Y<Y0+Dy*4.+3. && !Built;Y+=2.) for(double X=X0-3.;X<X0+Dx*4.+3. && !Built;X+=2.) Built=(Pawn->GroundAt(X,Y)&3)!=0;
            Built=Built || dino::Near(X0,Y0);          // the land of the dinosaurs is full of small hollows and banks
            Built=Built || shape::Shelved(X0+Dx*2.,Y0+Dy*2.)>.02;      // and a shelf of rock of pools
            if(!Built && FMath::Max(Dx,Dy)<2.) continue;     // both ways: north and south of the middle they are four metres by twelve, and he stood up to his hair in the snow there
            double H[5][5];
            for(int j=0;j<5;j++) for(int i=0;i<5;i++) H[j][i]=i%4 || j%4?Height(X0+Dx*i,Y0+Dy*j):C[(j/4)*(NX+1)+i/4];
            int Cut=4;
            for(int Step:{4,2}) {
                double Off=0.;
                for(int j=0;j<5;j++) for(int i=0;i<5;i++) {
                    const int A=FMath::Min(i/Step*Step,4-Step),B=FMath::Min(j/Step*Step,4-Step);
                    const double U=double(i-A)/Step,V=double(j-B)/Step;
                    const double Flat=U<V?H[B][A]+(H[B+Step][A+Step]-H[B+Step][A])*U+(H[B+Step][A]-H[B][A])*V
                                         :H[B][A]+(H[B][A+Step]-H[B][A])*U+(H[B+Step][A+Step]-H[B][A+Step])*V;
                    Off=FMath::Max(Off,FMath::Abs(Flat-H[j][i]));
                }
                if(Off<(Built?.05:.3)) { Cut=4/Step; break; }
            }
            if(Cut==1) continue;
            LandCut[Cy*NX+Cx]=uint8(Cut);
            for(int j=0;j<4;j++) for(int i=0;i<4;i++) LandFine[(Cy*4+j)*LandRow+Cx*4+i]=float(H[j][i]);
        }
    });
    Roadbed();
    // A tunnel is open land up to 18 m behind its mouth; from there the hill goes over it. The land has only one
    // height for every place, so it stood like a wall across the rails there. Those triangles are left out, and
    // Railroad() builds what stands round the hole.
    TArray<FVector2D> Bores;
    for(const RailSpan& Each:RailSpans()) if(Each.on==Footing::Tunnel) for(double S:{Each.from+18.,Each.to-18.}) { const RailPoint P=RailAt(S); Bores.Add({P.x,P.y}); }
    for(const auto& Hall2:shape::Halls()) for(int End=0;End<2;End++) if(End?Hall2.open1:Hall2.open0) { const size_t N=Hall2.line.size(); double Far=0.; for(size_t k=1;k<N;k++) { const Waypoint &A=Hall2.line[End?N-k:k-1],&B=Hall2.line[End?N-1-k:k]; Far+=FMath::Sqrt(FMath::Square(B.x-A.x)+FMath::Square(B.y-A.y)); if(Far>=12. || k+1==N) { Bores.Add({B.x,B.y}); break; } } }
    const auto Bored=[&Bores](const FVector& A,const FVector& B,const FVector& C) {
        const FVector Mid=(A+B+C)/300.;
        if(!Bores.ContainsByPredicate([&](const FVector2D& P) { return FVector2D::DistSquared(P,FVector2D(Mid))<900.; })) return false;
        for(int i=0;i<=6;i++) for(int j=0;i+j<=6;j++) {
            const FVector P=(A*i+B*j+C*(6-i-j))/600.;
            if(shape::Mouth(P.X,P.Y,P.Z)) return true;       // a cave, or the tunnel of a road
            double S=0.,Off=0.,Rails=0.;
            if(!RailNear(P.X,P.Y,Rail::Bore+.1,S,Off,Rails) || P.Z<Rails-.35 || P.Z>Rails+6.8) continue;
            const RailSpan* In=RailSpanAt(S);
            if(In && In->on==Footing::Tunnel && FMath::Min(S-In->from,In->to-S)>1.5) return true;
        }
        return false;
    };
    // The sand yards lie in squares of their own: there the land changes while he plays.
    const auto Dug=[this](const FVector& A,const FVector& C) {
        const double X=(A.X+C.X)*.005,Y=(A.Y+C.Y)*.005;
        for(const auto& S:Pawn->Game.yards.sites) if(S.pit.In(X,Y)) return true;
        return false;
    };
    // And round them the grass is gone: sand, with a ragged edge.
    const auto Trodden=[](double X,double Y) {
        if(Work::Acre(X,Y,1.)) return .62;                                     // stubble
        if(!Work::Yard(X,Y,3.)) return 0.;
        return Work::Yard(X,Y,-1.5+2.*FMath::PerlinNoise2D(FVector2D(X,Y)*.21))?1.:.35;
    };
    // The land lies a little lower under the railway, but that is no beach: there it stays green up to the stones of the track.
    const auto Beached=[](double X,double Y,double H) {
        double S=0.,Off=0.,Rails=0.;
        if(H>2.85 || H<1.2 || !RailNear(X,Y,17.,S,Off,Rails) || FMath::Abs(Rails-H-.85)>1.1) return 1.;
        return FMath::SmoothStep(11.,17.,FMath::Abs(Off));
    };
    // From sand to grass within sixty centimetres of height: on a bank that is steeper than that from one point to the next, every point is either all sand or all grass, and the
    // border went through the triangles like the teeth of a saw. There the change is as wide as the bank rises over two points, and lies a little lower. (vorm)
    const auto Sandy=[this](double X,double Y,double H,double Side) {
        if(H>=5.7 || H<-3.3) return H<0.?1.:0.;
        const double Rise=FMath::Min(4.,.5*FMath::Sqrt(FMath::Square(Drawn(X+Side,Y)-Drawn(X-Side,Y))+FMath::Square(Drawn(X,Y+Side)-Drawn(X,Y-Side))));
        return .46+(2.566-.25*Rise-H)/FMath::Max(1./1.62,2.2*Rise);      // .46 is where the ground's own paint (M_Meadow) turns from grass to sand
    };
    auto* SurfaceMat=Pawn->Living(MaterialNamed(TEXT("Meadow")));
    struct FTile { TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV,Country; TArray<FLinearColor> Colors; };
    int Triangles=0;
    for (int TY=0;TY<NY;TY+=Span) {
        FTile Tiles[NX/Span];
        ParallelFor(NX/Span,[&](int32 Nth) {
            FTile& T=Tiles[Nth];
            const int TX=Nth*Span;
            // Far under water one point in four is enough.
            bool Above=false;
            for(int j=0;j<=Span && !Above;j+=2) for(int i=0;i<=Span && !Above;i+=2) Above=Z[(TY+j)*(NX+1)+TX+i]>-14.;
            TArray<int32> Known;
            constexpr int Side=Span*4+1;
            Known.Init(-1,Side*Side);
            const auto Vertex=[&](int Lx,int Ly) {
                int32& Id=Known[Ly*Side+Lx];
                if(Id>=0) return Id;
                const int Gx=TX*4+Lx, Gy=TY*4+Ly, xx=Gx>>2, yy=Gy>>2, k=yy*(NX+1)+xx;
                const double X0=Coordinate(xx-NX/2), Y0=Coordinate(yy-NY/2);
                const double X=Gx&3?X0+(Coordinate(xx-NX/2+1)-X0)*(Gx&3)*.25:X0, Y=Gy&3?Y0+(Coordinate(yy-NY/2+1)-Y0)*(Gy&3)*.25:Y0;
                const double H=LandPoint(Gx,Gy);
                FVector Normal;
                if((Gx|Gy)&3) {
                    constexpr double D=3.;
                    Normal=FVector(Drawn(X-D,Y)-Drawn(X+D,Y),Drawn(X,Y-D)-Drawn(X,Y+D),2.*D).GetSafeNormal();
                } else {
                    const double DX=Coordinate(xx-NX/2+1)-Coordinate(xx-NX/2-1), DY=Coordinate(yy-NY/2+1)-Coordinate(yy-NY/2-1);
                    Normal=FVector(xx>0&&xx<NX?(Z[k-1]-Z[k+1])/DX:0.,yy>0&&yy<NY?(Z[k-1-NX]-Z[k+NX+1])/DY:0.,1.).GetSafeNormal();
                }
                Id=T.P.Add(Point(X,Y,H)); T.N.Add(Normal); T.UV.Add({X*.01,Y*.01});
                T.Country.Add({Snowfield(X,Y,H),FMath::Max(Desert(X,Y),shape::RedRock(X,Y)*FMath::SmoothStep(.10,.24,1.-Normal.Z))});      // the cliffs of the layered plateau are red, whatever grows on top
                const double Shade=FMath::PerlinNoise2D(FVector2D(X,Y)*.012)*.52+
                    FMath::PerlinNoise2D(FVector2D(X,Y)*.0035)*.81+.47;
                const double Reef=H<14.?shape::Shelved(X,Y):0.;      // the shelves with pools are bare rock
                const double Stone=FMath::Max(FMath::Clamp((H-136.)*.004+(1.-Normal.Z)*2.13+Shade*.11,0.,1.),Reef*.86);
                T.Colors.Emplace(float(Stone),float(FMath::Clamp(.18+Shade*.79,.28,1.)),float((dino::Near(X,Y)?dino::Shore(X,Y,H):FMath::Clamp(FMath::Max3(island::wijk::Planned(X,Y)?0.:Sandy(X,Y,H,FMath::Max(Coordinate(xx-NX/2+1)-X0,Coordinate(yy-NY/2+1)-Y0)*.25*LandStep(xx,yy))*Beached(X,Y,H),Strand(X,Y),Trodden(X,Y)),0.,1.))*(1.-Reef)),1.f);
                return Id;
            };
            const int Leap=Above?1:2;
            for(int j=0;j<Span;j+=Leap) for(int i=0;i<Span;i+=Leap) {
                const int Step=Above?LandStep(TX+i,TY+j):8;
                for(int b=0;b<4*Leap;b+=Step) for(int a=0;a<4*Leap;a+=Step) {
                    const int Lx=i*4+a,Ly=j*4+b;
                    const int32 A=Vertex(Lx,Ly),B=Vertex(Lx,Ly+Step),C=Vertex(Lx+Step,Ly+Step),D=Vertex(Lx+Step,Ly);
                    if(Above && Dug(T.P[A],T.P[C])) continue;
                    if(Above && Bores.Num()) {
                        if(!Bored(T.P[A],T.P[B],T.P[C])) T.I.Append({A,B,C});
                        if(!Bored(T.P[A],T.P[C],T.P[D])) T.I.Append({A,C,D});
                    } else T.I.Append({A,B,C,A,C,D});
                }
            }
        });
        for(FTile& T:Tiles) {
            auto* Land=Part<UProceduralMeshComponent>();
            Land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Land->CreateMeshSection_LinearColor(0,T.P,T.I,T.N,T.UV,T.Country,TArray<FVector2D>(),TArray<FVector2D>(),T.Colors,TArray<FProcMeshTangent>(),false,false);
            Land->SetMaterial(0,SurfaceMat);
            Triangles+=T.I.Num()/3;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_LAND %d triangles"),Triangles);
    // Distance from the beach, shared across tile boundaries. The same tide material
    // covers the open ocean, inlets and lake shores without a hard colour transition.
    const int Stride=NX+1;
    TArray<float> Shore;
    Shore.Reserve(Z.Num());
    for (double H:Z) Shore.Add(H>=0.?0.f:680.f);
    for (int Step:{1,-1}) {
        for(int y=Step>0?0:NY;y>=0 && y<=NY;y+=Step) {
            const float DY=FMath::Abs(Coordinate(y-NY/2)-Coordinate(y-NY/2-Step));
            for(int x=Step>0?0:NX;x>=0 && x<=NX;x+=Step) {
                const int k=y*Stride+x;
                if(!Shore[k]) continue;
                const float DX=FMath::Abs(Coordinate(x-NX/2)-Coordinate(x-NX/2-Step));
                const bool HasX=x-Step>=0 && x-Step<=NX,HasY=y-Step>=0 && y-Step<=NY;
                if(HasX) Shore[k]=FMath::Min(Shore[k],Shore[k-Step]+DX);
                if(HasY) Shore[k]=FMath::Min(Shore[k],Shore[k-Stride*Step]+DY);
                if(HasX && HasY) Shore[k]=FMath::Min(Shore[k],Shore[k-Step-Stride*Step]+FMath::Sqrt(DX*DX+DY*DY));
            }
        }
    }
    // The river and the swamp of the dinosaurs are narrower than the squares of the sea: without this their whole surface would be surf.
    TArray<float> Sunk; Sunk.SetNumUninitialized(Z.Num());
    for(int k=0;k<Z.Num();k++) {
        Sunk[k]=float(FMath::Max(-2.,-Z[k]));
        const double X=Coordinate(k%Stride-NX/2),Y=Coordinate(k/Stride-NY/2),Calm=FMath::Max(shape::Shelved(X,Y),dino::Near(X,Y)?dino::Calm(X,Y):Z[k]<.5?shape::Calm(X,Y):0.);      // and the rivers of the big island, and the pools in the rocks at the edge of the sea: white slabs of surf lay in them
        // So are the canals of the city, and their banks are walls: no beach, no foam.
        if(wijk::Planned(X,Y) && wijk::Canalside(wijk::Of(wijk::TownAt(X,Y)),X,Y,40.)<36.) { Sunk[k]=float(FMath::Max(2.2,-Z[k])); Shore[k]=FMath::Max(90.f,Shore[k]); }
        if(Calm>0.) { Sunk[k]=float(FMath::Lerp(double(Sunk[k]),FMath::Max(1.25,-Z[k]),Calm)); Shore[k]=float(FMath::Lerp(double(Shore[k]),FMath::Max(60.,double(Shore[k])),Calm)); }
    }
    // The water itself: clear, so he sees the sand, the weed and the fish. Every point knows how
    // deep it is there and how far the beach is, for the foam that rolls up to it.
    auto* Ocean=Pawn->Living(MaterialNamed(TEXT("Ocean")));
    auto& Swelling=Pawn->Ocean;
    Swelling.Across=NX/2+1; Swelling.Down=NY/2+1;
    Swelling.Depth.SetNumUninitialized(Swelling.Across*Swelling.Down); Swelling.Shore.SetNumUninitialized(Swelling.Across*Swelling.Down);
    for(int j=0;j<Swelling.Down;j++) for(int i=0;i<Swelling.Across;i++) {
        const int k=j*2*Stride+i*2;
        Swelling.Depth[j*Swelling.Across+i]=Sunk[k]; Swelling.Shore[j*Swelling.Across+i]=Shore[k];
    }
    for (int TY=0;TY<NY;TY+=Span*2) for (int TX=0;TX<NX;TX+=Span*2) {
        TArray<FVector> P,N;
        TArray<FVector2D> Grid;
        TArray<int32> I;
        TArray<FVector2D> UV,Depth;
        bool Wet=false;
        for(int j=0;j<=Span;j++) for(int i=0;i<=Span;i++) {
            const int xx=TX+i*2, yy=TY+j*2,k=yy*Stride+xx;
            const double X=Coordinate(xx-NX/2),Y=Coordinate(yy-NY/2);
            P.Add(Point(X,Y,0)); N.Add(FVector::UpVector); UV.Add({X*.01,Y*.01}); Grid.Add({double(xx/2),double(yy/2)});
            Depth.Add({double(Sunk[k]),double(Shore[k])});
            Wet|=Z[k]<.5;
            if(i && j) {
                const int a=P.Num()-1;
                I.Append({a-Span-2,a-1,a,a-Span-2,a,a-Span-1});
            }
        }
        if(!Wet) continue;
        auto* Sheet=Part<UProceduralMeshComponent>();
        Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sheet->SetCastShadow(false);
        Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,Depth,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Sheet->SetMaterial(0,Ocean);
        Pawn->Waters.Add(Sheet);
        const FBox2D Box(FVector2D(P[0].X,P[0].Y)*.01,FVector2D(P.Last().X,P.Last().Y)*.01);
        Swelling.Still.Add({Sheet,MoveTemp(P),MoveTemp(Grid),Box});
    }
    // Round that lies a ring as wide as he can ever sail, in pieces small enough to go down under the waves, and the last
    // ring of it runs far out, so that from the space station the sea reaches the horizon.
    const double EndX=Coordinate(NX/2),EndY=Coordinate(NY/2);
    const auto Ring=[&](const TArray<double>& Xs,const TArray<double>& Ys) {
        TArray<FVector> P,N; TArray<FVector2D> UV,Depth; TArray<int32> I;
        for(double Y:Ys) for(double X:Xs) {
            const auto Near=[](double V,int Count) { const double A=FMath::Abs(V); return FMath::Clamp(Count/2+FMath::RoundToInt((V<0.?-1.:1.)*(A<896.?A*.25:224.+(A-896.)/12.)),0,Count); };
            const int k=Near(Y,NY)*Stride+Near(X,NX);
            P.Add(Point(X,Y,0)); N.Add(FVector::UpVector); UV.Add({X*.01,Y*.01}); Depth.Add({FMath::Max(-2.,-Z[k]),double(Shore[k])});
        }
        const int Row=Xs.Num();
        for(int j=1;j<Ys.Num();j++) for(int i=1;i<Row;i++) { const int c=j*Row+i; I.Append({c-Row-1,c-1,c,c-Row-1,c,c-Row}); }
        auto* Sheet=Part<UProceduralMeshComponent>();
        Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sheet->SetCastShadow(false);
        Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,Depth,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Sheet->SetMaterial(0,Ocean);
        Pawn->Waters.Add(Sheet);
        const FBox2D Box(FVector2D(P[0].X,P[0].Y)*.01,FVector2D(P.Last().X,P.Last().Y)*.01);
        Swelling.Still.Add({Sheet,MoveTemp(P),TArray<FVector2D>(),Box,48.});
    };
    // A few metres over the edge of the rest, so that no slit can open between the two.
    constexpr double Last=world::HalfX+1152.,Horizon=120000.;
    TArray<double> Wide,Tall,Right,Left,Top,Low;
    Wide.Add(-Horizon); for(int i=-180;i<=180;i++) Wide.Add(i*Last/180.); Wide.Add(Horizon);
    for(int i=-114;i<=114;i++) Tall.Add(i*EndY/114.);
    const auto Outward=[&](double End,double Way) { TArray<double> Out; Out.Add(Way*(End-6.)); for(int i=1;i<=40;i++) if(End+i*48.<=Last) Out.Add(Way*(End+i*48.)); Out.Add(Way*Horizon); if(Way<0.) Algo::Reverse(Out); return Out; };
    Right=Outward(EndX,1.); Left=Outward(EndX,-1.); Top=Outward(EndY,1.); Low=Outward(EndY,-1.);
    Ring(Wide,Top); Ring(Wide,Low); Ring(Right,Tall); Ring(Left,Tall);
    Swelling.Moving=Part<UProceduralMeshComponent>();
    Swelling.Moving->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Swelling.Moving->SetCastShadow(false);
    Swelling.Moving->SetMaterial(0,Ocean);
    Swelling.Moving->SetVisibility(false);
    // Beyond the bottom that was drawn lies one more, in the dark.
    // In four pieces, with a hole where the treasure hall lies deeper still (IslandTochtHol.h: Droog): in one piece it ran right through that hall, a flat green ceiling over the gold.
    constexpr double West=tocht::hol::SchatX-34.,East=tocht::hol::SchatX+34.,North=tocht::hol::SchatZ_-44.,South=tocht::hol::SchatN+24.,Far=17000.;
    for(const auto& P:{FVector4(-Far,West,-Far,Far),FVector4(East,Far,-Far,Far),FVector4(West,East,-Far,North),FVector4(West,East,South,Far)})
        Moving(nullptr,Box,0x24424a,{(P.X+P.Y)*.5,(P.Z+P.W)*.5,-41.},{P.Y-P.X,P.W-P.Z,1.})->SetCastShadow(false);
}

void FIslandBuilder::Tree(double X,double Y,double H,bool Collider)
{
    if(InPark(X,Y)) return;
    if(Terrain(X,Y)<2.1) return;
    // The draws stay the same whatever stands there, so every other tree keeps its place.
    Random.FRand();
    const double Turn=Random.FRandRange(-180.,180.);
    if(bDry) return;
    if(!bPlanting && Cleared(X,Y)) return;
    Saplings.Add({X,Y,H,Turn,Collider,Species});
}

#include "IslandRoofs.inl"
#include "IslandWegen.inl"
#include "IslandVondsten.inl"
#include "IslandRivers.inl"
#include "IslandBruggen.inl"
#include "IslandBruggenWeg.inl"
#include "IslandKit.inl"
#include "IslandNatuur.inl"
#if __has_include("IslandNoord.inl")
#include "IslandNoord.inl"
#else
void FIslandBuilder::Noord() {}
#endif
#if __has_include("IslandZuid.inl")
#include "IslandZuid.inl"
#else
void FIslandBuilder::Zuid() {}
#endif
#include "IslandGrowth.inl"

void FIslandBuilder::Roadway()
{
    auto RoadStrip=[&](double X,double Y,double Length,double Width,double Angle) {
        Put(Box,Road,{X,Y,2.95},{Length,Width,.18},FRotator(0.,Angle,0.));
        for (double i=-Length*.5+5.;i<Length*.5-2.;i+=10.) {
            const double A=FMath::DegreesToRadians(Angle);
            Put(Box,White,{X+i*FMath::Cos(A),Y+i*FMath::Sin(A),3.051},{4.,.20,.02},FRotator(0.,Angle,0.));
        }
    };
    RoadStrip(-534.,0.,180.,15.4,0.);
    RoadStrip(-326.,0.,62.,15.4,0.);
    RoadStrip(-500.,-7.,190.,13.,90.);   // as far as the avenue: beyond it lies the hill
    RoadStrip(-453.,83.,107.,12.,0.);
    RoadStrip(-404.,91.,25.,12.,90.);
    RoadStrip(130.,-90.,1270.,23.4,0.);
    RoadStrip(130.,83.,1270.,14.,0.);
    for(double X:{-329.,-65.,180.,466.,650.}) RoadStrip(X,-4.,177.,13.,90.);
    RoadStrip(633.,0.,166.,18.,0.);
    RoadStrip(111.,0.,487.,14.,0.);
    for (double Side:{-1.,1.}) {
        Put(Box,0xcac9be,{-534.,Side*6.86,3.055},{180.,.16,.025});
        for (int i=0;i<98;i++) {
            const double X=-612.+i*3.13;
            if ((X> -445. && X< -349.) || FMath::Abs(X+500.)<12. || FMath::Abs(X+329.)<9.) continue;
            Wall(X,Side*7.75,3.09,.55,3.86);
            Weak(Brittle::Barrier,[&]{
                Put(Barrier,0,{X,Side*7.75,3.04},{2.,1.,.98},FRotator(0,Side>0?0:180,0));
                if (i%4==0) Put(Box,0xca732b,{X-.32,Side*7.56,3.75},{.14,.06,.12});
            },LastWall());
            if (i%8==0) Weak(Brittle::Lamp,[&]{
                Put(Cylinder,0x59636a,{X,Side*8.42,7.36},{.15,.15,8.72});
                Put(Cylinder,Grey,{X,Side*7.11,11.67},{.1,.1,2.85},FRotator(0,0,90));
                Put(Box,Ink,{X,Side*5.82,11.64},{.46,1.23,.14});
                Put(Box,White,{X,Side*5.82,11.56},{.39,1.06,.04},FRotator::ZeroRotator,false);
                Lantern({X,Side*5.82,11.4},FLinearColor(1.f,.78f,.5f),620.,.42);
            });
        }
        for (int i=0;i<92;i++) {
            const double X=Random.FRandRange(-655.,-328.),Y=Side*Random.FRandRange(13.,74.);
            if (FMath::Abs(X+500.)<14. || FMath::Abs(X+329.)<12. || X> -347. || (X>-503. && X<-448. && FMath::Abs(Y)<20.)) continue;
            if (i%4) Tree(X,Y,Random.FRandRange(6.,17.));
            else if(Terrain(X,Y)>2.6) Palm(X,Y,Random.FRandRange(.88,1.66));
        }
        for(int j=0;j<8;j++) if(j<5) Palm(-611.+j*22.,Side*10.6,Random.FRandRange(1.02,1.66));
        for (int i=0;i<1700;i++) {
            const double X=Random.FRandRange(-630.,-313.),Y=Side*Random.FRandRange(8.3,25.);
            if (FMath::Abs(X+500.)<9. || FMath::Abs(X+329.)<9. || Terrain(X,Y)<2.6) continue;
            const double Z=Terrain(X,Y);
            if (i%13==0) Put(Shrub,0,{X,Y,Z-.09},FVector(Random.FRandRange(.6,1.46)),FRotator(0,i*31.,0));
            else Put(Grass,0,{X,Y,Z-.02},FVector(Random.FRandRange(1.7,3.3)),FRotator(0,i*33.,0));
        }
    }
    for(double Side:{-1.,1.}) {
        // Blue wayfinding signs at the fork to the mountain road and harbor.
        const double Y=Side*8.46;
        for(double K:{-1.,1.}) Put(Cylinder,Grey,{-520.,Y+K*1.43,4.79},{.095,.095,3.54});
        Put(Box,White,{-520.,Y,6.32},{.19,4.92,1.58});
        Put(Box,0x12416a,{-520.11,Y,6.32},{.065,4.77,1.44});
        Label(Side<0.?TEXT("Bergpas"):TEXT("Haven"),{-520.18,Y-Side*.51,6.32},.72);
        Put(Box,White,{-520.19,Y+Side*1.48,6.32},{.018,1.04,.106});
        for(double K:{-1.,1.}) Put(Box,White,{-520.19,Y+Side*1.84,6.32+K*.15},{.02,.52,.11},FRotator(0,0,K*Side*40.));
    }
    const double Run=JumpEnd-JumpStart;
    const double Slope=FMath::RadiansToDegrees(FMath::Atan2(JumpRise,Run));
    const double Mid=(JumpStart+JumpEnd)*.5;
    const double L=FMath::Sqrt(JumpRise*JumpRise+Run*Run);
    Put(Box,Road,{Mid,0.,Ground+JumpRise*.5-.3},{L,20.,.76},FRotator(Slope,0,0));
    for (int i=0;i<13;i++) {
        const double X=JumpStart+Run*(i+.5)/13.,Z=Surface(X,0.);
        // Each step ends below the asphalt at its own low side, or it shows as a dark rib across the ramp.
        const double Step=Z-Ground-JumpRise/26.-.26;
        if(Step>.1) Put(Box,Concrete,{X,0.,Ground+Step*.5},{Run/13.+.03,19.94,Step});
        for(double Side:{-1.,1.}) {
            Put(Box,0x545e62,{X,Side*7.65,Z+.17},{.13,.14,1.04});
            if (i%3==0) Put(Box,Yellow,{X,Side*7.65,Z+.67},{.19,.18,.17});
        }
    }
    for (double Side:{-1.,1.}) {
        Put(Box,0x848887,{Mid,Side*7.65,Ground+JumpRise*.5+.58},{L,.21,.33},FRotator(Slope,0,0));
        Put(Box,0xe2b04c,{Mid,Side*6.86,Ground+JumpRise*.5+.14},{L,.18,.038},FRotator(Slope,0,0));
    }
    for (double X:{-187.,462.}) {
        const double Span=X<0.?250.:320.;
        // The asphalt and its paint: WerfField (IslandWerfVeld.inl). No posts where the taxiways come onto the runways.
        for(double dx=-Span*.5;dx<=Span*.5;dx+=12.) for(double S:{-1.,1.}) {
            if(S<0. && (X>0.?FMath::Abs(X+dx-Werf::TurnX)<17.:FMath::Abs(FMath::Abs(dx)-92.)<13.)) continue;
            if(S<0. && FMath::Abs(X+dx-Windhal::X)<11.) continue;      // the way in to the wind hall
            Weak(Brittle::Bollard,[&]{
                Put(Cylinder,Ink,{X+dx,S*19.,3.35},{.32,.32,.7});
                Put(Sphere,Yellow,{X+dx,S*19.,3.74},{.46,.46,.36},FRotator::ZeroRotator,false);
                Lantern({X+dx,S*19.,3.9},FLinearColor(1.f,.72f,.2f),0.,.3);
            });
        }
    }
    // Hangars and a control tower beside the take-off strip.
    Hangars();
    Label(TEXT("WESTHAVEN    /    AIRFIELD"),{-290.,-54.,11.6},1.42);
    // The hall between the second strip and the avenue, the stand of the plane and everything on the apron: WerfField (IslandWerfVeld.inl).
    ControlTower(-268.,43.,1);
    for (double S:{-1.,1.}) {
        for(int i=0;i<40;i++) {
            double X=-309.+i*6.12;
            if(S<0. && FMath::Abs(X-Windhal::X)<13.) continue;         // wide open before the wind hall: from the runway he sees the door and walks straight in
            Weak(Brittle::Fence,[&]{
                Put(Cylinder,0x44484a,{X,23.5*S,3.8},{.092,.092,1.57});
                for (double V:{3.49,4.14,4.56}) Put(Box,Grey,{X,23.5*S,V},{6.13,.037,.039});
            });
        }
    }
    for (double Z:{26.,32.}) Put(Cylinder,White,{-268.,43.,Z},{21.,21.,1.1});
    Put(Cylinder,Red,{-268.,43.,35.},{.5,.5,6.});
    Put(Sphere,Red,{-268.,43.,38.},{1.,1.,1.},FRotator::ZeroRotator,false);
}

void FIslandBuilder::Village()
{
    // Open city blocks on both sides of the cross-island road: shops and small offices.
    static const TCHAR* Lots[]={TEXT("building/flats_1960_walkup_a"),TEXT("building/shop_1890_corner_a"),TEXT("building/flats_2000_infill_a"),TEXT("building/cinema_1935_a"),TEXT("building/pub_1935_roadhouse_a"),
        TEXT("building/house_2005_town_a"),TEXT("building/bank_1890_a"),TEXT("building/flats_2035_infill_a"),TEXT("building/post_1905_a"),TEXT("building/building_2050_market_a"),TEXT("building/flats_2000_row_a"),
        TEXT("building/library_1905_a"),TEXT("building/tower_2000_glass_b"),TEXT("building/building_2050_apartments_a"),TEXT("building/garage_1930_a"),TEXT("building/flats_2035_row_a"),TEXT("building/office_1968_curtain_b")};
    int Nth=0;
    for(int i=0;i<10;i++) for(int j:{-2,-1,1,2}) {
        if(i==8 || i==9 || (i==4 && j<0)) continue;
        // The last row stands beside the cross street at 180, not on it.
        const double X=i==7?202.:-38.+i*32., Y=j*31.+(FMath::Abs(j)==2?j*1.5:0.);
        const TCHAR* Lot=Lots[(Nth*5+2)%UE_ARRAY_COUNT(Lots)];
        Put(Box,0x93918a,{X,Y,2.99},{28.,27.,.2});
        // A deep one steps back from the avenue.
        const double Out=FMath::Abs(j)==2?FMath::Max(0.,Footprint(Lot).Y*.5-10.2):0.;
        Centre(Lot,X,Y-FMath::Sign(double(j))*Out,Ground+.08,FMath::Abs(j)==1?(j>0?-90.:90.):(j>0?90.:-90.));
        if(Nth%3==0) StreetLight(X+15.,Y+(j>0?-13.:13.),j>0?-90.:90.,1,Ground);
        Nth++;
    }
    for(int i=0;i<3600;i++) {
        const double X=Random.FRandRange(-702.,880.),Y=Random.FRandRange(-544.,526.),Z=Terrain(X,Y);
        if (FMath::Abs(Y-242.)<17. || FMath::Abs(X+680.)<16. || FMath::Abs(X+141.)<14. || Z<2.8 || FMath::Abs(Y)<119. || (X< -474. && X> -521. && Y> -236.) ||
            (X< -300. && X> -545. && Y>0. && Y<234.)) continue;
        if (X>=-500. && X<=340.) {
            const double T=(X+500.)/840.;
            if (FMath::Abs(Y+90.+242.*FMath::Sin(T*PI)-27.*FMath::Sin(4.*T*PI))<14.) continue;
        }
        const double H=Random.FRandRange(7.,20.);
        if (Z>28. && i%4==0)
            Put(Rock,0,{X,Y,Z-.75},{1.25,1.25,3.8},FRotator(0,i*67.,0));
        else Tree(X,Y,H,i%4==0);
    }
    for (double Side:{-1.,1.}) for(int i=0;i<91;i++) {
        const double X=-308.+i*11.;
        if (X< -95. || FMath::Abs(X+65.)<13. || FMath::Abs(X-180.)<12. ||
              FMath::Abs(X-466.)<12. || FMath::Abs(X-650.)<13.) continue;
        Tree(X,Side*Random.FRandRange(102,112),Random.FRandRange(8,16));
        if (X>214. && X<620. && FMath::Abs(X-466.)>14.) {
            const double Far=Random.FRandRange(43,72),Tall=Random.FRandRange(6,14);
            if(Side>0. || X<360.) Tree(X,Side*Far,Tall);                 // not on the apron
        }
    }
    // The airliner's apron north of the second strip, with a lead-in line to the runway.
    {
        const double X=JumboX-16.;
        Put(Box,werfgrond::Plaat,{X,55.5,2.93},{132.,73.,.2});           // its lines: SM_WerfVerfStand2
        for(int i=0;i<=11;i++) for(double S:{-1.,1.}) {
            Weak(Brittle::Bollard,[&]{
                Put(Cylinder,Ink,{X-66.+i*12.,55.5+S*36.6,3.3},{.3,.3,.6});
                Put(Sphere,0x3d8bff,{X-66.+i*12.,55.5+S*36.6,3.66},{.44,.44,.34},FRotator::ZeroRotator,false);
                Lantern({X-66.+i*12.,55.5+S*36.6,3.8},FLinearColor(.2f,.45f,1.f),0.,.3);
            });
        }
    }
    // Taxiways, service roads and landscaped verges around the two strips.
    for(double X:{-187.,462.}) {
        const double Length=X<0?218.:248.;
        for(int i=0;i<12 && X<0.;i++) {                                  // the asphalt and its paint: WerfField
            const double M=X-Length*.5+(i+.5)*Length/12.;
            if(i%3==0 && FMath::Abs(M-Windhal::X)>14. && FMath::Abs(M-Zwaai::X)>9.) Weak(Brittle::Sign,[&]{      // none in the door of the wind hall, none on the field of ZOEF
                Put(Box,0x3e4547,{M,-34.8,3.62},{2.54,.43,1.15});
                Put(Box,0xd99627,{M,-34.56,3.62},{2.3,.07,.85});
            });
        }
    }
    for(double S:{-1.,1.}) {
        Put(Box,Concrete,{59.5,S*15.,2.85},{226.,12.,.43});
        for(int j=0;j<20;j++) {
            const double X=-48.+j*12.;
            if (FMath::Abs(X-180.)<10.) continue;
            Palm(X,S*13.8,.87+.09*(j%4));
            Put(Box,0x55585a,{X,S*13.8,3.19},{2.2,2.2,.35});
            if(j%2==0) Weak(Brittle::Lamp,[&]{
                Put(Cylinder,Ink,{X,S*9.,7.14},{.17,.17,8.26});
                Put(Lamppost,0,{X,S*9.,10.96},FVector(.98),FRotator(0.,S*90.,0.));
            });
        }
    }
    for(int j=0;j<41;j++) {
        const double X=208.+j*10.4;
        if(FMath::Abs(X-466.)<12. || X<221.) continue;
        for(double K:{-1.,1.}) {
            Put(Box,0x505054,{X,K*76.,3.47},{10.43,.34,.92});
            if(j%2) Palm(X,K*73.,Random.FRandRange(.82,1.52));
            Put(Box,0x888a83,{X,K*70.,3.03},{10.53,7.,.09});
        }
    }
    // A row of wind turbines on the high ridge.
    for(int i=0;i<5;i++) {
        const double X=-216.+93.*i,Y=-399.+i*9.,Z=Terrain(X,Y);
        Place(TEXT("building/wind_turbine_1995_a"),{X,Y,Z-.3},180.);
        auto* Hub=Part<USceneComponent>();
        Hub->SetRelativeLocation(Point(X-2.72,Y,Z+61.1));
        Pawn->Windmills.Add(Hub);
        auto* Spin=Part<USceneComponent>(Hub);
        Spin->SetRelativeRotation(FRotator(0.,0.,i*18.));
        Solo(Spin,TEXT("building/wind_turbine_1995_a_rotor"),FVector::ZeroVector,180.);
        Lantern({X,Y,Z+63.4},FLinearColor(1.f,.1f,.05f),0.,.8);
    }
}

void FIslandBuilder::Water()
{
    CloudLamps();                                    // the great lamps he aims himself (IslandSchijn.inl)
    ThroughTheEarth();                               // the drill on the oil rig, the hole at the rocket, and all that lies between (IslandAarde.inl)
    DragonBoat();                                    // the dragon boat at the pier and the ring of bells (IslandRoei.inl)
    ZoefField();                                     // the little plane that does what his arms say (IslandZwaai.inl)
    Marina();                                        // quay, jetties, sails, the duck and its wash, the harbour tower (IslandJacht.inl)
    FishingHarbour();                                // the pier with its net crane, the cutters, the boat house (IslandVisser.inl)
    // A natural arch just outside the marina.
    for (int i=0;i<13;i++) {
        const double T=i*PI/12.;
        const double X=PierX+32.*FMath::Cos(T),Z=26.*FMath::Sin(T);
        Put(Boulder,0,{X,369.,Z},{285.,245.,504.},FRotator(90.-i*15.,0.,0.));
        Put(Boulder,0,{X,381.,Z+1.5},{340.,172.,490.},FRotator(90.-i*15.,7.,6.));
    }
    // As thick as those boulders are drawn (measured from the model, whose middle is not its origin), layer by layer:
    // no bow, no wing and no camera goes into the rock, and the way through is as wide as it looks.
    struct Layer { double Low,Top,Left,Right; };
    static const Layer Arch[]={{-99.,10.,-35.2,-13.5},{10.,18.,-35.4,-9.5},{18.,26.,-34.6,-4.},{-99.,10.,15.,32.2},{10.,18.,10.,32.8},{18.,26.,3.,31.8},
                               {26.,34.,-30.,28.4},{34.,40.,-24.,24.},{40.,43.,-17.,20.}};
    for(const Layer& L:Arch)
        Pawn->Game.walls.push_back({PierX+(L.Left+L.Right)*.5,374.5,(L.Right-L.Left)*.5,20.,L.Top,L.Low});
    for (int i=0;i<13;i++) for(double S:{-1.,1.}) {
        const double X=PierX+S*13.,Y=201.+i*20.;
        if(RampWater(X,Y)) continue;
        Put(Cylinder,White,{X,Y,.61},{1.15,1.15,1.4});
        Put(Cone,S<0?Red:Teal,{X,Y,1.54},{1.36,1.36,1.37});
    }
    Lighthouse();
}

UStaticMeshComponent* FIslandBuilder::Fit(USceneComponent* Parent,const TCHAR* Asset)
{
    auto* Mesh=Part<UStaticMeshComponent>(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Asset));
    return Mesh;
}

// OceanRAZR's developer OBJ and the original fleet. Author-defined material groups
// are remapped to local finishes.
void FIslandBuilder::FinishFleet(UStaticMeshComponent* Model,int Tint,int Contrast,AIslandPilot::FAuto* Rig)
{
    const auto Slots=Model->GetMaterialSlotNames();
    for(int i=0;i<Slots.Num();++i) {
        const FString Slot=Slots[i].ToString();
        const bool Coated=Slot.StartsWith(TEXT("Auto")) || Slot.StartsWith(TEXT("Enamel"));
        const bool Rear=Slot.StartsWith(TEXT("Rear"));
        const bool Lens=Slot.StartsWith(TEXT("Lens"));
        const int C=Coated?Tint:
            Slot.StartsWith(TEXT("Pearl"))?0xe8e8e4:Slot.StartsWith(TEXT("Accent"))?Contrast:
            Slot.StartsWith(TEXT("Alloy"))?0x92979d:Rear?0x930c0d:Lens?0xeaf0ff:
            Slot.StartsWith(TEXT("Amber"))?0xe6861a:Slot.StartsWith(TEXT("Plate"))?0xeab33a:
            Slot.StartsWith(TEXT("Glass"))?0x122632:Slot.StartsWith(TEXT("Saddle"))?0xb28765:
            Slot.StartsWith(TEXT("Rubber"))||Slot.StartsWith(TEXT("Tire"))?0x181818:0x101114;
        auto* Finish=Color(C,!Lens);
        if(Rig && (Coated || Rear)) {
            Finish=UMaterialInstanceDynamic::Create(Rear?Light:Paint,Pawn);
            Finish->SetVectorParameterValue(TEXT("Tint"),Pigment(C));
            if(Rear) Rig->Lights[0]=Finish;
            else Rig->Finish=Finish;
        }
        if(Coated || Slot.StartsWith(TEXT("Alloy"))) Finish->SetScalarParameterValue(TEXT("Roughness"),.21f);
        Model->SetMaterial(i,Finish);
    }
}

UStaticMeshComponent* FIslandBuilder::FleetModel(USceneComponent* Parent,const TCHAR* Name,int Tint,int Contrast,AIslandPilot::FAuto* Rig)
{
    auto* Model=Fit(Parent,*FString::Printf(TEXT("/Game/Island/Scenery/SM_%s.SM_%s"),Name,Name));
    if(!Model->GetStaticMesh()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_FLEET %s"),Name);
    FinishFleet(Model,Tint,Contrast,Rig);
    return Model;
}

UStaticMeshComponent* FIslandBuilder::Craft(USceneComponent* Parent,bool Plane)
{
    auto* Hull=Fit(Parent,Plane?TEXT("/Game/Island/Scenery/SM_Meridian.SM_Meridian"):
                              TEXT("/Game/Island/Scenery/SM_Marlin.SM_Marlin"));
    const int FinishesAir[]={0xdbdcda,0x172b3b,0xb63822,0x73797e,0x141619,0x122632};
    const int FinishesSea[]={0x172b3b,0xd3d2c8,0x919495,0x996c49,0x171a20,0xa83124,0x122632};
    for(int i=0;i<(Plane?6:7);i++) Hull->SetMaterial(i,Color(Plane?FinishesAir[i]:FinishesSea[i]));
    return Hull;
}

USceneComponent* FIslandBuilder::Coxswain(USceneComponent* Parent,int Jacket)
{
    auto* Seat=Part<USceneComponent>(Parent);
    Seat->SetRelativeLocation(Point(-.58,-.59,.48));
    auto* Driver=Part<USkeletalMeshComponent>(Seat);
    Driver->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Driver->SetSkeletalMesh(Pawn->Walker->GetSkeletalMeshAsset());
    Driver->SetRelativeRotation(FRotator(0,-90,0));
    Driver->SetCullDistance(23500.f);
    for(int i=0;i<Driver->GetNumMaterials();i++) Driver->SetMaterial(i,Color(i?Ink:Jacket));
    Driver->PlayAnimation(Pawn->Gaits[0],true);
    Moving(Seat,Sphere,Ink,{.025,0.,1.703},{.365,.327,.369});
    Moving(Seat,Sphere,0x122632,{.071,0.,1.72},{.36,.346,.166});
    Moving(Seat,Cylinder,0x8c1f18,{.021,0.,1.635},{.367,.339,.036});
    return Seat;
}

USceneComponent* FIslandBuilder::Borrow(USceneComponent* Parent,const char* Name,int Tint,float Cull)
{
    const int Found=FindModel(Name);
    if(Found<1 || FCStringAnsi::Strcmp(ModelAt(Found).look,"Mod")) return nullptr;
    const FString Id=ModelAt(Found).body?ModelAt(Found).body:ModelAt(Found).id;
    UStaticMeshComponent* Shell=nullptr;
    for(const TCHAR* Suffix:{TEXT(""),TEXT("_Glass")}) if(UStaticMesh* Shape=VehiclePart(Id,Suffix)) {
        auto* C=Part<UStaticMeshComponent>(Shell?Shell:Parent);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetStaticMesh(Shape);
        C->SetCastShadow(!Shell);
        C->SetCullDistance(Shell?FMath::Min(Cull,34000.f):Cull);
        if(!Shell) {
            Shell=C;
            const auto Names=C->GetMaterialSlotNames();
            if(Tint>=0) for(int i=0;i<Names.Num();i++) if(TakesPaint(C,i,Names[i].ToString()))
                if(auto* Coat=C->CreateDynamicMaterialInstance(i)) Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(Tint));
        }
    }
    return Shell;
}

USceneComponent* FIslandBuilder::BorrowProp(USceneComponent* Parent,const char* Name)
{
    const int Found=FindModel(Name);
    const char* Id=Found>0?ModelAt(Found).body?ModelAt(Found).body:ModelAt(Found).id:nullptr;
    const Fitting* Fits=FittingOf(Id);
    auto* Hub=Part<USceneComponent>(Parent);
    if(Fits && Fits->props>0) Hub->SetRelativeLocation(Point(Fits->prop[0][0],Fits->prop[0][1],Fits->prop[0][2]));
    if(UStaticMesh* Blades=Id?VehiclePart(FString(Id),TEXT("_Prop")):nullptr) {
        auto* C=Part<UStaticMeshComponent>(Hub);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetStaticMesh(Blades);
        C->SetCullDistance(60000.f);
    }
    return Hub;
}

// A car of the first story in an imported body: the hubs, the shell and the lamps where UpdateWorld expects them.
void FIslandBuilder::StoryCar(int Index,USceneComponent* Ride,USceneComponent* Frame,const Model& Type,const Fitting& Fits)
{
    const FString Id=Type.body;
    Pawn->Bodies[Index]=Frame;
    const auto Mount=[&](USceneComponent* To,const TCHAR* Suffix,bool Shadow) -> UStaticMeshComponent* {
        UStaticMesh* Shape=VehiclePart(Id,Suffix);
        if(!Shape) return nullptr;
        auto* C=Part<UStaticMeshComponent>(To);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetStaticMesh(Shape);
        C->SetCastShadow(Shadow);
        const auto Names=C->GetMaterialSlotNames();
        for(int i=0;i<Names.Num();i++) if(TakesPaint(C,i,Names[i].ToString()))
            if(auto* Coat=C->CreateDynamicMaterialInstance(i)) Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(Type.paint));
        return C;
    };
    Mount(Frame,TEXT(""),true);
    Mount(Frame,TEXT("_Glass"),false);
    Frame->SetRelativeLocation(FVector::ZeroVector);
    Pawn->RestOffsets[Index]=FVector::ZeroVector;
    for(int i=0;i<4;i++) {
        const bool Back=i>=2;
        auto* Hub=Part<USceneComponent>(Ride);
        Hub->SetRelativeLocation(Point(Fits.axle[Back],(i%2?1.:-1.)*Fits.half[Back],Fits.round[Back]));
        Pawn->Wheels[Index][i]=Hub;
        auto* Tyre=Back?Mount(Hub,TEXT("_WheelRear"),true):nullptr;
        if(!Tyre) Tyre=Mount(Hub,TEXT("_Wheel"),true);
        if(Tyre) Tyre->SetRelativeRotation(FRotator(0,i%2?180.:0.,0.));
    }
}

void FIslandBuilder::Vehicles()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("IslandStudio"))) {
        auto* Backdrop=CastChecked<UStaticMeshComponent>(Moving(nullptr,Box,0x00ff00,{},FVector(.1,70.,70.),FRotator::ZeroRotator,false));
        Backdrop->bAffectDynamicIndirectLighting=false;
        Backdrop->SetVisibleInRayTracing(false);
        Pawn->Sweep=Backdrop;
    }
    for(int id=0;id<VehicleCount;id++) Pawn->Rides[id]=Part<USceneComponent>();
    Pawn->Walker=Part<USkeletalMeshComponent>(Pawn->Rides[Foot]);
    Pawn->Walker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pawn->Walker->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
    Pawn->Walker->SetRelativeRotation(FRotator(0,-90,0));
    Pawn->Walker->SetRelativeLocation(FVector(0,0,6));
    for (int i=0;i<Pawn->Walker->GetNumMaterials();i++) {
        if (auto* Suit=Pawn->Walker->CreateDynamicMaterialInstance(i)) {
            Suit->SetVectorParameterValue(TEXT("Paint Tint"),Pigment(i?0x15191e:0x282e35));
            Suit->SetVectorParameterValue(TEXT("LogoTint"),Pigment(0x15181c));
        }
    }
    // Fit a full-face motorsport helmet to the reference head in mesh space.
    if(auto* Model=Pawn->Walker->GetSkeletalMeshAsset()) {
        const auto& Bones=Model->GetRefSkeleton();
        int32 Bone=Bones.FindBoneIndex(TEXT("head"));
        if (Bone!=INDEX_NONE) {
            FTransform Rest=FTransform::Identity;
            while(Bone!=INDEX_NONE) {Rest=Rest*Bones.GetRefBonePose()[Bone]; Bone=Bones.GetParentIndex(Bone);}
            auto* Helmet=Part<USceneComponent>(Pawn->Walker);
            Helmet->AttachToComponent(Pawn->Walker,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("head"));
            Helmet->SetRelativeTransform(FTransform(FRotator(0,90,0),FVector(0,0,169.)).GetRelativeTransform(Rest));
            Moving(Helmet,Sphere,0x151a21,{.012,0.,0.},{.343,.292,.321});
            Moving(Helmet,Sphere,0x122632,{.058,0.,.01},{.317,.305,.154});
            Moving(Helmet,Cylinder,0x8c1f18,{.017,0.,-.073},{.329,.268,.031});
            Moving(Helmet,Box,Ink,{.164,0.,-.069},{.074,.159,.059});
        }
    }
    for (auto Path:{
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"),
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"),
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"),
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Jump.MM_Jump"),
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Fall_Loop.MM_Fall_Loop"),
        TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Land.MM_Land")}) {
        auto* Clip=LoadObject<UAnimationAsset>(nullptr,Path);
        if(!Clip) UE_LOG(LogTemp,Error,TEXT("Missing gait %s"),Path);
        Pawn->Gaits.Add(Clip);
    }
    Pawn->Walker->AddTickPrerequisiteActor(Pawn);
    Pawn->Walker->SetAnimInstanceClass(UIslandStride::StaticClass());

    for(int Index=0;Index<3;Index++) {
        const bool Sport=Index>0;
        USceneComponent* Ride=Pawn->Rides[Index==0?Trail:Index==1?Striker:Rally];
        auto* Frame=LoadObject<USkeletalMesh>(nullptr,Sport?
            TEXT("/Game/Vehicles/SportsCar/SKM_SportsCar.SKM_SportsCar"):
            TEXT("/Game/Vehicles/OffroadCar/SKM_Offroad.SKM_Offroad"));
        if (!Frame) continue;
        const auto& Bones=Frame->GetRefSkeleton();
        auto* Body=Part<USceneComponent>(Ride);
        Pawn->Bodies[Index]=Body;
        // The two fast cars of the first story wear the same bodies as their namesakes in the garage.
        const Model& Namesake=ModelAt(FMath::Max(1,FindModel(Index==1?"SportGT":"Sport")));
        if(const Fitting* Fits=Sport && Namesake.body?FittingOf(Namesake.body):nullptr; Fits && Fits->Rolls()) {
            StoryCar(Index,Ride,Body,Namesake,*Fits);
            continue;
        }
        // The Unreal 5.8 vehicle template separates bodywork from the suspension.
        if (Sport) {
            auto* Panels=Fit(Body,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
            auto* Finish=Panels->CreateDynamicMaterialInstance(1);
            Pawn->Lamps[Index][0]=Panels->CreateDynamicMaterialInstance(0);
            Pawn->Lamps[Index][1]=Finish;
            if (Finish) Finish->SetVectorParameterValue(TEXT("Paint Tint"),Pigment(Index==1?0xddddda:0x9d100d));
            Fit(Body,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Glass.SM_SportsCar_Glass"));
            if (Index==1) {
            for (double S:{-1.,1.}) {
                Moving(Body,Box,Black,{-.25,S*.175,1.219},{.91,.22,.022});
                Moving(Body,Box,White,{-1.84,S*.67,.915},{.08,.06,.57});
            }
            Moving(Body,Box,Ink,{-1.84,0.,1.206},{.33,2.04,.082});
            for(int i=-4;i<=4;i+=2)
                Moving(Body,Box,White,{-1.84,i*.22,1.251},{.33,.22,.015});
            }
        } else {
            auto* Suspension=Part<USkeletalMeshComponent>(Body);
            Suspension->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Suspension->SetSkeletalMesh(Frame);
            Fit(Body,TEXT("/Game/Vehicles/OffroadCar/SM_Offroad_Body.SM_Offroad_Body"));
        }
        const TCHAR* Position[]={TEXT("FL"),TEXT("FR"),TEXT("BL"),TEXT("BR")};
        for(int i=0;i<4;i++) {
            const FName Socket(*(FString(Sport?TEXT("Phys_Wheel_"):TEXT("VisWheel_"))+Position[i]));
            int32 Bone=Bones.FindBoneIndex(Socket);
            FTransform Rest=FTransform::Identity;
            while(Bone!=INDEX_NONE) {
                Rest=Rest*Bones.GetRefBonePose()[Bone];
                Bone=Bones.GetParentIndex(Bone);
            }
            
            if (!i) Body->SetRelativeLocation(FVector(0,0,(Sport?39.3:51.1)+6.-Rest.GetLocation().Z));
            Pawn->RestOffsets[Index]=Body->GetRelativeLocation();
            auto* Hub=Part<USceneComponent>(Ride);
            Hub->SetRelativeLocation(Rest.GetLocation()+Pawn->RestOffsets[Index]);
            Pawn->Wheels[Index][i]=Hub;
            auto* Rim=Fit(Hub,Sport?TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel"):
                                    TEXT("/Game/Vehicles/OffroadCar/SM_Offroad_Tire.SM_Offroad_Tire"));
            Rim->SetRelativeRotation(FRotator(0,i%2?180.:0.,0.));
        }
        if(!Sport) Pawn->StoryHelm=Cockpit(Body,Pawn->RestOffsets[Index]);
    }
    // OceanRAZR's developer OBJ. Author-defined material groups are remapped to
    // local finishes. Keep the tyres and panels on separate suspension pivots.
    using AutoRig=AIslandPilot::FAuto;
    auto RioModel=[&](USceneComponent* Parent,int Tint,AutoRig* Rig) {
        // Not everybody has that model: then our own small jeep does it.
        static const bool bThere=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Island/Scenery/SM_Rio.SM_Rio"),nullptr,LOAD_NoWarn|LOAD_Quiet)!=nullptr;
        auto* Shell=bThere?FleetModel(Parent,TEXT("Rio"),Tint,Ink,Rig):FleetModel(Parent,TEXT("Uplander"),Tint,0x293f58,Rig);
        Shell->SetRelativeLocation(FVector(0,0,bThere?5.:6.));
        if(Rig) Rig->Shell=Shell;
        else {
            const auto Slots=Shell->GetMaterialSlotNames();
            for(int i=0;i<Slots.Num();++i) if(Slots[i].ToString().StartsWith(TEXT("Rear"))) {
                auto* Tail=Shell->CreateDynamicMaterialInstance(i,Light);
                Tail->SetVectorParameterValue(TEXT("Tint"),Pigment(0x860909));
                Pawn->Lamps[3][0]=Tail;
            }
            Pawn->Bodies[3]=Shell;
            Pawn->RestOffsets[3]=Shell->GetRelativeLocation();
        }
        for(int j=0;j<4;j++) {
            auto* Hub=Part<USceneComponent>(Parent);
            Hub->SetRelativeLocation(bThere?FVector(j<2?139.1:-127.,j%2?77.5:-77.5,36.26):FVector(j<2?149.:-149.,j%2?93.:-93.,41.8));
            auto* Wheel=FleetModel(Hub,bThere?TEXT("RioWheel"):TEXT("RoadWheel"),bThere?Tint:Ink);
            Wheel->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
            if(Rig) { Wheel->SetCullDistance(48000.f); Rig->Axle[j]=Hub; }
            else Pawn->Wheels[3][j]=Hub;
        }
    };
    {
        // The little blue car of the first story.
        const Model& Small=ModelAt(FMath::Max(1,FindModel("Rio")));
        if(const Fitting* Fits=Small.body?FittingOf(Small.body):nullptr; Fits && Fits->Rolls())
            StoryCar(3,Pawn->Rides[Rio],Part<USceneComponent>(Pawn->Rides[Rio]),Small,*Fits);
        else RioModel(Pawn->Rides[Rio],0x275680,nullptr);
    }
    auto* Smoke=MaterialNamed(TEXT("TyreMist"));
    for(auto& Particle:Pawn->Mist) {
        auto* Panel=Fit(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        Particle.Quad=Panel;
        Particle.Shader=Panel->CreateDynamicMaterialInstance(0,Smoke);
        Panel->SetCastShadow(false);
        Panel->SetVisibility(false);
    }
    auto* Tread=MaterialNamed(TEXT("Tread"));      // Tools/Tread.py
    for(int i=0;i<240;i++) {
        auto* Track=Fit(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        Track->SetMaterial(0,Tread);
        Track->SetCastShadow(false);
        Track->SetVisibility(false);
        Pawn->Skids.Add(Track);
    }
    for(int i=0;i<140;i++) {
        auto* Track=Fit(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        Track->SetMaterial(0,Tread);
        Track->SetCastShadow(false);
        Track->SetVisibility(false);
        Pawn->Ruts.Add(Track);
    }
    auto* Air=Pawn->Rides[Aircraft];
    const bool Better=Borrow(Air,"Plane",0xf2f2ee,200000.f)!=nullptr;
    if(Better) Pawn->Prop=BorrowProp(Air,"Plane");
    else {
        Craft(Air,true);
        Pawn->Prop=Part<USceneComponent>(Air);
        Pawn->Prop->SetRelativeLocation(Point(2.94,0.,1.52));
    }
    if(!Better) for (double S:{-1.,1.}) {
        Moving(Pawn->Prop,Box,Ink,{0.,0.,S*.73},{.077,.135,1.14});
        Moving(Pawn->Prop,Box,White,{0.,0.,S*1.27},{.083,.141,.064});
        Moving(Air,Sphere,S<0?Red:0x45ff73,{.16,S*6.23,1.70},{.12,.13,.083},FRotator::ZeroRotator,false);
    }
    for(auto Ride:{Launch,WestLakeBoat,EastLakeBoat}) {
        if(!Borrow(Pawn->Rides[Ride],"Boat",0xe2261c,120000.f)) Craft(Pawn->Rides[Ride],false);
        Pawn->Operators[Ride]=Coxswain(Pawn->Rides[Ride],0x293544);
    }

    // Some of the traffic drives the detailed imported cars. Nth counts within a body type.
    auto Visitor=[&](Body Kind,int Nth)->const char* {
        static const char* Coupes[]={"Porsche911","Aventador","Sport","McLarenP1","SportGT","Chiron","LaFerrari","HotRod"};
        static const char* Sedans[]={"Rio","Mini","Rio","Kever","Rio","Rally"};
        static const char* Tall[]={"Suv","GKlasse","Suv","Raptor"};
        static const char* Vans[]={"Van","Van","Scania"};
        static const char* Buses[]={"Bus","Schoolbus","Borismaster"};
        switch(Kind) {
        case Body::Coupe: return Coupes[Nth%8];
        case Body::Sedan: return Sedans[Nth%6];
        case Body::Crossover: return Tall[Nth%4];
        case Body::Van: return Vans[Nth%3];
        case Body::Bus: return Buses[Nth%3];
        case Body::Cab: return "Taxi";
        default: return nullptr;
        }
    };
    auto Motor=[&](AutoRig& Rig,Body Kind,int Tint,bool Local,const char* Wanted=nullptr) {
        auto* Root=Part<USceneComponent>();
        Rig.Root=Root;
        const int Found=Wanted?FindModel(Wanted):-1;
        const Model* Import=Found>=0 && !FCStringAnsi::Strcmp(ModelAt(Found).look,"Mod")?&ModelAt(Found):nullptr;
        const FString Id=Import?FString(Import->body?Import->body:Import->id):FString();
        auto Imported=[&](const TCHAR* Suffix) {
            return VehiclePart(Id,Suffix);
        };
        UStaticMesh* Hull=Import?Imported(TEXT("")):nullptr;
        if(!Hull) Import=nullptr;
        Rig.Model=Import?Found:-1;
        if(Import) {
            auto Mount=[&](USceneComponent* To,UStaticMesh* Mesh,float Cull,bool Shadow) {
                auto* C=Part<UStaticMeshComponent>(To);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetStaticMesh(Mesh);
                C->SetCastShadow(Shadow);
                C->SetCullDistance(Cull);
                return C;
            };
            Rig.Shell=Mount(Root,Hull,64000.f,true);
            if(Kind==Body::Cab) if(auto* Sign=KitPiece(Root,TEXT("Ride"),TEXT("TaxiSign"),FVector(-.28,0.,1.368),0.,true)) { Sign->SetCastShadow(false); Sign->SetCullDistance(16000.f); }
            Rig.Tints=Kind==Body::Bus?2:Kind==Body::Crossover?0:1;
            const auto Names=Rig.Shell->GetMaterialSlotNames();
            for(int i=0;i<Names.Num();i++) {
                const FString Slot=Names[i].ToString();
                if(!TakesPaint(Rig.Shell,i,Slot)) continue;
                if(auto* Coat=Rig.Shell->CreateDynamicMaterialInstance(i)) {
                    if(Rig.Tints!=2) Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(Tint));
                    Rig.Coats.Add(Coat);
                }
            }
            if(auto* Screen=Imported(TEXT("_Glass"))) Mount(Root,Screen,30000.f,false);
            // The whole wheel: Nanite makes it as coarse as the distance allows. The thinned one of a truck was a lump of tin with corners.
            UStaticMesh* Tyre=Imported(TEXT("_Wheel"));
            if(!Tyre) Tyre=Imported(TEXT("_WheelLow"));
            UStaticMesh* Rear=Imported(TEXT("_WheelRear"));
            for(int j=0;j<4;j++) {
                const bool Back=j>=2;
                auto* Hub=Part<USceneComponent>(Root);
                if(const Fitting* Fits=Import->body?FittingOf(Import->body):nullptr; Fits && Fits->Rolls())
                    Hub->SetRelativeLocation(Point(Fits->axle[Back],(j%2?1.:-1.)*Fits->half[Back],Fits->round[Back]));
                else Hub->SetRelativeLocation(Point((j<2?.5:-.5)*Import->wheelbase,(j%2?.5:-.5)*Import->track,
                    Back && Import->rearWheel>0.?Import->rearWheel:Import->wheel));
                if(UStaticMesh* Round=Back && Rear?Rear:Tyre)
                    Mount(Hub,Round,22000.f,false)->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
                Rig.Axle[j]=Hub;
            }
        } else if(Kind==Body::Sedan || Kind==Body::Cab) {
            RioModel(Root,Tint,&Rig);
            if(Kind==Body::Cab) {
                Moving(Root,Box,Ink,{-.23,0,1.553},{.4,.74,.072});
                Moving(Root,Box,0xffc845,{-.23,0,1.673},{.31,.68,.197},FRotator::ZeroRotator,false);
                for(double D:{-1.,1.}) Moving(Root,Box,Ink,{-.23,D*.19,1.681},{.32,.081,.178});
            }
        } else if(Kind==Body::Coupe) {
            auto* Skin=Fit(Root,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
            Rig.Shell=Skin;
            Rig.Lights[0]=Skin->CreateDynamicMaterialInstance(0);
            Rig.Finish=Rig.Lights[1]=Skin->CreateDynamicMaterialInstance(1);
            if(Rig.Finish) Rig.Finish->SetVectorParameterValue(TEXT("Paint Tint"),Pigment(Tint));
            auto* Glass=Fit(Root,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Glass.SM_SportsCar_Glass"));
            Skin->SetRelativeLocation(Pawn->RestOffsets[2]);
            Glass->SetRelativeLocation(Pawn->RestOffsets[2]);
            Glass->SetCullDistance(64000.f);
            for (int j=0;j<4;j++) {
                auto* Hub=Part<USceneComponent>(Root);
                Hub->SetRelativeLocation(Pawn->Wheels[2][j]->GetRelativeLocation());
                auto* Wheel=Fit(Hub,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel"));
                Wheel->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
                Rig.Axle[j]=Hub;
                Wheel->SetCullDistance(48000.f);
            }
        } else {
            const bool Bus=Kind==Body::Bus, Van=Kind==Body::Van;
            Rig.Shell=FleetModel(Root,Bus?TEXT("Bus"):Van?TEXT("Courier"):TEXT("Uplander"),Tint,0x293f58,&Rig);
            Rig.Shell->SetRelativeLocation(FVector(0,0,Bus?9.:6.));
            for(int j=0;j<4;j++) {
                const double Axle=Bus?(j<2?2.74:-2.67):(j<2?1.:-1.)*(Van?1.79:1.49);
                const double Width=Bus?1.23:Van?1.:.93;
                auto* Wheel=FleetModel(Root,TEXT("RoadWheel"),Ink);
                Wheel->SetRelativeLocation(Point(Axle,j%2?Width:-Width,Bus?.531:.418));
                if(Bus) Wheel->SetRelativeScale3D(FVector(1.30));
                Wheel->SetCullDistance(48000.f);
                Rig.Axle[j]=Wheel;
            }
        }
        if(!Local) return;
        // A small amber flasher on the outside corner, following the driver's
        // intended turn or the side they are moving to for a passing player.
        const bool Bus=Kind==Body::Bus,Van=Kind==Body::Van;
        const FBox Hide=Import?Hull->GetBoundingBox():FBox(ForceInit);
        const double X=Import?FMath::Max(-Import->length*.5,Hide.Min.X*.01)+.02:Bus?-4.789:Van?-2.91:Kind==Body::Crossover?-2.51:Kind==Body::Coupe?-2.31:-2.24;
        const double Y=Import?Import->width*.5-.27:Bus?1.04:Van?.85:.744;
        const double Z=Import?(Kind==Body::Coupe?.74:Kind==Body::Sedan?.86:1.02):Van?1.32:.945;
        for(int j=0;j<2;j++) {
            Rig.Indicator[j]=Moving(Root,Box,0xff920d,{X,(j?1.:-1.)*Y,Z},
                {.051,.21,.084},FRotator::ZeroRotator,false);
            CastChecked<UStaticMeshComponent>(Rig.Indicator[j])->SetCullDistance(13700.f);
            const double Front=Import?FMath::Min(Import->length*.5,Hide.Max.X*.01)-.12:Bus?4.75:Van?2.86:Kind==Body::Crossover?2.45:2.2;
            Rig.Beam[j]=Moving(Root,Sphere,0xfff6d8,{Front,(j?1.:-1.)*Y,Bus?.9:Van?.85:.68},{.16,.3,.2},FRotator::ZeroRotator,false);
            CastChecked<UStaticMeshComponent>(Rig.Beam[j])->SetCullDistance(16000.f);
        }
        // Everything but the wheels hangs from the cabin.
        TArray<USceneComponent*> Parts;
        Root->GetChildrenComponents(false,Parts);
        Rig.Cabin=Part<USceneComponent>(Root);
        for(auto* Each:Parts) if(Each!=Rig.Axle[0] && Each!=Rig.Axle[1] && Each!=Rig.Axle[2] && Each!=Rig.Axle[3])
            Each->AttachToComponent(Rig.Cabin,FAttachmentTransformRules::KeepRelativeTransform);
        Root->SetVisibility(false,true);
    };
    Pawn->Cars.Reserve(int32(Pawn->RoadView.Slots().size()));
    int Sorts[int(Body::Count)]{};
    for (const auto& Entry:Pawn->RoadView.Slots())
        Motor(Pawn->Cars.AddDefaulted_GetRef(),Entry.type,0x293e4b,true,Visitor(Entry.type,Sorts[int(Entry.type)]++));
    Motor(Pawn->JumpCars[0],Body::Coupe,0xff9f09,false,"Rally");
    Motor(Pawn->JumpCars[1],Body::Coupe,0x07c9bd,false,"Mini");
    Motor(Pawn->SprintCar,Body::Coupe,0xff810d,false,"Porsche911");
    Pawn->SprintCar.Root->SetVisibility(false,true);

    constexpr int Livery[]={0xe82118,0xedf2fb,0x0451c7,0xf38f10,0x09636a,0xd73114,0x183056,0x52b9bb};
    for(int j=0;j<AirCount+AIslandPilot::Companions;j++) {
        const auto Flight=AirTraffic(j<AirCount?j:0,0.);
        auto* Root=Part<USceneComponent>();
        Pawn->AirShow.Add(Root);
        const int Tint=j<AirCount?Livery[Flight.colour]:(j==AirCount?0xf6740a:0x1548af);
        Root->SetRelativeScale3D(FVector(Flight.size));
        USceneComponent* Rotor=nullptr;
        if(Flight.model==Airframe::Balloon) {
            FleetModel(Root,TEXT("Aerostat"),Tint,Livery[(Flight.colour+3)%8]);
            Moving(Root,Sphere,0xffae2b,{0.,0.,3.7},{.44,.44,1.45},FRotator::ZeroRotator,false);
        } else if(Flight.model==Airframe::Jet) {
            FleetModel(Root,TEXT("Skybus"),Tint);
        } else if(const bool Wet=Flight.model==Airframe::Amphibian; Borrow(Root,Wet?"Cessna172":"Plane",Wet?-1:Tint,220000.f)) {
            Rotor=BorrowProp(Root,Wet?"Cessna172":"Plane");
            if(Wet) KitPiece(Root,TEXT("Ride"),TEXT("Floats"),{0.,0.,-.52},0.);
        } else {
            auto* Plane=Craft(Root,true);
            Plane->SetMaterial(0,Color(Tint));
            Plane->SetMaterial(1,Color(Tint==Livery[1]?0x103481:White));
            Rotor=Part<USceneComponent>(Root);
            Rotor->SetRelativeLocation(Point(2.94,0.,1.52));
            for (double S:{-1.,1.}) {
                Moving(Rotor,Box,Ink,{0.,0.,S*.73},{.077,.135,1.14});
                if(Flight.model==Airframe::Amphibian) {
                    Moving(Root,Sphere,White,{-.38,S*1.39,-.36},{6.41,.7,.74});
                    Moving(Root,Box,Ink,{-.4,S*1.39,-.37},{5.37,.725,.088});
                    for(double D:{-1.,1.}) Moving(Root,Box,Ink,{D*1.2,S*1.12,.36},
                        {.076,.12,1.5},FRotator(D*16.,0.,-S*17.));
                }
            }
        }
        Pawn->Rotors.Add(Rotor);
    }
    for (int j=0;j<SeaCount+AIslandPilot::RacingBoats;j++) {
        auto* Boat=Part<USceneComponent>();
        const bool Race=j>=SeaCount;
        const auto Route=SeaTraffic(Race?0:j,0.);
        const int Tint=Race?(j==SeaCount?0xec4313:0x017db6):Livery[Route.colour];
        const bool Canal=!Race && j>=CanalBoat;
        const auto Helm=[&](const FVector& At) { auto* Seat=Part<USceneComponent>(Boat); Seat->SetRelativeLocation(At); Pawn->Callout.Helms.Add({Seat,-1}); };
        if(Canal) {
            const FVector2D Size=Footprint(TEXT("ship/ship_waterbus_1998_a"));
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK canal boat %.1f by %.1f"),Size.X,Size.Y);
            if(auto* Hull=Solo(Boat,TEXT("ship/ship_waterbus_1998_a"),FVector::ZeroVector,0.)) Hull->SetCullDistance(90000.f);
        } else if(Route.model==Vessel::Runabout && Borrow(Boat,"Boat",Tint,90000.f)) {
            Helm(Point(-.62,-.144,.12));
        } else if(Route.model==Vessel::Runabout) {
            auto* LaunchHull=Craft(Boat,false);
            LaunchHull->SetMaterial(0,Color(Tint));
            LaunchHull->SetMaterial(5,Color(White));
            Helm(Point(-.58,-.59,.48));
        } else if(Route.model==Vessel::Ferry || Route.model==Vessel::Sailing) {
            Keel(Boat,Route.model==Vessel::Ferry?TEXT("Ferry"):TEXT("Sail"),Tint,160000.f);
        } else if(!Borrow(Boat,"Yacht",Tint,160000.f)) {
            FleetModel(Boat,TEXT("Sundancer"),Tint);
        }
        if(Race) {
            Pawn->RaceCraft[j-SeaCount]=Boat;
            Boat->SetVisibility(false,true);
        } else {
            Boat->SetRelativeScale3D(FVector(Canal?1.:Route.size));
            Pawn->Flotilla.Add(Boat);
        }
    }

    Pawn->Tender=Part<USceneComponent>();
    if(!Borrow(Pawn->Tender,"Boat",0xe0601a,160000.f)) Craft(Pawn->Tender,false)->SetMaterial(0,Color(0xa34b15));
    Moving(Pawn->Tender,Cylinder,Ink,{-1.82,.83,2.1},{.069,.069,2.88});
    Moving(Pawn->Tender,Box,Orange,{-1.82,1.33,2.73},{.08,1.01,.65});
    Pawn->Strobe=Moving(Pawn->Tender,Cylinder,0xff790f,{-1.82,.83,3.56},{.39,.39,.39},FRotator::ZeroRotator,false);
    Pawn->Rope=Moving(nullptr,Box,0xd18e32,{0,0,0},{1.,.092,.092});
    // Soaring seabirds with separate inner and outer wing sections.
    UStaticMesh* Gull[3]; const TCHAR* GullPart[]={TEXT("Meeuw"),TEXT("Meeuwvleugel0"),TEXT("Meeuwvleugel1")};      // body, left and right wing (Tools/stad/strand.py)
    for(int k=0;k<3;k++) Gull[k]=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Stad/SM_Stad%s.SM_Stad%s"),GullPart[k],GullPart[k]));
    for(int j=0;j<54;j++) {
        auto* Bird=Part<USceneComponent>();
        Pawn->Flock.Add(Bird);
        if(Gull[0] && Gull[1] && Gull[2]) {
            for(int k=0;k<3;k++) {
                auto* Piece_=Part<UStaticMeshComponent>(Bird);
                Piece_->SetCollisionEnabled(ECollisionEnabled::NoCollision); Piece_->SetStaticMesh(Gull[k]); Piece_->SetCullDistance(60000.f);
                if(k) Pawn->Blades.Add(Piece_);
            }
            continue;
        }
        Moving(Bird,Sphere,0xcacbc6,{0,0,0},{.60,.18,.18});
        Moving(Bird,Sphere,White,{.24,0,.082},{.26,.15,.15});
        for(double D:{-1.,1.}) {
            auto* Wing=Part<UProceduralMeshComponent>(Bird);
            Wing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            TArray<FVector> Pts;
            TArray<int32> Idx;
            for(int q=0;q<7;q++) {
                const double U=q/6.,Y=D*(.03+U*1.07);
                const double Z=.27*FMath::Sin(U*3.75),X=.17-U*U*.56;
                Pts.Add(Point(X,Y,Z)); Pts.Add(Point(X-(.4-.39*U*U),Y,Z-.047));
                if(q) {int n=q*2;Idx.Append({n-2,n-1,n,n-1,n+1,n});}
            }
            Wing->CreateMeshSection_LinearColor(0,Pts,Idx,TArray<FVector>(),TArray<FVector2D>(),
                TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
            Wing->SetMaterial(0,Color(0xb8babb,false));
            Pawn->Blades.Add(Wing);
        }
    }
    for(int i=0;i<=Pawn->Flotilla.Num()+AIslandPilot::RacingBoats;i++) {
        auto* Foam=Part<UProceduralMeshComponent>();
        Foam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Foam->SetCastShadow(false);
        // Cut up small, so that it can lie on the waves (AIslandPilot::LayFoam).
        TArray<FVector> Pts; TArray<FVector2D> Map; TArray<int32> Idx;
        for(int n=0;n<=AIslandPilot::FoamLong;n++) for(int k=0;k<=AIslandPilot::FoamWide;k++) {
            const double U=double(n)/AIslandPilot::FoamLong,V=double(k)/AIslandPilot::FoamWide;
            Pts.Add(Point(2.6-41.*U,-11.+22.*V,0)); Map.Add(FVector2D(U,V));
            if(n && k) { const int C=Pts.Num()-1,B=C-AIslandPilot::FoamWide-1; Idx.Append({B-1,C,B,B-1,C-1,C}); }
        }
        Foam->CreateMeshSection_LinearColor(0,Pts,Idx,TArray<FVector>(),Map,
            TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Foam->SetMaterial(0,MaterialNamed(TEXT("Foam")));
        if (!i) Pawn->Wake=Foam;
        else Pawn->BoatWash.Add(Foam);
    }


}


// The lookout tower. Its middle, and which city it belongs to.
void FIslandBuilder::Landmark(double TowerX,double TowerY,bool East)
{
    // Its foot stands on the land; its top is at the same height everywhere.
    const double Foot_=Ground+wijk::Level(TowerX,TowerY),Each=(181.-Foot_)/9.55;
    // A landmark at the water's edge: a slim tower on three feet, with a restaurant that
    // glows over the city, rings of light up the shaft and a red lamp for the aircraft.
    Put(Cylinder,0x93918a,{TowerX,TowerY,Foot_+.1},{46.,46.,.5});
    Wall(TowerX,TowerY,12.,12.,172.);
    for(int k=0;k<9;k++) Put(Cylinder,0xe4e7e8,{TowerX,TowerY,Foot_+(k+.54)*Each},{11.6-k*.72,11.6-k*.72,Each+.2});
    for(int k=0;k<9;k++) {
        Put(Cylinder,East?0x35c8ff:0xffb35c,{TowerX,TowerY,Foot_+(k+1.04)*Each},{12.-k*.72,12.-k*.72,.5},FRotator::ZeroRotator,false);
        if(k%2) Lantern({TowerX,TowerY,Foot_+(k+1.04)*Each},East?FLinearColor(.2f,.75f,1.f):FLinearColor(1.f,.65f,.3f),0.,2.4);
    }
    for(int k=0;k<3;k++) {
        const double A=k*2.*PI/3.+.5;
        const FVector Foot(TowerX+FMath::Cos(A)*19.,TowerY+FMath::Sin(A)*19.,Foot_);
        Beam(Foot,{TowerX+FMath::Cos(A)*4.5,TowerY+FMath::Sin(A)*4.5,Foot_+38.},2.4,0xe4e7e8);
        Put(Cylinder,0xa7a297,Foot+FVector(0.,0.,.6),{6.,6.,1.4}); Wall(Foot.X,Foot.Y,5.,5.,Foot_+6.);
    }
    for(const FVector2D& Step:{FVector2D(166.,26.),FVector2D(169.,38.),FVector2D(172.,47.)}) Put(Cylinder,0xcacfd0,{TowerX,TowerY,Step.X},{Step.Y,Step.Y,3.2});
    Put(Cylinder,Pane,{TowerX,TowerY,176.6},{48.,48.,6.4});
    Put(Cylinder,0xcacfd0,{TowerX,TowerY,180.6},{50.,50.,1.8}); Put(Cylinder,Pane,{TowerX,TowerY,184.},{37.,37.,5.2}); Put(Cylinder,0xcacfd0,{TowerX,TowerY,187.4},{39.,39.,1.8});
    Put(Cylinder,0xcacfd0,{TowerX,TowerY,190.4},{16.,16.,5.}); Wall(TowerX,TowerY,34.,34.,188.3); Pawn->Game.walls.back().low=173.;       // up there only: at its foot the tower is slim
    for(int k=0;k<4;k++) Put(Cylinder,k%2?0xe8462c:0xf4f4f0,{TowerX,TowerY,196.+k*10.},{2.4-k*.45,2.4-k*.45,10.});
    Put(Sphere,Red,{TowerX,TowerY,236.6},{1.8,1.8,1.8},FRotator::ZeroRotator,false);
    Lantern({TowerX,TowerY,237.},FLinearColor(1.f,.1f,.05f),0.,2.2);
    for(int k=0;k<8;k++) Lantern({TowerX+FMath::Cos(k*PI/4.)*24.6,TowerY+FMath::Sin(k*PI/4.)*24.6,181.},FLinearColor(1.f,.82f,.5f),0.,.8);
    Gallery(TowerX,TowerY);
}

void FIslandBuilder::Region()
{
    // Directional jump spurs, with reflectors, rails and a ribbed concrete substructure.
    for (const Ramp& R:Ramps) {
        if(R.start==JumpStart || R.rise<=0.) continue;
        const bool Turned=R.north;
        const auto On=[&](double Along,double Across,double Z) { return Turned?FVector(Across,Along,Z):FVector(Along,Across,Z); };
        const auto Size=[&](double Along,double Across,double Z) { return Turned?FVector(Across,Along,Z):FVector(Along,Across,Z); };
        const FVector Foot=On(R.start,R.y,R.base);
        const bool Town=InCityZone(Foot.X,Foot.Y);
        if(!Town && (Turned || R.base>Ground+1.)) continue;       // those have a drawing of their own
        const double End=R.start+R.dir*R.run,G=R.base;
        Beam(On(R.start,R.y,G-.23),On(End,R.y,G-.23+R.rise),2.*R.half,Road,.64);
        for(int i=0;i<24;i++) {
            const double T=(i+.5)/24.;
            const double Step=(T-.5/24.)*R.rise+.14;
            // Under the far end the ground may lie lower: over the water, or below the edge of the plateau.
            const FVector Mid=On(R.start+R.dir*T*R.run,R.y,0.);
            const double Deep=Town?FMath::Clamp(G-Terrain(Mid.X,Mid.Y),0.,30.):0.;
            // In the cities it is a thing to look at: striped like a circus tent, and a picture on its back.
            Put(Box,!Town?Concrete:i==23?0x2f6fc8:i/2%2?0xe4483a:0xfff0d2,On(R.start+R.dir*T*R.run,R.y,G-.3+(Step-Deep)*.5),
                Size(R.run/24.+.025,R.half*2.-.1,Step+Deep));
        }
        if(Town) {
            const double Back=End+R.dir*.02,Tall=R.rise,Look=(R.dir>0.?0.:180.)+(Turned?90.:0.),Big=FMath::Min((Tall-1.6)/6.6,(R.half*2.-1.2)/12.4);
            const FVector Poster=On(Back-R.dir*.05,R.y,G+(Tall-6.5*Big)*.5-2.2*Big);
            Stad(TEXT("Reclame"),Poster.X,Poster.Y,Poster.Z,Look,-1,R.dir>0.?4:7,1.,Big);
            for(int k=0;k<9;k++) for(int n=0;n<2;n++) Put(Box,(k+n)%2?0x1c2026:0xf6f2e8,On(Back,R.y+(k-4)*R.half*2./9.2,G+Tall-.35-n*.62),Size(.08,R.half*2./9.2,.62));
        }
        for(double S:{-1.,1.}) {
            const double Edge=R.y+S*(R.half-.27);
            Beam(On(R.start,Edge,G+.54),On(End,Edge,G+.54+R.rise),.22,Grey,.36);
            Beam(On(R.start,Edge-S*.51,G+.17),On(End,Edge-S*.51,G+.17+R.rise),.165,Yellow,.029);
            for (int i=0;i<=10;i++) {
                const double X=R.start+R.dir*R.run*i*.1,H=G+R.rise*i*.1;
                Put(Box,Ink,On(X,Edge,H+.42),{.18,.18,.86});
                Put(Box,Orange,On(X,Edge,H+.89),{.18,.19,.16},FRotator::ZeroRotator,false);
            }
        }
    }
    for(const Course& C:Courses) for(int Finish:{0,1}) {
        const double X=C.x+Finish*C.dx*C.length;
        const double Y=C.y+Finish*C.dy*C.length;
        const bool WaterCourse=C.dy!=0.;
        const double Z=WaterCourse?.29:Surface(X,Y);
        const double Width=WaterCourse?C.width:12.5;
        for(double S:{-1.,1.}) {
            const double A=X+S*Width*C.dy,B=Y+S*Width*C.dx;
            if(WaterCourse) Put(Cylinder,Ink,{A,B,Z},{2.5,2.5,1.45});
            Put(Cylinder,0x44494a,{A,B,Z+3.4},{.16,.16,7.2});
            Put(Box,Finish?0x181b1e:0xb73515,{A+.84*C.dy,B+.84*C.dx,Z+4.49},
                {1.7,.1,4.12},FRotator(0,C.dx*90.,0));
            for(int j=0;j<3;j++)
                Put(Box,White,{A+.84*C.dy,B+.84*C.dx,Z+2.94+j*.49},
                    {1.72,.12,.19},FRotator(0,C.dx*90.,0));
        }
        if(!WaterCourse) {
            for(int j=0;j<28;j++) for(int k=0;k<2;k++)
                Put(Box,(j+k)%2?White:Ink,{X+k*.69,Y+(j-13.5)*.69,Z+.15},{.69,.693,.027});
        } else for(int k=1;k<7 && !Finish;k++) for(double S:{-1.,1.}) {
            const double YB=Y+C.dy*k*C.length/7.;
            if(RampWater(X+Width*S,YB)) continue;
            Put(Cylinder,S>0?Red:Teal,{X+Width*S,YB,.41},{1.34,1.34,1.32});
            Put(Cylinder,White,{X+Width*S,YB,.93},{1.37,1.37,.19});
        }
    }
    Viaduct(false);
    Viaduct(true);
    for(double X:{-680.,-141.}) {
        Put(Box,Road,{X,129.,2.78},{16.,242.,.61});
        for(int i=0;i<18;i++) Put(Box,White,{X,15.+i*12.,3.1},{.2,5.,.025});
    }
    for(int Town=0;Town<wijk::Towns();Town++) Settle(Town);
    auto Highway=[&](FVector A,FVector B,double Width=17.) {
        const double Span=(B-A).Size();
        const int M=FMath::Max(1,FMath::RoundToInt(Span/11.));
        const FVector Step=(B-A)/M;
        Beam(A-FVector(0,0,.24),B-FVector(0,0,.24),Width,Road,.60);
        for(int i=0;i<M;i++) {
            const FVector Dash=A+Step*(i+.33)+FVector(0,0,.094);
            Beam(Dash,Dash+Step*.46,.21,0xcac9be,.027);
        }
        const FVector Side=FVector(-Step.Y,Step.X,0.).GetSafeNormal()*(Width*.5-.72);
        for(double K:{-1.,1.}) {
            const FVector Shift=Side*K+FVector(0.,0.,.078);
            Beam(A+Shift,B+Shift,.16,0xd1ccbb,.027);
        }
    };
    Highway({-1414.8,-90.,3.},{-1290.,-90.,3.},23.4); Avenue(); Highway({-742.,-90.,3.},{-501.,-90.,3.},23.4);
    Highway({-1421.6,0.,3.},{-622.,0.,3.});
    Highway({-718.,-90.,3.},{-718.,0.,3.});
    Highway({-621.,-90.,3.},{-621.,0.,3.});
    Highway({750.,-90.,3.},{EastBridgeStart,-90.,3.},23.4);
    Highway({EastBridgeEnd,-90.,3.},{wijk::Place("nieuw/poort-west").x,-90.,3.},23.4);          // where the boulevard of the new city begins
    Highway({871.,-90.,3.},{871.,83.,3.});
    Highway({766.,83.,3.},{871.,83.,3.});
    Countryside(); Bruggen(); Finds();
    for (const Lake& L:Lakes) {
        const double Y=L.y-L.side*(L.ry+120.);
        // The pier begins at the far side of the road round the lake.
        for(int j=5;j<170;j++) {
            const double DY=Y+L.side*j;
            Put(Box,0x8c6c4a,{L.x,DY,2.77},{9.98,.97,.55});
            if(j%9==0 && j>5) for(double K:{-1.,1.})
                Mooring(L.x+K*4.82,DY,3.045,j/9+(K>0.?1:0),K>0.?180.:0.);
        }
        for(int k=0;k<8;k++) {
            const double X=L.x-38.-k*22.;
            const double CY=Y-L.side*(17.+k*1.6);
            Solid(Facade+5,X,CY,3.,17.,13.,6.4);
            for(double S:{-1.,1.})
{
                Put(Box,0x443832,{X+S*4.6,CY,11.27},{10.17,14.4,.33},FRotator(-S*21.,0,0));
                Put(Box,0xe6dcc6,{X+S*3.49,CY,9.7},{8.6,12.9,3.4},FRotator(-S*21.,0,0));   // the gables under the roof were open
            }
            Put(Box,Wood,{X,CY+L.side*8.,3.2},{17.,3.45,.33});
        }
    }
    // What grows in the open country comes from the tables of the biomes: Nature() (IslandNatuur.inl).
    // Ferry terminal and a tree-lined quay between the financial district and the water.
    for(int k=0;k<75;k++) {
        const double Y=-586.+k*13.8;
        if(FMath::Abs(Y+90.)<26.) continue;
        const double Size=Random.FRandRange(.88,1.57),Tall=k%2==0?Random.FRandRange(11.,20.):0.;
        if(FMath::Abs(Y-PortY)<222.) continue;                           // not between the boxes of the port
        Palm(1541.,Y,Size);
        if(k%2==0) Tree(1523.,Y,Tall,false);
    }
    // Two blocks and three bare jetties stood here: now the marina (IslandJacht.inl). What is planted after this keeps its dice.
    for(int i=0;i<36;i++) Random.FRand();
    // Crowds are confined to protected decks, never the driving or landing line.
    Promenade(-475.,-12.5,1.,true);
    Promenade(-474.,12.5,-1.,false);
    Promenade(-271.,28.,-1.,false);
    Promenade(572.,-42.,1.,true);                                        // behind the taxiway: from here they watch the planes
    Promenade(640.,27.,-1.,false);
}

void FIslandBuilder::Promenade(double X,double Y,double Direction,bool Canopy)
{
    // A continuous plinth and rail keep the public area separate from the track.
    constexpr double Deck=4.21;
    Put(Box,Concrete,{X,Y,Deck-.8},{46.,5.,1.6});
    Put(Box,0xb6aea1,{X,Y,Deck},{46.,5.,.13});
    Wall(X,Y,46.,5.,Deck+2.65);
    const double Front=Y+Direction*2.39;
    for(int i=-11;i<=11;i++) Put(Box,0x353c3e,{X+i*2.,Front,Deck+.64},{.095,.11,1.31});
    for(double Z:{.31,.72,1.22}) Put(Box,Grey,{X,Front,Deck+Z},{46.,.1,.081});
    if(Canopy) {
        for(int i=-2;i<=2;i++)
            Put(Cylinder,Ink,{X+i*10.,Y-Direction*2.16,Deck+2.25},{.24,.24,4.5});
        Put(Box,0x292f33,{X,Y,Deck+4.4},{47.,6.,.36});
        Put(Box,0xd18c45,{X,Front+Direction*.63,Deck+4.39},{47.,.13,.14});
        Put(Box,0x9b9e9c,{X,Y-Direction*2.42,Deck+1.23},{46.,.26,2.52});
    }
    // Strollers and people who lean on the rail to watch the cars go by.
    const int N=Pawn->Folk.Num();
    for(int j=0;j<6;j++) Stroll({X-21.,Y+(j%2?.5:-.6)},{X+21.,Y+(j%2?.5:-.6)},Deck+.065,j==5?EFigure::Kids:EFigure::Town,N+j*3,true);
    for(int j=0;j<5;j++) Pawn->Folk[Pawn->AddFolk(j==2?EFigure::Kids:EFigure::Town,N+j*5+1,X-17.+j*8.6,Y+Direction*1.6,Deck+.065,Direction*90.,0.,j%2==0)].bDeck=true;
}

#include "IslandPerks.inl"
#include "IslandPlay.inl"
#include "IslandHall.inl"
#include "IslandLands.inl"
#include "IslandDino.inl"
#include "IslandLavaStroom.inl"
#include "IslandWagensRig.inl"
#include "IslandCockpit.inl"
#include "IslandPlaces.inl"
#include "IslandStadionBouw.inl"
#include "IslandDorpPlek.inl"
#include "IslandTochtPlek.inl"
#include "IslandPlek.inl"
#include "IslandPlekCastle.inl"
#include "IslandPlekVuur.inl"
#include "IslandPlekBrug.inl"
#include "IslandPlekRace.inl"
#include "IslandPlekSchip.inl"
#include "IslandPlekLucht.inl"
#include "IslandWerfVeld.inl"
#include "IslandWerfKade.inl"
#include "IslandSloop.inl"
#include "IslandVisser.inl"
#include "IslandJacht.inl"
#include "IslandZwaai.inl"
#include "IslandWindhal.inl"
#include "IslandRoei.inl"
#include "IslandSchijn.inl"
#include "IslandAarde.inl"
#include "IslandToren.inl"
#include "IslandRuimte.inl"
#include "IslandLanceer.inl"
#include "IslandPlekRig.inl"
#include "IslandPlekRuimte.inl"
#include "IslandTownsfolk.inl"
#include "IslandStreets.inl"
#include "IslandGevel.inl"
#include "IslandHamlets.inl"
#include "IslandLagune.inl"
#include "IslandRegenboog.inl"
#include "IslandKoepel.inl"
#include "IslandSchuiten.inl"
#include "IslandHof.inl"
#include "IslandKabel.inl"
#include "IslandLines.inl"
#include "IslandFlank.inl"
#include "IslandWest.inl"
#include "IslandEast.inl"
#include "IslandStrand.inl"
#include "IslandCountry.inl"
#include "IslandSights.inl"
#include "IslandPark.inl"
#include "IslandSpelWeide.h"
#include "IslandSpelWeide.inl"
#include "IslandCrowd.inl"
#include "IslandStadionVolk.inl"
#include "IslandPlekFolk.inl"
#include "IslandCompany.inl"
#include "IslandArtiestPlek.inl"
#include "IslandBuiten.inl"
#include "IslandBreak.inl"
#include "IslandTrack.inl"
#include "IslandHome.inl"
#include "IslandThuis.inl"
#include "IslandTale.inl"
#include "IslandRailway.inl"
#include "IslandMaking.inl"
#include "IslandWorkshop.h"
#include "IslandWorkshop.inl"
#include "IslandKerst.inl"
#include "IslandWonders.inl"
#include "IslandSolids.inl"

void AIslandPilot::AssembleRig(FRig& Rig,int Model) { FIslandBuilder(this).BuildRig(Rig,Model,nullptr); }

// Everything solid, breakable and loose that the builder put on the island, apart from what the house, the ship
// and the launch centre bring along themselves. Tests/Child.cpp plays in it: see Tests/World.txt there.
FString SolidPlan(const island::Game& G)
{
    Game Plain;
    const size_t Before=Plain.walls.size(),Steps0=Plain.stairs.size();
    for(const Inside* Own:{&HouseInside,&ShipInside,&SpaceInside,&CastleInside,&VuurInside,&PiraatInside,&LoodsInside,&BoorInside}) Plain.Furnish(*Own);
    const auto Wall=[](const Block& B) {
        FString Line=FString::Printf(TEXT("%.3f %.3f %.3f %.3f %.3f %.3f %d"),B.x,B.y,B.halfX,B.halfY,B.top,FMath::Max(B.low,-99.),int(B.deck));
        if(B.turn.angle!=0. || B.firm) Line+=FString::Printf(TEXT(" %.5f"),B.turn.angle);        // only what stands askew has an eighth number
        if(B.firm) Line+=TEXT(" 1");                                                      // and what IslandSolid.cpp made a ninth
        return Line;
    };
    const auto Slope=[](const Stair& S) {
        return FString::Printf(TEXT("%.3f %.3f %.3f %.3f %.3f %.3f %.3f"),S.x0,S.y0,S.z0,S.x1,S.y1,S.z1,S.half);
    };
    TSet<FString> Known;
    for(size_t i=Before;i<Plain.walls.size();i++) Known.Add(Wall(Plain.walls[i]));
    for(size_t i=Steps0;i<Plain.stairs.size();i++) Known.Add(Slope(Plain.stairs[i]));
    FString Out;
    TArray<int> Number;
    int Count=0;
    for(const Block& B:G.walls) {
        const FString Line=Wall(B);
        const bool bOwn=Known.Contains(Line);
        Number.Add(bOwn?-1:Count);
        if(bOwn) continue;
        Out+=TEXT("W ")+Line+TEXT("\n"); ++Count;
    }
    for(const Stair& S:G.stairs) if(const FString Line=Slope(S); !Known.Contains(Line)) Out+=TEXT("S ")+Line+TEXT("\n");
    for(const Chute& C:G.chutes) if(C.called && !C.swing) {
        Out+=FString::Printf(TEXT("C %hs %.2f %d %d"),C.id,C.speed,int(C.lift),int(C.line.size()));
        for(const Waypoint& Q:C.line) Out+=FString::Printf(TEXT(" %.2f %.2f %.2f"),Q.x,Q.y,Q.z);
        Out+=TEXT("\n");
    }
    // The trees as well: he bumps into their trunks. A tenth to twelfth number: how thick that is, and where it stands from its foot.
    for(const Frail& F:G.crash.frails) {
        Out+=FString::Printf(TEXT("F %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d"),int(F.kind),F.x,F.y,F.z,F.high,F.wide,F.halfX,F.halfY,
                             F.wall>=0 && F.wall<Number.Num()?Number[F.wall]:-1);
        if(F.core>0.) Out+=FString::Printf(TEXT(" %.3f %.3f %.3f"),F.core,F.coreX,F.coreY);
        Out+=TEXT("\n");
    }
    for(const Prop& P:G.props) if(!P.mine) Out+=FString::Printf(TEXT("P %d %.3f %.3f %.3f %.2f %.2f %d %.4f %.4f %.4f %.4f\n"),int(P.kind),P.hx,P.hy,P.hz,P.hyaw,P.size,P.group,P.hq.x,P.hq.y,P.hq.z,P.hq.w);
    for(const auto& H:G.hooks) Out+=FString::Printf(TEXT("H %d %.3f %.3f %.3f %.3f\n"),H.prop,H.x,H.y,H.z,H.length);
    for(const Pickup& P:G.pickups) if(P.kind!=Item::Star) Out+=FString::Printf(TEXT("K %d %.2f %.2f %.2f %.2f\n"),int(P.kind),P.x,P.y,P.z,P.yaw);
    return Out;
}
