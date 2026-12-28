// Places he can walk around in, and the car that is also a boat and an aircraft. Part of IslandSim.cpp.

// ---- Floors, stairs and pools

void Game::Furnish(const Inside& place)
{
    const int firstPool=int(basins.size());
    const size_t firstWall=walls.size();
    const bool liner=!std::strcmp(place.id,"schip");
    const bool moat=!std::strcmp(place.id,"kasteel");
    const bool sandpit=!std::strcmp(place.id,"broer");          // its wooden edge is a step: the slide ends in there, and the smallest cannot jump out yet
    // The container ship, the stack of containers, the hall of the airport, the house of his brother and the ghost house have narrow floors as well: a side deck, a landing, a doorstep, the roof of a box. From so wide on
    // to both sides (half of it) a slab carries him there; what is narrower is a rail, a bench or a wall.
    const double narrow=!std::strcmp(place.id,"dolfijn")?.6:!std::strcmp(place.id,"havenspel")?.54:!std::strcmp(place.id,"vlieghal")?1.2:!std::strcmp(place.id,"broer")?.6:!std::strcmp(place.id,"spookhuis")?1.2:2.2;
    if(liner) { berth.wall[0]=int(walls.size()); berth.stair[0]=int(stairs.size()); berth.basin[0]=firstPool; berth.chute[0]=int(chutes.size()); berth.spot[0]=int(spots.size()); }
    for(int i=0;i<place.basinCount;i++) {
        Basin b=place.basins[i];
        b.x+=place.x; b.y+=place.y; b.level+=place.z;
        // Out of a paddling pool he steps by himself, on foot and on wheels: the edge is no higher than a kerb.
        if(b.depth<=.7) b.depth=min(b.depth,.4);
        basins.push_back(b);
    }
    for(int i=0;i<place.slabCount;i++) {
        const Slab& s=place.slabs[i];
        Block whole{s.x+place.x,s.y+place.y,s.halfX,s.halfY,s.top+place.z,s.low+place.z};
        whole.deck=(s.halfX>=narrow && s.halfY>=narrow) || (moat && s.top<0.) || (sandpit && s.top>0. && s.top<.3);       // the foot of the castle's walls is narrow, but he can come down on it: then he stands on it, not in it
        // A pool is a hole in every floor it lies in. The moat of the castle lies in the ground: what stands in it (the sill of the
        // gate, the feet of the walls, the head of the bridge) stays whole.
        std::vector<Block> parts{whole};
        for(int k=firstPool;k<int(basins.size()) && !moat;k++) {
            const Basin& b=basins[k];
            const double bottom=b.level-b.depth;
            std::vector<Block> left;
            for(const Block& p:parts) {
                const double x0=max(p.x-p.halfX,b.x-b.halfX),x1=min(p.x+p.halfX,b.x+b.halfX);
                const double y0=max(p.y-p.halfY,b.y-b.halfY),y1=min(p.y+p.halfY,b.y+b.halfY);
                if(x1-x0<.01 || y1-y0<.01 || p.low>=b.level || p.top<=bottom+.01 || p.top>b.level+.8) { left.push_back(p); continue; }
                const auto add=[&](double ax,double ay,double bx,double by,double low,double top) {
                    if(bx-ax<.02 || by-ay<.02 || top-low<.01) return;
                    Block q=p;
                    q.x=(ax+bx)*.5; q.y=(ay+by)*.5; q.halfX=(bx-ax)*.5; q.halfY=(by-ay)*.5; q.low=low; q.top=top;
                    left.push_back(q);
                };
                const double px0=p.x-p.halfX,px1=p.x+p.halfX,py0=p.y-p.halfY,py1=p.y+p.halfY;
                add(px0,py0,px1,y0,p.low,p.top); add(px0,y1,px1,py1,p.low,p.top);
                add(px0,y0,x0,y1,p.low,p.top);   add(x1,y0,px1,y1,p.low,p.top);
                add(x0,y0,x1,y1,p.low,bottom);
            }
            parts.swap(left);
        }
        walls.insert(walls.end(),parts.begin(),parts.end());
    }
    // Every pool has its own bottom, also where the place has no floor there.
    for(int k=firstPool;k<int(basins.size());k++) {
        const Basin& b=basins[k];
        Block bottom{b.x,b.y,b.halfX,b.halfY,b.level-b.depth,b.level-b.depth-.3};
        bottom.deck=true;
        walls.push_back(bottom);
    }
    for(int i=0;i<place.stairCount;i++) {
        Stair s=place.stairs[i];
        s.x0+=place.x; s.x1+=place.x; s.y0+=place.y; s.y1+=place.y; s.z0+=place.z; s.z1+=place.z;
        stairs.push_back(s);
    }
    for(int i=0;i<place.softCount;i++) { const Soft& s=place.softs[i]; bouncies.push_back({s.x+place.x,s.y+place.y,s.halfX,s.halfY,s.top+place.z,s.keep,s.lift,s.most,s.kind}); }
    for(int i=0;i<place.windingCount;i++) {
        Winding w=place.windings[i];
        w.x+=place.x; w.y+=place.y;
        for(double& h:w.high) h+=place.z;
        windings.push_back(w);
    }
    for(int i=0;i<place.glideCount;i++) {
        const Glide& g=place.glides[i];
        if(g.count<2) continue;
        Chute c{g.id,{},{},g.speed,g.lift};
        double far=0.;
        for(int k=0;k<g.count;k++) {
            const Waypoint w{g.line[k].x+place.x,g.line[k].y+place.y,g.line[k].z+place.z};
            if(k) { const Waypoint& q=c.line.back(); far+=std::sqrt((w.x-q.x)*(w.x-q.x)+(w.y-q.y)*(w.y-q.y)+(w.z-q.z)*(w.z-q.z)); }
            c.line.push_back(w); c.far.push_back(far);
        }
        // Where a lift arrives there is a floor, however small.
        if(c.lift) for(const Waypoint& w:{c.line.front(),c.line.back()}) for(size_t k=firstWall;k<walls.size();k++) if(Block& b=walls[k]; abs(b.top-w.z)<.05 && abs(b.x-w.x)<b.halfX && abs(b.y-w.y)<b.halfY) b.deck=true;
        chutes.push_back(std::move(c));
    }
    for(int i=0;i<place.nookCount;i++) {
        const Nook& n=place.nooks[i];
        spots.push_back({n.id,n.x+place.x,n.y+place.y,n.z+place.z,n.yaw,n.reach});
        // The rides that belong here stand ready.
        static const struct { const char* place; const char* nook; int lot; } own[]={
            {"house","oprit",61},{"house","garageplek_1",62},{"house","garageplek_2",63},{"house","garageplek_3",64},{"house","helidek",65},
            {"schip","helidek",66},{"schip","parkeren",67}};
        for(const auto& o:own) if(!std::strcmp(o.place,place.id) && !std::strcmp(o.nook,n.id))
            base[Parked+o.lot]={n.x+place.x,n.y+place.y,n.z+place.z,n.yaw};
    }
    if(liner) { berth.wall[1]=int(walls.size()); berth.stair[1]=int(stairs.size()); berth.basin[1]=int(basins.size()); berth.chute[1]=int(chutes.size()); berth.spot[1]=int(spots.size()); }
}

