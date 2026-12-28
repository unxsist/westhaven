// The hero in the face and the clothes he chose, the friends from the story, and the animals of
// the sea. Their movements live in textures (see IslandHero.inl); here it is decided who does
// what, and one movement flows into the next.
#include "IslandGame.h"
#include "IslandBlokShow.h"
#include "IslandPotloodShow.h"
#include "IslandThuis.h"
#include "IslandSamenGame.h"
#include "IslandFittings.h"
#include "IslandStandIn.h"
#include "IslandStadionShow.h"
#include "IslandWorkshop.h"
#include "IslandSharks.h"
#include "IslandSpelSport.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"

using namespace island;
using namespace IslandHero;

namespace
{
constexpr int Numbers=7;
float RowOf(const FClip& Clip,double Frame)
{
    const double F=FMath::Max(0.,Frame);
    return Clip.First+float(Clip.Loop?FMath::Fmod(F,double(Clip.Frames)):FMath::Min(F,double(Clip.Frames-1)));
}
double Flatly(double X,double Y) { return FMath::Sqrt(X*X+Y*Y); }
FLinearColor Tone(uint32 C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
// The middle of the fish school that belongs to a square of the sea floor, or nothing.
double Chance(int X,int Y,int Salt)
{
    return FMath::Frac(FMath::Abs(FMath::Sin(X*127.1+Y*311.7+Salt*74.7)*43758.5453));
}
}

UInstancedStaticMeshComponent* AIslandPilot::CastMesh(const TCHAR* Path,int Count,float Cull)
{
    auto* Mesh=Path?LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
    if(!Mesh) return nullptr;
    auto* Body=NewObject<UInstancedStaticMeshComponent>(this);
    Body->SetupAttachment(GetRootComponent());
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetStaticMesh(Mesh);
    Body->SetHasPerInstancePrevTransforms(true);
    Body->SetNumCustomDataFloats(Numbers);
    Body->bAffectDistanceFieldLighting=false;
    for(int i=0;i<Count;i++) Body->AddInstance(FTransform(FQuat::Identity,FVector(0.,0.,-90000.)),false);
    if(Cull>0.f) Body->SetCullDistance(Cull);
    Body->RegisterComponent();
    Body->SetVisibility(false);
    return Body;
}

// One movement after the other: `Frame` is where the new one is, the old one runs on while it fades.
void AIslandPilot::Perform(FPuppet& One,const void* Which,double Frame,double Dt,double Fade)
{
    const auto* Clip=static_cast<const FClip*>(Which);
    if(Clip!=One.Clip) {
        One.Old=One.Clip?One.Clip:Which; One.OldAt=One.At; One.OldRate=One.Rate;
        One.Clip=Which; One.Mix=One.Clip==One.Old?1.:0.; One.At=Frame;
    }
    One.Rate=Dt>0.?FMath::Clamp((Frame-One.At)/Dt,0.,90.):0.;
    One.At=Frame;
    One.OldAt+=One.OldRate*Dt;
    One.Mix=Fade<=0.?1.:FMath::Min(1.,One.Mix+Dt/Fade);
    const float A=RowOf(*static_cast<const FClip*>(One.Old?One.Old:Which),One.OldAt),B=RowOf(*Clip,One.At);
    float* C=One.Rows;
    const auto Before=[](float Now,float Was) { return FMath::Abs(Now-Was)<4.f?Was:Now; };
    C[3]=Before(A,C[2]); C[5]=Before(B,C[4]); C[2]=A; C[4]=B;
    C[6]=float(FMath::SmoothStep(0.,1.,One.Mix));
}

// Which of the clips he is in now (every file has a table of its own, so the pointer means nothing elsewhere).
// So by the row it begins at: counted from the start of this table, a clip of another file (tiny or gigantic, on a toy, in the train) was number minus three thousand, and his friend saw him in any odd pose.
int AIslandPilot::HeroClip() const
{
    if(const auto* Clip=static_cast<const FClip*>(Cast2.Hero.Clip)) for(int i=0;i<int(UE_ARRAY_COUNT(Clips));i++) if(Clips[i].First==Clip->First) return i;
    return 0;
}

void AIslandPilot::Stand(FPuppet& One,const FTransform& Place,bool bSeen)
{
    FTransform Now=Aan(Place,&One==&Cast2.Hero && Game.aboard);       // on board of the ship he sails along with her
    if(bSeen && &One!=&Cast2.Hero && InLens(Now.GetLocation()*.01,1.8,.35,One.bSeen?0.:.25)) bSeen=false;       // too close to the lens
    // Just changed into a figure of blocks, or back: he squeezes and stretches like a jelly for half a second.
    if(One.Hup>0.) { One.Hup=FMath::Max(0.,One.Hup-(GetWorld()?FMath::Min(.1,double(GetWorld()->GetDeltaSeconds())):0.)); const double T=1.-One.Hup/.55,Rek=.24*FMath::Sin(T*PI*3.+.9)*FMath::Exp(-2.6*T)*(1.-T); Now.SetScale3D(Now.GetScale3D()*FVector(1.-Rek*.6,1.-Rek*.6,1.+Rek)); }
    // Put somewhere else, or only going fast? A plane does more than three metres in one picture, and that is no jump.
    const double Leap=300.+15000.*(GetWorld()?FMath::Min(.1,double(GetWorld()->GetDeltaSeconds())):0.);
    const bool Far=FVector::DistSquared(Now.GetLocation(),One.Was.GetLocation())>Leap*Leap || !One.bSeen;
    for(auto* Part:One.Body) if(Part) {
        const bool bHead=&One==&Cast2.Hero && Part!=One.Body[1], bOwn=bHead && HeadOff() && OwnSeat.Seated(Game), bSee=bSeen && (!bOwn || SeatShow.bFace);     // he looks out of his own head
        if(bHead) if(const bool bGlass=bOwn && SeatShow.bFace; Part->bVisibleInSceneCaptureOnly!=bGlass) Part->SetVisibleInSceneCaptureOnly(bGlass);      // but in the mirror he sees himself
        // On his feet his shadow goes before him, and that has a head.
        if(bHead) { const bool bShade=bSeen && HeadOff() && !OwnSeat.Seated(Game); if(Part->bHiddenInGame!=bShade) { Part->SetCastHiddenShadow(bShade); Part->SetHiddenInGame(bShade); } }
        if(Part->IsVisible()!=bSee) Part->SetVisibility(bSee);
        if(!bSeen) continue;
        Part->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{Far?Now:One.Was},true,false,false);
        for(int i=0;i<Numbers;i++) Part->SetCustomDataValue(0,i,One.Rows[i],false);       // never "dirty": then he is made anew every picture
    }
    InHand(One,Now,bSeen);
    One.Was=Now; One.bSeen=bSeen;
}

// The telephone, for whoever takes the selfie: it is on the bones of his own hand, and comes and goes with a little plop of its size.
void AIslandPilot::InHand(FPuppet& One,const FTransform& Now,bool bSeen)
{
    const bool bHero=&One==&Cast2.Hero, bWants=bSeen && (bHero?Selfies():One.bPhone);
    if(!bWants && One.Out<=0.) return;
    const double Dt=GetWorld()?FMath::Min(.1,double(GetWorld()->GetDeltaSeconds())):0.;
    One.Out=bSeen?FMath::Clamp(One.Out+(bWants?6.:-6.)*Dt,0.,1.):0.;
    if(!One.Phone && bWants) {
        One.Phone=CastMesh(TEXT("/Game/Generated/Hero/Meshes/SM_hold_child_phone.SM_hold_child_phone"),1,6000.f);
        if(!One.Phone) return;
        One.Phone->SetCastShadow(false);
    }
    if(!One.Phone) return;
    // On the same bones as his clothes.
    UTexture* Card=nullptr; auto* Clothes=One.Body[1]?One.Body[1]:One.Body[0];
    if(Clothes) if(auto* Skin=Clothes->GetMaterial(0)) Skin->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("Bones")),Card);
    for(int i=0;i<One.Phone->GetNumMaterials();i++) { auto* Skin=::Cast<UMaterialInstanceDynamic>(One.Phone->GetMaterial(i)); if(!Skin) Skin=One.Phone->CreateDynamicMaterialInstance(i); if(Skin && Card) Skin->SetTextureParameterValue(TEXT("Bones"),Card); }
    const bool bShow=One.Out>.02 && !(bHero && HeadOff() && OwnSeat.Seated(Game)); const bool bNew=bShow && !One.Phone->IsVisible();
    if(One.Phone->IsVisible()!=bShow) One.Phone->SetVisibility(bShow);
    if(!bShow) return;
    const FVector Palm(-11.5,41.,122.); FTransform At=Now,Old=bNew?Now:One.Was;
    for(FTransform* T:{&At,&Old}) { T->SetLocation(T->TransformPosition(Palm*(1.-One.Out))); T->SetScale3D(T->GetScale3D()*One.Out); }
    One.Phone->BatchUpdateInstancesTransforms(0,TArray<FTransform>{At},TArray<FTransform>{Old},true,false,false);
    for(int i=0;i<Numbers;i++) One.Phone->SetCustomDataValue(0,i,One.Rows[i],false);
}

