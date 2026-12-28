// The fair for two, without an engine: two whole games over a line that is late and loses packets. Do they sit beside each other, does the
// ride wait for whoever comes running, is it the same ride at the same moment on both screens, do they feel each other's bumps, and does
// nobody spoil it for the other by walking away? With words only those parts: together0..2 waits bumps0..2 leader again nonsense robots0..3
#include "SpelYard.h"
struct Spot { double at,x,y,z; };
static double Apart(const Perched& a,const Perched& b) { return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); }
static bool Same(Yard& w) { const Park &a=w.F(0),&b=w.F(1); return a.on!=Park::None && a.on==b.on && (!Park::Trains(a.on) || a.train==b.train); }

// Both in every ride, whichever of them is first; over three lines.
static void Together(int n)
{
    Where1="together"; double all=0.;
    for(int r=1;r<Park::Rides;r++) for(int first=0;first<2;first++) {
        const auto ride=Park::Ride(r); const char* name=Park::Name(ride); Where1=name; Yard w(2,Lines[n],uint32_t(r*2+first+n*50)); const int other=1-first;
        w.Run(4.); Check(w.G(0).words.on && w.G(1).words.on,"they are on the same island");
        // They come to it together: it stops for them, one gets in, and the other a moment later.
        const auto hold=[&](int i) { w.kids[size_t(i)]->does=[&w,i,ride](Yard::Kid& k,double) { if(k.g->fair.on==Park::None) w.Put(i,ride); }; };
        hold(first); hold(other); w.Run(.5); const bool ready=w.Until(70.,[&] { return w.F(first).Near(w.G(first))==ride && w.F(first).Rests(ride); }); Check(ready,"it stops for them");
        w.Press(first); Check(w.F(first).on==ride,"the first is in"); w.Run(2.); Check(!Park::Trains(ride) || Same(w) || w.F(first).on==ride,"it waits");
        if(ride!=Park::Bumpers) Check(!w.F(first).berths[Park::Dock(ride,w.F(first).train)].away,"it does not go without his friend");
        double got=0.; for(;got<20. && w.F(other).on!=ride;got+=.53) { w.Press(other); w.Run(.5); } Check(got<3.,"the second is in soon",got); w.Run(.6);
        Check(Same(w),"they are in the same one"); if(!Same(w)) continue;
        const Perched a0=w.F(0).Seat(),b0=w.F(0).Place(ride,w.F(0).MatePlace(w.Slot(1))); const double beside=Apart(a0,b0);
        if(ride!=Park::Bumpers) { Check(beside>.3 && beside<3.6,"and beside each other",beside); Check(w.F(0).Buddy()==w.Slot(1) && w.F(1).Buddy()==w.Slot(0),"they know who sits there"); }
        // Where the one is on his own screen, and where the other sees him at that moment.
        std::vector<Spot> own[2],seen[2]; double shake[2]={}; double last[2]={-1.,-1.};
        w.each=[&] { for(int i=0;i<2;i++) { const Park& f=w.F(i); const double t=w.G(i).words.clock; if(t==last[i] || !Same(w)) continue; last[i]=t; const Perched a=f.Seat(),b=f.Place(f.on,f.MatePlace(w.Slot(1-i))); own[i].push_back({t,a.x,a.y,a.z}); seen[1-i].push_back({t,b.x,b.y,b.z}); } };
        if(ride==Park::Bumpers) for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[i](Yard::Kid& k,double t) { k.c.go=1.; k.c.steer=std::sin(t*.9+i*2.)>.2?1.:std::sin(t*.9+i*2.)<-.4?-1.:0.; };
        const double lasts=ride==Park::Draak?75.:ride==Park::Logs?55.:ride==Park::Tower?40.:45.; w.Run(lasts); w.each={};
        double worst=0.,sum=0.; int count=0; double worstAt=0.;
        for(int i=0;i<2;i++) { size_t j=0; for(const Spot& s:own[i]) { if(s.at<own[i][0].at+2.) continue; while(j+1<seen[i].size() && seen[i][j+1].at<s.at) j++; if(j+1>=seen[i].size()) break; const Spot &a=seen[i][j],&b=seen[i][j+1]; if(b.at-a.at>.1) continue; const double k=(s.at-a.at)/std::max(1e-6,b.at-a.at),d=std::sqrt(std::pow(a.x+(b.x-a.x)*k-s.x,2)+std::pow(a.y+(b.y-a.y)*k-s.y,2)+std::pow(a.z+(b.z-a.z)*k-s.z,2)); if(d>worst) { worst=d; worstAt=s.at-own[i][0].at; } sum+=d; count++; } }
        // How evenly does it go for the one who follows: the change of speed from picture to picture, against the one who decides.
        for(int i=0;i<2;i++) for(size_t k=2;k<own[i].size();k++) { const Spot &a=own[i][k-2],&b=own[i][k-1],&c=own[i][k]; if(b.at-a.at<.004 || c.at-b.at<.004 || c.at-a.at>.06) continue; shake[i]=std::max(shake[i],std::sqrt(std::pow((c.x-b.x)/(c.at-b.at)-(b.x-a.x)/(b.at-a.at),2)+std::pow((c.y-b.y)/(c.at-b.at)-(b.y-a.y)/(b.at-a.at),2)+std::pow((c.z-b.z)/(c.at-b.at)-(b.z-a.z)/(b.at-a.at),2))); }
        Check(count>500,"they were seen",count); const double mean=sum/std::max(1,count); all=std::max(all,mean);
        std::printf("%-12s %d first, %3.0f ms: %.2f m beside each other; seen at most %.2f m from where he is (after %.0f s), on average %.3f m; change of speed in a picture %.2f and %.2f m/s; second in after %.1f s\n",name,first,Lines[n].delay*1000.,beside,worst,worstAt,mean,shake[0],shake[1],got);
        // Beside each other they are always exactly: this is the place in the world, and at thirty metres a second a hundredth of a second is .3 m.
        double pace=0.,most=0.; long steps=0; for(int i=0;i<2;i++) for(size_t k=1;k<own[i].size();k++) { const Spot &a=own[i][k-1],&b=own[i][k]; if(b.at-a.at<.004 || b.at-a.at>.06) continue; const double v=std::sqrt((b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y)+(b.z-a.z)*(b.z-a.z))/(b.at-a.at); pace+=v; most=std::max(most,v); steps++; } pace/=double(std::max(1l,steps));
        const double lag=Lines[n].delay; std::printf("             %.1f m/s on average, %.1f at most: seen %.3f s off\n",pace,most,mean/std::max(.3,pace));
        if(ride==Park::Bumpers) { Check(mean<.3+lag*2.,"each sees the other where he is",mean); Check(worst<2.2,"always",worst,worstAt); }
        else { Check(mean<.04+pace*(.024+lag*.17),"each sees the other where he is",mean,pace); Check(worst<.35+most*(.05+lag*.4),"always",worst,worstAt); }
        // Both arms up.
        if(ride!=Park::Bumpers && Same(w)) { const int was0=w.F(0).togethers,was1=w.F(1).togethers; for(int i=0;i<2;i++) w.F(i).cheer=1.8; w.Run(.6); Check(w.F(0).togethers==was0+1 && w.F(1).togethers==was1+1,"arms up together, once",w.F(0).togethers-was0,w.F(1).togethers-was1); }
        // The second gets out halfway; it goes on for the first.
        for(int i=0;i<2;i++) { w.kids[size_t(i)]->does={}; w.kids[size_t(i)]->c=Control(); }
        const bool out=w.Until(100.,[&] { if(w.F(other).on!=Park::None && (!Park::Trains(ride) || w.F(other).Asks())) w.kids[size_t(other)]->c.use=true; return w.F(other).on==Park::None; }); Check(out,"he can get out"); w.Run(1.2);
        if(!Park::Trains(ride)) Check(w.F(first).on==ride,"and his friend rides on"); Check(!w.F(first).With(ride),"alone"); Check(w.G(other).Player().z<60. && std::isfinite(w.G(other).Player().x),"he is somewhere");
        // The first wants out as well.
        const bool both=w.Until(100.,[&] { if(w.F(first).on!=Park::None && !w.F(first).leaving && (!Park::Trains(ride) || w.F(first).Asks())) w.kids[size_t(first)]->c.use=true; return w.F(first).on==Park::None; }); Check(both,"and so can the first");
    }
    std::printf("together %d: on average at most %.3f m apart\n",n,all);
}

