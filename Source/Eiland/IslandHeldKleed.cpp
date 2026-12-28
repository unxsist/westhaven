// The three suits as he wears them: his clothes in it (Tools/hero/pak.py), the pieces that follow one bone (goggles, mask, lantern, and the enamel of the iron suit), the colours
// he chose, and how a suit comes on: thread that winds itself round him, a bud that opens, fifteen pieces that fly to him. Everything here is our own drawing.
#include "IslandGame.h"
#include "IslandHeldKern.h"
#include "IslandHeldShow.h"
#include "IslandHero.inl"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)
using namespace island;
using held::Pak; using held::Doet;

namespace heldkleed
{
using F=FHeldShow;
FLinearColor Verf(uint32 C) { return FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C))); }
#define PAK(N) TEXT("/Game/Generated/Hero/Meshes/SM_pak_" N ".SM_pak_" N)
const FVector3f Laag(-95.f,-95.f,-30.f),Hoog(95.f,95.f,175.f);
const FLinearColor Wit(1.f,1.f,1.f,1.f);
// His clothes in it: a body without a head, and what is on his head. HideHair 3: nothing of his hair comes out.
const IslandHero::FPart Lijf[3]={{TEXT("spinner"),TEXT("Spinner"),PAK("spinner"),Laag,Hoog,0.f,{Wit,Wit,Wit,Wit}},{TEXT("uil"),TEXT("Nachtuil"),PAK("uil"),Laag,Hoog,0.f,{Wit,Wit,Wit,Wit}},{TEXT("ijzer"),TEXT("IJzerpak"),PAK("ijzer"),Laag,Hoog,0.f,{Wit,Wit,Wit,Wit}}};
const IslandHero::FPart Hoofddeksel[3]={{TEXT("muts"),TEXT(""),PAK("muts"),Laag,Hoog,3.f,{Wit,Wit,Wit,Wit}},{TEXT("kap"),TEXT(""),PAK("kap"),Laag,Hoog,3.f,{Wit,Wit,Wit,Wit}},{TEXT(""),TEXT(""),nullptr,Laag,Hoog,0.f,{Wit,Wit,Wit,Wit}}};
// The pieces. Beurt: when it comes flying in the show of the iron suit (Kern::Stuk). Klep: it goes up over his forehead when he is calm.
struct FWat { const TCHAR* Mesh; int Pak; F::EBot Bot; int Beurt; bool bKlep; int Hoeveel; };
constexpr FWat Stukken[]={
    {PAK("bril"),1,F::Hoofd,-1,true,1},{PAK("masker"),2,F::Hoofd,-1,true,1},{PAK("lamp"),2,F::Bekken,-1,false,1},
    {PAK("laarsl"),3,F::VoetL,0,false,1},{PAK("laarsr"),3,F::VoetR,1,false,1},{PAK("scheenl"),3,F::ScheenL,2,false,1},{PAK("scheenr"),3,F::ScheenR,3,false,1},{PAK("riem"),3,F::Bekken,4,false,1},
    {PAK("borst"),3,F::Borst,5,false,1},{PAK("ketel"),3,F::Borst,6,false,1},{PAK("rotor"),3,F::Borst,6,false,2},{PAK("schouderl"),3,F::ArmL,7,false,1},{PAK("schouderr"),3,F::ArmR,8,false,1},
    {PAK("arml"),3,F::OnderL,9,false,1},{PAK("armr"),3,F::OnderR,10,false,1},{PAK("handl"),3,F::HandL,11,false,1},{PAK("handr"),3,F::HandR,12,false,1},{PAK("helm"),3,F::Hoofd,13,false,1},{PAK("vizier"),3,F::Hoofd,14,true,1}};
