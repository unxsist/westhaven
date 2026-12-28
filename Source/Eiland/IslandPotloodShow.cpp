// The magic pencil on the screen. See IslandPotloodShow.h; what it does is in IslandPotlood.cpp.
#include "IslandPotloodShow.h"
#include "IslandPotloodVel.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

using namespace island;

using namespace penshow;

// ---------------------------------------------------------------- made once, behind the curtain
void UIslandPenShow::Ready(AIslandPilot* Owner)
{
    Pawn=Owner;
    static const TCHAR* Names[Skins]={TEXT("gloss"),TEXT("steel"),TEXT("wood"),TEXT("glow"),TEXT("fall"),TEXT("asphalt"),TEXT("glowpaint"),TEXT("concrete"),TEXT("tubeglass")};
    for(const TCHAR* Each:Names) {
        const FString Asset=FString::Printf(TEXT("/Game/Ship/MI_Ship_%s.MI_Ship_%s"),Each,Each);
        auto* Paint=LoadObject<UMaterialInterface>(nullptr,*Asset); Skin.Add(Paint);
        // The rainbow is matt and hardly glows by day: with the shine of paint the sun washed half of it white.
        if(Paint && Skin.Num()-1==Shine) { auto* Matt=UMaterialInstanceDynamic::Create(Paint,this); Matt->SetScalarParameterValue(TEXT("Rough"),4.f); Matt->SetScalarParameterValue(TEXT("Dayglow"),.12f); Skin.Last()=Matt; }
        if(!Skin.Last()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_PENCIL_MISSING %s"),Each);
    }
    static const TCHAR* Kit[ShapeCount]={TEXT("Head"),TEXT("CarA"),TEXT("CarB"),TEXT("Tail"),TEXT("MineHead"),TEXT("MineCar"),TEXT("MineTail"),TEXT("Duck"),TEXT("Flamingo"),TEXT("Cloud"),TEXT("Bee"),TEXT("Gum"),nullptr,TEXT("Chair"),TEXT("ChairB")};
    const auto Fetch=[](const TCHAR* Kind,const TCHAR* Name) { const FString Asset=FString::Printf(TEXT("/Game/%s/SM_%s%s.SM_%s%s"),Kind,Kind,Name,Kind,Name); auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset); if(!Mesh) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_PENCIL_MISSING %s"),*Asset); return Mesh; };
    for(const TCHAR* Each:Kit) Shapes.Add(Each?Fetch(TEXT("Pen"),Each):Fetch(TEXT("Park"),TEXT("Bar")));
    static const TCHAR* Rows[StandCount]={nullptr,nullptr,TEXT("Trunk"),TEXT("Column"),TEXT("Balloons"),TEXT("Lamp"),TEXT("Flag"),TEXT("Foot"),TEXT("Gold"),TEXT("Gate")};
    for(int k=0;k<StandCount;k++) {
        auto* One=NewObject<UInstancedStaticMeshComponent>(Pawn);
        One->SetupAttachment(Pawn->GetRootComponent()); One->SetMobility(EComponentMobility::Movable);
        One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(Rows[k]?Fetch(TEXT("Pen"),Rows[k]):Fetch(TEXT("Park"),k==Pillar?TEXT("Post"):TEXT("Foot")));
        One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false;
        One->SetCullDistances(120000,150000);
        One->RegisterComponent(); Stands.Add(One);
    }
    static const uint32 Tones[4][2]={{0xffc21a,0xffb000},{0xee3b34,0xc92a26},{0x2a86f0,0x1d66c4},{0x35b558,0x259046}};
    for(const auto& Each:Tones) { auto* One=Fresh(); One->SetCastShadow(true); Sharpen(One,Each[0],Each[1]); One->SetVisibility(false); Sticks.Add(One); }
    Comet=Fresh(); Comet->SetVisibility(false);
    // Where the cars drive.
    std::vector<pen::Strip> Strips;
    for(const Street& Each:Pawn->Atlas->Roads()) {
        pen::Strip S; S.half=Each.width*.5;
        for(const Waypoint& W:Each.line) { S.x.push_back(W.x); S.y.push_back(W.y); S.z.push_back(W.z); }
        if(Each.closed && !S.x.empty()) { S.x.push_back(S.x[0]); S.y.push_back(S.y[0]); S.z.push_back(S.z[0]); }
        Strips.push_back(S);
    }
    Pawn->Game.pencil.Roads(Strips);
}

// The pencil: six sides of paint, a wooden point with a glowing tip, and a pink rubber.
void UIslandPenShow::Sharpen(UProceduralMeshComponent* Mesh,uint32 Tone1,uint32 Dark)
{
    FSheet Body,Tip;
    struct FBand { double Z,R; uint32 C; }; const FBand Bands[]={{.0,.004,0},{.09,.028,0},{.09,.028,1},{.27,.10,1},{.27,.10,2},{1.36,.10,2},{1.36,.106,3},{1.50,.106,3},{1.50,.098,4},{1.64,.098,4},{1.69,.075,4},{1.71,.001,4}};
    const uint32 Tones[]={0x40f3e5,0xf0c88a,Tone1,0xd5dade,0xff7fa8};
    for(int b=0;b+1<int(UE_ARRAY_COUNT(Bands));b++) {
        const FBand &L=Bands[b],&U=Bands[b+1]; if(L.C!=U.C || U.Z-L.Z<1e-6) continue;
        FSheet& To=L.C==0?Tip:Body; const int Parts=L.C==2?6:18; const double Flat=(L.R-U.R)/FMath::Max(.001,U.Z-L.Z);
        for(int i=0;i<Parts;i++) {
            const double A=2.*PI*i/Parts,B=2.*PI*(i+1)/Parts,M=(A+B)*.5; const int k=To.P.Num();
            const auto Norm=[&](double Angle) { return V(FMath::Cos(L.C==2?M:Angle),FMath::Sin(L.C==2?M:Angle),Flat).GetSafeNormal(); };
            const FLinearColor Tone=Dye(L.C==2 && i%2?Dark:Tones[L.C],L.C==0?.5f:0.f);
            To.Add(V(L.R*FMath::Cos(A),L.R*FMath::Sin(A),L.Z),Norm(A),0,0,Tone); To.Add(V(L.R*FMath::Cos(B),L.R*FMath::Sin(B),L.Z),Norm(B),1,0,Tone);
            To.Add(V(U.R*FMath::Cos(A),U.R*FMath::Sin(A),U.Z),Norm(A),0,1,Tone); To.Add(V(U.R*FMath::Cos(B),U.R*FMath::Sin(B),U.Z),Norm(B),1,1,Tone);
            To.I.Append({k,k+2,k+3,k,k+3,k+1});
        }
    }
    Mesh->CreateMeshSection_LinearColor(0,Body.P,Body.I,Body.N,Body.UV,Body.C,TArray<FProcMeshTangent>(),false,false); Mesh->SetMaterial(0,Skin[Gloss]);
    Mesh->CreateMeshSection_LinearColor(1,Tip.P,Tip.I,Tip.N,Tip.UV,Tip.C,TArray<FProcMeshTangent>(),false,false); Mesh->SetMaterial(1,Skin[Glow]);
}

UProceduralMeshComponent* UIslandPenShow::Fresh()
{
    if(Spare.Num()) { auto* One=Spare.Pop().Get(); One->SetVisibility(true); return One; }
    auto* One=NewObject<UProceduralMeshComponent>(Pawn);
    One->SetupAttachment(Pawn->GetRootComponent()); One->SetMobility(EComponentMobility::Movable);
    One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false; One->SetVisibleInRayTracing(false);
    One->SetCustomPrimitiveDataFloat(7,1.f);                       // snow lies on it
    One->RegisterComponent();
    return One;
}
void UIslandPenShow::Free(UProceduralMeshComponent* Mesh)
{
    if(!Mesh) return;
    Mesh->SetVisibility(false); Mesh->ClearAllMeshSections(); Spare.Add(Mesh);
}

// ---------------------------------------------------------------- the line itself
// Through the hill: rough walls, a lamp every few metres, crystals that glow, and at either end a dark mouth with a ring of stones
// round it. The land itself has no hole there: from outside he sees the mouth, from inside nothing is in his way.
void UIslandPenShow::Bore(FSheet* S,const Line& L,int First,int Last) const
{
    const int n=int(L.nodes.size()); const pen::Spec& Kind=pen::Of(L.sort);
    const double R=Kind.half+1.5,Mid=(Kind.above-Kind.heart)*.5+.25; constexpr int Parts=16;
    const auto Along=[&](int k) -> const Node& { return L.nodes[size_t(L.closed?(k%n+n)%n:FMath::Clamp(k,0,n-1))]; };
    const auto Inside=[&](int k) { return (L.closed || (k>=0 && k<n)) && (Along(k).tag&pen::Tunnel); };
    const auto Chance=[](int A,int B) { uint32 H=uint32(A)*374761393u+uint32(B)*668265263u; H=(H^(H>>13))*1274126177u; return double((H^(H>>16))&0xffff)/65535.; };
    for(int k=First;k<=Last;k++) {
        // One metre further than the tunnel itself, at both ends.
        const bool Here=Inside(k-1)||Inside(k)||Inside(k+1),Next=k<Last && (Inside(k)||Inside(k+1)||Inside(k+2));
        if(!Here) continue;
        const Node& Q=Along(k); const FVector O=At(Q)+High(Q)*Mid,Rt=Side(Q),U=High(Q);
        if(Next) {
            const Node& W=Along(k+1); const FVector O2=At(W)+High(W)*Mid,Rt2=Side(W),U2=High(W);
            const auto Edge=[&](int Ring,int i,const FVector& Mid2,const FVector& Right,const FVector& Up2) { const double T=-PI+2.*PI*(i%Parts)/Parts,Far=R*(1.+(Chance((Ring%n+n)%n,i%Parts)-.45)*.24); return Mid2+Right*Far*FMath::Sin(T)-Up2*Far*FMath::Cos(T); };
            for(int i=0;i<Parts;i++) {
                const FVector A=Edge(k,i,O,Rt,U),B=Edge(k,i+1,O,Rt,U),C=Edge(k+1,i,O2,Rt2,U2),D=Edge(k+1,i+1,O2,Rt2,U2);
                const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal()*-1.; const FVector In1=((O+O2)*.5-(A+D)*.5).GetSafeNormal(),Face=(N|In1)<0.?-N:N;
                const double Shade=.62+.38*Chance(k,i+40); const FLinearColor Rock(float(.46*Shade),float(.40*Shade),float(.37*Shade),1.f);
                FSheet& T=S[Stone]; const int q=T.P.Num(); T.Add(A,Face,i*.4,k*.5,Rock); T.Add(B,Face,i*.4+.4,k*.5,Rock); T.Add(C,Face,i*.4,k*.5+.5,Rock); T.Add(D,Face,i*.4+.4,k*.5+.5,Rock); T.Quad(q,q+1,q+2,q+3);
                // A crystal here and there, at the sides.
                if(Chance(k,i+90)<.035 && i>2 && i<Parts-2) { static const uint32 Gems[]={0x7fe9ff,0xff8ae0,0xa8ff9a,0xffd36b,0xb79bff}; const FVector P=(A+D)*.5,Out=In1; const double Tall=.25+.5*Chance(k,i+200); Bar(S[Glow],P-Out*.1,P+Out*Tall,Way(Q),.07+.05*Chance(k,i+7),.07+.05*Chance(k,i+8),Dye(Gems[int(Chance(k,i+300)*4.99)])); }
            }
            if(k%7==0) Bar(S[Glow],O+U*(R*.86)-Way(Q)*.4,O+U*(R*.86)+Way(Q)*.4,U,.09,.05,Dye(0xffe2a0));
        }
        // The mouths.
        const bool Begins=!Inside(k) && Inside(k+1),Ends=!Inside(k) && Inside(k-1);
        if(!Begins && !Ends) continue;
        const FVector Out=Begins?-Way(Q):Way(Q),C0=O+Out*.35; const FVector R0=Begins?Rt:-Rt;
        FSheet& T=S[Stone]; const int q=T.P.Num(); T.Add(C0,Out,0,0,FLinearColor(.012f,.012f,.016f,1.f));
        for(int i=0;i<=20;i++) { const double A=2.*PI*i/20; T.Add(C0+R0*(R*1.02*FMath::Sin(A))+U*(R*1.02*FMath::Cos(A)),Out,0,0,FLinearColor(.02f,.02f,.026f,1.f)); }
        for(int i=0;i<20;i++) T.I.Append({q,q+1+i,q+2+i});
        for(int i=0;i<15;i++) {
            const double A=2.*PI*(i+.5)/15,Big=1.+.25*Chance(k,i); const FVector Dir=R0*FMath::Sin(A)+U*FMath::Cos(A),P=C0+Dir*(R+.32); const double Tone=.5+.22*Chance(k,i+60);
            Bar(S[Stone],P-Out*.75,P+Out*(.55+.3*Chance(k,i+20)),Dir,R*.215,.42*Big,FLinearColor(float(Tone),float(Tone*.93),float(Tone*.84),1.f));
        }
        for(double E:{-1.,1.}) Bar(S[Glow],C0+R0*E*(R+.35)+U*(R*.55)+Out*.9,C0+R0*E*(R+.35)+U*(R*.55+.55)+Out*.9,Out,.13,.13,Dye(0xffc46b));
    }
}

// Under water it runs through glass: hoops with little lights, a pane all round, and a thick ring where it dives in.
void UIslandPenShow::Pipe(FSheet* S,const Line& L,int First,int Last) const
{
    const int n=int(L.nodes.size()); const pen::Spec& Kind=pen::Of(L.sort); const FCoat& Coat=Coats[L.look%6];
    const double R=Kind.half+.95,Mid=(Kind.above-Kind.heart)*.5+.1; constexpr int Parts=20;
    const auto Wet=[&](int k) { if(L.closed) k=(k%n+n)%n; return k>=0 && k<n && (L.nodes[size_t(k)].tag&pen::Wet) && !(L.nodes[size_t(k)].tag&pen::Tunnel); };
    const auto Hoop=[&](int k,double Thick,double Long,int Skin1,const FLinearColor& Color) {
        const Node& Q=L.nodes[size_t(k%n)]; const FVector O=At(Q)+High(Q)*Mid,Rt=Side(Q),U=High(Q),F=Way(Q); FSheet& T=S[Skin1]; const int q=T.P.Num();
        for(int i=0;i<=Parts;i++) { const double A=2.*PI*i/Parts; const FVector D=Rt*FMath::Sin(A)+U*FMath::Cos(A); for(double E:{-1.,1.}) T.Add(O+D*(R+Thick)+F*E*Long,D,0,0,Color); for(double E:{-1.,1.}) T.Add(O+D*(R-Thick)+F*E*Long,-D,0,0,Color); for(double Z1:{-1.,1.}) for(double E:{-1.,1.}) T.Add(O+D*(R+Thick*Z1)+F*E*Long,F*E,0,0,Color); }
        for(int i=0;i<Parts;i++) {
            const int A=q+8*i,B=A+8;
            T.Quad(A,B,A+1,B+1); T.Quad(B+2,A+2,B+3,A+3);                              // outside, inside
            T.Quad(A+4,B+4,A+6,B+6); T.Quad(B+5,A+5,B+7,A+7);                          // the two sides
        }
    };
    for(int A=First;A<Last;) {
        while(A<Last && !(Wet(A) && Wet(A+1))) A++;
        int B=A; while(B<Last && Wet(B) && Wet(B+1)) B++;
        if(B<=A) break;
        Pull(S[Glass],L,A,B,Tube(0.,Mid,R,Parts,Dye(0xbfeaff)),.25);
        for(double T:{-2.2,-1.1,1.1,2.2}) Pull(S[Gloss],L,A,B,Tube(R*FMath::Sin(T),Mid+R*FMath::Cos(T),.045,5,Dye(0xffffff)));
        for(int k=A;k<=B;k++) {
            const bool bEnd=!Wet(k-1) || !Wet(k+1);
            if(bEnd) Hoop(k,.24,.34,Gloss,Dye(Coat.Edge==0xffffff?0xffc21a:Coat.Edge)); else if(k%4==0 && k<B) Hoop(k,.075,.09,Gloss,Dye(0xffffff));
            if(k%4==2 && k<B) { const Node& Q=L.nodes[size_t(k%n)]; for(double T:{-.75,.75}) { const FVector P=At(Q)+High(Q)*(Mid+R*.95*FMath::Cos(T))+Side(Q)*(R*.95*FMath::Sin(T)); Bar(S[Glow],P-Way(Q)*.35,P+Way(Q)*.35,High(Q),.05,.05,Dye(k%8==2?0x7fe9ff:0xffe9b0)); } }
        }
        A=B+1;
    }
}

void UIslandPenShow::Slab(UProceduralMeshComponent* Mesh,const Line& L,int First,int Last,bool bFar)
{
    FSheet S[Skins];
    const FCoat& C=Coats[L.look%6];
    const int n=int(L.nodes.size());
    // Where it leaps there is nothing: split in the pieces that are there.
    for(int A=First;A<Last;) {
        while(A<Last && (L.nodes[size_t(A%n)].tag&pen::Air)) A++;
        int B=A; while(B<Last && !(L.nodes[size_t((B+1)%n)].tag&pen::Air)) B++;
        if(B<=A) { A=B+1; continue; }
        const auto Along=[&](int k) -> const Node& { return L.nodes[size_t(k%n)]; };
        switch(L.sort) {
        case pen::Sort::Coaster: case pen::Sort::Mine: {
            const bool bMine=L.sort==pen::Sort::Mine; const double Down=pen::Of(L.sort).heart; const int Fine=bFar?5:8;
            for(double E:{-1.,1.}) Pull(S[bMine?Steel:Gloss],L,A,B,Tube(E*(bMine?.46:.56),-Down,bMine?.05:.072,Fine,Dye(bMine?0xa8b0b6:C.Rail)));
            if(!bMine) Pull(S[Gloss],L,A,B,Tube(0.,-Down-.62,.235,bFar?6:12,Dye(C.Tube)));
            for(int k=A;k<B;k+=bFar?3:1) {                                     // far away nobody counts the sleepers
                const Node& Q=Along(k); const FVector O=At(Q)-High(Q)*Down,R=Side(Q),U=High(Q);
                if(bMine) { Bar(S[Wood],O-R*.78-U*.12,O+R*.78-U*.12,U,.11,.07,Dye(k%3?0xa9835c:0x94704b)); }
                else {
                    for(double E:{-1.,1.}) Bar(S[Gloss],O-U*.5+R*E*.1,O+R*E*.53-U*.04,Way(Q),.045,.045,Dye(C.Rail));
                    if(k%11==5 && !bFar) Disc(S[Gloss],O-U*.62,Way(Q),R,U,.33,.05,Dye(C.Rail==C.Tube?0xf0a90a:C.Rail));
                    if(k%2==0) for(double E:{-1.,1.}) { const FVector P=O-U*.62+R*E*.25; Bar(S[Glow],P-Way(Q)*.045,P+Way(Q)*.045,U,.045,.045,Dye(k%4?0xffe9b0:0x7fe9ff)); }
                }
            }
            if(bMine) for(double E:{-1.,1.}) for(int k=A;k<B;k+=2) { const Node &Q=Along(k),&W=Along(FMath::Min(k+2,B)); Bar(S[Wood],At(Q)-High(Q)*(Down+.32)+Side(Q)*E*.5,At(W)-High(W)*(Down+.32)+Side(W)*E*.5,High(Q),.09,.13,Dye(0x8a6844)); }
            break; }
        case pen::Sort::Slide: {
            // A half pipe: warm inside, a white edge, and the water in the middle of it.
            TArray<FRim> In1,Out1; constexpr int Parts=12; const double R=.98,Lift1=-pen::Of(L.sort).heart+R-.06;
            for(int i=0;i<=Parts;i++) { const double T=-1.62+3.24*i/Parts,Sn=FMath::Sin(T),Cs=FMath::Cos(T); const bool bBand=FMath::Abs(T)<.45; In1.Add({R*Sn,Lift1-R*Cs,-Sn,Cs,Dye(bBand?C.Edge==0xffffff?0xffd02e:0xffffff:C.Rail)}); }
            for(int i=Parts;i>=0;i--) { const double T=-1.62+3.24*i/Parts,Sn=FMath::Sin(T),Cs=FMath::Cos(T); Out1.Add({(R+.07)*Sn,Lift1-(R+.07)*Cs,Sn,-Cs,Dye(C.Edge==0xffffff?C.Tube:C.Edge)}); }
            Pull(S[Gloss],L,A,B,In1); Pull(S[Gloss],L,A,B,Out1);
            for(double E:{-1.,1.}) Pull(S[Gloss],L,A,B,Tube(E*(R+.035)*FMath::Sin(1.62),Lift1-(R+.035)*FMath::Cos(1.62),.085,8,Dye(0xffffff)));
            const FRim Water[]={{-.56,Lift1-.74,-.3,1.,Dye(0xd8f4ff)},{-.3,Lift1-.86,-.1,1.,Dye(0xd8f4ff)},{0.,Lift1-.90,0.,1.,Dye(0xd8f4ff)},{.3,Lift1-.86,.1,1.,Dye(0xd8f4ff)},{.56,Lift1-.74,.3,1.,Dye(0xd8f4ff)}};
            Pull(S[Fall],L,A,B,Water,.45,true);
            break; }
        case pen::Sort::River: {
            // A bed that is sandy at its edges and deep blue in the middle, the water over it, and banks: grass on top, stone where it hangs in the air.
            const double Top=-pen::Of(L.sort).heart,Low=-pen::Bed(L.sort); const FLinearColor Shoal=Dye(0xe9d9a0),Mid=Dye(0x35b4dc),Deep=Dye(0x1477c4),Green=Dye(0x93dd52),Moss=Dye(0x76c545);
            const auto Chance=[&](int k,int j) { uint32 H=uint32(k%n+L.look*977)*374761393u+uint32(j)*668265263u; H=(H^(H>>13))*1274126177u; return double((H^(H>>16))&0xffff)/65535.; };
            const FRim Bottom[]={{-3.35,Top+.05,.6,.8,Shoal},{-2.7,Low+.10,.5,.86,Mid},{-1.5,Low,.1,1.,Deep},{0.,Low-.02,0.,1.,Deep},{1.5,Low,-.1,1.,Deep},{2.7,Low+.10,-.5,.86,Mid},{3.35,Top+.05,-.6,.8,Shoal}};
            Pull(S[Gloss],L,A,B,Bottom);
            const FLinearColor Flow=Dye(0xbfefff),Froth=Dye(0xffffff);
            const FRim Water[]={{-3.3,Top+.02,0.,1.,Froth},{-2.6,Top,0.,1.,Flow},{-.9,Top+.03,0.,1.,Flow},{.9,Top+.03,0.,1.,Flow},{2.6,Top,0.,1.,Flow},{3.3,Top+.02,0.,1.,Froth}};
            Pull(S[Fall],L,A,B,Water,.30,true);
            for(double E:{-1.,1.}) {
                TArray<FRim> Bank; const FRim Edge[]={{3.05,Top-.10,-.7,.7,Green},{3.4,Top+.16,-.4,.9,Green},{3.75,Top+.22,.1,1.,Green},{4.1,Top+.10,.6,.8,Moss},{4.25,Top-.25,1.,.2,Moss}};
                if(E>0.) for(const FRim& Each:Edge) Bank.Add(Each); else for(int i=int(UE_ARRAY_COUNT(Edge))-1;i>=0;i--) { FRim Each=Edge[i]; Each.Off=-Each.Off; Each.Nx=-Each.Nx; Bank.Add(Each); }
                Pull(S[Stone],L,A,B,Bank);
            }
            // From below it is a ribbon of rock, torn out of the land with everything that grows on it: rough, warm, no two metres the same.
            constexpr int Ribs=8; static const double Across[Ribs+1]={4.22,3.95,3.0,1.6,0.,-1.6,-3.0,-3.95,-4.22}; const double Deep1[Ribs+1]={Top-.12,Low-.05,Low-.62,Low-1.05,Low-1.3,Low-1.05,Low-.62,Low-.05,Top-.12};
            const auto Rock=[&](int k,int i) { const Node& Q=Along(k); const bool bRim=i==0 || i==Ribs; return At(Q)+Side(Q)*Across[i]*(bRim?1.:1.+(Chance(k,i+420)-.5)*.18)+High(Q)*(Deep1[i]-(bRim?0.:(Chance(k,i+400)-.30)*(i==1 || i==Ribs-1?.45:1.25))); };
            for(int k=A;k<B;k+=2) for(int i=0;i<Ribs;i++) {
                const int k2=FMath::Min(k+2,B); const FVector P[4]={Rock(k,i),Rock(k,i+1),Rock(k2,i),Rock(k2,i+1)}; const Node& Q=Along(k); const FVector Out1=(P[0]+P[3])*.5-At(Q)-High(Q)*(Low+.3);
                FVector Face=FVector::CrossProduct(P[1]-P[0],P[2]-P[0]).GetSafeNormal(); if((Face|Out1)<0.) Face=-Face;
                const double Tone=.80+.34*Chance(k,i+440); const FLinearColor Color(float(.70*Tone),float(.58*Tone),float(.45*Tone),1.f); FSheet& T=S[Stone]; const int q=T.P.Num();
                for(int m=0;m<4;m++) T.Add(P[m],Face,(m&1)*.8,(m>>1)*.8,Color); T.Quad(q,q+1,q+2,q+3);
            }
            // Its grass hangs over the edge.
            const auto Blade=[&](const FVector& Foot1,const FVector& Head1,const FVector& Wide1,const FVector& Lit1,const FLinearColor& Color) { FSheet& T=S[Stone]; const int q=T.P.Num(); T.Add(Foot1-Wide1,Lit1,0.,0.,Color); T.Add(Foot1+Wide1,Lit1,.1,0.,Color); T.Add(Head1,Lit1,.05,.3,Color); T.I.Append({q,q+1,q+2,q,q+2,q+1}); };
            if(!bFar) for(int k=A;k<B;k++) for(int i=0;i<4;i++) { const Node& Q=Along(k); const double E=i%2?1.:-1.,Long1=.35+.95*FMath::Square(Chance(k,i+460)); const FVector P=At(Q)+Side(Q)*E*4.24+High(Q)*(Top-.12)+Way(Q)*Chance(k,i+470); Blade(P,P-High(Q)*Long1+Side(Q)*E*.10,Way(Q)*(.16+.14*Chance(k,i+480)),(Side(Q)*E+High(Q)*.9).GetSafeNormal(),i<2?Moss:Green); }
            // Boulders, reeds and flowers along the banks, never the same twice.
            if(!bFar) for(int k=A;k<B;k++) for(int j=0;j<2;j++) {
                const Node& Q=Along(k); const double E=j?1.:-1.,Luck=Chance(k,j); const FVector P=At(Q)+Side(Q)*E*(3.45+.35*Chance(k,j+7))+High(Q)*(Top+.16)+Way(Q)*Chance(k,j+11);
                if(Luck<.22) { const double Big=.16+.26*Chance(k,j+3); const FVector T1=(Way(Q)*(Chance(k,j+5)-.5)+Side(Q)*(Chance(k,j+6)-.5)).GetSafeNormal(); const double Tone=.52+.2*Chance(k,j+9); Bar(S[Stone],P-T1*Big*1.1,P+T1*Big*1.1,High(Q)+Side(Q)*.3,Big,Big*.62,FLinearColor(float(Tone),float(Tone*.97),float(Tone*.92),1.f)); }
                else if(Luck<.40) for(int i=0;i<9;i++) { const FVector F1=P+Side(Q)*(Chance(k,j+20+i)-.5)*.5+Way(Q)*(Chance(k,j+30+i)-.5)*.7; const double Turn1=Chance(k,j+50+i)*3.; Blade(F1,F1+High(Q)*(.28+.42*Chance(k,j+40+i))+Side(Q)*(.22*(Chance(k,j+90+i)-.5))+Way(Q)*(.22*(Chance(k,j+100+i)-.5)),(Way(Q)*FMath::Cos(Turn1)+Side(Q)*FMath::Sin(Turn1))*.045,High(Q),Dye(i%2?0x86d048:0xa9e25e)); }
                else if(Luck<.5) { static const uint32 Petals[]={0xffe14a,0xff7fb0,0xffffff,0xff5a4a,0xb08aff}; for(int i=0;i<3;i++) { const FVector F1=P+Side(Q)*(Chance(k,j+60+i)-.5)*.5+Way(Q)*(Chance(k,j+70+i)-.5)*.8; Bar(S[Wood],F1,F1+High(Q)*.26,Way(Q),.012,.012,Dye(0x5aa03a)); Bar(S[Gloss],F1+High(Q)*.25,F1+High(Q)*.31,Way(Q),.085,.085,Dye(Petals[int(Chance(k,j+80+i)*4.99)])); } }
            }
            break; }
        case pen::Sort::Road: {
            const FLinearColor Dark=Dye(0xffffff),Grey=Dye(0xc9cdd0);
            const FRim Top[]={{-3.3,0.,0.,1.,Dark},{3.3,0.,0.,1.,Dark}};
            const FRim Hull[]={{3.7,.18,1.,0.,Grey},{3.7,-.42,.8,-.6,Grey},{2.2,-.8,0.,-1.,Grey},{-2.2,-.8,0.,-1.,Grey},{-3.7,-.42,-.8,-.6,Grey},{-3.7,.18,-1.,0.,Grey}};
            Pull(S[Asphalt],L,A,B,Top,.25,true); Pull(S[Gloss],L,A,B,Hull);
            for(double E:{-1.,1.}) { Pull(S[Gloss],L,A,B,Tube(E*3.66,.95,.055,6,Dye(C.Edge==0xffffff?0xe5322d:C.Edge))); Pull(S[Gloss],L,A,B,Tube(E*3.64,.55,.035,5,Dye(0xffffff))); }
            for(int k=A;k<B;k++) {
                const Node &Q=Along(k),&W=Along(k+1);
                for(double E:{-1.,1.}) Bar(S[Gloss],At(Q)+Side(Q)*E*3.5+High(Q)*.1,At(W)+Side(W)*E*3.5+High(W)*.1,High(Q),.2,.1,Dye((k/2)%2?0xffffff:C.Edge==0xffffff?0xe5322d:C.Edge));
                if(k%2==0) for(double E:{-1.,1.}) Bar(S[Gloss],At(Q)+Side(Q)*E*3.62+High(Q)*.1,At(Q)+Side(Q)*E*3.66+High(Q)*.92,Way(Q),.04,.04,Dye(0xffffff));
                if(k%6<3) { FSheet& T=S[Shine]; const int q=T.P.Num(); T.Add(At(Q)-Side(Q)*.08+High(Q)*.012,High(Q),0,0,Dye(0xffffff)); T.Add(At(Q)+Side(Q)*.08+High(Q)*.012,High(Q),1,0,Dye(0xffffff)); T.Add(At(W)-Side(W)*.08+High(W)*.012,High(W),0,1,Dye(0xffffff)); T.Add(At(W)+Side(W)*.08+High(W)*.012,High(W),1,1,Dye(0xffffff)); T.Quad(q,q+1,q+2,q+3); }
            }
            break; }
        case pen::Sort::Rainbow: {
            static const uint32 Bow[7]={0xff3b3b,0xff8a1c,0xffdf2e,0x3fd45a,0x2fa8ff,0x4b5be8,0xa44be8};
            for(int i=0;i<7;i++) {
                const double X0=-3.15+i*.9,X1=X0+.9; const FLinearColor Tone=Dye(Bow[i],.55f);
                const FRim Top[]={{X0,.06*FMath::Sin(PI*i/7.),0.,1.,Tone},{X1,.06*FMath::Sin(PI*(i+1)/7.),0.,1.,Tone}}; const FRim Low[]={{X1,-.3,0.,-1.,Tone},{X0,-.3,0.,-1.,Tone}};
                Pull(S[Shine],L,A,B,Top); Pull(S[Shine],L,A,B,Low);
            }
            for(double E:{-1.,1.}) Pull(S[Shine],L,A,B,Tube(E*3.22,.10,.30,12,Dye(E<0.?0xff3b3b:0xa44be8,.55f)));
            break; }
        case pen::Sort::Zip: Pull(S[Steel],L,A,B,Tube(0.,CableUp,.045,6,Dye(0x5a646c))); if(Twin(L)) Pull(S[Steel],L,A,B,Tube(BackAside,CableUp,.045,6,Dye(0x5a646c))); break;
        default:
            Pull(S[Steel],L,A,B,Tube(0.,0.,.02,5,Dye(0x3a4048)));
            for(int k=A;k<B;k+=2) { static const uint32 Party[]={0xffe28a,0xff6f6f,0x7fe9ff,0x9dff8a,0xffa9e8}; const Node& Q=Along(k); Bar(S[Glow],At(Q)-FVector(0.,0.,.30),At(Q)-FVector(0.,0.,.06),V(1.,0.,0.),.09,.09,Dye(Party[(k/2)%5])); }
            break;
        }
        A=B+1;
    }
    if(L.sort!=pen::Sort::Lamps && L.sort!=pen::Sort::Zip) { Bore(S,L,First,Last); Pipe(S,L,First,Last); }
    Mesh->ClearAllMeshSections();
    int Count=0;
    for(int i=0;i<Skins;i++) if(S[i].P.Num()) {
        Mesh->CreateMeshSection_LinearColor(Count,S[i].P,S[i].I,S[i].N,S[i].UV,S[i].C,TArray<FProcMeshTangent>(),false,false);
        Mesh->SetMaterial(Count++,Skin[i]);
    }
}

void UIslandPenShow::Weave(FStrand& Strand,const Line& L)
{
    const int n=int(L.nodes.size()),Whole=L.sort==pen::Sort::Hill?0:L.closed?n:n-1,Firm=L.open?int(L.firm):Whole;       // a hill is not a line: it is the land itself
    const int Need=FMath::Max(0,(Whole+SlabLong-1)/SlabLong);
    while(Strand.Slabs.Num()>Need) { Free(Strand.Slabs.Last().Mesh); Strand.Slabs.Pop(); }
    Strand.bSeen=L.open;
    for(int i=0;i<Need;i++) {
        if(!Strand.Slabs.IsValidIndex(i)) { FSlab One; One.Mesh=Fresh(); Strand.Slabs.Add(One); }
        FSlab& Each=Strand.Slabs[i]; const int A=i*SlabLong,B=FMath::Min(Whole,A+SlabLong);
        if(!L.open || Each.bFirm) continue;                             // finished: once more, all of it, but not in one picture (Knit)
        Slab(Each.Mesh,L,A,B,false); Each.From=A; Each.To=B; Each.Stamp=-2; Each.bFar=false; Each.bFirm=B<=Firm && B==A+SlabLong;
    }
    Strand.Stamp=L.stamp;
}

void UIslandPenShow::Knit()
{
    const FVector Eye=Pawn->Camera->GetComponentLocation()*.01;
    const double Began=FPlatformTime::Seconds();
    for(int Turn1=0;Turn1<24;Turn1++) {
        FSlab* Best=nullptr; const Line* Of1=nullptr; double Least=1.e12; int Place1=0; bool bBest=false;
        for(FStrand& Each:Strands) {
            const Line* L=Pawn->Game.pencil.Find(Each.Id); if(!L || L->open || L->nodes.size()<2 || L->sort==pen::Sort::Hill) continue;
            const int n=int(L->nodes.size()),Whole=L->closed?n:n-1;
            for(int i=0;i<Each.Slabs.Num();i++) {
                FSlab& One=Each.Slabs[i]; const Node& Q=L->nodes[size_t(FMath::Min(i*SlabLong+SlabLong/2,Whole-1))];
                const double Off=FVector::Dist(At(Q),Eye); const bool bFar=Off>(One.bFar?330.:380.),bOld=One.Stamp!=L->stamp;
                if(!bOld && One.bFar==bFar) continue;
                const double Rank=(bOld?0.:1.e6)+(L->wave && L->born<14.?i*4.:Off); if(Rank<Least) { Least=Rank; Best=&One; Of1=L; Place1=i; bBest=bFar; }
            }
        }
        if(!Best) return;
        const int n=int(Of1->nodes.size()),Whole=Of1->closed?n:n-1; Best->From=Place1*SlabLong; Best->To=FMath::Min(Whole,Best->From+SlabLong);
        Slab(Best->Mesh,*Of1,Best->From,Best->To,bBest); Best->Stamp=Of1->stamp; Best->bFar=bBest; Best->bFirm=Best->To==Best->From+SlabLong;
        if(FPlatformTime::Seconds()-Began>.0016) return;
    }
}

void UIslandPenShow::Stakes()
{
    TArray<FTransform> All[StandCount];
    TMap<uint32,double> Was=MoveTemp(Births); Births.Reset(); Young.Reset();
    const auto& P=Pawn->Game.pencil;
    // Late: how long from now it comes up. Less than nothing: it was there already.
    const auto Put=[&](int Kind,const FTransform& T,double Late) {
        const FVector Q=T.GetLocation(); const uint32 Key=HashCombine(uint32(Kind),GetTypeHash(FIntVector(FMath::RoundToInt32(Q.X*.2),FMath::RoundToInt32(Q.Y*.2),FMath::RoundToInt32(Q.Z*.2))));
        const double* Old=Was.Find(Key); const double Born=Old?*Old:Late<0.?-9.:Clock+Late; Births.Add(Key,Born);
        if(Clock-Born<.9) Young.Add({Kind,All[Kind].Num(),T,Born});
        All[Kind].Add(T);
    };
    const auto Beam1=[&](int Kind,const FVector& A,const FVector& B,double R,double Late) { const double Long=(B-A).Size(); if(Long>.15) Put(Kind,FTransform(FRotationMatrix::MakeFromZ((B-A)/Long).ToQuat(),A*100.,FVector(R,R,Long)),Late); };
    const auto Stand=[&](int Kind,const FVector& Spot,const FVector& Ahead,double Size,double Late) { Put(Kind,FTransform(FRotationMatrix::MakeFromZX(FVector::UpVector,Ahead).ToQuat(),Spot*100.,FVector(Size)),Late); };
    for(const Line& L:P.lines) {
        const pen::Spec& S=pen::Of(L.sort); const int n=int(L.nodes.size()); if(n<4) continue;
        const bool bNew=L.open || L.born<2.5;
        // A surprise comes out of nothing metre by metre, and its pillars with it.
        const auto When1=[&](double Part) { return !bNew?-1.:L.wave?FMath::Max(0.,Part*n/130.-L.born):0.; };
        int Which=0; const int Count=int(L.posts.size());
        for(const pen::Post& Q:L.posts) {
            const double Late=When1(double(Which++)/FMath::Max(1,Count)); const FVector A=V(Q.ax,Q.ay,Q.az),B=V(Q.bx,Q.by,Q.bz);
            if(Q.kind) {
                if(L.sort==pen::Sort::Zip) { Stand(Bunch,A,V(1.,0.,0.),1.5,Late); continue; }
                // Balloons on either side, where the train does not touch them.
                double Best=1.e9; FVector R=V(0.,1.,0.); P.Around(Q.ax,Q.ay,2.5,[&](const Line& O,size_t i) { if(O.id!=L.id) return; const double E=FVector::DistSquared(At(O.nodes[i]),A); if(E<Best) { Best=E; R=Level(O.nodes[i]); } });
                for(double E:{-1.,1.}) { const FVector Hook=B+R*E*(S.half+.75)+V(0.,0.,1.3); Beam1(Pillar,B,Hook,.02,Late); Stand(Bunch,Hook,R*E,1.15,Late); }
                continue;
            }
            const bool bStone=L.sort==pen::Sort::Road || L.sort==pen::Sort::River; const int Kind=L.sort==pen::Sort::Mine?Trunk:bStone?Column:Pillar;
            const double Wide=bStone?1.7:1.;
            Beam1(Kind,A-V(0.,0.,.3),B,Q.r*Wide,Late);
            if(Kind==Pillar) Put(Sole,FTransform(FQuat::Identity,A*100.,FVector(FMath::Clamp(Q.r/.3,.6,1.3))),Late);
            // Under a mine line the trunks stand in pairs, legs apart, as in the old days.
            if(Kind==Trunk && (B-A).Size()>2.) { double Best=1.e9; FVector R=V(0.,1.,0.); P.Around(Q.bx,Q.by,3.,[&](const Line& O,size_t i) { if(O.id!=L.id) return; const double E=FVector::DistSquared(At(O.nodes[i]),B); if(E<Best) { Best=E; R=Level(O.nodes[i]); } });
                for(double E:{-1.,1.}) { FVector Toe=A+R*E*FMath::Min(1.7,(B-A).Size()*.16+.5); Toe.Z=FMath::Min(A.Z,Surface(Toe.X,Toe.Y))-.3; Beam1(Trunk,Toe,B+R*E*.45,Q.r*.8,Late); } }
        }
        if(L.open) continue;
        const int Stop=L.Station();
        if(L.sort==pen::Sort::Zip) {
            // A yoke on every mast that carries both cables, a large wheel lying flat at either end, and two flags where one gets in.
            const bool bTwin=Twin(L); const double To=bTwin?BackAside:0.;
            for(const pen::Post& Q:L.posts) if(!Q.kind) {
                const Node* Best1=&L.nodes[0]; double Least=1.e9; for(const Node& M:L.nodes) { const double E=FMath::Square(M.x-Q.bx)+FMath::Square(M.y-Q.by); if(E<Least) { Least=E; Best1=&M; } }
                const FVector R=Level(*Best1),O=At(*Best1)+V(0.,0.,CableUp+.12); Beam1(Pillar,O-R*.35,O+R*FMath::Max(To+.35,WheelRound),.085,When1(.5));
                for(double E:{0.,To}) { Beam1(Pillar,O+R*E-Way(*Best1)*.55-V(0.,0.,.05),O+R*E+Way(*Best1)*.55-V(0.,0.,.05),.05,When1(.5)); if(!bTwin) break; }
            }
            for(int End=0;End<2;End++) {
                const Node& Q=L.nodes[size_t(End?n-1:0)]; const FVector R=Level(Q),C=At(Q)+R*(bTwin?WheelRound:0.)+V(0.,0.,CableUp); const double Round=bTwin?WheelRound:.45;
                Beam1(Pillar,C-V(0.,0.,.09),C+V(0.,0.,.09),Round,When1(End)); Beam1(Pillar,C-V(0.,0.,.16),C+V(0.,0.,.42),.24,When1(End));
                if(!End) for(double E:{-1.3,To+1.3}) { FVector Spot=At(Q)+R*E; Spot.Z=FMath::Max(0.,Surface(Spot.X,Spot.Y)); double High1=0.; if(!P.Table().world.Road(Spot.X,Spot.Y,.6,High1)) Stand(Flag,Spot,V(Q.fx,Q.fy,0.).GetSafeNormal(),1.,.3); }
            }
            continue;
        }
        if(L.nodes[0].tag&(pen::PlanksLeft|pen::PlanksRight)) {
            const Node &A=L.nodes[0],&B=L.nodes[size_t(Stop+2)]; const double Down=pen::BerthDown(L.sort);
            Stand(Gate,At(B)-V(0.,0.,Down),V(B.fx,B.fy,0.).GetSafeNormal(),1.,When1(0.)+.15);
            for(double E:{-1.,1.}) if(A.tag&(E>0.?pen::PlanksRight:pen::PlanksLeft)) for(const Node* Q:{&A,&B}) {
                const FVector Spot=At(*Q)-V(0.,0.,Down)+Level(*Q)*E*(pen::BerthOut-.06); Stand(Flag,Spot,V(A.fx,A.fy,0.).GetSafeNormal(),1.,When1(0.)+.3);
                if(Spot.Z-Surface(Spot.X,Spot.Y)>6.) Stand(Bunch,Spot+V(0.,0.,1.),Level(*Q)*E,1.,When1(0.)+.4);            // high up it hangs on balloons
            }
        }
        if(L.sort==pen::Sort::Road) for(int k=8,j=0;k+6<n;k+=24,j++) { const Node& Q=L.nodes[size_t(k)]; if(Q.tag&(pen::Tunnel|pen::Wet|pen::Air)) continue; const double E=j%2?1.:-1.; Stand(Lamp,At(Q)+Side(Q)*E*3.6+High(Q)*.1,Way(Q)*(E>0.?-1.:1.),1.,When1(double(k)/n)); }
        // A river comes out of a cloud: his own little one, that hangs there and never runs dry.
        if(L.sort==pen::Sort::River && !L.closed) {
            const Node& Q=L.nodes[0]; const FVector Back=V(-Q.fx,-Q.fy,0.).GetSafeNormal(),R=Level(Q),O=At(Q)-V(0.,0.,pen::Of(L.sort).heart+.9);
            const double Put1[][4]={{.4,0.,.1,1.9},{-.6,3.7,-.1,1.45},{-.6,-3.7,-.1,1.45},{1.7,1.9,.5,1.35},{1.7,-1.9,.5,1.35}};
            for(const auto& Each:Put1) { FVector Spot=O+Back*Each[0]+R*Each[1]+V(0.,0.,Each[2]); Spot.Z=FMath::Max(Spot.Z,FMath::Max(0.,Surface(Spot.X,Spot.Y))-.2); Stand(Puff,Spot,Each[1]<0.?-Back:Back,Each[3],When1(0.)); }
        }
        if(L.sort==pen::Sort::Rainbow && !L.closed) for(int End=0;End<2;End++) {
            const Node& Q=L.nodes[size_t(End?n-1:0)]; if(Q.z-FMath::Max(0.,Surface(Q.x,Q.y))>5.) continue;
            const FVector Out=V(Q.fx,Q.fy,0.).GetSafeNormal()*(End?1.:-1.);
            for(double E:{-1.,1.}) { FVector Spot=At(Q)+Level(Q)*E*4.5; Spot.Z=FMath::Max(0.,Surface(Spot.X,Spot.Y)); Stand(Puff,Spot,Out*E,1.25,When1(End)); }
            double High1=0.; FVector Pot=At(Q)+Out*1.5+Level(Q)*6.3; Pot.Z=FMath::Max(.1,Surface(Pot.X,Pot.Y)); if(End && !P.Table().world.Road(Pot.X,Pot.Y,1.2,High1)) Stand(Gold,Pot,Out,1.3,When1(1.)+.3);
        }
    }
    for(int k=0;k<StandCount;k++) { Stands[k]->ClearInstances(); if(All[k].Num()) Stands[k]->AddInstances(All[k],false); }
    Cloths=All[Flag];
    // What burns there after sunset burns like every other lantern of the island (UpdateLights): the nearest of them really give light.
    TArray<AIslandPilot::FLantern> Lit; const FLinearColor Warm(1.f,.84f,.52f);
    for(const FTransform& T:All[Lamp]) Lit.Add({T.TransformPosition(FVector(0.,196.,478.))*.01,Warm,430.f,.34f});
    for(const FTransform& T:All[Gate]) Lit.Add({T.TransformPosition(FVector(0.,0.,455.))*.01,Warm,520.f,.30f});
    for(const Line& L:P.lines) {
        const int n=int(L.nodes.size()); if(L.open || n<9) continue;
        if(L.sort==pen::Sort::Lamps) for(int k=2;k<n;k+=4) { static const FLinearColor Party[]={{1.f,.80f,.42f,1.f},{1.f,.35f,.30f,1.f},{.35f,.85f,1.f,1.f},{.45f,1.f,.40f,1.f},{1.f,.45f,.85f,1.f}}; const Node& Q=L.nodes[size_t(k)]; Lit.Add({V(Q.x,Q.y,Q.z-.2),Party[(k/4)%5],k%8==2?240.f:0.f,.16f}); }
        else if(L.nodes[0].tag&(pen::PlanksLeft|pen::PlanksRight)) { const Node& Q=L.nodes[2]; Lit.Add({At(Q)+V(0.,0.,3.4),Warm,260.f,0.f}); }
    }
    if(Lit.Num()>500) Lit.SetNum(500);
    auto& Street1=Pawn->Lanterns;
    for(int i=0;i<Lit.Num();i++) { if(!Bulbs.IsValidIndex(i)) Bulbs.Add(Street1.Add(Lit[i])); Street1[Bulbs[i]]=Lit[i]; }
    for(int i=Lit.Num();i<Bulbs.Num();i++) Street1[Bulbs[i]]={V(0.,0.,-99999.),FLinearColor::Black,0.f,0.f};
    Grow();
    // And the planks, once for every line that changed.
    for(FStrand& Each:Strands) if(const Line* L=P.Find(Each.Id)) { const int Mark=L->open || L->nodes.empty()?0:L->stamp*4+int((L->nodes[0].tag/pen::PlanksLeft)&3)+1; if(Mark!=Each.DockStamp) { Each.DockStamp=Mark; Quay(Each,*L); } }
}

void UIslandPenShow::Grow()
{
    const double Last1=Heard; Heard=Clock; if(!Young.Num()) return;
    int Toks=0; const FVector Eye=Pawn->Camera->GetComponentLocation()*.01;
    for(int i=Young.Num()-1;i>=0;i--) {
        const FYoung& Y=Young[i]; if(Y.Born>Last1 && Y.Born<=Clock && Toks<2) { Toks++; Pawn->Sounds.Play(ESound::lijn_paal,.42*FMath::Square(FMath::Clamp(1.1-FVector::Dist(Y.Last.GetLocation()*.01,Eye)/160.,0.,1.)),0.,Pawn->Effects.Random.FRandRange(.9f,1.15f)); } const double T=(Clock-Y.Born)/.8,Size=FMath::Max(.001,Bounce(T)); FTransform Now=Y.Last; const FVector Full=Now.GetScale3D();
        Now.SetScale3D(Y.Kind<=Column && Y.Kind!=Sole?FVector(Full.X*FMath::Min(1.,Size*2.),Full.Y*FMath::Min(1.,Size*2.),Full.Z*Size):Full*Size);
        Stands[Y.Kind]->UpdateInstanceTransform(Y.Index,Now,false,false,true);
        if(T>=1.) Young.RemoveAtSwap(i);
    }
}

void UIslandPenShow::Bow(double Dt)
{
    // Whatever stands about in rows is known to the veil (IslandVeil.cpp), in squares of sixteen metres.
    auto& V=Pawn->Shroud; if(!V.bReady) return;
    const FTransform Off(FQuat::Identity,FVector(0.,0.,-91000.),FVector(.001));
    const auto Let=[&](FStrand& Each) { for(int32 Id:Each.Aside) if(FDuck* D=Ducks.Find(Id)) D->Holds--; Each.Aside.Reset(); Each.AsideStamp=-1; Each.AsideNext=0; };
    int Left=110;
    for(FStrand& Each:Strands) {
        const Line* L=Pawn->Game.pencil.Find(Each.Id); if(!L) continue;
        if(Each.AsideStamp!=-1 && (L->open || Each.AsideStamp!=L->stamp)) Let(Each);
        if(L->open || L->nodes.size()<9 || L->sort==pen::Sort::Hill || (L->wave && L->born<.4)) continue;
        Each.AsideStamp=L->stamp; const pen::Spec& S=pen::Of(L->sort); const int n=int(L->nodes.size());
        for(;Each.AsideNext<n && Left>0;Each.AsideNext+=2,Left--) {
            const Node& Q=L->nodes[size_t(Each.AsideNext)]; if(Q.tag&pen::Tunnel) continue;
            const bool bLift=L->sort==pen::Sort::Zip; const double Aside1=bLift?WheelRound:0.,Half1=S.half+Aside1; const FVector Mid=At(Q)+Level(Q)*Aside1;
            const double Low=Q.z-S.heart-S.below-.3,Top=Q.z+(bLift?CableUp+.4:S.above),Wide=Half1+6.;
            for(int X=FMath::FloorToInt((Mid.X-Wide)/16.);X<=FMath::FloorToInt((Mid.X+Wide)/16.);X++) for(int Y=FMath::FloorToInt((Mid.Y-Wide)/16.);Y<=FMath::FloorToInt((Mid.Y+Wide)/16.);Y++)
                if(const TArray<int32>* Square=V.Cells.Find((uint32(X+32768)<<16)|uint32(Y+32768))) for(int32 Id:*Square) {
                    const auto& T=V.Things[Id]; const double Slim=FMath::Min(T.Half.X,T.Half.Y),Head1=T.Middle.Z+T.Half.Z,Foot1=T.Middle.Z-T.Half.Z;
                    if(Head1<Low || (!T.bRound && (Slim>.8 || T.Half.Z<.4))) continue;
                    const double D=FVector2D::Distance(FVector2D(T.Middle.X,T.Middle.Y),FVector2D(Mid.X,Mid.Y));
                    // The trunk goes from the ground to the crown; of the crown a few leaves may hang over the rails.
                    if(D<Half1+.7 || (D<Half1+T.Half.X*.62 && Foot1<Top)) if(!Each.Aside.Contains(Id)) { Each.Aside.Add(Id); Ducks.FindOrAdd(Id).Holds++; }
                }
        }
        if(Each.AsideNext<n) return;
    }
    if(Dt<=0. || !Ducks.Num()) return;
    const FVector Eye=Pawn->Camera->GetComponentLocation()*.01; auto& R=Pawn->Effects.Random; int Moves=0;
    for(auto It=Ducks.CreateIterator();It;++It) {
        FDuck& D=It.Value(); auto& T=V.Things[It.Key()]; const bool bDown=D.Holds>0;
        if((bDown && D.T>=1.) || Moves>60) continue;
        if(!D.bStarted) {
            if(!bDown) { It.RemoveCurrent(); continue; }
            FTransform Now; bool bHere=T.Parts.Num()>0 && !T.bGone; D.Homes.Reset();
            for(const auto& Part:T.Parts) { bHere=bHere && Part.Row->GetInstanceTransform(Part.Index,Now,false) && Now.GetLocation().Z>-80000.; D.Homes.Add(Now); }
            if(!bHere) continue;                                                // out of the picture just now, or it fell over
            D.bStarted=true;
            if(FVector::DistSquared(T.Middle,Eye)<90.*90.) for(int i=0;i<(T.bRound?7:3);i++) Pawn->Effects.Emit(T.Middle+FVector(R.FRandRange(-1.f,1.f),R.FRandRange(-1.f,1.f),R.FRandRange(-.8f,.6f))*T.Half*.7,FVector(R.FRandRange(-1.5f,1.5f),R.FRandRange(-1.5f,1.5f),R.FRandRange(.4f,2.4f)),i%2?FLinearColor(.55f,.95f,.35f,1.f):FLinearColor(1.f,.86f,.3f,1.f),EIslandMask::Core,R.FRandRange(.5f,1.1f),R.FRandRange(.06f,.14f),-.04,2.2);
        }
        D.T=FMath::Clamp(D.T+(bDown?Dt/.42:-Dt/.75),0.,1.); Moves++;
        // Down as if it takes a bow; up with a little bounce.
        const double Size=bDown?1.-FMath::Square(D.T)*(1.6*D.T-.6*D.T*D.T):Bounce(1.-D.T);
        for(int i=0;i<T.Parts.Num();i++) {
            FTransform Now=D.Homes[i]; const FVector Full=Now.GetScale3D(); const double Fat=FMath::Clamp(.45+.55*Size,.02,1.);
            Now.SetScale3D(FVector(Full.X*Fat,Full.Y*Fat,Full.Z*FMath::Max(.02,Size)));
            T.Parts[i].Row->UpdateInstanceTransform(T.Parts[i].Index,D.T>=1.?Off:D.T<=0.?D.Homes[i]:Now,false,false,true);
        }
        if(!bDown && D.T<=0.) It.RemoveCurrent();
    }
}

void UIslandPenShow::Quay(FStrand& Strand,const Line& L)
{
    const int n=int(L.nodes.size()),Last=L.Station()+3; constexpr uint16 Any=pen::PlanksLeft|pen::PlanksRight;
    if(L.open || n<Last+4 || !(L.nodes[0].tag&Any)) { if(Strand.Dock) { Free(Strand.Dock); Strand.Dock=nullptr; } return; }
    FSheet Wooden,Paint,Lit; const double Down=pen::BerthDown(L.sort),In1=pen::BerthIn,Out1=pen::BerthOut; const FCoat& C=Coats[L.look%6];
    const FVector Z=V(0.,0.,1.);
    for(double E:{-1.,1.}) {
        const uint16 Flat=E>0.?pen::PlanksRight:pen::PlanksLeft,Ramp=E>0.?pen::RampRight:pen::RampLeft;
        const auto Edge=[&](double T,double Off,double Lift1) { const int k=FMath::Clamp(int(T),0,n-2); const double F=T-k; const Node &A=L.nodes[size_t(k)],&B=L.nodes[size_t(k+1)]; const FVector R=FMath::Lerp(Level(A),Level(B),F).GetSafeNormal(); return FMath::Lerp(At(A),At(B),F)+R*E*Off+Z*(Lift1-Down-FMath::Max(0.,T-Last)*pen::BerthSlope); };
        for(int k=0;k+1<n && k<Last+12;k++) {
            const uint16 Tag=L.nodes[size_t(k)].tag; if(!(Tag&(Flat|Ramp))) continue;
            static const uint32 Tones[]={0xc99a62,0xb98851,0xd3a771,0xc0915a};
            for(int i=0;i<3;i++) { const double T=k+(i+.5)/3.; const FVector A=Edge(T,In1,-.04),B=Edge(T,Out1,-.04); Bar(Wooden,A,B,Z,.155,.04,Dye(Tones[(k*3+i)%4])); }
            for(double Off:{In1+.3,Out1-.2}) {
                Bar(Wooden,Edge(k,Off,-.17),Edge(k+1,Off,-.17),Z,.06,.09,Dye(0x8a6844));
                if(k%3==0) { const FVector Top=Edge(k+.1,Off,-.2); const double Under=Surface(Top.X,Top.Y); if(Top.Z-Under>.1 && Top.Z-Under<14.) Bar(Wooden,V(Top.X,Top.Y,Under-.3),Top,V(1.,0.,0.),.08,.08,Dye(0x7a5a38)); }
            }
            Bar(Paint,Edge(k,In1,.015),Edge(k+1,In1,.015),Z,.06,.06,Dye(k%2?0xffffff:C.Edge==0xffffff?0xffc21a:C.Edge));
            // The fence on the outside, with a little light on every post.
            const FVector Foot1=Edge(k+.02,Out1,0.),Top=Edge(k+.02,Out1,1.02);
            Bar(Paint,Foot1,Top,V(1.,0.,0.),.035,.035,Dye(0xffffff)); Bar(Lit,Top,Top+Z*.13,V(1.,0.,0.),.055,.055,Dye(k%2?0xffe9b0:0x7fe9ff));
            for(double H:{.5,.94}) Bar(Paint,Edge(k,Out1,H),Edge(k+1,Out1,H),Z,.03,.035,Dye(H>.6?C.Rail:0xffffff));
        }
        if(L.nodes[0].tag&Flat) for(double H:{.5,.94}) Bar(Paint,Edge(0.,In1+.1,H),Edge(0.,Out1,H),Z,.03,.035,Dye(H>.6?C.Rail:0xffffff));
    }
    if(!Strand.Dock) Strand.Dock=Fresh();
    Strand.Dock->ClearAllMeshSections(); int Count=0;
    const TPair<FSheet*,int> Parts[]={{&Wooden,int(Wood)},{&Paint,int(Gloss)},{&Lit,int(Glow)}};
    for(const auto& Each:Parts) if(Each.Key->P.Num()) { Strand.Dock->CreateMeshSection_LinearColor(Count,Each.Key->P,Each.Key->I,Each.Key->N,Each.Key->UV,Each.Key->C,TArray<FProcMeshTangent>(),false,false); Strand.Dock->SetMaterial(Count++,Skin[Each.Value]); }
}

// ---------------------------------------------------------------- the trains
void UIslandPenShow::Trains(double Dt)
{
    // Every line that is near enough has its whole train, the nearest first: whoever draws as many as there may be still sees them all. A carriage
    // keeps its own component for as long as it is seen (or the picture smears), and riders only sit where a train is drawn (Ridden, Guests).
    constexpr int Room=pen::Most*16;
    Heads.Reset(); Ridden.Reset(); ++CarTurn; int32 Hung=0;
    const auto Next=[&](int Id,int Part,int Shape,const FTransform& T) {
        const uint32 Key=uint32(Id)*1024u+uint32(Part)+1u;
        if(Most>0 && ++Hung>Most) return;
        int32* Has=CarOf.Find(Key); int32 At1=Has?*Has:INDEX_NONE;
        if(At1==INDEX_NONE) {
            At1=CarKeys.IndexOfByPredicate([&](const FCarKey& C) { return !C.Key; });
            if(At1==INDEX_NONE) {
                if(Cars.Num()>=Room) return;
                auto* New=NewObject<UStaticMeshComponent>(Pawn); New->SetupAttachment(Pawn->GetRootComponent()); New->SetMobility(EComponentMobility::Movable);
                New->SetCollisionEnabled(ECollisionEnabled::NoCollision); New->SetAffectDynamicIndirectLighting(false); New->bAffectDistanceFieldLighting=false; New->RegisterComponent(); At1=Cars.Add(New); CarKeys.AddDefaulted();
            }
            CarKeys[At1].Key=Key; CarOf.Add(Key,At1);
        }
        CarKeys[At1].Turn=CarTurn;
        auto* One=Cars[At1].Get();
        UStaticMesh* Mesh1=Shapes[Shape]?Shapes[Shape].Get():Shapes[Bee].Get();
        if(One->GetStaticMesh()!=Mesh1) One->SetStaticMesh(Mesh1);
        One->SetWorldTransform(T); if(!One->IsVisible()) One->SetVisibility(true);
    };
    const FVector Eye=Pawn->Camera->GetComponentLocation()*.01;
    struct FNear { double Far; const Line* L; }; TArray<FNear,TInlineAllocator<pen::Most>> Order;
    for(const Line& L:Pawn->Game.pencil.lines) {
        const pen::Spec& S=pen::Of(L.sort);
        if(!S.cars || L.open || L.nodes.size()<9 || (L.train.phase==pen::Train::Gone && L.sort!=pen::Sort::Zip) || (L.wave && L.born<1.2)) continue;
        const double Far=FMath::Max(FMath::Max(L.x0-Eye.X,Eye.X-L.x1),FMath::Max(L.y0-Eye.Y,Eye.Y-L.y1));
        if(Far<=900. || Pawn->Game.pencil.on==L.id) Order.Add({Pawn->Game.pencil.on==L.id?-1.e6:Far,&L});
    }
    Order.Sort([](const FNear& A,const FNear& B) { return A.Far!=B.Far?A.Far<B.Far:A.L->id<B.L->id; });
    for(const FNear& Each:Order) {
        const Line& L=*Each.L; const pen::Spec& S=pen::Of(L.sort); const double Far=Each.Far;
        const int Count=L.Cars();
        Ridden.Add(L.id);
        if(L.train.phase==pen::Train::Goes && L.train.v>3.) { const Node Q=Pawn->Game.pencil.Car(L,0); Heads.Add(FVector2D(Q.x,Q.y)); }
        for(int k=0;k<Count;k++) {
            const Node Q=Pawn->Game.pencil.Car(L,k); int Shape=Gum; double Down=0.;
            switch(L.sort) {
            case pen::Sort::Coaster: Shape=k==0?Head:k==Count-1?Tail:k%2?CarA:CarB; Down=S.heart; break;
            case pen::Sort::Mine: Shape=k==0?MineHead:k==Count-1?MineTail:MineCar; Down=S.heart; break;
            case pen::Sort::Slide: case pen::Sort::River: Shape=(k+L.look)%2?Flamingo:Duck; Down=S.heart-.05+.03*FMath::Sin(Pawn->Game.time*3.+k); break;
            case pen::Sort::Rainbow: Shape=Cloud; Down=-.35-.05*FMath::Sin(Pawn->Game.time*1.7); break;
            case pen::Sort::Zip: Shape=L.look%2?ChairB:Chair; Down=.75; break;
            default: break;
            }
            const FTransform Place1=Set(Q,Down); Next(L.id,k,Shape,Place1);
            if((L.sort==pen::Sort::Coaster || L.sort==pen::Sort::Mine) && Far<150.) Next(L.id,16+k,Lapbar,FTransform(FRotator(-78.*(1.-FMath::SmoothStep(0.,1.,L.train.bars)),0.,0.),FVector(52.,0.,L.sort==pen::Sort::Mine?79.:74.))*Place1);
        }
        // A lift has chairs from one end to the other, up on this side and back on that. They hang on one cable: all of them go as fast as his. When the
        // front one begins again at the bottom there is a chair wherever there was one (Up1 and Back1 are measured for that).
        if(L.sort==pen::Sort::Zip) {
            const double Last=double(L.nodes.size())-1.,Way1=Last-L.Station(),Own=(Count-1)*S.gap,Up1=FMath::Max(4.,(Way1-Own)/FMath::Max(1.,FMath::RoundToDouble((Way1-Own)/S.gap))),Back1=FMath::Max(4.,Way1/FMath::Max(1.,FMath::RoundToDouble(Way1/S.gap)));
            const int Coat1=L.look%2?ChairB:Chair;
            const auto Hang=[&](double Where,int Part,bool bBack) {
                Node Q=pen::At(L,Where); FVector O=At(Q); if(bBack) { O+=Level(Q)*BackAside; Q.fx=-Q.fx; Q.fy=-Q.fy; Q.fz=-Q.fz; }
                if(FVector::DistSquared(O,Eye)>240.*240.) return;
                Q.x=O.X; Q.y=O.Y; Q.z=O.Z; Next(L.id,Part,Coat1,Set(Q,.75));
            };
            for(int k=1;k<200;k++) { const double Where=L.train.s+k*Up1; if(Where>Last-1.) break; Hang(Where,300+k,false); }
            for(int k=1;k<200;k++) { const double Where=L.train.s-Own-k*Up1; if(Where<1.) break; Hang(Where,300-k,false); }
            if(Twin(L)) for(int k=FMath::CeilToInt((1.-L.train.s)/Back1);k<200 && k>-200;k++) { const double Where=Last-(L.train.s+k*Back1); if(Where<1.) break; if(Where<Last-1.) Hang(Where,700+k,true); }
        }
        // Through the water: two white wings beside the train.
        if(Dt>0. && L.train.phase==pen::Train::Goes && Far<260. && L.train.v>5.) {
            auto& R=Pawn->Effects.Random; const Node Q=Pawn->Game.pencil.Car(L,0); const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
            if(Q.tag&(pen::Skim|pen::Wet) || pen::Watery(L.sort)) {
                const bool bBig=(Q.tag&pen::Skim)!=0; const double Hard=FMath::Clamp(L.train.v/20.,.3,1.2);
                for(int i=0;i<(bBig?8:2);i++) for(double E:{-1.,1.}) {
                    const FVector P=bBig?V(Q.x,Q.y,.1)+Side(Q)*E*1.1:At(Q)-High(Q)*.45+Side(Q)*E*.6;
                    Pawn->Effects.Emit(P,Way(Q)*L.train.v*Any(.2,.55)+Side(Q)*E*Any(1.,bBig?7.:2.5)*Hard+V(0.,0.,Any(1.,bBig?7.5:2.6)*Hard),FLinearColor(.93f,.98f,1.f,.6f),i%3?EIslandMask::Spray:EIslandMask::Foam,Any(.5,1.),Any(.14,bBig?.5:.24),Any(.5,1.4),9.);
                }
            }
        }
    }
    for(int k=0;k<Cars.Num();k++) if(FCarKey& C=CarKeys[k]; C.Key && C.Turn!=CarTurn) { CarOf.Remove(C.Key); C.Key=0; Cars[k]->SetVisibility(false); }
}

UIslandPenShow::FTally UIslandPenShow::Tally() const
{
    FTally T; for(const Line& L:Pawn->Game.pencil.lines) if(pen::Of(L.sort).cars && !L.open && L.nodes.size()>=9 && L.train.phase!=pen::Train::Gone && !(L.wave && L.born<1.2)) { const FVector Eye=Pawn->Camera->GetComponentLocation()*.01; if(FMath::Max(FMath::Max(L.x0-Eye.X,Eye.X-L.x1),FMath::Max(L.y0-Eye.Y,Eye.Y-L.y1))>900.) { T.Distant++; continue; } T.Lines++; T.Shown+=Ridden.Contains(L.id)?1:0; }
    for(const FCarKey& C:CarKeys) T.Carriages+=C.Key!=0; T.Rooms=CarKeys.Num(); T.Cost=Spent/FMath::Max(1,Spends); return T;
}

// Is there room beside this lift for the cable that comes back? Asked once for every line that changed.
bool UIslandPenShow::Twin(const Line& L)
{
    if(L.open) return true;
    if(const auto* Has=Twins.Find(L.id);Has && Has->Key==L.stamp) return Has->Value;
    bool bRoom=true; const auto& G=Pawn->Game;
    for(size_t i=0;i<L.nodes.size() && bRoom;i+=2) {
        const Node& Q=L.nodes[i]; const FVector O=At(Q)+Level(Q)*BackAside;
        G.crash.Walls(G.walls).Near(O.X,O.Y,1.,[&](int K) { const Block& B=G.walls[size_t(K)]; if(B.halfX<.8 && B.halfY<.8) return; bRoom=bRoom && !(O.Z-1.<B.top && O.Z+CableUp>B.low && B.Touches(O.X,O.Y,.8)); });
        bRoom=bRoom && O.Z-.8>Surface(O.X,O.Y);
    }
    Twins.Add(L.id,{L.stamp,bRoom}); return bRoom;
}

// ---------------------------------------------------------------- the point of the pencil
void UIslandPenShow::Point(double Dt)
{
    const auto& P=Pawn->Game.pencil;
    // In a car it runs before him, over the roll the road comes off; it never stands in the car itself.
    const bool bAhead=P.carpet.on && bRolls,On=P.open && !P.Busy() && (bAhead || (P.tip && !P.carpet.on && !(Pawn->Game.Driving() && pen::Deck(P.sort))));
    auto* Stick=Sticks[0].Get(); if(Stick->IsVisible()!=On) Stick->SetVisibility(On);
    // The pencils of whoever draws along.
    const auto& Others=P.Table().drafts;
    for(int i=1;i<Sticks.Num();i++) { const bool Seen=int(Others.size())>=i; if(Sticks[i]->IsVisible()!=Seen) Sticks[i]->SetVisibility(Seen); if(!Seen) continue; const auto& D=Others[size_t(i-1)]; const double A=Pawn->Game.time*5.+i; Sticks[i]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(V(.45*FMath::Cos(A),.45*FMath::Sin(A),1.)).ToQuat(),V(D.x,D.y,D.z)*100.,FVector(1.6))); }
    if(!On) return;
    const double T=Pawn->Game.time; const FVector Tip=bAhead?RollTop+RollSide*(2.7*FMath::Sin(T*4.6)):V(P.tipX,P.tipY,P.tipZ+.05),Eye=Pawn->Camera->GetComponentLocation()*.01;
    const double Far=FVector::Dist(Tip,Eye),Size=FMath::Clamp(Far*(bAhead?.085:.075),.75,9.);
    Turn+=Dt*(P.draws?5.:1.2);
    // It leans back towards him, and wriggles while it writes.
    const FVector Right=Pawn->Camera->GetRightVector();
    const FVector Lean=(V(0.,0.,1.)+Right*(.42+(P.draws?.10*FMath::Sin(T*23.):.03*FMath::Sin(T*2.)))-(Tip-Eye).GetSafeNormal()*.25).GetSafeNormal();
    if((bGum || bRubs) && !bAhead) {
        // The rubber is in his hand: the pencil stands on its head and rubs to and fro.
        const FVector Sway=Right*(bRubs?.10*FMath::Sin(T*26.):.02*FMath::Sin(T*2.))*Size;
        Stick->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(-Lean,Right).ToQuat(),(Tip+Sway+Lean*1.71*Size)*100.,FVector(Size)));
        if(bRubs && Dt>0.) for(int i=0;i<2;i++) Pawn->Effects.Emit(Tip+Sway,V(Pawn->Effects.Random.FRandRange(-1.f,1.f),Pawn->Effects.Random.FRandRange(-1.f,1.f),Pawn->Effects.Random.FRandRange(0.f,1.6f))*FMath::Sqrt(Size),FLinearColor(1.f,.62f,.76f,1.f),EIslandMask::Core,.5,.05*Size,0.,4.);
        return;
    }
    Stick->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Lean,Right).ToQuat(),(Tip+V(0.,0.,P.draws?0.:.08+.05*FMath::Sin(T*3.)))*100.,FVector(Size)));
    if(Dt<=0.) return;
    auto& R=Pawn->Effects.Random; const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    Spark+=Dt*(P.draws?85.:7.);
    for(;Spark>1.;Spark-=1.) {
        static const FLinearColor Glitter[]={{1.f,.86f,.25f,1.f},{.35f,1.f,.92f,1.f},{1.f,.45f,.75f,1.f},{1.f,1.f,1.f,1.f}};
        Pawn->Effects.Emit(Tip+V(Any(-.1,.1),Any(-.1,.1),Any(0.,.2))*Size,V(Any(-1.4,1.4),Any(-1.4,1.4),Any(-.4,2.2))*FMath::Sqrt(Size),Glitter[R.RandRange(0,3)],R.FRand()<.7f?EIslandMask::Core:EIslandMask::Halo,Any(.35,.9),Any(.03,.075)*Size,-.03*Size,2.4);
    }
    // On a loose end: a turning ring of stars says "here they become one".
    if(P.Table().caught) for(int i=0;i<3;i++) { const double A=T*7.+i*2.*PI/3.; const FVector D=Right*FMath::Cos(A)+V(0.,0.,1.)*FMath::Sin(A); Pawn->Effects.Emit(Tip+D*.62*Size,D*.5,FLinearColor(1.f,.92f,.45f,1.f),EIslandMask::Core,.38,.085*Size,-.05*Size,0.); }
    if(P.draws && R.FRand()<Dt*9.) Pawn->Flare(Tip+V(0.,0.,.4),FLinearColor(.6f,1.f,.95f),160.*Size,5.*Size,.2);
}

