// Daken <folder with World.txt and Mesh.bin> <Cuts.inl> <GevelVorm.inl> <IslandDaken.inl> <IslandDakKap.inl> [part of a name]: roofs as they are drawn, for whoever comes there in a suit.
// Tools/Cuts.cpp makes one block of a roof with an edge round it, as high as the highest thing on it: he stood a metre above the tiles, inside the house on the roof.
// Here: the floor of the roof is what the building itself lays (its own boxes), and only what stands on it is added, each as high as it is drawn. What hung too high comes down.
// Writes Source/Eiland/IslandDaken.inl: of every model a first row with the height above which the old list no longer counts, then what comes in its place.
#define main cuts_main
#include "Cuts.cpp"
#undef main
#include <fstream>
struct Box { double x0,x1,y0,y1,low,top; bool deck; };
static bool On(const Cut& c,double x,double y,double wide=0.) { const double cs=std::cos(c.turn),sn=std::sin(c.turn); return std::abs((x-c.x)*cs+(y-c.y)*sn)<c.hx+wide && std::abs((y-c.y)*cs-(x-c.x)*sn)<c.hy+wide; }
static std::map<std::string,std::vector<Cut>> Read(const char* name)
{
    std::map<std::string,std::vector<Cut>> table; std::ifstream f(name); std::string l; std::vector<Cut> flat; bool names=false; size_t at=0;
    while(std::getline(f,l)) {
        if(l.rfind("#else",0)==0) { names=true; continue; } if(l.empty() || l[0]!='{') continue;
        if(!names) { for(const char* p=std::strchr(l.c_str(),'{');p;p=std::strchr(p+1,'{')) { Cut c; if(std::sscanf(p,"{%lff,%lff,%lff,%lff,%lff,%lff,%lff}",&c.x,&c.y,&c.hx,&c.hy,&c.low,&c.high,&c.turn)==7) flat.push_back(c); } }
        else { const size_t q=l.find('"',2); auto& t=table[l.substr(2,q-2)]; for(int k=std::atoi(l.c_str()+q+2);k>0;k--) t.push_back(flat[at++]); }
    }
    return table;
}
static std::map<std::string,std::vector<Box>> Own(const char* name)
{
    std::map<std::string,std::vector<Box>> all; std::ifstream f(name); std::string l; const std::string mark="static const FBox3 Boxes_";
    while(std::getline(f,l)) if(l.rfind(mark,0)==0) { auto& t=all["SM_Gevel"+l.substr(mark.size(),l.find('[')-mark.size())]; for(const char* p=std::strchr(l.c_str()+l.find('='),'{')+1;(p=std::strchr(p,'{'));++p) { Box b{}; char w[8]={}; if(std::sscanf(p,"{%lff,%lff,%lff,%lff,%lff,%lff,%5[a-z]",&b.x0,&b.x1,&b.y0,&b.y1,&b.low,&b.top,w)==7) { b.deck=w[0]=='t'; t.push_back(b); } } }
    return all;
}
struct Roof { std::vector<std::array<double,2>> caps; std::vector<Cut> rows,street; std::string told; double from=0.,all=0.,hung=0.,open=0.,hangs=0.,opens=0.; };
static Roof Make(const Mesh& m,const std::vector<Cut>& old,std::vector<Box>* own,bool hall)
{
    double z0=1e9,z1=-1e9,x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(const V& p:m.at) { z0=std::min(z0,p.z); z1=std::max(z1,p.z); x0=std::min(x0,p.x); x1=std::max(x1,p.x); y0=std::min(y0,p.y); y1=std::max(y1,p.y); }
    const double foot=z0<-.02 && z1>.5?0.:z0,size=std::max(x1-x0,y1-y0),s=size<16.?.125:size<70.?.25:.5; Roof r; r.from=foot+2.6; if(z1<foot+4. || size<4. || size>400.) return r;
    const int ox=int(std::floor(x0/s))-1,oy=int(std::floor(y0/s))-1,W=int(std::floor(x1/s))-ox+2,H=int(std::floor(y1/s))-oy+2; const size_t N=size_t(W)*size_t(H);
    std::vector<float> top(N,-1e9f),base(N,-1e9f),was(N,-1e9f); std::vector<uint64_t> bits(N,0);
    // As seen from above.
    for(size_t q=0;q+2<m.tri.size();q+=3) {
        const V &a=m.at[size_t(m.tri[q])],&b=m.at[size_t(m.tri[q+1])],&c=m.at[size_t(m.tri[q+2])]; const double ax=b.x-a.x,ay=b.y-a.y,bx=c.x-a.x,by=c.y-a.y,d=ax*by-ay*bx; if(std::abs(d)<1e-7) continue;
        const auto at=[&](double v,int o) { return int(std::floor(v/s))-o; };
        for(int j=at(std::min({a.y,b.y,c.y}),oy);j<=at(std::max({a.y,b.y,c.y}),oy);j++) for(int i=at(std::min({a.x,b.x,c.x}),ox);i<=at(std::max({a.x,b.x,c.x}),ox);i++) {
            const double x=(i+ox+.5)*s-a.x,y=(j+oy+.5)*s-a.y,u=(x*by-y*bx)/d,v=(ax*y-ay*x)/d; if(u<0. || v<0. || u+v>1.) continue; float& t=top[size_t(j)*size_t(W)+size_t(i)]; t=std::max(t,float(a.z+u*(b.z-a.z)+v*(c.z-a.z))); }
    }
    const auto X=[&](size_t k) { return (int(k%size_t(W))+ox+.5)*s; }; const auto Y=[&](size_t k) { return (int(k/size_t(W))+oy+.5)*s; };
    std::vector<double> first; if(own) for(const Box& b:*own) first.push_back(b.top);
    // The block of the building itself reaches to the edge or the ridge of its roof: down to the tiles, and what rises above them comes on it in steps.
    if(own) for(size_t n=0;n<own->size();n++) {
        Box& b=(*own)[n]; if(b.deck || b.low>.01 || b.top<foot+3.) continue; std::vector<float> z;
        for(size_t k=0;k<N;k++) if(top[k]>-1e8f) { const double x=X(k),y=Y(k); if(x<b.x0 || x>b.x1 || y<b.y0 || y>b.y1) continue; bool mine=true; for(size_t o=0;o<own->size() && mine;o++) if(o!=n) { const Box& q=(*own)[o]; mine=!(q.top>b.top+.05 && x>q.x0 && x<q.x1 && y>q.y0 && y<q.y1); } if(mine) z.push_back(top[k]); }
        if(double(z.size())*s*s<1.) continue; std::sort(z.begin(),z.end()); const double low=z[z.size()/10],mid=z[z.size()/2],to=std::max({mid-low<.35?mid:low,b.top-4.,foot+2.8}); if(to<b.top-.15) { r.caps.push_back({double(n),to}); b.top=to; }
    }
    std::vector<Cut> kept;
    // What he meets in the street stays; but of a small house that block went up to its chimney, and above the street the boxes of the building itself are there.
    if(own) { for(Cut c:old) if(c.low<=r.from) { if(c.high>r.from) { double in=0.,n=0.; for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) { const double u=c.hx*i/3.5,v=c.hy*j/3.5,x=c.x+u*std::cos(c.turn)-v*std::sin(c.turn),y=c.y+u*std::sin(c.turn)+v*std::cos(c.turn); n+=1.; for(const Box& b:*own) if(!b.deck && b.top>foot+2.6 && x>b.x0-.1 && x<b.x1+.1 && y>b.y0-.1 && y<b.y1+.1) { in+=1.; break; } } if(in>.5*n) c.high=r.from; } r.street.push_back(c); } }
    for(Cut c:old) if(c.low>r.from) {
        // What hung above what is drawn there comes down to it, where that is level.
        std::vector<float> z; double in=0.; for(size_t k=0;k<N;k++) if(On(c,X(k),Y(k)) && top[k]>c.low-.6) { z.push_back(top[k]); if(own) for(const Box& b:*own) if(X(k)>b.x0 && X(k)<b.x1 && Y(k)>b.y0 && Y(k)<b.y1 && (b.top>c.low-1.5 || (!b.deck && b.top>foot+2.6))) { in+=1.; break; } }
        if(own && !z.empty() && in>.5*double(z.size())) continue;              // on the roof itself: made again below
        if(z.size()>3) { std::sort(z.begin(),z.end()); const double mid=z[z.size()/2],flat=double(std::count_if(z.begin(),z.end(),[&](float v) { return std::abs(v-mid)<.3; }))/double(z.size()); if(flat>.6 && mid<c.high-.12 && mid>c.low+.02) c.high=mid; }
        kept.push_back(c);
    }
    for(size_t k=0;k<N;k++) {
        const double x=X(k),y=Y(k); for(const Cut& c:old) if(c.high>foot+2.6 && On(c,x,y)) was[k]=std::max(was[k],float(c.high));
        if(own) { for(size_t n=0;n<own->size();n++) if(const Box& b=(*own)[n];x>b.x0 && x<b.x1 && y>b.y0 && y<b.y1 && b.top>foot+2.6) { base[k]=std::max(base[k],float(b.top)); was[k]=std::max(was[k],float(first[n])); } }
        else for(const Cut& c:kept) if(On(c,x,y)) base[k]=std::max(base[k],float(c.high));
        if(!own) for(const Cut& c:old) if(c.low<=r.from && c.high>foot+2.6 && On(c,x,y)) base[k]=std::max(base[k],float(c.high));
    }
    // What stands on it: per spot which quarters of a metre above the roof are drawn.
    for(size_t q=0;q+2<m.tri.size();q+=3) {
        const V &a=m.at[size_t(m.tri[q])],&b=m.at[size_t(m.tri[q+1])],&c=m.at[size_t(m.tri[q+2])]; if(std::max({a.z,b.z,c.z})<foot+2.6) continue;
        const double l=std::max({std::sqrt((b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y)+(b.z-a.z)*(b.z-a.z)),std::sqrt((c.x-a.x)*(c.x-a.x)+(c.y-a.y)*(c.y-a.y)+(c.z-a.z)*(c.z-a.z)),std::sqrt((c.x-b.x)*(c.x-b.x)+(c.y-b.y)*(c.y-b.y)+(c.z-b.z)*(c.z-b.z))});
        const int n=std::clamp(int(std::ceil(l/(s*.7))),1,900);
        for(int u=0;u<=n;u++) for(int w=0;w<=n-u;w++) { const double p=double(u)/n,o=double(w)/n; const int i=int(std::floor((a.x+(b.x-a.x)*p+(c.x-a.x)*o)/s))-ox,j=int(std::floor((a.y+(b.y-a.y)*p+(c.y-a.y)*o)/s))-oy; if(i<0 || j<0 || i>=W || j>=H) continue; const size_t k=size_t(j)*size_t(W)+size_t(i); if(base[k]<-1e8f) continue; const int e=int(std::floor((a.z+(b.z-a.z)*p+(c.z-a.z)*o-base[k])/.25)); if(e>=0 && e<64) bits[k]|=1ull<<e; }
    }
    std::vector<float> high(N,-1e9f); std::vector<uint8_t> free(N,0); std::vector<size_t> todo;
    constexpr uint64_t Band=0b11111100;                                      // between half a metre and two metres above it
    for(size_t k=0;k<N;k++) if(base[k]<-1e8f || top[k]<base[k]+.55f || !(bits[k]&Band)) { if(base[k]<-1e8f || top[k]<base[k]+.55f) { free[k]=1; todo.push_back(k); } }
    // Where he can walk in from the open roof, under a parasol or a pergola, stays open; what is shut in all round is inside something.
    while(!todo.empty()) { const size_t k=todo.back(); todo.pop_back(); const int i=int(k%size_t(W)),j=int(k/size_t(W)); for(const auto& o:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) { const int a=i+o[0],b=j+o[1]; if(a<0 || b<0 || a>=W || b>=H) continue; const size_t q=size_t(b)*size_t(W)+size_t(a); if(free[q] || (bits[q]&Band)) continue; free[q]=1; todo.push_back(q); } }
    for(size_t k=0;k<N;k++) if(!free[k]) {
        if(!(bits[k]&Band)) { high[k]=top[k]; continue; }
        int e=7; while(!(bits[k]>>e&1)) --e; for(int g=e+1;g<64 && g<=e+3;g++) if(bits[k]>>g&1) e=g;
        high[k]=std::min(top[k],base[k]+float(e+1)*.25f); if(high[k]<base[k]+.55f) high[k]=-1e9f;
    }
    // A steep roof in steps: finer ones where that takes no more than eighty boxes.
    r.rows=kept; std::vector<Cut> made;
    for(const float step:{.4f,.65f,1.f}) {
    made.clear(); std::vector<uint8_t> done(N,0);
    for(size_t k0=0;k0<N;k0++) if(high[k0]>-1e8f && !done[k0]) {
        std::vector<Cell> cells; std::vector<size_t> go{k0}; done[k0]=1; double low=1e9; const float seed=high[k0];
        while(!go.empty()) { const size_t k=go.back(); go.pop_back(); const int i=int(k%size_t(W)),j=int(k/size_t(W)); cells.push_back({i+ox,j+oy,0.f,high[k]}); low=std::min(low,double(base[k]));
            for(int b=std::max(0,j-1);b<=std::min(H-1,j+1);b++) for(int a=std::max(0,i-1);a<=std::min(W-1,i+1);a++) { const size_t q=size_t(b)*size_t(W)+size_t(a); if(!done[q] && high[q]>-1e8f && std::abs(high[q]-seed)<step) { done[q]=1; go.push_back(q); } } }
        if(double(cells.size())*s*s<.09) continue;                              // an aerial, a wire
        std::vector<float> z; for(const Cell& c:cells) z.push_back(c.high); std::nth_element(z.begin(),z.begin()+long(z.size()/2),z.end()); const float mid=z[z.size()/2]; for(Cell& c:cells) { c.low=float(low); c.high=mid; }
        std::vector<Bit> parts; Split(cells,s,7,std::max(.42,s*2.1),parts); Join(parts,s,low,low-.1,std::max(.42,s*2.1),made);
    }
    if(made.size()<=80) break;
    }
    std::sort(made.begin(),made.end(),[](const Cut& a,const Cut& b) { return a.hx*a.hy*(a.high-a.low)>b.hx*b.hy*(b.high-b.low); }); if(made.size()>90) made.resize(90);
    // A roof on posts, a bridge between two towers: open below, but he lands on it.
    if(own || hall) {
        std::vector<uint8_t> done(N,0); std::vector<Cut> decks;
        const auto deck=[&](size_t k) { return !done[k] && high[k]<-1e8f && base[k]>-1e8f && top[k]>base[k]+2.2f; };
        for(size_t k0=0;k0<N;k0++) if(deck(k0)) {
            std::vector<Cell> cells; std::vector<size_t> go{k0}; done[k0]=1; const float seed=top[k0];
            while(!go.empty()) { const size_t k=go.back(); go.pop_back(); const int i=int(k%size_t(W)),j=int(k/size_t(W)); cells.push_back({i+ox,j+oy,0.f,top[k]}); for(const auto& o:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) { const int a=i+o[0],b=j+o[1]; if(a<0 || b<0 || a>=W || b>=H) continue; const size_t q=size_t(b)*size_t(W)+size_t(a); if(deck(q) && std::abs(top[q]-seed)<.4f) { done[q]=1; go.push_back(q); } } }
            if(double(cells.size())*s*s<1.5) continue; std::vector<float> z; for(const Cell& c:cells) z.push_back(c.high); std::nth_element(z.begin(),z.begin()+long(z.size()/2),z.end()); const float mid=z[z.size()/2]; for(Cell& c:cells) { c.low=mid-.3f; c.high=mid; }
            std::vector<Bit> parts; Split(cells,s,6,std::max(.6,s*2.1),parts); Join(parts,s,mid-3.,mid-.3,std::max(.6,s*2.1),decks);
        }
        std::sort(decks.begin(),decks.end(),[](const Cut& a,const Cut& b) { return a.hx*a.hy>b.hx*b.hy; }); if(decks.size()>40) decks.resize(40); made.insert(made.end(),decks.begin(),decks.end());
    }
    if(own || hall) r.rows.insert(r.rows.end(),made.begin(),made.end());
    for(size_t k=0;k<N;k++) if(top[k]>foot+2.8) {
        float now=own?base[k]:-1e9f; for(const Cut& c:r.rows) if(On(c,X(k),Y(k))) now=std::max(now,float(c.high)); for(const Cut& c:own?r.street:old) if(c.low<=r.from && c.high>foot+2.6 && On(c,X(k),Y(k))) now=std::max(now,float(c.high));
        const double a=s*s; r.all+=a; if(was[k]>top[k]+.35f) r.hung+=a; if(was[k]>-1e8f && was[k]<top[k]-.7f) r.open+=a; if(now>top[k]+.35f) r.hangs+=a; if(now>-1e8f && now<top[k]-.7f) r.opens+=a;
    }
    // DAKEN_MEET: how the floor its owner laid lies above the drawn roof.
    if(own && std::getenv("DAKEN_MEET")) for(const Box& b:*own) if(b.top>foot+2.6) { std::vector<float> z; for(size_t k=0;k<N;k++) if(X(k)>b.x0 && X(k)<b.x1 && Y(k)>b.y0 && Y(k)<b.y1 && base[k]<=b.top+.01 && top[k]>-1e8f) z.push_back(top[k]); if(z.size()<20) continue; std::sort(z.begin(),z.end()); const auto at=[&](double q) { return z[size_t(q*double(z.size()-1))]-b.top; }; r.told+="   box "+std::to_string(b.x0)+" "+std::to_string(b.x1)+" "+std::to_string(b.y0)+" "+std::to_string(b.y1)+" top "+std::to_string(b.top)+(b.deck?" deck":"")+": drawn "+std::to_string(at(.1))+" "+std::to_string(at(.5))+" "+std::to_string(at(.9))+" of "+std::to_string(int(double(z.size())*s*s))+" m2\n"; }
    return r;
}
int main(int argc,char** argv)
{
    if(argc<6) return 1; const std::string dir=argv[1]; const auto table=Read(argv[2]); auto own=Own(argv[3]); const char* only=argc>6?argv[6]:nullptr; std::map<std::string,Mesh> all; std::printf("%zu models in the old list, %zu buildings with boxes of their own\n",table.size(),own.size());
    if(FILE* f=std::fopen((dir+"/Mesh.bin").c_str(),"rb")) {
        char name[160]; int n=0,k=0;
        while(std::fread(name,160,1,f)==1 && std::fread(&n,4,1,f)==1 && std::fread(&k,4,1,f)==1) {
            std::vector<float> p(size_t(n)*3); Mesh m; m.tri.resize(size_t(k)); if(std::fread(p.data(),12,size_t(n),f)!=size_t(n) || std::fread(m.tri.data(),4,size_t(k),f)!=size_t(k)) break;
            const std::string path=name,o=path.substr(path.rfind('/')+1); if(!k || !table.count(o) || Has(o,"SM_stone") || Has(o,"SM_tree") || (only && !Has(o,only))) continue;
            for(int i=0;i<n;i++) m.at.push_back({p[size_t(i)*3],p[size_t(i)*3+1],p[size_t(i)*3+2]}); all[o]=std::move(m);
        }
        std::fclose(f);
    }
    std::vector<std::string> names; for(const auto& e:all) names.push_back(e.first); std::vector<Roof> out(names.size()); std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for(int t=0;t<2;t++) crew.emplace_back([&] { for(size_t i;(i=next++)<names.size();) { auto o=own.find(names[i]); bool hall=false; for(const char* h:{"SM_WerfLoods","SM_WerfHal","SM_WerfWindHal","SM_PlekVoorkant","SM_PlekKHoog","SM_StadionTunnel"}) hall|=names[i].rfind(h,0)==0; if(o!=own.end() || hall) out[i]=Make(all[names[i]],table.at(names[i]),o==own.end()?nullptr:&o->second,hall); } }); for(auto& t:crew) t.join();
    // Of a building with boxes of its own everything; of the others only what comes down, and of the great halls also what stands on them.
    FILE* o=std::fopen(argv[4],"wb"); std::string whose,caps; double s[4]={}; int kept=0; size_t rows=0; std::fputs("// Made by Tools/Daken.cpp out of the meshes themselves: do not edit. Roofs as they are drawn. Of every model first the height above which the list of IslandCuts.inl no longer counts, then what comes in its place.\n#ifndef CUT_NAMES\n",o);
    for(size_t i=0;i<names.size();i++) {
        const Roof& r=out[i]; if(r.hung+r.open<3. || r.hangs+r.opens>r.hung+r.open-(own.count(names[i])?2.:6.) || (r.rows.empty() && r.street.empty())) continue; ++kept; rows+=r.rows.size(); s[0]+=r.hung; s[1]+=r.open; s[2]+=r.hangs; s[3]+=r.opens;
        std::printf("%-34s roof %6.0f m2  above the drawn %5.0f -> %4.0f  under it %5.0f -> %4.0f  %zu boxes\n",names[i].c_str(),r.all,r.hung,r.hangs,r.open,r.opens,r.rows.size());
        std::fputs(r.told.c_str(),stdout);
        const double from=r.street.empty()?r.from:-999.; std::vector<Cut> list=r.street; list.insert(list.end(),r.rows.begin(),r.rows.end()); std::fprintf(o,"{0.f,0.f,0.f,0.f,%.2ff,%.2ff,0.f},",from,from); for(const Cut& c:list) std::fprintf(o,"{%.3ff,%.3ff,%.3ff,%.3ff,%.2ff,%.2ff,%.4ff},",c.x,c.y,c.hx,c.hy,c.low,c.high,c.turn); std::fputs("\n",o); whose+="{\""+names[i]+"\","+std::to_string(list.size()+1)+"},\n";
        for(const auto& c:r.caps) { char b[80]; std::snprintf(b,80,"KAP(\"%s\",%d,%.2ff)\n",names[i].c_str()+8,int(c[0]),c[1]); caps+=b; }
    }
    std::fprintf(o,"#else\n%s#endif\n",whose.c_str()); if(FILE* c=std::fopen(argv[5],"wb")) { std::fprintf(c,"// Made by Tools/Daken.cpp: which box of a building (IslandGevelVorm.inl) reaches above its drawn roof, and how high it has to be.\n%s",caps.c_str()); std::fclose(c); } std::fclose(o); std::printf("%d models, %zu boxes: above the drawn %.0f -> %.0f m2, under it %.0f -> %.0f m2\n",kept,rows,s[0],s[2],s[1],s[3]); return 0;
}
