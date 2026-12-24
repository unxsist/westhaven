#include "IslandChart.h"
#include "IslandDinoLand.h"
#if __has_include("IslandShape.h")
#include "IslandShape.h"
#endif
#include "IslandVoetbal.h"
#include <algorithm>
#include <cmath>
#include <cstring>

#if __has_include("IslandShape.h")
// For a land that does not say yet what its sea bed is made of: found only when shape has no SeabedAt of its own.
namespace island::spare { template<class T> int SeabedAt(T,T) { return 0; } }
#endif
namespace island::chart
{
namespace
{
#if __has_include("IslandShape.h")
int BedOf(double x,double y) { using namespace island::spare; using namespace island::shape; const int b=int(SeabedAt(x,y)); return b?15+b:0; }
const std::vector<Tarn>& LakesOf() { static const std::vector<Tarn> all=[] { std::vector<Tarn> v; for(const Basin& b:shape::Tarns()) v.push_back({b.x,b.y,b.halfX,b.level}); return v; }(); return all; }
Lie KindOf(double x,double y) { const auto c=shape::CountryAt(x,y); return {int(c.first),int(c.second),c.share}; }
#endif
}
Nature nature=[] {
    Nature n; n.height=&Terrain; n.snow=&Snowfield;
#if __has_include("IslandShape.h")
    n.kind=&KindOf; n.stream=&shape::Stream; n.bed=&BedOf; n.lakes=&LakesOf;
#endif
    return n;
}();
namespace
{
using std::clamp;
using std::max;
using std::min;
constexpr double EdgeX=MiddleX-Wide*.5,EdgeY=MiddleY-High*.5;
constexpr float Snowy=1.f,Trodden=.62f; constexpr float Roofed=.80f;                 // what the fourth number says on the land

struct Rgb { float r=0.f,g=0.f,b=0.f; };
constexpr Rgb Hue(uint32_t v) { return {float((v>>16)&255),float((v>>8)&255),float(v&255)}; }
Rgb operator*(Rgb a,float k) { return {a.r*k,a.g*k,a.b*k}; }
Rgb Mix(Rgb a,Rgb b,float t) { return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t}; }
uint32_t Pack(Rgb a) { const auto q=[](float v) { return uint32_t(clamp(v,0.f,255.f)+.5f); }; return q(a.r)<<16|q(a.g)<<8|q(a.b); }
float Ease(double a,double b,double x) { const double t=clamp((x-a)/(b-a),0.,1.); return float(t*t*(3.-2.*t)); }
uint32_t Luck(int x,int y) { uint32_t v=uint32_t(x)*73856093u^uint32_t(y)*19349663u; v^=v>>13; v*=0x5bd1e995u; return v^(v>>15); }
// Smooth noise between about -1 and 1.
double Grain(double x,double y,double scale)
{
    x*=scale; y*=scale;
    const double fx=std::floor(x),fy=std::floor(y); const int i=int(fx),j=int(fy); x-=fx; y-=fy;
    const auto dot=[&](int a,int b) { const uint32_t h=Luck(i+a+7919,j+b+104729); const double t=(h&1023)*(6.283185307/1024.); return std::cos(t)*(x-a)+std::sin(t)*(y-b); };
    const double u=x*x*x*(x*(x*6.-15.)+10.),v=y*y*y*(y*(y*6.-15.)+10.);
    const double p=dot(0,0),q=dot(1,0),r=dot(0,1),s=dot(1,1);
    return 1.5*(p+(q-p)*u+((r+(s-r)*u)-(p+(q-p)*u))*v);
}
// A fine grain without a pattern that shows, for grass and sand.
const std::vector<int8_t>& Speckle()
{
    static const std::vector<int8_t> sheet=[] {
        std::vector<float> raw(256*256),soft(256*256);
        for(int j=0;j<256;j++) for(int i=0;i<256;i++) raw[size_t(j)*256+i]=float(int(Luck(i+13,j+57)&255)-128);
        for(int j=0;j<256;j++) for(int i=0;i<256;i++) {
            float sum=0.f;
            for(int b=-1;b<=1;b++) for(int a=-1;a<=1;a++) sum+=raw[size_t((j+b)&255)*256+((i+a)&255)]*(a||b?.5f:1.6f);
            soft[size_t(j)*256+i]=sum/2.4f;
        }
        std::vector<int8_t> out(256*256);
        for(size_t k=0;k<out.size();k++) out[k]=int8_t(clamp(soft[k],-127.f,127.f));
        return out;
    }();
    return sheet;
}

// ---- The land and the sea by themselves
Rgb Sea(double x,double y,double off,double deep)
{
    // Clear and light over the sand, then turquoise, then blue. Shallow places far from the shore show as light banks.
    const double wide=off*(1.+.18*Grain(x,y,.0021));
    Rgb c=Mix(Hue(0xb4f1e2),Hue(0x68d6d6),Ease(5.,44.,wide));
    c=Mix(c,Hue(0x33a8d6),Ease(38.,180.,wide));
    const double patch=Grain(x,y,.0006)*.6+Grain(x+900.,y-300.,.0014)*.4;
    c=Mix(c,Mix(Hue(0x1b67b0),Hue(0x267dc4),Ease(-.5,.5,patch)),Ease(165.,640.,wide));
    c=Mix(c,Hue(0x7bdcd8),.55f*Ease(5.5,1.6,deep)*Ease(30.,90.,wide));
    // Towards the edge of the paper it becomes as plain as the table it lies on.
    const double rim=min(Wide*.5-std::abs(x-MiddleX),High*.5-std::abs(y-MiddleY));
    return Mix(c,Hue(Offshore),Ease(520.,30.,rim));
}
Rgb Land(double x,double y,double z,double slope)
{
    const double noise=Grain(x,y,.0035)*.75+Grain(x,y,.0125)*.45;
    Rgb c=Mix(Hue(0x94cb5b),Hue(0x6fb44b),Ease(-.55,.55,noise));
    c=Mix(c,Hue(0xacd666),.55f*Ease(.25,.7,Grain(x-2100.,y+700.,.0062)));     // sunny meadows
    // Higher up the green gets deeper, then thin; and stone comes through by height and slope, just as the land itself has it.
    c=Mix(c,Hue(0x4c9546),.55f*Ease(28.,95.,z)*Ease(230.,120.,z));
    c=Mix(c,Hue(0x9dab74),.75f*Ease(110.,230.,z));
    const double upright=1./std::sqrt(1.+slope*slope),stone=(z-136.)*.004+(1.-upright)*2.13+noise*.08;
    c=Mix(c,Mix(Mix(Hue(0xb9ae9c),Hue(0xa1988b),Ease(-.4,.6,noise)),Hue(0x766c64),.85f*Ease(.85,2.1,slope)),Ease(.28,.74,stone));
    const double dry=Desert(x,y);
    if(dry>0.) c=Mix(c,Mix(Mix(Hue(0xf4ca86),Hue(0xe6ab63),Ease(-.4,.6,noise)),Hue(0xcf7f48),Ease(.45,1.1,slope)),float(dry));
    c=Mix(c,Hue(0xffe8ae),float(clamp(dino::Near(x,y)?dino::Shore(x,y,z):max((2.85-z)*1.62,Strand(x,y)),0.,1.)));
    return Mix(c,Hue(0xe0eaf7),float(clamp(Snowfield(x,y,z),0.,1.))*Ease(.42,.70,upright));       // on a wall it does not stay
}

}
#include "IslandChartLand.inl"
namespace
{
// ---- What things are, by the name of the model and its material
bool Has(const std::string& s,const char* part) { return s.find(part)!=std::string::npos; }
bool Starts(const std::string& s,const char* part) { return s.rfind(part,0)==0; }
struct Skin { const char* name; uint32_t tint; };
constexpr Skin Skins[]={
    {"M_StadStraat",0x7b8496},{"M_StadWeg",0x7b8496},{"M_StadStoep",0xe4dccb},{"M_StadGras",0x86cf55},{"M_StadPlein0",0xe9d9b8},{"M_StadPlein1",0xe2c9a4},{"M_StadPlein2",0xe7dcc6},{"M_StadPlein3",0xdcb793},
    {"M_StadPlein",0xe7dcc6},{"M_Paving",0xd9d5ca},{"M_Tarmac",0x99a0ab},{"M_Slab",0xcfcdc6},{"M_Cobble",0xc9b79c},{"M_Path",0xead9b0},{"M_Gravel",0xd6cbb2},{"M_Soil",0xa87646},{"M_Mud",0x9a6f45},{"M_Track",0x5f6675},
    {"M_Rubble",0xb3ab9c},{"M_TimberDark",0x8a6240},{"M_Timber",0xc08d58},{"M_RoofSlate",0x6f7f96},{"M_RoofClayDark",0xa94c35},{"M_RoofClay",0xd9694a},{"M_Block",0xe4d9c8},{"M_Plaster",0xf4ecdd},{"M_Pane",0x7fc4e8},
    {"M_Ice",0xcdeffc},{"M_Pond",0x59c6e8},{"M_Brook",0x59c6e8},{"M_Rivier",0x59c6e8},{"M_Pool",0x3fc0ee},{"M_Lava",0xff7a2a},{"M_Ashlar",0xcbbfa8},{"M_Hangar",0xc3ccd8},{"M_Cliff",0xa89c8a},{"M_Stripe",0xf26a4b},{"M_PlanksRed",0xd4553f},
    {"M_PlanksCream",0xf3e4c2},{"M_PlanksGreen",0x57a364},{"M_PlanksBlue",0x4f8fd0},{"M_BrickRed",0xc8654a},{"M_Wheat",0xf1cf62},{"M_Snow",0xf6fbff},{"M_Sand",0xf6dfa2},{"M_Hay",0xeac65a}};
// 0 when it is nothing for the map.
uint32_t Paint_(const std::string& skin)
{
    if(Starts(skin,"M_Coat:") || Starts(skin,"M_Paint:") || Starts(skin,"M_Shine:")) {
        const uint32_t v=uint32_t(std::strtoul(skin.c_str()+skin.find(':')+1,nullptr,16));
        // Paint looks lighter in the sun than in the pot.
        return Pack(Mix(Hue(v),Hue(0xffffff),.12f));
    }
    const size_t at=Starts(skin,"MI_")?3:Starts(skin,"M_")?2:0;
    for(const Skin& s:Skins) if(skin.compare(at,std::strlen(s.name)-2,s.name+2)==0) return s.tint;
    return 0;
}
constexpr uint32_t Tiles[]={0xd96a4c,0xc85a42,0xe28761,0x9a5a4b,0x76869e,0x5f7089,0xb7785a},Tops[]={0xe9e3d8,0xd8dde6,0xc9d3df,0xf0e6d2,0xdcd2c4,0xbfccd9,0xe6d5c0};

// ---- Leaves: round crowns with lumps, as small pictures with a height, made once.
constexpr int CrownSize=48;
struct Puff { float top[CrownSize*CrownSize]; float tone[CrownSize*CrownSize]; };
const std::vector<Puff>& Puffs()
{
    static const std::vector<Puff> list=[] {
        std::vector<Puff> out(8);
        for(int n=0;n<8;n++) for(int j=0;j<CrownSize;j++) for(int i=0;i<CrownSize;i++) {
            const float u=(i+.5f)/CrownSize*2.f-1.f,v=(j+.5f)/CrownSize*2.f-1.f;
            float best=0.f,tone=0.f;
            // A big ball in the middle and smaller ones round it.
            for(int k=-1;k<7;k++) {
                const uint32_t h=Luck(n*31+5,k*17+3);
                const float a=k*.8976f+float(h&255)/255.f*.7f,far=k<0?0.f:.42f+float((h>>8)&255)/255.f*.12f,r=k<0?.66f:.40f+float((h>>16)&255)/255.f*.10f;
                const float du=u-std::cos(a)*far,dv=v-std::sin(a)*far,d=du*du+dv*dv;
                if(d>=r*r) continue;
                const float up=std::sqrt(r*r-d)+(k<0?.30f:.05f);
                if(up>best) { best=up; tone=float((h>>24)&255)/255.f-.5f; }
            }
            out[size_t(n)].top[j*CrownSize+i]=best; out[size_t(n)].tone[j*CrownSize+i]=tone;
        }
        return out;
    }();
    return list;
}
// Towers would throw their shadow over half the town: above twelve metres height counts for less and less.
float Squat(float h) { return h<12.f?h:12.f+9.f*std::log(1.f+(h-12.f)/9.f); }
}