// The last metres under the point are still light: the rails come out of it.
void UIslandPenShow::Trail(double Dt)
{
    const auto& P=Pawn->Game.pencil; const Line* L=P.draws && P.Table().mine>=0?P.Find(P.Table().mine):nullptr;
    const int n=L?int(L->nodes.size()):0; const bool On=n>5 && !P.carpet.on;       // behind a car it was only a white beam
    if(Comet->IsVisible()!=On) Comet->SetVisibility(On);
    if(!On || Dt<=0.) return;
    FSheet S; const int A=FMath::Max(0,n-18); constexpr int Parts=8; static const FLinearColor Cold=Dye(0x2fd8ff),Hot=Dye(0xffffff);
    const double Down=pen::Of(L->sort).heart*.6;
    for(int k=A;k<n;k++) {
        const Node& Q=L->nodes[size_t(k)]; const double T=double(k-A)/FMath::Max(1,n-1-A),R=.02+.20*T*T*(1.+.25*FMath::Sin(Clock*31.+k*1.3)); const FVector O=At(Q)-High(Q)*Down; const FLinearColor Tone=FMath::Lerp(Cold,Hot,float(T*T));
        for(int i=0;i<=Parts;i++) { const double B=2.*PI*i/Parts; const FVector D=Side(Q)*FMath::Sin(B)+High(Q)*FMath::Cos(B); S.Add(O+D*R,D,0.,0.,Tone); }
        if(k>A) for(int i=0;i<Parts;i++) { const int q=S.P.Num()-2*(Parts+1)+i; S.Quad(q,q+1,q+Parts+1,q+Parts+2); }
    }
    Comet->CreateMeshSection_LinearColor(0,S.P,S.I,S.N,S.UV,S.C,TArray<FProcMeshTangent>(),false,false); Comet->SetMaterial(0,Skin[Glow]);
}

