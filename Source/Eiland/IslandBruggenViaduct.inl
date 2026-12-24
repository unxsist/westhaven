// The mountain viaducts. Part of IslandBruggenPlan.inl. The measures are those of Tools/bruggen/viaduct.py.
struct Steen { const char *dek,*boog,*pijl,*hoofd; double maat,dik; };       // maat: a bay, dik: half a pier
constexpr Steen Den{"DekDen","BoogDen","PijlDen","HoofdDen",12.,1.3},Sneeuw{"DekSneeuw","BoogSneeuw","PijlSneeuw","HoofdSneeuw",20.,1.7},IJzig{"DekIjs","BoogIjs","PijlIjs","HoofdSneeuw",20.,1.7},
    Berg{"DekSneeuw","BoogBerg","PijlBerg","HoofdSneeuw",12.,1.3},FjordV{"DekFjordV","BoogSmal","PijlSmal","HoofdSmal",12.,1.3},Reus{"DekReus","BoogSmal","PijlSmal","HoofdSmal",12.,1.3};
// Arches from head to head. `zonder`: here no arches, somebody else carries the road. `open`: openings in the railing (s, side).
void Stenen(Bouw& b,const Steen& w,const std::vector<Gat>& zonder={},const std::vector<Gat>& open={})
{
    const Lijn& l=b.l; const double L=l.L,onder=1.75+2.*(w.maat*.5-w.dik)*.5+.80; const int n=std::max(1,int(std::lround(L/w.maat)));
    const auto vrij=[&](double s) { for(const Gat& g:zonder) if(s>g.van && s<g.tot) return false; return true; };
    // Where a train passes close under it there is no room for an arch: a thin deck of steel between two girders, from pier to pier.
    std::vector<char> spoor(size_t(n),0);
    for(int i=0;i<n;i++) for(double s=L*i/n;s<=L*(i+1)/n+.01 && !spoor[size_t(i)];s+=1.) for(double z=-l.rand-1.;z<=l.rand+1.;z+=2.) { const Waypoint q=l.Op(s,z); double rs=0.,rz=0.,rail=0.; if(RailNear(q.x,q.y,2.2,rs,rz,rail) && q.z>rail && q.z-rail<w.maat*.5+5.) { spoor[size_t(i)]=1; break; } }
    for(int i=0;i<n;i++) { const double s0=L*i/n,s1=L*(i+1)/n; b.Rij(spoor[size_t(i)]?"DekStaal":w.dek,s0,s1,3.); if(spoor[size_t(i)]) { for(int k=0;k<8;k++) b.Plaat(Meng(s0,s1,k/8.),Meng(s0,s1,(k+1)/8.),l.rand-.2,-.40,-.12); continue; } if(vrij((s0+s1)*.5)) b.Rij(w.boog,s0,s1,w.maat); b.Plaat(s0,s1,l.rand-.2,-1.7,-.12); }
    for(int i=0;i<=n;i++) {
        const double s=L*i/n; if(!vrij(s)) continue; const Waypoint m=l.Op(s); double diep=1.e9,hoog=-1.e9; for(double u:{-1.5,1.5}) for(double z:{-1.,0.,1.}) { const Waypoint q=l.Op(s+u,z*(l.rand-1.)); const double g=Terrain(q.x,q.y); diep=std::min(diep,g); hoog=std::max(hoog,g); }
        if(hoog>m.z-1.) continue;
        // Beside the rails a pier is thinner, or there is none.
        const auto past=[&](double half) { for(double z=-l.rand-.2;z<=l.rand+.2;z+=.5) for(double u:{-half,half}) { const Waypoint q=l.Op(s+u,z); double rs=0.,rz=0.,rail=0.; if(RailNear(q.x,q.y,2.35,rs,rz,rail) && std::abs(rail-diep)<30.) return false; } return true; };
        double dun=1.; while(dun>.4 && !past((w.dik+.45)*dun)) dun-=.18; if(dun<=.4) continue;
        if(m.z-onder>diep) { Stuk& q=b.Zet(w.pijl,s,0.,-onder); q.sz=m.z-onder-diep+1.5; q.sx=dun; }
        b.Muur(s,0.,(w.dik+.15)*dun,l.rand-1.,diep-m.z-1.,-1.6);
        if(m.z-onder>hoog+2.) { const double f=std::min(1.,(m.z-onder-hoog-1.)/(m.z-onder-diep+1.5)); b.Muur(s,0.,w.dik*(1.+.65*f)*dun,(l.rand-1.05)*(1.+.18*f),diep-m.z-1.,hoog+3.5-m.z); }      // it grows wider towards the ground
    }
    for(double z:{-1.,1.}) {
        const double y=z*(l.rand-.16); double van=0.; for(const Gat& g:open) if(g.zij*z>0.) { b.Leuning(van,g.van,y,1.35,.22); van=g.tot; } b.Leuning(van,L,y,1.35,.22);
        for(double e:{0.,1.}) { const double s=e>0.?L+1.1:-1.1; b.Zet(w.hoofd,s,z*(l.rand+1.15),0.); b.Muur(s,z*(l.rand+1.15),1.,1.,-8.,3.6); b.Lamp(s-(e>0.?-1.5:1.5),z*(l.rand-.2),3.,900.f,16.f,1.f,.76f,.46f); }
    }
    for(double s=0.;s<=L;s+=20.) b.Vrij(s,0.,11.,l.rand+7.);
}
// A half round place beside the road to stand still: R metres, on side `kant`. Its middle lies on the edge of the deck.
void Erker(Bouw& b,const char* mesh,double s,double kant,double R)
{
    const Lijn& l=b.l; Stuk& g=b.Zet(mesh,s,kant*(l.rand-.05),0.,kant>0.?0.:180.); g.pitch=kant*l.Helling(s);
    for(double u=-R+.4;u<R;u+=.8) { const double diep=std::sqrt(std::max(0.,R*R-u*u)); if(diep>.3) b.Muur(s+u,kant*(l.rand-.1+diep*.5),.42,diep*.5+.1,-.4,.06,0.,true); }
    for(int i=0;i<16;i++) { const double a=(i+.5)*3.14159265/16.,u=std::cos(a)*(R-.2),v=std::sin(a)*(R-.2); b.Muur(s+u,kant*(l.rand-.05+v),R*.105,.16,-.4,1.2,kant>0.?90.+a*Graad:90.-a*Graad); }
    for(int i=0;i<int(R*1.25);i++) { const double q=s-R+.9+i*1.6; if(q>s+R-.5) break; b.Zet("Paaltje",q,kant*(l.rand-.45),.12).ver=260.f; b.Muur(q,kant*(l.rand-.45),.16,.16,-.2,1.05); }
}
// Somebody who turns its head to him; a runner on the railing.
int Loert(Bouw& b,const char* mesh,double s,double zij,double op,double kijkt,double wijd,bool ruk,bool duikt=false) { const int i=b.Los_(mesh,s,zij,op,kijkt); b.p.loer.push_back({i,wijd,ruk,duikt}); return i; }
void Loopt(Bouw& b,const char* mesh,double zij,double op,double tempo,bool springt,bool eraf=false)
{
    Loper q; for(size_t i=0;i<b.p.lijn.size();i++) if(&b.p.lijn[i]==&b.l) q.lijn=int(i); q.zij=zij; q.op=op; q.tempo=tempo; q.springt=springt; q.kar=eraf; q.los=b.Los_(mesh,6.,zij,op); b.p.loper.push_back(q);
}

