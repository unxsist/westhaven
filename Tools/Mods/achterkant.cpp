// Which faces does an eye look at from behind? stdin: int n, n triangles of 9 floats, int m, m eyes of 3 floats. stdout: n bytes, 1 = seen from behind (six pictures of 1100 x 1100 round every eye).
// c++ -O2 -std=c++20 -o achterkant achterkant.cpp ; used by achterkant.py
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
struct P{double x,y,z;};
static P cross(P a,P b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} static double dot(P a,P b){return a.x*b.x+a.y*b.y+a.z*b.z;} static P sub(P a,P b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
int main(){int n,m;if(fread(&n,4,1,stdin)!=1)return 1;std::vector<float> B(size_t(n)*9);if(fread(B.data(),36,n,stdin)!=size_t(n)||fread(&m,4,1,stdin)!=1)return 1;std::vector<float> E(size_t(m)*3);if(fread(E.data(),12,m,stdin)!=size_t(m))return 1;
 const int S=1100;const double nr=.03;std::vector<unsigned char> out(n);std::vector<float> D(S*S);std::vector<int> Q(S*S);std::vector<bool> behind(n);
 const P f[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}},r[6]={{0,1,0},{0,1,0},{1,0,0},{1,0,0},{0,1,0},{0,1,0}};
 for(int e=0;e<m;e++){P o{E[e*3],E[e*3+1],E[e*3+2]};for(int k=0;k<n;k++){P a{B[k*9],B[k*9+1],B[k*9+2]},b{B[k*9+3],B[k*9+4],B[k*9+5]},c{B[k*9+6],B[k*9+7],B[k*9+8]};behind[k]=dot(cross(sub(b,a),sub(c,a)),sub(a,o))>0;}
  for(int s=0;s<6;s++){P F=f[s],R=r[s],U=cross(F,R);std::fill(D.begin(),D.end(),1e9f);std::fill(Q.begin(),Q.end(),-1);
   for(int k=0;k<n;k++){P w[3];for(int i=0;i<3;i++){P q=sub({B[k*9+i*3],B[k*9+i*3+1],B[k*9+i*3+2]},o);w[i]={dot(q,F),dot(q,R),dot(q,U)};}
    std::vector<P> c;for(int i=0;i<3;i++){P&A=w[i],&C=w[(i+1)%3];if(A.x>nr)c.push_back(A);if((A.x>nr)!=(C.x>nr)){double t=(nr-A.x)/(C.x-A.x);c.push_back({nr,A.y+(C.y-A.y)*t,A.z+(C.z-A.z)*t});}}
    for(size_t j=2;j<c.size();j++){P v[3]={c[0],c[j-1],c[j]};double X[3],Y[3],I[3];for(int i=0;i<3;i++){I[i]=1/v[i].x;X[i]=(v[i].y*I[i]+1)*S/2;Y[i]=(v[i].z*I[i]+1)*S/2;}
     double ar=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(std::fabs(ar)<1e-9)continue;
     int x0=std::max(0.,std::floor(std::min({X[0],X[1],X[2]}))),x1=std::min(S-1.,std::ceil(std::max({X[0],X[1],X[2]}))),y0=std::max(0.,std::floor(std::min({Y[0],Y[1],Y[2]}))),y1=std::min(S-1.,std::ceil(std::max({Y[0],Y[1],Y[2]})));
     for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){double px=x+.5,py=y+.5,b1=((px-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(py-Y[0]))/ar,b2=((X[1]-X[0])*(py-Y[0])-(px-X[0])*(Y[1]-Y[0]))/ar;if(b1<0||b2<0||b1+b2>1)continue;
      float d=float(1/(I[0]+(I[1]-I[0])*b1+(I[2]-I[0])*b2));int&q=Q[y*S+x];float&z=D[y*S+x];if(d<z-1e-4f||(d<z+1e-4f&&q>=0&&behind[q]&&!behind[k])){z=std::min(d,z);q=k;}}}}      // of two sheets on the same spot the one that faces him counts
   for(int q:Q)if(q>=0&&behind[q])out[q]=1;}}
 fwrite(out.data(),1,out.size(),stdout);}