void UIslandPenShow::Guests(TFunctionRef<void(const FTransform&,double,int,bool)> See) const
{
    if(!Pawn) return;
    const auto& P=Pawn->Game.pencil; const FVector Eye=Pawn->Camera->GetComponentLocation()*.01;
    for(const Line& L:P.lines) {
        const pen::Spec& S=pen::Of(L.sort); if(L.open || !S.cars || L.nodes.size()<30 || L.born<1.5 || !Ridden.Contains(L.id)) continue;
        const int Seats=FMath::Min(8,FMath::Max(1,S.seats)*L.Cars()),Dog=P.on==L.id && Pawn->Game.pet.met?pen::Beside(L,P.seat):-1;
        const Node Front=P.Car(L,0); const uint32 Who=L.key*31u;
        if(FVector::DistSquared(At(Front),Eye)<200.*200.) for(int i=0;i<Seats;i++) {
            if(!(L.guests>>i&1) || L.taken[i]>=0 || i==Dog) continue;
            const Perched Q=P.Place(L,i);
            See(FTransform(FRotationMatrix::MakeFromXZ(V(Q.fx,Q.fy,Q.fz),V(Q.ux,Q.uy,Q.uz)).ToQuat(),V(Q.x,Q.y,Q.z)*100.),L.glee,20000+int((Who+uint32(i))%9000u),false);
        }
        // Three more stand on the planks and wait for their turn; when it comes by they clap.
        if(!(L.nodes[0].tag&(pen::PlanksLeft|pen::PlanksRight)) || FVector::DistSquared(At(L.nodes[0]),Eye)>120.*120.) continue;
        const double E=L.nodes[0].tag&pen::PlanksRight?1.:-1.; const bool bCheers=L.train.phase==pen::Train::Ends || L.train.phase==pen::Train::Shuts || (L.train.phase==pen::Train::Goes && L.train.clock<4.);
        for(int i=0;i<3;i++) {
            const int k=1+i*2; if(k+1>=L.Station()+3) break;
            const Node& Q=L.nodes[size_t(k)]; const FVector R=Level(Q)*E,Spot=At(Q)-V(0.,0.,pen::BerthDown(L.sort))+R*(2.35+.25*(i%2)),Look=(At(Front)-Spot).GetSafeNormal2D();
            See(FTransform(FRotationMatrix::MakeFromZX(FVector::UpVector,Look.IsNearlyZero()?-R:Look).ToQuat(),Spot*100.),bCheers?1.:0.,30000+int((Who+uint32(i))%9000u),true);
        }
    }
}