const Basin* Game::Pool(double x,double y,double z) const
{
    for(const Basin& b:basins)
        if(abs(x-b.x)<b.halfX && abs(y-b.y)<b.halfY && z<b.level && z>b.level-b.depth-.6) return &b;
    for(const Basin& b:shape::Tarns())
        if(z<b.level && z>b.level-b.depth-.6 && std::hypot(x-b.x,y-b.y)<b.halfX && PoolBed(b,x,y,z)<b.level-.02) return &b;
    // A river: a lake that lies a little lower every step.
    if(shape::Flow f;z<700. && shape::Current(x,y,f) && f.z>.06 && z<f.z && z>f.z-f.deep-1.2 && shape::Below(x,y,z,Terrain(x,y))<f.z-.02) {
        thread_local Basin river[8]; thread_local int next=0; Basin& b=river[next++&7]; b={x,y,f.half,f.half,f.z,f.deep,true}; return &b;
    }
    return nullptr;
}
// The bottom under his feet there: flat in a pool that was dug, the land itself in a lake.
double Game::PoolBed(const Basin& b,double x,double y,double z) const { return b.lake?shape::Below(x,y,z,Terrain(x,y)):b.level-b.depth; }

// The stair under his feet, if it is higher than the floor there.
double Game::Steps(double x,double y,double z,double floor) const
{
    for(const Stair& s:stairs) {
        const double dx=s.x1-s.x0,dy=s.y1-s.y0,flat=std::hypot(dx,dy);
        if(flat<.1 || abs(x-s.x0)>flat+s.half+s.lap || abs(y-s.y0)>flat+s.half+s.lap) continue;
        const double t=((x-s.x0)*dx+(y-s.y0)*dy)/(flat*flat),side=abs((x-s.x0)*dy-(y-s.y0)*dx)/flat;
        if(t<0. || t>1.+s.lap/flat || side>s.half) continue;
        const double h=s.z0+(s.z1-s.z0)*min(t,1.);
        if(h>floor && h<=z+.6) floor=h;
    }
    return floor;
}

