#include "render/shaders.h"

const char *GLSL_COMMON = R"GLSL(
layout(std140) uniform Frame{ mat4 uSh[4]; vec4 uPal[18],uPud[16],uRip[8]; vec4 uSunT,uSunC,uSky,uMoon,uEnvA,uEnvB,uGridP,uFog,uRainP; mat4 uRainM; };
#define uSun uSunT.xyz
#define uTime uSunT.w
#define uSunCol uSunC.rgb
#define uExp uSunC.a
#define uNight uEnvA.x
#define uWet uEnvA.y
#define uRain uEnvA.z
#define uHomes uEnvA.w
#define uOffice uEnvB.x
#define uGain uEnvB.y
#define uCloud uEnvB.z
#define uNPud int(uEnvB.w)
uniform vec3 uCam; uniform vec2 uRes; uniform sampler2D uNoise,uLDat; uniform usampler2D uLIdx;
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float nsl(vec2 p,float l){return textureLod(uNoise,p,l).r;}
float lum(vec3 c){return dot(c,vec3(.25,.66,.09));}
float toSun(vec3 d){ return dot(normalize(d.xz+1e-5),normalize(uSky.xz+1e-5))*.5+.5; }      // 1 towards the sun's side of the horizon, 0 away from it
vec3 hazeCol(vec3 d){ float az=toSun(d); return mix(uPal[7].rgb,uPal[6].rgb,az*az*az); }
vec3 skyCol(vec3 d){
  float h=clamp(d.y,0.,1.), s=max(dot(d,uSky.xyz),0.), az=toSun(d), a3=az*az*az;
  vec3 c=mix(mix(uPal[1].rgb,uPal[0].rgb,a3),mix(uPal[3].rgb,uPal[2].rgb,a3*az),smoothstep(0.,.26,h)); c=mix(c,uPal[4].rgb,smoothstep(.12,.80,h));
  return c+uPal[5].rgb*(pow(s,7.)*.42+pow(s,80.)*1.1);
}
// What a shiny surface at height y sees: sky, plus a believable street canyon near the horizon with its windows lit at night.
vec3 envAt(vec3 d,float rough,float y){
  vec3 c=skyCol(vec3(d.x,abs(d.y),d.z));
  float az=atan(d.z,d.x)*9.; float id=floor(az); float top=(.16+.34*h11(id+3.))/(1.+max(y-6.,0.)*.016);
  float w=mix(.004,.25,rough), b=1.-smoothstep(top-w,top+w,d.y);
  vec2 g=vec2(fract(az)*5.,d.y*34.); vec2 f=abs(fract(g)-.5);
  float win=smoothstep(.36+rough*.5,.30-rough*.8,max(f.x,f.y))*(1.-smoothstep(.05,.4,rough)), lit=step(1.-uHomes*.45,h21(floor(g)+id));
  vec3 bc=mix(vec3(.15,.11,.09),vec3(.22,.19,.17),h11(id))*uPal[16].w; bc=mix(bc,vec3(.07,.09,.13)*uPal[16].w,win*.7);
  bc*=.65+.75*max(dot(normalize(d.xz+1e-4),-normalize(uSky.xz+1e-5)),0.); bc+=vec3(.55,.36,.20)*uGain*mix(uHomes*.10,win*lit*.5,1.-smoothstep(.05,.4,rough));
  c=mix(c,bc,b);
  if(d.y<0.) c=mix(c,uPal[16].rgb,smoothstep(0.,-.12-rough*.3,d.y));
  return c;
}
// Aerial perspective: a light, height-dependent haze. A kilometre of street stays readable; rain and fog thicken it.
float hazeAmt(vec3 p){ vec3 v=p-uCam; float d=length(v),k=v.y/uFog.y,h=exp(-max(uCam.y,0.)/uFog.y)*(abs(k)>.001?(1.-exp(-k))/k:1.); return 1.-exp(-d*uFog.x*h-uFog.z*(1.-exp(-d/170.))*min(h,1.)); }
vec3 fogged(vec3 c,vec3 p){ return mix(c,hazeCol(p-uCam),min(hazeAmt(p),.97)); }
// ---- lamps, headlights, sirens, neon. Each cell of a map-aligned grid lists the lights that reach it, strongest first ----
void lamps(vec3 p,vec3 n,vec3 v,float rough,float wrap,inout vec3 dif,inout vec3 spe){
  if(uGridP.w<.5) return; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return; float a=max(rough*rough,.02),a2=a*a;
  for(int k=0;k<16;k++){ uint q=texelFetch(uLIdx,ivec2(c.x*4+(k>>2),c.y),0)[k&3]; if(q==0u) return; int i=int(q)-1;
    vec4 A=texelFetch(uLDat,ivec2(0,i),0); vec3 L=A.xyz-p; float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; vec4 B=texelFetch(uLDat,ivec2(1,i),0); L*=inversesqrt(d2+1e-4);
    float at=w*w/(1.+d2*A.w*7.),gz=.22,hi=24.; if(B.w>0.){ vec4 D=texelFetch(uLDat,ivec2(2,i),0); float c=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?c*c*(1.8-.8*c)*mix(1.,.16,smoothstep(-.015,.07,-L.y)):smoothstep(0.,.45,c); if(D.w>.5){ gz=.12; hi=7.; at*=min(1.,.2+d2*.02)*mix(.36,1.,abs(n.y)); } } if(at<.002) continue;      // a headlight is brightest in its middle, fades out sideways and is cut off above the lamp, so that it lights the road and not the faces
    float nl=dot(n,L); if(B.w>0.) nl=mix(nl,1.,gz*step(0.,nl)); dif+=B.rgb*(at*max((nl+wrap)/(1.+wrap),0.));
    if(rough<.8){ vec3 H=normalize(L+v); float nh=clamp(dot(n,H),0.,1.),dd=nh*nh*(a2-1.)+1.; spe+=B.rgb*(at*min(a2/(dd*dd),hi)*.25*clamp(nl,0.,1.)*(.04+.96*pow(1.-clamp(dot(v,H),0.,1.),5.))); } }
}
// The city's street lamps beyond the reach of real lights: pools along the kerbs, seen from afar as strings of orange. x: strength at p
float lampGlow(vec3 p){ float d=length(p.xz-uCam.xz),f=smoothstep(120.,175.,d); if(f<=0.||uNight<=.01) return 0.; vec2 q=p.xz; float in_=step(-478.,q.x)*step(q.x,1908.),lo=in_>0.?p.y:q.x<-1370.?p.y-40.:p.y-2.; f*=mix(.14,1.,in_); float r=(.55+.45*cos(q.x*.2417))*(.55+.45*cos(q.y*.2417)); return f*uNight*exp(-max(lo-1.,0.)*.13)*mix(.45,.35+r,exp(-d*.0018)); }
// ---- rain lying on the ground. x: damp, y: standing water, z: depth ----
vec3 pools(vec2 p){ if(uWet<.01) return vec3(0.); float n=nsl(p*.021,1.)*.55+nsl(p*.093+.31,1.)*.45; return vec3(uWet,smoothstep(.565,.625,n+uWet*.055)*smoothstep(.15,.7,uWet),clamp((n-.55)*6.,0.,1.)); }
vec2 dropRings(vec2 p,float cell,float rate){      // slope of small rings from scattered falling drops
  vec2 g=vec2(0.); for(int k=0;k<3;k++){ vec2 q=p/cell+float(k)*7.31; vec2 gi=floor(q); float s=h21(gi+float(k)*13.),t0=uTime*rate+s*7.,t=fract(t0); vec2 dv=(fract(q)-.5-(h22(gi+floor(t0)*3.7)-.5)*.5)*cell; float r=length(dv),x=(r-t*cell*.46)/(cell*.075);
    g+=dv/(r+1e-3)*cos(x*2.4)*exp(-x*x*.55)*(1.-t)*(1.-t)*smoothstep(.02,.22,t); } return g;
}
// River surface: wind waves from three layers of a slope map. xy: mean slope over the pixel, z: how much the slopes inside it vary, w: height
uniform sampler2D uWave;
// Distance to the nearest and the second nearest of points strewn one to a square, which wander about.
vec2 cells(vec2 p,float t){ vec2 i=floor(p),f=p-i,r=vec2(9.); for(int k=0;k<9;k++){ vec2 g=vec2(k%3-1,k/3-1),h=h22(i+g),e=g+.5+.38*sin(t+6.283*h)-f; float d=dot(e,e); r=d<r.x?vec2(d,r.x):vec2(r.x,min(r.y,d)); } return sqrt(r); }
vec4 river(vec2 p,float amp){ vec2 w=vec2(-.79,.61)*uTime; vec4 a=texture(uWave,(p+w*1.7)/11.),b=texture(uWave,(p.yx*vec2(1.,-1.)+w.yx*2.6)/37.+.3),c=texture(uWave,(p+w*4.1)/131.+.6); vec2 bs=vec2(-b.y,b.x);
  vec2 s=a.xy*.55+bs*.60+c.xy*.45; float v=max(a.z-dot(a.xy,a.xy),0.)*.30+max(b.z-dot(b.xy,b.xy),0.)*.36+max(c.z-dot(c.xy,c.xy),0.)*.20; return vec4(s*amp,v*amp*amp,a.w*.25+b.w*.4+c.w*.35); }
)GLSL";
const char *VS_SCENE = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
invariant gl_Position;          // the pass that only measures distances must come to the same place as the one that paints
uniform mat4 uVP; uniform sampler2D uDef; uniform float uGust;
#ifdef MIRROR
uniform float uPlane;
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK;
#endif
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.); float amt=0.; int m=int(aM.x*255.+.5); if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); } vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); if(m==12){ float g=uGust,a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w.xyz,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); }      // foliage stirs in the wind
  gl_Position=uVP*w;