// Who comes running is waited for; who only stands there is not.
static void Waits()
{
    Where1="waits";
    for(const auto ride:{Park::Swings,Park::Tower,Park::Ship,Park::Wheel,Park::Horses}) for(int how=0;how<3;how++) for(int first=0;first<2;first++) {
        Where1=Park::Name(ride); Yard w(2,Lines[1],uint32_t(how*9+ride)); const int other=1-first; w.Run(4.); const Pose gate=w.F(first).Gate(ride);
        w.kids[size_t(first)]->does=[&w,first,ride](Yard::Kid& k,double) { if(k.g->fair.on==Park::None) w.Put(first,ride); };
        // He stands thirty metres off, on the open side, and runs; or stays there; or hangs about close by.
        const double off=how==2?7.:30.; const double x=gate.x-off*std::cos(gate.yaw),y=gate.y-off*std::sin(gate.yaw); w.Stand(other,x,y,gate.yaw);
        w.Until(60.,[&] { return w.F(first).Rests(ride) && w.F(first).Near(w.G(first))==ride; }); w.Stand(other,x,y,gate.yaw); w.Run(.5); w.Press(first); const double t0=w.now;
        if(how==0) w.kids[size_t(other)]->does=[gate](Yard::Kid& k,double) { const Pose& p=k.g->Player(); const double d=std::hypot(gate.x-p.x,gate.y-p.y); k.c.viewYaw=std::atan2(gate.y-p.y,gate.x-p.x); k.c.go=d>1.?1.:0.; k.c.boost=true; if(k.g->fair.on==Park::None && k.g->fair.Near(*k.g)!=Park::None) k.c.use=true; };
        const auto away=[&] { return w.F(first).berths[Park::Dock(ride,0)].away; };
        if(how==0) { const bool in=w.Until(8.5,[&] { return w.F(other).on==ride; }); Check(in,"he makes it",w.now-t0); Check(!away() || w.F(first).Buddy()>=0,"and it waited for him"); w.Run(3.); Check(away(),"then it goes"); if(in) Check(w.F(first).Buddy()==w.Slot(other),"with both"); std::printf("%-12s waits for the runner: in after %.1f s\n",Where1,w.now-t0-3.); }
        else { const bool gone=w.Until(12.,away); const double t=w.now-t0; Check(gone && (how==1?t<3.:t<9.),how==1?"it does not wait for who stays away":"and not for ever",t); if(how==2) Check(t>6.,"but it does wait a while",t); }
    }
}

