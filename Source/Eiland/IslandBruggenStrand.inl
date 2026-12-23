// Something small to do on every islet, beside the bridge that leads there. Part of IslandBruggenPlan.inl. The measures are those of Tools/bruggen/strand.py.
// A piece of beach near this bridge: `straal` metres of it dry and level within `scheef`, clear of every road, of the railway and of what stands there already.
struct Plekje { bool goed=false; double s=0.,z=0.,hoog=0.; };
Plekje Strandje(const Bouw& b,double straal,double scheef,double hoogst=6.)
{
    const Lijn& l=b.l; Plekje uit; double best=1.e9;
    for(int e=0;e<2;e++) for(double d=4.;d<=96.;d+=3.) for(double k:{-1.,1.}) for(double uit2=l.rand+straal+3.;uit2<=62.;uit2+=3.) {
        const double s=e?l.L+d:-d,z=k*uit2,prijs=d*.8+uit2; if(prijs>=best) continue;
        const Waypoint m=l.Op(s,z); double laag=1.e9,hoog=-1.e9; for(int i=0;i<13;i++) { const double a=i*1.0472,r=i==12?0.:i%2?straal:straal*.55; const double g=Terrain(m.x+std::cos(a)*r,m.y+std::sin(a)*r); laag=std::min(laag,g); hoog=std::max(hoog,g); if(laag<.75 || hoog>hoogst || hoog-laag>scheef) break; }
        if(laag<.75 || hoog>hoogst || hoog-laag>scheef || !b.Spoorvrij(s,z,straal+7.)) continue;
        bool vrij=true; for(const CountryRoad& w:CountryRoads()) for(const Waypoint& q:w.line) vrij&=std::abs(q.x-m.x)>straal+w.half+2.5 || std::abs(q.y-m.y)>straal+w.half+2.5 || std::hypot(q.x-m.x,q.y-m.y)>straal+w.half+2.5;
        for(const Vlak& v:b.p.vlak) vrij&=std::hypot(v.x-m.x,v.y-m.y)>straal+std::max(v.halfX,v.halfY);
        if(!vrij) continue;
        best=prijs; uit={true,s,z,(laag+hoog)*.5};
    }
    return uit;
}
// Building on such a place: u along its own yaw, v to the right of it, h above its sand.
struct Zandplek {
    Plan& p; double x,y,z,yaw;
    Waypoint Op(double u,double v,double h=0.) const { const double c=std::cos(yaw/Graad),t=std::sin(yaw/Graad); return {x+c*u-t*v,y+t*u+c*v,z+h}; }
    Stuk& Zet(const char* mesh,double u,double v,double h=0.,double draai=0.) const { const Waypoint w=Op(u,v,h); p.stuk.push_back({mesh,w.x,w.y,w.z,yaw+draai}); return p.stuk.back(); }
    int Los_(const char* mesh,double u,double v,double h,double draai=0.) const { const Waypoint w=Op(u,v,h); Los q; q.mesh=mesh; q.x=w.x; q.y=w.y; q.z=w.z; q.yaw=yaw+draai; q.Rust(); p.los.push_back(q); return int(p.los.size())-1; }
    void Muur(double u,double v,double hu,double hv,double laag,double hoog,bool vloer=false,double draai=0.) const { const Waypoint w=Op(u,v); Block q{w.x,w.y,hu,hv,z+hoog,z+laag,vloer}; q.turn=(yaw+draai)/Graad; p.muur.push_back(q); }
    void Trap(double u0,double h0,double u1,double h1,double v,double half) const { const Waypoint a=Op(u0,v,h0),c=Op(u1,v,h1); p.trap.push_back({a.x,a.y,a.z,c.x,c.y,c.z,half,.25}); }
    void Vrij(double half) const { p.vlak.push_back({x,y,half,half,yaw,true}); }
};
Zandplek Hier(Bouw& b,const Plekje& q,double draai=0.) { const Waypoint w=b.l.Op(q.s,q.z); return {b.p,w.x,w.y,q.hoog,b.l.Koers(q.s)+draai}; }