#ifdef COLOUR
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),amt); vec3 c=aC.rgb; if(m==17&&aTint.w>0.) c*=aTint.rgb; c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,aM.y);
  if(m==19||m==6) gl_Position.z*=1.0001;                              // paint and posters win over the surface they lie on, however far away: a ten-thousandth nearer
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vB=aP; vK=sq;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int(aM.w*255.+.5)<<8|int(aM.z*255.+.5)<<16; if(m==17&&aTint.w>0.&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24; if(aDef>.5) vId|=1<<25;      // bit 24: this colour of car paint carries flakes; 25: the body is bent
#endif
#ifdef MIRROR
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
}
)GLSL";
const char *FS_SCENE = R"GLSL(
in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId;
#ifdef P_BASE
in vec3 vB; in vec3 vK;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
uniform sampler2DArray uAtlas; uniform sampler2D uRefl,uWear,uWords; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(d,r,vP.y)
vec4 out_(vec3 c,float a){ c=any(isnan(c))?vec3(0.):min(c,vec3(48.)); return vec4(fogged(c.r+c.g+c.b<150.?c:vec3(0.),vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture
float ns(vec2 p){return texture(uNoise,p).r;}

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
  float r=0.; const float px=1./2048.; for(int i=0;i<8;i++) r+=texture(uShadow,vec4(t.xy+R*K[i]*px,c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge
  float an=h21(gl_FragCoord.xy)*6.283,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz; t.xy=t.xy*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.49||t.z>=1.) continue;
    float s=shadowTap(vec3(t.xy,t.z-(c<3?.0005:.0002)),float(c),R*(c==0?1.8:c==1?1.3:1.1)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,float h,float k){                 // perturb a normal from a scalar height, using screen derivatives
  vec3 dx=dFdx(vP),dy=dFdy(vP); vec3 r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1);
  vec3 g=sign(det)*(dFdx(h)*r1+dFdy(h)*r2),m=abs(det)*n-g*k; float l=dot(m,m); return l>0.?m*inversesqrt(l):n;
}
// True for all four pixels of a 2 x 2 block as soon as it is for one. dFdx, bump and texture() compare a pixel with its neighbours in the block: inside an if that
// only some of them enter they return rubbish, which showed as black dots on pavements and broken black lines around windows.
bool block4(bool b){ float v=b?1.:0.; vec2 s=1.-2.*mod(floor(gl_FragCoord.xy),2.); v=max(v,v+s.x*dFdxFine(v)); v=max(v,v+s.y*dFdyFine(v)); return v>.5; }
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
#if defined(P_GROUND)||defined(P_WALL)||defined(P_BASE)
// Photographed surfaces. l: 0 asphalt, 1 old cracked asphalt, 2 concrete, 3 brick, 4 old brick, 5 mixed brick, 6 light marble, 7 dark marble, 8 granite, 9 limestone,
// 10 planks, 11 plywood, 12 bark, 13 painted metal, 14 denim, 15 jersey, 16 roofing felt.
uniform sampler2DArray uSurf,uSurfN;
vec3 ph(vec2 p,float l){ return texture(uSurf,vec3(p.x,-p.y,l)).rgb*2.5; }      // colour against the average of the material
vec3 phn(vec2 p,float l){ vec3 n=texture(uSurfN,vec3(p.x,-p.y,l)).rgb; return vec3(n.xy*2.-1.,n.z); }      // slope to the right and up; roughness, or mortar
// Ground: two views of the same photo, turned and shifted, change places in patches, so that nobody sees it repeat.
void phGround(vec2 p,float l,float size,out vec3 c,out vec3 n){ const mat2 M=mat2(.8,.6,-.6,.8); float k=smoothstep(.42,.58,nsl(p*.061+l*.3,2.)); vec2 a=p/size,b=M*p/size*.93+.37; c=mix(ph(a,l),ph(b,l),k);
  if(hi){ vec3 na=phn(a,l),nb=phn(b,l); nb.xy=nb.xy*M; n=mix(na,nb,k); } else n=vec3(0.,0.,.8); }
// A slope measured along the picture, laid onto a surface that is curved any way.
vec3 onto(vec3 N,vec2 uv,vec2 s){ vec3 a=cross(dFdy(vP),N),b=cross(N,dFdx(vP)); vec2 x=dFdx(uv),y=dFdy(uv); vec3 T=a*x.x+b*y.x,B=a*x.y+b*y.y; float m=max(dot(T,T),dot(B,B)); return m>0.?normalize(N+(T*s.x+B*s.y)*inversesqrt(m)):N; }
#endif
vec3 ambient(vec3 n,float y){                      // sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(texture(uRefl,u+e*vec2(.75,.3)).rgb+texture(uRefl,u+e*vec2(-.3,.75)).rgb+texture(uRefl,u-e*vec2(.75,.3)).rgb+texture(uRefl,u-e*vec2(-.3,.75)).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x)-92.,abs(p.y-20.)-62.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif

// ---- rooms behind glass ----
#if defined(P_WALL)||defined(P_RICH)
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office){ vec3 c=mix(mix(vec3(1.0,.62,.31),vec3(1.0,.80,.54),h11(r*31.)),vec3(.80,.94,.98),step(1.-.22-.45*office,h11(r*53.))); float tv=step(.955,h11(r*71.))*(1.-office); return mix(c,vec3(.34,.50,.95)*(.65+.35*h11(floor(uTime*3.+r*90.)+r)),tv); }
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float glint(){ return 1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)); }      // lit windows read brighter against the dark from afar, as they do to the eye
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*.36+uSunCol*max(dot(N,uSun),0.)*sh*.42,bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.55){ m=step(.34,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else { m=step(.22,bl)*above(.92-bl*.62,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh){
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); vec3 p=vec3(uv.x-si*25.2,uv.y,0.); float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.; float gaudy=i==11.?1.:i==10.?.25:.6;
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ c=vec3(.34,.33,.30); vec2 g=vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); glow=s*2.6; c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){ float e=abs(u.x-.5); on=q.y>.45?e<.24:e<.09; ci=q.y>.45?vec3(.30,.03,.025):vec3(.45); }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),vec3(.62,.40,.16),step(h21(vec2(floor(q.x/.28),1.)),.75)*step(abs(fract(q.x/.28)-.5),.4)*step(q.y,.78)); gl=.4; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // goods in the window itself, standing on the sill in daylight
  if(!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  vec3 light=tone*uGain*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; return texture(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125)).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp){ return y<0.||y>1.?0.:texture(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.)).r; }    // x in letter heights
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1){ float b=floor(u.x*7.); c=vec3(step(b,1.)+step(4.,b)*step(b,5.),step(b,3.),1.-mod(b,2.)); c=u.y<.25?vec3(.03+.9*step(.4,u.x)*step(u.x,.6)):c*.75; c=mix(c,vec3(1.),smoothstep(.02,.0,abs(u.y-fract(t*.21)))*.5); }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.90,.36,.12):n<1.5?vec3(.10,.52,.56):vec3(.80,.62,.14); p.x-=(i+.5)*bw-A*.5; p/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012); }
  else if(ch==5){ c=mix(vec3(.90,.40,.02),vec3(.95,.70,.05),u.y); c=mix(c,vec3(1.,.9,.3),.45*step(.5,fract((p.x+p.y*.5)*3.-t*.4))); vec2 q=p-vec2(.03*sin(t*2.),.02+.05*abs(sin(t*2.))); float so=max(abs(q.x)-.36,abs(q.y+.13)-.030),up_=max(max(q.y-.10+.55*max(q.x+.02,0.),-q.y-.10),abs(q.x)-.34); up_=min(up_,max(abs(q.x+.24)-.10,abs(q.y-.04)-.13)); c=mix(c,vec3(.10,.14,.55),step(up_,0.)); c=mix(c,vec3(.98),step(so,0.)); float sw=abs(q.y+.02-.35*(q.x+.05)*(q.x+.05)-.02)-.022*(1.-smoothstep(-.2,.3,q.x)); c=mix(c,vec3(.95,.2,.1),step(max(sw,abs(q.x)-.22),0.)*step(up_,0.)); c=mix(c,vec3(.10,.08,.12),word(p-vec2(0.,-.36),2.,.85)); }
  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010)); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }
  else if(ch==12){ c=mix(vec3(.03,.02,.05),vec3(.45,.22,.30),smoothstep(.0,1.,u.x+.3*sin(u.y*3.+t*.4))); float f=blob(p,vec2(.14,.06),vec2(.20,.29)); f=min(f,seg(p,vec2(.16,-.2),vec2(.22,-.5),.09)); f=min(f,max(blob(p,vec2(-.055,.05),vec2(.045,.05)),0.)); c=mix(c,vec3(.02,.01,.02),step(f,0.)*.95); c=mix(c,vec3(.95,.70,.35),step(max(abs(p.x+.22)-.055,abs(p.y+.17)-.09),0.)*(.6+.5*smoothstep(-.28,-.17,p.x))); c=mix(c,vec3(.95,.85,.7),word(p-vec2(0.,-.40),9.,.6)); }
  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

