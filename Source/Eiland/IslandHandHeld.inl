// The button robot and the three suits: a part of AIslandPilot::HandTest (IslandHandTest.cpp), -HandDeel=held plays only this.
    // His three suits (IslandHeld.h): on by the wheel, by the arrow, at the cupboard in his house; then one button; and a ride with the suit under it.
    const auto Suits1=[&] {
        using K=EKeys; const FKey Touch=bank::Touch(); static double X=0.,Y=0.,High=0.; static int Seen=0; static bool bBusy=false;
        const auto Bare=[=,this] { WielShut(); Afoot(); Game.heldpak.Trek(Game,held::Pak::Geen); HeldKeus.Laatst=1; HeldKeus.bSnel=false; Seen=0; bBusy=false; High=0.; };
        const auto Suit=[this] { return int(Game.heldpak.pak); };
        for(int Way=0;Way<2;Way++) Then(Way?TEXT("held: Tab, pijltjes, kleren, Spinner"):TEXT("held: wiel, kleren, Spinner"),3.6,[=,this](double T,bool F) {
            if(F) Bare(); if(At(T,.3)) Tap(Way?K::Tab:Touch); const int i=wiel::Kleren;
            if(!Way) { if(At(T,.6)) { Push(K::Gamepad_LeftX,wiel::PlaceX(i)); Push(K::Gamepad_LeftY,-wiel::PlaceY(i)); } if(At(T,1.3)) { Push(K::Gamepad_LeftX,0.); Push(K::Gamepad_LeftY,0.); } }
            else if(T>.55 && T<1.35 && int(FMath::RoundToInt(T*30.))%4==0 && Wiel.Ring.open && Wiel.Ring.pick!=i) { const int P=Wiel.Ring.pick; const double Dx=wiel::PlaceX(i)-(P<0?0.:wiel::PlaceX(P)),Dy=wiel::PlaceY(i)-(P<0?0.:wiel::PlaceY(P)); Tap(FMath::Abs(Dx)>FMath::Abs(Dy)?Dx>0.?K::Right:K::Left:Dy>0.?K::Down:K::Up); }
            if(At(T,1.4)) Tap(Way?K::Enter:K::Gamepad_FaceButton_Bottom); if(At(T,2.1)) Seen=Wiel.bKast; if(At(T,2.2)) Tap(Way?K::Enter:K::Gamepad_FaceButton_Bottom);
        },[=,this] { return Seen==1 && Suit()==1 && !Wiel.Busy() && !InMenu(); });
        Then(TEXT("held: pijl naar rechts, uit en weer aan"),4.6,[=,this](double T,bool F) { if(F) { Bare(); HeldKeus.Laatst=2; HeldKeus.bSnel=true; Wiel.Last.Chose(wiel::Kleren); } if(At(T,.3) || At(T,1.6) || At(T,3.1)) Tap(K::Gamepad_DPad_Right); if(At(T,1.3)) Seen=Suit()==2; if(At(T,2.8)) Seen+=Suit()==0; },[=] { return Seen==2 && Suit()==2; });
        Then(TEXT("held: de kast in zijn huis, E, pijl, Enter"),3.8,[=,this](double T,bool F) { if(F) { Bare(); Pose& P=Game.fleet[Foot]; P.x=HomeX; P.y=HomeY+16.3; P.z=HomeZ+5.; UpdateWorld(0.); } if(At(T,.3)) Stand("pakken");
            // Who may take E before the cupboard does: the dog right before him, a story, a line he drew.
            if(At(T,.9) || At(T,1.5)) { const Pose& P=Game.fleet[Foot]; UE_LOG(LogTemp,Display,TEXT("HAND_E at the cupboard, %.1f h: spot %s, dog %d, story %d says %d, drawn line %d, menu %d, wheel %d, in the air %d, at %.2f %.2f %.2f"),Game.weather.hour,Game.nook>=0?ANSI_TO_TCHAR(Game.spots[size_t(Game.nook)].id):TEXT("none"),int(Game.pet.strokable),Game.regie.canOf,int(Game.regie.can.word),Game.pencil.Near(Game),int(InMenu()),int(Wiel.Busy()),int(Game.airborne),P.x-HomeX,P.y-HomeY,P.z-HomeZ); }
            if(At(T,.9)) Tap(K::E); if(At(T,1.7)) { Seen=Wiel.bKast; Tap(K::Right); } if(At(T,2.1)) Tap(K::Right); if(At(T,2.6)) Tap(K::Enter); },[=,this] { return Seen==1 && Suit()==3 && !InMenu(); });
        for(int Which=1;Which<4;Which++) for(int Way=0;Way<2;Way++) Then(FString::Printf(TEXT("held: pak %d, alleen %s vast"),Which,Way?TEXT("spatie"):TEXT("kruisje")),13.,[=,this](double T,bool F) {
            if(F) { Bare(); Pose& P=Game.fleet[Foot]; P.x=2275.; P.y=300.; P.z=Game.Floor(P.x,P.y,60.); P.yaw=ViewYaw=0.; Game.heldpak.Trek(Game,held::Pak(Which)); UpdateWorld(0.); X=P.x; Y=P.y; }
            if(At(T,2.)) Hold(Way?K::SpaceBar:K::Gamepad_FaceButton_Bottom,true); if(At(T,11.)) Hold(Way?K::SpaceBar:K::Gamepad_FaceButton_Bottom,false); High=FMath::Max(High,Game.Player().z); bBusy|=Game.heldpak.Busy(); if(At(T,11.)) Seen=int(std::hypot(Game.Player().x-X,Game.Player().y-Y));
        },[=] { UE_LOG(LogTemp,Display,TEXT("HAND_HELD suit %d: %d m on, up to %.0f m"),Which,Seen,High); return bBusy && Seen>50 && High>12. && Suit()==Which; });
        Then(TEXT("held: instappen en uitstappen, het pak blijft"),6.,[=,this](double T,bool F) {
            if(F) { Bare(); Game.heldpak.Trek(Game,held::Pak::Nachtuil); const Pose& C=Game.fleet[Rally]; Pose& P=Game.fleet[Foot]; P.x=C.x+2.2*FMath::Sin(C.yaw); P.y=C.y-2.2*FMath::Cos(C.yaw); P.z=C.z; UpdateWorld(0.); }
            if(At(T,1.)) Tap(K::E); if(At(T,3.)) Seen=Game.active==Rally && Suit()==2; if(At(T,3.4)) Tap(K::E); },[=,this] { return Seen==1 && Game.active==Foot && Suit()==2; });
        // The line in his save: what he wore and the colours of every suit come back; a save without the line is a child without a suit.
        Then(TEXT("held: bewaard en teruggelezen"),1.2,[=,this](double T,bool F) {
            if(F) { Bare(); HeldKeus.Kleur[0]=1; HeldKeus.Kleur[1]=2; HeldKeus.Kleur[2]=3; HeldKeus.Laatst=3; HeldKeus.bSnel=true; Game.heldpak.Trek(Game,held::Pak::Nachtuil); }
            if(At(T,.4)) { const FString Line=HeldTell(); Bare(); for(int i=0;i<3;i++) HeldKeus.Kleur[i]=0; const bool bNone=HeldTell().IsEmpty(); FString Key,Value; if(bNone && Line.TrimEnd().Split(TEXT("="),&Key,&Value) && Key==TEXT("held")) { HeldRead(Value); Seen=HeldTell()==Line; } }
        },[=,this] { const bool bGood=Seen==1 && Suit()==2 && HeldKeus.Kleur[0]==1 && HeldKeus.Kleur[1]==2 && HeldKeus.Kleur[2]==3 && HeldKeus.Laatst==3 && HeldKeus.bSnel; for(int i=0;i<3;i++) HeldKeus.Kleur[i]=0; return bGood; });
        Then(TEXT("held: weer gewoon"),1.,[=](double,bool F) { if(F) Bare(); },[=] { return Suit()==0; });
    };
    if(Part.IsEmpty() || Part==TEXT("held")) Suits1();
