// Part of IslandHandTest.cpp: the island of blocks through the real keys, the mouse and the controller. -HandDeel=blokken; -HandDeel=blokbeeld takes the pictures of the row and the wall.
{
    using K=EKeys; static int Stappen=0,Hand1=0,Vak1=0; static double Hoogte=0.; static FVector Eerst=FVector::ZeroVector;
    const auto Er=[this](const char* Oord,double Yaw,double Pitch,double Dx,double Dy) {
        const auto& O=blok::Waar(Oord); auto& W=Game.blokken.Echt(); W.muur=false; Pose P; P.x=blok::HoekX+O.x+Dx; P.y=blok::HoekY+O.y+Dy; P.z=blok::Stahoogte(W.g,O.x+Dx,O.y+Dy,O.z+.4); P.yaw=Yaw; Game.active=Foot; Game.fleet[Foot]=P; Game.airborne=Game.swim=false; Game.blokken.Off(); ViewYaw=Yaw; ViewPitch=Pitch; UpdateWorld(0.);
    };
    const auto Weg=[this] { int N=0; const auto& W=*Game.blokken.in; for(size_t I=size_t(FMath::Max(0,Stappen));I<W.stappen.size();I++) for(const auto& R:W.stappen[I]) N+=R.nieuw==0; return N; };
    const auto Bij=[this] { int N=0; const auto& W=*Game.blokken.in; for(size_t I=size_t(FMath::Max(0,Stappen));I<W.stappen.size();I++) for(const auto& R:W.stappen[I]) N+=R.nieuw!=0; return N; };
    const auto Tel1=[this] { Stappen=int(Game.blokken.in->stappen.size()); Hand1=Game.blokken.in->Hand(); Vak1=Game.blokken.in->vak; Eerst=FVector(Game.fleet[Foot].x,Game.fleet[Foot].y,Game.fleet[Foot].z); };
    const auto Stil=[Push,Hold] { for(const FKey& Each:{EKeys::Gamepad_RightTriggerAxis,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY}) Push(Each,0.); for(const FKey& Each:{EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::W,EKeys::Z}) Hold(Each,false); };
    if(Part==TEXT("blokken")) {
        Then(TEXT("blokken: hij staat er"),3.,[=,this](double,bool F) { if(F) { Clean(); Er("weide",0.,-.5,0.,0.); } },[this] { return Game.blokken.loopt && BlokShow->Op() && !InMenu(); });
        Then(TEXT("blokken: een tik links is een blok weg"),1.4,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::LeftMouseButton); },[=] { return Weg()==1; });
        Then(TEXT("blokken: Z zet het terug"),1.,[=,this](double T,bool F) { if(F) Hoogte=double(Game.blokken.in->stappen.size()); if(At(T,.3)) Tap(K::Z); },[this] { return Game.blokken.in->stappen.size()==size_t(Hoogte)-1; });
        Then(TEXT("blokken: een tik rechts is een blok erbij"),1.4,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::RightMouseButton); },[=] { return Bij()==1; });
        Then(TEXT("blokken: het wieltje kiest"),1.,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::MouseScrollDown); },[this] { return Game.blokken.in->vak==(Vak1+1)%blok::Vakken; });
        Then(TEXT("blokken: de 5 ook"),1.,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::Five); },[this] { return Game.blokken.in->vak==4; });
        Then(TEXT("blokken: C is de muur, pijl en enter kiezen"),2.4,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::C); if(At(T,1.) && !BlokShow->Open()) Hand1=-1; if(At(T,1.2)) Tap(K::Right); if(At(T,1.6)) Tap(K::Enter); },[this] { return Hand1>=0 && !BlokShow->Open() && Game.blokken.in->Hand()!=Hand1; });
        Then(TEXT("blokken: het middelste muisknopje en Esc"),2.4,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::MiddleMouseButton); if(At(T,1.) && !BlokShow->Open()) Hand1=-1; if(At(T,1.4)) Tap(K::Escape); },[this] { return Hand1>=0 && !BlokShow->Open() && !InMenu() && Game.blokken.in->Hand()==Hand1; });
        Then(TEXT("blokken: Esc is hier ook gewoon de pauze"),1.8,[=,this](double T,bool F) { if(F) Hand1=0; if(At(T,.3)) Tap(K::Escape); if(At(T,1.)) Hand1=int(bHelp); if(At(T,1.2)) Tap(K::Escape); },[this] { return Hand1==1 && !InMenu(); });
        Then(TEXT("blokken: spatie springt"),1.6,[=,this](double T,bool F) { if(F) { Tel1(); Hoogte=0.; } if(At(T,.3)) Tap(K::SpaceBar); Hoogte=FMath::Max(Hoogte,Game.fleet[Foot].z-Eerst.Z); },[] { return Hoogte>.9; });
        Then(TEXT("blokken: links ingedrukt en W is een gang"),9.,[=,this](double T,bool F) { if(F) { Er("mijn",0.,-.12,2.,-9.); Tel1(); } if(At(T,1.)) { Hold(K::LeftMouseButton,true); Hold(K::W,true); } if(At(T,8.6)) Stil(); },[=,this] { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD gang: %d blokken weg, %.1f m verder"),Weg(),FVector2D::Distance(FVector2D(Eerst),FVector2D(Game.fleet[Foot].x,Game.fleet[Foot].y))); return Weg()>8; });
        Then(TEXT("blokken: E maakt een kist open"),1.6,[=,this](double T,bool F) {
            if(F) { auto& W=Game.blokken.Echt(); W.open=0; const blok::Cel C=blok::Uit(blok::Kisten()[0]); double X=C.i+.5,Y=C.j+.5; for(int N=0;N<8;N++) { const double A=N*PI/4.,Qx=C.i+.5+1.4*FMath::Cos(A),Qy=C.j+.5+1.4*FMath::Sin(A); if(blok::Past(W.g,Qx,Qy,blok::Onder+C.k+.02)) { X=Qx; Y=Qy; break; } } Pose P; P.x=blok::HoekX+X; P.y=blok::HoekY+Y; P.z=blok::Onder+C.k; P.yaw=0.; Game.fleet[Foot]=P; Game.blokken.Off(); UpdateWorld(0.); }
            if(At(T,.6)) Tap(K::E); },[this] { return Game.blokken.in->open!=0; });
        // The same with the controller.
        Then(TEXT("blokken: R2 is weg"),1.6,[=,this](double T,bool F) { if(F) { Er("weide",0.,-.5,2.,2.); } if(At(T,.4)) Tel1(); if(At(T,.6)) Push(K::Gamepad_RightTriggerAxis,1.); if(At(T,.75)) Push(K::Gamepad_RightTriggerAxis,0.); },[=] { return Weg()==1; });
        Then(TEXT("blokken: L2 is erbij"),1.6,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.4)) Push(K::Gamepad_LeftTriggerAxis,1.); if(At(T,.55)) Push(K::Gamepad_LeftTriggerAxis,0.); },[=] { return Bij()==1; });
        Then(TEXT("blokken: vierkantje zet terug"),1.,[=,this](double T,bool F) { if(F) Hoogte=double(Game.blokken.in->stappen.size()); if(At(T,.3)) Tap(K::Gamepad_FaceButton_Left); },[this] { return Game.blokken.in->stappen.size()==size_t(Hoogte)-1; });
        Then(TEXT("blokken: R1 en L1 kiezen"),1.4,[=,this](double T,bool F) { if(F) { Tel1(); Hoogte=0.; } if(At(T,.3)) Tap(K::Gamepad_RightShoulder); if(At(T,.7)) Hoogte=Game.blokken.in->vak; if(At(T,.8)) Tap(K::Gamepad_LeftShoulder); },[this] { return int(Hoogte)==(Vak1+1)%blok::Vakken && Game.blokken.in->vak==Vak1; });
        Then(TEXT("blokken: rondje is de muur, stokje en kruisje kiezen"),2.6,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::Gamepad_FaceButton_Right); if(At(T,1.) && !BlokShow->Open()) Hand1=-1; if(At(T,1.2)) Push(K::Gamepad_LeftX,1.); if(At(T,1.3)) Push(K::Gamepad_LeftX,0.); if(At(T,1.8)) Tap(K::Gamepad_FaceButton_Bottom); },[this] { return Hand1>=0 && !BlokShow->Open() && !InMenu() && Game.blokken.in->Hand()!=Hand1; });
        Then(TEXT("blokken: rondje erin en eruit"),2.,[=,this](double T,bool F) { if(F) Tel1(); if(At(T,.3)) Tap(K::Gamepad_FaceButton_Right); if(At(T,1.) && !BlokShow->Open()) Hand1=-1; if(At(T,1.3)) Tap(K::Gamepad_FaceButton_Right); },[this] { return Hand1>=0 && !BlokShow->Open() && !InMenu() && Game.blokken.in->Hand()==Hand1; });
        Then(TEXT("blokken: van het eiland af is alles weer gewoon"),2.,[=,this](double T,bool F) { if(F) { Stil(); Clean(); } if(At(T,.6)) Tap(K::C); },[this] { return !BlokShow->Op() && !BlokShow->Open() && !Game.blokken.loopt; });
    }
    // The block car and the block robot with real keys, the mouse and the controller: -HandDeel=blokrit.
    if(Part==TEXT("blokrit")) {
        const auto Rijd=[=,this](const char* Id,double X,double Y,double Z,double Yaw) {
            Clean(); Game.model[Garage]=FindModel(Id); Game.present[Garage]=true; Pose& P=Game.fleet[Garage]; P=Pose(); P.x=X; P.y=Y; P.z=Z<-50.?Surface(X,Y):Z; P.yaw=Yaw; Game.SetActiveForTest(Garage); Game.airborne=false; ViewYaw=Yaw; ViewPitch=-.15; UpdateWorld(0.); Eerst=FVector(P.x,P.y,P.z); Stappen=Game.blokken.rit.gevouwen; Hoogte=0.; };
        const auto Los=[=] { Stil(); for(const FKey& Each:{K::SpaceBar,K::F,K::LeftControl,K::Gamepad_FaceButton_Bottom,K::Gamepad_FaceButton_Left,K::Gamepad_FaceButton_Right}) Hold(Each,false); };
        const auto Ver=[this] { const Pose& P=Game.Player(); return FVector2D::Distance(FVector2D(Eerst),FVector2D(P.x,P.y)); };
        const char* const Auto=blok::Rit::Wagen; const char* const Robot=blok::Rit::Robot;
        for(const bool bStok:{false,true}) {
            const FString H=bStok?TEXT("controller: "):TEXT("toetsen: "); const FKey Vouw=bStok?K::Gamepad_LeftShoulder:K::H,Leg=bStok?K::Gamepad_FaceButton_Bottom:K::SpaceBar,Vuist=bStok?K::Gamepad_FaceButton_Left:K::F,Dans=bStok?K::Gamepad_FaceButton_Right:K::LeftControl;
            const auto Gas=[=](bool bAan) { if(bStok) Push(K::Gamepad_RightTriggerAxis,bAan?1.:0.); else Hold(K::W,bAan); };
            Then(H+TEXT("vasthouden legt een weg over zee"),7.,[=,this](double T,bool F) { if(F) Rijd(Auto,20.,1100.,-99.,0.); if(At(T,.5)) { Gas(true); Hold(Leg,true); } if(T<6.5 && Game.Splashing()) Hoogte=1.; if(At(T,6.6)) Los(); },[=,this] { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD weg: %.0f m, %d blokken"),Ver(),Game.blokken.rit.weg.hoeveel); return Ver()>90. && Hoogte==0. && Game.blokken.rit.weg.hoeveel>200; });
            Then(H+TEXT("en omhoog als hij omhoog kijkt"),8.,[=,this](double T,bool F) { if(F) Rijd(Auto,-1290.,-610.,-99.,0.); if(At(T,.5)) { Gas(true); Hold(Leg,true); } if(bStok) { if(At(T,1.5)) Push(K::Gamepad_LeftY,-1.); if(At(T,6.)) Push(K::Gamepad_LeftY,0.); } else { if(At(T,1.5)) Push(K::MouseY,6.); if(At(T,3.)) Push(K::MouseY,0.); } if(At(T,7.5)) { Hoogte=Game.Player().z-Surface(Game.Player().x,Game.Player().y); Los(); } },[=,this] { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD omhoog: %.1f m"),Hoogte); return Hoogte>12.; });
            Then(H+TEXT("een druk en hij is een robot"),3.5,[=,this](double T,bool F) { if(F) Rijd(Auto,-540.,19.6,-99.,.26); if(At(T,.6)) Tap(Vouw); },[this] { return Game.blokken.rit.robot && !Game.blokken.rit.Bezig() && Game.blokken.rit.gevouwen==Stappen+1; });
            Then(H+TEXT("hij loopt en springt"),5.,[=,this](double T,bool F) { if(F) { Eerst=FVector(Game.Player().x,Game.Player().y,Game.Player().z); Hoogte=0.; } if(At(T,.3)) Gas(true); if(At(T,2.)) Hold(Leg,true); if(At(T,2.6)) Hold(Leg,false); if(Game.airborne) Hoogte=1.; if(At(T,3.6)) Los(); },[=] { return Ver()>14. && Hoogte==1.; });
            Then(H+TEXT("hij danst"),3.,[=](double T,bool F) { if(At(T,.6)) Hold(Dans,true); if(At(T,.8)) Hold(Dans,false); },[this] { return Game.blokken.rit.wilDans; });
            Then(H+TEXT("hij pakt een blok uit zijn buik en gooit het"),4.4,[=,this](double T,bool F) { if(F) Hoogte=0.; if(At(T,.4)) Tap(Vuist); if(At(T,2.) && Game.blokken.rit.pakt>=0) Hoogte=1.; if(At(T,2.2)) Tap(Vuist); },[this] { return Hoogte==1. && Game.blokken.rit.pakt<0; });
            Then(H+TEXT("en weer een auto"),3.5,[=,this](double T,bool F) { if(F) Stappen=Game.blokken.rit.gevouwen; if(At(T,.4)) Tap(Vouw); },[this] { return Game.blokken.rit.wagen && Game.blokken.rit.gevouwen==Stappen+1; });
            Then(H+TEXT("op het eiland graaft hij"),7.,[=,this](double T,bool F) {
                if(F) { auto& W=Game.blokken.Echt(); for(int J=0;J<12;J++) for(int I=6;I<24;I++) for(int Z=0;Z<8;Z++) W.g.Zet(120+I,20+J,50+Z,blok::Aarde); for(int J=0;J<12;J++) for(int I=0;I<24;I++) W.g.Zet(120+I,20+J,49,blok::Plank); Rijd(Robot,blok::HoekX+122.,blok::HoekY+26.,blok::Onder+50.,0.); }
                if(At(T,.8)) { Gas(true); Hold(Vuist,true); } if(At(T,6.6)) Los(); },[=,this] { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD graven: %.1f m"),Ver()); return Ver()>7.; });
        }
        Then(TEXT("en hij kan eruit"),2.5,[=,this](double T,bool F) { if(F) { Rijd(Robot,-540.,19.6,-99.,.26); } if(At(T,.6)) Tap(K::E); },[this] { return Game.active==Foot; });
    }
    // What lives there with real keys, the mouse and the controller: Bouwbot and his book, a sheep, somebody of the village, the mine cart: -HandDeel=blokleven.
    if(Part==TEXT("blokleven")) {
        const auto Naast=[this](blok::Dier D) {                                 // the first of that kind stands before his feet
            auto& W=Game.blokken.Echt(); for(auto& Q:W.volk.wie) if(Q.dier==D && Q.is) { const Pose& P=Game.fleet[Foot]; Q.x=P.x-blok::HoekX+1.3*FMath::Cos(P.yaw); Q.y=P.y-blok::HoekY+1.3*FMath::Sin(P.yaw); Q.z=blok::Stahoogte(W.g,Q.x,Q.y,P.z+1.); Q.gaat=false; Q.rust=9.; return; } };
        for(const bool bStok:{false,true}) {
            const FString H=bStok?TEXT("controller: "):TEXT("toetsen: "); const FKey Doe=bStok?K::Gamepad_FaceButton_Left:K::E,Kies=bStok?K::Gamepad_FaceButton_Bottom:K::Enter;
            const auto Boek=[=,this](double T) { if(!bStok) { if(At(T,.4)) Tap(K::B); return; } if(At(T,.4)) Tap(K::Gamepad_FaceButton_Right); for(int N=0;N<12;N++) if(At(T,.9+N*.12) && Game.blokken.in->muur && BlokShow->Cursor!=0) Tap(K::Gamepad_DPad_Up); if(At(T,2.6)) Tap(K::Gamepad_FaceButton_Bottom); };
            Then(H+TEXT("het boek van Bouwbot gaat open"),3.4,[=,this](double T,bool F) { if(F) { Clean(); Er("weide",0.,-.22,0.,0.); Hoogte=double(Game.blokken.in->bot.werk.size()); } Boek(T); },[this] { return Game.blokken.in->bot.boek; });
            Then(H+TEXT("hij kiest een plaatje"),2.,[=,this](double T,bool F) { if(F) BlokShow->Blad=0; if(At(T,.4)) Tap(bStok?K::Gamepad_DPad_Right:K::Right); if(At(T,1.)) Tap(Kies); },[this] { return !Game.blokken.in->bot.boek && Game.blokken.in->bot.kiest==1; });
            Then(H+TEXT("en zegt waar"),2.4,[=](double T,bool) { if(At(T,1.2)) Tap(Doe); },[this] { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD bot: %d werken, kan %d"),int(Game.blokken.in->bot.werk.size()),int(Game.blokken.in->bot.kan)); return Game.blokken.in->bot.werk.size()==size_t(Hoogte)+1; });
            Then(H+TEXT("Bouwbot bouwt het af"),44.,[](double,bool) {},[this] { const auto& Q=Game.blokken.in->bot.werk; if(Q.empty()) return false; UE_LOG(LogTemp,Display,TEXT("HAND_GOOD bot: %d van %d blokken"),int(Q.back().n),int(Q.back().ruil.size())); return Q.back().n>=Q.back().ruil.size(); });
            Then(H+TEXT("de bezem"),4.4,[=,this](double T,bool F) { Boek(T); if(At(T,3.2)) { BlokShow->Blad=blok::Bot::Weghalen; Tap(Kies); } },[this] { return Game.blokken.in->bot.kiest==blok::Bot::Weghalen; });
            Then(H+TEXT("en weg is het huis"),17.,[=](double T,bool) { if(At(T,1.)) Tap(Doe); },[this] { for(const auto& Q:Game.blokken.in->bot.werk) if(!Q.weg) return false; return true; });
            Then(H+TEXT("een schaap krijgt de kleur van zijn blok"),2.6,[=,this](double T,bool F) { if(F) { Clean(); Er("weide",0.,-.2,0.,0.); Game.blokken.in->rij[size_t(Game.blokken.in->vak)]=blok::WolRood; } if(At(T,.8)) Naast(blok::Dier::Schaap); if(At(T,1.4)) Tap(Doe); },[this] { for(const auto& Q:Game.blokken.in->volk.wie) if(Q.dier==blok::Dier::Schaap && Q.kleur==blok::WolRood) return true; return false; });
            Then(H+TEXT("iemand van het dorp wijst de weg"),2.6,[=,this](double T,bool F) { if(F) Er("weide",0.,-.2,0.,0.); if(At(T,.8)) Naast(blok::Dier::Mens); if(At(T,1.4)) Tap(Doe); },[this] { for(const auto& Q:Game.blokken.in->volk.wie) if(Q.dier==blok::Dier::Mens && Q.wijst>0.) return true; return false; });
            Then(H+TEXT("hij stapt in de mijnkar"),2.6,[=,this](double T,bool F) { if(F) { Clean(); auto& W=Game.blokken.Echt(); Pose P; P.x=blok::HoekX+103.5; P.y=blok::HoekY+61.5; P.z=blok::Stahoogte(W.g,103.5,61.5,12.); Game.active=Foot; Game.fleet[Foot]=P; Game.airborne=Game.swim=false; Game.blokken.Off(); ViewYaw=0.; ViewPitch=-.2; UpdateWorld(0.); } if(At(T,1.6)) Tap(Doe); },[this] { return Game.blokken.in->kar.zit; });
            Then(H+TEXT("hij geeft gas en remt"),7.,[=,this](double T,bool F) { if(F) Hoogte=0.; Hoogte=FMath::Max(Hoogte,FMath::Abs(Game.blokken.in->kar.v)); if(At(T,.3)) { if(bStok) Push(K::Gamepad_RightTriggerAxis,1.); else Hold(K::W,true); } if(At(T,6.6)) Stil(); },[this] { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD kar: %.1f m/s"),Hoogte); return Hoogte>7.; });
            Then(H+TEXT("en springt eruit"),1.6,[=](double T,bool) { if(At(T,.4)) Tap(bStok?K::Gamepad_FaceButton_Bottom:K::SpaceBar); },[this] { return !Game.blokken.in->kar.zit; });
        }
        Then(TEXT("en weer weg"),1.,[=,this](double,bool F) { if(F) { Stil(); Clean(); } },[this] { return !Game.blokken.loopt; });
    }
    if(Part==TEXT("blokbeeld")) for(const int Sort:{0,3}) for(const bool bWand:{false,true}) {
        const FString Naam=FString(bWand?TEXT("blok-wand"):TEXT("blok-rij"))+(Sort?TEXT("-ps5"):TEXT("-toetsen"));
        Then(TEXT("foto ")+Naam,4.,[=,this](double T,bool F) {
            if(Sort) bank::Pretend(Sort); if(F) { Clean(); Er("poort",.25,-.2,3.,0.); }
            if(At(T,2.) && bWand) Tap(Sort?K::Gamepad_FaceButton_Right:K::C); if(At(T,1.)) bPad=Sort>0; if(At(T,3.4)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("hand")/(Naam+TEXT(".png")),true,false);
        },[] { return true; });
    }
}
