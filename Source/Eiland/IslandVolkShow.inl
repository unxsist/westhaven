// Whoever is near him comes alive: the people of the town and his friends from the story (IslandVolkLeeft.inl), drawn one by one with bones of
// their own instead of a movement from a texture. And they do something with him: a high five, a hug, a dance, a picture together (IslandDuo.h).
// Included at the end of IslandAlive.cpp. IslandFolk.cpp and IslandCast.cpp decide who is where and what he does; here is only how that looks.
#pragma once
#include "IslandVolkLeeft.inl"
#include "IslandTownsfolk.inl"

struct FVolkShown { FVolkAlive Life; TArray<float> Was; FRandomStream Dice; FVector At=FVector::ZeroVector; double HailAge=0., Away=1., Row=0., Eye=108., Waits=0.; int Stands=0; bool bHails=false; };

namespace
{
constexpr uint8 Nobody=255, Answers=8;                         // in FFolk: holds nothing, and from here on a clip is an answer by number
// The bones of one of them to his card: his own places at rest, in the centimetres of his own model.
void ToKin(const FKin& K,UTexture2D* Card,const FBody& Bones,TArray<float>& Was,bool bAnew)
{
    static FBody Own; for(int i=0;i<B::Bones;i++) { Own.G[i]=Bones.G[i]; Own.P[i]=Bones.P[i]*K.Tall-Bones.G[i].RotateVector(K.Skin[i])+Bones.G[i].RotateVector(B::Rest[i]); }
    ToCard(Card,Own,Was,bAnew);
}
// A sound by its name, for one that comes from another part; the other one as long as it is not there.
ESound SoundOr(const char* Name,ESound Else)
{
    static const char* const Names[]={
#define X(N) #N,
        ISLAND_SOUNDS(X)
#undef X
    };
    for(int i=0;i<int(UE_ARRAY_COUNT(Names));i++) if(!std::strcmp(Names[i],Name)) return ESound(i);
    return Else;
}
}

