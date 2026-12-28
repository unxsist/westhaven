// The island of blocks as it comes: made from one number, so it is the same for everybody. First the shape of the land, then the ways, the insides of
// the mountain, and then everything that was put there by hand. A walk round it is one round: through the gate into the village, up the rainbow to the
// island in the sky, over the hanging bridge to the snow, down the slide of ice, into the mine, and out again at the beach.
//
// WHAT HE CHANGED LIES OVER THIS. Once a package with this island is out, no block of it may move: Tests/Blok.cpp holds its mark.
#include "IslandBlokIn.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr double Pi=3.14159265358979323846;
uint32_t Dob(int a,int b,int c,uint32_t s) { uint32_t h=s*0x9e3779b1u; for(uint32_t v:{uint32_t(a),uint32_t(b),uint32_t(c)}) { h^=v*0x85ebca6bu; h=(h<<13|h>>19)*0xc2b2ae35u; } h^=h>>16; h*=0x7feb352du; return h^h>>15; }
double Kans(int a,int b,int c=0,uint32_t s=0) { return double(Dob(a,b,c,Zaad+s)>>8)/16777216.; }
double Zacht_(double t) { return t*t*(3.-2.*t); }
double Klem(double v,double a,double b) { return v<a?a:v>b?b:v; }
double Trap(double v,double a,double b) { return Zacht_(Klem((v-a)/(b-a),0.,1.)); }       // 0 before a, 1 after b
double Ruis(double x,double y,uint32_t s) // -1 to 1
{
    const int i=int(std::floor(x)),j=int(std::floor(y)); const double u=Zacht_(x-i),v=Zacht_(y-j);
    const double a=Kans(i,j,0,s),b=Kans(i+1,j,0,s),c=Kans(i,j+1,0,s),d=Kans(i+1,j+1,0,s);
    return 2.*((a+(b-a)*u)+((c+(d-c)*u)-(a+(b-a)*u))*v)-1.;
}
double Ruis3(double x,double y,double z,uint32_t s)
{
    const int k=int(std::floor(z)); const double w=Zacht_(z-k);
    const double a=Ruis(x,y,s+7919u*uint32_t(k+64)),b=Ruis(x,y,s+7919u*uint32_t(k+65)); return a+(b-a)*w;
}
double Golf(double x,double y,double maat,uint32_t s,int keer=3) { double n=0.,w=1.,som=0.; for(int o=0;o<keer;o++) { n+=w*Ruis(x/maat,y/maat,s+uint32_t(o)*131u); som+=w; w*=.5; maat*=.5; } return n/som; }

// The great things and where they are, in metres from the north-western corner. Heights are the level he stands on.
constexpr double TopX=134.,TopY=56.;                           // the mountain
constexpr int TopZ=45;                                         // and the flat place on it
constexpr double MeerX=98.,MeerY=96.;                          // the lake
constexpr double LuchtX=99.,LuchtY=88.,LuchtZ=42.;             // the island in the sky
constexpr int DorpX=52,DorpY=84,DorpZ=9;                       // the village square
constexpr int PyraX=148,PyraY=134,PyraZ=8;                     // the pyramid
constexpr int BoomX=46,BoomY=138,BoomZ=9;                      // the giant tree
constexpr int BaanY=181,BaanZ=2;                               // the landing strip

struct Punt3 { double x,y,z; };

class Werk
{
public:
    explicit Werk(Grond& g_): g(g_) {}
    Grond& g;
    std::array<uint8_t,size_t(Breed*Breed)> weg{};             // here lies a road or a place: no trees, no flowers

    static int L(int z) { return z+3; }                        // the layer that begins at z metres
    void Zet(int x,int y,int z,int s) { g.Zet(x,y,L(z),uint8_t(s)); }
    uint8_t Op(int x,int y,int z) const { return g.At(x,y,L(z)); }
    void Doos(int x0,int y0,int z0,int x1,int y1,int z1,int s) { for(int z=std::min(z0,z1);z<=std::max(z0,z1);z++) for(int y=std::min(y0,y1);y<=std::max(y0,y1);y++) for(int x=std::min(x0,x1);x<=std::max(x0,x1);x++) Zet(x,y,z,s); }
    void Wanden(int x0,int y0,int z0,int x1,int y1,int z1,int s) { for(int z=z0;z<=z1;z++) for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) if(x==x0 || x==x1 || y==y0 || y==y1) Zet(x,y,z,s); }
    bool Hol(int x,int y,int z) const { return !Van(Op(x,y,z)).Vast(); }
    // The level on which he stands here, seen from above; nothing that grows counts.
    int Vloer(int x,int y,int boven=60) const { for(int z=boven;z>-3;z--) { const uint8_t s=Op(x,y,z-1); if(Van(s).Vast() && Van(s).vorm!=Vorm::Loof && s!=Stam && s!=Berk && s!=StamOerwoud) return z; } return -3; }
    bool Vrij_(int x,int y) const { return x>=0 && y>=0 && x<Breed && y<Breed && !weg[size_t(y*Breed+x)]; }
    void Bezet(int x,int y) { if(x>=0 && y>=0 && x<Breed && y<Breed) weg[size_t(y*Breed+x)]=1; }
    void Bezet(int x0,int y0,int x1,int y1) { for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) Bezet(x,y); }

    void Land(); void Berg(); void Water_(); void Wegen(); void Grotten(); void Mijn(); void Dorp(); void Haven(); void Regenboog(); void Hemel(); void Glijbaan();
    void Woestijn(); void Oerwoud(); void Bosje(); void Baan(); void Ballon(); void Groei(); void Rand();

    void Boom(int x,int y,int z,int soort,uint32_t s); void Palm(int x,int y,int z,uint32_t s); void Den(int x,int y,int z,uint32_t s); void Reus(int x,int y,int z,int hoog,double r); void Paddo(int x,int y,int z,int hoog,int r,int hoed);
    void Huis(int x,int y,int b,int d,int z,int muur,int dak,int kant,uint32_t s); void Bol(double x,double y,double z,double rx,double ry,double rz,int s,bool lucht=true);
    void Lantaarn_(int x,int y,int z) { Zet(x,y,z,Hek); Zet(x,y,z+1,Hek); Zet(x,y,z+2,Lantaarn); }
    void Pad_(const std::vector<Punt3>& lijn,double half,int soort,int halfsoort,int vrij=4);
};

// ---- The land: how high it is and what it is made of.
struct Streek { double weide,woestijn,oerwoud,bloesem; };
double Berghoogte(double x,double y)
{
    const double dx=x-TopX,dy=y-TopY,r=std::sqrt(dx*dx+dy*dy),hoek=Golf(x,y,30.,11)*9.+Golf(x,y,9.,12,2)*3.;
    const double d=(r+hoek)/50.; if(d>=1.) return 0.;
    const double t=1.-d; return 46.*std::pow(t,1.32)+(t>.12?3.2*Golf(x,y,11.,13,2)*Trap(t,.12,.35):0.);
}
double Kust(double x,double y) // above 0: land, and how far in
{
    const double a=(x-94.)/84.,b=(y-88.)/80.; const double r=std::sqrt(std::sqrt(a*a*a*a+b*b*b*b));
    double in=1.-r+.10*Golf(x,y,34.,21)+.035*Golf(x,y,11.,22,2);
    const double hx=(x-6.)/15.,hy=(y-66.)/22.; in-=.30*Trap(1.-std::sqrt(hx*hx+hy*hy),0.,.6);      // the harbour
    const double gx=(x-186.)/16.,gy=(y-94.)/13.; in-=.22*Trap(1.-std::sqrt(gx*gx+gy*gy),0.,.7);     // a bay in the east, between the mountain and the desert
    return in;
}
Streek Waarheen(double x,double y)
{
    const double wx=x+9.*Golf(x,y,24.,31),wy=y+9.*Golf(x,y,24.,32); Streek s{};
    const auto ver=[&](double px,double py) { return std::sqrt((wx-px)*(wx-px)+(wy-py)*(wy-py)); };
    const double d[4]={ver(54.,78.),ver(150.,136.),ver(46.,142.),ver(66.,26.)}; double e[4],som=0.;
    for(int i=0;i<4;i++) { e[i]=1./std::pow(d[i]+2.,6.); som+=e[i]; }
    s.weide=e[0]/som; s.woestijn=e[1]/som; s.oerwoud=e[2]/som; s.bloesem=e[3]/som; return s;
}

void Werk::Land()
{
    for(int y=0;y<Breed;y++) for(int x=0;x<Breed;x++) {
        const double px=x+.5,py=y+.5,in=Kust(px,py); const Streek st=Waarheen(px,py);
        const double berg=Berghoogte(px,py);
        double h;
        if(in<=0.) h=in>-.045?-1.+in*20.:in>-.10?-2.:-9.;                                     // a shelf of sand under water, then the deep
        else {
            const double op=Trap(in,.05,.36);
            const double weide=8.7+1.6*Golf(px,py,38.,41)+(st.bloesem>.5?1.5*Golf(px,py,16.,42):0.);
            const double woest=7.6+2.6*std::abs(Golf(px,py,26.,43))+(1.5*Golf(px,py,14.,44));
            const double oer=8.4+3.4*Golf(px,py,19.,45);
            h=1.+op*((st.weide+st.bloesem)*weide+st.woestijn*woest+st.oerwoud*oer-1.);
        }
        // The mountain comes up out of the sea in the north and the east: cliffs there.
        if(berg>0. && in>-.10) h=std::max(h,in>-.03?std::max(h,1.)+berg*Trap(in,-.03,.05):h);
        const int hoog=int(std::floor(h+.5)); if(hoog<=-3) continue;
        const double sneeuwlijn=27.+3.*Golf(px,py,12.,51,2);
        const bool strand=hoog<=3 && in<.17 && berg<4.;
        for(int z=-3;z<hoog;z++) {
            const int diep=hoog-1-z; int s=Steen;
            if(z==-3) s=Bodem;
            else if(berg>6.5) {                                                                // rock with bands of dark stone, grass at its foot, snow on its head
                s=z<2+int(2.*Golf(px,py,9.,52)) ? SteenDonker:Steen;
                if(diep==0 && hoog>sneeuwlijn) s=Sneeuw; else if(diep<2 && hoog>sneeuwlijn+7.) s=Sneeuw;
                else if(diep==0 && berg<14.+3.*Golf(px,py,10.,53)) s=Gras; else if(diep<3 && berg<11.) s=Aarde;
            }
            else if(strand || hoog<=0) s=diep<4?Zand:Zandsteen;
            else if(st.woestijn>.5) { const int band=(z+int(1.5*Golf(px,py,30.,54)+20.))%7; s=diep<3?Zand:diep<4?Zandsteen:band<2?KleiRood:band<4?KleiOranje:band<5?KleiGeel:band<6?WolWit:KleiRood; if(s==WolWit) s=Zandsteen; }
            else if(diep==0) s=Gras; else if(diep<3) s=Aarde;
            Zet(x,y,z,s);
        }
    }
}

// Caves are made with a ball: hollow, or filled.
void Werk::Bol(double x,double y,double z,double rx,double ry,double rz,int s,bool lucht)
{
    for(int k=int(z-rz)-1;k<=int(z+rz)+1;k++) for(int j=int(y-ry)-1;j<=int(y+ry)+1;j++) for(int i=int(x-rx)-1;i<=int(x+rx)+1;i++) {
        const double a=(i+.5-x)/rx,b=(j+.5-y)/ry,c=(k+.5-z)/rz;
        if(a*a+b*b+c*c<1. && (lucht || Op(i,j,k)==Lucht)) Zet(i,j,k,s);
    }
}

