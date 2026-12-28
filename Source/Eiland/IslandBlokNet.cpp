// From blocks to faces. One piece of 16 x 16 x 16 at a time, on a thread of its own in the game. Every face that somebody can see is a square of its own: joined
// into long ones they would leave hairline cracks where a long side meets short ones, and there are few enough of them as it is (Tests/Blok.cpp counts).
//
// The light on a corner is the mean of the four places round it, with a darker edge where blocks meet. It is kept as a root, so that the dark end has steps enough: the
// material multiplies it by itself.
#include "IslandBlokIn.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr int R=Stuk+2;
struct Kader { uint8_t cel[R*R*R],diep[R*R*R]; uint16_t licht[R*R*R]; };       // the piece with one block of its neighbours round it; diep: so much water stands on it, this block of water counted too
inline int Bij(int i,int j,int k) { return ((k+1)*R+(j+1))*R+(i+1); }

// Each side: the step out of it, and the two directions along it. Seen from outside u runs to the right and v down.
struct Kantje { int n[3],u[3],v[3]; double o[3]; };
constexpr Kantje Kant[6]={
    {{0,0,1},{1,0,0},{0,1,0},{0,0,1}},          // up: seen from above, east to the right and south down
    {{0,0,-1},{1,0,0},{0,-1,0},{0,1,0}},        // down
    {{1,0,0},{0,-1,0},{0,0,-1},{1,1,1}},        // east
    {{-1,0,0},{0,1,0},{0,0,-1},{0,0,1}},        // west
    {{0,1,0},{1,0,0},{0,0,-1},{0,1,1}},         // south
    {{0,-1,0},{-1,0,0},{0,0,-1},{1,0,1}},       // north
};
constexpr double Rand_[4]={1.,.78,.62,.5};

struct Glans { double som[4]; };
uint8_t Wortel(double v) { return uint8_t(std::lround(255.*std::sqrt(std::min(1.,std::max(0.,v))))); }
double Kwadraat(int l) { const double t=l/15.; return t*t; }
Glans Uit_(uint16_t l) { return {{Kwadraat(l>>12&15),Kwadraat(l>>8&15),Kwadraat(l>>4&15),Kwadraat(l&15)}}; }