static_assert(UE_ARRAY_COUNT(Stukken)<=F::StukCount);
#undef PAK
const FVector Oren(0.,.2,115.1);                       // the axis through his ears that mask, goggles and window turn on (pak.AS); centimetres in his own space
const FTransform Wieken[2]={FTransform(FQuat::FindBetweenNormals(FVector::UpVector,FVector(-.136,.194,.971).GetSafeNormal()),FVector(9.8,-15.87,83.6)),FTransform(FQuat::FindBetweenNormals(FVector::UpVector,FVector(.136,.194,.971).GetSafeNormal()),FVector(-9.8,-15.87,83.6))};      // pak.turbine
const FVector Vlam(14.8,-3.,55.6);                     // the flame of the lantern (pak.lampplek)
constexpr double Wissel[4]={0.,.74,.62,.10};           // so long after he took it he has it on: then the thread or the bud hides him, and the first piece of iron is on its way
const FTransform Weg(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
// Six sets of colours for each: most of it, what stands out, hands feet and metal, and the thread. None of them are anybody else's.
struct FKleur { uint32 A,B,C,Lijn; };
constexpr FKleur Kleuren[3][6]={
    {{0x1fa6a0,0xf28c28,0x3b2a55,0xffe2a8},{0xf5b82e,0x2e6f8e,0x5a3a2a,0xfff3d6},{0x7ac143,0xf4f0e2,0x2f5d3a,0xfff7c9},{0xf08bb4,0x6a3fa0,0x3d2a66,0xffe9f4},{0xf3efe4,0x3f9ad6,0x24476e,0xbfe6ff},{0x8a5bd6,0xffd23f,0x2b3170,0xfff0a8}},
    {{0x4a3a78,0xe9d3a6,0xc8743a,0xc8743a},{0x2d5b58,0xf0dcae,0x9a5b34,0xc99055},{0x7a3b52,0xf3d9c4,0x4b3b5c,0xd9a27a},{0x5d6b7d,0xf4efe2,0xd98a3a,0xe0a765},{0x3f6b3a,0xf1e3a4,0x7b4a2b,0xb98652},{0x3a78a8,0xfbf4e4,0xe07b4a,0xf0b184}},
    {{0xdfe8e4,0x2f7fb8,0xc9803c,0xffffff},{0xf2e3b8,0x2f8f6a,0xb8693a,0xffffff},{0xa9d8ea,0xf4f4ee,0xe08a3c,0xffffff},{0x8fcf9a,0x2c4f7c,0xd9a35a,0xffffff},{0xf6b6c8,0x7a4fb0,0xd8d3de,0xffffff},{0x5b6f8c,0xf6a13a,0xe7e2d4,0xffffff}}};
FVector Mtr(const held::V& A) { return FVector(A.x,A.y,A.z); }
}
using namespace heldkleed;

FLinearColor AIslandPilot::HeldVerf(int Which,int Set,int Part) { static_assert(UE_ARRAY_COUNT(Kleuren[0])==HeldKleuren); const auto& K=Kleuren[FMath::Clamp(Which,1,3)-1][FMath::Clamp(Set,0,HeldKleuren-1)]; return Verf(Part==0?K.A:Part==1?K.B:Part==2?K.C:K.Lijn); }

// Which suit he has on for the eye: in the dressing room the one he points at, on the island the one he took, from the moment the show hides him.
int AIslandPilot::HeldMark() const
{
    if(bDress) return Wardrobe.Pak;
    const int P=int(Game.heldpak.pak); const auto* K=Game.heldpak.operator->(); return P && K && K->aan>=Wissel[P]?P:0;
}
// Everything his clothes hang on: which suit, which colours, and whether the helmet has shut over his hair.
int AIslandPilot::HeldStaat() const
{
    const int P=HeldMark(); if(!P) return 0; const auto* K=Game.heldpak.operator->(); const bool bHelm=P==3 && (bDress || !K || held::Kern::Sluit(K->aan,13)>=1.);
    return P|HeldKeus.Kleur[P-1]<<4|int(bHelm)<<8;
}
// What he wears in a suit instead of his own clothes; his own choice in the save never hears of it.
bool AIslandPilot::HeldKleed(Look& L) const { if(!HeldMark()) return false; L.hat=0; L.hatTint=0; return true; }
// Staat: which suit, which colours, and whether the helmet is on (HeldStaat, and HeldVan for a friend).
const void* AIslandPilot::HeldPart(int Staat,int Piece) { const int P=Staat&15; return !P || Piece<1?nullptr:Piece==1?&Lijf[P-1]:&Hoofddeksel[P-1]; }
float AIslandPilot::HeldHaarVan(int Staat) { return (Staat&15)<3 || (Staat>>8&1)?3.f:0.f; }
void AIslandPilot::HeldTint(int Staat,int Piece,FLinearColor* Tint) { if(const int P=Staat&15; P && Piece>=1) for(int k=0;k<3;k++) Tint[k]=HeldVerf(P,Staat>>4&15,k); }
const void* AIslandPilot::HeldPart(int Piece) const { return HeldPart(HeldStaat(),Piece); }
float AIslandPilot::HeldHaar(float Else) const { const int P=HeldStaat(); return P?HeldHaarVan(P):Else; }
void AIslandPilot::HeldTint(int Piece,FLinearColor* Tint) const { HeldTint(HeldStaat(),Piece,Tint); }

