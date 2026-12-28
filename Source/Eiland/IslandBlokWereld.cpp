// His hands on the island of blocks: what he points at, digging, building, the way back, the chests, and how all of it is kept. No engine and no game in here.
#include "IslandBlokWereld.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::blok
{
namespace
{
constexpr double Tel=.21;                                      // a block every so many seconds while he holds the button
constexpr double Eerst=.34;                                    // and a little longer before the second one: a tap is one block
int Vl(double v) { return int(std::floor(v)); }
constexpr int Zijden[6][3]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
bool Plant(uint8_t s) { const Vorm v=Van(s).vorm; return v==Vorm::Kruis || v==Vorm::Plat; }
// What a chest puts into his hand: the finest kinds, one after the other.
constexpr uint8_t Verrassing[]={Goud,KristalBlauw,Stuiter,HoedGloei,GlimRood,KristalGroen,Lantaarn,PompoenLach,GlimBlauw,KristalRoze,BladRoze,GlimPaars,Ijs,GlimGeel,Lava,HoedRood,GlimGroen,Water,GlimOranje,WolHemel,Lamp,GlimIndigo,Glas,Kist};
}

const Grond& Basis() { static const std::unique_ptr<const Grond> g=[] { auto n=std::make_unique<Grond>(); Bouw(*n); return n; }(); return *g; }
const std::vector<int>& Kisten()
{
    static const std::vector<int> k=[] { std::vector<int> uit; const auto& a=Basis().Alles(); for(int q=0;q<Cellen;q++) if(a[size_t(q)]==Kist && uit.size()<32) uit.push_back(q); return uit; }();
    return k;
}

void Wereld::Zet(int plek1,uint8_t soort,std::vector<Ruil>* bij)
{
    uint8_t& c=g.Alles()[size_t(plek1)]; if(c==soort) return;
    const Ruil s{plek1,c,soort}; c=soort; ++stempel; log.push_back(s); if(bij) bij->push_back(s);
    if(log.size()>60000) { log.erase(log.begin(),log.begin()+30000); eerder+=30000; }
}

void Wereld::Meld(Wat w,uint8_t soort,double x,double y,double z)
{
    gebeurd.push_back({w,soort,x,y,z}); if(gebeurd.size()>400) { gebeurd.erase(gebeurd.begin(),gebeurd.begin()+200); gebeurdEerder+=200; }
}

// Where he points: at the block in the middle of the picture when his arms reach that far. Otherwise he does not have to look for it: the line bends down until it
// meets something before his feet. There is always something to point at.
void Wereld::Richt(const Handen& h)
{
    wijst=recht=kan=toren=false; raak=Raak{};
    double d[3]={h.lijn[0],h.lijn[1],h.lijn[2]}; const double lang=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]); if(!h.richt || lang<1.e-6) return;
    for(double& e:d) e/=lang;
    const double bx=v.x,by=v.y,bz=v.z+1.3; const auto ver=[&](const Raak& r) { return std::sqrt((r.cel.i+.5-bx)*(r.cel.i+.5-bx)+(r.cel.j+.5-by)*(r.cel.j+.5-by)+(Onder+r.cel.k+.5-bz)*(Onder+r.cel.k+.5-bz)); };
    {   // From the lens, but only from where he is himself: what stands between the lens and his back does not count.
        const double ox=h.oog[0]-HoekX,oy=h.oog[1]-HoekY,oz=h.oog[2],t=std::max(0.,(bx-ox)*d[0]+(by-oy)*d[1]+(bz-oz)*d[2]-.2);
        // Looking down at his own feet he means what is under them, not what lies in front of his toes.
        const Raak r=d[2]<-.915 && !v.zwemt?Straal(g,bx,by,bz,0.,0.,-1.,Bereik):Straal(g,ox+d[0]*t,oy+d[1]*t,oz+d[2]*t,d[0],d[1],d[2],Bereik+2.);
        if(r.is && ver(r)<Bereik) { raak=r; wijst=recht=true; }
    }
    const double vlak=std::hypot(d[0],d[1]),fx=vlak>1.e-6?d[0]/vlak:1.,fy=vlak>1.e-6?d[1]/vlak:0.;
    if(!wijst) for(double a=std::min(.5,std::atan2(d[2],vlak));a>-1.35 && !wijst;a-=.06) { const Raak r=Straal(g,bx,by,v.z+1.5,fx*std::cos(a),fy*std::cos(a),std::sin(a),Bereik); if(r.is && ver(r)<Bereik) { raak=r; wijst=true; } }

    // And where a block would come.
    const auto leeg=[&](const Cel& c) { return Binnen(c.i,c.j,c.k) && c.k<Hoog-3 && (!Van(g.At(c)).Vast() || Plant(g.At(c))); };
    const auto inhem=[&](const Cel& c) { return c.i+1>v.x-Dun && c.i<v.x+Dun && c.j+1>v.y-Dun && c.j<v.y+Dun && Onder+c.k+1.>v.z+.02 && Onder+c.k<v.z+Lang; };
    const int voet=Vl(v.z-Onder+.05);
    // As long as he holds the button on that bridge, only the bridge goes on: when it is far enough ahead of him it waits.
    const bool verder=brug && h.zet && wasZet && !v.zwemt; langs=false;
    if((!recht || verder) && !v.zwemt) {
        // Over an edge: the floor goes on before his feet, and so he walks a bridge out over the water.
        for(double r=.3;r<3.2;r+=.2) { const Cel c{Vl(bx+fx*r),Vl(by+fy*r),Vl(v.grond-Onder-.5)}; if(!Binnen(c.i,c.j,c.k)) break; if(g.Vast(c.i,c.j,c.k+1)) break; if(leeg(c)) { bool vast=false; for(int q=2;q<6;q++) vast|=g.Vast(c.i+Zijden[q][0],c.j+Zijden[q][1],c.k); if(vast && !inhem(c)) { plek=c; kan=langs=true; } break; } }
    }
    if(!kan && wijst && !verder) {
        Cel c=raak.voor; if(Plant(g.At(raak.cel)) && g.Vast(raak.cel.i,raak.cel.j,raak.cel.k-1)) c=raak.cel;       // a flower gives way
        if(leeg(c)) {
            if(!inhem(c)) { plek=c; kan=true; }
            else if(c.k==voet && raak.kant==0 && Past(g,v.x,v.y,Onder+c.k+1.02)) { plek=c; kan=toren=true; }           // under his own feet: up he goes
        }
    }
}

