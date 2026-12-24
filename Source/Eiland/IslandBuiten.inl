// Out of doors in the parks, on the beach and round his own house: families on a rug in the grass with something nice to eat, and children who fly a
// kite. Who sits there and what he does is in IslandTownsfolk.cpp; the kites fly in IslandBuitenShow.inl. Included at the end of IslandWorld.cpp.
#include "IslandTownsfolk.inl"
#include "IslandVlieger.h"
namespace buiten { constexpr double Wind=.70; }           // which way it blows over all the islands (radians): every kite stands the same way
void FIslandBuilder::Outdoors()
{
    using IslandTown::EDo;
    if(!AIslandPilot::TownFits()) return;
    FRandomStream Luck(60417); int Rugs=0;
    const auto High=[&](double X,double Y,double Near) { return Pawn->FloorDrawn(X,Y,Near+.9); };
    // In the grass, and not across the edge of a play place.
    const auto Green=[&](double X,double Y,double R) { for(const FVector& Each:PlayRounds) if(FMath::Square(X-Each.X)+FMath::Square(Y-Each.Y)<FMath::Square(Each.Z+R)) return false; return true; };
    // A rug of 2.4 by 2 metres that lies as the ground lies, with a basket and three plates, and two to four people round them.
    const auto Rug=[&](double X,double Y,double Far) {
        if(!Room(X,Y,2.,Far) || !Green(X,Y,2.)) return false;
        const double Z=High(X,Y,Terrain(X,Y)), Turn=Luck.FRandRange(-PI,PI);
        const FVector2D Way(FMath::Cos(Turn),FMath::Sin(Turn)), Aside(-Way.Y,Way.X);
        const auto H=[&](const FVector2D& D) { return High(X+D.X,Y+D.Y,Z); };
        const double Sx=(H(Way)-H(-Way))*.5, Sy=(H(Aside)-H(-Aside))*.5; if(FMath::Abs(Sx)>.17 || FMath::Abs(Sy)>.17) return false;
        const FVector Ax=FVector(Way.X,Way.Y,Sx).GetSafeNormal(), Up=(Ax^FVector(Aside.X,Aside.Y,Sy)).GetSafeNormal(), Ay=Up^Ax; const FRotator Lies=FRotationMatrix::MakeFromXZ(Ax,Up).Rotator();
        const auto On=[&](double A,double L,double U) { return FVector(X,Y,Z)+Ax*A+Ay*L+Up*U; };
        // The cloth: a colour, with white bands both ways.
        static const int Cloth[]={0xe0362e,0x2f7de0,0xf6b92c,0x35a85a,0xe85f9c}; const int Tint=Cloth[Rugs%5];
        Put(Box,Tint,On(0.,0.,.010),{2.4,2.0,.020},Lies);
        for(int i=0;i<3;i++) { Put(Box,White,On((i-1)*.80,0.,.013),{.22,1.99,.020},Lies); Put(Box,White,On(0.,(i-1)*.66,.016),{2.39,.18,.020},Lies); }
        // What they have with them.
        Put(Cylinder,0xa9713a,On(.30,.16,.12),{.40,.30,.20},Lies); Put(Cylinder,0x7c4e24,On(.30,.16,.225),{.42,.32,.025},Lies); Put(Box,0x7c4e24,On(.30,.16,.335),{.035,.30,.025},Lies); for(double S:{-1.,1.}) Put(Box,0x7c4e24,On(.30,.16+S*.142,.28),{.035,.022,.12},Lies);
        static const int Food[]={0xd8202c,0xffa21a,0x7cc242,0xffd84a,0xf07aa8};
        for(int i=0;i<3;i++) {
            const double A=2.1+i*1.35, Px=FMath::Cos(A)*.34-.05, Py=FMath::Sin(A)*.30; Put(Cylinder,0xfafaf5,On(Px,Py,.034),{.23,.23,.014},Lies);
            for(int k=0;k<3;k++) { const double B=A+k*2.094; Put(Sphere,Food[(Rugs+i)%5],On(Px+FMath::Cos(B)*.045,Py+FMath::Sin(B)*.045,.070),FVector(.075)); }
        }
        if(Rugs%2) { Put(Cylinder,0xf3b9c8,On(.02,-.02,.085),{.25,.25,.09},Lies); Put(Sphere,0xd8202c,On(.02,-.02,.145),FVector(.045)); }
        else { Put(Cylinder,0xd8342c,On(.06,-.08,.135),{.085,.085,.22},Lies); Put(Cylinder,0xf4f4f0,On(.06,-.08,.262),{.065,.065,.05},Lies); }
        // They sit at its four sides and look at each other.
        const int Many=2+Luck.RandRange(0,2); const int First=Luck.RandRange(0,3);
        for(int i=0;i<Many;i++) {
            const int Side=(First+(Many==2?i*2:i))%4; const double A=Side==0?.86:Side==2?-.86:0., L=Side==1?.70:Side==3?-.70:0.; const FVector P=On(A,L,.024);
            const bool Child=i && Luck.FRand()<.62; const FVector2D In=FVector2D(X-P.X,Y-P.Y);
            const int Id=Pawn->AddFolk(Child?EFigure::Kids:EFigure::Town,Luck.RandRange(0,9999),P.X,P.Y,P.Z,FMath::RadiansToDegrees(FMath::Atan2(In.Y,In.X))+Luck.FRandRange(-9.f,9.f),0.,true);
            auto& F=Pawn->Folk[Id]; if(F.Person<0) return true;
            F.bDeck=true; Pawn->Busy(Id,int(EDo::Rug)).Rest=uint8(EDo::Rug); Pawn->Buiten.Folk.Add(Id);
        }
        Taken2.Add(FVector(X,Y,2.)); Rugs++; return true;
    };
    // Three children who chase each other round and round.
    const auto Tag=[&](double X,double Y,double Far) {
        constexpr double R=3.2; if(!Room(X,Y,R+.9,Far) || !Green(X,Y,R+.6)) return;
        for(int k=0;k<24;k++) if(!Roomy(X+FMath::Cos(k*PI/12.)*R,Y+FMath::Sin(k*PI/12.)*R,.8)) return;
        const double Z=High(X,Y,Terrain(X,Y)), From=Luck.FRandRange(0.,6.2); const int Many=3+(Pawn->Buiten.Tags.Num()%2);
        for(int i=0;i<Many;i++) {
            const int Id=Pawn->AddFolk(EFigure::Kids,Luck.RandRange(0,9999),X,Y,Z,0.,0.,true); if(Pawn->Folk[Id].Person<0) return;
            auto& F=Pawn->Busy(Id,int(EDo::Stand)); F.Round=R; F.Along=From*R+i*(i==Many-1?2.9:1.7); F.Clip=1; F.Goes=uint8(EDo::Jog); Pawn->Buiten.Folk.Add(Id);
        }
        Pawn->Buiten.Tags.Add(FVector(X,Y,Z)); Taken2.Add(FVector(X,Y,R+1.));
    };
    // Somebody with a kite, where the line has the sky to itself.
    const auto Kite=[&](double X,double Y,double Far) {
        if(Pawn->Buiten.Kites.Num()>=16) return;
        for(int Try=0;Try<14;Try++) {
            const double T=Try*2.39996, R=Far*FMath::Sqrt(Try/14.); double Px=X+FMath::Cos(T)*R, Py=Y+FMath::Sin(T)*R; if(!Room(Px,Py,1.1,8.) || !Green(Px,Py,.8)) continue;
            const double Z=High(Px,Py,Terrain(Px,Py)); bool bFree=true;
            TArray<const Block*> Near; for(const Block& W:Pawn->Game.walls) if(W.top>Z+.4 && FMath::Abs(W.x-Px)<28.+W.halfX+W.halfY && FMath::Abs(W.y-Py)<28.+W.halfX+W.halfY) Near.Add(&W);
            for(double Out=3.;Out<20. && bFree;Out+=2.) {
                const FVector2D P(Px+FMath::Cos(buiten::Wind)*Out,Py+FMath::Sin(buiten::Wind)*Out); if(Out<10.) bFree=Roomy(P.X,P.Y,1.8);
                for(const Block* W:Near) if(W->top>Z+Out*.75-2.2 && W->Touches(P.X,P.Y,Out>10.?5.:2.)) { bFree=false; break; }
            }
            if(!bFree) continue;
            const int Id=Pawn->AddFolk(Pawn->Buiten.Kites.Num()%4==3?EFigure::Town:EFigure::Kids,Luck.RandRange(0,9999),Px,Py,Z,FMath::RadiansToDegrees(buiten::Wind),0.,true); auto& F=Pawn->Folk[Id]; if(F.Person<0) return;
            Pawn->Busy(Id,int(EDo::Kite)); Pawn->Buiten.Folk.Add(Id);
            AIslandPilot::FKite One; One.Who=Id; One.Luck=FMath::Frac(.137+Pawn->Buiten.Kites.Num()*.618034);
            // The kite itself is one stiff piece that turns; its line and its tail are laid anew every picture.
            static const int Paints[][2]={{0xe5322d,0xffc21a},{0x2f7de0,0xf4f4f0},{0x9b4fd0,0x8fe04a},{0xff7a1c,0x23b5b0},{0xf0559a,0xffe04a}}; const auto& Mine=Paints[Pawn->Buiten.Kites.Num()%5];
            One.Sail=Part<UProceduralMeshComponent>(); One.Line=Part<UProceduralMeshComponent>();
            for(auto* Each:{One.Sail,One.Line}) { Each->SetCollisionEnabled(ECollisionEnabled::NoCollision); Each->SetAffectDynamicIndirectLighting(false); Each->SetCullDistance(42000.f); Each->SetVisibility(false); }
            One.Line->SetCastShadow(false);
            // Nose up, seen from him: x to the wind, y aside, z up. Two colours, crosswise.
            const FVector Nose(0.,0.,.80),Tail(0.,0.,-1.15),L(.13,-.72,.20),Rr(.13,.72,.20),Mid(-.03,0.,.20);
            for(int c=0;c<2;c++) {
                TArray<FVector> V,N; TArray<int32> I; TArray<FVector2D> UV;
                const auto Face=[&](const FVector& A,const FVector& B,const FVector& C) { const FVector Out=((C-A)^(B-A)).GetSafeNormal(); for(double S:{1.,-1.}) { const int K=V.Num(); V.Append({A*100.,B*100.,C*100.}); for(int q=0;q<3;q++) { N.Add(Out*S); UV.Add(FVector2D(.5,.5)); } if(S>0.) I.Append({K,K+1,K+2}); else I.Append({K,K+2,K+1}); } };
                if(c==0) { Face(Nose,L,Mid); Face(Tail,Rr,Mid); } else { Face(Nose,Mid,Rr); Face(Tail,Mid,L); }
                One.Sail->CreateMeshSection_LinearColor(c,V,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); One.Sail->SetMaterial(c,Color(Mine[c],true));
            }
            One.Line->SetMaterial(0,Color(0xf6f6f2,true)); One.Line->SetMaterial(1,Color(Mine[0],true));
            Pawn->Buiten.Kites.Add(One); Taken2.Add(FVector(Px,Py,1.6)); return;
        }
    };
    // The parks of the cities: the bigger, the more.
    {
        using namespace wijkplan;
        for(int Town=0;Town<Towns();Town++) for(const Patch& F:island::wijk::Of(Town).patches) if(F.kind==Field::Park) {
            double Wide=0.; for(int k=0;k<16;k++) Wide+=Reach(F,k*PI/8.)/16.;
            const int Many=FMath::Clamp(FMath::RoundToInt(Wide*Wide*PI/420.),2,11);
            for(int i=0;i<Many;i++) { const double A=i*2.39996+.7,R=FMath::Max(3.,(Reach(F,A)-4.)*FMath::Sqrt((i+.6)/Many)); Rug(F.x+FMath::Cos(A)*R,F.y+FMath::Sin(A)*R,7.); }
            for(int i=0;i<(Wide>24.?2:1);i++) Tag(F.x+12.-i*26.,F.y+10.-i*8.,Wide*.7);
            for(int i=0;i<(Wide>24.?2:1);i++) Kite(F.x-14.+i*20.,F.y-6.-i*12.,Wide*.6);
        }
    }
    // The meadow by his own house: the first he sees in the morning.
    Rug(HomeX+14.,HomeY-34.,16.); Rug(HomeX-20.,HomeY-38.,16.); Kite(HomeX-10.,HomeY-40.,26.); Tag(HomeX+4.,HomeY-44.,22.);
    // The beach, the country and the village in the sun.
    for(int i=0;i<4;i++) Rug(BeachX-30.-(i%2)*7.,BeachY-34.+i*22.,9.); for(int i=0;i<3;i++) Kite(BeachX-34.,BeachY-26.+i*30.,14.); Tag(BeachX-36.,BeachY+14.,16.); Tag(FairX-24.,FairY+26.,16.);
    Rug(RocketX-190.,RocketY-24.,14.); Kite(FairX+44.,FairY+40.,30.); Rug(FairX+38.,FairY+34.,20.); Rug(CircuitX-44.,CircuitY+58.,14.);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_OUTDOORS %d rugs, %d kites, %d games of tag, %d people"),Rugs,Pawn->Buiten.Kites.Num(),Pawn->Buiten.Tags.Num(),Pawn->Buiten.Folk.Num());
}
