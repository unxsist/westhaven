// The long adventure, drawn and heard. First the volcano from inside: the stone head that opens its mouth, the mine train and the crystals it plays on, Grandmother
// Dragon who breathes, opens an eye and sneezes, the round stone in the chimney, the little sparks, and the light down there. Then his own picture while something of
// it carries him. Game.tocht moves it all (IslandTochtKern.h); what stands still is put down in IslandTochtPlek.inl.
#include "IslandGame.h"
#include "IslandTochtShow.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list
using namespace island;
namespace hol=island::tocht::hol;
using island::tocht::Berg;

namespace tochtshow
{
struct FSoort { const TCHAR* Mesh; int Count; float Cull; bool bShadow; };
// In the order of FTochtShow::ESoort.
constexpr FSoort Soorten[]={{TEXT("Kar"),Berg::Karren-1,40000.f,true},{TEXT("KarKop"),1,40000.f,true},{TEXT("Vonk0"),4,20000.f,true},{TEXT("Vonk1"),4,20000.f,true},{TEXT("Vonk2"),4,20000.f,true},
    {TEXT("KristalKlein"),64,16000.f,false},{TEXT("KristalGroot"),Berg::Klokken*2,30000.f,true},{TEXT("Schijf"),1,60000.f,true},{TEXT("PoortBoven"),1,60000.f,true},{TEXT("PoortOnder"),1,60000.f,true},
    {TEXT("DraakOog"),2,30000.f,false},{TEXT("DraakLid"),2,30000.f,false},{TEXT("HalGordijn"),2,60000.f,false},{TEXT("Bel"),1,12000.f,false}};
static_assert(UE_ARRAY_COUNT(Soorten)==FTochtShow::SoortCount);
const FTransform Weg_(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Tot(const tocht::V& A) { return FVector(A.x,A.y,A.z); }
const FVector Midden(hol::Cx,hol::Cy,0.);
FTransform Langs_(const tocht::Punt& P,double Size=1.) { return FTransform(FRotationMatrix::MakeFromXZ(Tot(P.ahead),Tot(P.up)).ToQuat(),Tot(P.at)*100.,FVector(Size)); }
double Toon_(int Tone) { return FMath::Pow(2.,Tone/12.); }
// Every tone its own colour, round the rainbow: high is blue and violet, low is red.
FLinearColor Kleur(int Tone) { const double H=FMath::Frac((Tone+12)/26.)*300.; return FLinearColor(float(H),.82f,1.f).HSVToLinearRGB(); }
// Her own axes at `U` metres from her nose: forwards, outwards.
void Assen(double U,FVector& Voor,FVector& Uit) { const double H=hol::DraakHoek(U); Voor=FVector(FMath::Sin(H),-FMath::Cos(H),0.); Uit=FVector(FMath::Cos(H),FMath::Sin(H),0.); }
FVector Bij(double U,double W,double Z) { const auto Q=hol::Pool(hol::DraakR+W,hol::DraakHoek(U)); return FVector(Q.x,Q.y,hol::Vloer0+Z); }
}

bool AIslandPilot::DressTocht()
{
    using namespace tochtshow;
    if(!TochtShow) TochtShow=MakeShared<FTochtShow>();
    auto& S=*TochtShow;
    if(S.bTried) return S.Rows[0].Body!=nullptr;
    S.bTried=true;
    S.Dials=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Island/Tocht/MPC_Tocht.MPC_Tocht"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    for(int k=0;k<FTochtShow::SoortCount;k++) {
        const auto& Wat=Soorten[k]; auto& Row=S.Rows[k];
        Row.Body=CastMesh(*FString::Printf(TEXT("/Game/Island/Tocht/SM_Tocht%s.SM_Tocht%s"),Wat.Mesh,Wat.Mesh),Wat.Count,Wat.Cull);
        if(!Row.Body) continue;
        Row.Body->SetCastShadow(Wat.bShadow); Row.Now.Init(Weg_,Wat.Count); Row.Was=Row.Now;
        for(int i=0;i<Wat.Count;i++) for(int d=0;d<7;d++) Row.Body->SetCustomDataValue(i,d,d<3?1.f:d<6?-1.f:0.f,false);
    }
    // The singing crystals: beside the rails out of the wall, by the lake, and high under the vault.
    const auto& L=Berg::Langs();
    if(auto* Small=S.Rows[FTochtShow::Klein].Body) for(int i=0;i<FMath::Min(64,int(L.size()));i++) {
        const auto& K=L[size_t(i)]; const tocht::Punt P=Berg::Op(K.s); const FVector Right=FVector::CrossProduct(Tot(P.up),Tot(P.ahead)).GetSafeNormal(),At=Tot(K.at)+Right*K.kant*.72-FVector(0.,0.,.45);
        S.Rows[FTochtShow::Klein].Now[i]=FTransform(FRotationMatrix::MakeFromZX(FVector(0.,0.,.75)-Right*K.kant,Tot(P.ahead)).ToQuat(),At*100.,FVector(1.12-.018*K.toon));
        const FLinearColor C=Kleur(K.toon); Small->SetCustomDataValue(i,0,C.R,false); Small->SetCustomDataValue(i,1,C.G,false); Small->SetCustomDataValue(i,2,C.B,false); Small->SetCustomDataValue(i,3,0.f,false);
    }
    if(auto* Big=S.Rows[FTochtShow::Groot].Body) for(int i=0;i<Berg::Klokken;i++) {
        const FVector A=Tot(Berg::Klok(i)),B=Tot(Berg::Boven(i)); auto& Now=S.Rows[FTochtShow::Groot].Now; const double Size=1.34-.075*i;
        Now[i]=FTransform(FRotator(0.,i*67.,0.),A*100.,FVector(Size)); Now[Berg::Klokken+i]=FTransform(FQuat(FVector::ForwardVector,PI)*FQuat(FVector::UpVector,i*1.3),(B+FVector(0.,0.,3.4))*100.,FVector(Size*2.9));
        const FLinearColor C=Kleur(int(i*2.7)-3); for(int Which:{i,Berg::Klokken+i}) { Big->SetCustomDataValue(Which,0,C.R,false); Big->SetCustomDataValue(Which,1,C.G,false); Big->SetCustomDataValue(Which,2,C.B,false); Big->SetCustomDataValue(Which,3,0.f,false); }
    }
    for(auto& R:S.Rows) if(R.Body) R.Body->MarkRenderStateDirty();
    // She herself: her head nods, her chest heaves, so these are no part of the hall.
    const auto Een=[&](const TCHAR* Name)->UStaticMeshComponent* {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Tocht/SM_Tocht%s.SM_Tocht%s"),Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet); if(!Mesh) return nullptr;
        auto* Body=NewObject<UStaticMeshComponent>(this); Body->SetupAttachment(GetRootComponent()); Body->SetMobility(EComponentMobility::Movable); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh); Body->SetRelativeLocation(Midden*100.); Body->SetVisibility(false); Body->RegisterComponent(); return Body; };
    S.Kop=Een(TEXT("DraakKop")); S.Lijf=Een(TEXT("DraakLijf")); S.Kam=Een(TEXT("DraakKam")); S.Muts=Een(TEXT("DraakMuts"));
    // Light. Lamps of our own: few, without shadows but one, and only while he is inside.
    for(auto& B:S.Lampen) {
        B.Bulb=NewObject<UPointLightComponent>(this); B.Bulb->SetupAttachment(GetRootComponent()); B.Bulb->SetMobility(EComponentMobility::Movable); B.Bulb->SetIntensityUnits(ELightUnits::Candelas); B.Bulb->SetIntensity(0.f);
        B.Bulb->SetCastShadows(false); B.Bulb->SetAttenuationRadius(3000.f); B.Bulb->SetSourceRadius(60.f); B.Bulb->SetVisibility(false); B.Bulb->RegisterComponent();
    }
    // Where the lamps of crystal hang in the two tunnels, every sixteen metres (Tools/tocht/gang.py puts them there), and in the cave.
    for(const auto& H:shape::Halls()) {
        const bool Up=!FCStringAnsi::Strcmp(H.name,"vuurklim"); if(!Up && FCStringAnsi::Strcmp(H.name,"vuurberg")) continue;
        double Run=0.,Next=8.;
        for(size_t k=1;k<H.line.size();k++) {
            const Waypoint &A=H.line[k-1],&B=H.line[k]; const FVector P(A.x,A.y,A.z),Q(B.x,B.y,B.z); const double Long=FVector::Dist2D(P,Q);
            for(;Next<=Run+Long;Next+=16.) { const double T=(Next-Run)/FMath::Max(.01,Long),High=FMath::Lerp(H.high[k-1],H.high[k],T); static const FLinearColor Tint[]={{1.f,.62f,.26f},{.28f,.85f,1.f},{1.f,.45f,.18f},{.62f,.42f,1.f}};
                S.Plekken.Add({FMath::Lerp(P,Q,T)+FVector(0.,0.,FMath::Min(4.2,High*.62)),Tint[S.Plekken.Num()&3],High>9.?900.f:260.f}); }
            Run+=Long;
        }
    }
    return S.Rows[0].Body!=nullptr;
}