bool Wereld::Weg(const Cel& c,bool nieuw)
{
    if(!Binnen(c.i,c.j,c.k)) return false;
    const uint8_t s=g.At(c); if(s==Lucht || s==Bodem) { if(nieuw && s==Bodem) Meld(Wat::Kan,s,c.i+.5,c.j+.5,Onder+c.k+.5); return false; }
    if(s==Kist && nieuw) for(size_t n=0;n<Kisten().size();n++) if(Kisten()[n]==Plek(c.i,c.j,c.k) && !(open>>n&1)) { Open(int(n)); return false; }
    if(s==Kist && !nieuw) return false;                                             // a chest never goes by accident, in the middle of a stroke
    if(s==Boemblok) { if(nieuw) Steek(Plek(c.i,c.j,c.k)); return nieuw; }              // a hit, and it begins to tremble
    std::vector<Ruil>& bij=stappen.back(); Zet(Plek(c.i,c.j,c.k),Lucht,&bij); Meld(Wat::Weg,s,c.i+.5,c.j+.5,Onder+c.k+.5);
    // What grew on it falls off.
    if(c.k+1<Hoog && Plant(g.At(c.i,c.j,c.k+1))) { const uint8_t p=g.At(c.i,c.j,c.k+1); Zet(Plek(c.i,c.j,c.k+1),Lucht,&bij); Meld(Wat::Weg,p,c.i+.5,c.j+.5,Onder+c.k+1.5); }
    return true;
}

bool Wereld::Bouw1(const Cel& c,bool omhoog)
{
    const uint8_t s=Hand(); if(s==Lucht || s>=Soorten || !Binnen(c.i,c.j,c.k)) return false;
    std::vector<Ruil>& bij=stappen.back(); Zet(Plek(c.i,c.j,c.k),s,&bij); Meld(Wat::Zet,s,c.i+.5,c.j+.5,Onder+c.k+.5);
    if(omhoog && Van(s).Vast() && Van(s).vorm!=Vorm::Paal && !v.zwemt) { v.grond=std::max(v.grond,Onder+c.k+Van(s).Top()); if(v.los) { v.los=false; v.vz=0.; } }
    return true;
}