struct Schrijver
{
    const Kader& f; double x0,y0,z0;
    Punt Maak(double x,double y,double z,double u,double v,int kant,int tegel,const Glans& g,double gloed,double wuif) const
    {
        Punt p; p.x=float(x0+x); p.y=float(y0+y); p.z=float(z0+z); p.u=float(u); p.v=float(v); p.kant=uint8_t(kant); p.tegel=uint8_t(tegel);
        p.dag=Wortel(g.som[0]); p.rood=Wortel(g.som[1]); p.groen=Wortel(g.som[2]); p.blauw=Wortel(g.som[3]); p.gloed=uint8_t(std::lround(gloed*255.)); p.wuif=uint8_t(std::lround(wuif*255.)); return p;
    }
    static void Vier(Laag& uit,const Punt (&p)[4],bool om)
    {
        // Corners 0 (left top), 1 (right top), 2 (left bottom), 3 (right bottom), seen from outside.
        const int32_t n=int32_t(uit.punt.size()); uit.punt.insert(uit.punt.end(),p,p+4);
        if(om) uit.hoek.insert(uit.hoek.end(),{n,n+1,n+2,n+1,n+3,n+2}); else uit.hoek.insert(uit.hoek.end(),{n,n+1,n+3,n,n+3,n+2});
    }
    // The light in the corner (cu,cv) of a side, in the layer of air before it.
    Glans Hoek(int i,int j,int k,int kant,int cu,int cv,double& dicht) const
    {
        const Kantje& q=Kant[kant]; const int a=i+q.n[0],b=j+q.n[1],c=k+q.n[2],su=cu?1:-1,sv=cv?1:-1;
        const auto cel=[&](int du,int dv) { return Bij(a+q.u[0]*du*su+q.v[0]*dv*sv,b+q.u[1]*du*su+q.v[1]*dv*sv,c+q.u[2]*du*su+q.v[2]*dv*sv); };
        const int plek[4]={cel(0,0),cel(1,0),cel(0,1),cel(1,1)}; bool vol[4]; for(int n=0;n<4;n++) vol[n]=Van(f.cel[plek[n]]).Dicht();
        if(vol[1] && vol[2]) vol[3]=true;
        Glans g{}; int telt=0; for(int n=0;n<4;n++) { if(vol[n] && n) continue; const Glans l=Uit_(f.licht[plek[n]]); for(int e=0;e<4;e++) g.som[e]+=l.som[e]; ++telt; }
        dicht=Rand_[vol[1]+vol[2]+vol[3]]; for(double& e:g.som) e*=dicht/telt;
        return g;
    }
    // One side of a block: a part of it, from (u0,v0) to (u1,v1), and `in` metres back from where it would lie.
    void Zijde(Laag& uit,int i,int j,int k,int kant,int tegel,double gloed,double wuif,double u0=0.,double v0=0.,double u1=1.,double v1=1.,double in=0.,bool zacht=true) const
    {
        const Kantje& q=Kant[kant]; Punt p[4]; double d[4]={1.,1.,1.,1.}; const Glans hier=Uit_(f.licht[zacht?Bij(i+q.n[0],j+q.n[1],k+q.n[2]):Bij(i,j,k)]);
        for(int c=0;c<4;c++) {
            const double u=c&1?u1:u0,v=c&2?v1:v0;
            p[c]=Maak(i+q.o[0]+q.u[0]*u+q.v[0]*v-q.n[0]*in,j+q.o[1]+q.u[1]*u+q.v[1]*v-q.n[1]*in,k+q.o[2]+q.u[2]*u+q.v[2]*v-q.n[2]*in,u,v,kant,tegel,zacht?Hoek(i,j,k,kant,c&1,c>>1,d[c]):hier,gloed,wuif);
        }
        if(const uint8_t nat=f.diep[Bij(i+q.n[0],j+q.n[1],k+q.n[2])]) for(Punt& e:p) e.nat=nat;                 // what lies under water has its colour, the deeper the bluer
        Vier(uit,p,d[0]+d[3]<d[1]+d[2]);
    }
    void Kist_(Laag& uit,const Aard& a,int i,int j,int k,const double (&b)[6]) const // a box that is smaller than its cell, lit by the light in it
    {
        const double gl=a.licht?.9:0.;
        for(int s=0;s<6;s++) {
            const Kantje& q=Kant[s]; Punt p[4]; const Glans g=Uit_(f.licht[Bij(i,j,k)]);
            for(int c=0;c<4;c++) {
                double w[3]; for(int e=0;e<3;e++) { const int r=q.n[e]?(q.n[e]>0?1:0):((q.u[e]?(c&1?q.u[e]:-q.u[e]):(c&2?q.v[e]:-q.v[e]))>0?1:0); w[e]=b[e+3*r]; }
                const double t[3]={w[0]-i,w[1]-j,w[2]-k},u=q.u[0]?(q.u[0]>0?t[0]:1.-t[0]):(q.u[1]>0?t[1]:1.-t[1]),v=q.v[2]?1.-t[2]:(q.v[1]>0?t[1]:1.-t[1]);
                p[c]=Maak(w[0],w[1],w[2],u,v,s,s==0?a.boven:s==1?a.onder:a.zij,g,gl,0.);
            }
            Vier(uit,p,false);
        }
    }
};
}