bool UIslandPenShow::Crowd()
{
    bool bNow=false; if(Pawn) for(const Line& L:Pawn->Game.pencil.lines) bNow=bNow || (!L.open && pen::Of(L.sort).cars>0);
    const bool bEither=bNow || bCrowd; bCrowd=bNow; return bEither;
}

bool UIslandPenShow::Gaze(const FVector2D& Spot,double& Face) const
{
    double Best=60.*60.; bool bAny=false;
    for(const FVector2D& Each:Heads) { const double D=FVector2D::DistSquared(Each,Spot); if(D<Best) { Best=D; bAny=true; Face=FMath::RadiansToDegrees(FMath::Atan2(Each.Y-Spot.Y,Each.X-Spot.X)); } }
    return bAny;
}

// ---------------------------------------------------------------- once for each picture
void UIslandPenShow::Update(double Dt)
{
    if(!Pawn || !Stands.Num()) return;
    auto& P=Pawn->Game.pencil;
    Hear();
    if(P.lines.empty() && !Strands.Num() && !P.open && Held==P.changed && !Ducks.Num() && !Earths.Num() && !P.carpet.on && Ahead<=0.) { if(Sticks[0]->IsVisible()) Sticks[0]->SetVisibility(false); Heads.Reset(); return; }
    Clock+=Dt;
    // What is gone, what is new, what grew.
    for(int i=Strands.Num()-1;i>=0;i--) if(!P.Find(Strands[i].Id)) { for(FSlab& Each:Strands[i].Slabs) Free(Each.Mesh); Free(Strands[i].Dock); for(int32 Id:Strands[i].Aside) if(FDuck* D=Ducks.Find(Id)) D->Holds--; Strands.RemoveAtSwap(i); }
    int Sum=P.changed;
    for(const Line& L:P.lines) {
        FStrand* Mine=Strands.FindByPredicate([&](const FStrand& S) { return S.Id==L.id; });
        if(!Mine) { Strands.AddDefaulted(); Mine=&Strands.Last(); Mine->Id=L.id; }
        if(Mine->Stamp!=L.stamp && !(L.wave && L.open)) Weave(*Mine,L);
        if(L.wave && L.born<14.) for(FSlab& Each:Mine->Slabs) { const bool bThere=Each.From<L.born*130.; if(Each.Mesh->IsVisible()!=bThere) Each.Mesh->SetVisibility(bThere); }
    }
    Knit(); Bow(Dt); Earth(Dt); Unrolled(Dt);
    if(Sum!=Held && Clock-Staked>.09) { Held=Sum; Staked=Clock; Stakes(); } else Grow();
    // His flags swing in the wind, those he can see.
    if(Dt>0. && Clock-Staked>1.5) {
        const FVector Eye=Pawn->Camera->GetComponentLocation(); int Left=24;
        for(int i=0;i<Cloths.Num() && Left>0;i++) if(FVector::DistSquared(Cloths[i].GetLocation(),Eye)<FMath::Square(7000.)) { Left--; const double T=Clock+i*1.7; FTransform Now=Cloths[i]; Now.SetRotation(FQuat(FVector::UpVector,.22*FMath::Sin(T*1.9)+.09*FMath::Sin(T*5.3))*Now.GetRotation()); Stands[Flag]->UpdateInstanceTransform(i,Now,false,false,true); }
    }
    { const double Began=FPlatformTime::Seconds(); Trains(Dt); Spent+=FPlatformTime::Seconds()-Began; Spends++; }
    Point(Dt);
    Trail(Dt);
    const Line* L=P.Riding();
    const double Wild=L && L->train.phase==pen::Train::Goes && L->train.v>9.?FMath::Max3(double(pen::At(*L,L->train.s+3.).fz<-.32),double((pen::At(*L,L->train.s).tag&(pen::Looping|pen::Air|pen::Bend))!=0),0.):0.;
    Arms+=((P.cheer>0. || Wild>0.?1.:0.)-Arms)*(1.-FMath::Exp(-Dt*5.));
}