// ---------------------------------------------------------------- who
// The nearest ones, at most VolkMost of them; one newcomer in a picture, so nobody feels it.
void AIslandPilot::PickVolk()
{
    const FVector Eye=Camera->GetComponentLocation()*.01, Ahead=Camera->GetForwardVector(); const Pose& P=Game.Player(); const FVector2D Him(P.x,P.y);
    const bool bSlow=FMath::Abs(P.speed)<12. && !InMenu();
    const auto Fits=[&](const FFolk& F) { return F.Person>=0 && !F.bAway && F.Rolls==Nobody && F.Mate!=FPlekShow::Keeper && F.Does!=uint8(IslandTown::EDo::Swing) && !OnStage(F) && F.Size>.3; };
    const auto Far=[&](const FFolk& F) {
        const FVector To=FVector(F.Spot.X,F.Spot.Y,F.Height+1.)-Eye; const double D=FMath::Min(To.Size(),FVector2D::Distance(F.Spot,Him)+1.5);
        return D+(FVector::DotProduct(To,Ahead)<-1.?9.:0.)+(F.Shy>0.?4.:0.);
    };
    const auto Leaves=[&](FNearby& One) {
        FFolk& F=Folk[One.Who]; F.Lives=255;
        // From here on he plays from the texture again, and goes on where he was.
        if(F.Clip==1 && One.Life) F.Frame=One.Life->Life.Phase*TownCast(F).Walk.Frames;
        One.Who=-1; Stand(One.Body,One.Body.Was,false);
    };
    int Free=-1; double Worst=0.; int WorstOf=-1;
    for(int i=0;i<Nearby.Num();i++) {
        FNearby& One=Nearby[i]; if(One.Who<0) { if(i<VolkMost && Free<0) Free=i; continue; }
        const double D=Folk.IsValidIndex(One.Who) && Fits(Folk[One.Who])?Far(Folk[One.Who]):1.e6;
        if(i>=VolkMost || D>21.) { Leaves(One); if(i<VolkMost && Free<0) Free=i; continue; }
        if(D>Worst && One.Who!=WithTown.Who) { Worst=D; WorstOf=i; }
    }
    if(Free<0 && Nearby.Num()<VolkMost) Free=Nearby.Num();
    if(!bSlow) return;
    int Best=-1; double Nearest=Free>=0?15.:FMath::Min(15.,Worst-3.);          // who is in takes turns with somebody else only when that one is a good deal nearer
    for(int i=0;i<Folk.Num();i++) {
        const FFolk& F=Folk[i]; if(F.Lives!=255 || FMath::Abs(F.Spot.X-Him.X)>26. || FMath::Abs(F.Spot.Y-Him.Y)>26. || !Fits(F)) continue;
        if(const double D=Far(F);D<Nearest) { Nearest=D; Best=i; }
    }
    if(Best<0) return;
    if(Free<0) { Leaves(Nearby[WorstOf]); Free=WorstOf; }
    if(Free>=Nearby.Num()) Nearby.SetNum(Free+1);
    while(VolkBones.Num()<=Free) VolkBones.Add(BoneCard());
    FNearby& One=Nearby[Free]; FFolk& F=Folk[Best]; UTexture2D* Card=VolkBones[Free]; if(!Card) return;
    if(One.Person!=F.Person) { if(!VolkWears(Free,0,IslandTown::People[F.Person].Mesh)) { F.Lives=255; return; } One.Person=F.Person; One.Warm=-1; }
    const int Now=F.bBrolly?int(IslandTown::EHold::Brolly):F.Holds==Nobody?-1:int(F.Holds); const TCHAR* Has=VolkHolds(F.Person,Now);
    if(!Has) { if(One.Holds>=0 && One.Body.Body[1]) { One.Body.Body[1]->DestroyComponent(); One.Body.Body[1]=nullptr; } One.Holds=-1; }
    else if(VolkWears(Free,1,Has)) One.Holds=Now;
    One.Who=Best; F.Lives=uint8(Free); F.bLived=false;
    One.Body.Rows[0]=float(F.Luck); One.Body.Rows[1]=float(.92+.16*FMath::Frac(F.Luck*7.)); One.Body.Rows[2]=0.f; One.Body.Rows[3]=1.f; One.Body.Rows[4]=0.f; One.Body.Rows[5]=1.f; One.Body.Rows[6]=0.f;
    One.Body.bSeen=false; One.Life=MakeShared<FVolkShown>(); One.Life->Dice.Initialize(int32(F.Luck*1.e6)+77);
}

// What he wears or holds (part 1), on the bones of his own card.
const TCHAR* AIslandPilot::VolkHolds(int Person,int What)
{
    if(What>=0) for(const auto& H:IslandTown::Holds) if(H.Rig==IslandTown::People[Person].Rig && int(H.What)==What) return H.Mesh;
    return nullptr;
}
bool AIslandPilot::VolkWears(int Slot,int Part,const TCHAR* Path)
{
    auto& One=Nearby[Slot]; UTexture2D* Card=VolkBones[Slot];
    auto*& Body=One.Body.Body[Part]; auto* Mesh=Path?LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
    if(!Mesh) { if(Body) Body->SetVisibility(false); return false; }
    if(!Body) Body=CastMesh(Path,1,0.f);
    else if(Body->GetStaticMesh()!=Mesh) { Body->EmptyOverrideMaterials(); Body->SetStaticMesh(Mesh); }
    if(!Body) return false;
    for(int i=0;i<Body->GetNumMaterials();i++) {
        auto* Skin=::Cast<UMaterialInstanceDynamic>(Body->GetMaterial(i)); if(!Skin) Skin=Body->CreateDynamicMaterialInstance(i);
        if(Skin) Skin->SetTextureParameterValue(TEXT("Bones"),Card);
    }
    if(Part) Body->SetCastShadow(false);
    return true;
}