// ---- Lake, river and the falls.
void Werk::Water_()
{
    constexpr int peil=8;                                      // the lake is full up to here
    const auto meer=[&](double x,double y) { const double a=(x-MeerX)/19.,b=(y-MeerY)/14.; return std::sqrt(a*a+b*b)+.16*Golf(x,y,13.,61,2); };
    // The river: from the lake to the sea in the south, a step lower every now and then.
    const Punt3 loop[]={{99.,106.,8.},{104.,116.,8.},{98.,126.,7.},{93.,137.,6.},{99.,148.,5.},{104.,157.,3.},{102.,168.,1.},{100.,176.,0.}};
    for(int y=60;y<Breed;y++) for(int x=60;x<150;x++) {
        const double px=x+.5,py=y+.5,m=meer(px,py);
        if(m<1.12) {
            const int bodem=m<1.?int(std::floor(peil-1.5-4.6*(1.-m))):peil;
            for(int z=bodem;z<peil+12;z++) Zet(x,y,z,z<peil && m<1.?Water:Lucht);
            if(m>=1.) { if(Op(x,y,peil-1)==Lucht || Op(x,y,peil-1)==Aarde || Op(x,y,peil-1)==Steen) Zet(x,y,peil-1,Gras); } else { Zet(x,y,bodem-1,Zand); if(Hol(x,y,bodem-2)) Zet(x,y,bodem-2,Zand); }
            for(int z=bodem-2;z>-3 && Op(x,y,z)==Lucht;z--) Zet(x,y,z,Steen);
            Bezet(x,y);
            continue;
        }
        double dicht=1.e9,z=0.;
        for(size_t i=0;i+1<std::size(loop);i++) {
            const Punt3 &a=loop[i],&b=loop[i+1]; const double lx=b.x-a.x,ly=b.y-a.y,t=Klem(((px-a.x)*lx+(py-a.y)*ly)/(lx*lx+ly*ly),0.,1.);
            const double d=std::hypot(px-a.x-lx*t,py-a.y-ly*t); if(d<dicht) { dicht=d; z=a.z+(b.z-a.z)*t; }
        }
        const double half=3.1+.9*Ruis(px/9.,py/9.,62);
        if(dicht<half+2. && py>104. && py<177.) {
            const int vol=int(std::floor(z+.5)); const int diep=dicht<half*.6?2:1;
            if(vol<=0) { if(dicht<half) { for(int q=-2;q<14;q++) Zet(x,y,q,Lucht); Bezet(x,y); } continue; }
            if(dicht<half) { for(int q=vol-diep;q<vol+14;q++) Zet(x,y,q,q<vol?Water:Lucht); Zet(x,y,vol-diep-1,Zand); for(int q=vol-diep-2;q>-3 && Op(x,y,q)==Lucht;q--) Zet(x,y,q,Aarde); }
            else { for(int q=vol+(dicht>half+1.?2:1);q<vol+14;q++) Zet(x,y,q,Lucht); for(int q=vol-1;q>-3 && (q>=vol-2 || Op(x,y,q)==Lucht);q--) Zet(x,y,q,q==vol-1?Gras:Aarde); }
            Bezet(x,y);
        }
    }
    // Out of the side of the mountain into the lake: a fall four wide, in two steps.
    const int bx=108,by=73;
    int hoog=0; for(int x=bx-1;x<=bx+3;x++) hoog=std::max(hoog,Vloer(x,by-7));
    hoog=std::min(hoog,27);
    for(int y=by-13;y<=by+16;y++) for(int d=-2;d<=2;d++) {
        const int x=bx+d-(y>by+4?(y-by-4)/4:0),v=Vloer(x,y);
        if(meer(x+.5,y+.5)<1.) continue;
        if(y<by-6) { if(std::abs(d)<2 && v>=hoog-1) { for(int z=hoog-1;z<v+2;z++) Zet(x,y,z,z==hoog-1?Water:Lucht); } Bezet(x,y); continue; }
        // Below it a bed that brings it to the lake.
        const int goot=y<by?std::min(v,hoog):std::max(peil,std::min(v,peil+1));
        if(std::abs(d)<2) { if(y>=by) { for(int z=goot-1;z<goot+18;z++) if(z<hoog+3) Zet(x,y,z,z==goot-1?Water:Lucht); Zet(x,y,goot-2,Zand); } }
        Bezet(x,y);
    }
    for(int d=-1;d<=1;d++) { // the falling water itself, straight down the face
        const int x=bx+d; int y=by-7; int z=hoog-1;
        for(int n=0;n<60 && z>=peil;n++) { Zet(x,y,z,Water); if(Hol(x,y+1,z) || Op(x,y+1,z)==Water) { ++y; Zet(x,y,z,Water); while(z>peil && (Hol(x,y,z-1))) { --z; Zet(x,y,z,Water); } } else { for(int q=z;q<z+4;q++) if(Op(x,y+1,q)!=Lucht) Zet(x,y+1,q,Lucht); Zet(x,y+1,z,Water); ++y; } if(meer(x+.5,y+.5)<1.) break; }
    }
}

// ---- Ways. A line with heights; the land gives way or is filled up. Between two levels lies half a block, so a car hardly feels it.
void Werk::Pad_(const std::vector<Punt3>& lijn,double half,int soort,int halfsoort,int vrij)
{
    double x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9; for(const Punt3& p:lijn) { x0=std::min(x0,p.x); y0=std::min(y0,p.y); x1=std::max(x1,p.x); y1=std::max(y1,p.y); }
    for(int y=int(y0-half)-3;y<=int(y1+half)+3;y++) for(int x=int(x0-half)-3;x<=int(x1+half)+3;x++) {
        if(x<0 || y<0 || x>=Breed || y>=Breed) continue;
        double dicht=1.e9,z=0.;
        for(size_t i=0;i+1<lijn.size();i++) {
            const Punt3 &a=lijn[i],&b=lijn[i+1]; const double lx=b.x-a.x,ly=b.y-a.y,t=Klem(((x+.5-a.x)*lx+(y+.5-a.y)*ly)/std::max(1.e-6,lx*lx+ly*ly),0.,1.);
            const double d=std::hypot(x+.5-a.x-lx*t,y+.5-a.y-ly*t); if(d<dicht-1.e-9) { dicht=d; z=a.z+(b.z-a.z)*t; }
        }
        if(dicht>half+1.6) continue;
        const double op=std::floor(z*2.+.5)/2.; const int vol=int(std::floor(op)); const bool halfje=op-vol>.25;
        if(dicht<=half) {
            const bool nat=Op(x,y,vol-1)==Water || Op(x,y,vol-2)==Water || Op(x,y,vol-3)==Water;
            for(int q=vol;q<vol+vrij+1;q++) Zet(x,y,q,Lucht);
            Zet(x,y,vol-1,nat?int(Plank):soort); if(halfje) Zet(x,y,vol,halfsoort);
            if(!nat) for(int q=vol-2;q>-3 && !Van(Op(x,y,q)).Vast();q--) Zet(x,y,q,q>vol-4?int(Aarde):int(Steen));
            if(nat && dicht>half-1.) { Zet(x,y,vol,Hek); }
        } else { // the verge: no wall of earth right beside the road
            for(int q=vol+(dicht>half+.8?2:1);q<vol+vrij+1;q++) if(const uint8_t s=Op(x,y,q);s!=Water) Zet(x,y,q,Lucht);
            if(Op(x,y,vol)==Aarde) Zet(x,y,vol,Gras);
            if(Op(x,y,vol+1)==Aarde) Zet(x,y,vol+1,Gras);
        }
        Bezet(x,y);
    }
}

void Werk::Wegen()
{
    // From the jetty to the square, round the lake, past the mine, over the river to the desert, along the strip and back through the jungle.
    Pad_({{17.5,84.5,1.},{20.,84.5,1.},{36.,84.5,9.},{62.,84.5,9.}},2.4,Pad,HalfPad);
    Pad_({{60.,84.5,9.},{74.,82.,9.},{84.,74.,9.},{95.,66.,10.},{101.5,60.5,10.}},2.1,Pad,HalfPad);                               // to the mine
    Pad_({{52.,86.,9.},{52.,100.,9.},{62.,114.,9.},{82.,119.,9.},{100.,120.,9.5},{114.,120.,9.},{128.,126.,8.},{134.,134.,8.}},2.1,Pad,HalfPad);   // over the river to the pyramid
    Pad_({{134.,134.,8.},{128.,146.,8.},{126.,158.,5.},{124.,170.,2.},{124.,177.,2.}},2.1,Pad,HalfPad);                          // down to the strip
    Pad_({{52.,100.,9.},{56.,118.,9.},{62.,132.,9.},{60.,148.,7.},{58.,162.,3.},{58.,177.,2.}},2.1,Pad,HalfPad);                  // through the jungle
    Pad_({{52.,82.,9.},{54.,66.,9.},{60.,50.,9.},{64.,38.,9.}},1.6,Pad,HalfPad);                                                 // to the pink wood
    Pad_({{21.,91.,1.},{21.,98.,1.},{22.,108.,1.}},2.,Zand,Zand);                                                               // along the beach
}

// ---- Under the mountain.
void Werk::Grotten()
{
    // The great hall: floor on 2, a lake in it, the roof twenty metres higher. Its walls bulge.
    for(int z=1;z<26;z++) for(int y=30;y<86;y++) for(int x=100;x<166;x++) {
        const double px=x+.5,py=y+.5,pz=z+.5,n=.20*Ruis3(px/8.,py/8.,pz/6.,71)+.10*Ruis3(px/3.5,py/3.5,pz/3.,72);
        const double a=(px-134.)/22.,b=(py-58.)/17.,c=(pz-5.)/(pz<5.?4.:15.);
        if(a*a+b*b+c*c<1.+n*2.2 && Berghoogte(px,py)>z+4.) Zet(x,y,z,Lucht);
    }
    for(int y=34;y<84;y++) for(int x=106;x<162;x++) { // the lake in it, with an islet
        const double px=x+.5,py=y+.5,a=(px-138.)/13.,b=(py-60.)/10.,d=std::sqrt(a*a+b*b)+.15*Golf(px,py,8.,73,2); const double e=std::hypot(px-141.,py-61.);
        if(Op(x,y,2)!=Lucht && Op(x,y,3)!=Lucht) continue;
        if(d<1. && e>3.2) { Zet(x,y,0,SteenDonker); Zet(x,y,1,Water); Zet(x,y,2,Water); }      // its floor on 1, above the sea: or the sea outside would be seen lying in it
        else { for(int z=1;z<3;z++) if(Hol(x,y,z)) Zet(x,y,z,z==2 && Kans(x,y,0,74)<.35?int(Mos):int(SteenDonker)); if(e<=3.2) Zet(x,y,3,Mos); }
    }
    for(int n=0;n<9;n++) { const int x=128+int(20.*Kans(n,1,0,79)),y=52+int(16.*Kans(n,2,0,79)); if(Op(x,y,1)==Water) { Zet(x,y,0,KristalBlauw+n%2*2); if(n%2) Zet(x,y,1,KristalGroen); if(Op(x+1,y,1)==Water) Zet(x+1,y,0,KristalBlauw); if(Op(x,y+1,1)==Water) Zet(x,y+1,0,KristalRoze); } }
    // Crystals: on the floor pointing up, from the roof pointing down, in heaps of one colour.
    for(int n=0;n<46;n++) {
        const int x=112+int(46.*Kans(n,1,0,75)),y=40+int(38.*Kans(n,2,0,75)); const int soort=KristalBlauw+int(3.*Kans(n,3,0,75)); const bool op=Kans(n,4,0,75)<.5;
        int z=6; if(Op(x,y,z)!=Lucht) continue;
        if(op) { while(z>0 && Op(x,y,z-1)==Lucht) --z; } else while(z<30 && Op(x,y,z+1)==Lucht) ++z;
        if(z>28 || Op(x,y,op?z-1:z+1)==Water || Op(x,y,op?z-1:z+1)==Mos) continue;
        const int hoog=2+int(3.5*Kans(n,5,0,75)); const int kant=op?1:-1;
        for(int q=0;q<hoog;q++) Zet(x,y,z+kant*q,soort);
        for(int d=0;d<4;d++) { const int a=x+(d==0)-(d==1),b=y+(d==2)-(d==3); for(int q=0;q<int(hoog*.62*Kans(n,6+d,0,75))+(d==0);q++) if(Op(a,b,z+kant*q)==Lucht) Zet(a,b,z+kant*q,soort); }
    }
    // Mushrooms that give light, as high as a house.
    Paddo(122,50,3,7,3,HoedGloei); Paddo(127,70,3,9,4,HoedGloei); Paddo(141,61,4,6,3,HoedGloei); Paddo(119,60,3,5,2,HoedGloei); Paddo(150,49,3,6,3,HoedGloei);
    for(int n=0;n<60;n++) { const int x=112+int(46.*Kans(n,1,0,77)),y=40+int(38.*Kans(n,2,0,77)); if(Op(x,y,3)==Lucht && (Op(x,y,2)==Mos || Op(x,y,2)==SteenDonker)) Zet(x,y,3,PaddoKlein); }
    // Lava in the corner: it falls out of the wall into a basin of dark stone.
    Bol(154.,70.,8.,8.,7.,6.5,Lucht);
    for(int y=62;y<78;y++) for(int x=145;x<164;x++) { const double d=std::hypot(x+.5-155.,y+.5-71.); if(d>8.6) continue; for(int z=1;z<5;z++) if(z<3 || d>4.6) { if(d>4.6 && z>=3 && (d<6. || Hol(x,y,z)==false)) { if(d<5.8 && z==3 && x>148) Zet(x,y,z,SteenDonker); } else if(z<3) Zet(x,y,z,d<4.6 && z>1?int(Lava):int(SteenDonker)); } }
    for(int z=3;z<13;z++) { Zet(159,71,z,Lava); Zet(159,70,z,Lava); } Doos(160,69,3,162,72,13,SteenDonker); Doos(158,69,13,161,72,14,SteenDonker);
    // Sparkling stone everywhere in the rock.
    for(int n=0;n<900;n++) { const int x=int(190.*Kans(n,1,0,78)),y=int(170.*Kans(n,2,0,78)),z=-1+int(34.*Kans(n,3,0,78)); if(Op(x,y,z)!=Steen && Op(x,y,z)!=SteenDonker) continue; const int s=Kans(n,4,0,78)<.4?SteenGoud:SteenKristal; for(int q=0;q<6;q++) { const int a=x+int(2.*Kans(n,q,5,78)),b=y+int(2.*Kans(n,q,6,78)),c=z+int(2.*Kans(n,q,7,78)); if(Op(a,b,c)==Steen || Op(a,b,c)==SteenDonker) Zet(a,b,c,s); } }
}

