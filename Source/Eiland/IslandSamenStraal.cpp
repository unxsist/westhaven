// Where is the other one? A thin light in his colour stands over a friend who is far away. When he calls ("Kom hier!") it is bright, and
// lights run over the ground towards him until the two are together. Nobody has to read a map for it.
#include "IslandSamenGame.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace island;

namespace samenstraal
{
constexpr double Lost=130., Close=11.;                                        // from how far he has a light of his own, and where a call is answered
FLinearColor Shade(int Who) { const uint32 C=samen::Colours[Who&7]; return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
}
using namespace samenstraal;

void AIslandPilot::SamenBeams(double Dt)
{
    FSamen& S=*Samen; const Pose Me=Game.Real(); const FVector Here(Me.x,Me.y,Me.z);
    // Whoever hides is not given away, and in a picture or a menu there are no lights.
    const bool bHush=InMenu() || (Game.romp.round.sort==samen::Fun::Hide && Game.romp.Busy());
    for(int i=0;i<samen::Most;i++) {
        auto& B=S.Buddies[i]; auto& R=B.Ray;
        const bool bThere=B.bHere && B.bKnown && S.Link.In() && !bHush && B.Now.mode!=samen::Mode::Guest;
        const FVector At=B.Real; const double Away=bThere?FVector::Dist2D(At,Here):0.;
        const bool bCalls=bThere && S.Clock<R.Until;
        if(bCalls && Away<Close) { R.Until=0.; Effects.Emit(At+FVector(0.,0.,1.8),FVector(0.,0.,.6),Shade(i),EIslandMask::Halo,.8,.5,.1,0.); }
        const double Goal=!bThere || Away<Close?0.:bCalls?1.:.22*FMath::SmoothStep(Lost,Lost+40.,Away);
        R.Power=FMath::FInterpTo(R.Power,Goal,Dt,2.4);
        if(R.Power<.01) { if(R.Mesh && R.Mesh->IsVisible()) R.Mesh->SetVisibility(false); continue; }
        if(!R.Mesh) {
            // The same tube without ends as the pillar over a goal of the story.
            auto* Like=Cast<UProceduralMeshComponent>(Lore.Pillar); const FProcMeshSection* Part=Like?Like->GetProcMeshSection(0):nullptr; if(!Part || !Lore.PillarSkin) continue;
            auto* Tube=NewObject<UProceduralMeshComponent>(this); Tube->SetupAttachment(GetRootComponent()); Tube->SetMobility(EComponentMobility::Movable); Tube->SetCollisionEnabled(ECollisionEnabled::NoCollision); Tube->SetCastShadow(false);
            Tube->SetUsingAbsoluteLocation(true); Tube->SetUsingAbsoluteRotation(true); Tube->SetUsingAbsoluteScale(true); Tube->RegisterComponent();
            Tube->SetProcMeshSection(0,*Part); R.Skin=UMaterialInstanceDynamic::Create(Lore.PillarSkin->Parent,Tube); Tube->SetMaterial(0,R.Skin); R.Mesh=Tube;
        }
        const double Wide=FMath::Clamp(Away/150.,.45,5.), High=FMath::Clamp(Away*.6,18.,260.), Beat=bCalls?1.+.18*FMath::Sin(S.Clock*5.):1.;
        R.Mesh->SetWorldTransform(FTransform(FRotator(0.,S.Clock*18.,0.),(At-FVector(0.,0.,1.))*100.,FVector(Wide,Wide,High)));
        if(!R.Mesh->IsVisible()) R.Mesh->SetVisibility(true);
        R.Skin->SetVectorParameterValue(TEXT("Tint"),Shade(i)); R.Skin->SetScalarParameterValue(TEXT("Power"),float(1.8*R.Power*Beat*(.45+.75*Game.weather.Daylight())));
        // Lights over the ground, from his feet or his front bumper towards him.
        if(bCalls && Dt>0. && S.Clock>R.Next && !Game.Aloft() && !Game.aboard) {
            const bool bFoot=Game.active==Foot; const double Pace1=FMath::Abs(Me.speed);
            R.Next=S.Clock+(bFoot?.13:.07); const FVector Aim=FVector(At.X-Here.X,At.Y-Here.Y,0.).GetSafeNormal(), Side(-Aim.Y,Aim.X,0.);
            const double First=bFoot?1.2:4.+Pace1*.35, Span=FMath::Clamp(Away-First,1.,bFoot?9.:20.+Pace1*.8), Ahead=First+FMath::Fmod(S.Clock*(bFoot?6.:20.+Pace1),Span);
            R.bLeft=!R.bLeft; const FVector Spot=Here+Aim*Ahead+Side*(R.bLeft?1.:-1.)*(bFoot?.15:.55);
            Effects.Emit(FVector(Spot.X,Spot.Y,Game.Floor(Spot.X,Spot.Y,Here.Z+1.5)+.07),FVector::ZeroVector,Shade(i).CopyWithNewOpacity(.95f),EIslandMask::Halo,bFoot?1.1:.7,bFoot?.17:.42,.02,0.);
        }
    }
}
