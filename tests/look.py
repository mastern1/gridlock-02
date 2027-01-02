#!/usr/bin/env python3
# look.py BUILD: adds scenes with a free camera to the test program and builds it as BUILD/look, without touching tests/harness.cpp.
#   python3 tests/look.py build-test && build-test/look --out DIR --size 1280x720 look feet
# (BUILD: a folder made with -DGRIDLOCK_TESTS=ON.) Scenes: cab, night2, wreck (the taxi from all sides), speed (ms per picture), sway (does the car hop
# against the camera), feet (standing on cars), soles, steps (walking close up), sunk (list of what is drawn above the ground), doors, stuff (wood, cloth, roofs),
# hero, hero2, chest, collar, carry, options (the main character in all poses), fight (two colours in one plane), clash (surfaces that fight for one place; clashes: at 120 corners of the city), windows (do window edges shimmer more than they must; as numbers and marked red in cl_*.png), shimmer, shimmerpics (what flickers while the camera creeps, see shimmer.h), falls (falling bodies in numbers, see falls.h), fallpics (the same in pictures), fallhero (the player falling, close up), shapes (are legs and waist bent as people can bend them), bench (what a picture costs, see bench.h), bodies (people made on the card against those of the processor), hiding (pictures with and without the people behind walls), ladders (can he climb every ladder out of the water), deck (holes in the carrier), front, quay (12th Avenue, the carrier, foam), kerbs (shop doors), tiles (what loading costs), look, look2 (streets, walls, sidewalks, marble). spot() photographs any place, pose() the nearest cab.
import os, subprocess, sys
HELPERS = r"""
#include <map>
#include <tuple>
#include <set>
#include <mutex>
#include "falls.h"
#include "bench.h"
#include "bodies.h"
#include "shimmer.h"
static Vehicle *myCab() { Vehicle *b=nullptr; float d=1e9f; for (auto &c:cars.v) if (c.on&&c.kind==VK_CAB&&len(c.p-hero.p)<d) d=len(c.p-hero.p), b=&c; return b; }
static void pose(Stage &s, const char *n, vec3 e, vec3 t, float fov=.75f) {
  Vehicle *c=myCab(); if(!c) return;
  View v=s.v; v.eye=c->p+qrot(c->q,e); v.at=c->p+qrot(c->q,t); v.fov=fov; v.live=false; v.dof=0; v.roll=0;
  for(int i=0;i<8;i++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1);
  glFinish(); s.shot(n);
}
static void around(Stage &s, const char *p) {
  std::string q=p;
  pose(s,(q+"_front").c_str(),q=="wreck"?vec3{3.6f,3.0f,1.6f}:vec3{4.9f,1.5f,4.0f},{.2f,.65f,0});
  pose(s,(q+"_rear").c_str(),{-4.9f,1.7f,-3.6f},{-.3f,.65f,0});
  pose(s,(q+"_side").c_str(),{.0f,1.1f,-6.2f},{0,.7f,0});
}
static void sway(Stage &s, const char *n, std::vector<int> beats) {
  s.drive(VK_SPORT, {300, 0, -200}, 13.f); s.run(.3f,1); { Vehicle &c=cars.v[hero.veh]; vec3 f=qrot(c.q,{1,0,0}); for(int i=1;i<9;i++) traffic.sweep(c.p+f*(i*18.f),16); }
  s.hold(K_UP, true); { Vehicle &c=cars.v[hero.veh]; c.v=qrot(c.q,{1,0,0})*38.f; } s.run(.5f,1);
  double hop=0, worst=0, back=0; float last=0; int k=0; double sum=0; vec3 lp;
  for (int i=0;i<75;i++) {
    const float dt = beats[i%beats.size()]/144.f;
    if (!W.hold) W.stream(hero.p, hero.v, true);
    View v=game.advance(dt,false); game.mix();
    const VehS &c=game.shown.veh_[game.shown.veh]; vec3 f=norm(flat(game.shown.vel));
    float d=dot(c.p-v.eye,f), go=dot(c.p-lp,f)-len(flat(game.shown.vel))*dt; 
    if(i>4){ double h=fabs(d-last); hop+=h; worst=std::max(worst,h); sum+=len(game.shown.vel); back=std::max(back,(double)fabs(go)); k++; }
    last=d; lp=c.p;
  }
  printf("SWAY %-22s speed %4.1f m/s: car against camera moves %.1f cm a picture on average, %.1f cm at worst; car against its own speed %.1f cm\n", n, sum/k, hop/k*100, worst*100, back*100);
  s.hold(K_UP,false);
}
static void stand(Stage &s, int kind, const char *n, float x, float z) {
  s.play({300, 0, -200}, 0, 13.f); for (auto &o:cars.v) if (o.on) cars.remove(o.id); vec3 d{1,0,0}; float t=0; const int l=gMap.nearest({300,0,-200},&t); vec3 q=gMap.at(l,t,&d); float yaw=atan2f(d.z,d.x);
  traffic.sweep(q,16); const int i=cars.spawn(kind,q,yaw); if(i<0) return; Vehicle &c=cars.v[i];
  if (n[0]=='d') { static vec3 dd[LN]; for (int k=0;k<LN;k++) dd[k]=latticeRest(c.s(),k/(LY*LZ),k/LZ%LY,k%LZ).y>c.s().cy+.1f?vec3{0,-.2f,0}:vec3{0,0,0}; c.dent=gDents.put(dd); }
  vec3 p=c.at({x, carArt.top(kind,x,z)+.06f, z}); player.toFoot(p,yaw+1.2f); hero.p=p; s.run(1.2f);
  vec3 lo=c.local(hero.p);
  printf("STAND %-10s x %.2f old %.3f real %.3f hero %.3f\n", n, x, bodyTop(kind,x), carArt.top(kind,x,z), lo.y);
  View v=s.v; v.eye=hero.p+vec3{1.3f,.55f,1.9f}; v.at=hero.p+vec3{0,.25f,0}; v.fov=.6f; v.live=false; v.dof=0;
  for(int k=0;k<8;k++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1);
  s.shot(n);
}
static void spot(Stage &s, const char *n, vec3 at, float hour, vec3 eye, vec3 look, float fov=.95f, float wet=0) {
  s.play(at, 0, hour); if(wet>0){ gEnv.rain=wet*.6f; gEnv.wet=wet; } s.run(1.f,1);
  View v=s.v; v.eye=eye; v.at=look; v.fov=fov; v.live=false; v.dof=0; v.roll=0;
  for(int k=0;k<10;k++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1);
  s.shot(n);
}
static void soles(Stage &s, const char *n, vec3 at, float hour) {  // the hero standing still, camera at his shoes
  s.play(at, 0, hour); s.run(2.f);
  const vec3 a=game.shown.sk.j[J_SOL], b=game.shown.sk.j[J_SOR]; auto top=[](vec3 q){ return W.drawn(q.x,q.z,W.ground(q.x,q.z,hero.p.y+.3f).y); };
  printf("SOLES %-9s hero %.3f drawn %.3f left sole %+.1f mm right %+.1f mm\n", n, hero.p.y, top(a), (a.y-top(a))*1000, (b.y-top(b))*1000);
  View v=s.v; v.eye=hero.p+vec3{.5f,.28f,.75f}; v.at=hero.p+vec3{0,.06f,0}; v.fov=.6f; v.live=false; v.dof=0; v.roll=0;
  for(int k=0;k<8;k++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1);
  s.shot(n);
}
// Every place in the city where something flat is drawn 3 to 70 mm above the ground that feet stand on, summed up by tile kind, material, colour and height.
static void sunk(Stage &) {
  std::map<std::string, std::pair<double, vec3>> all; std::mutex mx; std::atomic<int> next{0}; std::vector<std::thread> th;
  for (int t=0;t<4;t++) th.emplace_back([&]{
    for (int i; (i=next++)<(int)W.tile.size();) {
      auto k=std::make_unique<Kit>(); const Tile &t=*W.tile[i]; World::buildNear(t,*k);
      std::map<std::string, std::pair<double, vec3>> my; const Mesh &m=k->mesh;
      for (size_t q=0;q+2<m.i.size();q+=3) {
        const Vtx &a=m.v[m.i[q]], &b=m.v[m.i[q+1]], &c=m.v[m.i[q+2]]; vec3 n=cross(b.p-a.p,c.p-a.p); float A=len(n)*.5f; if (A<.004f||fabsf(n.y)<.98f*2*A||a.n.y<.5f) continue;
        vec3 p=(a.p+b.p+c.p)/3.f; if (p.y>3) continue; Ground g=k->ground(p.x,p.z,p.y+.002f); float h=p.y-g.y; if (h<.003f||h>.07f) continue;
        char s[96]; snprintf(s,sizeof s,"kind %2d mat %2d col %02x%02x%02x h %2.0f mm",(int)t.kind,a.m[0],a.c[0],a.c[1],a.c[2],h*1000);
        auto &e=my[s]; e.first+=A; e.second=p;
      }
      std::lock_guard<std::mutex> l(mx); for (auto &e:my) all[e.first].first+=e.second.first, all[e.first].second=e.second.second;
    } });
  for (auto &t:th) t.join();
  for (auto &e:all) if (e.second.first>.5) printf("SUNK %8.1f m2  %s  at %.1f %.3f %.1f\n", e.second.first, e.first.c_str(), e.second.second.x, e.second.second.y, e.second.second.z);
}
// The main character from around, at eye level. at: where the camera looks above his feet, d: how far, turn: 0 from the front.
static void portrait(Stage &s, const char *n, float turn, float d, float at, float up=0, float fov=.5f) {
  const vec3 F=yawDir(hero.yaw+turn), c=game.shown.sk.j[J_PELVIS]*1.f; vec3 q{c.x, game.shown.pos.y+at, c.z};
  View v=s.v; v.eye=q+F*d+vec3{0,up,0}; v.at=q; v.fov=fov; v.live=false; v.dof=0; v.roll=0;
  for(int k=0;k<6;k++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1);
  s.shot(n);
}
// Two different colours drawn in exactly the same plane, over each other, up to 4.5 m high: they flicker, or one cuts into the other.
static void fight(Stage &) {
  struct T { vec3 a,b,c; int ax; float d; uint8_t col[3], mat; bool up; }; struct E { int n=0; double area=0; vec3 at; };
  std::map<std::string, E> all; std::mutex mx; std::atomic<int> next{0}; std::vector<std::thread> th;
  for (int w=0;w<4;w++) th.emplace_back([&]{ for (int i; (i=next++)<(int)W.tile.size();) {
    auto k=std::make_unique<Kit>(); World::buildNear(*W.tile[i],*k); const Mesh &m=k->mesh; std::map<std::tuple<int,int,int,int>, std::vector<T>> g; std::map<std::string,E> my;
    for (size_t q=0;q+2<m.i.size();q+=3) { const Vtx &A=m.v[m.i[q]],&B=m.v[m.i[q+1]],&C=m.v[m.i[q+2]]; vec3 n=cross(B.p-A.p,C.p-A.p); float l=len(n); if (l<.003f) continue; n=n/l; int ax=fabsf(n.x)>.9999f?0:fabsf(n.y)>.9999f?1:fabsf(n.z)>.9999f?2:-1; vec3 c=(A.p+B.p+C.p)/3.f;
      if (ax<0||c.y>4.5f||A.m[0]==M_SIGN||A.m[0]==M_LEAF) continue; float d=ax==0?A.p.x:ax==1?A.p.y:A.p.z; T t{A.p,B.p,C.p,ax,d,{A.c[0],A.c[1],A.c[2]},A.m[0],(ax==0?A.n.x:ax==1?A.n.y:A.n.z)>0};
      float lx=std::min({A.p.x,B.p.x,C.p.x}),hx=std::max({A.p.x,B.p.x,C.p.x}),lz=std::min({A.p.z,B.p.z,C.p.z}),hz=std::max({A.p.z,B.p.z,C.p.z}); if (hx-lx>60||hz-lz>60) continue;
      for (int x=(int)floorf(lx/2);x<=(int)floorf(hx/2);x++) for (int z=(int)floorf(lz/2);z<=(int)floorf(hz/2);z++) g[{ax,(int)lroundf(d*1000),x,z}].push_back(t); }
    auto in=[](const T &t, vec3 p){ auto f=[&](vec3 v){ return t.ax==0?vec2{v.y,v.z}:t.ax==1?vec2{v.x,v.z}:vec2{v.x,v.y}; }; vec2 a=f(t.a),b=f(t.b),c=f(t.c),q=f(p); float u=(b.x-a.x)*(q.y-a.y)-(b.y-a.y)*(q.x-a.x),v=(c.x-b.x)*(q.y-b.y)-(c.y-b.y)*(q.x-b.x),w=(a.x-c.x)*(q.y-c.y)-(a.y-c.y)*(q.x-c.x); return (u>1e-5f&&v>1e-5f&&w>1e-5f)||(u<-1e-5f&&v<-1e-5f&&w<-1e-5f); };
    for (auto &e:g) for (size_t a=0;a<e.second.size();a++) for (size_t b=0;b<e.second.size();b++) { const T &s=e.second[a],&t=e.second[b]; if (a==b||s.up!=t.up) continue; int dc=abs(s.col[0]-t.col[0])+abs(s.col[1]-t.col[1])+abs(s.col[2]-t.col[2]); if (dc<24) continue;
      vec3 c=(s.a+s.b+s.c)/3.f; float A=len(cross(s.b-s.a,s.c-s.a))*.5f; if (!in(t,c)||A<.004f) continue; char n[120]; snprintf(n,sizeof n,"axis %c mat %2d %02x%02x%02x inside mat %2d %02x%02x%02x","xyz"[s.ax],s.mat,s.col[0],s.col[1],s.col[2],t.mat,t.col[0],t.col[1],t.col[2]); auto &o=my[n]; o.n++; o.area+=A; o.at=c; }
    std::lock_guard<std::mutex> l(mx); for (auto &e:my) all[e.first].n+=e.second.n, all[e.first].area+=e.second.area, all[e.first].at=e.second.at; } });
  for (auto &t:th) t.join(); int n=0; double ar=0; for (auto &e:all) { n+=e.second.n; ar+=e.second.area; printf("FIGHT %4d x %6.2f m2 %s at %.2f %.2f %.2f\n",e.second.n,e.second.area,e.first.c_str(),e.second.at.x,e.second.at.y,e.second.at.z); } printf("FIGHTS %d pieces, %.0f m2\n",n,ar);
}
"""
SCENES = r"""
    {"cab", [](Stage &s) { s.drive(VK_CAB, {300, 0, -200}, 13.f); s.run(1.5f); around(s,"day"); pose(s,"near",{-2.4f,1.25f,2.6f},{.2f,.9f,0},.8f); pose(s,"far",{32,2.2f,-1.5f},{0,.7f,0},.14f); pose(s,"mid",{13,1.9f,-1.5f},{0,.7f,0},.8f); pose(s,"light",{35,2.4f,-1.5f},{0,.7f,0},.55f); 
}},
    {"night2", [](Stage &s) { s.drive(VK_CAB, {300, 0, -200}, 21.5f); s.run(1); s.hold(K_DOWN,true); s.run(.4f); around(s,"night"); s.hold(K_DOWN,false); }},
    {"wreck", [](Stage &s) { s.drive(VK_CAB, {300, 0, -200}, 13.f); s.hold(K_UP,true); s.run(5); s.hold(K_RIGHT,true); s.run(1.2f); s.hold(K_RIGHT,false); s.run(2); s.hold(K_UP,false); s.run(1); Vehicle*c=myCab(); printf("broken %x loose %x\n",c->broken,c->loose); around(s,"wreck");}},
    {"speed", [](Stage &s) { s.drive(VK_CAB, {300, 0, -200}, 13.f); s.hold(K_UP,true); s.run(3); glFinish(); s.spent=0; int f=s.frames; s.run(6,360); printf("SPEED %.2f ms per picture and step, %d frames\n", s.spent/(s.frames-f)*1000, s.frames-f); s.hold(K_UP,false);}},
    {"sway", [](Stage &s) { sway(s,"even 72",{2}); sway(s,"even 144",{1}); sway(s,"1-2 mixed",{2,2,1,2,2,2,1}); sway(s,"2-3 mixed",{2,3,2,2,3,2}); sway(s,"hitch",{2,2,2,2,2,2,5}); }},
    {"feet", [](Stage &s) { stand(s,VK_SEDAN,"g_sedan",1.8f,.3f); stand(s,VK_SPORT,"g_sport",1.5f,.2f); stand(s,VK_SPORT,"g_sportroof",-.4f,.2f); stand(s,VK_COMPACT,"g_pico",1.3f,.1f); stand(s,VK_MUSCLE,"g_muscle",-2.f,.3f); stand(s,VK_LIMO,"g_limo",0,.2f); stand(s,VK_CAB,"d_cab",-.7f,.2f); stand(s,VK_SEDAN,"d_sedan",1.7f,.2f); }},
    {"soles", [](Stage &s) { soles(s,"s_street",{300,0,-226},13); soles(s,"s_walk",{303,0,-220},13); soles(s,"s_plaza",{735,0,-190},12); soles(s,"s_avenue",{140,0,-40},15); soles(s,"s_park",{100,0,-900},15); }},
    {"sunk", sunk}, {"fight", fight}, {"falls", falls::all}, {"bench", bench::all}, {"shimmer", shimmer::all}, {"clash", shimmer::clash}, {"windows", shimmer::windows}, {"ladders", water::climb}, {"rungs", water::rungs}, {"swim", water::stroke}, {"deck", water::deck}, {"at", shimmer::at}, {"clashes", shimmer::everywhere}, {"dots", shimmer::dots}, {"shimmerpics", shimmer::pictures}, {"bodies", bodies::all}, {"hiding", bodies::hiding}, {"falls2", falls::effects}, {"fallpics", falls::pictures}, {"fallhero", falls::heroes}, {"shapes", falls::shapes}, {"cabs", falls::cabs},
    {"tiles", [](Stage &) {  // what a worker needs for a tile
      double sum=0, all=0, worst=0; size_t n=0;
      for (size_t i=0;i<W.tile.size();i+=7) { Tile &t=*W.tile[i]; auto a=std::chrono::steady_clock::now(); std::unique_ptr<Kit> k(W.assemble(t)); auto b=std::chrono::steady_clock::now(); Overlay o; o.build(*k,t.x0,t.x1,t.z0,t.z1);
        auto c=std::chrono::steady_clock::now(); double x=std::chrono::duration<double,std::milli>(c-b).count(); all+=std::chrono::duration<double,std::milli>(b-a).count(); sum+=x; worst=std::max(worst,x); n+=o.tri.size()*12; }
      const size_t k=(W.tile.size()+6)/7; printf("TILES %zu: building %.1f ms each, overlay %.1f ms, at worst %.1f; %zu KB each\n", k, all/k, sum/k, worst, n/k/1024);
    }},
    {"hero", [](Stage &s) {
      s.play({303,0,-220},0,13); for (auto &q:life.npc) q.on=false; s.run(1.f);
      portrait(s,"h_front",.5f,2.6f,.95f,.2f,.75f); portrait(s,"h_back",2.6f,2.6f,.95f,.2f,.75f); portrait(s,"h_face",.35f,.75f,1.60f,0,.55f); portrait(s,"h_side",1.57f,.9f,1.55f,0,.6f);
      portrait(s,"h_feet",.7f,1.2f,.2f,.5f,.6f); portrait(s,"h_chest",-.6f,1.1f,1.2f,.1f,.7f);
      s.hold(K_UP,true); s.run(1.3f); portrait(s,"h_run",.0f,3.f,.9f,.3f,.6f); portrait(s,"h_run2",1.57f,3.f,.9f,.3f,.6f); s.hold(K_MANUAL,true); s.run(1.2f); portrait(s,"h_sprint",-1.2f,3.f,.9f,.3f,.6f); s.hold(K_UP,false); s.hold(K_MANUAL,false);
    }},
    {"hero2", [](Stage &s) {  // the same in other poses: on the board, on two wheels, at the wheel, aiming, crouching, falling
      auto bare=[]{ for (auto &q:life.npc) q.on=false; };
      s.board({-33,0,-1},0,13); bare(); s.hold(K_UP,true); s.run(1.6f); s.hold(K_UP,false); portrait(s,"p_skate",.9f,2.8f,.9f,.3f,.65f); s.hold(K_OLLIE,true); s.run(.35f); s.hold(K_OLLIE,false); s.run(.28f); portrait(s,"p_ollie",1.2f,2.8f,.9f,.2f,.65f);
      s.drive(VK_BMX,{300,0,-200},13.f); bare(); s.hold(K_UP,true); s.run(1.f); s.hold(K_UP,false); portrait(s,"p_bmx",1.1f,2.8f,.9f,.3f,.7f);
      s.drive(VK_CHOPPER,{300,0,-200},13.f); bare(); s.run(.6f); portrait(s,"p_moto",.8f,2.8f,.9f,.4f,.7f);
      s.drive(VK_SPORT,{300,0,-200},13.f); bare(); s.run(.6f); portrait(s,"p_car",-.6f,2.4f,.6f,.5f,.6f);
      s.play({303,0,-220},0,13); bare(); s.run(.5f); hero.weapon=WP_PISTOL; s.hold(K_AIM,true); s.run(.8f); portrait(s,"p_aim",.6f,2.2f,1.1f,.2f,.7f); portrait(s,"p_hand",.9f,.75f,1.35f,.1f,.5f); s.hold(K_AIM,false); hero.weapon=WP_BAT; s.run(.6f); portrait(s,"p_back",3.4f,2.f,.95f,.2f,.7f); { const vec3 q=game.shown.sk.j[J_HAL]; View v=s.v; v.eye=q+yawDir(hero.yaw+.9f)*.5f+vec3{0,.12f,0}; v.at=q-vec3{0,.06f,0}; v.fov=.6f; v.live=false; v.dof=0; v.roll=0; for(int k=0;k<6;k++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1); s.shot("p_palm"); } portrait(s,"p_bat",.5f,2.2f,.9f,.2f,.75f); hero.weapon=WP_FISTS;
      s.hold(K_X,true); s.run(.8f); portrait(s,"p_sneak",1.0f,2.4f,.7f,.3f,.7f); s.hold(K_X,false); s.run(.4f); s.tap(K_KICK); s.run(.12f); portrait(s,"p_punch",.8f,2.2f,1.f,.2f,.75f); s.run(.6f); s.tap(K_OLLIE); s.run(.3f); portrait(s,"p_jump",.9f,2.6f,.9f,.2f,.7f); s.run(1.f);
      gEnv.hour=22.5f; s.run(.3f); portrait(s,"p_night",.5f,2.4f,.95f,.2f,.7f); gEnv.hour=13;
      player.thrown({2.f,2.5f,1.f},{0,0,0},-1); s.run(1.2f); portrait(s,"p_fall",.9f,2.4f,.3f,.9f,.75f);
    }},
    {"chest", [](Stage &s) {  // his figure from the side, the front and at an angle
      s.play({303,0,-220},0,13); for (auto &q:life.npc) q.on=false; s.run(1.f); portrait(s,"c_front",.0f,1.9f,1.15f,.0f,.6f); portrait(s,"c_side",1.57f,1.9f,1.15f,.0f,.6f); portrait(s,"c_half",.8f,1.9f,1.15f,.0f,.6f);
      s.hold(K_UP,true); s.run(1.3f); portrait(s,"c_run",1.57f,2.2f,1.05f,.0f,.6f); s.hold(K_UP,false);
      s.board({-33,0,-1},0,13); s.hold(K_UP,true); s.run(1.6f); s.hold(K_UP,false); portrait(s,"c_skate",.9f,2.4f,1.f,.1f,.65f);
    }},
    {"options", [](Stage &s) {  // both sheets of the options, and wet ground with and without reflections
      const float bx=bwayX(60); spot(s,"o_wet",{bx,0,60},21.5f,{bx,1.7f,96},{bx-2,3.f,30},.9f,1); R.screenMirrors=false; spot(s,"o_dull",{bx,0,60},21.5f,{bx,1.7f,96},{bx-2,3.f,30},.9f,1); R.screenMirrors=true;
      s.tap(K_PAUSE); front.go(Front::OPTIONS); s.run(.5f); s.shot("o_game"); for (int i=0;i<7;i++) s.tap(K_DOWN); front.hz=144; s.tap(K_RIGHT); s.tap(K_RIGHT); front.meter=true; front.speed={72,6.1f,5.5f}; s.run(.3f); s.shot("o_picture");
      s.tap(K_DOWN); s.tap(K_RIGHT); s.tap(K_DOWN); s.tap(K_RIGHT); s.run(.2f); s.shot("o_picture2"); for (int i=0;i<2;i++) s.tap(K_DOWN); s.run(.2f); s.shot("o_wrap"); front.mirrors=true; front.meter=false; front.sharp=0; front.beats=0;
    }},
    {"collar", [](Stage &s) {  // the neck of the tee close up, and its hem
      s.play({303,0,-220},0,13); for (auto &q:life.npc) q.on=false; s.run(1.f); portrait(s,"n_front",.0f,.8f,1.42f,.12f,.55f); portrait(s,"n_half",.8f,.8f,1.42f,.12f,.55f); portrait(s,"n_side",1.57f,.8f,1.42f,.12f,.55f); portrait(s,"n_back",3.14f,.8f,1.42f,.12f,.55f);
      portrait(s,"n_hem",.5f,1.6f,.85f,.1f,.6f); portrait(s,"n_hemback",3.6f,1.6f,.85f,.1f,.6f);
      s.hold(K_UP,true); s.run(1.3f); portrait(s,"n_run",2.6f,1.f,1.40f,.12f,.6f); s.hold(K_UP,false);
    }},
    {"carry", [](Stage &s) {  // the board under his arm
      s.play({303,0,-220},0,13); for (auto &q:life.npc) q.on=false; s.run(1.f); portrait(s,"b_front",.0f,2.f,1.0f,.0f,.7f); portrait(s,"b_left",-1.2f,2.f,1.0f,.1f,.7f); portrait(s,"b_side",1.57f,2.f,1.0f,.0f,.7f); portrait(s,"b_back",3.0f,2.f,1.0f,.1f,.7f); portrait(s,"b_hand",-.7f,.9f,.95f,.1f,.6f);
      s.hold(K_UP,true); s.run(1.2f); for (int i=0;i<3;i++) { s.run(.13f); portrait(s,(std::string("b_run")+char('0'+i)).c_str(),i==1?.0f:-1.0f,2.2f,1.f,.0f,.7f); } s.hold(K_UP,false);
    }},
    {"front", [](Stage &s) {  // the foot and the head of shop fronts beside their doors, old block and city
      const vec3 P[]={{104,0,9.5f},{-26,0,-9},{118,0,9.5f},{560,0,-155},{140,0,9.5f},{-12,0,-9}};
      int i=0; for (vec3 p:P) { const float o=p.z>0?1.f:-1.f; vec3 e=p; char n[8]; for (int k=0;k<2;k++) { snprintf(n,8,"f%d%c",i,k?'t':'b'); spot(s,n,p,13,{e.x-1.6f,k?1.9f:1.1f,e.z+(o>0?-1.f:1.f)},{e.x+1.2f,k?2.9f:.35f,e.z+o*3.f},.85f); } i++; }
    }},
    {"quay", [](Stage &s) {  // 12th Avenue and the carrier: corner stones, shutters with graffiti, the deck, foam at the wall
      spot(s,"q_corner",{-436,0,-10},13,{-433,1.9f,-22},{-426,1.9f,-14},.9f); spot(s,"q_shut",{-434,0,40},13,{-436,1.8f,58},{-426,1.6f,44},1.f); spot(s,"q_shut2",{-434,0,-50},13,{-436,1.8f,-60},{-426,1.6f,-46},1.f);
      spot(s,"q_deck",{-600,15.2f,40},13.3f,{-590,17.5f,44},{-612,14,24},.9f); spot(s,"q_stern",{-512,15.2f,50},12,{-506,16.8f,66},{-520,14.6f,56},.9f);
      spot(s,"q_foam",{-500,0,20},12.5f,{-483,3.2f,27},{-478,-2,32},.9f); spot(s,"q_foam2",{-500,0,20},12.5f,{-500,5,26},{-480,-2,40},.9f); spot(s,"q_foam3",{-470,0,80},9,{-474,2,80},{-480,-2.5f,60},.9f);
    }},
    {"kerbs", [](Stage &s) {  // corners beside the doors, close
      spot(s,"k0",{-26,0,-9},13,{-25.2f,1.2f,-9.6f},{-26.2f,.7f,-12.2f},.7f); spot(s,"k1",{-26,0,-9},13,{-25.6f,1.6f,-9.4f},{-25.9f,3.3f,-12.2f},.9f); spot(s,"k2",{-26,0,-9},13,{-23.4f,1.7f,-9.2f},{-21.5f,3.2f,-12.2f},.9f);
      spot(s,"k3",{567,0,-154},13,{567.6f,1.2f,-155.6f},{568.6f,.7f,-159},.8f); spot(s,"k4",{567,0,-154},13,{566.6f,1.6f,-154.6f},{568.4f,3.2f,-159},.8f); spot(s,"k5",{104,0,9.5f},13,{103.4f,1.6f,8.4f},{104.6f,3.1f,12},.9f);
    }},
    {"stuff", [](Stage &s) {  // wood, metal, bark, cloth, roofs
      spot(s,"wood",{-17,0,12},13,{-20,1.6f,10},{-17,.4f,15},.8f);
      spot(s,"bark",{303,0,-220},13,{303.5f,1.6f,-222.8f},{305.6f,.9f,-221.2f},.8f);
      spot(s,"park",{300,0,-560},14,{300,1.7f,-560},{310,1,-566});
      spot(s,"crowd",{480,0,-6},13,{478,1.6f,-7},{486,1.1f,-9},.6f);
      spot(s,"crowd2",{120,0,-8},15,{118,1.6f,-8.6f},{128,1,-9},.5f);
      spot(s,"roof",{300,0,-226},14,{300,46,-226},{340,20,-200});
      spot(s,"escape",{880,0,40},16,{872,1.7f,38},{880,7,46});
      spot(s,"tree",{104,0,9.5f},13,{102,1.5f,9.4f},{100.4f,1.f,6.5f},.8f);
      spot(s,"bench",{620,0,-560},13,{620,1.7f,-560},{626,.5f,-566});
      spot(s,"pier",{-520,0,300},15,{-520,1.7f,300},{-540,.5f,310});
      spot(s,"scaf",{-33,0,-1},13,{-31,1.6f,-8},{-24,1.6f,-12});
    }},
    {"doors", [](Stage &s) {
      spot(s,"d1",{303,0,-220},13,{304,1.7f,-223.5f},{307,.1f,-215});
      spot(s,"d2",{330,0,-220},13,{331,1.7f,-223.5f},{334,.1f,-215});
      spot(s,"d3",{360,0,-220},13,{361,1.7f,-223.5f},{364,.1f,-215});
      spot(s,"d4",{303,0,-232},13,{304,1.7f,-229},{307,.1f,-238});
      spot(s,"d5",{330,0,-232},13,{331,1.7f,-229},{334,.1f,-238});
      spot(s,"d6",{-33,0,-10},13,{-33,1.7f,-7},{-30,.1f,-14});
      spot(s,"d7",{100,0,8},13,{101,1.7f,4},{104,.1f,12});
      spot(s,"m1",{104,0,9.5f},13,{104.2f,1.5f,7.6f},{105.3f,.1f,11.6f},.8f);
      spot(s,"m2",{-24,0,-9.5f},13,{-26,1.4f,-9},{-25,.1f,-12.4f},.8f);
      spot(s,"m3",{560,0,-155},13,{560,1.5f,-155},{561.5f,.1f,-160},.9f);
      spot(s,"m4",{318,0,-219},13,{321,1.4f,-217},{322.2f,.1f,-214},.9f);
      spot(s,"d8",{560,0,-150},13,{561,1.7f,-148},{564,.1f,-160});
    }},
    {"steps", [](Stage &s) {  // walking and running, camera at the shoes, one picture every few steps of the clock
      for (int run=0; run<2; run++) {
        s.play({300,0,-222},0,13); for (auto &q:life.npc) q.on=false; s.hold(K_UP,true); if (run) s.hold(K_MANUAL,true); s.run(1.2f);
        for (int i=0;i<6;i++) { s.run(run?.075f:.11f); vec3 F=yawDir(hero.yaw), R_=cross(F,vec3{0,1,0}); View v=s.v; v.eye=hero.p+R_*1.5f+vec3{0,.35f,0}; v.at=hero.p+vec3{0,.25f,0}; v.fov=.75f; v.live=false; v.dof=0; v.roll=0;
          for(int k=0;k<4;k++) game.draw(v,1/60.f,{s.fb, s.w, s.h},1); s.shot(((run?"r":"w")+std::to_string(i)).c_str()); }
        s.hold(K_UP,false); s.hold(K_MANUAL,false);
      }
    }},
    {"look2", [](Stage &s) {
      spot(s,"side",{303,0,-220},13,{303,1.5f,-220.5f},{306,0,-218.6f});
      spot(s,"stone",{318,0,-219},13,{316,1.7f,-219.5f},{322,2.6f,-214});
      spot(s,"lobby",{745,0,-266},14,{744,1.7f,-262},{757,2.6f,-268});
      spot(s,"plaza",{735,0,-190},12,{736,1.7f,-196},{727,.6f,-190});
      spot(s,"times",{470,0,0},13,{470,1.7f,2},{500,6,-20});
      spot(s,"east",{880,0,40},16,{880,1.7f,40},{920,5,30});
    }},
    {"look", [](Stage &s) {
      spot(s,"street",{300,0,-226},13,{300,1.7f,-226},{340,2.2f,-219});
      spot(s,"wall",{303,0,-220},13,{303,1.7f,-221.5f},{311,2.2f,-214});
      spot(s,"ground",{300,0,-226},13,{300,1.3f,-226},{303.5f,0,-224.6f});
      spot(s,"block",{-33,0,-1},11,{-33,1.6f,-1},{0,2,4});
      spot(s,"avenue",{120,0,-8},15,{120,1.7f,-8},{140,4,-40});
      spot(s,"midtown",{260,0,10},12,{260,1.7f,10},{300,6,-6});
      spot(s,"rain",{260,0,10},21,{260,1.7f,10},{300,3,-6},.95f,1);
      spot(s,"high",{300,0,-226},14,{300,28,-226},{380,8,-190});
    }},
"""
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); build = os.path.abspath(sys.argv[1])
s = open(root+"/tests/harness.cpp").read(); mark = "static const Act SCENES[] = {"
assert s.count(mark) == 1
open(build+"/look.cpp", "w").write(s.replace(mark, HELPERS+mark+SCENES))
r = subprocess.run(["ninja", "-C", build, "harness"], capture_output=True, text=True)
if r.returncode: sys.exit(r.stdout[-6000:])
cmds = subprocess.run(["ninja", "-C", build, "-t", "commands", "harness"], check=True, capture_output=True, text=True).stdout.splitlines()
obj = "CMakeFiles/harness.dir/tests/harness.cpp.o"
cc = next(c for c in cmds if c.endswith("tests/harness.cpp")).replace(root+"/tests/harness.cpp", build+"/look.cpp -I"+root+"/tests").replace(obj, "look.o")
ld = cmds[-1].replace(obj, "look.o").replace("-o harness", "-o look").replace("harness.dir/link.d", "look.d")
for c in (cc, ld): subprocess.run(c, shell=True, check=True, cwd=build)