bool Wereld::Terug()
{
    while(!stappen.empty() && stappen.back().empty()) stappen.pop_back();
    if(stappen.empty()) return false;
    const std::vector<Ruil> s=std::move(stappen.back()); stappen.pop_back();
    for(size_t n=s.size();n-->0;) { if(g.Alles()[size_t(s[n].plek)]!=s[n].nieuw) continue;      // Bouwbot did something there since: that stays
        Zet(s[n].plek,s[n].oud,nullptr); if(n<12) { const Cel c=Uit(s[n].plek); Meld(Wat::Terug,s[n].oud?s[n].oud:s[n].nieuw,c.i+.5,c.j+.5,Onder+c.k+.5); } }
    return true;
}

int Wereld::KistBij(double x,double y,double z,double ver) const
{
    int beste=-1; for(size_t n=0;n<Kisten().size();n++) if(!(open>>n&1)) { const Cel c=Uit(Kisten()[n]); if(g.At(c)!=Kist) continue; const double d=std::sqrt((c.i+.5-x)*(c.i+.5-x)+(c.j+.5-y)*(c.j+.5-y)+(Onder+c.k-z)*(Onder+c.k-z)); if(d<ver) { ver=d; beste=int(n); } }
    return beste;
}

int Wereld::Knop() const
{
    if(kar.zit) return 4;
    if(KistBij(v.x,v.y,v.z,2.4)>=0) return 1;
    if(kar.bij) return 4;
    if(volk.bij<0) return bot.bij?2:0;
    if(!bot.bij) return 3;
    double a=std::atan2(bot.y-v.y,bot.x-v.x)-volk.kijkt; while(a>3.14159265) a-=6.2831853; while(a<-3.14159265) a+=6.2831853; return std::hypot(bot.x-v.x,bot.y-v.y)+std::abs(a)*.9<volk.kost+.15?2:3;
}

void Wereld::Open(int n)
{
    open|=1u<<n; ++stempel; const Cel c=Uit(Kisten()[size_t(n)]); const uint8_t s=Verrassing[size_t(n)%std::size(Verrassing)];
    // What was in it lies in his hand: in the last place of his row, and that is the one he holds now.
    vak=Vakken-1; rij[size_t(vak)]=s; Meld(Wat::Kist,s,c.i+.5,c.j+.5,Onder+c.k+1.);
}

void Wereld::Handel(const Handen& h,double dt)
{
    sinds+=dt; hulp+=dt; wacht=std::max(0.,wacht-dt);
    if(h.muur) muur=!muur;
    if(h.kies>0 && h.kies<Soorten) { rij[size_t(vak)]=uint8_t(h.kies); ++stempel; Meld(Wat::Rol,uint8_t(h.kies),v.x,v.y,v.z+1.); }
    if(h.vak>=0 && h.vak<Vakken && h.vak!=vak) { vak=h.vak; ++stempel; Meld(Wat::Rol,Hand(),v.x,v.y,v.z+1.); }
    if(h.rol) { vak=((vak+h.rol)%Vakken+Vakken)%Vakken; ++stempel; Meld(Wat::Rol,Hand(),v.x,v.y,v.z+1.); }
    // The last thing undone; held down it goes on with the one before that.
    terugt=h.terug?terugt+dt:0.; if(h.terug && (!wasTerug || terugt>.7)) { if(wasTerug) terugt=.56; if(!Terug() && !wasTerug) Meld(Wat::Kan,Lucht,v.x,v.y,v.z+1.); } wasTerug=h.terug;
    if(muur) { wasWeg=h.weg; wasZet=h.zet; bezig=wijst=kan=false; return; }

    const bool weg=h.weg,zet=h.zet && !h.weg,begin=(weg && !wasWeg)||(zet && !wasZet);
    if(begin) { stappen.emplace_back(); if(stappen.size()>400) stappen.erase(stappen.begin(),stappen.begin()+100); slag=0; wacht=0.; laatst={-9,-9,-9}; brug=false; }
    bezig=begin || (bezig && (weg || zet));      // a button that was still down from something else does nothing until he lets it go
    if(bezig && wacht<=0. && !stappen.empty()) {
        bool deed=false;
        if(weg) {
            Cel c=raak.cel; bool is=wijst;
            // Held down against a wall he digs a gallery that he fits in: after the block before his head the one before his feet, and the other way round.
            if(slag>0 && laatstKant>=2 && laatst.i>=0) {
                const int voet=Vl(v.grond-Onder+.05),ander=laatst.k==voet?voet+1:laatst.k==voet+1?voet:-1;
                if(ander>=0 && g.Vast(laatst.i,laatst.j,ander) && g.At(laatst.i,laatst.j,ander)!=Kist) { c={laatst.i,laatst.j,ander}; is=true; }
            }
            const int kant=is && c==raak.cel?raak.kant:laatstKant;
            if(is) { deed=Weg(c,begin); if(deed) { laatst=c; laatstKant=kant; } }
        } else if(kan) {
            // Held down it goes on along a floor or a wall, but never towards himself: a block does not lean on one from the same stroke.
            if(slag==0) brug=langs;
            bool eigen=false; if(slag>0 && !toren && !langs && recht) for(const Ruil& s:stappen.back()) eigen|=s.nieuw && s.plek==Plek(raak.cel.i,raak.cel.j,raak.cel.k);
            if(!eigen) { deed=Bouw1(plek,toren); if(deed) laatst=plek; }
        } else if(begin) Meld(Wat::Kan,Lucht,v.x,v.y,v.z+1.);
        if(deed) { ++slag; sinds=0.; wacht=slag==1?Eerst:toren?.30:Tel; }
        else if(begin) wacht=.12;
    }
    wasWeg=h.weg; wasZet=h.zet;
}