// After each other over the floor, and against each other: whoever hits feels it at once, and so does the other one, once.
static void Bumps(int n)
{
    Where1="bumps"; Yard w(2,Lines[n],uint32_t(300+n)); w.Run(4.); for(int i=0;i<2;i++) { w.Put(i,Park::Bumpers); w.Run(.1); w.Press(i); w.Run(.5); }
    Check(Same(w) && w.F(0).seat!=w.F(1).seat,"each in a car of his own"); if(!Same(w)) return;
    const int car[2]={w.F(0).seat,w.F(1).seat}; std::vector<double> felt[2]; int had[2]={w.F(0).bops,w.F(1).bops}; double off=0.; long seen=0; double worst=0.; double hits=0.,late=0.;
    const auto chase=[&](int i,bool drives) { w.kids[size_t(i)]->does=[&w,&car,i,drives](Yard::Kid& k,double) { if(!drives) { k.c=Control(); return; } const Bumper &me=k.g->fair.cars[size_t(car[i])],&he=k.g->fair.cars[size_t(car[1-i])]; const double a=std::remainder(std::atan2(he.y-me.y,he.x-me.x)-me.yaw,6.2831853); k.c.go=std::abs(a)<1.2?1.:std::abs(a)<2.2?.45:0.; k.c.brake=k.c.go>0.?0.:1.; k.c.steer=std::clamp(a*1.6,-1.,1.); (void)w; }; };
    w.each=[&] { for(int i=0;i<2;i++) if(w.F(i).bops!=had[i]) { had[i]=w.F(i).bops; felt[i].push_back(w.now); }
        for(int i=0;i<2;i++) { const Bumper &own=w.F(i).cars[size_t(car[i])],&his=w.F(1-i).cars[size_t(car[i])]; const double d=std::hypot(own.x-his.x,own.y-his.y); off+=d; seen++; worst=std::max(worst,d); for(const Bumper& b:w.F(i).cars) Check(std::abs(b.x-Park::RinkX)<Park::RinkL && std::abs(b.y-Park::RinkY)<Park::RinkW && std::isfinite(b.yaw+b.vx+b.vy+b.spin),"on the floor",b.x,b.y); } };
    chase(0,true); chase(1,true); w.Run(60.); int alone=0; double slow=0.; for(int i=0;i<2;i++) for(double t:felt[i]) { double best=9.; for(double u:felt[1-i]) best=std::min(best,std::abs(u-t)); if(best>.6) alone++; else slow=std::max(slow,best); }
    const int all=int(felt[0].size()+felt[1].size()); Check(felt[0].size()>12 && felt[1].size()>12,"they hit each other",double(felt[0].size()),double(felt[1].size())); Check(alone<=all/8,"what one feels the other feels",alone,all);
    // One of them stands still: when he is hit, he goes. Not when he is pushed against the edge he stands at already: there is nowhere to go.
    const int runs=6; int pushed=0,bumped=0; for(int n2=0;n2<runs;n2++) { const int r=n2%2; chase(r,true); chase(1-r,false); w.Run(1.); felt[0].clear(); felt[1].clear(); std::vector<std::array<double,3>> pace; const auto was=w.each; w.each=[&] { was(); const Bumper& b=w.F(1-r).cars[size_t(car[1-r])]; const Bumper& o=w.F(1-r).cars[size_t(car[r])]; const double far=std::max(.1,std::hypot(b.x-o.x,b.y-o.y)); pace.push_back({w.now,std::hypot(b.vx,b.vy),double(std::abs(b.x+(b.x-o.x)/far*.5-Park::RinkX)>Park::RinkL-.95 || std::abs(b.y+(b.y-o.y)/far*.5-Park::RinkY)>Park::RinkW-.95)}); }; w.Run(28.); w.each=was; for(double t:felt[r]) { double before=0.,after=0.,edge=0.; for(const auto& q:pace) { if(q[0]>t-.15 && q[0]<t-.02) { before=std::max(before,q[1]); edge=std::max(edge,q[2]); } if(q[0]>t && q[0]<t+.2+Lines[n].delay*2.) after=std::max(after,q[1]); } if(before<.5 && !edge) { bumped++; pushed+=after>.5; hits+=after; late++; if(after<=.5) { const Bumper &m=w.F(1-r).cars[size_t(car[1-r])],&h=w.F(1-r).cars[size_t(car[r])]; std::printf("  not at %.2f: %.2f before, %.2f after; he stands at %.2f %.2f, the other %.2f %.2f\n",t,before,after,m.x-Park::RinkX,m.y-Park::RinkY,h.x-Park::RinkX,h.y-Park::RinkY); } } } }
    Check(bumped>1 && pushed*5>=bumped*3,"whoever is hit flies off",pushed,bumped);
    std::printf("bumps %d (%3.0f ms): %d together in a minute, felt by one alone %d, at most %.2f s apart; his car seen %.2f m off on average, %.2f at worst; hit while standing %d of %d, %.1f m/s\n",n,Lines[n].delay*1000.,all/2,alone,slow,off/double(std::max(1l,seen)),worst,pushed,bumped,hits/std::max(1.,late));
    Check(off/double(std::max(1l,seen))<.35,"each car is where he sees it",off/double(std::max(1l,seen)));
}