void Alone(int n,const std::function<void(int)>& job) { for(int i=0;i<n;i++) job(i); }

int Plan::StampOf(const std::string& mesh) const
{
    if(stampNames.empty()) return -1;
    if(known.size()!=stampNames.size()) {
        known.clear();
        for(size_t i=0;i<stampNames.size();i++) known.push_back({stampNames[i],int(i)});
        std::sort(known.begin(),known.end());
    }
    const auto it=std::lower_bound(known.begin(),known.end(),std::make_pair(mesh,-1));
    return it!=known.end() && it->first==mesh?it->second:-1;
}

// The file: "KST1", how many, and for each its name, its numbers, and rows of the same point written once with how often.
bool Plan::ReadStamps(const uint8_t* raw,size_t count)
{
    size_t at=0; bool good=true;
    const auto take=[&](void* to,size_t n) { if(at+n>count) { good=false; std::memset(to,0,n); return; } std::memcpy(to,raw+at,n); at+=n; };
    char head[4]; int many=0; take(head,4); take(&many,4);
    if(!good || std::memcmp(head,"KST1",4)!=0 || many<0 || many>20000) return false;
    stamps.clear(); stampNames.clear(); known.clear();
    for(int k=0;k<many && good;k++) {
        uint16_t n=0; take(&n,2); std::string name(n,' '); take(name.data(),n);
        Stamp t; float f[5]; int size[2]; take(f,20); take(size,8);
        t.cell=f[0]; t.x0=f[1]; t.y0=f[2]; t.low=f[3]; t.high=f[4]; t.w=size[0]; t.h=size[1];
        if(!good || t.w<1 || t.h<1 || t.w>4096 || t.h>4096 || !(t.cell>0.f)) { good=false; break; }
        const size_t all=size_t(t.w)*t.h; t.rgb.resize(all*3); t.top.resize(all);
        for(size_t i=0;i<all && good;) {
            uint8_t row[5]; take(row,5); const size_t run=size_t(row[0])+1;
            for(size_t q=0;q<run && i<all;q++,i++) { t.rgb[i*3]=row[1]; t.rgb[i*3+1]=row[2]; t.rgb[i*3+2]=row[3]; t.top[i]=row[4]; }
        }
        if(good) { stamps.push_back(std::move(t)); stampNames.push_back(std::move(name)); }
    }
    return good;
}
std::vector<uint8_t> Plan::WriteStamps() const
{
    std::vector<uint8_t> out;
    const auto put=[&](const void* from,size_t n) { const uint8_t* p=static_cast<const uint8_t*>(from); out.insert(out.end(),p,p+n); };
    const int many=int(stamps.size()); put("KST1",4); put(&many,4);
    for(size_t k=0;k<stamps.size();k++) {
        const Stamp& t=stamps[k]; const uint16_t n=uint16_t(stampNames[k].size()); put(&n,2); put(stampNames[k].data(),n);
        const float f[5]={t.cell,t.x0,t.y0,t.low,t.high}; const int size[2]={t.w,t.h}; put(f,20); put(size,8);
        const size_t all=size_t(t.w)*t.h;
        for(size_t i=0;i<all;) {
            size_t j=i+1; while(j<all && j-i<256 && t.top[j]==t.top[i] && std::memcmp(&t.rgb[j*3],&t.rgb[i*3],3)==0) j++;
            const uint8_t row[5]={uint8_t(j-i-1),t.rgb[i*3],t.rgb[i*3+1],t.rgb[i*3+2],t.top[i]}; put(row,5); i=j;
        }
    }
    return out;
}

// Every tree and bush of the islands as it looks from the air: the first line that fits its name.
namespace
{
struct Kin { const char* name; Form form; uint32_t tint; };
constexpr Kin Kins[]={
    {"tree_sneeuw",Form::Cone,0xdfeaf4},{"tree_spook",Form::Cone,0xe6eef7},{"tree_spruce",Form::Cone,0x2f7d55},{"tree_pine",Form::Cone,0x3f8a4f},{"tree_hemlock",Form::Cone,0x37785a},{"tree_lariks",Form::Cone,0xc9b04a},
    {"tree_grens",Form::Cone,0x4b7f58},{"tree_reus",Form::Cone,0x3f7f4c},{"tree_moeras",Form::Cone,0x8d9a63},{"tree_krom",Form::Crown,0x4d8257},{"tree_jeneverbes",Form::Crown,0x7f9a78},
    {"SM_Coconut",Form::Palm,0x57b65a},{"tree_kokos",Form::Palm,0x57b65a},{"tree_palm",Form::Palm,0x4aa552},{"tree_waaier",Form::Palm,0x66ad52},{"tree_varen",Form::Palm,0x4f9d49},{"tree_pandan",Form::Palm,0x73aa58},{"tree_hand",Form::Palm,0x4f9a4c},
    {"tree_apen",Form::Palm,0x3d7a4a},{"tree_joshua",Form::Palm,0x86a066},{"tree_kandelaar",Form::Palm,0x6f9e62},
    {"tree_sakura",Form::Crown,0xf9b3d0},{"tree_kers_roze",Form::Crown,0xf28fbb},{"tree_cherry",Form::Crown,0xf6a6c6},{"tree_magnolia",Form::Crown,0xf6d3e2},{"tree_apple",Form::Crown,0x9ccc55},{"tree_meidoorn",Form::Crown,0xdfe8cf},{"tree_blauweregen",Form::Crown,0xa98fe0},
    {"tree_maple",Form::Crown,0xe58a2e},{"tree_wijn",Form::Crown,0xdd5f34},{"tree_cottonwood_c",Form::Crown,0xe6b93c},{"tree_cottonwood",Form::Crown,0x9cc45a},{"tree_willow",Form::Crown,0x8fc45c},{"tree_knotwilg",Form::Crown,0x9cc46c},
    {"tree_birch",Form::Crown,0x8ecb52},{"tree_berk",Form::Crown,0x8ecb52},{"tree_plane",Form::Crown,0x5fb04a},{"tree_beech",Form::Crown,0x4c9d47},{"tree_beuk",Form::Crown,0x4c9d47},{"tree_lime",Form::Crown,0x6cba4c},{"tree_poplar",Form::Crown,0x5cae57},
    {"tree_acacia",Form::Crown,0x9aa84a},{"tree_koorts",Form::Crown,0xb3bf4e},{"tree_baobab",Form::Crown,0x7f9b4e},{"tree_worst",Form::Crown,0x6b9a48},{"tree_ohia",Form::Crown,0xb1694c},{"tree_mangrove",Form::Crown,0x5f8f4c},{"tree_kapok",Form::Crown,0x2f8b45},
    {"tree_wurg",Form::Crown,0x2f7f43},{"tree_mosdoorn",Form::Crown,0x7f9f3e},{"tree_woud",Form::Crown,0x2f7a48},{"tree_dor",Form::Crown,0x9a917c},{"tree_",Form::Crown,0x4fa446},
    {"bush_rhodo",Form::Bush,0xd873b8},{"bush_hydra",Form::Bush,0x8fa6e6},{"bush_heath",Form::Bush,0xb084b8},{"bush_brem",Form::Bush,0xe9c73e},{"bush_salie",Form::Bush,0x9fae92},{"bush_ocotillo",Form::Bush,0xc06a4a},{"bush_doorn",Form::Bush,0x97995c},
    {"bush_heliconia",Form::Bush,0xd86a4c},{"bush_banaan",Form::Palm,0x63b34e},{"bush_nipa",Form::Palm,0x5fa650},{"bush_",Form::Bush,0x63ae48},{"cactus",Form::Bush,0x5f9a52},
};
const Kin* KinOf(const std::string& name) { for(const Kin& k:Kins) if(name.find(k.name)!=std::string::npos) return &k; return nullptr; }
}
// Grass, flowers, leaves and pebbles, the trunk under a crown: a whole row of them need not even be brought here.
bool Plan::Seen(const char* mesh)
{
    const std::string m=mesh;
    if(!Has(m,"/Plants/") && !Has(m,"/nature/")) return true;
    const std::string name=m.substr(m.find_last_of('/')+1);
    return KinOf(name)?!Has(name,"_wood") || Has(name,"tree_bare"):!(Has(m,"/Plants/") || Has(name,"flowers") || Has(name,"grass") || Has(name,"tuft"));
}

// Has it windows that light up after dark? What people built and is as high as a room.
static bool Lived(const std::string& m,double high)
{
    return Has(m,"/building/") || Has(m,"SM_Stad") || Has(m,"/House/") || (high>3.2 && (Has(m,"/Gevel/") || Has(m,"/Dorp/") || Has(m,"/Werf/") || Has(m,"/Cabin/")));
}
// What is built along a line out of long pieces is drawn as that line (Sort::Snowrun and on), not as a row of roofs.
static bool Lined(const std::string& name)
{
    for(const char* piece:{"SM_DorpSlee","SM_DorpBok0","SM_DorpAs0","SM_DorpAsbok","SM_DorpAsplank","SM_DorpRails","SM_DorpRailbok","SM_DorpVuurspoor","SM_DorpKabelmast","SM_DorpKabelpoot","SM_DorpKabelvoet"}) if(name.rfind(piece,0)==0) return true;
    return false;
}
// The giants on the bridges and the great rocks have no roof: the colour they have themselves, round from above.
static uint32_t Giant(const std::string& name)
{
    struct Coat { const char* piece; uint32_t tint; };
    static constexpr Coat Coats[]={{"BruggenKrab",0xf0603a},{"BruggenSchildpad",0x5fae62},{"BruggenRivKikker",0x62b84a},{"BruggenRivKrok",0x4c9a4a},{"BruggenRivBever",0x9a6b42},{"BruggenRivOtter",0x8a6248},{"BruggenRivEend",0xf2c53d},
        {"BruggenWalvis",0x4f8fcb},{"BruggenSneeuwReus",0xeaf2fc},{"BruggenReus",0xb99a72},{"BruggenTrol",0x7f8f6c},{"BruggenDas",0x59606c},{"BruggenHavik",0x9c7049},{"BruggenSchelp",0xf6bccb},{"BruggenDraak",0x58b06a},{"BruggenStaart",0x4f8fcb},
        {"DorpRotsberg",0xc77a4c},{"DorpSchedel",0xf1e8d2},{"DorpAanloop",0xdbe7f6},{"DorpSchans",0xdbe7f6},{"WerfLanceerWalvis",0x4f8fcb},{"WerfLanceerBerg",0x9aa27e}};
    for(const Coat& c:Coats) if(Has(name,c.piece)) return c.tint;
    return 0;
}

