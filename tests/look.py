#!/usr/bin/env python3
# look.py BUILD: adds scenes with a free camera to the test program and builds it as BUILD/look, without touching tests/harness.cpp.
#   python3 tests/look.py build-test && build-test/look --out DIR --size 1280x720 look feet
# (BUILD: a folder made with -DGRIDLOCK_TESTS=ON.) Scenes: cab, night2, wreck (the taxi from all sides), speed (ms per picture), sway (does the car hop
# against the camera), feet (standing on cars), look, look2 (streets, walls, sidewalks, marble). spot() photographs any place, pose() the nearest cab.
import os, subprocess, sys
HELPERS = r"""
static Vehicle *myCab() { Vehicle *b=nullptr; float d=1e9f; for (auto &c:cars.v) if (c.on&&c.kind==VK_CAB&&len(c.p-hero.p)<d) d=len(c.p-hero.p), b=&c; return b; }
static void pose(Stage &s, const char *n, vec3 e, vec3 t, float fov=.75f) {
  Vehicle *c=myCab(); if(!c) return;
  View v=s.v; v.eye=c->p+qrot(c->q,e); v.at=c->p+qrot(c->q,t); v.fov=fov; v.live=false; v.dof=0; v.roll=0;
  for(int i=0;i<8;i++) game.draw(v,1/60.f,s.fb,s.w,s.h,1);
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
  for(int k=0;k<8;k++) game.draw(v,1/60.f,s.fb,s.w,s.h,1);
  s.shot(n);
}
static void spot(Stage &s, const char *n, vec3 at, float hour, vec3 eye, vec3 look, float fov=.95f, float wet=0) {
  s.play(at, 0, hour); if(wet>0){ gEnv.rain=wet*.6f; gEnv.wet=wet; } s.run(1.f,1);
  View v=s.v; v.eye=eye; v.at=look; v.fov=fov; v.live=false; v.dof=0; v.roll=0;
  for(int k=0;k<10;k++) game.draw(v,1/60.f,s.fb,s.w,s.h,1);
  s.shot(n);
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
subprocess.run(["ninja", "-C", build, "harness"], check=True, stdout=subprocess.DEVNULL)
cmds = subprocess.run(["ninja", "-C", build, "-t", "commands", "harness"], check=True, capture_output=True, text=True).stdout.splitlines()
obj = "CMakeFiles/harness.dir/tests/harness.cpp.o"
cc = next(c for c in cmds if c.endswith("tests/harness.cpp")).replace(root+"/tests/harness.cpp", build+"/look.cpp -I"+root+"/tests").replace(obj, "look.o")
ld = cmds[-1].replace(obj, "look.o").replace("-o harness", "-o look").replace("harness.dir/link.d", "look.d")
for c in (cc, ld): subprocess.run(c, shell=True, check=True, cwd=build)