// He wears what was chosen in the dressing room; while the launch centre has him in its white suit he wears
// that, with the helmet, but only for as long as it lasts: his own choice and his save never hear of it.
void AIslandPilot::DressHero()
{
    auto& C=Cast2;
    Look Suited=Saga.look;
    if(Game.space.suit && !bDress) {
        Suited.outfit=int(EOutfit::Astronaut); Suited.hat=int(EHat::Astronaut);
        Suited.top=Suited.lower=Suited.shoes=Suited.hatTint=0;
    }
    // Who has sat on the throne wears the crown for a while.
    else if(Plek.Crowned>0. && !bDress) { Suited.hat=int(EHat::Crown); Suited.hatTint=0; }
    // Nobody goes to bed in a helmet: his head has to go into the pillow.
    else if(Game.slaap.On() && !bDress) Suited.hat=int(EHat::None);
    // With the frying pan in his hand he wears the hat of a cook: IslandPanShow.cpp puts it on.
    else if(Game.pan.holds && !bDress) Suited.hat=int(EHat::None);
    // At the wheel of his ship he is the captain, with the cap.
    else if(Game.helming && !bDress) { Suited.hat=int(EHat::Pilot); Suited.hatTint=0; }
    // In the stadium he wears the shirt of his team, with his name on the back, for as long as he is on the pitch.
    const int Kit=Grounds && !bDress?Grounds->KitMark():0;
    if(Kit>0) { Suited.outfit=Kit; Suited.top=Suited.lower=Suited.shoes=0; if(Plek.Crowned<=0.) Suited.hat=0; }
    // Whoever drives the sleigh of the Kerstman wears his hat, for as long as the ride lasts.
    if(Game.active!=Foot && Game.Ride().trick==Trick::Gift && !bDress) { Suited.hat=int(EHat::Santa); Suited.hatTint=0; }
    const Look& L=Suited;
    // On the island of blocks he is made of blocks himself, in the same clothes and colours (IslandBlokLevenShow.cpp).
    const Pose& Hier=Game.Player(); const bool Blok=!bDress && !bGarage && Kit<=0 && BlokShow && BlokShow->Mens(UIslandBlokShow::Zelf,FVector(Hier.x,Hier.y,Hier.z));
    if(C.bDressed && C.Worn==L && C.bBlok==Blok) return;
    const bool Wisselt=C.bDressed && C.bBlok!=Blok && C.Hero.bSeen; C.bBlok=Blok; TArray<FLinearColor> Bont;
    const int Head=FMath::Clamp(L.head,0,int(EHead::Count)-1),Outfit=FMath::Clamp(L.outfit,0,int(EOutfit::Count)-1),Hat=FMath::Clamp(L.hat,0,int(EHat::Count)-1);
    FPart Shirt=Outfits[0]; Shirt.Mesh=FStadionShow::Shirt();
    const FPart* Wanted[]={&Heads[Head],Kit>0?&Shirt:&Outfits[Outfit],&Hats[Hat]};
    const FTransform Old=C.Hero.Was;
    const bool Hoed=Wanted[2]->Mesh && Hat!=int(EHat::Snorkel);
    for(int k=0;k<3;k++) {
        auto*& Part=C.Hero.Body[k];
        auto* Mesh=Wanted[k]->Mesh?LoadObject<UStaticMesh>(nullptr,Wanted[k]->Mesh):nullptr;
        bool bVierkant=false; if(Blok && UIslandBlokShow::Kaal(Wanted[k]->Mesh)) Mesh=nullptr; if(Blok && Mesh) if(auto* Van=UIslandBlokShow::Deel(Wanted[k]->Mesh,Hoed)) { Mesh=Van; bVierkant=true; }
        if(!Mesh) { if(Part) { Part->SetVisibility(false); Part->DestroyComponent(); Part=nullptr; } continue; }
        if(!Part || Part->GetStaticMesh()!=Mesh) {
            if(Part) Part->DestroyComponent();
            Part=CastMesh(*Mesh->GetPathName(),1,0.f);
            C.Hero.bSeen=false;
            for(int i=0;i<Part->GetNumMaterials();i++) Part->CreateDynamicMaterialInstance(i);
        }
        // The first choice is how it was made. The others are his own colours.
        FLinearColor Tint[4]; for(int i=0;i<4;i++) Tint[i]=Wanted[k]->Tint[i];
        const FLinearColor Skin=Tone(Dye(EDye::Skin,L.skin));
        if(k==0) { Tint[0]=Skin; Tint[1]=Tone(Dye(EDye::Hair,L.hair)); }
        if(k==1) {
            Tint[3]=Skin;
            if(L.top>0) Tint[0]=Tone(Dye(EDye::Top,L.top));
            if(L.lower>0) Tint[1]=Tone(Dye(EDye::Lower,L.lower));
            if(L.shoes>0) Tint[2]=Tone(Dye(EDye::Shoes,L.shoes));
        }
        if(k==2 && L.hatTint>0) Tint[0]=Tone(Dye(EDye::Hat,L.hatTint));
        if(k==0) Bont={Tint[0],Tint[1]}; if(k==1) { const FLinearColor Huid=Bont.Num()?Bont[0]:Skin,Haar=Bont.Num()>1?Bont[1]:Skin; Bont={Tint[2],Tint[1],Tint[1],Tint[0],Tint[0],Huid,Haar}; }      // from his shoes up: for the moment that he changes
        static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")};
        Wire(Part);
        for(int i=0;i<Part->GetNumMaterials();i++) if(auto* Skin2=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(i))) {
            for(int s=0;s<4;s++) Skin2->SetVectorParameterValue(Slots[s],Tint[s]);
            if(k==0) Skin2->SetScalarParameterValue(TEXT("HideHair"),bVierkant?UIslandBlokShow::HaarWeg(Hat):Hats[Hat].HideHair);
            if(k==1 && Kit>0) Grounds->Kit(Skin2);
            Skin2->SetForceMipLevelsToBeResident(true,true,30.f,0,true);       // sharp at once: no blurred or black boy in the first pictures of a game or of a new coat
        }
    }
    C.Hero.Was=Old;
    C.Worn=L; C.bDressed=true;
    if(Wisselt) { C.Hero.Hup=.55; BlokShow->Wissel(FVector(Hier.x,Hier.y,Hier.z)*100.,1.5*HeroTall,Bont); }
}