// ---- Winding stairs

double Winding::Rise(double at) const
{
    int k=1;
    while(k<3 && at>turn[k]) ++k;
    return high[k-1]+(high[k]-high[k-1])*clamp((at-turn[k-1])/(turn[k]-turn[k-1]),0.,1.);
}

// Whoever walks up or down a winding stair goes round with it: he only has to hold forward. The step he just took is laid along
// the bend, the walls beside it are smooth, and how fast it turns him is there for the camera (IslandView.cpp).
bool Game::Wind(const Control& c,const Pose& prev,double dt)
{
    winding=0.;
    Pose& p=fleet[Foot];
    constexpr double Pi=Tau*.5,Deg=180./Pi;
    for(const Winding& w:windings) {
        const double rx=prev.x-w.x,ry=prev.y-w.y,r=std::hypot(rx,ry);
        if(r<w.inner+.1 || r>w.outer) continue;
        const double at=std::atan2(ry,rx)*Deg;
        double turn=-1.;
        for(double t=at<0.?at+360.:at;t<=w.turn[3]+21.;t+=360.) if(const double up=prev.z-w.Rise(t); up>-.5 && up<(airborne?2.6:.6)) turn=t;
        if(turn<0.) continue;
        const double ux=rx/r,uy=ry/r,mx=p.x-prev.x,my=p.y-prev.y;
        double out=mx*ux+my*uy;
        const double on=-mx*uy+my*ux,way=std::atan2(ux,-uy);
        const bool door=turn>w.door0 && turn<w.door1,top=turn>w.turn[3]+4.;
        const double sense=std::cos(p.yaw-way)<0.?-1.:1.,off=Wrap((sense<0.?way+Pi:way)-p.yaw);
        const bool along=!airborne && p.speed>.4 && abs(off)<1.15 && c.go>.3 && !(top && sense>0.);
        if(along) {
            p.speed=min(p.speed,6.6);                       // nobody races round a tower
            // On his way round. Pushing aside as well he still gets out through the door, or closer to the edge to look down.
            const bool free=abs(c.steer)>.2;
            winding=sense*p.speed*std::cos(off)/r+(free?0.:clamp(2.2*off,-.9,.9));
            if(!free) out+=clamp((w.inner+w.outer)*.5-r,-1.,1.)*.5*dt;
        }
        double to=r+out;
        if(!top || sense<0.) to=max(to,min(r,w.inner+.36));
        if(!door && !(top && turn>w.turn[3]+18.)) to=min(to,max(r,w.outer-.36));
        const double a=(at/Deg)+on/r;
        p.x=w.x+std::cos(a)*to; p.y=w.y+std::sin(a)*to;
        return true;
    }
    return false;
}

// ---- Slides and lifts

