// wegen <land.f32> <plan.txt> <IslandFoundRoads.inl> <IslandSites.inl> : finds the country roads over the land, as a road builder would.
// plan.txt:  node <name> <x> <y> [z] [outward heading in degrees]     a place where roads begin; z: fixed height there
//            walls <World.txt> <more>                                what stood on the old island, moved with its site: stay so far away from it
//            block <x> <y> <hx> <hy> <round>                          no road through here (a site, a city), but for the last 60 m at a node
//            road <id> <half> <speed> <gap> <offset> <rank> <from> <to> "<name>"      in this order; the first ones are the main roads
//                 behind the name: via=<node>,<node> (past these; !<node>: an islet, with straight bridges from one to the next), steep=.09 (how steep it may be), tunnel=2 and bridge=2 (how dear those are, 1 is as usual)
//            span <x> <y> <look> <least height> "<name>"               how the bridge that is found nearest to here looks: 0 low bridge, 1 viaduct, 3 rope bridge, 4 hanging bridge, 5 arch, 6 low dam on posts
// What it weighs: length, climbing (dear over 6 %, hardly possible over 9 %), slopes across the road, bends tighter than 60 m, water. A bridge
// or a tunnel is one straight piece of 60 to 420 m (over open water to 1000 m), dearer for each metre, taken only where it saves more. Along a road that is there already
// it goes for a third of the price: so roads come together at forks and nothing runs beside another road.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <queue>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
static int NX=881,NY=725; static double X0=-4400,Y0=-3620,Cell=10.;             // the size of the land: from <land>.maat, or one of the two known ones
constexpr double G=20.; static int W=440,H=362; constexpr int Dirs=16;
static vector<float> land,soft;      // soft: the land without its gullies and ribs: a road cuts through one and fills up the other
static double in(const vector<float>& land,double x,double y){ double u=clamp((x-X0)/Cell,0.,NX-1.001),v=clamp((y-Y0)/Cell,0.,NY-1.001); int i=int(u),j=int(v); double a=u-i,b=v-j; const float*r=&land[j*NX+i]; return (r[0]*(1-a)+r[1]*a)*(1-b)+(r[NX]*(1-a)+r[NX+1]*a)*b; }
static double at(double x,double y){ return in(land,x,y); } static double so(double x,double y){ return in(soft,x,y); }
struct P{double x,y,z=-99;}; struct Node{P p; double yaw=1e9;}; struct Box{double x,y,hx,hy,r;}; struct Want{string id; double half,speed,gap,off; int rank; string a,b,name; vector<string> via; double steep=0,dig=1,span=1;};
static double Dig=1,Over=1,Steep=0;         // of the road that is being looked for: how dear a tunnel and a bridge are, how steep it may be
struct Span{P a,b; int look; double least; int road; string name;};
struct Road{Want w; vector<P> line; vector<Span> spans; bool join0=false,join1=false; double z0=-99,z1=-99;};
static vector<Span> wishes; static vector<Box> boxes; static vector<Road> made; static vector<float> near_;
static vector<uint8_t> solid; static int SW=1760,SH=1450; struct Old{double x,y,hx,hy,r,nx,ny;}; static vector<Old> sites;
static bool blocked(double x,double y){ { int i=int((x-X0)/5),j=int((y-Y0)/5); if(i>=0&&j>=0&&i<SW&&j<SH&&solid[size_t(j)*size_t(SW)+size_t(i)]) return true; } for(auto&b:boxes){ double a=max(0.,abs(x-b.x)-b.hx+b.r),c=max(0.,abs(y-b.y)-b.hy+b.r); if(hypot(a,c)-b.r<0) return true; } return false; }
static double wrap(double a){ while(a>M_PI)a-=2*M_PI; while(a<-M_PI)a+=2*M_PI; return a; }
struct Step{int from; int8_t look;};            // look: -1 road, 0 bridge over water, 1 viaduct, 2 tunnel
static bool find(const Node& A,const Node& B,int rank,vector<pair<P,int>>& out){
    const int N=W*H*Dirs; vector<float> cost(N,1e18f); vector<Step> was(N,{-1,-1}); typedef pair<float,int> Q; priority_queue<Q,vector<Q>,greater<Q>> pq;
    auto cx=[&](double x){return clamp(int((x-X0)/G+.5),0,W-1);}; auto cy=[&](double y){return clamp(int((y-Y0)/G+.5),0,H-1);}; auto px=[&](int i){return X0+i*G;}; auto py=[&](int j){return Y0+j*G;};
    const int bi=cx(B.p.x),bj=cy(B.p.y),ai=cx(A.p.x),aj=cy(A.p.y); auto h0=[&](int i,int j){ return hypot(px(i)-B.p.x,py(j)-B.p.y)*.33; };
    for(int d=0;d<Dirs;d++){ if(A.yaw<1e8 && abs(wrap(d*2*M_PI/Dirs-A.yaw))>.5) continue; int k=(aj*W+ai)*Dirs+d; cost[k]=0; pq.push({float(h0(ai,aj)),k}); }
    const double steep=Steep>0?Steep:rank==1?.09:.075; int goal=-1;
    static int mi[Dirs],mj[Dirs]; for(int d=0;d<Dirs;d++){ double a=d*2*M_PI/Dirs; mi[d]=int(lround(cos(a)*2.24)),mj[d]=int(lround(sin(a)*2.24)); }
    vector<uint8_t> done(N);
    while(!pq.empty()){ auto [f,k]=pq.top(); pq.pop(); if(done[k]) continue; done[k]=1; const int d=k%Dirs,c=k/Dirs,i=c%W,j=c/W; const double x=px(i),y=py(j),z=so(x,y),g=cost[k];
        if(i==bi&&j==bj && (B.yaw>1e8 || abs(wrap(d*2*M_PI/Dirs-B.yaw-M_PI))<.6)){ goal=k; break; }
        auto open=[&](double X,double Y){ return !blocked(X,Y) || hypot(X-A.p.x,Y-A.p.y)<90. || hypot(X-B.p.x,Y-B.p.y)<90.; };
        for(int t=-2;t<=2;t++){ const int e=(d+t+Dirs)%Dirs,a=i+mi[e],b=j+mj[e]; if(a<2||b<2||a>=W-2||b>=H-2) continue; const double X=px(a),Y=py(b),L=hypot(X-x,Y-y),Z=so(X,Y),mx=so((x+X)/2,(y+Y)/2);
            if(at(X,Y)<1.7||at((x+X)/2,(y+Y)/2)<1.7||!open(X,Y)) continue; const double s=abs(Z-z)/L; const double nx=-(Y-y)/L,ny=(X-x)/L; const double side=abs(so(X+nx*14,Y+ny*14)-so(X-nx*14,Y-ny*14))/28.;
            const double turn=abs(t)*2*M_PI/Dirs/L;                        // one over the radius
            double w=1+2.2*s/steep*s/steep+(s>steep?40*(s-steep)/steep:0)+3.2*side*side*4+ (turn>1./75?1.5*(turn*75-1):0)+.25*abs(t); w+=Z<4.?.35:0; w+=.6*max(0.,(abs(mx-(z+Z)/2)-1.5)/4.);
            if(near_[b*W+a]<12.f && near_[j*W+i]<12.f) w*=.34; else if(near_[b*W+a]<70.f && near_[j*W+i]>=12.f && near_[b*W+a]>14.f) w*=1.5;
            const float n=float(g+L*w); const int q=(b*W+a)*Dirs+e; if(n<cost[q]){ cost[q]=n; was[q]={k,-1}; pq.push({float(n+h0(a,b)),q}); } }
        // Straight ahead over a valley or the water, or through the hill.
        { const double a=d*2*M_PI/Dirs,ca=cos(a),sa=sin(a); if(at(x,y)<1.7) continue; double low=0,high=0,wet=0;
          for(int n=3;n<=50;n++){ if((n>21&&n%2) || (n>40&&n%5)) continue; const double L=n*G,X=x+ca*L,Y=y+sa*L; if(X<X0+60||Y<Y0+60||X>X0+(NX-1)*Cell-60||Y>Y0+(NY-1)*Cell-60) break; (void)low;
            const int A2=cx(X),B2=cy(Y); const double Zg=so(px(A2),py(B2)); if(at(px(A2),py(B2))<1.7) continue; if(!open(X,Y)||abs(Zg-z)/L>.06) continue; low=1e9;high=-1e9;wet=0; int over=0,under=0,all=0; double most=0;
            for(double s=G;s<L-1;s+=G/2){ const double g0=at(x+ca*s,y+sa*s),line=z+(Zg-z)*s/L; low=min(low,g0-line); high=max(high,g0-line); most=max(most,-(g0-line)); wet+=g0<0; ++all; over+=g0-line>9; under+=g0-line<-3; }
            int look=-1; double price=0; if(high<3 && under>all*.45 && most<120 && (L<=420 || wet>all*.7)){ look=wet>0?0:1; price=(230+min(L,420.)*(wet>0?5.2:4.6)+max(0.,L-420.)*8.+most*(wet>all*.7?.6:2.2))*Over; } else if(low>-2 && over>all*.6 && high>16 && L>=120){ look=2; price=(420+min(L,400.)*4.6+max(0.,L-400)*3.4)*Dig; }
            if(look<0) continue; const float nn=float(g+price); const int q=(B2*W+A2)*Dirs+d; if(nn<cost[q]){ cost[q]=nn; was[q]={k,int8_t(look)}; pq.push({float(nn+h0(A2,B2)),q}); } } }
    }
    if(goal<0) return false; vector<pair<P,int>> r; for(int k=goal;k>=0;){ const int c=k/Dirs; r.push_back({P{px(c%W),py(c/W)},was[k].look}); k=was[k].from; } reverse(r.begin(),r.end()); r.front().first.x=A.p.x; r.front().first.y=A.p.y; r.back().first.x=B.p.x; r.back().first.y=B.p.y; out=r; printf("   price %.0f\n",cost[goal]); return true; }