// The pieces that do not bend: each goes with its bone, and in the show each flies to it.
void AIslandPilot::HeldStukken(const FHeldWie& Hij,FHeldShow& S,double Dt)
{
    const int Mark=Hij.Mark; if(Hij.Pak!=S.Had) { if(!Hij.Pak && S.Had) { S.Uit=S.Had; S.UitAge=0.; } S.Had=Hij.Pak; S.Klikt=0; } if(Hij.Pak) S.Set=Hij.Set;
    if(Mark==3 && !S.bWarm && Hij.Aan<1. && !Hij.bSpiegel) Toon(EToon::Pof,Hij.Was.GetLocation()*.01+FVector(0.,0.,.8),1.1);      // a puff, and he stands there in the blue padding
    S.bWarm=Mark==3;
    const FTransform Hier=Hij.Was; const bool bThere=Mark && Hij.Lijf && Hij.Lijf[1] && !bGarage && !Hij.bGarage;
    // His mask is down while he does something, and up on his forehead as soon as he stands or strolls: then he looks at you himself.
    S.Rust=Hij.bDoet && !Hij.bSpiegel?0.:S.Rust+Dt;
    const double Wil=Hij.bSpiegel?FMath::Fmod(Wardrobe.Time,9.)<4.5?0.:1.:S.Rust>1.5?1.:0.; S.KlepV+=((Wil-S.Klep)*170.-S.KlepV*19.)*FMath::Min(Dt,.033); S.Klep=FMath::Clamp(S.Klep+S.KlepV*FMath::Min(Dt,.033),-.06,1.06);
    const double Duwt=Mark==3 && Hij.bBusy?FMath::Clamp(.45+Hij.V.Size()/40.,0.,1.4):Mark==3?.06:0.; S.WiekV+=(Duwt*44.-S.WiekV)*(1.-FMath::Exp(-Dt*(Duwt>S.WiekV/44.?5.:1.6))); S.Wiek=FMath::Fmod(S.Wiek+S.WiekV*Dt,2.*PI);
    for(int i=0;i<int(UE_ARRAY_COUNT(Stukken));i++) {
        const auto& W=Stukken[i]; auto& One=S.Stuk[i]; const bool bMijn=bThere && W.Pak==Mark && !(W.Beurt==6 && Hij.bZit);      // the kettle on his back does not fit in a seat
        if(!bMijn && !One.bThere) continue;
        if(!One.bTried) {
            One.bTried=true; One.Body=CastMesh(W.Mesh,W.Hoeveel,20000.f); if(!One.Body) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH %s"),W.Mesh); continue; }
            One.Mid=One.Body->GetStaticMesh()->GetBoundingBox().GetCenter(); One.Was.Init(Weg,W.Hoeveel);
            for(int m=0;m<One.Body->GetNumMaterials();m++) One.Body->CreateDynamicMaterialInstance(m);
            const float Rij[7]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f}; for(int n=0;n<W.Hoeveel;n++) for(int c=0;c<7;c++) One.Body->SetCustomDataValue(n,c,Rij[c],false);
            One.Body->MarkRenderStateDirty();
        }
        if(!One.Body) continue;
        if(!bMijn) { One.bThere=false; One.Body->SetVisibility(false); continue; }
        const int Set=Hij.Set;
        if(One.Verf!=Set) {
            One.Verf=Set; static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC")};
            for(int m=0;m<One.Body->GetNumMaterials();m++) if(auto* Kleur=::Cast<UMaterialInstanceDynamic>(One.Body->GetMaterial(m))) {
                for(int k=0;k<3;k++) Kleur->SetVectorParameterValue(Slots[k],HeldVerf(W.Pak,Set,k));
                // The glass: warm for the climber and the owl, sea for the kettle. His own eyes stay to be seen behind it.
                Kleur->SetVectorParameterValue(TEXT("GlassTint"),W.Pak==1?FLinearColor(1.f,.62f,.22f):W.Pak==2?FLinearColor(1.f,.70f,.24f):FLinearColor(.30f,.62f,.80f)); Kleur->SetScalarParameterValue(TEXT("Opacity"),W.Pak==3?.24f:.20f);
            }
        }
        FTransform Bot; if(!HeldBot(int(W.Bot),Bot,Hij.Wie)) { One.Body->SetVisibility(false); One.bThere=false; continue; }
        // As he is seen, so are these: not before his own eyes, but in a mirror they are there.
        auto* Als=Hij.Lijf[W.Bot==F::Hoofd?0:1]; const bool bSee=Als && Als->IsVisible();
        if(One.Body->bVisibleInSceneCaptureOnly!=Als->bVisibleInSceneCaptureOnly) One.Body->SetVisibleInSceneCaptureOnly(Als->bVisibleInSceneCaptureOnly);
        if(One.Body->bHiddenInGame!=Als->bHiddenInGame) { One.Body->SetCastHiddenShadow(Als->bHiddenInGame); One.Body->SetHiddenInGame(Als->bHiddenInGame); }
        const double Dicht=W.Beurt<0 || Hij.bSpiegel?1.:held::Kern::Sluit(Hij.Aan,W.Beurt); TArray<FTransform> Nu; Nu.Reserve(W.Hoeveel);
        for(int n=0;n<W.Hoeveel;n++) {
            FTransform Eigen=FTransform::Identity;
            if(W.bKlep && Dicht>=1.) {
                const double Op=S.Klep*(W.Pak==1?.80:W.Pak==2?1.02:1.30); const double Uit=1.+(W.Pak==3?0.:.055*FMath::Sin(PI*FMath::Clamp(S.Klep,0.,1.))+.030*S.Klep);      // it swings clear of the edge of his hood on its way
                Eigen=FTransform(FQuat::Identity,-Oren)*FTransform(FQuat(FVector::ForwardVector,Op),Oren,FVector(1.,Uit,Uit));
            }
            if(W.Hoeveel==2) Eigen=FTransform(FQuat(FVector::UpVector,n?-S.Wiek:S.Wiek))*Wieken[n];
            FTransform Op=Eigen*Bot*Hier;
            if(Dicht<1.) {
                // From all around him, on a bow that winds in: it turns over and over, and the last bit it snaps.
                const double Ver=1.-Dicht,Hoek=W.Beurt*2.4+Ver*3.2; const FVector Hart=Op.TransformPosition(W.Hoeveel==2?FVector::ZeroVector:One.Mid);
                const FVector Los=FVector(FMath::Cos(Hoek),FMath::Sin(Hoek),0.)*(760.*FMath::Pow(Ver,1.35))+FVector(0.,0.,330.*FMath::Sin(PI*FMath::Min(1.,Ver*1.1))+(W.Beurt%3)*70.*Ver);
                const FQuat Draai=FQuat(FVector(FMath::Sin(W.Beurt*1.7),FMath::Cos(W.Beurt*2.3),.6).GetSafeNormal(),Ver*Ver*9.);
                const double Groot=Hij.Aan<.1*W.Beurt?.0001:FMath::SmoothStep(0.,.22,Dicht)*.9+.1; Op=Op*FTransform(-Hart)*FTransform(Draai,FVector::ZeroVector,FVector(Groot))*FTransform(Hart+Los);
            }
            Nu.Add(Op);
        }
        const bool bVers=!One.bThere || FVector::DistSquared(One.Was[0].GetLocation(),Nu[0].GetLocation())>FMath::Square(700.); if(bVers) One.Was=Nu;
        One.Body->BatchUpdateInstancesTransforms(0,Nu,One.Was,true,false,false); One.Was=Nu; if(One.Body->IsVisible()!=bSee) One.Body->SetVisibility(bSee); One.bThere=true;
    }
    HeldLantaarn(Hij,S,Dt,bThere && Mark==2 && !Hij.bSpiegel);
}