void Naai(const Grond& g,const Schijnsel& s,int si,int sj,int sk,Net& uit)
{
    uit.vol.Leeg(); uit.gaten.Leeg(); uit.nat.Leeg();
    const int i0=si*Stuk,j0=sj*Stuk,k0=sk*Stuk; static thread_local Kader f; bool iets=false;
    for(int k=-1;k<=Stuk;k++) for(int j=-1;j<=Stuk;j++) for(int i=-1;i<=Stuk;i++) { const int p=Bij(i,j,k); f.cel[p]=g.At(i0+i,j0+j,k0+k); f.licht[p]=s.At(i0+i,j0+j,k0+k); iets|=f.cel[p]!=0;
        int nat=0; if(f.cel[p]==Water) while(nat<12 && g.At(i0+i,j0+j,k0+k+nat)==Water) ++nat; f.diep[p]=uint8_t(nat); }
    if(!iets) return;
    const Schrijver w{f,double(i0),double(j0),Onder+k0};
    for(int k=0;k<Stuk;k++) for(int j=0;j<Stuk;j++) for(int i=0;i<Stuk;i++) {
        const uint8_t b=f.cel[Bij(i,j,k)]; if(!b) continue;
        const Aard& a=Van(b); const double gl=a.licht?(b>=GlimRood && b<=GlimPaars?.45:b==PompoenLach?.55:b==SteenKristal?.5:.9):0.;
        const auto buur=[&](int kant) { return f.cel[Bij(i+Kant[kant].n[0],j+Kant[kant].n[1],k+Kant[kant].n[2])]; };
        const auto tegel=[&](int kant) { return int(kant==0?a.boven:kant==1?a.onder:a.zij); };
        switch(a.vorm) {
        case Vorm::Vol: case Vorm::Loof:
            for(int q=0;q<6;q++) if(!Van(buur(q)).Dicht()) w.Zijde(uit.vol,i,j,k,q,tegel(q),gl,a.vorm==Vorm::Loof?.35:0.);
            break;
        case Vorm::Ruit:
            for(int q=0;q<6;q++) if(const uint8_t n=buur(q);n!=b && !Van(n).Dicht()) w.Zijde(uit.gaten,i,j,k,q,tegel(q),gl,0.);
            break;
        case Vorm::Half:
            w.Zijde(uit.vol,i,j,k,0,tegel(0),gl,0.,0.,0.,1.,1.,.5,false);
            if(!Van(buur(1)).Dicht()) w.Zijde(uit.vol,i,j,k,1,tegel(1),gl,0.);
            for(int q=2;q<6;q++) if(const Aard& n=Van(buur(q));!n.Dicht() && n.vorm!=Vorm::Half) w.Zijde(uit.vol,i,j,k,q,tegel(q),gl,0.,0.,.5,1.,1.,0.,false);
            break;
        case Vorm::Paal: {
            double u[2][6]; const int n=Dozen(g,i0+i,j0+j,k0+k,u);
            for(int q=0;q<n;q++) {
                if(n==2 && q==1 && u[1][1]==j0+j+.38 && u[1][4]==j0+j+.62) continue;                                   // a post that reaches out one way only is one box
                if(n==2 && q==0 && u[0][0]==i0+i+.38 && u[0][3]==i0+i+.62 && (u[1][1]!=j0+j+.38 || u[1][4]!=j0+j+.62)) continue;
                double t[6]={u[q][0]-i0,u[q][1]-j0,u[q][2]-Onder-k0,u[q][3]-i0,u[q][4]-j0,u[q][5]-Onder-k0};
                const bool dun=b==Hek && ((q==0 && (t[0]<=i+.01 || t[3]>=i+.99)) || (q==1 && (t[1]<=j+.01 || t[4]>=j+.99)));
                if(dun) { // two rails, and the post itself
                    const double e=q?.0:.05,h=q?.05:.0; for(double z:{.28,.68}) { const double r[6]={t[0]+h,t[1]+e,k+z,t[3]-h,t[4]-e,k+z+.18}; w.Kist_(uit.vol,a,i,j,k,r); }
                    if(q==0 || u[0][0]==i0+i+.38) { const double r[6]={i+.38,j+.38,double(k),i+.62,j+.62,k+1.}; w.Kist_(uit.vol,a,i,j,k,r); }
                } else w.Kist_(uit.vol,a,i,j,k,t);
            }
            break; }
        case Vorm::Plat:
            if(b==Spoor) {
                // Rails lie the way they go: on to the one beside them, round a corner, and up to the one that lies a block higher.
                constexpr int R[4][2]={{1,0},{-1,0},{0,1},{0,-1}}; bool heen[4]={}; int op=-1; for(int d=0;d<4;d++) for(int h=-1;h<=1;h++) if(f.cel[Bij(i+R[d][0],j+R[d][1],k+h)]==Spoor) { heen[d]=true; if(h==1) op=d; }
                const bool ew=heen[0]||heen[1],ns=heen[2]||heen[3],bocht=op<0 && ew && ns && heen[0]!=heen[1] && heen[2]!=heen[3],dwars=op>=0?op<2:ew && (!ns || (heen[0] && heen[1])); const Glans l=Uit_(f.licht[Bij(i,j,k)]); Punt p[4];
                for(int c=0;c<4;c++) {
                    const Kantje& q=Kant[0]; const double cu=c&1?1.:0.,cv=c&2?1.:0.,x=q.o[0]+q.u[0]*cu+q.v[0]*cv,y=q.o[1]+q.u[1]*cu+q.v[1]*cv,t=op==0?x:op==1?1.-x:op==2?y:op==3?1.-y:0.;
                    p[c]=w.Maak(i+x,j+y,k+.06+t*.98,bocht?(heen[0]?x:1.-x):dwars?y:x,bocht?(heen[2]?y:1.-y):dwars?x:y,0,bocht?int(T_spoorBocht):int(a.boven),l,gl,0.);
                }
                Schrijver::Vier(uit.gaten,p,false); break;
            }
            w.Zijde(uit.gaten,i,j,k,0,tegel(0),gl,0.,0.,0.,1.,1.,.94,false); break;
        case Vorm::Kruis: {
            const Glans l=Uit_(f.licht[Bij(i,j,k)]); const uint32_t h=uint32_t((i0+i)*73856093)^uint32_t((j0+j)*19349663)^uint32_t((k0+k)*83492791); const double dx=((h>>4&15)/15.-.5)*.28,dy=((h>>9&15)/15.-.5)*.28;       // not all of them in a row
            for(int q=0;q<2;q++) { Punt p[4]; for(int c=0;c<4;c++) { const double t=c&1?.92:.08; p[c]=w.Maak(i+t+dx,j+(q?1.-t:t)+dy,k+(c&2?0.:1.),c&1?1.:0.,c&2?1.:0.,6,a.zij,l,gl*.7,c&2?0.:1.); } Schrijver::Vier(uit.gaten,p,false); }
            break; }
        case Vorm::Nat: {
            // Its surface lies a little lower than the block; where it falls it is as wide as the block. Lava is no window: it goes with what is solid.
            Laag& in=b==Lava?uit.vol:uit.nat; const bool onder=f.cel[Bij(i,j,k+1)]==b; const double top=onder?1.:.88;
            for(int q=0;q<6;q++) {
                const uint8_t n=buur(q); const Aard& na=Van(n); if(n==b || na.Dicht()) continue;
                if(q==0) { w.Zijde(in,i,j,k,0,tegel(0),gl,1.,0.,0.,1.,1.,1.-top,b==Lava); continue; }
                if(q>1 && k0+k<Vloed && n==Lucht) continue;                                                            // the sea lies against it
                w.Zijde(in,i,j,k,q,tegel(q),gl,1.,0.,q==1?0.:1.-top,1.,1.,0.,b==Lava);
            }
            break; }
        default: break;
        }
    }
}