static double seg(const P&a,const P&b,double x,double y,double&t){ double dx=b.x-a.x,dy=b.y-a.y; t=clamp(((x-a.x)*dx+(y-a.y)*dy)/max(1e-9,dx*dx+dy*dy),0.,1.); return hypot(x-a.x-dx*t,y-a.y-dy*t); }
int main(int n,char** v){ if(n<5) return 1; { ifstream f(v[4]); string l; while(getline(f,l)){ Old o; char m[40]; if(sscanf(l.c_str(),"{\"%39[^\"]\",%lf,%lf,%lf,%lf,%lf, %lf,%lf",m,&o.x,&o.y,&o.hx,&o.hy,&o.r,&o.nx,&o.ny)==8) sites.push_back(o); } printf("%zu sites\n",sites.size()); } { ifstream f(v[1],ios::binary); f.seekg(0,ios::end); const size_t many=size_t(f.tellg())/4; f.seekg(0);
        string m=v[1]; m=m.substr(0,m.rfind('.'))+".maat"; if(ifstream g(m); g) g>>NX>>NY>>X0>>Y0>>Cell; else if(many==1321u*1001u){ NX=1321; NY=1001; X0=-6600; Y0=-5000; }
        if(many!=size_t(NX)*size_t(NY)){ puts("no land of this size"); return 1; } W=int((NX-1)*Cell/G); H=int((NY-1)*Cell/G); SW=int((NX-1)*Cell/5); SH=int((NY-1)*Cell/5); land.resize(many); near_.assign(size_t(W)*size_t(H),1e9f); solid.assign(size_t(SW)*size_t(SH),0);
        f.read((char*)land.data(),streamsize(land.size()*4)); if(!f) { puts("no land"); return 1; } }
    soft=land; for(auto&q:soft) q=max(q,0.f); for(int t=0;t<3;t++){ auto o=soft; const int B=2; for(int j=0;j<NY;j++) for(int i=0;i<NX;i++){ float a=0; for(int e=-B;e<=B;e++) a+=o[size_t(j*NX+clamp(i+e,0,NX-1))]; soft[size_t(j*NX+i)]=a/(2*B+1); } o=soft; for(int j=0;j<NY;j++) for(int i=0;i<NX;i++){ float a=0; for(int e=-B;e<=B;e++) a+=o[size_t(clamp(j+e,0,NY-1)*NX+i)]; soft[size_t(j*NX+i)]=a/(2*B+1); } }
    map<string,Node> nodes; vector<Want> want; { ifstream f(v[2]); string l; while(getline(f,l)){ istringstream s(l); string k; if(!(s>>k)||k[0]=='#') continue;
        if(k=="node"){ string m; Node q; s>>m>>q.p.x>>q.p.y; double z,a; if(s>>z) q.p.z=z; if(s>>a) q.yaw=a*M_PI/180; nodes[m]=q; } else if(k=="walls"){ string w; double more=8; s>>w>>more; ifstream g(w); string t; while(getline(g,t)) if(t.size()>2 && t[0]=='W'){ double a[6]; if(sscanf(t.c_str()+2,"%lf %lf %lf %lf %lf %lf",a,a+1,a+2,a+3,a+4,a+5)<6 || a[4]<-3 || max(a[2],a[3])<.6) continue;
                for(auto&o:sites) if(abs(a[0]-o.x)<o.hx && abs(a[1]-o.y)<o.hy){ double x=a[0]-o.x+o.nx,y=a[1]-o.y+o.ny; for(int j=int((y-a[3]-more-Y0)/5);j<=int((y+a[3]+more-Y0)/5);j++) for(int i=int((x-a[2]-more-X0)/5);i<=int((x+a[2]+more-X0)/5);i++) if(i>=0&&j>=0&&i<SW&&j<SH) solid[size_t(j)*size_t(SW)+size_t(i)]=1; break; } } }
        else if(k=="span"){ Span q; q.look=0; q.least=0; s>>q.a.x>>q.a.y>>q.look>>q.least; getline(s,q.name); size_t p=q.name.find('"'); if(p!=string::npos) q.name=q.name.substr(p+1,q.name.rfind('"')-p-1); wishes.push_back(q); }
        else if(k=="block"){ Box b{}; s>>b.x>>b.y>>b.hx>>b.hy>>b.r; boxes.push_back(b); }
        else if(k=="road"){ Want w; s>>w.id>>w.half>>w.speed>>w.gap>>w.off>>w.rank>>w.a>>w.b; getline(s,w.name); size_t p=w.name.find('"'); if(p!=string::npos) { string rest=w.name.substr(w.name.rfind('"')+1); w.name=w.name.substr(p+1,w.name.rfind('"')-p-1); istringstream z(rest); string o; while(z>>o){ if(o.rfind("via=",0)==0){ istringstream q(o.substr(4)); string m; while(getline(q,m,',')) w.via.push_back(m); } else if(o.rfind("steep=",0)==0) w.steep=atof(o.c_str()+6); else if(o.rfind("tunnel=",0)==0) w.dig=atof(o.c_str()+7); else if(o.rfind("bridge=",0)==0) w.span=atof(o.c_str()+7); } } want.push_back(w); } } }
    int part=0;
    for(auto&w:want){ if(!nodes.count(w.a)||!nodes.count(w.b)){ printf("no node for %s\n",w.id.c_str()); continue; } vector<pair<P,int>> r; printf("%s: %s - %s\n",w.id.c_str(),w.a.c_str(),w.b.c_str()); Dig=w.dig; Over=w.span; Steep=w.steep;
        // Past the nodes in between. One with a ! before it lies on an islet: straight bridges run from middle to middle of those, and bend on the islet itself.
        bool found=true; { Node from=nodes[w.a]; vector<string> stops=w.via; stops.push_back(w.b); auto put=[&](P p,int look){ r.push_back({p,look}); }; auto heading=[&]{ from.yaw=atan2(r.back().first.y-r[r.size()-2].first.y,r.back().first.x-r[r.size()-2].first.x); };
            for(size_t m=0;m<stops.size() && found;m++){ if(stops[m][0]!='!'){ if(!nodes.count(stops[m])){ printf("no node %s\n",stops[m].c_str()); found=false; break; } vector<pair<P,int>> leg; if(!find(from,nodes[stops[m]],w.rank,leg)){ printf("   NO WAY to %s\n",stops[m].c_str()); found=false; break; }
                    if(!r.empty()) leg.erase(leg.begin()); r.insert(r.end(),leg.begin(),leg.end()); from=nodes[stops[m]]; if(r.size()>1) heading(); continue; }
                vector<P> c{from.p}; size_t e=m; while(e<stops.size() && stops[e][0]=='!'){ if(!nodes.count(stops[e].substr(1))){ printf("no node %s\n",stops[e].c_str()); found=false; break; } c.push_back(nodes[stops[e].substr(1)].p); ++e; } if(!found) break;
                if(r.empty()) put(from.p,-1); const double A0=42; for(size_t k=0;k+1<c.size();k++){ const double L=hypot(c[k+1].x-c[k].x,c[k+1].y-c[k].y),dx=(c[k+1].x-c[k].x)/L,dy=(c[k+1].y-c[k].y)/L; put({c[k].x+dx*A0,c[k].y+dy*A0},-1); put({c[k+1].x-dx*A0,c[k+1].y-dy*A0},0); if(k+2==c.size()) put(c[k+1],-1); }
                from.p=c.back(); heading(); m=e-1; } } if(!found) continue;
        // What runs along a road that is there already falls out; each piece that is left is a road of its own and joins the others.
        vector<char> old(r.size()); vector<P> on(r.size()); for(size_t k=0;k<r.size();k++){ double best=1e9; for(auto&o:made) for(size_t e=0;e+1<o.line.size();e++){ double t,d=seg(o.line[e],o.line[e+1],r[k].first.x,r[k].first.y,t); if(d<best){ best=d; on[k]={o.line[e].x+(o.line[e+1].x-o.line[e].x)*t,o.line[e].y+(o.line[e+1].y-o.line[e].y)*t}; } } old[k]=best<24.; }
        for(size_t k=0;k<r.size();){ if(old[k]){ ++k; continue; } size_t e=k; while(e<r.size() && !old[e]) ++e; Road q; q.w=w; if(part++) {} double len=0; for(size_t m=k+1;m<e;m++) len+=hypot(r[m].first.x-r[m-1].first.x,r[m].first.y-r[m-1].first.y);
            if(e-k<2 || (len<120 && k>0 && e<r.size())) { k=e; continue; }
            if(k>0){ q.line.push_back(on[k-1]); q.join0=true; } else q.z0=nodes[w.a].p.z; for(size_t m=k;m<e;m++){ q.line.push_back(r[m].first); if(r[m].second>=0 && q.line.size()>1){ Span s; s.a=q.line[q.line.size()-2]; s.b=q.line.back(); s.look=r[m].second; s.least=s.look==0?8.2:0.;       // the plan may say otherwise (word: span)
                q.spans.push_back(s); } }
            if(e<r.size()){ q.line.push_back(on[e]); q.join1=true; } else q.z1=nodes[w.b].p.z;
            int same=0; for(auto&o:made) same+=o.w.id==w.id || o.w.id.rfind(w.id+"-",0)==0; if(same) q.w.id=w.id+"-"+to_string(same+1); made.push_back(q); k=e; }
        for(int j=0;j<H;j++) for(int i=0;i<W;i++){ double x=X0+i*G,y=Y0+j*G,best=near_[j*W+i]; for(size_t e=0;e<r.size();e++) if(e){ double t; if(abs(r[e].first.x-x)<520 && abs(r[e].first.y-y)<520) best=min(best,seg(r[e-1].first,r[e].first,x,y,t)); } near_[j*W+i]=float(best); } }
    // How a bridge looks and what it is called stands in the plan: the bridge nearest to the point.
    for(auto&w:wishes){ Span* best=nullptr; double least=260; for(auto&q:made) for(auto&s:q.spans) if(const double d=hypot((s.a.x+s.b.x)/2-w.a.x,(s.a.y+s.b.y)/2-w.a.y);d<least){ least=d; best=&s; } if(!best){ printf("no bridge near %.0f %.0f for %s\n",w.a.x,w.a.y,w.name.c_str()); continue; } best->look=w.look; if(w.least>0) best->least=w.least; best->name=w.name; }
    FILE* f=fopen(v[3],"w"); fprintf(f,"// Found by Tools/land/wegen.cpp: do not edit, change the plan and find them again.\ninline std::vector<Route> Routes()\n{\n    return {\n"); int spans=0; double km=0;
    for(auto&q:made){ // take the corners off, keep the ends and what hangs in the air
        vector<P> l=q.line; vector<char> fast(l.size()); fast.front()=fast.back()=1; for(size_t k=0;k<l.size();k++) for(auto&s:q.spans) if(hypot(l[k].x-s.a.x,l[k].y-s.a.y)<1||hypot(l[k].x-s.b.x,l[k].y-s.b.y)<1) fast[k]=1;
        for(int t=0;t<14;t++){ auto o=l; for(size_t k=1;k+1<l.size();k++) if(!fast[k]){ l[k].x=o[k].x*.5+(o[k-1].x+o[k+1].x)*.25; l[k].y=o[k].y*.5+(o[k-1].y+o[k+1].y)*.25; } }
        vector<P> keep; double run=0; for(size_t k=0;k<l.size();k++){ if(k) run+=hypot(l[k].x-l[k-1].x,l[k].y-l[k-1].y),km+=hypot(l[k].x-l[k-1].x,l[k].y-l[k-1].y)/1000; if(fast[k]||run>=74){ if(k+1==l.size() && keep.size()>1 && run<30) keep.pop_back(); keep.push_back(l[k]); run=0; } }
        fprintf(f,"    {\"%s\",\"%s\",%g,%g,%g,%g,%d,false,{",q.w.id.c_str(),q.w.name.c_str(),q.w.half,q.w.speed,q.w.gap,q.w.off,q.w.rank); for(size_t k=0;k<keep.size();k++){ string z="Free"; char b[32]; if(k==0){ if(q.join0) z="Join"; else if(q.z0>-90){ snprintf(b,32,"%g",q.z0); z=b; } } if(k+1==keep.size()){ if(q.join1) z="Join"; else if(q.z1>-90){ snprintf(b,32,"%g",q.z1); z=b; } } fprintf(f,"%s{%.0f,%.0f,%s}",k?",":"",keep[k].x,keep[k].y,z.c_str()); } fprintf(f,"}},\n"); spans+=int(q.spans.size()); }
    fprintf(f,"    };\n}\nconstexpr std::array<Spanning,%d> Decks{{\n",spans); static const char* names[7]={"Brug","Viaduct","Tunnel","Touwbrug","Hangbrug","Boogbrug","Dam"}; int num=0; for(auto&q:made) for(auto&s:q.spans) fprintf(f,"    {\"%s\",%.0f,%.0f,%.0f,%.0f,%g,\"%s\",%d},\n",q.w.id.c_str(),s.a.x,s.a.y,s.b.x,s.b.y,s.least,s.name.empty()?(string(names[s.look])+" "+to_string(++num)).c_str():s.name.c_str(),s.look); fprintf(f,"}};\n"); fclose(f);
    printf("%zu roads, %.1f km, %d bridges and tunnels\n",made.size(),km,spans); for(auto&q:made) for(auto&s:q.spans) printf("  %s look %d %.0f m at %.0f %.0f %s\n",q.w.id.c_str(),s.look,hypot(s.a.x-s.b.x,s.a.y-s.b.y),(s.a.x+s.b.x)/2,(s.a.y+s.b.y)/2,s.name.c_str()); }
