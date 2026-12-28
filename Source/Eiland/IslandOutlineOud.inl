// How a ride came out of what it touched in package 8, line for line: only for Game::wens.oud, so that old and new can be driven beside each other
// (Tests/Hulp.cpp). It belongs to IslandOutline.cpp and goes the day the old setting goes. Nothing is improved in here.
namespace oud
{
// How high the ride is where it is nearest to that wall: on a slope its nose is higher than its tail.
double Level(const Pose& p,double reach,const Block& b)
{
    double qx=0.,qy=0.;
    b.Nearest(p.x,p.y,qx,qy);
    const double along=std::clamp((qx-p.x)*std::cos(p.yaw)+(qy-p.y)*std::sin(p.yaw),-reach,reach);
    return p.z+along*std::sin(p.pitch);
}
double Underside(const Rim& rim,const Pose& p,double reach,const Block& b) { return Level(p,reach,b)+std::max(.3,rim.low); }
bool Meets(const Rim& rim,const Pose& p,double reach,const Block& b)
{
    const double z=Level(p,reach,b);
    // A kerb is for the wheels, and what he can drive onto is no wall. Something high does not count above the size of a man: the
    // gates and roofs he has always passed under stay open to him.
    return b.top>z+std::max(.3,rim.low) && b.low<z+(rim.low>1.?rim.high:std::min(1.6,rim.high)) && !(b.deck && b.top<=z+.55);
}
}
void Crash::ContourOud(Game& g,const Pose& was,const Control& c,double dt)
{
    const Vehicle ride=g.active;
    if(ride==Foot || g.hoist>0. || lost==ride) return;
    Shoulder(g,c,dt);
    Pose& p=g.fleet[ride];
    const bool wants=std::max({c.go,c.brake,std::abs(c.steer)})>.1;
    const bool falls=g.airborne && !g.Sailing() && p.vz<=0. && p.z<was.z;
    if(!g.airborne) perch=0.;
    if(!falls && p.x==was.x && p.y==was.y && p.yaw==was.yaw && (!wants || std::abs(p.speed)>4.)) return;
    if(std::hypot(p.x-was.x,p.y-was.y)>6.) return;                       // he was put somewhere else
    const Outline& o=OutlineOf(g.Ride());
    Block near[40]; int which[40],many=0;             // copies: walls, and what stands there without one (from -2 down)
    Walls(g.walls).Near(p.x,p.y,o.reach+.3,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        if(many==40 || b.top<p.z-o.reach || b.low>p.z+o.reach+6. || b.Away(p.x,p.y)>o.reach+.2) return;
        for(int k=0;k<many;k++) if(which[k]==i) return;
        which[many]=i; near[many++]=b;
    });
    Posts(p.x,p.y,o.reach+.3,[&](int id,const Frail& f) {
        Block b{};
        if(many==40 || !Upright(f,b) || b.Away(p.x,p.y)>o.reach+.2) return;
        for(int k=0;k<many;k++) if(which[k]==-2-id) return;
        which[many]=-2-id; near[many++]=b;
    });
    // He comes down on something too small to stand on: a hedge, a garden wall, a parked lorry's railing. He lies on top of it and slides
    // off, to the side where most of him is. It used to be that he sank straight into it.
    if(falls) {
        double rest=p.z,ox=0.,oy=0.;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            const Block& b=near[k];
            double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
            const double along=std::clamp((qx-p.x)*std::cos(p.yaw)+(qy-p.y)*std::sin(p.yaw),-o.reach,o.reach);
            const double foot=std::max(.3,o.rims[r].low)+along*std::sin(p.pitch)-.005,then=foot+along*(std::sin(was.pitch)-std::sin(p.pitch)); Dent d;
            if(b.top-foot<=rest || was.z+then<b.top-.05 || !oud::Meets(o.rims[r],p,o.reach,b) || !Dented(o.rims[r],p,p,b,d) || d.deep<.1) continue;
            rest=b.top-foot;
            ox=p.x-qx; oy=p.y-qy;
            if(std::hypot(ox,oy)<.05) { const bool wide=b.halfX>b.halfY; ox=wide?-b.turn.s:b.turn.c; oy=wide?b.turn.c:b.turn.s; if(ox*(p.x-b.x)+oy*(p.y-b.y)<0.) { ox=-ox; oy=-oy; } }
        }
        // Between two of them he would lie there for ever: after a while he does go through.
        if(rest>p.z && perch<2.5) {
            if(p.vz<-3. && g.bounceCooldown<=0.) { g.sound=Cue::Thud; g.bounceCooldown=.6; }
            p.z=rest; p.vz=0.; perch+=1.5*dt; p.pitch*=1.-std::min(1.,5.*dt);
            const double far=std::hypot(ox,oy),drag=1.-std::min(1.,1.5*dt);
            const double vx=(p.speed*std::cos(p.yaw-g.motion.slip)+kickX)*drag,vy=(p.speed*std::sin(p.yaw-g.motion.slip)+kickY)*drag;
            const double more=std::min(12.*dt,std::max(0.,5.-(vx*ox+vy*oy)/far));
            Steer(g,vx+ox/far*more,vy+oy/far*more);
        }
    }
    // And the other way round: his wing rises against a lintel or the underside of a roof. There it stops, instead of going into it.
    if(g.airborne && !g.Sailing() && p.z>was.z) {
        double most=p.z;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            const Block& b=near[k];
            if(b.low<was.z) continue;
            double qx=0.,qy=0.; b.Nearest(p.x,p.y,qx,qy);
            const double along=std::clamp((qx-p.x)*std::cos(p.yaw)+(qy-p.y)*std::sin(p.yaw),-o.reach,o.reach);
            const double top=o.rims[r].low>1.?o.rims[r].high:std::min(1.6,o.rims[r].high),head=top+along*std::sin(p.pitch)+.005; Dent d;
            if(b.low-head>=most || was.z+top+along*std::sin(was.pitch)>b.low+.05 || !oud::Meets(o.rims[r],p,o.reach,b) || !Dented(o.rims[r],p,p,b,d) || d.deep<.1) continue;
            most=std::max(was.z-.3,b.low-head);
        }
        if(most<p.z) { p.z=most; p.vz=std::min(0.,p.vz); p.pitch*=1.-std::min(1.,5.*dt); }
    }
    // On wheels too: uphill, under something that hangs low. Where his roof would come up into it he goes no further that way; back is free.
    if(!g.airborne && !g.Sailing() && p.z>was.z+1e-4 && p.speed!=0.) {
        bool under=false;
        for(int k=0;k<many && !under;k++) for(int r=0;r<o.count && !under;r++) {
            const Block& b=near[k];
            if(b.low<was.z+.5) continue;
            const double top=o.rims[r].low>1.?o.rims[r].high:std::min(1.6,o.rims[r].high); Dent d;
            under=was.z+top<=b.low+.05 && p.z+top>b.low+.05 && oud::Meets(o.rims[r],p,o.reach,b) && Dented(o.rims[r],p,p,b,d) && d.deep>=.1;
        }
        if(under) { p.x=was.x; p.y=was.y; p.z=was.z; p.yaw=was.yaw; p.speed*=-.15; }
    }
    double s=0.,side=0.,high=0.;
    const bool rails=RailNear(p.x,p.y,o.reach+24.,s,side,high) && std::abs(p.z-high)<14. && Railside(g,s,side,o.reach);
    // Anything else that he comes into from above or below: a nose that goes down over the edge of a roof, a wing that sinks onto a wall while he glides
    // along it. He was over it, so there he stays, as high and as level as he was, and he slides on or off. He is never shoved aside by metres for it.
    bool lies=false;
    if(g.airborne && !g.Sailing() && perch<2.5) {
        double ox=0.,oy=0.,most=0.,sunk=0.;
        bool over=false,under=false;
        for(int k=0;k<many;k++) for(int r=0;r<o.count;r++) {
            Dent d;
            if(!oud::Meets(o.rims[r],p,o.reach,near[k]) || oud::Meets(o.rims[r],was,o.reach,near[k]) || !Dented(o.rims[r],p,was,near[k],d) || std::min(d.was,d.deep)<.1) continue;
            lies=true;
            // (What he can drive onto counts as a wall only half a metre below its top: so which half of it he was nearest to tells.)
            const double foot=oud::Underside(o.rims[r],was,o.reach,near[k]);
            if(foot>(near[k].top+std::max(near[k].low,near[k].top-6.))*.5) { over=true; sunk=std::max(sunk,near[k].top-foot); } else under=true;
            if(d.deep>most) { most=d.deep; ox=d.nx; oy=d.ny; }
        }
        if(rails) Tracks(g,o,p,was,[&](const Dent& d) {
            if(!d.fell || d.deep<.1) return;
            lies=true; (d.fell>0?over:under)=true;
            if(d.deep>most) { most=d.deep; ox=d.nx; oy=d.ny; }
        });
        if(lies) {
            p.pitch=was.pitch; p.bank=was.bank;
            if(over) { p.z=std::max(p.z,was.z+(under?0.:std::min(sunk,2.*dt))); p.vz=std::max(0.,p.vz); }
            if(under) { p.z=std::min(p.z,was.z); p.vz=std::min(0.,p.vz); }
            const double vx=p.speed*std::cos(p.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(p.yaw-g.motion.slip)+kickY,more=std::min(8.*dt,std::max(0.,3.-(vx*ox+vy*oy)));
            Steer(g,vx+ox*more,vy+oy*more);
        }
    }
    perch=lies?perch+dt:std::max(0.,perch-.5*dt);
    // Full on against a wall with a flat nose he would stand there for ever: to turn, a corner of it has to go through the wall. So
    // whoever keeps pushing and steers comes round, and what goes in backs him off a little. The same after a second in which nothing
    // helped, whatever it is that holds him: a lorry at its work, a tower of blocks.
    const double way=c.go>=c.brake?1.:-1.,effort=std::max(c.go,c.brake);
    leaned=std::max(0.,leaned-dt);
    const double helps=std::max(leaned>.12?std::min(1.,leaned*2.5):0.,g.jam>1.?std::min(1.,2.*(g.jam-1.)):0.);
    if(helps>0. && effort>.4 && std::abs(c.steer)>.2 && !g.airborne && std::abs(p.speed)<(leaned>.12?3.5:1.5)) p.yaw=Wrap(p.yaw+way*c.steer*helps*.9*dt);
    const bool shore=g.Sailing() && Ashore(p,o.reach);                       // in a jump too: the side of a quay is higher than he is
    const auto afloat=[&] { aground-=std::copysign(std::min(std::abs(aground),dt*(std::abs(p.speed)>4.?2.:.1)),aground); };
    // In a notch his stern may lie against the other side, so that he does not come round at all: then he tries it the other way.
    const auto comes=[&] {
        const double now=std::abs(aground)+dt;
        const bool turns=Wrap(p.yaw-was.yaw)*clearing>.05*dt;
        if(now>3.) clearing=-clearing;
        aground=clearing*(now>3.?.5:turns?std::min(now,std::max(1.5,now-2.*dt)):now);
    };
    // On a gentle beach his keel stops him, before his sides touch anything. After a moment there he comes round just the same.
    const auto beach=[&] {
        if(!g.Sailing() || g.airborne) { aground=0.; return; }
        if(Terrain(p.x,p.y)<-1.) { afloat(); return; }                       // there is water under him: the bottom of a deep harbour may slope as well
        const double bx=Terrain(p.x+1.5,p.y)-Terrain(p.x-1.5,p.y),by=Terrain(p.x,p.y+1.5)-Terrain(p.x,p.y-1.5),slope=std::hypot(bx,by);
        const double fx=std::cos(p.yaw)*way,fy=std::sin(p.yaw)*way;
        if(effort<=.4 || std::abs(p.speed)>4. || slope<.03 || std::hypot(p.x-was.x,p.y-was.y)>1.5*dt || (fx*bx+fy*by)/slope<.05) { afloat(); return; }
        const double over=(fy*bx-fx*by)/slope;                               // which side of straight up the beach he already points to
        if(std::abs(aground)<.4) clearing=std::abs(over)>.35?std::copysign(1.,over):std::abs(c.steer)>.25?(c.steer*way>0.?1.:-1.):clearing==0.?1.:clearing;
        else clearing=aground<0.?-1.:1.;
        comes();
        if(std::abs(aground)>.6) { stuck=std::max(stuck,.4); twist+=(clearing*1.5-twist)*(1.-std::exp(-dt*6.)); }
    };
    if(!many && !rails && !shore) { beach(); return; }
    const double stiff=4.*o.round;                                       // rather aside than round: the wheel stays his
    // Really wedged, and he is trying: two seconds of gas without getting a metre further, while he steers, goes to and fro or sits between two things. A child
    // that cannot get away is worse than a bumper in a hedge, so for as long as it lasts the sides give, slowly and at most this much.
    // Whoever only leans against a wall with the gas down never gets this far, and once he moves everything comes out again by itself.
    if(g.jam<=0.) wriggle=0.;
    else if(std::abs(c.steer)>.2 || squeezed) wriggle+=dt*(squeezed?.5:1.);
    const bool trying=g.jam>(o.reach>6.?1.2:2.) && (wriggle>.4 || (g.jamWays[0]>.3 && g.jamWays[1]>.3));
    given=trying?std::min(std::clamp(.15*o.reach,.35,1.3),given+.7*dt):0.;
    yielded=std::max(given,yielded-.2*dt);
    // A bank does not give so soon: along that he comes round by himself.
    // And what he already stood half inside of, because he called his plane to a wood, holds nothing back at all: there is no way out of it.
    const auto keep=[&](const Dent& d) { return d.was>std::max(.5,yielded+.1) && !d.shore?std::max(d.was,d.deep):std::max(std::min(d.shore && g.jam<5.?0.:given,d.deep),d.was>.03?std::max(Skin,d.was-(d.shore?std::min(6.,1.+12.*d.was):wants?std::min(2.5,.3+5.*d.was):0.)*dt):Skin); };
    Dent felt[8];
    int feels=0;
    const auto each=[&](auto&& see) {
        for(int k=0;k<many;k++) {
            const Block& b=near[k];
            for(int r=0;r<o.count;r++) {
                Dent d;
                if(oud::Meets(o.rims[r],p,o.reach,b) && Dented(o.rims[r],p,was,b,d)) { d.post=which[k]<-1?-2-which[k]:-1; see(d); }
            }
        }
        if(rails) Tracks(g,o,p,was,see);
        // (Where he comes down onto land in a jump he is over it, not against it.)
        if(shore) Banks(o,p,was,[&](const Dent& d) { if(!g.airborne || (d.was<.3 && Terrain(d.x,d.y)>was.z+Side)) see(d); });
    };
    const auto solve=[&] {
        for(int pass=0;pass<8;pass++) {
            bool any=false;
            each([&](const Dent& d) {
                const double much=d.deep-keep(d);
                if(much<=1e-5) return;
                any=true;
                const double arm=(d.x-p.x)*d.ny-(d.y-p.y)*d.nx,push=much/(1.+arm*arm/stiff);
                p.x+=d.nx*push; p.y+=d.ny*push;
                p.yaw=Wrap(p.yaw+arm/stiff*push);
                int k=0;
                while(k<feels && felt[k].nx*d.nx+felt[k].ny*d.ny<.98) ++k;
                if(k<8) { felt[k]=d; feels=std::max(feels,k+1); }
            });
            if(!any) return true;
        }
        double left=0.;
        each([&](const Dent& d) { left=std::max(left,d.deep-std::max({.02,d.was,given})); });
        return left<=.01;
    };
    // A boat that is coming round against a bank does not let its rudder take that back (`aground`, below).
    if(std::abs(aground)>=.4 && g.Sailing() && effort>.4 && std::abs(p.speed)<4. && Wrap(p.yaw-was.yaw)*aground<0.) p.yaw=was.yaw;
    const Pose want=p;
    const double radius=g.Radius(ride);
    const auto fits=[&] {
        if(p.x==want.x && p.y==want.y) return true;
        if(g.Hits(was,p.x,p.y,p.z,radius)) return false;
        if(g.Sailing()) return true;
        const double here=g.Floor(p.x,p.y,p.z),there=g.Floor(want.x,want.y,p.z);
        // In the air too: beside the bore of a tunnel lies the mountain, and he would land on top of that at once.
        return g.airborne?here<=std::max(p.z,there)+.5:std::abs(here-there)<.5;
    };
    bool good=solve();
    // Whoever keeps pushing against a pole or a sign, slowly, sees it give way. Not a tree: that takes a run.
    int post=-1;
    for(int k=0;k<feels;k++) if(felt[k].post>=0) { const Brittle kind=frails[size_t(felt[k].post)].kind; if(kind!=Brittle::Tree && kind!=Brittle::Oak && kind!=Brittle::Chimney) post=felt[k].post; }
    if(post>=0 && std::max(c.go,c.brake)>.4) {
        pressed=post==pushed?pressed+dt:0.; pushed=post;
        if(pressed>.4) { pressed=0.; pushed=-1; Topple(g,post,way*1.6*std::cos(p.yaw),way*1.6*std::sin(p.yaw),1.6); }
    } else pressed=std::max(0.,pressed-.5*dt);
    if(!feels) { beach(); return; }
    squeezed=false;
    for(int a=0;a<feels;a++) for(int b=0;b<a;b++) squeezed|=felt[a].nx*felt[b].nx+felt[a].ny*felt[b].ny<-.2;
    for(int k=0;k<feels;k++) if(effort>.4 && (felt[k].nx*std::cos(p.yaw)+felt[k].ny*std::sin(p.yaw))*way<-.6) { leaned=std::min(1.,leaned+2.*dt); break; }
    good=good && fits();
    // Between two things: only the turn, only the way on, or neither.
    if(!good) { p=want; p.x=was.x; p.y=was.y; good=solve() && fits(); }
    if(!good) { p=want; p.yaw=was.yaw; good=solve() && fits(); }
    // Something large that already stood in two things at once (he calls it, and there is no better place) cannot come out of both
    // together. It may go on as long as it does not get any deeper.
    if(!good) {
        double then=0.,now=0.;
        p=want;
        each([&](const Dent& d) { then=std::max(then,d.was); now=std::max(now,d.deep); });
        good=then>.12 && (now<then+1e-4 || now<given+.02) && fits();
    }
    if(!good) { p=want; p.x=was.x; p.y=was.y; p.yaw=was.yaw; }
    // With the throttle down against a bank a boat comes round by itself until it lies along it, and so he sails on: to the nearest side, or
    // straight on against it to the side he steers to. In a canal that is narrower than his boat is long there is no other way out.
    if(shore && !g.airborne && effort>.4 && std::abs(p.speed)<4.) {
        const Dent* bank=nullptr;
        for(int k=0;k<feels;k++) if(felt[k].shore && (!bank || (felt[k].nx*std::cos(p.yaw)+felt[k].ny*std::sin(p.yaw))*way<(bank->nx*std::cos(p.yaw)+bank->ny*std::sin(p.yaw))*way)) bank=&felt[k];
        const double hx=std::cos(p.yaw)*way,hy=std::sin(p.yaw)*way,facing=bank?hx*bank->nx+hy*bank->ny:1.,cross=bank?hx*bank->ny-hy*bank->nx:0.;
        if(facing<-.05) {
            // Something as long as a ferry needs a while for that: once it is coming round it goes on to that side, whatever he does with the
            // rudder. The sign of `aground` is that side.
            if(std::abs(aground)<.4) {
                if(clearing==0. || std::abs(cross)>.35) clearing=cross<0.?-1.:1.;
                if(std::abs(cross)<.35 && std::abs(c.steer)>.25) clearing=c.steer*way>0.?1.:-1.;
            } else clearing=aground<0.?-1.:1.;
            const bool set=std::abs(aground)>=.4;
            comes();
            stuck=std::max(stuck,.4);
            twist+=(clearing*(set?1.5:1.1)-twist)*(1.-std::exp(-dt*6.));
        } else afloat();
    } else afloat();
    // What drove him into it stops there.
    double vx=p.speed*std::cos(want.yaw-g.motion.slip)+kickX,vy=p.speed*std::sin(want.yaw-g.motion.slip)+kickY;
    const double before=g.Driving()?g.motion.yawRate:0.;
    double spin=before+twist,into=0.;
    for(int pass=0;pass<2;pass++) for(int k=0;k<feels;k++) {
        const Dent& d=felt[k];
        const double rx=d.x-p.x,ry=d.y-p.y,arm=rx*d.ny-ry*d.nx,closing=-((vx-spin*ry)*d.nx+(vy+spin*rx)*d.ny);
        if(closing<=.01) continue;
        into=std::max(into,closing);
        const double j=closing/(1.+arm*arm/stiff);
        vx+=d.nx*j; vy+=d.ny*j; spin+=arm/stiff*j;
    }
    if(into<=0.) return;
    if(into>6. && std::any_of(felt,felt+feels,[](const Dent& d) { return d.land; })) {
        if(into>std::max(BoatLimit,1.05*g.Ride().drive.top)) { Boom(g); return; }          // as fast as that against a rock
        if(crunch<=0.) Hurt(g,into);
    }
    Steer(g,vx,vy);
    const double turned=spin-before-twist;
    if(g.Driving()) g.motion.yawRate+=turned; else twist=std::clamp(twist+turned,-2.4,2.4);
    if(into>1.5 && g.bounceCooldown<=0.) { g.sound=Cue::Thud; g.bounceCooldown=.6; }
    else g.bounceCooldown=std::max(g.bounceCooldown,.1);
    if(into>Tap && crunch<=0.) { crunch=.2; Say(Happening::Wall,felt[0].x,felt[0].y,p.z+.6,into,felt[0].nx,felt[0].ny,-1,true); }
}