// ---------------------------------------------------------------- the picture
void UIslandPenShow::Ride(double Dt,const FTransform& Before,double Angle)
{
    const auto& P=Pawn->Game.pencil; auto& Chase=Pawn->Chase;
    const bool bNew=!bRiding || Seated!=P.rides;
    if(bNew) { bRiding=true; Seated=P.rides; In=0.; From=Before.GetLocation(); FromTurn=Before.GetRotation(); FromFov=Angle; HandX=Chase.handX; HandY=Chase.handY; }
    View.Step(P,Chase.handX-HandX,Chase.handY-HandY,0,Dt,bNew);
    HandX=Chase.handX; HandY=Chase.handY;
    In=FMath::Min(1.,In+Dt/1.1);
    const double K=In*In*In*(In*(In*6.-15.)+10.);
    const FQuat Look=FRotator(FMath::RadiansToDegrees(View.pitch),FMath::RadiansToDegrees(View.yaw),FMath::RadiansToDegrees(View.roll)).Quaternion();
    Pawn->Camera->SetWorldLocationAndRotation(FMath::Lerp(From,V(View.x,View.y,View.z)*100.,K),FQuat::Slerp(FromTurn,Look,K));
    Pawn->Camera->SetFieldOfView(float(FMath::Lerp(FromFov,View.fov,K)));
    Pawn->Camera->PostProcessSettings.MotionBlurAmount=float(.10+.16*FMath::SmoothStep(8.,26.,P.Pace()));
    Pawn->ViewYaw=View.yaw; Pawn->ViewPitch=FMath::Clamp(View.pitch,-.5,.2);
}

