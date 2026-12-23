// The children on the rides of the fair: made of the same heads and clothes as he has, six kinds in many colours. They sit in
// whatever IslandPark says is taken, look where it goes, and throw their arms up when it goes down.
namespace fairshow { extern FTransform Set(const island::Perched& S); }

void AIslandPilot::DrawGuests(double Dt,double Far)
{
    using P=Park;
    auto& F=Fair;
    if(Cast2.bMissing) return;
    constexpr int Kinds=UE_ARRAY_COUNT(F.Kinds), Room=26;
    if(!F.bGuests) {
        F.bGuests=true;
        static const struct { EHead Head; EOutfit Suit; uint32 Skin,Hair,Top,Lower,Shoes; } Looks[Kinds]={
            {EHead::Short,EOutfit::Hoodie,0xf0c4a0,0x6b4226,0xf4f1e6,0x33507f,0xe5322d},{EHead::Ponytail,EOutfit::Tee,0xf3cdb0,0xd9a441,0xffc21a,0x3f8f98,0xe5322d},{EHead::Afro,EOutfit::Tee,0x7a4a2e,0x1c1410,0x2f7dff,0xf3ead6,0x24b35c},
            {EHead::Plaits,EOutfit::Hoodie,0xe8b48c,0x3a2417,0xb04ad6,0x4a5a7a,0xffffff},{EHead::Curly,EOutfit::Football,0xd9a074,0x2b1a12,0xff7a1a,0xffffff,0x1f63d8},{EHead::Bob,EOutfit::Tee,0xf6d2b8,0xa33a1c,0x24b35c,0xff8fb4,0xffffff}};
        static const FName Slots[]={TEXT("TintA"),TEXT("TintB"),TEXT("TintC"),TEXT("TintD")};
        for(int k=0;k<Kinds;k++) {
            const auto& L=Looks[k];
            const FPart* Parts[2]={&Heads[int(L.Head)],&Outfits[int(L.Suit)]};
            for(int b=0;b<2;b++) {
                auto* Body=F.Kinds[k].Body[b]=CastMesh(Parts[b]->Mesh,Room,26000.f);
                if(!Body) continue;
                Body->SetCastShadow(false); Body->SetAffectDynamicIndirectLighting(false);
                FLinearColor Tint[4]; for(int i=0;i<4;i++) Tint[i]=Parts[b]->Tint[i];
                if(b==0) { Tint[0]=Tone(L.Skin); Tint[1]=Tone(L.Hair); }
                else { Tint[0]=Tone(L.Top); Tint[1]=Tone(L.Lower); Tint[2]=Tone(L.Shoes); Tint[3]=Tone(L.Skin); }
                for(int m=0;m<Body->GetNumMaterials();m++) if(auto* Paint=Body->CreateDynamicMaterialInstance(m)) for(int i=0;i<4;i++) Paint->SetVectorParameterValue(Slots[i],Tint[i]);
            }
        }
    }
    struct FOne { FTransform At; float A,B,Mix,Luck; int Key; };
    TArray<FOne,TInlineAllocator<Room>> Now[Kinds];
    if(Far<330.) {
        const P& G=Game.fair;
        const FVector Eye=Camera->GetComponentLocation()*.01;
        const auto Sit=[&](P::Ride Ride,int Which,double Arms,bool bWheel,int Same=-1) {
            // Whoever makes room for a friend slides away, and whoever takes a free place comes in: nobody is there or gone at once.
            const bool bThere=G.Taken(Ride,Which%100) || (Ride==P::Draak && Which>=100); float& Grown=F.Grows.FindOrAdd(int(Ride)*200+(Same<0?Which:Same),bThere?1.f:0.f);
            Grown=float(Approach(Grown,bThere?1.:0.,Dt*(bThere?3.2:5.))); if(Grown<.02f) return;
            if((Ride==G.on && Which==G.seat) || G.Mated(Ride,Which)) return;               // he himself, and his friends: they are drawn as who they are
            const int Key=int(Ride)*200+(Same<0?Which:Same), Dice=int(Chance(Key,7,3)*997.);
            const Perched S=G.Place(Ride,Which);
            if(FVector::DistSquared(Eye,FVector(S.x,S.y,S.z))>230.*230.) return;
            auto& List=Now[Dice%Kinds];
            if(List.Num()>=Room) return;
            const double Size=(.93+.13*Chance(Key,3,9))*FMath::Sin(Grown*UE_DOUBLE_PI*.5)*(1.+.2*FMath::Sin(Grown*UE_DOUBLE_PI)), Up=Arms*(Dice%5==0?.0:.72+.28*Chance(Key,5,5));
            FTransform At=fairshow::Set(S);
            At.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*(SeatHeight*Size+30.*Up));
            const double Clock=Game.time*30.+Dice;
            List.Add({FTransform(FQuat(FRotator(0.,-90.,0.)),FVector::ZeroVector,FVector(Size))*At,RowOf(Clips[int(bWheel?EClip::Drive:EClip::Ride)],Clock),RowOf(Clips[int(EClip::Chute)],Clock),float(Up),float(Chance(Key,1,1)),Key});
        };
        for(int t=0;t<2;t++) for(int i=0;i<Dragon::Cars*2;i++) {
            // The front row stays free, for him and for his dog.
            if((i>1 && i!=7) || (i==(G.seat^1) && t==G.train && G.on==P::Draak && !Game.pet.thrills)) Sit(P::Draak,(t==G.train?0:100)+i,F.Arms[t],false,t*100+i);
        }
        for(int i=0;i<P::HorsesAll;i++) Sit(P::Horses,i,F.Arms[3]*(G.on==P::Horses),false);
        for(int i=0;i<P::SwingSeats;i++) Sit(P::Swings,i,F.Arms[3]*(G.on==P::Swings),false);
        for(int i=0;i<P::TowerSeats;i++) Sit(P::Tower,i,F.Arms[2],false);
        for(int i=0;i<P::ShipRows*2;i++) Sit(P::Ship,i,F.Arms[3]*(G.on==P::Ship),false);
        for(int i=0;i<P::BumperCount;i++) Sit(P::Bumpers,i,G.cars[size_t(i)].laugh>.5?.7:0.,true);
        for(int i=0;i<P::Cabins*2;i++) Sit(P::Wheel,i,F.Arms[3]*(G.on==P::Wheel),false);
        for(int i=0;i<Flume::Logs*Flume::Seats;i++) { const int Log=(G.train+i/4)%Flume::Logs; Sit(P::Logs,i,F.Wave[Log],false,Log*4+i%4); }
        // And four who dance on the stage.
        for(int i=0;i<4;i++) {
            const int Key=1900+i,Dice=int(Chance(Key,7,3)*997.);
            auto& List=Now[(i*2+1)%Kinds]; if(List.Num()>=Room) continue;
            static const double Spots[4][2]={{-2.5,1.5},{-.2,2.2},{1.0,1.2},{2.9,1.9}};
            const double Clock=Game.time*30.+(i%2)*9.;
            const FTransform At(FRotator(0.,90.+14.*FMath::Sin(Game.time*.5+i*1.7)-90.,0.),FVector(P::StageX+Spots[i][0]+.25*FMath::Sin(Game.time*.6+i*2.),P::StageY-Spots[i][1],P::Ground+.915)*100.,FVector(.95+.04*i));
            const float Row=RowOf(Clips[int(EClip::Dance)],Clock);
            List.Add({At,Row,Row,0.f,float(Chance(Dice,1,1)),Key});
        }
    }
    // And whoever comes to help pulling the rope on the meadow opposite, and the two in the sheep.
    for(int i=0;i<10;i++) { FTransform At; float A=0.f,B=0.f,Mix=0.f; if(!WeideGuest(i,At,A,B,Mix)) continue; auto& List=Now[(i*5+2)%Kinds]; if(List.Num()<Room) List.Add({At,A,B,Mix,float(i)*.12f,2000+i}); }
    // Children at the wheel of the karts and the other open cars he races against. Their cars are moved later in this picture (AnimateRace):
    // so where they will stand is reckoned here in the same way.
    if(Contest.Active()) for(int i=0;i<int(Contest.racers.size()) && i<Contest::Rivals;i++) {
        const Racer& C=Contest.racers[size_t(i)]; const FRig& Rig=Field.Rigs[i]; const Model& M=ModelAt(C.model); double Seat[4]={0.,0.,0.,0.}; bool bWheel=false, bStands=false;
        if(C.guest>=0 || M.kind!=Kind::Car || !Rig.Body || Field.Models[i]!=C.model || FVector::DistSquared2D(Camera->GetComponentLocation()*.01,FVector(C.p.x,C.p.y,0.))>140.*140. || !SeatIn(M,Seat,bWheel,bStands)) continue;
        static constexpr int Who[]={4,1,0,3,2,5,1}; auto& List=Now[Who[i%7]]; if(List.Num()>=Room) continue;
        FVector Stands=WorldPoint(C.p)+FVector(0.,0.,100.*(RoadDeck.Rise(C.p.x,C.p.y,C.p.z)-WheelOrigin(M))); FRotator Turned(FMath::RadiansToDegrees(C.p.pitch),FMath::RadiansToDegrees(C.p.yaw),FMath::RadiansToDegrees(C.p.bank)); KartTips(Karts::Friends+i,Stands,Turned);
        const Karts& K=Game.spel.Play().kart; const bool bWild=K.on && Karts::Friends+i<Karts::Riders && (K.Whirls(Karts::Friends+i) || K.Hangs(Karts::Friends+i)>.3); const double Clock=Game.time*30.+i*13.;
        List.Add({SeatAt(M.id,Seat,bStands,.96+.02*(i%4),Rig.Body->GetRelativeTransform()*FTransform(Turned,Stands)),RowOf(Clips[int(EClip::Drive)],Clock),RowOf(Clips[int(EClip::Chute)],Clock),bWild?.8f:0.f,float(i)*.14f,2100+i});
    }
    PenShow->Guests([&](const FTransform& Hips,double Up1,int Key,bool bStands) {       // the townspeople on and beside the lines of his magic pencil
        const int Dice=int(Chance(Key,7,3)*997.); auto& List=Now[Dice%Kinds]; if(List.Num()>=Room) return;
        const double Size=.93+.13*Chance(Key,3,9),Up=bStands?0.:Up1*(Dice%5==0?0.:.72+.28*Chance(Key,5,5)),Clock=Game.time*30.+Dice;
        FTransform At=Hips; if(!bStands) At.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*(SeatHeight*Size+30.*Up));
        const int Move=!bStands?int(EClip::Ride):Up1>.4?int(Dice%2?EClip::Cheer:EClip::Clap):Dice%3?int(EClip::Idle):int(EClip::Wave);
        List.Add({FTransform(FQuat(FRotator(0.,-90.,0.)),FVector::ZeroVector,FVector(Size))*At,RowOf(Clips[Move],Clock),RowOf(Clips[int(EClip::Chute)],Clock),float(Up),float(Chance(Key,1,1)),Key});
    });
    for(int k=0;k<Kinds;k++) {
        auto& Kind=F.Kinds[k];
        const int Count=Now[k].Num();
        const bool bSeen=Count>0;
        TArray<FTransform> Here,Before; TArray<float> Data;
        TMap<int,FTransform> Was=MoveTemp(Kind.Was); Kind.Was.Reset();
        TMap<int,FVector3f> Tints=MoveTemp(Kind.Rows); Kind.Rows.Reset();
        for(int i=0;i<Room && bSeen;i++) {
            if(i>=Count) { Here.Add(FTransform(FQuat::Identity,Now[k][0].At.GetLocation(),FVector(.0001))); Before.Add(Here.Last()); continue; }
            const FOne& O=Now[k][i];
            const FTransform* Old=Was.Find(O.Key);
            const FVector3f* Past=Tints.Find(O.Key);
            Here.Add(O.At); Before.Add(Old && FVector::DistSquared(Old->GetLocation(),O.At.GetLocation())<90000.?*Old:O.At);
            const auto Last=[](float A,float B) { return FMath::Abs(A-B)<4.f?B:A; };
            Data.Append({O.Luck,1.f,O.A,Past?Last(O.A,Past->X):O.A,O.B,Past?Last(O.B,Past->Y):O.B,O.Mix});
            Kind.Was.Add(O.Key,O.At); Kind.Rows.Add(O.Key,FVector3f(O.A,O.B,O.Mix));
        }
        for(auto* Body:Kind.Body) if(Body) {
            if(Body->IsVisible()!=bSeen) Body->SetVisibility(bSeen);
            if(!bSeen) continue;
            Body->BatchUpdateInstancesTransforms(0,Here,Before,true,false,false);
            Body->SetCustomData(0,Count-1,Data,true);
        }
    }
}