// In the giant forest: owls that turn their heads, and squirrels that race him along the railing.
void Dennenviaduct(Bouw& b)
{
    Stenen(b,Den); const Lijn& l=b.l;
    for(double e:{0.,1.}) for(double z:{-1.,1.}) { const double s=e>0.?l.L+5.5:-5.5,y=z*(l.rand+3.4); const Waypoint w=l.Op(s,y); const double g=Terrain(w.x,w.y)-w.z,h=std::clamp(g,-1.5,1.5),uit=e>0.?0.:180.;
        b.Zet("Uil",s,y,h,uit-z*(e>0.?18.:-18.)); b.Muur(s,y,1.2,1.2,-3.,h+4.4); Loert(b,"UilKop",s,y,h+3.75,uit-z*(e>0.?18.:-18.),130.,true); b.Vrij(s,y,2.5,2.5); }
    Loopt(b,"Eekhoorn",l.rand-.16,1.12,31.,true); Loopt(b,"Eekhoorn",-(l.rand-.16),1.12,27.,true);
}
// Over the deep gorge: a snowman as high as the gorge stands in it, his head beside the road. He takes off his hat when somebody honks.
void Sneeuwviaduct(Bouw& b)
{
    Stenen(b,Sneeuw); const Lijn& l=b.l; Plan& p=b.p; Groeter& g=p.groeter; double s=l.L*.5,laag=1.e9,kant=1.;
    for(double q=l.L*.36;q<=l.L*.64;q+=4.) for(double z:{-1.,1.}) { const Waypoint w=l.Op(q,z*38.); const double t=Terrain(w.x,w.y)-w.z; if(t<laag) { laag=t; s=q; kant=z; } }
    const double Nek=-4.,Zij=kant*38.,kijkt=kant*-90.; const Waypoint w=l.Op(s,Zij); const double yaw=l.Koers(s)+kijkt,c=std::cos(yaw/Graad),t=std::sin(yaw/Graad);
    const auto Aan=[&](const char* mesh,double u,double v,double h,double maat=1.) { Los q; q.mesh=mesh; q.x=w.x+c*u-t*v; q.y=w.y+t*u+c*v; q.z=w.z+Nek+h; q.yaw=yaw; q.maat=maat; q.Rust(); p.los.push_back(q); return int(p.los.size())-1; };
    p.stuk.push_back({"SneeuwReus",w.x,w.y,w.z+Nek,yaw}); g.aan=true; g.x=w.x; g.y=w.y; g.kop=Aan("SneeuwReusKop",0.,0.,0.); g.hoed=Aan("ReuzenHoed",0.,0.,17.4); g.arm=Aan("SneeuwReusArm",1.5,14.5,-8.,1.36); g.zwaai=Aan("SneeuwReusArm",1.5,-14.5,-8.,1.36);
    p.loer.push_back({g.kop,22.,false,false});
    Kijk k; k.ouder=g.kop; k.bereik=300.; for(int i=0;i<2;i++) { k.oog[i]=Aan("Oog",0.,0.,0.,1.75); k.lid[i]=Aan("OoglidWit",0.,0.,0.,1.75); k.plek[i]={8.1,i?3.5:-3.5,11.3}; } p.kijk.push_back(k);
    const auto Bol=[&](double h,double r,double laag2,double hoog) { for(double d:{0.,45.}) { Block q{w.x,w.y,r*.8,r*.8,w.z+Nek+h+hoog,w.z+Nek+h+laag2}; q.turn=(yaw+d)/Graad; p.muur.push_back(q); } }; Bol(8.6,10.,-9.,14.); Bol(-15.5,17.,-15.,14.); Bol(-56.,29.,-50.,27.);
    const Waypoint f=l.Op(s,kant*(l.rand+3.)); p.licht.push_back({f.x,f.y,f.z-2.,1.f,.84f,.66f,9000.f,60.f,false,true}); b.Richt(Waypoint{w.x,w.y,w.z+4.6});
}
// Over the glacier: a road of ice that sings under his wheels, and a mammoth asleep in its block.
void Gletsjerviaduct(Bouw& b)
{
    const Lijn& l=b.l; const double M=l.L*.5,R=6.2; Stenen(b,IJzig,{},{{M-R+.2,M+R-.2,1.}}); Erker(b,"ErkerIjs",M,1.,R);
    b.Zet("Mammoet",M,l.rand+3.1,.05,-90.); b.Muur(M,l.rand+3.1,2.2,3.6,-.2,5.4,-90.); { const Waypoint w=l.Op(M,l.rand+1.,2.2); b.p.licht.push_back({w.x,w.y,w.z,.55f,.86f,1.f,1500.f,18.f}); }
    for(double e:{0.,1.}) for(double z:{-1.,1.}) for(int i=0;i<2;i++) { const double s=e>0.?l.L+5.+i*3.5:-5.-i*3.5,y=z*(l.rand+2.6+i*1.1); const Waypoint w=l.Op(s,y); const double g=Terrain(w.x,w.y)-w.z,k=i?.72:1.15; if(std::abs(g)>2.6) continue; Stuk& q=b.Zet("IjsKristal",s,y,g,i*70.+e*40.); q.sx=q.sy=q.sz=k; b.Muur(s,y,.8*k,.8*k,g-1.,g+3.*k); b.Vrij(s,y,1.5,1.5); }
    Tonen t; for(size_t i=0;i<b.p.lijn.size();i++) if(&b.p.lijn[i]==&l) t.lijn=int(i); t.stap=l.L/32.; b.p.tonen=t;
}
// Along the slope: a gallery against avalanches in the middle, marmots on the wall before and after it.
void Bergviaduct(Bouw& b)
{
    const Lijn& l=b.l; Stenen(b,Berg); const int n=int(l.L*.34/6.); const double van=l.L*.5-n*3.,tot=van+n*6.; b.Rij("Galerij",van,tot,6.);
    for(int i=0;i<=n;i++) { const double s=van+i*6.; if(i<n) { b.Muur(s+3.,0.,3.05,l.rand+1.2,6.25,8.2); b.Muur(s+3.,-(l.rand+.35),3.05,.32,-.2,6.6); b.Muur(s+3.,l.rand+.16,.6,.6,-.3,6.4); if(i%3==1) b.Lamp(s+3.,0.,5.7,900.f,15.f,1.f,.80f,.52f); } }
    int k=0; for(double s:{.06,.13,.21,.28,.72,.80,.88,.95}) { const double z=k++%2?1.:-1.; Loert(b,"Murmeldier",l.L*s,z*(l.rand-.16),.62,z*-90.,160.,true,true); b.p.los.back().maat=1.25; b.p.los.back().Rust(); }
}
// To the fjord: shields along the railing, stones with pictures that shine at both ends.
void Fjordviaduct(Bouw& b)
{
    Stenen(b,FjordV); const Lijn& l=b.l; b.Rij("SchildRij",6.,l.L-6.,3.,l.rand-.16,0.); b.Rij("SchildRij",6.,l.L-6.,3.,-(l.rand-.16),0.,0.,180.);
    for(double e:{0.,1.}) for(double z:{-1.,1.}) { const double s=e>0.?l.L+7.:-7.,y=z*(l.rand+3.); const Waypoint w=l.Op(s,y); b.Zet("Runensteen",s,y,std::clamp(Terrain(w.x,w.y)-w.z,-2.,2.),z*8.); b.Muur(s,y,.5,1.2,-3.,4.8,z*8.); b.Vrij(s,y,2.,2.5); }
}
// Three giants stand up to their waist in the valley and carry the road on their hands.
void Reuzenviaduct(Bouw& b)
{
    const Lijn& l=b.l; std::vector<Gat> weg; for(double f:{.25,.5,.75}) weg.push_back({l.L*f-12.5,l.L*f+12.5,0.}); Stenen(b,Reus,weg);
    int i=0; for(double f:{.25,.5,.75}) {
        const double s=l.L*f,z=i%2?1.:-1.,yaw=l.Koers(s)-z*90.,c=std::cos(yaw/Graad),t=std::sin(yaw/Graad); const Waypoint w=l.Op(s,z*(l.rand+4.6),-19.85); b.p.stuk.push_back({i==1?"ReusB":"ReusA",w.x,w.y,w.z,yaw});
        const auto Aan=[&](const char* mesh,double u,double v,double h,double maat) { Los q; q.mesh=mesh; q.x=w.x+c*u-t*v; q.y=w.y+t*u+c*v; q.z=w.z+h; q.yaw=yaw; q.maat=maat; q.Rust(); b.p.los.push_back(q); return int(b.p.los.size())-1; };
        const int kop=Aan(i==1?"ReusKopB":"ReusKopA",-1.2,0.,17.4,1.); b.p.loer.push_back({kop,34.,false,false}); b.p.reuzen.push_back(kop);
        Kijk k; k.ouder=kop; k.bereik=180.; for(int j=0;j<2;j++) { k.oog[j]=Aan("Oog",0.,0.,0.,.46); k.lid[j]=Aan("OoglidSteen",0.,0.,0.,.46); k.plek[j]={2.35,j?1.15:-1.15,3.6}; } b.p.kijk.push_back(k);
        const auto Vast=[&](double u,double v,double hu,double hv,double laag,double hoog) { Block q{w.x+c*u-t*v,w.y+t*u+c*v,hu,hv,w.z+hoog,w.z+laag}; q.turn=yaw/Graad; b.p.muur.push_back(q); };
        Vast(-.6,0.,3.6,6.6,-3.,14.5); Vast(0.,0.,4.7,4.4,-3.,6.5); Vast(-1.,0.,2.6,2.6,14.5,23.6); for(double v:{-1.,1.}) Vast(3.,v*10.,3.2,2.,9.,18.6);
        b.Vrij(s,z*(l.rand+5.),14.,9.); i++; }
}
// By the gold mine: a trestle of wood, and a cart full of gold on its own little track that races him.
void Goudviaduct(Bouw& b)
{
    const Lijn& l=b.l; const double L=l.L; b.Rij("DekGoud",0.,L,6.); const int n=int(std::lround(L/6.));
    for(int i=0;i<=n;i++) { const double s=std::clamp(L*i/n,.4,L-.4); const Waypoint m=l.Op(s); double diep=1.e9; for(double z:{-1.,0.,1.}) { const Waypoint q=l.Op(s,z*(l.rand-.3)); diep=std::min(diep,Terrain(q.x,q.y)); } const double vrij=m.z-.72-diep; if(vrij<.5 || !b.Spoorvrij(s,0.,l.rand+3.)) continue;
        Stuk& q=b.Zet("Bok",s,0.,-1.12); q.sz=(vrij+.3)/3.; b.Muur(s,0.,.3,l.rand-.2,-vrij-1.5,-.8); }
    for(int i=0;i<n;i++) b.Plaat(L*i/n,L*(i+1)/n,l.rand-.1,-.75,-.12);
    for(double z:{-1.,1.}) b.Leuning(0.,L,z*(l.rand-.2),1.15,.15);
    b.Rij("KarSpoor",3.,L-3.,3.,l.rand+.95,.10); Loopt(b,"Mijnkar",l.rand+.95,.20,38.,false,true); b.p.los.back().maat=1.15; b.p.los.back().Rust();
    for(double s:{-3.,L+3.}) { b.Zet("GoudPoort",s,0.,0.); for(double z:{-1.,1.}) { b.Muur(s,z*7.95,.42,.55,-2.,7.2); b.Lamp(s,z*5.2,5.4,900.f,16.f,1.f,.74f,.40f); } b.Vrij(s,0.,3.,11.); }
    for(double s=0.;s<=L;s+=20.) b.Vrij(s,0.,11.,l.rand+5.);
}

