// The five low bridges over the Eendenrivier. Part of IslandBruggenPlan.inl. Each is an animal that lies in the river: the road goes over its back, and whoever floats
// down on his ring goes in at its mouth and comes out under its tail. Where they lie follows from the river itself (shape::Rivers). Models: Tools/bruggen/rivier.py.
#include "IslandBruggenRivierBlok.inl"
struct Dier_ { const char *kop,*staart,*dek,*poot,*voet,*zuil,*zwem,*lid; double w,h,oog; const float (*blokKop)[6]; int kopN; const float (*blokStaart)[6]; int staartN; };
#define DIER(N,LID,W,H,OOG) {"Riv" #N "Kop","Riv" #N "Staart","DekRiv" #N,"RivPoot" #N,"RivVoet" #N,"RivZuil" #N,"RivZwem" #N,LID,W,H,OOG,Blok##N##Kop,int(std::size(Blok##N##Kop)),Blok##N##Staart,int(std::size(Blok##N##Staart))}
constexpr Dier_ Dieren[5]={DIER(Eend,"OoglidGeel",4.9,4.7,1.05),DIER(Bever,"OoglidBruin",4.9,4.7,.95),DIER(Otter,"OoglidGrijs",4.9,4.7,.95),DIER(Krok,"OoglidKrok",7.9,5.6,1.35),DIER(Kikker,"OoglidKikker",7.9,5.6,1.9)};
#undef DIER