void AIslandPilot::AnimateTocht(double Dt)
{
    using K=FTochtShow; using namespace tochtshow;
    const auto& T=*Game.tocht; const Berg& B=T.berg; const FVector Eye=Camera->GetComponentLocation()*.01;
    const double Ver=FVector::Dist2D(Eye,Midden); const bool Shown=!bGarage && !bDress && Ver<1500.;
    if(!Shown && (!TochtShow || !TochtShow->bShown)) { if(TochtShow) TochtShow->Heard=T.events; return; }
    if(!DressTocht()) return;
    auto& S=*TochtShow; const bool New=Shown!=S.bShown; S.bShown=Shown;
    const bool Binnen=Shown && Ver<560. && shape::Roofed(Eye.X,Eye.Y,Eye.Z,S.Dak); const double Vanaf=FVector2D(Eye.X-hol::Cx,Eye.Y-hol::Cy).Size(); const bool Zaal=Shown && ((Binnen && Vanaf<130.) || (T.on==tocht::Rit::Lift || T.on==tocht::Rit::Daal));
    if(Dt>0. || New) {
        const double Adem=B.Adem(),Klok=T.klok; S.Heet=B.stoom;
        S.Zing+=((B.zingt>=0?1.:0.)-S.Zing)*(1.-FMath::Exp(-Dt*3.));
        if(S.Dials && Binnen) { UKismetMaterialLibrary::SetScalarParameterValue(this,S.Dials,TEXT("Adem"),float(Adem)); UKismetMaterialLibrary::SetScalarParameterValue(this,S.Dials,TEXT("Heet"),float(S.Heet)); UKismetMaterialLibrary::SetScalarParameterValue(this,S.Dials,TEXT("Zing"),float(S.Zing)); }
        for(int k=0;k<K::SoortCount;k++) if(k!=K::Klein && k!=K::Groot) for(auto& One:S.Rows[k].Now) One=Weg_;
        const auto Zet=[&](int Kind,int i,const FTransform& At) { auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(i)) R.Now[i]=At; };

        // ---- A bubble at her nose: it swells while she breathes out, shrinks as she breathes in, and bursts when her eye opens.
        S.BelRust=FMath::Max(0.,S.BelRust-Dt); const bool Slaapt=Zaal && B.oog<.15 && B.nies<=0.; S.Bel+=((Slaapt && S.BelRust<=0.?.14+1.05*B.Blaast():S.Bel>.3 && Zaal?S.Bel:0.)-S.Bel)*(1.-FMath::Exp(-Dt*2.6));
        const FVector Neusgat=Bij(-.5-S.Bel*.92,1.86,3.36-.12*S.Bel); if(!Slaapt && S.Bel>.3 && Zaal) { S.Bel=0.; S.BelRust=5.; Toon(EToon::Bubbels,Neusgat,1.4); Sounds.Play(ESound::pop,.35); } else if(!Slaapt) S.Bel=0.;
        if(S.Bel>.03) Zet(K::Snotbel,0,FTransform(FQuat::Identity,Neusgat*100.,FVector(S.Bel*(1.+.03*FMath::Sin(Klok*7.)),S.Bel*(1.+.03*FMath::Sin(Klok*7.+2.)),S.Bel*(1.+.04*FMath::Sin(Klok*5.+4.)))));

        // ---- The gate: the teeth draw back into the stone; the last bit goes with a jerk, like a yawn.
        const auto Poort=hol::Voor(hol::PoortR,0.); const double Open=FMath::SmoothStep(0.,1.,B.deur)+.05*FMath::Sin(B.deur*PI)*FMath::Sin(Klok*9.); const FRotator Kijkt(0.,hol::Poort/hol::Rad,0.);
        Zet(K::Boven,0,FTransform(Kijkt,FVector(Poort.x,Poort.y,4.6+4.6*Open)*100.)); Zet(K::Onder,0,FTransform(Kijkt,FVector(Poort.x,Poort.y,4.6-6.2*Open)*100.));

        // ---- The train.
        for(int k=0;k<Berg::Karren;k++) { const FTransform At=Langs_(B.InKar(k,0.,0.,0.)); if(k) Zet(K::Kar,k-1,At); else Zet(K::Kop1,0,At); }
        if(auto& R=S.Rows[K::Klein];R.Body && Binnen) {
            S.Gloed.SetNumZeroed(64); bool Changed=false;
            for(int i=0;i<FMath::Min(64,int(B.gloed.size()));i++) if(FMath::Abs(B.gloed[size_t(i)]-S.Gloed[i])>.02f || (B.gloed[size_t(i)]<=0.f && S.Gloed[i]>0.f)) { S.Gloed[i]=B.gloed[size_t(i)]; R.Body->SetCustomDataValue(i,3,S.Gloed[i],false); Changed=true; }
            if(Changed) R.Body->MarkRenderStateDirty();
        }

        // ---- Grandmother Dragon. Her head lifts a little when she is stroked and far back when she has to sneeze; then it shoots forwards.
        const double Knik=B.nies>2.4 && B.nies<3.3?-.35*FMath::Sin((B.nies-2.4)/.9*PI):0.,Hef=.10*B.kopOp+.05*Knik+.006*FMath::Sin(Klok*2.*PI/Berg::Ademt);
        FVector Voor,Uit; Assen(19.,Voor,Uit); const FVector Draai=Bij(19.,0.,1.6); const FQuat Kopstand(Uit,-Hef*1.15);         // about the axis across her neck: forwards goes up
        const FTransform Kop(Kopstand,(Draai+Kopstand.RotateVector(Midden-Draai))*100.); const double Zwelt=.016*Adem+.05*(B.nies>0. && B.nies<2.4?FMath::SmoothStep(0.,2.2,B.nies):0.);
        if(S.Kop) S.Kop->SetWorldTransform(Kop);
        for(auto* One:{S.Lijf,S.Kam}) if(One) One->SetWorldLocationAndRotation(FVector(hol::Cx,hol::Cy,-hol::Vloer0*Zwelt)*100.,FRotator::ZeroRotator),One->SetWorldScale3D(FVector(1.,1.,1.+Zwelt));
        if(S.Muts) { // The cap bobs after her breath, and flies up when she sneezes; then it comes down on her head again, as it should.
            const double Zwaai=.05*FMath::Sin(Klok*2.*PI/Berg::Ademt-1.1)+.02*FMath::Sin(Klok*1.7),Hoog=B.nies>2.5?4.6*FMath::Max(0.,FMath::Sin(FMath::Min(1.,(B.nies-2.5)/1.24)*PI)):0.; const FVector Zit=Kop.TransformPosition((Bij(10.7,0.,5.9)-Midden)*100.)*.01;
            const FQuat Q=FQuat(Voor,Zwaai+Hoog*.10)*Kopstand; S.Muts->SetWorldLocationAndRotation((Zit+FVector(0.,0.,Hoog)+Q.RotateVector(Midden-Bij(10.7,0.,5.9)))*100.,Q); }
        for(int k=0;k<2;k++) {
            const double Kant=k?-1.:1.; FVector F,O; Assen(7.5,F,O); const FVector Los=Kop.TransformPosition((Bij(7.5,2.45*Kant,5.05)-Midden)*100.)*.01,Recht=(F*.90+O*Kant*.42+FVector(0.,0.,.05)).GetSafeNormal();
            const bool Deze=B.kant==int(Kant); const double Wijd=(Deze?B.oog:0.)+(B.nies>0. && B.nies<2.4 && !Deze?.35*B.oog:0.);
            FVector Naar=(FVector(B.kijkt.x,B.kijkt.y,B.kijkt.z)-Los).GetSafeNormal(); const double Hoek=FMath::Acos(FMath::Clamp(Recht|Naar,-1.,1.)); if(Hoek>.62) Naar=FMath::Lerp(Recht,Naar,.62/Hoek).GetSafeNormal();
            FVector& Blik=S.Blik[k]; Blik=Blik.IsNearlyZero()?Recht:(Blik+((Wijd>.05?Naar:Recht)-Blik)*(1.-FMath::Exp(-Dt*7.))).GetSafeNormal();
            Zet(K::Oog,k,FTransform(FRotationMatrix::MakeFromXZ(Kopstand.RotateVector(Blik),FVector::UpVector).ToQuat(),Los*100.));
            const FQuat Lid=Kopstand*FRotationMatrix::MakeFromXZ(Recht,FVector::UpVector).ToQuat(); Zet(K::Lid,k,FTransform(Lid*FQuat(FVector::RightVector,.25-1.60*Wijd),Los*100.));
        }

        // ---- The stone in the middle; the curtain of lava that slides aside before the train; crystals that ring.
        const double Tril=B.nies>0. && B.nies<2.55?.03*B.nies*FMath::Sin(Klok*61.):0.;
        Zet(K::Schijf,0,FTransform(FRotator(0.,B.steenZ*2.2,0.),FVector(hol::Cx+Tril,hol::Cy,hol::SchijfZ+.55+B.steenZ)*100.));
        { const auto& R=hol::Rails(); const double Weg0=B.trein.s-R.gordijn,Wil=B.trein.rijdt && Weg0>-19. && Weg0<9.?1.:0.; S.Gordijn+=(Wil-S.Gordijn)*(1.-FMath::Exp(-Dt*(Wil>0.?3.6:1.2)));
          const tocht::Punt P=Berg::Op(R.gordijn); const FVector Ahead=FVector(P.ahead.x,P.ahead.y,0.).GetSafeNormal(),Right(-Ahead.Y,Ahead.X,0.),At(P.at.x,P.at.y,hol::Lava0-.5); const double Op_=.05+3.7*S.Gordijn;
          for(int k=0;k<2;k++) { const FVector X=k?-Right:Right; Zet(K::Gordijn_,k,FTransform(FRotationMatrix::MakeFromXZ(X,FVector::UpVector).ToQuat(),(At+X*Op_)*100.)); } }
        if(auto& R=S.Rows[K::Groot];R.Body && Zaal) {
            S.GloedGroot.SetNumZeroed(Berg::Klokken*2); bool Changed=false;
            for(int i=0;i<Berg::Klokken*2;i++) { const float G=i<Berg::Klokken?B.klokGloed[size_t(i)]:B.bovenGloed[size_t(i-Berg::Klokken)]; if(FMath::Abs(G-S.GloedGroot[i])>.02f || (G<=0.f && S.GloedGroot[i]>0.f)) { S.GloedGroot[i]=G; R.Body->SetCustomDataValue(i,3,G,false); Changed=true; } }
            if(Changed) R.Body->MarkRenderStateDirty();
        }

        // ---- The little sparks: they stretch as they jump, squash as they land, shake with laughter.
        for(int i=0;i<Berg::Vonken;i++) {
            const auto& V=B.vonk[size_t(i)]; const double Rek=FMath::Clamp(V.vz*.045,-.16,.24),Lach=V.blij>0.?.14*FMath::Sin(Klok*23.+i):0.,Wieg=.05*FMath::Sin(Klok*(2.1+.2*(i%4))+i);
            Zet(K::Vonk0+i%3,i/3,FTransform(FQuat(FVector::UpVector,V.yaw)*FQuat(FVector::ForwardVector,Lach+Wieg),FVector(V.x,V.y,V.z)*100.,FVector(1.-Rek*.5,1.-Rek*.5,1.+Rek+.03*FMath::Sin(Klok*5.+i*1.3))*(1.02+.16*((i*5)%4)/4.)));
        }
        for(int k=0;k<K::SoortCount;k++) {
            auto& R=S.Rows[k]; if(!R.Body) continue;
            const bool Up=Shown && (k==K::Boven || k==K::Onder?Ver<1500.:k==K::Schijf?(Zaal || B.steenZ>1.):k<=K::Kop1 || k==K::Klein?Binnen || Ver<640.:Zaal); if(R.Body->IsVisible()!=Up) { R.Body->SetVisibility(Up); if(Up) for(int i=0;i<R.Now.Num();i++) R.Was[i]=R.Now[i]; R.bNew=true; }
            if(!Up || ((k==K::Klein || k==K::Groot) && !R.bNew)) continue;
            for(int i=0;i<R.Now.Num();i++) if(New || R.bNew || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>160000.) R.Was[i]=R.Now[i];
            R.bNew=false; R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now;
        }
        for(auto* One:{S.Kop,S.Lijf,S.Kam,S.Muts}) if(One && One->IsVisible()!=Zaal) One->SetVisibility(Zaal);
        TochtLicht(Binnen,Zaal,Dt);
    }
    if(Dt<=0. || !Shown) { S.Heard=T.events; return; }
    TochtVuur(Dt,Binnen,Zaal);
    TochtGeluid(Dt,Binnen,Zaal);
}

