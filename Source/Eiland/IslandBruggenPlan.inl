// The crossings one by one. Part of IslandBruggen.cpp.

// ---- The Fjordbrug: two dragon gates, a hanging bridge that climbs, a glass floor half-way and two baskets down to a raft.
constexpr double FjordTop=35.4,FjordKabel=7.45,FjordLaag=2.7,FjordPoort=96.;
void Fjordbrug(Bouw& b)
{
    const Lijn& l=b.l; const double L=l.L,M=L*.5,T0=FjordPoort,T1=L-FjordPoort,Half=(T1-T0)*.5;
    b.Rij("FjordDek",0.,L,6.);
    for(double t:{T0,T1}) {
        const Waypoint w=l.Op(t); b.Zet("Toren",t,0.,0.);
        // The pier: from three metres under the deck down into the ground, wherever that is deepest.
        double diep=1.e9; for(double z:{-12.,0.,12.}) { const Waypoint q=l.Op(t,z); diep=std::min(diep,Terrain(q.x,q.y)); }
        Stuk& v=b.Zet("Pijler",t,0.,-3.2); v.sz=w.z-3.2-diep+2.;
        for(double k:{-1.,1.}) {
            b.Muur(t,k*9.05,2.95,2.4,-3.,7.); b.Muur(t,k*8.6,2.,1.85,7.,FjordTop);      // the granite foot, the leg
            b.Muur(t,k*8.9,4.2,.6,6.4,7.9);                                             // the fire bowls
            b.Lamp(t-3.6,k*8.7,9.2,5200.f,46.f,1.f,.58f,.22f); b.Lamp(t+3.6,k*8.7,9.2,5200.f,46.f,1.f,.58f,.22f);
        }
        b.Muur(t,0.,4.3,12.6,-40.,-1.2); b.p.muur.back().low=diep-3.;
        // Where he sails and wades it is wider, with round noses: as wide as it is drawn at the water.
        { constexpr double F[5]={0.,.44,.45,.79,.80},Op_[5]={12.2,12.6,13.0,14.0,14.6},Langs[5]={4.0,4.4,4.7,5.2,5.8}; const double f=std::clamp((w.z-3.2-1.)/v.sz,0.,.99); int i=0; while(i<4 && F[i+1]<=f) i++; const double hx=i<4?Meng(Op_[i],Op_[i+1],(f-F[i])/(F[i+1]-F[i])):14.8,hy=i<4?Meng(Langs[i],Langs[i+1],(f-F[i])/(F[i+1]-F[i])):6.;
          b.Muur(t,0.,hy,hx-.65*hy,diep-3.-w.z,3.5-w.z); b.Muur(t,0.,.72*hy,hx-.3*hy,diep-3.-w.z,3.5-w.z); }
        b.Muur(t,0.,1.9,8.,9.9,18.5); b.Muur(t,0.,1.5,8.,27.6,38.);                      // the wall over the gate and the hall: for whoever flies
        // Dragons on the ends of both roofs, and the ship that turns with the wind.
        for(double k:{-1.,1.}) { Stuk& d=b.Zet("Draak",t,k*6.1,36.9,k*90.); d.sx=d.sy=d.sz=1.25; Stuk& e=b.Zet("Draak",t,k*6.7,18.15,k*90.); e.sx=e.sy=e.sz=.8; }
        b.Los_("Windschip",t,0.,45.1);
    }
    // The cables. Over the middle they hang as a parabola above the line of the deck, towards the banks almost straight.
    const double huis0=-15.,huis1=L+15.;
    for(double k:{-1.,1.}) {
        Waypoint anker[2];
        for(int e=0;e<2;e++) {
            // The house in which the cable is anchored stands on the bank, its door towards the road.
            const double s=e?huis1:huis0; const Waypoint w=l.Op(s,k*13.2); double hoog=-1.e9,laag=1.e9;
            for(double u:{-4.,0.,4.}) for(double v:{-2.2,2.2}) { const Waypoint q=l.Op(s+u,k*13.2+v); const double g=Terrain(q.x,q.y); hoog=std::max(hoog,g); laag=std::min(laag,g); }
            const double z=std::clamp(Meng(laag,hoog,.35),w.z-1.5,w.z+3.5);
            b.Zet("Anker",s,k*13.2,z-w.z,e?180.:0.); b.Muur(s,k*13.2,5.1,2.85,z-w.z-9.,z-w.z+3.4); b.Vrij(s,k*13.2,7.5,5.);
            const Waypoint a=l.Op(s+(e?-5.1:5.1),k*13.2,z-w.z+4.72); anker[e]=a;
        }
        const auto kabel=[&](double s) {
            if(s>=T0 && s<=T1) { const double u=(s-M)/Half; return l.Op(s,k*FjordKabel,FjordLaag+(FjordTop-FjordLaag)*u*u); }
            const bool e=s>T1; const Waypoint a=l.Op(e?T1:T0,k*FjordKabel,FjordTop),&z=anker[e?1:0]; const double van=e?T1:T0,tot=e?huis1-5.1:huis0+5.1,u=(s-van)/(tot-van);
            return Waypoint{Meng(a.x,z.x,u),Meng(a.y,z.y,u),Meng(a.z,z.z,u)-7.5*4.*u*(1.-u)*.5}; };
        const auto lijn=[&](double van,double tot,int n,bool hang) {
            for(int i=0;i<n;i++) {
                const double s0=Meng(van,tot,double(i)/n),s1=Meng(van,tot,double(i+1)/n); const Waypoint A=kabel(s0),B=kabel(s1); b.Span("Kabel",A,B);
                if(!i) continue;
                const Waypoint d=l.Op(s0,k*6.85,-.45); Stuk& c=b.Zet("Klem",s0,0.,0.); c.x=A.x; c.y=A.y; c.z=A.z; c.pitch=std::atan2(B.z-A.z,std::hypot(B.x-A.x,B.y-A.y))*Graad; c.ver=420.f;
                b.p.stuk.push_back({"Lampje",A.x,A.y,A.z+.62,l.Koers(s0)});
                if(!hang || A.z-d.z<1.2) continue;
                // A hanger from the clamp to the cross-beam: it leans in a little, like the legs.
                const double dx=A.x-d.x,dy=A.y-d.y,dz=A.z-.5-d.z,uit=std::hypot(dx,dy); Stuk h{"Hanger",A.x,A.y,A.z-.5,std::atan2(dy,dx)*Graad,-std::atan2(uit,dz)*Graad}; h.sz=std::hypot(uit,dz); b.p.stuk.push_back(h);
            } };
        lijn(T0,T1,24,true); lijn(huis0+5.1,T0,9,true); lijn(T1,huis1-5.1,9,true);
    }
    // The glass floor on both sides half-way. It lies along the slope of the deck: for his feet that is a stair of very low steps.
    const double R=6.4,Hel=l.Helling(M);
    for(double k:{-1.,1.}) {
        Stuk& g=b.Zet("Balkon",M,k*(l.rand-.05),0.,k>0.?0.:180.); g.pitch=k>0.?Hel:-Hel;
        for(int i=0;i<16;i++) { const double u=-R+.4+i*.8,diep=std::sqrt(R*R-u*u); if(diep>.3) b.Muur(M+u,k*(l.rand-.1+diep*.5),.42,diep*.5+.1,-.3,.15,0.,true); }
        for(int i=0;i<18;i++) { const double a=(i+.5)*3.14159265/18.,u=std::cos(a)*(R-.14),v=std::sin(a)*(R-.14); b.Muur(M+u,k*(l.rand-.05+v),.62,.09,-.4,1.3,k>0.?90.+a*Graad:90.-a*Graad); }
        for(double u:{-3.4,3.4}) { b.Zet("Kijker",M+u,k*(l.rand+3.7),.15,k*90.); b.Doe("telescoop",M+u,k*(l.rand+2.8),.15,k*90.,1.3); b.Muur(M+u,k*(l.rand+3.7),.28,.28,.1,1.3); }
        // Posts that keep the cars off the glass; he walks between them.
        for(int i=0;i<7;i++) { const double s=M-4.8+i*1.6; Stuk& q=b.Zet("Paaltje",s,k*5.95,.14); q.ver=260.f; b.Muur(s,k*5.95,.16,.16,-.2,1.05); }
        b.Lamp(M,k*(l.rand+3.),4.2,900.f,16.f);
        // The railing: open at the glass, and on the south side where the baskets hang.
        const double Open=R-.1,Mand=8.4;
        if(k<0.) { b.Leuning(0.,M-Open,k*6.14); b.Leuning(M+Open,L,k*6.14); }
        else { b.Leuning(0.,M-Mand-.75,k*6.14); b.Leuning(M-Mand+.75,M-Open,k*6.14); b.Leuning(M+Open,M+Mand-.75,k*6.14); b.Leuning(M+Mand+.75,L,k*6.14); }
    }
    // The baskets: a small gangway each, an arm with a wheel, and the raft with its red boat house below.
    Manden& m=b.p.manden; const double zij=l.rand+3.4; const Waypoint mid=l.Op(M,zij);
    m.onder=.62;
    const Waypoint vlot{mid.x,mid.y,.55}; b.p.stuk.push_back({"Vlot",vlot.x,vlot.y,vlot.z,l.Koers(M)});
    const auto opVlot=[&](double u,double v,double hu,double hv,double laag,double hoog,bool vloer) { const double c=std::cos(l.Koers(M)/Graad),s=std::sin(l.Koers(M)/Graad);
        Block q{vlot.x+c*u-s*v,vlot.y+s*u+c*v,hu,hv,vlot.z+hoog,vlot.z+laag,vloer}; q.turn=l.Koers(M)/Graad; b.p.muur.push_back(q); };
    opVlot(0.,0.,11.05,4.05,-1.05,0.,true); opVlot(0.,-2.,2.72,1.84,0.,3.1,false); opVlot(-4.6,-2.6,.75,.75,0.,1.,false); opVlot(4.3,-3.1,.42,.42,0.,1.,false); opVlot(-10.6,0.,.12,.12,0.,3.,false);
    for(double u:{-10.6,-3.6,3.6,10.6}) for(double v:{-3.6,3.6}) opVlot(u,v,.2,.2,0.,.75,false);
    { const double c=std::cos(l.Koers(M)/Graad),s=std::sin(l.Koers(M)/Graad); b.p.licht.push_back({vlot.x-c*9.9,vlot.y-s*9.9,vlot.z+2.4,1.f,.72f,.40f,1100.f,18.f}); }
    for(int i=0;i<2;i++) {
        const double s=M+(i?8.4:-8.4); const Waypoint w=l.Op(s,zij),v=l.Op(s,l.rand);
        b.Zet("Steiger",s,l.rand-.1,0.); b.Muur(s,l.rand+1.17,.95,1.33,-.3,.10,0.,true);      // a hand further than what he sees: there the basket takes him over
        for(double k:{-1.,1.}) b.Muur(s+k*.88,l.rand+1.1,.07,1.1,-.3,1.2);
        b.Zet("Kraan",s,l.rand,0.); for(double k:{-1.,1.}) b.Muur(s+k*1.28,l.rand,.16,.16,-.3,4.6);
        const double boven=v.z+.10; m.boven[i]=boven;
        Chute c{i?"fjordmand_b":"fjordmand_a",{{w.x,w.y,boven},{w.x,w.y,m.onder}},{0.,boven-m.onder},4.6,true}; m.lift[i]=int(b.p.lift.size()); b.p.lift.push_back(c);
        Los q; q.mesh="Mand"; q.x=w.x; q.y=w.y; q.z=i?m.onder-.08:boven-.08; q.yaw=l.Koers(s)+90.; q.Rust(); m.los[i]=int(b.p.los.size()); b.p.los.push_back(q);
        Los t; t.mesh="Koord"; t.x=w.x; t.y=w.y; t.z=v.z+4.7; t.Rust(); m.touw[i]=int(b.p.los.size()); b.p.los.push_back(t);
        m.x[i]=w.x; m.y[i]=w.y;
    }
    // A goat on one of the grass roofs.
    b.Los_("Geit",huis1-1.,-13.2,5.4,35.,300.);
}

