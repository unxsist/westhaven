// What is solid in and round his house for somebody of eight centimetres: baked from the triangles that are drawn.
//   g++ -O2 -std=c++20 -ISource/Eiland Tools/klein/bak.cpp -o tmp/bak && tmp/bak tmp/huis.bin Source/Eiland/IslandKleinKaart.inl
// In columns of 1/64 metre: the open spaces that can be reached, each from a floor to a ceiling, in steps of 2 mm.
// Whatever cannot be reached is solid. Per tile of one metre, with the coder of IslandKleinKaart.h (the game unpacks a tile when somebody comes near).
#include "IslandKleinKaart.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <vector>
#include <map>
using namespace island::klein;
struct Tri { float v[3][3]; };
int main(int argc,char** argv)
{
    if(argc<3) return 1;
    FILE* f=std::fopen(argv[1],"rb"); if(!f) return 2;
    int head[4]; float box[4]; if(std::fread(head,4,4,f)!=4 || std::fread(box,4,4,f)!=4) return 3;      // triangles, seeds; x0 y0 x1 y1
    std::vector<Tri> tris; tris.resize(size_t(head[0])); if(std::fread(tris.data(),sizeof(Tri),tris.size(),f)!=tris.size()) return 3;
    std::vector<float> seeds; seeds.resize(size_t(head[1])*3); if(std::fread(seeds.data(),12,size_t(head[1]),f)!=size_t(head[1])) return 3;
    std::fclose(f);
    const int TX=int(std::lround(box[2]-box[0])),TY=int(std::lround(box[3]-box[1])),W=TX*Side,H=TY*Side;
    const double X0=box[0],Y0=box[1],C=1./Side;
    // ---- The surfaces, column by column: from a low to a high, in units.
    struct Span { uint16_t lo,hi; };
    std::vector<uint32_t> count(size_t(W)*size_t(H)+1,0);
    std::vector<Span> pool;
    const auto unit=[](double z) { return std::clamp((z-Deep)/Unit,1.,65000.); };
    const auto raster=[&](auto&& put) {
        for(const Tri& t:tris) {
            double lx=1e9,hx=-1e9,ly=1e9,hy=-1e9;
            for(auto& p:t.v) { lx=std::min(lx,double(p[0])); hx=std::max(hx,double(p[0])); ly=std::min(ly,double(p[1])); hy=std::max(hy,double(p[1])); }
            const int i0=std::max(0,int(std::floor((lx-X0)/C))),i1=std::min(W-1,int(std::floor((hx-X0)/C))),j0=std::max(0,int(std::floor((ly-Y0)/C))),j1=std::min(H-1,int(std::floor((hy-Y0)/C)));
            if(i0>i1 || j0>j1) continue;
            const double ax=t.v[1][0]-t.v[0][0],ay=t.v[1][1]-t.v[0][1],az=t.v[1][2]-t.v[0][2],bx=t.v[2][0]-t.v[0][0],by=t.v[2][1]-t.v[0][1],bz=t.v[2][2]-t.v[0][2];
            const double nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx,big=std::sqrt(nx*nx+ny*ny+nz*nz);
            if(big<1e-12) continue;
            const bool flat=std::fabs(nz)>.45*big;
            for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
                // The triangle cut by the square of the column.
                double poly[12][3],next[12][3]; int n=3; for(int k=0;k<3;k++) for(int m=0;m<3;m++) poly[k][m]=t.v[k][m];
                const double cx=X0+i*C,cy=Y0+j*C;
                for(int side=0;side<4 && n;side++) {
                    const int axis=side&1; const double sign=side<2?1.:-1.,at=side==0?cx:side==1?cy:side==2?-(cx+C):-(cy+C); int m=0;
                    for(int k=0;k<n;k++) {
                        const double* a=poly[k]; const double* b=poly[(k+1)%n]; const double da=sign*a[axis]-at,db=sign*b[axis]-at;
                        if(da>=0.) { std::memcpy(next[m++],a,24); }
                        if((da>=0.)!=(db>=0.)) { const double u=da/(da-db); for(int q=0;q<3;q++) next[m][q]=a[q]+(b[q]-a[q])*u; m++; }
                    }
                    n=m; std::memcpy(poly,next,sizeof poly);
                }
                if(n<3) continue;
                double lo=1e9,hi=-1e9; for(int k=0;k<n;k++) { lo=std::min(lo,poly[k][2]); hi=std::max(hi,poly[k][2]); }
                if(flat) { const double z=t.v[0][2]-(nx*(cx+C/2-t.v[0][0])+ny*(cy+C/2-t.v[0][1]))/nz; const double q=std::clamp(z,lo,hi); lo=std::min(q,lo+.002); hi=q; }
                put(size_t(j)*size_t(W)+size_t(i),uint16_t(unit(lo)),uint16_t(std::lround(unit(hi))));
            }
        }
    };
    raster([&](size_t c,uint16_t,uint16_t) { count[c+1]++; });
    for(size_t c=0;c<size_t(W)*size_t(H);c++) count[c+1]+=count[c];
    pool.resize(count.back()); { std::vector<uint32_t> at(count.begin(),count.end()-1); raster([&](size_t c,uint16_t lo,uint16_t hi) { pool[at[c]++]={lo,std::max(lo,hi)}; }); }
    std::printf("columns %d x %d, %zu surfaces\n",W,H,pool.size());
    // ---- The open spaces between them. The ground itself (0) lies below everything: how high it is only the game knows.
    struct Room { uint16_t floor,roof; bool seen; };
    std::vector<uint32_t> first(size_t(W)*size_t(H)+1,0); std::vector<Room> rooms; rooms.reserve(size_t(W)*size_t(H)*2);
    const int least=int(.034/Unit);
    for(size_t c=0;c<size_t(W)*size_t(H);c++) {
        first[c]=uint32_t(rooms.size());
        Span* a=pool.data()+count[c]; Span* b=pool.data()+count[c+1]; std::sort(a,b,[](Span p,Span q) { return p.lo<q.lo; });
        int floor=0;
        for(;a!=b;++a) { if(int(a->lo)-floor>=least) rooms.push_back({uint16_t(floor),a->lo,false}); floor=std::max(floor,int(a->hi)); }
        rooms.push_back({uint16_t(floor),Sky,false});
    }
    first.back()=uint32_t(rooms.size()); pool.clear(); pool.shrink_to_fit();
    // ---- From the seeds on: whoever is thin and can fly comes everywhere that counts.
    std::vector<std::pair<uint32_t,uint32_t>> todo;      // column, room
    for(int s=0;s<head[1];s++) {
        const int i=int((seeds[size_t(s)*3]-X0)/C),j=int((seeds[size_t(s)*3+1]-Y0)/C),z=int(unit(seeds[size_t(s)*3+2])); if(i<0 || j<0 || i>=W || j>=H) continue;
        const size_t c=size_t(j)*size_t(W)+size_t(i); for(uint32_t r=first[c];r<first[c+1];r++) if(rooms[r].floor<=z && rooms[r].roof>=z && !rooms[r].seen) { rooms[r].seen=true; todo.push_back({uint32_t(c),r}); }
    }
    const int through=int(.03/Unit);
    while(!todo.empty()) {
        const auto [c,r]=todo.back(); todo.pop_back(); const int i=int(c%uint32_t(W)),j=int(c/uint32_t(W)); const Room me=rooms[r];
        const int di[4]={1,-1,0,0},dj[4]={0,0,1,-1};
        for(int k=0;k<4;k++) { const int a=i+di[k],b=j+dj[k]; if(a<0 || b<0 || a>=W || b>=H) continue; const size_t o=size_t(b)*size_t(W)+size_t(a);
            for(uint32_t q=first[o];q<first[o+1];q++) if(!rooms[q].seen && std::min(rooms[q].roof,me.roof)-std::max(rooms[q].floor,me.floor)>=through) { rooms[q].seen=true; todo.push_back({uint32_t(o),q}); } }
    }
    size_t kept=0; for(auto& r:rooms) kept+=r.seen; std::printf("open spaces %zu, reached %zu\n",rooms.size(),kept);
    // ---- Packed, tile by tile.
    std::vector<uint32_t> offs; std::vector<uint8_t> bytes; int bare=0; size_t worst=0;
    for(int ty=0;ty<TY;ty++) for(int tx=0;tx<TX;tx++) {
        Tile t; bool plain=true;
        for(int j=0;j<Side;j++) for(int i=0;i<Side;i++) {
            const size_t c=size_t(ty*Side+j)*size_t(W)+size_t(tx*Side+i); t.first[size_t(j*Side+i)]=uint16_t(t.gaps.size());
            for(uint32_t r=first[c];r<first[c+1];r++) if(rooms[r].seen) { t.gaps.push_back({rooms[r].floor,rooms[r].roof}); plain&=rooms[r].floor==0 && rooms[r].roof==Sky; }
            plain&=t.gaps.size()>t.first[size_t(j*Side+i)];
        }
        t.first[size_t(Side*Side)]=uint16_t(t.gaps.size()); worst=std::max(worst,t.gaps.size());
        if(plain) { offs.push_back(0xffffffffu); bare++; continue; }
        offs.push_back(uint32_t(bytes.size())); Pack(t,bytes);
        Tile back; Unpack(bytes.data()+offs.back(),back);
        if(back.first!=t.first || back.gaps.size()!=t.gaps.size() || std::memcmp(back.gaps.data(),t.gaps.data(),t.gaps.size()*sizeof(Gap))) { std::printf("tile %d %d does not come back the same\n",tx,ty); return 4; }
    }
    std::printf("tiles %d x %d, %d bare, %zu bytes, fullest %zu\n",TX,TY,bare,bytes.size(),worst); if(worst>65535) return 5;
    while(bytes.size()%8) bytes.push_back(0);
    f=std::fopen(argv[2],"wb"); if(!f) return 6;
    std::fprintf(f,"// Generated by Tools/klein/bake.py out of the drawn triangles of the house. Do not edit.\nconstexpr int MapW=%d,MapH=%d; constexpr double MapX=%g,MapY=%g;\nconst uint32_t MapAt[]={",TX,TY,X0,Y0);
    for(size_t i=0;i<offs.size();i++) std::fprintf(f,"%s0x%xu,",i%20?"":"\n",offs[i]);
    std::fprintf(f,"\n};\nconst unsigned long long MapBytes[]={");
    for(size_t i=0;i<bytes.size();i+=8) { unsigned long long v; std::memcpy(&v,&bytes[i],8); std::fprintf(f,"%s0x%llxULL,",(i/8)%16?"":"\n",v); }
    std::fprintf(f,"\n};\n"); std::fclose(f); return 0;
}