void main(){
  vec3 Ng=normalize(cross(dFdx(vP),dFdy(vP))); vec3 V=uCam-vP; float dist=length(V); V/=dist; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=normalize(vN.xyz); if(dot(N,Ng)<0.) N=-N;
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; bool flesh=false; vec3 emi=alb*em; vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  vec2 f2=max(abs(dFdx(uv)),abs(dFdy(uv)))+1e-6, fp=max(abs(dFdx(vP.xz)),abs(dFdy(vP.xz))); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw);

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); sh=dot(N,uSun)>0.?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5);
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.),lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); pane=open*inside(g,lo,up,f2); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob)+vec3(0,1,0)*(tl.y+wob*.6)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11);
        glass=mix(glass*mix(1.,.80,float(off)),ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))),F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if((st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=st==0||st==2||st==6||st==7; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2); dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,up.y),f2)-open)); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if(!off||st==4){ float str=ns(vec2(q.x*.9+r*3.,uv.y*.05)); alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*ns(uv*.23);
      if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>up.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[6]=vec3[6](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30)); vec3 tn=TN[clamp(st,0,5)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far); vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=texture(uNoise,vP.xz*.9).b,l=ns(vP.xz*.031); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.9+.2*g)*ph(vP.xz/4.,0.); rough=.95; }      // the flat top of a box whose walls are one of these
  bool isB=brick,isS=!brick&&stone,wallB=block4(pane<.996&&isB),wallS=block4(pane<.996&&isS);      // where brick and stone meet in a block all four pixels work out both, and each keeps its own
  vec3 alb0=alb,N0=N,emi0=emi; float rough0=rough,spec0=spec;
  if(wallB){                                                                  // running bond, sooty and uneven
        float red=alb.r/max(lum(alb),.01),kind=red>1.75?(fract(lum(alb)*37.)<.5?4.:3.):5.,size=kind<3.5?1.40:kind<4.5?2.80:2.0; vec3 pc=ph(uv/size,kind),pn=phn(uv/size,kind); float m=smoothstep(.1,.9,pn.z);
    alb=desat(alb,.86); vec3 mort=mix(vec3(.23,.215,.195),alb,.30)*pc; alb=mix(alb*1.04*mix(vec3(lum(pc)),pc,.8),mort,m); float soot=ns(uv*vec2(.35,.035)), blot=ns(uv*.09); alb*=.80+.40*blot; alb*=mix(1.,.80,smoothstep(.48,.78,soot)); alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,ns(uv*vec2(.22,.11)+.4))*.6);
    rough=.92; if(hi&&abs(N.y)<.8){ vec3 T=normalize(cross(vec3(0,1,0),N)); N=normalize(N+(T*pn.x+vec3(0,1,0)*pn.y)*1.15); }
    if(!isB){ alb=alb0; N=N0; rough=rough0; }
  }
  vec3 albB=alb,NB=N; float roughB=rough;
  if(wallS){                                           // cut stone; param = block size
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float l=ns(uv*.13); bool fine=rough<.62&&!fac; float lu=lum(alb),kind=fine?(rough>.44?8.:lu>.20?6.:lu<.07?7.:8.):fac&&par*8.>2.5?2.:9.,size=kind==8.?1.1:kind>8.5?1.6:kind<2.5?2.2:1.9; vec2 bi=floor(b),of=vec2(h21(bi+3.),h21(bi+8.))*(fine||kind>8.5?1.:0.),su=vec2(uv.x,-uv.y)/size+of,gx=dFdx(uv)/size*vec2(1.,-1.),gy=dFdy(uv)/size*vec2(1.,-1.);
    vec3 pc=textureGrad(uSurf,vec3(su,kind),gx,gy).rgb*2.5; alb*=mix(vec3(1.),pc,kind==7.?.55:1.)*(.80+.16*mix(h21(bi),.5,fs))*(.80+.36*l); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,ns(uv*vec2(.5,.05)+.2))); if(fine){ rough=mix(.16,.5,j); spec=.05; emi=alb*em; } else { rough=.85; if(hi&&abs(N.y)<.8){ vec3 pn=textureGrad(uSurfN,vec3(su,kind),gx,gy).rgb*2.-1.,T=normalize(cross(vec3(0,1,0),N)); N=normalize(N+(T*pn.x+vec3(0,1,0)*pn.y)*1.1); } } if(hi) N=bump(N,-j,.003);
    if(!isS){ alb=albB; N=NB; rough=roughB; spec=spec0; emi=emi0; }
  }
  if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02)))),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw)); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.14);
    vec3 c=inn*.90*(1.-F)+ENV(R,mix(.05,.4,smoothstep(.03,.25,fw)))*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025)+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