// False when his models are not there: then the older figure is drawn.
bool AIslandPilot::AnimateCast(double Dt,bool Seen)
{
    auto& C=Cast2;
    if(!bDress) RingUp(Dt);
    if(C.bMissing) return false;
    if(!C.bDressed && !LoadObject<UStaticMesh>(nullptr,Heads[0].Mesh,nullptr,LOAD_NoWarn|LOAD_Quiet)) { C.bMissing=true; return false; }
    DressHero(); HeroGrows(Dt);
    // Hide and seek: he is a crate now, and sits inside it.
    if(const int Is=!bDress && Seen?int(Game.romp.guise):0; Samen && (Is || Samen->Guises[FMath::Max(0,Samen->Link.slot)&7].What)) {
        const Pose& Me=Game.Player();
        if(SamenGuise(FMath::Max(0,Samen->Link.slot),Is,FVector(Me.x,Me.y,Me.z),Me.yaw,FMath::Abs(Me.speed),Dt)) { C.Time+=Dt; Stand(C.Hero,C.Hero.Was,false); C.bAway=true; return true; }
    }
    if(!bDress && SamenCheers(Dt)) return true;
    if(!bDress && Seen && (SeatAtKlein(Dt) || SeatAtFair(Dt) || SeatAtDino(Dt) || SeatAtDier(Dt) || SeatInTrain(Dt) || SeatOnLine(Dt) || SeatAtWeide(Dt) || SeatAtWerf(Dt) || SeatAtDorp(Dt) || SeatInTocht(Dt) || SeatAtRegie(Dt) || SeatAtFriend(Dt))) return true;
    if(!bDress && !Seen) {
        // Out of sight, or sitting where he can be seen: at the wheel of something open.
        FTransform Place; bool bWheel=false,bStands=false;
        const bool Open=SeatHero(Place,bWheel,bStands,SeatOf(Place,bWheel,bStands));      // from his own seat he sees his own hands (IslandSeatShow.cpp)
        if(Open) {
            Place=HeroHops(Place,true,Dt);
            const EClip Sits=bStands?EClip::Idle:bWheel?EClip::Drive:EClip::Ride;
            Perform(C.Hero,&Clips[int(Sits)],C.Time*30.,Dt,0.);
            Enliven(C.Hero,int(Sits),C.Time*30.,-1.,Dt,C.bAway?0.:.3,Place,true);
        }
        C.Time+=Dt;
        Stand(C.Hero,Place,Open);
        C.bAway=!Open;
        return true;
    }
    C.Time+=Dt;
    const auto& M=Game.motion;
    const Pose& P=Game.Player();
    const double Speed=FMath::Abs(M.gait), Size=HeroTall;
    const auto Clip=[&](EClip Which) { return &Clips[int(Which)]; };
    const FClip* Now=Clip(EClip::Idle);
    double Frame=C.Time*30., Fade=.2, Rise=-1., Lean=0., About=0.;       // centimetres up, degrees, and the height he turns about
    const double Depth=Game.Under();
    const bool Slides=Game.Sliding() && !Game.chutes[Game.riding].called, Round=Game.riding>=0 && Game.chutes[Game.riding].called;
    const bool Pole=Slides && P.pitch<-1.3;
    if(Lore.Cheered!=C.Cheers) { C.Cheers=Lore.Cheered; C.Cheer=2.2; }
    C.Cheer=FMath::Max(0.,C.Cheer-Dt);
    C.Dance=FMath::Max(0.,C.Dance-Dt);
    bool bFeet=false;                 // on his feet on the ground, with nothing special to do
    if(bDress) {
        Now=&Clips[MirrorPose(Dt,Frame,Fade)];
    } else if(Slides || Round) {
        Now=Clip(EClip::Ride); Rise=Round?-SeatHeight*HeroTall+(Game.Lifting() || Game.Swinging()?0.:70.):-SeatHeight*HeroTall+10.; Lean=Slides || Game.Swinging()?FMath::RadiansToDegrees(P.pitch)*.8:0.; About=SeatHeight;
        if(Round && Game.Lifting()) { Now=Clip(EClip::Wave); Rise=0.; }
        // Straight down is a pole and not a slide: upright behind it, holding on above his head.
        if(Pole) { Now=Clip(EClip::Chute); Rise=0.; Lean=0.; }
        if(Game.OnVine()) { Now=Clip(EClip::Chute); Rise=0.; Lean=FMath::RadiansToDegrees(P.pitch); About=130.; }      // he hangs on a liana by his hands
        // Under the cable from his tree house: both hands on the bar, his legs trailing and kicking.
        if(Slides && (!FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"kabelbaan") || !FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"stadskabel") || !FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"schatkabel"))) { Now=Clip(EClip::Chute); Rise=0.; Lean=-20.-7.*FMath::Sin(C.Time*3.1); About=165.; Fade=.12; }
    } else if(Game.blokken.InKar()) {
        // In the mine cart: he sits on the bottom, and his head and hands look over the edge.
        Now=Clip(EClip::Ride); Rise=-SeatHeight*HeroTall+4.; Lean=FMath::RadiansToDegrees(P.pitch)*.9; About=SeatHeight; Fade=.2;
    } else if(Game.blokken.Glijdt()) {
        // Down the slide of ice on the island of blocks: he sits, and leans back.
        Now=Clip(EClip::Ride); Rise=-SeatHeight*HeroTall+6.; Lean=-16.; About=SeatHeight; Fade=.25;
    } else if(Game.slaap.On() && Game.hoist<.4) {
        // In bed: flat on his back, his head on the pillow (IslandSlaap.h).
        Now=Clip(EClip::Idle); Fade=.3; About=BodyMiddle*HeroTall; Rise=11.*HeroTall-About; Lean=90.;
    } else if(Game.throne>.1) {
        // On the throne of the castle: the seat is 74 centimetres high.
        Now=Clip(EClip::Ride); Rise=74.-SeatHeight*HeroTall; Fade=.3; About=SeatHeight;
    } else if(Game.drijf.mine>=0 && Game.hoist<=0.) {
        // Astride a blow-up animal in the pool: up and down with it, and both arms up when it leaps.
        const auto& Toy=Game.drijf.toys[size_t(Game.drijf.mine)];
        Now=Clip(EClip::Ride); Rise=30.-SeatHeight*HeroTall-5.*(1.-FMath::Clamp(Toy.up*4.,0.,1.))+2.*FMath::Sin(C.Time*1.7+Game.drijf.mine*2.1); About=SeatHeight; Lean=FMath::RadiansToDegrees(Toy.nod); Fade=.2;
    } else if(Game.dek.does==DekGame::Climb) {
        // On the climbing wall: the front crawl, stood on end, reaches from hold to hold (IslandDek.cpp). Swung away or let down he hangs on his rope.
        const DekGame& D=Game.dek;
        if(D.off>.12 || D.offSpeed>.5 || D.lowering) { Now=Clip(EClip::Chute); Fade=.14; Lean=D.lowering?-10.:-22.*FMath::Min(1.,D.off/.8); About=BodyMiddle; }
        else if(D.bell>=0) { Now=Clip(EClip::Cheer); Fade=.25; }
        else { Now=Clip(EClip::Crawl); Frame=D.climbed/1.02*Now->Frames; Lean=84.; About=BodyMiddle; Rise=100.-WaterLine*HeroTall-6.; Fade=.2; }
    } else if(Game.dek.does==DekGame::Surf) {
        // Knees bent on his board, arms wide; small and round while he turns over in the air.
        const DekGame& D=Game.dek;
        About=BodyMiddle; Fade=.16;
        if(D.trick>0. && D.trickKind==1 && D.trick>.12 && D.trick<.86) Now=Clip(EClip::Ride);
        else if(D.air>.35) Now=Clip(EClip::Air);
        else { Now=Clip(EClip::Land); Frame=.30*Now->Frames+1.1*FMath::Sin(C.Time*5.)+3.*FMath::Abs(D.carve); Lean=-4.; }
    } else if(Game.toneel.On()) {
        // On stage he runs along the boards, leaps with his arms wide, bows, and makes magic with both hands up; else he dances.
        const Toneel& S=Game.toneel;
        const double K=S.act==Toneel::None?0.:S.t/S.time;
        Fade=.10;
        if(S.act==Toneel::Step1) { Now=Clip(EClip::Run); C.Step=FMath::Frac(C.Step+Dt*1.55); Frame=C.Step*Now->Frames; }
        else if(S.act==Toneel::Leap) { Now=Clip(K<.10?EClip::Jump:K<.80?EClip::Cheer:EClip::Land); if(K<.10) Frame=JumpOff; else if(K<.80) Frame=.45*Now->Frames; else Frame=(K-.80)*3.*Now->Frames; }
        else if(S.act==Toneel::Bow) { Now=Clip(EClip::Land); Frame=.16*Now->Frames; Lean=-34.*S.lean; Fade=.16; About=S.kind==1?0.:18.; }
        else if(S.act==Toneel::Magic) { Now=Clip(EClip::Wave); Frame=(.25+.30*FMath::Sin(K*PI))*Now->Frames; if(K>.36) { Now=Clip(EClip::Cheer); Frame=C.Time*30.; } }
        else Now=Clip(EClip::Dance);
    } else if(Game.space.trip==Spaceport::Floating && !Game.ruimte.walks) {
        // Weightless at the space station: he swims through nothing, and treads it when he holds still.
        const Spaceport& Port=Game.space;
        const double Drift=FMath::Sqrt(FMath::Square(Port.vx)+FMath::Square(Port.vy)+FMath::Square(Port.vz));
        Fade=.45;
        if(Drift>.7) { Now=Clip(EClip::Crawl); C.Stroke+=Dt*30.*FMath::Clamp(Drift/FMath::Max(.1,double(Now->Speed))*.5,.45,1.5); Frame=C.Stroke; Rise=70.+6.*FMath::Sin(C.Time*1.3); Lean=8.*FMath::Sin(C.Time*.6); About=BodyMiddle; }
        else { Now=Clip(EClip::Tread); Rise=40.+9.*FMath::Sin(C.Time*1.1); Lean=6.*FMath::Sin(C.Time*.45); About=BodyMiddle; }
    } else if(Game.Brink()>-1.e8) {
        // Out of the water, over the edge: his hands on it, a knee, and he stands (Climb in IslandGrijp.inl).
        Fade=.25;
    } else if(Game.Swimming()) {
        Fade=.3;
        // His feet hang a metre under the surface in the game; the figure has its own water line.
        const double Float=100.-WaterLine*HeroTall;
        if(Game.raft.band>.5) { Now=Clip(EClip::Ride); Rise=62.-SeatHeight*HeroTall+2.*FMath::Sin(C.Time*2.1); About=SeatHeight; Lean=5.*FMath::Sin(C.Time*2.7)*FMath::Min(1.,Game.raft.pace*.2)-8.; }      // in his ring, legs over the edge
        else if(Depth>.35) { Now=Clip(EClip::Dive); C.Stroke+=Dt*30.*(.55+.75*FMath::Min(2.,Speed/1.6)); Frame=C.Stroke; Rise=20.; Lean=FMath::RadiansToDegrees(P.pitch); About=BodyMiddle; }
        else if(Speed>.45) { Now=Clip(EClip::Crawl); C.Stroke+=Dt*30.*FMath::Clamp(Speed/Now->Speed*.75,.6,1.9); Frame=C.Stroke; Rise=Float+2.*FMath::Sin(C.Time*1.9); About=BodyMiddle; }
        else { Now=Clip(EClip::Tread); Rise=Float+2.5*FMath::Sin(C.Time*1.7); About=BodyMiddle; }
    } else if(Game.skydive) { Now=Clip(EClip::Fall); Rise=30.; Fade=.35; Lean=-6.; About=BodyMiddle; }
    else if(Game.chute) { Now=Clip(EClip::Chute); Fade=.4; }
    else if(HeroHopping()) { Now=Clip(EClip::Air); Fade=.18; }
    else if(Game.airborne || Game.airTime>.06) {
        Now=Clip(EClip::Air); Fade=.22;
        if(Game.airTime<.16 && P.vz>1.) { Now=Clip(EClip::Jump); Frame=JumpOff+Game.airTime*20.; Fade=.16; }
        // High above the trampoline: head over heels, rolled up small (IslandSim.cpp, BounceUp).
        if(Game.salto>0. && Game.salto<.94) { About=BodyMiddle; if(Game.salto>.14) { Now=Clip(EClip::Ride); Fade=.12; } }
    } else if(((Game.pet.stroking>0. && Game.pet.doing==Pet::Doing::Stroke && Game.pet.strokedBy<0) || Game.company.pats>0.) && Speed<.5) {
        // Down on his haunches, one hand on his dog.
        Now=Clip(EClip::Land); Frame=.30*Now->Frames+.5*FMath::Sin(C.Time*7.); Fade=.22; Lean=-9.; About=0.;
    } else if(Game.dinos.petting>0. && Game.active==Foot && Speed<.5) {
        // One hand up against the side of something enormous; down on his haunches for a little one.
        const auto& B=Game.dinos.all[size_t(FMath::Max(0,Game.dinos.pats))];
        if(B.breed==dino::Breed::Baby || B.breed==dino::Breed::Klein) { Now=Clip(EClip::Land); Frame=.30*Now->Frames+.5*FMath::Sin(C.Time*7.); Fade=.22; Lean=-9.; }
        else Fade=.25;                                          // his hand is on it: HandsBusy, IslandAlive.cpp
        About=0.;
    } else if(Game.dieren.petting>0. && Game.active==Foot && Speed<.5) {
        double High=1.; Game.dieren.Geaaid(&High);          // the same for his own animals, and the wild ones: down for a small one, and for the rest HandsBusy
        if(High<.62) { Now=Clip(EClip::Land); Frame=.30*Now->Frames+.5*FMath::Sin(C.Time*7.); Fade=.22; Lean=-9.; } else Fade=.25;
        About=0.;
    } else if(Game.dieren.Reikt() && Game.active==Foot && Speed<.8) {               // he holds something good out to an animal, quite still: low for a small one
        Fade=.2; if(Game.dieren.hoogte<.56) { Now=Clip(EClip::Land); Frame=.30*Now->Frames+.2*FMath::Sin(C.Time*1.5); Lean=-9.; } About=0.;
    } else if(VlinderKomt() && Speed<.12) { Now=Clip(EClip::Wave); Frame=.42*Now->Frames+.25*FMath::Sin(C.Time*1.7); Fade=.5; About=0.;      // a butterfly: he holds his hand quite still
    } else if(M.landing>0. && Speed<1.6) { Now=Clip(EClip::Land); Frame=(1.-FMath::Clamp(M.landing/.28,0.,1.))*Now->Frames; Fade=.16; }
    else if(Speed>.12) {
        Now=Clip(Speed<2.1?EClip::Walk:Speed<4.2?EClip::Run:EClip::Sprint);
        // The steps are those of the simulation, that he hears and that rock the camera: Enliven takes the time from there.
        Frame=FMath::Frac(M.stride); Fade=.2; bFeet=true;
    } else if(Game.dek.throwing>0.) { Now=Clip(EClip::Cheer); Fade=.08; }
    else if(C.Dance>0.) Now=Clip(EClip::Dance);
    else if(C.Cheer>0.) Now=Clip(EClip::Cheer);
    else bFeet=true;
    if(Now->Loop && Now->Speed<=0. && !bDress) Frame=C.Time*30.;
    if(!bDress) { int Which=0; if(Whimsy(Dt,Speed,bFeet && HeroDuo.What==EDuo::None,Which,Frame,Fade)) Now=&Clips[Which]; }
    if(!bDress) { int Which=0; if(HeroTogether(Which,Frame)) { Now=&Clips[Which]; Fade=.16; Rise=-1.; Lean=0.; } }
    const bool Goes=Now==Clip(EClip::Walk) || Now==Clip(EClip::Run) || Now==Clip(EClip::Sprint);
    if(C.bAway || !C.Hero.bSeen) HeroForgets();
    if(C.bAway) { Fade=0.; C.bAway=false; }      // out of the capsule or the rocket: straight into the pose he has now
    Perform(C.Hero,Now,Goes && Speed>.12?Frame*Now->Frames:Frame,Dt,Fade);
    const auto Shows=[&](const FTransform& Place) { Enliven(C.Hero,int(Now-Clips),Frame,Goes && Speed>.12?Speed:Goes?-1.:0.,Dt,Fade,Place,false); Stand(C.Hero,Place,!Grounds || !Grounds->StandsIn()); };
    // Higher, lower and over: it begins softly too. (At full speed from the first picture his head jumped up when he began to swim.)
    const auto Eases=[Dt](double& At,double& Pace,double Goal,double Omega) {
        if(Dt<=0.) { At=Goal; Pace=0.; return; }
        const double Step=FMath::Min(Dt,.1), E=FMath::Exp(-Omega*Step), D=At-Goal, V=Pace+Omega*D; At=Goal+(D+V*Step)*E; Pace=(Pace-Omega*V*Step)*E;
    };
    Eases(C.Pose,C.PoseV,Rise,18.); Eases(C.Tilt,C.TiltV,Lean,14.);
    // While he pulls himself up out of the water he hangs before the edge: in the game he is already under it, and his head went through the planks.
    double Shy=0.; const double Edge=Game.Brink();
    if(Edge>-1.e8 && P.z<Edge-.12) for(double D=-.7;D<.5;D+=.05) if(Game.Floor(P.x+D*FMath::Cos(P.yaw),P.y+D*FMath::Sin(P.yaw),Edge+.1)>Edge-.15) { Shy=(.36-D)*100.*FMath::Clamp((Edge-P.z)/.45,0.,1.); break; }
    C.Behind+=((Pole?27.:Shy)-C.Behind)*(Dt<=0.?1.:1.-FMath::Exp(-Dt*(Shy>C.Behind?26.:10.)));
    if(bDress) { FTransform Stand2=FTransform(FRotator(0.,-90.,0.))*Wardrobe.Stand; Stand2.SetScale3D(FVector(HeroTall)); Shows(Stand2); return true; }
    // The figure looks along +Y, the game along +X. He leans into a bend from his feet, and dives about his middle.
    double Over=Game.salto>0.?-360.*Game.saltoWay*FMath::SmoothStep(0.,1.,1.-Game.salto):0., Round2=0.;
    if(Game.kussen.reel<.62) Round2=360.*Game.kussen.way*FMath::SmoothStep(0.,1.,Game.kussen.reel/.62);         // a pillow on his ear: once round
    if(Game.space.trip==Spaceport::Floating && !Game.ruimte.rides && !Game.ruimte.walks && Game.ruimte.roll<Ruimte::RollTime) Over=360.*FMath::SmoothStep(0.,1.,Game.ruimte.roll/Ruimte::RollTime);      // three puffs in a row: head over heels
    if(Game.dek.does==DekGame::Surf) {
        // He stands sideways on his board; a trick turns him once or twice round, or head over heels.
        const DekGame& D=Game.dek;
        Round2=28.;
        if(D.trick>0.) { const double S=360.*FMath::SmoothStep(0.,1.,D.trick); if(D.trickKind==1) Over=S; else Round2+=S*D.trickWay*(D.trickKind==2?2.:1.); }
    }
    const FVector Middle(0.,0.,About);
    const double Own=OwnEyes.in>.4 && HeadOff()?1.:0.;             // he looks down at himself: straight up, turned the way he looks, a hand behind his eyes
    // His soles on the asphalt as it is drawn, a hand above the ground that the simulation knows. In the air that fades.
    const double Sole=Game.Swimming() || Game.space.trip==Spaceport::Floating?0.:RoadDeck.Rise(P.x,P.y,Game.Floor(P.x,P.y,P.z));
    SoleLift+=(Sole-SoleLift)*(Dt<=0. || !C.Hero.bSeen?1.:1.-FMath::Exp(-Dt*(Game.airborne?6.:26.)));
    const bool OnFeet=!Slides && !Round && !Game.blokken.Glijdt() && !Game.blokken.InKar() && !Game.airborne && Game.airTime<=.06 && !Game.Swimming() && !Game.slaap.On() && Game.space.trip!=Spaceport::Floating;
    double Yaw=P.yaw,Z=P.z+SoleLift,Forward=0.,Aside=0.;
    HeroWeighs(Dt,Speed,OnFeet,SoleLift,Yaw,Z,Forward,Aside);
    const FRotator Turn(C.Tilt+Over+(OnFeet?0.:-FMath::RadiansToDegrees(M.squat)*.6)+Forward,FMath::RadiansToDegrees(Yaw+HeroSpin(Dt))+Round2,Aside);
    const FVector At=FVector(P.x,P.y,Z)*100.+FVector(-C.Behind*FMath::Cos(P.yaw),-C.Behind*FMath::Sin(P.yaw),C.Pose)+Middle-Turn.RotateVector(Middle);
    FTransform Place=FTransform(FRotator(0.,-90.,0.))*FTransform(Turn,At);
    if(Game.slaap.On() && FMath::Abs(Game.slaap.turn)>.01) { const FVector Heart=FVector(P.x,P.y,P.z)*100.+FVector(0.,0.,11.*HeroTall); Place=Place*FTransform(-Heart)*FTransform(FQuat(FVector::ForwardVector,-Game.slaap.turn*.75))*FTransform(Heart); }     // he turns over
    // With somebody else he stands where that puts him; afterwards he comes back to himself.
    C.Beside+=((HeroDuo.What!=EDuo::None && HeroDuo.bPlaced?1.:0.)-C.Beside)*(Dt<=0.?1.:1.-FMath::Exp(-Dt*(HeroDuo.bPlaced?60.:9.)));
    if(HeroDuo.bPlaced) { C.BesideAt=HeroDuo.Own; if(HeroDuo.What!=EDuo::Piggyback || HeroDuo.bFirst) { FVector Here=C.BesideAt.GetLocation(); Here.Z=At.Z; C.BesideAt.SetLocation(Here); } C.BesideAt=C.BesideAt.GetRelativeTransform(Place); }
    if(C.Beside>.003 && !Game.Swimming()) { FTransform Part; Part.Blend(FTransform::Identity,C.BesideAt,float(FMath::Min(1.,C.Beside))); Place=Part*Place; }
    Place.SetScale3D(FVector(HeroTall));
    if(Own>0. && !Game.Swimming()) {
        const double Way=OwnEyes.body;
        Shows(FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(0.,FMath::RadiansToDegrees(Way),0.),FVector(P.x,P.y,P.z+SoleLift)*100.+FVector(-11.*FMath::Cos(Way),-11.*FMath::Sin(Way),FMath::Max(0.,C.Pose))));
    } else Shows(HeroHops(Place,false,Dt));
    return true;
}

