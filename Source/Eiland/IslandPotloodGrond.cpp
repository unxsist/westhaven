// The magic pencil on the screen, the land: hills that rise out of the ground with everything that stands on them, and the road that
// rolls out in front of his wheels. How it moves is in IslandPotloodLand.cpp.
#include "IslandPotloodShow.h"
#include "IslandPotloodVel.h"
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

using namespace penshow;
namespace growth { UTexture2D* Picture(int W,int H,const TArray<FColor>& From,TextureAddress Edge); }        // IslandGrowth.cpp

// The grass of one square of a hill goes, and is sown again.
void UIslandPenShow::Resow(int I,int J)
{
    auto& Gr=Pawn->Growth; if(!Gr.bReady) return;
    constexpr int Side=AIslandPilot::FGrowth::Side; constexpr double Patch=AIslandPilot::FGrowth::PatchCell; const auto Turned=[](int A) { return ((A%Side)+Side)%Side; };
    const int A0=FMath::FloorToInt(I*pen::MoundWide/Patch),A1=FMath::FloorToInt((I+1)*pen::MoundWide/Patch),B0=FMath::FloorToInt(J*pen::MoundWide/Patch),B1=FMath::FloorToInt((J+1)*pen::MoundWide/Patch);
    for(int B=B0;B<=B1;B++) for(int A=A0;A<=A1;A++) { auto& Each=Gr.Patches[Turned(B)*Side+Turned(A)]; if(Each.At==FIntPoint(A,B)) Each.At=FIntPoint(MAX_int32,MAX_int32); }
}

// Trees, bushes, posts and stones stand on the ground, so they go along with it.
void UIslandPenShow::Hoist(int I,int J,bool bStill)
{
    auto& V1=Pawn->Shroud; if(!V1.bReady) return;
    const auto& P=Pawn->Game.pencil; constexpr int Part=int(pen::MoundWide/16.);
    for(int B=0;B<Part;B++) for(int A=0;A<Part;A++) {
        const TArray<int32>* Square=V1.Cells.Find((uint32(I*Part+A+32768)<<16)|uint32(J*Part+B+32768)); if(!Square) continue;
        for(const int32 Id:*Square) {
            auto& T=V1.Things[Id]; FRaised* Old=Raised.Find(Id);
            if(const FDuck* D=Ducks.Find(Id)) if(D->bStarted) continue;                            // it bows for a line of his
            const double Want=P.Raise(T.Middle.X,T.Middle.Y),Now=Old?Old->Lift:0.;
            if(FMath::Abs(Want-Now)<(bStill?.004:.06)) continue;
            if(!Old) {
                // Only what stands on the ground here. A lamp on a wall or a flag on a roof stays where it is; and on the roof there is no hill.
                const double Land=Surface(T.Middle.X,T.Middle.Y); double Foot=1.e9; for(const auto& Each:T.Parts) Foot=FMath::Min(Foot,double(Each.Home.GetLocation().Z)*.01);
                if(!T.Parts.Num() || T.bGone || Foot>Land+1.6 || Foot<Land-3.) continue;
                FRaised New; bool bHere=true;
                for(const auto& Each:T.Parts) { FTransform H; bHere=bHere && Each.Row && Each.Row->GetInstanceTransform(Each.Index,H,false) && H.GetLocation().Z>-80000.; New.Homes.Add(H); }
                if(!bHere) continue;                                                             // it fell over
                Old=&Raised.Add(Id,New);
            }
            for(int k=0;k<T.Parts.Num();k++) {
                auto& Each=T.Parts[k]; FTransform To=Old->Homes[k],Is; To.AddToTranslation(FVector(0.,0.,Want*100.));
                if(Each.bGone) { Each.Home=To; continue; }                                      // out of the picture just now: it comes back on the hill
                if(!Each.Row->GetInstanceTransform(Each.Index,Is,false) || Is.GetLocation().Z<-80000.) continue;
                Each.Row->UpdateInstanceTransform(Each.Index,To,false,false,true); Each.Home=To;
            }
            T.Middle.Z+=Want-Now; Old->Lift=Want;
            if(bStill && Want==0.) Raised.Remove(Id);
        }
    }
}