// ---- The islets: eight low bridges of one family. Piles in the turquoise water, a deck, a railing with its own figures, pillars at both ends.
struct Stijl { const char *dek,*kop,*juk,*paal; float r,g,b; };
constexpr Stijl Schelp{"DekSchelp","KopSchelp","JukBreed","PaalBreed",1.f,.62f,.62f},Krab{"DekKrab","KopKrab","JukBreed","PaalBreed",1.f,.70f,.42f},
    Ster{"DekSter","KopSter","JukBreed","PaalBreed",1.f,.74f,.36f},Kwal{"DekKwal","KopKwal","JukBreed","PaalBreed",.72f,.58f,1.f},Palm{"DekPalm","KopPalm","JukBreed","PaalBreed",1.f,.80f,.46f},
    Schild{"DekSchild","KopSchild","JukSmal","PaalSmal",.92f,.95f,.55f},Dolf{"DekDolf","KopDolf","JukSmal","PaalSmal",.60f,.85f,1.f},Raket{"DekRaket","KopRaket","JukSmal","PaalSmal",1.f,.82f,.60f};
struct Gat { double van,tot,zij; };                      // an opening in a railing
void Laag(Bouw& b,const Stijl& w,const std::vector<Gat>& open={},const std::vector<Gat>& leeg={},bool lampen=true)
{
    const Lijn& l=b.l; const double L=l.L,Z=l.rand-.26;
    const auto vrij=[&](double s) { for(const Gat& g:leeg) if(s>g.van && s<g.tot) return false; return true; };
    // The deck in one piece, or in pieces round what lies there instead.
    double van=0.; for(const Gat& g:leeg) { b.Rij(w.dek,van,g.van,6.); van=g.tot; } b.Rij(w.dek,van,L,6.);
    const int n=std::max(2,int(std::lround(L/18.)));
    for(int i=1;i<n;i++) {
        const double s=L*i/n; if(!vrij(s)) continue; const Waypoint m=l.Op(s); double diep=1.e9; for(double z:{-1.,1.}) { const Waypoint q=l.Op(s,z*(l.rand-1.5)); diep=std::min(diep,Terrain(q.x,q.y)); }
        if(m.z-diep<2.1 || !b.Spoorvrij(s,0.,l.rand+2.)) continue;
        b.Zet(w.juk,s,0.,0.); Stuk& p=b.Zet(w.paal,s,0.,-1.72); p.sz=m.z-1.72-diep+1.2;
        for(double z:{-1.,1.}) b.Muur(s,z*(l.rand-1.5),.5,.5,diep-m.z-1.,-1.);
    }
    for(double z:{-1.,1.}) {
        std::vector<Gat> hier; for(const Gat& g:open) if(g.zij*z>0.) hier.push_back(g); double q=0.; for(const Gat& g:hier) { b.Leuning(q,g.van,z*Z,1.35,.12,-.7); q=g.tot; } b.Leuning(q,L,z*Z,1.35,.12,-.7);
        for(double s:{0.,L}) { b.Zet(w.kop,s,z*Z,0.,s>0.?180.:0.); b.Muur(s,z*Z,.45,.45,-.8,2.2); }
        if(lampen) for(int i=0;i<=n;i++) { const double s=std::clamp(L*i/n,3.,L-3.); Stuk& q2=b.Zet("Lampje",s,z*Z,1.42); q2.sx=q2.sy=q2.sz=.62; if((i+(z>0.?1:0))%2==0) b.Lamp(s,z*(Z-.5),2.1,760.f,15.f,w.r,w.g,w.b); }
    }
}
// A pair of eyes that follow him. Local: metres from the middle of the figure, in the axes of the road (x along it, y to the right, z up).
void Ogen(Bouw& b,double s,double x,double y,double z,double maat,const char* lid,double kijkt,double bereik,int ouder=-1)
{
    Kijk k; k.ouder=ouder; k.kijkt=kijkt; k.bereik=bereik;
    for(int i=0;i<2;i++) {
        const double zij=i?y:-y; k.oog[i]=b.Los_("Oog",s+x,zij,z,kijkt); k.lid[i]=b.Los_(lid,s+x,zij,z,kijkt);
        for(int j:{k.oog[i],k.lid[i]}) { Los& q=b.p.los[size_t(j)]; q.maat=maat; q.Rust(); }
        k.plek[i]={x,zij,z};
    }
    b.p.kijk.push_back(k);
}