// Whoever decides goes home, looks at a menu, comes back: nothing jumps for the one who stays.
static void Leader()
{
    for(const auto ride:{Park::Wheel,Park::Swings,Park::Ship,Park::Draak,Park::Horses,Park::Tower}) for(int how=0;how<2;how++) {
        Where1=Park::Name(ride); Yard w(2,Lines[1],uint32_t(700+ride*2+how)); for(int i=0;i<2;i++) w.Put(i,ride); w.Run(4.);      // the fair is an island of its own now: from his house nobody runs it
        const int lead=w.F(0).leads?0:1,other=1-lead; Check(w.F(0).leads!=w.F(1).leads,"one of them decides");
        for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&w,i,ride](Yard::Kid& k,double) { if(k.g->fair.on==Park::None) w.Put(i,ride); };
        w.Until(70.,[&] { return w.F(lead).Near(w.G(lead))==ride && w.F(lead).Rests(ride); }); for(int t=0;t<8 && !Same(w);t++) for(int i=0;i<2;i++) if(w.F(i).on==Park::None) { w.Press(i); w.Run(.3); } Check(Same(w),"both are in"); if(!Same(w)) continue;
        w.Run(ride==Park::Draak?24.:9.); double step=0.; Perched was=w.F(other).Seat(); double at=w.G(other).words.clock,fast=w.F(other).Pace(); double when=0.; const double t0=w.now;
        w.each=[&] { const double t=w.G(other).words.clock; if(t==at || w.F(other).on!=ride) return; const Perched s=w.F(other).Seat(); const double dt=std::max(1./73.,t-at),d=Apart(s,was)-std::max(fast,w.F(other).Pace())*dt*1.15; if(d>step) { step=d; when=w.now-t0; } was=s; at=t; fast=w.F(other).Pace(); };
        if(how) { w.kids[size_t(lead)]->menu=true; w.Run(6.); Check(w.F(other).leads,"the other one decides meanwhile"); Check(w.F(other).With(ride),"and he still sits there"); w.kids[size_t(lead)]->menu=false; w.Run(6.); }
        else { w.kids[size_t(lead)]->link->Leave(); w.Run(5.); Check(w.F(other).on==ride && !w.F(other).With(ride),"he rides on alone"); w.kids[size_t(lead)]->link->Join(Sky()); w.Run(9.); }
        w.each={}; if(ride!=Park::Draak || Same(w)) { Check(w.F(lead).on==ride && w.F(other).on==ride,"both still ride"); if(w.F(lead).on==ride && w.F(other).on==ride && w.F(other).With(ride)) { const double d=Apart(w.F(lead).Seat(),w.F(other).Place(ride,w.F(other).MatePlace(w.Slot(lead)))); Check(d<(ride==Park::Draak?3.:1.2),"and it is one ride again",d); } }
        Check(step<.12,"nothing jumps for him who stayed",step,when); std::printf("%-12s %s: at most %.3f m more in a picture than it goes\n",Where1,how?"a menu":"home and back",step);
    }
}