// The light under the mountain: the lake from below, the shaft of day through the chimney, a warm lamp by her face; in the tunnels the nearest lamps of crystal.
void AIslandPilot::TochtLicht(bool Binnen,bool Zaal,double Dt)
{
    using namespace tochtshow; auto& S=*TochtShow; const auto& T=*Game.tocht; const Berg& B=T.berg; const FVector Eye=Camera->GetComponentLocation()*.01; const double Klok=T.klok;
    struct FWil { FVector At; FLinearColor Tint; double Kracht,Reik; }; TArray<FWil,TInlineAllocator<12>> Wil;
    if(Zaal) {
        const double Flakker=.94+.04*FMath::Sin(Klok*2.3)+.03*FMath::Sin(Klok*5.1),Heet=1.+1.4*S.Heet; const FLinearColor Lava(1.f,.36f,.10f);
        for(double H:{35.,150.,275.}) { const auto Q=hol::Pool(33.,H*hol::Rad); Wil.Add({FVector(Q.x,Q.y,hol::Lava0+13.),Lava,IslandTune(TEXT("tochtlava"),2800.)*Flakker*Heet,130.}); }
        Wil.Add({FVector(hol::Cx,hol::Cy,hol::Vloer0+34.),FLinearColor(1.f,.52f,.34f),IslandTune(TEXT("tochthoog"),2200.)*Heet,110.});      // a little light for the middle of the walls; the vault above it stays dark
        Wil.Add({FVector(hol::Cx,hol::Cy,hol::Vloer0+100.),FLinearColor(.60f,.80f,1.f),IslandTune(TEXT("tochtdag"),1700.),120.});
        Wil.Add({Bij(-9.,-4.,9.),FLinearColor(1.f,.72f,.45f),IslandTune(TEXT("tochtdraak"),1500.)*(.8+.4*B.Adem()),46.});
        // A crystal that rings lights up what stands round it.
        int Beste=-1; float Meest=.05f; for(int i=0;i<Berg::Klokken;i++) if(B.klokGloed[size_t(i)]>Meest) { Meest=B.klokGloed[size_t(i)]; Beste=i; }
        if(Beste>=0) Wil.Add({Tot(Berg::Klok(Beste))+FVector(0.,0.,2.2),Kleur(int(Beste*2.7)-3),700.*Meest,24.});
    }
    if(Binnen) {
        const auto& L=Berg::Langs(); int Beste=-1; float Meest=.05f; for(size_t i=0;i<L.size() && i<B.gloed.size();i++) if(B.gloed[i]>Meest) { Meest=B.gloed[i]; Beste=int(i); }
        if(Beste>=0 && FVector::Dist(Tot(L[size_t(Beste)].at),Eye)<60.) Wil.Add({Tot(L[size_t(Beste)].at),Kleur(L[size_t(Beste)].toon),240.*Meest,14.});
        TArray<TPair<double,int>> Dicht; for(int i=0;i<S.Plekken.Num();i++) if(const double D=FVector::Dist(S.Plekken[i].At,Eye);D<85.) Dicht.Add({D,i}); Dicht.Sort([](const auto& X,const auto& Y) { return X.Key<Y.Key; });
        const int Vrij=int(UE_ARRAY_COUNT(S.Lampen))-Wil.Num();
        for(int k=0;k<FMath::Min(Vrij,Dicht.Num());k++) { const auto& P=S.Plekken[Dicht[k].Value]; const double Zacht=1.-FMath::SmoothStep(55.,85.,Dicht[k].Key); if(Zacht>.01) Wil.Add({P.At,P.Tint,P.Kracht*Zacht*IslandTune(TEXT("tochtgang"),1.),P.Kracht>500.f?40.:22.}); }
    }
    for(int k=0;k<int(UE_ARRAY_COUNT(S.Lampen));k++) {
        auto& Lamp=S.Lampen[k]; const bool On=k<Wil.Num();
        if(!On) { Lamp.Nu=0.; if(Lamp.Bulb->IsVisible()) Lamp.Bulb->SetVisibility(false); continue; }
        const auto& W=Wil[k]; if(FVector::DistSquared(Lamp.At,W.At)>1.) { Lamp.At=W.At; Lamp.Nu=S.bLicht?0.:W.Kracht; Lamp.Bulb->SetWorldLocation(W.At*100.); Lamp.Bulb->SetLightColor(W.Tint); Lamp.Bulb->SetAttenuationRadius(float(W.Reik*100.)); }
        Lamp.Nu+=(W.Kracht-Lamp.Nu)*(1.-FMath::Exp(-Dt*7.)); Lamp.Bulb->SetIntensity(float(Lamp.Nu)); if(!Lamp.Bulb->IsVisible()) Lamp.Bulb->SetVisibility(true);
    }
    S.bLicht=Binnen || Zaal;
}