void Groot(Stuk& q,double maat) { q.sx=q.sy=q.sz=maat; }
#include "IslandBruggenStrand.inl"
void Schelpenbrug(Bouw& b)
{
    Laag(b,Schelp); const double s=6.,G=1.25;          // G: how much larger the figure stands there than it was modelled
    Groot(b.Zet("Schelppoort",s,0.,0.),G); b.p.parel=b.Los_("Parel",s,0.,10.35*G,0.); b.p.los.back().maat=G; b.p.los.back().Rust();
    for(double z:{-1.,1.}) { b.Muur(s,z*10.7*G,3.1*G,3.4*G,-11.,.6*G); b.Muur(s,z*9.7*G,1.5*G,2.1*G,.6*G,8.5*G); b.Muur(s,z*5.*G,1.4*G,3.4*G,8.6*G,14.5*G); b.Lamp(s-6.,z*10.2,1.6,1500.f,22.f,1.f,.66f,.62f); b.Vrij(s,z*10.7*G,5.,6.); }
    b.Doe("schelpbel",s-3.4,6.3,0.,180.,2.2); Schelpenmuziek(b);
}
void Krabbenbrug(Bouw& b)
{
    Laag(b,Krab); const double s=20.,G=1.18; Groot(b.Zet("Krab",s,0.,0.),G);
    for(double z:{-1.,1.}) {
        const int d=b.Los_(z<0.?"KrabDuimL":"KrabDuimR",s-12.2*G,z*9.6*G,5.7*G); b.p.duim[z<0.?0:1]=d; b.p.los[size_t(d)].maat=G; b.p.los[size_t(d)].Rust();
        b.Muur(s-12.8*G,z*9.3*G,3.4*G,1.7*G,2.6*G,7.4*G); b.Muur(s-6.*G,z*10.2*G,3.8*G,1.3*G,7.6*G,11.6*G);
        for(double y:{2.2,-1.3,-4.6}) b.Muur(s-y*G,z*12.9*G,.8*G,1.*G,-12.,9.5*G);
        b.Lamp(s-1.,z*4.6*G,7.2*G,900.f,16.f,1.f,.62f,.40f); b.Vrij(s,z*12.8*G,9.,3.);
    }
    b.Muur(s,0.,4.6*G,7.2*G,8.1*G,13.2*G); Ogen(b,s,-4.7*G,2.15*G,14.9*G,.95*G,"OoglidRood",180.,140.); Zandkasteel(b);
}
void Zeesterbrug(Bouw& b)
{
    double kant=1.; const double duik=Duikplek(b,kant); std::vector<Gat> open; if(duik>0.) open.push_back({duik-1.3,duik+1.3,kant}); Laag(b,Ster,open); if(duik>0.) Duikplank(b,duik,kant); const double s=11.,G=1.22; Groot(b.Zet("Zeester",s,0.,0.),G); b.p.zwaai=b.Los_("ZeesterArm",s,2.3*G,14.5*G); b.p.los.back().maat=G; b.p.los.back().Rust();
    for(double z:{-1.,1.}) { b.Muur(s,z*9.8*G,1.5*G,1.4*G,-12.,3.*G); b.Muur(s,z*8.4*G,1.6*G,1.5*G,3.*G,6.5*G); b.Muur(s,z*5.4*G,1.7*G,2.1*G,7.3*G,11.5*G); b.Lamp(s-4.5,z*7.,1.2,1300.f,20.f,1.f,.66f,.30f); b.Vrij(s,z*9.7*G,3.,3.); }
    b.Muur(s,0.,1.8*G,4.*G,9.8*G,17.4*G); b.Muur(s,0.,1.2*G,1.6*G,17.4*G,22.5*G);
    Ogen(b,s,-2.36*G,1.42*G,15.2*G,1.02*G,"OoglidOranje",180.,130.); Ogen(b,s,2.36*G,1.42*G,15.2*G,1.02*G,"OoglidOranje",0.,130.);
}
void Kwallenbrug(Bouw& b)
{
    Laag(b,Kwal,{},{},false); const Lijn& l=b.l; const int n=std::max(3,int(std::lround(l.L/18.))); constexpr const char* Soort3[3]={"KwalA","KwalB","KwalC"};
    for(int i=0;i<=n;i++) for(double z:{-1.,1.}) {
        const double s=std::clamp(l.L*i/n+(z>0.?4.5:-4.5),4.,l.L-4.); const int k=(i+(z>0.?1:0))%3;
        b.Zet("KwalPaal",s,z*(l.rand-.02),0.,z>0.?0.:180.); b.Zet(Soort3[k],s,z*(l.rand+.98),5.58); b.Muur(s,z*(l.rand+.02),.14,.14,-.6,5.);
        if((i+(z>0.?0:1))%2==0) b.Lamp(s,z*(l.rand+.4),4.2,1000.f,19.f,k==1?1.f:k==2?.5f:.72f,k==2?.8f:.55f,1.f);
    }
    // The great one floats over the road as if the air were the sea, on nothing at all (ropes only cut through his view), and breathes.
    const double s=18.; b.p.ballon=b.Los_("KwalGroot",s,0.,17.2);
    b.Lamp(s,0.,11.,2600.f,30.f,.86f,.60f,1.f); Springkwallen(b);
}
// The way of the ship: a path across the road through the deepest water there is, straight under the bridge itself. Looked up on the land as it is.
std::vector<Waypoint> Vaargeul(const Lijn& l,double ver,double& midden)
{
    constexpr double Dz=6.,Ds=3.; const int n=int(ver/Dz),m=int((l.L-68.)/Ds)+1; std::vector<Waypoint> uit; if(m<2) return uit;
    std::vector<std::vector<double>> kost(size_t(2*n+1),std::vector<double>(size_t(m),0.)); std::vector<std::vector<int>> van(size_t(2*n+1),std::vector<int>(size_t(m),0));
    const auto Diep=[&](double s,double z) { double top=-99.; for(double u:{-3.,0.,3.}) { const Waypoint q=l.Op(s+u,z); top=std::max(top,Terrain(q.x,q.y)); } const double tekort=std::max(0.,top+1.9); return tekort*tekort*6.; };
    for(int i=0;i<=2*n;i++) for(int j=0;j<m;j++) {
        const double eigen=Diep(34.+j*Ds,(i-n)*Dz); if(!i) { kost[0][size_t(j)]=eigen; continue; }
        const bool recht=std::abs((i-n)*Dz)<=12.; double best=1.e18; int wie=j;
        for(int k=std::max(0,j-3);k<=std::min(m-1,j+3);k++) { if(recht && k!=j) continue; const double c=kost[size_t(i-1)][size_t(k)]+.35*(k-j)*(k-j); if(c<best) { best=c; wie=k; } }
        kost[size_t(i)][size_t(j)]=best+eigen; van[size_t(i)][size_t(j)]=wie;
    }
    int j=0; for(int k=1;k<m;k++) if(kost.back()[size_t(k)]<kost.back()[size_t(j)]) j=k;
    std::vector<double> s(size_t(2*n+1)); for(int i=2*n;i>=0;i--) { s[size_t(i)]=34.+j*Ds; j=van[size_t(i)][size_t(j)]; }
    midden=s[size_t(n)];
    for(int keer=0;keer<4;keer++) { auto r=s; for(int i=1;i<2*n;i++) if(std::abs((i-n)*Dz)>12.) r[size_t(i)]=(s[size_t(i-1)]+2.*s[size_t(i)]+s[size_t(i+1)])*.25; s=r; }
    for(int i=0;i<2*n;i++) for(int k=0;k<2;k++) uit.push_back(l.Op(Meng(s[size_t(i)],s[size_t(i+1)],k*.5),(i-n+k*.5)*Dz));
    uit.push_back(l.Op(s.back(),ver)); for(Waypoint& w:uit) w.z=0.;
    return uit;
}
// The drawbridge in a bridge of style `w`: two leaves of 7.5 m, where the water under the road is deep enough for the ship.
void Ophaalbrug(Bouw& b,const Stijl& w)
{
    const Lijn& l=b.l; Plan& p=b.p; Klapbrug& k=p.klapbrug; for(size_t i=0;i<p.lijn.size();i++) if(&p.lijn[i]==&l) k.lijn=int(i);
    k.geul=Vaargeul(l,96.,k.s); if(k.geul.empty()) { Laag(b,w); return; }
    const double M=k.s,O=k.open,Rij=l.rand,B=k.boom; Laag(b,w,{{M-O,M+O,1.},{M-O,M+O,-1.}},{{M-O,M+O,0.}}); p.gat.push_back({l.span->way,l.span->from+M-O,l.span->from+M+O});
    // The railings of the leaves go up with them: when it is open, masts and low flyers get through where one sees nothing.
    k.muurRand=int(p.muur.size()); for(double z:{-1.,1.}) b.Leuning(M-O,M+O,z*(l.rand-.26),1.35,.12,-.7); k.randen=int(p.muur.size())-k.muurRand;
    // The two leaves, each with its pier, and the barriers with their lights.
    for(int i=0;i<2;i++) {
        const double e=i?1.:-1.,s=M+e*O,t=M+e*B; k.klap[i]=b.Los_("Klap",s,0.,0.,i?180.:0.); { Los& q=p.los.back(); q.pitch=(i?-1.:1.)*l.Helling(s); q.Rust(); } b.Zet("KlapHuis",s,0.,0.,i?180.:0.);
        for(double z:{-1.,1.}) { b.Muur(s+e*.95,z*(Rij+.95),1.15,.95,-9.,-.1); for(double u:{.15,1.75}) for(double v:{.35,1.55}) b.Muur(s+e*u,z*(Rij+v),.14,.14,-.2,3.4); }
        for(int j=0;j<2;j++) { const double z=j?1.:-1.; const int n=i*2+j; b.Zet("SlagboomPaal",t,z*(Rij-.45),.14,i?180.:0.); b.Muur(t,z*(Rij-.45),.3,.35,-.2,3.); k.slag[n]=b.Los_("Slagboom",t,z*(Rij-.45),1.16,j?180.:0.); k.licht[n]=b.Los_("SlagLicht",t,z*(Rij-.45),.14); }
        k.muurBoom[i]=int(p.muur.size()); b.Muur(t,0.,.12,Rij-.5,-1000.,-999.); k.muurKlap[i]=int(p.muur.size()); b.Muur(s+e*.1,0.,.18,Rij,-1000.,-999.);
        // Its lever: on the side where one drives, so that two can stand there at the same time.
        const double h=M+e*(O+3.6),z=e*(Rij-.54); b.Zet("Hendel",h,z,.10,i?0.:180.); b.Muur(h,z,.5,.35,-.2,1.); k.arm[i]=b.Los_("HendelArm",h,z,.92,i?0.:180.); b.Doe(i?"klaphendel_b":"klaphendel_a",h,z-e*1.05,0.,e*90.,1.6);
        b.Lamp(h,z-e*.4,2.8,700.f,12.f);
    }
    // The gate of the traffic lies aslant over the road: so both directions stop some 25 metres before the middle, each on its own side.
    { const Waypoint v=l.Op(M); p.poort.push_back({v.x,v.y,l.Koers(M)/Graad-std::asin(.3),9.}); }
    if(!k.geul.empty()) {
        for(size_t i=1;i<k.geul.size();i++) k.langs+=std::hypot(k.geul[i].x-k.geul[i-1].x,k.geul[i].y-k.geul[i-1].y);
        Los q; q.mesh="Zeilschip"; q.x=k.geul.front().x; q.y=k.geul.front().y; q.Rust(); k.schip=int(p.los.size()); p.los.push_back(q);
        // Where it is, it is solid: boxes along its whole way, of which only those under it count.
        k.muurSchip=int(p.muur.size()); for(size_t i=0;i+1<k.geul.size();i++) { const Waypoint &a=k.geul[i],&c=k.geul[i+1]; Block t{(a.x+c.x)*.5,(a.y+c.y)*.5,std::hypot(c.x-a.x,c.y-a.y)*.5+.05,2.2,-999.,-1000.}; t.turn=std::atan2(c.y-a.y,c.x-a.x); p.muur.push_back(t); k.schepen++; }
    }
    k.aan=true;
}
void Palmenbrug(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; Laag(b,Palm);
    // The gate with the parrot.
    { const double s=7.,G=1.2,Z=11.05; Groot(b.Zet("Palmpoort",s,0.,0.),G);
      for(double z:{-1.,1.}) { b.Muur(s,z*8.*G,1.35*G,1.25*G,-2.,13.*G); b.Muur(s-.6*G,z*11.2*G,.7*G,.9*G,-7.,7.*G); b.Muur(s+2.2*G,z*10.7*G,.6*G,.6*G,-7.,5.5*G); b.Lamp(s,z*5.,7.4,900.f,17.f,1.f,.76f,.42f); b.Vrij(s,z*11.*G,5.,4.); }
      b.Muur(s,0.,.6*G,8.*G,7.2*G,9.3*G); b.Muur(s,0.,1.2*G,1.5*G,9.3*G,14.6*G);
      Stuk& q=b.Zet("Papegaai",s,0.,Z,180.); Groot(q,G); Papegaai& a=p.papegaai; a.x=q.x; a.y=q.y;
      a.kop=b.Los_("PapegaaiKop",s-.15*G,0.,Z+3.75*G,180.); b.p.los.back().maat=G; b.p.los.back().Rust();
      for(int i=0;i<2;i++) { a.vleugel[i]=b.Los_(i?"PapegaaiVleugelR":"PapegaaiVleugelL",s,(i?-1.:1.)*1.22*G,Z+3.05*G,180.); b.p.los.back().maat=G; b.p.los.back().Rust(); }
      Kijk o; o.ouder=a.kop; o.kijkt=180.; o.bereik=140.; for(int i=0;i<2;i++) { o.oog[i]=b.Los_("Oog",s,0.,0.); o.lid[i]=b.Los_("OoglidRood",s,0.,0.); for(int j:{o.oog[i],o.lid[i]}) { p.los[size_t(j)].maat=.33*G; p.los[size_t(j)].Rust(); } o.plek[i]={.86*G,(i?.92:-.92)*G,.80*G}; } p.kijk.push_back(o); }
    (void)l;
}
void Schildpadbrug(Bouw& b)
{
    // Where: the deck just so high that its back carries it, deep enough, and well away from the railway that goes under the bridge.
    const Lijn& l=b.l; double M=l.L*.3,beste=1.e9; for(double s=52.;s<l.L-52.;s+=2.) { const Waypoint w=l.Op(s); const double f=std::abs(w.z-8.6)+.12*std::max(0.,Terrain(w.x,w.y)+2.6)*10.+.004*s; if(f<beste && b.Spoorvrij(s,0.,48.)) { beste=f; M=s; } }
    Laag(b,Schild,{{M-4.4,M+4.4,1.},{M-4.4,M+4.4,-1.}},{{M-18.,M+18.,0.}});
    b.Rij("DekSchild",M-18.,M+18.,6.);
    // It lies across the road and looks to the side of the sun: along its own x to the right of the road. Its measures are in the water, not on the deck.
    const Waypoint m=l.Op(M); const double kijkt=l.Koers(M)+90.,c=std::cos(kijkt/Graad),t=std::sin(kijkt/Graad); Schildpad& d=b.p.schildpad; d.x=m.x; d.y=m.y; d.yaw=kijkt;
    b.p.stuk.push_back({"Schildpad",m.x,m.y,0.,kijkt});
    const auto Aan=[&](const char* mesh,double u,double v,double z) { Los q; q.mesh=mesh; q.x=m.x+c*u-t*v; q.y=m.y+t*u+c*v; q.z=z; q.yaw=kijkt; q.Rust(); b.p.los.push_back(q); return int(b.p.los.size())-1; };
    d.kop=Aan("SchildpadKop",17.,0.,1.); d.vin[0]=Aan("SchildpadVinL",11.5,-12.5,-.7); d.vin[1]=Aan("SchildpadVinR",11.5,12.5,-.7); d.vin[2]=Aan("SchildpadPootL",-13.5,-11.,-1.); d.vin[3]=Aan("SchildpadPootR",-13.5,11.,-1.);
    Kijk k; k.ouder=d.kop; k.kijkt=0.; k.bereik=160.; for(int i=0;i<2;i++) { k.oog[i]=Aan("Oog",0.,0.,0.); k.lid[i]=Aan("OoglidGroen",0.,0.,0.); for(int j:{k.oog[i],k.lid[i]}) { b.p.los[size_t(j)].maat=.98; b.p.los[size_t(j)].Rust(); } k.plek[i]={12.15,i?2.45:-2.45,10.05}; } b.p.kijk.push_back(k);
    // Its back is a hill to climb: low steps under his feet, up to just under the deck.
    constexpr double Vak=2.4; for(double u=-20.4;u<=20.4;u+=Vak) for(double v=-16.8;v<=16.8;v+=Vak) {
        const double f=std::hypot(u/21.5,v/17.5); if(f>.985) continue; const double hoog=std::min(-.9+7.3*std::pow(std::max(0.,1.-std::pow(f,2.5)),.62)+.45,m.z-.72); if(hoog<-.6) continue;
        Block q{m.x+c*u-t*v,m.y+t*u+c*v,Vak*.5+.01,Vak*.5+.01,hoog,-5.,true}; q.turn=kijkt/Graad; b.p.muur.push_back(q); }
    for(double z:{-1.,1.}) for(int i=0;i<6;i++) { const double s=M-4.+i*1.6; b.Zet("Paaltje",s,z*(l.rand-.45),.12); b.Muur(s,z*(l.rand-.45),.16,.16,-.2,1.05); }
    { const double u=25.,x=m.x+c*u,y=m.y+t*u; b.p.licht.push_back({x+c*9.,y+t*9.,7.,.9f,.95f,.6f,2200.f,26.f,false,true}); b.Richt(Waypoint{m.x+c*21.,m.y+t*21.,3.}); }
    Schildpadjes(b);
}
void Dolfijnenbrug(Bouw& b)
{
    Ophaalbrug(b,Dolf); const Lijn& l=b.l;
    for(double e:{0.,1.}) for(double z:{-1.,1.}) {
        const double s=e>0.?l.L-3.:3.,uit=l.rand+5.4; const Waypoint w=l.Op(s,z*uit); const double voet=std::max(-.2,std::min(Terrain(w.x,w.y),w.z))-w.z; Stuk& g=b.Zet("Golfvoet",s,z*uit,voet,z*-90.); g.sx=g.sy=g.sz=1.25;
        Stuk& d=b.Zet("Dolfijn",s,z*(l.rand+2.6),6.7,z*-90.); d.sx=d.sy=d.sz=2.1; d.pitch=24.; b.Muur(s,z*uit,2.,4.9,-9.,voet+4.4); b.Vrij(s,z*uit,3.,5.); b.Lamp(s,z*(l.rand+.2),1.3,1200.f,18.f,.55f,.85f,1.f);
    }
    for(int i=0;i<4;i++) { const Waypoint w=l.Op(l.L*(.2+.2*i),(i%2?1.:-1.)*(l.rand+4.)); Los q; q.mesh="Dolfijn"; q.x=w.x; q.y=w.y; q.z=-2.2; q.maat=1.2; q.weg=true; q.Rust(); b.p.dolfijn[i]=int(b.p.los.size()); b.p.los.push_back(q); }
}
void Raketbrug(Bouw& b)
{
    Laag(b,Raket); const Lijn& l=b.l;
    // Where a train passes close under it the deck has no beams: that leaves it a quarter of a metre more.
    for(Stuk& q:b.p.stuk) { double rs=0.,zij=0.,rail=0.; if(!std::strcmp(q.mesh,"DekRaket") && RailNear(q.x,q.y,l.rand+6.,rs,zij,rail) && q.z>rail && q.z-rail<7.) q.mesh="DekRaketDun"; }
    for(Block& q:b.p.muur) { double rs=0.,zij=0.,rail=0.; if(RailNear(q.x,q.y,4.,rs,zij,rail) && q.low>rail+4. && q.low<rail+6.) q.low+=.40; }      // and its railing does not hang down there
    constexpr const char* Cijfers[5]={"Cijfer5","Cijfer4","Cijfer3","Cijfer2","Cijfer1"};
    for(int i=0;i<5;i++) { const double s=l.L*(.10+.18*i),G=1.22; Groot(b.Zet("Aftelpoort",s,0.,0.),G); b.p.cijfer[i]=b.Los_(Cijfers[i],s,0.,7.45*G); b.p.los.back().maat=G; b.p.los.back().Rust(); for(double z:{-1.,1.}) b.Muur(s,z*6.15*G,.62*G,.62*G,-.9,7.4*G); b.Muur(s,0.,.4*G,5.8*G,5.4*G,9.5*G); b.Lamp(s,0.,5.1*G,900.f,16.f,1.f,.85f,.6f); }
    Raketkijker(b);
}