void Werk::Mijn()
{
    // The main gallery: in at the foot of the mountain and slowly down into the hall. Four wide and three to four high, props with a lamp every six metres, rails in the middle.
    const std::vector<Punt3> lijn={{101.,60.5,10.},{109.,58.,9.},{114.,52.,7.},{119.,46.,5.},{124.,47.,3.},{128.,51.,3.}};
    double weg_=0.;
    for(size_t i=0;i+1<lijn.size();i++) {
        const Punt3 &a=lijn[i],&b=lijn[i+1]; const double lang=std::hypot(b.x-a.x,b.y-a.y);
        for(double t=0.;t<lang;t+=.25) {
            const double f=t/lang,x=a.x+(b.x-a.x)*f,y=a.y+(b.y-a.y)*f; const int z=int(std::floor(a.z+(b.z-a.z)*f+.5));
            for(int q=-2;q<=2;q++) for(int p=-2;p<=2;p++) if(q*q+p*p<=5) { const int u=int(std::floor(x))+p,v=int(std::floor(y))+q; for(int h=0;h<4;h++) if(Op(u,v,z+h)!=Stam && Op(u,v,z+h)!=Lantaarn && Op(u,v,z+h)!=Plank) Zet(u,v,z+h,Lucht); if(!Van(Op(u,v,z-1)).Vast() || (Op(u,v,z-1)!=Pad && Kans(u,v,z,81)<.4)) Zet(u,v,z-1,Kei); Bezet(u,v); }
        }
    }
    for(size_t i=0;i+1<lijn.size();i++) {
        const Punt3 &a=lijn[i],&b=lijn[i+1]; const double lang=std::hypot(b.x-a.x,b.y-a.y),dx=(b.x-a.x)/lang,dy=(b.y-a.y)/lang;
        for(double t=0.;t<lang;t+=1.) {
            const double f=t/lang; const int x=int(std::floor(a.x+dx*t)),y=int(std::floor(a.y+dy*t)),z=int(std::floor(a.z+(b.z-a.z)*f+.5));
            if(Op(x,y,z)==Lucht) Zet(x,y,z,Spoor);
            if(std::fmod(weg_+=1.,6.)<1.) { // props
                const bool dwars=std::abs(dx)>std::abs(dy); const int px=dwars?0:1,py=dwars?1:0;
                for(int kant:{-2,2}) { for(int h=0;h<3;h++) Zet(x+px*kant,y+py*kant,z+h,Stam); }
                for(int q=-2;q<=2;q++) Zet(x+px*q,y+py*q,z+3,Plank);
                Zet(x+px*2,y+py*2,z+2,Lamp);
            }
        }
    }
    // Two side galleries that lead somewhere: a room with chests, and a heart of crystal.
    const auto gang=[&](int x0,int y0,int x1,int y1,int z,bool lichtjes) { const int n=std::max(std::abs(x1-x0),std::abs(y1-y0)); for(int i=0;i<=n;i++) { const int x=x0+(x1-x0)*i/std::max(1,n),y=y0+(y1-y0)*i/std::max(1,n); for(int q=0;q<2;q++) for(int h=0;h<3;h++) { Zet(x+(y0!=y1 && x0==x1?q:0),y+(y0==y1?q:0),z+h,Lucht); } if(!Van(Op(x,y,z-1)).Vast()) Zet(x,y,z-1,Kei); if(lichtjes && i%7==4) Zet(x,y,z+2,Lamp); } };
    gang(114,52,114,38,7,true); Doos(110,30,7,118,38,10,Lucht); Doos(110,30,6,118,38,6,PlankDonker); Wanden(109,29,7,119,39,10,Kei); Doos(114,39,7,115,39,9,Lucht); Doos(109,29,11,119,39,11,Plank);
    for(int x:{111,114,117}) Zet(x,31,7,Kist);
    Zet(110,30,7,Lamp); Zet(118,30,7,Lamp); Zet(110,38,7,Goud); Zet(118,38,7,Goud); Zet(118,37,7,Goud); Zet(118,38,8,Goud); Zet(114,34,11,Lamp);
    // The heart: a round room of pink and blue crystal.
    gang(119,45,130,34,5,false); Bol(133.,32.,8.,6.5,6.,5.,KristalRoze); Bol(133.,32.,8.,5.4,4.9,4.,Lucht); Doos(127,36,5,129,38,7,Lucht); Doos(128,34,5,131,36,7,Lucht); Doos(130,29,4,136,35,4,KristalBlauw); Zet(133,31,5,Goud); Zet(133,31,6,Kist);
    // Out of the hall to the north: a gallery to a cave in the cliff with a small beach.
    for(int y=16;y<44;y++) { const int x=144+int(3.*std::sin(y*.22)),z=std::max(1,3-(44-y)/9); for(int q=-1;q<=2;q++) for(int h=0;h<4;h++) Zet(x+q,y,z+h,Lucht); for(int q=-1;q<=2;q++) if(!Van(Op(x+q,y,z-1)).Vast()) Zet(x+q,y,z-1,Zand); if(y%8==3) Zet(x+2,y,z+2,Lamp); }
    for(int y=8;y<22;y++) for(int x=134;x<156;x++) { const double d=std::hypot((x+.5-145.)/10.,(y+.5-14.)/7.); if(d<1.) for(int z=1;z<9;z++) if(d*d+(z-1.)*(z-1.)/50.<1.) Zet(x,y,z,Lucht); if(d<1.) for(int z=-2;z<1;z++) Zet(x,y,z,y<12?z<-1?int(Zand):int(Lucht):int(Zand)); }
    // The gate of the mine.
    for(int y=57;y<=64;y++) for(int h=0;h<5;h++) if(y==57 || y==64) Zet(101,y,10+h,Stam);
    Doos(101,57,15,101,64,15,PlankDonker); Zet(101,58,14,Lamp); Zet(101,63,14,Lamp); Zet(100,57,13,Lantaarn); Zet(100,64,13,Lantaarn); Doos(101,58,10,101,63,13,Lucht); Doos(101,60,16,101,61,16,Goud);
    Doos(97,65,10,99,66,10,Kist); Zet(97,55,10,SteenGoud); Zet(98,55,10,SteenKristal); Zet(97,55,11,SteenKristal);
}

// ---- Trees and mushrooms.
void Werk::Boom(int x,int y,int z,int soort,uint32_t s)
{
    const int hoog=4+int(3.*Kans(x,y,1,s)); const int stam=soort==BladLicht?Berk:Stam; const double r=2.3+.8*Kans(x,y,2,s);
    for(int k=-2;k<=3;k++) for(int j=-4;j<=4;j++) for(int i=-4;i<=4;i++) { const double d=std::sqrt(i*i+j*j+1.5*k*k); if(d<r+.45*Kans(x+i,y+j,k,s+3) && Op(x+i,y+j,z+hoog+k)==Lucht) Zet(x+i,y+j,z+hoog+k,soort); }
    for(int k=0;k<=hoog;k++) Zet(x,y,z+k,stam);
}
void Werk::Den(int x,int y,int z,uint32_t s)
{
    const int hoog=7+int(4.*Kans(x,y,1,s));
    for(int k=2;k<=hoog;k++) { const double r=(hoog-k)*.36+((hoog-k)%2?.9:.2); for(int j=-4;j<=4;j++) for(int i=-4;i<=4;i++) if(std::hypot(i,j)<r+.2 && Op(x+i,y+j,z+k)==Lucht) { Zet(x+i,y+j,z+k,BladDen); if(z>22 && (hoog-k)%2 && Op(x+i,y+j,z+k+1)==Lucht) Zet(x+i,y+j,z+k+1,Lucht); } }
    for(int k=0;k<hoog-1;k++) Zet(x,y,z+k,Stam);
    Zet(x,y,z+hoog,z>22?int(Sneeuw):int(BladDen));
}
void Werk::Palm(int x,int y,int z,uint32_t s)
{
    const int hoog=6+int(3.*Kans(x,y,1,s)); const double kr=Kans(x,y,2,s)*2.*Pi; int px=x,py=y;
    for(int k=0;k<hoog;k++) { px=x+int(std::floor(std::cos(kr)*k*k*.045+.5)); py=y+int(std::floor(std::sin(kr)*k*k*.045+.5)); Zet(px,py,z+k,StamOerwoud); }
    for(int d=0;d<8;d++) { const int a=(d%4==0?1:d%4==1?1:d%4==2?0:-1)*(d<4?1:-1),b=(d%4==0?0:1)*(d<4?1:-1); const int n=a && b?3:4; for(int q=1;q<=n;q++) { const int h=q==1?1:q<n?1:0; if(Op(px+a*q,py+b*q,z+hoog-1+h)==Lucht) Zet(px+a*q,py+b*q,z+hoog-1+h,BladOerwoud); } }
    Zet(px,py,z+hoog,BladOerwoud); Zet(px+1,py,z+hoog-1,PlankDonker); Zet(px,py-1,z+hoog-1,PlankDonker);
}
void Werk::Reus(int x,int y,int z,int hoog,double r) // a tree of the jungle: a trunk of two by two, roots, two crowns
{
    for(int k=-1;k<hoog;k++) { Doos(x,y,z+k,x+1,y+1,z+k,StamOerwoud); }
    for(int d=0;d<4;d++) for(int q=1;q<3;q++) for(int k=-1;k<3-q;k++) Zet(x+(d==0?1+q:d==1?-q:d==2?1:0),y+(d==2?1+q:d==3?-q:d==0?1:0),z+k,StamOerwoud);
    for(const auto& [h,s]:{std::pair{hoog,1.},std::pair{hoog-6,.62}}) for(int k=-2;k<=2;k++) for(int j=-9;j<=9;j++) for(int i=-9;i<=9;i++) { const double d=std::sqrt((i-.5)*(i-.5)+(j-.5)*(j-.5)+5.*k*k)/(r*s); if(d<1.-.25*Kans(x+i,y+j,k+h,91) && Op(x+i,y+j,z+h+k)==Lucht) Zet(x+i,y+j,z+h+k,BladOerwoud); }
    for(int n=0;n<10;n++) { const int i=int((Kans(x,y,n,92)-.5)*2.*r),j=int((Kans(x,y,n,93)-.5)*2.*r); int k=hoog; while(k>0 && Op(x+i,y+j,z+k)!=BladOerwoud) --k; while(k>0 && Op(x+i,y+j,z+k)==BladOerwoud) --k; for(int q=0;q<3+int(5.*Kans(x,y,n,94)) && k-q>1 && Op(x+i,y+j,z+k-q)==Lucht;q++) Zet(x+i,y+j,z+k-q,BladOerwoud); }
}
void Werk::Paddo(int x,int y,int z,int hoog,int r,int hoed)
{
    const int dik=r>4?1:0;
    Doos(x,y,z,x+dik,y+dik,z+hoog-1,Steel);
    const double cx=x+dik*.5,cy=y+dik*.5;
    for(int k=0;k<=r/2+1;k++) for(int j=-r-1;j<=r+2;j++) for(int i=-r-1;i<=r+2;i++) { const double a=x+i-cx,b=y+j-cy,d=std::sqrt(a*a+b*b)/(r+.4),h=double(k)/(r/2+1.6); const double e=d*d+h*h; if(e<1.05 && (e>.42 || k==r/2+1 || k==0) && (k>0 || d>.62)) Zet(x+i,y+j,z+hoog+k-1,hoed); }
}