// Under the island: from its lowest layer down to the bed of the sea, seen when he dives beside it.
void Rok(std::vector<Punt>& punt,std::vector<int32_t>& hoek,const Grond& g,double (*bed)(double,double),double x0,double y0)
{
    for(int j=0;j<Breed;j++) for(int i=0;i<Breed;i++) {
        if(!g.Vast(i,j,0)) continue;
        for(int q=2;q<6;q++) {
            const Kantje& s=Kant[q]; if(g.Vast(i+s.n[0],j+s.n[1],0)) continue;
            Punt p[4]; for(int c=0;c<4;c++) {
                const double u=c&1,x=i+s.o[0]+s.u[0]*u,y=j+s.o[1]+s.u[1]*u,laag=std::min(Onder-1.,bed(x0+x,y0+y)-1.5),z=c&2?laag:Onder;
                p[c]=Punt{float(x),float(y),float(z),float(u),float(Onder-z),uint8_t(q),uint8_t(T_steenDonker),uint8_t(c&2?90:170),0,0,0,0,0};
            }
            Laag l; Schrijver::Vier(l,p,false); const int32_t n=int32_t(punt.size()); punt.insert(punt.end(),l.punt.begin(),l.punt.end()); for(int32_t h:l.hoek) hoek.push_back(n+h);
        }
    }
}

void Plattegrond(const Grond& g,std::vector<uint32_t>& uit)
{
    uit.assign(size_t(Plaat*Plaat),0u); std::vector<int16_t> hoog(size_t(Breed*Breed),int16_t(-1)); const auto& alles=g.Alles();
    for(int j=0;j<Breed;j++) for(int i=0;i<Breed;i++) for(int k=Hoog-1;k>=0;k--) {
        const uint8_t s=alles[size_t(Plek(i,j,k))]; if(s==Lucht) continue; const Vorm v=Van(s).vorm; if(v==Vorm::Kruis || v==Vorm::Leeg) continue;
        hoog[size_t(j*Breed+i)]=int16_t(k); break; }
    const auto Op=[&](int i,int j) { return i<0||j<0||i>=Breed||j>=Breed?-1:int(hoog[size_t(j*Breed+i)]); };
    for(int j=0;j<Breed;j++) for(int i=0;i<Breed;i++) {
        const int k=Op(i,j); if(k<0) continue; const uint8_t s=alles[size_t(Plek(i,j,k))]; const uint32_t c=Van(s).kruimel; const bool nat=Van(s).vorm==Vorm::Nat;
        // The sun stands in the north-west, as on every map: what rises towards it is light, what falls away from it is dark.
        const double op=nat?0.:std::clamp((k-Op(i-1,j))*.5+(k-Op(i,j-1))*.5,-2.5,2.5),licht=(.93+.075*op)*(.9+.2*k/double(Hoog)); uint32_t u=255u; if(Onder+k<-1 && !nat) u=50u;
        uint32_t uitkomst=u<<24; for(int n=0;n<3;n++) uitkomst|=uint32_t(std::clamp(double(c>>(8*n)&255u)*licht,0.,255.))<<(8*n);
        uit[size_t((j+4)*Plaat+i+4)]=uitkomst; }
}
}