// What he sits on, in the world. The body of a ride bobs in its springs, leans and sinks, and he goes along with it: on the frame
// under it he slid through his seat at every bump.
FTransform AIslandPilot::RideBody() const
{
    const FTransform Ride=Rides[Game.active]->GetComponentTransform();
    if(const FRig* Own=RigOf(Game.active); Own && Own->Root) {
        // The cab of the excavator turns, and he turns along.
        if(Own->Kind==Work::Digger && Own->Limb[limb::House]) return Own->Limb[limb::House]->GetComponentTransform();
        FTransform Kop; const bool bKop=BlokShow && BlokShow->Rit && BlokShow->Rit->Hoofd(Own->Root,Game.Ride().id,true,Kop);      // he sits in the head of the block robot
        return bKop?Kop*Own->Body->GetComponentTransform():Own->Body?FTransform(-Own->Rest)*Own->Body->GetComponentTransform():Own->Root->GetComponentTransform();
    }
    const int Story=Game.active==Trail?0:Game.active==Striker?1:Game.active==Rally?2:Game.active==Rio?3:-1;
    return Story>=0 && Bodies[Story]?FTransform(-RestOffsets[Story])*Bodies[Story]->GetComponentTransform():Ride;
}

// Where he sits in a ride without a roof, in the world. The table gives metres from the middle of the ride: ahead, to the right, up to the seat.
bool AIslandPilot::SeatIn(const Model& Type,double* Saddle,bool& bWheel,bool& bStands)
{
    // Back is how far he leans back, in degrees; below nothing he bends over the bars. The hands of Drive are 26 cm ahead of and 34 cm above the seat.
    static const struct { const char* Id; double X,Y,Z; bool bWheel,bUp; double Back; } Seats[]={
#include "IslandSeats.inl"
    };
    for(const auto& S:Seats) if(!FCStringAnsi::Strcmp(S.Id,Type.id)) {
        Saddle[0]=S.X; Saddle[1]=S.Y; Saddle[2]=S.Z; Saddle[3]=S.Back; bWheel=S.bWheel; bStands=S.bUp;
        return true;
    }
    // Behind glass: the imported model knows where its driver sits (IslandFittings.h).
    if(const Fitting* Fits=FittingOf(Type.body?Type.body:Type.id); Fits && Fitting::Has(Fits->seat) && !Type.shifts) {
        Saddle[0]=Fits->seat[0]+.05; Saddle[1]=Fits->seat[1]; Saddle[2]=Fits->seat[2]-.10; Saddle[3]=8.; bWheel=true; bStands=false;
        return true;
    }
    if(standin::Stands(Type,Saddle)) { bWheel=false; bStands=true; return true; }
    return false;
}
bool AIslandPilot::GuestOf(const Model& Type,int Place,FGuestSpot& Spot)
{
    bool bWheel=false; Spot.Ride=Type.id; Spot.Body=Type.body;
    return SeatIn(Type,Spot.Driver,bWheel,Spot.bDriverStands) && GuestPlaceOf(Type.id,Type.body,Spot.Driver,Spot.bDriverStands,Place,Spot.At);
}
FTransform AIslandPilot::GuestAt(const FGuestSpot& Spot,const FTransform& Ride)
{
    const FRotator Lean(Spot.At.Back,Spot.At.Yaw,0.);
    FTransform At=FTransform(FRotator(0.,-90.,0.))*FTransform(Lean,FVector(Spot.Ahead(),Spot.At.Y,Spot.At.Z)*100.-Lean.RotateVector(FVector(0.,0.,Spot.bUp()?0.:SeatHeight*Spot.Big)))*Ride;
    At.SetScale3D(FVector(Spot.Big)); return At;
}
void AIslandPilot::GuestHero(const FGuestSpot& Spot,const FTransform& Ride,double Dt,bool bSeen)
{
    auto& C=Cast2; C.Time+=Dt;
    const FTransform Place=HeroHops(GuestAt(Spot,Ride),true,Dt);
    const EClip Sits=Spot.bUp()?EClip::Idle:EClip::Ride;
    Perform(C.Hero,&Clips[int(Sits)],C.Time*30.,Dt,.25);
    HeroGuest=&Spot; Enliven(C.Hero,int(Sits),C.Time*30.,-1.,Dt,C.Hero.bSeen?.3:0.,Place,true); HeroGuest=nullptr;
    Stand(C.Hero,Place,bSeen);
    C.bAway=true;
}
FTransform AIslandPilot::SeatAt(const char* Id,const double* Saddle,bool bStands,double Tall,const FTransform& Ride)
{
    const FRotator Lean(Saddle[3],0.,0.);
    const double Big=BigIn(Id,Tall); const FVector At=FVector(Saddle[0],Saddle[1],Saddle[2])*100.-Lean.RotateVector(FVector(0.,0.,bStands?0.:SeatHeight*Big));
    FTransform Place=FTransform(FRotator(0.,-90.,0.))*FTransform(Lean,At)*Ride; Place.SetScale3D(FVector(Big)); return Place;
}
bool AIslandPilot::SeatOf(FTransform& Place,bool& bWheel,bool& bStands,double* Saddle) const
{
    if(Game.active==Foot || Game.space.aboard) return false;
    double Own[4]={0.,0.,0.,0.};
    if(!SeatIn(Game.Ride(),Own,bWheel,bStands)) return false;
    Place=SeatAt(Game.Ride().id,Own,bStands,HeroTall,RideBody());
    if(Saddle) for(int i=0;i<4;i++) Saddle[i]=Own[i];
    return true;
}

// ---------------------------------------------------------------- the astronauts at the space station
// Two grown-ups in the same white suit as his, at work outside the station: they wave when he floats near.
// The suits in the niches of the suit room (Tools/space/build.py): the same white suit and helmet as his and the
// astronauts', grown-up size, empty, each on its hook with the helmet just under it. Made once, when he comes near.
void AIslandPilot::HangSuits()
{
    auto& C=Cast2;
    if(C.bMissing || SuitRack[0] || !Camera) return;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    if(FVector::Dist2D(Eye,FVector(RocketX-21.,RocketY+140.,0.))>150.) return;
    constexpr int Hooks=7;                      // build.py: seven niches from x -29.3, 2.4 m apart, at y 131
    const FPart* Wanted[2]={&Outfits[int(EOutfit::Astronaut)],&Hats[int(EHat::Astronaut)]};
    for(int k=0;k<2;k++) {
        SuitRack[k]=CastMesh(Wanted[k]->Mesh,Hooks,5000.f);
        if(!SuitRack[k]) return;
        static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")};
        for(int m=0;m<SuitRack[k]->GetNumMaterials();m++) if(auto* Paint=SuitRack[k]->CreateDynamicMaterialInstance(m))
            for(int t=0;t<4;t++) Paint->SetVectorParameterValue(Slots[t],k==0 && t==3?Wanted[0]->Tint[0]:Wanted[k]->Tint[t]);   // no hands in it: white
    }
    // Standing straight, arms down: the first frame of standing still. The helmet's top hangs at the hook (F + 2.42).
    const float Row=RowOf(Clips[int(EClip::Idle)],0.);
    constexpr double Scale=1.35, Top=3.05+2.42;
    const double Foot=Top-Scale*Hats[int(EHat::Astronaut)].High.Z*.01;
    TArray<FTransform> Hang;
    for(int i=0;i<Hooks;i++) Hang.Add(FTransform(FRotator::ZeroRotator,FVector(RocketX-29.3+(i+.5)*2.4,RocketY+131.,Foot)*100.,FVector(Scale)));
    for(auto* Part:SuitRack) {
        // Where they were the frame before is set too: otherwise the way up from where CastMesh parked them (900 m
        // down) stays their motion for good, and they are drawn as a long smear.
        Part->BatchUpdateInstancesTransforms(0,Hang,Hang,true,false,true);
        for(int i=0;i<Hooks;i++) {
            const float Data[Numbers]={float(Chance(i,3,11)),1.f,Row,Row,Row,Row,1.f};
            for(int d=0;d<Numbers;d++) Part->SetCustomDataValue(i,d,Data[d],false);
        }
    }
    for(auto* Part:SuitRack) { Part->MarkRenderStateDirty(); Part->SetVisibility(true); }
}

void AIslandPilot::AnimateSpacemen(double Dt)
{
    auto& C=Cast2;
    HangSuits();
    if(C.bMissing || !SpaceHull) return;
    const bool Up=SpaceHull->IsVisible();
    static const struct { double X,Y,Z,Yaw,Pitch,Roll,Head; } Where[2]={{-9.,5.2,4.2,40.,18.,24.,1.},{15.,-5.4,-2.6,-120.,-22.,-16.,7.}};
    for(int i=0;i<2;i++) {
        FPuppet& One=C.Spacemen[i];
        if(!Up) { if(One.bSeen) Stand(One,One.Was,false); continue; }
        if(!One.Body[0]) {
            const FPart* Wanted[]={&Heads[int(Where[i].Head)],&Outfits[int(EOutfit::Astronaut)],&Hats[int(EHat::Astronaut)]};
            for(int k=0;k<3;k++) {
                One.Body[k]=CastMesh(Wanted[k]->Mesh,1,0.f);
                if(!One.Body[k]) continue;
                static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")};
                for(int m=0;m<One.Body[k]->GetNumMaterials();m++) if(auto* Paint=One.Body[k]->CreateDynamicMaterialInstance(m)) {
                    for(int t=0;t<4;t++) Paint->SetVectorParameterValue(Slots[t],Wanted[k]->Tint[t]);
                    if(k==0) Paint->SetScalarParameterValue(TEXT("HideHair"),Hats[int(EHat::Astronaut)].HideHair);
                }
            }
            if(!One.Body[0]) return;
            if(SpaceDolls[i]) SpaceDolls[i]->SetVisibility(false,true);      // the stand-ins made of blocks step aside
        }
        const Pose& P=Game.Player();
        const FVector Home=SpaceHull->GetComponentLocation()*.01+FVector(Where[i].X,Where[i].Y,Where[i].Z);
        const bool Near=Game.space.trip==Spaceport::Floating && FVector::Dist(Home,FVector(P.x,P.y,P.z))<60.;
        const double T=C.Time+i*2.3;
        Perform(One,&Clips[int(Near?EClip::Wave:EClip::Tread)],T*30.,Dt,.5);
        const FRotator Turn(Where[i].Pitch+5.*FMath::Sin(T*.4),Where[i].Yaw+8.*FMath::Sin(T*.23),Where[i].Roll+6.*FMath::Sin(T*.31));
        Stand(One,FTransform(FRotator(0.,-90.,0.))*FTransform(Turn,(Home+FVector(0.,0.,.25*FMath::Sin(T*.7)))*100.,FVector(1.35)),true);
    }
}