// ---- The Wadweg: low over the mud. The tide comes in while he looks: boats float up, seals swim, a film of water stands on the road.
void Wadweg(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; const double L=l.L; Wad& w=p.wad; const double M=L*.47,Hut[2]={L*.27,L*.68};
    { const size_t van=p.stuk.size(); b.Rij("WadDek",0.,L,6.); constexpr const char* Dek3[3]={"WadDek","WadDek2","WadDek3"}; for(size_t i=van;i<p.stuk.size();i++) p.stuk[i].mesh=Dek3[(i*i+i/3)%3]; }
    p.gat.push_back({l.span->way,l.span->from,l.span->to});      // planks instead of asphalt
    const int n=int(std::lround(L/6.)); for(int i=1;i<n;i++) { const double s=L*i/n; const Waypoint m=l.Op(s); const double bed=Terrain(m.x,m.y),diep=m.z-bed; if(diep<.7) continue; Stuk& q=b.Zet("WadJuk",s,0.,0.); q.sz=std::max(1.,(diep+1.3)/3.6); }
    for(int i=0;i<n;i++) for(double z:{-1.,1.}) b.Muur(L*(i+.5)/n,z*(l.rand+.22),.15,.15,-1.6,2.);
    const double K=l.rand-.24;
    // The kerb keeps wheels on the road; he steps over it. Open at the stairs and at the place to stop.
    b.Leuning(0.,Hut[1]-1.,-K,.5,.16,-.5); b.Leuning(Hut[1]+1.,L,-K,.5,.16,-.5); b.Leuning(0.,Hut[0]-1.,K,.5,.16,-.5); b.Leuning(Hut[0]+1.,M-8.3,K,.5,.16,-.5); b.Leuning(M+8.3,L,K,.5,.16,-.5);
    for(int i=0;i<2;i++) {
        const double s=Hut[i],k=i?-1.:1.,r=l.rand; b.Zet("WadHut",s,k*r,0.,i?180.:0.); const Waypoint a=l.Op(s,k*(r-.1),.05),e=l.Op(s,k*(r+4.75),3.); p.trap.push_back({a.x,a.y,a.z,e.x,e.y,e.z,.92,.3});
        b.Muur(s,k*(r+7.5),3.4,2.9,2.7,3.,0.,true);
        for(double u:{-3.3,3.3}) b.Muur(s+u,k*(r+7.5),.1,2.85,2.8,4.15);
        b.Muur(s,k*(r+10.3),3.35,.1,2.8,4.15); for(double u:{-2.1,2.1}) b.Muur(s+u,k*(r+4.7),1.18,.1,2.8,4.15);
        for(double u:{-.92,.92}) for(int j=0;j<4;j++) b.Muur(s+u,k*(r+.55+j*1.17),.06,.6,-.4+j*.73,1.2+j*.73+.36);
        b.Muur(s,k*(r+7.),1.96,.1,3.,5.3); for(double u:{-1.92,1.92}) b.Muur(s+u,k*(r+7.85),.1,.95,3.,5.3); b.Muur(s,k*(r+7.85),2.2,1.3,5.25,6.1);
        for(double u:{-3.15,3.15}) for(double v:{5.,10.}) b.Muur(s+u,k*(r+v),.26,.26,-4.4,2.8);
        { const Waypoint q=l.Op(s+k*3.,k*(r+10.),8.); Los v; v.mesh="Wimpel"; v.x=q.x; v.y=q.y; v.z=q.z-.35; v.yaw=60.; v.Rust(); p.los.push_back(v); }
        b.Lamp(s,k*(r+7.85),5.05,700.f,12.f); b.Zet("Kijker",s-2.4,k*(r+5.6),3.,i?-60.:60.); b.Doe("telescoop",s-2.85,k*(r+5.6)-(i?-.78:.78),3.,i?-60.:60.,1.2); b.Muur(s-2.4,k*(r+5.6),.28,.28,2.9,4.2);
    }
    // The place to stop, with the bell for two.
    { const double r=l.rand; b.Zet("WadPlein",M,r-.05,0.); b.Muur(M,r+3.65,8.5,3.7,-.12,.10,0.,true); for(double u:{-8.35,8.35}) b.Muur(M+u,r+3.8,.1,3.45,-.1,1.2); b.Muur(M,r+7.2,8.4,.1,-.1,1.2);
      for(double u:{-5.6,5.6}) b.Muur(M+u,r+5.95,1.15,.34,.1,.6);
      b.Zet("WadBel",M,r+4.6,.10); for(double u:{-1.15,1.15}) b.Muur(M+u,r+4.6,.14,.5,.1,2.9);
      w.klok=b.Los_("KlokWad",M,r+4.6,2.62); for(int i=0;i<2;i++) { const double u=i?.8:-.8; w.touw[i]=b.Los_("Koord",M+u,r+4.6,2.72); p.los[size_t(w.touw[i])].lz=1.7; b.Doe(i?"wadbel_b":"wadbel_a",M+u*1.1,r+3.7,.10,90.,1.3); } b.Lamp(M,r+4.6,3.4,900.f,14.f); }
    // Storm lanterns along the road.
    for(int i=0;i<=11;i++) { const double s=L*(i+.5)/12.,k=i%2?1.:-1.; if((k>0. && (std::abs(s-M)<9.5 || std::abs(s-Hut[0])<4.)) || (k<0. && std::abs(s-Hut[1])<4.)) continue; b.Zet("WadLamp",s,k*(l.rand+.42),0.,k>0.?0.:180.); b.Muur(s,k*(l.rand+.42),.12,.12,-1.6,2.8); b.Lamp(s,k*(l.rand-.3),2.2,820.f,17.f,1.f,.76f,.44f); }
    // What lies on the mud: looked up on the land itself, so that it always lies on it and never in a channel.
    const auto Bed=[&](double s,double z) { const Waypoint q=l.Op(s,z); return Terrain(q.x,q.y); };
    const auto Plek=[&](double s0,double z0,double van,double tot,double& s,double& z) {      // the best place near there: as high as the mud gets, below the flood
        double best=1.e9; for(int i=-6;i<=6;i++) for(int j=-6;j<=6;j++) { const double u=s0+i*4.,v=z0+j*2.5; if(std::abs(v)<l.rand+9.) continue; const double h=Bed(u,v); if(h<van || h>tot) continue; const double d=std::abs(h-(van+tot)*.5)*3.+std::hypot(u-s0,v-z0)*.05; if(d<best) { best=d; s=u; z=v; } } return best<1.e8; };
    constexpr struct { const char* mesh; double s,z,draai,kant; } Boten[3]={{"BootA",.36,-27.,38.,1.},{"BootB",.55,30.,205.,-1.},{"BootC",.80,25.,-20.,1.}};
    for(int i=0;i<3;i++) { double s=0.,z=0.; if(!Plek(L*Boten[i].s,Boten[i].z,-.75,.6,s,z)) continue; const int q=b.Los_(Boten[i].mesh,s,z,0.,Boten[i].draai); Los& t=p.los[size_t(q)]; t.z=Bed(s,z)-.12; t.roll=Boten[i].kant*9.; t.Rust(); w.boot[i]=q; }
    { double s=0.,z=0.; if(Plek(M+6.,31.,-.35,.9,s,z)) for(int i=0;i<6;i++) { const double u=s+(i%3-1)*3.1+(i/3)*1.3,v=z+(i/3)*2.7-1.; const int q=b.Los_("Zeehond",u,v,0.,40.+i*67.),k=b.Los_("ZeehondKop",u,v,0.,200.+i*50.); Los& t=p.los[size_t(q)]; t.z=std::max(Bed(u,v),-.12); t.maat=.92+.09*(i%4); t.Rust(); p.los[size_t(k)].weg=true; w.zeehond[i]=q; w.zeekop[i]=k; } }
    for(int g=0;g<3;g++) { double s=0.,z=0.; if(!Plek(L*(.2+.27*g),g%2?24.:-22.,-.3,.7,s,z)) continue; for(int i=0;i<7;i++) { const double u=s+3.*std::sin(i*2.4)*(1.+i*.12),v=z+3.*std::cos(i*2.4)*(1.+i*.12); const int q=b.Los_("Scholekster",u,v,0.,i*77.),k=b.Los_("ScholeksterVlucht",u,v,0.); Los& t=p.los[size_t(q)]; t.z=std::max(Bed(u,v),-.04); t.maat=1.35; t.Rust(); Los& f=p.los[size_t(k)]; f.maat=1.35; f.weg=true; f.z=t.z; f.Rust(); w.vogel[g*7+i]=q; w.vlucht[g*7+i]=k; } }
    for(double u:{.12,.90}) { double s=0.,z=0.; if(Plek(L*u,u<.5?38.:-36.,-1.6,.3,s,z)) { Stuk& q=b.Zet("Baken",s,z,0.); q.z=Bed(s,z); const Waypoint m=l.Op(s,z); Block t{m.x,m.y,1.2,1.2,q.z+7.,q.z-3.}; p.muur.push_back(t); } }
    for(int i=0;i<22;i++) for(double k:{-1.,1.}) { const double s=L*(i+.5)/22.+(k>0.?4.:-4.),z=k*(15.+2.*std::sin(i*1.7)); const double h=Bed(s,z); if(h<-1.5 || h>.6) continue; Stuk& q=b.Zet("Prik",s,z,0.,i*61.); q.z=h; q.pitch=5.*std::sin(i*2.3); q.ver=380.f; }
    // The flood: a sheet of water whose rim lies lower, and swimming water on both sides of the road.
    { const Waypoint m=l.Op(L*.5); Los t; t.mesh="Tij"; t.x=m.x; t.y=m.y; t.z=-1.; t.yaw=l.Koers(L*.5); t.weg=true; t.Rust(); w.water=int(p.los.size()); p.los.push_back(t); }
    for(int i=0;i<8;i++) { const Waypoint m=l.Op(L*(i+.5)/8.); for(double k:{-1.,1.}) p.bekken.push_back({m.x+k*(l.rand+.9+46.),m.y,46.,L/16.+.2,-9.,0.,true}); }
    w.aan=true;
}