// ---------------------------------------------------------------- how
void AIslandPilot::LiveVolk(double Dt)
{
    using IslandTown::EDo; const Pose& P=Game.Player(); static FBody Bones;
    StepWithTown(Dt);
    for(int n=0;n<Nearby.Num();n++) {
        FNearby& One=Nearby[n]; if(One.Who<0 || !One.Life || !One.Body.Body[0]) continue;
        FFolk& F=Folk[One.Who]; auto& L=*One.Life; auto& A=L.Life; UTexture2D* Card=VolkBones[n]; const int Rig=IslandTown::People[F.Person].Rig; const FKin& K=KinOf(Rig);
        if(F.Shy>0.) { if(One.Body.bSeen) Stand(One.Body,One.Body.Was,false); A.bFresh=true; continue; }
        const bool bWith=WithTown.Who==One.Who && WithTown.What!=EDuo::None;
        FTransform Body=One.At; if(bWith) Body=WithTown.Theirs;
        const double Size=F.Size, Big=Size*K.Tall; Body.SetScale3D(FVector(Big));
        if(!One.Body.bSeen || FVector::DistSquared(Body.GetLocation(),L.At)>160000.) A.bFresh=true;
        const FVector Goes=Dt>0. && !A.bFresh?(Body.GetLocation()-L.At)*.01/Dt:FVector::ZeroVector; L.At=Body.GetLocation();
        FVolkWants W; const int Do=F.Clip==0?F.Rest:F.Clip==1?F.Goes:F.Clip==2?int(EDo::Jog):F.Clip>=Answers?F.Clip-Answers:F.Does; const EDo What=EDo(Do);
        const bool bGoes=F.Clip==1 || F.Clip==2, bSits=TownSits(F), bStill=What==EDo::Idle || What==EDo::Stand || What==EDo::Hips;
        W.bKin=(bGoes || bStill) && (F.Goes==uint8(EDo::Walk) || F.Goes==uint8(EDo::Jog)); W.Walks=int(EDo::Walk); W.Runs=int(EDo::Jog); W.Stands=bGoes?A.bFresh?int(F.Rest):L.Stands:Do; if(W.Stands>int(EDo::Hips)) W.Stands=int(EDo::Idle); L.Stands=W.Stands;
        if(A.bFresh && F.Clip==1) A.Phase=FMath::Frac(F.Frame/double(K.Of->Strips[W.Walks].Frames));
        W.Does=Do; W.Row=F.Frame; W.Beat=F.Beat; W.Speed=W.bKin?Goes.Size2D():0.;
        W.bOwn=!bSits && What!=EDo::Hop && What!=EDo::Cheer && What!=EDo::Dance && What!=EDo::Kick && What!=EDo::Scatter;
        W.Fade=F.Clip==2?.12:F.bMood || What==EDo::Rug?.45:.26;
        // What he has in his hand stays there; it is his other hand that waves.
        const bool bFull=F.bBrolly || (F.Holds!=Nobody && F.bHandFull && F.Holds!=uint8(IslandTown::EHold::Cup));
        if(bFull && F.Clip>=Answers && What!=EDo::Hop) {
            if(!L.bHails) { L.bHails=true; L.HailAge=0.; }
            W.Hails=int(EDo::Wave); W.HailRow=30.*L.HailAge; L.HailAge+=Dt; W.Does=F.bBrolly?int(F.Rest):int(F.Does); W.bKin=!F.bBrolly && (EDo(F.Does)==EDo::Stand || EDo(F.Does)==EDo::Hips); W.Stands=W.bKin?int(F.Does):int(F.Rest); W.Row=L.Row; W.bOwn=true;
        } else L.bHails=false;
        if(W.Hails<0) L.Row=F.Frame; else { L.Row+=30.*Dt; W.Row=L.Row; }
        // His eyes: where the game has his head go, but never through his own shoulder. And whoever sees him, smiles.
        W.Look=-FMath::RadiansToDegrees(F.Look); W.Nod=FMath::RadiansToDegrees(F.Nod);
        const double Dist=FVector2D::Distance(F.Spot,FVector2D(P.x,P.y)); const bool bSees=Dist<9. && FMath::Abs(F.Look)>.02;
        if(SmallLife.Chat.Who==One.Who && SmallLife.Chat.Age<1.6) W.Speaks=1.; else if(What==EDo::Phone || What==EDo::Sittalk) W.Speaks=.55; else if(What==EDo::Rug) W.Speaks=.35;
        W.Glad=F.Clip>=Answers || bWith?1.:bSees?.35+.4*FMath::Frac(F.Luck*13.7):0.;
        const double Lift=.62*FMath::Sin(PI*F.Hop); W.bGround=F.Hop<=0. || Lift<.02; W.Climb=W.bGround?0.:Goes.Z; W.Gap=Lift;
        duo::Hold H; const FTwo& Two=WithTown.Does;
        if(bWith && Two.What!=EDuo::None) {
            double Row=0.; EClip Which=EClip::Idle; if(Together(Two.What,Two.T,Two.bFirst,0.,Which,Row)) { W.Two=Which; W.TwoRow=Row; W.Fade=.16; W.bGround=true; }
            H=duo::Touch(Two.What,Two.T,DuoSpot(Body),DuoSpot(Two.Other),Two.bFirst);
            const FVector3f To=FVector3f(Body.InverseTransformPosition(DuoLooks(Two,Body)))-FVector3f(0.f,0.f,float(L.Eye));
            W.Look=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(To.X,To.Y)),-60.,60.); W.Nod=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(To.Z,FMath::Sqrt(To.X*To.X+To.Y*To.Y))),-34.,34.);
        }
        const double Own=Body.GetLocation().Z*.01-(W.bGround?0.:Lift); const bool bFixed=F.bDeck || F.bHeld || bSits;
        const auto Soil=[&](double X,double Y,double) {
            if(bFixed) return Own; double Z=Game.Floor(X,Y,Own+.35); Z+=RoadDeck.Rise(X,Y,Z);
            return FMath::Abs(Z-Own)>.34?Own:Z;                   // his place says how high he stands; the ground only how his feet go there
        };
        const double Heading=FMath::DegreesToRadians(Body.Rotator().Yaw+90.);
        alive::Enliven(K,A,W,Body,Big,Heading,Dt,Soil,[&] { return double(L.Dice.FRand()); },[&](FStance& S,FBody& Bent) {
            A.Two.Lean(bWith?Two.What:EDuo::None,H,Two.bFirst,[&](const duo::Dot& D) { return FVector3f(Body.InverseTransformPosition(FVector(D.x,D.y,D.z)*100.)); },
                [&](const duo::Dot& D) { return FVector3f(Body.InverseTransformVectorNoScale(FVector(D.x,D.y,D.z))); },Big,Dt,S,Bent); },Bones);
        ToKin(K,Card,Bones,L.Was,!One.Body.bSeen);
        L.Eye=Bones.P[B::Head].Z;
        // His knitted hat and scarf when it is cold; the hair goes in under the hat.
        if(const int Cosy=WarmNow(F.Person)?WarmFor(F.Person):-2;Cosy!=One.Warm) {
            One.Warm=Cosy; HideHair(One.Body.Body[0],Cosy==int(IslandTown::EHold::Wol));
            if(const TCHAR* Path=VolkHolds(F.Person,Cosy)) VolkWears(n,2,Path); else if(One.Body.Body[2]) { One.Body.Body[2]->DestroyComponent(); One.Body.Body[2]=nullptr; }
        }
        Body.SetScale3D(FVector(Size)); Stand(One.Body,Body,true);
        // For a high five he puts away what he has in his hand. When it rains his umbrella opens instead of it, and closes again afterwards.
        const int Wish=F.bBrolly?int(IslandTown::EHold::Brolly):F.Holds==Nobody?-1:int(F.Holds); const bool bOther=Wish!=One.Holds;
        if(bOther && (!One.Body.Body[1] || L.Away<.02)) {
            if(const TCHAR* Path=VolkHolds(F.Person,Wish);Path && VolkWears(n,1,Path)) { One.Holds=Wish; L.Away=.001; Stand(One.Body,Body,true); }
            else if(Wish<0) { if(One.Body.Body[1]) { One.Body.Body[1]->DestroyComponent(); One.Body.Body[1]=nullptr; } One.Holds=-1; }
        }
        if(auto* Thing=One.Body.Body[1]) {
            L.Away=FMath::Clamp(L.Away+(bWith || bOther || (!F.bHandFull && !F.bBrolly)?-6.:4.)*Dt,.001,1.);
            if(L.Away<.999) { FTransform Less=Body; Less.SetScale3D(FVector(Size*L.Away)); Less.SetLocation(Body.TransformPosition(FVector(Bones.P[B::HandR]*K.Tall)*(1.-L.Away))); Thing->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Less},TArray<FTransform>{Less},true,false,false); }
        }
    }
}

