#include "render/bodies.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
const uint32_t G = 64;  // corners, or places in the list of triangles, that one group of the shader does
enum { STAMP, TUBE, SKIN };

const char *CS_SHAPE = R"GLSL(
layout(local_size_x=64) in;
layout(std430,binding=1) readonly buffer Fixed { uint T[]; };
layout(std430,binding=2) readonly buffer Data { uint D[]; };
layout(std430,binding=3) readonly buffer Work { uvec4 W[]; };           // where the piece begins in D, the first corner of this group, how many it has, where they go
layout(std430,binding=4) writeonly buffer Out { uint O[]; };
float f(uint i){ return uintBitsToFloat(D[i]); }
vec3 v(uint i){ return vec3(f(i),f(i+1),f(i+2)); }
vec3 unit(vec3 a){ float l=length(a); return l>1e-8?a/l:vec3(0,1,0); }
vec3 flatOn(vec3 a,vec3 n){ return a-n*dot(a,n); }
uint ten(float x){ return uint(int(clamp(x,-1.,1.)*511.+512.5)-512)&1023u; }
uint byte4(vec3 c){ uvec3 b=uvec3(clamp(c,0.,1.)*255.+.5); return b.x|b.y<<8|b.z<<16|0xff000000u; }
void put(uint k,vec3 p,vec3 n,vec2 uv,uint c,uint m){
  uint o=k*8; O[o]=floatBitsToUint(p.x); O[o+1]=floatBitsToUint(p.y); O[o+2]=floatBitsToUint(p.z); O[o+3]=ten(n.x)|ten(n.y)<<10|ten(n.z)<<20;
  O[o+4]=floatBitsToUint(uv.x); O[o+5]=floatBitsToUint(uv.y); O[o+6]=c; O[o+7]=m;
}
float smoothAt(float a,float b,float x){ float t=clamp((x-a)/(b-a),0.,1.); return t*t*(3.-2.*t); }

void stamp(uint d,uint i,uint k){                                       // a rigid piece in its own frame, painted from a palette
  uint t=D[d+1]+i*10; vec3 p=uintBitsToFloat(uvec3(T[t],T[t+1],T[t+2])),n=uintBitsToFloat(uvec3(T[t+3],T[t+4],T[t+5])); vec2 uv=uintBitsToFloat(uvec2(T[t+6],T[t+7]));
  uint c=T[t+8]; float bend=f(d+2);
  if(bend>0.){ float w=bend*smoothAt(BALL-.035,BALL+.015,p.x); if(w>0.){ float C=cos(w),S=sin(w),x=p.x-BALL,y=p.y+ANKLE; p=vec3(BALL+x*C-y*S,x*S+y*C-ANKLE,p.z); n=vec3(n.x*C-n.y*S,n.x*S+n.y*C,n.z); } }
  vec3 X=v(d+4),Y=v(d+7),Z=v(d+10); uint q=d+16+(c&255u)*4;
  put(k,X*p.x+Y*p.y+Z*p.z+v(d+13),X*n.x+Y*n.y+Z*n.z,uv,byte4(v(q)*(float(c>>8&255u)/180.)),D[q+3]);
}