bool Game::Carried(const Control& c,double dt)
{
    Pose& p=fleet[Foot];
    const auto at=[&](const Waypoint& w,double reach) { return std::hypot(p.x-w.x,p.y-w.y)<reach && abs(p.z-w.z)<1.35; };
    if(riding<0) {
        if(chutes.empty() || skydive || chute) return false;
        // After a ride he steps away first, or it would take him straight back.
        if(lastRide>=0 && !at(chutes[lastRide].line.front(),2.1) && !at(chutes[lastRide].line.back(),2.1)) lastRide=-1;
        for(int i=0;i<int(chutes.size()) && riding<0;i++) {
            const Chute& r=chutes[i];
            if(r.rope>3.) { GrabVine(i); continue; }
            if(r.swing && i!=lastRide && !airborne && std::hypot(p.x-r.line[1].x,p.y-r.line[1].y)<.55 && abs(p.z+1.4-r.line[1].z)<1.2) {
                riding=i; ridden=0.; swung=0.; leant=c.go>.3; rideFrom=p; p.vz=0.; motion.landing=0.;
                rideBack=std::cos(p.yaw)*(r.line[2].x-r.line[0].x)+std::sin(p.yaw)*(r.line[2].y-r.line[0].y)<0.;
                rideSpeed=(rideBack?-1.:1.)*(.55+.07*clamp(p.speed,0.,5.));
                sound=Cue::Lift;
                break;
            }
            if(i==lastRide || r.called || (r.lift && airborne) || (berth.deep==1 && !std::strcmp(r.id,"koffers"))) continue;       // the belt of the suitcases stands still as long as the ship is away
            const bool top=at(r.line.front(),1.15),end=r.lift && at(r.line.back(),1.15);
            if(!top && !end) continue;
            riding=i; rideBack=!top; ridden=0.; company.waited=company.aside=0.;
            rideSpeed=r.lift?0.:max(2.5,min(p.speed,r.speed));
            rideFrom=p; airborne=false; p.vz=0.; motion.landing=0.;
            sound=r.lift?Cue::Chime:Cue::Lift;
        }
        if(riding<0) return false;
    }
    const Chute& r=chutes[riding];
    if(r.rope>3.) { Vine(c,dt); return true; }
    if(r.swing) { Swing(c,dt); return true; }
    const double whole=r.far.back();
    if(r.lift && !r.called && !company.Alone()) { if(ridden<=0. && company.Waits(*this,r,dt)) { p.speed=p.vz=0.; return true; } company.Even(*this,r,dt); }
    // A lift starts and stops gently. A slide gathers speed; leaning forwards makes it faster.
    const double left=std::strcmp(r.id,"stadskabel")?99.:3.2+std::sqrt(9.*max(0.,whole-ridden));      // high over the city he is slowed down before the cushions
    const double want=r.lift?min(r.speed,.7+1.6*std::sqrt(max(0.,whole-ridden))):min(left,r.speed*(.82+.28*clamp(c.go,0.,1.)));
    rideSpeed=Approach(rideSpeed,want,dt*(r.lift?3.2:5.5));
    ridden+=rideSpeed*dt;
    const double s=clamp(rideBack?whole-ridden:ridden,0.,whole);
    size_t k=1;
    while(k+1<r.far.size() && r.far[k]<s) ++k;
    const Waypoint &a=r.line[k-1],&b=r.line[k];
    const double t=clamp((s-r.far[k-1])/max(1.e-6,r.far[k]-r.far[k-1]),0.,1.);
    // The first moment takes him from where he stood into the trough.
    const double in=Ease(ridden/1.4)*(r.called?Ease((whole-ridden)/1.4):1.);
    p.x=rideFrom.x+(a.x+(b.x-a.x)*t-rideFrom.x)*in;
    p.y=rideFrom.y+(a.y+(b.y-a.y)*t-rideFrom.y)*in;
    p.z=rideFrom.z+(a.z+(b.z-a.z)*t-rideFrom.z)*in;
    if(r.lift) { p.speed=0.; p.vz=0.; p.pitch=0.; p.x-=std::sin(rideFrom.yaw)*company.aside; p.y+=std::cos(rideFrom.yaw)*company.aside; }
    else {
        const double flat=std::hypot(b.x-a.x,b.y-a.y);
        if(flat>.05) {
            const double turn=Wrap(std::atan2(b.y-a.y,b.x-a.x)-p.yaw);
            p.yaw=Wrap(p.yaw+turn*(1.-std::exp(-dt*9.)));
            motion.lean+=(clamp(turn*1.6,-.6,.6)-motion.lean)*(1.-std::exp(-dt*6.));
        }
        p.pitch=std::atan2(b.z-a.z,max(.2,flat));
        p.speed=rideSpeed;
    }
    motion.path+=rideSpeed*dt;
    motion.gait=Approach(motion.gait,0.,dt*12.);
    if(ridden>1. && (c.jump || c.use) && !std::strcmp(r.id,"koffers")) ++belled;
    // On the zip line he may let go wherever he likes: down he comes, with a hop.
    if(ridden>3. && (c.jump || c.use) && (!std::strcmp(r.id,"kabelbaan") || !std::strcmp(r.id,"schatkabel"))) { lastRide=riding; riding=-1; p.pitch=0.; airborne=true; p.vz=2.; p.speed=rideSpeed*.85; sound=Cue::Lift; return true; }
    if(ridden>=whole) {
        lastRide=riding; riding=-1;
        p.pitch=0.;
        if(r.called) { lastRide=-1; const double z=rideFrom.z; p=rideFrom; p.z=z; p.speed=p.vz=0.; airborne=false; safe=p; sound=Cue::Chime; }
        else if(r.lift) { airborne=false; safe=p; sound=Cue::Chime; }
        else { airborne=true; p.vz=-1.5; p.speed=rideSpeed*.75; }
    }
    return true;
}

