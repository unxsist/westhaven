            // Father and child on Dino-eiland (-SamenDeel=12): the T-rex that roars once for both and gets a melon, each on a triceratops, one of them up on
            // the head of the long-neck and down her back while the other looks on, and together by the nest. Inside IslandSamenSpelen.inl.
            using Doet=Dinos::Do; const auto Loose2=[Hold] { for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::LeftShift}) Hold(Key,false); };
            const auto Stands1=[=,this](double X,double Y,double Yaw) { Put(X,Y,FMath::Max(0.,double(Terrain(X,Y))),Yaw); };
            // Next to a beast, at its left or right side, with his face to it.
            const auto Beside1=[=,this](int Which,double Side,double Out) { const auto& B=Game.dinos.all[size_t(Which)]; Stands1(B.x-Side*Out*FMath::Sin(B.yaw),B.y+Side*Out*FMath::Cos(B.yaw),B.yaw-Side*UE_DOUBLE_HALF_PI); };
            Then(TEXT("dino heen"),8.,[=,this](double,bool F) { if(F) Stands1(dino::X-14.+(Part-1)*4.,dino::Y-130.,1.5); });
            Then(TEXT("dino rex"),16.,[=,this](double T,bool F) {
                static int Roars=0; if(F) { Roars=0; const auto& R=Game.dinos.all[Dinos::Rex]; Stands1(R.x+25.+(Part-1)*3.,R.y+(Part==1?3.:-3.),UE_DOUBLE_PI); }
                static Doet Was=Doet::Stand; const Doet Is=Game.dinos.all[Dinos::Rex].what; Roars+=Is==Doet::Roar && Was!=Doet::Roar; Was=Is; const auto& R=Game.dinos.all[Dinos::Rex]; ViewYaw=FMath::Atan2(R.y-Game.Player().y,R.x-Game.Player().x);
                if(T>15.8) Did(TEXT("dino brult"),Roars==1);
            });
            Then(TEXT("dino meloen"),34.,[=,this](double T,bool F) {
                static double Eats=0.; if(F) { Eats=0.; bMark=false; Stands1(dino::Melons.X()+(Part==1?2.4:3.4),dino::Melons.Y()+(Part==1?1.8:-2.6),UE_DOUBLE_PI); }
                const auto& R=Game.dinos.all[Dinos::Rex]; ViewYaw=FMath::Atan2(R.y-Game.Player().y,R.x-Game.Player().x);
                if(Part==1 && !bMark && Every(T,.8) && Rust() && Game.dinos.Near(Game)==Dinos::Offer::Melon) Tap(EKeys::E);
                if(R.what==Doet::Catch) { if(!bMark) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/dino_vangt.png"),false,false); bMark=true; }
                if(R.what==Doet::Cheer) Eats+=Dt; if(bMark && Eats>5.) { Did(TEXT("dino meloen"),true); ActTime=1.e6; } else if(T>33.8) Did(TEXT("dino meloen"),false);
            });
            Then(TEXT("dino op"),7.,[=,this](double T,bool F) {
                if(F || (T<4. && Every(T,1.) && !Game.dinos.Busy())) Beside1(Dinos::Tric+Part-1,1.,1.9);
                if(!Game.dinos.Busy() && Every(T,.7) && Rust() && Game.dinos.Near(Game)==Dinos::Offer::Mount) Tap(EKeys::E);
                if(T>6.8) Did(TEXT("dino op"),Game.dinos.on==Dinos::Horns && Samen && Samen->Beesten.riders[size_t(Samen->Link.slot==0?1:0)].on==Dinos::Horns);
            });
            // The child rides in a wide circle, his father behind him.
            Then(TEXT("dino rit"),26.,[=,this](double T,bool) {
                if(!Samen || !Game.dinos.Busy()) return; const auto& Me=Game.dinos.all[size_t(Game.dinos.mount)]; const double A=T*.16; const auto& N=He().Real;
                const FVector2D To=Part==1?FVector2D(dino::X+dino::Horns.x+30.*FMath::Cos(A),dino::Y+dino::Horns.y+30.*FMath::Sin(A)):FVector2D(N.X,N.Y); const double Off=Wrap(FMath::Atan2(To.Y-Me.y,To.X-Me.x)-Me.yaw),Away=FVector2D::Distance(To,FVector2D(Me.x,Me.y));
                Hold(EKeys::W,Part==1 || Away>9.); Hold(EKeys::D,Off>.1); Hold(EKeys::A,Off<-.1); if(Every(T,6.+Part)) Tap(EKeys::H); if(Every(T,5.+Part)) Tap(EKeys::SpaceBar);
                if(T>25.8) { Loose2(); Did(TEXT("dino rit"),SamenDeeds.stickers[Gedaan::Animal].has); }
            });
            Then(TEXT("dino af"),2.,[=,this](double T,bool) { Loose2(); if(At(T,.4)) Tap(EKeys::E); });
            Then(TEXT("dino nek"),34.,[=,this](double T,bool F) {
                static bool bUp=false; const auto& L=Game.dinos.all[size_t(Dinos::Lang)]; if(F) { bUp=false; Stands1(L.x+(13.+(Part-1)*7.)*FMath::Cos(L.yaw+(Part-1)*.7),L.y+(13.+(Part-1)*7.)*FMath::Sin(L.yaw+(Part-1)*.7),L.yaw+UE_DOUBLE_PI); }
                const auto M=L.body.Mouth(); if(!Game.dinos.Busy()) ViewYaw=FMath::Atan2(L.y-Game.Player().y,L.x-Game.Player().x);
                if(Part==1 && !Game.dinos.Busy() && T<16.) { if(L.what==Doet::Bow && T>3.) Walks(M.x,M.y,2.6,false); if(Every(T,.8) && Rust() && Game.dinos.Near(Game)==Dinos::Offer::Climb) Tap(EKeys::E); } else if(Part==1) { Hold(EKeys::W,false); if(At(T,24.) && Game.dinos.Busy()) Tap(EKeys::E); }
                if(Samen) bUp|=Part==1?Game.dinos.on==Dinos::Neck:Samen->Beesten.riders[size_t(Samen->Link.slot==0?1:0)].on==Dinos::Neck && L.what==Doet::Top; if(T>33.8) { Loose2(); Did(TEXT("dino nek"),bUp); }
            });
            Then(TEXT("dino nest"),24.,[=,this](double T,bool F) {
                if(F) Stands1(dino::Nest.X()+(Part==1?1.7:-1.4),dino::Nest.Y()+(Part==1?0.:1.3),Part==1?UE_DOUBLE_PI:-.8); if(T>16.) Walks(dino::Nest.X()+24.+(Part-1)*3.,dino::Nest.Y()+(Part-1)*2.,1.,false);
                if(T>23.8) { Loose2(); Did(TEXT("dino nest"),Game.dinos.hatched!=0); }
            });
            for(const double When:{3.,6.,9.,13.}) Peek(TEXT("dino rex"),When,1);
            for(const double When:{4.,8.,12.,16.,20.}) Peek(TEXT("dino meloen"),When,1);
            for(const double When:{2.,6.,10.,14.,18.,23.}) Peek(TEXT("dino rit"),When,1);
            for(const double When:{4.,8.,13.,18.,22.,26.,28.,30.}) Peek(TEXT("dino nek"),When,1);
            for(const double When:{3.,6.,8.,10.,13.,19.}) Peek(TEXT("dino nest"),When,1);