#endif

#ifdef P_GROUND
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=ns(p*.045), q=ns(p*.23+.4); vec4 w1=texture(uWear,p/12.); vec3 a,pc,pn,pc2,pn2; phGround(p,0.,4.04,pc,pn); phGround(p,1.,3.,pc2,pn2); float ck=0.,seal=0.,oil=0.; bool block=abs(p.x)<88.&&abs(p.y)<6.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=texture(uWear,mat2(.8,.6,-.6,.8)*p/17.+.37); a=vec3(.103,.101,.098)*(.72+.38*l+.24*q)*pc;                     // aggregate showing through
      float ln=abs(abs(p.y)-2.); a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,ns(vec2(p.x*.05,3.7))); a*=1.-.42*smoothstep(4.9,6.,abs(p.y)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,ns(p*.052+.23)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,ns(p*.031+.6))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,ns(p*.027+.1)),smoothstep(.030+fg,.012,abs(p.y+.10*(ns(p*.05)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,ns(p*.052+.23)); oil=max(smoothstep(.70,.82,ns(p*.13+.7)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
      bool isl=p.x>-478.&&p.x<1908.&&vP.y<2.; float ax=mod(p.x+528.,176.)-88.,sz=mod(p.y+38.,76.)-38.; bool av=isl&&abs(ax)<13.; float s=av?p.y:p.x,t=av?ax:sz,e=isl?(av?abs(ax)-8.:abs(sz)-6.):-9.; if(isl&&e>4.) t=p.x*.96-p.y*.19,s=p.y,e=-9.; vec2 blk=isl?floor(vec2((p.x+(av?528.:440.))/176.,(p.y+38.)/(av?152.:76.))):floor(p/90.); float age=h21(blk+(av?31.:0.)),big=ns(p*.0063+.2),mid=ns(p*.017+.7);
      float old=smoothstep(.45,.62,age*.55+ns(p*.0113+.6)*.55); pc=mix(pc,pc2,old); pn=mix(pn,pn2,old); a=mix(vec3(.050,.051,.054),vec3(.078,.077,.075),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*pc;
      float ln=isl||vP.y>3.?(av?abs(fract(t/3.5+.5)-.5)*3.5:abs(abs(t)-1.8)):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,ns(vec2(s*.031,floor(t/3.5+.5)*.13+.3)));      // polished wheel tracks, a darker drip line between them
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      float m1=smoothstep(.54,.70,ns(p*.0137+.4))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,ns(p*.0191+.23))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,ns(p*.0113+.1))*.8); 
      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      vec2 r2=mat2(.8,.6,-.6,.8)*p; oil=max(smoothstep(.60,.74,ns(r2*.057+.7)*.55+ns(p*.0127+.2)*.45),texture(uWear,r2/23.+.2).a*smoothstep(.55,.70,ns(p*.0091+.5)))*.7;
    }
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19){ float w=smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+ns(p*.17)*.55); w*=1.-.85*ck; a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w*.90,.72,smoothstep(.05,.3,fg))); rough=.75; }
    alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p); if(hi&&Ng.y>.6) N=normalize(N+vec3(pn.x,0.,pn.y)*1.2*(1.-.8*seal));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz; vec2 c=p/1.52; float j=max(pline(c.x,.0065,fp.x/1.52),pline(c.y,.0065,fp.y/1.52)),ff=smoothstep(.4,1.1,fg/1.52); vec2 ci=floor(c); float t=mix(h21(ci),.5,ff);
    float g=texture(uNoise,p*1.3).b,l=ns(p*.07),q=ns(p*.31); vec3 pc,pn; phGround(p,2.,2.2,pc,pn); alb*=(.66+.22*t)*(.70+.36*l+.24*q)*mix(vec3(1.),pc,1.35)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,ns(p*.043+.6))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,ns(p*.11+.3)); alb*=1.-.45*texture(uWear,p/10.).a;
    wet=puddle(p); film=pools(p)*vec3(1.,.55,1.); rough=.90; if(hi&&Ng.y>.6) N=normalize(N+vec3(pn.x,0.,pn.y)*1.7); if(hi) N=bump(N,-j,.0035*(1.-smoothstep(.01,.05,fg)));
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=ns(vP.xz*.06),g=texture(uNoise,vP.xz*1.4).b,q=ns(vP.xz*.27+.1),t=mix(.5,h21(z.zw),fd);
    vec3 pc,pn; phGround(vP.xz,2.,2.2,pc,pn); alb*=(.70+.30*t)*(.66+.42*l+.16*q)*pc*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,ns(vP.xz*.10+.5)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); rough=.88; if(hi&&Ng.y>.6) N=normalize(N+vec3(pn.x,0.,pn.y)*1.1); if(hi) N=bump(N,-j,.0045*fd);
    film=pools(vP.xz)*vec3(1.,.55,1.);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05; vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.10);
    vec3 e=ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*.10)+uSunCol*s*6.+sl*.6+dl*.05; oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vP),Py=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.34,.52,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=max(dot(N,V),0.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0)); vec4 wv=river(p,amp); float shore=min(min(abs(p.x+478.),abs(p.x+1270.)),abs(p.x-1908.)); if(min(shore,0.)<0.) shore=0.; vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w); vec3 c=body*(1.-F)+ENV(R,clamp(.12+wv.z*2.,0.,.6))*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    // Foam: where the swell breaks on the wall it lies thick, then it drifts off, tears into a web of bubbles and melts away. cov: how much of the water it covers, web: its own pattern.
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,fo=0.,lit=1.;
    if(shore<11.){
      vec2 d=(vec2(nsl(p*.037+uTime*.006,0.),nsl(p.yx*.041-uTime*.005,0.))-.5)*5.+wv.xy*.5; float sw=uTime*.62+p.y*.085+fn*5.,hit=.5+.5*sin(sw),off=shore+(fn-.5)*5.;
      float cov=smoothstep(7.5,.0,off)*(.32+.42*hit)+.26*smoothstep(1.5,.0,shore+(nsl(p*.23+uTime*.03,0.)-.5)*2.4)*(.45+.55*hit); vec2 q=p*vec2(1.15,.8)+d;
      vec2 v1=cells(q*.85,uTime*.35),v2=cells(q*2.7+4.,uTime*.5); float far=smoothstep(.10,.45,fg),grain=nsl(p*1.9+d*.7,0.); float web=mix((1.-smoothstep(.0,.42,v1.y-v1.x))*.46+(1.-smoothstep(.0,.50,v2.y-v2.x))*.30+grain*.34,.52,far);
      fo=smoothstep(1.-cov,1.52-cov,web+.14*(grain-.5)); float fine=1.-smoothstep(.006,.03,fg); if(fine>0.){ float b=cells(q*11.,uTime*.7).x; fo*=mix(1.,.50+.50*smoothstep(.10,.46,b),fine); } lit=.52+.62*web; c+=body*vec3(.9,1.5,1.35)*cov*(1.-fo)*.8;      // water full of bubbles is paler than the deep
      }
    float cap=smoothstep(.70,.80,wv.w+.12*(fn-.5))*par*(1.-smoothstep(.2,1.2,fg)); if(cap>.0) fo=max(fo,.6*cap*smoothstep(.35,.75,nsl(p*1.3+wv.xy,0.)+.25*nsl(p*4.1,0.))); c=mix(c,vec3(.60,.64,.65)*lit*(uPal[8].rgb*.60+uSunCol*sh*.36),fo*.88);
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,F*(1.-fo)*(1.-hazeAmt(vP))*step(.5,float(hi))); return;
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float l=ns(p*.021),q=ns(p*.13+.3),g=texture(uNoise,p*1.9).b,b=ns(p*vec2(2.7,2.1)); float bl=1.-smoothstep(.006,.03,fg); alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,ns(p*.037+.6))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,ns(p*.05+.13)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 lp=p*3.1,li=floor(lp),lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); float lf=step(.72,h21(li+1.)+.30*(ns(p*.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*.9); rough=.92; wrap=.25; if(hi) N=bump(N,(b+g)*bl*.5+q*.5,.02*bl+.004); alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) N=bump(N,(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,.085*(1.-smoothstep(.15,1.2,fg)));
  }
#endif

#ifdef P_CUT
  if(id==6){                                       // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) discard; alb=desat(t.rgb,.90)*vC.rgb*.90; emi=alb*em; alb*=.80+.3*ns(vP.xz*.4+vP.y*.3); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(vP.xz*.9+vP.y*1.7)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7)); vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(alpha<.02) discard;
    float sh=t.r*1.35+.10,hue=t.g-.5; alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue)*sh*(.60+.62*t.b); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*.62;      // the sun shining through
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085; alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k)); if(alpha<.06) discard; metal=.7; rough=.45;
  }