// The lantern of the owl: in the dark, and in every cave, warm light lies round him.
void AIslandPilot::HeldLantaarn(const FHeldWie& Hij,FHeldShow& S,double Dt,bool bOp)
{
    const double Wil=bOp?held::Kern::Licht(Game,{Hij.At.X,Hij.At.Y,Hij.At.Z},Hij.Aan):0.; S.Licht+=(Wil-S.Licht)*(1.-FMath::Exp(-Dt*2.2));
    if(S.Licht<.01) { for(auto* L:{S.Lamp,S.Gloed}) if(L && L->IsVisible()) L->SetVisibility(false); return; }
    const auto Maak=[&](UPointLightComponent*& L,double Reik,double Bron) {
        if(L) return; L=NewObject<UPointLightComponent>(this); L->SetupAttachment(GetRootComponent()); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f);
        L->SetCastShadows(false); L->SetAttenuationRadius(float(Reik)); L->SetSourceRadius(float(Bron)); L->SetSpecularScale(.25f); L->SetLightColor(FLinearColor(1.f,.66f,.33f)); L->RegisterComponent();
    };
    Maak(S.Lamp,1500.,8.); Maak(S.Gloed,5200.,140.);
    FTransform Bot; const FVector Me=Hij.At*100.; const FVector Vuur=HeldBot(F::Bekken,Bot,Hij.Wie)?(Bot*Hij.Was).TransformPosition(Vlam):Me+FVector(0.,0.,60.);
    const double Exp=FMath::Pow(2.,-double(Camera->PostProcessSettings.AutoExposureBias)),Flakker=1.+.05*FMath::Sin(Game.time*9.1)+.03*FMath::Sin(Game.time*23.7);
    S.Lamp->SetWorldLocation(Vuur+FVector(0.,0.,6.)); S.Lamp->SetIntensity(float(IslandTune(TEXT("heldlamp"),5.)*S.Licht*Flakker*Exp)); S.Gloed->SetWorldLocation(Me+FVector(0.,0.,340.)); S.Gloed->SetIntensity(float(IslandTune(TEXT("heldgloed"),26.)*S.Licht*Exp));
    for(auto* L:{S.Lamp,S.Gloed}) if(!L->IsVisible()) L->SetVisibility(true);
}

