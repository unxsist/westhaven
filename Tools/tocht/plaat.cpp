// Quick pictures of models on the processor: c++ -std=c++20 -O3 -march=native -ffast-math -pthread Tools/tocht/plaat.cpp -o tmp/plaat ; tmp/plaat <file.tri> <views.txt> <out dir>
// file.tri: triangles of 3 corners of 10 floats (x y z nx ny nz r g b a). views.txt: lines `name ex ey ez tx ty tz fov w h`, `sun dx dy dz power`, `sky power`, `light x y z watt r g b`.
// z-buffer, a map of shadows for the sun, corners darkened from the depth, light of its own (1-a). Faces seen from behind are left out, as in the game.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
struct V { float x,y,z; V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; } V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; } V operator*(float k) const { return {x*k,y*k,z*k}; } };
static float dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; } static V cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; } static V een(V a) { const float l=std::sqrt(dot(a,a)); return l>0?a*(1/l):a; }
struct Hoek { V p,n; float c[4]; }; struct Lamp { V p; float w; V k; }; struct Beeld { std::string naam; V e,t; float fov; int w,h; };
template<class F> void Deel(int n,F f) { std::vector<std::thread> t; const int k=4; for(int i=0;i<k;i++) t.emplace_back([=]{ f(n*i/k,n*(i+1)/k); }); for(auto& x:t) x.join(); }
int main(int argc,char** a)
{
    if(argc<4) return 2; std::ifstream f(a[1],std::ios::binary|std::ios::ate); const size_t n=size_t(f.tellg())/40; f.seekg(0); std::vector<Hoek> h(n); f.read(reinterpret_cast<char*>(h.data()),std::streamsize(n*40)); const int m=int(n/3);
    std::vector<Beeld> b; std::vector<Lamp> l; V zon=een({.4f,.5f,-.8f}); float zk=2.6f,hemel=.6f; std::ifstream v(a[2]); std::string r;
    while(std::getline(v,r)) { std::istringstream s(r); std::string w; s>>w; if(w=="sun") { s>>zon.x>>zon.y>>zon.z>>zk; zon=een(zon); } else if(w=="sky") s>>hemel; else if(w=="light") { Lamp q; s>>q.p.x>>q.p.y>>q.p.z>>q.w>>q.k.x>>q.k.y>>q.k.z; l.push_back(q); } else if(!w.empty()) { Beeld q; q.naam=w; s>>q.e.x>>q.e.y>>q.e.z>>q.t.x>>q.t.y>>q.t.z>>q.fov>>q.w>>q.h; b.push_back(q); } }
    // The shadow map.
    const int S=3072; std::vector<float> sch; V zx=een(cross(zon,std::abs(zon.z)>.9f?V{1,0,0}:V{0,0,1})),zy=cross(zon,zx); float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f; 
    for(const Hoek& q:h) { const float x=dot(q.p,zx),y=dot(q.p,zy); x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); } const float sf=S/std::max(x1-x0,y1-y0)*.999f;
    if(zk>0) { sch.assign(size_t(S)*S,1e9f); std::vector<std::vector<float>> deel(4); (void)deel;
        Deel(S,[&](int r0,int r1){ for(int i=0;i<m;i++) { float X[3],Y[3],D[3]; for(int k=0;k<3;k++) { const V& p=h[size_t(i*3+k)].p; X[k]=(dot(p,zx)-x0)*sf; Y[k]=(dot(p,zy)-y0)*sf; D[k]=dot(p,zon); }
            const float ar=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]); if(std::abs(ar)<1e-9f) continue; const int a0=std::max(0,int(std::min({X[0],X[1],X[2]}))),a1=std::min(S-1,int(std::max({X[0],X[1],X[2]}))+1),b0=std::max(r0,int(std::min({Y[0],Y[1],Y[2]}))),b1=std::min(r1-1,int(std::max({Y[0],Y[1],Y[2]}))+1);
            for(int y=b0;y<=b1;y++) for(int x=a0;x<=a1;x++) { const float px=x+.5f,py=y+.5f,u=((X[1]-px)*(Y[2]-py)-(X[2]-px)*(Y[1]-py))/ar,w=((X[2]-px)*(Y[0]-py)-(X[0]-px)*(Y[2]-py))/ar,q=1-u-w; if(u<0||w<0||q<0) continue; float& d=sch[size_t(y)*S+x]; d=std::min(d,u*D[0]+w*D[1]+q*D[2]); } } }); }
    for(const Beeld& q:b) {
        const int W=q.w*2,H=q.h*2; const V vo=een(q.t-q.e),re=een(cross(vo,{0,0,1})),op=cross(re,vo); const V rr=re*-1.f; const float k=W*.5f/std::tan(q.fov*.00872665f);      // y runs south, so the right hand is the other way round
        std::vector<float> z(size_t(W)*H,1e9f); std::vector<int> wie(size_t(W)*H,-1); std::vector<V> uit(size_t(W)*H); std::vector<float> U(size_t(W)*H),Q(size_t(W)*H);
        Deel(H,[&](int r0,int r1){ for(int i=0;i<m;i++) { V c[8]; int nc=0; V p[3]; for(int j=0;j<3;j++) { const V d=h[size_t(i*3+j)].p-q.e; p[j]={dot(d,rr),dot(d,op),dot(d,vo)}; } (void)c; (void)nc;
            if(p[0].z<.05f||p[1].z<.05f||p[2].z<.05f) continue; float X[3],Y[3],I[3]; for(int j=0;j<3;j++) { I[j]=1/p[j].z; X[j]=W*.5f+p[j].x*k*I[j]; Y[j]=H*.5f-p[j].y*k*I[j]; }
            const float ar=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]); if(ar<1e-9f) continue;
            const int a0=std::max(0,int(std::min({X[0],X[1],X[2]}))),a1=std::min(W-1,int(std::max({X[0],X[1],X[2]}))+1),b0=std::max(r0,int(std::min({Y[0],Y[1],Y[2]}))),b1=std::min(r1-1,int(std::max({Y[0],Y[1],Y[2]}))+1);
            for(int y=b0;y<=b1;y++) for(int x=a0;x<=a1;x++) { const float px=x+.5f,py=y+.5f,u=((X[1]-px)*(Y[2]-py)-(X[2]-px)*(Y[1]-py))/ar,w=((X[2]-px)*(Y[0]-py)-(X[0]-px)*(Y[2]-py))/ar,t=1-u-w; if(u<0||w<0||t<0) continue; const float iz=u*I[0]+w*I[1]+t*I[2],d=1/iz; const size_t o=size_t(y)*W+x; if(d<z[o]) { z[o]=d; wie[o]=i; U[o]=u*I[0]*d; Q[o]=w*I[1]*d; } } } });
        Deel(H,[&](int r0,int r1){ for(int y=r0;y<r1;y++) for(int x=0;x<W;x++) { const size_t o=size_t(y)*W+x; if(wie[o]<0) { uit[o]=V{.42f,.50f,.62f}*hemel; continue; }
            const Hoek *t=&h[size_t(wie[o])*3]; const float u=U[o],w=Q[o],s=1-u-w; const auto M=[&](auto g){ return g(t[0])*u+g(t[1])*w+g(t[2])*s; }; const V p=M([](const Hoek& e){ return e.p; }),nn=een(M([](const Hoek& e){ return e.n; })); const V c={M([](const Hoek& e){ return e.c[0]; }),M([](const Hoek& e){ return e.c[1]; }),M([](const Hoek& e){ return e.c[2]; })}; const float al=M([](const Hoek& e){ return e.c[3]; });
            float dicht=0; int nd=0; const float straal=std::max(4.f,k*1.1f/z[o]); for(int j=0;j<20;j++) { const float ho=j*2.4f+((x*7+y*13)&15)*.4f,rd=straal*(j+1)/20.f; const int xx=x+int(std::cos(ho)*rd),yy=y+int(std::sin(ho)*rd); if(xx<0||yy<0||xx>=W||yy>=H) continue; nd++; const float dz=z[o]-z[size_t(yy)*W+xx]; if(dz>.05f*rd/k*z[o]+.02f && dz<2.5f) dicht+=1; } const float ao=1-.75f*(nd?dicht/nd:0);
            V som=V{.55f,.62f,.75f}*(hemel*(.55f+.45f*nn.z)*ao); const float nl=-dot(nn,zon); if(zk>0 && nl>0) { const float sx=(dot(p,zx)-x0)*sf,sy=(dot(p,zy)-y0)*sf,d=dot(p,zon)-(.8f+1.6f*(1-nl))/sf*2; float li=0; for(int e=-1;e<=1;e++) for(int g=-1;g<=1;g++) { const int X=std::clamp(int(sx)+e,0,S-1),Y=std::clamp(int(sy)+g,0,S-1); li+=d<sch[size_t(Y)*S+X]?1:0; } som=som+V{1,.93f,.82f}*(zk*nl*li/9*.55f); }
            for(const Lamp& q2:l) { const V d=q2.p-p; const float dd=dot(d,d),nd2=std::max(0.f,dot(nn,een(d))); som=som+q2.k*(q2.w*nd2*ao/(12.57f*std::max(1.f,dd))); }
            const float gl=(1-al)*3.2f; uit[o]={c.x*(som.x+gl),c.y*(som.y+gl),c.z*(som.z+gl)}; } });
        std::vector<unsigned char> beeld(size_t(q.w)*q.h*3); const auto T=[](float x){ x*=.85f; x=(x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f); return (unsigned char)(std::pow(std::clamp(x,0.f,1.f),1/2.2f)*255.f); };
        for(int y=0;y<q.h;y++) for(int x=0;x<q.w;x++) { V s{0,0,0}; for(int j=0;j<2;j++) for(int i=0;i<2;i++) { V e=uit[size_t(y*2+j)*W+x*2+i]; e={std::min(e.x,4.f),std::min(e.y,4.f),std::min(e.z,4.f)}; s=s+e*.25f; } unsigned char* o=&beeld[(size_t(y)*q.w+x)*3]; o[0]=T(s.x); o[1]=T(s.y); o[2]=T(s.z); }
        const std::string pad=std::string(a[3])+"/"+q.naam+".ppm"; if(FILE* g=std::fopen(pad.c_str(),"wb")) { std::fprintf(g,"P6\n%d %d\n255\n",q.w,q.h); std::fwrite(beeld.data(),1,beeld.size(),g); std::fclose(g); } std::printf("%s ",q.naam.c_str());
    }
    std::printf("(%d triangles)\n",m);
}