#endif
#ifdef P_PANE
  { vec3 R=reflect(-V,N); float F=.06+.94*pow(1.-clamp(dot(N,V),0.,1.),5.); vec3 c=mix(alb*.25*uPal[16].w,ENV(R,.05),F),dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl); c+=uSunCol*pow(max(dot(R,uSun),0.),700.)*5.*shadowAt(vP,N)+sl*.6; oC=out_(c,clamp(F+.16+par,0.,1.)); return; }      // clear panes, blended
#endif

#ifdef P_BASE
  if(id==7){                                // metal; param = bare metal amount
    metal=par; float s=ns(uv*vec2(.7,3.)); vec3 pc=ph(uv/1.1,13.),pn=phn(uv/1.1,13.); rough=clamp(rough*(.75+.5*s)*mix(.80+1.1*(pn.z-.30),1.,par*.5),.05,1.); alb*=(.82+.3*s)*mix(vec3(1.),pc,.9-.5*par); if(hi) N=onto(N,uv,pn.xy*.6); float rust=smoothstep(.60,.86,ns(uv*vec2(.37,.21)+vP.zx*.043)*.65+ns(uv*vec2(1.9,.55))*.45)*(1.-par); alb=mix(desat(alb,.82)*mix(.92,1.,par),vec3(.16,.075,.035),rust*.40); clear=(1.-par)*.35*(1.-rust);
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    vec3 pc,pn; if(id==8&&par>.5){ vec2 q=uv/vec2(1.,1.3); pc=ph(q,12.); pn=phn(q,12.); alb*=.90*pc; rough=.95; if(hi) N=onto(N,uv,pn.xy*1.3); }      // bark
    else if(id==8){ pc=ph(uv/1.8,10.); pn=phn(uv/1.8,10.); alb=desat(alb,.86)*.88*mix(vec3(1.),pc,.9); rough=clamp(pn.z,.45,.95); if(hi) N=onto(N,uv,pn.xy*1.1); }
    else { float w=1.22,gr=ns(uv*vec2(.35,1.2))*.7+.15; pc=ph(uv/.9,11.); pn=phn(uv/.9,11.); alb=desat(alb,.86)*(.66+.45*gr)*pc; float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; rough=.55; if(hi) N=bump(N,-j,.0016);
    float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); }
  } else if(id==11){ float w=ns(uv*2.3); bool jean=par>.5; float sz=jean?.62:.30; vec3 pc=ph(uv/sz,jean?14.:15.); alb=desat(alb,.94)*(.86+.10*w+.08*ns(uv*7.1))*mix(vec3(1.),pc,jean?.85:.75); wrap=.30; rough=.95; spec=.03; if(hi) N=onto(N,uv,phn(uv/sz,jean?14.:15.).xy*(jean?1.2:.8));           // cloth; param: denim
  } else if(id==16){ emi=alb*(em+1.5*uGain);             // neon, lamps
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    vec3 b=vB; float sat_=max(alb.r,max(alb.g,alb.b)),fl=(vId>>24&1)!=0?step(sat_,.62):0.; clear=1.; rough=max(rough,.42); alb=desat(alb,.94)*(.80+.08*ns(vP.xz*.5));
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb))); alb=mix(alb,vec3(.13,.115,.10),dust*.42); clear=1.-dust*.62;
    if(hi&&fl>0.){ alb*=mix(.74,1.22,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.38; rough=.38; float c0=smoothstep(.0035,.0012,length(fwidth(b))); if(c0>0.) alb*=1.+c0*(1.1*step(.955,h21(floor(b.xy*620.)+floor(b.z*620.)*7.))-.05); }
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) N=bump(N,crease(f,k)*bent,.8);
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
  } else if(id==18){ wrap=.25; rough=.6; alb=desat(alb,1.12)*.86;            // skin
  } else if(id==31){                               // the main character: painted, with his folds in the second picture; close by, the weave of the cloth on top
    float l=17.+floor(par*255.+.5); flesh=rough>.9; alb*=ph(uv,l); vec3 pn=phn(uv,l); rough=pn.z; if(hi) N=onto(N,uv,pn.xy);
    if(l==18.||l==19.){ vec2 q=l==18.?uv*3.3:uv*6.4; float d=close; alb*=mix(vec3(1.),ph(q,l==18.?14.:15.),(l==18.?.35:.5)*d); if(hi) N=onto(N,uv,phn(q,l==18.?14.:15.).xy*.8*d); }
    if(flesh){ wrap=.25; spec=.032; } else if(rough<.15) clear=.8; else { wrap=.25; spec=.03; }
  } else if(id==20){ float l=ns(uv*.07); vec3 pc=ph(uv/9.,16.)*mix(vec3(1.),ph(uv/3.1,0.),.6),pn=phn(uv/9.,16.); alb*=(.6+.6*l)*pc; rough=.95; if(hi) N=onto(N,uv,pn.xy);      // felt laid in strips, with grit on it
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) N=bump(N,f*k,.004); metal=.35; rough=.5;
  } else if(id==23){ rough=.9; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
#endif

  // ---- lighting
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
  float ndl=dot(N,uSun),sn=ndl>-wrap&&uSunCol.g>.002?shadowAt(vP,Ng):0.,dif=max((ndl+wrap)/(1.+wrap),0.)*sn; vec3 ld=uPal[17].rgb*(lampGlow(vP)*(.6+.4*N.y)),ls=vec3(0.); lamps(vP,N,V,rough,wrap,ld,ls); vec3 amb=ambient(N,vP.y);
  vec3 F0=mix(vec3(spec),alb,metal); vec3 dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.); float dd=nh*nh*(a*a-1.)+1.; float D=a*a/(PI*dd*dd); float k=(rough+1.)*(rough+1.)/8.; float nl=max(ndl,0.); float G=1./((nv*(1.-k)+k)*(nl*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-vh,5.);
  vec3 c=dcol*(uSunCol*dif+amb+ld)+uSunCol*F*min(D*G*.25,16.)*nl*sn+ls*mix(vec3(1.),alb*14.,metal);
  vec3 R=reflect(-V,N); vec3 Fe=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
#ifdef P_GROUND
  if(film.x>0.&&Ng.y>.6){ mw=(.04+.96*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),mix(3.6,5.,film.y)))*mix(film.x*.95,1.,film.y)*(1.-wet.y); c*=1.-.35*film.y*film.z; } else if(hi&&uNight>.01&&Ng.y>.6) mw=uNight*(id==2||id==19?.62:.20)*pow(1.-max(V.y,0.),3.)*(1.-wet.y)*(.55+.9*ns(vP.xz*.05));      // the reflection itself is added by the screen-space pass
  if(!hi||mw==0.||film.x<=0.)