// Steam, embers, bubbles in the lake; and what just happened.
void AIslandPilot::TochtVuur(double Dt,bool Binnen,bool Zaal)
{
    using Mask=EIslandMask; using namespace tochtshow; auto& S=*TochtShow; const auto& T=*Game.tocht; const Berg& B=T.berg; auto& R=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01;
    const auto Any=[&](double A,double Z) { return double(R.FRandRange(float(A),float(Z))); };
    if(Zaal) {
        // Her breath: two soft puffs of steam out of her nostrils, every time she breathes out.
        if(const double Blaast=B.Blaast();Blaast>.25 && B.nies<=0.) for(double Kant:{-1.,1.}) if(R.FRand()<Dt*16.*Blaast) { FVector F,O; Assen(0.,F,O); Effects.Emit(Bij(-.6,1.86*Kant,3.42),F*Any(2.2,3.4)*Blaast+O*Kant*.5+FVector(0.,0.,Any(.1,.5)),FLinearColor(.95f,.88f,.82f,.26f),Mask::Smoke,Any(1.2,2.),.28,1.2,-.25); }
        // Bubbles rise here and there in the lava and burst; glowing flakes float up to the light.
        if((S.NextBel-=Dt)<=0.) { S.NextBel=Any(.25,.8); const double H=Any(-PI,PI),Ver=FMath::Lerp(18.,46.,FMath::Sqrt(Any(0.,1.))); const auto Q=hol::Pool(Ver,H); if(hol::InLava(Q.x,Q.y)) { const FVector At(Q.x,Q.y,hol::Lava0+.05); for(int i=0;i<5;i++) Effects.Emit(At,FVector(Any(-1.2,1.2),Any(-1.2,1.2),Any(1.5,3.6)),FLinearColor(1.f,.46f,.10f,.95f),Mask::Drop,Any(.5,.8),.10,0.,1.f).bHot=true; if(FVector::Dist(At,Eye)<60.) Sounds.Play(KlankOf(TEXT("tocht_bel"),ESound::lava_tik),.16*(1.-FVector::Dist(At,Eye)/60.),0.,Any(.7,1.2)); } }
        if(R.FRand()<Dt*22.) { const auto Q=hol::Pool(Any(15.,52.),Any(-PI,PI)); Effects.Emit(FVector(Q.x,Q.y,hol::Lava0+.4),FVector(Any(-.4,.4),Any(-.4,.4),Any(1.2,2.8)),FLinearColor(1.f,Any(.35,.62),.12f,.9f),Mask::Glint,Any(3.,7.),Any(.05,.11),0.,-.02).bHot=true; }
        if(S.Heet>.05) for(int i=0;i<3;i++) if(R.FRand()<Dt*60.*S.Heet) Effects.Emit(FVector(hol::Cx+Any(-4.,4.),hol::Cy+Any(-4.,4.),hol::SchijfZ+Any(0.,2.)),FVector(Any(-1.,1.),Any(-1.,1.),Any(16.,34.)),FLinearColor(1.f,.90f,.80f,.35f),Mask::Smoke,Any(1.,2.2),1.4,2.6,-.2);
    }
    // Out of the crater comes the cloud that carries him.
    if(B.steenZ>190. || (T.on==tocht::Rit::Lift && B.liftZ>hol::KraterZ-12.)) for(int i=0;i<4;i++) if(R.FRand()<Dt*70.) Effects.Emit(FVector(hol::Cx+Any(-5.,5.),hol::Cy+Any(-5.,5.),hol::KraterZ+Any(6.,11.)),FVector(Any(-3.,3.),Any(-3.,3.),Any(10.,40.)),FLinearColor(1.f,.97f,.94f,.42f),Mask::Smoke2,Any(1.6,3.4),2.6,4.6,.4);
    // The steam he floats down on.
    if(T.on==tocht::Rit::Daal) for(int i=0;i<2;i++) if(R.FRand()<Dt*34.) Effects.Emit(FVector(B.liftX+Any(-1.8,1.8),B.liftY+Any(-1.8,1.8),B.liftZ-Any(1.,3.)),FVector(Any(-.6,.6),Any(-.6,.6),Any(-3.,2.)),FLinearColor(1.f,.96f,.92f,.30f),Mask::Smoke,Any(.8,1.6),.8,1.6,-.1);
    if(T.on==tocht::Rit::Trein && B.trein.v>7. && Binnen) for(double Kant:{-1.,1.}) if(R.FRand()<Dt*(B.trein.v-6.)*1.6) { const tocht::Punt P=B.InKar(2,-.6,.42*Kant,.02); Effects.Emit(Tot(P.at),Tot(P.ahead)*B.trein.v*.55+FVector(Any(-1.,1.),Any(-1.,1.),Any(.6,2.6)),FLinearColor(1.f,.72f,.25f,1.f),Mask::Glint,Any(.25,.5),.06,0.,1.f).bHot=true; }
}