void UIslandPenShow::Earth(double Dt)
{
    const auto& P=Pawn->Game.pencil; const auto& Mounds=P.Table().mounds;
    if(Mounds.empty() && !Earths.Num()) return;
    static UMaterialInterface* Meadow=nullptr; if(!Meadow) Meadow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Meadow.M_Meadow"));
    // The land asks a map how far the nearest road is, and lies there as gravel and verge. His hill is a meadow, also where he draws it over the asphalt: it has a map of its own.
    if(!Turf && Meadow) {
        Lawn=growth::Picture(1,1,{FColor(255,0,107,0)},TA_Clamp);
        Turf=UMaterialInstanceDynamic::Create(Meadow,this); static const TCHAR* const Names[]={TEXT("Map"),TEXT("Trail"),TEXT("Climate"),TEXT("Soils")};
        for(int i=0;i<4;i++) if(UTexture2D* Sheet=i?(Pawn->GrowthSheets.IsValidIndex(i)?Pawn->GrowthSheets[i].Get():nullptr):Lawn.Get()) Turf->SetTextureParameterValue(Names[i],Sheet);
    }
    const FVector Eye=Pawn->Camera->GetComponentLocation()*.01; auto& R=Pawn->Effects.Random;
    for(int k=Earths.Num()-1;k>=0;k--) if(Mounds.find(Earths[k].Name)==Mounds.end()) { Hoist(Earths[k].I,Earths[k].J,true); Free(Earths[k].Mesh); Resow(Earths[k].I,Earths[k].J); Earths.RemoveAtSwap(k); }
    constexpr int Net=pen::MoundNet; int Left=14; double Loud=0.;
    for(const auto& Pair:Mounds) {
        const pen::Mound& M=Pair.second; if(M.up.empty()) continue;
        FEarth* Mine=Earths.FindByPredicate([&](const FEarth& E) { return E.Name==Pair.first; });
        if(!Mine) { Earths.AddDefaulted(); Mine=&Earths.Last(); Mine->Name=Pair.first; Mine->I=M.i; Mine->J=M.j; }
        const FVector2D Mid((M.i+.5)*pen::MoundWide,(M.j+.5)*pen::MoundWide); const double Off=FVector2D::Distance(Mid,FVector2D(Eye.X,Eye.Y));
        if(M.moves && Off<140.) Loud=FMath::Max(Loud,FMath::Square(1.-Off/140.));
        if(Mine->Stamp==M.stamp || Left<=0) continue;
        Left--; Mine->Stamp=M.stamp;
        const double X0=M.i*pen::MoundWide,Y0=M.j*pen::MoundWide;
        if(!Mine->Land.Num()) {
            for(int B=0;B<Net;B++) for(int A=0;A<Net;A++) {
                const double X=X0+A*pen::MoundStep,Y=Y0+B*pen::MoundStep; Mine->Land.Add(Pawn->DrawnLand(X,Y)-P.Raise(X,Y));
                Mine->Shade.Add(float(FMath::PerlinNoise2D(FVector2D(X,Y)*.012)*.52+FMath::PerlinNoise2D(FVector2D(X,Y)*.0035)*.81+.47));
            }
        }
        // Where there is no hill it lies just under the land that is there.
        const auto Up=[&](int A,int B) { return double(M.up[size_t(B*Net+A)]); };
        const auto High1=[&](int A,int B) { if(A<0 || B<0 || A>=Net || B>=Net) return Pawn->DrawnLand(X0+A*pen::MoundStep,Y0+B*pen::MoundStep); return double(Mine->Land[B*Net+A])+Up(A,B); };
        FSheet S; TArray<FVector2D> Country; Country.Reserve(Net*Net); int Shown=0;
        for(int B=0;B<Net;B++) for(int A=0;A<Net;A++) {
            const double X=X0+A*pen::MoundStep,Y=Y0+B*pen::MoundStep,U=Up(A,B),H=High1(A,B); const FVector N1=FVector(High1(A-1,B)-High1(A+1,B),High1(A,B-1)-High1(A,B+1),2.*pen::MoundStep).GetSafeNormal(); const double Dim=Mine->Shade[B*Net+A];
            // Green, as on his picture: only a wall of it is rock, and only where it comes out of the water it has a beach. The normals are flatter than it is, because the land lays bare earth on every slope he likes to roll down.
            const double Stony=FMath::Clamp((.62-N1.Z)*4.,0.,1.),Sandy=FMath::Clamp(FMath::Max((2.4-H)*1.62*(1.-FMath::SmoothStep(.5,1.6,Mine->Land[B*Net+A])),Strand(X,Y)*FMath::Clamp(1.-U*.5,0.,1.)),0.,1.);
            const FVector Soft1=FVector(N1.X*.52,N1.Y*.52,N1.Z).GetSafeNormal();
            S.P.Add(FVector(X,Y,H-.14*(1.-FMath::SmoothStep(0.,.25,U)))*100.); S.N.Add(Soft1); S.UV.Add({X*.01,Y*.01}); S.C.Emplace(float(Stony),float(FMath::Clamp(.18+Dim*.79,.28,1.)),float(Sandy),1.f); Country.Add({Snowfield(X,Y,H),Desert(X,Y)});
        }
        const auto Any=[&](int k) { return FMath::Max(M.up[size_t(k)],M.want.empty()?0.f:M.want[size_t(k)])>.01f; };
        for(int B=0;B+1<Net;B++) for(int A=0;A+1<Net;A++) {
            const int a=B*Net+A,b=a+Net,c=b+1,d=a+1;
            if(Any(a)||Any(b)||Any(c)) S.I.Append({a,b,c}); if(Any(a)||Any(c)||Any(d)) S.I.Append({a,c,d});
        }
        Shown=S.I.Num()?int(FCrc::MemCrc32(S.I.GetData(),S.I.Num()*sizeof(int32))|1u):0;                      // which of its triangles are there
        if(!Shown) { if(Mine->Mesh) { Free(Mine->Mesh); Mine->Mesh=nullptr; } }
        else {
            const bool bSame=Mine->Mesh && Mine->Shown==Shown;
            if(!Mine->Mesh) Mine->Mesh=Fresh();
            if(bSame) Mine->Mesh->UpdateMeshSection_LinearColor(0,S.P,S.N,S.UV,Country,TArray<FVector2D>(),TArray<FVector2D>(),S.C,TArray<FProcMeshTangent>(),false);
            else { Mine->Mesh->CreateMeshSection_LinearColor(0,S.P,S.I,S.N,S.UV,Country,TArray<FVector2D>(),TArray<FVector2D>(),S.C,TArray<FProcMeshTangent>(),false,false); Mine->Mesh->SetMaterial(0,Turf?static_cast<UMaterialInterface*>(Turf.Get()):Pawn->Living(Meadow)); }
        }
        Mine->Shown=Shown;
        Hoist(M.i,M.j,!M.moves);
        // Grass: gone when the ground begins to sink under it, and there again as soon as it lies still. What rises buries the old by itself.
        if(M.moves && Mine->bGrown) { Mine->bGrown=false; Resow(M.i,M.j); }
        if(!M.moves) { Mine->bGrown=true; Resow(M.i,M.j); }
        // Crumbs of earth and dust where it comes up.
        if(M.moves && Dt>0. && Off<110.) for(int q=0;q<3;q++) {
            const int A=R.RandRange(1,Net-2),B=R.RandRange(1,Net-2),k=B*Net+A; const double Goes=double(M.want[size_t(k)]-M.up[size_t(k)]); if(Goes<.5) continue;
            const FVector At1(X0+A*pen::MoundStep,Y0+B*pen::MoundStep,High1(A,B)+.1);
            if(q==0) Pawn->Effects.Emit(At1,FVector(R.FRandRange(-1.f,1.f),R.FRandRange(-1.f,1.f),R.FRandRange(.4f,1.6f)),FLinearColor(.52f,.42f,.30f,.35f),EIslandMask::Dust,1.3,.8,1.6,-.2);
            else Pawn->Effects.Emit(At1,FVector(R.FRandRange(-2.f,2.f),R.FRandRange(-2.f,2.f),R.FRandRange(2.f,5.5f)),q==1?FLinearColor(.30f,.62f,.16f,1.f):FLinearColor(.42f,.29f,.17f,1.f),EIslandMask::Leaf,R.FRandRange(.6f,1.2f),R.FRandRange(.05f,.13f),0.,9.);
        }
    }
    if(Loud>.01) Pawn->Sounds.Hold(ESound::volcano_rumble,.34*Loud,1.25);
}

