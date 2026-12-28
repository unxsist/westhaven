// Walking, jumping, swimming and sliding through blocks: IslandBlokIn.h says what his body is. Everything here works on whatever he has built or dug, so it
// never counts on the island being as it was made.
#include "IslandBlokIn.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr double Geen=-99.,Val=16.;
int Vl(double v) { return int(std::floor(v)); }
double Klem(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Naar(double v,double doel,double stap) { return v<doel?std::min(doel,v+stap):std::max(doel,v-stap); }
double Zacht(double t) { t=Klem(t,0.,1.); return t*t*(3.-2.*t); }

struct Boxen { double b[2][6]; int n; };
Boxen Van_(const Grond& g,int i,int j,int k) { Boxen q; q.n=Dozen(g,i,j,k,q.b); return q; }
bool Raakt(const double (&b)[6],double x,double y,double half) { return x+half>b[0]+1.e-9 && x-half<b[3]-1.e-9 && y+half>b[1]+1.e-9 && y-half<b[4]-1.e-9; }

// Is the body, here and from z up to z+hoog, against something in this one column?
bool KolomVrij(const Grond& g,int i,int j,double x,double y,double half,double z,double top)
{
    for(int k=Vl(z-Onder);k<=Vl(top-Onder-1.e-9);k++) { const Boxen q=Van_(g,i,j,k); for(int n=0;n<q.n;n++) if(q.b[n][2]<top-1.e-9 && q.b[n][5]>z+1.e-9 && Raakt(q.b[n],x,y,half)) return false; }
    return true;
}

// The highest level in this column, not above `hoogst`, on which he can stand upright. A post or a fence carries nobody who walks: it is a thing to go round.
double Niveau(const Grond& g,int i,int j,double hoogst,double laagst,double hoog=Lang-.05)
{
    for(int k=std::min(Vl(hoogst-Onder),Hoog-1);k>=-1;k--) {
        const uint8_t s=g.At(i,j,k); const Aard& a=Van(s); if(!a.Vast() || a.vorm==Vorm::Paal) continue;
        const double top=Onder+k+a.Top(); if(top>hoogst+1.e-9) continue;
        if(top<laagst) return Geen;
        bool vrij=true; for(int q=Vl(top-Onder+1.e-6);q<=Vl(top+hoog-Onder-1.e-6) && vrij;q++) { const Aard& b=Van(g.At(i,j,q)); if(b.Vast() && b.vorm!=Vorm::Paal && Onder+q+b.Top()>top+1.e-6) vrij=false; }
        if(vrij) return top;
    }
    return Geen;
}

double Ver(double x,double y,int i,int j) { return std::hypot(std::max({double(i)-x,x-i-1.,0.}),std::max({double(j)-y,y-j-1.,0.})); }

// What carries him here when he walks on level `grond`: with a gentle slope before and behind every step of one block.
double Steun(const Grond& g,double x,double y,double grond,bool klimt)
{
    double best=Geen; const int ci=Vl(x),cj=Vl(y);
    for(int j=cj-1;j<=cj+1;j++) for(int i=ci-1;i<=ci+1;i++) {
        const double d=Ver(x,y,i,j); if(d>.75) continue;
        const double l=Niveau(g,i,j,grond+(klimt || d<=0.?Stap:.1),grond-Stap-.01); if(l<=Geen) continue;
        const double h=l-grond;
        if(h>.05) { const double breed=.30+.45*std::min(1.,h); if(d<breed) best=std::max(best,grond+h*Zacht(1.-d/breed)); }
        else if(d<=0. || (h>-.05 && d<.2)) best=std::max(best,l);
    }
    return best;
}

// May the middle of his body be here, while he walks on level `grond`?
bool Kan(const Grond& g,double x,double y,double grond,bool klimt)
{
    for(int j=Vl(y-Dun);j<=Vl(y+Dun-1.e-9);j++) for(int i=Vl(x-Dun);i<=Vl(x+Dun-1.e-9);i++) {
        const double l=Niveau(g,i,j,grond+(klimt?Stap:.1),grond-.05);
        if(l>Geen) { if(!KolomVrij(g,i,j,x,y,Dun,l+.02,l+Lang-.05)) return false; }           // a post may stand in it
        else if(!KolomVrij(g,i,j,x,y,Dun,grond+.05,grond+Lang-.05)) return false;
    }
    return true;
}

// Is there room for his head and shoulders when his feet are on z?
bool Kop(const Grond& g,double x,double y,double z)
{
    for(int j=Vl(y-Dun);j<=Vl(y+Dun-1.e-9);j++) for(int i=Vl(x-Dun);i<=Vl(x+Dun-1.e-9);i++) if(!KolomVrij(g,i,j,x,y,Dun,z+1.1,z+Lang-.02)) return false;
    return true;
}

bool NatHier(const Grond& g,double x,double y,double z) { return g.Nat(Vl(x),Vl(y),Vl(z-Onder)); }
// On ice: which way is down? The nearest lower ice, seen over the ice itself.
void Bergaf(const Grond& g,Voeten& v)
{
    const int ci=Vl(v.x),cj=Vl(v.y),ck=Vl(v.grond-Onder-.5),merk=Plek(Klem(ci,0,Breed-1),Klem(cj,0,Breed-1),Klem(ck,0,Hoog-1));
    if(v.glcel==merk) return;
    v.glcel=merk; v.glx=v.gly=0.;
    struct P { int i,j,uit; }; P rij[290]; uint8_t gezien[17][17]={}; int a=0,n=0; rij[n++]={ci,cj,-1}; gezien[8][8]=1; double sx=0.,sy=0.; int telt=0,laag=0;
    const int stap[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    const auto glad=[&](int i,int j) { return g.At(i,j,ck)==Ijs && !g.Vast(i,j,ck+1); };
    const auto lager=[&](int i,int j) { return !g.Vast(i,j,ck) && !g.Vast(i,j,ck+1) && (g.At(i,j,ck-1)==Ijs || (ck>1 && !g.Vast(i,j,ck-1) && g.At(i,j,ck-2)==Ijs)); };
    while(a<n && !(telt && a>=laag)) {
        const int hier=a; const P p=rij[a++];
        for(const auto& s:stap) {
            const int i=p.i+s[0],j=p.j+s[1],u=i-ci+8,w=j-cj+8; if(u<0 || w<0 || u>16 || w>16 || gezien[w][u]) continue;
            if(s[0] && s[1]) { const auto open=[&](int x,int y) { return glad(x,y) || lager(x,y); }; if(!open(p.i+s[0],p.j) || !open(p.i,p.j+s[1])) continue; }      // not through the corner of a wall
            if(glad(i,j)) { gezien[w][u]=1; if(n<290) rij[n++]={i,j,hier}; }
            else if(lager(i,j)) {
                gezien[w][u]=1; if(!telt) laag=n;
                // The way there leads round corners: he heads for a place at most three steps along it.
                int keten[40],lang=0; for(int q=hier;q>0 && lang<40;q=rij[q].uit) keten[lang++]=q;
                const int x=lang>=3?rij[keten[lang-3]].i:i,y=lang>=3?rij[keten[lang-3]].j:j; const double l=std::hypot(x-ci,y-cj); sx+=(x-ci)/l; sy+=(y-cj)/l; ++telt;
            }
        }
    }
    if(const double l=std::hypot(sx,sy);telt && l>.1) { v.glx=sx/l; v.gly=sy/l; }
}

// The short way aside to where his body does fit at height z: a small step of it. False: there is none within a block.
bool Opzij(const Grond& g,Voeten& v,double z,double dt)
{
    double beste=1.e9,bx=v.x,by=v.y; for(int d=0;d<16;d++) for(double r:{.05,.15,.3,.5,.7,.82}) { const double a=d*.39269908,x=v.x+std::cos(a)*r,y=v.y+std::sin(a)*r; if(r<beste && Past(g,x,y,z)) { beste=r; bx=x; by=y; } }
    if(beste>1.) return false;
    const double stap=std::min(1.,5.*dt/beste); v.x+=(bx-v.x)*stap; v.y+=(by-v.y)*stap; return true;
}

void Lucht_(const Grond& g,Voeten& v,double nx,double ny,double dt) // off the ground: a body that slides along what it touches, and pulls itself up where that is possible
{
    const auto vrij=[&](double x,double y) { return Past(g,x,y,v.z+.02); };
    const double ox=v.x,oy=v.y;
    if(vrij(nx,ny)) { v.x=nx; v.y=ny; return; }
    if(!vrij(ox,oy)) { // something is where he is (he put it there, or stepped off an edge): out of it, the short way
        if(Opzij(g,v,v.z+.02,dt)) return;
        if(vrij(nx,ny)) { v.x=nx; v.y=ny; }
        return;
    }
    // Onto the edge before him, when his feet are nearly there.
    if(v.vz<3.5) for(int j=Vl(ny-Dun);j<=Vl(ny+Dun);j++) for(int i=Vl(nx-Dun);i<=Vl(nx+Dun);i++) {
        const double l=Niveau(g,i,j,v.z+.72,v.z-.02); if(l<=Geen || l<v.z+.02 || Ver(ox,oy,i,j)<=0.) continue;
        if(!Kan(g,nx,ny,l,false)) continue;
        // A step on the bottom of the lake: he swims up over it, and stays a swimmer.
        if(v.zwemt && Spiegel(g,nx,ny,l+.95)>Geen) { v.vz=std::max(v.vz,std::min(2.6,(l+.1-v.z)*9.)); return; }
        v.x=nx; v.y=ny; v.grond=l; v.los=false; v.zwemt=false; v.vz=0.; v.stoot|=Op; return;
    }
    if(vrij(nx,oy)) { v.x=nx; v.vy=0.; } else if(vrij(ox,ny)) { v.y=ny; v.vx=0.; } else v.vx=v.vy=0.;
}
}

int Dozen(const Grond& g,int i,int j,int k,double (&u)[2][6])
{
    const uint8_t s=g.At(i,j,k); const Aard& a=Van(s); if(!a.Vast()) return 0;
    const double z=Onder+k; const auto zet=[&](int n,double x0,double y0,double x1,double y1,double h) { u[n][0]=i+x0; u[n][1]=j+y0; u[n][2]=z; u[n][3]=i+x1; u[n][4]=j+y1; u[n][5]=z+h; };
    if(a.vorm!=Vorm::Paal) { zet(0,0.,0.,1.,1.,a.Top()); return 1; }
    if(s!=Hek) { zet(0,.3,.3,.7,.7,1.); return 1; }
    const auto vast=[&](int x,int y) { const uint8_t b=g.At(x,y,k); return b==Hek || Van(b).vorm==Vorm::Vol; };
    zet(0,vast(i-1,j)?0.:.38,.38,vast(i+1,j)?1.:.62,.62,1.); zet(1,.38,vast(i,j-1)?0.:.38,.62,vast(i,j+1)?1.:.62,1.);
    return 2;
}

bool Past(const Grond& g,double x,double y,double z,double hoog,double half)
{
    for(int j=Vl(y-half);j<=Vl(y+half-1.e-9);j++) for(int i=Vl(x-half);i<=Vl(x+half-1.e-9);i++) if(!KolomVrij(g,i,j,x,y,half,z,z+hoog)) return false;
    return true;
}

bool Dicht(const Grond& g,double x,double y,double z,double r,double hoog)
{
    for(int j=Vl(y-r);j<=Vl(y+r);j++) for(int i=Vl(x-r);i<=Vl(x+r);i++) for(int k=Vl(z-Onder);k<=Vl(z+hoog-Onder-1.e-9);k++) {
        const Boxen q=Van_(g,i,j,k); for(int n=0;n<q.n;n++) { const auto& b=q.b[n]; if(b[2]>=z+hoog || b[5]<=z) continue; if(std::hypot(std::max({b[0]-x,x-b[3],0.}),std::max({b[1]-y,y-b[4],0.}))<r) return true; }
    }
    return false;
}

double Stahoogte(const Grond& g,double x,double y,double z)
{
    const int i=Vl(x),j=Vl(y); if(i<0 || j<0 || i>=Breed || j>=Breed) return Geen;
    for(int k=std::min(Hoog-1,Vl(z+.6-Onder));k>=0;k--) { const Aard& a=Van(g.At(i,j,k)); if(!a.Vast() || a.vorm==Vorm::Paal) continue; const double t=Onder+k+a.Top(); if(t<=z+.6) return t; }
    return Geen;
}

double Rijhoogte(const Grond& g,double x,double y,double z)
{
    constexpr double r=1.35;
    const double mid=Stahoogte(g,x,y,z+.5); if(mid<=Geen) return Geen;
    double som=0.,deel=0.;
    for(int j=Vl(y-r);j<=Vl(y+r);j++) for(int i=Vl(x-r);i<=Vl(x+r);i++) {
        const double b=(std::min(x+r,i+1.)-std::max(x-r,double(i)))*(std::min(y+r,j+1.)-std::max(y-r,double(j))); if(b<=0.) continue;
        const double h=Stahoogte(g,i+.5,j+.5,mid+.5); if(h<=Geen || std::abs(h-mid)>1.05) continue;
        if(g.Vast(i,j,Vl(h-Onder+.01)) && Van(g.At(i,j,Vl(h-Onder+.01))).Top()+Onder+Vl(h-Onder+.01)>h+.3) continue;       // the foot of a wall is no slope
        som+=h*b; deel+=b;
    }
    return deel>0.?som/deel:mid;
}

// The levels round here that wheels can get to block by block, each a little wider than it is, and then the mean of them, the nearest the most. Nothing in it jumps: not when his middle comes over the next block, not at
// the end of the stair. What is two blocks higher or lower does not count: that is a wall, or a cliff that he drives off.
double Wielhoogte(const Grond& g,double x,double y,double z,double r)
{
    constexpr int N=5,M=2*N+1; r=Klem(r,1.,N-1.); const int ci=Vl(x),cj=Vl(y),n=std::min(N,int(std::ceil(r))+1); const double mid=Stahoogte(g,x,y,z+.5); if(mid<=Geen) return Geen;
    double h[M][M],d[M][M]; for(auto& e:h) for(double& v:e) v=Geen;
    struct P { int a,b; } rij[M*M]; int kop=0,staart=0; rij[staart++]={0,0}; h[N][N]=mid;
    while(kop<staart) {
        const P p=rij[kop++]; const double l=h[p.b+N][p.a+N];
        for(const P s:{P{1,0},P{-1,0},P{0,1},P{0,-1}}) {
            const int a=p.a+s.a,b=p.b+s.b; if(std::abs(a)>n || std::abs(b)>n || h[b+N][a+N]>Geen) continue;
            const double q=Stahoogte(g,ci+a+.5,cj+b+.5,l+.5); if(q<=Geen || std::abs(q-l)>1.05) continue;
            const int k=Vl(q-Onder+.01); if(g.Vast(ci+a,cj+b,k) && Van(g.At(ci+a,cj+b,k)).Top()+Onder+k>q+.3) continue;      // the foot of a wall
            h[b+N][a+N]=q; rij[staart++]={a,b};
        }
    }
    for(int b=-n;b<=n;b++) for(int a=-n;a<=n;a++) { double m=Geen; if(h[b+N][a+N]>Geen) for(int v=std::max(-n,b-1);v<=std::min(n,b+1);v++) for(int u=std::max(-n,a-1);u<=std::min(n,a+1);u++) m=std::max(m,h[v+N][u+N]); d[b+N][a+N]=m; }
    // How much of a tent of `r` to either side stands over one block.
    const auto tent=[r](double t) { t=Klem(t/r,-1.,1.); return t<0.?.5*(1.+t)*(1.+t):1.-.5*(1.-t)*(1.-t); }; double wx[M],wy[M]; for(int a=-n;a<=n;a++) { wx[a+N]=tent(ci+a+1.-x)-tent(ci+a-x); wy[a+N]=tent(cj+a+1.-y)-tent(cj+a-y); }
    double som=0.,deel=0.; for(int b=-n;b<=n;b++) for(int a=-n;a<=n;a++) if(const double w=wx[a+N]*wy[b+N];w>0. && d[b+N][a+N]>Geen) { som+=w*d[b+N][a+N]; deel+=w; } return deel>1.e-9?som/deel:mid;
}

// Does a ride that takes blocks for a slope stand against something there: what its wheels cannot reach a block at a time, or a roof that is too low over what they can reach.
bool Wieldicht(const Grond& g,double x,double y,double z,double r,double tall,double laag)
{
    constexpr int N=5,M=2*N+1; const int ci=Vl(x),cj=Vl(y),n=std::min(N,int(std::ceil(r))+1); double mid=Stahoogte(g,x,y,z+1.2); if(mid<=Geen || mid<z-2.) mid=z;
    double h[M][M]; for(auto& e:h) for(double& v:e) v=Geen;
    struct P { int a,b; } rij[M*M]; int kop=0,staart=0; rij[staart++]={0,0}; h[N][N]=mid;
    while(kop<staart) {
        const P p=rij[kop++]; const double l=h[p.b+N][p.a+N];
        for(const P s:{P{1,0},P{-1,0},P{0,1},P{0,-1}}) {
            const int a=p.a+s.a,b=p.b+s.b; if(std::abs(a)>n || std::abs(b)>n || h[b+N][a+N]>Geen) continue;
            const double q=Stahoogte(g,ci+a+.5,cj+b+.5,l+1.1); if(q<=Geen || q>l+1.05 || q<l-3.) continue;
            h[b+N][a+N]=q; rij[staart++]={a,b};
        }
    }
    for(int b=-n;b<=n;b++) for(int a=-n;a<=n;a++) {
        const double dx=std::max({ci+a-x,x-(ci+a+1.),0.}),dy=std::max({cj+b-y,y-(cj+b+1.),0.}); if(dx*dx+dy*dy>=r*r) continue;
        const double l=h[b+N][a+N],van=l>Geen?std::max(l+.6,z+.6):z+laag,tot=l>Geen?std::max(l,z)+tall-.35:z+tall; for(int k=Vl(van-Onder+.001);k<=Vl(tot-Onder-.001);k++) if(g.Vast(ci+a,cj+b,k) && Onder+k+Van(g.At(ci+a,cj+b,k)).Top()>van) return true;
    }
    return false;
}

bool Uitweg(const Grond& g,double x,double y,double z,double& ux,double& uy,double& uz)
{
    const int ci=Vl(x),cj=Vl(y); double beste=1.e9;
    for(int r=0;r<=40;r++) {
        if(beste<r) break;
        for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i+=(std::abs(j)==r || r==0)?1:2*r) {
            const int a=ci+i,b=cj+j; if(a<0 || b<0 || a>=Breed || b>=Breed) continue;
            for(double van=z+12.;van>-3.;) {
                const double l=Niveau(g,a,b,van,-2.5); if(l<=Geen) break;
                van=l-.6;
                if(NatHier(g,a+.5,b+.5,l+.1) || g.At(a,b,Vl(l+.1-Onder))==Lava || g.At(a,b,Vl(l-.1-Onder))==Lava || !Past(g,a+.5,b+.5,l+.02)) continue;
                const double d=std::hypot(a+.5-x,b+.5-y)+std::abs(l-z)*(l>z?.9:.6); if(d<beste) { beste=d; ux=a+.5; uy=b+.5; uz=l; }
            }
        }
    }
    return beste<1.e8;
}