void AIslandPilot::TochtGeluid(double Dt,bool Binnen,bool Zaal)
{
    using Zeg=tocht::Zeg; using N=ESound; using namespace tochtshow; (void)Dt;
    auto& S=*TochtShow; const auto& T=*Game.tocht; const Berg& B=T.berg; auto& R=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const auto Any=[&](double A,double Z) { return double(R.FRandRange(float(A),float(Z))); };
    const auto Luid=[&](const FVector& At,double Reach) { return FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/Reach,0.,1.)); };
    const auto Klinkt=[&](N Which,const FVector& At,double Gain,double Reach,double Rate=1.,double Late=0.) { if(Which==N::Count) return; const FVector To=At-Eye; const double Q=Gain*Luid(At,Reach); if(Q>.012) Sounds.Play(Which,Q,.75*FVector::DotProduct(To/FMath::Max(1.,To.Size()),Side),Rate,Late); };
    const auto Houdt=[&](N Which,const FVector& At,double Gain,double Reach,double Rate=1.) { const double Q=Gain*Luid(At,Reach); if(Which!=N::Count && Q>.01) Sounds.Hold(Which,Q,Rate); };
    static const N Kristal=KlankOf(TEXT("tocht_kristal"),N::lijn_noot);
    if(T.events-S.Heard>80 || T.events<S.Heard) S.Heard=FMath::Max(0,T.events-80);
    for(;S.Heard<T.events;++S.Heard) {
        const auto& E=T.ring[size_t(S.Heard%96)]; const FVector At(E.x,E.y,E.z); const double Var=Any(.96,1.05);
        switch(E.what) {
        case Zeg::Deur: Klinkt(KlankOf(TEXT("tocht_poort"),N::reus_kraak),At,.8,150.,.8); Toon(EToon::Stofring,At-FVector(0.,0.,3.4),2.2); break;
        case Zeg::DeurDicht: Klinkt(KlankOf(TEXT("tocht_poort"),N::reus_kraak),At,.5,120.,.95); break;
        case Zeg::Stap: Klinkt(N::blok_hout,At,.4,30.,Var); break;
        case Zeg::Vertrek: Klinkt(N::spoor_gong,At,.5,80.); Klinkt(N::spoor_wissel,At,.4,60.); break;
        case Zeg::Fluit: Klinkt(KlankOf(TEXT("tocht_fluit"),N::wagen_stoomfluitje),At,.5,160.,1.1); Toon(EToon::Pof,At+FVector(0.,0.,1.2),.6); break;
        case Zeg::Rem: Klinkt(N::schraap,At,.4,70.); break;
        case Zeg::Aankomst: Klinkt(N::spoor_gong,At,.45,80.,.85); Klinkt(N::spoor_stoom_sis,At,.4,60.); break;
        case Zeg::Ketting: Klinkt(N::coaster_clack,At,.16,50.,1.1*Var); break;
        case Zeg::Toon: Klinkt(Kristal,At,.42*E.size,E.who>=100?150.:70.,Toon_(E.toon)); if(E.size>1.) Toon(EToon::Glitter,At,.5); break;
        case Zeg::Echo: Klinkt(Kristal,At,.8,260.,.5*Toon_(E.toon)); Klinkt(Kristal,At,.45,260.,Toon_(E.toon),.09); Toon(EToon::Glitter,At,1.6); break;
        case Zeg::Gordijn: Klinkt(N::vuur_woesj,At,.6,120.,.7); break;
        case Zeg::Oog: Klinkt(N::dragon_puff,At,.5,90.,.85); break;
        case Zeg::Knipoog: Klinkt(N::ding,At,.35,70.,1.6); Toon(EToon::Glitter,At,.5); break;
        case Zeg::Spin: Toon(EToon::Hartjes,At+FVector(0.,0.,3.),1.); break;
        case Zeg::Haa: Klinkt(KlankOf(TEXT("tocht_haa"),N::dragon_puff),At,1.,220.,E.toon?.62:.72); break;
        case Zeg::Hatsjoe: { Klinkt(KlankOf(TEXT("tocht_hatsjoe"),N::dier_draak),At,1.,320.,.75); Klinkt(N::boom_big,At,.35,260.,1.2); Rumble=FMath::Max(Rumble,.35*Luid(At,140.)); FVector F,O; Assen(0.,F,O);
            for(int i=0;i<34;i++) Effects.Emit(At+FVector(0.,0.,.6),F*Any(9.,26.)+O*Any(-5.,5.)+FVector(0.,0.,Any(-1.,6.)),i%3?FLinearColor(1.f,.95f,.90f,.5f):FLinearColor(1.f,.7f,.3f,.8f),i%3?EIslandMask::Smoke:EIslandMask::Glint,Any(.7,1.8),.7,2.2,.5); break; }
        case Zeg::Stoom: Klinkt(N::rocket_roar,At,.35,180.,1.5); Klinkt(N::boost_whoosh,At,.8,220.,.8); Toon(EToon::Stofring,At,3.); break;
        case Zeg::Krater: Klinkt(N::vuur_knal_ver,At,.8,900.,.9); Klinkt(N::boost_whoosh,At,.8,400.); Toon(EToon::Pof,At,5.); Toon(EToon::Confetti,At+FVector(0.,0.,3.),2.4); break;
        case Zeg::Zweef: Klinkt(N::magic_sparkle,At,.6,120.); Klinkt(N::wind_gusts,At,.3,120.); break;
        case Zeg::Boing: Klinkt(N::boing,At,.6,70.,.85*Var); for(int i=0;i<12;i++) Effects.Emit(At,FVector(Any(-3.,3.),Any(-3.,3.),Any(3.,7.)),FLinearColor(1.f,.46f,.10f,.95f),EIslandMask::Drop,Any(.6,1.),.16,0.,1.f).bHot=true; break;
        case Zeg::Giechel: Klinkt(KlankOf(TEXT("tocht_giechel"),N::samen_giechel),At,.5,50.,1.35+.10*E.toon); break;
        case Zeg::Plop: Klinkt(KlankOf(TEXT("tocht_plop"),N::modderbel),At,.4,50.,1.1*Var); for(int i=0;i<7;i++) Effects.Emit(At,FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(2.,4.6)),FLinearColor(1.f,.5f,.12f,.95f),EIslandMask::Drop,Any(.5,.8),.09,0.,1.f).bHot=true; break;
        case Zeg::Aai: break;
        case Zeg::Blaas: Klinkt(N::dragon_puff,At,.9,120.,1.1); Klinkt(N::whoosh,At,.7,100.); Toon(EToon::Pof,At,2.4); break;
        case Zeg::Hop: Klinkt(N::pop,At,.25,30.,1.4*Var); break;
        case Zeg::Juich: Klinkt(N::kids_yay,At,.5,90.,Var); break;
        case Zeg::Klop: Klinkt(N::fanfare_hero,At,.30,80.); break;
        case Zeg::Neer: Klinkt(N::landing_thud,At,.6,90.,.7); Klinkt(N::spoor_stoom_sis,At,.5,70.); Toon(EToon::Stofring,At,2.); break;
        default: break;      // the journey after it: IslandTochtReisShow.cpp
        }
    }
    if(!Binnen && !Zaal) return;
    // What goes on: the deep hum of the lake, her snoring with her breath, purring when she was stroked, the wheels on the rails.
    const FVector Meer(hol::Cx,hol::Cy,hol::Lava0); Houdt(KlankOf(TEXT("tocht_meer"),N::volcano_rumble),Meer,.30,190.,.8);
    if(Zaal && B.nies<=0.) { const FVector Neus=Tot(Berg::Snuit()); const double Fase=FMath::Frac(T.klok/Berg::Ademt); if(Fase<S.Fase) { S.bSnurkt=false; } if(!S.bSnurkt && Fase>.02 && B.oog<.3) { S.bSnurkt=true; Klinkt(KlankOf(TEXT("tocht_snurk"),N::dragon_snore),Neus,.75,130.,.82); } S.Fase=Fase; if(B.spint>0.) Houdt(N::dragon_purr,Neus,.55*FMath::Min(1.,B.spint),90.,.8); }
    if(B.trein.v>.3) { const FVector At=Tot(B.InKar(1,0.,0.,.4).at); const double Vaart=FMath::Clamp(B.trein.v/16.,0.,1.); Houdt(KlankOf(TEXT("tocht_kar"),N::lijn_mijn),At,.22+.45*Vaart,90.,.75+.5*Vaart); if(T.on==tocht::Rit::Trein) Sounds.Hold(N::wind_fast,.30*Vaart*Vaart,.9); }
    if(T.on==tocht::Rit::Daal) Sounds.Hold(N::wind_gusts,.28,.9);
    if(T.on==tocht::Rit::Lift) { Sounds.Hold(N::boost_whoosh,.30,.8); Sounds.Hold(N::wind_fast,.10+.35*FMath::Clamp(B.liftV/45.,0.,1.),1.); }
}

