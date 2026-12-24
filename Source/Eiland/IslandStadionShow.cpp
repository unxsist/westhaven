// The teams of the stadium as they are drawn, and what is heard and thrown about when something happens.
#include "IslandStadionShow.h"
#include "IslandStir.h"
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"
#include "IslandStadionSpelers.inl"

using namespace island;

namespace plekshow { void Write(FCanvas& Canvas,UTexture2D* Letters,const FString& Words,double X,double Y,double Size,const FLinearColor& Tint,double Most); }      // IslandPlek.cpp
namespace stadionshow
{
using IslandSpelers::EPas;
using Doe=voetbal::Do;
constexpr int Field=8;                                 // faces on the field; after them the goalkeeper and his sister
// Which face: everybody on the field differs from his neighbours, and the names on the backs (Tools/stadion/ruggen.py) belong to the faces.
int FaceOf(int Man)
{
    static const int Other[]={9,7,0,1,2,3,4,5};
    return Man<voetbal::Eleven?(Man==0?8:Man-1):Other[Man-voetbal::Eleven];
}
const IslandSpelers::FRows& Row(int Pas) { return IslandSpelers::Rows[FMath::Clamp(Pas,0,int(EPas::Count)-1)]; }
double Stride(int Pas) { const auto& R=Row(Pas); return FMath::Max(.2,double(R.Speed)*R.Frames/30.); }
float RowAt(int Pas,double Frame)
{
    const auto& R=Row(Pas); const double F=FMath::Max(0.,Frame);
    return R.First+float(R.Loop?FMath::Fmod(F,double(R.Frames)):FMath::Min(F,double(R.Frames-1)));
}
FLinearColor Tone(uint32 C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
bool Gait(int Pas) { return Pas==int(EPas::Loop) || Pas==int(EPas::Draf) || Pas==int(EPas::Sprint) || Pas==int(EPas::Achteruit); }
}
using namespace stadionshow;

const TCHAR* FStadionShow::Shirt() { return TEXT("/Game/Stadion/Meshes/SM_o_shirt.SM_o_shirt"); }

// Black and white against another two colours in every match: always easy to tell apart, also in the dusk and on a small half of the screen.
FLinearColor FStadionShow::Colour(int Team,int Kit,int Which)
{
    static const uint32 Away[][2]={{0xf06a12,0x16306e},{0xc9181e,0xf4f1ea},{0x1c5fc8,0xf6d21c},{0x15803c,0xf4f1ea},{0xf2c611,0x141416},{0x7a2fa8,0xf4f1ea}};
    if(Team==0) return Which?Tone(0xf2f1ee):Tone(0x141416);
    return Tone(Away[FMath::Abs(Kit)%int(UE_ARRAY_COUNT(Away))][Which]);
}

void FStadionShow::MakeTeam(FTeam& Team,bool bFilm,bool bSome)
{
    Team.bSome=bSome;
    constexpr int Kinds=int(UE_ARRAY_COUNT(IslandSpelers::Kinds));
    Team.Lines.SetNum(Kinds);
    for(int i=0;i<voetbal::Men;i++) if(!bSome || (i>0 && i<5) || (i>voetbal::Eleven+1 && i<voetbal::Eleven+6)) Team.Lines[FMath::Min(FaceOf(i),Kinds-1)].Who.Add(i);
    for(int k=0;k<Kinds;k++) {
        FLine& L=Team.Lines[k];
        if(!L.Who.Num()) continue;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,IslandSpelers::Kinds[k].Mesh,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),IslandSpelers::Kinds[k].Mesh); bMissing=true; continue; }
        auto* Body=NewObject<UInstancedStaticMeshComponent>(&Pawn);
        Body->SetupAttachment(Pawn.GetRootComponent());
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh);
        Body->SetHasPerInstancePrevTransforms(true);
        Body->SetNumCustomDataFloats(Floats);
        Body->SetCullDistances(bFilm?0:24000,bFilm?0:27000);
        Body->bAffectDistanceFieldLighting=false;
        Body->SetAffectDynamicIndirectLighting(false);
        if(bFilm) { Body->SetCastShadow(false); Body->bVisibleInSceneCaptureOnly=true; }
        L.Now.Init(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001)),L.Who.Num());
        L.Before=L.Now; L.Rows.SetNumZeroed(L.Who.Num()*Floats);
        Body->AddInstances(L.Now,false,true,false);
        Body->RegisterComponent();
        Body->SetVisibility(false);
        L.Body=Body;
    }
}

void FStadionShow::Raise()
{
    bReady=true;
    MakeTeam(Live,false);
    const auto One=[&](const TCHAR* Path) {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),Path); return static_cast<UInstancedStaticMeshComponent*>(nullptr); }
        auto* Body=NewObject<UInstancedStaticMeshComponent>(&Pawn);
        Body->SetupAttachment(Pawn.GetRootComponent()); Body->SetMobility(EComponentMobility::Movable); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh); Body->SetHasPerInstancePrevTransforms(true); Body->bAffectDistanceFieldLighting=false;
        Body->AddInstance(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.),FVector(.001)),true);
        Body->RegisterComponent(); Body->SetVisibility(false);
        return Body;
    };
    Ball=One(TEXT("/Game/Plek/SM_PlekBal.SM_PlekBal"));
    // With snow on the grass they play with the orange one, as in real life: a white ball would be gone. Both stay in memory, only one of them hangs in the component.
    Balls[0]=Ball?Ball->GetStaticMesh():nullptr; Balls[1]=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Stadion/SM_StadionIjsBal.SM_StadionIjsBal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    for(auto* Mesh:Balls) if(Mesh) Mesh->AddToRoot();
    if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Stadion/SM_StadionBeker.SM_StadionBeker"),nullptr,LOAD_NoWarn|LOAD_Quiet)) {
        Cup=NewObject<UStaticMeshComponent>(&Pawn);
        Cup->SetupAttachment(Pawn.GetRootComponent()); Cup->SetMobility(EComponentMobility::Movable); Cup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Cup->SetStaticMesh(Mesh); Cup->RegisterComponent(); Cup->SetVisibility(false);
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_STADIUM %d faces, ball %d, cup %d"),Live.Lines.Num(),Ball!=nullptr,Cup!=nullptr);
}