// ---- The tunnels. The hole itself belongs to the land (shape::Halls): half the road + 1.7 wide, 7.2 high. Here stand the fronts, the lining, the lamps.
// A front carries a flat floor of six metres, and its wall stands at the far end of that. Where the road goes down into the hill the front stands as deep as the road lies there:
// at the height of the mouth its floor stood across the road as a sill (60 cm in the Dassentunnel, 46 in the Havikstunnel).
double Zakt(const Lijn& l,int e) { const double in=e?l.L-5.6:5.6; return std::max(0.,l.Op(e?l.L:0.).z-l.Op(in).z); }
void Tunnel(Bouw& b,const char* begin,const char* eind,double top=12.4)
{
    b.tunnel=true; const Lijn& l=b.l; const double L=l.L,H=l.weg->half+1.7,W=H+11.;
    for(int e=0;e<2;e++) {
        const double s=e?L:0.,in=e?-1.:1.; const double zakt=Zakt(l,e); b.Zet(e?eind:begin,s,0.,-zakt,e?180.:0.);
        // The wing beside the opening: short where the railway comes past, with a shoulder of rock behind it (the same shapes as the model).
        const bool smal=!e && !std::strcmp(begin,"BergPoortSmal"); for(double z:{-1.,1.}) { const double breed=smal && z>0.?4.6:W-H; b.Muur(s+in*8.1,z*(H+.15+breed*.5),2.6,breed*.5,-7.,top-1.); }
        if(smal) { b.Muur(13.4,11.2,2.8,2.0,-7.,8.6); b.Muur(18.2,11.4,2.2,2.2,-5.,8.6); b.Muur(22.8,11.0,2.6,1.8,-3.,8.); }
        b.Muur(s+in*8.1,0.,2.6,H+.3,7.3,top); b.Vrij(s+in*8.,0.,14.,H+9.);
        if(!std::strcmp(e?eind:begin,"DasPoort")) for(double z:{-1.,1.}) { b.Muur(s+in*3.,z*12.1,2.8,1.7,-3.,6.); b.Muur(s-in*1.6,z*11.2,2.3,2.2,-3.,1.9-zakt); }      // the arms and the paws of the badger
        for(double z:{-1.,1.}) { b.Schijn(s-in*5.,z*(H+.6),3.4,1500.f,20.f,1.f,.80f,.55f); b.Richt(s+in*1.5,z*3.,9.6); }
    }
}
void Bergtunnel(Bouw& b)
{
    const double L=b.l.L,H=b.l.weg->half+1.7; double rs=0.,rz=0.,rail=0.; const Waypoint vleugel=b.l.Op(8.1,H+8.); Tunnel(b,RailNear(vleugel.x,vleugel.y,8.,rs,rz,rail)?"BergPoortSmal":"BergPoort","BergPoort"); b.Ringen("BergRing",5.6,L-5.6,10.,H);
    // Crystals on the walls, one side after the other: blue at the ends, violet towards the middle, and one green place right in the heart.
    const int n=int((L-24.)/11.); for(int i=0;i<=n;i++) {
        const double s=12.+(L-24.)*i/n,z=i%2?1.:-1.,m=std::abs(double(i)/n-.5)*2.; const int k=m<.16?2:m<.58?1:0; constexpr const char* Naam[3]={"KristalBlauw","KristalPaars","KristalGroen"}; constexpr float Kleur[3][3]={{.50f,.80f,1.f},{.66f,.52f,1.f},{.45f,1.f,.78f}};
        Stuk& q=b.Zet(Naam[k],s,z*(H-.15),1.5+1.6*((i*7)%5)/4.,z>0.?180.:0.); q.sx=q.sy=q.sz=.85+.12*((i*3)%4); b.Lamp(s,z*(H-1.9),3.4,1400.f,16.f,Kleur[k][0],Kleur[k][1],Kleur[k][2]); b.Richt(s,z*-H*.7,5.2);
    }
}
constexpr const char* Slagen[8]={"Vlieg0","Vlieg1","Vlieg2","Vlieg3","Vlieg4","Vlieg5","Vlieg6","Vlieg7"};
void Havikstunnel(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; const double L=l.L,H=l.weg->half+1.7; Tunnel(b,"HavikPoort","HavikPoort",14.); b.Rij("HavikRing",5.6,L-5.6,5.);
    // A hawk over both mouths that turns its head to him.
    for(int e=0;e<2;e++) { p.tunnels.havik[e]=b.Los_("HavikKop",e?L+3.2:-3.2+7.6-.0,0.,12.2,e?0.:180.); Los& q=p.los.back(); const Waypoint w=l.Op(e?L-4.4:4.4,0.,12.4); q.x=w.x; q.y=w.y; q.z=w.z; q.Rust();
        Kijk k; k.ouder=p.tunnels.havik[e]; k.bereik=120.; for(int i=0;i<2;i++) { k.oog[i]=b.Los_("Oog",e?L:0.,0.,12.); k.lid[i]=b.Los_("OoglidOranje",e?L:0.,0.,12.); for(int j:{k.oog[i],k.lid[i]}) { p.los[size_t(j)].maat=.40; p.los[size_t(j)].Rust(); } k.plek[i]={1.12,i?.78:-.78,.92}; } p.kijk.push_back(k); }
    // Birds painted on the walls, all in the same flight: and one on either side that leaves its place and flies along with him.
    for(int i=0;i<int((L-30.)/9.);i++) for(double z:{-1.,1.}) { if((i+(z>0.?1:0))%3==0) continue; const double s=15.+i*9.; Stuk& q=b.Zet(Slagen[(i*3)%8],s,z*(H-.02),4.0+.75*std::sin(i*1.3+z),z>0.?180.:0.); q.sx=q.sy=q.sz=.50+.10*((i*5)%3); q.ver=160.f; }
    for(int i=0;i<2;i++) for(int f=0;f<8;f++) { const int q=b.Los_(Slagen[f],8.,(i?1.:-1.)*(H-.10),3.1,i?180.:0.); if(!f) p.tunnels.vogel[i]=q; p.los.back().weg=true; p.los.back().Rust(); }
    b.Licht_(10.,L-10.,12.,H-.9,2.6,2400.f,1.f,.84f,.60f,H,4.6);
}
void Trollentunnel(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; const double L=l.L,H=l.weg->half+1.7,M=L*.5; Tunnel(b,"TrolPoort","TrolPoort",18.);
    b.Ringen("TrolRing",5.6,M-31.,10.,H); b.Ringen("TrolRing",M+31.,L-5.6,10.,H);
    // The face at both ends looks at who comes.
    for(int e=0;e<2;e++) { const double s=e?L:0.,uit=e?1.:-1.; Ogen(b,s,uit*-4.0,3.7,14.5,1.75,"OoglidGroen",e?0.:180.,150.); }
    // Lamps: the lantern of every second post, one side after the other, and mushrooms that glow in between.
    for(int i=0;i<int((L-20.)/10.);i++) { const double s=10.6+i*10.; if(std::abs(s-M)<33.) continue; const double z=i%2?1.:-1.; if(i%2==0) { const double q=z*(i%4?1.:-1.); b.Lamp(s,q*(H-1.4),3.6,1500.f,17.f,1.f,.66f,.34f); b.Richt(s,-q*H*.7,4.2); }
        if(i%3==1) { Stuk& q=b.Zet(i%2?"PadBlauw":"PadGroen",s+5.,z*(H-.95),.20,i*77.); q.sx=q.sy=q.sz=.8+.1*(i%4); q.ver=170.f; if(i%6==1) { b.Lamp(s+5.,z*(H-1.6),1.4,190.f,9.f,i%2?.45f:.70f,.95f,i%2?1.f:.45f); b.Richt(s+5.,z*(H-.4),4.8); } } }
    // The hall with the troll. He sits beyond the fence, asleep, until somebody sounds a horn.
    Tunnels& t=p.tunnels; t.hal=M; { Stuk& q=b.Zet("TrolHal",M,0.,0.); q.pitch=l.Helling(M); }
    b.Zet("Trol",M+3.,14.6,-.2,-90.); t.trolkop=b.Los_("TrolKop",M+3.,14.6+1.0,7.9,-90.); { Kijk k; k.ouder=t.trolkop; k.bereik=90.; for(int i=0;i<2;i++) { k.oog[i]=b.Los_("Oog",M,14.,8.); k.lid[i]=b.Los_("OoglidGroen",M,14.,8.); for(int j:{k.oog[i],k.lid[i]}) { p.los[size_t(j)].maat=.62; p.los[size_t(j)].Rust(); } k.plek[i]={2.72,i?1.15:-1.15,2.95}; } t.trolkijk=int(p.kijk.size()); p.kijk.push_back(k); }
    t.vuur=l.Op(M-9.,12.2,.5); b.Lamp(M-9.,11.4,2.2,4200.f,34.f,1.f,.55f,.22f); b.Richt(M+3.,14.,7.5); b.Schijn(M-1.,3.5,9.5,3000.f,32.f,1.f,.80f,.54f); b.Richt(M+3.,14.6,6.); b.Schijn(M+9.,-8.,3.,2400.f,30.f,.45f,.85f,1.f); b.Richt(M+20.,-18.,7.); b.Schijn(M-9.,-8.,3.,2100.f,30.f,.62f,1.f,.55f); b.Richt(M-20.,-18.,7.);
    for(int i=0;i<9;i++) { const double z=i%3?-1.:1.,s=M-24.+i*6.1; if(z>0. && std::abs(s-M)<13.) continue; Stuk& q=b.Zet(i%2?"PadBlauw":"PadGroen",s,z*(11.+2.*(i%3)),-.25,i*50.); q.sx=q.sy=q.sz=1.6+.35*(i%3); }
}
void Walvistunnel(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; const double L=l.L,M=L*.5,Z=75.; Tunnel(b,"WalvisPoort","StaartPoort",18.);
    b.Rij("WalvisRing",5.6,M-Z,5.); b.Rij("GlasRing",M-Z,M+Z,5.); b.Rij("WalvisRing",M+Z,L-5.6,5.);
    Ogen(b,0.,.85,9.3,9.3,1.0,"OoglidBlauw",180.,140.);
    for(int k=0;k<2;k++) { const double van=k?M+Z:5.6,tot=k?L-5.6:M-Z; b.Licht_(van+4.,tot-4.,12.,l.weg->half+.8,2.6,2200.f,.62f,.86f,1.f,l.weg->half+1.7,4.6); }
    // The sea behind the glass, lit from above; what swims there moves in the step.
    Tunnels& t=p.tunnels; t.zee=M; { Stuk& q=b.Zet("ZeeHal",M,0.,0.); q.pitch=l.Helling(M); }
    for(double s:{-48.,-16.,16.,48.}) b.Schijn(M+s,s>0.?-16.:16.,19.,5200.f,46.f,.45f,.82f,1.f);
    for(double s:{-60.,-30.,0.,30.,60.}) b.Schijn(M+s,0.,6.4,500.f,13.f,.60f,.90f,1.f);
    const auto Zwem=[&](const char* m,double maat) { const int q=b.Los_(m,M,20.,12.); p.los.back().maat=maat; p.los.back().Rust(); return q; };
    t.walvis[0]=Zwem("WalvisBlauw",1.); t.walvis[1]=Zwem("WalvisBlauw",.42); t.walvis[2]=Zwem("WalvisGrijs",.86); t.school[0]=Zwem("SchoolGeel",1.); t.school[1]=Zwem("SchoolZilver",1.1); t.school[2]=Zwem("SchoolZilver",.9); t.school[3]=Zwem("SchoolGeel",.8); t.rog=Zwem("Rog",1.);
}