// What E does here. nullptr: nothing of ours.
const TCHAR* AIslandPilot::TochtWords() const
{
    const auto& T=*Game.tocht;
    switch(T.Wat(Game)) {
    case tocht::Aanbod::Instappen: return TEXT("Instappen");
    case tocht::Aanbod::Uitstappen: return T.on!=tocht::Rit::Trein || T.berg.trein.v>2.?TEXT(""):TEXT("Uitstappen");
    case tocht::Aanbod::Aaien: return TEXT("Aaien");
    case tocht::Aanbod::Steen: return TEXT("Kriebelen!");
    case tocht::Aanbod::Vlot: return TEXT("Op het vlot!");
    case tocht::Aanbod::Bal: return TEXT("In de sneeuwbal!");
    case tocht::Aanbod::Pak: return TEXT("Vleugels om!");
    case tocht::Aanbod::Scherm: return TEXT("Zweven!");
    case tocht::Aanbod::Kanon: return TEXT("In het kanon!");
    case tocht::Aanbod::Touw: return TEXT("Aan het touw!");
    case tocht::Aanbod::Schommel: return TEXT("Schommelen!");
    case tocht::Aanbod::Klimmen: return TEXT("Klimmen!");
    case tocht::Aanbod::Kwal: return TEXT("Op de kwal!");
    case tocht::Aanbod::Kist: return TEXT("Openmaken!");
    case tocht::Aanbod::Springen: return TEXT("Springen!");
    default: return Game.tocht.Busy()?TEXT(""):nullptr;
    }
}