void Plan::Add(const char* mesh,const char* skin,const double lo[3],const double hi[3],double x,double y,double z,double c,double s,double tilt,const double scale[3])
{
    const std::string m=mesh,k=skin;
    const bool basic=Has(m,"/BasicShapes/");
    // What moves, what is too small, and the sky.
    if(Has(m,"/EditorMeshes/") || Has(m,"Firmament") || Has(k,"Firmament") || Has(m,"/Hero/") || Has(m,"/Pet/") || Has(m,"/Ride/") || Has(m,"/Work/") || Has(m,"_Glass") || Has(m,"Wheel") || Has(m,"/Cast/")) return;
    const double w=(hi[0]-lo[0])*std::abs(scale[0]),d=(hi[1]-lo[1])*std::abs(scale[1]),h=(hi[2]-lo[2])*std::abs(scale[2]);
    if(max(w,d)>1400.) return;
    Piece p;
    // The middle of its box, turned with it.
    const double mx=(lo[0]+hi[0])*.5*scale[0],my=(lo[1]+hi[1])*.5*scale[1];
    p.x=float(x+mx*c-my*s); p.y=float(y+mx*s+my*c); p.c=float(c); p.s=float(s);
    p.halfX=float(w*.5); p.halfY=float(d*.5); p.low=float(z+lo[2]*scale[2]); p.top=float(z+hi[2]*scale[2]);
    p.scaleX=float(scale[0]); p.scaleY=float(scale[1]); p.scaleZ=float(scale[2]);
    if(p.low>1000.f) return;                            // the space station hangs over the islands, higher than any mountain
    if(tilt<.94 && !basic) return;                      // it lies on its side
    const std::string name=m.substr(m.find_last_of('/')+1);
    if(Lined(name)) return;
    const uint32_t dice=Luck(int(std::floor(p.x*.5)),int(std::floor(p.y*.5)));
    if(Stampable(mesh)) p.stamp=StampOf(m);
    if(const Kin* tree=KinOf(name)) {
        // The crown is what shows from above, not the trunk; some have nothing but blossom.
        if(!(Has(name,"_foliage") || name=="SM_Coconut" || Has(name,"cactus") || Has(name,"tree_bare") || (Has(name,"_blossom") && (Has(name,"magnolia") || Has(name,"sakura_d"))))) return;
        p.stamp=-1; p.form=tree->form; p.tint=tree->tint;
        const float side=min(p.halfX,p.halfY);
        p.halfX=p.halfY=side*(p.form==Form::Bush?1.f:.96f);
        if(p.halfX<.9f) return;
        pieces.push_back(p); return;
    }
    if(p.stamp>=0) { if(max(w,d)<1.6) return; p.form=Form::Stamp; p.lived=Lived(m,h) || Has(m,"/Ship/"); pieces.push_back(p); return; }
    if(basic) {
        const uint32_t tint=Paint_(k);
        if(!tint) return;
        p.tint=tint;
        if(Has(m,"Cylinder") || Has(m,"Sphere") || Has(m,"Cone")) p.form=Form::Drum;
        else p.form=h<.7?Form::Slab:Form::Box;
        if(tilt<.94) {
            // A beam or a sloping roof: its box as seen from above, near enough. Upright planks are nothing from here.
            return;
        }
        // Dashes, lines and planks are drawn by hand, or not at all.
        if(min(w,d)<(h<.7?2.2:1.2) || (h<.7 && w*d<9.)) return;
        pieces.push_back(p); return;
    }
    if(Has(m,"/Plants/") || Has(name,"rock_") || Has(name,"Boulder")) return;             // stones and flowers without a picture of their own
    if(Has(m,"/Rail/")) { if(!Has(name,"Hall") && !Has(name,"Platform")) return; p.tint=Has(name,"Hall")?0xd96a4c:0xd9d4c6; p.form=Has(name,"Hall")?Form::Gable:Form::Slab; pieces.push_back(p); return; }
    if(Has(m,"/Mods/") || Has(m,"/roadveh/")) {
        static constexpr uint32_t Coats[]={0xe8503a,0x2f7be0,0xf5c02e,0xf4f6f8,0x39424f,0x49b06a};
        if(w>13. || d>13. || max(w,d)<3.) return;
        p.tint=Coats[dice%6]; p.form=Form::Box; pieces.push_back(p); return;
    }
    if(max(w,d)<3. || min(w,d)<1.4 || h<1.8 || max(w,d)>95.) return;
    if(const uint32_t skin_=Giant(name)) { p.tint=skin_; p.form=Has(name,"Aanloop") || Has(name,"Schans")?Form::Box:Form::Drum; pieces.push_back(p); return; }
    const bool tall=h>17. || Has(name,"tower") || Has(name,"office") || Has(name,"flats") || Has(name,"mall") || Has(name,"hangar") || Has(name,"carpark") || Has(name,"school");
    p.lived=Lived(m,h);
    p.form=tall || h<3.4?Form::Box:Form::Gable;
    p.tint=tall?Tops[dice%7]:Tiles[dice%7];
    pieces.push_back(p);
}

bool Plan::Stampable(const char* mesh)
{
    const std::string m=mesh,name=m.substr(m.find_last_of('/')+1);
    for(const char* no:{"/BasicShapes/","/EditorMeshes/","Firmament","/Hero/","/Pet/","/Ride/","/Work/","_Glass","Wheel","/Cast/","_foliage","_wood","_blossom","tree_","bush_","cactus"}) if(Has(m,no)) return false;
    return name!="SM_Coconut" && !Has(m,"/Plants/");
}

bool Plan::Wanted(const char* skin)
{
    const std::string k=skin;
    // The land, the sea and what floats are drawn otherwise; and the roads come as lines.
    return !(Has(k,"M_Meadow") || Has(k,"Ocean") || Has(k,"Foam") || Has(k,"Puff") || Has(k,"Glow") || Has(k,"Guide") || Has(k,"Beacon") || Has(k,"Fall") || Has(k,"Spray") || Has(k,"bow") || Has(k,"Bow") || Has(k,"Puddle")) && Paint_(k);
}

void Plan::AddFacets(const char* skin,const float* xyz,int points,const int* index,int count)
{
    if(!Wanted(skin)) return;
    const uint32_t tint=Paint_(skin);
    for(int t=0;t+2<count;t+=3) {
        Facet f; f.tint=tint; bool good=true;
        for(int i=0;i<3;i++) { const int v=index[t+i]; good&=v>=0 && v<points; if(!good) break; f.x[i]=xyz[v*3]; f.y[i]=xyz[v*3+1]; f.z[i]=xyz[v*3+2]; }
        if(!good || f.z[0]>1000.f) continue;
        const float area=(f.x[1]-f.x[0])*(f.y[2]-f.y[0])-(f.x[2]-f.x[0])*(f.y[1]-f.y[0]);
        if(std::abs(area)>.02f) facets.push_back(f);     // not what stands upright
    }
}

void Plan::AddRoads(const std::vector<Course>& network,const std::vector<Corner>& meetings,const std::vector<Course>& ways,const std::function<bool(double,double)>& paved,const std::vector<std::vector<Waypoint>>& turns)
{
    courses=network; corners=meetings;
    // Of the ways only the stretches where no traffic road lies already: the two do not agree to the centimetre everywhere.
    struct Bit { double ax,ay,bx,by,half; };
    constexpr double Square=48.;
    const int nx=int(Wide/Square)+2,ny=int(High/Square)+2;
    std::vector<std::vector<Bit>> grid(size_t(nx)*ny);
    const auto at=[&](double x,double y) { return size_t(clamp(int((y-EdgeY)/Square),0,ny-1))*nx+clamp(int((x-EdgeX)/Square),0,nx-1); };
    for(const Course& c:network) for(size_t i=0;i+1<c.line.size();i++) {
        const Waypoint &a=c.line[i],&b=c.line[i+1]; const int n=max(1,int(std::hypot(b.x-a.x,b.y-a.y)/20.));
        for(int k=0;k<n;k++) {
            const Bit bit{a.x+(b.x-a.x)*k/n,a.y+(b.y-a.y)*k/n,a.x+(b.x-a.x)*(k+1)/n,a.y+(b.y-a.y)*(k+1)/n,c.half};
            size_t last=size_t(-1);
            for(int j=-1;j<=1;j++) for(int q=-1;q<=1;q++) { const size_t g=at((bit.ax+bit.bx)*.5+q*24.,(bit.ay+bit.by)*.5+j*24.); if(g!=last) grid[g].push_back(bit); last=g; }
        }
    }
    const auto covered=[&](double x,double y) {
        for(const Bit& b:grid[at(x,y)]) {
            const double dx=b.bx-b.ax,dy=b.by-b.ay,t=clamp(((x-b.ax)*dx+(y-b.ay)*dy)/max(1e-9,dx*dx+dy*dy),0.,1.);
            if(std::hypot(b.ax+dx*t-x,b.ay+dy*t-y)<max(2.5,b.half*.8)) return true;
        }
        return false;
    };
    // The corners that are rounded off, and the ring round the island of a roundabout.
    const auto depth=[&](double x,double y) {
        double in=-1e9;
        for(const Bit& b:grid[at(x,y)]) {
            const double dx=b.bx-b.ax,dy=b.by-b.ay,t=clamp(((x-b.ax)*dx+(y-b.ay)*dy)/max(1e-9,dx*dx+dy*dy),0.,1.);
            in=max(in,b.half-std::hypot(b.ax+dx*t-x,b.ay+dy*t-y));
        }
        return in;
    };
    constexpr double Lane_=2.9,RingHalf=4.35;
    for(const auto& line:turns) for(size_t i=0;i<line.size();) {
        if(depth(line[i].x,line[i].y)>Lane_-.4) { i++; continue; }
        size_t j=i; while(j<line.size() && depth(line[j].x,line[j].y)<=Lane_-.4) j++;
        Course part; part.half=Lane_; part.plain=true;
        part.line.assign(line.begin()+long(i?i-1:0),line.begin()+long(min(line.size(),j+1)));
        if(part.line.size()>1) courses.push_back(std::move(part));
        i=j;
    }
    for(const Corner& c:corners) if(c.island>0.) {
        Course ring; ring.half=RingHalf; ring.plain=true; ring.closed=true;
        const int n=max(24,int(c.island*3.)); const double r=c.island+RingHalf;
        for(int k=0;k<n;k++) { const double a=6.283185307179586*k/n,x=c.x+std::cos(a)*r,y=c.y+std::sin(a)*r; ring.line.push_back({x,y,Surface(x,y)}); }
        courses.push_back(std::move(ring));
    }
    for(const Course& c:ways) {
        std::vector<Waypoint> fine;
        const size_t n=c.line.size(),legsOf=c.closed?n:n-1;
        for(size_t i=0;i<legsOf;i++) {
            const Waypoint &a=c.line[i],&b=c.line[(i+1)%n]; const int k=max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/6.)));
            for(int q=0;q<k;q++) fine.push_back({a.x+(b.x-a.x)*q/k,a.y+(b.y-a.y)*q/k,a.z+(b.z-a.z)*q/k});
        }
        if(!c.closed && n) fine.push_back(c.line.back());
        std::vector<char> own(fine.size());
        bool all=true;
        for(size_t i=0;i<fine.size();i++) { own[i]=!covered(fine[i].x,fine[i].y) && (!paved || paved(fine[i].x,fine[i].y)); all&=own[i]!=0; }
        if(all) { courses.push_back(c); continue; }
        // A short stretch between two covered ones is only the roads drifting apart for a moment.
        for(size_t i=0;i<fine.size();) {
            if(!own[i]) { i++; continue; }
            size_t j=i; while(j<fine.size() && own[j]) j++;
            if((j-i)*6>=(paved?48:18)) {
                Course part=c; part.closed=false;
                part.line.assign(fine.begin()+long(i?i-1:0),fine.begin()+long(min(fine.size(),j+1)));
                courses.push_back(std::move(part));
            }
            i=j;
        }
    }
}