void Loop(const Grond& g,Voeten& v,const Wil& w,double dt)
{
    v.stoot=0;
    // Lava lifts him out: a high hop towards the nearest dry place. His own steering waits until he is down.
    if(v.hup>0.) v.hup-=dt;
    if(v.hup<=0.) for(double h:{.1,.6}) if(g.At(Vl(v.x),Vl(v.y),Vl(v.z+h-Onder))==Lava) {
        double ux=v.x,uy=v.y,uz=v.z; Uitweg(g,v.x,v.y,v.z+.5,ux,uy,uz);
        const double op=std::max(8.6,std::sqrt(2.*Val*(std::max(0.,uz-v.z)+1.4))),tijd=op/Val+std::sqrt(std::max(.1,2.*(op*op/(2.*Val)-(uz-v.z))/Val));
        v.vz=op; v.vx=(ux-v.x)/tijd; v.vy=(uy-v.y)/tijd; v.hup=tijd-.05; v.los=true; v.zwemt=false; v.stoot|=Heet; break;
    }
    const bool stuurt=v.hup<=0.;
    // In the water?
    const double spiegel=Spiegel(g,v.x,v.y,v.z+(v.zwemt?.9:.95)); v.water=spiegel>Geen?spiegel:Spiegel(g,v.x,v.y,v.z+.1);
    if(!v.zwemt && spiegel>Geen && spiegel-v.z>.95 && stuurt && v.vz<=0.) {
        // Deep enough to swim, and no floor right under his feet that carries him.
        v.zwemt=true; if(v.los && v.vz<-2.) { v.stoot|=Plons; v.klap=-v.vz; } v.vz*=.45; v.los=false; v.glij=0.;
    }
    if(v.zwemt) {
        if(v.water<=Geen) { v.zwemt=false; v.los=true; }
        else {
            const double diep=v.water-v.z-1.; double wil=w.op*(w.op>0.?3.6:3.2);
            if(std::abs(w.op)<.2) wil=diep>3.?-.6:diep>.05?.9:0.;                                 // near the surface he comes up, in a high fall he sinks slowly
            if(diep<.3 && w.op>-.2) { v.vz+=((v.water-1.-v.z)*26.-v.vz*6.5)*dt; }
            else v.vz=Naar(v.vz,wil,11.*dt);
            v.vx=Naar(v.vx,w.vx,8.*dt); v.vy=Naar(v.vy,w.vy,8.*dt);
            const double nx=v.x+v.vx*dt,ny=v.y+v.vy*dt; 
            if(w.spring && diep<.5 && Kop(g,v.x,v.y,v.z+.12)) { v.vz=6.4; v.zwemt=false; v.los=true; v.stoot|=Plons; v.klap=2.; }
            // A bank before him: out of the water by himself.
            bool eruit=false;
            if(diep<.6 && std::hypot(w.vx,w.vy)>.4 && !Past(g,nx,ny,v.z+.02)) {
                const double l_=std::hypot(w.vx,w.vy),vx=v.x+w.vx/l_*.45,vy=v.y+w.vy/l_*.45; const double l=Niveau(g,Vl(vx),Vl(vy),v.water+1.3,v.z+.05);
                if(l>Geen && Kan(g,vx,vy,l,false)) { v.grond=l; v.zwemt=v.los=false; v.vz=0.; v.stoot|=Op; v.x+=(vx-v.x)*.25; v.y+=(vy-v.y)*.25; eruit=true; }
            }
            if(!eruit && !v.los) {
                Lucht_(g,v,nx,ny,dt);
                if(!v.zwemt) return;
                double nz=v.z+v.vz*dt;
                const bool past=Past(g,v.x,v.y,v.z+.02);
                if(v.vz>0. && ((!Past(g,v.x,v.y,nz+.02) && past) || !Kop(g,v.x,v.y,nz))) { nz=v.z; v.vz=0.; }
                // Walled in under water by blocks that came right where he swims: out of it.
                if(past) v.klem=0.; else if((v.klem+=dt)>.4) { double ux,uy,uz; if(Uitweg(g,v.x,v.y,v.z,ux,uy,uz)) { v.x=ux; v.y=uy; v.z=v.grond=uz; v.zwemt=v.los=false; v.vz=0.; v.klem=0.; ++v.bevrijd; v.stoot|=Los; return; } }
                const double bodem=Stahoogte(g,v.x,v.y,v.z); if(nz<bodem) { nz=std::min(bodem,v.z+4.*dt); v.vz=std::max(0.,v.vz); }
                v.z=nz;
                // Shallow: his feet find the bottom.
                if(const double l=Niveau(g,Vl(v.x),Vl(v.y),v.z+.6,v.z-.3);l>Geen && v.water-l<.98 && Kan(g,v.x,v.y,l,false)) { v.zwemt=false; v.los=false; v.grond=l; v.vz=0.; }
                return;
            }
        }
    }
    const double wade=v.water>Geen?Klem((v.water-v.z)/.95,0.,1.):0.;
    // On ice he keeps going, and downhill he goes faster by himself.
    const bool opIjs=!v.los && g.At(Vl(v.x),Vl(v.y),Vl(v.grond-Onder-.5))==Ijs;
    v.glij=Naar(v.glij,opIjs?1.:0.,dt*(opIjs?6.:2.5));
    if(stuurt) {
        if(opIjs) {
            Bergaf(g,v); const double v0=std::hypot(v.vx,v.vy);
            const bool af=v.glx!=0. || v.gly!=0.; const double rem=af?.14:v0>4.?.45:.9; v.vx+=(v.glx*4.6+w.vx*(af?.5:.9)-v.vx*rem)*dt; v.vy+=(v.gly*4.6+w.vy*(af?.5:.9)-v.vy*rem)*dt;
            const double nu=std::hypot(v.vx,v.vy); if(nu>12.) { v.vx*=12./nu; v.vy*=12./nu; }
        } else {
            const double grip=v.los?7.:v.glij>0.?9.:60.; v.vx=Naar(v.vx,w.vx*(1.-w.nat*wade),grip*dt); v.vy=Naar(v.vy,w.vy*(1.-w.nat*wade),grip*dt);
        }
    }
    if(!v.los) {
        const bool vaart=v.glij>.5 && std::hypot(v.vx,v.vy)>3.2;                                   // in full slide the low snow beside the ice keeps him in
        if(w.spring && !NatHier(g,v.x,v.y,v.z+1.2) && Kop(g,v.x,v.y,std::max(v.z,v.grond)+.12)) { v.vz=w.sprong; v.los=true; v.z=std::max(v.z,v.grond); }
        else {
            // Up a step he goes slower over the ground, so that he is not fired up a stair.
            const double hier=Steun(g,v.x,v.y,v.grond,!vaart),snel=std::hypot(v.vx,v.vy); double rem=1.;
            if(snel>.3 && hier>Geen) { const double straks=Steun(g,v.x+v.vx/snel*.12,v.y+v.vy/snel*.12,v.grond,!vaart); const double helt=straks>Geen?std::abs(straks-hier)/.12:0.; rem=1./std::sqrt(1.+(vaart?.12:.8)*helt*helt); }
            const double dx=v.vx*dt*rem,dy=v.vy*dt*rem;
            const auto kan=[&](double x,double y) { return Kan(g,x,y,v.grond,!vaart); };
            if(!kan(v.x,v.y)) {
                // A block came where he stands (his own, or a friend's): gently out of it, or on top of it.
                v.klem+=dt; double beste=1.e9,bx=v.x,by=v.y; for(int d=0;d<16;d++) for(double r:{.06,.15,.3,.5,.7,.82}) { const double a=d*.39269908,x=v.x+std::cos(a)*r,y=v.y+std::sin(a)*r; if(r<beste && kan(x,y)) { beste=r; bx=x; by=y; } }
                if(beste<1.) { const double s=std::min(1.,4.*dt/beste); v.x+=(bx-v.x)*s; v.y+=(by-v.y)*s; }
                else if(v.klem>.25) { double ux,uy,uz; if(Uitweg(g,v.x,v.y,v.z,ux,uy,uz)) { v.x=ux; v.y=uy; v.z=v.grond=uz; v.klem=0.; ++v.bevrijd; v.stoot|=Los; } }
            } else {
                v.klem=0.;
                if(kan(v.x+dx,v.y+dy)) { v.x+=dx; v.y+=dy; }
                else {
                    const bool byX=std::abs(dx)>1.e-9 && kan(v.x+dx,v.y),byY=std::abs(dy)>1.e-9 && kan(v.x,v.y+dy);
                    if(byX) { v.x+=dx; if(v.glij>.5) v.vy*=1.-3.*dt; } else if(byY) { v.y+=dy; if(v.glij>.5) v.vx*=1.-3.*dt; }
                    // Nearly past the corner of something: it lets him slip round.
                    const double groot=std::hypot(dx,dy),mee=byX?std::abs(dx):byY?std::abs(dy):0.;
                    if(groot>1.e-9 && mee<.5*groot) {
                        const double ux=dx/groot,uy=dy/groot; bool klaar=false;
                        for(double af:{.1,-.1,.2,-.2,.32,-.32}) { if(klaar) break; const double px=-uy*af,py=ux*af; if(!kan(v.x+px+ux*.12,v.y+py+uy*.12) || !kan(v.x+px,v.y+py)) continue; const double s=std::min(1.,.8*groot/std::abs(af)); if(kan(v.x+px*s,v.y+py*s)) { v.x+=px*s; v.y+=py*s; klaar=true; } }
                        if(!klaar && !byX && !byY) { if(v.glij>.5) { v.vx*=1.-6.*dt; v.vy*=1.-6.*dt; } }
                    }
                }
            }
            // Which level is he on now?
            const double hierna=Niveau(g,Vl(v.x),Vl(v.y),v.grond+(vaart?.1:Stap),v.grond-Stap-.01);
            if(hierna>Geen) { if(hierna>v.grond+.4) v.stoot|=Op; v.grond=hierna; }
            const double doel=Steun(g,v.x,v.y,v.grond,!vaart);
            if(doel<=Geen || doel<v.z-1.3) { v.los=true; v.vz=0.; }
            else v.z=doel>v.z?std::min(doel,v.z+(6.5+std::hypot(v.vx,v.vy))*dt):std::max(doel,v.z-std::min(18.,7.+1.3*std::hypot(v.vx,v.vy))*dt);
        }
    }
    if(v.los) {
        const double oud=v.z;
        Lucht_(g,v,v.x+v.vx*dt,v.y+v.vy*dt,dt);
        if(!v.los) return;
        v.vz-=Val*dt; if(v.vz<-30.) v.vz=-30.;
        double nz=v.z+v.vz*dt;
        if(v.vz>0. && ((!Past(g,v.x,v.y,nz+.02) && Past(g,v.x,v.y,v.z+.02)) || !Kop(g,v.x,v.y,nz))) { nz=v.z; v.vz=0.; v.stoot|=Hoofd; }
        v.z=nz;
        if(v.vz<=0.) {
            double op=Geen; int oi=0,oj=0;
            for(int j=Vl(v.y-.2);j<=Vl(v.y+.2);j++) for(int i=Vl(v.x-.2);i<=Vl(v.x+.2);i++) { const double l=Niveau(g,i,j,oud+.05,v.z-.01); if(l>op && l>Geen) { op=l; oi=i; oj=j; } }
            // Only the edge of something is under him, and there is no way down past it: he puts his foot on it.
            if((op<=Geen || Ver(v.x,v.y,oi,oj)>=.2) && !Past(g,v.x,v.y,v.z+.02)) {
                double nab=9.; for(int j=Vl(v.y-Dun);j<=Vl(v.y+Dun);j++) for(int i=Vl(v.x-Dun);i<=Vl(v.x+Dun);i++) {
                    const double l=Niveau(g,i,j,std::max(oud,v.z)+.12,v.z-.01),d=Ver(v.x,v.y,i,j); if(l<=Geen || d>=nab) continue;
                    const double s=d>.17?(d-.17)/d:0.,x=v.x+(Klem(v.x,i,i+1.)-v.x)*s,y=v.y+(Klem(v.y,j,j+1.)-v.y)*s; if(!Kan(g,x,y,l,false)) continue;
                    nab=d; op=l; oi=i; oj=j; }
                if(nab<9.) { const double s=nab>.17?(nab-.17)/nab:0.; v.x+=(Klem(v.x,oi,oi+1.)-v.x)*s; v.y+=(Klem(v.y,oj,oj+1.)-v.y)*s; }
            }
            // On top of a fence he comes to rest beside it; on a floor that leaves no room to stand he is pushed out.
            if(op>Geen && Ver(v.x,v.y,oi,oj)<.2) {
                v.z=v.grond=op; v.klap=-v.vz; v.stoot|=Neer; v.hup=0.;
                if(g.At(oi,oj,Vl(op-Onder-.5))==Stuiter) { v.vz=std::min(w.houdt?16.:12.,std::max(w.houdt?10.5:4.5,v.klap*(w.houdt?1.12:.82))); if(v.klap<1.5 && !w.houdt) { v.vz=0.; v.los=false; } else v.stoot|=Veer; }
                else { v.los=false; v.vz=0.; }
            }
            else if(!Past(g,v.x,v.y,v.z+.02)) { // his feet are on something that is no floor
                const double laag=v.z+.02; v.klem+=dt; if(v.klem>.02) v.z=std::max(v.z,oud);
                Opzij(g,v,laag,dt);                                                                // an edge he only just touches: past it, and he falls on
                v.vz=std::max(v.vz,-2.);
                if(v.klem>.25) { double ux,uy,uz; if(Uitweg(g,v.x,v.y,v.z,ux,uy,uz)) { v.x=ux; v.y=uy; v.z=v.grond=uz; v.los=false; v.vz=0.; v.klem=0.; ++v.bevrijd; v.stoot|=Los; } }
            } else v.klem=0.;
        }
    }
}
// The surface of the water he is in; Geen when it is dry at z.
double Spiegel(const Grond& g,double x,double y,double z)
{
    const int i=Vl(x),j=Vl(y); int k=Vl(z-Onder); if(!g.Nat(i,j,k)) return Geen;
    while(k+1<Hoog && g.Nat(i,j,k+1)) ++k;
    return k<Vloed?0.:Onder+k+.88;
}
double Stil(const Grond& g,double x,double y,double z,double water)
{
    if(water<=Geen || water-z<1.5) return water;
    const int i=Vl(x),j=Vl(y); int k=Vl(z+.9-Onder); const auto open=[&](int a,int b,int c) { return !g.Nat(a,b,c) && !g.Vast(a,b,c); };
    for(;k<Hoog && g.Nat(i,j,k);k++) if(open(i+1,j,k) || open(i-1,j,k) || open(i,j+1,k) || open(i,j-1,k)) return std::min(water,std::max(z+1.,Onder+k-.12));
    return water;
}
}