// ---- Houses. `kant`: where the door is: 0 east, 1 south, 2 west, 3 north.
void Werk::Huis(int x,int y,int b,int d,int z,int muur,int dak,int kant,uint32_t s)
{
    const int x1=x+b-1,y1=y+d-1,h=4;
    for(int j=y-1;j<=y1+1;j++) for(int i=x-1;i<=x1+1;i++) { for(int q=z;q<z+h+8;q++) Zet(i,j,q,Lucht); for(int q=z-1;q>z-6 && (q==z-1 || Hol(i,j,q));q--) Zet(i,j,q,q==z-1?i>=x && i<=x1 && j>=y && j<=y1?int(Plank):int(Gras):int(Aarde)); Bezet(i,j); }
    Wanden(x,y,z,x1,y1,z,Kei); Wanden(x,y,z+1,x1,y1,z+h-1,muur);
    for(int i:{x,x1}) for(int j:{y,y1}) Doos(i,j,z,i,j,z+h-1,Stam);
    // The roof goes along the longer side, a step in for each step up, with an edge that sticks out.
    const bool langs=b>=d; const int half=(langs?d:b)/2+1;
    for(int q=0;q<=half;q++) for(int a=-1;a<=(langs?b:d);a++) for(int e:{-1+q,(langs?d:b)-q}) { if(q==half && e!=-1+q) continue; const int i=langs?x+a:x+e,j=langs?y+e:y+a; if((langs?j:i)>(langs?y1:x1)+1) continue; Zet(i,j,z+h-1+q,dak); }
    for(int q=1;q<half;q++) for(int e=q;e<=(langs?d:b)-1-q;e++) for(int a:{0,(langs?b:d)-1}) { const int i=langs?x+a:x+e,j=langs?y+e:y+a; if(Op(i,j,z+h-1+q)==Lucht) Zet(i,j,z+h-1+q,muur); }
    if((langs?d:b)%2) for(int a=-1;a<=(langs?b:d);a++) { const int e=(langs?d:b)/2; const int i=langs?x+a:x+e,j=langs?y+e:y+a; if(Op(i,j,z+h-1+half-1)==Lucht) Zet(i,j,z+h-1+half-1,dak); }
    // Door, windows, a lamp inside and one beside the door, flowers in front.
    const int mx=x+b/2,my=y+d/2; const int dx=kant==0?x1:kant==2?x:mx,dy=kant==1?y1:kant==3?y:my; const int ux=kant==0?1:kant==2?-1:0,uy=kant==1?1:kant==3?-1:0;
    for(int q=-1;q<=0;q++) for(int k=0;k<3;k++) Zet(dx+(uy?q:0),dy+(ux?q:0),z+k,Lucht);
    Zet(dx+(uy?-2:0)+ux,dy+(ux?-2:0)+uy,z+2,Lantaarn); Zet(dx+(uy?-2:0)+ux,dy+(ux?-2:0)+uy,z+1,Hek); Zet(dx+(uy?-2:0)+ux,dy+(ux?-2:0)+uy,z,Hek);
    for(int k=1;k<3;k++) { for(int i=x+2;i<x1-1;i+=3) for(int j:{y,y1}) for(int q=0;q<2;q++) if(i+q<x1 && Op(i+q,j,z+k)==muur && (std::abs(i+q-dx)>1 || j!=dy)) Zet(i+q,j,z+k,Glas); for(int j=y+2;j<y1-1;j+=3) for(int i:{x,x1}) for(int q=0;q<2;q++) if(j+q<y1 && Op(i,j+q,z+k)==muur && (std::abs(j+q-dy)>1 || i!=dx)) Zet(i,j+q,z+k,Glas); }
    Zet(mx,my,z+h,Lamp); Zet(x+1,y+1,z,Kans(x,y,1,s)<.5?int(Kist):int(PlankDonker)); Zet(x1-1,y+1,z,WolRood+int(6.*Kans(x,y,2,s))); if(b>6) Zet(x1-1,y+2,z,WolWit);
    for(int q=-1;q<=b;q++) for(int j:{y-1,y1+1}) if(Op(x+q,j,z)==Lucht && Op(x+q,j,z-1)==Gras && Kans(x+q,j,3,s)<.3) Zet(x+q,j,z,BloemRood+int(3.*Kans(x+q,j,4,s)));
}

void Werk::Dorp()
{
    const int z=DorpZ;
    // The square: smooth stone in rings round a fountain.
    for(int y=DorpY-12;y<=DorpY+12;y++) for(int x=DorpX-12;x<=DorpX+13;x++) { const double d=std::hypot(x+.5-DorpX,y+.5-DorpY); if(d>12.4) continue; for(int q=z;q<z+9;q++) Zet(x,y,q,Lucht); const int r=int(d); Zet(x,y,z-1,r==11?int(SteenGlad):r==7?int(Zandsteen):(x+y)&1?int(Kei):int(SteenGlad)); for(int q=z-2;q>-3 && Hol(x,y,q);q--) Zet(x,y,q,Aarde); Bezet(x,y); }
    for(int y=DorpY-3;y<=DorpY+3;y++) for(int x=DorpX-3;x<=DorpX+3;x++) { const double d=std::hypot(x-DorpX,y-DorpY); if(d<3.5) Zet(x,y,z,d>2.4?int(SteenGlad):int(Water)); }
    Doos(DorpX,DorpY,z,DorpX,DorpY,z+3,SteenGlad); Zet(DorpX,DorpY,z+4,Water); for(int d=0;d<4;d++) { const int a=(d==0)-(d==1),b=(d==2)-(d==3); for(int q=1;q<5;q++) Zet(DorpX+a,DorpY+b,z+q,Water); } Zet(DorpX,DorpY,z+5,KristalBlauw);
    for(int d=0;d<8;d++) { const double a=(d+.5)*Pi/4.; Lantaarn_(DorpX+int(std::floor(std::cos(a)*10.+.5)),DorpY+int(std::floor(std::sin(a)*10.+.5)),z); }
    // The gate: on the west side of the square, and whoever steps out of it sees the village, the lake, the snow and the rainbow.
    // (He comes out of it with his back to the sea.)
    const int px=DorpX-14; Doos(px-1,DorpY-6,z-1,px+2,DorpY+6,z-1,SteenGlad); Bezet(px-1,DorpY-6,px+2,DorpY+6); for(int q=z;q<z+10;q++) for(int y=DorpY-6;y<=DorpY+6;y++) for(int x=px-1;x<=px+2;x++) Zet(x,y,q,Lucht);
    const int boog[]={GlimRood,GlimOranje,GlimGeel,GlimGroen,GlimBlauw,GlimIndigo,GlimPaars};
    for(int k=0;k<9;k++) for(int y=-5;y<=5;y++) { const double d=std::hypot(y,k<3?0.:k-3.); if(d>3.4 && d<5.4) Zet(px,DorpY+y,z+k,boog[(k+std::abs(y))%7]); }
    for(int y:{-6,6}) { Doos(px,DorpY+y,z,px,DorpY+y,z+1,SteenGlad); Zet(px,DorpY+y,z+2,Lamp); } Zet(px,DorpY,z+9,Goud);
    // Houses round the square, each with a roof of its own colour.
    Huis(43,64,9,8,z,Plank,WolRood,1,201); Huis(60,63,8,9,z,WolWit,WolBlauw,1,202); Huis(68,88,9,8,z,Baksteen,WolGroen,2,203); Huis(38,97,8,9,z,WolGeel,WolPaars,3,204); Huis(58,98,9,7,z,Plank,WolOranje,3,205); Huis(70,66,7,7,z,Berk,WolRoze,2,206); Huis(33,64,7,8,z,Kei,WolHemel,1,207);
    // The clock tower.
    { const int x=70,y=78; Doos(x-1,y-3,z,x+5,y+3,z+20,Lucht); Doos(x,y-2,z-1,x+4,y+2,z-1,Kei); Wanden(x,y-2,z,x+4,y+2,z+13,Baksteen); for(int i:{x,x+4}) for(int j:{y-2,y+2}) Doos(i,j,z,i,j,z+13,SteenGlad); Doos(x,y,z,x,y,z+2,Lucht);
      for(int j=-1;j<=1;j++) for(int k=9;k<12;k++) Zet(x,y+j,z+k,j==0 && k==10?int(Goud):int(WolWit));
      Zet(x,y,z+11,WolZwart); Zet(x,y+1,z+10,WolZwart); Doos(x+1,y-1,z+12,x+3,y+1,z+12,Lamp); Wanden(x-1,y-3,z+14,x+5,y+3,z+14,WolBlauw); for(int q=0;q<4;q++) Doos(x+q-(q<1),y-2+q-(q<1),z+14+q,x+4-q+(q<1),y+2-q+(q<1),z+14+q,WolBlauw); Zet(x+2,y,z+18,Goud); Zet(x+2,y,z+19,Goud); 
      int n=0; for(int k=0;k<12;k++) { const int tr[8][2]={{1,-1},{2,-1},{3,-1},{3,0},{3,1},{2,1},{1,1},{1,0}}; Zet(x+tr[n%8][0],y+tr[n%8][1],z+k,n%2?int(HalfPlank):int(HalfPlank)); ++n; } Bezet(x-1,y-3,x+5,y+3); }
    // Market stalls with striped awnings.
    int kleur=0; for(const auto& [x,y]:{std::pair{44,75},std::pair{57,75},std::pair{57,92},std::pair{44,92}}) { for(int i:{0,4}) for(int j:{0,2}) Doos(x+i,y+j,z,x+i,y+j,z+1,Hek); Doos(x,y+1,z,x+4,y+1,z,PlankDonker); for(int i=0;i<=4;i++) for(int j=-1;j<=3;j++) Zet(x+i,y+j,z+(j==1?3:2),i&1?int(WolWit):int(WolRood)+kleur); 
        // Each sells something else, and the whole counter is full: standing on it he would have his nose in the awning.
        static constexpr uint8_t Waar[4][5]={{Hooi,Pompoen,BladLicht,PompoenLach,Hooi},{WolGeel,HoedRood,Goud,HoedRood,WolGeel},{SteenGlad,KristalBlauw,KristalRoze,KristalGroen,SteenGlad},{WolHemel,WolRoze,WolLimoen,WolPaars,WolOranje}};
        for(int i=0;i<5;i++) { Zet(x+i,y+1,z+1,Waar[kleur/2][i]); } kleur+=2; }
    // The farm: corn, pumpkins, a pen with a hedge, hay.
    { const int x=28,y=44,f=z; for(int j=y-1;j<y+16;j++) for(int i=x-2;i<x+22;i++) { for(int q=f;q<f+8;q++) Zet(i,j,q,Lucht); Zet(i,j,f-1,Gras); for(int q=f-2;q>-3 && Hol(i,j,q);q--) Zet(i,j,q,Aarde); Bezet(i,j); }
      for(int j=y;j<y+7;j++) for(int i=x;i<x+9;i++) { const bool sloot=i==x+4; Zet(i,j,f-1,sloot?int(Water):int(Akker)); if(!sloot) Zet(i,j,f,i<x+4?int(Koren):(i+j)%3?int(Lucht):int(Pompoen)); }
      Zet(x+6,y+3,f,PompoenLach); Zet(x+8,y+6,f,PompoenLach);
      Wanden(x+11,y,f,x+20,y+8,f,Hek); Zet(x+15,y+8,f,Lucht); Zet(x+16,y+8,f,Lucht); Doos(x+12,y+1,f,x+13,y+2,f,Hooi); Zet(x+12,y+1,f+1,Hooi); Doos(x+18,y+1,f-1,x+19,y+2,f-1,Water);
      Doos(x,y+10,f,x+2,y+11,f+1,Hooi); Zet(x+1,y+10,f+2,Hooi); Lantaarn_(x+10,y+9,f);
      // a windmill
      const int mx=x+6,my=y+11; for(int k=0;k<9;k++) { const double r=2.6-k*.13; for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) { const double d=std::hypot(i,j); if(d<r+.3) Zet(mx+i,my+j,f+k,d>r-.8?(k<2?int(Kei):int(WolWit)):k==0?int(Plank):int(Lucht)); } } for(int k=0;k<3;k++) for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) if(std::hypot(i,j)<2.8-k) Zet(mx+i,my+j,f+9+k,WolRood);
      Doos(mx,my+2,f,mx,my+3,f+1,Lucht); Zet(mx,my+3,f+8,PlankDonker); Zet(mx,my+4,f+8,PlankDonker); for(int q=1;q<6;q++) for(int d=0;d<4;d++) { const int a=(d==0)-(d==1),k=(d==2)-(d==3); Zet(mx+a*q,my+4,f+8+k*q,PlankDonker); if(q>1) Zet(mx+a*q-(k?k:0),my+4,f+8+k*q+(a?a:0),WolWit); } }
}