// From what somebody does to rows of the table of bones. One movement flows into the next.
void FStadionShow::Move(FActor& A,const voetbal::Shape& S,double Luck,bool bKeeper,double Forward,double Dt,float* C,double& Rise)
{
    const Doe Doing=Doe(S.doing);
    const double Speed=S.speed, Age=S.age, Clock=Pawn.Game.time*30.+Luck*400.;
    int Pas=int(EPas::Sta); double Frame=Clock, Fade=.18;
    switch(Doing) {
    case Doe::Move: case Doe::Aside: case Doe::Stand: {
        // Standing, walking, running, sprinting; a little above the border before he changes, so that he does not flicker between two.
        const double Up=A.Pas==int(EPas::Loop)?.12:0., Up2=A.Pas==int(EPas::Draf)?-.25:.12, Up3=A.Pas==int(EPas::Sprint)?-.35:.2;
        if(Speed<.28-Up) Pas=int(bKeeper && Pawn.Game.stadion.match.heat>.45?EPas::Keeper:EPas::Sta);
        else if(Forward<-.35*Speed) Pas=int(EPas::Achteruit);
        else Pas=int(Speed<1.75+Up2?EPas::Loop:Speed<4.35+Up3?EPas::Draf:EPas::Sprint);
        if(Gait(Pas)) { A.Phase=FMath::Frac(A.Phase+Speed*Dt/Stride(Pas)); Frame=A.Phase*Row(Pas).Frames; Fade=.2; }
        break; }
    case Doe::Pass: Pas=int(Luck<.3?EPas::Passl:EPas::Pass); Frame=2.6+Age*30.; Fade=.07; break;
    case Doe::Shoot: Pas=int(Luck<.3?EPas::Schotl:EPas::Schot); Frame=3.4+Age*30.; Fade=.08; break;
    case Doe::Head: Pas=int(EPas::Kop); Frame=4.+Age*30.; Fade=.1; break;
    case Doe::Volley: Pas=int(EPas::Omhaal); Frame=5.+Age*30.; Fade=.12; break;
    case Doe::Slide: Pas=int(EPas::Sliding); Frame=Age*30.; Fade=.1; break;
    case Doe::Dive: Pas=int(EPas::Duik); Frame=Age*30.; Fade=.1; break;
    case Doe::Lie: Pas=int(EPas::Lig); Frame=Age*30.; Fade=.25; break;
    case Doe::Rise: Pas=int(EPas::Keeper); Fade=.4; break;
    case Doe::Hold: Pas=int(EPas::Vast); Fade=.2; break;
    case Doe::Throw: Pas=int(EPas::Gooi); Frame=2.+Age*30.; Fade=.1; break;
    case Doe::Cheer: Pas=int(Luck<.62?EPas::Juich:EPas::Dans); break;
    case Doe::Hug: Pas=int(EPas::Kring); Frame=Pawn.Game.time*30.; Fade=.25; break;
    case Doe::Knees: Pas=int(EPas::Knie); Frame=Age*30.; Fade=.15; break;
    case Doe::Clap: Pas=int(EPas::Klap); break;
    case Doe::Wave: Pas=int(EPas::Zwaai); break;
    case Doe::Point: Pas=int(EPas::Wijs); Frame=Age*30.; break;
    case Doe::Stretch: Pas=int(EPas::Rek); Frame=Age*30.; Fade=.3; break;
    case Doe::Tumble: Pas=int(EPas::Koprol); Frame=Age*30.; Fade=.1; break;
    case Doe::Lift: Pas=int(EPas::Beker); Frame=Pawn.Game.time*30.; Fade=.25; break;
    case Doe::Juggle: Pas=int(EPas::Hoog); Frame=Age*30.; break;
    case Doe::Bow: Pas=int(EPas::Buig); Frame=Age*30.; Fade=.25; break;
    default: break;
    }
    // On the ice nobody runs: they push off, and glide when they get slower.
    if(Pawn.Game.stadion.show==Stadion::Show::Ice && Gait(Pas)) {
        A.Ease+=((Speed-A.Ease)*(1.-FMath::Exp(-Dt*2.5)));
        Pas=int(Speed<1.1 || Speed<A.Ease-.35?EPas::Glij:EPas::Schaats); if(Pas==int(EPas::Schaats)) { A.Phase=FMath::Frac(A.Phase+Speed*Dt/Stride(Pas)); Frame=A.Phase*Row(Pas).Frames; } else Frame=Clock; Fade=.28;
    }
    if(A.Force>=0) { Pas=A.Force; Frame=A.ForceAt; Fade=.12; }
    const bool Again=S.doing!=A.Doing && Pas==A.Pas && !Row(Pas).Loop;            // the same movement once more
    if(A.bNew) { A.Pas=A.Old=Pas; A.At=A.OldAt=Frame; A.Mix=1.; A.bNew=false; A.OldRate=0.; }
    else if(Pas!=A.Pas || Again) {
        A.Old=A.Pas; A.OldAt=A.At; A.OldRate=30.*(Gait(A.Pas)?FMath::Clamp(Speed/FMath::Max(.3,double(Row(A.Pas).Speed)),.3,2.):1.); A.Pas=Pas; A.Mix=0.; A.Fade=Fade;
    }
    A.Doing=S.doing;
    const float B=RowAt(A.Pas,Frame);
    A.At=Frame; A.OldAt+=A.OldRate*Dt; A.Mix=FMath::Min(1.,A.Mix+Dt/FMath::Max(.01,A.Fade));
    const float Old=RowAt(A.Old,A.OldAt);
    const float A0=C[2], B0=C[4];
    const auto Before=[&](float Now) { const float X=FMath::Abs(Now-A0), Y=FMath::Abs(Now-B0); return FMath::Min(X,Y)<4.f?(X<=Y?A0:B0):Now; };
    const bool bMixes=A.Mix<1.;
    C[3]=Before(bMixes?Old:B); C[5]=Before(B); C[2]=bMixes?Old:B; C[4]=B; C[6]=bMixes?float(FMath::SmoothStep(0.,1.,A.Mix)):0.f;
    Rise=Doing==Doe::Stand && Speed<.3?0.:S.z*100.;
}

