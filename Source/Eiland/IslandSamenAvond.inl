            // A whole evening of a father and his child, each in his own half, played by two robots (-SamenDeel=9): they meet, drive into town on the fire
            // engine and change places at the wheel, a chest comes down, they race with karts, throw snowballs, sail into the sunset, and at the end they
            // light the fireworks together. Part of PlaySession, inside IslandSamenSpelen.inl. -SamenPlaat=1: a picture on every whole second of the clock
            // that both halves share, so that the two can be laid beside each other (Tools/samen/plak.py).
            static double Plate1=0.; FParse::Value(FCommandLine::Get(),TEXT("SamenPlaat="),Plate1);
            static int Shown1=-1;
            if(Plate1>0. && Samen && Samen->Link.In()) if(const int Now1=int(Samen->Link.Clock(Samen->Clock)*.001/Plate1); Now1!=Shown1) {
                Shown1=Now1; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("avond_%06d.png"),Now1),false,false);
            }
            const auto Which1=[](TFunctionRef<bool(const Model&)> Fits) { for(int i=1;i<ModelCount();i++) if(Fits(ModelAt(i))) return i; return 21; };
            const int Engine1=Which1([](const Model& M) { return M.kind==Kind::Car && Helper::ToyOf(M)==Helper::Toy::Jet && M.garage; });
            const int Launch1=Which1([](const Model& M) { return M.kind==Kind::Boat && M.garage && M.length>6. && M.length<16.; });
            // At the wheel, along the way that the map would show him. True when he is there.
            const auto Steers1=[=,this](double X,double Y,double Most) {
                static Route Way; static size_t Next=0; static double GoalX=0.,GoalY=0.; const Pose& P=Game.Player(); const Kind How=Game.Ride().kind;
                const double Left=FMath::Sqrt(FMath::Square(X-P.x)+FMath::Square(Y-P.y));
                if(GoalX!=X || GoalY!=Y || (Next<Way.line.size() && FMath::Abs(Way.line[Next].x-P.x)+FMath::Abs(Way.line[Next].y-P.y)>90.)) { GoalX=X; GoalY=Y; Next=0; Way=Atlas->Find(P,X,Y,FMath::Max(0.,Terrain(X,Y)),How,&Game,8.); }
                while(Next+1<Way.line.size() && FMath::Sqrt(FMath::Square(Way.line[Next].x-P.x)+FMath::Square(Way.line[Next].y-P.y))<7.+P.speed*.55) ++Next;
                if(Next>=Way.line.size() || Left<14.) { for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::D}) Hold(Key,false); Hold(EKeys::S,P.speed>.5); return P.speed<1.; }
                const auto& To=Way.line[Next]; const double Off=Wrap(FMath::Atan2(To.y-P.y,To.x-P.x)-P.yaw);
                double Bend=0.; for(size_t i=Next;i+2<Way.line.size() && i<Next+9;i++) Bend=FMath::Max(Bend,FMath::Abs(Wrap(FMath::Atan2(Way.line[i+2].y-Way.line[i+1].y,Way.line[i+2].x-Way.line[i+1].x)-FMath::Atan2(Way.line[i+1].y-Way.line[i].y,Way.line[i+1].x-Way.line[i].x))));
                const double Fast=FMath::Clamp(Most*(1.-FMath::Max(Bend,FMath::Abs(Off))*.9),4.,Most);
                Hold(EKeys::W,P.speed<Fast); Hold(EKeys::S,P.speed>Fast+3.); Hold(EKeys::D,Off>.05); Hold(EKeys::A,Off<-.05); return false;
            };
            const auto Loose1=[Hold] { for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::LeftShift,EKeys::F,EKeys::Q}) Hold(Key,false); };
            const auto Aside1=[=,this](double X,double Y,double Yaw) { Put(X+(Part-1)*1.6*FMath::Sin(Yaw),Y-(Part-1)*1.6*FMath::Cos(Yaw),FMath::Max(0.,double(Terrain(X,Y))),Yaw); };
            // One of them goes and sits in the ride of the other: walks up to it and presses E.
            const auto Boards1=[=,this](double T) {
                const auto& N=He().Now; if(Game.company.Busy()) return true;
                const double Yaw=2.*FMath::Atan2(N.q.z,N.q.w); if(T>1.5 && Walks(N.x-2.3*FMath::Sin(Yaw),N.y+2.3*FMath::Cos(Yaw),1.,false) && Every(T,.6) && Rust()) Tap(EKeys::E); return false;
            };
            const auto& City1=Trip(4).start; const auto& Quay1=Trip(2).start;
            Sky(Climate::Sunny,15.6);
            Then(TEXT("hallo"),2.,[=,this](double,bool F) { if(F) Aside1(at::VX(-300.),at::VY(-30.),0.); }); Tel(TEXT("tel"));
            Then(TEXT("avond hallo"),7.,[=,this](double T,bool) { if(Part==1 && At(T,.6)) Game.twosome.Ask(Twosome::Does::Five,Samen->Link.slot==0?1:0,Game); if(T>6.8) Did(TEXT("hallo"),true); });
            // Onto the fire engine. The child drives, his father sprays; then they change places.
            Then(TEXT("wagen"),1.2,[=,this](double,bool F) { if(!F) return; Loose1(); if(Part==1) Aside1(at::VX(-300.),at::VY(-30.),0.); else Put(at::VX(-304.),at::VY(2.2),Ground,0.);      /* on the side of the engine: a low fence runs along the yard */ if(Part==1) { Game.Summon(Engine1); if(Game.active!=Foot) { Pose P=Game.Player(); P.x=at::VX(-300.); P.y=at::VY(-2.); P.yaw=0.; P.speed=0.; Game.fleet[Game.active]=P; UpdateWorld(0.); } } });
            Then(TEXT("avond instappen"),16.,[=,this](double T,bool F) { if(F) bMark=false; if(!Samen) return; if(Part==2) bMark=Boards1(T); else bMark|=He().Now.mode==samen::Mode::Guest; if(T>15.8) { Did(TEXT("instappen"),bMark); Loose1(); } });
            Then(TEXT("avond stad"),46.,[=,this](double T,bool) {
                if(!Samen) return; if(Part==1) { if(Game.active!=Foot) Steers1(City1.x,City1.y,19.); if(At(T,3.)) Tap(EKeys::H); }
                else { Hold(EKeys::F,T>6. && int(T)%9<6); Look(FMath::Sin(T*.7)*.5,0.); }
                if(T>45.8) Loose1();
            });
            Then(TEXT("avond stuur"),7.,[=,this](double T,bool F) { if(F) { Loose1(); bMark=false; } if(!Samen) return; if(Part==2) { Hold(EKeys::Q,T>.4 && T<1.6); bMark|=Game.active!=Foot; } else { Hold(EKeys::W,T<3.); if(T>1.8) Yes(T); bMark|=Game.company.Busy(); } if(T>6.8) { Did(TEXT("stuur"),bMark); Loose1(); } });
            Then(TEXT("avond papa rijdt"),26.,[=,this](double T,bool) { if(!Samen) return; if(Part==2) { if(Game.active!=Foot) Steers1(City1.x,City1.y,19.); } else { Hold(EKeys::F,int(T)%7<5); Look(FMath::Sin(T*.8)*.5,0.); if(Every(T,6.)) Tap(EKeys::H); } if(T>25.8) Loose1(); });
            // The chest comes down where they stand.
            Then(TEXT("stil"),2.,[=,this](double,bool F) { if(F) { Loose1(); if(Game.company.Busy()) Game.company.Out(Game); Aside1(at::VX(-300.),at::VY(-30.),0.); } }); Tel(TEXT("tel"));
            Then(TEXT("avond schat"),34.,[=,this](double T,bool F) {
                if(!Samen) return; auto& C=Game.schat; if(F) { bMark=false; if(Game.words.Leads()) C.asks=1; }      /* the ordinary one of the evening, a kilometre back, goes first: also when it is still in the air (then this one never came, twice on 28 Dec) */
                if(C.asks && Game.words.Leads() && (C.phase==Schat::Phase::Falls || C.phase==Schat::Phase::Stands)) C.since-=1000.;
                if(C.phase==Schat::Phase::Stands) { const double A=Samen->Kist.Yaw+(Part==1?.5:-.5); const bool bThere=Walks(C.x+1.9*FMath::Cos(A),C.y+1.9*FMath::Sin(A),.35); if(bThere) ViewYaw=A+PI; if(bThere && C.Age(Game)>(Part==1?7.:8.5) && Every(T,.8)) Tap(EKeys::E); }
                else if(C.phase==Schat::Phase::Gift) { bMark=true; const double A=T*.5+Part*PI; Walks(at::VX(-300.)+13.*FMath::Cos(A),at::VY(-42.)+9.*FMath::Sin(A),1.,false); } else Loose1();
                if(T>33.8) {
                    // Twice red on 28 Dec while the chest by itself (SamenDeel=8) was three times good: what stood in the way?
                    if(!bMark) { const Pose& Me=Game.Player(); UE_LOG(LogTemp,Display,TEXT("SAMEN_SCHAT phase %d id %d asks %d age %.1f mine %d locks %d away %.1f up %.1f ride %d busy %d two %d leads %d me %.1f %.1f chest %.1f %.1f"),
                        int(C.phase),C.id,C.asks,C.Age(Game),C.mine?1:0,int(C.locks),FMath::Sqrt(FMath::Square(C.x-Me.x)+FMath::Square(C.y-Me.y)),C.z-Me.z,Game.active,Game.company.Busy()?1:0,Game.twosome.Busy()?1:0,Game.words.Leads()?1:0,Me.x,Me.y,C.x,C.y); }
                    Loose1(); Did(TEXT("schat"),bMark); C.since-=200.; ActTime=1.e6; }
            });
            Sky(Climate::Sunny,17.2);
            Race1(1);
            // Snowballs, or water: each behind his own bales.
            Then(TEXT("stil"),2.,[=,this](double,bool F) { if(F) { Loose1(); Aside1(at::VX(-300.),at::VY(-30.),0.); } }); Tel(TEXT("tel"));
            Then(TEXT("avond gevecht"),100.,[=,this](double T,bool F) {
                if(!Samen) return; static double Over1=0.; if(F) { bMark=false; Over1=0.; if(Part==1) SamenFun(int(samen::Fun::Fight)); } if(!Game.romp.In() && !bMark) Yes(T);
                if(Game.romp.round.phase==samen::Phase::Plays) { bMark=true; const auto& N=He().Now; const Pose& Me=Game.Player(); ViewYaw=FMath::Atan2(N.y-Me.y,N.x-Me.x); Hold(EKeys::A,int(T*.7)%4==1); Hold(EKeys::D,int(T*.7)%4==3); if(Every(T,.9)) Tap(EKeys::E); }
                else for(const FKey& Key:{EKeys::A,EKeys::D}) Hold(Key,false);
                if(bMark && (!Game.romp.round.id || Game.romp.round.phase==samen::Phase::Over)) Over1+=Dt;
                if(Over1>6. || T>99.8) { Loose1(); Did(TEXT("gevecht"),bMark); ActTime=1.e6; }
            });
            // Out to sea while the sun goes down.
            Sky(Climate::Sunny,18.6);
            Tel(TEXT("tel")); Then(TEXT("boot"),1.6,[=,this](double,bool F) { if(!F) return; Loose1(); Aside1(Quay1.x,Quay1.y,Quay1.yaw); if(Part==1) Game.Summon(Launch1); });
            Then(TEXT("avond aan boord"),9.,[=,this](double T,bool F) {
                if(!Samen) return; if(F) bMark=false; if(Part==1) { bMark|=He().Now.mode==samen::Mode::Guest; }
                else { if(!Game.company.Busy() && T>2.) { const auto& N=He().Now; if(N.mode==samen::Mode::Ride && Every(T,1.2)) { Pose P=Game.fleet[Foot]; P.x=N.x; P.y=N.y+1.; P.z=N.z+1.; Game.fleet[Foot]=P; UpdateWorld(0.); Tap(EKeys::E); } } bMark=Game.company.Busy(); }
                if(T>8.8) Did(TEXT("aan boord"),bMark);
            });
            Then(TEXT("avond zee"),30.,[=,this](double T,bool) { if(!Samen) return; if(Part==1) { Hold(EKeys::W,Game.active!=Foot && T<27.); Hold(EKeys::A,int(T)%11==5); Hold(EKeys::D,int(T)%11==9); if(At(T,12.)) Tap(EKeys::H); } else Look(FMath::Sin(T*.35)*.6,0.); if(T>29.8) Loose1(); });
            // And when it is dark the fireworks, each with his own hand on it: three times together, and then the big one for two.
            Sky(Climate::Sunny,21.);
            Then(TEXT("strand"),2.,[=,this](double,bool F) { if(!F) return; Loose1(); if(Game.company.Busy()) Game.company.Out(Game); const FVector& R1=Kerst.Rack; Aside1(R1.X-3.2,R1.Y,0.); }); Tel(TEXT("tel"));
            Then(TEXT("avond vuurwerk"),78.,[=,this](double T,bool) {
                if(!Samen) return; for(const double When:{2.,14.,26.}) if(At(T,When+(Part-1)*.7)) LightRack(Kerst.Rack);
                if(Part==1 && At(T,40.)) Game.twosome.Ask(Twosome::Does::Hug,Samen->Link.slot==0?1:0,Game); if(Part==1 && At(T,64.)) Game.twosome.Ask(Twosome::Does::Selfie,Samen->Link.slot==0?1:0,Game);
                if(T>77.8) Did(TEXT("vuurwerk"),Vuur.Turn>0);
            });
            for(const double When:{4.,16.,30.,42.,55.,68.}) Peek(TEXT("avond vuurwerk"),When,1);
            Peek(TEXT("avond instappen"),12.,1); Peek(TEXT("avond stad"),12.,1); Peek(TEXT("avond stad"),30.,1); Peek(TEXT("avond stuur"),5.,1); Peek(TEXT("avond papa rijdt"),14.,1); Peek(TEXT("avond zee"),10.,1); Peek(TEXT("avond zee"),24.,1);