void Werk::Haven()
{
    // A jetty of planks into the harbour, lamps on both sides, and a ship with striped sails.
    for(int x=1;x<=19;x++) for(int y=83;y<=86;y++) { for(int q=1;q<9;q++) Zet(x,y,q,Lucht); Zet(x,y,0,Plank); if(x%5==2 && (y==83 || y==86)) { for(int q=-1;q>=-3;q--) Zet(x,y,q,Stam); } Bezet(x,y); }
    for(int x=2;x<=17;x+=5) for(int y:{83,86}) { Zet(x,y,1,Hek); Zet(x,y,2,Lantaarn); }
    for(int y=40;y<83;y++) for(int x=0;x<15;x++) for(int z=-2;z<12;z++) if(Kust(x+.5,y+.5)<.03 && z<0) { if(Op(x,y,z)!=Lucht) Zet(x,y,z,Lucht); }
    // The ship: bow to the north, 24 long and 7 wide.
    const int sx=7,sy=66; for(int j=-13;j<=11;j++) { const double t=j<-6?(-6.-j)/7.:j>8?(j-8.)*.12:0.; const double b=3.4*std::sqrt(std::max(0.,1.-t*t));
        for(int z=-1;z<=2;z++) { const double w=b-(z<0?1.2:z==0?.5:0.); for(int i=-4;i<=4;i++) if(std::abs(i)<=w) { const bool rand=std::abs(i)+1>w || j==-13 || j==11; if(z==-1) Zet(sx+i,sy+j,z,PlankDonker); else if(rand || z==0) Zet(sx+i,sy+j,z,z==1?int(WolRood):int(PlankDonker)); else Zet(sx+i,sy+j,z,z==1?int(Plank):int(Lucht)); } }
        if(j>5) for(int z=2;z<=4;z++) for(int i=-3;i<=3;i++) { const bool rand=std::abs(i)==3 || j==6 || j==11; if(z==4 || rand) Zet(sx+i,sy+j,z,z==4 && !rand?int(Plank):z==3 && std::abs(i)<2 && j==11?int(Glas):int(PlankDonker)); } }
    Doos(sx,sy+6,2,sx,sy+6,3,Lucht); for(int i:{-3,3}) for(int j=6;j<=11;j+=5) Zet(sx+i,sy+j,5,Lantaarn); Zet(sx,sy+9,5,Hek); Zet(sx,sy+9,6,HoedRood);
    for(int i=1;i<=3;i++) Zet(sx+2,sy+5-i+1,1+i-(i>1),i<2?int(HalfPlank):int(Lucht));
    Doos(sx+2,sy+5,2,sx+2,sy+5,2,Plank); Doos(sx+2,sy+4,2,sx+2,sy+4,2,HalfPlank); Doos(sx+2,sy+6,3,sx+2,sy+6,3,Plank);
    for(const auto& [j,h]:{std::pair{-6,14},std::pair{2,17}}) { Doos(sx,sy+j,2,sx,sy+j,h,Stam); Zet(sx,sy+j,h+1,Goud); for(int k=5;k<h-1;k++) { const int w=3-(k>h-5)+(k<8 && h>15); for(int i=-w;i<=w;i++) { const int bol=std::abs(i)<w && k>5 && k<h-2?1:0; Zet(sx+i,sy+j-1-bol,k,(k/2)&1?int(WolRood):int(WolWit)); } } Doos(sx-3,sy+j,5,sx+3,sy+j,5,Stam); Doos(sx-3,sy+j,h-1,sx+3,sy+j,h-1,Stam); }
    for(int q=1;q<5;q++) Zet(sx,sy-13-q,2+q/2,Stam);
    Zet(sx,sy+3,18,WolGeel); Zet(sx,sy+4,18,WolGeel);
    Doos(sx+3,sy+12,0,sx+5,sy+17,0,Plank); for(int y=sy+3;y<=sy+4;y++) { Zet(sx+3,y,2,Lucht); } Doos(sx+4,sy+3,1,sx+5,sy+4,1,HalfPlank); Doos(sx+4,sy+3,0,sx+5,sy+17,0,Plank);
    // The lighthouse, red and white, with stairs inside.
    { const int x=22,y=36; int f=0; for(int j=-5;j<=5;j++) for(int i=-5;i<=5;i++) f=std::max(f,Vloer(x+i,y+j)); f=std::max(4,std::min(f,8));
      for(int j=-6;j<=6;j++) for(int i=-6;i<=6;i++) if(const double d=std::hypot(i,j);d<6.3) { for(int q=f-1;q>-4;q--) if(q==f-1 || Hol(x+i,y+j,q)) Zet(x+i,y+j,q,q==f-1?int(SteenGlad):int(Kei)); for(int q=f;q<f+26;q++) Zet(x+i,y+j,q,Lucht); Bezet(x+i,y+j); }
      for(int k=0;k<18;k++) for(int j=-4;j<=4;j++) for(int i=-4;i<=4;i++) { const double d=std::hypot(i,j); if(d<3.6 && d>2.55) Zet(x+i,y+j,f+k,(k/3)&1?int(WolWit):int(WolRood)); }
      const int tr[12][2]={{2,0},{2,1},{1,2},{0,2},{-1,2},{-2,1},{-2,0},{-2,-1},{-1,-2},{0,-2},{1,-2},{2,-1}}; for(int n=0;n<17*2;n++) { const int k=n/2; const int* t=tr[(n)%12]; Zet(x+t[0],y+t[1],f+k,n%2?int(Plank):int(HalfPlank)); if(n%2) Zet(x+t[0],y+t[1],f+k,Plank); } Doos(x,y,f,x,y,f+17,SteenGlad); for(int k=3;k<17;k+=4) Zet(x,y,f+k,Lamp);
      for(int q=0;q<2;q++) for(int k=0;k<3;k++) { Zet(x+3,y+q,f+k,Lucht); Zet(x+4,y+q,f+k,Lucht); }
      for(int j=-5;j<=5;j++) for(int i=-5;i<=5;i++) { const double d=std::hypot(i,j); if(d<4.7 && d>2.4 && !(i==tr[9][0] && j==tr[9][1]) && !(i==tr[8][0] && j==tr[8][1])) Zet(x+i,y+j,f+17,SteenGlad); if(d<4.7 && d>3.8) Zet(x+i,y+j,f+18,Hek); if(d<2.6 && d>1.6) Doos(x+i,y+j,f+20,x+i,y+j,f+21,Glas); if(d<3.3) Zet(x+i,y+j,f+22,WolRood); if(d<2.) Zet(x+i,y+j,f+23,WolRood); }
      Doos(x-1,y-1,f+20,x+1,y+1,f+21,Lamp); Zet(x,y,f+24,Goud); }
}

// ---- The rainbow: from the meadow by the village up to the island in the sky and down again beside the oasis. The seven colours lie on top of each other
// as in a real one, and at night they shine. Never steeper than a block a metre, so he simply walks up.
void Werk::Regenboog()
{
    constexpr int van=36,tot=162,rij=113; const double midden=.5*(van+tot),half=.5*(tot-van);
    const int kleur[]={GlimRood,GlimOranje,GlimGeel,GlimGroen,GlimBlauw,GlimIndigo,GlimPaars};
    const auto hoogte=[&](int x) { const double d=std::abs(x+.5-midden); constexpr double recht=16.; const double top=LuchtZ,a=1./(2.*(half-recht)); return d<half-recht?top-a*d*d:top-a*(half-recht)*(half-recht)-(d-(half-recht)); };
    for(int x=van-6;x<=tot+6;x++) {
        const int h=int(std::floor(hoogte(x)+.5)); const double buig=std::abs(x+.5-midden)/half; const int y0=rij-1-int(std::floor(15.*(1.-buig*buig)+.5));      // it bows a little towards the island in the sky
        for(int y=y0;y<y0+4;y++) {
            const int land=Vloer(x,y); if(h<=land-6) continue;
            for(int q=0;q<7;q++) { const int z=h-1-q; if(z<land-1 && !Hol(x,y,z) && z<h-1) break; if(z>-3 && (Hol(x,y,z) || z>=land-1)) Zet(x,y,z,kleur[q]); }
            if(h>=land) for(int q=h;q<h+5;q++) if(Op(x,y,q)!=Water) Zet(x,y,q,Lucht);
            Bezet(x,y);
        }
    }
}