void FStadionShow::Draw(FTeam& Team,const voetbal::Moment& M,double Dt,bool bSeen)
{
    if(!bSeen) { Hide(Team); return; }
    const auto& Game=Pawn.Game; const auto& Match=Game.stadion.match;
    const bool bLive=&Team==&Live;
    const double Bottom=Ground+.16;
    for(FLine& L:Team.Lines) {
        if(!L.Body) continue;
        for(int n=0;n<L.Who.Num();n++) {
            const int i=L.Who[n]; const auto& S=M.who[size_t(i)]; FActor& A=Team.Actors[i]; float* C=&L.Rows[n*Floats];
            const int T=i/voetbal::Eleven; const bool bKeeper=i%voetbal::Eleven==0; const double Luck=FMath::Frac(.137+i*.618034);
            const FVector At(PitchX+S.x,S.y,Bottom);
            const FVector Went=Dt>0. && !A.bNew?(At-A.Was)/Dt:FVector::ZeroVector; A.Was=At;
            const double Forward=Went.X*FMath::Cos(S.yaw)+Went.Y*FMath::Sin(S.yaw);
            double Rise=0.; const bool bNew=A.bNew || Went.Size()>40.;
            Move(A,S,Luck,bKeeper,Forward,Dt,C,Rise);
            // Eyes on the ball, as far as a neck goes; in the celebration on him.
            const bool bFeast=Match.phase==voetbal::Phase::Goal || Match.phase==voetbal::Phase::Cup;
            const double Bx=bFeast && Match.scorer>=voetbal::Men && bLive?Match.humans[size_t(Match.scorer-voetbal::Men)].x:double(M.bx), By=bFeast && Match.scorer>=voetbal::Men && bLive?Match.humans[size_t(Match.scorer-voetbal::Men)].y:double(M.by);
            const double Far=FMath::Sqrt(FMath::Square(Bx-S.x)+FMath::Square(By-S.y));
            double Turn=Far>.5?FMath::FindDeltaAngleRadians(double(S.yaw),FMath::Atan2(By-S.y,Bx-S.x)):0.; if(FMath::Abs(Turn)>2.2) Turn=0.;
            const Doe Doing=Doe(S.doing); const bool bFree=Doing==Doe::Stand || Doing==Doe::Move || Doing==Doe::Clap || Doing==Doe::Point || Doing==Doe::Hold;
            const double Down=bFree?FMath::Clamp(FMath::Atan2(double(M.bz)-1.1,FMath::Max(1.,Far)),-.5,.6)*.7:0.;
            const double Slow=1.-FMath::Exp(-Dt*7.);
            A.Look+=((bFree?FMath::Clamp(Turn,-1.1,1.1):0.)-A.Look)*Slow; A.Nod+=(Down-A.Nod)*Slow;
            C[0]=float(Luck); C[1]=float(.95+.1*FMath::Frac(Luck*7.)); C[7]=float(A.Look); C[8]=float(A.Nod); C[9]=float(i);
            // The goalkeeper wears the other way round, in a colour nobody else on the pitch has.
            const FLinearColor One=bKeeper?(T?Tone(0x18a0a8):Tone(0xf0b400)):Colour(T,Match.kit,0), Two=bKeeper?(T?Tone(0x101820):Tone(0x141416)):Colour(T,Match.kit,1);
            C[10]=One.R; C[11]=One.G; C[12]=One.B; C[13]=Two.R; C[14]=Two.G; C[15]=Two.B;
            FTransform Place(FRotator(0.,FMath::RadiansToDegrees(double(S.yaw))-90.,0.),FVector(At.X,At.Y,At.Z+.01)*100.+FVector(0.,0.,Rise),FVector(.93+.13*Luck));
            if(FMath::Abs(S.tilt)>.002) {
                // Over to the side he throws himself to.
                const double Side=double(S.tilt)*FMath::Cos(double(S.yaw))>0.?1.:-1.;
                const FQuat Over(FVector(-Side,0.,0.),FMath::Abs(double(S.tilt)));
                Place=FTransform(Over*Place.GetRotation(),Place.GetLocation()+FVector(0.,0.,16.*FMath::Abs(FMath::Sin(double(S.tilt)))),Place.GetScale3D());
            }
            if(Team.bSome && !S.on) Place.SetScale3D(FVector(.001));
            // Whoever fills the picture because he stands right before the lens is not there for a moment.
            if((bLive || Team.bSome) && Pawn.InLens(At,1.3,.35,0.)) Place.SetScale3D(FVector(.001));
            L.Now[n]=Place;
            if(bNew || L.Before[n].GetScale3D().X<.5 || Place.GetScale3D().X<.5) { L.Before[n]=Place; C[3]=C[2]; C[5]=C[4]; }
        }
        if(!L.Body->IsVisible()) L.Body->SetVisibility(true);
        L.Body->BatchUpdateInstancesTransforms(0,L.Now,L.Before,true,false,false);
        L.Body->SetCustomData(0,L.Who.Num()-1,TConstArrayView<float>(L.Rows),true);
        L.Before=L.Now;
    }
    Team.bShown=true;
}

void FStadionShow::Hide(FTeam& Team)
{
    if(!Team.bShown) return;
    for(FLine& L:Team.Lines) if(L.Body) L.Body->SetVisibility(false);
    for(FActor& A:Team.Actors) A=FActor();
    Team.bShown=false;
}

// His name and his number, white on black; the shirt gives them the colour of the stripes. The name never leaves this PC.
void FStadionShow::PaintBack()
{
    const FString Name=FString(UTF8_TO_TCHAR(Pawn.Saga.look.name.c_str())).ToUpper(); const int Number=Pawn.Game.stadion.number;
    if(Back && Name==BackName && Number==BackNumber) return;
    if(Paint(Back,Name,Number)) { BackName=Name; BackNumber=Number; }
}

// The cup: the whole show of the stadium (knal's), from behind the stand with the big screen, right before the eyes of whoever stands on the pitch.
// Never from the middle: rockets that are sent up on both sides are counted as one place, and that was between the children who hug each other.
void FStadionShow::FeastFire()
{
    Pawn.StartShow(island::vuur::Stage::Stadium,FVector(PitchX+96.,0.,Ground+4.),FVector2D(PitchX,0.),true,false,.5);
}

// What is painted once waits for the real letters: while an uncooked game still makes the picture, a grey one stands in for it (24 Dec: a grey patch on his back for a whole film).
bool FStadionShow::Sharp(UTexture2D* Picture)
{
#if WITH_EDITOR
    if(Picture && Picture->IsDefaultTexture()) return false;   // only the editor makes pictures while the game runs; the packaged game does not know this question
#endif
    return Picture && Picture->GetResource() && Picture->IsFullyStreamedIn();
}

bool FStadionShow::Paint(UTextureRenderTarget2D*& Into,const FString& Name,int Number)
{
    if(!Into) {
        Into=NewObject<UTextureRenderTarget2D>(&Pawn);
        Into->RenderTargetFormat=RTF_RGBA8; Into->ClearColor=FLinearColor::Black; Into->bAutoGenerateMips=true; Into->MipsSamplerFilter=TF_Bilinear; Into->Filter=TF_Trilinear; Into->AddressX=Into->AddressY=TA_Clamp;
        Into->InitAutoFormat(256,256); Into->UpdateResourceImmediate(true); Into->AddToRoot();
    }
    if(!Letters) { Letters=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Plek/T_PlekLetters.T_PlekLetters")); if(Letters) { Letters->AddToRoot(); Letters->SetForceMipLevelsToBeResident(1.e7f); } }
    if(!Into->GetResource() || !Sharp(Letters)) return false;
    FCanvas Canvas(Into->GameThread_GetRenderTargetResource(),nullptr,Pawn.GetWorld(),GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor::Black);
    if(!Name.IsEmpty()) plekshow::Write(Canvas,Letters,Name,128.,42.,92.,FLinearColor::White,236.);
    plekshow::Write(Canvas,Letters,FString::FromInt(Number),124.,Name.IsEmpty()?140.:164.,236.,FLinearColor::White,236.);
    Canvas.Flush_GameThread(true);
    Into->UpdateResourceImmediate(false);
    return true;
}

// A friend who plays along wears the same shirt in the colours of his side, with his own number. His name is not on it: that stays on his own PC.
void FStadionShow::Fellow(int Who,UInstancedStaticMeshComponent*& Part,bool& bSeen,bool& bDressed)
{
    const auto& S=Pawn.Game.stadion; const Stadion::Friend* F=S.Of(Who); auto& Is=Fellows[Who&7];
    const int Want=bReady && !bMissing && F && F->wears?1+F->number+100*(F->team+(F->keeper?2:0))+400*S.match.kit:0;
    if(!Want) { if(Is.Mark) { Is.Mark=0; if(Part) { Part->DestroyComponent(); Part=nullptr; } bDressed=false; } return; }       // his own clothes again
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,Shirt()); if(!Mesh) return;
    const bool bOn=Part && Part->GetStaticMesh()==Mesh;
    if(bOn && Is.Mark==Want) return;
    if(!bOn) {
        FLinearColor Arms=Tone(0xe8b48c); if(Part) { if(auto* Old=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0))) Arms=Old->K2_GetVectorParameterValue(TEXT("TintD")); Part->DestroyComponent(); }
        Part=Pawn.CastMesh(Shirt(),1,60000.f); bSeen=false; if(!Part) return;
        for(int i=0;i<Part->GetNumMaterials();i++) if(auto* Skin=Part->CreateDynamicMaterialInstance(i)) Skin->SetVectorParameterValue(TEXT("TintD"),Arms);
    }
    if(!Paint(Is.Back,FString(),F->number)) return;
    const FLinearColor One=F->keeper?(F->team?Tone(0x18a0a8):Tone(0xf0b400)):Colour(F->team,S.match.kit,0), Two=F->keeper?Tone(0x141416):Colour(F->team,S.match.kit,1);
    for(int i=0;i<Part->GetNumMaterials();i++) if(auto* Skin=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(i))) {
        Skin->SetVectorParameterValue(TEXT("TintA"),One); Skin->SetVectorParameterValue(TEXT("TintB"),Two); Skin->SetVectorParameterValue(TEXT("TintC"),F->team?Tone(0xf4f1ea):Tone(0xf06a12));
        Skin->SetTextureParameterValue(TEXT("Backs"),Is.Back); Skin->SetScalarParameterValue(TEXT("Grid"),1.f); Skin->SetScalarParameterValue(TEXT("CellIs"),0.f);
    }
    Is.Mark=Want;
}