template<class F> void Plan::Reach(double x0,double y0,double x1,double y1,F&& each) const
{
    const int i0=clamp(int(std::floor((x0-EdgeX)/Side)),0,across-1),i1=clamp(int(std::floor((x1-EdgeX)/Side)),0,across-1),j0=clamp(int(std::floor((y0-EdgeY)/Side)),0,down-1),j1=clamp(int(std::floor((y1-EdgeY)/Side)),0,down-1);
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) each(cells[size_t(j)*across+i]);
}
void Plan::Sow(std::vector<int> Cell::* list,int id,double x0,double y0,double x1,double y1)
{
    const int i0=clamp(int(std::floor((x0-EdgeX)/Side)),0,across-1),i1=clamp(int(std::floor((x1-EdgeX)/Side)),0,across-1),j0=clamp(int(std::floor((y0-EdgeY)/Side)),0,down-1),j1=clamp(int(std::floor((y1-EdgeY)/Side)),0,down-1);
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) (cells[size_t(j)*across+i].*list).push_back(id);
}

void Plan::Settle(const Crew& crew)
{
    across=int(std::ceil(Wide/Side)); down=int(std::ceil(High/Side));
    cells.assign(size_t(across)*down,{}); legs.clear(); zebras.clear();
    // Low things first, so that what is higher covers them, always in the same order.
    std::stable_sort(pieces.begin(),pieces.end(),[](const Piece& a,const Piece& b) { return a.top<b.top; });
    for(size_t i=0;i<pieces.size();i++) {
        const Piece& p=pieces[i]; const double r=std::hypot(p.halfX,p.halfY);
        Sow(&Cell::pieces,int(i),p.x-r,p.y-r,p.x+r,p.y+r);
    }
    for(size_t n=0;n<courses.size();n++) {
        const Course& c=courses[n]; double from=0.;
        const size_t count=c.line.size(),many=c.closed?count:count-1;
        for(size_t i=0;i<many && count>1;i++) {
            const Waypoint &a=c.line[i],&b=c.line[(i+1)%count];
            const double length=std::hypot(b.x-a.x,b.y-a.y);
            if(length<.01) continue;
            const Leg leg{float(a.x),float(a.y),float(a.z),float(b.x),float(b.y),float(b.z),float(c.half),float(c.outer),float(from),float(length),int(n),uint8_t(c.rank),c.sort,c.plain};
            const double r=c.half+8.; const int id=int(legs.size());
            legs.push_back(leg);
            Sow(&Cell::legs,id,min(a.x,b.x)-r,min(a.y,b.y)-r,max(a.x,b.x)+r,max(a.y,b.y)+r);
            from+=length;
        }
    }
    for(size_t i=0;i<facets.size();i++) { const Facet& f=facets[i]; Sow(&Cell::facets,int(i),min({f.x[0],f.x[1],f.x[2]}),min({f.y[0],f.y[1],f.y[2]}),max({f.x[0],f.x[1],f.x[2]}),max({f.y[0],f.y[1],f.y[2]})); }
    for(size_t i=0;i<pools.size();i++) { const Basin& b=pools[i]; Sow(&Cell::pools,int(i),b.x-b.halfX,b.y-b.halfY,b.x+b.halfX,b.y+b.halfY); }
    for(size_t i=0;i<lamps.size();i++) { const Glow& g=lamps[i]; Sow(&Cell::lamps,int(i),g.x-g.reach,g.y-g.reach,g.x+g.reach,g.y+g.reach); }
    // Zebra crossings where streets with houses meet, a car's length before the corner, over every arm.
    for(const Corner& corner:corners) {
        if(!corner.lamps) continue;
        struct Arm { double x,y,half,angle; };
        std::vector<Arm> arms;
        std::vector<int> near;
        Reach(corner.x-2.,corner.y-2.,corner.x+2.,corner.y+2.,[&](const Cell& c) { near.insert(near.end(),c.legs.begin(),c.legs.end()); });
        std::sort(near.begin(),near.end()); near.erase(std::unique(near.begin(),near.end()),near.end());
        for(int id:near) {
            const Leg& l=legs[size_t(id)];
            if(l.sort!=Sort::Road || l.plain) continue;
            const double dx=(l.bx-l.ax)/l.length,dy=(l.by-l.ay)/l.length,t=(corner.x-l.ax)*dx+(corner.y-l.ay)*dy,off=std::abs((corner.x-l.ax)*dy-(corner.y-l.ay)*dx);
            if(off>4. || t<-3. || t>l.length+3.) continue;
            if(t<l.length-12.) arms.push_back({dx,dy,l.half,std::atan2(dy,dx)});
            if(t>12.) arms.push_back({-dx,-dy,l.half,std::atan2(-dy,-dx)});
        }
        for(size_t a=0;a<arms.size();a++) {
            double other=0.; bool twice=false;
            for(size_t b=0;b<arms.size();b++) if(b!=a) {
                const double turn=std::abs(Wrap(arms[a].angle-arms[b].angle));
                twice|=b<a && turn<.2;
                if(turn>.5 && turn<2.7) other=max(other,arms[b].half/max(.4,std::sin(turn)));
            }
            if(twice || other<=0.) continue;
            const double far=(corner.island>0.?corner.island+8.7:other)+3.4; const Zebra z{float(corner.x+arms[a].x*far),float(corner.y+arms[a].y*far),float(arms[a].x),float(arms[a].y),float(arms[a].half-.6)};
            zebras.push_back(z); Sow(&Cell::zebras,int(zebras.size())-1,z.x-z.half-3.,z.y-z.half-3.,z.x+z.half+3.,z.y+z.half+3.);
        }
    }
    // How far the nearest shore is from every bit of sea, and below zero how far the sea is from every bit of land. In two sweeps with the way to the nearest point of land carried along.
    soundW=int(Wide/Sounding)+2; soundH=int(High/Sounding)+2;
    std::vector<uint8_t> dry(size_t(soundW)*soundH);
    {
        // First with wide steps. Where the sea is deep all round, or the land high, there is no shore in between: the bed falls away gently from every coast.
        constexpr int Wide4=4; const int cw=(soundW+Wide4-1)/Wide4+1,ch=(soundH+Wide4-1)/Wide4+1; std::vector<float> coarse(size_t(cw)*ch);
        crew(ch,[&](int j) { for(int i=0;i<cw;i++) coarse[size_t(j)*cw+i]=float(nature.height(EdgeX+i*Wide4*Sounding,EdgeY+j*Wide4*Sounding)); });
        crew(ch-1,[&](int j) { for(int i=0;i+1<cw;i++) {
            const float *q=&coarse[size_t(j)*cw+i],low=min({q[0],q[1],q[cw],q[cw+1]}),high=max({q[0],q[1],q[cw],q[cw+1]}); const bool plain=high<-11.f || low>30.f;
            for(int b=j*Wide4;b<min(soundH,(j+1)*Wide4);b++) for(int a=i*Wide4;a<min(soundW,(i+1)*Wide4);a++) dry[size_t(b)*soundW+a]=plain?low>0.f:nature.height(EdgeX+a*Sounding,EdgeY+b*Sounding)>0.;
        } });
    }
    std::vector<std::pair<int16_t,int16_t>> way(dry.size()); offing.assign(dry.size(),0.f);
  for(const uint8_t from:{uint8_t(1),uint8_t(0)}) {
    for(size_t k=0;k<way.size();k++) way[k]=dry[k]==from?std::pair<int16_t,int16_t>{int16_t(0),int16_t(0)}:std::pair<int16_t,int16_t>{int16_t(9000),int16_t(9000)};
    const auto size=[](std::pair<int16_t,int16_t> v) { return int(v.first)*v.first+int(v.second)*v.second; };
    const auto look=[&](int i,int j,int di,int dj) {
        const int a=i+di,b=j+dj;
        if(a<0 || b<0 || a>=soundW || b>=soundH) return;
        auto v=way[size_t(b)*soundW+a]; if(v.first>=9000) return;
        v.first=int16_t(v.first+di); v.second=int16_t(v.second+dj);
        auto& mine=way[size_t(j)*soundW+i]; if(size(v)<size(mine) || mine.first>=9000) mine=v;
    };
    for(int j=0;j<soundH;j++) { for(int i=0;i<soundW;i++) { look(i,j,-1,0); look(i,j,0,-1); look(i,j,-1,-1); look(i,j,1,-1); } for(int i=soundW-1;i>=0;i--) look(i,j,1,0); }
    for(int j=soundH-1;j>=0;j--) { for(int i=soundW-1;i>=0;i--) { look(i,j,1,0); look(i,j,0,1); look(i,j,1,1); look(i,j,-1,1); } for(int i=0;i<soundW;i++) look(i,j,-1,0); }
    for(size_t k=0;k<way.size();k++) if(dry[k]!=from) offing[k]=(from?1.f:-1.f)*(way[k].first>=9000?2000.f:float(max(0.,std::sqrt(double(size(way[k])))-.5)*Sounding));
  }
}

double Plan::Offing(double x,double y) const
{
    if(offing.empty()) return 0.;
    const double u=clamp((x-EdgeX)/Sounding,0.,soundW-1.001),v=clamp((y-EdgeY)/Sounding,0.,soundH-1.001);
    const int i=int(u),j=int(v); const float a=float(u-i),b=float(v-j),*p=&offing[size_t(j)*soundW+i];
    return (p[0]*(1.f-a)+p[1]*a)*(1.f-b)+(p[soundW]*(1.f-a)+p[soundW+1]*a)*b;
}

bool Plan::OnRoad(double x,double y,double slack) const
{
    bool on=false;
    Reach(x,y,x,y,[&](const Cell& c) {
        for(int id:c.legs) {
            const Leg& l=legs[size_t(id)];
            const double dx=l.bx-l.ax,dy=l.by-l.ay,t=clamp(((x-l.ax)*dx+(y-l.ay)*dy)/(dx*dx+dy*dy),0.,1.);
            on|=std::hypot(l.ax+dx*t-x,l.ay+dy*t-y)<l.half+slack;
        }
    });
    if(on) for(const Corner& c:corners) if(c.island>0. && std::hypot(c.x-x,c.y-y)<c.island-slack) return false;
    return on;
}

// ---- The painting
namespace
{
// A sheet to work on: larger than what is asked for, because a tree outside it throws its shadow in, and twice as fine.
struct Bench
{
    int w=0,h=0; double x0=0.,y0=0.,cell=1.;
    std::vector<float> up;             // how far something stands above the ground
    std::vector<uint32_t> ink;
    std::vector<uint8_t> tag,say,lit;  // what lies there; the fourth number; and what shines in the dark
    double X(int i) const { return x0+(i+.5)*cell; }
    double Y(int j) const { return y0+(j+.5)*cell; }
};
enum : uint8_t { Water=0, Ground_=1, Flat=2, Made=3, Leaves=4, Lane=5, Lawn=6 };      // Lawn: grass that was laid; no road shows through it
// Smooth between the points of a coarse grid (a cubic B-spline): no corner of the grid shows in a coast.
struct Weave
{
    std::vector<int> at; std::vector<float> k;
    Weave(int n,double first,double step)
    {
        at.resize(size_t(n)); k.resize(size_t(n)*4);
        for(int i=0;i<n;i++) {
            const double u=first+i*step; const int b=int(std::floor(u)); const float t=float(u-b),s=1.f-t;
            at[size_t(i)]=b-1; float* q=&k[size_t(i)*4];
            q[0]=s*s*s/6.f; q[1]=(3.f*t*t*t-6.f*t*t+4.f)/6.f; q[2]=(3.f*s*s*s-6.f*s*s+4.f)/6.f; q[3]=t*t*t/6.f;
        }
    }
};
}