const FString& UIslandPenShow::Saved()
{
    const auto& P=Pawn->Game.pencil;
    if(KeptOf!=P.edits && !P.draws) { KeptOf=P.edits; Kept=UTF8_TO_TCHAR(P.Text().c_str()); }        // asked in every picture, and a full island is six thousand letters
    return Kept;
}

bool UIslandPenShow::Seat(FTransform& Where) const
{
    const auto& P=Pawn->Game.pencil; const Line* L=P.Riding();
    if(!L || L->nodes.size()<4) return false;
    const Perched Q=P.Place(*L,P.seat);
    Where=FTransform(FRotationMatrix::MakeFromXZ(V(Q.fx,Q.fy,Q.fz),V(Q.ux,Q.uy,Q.uz)).ToQuat(),V(Q.x,Q.y,Q.z)*100.);
    return true;
}
double UIslandPenShow::Beam(int Which,FVector& Where,FVector& Aim) const
{
    const auto& P=Pawn->Game.pencil; const Line* L=P.Riding();
    if(!L || L->nodes.size()<4) return 0.;
    const Node Q=P.Car(*L,0),F=pen::At(*L,L->train.s+9.);
    Where=(At(Q)+Way(Q)*2.6+High(Q)*.4+Side(Q)*(Which?.24:-.24))*100.; Aim=(At(F)-At(Q)).GetSafeNormal();
    return 1700.;
}

// ---------------------------------------------------------------- his hands
bool UIslandPenShow::Points() const { return Pawn && Pawn->Game.pencil.open && Pawn->Game.active==Foot && !Pawn->Game.Hauled() && !Pawn->Game.Swimming(); }

void UIslandPenShow::Read(Control& C,APlayerController* PC,double Rx,double Dt)
{
    const auto Key=[&](FKey K) { return PC->IsInputKeyDown(K); };
    const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); };
    auto& H=C.pen; const auto& P=Pawn->Game.pencil;
    H.take=Press(EKeys::P) && !Pawn->Contest.Active();
    if(Pawn->Game.toybox.open && Press(EKeys::LeftMouseButton) && Pawn->Target.Act==AIslandPilot::EAct::Pencil && Pawn->Target.Value==HitTake) H.take=true;
    if(P.open && Pawn->Contest.Active()) H.take=true;                // nobody draws in a race
    if(!Points()) Veer=0.;                                           // it starts again from rest
    if(!P.open) return;
    // One button does it all: it writes, or rubs when the rubber is in his hand. Letting go is done. Picking a picture says what the next line will be.
    H.easy=true; bRubs=false;
    static const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven}; static_assert(UE_ARRAY_COUNT(Digits)==RowAll);
    int Want=-1; for(int i=0;i<RowAll;i++) if(Press(Digits[i])) Want=i;
    H.undo=Press(EKeys::Z); H.wild=Press(EKeys::Y);
    Clear=Key(EKeys::Delete)?Clear+Dt:0.; H.clear=FMath::Max(0.,Clear-.35);
    const auto Take=[&]() { if(Want<0 || P.draws) return; if(Want==RowGum?!bGum:(bGum || P.sort!=pen::Row[Want])) { Pawn->Sounds.Play(ESound::lijn_wissel,.35); Jolt=0.; } bGum=Want==RowGum; if(!bGum) H.pick=int(pen::Row[Want]); };
    if(!Points()) { bGum=false; if(Want<RowGum) Take(); return; }            // in a ride the circle is for going down: the arrow to the right puts it away (IslandWielGame.cpp)
    const FVector2D Desk=Pawn->Desk,At1=Pawn->Pointer; const bool OnRow=Pawn->Target.Act==AIslandPilot::EAct::Pencil,Click=Press(EKeys::LeftMouseButton),Low=At1.Y>Desk.Y-RowTall; const int Value=Pawn->Target.Value;
    if(Click) bOnRow=OnRow||Low;
    if(Click && OnRow) { if(Value<RowAll) Want=Value; else if(Value==HitUndo) H.undo=true; else if(Value==HitWild) H.wild=true; else if(Value==HitRide) C.use=true; else if(Value==HitShut) H.take=true; }
    H.take|=Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right);
    if(const int By=int(Press(EKeys::MouseScrollDown)||Press(EKeys::Gamepad_RightShoulder)||Press(EKeys::Gamepad_DPad_Right))-int(Press(EKeys::MouseScrollUp)||Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Gamepad_DPad_Left))) Want=((bGum?RowGum:RowOf(P.sort))+By+RowAll)%RowAll;
    Take();
    H.undo|=Press(EKeys::Gamepad_FaceButton_Left); H.wild|=Press(EKeys::Gamepad_RightThumbstick);
    const bool bDoes=(Key(EKeys::LeftMouseButton) && !bOnRow)||PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.3;
    // The other button always rubs, whatever is in his hand.
    bRubs=(bGum && bDoes)||Key(EKeys::RightMouseButton)||PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.3;
    H.rub=bRubs; H.draw=bDoes && !bRubs;
    C.jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom);
    // The mouse points into the picture; near its sides the view comes along.
    H.aimed=true;
    int32 Wide=0,Tall=0; PC->GetViewportSize(Wide,Tall);
    const double S=FMath::Min(Wide/1280.,Tall/720.);
    const FVector2D Where=Pawn->bPad?Desk*.5:FVector2D(At1.X,FMath::Min(At1.Y,Desk.Y-RowTall));
    FVector Eye,Line1;
    if(S>0. && PC->DeprojectScreenPositionToWorld(float(Where.X*S),float(Where.Y*S),Eye,Line1)) {
        Eye=Pawn->Camera->GetComponentLocation()*.01;
        H.eye[0]=Eye.X; H.eye[1]=Eye.Y; H.eye[2]=Eye.Z; H.line[0]=Line1.X; H.line[1]=Line1.Y; H.line[2]=Line1.Z;
    } else H.aimed=false;
    const double Ox=Pawn->bPad?0.:FMath::Clamp((At1.X-Desk.X*.5)/(Desk.X*.5),-1.,1.),Oy=Pawn->bPad?0.:FMath::Clamp((At1.Y-Desk.Y*.5)/(Desk.Y*.5),-1.,1.);
    const double Goal=FMath::Sign(Ox)*1.5*FMath::SmoothStep(.80,1.,FMath::Abs(Ox)),Rise=Oy<0.?.7*FMath::SmoothStep(.80,1.,-Oy):0.;
    Veer+=(Goal-Veer)*(1.-FMath::Exp(-Dt*7.));
    const double Ry=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    Pawn->ViewYaw=Wrap(Pawn->ViewYaw+(Veer+Rx*2.4)*Dt);
    if(Rise>.001 || FMath::Abs(Ry)>.2) Pawn->ViewPitch=FMath::Clamp(Pawn->ViewPitch+(Rise+(FMath::Abs(Ry)>.2?Ry*1.4:0.))*Dt,-1.05,.55);
    // While he draws standing still the picture stands still as well: he has it in his hand.
    if(H.draw || H.rub || Rise>.001 || FMath::Abs(Veer)>.01 || FMath::Abs(Ry)>.2) Pawn->CameraWait=FMath::Max(Pawn->CameraWait,1.2);
}

// From behind his back half of the picture is the grass at his feet: a stroke right across the screen was a line of ten metres. With the pencil in his
// hand the picture comes up, gently, and back down when he puts it away. Under a roof or against a wall it stays as low as it has to.
// It gathers speed and slows down again, up, down and when it has to make way (Swivel: a Track is for following something that moves, and given a goal that
// jumps it begins at full speed and stops dead). `Much`: 0 when he looks through his own eyes, and all that lies between; `bCut`: a new picture.
void UIslandPenShow::Above(double Dt,bool bMay,double Much,bool bCut)
{
    const auto& G=Pawn->Game; const Pose& Me=G.Player(); const FVector Here(Me.x,Me.y,Me.z);
    const bool bRock=Surface(Me.x,Me.y)>Me.z+2.5;                 // in a cave the mountain is his roof
    const double Want=bMay && !bRock && Points() && G.pencil.Table().easy?1.:0.;
    if(!bMay || bCut) { Over=Want; Rise.rate=Yield.rate=0.; Free1=-1.; Slip=SlipV=0.; }
    else if(Dt>0.) Over=FMath::Clamp(Over+Rise.Step(Want-Over,5.,1.25,6.,Dt),0.,1.);
    // He sits in a ride from one picture to the next. The picture does not: it glides to there.
    if(Free1>=0. && Dt>0. && FVector::Dist(Here,Mid)>1.+2.*(FMath::Abs(Me.speed)+FMath::Abs(Me.vz))*Dt) { Aside=Mid+Aside*Slip-Here; Slip=1.; SlipV=0.; }
    Mid=Here;
    if(Slip>0. && Dt>0.) { const double Q=FMath::Exp(-4.5*Dt),C=SlipV+4.5*Slip; SlipV=(SlipV-4.5*C*Dt)*Q; Slip=(Slip+C*Dt)*Q; if(Slip<.002) Slip=SlipV=0.; }
    if(Over<.002 && Want<=0.) { Over=0.; Rise.rate=Yield.rate=0.; Free1=-1.; Slip=SlipV=0.; return; }
    const FVector Low=Pawn->Camera->GetComponentLocation()*.01,Base=Here+Aside*Slip; FRotator Turn1=Pawn->Camera->GetComponentRotation();
    const double Yaw=FMath::DegreesToRadians(Turn1.Yaw),Big=FMath::Clamp(double(Pawn->HeroTall),.6,3.);
    FVector High(Base.X-13.*Big*FMath::Cos(Yaw),Base.Y-13.*Big*FMath::Sin(Yaw),Base.Z+8.2*Big);
    // Over a hill behind him it rises before it is in it.
    const double Over1=FMath::Max(0.,Surface(High.X,High.Y)+G.pencil.Raise(High.X,High.Y)+3.-High.Z);
    if(Free1<0.) Hill.Set(Over1); else if(Dt>0.) Hill.Ease(Over1,Over1>Hill.at?9.:3.,1.5,Dt);
    High.Z+=FMath::Max(0.,Hill.at);
    const sight::Point A{Low.X,Low.Y,Low.Z},D{High.X-Low.X,High.Y-Low.Y,High.Z-Low.Z}; double Part=1.;
    G.crash.Walls(G.walls).Near((Low.X+High.X)*.5,(Low.Y+High.Y)*.5,FMath::Max(FMath::Abs(D.x),FMath::Abs(D.y))*.5+1.,[&](int I) { const Block& B=G.walls[size_t(I)]; if(B.halfX<.8 && B.halfY<.8) return; Part=FMath::Min(Part,sight::Touch(B,A,D,.6)); });
    if(Part<1.) Part=FMath::Max(0.,Part-.06);
    if(Free1<0.) { Free1=Part; Yield.rate=0.; } else if(Dt>0.) { const bool bIn=Part<Free1; Free1=FMath::Clamp(Free1+Yield.Step(Part-Free1,bIn?8.:2.5,bIn?1.9:.9,bIn?22.:6.,Dt),0.,1.); }
    const double On=Over*Free1*FMath::Clamp(Much,0.,1.);
    if(On<=0.) return;
    FVector Eye=FMath::Lerp(Low,High,On); if(!bRock) Eye.Z=FMath::Max(Eye.Z,Surface(Eye.X,Eye.Y)+G.pencil.Raise(Eye.X,Eye.Y)+.5*FMath::Min(1.,4.*On)); Turn1.Pitch-=7.5*On;
    Pawn->Camera->SetWorldLocationAndRotation(Eye*100.,Turn1);
}