// ---- The block that goes boom. Everything loose within three metres and a half goes up in paper snow; a chest, the bottom of the island and the threshold of the gate stay. Whoever stands
// beside it makes a great leap, and R brings back all of it at once.
void Wereld::Steek(int p,double duur)
{
    if(g.Alles()[size_t(p)]!=Boemblok) return;
    for(const Boem& b:boem) if(b.plek==p) return;
    boem.push_back({p,0.,duur}); const Cel c=Uit(p); Meld(Wat::Tril,Boemblok,c.i+.5,c.j+.5,Onder+c.k+.5);
}
void Wereld::Knal(int p)
{
    const Cel m=Uit(p); const double mx=m.i+.5,my=m.j+.5,mz=Onder+m.k+.5; if(g.Alles()[size_t(p)]!=Boemblok) return;
    // One after the other in a row belongs to one undo: a chain is one bang.
    if(stappen.empty() || knalt<=0.) { stappen.emplace_back(); if(stappen.size()>400) stappen.erase(stappen.begin(),stappen.begin()+100); } knalt=.9; std::vector<Ruil>& bij=stappen.back(); bezig=false;
    Zet(p,Lucht,&bij); Meld(Wat::Boem,Boemblok,mx,my,mz); int stuk=0;
    for(int k=m.k+4;k>=m.k-4;k--) for(int j=m.j-4;j<=m.j+4;j++) for(int i=m.i-4;i<=m.i+4;i++) {
        const uint8_t s=g.At(i,j,k); if(!Binnen(i,j,k) || k<=0 || s==Lucht || s==Bodem || s==Kist || s==Water || s==Lava) continue; const double d=std::sqrt((i+.5-mx)*(i+.5-mx)+(j+.5-my)*(j+.5-my)+(Onder+k+.5-mz)*(Onder+k+.5-mz)); const int lot=int((unsigned(i)*73856093u^unsigned(j)*19349663u^unsigned(k)*83492791u)%100u); if(d>2.9+lot*.008) continue;
        if(std::hypot(i+.5-(Hier().x-HoekX),j+.5-(Hier().y-HoekY))<3.2 && k<=int(Hier().z-Onder)-1 && k>=int(Hier().z-Onder)-3) continue;
        if(s==Boemblok) { Steek(Plek(i,j,k),.12+d*.07); continue; }
        Zet(Plek(i,j,k),Lucht,&bij); if(lot%3==0 && stuk<26) { ++stuk; Meld(Wat::Weg,s,i+.5,j+.5,Onder+k+.5); }
        if(k+1<Hoog && Plant(g.At(i,j,k+1))) Zet(Plek(i,j,k+1),Lucht,&bij);
    }
    // And up he goes, as from a bouncy block, away from the middle.
    const double dx=v.x-mx,dy=v.y-my,dz=v.z+.8-mz,ver=std::sqrt(dx*dx+dy*dy+dz*dz); if(ver<5.2 && !v.zwemt) { const double f=1.-ver/6.5,vlak=std::max(.3,std::hypot(dx,dy)); v.vz=std::max(v.vz,5.5+6.5*f); v.vx=dx/vlak*4.5*f; v.vy=dy/vlak*4.5*f; v.hup=.55; v.los=true; v.stoot|=Veer; }
    for(Wezen& q:volk.wie) if(q.is && std::hypot(q.x-mx,q.y-my)<9.) { q.blij=1.2; if(q.z>-2. && std::hypot(q.x-mx,q.y-my)<4.5) q.vz=5.; }
    sinds=0.;
}
void Wereld::Leeft(double dt)
{
    knalt=std::max(0.,knalt-dt); std::vector<int> nu; for(size_t n=0;n<boem.size();) { boem[n].tijd+=dt; if(g.Alles()[size_t(boem[n].plek)]!=Boemblok) { boem.erase(boem.begin()+ptrdiff_t(n)); continue; } if(boem[n].tijd>=boem[n].duur) { nu.push_back(boem[n].plek); boem.erase(boem.begin()+ptrdiff_t(n)); continue; } ++n; }
    for(int p:nu) Knal(p);
}