uint R(uint d,uint j){ return d+28+j*16; }
vec3 around(uint d,uint j,uint i){                                      // a point of ring j
  uint r=R(d,j),t=D[d+7]+i*4; vec4 u=uintBitsToFloat(uvec4(T[t],T[t+1],T[t+2],T[t+3])); vec3 c=v(r),a=v(r+4),b=v(r+8);
  float q=u.y>0.?f(r+11):0.,x=mix(u.x,u.z,q),y=mix(u.y,u.w,q); vec3 p=c+a*x+b*(y*(y>0.?f(r+3):f(r+7)));
  if(j<(D[d+3]&255u)){                                                  // kept off the thighs
    float lr=f(d+4),ll=f(d+5); vec3 o=p-c,up=unit(cross(b,a));
    for(uint s=0;s<2;s++){ vec3 la=v(d+8+s*8),ld=v(d+12+s*8),e=p-la; float at=clamp(dot(e,ld),0.,ll); e-=ld*at;
      if(length(e)<lr) p=la+ld*at+unit(flatOn(e+unit(o)*.05-up*(.10*max(0.,dot(ld,b)/(length(b)+1e-6))),ld))*lr; }
  }
  return p;
}
void tube(uint d,uint i,uint k){
  uint n=D[d+1],s=D[d+2],w=s+1,c0=D[d+3]>>8&3u;
  if(i<n*w){
    uint j=i/w,a=i%w,r=R(d,j); vec3 p=around(d,j,a),m=cross(around(d,j,(a+1)%s)-around(d,j,(a+s-1)%s),around(d,min(j+1,n-1),a)-around(d,j>0?j-1:0,a)),o=p-v(r);
    if(dot(m,m)<1e-16) m=o; if(dot(m,o)<0.) m=-m;
    put(k,p,unit(m),vec2(f(d+6)*float(a)/float(s),-f(r+14)),D[r+12],D[r+13]); return;
  }
  i-=n*w; bool end=c0==0||i>w; if(end&&c0!=0) i-=w+1;                   // the ends: the middle, then the rim once more
  uint c=end?D[d+3]>>10&3u:c0,j=end?n-1:0,r=R(d,j); vec3 m=unit(v(r)-v(R(d,end?n-2:1)));
  put(k,i==0?v(r)-m*(c==2?.03:-.004):around(d,j,i-1),m,vec2(0),D[end?d+19:d+11],D[r+13]);
}

int s16(uint a){ return int(a<<16)>>16; }
int s8(uint a){ return int(a<<24)>>24; }
void skin(uint d,uint i,uint k){                                        // see Corner in characters/hero_body.cpp for how the 32 bytes are used
  uint t=D[d+1]+i*8; uint a=T[t],b=T[t+1],c=T[t+2],e=T[t+3],g=T[t+4],h=T[t+5],l=T[t+6],m=T[t+7];
  vec3 p=vec3(s16(a),s16(a>>16),s16(b))*1e-4,n=vec3(s8(b>>16),s8(b>>24),s8(c));
  uint B[4]=uint[4](e>>16&255u,e>>24,g&255u,g>>8&255u),w[4]=uint[4](g>>16&255u,g>>24,h&255u,h>>8&255u);
  for(uint q=0;q<2;q++) if(B[0]==D[d+4+q]&&f(d+2+q)>0.){ p=mix(p,vec3(s16(h>>16),s16(l),s16(l>>16))*1e-4,f(d+2+q)); n=mix(n,vec3(s8(m),s8(m>>8),s8(m>>16)),f(d+2+q)); }
  vec3 x=vec3(0),y=vec3(0),z=vec3(0),o=vec3(0);
  for(int q=0;q<4&&w[q]!=0;q++){ uint u=d+8+B[q]*12; float r=float(w[q])*(1./255.); x+=v(u)*r; y+=v(u+3)*r; z+=v(u+6)*r; o+=v(u+9)*r; }
  uint layer=c>>8&255u,shade=m>>24;
  put(k,x*p.x+y*p.y+z*p.z+o,unit(x*n.x+y*n.y+z*n.z),vec2(c>>16,e&65535u)*(1./65535.),shade|shade<<8|shade<<16|0xff000000u,uint(HERO)|((layer&128u)!=0u?255u:200u)<<8|(layer&127u)<<24);
}

void main(){
  uvec4 g=W[gl_WorkGroupID.x]; uint i=gl_LocalInvocationID.x; if(i>=g.z) return;
  uint d=g.x,n=g.y+i,k=g.w+i,kind=D[d];
  if(kind==0) stamp(d,n,k); else if(kind==1) tube(d,n,k); else skin(d,n,k);
}
)GLSL";

const char *CS_JOIN = R"GLSL(
layout(local_size_x=64) in;
layout(std430,binding=1) readonly buffer Order { uint T[]; };
layout(std430,binding=2) readonly buffer Link { uvec4 W[]; };           // where to read, how many, what to add, where to write
layout(std430,binding=4) writeonly buffer Out { uint O[]; };
void main(){ uvec4 g=W[gl_WorkGroupID.x]; uint i=gl_LocalInvocationID.x; if(i<g.y) O[g.w+i]=T[g.x+i]+g.z; }
)GLSL";

