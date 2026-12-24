#pragma once
#include "CoreMinimal.h"
#include "IslandCityFloor.h"
namespace island::dorp { double Voet(double x,double y,double z,bool zacht); }      // the squares and paths of the villages (IslandDorp.cpp)

namespace island::hamlet { double Rug(double x,double y,double z); }                     // the grass on the hill houses and the grass roofs (IslandHamlets.cpp)

// The road meshes stand slightly proud of the terrain. Use the actual top of
// each strip at the tyres, including the slope through a banked join. Keep
// this visual correction out of the jump, driving and collision rules.
struct FIslandRoadDeck
{
    struct FStrip {
        FVector Top,Long,Across,Up;
        double HalfLength,HalfWidth;
    };
    TArray<FStrip> Strips;
    TMap<FIntPoint,TArray<int32>> Grid;

    static FIntPoint Cell(double X,double Y) { return {int32(FMath::FloorToInt(X/32.)),int32(FMath::FloorToInt(Y/32.))}; }
    void Add(const FVector& At,const FVector& Size,const FRotator& Rot)
    {
        const FRotationMatrix Axes(Rot);
        const FVector Long=Axes.GetUnitAxis(EAxis::X), Across=Axes.GetUnitAxis(EAxis::Y), Up=Axes.GetUnitAxis(EAxis::Z);
        if(Up.Z<.65 || FMath::Min(Size.X,Size.Y)<1.) return;
        const FVector Top=At+Up*(.5*Size.Z);
        const FVector Span=(Long.GetAbs()*Size.X+Across.GetAbs()*Size.Y)*.5;
        const FIntPoint A=Cell(Top.X-Span.X,Top.Y-Span.Y), B=Cell(Top.X+Span.X,Top.Y+Span.Y);
        const int32 Index=Strips.Add({Top,Long,Across,Up,.5*Size.X,.5*Size.Y});
        for(int32 Y=A.Y;Y<=B.Y;Y++) for(int32 X=A.X;X<=B.X;X++) Grid.FindOrAdd(FIntPoint(X,Y)).Add(Index);
    }
    double Rise(double X,double Y,double GroundZ) const
    {
        double Result=0.;
        // A street that goes over another one, when he is up there.
        if(double Lift=0.;island::wijk::Over(X,Y,Lift)) { const double Above=island::Ground+Lift+island::wijk::RoadTop-GroundZ; if(Above>0. && Above<1.25) return Above; }
        // The floor of a city with a plan: it follows the hills and is no row of strips.
        if(const double Laid=island::wijk::Crust(X,Y);Laid>0.) {
            const double Above=island::Ground+island::wijk::Level(X,Y)+Laid-GroundZ;
            if(Above>0. && Above<1.25) Result=Above;
        }
        if(const double Laid=island::dorp::Voet(X,Y,GroundZ,false);Laid>Result) Result=Laid;
        if(const double Grass=island::hamlet::Rug(X,Y,GroundZ);Grass>Result) Result=Grass;
        if(const auto* Near=Grid.Find(Cell(X,Y))) for(int32 Index:*Near) {
            const FStrip& S=Strips[Index];
            FVector D(X-S.Top.X,Y-S.Top.Y,0.);
            D.Z=-FVector::DotProduct(D,S.Up)/S.Up.Z;
            const double Above=S.Top.Z+D.Z-GroundZ;
            // Decks overhead and roads under bridges belong to other layers. Where a side road leaves a slope
            // the straight strip may stand a metre above the ground that the simulation knows.
            if(Above<=Result || Above>1.25) continue;
            const double Edge=FMath::Min(S.HalfLength-FMath::Abs(FVector::DotProduct(D,S.Long)),
                                          S.HalfWidth-FMath::Abs(FVector::DotProduct(D,S.Across)));
            if(Edge>=0.) Result=Above;
        }
        return Result;
    }
};