using Loop_=std::vector<shape::Reach>;
Rivier::Punt Bij(const Loop_& R,double run)
{
    const auto Op=[&](double r) { r=std::clamp(r,0.,R.back().run); size_t i=size_t(std::upper_bound(R.begin(),R.end(),r,[](double v,const shape::Reach& q) { return v<q.run; })-R.begin()); i=std::clamp<size_t>(i,1,R.size()-1); const auto &a=R[i-1],&b=R[i]; const double t=(r-a.run)/std::max(.01,b.run-a.run); return Rivier::Punt{Meng(a.x,b.x,t),Meng(a.y,b.y,t),Meng(a.z,b.z,t),0.,Meng(a.half,b.half,t)}; };
    Rivier::Punt q=Op(run); const auto a=Op(run-3.),b=Op(run+3.); q.yaw=std::atan2(b.y-a.y,b.x-a.x)*Graad; return q;
}
// Which river goes under this bridge, and where along it?
bool Kruising(const Lijn& l,size_t& welke,double& run)
{
    double best=1.e9; const auto& all=shape::Rivers();
    for(size_t r=0;r<all.size();r++) for(const auto& q:all[r]) { const Waypoint m=l.Op(l.L*.5); if(std::hypot(q.x-m.x,q.y-m.y)>l.L) continue; double s=0.,z=0.; if(!l.Waar(q.x,q.y,s,z) || s<1. || s>l.L-1.) continue; const double d=std::abs(z)+.1*std::abs(s-l.L*.5); if(d<best) { best=d; welke=r; run=q.run; } }
    return best<8.;
}
// Its back is arched: as much as he needs to float under it with the camera over his shoulder, but never so much that a fast car takes off below 130 km an hour.
void Welven(Lijn& l)
{
    size_t w=0; double M=0.; if(std::strcmp(l.span->name,"De Rivierbrug") || l.rugOp>0. || !Kruising(l,w,M)) return;
    const double half=l.L*.5-1.; double op=0.; const Loop_& R=shape::Rivers()[w];
    for(double r=M-18.;r<=M+18.;r+=.5) { const Rivier::Punt q=Bij(R,r); const double c=std::cos(q.yaw/Graad),t=std::sin(q.yaw/Graad); for(double u=-1.;u<=1.;u+=.25) {
        const double y=u*std::max(0.,q.half-.4); double s=0.,zij=0.; if(!l.Waar(q.x-t*y,q.y+c*y,s,zij) || std::abs(zij)>l.rand+.3) continue;
        const double deel=.5*(1.+std::cos(std::min(1.,std::abs(s-l.L*.5)/half)/Graad*180.)),krap=2.65-(l.Op(s).z-.56-q.z); if(krap>0.) op=std::max(op,krap/std::max(.3,deel)); } }
    op=std::min(op,.015*half*half/9.8696); if(op>.08) { l.rug=l.L*.5; l.rugHalf=half; l.rugOp=op; l.bol=true; }
}
// Free for a head or a tail that lies there: no road, no rails, no steep water, nothing deep in a gorge.
bool Ligt(const Loop_& R,double run,double half,double voor,double na)
{
    if(run-voor<8. || run+na>R.back().run-8.) return false;
    for(const auto& q:R) if(q.run>run-voor-6. && q.run<run+na+6. && (q.under || q.slope>.22 || q.gorge>.5)) return false;
    const Rivier::Punt q=Bij(R,run); const double c=std::cos(q.yaw/Graad),s=std::sin(q.yaw/Graad),m=(na-voor)*.5,a=(voor+na)*.5+.8;
    return !Steekt({q.x+c*m,q.y+s*m,q.z+6.},{c*a,s*a,0.},{-s*(half+.8),c*(half+.8),0.},{0.,0.,8.});
}
void Rivierbrug(Bouw& b)
{
    const Lijn& l=b.l; Plan& p=b.p; const double L=l.L; size_t w=0; double M=0.; const bool nat=Kruising(l,w,M);
    // Which animal: in the order in which he floats past them, the two big ones where the river is wide.
    int soort=0; if(nat) { const Loop_& R=shape::Rivers()[w]; const auto Wijd=[&](double r) { return Bij(R,r).half>4.6; }; int n=0; for(const Lijn& o:p.lijn) if(&o!=&l && !std::strcmp(o.span->name,"De Rivierbrug")) { size_t v=0; double r=0.; if(Kruising(o,v,r) && v==w && r<M && Wijd(r)==Wijd(M)) n++; } soort=Wijd(M)?3+n%2:n%3; }
    const Dier_& D=Dieren[soort];
    // ---- The road over its back.
    { const size_t van=p.stuk.size(); b.Rij(D.dek,0.,L,3.); for(size_t i=van;i<p.stuk.size();i++) p.stuk[i].sy=l.rand/7.9; }
    for(int i=0,n=std::max(1,int(L/3.));i<n;i++) b.Plaat(L*i/n,L*(i+1)/n,l.rand-.2,-.45,-.12);
    for(double z:{-1.,1.}) b.Leuning(0.,L,z*(l.rand-.2),1.35,.2,-.56);
    for(double s=0.;s<=L;s+=12.) b.Vrij(s,0.,8.,l.rand+4.);
    // ---- Its legs: never in the water, and not where the bank comes up to the deck.
    const double stroomop=nat?Bij(shape::Rivers()[w],M).yaw:0.; const int rijen=std::max(2,int(std::lround(L/13.)));
    for(int i=0;i<rijen;i++) for(double z:{-1.,1.}) for(double u:{0.,1.5,-1.5,3.,-3.,4.5,-4.5}) {
        const double s=L*(i+.5)/rijen+u,y=z*(l.rand-1.7); const Waypoint q=l.Op(s,y); bool droog=true; double g=1.e9,top=-1.e9; for(double a=0.;a<6.28;a+=.785) for(double r:{.8,2.6}) { const double x=q.x+std::cos(a)*r,v=q.y+std::sin(a)*r; droog&=shape::Stream(x,v)>1.25; if(r<1.) { const double t=Terrain(x,v); g=std::min(g,t); top=std::max(top,t); } }
        if(!droog || top>q.z-1.5 || !b.Spoorvrij(s,y,2.6)) continue;
        const double lang=q.z-.6-g-1.6; if(lang>0.) { Stuk& t=b.Zet(D.poot,s,y,-.34); t.sz=lang+.61; } p.stuk.push_back({D.voet,q.x,q.y,std::min(g,q.z-2.75),stroomop}); p.stuk.back().sz=1.; b.Muur(s,y,.75,.75,g-q.z-1.,-.4); b.Vrij(s,y,3.,3.); break;
    }
    // ---- At both ends the little ones of all five sit on posts and look at who comes.
    for(int e=0;e<2;e++) for(int k=0;k<2;k++) { const double s=e?L+1.2:-1.2,y=(k?1.:-1.)*(l.rand+1.); b.Zet(D.zuil,s,y,-.6); b.Muur(s,y,.8,.8,-4.,1.45); b.Vrij(s,y,2.,2.); const int j=b.Los_(D.zwem,s,y,1.42,e?0.:180.); p.los[size_t(j)].maat=1.15; p.loer.push_back({j,110.,false,false}); b.Lamp(s+(e?-1.6:1.6),(k?1.:-1.)*(l.rand-.3),2.2,700.f,13.f); }
    if(!nat) return;
    // ---- The head upstream and the tail downstream, each as near to the road as it can lie.
    const Loop_& R=shape::Rivers()[w]; Rivier v; v.soort=soort; for(size_t i=0;i<p.lijn.size();i++) if(&p.lijn[i]==&l) v.lijn=int(i);
    double kop=-1.,staart=-1.; for(double d=11.;d<110. && kop<0.;d+=1.) if(Ligt(R,M-d,D.w+3.9,9.4,7.)) kop=M-d; for(double d=11.;d<110. && staart<0.;d+=1.) if(Ligt(R,M+d,D.w+3.4,6.2,soort==3?12.5:8.)) staart=M+d;
    if(kop<0. || staart<0.) return;
    const auto Leg=[&](const char* mesh,double run,const float (*blok)[6],int n) { const Rivier::Punt q=Bij(R,run); const double c=std::cos(q.yaw/Graad),t=std::sin(q.yaw/Graad); p.stuk.push_back({mesh,q.x,q.y,q.z,q.yaw});
        for(int i=0;i<n;i++) { const float* o=blok[i]; Block m{q.x+c*o[0]-t*o[1],q.y+t*o[0]+c*o[1],o[2],o[3],q.z+o[5],q.z+o[4]}; m.turn=q.yaw/Graad; p.muur.push_back(m); } p.vlak.push_back({q.x,q.y,11.,D.w+6.5,q.yaw}); return q; };
    const Rivier::Punt K=Leg(D.kop,kop,D.blokKop,D.kopN); Leg(D.staart,staart,D.blokStaart,D.staartN);
    { Kijk k; k.kijkt=K.yaw+180.; k.bereik=90.; const double c=std::cos(K.yaw/Graad),t=std::sin(K.yaw/Graad); for(int i=0;i<2;i++) { const double x=OogRivier[soort][0],y=(i?-1.:1.)*OogRivier[soort][1],h=OogRivier[soort][2]; for(int j=0;j<2;j++) { Los q; q.mesh=j?D.lid:"Oog"; q.x=K.x+c*x-t*y; q.y=K.y+t*x+c*y; q.z=K.z+h; q.yaw=K.yaw+180.; q.maat=D.oog; q.Rust(); (j?k.lid:k.oog)[i]=int(p.los.size()); p.los.push_back(q); } k.plek[i]={x,y,h}; } v.kijk=int(p.kijk.size()); p.kijk.push_back(k); }
    // ---- The course of the swimmers: from just above the mouth, through it, to the flags below the tail.
    constexpr double Aanloop_=16.,Uit=13.; for(double r=kop-Aanloop_;r<=staart+Uit+8.;r+=1.) v.pad.push_back(Bij(R,r)); v.kop=Aanloop_-(soort==3?12.:7.); v.staart=Aanloop_+staart-kop+5.; v.eind=Aanloop_+staart-kop+Uit;
    { const Rivier::Punt q=Bij(R,staart+Uit); const double c=std::cos(q.yaw/Graad),t=std::sin(q.yaw/Graad),y=q.half+2.4; bool vrij=true; for(double z:{-y,y}) vrij&=!Steekt({q.x-t*z,q.y+c*z,q.z+3.},{.6*c,.6*t,0.},{-.6*t,.6*c,0.},{0.,0.,3.});
      if(vrij) { for(double z:{-y,y}) { p.stuk.push_back({"RivVlagPaal",q.x-t*z,q.y+c*z,q.z,q.yaw}); Block m{q.x-t*z,q.y+c*z,.3,.3,q.z+5.6,q.z-4.}; m.turn=q.yaw/Graad; p.muur.push_back(m); } p.stuk.push_back({"RivVlaggen",q.x,q.y,q.z+5.4,q.yaw,0.,0.,1.,y/5.,1.}); } }
    for(int i=0;i<5;i++) { const Rivier::Punt& q=v.pad[size_t(1+(i%2)*2)]; Los a; a.mesh=Dieren[i].zwem; a.x=q.x; a.y=q.y; a.z=q.z; a.yaw=q.yaw; a.Rust(); a.ver=260.f; v.zwem[i]=int(p.los.size()); p.los.push_back(a); }
    // ---- The lever that lets them go: on the bridge, as near as possible to the mouth.
    double s=0.,z=0.; l.Waar(K.x,K.y,s,z); s=std::clamp(s,6.,L-6.); z=(z>0.?1.:-1.)*(l.rand-.62); b.Zet("Hendel",s,z,.10); b.Muur(s,z,.5,.35,-.2,1.); v.arm=b.Los_("HendelArm",s,z,.92); static constexpr const char* Naam[5]={"rivierhendel_0","rivierhendel_1","rivierhendel_2","rivierhendel_3","rivierhendel_4"};
    v.greep=int(p.rivier.size()); if(v.greep<5) b.Doe(Naam[v.greep],s,z-(z>0.?1.05:-1.05),0.,z>0.?90.:-90.,1.6); b.Lamp(s,z*.9,2.8,700.f,12.f); p.rivier.push_back(v);
}