// How a suit comes on and goes off, for as long as that takes. He walks on meanwhile: it goes with him.
void AIslandPilot::HeldVertoon(const FHeldWie& Hij,FHeldShow& S,double Dt,TFunctionRef<void(int,const FTransform&,const FLinearColor&)> Zet,TFunctionRef<void(const FVector*,int,double,const FLinearColor&)> Lijn)
{
    const int P=Hij.Pak; S.UitAge+=Dt;
    const FVector Voet=Hij.Was.GetLocation()*.01; const double Aan=Hij.Aan; auto& R=Effects.Random; const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    // 1: thread winds itself round him from his feet up, as if he were the reel; at the top it flies off, and there he is.
    const auto Klos=[&](int Which,double Tot,double Van,double Los) {
        const FLinearColor Kleur=HeldVerf(Which,S.Set,3),Tweede=HeldVerf(Which,S.Set,1); constexpr int N=57; FVector Pt[N];
        for(int k=0;k<2;k++) {
            for(int i=0;i<N;i++) {
                const double W=double(i)/(N-1),H=Van+(Tot-Van)*W,Hoek=H*8.*2.*PI+k*PI+Game.time*3.,Buik=.24+.10*FMath::Sin(PI*FMath::Clamp(H*1.02,0.,1.))+Los*(.5+1.6*H); Pt[i]=Voet+FVector(FMath::Cos(Hoek)*Buik,FMath::Sin(Hoek)*Buik,.05+1.42*H+Los*.8*H);
            }
            Lijn(Pt,N,7.2*(1.-Los),k?Tweede:Kleur);
        }
    };
    if(P==1 && Aan<1.35) { const double Op=FMath::SmoothStep(0.,.70,Aan),Los=FMath::SmoothStep(.84,1.35,Aan); if(Los<.98) Klos(1,Op,FMath::SmoothStep(.95,1.4,Aan)*.6,Los); }
    // 2: a bud of six night-blue leaves comes up round him, shuts over his head, and opens.
    if(P==2 && Aan<1.75) {
        const double Op=FMath::SmoothStep(0.,.50,Aan),T=FMath::Clamp((Aan-.72)/.62,0.,1.),Open=1.-FMath::Pow(1.-T,2.2)*FMath::Cos(T*5.),Weg_=FMath::SmoothStep(1.35,1.75,Aan); const FLinearColor Kleur=HeldVerf(2,S.Set,0);
        for(int i=0;i<6;i++) { const double Hoek=i*PI/3.+Hij.H.koers; Zet(F::Blad,FTransform(FQuat(FVector::UpVector,Hoek)*FQuat(FVector::RightVector,-.02+1.52*Open),(Voet+FVector(FMath::Cos(Hoek),FMath::Sin(Hoek),0.)*(.10+.12*Open)+FVector(0.,0.,.03))*100.,FVector(FMath::Max(.02,Op*(1.-Weg_)))),i&1?Kleur:Kleur*.82f); }
        if(Aan>.72 && Aan<1.1 && R.FRand()<Dt*60.) Toon(EToon::Glitter,Voet+FVector(Any(-.6,.6),Any(-.6,.6),Any(.4,1.5)),.6);
    }
    // 3: every piece that shuts gives a puff of steam; when the last one is on, the kettle whistles.
    if(P==3) { int Vast=0; for(int i=0;i<held::Kern::Stukken;i++) Vast+=held::Kern::Sluit(Aan,i)>=1.; if(Aan>3.) S.Klikt=Vast; if(Vast<S.Klikt) S.Klikt=Vast; for(;S.Klikt<Vast;S.Klikt++) {
        Toon(EToon::Vonken,Voet+FVector(Any(-.3,.3),Any(-.3,.3),.1+1.2*S.Klikt/15.),.28); if(Hij.Wie<0) Rumble=FMath::Max(Rumble,.10); else HeldKlinkt(ESound::metal_clank,Voet,.4,50.,1.2+.04*S.Klikt);
        if(S.Klikt==14) for(int i=0;i<12;i++) Effects.Emit(Voet+FVector(0.,0.,1.46),FVector(Any(-.5,.5),Any(-.5,.5),Any(1.6,3.4)),FLinearColor(1.f,1.f,1.f,.62f),EIslandMask::Smoke,float(Any(.6,1.1)),.07f,.42f,0.f); }
    }
    // Off again: the same, quick and the other way round.
    if(S.UitAge<.5 && P==0) { if(S.Uit==1) Klos(1,1.,0.,FMath::SmoothStep(0.,.5,S.UitAge)); else if(S.UitAge<=Dt) Toon(S.Uit==2?EToon::Veren:EToon::Pof,Voet+FVector(0.,0.,.8),1.2); }
}