// ---------------------------------------------------------------- the friends
void AIslandPilot::AnimateFriends(double Dt)
{
    auto& C=Cast2;
    if(C.bMissing || !bStory) return;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    for(int i=0;i<int(ECharacter::Count);i++) {
        auto& One=C.Friends[i];
        const Friend& F=FriendOf(Who(i+1));
        const double Away=Flatly(Eye.X-F.x,Eye.Y-F.y);
        const bool Seen=Away<260.;
        if(!One.Body[0]) {
            if(!Seen || C.Tried>>i&1u) continue;
            C.Tried|=1u<<i;
            One.Body[0]=CastMesh(Characters[i].Mesh,1,30000.f);
            if(!One.Body[0]) continue;
            One.Body[0]->SetNumCustomDataFloats(Numbers+2);                    // and where the head goes: aside, and up
            C.Face[i]=F.yaw;
        }
        if(!Seen) { if(One.bSeen) Stand(One,One.Was,false); continue; }
        // They look at him when he is near, wave when he arrives, talk with their hands and cheer along.
        const double Near=Flatly(P.x-F.x,P.y-F.y);
        const bool Speaks=Lore.WordsTime>0. && int(Lore.Speaker)==i+1;
        // First the head goes along with him; only when that is not enough the whole figure turns round, and with its feet.
        auto& Neck=C.Necks[i];
        const bool Sees=Near<26. && Near>.4;
        const double Askew=Wrap((Sees?FMath::Atan2(P.y-F.y,P.x-F.x):F.yaw)-C.Face[i]);
        if(FMath::Abs(Askew)>(Speaks || Near<4.?.5:.95+.12*(i%3))) Neck.bTurns=true; else if(FMath::Abs(Askew)<.07) Neck.bTurns=false;
        if(Dt>0.) {
            const double Goes=Neck.bTurns?FMath::Clamp(Askew*5.,-2.6,2.6):0.;
            Neck.Spin+=FMath::Clamp(Goes-Neck.Spin,-16.*Dt,16.*Dt); C.Face[i]=Wrap(C.Face[i]+Neck.Spin*Dt);
            const double Aside=Sees?FMath::Clamp(Askew,-1.15,1.15):.5*FMath::Sin(Game.time*.23+i*2.1)*FMath::Sin(Game.time*.11+i);
            const double Up=Sees?FMath::Clamp(FMath::Atan2(P.z+(P.speed>3.?1.:1.15)-(Surface(F.x,F.y)+1.45),FMath::Max(1.,Near)),-.42,.42)*.8:0.;
            const double Slow=1.-FMath::Exp(-Dt*5.5); Neck.Aside+=(Aside-Neck.Aside)*Slow; Neck.Up+=(Up-Neck.Up)*Slow;
        }
        double& Greets=C.Greet[i];
        if(Near>60.) Greets=0.;
        else if(Near<34. && Greets<4.2) Greets+=Dt;
        ECast Does=ECast::Idle;
        if(Speaks) Does=ECast::Talk;
        else if(C.Cheer>0. && Near<40.) Does=ECast::Cheer;
        else if(Greets>0. && Greets<4.2) Does=ECast::Wave;
        if(Does==ECast::Idle && Neck.bTurns && FMath::Abs(Neck.Spin)>.5) Does=ECast::Walk;
        C.Clock[i]+=Dt*(Does==ECast::Walk?.8:.93+.05*(i%4));                   // and no two of them breathe in step
        const double Z=FMath::Max(Surface(F.x,F.y),Game.Floor(F.x,F.y,Surface(F.x,F.y)+2.5));
        const FTransform At(FRotator(0.,FMath::RadiansToDegrees(C.Face[i])-90.,0.),FVector(F.x,F.y,Z)*100.);
        const bool bLives=LiveFriend(i,One,int(Does),C.Clock[i]*30.,At,Neck.Aside,Neck.Up,Away,Speaks,Dt);      // close by he has a body of his own: IslandVolkShow.inl
        if(!bLives) Perform(One,&Characters[i].Clips[int(Does)],C.Clock[i]*30.,Dt,.3);
        One.Body[0]->SetCustomDataValue(0,Numbers,bLives?0.f:float(Neck.Aside),false); One.Body[0]->SetCustomDataValue(0,Numbers+1,bLives?0.f:float(Neck.Up),false);
        Stand(One,At,true);
    }
}

// ---------------------------------------------------------------- the sea
void AIslandPilot::DrawHerd(EAnimal2 Kind,const TArray<FTransform>& Now,const TArray<FVector2f>& Lines,float Shade)
{
    auto& H=Cast2.Herds[int(Kind)];
    if(!H.Mesh) return;
    const int Room=H.Mesh->GetInstanceCount(), Count=FMath::Min(Room,Now.Num());
    const bool Seen=Count>0;
    if(H.Mesh->IsVisible()!=Seen) H.Mesh->SetVisibility(Seen);
    if(!Seen) { H.Was.Reset(); return; }
    TArray<FTransform> Here,Before;
    for(int i=0;i<Room;i++) {
        // The spare ones hide, with no size, in the first: far away they would pull the whole school out of its drawing distance.
        Here.Add(i<Count?Now[i]:FTransform(FQuat::Identity,Now[0].GetLocation(),FVector(.0001)));
        const bool Jumped=!H.Was.IsValidIndex(i) || FVector::DistSquared(H.Was[i].GetLocation(),Here[i].GetLocation())>160000.;
        Before.Add(Jumped?Here[i]:H.Was[i]);
    }
    H.Mesh->BatchUpdateInstancesTransforms(0,Here,Before,true,false,false);
    TArray<float> Data; Data.Reserve(Count*Numbers);
    for(int i=0;i<Count;i++) {
        const float Was=H.Old.IsValidIndex(i) && FMath::Abs(H.Old[i]-Lines[i].X)<4.f?H.Old[i]:Lines[i].X;
        Data.Append({Lines[i].Y,Shade,Lines[i].X,Was,Lines[i].X,Was,0.f});
    }
    H.Mesh->SetCustomData(0,Count-1,Data,false);
    H.Was=Here;
    H.Old.SetNum(Count);
    for(int i=0;i<Count;i++) H.Old[i]=Lines[i].X;
}

struct FSharkShow
{
    island::Sharks Pack;
    double WasX=0.,WasY=0.,Speed=0.,Yaw=0.,Look=0.,NextScan=0.,NextFoam[island::Sharks::Count]{},NextSplash=0.;
    bool bKnown=false;
    TArray<int32> Traffic;            // the ships that sail by near here
};