uint32_t bits(float f) {
  uint32_t u;
  memcpy(&u, &f, 4);
  return u;
}
}  // namespace

void Bodies::begin() {
  data.clear();
  work.clear();
  link.clear();
  corners = count = 0;
  shown = hidden = 0;
  lo = {1e9f, 1e9f, 1e9f};
  hi = -lo;
}

void Bodies::reach(vec3 p, float r) {
  lo = {std::min(lo.x, p.x - r), std::min(lo.y, p.y - r), std::min(lo.z, p.z - r)};
  hi = {std::max(hi.x, p.x + r), std::max(hi.y, p.y + r), std::max(hi.z, p.z + r)};
}

// One more piece: n corners described from `from` on in data, and the triangles of s between them.
void Bodies::piece(const Shape &s, uint32_t from, uint32_t n) {
  for (uint32_t i = 0; i < n; i += G) work.insert(work.end(), {from, i, std::min(G, n - i), corners + i});
  for (uint32_t i = 0; i < s.count; i += G) link.insert(link.end(), {s.first + i, std::min(G, s.count - i), corners, count + i});
  corners += n;
  count += s.count;
}

void Bodies::stamp(const Mesh &t, const mat4 &X, const Paint *pal, int slots, float bend) {
  static_assert(sizeof(Vtx) == 40, "the shader reads ten numbers for each corner");
  auto [k, fresh] = known.try_emplace(&t);
  Shape &s = k->second;
  if (fresh) {
    s = {(uint32_t)fixed.size(), (uint32_t)t.v.size(), (uint32_t)order.size(), (uint32_t)t.i.size()};
    fixed.resize(s.at + t.v.size() * 10);
    if (s.n) memcpy(&fixed[s.at], t.v.data(), t.v.size() * sizeof(Vtx));
    order.insert(order.end(), t.i.begin(), t.i.end());
    grown = true;
  }
  const uint32_t from = (uint32_t)data.size();
  data.insert(data.end(), {STAMP, s.at, bits(bend), 0});
  for (int c = 0; c < 4; c++)
    for (int r = 0; r < 3; r++) data.push_back(bits(X.m[c * 4 + r]));
  for (int i = 0; i < slots; i++) data.insert(data.end(), {bits(pal[i].col.x), bits(pal[i].col.y), bits(pal[i].col.z), pal[i].mat});
  piece(s, from, s.n);
  reach({X.m[12], X.m[13], X.m[14]}, .5f);
}

void Bodies::tube(const Tube &t, const Ring *r) {
  static_assert(sizeof(Ring) == 64, "the shader reads sixteen numbers for each ring");
  const uint32_t w = (uint32_t)t.seg + 1, body = (uint32_t)t.n * w;
  auto [k, fresh] = knit.try_emplace((uint32_t)t.n | (uint32_t)t.seg << 8 | (t.cap0 ? 1u << 16 : 0) | (t.cap1 ? 1u << 17 : 0));
  Shape &s = k->second;
  if (fresh) {
    s = {0, body, (uint32_t)order.size(), 0};
    for (uint32_t j = 0; j + 1 < (uint32_t)t.n; j++)
      for (uint32_t i = 0; i < (uint32_t)t.seg; i++) {
        const uint32_t q = j * w + i;
        order.insert(order.end(), {q, q + w, q + w + 1, q, q + w + 1, q + 1});
      }
    for (int cap : {t.cap0, t.cap1})
      if (cap) {
        for (uint32_t i = 0; i < (uint32_t)t.seg; i++) order.insert(order.end(), {s.n, s.n + 1 + i, s.n + 2 + i});
        s.n += w + 1;
      }
    s.count = (uint32_t)order.size() - s.first;
    grown = true;
  }
  auto [c, first] = round.try_emplace(t.seg);
  if (first) {
    c->second = (uint32_t)fixed.size();
    for (int i = 0; i <= t.seg; i++) {
      const float a = TAU * (i % t.seg) / t.seg, x = cosf(a), y = sinf(a);
      for (float p : {1.f, .58f}) fixed.insert(fixed.end(), {bits(sgn(x) * powf(fabsf(x), p) + 1e-6f), bits(sgn(y) * powf(fabsf(y), p))});
    }
    grown = true;
  }
  const uint32_t from = (uint32_t)data.size();
  data.insert(data.end(), {TUBE, (uint32_t)t.n, (uint32_t)t.seg, (uint32_t)(t.lap | t.cap0 << 8 | t.cap1 << 10), bits(t.lr), bits(t.ll), bits(t.round), c->second});
  for (int q = 0; q < 2; q++)
    data.insert(data.end(), {bits(t.la[q].x), bits(t.la[q].y), bits(t.la[q].z), q ? t.dark1 : t.dark0, bits(t.ld[q].x), bits(t.ld[q].y), bits(t.ld[q].z), 0});
  data.insert(data.end(), {0, 0, 0, 0});
  const size_t at = data.size();
  data.resize(at + (size_t)t.n * 16);
  memcpy(&data[at], r, (size_t)t.n * sizeof(Ring));
  piece(s, from, s.n);
  for (int i = 0; i < t.n; i++) reach(r[i].c, .3f);
}