// The road ahead of his wheels: it comes off a big roll that runs before him.
void UIslandPenShow::Unrolled(double Dt)
{
    const auto& P=Pawn->Game.pencil; const auto& C=P.carpet; bRolls=false;
    const bool On=C.on && !C.waits; const double Want=On?1.:0.;
    Ahead+=(Want-Ahead)*(1.-FMath::Exp(-Dt*(On?5.:9.)));
    if(!On && Ahead<.05) { Ahead=0.; if(RollOut && RollOut->IsVisible()) { RollOut->SetVisibility(false); RollOut->ClearAllMeshSections(); } return; }
    if(!On) { if(RollOut) RollOut->SetVisibility(false); return; }
    if(!RollOut) RollOut=Fresh();
    const pen::Spec& S=pen::Of(P.sort); const int n=6+int(Ahead*(P.sort==pen::Sort::Rainbow?26.:20.));
    Line L; L.sort=P.sort; if(const Line* Real=P.Find(P.Table().mine)) L.look=Real->look; L.id=-9;
    const double Speed=Pawn->Game.Player().speed;
    double X=C.x-6.*FMath::Cos(C.yaw),Y=C.y-6.*FMath::Sin(C.yaw),Z=C.z-6.*C.grade,Yaw=C.yaw,Grade=C.grade;
    const double Aim=FMath::Clamp(C.lift>.3?S.up*.8:C.lift<-.3?-S.up*.6:0.,-S.up,S.up);
    for(int k=0;k<n+7;k++) {
        Node Q; const double Sl=1./FMath::Sqrt(1.+Grade*Grade); Q.fx=FMath::Cos(Yaw)*Sl; Q.fy=FMath::Sin(Yaw)*Sl; Q.fz=Grade*Sl; Q.ux=-FMath::Cos(Yaw)*Grade*Sl; Q.uy=-FMath::Sin(Yaw)*Grade*Sl; Q.uz=Sl;
        Q.x=X+Q.ux*S.heart; Q.y=Y+Q.uy*S.heart; Q.z=Z+Q.uz*S.heart+.012; L.nodes.push_back(Q);
        X+=FMath::Cos(Yaw); Y+=FMath::Sin(Yaw); Z+=Grade;
        if(k>=6) { Yaw+=C.bend*FMath::Max(0.,1.-(k-6)/26.); Grade+=FMath::Clamp(Aim-Grade,-1./26.,1./26.)*(FMath::Abs(Aim-C.grade)>.02?1.:0.); }
    }
    Slab(RollOut,L,0,n+6,false); if(!RollOut->IsVisible()) RollOut->SetVisibility(true);
    // The roll itself: a fat wheel across the road, that turns as fast as he drives.
    RollTurn+=Speed*Dt/1.05; const Node& Q=L.nodes.back(); const FVector Fw=Way(Q),Up1=High(Q),Rt=Side(Q),O=At(Q)+Up1*(1.05-S.heart); const double Half=P.sort==pen::Sort::Rainbow?3.4:3.7,Round=1.05; constexpr int Parts=26;
    bRolls=true; RollTop=O+Up1*(Round+.1); RollSide=Rt;
    FSheet Skin1,Lit; const auto Ring=[&](FSheet& To,double X0,double X1,double R1,const FLinearColor& Tone) {
        const int q=To.P.Num(); for(int i=0;i<=Parts;i++) { const double A=2.*PI*i/Parts; const FVector D=Up1*FMath::Cos(A)+Fw*FMath::Sin(A); To.Add(O+Rt*X0+D*R1,D,0.,0.,Tone); To.Add(O+Rt*X1+D*R1,D,0.,0.,Tone); }
        for(int i=0;i<Parts;i++) To.Quad(q+2*i,q+2*i+1,q+2*i+2,q+2*i+3); };
    if(P.sort==pen::Sort::Rainbow) { static const uint32 Bow1[7]={0xff3b3b,0xff8a1c,0xffdf2e,0x3fd45a,0x2fa8ff,0x4b5be8,0xa44be8}; for(int i=0;i<7;i++) Ring(Lit,-3.15+i*.9,-2.25+i*.9,Round,Dye(Bow1[i],.55f)); }
    else {
        Ring(Skin1,-Half+.35,Half-.35,Round,Dye(0x4a5058)); for(double E:{-1.,1.}) Ring(Skin1,E>0.?Half-.35:-Half,E>0.?Half:-Half+.35,Round+.03,Dye(0xffffff));
        // White dashes and red blocks go round with it.
        for(int i=0;i<4;i++) { const double A=-RollTurn+i*PI*.5; const FVector D=Up1*FMath::Cos(A)+Fw*FMath::Sin(A),T1=Up1*-FMath::Sin(A)+Fw*FMath::Cos(A); Bar(Skin1,O+D*(Round+.005)-T1*.45,O+D*(Round+.005)+T1*.45,D,.09,.02,Dye(0xffffff)); for(double E:{-1.,1.}) Bar(Skin1,O+Rt*E*(Half-.17)+D*(Round+.03)-T1*.42,O+Rt*E*(Half-.17)+D*(Round+.03)+T1*.42,D,.19,.03,Dye(0xe5322d)); }
    }
    // Its two ends: a spiral, like a rolled up carpet.
    for(double E:{-1.,1.}) {
        FSheet& To=Skin1; const int q=To.P.Num(); To.Add(O+Rt*E*Half,Rt*E,0.,0.,Dye(0xffffff)); for(int i=0;i<=Parts;i++) { const double A=2.*PI*i/Parts; To.Add(O+Rt*E*Half+(Up1*FMath::Cos(A)+Fw*FMath::Sin(A))*Round,Rt*E,0.,0.,Dye(0xffffff)); }
        for(int i=0;i<Parts;i++) if(E>0.) To.I.Append({q,q+2+i,q+1+i}); else To.I.Append({q,q+1+i,q+2+i});
        for(int i=0;i<34;i++) { const double A=-RollTurn+i*.42,B=A+.42,Ra=.10+i*.026,Rb=Ra+.026; Bar(To,O+Rt*E*(Half+.02)+(Up1*FMath::Cos(A)+Fw*FMath::Sin(A))*Ra,O+Rt*E*(Half+.02)+(Up1*FMath::Cos(B)+Fw*FMath::Sin(B))*Rb,Rt*E,.035,.02,Dye(P.sort==pen::Sort::Rainbow?(i/5%2?0xff5fb0:0x2fa8ff):0x3a4048)); }
    }
    int Count=RollOut->GetNumSections();
    for(FSheet* Each:{&Skin1,&Lit}) if(Each->P.Num()) { RollOut->CreateMeshSection_LinearColor(Count,Each->P,Each->I,Each->N,Each->UV,Each->C,TArray<FProcMeshTangent>(),false,false); RollOut->SetMaterial(Count++,Skin[Each==&Lit?Shine:Gloss]); }
    if(Dt<=0.) return;
    auto& R=Pawn->Effects.Random; Spray+=Dt*(26.+Speed*2.6);
    for(;Spray>1.;Spray-=1.) {
        static const FLinearColor Glitter[]={{1.f,.86f,.25f,1.f},{.35f,1.f,.92f,1.f},{1.f,.45f,.75f,1.f},{1.f,1.f,1.f,1.f}};
        const FVector At1=O-Up1*(Round-.1)+Fw*.5+Rt*R.FRandRange(-3.6f,3.6f);
        Pawn->Effects.Emit(At1,Fw*(Speed+R.FRandRange(1.f,4.f))+Rt*R.FRandRange(-2.f,2.f)+Up1*R.FRandRange(.5f,4.f),Glitter[R.RandRange(0,3)],R.FRand()<.75f?EIslandMask::Core:EIslandMask::Halo,R.FRandRange(.35f,.9f),R.FRandRange(.08f,.2f),-.1,3.);
    }
}