// ---------------------------------------------------------------- what he hears, and what sprays
void UIslandPenShow::Hear()
{
    using S=ESound;
    auto& P=Pawn->Game.pencil; auto& Sounds=Pawn->Sounds; auto& Fx=Pawn->Effects; auto& R=Fx.Random;
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const FVector Eye=Pawn->Camera->GetComponentLocation()*.01;
    const auto Glitter=[&](const FVector& At1,int Count,double Hard) { for(int i=0;i<Count;i++) { static const FLinearColor Tones[]={{1.f,.86f,.25f,1.f},{.35f,1.f,.92f,1.f},{1.f,.45f,.75f,1.f},{1.f,1.f,1.f,1.f}}; Fx.Emit(At1,V(Any(-1.,1.),Any(-1.,1.),Any(-.4,1.4))*Hard,Tones[i%4],i%4?EIslandMask::Core:EIslandMask::Halo,Any(.5,1.3),Any(.06,.16),-.05,3.); } };
    const double Dt=FMath::Clamp(double(Pawn->GetWorld()->GetDeltaSeconds()),0.,.1);
    for(const pen::Event& E:P.events) {
        const FVector At1=V(E.x,E.y,E.z); const double K=FMath::Square(FMath::Clamp(1.15-FVector::Dist(At1,Eye)/320.,0.,1.)); const bool His=E.line==P.on && P.on>=0;
        switch(E.what) {
        case Did::Out: Sounds.Play(S::lijn_pak,.6); Pawn->Pointer=FVector2D(Pawn->Desk.X*.5,Pawn->Desk.Y*.45); Pawn->PointerAge=0.; Up=0.; bOnRow=true; bGum=false; Glitter(At1,26,2.6); break;
        case Did::Away: Sounds.Play(S::lijn_weg,.5); break;
        case Did::Begin: Tune=0.; Sounds.Play(S::ding,.22,0.,1.5); break;
        case Did::Loop: Sounds.Play(S::lijn_looping,.6); Glitter(At1,60,6.); break;
        case Did::Leap: Sounds.Play(S::boost_whoosh,.4,0.,1.2); break;
        case Did::Click: Sounds.Play(S::lijn_klik,.65*K); Glitter(At1,50,5.); break;
        case Did::Done: Sounds.Play(S::lijn_klaar,.6*K); Glitter(At1,36,4.5); break;
        case Did::Small: Sounds.Play(S::pop,.2,0.,.6); break;
        case Did::Change: Sounds.Play(S::lijn_wissel,.6*K); Jolt=0.; break;
        case Did::Rub: case Did::Clear: Sounds.Play(S::lijn_gum,.6); break;
        case Did::Back: Sounds.Play(S::magic_sparkle,.5); break;
        case Did::Wild: Sounds.Play(S::lijn_verras,.65); break;
        case Did::Board: Sounds.Play(S::door_slide,.35); break;
        case Did::Go: Sounds.Play(S::fair_bell,.4*K,0.,.95); if(His) Sounds.Play(S::kids_yay,.35); break;
        case Did::Leave: Sounds.Play(S::pop,.2); break;
        case Did::End: Sounds.Play(S::ding,.35*K,0.,1.2); if(His) { Sounds.Play(S::applause_short,.35); Sounds.Play(S::kids_yay,.45); Pawn->Lore.Confetti=FMath::Max(Pawn->Lore.Confetti,1.3); Pawn->Lore.Cheered++; } break;
        case Did::Splash: Sounds.Play(S::splash_big,.8*K); for(int i=0;i<60*K;i++) Fx.Emit(At1+V(Any(-1.6,1.6),Any(-1.6,1.6),.2),V(Any(-6.,6.),Any(-6.,6.),Any(3.,10.)),FLinearColor(.93f,.98f,1.f,.62f),i%3?EIslandMask::Spray:EIslandMask::Foam,Any(.8,1.5),Any(.3,.6),Any(1.,2.),9.5); break;
        case Did::Fly: Sounds.Play(S::boost_whoosh,.5*K); Sounds.Play(S::kids_yay,.4*K); break;
        case Did::Cheer: Sounds.Play(S::kids_yay,.4,0.,Any(.95,1.1)); break;
        case Did::Full: Sounds.Play(S::pop,.3,0.,.5); Fulls=0.; break;
        case Did::Ring: Sounds.Play(S::lijn_klik,.65*K); Glitter(At1,60,5.); break;
        case Did::Same: Sounds.Play(S::magic_sparkle,.4*K); Glitter(At1,40,4.); break;
        }
    }
    // He draws music: a note for every few metres, higher where the line is higher and further on.
    if(P.draws && P.tip) {
        const double Step1=P.rises*260.;
        if(Step1<Tune) Tune=0.;
        if(Step1-Tune>3.2) { Tune=Step1; static const double Scale[]={1.,1.122,1.26,1.498,1.682}; const int n=FMath::Clamp(int(Step1/14.+FMath::Max(0.,P.tipZ-3.)*.22),0,14); Sounds.Play(S::lijn_noot,.30,0.,Scale[n%5]*FMath::Pow(2.,n/5)*.75); }
        Sounds.Hold(S::lijn_teken,.22,.8+P.rises);
    }
    // The trains.
    double Roar=0.,Pace1=0.; bool bMine=false,bWater=false,bCable=false,bBow=false;
    for(const Line& L:P.lines) {
        if(L.train.phase!=pen::Train::Goes || L.nodes.size()<9) continue;
        const Node Q=P.Car(L,0); const bool His=P.on==L.id; const double K=His?1.:FMath::Square(FMath::Clamp(1.1-FVector::Dist(At(Q),Eye)/130.,0.,1.)),Rolls=K*FMath::Clamp((L.train.v-1.5)/20.,0.,1.);
        if(Rolls>Roar) { Roar=Rolls; Pace1=L.train.v; bWater=pen::Watery(L.sort); bMine=L.sort==pen::Sort::Mine; bCable=L.sort==pen::Sort::Zip; bBow=L.sort==pen::Sort::Rainbow; }
        if(!His) continue;
        Sounds.Hold(S::wind_fast,.5*FMath::Square(FMath::Clamp(L.train.v/27.,0.,1.2)),.85+.01*L.train.v);
        if((Q.tag&pen::Lift) && !pen::Watery(L.sort)) { Clack+=L.train.v*Dt; if(Clack>1.1) { Clack=0.; Sounds.Play(S::coaster_clack,.28); } }
        const Node F=pen::At(L,L.train.s+4.); const bool bOver=L.train.v>5. && (F.fz<-.38 || (F.tag&(pen::Looping|pen::Air)));
        if(bOver && !bScream) { Sounds.Play(S::kids_scream,.42,.15,Any(.95,1.06)); if(F.tag&pen::Air) Sounds.Play(S::boost_whoosh,.4); }
        bScream=bOver;
        if(Q.tag&pen::Wet) Sounds.Hold(S::under_water,.5); if(Q.tag&pen::Skim) Sounds.Hold(S::slide_water,.6,1.1);
    }
    if(Roar>.01) { if(bBow) Sounds.Hold(S::lijn_regenboog,.5*FMath::Min(1.,Roar*2.)); else Sounds.Hold(bWater?S::slide_water:bMine?S::lijn_mijn:bCable?S::lijn_kabel:S::lijn_trein,.6*Roar,(bWater?.62:.75)+Pace1*.017); }
}