void Bodies::skin(const void *c, size_t n, const std::vector<uint32_t> &tri, const float *bones, int nb, const float *grip, const int *hand) {
  auto [k, fresh] = known.try_emplace(c);
  Shape &s = k->second;
  if (fresh) {
    s = {(uint32_t)fixed.size(), (uint32_t)n, (uint32_t)order.size(), (uint32_t)tri.size()};
    fixed.resize(s.at + n * 8);
    memcpy(&fixed[s.at], c, n * 32);
    order.insert(order.end(), tri.begin(), tri.end());
    grown = true;
  }
  const uint32_t from = (uint32_t)data.size();
  data.insert(data.end(), {SKIN, s.at, bits(grip[0]), bits(grip[1]), (uint32_t)hand[0], (uint32_t)hand[1], 0, 0});
  for (int i = 0; i < nb * 12; i++) data.push_back(bits(bones[i]));
  piece(s, from, s.n);
}

void Bodies::make() {
  mesh.ch.clear();
  mesh.n = (int)count;
  if (!count) return;
  if (!shape.id) {
    const std::string d = "#define HERO " + std::to_string((int)M_HERO) + "\n#define BALL .13\n#define ANKLE .082\n";
    shape = dev::makeCompute("bodies", {d.c_str(), CS_SHAPE});
    join = dev::makeCompute("triangles of bodies", {CS_JOIN});
  }
  if (grown) {
    dev::writeBuffer(fixedB, fixed.data(), fixed.size() * 4, false);
    dev::writeBuffer(orderB, order.data(), order.size() * 4, false);
    grown = false;
  }
  dev::writeBuffer(dataB, data.data(), data.size() * 4, true);
  dev::writeBuffer(workB, work.data(), work.size() * 4, true);
  dev::writeBuffer(linkB, link.data(), link.size() * 4, true);
  dev::reserve(mesh.vb, corners * sizeof(GVtx));
  dev::reserve(mesh.ib, count * 4);
  dev::computing();
  shape.use();
  dev::storage(1, fixedB);
  dev::storage(2, dataB);
  dev::storage(3, workB);
  dev::storage(4, mesh.vb);
  dev::compute((int)(work.size() / 4));
  join.use();
  dev::storage(1, orderB);
  dev::storage(2, linkB);
  dev::storage(4, mesh.ib);
  dev::compute((int)(link.size() / 4));
  dev::computed();
  mesh.c = (lo + hi) * .5f;
  mesh.h = (hi - lo) * .5f;
  Chunk c{};
  c.c = mesh.c;
  c.h = mesh.h;
  c.fam = FM_BASE;
  for (uint32_t &q : c.n) q = count;
  mesh.ch.push_back(c);
}