// ---- The island in the sky.
void Werk::Hemel()
{
    const int top=int(LuchtZ);
    for(int y=-20;y<=20;y++) for(int x=-22;x<=22;x++) {
        const double d=std::hypot(x/1.22,double(y))/12.5+.18*Golf(x+60.,y+60.,9.,101,2); if(d>=1.) continue;
        const int px=int(LuchtX)+x,py=int(LuchtY)+y,diep=1+int(15.*std::pow(1.-d,1.25)+3.*(Kans(px,py,0,102)-.3)*(d<.9));
        for(int q=0;q<diep;q++) { const int z=top-1-q; Zet(px,py,z,q==0?int(Gras):q<3?int(Aarde):q==diep-1 && diep>7 && Kans(px,py,1,102)<.5?int(KristalBlauw)+int(3.*Kans(px/4,py/4,2,102)):int(Steen)); }
        for(int q=top;q<top+3;q++) if(Op(px,py,q)!=Lucht) Zet(px,py,q,Lucht);
        if(d<.9 && Kans(px,py,3,102)<.22) Zet(px,py,top,Kans(px,py,4,102)<.4?int(HoogGras):int(BloemRood)+int(3.*Kans(px,py,5,102)));
        Bezet(px,py);
    }
    const int cx=int(LuchtX),cy=int(LuchtY);
    // A pond that runs over: the water falls forty metres into the lake.
    for(int y=2;y<=14;y++) for(int x=-6;x<=0;x++) { const double d=std::hypot((x+3.)/3.2,(y-5.)/3.); const bool goot=x>=-4 && x<=-2 && y>=5; if(d<1. || goot) { if(Op(cx+x,cy+y,top-1)!=Lucht) { Zet(cx+x,cy+y,top-1,Water); Zet(cx+x,cy+y,top,Lucht); if(Hol(cx+x,cy+y,top-2)) Zet(cx+x,cy+y,top-2,Steen); } } }
    for(int x=-4;x<=-2;x++) { int y=5; while(y<20 && Op(cx+x,cy+y,top-1)==Water) ++y; for(int z=top-1;z>=8;z--) { if(Op(cx+x,cy+y,z)==Lucht || Op(cx+x,cy+y,z)==Gras) Zet(cx+x,cy+y,z,Water); } }
    // The great blossom tree, a bench under it, a chest, and a small house of cloud.
    { const int x=cx+7,y=cy-3; for(int k=0;k<9;k++) Doos(x,y,top+k,x+1,y+1,top+k,Stam); for(const auto& [a,b,k,r]:{std::array{0,0,10,5},std::array{4,2,7,3},std::array{-4,-1,8,3},std::array{1,-4,7,3}}) for(int q=-r;q<=r;q++) for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) if(std::sqrt(i*i+j*j+1.7*q*q)<r+.3*Kans(i,j,q,103) && Op(x+a+i,y+b+j,top+k+q)==Lucht) Zet(x+a+i,y+b+j,top+k+q,BladRoze); Zet(x-1,y+2,top+6,Lantaarn); Zet(x+3,y-1,top+5,Lantaarn); }
    { const int x=cx-10,y=cy-7,w=5; Doos(x,y,top,x+w,y+w-1,top+5,Lucht); Wanden(x,y,top,x+w,y+w-1,top+2,WolWit); Doos(x-1,y-1,top+3,x+w+1,y+w,top+3,WolHemel); Doos(x,y,top+4,x+w,y+w-1,top+4,WolHemel); Doos(x+1,y+1,top+5,x+w-1,y+w-2,top+5,WolWit); Doos(x+2,y+w-1,top,x+3,y+w-1,top+1,Lucht); Zet(x+1,y+w-1,top+1,Glas); Zet(x+4,y+w-1,top+1,Glas); Zet(x+1,y+1,top,Kist); Zet(x+4,y+1,top,Lamp); Doos(x+1,y+1,top-1,x+w-1,y+w-2,top-1,Plank); }
    Zet(cx+2,cy-9,top,Kist); Zet(cx+1,cy-9,top,Lamp); Zet(cx+3,cy-9,top,Lamp);
    // The hanging bridge to the top of the mountain. It sags a little; a railing on both sides.
    const int y0=81,y1=60; const double x0=107.,x1=128.;
    for(int y=y0;y>=y1;y--) {
        const double t=double(y0-y)/(y0-y1),z=top+(TopZ-top)*t-1.6*4.*t*(1.-t); const int x=int(std::floor(x0+(x1-x0)*t+.5)),vol=int(std::floor(z*2.+.5)),h=vol/2;
        for(int d=0;d<3;d++) { if(y<y0-1) for(int q=h;q<h+4;q++) Zet(x+d,y,q,Lucht); if(vol&1) { Zet(x+d,y,h,HalfPlank); if(Hol(x+d,y,h-1)) Zet(x+d,y,h-1,PlankDonker); } else Zet(x+d,y,h-1,Plank); Bezet(x+d,y); }
        for(int d:{-1,3}) if(Hol(x+d,y,h) && y<y0-1 && y>y1) { Zet(x+d,y,h,Hek); if(Hol(x+d,y,h-1)) Zet(x+d,y,h-1,PlankDonker); if(y%5==0) Zet(x+d,y,h+1,Lantaarn); }
    }
}

// ---- The slide of ice: from the top, once and a bit round the mountain, and out over the meadow by the lake.
void Werk::Glijbaan()
{
    // On the top a flat place with a flag, a chest and two lamps.
    const int tx=int(TopX),ty=int(TopY),top=TopZ;
    for(int y=-7;y<=7;y++) for(int x=-7;x<=7;x++) { const double d=std::hypot(x,y); if(d<4.8) { for(int q=top;q<top+12;q++) Zet(tx+x,ty+y,q,Lucht); for(int q=top-1;q>top-9;q--) if(q==top-1 || Hol(tx+x,ty+y,q)) Zet(tx+x,ty+y,q,Sneeuw); Bezet(tx+x,ty+y); } else for(int q=top+(d>6.?1:0);q<top+12;q++) if(Op(tx+x,ty+y,q)==Sneeuw || Op(tx+x,ty+y,q)==Steen) Zet(tx+x,ty+y,q,Lucht); }
    Doos(tx,ty-4,top,tx,ty-4,top+7,Berk);
    for(int i=1;i<6;i++) for(int k=0;k<3;k++) Zet(tx+i,ty-4,top+5+k,(k==1 && i>1 && i<5) || i==3?int(WolGeel):int(WolHemel));      // his star
    Zet(tx-2,ty-4,top,Kist); Lantaarn_(tx+3,ty-3,top); Lantaarn_(tx-1,ty+4,top);
    // The way down: it keeps to the slope, and so it goes round nearly one and a half times before the lake lies below him.
    double hoek=0.,z=top-.4,r=4.6,x=TopX+r,y=TopY+.5; std::vector<Punt3> lijn; for(double q=1.;q<4.6;q+=.5) lijn.push_back({TopX+q,TopY+.5,top-.08*q});
    lijn.push_back({x,y,z});
    for(int n=0;n<900;n++) {
        double doel=r; for(double q=4.;q<44.;q+=.5) if(Berghoogte(TopX+std::cos(hoek)*q,TopY+std::sin(hoek)*q)>=z-1.) doel=q+1.5;
        r+=Klem(doel-r,-.2,.75); hoek+=1./std::max(5.,r); const double nx=TopX+std::cos(hoek)*r,ny=TopY+std::sin(hoek)*r; z=std::max(9.5,z-(hoek>1.6*Pi?.42:.27)*std::hypot(nx-x,ny-y)); x=nx; y=ny; lijn.push_back({x,y,z});
        if(hoek>2.66*Pi || r>40.) break;
    }
    const Punt3 eind=lijn.back(); const int na=std::max(6,int(std::hypot(eind.x-109.,eind.y-95.))); for(int n=1;n<=na;n++) { const double t=double(n)/na; lijn.push_back({eind.x+(109.-eind.x)*t,eind.y+(95.-eind.y)*t,std::max(8.,eind.z+(8.-eind.z)*std::min(1.,t*1.1))}); }       // and with a splash into it
    std::vector<uint8_t> baan(size_t(Breed*Breed),0),streep(size_t(Breed*Breed),0); std::vector<int16_t> hoogte(size_t(Breed*Breed),0); double langs=0.;
    for(size_t n=0;n<lijn.size();n++) { const Punt3 p=lijn[n]; if(n) langs+=std::hypot(p.x-lijn[n-1].x,p.y-lijn[n-1].y); for(int j=-4;j<=4;j++) for(int i=-4;i<=4;i++) { const int a=int(std::floor(p.x))+i,b=int(std::floor(p.y))+j; if(a<0 || b<0 || a>=Breed || b>=Breed) continue; const double d=std::hypot(a+.5-p.x,b+.5-p.y); const size_t at=size_t(b*Breed+a); const uint8_t w=d<1.75?3:d<2.75?2:d<3.6?1:0; if(w>baan[at]) { baan[at]=w; hoogte[at]=int16_t(std::floor(p.z+.5)); streep[at]=uint8_t(int(langs/3.)&1); } } }
    // No dip in it where somebody would come to rest: seen from the lake every block of ice lies as high as the way to it, or higher.
    { std::vector<int> rij[Hoog]; std::vector<uint8_t> al(size_t(Breed*Breed),0); const Punt3 p=lijn.back(); const int q=int(p.y)*Breed+int(p.x); rij[hoogte[size_t(q)]].push_back(q); al[size_t(q)]=1;
        for(int h=0;h<Hoog;h++) for(size_t n=0;n<rij[h].size();n++) { const int c=rij[h][n]; for(int d:{1,-1,Breed,-Breed}) { const int b=c+d; if(b<0 || b>=Breed*Breed || al[size_t(b)] || baan[size_t(b)]!=3) continue; al[size_t(b)]=1; hoogte[size_t(b)]=int16_t(std::max(h,int(hoogte[size_t(b)]))); rij[hoogte[size_t(b)]].push_back(b); } } }
    for(int b=0;b<Breed;b++) for(int a=0;a<Breed;a++) { const size_t at=size_t(b*Breed+a); const int w=baan[at],h=hoogte[at]; if(!w) continue;
        if(Op(a,b,h-1)==Water) continue;
        // Open to the sky all the way, so that he sees it from the village and from it.
        for(int q=w>1?h:h+1;q<TopZ+2;q++) if(const uint8_t o=Op(a,b,q);o==Steen || o==SteenDonker || o==Sneeuw || o==Gras || o==Aarde || o==SteenGoud || o==SteenKristal || q<h+4) if(o!=Water) Zet(a,b,q,Lucht);
        if(w==3) { Zet(a,b,h-1,Ijs); for(int q=h-2;q>h-5;q--) if(Hol(a,b,q)) Zet(a,b,q,Sneeuw); for(int q=h-5;q>-3 && Hol(a,b,q);q--) Zet(a,b,q,Steen); }
        else if(w==2 && std::hypot(a+.5-TopX,b+.5-TopY)<4.8) continue;
        else if(w==2) { Zet(a,b,h-1,Sneeuw); if(h>8) Zet(a,b,h,streep[at]?int(WolWit):int(WolBlauw)); for(int q=h-2;q>h-4;q--) if(Hol(a,b,q)) Zet(a,b,q,Sneeuw); }
        Bezet(a,b); }
    // Blue and red gates over it, so that it is seen from far away.
    for(size_t n=34;n+16<lijn.size();n+=40) { const Punt3 &p=lijn[n],&q=lijn[n+1]; const double lx=q.x-p.x,ly=q.y-p.y,l=std::max(1.e-6,std::hypot(lx,ly)); const int h=int(std::floor(p.z+.5)),s=(n/46)&1?int(WolRood):int(WolHemel); for(double d=-3.;d<=3.;d+=.5) { const int a=int(std::floor(p.x-ly/l*d)),b=int(std::floor(p.y+lx/l*d)); if(std::abs(d)>2.4) { for(int k=0;k<5;k++) Zet(a,b,h+k,s); for(int k=h-1;k>h-8 && Hol(a,b,k);k--) Zet(a,b,k,Sneeuw); } Zet(a,b,h+5,s); } }
}