// Home at the platform with the two of them: one jumps, and they go once more. Nobody does: they stay where they are, and may get out.
static void Again()
{
    for(const auto ride:{Park::Draak,Park::Logs}) for(int who=0;who<2;who++) {
        Where1=Park::Name(ride); Yard w(2,Lines[2],uint32_t(900+ride*2+who)); w.Run(4.); for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&w,i,ride](Yard::Kid& k,double) { if(k.g->fair.on==Park::None) w.Put(i,ride); };
        w.Until(70.,[&] { return w.F(0).Near(w.G(0))==ride; }); for(int t=0;t<8 && !Same(w);t++) for(int i=0;i<2;i++) if(w.F(i).on==Park::None) { w.Press(i); w.Run(.3); } Check(Same(w),"both are in"); if(!Same(w)) continue;
        w.Run(12.); const bool home=w.Until(130.,[&] { return w.F(0).Asks() && w.F(1).Asks(); }); Check(home,"it comes home"); w.Run(2.5); Check(w.F(0).Asks() && w.F(1).Asks() && Same(w),"and stays there"); w.kids[size_t(who)]->c.jump=true; w.Run(.2); const bool gone=w.Until(12.,[&] { return !w.F(0).Asks() && !w.F(1).Asks(); }); Check(gone,"one jump and it goes again"); w.Run(5.); Check(Same(w),"with both of them"); std::printf("%-12s once more: ok\n",Where1);
    }
}