// ---------------------------------------------------------------- the row with pictures
// The pencil as a drawing: its point at the lower left, D from end to end.
static void Crayon(const FSketch& K,double X,double Y,double D,double Spin)
{
    if(UTexture2D* T=K.Hud->PenSheet) {
        for(int Pass=0;Pass<2;Pass++) K.Hud->DrawTexture(T,(X-D*.5)*K.S,(Y-D*.5+(Pass?0.:FMath::Max(2.,D*.045)))*K.S,D*K.S,D*K.S,0.f,0.f,1.f,1.f,Pass?FLinearColor::White:FLinearColor(K.Shade.R,K.Shade.G,K.Shade.B,K.Shade.A*.8f),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
        return;
    }
    const double A=FMath::DegreesToRadians(-45.+Spin); const FVector2D Way1(FMath::Cos(A),FMath::Sin(A)),Mid(X,Y);
    const auto Piece=[&](double From1,double To1,double Wide,FLinearColor Color) { K.Stroke(TArray<FVector2D>{Mid+Way1*(From1*D),Mid+Way1*(To1*D)},Wide*D,Color); };
    Piece(-.52,.52,.30,K.White);
    Piece(.38,.47,.22,Ink(0xff7fa8)); Piece(.29,.38,.22,Ink(0xd5dade)); Piece(-.22,.29,.22,Ink(0xffc21a)); Piece(-.22,.29,.08,Ink(0xffde6a));
    Piece(-.33,-.22,.17,Ink(0xf0c88a)); Piece(-.41,-.33,.10,Ink(0xf0c88a)); Piece(-.49,-.40,.055,Ink(0x40f3e5));
}
void UIslandPenShow::Sign(const FSketch& K,double X,double Y,double D,double Spin) { Crayon(K,X,Y,D,Spin); }
void UIslandPenShow::Offer(FSketch& K,double X,double Y)
{
    const bool Over=K.Spot(AIslandPilot::EAct::Pencil,HitTake,X,Y,132.,136.); const bool Never=Pawn->Game.pencil.lines.empty();
    const double Hop=Never?FMath::Abs(FMath::Sin(K.Now*3.2))*FMath::Max(0.,FMath::Sin(K.Now*.8)):0.,D=112.*(Over?1.1:1.)+(Never?3.*K.Beat:0.);
    // Its own rainbow round it: this one is something special.
    static const uint32 Bow[5]={0xff3b3b,0xff9a1c,0xffe22e,0x3fd45a,0x2fa8ff};
    for(int i=0;i<5;i++) K.Disc(X,Y,D+34.-i*6.,Ink(Bow[i]));
    K.Coin(X,Y,D+4.,K.White); K.Coin(X,Y,D-4.,Over?K.Lemon:Ink(0x7b4be0)); Crayon(K,X,Y-Hop*12.,D*.86,Hop*14.);
    K.Key(K.Pad?TEXT("Touch"):TEXT("P"),X-D*.42,Y+D*.44,34.);
}
// On the maps: hills as round green heaps, everything else as a line in its own colour, and the trains that run on it.
void UIslandPenShow::Chart(const FSketch& K,TFunctionRef<bool(double,double,FVector2D&)> On,double Least,double Night) const
{
    if(!Pawn || Pawn->Game.pencil.lines.empty()) return;
    const auto& P=Pawn->Game.pencil; const FLinearColor Dusk=FMath::Lerp(FLinearColor::White,FLinearColor(.30f,.36f,.58f),float(Night)); const auto Lit1=[&](uint32 Rgb,float Alpha=1.f) { FLinearColor C=Ink(Rgb)*Dusk; C.A=Alpha; return C; };
    for(int Turn1=0;Turn1<3;Turn1++) for(const Line& L:P.lines) {
        const int n=int(L.nodes.size()); if(n<3 || (Turn1==0)!=(L.sort==pen::Sort::Hill)) continue;
        // How many units of the screen a metre is here.
        FVector2D A,B; double Unit=0.; for(int k=0;k<n && Unit<=0.;k+=8) if(On(L.nodes[size_t(k)].x,L.nodes[size_t(k)].y,A) && On(L.nodes[size_t(k)].x+4.,L.nodes[size_t(k)].y,B)) Unit=(B-A).Size()*.25;
        if(Unit<=0.) continue;
        const int Step1=FMath::Clamp(int(4./Unit),1,12);
        if(Turn1==0) {
            for(int Ring=0;Ring<3;Ring++) for(int k=0;k<n;k+=Step1*2) { const Node& Q=L.nodes[size_t(k)]; if(!On(Q.x,Q.y,A)) continue; const double High1=FMath::Clamp(Q.z-Surface(Q.x,Q.y),0.,pen::HillTop); K.Disc(A.X,A.Y,FMath::Max(3.,pen::HillWide(High1)*(1.15-.36*Ring)*Unit),Lit1(Ring==0?0x5da83e:Ring==1?0x78c553:0x9bdf74)); }
            continue;
        }
        if(Turn1==2) {
            if(!pen::Of(L.sort).cars || L.open || L.train.phase==pen::Train::Gone) continue;
            for(int c=L.Cars()-1;c>=0;c--) { const Node Q=P.Car(L,c); if(!On(Q.x,Q.y,A)) continue; const double D=FMath::Max(Least*(c?.62:.86),2.6*Unit); K.Disc(A.X,A.Y,D+2.4,Lit1(0xffffff)); K.Disc(A.X,A.Y,D,Lit1(c?Coats[L.look%6].Tube==0xffffff?Coats[L.look%6].Edge:Coats[L.look%6].Tube:0xff4a2e)); }
            continue;
        }
        const double Wide=FMath::Max(Least*.42,2.*pen::Of(L.sort).half*Unit); TArray<FVector2D> Path; const auto Pour=[&] {
            if(Path.Num()>1) switch(L.sort) {
            case pen::Sort::Rainbow: { static const uint32 Bow1[5]={0xff3b3b,0xff9a1c,0xffe22e,0x3fd45a,0x2fa8ff}; for(int i=0;i<5;i++) K.Stroke(Path,Wide*1.5*(1.-.2*i),Lit1(Bow1[i])); break; }
            case pen::Sort::Road: K.Stroke(Path,Wide+2.4,Lit1(0xffffff)); K.Stroke(Path,Wide,Lit1(0x59626d)); break;
            case pen::Sort::River: K.Stroke(Path,Wide+2.4,Lit1(0xcfeeff)); K.Stroke(Path,Wide,Lit1(0x36a9e6)); break;
            case pen::Sort::Lamps: case pen::Sort::Zip: K.Stroke(Path,2.2,Lit1(L.sort==pen::Sort::Zip?0xf4f8ff:0xffd76a)); break;
            default: K.Stroke(Path,Wide+2.2,Lit1(0x0e2350,.85f)); K.Stroke(Path,Wide,Lit1(L.sort==pen::Sort::Mine?0xa8794a:Coats[L.look%6].Rail)); break;
            }
            Path.Reset(); };
        for(int k=0;;k+=Step1) { const bool bLast=k>=(L.closed?n:n-1); const Node& Q=L.nodes[size_t(L.closed?k%n:FMath::Min(k,n-1))]; if(On(Q.x,Q.y,A)) Path.Add(A); else Pour(); if(bLast) break; }
        Pour();
    }
}

void UIslandPenShow::Draw(FSketch& K)
{
    if(!Pawn) return;
    auto& P=Pawn->Game.pencil;
    if(!P.open || P.Busy()) { Up=0.; return; }
    using EAct=AIslandPilot::EAct;
    Up=FMath::Min(1.,Up+K.Dt*4.5); Jolt+=K.Dt;
    const bool Small=!Points();                               // in a ride the line comes out by itself: only what it is becoming, and how to stop
    const double Sink=FMath::Square(1.-Up)*(RowTall+30.),Y=K.H-RowTall*.5+Sink;
    const Line* Aim=P.aimed>=0?P.Find(P.aimed):nullptr; const int Now=int(P.sort);
    const auto Over=[&](int32 Value) { return K.Pointing && Pawn->Target.Act==EAct::Pencil && Pawn->Target.Value==Value; };
    // A little drawing of what it becomes, in thick strokes.
    const auto Stroke=[&](double X,double Yy,double Size,TConstArrayView<FVector2D> Pts,FLinearColor Color,double Thick) { for(int i=0;i+1<Pts.Num();i++) { FCanvasLineItem L1(FVector2D(X+Pts[i].X*Size,Yy+Pts[i].Y*Size)*K.S,FVector2D(X+Pts[i+1].X*Size,Yy+Pts[i+1].Y*Size)*K.S); L1.SetColor(Color); L1.LineThickness=float(Thick*K.S); K.Canvas->DrawItem(L1); } };
    const auto Glyph=[&](int Sort1,double X,double Yy,double D) {
        const double Z=D*.5,W1=D*.09; TArray<FVector2D> A;
        switch(pen::Sort(Sort1)) {
        case pen::Sort::Coaster: A.Add({-.8,.45}); for(int i=0;i<=20;i++) { const double T=2.*PI*i/20.; A.Add({.44*FMath::Sin(T),.05+.4*FMath::Cos(T)}); } A.Add({.8,.45}); Stroke(X,Yy,Z,A,Ink(0xffc21a),W1); break;
        case pen::Sort::Road: for(double E:{-1.,1.}) Stroke(X,Yy,Z,TArray<FVector2D>{{E*.75,.6},{E*.2,-.55}},Ink(0xffffff),W1*.7); Stroke(X,Yy,Z,TArray<FVector2D>{{0.,.6},{0.,.2}},K.Lemon,W1); Stroke(X,Yy,Z,TArray<FVector2D>{{0.,-.05},{0.,-.4}},K.Lemon,W1*.7); break;
        case pen::Sort::Slide: for(int i=0;i<=16;i++) { const double T=i/16.; A.Add({-.7+1.4*T,-.55+1.05*T+.18*FMath::Sin(T*9.)}); } Stroke(X,Yy,Z,A,Ink(0xff5a36),W1*2.); Stroke(X,Yy,Z,A,Ink(0x7fe0ff),W1); break;
        case pen::Sort::Mine: for(double E:{-.18,.18}) Stroke(X,Yy,Z,TArray<FVector2D>{{-.8,.25+E},{.8,-.05+E}},Ink(0xc9cfd4),W1*.6); for(int i=0;i<5;i++) Stroke(X,Yy,Z,TArray<FVector2D>{{-.62+i*.31,.57-i*.058},{-.62+i*.31,-.14-i*.058}},Ink(0xb98a58),W1); break;
        case pen::Sort::Rainbow: { static const uint32 Bow[5]={0xff3b3b,0xff9a1c,0xffe22e,0x3fd45a,0x2fa8ff}; for(int k=0;k<5;k++) { A.Reset(); for(int i=0;i<=16;i++) { const double T=PI*i/16.,R1=.82-.13*k; A.Add({-R1*FMath::Cos(T),.4-R1*FMath::Sin(T)}); } Stroke(X,Yy,Z,A,Ink(Bow[k]),W1*.8); } break; }
        case pen::Sort::Zip: Stroke(X,Yy,Z,TArray<FVector2D>{{-.9,-.52},{.9,-.70}},K.White,W1*.6); Stroke(X,Yy,Z,TArray<FVector2D>{{.06,-.60},{-.14,-.30},{-.14,.0}},K.White,W1*.7); Stroke(X,Yy,Z,TArray<FVector2D>{{-.40,-.12},{-.34,.36},{.30,.36}},Ink(0xff4a3a),W1*1.7); Stroke(X,Yy,Z,TArray<FVector2D>{{.30,.36},{.44,.72}},Ink(0xffc21a),W1*.9); break;
        case pen::Sort::River: for(int k=0;k<3;k++) { A.Reset(); for(int i=0;i<=16;i++) { const double T=i/16.; A.Add({-.78+1.56*T,-.38+.38*k+.13*FMath::Sin(T*2.*PI*1.5+K.Now*2.2+k*.7)}); } Stroke(X,Yy,Z,A,k==1?Ink(0xffffff):Ink(0x5fd4ff),W1*1.3); } break;
        case pen::Sort::Hill: { for(int i=0;i<=20;i++) { const double T=i/20.; A.Add({-.82+1.64*T,.42-.86*FMath::Pow(FMath::Sin(PI*T),1.6)}); } Stroke(X,Yy,Z,A,Ink(0x49c24e),W1*2.6); for(int k=1;k<4;k++) { TArray<FVector2D> In1; for(int i=0;i<=16;i++) { const double T=i/16.; In1.Add({(-.82+1.64*T)*(1.-.2*k),.42-.86*(1.-.24*k)*FMath::Pow(FMath::Sin(PI*T),1.6)}); } Stroke(X,Yy,Z,In1,Ink(k%2?0x7be06a:0x49c24e),W1*2.4); } Stroke(X,Yy,Z,TArray<FVector2D>{{0.,-.44},{0.,-.82}},K.White,W1*.6); Stroke(X,Yy,Z,TArray<FVector2D>{{.06,-.76},{.36,-.66},{.06,-.56}},Ink(0xff5a36),W1*1.1); break; }
        default: for(int i=0;i<=12;i++) { const double T=i/12.; A.Add({-.8+1.6*T,-.3+.5*FMath::Sin(PI*T)}); } Stroke(X,Yy,Z,A,Ink(0xffffff),W1*.5); for(int i=0;i<4;i++) { const double T=.12+i*.25; static const uint32 Lit[4]={0xffe28a,0xff6f6f,0x7fe9ff,0x9dff8a}; K.Disc(X+(-.8+1.6*T)*Z,Yy+(-.18+.5*FMath::Sin(PI*T))*Z,D*.14,Ink(Lit[i])); } break;
        }
    };
    if(Small) {
        const double Bx=K.W-74.,By=K.H*.5+20.*(1.-Up);
        K.Coin(Bx,By,96.+4.*K.Beat*(P.draws?1.:0.),K.White); K.Coin(Bx,By,88.,P.draws?Ink(0x1f74f5):Ink(0x173780)); Glyph(Now,Bx,By,88.); K.Key(K.Pad?TEXT(">"):TEXT("P"),Bx-34.,By+38.,30.);
        // In a car the road goes where he wants: up into the sky, and down again. Two arrows with their keys.
        if(P.Paves(Pawn->Game)) for(int k=0;k<2;k++) {
            const double E=k?1.:-1.,Ax=Bx,Ay=By+E*104.; const bool bNow=P.carpet.lift*-E>.3,bLift=!k && !P.carpet.on; const double D=70.*(bNow?1.16:1.)+(bLift?5.*FMath::Abs(FMath::Sin(K.Now*3.4)):0.);
            K.Coin(Ax,Ay,D+7.,K.White); K.Coin(Ax,Ay,D,bNow?Ink(0xffa31a):Ink(0x2f8dff)); Stroke(Ax,Ay,D*.5,TArray<FVector2D>{{0.,-E*.5},{0.,E*.5}},K.White,D*.13); Stroke(Ax,Ay,D*.5,TArray<FVector2D>{{-.36,E*.12},{0.,E*.52},{.36,E*.12}},K.White,D*.13);
            K.Key(K.Pad?(k?TEXT("B"):TEXT("A")):(k?TEXT("C"):TEXT("Spatie")),Ax-D*.62,Ay+D*.34,28.);
        }
        return;
    }
    // Six large pictures and the rubber, each with its word.
    static const TCHAR* Names[RowAll]={TEXT("Achtbaan"),TEXT("Glijbaan"),TEXT("Weg"),TEXT("Skilift"),TEXT("Rivier"),TEXT("Regenboog"),TEXT("Gum")};
    const double Wide=FMath::Min(116.,(K.W-36.)/(RowAll+.35)),Big=Wide*.76,Top=Y-26.; double X=K.X0-Wide*(RowAll-1)*.5; const int Mine1=bGum || bRubs?RowGum:RowOf(P.sort); Fulls+=K.Dt; const bool bFull=Fulls<3.5;
    const auto Rubber=[&](double A,double B,double D) { Stroke(A,B,D*.5,TArray<FVector2D>{{-.35,.35},{.35,-.35}},K.White,D*.34); Stroke(A,B,D*.5,TArray<FVector2D>{{-.32,.32},{.32,-.32}},Ink(0xff7fa8),D*.28); Stroke(A,B,D*.5,TArray<FVector2D>{{-.32,.32},{-.08,.08}},Ink(0x2f8dff),D*.28); };
    K.Card(K.X0,Y-8.,Wide*(RowAll+.2),RowTall-22.,K.Glass,40.);
    for(int i=0;i<RowAll;i++) {
        const bool Mine=i==Mine1; const double Want=Mine?1.16:Over(i)?1.08:1.;
        Swell[i]+=float((Want-Swell[i])*(1.-FMath::Exp(-K.Dt*16.)));
        const double D=Big*Swell[i],Yy=Top-(Mine?5.:0.)-(bFull && i==RowGum?14.*FMath::Abs(FMath::Sin(K.Now*7.)):0.);
        K.Spot(EAct::Pencil,i,X,Y-8.,Wide,RowTall-22.);
        K.Coin(X,Yy,D+7.,Mine?K.Lemon:K.White); K.Coin(X,Yy,D,Mine?Ink(0x1f74f5):Over(i)?Ink(0x3d8bff):Ink(0x173780));
        if(i==RowGum) Rubber(X,Yy,D); else Glyph(int(pen::Row[i]),X,Yy-(Mine?2.*K.Beat:0.),D);
        K.Label(Names[i],X,Y+34.,17.,Mine?K.Lemon:K.White,true,Wide-10.);
        if(!K.Pad) K.Key(FString::FromInt(i+1),X-Big*.40,Yy+Big*.40,23.); else if(i==RowGum) K.Key(TEXT("LT"),X+Big*.42,Yy-Big*.36,26.);
        X+=Wide;
    }
    if(K.Pad) for(double E:{-1.,1.}) K.Key(E<0.?TEXT("LB"):TEXT("RB"),K.X0+E*(Wide*(RowAll+.2)*.5-2.),Y-8.,30.);
    if(bFull) K.Shout(TEXT("Vol! Gum eerst iets uit"),K.X0,Y-RowTall*.5-46.,26.,K.Lemon,K.W-60.);
    const auto Button=[&](int32 Value,const TCHAR* Name,double Bx,double By,double D,FLinearColor Color,TFunctionRef<void(double,double,double)> What) {
        K.Spot(EAct::Pencil,Value,Bx,By,D+16.,D+20.); const double E=D*(Over(Value)?1.12:1.);
        K.Coin(Bx,By,E+8.,K.White); K.Coin(Bx,By,E,Over(Value)?K.Lemon:Color); What(Bx,By,E); K.Key(Name,Bx-E*.38,By+E*.42,28.);
    };
    // An arrow that turns back: the last thing undone. Only there when there is something to undo.
    const auto& Table=P.Table(); const bool bUndo=(Table.fresh && P.Index(Table.last)>=0) || (!Table.rubbed.empty() && Table.rubbed.back().when>Pawn->Game.time-120.);
    if(bUndo) Button(HitUndo,K.Pad?TEXT("X"):TEXT("Z"),K.W-62.,K.H-RowTall-74.+Sink,78.,Ink(0xff8a1c),[&](double A,double B,double D) {
        TArray<FVector2D> Bend; for(int i=0;i<=14;i++) { const double T=FMath::DegreesToRadians(-168.+i*17.); Bend.Add({.46*FMath::Cos(T)+.04,.46*FMath::Sin(T)+.08}); }
        Stroke(A,B,D*.5,Bend,K.White,D*.12); Stroke(A,B,D*.5,TArray<FVector2D>{{-.72,-.30},{-.42,.06},{-.08,-.26}},K.White,D*.12); });
    Button(HitWild,K.Pad?TEXT("R3"):TEXT("Y"),62.,K.H-RowTall-74.+Sink,82.,Ink(0x7b4be0),[&](double A,double B,double D) { K.Label(TEXT("?"),A,B,D*.62+3.*K.Beat,K.Lemon,true); });
    Button(HitShut,K.Pad?TEXT("B"):TEXT("P"),K.W-62.,62.,78.,Ink(0x2f6fe0),[&](double A,double B,double D) { Stroke(A,B,D*.5,TArray<FVector2D>{{-.4,.45},{.35,-.4}},K.Lemon,D*.16); Stroke(A,B,D*.5,TArray<FVector2D>{{-.5,.56},{-.4,.45}},K.White,D*.12); });
    // As long as he has not drawn anything: what to do, beside the point.
    if(!P.draws && !bGum && !bRubs && P.lines.empty() && Up>=1.) {
        const FVector2D C=K.Pad?FVector2D(K.X0,K.H*.5):FVector2D(Pawn->Pointer.X,FMath::Min(Pawn->Pointer.Y,K.H-RowTall-70.)); const double Hx=FMath::Clamp(C.X+64.,40.,K.W-240.),Hy=C.Y+34.+3.*K.Beat;
        if(K.Pad) K.Key(TEXT("RT"),Hx,Hy,40.);
        else { K.Plate(Hx,Hy,36.,50.,K.Navy,17.); K.Plate(Hx,Hy,30.,44.,K.White,14.); K.Plate(Hx-7.5,Hy-11.,13.,20.,K.Coral,6.); K.Plate(Hx,Hy-9.,3.,24.,K.Navy,1.5); }
        K.Shout(TEXT("Houd vast en teken"),Hx+32.,Hy,22.,K.White,210.,-1);
    }
    if(P.Near(Pawn->Game)>=0) Button(HitRide,K.Pad?TEXT("Y"):TEXT("E"),K.X0+FMath::Min(190.,K.W*.17),K.H-RowTall-76.+Sink-6.*FMath::Abs(K.Beat),104.,K.Coral,[&](double A,double B,double D) { Stroke(A+D*.03,B,D*.5,TArray<FVector2D>{{-.25,-.42},{.42,0.},{-.25,.42},{-.25,-.42}},K.White,D*.13); Stroke(A+D*.03,B,D*.5,TArray<FVector2D>{{-.2,0.},{.25,0.}},K.White,D*.16); });
    if(K.Pointing) { if(Pawn->Target.Act==EAct::Pencil) K.Finger(); else { const double D=9.+1.5*K.Beat; K.Disc(Pawn->Pointer.X,Pawn->Pointer.Y,D+5.,K.Navy); K.Disc(Pawn->Pointer.X,Pawn->Pointer.Y,D,bGum || bRubs?Ink(0xff7fa8):Aim?K.Mint:K.White); } }
}