// ---- The desert: a pyramid with a room of gold, a great cat of sandstone that looks out over it, an oasis, cactus, a canyon to the sea.
void Werk::Woestijn()
{
    const int z=PyraZ;
    for(int k=0;k<=13;k++) { const int h=13-k; for(int y=-h;y<=h;y++) for(int x=-h;x<=h;x++) { Zet(PyraX+x,PyraY+y,z+k,k==13 || (k==12)?int(Goud):k%4==3?int(KleiGeel):int(Zandsteen)); if(k==0) { for(int q=z-1;q>-3 && Hol(PyraX+x,PyraY+y,q);q--) Zet(PyraX+x,PyraY+y,q,Zandsteen); Bezet(PyraX+x,PyraY+y); } } }
    for(int y=-15;y<=15;y++) for(int x=-15;x<=15;x++) if(std::max(std::abs(x),std::abs(y))>13) { const int v=Vloer(PyraX+x,PyraY+y); for(int q=z;q<v;q++) Zet(PyraX+x,PyraY+y,q,Lucht); for(int q=v;q<z;q++) Zet(PyraX+x,PyraY+y,q,Zand); Zet(PyraX+x,PyraY+y,z-1,Zandsteen); Bezet(PyraX+x,PyraY+y); }
    // In from the west: a gallery with lamps, and the room of gold.
    Doos(PyraX-13,PyraY-1,z,PyraX-5,PyraY+1,z+2,Lucht); Doos(PyraX-13,PyraY-1,z+3,PyraX-9,PyraY+1,z+6,Lucht); for(int y:{-2,2}) { Doos(PyraX-13,PyraY+y,z,PyraX-13,PyraY+y,z+4,KleiRood); Zet(PyraX-13,PyraY+y,z+5,Lamp); } Doos(PyraX-13,PyraY-1,z+4,PyraX-13,PyraY+1,z+4,KleiRood); for(int x=PyraX-12;x<PyraX-5;x+=3) for(int y:{-2,2}) Zet(x,PyraY+y,z+1,Lamp);
    Doos(PyraX-5,PyraY-4,z,PyraX+4,PyraY+4,z+4,Lucht); Doos(PyraX-5,PyraY-4,z-1,PyraX+4,PyraY+4,z-1,KleiOranje); for(int x:{-4,0,3}) for(int y:{-4,4}) { Doos(PyraX+x,PyraY+y,z,PyraX+x,PyraY+y,z+4,KleiRood); Zet(PyraX+x,PyraY+y,z+2,Lamp); }
    Doos(PyraX+1,PyraY-1,z,PyraX+3,PyraY+1,z,Goud); Zet(PyraX+2,PyraY,z+1,Kist); Zet(PyraX+4,PyraY-2,z,Goud); Zet(PyraX+4,PyraY+2,z,Goud); Zet(PyraX+4,PyraY-2,z+1,KristalRoze); Zet(PyraX+4,PyraY+2,z+1,KristalBlauw); Zet(PyraX-1,PyraY-3,z,Kist); Zet(PyraX-1,PyraY+3,z,Kist);
    // The cat: lies west of the pyramid, on both sides of the way in there is room.
    { const int x=PyraX-32,y=PyraY+13; for(int j=-6;j<=6;j++) for(int i=-6;i<=15;i++) { const int v=Vloer(x+i,y+j); for(int q=z;q<v+3;q++) Zet(x+i,y+j,q,Lucht); for(int q=v-1;q<z;q++) Zet(x+i,y+j,q,Zand); Bezet(x+i,y+j); }
      const auto poes=[&](int a0,int b0,int c0,int a1,int b1,int c1,int s) { Doos(x+a0,y+b0,z+c0,x+a1,y+b1,z+c1,s); };
      poes(0,-3,0,12,3,3,Zandsteen); poes(1,-2,4,11,2,4,Zandsteen); poes(9,-4,0,13,4,2,Zandsteen);       // body and haunches
      poes(-5,-3,0,0,-2,1,Zandsteen); poes(-5,2,0,0,3,1,Zandsteen); poes(-6,-3,0,-6,-2,0,WolWit); poes(-6,2,0,-6,3,0,WolWit);      // paws
      poes(-1,-3,4,3,3,9,Zandsteen); poes(-2,-1,5,-2,1,6,WolWit); Zet(x-3,y,z+6,WolRoze);              // head and nose
      poes(0,-3,10,1,-2,11,Zandsteen); poes(0,2,10,1,3,11,Zandsteen); Zet(x,y-3,z+10,WolRoze); Zet(x,y+3,z+10,WolRoze); Zet(x-1,y-2,z+8,GlimGroen); Zet(x-1,y+2,z+8,GlimGroen);      // ears and eyes
      for(int q=-3;q<=3;q++) for(int i:{1,3}) Zet(x+i,y+q,z+9,WolBlauw);
      poes(4,-3,4,4,3,8,WolBlauw); poes(-1,-3,3,-1,3,3,Goud); poes(13,4,0,16,4,0,Zandsteen); poes(16,1,0,16,4,0,Zandsteen); Zet(x+16,y+1,z+1,WolBlauw); Zet(x+16,y+1,z,WolBlauw); }
    // The oasis.
    { const int x=168,y=118; for(int j=-6;j<=6;j++) for(int i=-6;i<=6;i++) { const double d=std::hypot(i/1.15,double(j))+.8*Ruis((x+i)*.3,(y+j)*.3,111); if(d>6.) continue; const int v=Vloer(x+i,y+j); for(int q=7;q<v+3;q++) Zet(x+i,y+j,q,Lucht); for(int q=std::min(v,4);q<7;q++) Zet(x+i,y+j,q,d<4. && q>4?int(Water):q==6?int(Gras):int(Zand)); if(d>=4. && Kans(x+i,y+j,0,112)<.35) Zet(x+i,y+j,7,HoogGras); Bezet(x+i,y+j); } Palm(x-5,y-2,7,113); Palm(x+5,y+1,7,114); Palm(x-1,y+5,7,115); }
    for(int n=0;n<26;n++) { const int x=112+int(72.*Kans(n,1,0,116)),y=112+int(56.*Kans(n,2,0,116)); if(!Vrij_(x,y) || !Vrij_(x+1,y) || !Vrij_(x-1,y)) continue; const int v=Vloer(x,y); if(Op(x,y,v-1)!=Zand || v<4) continue; const int h=2+int(3.*Kans(n,3,0,116)); Doos(x,y,v,x,y,v+h,Cactus); if(h>3) { Zet(x+1,y,v+2,Cactus); Zet(x+1,y,v+3,Cactus); if(Kans(n,4,0,116)<.6) Zet(x-1,y,v+1,Cactus); } if(Kans(n,5,0,116)<.5) Zet(x,y,v+h+1,BloemRood); Bezet(x,y); }
    // The canyon: walls with stripes in every colour of clay, and an arch over it, at the eastern sea.
    for(int y=140;y<166;y++) for(int x=164;x<190;x++) {
        const double px=x+.5,py=y+.5,in=Kust(px,py); if(in<=.0) continue;
        const double a=std::abs((px-176.)-7.*std::sin((py-140.)*.16)); const double rand=std::min({Trap(in,.0,.08),Trap(py,140.,146.),1.-Trap(py,160.,166.),Trap(px,164.,169.)}); const double h=5.+15.*Trap(a,2.4,4.6)*rand+1.5*Ruis(px/4.,py/4.,117)*rand;
        const int nu=Vloer(x,y),hoog=a<3.2?2:std::max(nu,int(h)); for(int q=hoog;q<nu;q++) Zet(x,y,q,Lucht);
        for(int q=-2;q<hoog;q++) { const int b=(q+int(1.2*Ruis(px/9.,py/9.,118)+30.))%9; if(q>=nu || q>1) Zet(x,y,q,b<2?int(KleiRood):b<3?int(WolWit):b<5?int(KleiOranje):b<6?int(KleiGeel):b<8?int(KleiRood):int(Zandsteen)); if(Op(x,y,q)==WolWit) Zet(x,y,q,Zandsteen); }
        if(a<3.2) Zet(x,y,1,Zand);
        const double boog=std::abs(py-153.); if(a<4.5 && boog<2.6) for(int q=12+int(a*a*.0);q<16;q++) if(q>=11+int(3.-a*.6)) Zet(x,y,q,q&1?int(KleiOranje):int(KleiRood));
        Bezet(x,y);
    }
}

// ---- The jungle: trees of twenty metres, the greatest of all with stairs round it and a house in it, a stepped temple.
void Werk::Oerwoud()
{
    // The giant.
    { const int x=BoomX,y=BoomY,z=BoomZ,hoog=24; for(int j=-6;j<=6;j++) for(int i=-6;i<=6;i++) if(std::hypot(i,j)<6.5) { const int v=Vloer(x+i,y+j); for(int q=z;q<v+3;q++) Zet(x+i,y+j,q,Lucht); for(int q=v-1;q<z;q++) Zet(x+i,y+j,q,q==z-1?int(Gras):int(Aarde)); Bezet(x+i,y+j); }
      for(int k=0;k<hoog;k++) for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) if(std::hypot(i,j)<(k<2?3.2:2.4)) Zet(x+i,y+j,z+k,StamOerwoud);
      for(const auto& [a,b,k,r]:{std::array{0,0,26,10},std::array{8,3,20,6},std::array{-8,-2,21,6},std::array{2,-8,19,6},std::array{-3,8,22,6}}) for(int q=-4;q<=4;q++) for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) { const double d=std::sqrt(double(i*i+j*j)+4.5*q*q)/r; if(d<1.-.22*Kans(i+a,j+b,q+k,121) && d>.35 && Op(x+a+i,y+b+j,z+k+q)==Lucht) Zet(x+a+i,y+b+j,z+k+q,BladOerwoud); }
      // Stairs that wind round the trunk, half a block at a time.
      double w=3.44; int laatst=-1; for(int n=0;n<16*2*4;n++) { const int k=n/8; const double hx=std::cos(w)*3.6,hy=std::sin(w)*3.6; const int i=int(std::floor(hx+.5)),j=int(std::floor(hy+.5)); w+=2.*Pi/(22.*4.); (void)laatst; const int h2=n/4; for(int e=0;e<2;e++) { const int a=x+i+(e?(hx>0.?1:-1)*(std::abs(hx)>=std::abs(hy)):0),b=y+j+(e?(hy>0.?1:-1)*(std::abs(hy)>std::abs(hx)):0); if(Op(a,b,z+k)==StamOerwoud) continue; for(int q=1;q<4;q++) if(Op(a,b,z+k+q)==BladOerwoud) Zet(a,b,z+k+q,Lucht); if(h2&1) Zet(a,b,z+k,Plank); else if(Op(a,b,z+k)!=Plank) Zet(a,b,z+k,HalfPlank); } laatst=k; }
      // The house in the tree: a deck round the trunk with a railing, lamps, a hut on one side.
      const int f=z+16; for(int j=-7;j<=7;j++) for(int i=-7;i<=7;i++) { const double d=std::hypot(i,j); if(d<7.4) { for(int q=f+1;q<f+5;q++) if(Op(x+i,y+j,q)!=StamOerwoud) Zet(x+i,y+j,q,Lucht); if(d>2.5) { const bool gat=i>=-1 && i<=5 && j>=-5 && j<=-1; if(!gat) Zet(x+i,y+j,f,Plank); else for(int q=f-3;q<=f;q++) if(Op(x+i,y+j,q)==BladOerwoud) Zet(x+i,y+j,q,Lucht); } if(d>6.4) Zet(x+i,y+j,f+1,Hek); } }
      w=0.; for(int q=0;q<8;q++) { const double a=q*Pi/4.+.3; const int i=int(std::floor(std::cos(a)*6.9+.5)),j=int(std::floor(std::sin(a)*6.9+.5)); Zet(x+i,y+j,f+2,Lantaarn); Zet(x+i,y+j,f+1,Hek); }
      Doos(x-6,y-2,f+1,x-3,y+2,f+3,Lucht); Wanden(x-6,y-3,f+1,x-3,y+2,f+3,Plank); Doos(x-7,y-4,f+4,x-2,y+3,f+4,WolRood); Doos(x-4,y+2,f+1,x-4,y+2,f+2,Lucht); Zet(x-6,y,f+2,Glas); Zet(x-5,y-2,f+1,Kist); Zet(x-4,y-2,f+3,Lamp); }
    // The temple: steps on four sides, a room below with a chest, a fire on top.
    { const int x=28,y=128; int z=0; for(int j=-7;j<=7;j+=7) for(int i=-7;i<=7;i+=7) z=std::max(z,Vloer(x+i,y+j)); z=std::min(z,10); for(int k=0;k<7;k++) { const int h=8-k; for(int j=-h;j<=h;j++) for(int i=-h;i<=h;i++) { Zet(x+i,y+j,z+k,Kans(x+i,y+j,k,122)<.45?int(Mos):int(Kei)); if(k==0) { for(int q=z-1;q>-3 && Hol(x+i,y+j,q);q--) Zet(x+i,y+j,q,Kei); Bezet(x+i,y+j); } } } for(int j=-9;j<=9;j++) for(int i=-9;i<=9;i++) for(int q=z+7;q<z+14;q++) if(Op(x+i,y+j,q)!=Lucht) Zet(x+i,y+j,q,Lucht);
      for(int i:{-1,1}) for(int j:{-1,1}) { Doos(x+i,y+j,z+7,x+i,y+j,z+9,Kei); }
      Doos(x-1,y-1,z+10,x+1,y+1,z+10,Mos); Zet(x,y,z+7,Goud); Zet(x,y,z+8,PompoenLach);
      Doos(x+3,y-1,z,x+8,y+1,z+2,Lucht); Doos(x-3,y-3,z,x+3,y+3,z+3,Lucht); Doos(x-3,y-3,z-1,x+3,y+3,z-1,Mos); Zet(x-3,y,z,Kist); Zet(x-3,y-2,z,Goud); Zet(x-3,y+2,z,Goud); for(int i:{-3,3}) for(int j:{-3,3}) Zet(x+i,y+j,z+2,KristalGroen); }
    // A pool with lilies.
    { const int x=70,y=150; for(int j=-5;j<=5;j++) for(int i=-6;i<=6;i++) { const double d=std::hypot(i/1.2,double(j))+.7*Ruis((x+i)*.3,(y+j)*.3,123); if(d>5.) continue; const int v=Vloer(x+i,y+j); const int p=6; for(int q=p;q<v+4;q++) Zet(x+i,y+j,q,Lucht); for(int q=std::min(v,p-3);q<p;q++) Zet(x+i,y+j,q,d<4. && q>p-3?int(Water):q==p-1?int(Gras):int(Aarde)); Bezet(x+i,y+j); } }
    for(int n=0;n<150;n++) {
        const int x=14+int(76.*Kans(n,1,0,124)),y=112+int(58.*Kans(n,2,0,124)); if(Waarheen(x+.5,y+.5).oerwoud<.5 || Kust(x+.5,y+.5)<.10) continue;
        bool vrij=true; for(int j=-2;j<=3;j++) for(int i=-2;i<=3;i++) vrij&=Vrij_(x+i,y+j); if(!vrij) continue;
        const int v=Vloer(x,y); if(Kans(n,3,0,124)<.55) { Reus(x,y,v,11+int(8.*Kans(n,4,0,124)),4.5+2.5*Kans(n,5,0,124)); Bezet(x-3,y-3,x+4,y+4); } else { Boom(x,y,v,BladOerwoud,125); Bezet(x-1,y-1,x+1,y+1); }
    }
}