// ---- The cupboard in his dressing room (Tools/held/modellen.py, kast and pop): the three suits on wooden dolls, in the colours he gave them. The one he has on is not there. They also stand
// in the three glass tubes of his secret room, and the owl with its cape on the round foot by the window (Tools/house/secret.py and upstairs.py make the tubes and the foot).
struct FHeldPoppen { struct FDeel { UInstancedStaticMeshComponent* Body=nullptr; bool bVerft=false; }; TArray<FDeel> Delen[3]; int Verf[3]={-1,-1,-1}; bool bZien[3]={true,true,true}; };
namespace heldkast { constexpr double X=1.36,Y=16.29,Z=5.; }              // in his house (Tools/house/plan.py): its back against the east wall, beside the door

void AIslandPilot::HeldPoppen()
{
    using namespace heldkast; const Pose& P=Game.Player();
    if(!Poppen) {
        if(!Game.spots.size() || (!bWaking && FMath::Square(P.x-HomeX-X)+FMath::Square(P.y-HomeY-Y)>120.*120.)) return;
        Poppen=MakeShared<FHeldPoppen>(); auto& S=*Poppen; const FVector Hier(HomeX+X,HomeY+Y,HomeZ+Z);
        const auto Maak=[&](const TCHAR* Mesh,const TArray<FTransform>& At,float Row,bool bVerft) {
            auto* Body=CastMesh(Mesh,At.Num(),4500.f); if(!Body) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH %s"),Mesh); return FHeldPoppen::FDeel{}; }
            const float Rij[7]={.3f,1.f,Row,Row,Row,Row,0.f}; for(int n=0;n<At.Num();n++) for(int c=0;c<7;c++) Body->SetCustomDataValue(n,c,Rij[c],false);
            if(bVerft) for(int m=0;m<Body->GetNumMaterials();m++) Body->CreateDynamicMaterialInstance(m);
            Body->BatchUpdateInstancesTransforms(0,At,At,true,true,true); Body->SetVisibility(true); return FHeldPoppen::FDeel{Body,bVerft};
        };
        // It looks to the west. The dolls stand in the niches, a hand from the back.
        const FTransform Kast(FQuat(FVector::UpVector,PI),Hier*100.); TArray<FTransform> Bot; HeldPopStand(Bot); TArray<FTransform> Voet; const FVector Huis(HomeX,HomeY,HomeZ+Z); const float Rust=float(IslandHero::Clips[int(IslandHero::EClip::Idle)].First+8);
        for(int k=0;k<3;k++) {
            TArray<FTransform> Hier1={FTransform(FQuat::Identity,FVector(.33,(k-1)*.667,.06)*100.)*Kast,FTransform(FQuat(FVector::UpVector,PI+(k-1)*-.25),(Huis+FVector(-6.40,-10.1-2.3*k,.13))*100.)};
            if(k==1) Hier1.Add(FTransform(FQuat(FVector::UpVector,-.5),(Huis+FVector(-4.85,21.2,.036))*100.));
            TArray<FTransform> Pop; for(const FTransform& Een:Hier1) Pop.Add(FTransform(FQuat(FVector::UpVector,-PI*.5+(k-1)*-.12),FVector(-1.,0.,4.))*Een);
            Voet.Append(Hier1); S.Delen[k].Add(Maak(Lijf[k].Mesh,Pop,Rust,true)); if(Hoofddeksel[k].Mesh) S.Delen[k].Add(Maak(Hoofddeksel[k].Mesh,Pop,Rust,true));
            for(const auto& W:Stukken) if(W.Pak==k+1) { TArray<FTransform> At; for(const FTransform& Een:Pop) for(int n=0;n<W.Hoeveel;n++) At.Add((W.Hoeveel==2?Wieken[n]:FTransform::Identity)*Bot[int(W.Bot)]*Een); S.Delen[k].Add(Maak(W.Mesh,At,-1.f,true)); }
        }
        Maak(TEXT("/Game/Island/Held/SM_HeldKast.SM_HeldKast"),{Kast},-1.f,false); Maak(TEXT("/Game/Island/Held/SM_HeldPop.SM_HeldPop"),Voet,-1.f,false);
        Game.walls.push_back({Hier.X-.31,Hier.Y,.31,1.,Hier.Z+2.21,Hier.Z-.1}); Game.spots.push_back({"pakken",Hier.X-1.35,Hier.Y,Hier.Z,0.,1.05});
    }
    auto& S=*Poppen; const int Aan=bDress?0:HeldMark();
    for(int k=0;k<3;k++) {
        const bool bZie=Aan!=k+1; const int Set=HeldKeus.Kleur[k]; if(bZie!=S.bZien[k]) { S.bZien[k]=bZie; for(auto& D:S.Delen[k]) if(D.Body) D.Body->SetVisibility(bZie); }
        if(Set==S.Verf[k]) continue; S.Verf[k]=Set; static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC")};
        for(auto& D:S.Delen[k]) if(D.Body) for(int m=0;m<D.Body->GetNumMaterials();m++) if(auto* Kleur=::Cast<UMaterialInstanceDynamic>(D.Body->GetMaterial(m))) {
            for(int c=0;c<3;c++) Kleur->SetVectorParameterValue(Slots[c],HeldVerf(k+1,Set,c));
            Kleur->SetVectorParameterValue(TEXT("GlassTint"),k==0?FLinearColor(1.f,.62f,.22f):k==1?FLinearColor(1.f,.70f,.24f):FLinearColor(.30f,.62f,.80f)); Kleur->SetScalarParameterValue(TEXT("Opacity"),k==2?.24f:.20f);
        }
    }
}