void AIslandPilot::AnimateSealife(double Dt)
{
    auto& C=Cast2;
    if(C.bMissing) return;
    const Pose& P=Game.Player();
    const double T=Game.time;
    const FVector Me(P.x,P.y,P.z), Eye=Camera->GetComponentLocation()*.01;
    if(!C.bSea) {
        C.bSea=true;
        static const int Crowd[]={11,6,4,54,94,94,3,9,5,2,1,1};      // ten more of two sorts: those under the whale shark
        for(int i=0;i<int(EAnimal::Count);i++) C.Herds[i].Mesh=CastMesh(Animals[i].Mesh,Crowd[i],i==int(EAnimal::Whale)?90000.f:i>=int(EAnimal::Clown) && i<=int(EAnimal::Butterfly)?6500.f:26000.f);
        // Small fish move all the time: their shadows would have everything round them drawn again.
        for(int i=int(EAnimal::Clown);i<=int(EAnimal::Butterfly);i++) if(C.Herds[i].Mesh) C.Herds[i].Mesh->SetCastShadow(false);
    }
    const auto Put=[](const FVector& At,double Yaw,double Pitch,double Roll,double Size) {
        return FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(Pitch,FMath::RadiansToDegrees(Yaw),Roll),At*100.,FVector(Size));
    };
    const auto Play=[&](EAnimal Which,int Clip,double Frame) { return RowOf(Animals[int(Which)].Clips[Clip],Frame); };
    TArray<FTransform> Now; TArray<FVector2f> Lines;
    // His own one goes first (IslandDieren.h): the others keep their places behind it.
    const auto HisOwn=[&](EAnimal Which,int Who,TArray<FTransform>& Here,TArray<FVector2f>& Zijden) { FTransform At; double Stroke=0.; if(DierZee(Who,At,Stroke)) { Here.Insert(At,0); Zijden.Insert(FVector2f(Play(Which,0,Stroke*Animals[int(Which)].Clips[0].Frames),.4f),0); } };
    const auto Deep=[](double X,double Y) { return island::blok::Eiland::Boven(X,Y,3.)?0.:-Surface(X,Y); };      // nobody swims through the island of blocks
    // Whatever swims stays out of the line from the lens to him, as whatever flies does: a manta or a whale that went through the lens filled the whole
    // picture with black skin for a second. Never up out of the water for it.
    const auto Aside=[&](FVector At,double R) { const double Top=FMath::Max(At.Z,-.45*R); Game.dieren.Ruimt(At.X,At.Y,At.Z,R); At.Z=FMath::Min(At.Z,Top); return At; };
    // Somebody long, from tail to head: the place along the body that is nearest to that line moves, and all of it goes along.
    const auto AsideLong=[&](FTransform& Body,double Rear,double Front,double R) {
        const FVector Mid=Body.GetLocation()*.01,Way=Body.GetRotation().GetRightVector(); double Best=1.e9; FVector Off=FVector::ZeroVector;
        for(int k=0;k<=12;k++) { const FVector At=Mid+Way*FMath::Lerp(Rear,Front,k/12.); const double Gap=Game.dieren.Lijn(At.X,At.Y,At.Z); if(Gap<Best) { Best=Gap; Off=Aside(At,R)-At; } }
        Body.SetLocation((Mid+Off)*100.);
    };

    // ---- Dolphins. Flip has a home by the pier; the others find him when he is far out at sea.
    Now.Reset(); Lines.Reset();
    const auto Dolphin=[&](const FVector& At,double Yaw,double Speed,double Phase,double Size) {
        // Every few seconds a leap: up, over and back in, with a splash at both ends.
        const double Cycle=5.2, Leap=FMath::Fmod(T+Phase*Cycle,Cycle), Long=44./30.;
        if(Speed>2. && Leap<Long) {
            const double K=Leap/Long, High=FMath::Sin(PI*K);
            Now.Add(Put(At+FVector(0.,0.,-.7+2.5*High),Yaw,0.,0.,Size)); Lines.Add({Play(EAnimal::Dolphin,1,K*43.),float(Phase)});
            if(Dt>0. && (FMath::Abs(K-.2)<Dt/Long || FMath::Abs(K-.86)<Dt/Long)) for(int i=0;i<16;i++)
                Effects.Emit(At+FVector(Effects.Random.FRandRange(-.7f,.7f),Effects.Random.FRandRange(-.7f,.7f),.1),FVector(Effects.Random.FRandRange(-1.6f,1.6f),Effects.Random.FRandRange(-1.6f,1.6f),Effects.Random.FRandRange(1.5f,4.5f)),FLinearColor(.9f,.97f,1.f,.75f),EIslandMask::Spray,.9,.22,.5,7.);
        } else { Now.Add(Put(At+FVector(0.,0.,-.75+.25*FMath::Sin(T*1.3+Phase*9.)),Yaw,5.*FMath::Cos(T*1.3+Phase*9.),0.,Size)); Lines.Add({Play(EAnimal::Dolphin,0,(T*FMath::Clamp(Speed/3.,.5,2.4)+Phase*7.)*30.),float(Phase)}); }
    };
    const Friend& Home=FriendOf(Who::Flip);
    if(bStory) {
        const Goal* Task=Saga.Now();
        const bool Leads=Task && Task->what==Do::Follow;
        FVector Goes=Leads?FVector(Saga.leader.x,Saga.leader.y,0.):FVector(Home.x+FMath::Cos(T*.22)*9.,Home.y+FMath::Sin(T*.22)*9.,0.);
        const bool Speaks=(Lore.WordsTime>0. && Lore.Speaker==Who::Flip) || (Task && Task->what==Do::Talk && Task->who==Who::Flip);
        if(FVector::Dist2D(Goes,Eye)<420.) {
            const FVector Step=Goes-Lore.Flip;
            const double Pace=Dt>0.?FMath::Min(16.,Step.Size2D()/Dt):0.;
            if(Step.Size2D()>60.) Lore.Flip=Goes;
            else if(!Speaks) { if(Step.Size2D()>.01) Lore.FlipYaw=Wrap(Lore.FlipYaw+Wrap(FMath::Atan2(Step.Y,Step.X)-Lore.FlipYaw)*(1.-FMath::Exp(-Dt*5.))); Lore.Flip=Goes; }
            if(Speaks || (!Leads && FVector::Dist2D(Lore.Flip,Me)<9.)) {
                // Upright in the water, nodding at him.
                Lore.FlipYaw=Wrap(Lore.FlipYaw+Wrap(FMath::Atan2(P.y-Lore.Flip.Y,P.x-Lore.Flip.X)-Lore.FlipYaw)*(1.-FMath::Exp(-Dt*3.)));
                Now.Add(Put(Lore.Flip+FVector(0.,0.,-Animals[0].Water*.01),Lore.FlipYaw,0.,0.,1.)); Lines.Add({Play(EAnimal::Dolphin,2,T*30.),.5f});
            } else Dolphin(FVector(Lore.Flip.X,Lore.Flip.Y,0.),Lore.FlipYaw,Leads?Pace:2.4,.1,1.);
        }
    }
    const bool AtSea=Game.Sailing() || Game.Swimming();
    const double Below=Deep(P.x,P.y), Pace=FMath::Abs(P.speed);
    // Also when he rides a train over a long bridge at sea: five of them race along with it, before the engine and beside the carriages.
    const auto& Line=Game.rail;
    const Train* Ride=Line.aboard>=0?&Line.trains[size_t(Line.aboard)]:nullptr;
    const auto Beside=[&](double Ahead,double Side) { const RailPoint R=RailAt(Ride->s-Line.seat+Ahead); return FVector(R.x-FMath::Sin(R.yaw)*Side,R.y+FMath::Cos(R.yaw)*Side,0.); };
    bool bRace=false;
    if(Ride && Ride->speed>7.) {
        const RailSpan* Span=RailSpanAt(Ride->s);
        bRace=Span && Span->on==Footing::Bridge && Span->to-Ride->s>90. && RailAt(Ride->s).z<14.;
        for(double Ahead:{0.,60.}) for(double Side:{-20.,20.}) if(bRace) { const FVector Q=Beside(Ahead,Side); bRace=Deep(Q.X,Q.Y)>4.; }
    }
    C.Pod=island::Approach(C.Pod,bRace || (AtSea && Below>7. && Game.Sailing() && Pace>7.)?1.:0.,Dt*(C.Pod>0. && (Ride || Pace>5.)?.10:.14));
    if(C.Pod>.02 && Ride) {
        const double High=RailAt(Ride->s).z;
        for(int i=0;i<5;i++) {
            const double Side=i%2?1.:-1., Wide=FMath::Max(12.,(High+2.)*1.5)+i*2.1+50.*(1.-FMath::SmoothStep(0.,1.,C.Pod)), Ahead=16.+i*9.+5.*FMath::Sin(T*.31+i*1.7);
            const FVector At=Beside(Ahead,Side*Wide); const double Yaw=RailAt(Ride->s-Line.seat+Ahead).yaw+.05*FMath::Sin(T*.7+i);
            if(Deep(At.X,At.Y)>3.5) Dolphin(At,Yaw,FMath::Max(4.,FMath::Min(16.,Ride->speed)),FMath::Frac(.13+i*.23),1.35+.06*i);
        }
        if(C.Pod>.6) Voice.Say(TEXT("dieren_dolfijn"),900.,6.,true);
    } else if(C.Pod>.02) {
        // They race along beside the bow, sliding in from the side.
        for(int i=0;i<4;i++) {
            const double Side=i%2?1.:-1., Wide=8.+i*2.4+46.*(1.-FMath::SmoothStep(0.,1.,C.Pod)), Ahead=3.+4.*FMath::Sin(T*.31+i*1.7)-i*1.6;
            const FVector At(P.x+FMath::Cos(P.yaw)*Ahead-FMath::Sin(P.yaw)*Side*Wide,P.y+FMath::Sin(P.yaw)*Ahead+FMath::Cos(P.yaw)*Side*Wide,0.);
            if(Deep(At.X,At.Y)>3.5) Dolphin(At,P.yaw+.06*FMath::Sin(T*.7+i),FMath::Max(4.,Pace),FMath::Frac(.13+i*.27),.94+.05*i);
        }
        if(C.Pod>.6) Voice.Say(TEXT("dieren_dolfijn"),900.,6.,true);
    }
    // Five live before the bow of the ship and play there all day; when she blows her horn, or somebody turns her wheel, they all leap at once.
    if(const FVector Bow=AanM(FVector(LinerX-4.,LinerY-203.,0.),true);Thuiswerk && FVector::Dist2D(Eye,Bow)<330.) {
        // Under way they ride her bow wave, side by side, and leap in turn.
        const double Under=bVaart?FMath::SmoothStep(3.,9.,Game.voyage.speed):0., Course2=Game.voyage.yaw-PI*.5;
        const double Since=FMath::Min(Thuiswerk->Blast-.9,HomeLife.Helm>0.?5.3-HomeLife.Helm:99.);
        for(int i=0;i<5;i++) {
            const double A=T*.19+i*1.2566, S=FMath::Sin(A), Co=FMath::Cos(A), Yaw=Under>.5?Course2:FMath::Atan2(12.*Co,-21.*S);
            const FVector Rests=Bow+FVector(21.*Co,12.*S,0.);
            const FVector Rides2=AanM(FVector(LinerX+(i-2)*5.5+1.5*FMath::Sin(T*.5+i),LinerY-191.-(2-FMath::Abs(i-2))*6.-3.*FMath::Sin(T*.37+i*2.),0.),true);
            const FVector At(FMath::Lerp(Rests.X,Rides2.X,Under),FMath::Lerp(Rests.Y,Rides2.Y,Under),0.);
            const double K=(Since-i*.13)/1.7;
            if(K>0. && K<1.) {
                Now.Add(Put(At+FVector(0.,0.,-.7+4.4*FMath::Sin(PI*K)),Yaw,0.,0.,1.15)); Lines.Add({Play(EAnimal::Dolphin,1,K*43.),float(i*.19)});
                if(Dt>0. && (FMath::Abs(K-.15)<Dt/1.7 || FMath::Abs(K-.88)<Dt/1.7)) for(int k=0;k<18;k++)
                    Effects.Emit(At+FVector(Effects.Random.FRandRange(-.8f,.8f),Effects.Random.FRandRange(-.8f,.8f),.1),FVector(Effects.Random.FRandRange(-1.8f,1.8f),Effects.Random.FRandRange(-1.8f,1.8f),Effects.Random.FRandRange(1.8f,5.4f)),FLinearColor(.9f,.97f,1.f,.75f),EIslandMask::Spray,1.,.26,.55,7.);
            } else Dolphin(At,Yaw,FMath::Lerp(4.2,FMath::Clamp(Game.voyage.speed,4.,14.),Under),FMath::Frac(.07+i*.2),1.1);
        }
        static double NextClick=0.;
        if(Dt>0. && (T>NextClick || NextClick>T+30.)) { NextClick=T+7.+6.*FMath::Frac(T*.37); if(FVector::Dist2D(Me,Bow)<90.) Sounds.Play(ESound::dolphin,.22,-.2); }
    }
    const auto& Now2=Game.kerst.now;                                    // something that happens by itself (IslandKerst.h)
    const auto Fountain=[&](const FVector& At,double Big,int Count) {
        for(int i=0;i<Count;i++) { const double A=Effects.Random.FRandRange(0.f,6.283f), R=Effects.Random.FRandRange(.2f,1.f)*Big;
            Effects.Emit(At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,.2),FVector(FMath::Cos(A)*R*1.2,FMath::Sin(A)*R*1.2,Effects.Random.FRandRange(1.8f,4.4f)*FMath::Sqrt(Big)*1.3),FLinearColor(.94f,.98f,1.f,i%2?.9f:.5f),i%2?EIslandMask::Drop:EIslandMask::Spray,Effects.Random.FRandRange(.9f,1.5f)*FMath::Pow(Big,.25),(i%2?Effects.Random.FRandRange(.05f,.13f):Effects.Random.FRandRange(.14f,.32f))*FMath::Sqrt(Big),i%2?0.:.35,i%2?7.:4.,Effects.Random.FRandRange(-2.f,2.f)); }
    };
    // The whale: a white crown as high as a house, highest in the middle, that falls back in drops and leaves a little mist on the water.
    const auto Burst=[&](const FVector& At,double Wide,double High,int Count) {
        for(int i=0;i<Count;i++) {
            const double A=Effects.Random.FRandRange(0.f,6.283f), Edge=FMath::Sqrt(Effects.Random.FRandRange(.02f,1.f)), Jet=High*(1.12-.62*Edge)*Effects.Random.FRandRange(.45f,1.f);
            const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); const int Sort=i%8;
            if(Sort==7) { Effects.Emit(At+Out*Wide*Edge*1.5+FVector(0.,0.,.3),Out*Effects.Random.FRandRange(.6f,2.4f)+FVector(0.,0.,.2),FLinearColor(1.f,1.f,1.f,.34f),EIslandMask::Spray,Effects.Random.FRandRange(1.8f,3.4f),High*.075,.5,0.,Effects.Random.FRandRange(-.4f,.4f)); continue; }
            const bool bBody=Sort>4;        // the rest are drops, white of themselves
            Effects.Emit(At+Out*Wide*Edge*.55+FVector(0.,0.,.3),Out*Wide*(.25+.75*Edge)*Effects.Random.FRandRange(.5f,1.f)+FVector(0.,0.,Jet),FLinearColor(.95f,.98f,1.f,bBody?.6f:.95f),bBody?EIslandMask::Spray:EIslandMask::Core,Jet*.2,High*(bBody?Effects.Random.FRandRange(.04f,.07f):Effects.Random.FRandRange(.009f,.026f)),bBody?High*.022:0.,10.,Effects.Random.FRandRange(-1.f,1.f));
        }
    };
    if(Now2.what==Yule::Wonder::Dolphins) {
        // Six big ones come leaping by, one after the other, turn round far away and come back once more.
        const FVector2D Go(FMath::Cos(Now2.yaw),FMath::Sin(Now2.yaw));
        const bool bBack=Now2.age>15.; const double Run=(bBack?Now2.age-15.:Now2.age)-7.5;
        for(int i=0;i<6;i++) {
            const double Way=bBack?-1.:1., Along=(Run*8.6-i*4.2+10.5)*Way, Wide=(i%2?3.4:-1.6)+(bBack?9.:0.);
            const FVector At(Now2.x+Go.X*Along-Go.Y*Wide,Now2.y+Go.Y*Along+Go.X*Wide,0.);
            if(FMath::Abs(Run)>7.4 || Deep(At.X,At.Y)<2.4) continue;
            const double Beat=FMath::Fmod(Now2.age*.52+i*.23,1.), Leap=1.4/1.92, Yaw=Now2.yaw+(bBack?PI:0.);
            if(Beat<Leap) {
                const double Part2=Beat/Leap;
                Now.Add(Put(At+FVector(0.,0.,-1.5+5.8*FMath::Sin(PI*Part2)),Yaw,0.,0.,2.1)); Lines.Add({Play(EAnimal::Dolphin,1,Part2*43.),float(i*.19)});
                const double Edge=Dt*.52/Leap;
                if(Dt>0. && (FMath::Abs(Part2-.18)<Edge*.5 || FMath::Abs(Part2-.87)<Edge*.5)) { Fountain(At,1.7,40); if(i%2==0) Sounds.Play(ESound::splash_small,.4*FMath::Clamp(1.2-FVector::Dist(At,Eye)/170.,0.,1.)); }
            } else { Now.Add(Put(At+FVector(0.,0.,-1.8),Yaw,0.,0.,2.1)); Lines.Add({Play(EAnimal::Dolphin,0,Now2.age*60.+i*9.),float(i*.19)}); }
        }
    }
    HisOwn(EAnimal::Dolphin,Dieren::Dolfijn,Now,Lines);
    DrawHerd(EAnimal2::Dolphin,Now,Lines);

    // ---- The whale: a long round through the deep water off the coast, blowing every now and then.
    Now.Reset(); Lines.Reset();
    {
        constexpr double Round=1500.;       // seconds for the whole way
        const double A=2.*PI*FMath::Frac(T/Round+.31);
        FVector At(660.+FMath::Cos(A)*520.,-1640.+FMath::Sin(A)*120.,0.);                  // the wide water between the airport and the mountains
        const double Yaw=FMath::Atan2(FMath::Cos(A)*120.,-FMath::Sin(A)*520.);
        const double Breath=FMath::Fmod(T,46.);                       // up for air, then away again
        const double Up=FMath::SmoothStep(0.,9.,Breath)*(1.-FMath::SmoothStep(20.,31.,Breath));
        At.Z=FMath::Lerp(-11.,-1.6,Up);
        const double Away=FVector::Dist2D(At,Me);
        if(FVector::Dist2D(At,Eye)<900. && Deep(At.X,At.Y)>9.) {
            Now.Add(Put(At,Yaw,10.*(FMath::SmoothStep(0.,9.,Breath)-FMath::SmoothStep(5.,12.,Breath))-12.*(FMath::SmoothStep(19.,25.,Breath)-FMath::SmoothStep(27.,32.,Breath)),0.,1.15));
            Lines.Add({Play(EAnimal::Whale,0,T*30.),.4f});
            if(Dt>0. && Breath>9.5 && Breath<12. ) for(int i=0;i<5;i++)
                Effects.Emit(At+FVector(FMath::Cos(Yaw)*3.6,FMath::Sin(Yaw)*3.6,1.8),FVector(Effects.Random.FRandRange(-.9f,.9f),Effects.Random.FRandRange(-.9f,.9f),Effects.Random.FRandRange(6.f,10.5f)),FLinearColor(.92f,.97f,1.f,.5f),EIslandMask::Spray,1.8,.5,1.5,5.);
            if(Away<260. && T>C.NextSong) { C.NextSong=T+24.; Sounds.Play(ESound::whale_song,.75*FMath::Clamp(1.2-Away/260.,0.,1.)); }
            if(Away<150.) Voice.Say(TEXT("dieren_walvis"),900.,6.,true);
        }
    }
    if(Now2.what==Yule::Wonder::Whale) {
        // Three times it comes up out of the deep, turns on its side in the air and falls back with a splash as high as a house.
        constexpr double Every=8.2, Flight=3.5, Big=1.95;
        const int Nth=int(Now2.age/Every); const double Beat=Now2.age-Nth*Every-1.6, U=Beat/Flight;
        const double Along=(Nth-1)*24.+(U-.5)*13., Yaw=Now2.yaw;
        FVector At(Now2.x+FMath::Cos(Yaw)*Along,Now2.y+FMath::Sin(Yaw)*Along,0.);
        if(Nth<3 && U>-.6 && U<1.3 && Deep(At.X,At.Y)>4.) {
            const double Arc=4.*U*(1.-U);
            At.Z=-15.+24.*FMath::Max(Arc,-.4);
            Now.Add(Put(At,Yaw,FMath::Lerp(66.,-30.,FMath::SmoothStep(.12,.98,U)),(Nth%2?-1.:1.)*120.*FMath::SmoothStep(.25,.95,U),Big)); Lines.Add({Play(EAnimal::Whale,0,Now2.age*30.),.7f});
            const double Edge=Dt/Flight;
            if(Dt>0. && U>.08 && U<.36) Burst(FVector(At.X,At.Y,0.),2.6,7.,FMath::CeilToInt(Dt*560.));
            if(Dt>0. && U>.86 && U-Edge<=.86) {
                Burst(FVector(At.X+FMath::Cos(Yaw)*2.,At.Y+FMath::Sin(Yaw)*2.,0.),7.5,18.,420);
                Sounds.Play(ESound::splash_big,.95*FMath::Clamp(1.25-FVector::Dist(At,Eye)/420.,0.,1.),0.,.72);
            }
        }
        if(Now2.age-Dt<=.4 && Now2.age>.4) Sounds.Play(ESound::whale_song,.8*FMath::Clamp(1.3-FVector::Dist2D(FVector(Now2.x,Now2.y,0.),Me)/500.,.2,1.));
    }
    HisOwn(EAnimal::Whale,Dieren::Walvis,Now,Lines); for(int i=0;i<Dieren::Walvissen;i++) {
        const int32 Had=Now.Num(); HisOwn(EAnimal::Whale,100+i,Now,Lines); if(Now.Num()==Had) continue;
        const auto& Kind3=Dieren::Van(Dieren::Walvis); const double K=Now[0].GetScale3D().X; AsideLong(Now[0],Kind3.rear*K,Kind3.front*K,1.9*K+.8);
    }
    DrawHerd(EAnimal2::Whale,Now,Lines);

    // ---- Under water: each square of the bottom has its own inhabitants.
    const bool Looks=AtSea && Below>1.6 && Pace<14. && !Game.airborne && Game.tide<.5;
    TArray<FTransform> Schools[3]; TArray<FVector2f> SchoolRows[3];
    TArray<FTransform> Turtles,Mantas; TArray<FVector2f> TurtleRows,MantaRows;

    // ---- Sharks, friendly and curious: they come and look at him, swim along for a while and wander off again.
    // IslandSharks.h does the thinking (Tests/Sharks.cpp plays hours of it), here they get to know the sea, and are drawn.
    if(!SharkShow) SharkShow=MakeShared<FSharkShow>();
    FSharkShow& Fins=*SharkShow;
    {
        using FPack=island::Sharks;
        FPack& Pack=Fins.Pack;
        const bool bSwims=Game.active==Foot;
        // How he really goes: a swimmer turns on the spot and drifts.
        const double Moved=Fins.bKnown?Flatly(P.x-Fins.WasX,P.y-Fins.WasY):0.;
        if(!Fins.bKnown || Moved>12.) { Fins.Speed=Pace; Fins.Yaw=P.yaw; }
        else if(Dt>0.) {
            Fins.Speed+=(Moved/Dt-Fins.Speed)*(1.-FMath::Exp(-Dt*12.));
            if(Moved/Dt>.5) Fins.Yaw=Wrap(Fins.Yaw+Wrap(FMath::Atan2(P.y-Fins.WasY,P.x-Fins.WasX)-Fins.Yaw)*(1.-FMath::Exp(-Dt*14.)));
        }
        Fins.WasX=P.x; Fins.WasY=P.y; Fins.bKnown=true;
        FPack::Guest Him;
        Him.x=P.x; Him.y=P.y; Him.z=FMath::Min(P.z+(bSwims?.7:0.),.5);
        Him.speed=bSwims?Fins.Speed:Pace; Him.yaw=bSwims?Fins.Yaw:Wrap(P.speed<0.?P.yaw+PI:P.yaw);
        if(!bSwims) { const auto& Own=Game.Ride(); Him.half=Own.length*.5; Him.wide=FMath::Min(Own.width*.5,Own.length*.3); }
        Him.wet=AtSea && Below>.5 && Game.tide<.5 && !Game.airborne;
        Him.under=Him.wet && Game.Under()>.6;
        Him.away=Game.airborne || Game.tide>=.5 || P.z>45. || Race.course!=Free;
        // What he sees: the lens is given for an ordinary screen, a wider one shows more at the sides; and so does looking down.
        const FVector Gaze=Camera->GetForwardVector();
        if(Gaze.SizeSquared2D()>.03) Fins.Look=FMath::Atan2(Gaze.Y,Gaze.X);
        double Shape=1.7778;
        if(const auto* Player=Cast<APlayerController>(GetController())) { int32 Broad=0,Tall2=0; Player->GetViewportSize(Broad,Tall2); if(Broad>0 && Tall2>0) Shape=double(Broad)/Tall2; }
        Him.eyeX=Eye.X; Him.eyeY=Eye.Y; Him.look=Fins.Look;
        Him.angle=FMath::Min(1.4,FMath::Atan(FMath::Tan(FMath::DegreesToRadians(double(Camera->FieldOfView)*.5))*Shape/1.7778/FMath::Max(.25,Gaze.Size2D())));
        // The boats that lie there, and the ships that sail by.
        struct FBerth { double X,Y,Cos,Sin,Half,Wide; };
        TArray<FBerth,TInlineAllocator<16>> Moored;
        for(int v=1;v<int(VehicleCount);v++) {
            const Vehicle Which=Vehicle(v);
            if(v==int(Game.active) || !Game.present[size_t(v)] || Game.KindOf(Which)!=Kind::Boat) continue;
            const Pose& Berth=Game.fleet[size_t(v)];
            if(FMath::Abs(Berth.x-P.x)>120. || FMath::Abs(Berth.y-P.y)>120.) continue;
            const auto& Own=Game.Ride(Which);
            Moored.Add({Berth.x,Berth.y,FMath::Cos(Berth.yaw),FMath::Sin(Berth.yaw),Own.length*.5+1.8,Own.width*.5+1.8});
        }
        Fins.NextScan-=Dt;
        if(Fins.NextScan<=0. || Moved>12.) {
            Fins.NextScan=.5; Fins.Traffic.Reset();
            for(int j=0;j<SeaCount;j++) { const auto Boat=SeaTraffic(j,T); if(FMath::Abs(Boat.pose.x-P.x)<140. && FMath::Abs(Boat.pose.y-P.y)<140.) Fins.Traffic.Add(j); }
        }
        Pack.sailing=0;
        for(const int32 j:Fins.Traffic) {
            if(Pack.sailing>=FPack::Room) break;
            const auto Boat=SeaTraffic(j,T);
            const double Length=(Boat.model==Vessel::Ferry?24.:Boat.model==Vessel::Yacht?14.:Boat.model==Vessel::Sailing?9.:7.2)*Boat.size;
            Pack.ships[Pack.sailing++]={Boat.pose.x,Boat.pose.y,Boat.pose.yaw,Boat.pose.speed,Length*.5,Length*.155};
        }
        const bool bFlip=bStory && FVector::Dist2D(Lore.Flip,Me)<140.;
        const auto OpenSea=[&](double X,double Y)->double {
            const double Fathom=FMath::Min(FMath::Min(Deep(X,Y),Deep(X+.9,Y)),FMath::Min(Deep(X-.6,Y+.8),Deep(X-.6,Y-.8)));
            if(Fathom<1.) return 0.;
            for(const FBerth& B:Moored) { const double Ex=X-B.X,Ey=Y-B.Y; if(FMath::Abs(Ex*B.Cos+Ey*B.Sin)<B.Half && FMath::Abs(Ey*B.Cos-Ex*B.Sin)<B.Wide) return 0.; }
            if(bFlip && Flatly(X-Lore.Flip.X,Y-Lore.Flip.Y)<5.) return 0.;
            return Game.Obstructed(X,Y,.13,1.2,.9)?0.:Fathom;
        };
        double Before[FPack::Count]; bool bRolled[FPack::Count];
        for(int i=0;i<FPack::Count;i++) { Before[i]=Pack.all[i].z; bRolled[i]=Pack.all[i].tumble>=0.; }
        Pack.Step(Dt,Him,OpenSea);
        Fins.NextSplash-=Dt;

        static constexpr EAnimal2 Sort[FPack::Count]={EAnimal2::Shark,EAnimal2::Shark,EAnimal2::Hammerhead,EAnimal2::Whaleshark};
        static constexpr double Size[FPack::Count]={1.2,1.08,1.15,1.};
        for(int First=0;First<FPack::Count;First+=First==0?2:1) {
            TArray<FTransform> Where; TArray<FVector2f> Frames;
            const int Last=First==0?2:First+1;
            for(int i=First;i<Last;i++) {
                const auto& F=Pack.all[i];
                if(!F.Here()) {
                    // Its place in the row stays, or the other one would get its past.
                    const auto& Other=Pack.all[First==0?1-i:i];
                    if(First==0 && Other.Here()) { Where.Add(FTransform(FQuat::Identity,FVector(Other.x,Other.y,Other.z)*100.,FVector(.0001))); Frames.Add({0.f,0.f}); }
                    continue;
                }
                const bool bGiant=i==FPack::Giant;
                const double Lift=Game.Surf(F.x,F.y,2.6).z*FMath::Clamp(1.+F.z/4.,0.,1.);   // on the waves near the surface, still in the deep
                const FVector At(F.x,F.y,F.z+Lift);
                Where.Add(Put(At,F.yaw,FMath::RadiansToDegrees(F.pitch),FMath::RadiansToDegrees(F.bank),Size[i]));
                const FAnimal& Kind2=Animals[int(Sort[i])];
                const bool bRolls=F.tumble>=0. && Kind2.Count>1;
                Frames.Add({bRolls?RowOf(Kind2.Clips[1],F.tumble*Kind2.Clips[0].Frames):RowOf(Kind2.Clips[0],F.beat*Kind2.Clips[0].Frames),float(i)*.3f});
                const double Reach=FVector::Dist(At,Eye);
                if(Dt<=0. || Reach>90.) continue;
                // The back fin draws a small V on the water, and a little foam.
                if(F.z>(bGiant?-2.6:-.75) && F.Speed()>.6) {
                    Pose Track; Track.x=F.x; Track.y=F.y; Track.z=0.; Track.yaw=F.yaw; Track.speed=F.Speed();
                    Game.Furrow(4000+i,Track,bGiant?6.:2.2,bGiant?1.1:.5);
                    Fins.NextFoam[i]-=Dt;
                    if(Fins.NextFoam[i]<=0. && F.tumble<0. && (!bGiant || F.z>-2.2)) {
                        Fins.NextFoam[i]=.11;
                        const FVector Ahead(FMath::Cos(F.yaw),FMath::Sin(F.yaw),0.), Beside(-Ahead.Y,Ahead.X,0.);
                        const FVector Cut=FVector(F.x,F.y,Lift+.03)+Ahead*(bGiant?-.9:-.2)*Size[i];
                        for(const double Hand:{-1.,1.}) Effects.Emit(Cut+Beside*Hand*.07,Beside*Hand*(.22+.05*F.Speed())+Ahead*F.Speed()*.12,FLinearColor(.93f,.98f,1.f,.30f),EIslandMask::Foam,1.1,.09,.22,0.,Hand*.3);
                    }
                }
                // Hardly to be heard: the fin that comes up, and bubbles when it turns over.
                if(!bGiant && Before[i]<-.75 && F.z>=-.75 && Reach<40. && Fins.NextSplash<=0.) { Fins.NextSplash=7.; Sounds.Play(ESound::splash_small,.16*FMath::Clamp(1.2-Reach/40.,0.,1.),0.,1.2); }
                if(bRolls && !bRolled[i] && Reach<18. && Him.under) Sounds.Play(ESound::bubbles,.2*FMath::Clamp(1.25-Reach/18.,0.,1.),0.,1.15);
            }
            DrawHerd(Sort[First],Where,Frames);
        }
    }
    if(Looks) {
        constexpr double Cell=14.;
        const int Cx=FMath::FloorToInt(P.x/Cell), Cy=FMath::FloorToInt(P.y/Cell);
        // From near to far, so that the fish round him are never the ones left out.
        static const TArray<FIntPoint> Rounds=[] {
            TArray<FIntPoint> All; for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++) All.Add({i,j});
            All.Sort([](const FIntPoint& A,const FIntPoint& B) { return A.SizeSquared()<B.SizeSquared(); });
            return All;
        }();
        for(const FIntPoint& Q:Rounds) {
            const int X=Cx+Q.X,Y=Cy+Q.Y;
            const FVector Mid((X+.25+.5*Chance(X,Y,1))*Cell,(Y+.25+.5*Chance(X,Y,2))*Cell,0.);
            const double Bottom=Deep(Mid.X,Mid.Y);
            if(Bottom<2.4) continue;
            const double Dice=Chance(X,Y,3);
            if(Dice<.78) {
                const int Kind=int(Chance(X,Y,4)*2.999);
                const int Count=Kind==0?9:14;
                // Half of them swim at his own depth: he came to see them.
                const double Level=FMath::Lerp(FMath::Lerp(1.4,Bottom-1.,Chance(X,Y,5)),FMath::Clamp(.9-P.z,1.,Bottom-1.),.55);
                const double High=-FMath::Min(Bottom-.7,Kind==0?Bottom-.9:Level);
                const double Wide=Kind==0?1.1:2.6+2.*Chance(X,Y,6);
                for(int n=0;n<Count && Schools[Kind].Num()<(Kind==0?54:84);n++) {
                    const double Own=Chance(X*31+n,Y*17-n,7), Other=Chance(X*13-n,Y*7+n,8);
                    const double Turn=(Kind==0?.35:.5)*(.8+.3*Own), A=T*Turn+Own*2.*PI*(Kind==0?1.:.45);
                    const double R=Wide*(.6+.6*Other);
                    FVector At=Mid+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R*.8,High+(Other-.5)*(Kind==0?.7:1.4)+.12*FMath::Sin(T*1.1+Own*20.));
                    // They give way to his hands.
                    const FVector Off=At-(Me+FVector(0.,0.,.6));
                    const double Gap=Off.Size();
                    if(Gap<2.2 && Gap>.01) At+=Off/Gap*(2.2-Gap)*.8;
                    At=Aside(At,1.1); At.Z=FMath::Min(At.Z,-.25);
                    const double Yaw=FMath::Atan2(FMath::Cos(A)*.8,-FMath::Sin(A));
                    Schools[Kind].Add(Put(At,Yaw,6.*FMath::Sin(T*.9+Own*9.),0.,(Kind==0?4.:3.6)*(.75+.6*Other)));
                    SchoolRows[Kind].Add({Play(EAnimal(int(EAnimal::Clown)+Kind),0,(T*(1.1+.5*Own)+Own*5.)*30.),float(Own)});
                }
            }
            if(Chance(X,Y,9)<.11 && Turtles.Num()<3) {
                const double A=T*.09+Chance(X,Y,10)*6.28;
                Turtles.Add(Put(Aside(Mid+FVector(FMath::Cos(A)*7.,FMath::Sin(A)*7.,-FMath::Clamp(Bottom*.5+.4*FMath::Sin(T*.4),1.,6.)),2.2),A+PI*.5,0.,-9.,1.1));
                TurtleRows.Add({Play(EAnimal::Turtle,0,T*30.+X*13),.5f});
                if(FVector::Dist2D(Mid,Me)<12. && Game.Under()>.6) Voice.Say(TEXT("dieren_schildpad"),1200.,6.,true);
            }
            if(Bottom>5.5 && Chance(X,Y,11)<.08 && Mantas.Num()<2) {
                const double A=-T*.12+Chance(X,Y,12)*6.28;
                Mantas.Add(Put(Aside(Mid+FVector(FMath::Cos(A)*10.,FMath::Sin(A)*10.,-FMath::Min(Bottom-1.2,4.6+.6*FMath::Sin(T*.3))),3.4),A-PI*.5,0.,14.,1.15));
                MantaRows.Add({Play(EAnimal::Manta,0,T*26.),.5f});
                if(FVector::Dist2D(Mid,Me)<15. && Game.Under()>.6) Voice.Say(TEXT("dieren_rog"),1200.,6.,true);
            }
        }
    }
    if(const auto& Big=Fins.Pack.all[island::Sharks::Giant]; Big.Here()) {
        // The small fish that always travel with the whale shark, in the shade of its belly.
        const FVector Ahead(FMath::Cos(Big.yaw),FMath::Sin(Big.yaw),0.), Beside(-Ahead.Y,Ahead.X,0.);
        for(int n=0;n<14;n++) {
            const int Sort=n%3?1:2;
            const double Own=Chance(n,5,41), Other=Chance(n,9,42), Third=Chance(n,3,43);
            const double Along=-2.7+4.9*Own+.4*FMath::Sin(T*(.4+.3*Other)+Own*20.), Off=(n%2?1.:-1.)*(.2+.75*Other)+.14*FMath::Sin(T*.9+Third*9.);
            const FVector At=FVector(Big.x,Big.y,Big.z-1.22-.55*Third+Along*FMath::Sin(Big.pitch)+.06*FMath::Sin(T*1.7+Own*30.))+Ahead*Along+Beside*Off;
            Schools[Sort].Add(Put(At,Big.yaw+.1*FMath::Sin(T*.8+Other*12.),FMath::RadiansToDegrees(Big.pitch),0.,1.7+.6*Third));
            SchoolRows[Sort].Add({Play(EAnimal(int(EAnimal::Clown)+Sort),0,(T*(1.2+.4*Own)+Own*5.)*30.),float(Own)});
        }
    }
    for(int k=0;k<3;k++) DrawHerd(EAnimal2(int(EAnimal2::Clown)+k),Schools[k],SchoolRows[k]);
    HisOwn(EAnimal::Turtle,Dieren::Schildpad,Turtles,TurtleRows); HisOwn(EAnimal::Manta,Dieren::Manta,Mantas,MantaRows);
    DrawHerd(EAnimal2::Turtle,Turtles,TurtleRows);
    DrawHerd(EAnimal2::Manta,Mantas,MantaRows);

    // ---- Crabs along the water's edge of the beach: they scuttle off sideways when he comes.
    Now.Reset(); Lines.Reset();
    if(Game.active==Foot && Strand(P.x,P.y)>.3 && P.z<4.) {
        constexpr double Cell=7.;
        const int Cx=FMath::FloorToInt(P.x/Cell), Cy=FMath::FloorToInt(P.y/Cell);
        for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++) {
            const int X=Cx+i,Y=Cy+j;
            if(Chance(X,Y,21)>.5 || Now.Num()>=9) continue;
            FVector At((X+Chance(X,Y,22))*Cell,(Y+Chance(X,Y,23))*Cell,0.);
            const FVector Off=At-Me;
            const double Gap=FMath::Max(.1,Off.Size2D()), Flee=FMath::Clamp((4.2-Gap)/4.2,0.,1.);
            At+=FVector(Off.X,Off.Y,0.)/Gap*Flee*3.2;
            At.Z=Surface(At.X,At.Y);
            if(At.Z<.15 || At.Z>2.6) continue;
            At.Z-=Animals[int(EAnimal::Crab)].Ground*.01*1.7;
            const double Yaw=FMath::Atan2(Off.Y,Off.X)+PI*.5;
            Now.Add(Put(At,Yaw,0.,0.,1.7));
            Lines.Add({Play(EAnimal::Crab,Flee>.05 && Pace>.3?1:0,T*(Flee>.05?60.:30.)+X*31),float(Chance(X,Y,24))});
        }
    }
    DrawHerd(EAnimal2::Crab,Now,Lines);

    // ---- Seals asleep on the rocks by the lighthouse.
    Now.Reset(); Lines.Reset();
    if(FVector::Dist2D(Eye,FVector(-262.,404.,0.))<300.) for(int i=0;i<5;i++) {
        const double A=2.3+i*.23;
        double R=18.;
        while(R<70. && Surface(-247.+FMath::Cos(A)*R,382.+FMath::Sin(A)*R)>.7) R+=1.;
        const double X=-247.+FMath::Cos(A)*(R-1.5), Y=382.+FMath::Sin(A)*(R-1.5);
        const double Z=FMath::Max(Surface(X,Y),Game.Floor(X,Y,3.));
        if(Z<.1 || Z>3.5) continue;
        Now.Add(Put({X,Y,Z-Animals[int(EAnimal::Seal)].Ground*.01},A+(i%2?.5:-.7),0.,0.,1.)); Lines.Add({Play(EAnimal::Seal,0,T*30.+i*41),float(i)*.2f});
    }
    DrawHerd(EAnimal2::Seal,Now,Lines);
}

#include "IslandParkGuests.inl"
#include "IslandDierenGast.inl"
#include "IslandWerfZit.inl"