bool AIslandPilot::SeatInTocht(double Dt)
{
    if(!Game.tocht.Busy()) return false;
    if(!TochtShow) TochtShow=MakeShared<FTochtShow>(); const auto& T=*Game.tocht;
    const tocht::Zit Q=T.Zitten(); auto& S=*TochtShow; Cast2.Time+=Dt;
    if(T.on==tocht::Rit::Lift || T.on==tocht::Rit::Daal) {
        // On the stone and on the cloud he stands, floats and waves with both arms.
        S.Armen+=(1.-S.Armen)*(1.-FMath::Exp(-3.*Dt)); const double Los=T.on==tocht::Rit::Daal?.35:FMath::SmoothStep(hol::KraterZ+8.,hol::KraterZ+20.,T.berg.liftZ);
        FTransform At(FQuat(FVector::UpVector,T.berg.liftKoers)*FQuat(FVector::RightVector,.35*Los+.08*FMath::Sin(T.klok*3.)*Los),FVector(Q.at.x,Q.at.y,Q.at.z)*100.);
        SitHero(At,false,S.Armen,Dt); return true;
    }
    if(T.on==tocht::Rit::Vlieg && T.lucht.doek==tocht::Doek::Pak) {
        // Flying on his belly with both arms out; his figure is the one that sits, tipped over.
        S.Armen+=(1.-S.Armen)*(1.-FMath::Exp(-3.*Dt)); FTransform At(FRotationMatrix::MakeFromXZ(tochtshow::Tot(Q.ahead),tochtshow::Tot(Q.up)).ToQuat()*FQuat(FVector::RightVector,1.05*FMath::SmoothStep(.1,1.4,T.lucht.in)),tochtshow::Tot(Q.at)*100.); SitHero(At,false,S.Armen,Dt); return true;
    }
    if(T.on==tocht::Rit::Klim) {
        // Up the wall, hand over hand: he looks at it and his arms go up in turn.
        S.Armen=.55+.45*FMath::Sin(T.klok*7.)*(FMath::Abs(T.stuurt)>.1 || T.boom.greep<.6?1.:.2); FTransform At(FRotationMatrix::MakeFromXZ(tochtshow::Tot(Q.ahead),FVector::UpVector).ToQuat()*FQuat(FVector::ForwardVector,.10*FMath::Sin(T.klok*3.5)),(tochtshow::Tot(Q.at)+FVector(0.,0.,.62))*100.); SitHero(At,false,S.Armen,Dt); return true;
    }
    const bool Hoog=T.juich>0. || (T.on==tocht::Rit::Vlot && T.vlot.lucht) || (T.on==tocht::Rit::Bal && T.bal.lucht) || (T.on==tocht::Rit::Kogel && T.kanon.los) || T.on==tocht::Rit::Touw;
    S.Armen+=((Hoog?1.:0.)-S.Armen)*(1.-FMath::Exp(-6.*Dt));
    SitHero(FTransform(FRotationMatrix::MakeFromXZ(tochtshow::Tot(Q.ahead),tochtshow::Tot(Q.up)).ToQuat(),tochtshow::Tot(Q.at)*100.),false,S.Armen<.004?0.:S.Armen,Dt);
    return true;
}