// ---------------------------------------------------------------- together
// Who of them would join in with him now: close by, in front of him, and with his hands free for it.
int AIslandPilot::TownFriend(EDuo& What) const
{
    if(Game.active!=Foot || Game.airborne || Game.Swimming() || Game.space.aboard || Game.company.hand>=0 || Game.company.Busy() || HeroDuo.What!=EDuo::None || WithTown.What!=EDuo::None || News.Party>0. || InMenu() || Lore.WordsTime>0.) return -1;
    const Pose& P=Game.Player(); if(FMath::Abs(P.speed)>3.4) return -1;
    int Best=-1; double Least=1.e9; const double Pet=Game.pet.strokable?FMath::Abs(Wrap(FMath::Atan2(Game.pet.y-P.y,Game.pet.x-P.x)-P.yaw)):9.;
    for(const FNearby& One:Nearby) {
        if(One.Who<0) continue; const FFolk& F=Folk[One.Who];
        if(F.Rolls!=Nobody || F.Mate>=0 || F.RunLeft>0. || F.Hop>0. || F.Shy>0. || TownSits(F) || FMath::Abs(F.Height-P.z)>.55) continue;
        const double X=F.Spot.X-P.x,Y=F.Spot.Y-P.y,Far=FMath::Sqrt(X*X+Y*Y),Side=FMath::Abs(Wrap(FMath::Atan2(Y,X)-P.yaw));
        if(Far>2.05 || Far<.2 || Side>1.25 || Side>Pet) continue;             // his dog sits nearer to where he looks: then it is the dog's turn
        if(Far+Side*.6<Least) { Least=Far+Side*.6; Best=One.Who; }
    }
    if(Best<0) return -1;
    using IslandTown::ERole; const auto& Man=IslandTown::People[Folk[Best].Person]; const FString Name(Man.Mesh); const int Turn=(WithTown.Times+int(Folk[Best].Luck*7.))%3;
    if(Man.Role==ERole::Photo) What=EDuo::Selfie;
    else if(Name.Contains(TEXT("_oma")) || Name.Contains(TEXT("_opa")) || Name.Contains(TEXT("_kerstman"))) What=EDuo::Hug;
    else if(Name.Contains(TEXT("_clown")) || Name.Contains(TEXT("_directeur"))) What=Turn==1?EDuo::Five:EDuo::Duet;
    else if(Man.Rig==2) What=Turn==1?EDuo::Duet:Turn==2?EDuo::Selfie:EDuo::Five;
    else What=Turn==2?EDuo::Selfie:EDuo::Five;
    return Best;
}
const TCHAR* AIslandPilot::TownWords() const
{
    if(Grounds) if(const TCHAR* Zebra=Grounds->MascotWords()) return Zebra;          // the mascot of the stadium goes first
    EDuo What=EDuo::None; if(TownFriend(What)<0) return nullptr;
    return What==EDuo::Hug?TEXT("Knuffel!"):What==EDuo::Duet?TEXT("Dansen!"):What==EDuo::Selfie?TEXT("Selfie!"):TEXT("High five!");
}
// Before the game takes his step: the key that asks for it, and what happens to his keys while it lasts.
void AIslandPilot::TownJoins(Control& Input)
{
    if(Grounds && Grounds->MascotJoins(Input)) return;
    auto& W=WithTown;
    if(W.What==EDuo::None) {
        if(!Input.use || Prompt()!=(TownWords()?TownWords():TEXT(""))) return;
        EDuo What=EDuo::None; const int Who=TownFriend(What); if(Who<0) return;
        const FFolk& F=Folk[Who]; const int Slot=F.Lives; if(!Nearby.IsValidIndex(Slot)) return;
        Input.use=false; W.What=What; W.Who=Who; W.T=0.; W.Off=-1.; W.Times++; W.Him=DuoHere();
        W.Them.x=F.Spot.X; W.Them.y=F.Spot.Y; W.Them.z=F.Height+F.Lift; W.Them.yaw=FMath::DegreesToRadians(F.Face); W.Them.tall=F.Size*KinOf(IslandTown::People[F.Person].Rig).Tall; W.Theirs=DuoAt(W.Them); W.Does=FTwo();
    }
    // For as long as their hands are on their way he stays where he is; after that he may go when he likes.
    const double Bound=W.What==EDuo::Five?.55:W.What==EDuo::Hug?1.1:W.What==EDuo::Selfie?2.5:.8;
    if(W.Off<0. && W.T>Bound && (FMath::Abs(Input.go)>.2 || FMath::Abs(Input.steer)>.2 || Input.jump || Input.use)) { W.Off=0.; Input.use=false; }
    if(W.Off<0.) { Input.go=Input.brake=Input.steer=0.; Input.jump=Input.use=false; }
}
void AIslandPilot::StepWithTown(double Dt)
{
    auto& W=WithTown; if(W.What==EDuo::None) return;
    const auto Ends=[&] { if(W.Off<0.) HeroDuo=FTwo(); W.What=EDuo::None; W.Who=-1; W.Does=FTwo(); };
    if(!Folk.IsValidIndex(W.Who) || Folk[W.Who].Lives==255 || Game.active!=Foot || Game.Swimming() || (Game.airborne && W.Off<0.)) { Ends(); return; }
    FFolk& F=Folk[W.Who]; const double Was=W.T; W.T+=Dt; if(W.Off>=0.) W.Off+=Dt;
    F.Calm=FMath::Max(F.Calm,.6); F.SayLeft=0.; F.Greeted=0.; F.RunLeft=0.;
    const double Lasts=duo::Long(W.What)>0.?duo::Long(W.What):W.What==EDuo::Duet?9.6:4.; if(W.Off<0. && W.T>=Lasts) W.Off=0.;
    if(W.Off>.35) {
        const bool Child=TownChild(F); F.Say=uint8(Child || F.Luck<.4?IslandTown::EDo::Cheer:IslandTown::EDo::Wave); F.SayLeft=Child?1.5:2.; F.bFaces=true; F.Calm=2.; if(Child) F.Hop=1.;
        W.Off=1.; Ends(); return;
    }
    duo::Spot Now=W.Them; Now.x=F.Spot.X; Now.y=F.Spot.Y; Now.z=F.Height+F.Lift; Now.yaw=FMath::DegreesToRadians(F.Face);
    FMateDoes Does; DuoStep(W.What,W.T,true,0,W.Him,W.Them,Now,Does,W.Theirs,W.Off); W.Does=Does.Duo;
    if(W.Off>=0.) return;
    // What is heard and seen of it.
    const FVector Mid=(HeroDuo.Own.GetLocation()+W.Theirs.GetLocation())*.005; auto& R=Effects.Random;
    const auto Hearts=[&](int Count,double Up) { for(int i=0;i<Count;i++) { auto& One=PetShow.Rising[PetShow.Next++%FPetShow::Most]; One.At=Mid+FVector(R.FRandRange(-.2f,.2f),R.FRandRange(-.2f,.2f),Up); One.Age=0.; One.Lean=R.FRandRange(-14.f,14.f); } };
    for(int n=0;n<64;n++) {
        const double At=duo::Moment(W.What,n); if(At<0. || At>W.T) break; if(At<=Was && !(n==0 && Was<=0.)) continue;
        switch(W.What) {
        case EDuo::Five:
            Sounds.Play(SoundOr("samen_highfive",ESound::applause_short),.8,0.,1.05); if(TownChild(F)) Sounds.Play(ESound::kids_yay,.3);
            for(int i=0;i<18;i++) { const double A=2.*PI*i/18., Out=R.FRandRange(1.f,2.4f); Effects.Emit(Mid+FVector(0.,0.,1.16*FMath::Sqrt(W.Them.tall)),FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,R.FRandRange(.2f,1.8f)),i%3?FLinearColor(1.f,.86f,.25f,.95f):FLinearColor(1.f,.45f,.62f,.95f),EIslandMask::Paper,.55,.022,.6,3.,R.FRandRange(-6.f,6.f)); }
            break;
        case EDuo::Hug: Hearts(4,1.35); Sounds.Play(ESound::magic_sparkle,.22,0.,1.2); break;
        case EDuo::Duet: if(n%2==0) Sounds.Play(ESound::pop,.2,0.,n%4?1.5:.8); if(n%8==4) Hearts(1,1.5); break;
        case EDuo::Selfie: if(n<3) Sounds.Play(ESound::radio_beep,.18,0.,1.4); else { Sounds.Play(ESound::camera_flash,.6); Hearts(2,1.45); } break;
        default: break;
        }
    }
    if(W.What==EDuo::Duet) {                                   // Vader Jacob again, softly
        static const int8 Tune2[]={0,2,4,0, 0,2,4,0, 4,5,7,-9, 4,5,7,-9}; const int Now2=int(W.T/duo::Beat), Old=Was<=0.?-1:int(Was/duo::Beat);
        if(Now2!=Old) if(const int Key=Tune2[Now2%int(UE_ARRAY_COUNT(Tune2))];Key>-9) Sounds.Play(ESound::piano_note,.5,-.1,FMath::Pow(2.,(Key+7)/12.));
    }
}