// Where he sits at the fair and what he does there. The arms go up by themselves in the first drop, and whenever he likes.
bool AIslandPilot::SeatAtFair(double Dt)
{
    const Park& G=Game.fair;
    if(!G.Busy()) return false;
    auto& C=Cast2;
    C.Time+=Dt;
    const double Arms=G.on==Park::Draak?Fair.Arms[G.train]:G.on==Park::Tower?Fair.Arms[2]:G.on==Park::Bumpers?0.:G.on==Park::Logs?Fair.Wave[G.train%Flume::Logs]:Fair.Arms[3];
    SpelLooks(Dt);
    SitHero(FairSeat(G.on,G.seat),G.on==Park::Bumpers,Arms,Dt);
    HeroLooks=nullptr;
    return true;
}

// He sits somewhere that is no ride of his own. At: under his hips, and which way he is turned. His bones come from Enliven, as they
// always do: his clothes know nothing of the table of movements, and with only a row of that he kept the pose in which he had stood.
void AIslandPilot::SitHero(const FTransform& At,bool bWheel,double Arms,double Dt,bool bSeen)
{
    auto& C=Cast2;
    FTransform Place(At);
    Place.AddToTranslation(-At.GetUnitAxis(EAxis::Z)*SeatHeight*HeroTall); Place=FTransform(FRotator(0.,-90.,0.))*Place; Place.SetScale3D(FVector(HeroTall));
    Place=HeroHops(Place,true,Dt);
    const EClip Sits=bWheel?EClip::Drive:EClip::Ride;
    Perform(C.Hero,&Clips[int(Sits)],C.Time*30.,Dt,.25);
    HeroArms=Arms;
    Enliven(C.Hero,int(Sits),C.Time*30.,-1.,Dt,C.Hero.bSeen?.3:0.,Place,true);
    HeroArms=0.;
    Stand(C.Hero,Place,bSeen);
    C.bAway=true;
}

// On what he drew himself: he sits in front, hands up over every top, in every looping and whenever he likes.
bool AIslandPilot::SeatOnLine(double Dt)
{
    FTransform At;
    if(!PenShow->Seat(At)) return false;
    Cast2.Time+=Dt;
    SitHero(At,false,PenShow->Arms<.004?0.:PenShow->Arms,Dt);
    return true;
}

// Up on a dinosaur: he sits, his arms go up when it runs, on top, and all the way down.
bool AIslandPilot::SeatAtDino(double Dt)
{
    FTransform At;
    if(!DinoSeat(At)) return false;
    auto& C=Cast2;
    C.Time+=Dt;
    const double Aim=Game.dinos.cheer>0.?1.:0.;
    DinoShow.Arms+=(Aim-DinoShow.Arms)*(1.-FMath::Exp(-6.*Dt));
    const double Arms=DinoShow.Arms<.004?0.:DinoShow.Arms;
    SitHero(At,false,Arms,Dt);
    return true;
}
