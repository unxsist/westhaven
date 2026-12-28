            // Riding along, both out of their own eyes (-SamenDeel=15): they meet, the one gets in and the other gets in beside him, both press Q, and they drive
            // through town: he who rides along looks at who drives, looks behind him, throws out of the window and sounds the horn; then they change places at the
            // wheel. Part of PlaySession, inside IslandSamenSpelen.inl. -SamenPlaat=2: a picture of both halves every two seconds of the clock they share
            // (Tools/samen/plak.py lays them beside each other).
            static double Plate2=0.; FParse::Value(FCommandLine::Get(),TEXT("SamenPlaat="),Plate2);
            static int Shown2=-1; static double Longest2=0.;
            if(Plate2>0. && Samen && Samen->Link.In()) if(const int Now2=int(Samen->Link.Clock(Samen->Clock)*.001/Plate2); Now2!=Shown2) {
                Shown2=Now2; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("avond_%06d.png"),Now2),false,false);
            }
            const auto Which2=[](const char* Id) { for(int i=1;i<ModelCount();i++) if(!FCStringAnsi::Strcmp(ModelAt(i).id,Id)) return i; return 6; };
            const auto Steers2=[=,this](double X,double Y,double Most) {
                static Route Way; static size_t Next=0; static double GoalX=0.,GoalY=0.; const Pose& P=Game.Player();
                const double Left=FMath::Sqrt(FMath::Square(X-P.x)+FMath::Square(Y-P.y));
                if(GoalX!=X || GoalY!=Y || (Next<Way.line.size() && FMath::Abs(Way.line[Next].x-P.x)+FMath::Abs(Way.line[Next].y-P.y)>90.)) { GoalX=X; GoalY=Y; Next=0; Way=Atlas->Find(P,X,Y,FMath::Max(0.,Terrain(X,Y)),Game.Ride().kind,&Game,8.); }
                while(Next+1<Way.line.size() && FMath::Sqrt(FMath::Square(Way.line[Next].x-P.x)+FMath::Square(Way.line[Next].y-P.y))<7.+P.speed*.55) ++Next;
                if(Next>=Way.line.size() || Left<14.) { for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::D}) Hold(Key,false); Hold(EKeys::S,P.speed>.5); return; }
                const auto& To=Way.line[Next]; const double Off=Wrap(FMath::Atan2(To.y-P.y,To.x-P.x)-P.yaw),Fast=FMath::Clamp(Most*(1.-FMath::Abs(Off)*.9),4.,Most);
                Hold(EKeys::W,P.speed<Fast); Hold(EKeys::S,P.speed>Fast+3.); Hold(EKeys::D,Off>.05); Hold(EKeys::A,Off<-.05);
            };
            const auto Loose2=[Hold] { for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::LeftShift,EKeys::F,EKeys::Q}) Hold(Key,false); };
            const auto& City2=Trip(4).start;
            static const char* Rides2[]={"Mini","Suv","SeaRay"}; static const TCHAR* Names2[]={TEXT("mee mini"),TEXT("mee jeep"),TEXT("mee boot")};
            for(int Nth=0;Nth<3;Nth++) {
                const char* Id2=Rides2[Nth]; const bool bBoat=Nth==2; const TCHAR* Name=Names2[Nth]; const auto& Quay2=Trip(2).start;
                const double X0=bBoat?Quay2.x:at::VX(-300.),Y0=bBoat?Quay2.y:at::VY(-30.);
                Then(TEXT("mee klaar"),2.,[=,this](double,bool F) { if(!F) return; Loose2(); if(Game.company.Busy()) Game.company.Out(Game); Put(X0+(Part-1)*1.4,Y0-(Part-1)*1.4,FMath::Max(0.,double(Terrain(X0,Y0))),bBoat?Quay2.yaw:0.); }); Tel(TEXT("tel"));
                Then(TEXT("mee wagen"),1.6,[=,this](double,bool F) { if(!F || Part!=1) return; Game.Summon(Which2(Id2)); if(Game.active!=Foot && !bBoat) { Pose P=Game.Player(); P.x=at::VX(-300.); P.y=at::VY(-2.); P.yaw=0.; P.speed=0.; Game.fleet[Game.active]=P; UpdateWorld(0.); } });
                Then(TEXT("mee instappen"),14.,[=,this](double T,bool F) {
                    if(F) bMark=false; if(!Samen) return;
                    if(Part==1) bMark|=He().Now.mode==samen::Mode::Guest;
                    else if(!Game.company.Busy()) {
                        const auto& N=He().Now; const double Yaw=2.*FMath::Atan2(N.q.z,N.q.w);
                        if(bBoat) { if(T>2. && N.mode==samen::Mode::Ride && Every(T,1.2)) { Pose P=Game.fleet[Foot]; P.x=N.x; P.y=N.y+1.; P.z=N.z+1.; Game.fleet[Foot]=P; UpdateWorld(0.); Tap(EKeys::E); } }
                        else if(T>1.5 && Walks(N.x-2.3*FMath::Sin(Yaw),N.y+2.3*FMath::Cos(Yaw),1.,false) && Every(T,.6) && Rust()) Tap(EKeys::E);
                    } else { bMark=true; Hold(EKeys::W,false); }
                    if(T>13.8) { Did(TEXT("instappen"),bMark); Loose2(); }
                });
                Then(TEXT("mee binnen"),4.,[=,this](double T,bool F) { if(F) Loose2(); if(OwnSeat.in<.5 && !OwnSeat.Wants(Game) && At(T,.4+(Part-1)*.5)) Tap(EKeys::Q); if(T>3.8) Did(TEXT("binnen"),OwnSeat.in>=1. && (Part==1 || OwnSeat.rides)); });
                Then(Name,40.,[=,this](double T,bool F) {
                    if(F) Longest2=0.; if(!Samen) return; Longest2+=OwnSeat.in>=1.?Dt:0.;
                    if(Part==1) {
                        if(Game.active!=Foot) { if(bBoat) { Hold(EKeys::W,T<36.); Hold(EKeys::A,int(T)%11==5); Hold(EKeys::D,int(T)%11==9); } else Steers2(City2.x,City2.y,17.); }
                        if(At(T,3.)) Tap(EKeys::H); Look(T>14. && T<15.?.9:0.,0.);                    // a look at who sits beside him
                    } else {
                        Look(T>6. && T<7.4?-1.:T>10. && T<11.4?1.:T>26. && T<28.?1.3:T>32. && T<34.?-1.3:0.,0.);    // at him, ahead again, out of the window, behind him
                        Hold(EKeys::F,T>14. && T<24. && int(T)%3<2); if(At(T,12.) || At(T,30.)) Tap(EKeys::H); if(At(T,24.8)) Tap(EKeys::SpaceBar);
                    }
                    if(T>39.8) { Did(Name,Longest2>30.); UE_LOG(LogTemp,Display,TEXT("SAMEN_BINNEN %s %.1f s out of his own eyes"),Name,Longest2); Loose2(); }
                });
                for(const double When:{2.,7.2,9.,12.,16.,20.,25.2,27.6,31.,33.6}) Peek(Name,When,1);
                if(bBoat) continue;
                // They change places: he who rides along asks for the wheel with Q held, the other one says yes with U.
                Then(TEXT("mee ruilen"),7.,[=,this](double T,bool F) { if(F) { Loose2(); bMark=false; } if(!Samen) return; if(Part==2) { Hold(EKeys::Q,T>.4 && T<1.6); bMark|=Game.active!=Foot; } else { Hold(EKeys::S,T<1.); if(T>1.8) Yes(T); bMark|=Game.company.Busy(); } if(T>6.8) { Did(TEXT("ruilen"),bMark); Loose2(); } });
                for(const double When:{1.2,3.,5.,6.6}) Peek(TEXT("mee ruilen"),When,1);
                Then(TEXT("mee geruild"),12.,[=,this](double T,bool F) { if(!Samen) return; if(F && OwnSeat.in<.5 && !OwnSeat.Wants(Game)) Tap(EKeys::Q); if(Part==2 && Game.active!=Foot) Steers2(City2.x,City2.y,14.); if(T>11.8) { Did(TEXT("geruild"),OwnSeat.in>=1.); Loose2(); } });
                for(const double When:{3.,8.,11.}) Peek(TEXT("mee geruild"),When,1);
            }
