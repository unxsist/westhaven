// bekijk <out.ppm> <cell> <cols> <elevation deg> <azimuth deg> <ground r,g,b> <file.tri>... : models as a sheet, each beside a boy of 1.25 m. A plain z-buffer with
// one shadow map: a second for a sheet, no Blender, no card. A .tri file: int32 triangles, then for each corner 11 floats: x y z nx ny nz r g b shade leaf(1)/wood(0).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
struct V{float x,y,z;}; static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};} static V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} static V unit(V a){float l=std::sqrt(dot(a,a));return l>1e-12f?a*(1/l):V{0,0,1};}
struct C{V p,n,c;float a,leaf;}; using Mesh=std::vector<C>;
static void quad(Mesh& m,V a,V b,V c,V d,V n,V col){ C q[4]={{a,n,col,1,0},{b,n,col,1,0},{c,n,col,1,0},{d,n,col,1,0}}; for(int i:{0,1,2,0,2,3}) m.push_back(q[i]); }
static void tube(Mesh& m,V at,float r0,float r1,float h,V col){ for(int i=0;i<16;i++){ float a=i*.3927f,b=(i+1)*.3927f; V u{std::cos(a),std::sin(a),0},w{std::cos(b),std::sin(b),0}; V p=at+u*r0,q=at+w*r0,s=at+w*r1+V{0,0,h},t=at+u*r1+V{0,0,h}; C x[4]={{p,u,col,1,0},{q,w,col,1,0},{s,w,col,1,0},{t,u,col,1,0}}; for(int k:{0,1,2,0,2,3}) m.push_back(x[k]); C y[3]={{at+V{0,0,h},{0,0,1},col,1,0},x[3],x[2]}; y[1].n=y[2].n={0,0,1}; for(auto& k:y) m.push_back(k);} }
int main(int n,char** a){
  const std::string out=a[1]; const int cell=atoi(a[2]),cols=atoi(a[3]); const float el=atof(a[4])*.0174533f,az=atof(a[5])*.0174533f; V gc; sscanf(a[6],"%f,%f,%f",&gc.x,&gc.y,&gc.z); std::vector<std::string> f(a+7,a+n); const int rows=(int(f.size())+cols-1)/cols,W=cell*cols,H=cell*rows; std::vector<uint8_t> im(size_t(W)*H*3,255); std::atomic<int> next{0};
  auto work=[&]{ for(int k;(k=next++)<int(f.size());){ FILE* h=fopen(f[k].c_str(),"rb"); if(!h){fprintf(stderr,"missing %s\n",f[k].c_str());continue;} int32_t t=0; if(fread(&t,4,1,h)!=1) t=0; std::vector<float> d(size_t(t)*33); if(fread(d.data(),4,d.size(),h)!=d.size()) fprintf(stderr,"short %s\n",f[k].c_str()); fclose(h);
    Mesh m; m.reserve(size_t(t)*3+2000); float wide=.3f,high=.1f; for(int i=0;i<t*3;i++){ const float* q=&d[size_t(i)*11]; m.push_back({{q[0],q[1],q[2]},{q[3],q[4],q[5]},{q[6],q[7],q[8]},q[9],q[10]}); wide=std::max({wide,std::abs(q[0]),std::abs(q[1])}); high=std::max(high,q[2]); }
    const float bx=-(wide+.45f+.05f*wide); const V side{std::cos(az),std::sin(az),0}; V foot=side*bx; tube(m,foot,.13f,.15f,.62f,{.05f,.12f,.35f}); tube(m,foot+V{0,0,.62f},.18f,.20f,.38f,{.6f,.03f,.03f}); tube(m,foot+V{0,0,1.0f},.12f,.13f,.25f,{.42f,.24f,.16f});
    const float g=wide*7+14; for(int j=0;j<60;j++) for(int i=0;i<60;i++){ float x=-g+i*g/30,y=-g+j*g/30,e=g/30; quad(m,{x,y,0},{x+e,y,0},{x+e,y+e,0},{x,y+e,0},{0,0,1},gc); }
    const V look=unit(V{-std::sin(az)*std::cos(el),std::cos(az)*std::cos(el),-std::sin(el)}); const V right=side,up=unit(cross(right,look)); const float half=std::max({(wide*2+1.1f)/2,high/2+.15f,.7f}); const V mid=side*(-.28f)+V{0,0,high*.48f}; const float dist=half*3.4f; const V eye=mid-look*dist; const float f_=dist/half*.95f;
    const V sun=unit({-.52f,-.62f,.72f}),s1=unit(cross({0,0,1},sun)),s2=cross(sun,s1); const int M=1400; std::vector<float> sm(size_t(M)*M,-1e9f); const float R=std::max(wide*1.5f,high*.9f)+1.f; const V sc{0,0,high*.4f};
    auto S=[&](V p){V q=p-sc;return V{(dot(q,s1)/R*.5f+.5f)*M,(dot(q,s2)/R*.5f+.5f)*M,dot(q,sun)};};
    auto raster=[](V p,V q,V r,int w,int hh,auto put){ int x0=std::max(0,int(std::floor(std::min({p.x,q.x,r.x})))),x1=std::min(w-1,int(std::ceil(std::max({p.x,q.x,r.x})))),y0=std::max(0,int(std::floor(std::min({p.y,q.y,r.y})))),y1=std::min(hh-1,int(std::ceil(std::max({p.y,q.y,r.y})))); float ar=(q.x-p.x)*(r.y-p.y)-(q.y-p.y)*(r.x-p.x); if(std::abs(ar)<1e-9f) return; for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++){ float X=x+.5f,Y=y+.5f; float u=((q.x-X)*(r.y-Y)-(q.y-Y)*(r.x-X))/ar,v=((r.x-X)*(p.y-Y)-(r.y-Y)*(p.x-X))/ar,w_=1-u-v; if(u>=-1e-4f&&v>=-1e-4f&&w_>=-1e-4f) put(x,y,u,v,w_);} };
    for(size_t i=0;i+2<m.size();i+=3){ V p=S(m[i].p),q=S(m[i+1].p),r=S(m[i+2].p); raster(p,q,r,M,M,[&](int x,int y,float u,float v,float w){ float z=p.z*u+q.z*v+r.z*w; float& o=sm[size_t(y)*M+x]; if(z>o)o=z; }); }
    const int N=cell*2; std::vector<float> zb(size_t(N)*N,1e9f); std::vector<V> cb(size_t(N)*N); for(int y=0;y<N;y++) for(int x=0;x<N;x++){ float s=float(y)/N; cb[size_t(y)*N+x]={.42f+.30f*s,.62f+.20f*s,.92f+.04f*s}; }
    auto P=[&](V p){V q=p-eye;float z=dot(q,look);z=std::max(z,.05f);return V{(dot(q,right)*f_/z*.5f+.5f)*N,(.5f-dot(q,up)*f_/z*.5f)*N,z};};
    for(size_t i=0;i+2<m.size();i+=3){ const C &A=m[i],&B=m[i+1],&D=m[i+2]; V p=P(A.p),q=P(B.p),r=P(D.p); if(p.z<=.06f||q.z<=.06f||r.z<=.06f) continue; V fn=cross(B.p-A.p,D.p-A.p);
      raster(p,q,r,N,N,[&](int x,int y,float u,float v,float w){ float iz=u/p.z+v/q.z+w/r.z,z=1/iz; float& o=zb[size_t(y)*N+x]; if(z>=o) return; o=z; u=u/p.z*z;v=v/q.z*z;w=w/r.z*z; V nn=unit(A.n*u+B.n*v+D.n*w); V at=A.p*u+B.p*v+D.p*w; if(A.leaf<.5f && dot(nn,look)>0.2f && dot(fn,look)>0) nn=nn*-1.f; V c=A.c*u+B.c*v+D.c*w; float sh=A.a*u+B.a*v+D.a*w; V l=S(at+nn*(.015f+.005f*R)); int lit=0; for(int j=0;j<4;j++){ int X=int(l.x+(j&1?.9f:-.9f)),Y=int(l.y+(j&2?.9f:-.9f)); lit+=X<0||Y<0||X>=M||Y>=M||sm[size_t(Y)*M+X]<l.z+.03f+.0045f*R; }
        float nd=dot(nn,sun),L=lit*.25f; float dif=std::max(0.f,nd)*L; float thr=A.leaf>.5f?std::max(0.f,-nd)*.45f*L+.10f*L:0; float amb=(.50f+.28f*nn.z)*(.35f+.65f*sh); V k{c.x*(dif*2.1f+amb*.52f)+c.x*thr*1.4f,c.y*(dif*1.95f+amb*.62f)+c.y*thr*1.5f,c.z*(dif*1.65f+amb*.80f)+c.z*thr*.7f}; float fg=1-std::exp(-std::max(0.f,z-dist*1.6f)/(dist*3)); k=k*(1-fg)+V{.72f,.82f,.96f}*fg; cb[size_t(y)*N+x]=k; }); }
    const int ox=(k%cols)*cell,oy=(k/cols)*cell; auto g8=[](float v){v=v/(1+v*.18f);v=std::clamp(v,0.f,1.f);return uint8_t(255*std::pow(v,1/2.2f)+.5f);};
    for(int y=0;y<cell;y++) for(int x=0;x<cell;x++){ V s{0,0,0}; for(int j=0;j<4;j++){ V q=cb[size_t(y*2+(j>>1))*N+x*2+(j&1)]; s=s+V{std::min(q.x,1.4f),std::min(q.y,1.4f),std::min(q.z,1.4f)}*.25f; } uint8_t* o=&im[(size_t(oy+y)*W+ox+x)*3]; o[0]=g8(s.x);o[1]=g8(s.y);o[2]=g8(s.z); } } };
  std::thread t1(work),t2(work); t1.join(); t2.join(); FILE* o=fopen(out.c_str(),"wb"); fprintf(o,"P6\n%d %d\n255\n",W,H); fwrite(im.data(),1,im.size(),o); fclose(o); }