// The burrow of the badgers: six windows with a room, a head in five of them that follows him (one sleeps), and a great badger over both mouths.
void Dassentunnel(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; const double L=l.L,H=l.weg->half+1.7; Tunnel(b,"DasPoort","DasPoort",13.); b.Ringen("DasRing",5.6,L-5.6,10.,H); { const int n=std::max(1,int(std::lround((L-11.2)/10.))); for(int i=0;i<n;i++) { const double s=5.6+(L-11.2)*(i+.5)/n,z=i%2?1.:-1.; b.Lamp(s,z*(H-1.4),3.6,1700.f,17.f,1.f,.76f,.46f); b.Richt(s,-z*H*.7,4.2); } }
    for(int e=0;e<2;e++) {
        const double s=e?L+2.6:-2.6,uit=e?1.:-1.; const int kop=b.Los_("DasKop",s+uit*-3.8,0.,11.6-Zakt(l,e),e?0.:180.); p.loer.push_back({kop,38.,false,false});
        Kijk k; k.ouder=kop; k.bereik=150.; for(int i=0;i<2;i++) { k.oog[i]=b.Los_("Oog",s,0.,12.); k.lid[i]=b.Los_("OoglidZwart",s,0.,12.); for(int j:{k.oog[i],k.lid[i]}) { p.los[size_t(j)].maat=.58; p.los[size_t(j)].Rust(); } k.plek[i]={3.02,i?1.32:-1.32,2.26}; } p.kijk.push_back(k);
        b.Schijn(s+uit*5.,0.,14.6,2400.f,44.f,1.f,.90f,.66f); b.Richt(s-uit*3.,0.,12.6); for(double z:{-1.,1.}) b.Muur(s+uit*3.4,z*11.2,3.4,2.3,-3.,4.6);
    }
    constexpr const char* Kamer[6]={"DasRaam0","DasRaam1","DasRaam2","DasRaam3","DasRaam4","DasRaam5"}; constexpr double Plek[6][3]={{0.,0.,0.},{.42,.0,.98},{-.10,.0,1.12},{-.22,.0,.90},{.46,.0,.90},{-.72,.06,.76}};      // where the head sits in its room; 0: asleep
    const int n=std::max(1,int((L-30.)/16.)); for(int i=0;i<=n;i++) {
        const double s=15.+(L-30.)*i/n,z=i%2?1.:-1.; const int k=i%6; const double op=2.45; b.Zet(Kamer[k],s,z*(H+.05),op,z>0.?0.:180.); b.Muur(s,z*(H-.45),1.55,.52,-.4,4.2); b.Schijn(s,z*(H-3.),3.3,240.f,11.f,1.f,.84f,.58f); b.Richt(s,z*H,2.6);
        if(k) { const int q=b.Los_("DasKopje",s+z*Plek[k][0],z*(H+.05-.42+Plek[k][1]),op-.86+Plek[k][2]-.02,z*-90.); p.los.back().maat=k==5?.95:1.12; p.los.back().ver=140.f; p.los.back().Rust(); p.loer.push_back({q,70.,true,false}); }
    }
}