void Plan::Paint(double tx,double ty,double cell,int w,int h,uint8_t* out,int pitch,uint8_t* shine,int shinePitch) const
{
    if(!pitch) pitch=w*4;
    if(!shinePitch) shinePitch=w;
    constexpr int Fine=2;
    Bench B;
    B.cell=cell/Fine;
    // Shadows run to the lower right, the longest (of a tower of 150 metres, see Squat) not quite twenty metres in x and in y.
    const int apron=int(std::ceil(20./B.cell/Fine))*Fine;
    B.w=w*Fine+apron+2; B.h=h*Fine+apron+2; B.x0=tx-apron*B.cell; B.y0=ty-apron*B.cell;
    const size_t all=size_t(B.w)*B.h;
    B.up.assign(all,0.f); B.ink.resize(all); B.tag.resize(all); B.say.resize(all); B.lit.assign(all,0);
    const double X1=B.x0+B.w*B.cell,Y1=B.y0+B.h*B.cell;

    // ---- The land. Its height on a coarse grid, smooth in between.
    const double grid=max(2.25,B.cell*2.);
    const double gx0=std::floor(B.x0/grid)-2.,gy0=std::floor(B.y0/grid)-2.;
    const int gw=int(std::ceil(X1/grid)-gx0)+4,gh=int(std::ceil(Y1/grid)-gy0)+4;
    std::vector<float> lay(size_t(gw)*gh);
    for(int j=0;j<gh;j++) for(int i=0;i<gw;i++) lay[size_t(j)*gw+i]=float(nature.height((gx0+i)*grid,(gy0+j)*grid));
    // The rivers run above the sea: how far their water is from each point of that grid.
    std::vector<float> runs;
    if(nature.stream) for(int j=0;j<gh;j++) for(int i=0;i<gw;i++) if(lay[size_t(j)*gw+i]>-1.f) { const double r=nature.stream((gx0+i)*grid,(gy0+j)*grid); if(r<4. && runs.empty()) runs.assign(lay.size(),4.f); if(!runs.empty()) runs[size_t(j)*gw+i]=float(min(r,4.)); }
    // Where the land ends in a wall, the quay of a harbour or a canal, it is asked four times as fine: a slanting one would get steps.
    constexpr int Part=4,Knots=Part+1;
    std::vector<int> quay(size_t(gw)*gh,-1); std::vector<float> stones;
    if(cell<2.) for(int j=0;j+1<gh;j++) for(int i=0;i+1<gw;i++) {
        const float *p=&lay[size_t(j)*gw+i],lo=min({p[0],p[1],p[gw],p[gw+1]}),hi=max({p[0],p[1],p[gw],p[gw+1]});
        if(lo>=0.f || hi<=0.f || hi>14.f || hi-lo<2.2f) continue;
        quay[size_t(j)*gw+i]=int(stones.size());
        for(int b=0;b<Knots;b++) for(int a=0;a<Knots;a++) stones.push_back(a%Part || b%Part?float(nature.height((gx0+i+double(a)/Part)*grid,(gy0+j+double(b)/Part)*grid)):p[(b/Part)*gw+a/Part]);
    }
    std::vector<uint8_t> calm(stones.empty()?0:quay.size());        // beside such a wall: no shadow of a hill there
    if(!stones.empty()) for(int j=0;j<gh;j++) for(int i=0;i<gw;i++) if(quay[size_t(j)*gw+i]>=0) for(int b=max(0,j-1);b<=min(gh-1,j+1);b++) for(int a=max(0,i-1);a<=min(gw-1,i+1);a++) calm[size_t(b)*gw+a]=1;
    // Which places stand out above the land round them, and which lie low: a ridge catches the light, a valley does not.
    const double wide=max(24.,B.cell*8.),wx0=std::floor(B.x0/wide)-4.,wy0=std::floor(B.y0/wide)-4.;
    const int ww=int(std::ceil(X1/wide)-wx0)+5,wh=int(std::ceil(Y1/wide)-wy0)+5;
    std::vector<float> mass(size_t(ww)*wh),even(mass.size());
    for(int j=0;j<wh;j++) for(int i=0;i<ww;i++) mass[size_t(j)*ww+i]=float(max(0.,nature.height((wx0+i)*wide,(wy0+j)*wide)));
    for(int pass=0;pass<2;pass++) {
        const auto blur=[&](std::vector<float>& to,const std::vector<float>& of,int di,int dj) { for(int j=0;j<wh;j++) for(int i=0;i<ww;i++) { const auto one=[&](int k) { return of[size_t(clamp(j+dj*k,0,wh-1))*ww+clamp(i+di*k,0,ww-1)]; }; to[size_t(j)*ww+i]=(one(-2)+one(2))*.12f+(one(-1)+one(1))*.24f+one(0)*.28f; } };
        blur(even,mass,1,0); blur(mass,even,0,1);
    }
    const auto around=[&](double x,double y) {
        const double u=clamp(x/wide-wx0,0.,ww-1.001),v=clamp(y/wide-wy0,0.,wh-1.001); const int i=int(u),j=int(v); const float a=float(u-i),b=float(v-j),*q=&mass[size_t(j)*ww+i];
        return double((q[0]*(1.f-a)+q[1]*a)*(1.f-b)+(q[ww]*(1.f-a)+q[ww+1]*a)*b);
    };
    // Colours change slowly: on a grid of their own.
    const double hue=max(9.,B.cell*4.);
    const double hx0=std::floor(B.x0/hue)-1.,hy0=std::floor(B.y0/hue)-1.;
    const int hw=int(std::ceil(X1/hue)-hx0)+3,hh=int(std::ceil(Y1/hue)-hy0)+3;
    std::vector<Rgb> land(size_t(hw)*hh),sea(size_t(hw)*hh);
    std::vector<float> away(size_t(hw)*hh),broad(size_t(hw)*hh),ice;
    const auto height=[&](double x,double y) {
        const double u=clamp(x/grid-gx0,0.,gw-1.001),v=clamp(y/grid-gy0,0.,gh-1.001); const int i=int(u),j=int(v); const float a=float(u-i),b=float(v-j),*p=&lay[size_t(j)*gw+i];
        return double((p[0]*(1.f-a)+p[1]*a)*(1.f-b)+(p[gw]*(1.f-a)+p[gw+1]*a)*b);
    };
    std::vector<float> depth0(size_t(hw)*hh);
    for(int j=0;j<hh;j++) for(int i=0;i<hw;i++) depth0[size_t(j)*hw+i]=float(height((hx0+i)*hue,(hy0+j)*hue));
    for(int j=0;j<hh;j++) for(int i=0;i<hw;i++) {
        const double x=(hx0+i)*hue,y=(hy0+j)*hue; const size_t k=size_t(j)*hw+i; const double z=depth0[k];
        // Beside the coast both colours are asked for, for the coast runs in between; elsewhere only one of them.
        bool wet=false,dry=false;
        for(int b=max(0,j-2);b<=min(hh-1,j+2);b++) for(int a=max(0,i-2);a<=min(hw-1,i+2);a++) (depth0[size_t(b)*hw+a]>0.f?dry:wet)=true;
        if(dry || z>-1.5) {
            const double sx=(height(x+4.,y)-height(x-4.,y))/8.,sy=(height(x,y+4.)-height(x,y-4.))/8.,slope=std::hypot(sx,sy);
            land[k]=nature.kind?Country(x,y,max(z,.4),slope,-Offing(x,y)):Land(x,y,max(z,.4),slope); if(z>8.) { const double stands=(z-around(x,y))*Ease(8.,30.,z); land[k]=land[k]*float(1.+clamp(stands/(stands<0.?95.:150.),-.24,.10)); }
        }
        if(wet || z<1.5) {
            away[k]=float(Offing(x,y)); sea[k]=nature.kind?Waters(x,y,away[k],-z):Sea(x,y,away[k],-z);
            if(nature.bed && z<=.5 && nature.bed(x,y)==Ice) { if(ice.empty()) ice.resize(land.size()); ice[k]=1.f; }
        }
    }
    // Whether it is open water there or a creek: surf belongs to the sea.
    for(int j=0;j<hh;j++) for(int i=0;i<hw;i++) { float most=0.f; for(int b=max(0,j-2);b<=min(hh-1,j+2);b++) for(int a=max(0,i-2);a<=min(hw-1,i+2);a++) most=max(most,away[size_t(b)*hw+a]); broad[size_t(j)*hw+i]=Ease(9.,24.,most); }
    {
        const Weave U(B.w,(B.x0+.5*B.cell)/grid-gx0,B.cell/grid),V(B.h,(B.y0+.5*B.cell)/grid-gy0,B.cell/grid);
        const Weave Uh(B.w,(B.x0+.5*B.cell)/hue-hx0,B.cell/hue),Vh(B.h,(B.y0+.5*B.cell)/hue-hy0,B.cell/hue);
        const size_t many=size_t(gw),few=size_t(hw);
        std::vector<float> row(many),steep(many),off(few); std::vector<Rgb> green(few),blue(few);
        const auto& dust=Speckle();
        const float each=float(1./grid),thin=float(clamp(1.35-cell*.35,.0,1.)),lines=float(Ease(1.1,2.2,cell)); constexpr float Rung=20.f;
        for(int j=0;j<B.h;j++) {
            const int b=V.at[size_t(j)]; const float* q=&V.k[size_t(j)*4];
            const float t=float((B.y0+(j+.5)*B.cell)/grid-gy0)-(b+1),s=1.f-t;
            const float d[4]={-s*s*.5f,(3.f*t*t-4.f*t)*.5f,(-3.f*s*s+4.f*s)*.5f,t*t*.5f};
            for(int i=0;i<gw;i++) { const float *p=&lay[size_t(b)*gw+i]; const float p0=p[0],p1=p[gw],p2=p[2*gw],p3=p[3*gw]; row[size_t(i)]=p0*q[0]+p1*q[1]+p2*q[2]+p3*q[3]; steep[size_t(i)]=p0*d[0]+p1*d[1]+p2*d[2]+p3*d[3]; }
            const int bh=clamp(Vh.at[size_t(j)],0,hh-4); const float* qh=&Vh.k[size_t(j)*4];
            for(int i=0;i<hw;i++) {
                Rgb g,c; float o=0.f;
                for(int n=0;n<4;n++) { const size_t k=size_t(bh+n)*hw+i; const float f=qh[n]; g.r+=land[k].r*f; g.g+=land[k].g*f; g.b+=land[k].b*f; c.r+=sea[k].r*f; c.g+=sea[k].g*f; c.b+=sea[k].b*f; o+=away[k]*f; }
                green[size_t(i)]=g; blue[size_t(i)]=c; off[size_t(i)]=o;
            }
            const double wy=B.Y(j); const int gj=int(std::floor(wy/.6))&255;
            for(int i=0;i<B.w;i++) {
                const size_t k=size_t(j)*B.w+i; const int a=U.at[size_t(i)]; const float* p=&U.k[size_t(i)*4];
                float z=row[size_t(a)]*p[0]+row[size_t(a)+1]*p[1]+row[size_t(a)+2]*p[2]+row[size_t(a)+3]*p[3];
                const float ut=float((B.x0+(i+.5)*B.cell)/grid-gx0)-(a+1),us=1.f-ut;
                const float zx=(-us*us*.5f*row[size_t(a)]+(3.f*ut*ut-4.f*ut)*.5f*row[size_t(a)+1]+(-3.f*us*us+4.f*us)*.5f*row[size_t(a)+2]+ut*ut*.5f*row[size_t(a)+3])*each;
                const float zy=(steep[size_t(a)]*p[0]+steep[size_t(a)+1]*p[1]+steep[size_t(a)+2]*p[2]+steep[size_t(a)+3]*p[3])*each;
                const int ah=clamp(Uh.at[size_t(i)],0,hw-4); const float* ph=&Uh.k[size_t(i)*4];
                const auto weave=[&](const std::vector<Rgb>& r) { const Rgb *c=&r[size_t(ah)]; return Rgb{c[0].r*ph[0]+c[1].r*ph[1]+c[2].r*ph[2]+c[3].r*ph[3],c[0].g*ph[0]+c[1].g*ph[1]+c[2].g*ph[2]+c[3].g*ph[3],c[0].b*ph[0]+c[1].b*ph[1]+c[2].b*ph[2]+c[3].b*ph[3]}; };
                const float lean=std::sqrt(zx*zx+zy*zy);
                float near=std::abs(z)/max(lean,.035f);      // metres to the waterline, close by it
                const size_t lies=size_t(clamp(b+1,0,gh-1))*gw+clamp(a+1,0,gw-1); const bool still=!calm.empty() && calm[lies];
                if(const int wall=quay[lies];wall>=0) {
                    const float u=clamp(ut,0.f,.9999f)*Part,v=clamp(t,0.f,.9999f)*Part; const int ui=int(u),vi=int(v); const float fu=u-ui,fv=v-vi,*rock=&stones[size_t(wall)+size_t(vi)*Knots+ui];
                    z=(rock[0]*(1.f-fu)+rock[1]*fu)*(1.f-fv)+(rock[Knots]*(1.f-fu)+rock[Knots+1]*fu)*fv; near=max(near,float(max(1.3,cell*1.1))+.1f);      // no surf against a wall
                }
                Rgb c;
                if(z<=0.f) {
                    const float *o=&off[size_t(ah)]; float far=o[0]*ph[0]+o[1]*ph[1]+o[2]*ph[2]+o[3]*ph[3];
                    const float open=far; { const float f=clamp((max(near,far*.6f)-6.f)/16.f,0.f,1.f); far=near*(1.f-f)+far*f; }
                    c=weave(blue);
                    // A light rim along the beach, then thin waves that run along the coast, each fainter than the one before.
                    const float rim=float(max(1.3,cell*1.1));
                    c=Mix(c,Hue(0xc6fbf0),.75f*Ease(15.,2.,near)*Ease(24.,10.,open));
                    if(!ice.empty()) {
                        const float *f=&ice[size_t(bh)*hw+ah]; float full=0.f; for(int m=0;m<4;m++) for(int n=0;n<4;n++) full+=f[size_t(m)*hw+n]*qh[m]*ph[n];
                        // Towards the edge of the paper the ice breaks up, like everything else there: no straight side.
                        full*=Ease(90.,760.,min(Wide*.5-std::abs(B.X(i)-MiddleX),High*.5-std::abs(wy-MiddleY))+190.*Grain(B.X(i),wy,.0021));
                        if(full>.02f) { float tone=1.f; const float plate=Floe(B.X(i),wy,.15f+.72f*full,tone); c=Mix(c,Hue(0xf2f8fd)*tone,plate*min(1.f,full*3.f)); }
                    }
                    if(near<rim && open<11.f) c=Mix(c,Hue(0xffffff),.30f+.70f*broad[size_t(clamp(bh+1,0,hh-1))*hw+clamp(ah+1,0,hw-1)]);
                    B.tag[k]=Water; B.say[k]=uint8_t(clamp(127.f*(1.f-min(far,64.f)/64.f),0.f,127.f));
                } else {
                    c=weave(green);
                    const int gi=int(std::floor(B.X(i)/.6))&255;
                    // Light from the top left, as every mapmaker does it: slopes, and a breath of grain in the grass.
                    const float sun=still?0.f:zx*.80f+zy*.92f,lam=still?0.f:(1.f+zx*1.25f+zy*1.44f)/std::sqrt(1.f+zx*zx+zy*zy)-1.f,light=clamp(1.f+(sun<0.f?sun*.60f/(1.f+.75f*std::abs(sun)):lam*.40f),.54f,1.24f)+dust[size_t(gj)*256+gi]*(.00042f*thin);
                    if(light<1.f) { const float dim=1.f-light; c={c.r*(1.f-dim*1.12f),c.g*(1.f-dim*.98f),c.b*(1.f-dim*.62f)}; }
                    else { const auto up=[&](float v) { return v+min(v,(255.f-v)*2.f)*(light-1.f); }; c={up(c.r),up(c.g),up(c.b)}; }      // snow keeps its shape in the sun
                    // Lines of equal height, as on a map for walkers: thin, a stronger one at every fifth, and only seen from some way off.
                    if(lines>0.f && lean>.05f && z>18.f) {
                        const float at=z/Rung,to=std::abs(at-std::round(at))*Rung/lean/float(B.cell); const bool fifth=int(std::lround(at))%5==0;
                        const float ink=lines*clamp((fifth?1.5f:1.f)-to,0.f,1.f)*(fifth?.26f:.15f)*clamp((lean-.05f)*12.f,0.f,1.f)*clamp(1.4f-lean*float(B.cell)*4.f/Rung,0.f,1.f);
                        if(ink>0.f) c=Mix(c,Hue(0x3a3320),ink);
                    }
                    // The beach darkens where the water wets it.
                    if(near<4.f && z<1.6f && !still) c=Mix(Hue(0xe9c986),c,Ease(.6,4.,near));
                    B.tag[k]=Ground_; B.say[k]=uint8_t(Snowy*255.f);
                    if(!runs.empty()) {
                        const float *r=&runs[size_t(b)*gw+a]; float in=0.f;
                        for(int m=0;m<4;m++) for(int n=0;n<4;n++) in+=r[size_t(m)*gw+n]*q[m]*p[n];
                        const float wet=Ease(1.25,.85,in); if(wet>0.f) { c=Mix(Mix(c,Hue(0xd9d3a8),.5f*Ease(1.7,1.1,in)),Hue(0x4fb4dc),wet); if(wet>.6f) { B.tag[k]=Water; B.say[k]=40; } }
                    }
                }
                B.ink[k]=Pack(c);
            }
        }
    }
    // The edge of a quay: a band of light stone.
    if(!stones.empty()) {
        const double band=max(.9,cell*.9); const int r=max(1,int(std::lround(band/B.cell))),half=max(1,int(std::lround(band*.7/B.cell)));
        for(int j=0;j+1<gh;j++) for(int i=0;i+1<gw;i++) if(quay[size_t(j)*gw+i]>=0) {
            const int u0=max(r,int(((gx0+i)*grid-band-B.x0)/B.cell)),u1=min(B.w-1-r,int(((gx0+i+1)*grid+band-B.x0)/B.cell)),v0=max(r,int(((gy0+j)*grid-band-B.y0)/B.cell)),v1=min(B.h-1-r,int(((gy0+j+1)*grid+band-B.y0)/B.cell));
            for(int v=v0;v<=v1;v++) for(int u=u0;u<=u1;u++) {
                const size_t k=size_t(v)*B.w+u; const uint8_t* g=&B.tag[k]; const ptrdiff_t row=B.w;
                if(*g!=Ground_) continue;
                if(g[r]==Water || g[-r]==Water || g[r*row]==Water || g[-r*row]==Water || g[half*(row+1)]==Water || g[half*(row-1)]==Water || g[-half*(row+1)]==Water || g[-half*(row-1)]==Water) B.ink[k]=0xefe6d2;
            }
        }
    }
    const auto ground=[&](double x,double y) { return max(0.,height(x,y)); };
    // The deck of a bridge, a kerb or a barrier does not hide the road that lies on it.
    const auto put=[&](size_t k,float up,uint32_t ink,uint8_t tag,uint8_t say,uint8_t lit=0) { if(up>=B.up[k] && !(B.tag[k]==Lane && up<B.up[k]+2.4f)) { B.up[k]=up; B.ink[k]=ink; B.tag[k]=tag; B.say[k]=say; B.lit[k]=lit; } };
    // What is on this sheet, each once and in its own order.
    std::vector<int> things;
    const auto gather=[&](std::vector<int> Cell::* list) {
        things.clear();
        Reach(B.x0,B.y0,X1,Y1,[&](const Cell& c) { const auto& l=c.*list; things.insert(things.end(),l.begin(),l.end()); });
        std::sort(things.begin(),things.end()); things.erase(std::unique(things.begin(),things.end()),things.end());
    };
    const auto span=[&](double x0,double y0,double x1,double y1,int& i0,int& i1,int& j0,int& j1) {
        i0=max(0,int(std::floor((x0-B.x0)/B.cell))); i1=min(B.w-1,int(std::floor((x1-B.x0)/B.cell))); j0=max(0,int(std::floor((y0-B.y0)/B.cell))); j1=min(B.h-1,int(std::floor((y1-B.y0)/B.cell)));
        return i0<=i1 && j0<=j1;
    };
    int i0,i1,j0,j1;

    // ---- Squares, paths and fields.
    gather(&Cell::facets);
    for(int id:things) {
        const Facet& f=facets[size_t(id)];
        if(!span(min({f.x[0],f.x[1],f.x[2]}),min({f.y[0],f.y[1],f.y[2]}),max({f.x[0],f.x[1],f.x[2]}),max({f.y[0],f.y[1],f.y[2]}),i0,i1,j0,j1)) continue;
        const double ax=f.x[1]-f.x[0],ay=f.y[1]-f.y[0],bx=f.x[2]-f.x[0],by=f.y[2]-f.y[0],det=ax*by-ay*bx;
        const double under=ground((f.x[0]+f.x[1]+f.x[2])/3.,(f.y[0]+f.y[1]+f.y[2])/3.),mid=(f.z[0]+f.z[1]+f.z[2])/3.;
        if(mid<under-1.2) continue;
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const double px=B.X(i)-f.x[0],py=B.Y(j)-f.y[0],u=(px*by-py*bx)/det,v=(ax*py-ay*px)/det;
            if(u<-1e-4 || v<-1e-4 || u+v>1.0002) continue;
            put(size_t(j)*B.w+i,float(clamp(mid-under,0.,30.)*.5),f.tint,Flat,uint8_t(Roofed*255.f));
        }
    }

    // ---- What stands and lies there, the low things first. The flat ones come before the roads, the rest after them.
    std::vector<int> stuff; gather(&Cell::pieces); stuff=things;
    const auto& puffs=Puffs();
    const auto draw=[&](const Piece& p) {
        const double r=std::hypot(p.halfX,p.halfY);
        if(r*2.<cell*.9) return;                        // smaller than one point of the picture
        const double ex=std::abs(p.c)*p.halfX+std::abs(p.s)*p.halfY,ey=std::abs(p.s)*p.halfX+std::abs(p.c)*p.halfY;
        if(!span(p.x-ex,p.y-ey,p.x+ex,p.y+ey,i0,i1,j0,j1)) return;
        const double under=ground(p.x,p.y);
        if(p.top<under-.6) return;                      // under the ground
        const float tall=float(max(0.,p.top-under)),high=Squat(tall);
        const Rgb base=Hue(p.tint);
        if(p.form==Form::Slab) {
            const uint8_t lies=base.g>base.r*1.2f && base.g>base.b*1.2f?Lawn:Flat;
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                const double dx=B.X(i)-p.x,dy=B.Y(j)-p.y;
                if(std::abs(dx*p.c+dy*p.s)>p.halfX || std::abs(dy*p.c-dx*p.s)>p.halfY) continue;
                put(size_t(j)*B.w+i,min(high,30.f),p.tint,lies,uint8_t(Roofed*255.f));
            }
            return;
        }
        if(p.form==Form::Stamp) {
            const Stamp& t=stamps[size_t(p.stamp)];
            // Back into the model's own metres: its picture lies there as it is.
            const double inv=1./t.cell,mx=(t.x0+t.w*t.cell*.5)*p.scaleX,my=(t.y0+t.h*t.cell*.5)*p.scaleY;
            const double base0=p.low-t.low*p.scaleZ;     // where the model's own ground lies
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                const double dx=B.X(i)-p.x,dy=B.Y(j)-p.y,u=((dx*p.c+dy*p.s+mx)/p.scaleX-t.x0)*inv,v=((dy*p.c-dx*p.s+my)/p.scaleY-t.y0)*inv;
                const int a=int(std::floor(u)),b=int(std::floor(v));
                if(a<0 || b<0 || a>=t.w || b>=t.h) continue;
                const size_t q=size_t(b)*t.w+a; const uint8_t top=t.top[q];
                if(!top) continue;
                const double z=base0+(t.low+(top-1)*(1.f/254.f)*(t.high-t.low))*p.scaleZ-under;
                if(z<-.5) continue;
                uint8_t lit=0;
                if(p.lived && z>3. && (Luck(int(B.X(i)/3.1),int(B.Y(j)/3.1))&7)<2) { const double wx=B.X(i)/3.1,wy=B.Y(j)/3.1; if(wx-std::floor(wx)<.5 && wy-std::floor(wy)<.55) lit=215; }
                put(size_t(j)*B.w+i,Squat(float(max(0.,z))),uint32_t(t.rgb[q*3])<<16|uint32_t(t.rgb[q*3+1])<<8|t.rgb[q*3+2],z<.35?Flat:Made,uint8_t(Roofed*255.f),lit);
            }
            return;
        }
        if(p.form==Form::Box || p.form==Form::Gable || p.form==Form::Drum) {
            const bool along=p.halfX>=p.halfY; const float half=along?p.halfY:p.halfX,rise=p.form==Form::Gable?min(high*.42f,half*.9f):0.f;
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                const double dx=B.X(i)-p.x,dy=B.Y(j)-p.y,u=dx*p.c+dy*p.s,v=dy*p.c-dx*p.s;
                if(p.form==Form::Drum?u*u/(p.halfX*p.halfX)+v*v/(p.halfY*p.halfY)>1.:std::abs(u)>p.halfX || std::abs(v)>p.halfY) continue;
                const float side=float(std::abs(along?v:u)),edge=float(min(p.halfX-std::abs(u),p.halfY-std::abs(v)));
                float up=high-rise*side/half; Rgb c=base;
                if(p.form==Form::Box && tall>5.f && half>3.f) { if(edge<.8f) up+=.5f; else c=c*.93f; }      // a low wall round a flat roof
                uint8_t lit=0;
                if(p.lived && (Luck(int(std::floor(u/2.9))+int(p.x),int(std::floor(v/2.9))+int(p.y))&7)<3 && u/2.9-std::floor(u/2.9)<.55 && v/2.9-std::floor(v/2.9)<.55) lit=uint8_t(150+(Luck(int(std::floor(u/2.9)),int(std::floor(v/2.9))+int(p.x))%100));
                put(size_t(j)*B.w+i,up,Pack(c),tall<.5f?Flat:Made,uint8_t(Roofed*255.f),lit);
            }
            return;
        }
        // Leaves. Every tree has a tint of its own, and a lighter heart.
        const uint32_t dice=Luck(int(std::floor(p.x*3.)),int(std::floor(p.y*3.)));
        const float own=.92f+float(dice&255)/255.f*.18f,warm=float((dice>>8)&255)/255.f-.5f,r0=p.halfX,inv=1.f/r0;
        const Rgb leaf={base.r*(own+warm*.10f),base.g*own,base.b*(own-warm*.06f)};
        const float low=high-min(high*.75f,r0*1.1f);
        const double turn=double((dice>>16)&255)*.02454; const float tc=float(std::cos(turn)),ts=float(std::sin(turn));
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const float dx=float(B.X(i)-p.x)*inv,dy=float(B.Y(j)-p.y)*inv,d=std::sqrt(dx*dx+dy*dy);
            if(d>1.f) continue;
            float up,tone=0.f;
            if(p.form==Form::Cone) {
                // A fir from above: rings of branches with points, highest in the middle.
                const float a=std::atan2(dy,dx)*float(9+(dice>>24)%4)+turn,ragged=.90f+.10f*std::sin(a);
                if(d>ragged) continue;
                const float ring=d*3.2f-std::floor(d*3.2f);
                up=1.f-d*.95f-ring*.10f; tone=.35f-ring*.55f-d*.15f;
            } else if(p.form==Form::Palm) {
                const float a=std::atan2(dy,dx)*4.f+turn*4.f,blade=std::abs(std::cos(a));
                if(d>.25f && blade<.10f+d*.48f) continue;      // broad leaves: thin ones drown in their own shadow
                up=1.f-d*d*.6f; tone=.3f-d*.5f;
            } else {
                const float u=(dx*tc+dy*ts)*.5f+.5f,v=(dy*tc-dx*ts)*.5f+.5f;
                const int a=clamp(int(u*CrownSize),0,CrownSize-1),b=clamp(int(v*CrownSize),0,CrownSize-1);
                const Puff& f=puffs[(dice>>24)&7]; up=f.top[b*CrownSize+a]; tone=f.tone[b*CrownSize+a]*.5f;
                if(up<=0.f) continue;
            }
            put(size_t(j)*B.w+i,low+(high-low)*up,Pack(leaf*(1.f+tone*.22f)),Leaves,uint8_t(Roofed*255.f));
        }
    };
    for(int id:stuff) { const Piece& p=pieces[size_t(id)]; if(p.form==Form::Slab || (p.form==Form::Drum && p.top-p.low<.7f)) draw(p); }
    // Lakes with a level of their own.
    if(nature.lakes) for(const Tarn& l:nature.lakes()) {
        if(!span(l.x-l.reach,l.y-l.reach,l.x+l.reach,l.y+l.reach,i0,i1,j0,j1)) continue;
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const size_t k=size_t(j)*B.w+i; const double x=B.X(i),y=B.Y(j),d=std::hypot(x-l.x,y-l.y); if(d>=l.reach || B.tag[k]!=Ground_) continue;
            const double deep=l.level-ground(x,y); if(deep<=0.) continue;
            B.ink[k]=Pack(deep<.22?Hue(0xe6fbf4):Mix(Hue(0x7fe0dc),Hue(0x2c93c8),Ease(.3,6.,deep))); B.tag[k]=Water; B.say[k]=60;
        }
    }
    // Swimming pools.
    gather(&Cell::pools);
    for(int id:things) {
        const Basin& b=pools[size_t(id)];
        if(b.lake || b.depth<=0.) continue;      // the flood over the road through the flats is no swimming pool
        if(!span(b.x-b.halfX,b.y-b.halfY,b.x+b.halfX,b.y+b.halfY,i0,i1,j0,j1)) continue;
        const float up=Squat(float(max(0.,b.level-ground(b.x,b.y))));
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) put(size_t(j)*B.w+i,up,0x38bdf0,Flat,uint8_t(Trodden*255.f));
    }

    // ---- The roads. For every point the road it lies deepest in, and whether another one crosses it there.
    {
        const float least=float(1.12*cell),kerb=float(max(1.05,.85*cell));
        struct Mine { float in=-1e9f,along=0.f,side=0.f,up=0.f; int leg=-1; int second=-1; float in2=-1e9f; };
        gather(&Cell::legs);
        std::vector<Mine> road(things.empty()?0:all);
        for(int id:things) {
            const Leg& l=legs[size_t(id)];
            const float half=max(l.half,l.sort==Sort::Path?float(.62*cell):l.sort==Sort::Rope?float(.42*cell):l.sort>=Sort::Snowrun?float(.8*cell):least),reach=half+kerb+.6f;
            if(!span(min(l.ax,l.bx)-reach,min(l.ay,l.by)-reach,max(l.ax,l.bx)+reach,max(l.ay,l.by)+reach,i0,i1,j0,j1)) continue;
            const float dx=l.bx-l.ax,dy=l.by-l.ay,inv=1.f/(l.length*l.length),one=1.f/l.length;
            const float ga=float(ground(l.ax,l.ay)),gb=float(ground(l.bx,l.by)),ha=l.az-ga,hb=l.bz-gb;
            if(ha<-2.5f && hb<-2.5f) {
                // Through a hill: a faint broken line over it, so that he sees where the road comes out again.
                if(l.sort==Sort::Path) continue;
                const float bore=max(half*.55f,float(.8*cell));
                for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                    const float px=float(B.X(i))-l.ax,py=float(B.Y(j))-l.ay,t=(px*dx+py*dy)*inv;
                    if(t<0.f || t>=1.f || std::abs(px*dy-py*dx)*one>bore) continue;
                    const float f=(l.from+t*l.length)/16.f; const size_t k=size_t(j)*B.w+i;
                    if(f-std::floor(f)<.55f && B.tag[k]!=Lane) B.ink[k]=Pack(Mix(Hue(B.ink[k]),Hue(0x4b5264),.5f));
                }
                continue;
            }
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                const float px=float(B.X(i))-l.ax,py=float(B.Y(j))-l.ay,t=clamp((px*dx+py*dy)*inv,0.f,1.f);
                const float qx=px-dx*t,qy=py-dy*t,d2=qx*qx+qy*qy;
                if(d2>reach*reach) continue;
                const float in=half-std::sqrt(d2); Mine& m=road[size_t(j)*B.w+i];
                const float up=clamp(ha+(hb-ha)*t,0.f,30.f);
                if(m.leg>=0 && legs[size_t(m.leg)].course!=l.course && up>m.up+3.f && in>-kerb) { m={in,l.from+t*l.length,(px*dy-py*dx)*one,up,id,-1,-1e9f}; continue; }        // a bridge over another road
                if(m.leg>=0 && legs[size_t(m.leg)].course!=l.course && m.up>up+3.f && m.in>-kerb) continue;
                if(in>m.in) {
                    if(m.leg>=0 && legs[size_t(m.leg)].course!=l.course && m.in>m.in2 && !legs[size_t(m.leg)].plain) { m.in2=m.in; m.second=m.leg; }
                    m.in=in; m.leg=id; m.along=l.from+t*l.length; m.side=(px*dy-py*dx)*one; m.up=up;
                } else if(m.leg>=0 && legs[size_t(m.leg)].course!=l.course && in>m.in2 && !l.plain) { m.in2=in; m.second=id; }
            }
        }
        // The island of a roundabout: no road, whatever crosses it, and a kerb round it.
        for(const Corner& c:corners) if(c.island>0. && !road.empty() && span(c.x-c.island-6.,c.y-c.island-6.,c.x+c.island+6.,c.y+c.island+6.,i0,i1,j0,j1))
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                Mine& m=road[size_t(j)*B.w+i]; const float in=float(std::hypot(B.X(i)-c.x,B.Y(j)-c.y)-c.island);
                if(m.leg<0 || m.up>3.f || in>6.f) continue;
                m.in=min(m.in,in); m.in2=9.f; m.second=m.leg;
            }
        const bool marked=cell<1.3;
        const float line=float(max(.17,.27*cell));       // half the width of a painted line
        for(size_t k=0;k<road.size();k++) {
            const Mine& m=road[k];
            if(m.leg<0 || m.in<-kerb) continue;
            const Leg& l=legs[size_t(m.leg)];
            const float up=Squat(m.up)+.12f;
            if(B.tag[k]==Lawn && up<B.up[k]+.3f) continue;
            if(up<B.up[k]-2.2f) continue;                // a building over it: a gate, a station
            const uint8_t say=uint8_t(Trodden*255.f);
            const auto lay_=[&](Rgb c) { B.ink[k]=Pack(c); B.tag[k]=Lane; B.say[k]=say; B.up[k]=up; };
            if(l.sort>=Sort::Snowrun) {
                // A gutter of ice with blue sides, one of ash with glowing sides, rails with sleepers, and the rope of a cable car.
                const float beat=m.along/5.f; const bool sleeper=beat-std::floor(beat)<.5f;
                if(l.sort==Sort::Rope) { if(m.in>0.f) lay_(Hue(0x39435a)); }
                else if(m.in>(l.sort==Sort::Rack?-.5f:-.95f)*kerb) lay_(Hue(l.sort==Sort::Rack?(m.in>0.f && sleeper?0xeae2d2:0x4a5264):l.sort==Sort::Snowrun?(m.in>0.f?0xf2f9ff:0x3f8fe0):(m.in>0.f?0xffd9a4:0xe4572a)));
                continue;
            }
            if(l.sort==Sort::Path) { if(m.in>-.35f*kerb) lay_(Hue(m.in>0.f?0xf0dfb4:0xcdb98c)); continue; }
            if(m.in<=0.f) {
                if(l.sort==Sort::Track) { const float a=m.along/5.f; lay_(Hue(a-std::floor(a)<.5f?0xf4f4f0:0xe8493a)); }
                else lay_(Hue(0xf6efdf));
                continue;
            }
            Rgb c=Hue(l.sort==Sort::Track?0x5d6473:0x7b8598);
            if(m.in<.5f*float(max(1.,cell))) c=c*.93f;
            const bool corner=m.in2>1.2f && m.second>=0;
            if(marked && !corner && !l.plain && l.half>3.4f) {
                const float side=std::abs(m.side); const Rgb white=Hue(0xffffff);
                if(l.outer>0.f) {
                    // Two lanes each way: a double line in the middle, dashes between the lanes.
                    if(std::abs(side-.32f)<line*.9f) c=Mix(c,Hue(0xffe27a),.9f);
                    const float between=(l.outer+l.outer*.42f)*.5f*1.0f; const float a=m.along/9.f;
                    if(std::abs(side-between)<line && a-std::floor(a)<.5f) c=Mix(c,white,.92f);
                } else if(l.sort==Sort::Road && l.rank<9) {
                    const float a=m.along/8.f;
                    if(side<line*1.15f && a-std::floor(a)<.5f) c=Mix(c,white,.95f);
                }
            }
            lay_(c);
        }
        if(marked) {
            gather(&Cell::zebras);
            for(int id:things) {
                const Zebra& z=zebras[size_t(id)];
                if(!span(z.x-z.half-3.,z.y-z.half-3.,z.x+z.half+3.,z.y+z.half+3.,i0,i1,j0,j1)) continue;
                for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                    const float dx=float(B.X(i))-z.x,dy=float(B.Y(j))-z.y,u=dx*z.c+dy*z.s,v=dy*z.c-dx*z.s;
                    if(std::abs(u)>1.9f || std::abs(v)>z.half) continue;
                    const size_t k=size_t(j)*B.w+i; const float a=(v+z.half)/2.f;
                    if(B.tag[k]==Lane) B.ink[k]=a-std::floor(a)<.52f?0xffffff:0x7b8598;
                }
            }
        }
    }

    // ---- The railway: a bed of stones, sleepers and two rails; from far away the bar that every map has for it.
    if(railway) {
        const auto& rails=RailLine();
        const bool near=cell<1.3; const float bed=float(max(2.3,1.5*cell)),rim=float(near?.7:.8*cell);
        for(size_t i=0;i+1<rails.size();i++) {
            const RailPoint& q=rails[i]; const RailPoint& n=rails[i+1];
            if(q.x<B.x0-9. || q.x>X1+9. || q.y<B.y0-9. || q.y>Y1+9.) continue;
            const double at=double(i)*Rail::Step; const RailSpan* on=RailSpanAt(at);
            const bool under=on && on->on==Footing::Tunnel,bridge=on && on->on==Footing::Bridge;
            const float c=float(std::cos(q.yaw)),s=float(std::sin(q.yaw)),far=bed+rim+(bridge?1.f:0.f);
            const float up=Squat(float(clamp(q.z-ground(q.x,q.y),0.,30.)))+.2f;
            if(!span(min(q.x,n.x)-far-1.,min(q.y,n.y)-far-1.,max(q.x,n.x)+far+1.,max(q.y,n.y)+far+1.,i0,i1,j0,j1)) continue;
            for(int j=j0;j<=j1;j++) for(int a=i0;a<=i1;a++) {
                const float dx=float(B.X(a)-q.x),dy=float(B.Y(j)-q.y),u=dx*c+dy*s,v=std::abs(dy*c-dx*s);
                if(u<-.35f || u>float(Rail::Step)+.35f || v>far) continue;
                const size_t k=size_t(j)*B.w+a; const float along=float(at)+u;
                if(under) {
                    // Under the hill: a faint broken line, so that he sees where it comes out.
                    const float f=along/12.f; if(v<float(max(.8,.6*cell)) && f-std::floor(f)<.5f && B.tag[k]!=Lane) B.ink[k]=Pack(Mix(Hue(B.ink[k]),Hue(0x4b5264),.55f));
                    continue;
                }
                if(up<B.up[k]-1.5f && B.tag[k]!=Lane) continue;
                Rgb ink;
                if(near) {
                    const float f=along/1.9f;
                    if(v>bed) ink=Hue(bridge?0xc7534a:0x8c8272);
                    else if(std::abs(v-.78f)<float(max(.16,.27*cell))) ink=Hue(0xeef2f7);
                    else if(v<1.45f && f-std::floor(f)<.45f) ink=Hue(0x6a4a34);
                    else ink=Hue(bridge?0x9aa1ad:0xb5a994);
                } else { const float f=along/40.f; ink=v>bed?Hue(0x343a46):f-std::floor(f)<.42f?Hue(0xfbfbf7):Hue(0x343a46); }
                // Over a road at the same height it is a level crossing: the road runs on between the rails.
                if(near && B.tag[k]==Lane && std::abs(up-B.up[k])<1.2f && std::abs(v-.78f)>=float(max(.16,.27*cell))) continue;
                B.ink[k]=Pack(ink); B.tag[k]=Lane; B.up[k]=max(B.up[k],up); B.say[k]=uint8_t(Trodden*255.f); B.lit[k]=0;
            }
        }
    }
    // And now what rises above all that. A road keeps its place under trees: the crowns stay small enough to see it.
    for(int id:stuff) { const Piece& p=pieces[size_t(id)]; if(p.form!=Form::Slab && !(p.form==Form::Drum && p.top-p.low<.7f)) draw(p); }

    // ---- The stadium, so that he knows it at once: a mown field with white lines, and round it the stands in black and white.
    if(span(PitchX-92.,-70.,PitchX+92.,70.,i0,i1,j0,j1)) {
        using voetbal::Long; using voetbal::Wide;
        const double thin=max(.17,.58*B.cell); const float strong=float(clamp(1.25-.13*cell,.0,1.));
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const size_t k=size_t(j)*B.w+i; const double x=B.X(i)-PitchX,y=B.Y(j),u=std::abs(x),v=std::abs(y);
            if(u<Long+3. && v<Wide+2.4) {
                if(B.up[k]>1.f || B.tag[k]==Leaves) continue;       // a goal, somebody's kite
                const double band=(x+Long)/5.25; Rgb c=Hue(int(std::floor(band))&1?0x6cc253:0x5bb246);
                const auto line=[&](double off) { return std::abs(off)<thin; };
                const double ring=std::hypot(x,y),spot=std::hypot(u-(Long-11.),y);
                const bool white=(line(u-Long) && v<Wide+thin) || (line(v-Wide) && u<Long+thin) || (line(x) && v<Wide) || line(ring-9.15) || ring<thin*1.6 || spot<thin*1.4
                    || (line(v-20.15) && u>Long-16.5 && u<Long) || (line(u-(Long-16.5)) && v<20.15+thin) || (line(v-9.16) && u>Long-5.5 && u<Long) || (line(u-(Long-5.5)) && v<9.16+thin)
                    || (line(spot-9.15) && u<Long-16.5);
                if(white) c=Mix(c,Hue(0xffffff),.94f*strong);
                B.ink[k]=Pack(c); B.tag[k]=Lawn; B.say[k]=uint8_t(Trodden*255.f); B.lit[k]=0; B.up[k]=0.f;
            } else if(B.tag[k]==Made && B.up[k]>2.5f) {
                const double along=v-Wide>u-Long?x:y;               // the stripes lie across the stand, as on his shirt
                B.ink[k]=int(std::floor(along/max(3.5,cell*2.)+100.))&1?0x2a2d35:0xf3f4f7;
            }
        }
    }

    // ---- Light. Shadows run to the lower right: along a diagonal it is enough to remember how high the last one still reaches.
    {
        const float drop=float(B.cell*1.41421*1.35),soft=1.f/1.1f;
        std::vector<float> above(size_t(B.w)+1,0.f),now(size_t(B.w)+1,0.f);
        for(int j=0;j<B.h;j++) {
            now[0]=0.f;
            for(int i=0;i<B.w;i++) {
                const size_t k=size_t(j)*B.w+i; const float up=B.up[k],shade=above[size_t(i)];
                now[size_t(i)+1]=max(up,shade)-drop;
                float light=1.f;
                const uint8_t tag=B.tag[k];
                if((tag==Made || tag==Leaves) && i && j && i+1<B.w && j+1<B.h) {
                    // The side that looks at the sun is lighter, the other darker; an edge shows most.
                    const float gx=B.up[k+1]-B.up[k-1],gy=B.up[k+size_t(B.w)]-B.up[k-size_t(B.w)],g=(gx+gy)/float(2.*B.cell),q=clamp(g*.5f,-1.f,1.f);
                    light+=tag==Leaves?(q>0.f?.20f*q:.30f*q):(q>0.f?.16f*q:.26f*q);
                }
                Rgb c=Hue(B.ink[k])*light;
                const float dark=clamp((shade-up-.25f)*soft,0.f,1.f);
                if(dark>0.f) { const float d=dark*(tag==Water?.30f:.42f); c={c.r*(1.f-d),c.g*(1.f-d*.88f),c.b*(1.f-d*.62f)}; }
                B.ink[k]=Pack(c);
            }
            std::swap(above,now);
        }
    }
    // Street lamps make a pool of light in the dark.
    gather(&Cell::lamps);
    for(int id:things) {
        const Glow& g=lamps[size_t(id)];
        if(!span(g.x-g.reach,g.y-g.reach,g.x+g.reach,g.y+g.reach,i0,i1,j0,j1)) continue;
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const float dx=float(B.X(i))-g.x,dy=float(B.Y(j))-g.y,d=std::sqrt(dx*dx+dy*dy)/g.reach;
            if(d>=1.f) continue;
            const size_t k=size_t(j)*B.w+i; if(B.tag[k]==Water) continue;
            const float v=.62f*(1.f-d)*(1.f-d)*255.f; if(v>B.lit[k]) B.lit[k]=uint8_t(v);
        }
    }

    // ---- Back to the size that was asked for.
    for(int j=0;j<h;j++) {
        uint8_t* to=out+size_t(j)*pitch;
        for(int i=0;i<w;i++) {
            const size_t k=size_t(j*Fine+apron)*B.w+(i*Fine+apron),q=k+size_t(B.w);
            const uint32_t a=B.ink[k],b=B.ink[k+1],c=B.ink[q],d=B.ink[q+1];
            to[i*4]=uint8_t(((a&255)+(b&255)+(c&255)+(d&255)+2)>>2);
            to[i*4+1]=uint8_t((((a>>8)&255)+((b>>8)&255)+((c>>8)&255)+((d>>8)&255)+2)>>2);
            to[i*4+2]=uint8_t((((a>>16)&255)+((b>>16)&255)+((c>>16)&255)+((d>>16)&255)+2)>>2);
            to[i*4+3]=uint8_t((B.say[k]+B.say[k+1]+B.say[q]+B.say[q+1]+2)>>2);
            if(shine) shine[size_t(j)*shinePitch+i]=uint8_t((B.lit[k]+B.lit[k+1]+B.lit[q]+B.lit[q+1]+2)>>2);
        }
    }
}
}