#endif
  if(rough<.86||metal>.3) c+=ENV(R,rough)*Fe*mix(.55,1.,metal)*(1.-rough*.55);
#ifdef P_BASE
  if(clear>0.){ float Fc=.04+.96*pow(1.-nv,5.); vec3 dl=vec3(0.),sl=dl; if(uGridP.w>.5) lamps(vP,N,V,.12,0.,dl,sl); c=mix(c,ENV(R,id==17?.21:mix(.05,.20,uNight)),Fc*clear); c+=(uSunCol*pow(max(dot(R,uSun),0.),420.)*5.*sn+sl)*clear; }
  if(id==18||flesh) c+=vec3(.5,.13,.06)*dcol*uSunCol*smoothstep(-.35,.15,ndl)*smoothstep(.45,.05,ndl)*sn*.5;
  if((id==18||id==11||id==31)&&uNight>.01) c+=dcol*vec3(.70,.82,1.)*uNight*(.055+.24*pow(1.-nv,2.5)*max(.35+N.y,0.))*smoothstep(16.,6.,distance(vP,uCam));      // people close by never sink into the dark altogether
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
  c+=emi;
#ifdef P_CUT
  oC=out_(c,alpha);
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
)GLSL";
const char *FS_PART = R"GLSL(
in vec4 vC; in vec2 vQ; flat in vec2 vK; flat in float vS; in vec3 vP; in vec3 vL; out vec4 o; uniform sampler2DArrayShadow uShadow;
void main(){ float r=length(vQ),a,k=vK.x,sd=vK.y; vec3 c=vC.rgb;
  if(k>7.5&&k<8.5){ float R=min(min(vS,sd),.35); vec2 e=abs(vQ)-vec2(vS,sd)+R; float d=length(max(e,0.))+min(max(e.x,e.y),0.)-R; a=(1.-smoothstep(-c.r*.25,c.r,d))*vC.a*(1.-hazeAmt(vP)); if(a<.004) discard; o=vec4(0.,0.,0.,a); return; }      // 8 contact shadow: a soft box, vQ in metres from its middle, vS and sd its half sizes, c.r the width of the rim
  if(k>1.5&&k<2.5){ a=exp(-vQ.y*vQ.y*4.)*smoothstep(1.,.3,abs(vQ.x))*vC.a; o=vec4(c*10.*a*mix(uGain,1.,.4),0.); return; }
  if(k>5.5&&k<6.5){ vec2 u=vQ*vec2(.17,.13)+vec2(sd*.37,sd*.71-uTime*.42); float n=nsl(u,0.)*.62+nsl(u*2.7+vec2(0.,-uTime*.5),0.)*.38,e=(1.-r)*1.25+(n-.5)*1.5-max(vQ.y,0.)*.25; a=smoothstep(.02,.75,e)*smoothstep(1.,.75,r); vec3 h=mix(vec3(.85,.10,.01),vec3(1.,.42,.06),smoothstep(.0,.45,a)); h=mix(h,vec3(1.,.82,.45),smoothstep(.45,1.,a)); float bg=smoothstep(.45,1.1,vS); o=vec4(h*c*(a*vC.a*mix(7.,2.3,bg)*(1.-.45*uNight)),a*vC.a*mix(.35,.88,bg)); return; }      // 6 flame. Big ones hide each other, so that a fireball keeps its billows
  vec3 vd=normalize(vP-uCam); float mu=max(dot(vd,uSun),0.),sh=1.; for(int i=0;i<4;i++){ vec3 t=(uSh[i]*vec4(vP,1.)).xyz; t.xy=t.xy*.5+.5; if(all(greaterThan(t.xy,vec2(.01)))&&all(lessThan(t.xy,vec2(.99)))){ sh=texture(uShadow,vec4(t.xy,float(i),t.z-.001)); break; } }
  vec3 sky=uPal[8].rgb*vec3(.47,.53,.60)+vL*.8;
  if(k<.5){ a=smoothstep(1.,.45,r); float gl=smoothstep(.5,.0,length(vQ-vec2(.2,.3))); c=c*(sky*1.15+uSunCol*sh*(.13+.50*pow(mu,5.)))+(uSunCol*sh+vL)*gl*.30; }
  else if(k<1.5){ float n=nsl(vQ*.085+sd*.37-vec2(0.,uTime*.012),1.)*.62+nsl(vQ*.24+sd*.71,1.)*.38; a=clamp((1.-r*r)*1.15-smoothstep(.10,1.1,vS)*(1.-n)*1.25,0.,1.); a*=a*(3.-2.*a)*max(smoothstep(-.10,.12+vS*.3,vP.y),step(vP.y,-1.)); c*=sky*1.15+uSunCol*sh*(.16+.75*pow(mu,5.)); }
  else if(k>8.5){ vec2 g=vP.xz*31.,i=floor(g); float h=h21(i+sd),z=max(fwidth(g.x),fwidth(g.y)),t=h21(i+7.7),cv=smoothstep(1.,.1,r)*vC.a; vec2 p=(fract(g)-.5)*mat2(cos(h*40.),sin(h*40.),-sin(h*40.),cos(h*40.))*vec2(1.,1.+1.6*t); a=mix(step(1.-.55*cv,h)*step(max(abs(p.x),abs(p.y)),.16+.22*t),cv*.10,smoothstep(.25,.9,z)); c=t<.55?vec3(.42,.55,.55):t<.85?vec3(.03):c; c*=sky*1.1+uSunCol*sh*(.45+1.6*step(.93,h21(i+2.))); }      // 9 crumbs of glass, plastic and paint
  else if(k>6.5){ float e=max(abs(vQ.x),length(vQ)*step(.001,abs(vQ.y)+abs(dFdx(vQ.y))+abs(dFdy(vQ.y)))),n=nsl(vP.xz*.9+sd,0.); a=smoothstep(1.,.62,e+(n-.5)*.35)*(.72+.5*(n-.3)); c*=sky*1.1+uSunCol*sh*.5; }      // 7 tyre mark, scorch, foam
  else if(k<3.5){ float w=.62*(1.-vQ.x*vQ.x)*(.85+.3*vQ.x); a=smoothstep(w,w-.12,abs(vQ.y)); c*=(.75+.35*smoothstep(.0,.12,abs(vQ.y)))*(sky*1.1+uSunCol*sh*(.42+.5*pow(mu,3.))); }
  else { float t=vQ.y,e=k<4.5?abs(vQ.x):0.; vec2 u=k<4.5?vec2(vQ.x*.035+sd,(t-uTime)*.42):vec2(vQ.x*.16,(t*.55-uTime)*.30);      // moving water: long streaks that travel with the flow and tear apart as it falls
    float n=nsl(u*vec2(1.,.55),0.)*.55+nsl(u*vec2(3.1,1.4)+.37,0.)*.45,br=k<4.5?smoothstep(.10,vK.y<0.?.6:.8,t):smoothstep(.05,.5,t)*.75; a=smoothstep(.30+br*.30,.44+br*.36,n+(1.-br)*.22)*smoothstep(1.,.35,e+(n-.5)*.9*br);
    a*=k<4.5?.70+.45*n:mix(.60,1.,smoothstep(.02,.40,t)); float gl=smoothstep(.60,.74,n); c=c*(sky*1.05+uSunCol*sh*(.12+.55*pow(mu,5.)))*(.78+.5*n)+(uSunCol*sh+vL)*gl*.30; }
  a*=vC.a; if(a<.004) discard; o=vec4(fogged(c,vP)*a,a); }
)GLSL";
const char *FS_POST = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ,uMeter; uniform sampler2DMS uDepth; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth); float z=texelFetch(uDepth,clamp(ivec2(u*vec2(sz)),ivec2(0),sz-1),0).r; return uNear*uFar/(uNear+z*(uFar-uNear)); }
vec3 scene(vec2 u){ vec3 c=textureLod(uTex,u,0.).rgb; return c*mix(1.,texture(uAO,u).r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp)); }        // occlusion mostly dims ambient light
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec3 c;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=s/w; c=mix(scene(u),c,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else c=scene(u);
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  c+=texture(uBloom,u).rgb*.065*(1.+.7*uVhs)*mix(1.,1.5,uNight);
  c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); c=mix(c,c*c*(3.-2.*c),.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight);
  vec2 vq=q-.5; c*=1.-dot(vq,vq)*(.50+.22*uVhs); 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*.012; o=vec4(c*uFade,1.); }
)GLSL";