// ---- The Deltaboog: a white arch of two ribs. In the gutter of a rib a glass ball rolls up, or a stair climbs with a slide beside it; on top a bell.
constexpr double BoogHalf=120.,BoogHoog=46.,BoogTop=3.05,BoogUit=9.25,BolHart=1.72,BolLaag=1.22;       // as in delta.py
void Deltaboog(Bouw& b)
{
    const Lijn& l=b.l; const double L=l.L; { const size_t van=b.p.stuk.size(); b.Rij("DekDelta",0.,L,6.); for(size_t i=van+1;i<b.p.stuk.size();i+=2) b.p.stuk[i].mesh="DekDelta2"; }      // the panes of the railing run through all colours of the rainbow
    // Its middle: where the deck is as high on both sides.
    double C=L*.5,best=1.e9; for(double s=BoogHalf+8.;s<=L-BoogHalf-8.;s+=1.) { const double A=l.Boven(s-BoogHalf),B=l.Boven(s+BoogHalf),f=std::abs(A-B)-.25*std::min(A,B); if(f<best) { best=f; C=s; } }
    const Waypoint a=l.Op(C-BoogHalf),z=l.Op(C+BoogHalf); const double D=(a.z+z.z)*.5,k=std::atan2(z.y-a.y,z.x-a.x),c=std::cos(k),t=std::sin(k); Boog& g=b.p.boog; g.aan=true; g.m={(a.x+z.x)*.5,(a.y+z.y)*.5,D}; g.koers=k*Graad;
    // e: which half of the arch; the second is the first turned half round. x from its middle, y to the right, h above the deck.
    const auto W=[&](double e,double x,double y,double h) { return Waypoint{g.m.x+e*(c*x-t*y),g.m.y+e*(t*x+c*y),D+h}; };
    const auto Rib=[](double x) { return Waypoint{x,BoogTop+BoogUit*std::pow(x/BoogHalf,1.5),BoogHoog*(1.-x*x/BoogHalf/BoogHalf)}; };
    const auto Hier=[&](const char* mesh,double e,double x,double y,double h) -> Stuk& { const Waypoint w=W(e,x,y,h); b.p.stuk.push_back({mesh,w.x,w.y,w.z,g.koers+(e<0.?180.:0.)}); return b.p.stuk.back(); };
    const auto Dicht=[&](double e,double x,double y,double hx,double hy,double laag,double hoog,double draai=0.,bool vloer=false) { const Waypoint w=W(e,x,y,0.); Block q{w.x,w.y,hx,hy,D+hoog,D+laag,vloer}; q.turn=k+draai; b.p.muur.push_back(q); };
    const double water=-D,xv=BoogHalf*std::sqrt(1.-water/BoogHoog),yv=BoogTop+BoogUit*std::pow(xv/BoogHalf,1.5);
    Hier("BoogKroon",1.,0.,0.,BoogHoog);
    for(double e:{1.,-1.}) {
        for(const char* m:{"BoogRibR","BoogRibL","BoogTrap","BoogSpoor"}) Hier(m,e,0.,0.,0.);
        Hier("BoogBordes",e,BoogHalf,0.,0.);
        for(double y:{-1.,1.}) {
            Hier("BoogVoet",e,xv,y*yv,water); for(double q:{0.,.7854}) Dicht(e,xv,y*yv,4.7,4.7,water-14.,water+1.,q); Dicht(e,xv,y*yv,2.,2.,water,water+4.);
            const Waypoint v=W(e,xv,y*yv,water); b.p.licht.push_back({v.x-c*e*4.,v.y-t*e*4.,3.2,1.f,.90f,.74f,5200.f,46.f,false,true}); { const Waypoint r=Rib(62.); b.Richt(W(e,r.x,y*r.y,r.z)); }
            // The rib in short pieces: its body, and an edge on both sides of the gutter. Where it is steep they are shorter.
            const bool lift=y<0.; double x=9.9; while(x<150.) {
                const double hel=2.*BoogHoog*x/BoogHalf/BoogHalf,x1=std::min(150.,x+std::min(6.,.8/hel)); const Waypoint A=Rib(x),B=Rib(x1); const double mx=(x+x1)*.5,my=(A.y+B.y)*.5,hx=(x1-x)*.5+.04,draai=std::atan2((B.y-A.y)*y,x1-x),dik=x>BoogHalf?2.2:1.8;
                Dicht(e,mx,y*my,hx,dik,B.z-3.2,B.z-.06,draai);
                if(x1<BoogHalf+(lift?2.6:.1)) for(double r:{-1.,1.}) if(!(lift && r<0. && x1>BoogHalf-.8)) Dicht(e,mx,y*(my+r*1.65),hx,.16,B.z-.2,A.z+1.05,draai);
                if(!lift && x1<BoogHalf-.2) Dicht(e,mx,my-.10,hx,.05,B.z,A.z+.98,draai);
                x=x1; }
            // Its floor to walk on: a stair of its own in pieces of some eight metres. On the climbing side only the outer half; in the other half lies the slide.
            const double af=lift?0.:.72,half=lift?1.48:.76,van=9.4,tot=lift?BoogHalf+2.4:BoogHalf+.05; for(int i=0;i<14;i++) {
                const Waypoint A=Rib(Meng(van,tot,(i+1)/14.)),B=Rib(Meng(van,tot,i/14.)),p0=W(e,A.x,y*(A.y+af),A.z+.03),p1=W(e,B.x,y*(B.y+af),B.z+.03); b.p.trap.push_back({p0.x,p0.y,p0.z,p1.x,p1.y,p1.z,half,.25}); }
        }
        // The terrace: its floor in four rectangles, glass round it except where the ribs arrive, the feet of the fins.
        if(e>0.) for(const auto& q:{std::array<double,2>{9.6,2.6},{8.2,4.1},{6.4,4.9},{4.,5.45}}) Dicht(1.,0.,0.,q[0],q[1],BoogHoog-2.6,BoogHoog+.02,0.,true);
        for(int i=0;i<14;i++) { const double u=(i+.5)/14.*3.14159265-1.5707963,cu=std::cos(u),su=std::sin(u),x=9.45*std::pow(cu,.8),y=(su<0.?-1.:1.)*5.3*std::pow(std::abs(su),.8); if(x>6. && std::abs(std::abs(y)-3.1)<1.62) continue;
            const double u0=u-.1122,u1=u+.1122,x0=9.45*std::pow(std::max(0.,std::cos(u0)),.8),x1=9.45*std::pow(std::max(0.,std::cos(u1)),.8),y0=(u0<0.?-1.:1.)*5.3*std::pow(std::abs(std::sin(u0)),.8),y1=(u1<0.?-1.:1.)*5.3*std::pow(std::abs(std::sin(u1)),.8); Dicht(e,(x0+x1)*.5,(y0+y1)*.5,std::hypot(x1-x0,y1-y0)*.5+.05,.10,BoogHoog-.5,BoogHoog+1.15,std::atan2(y1-y0,x1-x0)); (void)x; (void)y; }
        for(double y:{-1.,1.}) Dicht(e,3.9,y*5.1,.25,.45,BoogHoog-.2,BoogHoog+2.6);
        { const double kijk=Hier("Kijker",e,7.9,0.,BoogHoog).yaw; const Waypoint v=W(e,7.,0.,BoogHoog); b.p.doe.push_back({"telescoop",v.x,v.y,v.z,kijk/Graad,1.2}); Dicht(e,7.9,0.,.28,.28,BoogHoog-.1,BoogHoog+1.3); }
        // Getting on: the jetty on both sides, the platform of the climbers, the tongue to the ball.
        for(double y:{-1.,1.}) {
            const double yr=BoogTop+BoogUit; Dicht(e,BoogHalf+.78,y*9.2,2.98,1.40,-.5,.03,0.,true); for(double q:{-2.15,3.7}) Dicht(e,BoogHalf+q,y*9.2,.08,1.35,-.4,1.15);
            if(y>0.) { Dicht(e,BoogHalf+1.72,yr,1.86,1.84,-.6,.03,0.,true); Dicht(e,BoogHalf+1.7,yr+1.72,1.85,.08,-.5,1.15); Dicht(e,BoogHalf+3.55,yr-.1,.08,1.8,-.5,1.15); Dicht(e,BoogHalf-1.1,10.5,1.1,.08,-.4,1.15); }
            else { Dicht(e,BoogHalf+1.24,-11.3,1.10,.95,-.5,.04,0.,true); for(const auto& q:{std::array<double,2>{-1.05,1.15},{3.05,.72}}) Dicht(e,BoogHalf+q[0],-10.5,q[1],.08,-.4,1.15); }
            const Waypoint w=W(e,BoogHalf+1.2,y*8.6,3.); b.p.licht.push_back({w.x,w.y,w.z,1.f,.80f,.55f,1300.f,17.f});
        }
        // The way of the ball, as his feet go: from the jetty up to the terrace.
        { Chute r{e>0.?"booglift_b":"booglift_a",{},{},9.5,true}; double som=0.; constexpr int N=40; for(int i=0;i<=N;i++) {
            const double x=Meng(BoogHalf+.18,11.25,double(i)/N),hel=std::atan(2.*BoogHoog*x/BoogHalf/BoogHalf); const Waypoint q=Rib(x),w=W(e,q.x+BolHart*std::sin(hel),-q.y,q.z+BolHart*std::cos(hel)-BolLaag);
            if(i) { const Waypoint& o=r.line.back(); som+=std::sqrt((w.x-o.x)*(w.x-o.x)+(w.y-o.y)*(w.y-o.y)+(w.z-o.z)*(w.z-o.z)); } r.line.push_back(w); r.far.push_back(som); }
          const int i=e>0.?1:0; g.lijn[i]=int(b.p.lift.size()); const Waypoint v=r.line.front(); b.p.lift.push_back(r);
          for(const char* m:{"Cabine","Hoepel"}) { Los q; q.mesh=m; q.x=v.x; q.y=v.y; q.z=v.z+BolLaag; q.yaw=g.koers+(e<0.?180.:0.); q.Rust(); (m[0]=='C'?g.bol:g.hoep)[i]=int(b.p.los.size()); b.p.los.push_back(q); } }
        // The slide: from the terrace down beside the stair.
        { Chute r{"speeltuin",{},{},13.5,false}; double som=0.; constexpr int N=44; for(int i=0;i<=N;i++) {
            const double x=Meng(6.6,BoogHalf+.7,double(i)/N),bij=std::clamp((x-6.)/4.5,0.,1.); const Waypoint q=Rib(x); const double hoog=std::max(q.z,x<11.?BoogHoog-.02-(std::max(x,8.)-8.)*.09:-1.e3); const Waypoint w=W(e,x,q.y-.80-(1.-bij)*.55,std::max(.05,hoog+.10));
            if(i) { const Waypoint& o=r.line.back(); som+=std::sqrt((w.x-o.x)*(w.x-o.x)+(w.y-o.y)*(w.y-o.y)+(w.z-o.z)*(w.z-o.z)); } r.line.push_back(w); r.far.push_back(som); }
          b.p.lift.push_back(r); }
        // The cables from the ribs to the deck.
        for(double y:{-1.,1.}) for(int i=e>0.?0:1;i<13;i++) {
            const Waypoint q=Rib(std::max(1.,i*8.)),A=W(e,i*8.,y*(q.y-.1),q.z-2.2); double s=0.,zij=0.; l.Waar(A.x,A.y,s,zij); const Waypoint d=l.Op(s,(zij>0.?1.:-1.)*7.75,.05); if(A.z-d.z<2.) continue;
            const double dx=A.x-d.x,dy=A.y-d.y,dz=A.z-d.z,uit=std::hypot(dx,dy); Stuk h{"Hanger",A.x,A.y,A.z,std::atan2(dy,dx)*Graad,-std::atan2(uit,dz)*Graad}; h.sz=std::hypot(uit,dz); b.p.stuk.push_back(h); }
        b.Vrij(C+e*xv,0.,8.,24.);
    }
    // The bell and its ropes.
    { const auto Aan=[&](const char* mesh,double y,double h) { const Waypoint w=W(1.,0.,y,h); Los q; q.mesh=mesh; q.x=w.x; q.y=w.y; q.z=w.z; q.yaw=g.koers; q.Rust(); b.p.los.push_back(q); return int(b.p.los.size())-1; };
      g.bel=Aan("BoogBel",0.,BoogHoog+7.0); for(int i=0;i<2;i++) { const double y=i?1.36:-1.36; g.touw[i]=Aan("BelTouw",y,BoogHoog+7.55); const Waypoint w=W(1.,0.,y*1.55,BoogHoog); b.p.doe.push_back({i?"boogbel_b":"boogbel_a",w.x,w.y,w.z,(g.koers+(i?-90.:90.))/Graad,1.5}); }
      const Waypoint w=W(1.,0.,0.,BoogHoog+4.4); b.p.licht.push_back({w.x,w.y,w.z,1.f,.78f,.46f,2600.f,20.f}); }
    // The railing, open at the jetties; posts there, so that he walks through and a car does not.
    std::vector<double> open[2]; for(double e:{1.,-1.}) for(double y:{-1.,1.}) { const Waypoint w=W(e,BoogHalf+1.2,y*7.9,0.); double s=0.,zij=0.; l.Waar(w.x,w.y,s,zij); open[zij>0.?1:0].push_back(s); }
    for(int i=0;i<2;i++) { std::sort(open[i].begin(),open[i].end()); const double y=i?7.64:-7.64; double van=0.; for(double s:open[i]) { b.Leuning(van,s-1.6,y); van=s+1.6; for(int n=0;n<3;n++) { const double q=s-1.5+n*1.5; b.Zet("Paaltje",q,y*.93,.12); b.Muur(q,y*.93,.16,.16,-.2,1.05); } } b.Leuning(van,L,y); }
    // The piers outside the arch, and masts at both ends.
    for(double s=30.;s<L-20.;s+=36.) { if(std::abs(s-C)<BoogHalf+14.) continue; const Waypoint m=l.Op(s); double diep=1.e9; for(double y:{-1.,1.}) { const Waypoint q=l.Op(s,y*2.); diep=std::min(diep,Terrain(q.x,q.y)); } const double vrij=m.z-diep; if(vrij<3.) continue;
        Stuk& j=b.Zet("JukDelta",s,0.,-1.35); const double maat=std::min(1.,(vrij-1.35)/7.); j.sz=maat; b.Muur(s,0.,1.,6.4,-1.35-5.9*maat,-1.3); if(vrij>8.4) { Stuk& v=b.Zet("PaalDelta",s,0.,-7.3); v.sz=vrij-7.3+1.5; } b.Muur(s,0.,1.3,1.3,diep-m.z-2.,-1.35-5.*maat); }
    for(double e:{0.,1.}) for(double y:{-1.,1.}) { const double s=e>0.?L-4.:4.; Stuk& q=b.Zet("MastDelta",s,y*9.6,0.,y*-90.); const Waypoint w=l.Op(s,y*9.6); q.z=Terrain(w.x,w.y)-.2; b.Muur(s,y*9.6,.6,.6,-2.,9.); b.Vrij(s,y*9.6,2.,2.); }
    for(int i=0;i*36.<L;i++) b.Lamp(i*36.+6.,(i%2?1.:-1.)*7.2,2.4,760.f,17.f,.78f,.90f,1.f);
}