int FStadionShow::KitMark() const
{
    const auto& S=Pawn.Game.stadion;
    return !bReady || bMissing || !S.wears?0:1000+S.team*200+(S.keeper?100:0)+S.match.kit;
}

bool FStadionShow::Kit(UMaterialInstanceDynamic* Skin)
{
    PaintBack();
    const auto& S=Pawn.Game.stadion;
    const FLinearColor One=S.keeper?(S.team?Tone(0x18a0a8):Tone(0xf0b400)):Colour(S.team,S.match.kit,0), Two=S.keeper?Tone(0x141416):Colour(S.team,S.match.kit,1);
    Skin->SetVectorParameterValue(TEXT("TintA"),One); Skin->SetVectorParameterValue(TEXT("TintB"),Two);
    Skin->SetVectorParameterValue(TEXT("TintC"),S.team?Tone(0xf4f1ea):Tone(0xf06a12));
    if(Back) { Skin->SetTextureParameterValue(TEXT("Backs"),Back); Skin->SetScalarParameterValue(TEXT("Grid"),1.f); Skin->SetScalarParameterValue(TEXT("CellIs"),0.f); }
    return Back!=nullptr;
}

// The double wears what he wears, down to the colour of his hair, and plays from the table of the football movements.
void FStadionShow::Dress(FDouble& One,bool bFilm)
{
    auto& Hero=Pawn.Cast2.Hero;
    if(!Bones) { Bones=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Stadion/Textures/T_held_bones.T_held_bones")); if(!Bones) return; Bones->AddToRoot(); }
    bool bSame=One.Mark==KitMark() && One.Body[1];
    for(int k=0;k<3;k++) bSame&=One.From[k]==(Hero.Body[k]?Hero.Body[k]->GetStaticMesh():nullptr);
    if(bSame) return;
    One.Mark=KitMark();
    for(int k=0;k<3;k++) {
        auto* Src=Hero.Body[k]; auto*& Part=One.Body[k];
        if(Part) { Part->DestroyComponent(); Part=nullptr; }
        One.From[k]=Src?Src->GetStaticMesh():nullptr;
        if(!Src) continue;
        Part=NewObject<UInstancedStaticMeshComponent>(&Pawn);
        Part->SetupAttachment(Pawn.GetRootComponent()); Part->SetMobility(EComponentMobility::Movable); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(Src->GetStaticMesh()); Part->SetHasPerInstancePrevTransforms(true); Part->SetNumCustomDataFloats(9); Part->bAffectDistanceFieldLighting=false;
        if(bFilm) { Part->SetCastShadow(false); Part->bVisibleInSceneCaptureOnly=true; }
        for(int i=0;i<Src->GetNumMaterials();i++) {
            auto* Old=::Cast<UMaterialInstanceDynamic>(Src->GetMaterial(i)); if(!Old) continue;
            auto* Skin=UMaterialInstanceDynamic::Create(Old->Parent,&Pawn); Skin->K2_CopyMaterialInstanceParameters(Old,true); Skin->SetTextureParameterValue(TEXT("Bones"),Bones);
            Part->SetMaterial(i,Skin);
        }
        Part->AddInstance(FTransform(FRotator::ZeroRotator,FVector(0.,0.,-9000.)),true);
        Part->RegisterComponent(); Part->SetVisibility(false);
    }
    One.bShown=false; One.Act=FActor();
}

void FStadionShow::Act(FDouble& One,const voetbal::Shape& S,double Dt,bool bSeen)
{
    if(!bSeen) { if(One.bShown) { for(auto* Part:One.Body) if(Part) Part->SetVisibility(false); One.bShown=false; One.Act=FActor(); } return; }
    voetbal::Shape Now=S;
    if(Doe(Now.doing)==Doe::Count) Now.doing=uint8(Doe::Move);
    double Rise=0.; Move(One.Act,Now,.5,false,1.,Dt,One.Rows,Rise);
    if(Doe(Now.doing)==Doe::Volley) Rise=FMath::Max(Rise,55.*FMath::Sin(PI*FMath::Clamp(double(S.age)/.7,0.,1.)));
    FTransform To(FRotator(0.,FMath::RadiansToDegrees(double(S.yaw))-90.,0.),FVector(PitchX+S.x,S.y,Ground+.17)*100.+FVector(0.,0.,FMath::Max(Rise,double(S.z)*100.)));
    if(Doe(Now.doing)==Doe::Dive) {
        // Stretched out to the side of the ball: the table has him upright.
        const double T=FMath::Clamp(double(S.age)/.42,0.,1.), Up=T*T*(3.-2.*T), Down=FMath::SmoothStep(1.05,1.45,double(S.age)), Sign=S.tilt<0.f?-1.:1.;
        const FQuat Over(FVector(-Sign,0.,0.),1.40*Up*(1.-Down));
        To=FTransform(Over*To.GetRotation(),To.GetLocation()+FVector(0.,150.*Sign*Up,45.*FMath::Sin(PI*T)+16.*Up));
    }
    const bool bFar=!One.bShown || FVector::DistSquared(To.GetLocation(),One.Was.GetLocation())>90000.;
    for(auto* Part:One.Body) if(Part) {
        if(!Part->IsVisible()) Part->SetVisibility(true);
        Part->BatchUpdateInstancesTransforms(0,TArray<FTransform>{To},TArray<FTransform>{bFar?To:One.Was},true,false,false);
        Part->SetCustomData(0,0,TConstArrayView<float>(One.Rows,9),true);
    }
    One.Was=To; One.bShown=true;
}

// Who plays in the film of the goal, and the lens that takes it. Made in the first seconds he is there (Animate), one thing a picture: not at the
// first goal, when everything else happens as well.
void FStadionShow::MakeFilm()
{
    if(Film.Lines.Num()) return;
    MakeTeam(Film,true);
    if(!Ball || FilmBall) return;
    FilmBall=NewObject<UInstancedStaticMeshComponent>(&Pawn);
    FilmBall->SetupAttachment(Pawn.GetRootComponent()); FilmBall->SetMobility(EComponentMobility::Movable); FilmBall->SetCollisionEnabled(ECollisionEnabled::NoCollision); FilmBall->SetStaticMesh(Ball->GetStaticMesh());
    FilmBall->bVisibleInSceneCaptureOnly=true; FilmBall->SetCastShadow(false); FilmBall->bAffectDistanceFieldLighting=false; FilmBall->AddInstance(FTransform(FVector(0.,0.,-9000.)),true); FilmBall->RegisterComponent(); FilmBall->SetVisibility(false);
}

void FStadionShow::MakeLens()
{
    if(Lens) return;
    Roll=NewObject<UTextureRenderTarget2D>(&Pawn);
    Roll->RenderTargetFormat=RTF_RGBA8_SRGB; Roll->ClearColor=FLinearColor::Black; Roll->InitAutoFormat(896,284); Roll->UpdateResourceImmediate(true); Roll->AddToRoot();
    Lens=NewObject<USceneCaptureComponent2D>(&Pawn); Lens->SetupAttachment(Pawn.GetRootComponent());       // attached: that is what keeps it from the garbage collector
    Lens->bCaptureEveryFrame=false; Lens->bCaptureOnMovement=false; Lens->bAlwaysPersistRenderingState=true;
    Lens->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR; Lens->TextureTarget=Roll;
    auto& Flags=Lens->ShowFlags;
    Flags.SetLumenGlobalIllumination(false); Flags.SetLumenReflections(false); Flags.SetMotionBlur(false); Flags.SetVolumetricFog(false); Flags.SetDepthOfField(false); Flags.SetCloud(false); Flags.SetScreenSpaceReflections(false); Flags.SetAmbientOcclusion(false);
    Lens->RegisterComponent();
    Lens->MaxViewDistanceOverride=42000.f;
}

// One picture for the big screen.
void FStadionShow::Shoot(const FVector& From,const FVector& To,double Fov)
{
    MakeLens();
    // He and the teams as they are now do not belong in a film of then; their doubles are only there for this lens.
    Lens->HiddenComponents.Reset();
    if(bReplay) {
        for(FLine& L:Live.Lines) if(L.Body) Lens->HiddenComponents.Add(L.Body);
        for(auto* Part:Pawn.Cast2.Hero.Body) if(Part) Lens->HiddenComponents.Add(Part);
        for(auto* Part:Double.Body) if(Part) Lens->HiddenComponents.Add(Part);
        if(Ball) Lens->HiddenComponents.Add(Ball);
    }
    Lens->PostProcessSettings=Pawn.Camera->PostProcessSettings; Lens->PostProcessBlendWeight=1.f;
    auto& Look=Lens->PostProcessSettings;
    Look.bOverride_AutoExposureSpeedUp=Look.bOverride_AutoExposureSpeedDown=true; Look.AutoExposureSpeedUp=Look.AutoExposureSpeedDown=60.f;
    Look.bOverride_ColorGammaShadows=Look.bOverride_ColorCorrectionShadowsMax=true; Look.ColorGammaShadows=FVector4(1.,1.,1.,1.3); Look.ColorCorrectionShadowsMax=.35f;
    Lens->FOVAngle=float(Fov);
    Lens->SetWorldLocationAndRotation(From*100.,(To-From).Rotation());
    Lens->CaptureSceneDeferred();
}

// After a goal the screen shows it again, a little slower, from three sides: beside the goal, through the net, and from behind whoever shot it.
// Then his own face, as large as a house. Twenty-four pictures a second, as on television, and only for as long as it lasts.
bool FStadionShow::OnTv() const { return Tv.On>0. || (Volk.bDrums && Pawn.Game.stadion.trom.heat>.28); }
void FStadionShow::FaceShot(double Dt)
{
    NextFrame-=Dt; if(NextFrame>0.) return;
    NextFrame=FMath::Max(NextFrame+1./24.,0.);
    const auto& Game=Pawn.Game; const Pose& P=Game.Player(); const bool bFoot=Game.active==Foot; const double T=Game.time;
    const FVector Head(P.x,P.y,P.z+(bFoot?1.12:1.6));
    if(Volk.bDrums) { Shoot(Volk.DrumAt+FVector(.55+.25*FMath::Sin(T*.6),.35,1.42),Head+FVector(0.,0.,-.10),52.); return; }       // over the drum
    if(Tv.On>0. && Tv.Head) {
        // What the camera behind the goal sees: come nearer and he is bigger.
        const FVector From=Tv.At+FVector(0.,0.,1.20)+FVector(FMath::Cos(Tv.Yaw),FMath::Sin(Tv.Yaw),0.)*.55; const double Far=FMath::Max(.6,FVector::Dist(From,Head));
        Shoot(From,Head+FVector(0.,0.,bFoot?-.08:-.3),FMath::Clamp(2.*FMath::RadiansToDegrees(FMath::Atan((bFoot?.80:2.6)/Far)),24.,74.)); return;
    }
    // From just before him, a little below his eyes; it drifts, so that it lives.
    const double A=P.yaw+.35*FMath::Sin(T*.7), Far=bFoot?2.1:5.5;
    Shoot(Head+FVector(FMath::Cos(A)*Far,FMath::Sin(A)*Far,bFoot?.02:.52),Head+FVector(0.,0.,.03),44.);
}

void FStadionShow::Replay(double Dt)
{
    auto& Game=Pawn.Game; const auto& Match=Game.stadion.match;
    constexpr double Before=1.7, After=.85, Slow=.82, Each=(Before+After)/Slow, Start=1.7;
    const bool bGoal=Match.phase==voetbal::Phase::Goal, bCup=Match.phase==voetbal::Phase::Cup && Match.bearer>=0;
    const bool bNear=FVector2D::Distance({Pawn.Camera->GetComponentLocation().X*.01,Pawn.Camera->GetComponentLocation().Y*.01},{PitchX,0.})<95.;
    if(bGoal && FilmSeen!=Match.score[0]+Match.score[1]*100+Match.matches*10000 && Match.film.size()>20) { FilmSeen=Match.score[0]+Match.score[1]*100+Match.matches*10000; Since=0.; }
    Since+=Dt;
    const double Into=Since-Start;
    const bool bKids=Game.stadion.show!=Stadion::Show::Dinos;                     // the film is played by children
    bReplay=bNear && bKids && Game.stadion.plays && Into>=0. && Into<Each*3. && int(Match.film.size())>20 && Match.filmGoal>=0;
    bFace=!bReplay && bNear && Game.stadion.plays && ((Since<900. && Into>=(bKids?Each*3.:0.) && Into<(bKids?Each*3.:0.)+4.) || bCup);
    bFace|=!bReplay && bNear && OnTv();
    if(!bReplay) { Hide(Film); Act(FilmDouble,voetbal::Shape(),0.,false); if(FilmBall && FilmBall->IsVisible()) FilmBall->SetVisibility(false); }
    if(!bReplay && !bFace) return;
    if(bFace) { FaceShot(Dt); return; }
    NextFrame-=Dt; if(NextFrame>0.) return;
    NextFrame=FMath::Max(NextFrame+1./24.,0.);
    MakeFilm();
    const int Take=FMath::Min(2,int(Into/Each)); const double T=(Into-Take*Each)*Slow-Before;      // seconds round the moment it went in
    const double Frame=FMath::Clamp(Match.filmGoal+T*voetbal::Beats,0.,double(Match.film.size()-1));
    const int I=int(Frame), J=FMath::Min(I+1,int(Match.film.size())-1); const float K=float(Frame-I);
    voetbal::Moment M=Match.film[size_t(I)]; const auto& N=Match.film[size_t(J)];
    for(int i=0;i<voetbal::Everyone;i++) { auto& A=M.who[size_t(i)]; const auto& B=N.who[size_t(i)]; A.x+=(B.x-A.x)*K; A.y+=(B.y-A.y)*K; A.z+=(B.z-A.z)*K; A.yaw+=float(FMath::FindDeltaAngleRadians(double(A.yaw),double(B.yaw)))*K; A.tilt+=(B.tilt-A.tilt)*K; if(B.doing==A.doing) A.age+=(B.age-A.age)*K; }
    M.bx+=(N.bx-M.bx)*K; M.by+=(N.by-M.by)*K; M.bz+=(N.bz-M.bz)*K;
    if(Take!=Lap) { for(FActor& A:Film.Actors) A=FActor(); FilmDouble.Act=FActor(); Lap=Take; }
    const double Step=Slow/24.;
    Draw(Film,M,Step,true);
    const int Me=voetbal::Men+Game.stadion.me;
    Dress(FilmDouble,true); Act(FilmDouble,M.who[size_t(Me)],Step,M.who[size_t(Me)].on);
    const FVector At(PitchX+M.bx,M.by,Ground+.16+M.bz);
    if(FilmBall) { FilmBall->SetVisibility(true); FilmBall->UpdateInstanceTransform(0,FTransform(FQuat(FVector(0.,1.,0.),double(M.sx))*FQuat(FVector(1.,0.,0.),-double(M.sy)),At*100.,FVector(voetbal::BallR)),true,true,true); }
    const double Out=Match.goalSide?1.:-1., Line=PitchX+Out*voetbal::Long, S=At.Y>=0.?1.:-1., Bottom=Ground+.16;
    if(Take==0) Shoot(FVector(Line-Out*3.5,S*15.5,Bottom+2.2),FMath::Lerp(FVector(Line-Out*2.,0.,Bottom+1.1),At,.72),50.);                       // beside the goal
    else if(Take==1) Shoot(FVector(Line+Out*5.6,-S*2.6,Bottom+3.0),FMath::Lerp(FVector(Line-Out*8.,0.,Bottom+.8),At,.6),62.);                     // through the net
    else {                                                                                                                             // behind whoever shot
        const int Who=FMath::Clamp(Match.scorer,0,voetbal::Everyone-1); const auto& Sh=Match.film[size_t(FMath::Max(0,Match.filmGoal-voetbal::Beats))].who[size_t(Who)];
        const FVector From(PitchX+Sh.x,Sh.y,Bottom); const FVector Way=(FVector(Line,At.Y*.5,Bottom)-From).GetSafeNormal2D();
        Shoot(From-Way*5.2+FVector(-Way.Y,Way.X,0.)*1.3+FVector(0.,0.,1.7),FMath::Lerp(From+Way*8.+FVector(0.,0.,1.),At,.7),58.);
    }
}

// What stands on the big screen while they play. The pages of the club, the letters of a goal and the welcome stay where they were (IslandPlek.cpp).
bool FStadionShow::Screen(FCanvas& Canvas,int Wide,int High,double Age)
{
    const auto& S=Pawn.Game.stadion; const auto& M=S.match;
    if(ScreenAvond(Canvas,Wide,High,Age)) return true;
    if(!bReady || bMissing || !S.here || !S.Busy()) return false;
    const auto Block=[&](double X,double Y,double W,double H,const FLinearColor& C) { FCanvasTileItem Item({X,Y},GWhiteTexture,{W,H},C); Item.BlendMode=SE_BLEND_Translucent; Canvas.DrawItem(Item); };
    if((bReplay || bFace) && Roll && Roll->GetResource()) {
        // The lens makes every picture as light as day; in the evening the lamps of the screen burn stronger, and it would be one white haze.
        const float Dim=float(FMath::Lerp(1.,.42,1.-Pawn.Game.weather.Daylight()));
        FCanvasTileItem Item({0.,0.},Roll->GetResource(),{double(Wide),double(High)},FLinearColor(Dim,Dim,Dim,1.f)); Item.BlendMode=SE_BLEND_Opaque; Canvas.DrawItem(Item);
        // Two stripes in the colours of the club; a small mark that turns says: this was a moment ago.
        Block(0.,0.,Wide,9.,FLinearColor(.01f,.01f,.012f,1.f)); Block(0.,High-9.,Wide,9.,FLinearColor(.9f,.9f,.88f,1.f));
        if(bReplay) {
            const double A=Pawn.Game.time*-2.6; const FVector2D C(74.,72.);
            for(int k=0;k<2;k++) for(int i=0;i<7;i++) { const double B=A+k*PI+i*.36; const double R=5.+i*1.1; Block(C.X+34.*FMath::Cos(B)-R,C.Y+34.*FMath::Sin(B)-R,2.*R,2.*R,FLinearColor(1.f,1.f,1.f,.35f+.09f*i)); }
        }
        return true;
    }
    if(!Letters) PaintBack();
    // The score: two fields in the colours of the shirts, and under them a ball for every goal on the way to the cup.
    Canvas.Clear(FLinearColor(.006f,.007f,.010f));
    const double Half=Wide*.5, Beat=S.match.phase==voetbal::Phase::Goal?1.+.07*FMath::Abs(FMath::Sin(Age*6.)):1.;
    for(int t=0;t<2;t++) {
        const FLinearColor A=Colour(t,M.kit,0),B=Colour(t,M.kit,1); const double X=t?Half+22.:18., W=Half-40.;
        Block(X,18.,W,High-92.,A);
        for(int i=0;i<3;i++) Block(t?X+W-28.-i*46.:X+8.+i*46.,18.,20.,High-92.,B);
        const double Mid=t?X+W*.36:X+W*.64;
        plekshow::Write(Canvas,Letters,FString::FromInt(M.score[t]),Mid,High*.40,(t==M.goalSide?1.:Beat)*250.,t==0?FLinearColor::White:B,220.);
        for(int i=0;i<M.First;i++) { const double R=15., Cx=t?X+W-20.-i*46.:X+20.+i*46., Cy=High-38.; Block(Cx-R,Cy-R,2.*R,2.*R,i<M.score[t]?FLinearColor(1.f,.52f,.012f,1.f):FLinearColor(.10f,.11f,.13f,1.f)); }
    }
    return true;
}

// What the match says: sound, paper, light. All of it once, in the picture in which it happens.
void FStadionShow::Words(double Dt)
{
    auto& Game=Pawn.Game; auto& Match=Game.stadion.match; auto& Sounds=Pawn.Sounds;
    const FVector Eye=Pawn.Camera->GetComponentLocation()*.01, Right=Pawn.Camera->GetRightVector();
    const auto At=[&](const voetbal::Word& W) { return FVector(PitchX+W.x,W.y,Ground+.16+W.z); };
    const auto Play=[&](ESound Which,double Gain,const FVector& From,double Rate=1.) {
        const FVector To=From-Eye; const double Far=To.Size();
        const double Loud=Gain/(1.+FMath::Square(Far/26.)); if(Loud>.01) Sounds.Play(Which,Loud,.75*FVector::DotProduct(To/FMath::Max(1.,Far),Right),Rate);
    };
    const auto Else=[&](ESound Which,ESound Other) { return Sounds.Has(Which)?Which:Other; };
    const bool His=Game.stadion.plays; const int He=voetbal::Men+Game.stadion.me;
    // Whoever of his team is free calls for the ball now and then: real children (klank's stadion_roep, eight of them that take turns), from where they stand.
    NextCall-=Dt;
    if(NextCall<=0. && Match.phase==voetbal::Phase::Play && Match.ball.holder>=0 && Sounds.Has(ESound::stadion_roep)) {
        const int Has=Match.ball.holder, Side=Has>=voetbal::Men?Match.humans[size_t(Has-voetbal::Men)].team:Match.men[size_t(Has)].team; int Who=-1; double Best=24.;
        for(int i=0;i<voetbal::Men;i++) { const auto& Mate=Match.men[size_t(i)]; const double Gap=FMath::Sqrt(FMath::Square(Mate.x-Match.ball.x)+FMath::Square(Mate.y-Match.ball.y)); if(i!=Has && Mate.team==Side && i%voetbal::Eleven && Gap>4. && Gap<Best) { Best=Gap; Who=i; } }
        NextCall=Who>=0?4.+6.*FMath::Frac(Game.time*.731):.7;
        if(Who>=0) Play(ESound::stadion_roep,.6,FVector(PitchX+Match.men[size_t(Who)].x,Match.men[size_t(Who)].y,Ground+1.3),.95+.12*FMath::Frac(Who*.618));
    }
    for(const voetbal::Word& W:Match.words) {
        const FVector P=At(W);
        switch(W.what) {
        case voetbal::Says::Kick: Play(ESound::ball_kick,.55+.02*W.hard,P,1.04-.004*W.hard); break;
        case voetbal::Says::Pass: Play(ESound::ball_kick,.42,P,1.16+.1*FMath::Frac(W.x*.37)); break;
        case voetbal::Says::Shot: {
            if(Sounds.Has(ESound::stadion_schot)) Play(ESound::stadion_schot,.85,P); else Play(ESound::ball_kick,1.1,P,.92);
            Play(ESound::whoosh,.35,P,1.3);
            for(int i=0;i<12;i++) Pawn.Effects.Emit(P+FVector(0.,0.,.06),FVector(Pawn.Effects.Random.FRandRange(-1.6,1.6),Pawn.Effects.Random.FRandRange(-1.6,1.6),Pawn.Effects.Random.FRandRange(.6,2.4)),FLinearColor(.20f,.36f,.07f,.8f),EIslandMask::Leaf,.6,.032,-.01,6.2,7.);
            break; }
        case voetbal::Says::Save: Play(ESound::ball_kick,.8,P,.75); Sounds.Play(Else(ESound::stadium_ooh,ESound::applause_short),.5); break;
        case voetbal::Says::Post: Play(ESound::post_clang,.9,P,1.25); Sounds.Play(Else(ESound::stadium_ooh,ESound::applause_short),.42); break;
        case voetbal::Says::Near: Sounds.Play(Else(ESound::stadium_ooh,ESound::applause_short),.36); break;
        case voetbal::Says::Net: if(Sounds.Has(ESound::stadion_net)) Play(ESound::stadion_net,1.,P); else Play(ESound::debris_patter,.35,P,1.5); break;
        case voetbal::Says::Bounce: Play(ESound::ball_kick,FMath::Min(.35,.05*W.hard),P,.8); break;
        case voetbal::Says::Header: Play(ESound::ball_kick,.7,P,1.35); break;
        case voetbal::Says::Slide: Play(ESound::skid_hit,.16,P,1.4); break;
        case voetbal::Says::Caught: Play(ESound::ball_kick,.35,P,.7); break;
        case voetbal::Says::Joined:
            if(W.who==He) { Sounds.Play(ESound::crowd_cheer,.55); Sounds.Play(ESound::kids_yay,.5); Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,3.); Puff=1.; }
            break;
        case voetbal::Says::Kickoff: Play(Sounds.Has(ESound::fair_bell)?ESound::fair_bell:ESound::ding,.35,P,1.2); break;
        case voetbal::Says::Goal:
            // His own team is a feast already (Game.goals); this is the other side, or a match he only looks at.
            if(!His || W.who<0) { Sounds.Play(ESound::crowd_cheer,.45); Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,3.); }
            break;
        case voetbal::Says::Theirs: Play(ESound::kids_yay,.7,P,1.05); Sounds.Play(ESound::applause_short,.4); break;
        case voetbal::Says::Called: if(Sounds.Has(ESound::stadion_roep)) Play(ESound::stadion_roep,.5,P,1.03); else Play(ESound::kids_yay,.12,P,1.2); break;
        case voetbal::Says::Corner: Sounds.Play(Else(ESound::stadium_drum,ESound::drum_fill),.3); break;
        case voetbal::Says::Cup: Sounds.Play(ESound::fanfare_hero,.6); Sounds.Play(ESound::crowd_cheer,.6); Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,6.); break;
        case voetbal::Says::Dog: Play(ESound::ball_kick,.4,P,1.3); Play(ESound::kids_yay,.45,P,1.1); Sounds.Play(ESound::applause_short,.3); break;       // the stand loves it
        case voetbal::Says::Lifted:
            Sounds.Play(Else(ESound::stadium_roar,ESound::crowd_cheer),.9); Sounds.Play(ESound::chime_win,.6); Sounds.Play(ESound::kids_yay,.7);
            Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,12.); Pawn.Lore.Confetti=FMath::Max(Pawn.Lore.Confetti,7.);
            FeastFire();
            break;
        default: break;
        }
    }
    Match.words.clear();
    // The shirt goes on in a puff of light and paper: nobody sees one set of clothes become another.
    if(Puff>0.) {
        Puff=FMath::Max(0.,Puff-Dt*2.2); const Pose& H=Game.Player();
        for(int i=0;i<3;i++) {
            const double A=Pawn.Effects.Random.FRandRange(0.f,6.283f); const bool bWhite=i%2!=0;
            Pawn.Effects.Emit(FVector(H.x+.45*FMath::Cos(A),H.y+.45*FMath::Sin(A),H.z+Pawn.Effects.Random.FRandRange(.2,1.3)),FVector(1.4*FMath::Cos(A),1.4*FMath::Sin(A),Pawn.Effects.Random.FRandRange(.6,2.)),bWhite?FLinearColor(.95f,.95f,.93f,1.f):FLinearColor(.02f,.02f,.022f,1.f),EIslandMask::Paper,1.1,.046,0.,3.,8.);
        }
    }
}