// ---- To the race track: a gate with five lights, a dial that shows how fast he goes, flags, and bears who jump up when he comes by.
void Racebrug(Bouw& b)
{
    const Lijn& l=b.l; const double L=l.L,B=l.rand+1.15; Race& r=b.p.race; r.aan=true; for(size_t i=0;i<b.p.lijn.size();i++) if(&b.p.lijn[i]==&l) r.lijn=int(i);
    b.Rij("DekRace",0.,L,3.); const int n=std::max(2,int(std::lround(L/18.)));
    for(int i=1;i<n;i++) { const double s=L*i/n; const Waypoint m=l.Op(s); double diep=1.e9; for(double z:{-1.,1.}) { const Waypoint q=l.Op(s,z*(l.rand-1.5)); diep=std::min(diep,Terrain(q.x,q.y)); } if(m.z-diep<2.1 || !b.Spoorvrij(s,0.,l.rand+2.)) continue;
        b.Zet("JukSmal",s,0.,0.); Stuk& q=b.Zet("PaalSmal",s,0.,-1.72); q.sz=m.z-1.72-diep+1.2; for(double z:{-1.,1.}) b.Muur(s,z*(l.rand-1.5),.5,.5,diep-m.z-1.,-1.); }
    for(int i=0;i<n;i++) b.Plaat(L*i/n,L*(i+1)/n,l.rand-.1,-.85,-.12);
    for(double z:{-1.,1.}) b.Leuning(0.,L,z*(l.rand-.2),1.15,.16);
    r.start=4.; r.meter=L*.62;
    for(double s:{r.start,r.meter}) { b.Zet(s==r.start?"StartPoort":"MeterPoort",s,0.,0.); for(double z:{-1.,1.}) b.Muur(s,z*B,1.05,1.05,-2.2,8.4); b.Muur(s,0.,.6,B,s==r.start?5.5:6.4,s==r.start?8.6:11.2); b.Lamp(s,0.,5.2,1100.f,18.f,1.f,.92f,.80f); }
    for(int i=0;i<5;i++) { r.rood[i]=b.Los_("StartRood",r.start,(i-2)*1.28,6.385); r.groen[i]=b.Los_("StartGroen",r.start,(i-2)*1.28,6.385); }
    for(int i=0;i<2;i++) r.naald[i]=b.Los_("MeterNaald",r.meter,0.,8.35,i*180.);
    for(int i=0;i*12.<L-8.;i++) for(double z:{-1.,1.}) { const double s=10.+i*12.; if(std::abs(s-r.meter)<4. || s>L-3.) continue; b.Zet("RaceMast",s,z*(l.rand+.12),0.,z>0.?18.:-18.); }
    // The stands, on the land before it: eight bears on each.
    constexpr const char* Beren[3]={"BeerRood","BeerBlauw","BeerGeel"}; int w=0;
    for(double z:{-1.,1.}) { const double s=-14.,y=z*(l.rand+4.6); double g=-1.e9; for(double u:{-5.,0.,5.}) for(double v:{0.,4.}) { const Waypoint q=l.Op(s+u,y+z*v); g=std::max(g,Terrain(q.x,q.y)); } const Waypoint m=l.Op(s,y); const double op=g-m.z+.05; if(op>2.5 || op<-2.5) continue;
        b.Zet("Tribune",s,y,op,z>0.?0.:180.); for(int i=0;i<4;i++) b.Muur(s,y+z*(i+.5)*.95,5.,.48,-4.,op+.45+i*.5,0.,true); b.Muur(s,y+z*4.1,5.2,.12,-3.,op+4.8); b.Vrij(s,y+z*2.,7.,4.5);
        for(int i=0;i<8;i++) { const int rij=i%4; const int k=b.Los_(Beren[(w++*5)%3],s-4.+(i/4)*4.4+rij*.9,y+z*(rij*.95+.32),op+.45+rij*.5,z*-90.); r.beer.push_back(k); } }
}
// ---- Over the gorge of the gold seekers: planks on ropes that sway and creak. One plank is not there.
void Touwbrug(Bouw& b)
{
    const Lijn& l=b.l; const double L=l.L; Touw& t=b.p.touwbrug; t.aan=true; for(size_t i=0;i<b.p.lijn.size();i++) if(&b.p.lijn[i]==&l) t.lijn=int(i);
    const int n=std::max(4,int(std::lround(L/3.))); t.gat=n*6/10; const double maat=L/n;
    for(int i=0;i<n;i++) { const double s=L*(i+.5)/n; const int k=b.Los_(i==t.gat?"TouwGat":i%2?"TouwVak":"TouwVak2",s,0.,0.); Los& q=b.p.los[size_t(k)]; q.pitch=l.Helling(s); q.lx=maat/3.*1.01; q.Rust(); t.vak.push_back(k); }
    for(double z:{-1.,1.}) { b.Leuning(0.,L,z*(l.weg->half+.1),1.62,.1,-.5); for(double e:{0.,1.}) { const double s=e>0.?L+.4:-.4; const Waypoint w=l.Op(s,z*(l.weg->half+.42)); b.Zet((z>0.)==(e>0.)?"TouwPaalA":"TouwPaalB",s,z*(l.weg->half+.42),Terrain(w.x,w.y)-w.z,e>0.?180.:0.); b.Muur(s,z*(l.weg->half+.42),.34,.34,-2.4,2.9); b.Lamp(s,z*(l.weg->half+.9),1.5,380.f,9.f,1.f,.74f,.42f); } }
}
