// Playing together: how the friends are drawn. They are told of thirty times a second; IslandSamen.cpp makes one calm movement of
// that, and here it becomes a boy or a girl in his own clothes, whose feet keep pace with the ground that goes by under them, or a
// ride whose wheels roll and stand on the road, with its lamps, its siren and its springs. Nothing here knows how that ride drives:
// it only looks at how the thing moves.
#include "IslandSamenGame.h"
#include "IslandBlokShow.h"
#include "IslandStadionShow.h"
#include "IslandSamenBrug.h"
#include "IslandSamenBank.h"
#include "IslandKleinIn.h"
#include "IslandFittings.h"
#include "IslandLock.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"

using namespace island;

namespace samenshow
{
using IslandHero::EClip; using IslandHero::Clips; using IslandHero::FClip; using IslandHero::FPart;
const FClip& Film(EClip Which) { return Clips[int(Which)]; }
FLinearColor Colour(uint32 C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
double Ease(double Rate,double Dt) { return Dt<=0.?1.:1.-FMath::Exp(-Dt*Rate); }
double Draw(double Low,double High) { return FMath::FRandRange(Low,High); }
}
using namespace samenshow;

// The clothes of a friend: the same as DressHero does for himself, from the eleven numbers that came over the line.
void AIslandPilot::SamenDress(FPuppet& One,const samen::Face& L,bool bBlok,TArray<FLinearColor>* Bont)
{
    using namespace IslandHero;
    const int Head=FMath::Clamp(int(L.head),0,int(EHead::Count)-1),Outfit=FMath::Clamp(int(L.outfit),0,int(EOutfit::Count)-1),Hat=FMath::Clamp(int(L.hat),0,int(EHat::Count)-1);
    const FPart* Wanted[]={&Heads[Head],&Outfits[Outfit],&Hats[Hat]};
    const bool Hoed=Wanted[2]->Mesh && Hat!=int(EHat::Snorkel);
    for(int k=0;k<3;k++) {
        auto*& Part=One.Body[k];
        auto* Mesh=Wanted[k]->Mesh?LoadObject<UStaticMesh>(nullptr,Wanted[k]->Mesh,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
        bool bVierkant=false; if(bBlok && Mesh) if(auto* Van=UIslandBlokShow::Deel(Wanted[k]->Mesh,Hoed)) { Mesh=Van; bVierkant=true; }      // on the island of blocks
        if(Part && Part->GetStaticMesh()!=Mesh) { Part->DestroyComponent(); Part=nullptr; }
        if(!Mesh) continue;
        if(!Part) {
            Part=CastMesh(*Mesh->GetPathName(),1,60000.f);
            if(!Part) continue;
            One.bSeen=false;
            for(int i=0;i<Part->GetNumMaterials();i++) Part->CreateDynamicMaterialInstance(i);
        }
        FLinearColor Tint[4]; for(int i=0;i<4;i++) Tint[i]=Wanted[k]->Tint[i];
        const FLinearColor Skin=Colour(Dye(EDye::Skin,L.skin));
        if(k==0) { Tint[0]=Skin; Tint[1]=Colour(Dye(EDye::Hair,L.hair)); }
        if(k==1) {
            Tint[3]=Skin;
            if(L.top>0) Tint[0]=Colour(Dye(EDye::Top,L.top));
            if(L.lower>0) Tint[1]=Colour(Dye(EDye::Lower,L.lower));
            if(L.shoes>0) Tint[2]=Colour(Dye(EDye::Shoes,L.shoes));
        }
        if(k==2 && L.hatTint>0) Tint[0]=Colour(Dye(EDye::Hat,L.hatTint));
        if(Bont && k==0) *Bont={Tint[0],Tint[1]}; if(Bont && k==1) { const FLinearColor Haar=Bont->Num()>1?(*Bont)[1]:Skin; *Bont={Tint[2],Tint[1],Tint[1],Tint[0],Tint[0],Skin,Haar}; }      // from his shoes up
        static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")};
        for(int i=0;i<Part->GetNumMaterials();i++) if(auto* Look=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(i))) {
            for(int s=0;s<4;s++) Look->SetVectorParameterValue(Slots[s],Tint[s]);
            if(k==0) Look->SetScalarParameterValue(TEXT("HideHair"),bVierkant?UIslandBlokShow::HaarWeg(Hat):Hats[Hat].HideHair);
        }
    }
}

void AIslandPilot::SamenGarage(FRig& Rig,int Model)
{
    if(Rig.Root) {
        TArray<USceneComponent*> All; Rig.Root->GetChildrenComponents(true,All);
        for(auto* Each:All) Each->DestroyComponent();
        Rig.Root->DestroyComponent();
    }
    Rig=FRig();
    if(Model<=0 || Model>=ModelCount()) return;
    AssembleRig(Rig,Model);
    HangWheels(Rig,Model);
    if(Rig.Seat) Rig.Seat->SetVisibility(false,true);
    for(auto* Lamp:Rig.Beacon) if(Lamp) Lamp->SetVisibility(false);
}

// Walking, running and sprinting: how far he goes decides where his feet are, and two of the three are mixed at the same moment of
// the step. The same lengths as his own (AnimateCast), so that a friend beside him walks in the same rhythm.
bool AIslandPilot::SamenWalk(FSamen& S,int Which,double Dt)
{
    auto& B=S.Buddies[Which];
    const auto& M=B.Raw;
    const double Maat=Game.klein.Van(Which); if(M.clip<uint8(EClip::Walk) || M.clip>uint8(EClip::Sprint) || B.Pace<.12*Maat) return false;
    const auto Long=[](EClip One) { const auto& K=Film(One); return K.Speed*K.Frames/30.; };
    const double Fast=B.Pace/Maat;
    const bool Slow=Fast<3.;
    const EClip Low=Slow?EClip::Walk:EClip::Run, High=Slow?EClip::Run:EClip::Sprint;
    const double Share=Slow?FMath::SmoothStep(1.55,2.6,Fast):FMath::SmoothStep(3.4,5.0,Fast);
    B.Phase=FMath::Frac(B.Phase+Dt*Fast/FMath::Lerp(Long(Low),Long(High),Share));
    const bool Was=B.Body.Clip==&Film(EClip::Walk) || B.Body.Clip==&Film(EClip::Run) || B.Body.Clip==&Film(EClip::Sprint);
    const auto Row=[&](EClip One) { const auto& K=Film(One); return K.First+float(B.Phase*K.Frames); };
    auto& P=B.Body;
    if(!Was || P.Mix<1.) {
        // Out of another movement: first that one goes over into the nearest of the two.
        const EClip To=Was?EClip(int(static_cast<const FClip*>(P.Clip)-Clips)):Share<.5?Low:High;
        Perform(P,&Film(To),B.Phase*Film(To).Frames,Dt,.16);
        return true;
    }
    const EClip Now=Share<.5?Low:High;
    P.Clip=P.Old=&Film(Now); P.At=P.OldAt=B.Phase*Film(Now).Frames; P.Rate=P.OldRate=0.; P.Mix=1.;
    float* C=P.Rows;
    const float A=Row(Low), D=Row(High);
    const auto Before=[](float Is,float Then) { return FMath::Abs(Is-Then)<4.f?Then:Is; };
    C[3]=Before(A,C[2]); C[5]=Before(D,C[4]); C[2]=A; C[4]=D; C[6]=float(Share);
    return true;
}

// He himself in the ride of a friend. False: he does not ride along, or nobody can be seen in that ride.
bool AIslandPilot::SeatAtFriend(double Dt)
{
    const int Host=Game.company.host;
    if(!Samen || Host<0 || Host>=samen::Most) return false;
    auto& C=Cast2; const auto& B=Samen->Buddies[Host];
    if(B.bRides && B.bDrawn && B.Model>0 && samenbrug::HeroSits(*this,ModelAt(B.Model),Game.company.seat,SamenBody(Host),Dt)) return true;
    FTransform Place; const bool bSeen=SamenSeat(Host,Game.company.seat,Place);
    C.Time+=Dt;
    if(bSeen) {
        const bool bCheers=C.Cheer>0.; C.Cheer=FMath::Max(0.,C.Cheer-Dt);
        const EClip Which=bCheers?EClip::Cheer:EClip::Ride;
        Perform(C.Hero,&Film(Which),C.Time*30.,Dt,.3); Enliven(C.Hero,int(Which),C.Time*30.,-1.,Dt,.3,Place,true);
    }
    Stand(C.Hero,bSeen?Place:C.Hero.Was,bSeen); C.bAway=!bSeen;
    return true;
}

void AIslandPilot::SamenShow(double Dt)
{
    if(!Samen) return;
    FSamen& S=*Samen;
    S.Loud=0.; S.Tone=1.;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const Pose& Mine=Game.Player();
    const FTransform Face(FRotator(0.,-90.,0.));
    // First the rides, because somebody may be sitting in one of them.
    for(int i=0;i<samen::Most;i++) {
        auto& B=S.Buddies[i]; const auto& M=B.Raw;
        const bool Leaving=!B.bHere && B.Gone<1.4;
        if(!B.bHere && !Leaving) {
            if(B.bDrawn) {
                B.bDrawn=false; Stand(B.Body,B.Body.Was,false);
                SamenGarage(B.Rig,0); B.Model=-1; SamenDog(S,i,Dt);
            }
            continue;
        }
        if(!B.bKnown) continue;
        const bool Hides=(M.flags&samen::Flag::Hides)!=0 && !SpelRides(i);             // at the fair he sits in the same ride as here
        // He comes with a plop, and goes with one after he has waved.
        const double Want=Leaving?(B.Gone<1.15?1.:0.):Hides?0.:1., Old=B.Size;
        B.Size=Approach(B.Size,Want,Dt*(Want>B.Size?3.2:4.5));
        if((Old<=0. && B.Size>0.) || (Old>0. && B.Size<=0.)) SamenPlop(B.Real+FVector(0.,0.,.7),i);
        if(B.bLeapt) { B.Was=FVector(M.x,M.y,M.z); B.Pace=FVector2D(M.vx,M.vy).Size(); B.bFresh=true; if(Dt>0.) SamenPlop(B.Real+FVector(0.,0.,.7),i); }
        const FVector At(M.x,M.y,M.z);
        B.Far=FVector::Dist(B.Real,Eye);
        const FQuat Q(M.q.x,M.q.y,M.q.z,M.q.w);
        const double Grown=FMath::Max(.001,FMath::Sin(B.Size*UE_DOUBLE_PI*.5)*(1.+.22*FMath::Sin(B.Size*UE_DOUBLE_PI)));
        B.bRides=M.mode==samen::Mode::Ride;
        const FVector Went=At-B.Was; B.Was=At;
        if(B.bRides) {
            if(B.Model!=int(M.model)) { B.Model=int(M.model); B.Paint=0xffffffffu; B.bFresh=true; SamenGarage(B.Rig,B.Model); }
            B.Ride=FTransform(Q,At*100.,FVector(Grown));
            if(B.Rig.Root) SamenRide(S,i,Went,Dt);
        }
        if(B.Rig.Root && B.Rig.Root->IsVisible()!=(B.bRides && B.Size>0.)) {
            B.Rig.Root->SetVisibility(B.bRides && B.Size>0.,true);
            if(B.Rig.Seat) B.Rig.Seat->SetVisibility(false,true);
            for(auto* Lamp:B.Rig.Beacon) if(Lamp) Lamp->SetVisibility(false);
            B.Rig.bBraking=false;
        }
        if(M.mode==samen::Mode::Foot) {
            const double Pace=Dt>0.?FVector2D(Went.X,Went.Y).Size()/Dt:0.;
            B.Pace+=(Pace-B.Pace)*Ease(14.,Dt);
        }
        B.bDrawn=true;
    }
    // Whoever rides along presses the same buttons, and works the water cannon if there is one.
    for(int i=0;i<samen::Most;i++) {
        const auto& B=S.Buddies[i]; const auto& M=B.Raw;
        if(!B.bHere || !B.bKnown || !(M.mode==samen::Mode::Guest || M.mode==samen::Mode::Ride)) continue;
        const bool bGuest=M.mode==samen::Mode::Guest, bMine=bGuest && int(M.host)==S.Link.slot;
        if(bMine) samenbrug::Hears(*this,i,M);
        if(!(bGuest?M.does&4u:M.flags&samen::Flag::Work)) continue;
        if(bMine) { if(Game.active!=Foot) samenbrug::Sprays(*this,i,Game.model[Game.active],SamenBody(S.Link.slot),FVector(S.Mine.vx,S.Mine.vy,S.Mine.vz),M); continue; }
        const auto& H=S.Buddies[bGuest?M.host&7:i];
        if(H.bRides && H.bDrawn) samenbrug::Sprays(*this,i,H.Model,H.Ride,FVector(H.Raw.vx,H.Raw.vy,H.Raw.vz),M);
    }
    // And then everybody himself.
    bool bWith=false;
    for(int i=0;i<samen::Most;i++) {
        auto& B=S.Buddies[i]; const auto& M=B.Raw;
        if(!B.bDrawn || !B.bKnown) continue;
        if(Grounds) Grounds->Fellow(i,B.Body.Body[1],B.Body.bSeen,B.bDressed);                 // in the stadium he wears a shirt with his number
        const FVector Hier=B.bDressed?B.Place.GetLocation()*.01:FVector(M.x,M.y,M.z); const bool Blok=BlokShow->Mens(i,Hier);      // on the island of blocks he is made of blocks
        if(!B.bDressed || !(B.Worn==B.Face) || B.bBlok!=Blok) {
            const bool Wisselt=B.bDressed && B.bBlok!=Blok && B.Body.bSeen; TArray<FLinearColor> Bont; SamenDress(B.Body,B.Face,Blok,&Bont); B.Worn=B.Face; B.bDressed=true; B.bBlok=Blok;
            if(Wisselt) { B.Body.Hup=.55; BlokShow->Wissel(Hier*100.,1.5*SamenTall(i,1.),Bont); }
        }
        FTransform Place;
        // Somebody as big as a tower is seen from as much further away: from the mountain, wading in the bay.
        const double Ver=600.*FMath::Max(1.,Game.klein.Van(i)); for(auto* Part:B.Body.Body) if(Part) Part->SetCullDistance(float(Ver*100.));
        bool bSeen=B.Size>0. && B.Far<Ver;
        const double Clock=S.Clock+i*1.7; bool bStands=false,bDrives=false;
        // As soon as he has once been drawn alive (in a ride, at the fair, with a high five) his clothes play from his own card and from nothing else:
        // so every picture somebody has to fill that card. What says here what he does is remembered, and done just before he is put down (Lives).
        struct { EClip Which=EClip::Idle; double Frame=0., Fade=.2, Pace=-1.; bool bFeet=false; } Acts; bool bLives=false;
        const bool bFree=(M.flags&(samen::Flag::Aloft|samen::Flag::Swims|samen::Flag::Under))!=0;
        const auto Goes=[&](EClip Which,double Frame,double Fade,bool bFeet=false) { Perform(B.Body,&Film(Which),Frame,Dt,Fade); Acts={Which,Frame,Fade,-1.,bFeet && !bFree}; };
        const double Grown=FMath::Max(.001,B.Size)*SamenTall(i,1.+.005*B.Face.tall)*Game.klein.Van(i);      // his father is bigger
        if(int Nth=0,Many=0; SamenOnStage(i,Place,Nth,Many)) { bSeen=B.Size>0.; Place.SetScale3D(FVector(Grown)); SamenCheer(B.Body,Nth,Many,Place,Dt,i); bLives=true; }
        else if(B.bHere && (Place=B.Place,SpelSits(i,B.Body,Grown,Dt,Place))) { bSeen=B.Size>0.; bLives=true; }
        else if(M.mode==samen::Mode::Guest) {
            // Beside a friend, or beside himself.
            const bool bMine=int(M.host)==S.Link.slot; const auto& H=S.Buddies[M.host&7];
            const int Model1=bMine?int(S.Mine.model):H.Model; const bool bThere=bMine?S.Mine.mode==samen::Mode::Ride:H.bRides && H.bDrawn;
            const FVector Looks=SamenLooks(M,bThere?SamenBody(int(M.host)).GetLocation():FVector::ZeroVector,bThere?SamenBody(int(M.host)).Rotator().Yaw:0.);
            if(bThere && Model1>0 && samenbrug::Sits(*this,i,B.Body,ModelAt(Model1),int(M.seat),SamenBody(int(M.host)),B.Claps>0.?int(EClip::Clap):int(EClip::Ride),Grown,&Looks,Dt,Place,true,bMine?RigOf(Game.active)?RigOf(Game.active)->Wagen.Roll:0.:H.Rig.Wagen.Roll)) bLives=true;
            else { bSeen&=SamenSeat(int(M.host),int(M.seat),Place); Goes(EClip::Ride,Clock*30.,.3); }
            if(bMine || int(M.host)==Game.company.host) samenbrug::Beside(*this,int(M.seat),Place);
        } else if(B.bRides) {
            bSeen&=(M.sits&1)!=0;
            const FRotator Lean(FMath::RadiansToDegrees(M.back),0.,0.);
            Place=Face*FTransform(Lean,FVector(M.sx,M.sy,M.sz)*100.)*B.Ride;
            if(Game.company.Busy() && Game.company.host==i) samenbrug::Beside(*this,0,Place);
            const FVector Looks=SamenLooks(M,SamenBody(i).GetLocation(),SamenBody(i).Rotator().Yaw); B.Claps=FMath::Max(0.,B.Claps-Dt);
            if((M.sits&3)==3 && B.Model>0 && samenbrug::Steers(*this,i,B.Body,ModelAt(B.Model),SamenBody(i),!B.bHere?int(EClip::Wave):B.Claps>0.?int(EClip::Clap):int(EClip::Drive),M.steer,FMath::RadiansToDegrees(B.Rig.Wagen.Steer),B.Rig.Wagen.Roll,Grown,&Looks,Dt,Place)) bLives=true;
            else if(!B.bHere) Goes(EClip::Wave,Clock*30.,.2);
            else if(M.sits&4) Goes(EClip::Idle,Clock*30.,.2);
            else if(M.sits&2) Goes(EClip::Drive,Clock*30.,.2);
            else Goes(EClip::Ride,Clock*30.,.2);
        } else {
            Place=Face*FTransform(FQuat(M.q.x,M.q.y,M.q.z,M.q.w),FVector(M.x,M.y,M.z)*100.,FVector(Grown));
            B.Claps=FMath::Max(0.,B.Claps-Dt);
            const auto& Pair=S.Pairs[i];
            if(!B.bHere) Goes(EClip::Wave,Clock*30.,.2,true);
            else if(FTransform Rail; samenbrug::OnTrain(*this,i,Rail,bStands,bDrives)) { Place=Rail; Place.SetScale3D(FVector(Grown)); Goes(bStands?EClip::Idle:bDrives?EClip::Drive:EClip::Ride,Clock*30.,.25); }
            else if(FTransform Seat; samenbrug::OnAnimal(*this,i,Seat)) { Place=Seat; Place.SetScale3D(FVector(Grown)); Goes(EClip::Ride,Clock*30.,.25); }
            else if(Game.twosome.Busy() && Game.twosome.with==i && Game.active==Foot) {
                // The two of them: a hug, a dance, on his back. Where they stand and where their hands are is worked out here just as it is over there.
                bWith=samenbrug::Together(*this,i,B.Body,Game.twosome,M,Grown,int(EClip::Idle),Clock*30.,B.Pace,Dt,Place); bLives=bWith;
                if(!bWith) Goes(Game.twosome.what==Twosome::Does::Dance?EClip::Dance:Twosome::Long(Game.twosome.what)>0.?EClip::Clap:EClip::Idle,Clock*30.,.2,true);
            }
            else if(Pair.What && S.Buddies[Pair.With&7].bHere && samenbrug::Others(*this,i,B.Body,Pair.What,Twosome::Moves(Twosome::Does(Pair.What),double(int32(Game.twosome.clock-(Pair.What==uint8(Twosome::Does::Ball)?Pair.Thrown:Pair.Began)))*.001),Pair.bFirst,S.Buddies[Pair.With&7].Place,Grown,Dt,Place)) bLives=true;
            else if(B.Claps>0. && B.Pace<.6) Goes(EClip::Clap,(1.6-B.Claps)*30.,.12,true);
            else if(SamenWalk(S,i,Dt)) Acts={EClip(int(static_cast<const FClip*>(B.Body.Clip)-Clips)),B.Body.At,.16,B.Pace,!bFree};
            else {
                const EClip Which=EClip(FMath::Clamp(int(M.clip),0,int(EClip::Count)-1));
                const bool Steps=Which>=EClip::Walk && Which<=EClip::Sprint;
                const FClip& K=Film(Steps?EClip::Idle:Which);
                double Frame=M.frame;
                if(K.Loop) {
                    // It runs on by itself, and stays with what he does over there without ever jumping.
                    const double Old=B.Body.Clip==&K?B.Body.At+Dt*30.:Frame;
                    double Gap=Steps?0.:FMath::Fmod(Frame-Old,double(K.Frames)); if(Gap>K.Frames*.5) Gap-=K.Frames; if(Gap<-K.Frames*.5) Gap+=K.Frames;
                    Frame=Old+Gap*Ease(6.,Dt);
                    if(Frame>K.Frames*64.) Frame-=K.Frames*64.;
                }
                Goes(Steps?EClip::Idle:Which,Frame,Which==EClip::Jump?.06:.2,true); if(Acts.Which==EClip::Idle) Acts.Pace=B.Pace;
            }
        }
        if(bSeen && B.bRides) Place.SetScale3D(FVector(Grown));
        KleinInHand(i,Place); B.Place=Place;
        // Hide and seek: a crate with two eyes, and he is in it.
        if(const int Is=bSeen && M.mode==samen::Mode::Foot && !B.bDeck?int(M.guise):0; (Is || S.Guises[i].What) && SamenGuise(i,FMath::Min(Is,int(Guise::Count)-1),FVector(M.x,M.y,M.z),FMath::Atan2(2.*(M.q.w*M.q.z+M.q.x*M.q.y),1.-2.*(M.q.y*M.q.y+M.q.z*M.q.z)),B.Pace,Dt)) bSeen=false;
        if(bSeen && !bLives) {
            // Close by and standing still they look at each other. And who is tiny takes many small steps, that nobody can put on the ground one by one.
            const double Maat=Game.klein.Van(i), Small=FMath::Clamp(Maat*2.,.02,1.); const FVector Eyes=Cast2.Hero.Was.TransformPosition(FVector(0.,0.,125.));
            const bool bMeets=Acts.Which==EClip::Idle && Acts.bFeet && B.Pace<.3 && Cast2.Hero.bSeen && !B.bDeck && FVector::Dist(Eyes,Place.GetLocation())<500.;
            // On somebody's open hand he goes along without a step of his own; and the two of them look at each other, however far that is.
            const auto* W=Game.klein.in.get(); const bool bGedragen=W && W->samen.al[size_t(i)].is && W->samen.al[size_t(i)].bij>=0, bKijken=W && Cast2.Hero.bSeen && (W->samen.houdt==i || (W->samen.bij==i && B.Pace<.3*Maat));
            samenbrug::Lives(*this,i,B.Body,int(Acts.Which),Acts.Frame,bGedragen || Acts.Pace<0.?-1.:Acts.Pace/Small,Acts.bFeet && !bGedragen && Small>=1.,Grown,bMeets || bKijken?&Eyes:nullptr,Dt,Place,Acts.Fade);
        }
        if(bSeen || B.Body.bSeen) Stand(B.Body,Aan(Place,B.bDeck),bSeen);
        if(bSeen && M.mode==samen::Mode::Foot && !B.bDeck) SamenFeet(S,i,Dt);
        SamenDog(S,i,Dt);
    }
    if(!bWith && WithTown.What==EDuo::None && !(Grounds && Grounds->MascotBusy())) samenbrug::Apart(*this);      // with somebody of the town or the zebra of the stadium: that was set just before this
    (void)Mine;
}

// On the neck shield of a triceratops, up on the head of the long-neck, or on the way down her back: on the one that walks here.
bool AIslandPilot::DinoZit(int Friend,FTransform& Seat) const
{
    Dinos::Seat Q; if(!Samen || !Samen->Beesten.SeatOf(Game.dinos,Friend,Q)) return false;
    Seat=FTransform(FRotationMatrix::MakeFromXZ(FVector(Q.fx,Q.fy,Q.fz),FVector(Q.ux,Q.uy,Q.uz)).ToQuat(),FVector(Q.x,Q.y,Q.z)*100.);
    Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat; return true;
}

// One ride of a friend. Everything that turns, leans and shines comes from how it moves and from a few words he sends along.
void AIslandPilot::SamenRide(FSamen& S,int Which,const FVector& Went,double Dt)
{
    auto& B=S.Buddies[Which]; const auto& M=B.Raw; FRig& Rig=B.Rig;
    const Model& Type=ModelAt(B.Model);
    const Pose& Mine=Game.Player();
    const double T=S.Clock;
    if(Game.company.Busy() && Game.company.host==Which) samenbrug::Aboard(*this,Rig,Which,Game.company.seat,B.Model,M.form<=uint8(Kind::Heli)?Kind(M.form):Type.kind,B.Ride,M,Dt);
    Rig.Root->SetWorldTransform(B.Ride);
    const FVector Nose=B.Ride.GetUnitAxis(EAxis::X), Side=B.Ride.GetUnitAxis(EAxis::Y), At=B.Ride.GetLocation()*.01;
    const double Yaw=FMath::Atan2(Nose.Y,Nose.X);
    if(B.Paint!=M.paint) {
        B.Paint=M.paint;
        for(auto* Coat:Rig.Coat) if(Coat) Coat->SetVectorParameterValue(Rig.CoatParam,Colour(M.paint));
    }
    const double Along=FVector::DotProduct(Went,Nose), Speed=B.bLeapt || Dt<=0.?FMath::Sqrt(M.vx*M.vx+M.vy*M.vy+M.vz*M.vz):Along/Dt;
    const double Before=B.Pace;
    if(B.bFresh || B.bLeapt) { B.Pace=Speed; B.Yaw=Yaw; Rig.Springs=Sway(); }
    else B.Pace+=(Speed-B.Pace)*Ease(9.,Dt);
    const double Turned=Wrap(Yaw-B.Yaw); B.Yaw=Yaw;
    const Kind Now=Type.shifts && M.form>0 && M.form<=uint8(Kind::Heli)?Kind(M.form):Type.kind;
    const bool Air=(M.flags&samen::Flag::Aloft)!=0, Close=B.Far<90.;
    if(Now==Kind::Car) {
        double Front=Type.wheel>0.?Type.wheel:.393, Rear=Type.rearWheel>0.?Type.rearWheel:Front;
        if(const Fitting* Place=Type.body && !Type.shifts && !Rig.Kind?FittingOf(Type.body):nullptr; Place && Place->Rolls()) { Front=Place->round[0]; Rear=Place->round[1]; }
        const double Turn=M.steer*29.*LockOf(Type.id)/(1.+FMath::Abs(B.Pace)*.03);
        auto& Set=Rig.Wheel;
        if(!Set.bKnown) { Set.bKnown=true; for(int j=0;j<6;j++) if(Rig.Axle[j]) Set.Rest[j]=Rig.Axle[j]->GetRelativeLocation(); }
        Set.Steer+=(Turn-Set.Steer)*Ease(18.,Dt);
        const double Origin=WheelOrigin(Type);
        for(int j=0;j<6;j++) if(Rig.Axle[j]) {
            const double Radius=FMath::Max(.2,j<2?Front:Rear);
            if(!B.bLeapt) Set.Rolled[j]=Wrap(Set.Rolled[j]-Along/Radius);
            // Each wheel stands on the road that is drawn under it here, whatever the few centimetres of the line are.
            double High=0.;
            if(Close && !Air) {
                const FVector Foot=B.Ride.TransformPosition(FVector(Set.Rest[j].X,Set.Rest[j].Y,Origin*100.))*.01;
                const double Floor=Game.Floor(Foot.X,Foot.Y,Foot.Z+.35), Deck=Floor+RoadDeck.Rise(Foot.X,Foot.Y,Floor);
                if(FMath::Abs(Deck-Foot.Z)<.45) High=FMath::Clamp(Deck-Foot.Z,-.2,.25);
            }
            Set.Up[j]+=(High-Set.Up[j])*Ease(24.,Dt);
            Rig.Axle[j]->SetRelativeLocationAndRotation(Set.Rest[j]+FVector(0.,0.,Set.Up[j]*100.),FRotator(FMath::RadiansToDegrees(Set.Rolled[j]),j<2?Set.Steer:0.,0.));
        }
        if(Dt>0. && Close) {
            Rig.Springs.Step(UndercartOf(Type),FMath::Clamp((B.Pace-Before)/Dt,-26.,22.),FMath::Clamp(B.Pace*Turned/Dt,-20.,20.),0.,FMath::Min(Dt,.1));
            island::Motion Body;
            Body.squat=Rig.Springs.dive; Body.lean=Rig.Springs.lean; Body.compression=-Rig.Springs.heave;
            SettleBody(Rig.Body,Rig.Rest,&Body);
        }
        const bool Brake=(M.flags&samen::Flag::Brake)!=0;
        if(Rig.bBraking!=Brake && Rig.Tail) {
            Rig.bBraking=Brake;
            if(Rig.bTailPower) Rig.Tail->SetScalarParameterValue(TEXT("EmissivePower"),Brake?6.f:0.f);
            else Rig.Tail->SetVectorParameterValue(TEXT("Tint"),Brake?FLinearColor(3.2f,.032f,.012f):FLinearColor(.24f,.003f,.003f));
        }
    }
    if(Type.shifts && Type.trick!=Trick::Gift) {
        // The flying car: wings out in the air, floats out on the water, and the wheels turned flat like four little engines (UpdateRigs).
        Rig.Spread=Approach(Rig.Spread,Now==Kind::Heli?1.:0.,Dt*2.1); Rig.Wet=Approach(Rig.Wet,Now==Kind::Boat?1.:0.,Dt*2.4);
        const double Out=FMath::SmoothStep(0.,1.,Rig.Spread), Swim=FMath::SmoothStep(0.,1.,Rig.Wet), Flat=FMath::Max(Out,.55*Swim);
        Rig.Fly=FMath::Fmod(Rig.Fly+Dt*Out*1900.,360.);
        for(int k=0;k<2;k++) if(Rig.Wing[k]) {
            const double D=k?1.:-1.; const bool Open=Rig.Spread>.02, Float=Rig.Wet>.02;
            if(Open!=Rig.Wing[k]->IsVisible()) Rig.Wing[k]->SetVisibility(Open,true);
            Rig.Wing[k]->SetRelativeRotation(FRotator(0.,0.,-D*(78.*(1.-Out)-2.-5.*FMath::Clamp(M.vz/20.,-1.,1.))));
            Rig.Wing[k]->SetRelativeScale3D(FVector(.35+.65*Out,.12+.88*Out,.5+.5*Out));
            Rig.Fan[k]->SetRelativeRotation(FRotator(0.,D*Rig.Fly,0.));
            if(Float!=Rig.Float[k]->IsVisible()) Rig.Float[k]->SetVisibility(Float,true);
            Rig.Float[k]->SetRelativeLocation(FVector(5.,D*(62.+72.*Swim),26.-20.*Swim));
            Rig.Float[k]->SetRelativeScale3D(FVector(.45+.55*Swim,.3+.7*Swim,.3+.7*Swim));
        }
        for(int j=0;j<4;j++) if(Rig.Axle[j]) {
            const double D=j%2?1.:-1.;
            const FVector Hub=Rig.Hub[j]+FVector(0.,-D*9.*Flat,8.*Flat+100.*Rig.Wheel.Up[j]*(1.-Flat));
            if(Flat>.01) { Rig.Axle[j]->SetRelativeLocation(Hub); Rig.Axle[j]->SetRelativeRotation((FRotator(0.,0.,D*84.*Flat).Quaternion()*FRotator(FMath::RadiansToDegrees(Rig.Wheel.Rolled[j]),0.,0.).Quaternion()).Rotator()); }
            const bool Lit=Out>.35;
            if(Rig.Glow[j] && Lit!=Rig.Glow[j]->IsVisible()) Rig.Glow[j]->SetVisibility(Lit,true);
            if(Lit && Rig.Glow[j]) Rig.Glow[j]->SetRelativeLocation(Hub-FVector(0.,0.,17.+1.5*FMath::Sin(T*23.+j)));
        }
    }
    // Rotors and propellers.
    Rig.Whirl=Approach(Rig.Whirl,1.,Dt*.9);
    Rig.Turn=FMath::Fmod(Rig.Turn+Dt*Rig.Whirl*(Type.kind==Kind::Heli?1150.:1700.),360.);
    for(int k=0;k<2;k++) if(Rig.Spin[k]) {
        const double A=Rig.Turn*(k?1.9:1.);
        Rig.Spin[k]->SetRelativeRotation(Rig.SpinAxis[k]==1?FRotator(0.,A,0.):Rig.SpinAxis[k]==2?FRotator(0.,0.,A):FRotator(A,0.,0.));
    }
    for(int k=0;k<2;k++) if(Rig.Beacon[k]) {
        const bool Lit=(M.flags&samen::Flag::Siren) && B.Size>0. && (FMath::Frac(T*2.6)<.5)==(k==0);
        if(Rig.Beacon[k]->IsVisible()!=Lit) Rig.Beacon[k]->SetVisibility(Lit);
    }
    // What the lamps and the paint are told (IslandShine.cpp). The snow blows off it here as it does on his own screen.
    if(B.bFresh) B.Free=1.;
    B.Free=shine::Blown(B.Free,B.Pace,true,Game.weather.white,Game.weather.snow,Dt);
    if(Type.kind!=Kind::Car) shine::Snow(Rig.Root,B.Free,B.Said[shine::Free],B.bFresh);
    if(Type.kind==Kind::Car) {
        B.Shine=Approach(B.Shine,1.,Dt*2.4);
        const double Dark=FMath::Clamp(1.25-1.6*Game.weather.Daylight(),0.,1.);
        const bool Wink=FMath::Abs(M.steer)>.55 && FMath::Abs(B.Pace)>.5 && FMath::Abs(B.Pace)<17. && FMath::Frac(T*1.45)<.55;
        const float Values[shine::Count]={float(B.Shine*(.16+.84*Dark)),float(M.flags&samen::Flag::Brake?1.:0.),float(B.Shine*(.25+.75*Dark)),float(M.flags&samen::Flag::Astern?1.:0.),
            Wink && M.steer<0.?1.f:0.f,Wink && M.steer>0.?1.f:0.f,0.f,float(B.Free)};
        shine::Tell(Rig.Root,Values,B.Said,B.bFresh);
    }
    if(Type.wagen) { Pose Has; Has.x=At.X; Has.y=At.Y; Has.z=At.Z; Has.yaw=Yaw; Has.speed=B.Pace; Has.vz=M.vz; WagenFriend(Rig,Which,B.Model,Has,Dt>0.?Turned/Dt:0.,M.gas,Air,Now==Kind::Boat,B.Far,Dt); }          // round six: its trick, its wagons (IslandWagensShow.cpp)
    B.bFresh=false;
    // And when it is damaged: smoke, and in the end fire, where he would see it on his own ride (IslandWreck.cpp).
    if(Dt>0. && M.wear>6 && B.Far<260. && T>=B.Soot) {
        B.Soot=T+.04;
        const double Wear=FMath::Min(1.,M.wear/30.), Size=FMath::Clamp(Type.length/4.6,.7,2.2);
        const FVector Spot=B.Ride.TransformPositionNoScale(FVector(Type.length*(Now==Kind::Boat?-.4:.34),0.,Now==Kind::Car?FMath::Max(.8,Type.wheel*2.):1.3)*100.)*.01;
        Wreck.Smoulder(Spot+Wreck.Around()*.25*Size,M.wear>30?1.:FMath::Clamp((Wear-.2)*1.05,0.,.95),Size*(.55+.6*Wear),FVector(M.vx,M.vy,M.vz));
    }
    // What it throws up: spray behind a boat, dust and rain behind wheels.
    if(Dt>0. && B.Far<160. && FMath::Abs(B.Pace)>3. && T>=B.Emitted) {
        B.Emitted=T+.045;
        const double Fast=FMath::Abs(B.Pace);
        if(Now==Kind::Boat && !(M.flags&samen::Flag::Under)) for(double D:{-1.,1.}) {
            Effects.Emit(FVector(At.X,At.Y,WaterTop(At)+.25)-Nose*Type.length*.42+Side*(D*Type.width*.3),Nose*(-Fast*.12)+Side*(D*Draw(.5,2.2))+FVector(0.,0.,Draw(1.2,2.6)+Fast*.05),FLinearColor(.86f,.95f,1.f,.46f),EIslandMask::Spray,Draw(.45,.8),.4,1.2+Fast*.04,9.);
            Effects.Emit(FVector(At.X,At.Y,WaterTop(At)+.12)-Nose*Type.length*.5+Side*(D*Type.width*.24),Nose*(-Fast*.05),FLinearColor(.93f,.98f,1.f,.34f),EIslandMask::Foam,1.3,.6,1.1,.0);
        }
        if(Now==Kind::Car && !Air) {
            const bool Firm=!Game.paved || Game.paved(At.X,At.Y,At.Z);
            const double Soak=Game.weather.wet, White=Snowfield(At.X,At.Y,At.Z), Sandy=FMath::Max(Strand(At.X,At.Y),Desert(At.X,At.Y));
            const FLinearColor Earth=FMath::Lerp(FMath::Lerp(FLinearColor(.3f,.26f,.16f,.13f),FLinearColor(.72f,.57f,.38f,.3f),float(Sandy)),FLinearColor(.94f,.97f,1.f,.4f),float(White));
            for(double D:{-1.,1.}) {
                const FVector Tyre=At+Side*(D*Type.width*.4)-Nose*(Type.length*.36)+FVector(0.,0.,.15);
                if(!Firm && Fast>6.) Effects.Emit(Tyre,Side*(D*Draw(.2,1.6))+FVector(0.,0.,Draw(.6,1.9))+Nose*Fast*Draw(.12,.3),Earth.CopyWithNewOpacity(float(Earth.A*FMath::Min(1.,(Fast-6.)/16.))),EIslandMask::Smoke,Draw(.7,1.5),.3,1.5+Fast*.03,.1,Draw(-.8,.8));
                if(Firm && Soak>.25 && Fast>7.) Effects.Emit(Tyre,Side*(D*Draw(.3,1.6))+FVector(0.,0.,Draw(.8,2.6))+Nose*Fast*.4,FLinearColor(.78f,.84f,.92f,float(.085*Soak*FMath::Min(1.,Fast/28.))),EIslandMask::Spray,Draw(.3,.55),.22,.9+Fast*.02,4.);
            }
        }
    }
    // How it sounds from here: the loudest one is heard, higher while it comes closer.
    if(!InMenu() && B.Size>0.) {
        const FVector To=At-FVector(Mine.x,Mine.y,Mine.z);
        const double Far=FMath::Max(1.,To.Size()), Fast=FMath::Abs(B.Pace);
        const double Closing=-(To.X*(M.vx-FMath::Cos(Mine.yaw)*Mine.speed)+To.Y*(M.vy-FMath::Sin(Mine.yaw)*Mine.speed))/Far;
        const double Gain=.5*FMath::Square(FMath::Max(0.,1.-Far/(Now==Kind::Car?120.:220.)))*(.45+.55*FMath::Max(M.gas,FMath::Min(1.,Fast/30.)));
        // Whoever sits beside him on the sofa is heard out of his own half.
        if(Gain>S.Loud && Which!=bank::Beside() && !bank::Right()) { S.Loud=Gain; S.Voice=Now; S.Tone=(.7+.55*M.revs+Fast*.004)*(1.+FMath::Clamp(Closing/340.,-.25,.3)); }
    }
}