void FStadionShow::Animate(double Dt)
{
    auto& Game=Pawn.Game; auto& S=Game.stadion;
    if(S.open) { AnimateHuis(Dt); AnimatePubliek(Dt); }
    if(S.wears && Back) PaintBack();             // the letters may still have been coarse when he put it on: then again, until they are sharp
    if(!S.open || bMissing) { S.match.words.clear(); return; }
    if(!bReady) { if(!S.here) return; Raise(); if(bMissing) return; }
    const bool bThere=S.here && S.Busy() && S.match.phase!=voetbal::Phase::Empty;
    Volk.bDrums=Game.active==Foot && S.here && S.struck<1.15 && !S.drums && !Game.airborne && Game.Player().speed<.35 && !S.Has();
    AnimateAvond(Dt); AnimateBus(Dt); AnimateMascot(Dt); AnimateTv(Dt);
    if(!bThere) {
        S.match.words.clear(); if(S.arena.kind!=avond::Kind::Concert || !S.here) { Hide(Live); NoDouble(); }
        if(Volk.bDrums) Drummer(Dt);
        if(Ball) Ball->SetVisibility(false); if(Cup) Cup->SetVisibility(false); bBall=false;
        return;
    }
    if(Warm<90) {
        ++Warm;
        if(Warm==20) MakeFilm();
        else if(Warm==40) MakeLens();
        else if(Warm==60) Dress(FilmDouble,true);
        else if(Warm==80 && !bReplay && !bFace) { const Pose& P=Game.Player(); Shoot(FVector(P.x+2.,P.y,P.z+1.2),FVector(P.x,P.y,P.z+1.),44.); }      // its first picture is the dearest one
    }
    const auto M=S.match.Now();
    const bool bDinos=S.show==Stadion::Show::Dinos, bIceNow=S.show==Stadion::Show::Ice; Double.Act.Force=-1; for(FActor& One:Live.Actors) One.Force=-1;
    Draw(Live,M,Dt,!bDinos);
    // What he does that the hero has no movement for: his double does it, for as long as it lasts.
    {
        const auto& H=S.Him(); auto Me=M.who[size_t(voetbal::Men+S.me)];
        const bool bCup=S.match.phase==voetbal::Phase::Cup && S.match.bearer==voetbal::Men+S.me;
        if(H.does==Doe::Volley || H.does==Doe::Head || H.does==Doe::Dive || H.does==Doe::Knees) Double.Left=Row(H.does==Doe::Dive?int(EPas::Duik):H.does==Doe::Head?int(EPas::Kop):H.does==Doe::Knees?int(EPas::Knie):int(EPas::Omhaal)).Frames/30.-H.age;
        else Double.Left=0.;
        if(bCup && H.speed<.35) { Me.doing=uint8(Doe::Lift); Double.Left=1.; }
        if(H.does==Doe::Dive) { Double.Left=1.45-H.age; Me.yaw=float(H.face); Me.tilt=float(H.calls); }
        if(bIceNow && Game.active==Foot) { Double.Left=FMath::Max(Double.Left,.1); if(Doe(Me.doing)==Doe::Count) Me.doing=uint8(Doe::Move); }        // he skates as well
        const bool bNow=(S.plays || bIceNow) && Double.Left>0.;
        if(bNow) { Dress(Double,false); if(bCup) Me.z=0.f; else Me.yaw=float(H.does==Doe::Dive?H.face:Me.yaw); }
        if(bNow || !Volk.bDrums) { Act(Double,Me,Dt,bNow && Double.Body[1]); Volk.DrumYaw=Game.Player().yaw; } else Drummer(Dt);
    }
    Replay(Dt);
    if(Ball) {
        // It rolls over the grass, and turns in the air as it was kicked.
        const FVector At(PitchX+M.bx,M.by,Ground+.16+M.bz); const bool bFar=!bBall || FVector::Dist(At,BallWas)>3.5; const FQuat Rolled=BallTurn;
        if(!bFar && Dt>0.) {
            const FVector Went=At-BallWas; const FVector Axis=FVector::CrossProduct(FVector::UpVector,Went); const double Long=Axis.Size();
            if(Long>1.e-5) BallTurn=(FQuat(Axis/Long,FMath::Min(2.6,Long/voetbal::BallR*(M.bz>.5?.6:1.)))*BallTurn).GetNormalized();
        }
        // The dinosaurs have a larger one; on the ice lies an orange one (IslandStadionAvondShow.cpp).
        const double Big=bDinos?1.8:1.; const FVector Lift(0.,0.,(Big-1.)*voetbal::BallR);
        const FTransform Now(BallTurn,(At+Lift)*100.,FVector(voetbal::BallR*Big)), Was(bFar?BallTurn:Rolled,((bFar?At:BallWas)+Lift)*100.,FVector(voetbal::BallR*Big));
        if(Ball->IsVisible()!=!bIceNow) Ball->SetVisibility(!bIceNow);
        const bool bOrange=Game.weather.white>(bSnowBall?.22:.38);
        if(bOrange!=bSnowBall && Balls[0] && Balls[1]) { bSnowBall=bOrange; Ball->SetStaticMesh(Balls[bOrange]); if(FilmBall) FilmBall->SetStaticMesh(Balls[bOrange]); }
        stir::Rows(Ball,0,TArray<FTransform>{Now},TArray<FTransform>{Was},false);
        BallWas=At; bBall=true;
    }
    if(Cup) {
        const auto& C=S.match; CupTurn+=Dt*(C.bearer<0?55.:0.);
        if(Cup->IsVisible()!=C.cup) Cup->SetVisibility(C.cup);
        if(C.cup) Cup->SetWorldTransform(FTransform(FRotator(0.,CupTurn,0.),FVector(PitchX+C.cupX,C.cupY,Ground+.16+C.cupZ+(C.bearer<0?.05*FMath::Sin(Game.time*2.2):.03*FMath::Sin(Game.time*8.)))*100.));
    }
    Words(Dt);
}