// On a swing: it goes by itself, higher and higher, and leaning into it makes it higher still. Any other key and he
// jumps off, in front, wherever it is just then.
void Game::Swing(const Control& c,double dt)
{
    Pose& p=fleet[Foot];
    const Chute& r=chutes[riding];
    const Waypoint &back=r.line[0],&bar=r.line[1],&front=r.line[2];
    const double reach=max(.1,std::hypot(front.x-back.x,front.y-back.y)),fx=(front.x-back.x)/reach,fy=(front.y-back.y)/reach,rope=1.85;
    const double way=rideBack?-1.:1.;
    swung+=dt;
    const double pull=2.*9.81/rope,high=std::sqrt(rideSpeed*rideSpeed+pull*(1.-std::cos(ridden))),goal=std::sqrt(pull*(1.-std::cos(c.go>.2?.96:.72)));
    rideSpeed-=9.81/rope*std::sin(ridden)*dt;
    if(abs(rideSpeed)>.05) rideSpeed+=std::copysign(clamp((goal-high)*.35,-.5,.55),rideSpeed)*dt;
    ridden=clamp(ridden+rideSpeed*dt,-1.2,1.2);
    const double in=Ease(swung/.4),s=std::sin(ridden),k=std::cos(ridden);
    p.x=rideFrom.x+(bar.x+fx*s*rope-rideFrom.x)*in;
    p.y=rideFrom.y+(bar.y+fy*s*rope-rideFrom.y)*in;
    p.z=rideFrom.z+(bar.z-k*rope-rideFrom.z)*in;
    p.yaw=Wrap(p.yaw+Wrap(std::atan2(fy*way,fx*way)-p.yaw)*(1.-std::exp(-dt*9.)));
    p.pitch=ridden*way*in; p.speed=p.vz=0.;
    motion.gait=Approach(motion.gait,0.,dt*12.); motion.lean=Approach(motion.lean,0.,dt*4.);
    const bool pushes=c.go>.3,again=pushes && !leant;
    leant=pushes;
    if(swung<.5 || !(c.jump || c.use || c.brake>.3 || abs(c.steer)>.4 || again)) return;
    lastRide=riding; riding=-1;
    p.pitch=0.; airborne=true;
    p.speed=clamp(rideSpeed*way*rope*k,1.6,4.5);
    p.vz=max(0.,rideSpeed*rope*s)+2.;
    sound=Cue::Lift;
}