#include "IslandBruggenViaduct.inl"
#if __has_include("IslandRivers.inl")      // the land with the rivers in it (vorm, LAND 2)
#include "IslandBruggenRivier.inl"
#define BRUG_RIVIER {"De Rivierbrug",Rivierbrug},
#else
#define BRUG_RIVIER
void Welven(Lijn&) {}
#endif

struct Soort { const char* naam; void (*maak)(Bouw&); };
constexpr Soort Soorten[]={
    {"De Fjordbrug",Fjordbrug},{"De Wadweg",Wadweg},
    {"De Schelpenbrug",Schelpenbrug},{"De Krabbenbrug",Krabbenbrug},{"De Zeesterbrug",Zeesterbrug},{"De Kwallenbrug",Kwallenbrug},{"De Palmenbrug",Palmenbrug},
    {"De Bergtunnel",Bergtunnel},{"De Havikstunnel",Havikstunnel},{"De Trollentunnel",Trollentunnel},{"De Walvistunnel",Walvistunnel},{"De Dassentunnel",Dassentunnel},
    {"Het Dennenviaduct",Dennenviaduct},{"Het Sneeuwviaduct",Sneeuwviaduct},{"Het Gletsjerviaduct",Gletsjerviaduct},{"Het Bergviaduct",Bergviaduct},{"Het Fjordviaduct",Fjordviaduct},{"Het Reuzenviaduct",Reuzenviaduct},{"Het Goudviaduct",Goudviaduct},
    {"De Deltaboog",Deltaboog},{"De Racebrug",Racebrug},{"De Touwbrug",Touwbrug},{"De Schildpadbrug",Schildpadbrug},{"De Dolfijnenbrug",Dolfijnenbrug},{"De Raketbrug",Raketbrug},BRUG_RIVIER
};
