            // The second half of their book, played for real (-SamenDeel=13: the mountain, the mine and the fire; 14: harbour, rig, house and sea). The child presses
            // on the picture in the book, his father on the button he gets, both do it, and the sticker has to come in both games. Inside IslandSamenSpelen.inl.
            using G1=Gedaan; const auto Loose3=[Hold] { for(const FKey& Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::LeftShift}) Hold(Key,false); };
            const auto Leaf=[&](const TCHAR* Name,int Deed,double Most,TFunction<void(double)> Plays) {
                Tel(TEXT("tel"));
                Then(Name,Most,[=,this](double T,bool F) {
                    if(!Samen) return;
                    static double Has=0.; if(F) { Has=0.; SamenDeeds.stickers[Deed]=Gedaan::Sticker(); if(Part==1) SamenPlak(Deed); }
                    Yes(T); if(T>2.5) Plays(T);
                    if(SamenDeeds.stickers[Deed].has) { if(Has<=0.) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("%s_gedaan.png"),Name),false,false); Has+=Dt; }
                    // Whoever has it stays a while for the other one, who counts for himself.
                    if(Has>7.) { Loose3(); Did(Name,true); ActTime=1.e6; } else if(T>Most-.1) { Loose3(); UE_LOG(LogTemp,Display,TEXT("SAMEN_WHERE %s: he %.1f %.1f %.1f, friend %.1f %.1f %.1f"),Name,Game.Player().x,Game.Player().y,Game.Player().z,He().Real.X,He().Real.Y,He().Real.Z); Did(Name,false); }
                });
                for(const double When:{4.,9.,15.,22.,30.,40.}) if(When<Most) Peek(Name,When,1);
            };
            const auto Off1=[&] { Then(TEXT("uit"),3.,[=,this](double T,bool) { Loose3(); if(At(T,.5) && (Game.dorp.Busy() || Game.werf.Busy() || Game.slaap.On())) Tap(EKeys::E); if(T>2.8 && (Game.dorp.Busy() || Game.werf.Busy() || Game.slaap.On() || Game.active!=Foot)) Put(-300.+(Part-1)*2.2,-30.,Ground,0.); }); };
            const auto Asks=[=,this](Dorp::Offer What1,double T) { if(!Game.dorp.Busy() && Game.dorp.Near(Game)==What1 && Every(T,.6) && Rust()) Tap(EKeys::E); };
            if(Deel==13) {
                Leaf(TEXT("kabelbaan"),G1::Cable,120.,[=,this](double T) {
                    if(Game.dorp.Busy()) { Loose3(); if(Every(T,6.+Part)) Tap(EKeys::H); return; }
                    int Best=0; double Near1=1.e9; for(int k=0;k<2;k++) { const auto C=Game.dorp.InCabin(k,0.,0.,0.).at; if(const double Far=FVector::Dist(FVector(C.x,C.y,C.z),FVector(Game.Player().x,Game.Player().y,Game.Player().z)); Far<Near1) { Near1=Far; Best=k; } }
                    const auto C=Game.dorp.InCabin(Best,0.,0.,0.).at; if(Near1<14.) Walks(C.x,C.y,3.4,false); else Hold(EKeys::W,false); Asks(Dorp::Offer::Cabin,T);
                }); Off1();
                Leaf(TEXT("slee"),G1::Sledge,70.,[=,this](double T) {
                    const auto Top=dorp::Slee().At(1.5); if(!Game.dorp.Busy()) Walks(Top.x,Top.y,3.2,false); else { Hold(EKeys::W,Part==1 && T>9.); }
                    // His father is there first; then the child sits down, and he behind him.
                    if(Part==1) { if(T>8.) Asks(Dorp::Offer::Sledge,T); } else if(!Game.dorp.Busy() && Game.dorp.Near(Game)==Dorp::Offer::Behind && Every(T,.25) && Rust()) Tap(EKeys::E);
                }); Off1();
                Leaf(TEXT("mijntrein"),G1::Mine,100.,[=,this](double T) {
                    const auto C=Game.dorp.InCart(Part==1?0:1,0.,0.,0.).at; if(!Game.dorp.Busy() && !Game.dorp.trein.out) Walks(C.x,C.y,2.2,false); else Hold(EKeys::W,false); Asks(Dorp::Offer::Train,T); if(Game.dorp.on==Dorp::Train && Every(T,2.)) Tap(EKeys::SpaceBar);
                }); Off1();
                Leaf(TEXT("kampvuur"),G1::Fire,40.,[=,this](double T) { for(const Spot3& Each:Game.spots) if(!std::strcmp(Each.id,"kampvuur") && T<12.) Walks(Each.x+(Part==1?-1.5:1.5),Each.y+.4,.7,false); if(T>=12.) Hold(EKeys::W,false); }); Off1();
                Leaf(TEXT("vulkaan"),G1::Volcano,50.,[=](double) {}); Off1();
            } else {
                Leaf(TEXT("zeil"),G1::Sail,45.,[=,this](double T) {
                    const auto B=Jachten::Lies(4); Walks(B.x+(Part==1?-.9:.9),Jachten::JettyY(1)+B.side*1.2,.7,false); int Which=-1; const auto What1=Game.werf.jachten.Near(Game,&Which);
                    if(Which==4 && Every(T,1.1) && Rust() && (Part==1?What1==Jachten::Offer::Hoist && T>9.:Game.werf.jachten.sails[4].up && !Game.werf.jachten.sails[4].two)) Tap(EKeys::E);
                }); Off1();
                Leaf(TEXT("badeend"),G1::Duck,80.,[=,this](double T) { if(Game.werf.Busy()) { Loose3(); return; } Walks(Jachten::StepX,Jachten::StepY+(Part==1?-.5:.7),.6,false); if(T>9. && Game.werf.jachten.Near(Game)==Jachten::Offer::In && Every(T,.6) && Rust()) Tap(EKeys::E); }); Then(TEXT("eend rijdt"),30.,[](double,bool) {}); Peek(TEXT("eend rijdt"),9.,1); Peek(TEXT("eend rijdt"),18.,1); Off1();
                Leaf(TEXT("reddingsboot"),G1::Lifeboat,60.,[=,this](double T) { if(Game.werf.Busy()) { Loose3(); return; } Walks(RigX+Redding::HatchX-.6,RigY+Redding::LieY+(Part==1?-.6:.6),.6,false); if(T>9. && Game.werf.redding.Near(Game)==Redding::Offer::In && Every(T,.6) && Rust()) Tap(EKeys::E); }); Then(TEXT("boot valt"),26.,[](double,bool) {}); for(const double When:{4.,9.,14.,20.}) Peek(TEXT("boot valt"),When,1); Off1();
                Leaf(TEXT("logeren"),G1::Sleep,40.,[=,this](double T) { const auto& B=Slaap::Bed(Part-1); if(!Game.slaap.On() && T<14. && Every(T,3.)) Put(B.x,B.y+(Part==1?-1.3:1.3),B.z-.6,Part==1?1.57:-1.57); if(!Game.slaap.On() && T>4. && Game.nook>=0 && !std::strcmp(Game.spots[size_t(Game.nook)].id,"bed") && Every(T,.7) && Rust()) Tap(EKeys::E); }); Off1();
                Leaf(TEXT("zwemmen"),G1::Swim,60.,[=,this](double T) {
                    // From the beach into the sea, whichever way that is.
                    static double Way=9.; if(T<3.5) Way=9.; const Pose& P=Game.Player(); if(Way>8.) { Way=0.; double Best=1.e9; for(int k=0;k<24;k++) for(double Far=10.;Far<Best && Far<220.;Far+=6.) if(Terrain(P.x+Far*FMath::Cos(k*.2618),P.y+Far*FMath::Sin(k*.2618))<-2.4) { Best=Far; Way=k*.2618; } }
                    if(Part==1) { ViewYaw=Way; Hold(EKeys::W,!Game.Swimming()); Hold(EKeys::LeftShift,!Game.Swimming()); } else Walks(He().Real.X,He().Real.Y,4.,true);
                }); Off1();
                Leaf(TEXT("parachute"),G1::Chute,60.,[=,this](double T) { if(At(T,8.)) Put(at::VX(-300.)+(Part-1)*9.,at::VY(-30.),620.,0.); if(T>10. && Every(T,1.5) && Game.skydive && !Game.chute && Rust()) Tap(EKeys::SpaceBar); }); Off1();
            }