// ---------------------------------------------------------------- his friends from the story
// True when he is drawn like that; from further away he plays his movement from the texture.
bool AIslandPilot::LiveFriend(int Which,FPuppet& One,int Clip,double Frame,const FTransform& At,double Aside,double Up,double Away,bool bSpeaks,double Dt)
{
    if(FriendLife.Num()<=Which) FriendLife.SetNum(Which+1); if(FriendBones.Num()<=Which) FriendBones.SetNum(Which+1);
    auto& Life=FriendLife[Which]; auto* Piece=One.Body[0]; if(!Piece) return false;
    const auto Skins=[&](const auto& Do) { for(int i=0;i<Piece->GetNumMaterials();i++) { auto* Skin=::Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(i)); if(!Skin) Skin=Piece->CreateDynamicMaterialInstance(i); if(Skin) Do(Skin); } };
    if(Away>(Life?48.:42.)) {
        if(Life) { Life.Reset(); Skins([](UMaterialInstanceDynamic* Skin) { Skin->ClearParameterValues(); }); for(float& Row:One.Rows) if(&Row>=One.Rows+2) Row=0.f; One.Clip=One.Old=nullptr; }
        return false;
    }
    if(!FriendBones[Which]) FriendBones[Which]=BoneCard(); UTexture2D* Card=FriendBones[Which]; if(!Card) return false;
    if(!Life) { Life=MakeShared<FVolkShown>(); Life->Dice.Initialize(911+Which*77); Skins([&](UMaterialInstanceDynamic* Skin) { Skin->SetTextureParameterValue(TEXT("Bones"),Card); }); }
    auto& L=*Life; auto& A=L.Life; const FKin& K=KinOf(3+Which); static FBody Bones; if(!One.bSeen) A.bFresh=true;
    using IslandHero::ECast; const ECast Does=ECast(Clip); FVolkWants W; W.bKin=Does==ECast::Idle || Does==ECast::Walk; W.Stands=int(ECast::Idle); W.Walks=int(ECast::Walk); W.Runs=-1; W.Does=Clip; W.Row=Frame; W.Beat=.95;
    W.bOwn=Does!=ECast::Cheer; W.Look=-FMath::RadiansToDegrees(Aside); W.Nod=FMath::RadiansToDegrees(Up); W.Speaks=bSpeaks?1.:0.; W.Glad=Does==ECast::Wave || Does==ECast::Cheer?1.:Away<12.?.45:0.; W.Fade=.32;
    FTransform Body=At; Body.SetScale3D(FVector(K.Tall)); const double Own=At.GetLocation().Z*.01;
    alive::Enliven(K,A,W,Body,K.Tall,FMath::DegreesToRadians(At.Rotator().Yaw+90.),Dt,[&](double X,double Y,double) { double Z=Game.Floor(X,Y,Own+.35); Z+=RoadDeck.Rise(X,Y,Z); return FMath::Abs(Z-Own)>.34?Own:Z; },[&] { return double(L.Dice.FRand()); },[](FStance&,FBody&) {},Bones);
    ToKin(K,Card,Bones,L.Was,!One.bSeen);
    One.Rows[2]=0.f; One.Rows[3]=1.f; One.Rows[4]=0.f; One.Rows[5]=1.f; One.Rows[6]=0.f; One.Clip=One.Old=nullptr;
    return true;
}