void Game::RoundTrip(const char* id)
{
    if(active!=Foot || riding>=0 || airborne) return;
    for(int i=0;i<int(chutes.size());i++) if(chutes[i].called && !std::strcmp(chutes[i].id,id)) {
        riding=i; rideBack=false; ridden=0.; rideSpeed=0.;
        rideFrom=fleet[Foot]; rideFrom.speed=0.; motion.landing=0.;
        sound=Cue::Chime;
        return;
    }
}

// On the throne: he turns round, sits down and stays there, with the hall in front of him, until he wants something else.
bool Game::Reign(const Control& c,double dt)
{
    if(throne<=0.) return false;
    Pose& me=fleet[Foot];
    const Spot3* s=nullptr;
    for(const Spot3& q:spots) if((!std::strcmp(q.id,"troon") || !std::strcmp(q.id,"bioscoop")) && std::hypot(me.x-q.x,me.y-q.y)<3. && abs(me.z-q.z)<1.5) s=&q;
    if(!s || swim || std::hypot(me.x-s->x,me.y-s->y)>3. || abs(me.z-s->z)>1.5) { throne=0.; return false; }
    if(throne>.8 && (c.go>.4 || c.brake>.4 || abs(c.steer)>.4)) {
        // Up, and one step forward: the way he came.
        throne=0.;
        hoistFrom=me; hoistTo=Pose{}; hoistTo.x=s->x; hoistTo.y=s->y; hoistTo.z=s->z; hoistTo.yaw=s->yaw;
        hoist=hoistTime=.4; hoistArc=.04;
        return true;
    }
    throne+=dt;
    const double k=clamp(throne/.6,0.,1.),soft=k*k*(3.-2.*k),deep=1.15;
    const double x=s->x-deep*std::cos(s->yaw),y=s->y-deep*std::sin(s->yaw);
    me.x=throneFrom.x+(x-throneFrom.x)*soft; me.y=throneFrom.y+(y-throneFrom.y)*soft; me.z=s->z;
    me.yaw=Wrap(throneFrom.yaw+Wrap(s->yaw-throneFrom.yaw)*soft);
    me.speed=me.vz=me.pitch=me.bank=0.; airborne=false; airTime=0.;
    motion.gait=0.; motion.lean*=std::exp(-dt*8.); motion.squat*=std::exp(-dt*8.);
    framing.hold=true; framing.x=x; framing.y=y; framing.z=s->z+1.25;
    framing.yaw=Wrap(s->yaw+Tau*.5); framing.tilt=-.03; framing.away=5.4;
    // In his cinema the camera looks along with him, over the back of his chair at the whole screen.
    if(!std::strcmp(s->id,"bioscoop")) { framing.x=x+2.*std::cos(s->yaw); framing.y=y+2.*std::sin(s->yaw); framing.z=s->z+1.95; framing.yaw=s->yaw; framing.tilt=-.02; framing.away=3.9; }
    return true;
}