// The picture while it carries him. It flows in from where the last one stood; afterwards the camera behind him takes over.
void AIslandPilot::TochtCamera(double Dt,const FTransform& Before,double Angle)
{
    if(!TochtShow) TochtShow=MakeShared<FTochtShow>();
    auto& S=*TochtShow; const auto& T=*Game.tocht; const bool Fresh=!S.bRiding || S.Rit!=T.ritten;
    if(Fresh) { S.bRiding=true; S.Rit=T.ritten; S.In=0.; S.From=Before.GetLocation(); S.FromTurn=Before.GetRotation(); S.FromFov=Angle; S.HandX=Chase.handX; S.HandY=Chase.handY; }
    S.Beeld.Step(Game,T,Chase.handX-S.HandX,Chase.handY-S.HandY,Dt,Fresh); S.HandX=Chase.handX; S.HandY=Chase.handY;
    S.In=FMath::Min(1.,S.In+Dt/1.3); const double E=S.In*S.In*S.In*(S.In*(S.In*6.-15.)+10.);
    const FQuat Turn=FRotator(FMath::RadiansToDegrees(S.Beeld.pitch),FMath::RadiansToDegrees(S.Beeld.yaw),0.).Quaternion();
    Camera->SetWorldLocationAndRotation(FMath::Lerp(S.From,FVector(S.Beeld.x,S.Beeld.y,S.Beeld.z)*100.,E),FQuat::Slerp(S.FromTurn,Turn,E));
    Camera->SetFieldOfView(float(FMath::Lerp(S.FromFov,S.Beeld.fov,E)));
    Camera->PostProcessSettings.MotionBlurAmount=float(.08+.10*FMath::SmoothStep(6.,26.,T.on==tocht::Rit::Trein?T.berg.trein.v:T.on==tocht::Rit::Lift || T.on==tocht::Rit::Daal?T.berg.liftV:T.on==tocht::Rit::Vlieg || T.on==tocht::Rit::Vogel?T.lucht.v*.4:T.on==tocht::Rit::Vlot?T.vlot.v:8.));
    ViewYaw=S.Beeld.yaw; ViewPitch=FMath::Clamp(S.Beeld.pitch,-.5,.2);
    const tocht::Zit Q=T.Zitten(); PerchCamera({400+T.ritten,{Q.at.x,Q.at.y,Q.at.z},{Q.ahead.x,Q.ahead.y,Q.ahead.z},{Q.up.x,Q.up.y,Q.up.z}},0,Dt);
}
void AIslandPilot::TochtUit() { if(TochtShow && (!Game.tocht.Busy() || bPhoto)) TochtShow->bRiding=false; }