// Whatever comes over the line: his own game goes on.
static void Nonsense()
{
    Where1="nonsense"; Game g; g.SetActiveForTest(Foot); std::mt19937 dice{11}; Control c; Words& w=g.words; w.on=true; w.me=1; w.who=5; Pose p=g.fair.Gate(Park::Swings); g.fleet[Foot]=p; long n=0;
    for(double t=0.;t<240.;t+=1./60.) {
        w.clock=t; for(int who:{0,2}) { std::string all; for(int k=0;k<3;k++) { const int d=int(dice()%14),size=int(dice()%5==0?dice()%200:d==1?9:d==2?93:d==3?1+15*9:dice()%30); std::string part; for(int i=0;i<size;i++) part.push_back(char(dice()%4?dice():dice()%12)); if(d==3 && size) part[0]=char(9); if(d==1 && size>8 && dice()%2) { Bag b; b.Byte(dice()%9).Byte((dice()%2)<<4).Byte(dice()%16).Byte(dice()%18).Fix(t-1.,.01,4).Byte(dice()%200); part=b.bytes; } all.push_back(char(d)); all.push_back(char(part.size()&255)); all.push_back(char(part.size()>>8)); all+=part; } if(dice()%9==0) all.resize(dice()%(all.size()+1)); if(all.size()<=Words::Longest) w.Saw(Topic::Spel,who,t,all); std::string word; for(int i=int(dice()%22);i>0;i--) word.push_back(char(dice())); if(!word.empty() && dice()%3) word[0]=1; w.Heard(Topic::Spel,who,word); }
        c=Control(); c.use=dice()%200==0; c.jump=dice()%90==0; c.go=1.; if(g.fair.on==Park::None && dice()%400==0) { Pose q=g.fair.Gate(Park::Ride(1+dice()%8)); g.fleet[Foot]=q; g.airborne=false; }
        g.Step(c,1./60.); n++; const Pose& me=g.Player(); Check(std::isfinite(me.x+me.y+me.z+me.yaw) && std::abs(me.z)<80.,"he is somewhere",me.z); for(const Bumper& b:g.fair.cars) Check(std::isfinite(b.x+b.y+b.yaw+b.vx+b.vy+b.spin) && std::abs(b.x-Park::RinkX)<=Park::RinkL && std::abs(b.y-Park::RinkY)<=Park::RinkW,"the cars are on their floor",b.x-Park::RinkX,b.y-Park::RinkY); for(int k=1;k<Park::Rides;k++) Check(std::isfinite(g.fair.angle[k]+g.fair.rate[k]+g.fair.high+g.fair.sink),"the rides are sane",k);
    }
    std::printf("nonsense: %ld pictures full of it, %d rides\n",n,g.fair.boards);
}