// At the hockey table: his keys are his hand on the bat, and the picture looks over his head along the table.
void Game::Play(Control& c,double dt)
{
    Hockey& h=hockey;
    Pose& me=fleet[Foot];
    if(h.mine<0) h.Step(0.,0.,dt);
    if(reading.on) {
        // The book on the landing: left and right turn its leaves, every other key means enough.
        const double x=HomeX+1.95,y=HomeY-4.15;
        reading.at+=dt; reading.again=max(0.,reading.again-dt);
        if(active!=Foot || std::hypot(me.x-x,me.y-y)>3. || abs(me.z-HomeZ-5.)>1.5 || (reading.at>.5 && (c.use || c.jump || c.brake>.5))) { reading.on=false; c.use=c.jump=false; return; }
        if(abs(c.steer)<.3) reading.again=min(reading.again,.02);
        else if(reading.again<=0.) { const int to=std::max(0,std::min(reading.pages-1,reading.page+(c.steer>0.?1:-1))); reading.again=.75; reading.page=to; }
        const double k=1.-std::exp(-dt*9.);
        me.x+=(x-me.x)*k; me.y+=(y-me.y)*k; me.z=HomeZ+5.; me.yaw=Wrap(me.yaw-me.yaw*k);
        me.speed=me.vz=me.pitch=me.bank=0.; airborne=false; airTime=0.; motion.gait=0.;
        framing.hold=true; framing.x=HomeX+3.; framing.y=y; framing.z=HomeZ+5.4; framing.yaw=0.; framing.tilt=-1.12; framing.away=1.15;
        c.go=c.brake=c.steer=c.up=0.; c.use=c.jump=c.boost=c.build=c.horn=false;
        return;
    }
    if(h.mine<0) return;
    const double way=h.mine?-1.:1.,x=HomeX+Hockey::X-way*Hockey::Stand,y=HomeY+Hockey::Y;
    if(active!=Foot || swim || riding>=0 || std::hypot(me.x-x,me.y-y)>4. || abs(me.z-HomeZ)>1.5) { h.Leave(); return; }
    if((c.use || c.jump) && h.at>.5) {
        c.use=c.jump=false; h.Leave();
        me.speed=me.vz=0.; return;
    }
    h.Step(clamp(c.go-c.brake,-1.,1.),clamp(c.steer,-1.,1.),dt);
    const double k=1.-std::exp(-dt*9.);
    me.x+=(x-me.x)*k; me.y+=(y+h.side[h.mine].v*.62-me.y)*k; me.z=HomeZ;
    me.yaw=Wrap(me.yaw+Wrap((h.mine?Tau*.5:0.)-me.yaw)*k);
    me.speed=me.vz=me.pitch=me.bank=0.; airborne=false; airTime=0.;
    motion.gait=0.; motion.lean*=std::exp(-dt*8.); motion.squat*=std::exp(-dt*8.);
    framing.hold=true; framing.x=HomeX+Hockey::X-way*.18; framing.y=HomeY+Hockey::Y; framing.z=HomeZ+Hockey::Top;
    framing.yaw=h.mine?Tau*.5:0.; framing.tilt=-.76; framing.away=2.75;
    c.go=c.brake=c.steer=c.up=0.; c.use=c.jump=c.boost=c.build=c.horn=false;
}

// The nearest thing to do within reach.
void Game::Look()
{
    nook=-1;
    if(active!=Foot || airborne || riding>=0 || throne>0.) return;
    const Pose& p=fleet[Foot];
    double best=1.e9;
    for(int i=0;i<int(spots.size());i++) {
        const Spot3& s=spots[i];
        if(abs(p.x-s.x)>s.reach || abs(p.y-s.y)>s.reach || abs(p.z-s.z)>1.6) continue;
        const double d=std::hypot(p.x-s.x,p.y-s.y);
        if(d<s.reach && d<best) { best=d; nook=i; }
    }
}

// ---- The flying car

void Game::Shift(Kind next)
{
    form[active]=next;
    Motion fresh;
    fresh.path=motion.path; fresh.slip=motion.slip; fresh.steering=motion.steering; fresh.revs=motion.revs;
    motion=fresh;
    flip=false; flipClock=0.;
    run=Free;
}

// What it is where it stands now.
void Game::Shape(Vehicle v)
{
    Pose& p=fleet[v];
    const bool wet=p.z<1. && Surface(p.x,p.y)< -.34;
    form[v]=wet?Kind::Boat:Kind::Car;
    if(wet) p.z=.12;
}

void Game::TakeOff()
{
    if(!Shifter() || (Hovering() && airborne)) return;
    Pose& p=fleet[active];
    const bool wet=Sailing();
    Shift(Kind::Heli);
    airborne=true; autoLand=false; pause=0.;
    p.vz=max(p.vz,wet?6.5:7.5);
    p.bank=0.;
    hold=p.z+14.;
    if(wet) { spray=p; splash=max(splash,.5); }
    sound=Cue::Lift;
}

// Little differences in height between its wheels and its floats smooth out by themselves.
void Game::Fold(double dt)
{
    heave*=std::exp(-dt*4.5);
    if(Floater() && !Driving()) motion.slip*=std::exp(-dt*3.);
    Look();
}