// Eleven shells in a bow: whoever runs or drives over them plays a tune.
void Schelpenmuziek(Bouw& b)
{
    const Plekje q=Strandje(b,8.,1.6); if(!q.goed) return; const Zandplek h=Hier(b,q); h.Vrij(8.5); constexpr const char* Kleur[4]={"Schelpnoot0","Schelpnoot1","Schelpnoot2","Schelpnoot3"};
    for(int i=0;i<11;i++) { const double a=(i-5)*.235; const Waypoint w=h.Op(std::cos(a)*13.-13.+2.5,std::sin(a)*13.*.62*(1.+.0*i)); const int k=h.Los_(Kleur[i%4],0.,0.,0.,90.); Los& t=b.p.los[size_t(k)]; t.x=w.x; t.y=w.y; t.z=Terrain(w.x,w.y)-.02; t.maat=1.05-.035*i; t.yaw=h.yaw+a*Graad; t.ver=220.f; t.Rust(); b.p.noot.push_back(k); }
}
// The sand castle: up the stair in front, up to the keep, and down the slide behind.
void Zandkasteel(Bouw& b)
{
    const Plekje q=Strandje(b,7.4,1.2); if(!q.goed) return; const Zandplek h=Hier(b,q,q.z>0.?90.:-90.); h.Zet("Zandkasteel",0.,0.); h.Vrij(9.);
    h.Muur(0.,0.,3.2,3.2,-2.,1.3,true); h.Muur(0.,0.,1.35,1.35,1.2,2.9,true); h.Trap(-5.65,-.05,-3.05,1.32,0.,.95); h.Trap(-2.75,1.3,-1.28,2.92,0.,.78);
    for(double s:{-1.,1.}) { for(double u:{-3.,3.}) { h.Muur(u,s*3.,.80,.80,-1.,3.1); h.Muur(u,s*3.,.80,.80,-1.,3.1,false,45.); } h.Muur(0.,s*3.08,2.2,.14,1.2,1.85); for(double u:{-3.06,3.06}) h.Muur(u,s*1.75,.14,.62,1.2,1.85); h.Muur(0.,s*1.27,1.25,.10,2.8,3.35); }
    Chute r{"speeltuin",{},{},2.6,false}; double som=0.; constexpr double Baan[7][2]={{1.15,2.98},{1.9,2.72},{2.9,2.20},{4.2,1.28},{5.3,.66},{6.4,.34},{7.3,.10}};
    for(int i=0;i<7;i++) { const Waypoint w=h.Op(Baan[i][0],0.,Baan[i][1]); if(i) { const Waypoint& o=r.line.back(); som+=std::sqrt((w.x-o.x)*(w.x-o.x)+(w.y-o.y)*(w.y-o.y)+(w.z-o.z)*(w.z-o.z)); } r.line.push_back(w); r.far.push_back(som); } b.p.lift.push_back(r);
    { const Waypoint w=h.Op(-4.4,2.5); b.p.muur.push_back({w.x,w.y,.32,.32,h.z+.68,h.z-1.}); }
}
// Three jellyfish on the beach, one a little higher than the other: a trampoline each (id `trampoline`, IslandHome.cpp).
void Springkwallen(Bouw& b)
{
    const Plekje q=Strandje(b,6.6,1.3); if(!q.goed) return; const Zandplek h=Hier(b,q,q.z>0.?180.:0.); h.Vrij(7.2); constexpr struct { const char* mesh; double u,v,maat; } Drie[3]={{"SpringkwalA",-3.4,.9,1.},{"SpringkwalB",.9,-1.6,1.12},{"SpringkwalC",3.9,2.2,.94}};
    for(const auto& k:Drie) { const Waypoint w=h.Op(k.u,k.v); const double g=Terrain(w.x,w.y); Stuk& t=h.Zet(k.mesh,k.u,k.v); t.z=g-.03; Groot(t,k.maat); Block f{w.x,w.y,1.2*k.maat,1.2*k.maat,g+.52*k.maat,g-1.,true}; f.turn=h.yaw/Graad; b.p.muur.push_back(f); f.turn=(h.yaw+45.)/Graad; b.p.muur.push_back(f); b.p.doe.push_back({"trampoline",w.x,w.y,g+.52*k.maat,h.yaw/Graad,2.2}); }
}
// Turtles that have just hatched: from the nest over the sand to the water, one after the other.
void Schildpadjes(Bouw& b)
{
    const Plekje q=Strandje(b,3.,1.2,7.); if(!q.goed) return; const Zandplek h=Hier(b,q); Stuk& n=h.Zet("Nest",0.,0.); n.z=Terrain(n.x,n.y); h.Vrij(3.);
    double beste=1.e9,hoek=0.; for(int i=0;i<36;i++) for(double r=6.;r<60.;r+=1.) { const double a=i*.17453; if(Terrain(h.x+std::cos(a)*r,h.y+std::sin(a)*r)<-.25) { bool weg=false; for(double u=0.;u<r;u+=2.) for(const CountryRoad& w:CountryRoads()) for(const Waypoint& p:w.line) weg|=std::hypot(p.x-h.x-std::cos(a)*u,p.y-h.y-std::sin(a)*u)<w.half+4.; if(!weg && r<beste) { beste=r; hoek=a; } break; } } if(beste>58.) return;
    for(int i=0;i<8;i++) { Kruip k; const double a=hoek+(i%3-1)*.05,r=beste+1.5; k.x0=h.x+std::cos(a)*1.6+std::sin(a)*(i%4-1.5)*.5; k.y0=h.y+std::sin(a)*1.6-std::cos(a)*(i%4-1.5)*.5; k.x1=h.x+std::cos(a)*r+std::sin(a)*(i%4-1.5)*1.3; k.y1=h.y+std::sin(a)*r-std::cos(a)*(i%4-1.5)*1.3; for(int j=0;j<17;j++) k.hoog[j]=Terrain(Meng(k.x0,k.x1,j/16.),Meng(k.y0,k.y1,j/16.));
        Los t; t.mesh="Schildpadje"; t.x=k.x0; t.y=k.y0; t.z=k.hoog[0]; t.yaw=a*Graad; t.maat=1.25; t.ver=110.f; t.Rust(); k.los=int(b.p.los.size()); b.p.los.push_back(t); b.p.kruip.push_back(k); }
}
// A springboard on the outside of a bridge, where the water under it is deep: the opening in the railing has to be there already.
double Duikplek(const Bouw& b,double& kant)
{
    const Lijn& l=b.l; double best=1.e9,uit=-1.; for(double s=26.;s<l.L-14.;s+=2.) for(double z:{-1.,1.}) { double top=-99.; for(double u:{-3.,0.,3.}) for(double v:{3.,6.,9.,12.}) { const Waypoint q=l.Op(s+u,z*(l.rand+v)); top=std::max(top,Terrain(q.x,q.y)); } const double f=std::max(top,-4.5); if(top<-2.2 && f<best-1.e-6 && b.Spoorvrij(s,z*l.rand,16.)) { best=f; uit=s; kant=z; } } return uit;
}
void Duikplank(Bouw& b,double s,double z)
{
    const Lijn& l=b.l; const double r=l.rand,Z=r-.26; Stuk& q=b.Zet("Duikplank",s,z*(r-.05),0.,z>0.?0.:180.); q.pitch=z*l.Helling(s); b.Vrij(s,z*(r+3.),3.,4.);
    b.Muur(s,z*(r+1.3),1.7,1.45,-.3,.02,0.,true); b.Muur(s,z*(r+4.1),.42,1.5,.0,.32,0.,true); for(double u:{-1.64,1.64}) b.Muur(s+u,z*(r+1.3),.06,1.35,-.3,1.15); for(double u:{-1.1,1.1}) b.Muur(s+u,z*(r+2.55),.55,.06,-.3,1.1); for(double u:{-1.45,1.45}) b.Muur(s+u,z*(r+2.35),.13,.13,-9.,-.2);
    for(int i=0;i<2;i++) { const double u=s-.62+i*1.24; b.Zet("Paaltje",u,z*(Z-.25),.12); b.Muur(u,z*(Z-.25),.16,.16,-.2,1.05); }
}
// The telescope looks at the rocket.
void Raketkijker(Bouw& b)
{
    const Plekje q=Strandje(b,3.2,1.2,9.); if(!q.goed) return; Zandplek h=Hier(b,q); const Lijn& l=b.l; const CountryRoad& w=*l.weg; const Waypoint doel=w.line.back(); h.yaw=std::atan2(doel.y-h.y,doel.x-h.x)*Graad; h.Zet("Kijker",0.,0.); h.Muur(0.,0.,.28,.28,-1.,1.3); h.Vrij(2.6); const Waypoint v=h.Op(-.9,0.); b.p.doe.push_back({"telescoop",v.x,v.y,v.z,h.yaw/Graad,1.5});
}