// ---- Kept beside his island, in a store of its own: what Bouwbot built, and the wool of the sheep.
std::string Wereld::BewaarLeven() const { const std::string b=bot.Bewaar(),v1=volk.Bewaar(); std::string s="LEVEN1"; for(int n=0;n<4;n++) s+=char(b.size()>>8*n&255u); return s+b+v1; }
bool Wereld::LeesLeven(const std::string& s)
{
    if(s.size()<10 || std::memcmp(s.data(),"LEVEN1",6)) return false;
    size_t n=0; for(size_t k=0;k<4;k++) n|=size_t(uint8_t(s[6+k]))<<8*k; if(10+n>s.size()) return false;
    const bool a=bot.Lees(s.substr(10,n)); volk.Lees(s.substr(10+n)); return a;
}

// ---- Kept: a mark, the row, the chests, and what is different from the island as it came.
namespace { constexpr char Kop[]="BLOKKEN1"; uint32_t Som(const std::string& s,size_t tot) { uint32_t h=2166136261u; for(size_t n=0;n<tot;n++) { h^=uint8_t(s[n]); h*=16777619u; } return h; } }
std::string Wereld::Bewaar() const { return Bewaar(g,rij,vak,open); }
std::string Wereld::Bewaar(const Grond& g,const std::array<uint8_t,Vakken>& rij,int vak,uint32_t open)
{
    std::string s(Kop,8); for(uint8_t r:rij) s+=char(r);
    s+=char(vak); for(int n=0;n<4;n++) s+=char(open>>8*n&255u);
    s+=Pak(Basis().Alles(),g.Alles(),Basis().Merk());
    const uint32_t h=Som(s,s.size()); for(int n=0;n<4;n++) s+=char(h>>8*n&255u);
    return s;
}
bool Wereld::Lees(const std::string& b)
{
    if(b.size()<26 || std::memcmp(b.data(),Kop,8)) return false;
    uint32_t h=0; for(size_t n=0;n<4;n++) h|=uint32_t(uint8_t(b[b.size()-4+n]))<<8*n;
    if(h!=Som(b,b.size()-4)) return false;
    std::vector<uint8_t> nu=Basis().Alles(); if(!blok::Lees(b.substr(22,b.size()-26),nu)) return false;
    for(size_t n=0;n<size_t(Vakken);n++) { const uint8_t r=uint8_t(b[8+n]); if(r>0 && r<Soorten) rij[n]=r; }
    vak=std::min(Vakken-1,int(uint8_t(b[17]))); open=0; for(size_t n=0;n<4;n++) open|=uint32_t(uint8_t(b[18+n]))<<8*n;
    g.Alles()=std::move(nu); stappen.clear(); log.clear(); eerder=0; ++heel; vers=true; return true;
}
}