// ---- The pink wood in the north, with mushrooms as high as a house. One of them is a house.
void Werk::Bosje()
{
    { const int x=76,y=30,z=9,r=6; for(int j=-r-1;j<=r+1;j++) for(int i=-r-1;i<=r+1;i++) { const double d=std::hypot(i,j); if(d<7.5) { const int v=Vloer(x+i,y+j); for(int q=z;q<v+3;q++) Zet(x+i,y+j,q,Lucht); for(int q=v-1;q<z;q++) Zet(x+i,y+j,q,q==z-1?int(Gras):int(Aarde)); Bezet(x+i,y+j); } if(d<3.5) { Zet(x+i,y+j,z-1,Plank); for(int k=0;k<5;k++) Zet(x+i,y+j,z+k,d>2.5?int(Steel):int(Lucht)); }
        for(int k=0;k<6;k++) { const double e=std::sqrt(d*d/((r+1.2)*(r+1.2))+k*k/30.); if(e<1. && (k==0?d>2.6:e>.74)) Zet(x+i,y+j,z+4+k,HoedRood); } } Doos(x-3,y,z,x-3,y+1,z+1,Lucht); Zet(x,y+3,z+2,Glas); Zet(x,y-3,z+2,Glas); Zet(x,y,z+7,Lamp); Zet(x+2,y,z,Kist); Zet(x+1,y-2,z,WolRoze); Zet(x-4,y-1,z,Hek); Zet(x-4,y-1,z+1,Lantaarn); }
    int telt=0; for(int n=0;n<130;n++) {
        const int x=34+int(66.*Kans(n,1,0,131)),y=8+int(46.*Kans(n,2,0,131)); if(Waarheen(x+.5,y+.5).bloesem<.42 || Kust(x+.5,y+.5)<.07 || Berghoogte(x+.5,y+.5)>9.) continue;
        bool vrij=true; for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++) vrij&=Vrij_(x+i,y+j); if(!vrij) continue;
        const int v=Vloer(x,y); if(++telt%5==0) Paddo(x,y,v,4+int(4.*Kans(n,3,0,131)),2+int(2.*Kans(n,4,0,131)),HoedRood); else Boom(x,y,v,Kans(n,5,0,131)<.82?int(BladRoze):int(BladLicht),132); Bezet(x-2,y-2,x+2,y+2);
    }
}

// ---- The strip: 160 metres, flat, above the beach in the south. White lines and lamps on both sides.
void Werk::Baan()
{
    for(int x=12;x<=179;x++) for(int y=BaanY-6;y<=BaanY+6;y++) {
        for(int q=BaanZ;q<BaanZ+12;q++) Zet(x,y,q,Lucht);
        const bool rand=std::abs(y-BaanY)==6; Zet(x,y,BaanZ-1,rand?int(Zandsteen):y==BaanY && x%12<6 && x>24 && x<167?int(WolWit):(x>=16 && x<=20) || (x>=171 && x<=175)?((y-BaanY+20)%3?int(WolWit):int(SteenGlad)):int(SteenGlad));
        if(Kust(x+.5,y+.5)<=0. || Hol(x,y,0)) { Zet(x,y,0,rand || x%10<2?int(Kei):int(Lucht)); if(x%10<2 && std::abs(y-BaanY)>=4) for(int q=-1;q>=-3;q--) if(Hol(x,y,q)) Zet(x,y,q,Kei); }
        Bezet(x,y);
    }
    for(int x=16;x<=176;x+=10) for(int y:{BaanY-6,BaanY+6}) if(std::abs(x-58)>4 && std::abs(x-124)>4) Zet(x,y,BaanZ-1,Lamp);
    for(int x:{58,124}) for(int d=-2;d<=1;d++) for(int y=166;y<=BaanY-6;y++) { for(int q=BaanZ;q<BaanZ+5;q++) Zet(x+d,y,q,Lucht); if(!Van(Op(x+d,y,BaanZ-1)).Vast()) { Zet(x+d,y,BaanZ-1,Plank); } Bezet(x+d,y); }
    // A wind sock and a small tower.
    Doos(90,BaanY+6,BaanZ,90,BaanY+6,BaanZ+5,Hek); for(int i=0;i<4;i++) Zet(90+i,BaanY+6,BaanZ+6,i&1?int(WolWit):int(WolOranje));
}

// ---- A balloon over the meadow, on a rope.
void Werk::Ballon()
{
    const int x=24,y=118,z=std::max(Vloer(x,y),3); const int kleur[]={WolRood,WolGeel,WolHemel,WolWit};
    for(int k=0;k<17;k++) { const double t=k/16.,r=k<6?1.6+k*1.05:7.6*std::sqrt(std::max(0.,1.-(t-.52)*(t-.52)/.235)); for(int j=-8;j<=8;j++) for(int i=-8;i<=8;i++) { const double d=std::hypot(i,j); if(d<r && d>r-1.35) { const int vak=int((std::atan2(double(j),double(i))+Pi)/(2.*Pi)*12.); Zet(x+i,y+j,z+12+k,k==0?int(PlankDonker):kleur[vak%4]); } } }
    for(int i:{-1,1}) for(int j:{-1,1}) Doos(x+i,y+j,z+6,x+i,y+j,z+12,Hek);
    Wanden(x-2,y-2,z+5,x+2,y+2,z+6,Hooi); Doos(x-2,y-2,z+4,x+2,y+2,z+4,Plank); Zet(x,y,z+11,Lamp); Zet(x,y,z+5,Kist);
    for(int q=0;q<4;q++) Zet(x-3,y,z+q,Hek);
    // Steps up to it: hay, for whoever wants to go and look.
    for(int q=0;q<=4;q++) { Doos(x+3+(4-q)*2,y-1,z,x+4+(4-q)*2,y+1,z+q,q&1?int(WolGeel):int(WolRood)); } Doos(x+2,y-1,z+5,x+2,y+1,z+6,Lucht);
    Bezet(x-4,y-4,x+13,y+4);
}

// ---- And then what grows by itself.
void Werk::Groei()
{
    for(int n=0;n<240;n++) { // pines on the mountain
        const int x=84+int(104.*Kans(n,1,0,141)),y=4+int(100.*Kans(n,2,0,141)); const double b=Berghoogte(x+.5,y+.5); if(b<7. || b>33. || !Vrij_(x,y) || Kust(x+.5,y+.5)<.03) continue;
        const int v=Vloer(x,y); if(std::abs(Vloer(x+2,y)-v)>3 || std::abs(Vloer(x,y+2)-v)>3) continue; const uint8_t s=Op(x,y,v-1); if(s!=Gras && s!=Sneeuw && s!=Steen) continue; bool vrij=true; for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++) vrij&=Vrij_(x+i,y+j); if(!vrij) continue; Den(x,y,v,142); Bezet(x-1,y-1,x+1,y+1); }
    for(int n=0;n<150;n++) { // trees on the meadow, but not everywhere: there is an open field to build on, north of the lake
        const int x=16+int(100.*Kans(n,1,0,143)),y=40+int(86.*Kans(n,2,0,143)); if(Waarheen(x+.5,y+.5).weide<.5 || Kust(x+.5,y+.5)<.09 || Berghoogte(x+.5,y+.5)>7. || (x>64 && x<100 && y>42 && y<66)) continue;
        bool vrij=true; for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++) vrij&=Vrij_(x+i,y+j); if(!vrij || Kans(n,3,0,143)<.35) continue; Boom(x,y,Vloer(x,y),Kans(n,4,0,143)<.7?int(Blad):int(BladLicht),144); Bezet(x-2,y-2,x+2,y+2); }
    for(int n=0;n<14;n++) { const int x=14+int(12.*Kans(n,1,0,145)),y=86+int(80.*Kans(n,2,0,145)); if(!Vrij_(x,y) || Kust(x+.5,y+.5)<.03 || Kust(x+.5,y+.5)>.2) continue; Palm(x,y,Vloer(x,y),146); Bezet(x-3,y-3,x+3,y+3); }
    for(int y=0;y<Breed;y++) for(int x=0;x<Breed;x++) { // flowers in patches, grass, ferns in the jungle
        if(!Vrij_(x,y)) continue;
        const int v=Vloer(x,y); if(Op(x,y,v-1)!=Gras || Op(x,y,v)!=Lucht) continue; const Streek s=Waarheen(x+.5,y+.5); const double k=Kans(x,y,0,147),veld=Golf(x+.5,y+.5,9.,148,2);
        if(s.oerwoud>.5) { if(k<.22) Zet(x,y,v,k<.15?int(Varen):int(HoogGras)); continue; }
        if(veld>.28 && k<.42) Zet(x,y,v,BloemRood+int(3.*Klem((Golf(x+.5,y+.5,17.,149,2)+.5),0.,.999))); else if(k<.09) Zet(x,y,v,HoogGras);
    }
}

void Werk::Rand() { for(int y=0;y<Breed;y++) for(int x=0;x<Breed;x++) if(Van(Op(x,y,-3)).Vast()) Zet(x,y,-3,Bodem); }
}

void Bouw(Grond& g)
{
    std::fill(g.Alles().begin(),g.Alles().end(),uint8_t(Lucht));
    Werk w(g);
    w.Land(); w.Water_(); w.Wegen(); w.Grotten(); w.Woestijn(); w.Oerwoud(); w.Bosje(); w.Dorp(); w.Haven(); w.Baan(); w.Hemel(); w.Glijbaan(); w.Mijn(); w.Regenboog(); w.Ballon(); w.Groei(); w.Rand();
}

const std::vector<Oord>& Oorden()
{
    static const std::vector<Oord> alle={
        {"poort",41.5,84.5,9.,0.},{"steiger",2.,85.,1.,0.},{"meer",80.,92.,9.,0.},{"regenboog",39.,111.5,9.,0.},{"lucht",99.,96.,42.,-1.2},{"top",132.5,57.5,45.,2.6},
        {"mijn",97.,61.,10.,0.},{"hal",128.,52.,3.,.6},{"piramide",130.,134.5,8.,0.},{"boom",54.,130.,9.,2.6},{"tempel",40.,128.5,9.,3.14},{"paddo",70.,31.,9.,0.},{"baan",20.,181.5,2.,0.},{"weide",82.,54.,9.,-.4}};
    return alle;
}
const Oord& Waar(const char* id) { for(const Oord& o:Oorden()) if(std::string(o.id)==id) return o; return Oorden().front(); }
}