// Two robot children who do whatever comes into their heads at the fair. Nobody ever gets stuck, and never two in one seat.
static void Robots(int lane)
{
    Where1="robots"; int plays=0,with=0,leaps=0,finals=0,ups=0; double stuck=0.; int crossed=0; std::array<int,Park::Rides> each{};
    for(int run=0;run<4;run++) {
        Yard w(2,Lines[(lane+run)%3],uint32_t(5000+lane*100+run)); w.Run(4.); std::mt19937 dice{uint32_t(lane*17+run)}; struct Mind { Park::Ride want=Park::Horses; double next=0.,since=0.,off=0.; } mind[2]; double both=0.;
        for(int i=0;i<2;i++) w.kids[size_t(i)]->does=[&,i](Yard::Kid& k,double now) {
            Mind& m=mind[i]; Park& f=k.g->fair; Control& c=k.c; const auto luck=[&](double odds) { return double(dice()%100000)<odds*k.every*100000.; };
            if(f.on==Park::None) {
                if(now>m.next) { const Park& h=w.F(1-i); const auto his=h.on!=Park::None?h.on:mind[1-i].want; m.want=dice()%10<7?his:Park::Ride(1+dice()%8); m.next=now+95.; m.since=now; c=Control(); }
                if(k.g->airborne) return;
                w.Put(i,m.want); if(luck(2.)) c.use=true; stuck=std::max(stuck,now-m.since); if(now-m.since>90.) Check(false,"he cannot get in",m.want,now-m.since);
            } else {
                m.next=now+1.+dice()%4; m.since=now; c.go=1.; if(luck(1.2)) c.steer=int(dice()%3)-1.; if(luck(.35)) c.jump=true; if(luck(f.clock>12.?.09:.02)) c.use=true; if(luck(.004)) c.reset=true; if(luck(.003)) k.g->Teleport(-700.,470.,0.);
                if(!f.leaving) m.off=now;
                if(now-m.off>28.) Check(false,"he cannot get out",f.on,now-m.off);
            }
            const Pose& p=k.g->Player(); Check(std::isfinite(p.x+p.y+p.z) && p.z<75. && p.z>-20.,"he is somewhere",p.z,f.on);
        };
        std::array<int,2> had{}; std::array<bool,2> on{}; double same=0.; bool wasWith=false;
        w.each=[&] { for(int i=0;i<2;i++) { const Park& f=w.F(i); if(f.boards!=had[size_t(i)]) { had[size_t(i)]=f.boards; plays++; each[size_t(f.on)]++; } } const bool s=Same(w); if(s && !wasWith) with++; wasWith=s; if(s) both+=.004; same=s && w.F(0).seat==w.F(1).seat?same+.004:0.; if(same>1.2) { crossed++; same=0.; Check(false,"two in one seat",w.F(0).on,w.F(0).seat); } (void)on; };
        w.Run(330.); for(int i=0;i<2;i++) { leaps+=w.F(i).leaps; ups+=w.F(i).togethers; finals+=w.F(i).finals; }
    }
    std::printf("robots %d: %d times into a ride, %d times both in the same one, %d leaps, %d times arms up together, %d finals; longest wait to get in %.0f s; each ride",lane,plays,with,leaps,ups,finals,stuck); for(int i=1;i<Park::Rides;i++) std::printf(" %d",each[size_t(i)]); std::printf("\n"); Check(plays>45 && with>12,"they play",plays,with);
}

int main(int count,char** words)
{
    const auto on=[&](const std::string& name) { if(count<2) return true; for(int i=1;i<count;i++) if(name==words[i]) return true; return false; };
    for(int n=0;n<3;n++) if(on("together"+std::to_string(n))) Together(n);
    if(on("waits")) Waits();
    for(int n=0;n<3;n++) if(on("bumps"+std::to_string(n))) Bumps(n);
    if(on("leader")) Leader();
    if(on("again")) Again();
    if(on("nonsense")) Nonsense();
    for(int n=0;n<4;n++) if(on("robots"+std::to_string(n))) Robots(n);
    if(Bad) { std::printf("%d FAILED\n",Bad); return 1; }
    std::printf("PASS spel\n"); return 0;
}
